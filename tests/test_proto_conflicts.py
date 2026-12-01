#!/usr/bin/env python3
"""tools/proto_conflicts.py: the declaration parser, the merge, the gate."""

import io
import sys
import tempfile
import unittest
from unittest import mock
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import proto_conflicts as P  # noqa: E402

_TMP = []


def tmpdir():
    """a scratch folder that is removed when the test run ends (never a bare mkdtemp: nothing would delete it)"""
    d = tempfile.TemporaryDirectory()
    _TMP.append(d)
    return Path(d.name)


MARK = '/* #line %d\t"%s"\t/* stack depth %d */\n'


def analyse(body, files=None, name="x.c"):
    """the declarations of a hand-written preprocessed unit; `files` are written under a temp root so lines can be found."""
    root = tmpdir()
    for rel, text in (files or {}).items():
        path = root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="latin-1")
    text = MARK % (1, name, 0) + body
    decls, errors = P.analyse_text(text, "src/" + name, root)
    return decls, errors


def sigs(body, **kw):
    decls, errors = analyse(body, **kw)
    assert errors == 0, errors
    return {d["name"]: (d["ret"], d["params"], d["variadic"], d["kind"]) for d in decls}


PRELUDE = ("typedef unsigned char u8;\ntypedef signed short s16;\ntypedef unsigned short u16;\ntypedef unsigned int u32;\n"
           "typedef signed int s32;\ntypedef float f32;\ntypedef unsigned long long u64;\n")


class TypeNormalisationTests(unittest.TestCase):
    def test_typedefs_resolve_and_parameter_names_go(self):
        s = sigs(PRELUDE + "void f(u32 count, s16 id, f32 scale);\nu8 g(u16 a, s32 b);\n")
        self.assertEqual(s["f"][:2], ("void", ["unsigned int", "short", "float"]))
        self.assertEqual(s["g"][:2], ("unsigned char", ["unsigned short", "int"]))

    def test_every_spelling_of_an_integer_is_one_type(self):
        s = sigs("void a(signed int x);\nvoid b(int x);\nvoid c(unsigned x);\nvoid d(long int x, long long y, short int z);\n"
                 "void e(unsigned long long x, unsigned short y, signed char z, char w);\n")
        self.assertEqual(s["a"][1], s["b"][1])
        self.assertEqual(s["c"][1], ["unsigned int"])
        self.assertEqual(s["d"][1], ["long", "long long", "short"])
        self.assertEqual(s["e"][1], ["unsigned long long", "unsigned short", "signed char", "char"])

    def test_qualifiers_of_the_pointee_are_kept_and_top_level_ones_are_not(self):
        s = sigs("void f(const char* a, char* const b, const int c, char* const* d, volatile u8* e);\n".replace("u8", "unsigned char"))
        self.assertEqual(s["f"][1], ["const char*", "char*", "int", "char* const*", "volatile unsigned char*"])

    def test_arrays_and_functions_decay_to_pointers(self):
        s = sigs("void f(int a[4], int b[], void c(int), int (*d)(int, char*), unsigned char (*e)[12]);\n")
        self.assertEqual(s["f"][1], ["int*", "int*", "void (int)*", "int (int, char*)*", "unsigned char[]*"])

    def test_struct_and_typedef_struct_are_one_type_and_an_anonymous_one_takes_the_typedef_name(self):
        s = sigs("typedef struct Foo { int x; } Foo;\ntypedef struct { int y; } Bar;\nstruct Foo* a(Foo* p, struct Foo q);\n"
                 "void b(Bar* p);\nenum Mode { A, B };\ntypedef enum Mode Mode;\nvoid c(Mode m);\n")
        self.assertEqual(s["a"][:2], ("struct Foo*", ["struct Foo*", "struct Foo"]))
        self.assertEqual(s["b"][1], ["struct Bar*"])
        self.assertEqual(s["c"][1], ["enum Mode"])

    def test_void_parameter_list_is_no_parameters_and_an_empty_list_is_unprototyped(self):
        s = sigs("void a(void);\nvoid b();\nint c(const char* fmt, ...);\n")
        self.assertEqual(s["a"][1], [])
        self.assertIsNone(s["b"][1])
        self.assertEqual((s["c"][1], s["c"][2]), (["const char*"], True))

    def test_mode_attribute_makes_a_128_bit_integer(self):
        s = sigs("typedef int long128 __attribute__((mode(TI)));\ntypedef unsigned int u_long128 __attribute__((mode(TI)));\n"
                 "void f(long128 a, u_long128 b);\n")
        self.assertEqual(s["f"][1], ["__int128", "unsigned __int128"])

    def test_a_type_the_unit_never_defined_is_an_opaque_named_type(self):
        decls, errors = analyse("void* kwlnTaskGetWorkData(KwlnTask* task);\nNmContext* make(u32 n);\n")
        self.assertEqual(errors, 0)
        self.assertEqual(decls[0]["params"], ["typedef KwlnTask*"])


