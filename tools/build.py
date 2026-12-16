#!/usr/bin/env python3
"""Persona 3 FES matching build driver (standard object-linked model).

Pipeline:
  retail ELF --extract--> image.bin (loadable PT_LOAD payload, vram 0x100000)
  decompiled TUs:  src/*.c --mwccgap(mwccps2 + GNU as r5900)--> C objects
  everything else: splat GAS, carved around the C-owned ranges,
                   --mipsel-linux-gnu-as(r5900)--> asm objects
  data ranges:     .incbin from image.bin --mipsel-linux-gnu-as--> data objects
  all objects   --mwldps2 + generated build/slus21621.lcf--> loadable image
  verify:          linked PT_LOAD payload sha1 == retail loadable image

The linker command file defines `_gp` and the recovered data-symbol addresses
(config/symbols_recovered.txt, plus splat's undefined_*_auto.txt) so mwldps2 can
resolve the C objects' relocations to the retail values.  Eligible C TUs are
selected automatically: every marked function must match, the object must own no
data sections yet, and every external symbol it references must be resolvable.

Config: config/slus21621.yaml; toolchain via tools/verify_config*.json or
P3_MWCC / P3_RETAIL_ELF.  GNU binutils on PATH or through WSL Debian.
"""
import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
BUILD = REPO / "build"
ASM = REPO / "asm"
OBJ = BUILD / "obj"
GEN_ASM = BUILD / "asm"        # carved chunk sources written by the `carve` stage
ELIG = BUILD / "elig"          # per-TU eligibility verdicts
PLAN = BUILD / "plan.json"     # which TUs link as C, and how the rest is chunked
IMAGE = REPO / "image.bin"
sys.path.insert(0, str(REPO / "tools"))
import verify as V  # noqa: E402
import asm as A  # noqa: E402
import build_cache as BC  # noqa: E402
import toolchain as TC  # noqa: E402
import symnames as SN  # noqa: E402
import elfstrip as ES  # noqa: E402
import srcunits as SU  # noqa: E402

IMAGE_SHA1 = "9203646d9aa48ff24eb4ba4b328b02df468a9483"
IMAGE_SIZE = 0x8ACC80
VRAM = 0x100000
RETAIL_SHA1 = "3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb"

# (name, kind, file-offset lo, file-offset hi); code regions get carved for C.
SEGMENTS = [
    ("code1", "code", 0x000000, 0x4A2000),
    ("data1", "data", 0x4A2000, 0x67F710),
    ("code2", "code", 0x67F710, 0x681000),
    ("data2", "data", 0x681000, 0x8ACC80),
]
BYTES_RE = re.compile(r"/\*\s*[0-9A-Fa-f]+\s+([0-9A-Fa-f]+)\s+[0-9A-Fa-f]{8}")


IS_WINDOWS = os.name == "nt"
REPLACE_ATTEMPTS = 8
REPLACE_DELAY = 0.05


def replace_file(source, destination, attempts=REPLACE_ATTEMPTS, delay=REPLACE_DELAY, windows=None, sleep=None):
    """os.replace that survives a scanner/indexer briefly holding the file on Windows (PermissionError, WinError 5/32/33).

    Bounded: at most `attempts` tries with a doubling delay (0.05 s, 0.1 s, ... about 6 s in all), every retry logged to
    stderr, the last PermissionError re-raised. Elsewhere (and for any other error) it is a plain os.replace."""
    if windows is None:
        windows = IS_WINDOWS
    for attempt in range(1, attempts + 1):
        try:
            os.replace(source, destination)
            return
        except PermissionError as exc:
            if not windows or attempt == attempts:
                raise
            wait = delay * 2 ** (attempt - 1)
            code = getattr(exc, "winerror", None) or exc.errno
            sys.stderr.write(f"build: replace {Path(destination).name}: PermissionError ({code}); "
                             f"attempt {attempt}/{attempts}, retrying in {wait:.2f}s\n")
            (sleep or time.sleep)(wait)


def cfg():
    c = {}
    for n in ("verify_config.json", "verify_config.local.json"):
        p = REPO / "tools" / n
        if p.is_file():
            c.update(json.loads(p.read_text()))
    c["mwcc"] = os.environ.get("P3_MWCC", c.get("mwcc"))
    c["retail_elf"] = os.environ.get("P3_RETAIL_ELF", c.get("retail_elf"))
    if not c.get("mwcc"):
        sys.exit("build: set mwcc in tools/verify_config.local.json or P3_MWCC")
    c["ld_exe"] = str(Path(c["mwcc"]).with_name("mwldps2.exe"))
    c["cflags"] = c.get("cflags", ["-O2"])
    if not isinstance(c["cflags"], list) or not all(isinstance(flag, str) for flag in c["cflags"]):
        sys.exit("build: cflags in tools/verify_config*.json must be a JSON string list")
    c["compile_flags"] = [*c["cflags"], "-Iinclude"]
    return c


def sh(cmd, **kw):
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, **kw)
    if p.returncode:
        sys.stderr.write(p.stdout)
        sys.exit(f"build: command failed: {cmd[0]}")
    return p.stdout


def extract_image(c):
    elf = Path(c["retail_elf"]).read_bytes()
    phoff = struct.unpack_from("<I", elf, 0x1c)[0]
    for i in range(struct.unpack_from("<H", elf, 0x2c)[0]):
        t, off, va, pa, fsz, msz = struct.unpack_from("<IIIIII", elf, phoff + i * 0x20)
        if t == 1 and va == VRAM:
            IMAGE.write_bytes(elf[off:off + fsz])
            return
    sys.exit("build: could not find loadable segment in retail ELF")


def patch_align1(path, sec):
    d = bytearray(path.read_bytes())
    shoff = struct.unpack_from("<I", d, 0x20)[0]
    she, shn, shx = struct.unpack_from("<HHH", d, 0x2e)
    sto = struct.unpack_from("<IIIIII", d, shoff + shx * she)[4]

    def nm(n):
        e = d.find(b"\0", sto + n)
        return d[sto + n:e].decode()
    for i in range(shn):
        o = shoff + i * she
        if nm(struct.unpack_from("<I", d, o)[0]) == sec:
            struct.pack_into("<I", d, o + 0x20, 1)
    path.write_bytes(d)


def progbitsify(path, names=(".sbss", ".bss")):
    """Convert a compiled object's NOBITS data sections (.sbss/.bss) to PROGBITS
    backed by real zero bytes. Retail keeps these small-bss regions inside the
    loadable image as zeros, so linking them as zero-filled PROGBITS reproduces
    the bytes and keeps file-offset == vaddr through the linked image (mwldps2
    will not advance the file offset across a NOBITS section placed mid-image)."""
    d = bytearray(path.read_bytes())
    shoff = struct.unpack_from("<I", d, 0x20)[0]
    she, shn, shx = struct.unpack_from("<HHH", d, 0x2e)
    sto = struct.unpack_from("<IIIIII", d, shoff + shx * she)[4]

    def nm(n):
        e = d.find(b"\0", sto + n)
        return d[sto + n:e].decode()
    for i in range(shn):
        o = shoff + i * she
        name_off, s_type = struct.unpack_from("<II", d, o)
        size = struct.unpack_from("<I", d, o + 0x14)[0]
        if s_type == 8 and size and nm(name_off) in names:  # SHT_NOBITS
            zoff = len(d)
            d += b"\x00" * size
            struct.pack_into("<I", d, o + 0x04, 1)      # sh_type -> PROGBITS
            struct.pack_into("<I", d, o + 0x10, zoff)   # sh_offset -> the zeros
    path.write_bytes(d)


# ---------------------------------------------------------------- symbol table

def load_lcf_symbols():
    """Symbols the linker must DEFINE: _gp, recovered data symbols, and splat's
    auto undefined lists. Recovered *function* symbols are defined by the asm
    objects, so they are intentionally excluded here to avoid duplicates."""
    gp = None
    defs = {}  # name -> addr
    rec = REPO / "config" / "symbols_recovered.txt"
    if rec.is_file():
        for line in rec.read_text().splitlines():
            m = re.match(r"\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0x[0-9A-Fa-f]+).*?type:(\w+)", line)
            if not m:
                continue
            name, addr, kind = m.group(1), int(m.group(2), 16), m.group(3)
            if kind == "gp":
                gp = addr
            elif kind == "data":
                defs[name] = addr
    for fname in ("undefined_syms_auto.txt", "undefined_funcs_auto.txt"):
        p = REPO / fname
        if not p.is_file():
            continue
        for line in p.read_text().splitlines():
            m = re.match(r"\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0x[0-9A-Fa-f]+|\d+)", line)
            if m and m.group(1) not in defs:
                defs[m.group(1)] = int(m.group(2), 0)
    return gp, defs


def load_symbol_names():
    names = set()
    p = REPO / "config" / "symbol_addrs.txt"
    if p.is_file():
        for line in p.read_text().splitlines():
            m = re.match(r"\s*([A-Za-z_.$][\w.$]*)\s*=", line)
            if m:
                names.add(m.group(1))
    return names


def name_address(name):
    """The retail address a symbol a C object leaves undefined stands for, or None.

    tools/symnames.py has the rules: registered names, marked functions of other units,
    `#pragma alias` nicknames, names that spell an address and gp-relative names.  A name
    none of them knows keeps its unit out of the image until someone registers it."""
    return SN.name_address(name)


def load_symbol_addr_map():
    """name -> address for every entry in config/symbol_addrs.txt."""
    out = {}
    p = REPO / "config" / "symbol_addrs.txt"
    if p.is_file():
        for line in p.read_text().splitlines():
            m = re.match(r"\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0[xX][0-9A-Fa-f]+|\d+)\s*;", line)
            if m:
                out[m.group(1)] = int(m.group(2), 0)
    return out


def c_object_exports(obj_path):
    """Global defined symbol names exported by a compiled C object."""
    obj = V.ObjectFile(obj_path)
    return {s["name"] for s in obj.symbols
            if s["name"] and s.get("shndx", 0) != 0}


def load_windows():
    p = REPO / "tools" / "slus21621_functions.json"
    return sorted(int(k, 16) for k in json.loads(p.read_text())["windows"])


def load_windows_map():
    """{function address: window size} (the function's code plus its padding to the next entry)."""
    p = REPO / "tools" / "slus21621_functions.json"
    return {int(k, 16): int(v) for k, v in json.loads(p.read_text())["windows"].items()}


# ---------------------------------------------------------------- C-object choice

DATA_SECTIONS = (".rodata", ".data", ".sdata", ".sbss", ".bss")


def _is_owned_data_section(section):
    """True for compiler-owned allocatable bytes (not executable text)."""
    return (
        section.get("type") in (1, 8)  # SHT_PROGBITS / SHT_NOBITS
        and section.get("size", 0)
        and section.get("flags", 0) & 0x2  # SHF_ALLOC
        and not section.get("flags", 0) & 0x4  # SHF_EXECINSTR
    )


