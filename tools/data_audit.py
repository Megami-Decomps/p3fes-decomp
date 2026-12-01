#!/usr/bin/env python3
"""The initialised tables the C defines equal retail's bytes.

`tools/data_define.py` writes a retail table as a `static` of its unit, with the address in a trailing comment:

    static const FclShopListEntry sFclShopWeaponJourneyRegularStockRow1Entries[7] = // 006a99d0
    static const RwV3d sFclShopStart = { 0.0f, 60.0f, -100.0f }; // 0067f5b8

`verify.py` compares what a MATCH function reads of such an object by relocation and the literal audit compares the strings and
floats it reads, but neither looks into a table that is only reached through another table (a list entry array behind a stock
row behind the shop entry). This audit does: for every `static` definition of src/ whose trailing comment names a retail
address, it takes the object as the compiler laid it out (the unit's object file under build/obj, so run `ninja` first),
resolves each relocated word to the retail address of its target (another audited static, a registered name, an address-spelled
name) and compares the bytes with the retail image at that address. A table whose bytes differ, whose size is not the retail
extent the comment implies, or whose pointers cannot be resolved is reported.

    python tools/data_audit.py            # report
    python tools/data_audit.py --gate     # exit 1 on a mismatch
    python tools/data_audit.py FILE.c ... # these files' tables only

Zero-initialised objects (no initialiser) and objects of a unit without an object file are skipped and counted.

The dead-static, dead-extern and dead-function gates (`--dead`, part of `--gate` for the whole tree) fails a first-party file `static` that nothing in its translation
unit names and whose comment gives no retail address: it occupies no retail bytes (the link drops it), so it is a leftover copy or a
placeholder. A dead static that stands for a retail table keeps its address comment (`// 005d53a0`) and is audited like any other.
An `extern` object a .c declares and nothing in its unit mentions again fails the same way.
So does a `static` function (or prototype) of a .c that nothing in its unit calls and whose doc block above carries no retail marker.
"""
from __future__ import annotations

import argparse
import re
import struct
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "tools"))
BASE = 0x100000
R_MIPS_32 = 2
DEFINITION = re.compile(r"(?m)^static [^\n;=(]*?\b(\w+)(?:\[[^\]\n]*\])*[ \t]*=[^\n]*?//[ \t]*(?:0x)?([0-9a-fA-F]{8})[ \t]*$")
DEFINITION_ONE_LINE = re.compile(r"(?m)^static [^\n;=(]*?\b(\w+)(?:\[[^\]\n]*\])*[ \t]*=[^\n]*;[ \t]*//[ \t]*(?:0x)?([0-9a-fA-F]{8})[ \t]*$")


TRAILING_BLOCK_COMMENT = re.compile(r"(?m)^(static[^\n]*;)[ \t]*/[*](.*?)[*]/[ \t]*$")


def line_comments(text):
    """`static char s[4] = "%d"; /* 007CD7C8 */` -> `... // 007CD7C8`: the scans read a trailing comment in one form."""
    return TRAILING_BLOCK_COMMENT.sub(lambda m: m.group(1) + " //" + m.group(2), text)


def definitions(path: Path) -> list[tuple[str, int]]:
    text = line_comments(path.read_bytes().decode("latin-1").replace("\r\n", "\n"))
    found = {}
    for pattern in (DEFINITION, DEFINITION_ONE_LINE):
        for m in pattern.finditer(text):
            found[m.group(1)] = int(m.group(2), 16)
    return sorted(found.items())


