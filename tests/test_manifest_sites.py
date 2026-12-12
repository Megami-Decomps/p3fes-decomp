"""Exact manifest site identity, manual approvals, guarded selectors and legacy review cells."""
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import manifest as MF
import manifest_convert as MC
import manifest_render as MR
import manifest_sites as MS


FILE = "src/a.c"
KEY = "F:Work.flags"


def raw(magic=(), named=(), key=KEY, ctx="mask"):
    return {"magic": {(FILE, n, c, key, ctx, v, 0) for n, c, v in magic},
            "named": {(FILE, n, c, key, ctx, how) for n, c, how in named}}


def enum(value, spelling, **fields):
    return MF.new_row("enum", "approved", "convert", family="WorkFlag", key=KEY, value=value, final=spelling, **fields)


def ref(n, c):
    return f"{FILE}:{n}:{c}"


def verify(rows, a, b, old, new, **kw):
    return MR.verify_sites(rows, a, b, ("approved", "manual"), old={FILE: old}, new={FILE: new}, **kw)


class ExactSites(unittest.TestCase):
    def test_missing_macro_record_does_not_consume_named_neighbor(self):
        old = "f(2, OLD, 4);\r\n"
        new = '#include "flags.h"\nf(GROUPED_MACRO, OLD, 4);\n'
        a = raw([(1, 3, 2), (1, 11, 4)], [(1, 6, "enum")])
        b = raw([(2, 23, 4)], [(2, 18, "enum")])
        self.assertEqual(verify([enum(2, "GROUPED_MACRO")], a, b, old, new), (1, []))
        self.assertEqual(MR.verify_sites.vanished, 1)
        # Equal AST naming kind is not evidence of equal spelling.
        _, bad = verify([enum(2, "GROUPED_MACRO")], a, b, old, new.replace("OLD", "BAD"))
        self.assertTrue(any("UNAPPROVED" in msg for msg in bad))

    def test_wrong_name_literal_or_deleted_statement_is_not_a_conversion(self):
        a = raw([(1, 3, 2)])
        for new, b in (("f(OTHER);", raw(named=[(1, 3, "enum")])), ("f(7);", raw()), ("", raw()), ("f(TWO + 1);", raw())):
            with self.subTest(new=new):
                count, bad = verify([enum(2, "TWO")], a, b, "f(2);", new)
                self.assertEqual(count, 0)
                self.assertTrue(any("not converted" in msg for msg in bad))

    def test_same_value_twice_at_different_positions(self):
        a = raw([(1, 3, 2), (2, 3, 2)])
        old = "f(2);\nf(2);"
        rows = [enum(2, "TWO", site_refs=[ref(1, 3)])]
        b = raw([(2, 3, 2)], [(1, 3, "enum")])
        self.assertEqual(verify(rows, a, b, old, "f(TWO);\nf(2);"), (1, []))
        swapped = raw([(1, 3, 2)], [(2, 3, "enum")])
        self.assertTrue(verify(rows, a, swapped, old, "f(2);\nf(TWO);")[1])

    def test_manual_split_follows_review_lines_and_keeps_null_numeric(self):
        review = "f(8);\ng(8);\nh(8);"
        old = "// intervening merge\n" + review
        row = MF.new_row("manual", "manual", "split", n="split", key=KEY, value=8,
                         locations={FILE: ["1:3", "2:3", "3:3"]},
                         resolved_split={ref(1, 3): {"final": "F"}, ref(2, 3): {"final": "G"}, ref(3, 3): {"final": None}})
        a, b = raw([(2, 3, 8), (3, 3, 8), (4, 3, 8)]), raw([(4, 3, 8)])
        new = "\nf(F);\ng(G);\nh(8);"
        self.assertEqual(verify([row], a, b, old, new, review={FILE: review}), (2, []))
        self.assertTrue(verify([row], a, b, old, new.replace("f(F)", "f(G)"), review={FILE: review})[1])
        self.assertTrue(verify([row], a, b, old, new, review={FILE: review.replace("g(8)", "x(8)")})[1])
        self.assertTrue(verify([row], a, raw(), old, new.replace("h(8)", "h(H)"), review={FILE: review})[1])

    def test_exact_review_token_and_legacy_hash(self):
        row = enum(2, "TWO", site_refs=[ref(1, 3)], site_tokens=["0x2"])
        a = raw([(1, 3, 2)])
        row["sites"] = {"n": 1, "hash": MF.site_hash([f"{FILE}|{KEY}|mask|0|2"])}
        self.assertEqual(verify([row], a, raw(), "f(0x2);", "f(TWO);"), (1, []))
        self.assertTrue(verify([row], a, raw(), "f(2);", "f(TWO);")[1])

    def test_manual_without_coordinates_never_approves_a_whole_key(self):
        row = MF.new_row("manual", "manual", "note", n="hand", key=KEY, value=8, final="EIGHT")
        a, b = raw([(1, 3, 8)]), raw()
        for refs in ({}, {"literalSites": [ref(1, 4)]}, {"site_locs": [ref(1, 3)] * 2}):
            self.assertTrue(verify([dict(row, **refs)], a, b, "f(8);", "f(EIGHT);")[1])
        self.assertEqual(verify([dict(row, literalSites=[ref(1, 3)])], a, b, "f(8);", "f(EIGHT);"), (1, []))
        self.assertTrue(verify([dict(row, key="F:Other.flags", site_refs=[ref(1, 3)])], a, b, "f(8);", "f(EIGHT);")[1])

    def test_mask_comparison_mirrors_both_sides_even_when_rhs_not_in_census(self):
        old = "if ((x & 3) == 3) {}"
        a = raw([(1, 10, 3)])
        rows = [enum(3, "MASK", expression="(A | B)")]
        for rhs in ("(A|B)", "(A|WRONG)", "3"):
            new = "if ((x & (A | B)) ==\n   " + rhs + ") {}"
            count, bad = verify(rows, a, raw(), old, new)
            if rhs == "(A|B)":
                self.assertEqual((count, bad), (1, []))
            else:
                self.assertTrue(bad)
        self.assertTrue(verify([enum(1, "A"), enum(2, "B")], a, raw(), old, "if ((x & (A|B)) == (A|B)) {}")[1])

    def test_width_complements_grouping_and_same_line_changes(self):
        old = "f(0xfffe, (1), 2U, 3);"
        new = "f((u16)~BIT, (ONE), (u32)TWO, (A|B));"
        rows = [enum(0xfffe, "(u16)~BIT"), enum(1, "ONE"), enum(2, "TWO"), enum(3, "A | B")]
        a = raw([(1, 3, 0xfffe), (1, 11, 1), (1, 16, 2), (1, 20, 3)])
        self.assertEqual(verify(rows, a, raw(), old, new), (4, []))
        self.assertTrue(verify(rows, a, raw(), old, new.replace("u16", "u8"))[1])

    def test_anon_key_moves_only_with_its_declaration(self):
        h = "include/flags.h"
        key = f"F:State::(anonymous at {h}:1:1).flags"
        a = raw([(1, 3, 2)], key=key)
        b = raw([(1, 3, 2)], key=key.replace(":1:1)", ":2:1)"))
        old = {FILE: "f(2);", h: "struct { int flags; };"}
        new = {FILE: "f(2);", h: "#define A 1\n" + old[h]}
        self.assertEqual(MR.verify_sites([], a, b, old=old, new=new), (0, []))
        self.assertTrue(MR.verify_sites([], a, b, old=old, new=old)[1])

    def test_coordinate_hash_changes_when_an_ordinal_stays_the_same(self):
        a = raw([(1, 3, 2)])
        row = enum(2, "TWO")
        lines, _ = MS.Index(a).select(row, coordinates=True)
        row["sites"] = {"n": 1, "hash": MF.site_hash(lines), "format": "coordinates"}
        self.assertEqual(verify([row], a, raw(), "f(2);", "f(TWO);"), (1, []))
        self.assertTrue(verify([row], raw([(1, 4, 2)]), raw(), "g( 2);", "g( TWO);")[1])


