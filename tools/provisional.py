#!/usr/bin/env python3
"""The PROVISIONAL name class: format, tag, checks and promotion (docs/naming.md, "Provisional names").

A provisional name is a REVIEWED, MEDIUM-confidence name that the project applies for readability while one fact is still missing.
HIGH names stay the normal class, LOW names are not applied. The name itself carries no marker (it stays a clean identifier); the doubt
lives in places that must agree. Four kinds of name can be provisional:

FUNCTIONS and DATA OBJECTS (global / static objects) are names of config/name_sources.txt; the doubt is in three places:

  registry   config/name_sources.txt   name addr provisional provisional: <why it fits>; unsure: <what is unsure>; missing: <evidence that would settle it>
  ledger     config/name_reviewed.txt  name addr provisional medium <lane>
  tag        src/**/*.c, include/*.h   // Provisional name: <what is unsure>      a one-line comment on the line directly above the
                                       function's `// FUN_xxxxxxxx` marker (the marker stays immediately above the definition, AGENTS.md),
                                       or, for a data object, directly above ONE declaration of it (the definition; else the owner
                                       header's declaration; else the single unit's extern). The text is exactly the registry's `unsure:` part.

STRUCT FIELDS have no address and no ledger row; their registry is config/field_sources.txt and the tag trails the declaration:

  registry   config/field_sources.txt  Struct 0xOFF name provisional provisional: <why>; unsure: <what is unsure>; missing: <evidence>
  tag        the field's declaration   `u32 name; // Provisional name: <what is unsure>` (a field of a `#define` list: `/* Provisional name: .. */ \\`),
                                       on EVERY definition of the struct (a struct that is duplicated carries the tag on each copy; a field written
                                       in a macro body carries it once, in the macro, for every struct that includes it)

ENUMERATORS and object-like #define constants: config/enum_sources.txt, trailing tag, no ledger row. See provisional_enums.py.
`python tools/name_audit.py --gate` fails when the registry and source (and ledger where applicable) disagree.

    python tools/provisional.py enums [--check]              # regenerate (or check) docs/provisional-enums.md
    python tools/provisional.py promote NAME --to inferred --evidence "..."   # constant: reviewed evidence + remove tag + refresh index

    python tools/provisional.py list                         # every provisional name: why / unsure / missing
    python tools/provisional.py check                        # the gate's provisional checks alone
    python tools/provisional.py promote NAME --to CLASS --evidence "inferred: <reason>" --lane LANE
                                                             # new evidence was reviewed: registry class change + tag removal
                                                             # + a `right high` ledger row (docs/naming.md, "Promoting a provisional name");
                                                             # NAME is a function or a data object
    python tools/provisional.py promote-field STRUCT NAME --lane LANE [--evidence TEXT]
                                                             # the same for a struct field: the registry line and every tag go (a settled
                                                             # field is an ordinary field; no ledger row, no registry line)
    python tools/provisional.py line --name N --addr 001a2b3c --why .. --unsure .. --missing .. --lane L
                                                             # print the three lines an apply lane writes (registry, ledger, tag)
    python tools/provisional.py field-line --struct S --offset 0x1c --name n --why .. --unsure .. --missing ..
                                                             # print the registry line and the trailing tag of a field

`rename.py` / `rename_data.py` write all three for a plan entry whose `source` is `provisional` (they insert the tag, append the registry
and ledger lines), `rename_fields.py` writes the registry line and the tags of a field; this module is what they call.
"""
from __future__ import annotations

import argparse
import re
import sys
from collections import namedtuple
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import field_scan as FS  # noqa: E402

REPO = Path(__file__).resolve().parents[1]
SOURCES = REPO / "config" / "name_sources.txt"
LEDGER = REPO / "config" / "name_reviewed.txt"
FIELD_SOURCES = REPO / "config" / "field_sources.txt"

CLASS = "provisional"                 # the config/name_sources.txt class
VERDICT = "provisional"               # the config/name_reviewed.txt verdict
CONFIDENCE = "medium"                 # ... and its confidence (HIGH is the normal class, LOW is not applied)
PROMOTED_VERDICT = ("right", "high")  # the ledger row a promotion appends
TAG_PREFIX = "// Provisional name: "
MIN_PART = 8                          # characters: a part shorter than this says nothing

