#!/usr/bin/env python3
"""tools/return_audit.py: results the C never returns but retail's callers read.

The retail side is tested on hand-encoded R5900 words (the analysis decodes them with rabbitizer, as it decodes the executable); the source side on small temporary
trees; the judgement (allowlist, frozen seed, vendor baseline) on fake findings."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import return_audit as R  # noqa: E402

V0, A0, S0, RA = 2, 4, 16, 31


# ---- a tiny assembler: just the words the analysis cares about
def addiu(rt, rs, imm):
    return (9 << 26) | (rs << 21) | (rt << 16) | (imm & 0xffff)


def lw(rt, off, rs):
    return (0x23 << 26) | (rs << 21) | (rt << 16) | (off & 0xffff)


def sw(rt, off, rs):
    return (0x2b << 26) | (rs << 21) | (rt << 16) | (off & 0xffff)


def daddu(rd, rs, rt):
    return (rs << 21) | (rt << 16) | (rd << 11) | 0x2d


def jal(target):
    return (3 << 26) | ((target >> 2) & 0x3ffffff)


def j(target):
    return (2 << 26) | ((target >> 2) & 0x3ffffff)


def bne(rs, rt, off):
    return (5 << 26) | (rs << 21) | (rt << 16) | (off & 0xffff)


def b(off):
    return (4 << 26) | (off & 0xffff)          # beq $zero, $zero


def movn(rd, rs, rt):
    return (rs << 21) | (rt << 16) | (rd << 11) | 0x0b


def mtc1(rt, fs):
    return (0x11 << 26) | (4 << 21) | (rt << 16) | (fs << 11)


def swc1(ft, off, rs):
    return (0x39 << 26) | (rs << 21) | (ft << 16) | (off & 0xffff)


JR_RA = 0x03e00008
NOP = 0


def fn(addr, words):
    return R.Fn(addr, [R.decode(w, addr + 4 * i) for i, w in enumerate(words)])


class ResultUseTests(unittest.TestCase):
    def test_a_store_of_v0_after_the_call_is_a_read(self):
        f = fn(0x1000, [jal(0x2000), NOP, sw(V0, 0, S0), JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0), (True, False, True, True))

    def test_a_result_returned_on_is_a_pass_through_not_a_read(self):
        f = fn(0x1000, [jal(0x2000), NOP, JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0), (False, False, True, True))

    def test_an_overwrite_before_the_return_kills_it(self):
        f = fn(0x1000, [jal(0x2000), NOP, addiu(V0, 0, 1), JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0), (False, False, False, True))     # $f0 is untouched: a float pass-through candidate only

    def test_the_delay_slot_of_the_return_may_overwrite_it(self):
        f = fn(0x1000, [jal(0x2000), NOP, JR_RA, addiu(V0, 0, 1)])
        self.assertEqual(R.result_use(f, 0), (False, False, False, True))

    def test_the_delay_slot_of_the_call_runs_before_the_callee(self):
        # `jal f; move $a0,$v0` reads v0 BEFORE the callee: it is not the callee's result
        f = fn(0x1000, [jal(0x2000), daddu(A0, V0, 0), JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0), (False, False, True, True))

    def test_the_arguments_of_a_later_call_are_reads(self):
        f = fn(0x1000, [jal(0x2000), NOP, daddu(A0, V0, 0), jal(0x3000), NOP, JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0)[:2], (True, False))

    def test_an_unconditional_branch_has_no_fallthrough(self):
        # jal f; nop; b over; nop; <dead: reads v0>; over: jr ra
        f = fn(0x1000, [jal(0x2000), NOP, b(3), NOP, sw(V0, 0, S0), JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0)[0], False)

    def test_a_conditional_branch_reaches_both_sides(self):
        # jal f; nop; bne s0,0,out; nop; sw v0 (fall-through); out: jr ra
        f = fn(0x1000, [jal(0x2000), NOP, bne(S0, 0, 2), NOP, sw(V0, 0, S0), JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0), (True, False, True, True))

    def test_a_conditional_move_does_not_kill(self):
        f = fn(0x1000, [jal(0x2000), NOP, movn(V0, S0, A0), sw(V0, 0, S0), JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0)[0], True)

    def test_a_float_result_is_read_through_f0(self):
        f = fn(0x1000, [jal(0x2000), NOP, swc1(0, 0, S0), JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0), (False, True, True, True))

    def test_a_write_of_f0_kills_the_float_result(self):
        f = fn(0x1000, [jal(0x2000), NOP, mtc1(0, 0), swc1(0, 0, S0), JR_RA, NOP])
        self.assertEqual(R.result_use(f, 0)[1], False)
        self.assertEqual(R.result_use(f, 0)[3], False)


class RetSourcesTests(unittest.TestCase):
    def test_untouched(self):
        self.assertEqual(R.ret_sources(fn(0x1000, [JR_RA, NOP])), "n")

    def test_written_here(self):
        self.assertEqual(R.ret_sources(fn(0x1000, [addiu(V0, 0, 3), JR_RA, NOP])), "v")

    def test_the_result_of_the_last_call(self):
        self.assertEqual(R.ret_sources(fn(0x1000, [jal(0x2000), NOP, JR_RA, NOP])), "c")

    def test_two_paths_disagree(self):
        f = fn(0x1000, [bne(A0, 0, 3), NOP, addiu(V0, 0, 3), JR_RA, NOP])
        self.assertEqual(R.ret_sources(f), "nv")

    def test_a_tail_call_hands_the_result_on(self):
        self.assertEqual(R.ret_sources(fn(0x1000, [j(0x2000), NOP])), "c")


class AnalyzeTests(unittest.TestCase):
    def table(self):
        callee = fn(0x2000, [jal(0x4000), NOP, JR_RA, NOP])                       # hands its callee's result on: void in C, `ret=c`
        mid = fn(0x3000, [jal(0x2000), NOP, JR_RA, NOP])                          # returns callee's result on: a pass-through
        top = fn(0x1000, [jal(0x3000), NOP, sw(V0, 0, S0), JR_RA, NOP])           # reads it
        leaf = fn(0x4000, [JR_RA, NOP])
        return {f.addr: f for f in (callee, mid, top, leaf)}

    def test_readers_behind_a_chain(self):
        rows = R.analyze(self.table())
        self.assertEqual((rows[0x3000]["rv"], rows[0x3000]["rvt"]), (1, 1))     # read directly
        self.assertEqual((rows[0x2000]["rv"], rows[0x2000]["rvt"]), (0, 1))     # read only through mid
        self.assertEqual(rows[0x2000]["thby"], [0x3000])
        self.assertEqual(rows[0x1000]["rvt"], 0)

    def test_a_tail_call_is_a_pass_through(self):
        t = self.table()
        t[0x5000] = fn(0x5000, [j(0x2000), NOP])
        rows = R.analyze(t)
        self.assertIn(0x5000, rows[0x2000]["thby"])

    def test_a_callback_is_marked_through_the_chain(self):
        rows = R.analyze(self.table(), fnptr={0x3000})
        self.assertEqual((rows[0x3000]["fp"], rows[0x3000]["fpt"]), (1, 1))
        self.assertEqual((rows[0x2000]["fp"], rows[0x2000]["fpt"]), (0, 1))
        self.assertEqual(rows[0x4000]["fpt"], 1)          # leaf's result is handed on by 0x2000 to the callback
        self.assertEqual(rows[0x1000]["fpt"], 0)

    def test_an_integer_function_is_no_float_pass_through(self):
        # g calls f, then overwrites v0 and returns: it leaves $f0 alone but hands no float on, because nobody reads g's $f0
        f = fn(0x2000, [JR_RA, NOP])
        g = fn(0x3000, [jal(0x2000), NOP, addiu(V0, 0, 1), JR_RA, NOP])
        top = fn(0x1000, [jal(0x3000), NOP, sw(V0, 0, S0), JR_RA, NOP])
        rows = R.analyze({0x1000: top, 0x2000: f, 0x3000: g})
        self.assertEqual(rows[0x2000]["rvt"], 0)
        self.assertEqual(rows[0x2000]["thby"], [0x3000])      # the edge is recorded, but no reader of g's $f0 or $v0 chain reaches f

    def test_a_reader_of_a_static_callee_that_never_writes_v0_counts_as_a_read(self):
        caller = fn(0x1000, [jal(0x2000), NOP, sw(V0, 0, S0), JR_RA, NOP])
        leaf = fn(0x2000, [JR_RA, NOP])
        rows = R.analyze({0x1000: caller, 0x2000: leaf})
        self.assertEqual((rows[0x2000]["rv"], rows[0x2000]["rsrc"]), (1, "n"))


# ---- the source side

def write(root, rel, text):
    p = Path(root) / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(text.encode("latin-1"))
    return p


class ReturnTypeTests(unittest.TestCase):
    def test_types(self):
        cases = [
            ("void f(int a)\n{\n}", "f", "void"),
            ("static void f()\n{\n}", "f", "void"),
            ("KwlnTask* func_00180c40(KwlnTask* clndTask)\n{\n}", "func_00180c40", "KwlnTask *"),
            ("static inline s32 f(void)\n{\n}", "f", "s32"),
            ("u32 f(a, b)\nint a;\nint b;\n{\n}", "f", "u32"),
            ("/* void */ int f(void) { }", "f", "int"),
            ("struct S* f(void)\n{\n}", "f", "struct S *"),
        ]
        for text, name, want in cases:
            self.assertEqual(R.return_type(text, name), want, text)

    def test_void_means_exactly_void(self):
        d = R.Def("f", None, "void *", "src/a.c", 1, 2)
        self.assertFalse(d.void)
        self.assertTrue(R.Def("f", None, "void", "src/a.c", 1, 2).void)


class SplitFileTests(unittest.TestCase):
    def test_functions_markers_and_lines(self):
        root = tempfile.mkdtemp()
        p = write(root, "a.c", "int x;\n\n// FUN_00180C40\nKwlnTask* f(KwlnTask* t)\n{\n    return t;\n}\n\nvoid g(void)\n{\n}\n")
        got = R.split_file(p)
        self.assertEqual([(n, m, r, a, e) for n, m, r, a, e in got], [("f", 0x180c40, "KwlnTask *", 4, 7), ("g", None, "void", 9, 11)])


class WarningTests(unittest.TestCase):
    def test_parse(self):
        root = Path(tempfile.mkdtemp())
        write(root, "src/a.c", "int f(void) {}\n")
        log = ("mwccps2.exe: warning: Environment variable 'MWCIncludes' not found\n"
               "src\\a.c:1: warning: return value expected\n"
               "src\\a.c:1: warning: variable / argument 'a' is not used in function\n"
               "include\\gone.h:7: warning: return value expected\n")
        self.assertEqual(R.parse_warnings(log, root), [("src/a.c", 1), ("include/gone.h", 7)])


# ---- the findings and the judgement

ROW = dict(rv=0, rf=0, nc=0, rvt=0, fp=0, fpt=0, rsrc="c", thby=[])


def row(**kw):
    r = dict(ROW)
    r.update(kw)
    return r


def d(name, addr, ret, file="src/a.c", start=1, end=9):
    return R.Def(name, addr, ret, file, start, end)


class VoidFindingTests(unittest.TestCase):
    def kinds(self, retail, *defs):
        return [(x.cls, x.name, x.hard) for x in R.void_findings({"src/a.c": list(defs)}, retail)]

    def test_a_read_result_of_a_void_function_is_hard(self):
        self.assertEqual(self.kinds({0x10: row(rv=2)}, d("f", 0x10, "void")), [("VOID", "f", True)])

    def test_a_typed_function_is_not_a_void_finding(self):
        self.assertEqual(self.kinds({0x10: row(rv=2)}, d("f", 0x10, "s32")), [])

    def test_an_unread_result_is_not_a_finding(self):
        self.assertEqual(self.kinds({0x10: row()}, d("f", 0x10, "void")), [])

    def test_a_result_read_only_behind_a_chain_is_soft(self):
        self.assertEqual(self.kinds({0x10: row(rvt=1)}, d("f", 0x10, "void")), [("VOID-CHAIN", "f", False)])

    def test_a_callback_is_soft(self):
        self.assertEqual(self.kinds({0x10: row(fpt=1)}, d("f", 0x10, "void")), [("VOID-CB", "f", False)])

    def test_a_reader_of_a_leaf_that_never_writes_v0_is_the_callers_own_value(self):
        self.assertEqual(self.kinds({0x10: row(rv=2, rsrc="n")}, d("f", 0x10, "void")), [("VOID-N", "f", False)])

    def test_a_float_reader_stays_hard_even_without_a_write(self):
        self.assertEqual(self.kinds({0x10: row(rf=1, rsrc="n")}, d("f", 0x10, "void")), [("VOID", "f", True)])

    def test_no_address_no_finding(self):
        self.assertEqual(self.kinds({}, d("f", None, "void")), [])


class FallOffFindingTests(unittest.TestCase):
    def kinds(self, retail, defs, warnings):
        return [(x.cls, x.name, x.hard) for x in R.falloff_findings({"unit": warnings}, {"src/a.c": defs}, retail)]

    def test_classes_follow_the_readers(self):
        defs = [d("a", 0x10, "s32", start=1, end=4), d("b", 0x20, "s32", start=5, end=8), d("c", 0x30, "s32", start=9, end=12), d("e", 0x40, "s32", start=13, end=16)]
        retail = {0x10: row(rv=1), 0x20: row(fpt=1), 0x30: row(), 0x40: row(rvt=2)}
        got = self.kinds(retail, defs, [("src/a.c", 4), ("src/a.c", 8), ("src/a.c", 12), ("src/a.c", 16)])
        self.assertEqual(got, [("FALL-OFF", "a", True), ("FALL-OFF-CB", "b", True), ("FALL-OFF-PASSIVE", "c", True), ("FALL-OFF", "e", True)])

    def test_a_void_function_cannot_fall_off(self):
        self.assertEqual(self.kinds({}, [d("a", 0x10, "void")], [("src/a.c", 3)]), [])

    def test_two_warnings_in_one_function_are_one_finding(self):
        got = self.kinds({0x10: row(rv=1)}, [d("a", 0x10, "s32")], [("src/a.c", 3), ("src/a.c", 6)])
        self.assertEqual(len(got), 1)

    def test_a_helper_without_an_address_is_hard(self):
        self.assertEqual(self.kinds({}, [d("h", None, "s32")], [("src/a.c", 3)]), [("FALL-OFF", "h", True)])

    def test_a_warning_outside_every_function_is_reported(self):
        self.assertEqual(self.kinds({}, [d("h", None, "s32", start=1, end=2)], [("src/a.c", 50)]), [("FALL-OFF", "?", True)])


class NarrowCallbackTests(unittest.TestCase):
    """NARROW-CB: a narrow result type on a function whose address retail takes (a function-pointer table or a callback)."""

    def kinds(self, retail, *defs, root=Path("."), file="src/a.c"):
        return [(x.cls, x.name, x.hard) for x in R.narrow_findings({file: list(defs)}, retail, root)]

    def test_a_narrow_callback_is_hard(self):
        for ret in ("u8", "s8", "u16", "s16", "char", "short", "unsigned char"):
            self.assertEqual(self.kinds({0x10: row(fp=1)}, d("f", 0x10, ret)), [("NARROW-CB", "f", True)], ret)

    def test_a_wide_or_void_or_pointer_callback_is_fine(self):
        for ret in ("s32", "u32", "int", "void", "void *", "f32", "KwlnTask *", "u64"):
            self.assertEqual(self.kinds({0x10: row(fp=1)}, d("f", 0x10, ret)), [], ret)

    def test_a_narrow_function_nobody_takes_the_address_of_is_fine(self):
        self.assertEqual(self.kinds({0x10: row(fpt=1)}, d("f", 0x10, "u8")), [])
        self.assertEqual(self.kinds({0x10: row()}, d("f", 0x10, "u8")), [])

    def test_no_address_no_finding(self):
        self.assertEqual(self.kinds({0x10: row(fp=1)}, d("f", None, "u8")), [])
        self.assertEqual(self.kinds({}, d("f", 0x10, "u8")), [])

    def test_headers_are_not_scanned(self):
        self.assertEqual(self.kinds({0x10: row(fp=1)}, d("f", 0x10, "u8", file="include/a.h"), file="include/a.h"), [])

    def test_third_party_is_soft(self):
        self.assertEqual(self.kinds({0x10: row(fp=1)}, d("f", 0x10, "u8", file="src/cri/a.c"), file="src/cri/a.c"),
                         [("NARROW-CB", "f", False)])

    def test_bool_is_what_the_units_typedef_says(self):
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            write(root, "src/byte.c", "typedef u8 bool;\nbool f(void) { return 1; }\n")
            write(root, "src/word.c", "typedef int bool;\nbool f(void) { return 1; }\n")
            write(root, "src/none.c", "bool f(void) { return 1; }\n")
            self.assertEqual(self.kinds({0x10: row(fp=1)}, d("f", 0x10, "bool", "src/byte.c"), root=root, file="src/byte.c"), [("NARROW-CB", "f", True)])
            self.assertEqual(self.kinds({0x10: row(fp=1)}, d("f", 0x10, "bool", "src/word.c"), root=root, file="src/word.c"), [])
            # mw_harvest_compat.h makes bool a byte where a unit says nothing
            self.assertEqual(self.kinds({0x10: row(fp=1)}, d("f", 0x10, "bool", "src/none.c"), root=root, file="src/none.c"), [("NARROW-CB", "f", True)])

    def test_the_class_is_judged_like_the_others(self):
        problems, new = R.judge([F("NARROW-CB", "f")], [], [])
        self.assertEqual((problems, [x.name for x in new]), ([], ["f"]))
        row_ = ("f", "NARROW-CB", "the slot is a halfword too and the callers extend it (measured)", 3)
        problems, new = R.judge([F("NARROW-CB", "f")], [row_], [("f", "NARROW-CB", "", 3)])
        self.assertEqual((problems, new), ([], []))


class NarrowSlotTests(unittest.TestCase):
    """NARROW-SLOT: a function-pointer type with a narrow result."""

    def scan(self, files):
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            for rel, text in files.items():
                write(root, rel, text)
            paths = sorted(root.rglob("*.c")) + sorted(root.rglob("*.h"))
            return [(x.name, x.file, x.line, x.hard) for x in R.slot_findings(root, paths)]

    def test_field_typedef_parameter_and_local_slots(self):
        self.assertEqual(self.scan({"src/a.c": "typedef struct { u8 (*check)(); } T;\n"}), [("check", "src/a.c", 1, True)])
        got = self.scan({"src/a.c": "typedef u16 (*Fn)(void *);\nvoid f(s8 (*cb)(int), char (*)(void));\n"})
        self.assertEqual([(x[0], x[2]) for x in got], [("Fn", 1), ("cb", 2), ("(unnamed)", 2)])

    def test_headers_are_scanned(self):
        self.assertEqual(self.scan({"include/a.h": "struct S { u16 (*onInput)(int); };\n"}), [("onInput", "include/a.h", 1, True)])

    def test_wide_void_and_pointer_slots_are_fine(self):
        self.assertEqual(self.scan({"src/a.c": "s32 (*a)();\nu32 (*b)();\nvoid (*c)();\nvoid *(*d)();\nint (*e)();\n"}), [])

    def test_comments_and_strings_are_blanked(self):
        self.assertEqual(self.scan({"src/a.c": "/* u8 (*x)() */\n// u8 (*y)()\nconst char *s = \"u8 (*z)()\";\n"}), [])

    def test_third_party_is_not_scanned(self):
        self.assertEqual(self.scan({"src/rw/a.c": "u8 (*x)();\n"}), [])

    def test_bool_follows_the_units_typedef(self):
        self.assertEqual(self.scan({"src/a.c": "typedef int bool;\nbool (*x)();\n"}), [])
        self.assertEqual([x[0] for x in self.scan({"src/a.c": "typedef u8 bool;\nbool (*x)();\n"})], ["x"])

    def test_the_class_is_judged_like_the_others(self):
        problems, new = R.judge([F("NARROW-SLOT", "check")], [], [])
        self.assertEqual((problems, [x.name for x in new]), ([], ["check"]))


def F(cls, name, file="src/a.c", hard=True):
    return R.Finding(cls, name, 0x10, file, 1, "x", hard)


class JudgeTests(unittest.TestCase):
    def test_an_unlisted_hard_finding_is_new(self):
        problems, new = R.judge([F("VOID", "f")], [], [])
        self.assertEqual((problems, [x.name for x in new]), ([], ["f"]))

    def test_a_soft_finding_is_never_new(self):
        problems, new = R.judge([F("VOID-CB", "f", hard=False)], [], [])
        self.assertEqual((problems, new), ([], []))

    def test_a_listed_finding_passes(self):
        row = ("f", "FALL-OFF", "retail itself falls off (measured: 5 edits)", 3)
        problems, new = R.judge([F("FALL-OFF", "f")], [row], [("f", "FALL-OFF", "", 3)])
        self.assertEqual((problems, new), ([], []))

    def test_a_parent_class_line_covers_the_callback_class(self):
        row = ("f", "FALL-OFF", "retail itself falls off (measured: 5 edits)", 3)
        problems, new = R.judge([F("FALL-OFF-CB", "f")], [row], [("f", "FALL-OFF", "", 3)])
        self.assertEqual((problems, new), ([], []))

    def test_a_line_without_a_reason_fails(self):
        problems, _new = R.judge([F("VOID", "f")], [("f", "VOID", "", 3)], [("f", "VOID", "", 3)])
        self.assertTrue(any("no reason" in p for p in problems))

    def test_a_line_that_is_not_in_the_seed_fails(self):
        row = ("f", "VOID", "a reason that is long enough", 3)
        problems, _new = R.judge([F("VOID", "f")], [row], [])
        self.assertTrue(any("frozen seed" in p for p in problems))

    def test_a_stale_line_fails(self):
        row = ("gone", "VOID", "a reason that is long enough", 3)
        problems, _new = R.judge([F("VOID", "f")], [row], [("gone", "VOID", "", 1)])
        self.assertTrue(any("stale" in p for p in problems))

    def test_a_malformed_line_fails(self):
        problems, _new = R.judge([], [("f", "BOGUS", "a reason that is long enough", 3)], [])
        self.assertTrue(any("malformed" in p for p in problems))

    def test_third_party_findings_are_not_judged_by_the_allowlist(self):
        problems, new = R.judge([F("VOID", "f", file="src/rw/rpworld.c")], [], [])
        self.assertEqual((problems, new), ([], []))


class VendorTests(unittest.TestCase):
    def test_a_new_vendor_finding_fails_and_a_baseline_one_passes(self):
        fs = [F("VOID", "a", file="src/rw/x.c"), F("VOID", "b", file="src/cri/y.c")]
        problems, new = R.judge_vendor(fs, [("a", "VOID", "", 1)])
        self.assertEqual((problems, [x.name for x in new]), ([], ["b"]))

    def test_a_stale_baseline_line_fails(self):
        problems, _new = R.judge_vendor([F("VOID", "a", file="src/rw/x.c")], [("a", "VOID", "", 1), ("z", "VOID", "", 2)])
        self.assertTrue(any("stale" in p for p in problems))

    def test_vendor_paths(self):
        for rel in ("src/rw/rpworld.c", "src/cri/cri_adx.c", "src/sce/loadfile.c", "src/lib/gcc/x.c", "src/libc_core.c"):
            self.assertTrue(R.is_vendor(rel), rel)
        for rel in ("src/datCalendar.c", "src/Event/Fcl/fclShopMisc.c", "src/Main/Battle/Panel/bp_root.c"):
            self.assertFalse(R.is_vendor(rel), rel)

    def test_the_ratchet_never_adds(self):
        root = Path(tempfile.mkdtemp())
        path = root / "vendor.txt"
        fs = [F("VOID", "a", file="src/rw/x.c"), F("VOID", "b", file="src/rw/x.c")]
        self.assertEqual(R.write_vendor_baseline(fs, path, []), [])           # created the first time
        existing = R.read_table(path)
        self.assertEqual(sorted((f, c) for f, c, _r, _n in existing), [("a", "VOID"), ("b", "VOID")])
        self.assertEqual(R.write_vendor_baseline(fs[:1], path, existing), [])  # shrinks
        existing = R.read_table(path)
        self.assertEqual([(f, c) for f, c, _r, _n in existing], [("a", "VOID")])
        self.assertEqual(R.write_vendor_baseline(fs, path, existing), [("b", "VOID")])   # refuses to grow
        self.assertEqual([(f, c) for f, c, _r, _n in R.read_table(path)], [("a", "VOID")])


class RepositoryFilesTests(unittest.TestCase):
    """The committed lists are well formed and the reasoned allowlist is inside its frozen seed."""

    def test_the_allowlist_is_inside_the_seed_and_every_line_has_a_reason(self):
        allow = R.read_table(R.ALLOWLIST)
        seed = {(f, c) for f, c, _r, _n in R.read_table(R.SEED)}
        self.assertTrue(allow)
        for f, c, reason, _n in allow:
            self.assertIn(c, R.ALL_CLASSES)
            self.assertGreaterEqual(len(reason), 12, f)
            self.assertIn((f, c), seed, f)

    def test_the_vendor_baseline_names_only_third_party_classes(self):
        for f, c, _r, _n in R.read_table(R.VENDOR):
            self.assertIn(c, R.ALL_CLASSES)
            self.assertTrue(f)


if __name__ == "__main__":
    unittest.main()
