#!/usr/bin/env python3
"""tools/name_dupes.py: the census, the canonical choice, the identifier rewrite and the gate."""

import io
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import name_dupes as D  # noqa: E402


def write(root, rel, text, newline="\n"):
    path = Path(root) / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(text.replace("\n", newline).encode("latin-1"))
    return path


def tree(splat, recovered):
    root = tempfile.mkdtemp()
    write(root, "config/symbol_addrs.txt", splat)
    write(root, "config/symbols_recovered.txt", recovered)
    return Path(root)


class RegistryTests(unittest.TestCase):
    def test_parse_entry(self):
        self.assertEqual(D.parse_entry("H_Cdvd_Init = 0x00100800; // type:func"),
                         ("H_Cdvd_Init", 0x100800, "func"))
        self.assertEqual(D.parse_entry("gX = 0x007ce290; // type:data (inferred from a.c:f)"),
                         ("gX", 0x7CE290, "data"))
        self.assertEqual(D.parse_entry("K_Seq = 0x001B7900; // type:func allow_duplicated:true"),
                         ("K_Seq", 0x1B7900, "func"))
        self.assertIsNone(D.parse_entry("// a comment = 0x10;"))
        self.assertIsNone(D.parse_entry(""))

    def test_the_same_name_in_both_files_is_one_name(self):
        root = tree("a = 0x100000; // type:func\n", "a = 0x100000; // type:func\n")
        table = D.by_address(D.read_registry(root))
        self.assertEqual(sorted(table[0x100000]), ["a"])
        self.assertEqual(D.duplicates(table), {})

    def test_two_names_are_a_duplicate(self):
        root = tree("func_00100000 = 0x100000; // type:func\n", "FUN_00100000 = 0x00100000; // type:func\n"
                    "other = 0x100010; // type:func\n")
        dupes = D.duplicates(D.by_address(D.read_registry(root)))
        self.assertEqual(dupes, {0x100000: ["FUN_00100000", "func_00100000"]})

    def test_gp_pair_is_allowed_but_a_third_name_is_not(self):
        root = tree("", "_gp = 0x007d2cf0; // type:gp\n_mips_gp0_value = 0x007d2cf0; // type:data\n")
        self.assertEqual(D.duplicates(D.by_address(D.read_registry(root))), {})
        root = tree("", "_gp = 0x007d2cf0; // type:gp\n_mips_gp0_value = 0x007d2cf0; // type:data\n"
                    "gGp = 0x007d2cf0; // type:data\n")
        self.assertEqual(list(D.duplicates(D.by_address(D.read_registry(root)))), [0x7D2CF0])

    def test_a_name_at_two_addresses_is_a_conflict(self):
        root = tree("a = 0x100000; // type:func\n", "a = 0x100010; // type:func\n")
        self.assertEqual(D.conflicts(D.read_registry(root)), {"a": {0x100000, 0x100010}})


class TierTests(unittest.TestCase):
    def test_tiers(self):
        self.assertEqual(D.tier("H_Cdvd_Destroy", 0x100EC0), "named")
        self.assertEqual(D.tier("btlFade002ff310", 0x2FF310), "addr-named")
        self.assertEqual(D.tier("bpd00252e90", 0x252E90), "addr-named")
        self.assertEqual(D.tier("FUN_00100ec0", 0x100EC0), "placeholder")
        self.assertEqual(D.tier("func_00100ec0", 0x100EC0), "placeholder")
        self.assertEqual(D.tier("DAT_007ce290", 0x7CE290), "placeholder")
        self.assertEqual(D.tier("jtbl_0096017C", 0x96017C), "placeholder")
        self.assertEqual(D.tier("iGpffffb668", 0x7CE358), "placeholder")


class IdentifierTests(unittest.TestCase):
    def regions(self, text):
        return [(name, region) for _s, _e, name, region in D.iter_identifiers(text)]

    def test_strings_and_chars_hide_identifiers(self):
        got = self.regions('x = f("FUN_00100ec0", \'a\'); y = g;')
        self.assertEqual([n for n, _r in got], ["x", "f", "y", "g"])

    def test_comments_are_comment_region(self):
        got = self.regions("/* FUN_00100ec0 here */ a; // and func_00100ec0\nb;")
        self.assertEqual(got, [("FUN_00100ec0", "comment"), ("here", "comment"), ("a", "code"),
                               ("and", "comment"), ("func_00100ec0", "comment"), ("b", "code")])

    def test_marker_line_marks_only_the_marker_name(self):
        got = self.regions("// FUN_00100ec0 NONMATCHING\nint FUN_00100ec0(void);\n")
        self.assertEqual(got[0], ("FUN_00100ec0", "marker"))
        self.assertIn(("NONMATCHING", "comment"), got)
        self.assertIn(("FUN_00100ec0", "code"), got)

    def test_a_trailing_comment_is_not_a_marker(self):
        got = self.regions("int a; // FUN_00100ec0\n")
        self.assertIn(("FUN_00100ec0", "comment"), got)
        self.assertNotIn(("FUN_00100ec0", "marker"), got)

    def test_rename_in_text(self):
        text = ('// FUN_00100ec0\nint FUN_00100ec0(void);\n#define CALL() FUN_00100ec0()\n'
                'char *s = "FUN_00100ec0"; /* see FUN_00100ec0 */ int FUN_00100ec0_abs;\n')
        new, counts = D.rename_in_text(text, {"FUN_00100ec0": "H_Cdvd_Destroy"})
        self.assertEqual(new, '// FUN_00100ec0\nint H_Cdvd_Destroy(void);\n#define CALL() H_Cdvd_Destroy()\n'
                              'char *s = "FUN_00100ec0"; /* see H_Cdvd_Destroy */ int FUN_00100ec0_abs;\n')
        self.assertEqual(counts["FUN_00100ec0"], 3)

    def test_rename_keeps_crlf_and_untouched_text(self):
        text = "int FUN_00100ec0(void);\r\nint other;\r\n"
        new, _counts = D.rename_in_text(text, {"FUN_00100ec0": "H_Cdvd_Destroy"})
        self.assertEqual(new, "int H_Cdvd_Destroy(void);\r\nint other;\r\n")
        same, counts = D.rename_in_text("int other;\n", {"FUN_00100ec0": "H_Cdvd_Destroy"})
        self.assertEqual((same, len(counts)), ("int other;\n", 0))

    def test_count_uses_skips_markers(self):
        root = tempfile.mkdtemp()
        write(root, "src/a.c", "// FUN_00100ec0\nvoid FUN_00100ec0(void) { func_00100ec0(); } /* func_00100ec0 */\n")
        write(root, "include/a.h", "extern void func_00100ec0(void);\n")
        write(root, "src/.permute_x.c", "func_00100ec0();\n")
        counts = D.count_uses(["FUN_00100ec0", "func_00100ec0"], root)
        self.assertEqual((counts["FUN_00100ec0"]["code"], counts["FUN_00100ec0"]["comment"]), (1, 0))
        self.assertEqual((counts["func_00100ec0"]["code"], counts["func_00100ec0"]["comment"]), (2, 1))
        self.assertEqual(counts["func_00100ec0"]["files"], ["include/a.h", "src/a.c"])