def _s16(x):
    x &= 0xFFFF
    return x - 0x10000 if x & 0x8000 else x


def _s32(x):
    x &= 0xFFFFFFFF
    return x - 0x100000000 if x & 0x80000000 else x


def section_reloc_records(obj, target_idx):
    """Relocations targeting a section, including their symbol records."""
    out = []
    for s in obj.sh:
        if s["type"] != 9 or s["info"] != target_idx:  # SHT_REL
            continue
        syms = obj.symtabs[s["link"]]
        ent = s["entsize"] or 8
        for j in range(s["size"] // ent):
            ro, ri = struct.unpack_from("<II", obj.data, s["offset"] + j * ent)
            symidx = ri >> 8
            sym = syms[symidx] if symidx < len(syms) else {}
            out.append(dict(offset=ro, r_type=ri & 0xFF, symbol=sym.get("name"),
                            symbol_record=sym))
    return out


def section_relocs(obj, target_idx):
    """(offset, r_type, symbol_name) for relocations targeting a section."""
    return [(r["offset"], r["r_type"], r["symbol"])
            for r in section_reloc_records(obj, target_idx)]


def recover_text_section_bases(obj, real):
    """Recover linked addresses for executable sections from matched functions."""
    import collections
    votes = collections.defaultdict(set)
    sections = {
        s["idx"]: s for s in obj.sh
        if s.get("type") == 1 and s.get("flags", 0) & 0x4
    }
    for marker in real:
        candidates = [
            sym for sym in obj.symbols
            if sym["name"] == marker["name"]
            and sym.get("size")
            and sym.get("shndx") in sections
        ]
        for sym in candidates:
            votes[sym["shndx"]].add(marker["addr"] - sym["value"])
    bases = {
        idx: next(iter(values))
        for idx, values in votes.items() if len(values) == 1
    }
    # Linkers concatenate same-name sections with alignment.  Fill in
    # unreferenced text sections from a section whose base was recovered.
    by_name = collections.defaultdict(list)
    for section in sections.values():
        by_name[section.get("name", "")].append(section)
    for secs in by_name.values():
        secs.sort(key=lambda s: s["idx"])
        offsets = []
        off = 0
        for section in secs:
            align = section.get("addralign", 1) or 1
            off = (off + align - 1) & ~(align - 1)
            offsets.append(off)
            off += section["size"]
        group_bases = {
            bases[section["idx"]] - offset
            for section, offset in zip(secs, offsets)
            if section["idx"] in bases
        }
        if len(group_bases) == 1:
            base = next(iter(group_bases))
            for section, offset in zip(secs, offsets):
                bases.setdefault(section["idx"], base + offset)
    return bases


class _Addresses(dict):
    """Known absolute addresses; a name nobody listed falls back to symnames.name_address,
    so data placement sees the same addresses the link will define."""

    def __missing__(self, name):
        addr = name_address(name)
        if addr is None:
            raise KeyError(name)
        return addr

    def __contains__(self, name):
        return dict.__contains__(self, name) or name_address(name) is not None

    def get(self, name, default=None):
        return self[name] if name in self else default


def _resolvable_info(resolvable):
    """Return (known names, known absolute addresses) for reloc validation."""
    names = set(resolvable)
    addresses = {
        name: value for name, value in resolvable.items()
        if isinstance(value, int)
    } if hasattr(resolvable, "items") else {}
    if not addresses:
        addresses.update(load_symbol_addr_map())
    for path in (REPO / "config" / "symbols_recovered.txt",
                 REPO / "undefined_syms_auto.txt",
                 REPO / "undefined_funcs_auto.txt"):
        if not path.is_file():
            continue
        for line in path.read_text().splitlines():
            match = re.match(
                r"\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0x[0-9A-Fa-f]+|\d+)", line
            )
            if match and match.group(1) in names:
                addresses.setdefault(match.group(1), int(match.group(2), 0))
    return names, _Addresses(addresses)


def _placed_symbol_addresses(obj, placements, external):
    """Map object symbols to their addresses after section placement."""
    addresses = {}
    for symbol in obj.symbols:
        name = symbol.get("name")
        if not name:
            continue
        shndx = symbol.get("shndx", 0)
        if shndx in placements:
            addresses.setdefault(name, placements[shndx] + symbol["value"])
        elif shndx == 0xFFF1:  # SHN_ABS
            addresses.setdefault(name, symbol["value"])
        elif shndx == 0 and name in external:
            addresses.setdefault(name, external[name])
    return addresses


def _relocated_section_bytes(obj, section, linked_addr, retail, placements, gp,
                             external):
    """Apply a section's SHT_REL records as mwldps2 will, then return its bytes."""
    if section["type"] == 8:  # SHT_NOBITS
        return bytes(section["size"])
    start = section["offset"]
    original = obj.data[start:start + section["size"]]
    linked = bytearray(original)
    records = section_reloc_records(obj, section["idx"])
    if not records:
        return bytes(linked)
    symbols = _placed_symbol_addresses(obj, placements, external)
    for record in records:
        if record["symbol"] not in symbols:
            return None
    endian = getattr(obj, "endian", "<")

    def u16(offset):
        return struct.unpack_from(endian + "H", original, offset)[0]

    def u32(offset):
        return struct.unpack_from(endian + "I", original, offset)[0]

    def put16(offset, value):
        struct.pack_into(endian + "H", linked, offset, value & 0xFFFF)

    def put32(offset, value):
        struct.pack_into(endian + "I", linked, offset, value & 0xFFFFFFFF)

    # Instruction offsets need not be in stream order: MWCC can hoist a LUI
    # ahead of another pair without moving its relocation ahead of that pair.
    hi_to_lo = {}
    following_lo = {}
    for index in range(len(records) - 1, -1, -1):
        record = records[index]
        symbol = record["symbol"]
        if record["r_type"] == 6:
            following_lo[symbol] = record["offset"]
        elif record["r_type"] == 5 and symbol in following_lo:
            hi_to_lo[index] = following_lo[symbol]

    for index, record in enumerate(records):
        offset, rtype = record["offset"], record["r_type"]
        target = symbols[record["symbol"]]
        if rtype == 2:  # R_MIPS_32: table entries and pointers
            put32(offset, target + u32(offset))
        elif rtype == 4:  # R_MIPS_26
            word = u32(offset)
            addend = (word & 0x03FFFFFF) << 2
            put32(offset, (word & 0xFC000000) | ((target + addend) >> 2))
        elif rtype == 5:  # R_MIPS_HI16 (pair with its following LO16)
            word = u32(offset)
            addend = (word & 0xFFFF) << 16
            if index in hi_to_lo:
                addend += _s16(u16(hi_to_lo[index]))
            # the sum wraps modulo 2**32 as the linker's does (a negative addend is stored as 0xFFFDxxxx)
            put32(offset, (word & 0xFFFF0000)
                   | (((target + addend + 0x8000) >> 16) & 0xFFFF))
        elif rtype == 6:  # R_MIPS_LO16
            put32(offset, (u32(offset) & 0xFFFF0000)
                   | (target + _s16(u16(offset))) & 0xFFFF)
        elif rtype in (7, 8):  # GPREL16 / LITERAL
            put16(offset, target + _s16(u16(offset)) - gp)
        elif rtype == 12:  # R_MIPS_GPREL32
            put32(offset, target + _s32(u32(offset)) - gp)
        elif rtype == 1:  # R_MIPS_16
            put16(offset, target + _s16(u16(offset)))
        elif rtype == 3:  # R_MIPS_REL32
            put32(offset, target + _s32(u32(offset)) - (linked_addr + offset))
        else:
            # Unknown data relocations are not safe to mask: reject the TU.
            return None
    return bytes(linked)
def _find_retail_data_bases(obj, section, retail, placements, gp, external):
    """Find unique retail placement for a section whose address is unreferenced."""
    if section["type"] == 8 or not hasattr(retail, "segs"):
        return []
    if any(r["r_type"] == 3 for r in section_reloc_records(obj, section["idx"])):
        return []  # R_MIPS_REL32 depends on the candidate address itself.
    expected = _relocated_section_bytes(
        obj, section, 0, retail, placements, gp, external
    )
    if expected is None:
        return []
    align = section.get("addralign", 1) or 1
    candidates = []
    for vaddr, offset, filesz in retail.segs:
        blob = retail.data[offset:offset + filesz]
        pos = blob.find(expected)
        while pos >= 0:
            address = vaddr + pos
            if address % align == 0:
                candidates.append(address)
            pos = blob.find(expected, pos + 1)
    return candidates


def _section_relocates_at(obj, section, address, retail, placements, gp, external):
    """Apply and compare one data section after all targets are placed."""
    linked = _relocated_section_bytes(
        obj, section, address, retail, placements, gp, external
    )
    try:
        return linked is not None and linked == retail.bytes_at(address, section["size"])
    except ValueError:      # an address outside the image: the votes were nonsense
        return False


def recover_section_bases(obj, real, retail, gp, blame_out=None):
    """shndx -> recovered base address (from matched functions' relocs to the
    object's own data symbols). Only sections with a single consistent vote.

    When the references disagree and `blame_out` is a set, the base most references agree on
    is taken (a strict majority) and the functions that disagree are added to `blame_out`: the
    source declares one variable where retail has two, and those functions are the ones that
    name the wrong one.  A tie leaves the section without a base and blames every voter."""
    import collections
    sym = {}
    for symbol in obj.symbols:
        if symbol["name"]:
            sym.setdefault(symbol["name"], (symbol.get("shndx", 0), symbol["value"]))
    alloc_data = {
        s["idx"] for s in obj.sh if _is_owned_data_section(s)
    }
    votes = collections.defaultdict(lambda: collections.defaultdict(set))   # shndx -> base -> functions
    for m in real:
        try:
            body, rels = obj.function(m["name"])
        except KeyError:
            continue
        win = retail.bytes_at(m["addr"], len(body))
        pend = collections.defaultdict(list)
        for r in rels:
            off, t, nm = r["offset"], r["r_type"], r["symbol"]
            if not nm or nm not in sym or off + 4 > len(win):
                continue
            shndx, stval = sym[nm]
            if shndx == 0 or shndx not in alloc_data:
                continue
            wc, wr = struct.unpack_from("<I", body, off)[0], struct.unpack_from("<I", win, off)[0]
            if t == 4:
                a = (((wr & 0x03FFFFFF) << 2) | ((m["addr"] + off) & 0xF0000000)) - ((wc & 0x03FFFFFF) << 2)
                votes[shndx][a - stval].add(m["name"])
            elif t == 5:
                pend[nm].append((wc, wr))
            elif t == 6:
                for hc, hr in pend[nm]:
                    a = (((hr & 0xFFFF) << 16) + _s16(wr)) - (((hc & 0xFFFF) << 16) + _s16(wc))
                    # the pair's addend may be negative (`gPcs[pcId - 0x100]` folds to base - 0x36280): the sum wraps modulo
                    # 2**32 as the linker's does, or the section would get two bases
                    votes[shndx][(a - stval) & 0xFFFFFFFF].add(m["name"])
                pend[nm] = []
            elif t in (7, 8):       # GPREL16 / LITERAL (a pooled float or double)
                votes[shndx][gp + (_s16(wr) - _s16(wc)) - stval].add(m["name"])
    bases = {}
    for idx, by_base in votes.items():
        if len(by_base) == 1:
            bases[idx] = next(iter(by_base))
            continue
        if blame_out is None:
            continue
        ranked = sorted(by_base.items(), key=lambda kv: -len(kv[1]))
        if len(ranked[0][1]) > len(ranked[1][1]):
            bases[idx] = ranked[0][0]
            for _base, functions in ranked[1:]:
                blame_out.update(functions)
        else:
            for _base, functions in ranked:
                blame_out.update(functions)
    return bases


def propagate_section_bases(obj, bases, retail):
    """Extend `bases` through pointers: a data section whose address is known holds R_MIPS_32
    words that point at other data sections (a table of string literals), and retail's own word
    there says where each of them is.  Repeats until nothing new turns up."""
    import collections
    sym_by_name = {}
    for symbol in obj.symbols:
        if symbol["name"]:
            sym_by_name.setdefault(symbol["name"], symbol)
    data_idx = {sec["idx"] for sec in obj.sh if _is_owned_data_section(sec)}
    by_idx = {sec["idx"]: sec for sec in obj.sh}
    bases = dict(bases)
    changed = True
    while changed:
        changed = False
        votes = collections.defaultdict(collections.Counter)
        for idx in list(bases):
            sec = by_idx[idx]
            for record in section_reloc_records(obj, idx):
                if record["r_type"] != 2:
                    continue
                target = sym_by_name.get(record["symbol"])
                if not target or target.get("shndx", 0) not in data_idx or target["shndx"] in bases:
                    continue
                off = record["offset"]
                word = struct.unpack_from("<I", retail.bytes_at(bases[idx] + off, 4))[0]
                addend = struct.unpack_from("<I", obj.data, sec["offset"] + off)[0]
                votes[target["shndx"]][word - addend - target["value"]] += 1
        for shndx, counter in votes.items():
            if len(counter) == 1:
                bases[shndx] = counter.most_common(1)[0][0]
                changed = True
    return bases


def plan_data_sections(obj, real, retail, gp, resolvable, resolvable_addrs=None, placements_out=None,
                       notes_out=None, why_out=None, blame_out=None, unbased_out=None):
    """Place every compiler-owned allocatable data section byte-exactly.

    Relocations are applied using the recovered section placements before
    comparing with retail.  This deliberately checks relocation addends (for
    example, a switch-table entry targeting an internal text label) instead of
    inheriting the function-level relocation mask.
    """
    import collections
    _names, external = _resolvable_info(resolvable)
    if resolvable_addrs:
        external.update(resolvable_addrs)
    bases = propagate_section_bases(obj, recover_section_bases(obj, real, retail, gp, blame_out), retail)
    by_name = collections.defaultdict(list)
    for section in obj.sh:
        if _is_owned_data_section(section):
            by_name[section.get("name", "")].append(section)
    per_name = {}
    placements = recover_text_section_bases(obj, real)
    for name, secs in by_name.items():
        secs.sort(key=lambda s: s["idx"])  # mwld concatenates same-name sections in shndx order
        base = bases.get(secs[0]["idx"])
        offsets = []
        if base is not None:
            cursor = base
            for section in secs:
                # a section alone in its name keeps the address its references vote for: its
                # alignment is the compiler's, not retail's (a pooled string sits anywhere)
                align = (section.get("addralign", 1) or 1) if len(secs) > 1 else 1
                cursor = (cursor + align - 1) & ~(align - 1)
                offsets.append(cursor - base)
                cursor += section["size"]
            total = cursor - base
        else:
            off = 0
            for section in secs:
                align = (section.get("addralign", 1) or 1) if len(secs) > 1 else 1
                off = (off + align - 1) & ~(align - 1)
                offsets.append(off)
                off += section["size"]
            total = off
            for section, offset in zip(secs, offsets):
                if section["idx"] in bases:
                    base = bases[section["idx"]] - offset
                    break
            if base is None:
                candidates = []
                for section, offset in zip(secs, offsets):
                    found = _find_retail_data_bases(
                        obj, section, retail, placements, gp, external
                    )
                    if len(found) == 1:
                        candidates.append(found[0] - offset)
                if len(set(candidates)) != 1:
                    if unbased_out is not None:
                        unbased_out.update(sec["idx"] for sec in secs)
                    if why_out is not None:
                        why_out.append(f"{name}: no address (no reference fixes it and retail holds "
                                       f"{len(set(candidates))} candidates)")
                    return False, {}
                base = candidates[0]
        for section, offset in zip(secs, offsets):
            addr = base + offset
            if section["idx"] in bases and bases[section["idx"]] != addr:
                if why_out is not None:
                    why_out.append(f"{name}: its references put it at {bases[section['idx']]:#x}, not {addr:#x}")
                return False, {}
            placements[section["idx"]] = addr
        per_name[name] = (base, total)

    for name, secs in by_name.items():
        for section in secs:
            addr = placements[section["idx"]]
            if not _section_relocates_at(
                obj, section, addr, retail, placements, gp, external
            ):
                if notes_out is None:
                    return False, {}
                # The address is known (the code's own references say so) but the C holds other
                # bytes than retail: the image keeps retail's, and the unit says so.
                notes_out.append(f"{name} at {addr:#x} differs from retail")
    # Two sections at one address are two names for one retail datum (a source file that
    # declares a variable twice, a string retail pooled): both symbols become that address.
    if placements_out is not None:
        placements_out.update(placements)
    return True, per_name


def reference_audit(obj, real, retail, gp, placements, external, details=None):
    """"" when every marked function's code, relocated as the linker will, equals retail's
    bytes; else a reason naming the first reference that lands somewhere else.

    verify.py masks relocation fields, so a function can match while a call, a string or a
    static it refers to resolves to another address (an assert whose __FILE__ names the
    wrong file, a nickname of the wrong function).  The data placement above is recovered
    from the code's own references; this is the check that they all agree with it."""
    for m in real:
        try:
            rec = obj._function_record(m["name"])
        except KeyError:
            continue
        section = rec["section"]
        if section["idx"] not in placements or rec["symbol"]["value"]:
            continue
        linked = _relocated_section_bytes(obj, section, placements[section["idx"]], retail,
                                          placements, gp, external)
        want = retail.bytes_at(m["addr"], section["size"])
        if linked is None:
            why = f"{m['name']}: a reference cannot be resolved to an address"
            if details is None:
                return why
            details.append((m["name"], why))
            continue
        if linked != want:
            records = section_reloc_records(obj, section["idx"])
            for at in range(0, len(want), 4):
                if linked[at:at + 4] == want[at:at + 4]:
                    continue
                near = [r for r in records if at - 3 <= r["offset"] <= at]
                what = f" (reference to {near[0]['symbol']})" if near else ""
                why = (f"{m['name']}+{at:#x}: linked {linked[at:at + 4].hex()} but retail has "
                       f"{want[at:at + 4].hex()}{what}")
                if details is None:
                    return why
                details.append((m["name"], why))
    return details[0][1] if details else ""


def link_supported(cpath):
    """Units built by an mwcc (the b210 default and the b119 RenderWare objects) link as C objects.

    Their objects have one code section per function, which is what the link object model
    (link_object_bytes) needs.  An ee-gcc unit (the CRI ADX middleware) compiles to one `.text`
    for the whole file: its functions are verified per function by tools/verify.py but their
    address ranges stay on the retail-assembly baseline."""
    return TC.COMPILERS[TC.unit_compiler_id(cpath)].kind == "mwcc"


def is_candidate(markers):
    """True when a TU owns marked functions: a unit links as C whatever its NONMATCHING
    functions are, because their code comes from retail (link_object_bytes).  Static (no compile)."""
    return any(m["name"] for m in markers)


def unit_has_asm(markers):
    """True when any marked function of the unit links from retail bytes (NONMATCHING or STUB)."""
    return any(m["name"] and (m["nonmatching"] or m["stub"]) for m in markers)


_SPLAT_BLOCKS = None


def splat_block_starts():
    """Addresses where splat's code listing starts a block (a `nonmatching` line).

    The carve step removes whole blocks.  A C object whose range starts or ends inside a
    block would leave that block's remainder in the asm chunk beside it, so such a unit
    cannot link until splat has a symbol at each of its edges.  Cached beside the build
    outputs, keyed by the splat files' size and mtime."""
    global _SPLAT_BLOCKS
    if _SPLAT_BLOCKS is not None:
        return _SPLAT_BLOCKS
    files = [ASM / "code1.s", ASM / "code2.s"]
    if not all(f.is_file() for f in files):
        _SPLAT_BLOCKS = set()
        return _SPLAT_BLOCKS
    key = [[f.stat().st_size, f.stat().st_mtime_ns] for f in files]
    cache = BUILD / ".splat_blocks.json"
    try:
        saved = json.loads(cache.read_text(encoding="utf-8"))
        if saved.get("key") == key:
            _SPLAT_BLOCKS = set(saved["starts"])
            return _SPLAT_BLOCKS
    except (OSError, ValueError, KeyError):
        pass
    starts = set()
    for f in files:
        pending = False
        for line in f.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("nonmatching"):
                pending = True
            elif pending:
                m = BYTES_RE.search(line)
                if m:
                    starts.add(int(m.group(1), 16))
                    pending = False
    for _name, kind, lo, hi in SEGMENTS:      # a code segment's edges are block edges too
        if kind == "code":
            starts.update((VRAM + lo, VRAM + hi))
    cache.parent.mkdir(parents=True, exist_ok=True)
    cache.write_text(json.dumps({"key": key, "starts": sorted(starts)}), encoding="utf-8")
    _SPLAT_BLOCKS = starts
    return starts


def cobj_runs(o):
    """[(start, end, section)] of a linked unit: each run of consecutive functions is placed at its
    own address (a unit's functions need not be one block: other units can sit between them)."""
    runs = o.get("runs")
    return ([(r["start"], r["end"], r["section"]) for r in runs] if runs
            else [(o["start"], o.get("end", o["start"]), ".text")])


def function_runs(addresses, windows):
    """[(start, end)] runs of consecutive function windows among `addresses`."""
    runs = []
    for addr in sorted(set(addresses)):
        end = addr + windows[addr]
        if runs and runs[-1][1] == addr:
            runs[-1][1] = end
        else:
            runs.append([addr, end])
    return [(a, b) for a, b in runs]


def gap_functions(obj):
    """{name: retail address} of the functions link_object_bytes added for code no marker names."""
    return {sym["name"]: int(sym["name"][4:], 16) for sym in obj.symbols
            if sym["name"].startswith("gap_") and len(sym["name"]) == 12 and sym.get("shndx", 0)}


def text_layout_reason(obj, real):
    """"" when the object's code sections land exactly on the marked functions' retail
    addresses once the linker lays them out, else why not.

    The linker command file places one object's `.text` at its first marker and lays the
    object's code sections out in file order, each aligned to its own alignment.  So the
    object must hold nothing but the marked functions (a helper that a header defines would
    shift everything after it), in address order, with gaps that alignment alone produces."""
    by_name = {m["name"]: m["addr"] for m in real}
    by_name.update(gap_functions(obj))
    windows = load_windows_map()
    run_starts = {start for start, _end in function_runs([a for a in by_name.values() if a in windows], windows)}
    sections = [sec for sec in obj.sh if sec["flags"] & 4 and sec["type"] == 1 and sec["size"]]
    if not sections:
        return "no code"
    cursor = None
    for sec in sections:
        owners = [sym["name"] for sym in obj.symbols
                  if sym["shndx"] == sec["idx"] and sym["value"] == 0 and sym["name"] in by_name]
        if not owners:
            names = [sym["name"] for sym in obj.symbols
                     if sym["shndx"] == sec["idx"] and sym["name"] and not sym["name"].startswith(".")]
            return f"code the markers do not name ({', '.join(names[:3]) or 'unnamed section'})"
        addr = by_name[owners[0]]
        if cursor is None or addr in run_starts:
            if addr % max(sec["addralign"] or 1, 1):
                return f"{owners[0]} starts at {addr:#x}, not on the {sec['addralign']}-byte alignment of its section"
            cursor = addr
        align = max(sec["addralign"] or 1, 1)
        cursor = -(-cursor // align) * align
        if cursor != addr:
            return f"{owners[0]} would land at {cursor:#x}, retail has it at {addr:#x}"
        cursor += sec["size"]
    return ""


def functions_referencing(obj, real, shndxs):
    """Names of the marked functions whose code refers to a symbol in one of the sections."""
    where = {sym["name"]: sym.get("shndx", 0) for sym in obj.symbols if sym["name"]}
    found = set()
    for m in real:
        try:
            _body, rels = obj.function(m["name"])
        except KeyError:
            continue
        if any(where.get(r["symbol"], 0) in shndxs for r in rels):
            found.add(m["name"])
    return found


def tu_eligibility(cpath, obj, retail, resolvable, boundaries, gp, markers=None, demote_out=None):
    """Decide whether one compiled candidate TU links as a real C object.

    Every marked function must match retail, the functions must tile one
    contiguous range, every external reference must be resolvable, and every
    owned data section must be placeable byte-exact.  Returns
    (entry, "") with the .text range and data placements, or (None, reason).

    A function that fails on its own (its bytes differ, a name it calls cannot be resolved, a
    reference of it lands elsewhere than retail's, it names the wrong one of two statics) does
    not have to keep its unit out of the image: with `demote_out` (a dict) those functions are
    collected as {name: reason} and the result is (None, "demote: ...") so that the caller links
    them from retail's bytes instead and asks again."""
    import bisect
    markers = V.scan_markers(cpath) if markers is None else markers
    real = [m for m in markers if m["name"]]
    windows = load_windows_map()
    defined = {s["name"] for s in obj.symbols if s.get("shndx", 0) != 0}
    addrs = []
    blame = {}
    for m in real:
        try:
            body, rels = obj.function(m["name"])
        except KeyError:
            return None, f"{m['name']}: no symbol in the object"
        win = windows.get(m["addr"])        # the function's own window (code plus its padding)
        if win is None:
            i = bisect.bisect_right(boundaries, m["addr"])
            win = boundaries[i] - m["addr"] if i < len(boundaries) else None
        if not win or win > 0x10000:
            return None, f"{m['name']}: no plausible function window at {m['addr']:#x}"
        addrs.append((m["addr"], win))
        wb = retail.bytes_at(m["addr"], win)
        V.check_literal_relocs(obj, body, rels, wb[:len(body)], retail)
        if V.compare(body, rels, wb[:len(body)])[0] != 0 or len(body) > win or any(wb[len(body):]):
            if demote_out is None:
                return None, f"{m['name']}: bytes differ from retail"
            blame[m["name"]] = "bytes differ from retail"
            continue
        for r in rels:
            nm = r["symbol"]
            if nm and nm not in defined and nm not in resolvable and name_address(nm) is None:
                if demote_out is None:
                    return None, f"{m['name']}: unresolvable external {nm}"
                blame[m["name"]] = f"unresolvable external {nm}"
                break
    if not addrs:
        return None, "no marked functions"
    if demote_out is not None:
        # code no marker names that something kept still calls (a static helper retail has as
        # a function of its own, or not at all): the callers go to retail's bytes and the helper
        # then has no reference left and is dropped
        known = {m["name"] for m in real} | set(gap_functions(obj))
        helpers = {sym["name"] for sec in obj.sh if sec["flags"] & 4 and sec["type"] == 1 and sec["size"]
                   for sym in obj.symbols if sym["shndx"] == sec["idx"] and sym["name"]
                   and not sym["name"].startswith(".") and sym["name"] not in known}
        if helpers:
            for m in real:
                try:
                    _body, rels = obj.function(m["name"])
                except KeyError:
                    continue
                called = sorted({r["symbol"] for r in rels if r["symbol"] in helpers})
                if called and m["name"] not in blame:
                    blame[m["name"]] = f"calls {called[0]}, a function no marker names"
    if blame:
        demote_out.update(blame)
        name, why = next(iter(blame.items()))
        return None, f"demote: {name}: {why}"
    why = text_layout_reason(obj, real)
    if why:
        return None, f"code layout: {why}"
    addrs += [(addr, windows[addr]) for addr in gap_functions(obj).values() if addr in windows]
    addrs.sort()
    runs = function_runs([a for a, _w in addrs], windows)
    blocks = splat_block_starts()
    for first, last_end in runs:
        if blocks and first not in blocks:
            return None, f"splat block: a run of the unit starts at {first:#x}, inside a splat asm block"
        if blocks and last_end not in blocks:
            return None, f"splat block: a run of the unit ends at {last_end:#x}, inside a splat asm block"
    placements = {}
    notes = []
    why_data = []
    blame_votes, unbased = set(), set()
    data_ok, sections = plan_data_sections(obj, real, retail, gp, resolvable, placements_out=placements,
                                           notes_out=notes, why_out=why_data,
                                           blame_out=blame_votes if demote_out is not None else None,
                                           unbased_out=unbased if demote_out is not None else None)
    if demote_out is not None:
        blamed = {name: "its reference to a static disagrees with the others" for name in blame_votes}
        blamed.update({name: "it refers to a static retail has no single address for"
                       for name in functions_referencing(obj, real, unbased)})
        if blamed:
            demote_out.update(blamed)
            name, why = next(iter(blamed.items()))
            return None, f"demote: {name}: {why}"
    if not data_ok:
        return None, "an owned data section cannot be placed byte-exact" + (f" ({why_data[0]})" if why_data else "")
    _names, external = _resolvable_info(resolvable)
    details = [] if demote_out is not None else None
    why = reference_audit(obj, real, retail, gp, placements, external, details=details)
    if details:
        for name, text in details:
            demote_out[name] = f"reference: {text}"
        return None, f"demote: {details[0][1]}"
    if why:
        return None, f"reference: {why}"
    return dict(src=cpath, start=runs[0][0], end=runs[-1][1],
                runs=[dict(start=a, end=b, section=f".text__{k}") for k, (a, b) in enumerate(runs)],
                funcs=real, sections=sections, notes=notes), ""


def solve_unit(c, src, markers, retail, resolvable, boundaries, gp):
    """(object, entry, reason, demoted) for one unit: build the link object, check it, and when a
    function fails alone link it from retail's bytes (tu_eligibility, demote_out) and ask again,
    until nothing new fails.  `entry` is None when the unit cannot link, with `reason` why."""
    demoted = {}
    obj, entry, why = None, None, ""
    for _attempt in range(8):
        obj, why = link_shape_object(c, src, markers, demote=set(demoted))
        entry = None
        if obj is None:
            break
        fresh = {}
        entry, why = tu_eligibility(src, obj, retail, resolvable, boundaries, gp, markers,
                                    demote_out=fresh)
        if entry is not None or not (set(fresh) - set(demoted)):
            break
        demoted.update(fresh)
    return obj, entry, why, demoted


def eligible_c_objects(c, resolvable, boundaries, gp, cache):
    """Select decompiled TUs to link as real C objects: all markers match,
    contiguous function range, every external ref resolvable, and every owned
    data section placeable byte-exact. Returns dicts with .text range + data
    section placements, sorted by function start address."""
    retail = V.RetailElf(c["retail_elf"])
    out = []
    for cpath in SU.unit_sources():
        if not link_supported(cpath):
            continue
        markers = V.scan_markers(cpath)
        if not is_candidate(markers):
            continue
        _obj, entry, _why, _demoted = solve_unit(c, cpath, markers, retail, resolvable, boundaries, gp)
        if entry is not None:
            out.append(entry)
    out.sort(key=lambda d: d["start"])
    return out


# ---------------------------------------------------------------- asm carving

def split_blocks(text):
    """Split a splat asm file into (preamble, [(addr, lines)]). A block begins
    at a `nonmatching`/`glabel` line; its address is the first byte comment."""
    lines = text.splitlines(keepends=True)
    i = 0
    while i < len(lines) and not re.match(r"\s*(nonmatching|glabel)\b", lines[i]):
        i += 1
    preamble = lines[:i]
    blocks = []
    cur = []
    for ln in lines[i:]:
        if re.match(r"\s*nonmatching\b", ln) and cur:
            blocks.append(cur)
            cur = []
        cur.append(ln)
    if cur:
        blocks.append(cur)
    parsed = []
    for blk in blocks:
        addr = None
        for ln in blk:
            m = BYTES_RE.search(ln)
            if m:
                addr = int(m.group(1), 16)
                break
        parsed.append((addr, blk))
    return preamble, parsed


def carve_code(name, lo, hi, cobjs):
    """Split a code segment's splat asm around the C-owned ranges.

    Returns (preamble lines, {chunk index: body lines}).  A chunk is the run of
    asm blocks between two consecutive C ranges, so every chunk is one
    contiguous object that can be placed at its first address."""
    import bisect
    src = ASM / f"{name}.s"
    preamble, blocks = split_blocks(src.read_text())
    seg_lo, seg_hi = VRAM + lo, VRAM + hi
    ranges = sorted((start, end) for o in cobjs for start, end, _s in cobj_runs(o) if seg_lo <= start < seg_hi)
    starts = [r[0] for r in ranges]
    chunks = {}  # chunk index -> list of block lines (order preserved)
    cur_idx = None
    for addr, blk in blocks:
        if addr is None:
            # carry address-less fragment forward with the current chunk
            tgt = cur_idx if cur_idx is not None else 0
            chunks.setdefault(tgt, []).extend(blk)
            continue
        if any(s <= addr < e for s, e in ranges):
            continue  # carved: provided by a C object
        idx = bisect.bisect_right(starts, addr)
        cur_idx = idx
        chunks.setdefault(idx, []).extend(blk)
    return preamble, chunks


def chunk_first_address(body):
    """Address of the first byte-comment line of a chunk (None for an empty one)."""
    for ln in body:
        m = BYTES_RE.search(ln)
        if m:
            return int(m.group(1), 16)
    return None


def data_pieces(name, lo, hi, data_carves):
    """The [a, b) file ranges of a data segment left over after the C-owned data."""
    seg_lo, seg_hi = VRAM + lo, VRAM + hi
    carves = sorted((s, e) for s, e in data_carves if seg_lo <= s < seg_hi)
    pieces = []
    cur = lo
    for s, e in carves:
        s_off, e_off = s - VRAM, e - VRAM
        if s_off > cur:
            pieces.append((cur, s_off))
        cur = max(cur, e_off)
    if cur < hi:
        pieces.append((cur, hi))
    return pieces


def data_chunk_text(name, a, b):
    """Assembler source that .incbin's one retained data range from image.bin."""
    nl = chr(10)
    return (f'.section .{name}, "aw"{nl}'
            f'.incbin "../image.bin", {hex(a)}, {hex(b - a)}{nl}')


def plan_chunks(cobjs):
    """Describe every object that carries the non-C parts of the image, in link order.

    Each descriptor names the assembler source, the object it becomes, the address
    the linker places it at and the section that carries it.  Code segments that
    own no C range are assembled straight from the splat file; the others are
    carved into build/asm/<segment>_<first address>.s.  Naming a chunk by its
    address keeps the others untouched when a TU joins or leaves the C set."""
    data_carves = [(base, base + size) for o in cobjs for base, size in o["sections"].values()]
    chunks = []
    for name, kind, lo, hi in SEGMENTS:
        if kind == "code":
            if any(VRAM + lo <= start < VRAM + hi for o in cobjs for start, _e, _s in cobj_runs(o)):
                _preamble, bodies = carve_code(name, lo, hi, cobjs)
                for idx, body in sorted(bodies.items()):
                    first = chunk_first_address(body)
                    if first is None:
                        continue
                    label = f"{name}_{first:08x}"
                    chunks.append(dict(name=label, kind="code", segment=name, index=idx,
                                       src=(GEN_ASM / f"{label}.s").relative_to(REPO).as_posix(),
                                       first=first, section=".text"))
            else:
                chunks.append(dict(name=name, kind="code", segment=name, index=None,
                                   src=(ASM / f"{name}.s").relative_to(REPO).as_posix(),
                                   first=VRAM + lo, section=".text"))
        else:
            for i, (a, b) in enumerate(data_pieces(name, lo, hi, data_carves)):
                label = f"{name}_{VRAM + a:08x}"
                chunks.append(dict(name=label, kind="data", segment=name, index=i,
                                   src=(GEN_ASM / f"{label}.s").relative_to(REPO).as_posix(),
                                   first=VRAM + a, section=f".{name}", start=a, end=b))
    return chunks


def chunk_object_path(chunk):
    return OBJ / "asm" / f"{chunk['name']}.o"


def assemble_chunk(chunk, src, out):
    """Assemble one chunk source into a linkable object (GNU as, R5900).

    Code chunks are checked against the retail words and any word GNU as would
    encode differently is rewritten to `.word`; both kinds get byte alignment so
    the linker places them exactly at their first address."""
    out = Path(out)
    out.parent.mkdir(parents=True, exist_ok=True)
    tmp = out.with_name(f".{out.name}.{os.getpid()}.tmp")
    try:
        if chunk["kind"] == "code":
            first = chunk["first"]
            ok, log, _lines = A.assemble(src, tmp, AS_TOOL, OBJCOPY_TOOL,
                                         ref=IMAGE.read_bytes(), vram=first, ref_lo=first - VRAM,
                                         keep_text=True)
        else:
            ok, log, _lines = A.assemble(src, tmp, AS_TOOL, OBJCOPY_TOOL, keep_text=False)
        if not ok:
            sys.stderr.write(log + "\n")
            sys.exit(f"build: failed to assemble {chunk['name']}")
        patch_align1(tmp, chunk["section"])
        replace_file(tmp, out)
    finally:
        tmp.unlink(missing_ok=True)


def _include_dirs(flags):
    directories = []
    index = 0
    while index < len(flags):
        flag = flags[index]
        if flag == "-I" and index + 1 < len(flags):
            index += 1
            value = flags[index]
        elif flag.startswith("-I") and len(flag) > 2:
            value = flag[2:]
        else:
            index += 1
            continue
        path = Path(value)
        directories.append(path if path.is_absolute() else REPO / path)
        index += 1
    return directories


def _cache_inputs(mode):
    inputs = [Path(__file__), Path(BC.__file__)]
    if mode == "eligibility":
        inputs.append(Path(V.__file__))
    else:
        inputs.extend(sorted((REPO / "tools" / "mwccgap").rglob("*.py")))
        inputs.extend([ASM / "macro.inc", Path(ES.__file__)])
    return inputs


def _cache_tools(c, mode):
    tools = {"mwcc": c["mwcc"]}
    if mode == "link":
        tools.update({
            "assembler": AS_TOOL.argv,
            "objcopy": OBJCOPY_TOOL.argv,
        })
    return tools


def compile_argv(c, src, output):
    """THE command line that compiles one TU to an object with the unit's compiler.

    The eligibility objects, the `ninja` compile edges (`--compile`) and the
    header-dependency scan all take their argv from here, so a unit's compiler
    and flags are decided in this one place."""
    # the unit's one compile command (tools/toolchain.py); link-eligible units are mwcc
    return TC.compile_command(src, c, output, base=c["compile_flags"])


def compile_eligibility(c, src, cache, diagnostics=None):
    relative = src.relative_to(REPO)
    obj = OBJ / "eligibility" / (relative.as_posix().replace("/", "_") + ".o")

    flags = TC.mwcc_invocation(src, c, c["compile_flags"])[1]

    def produce(temporary):
        command = compile_argv(c, src, temporary)
        process = subprocess.run(command, cwd=REPO, stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, text=True)
        return process.returncode == 0 and temporary.is_file(), process.stdout

    compiled, _log = cache.build(
        mode="eligibility",
        output=obj,
        source=src,
        include_dirs=_include_dirs(flags),
        flags=flags,
        tools=_cache_tools(c, "eligibility"),
        inputs=_cache_inputs("eligibility"),
        producer=produce,
    )
    if diagnostics is not None:
        diagnostics.append(_log)
    return V.ObjectFile(obj) if compiled else None


def link_object_bytes(c, src, markers=None, demote=()):
    """(bytes, missing): the object the linker takes for one TU, from the analysis object.

    The unit is compiled exactly as verify.py compiles it (NON_MATCHING defined, so any
    retained C is visible to the compiler: a callee's body can change how its caller is
    compiled, so the link must be shaped by the same source). Then, per marker:

    * a `NONMATCHING` or `STUB` function's code (and that of a function in `demote`, see
      tu_eligibility) is replaced by its retail window
      (tools/elfstrip.py replace_functions): retail's bytes are linked;
    * a plain INCLUDE_ASM has no C to replace; insert its window as an extra function section;
    * code retail does not have and data nothing kept refers to are dropped, each function's
      section is aligned like its retail address and every data section gets its own name
      (strip_unmarked).

    A fallback that left no code in the analysis object is inserted as an extra function
    section, just like an unmarked retail gap function."""
    markers = V.scan_markers(src) if markers is None else markers
    cache = BC.ObjectCache(BUILD / "cache" / "c", REPO)
    analysis = compile_eligibility(c, src, cache)
    if analysis is None:
        raise SystemExit(f"build: failed to compile {src.relative_to(REPO)}")
    real = [m for m in markers if m["name"]]
    windows = load_windows_map()
    retail = V.RetailElf(c["retail_elf"])
    swaps = {}
    for m in real:
        if (m["nonmatching"] or m["stub"] or m["name"] in demote) and m["addr"] in windows:
            swaps[m["name"]] = retail.bytes_at(m["addr"], windows[m["addr"]])
    tmp = ELIG / (src.relative_to(REPO / "src").as_posix() + ".tmp.o")
    tmp.parent.mkdir(parents=True, exist_ok=True)
    tmp.write_bytes(analysis.data)
    try:
        progbitsify(tmp)
        data, missing = ES.replace_functions(tmp.read_bytes(), swaps)
    finally:
        tmp.unlink(missing_ok=True)
    data, _removed, _left = ES.strip_unmarked(data, {m["name"] for m in real},
                                              {m["name"]: m["addr"] for m in real})
    # Code retail has that the compiler left no section for: a NONMATCHING function it inlined
    # away, and every function inside the unit's range that no marker names (it has no C; its
    # bytes are retail's, "gap_<address>").  Then the code sections go in retail address order,
    # whatever order the source defined its functions in.
    extra = {name: (m["addr"], swaps[name]) for m in real for name in [m["name"]] if name in missing}
    if real:
        low = min(m["addr"] for m in real)
        high = max(m["addr"] + windows.get(m["addr"], 0) for m in real)
        marked_addresses = {m["addr"] for m in real} | SN.marker_addresses()   # this unit's and everyone's
        for addr, size in sorted(windows.items()):
            if low <= addr < high and addr not in marked_addresses:
                extra[f"gap_{addr:08x}"] = (addr, retail.bytes_at(addr, size))
    addresses = {m["name"]: m["addr"] for m in real}
    data = ES.arrange_code(data, addresses, extra)
    addresses.update({name: addr for name, (addr, _body) in extra.items()})
    data = ES.name_runs(data, function_runs([a for a in addresses.values() if a in windows], windows), addresses)
    return data, []


# ---------------------------------------------------------------- link

def write_lcf(entries, gp, defs):
    body = []
    if gp is not None:
        body.append(f"    _gp = {gp:#010x};")
    for nm, addr in sorted(defs.items(), key=lambda kv: kv[1]):
        body.append(f"    {nm} = {addr:#010x};")
    placed = []
    # Objects are placed one after another, each exactly where the previous one ends.  Code
    # is aligned to what its own address allows (16 at most): a blanket ALIGN(0x10) moved an
    # object that retail starts on an 8-byte boundary (a gcc-built library unit) by 8.
    # (mwldps2 crashes on absolute `. = address;` assignments, so the addresses stay implicit.)
    for start, obj, sec in sorted(entries, key=lambda e: e[0]):
        if sec == ".text":
            placed.append(f"        . = ALIGN({min(16, start & -start) if start else 16:#x});")
        placed.append(f"        {obj.name} ({sec})")
    lcf = (
        "MEMORY {\n"
        f"    image : ORIGIN = {VRAM:#x}, LENGTH = {IMAGE_SIZE:#x}\n"
        "}\n"
        "SECTIONS {\n"
        + "\n".join(body) + "\n"
        "    .image : {\n" + "\n".join(placed) + "\n    } > image\n"
        "}\n"
    )
    (BUILD / "slus21621.lcf").write_text(lcf)


def link(c, entries):
    objs, seen = [], set()
    for _a, obj, _s in sorted(entries, key=lambda e: e[0]):
        if str(obj) not in seen:
            seen.add(str(obj))
            objs.append(str(obj))
    args = [c["ld_exe"], "-nostdlib", "-nodeadstrip", "-m", "func_00100008",
            "-o", str(BUILD / "slus21621.elf"), str(BUILD / "slus21621.lcf"), *objs]
    response = BUILD / "slus21621.rsp"
    response.write_text(subprocess.list2cmdline(args[1:]), encoding="utf-8")
    sh([args[0], f"@{response}"])



def linked_function_records(cobjs, windows):
    """Return unique C-owned functions at authoritative window starts.

    ``scan_markers`` normally provides integer addresses, but progress-verifier
    rows encode them as hexadecimal strings. Normalize either representation
    before comparing against the integer window map loaded for this build.
    """
    authoritative_addresses = set(windows)
    by_address = {}
    for obj in cobjs:
        source = obj["src"].relative_to(REPO).as_posix()
        for func in obj["funcs"]:
            if func.get("asm"):
                continue  # linked from INCLUDE_ASM retail assembly: no C of ours in the image
            marker_address = func["addr"]
            try:
                address = (int(marker_address, 16)
                           if isinstance(marker_address, str) else int(marker_address))
            except (TypeError, ValueError):
                sys.exit(
                    f"build: invalid marker address {marker_address!r} "
                    f"for {func['name']} in {source}"
                )
            if address not in authoritative_addresses:
                sys.exit(
                    f"build: marker address {address:#010x} for {func['name']} "
                    f"in {source} is not an authoritative function window"
                )
            record = (func["name"], source)
            previous = by_address.get(address)
            if previous is not None and previous != record:
                sys.exit(
                    f"build: conflicting markers at {address:#010x}: "
                    f"{previous[0]} in {previous[1]} vs {record[0]} in {record[1]}"
                )
            by_address[address] = record
    return [
        {"address": f"{address:08x}", "name": name, "file": source}
        for address, (name, source) in sorted(by_address.items())
    ]


def write_progress_report(path, image_sha1, retail_sha1, function_total, cobjs, linked_functions, plan_sha1=None):
    """Atomically publish successful real-C linkage information.

    `linked_functions` holds only functions whose C is in the linked image: a function
    that links from its INCLUDE_ASM fallback is retail assembly and does not count.
    `linked_tu_count` is therefore the number of units contributing such a function;
    `linked_object_count` also counts a linked unit whose functions are all fallbacks,
    `asm_fallback_function_count` is how many functions of linked units come from retail's bytes
    (NONMATCHING, STUB or demoted) and `demoted_function_count` how many of those were matched
    functions the link checks (tu_eligibility) found a fault in. `plan_sha1` is the hash of the build plan the report
    was made from: tools/progress.py refuses a report whose plan has changed since (the image hash cannot tell, the
    image being retail's whatever the sources are)."""
    import tempfile

    path = Path(path)
    asm_fallback = sum(1 for o in cobjs for f in o["funcs"] if f.get("asm"))
    demoted = sum(1 for o in cobjs for f in o["funcs"] if f.get("demoted"))
    report = {
        "schema_version": 1,
        "build_succeeded": True,
        "image_sha1": image_sha1,
        "retail_sha1": retail_sha1,
        "function_total": function_total,
        "linked_tu_count": len({row["file"] for row in linked_functions}),
        "linked_object_count": len(cobjs),
        "linked_function_count": len(linked_functions),
        "asm_fallback_function_count": asm_fallback,
        "demoted_function_count": demoted,
        "linked_functions": linked_functions,
    }
    if plan_sha1 is not None:
        report["plan_sha1"] = plan_sha1
    path.parent.mkdir(parents=True, exist_ok=True)
    temp_path = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", dir=path.parent,
            prefix=f".{path.name}.", suffix=".tmp", delete=False,
        ) as temp:
            temp_path = Path(temp.name)
            json.dump(report, temp, indent=2, sort_keys=True)
            temp.write("\n")
        replace_file(temp_path, path)
    except Exception:
        if temp_path is not None:
            temp_path.unlink(missing_ok=True)
        raise

def build_matching_elf(c, n_cobj, detail=""):
    be = (BUILD / "slus21621.elf").read_bytes()
    img = IMAGE.read_bytes()
    phoff = struct.unpack_from("<I", be, 0x1c)[0]
    payload = None
    for i in range(struct.unpack_from("<H", be, 0x2c)[0]):
        t, off, va, pa, fsz, msz = struct.unpack_from("<IIIIII", be, phoff + i * 0x20)
        if t == 1 and va == VRAM:
            payload = be[off:off + fsz]
            break
    if payload is None:
        print("build: no loadable segment in linked output")
        return 1
    print(f"C objects linked from source: {n_cobj}{detail}")
    image_sha1 = hashlib.sha1(payload).hexdigest()
    img_ok = payload == img
    print(f"loadable image sha1: {image_sha1}  {'OK' if img_ok else 'MISMATCH'}")
    if not img_ok:
        # report first divergence to aid debugging
        for i in range(min(len(payload), len(img))):
            if payload[i] != img[i]:
                print(f"  first diff at vram {VRAM + i:#x} (payload {payload[i:i+4].hex()} "
                      f"vs retail {img[i:i+4].hex()})")
                break
    retail = Path(c["retail_elf"]).read_bytes()
    rphoff = struct.unpack_from("<I", retail, 0x1c)[0]
    roff = None
    for i in range(struct.unpack_from("<H", retail, 0x2c)[0]):
        t, off, va, pa, fsz, msz = struct.unpack_from("<IIIIII", retail, rphoff + i * 0x20)
        if t == 1 and va == VRAM:
            roff = off
            break
    final = retail[:roff] + payload + retail[roff + len(payload):]
    (BUILD / "SLUS_216.21").write_bytes(final)
    got = hashlib.sha1(final).hexdigest()
    whole_ok = got == RETAIL_SHA1
    print(f"SLUS_216.21 sha1:    {got}  {'OK' if whole_ok else 'MISMATCH'}")
    return 0 if (img_ok and whole_ok) else 1


AS_TOOL = None
OBJCOPY_TOOL = None
CACHE_TOOL_VERSIONS = {}


def init_tools():
    """Locate the GNU assembler/objcopy and fingerprint them for the object cache."""
    global AS_TOOL, OBJCOPY_TOOL, CACHE_TOOL_VERSIONS
    if AS_TOOL is not None:
        return
    AS_TOOL = A.find_gnu_tool("mipsel-linux-gnu-as", "P3_AS")
    OBJCOPY_TOOL = A.find_gnu_tool("mipsel-linux-gnu-objcopy", "P3_OBJCOPY")
    CACHE_TOOL_VERSIONS = {
        "assembler": BC.tool_version_identity(AS_TOOL.argv),
        "objcopy": BC.tool_version_identity(OBJCOPY_TOOL.argv),
        "python": {
            "implementation": sys.implementation.name,
            "cache_tag": sys.implementation.cache_tag,
            "version": list(sys.version_info[:3]),
        },
    }


# ---------------------------------------------------------------- build stages
#
# `python configure.py` writes build.ninja; each edge of that graph runs one of
# the stages below (`tools/build.py --stage NAME ...`).  Nothing here is
# ninja-specific, so the same functions serve `python tools/build.py` (which
# simply runs configure.py + ninja), gen_objdiff.py and the tests.

def rel(path):
    """Repo-relative POSIX form of a path (the spelling build.ninja uses)."""
    return Path(path).resolve().relative_to(REPO).as_posix()


def source_path(arg):
    path = Path(arg)
    return (path if path.is_absolute() else REPO / path).resolve()


def link_object_path(src):
    """The object a decompiled TU contributes to the link.  The linker command
    file names objects by basename, so the path is flattened to stay unique."""
    flat = source_path(src).relative_to(REPO / "src").as_posix().replace("/", "_")
    return OBJ / "link" / (flat + ".o")


def publish(path, data):
    """Write data to path unless it already holds exactly that.  Leaving an
    unchanged output untouched is what lets ninja's restat skip its dependents."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    try:
        if path.read_bytes() == data:
            return False
    except OSError:
        pass
    tmp = path.with_name(f".{path.name}.{os.getpid()}.tmp")
    try:
        tmp.write_bytes(data)
        replace_file(tmp, path)
    finally:
        tmp.unlink(missing_ok=True)
    return True


def publish_text(path, text):
    return publish(path, text.encode("utf-8"))


WIBO_ROOT_DRIVE = re.compile(r"^[Zz]:[\\/]")


def wibo_posix_path(path, posix=None):
    r"""A path mwcc printed under wibo, as the Linux path it names.

    wibo maps the Linux root directory to drive Z:, so a header at /home/u/p3/include/x.h comes back as
    `Z:\home\u\p3\include\x.h`. Only that drive form is translated, and only on a POSIX host: on Windows Z: is
    an ordinary drive, and any other path (relative, `C:\...`, `/...`) is returned as it is."""
    if posix is None:
        posix = os.name != "nt"
    if posix and WIBO_ROOT_DRIVE.match(path):
        return "/" + path[3:].replace("\\", "/")
    return path


def parse_make_rule(text, posix=None):
    """Header paths from a `mwcc -make` rule (one backslash-continued path per line).

    mwcc writes native paths and does not escape spaces, so the rule is read
    line by line rather than split on whitespace. Under wibo its absolute paths are on
    drive Z: (wibo_posix_path), which ninja would not find, so every header would look missing."""
    deps, started = [], False
    for line in text.splitlines():
        s = line.strip()
        if not started:
            if s.startswith("#") or ": " not in s:
                continue  # compiler banner / warnings
            started, s = True, s.split(": ", 1)[1].strip()
        s = s.rstrip("\\").strip()
        if s:
            deps.append(wibo_posix_path(s, posix))
    return deps


def unit_dependencies(c, src):
    """Repo-relative files whose change can alter a TU's object: the source plus
    every header it reads.  mwcc's own `-make` output when the unit is compiled
    by mwcc, otherwise a conservative scan of its #include lines."""
    argv = compile_argv(c, src, os.devnull)
    found = None
    if Path(argv[0]).name.lower().startswith("mwcc"):
        query, skip = [], False
        for arg in argv:
            if skip:
                skip = False
            elif arg == "-o":
                skip = True
            else:
                query.append(arg)
        query.insert(query.index("-c"), "-make")
        process = subprocess.run(query, cwd=REPO, stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, text=True)
        if process.returncode == 0:
            found = parse_make_rule(process.stdout)
    if not found:
        found = [str(p) for p in BC.project_dependencies(src, _include_dirs(argv), REPO)]
    deps = []
    for item in [str(src), *found]:
        path = Path(item)
        path = path if path.is_absolute() else REPO / path
        # Lexical first: build/ may be a junction or symlink to another drive, and resolve() would leave the repo.
        try:
            name = Path(os.path.normpath(path.absolute())).relative_to(Path(os.path.normpath(REPO.absolute()))).as_posix()
        except ValueError:
            name = None
            try:
                real = path.resolve()
                # the repo itself, or build/ when it is a junction/symlink to another drive
                for base, prefix in ((REPO.resolve(), ""), ((REPO / "build").resolve(), "build/")):
                    try:
                        name = prefix + real.relative_to(base).as_posix()
                        break
                    except ValueError:
                        pass
            except OSError:
                pass
            if name is None:
                continue  # compiler/system headers live outside the repo
        if name not in deps:
            deps.append(name)
    return deps


def write_depfile(depfile, target, deps):
    """A gcc-style depfile (spaces, # and $ escaped) for ninja's `deps = gcc`."""
    def esc(name):
        return name.replace("\\", "/").replace(" ", "\\ ").replace("#", "\\#").replace("$", "$$")
    publish_text(depfile, f"{esc(target)}: {' '.join(esc(d) for d in deps)}\n")


def stage_compile(argv):
    """Compile one TU with its compiler (compile_argv) into OBJ, plus a depfile.

    The single entry point behind every compile edge: the compiler, its flags and
    any per-unit selection are decided by compile_argv / compile_eligibility."""
    ap = argparse.ArgumentParser(prog="build.py --compile")
    ap.add_argument("src")
    ap.add_argument("obj")
    ap.add_argument("--depfile", help="write a gcc-style depfile here (default: OBJ.d)")
    args = ap.parse_args(argv)
    c = cfg()
    src = source_path(args.src)
    log = []
    obj = compile_eligibility(c, src, BC.ObjectCache(BUILD / "cache" / "c", REPO), log)
    if obj is None:
        sys.stderr.write(log[-1] if log else "")
        sys.exit(f"build: failed to compile {rel(src)}")
    publish(args.obj, obj.data)
    write_depfile(args.depfile or f"{args.obj}.d", Path(args.obj).as_posix(), unit_dependencies(c, src))
    return 0


def stage_c_object(argv):
    """Publish the object the linker takes for one eligible TU (written by its eligibility edge)."""
    ap = argparse.ArgumentParser(prog="build.py --stage c-object")
    ap.add_argument("src")
    ap.add_argument("obj")
    args = ap.parse_args(argv)
    out = Path(args.obj)
    src = source_path(args.src)
    # the eligibility stage made the object that links (see stage_eligibility)
    linked = ELIG / (src.relative_to(REPO / "src").as_posix() + ".linked.o")
    if not linked.is_file():
        sys.exit(f"build: {rel(linked)} is missing; the eligibility edge for {rel(src)} did not run")
    publish(out, linked.read_bytes())
    return 0


def symbol_context():
    """(gp, linker-defined symbols, names a C object may reference)."""
    gp, defs = load_lcf_symbols()
    return gp, defs, set(defs) | load_symbol_names()


def link_shape_object(c, src, markers=None, demote=()):
    """(ObjectFile, "") of the object a unit links as, or (None, reason).  See link_object_bytes."""
    data, _missing = link_object_bytes(c, src, markers, demote)
    out = ELIG / (src.relative_to(REPO / "src").as_posix() + ".link.o")
    publish(out, data)
    return V.ObjectFile(out), ""


def stage_eligibility(argv):
    """Decide whether one compiled candidate TU links as C; write the verdict as JSON."""
    ap = argparse.ArgumentParser(prog="build.py --stage eligibility")
    ap.add_argument("src")
    ap.add_argument("obj")
    ap.add_argument("out")
    args = ap.parse_args(argv)
    c = cfg()
    src = source_path(args.src)
    gp, _defs, resolvable = symbol_context()
    markers = V.scan_markers(src)
    verdict = {"src": rel(src), "eligible": False, "reason": "not a candidate"}
    linked_path = ELIG / (src.relative_to(REPO / "src").as_posix() + ".linked.o")
    # The edge declares the linked object as an output whether or not the unit links: a unit
    # that does not gets an empty placeholder, so ninja sees every output and quiesces.
    linked = b""
    if link_supported(src) and is_candidate(markers):
        # What links is the analysis object with NONMATCHING code replaced by retail's and
        # the code retail does not have removed (link_object_bytes).
        # A function that fails alone is linked from retail's bytes instead (tu_eligibility,
        # demote_out): ask again until nothing new fails.
        retail = V.RetailElf(c["retail_elf"])
        obj, entry, why, demoted = solve_unit(c, src, markers, retail, resolvable, load_windows(), gp)
        if entry is not None:
            # The object that links: its data sections removed, their symbols absolute at the
            # retail addresses found above (tools/elfstrip.py absolutize).  The retail bytes
            # stay where the linker keeps retail's image, so there is nothing to place, nothing
            # to overlap, and no data of the object that has to equal retail's to link.
            bases = {name: base for name, (base, _size) in entry["sections"].items()}
            # a global the unit defines becomes a reference, defined once by the link at its
            # retail address (two units can declare the same retail variable)
            globals_ = ES.global_data_symbols(obj.data, bases)
            linked = ES.absolutize(obj.data, bases, undefine=set(_defs) | set(globals_))
            # A function whose source name is another address's registered name (a marker at
            # 0x4c2200 named RwMatrixMultiply, which is 0x4c2f30) would take that name's place
            # in the link and capture every call the assembly makes to it: link it under its
            # address instead.
            registered = SN.registered()
            conflicts = {f["name"]: f"FUN_{f['addr']:08x}" for f in entry["funcs"]
                         if registered.get(f["name"], f["addr"]) != f["addr"]}
            for name, addr in list(globals_.items()):   # the same for a data symbol
                if registered.get(name, addr) != addr:
                    conflicts[name] = f"DAT_{addr:08x}"
                    globals_[conflicts[name]] = globals_.pop(name)
            if conflicts:
                linked = ES.rename_symbols(linked, conflicts)
            verdict = {
                "src": rel(src), "eligible": True, "reason": "",
                "start": entry["start"], "end": entry["end"], "runs": entry["runs"],
                "funcs": [{"name": f["name"], "addr": f["addr"],
                           # linked from retail's bytes: NONMATCHING, STUB or demoted
                           "asm": bool(f["nonmatching"] or f["stub"] or f["name"] in demoted),
                           **({"demoted": demoted[f["name"]]} if f["name"] in demoted else {})}
                          for f in entry["funcs"]],
                "sections": {},
                "globals": globals_,
                "data": {k: list(v) for k, v in sorted(entry["sections"].items())},
                "notes": entry["notes"],
            }
        else:
            verdict["reason"] = why
    publish(linked_path, linked)
    publish_text(args.out, json.dumps(verdict, indent=1, sort_keys=True) + "\n")
    return 0


def drop_overlapping(cobjs):
    """(kept, dropped) once every unit whose ranges overlap another unit's is removed.

    Each eligible unit claims its code range and the retail addresses of its data
    sections.  Eligibility looks at one unit at a time, so two units can claim the same
    bytes: a source file that really holds two retail translation units declares both
    units' statics, and its `.sbss` then reaches into the next unit's.  The linker places
    objects one after another, so an overlap shifts everything after it.  Both units fall
    back to retail assembly, with the reason in the plan."""
    claims = []
    for i, o in enumerate(cobjs):
        for start, end, section in cobj_runs(o):
            claims.append((start, end, i, section))
        for name, (base, size) in sorted(o["sections"].items()):
            claims.append((base, base + size, i, name))
    claims.sort()
    clash = {}
    for a in range(len(claims)):
        for b in range(a + 1, len(claims)):
            if claims[b][0] >= claims[a][1]:
                break
            if claims[a][2] != claims[b][2]:
                for me, other in ((claims[a], claims[b]), (claims[b], claims[a])):
                    clash.setdefault(me[2], (me[3], rel(cobjs[other[2]]["src"]), other[3]))
    kept = [o for i, o in enumerate(cobjs) if i not in clash]
    dropped = [dict(src=rel(cobjs[i]["src"]),
                    reason=f"{me} overlaps {other}'s {sec}")
               for i, (me, other, sec) in sorted(clash.items())]
    return kept, dropped


def stage_plan(argv):
    """Gather the per-TU verdicts into build/plan.json: the linked C objects, the
    functions they own, and the chunks the remaining asm/data is cut into."""
    ap = argparse.ArgumentParser(prog="build.py --stage plan", fromfile_prefix_chars="@")
    ap.add_argument("out")
    ap.add_argument("verdicts", nargs="*")
    args = ap.parse_args(argv)
    verdicts = [json.loads(Path(p).read_text(encoding="utf-8")) for p in args.verdicts]
    cobjs = []
    for v in sorted(verdicts, key=lambda v: v["src"]):
        if v["eligible"]:
            cobjs.append(dict(src=REPO / v["src"], start=v["start"], end=v["end"], funcs=v["funcs"],
                              runs=v.get("runs", []),
                              sections={k: tuple(s) for k, s in v["sections"].items()},
                              globals=v.get("globals", {})))
    cobjs.sort(key=lambda o: o["start"])
    cobjs, dropped = drop_overlapping(cobjs)
    for d in dropped:
        sys.stderr.write(f"plan: {d['src']} stays on retail assembly: {d['reason']}\n")
    windows = load_windows()
    linked = linked_function_records(cobjs, windows)
    plan = {
        "schema": 1,
        "dropped": dropped,
        "function_total": len(windows),
        "units": sorted(v["src"] for v in verdicts),
        "cobjs": [dict(src=rel(o["src"]), start=o["start"], end=o["end"], funcs=o["funcs"],
                       runs=o.get("runs", []),
                       sections={k: list(s) for k, s in sorted(o["sections"].items())},
                       globals=o.get("globals", {}),
                       obj=link_object_path(o["src"]).relative_to(REPO).as_posix())
                  for o in cobjs],
        "linked_functions": linked,
        "chunks": plan_chunks(cobjs),
    }
    publish_text(args.out, json.dumps(plan, indent=1, sort_keys=True) + "\n")
    return 0


def load_plan(path=PLAN):
    try:
        return json.loads(Path(path).read_text(encoding="utf-8"))
    except OSError:
        sys.exit(f"build: {path} is missing; run `python configure.py` and `ninja`")


def stage_carve(argv):
    """Write the carved asm and data chunk sources the plan lists (build/asm/*.s)."""
    ap = argparse.ArgumentParser(prog="build.py --stage carve")
    ap.add_argument("plan", nargs="?", default=str(PLAN))
    args = ap.parse_args(argv)
    plan = load_plan(args.plan)
    cobjs = [dict(o, sections={k: tuple(v) for k, v in o["sections"].items()}) for o in plan["cobjs"]]
    prefix = GEN_ASM.relative_to(REPO).as_posix() + "/"
    wanted = [ch for ch in plan["chunks"] if ch["src"].startswith(prefix)]
    for name, kind, lo, hi in SEGMENTS:
        mine = [ch for ch in wanted if ch["segment"] == name]
        if not mine:
            continue
        if kind == "code":
            preamble, bodies = carve_code(name, lo, hi, cobjs)
            for ch in mine:
                publish_text(REPO / ch["src"], "".join(preamble) + "".join(bodies[ch["index"]]))
        else:
            for ch in mine:
                publish_text(REPO / ch["src"], data_chunk_text(name, ch["start"], ch["end"]))
    return 0


def stage_asm(argv):
    """Assemble one chunk source (the descriptor travels on the command line, so an
    edge reruns only when its own chunk changes)."""
    ap = argparse.ArgumentParser(prog="build.py --stage asm")
    ap.add_argument("src")
    ap.add_argument("obj")
    ap.add_argument("--kind", choices=("code", "data"), required=True)
    ap.add_argument("--first", type=lambda s: int(s, 0), required=True)
    ap.add_argument("--section", required=True)
    args = ap.parse_args(argv)
    init_tools()
    chunk = dict(name=Path(args.obj).stem, kind=args.kind, first=args.first, section=args.section)
    assemble_chunk(chunk, source_path(args.src), args.obj)
    return 0


def plan_entries(plan):
    """(address, object, section) for everything the linker places, as the plan says."""
    entries = []
    for o in plan["cobjs"]:
        obj = REPO / o["obj"]
        for start, _end, section in cobj_runs(o):
            entries.append((start, obj, section))
        for sname, (base, _size) in o["sections"].items():
            entries.append((base, obj, sname))
    for ch in plan["chunks"]:
        entries.append((ch["first"], chunk_object_path(ch), ch["section"]))
    return entries


def link_symbols(plan):
    """_gp and the symbols the linker command file defines.

    Splat asm references carved functions by their symbol_addrs names; when a C
    object exports a canonical name instead, the splat name is defined as an
    absolute address (the C object is placed byte-exact at retail)."""
    gp, defs = load_lcf_symbols()
    ranges = [(start, end) for o in plan["cobjs"] for start, end, _section in cobj_runs(o)]
    if ranges:
        exported = set()
        undefined = set()
        for o in plan["cobjs"]:
            obj = V.ObjectFile(REPO / o["obj"])
            exported |= {s["name"] for s in obj.symbols if s["name"] and s.get("shndx", 0) != 0}
            undefined |= {s["name"] for s in obj.symbols if s["name"] and s.get("shndx", 0) == 0}
        for nm, addr in load_symbol_addr_map().items():
            if nm in exported or nm in defs:
                continue
            if any(s <= addr < e for s, e in ranges):
                defs[nm] = addr
        # Names a C object references that no object defines: the retail address they
        # stand for (name_address), defined absolute.  Skipped when an asm chunk defines
        # the name (splat's own labels), since two definitions would clash.
        asm_defined = set()
        for ch in plan["chunks"]:
            if ch["kind"] == "code":
                chunk = chunk_object_path(ch)
                if chunk.is_file():
                    chunk_syms = V.ObjectFile(chunk).symbols
                    asm_defined |= {s["name"] for s in chunk_syms
                                    if s["name"] and s.get("shndx", 0) != 0}
                    # a call from the assembly into a function a C object now holds goes by
                    # splat's name for it (func_003C5170), which nothing defines any more
                    undefined |= {s["name"] for s in chunk_syms
                                  if s["name"] and s.get("shndx", 0) == 0 and not s["name"].startswith(".")}
        for o in plan["cobjs"]:
            for nm, addr in o.get("globals", {}).items():
                if defs.setdefault(nm, addr) != addr:
                    sys.stderr.write(f"link: {nm} is at {addr:#x} in {o['src']} but {defs[nm]:#x} elsewhere\n")
        for nm in sorted(undefined - exported - asm_defined - set(defs)):
            addr = name_address(nm)
            if addr is not None:
                defs[nm] = addr
    return gp, defs


def stage_link(argv):
    """Write the linker command file and link every object with mwldps2."""
    ap = argparse.ArgumentParser(prog="build.py --stage link")
    ap.add_argument("plan", nargs="?", default=str(PLAN))
    args = ap.parse_args(argv)
    c = cfg()
    plan = load_plan(args.plan)
    entries = plan_entries(plan)
    gp, defs = link_symbols(plan)
    write_lcf(entries, gp, defs)
    link(c, entries)
    return 0


def stage_splice(argv):
    """Splice the linked loadable image into the retail ELF wrapper.

    Mismatch details are printed, but the verdict belongs to the checksum edge."""
    ap = argparse.ArgumentParser(prog="build.py --stage splice")
    ap.add_argument("plan", nargs="?", default=str(PLAN))
    args = ap.parse_args(argv)
    plan = load_plan(args.plan)
    n_asm = sum(1 for o in plan["cobjs"] for f in o["funcs"] if f.get("asm"))
    n_demoted = sum(1 for o in plan["cobjs"] for f in o["funcs"] if f.get("demoted"))
    detail = (f" ({len(plan['linked_functions'])} functions from C, {n_asm} from retail bytes"
              f" [NONMATCHING or STUB; {n_demoted} of them demoted by the link checks])")
    build_matching_elf(cfg(), len(plan["cobjs"]), detail)
    return 0


def stage_checksum(argv):
    """`sha1sum -c` for hosts without sha1sum: silent when every file matches,
    `<file>: FAILED` (and exit 1) when one does not."""
    ap = argparse.ArgumentParser(prog="build.py --stage checksum")
    ap.add_argument("manifest")
    ap.add_argument("stamp", nargs="?")
    args = ap.parse_args(argv)
    failed = 0
    for line in Path(args.manifest).read_text(encoding="utf-8").splitlines():
        m = re.match(r"([0-9A-Fa-f]{40}) [ *](.+)$", line.strip())
        if not m:
            continue
        want, name = m.group(1).lower(), m.group(2)
        try:
            got = hashlib.sha1((REPO / name).read_bytes()).hexdigest()
        except OSError:
            print(f"{name}: FAILED open or read")
            failed += 1
            continue
        if got != want:
            print(f"{name}: FAILED")
            print(f"  expected {want}\n  got      {got}")
            failed += 1
    if failed:
        print(f"build: {failed} computed checksum did NOT match "
              f"(see docs/building.md, Checksum troubleshooting)", file=sys.stderr)
        return 1
    if args.stamp:  # a plain write: ninja compares the stamp's mtime with the checked file
        Path(args.stamp).parent.mkdir(parents=True, exist_ok=True)
        Path(args.stamp).write_bytes(b"ok\n")
    return 0


def stage_progress_report(argv):
    """Write the linked-functions report (tools/progress.py --linked-report)."""
    ap = argparse.ArgumentParser(prog="build.py --stage progress-report")
    ap.add_argument("out")
    ap.add_argument("plan", nargs="?", default=str(PLAN))
    args = ap.parse_args(argv)
    plan = load_plan(args.plan)
    write_progress_report(
        args.out,
        hashlib.sha1(IMAGE.read_bytes()).hexdigest(),
        hashlib.sha1((BUILD / "SLUS_216.21").read_bytes()).hexdigest(),
        plan["function_total"], plan["cobjs"], plan["linked_functions"],
        plan_sha1=hashlib.sha1(Path(args.plan).read_bytes()).hexdigest(),
    )
    return 0


def stage_extract(argv):
    """Extract image.bin (the loadable PT_LOAD payload) from the retail ELF."""
    c = cfg()
    if not c.get("retail_elf"):
        sys.exit("build: set retail_elf in tools/verify_config.local.json or P3_RETAIL_ELF")
    extract_image(c)
    print("wrote image.bin")
    return 0


STAGES = {
    "compile": stage_compile, "c-object": stage_c_object, "eligibility": stage_eligibility,
    "plan": stage_plan, "carve": stage_carve, "asm": stage_asm, "link": stage_link,
    "splice": stage_splice, "checksum": stage_checksum, "progress-report": stage_progress_report,
    "extract": stage_extract,
}


def run_ninja(progress_report=None):
    """`python tools/build.py`: regenerate build.ninja, run ninja, print the verdict."""
    import shutil
    ninja = shutil.which("ninja")
    if ninja is None:
        sys.exit("build: ninja not found (pip install ninja, or install your distribution's ninja)")
    for command in ([sys.executable, str(REPO / "configure.py")], [ninja]):
        status = subprocess.run(command, cwd=REPO).returncode
        if status:
            return status
    plan = load_plan()
    payload_sha1 = hashlib.sha1(IMAGE.read_bytes()).hexdigest()
    print(f"C objects linked from source: {len(plan['cobjs'])}")
    print(f"loadable image sha1: {payload_sha1}")
    print(f"SLUS_216.21 sha1:    {hashlib.sha1((BUILD / 'SLUS_216.21').read_bytes()).hexdigest()}")
    if progress_report is not None:
        stage_progress_report([str(progress_report)])
    return 0


def main():
    argv = sys.argv[1:]
    if argv and argv[0] == "--compile":
        argv = ["--stage", "compile", *argv[1:]]
    if argv[:1] == ["--stage"]:
        if len(argv) < 2 or argv[1] not in STAGES:
            sys.exit(f"build: --stage NAME, one of {', '.join(STAGES)}")
        sys.exit(STAGES[argv[1]](argv[2:]) or 0)
    parser = argparse.ArgumentParser(
        description="Build build/SLUS_216.21 (python configure.py, then ninja).")
    parser.add_argument("--progress-report", type=Path, metavar="PATH",
                        help="also write the linked-functions report for tools/progress.py")
    parser.add_argument("--setup-only", action="store_true", help="only extract image.bin")
    args = parser.parse_args(argv)
    if args.setup_only:
        sys.exit(stage_extract([]))
    sys.exit(run_ninja(args.progress_report))


if __name__ == "__main__":
    main()
