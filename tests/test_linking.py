"""Tests for linking NONMATCHING functions from retail assembly (docs/linking.md)."""
from __future__ import annotations

import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "tools"))
import build  # noqa: E402
import guard_nonmatching as guard  # noqa: E402
import verify  # noqa: E402

GUARDED = """\
#include "a.h"
#include "include_asm.h"

// FUN_00100000
int matched(int x)
{
    return x + 1;
}

// FUN_00100010 NONMATCHING
#ifdef NON_MATCHING
static int partial(int x, int y)
{
    return x * y;
}
#else
int partial(int x, int y);
INCLUDE_ASM("tests/unit", partial);
#endif
"""

PLAIN = """\
#include "a.h"

// FUN_00100000
int matched(int x)
{
    return x + 1;
}

// FUN_00100010 NONMATCHING
static int partial(int x, int y)
{
    return x * y;
}
"""


def scan(source: str):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "unit.c"
        path.write_text(source, encoding="utf-8")
        return verify.scan_markers(path)


class MarkerTests(unittest.TestCase):
    def test_guarded_function_reports_its_include_asm_folder(self) -> None:
        markers = {m["name"]: m for m in scan(GUARDED)}
        self.assertIsNone(markers["matched"]["asm"])
        self.assertEqual(markers["partial"]["asm"], "tests/unit")
        self.assertTrue(markers["partial"]["nonmatching"])

    def test_include_asm_inside_a_comment_does_not_count(self) -> None:
        markers = scan('// FUN_00100000 NONMATCHING\n/* INCLUDE_ASM("x", f); */\nint f(void)\n{\n    return 0;\n}\n')
        self.assertIsNone(markers[0]["asm"])

    def test_unguarded_nonmatching_unit_is_a_candidate_too(self) -> None:
        # the linked object takes a NONMATCHING function's code from retail; no guard is needed
        self.assertTrue(build.is_candidate(scan(PLAIN)))

    def test_guarded_nonmatching_unit_is_a_candidate(self) -> None:
        markers = scan(GUARDED)
        self.assertTrue(build.is_candidate(markers))
        self.assertTrue(build.unit_has_asm(markers))

    def test_stub_is_a_candidate(self) -> None:
        markers = [dict(name="f", stub=True, nonmatching=False, asm=None, addr=0x100000)]
        self.assertTrue(build.is_candidate(markers))


class GuardToolTests(unittest.TestCase):
    def run_tool(self, function, source: str) -> tuple[str, list[str]]:
        with tempfile.TemporaryDirectory(dir=REPO / "build") as directory:
            path = Path(directory) / "unit.c"
            path.write_bytes(source.encode("utf-8"))
            done = function(path, apply=True)
            return path.read_bytes().decode("utf-8"), done

    def setUp(self) -> None:
        (REPO / "build").mkdir(exist_ok=True)
        # unit_folder() needs a path under src/; a scratch file only exercises the wrapping
        self._folder = guard.unit_folder
        guard.unit_folder = lambda src: "tests/unit"

    def tearDown(self) -> None:
        guard.unit_folder = self._folder

    def test_guard_wraps_the_body_and_declares_a_non_static_prototype(self) -> None:
        text, done = self.run_tool(guard.guard, PLAIN)
        self.assertEqual(done, ["partial"])
        self.assertEqual(text, GUARDED)

    def test_guard_is_idempotent(self) -> None:
        once, _ = self.run_tool(guard.guard, PLAIN)
        twice, done = self.run_tool(guard.guard, once)
        self.assertEqual(done, [])
        self.assertEqual(once, twice)

    def test_unguard_restores_a_matched_function(self) -> None:
        matched = GUARDED.replace("// FUN_00100010 NONMATCHING", "// FUN_00100010")
        text, done = self.run_tool(guard.unguard, matched)
        self.assertEqual(done, ["partial"])
        self.assertNotIn("INCLUDE_ASM", text)
        self.assertNotIn("NON_MATCHING", text)
        self.assertNotIn("include_asm.h", text)
        self.assertIn("static int partial(int x, int y)", text)

    def test_line_endings_are_preserved(self) -> None:
        crlf = PLAIN.replace("\n", "\r\n")
        text, _ = self.run_tool(guard.guard, crlf)
        self.assertEqual(text.count("\r\n"), text.count("\n"))

    def test_k_and_r_header_becomes_an_empty_parameter_prototype(self) -> None:
        source = "// FUN_00100000 NONMATCHING\nint old(a, b)\nint a;\nint b;\n{\n    return a;\n}\n"
        text, _ = self.run_tool(guard.guard, source)
        self.assertIn("\nint old();\nINCLUDE_ASM", text)