MARKER = re.compile(r"^\s*//\s*FUN_([0-9A-Fa-f]{8})\b")
#: a tag on a declaration (an enumerator or a `#define` constant: the enums lanes' convention): `Provisional name: <what is unsure>`
#: starting a trailing comment (`/* .. */` or `// ..`) on the line of the name; see provisional_enums.scan for the checked index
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


def scan_decl_tags(lines, skip=frozenset()):
    """The tags of enumerators and constants: [(1-based line, text)] of every line whose trailing (or own) comment starts with
    `Provisional name: <text>` and that is not a function tag (a full-line tag next to a `// FUN_` marker) nor one of the `skip` lines
    (the lines a field tag or a data tag claims: see `claimed_lines`)."""
    own = {t["line"] for t in scan_tags(lines)} | set(skip)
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


def claimed_lines(lines, text, data_names):
    """The 1-based lines of one file that a FIELD tag (a trailing tag on a member declaration inside a struct / union / `#define` field
    list) or a DATA tag (a full-line tag directly above the declaration of a name in `data_names`) claims: they are not enumerator tags."""
    out = {t["line"] for t in scan_data_tags(lines, data_names)}
    for body in FS.scan_text(text):
        out.update(m.line for m in body.members)
    return out


def collect_decl_tags(root=REPO):
    """-> [(relative path, line, text)]: the enumerator / constant tags of src/ and include/ (legacy count; see provisional_enums.scan).
    A trailing tag on a struct member is a field tag and a full-line tag above a provisional data object's declaration is a data tag:
    neither is counted here."""
    root = Path(root)
    out = []
    prov = provisional_names(root)
    for path in source_files(root, headers=True):
        raw = path.read_bytes()
        if b"Provisional name:" not in raw:
            continue
        rel = path.relative_to(root).as_posix()
        text = raw.decode("latin-1")
        lines = FS.split_plain(text)
        out += [(rel, n, t) for n, t in scan_decl_tags(lines, claimed_lines(lines, text, prov))]
    return out


def provisional_names(root=REPO):
    """{name} of the registry lines of class `provisional` in `root`'s config/name_sources.txt (functions and data objects)."""
    path = Path(root) / "config" / "name_sources.txt"
    out = set()
    if path.is_file():
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            parts = line.split(None, 3)
            if len(parts) >= 3 and parts[2] == CLASS and not line.startswith("#"):
                out.add(parts[0])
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


# ---------------------------------------------------------------------------------------------- data tags (a full-line tag above a declaration)
def scan_data_tags(lines, names):
    """The DATA tags of a file: full-line tag-like comments that are next to no `// FUN_` marker and sit directly above a line that
    names one of `names` (the data objects of the registry): [{"line": 1-based, "text": text or None when malformed, "names": [the names on
    the next line], "raw"}]. A full-line tag above a line that names none of them is a possible enumerator / constant tag."""
    out = []
    if not names:
        return out
    for i, ln in enumerate(lines):
        if not TAG_LOOSE.match(ln) or i + 1 >= len(lines):
            continue
        if MARKER.match(lines[i + 1]) or (i > 0 and MARKER.match(lines[i - 1])):
            continue
        hit = sorted(set(FS.IDENT.findall(FS.blank_noise(lines[i + 1]))) & set(names))
        if not hit:
            continue
        t = TAG_EXACT.match(ln.rstrip("\r\n"))
        out.append({"line": i + 1, "text": t.group("text") if t else None, "names": hit, "raw": ln.strip()})
    return out


def collect_data_tags(root=REPO, names=None):
    """-> {name: [tag, ..]} over src/ and include/ for the data objects in `names` (default: every non-function name of
    config/name_sources.txt that has a registration in config/symbols_recovered.txt); a tag carries `file`, `line`, `text`, `raw`."""
    root = Path(root)
    if names is None:
        names = data_names(root)
    owned = {}
    if not names:
        return owned
    for path in source_files(root, headers=True):
        raw = path.read_bytes()
        if b"rovisional" not in raw and b"ROVISIONAL" not in raw:
            continue
        rel = path.relative_to(root).as_posix()
        for tag in scan_data_tags(FS.split_plain(raw.decode("latin-1")), names):
            for name in tag["names"]:
                owned.setdefault(name, []).append(dict(tag, file=rel))
    return owned


