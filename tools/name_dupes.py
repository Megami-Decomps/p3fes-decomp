#!/usr/bin/env python3
"""One name per address: census, canonical choice, rename plan and gate.

The tree registers retail addresses in two files:

    config/symbol_addrs.txt       splat's map (disassembly labels, function boundaries; configure.py
                                  re-splits when it changes) -- every function is `func_XXXXXXXX` unless
                                  a retail name is known
    config/symbols_recovered.txt  the names first-party C refers to; `type:data` lines are the symbols the
                                  linker command file defines (tools/build.py load_lcf_symbols)

`tools/symnames.py` resolves a name through both, and an address-spelled name (`FUN_00100ec0`,
`func_00100ec0`, `DAT_007ce290`, `D_0083AB30`) resolves through its own digits whether it is registered or
not.  So a second line at an address adds no information, only a second spelling for source to use: the
same object ends up with two names in the tree (`H_Cdvd_Destroy` and `func_00100ec0` and `FUN_00100ec0`).
The rule (docs/naming.md, "One name per address") is one name per function or data object.

    python tools/name_dupes.py                 # census: counts per class, the table with --all
    python tools/name_dupes.py --json F        # the full census (names, files, uses, canonical choice)
    python tools/name_dupes.py --plan          # the rename and delete plan, one line per extra name
    python tools/name_dupes.py --gate          # exit 1 when an address has more than one registered name
    python tools/name_dupes.py --definitions   # report: a named global defined in two translation units (the gate fails on it)
    python tools/name_dupes.py --owners        # report: a named extern object with no owner header (the gate fails on it)
    python tools/name_dupes.py --externs       # report: an extern object declared twice in one translation unit (the gate fails on it)
    python tools/name_dupes.py --statics       # report: one retail object declared as a file-local `static` in two or more files (--gate fails on it too)
    python tools/name_dupes.py --prune-stale   # delete the allowlist lines whose unit no longer spells the legacy name
    python tools/name_dupes.py --apply ADDR... # rename the extras in src/ and include/, drop their lines
    python tools/name_dupes.py --twins         # list address-spelled names that are two spellings of one name (--case-twins)
    python tools/name_dupes.py --fold-twins    # rename every twin to its canonical spelling, src/ and include/ (--fold-case)
    python tools/name_dupes.py --write-twin-allowlist   # (re)write config/name_twins_allowlist.txt from the twins left

An address-spelled name resolves through its own digits whichever case the hex digits are in, so `FUN_00171B50` and
`FUN_00171b50` are two spellings of one function that the registry-based checks above do not see (neither need be
registered): a second declaration of the address, usually with other parameter types.  The same holds for the two placeholder
prefixes of one kind: `FUN_001a7020` and `func_001a7020` (code), `D_0068f0f0` and `DAT_0068f0f0` (data) are one address.  The gate
therefore also fails on a *twin*: two identifiers of src/ and include/ (code, not comments or the marker line) that are equal when
the case of the hex digits and the FUN_/func_ and D_/DAT_ prefix are folded (a suffix must agree: `FUN_00530da0_evtmsg` is its own
name), or equal when the case is folded and address-spelled otherwise (a module prefix plus its address, ...).  The canonical
spelling is a registered one, then the most used (least churn), then the one with lower-case hex digits, then `func_` before `FUN_`
and `DAT_` before `D_`; `--fold-twins` renames the others.

A name's tier is `named` (a real name), `addr-named` (a module prefix plus its own address:
`brLvpnl002767e0`) or `placeholder` (the Ghidra/splat spellings, gp-relative `iGpffffb668`, ...).  The
canonical name of an address is, in order:

  1. the lowest tier present (a real name beats `btlFade002ff310`, which beats `FUN_002ff310`);
  2. among several of one tier, the strongest provenance class in config/name_sources.txt (debug-string,
     file-literal, sdk, upstream-map, p4-twin, inferred), then the one splat's map names, then the one a
     definition in src/ uses, then the most used, then the name sorted first.  Several real names at one
     address are listed `review`: the choice is a naming decision, not a mechanical one;
  3. among placeholders, the one a definition in src/ uses, then the one splat's map names, then the most
     used, then `func_` before `FUN_` before `DAT_` before `D_`.

`--apply` rewrites every identifier of a non-canonical spelling in src/ and include/ (code, `#define` bodies
and comments; never a string or character literal, never the `// FUN_XXXXXXXX` marker itself) to the canonical
name and deletes the extra registration lines.  A function's own marker keeps its address spelling: the
marker is the address, not a name.  The line endings of every touched file are preserved byte for byte.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

REPO = Path(__file__).resolve().parents[1]
SPLAT_MAP = "config/symbol_addrs.txt"
RECOVERED = "config/symbols_recovered.txt"
REGISTRY = (SPLAT_MAP, RECOVERED)
SHORT = {SPLAT_MAP: "splat", RECOVERED: "recovered"}
ALLOWLIST = "config/name_dupes_allowlist.txt"
SCAN_ROOTS = ("src", "include")
SOURCE_SUFFIXES = (".c", ".h", ".inc", ".def")

#: Addresses where two names are the convention, not a duplicate: the linker's global-pointer symbol is
#: `_gp` in the link and `_mips_gp0_value` where splat and the Metrowerks runtime spell it.
ALLOWED = {0x007D2CF0: frozenset({"_gp", "_mips_gp0_value"})}

ENTRY_RE = re.compile(r"^([ \t]*)([A-Za-z_.$][\w.$]*)([ \t]*=[ \t]*)(0[xX][0-9A-Fa-f]+)([ \t]*;)(.*?)(\r?\n?)$", re.S)
TYPE_RE = re.compile(r"\btype:(\w+)")
MARKER_RE = re.compile(r"^[ \t]*//[ \t]*(FUN_[0-9A-Fa-f]{8})\b")

#: Decisions the rules do not settle (each confirmed by the maintainers): address -> canonical name.
#: 0x546638 is the CRI public API function; `adxstm_stop` is the internal lowercase spelling of the same
#: object and both are `sdk` class, so provenance ties; the vendor header include/cri/.../adx_stmc.h and
#: P4's recovered map spell it ADXSTM_Stop.
OVERRIDES = {0x00546638: "ADXSTM_Stop"}

TIERS = ("named", "addr-named", "placeholder")
#: Placeholder spellings in the order a tie is broken: splat's `func_`, then Ghidra's `FUN_`, data, jump tables.
PLACEHOLDER_ORDER = ("func_", "FUN_", "DAT_", "D_", "jtbl_", "PTR_")

# One pass over a C file: comments, strings and character constants hide identifiers.
TOKEN_RE = re.compile(
    r"(?P<block>/\*.*?\*/)"
    r"|(?P<line>//(?:\\\r?\n|[^\r\n])*)"
    r'|(?P<str>"(?:[^"\\\r\n]|\\.)*")'
    r"|(?P<chr>'(?:[^'\\\r\n]|\\.)*')"
    r"|(?P<id>[A-Za-z_]\w*)",
    re.S)


# ---------------------------------------------------------------- the registry

class Entry:
    """One `name = 0xADDR; // type:func ...` line of a registry file."""
    __slots__ = ("name", "addr", "file", "line", "kind", "text")

    def __init__(self, name, addr, file, line, kind, text):
        self.name, self.addr, self.file, self.line, self.kind, self.text = name, addr, file, line, kind, text

    def where(self):
        return f"{self.file}:{self.line}"

    def __repr__(self):
        return f"Entry({self.name!r}, {self.addr:#x}, {self.where()!r})"


def parse_entry(line):
    """-> (name, addr, kind) for one registry line, or None."""
    m = ENTRY_RE.match(line)
    if not m:
        return None
    kind = TYPE_RE.search(m.group(6))
    return m.group(2), int(m.group(4), 16), kind.group(1) if kind else ""


def read_registry(root=REPO, files=REGISTRY):
    """Every registered name, in file order: [Entry]."""
    entries = []
    for rel in files:
        path = Path(root) / rel
        if not path.is_file():
            continue
        text = path.read_bytes().decode("latin-1")
        for number, line in enumerate(text.splitlines(), 1):
            parsed = parse_entry(line)
            if parsed:
                entries.append(Entry(parsed[0], parsed[1], rel, number, parsed[2], line))
    return entries


def by_address(entries):
    """{addr: {name: [Entry, ...]}}: the same name twice in one file or in both is one name."""
    table = defaultdict(lambda: defaultdict(list))
    for entry in entries:
        table[entry.addr][entry.name].append(entry)
    return table


def duplicates(table, allowed=ALLOWED):
    """{addr: [names]} for every address with more than one registered name.

    A pair in `allowed` counts as one name (the `_gp` convention); a third name beside it does not hide."""
    out = {}
    for addr, names in table.items():
        group = allowed.get(addr, frozenset())
        count = len(set(names) - group) + (1 if set(names) & group else 0)
        if count > 1:
            out[addr] = sorted(names)
    return out


def conflicts(entries):
    """{name: {addr, ...}} for a name registered at more than one address."""
    seen = defaultdict(set)
    for entry in entries:
        seen[entry.name].add(entry.addr)
    return {name: addrs for name, addrs in seen.items() if len(addrs) > 1}


# ---------------------------------------------------------------- name classes

def spells_address(name, addr):
    """True for a name that is, or ends in, its own address in eight hex digits (`brLvpnl002767e0`)."""
    return name.lower().endswith("%08x" % addr)


def tier(name, addr):
    """`placeholder`, `addr-named` or `named` (see the module docstring)."""
    import name_audit
    import symnames
    if name_audit.is_placeholder(name) or symnames.ADDRESS_NAME_RE.match(name):
        return "placeholder"
    if spells_address(name, addr):
        return "addr-named"
    return "named"


def pattern_address(name):
    """The address an address-spelled name stands for through symnames' own rules, or None."""
    import symnames
    return symnames._pattern(name)  # noqa: SLF001 - the one resolver, not a copy of its regexes


