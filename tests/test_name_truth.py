#!/usr/bin/env python3
"""tools/name_truth.py: the mechanical checks on synthetic contexts, the baseline gate, and (when the retail
ELF is configured) the committed baseline against the real tree."""

import os
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import name_truth as T  # noqa: E402


def fake(funcs, stems, units, ev=None, existing=None):
    """A Context stand-in: funcs {name: addr}, stems {alnum stem: literal}, units {addr: ([literals], how)}."""
    ctx = SimpleNamespace(funcs=funcs, stems=stems, ev=ev or {}, existing=existing or {}, p4=None)
    ctx.unit_of = lambda addr: units.get(addr, (None, ""))
    ctx.src_body = lambda addr: ""
    return ctx


class StemTests(unittest.TestCase):
    def test_stem_of(self):
        self.assertEqual(T.stem_of("sfl_card.c"), "sflcard")
        self.assertEqual(T.stem_of("_h_camp_status.c"), "hcampstatus")
        self.assertEqual(T.stem_of("src/Battle/btlCamera.c"), "btlcamera")

    def test_claimed_stem_is_the_longest_prefix(self):
        ctx = fake({}, {"bptex": "bp_tex.c", "bp": "x", "hcamp": "h_camp.c", "hcampstatus": "_h_camp_status.c"}, {})
        self.assertEqual(T.claimed_stem(ctx, "bpTexIsReady"), "bptex")
        self.assertEqual(T.claimed_stem(ctx, "h_campStatusUpdate"), "hcampstatus")
        self.assertIsNone(T.claimed_stem(ctx, "Vpad_HasEntries"))


class UnitTests(unittest.TestCase):
    stems = {"bptex": "bp_tex.c", "sflcard": "sfl_card.c", "hcamp": "h_camp.c", "hcampstatus": "_h_camp_status.c"}

    def run_unit(self, funcs, units):
        return T.check_unit(fake(funcs, self.stems, units))

    def test_a_name_in_another_units_code_is_a_finding(self):
        res = self.run_unit({"bpTexIsReady": 0x254F20}, {0x254F20: (["sfl_card.c"], "own")})
        self.assertEqual([(f[0], f[1]) for f in res], [("unit", "bpTexIsReady")])
        self.assertIn("sfl_card.c", res[0][3])

    def test_the_unit_that_matches_is_silent(self):
        self.assertEqual(self.run_unit({"sflCardIsLoadPending": 0x254F20}, {0x254F20: (["sfl_card.c"], "own")}), [])

    def test_a_part_of_one_module_is_not_a_contradiction(self):
        # h_camp.c and its _h_camp_status.c part are one module: one stem is a prefix of the other
        self.assertEqual(self.run_unit({"h_campUpdateNewItemTask": 1}, {1: (["_h_camp_status.c"], "own")}), [])

    def test_placeholders_and_unknown_units_are_silent(self):
        self.assertEqual(self.run_unit({"FUN_00254f20": 1, "bpTexIsReady": 2}, {1: (["sfl_card.c"], "own")}), [])

    def test_a_name_that_claims_no_known_unit_is_silent(self):
        self.assertEqual(self.run_unit({"Vpad_HasEntries": 1}, {1: (["eff_afpack.c"], "own")}), [])


class RoleTests(unittest.TestCase):
    def ev(self, regs, creators=()):
        """regs: [(creator, arg index, fn)]; creators: caller addresses that call kwlnTaskCreate."""
        ev = {}
        for caller, callee, idx, fn in regs:
            e = ev.setdefault(caller, {"strings": [], "calls": [callee], "fnargs": []})
            e["fnargs"].append((callee, idx, fn))
        for c in creators:
            ev.setdefault(c, {"strings": [], "calls": [], "fnargs": []})["calls"].append(0x194B20)
        return ev

    def test_roles_from_the_argument_positions(self):
        ev = self.ev([(0x10, 0x194B20, 3, 0x100), (0x10, 0x194B20, 4, 0x200),
                      (0x20, 0x194E10, 4, 0x300), (0x20, 0x194E10, 5, 0x400)])
        reg, creates = T._roles(SimpleNamespace(ev=ev))
        self.assertEqual({a: sorted(r) for a, r in reg.items()},
                         {0x100: ["update"], 0x200: ["destroy"], 0x300: ["update"], 0x400: ["destroy"]})
        self.assertIn(0x10, creates)

    def test_update_registered_as_destroy_is_a_finding(self):
        ev = self.ev([(0x10, 0x194B20, 4, 0x100)])
        for a in (0x100, 0x10):
            ev.setdefault(a, {"strings": [], "calls": [], "fnargs": []})
        ctx = fake({"K_Foo_UpdateBarTask": 0x100, "K_Foo_DestroyBarTask": 0x100}, {}, {}, ev=ev)
        res = T.check_role(ctx)
        self.assertEqual([(f[1]) for f in res], ["K_Foo_UpdateBarTask"])

    def test_create_task_that_creates_nothing_is_a_finding(self):
        ev = self.ev([], creators=[0x50])
        ev[0x60] = {"strings": [], "calls": [], "fnargs": []}
        ctx = fake({"gmRootCreateTask": 0x50, "gmFooCreateTask": 0x60}, {}, {}, ev=ev)
        self.assertEqual([f[1] for f in T.check_role(ctx)], ["gmFooCreateTask"])