def data_names(root=REPO):
    """The names config/symbols_recovered.txt registers as `type:data` (the objects a provisional data line can be about)."""
    path = Path(root) / "config" / "symbols_recovered.txt"
    out = set()
    if path.is_file():
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            m = re.match(r"\s*([A-Za-z_]\w*)\s*=\s*0x[0-9A-Fa-f]+;\s*//\s*type:data\b", line)
            if m:
                out.add(m.group(1))
    return out


def data_declarations(root, name, files=None):
    """-> [Decl] every file-scope declaration of the data object `name` in src/ and include/ (field_scan.file_scope_declarations), with
    `file` the relative path; `files` limits the search to those relative paths."""
    root = Path(root)
    out = []
    word = name.encode()
    for path in source_files(root, headers=True):
        rel = path.relative_to(root).as_posix()
        if files is not None and rel not in files:
            continue
        raw = path.read_bytes()
        if word not in raw:
            continue
        out += [d for d in FS.file_scope_declarations(raw.decode("latin-1"), rel) if d.name == name]
    return out


def pick_declaration(decls, file=None):
    """The ONE declaration a provisional data tag goes above: the definition in a .c file (not extern), else the declaration in a header,
    else the first extern in a .c file; `file` (a plan's choice) restricts the candidates. -> Decl, or None when there is none."""
    cands = [d for d in decls if file is None or d.file == file]

    def rank(d):
        if not d.extern and not d.file.endswith(".h"):
            return 0
        if d.file.endswith(".h"):
            return 1
        return 2
    cands.sort(key=lambda d: (rank(d), d.file, d.line))
    return cands[0] if cands else None


def set_decl_tag(text: str, line: int, unsure):
    """The file TEXT with the data tag directly above the 1-based `line` (the declaration's name line) set to `unsure` (inserted, or
    replaced), or removed when `unsure` is None. The declaration line's own ending is used for a new line. -> (new text, changed)."""
    lines = FS.split_keepends(text)
    if not 1 <= line <= len(lines):
        raise ValueError("line %d is outside the file" % line)
    plain = [ln.rstrip("\r\n") for ln in lines]
    i = line - 1
    has = i > 0 and bool(TAG_LOOSE.match(plain[i - 1])) and not MARKER.match(plain[i])
    eol = lines[i][len(plain[i]):] or "\n"
    new = None if unsure is None else format_tag(unsure) + eol
    if has:
        if new is None:
            del lines[i - 1]
        elif lines[i - 1] == new:
            return text, False
        else:
            lines[i - 1] = new
    elif new is not None:
        lines.insert(i, new)
    else:
        return text, False
    return "".join(lines), True


# ---------------------------------------------------------------------------------------------- fields
FieldLine = namedtuple("FieldLine", "struct offset name cls evidence lineno")
FIELD_LINE = re.compile(r"^(?P<struct>[A-Za-z_]\w*)\s+(?P<offset>0x[0-9a-fA-F]+)\s+(?P<name>[A-Za-z_]\w*)\s+(?P<cls>\S+)(?:\s+(?P<evidence>.*))?$")
FIELD_TAG_STRIP = re.compile(r"[ \t]*(?://[ \t]*Provisional name:.*|/\*[ \t]*Provisional name:.*?\*/)")


def field_registry_line(struct, offset, name, why, unsure, missing):
    """The config/field_sources.txt line of a provisional field: `Struct 0xOFF name provisional provisional: <why>; unsure: ..; missing: ..`."""
    return "%s 0x%x %s %s %s" % (struct, offset if isinstance(offset, int) else int(offset, 16), name, CLASS, format_evidence(why, unsure, missing))


