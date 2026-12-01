#!/usr/bin/env python3
"""Repo-wide match verifier for the Persona 3 FES decompilation.

For every `// FUN_xxxxxxxx` marker in src/**/*.c this tool:
  1. compiles the containing file with its unit's toolchain: mwccps2 b210
     `-O2 -Iinclude` unless config/compilers.txt / config/cflags.txt say
     otherwise (see tools/toolchain.py and docs/toolchain.md),
  2. extracts the function's bytes and MIPS relocations from the object,
  3. masks relocated instruction fields,
  4. compares against the retail SLUS_216.21 bytes at the marker address.

Statuses:
  MATCH          normalized diff == 0 and the retail tail up to the next function
                 entry is zero padding (so short/stub bodies cannot false-pass)
  NONMATCHING    marker carries a NONMATCHING tag; known-WIP, does not fail
  STALE_NONMATCHING  tagged NONMATCHING but now matches; remove the tag
  MISMATCH       compiled bytes differ from retail outside relocated fields
  SIZE_MISMATCH  bytes match but object size disagrees with the retail window
  WRONG_SYMBOL   bytes match, but a gp-relative or %hi/%lo relocation names a data symbol
                 whose address plus addend cannot encode retail's immediate (the field is
                 masked in the byte comparison); never counted as MATCH
  STUB           function body is a `// TODO` placeholder
  NO_SYMBOL      marker present but symbol missing from the object
  COMPILE_ERROR  the containing file failed to compile
  SKIPPED        the unit is built with a compiler (ee-gcc 2.96, mwcc b119) that is not configured on this
                 machine, so the function was not compiled; not a failure, and never counted as a match
  UNKNOWN_ADDR   marker address is not a known Ghidra function entry

Configuration (first hit wins):
  1. environment: P3_MWCC, P3_RETAIL_ELF, P3_CC_<COMPILER ID>
  2. tools/verify_config.local.json   (machine-local, gitignored)
  3. tools/verify_config.json         (committed defaults)
Units built with another compiler (`mwcc-b119`, `ee-gcc2.96`) need it under
`compilers` in the local config, or in P3_CC_MWCC_B119 / P3_CC_EE_GCC2_96; without it their
functions are reported SKIPPED (the default compiler, b210, is required: verify stops without it).

Usage:
  python tools/verify.py                  # verify whole repo, print summary
  python tools/verify.py src/rw/rprandom.c [more files...]
  python tools/verify.py --json report.json
  python tools/verify.py --show-mismatches
Exit code is nonzero if any MISMATCH / SIZE_MISMATCH / NO_SYMBOL /
COMPILE_ERROR / UNKNOWN_ADDR is found (stubs, NONMATCHING and SKIPPED rows do not fail).
"""

from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import tempfile

REPO = Path(__file__).resolve().parents[1]
TOOLS = REPO / "tools"
sys.path.insert(0, str(TOOLS))
import toolchain as TC  # noqa: E402  per-unit compiler and flag selection
import srcunits as SU  # noqa: E402  units and their `#include "x.c"` parts

R_MIPS_NAMES = {
    1: "R_MIPS_16", 2: "R_MIPS_32", 3: "R_MIPS_REL32", 4: "R_MIPS_26",
    5: "R_MIPS_HI16", 6: "R_MIPS_LO16", 7: "R_MIPS_GPREL16",
    8: "R_MIPS_LITERAL", 9: "R_MIPS_GOT16", 10: "R_MIPS_PC16",
    11: "R_MIPS_CALL16", 12: "R_MIPS_GPREL32",
}
# relocation type -> number of masked bytes at the reloc offset
RELOC_MASK_SIZE = {2: 4, 4: 4, 5: 2, 6: 2, 7: 2}


# ---------------------------------------------------------------- config

def load_config():
    cfg = {}
    for name in ("verify_config.json", "verify_config.local.json"):
        p = TOOLS / name
        if p.is_file():
            cfg.update(json.loads(p.read_text()))
    if os.environ.get("P3_MWCC"):
        cfg["mwcc"] = os.environ["P3_MWCC"]
    if os.environ.get("P3_RETAIL_ELF"):
        cfg["retail_elf"] = os.environ["P3_RETAIL_ELF"]
    missing = [k for k in ("mwcc", "retail_elf") if not cfg.get(k)]
    if missing:
        sys.exit(
            "verify: missing config value(s): %s\n"
            "Set P3_MWCC / P3_RETAIL_ELF or create tools/verify_config.local.json, e.g.\n"
            '  {"mwcc": "D:/path/to/mwcps2-3.0.1b210-060308/mwccps2.exe",\n'
            '   "retail_elf": "C:/path/to/SLUS_216.21"}' % ", ".join(missing)
        )
    for k in ("mwcc", "retail_elf"):
        if not Path(cfg[k]).is_file():
            sys.exit(f"verify: {k} does not exist: {cfg[k]}")
    return cfg


# ---------------------------------------------------------------- ELF parsing

def _cstr(buf, off):
    end = buf.find(b"\0", off)
    return buf[off:end if end >= 0 else len(buf)].decode("ascii", "replace")


def elf_sections(data):
    assert data[:4] == b"\x7fELF", "not an ELF"
    endian = "<" if data[5] == 1 else ">"
    eh = struct.unpack_from(endian + "HHIIIIIHHHHHH", data, 16)
    e_shoff, e_shentsize, e_shnum, e_shstrndx = eh[5], eh[10], eh[11], eh[12]
    sh = []
    for i in range(e_shnum):
        f = struct.unpack_from(endian + "IIIIIIIIII", data, e_shoff + i * e_shentsize)
        sh.append(dict(idx=i, name_off=f[0], type=f[1], flags=f[2], addr=f[3],
                       offset=f[4], size=f[5], link=f[6], info=f[7],
                       addralign=f[8], entsize=f[9]))
    if sh:
        shstr = sh[e_shstrndx]
        blob = data[shstr["offset"]:shstr["offset"] + shstr["size"]]
        for s in sh:
            s["name"] = _cstr(blob, s["name_off"]) if s["name_off"] < len(blob) else ""
    return endian, sh


