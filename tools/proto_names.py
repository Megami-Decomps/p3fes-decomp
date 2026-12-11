#!/usr/bin/env python3
"""Copy parameter names between the declarations of one function (no code changes), and lint that they agree.

A function is declared in a header, re-declared in the `.c` files that call it, and defined once. When one of those
carries real parameter names and another still has `arg0` / `param_1` / nothing, the reader of the second one is told
less than the project knows: readability counts them as `param_ph_proto` (placeholder name in a prototype) and
`param_unnamed_proto` (`int f(int, void *)` of a defined function). This tool reads the declarations with libclang
(the readability census' arguments, both arms), groups them per function (the clang USR: a `static` function is one per
translation unit), and copies the name that another declaration or the definition already has.

    python tools/proto_names.py report                       # classes and counts, per group / unit (no file is touched)
    python tools/proto_names.py report --tsv build/pn.tsv    # one row per parameter that needs a name
    python tools/proto_names.py apply                        # dry run: what would change
    python tools/proto_names.py apply --write                # edit the files (copy-from-declaration records only)
    python tools/proto_names.py apply --write --partial      # also the positions of partly named records
    python tools/proto_names.py lint --gate                  # the gate: nothing left to copy, no new disagreement

Classes (per declaration that has a nameless or placeholder parameter, `readability`'s own test):

    copy-from-declaration   every such parameter has a real name in another declaration of the same function
    partly-named-elsewhere  some do
    none-named-elsewhere    none (a reader has to name them: tools/rename.py-style proposal work, not a copy)

A name is copied only when it is certain: the other declaration has the same number of parameters; the parameter types
agree (`exact`: the same canonical type; `compatible`: both pointers, both integers or both floats, whatever the width or
pointee: one parameter declared two ways; `--strict-types` takes only `exact`); the definition's name wins over the declarations' (a definition that has a real
name is the code's own); two different real names (or two declarations that disagree and no definition to decide) are a
`conflict` and nothing is copied; the name is not a C keyword, a type word, a typedef, an enumerator, a macro of the tree,
the function's own name or another parameter of the same list. Definitions are never edited (a placeholder parameter of a
definition is `param_ph_def`: a reader names it from the body). An unnamed parameter in an SDK-named function and the
declarations of the vendor trees (`src/rw` ...) are left alone (readability does not count them); the vendor trees only
serve as a source. Function-pointer and array parameters are named inside the declarator (`void (*cb)(int)`,
`u32 table[4]`).

A declaration listed in config/retail_view_allowlist.txt (a caller's deliberate retail view of a callee) is matched by its text:
`apply --write` puts the new text into its line, so the view stays recognised (`ninja protos`).

`apply` edits bytes at libclang's extents, keeping the file's line endings, and proves per file with a token diff that
nothing but identifiers moved (an inserted name, or a placeholder replaced by a name); a file that fails the proof is not
written. Object bytes cannot change (a name in a declaration): the lane that runs it still verifies the touched units
(tools/verify.py, status-identical) because a macro the scan did not see would show as a compile error.

`lint` is the test: `copyable` (a name that `apply` would copy: after `apply --write --partial` there are none) and
`disagree` (two real names at one position of one function, e.g. a header that says `(month, day)` where the definition
says `(majorNo, minorNo)`: listed in config/proto_names_baseline.txt as `function position name1/name2`, a debt list that
may only shrink: `lint --update` drops the fixed ones and never adds, `--init` writes it afresh). `--gate` (`ninja
protonames`) fails on a copyable or an unlisted disagreement.
Needs python `clang` (libclang 18), like tools/readability.py.
"""
from __future__ import annotations

import argparse
import collections
import difflib
import json
import multiprocessing as mp
import os
import re
import sys
import time
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
REPO = TOOLS.parent
sys.path.insert(0, str(TOOLS))
import readability as R  # noqa: E402
import srcunits as SU  # noqa: E402