def read_field_registry(path=None):
    """config/field_sources.txt -> ([FieldLine], [(line number, message)]): a line that is not `Struct 0xOFF name class evidence` is an error."""
    path = Path(path) if path else FIELD_SOURCES
    entries, errors = [], []
    if not path.is_file():
        return entries, errors
    for n, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        m = FIELD_LINE.match(line)
        if not m:
            errors.append((n, "not `Struct 0xOFFSET name class evidence`: %r" % line[:70]))
            continue
        entries.append(FieldLine(m.group("struct"), int(m.group("offset"), 16), m.group("name"), m.group("cls"), m.group("evidence") or "", n))
    return entries, errors


def set_field_tag_line(line: str, unsure):
    """One declaration LINE (with its ending) with the field tag set to `unsure` as the last comment of the line (an existing tag is
    replaced), or removed when `unsure` is None. A line of a `#define` body (ending in a backslash) takes the block form before the
    backslash: `/* Provisional name: .. */ \\`; any other line `// Provisional name: ..` after whatever comment it already has."""
    body = line.rstrip("\r\n")
    eol = line[len(body):]
    cont = body.rstrip().endswith("\\")
    core = body.rstrip()[:-1] if cont else body
    core = FIELD_TAG_STRIP.sub("", core).rstrip()
    if unsure is None:
        return core + (" \\" if cont else "") + eol
    text = norm(unsure)
    if cont:
        if "*/" in text:
            raise ValueError("a tag in a macro body cannot contain `*/`")
        return core + " /* Provisional name: %s */ \\" % text + eol
    return core + " // Provisional name: %s" % text + eol


def field_tag_of(line: str):
    """-> (text, None) well-formed tag on a declaration LINE, (None, message) tag-like but malformed, (None, None) no tag."""
    return FS.tag_of_line(line)


def collect_field_bodies(root=REPO):
    """-> (bodies, macros, lines): every record body (and `#define` field list) of src/ and include/ (field_scan), the macros by name and
    the raw lines of each file. A file without `struct`, `union` or a `#define` is skipped."""
    root = Path(root)
    bodies, lines = [], {}
    for path in source_files(root, headers=True):
        raw = path.read_bytes()
        if b"struct" not in raw and b"union" not in raw and b"#define" not in raw:
            continue
        rel = path.relative_to(root).as_posix()
        text = raw.decode("latin-1")
        found = FS.scan_text(text, rel)
        if found:
            bodies += found
            lines[rel] = FS.split_plain(text)
    macros = {}
    for b in bodies:
        if b.kind == "macro":
            macros.setdefault(b.tag, b)
    return bodies, macros, lines


def field_occurrences(body, name, macros):
    """-> [(file, Member)] the declarations of the member `name` that make up the record `body`: its own text and the macro field lists it names."""
    out = []
    for m in FS.members_with_macros(body, macros):
        if m.name == name:
            out.append(((macros[m.macro].file if m.macro else body.file), m))
    return out


