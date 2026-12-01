"""tools/plausibility_audit.py: the three holes the data-ownership sweep found.

1. a helper that directly follows a `#define` / `#pragma` line was skipped as a macro (unmarked_defs), so its body was never scanned;
2. `((u8 *)obj)[0x17]`, the byte-index spelling of a field offset, matched none of the raw-offset checks (byte_index);
3. a byte-cursor macro with a parenthesised factor, `(u8 *)gWork + 0xe20 + (index) * 0x510`, escaped the flat_cursor pattern.
"""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import plausibility_audit as P  # noqa: E402


def helpers(source):
    with tempfile.TemporaryDirectory(dir=P.REPO / "build") as td:
        path = Path(td) / "unit.c"
        path.write_text(source)
        rel = path.relative_to(P.REPO).as_posix()
        return {k.split(":")[-1]: v for k, v in P.preamble_helpers(path).items() if k.startswith("inline:%s:" % rel)}


class HelpersAfterPreprocessorLines(unittest.TestCase):
    RAW = "static void touch(u8* p)\n{\n    *(u32*)((u8*)p + 0x18) = 0;\n}\n"

    def test_a_helper_after_a_define_is_scanned(self):
        found = helpers("#define LIMIT 4\n" + self.RAW)
        self.assertEqual(found.get("touch", {}).get("raw_offset"), 1)

    def test_a_helper_after_a_pragma_and_comments_is_scanned(self):
        found = helpers("#pragma push\n// note\n/* more */\n" + self.RAW + "#pragma pop\n")
        self.assertEqual(found.get("touch", {}).get("raw_offset"), 1)

    def test_a_helper_after_a_continued_define_is_scanned(self):
        found = helpers("#define TWICE(x) \\\n    ((x) * 2)\n" + self.RAW)
        self.assertEqual(found.get("touch", {}).get("raw_offset"), 1)

    def test_a_helper_after_a_plain_declaration_is_still_scanned(self):
        self.assertEqual(helpers("int gCount;\n" + self.RAW).get("touch", {}).get("raw_offset"), 1)

    def test_a_clean_helper_after_a_define_stays_clean(self):
        self.assertEqual(helpers("#define LIMIT 4\nstatic int twice(int x)\n{\n    return x * 2;\n}\n"), {})

    def test_a_macro_definition_is_no_function(self):
        self.assertEqual(helpers("#define F(x) ((x)[0x18])\nint g;\n"), {})


class ByteIndex(unittest.TestCase):
    def sites(self, body, decls=""):
        return P.byte_index_sites(decls + "void f(void)\n{\n" + body + "\n}\n")

    def test_a_literal_index_over_a_typed_pointer(self):
        self.assertEqual(len(self.sites("    ((u8*)panel)[0x17] = 0;", "typedef struct Panel Panel;\nextern Panel* panel;\n")), 1)

    def test_every_byte_spelling(self):
        for cast in ("u8", "s8", "char", "const u8", "unsigned char"):
            self.assertEqual(len(self.sites("    x = ((%s*)rec)[3];" % cast, "extern Rec* rec;\n")), 1, cast)

    def test_a_member_chain(self):
        self.assertEqual(len(self.sites("    ((u8*)unit->mdl)[0x388] |= 0x20;", "typedef struct U { Model* mdl; } U;\nextern U* unit;\n")), 1)

    def test_a_void_pointer_is_an_opaque_record_and_is_flagged(self):
        self.assertEqual(len(self.sites("    ((s8*)first)[0x19] = -1;", "extern void* first;\n")), 1)

    def test_a_declared_byte_buffer_is_not_an_object(self):
        self.assertEqual(self.sites("    x = ((u8*)buf)[4];", "extern u8* buf;\n"), [])
        self.assertEqual(self.sites("    x = ((char*)name)[4];", "extern char name[16];\n"), [])

    def test_index_zero_is_a_pun_not_an_offset(self):
        self.assertEqual(self.sites("    x = ((u8*)rec)[0];", "extern Rec* rec;\n"), [])

    def test_a_variable_index_is_an_element_index(self):
        self.assertEqual(self.sites("    x = ((u8*)rec)[i];", "extern Rec* rec;\n"), [])

    def test_an_undeclared_object_cannot_be_told_and_is_not_flagged(self):
        self.assertEqual(self.sites("    x = ((u8*)mystery)[4];"), [])

    def test_the_address_of_a_typed_local(self):
        self.assertEqual(len(self.sites("    u32 packed;\n    ((u8*)&packed)[1] = day;")), 1)

    def test_a_plain_typed_index_is_clean(self):
        self.assertEqual(self.sites("    rec->flags[3] = 0;", "extern Rec* rec;\n"), [])


