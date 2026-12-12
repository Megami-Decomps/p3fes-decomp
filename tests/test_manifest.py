#!/usr/bin/env python3
"""tools/manifest.py, manifest_convert.py, manifest_render.py, manifest_renames.py: the row format and its identities, the converters of the old sheets, the
in-memory renderer with its preflight and reconciliation, the expected / verified site sets, and the rename groups."""
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import manifest as MF  # noqa: E402
import manifest_convert as MC  # noqa: E402
import manifest_render as MR  # noqa: E402
import txn  # noqa: E402


def row(kind, status="approved", action=None, **kw):
    action = action or MF.ACTIONS[kind][0]
    if status != "approved":
        kw.setdefault("hold", "waiting for the owner's decision on MEDIUM constants")
    return MF.new_row(kind, status, action, **kw)


def write(root, rel, data):
    p = Path(root) / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(data if isinstance(data, bytes) else data.encode("latin-1"))


class RowTests(unittest.TestCase):
    def test_identities_are_stable_per_kind(self):
        self.assertEqual(row("func", addr="0x1A41B0", token="FUN_001a41b0", final="datFoo", where="src/a.c", confidence="high")["id"], "fn:001a41b0")
        self.assertEqual(row("data", addr="7ce290", final="gItemCount")["id"], "data:007ce290")
        self.assertEqual(row("field", struct="BtlUnit", offset=0x18, token="unk_18", final="phase", confidence="high")["id"], "field:BtlUnit+0x18.unk_18")
        self.assertEqual(row("field", struct="BtlUnit", offset=0x18, token="unk_18", view="BtlUnitB", final="phase")["id"], "field:BtlUnit+0x18.unk_18@BtlUnitB")
        e = row("enum", family="PcId", key="F:BtlUnit.charId", value=2, final="PC_YUKARI", confidence="high", width=8, scope="^src/Battle/")
        self.assertEqual(e["id"], "enum:PcId|F:BtlUnit.charId|0x2|w8|^src/Battle/")
        self.assertEqual(row("const", header="include/pcId.h", name="PC_YUKARI", value=2, tag="PcId")["id"], "const:include/pcId.h#PC_YUKARI")
        self.assertEqual(row("accept", key="C:fooRand", reason="a probability in percent", reviewer="owner")["id"], "accept:C:fooRand")
        with self.assertRaises(MF.ManifestError):
            MF.identity({"kind": "func"})

    def test_validation_names_each_problem(self):
        ok = row("func", addr="001a41b0", token="FUN_001a41b0", final="datFoo", where="src/a.c", confidence="high", evidence=[{"kind": "code", "loc": "a.c:1", "text": "x"}])
        self.assertEqual(MF.validate_row(ok), [])
        bad = dict(ok, id="fn:00000000")
        self.assertTrue(any("differs from the identity" in p for p in MF.validate_row(bad)))
        self.assertTrue(any("`hold`" in p for p in MF.validate_row(dict(ok, status="held"))))         # no silent skips
        self.assertTrue(any("LOW row is never approved" in p for p in MF.validate_row(dict(ok, confidence="low"))))
        self.assertTrue(any("MEDIUM name is applied as `provisional`" in p for p in MF.validate_row(dict(ok, confidence="medium"))))
        prov = dict(ok, action="provisional", confidence="medium")
        self.assertTrue(any("`why`" in p for p in MF.validate_row(prov)))
        good = dict(prov, why="the body copies the queue", unsure="whether it is the draw queue", missing="a trace of the draw order", lane="tlane")
        self.assertEqual(MF.validate_row(good), [])
        self.assertTrue(any("evidence entry" in p for p in MF.validate_row(dict(ok, evidence=[{"kind": "hunch", "text": "x"}]))))
        self.assertTrue(any("not a census key" in p for p in MF.validate_row(row("enum", family="F", key="oops", value=1, final="X_ONE", confidence="high"))))

    def test_the_file_is_deterministic_versioned_and_refuses_duplicates(self):
        m = MF.Manifest({"manifest": 1, "base": "a2f805bf98"})
        a = row("const", header="include/a.h", name="A_TWO", value=2, confidence="high")
        b = row("const", header="include/a.h", name="A_ONE", value=1, confidence="high")
        m.add(a)
        m.add(b)
        with self.assertRaises(MF.ManifestError):
            m.add(dict(a))
        text = m.dumps()
        lines = text.splitlines()
        self.assertEqual(json.loads(lines[0])["manifest"], 1)
        self.assertEqual([json.loads(x)["id"] for x in lines[1:]], ["const:include/a.h#A_ONE", "const:include/a.h#A_TWO"])       # sorted by id
        self.assertEqual(MF.Manifest.loads(text).dumps(), text)
        with self.assertRaises(MF.ManifestError):
            MF.Manifest.loads('{"manifest": 2}\n')

    def test_reconciliation_needs_every_row_applied_xor_explained(self):
        rows = [row("const", header="h", name="A", value=1, confidence="high"), row("const", header="h", name="B", value=2, status="held"),
                row("const", header="h", name="C", value=3, confidence="high")]
        rc = MF.Reconciliation(rows)
        rc.apply(rows[0]["id"], "h:E")
        rc.skip(rows[1]["id"], "held: the owner has not decided")
        self.assertEqual(rc.check(), ["const:h#C: neither applied nor explained"])
        rc.apply(rows[1]["id"], "h:E")
        self.assertTrue(any("applied AND" in p for p in rc.check()))
        with self.assertRaises(MF.ManifestError):
            rc.skip(rows[2]["id"], "x")


