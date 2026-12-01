#!/usr/bin/env python3
"""tools/data_audit.py: which statics it audits."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import data_audit as A  # noqa: E402


class DefinitionTests(unittest.TestCase):
    def write(self, text):
        path = Path(tempfile.mkdtemp()) / "a.c"
        path.write_bytes(text.replace("\n", "\r\n").encode("latin-1"))
        return path

    def test_data_define_forms_are_found(self):
        path = self.write(
            "static const FclShopListEntry sEntries[7] = // 006a99d0\n{\n    { 1, 0 },\n};\n"
            "static const RwV3d sStart = { 0.0f, 60.0f, -100.0f }; // 0067f5b8\n"
            "static s32 sCounter; // 007ce00c\n"
            "static const char *sName = \"Support\"; // 007cc410\n")
        self.assertEqual(A.definitions(path), [("sEntries", 0x6A99D0), ("sName", 0x7CC410), ("sStart", 0x67F5B8)])

    def test_a_block_comment_address_is_read_like_a_line_comment(self):
        path = self.write('static char sFormat[4] = "%d"; /* 007CD7C8 */\nstatic s8 sWhite[4] = {-1, -1, -1, -1}; /* 0x007cb568 */\n')
        self.assertEqual(A.definitions(path), [("sFormat", 0x7CD7C8), ("sWhite", 0x7CB568)])

    def test_a_zero_initialised_object_and_an_uncommented_table_are_not_audited(self):
        path = self.write("static u32 sBss; // 007ce018\nstatic const u8 sTable[2] = { 1, 2 };\nstatic u8 sLocal[4] = { 0 }; // note\n")
        self.assertEqual(A.definitions(path), [])


class DeadStaticTests(unittest.TestCase):
    """A file static nothing in its unit names, with no retail address in its comment."""

    def tree(self, files):
        root = Path(tempfile.mkdtemp())
        for rel, text in files.items():
            path = root / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(text.replace("\n", "\r\n").encode("latin-1"))
        return root

    def found(self, files):
        return [(f, name) for f, _line, name in A.dead_statics(self.tree(files))]

    def test_an_unread_static_is_flagged_and_a_read_one_is_not(self):
        files = {"src/a.c": "static u32 sDead;\nstatic u32 sLive;\nvoid f(void) { sLive = 1; }\n"}
        self.assertEqual(self.found(files), [("src/a.c", "sDead")])

    def test_a_retail_address_in_the_comment_keeps_a_dead_static(self):
        files = {"src/a.c": "static u32 sBss; // 007ce018\nstatic const char* const sPaths[] = // 005d53a0\n{\n    \"a\", \"b\"\n};\n"
                 "static const char* const sTwin[] =\n{\n    \"a\", \"b\"\n};\n"}
        self.assertEqual(self.found(files), [("src/a.c", "sTwin")])

    def test_a_note_without_an_address_is_no_evidence(self):
        self.assertEqual(self.found({"src/a.c": "static u32 sNote; // the retail one is elsewhere\n"}), [("src/a.c", "sNote")])

    def test_a_name_only_in_a_comment_is_no_use(self):
        files = {"src/a.c": "static u32 sDead; /* sDead is set in f */\n// sDead = 1;\nvoid f(void) { }\n"}
        self.assertEqual(self.found(files), [("src/a.c", "sDead")])

    def test_a_use_in_an_included_part_or_header_counts(self):
        files = {"src/a.c": 'static u32 sTimer;\nstatic u32 sFlag;\n#include "a_part.c"\n#include "Main/a.h"\n',
                 "src/a_part.c": "void f(void) { sTimer = 1; }\n",
                 "include/Main/a.h": "#define SET_FLAG() (sFlag = 1)\n"}
        self.assertEqual(self.found(files), [])

    def test_every_name_of_a_multiple_declaration_counts(self):
        files = {"src/a.c": "static u8 sA, sB, sC;\nvoid f(void) { sB = 1; }\n"}
        self.assertEqual(sorted(self.found(files)), [("src/a.c", "sA"), ("src/a.c", "sC")])

    def test_a_function_prototype_and_a_local_are_no_file_static(self):
        files = {"src/a.c": "static void helper(int x);\nstatic int add(int a, int b) { return a + b; }\nvoid f(void) {\n    static u32 sLocal;\n    sLocal = 1;\n}\n"}
        self.assertEqual(self.found(files), [])

    def test_vendor_trees_are_not_scanned(self):
        self.assertEqual(self.found({"src/rw/x.c": "static u32 sDead;\n", "src/_divdi3.c": "static u32 sDead;\n"}), [])

    def test_the_report_names_each_static_and_the_count(self):
        import io
        out = io.StringIO()
        A.print_dead_statics([("src/a.c", 3, "sDead")], out)
        self.assertIn("src/a.c:3: static `sDead` is read by nothing", out.getvalue())
        self.assertIn("dead-static gate: 1 file static(s)", out.getvalue())

    def test_the_tree_has_no_dead_static_without_an_address(self):
        self.assertEqual(A.dead_statics(), [])


class DeadExternTests(unittest.TestCase):
    """An extern data object a .c declares and nothing in its unit mentions again."""

    def found(self, files):
        root = Path(tempfile.mkdtemp())
        for rel, text in files.items():
            path = root / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(text.replace("\n", "\r\n").encode("latin-1"))
        return [(f, line, name) for f, line, name in A.dead_externs(root)]

    def test_an_unread_extern_is_flagged_and_a_read_one_is_not(self):
        files = {"src/a.c": "extern u32 gDead;\nextern u32 gLive;\nvoid f(void) { gLive = 1; }\n"}
        self.assertEqual(self.found(files), [("src/a.c", 1, "gDead")])

    def test_a_use_in_a_part_or_a_header_macro_counts(self):
        files = {"src/a.c": 'extern u32 gA;\nextern u32 gB;\n#include "../src/a_part.c"\n#include "Main/a.h"\n',
                 "src/a_part.c": "void f(void) { gA = 1; }\n", "include/Main/a.h": "#define SET_B() (gB = 1)\n"}
        self.assertEqual(self.found(files), [])

    def test_a_name_only_in_a_comment_is_no_use(self):
        files = {"src/a.c": "extern u32 gDead; // set by f\n/* gDead = 1; */\nvoid f(void) { }\n"}
        self.assertEqual(self.found(files), [("src/a.c", 1, "gDead")])

    def test_an_object_a_header_also_declares_is_the_twin_checks(self):
        files = {"src/a.c": '#include "Main/a.h"\nextern u32 gDup;\n', "include/Main/a.h": "extern u32 gDup;\n"}
        self.assertEqual(self.found(files), [])

    def test_prototypes_vendor_trees_and_the_other_units_uses_are_not_dead(self):
        files = {"src/a.c": "extern void func_00100000(void);\nextern u32 gOnlyHere;\n",
                 "src/b.c": "void g(void) { gOnlyHere = 1; }\n", "src/rw/x.c": "extern u32 gDead;\n"}
        self.assertEqual(self.found(files), [("src/a.c", 2, "gOnlyHere")])

    def test_the_tree_has_no_dead_extern(self):
        self.assertEqual(A.dead_externs(), [])


class DeadFunctionTests(unittest.TestCase):
    """A static function (or prototype) of a .c that nothing in its unit mentions again."""

    def found(self, files):
        root = Path(tempfile.mkdtemp())
        for rel, text in files.items():
            path = root / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(text.replace("\n", "\r\n").encode("latin-1"))
        return [(f, line, name) for f, line, name in A.dead_functions(root)]

    def test_an_uncalled_static_function_and_a_static_prototype_are_flagged(self):
        files = {"src/a.c": "static u32 helper(int x)\n{\n    return x;\n}\nstatic u32 func_002bdfb0(int x);\nstatic u32 live(int x) { return x; }\nvoid g(void) { live(1); }\n"}
        self.assertEqual(sorted(name for _f, _l, name in self.found(files)), ["func_002bdfb0", "helper"])

    def test_a_call_in_the_unit_a_part_or_a_header_macro_counts(self):
        files = {"src/a.c": 'static u32 a(void) { return 1; }\nstatic u32 b(void) { return 2; }\nstatic u32 c(void) { return 3; }\n'
                            '#include "../src/a_part.c"\n#include "Main/a.h"\n',
                 "src/a_part.c": "void f(void) { a(); }\n", "include/Main/a.h": "#define CALL_C() c()\n"}
        self.assertEqual(sorted(name for _f, _l, name in self.found(files)), ["b"])

    def test_a_retail_marker_or_address_in_the_doc_block_keeps_a_static(self):
        files = {"src/a.c": "// FUN_001928D0\nstatic void marked(void) { }\n/* retail 0x001d4290 */\nstatic void addressed(void) { }\n"
                            "/* just a note */\nstatic void plain(void) { }\n"}
        self.assertEqual([name for _f, _l, name in self.found(files)], ["plain"])

    def test_a_name_only_in_a_comment_is_no_call_and_a_global_function_is_no_static(self):
        files = {"src/a.c": "static void helper(void) { }\n// helper();\nvoid global_fn(void) { }\nstatic u8 sData __attribute__((aligned(4)));\n"}
        self.assertEqual([name for _f, _l, name in self.found(files)], ["helper"])

    def test_vendor_trees_and_inline_header_helpers_are_not_scanned(self):
        files = {"src/rw/x.c": "static void dead(void) { }\n", "include/h.h": "static inline void unused(void) { }\n"}
        self.assertEqual(self.found(files), [])

    def test_the_report_names_each_function(self):
        import io
        out = io.StringIO()
        A.print_dead_functions([("src/a.c", 3, "helper")], out)
        self.assertIn("src/a.c:3: static function `helper` is called by nothing", out.getvalue())
        self.assertIn("dead-function gate: 1 static function(s)", out.getvalue())

    def test_the_tree_has_no_dead_static_function(self):
        self.assertEqual(A.dead_functions(), [])


if __name__ == "__main__":
    unittest.main()
