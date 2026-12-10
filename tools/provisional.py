#!/usr/bin/env python3
"""The PROVISIONAL name class: format, tag, checks and promotion (docs/naming.md, "Provisional names").

A provisional name is a REVIEWED, MEDIUM-confidence function name that the project applies for readability
while one fact is still missing. HIGH names stay the normal class, LOW names are not applied. The name itself
carries no marker (it stays a clean identifier); the doubt lives in three places that must agree:

  registry   config/name_sources.txt   name addr provisional provisional: <why it fits>; unsure: <what is unsure>; missing: <evidence that would settle it>
  ledger     config/name_reviewed.txt  name addr provisional medium <lane>
  tag        src/**/*.c                // Provisional name: <what is unsure>      (a one-line comment on the line directly above the
                                                                                   `// FUN_xxxxxxxx` marker, so the marker stays immediately above the
                                                                                   definition (AGENTS.md); the text is exactly the registry's `unsure:` part)

`python tools/name_audit.py --gate` fails when one of the three is missing or disagrees (`check` below). Only
functions are registry names; the same words mark a MEDIUM enumerator or `#define` constant (the enums lanes' convention, enums-6):
a comment that STARTS with `Provisional name: <what is unsure>`, trailing on the line of the enumerator, which has no registry line
or ledger row and is not checked (the census counts them: `provisional_decl_tags`).

    python tools/provisional.py list                         # every provisional name: why / unsure / missing
    python tools/provisional.py check                        # the gate's provisional checks alone
    python tools/provisional.py promote NAME --to CLASS --evidence "inferred: <reason>" --lane LANE
                                                             # new evidence was reviewed: registry class change + tag removal
                                                             # + a `right high` ledger row (docs/naming.md, "Promoting a provisional name")
    python tools/provisional.py line --name N --addr 001a2b3c --why .. --unsure .. --missing .. --lane L
                                                             # print the three lines an apply lane writes (registry, ledger, tag)

`rename.py` writes all three for a plan entry whose `source` is `provisional` (it inserts the tag, appends the registry
and ledger lines); this module is what it calls.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
SOURCES = REPO / "config" / "name_sources.txt"
LEDGER = REPO / "config" / "name_reviewed.txt"

CLASS = "provisional"                 # the config/name_sources.txt class
VERDICT = "provisional"               # the config/name_reviewed.txt verdict
CONFIDENCE = "medium"                 # ... and its confidence (HIGH is the normal class, LOW is not applied)
PROMOTED_VERDICT = ("right", "high")  # the ledger row a promotion appends
TAG_PREFIX = "// Provisional name: "
MIN_PART = 8                          # characters: a part shorter than this says nothing

MARKER = re.compile(r"^\s*//\s*FUN_([0-9A-Fa-f]{8})\b")
#: a tag on a declaration (an enumerator or a `#define` constant: the enums lanes' convention): `Provisional name: <what is unsure>`
#: starting a trailing comment (`/* .. */` or `// ..`) on the line of the name; no registry line, not checked, counted by the census
DECL_TAG = re.compile(r"(?://|/\*)[ \t]*Provisional name:[ \t]*(?P<text>\S.*?)[ \t]*(?:\*/)?[ \t]*$")
#: the exact tag line of a FUNCTION (the EOL already stripped): one space after the slashes, one after the colon, text, no trailing blank
TAG_EXACT = re.compile(r"^[ \t]*// Provisional name: (?P<text>\S(?:.*\S)?)$")
#: anything that looks like an attempt at the tag, so a mistyped one is reported instead of ignored
TAG_LOOSE = re.compile(r"^[ \t]*(?://+|/\*+|\*+)[ \t]*provisional[ \t]+name\b", re.I)
EVIDENCE = re.compile(r"^provisional:\s*(?P<why>.+?)\s*;\s*unsure:\s*(?P<unsure>.+?)\s*;\s*missing:\s*(?P<missing>.+?)\s*$")
FORWARD = re.compile(
    r"^(?:(?:just |simply |only )?(?:forwards?|calls|delegates|jumps|tail-calls|wraps)\b(?: to)?\s+"
    r"[\w:+.\-]+|(?:thin |trivial )?wrapper (?:for|of|around)\s+[\w:+.\-]+)\s*\.?\s*$", re.I)


def norm(text: str) -> str:
    """Whitespace-collapsed text: the tag and the registry's `unsure:` part are compared through this."""
    return " ".join((text or "").split())


