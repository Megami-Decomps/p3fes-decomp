#!/usr/bin/env python3
"""tools/review_dossier.py: the sets, the trace / twin / prior readers, the dossier of a synthetic function and the verdict writer
(validation, ledger rows, rename plan entries) on scratch files."""

import json
import sys
import tempfile
import types
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import review_dossier as RD  # noqa: E402

PROV = ("provisional: it reads the task name string; unsure: the update callback may be a destroy hook; "
        "missing: a retail trace of the task running it")
REGISTRY = {
    "fooUpdate": ("00100000", "upstream-map", "upstream:config/symbol_addrs.txt:0x00100000"),
    "fooCreate": ("00100100", "upstream-map", "upstream:config/symbol_addrs.txt:0x00100100; unit witnessed: assert foo.c"),
    "fooDone": ("00100200", "upstream-map", "upstream:config/symbol_addrs.txt:0x00100200"),
    "fooWrong": ("00100300", "inferred", "inferred: draws the foo quad"),
    "fooMaybe": ("00100400", "provisional", PROV),
    "barInit": ("00100500", "p4-twin", "P4 0x00200500 barInit"),
}
LEDGER = """# header
fooDone 00100200 right high honesty-1
fooWrong 00100300 partly medium honesty-1
fooWrong 00100300 wrong medium namerev1 -> fooDrawQuad
fooMaybe 00100400 provisional medium r2foo
"""
TRACE_TOP = """# addr\tname\tfile\tarea\troutes\tflips\tcalls\tfirst_flip\tcontexts\tclass\tbest   (all flips of the routes: 1000)
00100000\tfooUpdate\tsrc/foo.c\tfoo.c\tnewgame,tartarus\t40\t80\t12\t3\tmixed\ttask=Foo(1.00,0.1,0.0) x
00100500\tbarInit\tsrc/foo.c\tfoo.c\tnewgame\t1\t1\t0\t1\tboot\tboot(1.00,0.0,1.00)
"""
TRACE_W1 = """# addr\tname\tfile\tarea\troutes\tflips\tcalls\tfirst_flip\tcontexts\tclass\tbest   (all flips of the routes: 5000)
00100000\tfooUpdate\t\t\tbt,gc\t400\t900\t12\t9\tsituation:task=Foo\ttask=Foo(1.00,0.2,0.0)
"""

FOO_C = """// FUN_00100000
void fooUpdate(FooWork* work)
{
    work->counter += 1;
    fooCreate("FooTask");
}

/* Creates the foo task. */
// FUN_00100100 NONMATCHING
void fooCreate(const char* name)
{
    gFooWork = NULL;
}

// FUN_00100200
void fooDone(void)
{
    fooUpdate(gFooWork);
}
"""


def fake_index():
    funcs = {
        0x100000: {"name": "fooUpdate", "path": Path("src/foo.c"), "rel": "src/foo.c", "line": 1, "sig": "void fooUpdate(FooWork* work)",
                   "body": ["void fooUpdate(FooWork* work)", "{", "    work->counter += 1;", "    fooCreate(\"FooTask\");", "}"],
                   "doc": [], "nonmatching": False},
        0x100100: {"name": "fooCreate", "path": Path("src/foo.c"), "rel": "src/foo.c", "line": 9, "sig": "void fooCreate(const char* name)",
                   "body": ["void fooCreate(const char* name)", "{", "    gFooWork = NULL;", "}"],
                   "doc": ["/* Creates the foo task. */"], "nonmatching": True},
        0x100200: {"name": "fooDone", "path": Path("src/foo.c"), "rel": "src/foo.c", "line": 15, "sig": "void fooDone(void)",
                   "body": ["void fooDone(void)", "{", "    fooUpdate(gFooWork);", "}"], "doc": [], "nonmatching": False},
    }
    return types.SimpleNamespace(funcs=funcs)