def audit(files=None, out=sys.stdout):
    import srcunits as SU
    import symnames as SN
    import verify as V

    image = (REPO / "image.bin").read_bytes()
    SN.reset() if hasattr(SN, "reset") else None
    by_unit: dict[Path, list[tuple[Path, str, int]]] = {}
    for path in (files or SU.all_sources()):
        path = Path(path).resolve()
        for name, addr in definitions(path):
            by_unit.setdefault(SU.unit_of(path), []).append((path, name, addr))
    checked = skipped = problems = 0
    for unit, defs in sorted(by_unit.items()):
        obj_path = REPO / "build" / "obj" / (SU.rel(unit) + ".o")
        if not obj_path.is_file():
            skipped += len(defs)
            continue
        obj = V.ObjectFile(str(obj_path))
        addr_of = {name: addr for _p, name, addr in defs}
        by_pos = {}
        for s in obj.symbols:
            if s["name"] in addr_of and s["shndx"] not in (0, 0xFFF1):
                by_pos[(s["shndx"], s["value"])] = s["name"]
        for path, name, addr in defs:
            syms = [s for s in obj.symbols if s["name"] == name and s["shndx"] not in (0, 0xFFF1) and s["size"]]
            if not syms:
                skipped += 1
                continue
            sym = syms[0]
            sec = obj.sh[sym["shndx"]]
            if sec["type"] == 8:                     # NOBITS: no initialiser
                skipped += 1
                continue
            body = bytearray(obj.data[sec["offset"] + sym["value"]: sec["offset"] + sym["value"] + sym["size"]])
            retail = image[addr - BASE: addr - BASE + sym["size"]]
            rel_path = SU.rel(path)
            ok = True
            for rel in obj.section_reloc_records(sec["idx"]):
                off = rel["offset"] - sym["value"]
                if not 0 <= off < sym["size"]:
                    continue
                target = rel["symbol_record"]
                tname = target.get("name", "")
                addend = struct.unpack_from("<I", body, off)[0]
                if rel["r_type"] != R_MIPS_32:
                    out.write(f"{rel_path}: {name}: relocation {rel['type']} at +{off:#x}\n")
                    ok = False
                    continue
                if tname in addr_of:
                    value = addr_of[tname] + addend
                elif target.get("sym_type") == 3 and (target.get("shndx"), addend) in by_pos:     # a section symbol + offset
                    value = addr_of[by_pos[(target.get("shndx"), addend)]]
                elif tname.startswith("@") and target.get("shndx") not in (0, 0xFFF1, None):
                    # a string literal the compiler pooled: its text must be the text retail's word points at
                    tsec = obj.sh[target["shndx"]]
                    start = tsec["offset"] + target["value"] + addend
                    end = obj.data.index(bytes(1), start)
                    text = obj.data[start:end]
                    pointer = struct.unpack_from("<I", retail, off)[0]
                    there = image[pointer - BASE:pointer - BASE + len(text) + 1]
                    if there != text + bytes(1):
                        out.write(f"{rel_path}: {name}: the string at +{off:#x} is {text!r}, retail's is {there!r}"+chr(10))
                        ok = False
                        continue
                    value = pointer
                else:
                    known = SN.name_address(tname) if tname else None
                    if known is None:
                        out.write(f"{rel_path}: {name}: cannot resolve `{tname}` at +{off:#x}\n")
                        ok = False
                        continue
                    value = known + addend
                struct.pack_into("<I", body, off, value & 0xFFFFFFFF)
            checked += 1
            if ok and bytes(body) != retail:
                first = next(i for i in range(min(len(body), len(retail))) if body[i] != retail[i])
                out.write(f"{rel_path}: {name} @{addr:08x}: {sym['size']} bytes differ from retail, first at +{first:#x}\n")
                ok = False
            if not ok:
                problems += 1
    out.write(f"data audit: {checked} table(s) compared with retail, {problems} problem(s), {skipped} skipped\n")
    return problems


# ---------------------------------------------------------------- statics nothing reads

# A file-scope `static` that nothing in its translation unit (the unit, the `.c` parts it includes and the headers they include)
# names is dead C. The linker drops an object no kept code refers to (tools/elfstrip.py), so it occupies no retail bytes: it is
# either a leftover copy of an object another file owns (`h_permixefc.c` carried `sHolidays` and `daysMoonPhases` for
# `datCalendar.c`; `h_sndcom.c` and three siblings carried SFD queue state they never touch), a Ghidra temporary (`_fStack_50`),
# or a placeholder for retail data nobody located. The one dead static that stays is one that names the retail address it stands
# for in its trailing comment (`// 005d53a0`): that is a table the C defines, and the audit above compares it with retail's bytes.
# Everything else is deleted.
THIRD_PARTY_DEAD = ("src/rw/", "src/cri/", "src/sce/", "src/lib/", "src/libc_core.c", "src/crt0.c", "src/libcdvd.c",
                    "src/_divdi3.c", "src/_moddi3.c")