class DeclarationKindTests(unittest.TestCase):
    def test_definitions_declarations_and_block_scope_externs(self):
        body = ("void f(int a);\nvoid g(int a)\n{\n    extern void h(unsigned int b);\n    h(a);\n}\nint v = 3;\nstatic void s(int a);\n"
                "static void t(int a) { }\nvoid (*pointer)(int);\nint (*table[2])(void);\n")
        decls, errors = analyse(body)
        self.assertEqual(errors, 0)
        self.assertEqual([(d["name"], d["kind"], d["block"]) for d in decls], [("f", "decl", False), ("g", "def", False), ("h", "decl", True)])

    def test_k_and_r_definition_parameters_are_promoted(self):
        s = sigs(PRELUDE + "void f(slot, id, scale)\nchar slot;\ns16 id;\nf32 scale;\n{\n}\nint g(a, p)\nu32 a;\nchar* p;\n{\n    return 0;\n}\n")
        self.assertEqual(s["f"], ("void", ["int", "int", "double"], False, "def"))
        self.assertEqual(s["g"], ("int", ["unsigned int", "char*"], False, "def"))

    def test_initialisers_and_function_bodies_are_skipped_whole(self):
        body = "int table[3] = { 1, 2, 3 }, count = 3;\nstruct S { int (*cb)(int); } ops = { 0 };\nint after(void)\n{\n    int x = (1 + 2);\n    return x;\n}\nvoid last(char c);\n"
        s = sigs(body)
        self.assertEqual(list(s), ["after", "last"])

    def test_several_declarators_share_the_base_type(self):
        s = sigs("int a(int x), b(char y), *c(void);\n")
        self.assertEqual(s["a"][:2], ("int", ["int"]))
        self.assertEqual(s["b"][:2], ("int", ["char"]))
        self.assertEqual(s["c"][:2], ("int*", []))

    def test_pragmas_and_function_attributes_are_ignored(self):
        s = sigs("#pragma opt_lifetimes on\nvoid f(int a);\n#pragma opt_lifetimes reset\nextern const char D_005CEAE0[] __attribute__((section(\".sdata\")));\nvoid g(void) __attribute__((noreturn));\n")
        self.assertEqual(list(s), ["f", "g"])


