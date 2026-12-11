#!/usr/bin/env python3
"""Rename address-spelled placeholder globals (`DAT_00123456`, `D_00123456`) to real names, with provenance.

The data half of the naming work (docs/naming.md, "Giving placeholders names"; tools/rename.py is the function half).
A plan entry names one object by its start address; the tool renames every spelling of that address in src/ and
include/, registers the name (config/symbols_recovered.txt, `type:data`, with the object's size when the plan says
it) and the evidence (config/name_sources.txt), proves nothing but names moved, and commits.

    python tools/verify.py --json build/verify.json          # the baseline the rows are compared with
    python tools/rename_data.py PLAN.json --commit "{n} string objects named from their contents"
    python tools/rename_data.py PLAN.json --dry-run

PLAN.json is a list of

    {"addr": "006787e8", "new": "s2dDrawBeginTaskName", "source": "file-literal", "size": 14,
     "reason": "retail string \\"2D Draw Begin\\" passed to kwlnTaskInit as the task name"}

`source` is a docs/naming.md class (default `inferred`), `size` the object's size in bytes (optional, written as
`size:0x..`), `reason` the evidence column of the name_sources line.

A PROVISIONAL entry (a reviewed MEDIUM name, docs/naming.md "Provisional names") carries `"source": "provisional"`, `"lane": "<review lane>"`
and the three parts of the doubt (`"why"`, `"unsure"`, `"missing"`, or `"reason"` in the registry form `provisional: <why>; unsure: <..>;
missing: <..>`), and may carry `"file"`: the run also appends `name addr provisional medium <lane>` to config/name_reviewed.txt and puts the
tag `// Provisional name: <unsure>` on the line directly above ONE declaration of the object (the definition in a `.c` file, else the owner
header's declaration, else the first extern; `"file"` chooses it). An object with no file-scope declaration in the files the run touches is
a failed entry (nothing is written).

What a run does, and where it stops (it restores only what it touched):

 1. every identifier that spells the address as `DAT_`/`D_` (any hex case) or as a gp placeholder
    (`fGpffff81f8`: `_gp` plus the offset, tools/symnames.py) becomes the new name in code, `#define`
    bodies and comments; the registry line of the placeholder, if there is one, is replaced by the name's line;
 2. an entry whose address is referenced from a file in config/rename_exclude.txt, or whose new name is already in
    use at another address, is skipped and reported;
 3. every touched .c file is verified through its unit (tools/verify.py) and compared with the baseline report: a
    MATCH row must stay MATCH at the same normalized_diff;
 4. the name_sources lines are appended; name_audit, name_dupes and defuse gates must pass;
 5. with --commit the touched files and the two config files are committed.

Exit status: 0 done (or nothing to do), 1 a check failed (touched files restored), 2 a bad plan.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import rename as RN  # noqa: E402
import symnames as SN  # noqa: E402

REPO = RN.REPO
RECOVERED = REPO / "config" / "symbols_recovered.txt"
DATA_PLACEHOLDER = re.compile(r"^(?:(?:DAT|D)_[0-9A-Fa-f]{8}|[a-z]{1,2}Gp[0-9a-f]{8})$")
REG_LINE = re.compile(r"^\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0x[0-9A-Fa-f]+)")


def scan(plan, texts, exclude, registered):
    import name_dupes as D

    want = {p["addr"]: p["new"] for p in plan}
    news = {p["new"]: int(p["addr"], 16) for p in plan}
    spellings, users, collisions = {}, {}, []
    for rel, text in texts.items():
        for _s, _e, name, region in D.iter_identifiers(text):
            if region == "marker":
                continue
            if region == "code" and name in news and (name, news[name]) not in registered:
                collisions.append((rel, name))
            if DATA_PLACEHOLDER.match(name):
                a = SN.name_address(name)  # the digits of DAT_/D_, `_gp` plus the offset of a gp spelling
                key = f"{a:08x}" if a is not None else None
                if key in want:
                    spellings[name] = want[key]
                    if RN.is_excluded(rel, exclude):
                        users.setdefault(want[key], set()).add(rel)
    kept, skipped = [], []
    for entry in plan:
        if entry["new"] in users:
            skipped.append({"addr": entry["addr"], "new": entry["new"], "files": sorted(users[entry["new"]])})
        else:
            kept.append(entry)
    keep = {p["new"] for p in kept}
    return kept, {o: n for o, n in spellings.items() if n in keep}, skipped, collisions


def update_registry(kept):
    """Drop the placeholder lines of the addresses and add the name lines. -> (lines removed, lines added)."""
    raw = RECOVERED.read_bytes().decode("latin-1")
    eol = "\r\n" if "\r\n" in raw else "\n"
    addrs = {int(p["addr"], 16): p for p in kept}
    out, removed = [], 0
    for line in raw.splitlines():
        m = REG_LINE.match(line)
        if m and "type:data" in line and int(m.group(2), 16) in addrs and DATA_PLACEHOLDER.match(m.group(1)):
            removed += 1
            continue
        out.append(line)
    have = {m.group(1) for m in map(REG_LINE.match, out) if m}
    added = []
    for p in kept:
        if p["new"] in have:
            continue
        size = f" size:0x{p['size']:x}" if p.get("size") else ""
        added.append(f"{p['new']} = 0x{int(p['addr'], 16):08x}; // type:data{size}")
    RECOVERED.write_bytes((eol.join(out + added) + eol).encode("latin-1"))
    return removed, len(added)


def restore(files):
    RN.run(["git", "checkout", "-q", "--", *files, "config/name_sources.txt", "config/symbols_recovered.txt", "config/name_reviewed.txt"])


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("plan")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--commit", metavar="MESSAGE")
    ap.add_argument("--baseline", default=str(RN.BASELINE))
    ap.add_argument("--exclude-file", default=str(RN.EXCLUDE_FILE))
    ap.add_argument("--only", help="comma-separated addresses: run just these entries")
    args = ap.parse_args(argv)
    try:
        plan = RN.load_plan(args.plan)
    except RN.PlanError as exc:
        print(f"rename_data: bad plan: {exc}", file=sys.stderr)
        return 2
    if args.only:
        only = {a.lower().removeprefix("0x").zfill(8) for a in args.only.split(",")}
        plan = [p for p in plan if p["addr"] in only]
    import name_dupes as D

    texts = RN.source_texts()
    registered = {(e.name, e.addr) for e in D.read_registry()}
    exclude = RN.read_exclude(args.exclude_file)
    kept, mapping, skipped, collisions = scan(plan, texts, exclude, registered)
    if collisions:
        print("rename_data: a new name is already in use:", sorted(set(collisions))[:10], file=sys.stderr)
        return 2
    for s in skipped:
        print(f"SKIPPED (referenced from a file a lane is editing): {s['addr']} {s['new']} {s['files']}")
    new_to_old = {}
    for old, new in mapping.items():
        new_to_old.setdefault(new, []).append(old)
    kept = [p for p in kept if p["new"] in new_to_old]
    if not kept:
        print("nothing to rename")
        return 0
    changed, counts = RN.rewrite(texts, mapping)
    for p in kept:
        p["kind"] = "data"
    try:
        changed = RN.data_tag_edits(kept, texts, changed)
    except ValueError as exc:
        print(f"rename_data: cannot place a provisional data tag: {exc}", file=sys.stderr)
        return 2
    print(f"{len(kept)} objects; {sum(counts.values())} occurrences in {len(changed)} files")
    for path in changed:
        print("  ", path)
    if args.dry_run:
        return 0
    for path, text in changed.items():
        (REPO / path).write_bytes(text.encode("latin-1"))
    touched = sorted(changed)
    removed, added = update_registry(kept)
    print(f"symbols_recovered: -{removed} placeholder line(s), +{added}")
    try:
        problems = RN.check_units([p for p in touched if p.endswith(".c")], args.baseline)
    except Exception as exc:
        restore(touched)
        print(f"rename_data: the unit check crashed ({exc!r}); files restored", file=sys.stderr)
        return 1
    if problems:
        for line in problems:
            print("CHECK FAILED:", line)
        restore(touched)
        return 1
    print("rows unchanged in", len([p for p in touched if p.endswith('.c')]), "units")
    lines = RN.register(kept)
    print(f"name_sources: +{len(lines)}")
    ledger_rows = RN.register_ledger(kept)
    if ledger_rows:
        print(f"name_reviewed: +{len(ledger_rows)} provisional row(s)")
    for gate in RN.GATES:
        result = RN.run([sys.executable, *gate])
        print(gate[0], "rc", result.returncode)
        if result.returncode:
            print(result.stdout.strip()[-800:])
            restore(touched)
            return 1
    if args.commit:
        message = args.commit.replace("{n}", str(len(kept)))
        RN.run(["git", "add", "-A", *touched, "config/name_sources.txt", "config/symbols_recovered.txt",
                *(["config/name_reviewed.txt"] if ledger_rows else [])])
        body = "\n".join(f"{p['addr']} {p['new']}" for p in kept[:100])
        result = RN.run(["git", "commit", "-q", "-m", message, "-m", body])
        print(result.stdout.strip(), result.stderr.strip())
        print(RN.run(["git", "log", "--oneline", "-1"]).stdout.strip())
    return 0


if __name__ == "__main__":
    sys.exit(main())