def info(tier, uses=0, in_splat=False, defined=False):
    return {"tier": tier, "uses": uses, "in_splat": in_splat, "defined": defined}


class CanonicalTests(unittest.TestCase):
    ctx = {"sources": {"kwlnTaskCreate": ("00194b20", "upstream-map", "x"),
                       "gEffectTint": ("007ce544", "inferred", "y")}}

    def test_real_name_beats_placeholders(self):
        names = ["FUN_00100ec0", "H_Cdvd_Destroy", "func_00100ec0"]
        data = {"FUN_00100ec0": info(2, 31), "func_00100ec0": info(2, 9, in_splat=True),
                "H_Cdvd_Destroy": info(0, 3)}
        self.assertEqual(D.choose_canonical(0x100EC0, names, data, self.ctx)[0], "H_Cdvd_Destroy")

    def test_module_address_name_beats_placeholder_but_not_a_real_name(self):
        data = {"btlFade002ff310": info(1), "FUN_002ff310": info(2, 5), "btlFadeAllows": info(0)}
        self.assertEqual(D.choose_canonical(0x2FF310, ["btlFade002ff310", "FUN_002ff310"], data, self.ctx)[0],
                         "btlFade002ff310")
        self.assertEqual(D.choose_canonical(0x2FF310, list(data), data, self.ctx)[0], "btlFadeAllows")

    def test_several_real_names_use_provenance_and_are_flagged_for_review(self):
        data = {"kwlnTaskCreate": info(0, 130, True, True), "campTaskCreate": info(0, 2)}
        name, _why, review = D.choose_canonical(0x194B20, ["campTaskCreate", "kwlnTaskCreate"], data, self.ctx)
        self.assertEqual((name, review), ("kwlnTaskCreate", True))

    def test_placeholders_prefer_the_definition_then_splat_then_use(self):
        data = {"func_0010a2e0": info(2, 1, in_splat=True), "FUN_0010a2e0": info(2, 9, defined=True)}
        self.assertEqual(D.choose_canonical(0x10A2E0, list(data), data, self.ctx)[0], "FUN_0010a2e0")
        data = {"func_0010a2e0": info(2, 1, in_splat=True), "FUN_0010a2e0": info(2, 9)}
        self.assertEqual(D.choose_canonical(0x10A2E0, list(data), data, self.ctx)[0], "func_0010a2e0")
        data = {"func_0010a2e0": info(2, 1), "FUN_0010a2e0": info(2, 9)}
        self.assertEqual(D.choose_canonical(0x10A2E0, list(data), data, self.ctx)[0], "FUN_0010a2e0")

    def test_override(self):
        data = {"adxstm_stop": info(0, 3), "ADXSTM_Stop": info(0, 3)}
        self.assertEqual(D.choose_canonical(0x546638, list(data), data, self.ctx)[0], "ADXSTM_Stop")