E1_HEADER = ("kind\tkey\tcurrent\tproposed\tverdict\tfinal\tconfidence\tunsure\tmissing\treason\tenum\tvalue\tsites\tconstant\tproposer_row\trule")


def e1_line(kind, key, verdict, final, conf, enum, value, unsure="", missing="", rule="r-x", reason="re-read in context"):
    return "\t".join((kind, key, "-", final, verdict, final, conf, unsure, missing, reason, enum, value, "3", final, "1", rule))


class ConvertTests(unittest.TestCase):
    def write(self, name, text):
        p = Path(self.tmp.name) / name
        p.write_text(text, encoding="utf-8", newline="")
        return p

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()

    def tearDown(self):
        self.tmp.cleanup()

    def test_enum_review_verdicts_map_to_statuses_and_nothing_is_dropped(self):
        lines = [E1_HEADER,
                 e1_line("const", "F:BtlUnit.charId", "ACCEPT-HIGH", "PC_YUKARI", "high", "PcId", "0x2"),
                 e1_line("const", "F:BtlUnit.charId", "ACCEPT-MEDIUM", "PC_AIGIS", "medium", "PcId", "0x3", unsure="unsure: only one reader", missing="missing: a second reader"),
                 e1_line("low", "F:BtlUnit.charId", "AGREE-LOW", "", "low", "PcId", "0x4"),
                 e1_line("numeric", "F:BtlUnit.timer", "AGREE-NUMERIC", "", "high", "-", "0x10"),
                 e1_line("const", "F:BtlUnit.charId", "ACCEPT-HIGH", "PC_ALL", "high", "PcId", "all 6 values"),
                 e1_line("const", "F:BtlUnit.charId", "RENAME", "PC_JUNPEI", "high", "PcId", "0x5"),
                 e1_line("const", "F:BtlUnit.charId", "CROSS-LANE-OK", "PC_KEN", "high", "PcId", "0x6")]
        p = self.write("r5erev-e1.tsv", "# comment\n" + "\n".join(lines) + "\n")
        rows = MC.convert_enum_review(p, "r5e-e1", "a2f805bf98")
        self.assertEqual(len(rows), 7)                              # every sheet row is a manifest row
        by = {r.get("final") or r["text"]: r for r in rows}
        self.assertEqual((by["PC_YUKARI"]["kind"], by["PC_YUKARI"]["status"], by["PC_YUKARI"]["value"]), ("enum", "approved", 2))
        self.assertEqual(by["PC_AIGIS"]["status"], "held")
        self.assertIn("provisional", by["PC_AIGIS"]["hold"])
        self.assertEqual(by["PC_AIGIS"]["unsure"], "only one reader")      # the sheet's `unsure:` prefix is stripped
        self.assertEqual(by["PC_JUNPEI"]["status"], "approved")
        self.assertEqual(by["PC_KEN"]["status"], "held")
        manual = [r for r in rows if r["kind"] == "manual"]
        self.assertEqual(sorted(r["status"] for r in manual), ["held", "manual", "numeric-candidate"])       # AGREE-LOW, `all 6 values`, AGREE-NUMERIC
        self.assertEqual([x for x in MF.Manifest({}, rows).problems()], [])
        self.assertEqual({r["prov"]["sheet"].split(":")[1] for r in rows}, {str(i) for i in range(1, 8)})     # sheet lines 1..7 all present

    def test_the_other_enum_layouts_are_recognised_and_an_unknown_one_is_an_error(self):
        e4 = "kind\tenum\tkey\tconstant\tvalue\tproposer_conf\tverdict\tfinal_constant\tconfidence\tunsure\tmissing\tsites\treason\n" \
             "row\tMcAnswer\tA:mcAsk:1\tMC_YES\t1\thigh\tACCEPT-HIGH\tMC_ANSWER_YES\thigh\t\t\t4\tcallers\n"
        rows = MC.convert_enum_review(self.write("e4.tsv", e4), "r5e-e4")
        self.assertEqual((rows[0]["family"], rows[0]["final"], rows[0]["status"]), ("McAnswer", "MC_ANSWER_YES", "approved"))
        with self.assertRaises(MC.ConvertError) as ctx:
            MC.detect(self.write("odd.tsv", "a\tb\tc\n1\t2\t3\n"))
        self.assertIn("unknown sheet layout", str(ctx.exception))

    def test_apply_s_rows_become_func_data_field_rows_and_the_rest_manual(self):
        head = "group\torder\tfile\tkind\tkey\told\tnew\tsource\tconfidence\tplan_or_method\twhy_or_reason\tunsure\tmissing\tnote\trows"
        lines = [head,
                 "R01\t1\tsrc/Battle/btlA.c\tfn_placeholder\t00100000\tfunc_00100000\tbtlAUpdate\tinferred\tHIGH\tplan\tinferred: updates the unit A each frame\t\t\t\t1",
                 "R01\t2\tsrc/Battle/btlA.c\tfn_placeholder\t00100010\tfunc_00100010\tbtlAMaybe\tprovisional\tMEDIUM\tplan\tthe body reads the queue\twhat the queue is\ta trace of the queue\t\t2",
                 "R01\t3\tsrc/Battle/btlA.c\tfn_placeholder\t00100020\tfunc_00100020\tbtlAMedium\tprovisional\tMEDIUM\tplan\tthe body reads the queue\t\t\t\t3",
                 "D1\t4\tsrc/uttmx.c\tdata_placeholder\t005d6b50\tD_005D6B50\tbattle/cutin/ (inline literal)\tliteral\tHIGH\tx\ty\t\t\t\t4",
                 "F1\t5\tinclude/a.h\tfield_unk_touched\tinclude/a.h:25\tFclCombineWork.unk_08\tunused0008\tn/a\tHIGH\tx\tre-read: only stores\t\t\t\t5",
                 "L01\t6\tsrc/a.c\tlocal_ph_def\tsrc/a.c:9\tf: s32 var_2\tallLoaded\t\tHIGH\tx\ty\t\t\t\t6",
                 "G01\t7\tsrc/a.c\tfn_placeholder\t00100000\tfunc_00100000\tbtlAUpdate2\tinferred\tHIGH\tplan\tinferred: again\t\t\t\t7"]
        rows = MC.convert_apply_s(self.write("R5-APPLY-s.tsv", "# c\n" + "\n".join(lines) + "\n"), "r5s", "base")
        kinds = [(r["kind"], r["status"], r["action"]) for r in rows]
        self.assertEqual(len(rows), 7)
        self.assertEqual(kinds[0], ("func", "approved", "rename"))
        self.assertEqual(kinds[1], ("func", "approved", "provisional"))
        self.assertEqual(kinds[2][:2], ("func", "held"))                 # a MEDIUM row with no unsure / missing is held, not approved
        self.assertEqual(kinds[3][0], "manual")                          # an inline literal is not a rename
        self.assertEqual(kinds[4][:2], ("field", "approved"))
        self.assertEqual(kinds[5][0], "manual")
        self.assertEqual(kinds[6], ("manual", "superseded", "note"))     # the same address listed twice
        self.assertEqual(rows[4]["id"], "field:FclCombineWork+0x8.unk_08")
        self.assertEqual(MF.Manifest({}, rows).problems(), [])

    def test_runev_and_plans(self):
        runev = "kind\tkey\tname\tverdict\tnew_name\tconfidence\trun_tag\tflips\tobservation\tcode_reading\twhy\tunsure\tmissing\tsource\tnote\n" \
                "func\t00100000\tfooUpdate\tconfirmed\t\tMEDIUM\ttag1\t0-9\tthe word flips each frame\tthe body toggles it\t\t\t\tnew\t\n" \
                "func\t00100010\tfooDraw\tinconclusive\t\tLOW\ttag2\t0\tnever ran\tthe draw task\t\tthe role\ta run\tnew\t\n"
        rev = "kind\tkey\tname\trunev1_verdict\trunev1_conf\treviewer_verdict\tfinal_conf\tforced_state_note\tablation_return_note\tevidence_or_new_text\tunsure\tmissing\treason\n" \
              "func\t00100000\tfooUpdate\tconfirmed\tMEDIUM\tPROMOTE\tHIGH\t\t\tthe second kind\t\t\tright\n" \
              "func\t00100010\tfooDraw\tinconclusive\tLOW\tKEEP-PROVISIONAL\tLOW\t\t\t\tthe role\ta run\tstays\n"
        rows = MC.convert_runev(self.write("runev-1.tsv", runev), self.write("runevrev.tsv", rev), "b")
        self.assertEqual([(r["status"], r["action"]) for r in rows], [("approved", "promote"), ("held", "verdict")])
        plan = [{"addr": "00100000", "new": "fooUpdate", "source": "inferred", "reason": "inferred: x", "file": "src/a.c"},
                {"struct": "Battle", "old": "unk_18", "new": "phase"},
                {"struct": "Battle", "old": "unk_1c", "new": "resetCause", "source": "provisional", "offset": "0x1c", "lane": "l", "why": "w", "unsure": "u", "missing": "m"}]
        p = self.write("plan.json", json.dumps(plan))
        prow = MC.convert_plan(p, lane="plan")
        self.assertEqual([r["id"] for r in prow], ["fn:00100000", "field:Battle+0x0.unk_18", "field:Battle+0x1c.unk_1c"])
        self.assertEqual(prow[2]["action"], "provisional")