# ---------------------------------------------------------------- identifiers in source

def iter_identifiers(text):
    """Yield (start, end, name, region) for each identifier; region is code, comment or marker.

    Strings and character constants hide their contents, a comment's identifiers are `comment`, and the
    address name that opens a `// FUN_XXXXXXXX` marker line is `marker`."""
    for m in TOKEN_RE.finditer(text):
        kind = m.lastgroup
        if kind == "id":
            yield m.start(), m.end(), m.group(), "code"
        elif kind in ("block", "line"):
            body = m.group()
            start = m.start()
            if kind == "line":
                # a marker line is `// FUN_XXXXXXXX ...` alone on its line
                line_start = text.rfind("\n", 0, start) + 1
                marker = MARKER_RE.match(text[line_start:m.end()])
                if marker and not text[line_start:start].strip():
                    first = text.find(marker.group(1), start)
                    yield first, first + len(marker.group(1)), marker.group(1), "marker"
                    rest = first + len(marker.group(1))
                    for inner in re.finditer(r"[A-Za-z_]\w*", text[rest:m.end()]):
                        yield rest + inner.start(), rest + inner.end(), inner.group(), "comment"
                    continue
            for inner in re.finditer(r"[A-Za-z_]\w*", body):
                yield start + inner.start(), start + inner.end(), inner.group(), "comment"


def source_files(root=REPO, roots=SCAN_ROOTS):
    import srcunits
    out = []
    for sub in roots:
        base = Path(root) / sub
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if (path.is_file() and path.suffix in SOURCE_SUFFIXES and not srcunits.is_scratch(path)
                    and "__pycache__" not in path.parts):
                out.append(path)
    return out


def count_uses(names, root=REPO, roots=SCAN_ROOTS):
    """{name: {"code": n, "comment": n, "files": [rel, ...]}} for the names given (markers are not uses)."""
    wanted = set(names)
    out = {name: {"code": 0, "comment": 0, "files": set()} for name in wanted}
    for path in source_files(root, roots):
        text = path.read_bytes().decode("latin-1")
        rel = path.relative_to(root).as_posix()
        for _start, _end, name, region in iter_identifiers(text):
            if name in wanted and region != "marker":
                out[name][region] += 1
                out[name]["files"].add(rel)
    for info in out.values():
        info["files"] = sorted(info["files"])
    return out


def rename_in_text(text, mapping):
    """-> (new text, {old name: count}): rename identifiers in code and comments, never a marker or string."""
    pieces, last, counts = [], 0, Counter()
    for start, end, name, region in iter_identifiers(text):
        new = mapping.get(name)
        if new is None or region == "marker" or new == name:
            continue
        pieces.append(text[last:start])
        pieces.append(new)
        last = end
        counts[name] += 1
    if not counts:
        return text, counts
    pieces.append(text[last:])
    return "".join(pieces), counts


# ---------------------------------------------------------------- the census

def load_context(root=REPO):
    """Provenance, definitions and the registry for the canonical choice."""
    import name_audit
    import symnames
    sources, _order = name_audit.read_sources()
    functions, _aliases = symnames.source_names()
    return {"sources": sources, "defined": set(functions)}


def choose_canonical(addr, names, info, ctx):
    """-> (canonical name, reason, review) for the registered `names` at `addr`.

    `info[name]` is {"tier", "uses", "in_splat", "defined"}; ctx["sources"] is name_sources.txt."""
    import name_audit
    order = {cls: i for i, cls in enumerate(name_audit.CLASSES)}
    if addr in OVERRIDES and OVERRIDES[addr] in names:
        return OVERRIDES[addr], "decided (OVERRIDES)", False
    best_tier = min(info[n]["tier"] for n in names)
    pool = sorted(n for n in names if info[n]["tier"] == best_tier)
    if len(pool) == 1:
        return pool[0], "only %s name" % TIERS[best_tier], False

    def provenance(name):
        row = ctx["sources"].get(name)
        return order.get(row[1], len(order)) if row else len(order) + 1

    def placeholder_rank(name):
        for i, prefix in enumerate(PLACEHOLDER_ORDER):
            if name.startswith(prefix):
                return i
        return len(PLACEHOLDER_ORDER)

    if best_tier == 2:
        key = lambda n: (not info[n]["defined"], not info[n]["in_splat"], -info[n]["uses"],  # noqa: E731
                         placeholder_rank(n), n)
        pool.sort(key=key)
        why = "a definition uses it" if info[pool[0]]["defined"] else (
            "splat's map" if info[pool[0]]["in_splat"] else "most used")
        return pool[0], "placeholder: " + why, False

    key = lambda n: (provenance(n), not info[n]["in_splat"], not info[n]["defined"], -info[n]["uses"], n)  # noqa: E731
    pool.sort(key=key)
    first, second = pool[0], pool[1]
    review = best_tier == 0 and key(first)[:3] == key(second)[:3]
    parts = []
    if provenance(first) < len(order):
        parts.append(ctx["sources"][first][1])
    if info[first]["in_splat"]:
        parts.append("splat's map")
    if info[first]["defined"]:
        parts.append("defined in src")
    return first, ", ".join(parts) or "most used", review or best_tier == 0


