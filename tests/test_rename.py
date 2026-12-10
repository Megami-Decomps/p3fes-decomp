#!/usr/bin/env python3
"""tools/rename.py: plan validation, the placeholder spellings, the live-owner skip and the collision check."""
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import rename


class PlanTests(unittest.TestCase):
    def write(self, entries):
        handle = tempfile.NamedTemporaryFile("w", suffix=".json", delete=False, encoding="utf-8")
        json.dump(entries, handle)
        handle.close()
        return handle.name

    def test_addresses_are_normalised_and_source_defaults_to_inferred(self):
        plan = rename.load_plan(self.write([{"addr": "0x3C2350", "new": "comuTimerCreateRevMailSeqTask", "reason": "inferred: x"}]))
        self.assertEqual(plan[0]["addr"], "003c2350")
        self.assertEqual(plan[0]["source"], "inferred")

    def test_bad_plans_are_rejected(self):
        for entries in (
            [{"addr": "00100000", "new": "int", "reason": "x"}],
            [{"addr": "00100000", "new": "a b", "reason": "x"}],
            [{"addr": "00100000", "new": "fooBar", "reason": "x"}, {"addr": "00100010", "new": "fooBar", "reason": "x"}],
            [{"addr": "00100000", "new": "fooBar", "reason": "x"}, {"addr": "0x100000", "new": "bazQux", "reason": "x"}],
        ):
            with self.assertRaises(rename.PlanError):
                rename.load_plan(self.write(entries))


class ScanTests(unittest.TestCase):
    PLAN = [{"addr": "00100000", "new": "fooCreate", "source": "inferred", "reason": "inferred: x"}]

    def test_both_placeholder_spellings_in_code_and_comments_are_renamed_but_not_markers_or_strings(self):
        texts = {
            "src/a.c": '// FUN_00100000\nvoid FUN_00100000(void) { puts("func_00100000"); } /* see func_00100000 */\n',
            "src/b.c": "extern void func_00100000(void);\n",
        }
        kept, mapping, skipped, collisions = rename.scan(self.PLAN, texts, [])
        self.assertEqual(mapping, {"FUN_00100000": "fooCreate", "func_00100000": "fooCreate"})
        self.assertEqual((len(kept), skipped, collisions), (1, [], []))
        changed, counts = rename.rewrite(texts, mapping)
        self.assertIn("// FUN_00100000\nvoid fooCreate(void)", changed["src/a.c"])
        self.assertIn('"func_00100000"', changed["src/a.c"])
        self.assertIn("see fooCreate", changed["src/a.c"])
        self.assertEqual(sum(counts.values()), 3)

    def test_a_reference_in_a_live_owners_file_skips_the_entry(self):
        texts = {"src/a.c": "void FUN_00100000(void) {}\n", "src/Event/Fcl/x.c": "extern void FUN_00100000(void);\n"}
        kept, mapping, skipped, _collisions = rename.scan(self.PLAN, texts, ["src/Event/Fcl/"])
        self.assertEqual(kept, [])
        self.assertEqual(mapping, {})
        self.assertEqual(skipped, [{"addr": "00100000", "new": "fooCreate", "files": ["src/Event/Fcl/x.c"]}])

    def test_a_new_name_in_use_is_a_collision_unless_registered_at_that_address(self):
        texts = {"src/a.c": "void FUN_00100000(void) {}\nvoid fooCreate(void);\n"}
        _kept, _mapping, _skipped, collisions = rename.scan(self.PLAN, texts, [])
        self.assertEqual(collisions, [("src/a.c", "fooCreate")])
        _kept, _mapping, _skipped, collisions = rename.scan(self.PLAN, texts, [], {("fooCreate", 0x100000)})
        self.assertEqual(collisions, [])

    def test_exclude_file_comments_and_blank_lines(self):
        with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False, encoding="utf-8") as handle:
            handle.write("# lane\nsrc/Event/Fcl/\n\nh_dbprt.c  # live\n")
        self.assertEqual(rename.read_exclude(handle.name), ["src/Event/Fcl/", "h_dbprt.c"])


