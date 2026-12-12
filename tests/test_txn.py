#!/usr/bin/env python3
"""tools/txn.py and the transactional renamers (tools/rename.py, rename_data.py, rename_fields.py): outputs are built in memory, a dry run writes
nothing, unrepresentable evidence is refused before the first write, the allowlist is explicit, and a failed check restores exactly the files the
run wrote (never an unrelated file, never a directory, and with the bytes the file had BEFORE the run, uncommitted edits included)."""
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import rename as RN  # noqa: E402
import rename_data as RD  # noqa: E402
import txn  # noqa: E402


def write(root, rel, data):
    p = Path(root) / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(data if isinstance(data, bytes) else data.encode("latin-1"))


def snapshot(root):
    return {p.relative_to(root).as_posix(): p.read_bytes() for p in sorted(Path(root).rglob("*")) if p.is_file()}


class TreeTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        write(self.root, "src/a.c", "int a;\r\n")
        write(self.root, "config/x.txt", "x\n")

    def tearDown(self):
        self.tmp.cleanup()

    def test_overlay_reads_fall_through_and_writes_stay_in_memory(self):
        t = txn.Tree(self.root)
        self.assertEqual(t.text("src/a.c"), "int a;\r\n")
        t.set_text("src/a.c", "int b;\r\n")
        t.set_text("config/new.txt", "n\n")
        self.assertEqual(t.text("src/a.c"), "int b;\r\n")
        self.assertEqual((self.root / "src/a.c").read_bytes(), b"int a;\r\n")
        self.assertFalse((self.root / "config/new.txt").exists())
        self.assertEqual(sorted(t.changed()), ["config/new.txt", "src/a.c"])
        t.set_text("src/a.c", "int a;\r\n")                       # set back to the disk's bytes: not a change
        self.assertEqual(sorted(t.changed()), ["config/new.txt"])
        self.assertEqual(t.walk("src"), ["src/a.c"])
        self.assertFalse(t.exists("src/missing.c"))

    def test_an_unrepresentable_character_is_refused_with_its_place(self):
        t = txn.Tree(self.root)
        with self.assertRaises(txn.EncodeError) as ctx:
            t.set_text("config/name_sources.txt", "ok line\nname 001 inferred inferred: the arrow \u2192 here\n")
        self.assertIn("config/name_sources.txt:2:", str(ctx.exception))
        self.assertNotIn("config/name_sources.txt", t.changed())
        t.set_text("config/enum_rules.txt", "evidence \u2192 is fine in a utf-8 file\n")        # utf-8 files take it
        self.assertIn("config/enum_rules.txt", t.changed())

    def test_the_allowlist_is_explicit_and_checked_before_the_first_write(self):
        t = txn.Tree(self.root)
        t.set_text("src/a.c", "int b;\r\n")
        t.set_text("config/other.txt", "o\n")
        tx = txn.Transaction(t, ["src/a.c"])
        with self.assertRaises(txn.Conflict) as ctx:
            tx.commit()
        self.assertIn("config/other.txt", str(ctx.exception))
        self.assertEqual((self.root / "src/a.c").read_bytes(), b"int a;\r\n")       # nothing written, not even the allowed file
        ok = txn.Transaction(t, ["src/a.c", "config/"])
        self.assertEqual(ok.commit(), ["config/other.txt", "src/a.c"])

    def test_a_file_changed_on_disk_since_the_build_is_a_conflict(self):
        t = txn.Tree(self.root)
        t.set_text("src/a.c", "int b;\r\n")
        write(self.root, "src/a.c", "int changed_by_someone;\r\n")
        with self.assertRaises(txn.Conflict):
            txn.Transaction(t, ["src/a.c"]).commit()
        self.assertEqual((self.root / "src/a.c").read_bytes(), b"int changed_by_someone;\r\n")

    def test_rollback_restores_only_what_the_transaction_wrote(self):
        t = txn.Tree(self.root)
        t.set_text("src/a.c", "int b;\r\n")
        t.set_text("config/x.txt", "changed\n")
        t.set_text("config/created.txt", "c\n")
        tx = txn.Transaction(t, ["src/", "config/"])
        tx.commit()
        write(self.root, "config/x.txt", "somebody else wrote this later\n")
        restored, left = tx.rollback()
        self.assertEqual((self.root / "src/a.c").read_bytes(), b"int a;\r\n")
        self.assertEqual((self.root / "config/x.txt").read_bytes(), b"somebody else wrote this later\n")     # not ours any more
        self.assertTrue((self.root / "config/created.txt").exists())                                           # never deleted (owner stop order)
        self.assertEqual(restored, ["src/a.c"])
        self.assertEqual(left, ["config/created.txt", "config/x.txt"])

    def test_run_checked_failure_restores_the_pre_run_bytes_and_leaves_unrelated_files_alone(self):
        write(self.root, "config/uncommitted.txt", "an edit the lane made and has not committed\n")
        write(self.root, "config/unrelated.txt", "unrelated work in progress\n")
        before = snapshot(self.root)
        t = txn.Tree(self.root)
        t.set_text("config/uncommitted.txt", "an edit the lane made and has not committed\nplus a line of this run\n")
        t.set_text("src/a.c", "int b;\r\n")
        log = []
        ok, written, msg = txn.run_checked(t, sorted(t.changed()), [("first", lambda: (True, "")), ("audit", lambda: (False, "the gate said no"))], log.append)
        self.assertFalse(ok)
        self.assertEqual(written, ["config/uncommitted.txt", "src/a.c"])
        self.assertIn("audit failed", msg)
        self.assertEqual(snapshot(self.root), before)              # byte for byte: the uncommitted edit is back, the unrelated file never moved
        self.assertEqual(log, ["first rc 0", "audit rc 1"])

    def test_a_crashing_check_and_an_interrupt_roll_back(self):
        before = snapshot(self.root)
        for exc in (RuntimeError("boom"), KeyboardInterrupt()):
            t = txn.Tree(self.root)
            t.set_text("src/a.c", "int b;\r\n")

            def check():
                raise exc

            try:
                ok, _w, msg = txn.run_checked(t, ["src/a.c"], [("crash", check)], lambda *_: None)
                self.assertFalse(ok)
                self.assertIn("boom", msg)
            except KeyboardInterrupt:
                self.assertIsInstance(exc, KeyboardInterrupt)
            self.assertEqual(snapshot(self.root), before)

    def test_a_build_that_is_refused_writes_nothing(self):
        t = txn.Tree(self.root)
        t.set_text("src/a.c", "int b;\r\n")
        ok, written, msg = txn.run_checked(t, ["config/"], [])
        self.assertFalse(ok)
        self.assertEqual(written, [])
        self.assertIn("outside the allowlist", msg)
        self.assertEqual((self.root / "src/a.c").read_bytes(), b"int a;\r\n")


