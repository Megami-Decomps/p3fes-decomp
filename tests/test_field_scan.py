#!/usr/bin/env python3
"""tools/field_scan.py: struct bodies and members read from C text without a compiler (the gate of provisional struct fields)."""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import field_scan as FS  # noqa: E402

REPO = Path(__file__).resolve().parents[1]


def names(body):
    return [m.name for m in body.members]


class BodyTests(unittest.TestCase):
    def test_tagged_and_typedef_names_and_the_owner_rule(self):
        text = ("typedef struct Foo {\n    s32 a;\n} Foo;\n"                  # tag and typedef: the tag is the owner
                "typedef struct {\n    u8 b;\n} Anon;\n"                         # anonymous + typedef: the typedef name
                "typedef struct Tagged {\n    u8 c;\n} Alias, *PAlias;\n"      # tag first, every typedef name listed
                "struct Plain {\n    u8 d;\n};\n")
        bodies = FS.scan_text(text)
        self.assertEqual([(b.owner, b.tag, b.typedefs) for b in bodies],
                         [("Foo", "Foo", ["Foo"]), ("Anon", None, ["Anon"]), ("Tagged", "Tagged", ["Alias", "PAlias"]), ("Plain", "Plain", [])])
        self.assertEqual([b.line for b in bodies], [1, 4, 7, 10])
        self.assertEqual([(m.name, m.line) for m in bodies[0].members], [("a", 2)])

    def test_member_declarations_of_every_shape(self):
        text = ("struct S {\n"
                "    u32 plain;\n"
                "    u8 two, *ptr;\n"
                "    s16 arr[4][N + 1];\n"
                "    u32 bits : 3;\n"
                "    void (*callback)(int, int);\n"
                "    struct Other* link;\n"
                "    const unsigned char flags;\n"
                "    f32 vec[3];\n"
                "};\n")
        (b,) = FS.scan_text(text)
        self.assertEqual(names(b), ["plain", "two", "ptr", "arr", "bits", "callback", "link", "flags", "vec"])
        self.assertEqual([m.line for m in b.members], [2, 3, 3, 4, 5, 6, 7, 8, 9])

    def test_pointer_to_array_and_attributed_members(self):
        text = ("struct S {\n"
                "    char (*names)[0x20];              // 0x18: node names\n"
                "    u16 (*gifts)[4];\n"
                "    RwMatrix mat __attribute__((aligned(16))); // 0x00\n"
                "    void (*table[3])(void);\n"
                "    u8 last;\n"
                "};\n")
        (b,) = FS.scan_text(text)
        self.assertEqual(names(b), ["names", "gifts", "mat", "table", "last"])

    def test_comments_strings_and_character_constants_hide_braces_and_semicolons(self):
        text = ("struct S {\n"
                "    u8 a; /* } struct Fake { u8 x; }; */\n"
                "    u8 b; // { not a brace ;\n"
                "    char c; /* '\"' */\n"
                "};\n"
                "const char* gStr = \"} struct Fake2 { int y; };\";\n")
        bodies = FS.scan_text(text)
        self.assertEqual([(b.owner, names(b)) for b in bodies], [("S", ["a", "b", "c"])])

    def test_an_anonymous_nested_record_belongs_to_the_nearest_named_one(self):
        text = ("typedef struct Outer {\n"
                "    u8 first;\n"
                "    union {\n"
                "        s32 whole;\n"
                "        struct {\n"
                "            s8 low;\n"
                "            s8 high;\n"
                "        };\n"
                "    };\n"
                "    u8 last;\n"
                "} Outer;\n")
        (b,) = FS.scan_text(text)
        self.assertEqual((b.owner, names(b)), ("Outer", ["first", "whole", "low", "high", "last"]))
        self.assertEqual([m.line for m in b.members], [2, 4, 6, 7, 10])

    def test_a_named_nested_record_is_its_own_body_and_its_declarator_a_member_of_the_parent(self):
        text = ("struct Outer {\n"
                "    struct Inner {\n"
                "        u8 x;\n"
                "    } inner;\n"
                "    u8 y;\n"
                "};\n")
        bodies = {b.owner: b for b in FS.scan_text(text)}
        self.assertEqual(names(bodies["Inner"]), ["x"])
        self.assertEqual(names(bodies["Outer"]), ["inner", "y"])
        self.assertEqual([m.line for m in bodies["Outer"].members], [4, 5])

    def test_a_record_defined_twice_in_both_arms_of_a_conditional_is_two_bodies(self):
        text = ("#ifdef NON_MATCHING\nstruct S { u8 a; };\n#else\nstruct S { u8 b; };\n#endif\n")
        bodies = FS.scan_text(text)
        self.assertEqual([(b.owner, names(b), b.line) for b in bodies], [("S", ["a"], 2), ("S", ["b"], 4)])

    def test_enums_and_function_bodies_are_not_records(self):
        text = ("enum E { A, B, C };\n"
                "typedef enum { D, F } EE;\n"
                "void f(void)\n{\n    struct Local { int z; } l;\n    if (1) { int q; }\n}\n"
                "struct S { u8 a; };\n")
        owners = [b.owner for b in FS.scan_text(text)]
        self.assertEqual(owners, ["Local", "S"])        # a function-local struct is a body too, enums are not

    def test_crlf_text_and_odd_bytes_keep_the_line_numbers(self):
        text = "struct S {\r\n    u8 a;\r\n    char s[4]; /* \x85 \x0c */\r\n    u8 b;\r\n};\r\n"
        (b,) = FS.scan_text(text)
        self.assertEqual([(m.name, m.line) for m in b.members], [("a", 2), ("s", 3), ("b", 4)])
        self.assertEqual(len(FS.split_plain(text)), 5)           # str.splitlines would see the 0x85 and the form feed as line ends
        self.assertEqual(FS.split_plain(text)[3], "    u8 b;")