class OldNameTests(unittest.TestCase):
    """A plan entry with `old` renames an existing real name (swaps and chains included)."""

    PLAN = [
        {"addr": "001a0a10", "old": "getAmb", "new": "getDir", "source": "inferred", "reason": "inferred: x"},
        {"addr": "001a09d0", "new": "getAmb", "source": "inferred", "reason": "inferred: y"},
    ]

    def test_old_must_be_a_new_identifier(self):
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False, encoding="utf-8") as handle:
            json.dump([{"addr": "00100000", "old": "same", "new": "same", "reason": "x"}], handle)
        with self.assertRaises(rename.PlanError):
            rename.load_plan(handle.name)

    def test_a_chain_is_one_pass_and_the_old_name_of_an_entry_is_no_collision(self):
        texts = {
            "src/a.c": "// FUN_001A09D0\nint func_001a09d0(void);\n// FUN_001A0A10\nint getAmb(void) {}\nint x = getAmb() + func_001a09d0();\n",
        }
        kept, mapping, skipped, collisions = rename.scan(self.PLAN, texts, [])
        self.assertEqual(mapping, {"getAmb": "getDir", "func_001a09d0": "getAmb"})
        self.assertEqual((len(kept), skipped, collisions), (2, [], []))
        changed, _counts = rename.rewrite(texts, mapping)
        self.assertIn("int getAmb(void);", changed["src/a.c"])
        self.assertIn("int getDir(void) {}", changed["src/a.c"])
        self.assertIn("int x = getDir() + getAmb();", changed["src/a.c"])

    def test_config_follows(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "config").mkdir()
            (root / "config" / "symbols_recovered.txt").write_bytes(
                b"getAmb = 0x001a0a10; // type:func\r\nfunc_001a09d0 = 0x001a09d0; // type:func\r\nother = 0x00100000; // type:func\r\n")
            (root / "config" / "symbol_addrs.txt").write_bytes(
                b"func_001a09d0 = 0x001A09D0; // type:func\r\ngetAmb = 0x001A0A10; // type:func\r\n")
            (root / "config" / "name_sources.txt").write_bytes(
                b"getAmb 001a0a10 inferred inferred: x\nother 00100000 inferred inferred: calls func_001a09d0 and getAmb\n")
            (root / "config" / "name_twins_allowlist.txt").write_bytes(
                b"# note\n001a09d0 | FUN_001a09d0 (1), func_001a09d0* (2)\n00100000 | FUN_00100000 (1), func_00100000* (2)\n")
            (root / "config" / "proto_conflicts_baseline.txt").write_bytes(b"getAmb | 2\nkeep | 1\n")
            mapping = {"getAmb": "getDir", "func_001a09d0": "getAmb"}
            out = rename.retarget_config(self.PLAN, mapping, root)
        self.assertEqual(out["config/symbols_recovered.txt"].replace("\r", ""),
                         "getDir = 0x001a0a10; // type:func\nother = 0x00100000; // type:func\n")
        self.assertIn("getDir = 0x001A0A10; // type:func", out["config/symbol_addrs.txt"])
        self.assertIn("func_001a09d0 = 0x001A09D0", out["config/symbol_addrs.txt"])
        self.assertEqual(out["config/name_twins_allowlist.txt"], "# note\n00100000 | FUN_00100000 (1), func_00100000* (2)\n")
        self.assertEqual(out["config/proto_conflicts_baseline.txt"], "getDir | 2\nkeep | 1\n")
        self.assertIn("getAmb 001a0a10 inferred inferred: x", out["config/name_sources.txt"])
        self.assertIn("calls getAmb and getDir", out["config/name_sources.txt"])

    def test_config_lists_follow_every_spelling_of_the_address_and_the_baseline_stays_sorted(self):
        # the code spelled FUN_ for the address, the baseline and an allowlist key it `func_` / in upper-case hex
        plan = [{"addr": "001749a0", "new": "zetaSorted", "source": "inferred", "reason": "inferred: x"}]
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "config").mkdir()
            (root / "config" / "name_sources.txt").write_bytes(b"other 00100000 inferred inferred: calls FUN_001749A0\n")
            (root / "config" / "proto_conflicts_baseline.txt").write_bytes(
                b"# head\nalpha | 1\nfunc_001749a0 | 5\nzeta | 2\n")
            (root / "config" / "retail_view_allowlist.txt").write_bytes(b"FUN_001749A0 | view text\n")
            out = rename.retarget_config(plan, {"FUN_001749a0": "zetaSorted"}, root)
        self.assertEqual(out["config/proto_conflicts_baseline.txt"], "# head\nalpha | 1\nzeta | 2\nzetaSorted | 5\n")
        self.assertEqual(out["config/retail_view_allowlist.txt"], "zetaSorted | view text\n")
        self.assertIn("calls zetaSorted", out["config/name_sources.txt"])