def check_fields(entries, errors, bodies, macros, lines):
    """The field checks of `name_audit.py --gate`: -> [(`Struct.name`, message)] (empty: config/field_sources.txt and the tags agree).

    entries/errors: read_field_registry(); bodies/macros/lines: collect_field_bodies(). Registry -> source: every definition of the struct
    has the member with a well-formed tag whose text is the registry's `unsure:`. Source -> registry: every tag on a member belongs to a
    provisional registry line of its struct."""
    out = [("config/field_sources.txt:%d" % n, msg) for n, msg in errors]
    by_owner = {}
    for b in bodies:
        if b.kind != "macro" and b.owner:
            by_owner.setdefault(b.owner, []).append(b)
    seen = {}
    for e in sorted(entries, key=lambda e: (e.struct, e.name)):
        key = "%s.%s" % (e.struct, e.name)
        if (e.struct, e.name) in seen:
            out.append((key, "config/field_sources.txt:%d repeats line %d" % (e.lineno, seen[(e.struct, e.name)])))
            continue
        seen[(e.struct, e.name)] = e.lineno
        if e.cls != CLASS:
            out.append((key, "config/field_sources.txt:%d: class %r (a field line is `provisional`; a promoted field loses its line)" % (e.lineno, e.cls)))
            continue
        parts = parse_evidence(e.evidence)
        if parts is None:
            out.append((key, "registry evidence is not `provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>`"))
        else:
            out += [(key, "registry " + p) for p in part_problems(parts)]
        defs = by_owner.get(e.struct, [])
        if not defs:
            out.append((key, "struct %s is not defined in src/ or include/ (a rename or a promotion must replace the registry line)" % e.struct))
            continue
        done = set()
        for b in defs:
            occ = field_occurrences(b, e.name, macros)
            if not occ:
                out.append((key, "the definition of %s at %s:%d has no member `%s` (every copy of a struct carries the field)" % (e.struct, b.file, b.line, e.name)))
                continue
            for file, m in occ:
                if (file, m.line) in done:
                    continue
                done.add((file, m.line))
                text, bad = field_tag_of(lines[file][m.line - 1])
                where = "%s:%d" % (file, m.line)
                if bad:
                    out.append((key, "%s: %s" % (where, bad)))
                elif text is None:
                    out.append((key, "%s: no `// Provisional name: <unsure>` comment on the declaration" % where))
                elif parts is not None and norm(text) != norm(parts["unsure"]):
                    out.append((key, "%s: the tag text differs from the registry's `unsure:` part" % where))
    reported = set()
    for b in bodies:
        if b.kind == "macro":
            # a tag in a macro's field list belongs to every struct that includes the list (the members below report an unregistered one)
            if not any(x.kind != "macro" and b.tag in x.idents for x in bodies):
                for m in b.members:
                    text, bad = field_tag_of(lines[b.file][m.line - 1])
                    if text is not None or bad:
                        out.append(("%s.%s" % (b.tag, m.name), "%s:%d: a provisional field tag in the field list of macro %s, which no struct includes" % (b.file, m.line, b.tag)))
            continue
        for m in FS.members_with_macros(b, macros):
            file = macros[m.macro].file if m.macro else b.file
            text, bad = field_tag_of(lines[file][m.line - 1])
            if text is None and not bad:
                continue
            key = (b.owner, m.name)
            if key in seen or (key, file, m.line) in reported:
                continue                          # registered: the registry pass above said what is wrong with it
            reported.add((key, file, m.line))
            if bad:
                out.append(("%s.%s" % key, "%s:%d: %s" % (file, m.line, bad)))
            else:
                out.append(("%s.%s" % key, "%s:%d: a provisional field tag with no `provisional` line for %s.%s in config/field_sources.txt "
                            "(promote: remove the tag; demote: add the line)" % (file, m.line, b.owner, m.name)))
    return sorted(set(out))


# ---------------------------------------------------------------------------------------------- the gate
def check(existing, found, ledger, owned, stray, data_owned=None):
    """The provisional checks of `name_audit.py --gate` for FUNCTIONS and DATA OBJECTS: -> [(name, message)] (empty: the registry, the
    ledger and the tags agree).

    existing: {name: (addr text, class, evidence)} (config/name_sources.txt); found: {name: (addr, class, evidence, kind)}
    (name_audit.collect); ledger: read_ledger(); owned / stray: collect_tags() (function tags above a `// FUN_` marker); data_owned:
    collect_data_tags() ({data name: [tag]}: the full-line tag directly above a declaration of the object)."""
    out = []
    data_owned = data_owned or {}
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
            out.append((name, "provisional registry line for a name that is not in the tree (a function needs its definition, a data object its `type:data` line in "
                        "config/symbols_recovered.txt; a promotion or rename must replace the line)"))
        elif f[3] != "func":
            tags = data_owned.get(name, [])
            if not tags:
                out.append((name, "no `%s<unsure>` tag on the line directly above a declaration of the object (the definition, else the owner header's declaration)" % TAG_PREFIX))
            elif len(tags) > 1:
                out.append((name, "%d provisional tags for one data object (%s): exactly one declaration carries it" % (len(tags), ", ".join("%s:%d" % (t["file"], t["line"]) for t in tags))))
            else:
                tag = tags[0]
                if tag["text"] is None:
                    out.append((name, "%s:%d: malformed tag, write exactly `%s<text>`" % (tag["file"], tag["line"], TAG_PREFIX)))
                elif parts is not None and norm(tag["text"]) != norm(parts["unsure"]):
                    out.append((name, "%s:%d: the tag text differs from the registry's `unsure:` part" % (tag["file"], tag["line"])))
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
    for name, tags in sorted(data_owned.items()):
        cls = existing.get(name, ("", "", ""))[1]
        if cls != CLASS:
            for t in tags:
                out.append((name, "%s:%d: a provisional tag above the declaration of a data object whose registry class is %s (promote: remove the tag; demote: add the registry line and ledger row)"
                            % (t["file"], t["line"], cls or "missing")))
    for t in stray:
        out.append(("(tag)", "%s:%d: a provisional tag directly BELOW its `// FUN_` marker: it goes on the line directly above the marker: %s" % (t["file"], t["line"], t["raw"][:60])))
    for name, (addr, verdict, conf, lane) in sorted(ledger.items()):
        if verdict == VERDICT and name in found and existing.get(name, ("", "", ""))[1] != CLASS:
            out.append((name, "ledger verdict `provisional` but the registry class is %s (a promotion appends `right high` and replaces the registry line)"
                        % existing.get(name, ("", "missing", ""))[1]))
    return out