class ApplyTests(unittest.TestCase):
    def test_apply_renames_deletes_and_keeps_crlf(self):
        root = tree(
            "func_00100ec0 = 0x00100EC0; // type:func\r\nkeep = 0x00100F00; // type:func\r\n".replace("\r\n", "\n"),
            "H_Cdvd_Destroy = 0x00100ec0; // type:func\nFUN_00100ec0 = 0x00100ec0; // type:func\n"
            "other = 0x100f10; // type:func\n")
        write(root, "src/a.c", "// FUN_00100ec0\nvoid H_Cdvd_Destroy(void) {}\r\nvoid f(void) { FUN_00100ec0(); }\r\n"
              .replace("\r\n", "\n"), newline="\r\n")
        write(root, "include/a.h", "extern void func_00100ec0(void);\n")
        write(root, "src/b.c", "void g(void) { other(); }\n")
        report = {"addresses": [{"addr": "00100ec0", "canonical": "H_Cdvd_Destroy", "names": [
            {"name": "H_Cdvd_Destroy", "canonical": True, "lines": ["config/symbols_recovered.txt:1"]},
            {"name": "FUN_00100ec0", "canonical": False, "lines": ["config/symbols_recovered.txt:2"]},
            {"name": "func_00100ec0", "canonical": False, "lines": ["config/symbol_addrs.txt:1"]}]}]}
        result = D.apply_plan(report, ["00100ec0"], root)
        self.assertEqual(sorted(result["files"]), ["include/a.h", "src/a.c"])
        self.assertEqual((root / "src/a.c").read_bytes(),
                         b"// FUN_00100ec0\r\nvoid H_Cdvd_Destroy(void) {}\r\nvoid f(void) { H_Cdvd_Destroy(); }\r\n")
        self.assertEqual((root / "include/a.h").read_bytes(), b"extern void H_Cdvd_Destroy(void);\n")
        self.assertEqual((root / "config/symbol_addrs.txt").read_bytes(), b"keep = 0x00100F00; // type:func\n")
        self.assertEqual((root / "config/symbols_recovered.txt").read_bytes(),
                         b"H_Cdvd_Destroy = 0x00100ec0; // type:func\nother = 0x100f10; // type:func\n")

    def test_survivor_drops_allow_duplicated(self):
        root = tree("real = 0x00100000; // type:func allow_duplicated:true\n"
                    "func_00100000 = 0x00100000; // type:func allow_duplicated:true\n"
                    "stay = 0x00100010; // type:func allow_duplicated:true\n", "")
        D.edit_registry(root, [("config/symbol_addrs.txt", 2, "func_00100000", "real")])
        self.assertEqual((root / "config/symbol_addrs.txt").read_text(),
                         "real = 0x00100000; // type:func\nstay = 0x00100010; // type:func allow_duplicated:true\n")


class GateTests(unittest.TestCase):
    def test_gate_passes_and_fails(self):
        clean = tree("a = 0x100000; // type:func\n", "a = 0x100000; // type:func\n")
        out = io.StringIO()
        self.assertEqual(D.gate(clean, out), 0)
        dirty = tree("a = 0x100000; // type:func\n", "b = 0x100000; // type:func\n")
        out = io.StringIO()
        self.assertEqual(D.gate(dirty, out), 1)
        self.assertIn("00100000", out.getvalue())
        self.assertIn("a", out.getvalue())

    def test_gate_fails_on_a_name_at_two_addresses(self):
        root = tree("a = 0x100000; // type:func\n", "a = 0x100010; // type:func\n")
        out = io.StringIO()
        self.assertEqual(D.gate(root, out), 1)
        self.assertIn("more than one address", out.getvalue())


class CaseTwinTests(unittest.TestCase):
    """`FUN_00171B50` and `FUN_00171b50` resolve to one address through their digits: two spellings of one function."""

    def make(self, files):
        root = tree("a = 0x100000; // type:func\n", "a = 0x100000; // type:func\n")
        for rel, text in files.items():
            write(root, rel, text)
        return root

    def test_a_code_twin_is_found_with_the_most_used_spelling_canonical(self):
        root = self.make({"src/a.c": "extern void FUN_00171B50(s16);\nvoid f(void) { FUN_00171b50(1); FUN_00171b50(2); }\n"})
        (row,) = D.case_twins(root)
        self.assertEqual((row["addr"], row["canonical"]), ("00171b50", "FUN_00171b50"))
        self.assertEqual(sorted(row["names"]), ["FUN_00171B50", "FUN_00171b50"])

    def test_a_tie_goes_to_lower_case_hex_and_a_registered_spelling_wins(self):
        root = self.make({"src/a.c": "extern void D_0068F0F0[];\nextern void D_0068f0f0[];\n"})
        self.assertEqual(D.case_twins(root)[0]["canonical"], "D_0068f0f0")
        root = tree("a = 0x100000; // type:func\n", "D_0068F0F0 = 0x0068f0f0; // type:data\n")
        write(root, "src/a.c", "extern void D_0068F0F0[];\nextern void D_0068f0f0[];\nextern void D_0068f0f0[];\n")
        self.assertEqual(D.case_twins(root)[0]["canonical"], "D_0068F0F0")

    def test_the_spelling_a_definition_uses_beats_the_more_used_one(self):
        root = self.make({"src/a.c": "// FUN_001a7020\n" + "void FUN_001a7020(void)\n{\n}\n",
                          "src/b.c": "void g(void) { func_001a7020(); func_001a7020(); func_001a7020(); }\n"})
        (row,) = D.case_twins(root)
        self.assertEqual(row["canonical"], "FUN_001a7020")
        # a call or a declaration is not a definition: the most used spelling wins again
        root = self.make({"src/a.c": "extern void FUN_001a7020(void);\n" + "void h(void) { FUN_001a7020(); }\n",
                          "src/b.c": "void g(void) { func_001a7020(); func_001a7020(); }\n"})
        (row,) = D.case_twins(root)
        self.assertEqual(row["canonical"], "func_001a7020")

    def test_comments_markers_strings_and_one_spelling_are_not_twins(self):
        root = self.make({"src/a.c": "// FUN_00171B50\nvoid FUN_00171b50(void) {}\n/* FUN_00171B50 */ char* s = \"FUN_00171B50\";\n",
                          "src/b.c": "void g(void) { FUN_00171b50(); }\n"})
        self.assertEqual(D.case_twins(root), [])

    def test_other_names_that_differ_in_case_are_not_address_spellings(self):
        root = self.make({"src/a.c": "int Count; int count; void f(void) { Count = count; }\n"})
        self.assertEqual(D.case_twins(root), [])

    def test_gate_fails_and_fold_case_fixes_it_and_keeps_crlf(self):
        root = self.make({})
        write(root, "src/a.c", "extern void FUN_00171B50(s16);\nvoid f(void) { FUN_00171b50(1); FUN_00171b50(2); }\n", newline="\r\n")
        out = io.StringIO()
        self.assertEqual(D.gate(root, out), 1)
        self.assertIn("spelled two ways", out.getvalue())
        result = D.fold_case(root)
        self.assertEqual(result["files"], ["src/a.c"])
        self.assertEqual((root / "src/a.c").read_bytes(),
                         b"extern void FUN_00171b50(s16);\r\nvoid f(void) { FUN_00171b50(1); FUN_00171b50(2); }\r\n")
        self.assertEqual(D.gate(root, io.StringIO()), 0)