RULES = r"""family sounds
  values: SND_A=2, SND_B=3
  include: sound.h
rule sound-bank
  family: sounds
  kind: call
  files: ^src/a\.c$
  calls: play:1
  argpat: 0 ^BANK$
  func: ui
  evidence: Only the UI bank.
"""


class ScopeAndReview(unittest.TestCase):
    def convert(self, cells):
        header = MC.ENUM_DIALECTS["e2"][0]
        body = [["NAME", "Sounds", "A:play:1", "REJECTED", value, "HIGH", "ACCEPT-HIGH", final, "HIGH", "", "", "code", "1",
                 "sound-bank  [sound-bank=1]"] for value, final in cells]
        with patch.object(MC, "read_sheet", return_value=([], header, body)):
            return MC.convert_enum_review("test.tsv", "e2", rules=MC.split_rule_records(RULES))

    def test_e2_prose_range_truncation_and_duplicate_coverage(self):
        rows = self.convert([("2 .. 3", "existing SND_*"), ("2, 0x~", "existing SND_*"), ("3", "existing SND_B"), ("4", "existing SND_*")])
        self.assertEqual([(r["final"], r["value"]) for r in rows if r["status"] == "approved"], [("SND_A", 2), ("SND_B", 3)])
        self.assertEqual([r["status"] for r in rows[2:]], ["held", "superseded", "held"])
        self.assertEqual(rows[2]["review_cells"]["value"], "2, 0x~")
        self.assertFalse(MC.coverage(MF.Manifest(rows=rows), "test.tsv", 4))
        self.assertFalse(MF.Manifest(rows=rows).problems())

    def test_file_function_and_argument_scope_on_both_sides_of_check(self):
        row, = self.convert([("2", "existing SND_*")])
        old = "void ui(void) {\nplay(BANK, 2);\nplay(ELSE, 2);\n}\nvoid other(void) {\nplay(BANK, 2);\n}"
        a = raw([(2, 12, 2), (3, 12, 2), (6, 12, 2)], key="A:play:1", ctx="arg")
        b = raw([(3, 12, 2), (6, 12, 2)], [(2, 12, "enum")], key="A:play:1", ctx="arg")
        self.assertEqual(row["scope"], r"^src/a\.c$")
        self.assertIn("argpat:", row["scope_rules"][0])
        self.assertNotEqual(row["id"], MF.identity(dict(row, scope_rules=[RULES.replace("BANK", "ELSE")])))
        self.assertEqual(verify([row], a, b, old, old.replace("2", "SND_A", 1)), (1, []))
        self.assertTrue(verify([row], a, raw(), old, old.replace("2", "SND_A"))[1])

    def test_legacy_manifest_rule_text_without_a_converter(self):
        row = MF.new_row("enum", "approved", "convert", family="sounds", key="A:play:1", value=2, final="SND_A", rule="sound-bank")
        rule = MF.new_row("rule", "approved", "define", name="sound-bank", text=MC.split_rule_records(RULES)["rule", "sound-bank"])
        old = "void ui(void) {\nplay(ELSE, 2);\n}"
        a = raw([(2, 12, 2)], key="A:play:1", ctx="arg")
        self.assertEqual(verify([row, rule], a, a, old, old), (0, []))

    def test_duplicate_family_value_is_not_first_name_wins(self):
        fam = MF.new_row("family", "approved", "define", name="f", text="family f\n  values: GENUS=1, RESET=1\n  include: flags.h")
        result = MR.render(MF.Manifest(rows=[fam]), Path(__file__).resolve().parents[1])
        self.assertFalse(result.ok())
        self.assertIn("duplicate value", result.report())

    def test_receiver_regex_does_not_replace_another_struct_or_receiver(self):
        rule = "rule work\n  kind: flagbits\n  family: work\n  recv: ^w->$\n  evidence: Reviewed Work only."
        row = enum(2, "BIT", scope_rules=[rule])
        old = "w->flags & 2;\nx->flags & 2;"
        a = raw([(1, 12, 2), (2, 12, 2)])
        self.assertEqual(verify([row], a, raw([(2, 12, 2)]), old, old.replace("2", "BIT", 1)), (1, []))
        self.assertTrue(verify([row], raw([(1, 12, 2)], key="F:Other.flags"), raw(), old, old.replace("2", "BIT"))[1])