class LocationTests(unittest.TestCase):
    def test_file_and_line_of_each_declaration(self):
        files = {"src/x.c": "#include \"h.h\"\n\nextern void first(int a);\n// comment\nextern int second(void);\nvoid third(void) { first(1); }\n",
                 "include/h.h": "typedef int T;\nvoid in_header(T a);\n"}
        body = (MARK % (1, "h.h", 1) + "typedef int T;\nvoid in_header(T a);\n" + MARK % (2, "x.c", 0)
                + "extern void first(int a);\nextern int second(void);\nvoid third(void) { first(1); }\n")
        root = tmpdir()
        for rel, text in files.items():
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_text(text)
        decls, _ = P.analyse_text(MARK % (1, "x.c", 0) + body, "src/x.c", root)
        self.assertEqual([(d["name"], d["file"], d["line"]) for d in decls],
                         [("in_header", "include/h.h", 2), ("first", "src/x.c", 3), ("second", "src/x.c", 5), ("third", "src/x.c", 6)])

    def test_two_headers_of_one_basename_are_told_apart_by_the_include_directive(self):
        files = {"src/x.c": "#include \"a/t.h\"\n#include \"b/t.h\"\n", "include/a/t.h": "void from_a(int a);\n", "include/b/t.h": "void from_b(int b);\n"}
        root = tmpdir()
        for rel, text in files.items():
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_text(text)
        text = (MARK % (1, "x.c", 0) + MARK % (1, "t.h", 1) + "void from_a(int a);\n" + MARK % (2, "x.c", 0)
                + MARK % (1, "t.h", 1) + "void from_b(int b);\n" + MARK % (3, "x.c", 0))
        decls, _ = P.analyse_text(text, "src/x.c", root)
        self.assertEqual([(d["name"], d["file"]) for d in decls], [("from_a", "include/a/t.h"), ("from_b", "include/b/t.h")])

    def test_a_part_included_by_a_relative_path_is_normalised(self):
        files = {"src/x.c": '#include "../src/y_part.c"\n', "src/y_part.c": "void in_part(int a);\n"}
        root = tmpdir()
        for rel, text in files.items():
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_text(text)
        text = MARK % (1, "x.c", 0) + MARK % (1, "y_part.c", 1) + "void in_part(int a);\n" + MARK % (2, "x.c", 0)
        decls, _ = P.analyse_text(text, "src/x.c", root)
        self.assertEqual((decls[0]["file"], decls[0]["line"]), ("src/y_part.c", 1))


def site(file, line, ret, params, kind="decl", variadic=False, name=None, block=False, knr=False):
    return dict(name=name or "f", ret=ret, params=params, variadic=variadic, kind=kind, file=file, line=line, unit="src/u.c", block=block,
                knr=knr, approx=False)