class NameResolutionTests(unittest.TestCase):
    def test_names_that_spell_an_address(self) -> None:
        for name, addr in (("FUN_0019d3f0", 0x19D3F0), ("func_001016b0", 0x1016B0),
                           ("DAT_007ce3d0_y2", 0x7CE3D0), ("D_0096009c", 0x96009C),
                           ("DAT_0095719c_abs", 0x95719C)):
            self.assertEqual(build.name_address(name), addr, name)

    def test_registered_nicknames_resolve_and_unknown_ones_do_not(self) -> None:
        self.assertEqual(build.name_address("K_Assert"), 0x19D3F0)
        self.assertIsNone(build.name_address("noSuchNicknameAnywhere"))


def section(idx: int, size: int, align: int = 16) -> dict:
    return dict(idx=idx, flags=6, type=1, size=size, addralign=align)


def function(name: str, idx: int, size: int = 0) -> dict:
    return dict(name=name, shndx=idx, value=0, size=size)


class TextLayoutTests(unittest.TestCase):
    markers = [dict(name="a", addr=0x100000), dict(name="b", addr=0x100030)]

    def test_functions_that_land_on_their_retail_addresses_pass(self) -> None:
        obj = SimpleNamespace(sh=[section(1, 0x28), section(2, 0x10)],
                              symbols=[function("a", 1), function("b", 2)])
        self.assertEqual(build.text_layout_reason(obj, self.markers), "")

    def test_a_helper_defined_by_a_header_is_rejected(self) -> None:
        obj = SimpleNamespace(sh=[section(1, 0x28), section(2, 0x10), section(3, 0x10)],
                              symbols=[function("a", 1), function("helper", 2), function("b", 3)])
        self.assertIn("helper", build.text_layout_reason(obj, self.markers))

    def test_wrong_gap_is_rejected(self) -> None:
        obj = SimpleNamespace(sh=[section(1, 0x40), section(2, 0x10)],
                              symbols=[function("a", 1), function("b", 2)])
        self.assertIn("would land at 0x100040", build.text_layout_reason(obj, self.markers))


class CoverageTests(unittest.TestCase):
    def cobjs(self):
        funcs = [dict(name="c", addr=0x100000, asm=False), dict(name="asm", addr=0x100010, asm=True)]
        return [dict(src=REPO / "src" / "x.c", start=0x100000, end=0x100020, funcs=funcs, sections={})]

    def test_asm_fallbacks_are_not_linked_c(self) -> None:
        records = build.linked_function_records(self.cobjs(), {0x100000, 0x100010})
        self.assertEqual([r["name"] for r in records], ["c"])

    def test_report_counts_c_and_asm_separately(self) -> None:
        cobjs = [dict(o, funcs=o["funcs"]) for o in self.cobjs()]
        cobjs.append(dict(src=REPO / "src" / "y.c", start=0x100100, end=0x100110,
                          funcs=[dict(name="only_asm", addr=0x100100, asm=True)], sections={}))
        records = [dict(address="00100000", name="c", file="src/x.c")]
        with tempfile.TemporaryDirectory() as directory:
            out = Path(directory) / "report.json"
            build.write_progress_report(out, "image", "retail", 3, cobjs, records)
            report = json.loads(out.read_text())
        self.assertEqual(report["linked_function_count"], 1)
        self.assertEqual(report["linked_tu_count"], 1)        # y.c contributes no C
        self.assertEqual(report["linked_object_count"], 2)
        self.assertEqual(report["asm_fallback_function_count"], 2)


# ------------------------------------------------------------------ elfstrip / symnames

import elfstrip  # noqa: E402
import link_report  # noqa: E402
import symnames  # noqa: E402