class PrefixTwinTests(unittest.TestCase):
    """`FUN_001a7020` and `func_001a7020` (`D_` and `DAT_`) resolve to one address through their digits whatever the prefix."""

    def make(self, files, recovered="a = 0x100000; // type:func\n"):
        root = tree("a = 0x100000; // type:func\n", recovered)
        for rel, text in files.items():
            write(root, rel, text)
        return root

    def test_the_two_code_prefixes_are_one_name(self):
        root = self.make({"src/a.c": "extern void FUN_001a7020(void);\nvoid f(void) { func_001a7020(); func_001a7020(); }\n"})
        (row,) = D.case_twins(root)
        self.assertEqual((row["addr"], row["canonical"]), ("001a7020", "func_001a7020"))
        self.assertEqual(sorted(row["names"]), ["FUN_001a7020", "func_001a7020"])

    def test_the_two_data_prefixes_are_one_name_and_the_most_used_wins(self):
        root = self.make({"src/a.c": "extern char DAT_0068F0F0[];\nextern char D_0068f0f0[];\nextern char D_0068f0f0[];\n"})
        (row,) = D.case_twins(root)
        self.assertEqual(row["canonical"], "D_0068f0f0")

    def test_a_tie_goes_to_lower_case_then_func_then_dat(self):
        root = self.make({"src/a.c": "extern void FUN_001A7020(void);\nextern void func_001a7020(void);\n"})
        self.assertEqual(D.case_twins(root)[0]["canonical"], "func_001a7020")
        root = self.make({"src/a.c": "extern void FUN_001a7020(void);\nextern void func_001A7020(void);\n"})
        self.assertEqual(D.case_twins(root)[0]["canonical"], "FUN_001a7020")
        root = self.make({"src/a.c": "extern char D_0068f0f0[];\nextern char DAT_0068f0f0[];\n"})
        self.assertEqual(D.case_twins(root)[0]["canonical"], "DAT_0068f0f0")

    def test_a_registered_spelling_wins_over_use(self):
        root = self.make({"src/a.c": "extern void FUN_001a7020(void);\nextern void func_001a7020(void);\nextern void func_001a7020(void);\n"},
                         "FUN_001a7020 = 0x001a7020; // type:func\n")
        self.assertEqual(D.case_twins(root)[0]["canonical"], "FUN_001a7020")

    def test_code_and_data_prefixes_are_not_twins(self):
        root = self.make({"src/a.c": "extern void FUN_0068f0f0(void);\nextern char DAT_0068f0f0[];\n"})
        self.assertEqual(D.case_twins(root), [])

    def test_a_suffix_keeps_names_apart_and_equal_suffixes_fold(self):
        root = self.make({"src/a.c": "extern void FUN_00530da0(void);\nextern void func_00530da0_evtmsg(void);\n"})
        self.assertEqual(D.case_twins(root), [])
        root = self.make({"src/a.c": "extern void FUN_00530da0_evtmsg(void);\nextern void func_00530da0_evtmsg(void);\n"})
        self.assertEqual(D.case_twins(root)[0]["canonical"], "func_00530da0_evtmsg")

    def test_comments_markers_and_strings_do_not_count(self):
        root = self.make({"src/a.c": "// FUN_001a7020\nvoid func_001a7020(void) {}\n/* FUN_001a7020 */ char* s = \"FUN_001a7020\";\n"})
        self.assertEqual(D.case_twins(root), [])

    def test_gate_fails_and_the_fold_renames_the_less_used_prefix_and_keeps_crlf(self):
        root = self.make({})
        write(root, "src/a.c", "// FUN_001a7020\nvoid func_001a7020(void)\n{\n}\nvoid f(void) { FUN_001a7020(); func_001a7020(); }\n", newline="\r\n")
        write(root, "include/a.h", "void FUN_001a7020(void);\n", newline="\n")
        out = io.StringIO()
        self.assertEqual(D.gate(root, out), 1)
        self.assertIn("FUN_ / func_", out.getvalue())
        result = D.fold_case(root)
        self.assertEqual(sorted(result["files"]), ["include/a.h", "src/a.c"])
        self.assertEqual((root / "src/a.c").read_bytes(),
                         b"// FUN_001a7020\r\nvoid func_001a7020(void)\r\n{\r\n}\r\nvoid f(void) { func_001a7020(); func_001a7020(); }\r\n")
        self.assertEqual((root / "include/a.h").read_bytes(), b"void func_001a7020(void);\n")
        self.assertEqual(D.gate(root, io.StringIO()), 0)