class ObjectFile:
    """Parsed relocatable object: symbol bytes + symbol-relative relocations."""

    def __init__(self, path=None, *, data=None):
        if (path is None) == (data is None):
            raise ValueError("provide exactly one of path or data")
        self.data = bytes(data) if data is not None else Path(path).read_bytes()
        self._parse()

    @classmethod
    def from_bytes(cls, data):
        """Parse an in-memory relocatable object, such as an archive member."""
        return cls(data=data)

    def _parse(self):
        """Populate sections and symbols from ``self.data``."""
        self.endian, self.sh = elf_sections(self.data)
        self.symtabs = {}
        self.symbols = []
        for s in self.sh:
            if s["type"] in (2, 11):  # SYMTAB / DYNSYM
                strsec = self.sh[s["link"]]
                blob = self.data[strsec["offset"]:strsec["offset"] + strsec["size"]]
                ents = s["entsize"] or 16
                syms = []
                for j in range(s["size"] // ents):
                    off = s["offset"] + j * ents
                    st_name, st_value, st_size, st_info, _o, st_shndx = \
                        struct.unpack_from(self.endian + "IIIBBH", self.data, off)
                    syms.append(dict(
                        name=_cstr(blob, st_name) if st_name < len(blob) else "",
                        value=st_value, size=st_size, shndx=st_shndx,
                        info=st_info, bind=st_info >> 4, sym_type=st_info & 0xF))
                self.symtabs[s["idx"]] = syms
                self.symbols += syms

    def _function_record(self, name):
        cands = [s for s in self.symbols
                 if s["name"] == name and s["size"] and s["shndx"] not in (0, 0xFFF1)]
        if not cands:
            raise KeyError(name)
        sym = cands[0]
        sec = self.sh[sym["shndx"]]
        body = self.data[sec["offset"] + sym["value"]:
                         sec["offset"] + sym["value"] + sym["size"]]
        rels = []
        for s in self.sh:
            if s["type"] == 9 and s["info"] == sec["idx"]:  # SHT_REL for this section
                syms = self.symtabs[s["link"]]
                ents = s["entsize"] or 8
                for j in range(s["size"] // ents):
                    r_offset, r_info = struct.unpack_from(
                        self.endian + "II", self.data, s["offset"] + j * ents)
                    if sym["value"] <= r_offset < sym["value"] + sym["size"]:
                        rtype = r_info & 0xFF
                        symidx = r_info >> 8
                        target = syms[symidx] if symidx < len(syms) else {}
                        rels.append(dict(
                            offset=r_offset - sym["value"],  # symbol-relative
                            r_type=rtype,
                            type=R_MIPS_NAMES.get(rtype, str(rtype)),
                            symbol=target.get("name"),
                            symbol_record=target,
                            symbol_index=symidx))
        return dict(symbol=sym, section=sec, body=body, rels=rels)

    def function(self, name):
        """-> (bytes, relocations) with reloc offsets relative to the symbol."""
        record = self._function_record(name)
        return record["body"], record["rels"]

    def function_record(self, name):
        """-> function metadata used when checking compiler-owned data."""
        return self._function_record(name)

    def section_reloc_records(self, target_idx):
        """Return all SHT_REL records targeting an object section."""
        out = []
        for relsec in self.sh:
            if relsec["type"] != 9 or relsec["info"] != target_idx:
                continue
            syms = self.symtabs.get(relsec["link"], ())
            ents = relsec["entsize"] or 8
            for j in range(relsec["size"] // ents):
                offset, info = struct.unpack_from(
                    self.endian + "II", self.data, relsec["offset"] + j * ents)
                symidx = info >> 8
                target = syms[symidx] if symidx < len(syms) else {}
                out.append(dict(
                    offset=offset, r_type=info & 0xFF,
                    type=R_MIPS_NAMES.get(info & 0xFF, str(info & 0xFF)),
                    symbol=target.get("name"), symbol_record=target,
                    symbol_index=symidx))
        return out


class RetailElf:
    def __init__(self, path, expect_sha1=None):
        self.data = Path(path).read_bytes()
        if expect_sha1:
            got = hashlib.sha1(self.data).hexdigest()
            if got != expect_sha1:
                sys.exit(f"verify: retail ELF sha1 mismatch: got {got}, expected {expect_sha1}")
        endian = "<" if self.data[5] == 1 else ">"
        eh = struct.unpack_from(endian + "HHIIIIIHHHHHH", self.data, 16)
        e_phoff, e_phentsize, e_phnum = eh[4], eh[8], eh[9]
        self.segs = []
        for i in range(e_phnum):
            p_type, p_offset, p_vaddr, _pa, p_filesz, _ms, _fl, _al = \
                struct.unpack_from(endian + "IIIIIIII", self.data, e_phoff + i * e_phentsize)
            if p_type == 1:
                self.segs.append((p_vaddr, p_offset, p_filesz))

    def bytes_at(self, addr, size):
        for vaddr, offset, filesz in self.segs:
            if vaddr <= addr and addr + size <= vaddr + filesz:
                off = offset + (addr - vaddr)
                return self.data[off:off + size]
        raise ValueError(f"address {addr:#x}+{size:#x} not in any PT_LOAD segment")


# ---------------------------------------------------------------- source scanning

MARKER_RE = re.compile(r"^\s*//\s*(FUN_([0-9a-fA-F]{8}))")
# function definition header: return type stuff then `name(`
NAME_RE = re.compile(r"([A-Za-z_][A-Za-z0-9_]*)\s*\(")


def strip_line_comment(line):
    return line.split("//", 1)[0]

def sanitize_c_lines(lines):
    """Replace comments and string/character literals while preserving layout."""
    out_lines = []
    state = "code"
    escaped = False
    for line in lines:
        out = []
        i = 0
        while i < len(line):
            ch = line[i]
            nxt = line[i + 1] if i + 1 < len(line) else ""
            if state == "block":
                if ch == "*" and nxt == "/":
                    out.extend("  ")
                    i += 2
                    state = "code"
                else:
                    out.append(" ")
                    i += 1
                continue
            if state in ("string", "char"):
                out.append(" ")
                if escaped:
                    escaped = False
                elif ch == "\\":
                    escaped = True
                elif (state == "string" and ch == '"') or (state == "char" and ch == "'"):
                    state = "code"
                i += 1
                continue
            if ch == "/" and nxt == "/":
                out.extend(" " * (len(line) - i))
                i = len(line)
            elif ch == "/" and nxt == "*":
                out.extend("  ")
                i += 2
                state = "block"
            elif ch == '"':
                out.append(" ")
                i += 1
                state = "string"
            elif ch == "'":
                out.append(" ")
                i += 1
                state = "char"
            else:
                out.append(ch)
                i += 1
        out_lines.append("".join(out))
        if state in ("string", "char") and not escaped:
            state = "code"
        escaped = False
    return out_lines


def _is_owned_data_section(section):
    """Compiler-owned bytes: allocatable, non-executable object data."""
    return (
        section.get("type") in (1, 8) and section.get("size", 0)
        and section.get("flags", 0) & 0x2
        and not section.get("flags", 0) & 0x4
    )


def _s16(value):
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def _section_bytes(obj, section):
    if section.get("type") == 8:  # SHT_NOBITS has no file image.
        return bytes(section.get("size", 0))
    start = section.get("offset", 0)
    return obj.data[start:start + section["size"]]


def _u32(data, offset, endian="<"):
    if offset < 0 or offset + 4 > len(data):
        return None
    return struct.unpack_from(endian + "I", data, offset)[0]


def _function_metadata(obj, name):
    if hasattr(obj, "function_record"):
        return obj.function_record(name)
    body, rels = obj.function(name)
    symbols = [s for s in obj.symbols
               if s.get("name") == name and s.get("size")
               and s.get("shndx") not in (0, 0xFFF1)]
    if not symbols:
        raise KeyError(name)
    symbol = symbols[0]
    sections = {s["idx"]: s for s in obj.sh}
    return dict(symbol=symbol, section=sections[symbol["shndx"]],
                body=body, rels=rels)


def _section_reloc_records(obj, target_idx):
    if hasattr(obj, "section_reloc_records"):
        return obj.section_reloc_records(target_idx)
    records = []
    for relsec in obj.sh:
        if relsec.get("type") != 9 or relsec.get("info") != target_idx:
            continue
        syms = obj.symtabs.get(relsec.get("link"), ())
        ents = relsec.get("entsize") or 8
        for index in range(relsec.get("size", 0) // ents):
            offset, info = struct.unpack_from(
                getattr(obj, "endian", "<") + "II", obj.data,
                relsec["offset"] + index * ents)
            symidx = info >> 8
            target = syms[symidx] if symidx < len(syms) else {}
            records.append(dict(
                offset=offset, r_type=info & 0xFF,
                type=R_MIPS_NAMES.get(info & 0xFF, str(info & 0xFF)),
                symbol=target.get("name"), symbol_record=target,
                symbol_index=symidx))
    return records


def _record_symbol(obj, record):
    """Recover a relocation's full symbol record for lightweight test objects."""
    target = record.get("symbol_record")
    if target:
        return target
    name = record.get("symbol")
    if not name:
        return {}
    return next((s for s in obj.symbols if s.get("name") == name), {})


def _candidate_text_bases(obj, fn, candidate_addr, marker_addrs):
    """Recover candidate addresses for text symbols in this object."""
    section = fn["section"]
    bases = {section["idx"]: candidate_addr - fn["symbol"]["value"]}
    if not marker_addrs:
        return bases
    text_indices = {s["idx"] for s in obj.sh if s.get("flags", 0) & 0x4}
    votes = {}
    for symbol in obj.symbols:
        name = symbol.get("name")
        if not name or name not in marker_addrs or not symbol.get("size"):
            continue
        shndx = symbol.get("shndx")
        if shndx in text_indices:
            votes.setdefault(shndx, set()).add(marker_addrs[name] - symbol["value"])
    for shndx, values in votes.items():
        if len(values) == 1:
            bases[shndx] = next(iter(values))
    return bases


def _recover_data_bases(obj, fn, body, rels, retail_win):
    """Recover directly referenced data-section bases from code relocations."""
    data_indices = {s["idx"] for s in obj.sh if _is_owned_data_section(s)}
    votes = {}
    pending = {}
    endian = getattr(obj, "endian", "<")
    for record in rels:
        target = _record_symbol(obj, record)
        shndx = target.get("shndx")
        if shndx not in data_indices:
            continue
        offset = record.get("offset", -1)
        rtype = record.get("r_type")
        if offset < 0 or offset + 4 > len(body) or offset + 4 > len(retail_win):
            continue
        key = (shndx, target.get("name"), target.get("value", 0))
        candidate_word = _u32(body, offset, endian)
        retail_word = _u32(retail_win, offset, endian)
        if candidate_word is None or retail_word is None:
            continue
        if rtype == 2:
            base = retail_word - candidate_word - target.get("value", 0)
            votes.setdefault(shndx, set()).add(base)
        elif rtype == 5:
            pending.setdefault(key, []).append((candidate_word, retail_word))
        elif rtype == 6 and pending.get(key):
            candidate_hi, retail_hi = pending[key].pop(0)
            candidate_value = ((candidate_hi & 0xFFFF) << 16) + _s16(candidate_word)
            retail_value = ((retail_hi & 0xFFFF) << 16) + _s16(retail_word)
            base = retail_value - candidate_value - target.get("value", 0)
            votes.setdefault(shndx, set()).add(base)
    return {
        shndx: next(iter(values))
        for shndx, values in votes.items() if len(values) == 1
    }


def _owned_data_ranges(obj, section, referenced):
    """Return byte ranges reached by the function's data symbols."""
    section_size = section.get("size", 0)
    all_starts = sorted({
        symbol.get("value", 0)
        for symbol in obj.symbols
        if symbol.get("shndx") == section.get("idx")
    })
    ranges = []
    for symbol in referenced:
        start = symbol.get("value", 0)
        if symbol.get("size", 0):
            end = start + symbol["size"]
        else:
            following = [value for value in all_starts if value > start]
            end = min(following) if following else section_size
        ranges.append((start, end))
    return ranges


def compare_owned_data_relocations(obj, name, candidate_addr, retail,
                                   marker_addrs=None):
    """Compare function-owned R_MIPS_32 table entries after local relocation.

    Only data sections directly referenced by the target function are
    considered. Undefined/external targets remain handled by the ordinary
    function relocation mask.
    """
    fn = _function_metadata(obj, name)
    body, rels = fn["body"], fn["rels"]
    sections = {s["idx"]: s for s in obj.sh}
    data_indices = {s["idx"] for s in obj.sh if _is_owned_data_section(s)}
    referenced = {}
    for record in rels:
        target = _record_symbol(obj, record)
        shndx = target.get("shndx")
        if shndx in data_indices:
            referenced.setdefault(shndx, []).append(target)
    if not referenced:
        return 0, []
    retail_win = retail.bytes_at(candidate_addr, len(body))
    text_bases = _candidate_text_bases(
        obj, fn, candidate_addr, marker_addrs or {})
    data_bases = _recover_data_bases(obj, fn, body, rels, retail_win)
    diffs = []
    for shndx, symbols in referenced.items():
        if shndx not in data_bases:
            continue
        section = sections[shndx]
        ranges = _owned_data_ranges(obj, section, symbols)
        raw = _section_bytes(obj, section)
        for record in _section_reloc_records(obj, shndx):
            if record.get("r_type") != 2:
                continue
            offset = record.get("offset", -1)
            if offset < 0 or offset + 4 > len(raw):
                continue
            if not any(start <= offset and (end is None or offset + 4 <= end)
                       for start, end in ranges):
                continue
            target = _record_symbol(obj, record)
            target_section = target.get("shndx")
            if target_section not in text_bases:
                continue  # legitimate external relocation
            candidate_target = text_bases[target_section] + target.get("value", 0)
            candidate_word = _u32(raw, offset, getattr(obj, "endian", "<"))
            if candidate_word is None:
                continue
            linked_word = (candidate_target + candidate_word) & 0xFFFFFFFF
            try:
                retail_data = retail.bytes_at(data_bases[shndx] + offset, 4)
            except (KeyError, ValueError, IndexError):
                continue
            retail_word = _u32(retail_data, 0, getattr(obj, "endian", "<"))
            if retail_word is None or linked_word != retail_word:
                diffs.append(dict(section=section.get("name", str(shndx)),
                                  section_index=shndx, offset=offset,
                                  candidate=linked_word, retail=retail_word))
    return len(diffs), diffs


INCLUDE_ASM_RE = re.compile(r'^\s*INCLUDE_ASM\s*\(\s*"([^"]*)"\s*,\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)')


def include_asm_names(lines, code_lines):
    """{function name: folder} of every `INCLUDE_ASM("folder", name);` in a file.

    These are source declarations of retail fallbacks (docs/linking.md).
    `code_lines` is
    sanitize_c_lines(lines): a line inside a comment does not count."""
    found = {}
    for line, code in zip(lines, code_lines):
        if code.lstrip().startswith("INCLUDE_ASM"):
            m = INCLUDE_ASM_RE.match(line)
            if m:
                found[m.group(2)] = m.group(1)
    return found


def scan_markers(cpath, follow_parts=True):
    """-> list of dicts {addr, name, line, stub, nonmatching, asm} for each // FUN_ marker.

    `asm` is the INCLUDE_ASM folder when the function has an assembly fallback,
    else None. `asm_only` is set only when the marker names an INCLUDE_ASM line
    directly, rather than a guarded C definition.

    With `follow_parts` (the default) the markers of every `#include "x.c"` part
    (tools/srcunits.py) are returned too, at the position of the include. A marker
    that lives in a part carries `source` (the part's repo-relative path) and its
    `line` counts in that part; markers of CPATH itself have no `source`. Pass
    follow_parts=False to get CPATH's own markers only (tools that edit one file)."""
    own = _scan_file_markers(cpath)
    if not follow_parts:
        return own
    parts = SU.include_parts(Path(cpath))
    if not parts:
        return own
    merged = []  # (position in cpath, sequence, marker)
    seq = 0
    for mk in own:
        merged.append((mk["line"], seq, mk))
        seq += 1
    for at, part in parts:
        for mk in scan_markers(part, True):
            mk = dict(mk)
            mk.setdefault("source", SU.rel(part))
            merged.append((at, seq, mk))
            seq += 1
    merged.sort(key=lambda t: (t[0], t[1]))
    return [mk for _p, _s, mk in merged]


class MarkerError(Exception):
    """A `// FUN_x` marker whose next declaration is not the function it names."""

    def __init__(self, path, line, detail):
        self.path, self.line, self.detail = Path(path), line, detail
        super().__init__(f"{self.path}:{line}: {detail}")


def _scan_file_markers(cpath):
    lines = cpath.read_text(errors="replace").splitlines()
    code_lines = sanitize_c_lines(lines)
    asm_names = include_asm_names(lines, code_lines)
    out = []
    i = 0
    while i < len(lines):
        m = MARKER_RE.match(lines[i])
        if not m:
            i += 1
            continue
        addr = int(m.group(2), 16)
        nonmatching = "NONMATCHING" in lines[i]
        # A plain INCLUDE_ASM has no body to scan: do not consume the next marker.
        if i + 1 < len(lines) and code_lines[i + 1].lstrip().startswith("INCLUDE_ASM"):
            asm = INCLUDE_ASM_RE.match(lines[i + 1])
            if not asm or not nonmatching:
                raise MarkerError(cpath, i + 1,
                                  "a plain INCLUDE_ASM requires a NONMATCHING marker and a function name")
            out.append(dict(addr=addr, name=asm.group(2), line=i + 1, stub=False,
                            nonmatching=True, asm=asm.group(1), asm_only=True))
            i += 2
            continue
        # find the definition header: accumulate until '{'
        name = None
        j = i + 1
        header = ""
        directives = 0
        ended_on = "exhausted"
        while j < len(lines) and j < i + 12 + directives:
            if MARKER_RE.match(lines[j]):
                ended_on = "marker"
                break
            code = code_lines[j].strip()
            if code.startswith("#"):  # pragma, #ifdef NON_MATCHING etc.: not part of the window
                directives += 1
                j += 1
                continue
            header += " " + code
            if "{" in header:
                ended_on = "brace"
                break
            j += 1
        nm = NAME_RE.search(header.split("{", 1)[0])
        if nm and not header.lstrip().startswith("INCLUDE_ASM"):
            name = nm.group(1)
        if name is None:
            if ended_on == "marker":
                # an empty marker: the address is documented but no definition follows it here
                out.append(dict(addr=addr, name=None, line=i + 1, stub=False,
                                nonmatching="NONMATCHING" in lines[i], asm=None))
                i += 1
                continue
            # a marker must be immediately followed by the function it names: anything else
            # (a typedef, a data object, a stray declaration) silently loses the function
            found = " ".join(header.split())[:120] or "nothing"
            raise MarkerError(cpath, i + 1,
                              "// FUN_%08x is not followed by its function definition (found: %s)"
                              % (addr, found))
        # stub detection: body up to matching '}' contains only TODO / return
        stub = False
        depth = 0
        body_lines = []
        k = j
        while k < len(lines):
            code = code_lines[k]
            depth += code.count("{") - code.count("}")
            body_lines.append(lines[k])
            if depth <= 0 and "{" in "".join(body_lines):
                break
            k += 1
        body = "\n".join(body_lines)
        if "// TODO" in body or "/* TODO" in body:
            meat = [strip_line_comment(l).strip() for l in body_lines]
            meat = [l for l in meat if l and l not in ("{", "}")
                    and not l.startswith("return")
                    and not re.match(r"^[A-Za-z_].*\)\s*\{?$", l)]
            stub = not meat
        out.append(dict(addr=addr, name=name, line=i + 1, stub=stub,
                        nonmatching="NONMATCHING" in lines[i], asm=asm_names.get(name)))
        i = k + 1 if name else i + 1
    return out


# ---------------------------------------------------------------- comparison

_GP_VALUE = None


def gp_value():
    """_gp from config/symbols_recovered.txt (None when unavailable)."""
    global _GP_VALUE
    if _GP_VALUE is None:
        _GP_VALUE = 0
        path = REPO / "config" / "symbols_recovered.txt"
        if path.is_file():
            m = re.search(r"^\s*_gp\s*=\s*(0x[0-9A-Fa-f]+)", path.read_text(), re.M)
            if m:
                _GP_VALUE = int(m.group(1), 16)
    return _GP_VALUE or None


def check_literal_relocs(obj, body, rels, retail_win, retail):
    """Value-check R_MIPS_LITERAL (type 8) relocations.

    MWCC loads a pooled float with `lwc1 $fN, lit(gp)` against its own .lit4
    pool; the link places that pool entry somewhere in retail's gp area, so the
    16-bit immediate cannot be compared directly. The field is masked only when
    the candidate's pool constant (symbol value + REL addend in the candidate
    object) equals the 4 bytes retail reads at gp + its immediate. A wrong
    constant, or one we cannot resolve, stays an ordinary difference.
    """
    gp = gp_value()
    for r in rels:
        if r.get("r_type") != 8:
            continue
        r["literal_ok"] = False
        o = r["offset"]
        if gp is None or o + 4 > len(body) or o + 4 > len(retail_win):
            continue
        sym = r.get("symbol_record") or {}
        shndx = sym.get("shndx", 0)
        if not shndx or shndx >= len(obj.sh) or shndx in (0xFFF1, 0xFFF2):
            continue
        sec = obj.sh[shndx]
        addend = _s16(struct.unpack_from("<I", body, o & ~3)[0])
        start = sym.get("value", 0) + addend
        if sec.get("type") == 8 or start < 0 or start + 4 > sec.get("size", 0):
            continue
        mine = obj.data[sec["offset"] + start:sec["offset"] + start + 4]
        retail_imm = _s16(struct.unpack_from("<I", retail_win, o & ~3)[0])
        try:
            theirs = retail.bytes_at(gp + retail_imm, 4)
        except ValueError:
            continue
        r["literal_value"] = mine.hex()
        r["retail_literal_value"] = theirs.hex()
        r["literal_ok"] = mine == theirs
    return rels


def mask_bytes(n, rels):
    mask = bytearray(n)
    for r in rels:
        size = RELOC_MASK_SIZE.get(r["r_type"], 0)
        if r["r_type"] == 8 and r.get("literal_ok"):
            size = 2  # value-checked by check_literal_relocs
        for k in range(size):
            if 0 <= r["offset"] + k < n:
                mask[r["offset"] + k] = 1
    return mask


def compare(body, rels, retail_win):
    """-> (normalized_diff_count, first_diff_offsets) over len(body) bytes."""
    n = len(body)
    mask = mask_bytes(n, rels)
    diffs = [i for i in range(n)
             if not mask[i] and (retail_win[i] if i < len(retail_win) else None) != body[i]]
    return len(diffs), diffs[:16]


def decode_reloc_values(rels, retail_win, body=b""):
    """Attach the retail-encoded immediate for each relocated field, and the candidate's
    own immediate (the REL addend: what the linker adds to the symbol's address)."""
    for r in rels:
        o = r["offset"]
        if o + 4 <= len(retail_win):
            word = struct.unpack_from("<I", retail_win, o & ~3)[0]
            if r["r_type"] == 4:  # R_MIPS_26
                r["retail_target"] = f"{(word & 0x03FFFFFF) << 2:#010x}"
            elif r["r_type"] in (5, 6, 7):  # HI16/LO16/GPREL16
                r["retail_imm"] = f"{word & 0xFFFF:#06x}"
                if (o & ~3) + 4 <= len(body):
                    r["addend"] = f"{struct.unpack_from('<I', body, o & ~3)[0] & 0xFFFF:#06x}"
    return rels


# ---------------------------------------------------------------- data symbols
#
# %hi/%lo and gp-relative immediates are masked when function bytes are compared, so a
# MATCH can name a data symbol whose address plus addend does not produce retail's
# immediate (a sibling a few bytes off, `D_00887300` for the float at `0x767300`).  The
# link would expose that only for link-eligible units.  For every MATCH function each
# such relocation must be able to encode the immediate retail has; otherwise the row is
# WRONG_SYMBOL, a hard failure, not MATCH.  (The check P4's verify.py calls WRONG SYMBOL.)

SYMBOL_ADDRESSES_PATH = REPO / "config" / "symbols_recovered.txt"
_SYMBOL_TABLE = None
ENCODED_ADDRESS = re.compile(r"(?:func|FUN|D|DAT|jtbl|LAB)_([0-9a-fA-F]{8})")
GHIDRA_LABEL = re.compile(r"(?:s|u|PTR|DAT|PTR_s|PTR_DAT)_.*_([0-9a-fA-F]{8})")
GP_OFFSET_NAME = re.compile(r"[a-z]Gp([0-9a-f]{8})")


def symbol_addresses():
    """-> (gp, {name: address}) for the data symbols the linker will define, from the
    recovered symbol table (config/symbols_recovered.txt)."""
    gp, table = None, {}
    if SYMBOL_ADDRESSES_PATH.is_file():
        for line in SYMBOL_ADDRESSES_PATH.read_text(encoding="utf-8", errors="replace").splitlines():
            found = re.match(r"\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0[xX][0-9A-Fa-f]+).*?type:(\w+)", line)
            if not found:
                continue
            if found.group(3) == "gp":
                gp = int(found.group(2), 16)
            elif found.group(3) == "data":
                table[found.group(1)] = int(found.group(2), 16)
    return gp, table


def symbol_tables():
    global _SYMBOL_TABLE
    if _SYMBOL_TABLE is None:
        _SYMBOL_TABLE = symbol_addresses()
    return _SYMBOL_TABLE


def resolve_symbol(name, gp, table):
    """Address of a data symbol: the recovered table, or the address its own name encodes
    (`D_007c0560`, `DAT_...`, a Ghidra `s_..._007c0560` label, `iGpffffb258` gp offsets,
    with a `_abs` alias suffix ignored).  None when unknown (a symbol the unit defines)."""
    base = name[:-4] if name.endswith("_abs") else name
    for candidate in (name, base):
        if candidate in table:
            return table[candidate]
    for pattern in (ENCODED_ADDRESS, GHIDRA_LABEL):
        found = pattern.fullmatch(base)
        if found:
            return int(found.group(1), 16)
    found = GP_OFFSET_NAME.fullmatch(base)
    if found and gp is not None:
        return gp + struct.unpack("<i", struct.pack("<I", int(found.group(1), 16)))[0]
    return None


def wrong_symbol_relocations(result, gp, table):
    """Relocations of a MATCH function whose symbol+addend cannot produce the immediate
    retail encodes.  `result` is a verify row with decoded relocations."""
    problems, pending_hi = [], None
    for reloc in result.get("relocations", []):
        rtype, name = reloc["r_type"], reloc.get("symbol") or ""
        if rtype not in (5, 6, 7) or "retail_imm" not in reloc or "addend" not in reloc:
            pending_hi = None
            continue
        address = resolve_symbol(name, gp, table)
        if address is None:
            pending_hi = None
            continue
        retail_imm, addend = int(reloc["retail_imm"], 16), int(reloc["addend"], 16)
        signed = addend - 0x10000 if addend & 0x8000 else addend
        if rtype == 7:
            if gp is None:
                continue
            displacement = address - gp + signed
            if not -0x8000 <= displacement < 0x8000:
                # Only the low half is compared, so a symbol a multiple of 64K away from
                # the real one would otherwise pass; nothing outside gp's reach can be right.
                problems.append(f"+{reloc['offset']}: gp-relative {name}{signed:+#x} is "
                                f"{displacement:#x} from gp, out of reach")
            elif displacement & 0xFFFF != retail_imm:
                problems.append(f"+{reloc['offset']}: gp-relative {name}{signed:+#x} encodes "
                                f"{displacement & 0xFFFF:#06x}, retail {retail_imm:#06x}")
            pending_hi = None
        elif rtype == 5:
            pending_hi = (name, addend, reloc)
        else:
            if pending_hi and pending_hi[0] == name:
                value = address + (pending_hi[1] << 16) + signed
                expected_hi = ((value + 0x8000) >> 16) & 0xFFFF
                hi_retail = int(pending_hi[2]["retail_imm"], 16)
                if expected_hi != hi_retail:
                    problems.append(f"+{pending_hi[2]['offset']}: %hi({name}{signed:+#x}) encodes "
                                    f"{expected_hi:#06x}, retail {hi_retail:#06x}")
            expected = (address + signed) & 0xFFFF
            if expected != retail_imm:
                problems.append(f"+{reloc['offset']}: %lo({name}{signed:+#x}) encodes "
                                f"{expected:#06x}, retail {retail_imm:#06x}")
            pending_hi = None
    return problems



# ---------------------------------------------------------------- driver

def window_for(addr, boundaries):
    """Distance from addr to the next known function boundary above it."""
    import bisect
    i = bisect.bisect_right(boundaries, addr)
    if i < len(boundaries):
        return boundaries[i] - addr
    return None


def compile_object(cpath, cfg, objdir=None):
    """Compile a src/ file with its unit's compiler and flags. Returns
    (ObjectFile, log) or (None, log) on failure. objdir defaults to a temp dir."""
    import tempfile
    rel = cpath.relative_to(REPO)
    tmp = None
    if objdir is None:
        tmp = tempfile.mkdtemp(prefix="p3verify_")
        import atexit, shutil
        atexit.register(shutil.rmtree, tmp, ignore_errors=True)
        objdir = Path(tmp)
    opath = Path(objdir) / (rel.as_posix().replace("/", "_") + ".o")
    ok, log = TC.compile_unit(cpath, cfg, opath, cwd=REPO)
    if not ok:
        return None, log
    return ObjectFile(opath), log


def verify_file(cpath, cfg, retail, boundaries, objdir):
    rel = cpath.relative_to(REPO)
    markers = scan_markers(cpath)
    results = []
    if not markers:
        return results
    opath = objdir / (rel.as_posix().replace("/", "_") + ".o")
    # A unit whose compiler is not configured here is skipped, not failed: its functions that need the
    # object report SKIPPED, the rows that never needed a compile (stubs, assembly-only, unknown
    # addresses) keep their ordinary status, so the counts of everything else do not move.
    skipped = TC.compiler_unavailable(cpath, cfg)
    if skipped:
        obj = None
    else:
        ok, log = TC.compile_unit(cpath, cfg, opath, cwd=REPO)
        if not ok:
            for mk in markers:
                results.append(dict(file=str(rel), **mk, status="COMPILE_ERROR",
                                    detail=log.strip()[:400]))
            return results
        obj = ObjectFile(opath)
    marker_addrs = {m["name"]: m["addr"] for m in markers if m["name"]}
    compiler = TC.unit_compiler_id(cpath)
    for mk in markers:
        entry = dict(file=str(rel), addr=f"{mk['addr']:08x}", name=mk["name"], line=mk["line"])
        if mk.get("source"):
            entry["source"] = mk["source"]  # the part that holds the function; `line` counts there
        if compiler != TC.DEFAULT_COMPILER:
            entry["compiler"] = compiler  # only listed units; default rows are unchanged
        if mk["stub"]:
            entry["status"] = "STUB"
            results.append(entry)
            continue
        window = window_for(mk["addr"], boundaries)
        if window is None or window > 0x10000:
            entry["status"] = "UNKNOWN_ADDR"
            entry["detail"] = "no plausible function boundary above marker address"
            results.append(entry)
            continue
        if not mk["name"]:
            entry["status"] = "NO_SYMBOL"
            entry["detail"] = "could not parse function name after marker"
            results.append(entry)
            continue
        if mk.get("asm_only"):
            entry.update(status="NONMATCHING", window=window,
                         detail="assembly only; no C body to compare")
            results.append(entry)
            continue
        if obj is None:
            entry.update(status="SKIPPED", window=window, detail=skipped)
            results.append(entry)
            continue
        try:
            body, rels = obj.function(mk["name"])
        except KeyError:
            entry["status"] = "NO_SYMBOL"
            results.append(entry)
            continue
        win_bytes = retail.bytes_at(mk["addr"], window)
        check_literal_relocs(obj, body, rels, win_bytes, retail)
        ndiff, first = compare(body, rels, win_bytes)
        try:
            owned_diff, owned_details = compare_owned_data_relocations(
                obj, mk["name"], mk["addr"], retail, marker_addrs)
        except (KeyError, IndexError, ValueError, struct.error):
            # A section without a deterministic retail placement is not a
            # reason to reject an otherwise ordinary function relocation.
            owned_diff, owned_details = 0, []
        ndiff += owned_diff
        tail = win_bytes[len(body):]
        entry["object_size"] = len(body)
        entry["window"] = window
        entry["normalized_diff"] = ndiff
        if owned_details:
            entry["owned_relocation_diffs"] = owned_details
        if ndiff or len(body) > window or any(tail):
            wrong_size = not ndiff
            if mk["nonmatching"]:
                entry["status"] = "NONMATCHING"
            elif wrong_size:
                entry["status"] = "SIZE_MISMATCH"
                entry["detail"] = (f"object {len(body)}B vs retail window {window}B; "
                                   f"tail is not zero padding")
            else:
                entry["status"] = "MISMATCH"
            if ndiff:
                entry["first_diffs"] = first
        elif mk["nonmatching"]:
            entry["status"] = "STALE_NONMATCHING"
            entry["detail"] = "function now matches; remove the NONMATCHING tag"
        else:
            entry["status"] = "MATCH"
        entry["relocations"] = decode_reloc_values(rels, win_bytes, body)
        if entry["status"] == "MATCH":
            problems = wrong_symbol_relocations(entry, *symbol_tables())
            if problems:
                entry["status"] = "WRONG_SYMBOL"
                entry["detail"] = "; ".join(problems)
        results.append(entry)
    return results


class VerificationInputError(RuntimeError):
    """The files or result rows did not describe one stable checkout."""


# Rows that do not fail a verification run: a stub is expected, a NONMATCHING function is known work in
# progress, and a SKIPPED one was not compiled because its unit's compiler is not configured here.
PASSING_STATUSES = ("MATCH", "STUB", "NONMATCHING", "SKIPPED")


def failing_rows(results):
    """The rows that make `verify.py` exit 1 (everything except PASSING_STATUSES)."""
    return [r for r in results if r["status"] not in PASSING_STATUSES]


class ResultCountError(VerificationInputError):
    """A verified unit did not return a row for every marker in the census."""


def input_snapshot(extra=()):
    """Fingerprint compiler and verifier inputs in this checkout, not build outputs.

    Compiling a copied tree can change __FILE__ and unit-relative includes. Keep
    the real paths, but reject a report if Git or an editor changes any of the
    inputs during the run. Fingerprint identity/mtime too: an edit followed by a
    revert can restore the bytes before the final check.
    """
    files = set(extra) | {TOOLS / "slus21621_functions.json", TOOLS / "eegcc_shim.py",
                         TOOLS / "verify_config.json", TOOLS / "verify_config.local.json"}
    for dirname in ("src", "include", "config"):
        root = REPO / dirname
        files.update(p for p in root.rglob("*") if p.is_file()
                     and not SU.is_scratch(p) and "__pycache__" not in p.parts)

    def stat_key(st):
        return st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns

    snapshot = {}
    for path in sorted(files):
        try:
            with path.open("rb") as stream:
                before = stat_key(os.fstat(stream.fileno()))
                digest = hashlib.sha256(stream.read()).digest()
                after = stat_key(os.fstat(stream.fileno()))
            if before != after or after != stat_key(path.stat()):
                raise VerificationInputError(f"{SU.rel(path)} changed while fingerprinting inputs")
        except FileNotFoundError:
            # Optional local config (or an explicit file removed during this run).
            snapshot[path] = None
        else:
            snapshot[path] = (after, digest)
    return snapshot


def check_snapshot(before, after):
    changed = [SU.rel(path) for path in sorted(before.keys() | after.keys())
               if path not in before or path not in after or before[path] != after[path]]
    if changed:
        more = f" (and {len(changed) - 5} more)" if len(changed) > 5 else ""
        raise VerificationInputError("inputs changed during verification: " + ", ".join(changed[:5]) + more)


def write_report(path, report):
    """Publish a complete JSON file, never a truncated concurrent report."""
    path = Path(path).absolute()
    with tempfile.NamedTemporaryFile(mode="w", newline="\n", prefix=f".{path.name}.",
                                     suffix=".tmp", dir=path.parent, delete=False) as stream:
        pending = Path(stream.name)
        try:
            json.dump(report, stream, indent=1)
        except BaseException:
            stream.close()
            pending.unlink(missing_ok=True)
            raise
    try:
        pending.replace(path)
    finally:
        pending.unlink(missing_ok=True)


def verify_units(units, marker_counts, cfg, retail, boundaries, objdir):
    """Verify in census order; never allow a partial unit into the report."""
    results = []
    for unit in units:
        rows = verify_file(unit, cfg, retail, boundaries, objdir)
        expected = marker_counts[unit]
        if len(rows) != expected:
            raise ResultCountError(
                f"{SU.rel(unit)}: marker census counted {expected}, but verification returned "
                f"{len(rows)} result rows; the source may have changed during the run")
        results.extend(rows)
    return results


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("files", nargs="*", help="specific .c files (default: all of src/)")
    ap.add_argument("--json", metavar="PATH", help="write full JSON report")
    ap.add_argument("--show-mismatches", action="store_true",
                    help="print per-function detail for every non-MATCH/non-STUB")
    ap.add_argument("--skip-nondefault-units", action="store_true",
                    help="leave out of the report (and the compile) every unit config/compilers.txt gives "
                         "another compiler; without it a unit whose compiler is not configured reports its "
                         "functions as SKIPPED")
    args = ap.parse_args()

    explicit = [Path(name).resolve() for name in args.files]
    try:
        before = input_snapshot(explicit)
        cfg = load_config()
        # In-process clients can call main more than once with another config.
        TC.reset_tables()
        SU.invalidate()
        TC.compiler_table()
        TC.flag_table()
    except (OSError, VerificationInputError, TC.ToolchainError) as error:
        sys.exit(f"verify: {error}; refusing to write a partial report")
    sizes = json.loads((TOOLS / "slus21621_functions.json").read_text())
    retail = RetailElf(cfg["retail_elf"], expect_sha1=sizes.get("sha1"))

    # Vendor and runtime code that is not the game's own: the RenderWare block, the CRI middleware, the SDK, the compiler runtime archives
    # (src/lib/, and the libgcc 64-bit division routines src/_divdi3.c / src/_moddi3.c, ee-gcc's libgcc2.c) and the C runtime.
    # tools/progress.py VENDOR_PREFIXES names the same set for the byte totals.
    THIRD_PARTY_PREFIXES = ("rw/", "cri/", "sce/", "lib/")
    THIRD_PARTY_FILES = {"crt0.c", "libc_core.c", "libcdvd.c", "_divdi3.c", "_moddi3.c"}

    def is_third_party(rel_file):
        norm = rel_file.replace("\\", "/")
        if norm.startswith("src/"):
            norm = norm[len("src/"):]
        if norm in THIRD_PARTY_FILES:
            return True
        return norm.startswith(THIRD_PARTY_PREFIXES)

    source_units = SU.unit_sources()
    if args.files:
        # a part is verified through its unit (one compile, every function once)
        files = []
        for path in explicit:
            unit = SU.unit_of(path)
            if unit not in files:
                files.append(unit)
    else:
        files = source_units
    if args.skip_nondefault_units:
        files = [p for p in files if TC.unit_compiler_id(p) == TC.DEFAULT_COMPILER]

    # Function boundaries: every Ghidra entry plus every marker address in the
    # whole repo (Ghidra misses many small functions; markers fill the gaps).
    bounds = {int(a, 16) for a in sizes["windows"]}
    for address, window in sizes["windows"].items():
        if window:
            bounds.add(int(address, 16) + window)
    marker_counts = {}
    for cpath in dict.fromkeys([*source_units, *files]):
        markers = scan_markers(cpath)
        marker_counts[cpath] = len(markers)
        bounds.update(mk["addr"] for mk in markers)
    boundaries = sorted(bounds)

    with tempfile.TemporaryDirectory(prefix="p3verify_") as td:
        try:
            all_results = verify_units(files, marker_counts, cfg, retail, boundaries, Path(td))
            check_snapshot(before, input_snapshot(explicit))
        except (OSError, VerificationInputError) as error:
            sys.exit(f"verify: {error}; refusing to write a partial report")

    counts = {}
    fp_counts = {}
    for r in all_results:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
        if not is_third_party(r["file"]):
            fp_counts[r["status"]] = fp_counts.get(r["status"], 0) + 1
    total = len(all_results)
    fp_total = sum(fp_counts.values())
    print(f"functions scanned: {total}")
    for st in ("MATCH", "STUB", "NONMATCHING", "STALE_NONMATCHING", "MISMATCH",
               "SIZE_MISMATCH", "WRONG_SYMBOL", "NO_SYMBOL", "COMPILE_ERROR", "SKIPPED", "UNKNOWN_ADDR"):
        if counts.get(st):
            print(f"  {st:<14} {counts[st]}")
    fp_match = fp_counts.get("MATCH", 0)
    fp_pct = f" ({100 * fp_match / fp_total:.1f}%)" if fp_total else ""
    print(f"first-party functions scanned: {fp_total}")
    print(f"  MATCH          {fp_match}{fp_pct}")
    for st in ("STUB", "NONMATCHING", "STALE_NONMATCHING", "MISMATCH",
               "SIZE_MISMATCH", "WRONG_SYMBOL", "NO_SYMBOL", "COMPILE_ERROR", "SKIPPED", "UNKNOWN_ADDR"):
        if fp_counts.get(st):
            print(f"  {st:<14} {fp_counts[st]}")

    skipped = [r for r in all_results if r["status"] == "SKIPPED"]
    if skipped:
        reasons = sorted({r.get("compiler", "?") for r in skipped})
        print(f"skipped: {len(skipped)} functions in {len({r['file'] for r in skipped})} units "
              f"({', '.join(reasons)} not configured; see docs/toolchain.md); they are not counted as matches")
    bad = failing_rows(all_results)
    if args.show_mismatches:
        for r in bad:
            print(f"\n{r['status']}: {r['file']}:{r.get('line','?')} "
                  f"{r.get('name')} @ {r.get('addr')}")
            if r.get("normalized_diff") is not None:
                print(f"  obj {r.get('object_size')}B window {r.get('window')}B "
                      f"normalized_diff {r['normalized_diff']} first {r.get('first_diffs', [])}")
            if r.get("detail"):
                print(f"  {r['detail']}")

    if args.json:
        write_report(args.json, dict(summary=counts, summary_first_party=fp_counts, results=all_results))
        print(f"report: {args.json}")

    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
