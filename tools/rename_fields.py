#!/usr/bin/env python3
"""Rename struct members by their OWNER struct, with provenance: the field half of the naming tools (tools/rename.py is the function half,
tools/rename_data.py the data half).

A plan names members by struct and current name; the compiler's own member resolution (libclang) finds every spelling, so a field called
`unk_18` in `Battle` is renamed and the `unk_18` of every other struct is not:

    python tools/rename_fields.py PLAN.json --dry-run                 # scan (libclang, both arms of each unit) and report
    python tools/rename_fields.py PLAN.json --commit "fields: {n} Battle members"
    python tools/rename_fields.py PLAN.json --scan SCAN.json          # reuse the scan of names/_fields_apply2/f1_scan.py (same JSON)

PLAN.json is a list of

    {"struct": "Battle", "old": "unk_18", "new": "pendingResetFlags"}                                   # a HIGH rename: nothing else is written
    {"struct": "Battle", "old": "unk_1c", "new": "resetCause", "source": "provisional", "offset": "0x1c", "lane": "fields-apply3",
     "why": "<why the name fits>", "unsure": "<what is unsure>", "missing": "<evidence that would settle it>"}

A PROVISIONAL entry (a reviewed MEDIUM name, docs/naming.md "Provisional names") also takes `offset` (the member's byte offset in the struct,
checked against libclang when the run scans), a one-word `lane` and the three parts of the doubt (or `"reason": "provisional: <why>; unsure:
<..>; missing: <..>"`). Besides the rename the run

 * appends `Struct 0xOFF name provisional provisional: <why>; unsure: <..>; missing: <..>` to config/field_sources.txt (sorted; a struct that
   exists under several names, e.g. three views of one record, takes one plan entry per struct name), and
 * puts ` // Provisional name: <unsure>` at the end of the member's declaration line in EVERY definition of the struct (every `decl` hit: the
   copies of a duplicated struct, and a field written in a `#define` field list once, there, as `/* Provisional name: .. */` before the line's
   backslash). `python tools/name_audit.py --gate` checks that the registry line and the tags agree.

Renaming a provisional member (`old` has a line in config/field_sources.txt) to a name of another class removes its line and its tags; to
another provisional name replaces them. `python tools/provisional.py promote-field STRUCT NAME --lane L` settles a field without renaming it.

What a run does, and where it stops (nothing is written on a failure of steps 1-3):

 1. every hit's raw text at its offset must be the old name; a member declared in a `#define` field list has no declaration hit there (the
    compiler's spelling location is the macro's invocation): it is found in the macro body by the text scan (tools/field_scan.py) and every
    struct that includes the list needs its own entry with the same old and new name; any other declaration hit that is not the old name is an
    error (`--allow-decl-mismatch` skips it: edit that declaration, and its tag, by hand). Every entry needs at least one declaration, and the
    new name must not already be a member of the struct;
 2. the touched files are rewritten byte for byte (line endings kept), the tags set, config/field_sources.txt updated;
 3. `tools/name_audit.py --gate` must pass; with `--commit` the touched files and the registry are committed.

This changes no code byte: verify the touched units (and every unit that includes a touched header) as a rename does.
Exit status: 0 done, 1 a gate failed (exactly the files this run wrote are restored from the bytes it read: no `git checkout`; unrelated edits of those
files made before the run survive), 2 a bad plan or scan. `--dry-run` writes nothing.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import field_scan as FS  # noqa: E402
import provisional as PV  # noqa: E402
import rename as RN  # noqa: E402
import txn  # noqa: E402

REPO = Path(__file__).resolve().parents[1]
REGISTRY = REPO / "config" / "field_sources.txt"
VENDOR = ("src/cri/", "src/rw/", "src/sce/", "src/lib/")
BASE_ARGS = ["--target=mipsel-unknown-elf", "-mabi=32", "-std=gnu89", "-fms-extensions", "-fno-builtin", "-w", "-ferror-limit=0"]
HEADER = [
    "# Provisional struct fields: Struct 0xOFFSET name class evidence",
    "# One line per MEDIUM-confidence field name applied for readability (docs/naming.md, \"Provisional names\"). class is `provisional`; evidence is",
    "# `provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>`. Every definition of the struct carries",
    "# `// Provisional name: <unsure>` on the field's declaration (tools/provisional.py checks both, name_audit --gate runs it); tools/rename_fields.py",
    "# writes them and `python tools/provisional.py promote-field STRUCT NAME --lane L` removes a settled field's line and tags. Sorted by struct, offset.",
]


class FieldError(ValueError):
    """The plan, the scan or the edit is not usable: nothing was written."""


def load_plan(path):
    """-> the plan entries, validated (`source` defaults to inferred; a provisional entry gets `reason`, `unsure`, `lane` and an int `offset`)."""
    return load_plan_entries(json.loads(Path(path).read_text(encoding="utf-8")))


def load_plan_entries(plan):
    """load_plan for entries already in memory (the manifest renderer). Raises FieldError."""
    olds, news = set(), set()
    for e in plan:
        for key in ("struct", "old", "new"):
            if not RN.IDENT.match(str(e.get(key, ""))) or e[key] in RN.C_KEYWORDS:
                raise FieldError(f"bad {key} {e.get(key)!r} in {e}")
        if e["old"] == e["new"]:
            raise FieldError(f"{e['struct']}.{e['old']}: old and new are the same")
        if (e["struct"], e["old"]) in olds:
            raise FieldError(f"duplicate entry for {e['struct']}.{e['old']}")
        if (e["struct"], e["new"]) in news:
            raise FieldError(f"duplicate new name {e['struct']}.{e['new']}")
        olds.add((e["struct"], e["old"]))
        news.add((e["struct"], e["new"]))
        e.setdefault("source", "inferred")
        if e["source"] == PV.CLASS:
            try:
                RN.check_provisional_entry(e)
            except RN.PlanError as exc:
                raise FieldError(str(exc))
            if "*/" in e["unsure"]:
                raise FieldError(f"{e['struct']}.{e['new']}: the `unsure` text cannot contain `*/` (a tag in a macro body is a block comment)")
            try:
                e["offset"] = int(str(e.get("offset", "")), 16) if not isinstance(e.get("offset"), int) else e["offset"]
            except ValueError:
                raise FieldError(f"{e['struct']}.{e['new']}: a provisional entry needs the member's byte offset (\"offset\": \"0x1c\")")
        elif e["source"] not in ("inferred", "reviewed"):
            raise FieldError(f"{e['struct']}.{e['new']}: source is inferred (a HIGH rename) or provisional, not {e['source']!r}")
    return plan


# ---------------------------------------------------------------------------------------------- the scan (libclang)
def _scan_unit(job):
    import clang.cindex as ci
    import ctypes
    from clang.cindex import CursorKind as K

    path, targets, nonmatching, root = job
    lib = ci.conf.lib
    sp = lib.clang_getSpellingLocation
    sp.argtypes = [ci.SourceLocation, ctypes.POINTER(ci.c_object_p), ctypes.POINTER(ctypes.c_uint), ctypes.POINTER(ctypes.c_uint),
                   ctypes.POINTER(ctypes.c_uint)]
    sp.restype = None

    def spelling_loc(loc):
        f, line, col, off = ci.c_object_p(), ctypes.c_uint(), ctypes.c_uint(), ctypes.c_uint()
        sp(loc, ctypes.byref(f), ctypes.byref(line), ctypes.byref(col), ctypes.byref(off))
        return (ci.File(f).name, off.value) if f else (None, 0)

    def rel(p):
        p = str(Path(p).resolve()).replace("\\", "/")
        base = root.replace("\\", "/")
        return p[len(base) + 1:] if p.startswith(base + "/") else None

    def norm(t):
        for pre in ("struct ", "union ", "enum "):
            if t.startswith(pre):
                return t[len(pre):]
        return t

    def owner_cursor(fdecl):
        cur = fdecl.semantic_parent
        while cur is not None and cur.kind in (K.STRUCT_DECL, K.UNION_DECL):
            nm = norm(cur.type.spelling)
            if nm and "unnamed" not in nm and "anonymous" not in nm:
                return nm, cur
            cur = cur.semantic_parent
        return None, None

    idx = ci.Index.create()
    args = BASE_ARGS + ["-I" + root + "/include", "-I" + root + "/src"] + (["-DNON_MATCHING"] if nonmatching else [])
    try:
        tu = idx.parse(path, args=args)
    except Exception as exc:  # noqa: BLE001
        return path, None, str(exc)
    hits, offsets = set(), {}
    stack = [tu.cursor]
    while stack:
        c = stack.pop()
        for ch in c.get_children():
            if ch.kind in (K.MEMBER_REF_EXPR, K.FIELD_DECL):
                nm = ch.spelling
                if nm in targets:
                    fd = ch.referenced if ch.kind == K.MEMBER_REF_EXPR else ch
                    if fd is not None and fd.kind == K.FIELD_DECL:
                        own, cur = owner_cursor(fd)
                        if own is not None and (own, nm) in targets[nm]:
                            f, off = spelling_loc(ch.location)
                            r = rel(f) if f else None
                            if r is not None:
                                hits.add((r, off, own, nm, "decl" if ch.kind == K.FIELD_DECL else "use"))
                            if ch.kind == K.FIELD_DECL and (own, nm) not in offsets:
                                try:
                                    bits = cur.type.get_offset(nm)
                                    offsets[(own, nm)] = bits // 8 if bits >= 0 else None
                                except Exception:  # noqa: BLE001
                                    offsets[(own, nm)] = None
            stack.append(ch)
    return path, (sorted(hits), offsets), None


def scan(plan, root=REPO, jobs=4, only=""):
    """libclang over every first-party unit, both arms of `#ifdef NON_MATCHING`: -> {"hits": {file: [[offset, struct, old, kind]]},
    "offsets": {"Struct.old": byte offset}, "fail": [...]}."""
    import multiprocessing as mp

    root = str(Path(root).resolve()).replace("\\", "/")
    targets = {}
    for e in plan:
        targets.setdefault(e["old"], set()).add((e["struct"], e["old"]))
    srcs = []
    for path in sorted((Path(root) / "src").rglob("*.c")):
        rel = path.relative_to(root).as_posix()
        if any(rel.startswith(v) for v in VENDOR) or path.name.endswith(".match.c") or path.name.startswith(".permute_"):
            continue
        if only and only not in rel:
            continue
        srcs.append(str(path))
    work = [(p, targets, nm, root) for p in srcs for nm in (True, False)]
    allhits, offsets, fail = set(), {}, []
    with mp.Pool(jobs) as pool:
        for path, res, err in pool.imap_unordered(_scan_unit, work, chunksize=2):
            if res is None:
                fail.append([path, err])
                continue
            hits, offs = res
            allhits.update(hits)
            for k, v in offs.items():
                offsets.setdefault(k, v)
    out = {}
    for r, off, own, nm, kind in sorted(allhits):
        out.setdefault(r, []).append([off, own, nm, kind])
    return {"hits": out, "offsets": {f"{s}.{n}": v for (s, n), v in offsets.items()}, "units": len(srcs), "fail": fail}


# ---------------------------------------------------------------------------------------------- the edit
def apply_hits(plan, scan_result, root=REPO, allow_decl_mismatch=False):
    """The rewritten files: -> ({relative path: new bytes}, {(struct, old): [decl (relative path, 1-based line)]}, [skipped], counts).
    Every hit's raw text at its offset must be the old name; a declaration hit inside a macro argument may be skipped. Raises FieldError."""
    root = Path(root)
    entry = {(e["struct"], e["old"]): e for e in plan}
    files, decls, skipped = {}, {}, []
    counts = {k: [0, 0] for k in entry}
    for rel, hits in sorted(scan_result["hits"].items()):
        data = (root / rel).read_bytes()
        edits = {}
        for off, own, old, kind in hits:
            key = (own, old)
            if key not in entry:
                continue
            after = data[off + len(old):off + len(old) + 1]
            if data[off:off + len(old)] != old.encode("latin-1") or (after and (after.isalnum() or after == b"_")):
                if kind == "decl" and allow_decl_mismatch:
                    skipped.append((rel, own, old))
                    continue
                raise FieldError(f"{rel}: the text at offset {off} is not `{old}` ({own}.{old} {kind}): {data[max(0, off - 10):off + 20]!r}")
            new = entry[key]["new"]
            if off in edits and edits[off][1] != new:
                raise FieldError(f"{rel}: offset {off} is renamed to both {edits[off][1]} and {new}")
            edits[off] = (old, new)
            counts[key][0 if kind == "decl" else 1] += 1
            if kind == "decl":
                decls.setdefault(key, set()).add((rel, data.count(b"\n", 0, off) + 1))
        if not edits:
            continue
        for off in sorted(edits, reverse=True):
            old, new = edits[off]
            data = data[:off] + new.encode("latin-1") + data[off + len(old):]
        files[rel] = data
    return files, {k: sorted(v) for k, v in decls.items()}, skipped, counts