# ---------------------------------------------------------------------------------------------- the three lines
def weak_text(text: str) -> bool:
    """A part that is not a statement: empty, shorter than MIN_PART, a forwarding note or the "no reason" placeholder."""
    t = norm(text)
    return len(t) < MIN_PART or bool(FORWARD.match(t)) or "no function-level reason" in t


def parse_evidence(evidence: str):
    """`provisional: <why>; unsure: <unsure>; missing: <missing>` -> {"why", "unsure", "missing"}, or None when it is not that shape."""
    m = EVIDENCE.match(norm(evidence))
    return {k: m.group(k) for k in ("why", "unsure", "missing")} if m else None


def format_evidence(why: str, unsure: str, missing: str) -> str:
    """The evidence column of the registry line. The parts are single-line and must survive the round trip through parse_evidence
    (so `why` holds no `; unsure:` and `unsure` no `; missing:`)."""
    text = "provisional: %s; unsure: %s; missing: %s" % (norm(why), norm(unsure), norm(missing))
    got = parse_evidence(text)
    if got != {"why": norm(why), "unsure": norm(unsure), "missing": norm(missing)}:
        raise ValueError("the parts of a provisional line must not contain `; unsure:` or `; missing:`: %r" % text)
    return text


def part_problems(parts: dict) -> list:
    """What is wrong with the three parts of a provisional line (empty list: fine)."""
    out = []
    for key in ("why", "unsure", "missing"):
        if weak_text(parts[key]):
            out.append("`%s:` is not a statement (%r)" % (key, norm(parts[key])[:60]))
    return out


def format_tag(unsure: str) -> str:
    return TAG_PREFIX + norm(unsure)


def registry_line(name: str, addr, why: str, unsure: str, missing: str) -> str:
    return "%s %08x %s %s" % (name, int(addr, 16) if isinstance(addr, str) else addr, CLASS, format_evidence(why, unsure, missing))


def ledger_line(name: str, addr, lane: str) -> str:
    return "%s %08x %s %s %s" % (name, int(addr, 16) if isinstance(addr, str) else addr, VERDICT, CONFIDENCE, lane)


# ---------------------------------------------------------------------------------------------- the ledger
def read_ledger(path=None) -> dict:
    """config/name_reviewed.txt -> {name: (addr, verdict, confidence, lane)}; the LAST row of a name is its verdict now."""
    out = {}
    path = Path(path) if path else LEDGER
    if path.is_file():
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            line = line.strip()
            if line and not line.startswith("#"):
                p = line.split()
                if len(p) >= 3:
                    p += [""] * (5 - len(p))
                    out[p[0]] = (p[1].lower(), p[2], p[3], p[4])
    return out


# ---------------------------------------------------------------------------------------------- tags in the source
def scan_tags(lines):
    """The FUNCTION tags of a file: full-line tag-like comments that belong to a function:
    [{"line": 1-based, "text": the tag text or None when malformed, "addr": the address of the `// FUN_` marker on the NEXT line (the tag
    sits directly above its marker), or None for a tag directly BELOW a marker (misplaced: it belongs above)}].
    A full-line comment that is next to no marker is the tag of an enumerator or constant (enums lanes) and is not a function tag."""
    out = []
    for i, ln in enumerate(lines):
        if not TAG_LOOSE.match(ln):
            continue
        nxt = MARKER.match(lines[i + 1]) if i + 1 < len(lines) else None
        prev = MARKER.match(lines[i - 1]) if i > 0 else None
        if not nxt and not prev:
            continue
        t = TAG_EXACT.match(ln.rstrip("\r\n"))
        out.append({"line": i + 1, "text": t.group("text") if t else None,
                    "addr": int(nxt.group(1), 16) if nxt else None, "raw": ln.strip()})
    return out


def scan_decl_tags(lines):
    """The tags of enumerators and constants: [(1-based line, text)] of every line whose trailing (or own) comment starts with
    `Provisional name: <text>` and that is not a function tag (a full-line tag next to a `// FUN_` marker)."""
    own = {t["line"] for t in scan_tags(lines)}
    out = []
    for i, ln in enumerate(lines):
        if i + 1 in own or "Provisional name:" not in ln:
            continue
        m = DECL_TAG.search(ln.rstrip("\r\n"))
        if m:
            out.append((i + 1, m.group("text")))
    return out