class MergeTests(unittest.TestCase):
    def merge(self, *decls):
        return P.merge([("src/u.c", list(decls))])

    def test_agreeing_declarations_are_no_conflict_however_often_seen(self):
        d = site("include/a.h", 3, "void", ["int"])
        self.assertEqual(P.merge([("src/a.c", [d]), ("src/b.c", [dict(d)])]), {})

    def test_the_definition_is_the_reference_and_every_other_site_that_differs_is_counted(self):
        c = self.merge(site("include/a.h", 3, "void", ["unsigned short"]), site("src/b.c", 9, "void", ["long long"]),
                       site("src/c.c", 12, "void", ["short"]), site("src/a.c", 40, "void", ["unsigned short"], kind="def"))
        self.assertEqual(c["f"]["ref"], ("void", ("unsigned short",), False))
        self.assertEqual([(r["file"], r["line"]) for r in c["f"]["bad"]], [("src/b.c", 9), ("src/c.c", 12)])
        self.assertTrue(c["f"]["has_def"])

    def test_without_a_definition_the_most_common_signature_wins_and_a_header_breaks_a_tie(self):
        c = self.merge(site("src/a.c", 1, "int", ["int"]), site("src/b.c", 1, "int", ["int"]), site("src/c.c", 1, "int", ["unsigned int"]))
        self.assertEqual([r["file"] for r in c["f"]["bad"]], ["src/c.c"])
        c = self.merge(site("src/a.c", 1, "int", ["int"]), site("include/h.h", 1, "int", ["unsigned int"]))
        self.assertEqual([r["file"] for r in c["f"]["bad"]], ["src/a.c"])
        self.assertFalse(c["f"]["has_def"])

    def test_an_owner_header_is_the_reference_even_when_the_local_copies_outnumber_it(self):
        c = self.merge(site("include/h.h", 1, "void*", ["void*", "unsigned int"]), site("src/a.c", 1, "void", ["void*", "int"]),
                       site("src/b.c", 1, "void", ["void*", "int"]), site("src/c.c", 1, "void", ["void*", "int"]))
        self.assertEqual(c["f"]["ref"], ("void*", ("void*", "unsigned int"), False))
        self.assertEqual([r["file"] for r in c["f"]["bad"]], ["src/a.c", "src/b.c", "src/c.c"])
        # a vendor shim header is no owner
        c = self.merge(site("include/rw/std/string.h", 1, "int", ["int"]), site("src/a.c", 1, "unsigned int", ["int"]),
                       site("src/b.c", 1, "unsigned int", ["int"]))
        self.assertEqual([r["file"] for r in c["f"]["bad"]], ["include/rw/std/string.h"])

    def test_an_unprototyped_declaration_agrees_with_any_parameter_list_but_not_another_return_type(self):
        c = self.merge(site("src/a.c", 1, "int", ["int"], kind="def"), site("src/b.c", 1, "int", None))
        self.assertEqual(c, {})
        c = self.merge(site("src/a.c", 1, "int", ["int"], kind="def"), site("src/b.c", 1, "unsigned int", None))
        self.assertEqual(len(c["f"]["bad"]), 1)

    def test_address_spelled_twins_and_a_registered_name_are_one_function(self):
        a = site("src/a.c", 1, "void", ["int"], name="FUN_0016BC80")
        b = site("src/b.c", 1, "void", ["unsigned int"], name="func_0016bc80")
        c = self.merge(a, b)
        self.assertEqual(list(c), ["func_0016bc80"])
        self.assertEqual(P.function_key("FUN_0016BC80"), P.function_key("func_0016bc80"))

    def test_a_real_name_is_the_display_name_of_a_function_with_address_spellings(self):
        self.assertEqual(P.display_name({"FUN_00100EC0", "H_Cdvd_Destroy"}), "H_Cdvd_Destroy")
        self.assertEqual(P.display_name({"FUN_00100EC0"}), "func_00100ec0")

    def test_a_view_declares_the_function_under_the_canonical_spelling_the_rule_name_dupes_uses(self):
        # `FUN_001749a0` (defined so) is the spelling, though the report labels the conflict by the lowercase func_ one
        self.assertEqual(P.canonical_name({"FUN_001749a0", "func_001749a0"}, {"FUN_001749a0"}), "FUN_001749a0")
        self.assertEqual(P.canonical_name({"FUN_001749a0", "func_001749a0"}, {"func_001749a0"}), "func_001749a0")
        with mock.patch.object(P, "registry_addresses", lambda: {}):
            self.assertEqual(P.canonical_name({"FUN_001749a0", "func_001749a0"}), "func_001749a0")        # nothing registered: func_ first
        with mock.patch.object(P, "registry_addresses", lambda: {"FUN_001749a0": 0x1749A0}):
            self.assertEqual(P.canonical_name({"FUN_001749a0", "func_001749a0"}), "FUN_001749a0")         # the registered spelling
            self.assertEqual(P.canonical_name({"FUN_001749a0", "func_001749a0"}, {"func_001749a0"}), "func_001749a0")   # a definition beats the registry
        # a real name beats every address spelling, definition or not; the report's label is unchanged
        self.assertEqual(P.canonical_name({"FUN_00100EC0", "H_Cdvd_Destroy"}, {"FUN_00100EC0"}), "H_Cdvd_Destroy")
        self.assertEqual(P.display_name({"FUN_001749a0", "func_001749a0"}), "func_001749a0")

    def test_a_view_under_the_definitions_spelling_is_right_and_under_the_other_is_a_second_spelling(self):
        root = tmpdir()
        P._LINES.clear()
        self.addCleanup(P._LINES.clear)
        (root / "src").mkdir()
        (root / "src/callee.c").write_text("unsigned short FUN_00100000(short id)\n{\n    return id;\n}\n".replace(chr(92) + "n", chr(10)), encoding="latin-1")
        (root / "src/caller.c").write_text("extern int FUN_00100000(int id);" + chr(10), encoding="latin-1")
        units = [("src/callee.c", [site("src/callee.c", 1, "unsigned short", ["short"], kind="def", name="FUN_00100000")]),
                 ("src/caller.c", [site("src/caller.c", 1, "int", ["int"], name="FUN_00100000")]),
                 ("src/other.c", [site("src/other.c", 1, "unsigned short", ["short"], name="func_00100000")])]
        ev = "true: lhu of the id at 0x1a2b3c in the callee; retail: andi 0xffff at 0x4d5e6f in the caller"
        view = dict(function="FUN_00100000", file="src/caller.c", view="int FUN_00100000(int id);", evidence=ev, line=1, error=None)
        self.assertEqual(P.view_problems(units, views=[view], seed=None, root=root), [])
        wrong = dict(view, function="func_00100000", view="int func_00100000(int id);")
        (root / "src/caller.c").write_text("extern int func_00100000(int id);" + chr(10), encoding="latin-1")
        P._LINES.clear()
        problems = P.view_problems(units, views=[wrong], seed=None, root=root)
        self.assertTrue(any("one real name is FUN_00100000" in x for x in problems), problems)

    def test_kinds_of_difference(self):
        ref = ("void", ("int", "const char*"), False)
        k = lambda *s: P.kind_of(ref, ("void", tuple(s), False))
        self.assertEqual(k("unsigned int", "const char*"), "param signedness")
        self.assertEqual(k("short", "const char*"), "param K&R promotion")
        self.assertEqual(k("long long", "const char*"), "param width")
        self.assertEqual(k("int", "char*"), "param qualifiers")
        self.assertEqual(k("int", "void*"), "param pointee")
        self.assertEqual(k("void*", "const char*"), "param pointer/int")
        self.assertEqual(k("int"), "arity")
        self.assertEqual(P.kind_of(ref, ("int", ref[1], False)), "return other")
        self.assertEqual(P.kind_of(ref, ("void*", ref[1], False)), "return pointer/int")

    def test_directories_buckets_and_the_split_between_workers(self):
        self.assertEqual(P.bucket("src/Main/Battle/Cmd/bp_rush.c"), "src/Main/Battle")
        self.assertEqual(P.bucket("src/Kosaka/Field/k_unit.c"), "src/Kosaka")
        self.assertEqual(P.bucket("include/Main/Battle/Result/br_root.h"), "include/Main/Battle")
        self.assertEqual(P.bucket("src/h_snd.c"), "src/h_snd.c")
        conflicts = {"f%d" % i: dict(ref=("void", (), False), bad=[site("src/%s/x.c" % d, 1, "int", None)] * n, rows=[], has_def=False)
                     for i, (d, n) in enumerate([("A", 5), ("B", 4), ("C", 3), ("D", 3)])}
        parts = P.split(conflicts, 2)
        self.assertEqual(sorted(sum(n for _b, n in g) for g in parts), [7, 8])