BASELINE = REPO / "config" / "proto_names_baseline.txt"
C_KEYWORDS = {
    "if", "else", "for", "while", "do", "switch", "case", "default", "return", "break", "continue", "goto", "sizeof",
    "typedef", "struct", "union", "enum", "static", "extern", "const", "volatile", "void", "char", "short", "int",
    "long", "float", "double", "signed", "unsigned", "register", "auto", "inline", "restrict",
}
#: the project's scalar type words: a parameter is never called by one
TYPE_WORDS = {"s8", "s16", "s32", "s64", "u8", "u16", "u32", "u64", "f32", "f64", "BOOL", "bool", "size_t", "NULL"}
#: libclang TypeKind member names (python bindings: upper case)
PTR_KINDS = {"POINTER", "CONSTANTARRAY", "INCOMPLETEARRAY", "VARIABLEARRAY"}
FLOAT_KINDS = {"FLOAT", "DOUBLE", "LONGDOUBLE"}
INT_KINDS = {"BOOL", "CHAR_U", "UCHAR", "CHAR_S", "SCHAR", "USHORT", "UINT", "ULONG", "ULONGLONG", "SHORT", "INT", "LONG",
             "LONGLONG", "ENUM"}
CLASSES = ("copy-from-declaration", "partly-named-elsewhere", "none-named-elsewhere")
IDENT = re.compile(r"[A-Za-z_]\w*")
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)", re.M)
TOKEN = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/|[A-Za-z_]\w*|\d\w*|\S', re.S)


# ---------------------------------------------------------------------------------------------- collection (libclang)
def _type_kind(ct):
    """canonical type -> ptr | int | float | rec | other (names the compatibility of two spellings)."""
    k = ct.kind.name
    if k in PTR_KINDS:
        return "ptr"
    if k in FLOAT_KINDS:
        return "float"
    if k in INT_KINDS:
        return "int"
    if k == "RECORD":
        return "rec"
    return "other"


def _size(ct):
    try:
        n = ct.get_size()
    except Exception:
        return -1
    return n if isinstance(n, int) else -1


def collect_unit(job):
    """One translation unit (one arm) -> ({"recs": [...], "typedefs": [...], "enums": [...]}, errors).
    A rec is every top-level function declaration or definition in a file of src/ or include/."""
    path, arm = job
    import clang.cindex as ci
    K = ci.CursorKind
    idx = ci.Index.create()
    args = R.BASE_ARGS + ["-I" + str(REPO / "include"), "-I" + str(REPO / "src")] + (["-DNON_MATCHING"] if arm else [])
    try:
        tu = idx.parse(str(path), args=args)           # bodies are parsed: with PARSE_SKIP_FUNCTION_BODIES libclang calls a definition a declaration
    except ci.TranslationUnitLoadError as exc:
        return {"recs": [], "typedefs": [], "enums": []}, str(exc)
    root = str(REPO).replace("\\", "/")
    rels = {}

    def rel_of(name):
        r = rels.get(name, 0)
        if r == 0:
            p = os.path.abspath(name).replace("\\", "/")
            r = p[len(root) + 1:] if p.startswith(root + "/") else None
            if r is not None and not (r.startswith("src/") or r.startswith("include/")):
                r = None
            rels[name] = r
        return r

    recs, typedefs, enums = [], set(), set()
    stmts = {K.COMPOUND_STMT, K.DECL_STMT, K.IF_STMT, K.FOR_STMT, K.WHILE_STMT, K.DO_STMT, K.SWITCH_STMT, K.CASE_STMT,
             K.DEFAULT_STMT, K.LABEL_STMT}
    stack = list(reversed(list(tu.cursor.get_children())))
    while stack:
        c = stack.pop()
        f = c.location.file
        if f is None or rel_of(f.name) is None:
            continue
        rel = rel_of(f.name)
        k = c.kind
        if k == K.TYPEDEF_DECL:
            typedefs.add(c.spelling)
        elif k == K.ENUM_DECL:
            for e in c.get_children():
                if e.kind == K.ENUM_CONSTANT_DECL:
                    enums.add(e.spelling)
        elif k in stmts:                                    # a block-scope `extern T f(T, T);` is a declaration of f too
            stack.extend(reversed(list(c.get_children())))
        elif k == K.FUNCTION_DECL:
            params = []
            ok = True
            for q in c.get_children():
                if q.kind != K.PARM_DECL:
                    continue
                e = q.extent
                if e.start.file is None or e.start.file.name != f.name or e.end.file is None or e.end.file.name != f.name:
                    ok = False                       # a parameter written by a macro: no text to edit
                ct = q.type.get_canonical()
                params.append({"name": q.spelling, "type": q.type.spelling, "canon": ct.spelling, "kind": _type_kind(ct),
                               "size": _size(ct), "start": e.start.offset, "end": e.end.offset})
            recs.append({"usr": c.get_usr(), "name": c.spelling, "file": rel, "off": c.extent.start.offset,
                         "line": c.location.line, "is_def": c.is_definition(), "static": c.storage_class == ci.StorageClass.STATIC,
                         "variadic": bool(c.type.kind.name == "FUNCTIONPROTO" and c.type.is_function_variadic()),
                         "noproto": c.type.kind.name == "FUNCTIONNOPROTO", "editable": ok, "params": params})
            if c.is_definition():
                stack.extend(reversed([x for x in c.get_children() if x.kind == K.COMPOUND_STMT]))
    return {"recs": recs, "typedefs": sorted(typedefs), "enums": sorted(enums)}, ""