class TwinAllowlistTests(unittest.TestCase):
    """config/name_twins_allowlist.txt: `address | spellings`, the twin groups a unit still needs two spellings of."""

    def make(self, allow):
        root = tree("a = 0x100000; // type:func\n", "a = 0x100000; // type:func\n")
        write(root, "src/a.c", "extern void FUN_001a7020(int);\nextern void func_001a7020(void);\n")
        if allow is not None:
            write(root, D.TWIN_ALLOWLIST, allow)
        return root

    def test_an_unlisted_twin_fails_and_a_listed_one_is_tolerated(self):
        self.assertEqual(D.gate(self.make(None), io.StringIO()), 1)
        out = io.StringIO()
        self.assertEqual(D.gate(self.make("# c\n001a7020 | FUN_001a7020 (1), func_001a7020* (1)\n"), out), 0)
        self.assertIn("every registered address has one name", out.getvalue())

    def test_a_line_without_a_reason_or_a_valid_address_is_ignored(self):
        self.assertEqual(D.read_twin_allowlist(self.make("001a7020 |\nxyz | a\n# 001a7020 | b\n")), {})

    def test_a_stale_line_fails_and_prune_stale_deletes_it_keeping_the_others(self):
        root = self.make("# header\n001a7020 | a twin\n00100010 | gone\n")
        out = io.StringIO()
        self.assertEqual(D.gate(root, out), 1)
        self.assertIn("stale line(s)", out.getvalue())
        self.assertIn("00100010", out.getvalue())
        self.assertEqual(D.prune_twin_allowlist(root), 1)
        self.assertEqual((root / D.TWIN_ALLOWLIST).read_text(), "# header\n001a7020 | a twin\n")
        self.assertEqual(D.gate(root, io.StringIO()), 0)

    def test_folding_a_listed_group_makes_its_line_stale(self):
        root = self.make("001a7020 | a twin\n")
        D.fold_case(root)
        out = io.StringIO()
        self.assertEqual(D.gate(root, out), 1)
        self.assertIn("001a7020", out.getvalue())


class AllowlistTests(unittest.TestCase):
    def make(self, allow, src=None):
        root = tree("func_00100ec0 = 0x00100EC0; // type:func\n", "H_Cdvd_Destroy = 0x00100ec0; // type:func\n")
        write(root, "config/name_dupes_allowlist.txt", allow)
        for rel, text in (src or {}).items():
            write(root, rel, text)
        return root

    LINE = "src/a.c FUN_00100ec0 H_Cdvd_Destroy the unit passes an int handle where the real prototype wants a pointer\n"

    def test_parse(self):
        root = self.make("# comment\n\n" + self.LINE)
        (item,) = D.read_allowlist(root)
        self.assertEqual((item.file, item.legacy, item.canonical, item.line), ("src/a.c", "FUN_00100ec0", "H_Cdvd_Destroy", 3))
        self.assertIn("int handle", item.reason)

    def test_clean(self):
        root = self.make(self.LINE, {"src/a.c": "void f(void) { FUN_00100ec0(1); }\n"})
        self.assertEqual(D.check_allowlist(root), [])

    def test_stale_line(self):
        root = self.make(self.LINE, {"src/a.c": "void f(void) { H_Cdvd_Destroy(1); }\n"})
        (problem,) = D.check_allowlist(root)
        self.assertIn("stale", problem)

    def test_marker_is_not_a_spelling(self):
        root = self.make(self.LINE, {"src/a.c": "// FUN_00100ec0\nvoid H_Cdvd_Destroy(void) {}\n"})
        self.assertIn("stale", D.check_allowlist(root)[0])

    def test_unlisted_file_spelling_a_listed_name(self):
        root = self.make(self.LINE, {"src/a.c": "void f(void) { FUN_00100ec0(1); }\n",
                                     "src/b.c": "void g(void) { FUN_00100ec0(2); }\n"})
        (problem,) = D.check_allowlist(root)
        self.assertTrue(problem.startswith("src/b.c"))

    def test_missing_reason_and_wrong_canonical(self):
        root = self.make("src/a.c FUN_00100ec0 H_Cdvd_Destroy\nsrc/a.c func_00100ec0 other why not\n",
                         {"src/a.c": "void f(void) { FUN_00100ec0(1); func_00100ec0(2); }\n"})
        problems = D.check_allowlist(root)
        self.assertTrue(any("no reason" in p for p in problems))
        self.assertTrue(any("not the name registered" in p for p in problems))

    def test_gate_fails_on_a_stale_allowlist_line(self):
        root = self.make(self.LINE, {"src/a.c": "void f(void) { H_Cdvd_Destroy(1); }\n"})
        out = io.StringIO()
        self.assertEqual(D.gate(root, out), 1)
        self.assertIn("stale", out.getvalue())


class SpellingsTests(unittest.TestCase):
    def test_legacy_spellings_lists_unregistered_address_names(self):
        root = tree("", "H_Cdvd_Destroy = 0x00100ec0; // type:func\n")
        write(root, "src/a.c", "// FUN_00100ec0\nvoid f(void) { FUN_00100ec0(1); H_Cdvd_Destroy(2); }\n")
        found = D.legacy_spellings(root)
        self.assertEqual(list(found), ["FUN_00100ec0"])
        self.assertEqual(found["FUN_00100ec0"]["registered"], ["H_Cdvd_Destroy"])
        self.assertEqual(found["FUN_00100ec0"]["code"], 1)