def census(root=REPO, uses=True):
    """The whole picture: {"addresses": [row, ...], "conflicts": {...}, "allowed": [...]}."""
    entries = read_registry(root)
    table = by_address(entries)
    dupes = duplicates(table)
    ctx = load_context(root)
    wanted = {n for names in dupes.values() for n in names}
    counts = count_uses(wanted, root) if uses else {n: {"code": 0, "comment": 0, "files": []} for n in wanted}
    rows = []
    for addr in sorted(dupes):
        names = dupes[addr]
        info = {}
        for name in names:
            places = table[addr][name]
            info[name] = {
                "tier": TIERS.index(tier(name, addr)),
                "uses": counts[name]["code"] + counts[name]["comment"],
                "in_splat": any(e.file == SPLAT_MAP for e in places),
                "defined": name in ctx["defined"],
            }
        canonical, reason, review = choose_canonical(addr, names, info, ctx)
        rows.append({
            "addr": "%08x" % addr,
            "canonical": canonical,
            "reason": reason,
            "review": review,
            "names": [{
                "name": name,
                "tier": TIERS[info[name]["tier"]],
                "files": sorted({e.file for e in table[addr][name]}),
                "lines": sorted({e.where() for e in table[addr][name]}),
                "kind": sorted({e.kind for e in table[addr][name] if e.kind}),
                "code": counts[name]["code"],
                "comment": counts[name]["comment"],
                "source_files": counts[name]["files"],
                "defined": info[name]["defined"],
                "canonical": name == canonical,
            } for name in names],
        })
    return {"addresses": rows,
            "conflicts": {n: sorted("%08x" % a for a in addrs) for n, addrs in conflicts(entries).items()},
            "allowed": ["%08x %s" % (a, " ".join(sorted(g))) for a, g in sorted(ALLOWED.items())]}


def family(row):
    """A coarse class of one census row for the report."""
    tiers = {n["tier"] for n in row["names"]}
    if "named" in tiers:
        named = [n for n in row["names"] if n["tier"] == "named"]
        return "several real names" if len(named) > 1 else "real name + extras"
    if "addr-named" in tiers:
        return "module-address name + extras"
    return "placeholders only"


def legacy_spellings(root=REPO):
    """Spellings in src/ and include/ of an address by a name other than the one registered for it.

    -> {token: {"addr", "registered": [names], "code", "comment", "files"}} for every address-spelled
    identifier (`FUN_00100ec0`, `func_00100ec0`, `DAT_007ce290`, `iGpffffb668_abs`) whose address has a
    registered name that is not the token.  A token that is itself the registered name is not listed."""
    table = by_address(read_registry(root))
    found = {}
    pattern = {}
    for path in source_files(root):
        text = path.read_bytes().decode("latin-1")
        rel = path.relative_to(root).as_posix()
        for _start, _end, name, region in iter_identifiers(text):
            if region == "marker":
                continue
            if name not in pattern:
                pattern[name] = pattern_address(name)
            addr = pattern[name]
            if addr is None or addr not in table or name in table[addr]:
                continue
            row = found.setdefault(name, {"addr": "%08x" % addr, "registered": sorted(table[addr]),
                                          "code": 0, "comment": 0, "files": set()})
            row[region] += 1
            row["files"].add(rel)
    for row in found.values():
        row["files"] = sorted(row["files"])
    return found


# ---------------------------------------------------------------- rewriting

def plan_renames(report):
    """-> ({extra name: canonical}, [(file, line, name)] registry lines to delete or rewrite)."""
    mapping, lines = {}, []
    for row in report["addresses"]:
        for item in row["names"]:
            if item["canonical"]:
                continue
            mapping[item["name"]] = row["canonical"]
            for where in item["lines"]:
                file, number = where.rsplit(":", 1)
                lines.append((file, int(number), item["name"], row["canonical"]))
    return mapping, lines


def edit_registry(root, lines):
    """Delete the registry lines of the extra names; every other line keeps its bytes and line ending.

    Splat's own entry for an extra name goes too: with the canonical name registered (or the address-spelled
    placeholder resolving by its digits) splat still carves the same function boundaries, only the label name
    changes (measured on all 360 splat-map extras: same line count, only label spellings differ).  A survivor
    that carried `allow_duplicated:true` only for its now-deleted twin drops the attribute."""
    deleted = defaultdict(set)
    for file, number, _name, _canonical in lines:
        deleted[file].add(number)
    for file, numbers in deleted.items():
        path = Path(root) / file
        raw = path.read_bytes().decode("latin-1").splitlines(keepends=True)
        addrs = set()
        for index in numbers:
            parsed = parse_entry(raw[index - 1].rstrip("\r\n"))
            if parsed:
                addrs.add(parsed[1])
        out = []
        for index, line in enumerate(raw, 1):
            if index in numbers:
                continue
            parsed = parse_entry(line.rstrip("\r\n"))
            if parsed and parsed[1] in addrs and "allow_duplicated" in line:
                line = re.sub(r"[ \t]+allow_duplicated:\w+", "", line)
            out.append(line)
        path.write_bytes("".join(out).encode("latin-1"))


def apply_plan(report, addresses, root=REPO):
    """Rename and delete for the listed addresses (hex strings).  -> {"renamed": {...}, "files": [...]}."""
    chosen = {a.lower().removeprefix("0x").zfill(8) for a in addresses}
    rows = [r for r in report["addresses"] if r["addr"] in chosen]
    mapping, lines = plan_renames({"addresses": rows})
    touched, counts = [], Counter()
    for path in source_files(root):
        text = path.read_bytes().decode("latin-1")
        new, found = rename_in_text(text, mapping)
        if found:
            path.write_bytes(new.encode("latin-1"))
            touched.append(path.relative_to(root).as_posix())
            counts.update(found)
    edit_registry(root, lines)
    return {"renamed": dict(counts), "files": touched, "mapping": mapping}


# ---------------------------------------------------------------- case twins

def _hex_lower(name):
    return name.lower() == name or not any(c.isupper() for c in name.rsplit("_", 1)[-1])


#: Prefixes that name one address kind two ways: splat's `func_` and Ghidra's `FUN_` (code), `D_` and `DAT_` (data).
TWIN_PREFIXES = {"FUN": "code", "func": "code", "D": "data", "DAT": "data"}
TWIN_RE = re.compile(r"(FUN|func|D|DAT)_([0-9A-Fa-f]{8})((?:_[A-Za-z0-9_]+)?)$")


def twin_key(name):
    """What two spellings of one address-spelled name share, or None for a name that does not spell an address.

    `FUN_001a7020` and `func_001a7020` (and `D_0068f0f0` and `DAT_0068F0F0`) resolve to one address through their digits
    whichever prefix and case they use, so both are one key: (kind, lower-cased digits and suffix).  Any other
    address-spelled name (`brLvpnl002767e0`, `PTR_DAT_...`) is only folded by case."""
    m = TWIN_RE.match(name)
    if m:
        return (TWIN_PREFIXES[m.group(1)], (m.group(2) + m.group(3)).lower())
    if pattern_address(name) is not None:
        return ("name", name.lower())
    return None


def _prefix_rank(name):
    for i, prefix in enumerate(PLACEHOLDER_ORDER):
        if name.startswith(prefix):
            return i
    return len(PLACEHOLDER_ORDER)


BS = chr(92)


def defines(text, name):
    """True when `text` defines the function `name` (a head with a parameter list and a `{`, not a declaration or a call)"""
    return re.search(r"(?m)^[A-Za-z_][^;{}()=]*" + BS + "b" + re.escape(name) + BS + "s*" + BS + "([^;{}]*" + BS + ")" + BS + "s*" + BS + "{", text) is not None