def macro_names():
    """Every `#define NAME` of include/ and src/ (a parameter must not be called by one)."""
    out = set()
    for base in ("include", "src"):
        for p in (REPO / base).rglob("*"):
            if p.suffix in (".h", ".c"):
                try:
                    out.update(DEFINE.findall(p.read_text(encoding="latin-1")))
                except OSError:
                    pass
    return out


def collect(files_filter="", jobs=4, progress=True, with_vendor=False):
    """-> (groups {usr: [rec]}, blocked {names a parameter must not take}, errors). Both arms, every first-party unit."""
    try:
        import clang.cindex  # noqa: F401
    except ImportError:
        sys.exit("proto_names: python `clang` is missing: pip install libclang==%s" % R.CLANG_PIN)
    units = R.first_party_units() + (R.vendor_units() if with_vendor else [])
    units = [u for u in units if files_filter in SU.rel(u)]
    work = [(str(u), arm) for u in sorted(units) for arm in (False, True)]
    t0 = time.time()
    groups = collections.defaultdict(dict)
    typedefs, enums, errors = set(), set(), []
    if jobs > 1:
        pool = mp.Pool(jobs)
        results = pool.imap_unordered(collect_unit, work, chunksize=2)
    else:
        pool = None
        results = map(collect_unit, work)
    for n, (res, err) in enumerate(results, 1):
        if err:
            errors.append(err)
        for r in res["recs"]:
            groups[r["usr"]].setdefault((r["file"], r["off"]), r)
        typedefs.update(res["typedefs"])
        enums.update(res["enums"])
        if progress and n % 60 == 0:
            print("  parsed %d / %d (%.0fs)" % (n, len(work), time.time() - t0), file=sys.stderr)
    if pool:
        pool.close()
        pool.join()
    blocked = C_KEYWORDS | TYPE_WORDS | typedefs | enums | macro_names()
    return {usr: list(d.values()) for usr, d in groups.items()}, blocked, errors


# ---------------------------------------------------------------------------------------------- the decision
def is_vendor_file(rel):
    return R.is_vendor_src(rel) or R.is_vendor_inc(rel)


def is_real(name, blocked):
    return bool(name) and not R.PH_VAR.match(name) and name not in blocked


def needs_name(rec, i):
    """Does parameter I of REC count for readability (param_ph_proto / param_unnamed_proto)? Declarations only."""
    if rec["is_def"] or is_vendor_file(rec["file"]):
        return False
    name = rec["params"][i]["name"]
    if not name:
        return not R.SDK_NAME.match(rec["name"])
    return bool(R.PH_VAR.match(name))