def make_object(sections, symbols, relocs):
    """A relocatable MIPS object: sections [(name, type, flags, bytes)] after the null section,
    symbols [(name, value, size, info, shndx)] after the null symbol (section indices count
    from 1 for the first entry of `sections`), relocs {target section index: [(offset, symbol
    index, type)]}.  Layout: null, sections..., .symtab, .strtab, .shstrtab, .rel.<x>..."""
    names = [s[0] for s in sections]
    shstr = bytearray(b"\0")
    offsets = {}

    def intern(text):
        offsets[text] = len(shstr)
        shstr.extend(text.encode() + b"\0")
        return offsets[text]

    strtab = bytearray(b"\0")
    syms = [(0, 0, 0, 0, 0, 0)]
    for name, value, size, info, shndx in symbols:
        syms.append((len(strtab), value, size, info, 0, shndx))
        strtab.extend(name.encode() + b"\0")
    symblob = b"".join(struct.pack("<IIIBBH", *sy) for sy in syms)
    out = [dict(name=0, type=0, flags=0, data=b"", link=0, info=0, align=0, entsize=0)]
    for name, typ, flags, data in sections:
        out.append(dict(name=intern(name), type=typ, flags=flags, data=data, link=0, info=0,
                        align=16 if flags & 4 else 4, entsize=0))
    symtab_idx = len(out)
    first_global = next((i for i, sy in enumerate(syms) if sy[3] >> 4), len(syms))
    out.append(dict(name=intern(".symtab"), type=2, flags=0, data=symblob, link=symtab_idx + 1,
                    info=first_global, align=4, entsize=16))
    out.append(dict(name=intern(".strtab"), type=3, flags=0, data=bytes(strtab), link=0, info=0, align=1, entsize=0))
    shstr_idx = len(out)
    shstr_name = intern(".shstrtab")
    for target, entries in sorted(relocs.items()):
        body = b"".join(struct.pack("<II", off, (si << 8) | typ) for off, si, typ in entries)
        out.append(dict(name=intern(".rel" + names[target - 1]), type=9, flags=0, data=body,
                        link=symtab_idx, info=target, align=4, entsize=8))
    out.insert(shstr_idx, dict(name=shstr_name, type=3, flags=0, data=bytes(shstr), link=0, info=0, align=1, entsize=0))
    # inserting .shstrtab before the .rel sections keeps their indices after it, so rebuild
    # the relocation links from the final order
    blob = bytearray(0x34)
    blob[0:16] = bytes([0x7F, 0x45, 0x4C, 0x46, 1, 1, 1] + [0] * 9)
    shdrs = bytearray()
    for sec in out:
        offset = len(blob)
        blob.extend(sec["data"])
        while len(blob) % 4:
            blob.append(0)
        shdrs += struct.pack("<IIIIIIIIII", sec["name"], sec["type"], sec["flags"], 0, offset,
                             len(sec["data"]), sec["link"], sec["info"], sec["align"], sec["entsize"])
    e_shoff = len(blob)
    blob.extend(shdrs)
    struct.pack_into("<HHIIIIIHHHHHH", blob, 0x10, 1, 8, 1, 0, 0, e_shoff, 0, 0x34, 0, 0, 0x28, len(out), shstr_idx)
    return bytes(blob)


SHT_PROGBITS = 1
CODE = 6            # alloc | exec
DATA = 3            # alloc | write
FUNC_GLOBAL = 0x12
FUNC_LOCAL = 0x02
OBJ_LOCAL = 0x01
OBJ_GLOBAL = 0x11