def source_files(root=REPO, headers=False):
    root = Path(root)
    for sub, pat in (("src", "*.c"), ("include", "*.h")):
        if sub == "include" and not headers:
            continue
        base = root / sub
        if base.is_dir():
            for path in sorted(base.rglob(pat)):
                if path.name.endswith(".match.c") or path.name.startswith(".permute_"):
                    continue
                yield path


def collect_tags(root=REPO):
    """-> ({marker address: [tag, ..]}, [misplaced tag]) over src/**/*.c (the files that carry `// FUN_` markers); a tag carries `file`,
    `line`, `text`, `addr`. A misplaced tag is one directly below its marker."""
    root = Path(root)
    owned, stray = {}, []
    for path in source_files(root):
        raw = path.read_bytes()
        if b"rovisional" not in raw and b"ROVISIONAL" not in raw:
            continue
        rel = path.relative_to(root).as_posix()
        for tag in scan_tags(raw.decode("latin-1").splitlines()):
            tag["file"] = rel
            if tag["addr"] is None:
                stray.append(tag)
            else:
                owned.setdefault(tag["addr"], []).append(tag)
    return owned, stray


def collect_decl_tags(root=REPO):
    """-> [(relative path, line, text)]: the enumerator / constant tags of src/ and include/ (informational: no registry, not checked)."""
    root = Path(root)
    out = []
    for path in source_files(root, headers=True):
        raw = path.read_bytes()
        if b"Provisional name:" not in raw:
            continue
        rel = path.relative_to(root).as_posix()
        out += [(rel, n, text) for n, text in scan_decl_tags(raw.decode("latin-1").splitlines())]
    return out


def set_tag(text: str, addr: int, unsure):
    """The file TEXT with the tag of the `// FUN_<addr>` marker set to `unsure` (inserted on the line directly above the marker, or
    replaced there), or removed when `unsure` is None. The marker's own line ending is used for a new line. -> (new text, changed)."""
    lines = text.splitlines(True)
    plain = [ln.rstrip("\r\n") for ln in lines]
    hits = [i for i, ln in enumerate(plain) if (m := MARKER.match(ln)) and int(m.group(1), 16) == addr]
    if len(hits) != 1:
        raise ValueError("%d `// FUN_%08x` markers in the file" % (len(hits), addr))
    mi = hits[0]
    has = mi > 0 and bool(TAG_LOOSE.match(plain[mi - 1]))
    eol = lines[mi][len(plain[mi]):] or "\n"
    new = None if unsure is None else format_tag(unsure) + eol
    if has:
        if new is None:
            del lines[mi - 1]
        elif lines[mi - 1] == new:
            return text, False
        else:
            lines[mi - 1] = new
    elif new is not None:
        lines.insert(mi, new)
    else:
        return text, False
    return "".join(lines), True