def type_match(a, b):
    """`exact` (the same canonical type), `compatible` (both pointers, both integers or both floats: a `u32` where the header
    says `u16`, a `void *` where it says `Foo *`: one parameter, declared with another width or pointee) or `mismatch`."""
    if a["canon"] == b["canon"]:
        return "exact"
    if a["kind"] == b["kind"] and a["kind"] in ("ptr", "int", "float"):
        return "compatible"
    return "mismatch"


def decide(groups, blocked, strict_types=False):
    """-> [row], one per parameter that needs a name. A row: file, off, line, fn, pos, old, start, end, kind (ph | unnamed),
    status (copy | conflict | none | blocked | duplicate), new, source (definition | declaration), types, cands, cls (record class)."""
    rows = []
    for usr, recs in groups.items():
        for rec in recs:
            targets = [i for i in range(len(rec["params"])) if needs_name(rec, i)]
            if not targets or rec["noproto"]:
                continue
            chosen = {}
            for i in targets:
                p = rec["params"][i]
                cands = []                                           # (name, other rec, types)
                for other in recs:
                    if other is rec or other["noproto"] or len(other["params"]) != len(rec["params"]):
                        continue
                    n = other["params"][i]["name"]
                    if not n or R.PH_VAR.match(n):
                        continue
                    t = type_match(p, other["params"][i])
                    if t == "mismatch" or (strict_types and t != "exact"):
                        continue
                    cands.append((n, other, t))
                row = {"file": rec["file"], "off": rec["off"], "line": rec["line"], "fn": rec["name"], "usr": usr, "pos": i,
                       "old": p["name"], "type": p["type"], "start": p["start"], "end": p["end"], "kind": "ph" if p["name"] else "unnamed",
                       "status": "none", "new": "", "source": "", "types": "", "cands": sorted({c[0] for c in cands}),
                       "editable": rec["editable"]}
                usable = [c for c in cands if is_real(c[0], blocked) and c[0] != rec["name"]]
                if cands and not usable:
                    row["status"] = "blocked"
                elif usable:
                    defs = [c for c in usable if c[1]["is_def"]]
                    pool = defs or usable
                    names = {c[0] for c in pool}
                    if len(names) == 1:
                        name = next(iter(names))
                        row.update(status="copy", new=name, source="definition" if defs else "declaration",
                                   types="exact" if all(c[2] == "exact" for c in pool if c[0] == name) else "compatible")
                    else:
                        row["status"] = "conflict"
                chosen[i] = row
            # one name once per list: against the parameters that keep a real name and against each other
            keep = {rec["params"][i]["name"] for i in range(len(rec["params"])) if i not in chosen and is_real(rec["params"][i]["name"], blocked)}
            for i in sorted(chosen):
                row = chosen[i]
                if row["status"] == "copy":
                    if row["new"] in keep:
                        row["status"] = "duplicate"
                    else:
                        keep.add(row["new"])
            copies = sum(1 for r in chosen.values() if r["status"] == "copy")
            cls = ("copy-from-declaration" if copies == len(chosen) else
                   "partly-named-elsewhere" if copies else "none-named-elsewhere")
            for r in chosen.values():
                r["cls"] = cls
                rows.append(r)
    rows.sort(key=lambda r: (r["file"], r["off"], r["pos"]))
    return rows


def disagreements(groups, blocked):
    """-> [(fn, pos, [names])]: real names that differ at one position among the declarations / definition of one function."""
    out = []
    for usr, recs in groups.items():
        by_arity = collections.defaultdict(list)
        for r in recs:
            if not r["noproto"]:
                by_arity[len(r["params"])].append(r)
        for n, rs in by_arity.items():
            if len(rs) < 2:
                continue
            for i in range(n):
                names = {r["params"][i]["name"] for r in rs if is_real(r["params"][i]["name"], blocked)}
                if len(names) > 1:
                    out.append((rs[0]["name"], i, sorted(names)))
    return sorted(out)