class ByteIndexAllowlist(unittest.TestCase):
    BODY = "void f(void)\n{\n    ((u8*)rec)[3] = 0;\n}\n"

    def test_an_allowlisted_function_counts_zero_and_is_marked_used(self):
        P.BYTE_INDEX_USED.clear()
        saved = P._byte_index_allowlist
        P._byte_index_allowlist = lambda: {("src/x.c", "0016c2f0"): "reviewed"}
        try:
            self.assertEqual(P.byte_index_count("extern Rec* rec;\n" + self.BODY, "src/x.c", "0016C2F0"), 0)
            self.assertIn(("src/x.c", "0016c2f0"), P.BYTE_INDEX_USED)
            self.assertEqual(P.byte_index_count("extern Rec* rec;\n" + self.BODY, "src/y.c", "0016c2f0"), 1)
        finally:
            P._byte_index_allowlist = saved

    def test_a_stale_line_fails_only_after_the_tree_was_scanned(self):
        saved_scanned, saved_list = P.BYTE_INDEX_SCANNED, P._byte_index_allowlist
        P._byte_index_allowlist = lambda: {("src/x.c", "00000000"): "gone"}
        P.BYTE_INDEX_USED.clear()
        try:
            P.BYTE_INDEX_SCANNED = False
            self.assertEqual(P.byte_index_stale(), [])
            P.BYTE_INDEX_SCANNED = True
            self.assertEqual(P.byte_index_stale(), [("src/x.c", "00000000")])
        finally:
            P.BYTE_INDEX_SCANNED, P._byte_index_allowlist = saved_scanned, saved_list


class FlatCursorMacro(unittest.TestCase):
    def test_a_parenthesised_factor_behind_literal_terms(self):
        text = "#define BR_PANEL_ENTRY(index) ((u8 *)gBrPanelWork + 0xe20 + (index) * 0x510)"
        self.assertTrue(P.PATTERNS["flat_cursor"].search(text))

    def test_a_plain_stride_is_still_matched(self):
        self.assertTrue(P.PATTERNS["flat_cursor"].search("p = (u8 *)base + i * 0x14;"))

    def test_a_byte_pointer_plus_a_literal_alone_is_not_a_cursor(self):
        self.assertFalse(P.PATTERNS["flat_cursor"].search("p = (u8 *)base + 0x14;"))

    def test_a_typed_element_index_is_not_a_cursor(self):
        self.assertFalse(P.PATTERNS["flat_cursor"].search("p = base + i * 0x14;"))


class WordWork(unittest.TestCase):
    def test_a_word_pointer_work_declaration(self):
        text = "extern u32* gBpResWork;\nstatic s32 *sPanelWork;\nextern u16 *gSomeTask = 0;\nu32 * gBigRoot;\n"
        self.assertEqual(P.word_work_decls(text), ["gBpResWork", "sPanelWork", "gSomeTask", "gBigRoot"])

    def test_a_struct_pointer_is_clean(self):
        self.assertEqual(P.word_work_decls("extern BpResWork* gBpResWork;\nextern KwlnTask *gTask;\n"), [])

    def test_a_word_pointer_without_a_work_name_is_a_table(self):
        self.assertEqual(P.word_work_decls("extern u32* gNameTable;\nextern u32* gHandles;\n"), [])

    def test_a_byte_or_void_pointer_is_not_a_word_pointer(self):
        self.assertEqual(P.word_work_decls("extern u8* gBufferWork;\nextern void* gOtherWork;\n"), [])

    def test_locals_and_parameters_are_not_file_scope(self):
        self.assertEqual(P.word_work_decls("void f(u32* work)\n{\n    u32* panelWork;\n}\nvoid g(u32* gWork);\n"), [])

    def test_the_tree_has_no_unlisted_word_work_pointer_and_no_stale_line(self):
        bad, stale = P.word_work_findings()
        self.assertEqual((bad, stale), ([], []))