class StaticDupesTests(unittest.TestCase):
    def test_comment_addresses_read_every_spelling(self):
        self.assertEqual(D.comment_addresses(" 007ce2f4"), {0x7CE2F4})
        self.assertEqual(D.comment_addresses(" DAT_007ce2f4 / D_007ce300"), {0x7CE2F4, 0x7CE300})
        self.assertEqual(D.comment_addresses(" puGpffffb59c"), {0x7CE28C})
        self.assertEqual(D.comment_addresses(" GP -0x49D4"), {0x7CE31C})
        self.assertEqual(D.comment_addresses(" a count of 12345678 things"), set())

    def test_a_shared_static_and_a_dead_copy_are_told_apart(self):
        root = tempfile.mkdtemp()
        write(root, "src/a.c", "static u32* sWork; // 007ce2f4\nvoid f(void) { sWork = 0; sWork++; }\n")
        write(root, "src/b.c", "static u32* sWork; // 007ce2f4\nvoid g(void) { sWork = 0; }\n")
        write(root, "src/c.c", "static u32 sOther; // DAT_007ce300\nvoid h(void) { sOther = 1; }\n")
        write(root, "src/d.c", "static u32 sOther; // 007ce300\n")
        write(root, "src/e.c", "static u32 sAlone; // 007ce304\nvoid k(void) { sAlone = 1; }\n")
        found = D.static_dupes(Path(root))
        self.assertEqual([(a, kind) for a, kind, _ in found], [(0x7CE2F4, "shared"), (0x7CE300, "dead")])
        out = io.StringIO()
        D.print_static_dupes(found, out)
        self.assertIn("2 address(es) with a static in two or more files, or a static and a placeholder spelling of it in another file (1 shared, 1 dead copies, 0 static+extern)", out.getvalue())

    def test_a_static_and_a_placeholder_spelling_in_another_file_are_one_object_twice(self):
        root = tempfile.mkdtemp()
        write(root, "src/a.c", "static u32* sWork; // 007ce304\nvoid f(void) { sWork = 0; }\n")
        write(root, "src/b.c", "extern u8 *D_007ce304;\nvoid g(u8 *w) { D_007ce304 = w; }\n")
        write(root, "src/c.c", "extern u8 *D_007ce308;\nstatic u32 sOther; // 007ce308\nvoid h(void) { sOther = 1; }\n")
        write(root, "src/d.c", "extern u32 DAT_007ce30c; /* not used */\nstatic u32 sIdle; // 007ce30c\nvoid k(void) { sIdle = 1; }\n")
        found = D.static_dupes(Path(root))
        self.assertEqual([(a, kind) for a, kind, _ in found], [(0x7CE304, "static+extern")])

    def test_the_tree_has_no_object_split_across_files(self):
        self.assertEqual(D.static_dupes(), [])


class StaticNameTests(unittest.TestCase):
    """The same file static (name, type, size) in two units that both use it, with no address in the comment."""

    def groups(self, files, allow=None):
        root = tempfile.mkdtemp()
        for rel, text in files.items():
            write(root, rel, text)
        if allow:
            write(root, D.STATIC_TWINS, allow)
        return D.static_name_dupes(Path(root))

    A = "static BpTutaWork* sBpTutaWork;\nvoid f(void) { sBpTutaWork = 0; }\n"

    def test_a_static_of_one_name_in_two_units_that_use_it(self):
        bad, stale = self.groups({"src/a.c": self.A, "src/b.c": self.A})
        self.assertEqual([(n, k) for n, k, _d, _r in bad], [("sBpTutaWork", "BpTutaWork*")])
        self.assertEqual([unit for unit, _u, _a in bad[0][3]], ["src/a.c", "src/b.c"])
        self.assertEqual(stale, [])

    def test_a_dead_copy_in_one_unit_is_not_a_split(self):
        bad, _stale = self.groups({"src/a.c": self.A, "src/b.c": "static BpTutaWork* sBpTutaWork;\n"})
        self.assertEqual(bad, [])

    def test_a_different_type_or_size_is_another_object(self):
        bad, _s = self.groups({"src/a.c": self.A, "src/b.c": "static u32* sBpTutaWork;\nvoid g(void) { sBpTutaWork = 0; }\n"})
        self.assertEqual(bad, [])
        t = "static u8 sBuf[%s];\nvoid f(void) { sBuf[0] = 1; }\n"
        bad, _s = self.groups({"src/a.c": t % "4", "src/b.c": t % "8"})
        self.assertEqual(bad, [])
        bad, _s = self.groups({"src/a.c": t % "4", "src/b.c": t % "4"})
        self.assertEqual([n for n, _k, _d, _r in bad], ["sBuf"])

    def test_comments_with_different_addresses_are_separate_objects(self):
        t = "static u32 sNextId = 1; // %s\nvoid f(void) { sNextId++; }\n"
        self.assertEqual(self.groups({"src/a.c": t % "007cc530", "src/b.c": t % "007cc51c"})[0], [])
        self.assertEqual(len(self.groups({"src/a.c": t % "007cc530", "src/b.c": t % "007cc530"})[0]), 1)

    def test_a_unit_and_its_parts_are_one_translation_unit(self):
        files = {"src/m.c": 'static u32 sTimer;\nvoid f(void) { sTimer = 1; }\n#include "../src/m_part.c"\n',
                 "src/m_part.c": "static u32 sTimer;\nvoid g(void) { sTimer = 2; }\n"}
        self.assertEqual(self.groups(files)[0], [])

    def test_a_function_prototype_is_no_static_object(self):
        t = "static int helper(int x);\nint helper(int x) { return x; }\nvoid f(void) { helper(1); }\n"
        self.assertEqual(self.groups({"src/a.c": t, "src/b.c": t})[0], [])

    def test_the_allowlist_waives_a_name_and_a_stale_line_fails(self):
        bad, stale = self.groups({"src/a.c": self.A, "src/b.c": self.A}, "sBpTutaWork | two retail units\n")
        self.assertEqual((bad, stale), ([], []))
        bad, stale = self.groups({"src/a.c": self.A}, "sBpTutaWork | two retail units\n")
        self.assertEqual((bad, stale), ([], ["sBpTutaWork"]))

    def test_the_gate_names_the_static_and_fails(self):
        root = tempfile.mkdtemp()
        write(root, "config/symbol_addrs.txt", "")
        write(root, "config/symbols_recovered.txt", "")
        write(root, "src/a.c", self.A)
        write(root, "src/b.c", self.A)
        out = io.StringIO()
        self.assertEqual(D.gate(Path(root), out), 1)
        self.assertIn("sBpTutaWork (BpTutaWork*)", out.getvalue())

    def test_the_tree_has_no_unlisted_duplicate_static_and_no_stale_line(self):
        self.assertEqual(D.static_name_dupes(), ([], []))