# ---------------------------------------------------------------------------------------------- edits
def insertion(text, name):
    """(start, end, replacement) in TEXT that names the unnamed parameter TEXT (start == end: an insertion), or None when its
    shape is not understood."""
    t = text.rstrip()
    if not t:
        return None
    m = re.search(r"\(\s*\*+", t)                              # a function pointer: void (*)(int) -> void (*cb)(int)
    if m:
        return m.end(), m.end(), name
    if "(" in t:
        return None
    b = t.find("[")                                            # an array: u8 [4] -> u8 name[4]
    if b >= 0:
        before = t[:b].rstrip()
        return len(before), b, name if before.endswith("*") else " " + name
    if t.endswith("*"):
        return len(t), len(t), name if len(t) >= 2 and t[-2] == " " else " " + name
    return len(t), len(t), " " + name


def build_edits(rows, partial=False, only_files=""):
    """-> ({file: [(start, end, text, row)]}, [skipped (row, why)]). Reads the files (bytes) once."""
    data = {}
    edits = collections.defaultdict(list)
    skipped = []
    by_rec = collections.defaultdict(list)
    for r in rows:
        by_rec[(r["file"], r["off"])].append(r)
    for (file, _off), rs in by_rec.items():
        if only_files and only_files not in file:
            continue
        full = all(r["status"] == "copy" for r in rs)
        for r in rs:
            if r["status"] != "copy":
                continue
            if not full and not partial:
                skipped.append((r, "record only partly named elsewhere (--partial)"))
                continue
            if not r["editable"]:
                skipped.append((r, "a parameter of this declaration comes from a macro"))
                continue
            if file not in data:
                data[file] = (REPO / file).read_bytes().decode("latin-1")
            text = data[file][r["start"]:r["end"]]
            if r["kind"] == "ph":
                hits = list(re.finditer(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % re.escape(r["old"]), text))
                if not hits:
                    skipped.append((r, "the placeholder is not in its own extent"))
                    continue
                m = hits[-1]
                edits[file].append((r["start"] + m.start(), r["start"] + m.end(), r["new"], r))
            else:
                ins = insertion(text, r["new"])
                if ins is None:
                    skipped.append((r, "declarator shape not understood: %r" % text[:40]))
                    continue
                edits[file].append((r["start"] + ins[0], r["start"] + ins[1], ins[2], r))
    return edits, skipped


def tokens(text):
    return TOKEN.findall(text)


def only_names_moved(old, new):
    """The token diff of two texts: every change is an inserted identifier or an identifier replaced by one (a placeholder -> a name)."""
    a, b = tokens(old), tokens(new)
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if op == "equal":
            continue
        if op == "insert" and j2 - j1 == 1 and IDENT.fullmatch(b[j1]):
            continue
        if op == "replace" and i2 - i1 == 1 and j2 - j1 == 1 and IDENT.fullmatch(a[i1]) and IDENT.fullmatch(b[j1]) and R.PH_VAR.match(a[i1]):
            continue
        return False
    return True


def apply_file(text, edits):
    """TEXT with the (start, end, repl, row) edits applied (byte offsets of the latin-1 view); overlapping edits are an error."""
    out = text
    last = None
    for start, end, repl, _row in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
        if last is not None and end > last:
            raise ValueError("overlapping edits at offset %d" % start)
        out = out[:start] + repl + out[end:]
        last = start
    return out