class ElfStripTests(unittest.TestCase):
    def sample(self):
        # sections: 1 .text a (marked), 2 .text helper (unmarked), 3 .data str (used by a),
        # 4 .data other (used by nothing)
        sections = [(".text", SHT_PROGBITS, CODE, b"\0" * 16), (".text", SHT_PROGBITS, CODE, b"\0" * 8),
                    (".data", SHT_PROGBITS, DATA, b"hello\0\0\0"), (".data", SHT_PROGBITS, DATA, b"unused\0\0")]
        symbols = [("str", 0, 8, OBJ_LOCAL, 3), ("other", 0, 8, OBJ_LOCAL, 4), ("helper", 0, 8, FUNC_LOCAL, 2),
                   ("a", 0, 16, FUNC_GLOBAL, 1)]
        # a's text refers to symbol 1 (str) with a lo16 reloc
        relocs = {1: [(4, 1, 6)]}
        return make_object(sections, symbols, relocs)

    def test_unmarked_helper_and_unreferenced_data_are_dropped_and_data_is_renamed(self) -> None:
        out, removed, left = elfstrip.strip_unmarked(self.sample(), {"a"})
        self.assertEqual(removed, ["helper", "other"])
        self.assertEqual(left, [])
        elf = elfstrip.Elf(out)
        self.assertEqual([s["sname"] for s in elf.sections if s["sname"] and s["type"] == 1],
                         [".text", ".data__0"])
        names = {sym["sname"] for sym in elf.symbols if sym["sname"]}
        self.assertEqual(names, {"str", "a"})
        # the relocation of a's text still names the right symbol
        rel = next(s for s in elf.sections if s["type"] == 9)
        (_off, symidx, _typ), = elf.relocs(rel)
        self.assertEqual(elf.symbols[symidx]["sname"], "str")

    def test_a_helper_that_a_marked_function_calls_stays_and_is_reported(self) -> None:
        sections = [(".text", SHT_PROGBITS, CODE, b"\0" * 16), (".text", SHT_PROGBITS, CODE, b"\0" * 8)]
        symbols = [("helper", 0, 8, FUNC_LOCAL, 2), ("a", 0, 16, FUNC_GLOBAL, 1)]
        data = make_object(sections, symbols, {1: [(0, 1, 4)]})
        out, removed, left = elfstrip.strip_unmarked(data, {"a"})
        self.assertEqual(removed, [])
        self.assertEqual(left, ["helper"])
        self.assertEqual(out, data)

    def test_absolutize_turns_data_symbols_into_retail_addresses(self) -> None:
        stripped, _r, _l = elfstrip.strip_unmarked(self.sample(), {"a"})
        out = elfstrip.absolutize(stripped, {".data__0": 0x68E370})
        elf = elfstrip.Elf(out)
        self.assertEqual([s["sname"] for s in elf.sections if s["sname"] and s["type"] == 1], [".text"])
        symbols = {sym["sname"]: sym for sym in elf.symbols if sym["sname"]}
        self.assertEqual(symbols["str"]["shndx"], elfstrip.SHN_ABS)
        self.assertEqual(symbols["str"]["value"], 0x68E370)

    def test_a_registered_global_becomes_an_undefined_reference(self) -> None:
        sections = [(".text", SHT_PROGBITS, CODE, b"\0" * 16), (".data", SHT_PROGBITS, DATA, b"\0" * 4)]
        symbols = [("gFoo", 0, 4, OBJ_GLOBAL, 2), ("a", 0, 16, FUNC_GLOBAL, 1)]
        data = make_object(sections, symbols, {1: [(0, 1, 6)]})
        out = elfstrip.absolutize(data, {".data": 0x7CE000}, undefine={"gFoo"})
        elf = elfstrip.Elf(out)
        foo = next(sym for sym in elf.symbols if sym["sname"] == "gFoo")
        self.assertEqual(foo["shndx"], 0)


class RetailBytesTests(unittest.TestCase):
    def two_functions(self):
        sections = [(".text", SHT_PROGBITS, CODE, bytes([0x11]) * 16), (".text", SHT_PROGBITS, CODE, bytes([0x22]) * 8)]
        symbols = [("callee", 0, 8, FUNC_LOCAL, 2), ("a", 0, 16, FUNC_GLOBAL, 1), ("ext", 0, 0, FUNC_GLOBAL, 0)]
        # a calls ext (jal) with a relocation
        return make_object(sections, symbols, {1: [(4, 3, 4)]})

    def test_replace_functions_installs_retail_bytes_and_drops_the_relocations(self) -> None:
        retail = bytes([0xAA]) * 32
        out, missing = elfstrip.replace_functions(self.two_functions(), {"a": retail, "nope": b"x"})
        self.assertEqual(missing, ["nope"])
        elf = elfstrip.Elf(out)
        a = next(sym for sym in elf.symbols if sym["sname"] == "a")
        self.assertEqual(elf.sections[a["shndx"]]["data"], retail)
        self.assertEqual(a["size"], 32)
        self.assertFalse(any(s["type"] == 9 for s in elf.sections))
        # `ext` was only referenced by a's code: it is gone with the relocation
        self.assertNotIn("ext", {sym["sname"] for sym in elf.symbols})

    def test_arrange_code_adds_gap_functions_and_sorts_by_retail_address(self) -> None:
        out = elfstrip.arrange_code(self.two_functions(), {"a": 0x100020, "callee": 0x100000},
                                    {"gap_00100010": (0x100010, bytes([0x33]) * 16)})
        elf = elfstrip.Elf(out)
        code = [s for s in elf.sections if s["type"] == 1 and s["flags"] & 4]
        self.assertEqual([c["data"][0] for c in code], [0x22, 0x33, 0x11])
        # a's relocation still names its symbol after the sections moved
        rel = next(s for s in elf.sections if s["type"] == 9)
        (_off, symidx, typ), = elf.relocs(rel)
        self.assertEqual((elf.symbols[symidx]["sname"], typ), ("ext", 4))
        self.assertEqual(elf.sections[rel["info"]]["data"][0], 0x11)

    def test_name_runs_gives_each_run_its_own_section_name(self) -> None:
        out = elfstrip.name_runs(self.two_functions(), [(0x100000, 0x100010), (0x100020, 0x100040)],
                                 {"callee": 0x100000, "a": 0x100020})
        names = {s["sname"] for s in elfstrip.Elf(out).sections if s["flags"] & 4}
        self.assertEqual(names, {".text__0", ".text__1"})