def check_all(existing, found, ledger, root=REPO, enums=None):
    """Every provisional check of `name_audit.py --gate` on `root`: functions, data objects, fields and constants. -> [(name, message)]."""
    root = Path(root)
    owned, stray = collect_tags(root)
    data_owned = collect_data_tags(root, {n for n, v in found.items() if v[3] != "func"})
    problems = check(existing, found, ledger, owned, stray, data_owned)
    entries, errors = read_field_registry(root / "config" / "field_sources.txt")
    bodies, macros, lines = collect_field_bodies(root)
    import provisional_enums as PE
    import txn
    if enums is None:
        enums = PE.scan(txn.Tree(root))
    return problems + check_fields(entries, errors, bodies, macros, lines) + enums[1]


def counts(existing, entries):
    """-> (provisional functions + data objects of the registry, provisional field lines): the numbers the gate prints."""
    return sum(1 for v in existing.values() if v[1] == CLASS), sum(1 for e in entries if e.cls == CLASS)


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


def promote(name, to, evidence, lane="", root=REPO, dry_run=False):
    """A provisional name has new, reviewed evidence: its registry line takes the class `to` and the evidence, the tag leaves the
    source, and the ledger gets a `right high` row. -> list of what changed. Raises ValueError when the name cannot be promoted."""
    root = Path(root)
    import provisional_enums as PE
    import txn
    tree = txn.Tree(root)
    if name in PE.registry(tree)[0]:
        return PE.promote(tree, name, to, evidence, lane, dry_run)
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
    is_data = name in data_names(root)
    if is_data:
        tags = collect_data_tags(root, {name}).get(name, [])
        if len(tags) != 1:
            raise ValueError("%s: %d data tags found (the gate says what is wrong)" % (name, len(tags)))
    else:
        owned, _stray = collect_tags(root)
        tags = owned.get(int(addr_text, 16), [])
        if len(tags) != 1:
            raise ValueError("%s: %d tags found above 0x%s (the gate says what is wrong)" % (name, len(tags), addr_text))
    eol = "\r\n" if lines[at[0]].endswith("\r\n") else "\n"
    new_line = "%s %s %s %s%s" % (name, addr_text, to, norm(evidence), eol)
    src = root / tags[0]["file"]
    text = src.read_bytes().decode("latin-1")
    if is_data:
        new_text, _changed = remove_tag_line(text, tags[0]["line"])
    else:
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


def remove_tag_line(text: str, line: int):
    """The file TEXT without the full-line tag on the 1-based `line` (it must be a tag). -> (new text, changed)."""
    lines = FS.split_keepends(text)
    if not 1 <= line <= len(lines) or not TAG_LOOSE.match(lines[line - 1]):
        raise ValueError("line %d is not a provisional tag" % line)
    del lines[line - 1]
    return "".join(lines), True