class ExternTwinTests(unittest.TestCase):
    """The same extern object declared twice in one translation unit (a .c, the .c parts it includes, their headers)."""

    def twins(self, files):
        root = tempfile.mkdtemp()
        for rel, text in files.items():
            write(root, rel, text, "\r\n")
        return [(unit, name, [f for f, _n in sites]) for unit, name, sites in D.extern_twins(Path(root))]

    def test_the_same_extern_twice_in_one_file(self):
        found = self.twins({"src/a.c": "extern u8 gSlot;\nvoid f(void) { gSlot = 1; }\nextern u8 gSlot;\n"})
        self.assertEqual(found, [("src/a.c", "gSlot", ["src/a.c", "src/a.c"])])

    def test_an_extern_in_the_unit_and_again_in_a_part_it_includes(self):
        files = {"src/a.c": 'extern u32 gTable[4];\n#include "../src/a_part.c"\n', "src/a_part.c": "extern u32 gTable[4];\n"}
        self.assertEqual(self.twins(files), [("src/a.c", "gTable", ["src/a.c", "src/a_part.c"])])

    def test_a_header_declaration_repeated_in_the_source(self):
        files = {"src/a.c": '#include "Kernel/k.h"\nextern f32 gHalfPi;\n', "include/Kernel/k.h": "extern f32 gHalfPi;\n"}
        self.assertEqual(self.twins(files), [("src/a.c", "gHalfPi", ["src/a.c", "include/Kernel/k.h"])])

    def test_the_same_extern_in_two_units_is_not_a_twin(self):
        files = {"src/a.c": "extern u8 gSlot;\n", "src/b.c": "extern u8 gSlot;\n"}
        self.assertEqual(self.twins(files), [])

    def test_comments_prototypes_and_vendor_trees_are_not_declarations(self):
        files = {"src/a.c": '#include "rw/rwcore.h"\nextern u8 gSlot;\n// extern u8 gSlot;\n/* extern u8 gSlot; */\n'
                            "extern void func_00100000(void);\nextern void func_00100000(void);\nextern RwGlobals rwGlobals;\n",
                 "include/rw/rwcore.h": "extern RwGlobals rwGlobals;\n",
                 "src/rw/lib.c": "extern u8 gX;\nextern u8 gX;\n"}
        self.assertEqual(self.twins(files), [])

    def test_a_line_comment_before_the_declaration_does_not_move_the_reported_line(self):
        root = tempfile.mkdtemp()
        write(root, "src/a.c", "// a long comment line\nextern u8 gSlot; // note\nextern u8 gSlot;\n")
        (unit, name, sites), = D.extern_twins(Path(root))
        self.assertEqual(sites, [("src/a.c", 2), ("src/a.c", 3)])

    def test_the_gate_fails_and_names_the_object_and_its_sites(self):
        root = tempfile.mkdtemp()
        write(root, "config/symbol_addrs.txt", "")
        write(root, "config/symbols_recovered.txt", "")
        write(root, "src/a.c", "extern u8 gSlot;\nextern u8 gSlot;\n")
        out = io.StringIO()
        self.assertEqual(D.gate(Path(root), out), 1)
        self.assertIn("1 extern object(s) declared more than once in one translation unit", out.getvalue())
        self.assertIn("src/a.c: gSlot at src/a.c:1, src/a.c:2", out.getvalue())

    def test_the_tree_declares_every_extern_once_per_unit(self):
        self.assertEqual(D.extern_twins(), [])


