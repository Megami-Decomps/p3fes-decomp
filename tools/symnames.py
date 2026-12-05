#!/usr/bin/env python3
"""Which retail address does a symbol name stand for?  (docs/linking.md, "names")

The C sources name retail objects in several ways, and the linker has to be told where each
one is.  `name_address(name)` answers from, in order:

1. config/symbols_recovered.txt and config/symbol_addrs.txt: registered names; and
   config/symbol_aliases.txt, `alias = existing name`: a second name a source uses for an address
   that already has one (a K&R prototype that gives one function another return type), so the
   address is registered once;
2. the marked functions of src/**: a function defined in one unit but called from another
   (`btlFormationReleaseState`, `nmMesWindowOpenCurrent`) is where its `// FUN_xxxxxxxx`
   marker says it is;
3. `#pragma alias nickname real` lines in src/**: mwcc ignores the pragma, so the object
   references `nickname`; it stands for `real`, whatever `real` resolves to (the tools read
   the pragma the same way);
4. names that spell an address: `FUN_0019d3f0`, `func_001016b0`, `DAT_007ce3d0`,
   `D_0096009c`, `PTR_s_tomorrow_006a3bfc`, with an alias suffix (`DAT_007ce3d0_abs`) or a
   Ghidra string name (`s_text_006837af`);
5. gp-relative names: `fGpffff80e0`, `iGpffffb730`, `puGpffffa850`, `gp0xffffb714` are
   `_gp` plus a signed offset (`_gp` is registered with `type:gp`).

A name none of these knows (an unregistered nickname, an SDK function nobody has named)
returns None: the unit that references it cannot link until it is registered
(`tools/infer_symbols.py` proposes the missing entries from the retail bytes).
"""
from __future__ import annotations

import json
import os
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "tools"))

ENTRY_RE = re.compile(r"\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0[xX][0-9A-Fa-f]+)")
PRAGMA_RE = re.compile(r"^\s*#\s*pragma\s+alias\s+(\S+)\s+(\S+)", re.MULTILINE)
ADDRESS_NAME_RE = re.compile(
    r"_?(?:PTR_)*(?:FUN|func|D|DAT|LAB|jtbl|PTR)_(?:[A-Za-z_]*?_)?([0-9A-Fa-f]{8})(?:_[A-Za-z0-9_]+)?$")
GHIDRA_STRING_RE = re.compile(r"(?:PTR_)?[su]_[\w]*?_([0-9a-f]{8})$")
# a global defined in a unit with its retail address in the trailing comment:
#     f32 gPI = 3.14159274;      // 007cae58
DATA_COMMENT_RE = re.compile(
    r"^(?!static\b|extern\b|typedef\b|#)[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)[ \t]*(?:\[[^\]\n]*\][ \t]*)*"
    r"(?:=[^;\n]*)?;[ \t]*//[ \t]*([0-9a-fA-F]{8})\b", re.MULTILINE)
GP_NAME_RE = re.compile(r"(?:[a-z]{1,3}Gp|gp0x)([0-9a-f]{8})(?:_[A-Za-z0-9_]+)?$")

_registered: dict[str, int] | None = None
_alias_file: dict[str, str] | None = None
_gp: int | None = None
_source: tuple[dict[str, int], dict[str, str]] | None = None
_marker_addrs: set[int] = set()
_resolved: dict[str, int | None] = {}


def reset() -> None:
    """Forget every cached table (tests that patch REPO or the config files)."""
    global _registered, _gp, _source, _alias_file
    _registered, _gp, _source, _alias_file = None, None, None, None
    _resolved.clear()


ALIAS_RE = re.compile(r"\s*([A-Za-z_.$][\w.$]*)\s*=\s*([A-Za-z_.$][\w.$]*)\s*;?")


def alias_file() -> dict[str, str]:
    """{alias: existing name} from config/symbol_aliases.txt."""
    global _alias_file
    if _alias_file is None:
        table: dict[str, str] = {}
        path = REPO / "config" / "symbol_aliases.txt"
        if path.is_file():
            for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
                m = ALIAS_RE.match(line.split("//", 1)[0].split("#", 1)[0])
                if m:
                    table[m.group(1)] = m.group(2)
        _alias_file = table
    return _alias_file


def _read_registered() -> None:
    global _registered, _gp
    table: dict[str, int] = {}
    gp = None
    for name in ("symbol_addrs.txt", "symbols_recovered.txt"):
        path = REPO / "config" / name
        if not path.is_file():
            continue
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            m = ENTRY_RE.match(line)
            if not m:
                continue
            if "type:gp" in line:
                gp = int(m.group(2), 16)
            else:
                table[m.group(1)] = int(m.group(2), 16)
    _registered, _gp = table, gp


def registered() -> dict[str, int]:
    if _registered is None:
        _read_registered()
    return _registered  # type: ignore[return-value]


def gp_value() -> int | None:
    if _registered is None:
        _read_registered()
    return _gp


def _cache_path() -> Path:
    return REPO / "build" / ".source_names.json"