class ProvisionalPlanTests(unittest.TestCase):
    """A plan entry whose source is `provisional` (docs/naming.md): validated, tagged, registered and put in the ledger."""

    WHY = "reads the task name string and registers the update callback"
    UNSURE = "the second callback may be a destroy hook, not an update"
    MISSING = "a retail trace of the task running this callback"

    def entry(self, **kw):
        e = {"addr": "00100000", "new": "fooUpdate", "source": "provisional", "lane": "names-apply5",
             "why": self.WHY, "unsure": self.UNSURE, "missing": self.MISSING}
        e.update(kw)
        return e

    def load(self, entries, **kw):
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False, encoding="utf-8") as handle:
            json.dump(entries, handle)
        return rename.load_plan(handle.name, **kw)

    def test_parts_become_the_registry_reason_and_the_tag_text(self):
        e = self.load([self.entry()])[0]
        self.assertEqual(e["reason"], "provisional: %s; unsure: %s; missing: %s" % (self.WHY, self.UNSURE, self.MISSING))
        self.assertEqual(e["unsure"], self.UNSURE)

    def test_the_registry_form_of_reason_is_accepted_too(self):
        reason = "provisional: %s; unsure: %s; missing: %s" % (self.WHY, self.UNSURE, self.MISSING)
        e = self.load([{"addr": "00100000", "new": "fooUpdate", "source": "provisional", "lane": "l1", "reason": reason}])[0]
        self.assertEqual((e["reason"], e["unsure"]), (reason, self.UNSURE))

    def test_bad_provisional_entries_are_plan_errors(self):
        for bad in (self.entry(lane=""), self.entry(lane="two words"), self.entry(unsure="?"), self.entry(missing=""),
                    self.entry(why="forwards to FUN_00100000"), self.entry(unsure="a; missing: b"),
                    {"addr": "00100000", "new": "fooUpdate", "source": "provisional", "lane": "l", "reason": "provisional: only a why"}):
            with self.assertRaises(rename.PlanError, msg=bad):
                self.load([bad])

    def test_data_renames_refuse_provisional(self):
        with self.assertRaises(rename.PlanError):
            self.load([self.entry()], allow_provisional=False)
        self.load([{"addr": "00100000", "new": "fooUpdate", "source": "inferred", "reason": "inferred: x"}], allow_provisional=False)

    def test_tags_are_set_and_a_renamed_away_provisional_loses_its_tag(self):
        plan = self.load([self.entry(), {"addr": "00100100", "new": "barBetter", "old": "barOld", "source": "inferred",
                                         "reason": "inferred: a better reading with retail evidence"}])
        text = ("// FUN_00100000\r\nvoid fooUpdate(void)\r\n{\r\n}\r\n"
                "// Provisional name: the old doubt about barOld\r\n// FUN_00100100\r\nvoid barBetter(void)\r\n{\r\n}\r\n")
        out = rename.apply_tags(text, plan, {"barOld"})
        self.assertIn("// Provisional name: " + self.UNSURE + "\r\n// FUN_00100000\r\nvoid fooUpdate", out)
        self.assertIn("// FUN_00100100\r\nvoid barBetter", out)
        self.assertEqual(out.count("Provisional name"), 1)
        # no marker for a provisional entry: an error the run reports instead of writing a name without its tag
        with self.assertRaises(ValueError):
            rename.apply_tags("void fooUpdate(void)\n{\n}\n", plan[:1], set())

    def test_register_writes_the_registry_line_and_the_ledger_row(self):
        plan = self.load([self.entry()])
        with tempfile.TemporaryDirectory() as tmp:
            sources, ledger = Path(tmp) / "name_sources.txt", Path(tmp) / "name_reviewed.txt"
            sources.write_bytes(b"other 00100100 inferred inferred: x\r\n")
            ledger.write_bytes(b"# h\r\n")
            old = rename.SOURCES, rename.LEDGER
            rename.SOURCES, rename.LEDGER = sources, ledger
            try:
                lines = rename.register(plan)
                rows = rename.register_ledger(plan)
                olds = rename.provisional_olds([{"old": "fooUpdate"}, {"old": "other"}])
            finally:
                rename.SOURCES, rename.LEDGER = old
            self.assertEqual(lines, ["fooUpdate 00100000 provisional " + plan[0]["reason"]])
            self.assertEqual(rows, ["fooUpdate 00100000 provisional medium names-apply5"])
            self.assertEqual(ledger.read_bytes(), b"# h\r\nfooUpdate 00100000 provisional medium names-apply5\r\n")
            self.assertEqual(olds, {"fooUpdate"})


if __name__ == "__main__":
    unittest.main()