class ExternOwnerTests(unittest.TestCase):
    """A named extern declared in the .c files of two units, or in a .c while a header declares it: no owner header."""

    def gate(self, files, allow=None):
        root = tempfile.mkdtemp()
        for rel, text in files.items():
            write(root, rel, text, "\r\n")
        if allow is not None:
            write(root, D.EXTERN_OWNER_ALLOWLIST, allow)
        return D.extern_owner_gate(Path(root))

    def test_two_units_declaring_the_same_object_have_no_owner(self):
        found, stale = self.gate({"src/a.c": "extern f32 gGlow;\n", "src/b.c": "extern u32 gGlow;\n"})
        self.assertEqual(found, {"gGlow": ("cross", ["src/a.c", "src/b.c"])})
        self.assertEqual(stale, [])

    def test_one_unit_alone_is_fine_and_so_is_a_part_of_the_same_unit(self):
        files = {"src/a.c": 'extern f32 gGlow;\n#include "../src/a_part.c"\n', "src/a_part.c": "extern f32 gGlow;\n"}
        self.assertEqual(self.gate(files)[0], {})

    def test_a_header_declaration_is_the_owner_and_a_c_repeating_it_is_flagged(self):
        files = {"src/a.c": "extern f32 gPI;\n", "src/b.c": '#include "Kernel/k.h"\n', "include/Kernel/k.h": "extern f32 gPI;\n"}
        found, _stale = self.gate(files)
        self.assertEqual(found, {"gPI": ("header", ["src/a.c"])})

    def test_placeholders_and_prototypes_are_not_named_objects(self):
        files = {"src/a.c": "extern u32 DAT_007ce5d8;\nextern u8 iGpffffb598;\nextern u8 pcRam006971bc;\nextern void func_00100000(void);\n",
                 "src/b.c": "extern u32 DAT_007ce5d8;\nextern u8 iGpffffb598;\nextern u8 pcRam006971bc;\nextern void func_00100000(void);\n"}
        self.assertEqual(self.gate(files)[0], {})

    def test_a_vendor_header_is_no_owner_so_two_units_declaring_its_object_are_flagged(self):
        files = {"src/a.c": "extern RwGlobals rwGlobals;\n", "src/b.c": "extern RwGlobals rwGlobals;\n",
                 "include/rw/rwcore.h": "extern RwGlobals rwGlobals;\n"}
        self.assertEqual(list(self.gate(files)[0]), ["rwGlobals"])

    def test_the_allowlist_waives_a_name_and_a_stale_line_fails(self):
        files = {"src/a.c": "extern f32 gGlow;\n", "src/b.c": "extern f32 gGlow;\n"}
        self.assertEqual(self.gate(files, "gGlow | two retail types\n"), ({}, []))
        self.assertEqual(self.gate({"src/a.c": "extern f32 gGlow;\n"}, "gGlow | two retail types\n"), ({}, ["gGlow"]))

    def test_the_gate_names_the_object_and_fails(self):
        root = tempfile.mkdtemp()
        write(root, "config/symbol_addrs.txt", "")
        write(root, "config/symbols_recovered.txt", "")
        write(root, "src/a.c", "extern f32 gGlow;\n")
        write(root, "src/b.c", "extern f32 gGlow;\n")
        out = io.StringIO()
        self.assertEqual(D.gate(Path(root), out), 1)
        self.assertIn("gGlow (cross): src/a.c, src/b.c", out.getvalue())

    def test_the_tree_has_no_unlisted_object_without_an_owner_header(self):
        self.assertEqual(D.extern_owner_gate(), ({}, []))


class DefinitionTwinTests(unittest.TestCase):
    """The same non-static data object defined in two translation units."""

    def twins(self, files):
        root = tempfile.mkdtemp()
        for rel, text in files.items():
            write(root, rel, text, "\r\n")
        return D.definition_twins(Path(root))

    def test_a_scalar_an_array_and_a_table_defined_twice(self):
        a = "u32 gHeapCursor; // 007ce040\nHPad gPads[HPAD_PORT_MAX];\nconst u8 gTable[] =\n{\n    1, 2\n};\n"
        b = "u32 gHeapCursor;\nHPad gPads[HPAD_PORT_MAX];\nconst u8 gTable[] = {\n    1, 2\n};\n"
        self.assertEqual(self.twins({"src/a.c": a, "src/b.c": b}),
                         {"gHeapCursor": ["src/a.c", "src/b.c"], "gPads": ["src/a.c", "src/b.c"], "gTable": ["src/a.c", "src/b.c"]})

    def test_a_tentative_float_beside_an_initialised_definition(self):
        files = {"src/a.c": "f32 gPI = 3.14159274;\n", "src/b.c": "float gPI;\n"}
        self.assertEqual(self.twins(files), {"gPI": ["src/a.c", "src/b.c"]})

    def test_statics_externs_prototypes_locals_and_k_and_r_parameters_are_not_definitions(self):
        t = ("static u32 sA;\nextern u32 gB;\nvoid func_00100000(void);\ntypedef u32 Word;\n"
             "void f(slot)\nchar slot;\n{\n    u32 local;\n    local = 1;\n}\n")
        self.assertEqual(self.twins({"src/a.c": t, "src/b.c": t}), {})

    def test_every_declaration_line_of_a_multi_parameter_k_and_r_definition_is_a_parameter(self):
        t = "void f(slot, row, rowCount)\nchar slot;\nint row;\nint rowCount;\n{\n    row = 1;\n}\nu32 gAfter;\n"
        self.assertEqual(self.twins({"src/a.c": t, "src/b.c": t}), {"gAfter": ["src/a.c", "src/b.c"]})

    def test_a_unit_and_its_parts_are_one_definition(self):
        files = {"src/a.c": 'u32 gWork;\n#include "../src/a_part.c"\n', "src/a_part.c": "u32 gWork;\n"}
        self.assertEqual(self.twins(files), {})

    def test_placeholders_and_vendor_trees_are_ignored(self):
        files = {"src/a.c": "u32 LAB_00417fb0[];\nu32 gOnly;\n", "src/b.c": "u32 LAB_00417fb0[];\n", "src/rw/c.c": "u32 gOnly;\n"}
        self.assertEqual(self.twins(files), {})

    def test_the_gate_names_the_global_and_fails(self):
        root = tempfile.mkdtemp()
        write(root, "config/symbol_addrs.txt", "")
        write(root, "config/symbols_recovered.txt", "")
        write(root, "src/a.c", "u32 gHeapCursor;\n")
        write(root, "src/b.c", "u32 gHeapCursor;\n")
        out = io.StringIO()
        self.assertEqual(D.gate(Path(root), out), 1)
        self.assertIn("gHeapCursor: src/a.c, src/b.c", out.getvalue())

    def test_the_tree_defines_every_global_once(self):
        self.assertEqual(D.definition_twins(), {})


if __name__ == "__main__":
    unittest.main()