class RetailViewTests(unittest.TestCase):
    """config/retail_view_allowlist.txt: a caller's evidenced per-file view of a callee is not a conflict site, and a malformed, header-bound,
    second-spelling, evidence-less or stale line fails"""

    EVIDENCE = "true: lhu of the id at 0x1a2b3c in the callee's body; retail: andi 0xffff at 0x4d5e6f in the caller on the narrowed result"

    def setUp(self):
        self.root = tmpdir()
        P._LINES.clear()
        self.addCleanup(P._LINES.clear)
        (self.root / "src").mkdir()
        (self.root / "src/callee.c").write_text("unsigned short f(short id)\n{\n    return id;\n}\n", encoding="latin-1")
        (self.root / "src/caller.c").write_text('#include "h.h"\n\nextern int f(int id);\n\nint g(int q)\n{\n    return f(q);\n}\n', encoding="latin-1")
        (self.root / "src/other.c").write_text("extern long long f(long long id);\n", encoding="latin-1")
        self.units = [("src/callee.c", [site("src/callee.c", 1, "unsigned short", ["short"], kind="def")]),
                      ("src/h", [site("include/h.h", 3, "unsigned short", ["short"])]),
                      ("src/caller.c", [site("src/caller.c", 3, "int", ["int"])]),
                      ("src/other.c", [site("src/other.c", 1, "long long", ["long long"])])]

    def view(self, **kw):
        e = dict(function="f", file="src/caller.c", view="int f(int id);", evidence=self.EVIDENCE, line=1, error=None)
        e.update(kw)
        return e

    def merge(self, views):
        return P.merge(self.units, views=views, root=self.root)

    def problems(self, views, seed=None):
        return P.view_problems(self.units, views=views, seed=seed, root=self.root)

    def test_a_listed_view_is_not_a_conflict_site_and_the_other_one_still_is(self):
        c = self.merge([self.view()])
        self.assertEqual([r["file"] for r in c["f"]["bad"]], ["src/other.c"])
        self.assertTrue([r for r in c["f"]["rows"] if r["file"] == "src/caller.c"][0]["view"])
        self.assertEqual(self.problems([self.view()]), [])

    def test_with_every_disagreeing_site_a_listed_view_the_function_is_no_conflict_at_all(self):
        c = self.merge([self.view(), self.view(file="src/other.c", view="long long f(long long id);")])
        self.assertEqual(c, {})

    def test_a_view_whose_declaration_reads_differently_is_not_exempt_and_is_stale(self):
        views = [self.view(view="int f(long id);")]
        self.assertEqual(len(self.merge(views)["f"]["bad"]), 2)
        self.assertIn("stale, the declaration is gone", self.problems(views)[0])

    def test_a_view_whose_declaration_was_deleted_is_stale(self):
        (self.root / "src/caller.c").write_text("int g(int q)\n{\n    return q;\n}\n", encoding="latin-1")
        P._LINES.clear()
        self.assertIn("stale", self.problems([self.view()])[0])

    def test_a_view_the_caller_now_agrees_with_is_stale(self):
        self.units[2] = ("src/caller.c", [site("src/caller.c", 1, "unsigned short", ["short"])])
        (self.root / "src/caller.c").write_text("extern unsigned short f(short id);\n", encoding="latin-1")
        P._LINES.clear()
        problems = self.problems([self.view(view="unsigned short f(short id);")])
        self.assertTrue(any("agrees with the true type now" in x for x in problems), problems)

    def test_a_view_with_no_other_declaration_carrying_the_true_type_is_stale(self):
        self.units = [self.units[2]]
        problems = self.problems([self.view()])
        self.assertTrue(any("no other declaration carries the true type" in x for x in problems), problems)

    def test_a_view_in_a_header_is_refused(self):
        entry = P.read_views_text("f | include/h.h | int f(int id); | " + self.EVIDENCE)[0]
        self.assertIn("never a header", entry["error"])

    def test_the_evidence_must_name_both_the_true_type_and_the_retail_instruction(self):
        for ev, fragment in (("true: lhu of the id in the callee body", "needs both"),
                             ("retail: andi 0xffff at 0x4d5e6f in the caller", "needs both"),
                             ("true: ; retail: andi 0xffff at 0x4d5e6f", "`true:` part"),
                             ("true: lhu of the id in the body; retail:", "`retail:` part"),
                             ("because retail does it", "needs both")):
            entry = P.read_views_text("f | src/caller.c | int f(int id); | " + ev)[0]
            self.assertIsNotNone(entry["error"], ev)
            self.assertIn(fragment, entry["error"], ev)
        ok = P.read_views_text("f | src/caller.c | int f(int id); | " + self.EVIDENCE)[0]
        self.assertIsNone(ok["error"])

    def test_a_line_with_a_missing_field_is_malformed(self):
        self.assertIn("function | caller file | view | evidence", P.read_views_text("f | src/caller.c | int f(int id);")[0]["error"])
        self.assertIn("does not declare f", P.read_views_text("f | src/caller.c | int g(int id); | " + self.EVIDENCE)[0]["error"])

    def test_a_view_under_a_second_spelling_is_refused(self):
        self.units[2] = ("src/caller.c", [site("src/caller.c", 1, "int", ["int"], name="FUN_00100000")])
        self.units[0] = ("src/callee.c", [site("src/callee.c", 1, "unsigned short", ["short"], kind="def", name="func_00100000")])
        (self.root / "src/caller.c").write_text("extern int FUN_00100000(int id);\n", encoding="latin-1")
        (self.root / "src/callee.c").write_text("unsigned short func_00100000(short id)\n{\n    return id;\n}\n", encoding="latin-1")
        P._LINES.clear()
        views = [self.view(function="FUN_00100000", view="int FUN_00100000(int id);")]
        problems = self.problems(views)
        self.assertTrue(any("one real name is func_00100000" in x for x in problems), problems)

    def test_after_the_seeding_closes_a_new_line_fails_and_a_missing_one_is_fine(self):
        self.assertEqual(self.problems([self.view()], seed={("f", "src/caller.c")}), [])
        self.assertEqual(self.problems([], seed={("f", "src/caller.c")}), [])
        problems = self.problems([self.view()], seed={("g", "src/other.c")})
        self.assertTrue(any("added after the seeding closed" in x for x in problems), problems)

    def test_a_line_listed_twice_is_refused(self):
        problems = self.problems([self.view(), self.view(line=2)])
        self.assertTrue(any("listed twice" in x for x in problems), problems)

    def test_the_seed_command_refuses_once_the_set_is_frozen_and_a_header(self):
        with mock.patch.object(P, "read_view_seed", lambda path=None: {("f", "src/caller.c")}):
            self.assertEqual(P.seed_views(self.units, ["f"], "src/caller.c", self.EVIDENCE), 2)
        self.assertEqual(P.seed_views(self.units, ["f"], "include/h.h", self.EVIDENCE), 2)
        self.assertEqual(P.seed_views(self.units, ["f"], "src/caller.c", "no evidence"), 2)

    def test_seeding_writes_the_declaration_as_the_caller_spells_it_and_close_freezes_the_set(self):
        views, seed = self.root / "views.txt", self.root / "seed.txt"
        with mock.patch.object(P, "VIEWS", views), mock.patch.object(P, "VIEW_SEED", seed), mock.patch.object(P, "REPO", self.root):
            self.assertEqual(P.seed_views(self.units, ["f"], "src/caller.c", self.EVIDENCE), 0)
            line = [x for x in views.read_text().splitlines() if x and not x.startswith("#")][0]
            self.assertEqual(line, "f | src/caller.c | int f(int id); | " + self.EVIDENCE)
            self.assertEqual(P.close_views(), 0)
            self.assertEqual(P.read_view_seed(), {("f", "src/caller.c")})
            self.assertEqual(P.seed_views(self.units, ["f"], "src/other.c", self.EVIDENCE), 2)     # closed: nothing more can be seeded
            self.assertEqual(P.close_views(), 2)