FUNC_PLAN = [{"addr": "00100000", "new": "fooUpdate", "source": "inferred", "reason": "inferred: it updates foo"},
             {"addr": "00100100", "new": "barBetter", "source": "provisional", "lane": "tlane", "why": "the body copies bar into the queue",
              "unsure": "whether the queue is the draw queue", "missing": "a trace of the draw order"}]


def make_repo(root):
    write(root, "src/a.c", "// FUN_00100000\r\nvoid FUN_00100000(void) { FUN_00100100(); }\r\n// FUN_00100100\r\nvoid FUN_00100100(void) {}\r\n")
    write(root, "include/a.h", "void FUN_00100000(void);\r\nvoid func_00100100(void);\r\n")
    write(root, "config/name_sources.txt", "other 00100200 inferred inferred: x\n")
    write(root, "config/name_reviewed.txt", "# ledger\n")
    write(root, "config/symbols_recovered.txt", b"")
    write(root, "config/symbol_addrs.txt", b"func_00100100 = 0x00100100; // type:func\r\n")
    write(root, "config/proto_names_baseline.txt",
          "# proto_names.py: baseline\n# may only shrink\nZed 0 a/b\nFUN_00100000 1 x/y\nFUN_00100000 0 p/q\nAlpha 0 FUN_00100000/other\nfunc_00100100 2 m/n\n")
    write(root, "config/proto_conflicts_baseline.txt", "# head\nFUN_00100000 | 2\nzzz | 1\n")
    write(root, "config/unrelated.txt", "work in progress that no rename may touch\n")


class RenameBuildTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        make_repo(self.root)
        self.plan = [dict(p) for p in FUNC_PLAN]
        for p in self.plan:
            p["addr"] = p["addr"]
        # load_plan normalises and validates provisional entries (reason, unsure, lane)
        plan_file = self.root / "plan.json"
        plan_file.write_text(json.dumps(self.plan), encoding="utf-8")
        self.plan = RN.load_plan(plan_file)
        self.before = snapshot(self.root)

    def tearDown(self):
        self.tmp.cleanup()

    def build(self, plan=None):
        tree = txn.Tree(self.root)
        built = RN.build(plan or self.plan, "src/a.c", tree, [], set())
        return tree, built

    def test_build_stages_every_output_and_writes_nothing(self):
        tree, built = self.build()
        self.assertEqual(snapshot(self.root), self.before)                  # nothing on the disk: this is what --dry-run is
        changed = tree.changed()
        self.assertEqual(sorted(changed), ["config/name_reviewed.txt", "config/name_sources.txt", "config/proto_conflicts_baseline.txt",
                                           "config/proto_names_baseline.txt", "include/a.h", "src/a.c"])
        self.assertNotIn("config/unrelated.txt", changed)
        self.assertIn(b"fooUpdate", changed["src/a.c"])
        self.assertIn(b"// Provisional name: whether the queue is the draw queue\r\n// FUN_00100100\r\nvoid barBetter", changed["src/a.c"])
        self.assertIn(b"fooUpdate 00100000 inferred", changed["config/name_sources.txt"])
        self.assertIn(b"barBetter 00100100 provisional", changed["config/name_sources.txt"])
        self.assertIn(b"barBetter 00100100 provisional medium tlane", changed["config/name_reviewed.txt"])
        self.assertEqual(built.allow(), sorted(changed))

    def test_proto_names_baseline_is_rekeyed_in_the_function_column_only_and_sorted(self):
        tree, _built = self.build()
        text = tree.changed()["config/proto_names_baseline.txt"].decode("latin-1")
        body = [ln for ln in text.splitlines() if not ln.startswith("#")]
        # re-keyed (both placeholder spellings of the address), a parameter NAME that spells the placeholder is not touched, sorted by (function, position)
        self.assertEqual(body, ["Alpha 0 FUN_00100000/other", "Zed 0 a/b", "barBetter 2 m/n", "fooUpdate 0 p/q", "fooUpdate 1 x/y"])
        self.assertEqual(text.splitlines()[:2], ["# proto_names.py: baseline", "# may only shrink"])
        conf = tree.changed()["config/proto_conflicts_baseline.txt"].decode("latin-1")
        self.assertEqual(conf, "# head\nfooUpdate | 2\nzzz | 1\n")

    def test_unrepresentable_evidence_is_refused_before_any_write(self):
        plan = [dict(self.plan[0], reason="inferred: sets the flag \u2192 on")]
        tree = txn.Tree(self.root)
        with self.assertRaises(txn.EncodeError) as ctx:
            RN.build(plan, "src/a.c", tree, [], set())
        self.assertIn("config/name_sources.txt", str(ctx.exception))
        self.assertEqual(snapshot(self.root), self.before)

    def test_a_collision_or_a_bad_data_entry_raises_before_any_write(self):
        write(self.root, "src/b.c", "int fooUpdate;\r\n")
        with self.assertRaises(RN.PlanError):
            self.build()
        self.assertEqual(snapshot(self.root).get("src/a.c"), self.before["src/a.c"])

    def test_injected_failure_after_register_ledger_and_audit_restores_exactly_the_written_files(self):
        # the lane had uncommitted edits in a config file the run also touches, and an unrelated modified file the run never touches
        write(self.root, "config/name_sources.txt", "other 00100200 inferred inferred: x\n# an uncommitted note of the lane\n")
        write(self.root, "config/unrelated.txt", "modified, uncommitted, unrelated\n")
        before = snapshot(self.root)
        tree, built = self.build()
        for failing in ("unit check", "tools/name_audit.py", "tools/name_dupes.py"):
            checks = [("unit check", lambda: (True, "")), ("tools/name_audit.py", lambda: (True, "")), ("tools/name_dupes.py", lambda: (True, ""))]
            checks = [(n, (lambda: (False, "injected")) if n == failing else f) for n, f in checks]
            tree2 = txn.Tree(self.root)
            built2 = RN.build(self.plan, "src/a.c", tree2, [], set())
            ok, written, msg = txn.run_checked(tree2, built2.allow(), checks, lambda *_: None)
            self.assertFalse(ok, failing)
            self.assertEqual(snapshot(self.root), before, failing)       # name_sources keeps the lane's uncommitted note; unrelated.txt never moved
            self.assertIn("restored", msg)
        ok, written, msg = txn.run_checked(tree, built.allow(), [], lambda *_: None)
        self.assertTrue(ok)
        after = snapshot(self.root)
        self.assertEqual(after["config/unrelated.txt"], before["config/unrelated.txt"])
        self.assertIn(b"# an uncommitted note of the lane", after["config/name_sources.txt"])


class RenameDataBuildTests(unittest.TestCase):
    def test_data_build_registers_in_memory_and_dry_run_equivalent_writes_nothing(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write(root, "src/a.c", "int DAT_007ce290;\r\nint get(void) { return DAT_007ce290; }\r\n")
            write(root, "include/a.h", "extern int D_007CE290;\r\n")
            write(root, "config/name_sources.txt", "other 00100200 inferred inferred: x\n")
            write(root, "config/symbols_recovered.txt", "DAT_007ce290 = 0x007ce290; // type:data size:0x4\r\nkeep = 0x00100000; // type:data\r\n")
            write(root, "config/unrelated.txt", "u\n")
            plan_file = root / "plan.json"
            plan_file.write_text(json.dumps([{"addr": "007ce290", "new": "gItemCount", "source": "inferred", "reason": "inferred: counts the items"}]), encoding="utf-8")
            before = snapshot(root)
            plan = RN.load_plan(plan_file)
            tree = txn.Tree(root)
            kept, mapping, skipped, counts, touched, (removed, added), lines, rows = RD.build(plan, tree, [], set())
            self.assertEqual(snapshot(root), before)
            self.assertEqual((removed, added, touched), (1, 1, ["include/a.h", "src/a.c"]))
            changed = tree.changed()
            self.assertIn(b"gItemCount = 0x007ce290; // type:data", changed["config/symbols_recovered.txt"])
            self.assertNotIn(b"DAT_007ce290", changed["config/symbols_recovered.txt"])
            self.assertNotIn("config/unrelated.txt", changed)
            self.assertIn(b"gItemCount 007ce290 inferred", changed["config/name_sources.txt"])


if __name__ == "__main__":
    unittest.main()