class ReasonTests(unittest.TestCase):
    def reasons(self, lines):
        existing = {n: ("%08x" % (0x100 + i), "inferred", ev) for i, (n, ev) in enumerate(lines)}
        ctx = SimpleNamespace(existing=existing, found={n: 1 for n, _ in lines})
        return [f[1] for f in T.check_reason(ctx)]

    def test_forwarding_and_empty_reasons(self):
        self.assertEqual(self.reasons([
            ("a", "inferred: forwards to FUN_00322ab0"), ("b", "inferred:"), ("c", "inferred: calls memcpy"),
            ("d", "inferred: wrapper for kwlnTaskSetFlags"), ("e", "inferred: returns the work's request halfword"),
            ("f", "inferred: forwards the dispatch work's three arguments to the dispatcher and reports success"),
            ("g", "inferred: stores the packed colour into the instance's tint word"),
        ]), ["a", "b", "c", "d"])


class ProvisionalTests(unittest.TestCase):
    """A provisional name is checked like an inferred one (docs/naming.md): same unit / reason checks, a different evidence shape."""

    GOOD = ("provisional: reads the task name string and registers the update callback; unsure: the second callback may be a "
            "destroy hook; missing: a retail trace of the task running it")

    def reasons(self, lines):
        existing = {n: ("%08x" % (0x100 + i), "provisional", ev) for i, (n, ev) in enumerate(lines)}
        ctx = SimpleNamespace(existing=existing, found={n: 1 for n, _ in lines})
        return [f[1] for f in T.check_reason(ctx)]

    def test_the_why_part_is_the_reason(self):
        self.assertEqual(self.reasons([
            ("a", self.GOOD),
            ("b", "provisional: forwards to FUN_00322ab0; unsure: whether it also clears the flag; missing: a trace of the caller"),
            ("c", "provisional: x; unsure: whether it also clears the flag; missing: a trace of the caller"),
            ("d", "inferred: stores the packed colour into the instance's tint word"),          # not the provisional shape
            ("e", "provisional: stores the packed colour"),                                    # parts missing
        ]), ["b", "c", "d", "e"])

    def test_the_unit_check_reads_a_provisional_name_like_any_other(self):
        stems = {"bptex": "bp_tex.c", "sflcard": "sfl_card.c"}
        ctx = fake({"bpTexIsReady": 0x254F20}, stems, {0x254F20: (["sfl_card.c"], "own")},
                   existing={"bpTexIsReady": ("00254f20", "provisional", self.GOOD)})
        self.assertEqual([f[1] for f in T.check_unit(ctx)], ["bpTexIsReady"])

    def test_only_retail_text_and_vendor_classes_are_exempt_from_outlier_and_p4(self):
        import inspect
        for fn in (T.check_outlier, T.check_p4):
            exempt = [line for line in inspect.getsource(fn).splitlines() if "debug-string" in line]
            self.assertTrue(exempt, fn.__name__)
            self.assertFalse(any("provisional" in line for line in exempt), fn.__name__)

    def test_the_report_counts_provisional_names(self):
        import contextlib
        import io
        ctx = SimpleNamespace(existing={"x": ("00000100", "provisional", self.GOOD)}, funcs={"x": 0x100}, p4=None)
        args = SimpleNamespace(list=None, gate=False, update=False, prune_stale=False, no_p4=False)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            T.report(ctx, [("unit", "x", 0x100, "detail")], args)
        self.assertIn("1 provisional name(s) are checked like inferred ones", out.getvalue())
        self.assertIn("provisional 1", out.getvalue())          # the unit finding is listed under its recorded class