def promote_field(struct, name, lane, evidence="", root=REPO, dry_run=False):
    """A provisional field has new, reviewed evidence: its registry line leaves config/field_sources.txt and its tag leaves every
    definition of the struct (a settled field is an ordinary named field). `struct` may list several structs (`A,B`): a field written in
    a `#define` field list is shared by every struct that includes it and they are promoted together. -> list of what changed. Raises ValueError."""
    root = Path(root)
    structs = [s.strip() for s in struct.split(",") if s.strip()]
    reg = root / "config" / "field_sources.txt"
    raw = reg.read_bytes().decode("latin-1") if reg.is_file() else ""
    lines = raw.splitlines(True)
    at = []
    for s in structs:
        hit = []
        for i, ln in enumerate(lines):
            m = FIELD_LINE.match(ln.strip())
            if m and m.group("struct") == s and m.group("name") == name and m.group("cls") == CLASS:
                hit.append(i)
        if len(hit) != 1:
            raise ValueError("%s.%s has no single provisional line in config/field_sources.txt" % (s, name))
        at += hit
    if not lane.strip():
        raise ValueError("--lane is required")
    bodies, macros, flines = collect_field_bodies(root)
    edits = {}
    for b in bodies:
        if b.kind != "macro" and b.owner in structs:
            for file, m in field_occurrences(b, name, macros):
                edits[(file, m.line)] = True
                if m.macro:
                    for other in bodies:
                        if other.kind != "macro" and other.owner not in structs and m.macro in other.idents:
                            if any(e.struct == other.owner and e.name == name and e.cls == CLASS for e in read_field_registry(reg)[0]):
                                raise ValueError("%s.%s is written in the field list of macro %s, which %s includes too: promote them together (`%s,%s`)"
                                                 % (b.owner, name, m.macro, other.owner, ",".join(structs), other.owner))
    if not edits:
        raise ValueError("no declaration of %s.%s found in src/ or include/" % (struct, name))
    changed = ["config/field_sources.txt: - %s" % lines[i].strip() for i in at]
    per_file = {}
    for file, line in sorted(edits):
        per_file.setdefault(file, []).append(line)
        changed.append("%s:%d: tag removed" % (file, line))
    changed.append("lane %s%s" % (lane, (": " + norm(evidence)) if evidence else "") + " (record the reviewed evidence in the lane notes)")
    if dry_run:
        return changed
    for file, nums in per_file.items():
        path = root / file
        flns = FS.split_keepends(path.read_bytes().decode("latin-1"))
        for n in nums:
            flns[n - 1] = set_field_tag_line(flns[n - 1], None)
        path.write_bytes("".join(flns).encode("latin-1"))
    for i in sorted(at, reverse=True):
        del lines[i]
    reg.write_bytes("".join(lines).encode("latin-1"))
    return changed