class MacroTests(unittest.TestCase):
    TEXT = ("#define WORK_FIELDS(WORD08) \\\n"
            "    s8 state;                   /* 0x0000 */ \\\n"
            "    union { \\\n"
            "        s32 unitIndex; \\\n"
            "        struct { s8 unk_04; s8 pad_0005; }; \\\n"
            "    }; \\\n"
            "    WORD08 \\\n"
            "    u8 last;\n"
            "typedef struct A {\n"
            "    WORK_FIELDS(u8 tail;)\n"
            "} A;\n"
            "typedef struct B {\n"
            "    WORK_FIELDS(void* tail;)\n"
            "    u8 own;\n"
            "} B;\n"
            "typedef struct C {\n"
            "    u8 plain;\n"
            "} C;\n")

    def test_a_field_list_macro_is_a_body_and_the_structs_that_name_it_include_it(self):
        bodies = FS.scan_text(self.TEXT, "h.h")
        macros = {b.tag: b for b in bodies if b.kind == "macro"}
        self.assertEqual(list(macros), ["WORK_FIELDS"])
        m = macros["WORK_FIELDS"]
        self.assertEqual([(x.name, x.line, x.macro) for x in m.members],
                         [("state", 2, "WORK_FIELDS"), ("unitIndex", 4, "WORK_FIELDS"), ("unk_04", 5, "WORK_FIELDS"),
                          ("pad_0005", 5, "WORK_FIELDS"), ("last", 8, "WORK_FIELDS")])
        by_owner = {b.owner: b for b in bodies if b.kind != "macro"}
        self.assertEqual([x.name for x in FS.members_with_macros(by_owner["A"], macros)], ["state", "unitIndex", "unk_04", "pad_0005", "last"])
        self.assertEqual([x.name for x in FS.members_with_macros(by_owner["B"], macros)], ["own", "state", "unitIndex", "unk_04", "pad_0005", "last"])
        self.assertEqual([x.name for x in FS.members_with_macros(by_owner["C"], macros)], ["plain"])

    def test_a_define_without_a_semicolon_is_no_field_list(self):
        bodies = FS.scan_text("#define FLAG_A 1\n#define TWICE(x) ((x) * 2)\nstruct S { u8 a; };\n")
        self.assertEqual([b.owner for b in bodies], ["S"])

    def test_the_real_macro_of_the_tree(self):
        path = REPO / "include" / "Yajima" / "y_misc_internal.h"
        if not path.is_file():
            self.skipTest("no y_misc_internal.h")
        bodies, _lines = FS.read_bodies(path)
        macros = {b.tag: b for b in bodies if b.kind == "macro"}
        self.assertIn("Y_UNIT_WORK_FIELDS", macros)
        users = {b.owner for b in bodies if b.kind != "macro" and "Y_UNIT_WORK_FIELDS" in b.idents}
        self.assertEqual(users, {"YUnitWork", "YNpcThinkWork"})
        self.assertIn("mainModel", [m.name for m in macros["Y_UNIT_WORK_FIELDS"].members])