# ---------------------------------------------------------------------------------------------- the gate
def check(existing, found, ledger, owned, stray):
    """The provisional checks of `name_audit.py --gate`: -> [(name, message)] (empty: the registry, the ledger and the tags agree).

    existing: {name: (addr text, class, evidence)} (config/name_sources.txt); found: {name: (addr, class, evidence, kind)}
    (name_audit.collect); ledger: read_ledger(); owned / stray: collect_tags()."""
    out = []
    by_addr = {}
    for n, v in found.items():
        if v[3] == "func":
            by_addr.setdefault(v[0], n)
    prov = {n: v for n, v in existing.items() if v[1] == CLASS}
    for name, (addr_text, _src, evidence) in sorted(prov.items(), key=lambda kv: (kv[1][0], kv[0])):
        parts = parse_evidence(evidence)
        if parts is None:
            out.append((name, "registry evidence is not `provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>`"))
        else:
            out += [(name, "registry " + p) for p in part_problems(parts)]
        f = found.get(name)
        if f is None:
            out.append((name, "provisional registry line for a name that is not in the tree (a promotion or rename must replace the line)"))
        elif f[3] != "func":
            out.append((name, "provisional is for function names only (a data or field name is applied at HIGH, or stays a placeholder)"))
        else:
            addr = f[0]
            tags = owned.get(addr, [])
            if not tags:
                out.append((name, "no `%s<unsure>` tag on the line directly above `// FUN_%08x`" % (TAG_PREFIX, addr)))
            elif len(tags) > 1:
                out.append((name, "%d provisional tags for one function (%s)" % (len(tags), ", ".join("%s:%d" % (t["file"], t["line"]) for t in tags))))
            else:
                tag = tags[0]
                if tag["text"] is None:
                    out.append((name, "%s:%d: malformed tag, write exactly `%s<text>`" % (tag["file"], tag["line"], TAG_PREFIX)))
                elif parts is not None and norm(tag["text"]) != norm(parts["unsure"]):
                    out.append((name, "%s:%d: the tag text differs from the registry's `unsure:` part" % (tag["file"], tag["line"])))
        row = ledger.get(name)
        if row is None:
            out.append((name, "no config/name_reviewed.txt row (`%s`)" % ledger_line(name, addr_text, "<lane>")))
        elif (row[1].lower(), row[2].lower()) != (VERDICT, CONFIDENCE):
            out.append((name, "ledger verdict is `%s %s`, a provisional name needs `%s %s`" % (row[1], row[2], VERDICT, CONFIDENCE)))
        elif not row[3]:
            out.append((name, "the ledger row names no lane"))
        elif row[0] != addr_text.lower():
            out.append((name, "ledger address %s differs from the registry's %s" % (row[0], addr_text.lower())))
    for addr, tags in sorted(owned.items()):
        name = by_addr.get(addr)
        cls = existing.get(name, ("", "", ""))[1] if name else None
        if cls != CLASS:
            for t in tags:
                out.append((name or "(0x%08x)" % addr, "%s:%d: a provisional tag on a function whose registry class is %s (promote: remove the tag; demote: add the registry line and ledger row)"
                            % (t["file"], t["line"], cls or "missing")))
    for t in stray:
        out.append(("(tag)", "%s:%d: a provisional tag directly BELOW its `// FUN_` marker: it goes on the line directly above the marker: %s" % (t["file"], t["line"], t["raw"][:60])))
    for name, (addr, verdict, conf, lane) in sorted(ledger.items()):
        if verdict == VERDICT and name in found and existing.get(name, ("", "", ""))[1] != CLASS:
            out.append((name, "ledger verdict `provisional` but the registry class is %s (a promotion appends `right high` and replaces the registry line)"
                        % existing.get(name, ("", "missing", ""))[1]))
    return out


# ---------------------------------------------------------------------------------------------- files
def _edit_lines(path, edit):
    """Rewrite a text file through `edit(lines with their endings) -> lines`, keeping the endings of the other lines."""
    raw = Path(path).read_bytes().decode("latin-1")
    lines = edit(raw.splitlines(True))
    Path(path).write_bytes("".join(lines).encode("latin-1"))


def append_ledger(rows, path=None):
    path = Path(path) if path else LEDGER
    raw = path.read_bytes().decode("latin-1") if path.is_file() else ""
    eol = "\r\n" if "\r\n" in raw else "\n"
    if raw and not raw.endswith("\n"):
        raw += eol
    path.write_bytes((raw + "".join(r + eol for r in rows)).encode("latin-1"))