def macro_declarations(plan, decls, files, root=REPO):
    """A member written in a `#define` field list is declared where the macro is invoked as far as libclang's spelling location goes (the
    declaration hit then is not the old name and is skipped with --allow-decl-mismatch), so the member has no declaration hit. This finds it
    in the macro body with the text scan of tools/field_scan.py and edits the identifier on that line: -> (files, decls, resolved) with the body
    lines added and `resolved` the (struct, old) pairs found that way. Every struct that includes the list shares the edit, so each of them needs a plan entry with the same old and new name (else
    FieldError: its uses would be renamed away from a declaration that stayed)."""
    bodies, macros, lines = PV.collect_field_bodies(root)
    todo, resolved = {}, set()
    for e in plan:
        key = (e["struct"], e["old"])
        if decls.get(key):
            continue
        for b in bodies:
            if b.kind == "macro" or b.owner != e["struct"]:
                continue
            for file, m in PV.field_occurrences(b, e["old"], macros):
                if m.macro:
                    todo.setdefault((file, m.line), (e["old"], e["new"], m.macro))
                    decls.setdefault(key, []).append((file, m.line))
                    resolved.add(key)
    users = {}
    for b in bodies:
        if b.kind != "macro":
            for name in b.idents & set(macros):
                users.setdefault(name, set()).add(b.owner)
    wanted = {(e["struct"], e["old"], e["new"]) for e in plan}
    for (file, line), (old, new, macro) in sorted(todo.items()):
        for user in sorted(users.get(macro, ())):
            has = any(m.name == old for b in bodies if b.kind != "macro" and b.owner == user for m in FS.members_with_macros(b, macros))
            if has and (user, old, new) not in wanted:
                raise FieldError(f"{file}:{line}: `{old}` is written in the field list of macro {macro}, which {user} includes too: "
                                 f"add the entry {{\"struct\": \"{user}\", \"old\": \"{old}\", \"new\": \"{new}\"}}")
    for (file, line), (old, new, _macro) in sorted(todo.items()):
        data = files[file] if file in files else (Path(root) / file).read_bytes()
        flines = FS.split_keepends(data.decode("latin-1"))
        hit = re.findall(r"(?<![A-Za-z0-9_])" + re.escape(old) + r"(?![A-Za-z0-9_])", flines[line - 1])
        if len(hit) != 1:
            raise FieldError(f"{file}:{line}: expected `{old}` once on the macro body line, found {len(hit)}")
        flines[line - 1] = re.sub(r"(?<![A-Za-z0-9_])" + re.escape(old) + r"(?![A-Za-z0-9_])", new, flines[line - 1], count=1)
        files[file] = "".join(flines).encode("latin-1")
    return files, {k: sorted(set(v)) for k, v in decls.items()}, resolved