def make_ctx(tmp=None, **extra):
    ledger = {}
    tmp = tmp or Path(tempfile.mkdtemp())
    path = tmp / "ledger.txt"
    path.write_text(LEDGER, encoding="utf-8")
    ledger = RD.read_ledger_rows(path)
    windows = {0x100000: 64, 0x100100: 32, 0x100200: 48, 0x100300: 16, 0x100400: 16, 0x100500: 16}
    kw = dict(twins={0x100500: [(0x200500, True)]}, p4_names={0x200500: "barInit", 0x300000: "fooUpdate"}, status={0x100000: "MATCH"})
    kw.update(extra)
    ctx = RD.Context(REGISTRY, ledger, fake_index(), windows, **kw)
    ctx._group_cache = {"src/foo.c": "engine"}
    return ctx


class ReaderTests(unittest.TestCase):
    def test_parse_addr(self):
        self.assertEqual(RD.parse_addr("0x00100570"), 0x100570)
        self.assertEqual(RD.parse_addr("100570"), 0x100570)
        self.assertIsNone(RD.parse_addr("fooUpdate"))
        self.assertIsNone(RD.parse_addr("123456789"))

    def test_ledger_rows_keep_order_and_notes(self):
        with tempfile.TemporaryDirectory() as t:
            p = Path(t) / "l.txt"
            p.write_text(LEDGER, encoding="utf-8")
            rows = RD.read_ledger_rows(p)
            self.assertEqual([r["verdict"] for r in rows["fooWrong"]], ["partly", "wrong"])
            self.assertEqual(rows["fooWrong"][-1]["note"], "-> fooDrawQuad")
            self.assertEqual(RD.last_verdict(rows["fooWrong"]), "wrong")
            self.assertEqual(RD.last_verdict(rows["nothing"]), "")

    def test_twins_and_windows(self):
        with tempfile.TemporaryDirectory() as t:
            p = Path(t) / "twins.json"
            p.write_text(json.dumps({"00100500": [["00200500", True]], "00100980": [], "00101000": [["00455100", False], ["00455200", True]]}))
            twins = RD.read_twins(p)
            self.assertEqual(twins[0x100500], [(0x200500, True)])
            self.assertEqual(twins[0x100980], [])
            self.assertEqual(len(twins[0x101000]), 2)
            self.assertEqual(RD.read_twins(Path(t) / "missing.json"), {})

    def test_trace_profiles(self):
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            (root / "profile.tsv").write_text(TRACE_TOP, encoding="utf-8")
            (root / "w1").mkdir()
            (root / "w1" / "profile.tsv").write_text(TRACE_W1, encoding="utf-8")
            rows, sets = RD.read_trace(root)
            self.assertEqual(sets, [("top", 1000), ("w1", 5000)])
            self.assertEqual([r["set"] for r in rows[0x100000]], ["top", "w1"])
            self.assertEqual(rows[0x100000][1]["calls"], "900")
            self.assertEqual(rows[0x100000][0]["klass"], "mixed")
            self.assertIn("ran in 2 of 2", RD.trace_summary(rows[0x100000], sets))
            self.assertIn("never ran in any of the 2", RD.trace_summary([], sets))
            self.assertEqual(RD.read_trace(root / "absent"), ({}, []))

    def test_prior_notes(self):
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            (root / "a.tsv").write_text("function\t00100000\tfooUpdate\tfooRun\tmedium\n00100999 other\n", encoding="utf-8")
            (root / "b.tsv").write_text("see 0x00100000 and 00100100 in one row\n", encoding="utf-8")
            hits, counts = RD.scan_prior(root, [0x100000, 0x100100, 0x100200])
            self.assertEqual([f for f, _t in hits[0x100000]], ["a.tsv", "b.tsv"])
            self.assertEqual(counts[0x100100], 1)
            self.assertNotIn(0x100200, hits)

    def test_tokens_drop_the_address(self):
        self.assertEqual(RD.tokens("bpRoot001fec30"), RD.tokens("bpRoot"))
        self.assertIn("formation", RD.tokens("btlFormationGetIndex"))
        self.assertNotIn("001fec30", RD.tokens("bpRoot001fec30"))
        self.assertNotIn("fec", RD.tokens("bpRoot001fec30"))


