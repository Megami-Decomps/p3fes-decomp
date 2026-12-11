#!/usr/bin/env python3
"""Rename address-spelled placeholder functions to real names, with provenance, one file at a time.

The naming campaign (docs/naming.md) gives a placeholder function (`FUN_00123456`, `func_00123456`) a real name
only when there is evidence for it. This tool is the mechanical half: it applies a reviewed plan to src/ and
include/, checks that nothing but names moved, registers the evidence and commits.

    python tools/verify.py --json build/verify.json          # the baseline the rows are compared with
    python tools/rename.py PLAN.json FILE.c --commit "{stem}: {n} names from task-name strings"
    python tools/rename.py PLAN.json FILE.c --dry-run         # what would change, and what is skipped

PLAN.json is a list; every entry names one function by its marker address:

    {"addr": "003c2350", "new": "comuTimerCreateRevMailSeqTask", "file": "src/comuTimerSequence.c",
     "source": "inferred", "reason": "inferred: creates the \\"RevMailSeq\\" task with kwlnTaskCreate"}

`file` is the file that defines the function; one run handles the entries of one file (`FILE.c`), so a commit is
one file. A PROVISIONAL entry (a reviewed MEDIUM name, docs/naming.md "Provisional names") carries `"source": "provisional"`,
`"lane": "<review lane>"` and the three parts of the doubt, either as `"reason"` in the registry form
(`provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>`) or as separate `"why"`, `"unsure"` and
`"missing"` strings; the run writes the registry line, appends `name addr provisional medium <lane>` to config/name_reviewed.txt
and inserts the `// Provisional name: <unsure>` tag on the line directly above the function's `// FUN_` marker. A DATA entry (an address
with no `// FUN_` marker in src/, or `"kind": "data"`) names a global or static object: it needs `"old"` (the name the object has now: a
`DAT_` / `D_` placeholder or a real name; tools/rename_data.py is the tool for a placeholder with no other name), its tag goes on the line
directly above ONE declaration (the definition in a `.c` file, else the header's declaration, else the first extern; `"file"` chooses the
file), and the run registers the object in config/symbols_recovered.txt (`name = 0xADDR; // type:data[ size:0xN]`: the linker and
`name_audit` resolve a named object through that line; an `old` registration is renamed in place, a placeholder's line is replaced, an
object with no line gets one; `"size"` is optional). Renaming a provisional name away (`old`) to a normal class removes its tag. An entry may carry `"old": "<identifier>"`: the name the function, object or type has NOW (a real name, not a
placeholder). Every spelling of it (code, `#define` bodies, comments of src/ and include/) becomes `new` together with the
placeholder spellings of the address, its registration in config/symbols_recovered.txt and config/symbol_addrs.txt
moves to the new name, its config/name_sources.txt line is replaced by the new one, and a swap or a chain is fine
(`old` of one entry may be `new` of another one of the same run: the rewrite is one pass over the tokens). `source` is a docs/naming.md class (default `inferred`) and `reason` is the evidence column of the new
config/name_sources.txt line; a name that already has a line there (a registered name the definition did not use
yet) gets none. A reason names no placeholder function: it would go stale at the next rename.

What a run does, in order, and where it stops (restoring only the files it touched):

 1. every identifier that spells the address as `FUN_`/`func_` (any hex case, nothing after the digits) becomes the
    new name in code, `#define` bodies and comments of src/ and include/; `// FUN_XXXXXXXX` markers and strings
    never change (tools/name_dupes.py's identifier scanner);
 2. the new name must not be in use already unless the registry (config/symbol_addrs.txt,
    config/symbols_recovered.txt) registers it at this very address, or it is the `old` name of an entry of the run;
 3. an entry whose placeholder is referenced from a file listed in config/rename_exclude.txt (a lane that is
    editing it right now) is skipped, not renamed: the skip report names the entry and the files, and is written
    to build/rename_skipped.json;
 4. every touched .c file is verified through its including unit (tools/verify.py) and compared with the baseline
    report (`--no-unit-check` skips this step: the caller verifies the units on a build host, as the names-batch4 lane
    did on the Linux box): a MATCH row must stay MATCH at the same normalized_diff. A rename that joins two spellings can expose
    a prototype conflict (the old spellings had two declarations): that shows up here or in the defuse gate, and
    is a prototype job, not a naming one;
 5. the name_sources lines are appended (the line of an `old` name goes), the registry follows (the lines of
    config/symbols_recovered.txt that register a placeholder of a renamed address go, an `old` registration takes the
    new name in both registry files), the other config lists that spell a renamed identifier (allowlists keyed by
    function name, proto_conflicts_baseline.txt, the reasons of other name_sources lines) are rewritten, and the
    twin-group line of a renamed address leaves config/name_twins_allowlist.txt (the other config lists follow every
    spelling of the address, `FUN_`/`func_` in any hex case, not only the spellings the code used: a baseline keyed
    `func_001749a0` follows a rename of a unit that spelled `FUN_001749a0`; config/proto_conflicts_baseline.txt keeps
    its sort order); then `name_audit.py --gate`,
    `name_dupes.py --gate` and `defuse_check.py --gate` must pass;
 6. with --commit the touched files and name_sources.txt are committed; `{n}` and `{stem}` in the message become
    the number of names and the file's stem.

Exit status: 0 done (or nothing to do), 1 a check failed (the touched files are restored), 2 a bad plan.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import provisional as PV  # noqa: E402

REPO = Path(__file__).resolve().parents[1]
EXCLUDE_FILE = REPO / "config" / "rename_exclude.txt"
SOURCES = REPO / "config" / "name_sources.txt"
LEDGER = REPO / "config" / "name_reviewed.txt"
SKIP_REPORT = REPO / "build" / "rename_skipped.json"
BASELINE = REPO / "build" / "verify.json"
IDENT = re.compile(r"^[A-Za-z_]\w*$")
C_KEYWORDS = {
    "if", "else", "for", "while", "do", "switch", "case", "default", "return", "break", "continue", "goto", "sizeof",
    "typedef", "struct", "union", "enum", "static", "extern", "const", "volatile", "void", "char", "short", "int",
    "long", "float", "double", "signed", "unsigned", "register", "auto", "inline",
}
# the placeholder spelling of an address: FUN_/func_, any hex case, nothing after the eight digits
PLACEHOLDER = re.compile(r"^(?:FUN|func)_([0-9A-Fa-f]{8})$")
MARKER = re.compile(r"(?m)^[ \t]*//[ \t]*FUN_([0-9A-Fa-f]{8})\b")


class PlanError(ValueError):
    """The plan is malformed: a bad identifier, a repeated name or a repeated address."""


def load_plan(path, allow_provisional=True):
    plan = json.loads(Path(path).read_text(encoding="utf-8"))
    news, addrs, olds = {}, {}, set()
    for entry in plan:
        entry["addr"] = entry["addr"].lower().removeprefix("0x").zfill(8)
        entry.setdefault("source", "inferred")
        if entry.get("kind") not in (None, "func", "data"):
            raise PlanError(f"{entry.get('new')}: \"kind\" is func or data, not {entry['kind']!r}")
        if entry["source"] == PV.CLASS:
            check_provisional_entry(entry, allow_provisional)
        if not IDENT.match(entry["new"]) or entry["new"] in C_KEYWORDS:
            raise PlanError(f"bad identifier {entry['new']!r}")
        if entry["new"] in news:
            raise PlanError(f"duplicate new name {entry['new']}: {news[entry['new']]} and {entry['addr']}")
        if entry["addr"] in addrs:
            raise PlanError(f"duplicate address {entry['addr']}")
        old = entry.get("old")
        if old is not None:
            if not IDENT.match(old) or old in C_KEYWORDS or old == entry["new"]:
                raise PlanError(f"bad old identifier {old!r} for {entry['new']}")
            if old in olds:
                raise PlanError(f"duplicate old name {old}")
            olds.add(old)
        news[entry["new"]] = entry["addr"]
        addrs[entry["addr"]] = entry["new"]
    return plan


def check_provisional_entry(entry, allowed=True):
    """A provisional plan entry carries its parts (`reason` in the registry form, or `why` + `unsure` + `missing`) and a `lane`;
    its `reason` becomes the registry evidence and `unsure` the tag text. Raises PlanError."""
    if not allowed:
        raise PlanError(f"{entry.get('new')}: provisional entries are not accepted here")
    if entry.get("reason") and not all(entry.get(k) for k in ("why", "unsure", "missing")):
        parts = PV.parse_evidence(entry["reason"])
    else:
        parts = {k: PV.norm(entry.get(k, "")) for k in ("why", "unsure", "missing")}
    if parts is None:
        raise PlanError(f"{entry.get('new')}: a provisional reason is `provisional: <why>; unsure: <..>; missing: <..>`")
    problems = PV.part_problems(parts)
    if problems:
        raise PlanError(f"{entry.get('new')}: " + "; ".join(problems))
    lane = str(entry.get("lane", "")).strip()
    if not lane or len(lane.split()) != 1:
        raise PlanError(f"{entry.get('new')}: a provisional entry needs a one-word \"lane\" (the review lane: ledger row `provisional medium <lane>`)")
    try:
        entry["reason"] = PV.format_evidence(parts["why"], parts["unsure"], parts["missing"])
    except ValueError as exc:
        raise PlanError(f"{entry.get('new')}: {exc}")
    entry["unsure"] = PV.norm(parts["unsure"])
    entry["lane"] = lane


def read_exclude(path=EXCLUDE_FILE):
    """Path fragments of the files a lane is editing right now (one per line, `#` comments)."""
    out = []
    if Path(path).is_file():
        for line in Path(path).read_text(encoding="utf-8").splitlines():
            line = line.split("#", 1)[0].strip()
            if line:
                out.append(line)
    return out


def is_excluded(rel, exclude):
    return any(fragment in rel for fragment in exclude)


def scan(plan, texts, exclude, registered=frozenset()):
    """Decide what the plan renames.

    texts: {relative path: file text}. registered: {(name, address)} of the registry. A plan entry with an `old`
    name renames that identifier too (a new name that is the `old` of another entry is no collision). Returns
    (plan kept, mapping {placeholder spelling: new name}, skipped [{addr, new, files}], collisions [(file, name)])."""
    import name_dupes as D

    want = {p["addr"]: p["new"] for p in plan}
    news = {p["new"]: int(p["addr"], 16) for p in plan}
    olds = {p["old"]: p["new"] for p in plan if p.get("old")}
    spellings, users = {}, {}
    collisions = []
    for rel, text in texts.items():
        for _start, _end, name, region in D.iter_identifiers(text):
            if region == "marker":
                continue
            if region == "code" and name in news and name not in olds and (name, news[name]) not in registered:
                collisions.append((rel, name))
            if name in olds:
                spellings[name] = olds[name]
                if is_excluded(rel, exclude):
                    users.setdefault(olds[name], set()).add(rel)
                continue
            m = PLACEHOLDER.match(name)
            if m and m.group(1).lower() in want:
                spellings[name] = want[m.group(1).lower()]
                if is_excluded(rel, exclude):
                    users.setdefault(want[m.group(1).lower()], set()).add(rel)
    kept, skipped = [], []
    for entry in plan:
        if entry["new"] in users:
            skipped.append({"addr": entry["addr"], "new": entry["new"], "files": sorted(users[entry["new"]])})
        else:
            kept.append(entry)
    keep_names = {p["new"] for p in kept}
    mapping = {old: new for old, new in spellings.items() if new in keep_names}
    return kept, mapping, skipped, collisions


def source_texts(root=REPO):
    import name_dupes as D

    out = {}
    for path in D.source_files(root):
        out[path.relative_to(root).as_posix()] = path.read_bytes().decode("latin-1")
    return out


def rewrite(texts, mapping):
    """-> {relative path: new text} for the files the mapping changes, and the count per spelling."""
    import name_dupes as D

    changed, counts = {}, {}
    for rel, text in texts.items():
        new, found = D.rename_in_text(text, mapping)
        if found:
            changed[rel] = new
            for name, n in found.items():
                counts[name] = counts.get(name, 0) + n
    return changed, counts


def run(args, **kw):
    return subprocess.run(args, cwd=REPO, capture_output=True, text=True, **kw)


def markers(text):
    return {m.group(1).lower() for m in MARKER.finditer(text)}


def rows_for(report, addrs):
    out = {}
    for row in report["results"]:
        addr = row["addr"]
        addr = f"{addr:08x}" if isinstance(addr, int) else addr.lower()
        if addr in addrs:
            out[addr] = (row["status"], row.get("normalized_diff"))
    return out


def check_units(files, baseline_path=BASELINE):
    """Verify each touched .c through its including unit; -> list of problems (empty: status-identical)."""
    baseline = json.loads(Path(baseline_path).read_text(encoding="utf-8"))
    problems = []
    for rel in files:
        text = (REPO / rel).read_bytes().decode("latin-1")
        addrs = markers(text)
        if not addrs:
            continue
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "verify.json"
            run([sys.executable, "tools/verify.py", "--json", str(out), rel])
            if not out.is_file():
                problems.append(f"{rel}: verify.py wrote no report")
                continue
            new = rows_for(json.loads(out.read_text(encoding="utf-8")), addrs)
        old = rows_for(baseline, addrs)
        if len(new) < len(old):
            problems.append(f"{rel}: {len(old) - len(new)} rows missing (compile error?)")
            continue
        for addr, (status, nd) in old.items():
            if status == "MATCH" and new.get(addr) != ("MATCH", nd):
                problems.append(f"{rel}: {addr} {status} nd{nd} -> {new.get(addr)}")
    return problems


def register(applied):
    """Append the name_sources lines of the names that have none yet; the line of an `old` name goes. -> the lines."""
    raw = SOURCES.read_bytes().decode("latin-1")
    eol = "\r\n" if "\r\n" in raw else "\n"
    if not raw.endswith("\n"):
        raw += eol
    gone = {p["old"] for p in applied if p.get("old")}
    if gone:
        keep = [ln for ln in raw.splitlines(True) if ln.startswith("#") or ln.split(" ", 1)[0] not in gone]
        raw = "".join(keep)
    have = {line.split(" ", 1)[0] for line in raw.splitlines() if line and not line.startswith("#")}
    lines = [f"{p['new']} {p['addr']} {p['source']} {p['reason']}" for p in applied if p["new"] not in have]
    SOURCES.write_bytes((raw + "".join(line + eol for line in lines)).encode("latin-1"))
    return lines


def register_ledger(applied):
    """Append the config/name_reviewed.txt rows of the provisional entries (`name addr provisional medium <lane>`). -> the rows."""
    rows = [PV.ledger_line(p["new"], p["addr"], p["lane"]) for p in applied if p["source"] == PV.CLASS]
    if rows:
        PV.append_ledger(rows, LEDGER)
    return rows


def provisional_olds(applied, path=None):
    """{old name} of the entries that rename a name whose registry class is provisional now."""
    olds = {p["old"] for p in applied if p.get("old")}
    out = set()
    path = path or SOURCES
    if olds and Path(path).is_file():
        for line in Path(path).read_bytes().decode("latin-1").splitlines():
            parts = line.split(None, 3)
            if len(parts) >= 3 and parts[0] in olds and parts[2] == PV.CLASS:
                out.add(parts[0])
    return out


def apply_tags(text, applied, olds_provisional):
    """The defining file's TEXT with the provisional tags of this run: set for a provisional entry, removed for an entry that renames a
    provisional name to a normal class. -> new text."""
    for p in applied:
        addr = int(p["addr"], 16)
        if p["source"] == PV.CLASS:
            text, _ = PV.set_tag(text, addr, p["unsure"])
        elif p.get("old") in olds_provisional:
            text, _ = PV.set_tag(text, addr, None)
    return text


DATA_REGION = 0x005A0000                 # tools/readability.py RODATA start: the retail image's data begins here


def entry_kind(entry, fun_addrs):
    """`func` or `data`: the entry's `kind`, else `data` when its address lies in the retail data region (0x5a0000 and above, where no
    `// FUN_` marker of src/ stands) and `func` otherwise (so a function, or a type renamed through an `old` entry, stays what it was)."""
    if entry.get("kind") in ("func", "data"):
        return entry["kind"]
    return "data" if int(entry["addr"], 16) >= DATA_REGION and entry["addr"] not in fun_addrs else "func"


def data_tag_edits(kept, texts, changed):
    """The data tags of this run: a provisional data entry gets its `// Provisional name:` line directly above ONE declaration of the
    object (an existing tag of the object, e.g. its `old` name's, is replaced where it is; else the definition in a .c file, else the
    header's declaration, else the first extern: provisional.pick_declaration, restricted to the entry's `file`), an entry of a normal class
    loses the tags the object has (a provisional `old` name renamed away). `texts`: the sources before the rename, `changed`: the renamed
    texts. -> {relative path: new text} for every file that differs from `texts` (the renamed files included). Raises ValueError when a
    provisional object has no declaration in the files the run touches."""
    import field_scan as FS

    cur = dict(changed)
    cand = set(changed) | {p["file"] for p in kept if p.get("file") in texts}

    def text_of(rel):
        return cur.get(rel, texts[rel])

    for p in kept:
        if p.get("kind") != "data":
            continue
        name = p["new"]
        have = []
        for rel in sorted(cand):
            t = text_of(rel)
            if name in t:
                have += [(rel, tag["line"]) for tag in PV.scan_data_tags(FS.split_plain(t), {name})]
        if p["source"] != PV.CLASS:
            for rel, line in reversed(have):
                cur[rel], _ = PV.remove_tag_line(text_of(rel), line)
            continue
        if have:
            rel, line = have[0]
            cur[rel], _ = PV.set_decl_tag(text_of(rel), line + 1, p["unsure"])
            for rel2, line2 in reversed(have[1:]):
                cur[rel2], _ = PV.remove_tag_line(text_of(rel2), line2)
            continue
        decls = []
        for rel in sorted(cand):
            t = text_of(rel)
            if name in t:
                decls += [d for d in FS.file_scope_declarations(t, rel) if d.name == name]
        d = PV.pick_declaration(decls, p.get("file"))
        if d is None:
            raise ValueError(f"no file-scope declaration of {name} in the files this run touches (a provisional data tag needs one; give \"file\")")
        cur[d.file], _ = PV.set_decl_tag(text_of(d.file), d.line, p["unsure"])
    return {rel: t for rel, t in cur.items() if t != texts.get(rel)}


DATA_PLACEHOLDER = re.compile(r"^(?:(?:DAT|D)_[0-9A-Fa-f]{8}|[a-z]{1,2}Gp[0-9a-f]{8})$")


def data_registrations(text, entries):
    """config/symbols_recovered.txt TEXT with a `name = 0xADDR; // type:data[ size:0xN]` line for every data entry that has none: the
    placeholder `type:data` lines of its address are replaced by it (the name resolves through this line; `tools/rename_data.py` does the
    same for the placeholders it renames). -> new text (the file's own line ending)."""
    eol = "\r\n" if "\r\n" in text else "\n"
    lines = text.splitlines()
    for p in entries:
        addr = int(p["addr"], 16)
        have = [i for i, ln in enumerate(lines) if (m := REG_LINE.match(ln)) and m.group("name") == p["new"]]
        if have:
            continue
        keep, old_size = [], ""
        for ln in lines:
            m = REG_LINE.match(ln)
            if m and "type:data" in ln and int(m.group("addr"), 16) == addr and DATA_PLACEHOLDER.match(m.group("name")):
                sz = re.search(r"size:0x[0-9A-Fa-f]+", ln)
                old_size = f" {sz.group(0)}" if sz else old_size
                continue
            keep.append(ln)
        lines = keep
        size = f" size:0x{p['size']:x}" if p.get("size") else old_size
        lines.append(f"{p['new']} = 0x{addr:08x}; // type:data{size}")
    out = eol.join(lines) + eol
    return out


# config files that spell identifiers, with their own rules
REGISTRY_FILES = ("config/symbols_recovered.txt", "config/symbol_addrs.txt")
TWINS_FILE = "config/name_twins_allowlist.txt"
SKIP_PROSE = {"symbol_addrs.txt", "symbols_recovered.txt", "name_sources.txt", "name_twins_allowlist.txt"}
REG_LINE = re.compile(r"^(?P<name>[A-Za-z_]\w*)(?P<rest> = 0x(?P<addr>[0-9A-Fa-f]{1,8});.*)$")


def sort_baseline(text):
    """config/proto_conflicts_baseline.txt is `function | count` in sort order (tools/proto_conflicts.py write_baseline):
    comment lines stay first, the entries are sorted again after a rename re-keyed some of them."""
    lines = text.splitlines(True)
    head = [ln for ln in lines if ln.startswith("#") or not ln.strip()]
    body = [ln for ln in lines if not (ln.startswith("#") or not ln.strip())]
    return "".join(head) + "".join(sorted(body, key=lambda ln: ln.partition("|")[0].strip()))


def retarget_config(kept, mapping, root=REPO):
    """-> {relative path: new text} for the config files a rename touches (nothing is written here).

    registry: an `old` registration takes the new name (both files), a placeholder registration of a renamed address
    leaves config/symbols_recovered.txt (the name resolves through the `// FUN_` marker; the splat map keeps its
    `func_` lines); name_twins_allowlist: the twin-group line of a renamed address goes (both spellings are one name
    now); every other config list, and the reasons of the other name_sources lines, spell the new name instead of the
    renamed identifier (an allowlist keyed by function name, proto_conflicts_baseline.txt)."""
    import name_dupes as D

    addrs = {int(p["addr"], 16): p for p in kept}
    olds = {p["old"]: p["new"] for p in kept if p.get("old")}
    out = {}
    for rel in REGISTRY_FILES:
        path = Path(root) / rel
        if not path.is_file():
            continue
        raw = path.read_bytes().decode("latin-1")
        lines, changed = [], False
        for line in raw.splitlines(True):
            body = line.rstrip("\r\n")
            tail = line[len(body):]
            m = REG_LINE.match(body)
            if m and m.group("name") in olds:
                line = olds[m.group("name")] + m.group("rest") + tail
                changed = True
            elif (m and rel.endswith("symbols_recovered.txt") and PLACEHOLDER.match(m.group("name"))
                  and int(m.group("addr"), 16) in addrs and m.group("name").lower().endswith(m.group("addr").lower())):
                changed = True
                continue
            lines.append(line)
        if changed:
            out[rel] = "".join(lines)
    data = [p for p in kept if p.get("kind") == "data"]
    rec = Path(root) / "config/symbols_recovered.txt"
    if data and rec.is_file():
        cur = out.get("config/symbols_recovered.txt", rec.read_bytes().decode("latin-1"))
        new = data_registrations(cur, data)
        if new != rec.read_bytes().decode("latin-1"):
            out["config/symbols_recovered.txt"] = new
    twins = Path(root) / TWINS_FILE
    if twins.is_file():
        raw = twins.read_bytes().decode("latin-1")
        keep = [ln for ln in raw.splitlines(True) if ln.startswith("#") or not ln.strip()
                or int(ln.split("|", 1)[0].strip(), 16) not in addrs]
        if len(keep) != len(raw.splitlines(True)):
            out[TWINS_FILE] = "".join(keep)
    spell = dict(mapping)
    by_addr = {p["addr"].lower(): p["new"] for p in kept}
    alts = sorted(map(re.escape, spell), key=len, reverse=True)
    if by_addr:
        # every spelling of a renamed address (FUN_/func_, any hex case): a list keyed by a spelling the code did not use
        alts.append("(?:FUN|func)_(?i:" + "|".join(sorted(by_addr)) + ")")
    word = re.compile(r"(?<![A-Za-z0-9_])(" + "|".join(alts) + r")(?![A-Za-z0-9_])")

    def respell(m):
        name = m.group(1)
        if name in spell:
            return spell[name]
        return by_addr.get(name.split("_", 1)[1].lower(), name)

    if spell or by_addr:
        for path in sorted((Path(root) / "config").glob("*.txt")):
            if path.name in SKIP_PROSE:
                continue
            raw = path.read_bytes().decode("latin-1")
            new = word.sub(respell, raw)
            if new != raw and path.name == "proto_conflicts_baseline.txt":
                new = sort_baseline(new)
            if new != raw:
                out[path.relative_to(root).as_posix()] = new
        src = Path(root) / "config" / "name_sources.txt"
        raw = src.read_bytes().decode("latin-1")
        gone = set(olds)
        lines = []
        for ln in raw.splitlines(True):
            if ln.startswith("#") or ln.split(" ", 1)[0] in gone or " " not in ln:
                lines.append(ln)
                continue
            head, rest = ln.split(" ", 1)
            lines.append(head + " " + word.sub(respell, rest))
        new = "".join(lines)
        if new != raw:
            out["config/name_sources.txt"] = new
    return out


GATES = (
    ["tools/name_audit.py", "--gate"],
    ["tools/name_dupes.py", "--gate"],
    ["tools/defuse_check.py", "--gate"],
)


def restore(files):
    if files:
        run(["git", "checkout", "-q", "--", *files, "config/name_sources.txt", *REGISTRY_FILES, TWINS_FILE])
        run(["git", "checkout", "-q", "--", "config"])


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("plan", help="PLAN.json (see the module docstring)")
    ap.add_argument("file", help="the defining file whose entries this run renames, e.g. src/comuTimerSequence.c")
    ap.add_argument("--dry-run", action="store_true", help="print what would change and what is skipped; write nothing")
    ap.add_argument("--commit", metavar="MESSAGE", help="commit the result; {n} and {stem} are filled in")
    ap.add_argument("--baseline", default=str(BASELINE), help="verify.py JSON report the rows are compared with")
    ap.add_argument("--exclude-file", default=str(EXCLUDE_FILE))
    ap.add_argument("--no-unit-check", action="store_true",
                    help="skip step 4 (the caller verifies the touched units on a build host)")
    args = ap.parse_args(argv)

    rel = Path(args.file).as_posix()
    if rel.startswith(str(REPO.as_posix())):
        rel = Path(args.file).resolve().relative_to(REPO).as_posix()
    try:
        plan = [p for p in load_plan(args.plan) if p.get("file", rel) == rel]
    except PlanError as exc:
        print(f"rename: bad plan: {exc}", file=sys.stderr)
        return 2
    exclude = read_exclude(args.exclude_file)
    if is_excluded(rel, exclude):
        print(f"rename: {rel} is in the exclude list, nothing renamed")
        return 0
    if not plan:
        print(f"rename: no entry for {rel}")
        return 0

    import name_dupes as D

    texts = source_texts()
    registered = {(e.name, e.addr) for e in D.read_registry()}
    kept, mapping, skipped, collisions = scan(plan, texts, exclude, registered)
    if collisions:
        print("rename: a new name is already in use:", sorted(set(collisions))[:10], file=sys.stderr)
        return 2
    for s in skipped:
        print(f"SKIPPED (referenced from a file a lane is editing): {s['addr']} {s['new']} {s['files']}")
    SKIP_REPORT.parent.mkdir(exist_ok=True)
    SKIP_REPORT.write_text(json.dumps(skipped, indent=1), encoding="utf-8")
    for entry in kept:
        if not any(n == entry["new"] for n in mapping.values()):
            print(f"no placeholder or old spelling of {entry['addr']} in src/ or include/ ({entry['new']})")
    if not kept:
        print("everything skipped")
        return 0
    fun_addrs = set().union(*(markers(t) for t in texts.values()))
    for entry in kept:
        entry["kind"] = entry_kind(entry, fun_addrs)
        if entry["kind"] == "data" and not entry.get("old"):
            print(f"rename: the data entry {entry['addr']} {entry['new']} has no \"old\" (the object's current name); "
                  "a DAT_/D_ placeholder with no other name is tools/rename_data.py's", file=sys.stderr)
            return 2
    changed, counts = rewrite(texts, mapping)
    olds_prov = provisional_olds(kept)
    funcs = [p for p in kept if p["kind"] == "func"]
    if any(p["source"] == PV.CLASS for p in funcs) or any(p.get("old") in olds_prov for p in funcs):
        try:
            tagged = apply_tags(changed.get(rel, texts.get(rel, "")), funcs, olds_prov)
        except ValueError as exc:
            print(f"rename: cannot place a provisional tag in {rel}: {exc}", file=sys.stderr)
            return 2
        if tagged != texts.get(rel):
            changed[rel] = tagged
    if any(p["kind"] == "data" for p in kept):
        try:
            changed = data_tag_edits(kept, texts, changed)
        except ValueError as exc:
            print(f"rename: cannot place a provisional data tag: {exc}", file=sys.stderr)
            return 2
    print(f"{len(mapping)} spellings -> {len({*mapping.values()})} names; {sum(counts.values())} occurrences in {len(changed)} files")
    for path in changed:
        print("  ", path)
    if args.dry_run:
        return 0
    for path, text in changed.items():
        (REPO / path).write_bytes(text.encode("latin-1"))
    touched = sorted(changed)
    try:
        problems = [] if args.no_unit_check else check_units([p for p in touched if p.endswith(".c")], args.baseline)
    except Exception as exc:  # a crashed check must not leave a half-renamed tree
        restore(touched)
        print(f"rename: the unit check crashed ({exc!r}); files restored", file=sys.stderr)
        return 1
    if problems:
        for line in problems:
            print("CHECK FAILED:", line)
        restore(touched)
        return 1
    if args.no_unit_check:
        print("unit check skipped (--no-unit-check)")
    else:
        print("rows unchanged in", len([p for p in touched if p.endswith('.c')]), "units")
    config_changed = retarget_config(kept, mapping)
    for rel_cfg, text in config_changed.items():
        (REPO / rel_cfg).write_bytes(text.encode("latin-1"))
        print("  config", rel_cfg)
    lines = register(kept)
    print(f"name_sources: +{len(lines)}")
    ledger_rows = register_ledger(kept)
    if ledger_rows:
        print(f"name_reviewed: +{len(ledger_rows)} provisional row(s)")
    for gate in GATES:
        result = run([sys.executable, *gate])
        print(gate[0], "rc", result.returncode)
        if result.returncode:
            print(result.stdout.strip()[-600:])
            restore(touched)
            return 1
    if args.commit:
        message = args.commit.replace("{n}", str(len(kept))).replace("{stem}", Path(rel).stem)
        run(["git", "add", "-A", *touched, "config/name_sources.txt", *config_changed, *(["config/name_reviewed.txt"] if ledger_rows else [])])
        body = "\n".join(f"{p['addr']} {p['new']}" for p in kept[:80])
        result = run(["git", "commit", "-q", "-m", message, "-m", body])
        print(result.stdout.strip(), result.stderr.strip())
        print(run(["git", "log", "--oneline", "-1"]).stdout.strip())
    return 0


if __name__ == "__main__":
    sys.exit(main())