# ---------------------------------------------------------------------------------------------- cli
def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list", help="every provisional name with its why / unsure / missing")
    sub.add_parser("check", help="the provisional checks of name_audit --gate, plus the constant index")
    enums = sub.add_parser("enums", help="regenerate docs/provisional-enums.md")
    enums.add_argument("--check", action="store_true", help="fail on stale output instead of writing")
    pr = sub.add_parser("promote", help="move a provisional name to a normal class after reviewed evidence")
    pr.add_argument("name", help="a function, data or constant name, or STRUCT.NAME (or A,B.NAME) for a struct field (then --to is not used)")
    pr.add_argument("--to", help="the new class: inferred, p4-twin, debug-string, file-literal, upstream-map, sdk")
    pr.add_argument("--evidence", help="the evidence column of the new registry line (`inferred: <reason>` for inferred)")
    pr.add_argument("--lane", default="", help="review lane (required except for constants)")
    pr.add_argument("--dry-run", action="store_true")
    pf = sub.add_parser("promote-field", help="a provisional field is settled: its registry line and every tag go")
    pf.add_argument("struct", help="the struct (`A,B` for the structs that share a #define field list)")
    pf.add_argument("name")
    pf.add_argument("--lane", required=True, help="the review lane that judged the new evidence")
    pf.add_argument("--evidence", default="", help="what settled it (printed for the lane notes)")
    pf.add_argument("--dry-run", action="store_true")
    fl = sub.add_parser("field-line", help="print the registry line and the trailing tag of a provisional struct field")
    fl.add_argument("--struct", required=True)
    fl.add_argument("--offset", required=True)
    fl.add_argument("--name", required=True)
    fl.add_argument("--why", required=True)
    fl.add_argument("--unsure", required=True)
    fl.add_argument("--missing", required=True)
    ln = sub.add_parser("line", help="print the registry line, ledger line and tag of a provisional name (a function or a data object)")
    ln.add_argument("--name", required=True)
    ln.add_argument("--addr", required=True)
    ln.add_argument("--why", required=True)
    ln.add_argument("--unsure", required=True)
    ln.add_argument("--missing", required=True)
    ln.add_argument("--lane", required=True)
    args = ap.parse_args(argv)
    import provisional_enums as PE
    import txn
    tree = txn.Tree(REPO)
    if args.cmd == "enums":
        entries, problems = PE.scan(tree)
        for name, msg in problems:
            print(f"provisional: {name}: {msg}")
        if problems:
            return 1
        if PE.stage_index(tree, entries):
            if args.check:
                print(f"stale {PE.INDEX}: run python tools/provisional.py enums")
                return 1
            txn.Transaction(tree, [PE.INDEX]).commit()
        print(f"{PE.INDEX}: up to date")
        return 0
    if args.cmd == "promote" and "." in args.name:
        struct, _dot, member = args.name.rpartition(".")
        args.cmd, args.struct, args.name = "promote-field", struct, member
    if args.cmd == "line":
        print(registry_line(args.name, args.addr, args.why, args.unsure, args.missing))
        print(ledger_line(args.name, args.addr, args.lane))
        print(format_tag(args.unsure))
        return 0
    if args.cmd == "field-line":
        print(field_registry_line(args.struct, args.offset, args.name, args.why, args.unsure, args.missing))
        print("u32 %s; // Provisional name: %s" % (args.name, norm(args.unsure)))
        return 0
    if args.cmd == "promote-field":
        try:
            for c in promote_field(args.struct, args.name, args.lane, args.evidence, dry_run=args.dry_run):
                print(("would change: " if args.dry_run else "changed: ") + c)
        except ValueError as exc:
            print("provisional: %s" % exc, file=sys.stderr)
            return 1
        if not args.dry_run:
            print("now: python tools/name_audit.py --gate; python tools/readability.py --update")
        return 0
    if args.cmd == "promote" and not (args.to and args.evidence):
        print("provisional: promote needs --to CLASS and --evidence (a field, STRUCT.NAME, needs neither)", file=sys.stderr)
        return 2
    if args.cmd == "promote":
        try:
            for c in promote(args.name, args.to, args.evidence, args.lane, root=REPO, dry_run=args.dry_run):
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
        data = data_names(REPO)
        for name, (addr, src, ev) in sorted(existing.items(), key=lambda kv: kv[1][0]):
            if src != CLASS:
                continue
            p = parse_evidence(ev) or {"why": ev, "unsure": "?", "missing": "?"}
            print("%s %s%s\n    why:     %s\n    unsure:  %s\n    missing: %s" % (addr, name, " (data)" if name in data else "", p["why"], p["unsure"], p["missing"]))
        for e in read_field_registry()[0]:
            if e.cls == CLASS:
                p = parse_evidence(e.evidence) or {"why": e.evidence, "unsure": "?", "missing": "?"}
                print("%s+0x%x %s (field)\n    why:     %s\n    unsure:  %s\n    missing: %s" % (e.struct, e.offset, e.name, p["why"], p["unsure"], p["missing"]))
        for e in PE.registry(tree)[0].values():
            if e.cls == CLASS and e.parts:
                print(f"{e.family} {e.name} = {e.value:#x} (constant)\n    why:     {e.parts['why']}\n    unsure:  {e.parts['unsure']}\n    missing: {e.parts['missing']}")
        return 0
    found = NA.collect()
    enums, enum_errors = PE.scan(tree)
    problems = check_all(existing, found, read_ledger(), enums=(enums, enum_errors))
    if not enum_errors and PE.stage_index(tree, enums):
        problems.append((PE.INDEX, "stale: run python tools/provisional.py enums"))
    for name, msg in problems:
        print("provisional: %s: %s" % (name, msg))
    nfun, nfield = counts(existing, read_field_registry()[0])
    nenum = sum(e.cls == CLASS for e in enums.values())
    print(f"provisional: {nfun} name(s) (functions and data), {nfield} field(s), {nenum} constant(s), {len(problems)} problem(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