class LinkReportTests(unittest.TestCase):
    def test_summary_separates_c_retail_bytes_and_demoted_functions(self) -> None:
        verdicts = [
            {"src": "src/a.c", "eligible": True, "reason": "", "runs": [{}], "notes": [],
             "funcs": [{"name": "f", "addr": 0x100000, "asm": False},
                       {"name": "g", "addr": 0x100010, "asm": True},
                       {"name": "h", "addr": 0x100020, "asm": True, "demoted": "reference: wrong string"}]},
            {"src": "src/b.c", "eligible": False, "reason": "splat block: ..."},
            {"src": "src/c.c", "eligible": False, "reason": "not a candidate"},
        ]
        out = link_report.summarize(verdicts, {"cobjs": [{"src": "src/a.c"}]})
        self.assertEqual((out["eligible"], out["kept_by_plan"]), (1, 1))
        self.assertEqual(out["units_linked"][0]["c"], 1)
        self.assertEqual(out["units_linked"][0]["retail_bytes"], 2)
        self.assertEqual([d["function"] for d in out["demoted"]], ["h"])
        self.assertEqual([n["unit"] for n in out["not_linked"]], ["src/b.c"])


    def test_a_verdict_of_a_unit_the_plan_no_longer_has_is_ignored(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            elig, plan = Path(tmp) / "elig", Path(tmp) / "plan.json"
            elig.mkdir()
            for name in ("a", "gone"):
                (elig / f"{name}.c.json").write_text(json.dumps({"src": f"src/{name}.c", "eligible": False,
                                                                 "reason": "x"}), encoding="utf-8")
            plan.write_text(json.dumps({"units": ["src/a.c"], "cobjs": []}), encoding="utf-8")
            old = link_report.ELIG, link_report.PLAN
            link_report.ELIG, link_report.PLAN = elig, plan
            try:
                verdicts, _plan = link_report.load()
            finally:
                link_report.ELIG, link_report.PLAN = old
        self.assertEqual([v["src"] for v in verdicts], ["src/a.c"])

    @unittest.skipIf(not (Path(__file__).resolve().parents[1] / "image.bin").is_file(), "needs image.bin, which configure.py extracts from your own retail SLUS_216.21")
    def test_retail_dump_shows_the_bytes_of_a_string(self) -> None:
        import contextlib
        import io

        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            link_report.retail_dump("7cb538", 16)
        self.assertIn("BGM:%s", out.getvalue())


class SymbolNameTests(unittest.TestCase):
    def test_gp_relative_names_are_gp_plus_a_signed_offset(self) -> None:
        gp = symnames.gp_value()
        self.assertEqual(symnames.name_address("iGpffffb668"), gp - 0x4998)
        self.assertEqual(symnames.name_address("gp0xffffb714"), gp - 0x48EC)
        self.assertEqual(symnames.name_address("fGpffff80e0"), gp - 0x7F20)

    def test_label_and_pointer_names_spell_an_address(self) -> None:
        self.assertEqual(symnames.name_address("PTR_LAB_0069be40"), 0x69BE40)
        self.assertEqual(symnames.name_address("LAB_00464760"), 0x464760)
        self.assertEqual(symnames.name_address("_DAT_007ce4f4"), 0x7CE4F4)

    def test_a_marked_function_of_another_unit_resolves_by_its_marker(self) -> None:
        self.assertEqual(symnames.name_address("btlFormationReleaseState"), 0x2B9030)

    def test_a_global_with_its_address_in_a_comment_resolves(self) -> None:
        self.assertEqual(symnames.name_address("gPI"), 0x7CAE58)

    def test_an_alias_from_the_alias_file_resolves_through_its_target(self) -> None:
        self.assertEqual(symnames.name_address("ourGlobals"), symnames.name_address("rwGlobals"))

    def test_the_last_address_in_a_ghidra_string_name_is_the_pointer(self) -> None:
        self.assertEqual(symnames.name_address("PTR_s_N_00646555_0x12_00696dcc"), 0x696DCC)

    def test_an_unknown_nickname_does_not(self) -> None:
        self.assertIsNone(symnames.name_address("noSuchNicknameAnywhere"))


if __name__ == "__main__":
    unittest.main()