class DeadPrototypeTests(unittest.TestCase):
    """A function prototype of a .c that nothing in its unit mentions again."""

    def dead(self, files, results):
        root = tmpdir()
        for rel, text in files.items():
            path = root / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(text.replace("\n", "\r\n").encode("latin-1"))
        return [(f, line, name) for f, line, name in P.dead_prototypes(results, root)]

    def test_an_unmentioned_prototype_is_dead_and_a_called_one_is_not(self):
        files = {"src/a.c": "extern void unused(int a);\nextern void used(int a);\nvoid g(void) { used(1); }\n"}
        results = [("src/a.c", [site("src/a.c", 1, "void", ["int"], name="unused"), site("src/a.c", 2, "void", ["int"], name="used"),
                                site("src/a.c", 3, "void", [], kind="def", name="g")])]
        self.assertEqual(self.dead(files, results), [("src/a.c", 1, "unused")])

    def test_a_call_statement_is_not_a_declaration_and_a_header_mention_or_block_scope_keeps_it(self):
        files = {"src/a.c": '#include "Main/a.h"\nextern int viaheader(int a);\nextern int viamacro(int a);\nint g(void) { int x;\n    x = called(1);\n    return x; }\n'
                            "extern int called(int a);\n",
                 "include/Main/a.h": "#define M() viamacro(2)\n"}
        results = [("src/a.c", [site("src/a.c", 3, "int", ["int"], name="viamacro"), site("src/a.c", 7, "int", ["int"], name="called"),
                                site("src/a.c", 5, "int", ["int"], name="blk", block=True)])]
        self.assertEqual(self.dead(files, results), [])

    def test_a_unit_and_its_parts_share_their_mentions(self):
        files = {"src/a.c": 'extern void helper(int a);\n#include "../src/a_part.c"\n', "src/a_part.c": "void f(void) { helper(1); }\n"}
        results = [("src/a.c", [site("src/a.c", 1, "void", ["int"], name="helper")])]
        self.assertEqual(self.dead(files, results), [])

    def test_the_report_names_each_prototype(self):
        out = io.StringIO()
        P.print_dead_prototypes([("src/a.c", 3, "unused")], out)
        self.assertIn("src/a.c:3: prototype of `unused`", out.getvalue())
        self.assertIn("dead-prototype gate: 1 function prototype(s)", out.getvalue())