def case_twins(root=REPO):
    """Address-spelled names of src/ and include/ code that are two spellings of one name: the hex digits in two letter
    cases (`FUN_00171B50`, `FUN_00171b50`) or the placeholder prefix `FUN_` / `func_` or `D_` / `DAT_`
    (`FUN_001a7020`, `func_001a7020`).

    -> [{"key": "kind:digits", "addr": "%08x", "canonical": spelling, "names": {spelling: {"code": n, "files": [...]}}}]
    sorted by address.  A comment, a string and a `// FUN_XXXXXXXX` marker are not code: marker spellings are the retail
    address, not a name.  The canonical spelling is the one a definition in src/ uses (the rule tools/proto_conflicts.py applies
    to the name of a function in a retail view, and the census applies to placeholders), then a registered one, then the most
    used (least churn), then the one with lower-case hex digits, then the prefix order of the placeholders (`func_` before
    `FUN_`, `DAT_` before `D_`)."""
    registered = {e.name for e in read_registry(root)}
    seen = defaultdict(lambda: defaultdict(lambda: {"code": 0, "files": set()}))
    texts = {}
    for path in source_files(root):
        text = path.read_bytes().decode("latin-1")
        rel = path.relative_to(root).as_posix()
        texts[rel] = text
        for _start, _end, name, region in iter_identifiers(text):
            if region != "code":
                continue
            key = twin_key(name)
            if key is None:
                continue
            row = seen[key][name]
            row["code"] += 1
            row["files"].add(rel)
    out = []
    for key, spellings in seen.items():
        if len(spellings) < 2:
            continue
        addr = pattern_address(next(iter(spellings)))
        if addr is None:
            continue
        for name in registered:
            if name not in spellings and twin_key(name) == key:
                spellings[name]["code"] += 0
        defined = {n for n in spellings if any(defines(texts.get(f, ""), n) for f in spellings[n]["files"])}
        pick = sorted(spellings, key=lambda n: (n not in defined, n not in registered, -spellings[n]["code"], not _hex_lower(n),
                                                _prefix_rank(n), n))
        out.append({"key": "%s:%s" % key, "addr": "%08x" % addr, "canonical": pick[0],
                    "names": {n: {"code": r["code"], "files": sorted(r["files"])} for n, r in sorted(spellings.items())}})
    return sorted(out, key=lambda r: (r["addr"], r["key"]))


def fold_case(root=REPO, twins=None):
    """Rename every non-canonical case twin to its canonical spelling in src/ and include/. -> {"renamed": {...}, "files": [...]}."""
    twins = case_twins(root) if twins is None else twins
    mapping = {n: row["canonical"] for row in twins for n in row["names"] if n != row["canonical"]}
    touched, counts = [], Counter()
    for path in source_files(root):
        text = path.read_bytes().decode("latin-1")
        new, found = rename_in_text(text, mapping)
        if found:
            path.write_bytes(new.encode("latin-1"))
            touched.append(path.relative_to(root).as_posix())
            counts.update(found)
    return {"renamed": dict(counts), "files": touched, "mapping": mapping}


TWIN_ALLOWLIST = "config/name_twins_allowlist.txt"


def read_twin_allowlist(root=REPO):
    """-> {address (8 hex digits, lower case): reason} from the `address | reason` lines of config/name_twins_allowlist.txt.

    The twin groups listed there still spell one address two ways because a unit declares one spelling with other
    types than the header's other spelling (folding them stops the unit compiling or moves a status): the unify
    work retires them one family at a time, and the list may only shrink."""
    path = Path(root) / TWIN_ALLOWLIST
    out = {}
    if not path.is_file():
        return out
    for line in path.read_text(encoding="latin-1").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split("|", 1)]
        if len(parts) == 2 and parts[1] and re.fullmatch(r"[0-9A-Fa-f]{8}", parts[0]):
            out[parts[0].lower()] = parts[1]
    return out


def prune_twin_allowlist(root=REPO):
    """Delete the twin allowlist lines of addresses that are no longer twins; line endings kept. -> count."""
    allow = read_twin_allowlist(root)
    if not allow:
        return 0
    live = {row["addr"] for row in case_twins(root)}
    stale = {a for a in allow if a not in live}
    if not stale:
        return 0
    path = Path(root) / TWIN_ALLOWLIST
    raw = path.read_bytes().decode("latin-1")
    out = []
    for ln in raw.split(chr(10)):
        head = ln.strip().split("|", 1)[0].strip().lower()
        if head in stale and "|" in ln and not ln.lstrip().startswith("#"):
            continue
        out.append(ln)
    path.write_bytes(chr(10).join(out).encode("latin-1"))
    return len(stale)


# ---------------------------------------------------------------- the gate

class Allowed:
    """One line of config/name_dupes_allowlist.txt: `file legacy canonical reason`."""
    __slots__ = ("file", "legacy", "canonical", "reason", "line")

    def __init__(self, file, legacy, canonical, reason, line):
        self.file, self.legacy, self.canonical, self.reason, self.line = file, legacy, canonical, reason, line


def read_allowlist(root=REPO):
    """[Allowed] from config/name_dupes_allowlist.txt (blank lines and `#` comments skipped)."""
    path = Path(root) / ALLOWLIST
    out = []
    if not path.is_file():
        return out
    for number, line in enumerate(path.read_bytes().decode("latin-1").splitlines(), 1):
        text = line.strip()
        if not text or text.startswith("#"):
            continue
        parts = text.split(None, 3)
        parts += [""] * (4 - len(parts))
        out.append(Allowed(parts[0], parts[1], parts[2], parts[3], number))
    return out


def check_allowlist(root=REPO, entries=None, table=None):
    """-> [problem, ...]: an allowlist line the tree no longer needs, a spelling it does not list, a line
    without a reason or whose canonical name is not the name registered for the address."""
    allowed = read_allowlist(root)
    problems = []
    seen = {}
    for item in allowed:
        key = (item.file, item.legacy)
        if key in seen:
            problems.append(f"{ALLOWLIST}:{item.line}: {item.file} {item.legacy} is listed twice (line {seen[key]})")
        seen[key] = item.line
        if len(item.reason.split()) < 3:
            problems.append(f"{ALLOWLIST}:{item.line}: {item.file} {item.legacy} has no reason")
    if table is None:
        table = by_address(read_registry(root) if entries is None else entries)
    legacy = {item.legacy for item in allowed}
    uses = count_uses(legacy, root) if legacy else {}
    listed = {(item.file, item.legacy) for item in allowed}
    for item in allowed:
        if item.file not in uses[item.legacy]["files"]:
            problems.append(f"{ALLOWLIST}:{item.line}: stale, {item.file} no longer spells {item.legacy} "
                            f"(delete the line)")
        addr = pattern_address(item.legacy)
        if addr is not None and item.canonical not in table.get(addr, {}):
            problems.append(f"{ALLOWLIST}:{item.line}: {item.canonical} is not the name registered at "
                            f"{addr:08x}")
    for name in sorted(legacy):
        for file in uses[name]["files"]:
            if (file, name) not in listed:
                problems.append(f"{file}: spells {name}, a second name for an address "
                                f"(use the registered name, or list it in {ALLOWLIST} with a reason)")
    return problems


def prune_stale(root=REPO):
    """Delete the allowlist lines that check_allowlist() reports as stale; the file's line endings are kept. -> count."""
    allowed = read_allowlist(root)
    if not allowed:
        return 0
    legacy = {item.legacy for item in allowed}
    uses = count_uses(legacy, root)
    stale = {item.line for item in allowed if item.file not in uses[item.legacy]["files"]}
    path = root / ALLOWLIST
    raw = path.read_bytes().decode("utf-8")
    lines = raw.split(chr(10))
    keep = [ln for number, ln in enumerate(lines, 1) if number not in stale]
    path.write_bytes(chr(10).join(keep).encode("utf-8"))
    return len(stale)