def pending_views(edits, views_path=None, root=None):
    """The retail-view lines (config/retail_view_allowlist.txt: `function | caller file | the view | evidence`) whose declaration an
    edit touches. A view is matched by its text (tools/proto_conflicts.py), so a name written into one makes its line stale; call
    this BEFORE the files are written. -> [(line number, function, file, source line of the declaration)]."""
    import proto_conflicts as PC
    path = Path(views_path) if views_path else PC.VIEWS
    root = root or REPO
    PC._LINES.clear()
    out = []
    lines = {(r["fn"], f): r["line"] for f, es in edits.items() for _s, _e, _t, r in es}
    for e in PC.read_views(path):
        if e["error"] or (e["function"], e["file"]) not in lines:
            continue
        line = lines[(e["function"], e["file"])]
        if PC.canon(PC.declaration_text(e["file"], line, root)) == PC.canon(e["view"]):
            out.append((e["line"], e["function"], e["file"], line))
    return out


def rewrite_views(pending, views_path=None, root=None):
    """After the files are written: put the declaration's new text into its view line. -> the number of lines rewritten."""
    if not pending:
        return 0
    import proto_conflicts as PC
    path = Path(views_path) if views_path else PC.VIEWS
    root = root or REPO
    PC._LINES.clear()
    raw = path.read_bytes().decode("latin-1")
    eol = "\r\n" if "\r\n" in raw else "\n"
    lines = raw.split(eol)
    for no, fn, file, line in pending:
        parts = lines[no - 1].split(" | ", 3)
        parts[2] = " ".join(PC.declaration_text(file, line, root).split())
        lines[no - 1] = " | ".join(parts)
    path.write_bytes(eol.join(lines).encode("latin-1"))
    PC._LINES.clear()
    return len(pending)


def write_edits(edits, dry_run=True):
    """Apply every file's edits after the token proof -> (files written, names written, files refused)."""
    wrote, names, refused = 0, 0, []
    for file, es in sorted(edits.items()):
        path = REPO / file
        raw = path.read_bytes().decode("latin-1")
        new = apply_file(raw, es)
        if not only_names_moved(raw, new):
            refused.append(file)
            continue
        if not dry_run:
            path.write_bytes(new.encode("latin-1"))
        wrote += 1
        names += len(es)
    return wrote, names, refused


# ---------------------------------------------------------------------------------------------- reports
#: tools/readability.py DOMAINS -> the lane groups of rounds 4 / 5
LANE_GROUP = {"battle": "battle", "field-event-script": "field", "engine": "engine", "ui-menu": "uicalpers",
              "calendar-social": "uicalpers", "persona-skill-item-data": "uicalpers"}


def group_of(file):
    return LANE_GROUP.get(R.domain_of(R.entity_of(file)), "engine")


def summarize(rows):
    recs = {}
    for r in rows:
        recs.setdefault((r["file"], r["off"]), []).append(r)
    by_cls_rec = collections.Counter(rs[0]["cls"] for rs in recs.values())
    by_cls_par = collections.Counter(r["cls"] for r in rows)
    by_kind = collections.Counter((r["cls"], r["kind"]) for r in rows)
    status = collections.Counter(r["status"] for r in rows)
    types = collections.Counter(r["types"] for r in rows if r["status"] == "copy")
    source = collections.Counter(r["source"] for r in rows if r["status"] == "copy")
    return {"records": len(recs), "params": len(rows), "by_class_records": by_cls_rec, "by_class_params": by_cls_par,
            "by_class_kind": by_kind, "status": status, "types": types, "source": source,
            "functions": len({r["usr"] for r in rows}), "files": len({r["file"] for r in rows})}


def print_summary(rows, top=15):
    s = summarize(rows)
    print("%d parameter(s) need a name, in %d declaration(s) of %d function(s), %d file(s)" % (s["params"], s["records"], s["functions"], s["files"]))
    ph = sum(1 for r in rows if r["kind"] == "ph")
    print("  placeholder-named %d (param_ph_proto), unnamed %d (param_unnamed_proto)" % (ph, s["params"] - ph))
    for c in CLASSES:
        print("  %-24s %4d declaration(s), %4d parameter(s)  (ph %d, unnamed %d)" % (
            c, s["by_class_records"].get(c, 0), s["by_class_params"].get(c, 0), s["by_class_kind"].get((c, "ph"), 0), s["by_class_kind"].get((c, "unnamed"), 0)))
    print("  per parameter: %s" % ", ".join("%s %d" % kv for kv in sorted(s["status"].items())))
    print("  copy: types %s; from %s" % (dict(s["types"]), dict(s["source"])))
    by_file = collections.Counter(r["file"] for r in rows if r["status"] == "copy")
    by_group = collections.Counter(group_of(r["file"]) for r in rows if r["status"] == "copy")
    print("  copyable by group: %s" % ", ".join("%s %d" % kv for kv in sorted(by_group.items())))
    for f, n in by_file.most_common(top):
        print("    %4d  %s" % (n, f))


