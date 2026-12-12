#!/usr/bin/env python3
"""tools/magic_dossier.py: classes and tiers, the dossier of a key (histogram, peers, field comment, sites, callers), the proposal skeleton in the
r2-*-enums.tsv format and the draft config/enum_rules.txt records, on a synthetic tree with a hand-made census."""

import contextlib
import io
import re
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import enum_sites as E  # noqa: E402
import magic_dossier as M  # noqa: E402
import readability as R  # noqa: E402

HEADER = """\
#ifndef FOO_H
#define FOO_H
typedef enum FooKind {
    FOO_KIND_NONE = 0,
    FOO_KIND_RUN = 3,
    FOO_KIND_STOP = 7,
    FOO_KIND_JUMP = 0x20,
    FOO_KIND_DASH
} FooKind;
#define FOO_FLAG_A 0x1
#define FOO_FLAG_B (1 << 5)
#define FOO_MASK_AB (FOO_FLAG_A | FOO_FLAG_B)
#define FOO_MASK_LONG 0x10 | \\
    0x400
typedef struct FooWork {
    /* The kind the task is in. */
    /* Set by fooStart. */
    u16 state;          // 0x00
    u32 flags;          // 0x04 bit 5: dashing
    s32 pad;
} FooWork;
void fooStart(FooWork *work, s32 kind);
void fooDraw(s32 x, s32 y);
#endif
"""

SOURCE = """\
#include "foo.h"

// FUN_00100000
void fooUpdate(FooWork *work, FooWork *other)
{
    if (work->state == 3) {
        fooStart(work, 7);
    }
    switch (work->state) {
    case 7:
        break;
    case 0x20:
        break;
    case FOO_KIND_RUN:
        break;
    }
    work->flags |= 0x20;
    work->flags &= 0xfff7;
    if (other->flags & 0x400) {
        fooDraw(10, 20);
    }
}

// FUN_00100100
void fooMain(FooWork *work)
{
    fooUpdate(work, work);
    fooStart(work, 7);
    fooStart(work, 9);
    fooStart(work, FOO_KIND_RUN);
    if (work->state == 7) {
    }
}
"""


def lines_of(text, needle):
    return [i for i, ln in enumerate(text.splitlines(), 1) if needle in ln]


def raw_for(src_text):
    """A hand-made census of SOURCE: the records readability.py would write for the literals above."""
    raw = {k: set() for k in R.CATS_SITE}
    rel = "src/Battle/btlFoo.c"

    def col(line, needle):
        return src_text.splitlines()[line - 1].index(needle) + 1

    def magic(needle_line, needle, key, ctx, val):
        for ln in lines_of(src_text, needle_line):
            raw["magic"].add((rel, ln, col(ln, needle), key, ctx, val, 0))

    magic("work->state == 3", "3", "F:FooWork.state", "cmp", 3)
    magic("case 7:", "7", "F:FooWork.state", "case", 7)
    magic("case 0x20:", "0x20", "F:FooWork.state", "case", 0x20)
    magic("work->state == 7", "7", "F:FooWork.state", "cmp", 7)
    magic("fooStart(work, 7);", "7", "A:fooStart:1", "arg", 7)
    magic("fooStart(work, 9);", "9", "A:fooStart:1", "arg", 9)
    magic("work->flags |= 0x20", "0x20", "F:FooWork.flags", "mask", 0x20)
    magic("work->flags &= 0xfff7", "0xfff7", "F:FooWork.flags", "mask", 0xfff7)
    magic("other->flags & 0x400", "0x400", "F:FooWork.flags", "mask", 0x400)
    ln = lines_of(src_text, "case FOO_KIND_RUN:")[0]
    raw["named"].add((rel, ln, col(ln, "FOO_KIND_RUN"), "F:FooWork.state", "case", "enum"))
    ln = lines_of(src_text, "fooStart(work, FOO_KIND_RUN)")[0]
    raw["named"].add((rel, ln, col(ln, "FOO_KIND_RUN"), "A:fooStart:1", "arg", "enum"))
    # functions: (rel, line, col, name, first line, last line, documented)
    lines = src_text.splitlines()
    start = lines_of(src_text, "void fooUpdate")[0]
    end = lines_of(src_text, "// FUN_00100100")[0] - 2
    raw["fn_def"].add((rel, start, 6, "fooUpdate", start, end, 0))
    start2 = lines_of(src_text, "void fooMain")[0]
    raw["fn_def"].add((rel, start2, 6, "fooMain", start2, len(lines), 0))
    fl = lines_of(HEADER, "u16 state;")[0]
    raw["field"].add(("include/Battle/btlFoo.h", fl, 9, "FooWork", "state", 2))
    raw["field"].add(("include/Battle/btlFoo.h", fl + 1, 9, "FooWork", "flags", 4))
    return raw