def gate(root=REPO, out=sys.stdout):
    """Print each address with more than one registered name and each allowlist problem; -> exit code."""
    entries = read_registry(root)
    table = by_address(entries)
    dupes = duplicates(table)
    names = conflicts(entries)
    if dupes:
        print(f"name gate: {len(dupes)} address(es) with more than one registered name "
              f"(python tools/name_dupes.py --plan lists the canonical one)", file=out)
        for addr in sorted(dupes)[:20]:
            places = ", ".join("%s (%s)" % (n, "+".join(sorted({SHORT.get(e.file, e.file) for e in table[addr][n]})))
                               for n in dupes[addr])
            print(f"  {addr:08x}: {places}", file=out)
        if len(dupes) > 20:
            print(f"  ... {len(dupes) - 20} more", file=out)
    if names:
        print(f"name gate: {len(names)} name(s) registered at more than one address", file=out)
        for name in sorted(names)[:10]:
            print(f"  {name}: " + ", ".join("%08x" % a for a in sorted(names[name])), file=out)
    twins_all = case_twins(root)
    twin_allow = read_twin_allowlist(root)
    twins = [row for row in twins_all if row["addr"] not in twin_allow]
    twin_stale = sorted(set(twin_allow) - {row["addr"] for row in twins_all})
    if twin_stale:
        print(f"name gate: {len(twin_stale)} stale line(s) in {TWIN_ALLOWLIST} (the address no longer has two spellings: "
              "--prune-stale deletes them)", file=out)
        for addr in twin_stale[:20]:
            print(f"  {addr}", file=out)
    if twins:
        print(f"name gate: {len(twins)} address-spelled name(s) spelled two ways (hex letter case, FUN_ / func_, D_ / DAT_) "
              "(python tools/name_dupes.py --twins; --fold-twins renames them)", file=out)
        for row in twins[:20]:
            print(f"  {row['addr']}: " + ", ".join(
                f"{n}{'*' if n == row['canonical'] else ''} ({r['code']})" for n, r in row["names"].items()), file=out)
        if len(twins) > 20:
            print(f"  ... {len(twins) - 20} more", file=out)
    problems = check_allowlist(root, entries, table)
    if problems:
        print(f"name gate: {len(problems)} problem(s) with the legacy spellings ({ALLOWLIST})", file=out)
        for problem in problems[:20]:
            print("  " + problem, file=out)
        if len(problems) > 20:
            print(f"  ... {len(problems) - 20} more", file=out)
    statics = static_dupes(root)
    if statics:
        print(f"name gate: {len(statics)} retail object(s) declared as a file-local static in two or more files "
              "(python tools/name_dupes.py --statics lists them)", file=out)
        for addr, kind, rows in statics[:10]:
            print(f"  {addr:08x} ({kind}): " + ", ".join(f"{rel}:{name}" for rel, name, _uses in rows), file=out)
    name_dupes_, name_stale = static_name_dupes(root)
    if name_dupes_:
        print(f"name gate: {len(name_dupes_)} file-local static(s) declared with one name, type and size in two or more units that use them "
              "(python tools/name_dupes.py --statics lists them; one retail object is one declaration, or list the twin units in "
              f"{STATIC_TWINS})", file=out)
        for name, kind, dims, rows in name_dupes_[:10]:
            print(f"  {name} ({kind}{dims}): " + ", ".join(unit for unit, _u, _a in rows), file=out)
    if name_stale:
        print(f"name gate: {len(name_stale)} stale line(s) in {STATIC_TWINS} (the name is no longer a static in two units): "
              + ", ".join(name_stale[:10]), file=out)
    externs = extern_twins(root)
    if externs:
        print(f"name gate: {len(externs)} extern object(s) declared more than once in one translation unit "
              "(python tools/name_dupes.py --externs lists them; one retail object is one declaration: keep the header's, or the first)", file=out)
        for unit, name, sites in externs[:10]:
            print(f"  {unit}: {name} at " + ", ".join(f"{f}:{n}" for f, n in sites), file=out)
        if len(externs) > 10:
            print(f"  ... {len(externs) - 10} more", file=out)
    owners, owner_stale = extern_owner_gate(root)
    if owners:
        print(f"name gate: {len(owners)} named extern object(s) with no owner header: declared in the .c files of two or more units, or in a .c "
              f"while a header declares them (python tools/name_dupes.py --owners lists them; declare once in the owner's header, or list the name in "
              f"{EXTERN_OWNER_ALLOWLIST} with the reason)", file=out)
        for name, (kind, where) in list(owners.items())[:10]:
            print(f"  {name} ({kind}): " + ", ".join(where), file=out)
    if owner_stale:
        print(f"name gate: {len(owner_stale)} stale line(s) in {EXTERN_OWNER_ALLOWLIST}: " + ", ".join(owner_stale[:10]), file=out)
    defs = definition_twins(root)
    if defs:
        print(f"name gate: {len(defs)} global(s) defined in two or more translation units "
              "(python tools/name_dupes.py --definitions lists them; define it once in the owner unit and declare it extern in the owner's header)", file=out)
        for name, us in list(defs.items())[:10]:
            print(f"  {name}: " + ", ".join(us), file=out)
    bad = dupes or names or problems or twins or twin_stale or statics or name_dupes_ or name_stale or externs or owners or owner_stale or defs
    if not bad:
        print("name gate: every registered address has one name", file=out)
    return 1 if bad else 0


# ---------------------------------------------------------------- command line

GP_VALUE = 0x7D2CF0          # the small-data base: a gp-relative placeholder (`uGpffffb59c`, `GP -0x49D4`) is GP_VALUE + its offset
STATIC_DECL = re.compile(r"(?m)^static [^\n;=(]*?\b(\w+)(?:\[[^\]\n]*\])*[ \t]*(?:=[^;\n]*)?;[ \t]*//([^\n]*)\n")


def comment_addresses(comment):
    """The retail data addresses a trailing comment names: `007ce2f4`, `DAT_007ce2f4`, `uGpffffb59c`, `GP -0x49D4`."""
    found = set()
    for m in re.finditer(r"(?:0x|DAT_|D_|\b)([0-9a-fA-F]{8})\b", comment):
        value = int(m.group(1), 16)
        if 0x5A0000 <= value < 0xA00000:
            found.add(value)
    for m in re.finditer(r"[a-z]?[a-z]Gp(ffff[0-9a-fA-F]{4})\b", comment):
        found.add(GP_VALUE + int(m.group(1), 16) - (1 << 32))
    for m in re.finditer(r"GP -0x([0-9a-fA-F]+)", comment):
        found.add(GP_VALUE - int(m.group(1), 16))
    return found


def static_dupes(root=REPO):
    """Retail objects declared as a file-local `static` in two or more files of src/ (the declaration's trailing comment names the
    address): one retail object, several C objects.  -> [(addr, kind, [(file, name, uses)])], kind `shared` when two files read or
    write it (it needs one registered global declared in a header) or `dead` when one file uses it and the others only declare it."""
    seen = defaultdict(list)
    for path in sorted((Path(root) / "src").rglob("*.c")):
        text = path.read_bytes().decode("latin-1").replace("\r\n", "\n")
        rel = path.relative_to(root).as_posix()
        for m in STATIC_DECL.finditer(text):
            name = m.group(1)
            uses = len(re.findall(r"\b%s\b" % re.escape(name), text)) - 1
            for addr in comment_addresses(m.group(2)):
                seen[addr].append((rel, name, uses))
    found = []
    for addr, rows in sorted(seen.items()):
        if len({row[0] for row in rows}) < 2:
            continue
        live = {row[0] for row in rows if row[2] > 0}
        found.append((addr, "shared" if len(live) > 1 else "dead", rows))
    # a static in one file and an address-spelled placeholder (`D_007ce304`, `iGpffffb614`) in the code of another: the placeholder
    # reaches the retail object by address, so the static is a second C object for it
    spelled = defaultdict(Counter)
    for path in sorted((Path(root) / "src").rglob("*.c")):
        text = path.read_bytes().decode("latin-1").replace(chr(13) + chr(10), chr(10))
        rel = path.relative_to(root).as_posix()
        for _start, _end, name, region in iter_identifiers(text):
            if region == "code" and name[:1] in "DiufpsbgcP" and any(ch.isdigit() for ch in name):
                line_start = text.rfind(chr(10), 0, _start) + 1
                if text[line_start:_start].lstrip().startswith("extern"):
                    continue                       # the declaration itself is not a use
                addr = pattern_address(name)
                if addr in seen and rel not in {row[0] for row in seen[addr]}:
                    spelled[addr][(rel, name)] += 1
    for addr, uses in sorted(spelled.items()):
        if any(row[2] > 0 for row in seen[addr]):
            rows = list(seen[addr]) + [(rel, name, n) for (rel, name), n in sorted(uses.items())]
            found.append((addr, "static+extern", rows))
    return found