def write_tsv(rows, path):
    cols = ("file", "line", "fn", "pos", "kind", "old", "type", "status", "new", "source", "types", "cls", "cands")
    with open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write("\t".join(cols) + "\n")
        for r in rows:
            fh.write("\t".join(str(",".join(r[c]) if c == "cands" else r[c]) for c in cols) + "\n")


def read_baseline(path=BASELINE):
    out = set()
    if Path(path).is_file():
        for line in Path(path).read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if line and not line.startswith("#"):
                p = line.split()
                if len(p) >= 2:
                    out.add((p[0], int(p[1])))
    return out


def baseline_text(dis):
    head = ["# proto_names.py: functions whose declarations disagree on a real parameter name: `function position name1/name2`.",
            "# A debt list: it may only shrink (python tools/proto_names.py lint --gate; --update rewrites it from the tree)."]
    return "\n".join(head + ["%s %d %s" % (fn, pos, "/".join(names)) for fn, pos, names in dis]) + "\n"


# ---------------------------------------------------------------------------------------------- commands
def load(args):
    cache = Path(args.cache) if getattr(args, "cache", None) else None
    if cache and cache.is_file():
        data = json.loads(cache.read_text())
        print("proto_names: using the cache %s" % cache, file=sys.stderr)
        return data["groups"], set(data["blocked"]), data.get("errors", [])
    groups, blocked, errors = collect("", args.jobs, with_vendor=getattr(args, "with_vendor", False))     # every unit: a name may sit anywhere
    if cache:
        cache.write_text(json.dumps({"groups": groups, "blocked": sorted(blocked), "errors": errors}))
    return groups, blocked, errors


def cmd_report(args):
    groups, blocked, errors = load(args)
    rows = decide(groups, blocked, args.strict_types)
    if args.files:
        rows = [r for r in rows if args.files in r["file"]]
    print_summary(rows)
    if errors:
        print("note: %d unit(s) did not parse: %s" % (len(errors), errors[0][:100]), file=sys.stderr)
    if args.tsv:
        write_tsv(rows, args.tsv)
        print("wrote %s" % args.tsv)
    return 0


def cmd_apply(args):
    groups, blocked, errors = load(args)
    rows = decide(groups, blocked, args.strict_types)
    edits, skipped = build_edits(rows, args.partial, args.files or "")
    if args.limit:
        keep = dict(sorted(edits.items())[:args.limit])
        edits = keep
    names = sum(len(v) for v in edits.values())
    print("%d name(s) in %d file(s)%s; %d position(s) skipped" % (names, len(edits), " (--partial)" if args.partial else "", len(skipped)))
    why = collections.Counter(w for _r, w in skipped)
    for w, n in why.most_common():
        print("  skipped %d: %s" % (n, w))
    pending = pending_views(edits)
    wrote, n, refused = write_edits(edits, dry_run=not args.write)
    for f in refused:
        print("REFUSED %s: the token diff shows more than names moved" % f)
    if args.write:
        print("wrote %d name(s) in %d file(s)" % (n, wrote))
        done = rewrite_views([p for p in pending if p[2] not in refused])
        if done:
            print("rewrote %d line(s) of config/retail_view_allowlist.txt (the view text carries the names now)" % done)
        for f in sorted(edits):
            print("  " + f)
    else:
        print("dry run (--write edits): %d name(s) in %d file(s) pass the token proof%s" % (
            n, wrote, "; %d retail-view line(s) would be rewritten" % len(pending) if pending else ""))
        if args.list:
            for f, es in sorted(edits.items()):
                for s, _e, text, r in sorted(es, key=lambda e: e[0]):
                    print("  %s:%d %s #%d %s -> %s" % (f, r["line"], r["fn"], r["pos"], r["old"] or "(unnamed)", text.strip()))
    return 1 if refused else 0