BACKSLASH = chr(92)


def _without_comments(text):
    text = re.sub(r"/[*].*?[*]/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def dead_statics(root=REPO):
    """-> [(file, line, name)] of the first-party file statics no code of their unit names and whose comment gives no retail address."""
    import name_dupes as D

    root = Path(root)
    texts = {}
    for path in sorted((root / "src").rglob("*.c")):
        rel = path.relative_to(root).as_posix()
        if not rel.startswith(THIRD_PARTY_DEAD):
            texts[rel] = line_comments(path.read_bytes().decode("latin-1").replace("\r\n", "\n"))
    unit_of = {rel: rel for rel in texts}
    for rel, text in texts.items():
        for m in D.PART_INCLUDE.finditer(text):
            tail = m.group(1).replace(BACKSLASH, "/").split("../")[-1].lstrip("/")
            part = next((other for other in texts if other == tail or other.endswith("/" + tail)), None)
            if part and part != rel:
                unit_of[part] = rel
    units = {}
    for rel in texts:
        units.setdefault(unit_of[rel], []).append(rel)
    found = []
    for unit, files in sorted(units.items()):
        code = "\n".join(_without_comments(texts[f]) for f in files)
        for f in files:
            for m in re.finditer(r'(?m)^[ \t]*#[ \t]*include[ \t]+"([^"]+[.]h)"', texts[f]):
                for base in (root / "include", root / "src"):
                    if (base / m.group(1)).is_file():
                        code += "\n" + _without_comments((base / m.group(1)).read_bytes().decode("latin-1"))
                        break
        for f in files:
            for m in D.STATIC_ANY.finditer(texts[f]):
                names = [m.group(2)]
                if "," in m.group(1):                         # static u8 a, b, c;
                    names += [piece.split()[-1].lstrip("*") for piece in m.group(1).split(",") if piece.split()]
                first_line = m.group(0).split(chr(10))[0]       # `static const T sTable[] = // 005d53a0` opens a multi-line table
                if D.comment_addresses(m.group(4) or "") or D.comment_addresses(first_line.partition("//")[2]):
                    continue                                  # it names its retail address: a table, audited above
                for name in dict.fromkeys(names):
                    if len(re.findall(r"\b%s\b" % re.escape(name), code)) <= 1:
                        found.append((f, texts[f].count("\n", 0, m.start()) + 1, name))
    return found


def print_dead_statics(found, out=sys.stdout):
    for f, line, name in found:
        out.write(f"{f}:{line}: static `{name}` is read by nothing in its unit and names no retail address\n")
    out.write(f"dead-static gate: {len(found)} file static(s) nothing reads and no retail address names\n")


# ---------------------------------------------------------------- externs nothing reads

# The same rule for an `extern` object a .c file declares: if no code of its translation unit (the unit, its parts, the headers they
# include) names the object again, the line says nothing. Ghidra left hundreds (`extern u32 DAT_007ce5d8;`, `extern u8 pcRam006971bc;`,
# a task-name string a sibling file owns), and a named object that is only declared is a role nobody has shown a reader for. Delete it;
# tools/dead_decls.py does the same for the placeholder spellings and checks the link. A name a header also declares is the
# extern-twin check's (tools/name_dupes.py --externs), not this one.
def dead_externs(root=REPO):
    """-> [(file, line, name)] of the extern data objects a .c declares and nothing in its unit mentions again."""
    import name_dupes as D

    root = Path(root)
    texts, units = D.translation_units(root)
    found = []
    for unit, files in sorted(units.items()):
        blank = {f: D._blank_comments(texts[f]) for f in files}
        code = "\n".join(blank.values())
        headers = "\n".join(D._blank_comments(t) for t in D._header_closure(root, texts, files).values())
        for f in files:
            for m in D.EXTERN_DECL.finditer(blank[f]):
                name = m.group(2)
                if len(re.findall(r"\b%s\b" % re.escape(name), code)) <= 1 and not re.search(r"\b%s\b" % re.escape(name), headers):
                    found.append((f, texts[f].count("\n", 0, m.start()) + 1, name))
    return found


def print_dead_externs(found, out=sys.stdout):
    for f, line, name in found:
        out.write(f"{f}:{line}: extern `{name}` is declared and read by nothing in its unit\n")
    out.write(f"dead-extern gate: {len(found)} extern object(s) nothing in their unit reads\n")


# ---------------------------------------------------------------- static functions nothing calls

# The function-level rule. A `static` function (or a `static` prototype) of a .c file that nothing in its unit calls or mentions again,
# and whose doc block above carries no retail marker or address (`// FUN_001928D0`, `0x001d4290`), is a leftover helper or a
# prototype of a function another file owns (`static u32 func_002bdfb0(int);` in six Battle files). mwcc emits it, the link
# drops it (tools/elfstrip.py): it is no retail function. A static that carries a retail marker is a verified function and stays.
# `static inline` helpers in headers are not looked at.
STATIC_FN_HEAD = re.compile(r"(?m)^static[ \t]+(?:inline[ \t]+)?[A-Za-z_][^\n;=(){}]*?\b(\w+)[ \t]*\(")
RETAIL_MENTION = re.compile(r"(?<![0-9A-Za-z_])(?:FUN|func)_[0-9A-Fa-f]{8}|(?<![0-9A-Za-z_])(?:0x)?[0-9a-fA-F]{8}(?![0-9A-Za-z_])")


def dead_functions(root=REPO):
    """-> [(file, line, name)] of the .c static functions/prototypes nothing in their unit mentions again, without a retail mention above."""
    import name_dupes as D

    root = Path(root)
    texts, units = D.translation_units(root)
    found = []
    for unit, files in sorted(units.items()):
        blank = {f: D._blank_comments(texts[f]) for f in files}
        code = "\n".join(blank.values())
        headers = "\n".join(D._blank_comments(t) for t in D._header_closure(root, texts, files).values())
        for f in files:
            seen = set()
            for m in STATIC_FN_HEAD.finditer(blank[f]):
                name = m.group(1)
                if name in seen or name == "__attribute__":
                    continue
                seen.add(name)
                declared = len(re.findall(r"(?m)^static[^\n;=]*\b%s[ \t]*\(" % re.escape(name), code))
                mentions = len(re.findall(r"\b%s\b" % re.escape(name), code)) + len(re.findall(r"\b%s\b" % re.escape(name), headers))
                if mentions > declared:
                    continue
                # a retail marker or address in the comment block above means a retail function
                text = texts[f]
                pos = text.rfind("\n", 0, m.start()) + 1
                retail = False
                for _ in range(12):
                    prev = text.rfind("\n", 0, pos - 1) + 1
                    line = text[prev:pos].strip()
                    if line.startswith(("//", "/*", "*", "#pragma")) or line.endswith("*/"):
                        retail = retail or bool(RETAIL_MENTION.search(line))
                        pos = prev
                    else:
                        break
                if not retail:
                    found.append((f, text.count("\n", 0, m.start()) + 1, name))
    return found


def print_dead_functions(found, out=sys.stdout):
    for f, line, name in found:
        out.write(f"{f}:{line}: static function `{name}` is called by nothing in its unit and carries no retail marker\n")
    out.write(f"dead-function gate: {len(found)} static function(s) nothing in their unit calls\n")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("files", nargs="*")
    ap.add_argument("--gate", action="store_true", help="exit 1 on a mismatch or a dead static")
    ap.add_argument("--dead", action="store_true", help="list only the file statics nothing reads")
    args = ap.parse_args(argv)
    if args.dead:
        found = dead_statics()
        print_dead_statics(found)
        found_ext = dead_externs()
        print_dead_externs(found_ext)
        found_fn = dead_functions()
        print_dead_functions(found_fn)
        return 1 if (args.gate and (found or found_ext or found_fn)) else 0
    problems = audit([Path(f) for f in args.files] or None)
    if not args.files:
        found = dead_statics()
        print_dead_statics(found)
        found_ext = dead_externs()
        print_dead_externs(found_ext)
        found_fn = dead_functions()
        print_dead_functions(found_fn)
        problems += len(found) + len(found_ext) + len(found_fn)
    return 1 if (args.gate and problems) else 0


if __name__ == "__main__":
    sys.exit(main())