# ---------------------------------------------------------------- statics duplicated by name, type and size

# static_dupes() sees a duplicate only when the declaration's trailing comment names the retail address. A file-local static without
# one (`static u32* sBrpSeq;`, `static BpTutaWork* sBpTutaWork;`) is invisible to it: the work pointer of a module declared as the
# module's own static in three files was three C objects for one retail object, and nothing failed. This check groups every file-scope
# `static` by NAME, TYPE and ARRAY SIZE across src/ and reports a group when two or more files declare it and two or more of them use it.
# Not a duplicate: statics whose comments name different addresses (two `static u32 sNextId = 1; // 007cc530 / 007cc51c`: separate
# objects), and the twin units of the same retail library that each link their own copy (the SFD player in h_cutin, h_perefect2,
# h_sfdply, h_sndcom and uttmx): those are reviewed one name per line in config/static_twins_allowlist.txt (name | reason); the list
# may only shrink and a line whose name is no longer declared twice fails the gate.
STATIC_TWINS = "config/static_twins_allowlist.txt"
STATIC_ANY = re.compile(r"(?m)^static[ \t]+(?!inline\b)([^\n;=(]*?)\b(\w+)((?:\[[^\]\n]*\])*)[ \t]*(?:=[^;]*)?;[ \t]*(?://([^\n]*))?$")
THIRD_PARTY_STATICS = ("src/rw/", "src/cri/", "src/sce/", "src/lib/")


def read_static_twins(root=REPO):
    """-> {name: reason} from config/static_twins_allowlist.txt (`name | reason`)."""
    path = Path(root) / STATIC_TWINS
    out = {}
    if path.is_file():
        for line in path.read_text(encoding="latin-1").splitlines():
            line = line.strip()
            if line and not line.startswith("#"):
                parts = [p.strip() for p in line.split("|", 1)]
                if len(parts) == 2 and parts[1]:
                    out[parts[0]] = parts[1]
    return out


PART_INCLUDE = re.compile(r'(?m)^[ \t]*#[ \t]*include[ \t]+"([^"]+\.c)"')


def static_name_groups(root=REPO):
    """-> {(name, type, dims): [(unit, uses, {addresses named in the comment})]} for the statics declared in two or more UNITS of the
    first-party src/ (a unit and the `.c` parts it includes are one translation unit: a static there is one object) and used in at least
    two of them, minus the groups whose comments give every unit a different retail address."""
    texts = {}
    for path in sorted((Path(root) / "src").rglob("*.c")):
        rel = path.relative_to(root).as_posix()
        if not rel.startswith(THIRD_PARTY_STATICS):
            texts[rel] = path.read_bytes().decode("latin-1").replace("\r\n", "\n")
    unit_of = {rel: rel for rel in texts}
    for rel, text in texts.items():
        for m in PART_INCLUDE.finditer(text):
            tail = m.group(1).replace("\\", "/").split("../")[-1].lstrip("/")
            part = next((other for other in texts if other == tail or other.endswith("/" + tail)), None)
            if part and part != rel:
                unit_of[part] = rel
    seen = defaultdict(lambda: defaultdict(lambda: [0, set()]))
    for rel, text in texts.items():
        for m in STATIC_ANY.finditer(text):
            kind = re.sub(r"\bconst\b", "", m.group(1))
            kind = re.sub(r"\s+", "", kind)
            name = m.group(2)
            row = seen[(name, kind, re.sub(r"\s+", "", m.group(3)))][unit_of[rel]]
            row[0] += len(re.findall(r"\b%s\b" % re.escape(name), text)) - 1
            row[1] |= comment_addresses(m.group(4) or "")
    found = {}
    for key, units in seen.items():
        if len(units) < 2 or sum(1 for row in units.values() if row[0] > 0) < 2:
            continue
        rows = [(unit, row[0], row[1]) for unit, row in sorted(units.items())]
        addrs = [row[2] for row in rows]
        if all(addrs) and all(not (a & b) for i, a in enumerate(addrs) for b in addrs[i + 1:]):
            continue                          # every unit names its own retail address: separate objects
        found[key] = rows
    return found


def static_name_dupes(root=REPO):
    """-> ([(name, type, dims, rows)] not in the allowlist, [stale allowlist names])."""
    groups = static_name_groups(root)
    allow = read_static_twins(root)
    bad = [(k[0], k[1], k[2], rows) for k, rows in sorted(groups.items()) if k[0] not in allow]
    stale = sorted(set(allow) - {k[0] for k in groups})
    return bad, stale


def print_static_dupes(found, out=sys.stdout):
    for addr, kind, rows in found:
        out.write("%08x  %s\n" % (addr, kind))
        for rel, name, uses in rows:
            out.write("    %-44s %-28s %d use(s)\n" % (rel, name, uses))
    out.write("%d address(es) with a static in two or more files, or a static and a placeholder spelling of it in another file (%d shared, %d dead copies, %d static+extern)" % (len(found), sum(1 for f in found if f[1] == "shared"), sum(1 for f in found if f[1] == "dead"), sum(1 for f in found if f[1] == "static+extern")) + chr(10))


# ---------------------------------------------------------------- one extern, one declaration per translation unit

# One retail object is one declaration. The checks above catch it declared as two statics, or under two names; a translation unit
# that declares the same extern twice (`extern u8 gFrFontCurrentSlot;` in frTagTable.c and again in the _frFont.c part it includes,
# `extern f32 gHalfPi;` in a .c and in kwln.h) is the same object named twice in one place: the second line says nothing the first
# did not, and when the two disagree (a `u8` there, a `u32` here) one of them is wrong and the compiler may not say so. A unit is
# a `.c` and the `.c` parts it includes (PART_INCLUDE), plus the first-party headers they include. Function prototypes are not
# looked at (tools/protos_lint.py and the unity rules do that).
EXTERN_DECL = re.compile(r"(?m)^[ \t]*extern[ \t]+(?!\"C\")([^\n;(]*?)\b(\w+)((?:\[[^\]\n]*\])*)[ \t]*;")
VENDOR_INCLUDE = ("rw/", "cri/", "cri_", "sce/", "libm.h")
THIRD_PARTY_UNITS = ("src/rw/", "src/cri/", "src/sce/", "src/lib/", "src/libc_core.c", "src/crt0.c", "src/libcdvd.c",
                     "src/_divdi3.c", "src/_moddi3.c")