class SelectionTests(unittest.TestCase):
    def test_sets(self):
        ctx = make_ctx()
        names = lambda s: [n for _a, n in ctx.set_of(s)]  # noqa: E731
        self.assertEqual(names("upstream-unreviewed"), ["fooUpdate", "fooCreate"])      # fooDone is `right`
        self.assertEqual(names("known-wrong"), ["fooWrong"])
        self.assertEqual(names("provisional"), ["fooMaybe"])
        self.assertEqual(names("upstream"), ["fooUpdate", "fooCreate", "fooDone"])
        self.assertEqual(len(names("all")), 6)
        with self.assertRaises(ValueError):
            ctx.set_of("nonsense")

    def test_select_by_name_address_and_filters(self):
        ctx = make_ctx()
        self.assertEqual(RD.select(ctx, ["fooDone", "00100000"]), [(0x100200, "fooDone"), (0x100000, "fooUpdate")])
        self.assertEqual(RD.select(ctx, which="upstream-unreviewed", group="engine"), [(0x100000, "fooUpdate"), (0x100100, "fooCreate")])
        self.assertEqual(RD.select(ctx, which="upstream-unreviewed", group="battle"), [])
        self.assertEqual(RD.select(ctx, which="upstream-unreviewed", file="foo.c"), [(0x100000, "fooUpdate"), (0x100100, "fooCreate")])
        self.assertEqual(RD.select(ctx, which="upstream-unreviewed", split=(1, 2)), [(0x100000, "fooUpdate")])
        self.assertEqual(RD.select(ctx, which="upstream-unreviewed", split=(2, 2)), [(0x100100, "fooCreate")])
        with self.assertRaises(SystemExit):
            RD.select(ctx, ["noSuchName"])

    def test_split_parse(self):
        self.assertEqual(RD.parse_split("2/3"), (2, 3))
        for bad in ("0/3", "4/3", "x", "1-2"):
            with self.assertRaises(SystemExit):
                RD.parse_split(bad)

    def test_slices_cover_the_set_exactly_once(self):
        ctx = make_ctx()
        everything = RD.select(ctx, which="all")
        parts = [RD.select(ctx, which="all", split=(k, 3)) for k in (1, 2, 3)]
        self.assertEqual(sum(parts, []), everything)