HEADER = """\
#ifndef BTL_H
#define BTL_H
typedef enum
{
    BTL_FLAG_A = 0x1,
    BTL_FLAG_B = 0x2, // existing
} BtlFlag;
typedef enum BtlKind {
    BTL_KIND_NONE,
    BTL_KIND_ONE,
    BTL_KIND_COUNT
} BtlKind;
#define BTL_LEGACY 0x80
#endif
"""

RULES = """\
rule r5x-flag
  kind: flagbits
  family: btlflag
  member: flags
  recv: ^work->$
  files: ^src/Battle/btl\\.c$
  evidence: the work->flags word is the battle flag word read by btlUpdate in two places
"""


def synthetic_tree(root, crlf=False):
    eol = "\r\n" if crlf else "\n"
    write(root, "include/Battle/btl.h", HEADER.replace("\n", eol))
    write(root, "src/Battle/btl.c", "#include \"Battle/btl.h\"\nvoid btlUpdate(void *w) { }\n")
    write(root, "config/enum_rules.txt", "# rules\n")
    write(root, "config/name_sources.txt", "other 00100200 inferred inferred: x\n")
    write(root, "config/name_reviewed.txt", "# ledger\nother 00100200 right high lane\n")
    write(root, "config/magic_accepted.txt", "# KEY | reason | reviewer\n")