def check_plan_against_scan(plan, decls, offsets=None):
    """Every entry needs a declaration; a provisional entry's offset must be the scan's when the scan knows it. Raises FieldError."""
    problems = []
    for e in plan:
        key = (e["struct"], e["old"])
        if not decls.get(key):
            problems.append(f"{e['struct']}.{e['old']}: no declaration found (a scan of the wrong tree, a member that is already renamed, or the owner is not {e['struct']})")
        elif e["source"] == PV.CLASS and offsets:
            got = offsets.get(f"{e['struct']}.{e['old']}")
            if got is not None and got != e["offset"]:
                problems.append(f"{e['struct']}.{e['old']}: the plan says offset 0x{e['offset']:x}, the compiler says 0x{got:x}")
    if problems:
        raise FieldError("; ".join(problems))


def set_tags(text, plan, decls, registered_old):
    """The file TEXT (latin-1) with the field tags of `plan` set on the declaration lines of `decls` ({(struct, old): [(file, line)]},
    the lines of THIS file only): provisional -> the trailing tag, a rename away from a provisional field (`registered_old`: {(struct, old)}) -> no tag."""
    lines = FS.split_keepends(text)
    for e in plan:
        key = (e["struct"], e["old"])
        for line in decls.get(key, ()):
            if e["source"] == PV.CLASS:
                lines[line - 1] = PV.set_field_tag_line(lines[line - 1], e["unsure"])
            elif key in registered_old:
                lines[line - 1] = PV.set_field_tag_line(lines[line - 1], None)
    return "".join(lines)