class DossierTests(unittest.TestCase):
    def setUp(self):
        self.ctx = make_ctx(trace={0x100000: [{"set": "top", "routes": "newgame,tartarus", "flips": "40", "calls": "80", "first_flip": "12",
                                               "contexts": "3", "klass": "mixed", "best": "task=Foo(1.00,0.1,0.0)"}]},
                            trace_sets=[("top", 1000), ("w1", 5000)])

    def test_fields(self):
        d = RD.dossier(self.ctx, 0x100000, "fooUpdate", with_prior=False)
        self.assertEqual(d["file"], "src/foo.c")
        self.assertEqual(d["status"], "MATCH")
        self.assertEqual(d["sets"], ["upstream-unreviewed"])
        self.assertEqual(d["callees"], ["fooCreate [upstream-map]"])
        self.assertEqual(d["callers"], ["fooDone [upstream-map right] (foo.c)"])
        self.assertEqual(d["strings"], ["FooTask"])
        self.assertIn("counter", d["fields"])
        self.assertIn("ran in 1 of 2", d["trace_summary"])
        self.assertIn("trace", d["kinds"])
        self.assertIn("callers", d["kinds"])
        self.assertIn("file", d["words"]["foo"])
        self.assertIn("update", d["words"])
        self.assertEqual(d["words"]["update"], ["p4"])         # only the same-named P4 function says it

    def test_twin_pair_and_same_name(self):
        d = RD.dossier(self.ctx, 0x100500, "barInit", with_prior=False)
        self.assertEqual(d["p4"]["pair_count"], 1)
        p = d["p4"]["pairs"][0]
        self.assertEqual(p["p4addr"], "00200500")
        self.assertTrue(p["shares_word"] and p["matched_c"] and not p["placeholder"])
        self.assertIn("p4-twin", d["kinds"])
        d = RD.dossier(self.ctx, 0x100000, "fooUpdate", with_prior=False)
        self.assertEqual(d["p4"]["pairs"], [])
        self.assertEqual(d["p4"]["same_name"], ["00300000 fooUpdate"])

    def test_known_wrong_shows_every_row(self):
        d = RD.dossier(self.ctx, 0x100300, "fooWrong", with_prior=False)
        self.assertEqual(d["sets"], ["known-wrong"])
        text = RD.render_text(d)
        self.assertIn("partly medium honesty-1 | wrong medium namerev1 -> fooDrawQuad", text)

    def test_provisional_is_in_its_own_set_only(self):
        d = RD.dossier(self.ctx, 0x100400, "fooMaybe", with_prior=False)
        self.assertEqual(d["sets"], ["provisional"])

    def test_text_and_json_render(self):
        d = RD.dossier(self.ctx, 0x100100, "fooCreate", body=3, with_prior=False)
        text = RD.render_text(d)
        self.assertIn("fooCreate  0x00100100", text)
        self.assertIn("NONMATCHING marker", text)
        self.assertIn("unit-assert", text)
        self.assertIn("never ran" if not d["trace"] else "trace", text)
        self.assertIn("retail  : not available", text)
        self.assertIn("body (first 3 of 4 lines)", text)
        self.assertTrue(RD.render_text(d, md=True).startswith("#### fooCreate"))
        json.dumps(d, default=str)

    def test_a_name_with_no_source_still_renders(self):
        ctx = make_ctx()
        ctx.registry["Rw_sdk"] = ("00480000", "upstream-map", "upstream:x; SDK-named, binding from the map")
        ctx.addr_name[0x480000] = "Rw_sdk"
        d = RD.dossier(ctx, 0x480000, "Rw_sdk")
        self.assertEqual(d["group"], "nounit")
        self.assertIn("no src definition", RD.render_text(d))