class BaselineTests(unittest.TestCase):
    def test_gate_problems(self):
        base = {"a": 2, "b": 1, "gone": 1}
        problems = P.gate({"a": 2, "b": 3, "new": 1}, base)
        self.assertEqual(problems, ["b: 3 disagreeing site(s), the baseline allows 1", "new: 1 disagreeing site(s), not in the baseline",
                                    "gone: stale baseline line, the declarations agree now: run --update"])
        self.assertEqual(P.gate({"a": 1}, {"a": 2}), ["a: stale baseline line (2), 1 site(s) left: run --update"])
        self.assertEqual(P.gate({"a": 2}, {"a": 2}), [])

    def test_baseline_round_trip_and_comments(self):
        path = tmpdir() / "b.txt"
        P.write_baseline({"zeta": 2, "alpha": 1}, path)
        text = path.read_text()
        self.assertTrue(text.startswith("# "))
        self.assertLess(text.index("alpha"), text.index("zeta"))
        self.assertEqual(P.read_baseline(path), {"alpha": 1, "zeta": 2})

    def test_update_refuses_to_add_or_raise_a_line_and_ratchets_down(self):
        path = tmpdir() / "b.txt"
        P.write_baseline({"a": 3, "b": 1}, path)
        saved_collect, saved_merge, saved_baseline = P.collect, P.merge, P.BASELINE
        P.BASELINE = path
        try:
            def conflicts(counts):
                return {n: dict(ref=("void", (), False), bad=[dict(site("src/x.c", i, "int", None), sig=("int", None, False)) for i in range(k)], rows=[], has_def=False)
                        for n, k in counts.items()}

            P.collect = lambda *a, **k: ([], 0, 1)
            P.merge = lambda results: conflicts({"a": 4, "b": 1})
            out = io.StringIO()
            old = sys.stdout
            sys.stdout = out
            try:
                self.assertEqual(P.main(["--update"]), 2)
                self.assertEqual(P.read_baseline(path), {"a": 3, "b": 1})
                P.merge = lambda results: conflicts({"a": 2})
                self.assertEqual(P.main(["--update"]), 0)
            finally:
                sys.stdout = old
            self.assertEqual(P.read_baseline(path), {"a": 2})
        finally:
            P.collect, P.merge, P.BASELINE = saved_collect, saved_merge, saved_baseline


class TreeTests(unittest.TestCase):
    def test_the_tree_is_at_or_below_the_baseline(self):
        import toolchain as TC
        import verify

        try:
            if TC.compiler_unavailable(P.REPO / "src/h_pad.c", verify.load_config()):
                self.skipTest("mwcc is not configured")
        except (Exception, SystemExit) as error:   # no local config at all (verify.load_config exits)
            self.skipTest(str(error))
        conflicts, errors, _n = P.run(jobs=4)
        self.assertEqual(errors, 0)
        self.assertEqual(P.gate(P.counts(conflicts), P.read_baseline()), [])

    def test_no_function_prototype_of_the_tree_is_dead(self):
        import toolchain as TC
        import verify

        try:
            if TC.compiler_unavailable(P.REPO / "src/h_pad.c", verify.load_config()):
                self.skipTest("mwcc is not configured")
        except (Exception, SystemExit) as error:
            self.skipTest(str(error))
        results, _errors, _n = P.collect(jobs=4)
        self.assertEqual(P.dead_prototypes(results), [])


if __name__ == "__main__":
    unittest.main()