class CitedTests(unittest.TestCase):
    def test_what_an_evidence_column_cites(self):
        m = T.CITED.match('file:datCalc.c; K_Assert("datCalc.c", 0x162a) unless sk')
        self.assertEqual(m.group("f"), "datCalc.c")
        m = T.CITED.match('string:"fclBankManagerRequest:Bank Hit[%d]!!!\\n"; prints it')
        self.assertEqual(m.group("s"), "fclBankManagerRequest:Bank Hit[%d]!!!\\n")
        self.assertIsNone(T.CITED.match("vendor symbol (family prefix)"))


class SkeletonTests(unittest.TestCase):
    def test_immediates_and_targets_do_not_matter_registers_do(self):
        addiu = lambda rt, rs, imm: (9 << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)
        jal = lambda t: (3 << 26) | (t >> 2)
        a = [addiu(4, 4, 8), jal(0x100000), 0x03E00008]
        b = [addiu(4, 4, 0x40), jal(0x200000), 0x03E00008]
        c = [addiu(5, 4, 8), jal(0x100000), 0x03E00008]
        self.assertEqual(T._skeleton(a), T._skeleton(b))
        self.assertNotEqual(T._skeleton(a), T._skeleton(c))


class BaselineTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.orig = T.BASELINE
        T.BASELINE = Path(self.tmp.name) / "name_truth_baseline.txt"

    def tearDown(self):
        T.BASELINE = self.orig
        self.tmp.cleanup()

    def args(self, **kw):
        base = dict(list=None, gate=True, update=False, prune_stale=False, no_p4=False)
        base.update(kw)
        return SimpleNamespace(**base)

    def ctx(self):
        return SimpleNamespace(existing={"x": ("00000100", "inferred", "")}, funcs={"x": 0x100}, p4=None)

    def test_new_finding_fails_the_gate_a_listed_one_passes(self):
        res = [("unit", "x", 0x100, "detail")]
        self.assertEqual(T.report(self.ctx(), res, self.args()), 1)          # no baseline: new finding
        T.write_baseline(res)
        self.assertEqual(T.read_baseline(), {("unit", "x", "00000100")})
        self.assertEqual(T.report(self.ctx(), res, self.args()), 0)
        # a renamed function with the same problem is a new finding
        res2 = [("unit", "y", 0x100, "detail")]
        self.assertEqual(T.report(self.ctx(), res2, self.args()), 1)

    def test_a_vanished_finding_is_only_reported_and_prunable(self):
        T.write_baseline([("unit", "x", 0x100, "d"), ("role", "z", 0x200, "d")])
        self.assertEqual(T.report(self.ctx(), [("unit", "x", 0x100, "d")], self.args()), 0)
        T.report(self.ctx(), [("unit", "x", 0x100, "d")], self.args(prune_stale=True, gate=False))
        self.assertEqual(T.read_baseline(), {("unit", "x", "00000100")})


@unittest.skipUnless(os.environ.get("P3_RETAIL_ELF") and Path(os.environ.get("P3_RETAIL_ELF", "")).is_file(),
                     "needs the retail ELF (P3_RETAIL_ELF)")
class TreeTests(unittest.TestCase):
    def test_the_baseline_covers_every_finding(self):
        ctx = T.Context(with_p4=False)
        res = T.findings(ctx)
        base = T.read_baseline()
        new = [T.key(f) for f in res if T.key(f) not in base]
        self.assertEqual(new, [], "findings missing from config/name_truth_baseline.txt")

    def test_the_known_wrong_names_are_caught(self):
        # namerev1's runtime-traced review: bpTex* is the sfl_card.c unit, fclCombine003cf160 asserts fclBankManager.c
        ctx = T.Context(with_p4=False)
        hit = {f[1] for f in T.check_unit(ctx)}
        for name in ("bpTexIsReady", "fclCombine003cf160"):
            if name in ctx.funcs:
                self.assertIn(name, hit)
        # frFont* and btlCamera* names inside the mdlEffect.c unit are the other pattern (audit idx 48)
        odd = {f[1] for f in T.check_outlier(ctx)}
        for name in ("frFontDrawListDefault", "btlCameraResetToDefault"):
            if name in ctx.funcs:
                self.assertIn(name, odd)


if __name__ == "__main__":
    unittest.main()