def promote(name, to, evidence, lane, root=REPO, dry_run=False):
    """A provisional name has new, reviewed evidence: its registry line takes the class `to` and the evidence, the tag leaves the
    source, and the ledger gets a `right high` row. -> list of what changed. Raises ValueError when the name cannot be promoted."""
    root = Path(root)
    import name_audit as NA
    if to == CLASS or to not in NA.CLASSES:
        raise ValueError("--to must be one of %s" % ", ".join(c for c in NA.CLASSES if c != CLASS))
    reg = root / "config" / "name_sources.txt"
    raw = reg.read_bytes().decode("latin-1")
    lines = raw.splitlines(True)
    at = [i for i, ln in enumerate(lines) if ln.split(" ", 1)[0] == name and len(ln.split(None, 3)) >= 3]
    if len(at) != 1 or lines[at[0]].split(None, 3)[2] != CLASS:
        raise ValueError("%s has no single provisional line in config/name_sources.txt" % name)
    addr_text = lines[at[0]].split(None, 3)[1]
    if to == "inferred" and weak_text(re.sub(r"^inferred:\s*", "", evidence, flags=re.I)):
        raise ValueError("an inferred promotion needs `inferred: <reason>` that says what supports the name")
    if not lane.strip():
        raise ValueError("--lane is required")
    owned, _stray = collect_tags(root)
    tags = owned.get(int(addr_text, 16), [])
    if len(tags) != 1:
        raise ValueError("%s: %d tags found above 0x%s (the gate says what is wrong)" % (name, len(tags), addr_text))
    eol = "\r\n" if lines[at[0]].endswith("\r\n") else "\n"
    new_line = "%s %s %s %s%s" % (name, addr_text, to, norm(evidence), eol)
    src = root / tags[0]["file"]
    text = src.read_bytes().decode("latin-1")
    new_text, _changed = set_tag(text, int(addr_text, 16), None)
    changed = ["config/name_sources.txt: %s -> %s" % (CLASS, to), "%s: tag removed (line %d)" % (tags[0]["file"], tags[0]["line"]),
               "config/name_reviewed.txt: + %s %s %s %s %s" % ((name, addr_text) + PROMOTED_VERDICT + (lane,))]
    if dry_run:
        return changed
    lines[at[0]] = new_line
    reg.write_bytes("".join(lines).encode("latin-1"))
    src.write_bytes(new_text.encode("latin-1"))
    append_ledger(["%s %s %s %s %s" % ((name, addr_text) + PROMOTED_VERDICT + (lane,))], root / "config" / "name_reviewed.txt")
    return changed


# ---------------------------------------------------------------------------------------------- cli
def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list", help="every provisional name with its why / unsure / missing")
    sub.add_parser("check", help="the provisional checks of name_audit --gate, alone")
    pr = sub.add_parser("promote", help="move a provisional name to a normal class after reviewed evidence")
    pr.add_argument("name")
    pr.add_argument("--to", required=True, help="the new class: inferred, p4-twin, debug-string, file-literal, upstream-map, sdk")
    pr.add_argument("--evidence", required=True, help="the evidence column of the new registry line (`inferred: <reason>` for inferred)")
    pr.add_argument("--lane", required=True, help="the review lane that judged the new evidence (ledger row `right high <lane>`)")
    pr.add_argument("--dry-run", action="store_true")
    ln = sub.add_parser("line", help="print the registry line, ledger line and tag of a provisional name")
    ln.add_argument("--name", required=True)
    ln.add_argument("--addr", required=True)
    ln.add_argument("--why", required=True)
    ln.add_argument("--unsure", required=True)
    ln.add_argument("--missing", required=True)
    ln.add_argument("--lane", required=True)
    args = ap.parse_args(argv)
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    if args.cmd == "line":
        print(registry_line(args.name, args.addr, args.why, args.unsure, args.missing))
        print(ledger_line(args.name, args.addr, args.lane))
        print(format_tag(args.unsure))
        return 0
    if args.cmd == "promote":
        try:
            for c in promote(args.name, args.to, args.evidence, args.lane, dry_run=args.dry_run):
                print(("would change: " if args.dry_run else "changed: ") + c)
        except ValueError as exc:
            print("provisional: %s" % exc, file=sys.stderr)
            return 1
        if not args.dry_run:
            print("now: python tools/name_audit.py --gate; python tools/readability.py --update")
        return 0
    import name_audit as NA
    existing, _order = NA.read_sources()
    if args.cmd == "list":
        for name, (addr, src, ev) in sorted(existing.items(), key=lambda kv: kv[1][0]):
            if src != CLASS:
                continue
            p = parse_evidence(ev) or {"why": ev, "unsure": "?", "missing": "?"}
            print("%s %s\n    why:     %s\n    unsure:  %s\n    missing: %s" % (addr, name, p["why"], p["unsure"], p["missing"]))
        return 0
    found = NA.collect()
    owned, stray = collect_tags()
    problems = check(existing, found, read_ledger(), owned, stray)
    for name, msg in problems:
        print("provisional: %s: %s" % (name, msg))
    print("provisional: %d name(s), %d problem(s)" % (sum(1 for v in existing.values() if v[1] == CLASS), len(problems)))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