def cmd_lint(args):
    groups, blocked, errors = load(args)
    rows = decide(groups, blocked, args.strict_types)
    copyable = [r for r in rows if r["status"] == "copy"]
    dis = disagreements(groups, blocked)
    base = read_baseline()
    if args.update or args.init:
        keep = dis if (args.init or not BASELINE.is_file()) else [d for d in dis if (d[0], d[1]) in base]
        BASELINE.write_text(baseline_text(keep), encoding="utf-8", newline="")
        print("wrote %s: %d disagreement(s)%s" % (BASELINE.relative_to(REPO), len(keep),
                                                  "" if len(keep) == len(dis) else " (%d new one(s) are not added: fix them)" % (len(dis) - len(keep))))
        return 0
    new = [d for d in dis if (d[0], d[1]) not in base]
    stale = sorted(base - {(d[0], d[1]) for d in dis})
    print("proto_names lint: %d copyable parameter name(s), %d disagreement(s) (%d on the baseline, %d new), %d left with no name anywhere" % (
        len(copyable), len(dis), len(dis) - len(new), len(new), sum(1 for r in rows if r["status"] in ("none", "conflict", "blocked", "duplicate"))))
    for r in copyable[:40]:
        print("  copyable %s:%d %s #%d %s -> %s (from the %s)" % (r["file"], r["line"], r["fn"], r["pos"], r["old"] or "(unnamed)", r["new"], r["source"]))
    for fn, pos, names in new[:40]:
        print("  disagree %s #%d: %s" % (fn, pos, " / ".join(names)))
    if stale:
        print("  %d baseline line(s) no longer fire (--update drops them)" % len(stale))
    if args.gate and (copyable or new):
        print("proto_names gate: FAILED (run `python tools/proto_names.py apply --write` for the copyable ones; name the disagreeing parameter once)")
        return 1
    if args.gate:
        print("proto_names gate: ok")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd")

    def common(p):
        p.add_argument("--files", default="", help="only the declarations in files whose path contains this (every unit is still parsed: a name may come from anywhere)")
        p.add_argument("--jobs", type=int, default=4)
        p.add_argument("--cache", help="JSON cache of the collected declarations (stale after any edit: delete it)")
        p.add_argument("--strict-types", action="store_true", help="copy only between declarations of one canonical type")
        p.add_argument("--with-vendor", action="store_true", help="also parse the vendor units (their definitions as sources)")

    p = sub.add_parser("report", help="classes and counts")
    common(p)
    p.add_argument("--tsv", help="one row per parameter that needs a name")
    p.set_defaults(func=cmd_report)
    p = sub.add_parser("apply", help="copy the names (dry run unless --write)")
    common(p)
    p.add_argument("--write", action="store_true")
    p.add_argument("--partial", action="store_true", help="also the copyable positions of partly named declarations")
    p.add_argument("--limit", type=int, default=0, help="only the first N files")
    p.add_argument("--list", action="store_true", help="list every change in a dry run")
    p.set_defaults(func=cmd_apply)
    p = sub.add_parser("lint", help="copyable leftovers and name disagreements")
    common(p)
    p.add_argument("--gate", action="store_true")
    p.add_argument("--update", action="store_true", help="drop the baseline lines whose disagreement is gone (never adds one)")
    p.add_argument("--init", action="store_true", help="(re)write the whole baseline from the tree (first time only)")
    p.set_defaults(func=cmd_lint)
    args = ap.parse_args(argv)
    if not getattr(args, "func", None):
        ap.print_help()
        return 2
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