def const_row(name, value, tag="BtlFlag", status="approved", header="include/Battle/btl.h", **kw):
    kw.setdefault("confidence", "high")
    return row("const", status=status, header=header, name=name, value=value, tag=tag, prov={"lane": "t"}, **kw)


class RenderTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        synthetic_tree(self.root)

    def tearDown(self):
        self.tmp.cleanup()

    def render(self, rows, **kw):
        m = MF.Manifest({"manifest": 1}, rows)
        return MR.render(m, self.root, **kw)

    def disk_unchanged(self):
        self.assertEqual((self.root / "include/Battle/btl.h").read_bytes(), HEADER.encode("latin-1"))

    def test_a_new_enumerator_is_inserted_and_every_existing_value_is_proved_unchanged(self):
        rd = self.render([const_row("BTL_FLAG_C", 0x4)])
        self.assertTrue(rd.ok(), rd.report())
        text = rd.files()["include/Battle/btl.h"].decode("latin-1")
        self.assertIn("    BTL_FLAG_C = 0x4,\n} BtlFlag;", text)
        self.assertIn("BTL_FLAG_B = 0x2, // existing\n    BTL_FLAG_C = 0x4,", text)
        self.disk_unchanged()                                           # nothing is written by a render

    def test_a_count_terminator_that_an_insertion_would_move_is_a_skip_with_a_reason(self):
        rd = self.render([const_row("BTL_KIND_TWO", 2, tag="BtlKind")])
        self.assertFalse(rd.ok())
        self.assertTrue(any("BTL_KIND_COUNT" in str(p) and "skipped" in str(p) for p in rd.errors()), rd.report())
        self.assertIn("preflight error", rd.recon.explained["const:include/Battle/btl.h#BTL_KIND_TWO"])
        self.assertNotIn("include/Battle/btl.h", rd.files())

    def test_collisions_value_conflicts_and_present_constants(self):
        write(self.root, "src/Battle/other.c", "int BTL_FLAG_D;\n")
        rows = [const_row("BTL_FLAG_D", 8), const_row("BTL_FLAG_B", 0x2), const_row("BTL_FLAG_A", 0x10), const_row("BTL_LEGACY", 0x80, tag="")]
        rd = self.render(rows)
        ids = {r["name"]: r["id"] for r in rows}
        self.assertIn("name collision", rd.recon.explained[ids["BTL_FLAG_D"]])
        self.assertIn(ids["BTL_FLAG_B"], rd.recon.applied)                                  # already present with the same value: a no-op, applied
        self.assertIn("already present", rd.recon.applied[ids["BTL_FLAG_B"]][0])
        self.assertIn("another value", rd.recon.explained[ids["BTL_FLAG_A"]])
        self.assertIn(ids["BTL_LEGACY"], rd.recon.applied)                                  # a #define counts as present too
        self.assertEqual(rd.recon.check(), [])

    def test_held_rows_are_not_rendered_but_explained_and_what_if_renders_them_as_provisional(self):
        rows = [const_row("BTL_FLAG_E", 0x10, status="held", confidence="medium", unsure="only one reader", missing="a second reader",
                          hold="MEDIUM constant: applied only as a provisional name, and the owner has not ruled that enum constants may be provisional")]
        rd = self.render(rows)
        self.assertEqual(rd.files(), {})
        self.assertIn("held:", rd.recon.explained[rows[0]["id"]])
        rd = self.render(rows, what_if_held=True)
        text = rd.files()["include/Battle/btl.h"].decode("latin-1")
        self.assertIn("BTL_FLAG_E = 0x10, // Provisional name: only one reader", text)
        self.assertTrue(rd.what_if)
        self.assertIn("WHAT-IF", rd.report())

    def test_crlf_headers_keep_their_line_endings(self):
        write(self.root, "include/Battle/btl.h", HEADER.replace("\n", "\r\n"))
        rd = self.render([const_row("BTL_FLAG_C", 4)])
        data = rd.files()["include/Battle/btl.h"]
        self.assertIn(b"    BTL_FLAG_C = 0x4,\r\n} BtlFlag;", data)
        self.assertEqual(data.count(b"\n"), data.count(b"\r\n"))

    def test_unrepresentable_characters_fail_the_row_not_the_run(self):
        rd = self.render([const_row("BTL_FLAG_F", 0x20, confidence="medium", status="held", unsure="the arrow \u2192 case", missing="a second reader of the arrow"),
                          const_row("BTL_FLAG_G", 0x40)], what_if_held=True)
        self.assertTrue(any("cannot be written as latin-1" in str(p) for p in rd.errors()), rd.report())
        self.assertEqual(rd.recon.check(), [])

    def test_rule_and_family_blocks_are_appended_checked_and_duplicates_are_refused(self):
        fam = row("family", name="btlflag-x", text="family btlflag-x\n  enum: include/Battle/btl.h BtlFlag\n  include: Battle/btl.h", prov={"lane": "t"})
        rule = row("rule", name="r5x-flag", text=RULES.strip().replace("btlflag", "btlflag-x"), prov={"lane": "t"})
        enum = row("enum", family="BtlFlag", key="F:BtlWork.flags", value=1, final="BTL_FLAG_A", confidence="high", rule="r5x-flag", prov={"lane": "t"})
        rd = self.render([fam, rule, enum])
        self.assertTrue(rd.ok(), rd.report())
        rules = rd.files()["config/enum_rules.txt"].decode("utf-8")
        self.assertIn("# manifest family:btlflag-x (t)\nfamily btlflag-x", rules)
        self.assertIn("rule r5x-flag", rules)
        self.assertIn("BtlFlag\tF:BtlWork.flags\tBTL_FLAG_A\t0x1\thigh\taccepted", rd.check_rows)
        # an enum row whose rule exists nowhere is an orphan; a record already in the file with different text goes back to the reviewer
        orphan = row("enum", family="BtlFlag", key="F:BtlWork.flags", value=2, final="BTL_FLAG_B", confidence="high", rule="nowhere", prov={"lane": "t"})
        rd = self.render([orphan])
        self.assertTrue(any("orphan" in str(p) for p in rd.errors()))
        write(self.root, "config/enum_rules.txt", "rule r5x-flag\n  kind: cmp\n  family: btlflag-x\n  names: state\n  evidence: a different record that was applied before this\n")
        rd = self.render([rule])
        self.assertTrue(any("DIFFERENT record" in str(p) for p in rd.errors()), rd.report())

    def test_stale_keys_and_widths_and_duplicate_owners(self):
        census = {"magic": {("src/Battle/btl.c", 5, 1, "F:BtlWork.flags", "mask", 1, 0)}, "named": set()}
        stale = row("enum", family="BtlFlag", key="F:BtlWork.gone", value=1, final="BTL_FLAG_NEVER", confidence="high", prov={"lane": "t"})
        applied = row("enum", family="BtlFlag", key="F:BtlWork.done", value=1, final="BTL_FLAG_A", confidence="high", prov={"lane": "t"})
        wide = row("enum", family="BtlFlag", key="F:BtlWork.flags", value=0x100, final="BTL_FLAG_WIDE", width=8, confidence="high", prov={"lane": "t"})
        rd = self.render([stale, wide, applied], census=census)
        text = "\n".join(str(p) for p in rd.errors())
        self.assertIn("stale key", text)
        self.assertIn("already converted", rd.recon.applied[applied["id"]][0])        # no site left + the constant exists: applied earlier, not stale
        self.assertIn("does not fit the key's 8-bit width", text)
        a = row("enum", family="BtlFlag", key="F:BtlWork.flags", value=1, final="BTL_FLAG_A", confidence="high", prov={"lane": "t"})
        b = row("enum", family="BtlOther", key="F:BtlWork.flags", value=1, final="BTLO_A", confidence="high", prov={"lane": "t"})
        rd = self.render([a, b])
        self.assertTrue(any("claimed by" in str(p) for p in rd.errors()), rd.report())

    def test_accept_and_verdict_rows_render_their_config_lines(self):
        acc = row("accept", key="C:fooRand", reason="a probability in percent, no name adds meaning", reviewer="owner", confidence="high", prov={"lane": "t"})
        rd = self.render([acc])
        self.assertIn("C:fooRand | a probability in percent, no name adds meaning | owner", rd.files()["config/magic_accepted.txt"].decode("utf-8"))
        v = row("verdict", addr="00100200", verdict="wrong", token="other", confidence="high", lane="rv", prov={"lane": "rv"})
        pr = row("verdict", action="promote", addr="00100300", verdict="promote", token="x", confidence="high", lane="rv", prov={"lane": "rv"})
        rd = self.render([v, pr])
        self.assertIn("other 00100200 wrong high rv", rd.files()["config/name_reviewed.txt"].decode("latin-1"))
        self.assertIn("provisional.py promote", rd.recon.explained[pr["id"]])