def registry_text(raw, plan, registered_old):
    """config/field_sources.txt TEXT after the plan: the lines of the renamed fields in `registered_old` go, a provisional entry adds its line;
    the entry lines are sorted by struct, offset, name; the header comment stays (a new file gets HEADER). -> new text."""
    eol = "\r\n" if "\r\n" in raw else "\n"
    comments, entries = [], []
    for ln in raw.splitlines():
        if not ln.strip():
            continue
        if ln.lstrip().startswith("#"):
            comments.append(ln)
            continue
        m = PV.FIELD_LINE.match(ln.strip())
        if not m:
            raise FieldError(f"config/field_sources.txt: not a field line: {ln[:60]!r}")
        entries.append(((m.group("struct"), int(m.group("offset"), 16), m.group("name")), ln.strip()))
    entries = [(k, ln) for k, ln in entries if (k[0], k[2]) not in registered_old]
    for e in plan:
        if e["source"] == PV.CLASS:
            entries.append(((e["struct"], e["offset"], e["new"]), PV.field_registry_line(e["struct"], e["offset"], e["new"], *(PV.parse_evidence(e["reason"])[k] for k in ("why", "unsure", "missing")))))
    seen = {}
    for k, ln in entries:
        if (k[0], k[2]) in seen:
            raise FieldError(f"config/field_sources.txt would hold {k[0]}.{k[2]} twice")
        seen[(k[0], k[2])] = ln
    body = [ln for _k, ln in sorted(entries)]
    return eol.join((comments or HEADER) + body) + eol