class VerdictTests(unittest.TestCase):
    def rows(self, text):
        with tempfile.TemporaryDirectory() as t:
            p = Path(t) / "v.tsv"
            p.write_text(text, encoding="utf-8")
            return RD.read_verdict_rows(p)

    def check(self, text, **kw):
        ledger = RD.read_ledger_rows(self._ledger())
        return RD.check_rows(self.rows(text), REGISTRY, ledger, **kw)

    def _ledger(self):
        d = tempfile.mkdtemp()
        p = Path(d) / "l.txt"
        p.write_text(LEDGER, encoding="utf-8")
        return p

    def test_header_and_positional_forms(self):
        a = self.rows("name\tverdict\tconfidence\tlane\tnew\tevidence\nfooUpdate\tright\thigh\tr5u1\t\tcallers all agree\n")
        self.assertEqual((a[0]["name"], a[0]["verdict"], a[0]["lane"], a[0]["evidence"]), ("fooUpdate", "right", "r5u1", "callers all agree"))
        b = self.rows("# c\nfooUpdate\tright\thigh\tr5u1\t\tcallers all agree\n")
        self.assertEqual(b[0]["evidence"], "callers all agree")
        with self.assertRaises(RD.VerdictError):
            self.rows("name\tverdict\tbogus\nx\ty\tz\n")

    def test_good_rows(self):
        good, bad, skipped = self.check("fooUpdate\tright\thigh\tr5u1\t\tthe task update callback of the foo task\n"
                                        "fooCreate\tunverifiable\tlow\tr5u1\t\t\n")
        self.assertEqual(bad, [])
        self.assertEqual([RD.ledger_row(r) for r in good], ["fooUpdate 00100000 right high r5u1", "fooCreate 00100100 unverifiable low r5u1"])

    def test_refusals(self):
        text = ("nope\tright\thigh\tr5u1\t\tsome evidence here\n"                      # unknown name
                "fooUpdate\tcorrect\thigh\tr5u1\t\tsome evidence here\n"               # verdict
                "fooCreate\tright\tsure\tr5u1\t\tsome evidence here\n"                 # confidence
                "fooDone\tright\tlow\tr5u1\t\tsome evidence here\n"                    # right + low
                "fooMaybe\tright\thigh\tr5u1\t\tsome evidence here\n"                  # provisional
                "barInit\tright\thigh\tbad lane\t\tsome evidence here\n"               # lane
                "fooWrong\twrong\thigh\tr5u1\t\tshort\n"                               # evidence
                "fooUpdate\tright\thigh\tr5u1\t\tsome evidence here\n"                 # repeats line of the 2nd row's name
                "barInit\tright\thigh\tr5u1\tbarNew\tsome evidence here\n")            # new with right
        good, bad, _s = self.check(text)
        self.assertEqual(good, [])
        problems = {}
        for _l, name, why in bad:
            problems[name] = problems.get(name, "") + why
        self.assertIn("not a name", problems["nope"])
        self.assertIn("verdict", problems["fooUpdate"])
        self.assertIn("confidence", problems["fooCreate"])
        self.assertIn("unverifiable", problems["fooDone"])
        self.assertIn("provisional", problems["fooMaybe"])
        self.assertIn("lane", problems["barInit"])
        self.assertIn("evidence", problems["fooWrong"])
        self.assertEqual(len(bad), 9)
        self.assertTrue(any("repeated" in why for _l, _n, why in bad))
        good, bad, _s = self.check("fooDone\tright\tlow\tr5u1\t\tsome evidence here\n", allow_right_low=True)
        self.assertEqual((len(good), bad), (1, []))

    def test_address_column_is_checked(self):
        good, bad, _s = self.check("name\tverdict\tconfidence\tlane\tevidence\taddr\nfooUpdate\tright\thigh\tr5u1\tsome evidence here\t00100001\n")
        self.assertIn("disagrees", bad[0][2])
        good, bad, _s = self.check("name\tverdict\tconfidence\tlane\tevidence\taddr\nfooUpdate\tright\thigh\tr5u1\tsome evidence here\t0x00100000\n")
        self.assertEqual((len(good), bad), (1, []))

    def test_same_last_row_is_skipped(self):
        good, bad, skipped = self.check("fooDone\tright\thigh\tr5u2\t\tcallers all agree here\n")
        self.assertEqual((good, bad, len(skipped)), ([], [], 1))

    def test_replacement_rows_and_plan(self):
        good, bad, _s = self.check("fooWrong\twrong\thigh\tr5u1\tfooDrawFrame\tretail: it fills a transition and draws nothing\n"
                                   "fooUpdate\tpartly\tmedium\tr5u1\tfooTick\tit only counts frames\t\tthe counter may be a timer\tthe reader of the counter\n")
        self.assertEqual(bad, [])
        self.assertTrue(RD.ledger_row(good[0]).startswith("fooWrong 00100300 wrong high r5u1 -> fooDrawFrame (retail: it fills"))
        plan = RD.plan_entries(good, fake_index())
        self.assertEqual(plan[0], {"addr": "00100300", "old": "fooWrong", "new": "fooDrawFrame", "source": "inferred",
                                   "reason": "inferred: retail: it fills a transition and draws nothing"})
        self.assertEqual(plan[1]["source"], "provisional")
        self.assertEqual((plan[1]["unsure"], plan[1]["missing"], plan[1]["lane"], plan[1]["file"]),
                         ("the counter may be a timer", "the reader of the counter", "r5u1", "src/foo.c"))

    def test_medium_replacement_needs_its_doubt(self):
        good, bad, _s = self.check("fooUpdate\tpartly\tmedium\tr5u1\tfooTick\tit only counts frames\n")
        with self.assertRaises(RD.VerdictError):
            RD.plan_entries(good, fake_index())

    def test_command_writes_and_dry_run_does_not(self):
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            ledger = root / "ledger.txt"
            ledger.write_bytes(LEDGER.replace("\n", "\r\n").encode())
            tsv = root / "v.tsv"
            tsv.write_text("fooUpdate\tright\thigh\tr5u1\t\tcallers all agree on the update role\n", encoding="utf-8")
            ns = types.SimpleNamespace(file=str(tsv), ledger=str(ledger), dry_run=True, skip_bad=False, allow_right_low=False, plan_out=None, log=None)
            real = RD.N.read_sources
            RD.N.read_sources = lambda: (dict(REGISTRY), list(REGISTRY))
            try:
                before = ledger.read_bytes()
                self.assertEqual(RD.cmd_verdict(ns), 0)
                self.assertEqual(ledger.read_bytes(), before)
                ns.dry_run = False
                ns.log = str(root / "log.tsv")
                self.assertEqual(RD.cmd_verdict(ns), 0)
            finally:
                RD.N.read_sources = real
            after = ledger.read_bytes()
            self.assertTrue(after.endswith(b"fooUpdate 00100000 right high r5u1\r\n"))
            self.assertEqual(after.count(b"\r\n"), after.count(b"\n"))
            self.assertIn("callers all agree", (root / "log.tsv").read_text())
            # the row now exists: the same file is skipped, not written twice
            rows = RD.read_ledger_rows(ledger)
            self.assertEqual(RD.last_verdict(rows["fooUpdate"]), "right")

    def test_a_refused_row_blocks_the_write(self):
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            ledger = root / "ledger.txt"
            ledger.write_text(LEDGER, encoding="utf-8")
            tsv = root / "v.tsv"
            tsv.write_text("fooUpdate\tright\thigh\tr5u1\t\tcallers all agree on the update role\nnope\tright\thigh\tr5u1\t\tsome evidence here\n",
                           encoding="utf-8")
            ns = types.SimpleNamespace(file=str(tsv), ledger=str(ledger), dry_run=False, skip_bad=False, allow_right_low=False, plan_out=None, log=None)
            real = RD.N.read_sources
            RD.N.read_sources = lambda: (dict(REGISTRY), list(REGISTRY))
            try:
                self.assertEqual(RD.cmd_verdict(ns), 1)
                self.assertEqual(ledger.read_text(), LEDGER)
                ns.skip_bad = True
                self.assertEqual(RD.cmd_verdict(ns), 0)
            finally:
                RD.N.read_sources = real
            self.assertTrue(ledger.read_text().endswith("fooUpdate 00100000 right high r5u1\n"))


class RealTreeTests(unittest.TestCase):
    """The real registry and ledger of this tree: the sets are consistent with each other."""

    def test_real_sets(self):
        registry, _order = RD.N.read_sources()
        ledger = RD.read_ledger_rows()
        ctx = RD.Context(registry, ledger, None, {})
        unrev = {n for _a, n in ctx.set_of("upstream-unreviewed")}
        wrong = {n for _a, n in ctx.set_of("known-wrong")}
        prov = {n for _a, n in ctx.set_of("provisional")}
        self.assertFalse(unrev & wrong, "an unreviewed name has no verdict, a known-wrong one has")
        self.assertFalse(unrev & prov)
        self.assertTrue(all(registry[n][1] == "upstream-map" for n in unrev))
        self.assertTrue(all(RD.last_verdict(ledger[n]) in ("wrong", "partly") for n in wrong))
        self.assertTrue(all(registry[n][1] == "provisional" for n in prov))


if __name__ == "__main__":
    unittest.main()