class DossierCase(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.root = Path(cls.tmp.name)
        (cls.root / "src" / "Battle").mkdir(parents=True)
        (cls.root / "include" / "Battle").mkdir(parents=True)
        (cls.root / "config").mkdir()
        (cls.root / "include" / "Battle" / "btlFoo.h").write_text(HEADER, encoding="latin-1", newline="")
        (cls.root / "src" / "Battle" / "btlFoo.c").write_text(SOURCE, encoding="latin-1", newline="")
        cls.saved = (M.REPO, M.entity_of, R.REPO)
        M.REPO = R.REPO = cls.root
        M.entity_of = lambda rel: rel
        M._TEXT.clear()
        cls.raw = raw_for(SOURCE)
        cls.protos = M.prototypes({"fooStart", "fooDraw"})
        cls.keys = {k["key"]: k for k in M.build_keys(cls.raw, min_sites=2, protos=cls.protos)}
        cls.fidx = M.FnIndex(cls.raw)
        cls.enums = M.EnumIndex()

    @classmethod
    def tearDownClass(cls):
        M.REPO, M.entity_of, R.REPO = cls.saved
        M._TEXT.clear()
        cls.tmp.cleanup()

    def dossier(self, key, **kw):
        return M.dossier(self.keys[key], self.raw, self.fidx, self.enums, self.protos, **kw)


class ClassTests(unittest.TestCase):
    def kr(self, key, ctx, vals=(3, 4, 5)):
        return {"key": key, "kind": key[0], "ctxs": {ctx: 9}, "vals": [(v, 1) for v in vals]}

    def test_classes_and_tiers_follow_the_inventory_rules(self):
        cases = [("F:BtlUnit.charId", "case", "game-id", "src/Battle/btlSupport.c", "A"),
                 ("F:BtlAction.activeFlags", "mask", "flag-mask", "src/Battle/btlAction.c", "A"),
                 ("F:BcmWork.flags", "mask", "flag-mask", "src/Main/Battle/Cmd/bcm_main.c", "B"),
                 ("F:CampMenuWork.state", "case", "state-enum", "src/Camp/h_camp.c", "B"),
                 ("F:CampMenuWork.state", "case", "state-enum", "src/Kosaka/k_foo.c", "A"),        # B classes are A in gameplay units
                 ("A:bpTexGetFrame:1", "arg", "sprite-index", "src/Main/Battle/Panel/bcm_panel.c", "C"),
                 ("A:h_permixefcStartTransition:10", "arg", "timing-count", "src/Camp/h_camp.c", "C"),
                 ("A:datApplySaveChunk:0", "arg", "save-chunk-id", "src/Main/g_data.c", "A"),
                 ("F:MtScene.fldMinorId", "cmp", "field-map-id", "src/Kosaka/k_support.c", "A"),
                 ("C:datCalcRand", "ord", "chance-percent", "src/Battle/btlSupport.c", "A"),
                 ("A:datGetFlag:0", "arg", "game-flag-id", "src/Kosaka/k_support.c", "A")]
        for key, ctx, want_cls, unit, want_tier in cases:
            cls, _what = M.classify(self.kr(key, ctx), {"datGetFlag": ["bit"], "h_permixefcStartTransition": [None] * 10 + ["endFrame"]})
            self.assertEqual(cls, want_cls, key)
            self.assertEqual(M.tier_of(cls, unit), want_tier, key)

    def test_a_callee_argument_is_classified_by_the_prototype_parameter_name(self):
        cls, _ = M.classify(self.kr("A:someCall:2", "arg"), {"someCall": [None, None, "skillId"]})
        self.assertEqual(cls, "game-id")
        cls, _ = M.classify(self.kr("A:someCall:2", "arg"), {})
        self.assertEqual(cls, "arg-other")

    def test_every_class_classify_can_return_is_in_the_table(self):
        import inspect
        returned = set(re.findall(r'return "([a-z-]+)"', inspect.getsource(M.classify)))
        self.assertTrue(returned <= set(M.CLASS_TABLE), returned - set(M.CLASS_TABLE))
        self.assertTrue(set(M.CLASS_TABLE) <= returned, set(M.CLASS_TABLE) - returned)
        self.assertTrue(M.A_CLASSES | M.B_CLASSES <= set(M.CLASS_TABLE))

    def test_key_family(self):
        self.assertEqual([M.key_family(k) for k in ("F:BtlUnit.charId", "A:datGetFlag:0", "L:fn:local", "G:gBtl", "C:datCalcRand")],
                         ["BtlUnit", "datGetFlag", "fn", "gBtl", "datCalcRand"])

    def test_flag_bits_of_masks_and_complements(self):
        self.assertEqual(M.bits_of(0x20), [5])
        self.assertEqual(M.bits_of(0x30), [4, 5])
        self.assertEqual(M.bits_of(0xfff7), [3])                  # a u16 clear mask
        self.assertEqual(M.bits_of(0xfffeffff), [16])             # a u32 clear mask
        self.assertEqual(M.bits_of(0xf0), [4, 5, 6, 7])           # a byte mask is not guessed to be a complement

    def test_constant_expressions(self):
        env = {"A": 1, "B": 0x20}
        self.assertEqual(M.eval_const("1 << 5", env), 32)
        self.assertEqual(M.eval_const("(A | B)", env), 0x21)
        self.assertEqual(M.eval_const("0x10u", env), 16)
        self.assertEqual(M.eval_const("(u32)0x80000000", env), 0x80000000)
        self.assertIsNone(M.eval_const("sizeof(int)", env))
        self.assertIsNone(M.eval_const("UNKNOWN + 1", env))
        self.assertIsNone(M.eval_const("__import__('os')", env))


class CensusTests(DossierCase):
    def test_keys_are_built_from_the_census_records(self):
        self.assertEqual(set(self.keys), {"F:FooWork.state", "F:FooWork.flags", "A:fooStart:1"})
        s = self.keys["F:FooWork.state"]
        # the OWNER is the file that defines FooWork (the shared rule of tools/magic_owner.py, the one readability.py's ratchet uses), not the busiest unit
        self.assertEqual((s["n"], s["nvals"], s["unit"], s["main_unit"]), (4, 3, "include/Battle/btlFoo.h", "src/Battle/btlFoo.c"))
        self.assertEqual(dict(s["vals"]), {3: 1, 7: 2, 0x20: 1})
        self.assertEqual(s["ctxs"], {"cmp": 2, "case": 2})
        self.assertEqual(len(s["named"]), 1)
        self.assertEqual((s["class"], s["tier"], s["group"]), ("state-enum", "A", "battle"))     # a src/Battle unit: gameplay, so tier A
        # a key under the census threshold of literal sites is not flagged
        self.assertEqual({k["key"] for k in M.build_keys(self.raw, min_sites=5, protos=self.protos)}, set())
        self.assertEqual({k["key"] for k in M.build_keys(self.raw, min_sites=4, protos=self.protos)}, {"F:FooWork.state"})

    def test_prototype_parameter_names(self):
        self.assertEqual(self.protos["fooStart"], ["work", "kind"])
        self.assertEqual(self.protos["fooDraw"], ["x", "y"])
        cls, _ = M.classify(self.keys["A:fooStart:1"], self.protos)
        self.assertEqual(cls, "arg-other")                         # `kind` of a call argument: neither a flag nor an id by name

    def test_enclosing_function(self):
        ln = lines_of(SOURCE, "work->flags |= 0x20")[0]
        self.assertEqual(self.fidx.at("src/Battle/btlFoo.c", ln), "fooUpdate")
        ln = lines_of(SOURCE, "fooStart(work, 9)")[0]
        self.assertEqual(self.fidx.at("src/Battle/btlFoo.c", ln), "fooMain")
        self.assertIsNone(self.fidx.at("src/Battle/btlFoo.c", 1))
        self.assertIsNone(self.fidx.at("src/Nowhere.c", 5))


class EnumIndexTests(DossierCase):
    def test_enumerators_and_macros_with_values(self):
        n = self.enums.names
        self.assertEqual((n["FOO_KIND_RUN"][0], n["FOO_KIND_STOP"][0], n["FOO_KIND_JUMP"][0], n["FOO_KIND_DASH"][0]), (3, 7, 0x20, 0x21))
        self.assertEqual(n["FOO_KIND_RUN"][1:3], ("FooKind", "include/Battle/btlFoo.h"))
        self.assertEqual((n["FOO_FLAG_A"][0], n["FOO_FLAG_B"][0], n["FOO_MASK_AB"][0], n["FOO_MASK_LONG"][0]), (1, 0x20, 0x21, 0x410))
        self.assertEqual(n["FOO_FLAG_B"][1], "FOO_FLAG_")
        self.assertIn("FOO_", self.enums.groups)               # the first-word family too

    def test_candidates_need_the_right_shape_and_a_shared_word(self):
        vals = [3, 7, 0x20]
        got = self.enums.candidates(vals, {"foo", "work", "state"})
        self.assertEqual(got[0][0], "FooKind")                 # 3 of 3 values and the word `foo`
        flags = self.enums.candidates([1, 0x20], {"foo", "work", "flag"}, flag=True)
        self.assertEqual(flags[0][0], "FOO_FLAG_")             # power-of-two members only for a flag word
        self.assertNotIn("FooKind", [g for g, *_ in flags])
        self.assertEqual(self.enums.candidates([5000], {"x"}), [])


class DossierTests(DossierCase):
    def test_histogram_peers_field_and_functions(self):
        d = self.dossier("F:FooWork.state")
        self.assertEqual((d["class"], d["sites"], d["nvalues"]), ("state-enum", 4, 3))
        self.assertEqual([(h["value"], h["sites"]) for h in d["histogram"]], [(7, 2), (3, 1), (0x20, 1)])
        self.assertEqual(d["peers"]["FOO_KIND_RUN"]["value"], 3)
        self.assertEqual(d["peers"]["FOO_KIND_RUN"]["group"], "FooKind")
        self.assertEqual([h["named_by"] for h in d["histogram"]], [[], ["FOO_KIND_RUN"], []])      # value 3 is already named at another site
        self.assertEqual(d["candidates"][0]["group"], "FooKind")
        self.assertEqual(dict(d["enclosing"]), {"fooUpdate": 3, "fooMain": 1})
        rel, line, text, above = d["field"]
        self.assertEqual((rel, text), ("include/Battle/btlFoo.h", "u16 state;          // 0x00"))
        self.assertIn("The kind the task is in.", above)
        self.assertIn("Set by fooStart.", above)

    def test_sample_sites_carry_three_lines_each_way_and_the_function(self):
        d = self.dossier("F:FooWork.flags", nsites=1)
        s = [x for x in d["samples"] if x["value"] == 0x20][0]
        self.assertEqual(s["function"], "fooUpdate")
        self.assertEqual(len(s["context"]), 7)
        self.assertEqual(s["context"][3][0], s["line"])
        self.assertIn("work->flags |= 0x20", s["context"][3][1])

    def test_callee_key_has_the_prototype_and_its_definition(self):
        d = self.dossier("A:fooStart:1")
        self.assertEqual(d["callee"]["params"], ["work", "kind"])
        self.assertIsNone(d["callee"]["defined"])              # declared only in the header
        self.assertEqual(d["histogram"][0]["value"], 7)
        self.assertEqual(d["peers"]["FOO_KIND_RUN"]["sites"], 1)

    def test_callers_of_the_functions_at_the_sites(self):
        got = M.callers_of(["fooUpdate"], self.fidx)
        self.assertEqual(got["fooUpdate"], [("fooMain", 1)])
        d = self.dossier("F:FooWork.flags", with_callers=True)
        self.assertEqual(d["called_from"]["fooUpdate"], [("fooMain", 1)])

    def test_the_text_dossier_has_every_section(self):
        text = M.render(self.dossier("F:FooWork.state"), "family x\nrule y")
        for want in ("== F:FooWork.state ==", "class state-enum", "values (histogram):", "peers (names already written", "functions at the sites:",
                     "sites (+-3 lines):", "proposal skeleton", "draft config/enum_rules.txt records", "family x"):
            self.assertIn(want, text)
        self.assertIn("The kind the task is in.", text)


class SkeletonTests(DossierCase):
    def test_rows_are_seven_columns_and_split_existing_from_todo(self):
        rows = self.dossier("F:FooWork.state")["skeleton"]
        self.assertTrue(all(len(r) == 7 for r in rows))
        by_value = {r[3]: r for r in rows}
        self.assertEqual(by_value["3"][:5], ("FooKind", "F:FooWork.state", "FOO_KIND_RUN", "3", "existing"))
        self.assertEqual(by_value["7"][2:5], ("TODO_7", "7", "todo"))
        self.assertEqual(by_value["0x20"][2], "TODO_0x20")
        self.assertIn("2 site(s)", by_value["7"][5])

    def test_a_flag_word_gets_one_row_per_bit_and_complements_clear_their_bit(self):
        rows = self.dossier("F:FooWork.flags")["skeleton"]
        bits = {r[1].rsplit(" ", 1)[1]: r for r in rows}
        self.assertEqual(sorted(bits, key=int), ["3", "5", "10"])           # 0x20, 0xfff7 clears bit 3, 0x400
        self.assertEqual(bits["5"][2:5], ("TODO_0x20", "0x20", "todo"))
        self.assertEqual(bits["3"][3:5], ("0x8", "todo"))
        self.assertIn("1 alone", bits["3"][5])

    def test_the_row_limit_leaves_a_comment_row(self):
        rows = self.dossier("F:FooWork.state", max_rows=2)["skeleton"]
        self.assertEqual(len(rows), 3)
        self.assertEqual(rows[-1][0], "#")
        self.assertIn("1 more value(s) of 3", rows[-1][5])

    def test_skeleton_rows_read_back_in_enum_sites_check(self):
        d = self.dossier("F:FooWork.state")
        tsv = self.root / "sk.tsv"
        tsv.write_text("# header\n" + "\n".join("\t".join(r) for r in d["skeleton"]) + "\n", encoding="utf-8")
        rows = E.read_proposal_rows(str(tsv))
        self.assertEqual(len(rows), 3)
        self.assertEqual({r["confidence"] for r in rows}, {"existing", "todo"})
        self.assertEqual(rows[0]["key"], "F:FooWork.state")
        self.assertTrue(all(r["confidence"] not in ("high", "medium") for r in rows))      # unreviewed: --check skips them


class RuleDraftTests(DossierCase):
    def records(self, key):
        d = self.dossier(key)
        return M.rule_draft(self.keys[key], d)

    def test_a_member_key_drafts_a_family_and_scoped_rules(self):
        text = self.records("F:FooWork.state")
        fams, rules, problems = E.parse_rule_text(text, "draft")
        self.assertEqual(problems, [])
        self.assertEqual([f["name"] for f in fams], ["fooworkstate"])
        self.assertEqual(fams[0]["enum"], ("include/Battle/btlFoo.h", "FooKind"))
        self.assertEqual([r["kind"] for r in rules], ["cmp", "assign"])
        r = rules[0]
        self.assertEqual(r["names"], ["state"])
        self.assertEqual(r["recv"], r"(?:work)->$")
        self.assertEqual(r["files"], r"^src/Battle/btlFoo\.c$")
        self.assertEqual(r["func"], "fooMain|fooUpdate")
        for rx in (r["recv"], r["files"], r["func"]):
            re.compile(rx)

    def test_a_flag_member_drafts_a_flagbits_rule_with_both_receivers(self):
        fams, rules, problems = E.parse_rule_text(self.records("F:FooWork.flags"), "draft")
        self.assertEqual(problems, [])
        self.assertEqual([r["kind"] for r in rules], ["flagbits"])
        self.assertEqual(rules[0]["member"], "flags")
        self.assertEqual(rules[0]["recv"], r"(?:other|work)->$")
        self.assertTrue(fams[0]["compose"])

    def test_a_call_key_drafts_a_call_rule_without_file_guards(self):
        fams, rules, problems = E.parse_rule_text(self.records("A:fooStart:1"), "draft")
        self.assertEqual(problems, [])
        self.assertEqual(rules[0]["kind"], "call")
        self.assertEqual(rules[0]["calls"], [("fooStart", 1)])
        self.assertNotIn("files", rules[0])

    def test_a_draft_is_refused_until_the_evidence_is_written(self):
        fams, rules, problems = E.parse_rule_text(self.records("A:fooStart:1"), "draft")
        saved = (E.RULE_FILE, E.RULE_LINES.copy())
        try:
            msgs = E.validate_rules(rules, {rules[0]["family"]: object()}, set())
        finally:
            E.RULE_LINES.clear()
            E.RULE_LINES.update(saved[1])
        self.assertTrue(any("evidence is a sentence" in m for m in msgs), msgs)


class CliTests(DossierCase):
    def run_main(self, *argv):
        raw = self.root / "raw.json"
        R.save_raw(raw, self.raw, 1)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = M.main(["--raw", str(raw)] + list(argv))
        return rc, out.getvalue()

    def test_list_filters_and_the_accept_lines(self):
        rc, text = self.run_main("--list")
        self.assertEqual(rc, 0)
        self.assertEqual(len([ln for ln in text.splitlines() if ln.startswith(("F:", "A:"))]), 3)    # state 4 sites, flags 3, fooStart:1 3
        rc, text = self.run_main("--list", "--class", "flag-mask")
        self.assertIn("F:FooWork.flags", text)
        self.assertNotIn("F:FooWork.state", text)
        rc, text = self.run_main("--list", "--tier", "C")
        self.assertIn("0 key(s)", text)
        rc, text = self.run_main("--list", "--class", "flag-mask", "--accept-lines", "bits nobody names", "--reviewer", "r5tools1")
        self.assertEqual(text.strip(), "F:FooWork.flags | bits nobody names | r5tools1")

    def test_accepted_keys_are_marked(self):
        (self.root / "config" / "magic_accepted.txt").write_text("F:FooWork.flags | the bits are the art's decision | owner\n", encoding="utf-8")
        try:
            rc, text = self.run_main("--list")
            self.assertRegex(text, r"F:FooWork.flags .*ACCEPTED")
            rc, text = self.run_main("--list", "--accept-lines", "x")
            self.assertNotIn("F:FooWork.flags", text)           # already listed
            rc, text = self.run_main("F:FooWork.flags", "--sites", "1")
            self.assertIn("ACCEPTED as numeric", text)
        finally:
            (self.root / "config" / "magic_accepted.txt").unlink()

    def test_dossier_family_skeleton_rule_and_json(self):
        sk, js = self.root / "out.tsv", self.root / "out.json"
        rc, text = self.run_main("--family", "FooWork", "--rule", "--skeleton", str(sk), "--json", str(js), "--sites", "1")
        self.assertEqual(rc, 0)
        self.assertIn("== F:FooWork.state ==", text)
        self.assertIn("== F:FooWork.flags ==", text)
        self.assertIn("rule fooworkstate-cmp", text)
        body = [ln for ln in sk.read_text(encoding="utf-8").splitlines() if not ln.startswith("#")]
        self.assertTrue(body and all(len(ln.split("\t")) == 7 for ln in body))
        import json
        self.assertEqual({d["key"] for d in json.loads(js.read_text(encoding="utf-8"))}, {"F:FooWork.state", "F:FooWork.flags"})

    def test_a_missing_key_is_reported(self):
        rc, text = self.run_main("F:Nothing.here")
        self.assertEqual(rc, 1)

    def test_classes_table(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            self.assertEqual(M.main(["--classes"]), 0)
        for c in M.CLASS_TABLE:
            self.assertIn(c, out.getvalue())


class CensusStampTests(unittest.TestCase):
    """The census cache is trusted by what it was made from, not by its path (speedrev 3A.1)."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "src").mkdir()
        (self.root / "include").mkdir()
        (self.root / "tools").mkdir()
        (self.root / "src" / "a.c").write_text("int a;\n", encoding="latin-1")
        (self.root / "include" / "a.h").write_text("extern int a;\n", encoding="latin-1")
        self.raw = {k: set() for k in R.CATS_SITE}
        self.path = self.root / "census.json"

    def tearDown(self):
        self.tmp.cleanup()

    def test_the_stamp_covers_sources_headers_arms_and_libclang(self):
        s1 = R.census_stamp(self.root)
        self.assertEqual(s1["arms"], list(R.STAMP_ARMS))
        self.assertEqual(sorted(R.STAMP_ARMS), ["-DNON_MATCHING", "plain"])    # both preprocessing arms
        self.assertIn("libclang", s1["libclang"])
        self.assertEqual(R.stamp_problems(s1, R.census_stamp(self.root)), [])
        (self.root / "include" / "a.h").write_text("extern long a;\n", encoding="latin-1")
        s2 = R.census_stamp(self.root)
        self.assertNotEqual(s1["include"], s2["include"])
        self.assertEqual(s1["src"], s2["src"])
        self.assertTrue(any("include/" in p for p in R.stamp_problems(s1, s2)))
        (self.root / "src" / "a.c").write_text("int a = 1;\n", encoding="latin-1")
        self.assertTrue(any("src/" in p for p in R.stamp_problems(s1, R.census_stamp(self.root))))
        s3 = dict(s2, arms=["plain"])
        self.assertTrue(any("arms" in p for p in R.stamp_problems(s2, s3)))
        s4 = dict(s2, libclang="libclang 17.0.0 (1 bytes)")
        self.assertTrue(any("libclang" in p for p in R.stamp_problems(s2, s4)))

    def test_a_census_of_another_tree_is_refused_a_given_file_and_remade_for_the_cache(self):
        R.save_raw(self.path, self.raw, 3, R.census_stamp(self.root))
        raw, units = R.load_raw(self.path, check=True, current=R.census_stamp(self.root))
        self.assertEqual(units, 3)
        (self.root / "src" / "a.c").write_text("int a = 2;\n", encoding="latin-1")
        with self.assertRaises(R.StaleCensus):
            R.load_raw(self.path, check=True, current=R.census_stamp(self.root))
        R.load_raw(self.path, check=True, allow_stale=True, current=R.census_stamp(self.root))     # warns, does not raise
        saved = (M.REPO, R.REPO, R.RAW_CACHE)
        try:
            M.REPO = R.REPO = self.root
            with self.assertRaises(SystemExit) as ctx:
                M.load_census(str(self.path))
            self.assertIn("not the census of this tree", str(ctx.exception))
            self.assertIsNotNone(M.load_census(str(self.path), allow_stale=True))
            # the default cache: stale -> a fresh census (here a stub), written with the current stamp unless write_cache is False
            R.RAW_CACHE = self.root / "cache.json"
            R.save_raw(R.RAW_CACHE, self.raw, 1, R.census_stamp(self.root))
            (self.root / "include" / "a.h").write_text("extern short a;\n", encoding="latin-1")
            calls = []
            old_extract = R.extract
            R.extract = lambda jobs, only: (calls.append(1) or (self.raw, [], 9))
            try:
                _raw, units = M.load_census(write_cache=False)
                self.assertEqual((calls, units), ([1], 9))
                self.assertTrue(R.stamp_problems(json_stamp(R.RAW_CACHE), R.census_stamp(self.root)))     # not rewritten
                _raw, units = M.load_census()
                self.assertEqual(units, 9)
                self.assertEqual(R.stamp_problems(json_stamp(R.RAW_CACHE), R.census_stamp(self.root)), [])
                M.load_census()                                                                              # now a hit: no third walk
                self.assertEqual(len(calls), 2)
            finally:
                R.extract = old_extract
        finally:
            M.REPO, R.REPO, R.RAW_CACHE = saved

    def test_an_unstamped_census_is_stale(self):
        import json
        self.path.write_text(json.dumps({"units": 1, "raw": {}}), encoding="utf-8")
        with self.assertRaises(R.StaleCensus):
            R.load_raw(self.path, check=True, current=R.census_stamp(self.root))


def json_stamp(path):
    import json
    return json.loads(Path(path).read_text(encoding="utf-8")).get("stamp")


if __name__ == "__main__":
    unittest.main()