class FnptrCall(unittest.TestCase):
    """A call through a cast function pointer: the cast re-types the callee for one call."""

    def sites(self, body):
        return P.fnptr_call_sites("void f(void)\n{\n" + body + "\n}\n")

    def test_a_table_callback_called_through_a_cast(self):
        self.assertEqual(len(self.sites("    ((void (*)(s32, void*))callFunc)(isRestored, admini->seqData);")), 1)

    def test_a_member_function_pointer_called_through_a_cast(self):
        self.assertEqual(len(self.sites("    p = ((void* (*)(u8, u32))rwGlobals.memFuncs.RwMalloc)(size, hint);")), 1)
        self.assertEqual(len(self.sites("    ((int (*)(int))table[2])(x);")), 1)

    def test_a_callback_argument_a_plain_call_and_a_cast_value_are_not_flagged(self):
        self.assertEqual(self.sites("    RpClumpForAllAtomics(c, (void (*)())fn, d);"), [])
        self.assertEqual(self.sites("    callFunc(isRestored, data);\n    ((u8*)p)[0] = 0;\n    x = (int)(f(1));"), [])
        self.assertEqual(self.sites("    handler = (void (*)(int))fn;"), [])

    def test_an_allowlisted_function_counts_zero_and_a_stale_line_fails_after_the_scan(self):
        saved_list, saved_scanned = P._fnptr_call_allowlist, P.BYTE_CURSOR_SCANNED
        P._fnptr_call_allowlist = lambda: {("src/x.c", "0027c3b0"): "pending", ("src/x.c", "00000000"): "gone"}
        P.FNPTR_CALL_USED.clear()
        body = "    ((void (*)(s32, void*))callFunc)(a, b);"
        try:
            self.assertEqual(P.fnptr_call_count(body, "src/x.c", "0027C3B0"), 0)
            self.assertEqual(P.fnptr_call_count(body, "src/y.c", "0027c3b0"), 1)
            P.BYTE_CURSOR_SCANNED = False
            self.assertEqual(P.fnptr_call_stale(), [])
            P.BYTE_CURSOR_SCANNED = True
            self.assertEqual(P.fnptr_call_stale(), [("src/x.c", "00000000")])
        finally:
            P._fnptr_call_allowlist, P.BYTE_CURSOR_SCANNED = saved_list, saved_scanned

    def test_the_tree_has_no_unlisted_call_through_a_cast(self):
        flagged = {k: v for k, v in P.claimed_flagged(True).items() if "fnptr_call" in v[1]}
        self.assertEqual(flagged, {})
        self.assertEqual(P.fnptr_call_stale(), [])


class FnptrCast(unittest.TestCase):
    """A function cast to a callback type hides that the callee does not have the callback's type."""

    def test_a_function_cast_to_a_callback_typedef_or_a_spelled_pointer_type(self):
        self.assertEqual(P.fnptr_cast_sites("x = (KwlnTaskUpdateFunc)func_00183410;"), ["(KwlnTaskUpdateFunc)func_00183410"])
        self.assertEqual(P.fnptr_cast_sites("RpClumpForAllAtomics(c, (void (*)())FUN_001b5df0, d);"), ["(void (*)())FUN_001b5df0"])
        self.assertEqual(P.fnptr_cast_sites("qsort(a, n, 4, (int (*)(const void*, const void*))cmp);"), ["(int (*)(const void*, const void*))cmp"])

    def test_an_address_of_a_function_and_a_local_are_casts_too(self):
        self.assertEqual(P.fnptr_cast_sites("t->update = (KwlnTaskUpdateFunc)&step;"), ["(KwlnTaskUpdateFunc)&step"])

    def test_null_calls_members_and_other_casts_are_not_flagged(self):
        self.assertEqual(P.fnptr_cast_sites("x = (KwlnTaskUpdateFunc)0;\ny = (KwlnTaskUpdateFunc)f(1);\nz = (KwlnTaskUpdateFunc)s->cb;\nw = (u32)func_001;"), [])
        self.assertEqual(P.fnptr_cast_sites("v = (void*)p;\nu = (KwlnTask*)task;"), [])

    def test_an_allowlisted_function_counts_zero_and_a_stale_line_fails_after_the_scan(self):
        saved_list, saved_scanned = P._fnptr_cast_allowlist, P.BYTE_CURSOR_SCANNED
        P._fnptr_cast_allowlist = lambda: {("src/x.c", "002cdb70"): "reviewed", ("src/x.c", "00000000"): "gone"}
        P.FNPTR_CAST_USED.clear()
        body = "    t->update = (KwlnTaskUpdateFunc)step;"
        try:
            self.assertEqual(P.fnptr_cast_count(body, "src/x.c", "002CDB70"), 0)
            self.assertEqual(P.fnptr_cast_count(body, "src/y.c", "002cdb70"), 1)
            P.BYTE_CURSOR_SCANNED = False
            self.assertEqual(P.fnptr_cast_stale(), [])
            P.BYTE_CURSOR_SCANNED = True
            self.assertEqual(P.fnptr_cast_stale(), [("src/x.c", "00000000")])
        finally:
            P._fnptr_cast_allowlist, P.BYTE_CURSOR_SCANNED = saved_list, saved_scanned

    def test_the_tree_has_no_unlisted_callback_cast_and_no_stale_line(self):
        flagged = {k: v for k, v in P.claimed_flagged(True).items() if "fnptr_cast" in v[1]}
        self.assertEqual(flagged, {})
        self.assertEqual(P.fnptr_cast_stale(), [])


if __name__ == "__main__":
    unittest.main()