class TagTests(unittest.TestCase):
    def test_trailing_tags_of_both_comment_forms(self):
        self.assertEqual(FS.tag_of_line("    u32 a; // Provisional name: the role is a guess"), ("the role is a guess", None))
        self.assertEqual(FS.tag_of_line("    u32 a; /* 0x04 */ // Provisional name: a guess\r\n"), ("a guess", None))
        self.assertEqual(FS.tag_of_line("    u32 a; // 0x04 the thing // Provisional name: a guess"), ("a guess", None))
        self.assertEqual(FS.tag_of_line("    u32 a;  /* Provisional name: a guess */ \\"), ("a guess", None))
        self.assertEqual(FS.tag_of_line("    u32 a; /* Provisional name:  spaced   out */"), ("spaced   out", None))
        self.assertEqual(FS.tag_of_line("    u32 a; // 0x04"), (None, None))

    def test_a_mistyped_tag_is_reported(self):
        for bad in ("u32 a; // provisional name: x", "u32 a; //Provisional name x", "u32 a; /* Provisional Name: x */ more"):
            text, msg = FS.tag_of_line(bad)
            self.assertIsNone(text, bad)
            self.assertTrue(msg and "malformed" in msg, bad)


class DeclarationTests(unittest.TestCase):
    TEXT = ("extern u32 gA, *gB[4];\n"
            "static const char sName[] = \"x;y\";\n"
            "typedef struct Foo { int a; } Foo;\n"
            "struct Bar { int b; };\n"
            "u32 gDef = 5;\n"
            "void func(int x) { int local; local = 1; }\n"
            "extern void (*gCb)(int);\n"
            "void proto(int);\n"
            "static T table[] = {\n    {1, 2},\n    {3, 4},\n};\n"
            "extern u8 DAT_007ce290;\n"
            "struct Foo gBar;\n")

    def test_file_scope_data_declarations(self):
        got = [(d.name, d.line, d.extern, d.static, d.initialised) for d in FS.file_scope_declarations(self.TEXT, "a.c")]
        self.assertEqual(got, [("gA", 1, True, False, False), ("gB", 1, True, False, False), ("sName", 2, False, True, True),
                               ("gDef", 5, False, False, True), ("gCb", 7, True, False, False), ("table", 9, False, True, True),
                               ("DAT_007ce290", 13, True, False, False), ("gBar", 14, False, False, False)])

    def test_k_and_r_parameters_prototype_parameters_and_block_scope_externs_are_no_file_scope_objects(self):
        text = ("void place(unit, source)\n    BtlUnit* unit;\n    BtlUnit* source;\n{\n    extern u32 blockScope;\n}\n"
                "void queue(void (*initFunc)(BtlAction* action), u32 (*updateFunc)(BtlAction* action));\n"
                "extern u8 (*const sQuery)(BtlAction* a, u32 c);\n"
                "u32 gAfter;\n")
        self.assertEqual([(d.name, d.line) for d in FS.file_scope_declarations(text)], [("sQuery", 8), ("gAfter", 9)])

    def test_a_record_definition_with_declarators_declares_those_objects(self):
        text = "struct A { int a; } gRec, *gPtr;\nstatic struct { u8 x; } sAnon;\ntypedef struct B { int b; } B;\n"
        self.assertEqual([(d.name, d.static) for d in FS.file_scope_declarations(text)], [("gRec", False), ("gPtr", False), ("sAnon", True)])

    def test_prototypes_typedefs_records_and_function_bodies_declare_no_object(self):
        names_ = {d.name for d in FS.file_scope_declarations(self.TEXT)}
        for n in ("func", "proto", "Foo", "Bar", "a", "b", "local", "x"):
            self.assertNotIn(n, names_)


class TreeTests(unittest.TestCase):
    def test_every_record_of_the_tree_has_an_owner_and_members(self):
        import provisional as P
        total = 0
        for path in P.source_files(REPO, headers=True):
            bodies, _lines = FS.read_bodies(path, REPO)
            for b in bodies:
                total += 1
                self.assertTrue(b.owner, "%s:%d" % (b.file, b.line))
        self.assertGreater(total, 1500)


if __name__ == "__main__":
    unittest.main()