def source_names() -> tuple[dict[str, int], dict[str, str]]:
    """({function name: retail address}, {alias: target}) from every unit under src/.

    Cached per file (size and mtime) in build/.source_names.json, so only an edited file is
    scanned again."""
    global _source
    if _source is not None:
        return _source
    import verify as V
    cache: dict = {}
    try:
        cache = json.loads(_cache_path().read_text(encoding="utf-8"))
    except (OSError, ValueError):
        cache = {}
    entries: dict = {}
    changed = False
    for path in sorted((REPO / "src").rglob("*.c")):
        # Scratch copies from the permuter and probe tools (.permute_*.c, *.match.c) are
        # gitignored and can vanish mid-scan; they name nothing.
        if path.name.startswith(".permute_") or path.name.endswith(".match.c"):
            continue
        rel = path.relative_to(REPO).as_posix()
        try:
            stat = path.stat()
        except FileNotFoundError:
            continue
        key = [stat.st_size, stat.st_mtime_ns]
        entry = cache.get(rel)
        if not entry or entry.get("k") != key:
            changed = True
            try:
                markers = V.scan_markers(path)
            except Exception:  # noqa: BLE001 - a file that does not scan names nothing
                markers = []
            text = path.read_text(encoding="utf-8", errors="replace")
            entry = {"k": key,
                     "f": [[m["name"], m["addr"]] for m in markers if m["name"]],
                     "a": [list(p) for p in PRAGMA_RE.findall(text)],
                     "d": [[n, int(a, 16)] for n, a in DATA_COMMENT_RE.findall(text)]}
        entries[rel] = entry
    if changed or set(entries) != set(cache):
        try:
            _cache_path().parent.mkdir(parents=True, exist_ok=True)
            tmp = _cache_path().with_name(f".source_names.{os.getpid()}.tmp")
            tmp.write_text(json.dumps(entries, separators=(",", ":")), encoding="utf-8")
            os.replace(tmp, _cache_path())
        except OSError:
            pass
    functions: dict[str, int] = {}
    alias_targets: dict[str, set[str]] = {}
    _marker_addrs.clear()
    for entry in entries.values():
        for name, addr in entry["f"] + entry.get("d", []):
            functions.setdefault(name, addr)
        _marker_addrs.update(addr for _name, addr in entry["f"])
        for alias, target in entry["a"]:
            if alias != target:
                alias_targets.setdefault(alias, set()).add(target)
    # an alias that two files point at different objects is ambiguous: leave it unresolved
    aliases = {a: next(iter(t)) for a, t in alias_targets.items() if len(t) == 1}
    _source = (functions, aliases)
    return _source


TABLES = "build/source_names.json"


def write_tables() -> bool:
    """Write the source-derived name tables to build/source_names.json, only when they
    changed.  The eligibility edges depend on that file, so editing a function body re-runs
    nothing, while renaming or moving a function (which changes what another unit's
    undefined name resolves to) re-runs the verdicts that could change."""
    functions, aliases = source_names()
    text = json.dumps({"functions": dict(sorted(functions.items())),
                       "aliases": dict(sorted(aliases.items()))}, indent=0) + "\n"
    path = REPO / TABLES
    try:
        if path.read_text(encoding="utf-8") == text:
            return False
    except OSError:
        pass
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(f".{path.name}.{os.getpid()}.tmp")
    tmp.write_text(text, encoding="utf-8")
    os.replace(tmp, path)
    return True


LAST_ADDRESS_RE = re.compile(r"_([0-9A-Fa-f]{8})(?=(?:_[A-Za-z][A-Za-z0-9]*)*$)")


def marker_addresses() -> set[int]:
    """The retail address of every `// FUN_xxxxxxxx` marker in every unit under src/."""
    source_names()
    return _marker_addrs


def _pattern(name: str) -> int | None:
    m = ADDRESS_NAME_RE.match(name) or GHIDRA_STRING_RE.match(name)
    if m:
        # Ghidra names a pointer to a string `PTR_s_<text>_<address of the pointer>`: when the
        # text itself holds something that looks like an address, the last one is the address
        found = LAST_ADDRESS_RE.findall(name)
        return int(found[-1] if found else m.group(1), 16)
    m = GP_NAME_RE.match(name)
    gp = gp_value()
    if m and gp is not None:
        offset = int(m.group(1), 16)
        if offset & 0x80000000:
            offset -= 1 << 32
        return gp + offset
    return None


def name_address(name: str, _seen: frozenset = frozenset()) -> int | None:
    """The retail address `name` stands for, or None (see the module docstring)."""
    if name in _resolved:
        return _resolved[name]
    table = registered()
    addr = table.get(name)
    if addr is None and name in alias_file() and name not in _seen:
        addr = name_address(alias_file()[name], _seen | {name})
    if addr is None:
        functions, aliases = source_names()
        addr = functions.get(name)
        if addr is None and name in aliases and name not in _seen:
            addr = name_address(aliases[name], _seen | {name})
    if addr is None:
        addr = _pattern(name)
    if not _seen:
        _resolved[name] = addr
    return addr
