"""tools/plausibility_audit.py --argcast: a pointer cast (or a pointer/integer cast) on a call argument or a returned value."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import plausibility_audit as P  # noqa: E402

TYPES = """
typedef struct A { int x; void* work; u32 raw; A* next; } A;
typedef struct B { int y; } B;
typedef struct Holder { void* payload; u32 word; B* b; } Holder;
void* makeVoid(void);
u32 makeWord(void);
B* makeB(void);
void take(void* p);
void takeA(A* a);
"""


def sites(body, types=TYPES):
    return [(site.expr, site.why) for site in P.argcast_sites_in(body, types)]


class ArgumentCasts(unittest.TestCase):
    def flagged(self, body):
        return sites(body)

    def test_a_pointer_cast_between_struct_pointers_on_an_argument_is_flagged(self):
        got = self.flagged("void f(B* b) { takeA((A*)b); }")
        self.assertEqual(got, [("(A*)b", "pointer->pointer")])

    def test_a_void_pointer_viewed_as_a_struct_pointer_is_exempt(self):
        self.assertEqual(self.flagged("void f(void* w) { takeA((A*)w); }"), [])
        self.assertEqual(self.flagged("void f(Holder* h) { takeA((A*)h->payload); }"), [])
        self.assertEqual(self.flagged("void f(void) { takeA((A*)makeVoid()); }"), [])

    def test_a_void_pointer_viewed_as_a_byte_pointer_is_not_exempt(self):
        got = self.flagged("void f(void* w) { g((u8*)w); }")
        self.assertEqual(got, [("(u8*)w", "void*->non-struct pointer")])

    def test_an_integer_in_a_pointer_slot_is_flagged(self):
        self.assertEqual(self.flagged("void f(u32 unit) { takeA((A*)unit); }"), [("(A*)unit", "integer->pointer")])
        self.assertEqual(self.flagged("void f(void) { take((void*)0x44); }"), [("(void*)0x44", "integer->pointer")])
        self.assertEqual(self.flagged("void f(Holder* h) { takeA((A*)h->word); }"), [("(A*)h->word", "integer->pointer")])
        self.assertEqual(self.flagged("void f(void) { takeA((A*)makeWord()); }"), [("(A*)makeWord()", "integer->pointer")])

    def test_a_pointer_in_an_integer_slot_is_flagged(self):
        self.assertEqual(self.flagged("void f(A* a) { g((u32)a); }"), [("(u32)a", "pointer->integer")])
        self.assertEqual(self.flagged("void f(A* a) { g((int)&a->x); }"), [("(int)&a->x", "pointer->integer")])

    def test_a_value_converting_integer_cast_is_exempt(self):
        for body in ("void f(u32 x) { g((u8)x); }", "void f(s32 x) { g((s16)x); }", "void f(A* a) { g((u8)a->x); }",
                     "void f(u32 x) { g((float)x); }"):
            self.assertEqual(self.flagged(body), [], body)

    def test_the_cast_of_null_is_exempt(self):
        for body in ("void f(void) { takeA((A*)0); }", "void f(void) { take((void*)NULL); }", "void f(void) { take((void*)0); }"):
            self.assertEqual(self.flagged(body), [], body)

    def test_a_returned_value_counts_like_an_argument(self):
        self.assertEqual(self.flagged("A* f(u32 task) { return (A*)task; }"), [("return (A*)task", "integer->pointer")])
        self.assertEqual(self.flagged("A* f(B* b) { return (A*)b; }"), [("return (A*)b", "pointer->pointer")])
        self.assertEqual(self.flagged("A* f(void* w) { return (A*)w; }"), [])

    def test_an_identity_cast_is_flagged(self):
        self.assertEqual(self.flagged("void f(A* a) { takeA((A*)a); }"), [("(A*)a", "identity")])

    def test_a_cast_anywhere_else_is_not_an_argument_cast(self):
        for body in ("void f(u32 u) { A* a; a = (A*)u; }",
                     "void f(u32 u) { A* a = (A*)u; takeA(a); }",
                     "void f(u32 u, A* p) { if ((A*)u == p) takeA(p); }",
                     "void f(u32 u) { g(((A*)u)->x); }",
                     "void f(u32 u) { g(sizeof((A*)u)); }"):
            self.assertEqual(self.flagged(body), [], body)

    def test_a_cast_that_starts_a_larger_argument_expression_is_still_the_arguments_cast(self):
        self.assertEqual(self.flagged("void f(B* b) { take((A*)b + 1); }"), [("(A*)b", "pointer->pointer")])

    def test_locals_and_nested_calls_are_typed(self):
        self.assertEqual(self.flagged("void f(void) { u32 task; takeA((A*)task); }"), [("(A*)task", "integer->pointer")])
        self.assertEqual(self.flagged("void f(void) { B* b; take(g((A*)b)); }"), [("(A*)b", "pointer->pointer")])

    def test_an_unknown_operand_is_flagged_as_unknown(self):
        self.assertEqual(self.flagged("void f(void) { take((u8*)mystery); }"), [("(u8*)mystery", "unknown->pointer")])

    def test_an_integer_handed_to_an_sdk_void_pointer_parameter_is_exempt(self):
        # RpSkyRenderStateSet(RpSkyRenderState, void *pParam) is the SDK's own prototype: the cast is the SDK's idiom, not steering
        self.assertEqual(self.flagged("void f(void) { RpSkyRenderStateSet(2, (void*)5); }"), [])
        self.assertEqual(self.flagged("void f(u32 v) { RpSkyRenderStateSet(2, (void*)v); }"), [])
        # the same cast on a first-party callee, or on the SDK's other parameter, is flagged
        self.assertEqual(self.flagged("void f(void) { take((void*)5); }"), [("(void*)5", "integer->pointer")])
        self.assertEqual([w for _e, w in self.flagged("void f(void) { RpSkyRenderStateSet((void*)2, 5); }")], ["integer->pointer"])

    def test_a_function_pointer_cast_is_left_to_the_callback_check(self):
        self.assertEqual(self.flagged("void f(void) { reg((void (*)(void))cb); }"), [])


class ArgcastGate(unittest.TestCase):
    SOURCE = "\n".join(["// FUN_00100000", "void f(u32 unit)", "{", "    takeA((A*)unit);", "}", ""])

    def with_file(self):
        td = tempfile.TemporaryDirectory(dir=P.REPO / "build")
        path = Path(td.name) / "x.c"
        path.write_text(TYPES + "\n" + self.SOURCE)
        return td, path

    def test_scan_counts_the_cast_only_with_the_flag(self):
        td, path = self.with_file()
        try:
            self.assertNotIn("argcast", P.scan(path)["00100000"])
            self.assertEqual(P.scan(path, argcast=True)["00100000"].get("argcast"), 1)
        finally:
            td.cleanup()

    def test_the_allowlist_excuses_one_cast_in_one_function_only(self):
        td, path = self.with_file()
        rel = path.relative_to(P.REPO).as_posix()
        P._ARGCAST_CACHE["allow"] = [(rel, "00100000", P._pun_norm("(A*)unit"))]
        P.ARGCAST_USED.clear()
        try:
            self.assertNotIn("argcast", P.scan(path, argcast=True)["00100000"])
            self.assertEqual(P.ARGCAST_USED, {(rel, "00100000", P._pun_norm("(A*)unit"))})
            P._ARGCAST_CACHE["allow"] = [(rel, "00100010", P._pun_norm("(A*)unit")), (rel, "00100000", P._pun_norm("(A*)other"))]
            self.assertEqual(P.scan(path, argcast=True)["00100000"].get("argcast"), 1)
        finally:
            P._ARGCAST_CACHE.pop("allow", None)
            P.ARGCAST_USED.clear()
            td.cleanup()

    def test_an_allowlist_line_that_excuses_nothing_is_stale_after_a_full_scan(self):
        P._ARGCAST_CACHE["allow"] = [("src/a.c", "00100000", P._pun_norm("(A*)gone"))]
        P.ARGCAST_USED.clear()
        old = P.ARGCAST_SCANNED
        try:
            P.ARGCAST_SCANNED = False
            self.assertEqual(P.argcast_stale(), [])
            P.ARGCAST_SCANNED = True
            self.assertEqual(P.argcast_stale(), [("src/a.c", "00100000", P._pun_norm("(A*)gone"))])
        finally:
            P.ARGCAST_SCANNED = old
            P._ARGCAST_CACHE.pop("allow", None)

    def test_an_argument_cast_is_never_grandfathered(self):
        flagged = {"00100000": ("src/a.c", {"argcast": 1}), "00100010": ("src/a.c", {"raw_offset": 1})}
        self.assertEqual(set(P.ungrandfathered(flagged, {"00100000", "00100010"})), {"00100000"})

    def test_a_call_through_a_render_state_function_pointer_is_the_sdk_macro_written_out(self):
        types = ("typedef int RwBool;\n"
                 "typedef RwBool (*RwRenderStateSetFunc)(int state, void *val);\n"
                 "typedef RwBool (*OtherFunc)(int state, void *val);\n")
        ok = "void f(void) { RwRenderStateSetFunc *setState; (*setState)(7, (void*)2); }"
        self.assertEqual(P.argcast_sites_in(ok, types), [])
        # only the vendor typedef is exempt, and only its void * parameter
        other = "void f(void) { OtherFunc *setState; (*setState)(7, (void*)2); }"
        self.assertEqual([s.expr for s in P.argcast_sites_in(other, types)], ["(void*)2"])
        wrong = "void f(void) { RwRenderStateSetFunc *setState; (*setState)((void*)7, 2); }"
        self.assertEqual([s.expr for s in P.argcast_sites_in(wrong, types)], ["(void*)7"])

    def test_a_cast_expression_with_a_pipe_survives_the_allowlist_format(self):
        row = "src/a.c | 00100000 | (void*)(a|b) | removing the cast: illegal implicit conversion"
        parts = [x.strip() for x in row.split(" | ")]
        self.assertEqual(parts[2], "(void*)(a|b)")


if __name__ == "__main__":
    unittest.main()