def nprov_entries(plan):
    return sum(1 for e in plan if e["source"] == PV.CLASS)


def duplicate_members(texts, owners):
    """-> [(owner, member)] repeated in a definition of one of `owners` in the new TEXTS ({relative path: latin-1 text})."""
    bodies, macros = [], {}
    for rel, text in texts.items():
        bodies += FS.scan_text(text, rel)
    for b in bodies:
        if b.kind == "macro":
            macros.setdefault(b.tag, b)
    out = []
    for b in bodies:
        if b.kind != "macro" and b.owner in owners:
            seen = set()
            for m in FS.members_with_macros(b, macros):
                if m.name in seen:
                    out.append((b.owner, m.name))
                seen.add(m.name)
    return out


def build(plan, scan_result, root=REPO, allow_decl_mismatch=False):
    """The outputs of one field run, IN MEMORY (nothing is written): -> (texts {relative path: new latin-1 text}, new config/field_sources.txt text,
    its old text, counts, decls, skipped, registered_old). Raises FieldError. `root` is the checkout the scan was made on (read, never written)."""
    root = Path(root)
    registry = root / "config" / "field_sources.txt"
    files, decls, skipped, counts = apply_hits(plan, scan_result, root, True)
    files, decls, resolved = macro_declarations(plan, decls, files, root)
    unresolved = [s for s in skipped if (s[1], s[2]) not in resolved]
    if unresolved and not allow_decl_mismatch:
        raise FieldError("declaration hits that are not the old name and not a macro field list: "
                         + ", ".join(f"{r} {o}.{n}" for r, o, n in unresolved[:6]) + " (--allow-decl-mismatch skips them)")
    skipped = unresolved
    check_plan_against_scan(plan, decls, scan_result.get("offsets"))
    reg_raw = registry.read_bytes().decode("latin-1") if registry.is_file() else ""
    old_registry = {(e.struct, e.name) for e in PV.read_field_registry(registry)[0]}
    registered_old = {(e["struct"], e["old"]) for e in plan if (e["struct"], e["old"]) in old_registry}
    texts = {}
    for rel, data in files.items():
        by_file = {k: [(r, ln) for r, ln in v if r == rel] for k, v in decls.items()}
        texts[rel] = set_tags(data.decode("latin-1"), plan, {k: [ln for _r, ln in v] for k, v in by_file.items()}, registered_old)
    dup = duplicate_members(texts, {e["struct"] for e in plan})
    if dup:
        # a duplicate the files already had (the same member name in two arms of nested unions) is not made by this run
        before = {rel: (root / rel).read_bytes().decode("latin-1") for rel in texts if (root / rel).is_file()}
        known = set(duplicate_members(before, {e["struct"] for e in plan}))
        dup = [d for d in dup if d not in known]
    if dup:
        raise FieldError("a new name is already a member of the struct: " + ", ".join(f"{o}.{m}" for o, m in sorted(set(dup))))
    new_registry = registry_text(reg_raw, plan, registered_old) if (reg_raw or nprov_entries(plan)) else reg_raw
    return texts, new_registry, reg_raw, counts, decls, skipped, registered_old