def _blank_comments(text):
    text = re.sub(r"/[*].*?[*]/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)
    return re.sub(r"//[^\n]*", lambda m: " " * len(m.group(0)), text)


def translation_units(root=REPO):
    """-> ({file: text}, {unit .c: [its files]}) for the first-party `.c` files of src/; a part belongs to the unit that includes it."""
    root = Path(root)
    texts = {}
    for path in sorted((root / "src").rglob("*.c")):
        rel = path.relative_to(root).as_posix()
        if not rel.startswith(THIRD_PARTY_UNITS):
            texts[rel] = path.read_bytes().decode("latin-1").replace("\r\n", "\n")
    unit_of = {rel: rel for rel in texts}
    for rel, text in texts.items():
        for m in PART_INCLUDE.finditer(text):
            tail = m.group(1).replace(chr(92), "/").split("../")[-1].lstrip("/")
            part = next((other for other in texts if other == tail or other.endswith("/" + tail)), None)
            if part and part != rel:
                unit_of[part] = rel
    units = defaultdict(list)
    for rel in texts:
        units[unit_of[rel]].append(rel)
    return texts, dict(units)


def _header_closure(root, texts, files):
    """-> {header path: text} of the first-party headers the files include, transitively (`.c` parts excluded)."""
    root = Path(root)
    seen = {}
    todo = [m.group(1) for f in files for m in re.finditer(r'(?m)^[ \t]*#[ \t]*include[ \t]+"([^"]+)"', texts[f])]
    while todo:
        name = todo.pop()
        if name.endswith(".c") or name.startswith(VENDOR_INCLUDE):
            continue
        path = next((root / base / name for base in ("include", "src") if (root / base / name).is_file()), None)
        if path is None or path in seen:
            continue
        seen[path] = path.read_bytes().decode("latin-1").replace("\r\n", "\n")
        todo += [m.group(1) for m in re.finditer(r'(?m)^[ \t]*#[ \t]*include[ \t]+"([^"]+)"', seen[path])]
    return seen


def extern_twins(root=REPO):
    """-> [(unit, name, [(file, line)])] for the extern data objects a translation unit declares two or more times."""
    root = Path(root)
    texts, units = translation_units(root)
    found = []
    for unit, files in sorted(units.items()):
        where = defaultdict(list)
        for f in files:
            for m in EXTERN_DECL.finditer(_blank_comments(texts[f])):
                where[m.group(2)].append((f, texts[f].count("\n", 0, m.start()) + 1))
        for path, text in _header_closure(root, texts, files).items():
            for m in EXTERN_DECL.finditer(_blank_comments(text)):
                where[m.group(2)].append((path.relative_to(root).as_posix(), text.count("\n", 0, m.start()) + 1))
        for name, sites in sorted(where.items()):
            if len(sites) >= 2:
                found.append((unit, name, sites))
    return found


def print_extern_twins(found, out=sys.stdout):
    for unit, name, sites in found:
        out.write(f"{unit}: extern `{name}` is declared {len(sites)} times: " + ", ".join(f"{f}:{n}" for f, n in sites) + "\n")
    out.write(f"extern gate: {len(found)} extern object(s) declared more than once in one translation unit\n")


# ---------------------------------------------------------------- one extern object, one owner header

# A named object that two translation units each declare in their own .c (`extern f32 gSflPanelGlowPulse;` in btlUnit.c, btlVoice.c,
# k_fldFrame.c and sfl_panel.c) has no owner: each unit decides its type, the types drift apart (a `u32` there, a `f32` here;
# `u8[]` for a table another file types as a struct array; `f32[1]` for a scalar), and a rename or a retype must find every copy.
# The retail object is one: declare it once, in the header of the module that owns it, and include that header. A .c that declares
# an object a first-party header already declares says the same thing a second time, usually because it does not include the header.
# Placeholder spellings (`DAT_007ce5d8`, `iGpffffb598`, a `pcRam...`) are not named objects yet and are the census's, not this
# check's. A reviewed exception is one name per line in config/extern_owner_allowlist.txt (name | reason): an object that really has
# two types in retail's code, or a unit whose local prototypes conflict with the header; the list may only shrink, and a line whose
# name no longer has a finding fails the gate.
EXTERN_OWNER_ALLOWLIST = "config/extern_owner_allowlist.txt"
PLACEHOLDER_NAME = re.compile(r"[0-9a-fA-F]{8}|Gp(?:ffff|0000)[0-9a-fA-F]{4}|^gp0x|^LAB_|^FUN_|^func_|^pcRam|^puRam")


def read_extern_owner_allowlist(root=REPO):
    path = Path(root) / EXTERN_OWNER_ALLOWLIST
    out = {}
    if path.is_file():
        for raw in path.read_text(encoding="latin-1").splitlines():
            line = raw.strip()
            if line and not line.startswith("#") and "|" in line:
                name, _sep, reason = line.partition("|")
                out[name.strip()] = reason.strip()
    return out


def extern_owner_findings(root=REPO):
    """-> {name: ("cross", [units]) | ("header", [files])} for named extern objects declared in the .c files of two or more units, or
    in a .c while a first-party header declares them (before the allowlist)."""
    root = Path(root)
    texts, units = translation_units(root)
    unit_of = {f: u for u, files in units.items() for f in files}
    in_header = defaultdict(list)
    for path in sorted((root / "include").rglob("*.h")):
        rel = path.relative_to(root).as_posix()
        if rel.startswith(("include/rw/", "include/cri/", "include/sce/", "include/lib/")):
            continue
        for m in EXTERN_DECL.finditer(_blank_comments(path.read_bytes().decode("latin-1").replace("\r\n", "\n"))):
            in_header[m.group(2)].append(rel)
    in_c = defaultdict(set)
    for f, text in texts.items():
        for m in EXTERN_DECL.finditer(_blank_comments(text)):
            if not PLACEHOLDER_NAME.search(m.group(2)):
                in_c[m.group(2)].add((unit_of[f], f))
    found = {}
    for name, sites in sorted(in_c.items()):
        if name in in_header:
            found[name] = ("header", sorted(f for _u, f in sites))
        elif len({u for u, _f in sites}) >= 2:
            found[name] = ("cross", sorted({u for u, _f in sites}))
    return found


def extern_owner_gate(root=REPO):
    """-> ({name: finding} not in the allowlist, [stale allowlist names])."""
    found = extern_owner_findings(root)
    allow = read_extern_owner_allowlist(root)
    return {n: v for n, v in found.items() if n not in allow}, sorted(set(allow) - set(found))


def print_extern_owner(found, stale, out=sys.stdout):
    for name, (kind, where) in found.items():
        why = "declared in the .c files of " if kind == "cross" else "declared in a .c while a header declares it: "
        out.write(f"extern `{name}` {why}{', '.join(where)}\n")
    for name in stale:
        out.write(f"stale line in {EXTERN_OWNER_ALLOWLIST}: `{name}` has no finding any more\n")
    out.write(f"extern-owner gate: {len(found)} object(s) without one owner header, {len(stale)} stale allowlist line(s)\n")


# ---------------------------------------------------------------- one global, one definition

# The same non-static data object defined in two translation units (`u32 gHeapCursor; // 007ce040` in h_malloc.c, h_fileSetup.c and
# h_memcard.c; `HPad gPads[..]` in h_pad.c and h_dbprt.c; a tentative `float gPI;` in four fcl files beside kwln.c's `f32 gPI = ...`)
# is one retail object with several C definitions: the link keeps one section per definition, a retype lands in one copy, and the
# copies may disagree on the initial value. Define it in the unit that owns it; every other unit declares it extern through the owner's
# header. Placeholder spellings (`LAB_...`, address-named) are not named objects yet. A unit and the .c parts it includes are one unit.
GLOBAL_DEF = re.compile(
    r"(?m)^(?!extern\b|static\b|typedef\b|#|return\b|else\b|case\b|goto\b)"
    r"((?:(?:const|volatile|unsigned|signed|struct|enum|union)[ \t]+)*[A-Za-z_]\w*(?:[ \t]*\*+[ \t]*|[ \t]+)(?:const[ \t]+)?)"
    r"(\w+)((?:\[[^\]\n]*\])*)[ \t]*(?:=[^\n;]*(?:;|\{|,)?|;)[ \t]*$")


def definition_twins(root=REPO):
    """-> {name: [units]} for the named non-static data objects defined in two or more translation units."""
    root = Path(root)
    texts, units = translation_units(root)
    defined = defaultdict(set)
    for unit, files in units.items():
        for f in files:
            depth = 0
            keep = []
            previous = ""
            knr_block = False
            for line in _blank_comments(texts[f]).split("\n"):
                # a K&R definition `void f(slot, count)` / `char slot;` / `int count;` declares parameters, not globals:
                # every declaration line up to the `{` belongs to it, not only the first one
                knr = previous.endswith(")") and not previous.startswith((" ", "\t")) and "(" in previous
                if knr:
                    knr_block = True
                elif knr_block and line.strip() and not (line.strip().endswith(";") and not line.startswith((" ", "\t"))):
                    knr_block = False
                keep.append("" if (depth or knr_block) else line)
                depth += line.count("{") - line.count("}")
                if line.strip():
                    previous = line.rstrip()
            for m in GLOBAL_DEF.finditer("\n".join(keep)):
                if not PLACEHOLDER_NAME.search(m.group(2)):
                    defined[m.group(2)].add(unit)
    return {name: sorted(us) for name, us in sorted(defined.items()) if len(us) >= 2}


def print_definition_twins(found, out=sys.stdout):
    for name, us in found.items():
        out.write(f"`{name}` is defined in {len(us)} translation units: {', '.join(us)}\n")
    out.write(f"definition gate: {len(found)} global(s) defined in more than one translation unit\n")


def print_report(report, show_all=False, out=sys.stdout):
    rows = report["addresses"]
    fam = Counter(family(r) for r in rows)
    extras = sum(len(r["names"]) - 1 for r in rows)
    print(f"addresses with more than one registered name: {len(rows)}   extra names: {extras}", file=out)
    for name, count in sorted(fam.items(), key=lambda kv: -kv[1]):
        print(f"  {name:<30} {count:>5}", file=out)
    print(f"  need review (several real names): {sum(1 for r in rows if r['review'])}", file=out)
    if report["conflicts"]:
        print(f"names registered at more than one address: {len(report['conflicts'])}", file=out)
    for row in rows if show_all else [r for r in rows if r["review"]]:
        print(f"{row['addr']}  -> {row['canonical']}  ({row['reason']}){'  REVIEW' if row['review'] else ''}", file=out)
        for item in row["names"]:
            mark = "*" if item["canonical"] else " "
            print(f"    {mark} {item['name']:<44} {item['tier']:<11} "
                  f"uses {item['code'] + item['comment']:>4} in {len(item['source_files']):>3} file(s)  "
                  f"{' '.join(item['files'])}", file=out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--gate", action="store_true", help="exit 1 when an address has more than one name")
    ap.add_argument("--prune-stale", action="store_true",
                    help="delete the allowlist lines whose file no longer spells the legacy name, then run the gate")
    ap.add_argument("--json", help="write the census as JSON")
    ap.add_argument("--all", action="store_true", help="print every address, not only those needing review")
    ap.add_argument("--plan", action="store_true", help="print the extra names and what each becomes")
    ap.add_argument("--spellings", action="store_true",
                    help="list address-spelled names in src/ and include/ that are not the registered name")
    ap.add_argument("--statics", action="store_true",
                    help="report retail objects that two or more files declare as their own `static` (an address in the comment); with --gate exit 1 on any")
    ap.add_argument("--externs", action="store_true",
                    help="report extern objects a translation unit (a .c, its parts and its headers) declares more than once; with --gate exit 1 on any")
    ap.add_argument("--owners", action="store_true",
                    help="report named extern objects declared in the .c files of two or more units, or in a .c while a header declares them; with --gate exit 1 on any")
    ap.add_argument("--definitions", action="store_true",
                    help="report named globals defined in two or more translation units; with --gate exit 1 on any")
    ap.add_argument("--apply", nargs="+", metavar="ADDR", help="rename and delete for these addresses (hex)")
    ap.add_argument("--twins", "--case-twins", dest="twins", action="store_true",
                    help="list address-spelled names that are two spellings of one name: hex letter case, FUN_ / func_, D_ / DAT_")
    ap.add_argument("--write-twin-allowlist", action="store_true",
                    help="list the remaining twin groups in config/name_twins_allowlist.txt (a one-off for the first fold; the list may only shrink)")
    ap.add_argument("--fold-twins", "--fold-case", dest="fold_twins", action="store_true",
                    help="rename every twin to its canonical spelling (src/ and include/)")
    args = ap.parse_args(argv)

    if args.definitions:
        found = definition_twins()
        print_definition_twins(found)
        return 1 if (args.gate and found) else 0
    if args.owners:
        found, stale = extern_owner_gate()
        print_extern_owner(found, stale)
        return 1 if (args.gate and (found or stale)) else 0
    if args.externs:
        found = extern_twins()
        print_extern_twins(found)
        return 1 if (args.gate and found) else 0
    if args.statics:
        found = static_dupes()
        print_static_dupes(found)
        bad, stale = static_name_dupes()
        for name, kind, dims, rows in bad:
            print(f"{name} ({kind}{dims}) declared in {len(rows)} units that use it")
            for unit, uses, _addrs in rows:
                print("    %-44s %d use(s)" % (unit, uses))
        for name in stale:
            print(f"stale line in {STATIC_TWINS}: {name}")
        print(f"{len(bad)} static name(s) declared in two or more units that use them, {len(stale)} stale allowlist line(s)")
        return 1 if (args.gate and (found or bad or stale)) else 0
    if args.prune_stale:
        pruned = prune_stale()
        print(f"{ALLOWLIST}: {pruned} stale line(s) deleted")
        pruned = prune_twin_allowlist()
        print(f"{TWIN_ALLOWLIST}: {pruned} stale line(s) deleted")
        return gate()
    if args.gate:
        return gate()
    if args.twins:
        twins = case_twins()
        for row in twins:
            print(f"{row['addr']}: " + ", ".join(
                f"{n}{'*' if n == row['canonical'] else ''} ({r['code']} in {len(r['files'])} file(s))"
                for n, r in row["names"].items()))
        print(f"{len(twins)} twin(s)")
        return 0
    if args.write_twin_allowlist:
        rows = case_twins()
        lines = ["# Address-spelled twin groups (`FUN_x` beside `func_x`, `D_x` beside `DAT_x`, hex case) that tools/name_dupes.py --gate tolerates:",
                 "# a unit declares one spelling with other types than the header's other spelling, so folding the group stops that unit",
                 "# compiling or moves a status. One line per address; the unify work (tools/auto_unify.py families) retires them, and the",
                 "# list may only shrink: fold the group (--fold-twins), then --prune-stale deletes the line.",
                 "#",
                 "#   address | spellings (uses)"]
        for row in rows:
            spell = ", ".join(f"{n}{'*' if n == row['canonical'] else ''} ({r['code']})" for n, r in row["names"].items())
            lines.append(f"{row['addr']} | {spell}")
        (REPO / TWIN_ALLOWLIST).write_bytes((chr(10).join(lines) + chr(10)).encode("latin-1"))
        print(f"wrote {TWIN_ALLOWLIST}: {len(rows)} address(es)")
        return 0
    if args.fold_twins:
        result = fold_case()
        print(f"renamed {sum(result['renamed'].values())} use(s) of {len(result['renamed'])} name(s) in {len(result['files'])} file(s)")
        return 0
    if args.spellings:
        found = legacy_spellings()
        total = 0
        for name, row in sorted(found.items(), key=lambda kv: (kv[1]["addr"], kv[0])):
            uses = row["code"] + row["comment"]
            total += uses
            print(f"{row['addr']} {name:<28} -> {','.join(row['registered']):<36} {uses:>4} use(s) in {len(row['files'])} file(s)")
        print(f"{len(found)} legacy spelling(s), {total} use(s)")
        return 0
    report = census()
    if args.json:
        Path(args.json).write_text(json.dumps(report, indent=1) + "\n")
        print(f"wrote {args.json}")
    if args.apply:
        result = apply_plan(report, args.apply)
        print(f"renamed {sum(result['renamed'].values())} use(s) of {len(result['renamed'])} name(s) "
              f"in {len(result['files'])} file(s)")
        return 0
    if args.plan:
        mapping, _lines = plan_renames(report)
        for name, canonical in sorted(mapping.items(), key=lambda kv: (kv[1], kv[0])):
            print(f"{name} -> {canonical}")
        return 0
    print_report(report, show_all=args.all)
    return 0


if __name__ == "__main__":
    sys.exit(main())