class SiteSetTests(unittest.TestCase):
    def census(self, value, converted=()):
        magic, named = set(), set()
        for i, v in enumerate((3, value, 7)):
            rel, line = "src/Battle/a.c", 10 + i * 5
            if (rel, i) in converted:
                named.add((rel, line, 1, "F:W.state", "cmp", "enum"))
            else:
                magic.add((rel, line, 1, "F:W.state", "cmp", v, 0))
        magic.add(("src/Battle/b.c", 4, 1, "F:W.state", "cmp", value, 0))
        return {"magic": magic, "named": named}

    def row(self, **kw):
        return row("enum", family="WState", key="F:W.state", value=5, final="W_STATE_FIVE", confidence="high", prov={"lane": "t"}, **kw)

    def test_expected_sites_and_the_before_after_check(self):
        before = self.census(5)
        r = self.row(scope="^src/Battle/a\\.c$")
        lines = MR.expected_sites(r, before)
        self.assertEqual(len(lines), 1)                                   # only a.c, the scope excludes b.c
        r["sites"] = {"n": 1, "hash": MF.site_hash(lines)}
        after = {"magic": {m for m in before["magic"] if not (m[0] == "src/Battle/a.c" and m[5] == 5)},
                 "named": {("src/Battle/a.c", 15, 1, "F:W.state", "cmp", "enum")}}
        converted, problems = MR.verify_sites([r], before, after)
        self.assertEqual((converted, problems), (1, []))
        # b.c was changed too (not approved): an UNAPPROVED change
        after2 = {"magic": {m for m in after["magic"] if m[0] != "src/Battle/b.c"}, "named": after["named"] | {("src/Battle/b.c", 4, 1, "F:W.state", "cmp", "enum")}}
        converted, problems = MR.verify_sites([r], before, after2)
        self.assertTrue(any("UNAPPROVED" in p and "b.c" in p for p in problems), problems)
        # the approved site was not converted
        converted, problems = MR.verify_sites([r], before, before)
        self.assertTrue(any("not converted" in p for p in problems))
        # an UNAPPROVED site that vanished is a change; an APPROVED one that vanished became a composite expression (`~NAME`), no census record: converted
        gone = {"magic": {m for m in before["magic"] if m[0] != "src/Battle/b.c"}, "named": set()}
        self.assertTrue(any("UNAPPROVED" in p and "b.c" in p for p in MR.verify_sites([r], before, gone)[1]))
        composite = {"magic": {m for m in before["magic"] if not (m[0] == "src/Battle/a.c" and m[5] == 5)}, "named": set()}
        self.assertEqual(MR.verify_sites([r], before, composite), (1, []))
        # a site nobody approved appears
        extra = {"magic": before["magic"] | {("src/Battle/b.c", 99, 1, "F:W.state", "cmp", 9, 0)}, "named": before["named"]}
        self.assertTrue(any("appeared that no row approved" in p for p in MR.verify_sites([r], extra, extra)[1] + MR.verify_sites([r], before, extra)[1]))

    def test_a_changed_site_set_goes_back_to_the_reviewer(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            synthetic_tree(root)
            before = self.census(5)
            r = self.row()
            r["sites"] = {"n": 1, "hash": MF.site_hash(["stale|set|x|0|5"])}
            c = const_row("W_STATE_FIVE", 5, tag="BtlFlag")
            rd = MR.render(MF.Manifest({"manifest": 1}, [c, r]), root, census=before)
            self.assertTrue(any("the site set changed" in str(p) for p in rd.errors()), rd.report())


class RenameGroupTests(unittest.TestCase):
    def test_func_and_data_rows_render_through_the_transactional_renamers_without_writing(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write(root, "src/a.c", "// FUN_00100000\r\nvoid FUN_00100000(void) { }\r\n")
            write(root, "include/a.h", "void FUN_00100000(void);\r\nextern int DAT_007ce290;\r\n")
            write(root, "src/b.c", "int DAT_007ce290;\r\n")
            write(root, "config/name_sources.txt", "other 00100200 inferred inferred: x\n")
            write(root, "config/name_reviewed.txt", "# l\n")
            write(root, "config/symbols_recovered.txt", "DAT_007ce290 = 0x007ce290; // type:data size:0x4\r\n")
            write(root, "config/proto_names_baseline.txt", "# h\nFUN_00100000 0 a/b\n")
            f = row("func", addr="00100000", token="FUN_00100000", final="fooUpdate", where="src/a.c", confidence="high", evidence_text="inferred: updates foo",
                    prov={"lane": "t"})
            d = row("data", addr="007ce290", token="DAT_007ce290", final="gItemCount", where="src/b.c", confidence="high", evidence_text="inferred: counts items",
                    prov={"lane": "t"})
            missing = row("func", addr="00100999", token="FUN_00100999", final="gone", where="src/a.c", confidence="high", prov={"lane": "t"})
            before = {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob("*") if p.is_file()}
            rd = MR.render(MF.Manifest({"manifest": 1}, [f, d, missing]), root)
            after = {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob("*") if p.is_file()}
            self.assertEqual(before, after)
            ch = rd.files()
            self.assertIn(b"fooUpdate", ch["src/a.c"])
            self.assertIn(b"gItemCount", ch["src/b.c"])
            self.assertIn(b"fooUpdate 00100000 inferred", ch["config/name_sources.txt"])
            self.assertIn(b"fooUpdate 0 a/b", ch["config/proto_names_baseline.txt"])
            self.assertIn(f["id"], rd.recon.applied)
            self.assertIn(d["id"], rd.recon.applied)
            self.assertIn("found no placeholder", rd.recon.explained[missing["id"]])
            self.assertEqual(rd.recon.check(), [])
            self.assertEqual({g["tool"] for g in rd.groups}, {"rename.py", "rename_data.py"})
            # --write through one transaction with an explicit allowlist
            tx = txn.Transaction(rd.tree, ["src/", "include/", "config/"])
            written = tx.commit()
            self.assertIn("src/a.c", written)
            self.assertIn(b"fooUpdate", (root / "src/a.c").read_bytes())


if __name__ == "__main__":
    unittest.main()