def run_gate(cmd):
    return subprocess.run([sys.executable, *cmd], cwd=REPO, capture_output=True, text=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("plan")
    ap.add_argument("--scan", help="a scan JSON (names/_fields_apply2/f1_scan.py, or this tool's --save-scan) instead of running libclang")
    ap.add_argument("--save-scan", metavar="FILE", help="write the scan result here")
    ap.add_argument("-j", type=int, default=4, help="libclang worker processes")
    ap.add_argument("--only", default="", help="scan only the units whose path contains this text (a test aid)")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--allow-decl-mismatch", action="store_true",
                    help="also skip a declaration hit that is not the old name and that no macro field list explains (a declaration written in a macro "
                         "argument: edit it by hand). A member declared in a #define field list is found by itself")
    ap.add_argument("--commit", metavar="MESSAGE", help="commit the result; {n} is the number of entries")
    ap.add_argument("--allow", nargs="*", default=None, metavar="PATH",
                    help="the paths this run may write (default: exactly the files it built); a built path outside the list stops the run before the first write")
    args = ap.parse_args(argv)
    try:
        plan = load_plan(args.plan)
        scan_result = json.loads(Path(args.scan).read_text(encoding="utf-8")) if args.scan else scan(plan, REPO, args.j, args.only)
        if args.save_scan:
            Path(args.save_scan).write_text(json.dumps(scan_result), encoding="utf-8")
        if scan_result.get("fail"):
            print(f"rename_fields: {len(scan_result['fail'])} unit(s) failed to parse, first: {scan_result['fail'][0]}", file=sys.stderr)
            return 2
        texts, new_registry, reg_raw, counts, decls, skipped, registered_old = build(plan, scan_result, REPO, args.allow_decl_mismatch)
    except (FieldError, OSError, ValueError) as exc:
        print(f"rename_fields: {exc}", file=sys.stderr)
        return 2
    touched = sorted(texts)
    nprov = nprov_entries(plan)
    print(f"{len(plan)} member(s) ({nprov} provisional, {len(registered_old)} leaving the registry); "
          f"{sum(d + u for d, u in counts.values())} occurrences ({len({s for v in decls.values() for s in v})} declaration lines) in {len(touched)} files")
    for rel in touched:
        print("  ", rel)
    for rel, own, old in skipped:
        print(f"SKIPPED declaration (macro argument): {rel} {own}.{old}")
    if args.dry_run:
        return 0                       # every output is still text in `texts` / `new_registry`: nothing was written
    tree = txn.Tree(REPO)
    try:
        for rel, text in texts.items():
            tree.set_text(rel, text, "latin-1")
        if new_registry.encode("latin-1") != reg_raw.encode("latin-1"):
            tree.set_text("config/field_sources.txt", new_registry, "latin-1")
    except txn.EncodeError as exc:
        print(f"rename_fields: {exc}", file=sys.stderr)
        return 2

    def name_audit():
        result = run_gate(["tools/name_audit.py", "--gate"])
        return result.returncode == 0, result.stdout

    allow = args.allow if args.allow is not None else sorted(tree.changed())
    ok, _written, detail = txn.run_checked(tree, allow, [("tools/name_audit.py", name_audit)])
    if not ok:
        print(detail, file=sys.stderr)
        return 1
    if args.commit:
        RN.run(["git", "add", "-A", *touched, "config/field_sources.txt"])
        body = "\n".join(f"{e['struct']}.{e['old']} -> {e['new']}" for e in plan[:80])
        res = RN.run(["git", "commit", "-q", "-m", args.commit.replace("{n}", str(len(plan))), "-m", body])
        print(res.stdout.strip(), res.stderr.strip())
        print(RN.run(["git", "log", "--oneline", "-1"]).stdout.strip())
    return 0


if __name__ == "__main__":
    sys.exit(main())
