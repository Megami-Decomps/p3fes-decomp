#!/usr/bin/env python3
"""tools/proto_names.py: the insertion shapes, the type and name decisions on hand-built declaration groups, the edit proof, and
(libclang) the collector, apply and lint on a synthetic tree."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import proto_names as PN  # noqa: E402

try:
    import clang.cindex  # noqa: F401
    HAVE_CLANG = True
except ImportError:
    HAVE_CLANG = False

BLOCKED = PN.C_KEYWORDS | PN.TYPE_WORDS | {"Vec", "MODE_A"}


def param(name="", canon="unsigned int", kind="int", typ=None, start=0, end=0, size=4):
    return {"name": name, "type": typ or canon, "canon": canon, "kind": kind, "size": size, "start": start, "end": end}


def rec(name, params, is_def=False, file="src/a.c", off=0, usr=None, noproto=False, editable=True):
    return {"usr": usr or "c:@F@" + name, "name": name, "file": file, "off": off, "line": 1, "is_def": is_def, "static": False,
            "variadic": False, "noproto": noproto, "editable": editable, "params": params}


def decide(recs, **kw):
    groups = {}
    for r in recs:
        groups.setdefault(r["usr"], []).append(r)
    return PN.decide(groups, kw.pop("blocked", BLOCKED), **kw)


class InsertionTests(unittest.TestCase):
    def test_shapes(self):
        cases = [("u32", " n", "u32 n"), ("s32*", " n", "s32* n"), ("s32 *", "n", "s32 *n"), ("const char *", "n", "const char *n"),
                 ("BtlUnit**", " n", "BtlUnit** n"), ("void (*)(int)", "n", "void (*n)(int)"), ("void (**)(void)", "n", "void (**n)(void)"),
                 ("u8 [4]", " n", "u8 n[4]"), ("struct Foo", " n", "struct Foo n"), ("char * const", " n", "char * const n")]
        for text, ins, want in cases:
            start, end, add = PN.insertion(text, "n")
            self.assertEqual(text[:start] + add + text[end:], want, text)
        self.assertIsNone(PN.insertion("int (", "n"))
        self.assertIsNone(PN.insertion("", "n"))

    def test_function_call_shape_is_not_understood(self):
        self.assertIsNone(PN.insertion("T (U)", "n"))


class TypeAndNameTests(unittest.TestCase):
    def test_type_match(self):
        a = param(canon="unsigned int")
        self.assertEqual(PN.type_match(a, param(canon="unsigned int")), "exact")
        self.assertEqual(PN.type_match(a, param(canon="unsigned short", size=2)), "compatible")
        self.assertEqual(PN.type_match(param(canon="void *", kind="ptr"), param(canon="struct Foo *", kind="ptr")), "compatible")
        self.assertEqual(PN.type_match(a, param(canon="float", kind="float")), "mismatch")
        self.assertEqual(PN.type_match(a, param(canon="void *", kind="ptr")), "mismatch")
        self.assertEqual(PN.type_match(param(canon="struct A", kind="rec"), param(canon="struct B", kind="rec")), "mismatch")

    def test_is_real(self):
        for bad in ("", "param_1", "arg0", "a0", "unk1", "Vec", "MODE_A", "int", "u32"):
            self.assertFalse(PN.is_real(bad, BLOCKED), bad)
        for good in ("work", "count", "a", "pcId", "arg"):
            self.assertTrue(PN.is_real(good, BLOCKED), good)


class DecisionTests(unittest.TestCase):
    def test_the_definition_wins_and_the_class_is_full(self):
        rows = decide([rec("f", [param(), param("param_2")], file="include/f.h"),
                       rec("f", [param("count"), param("table")], is_def=True, file="src/f.c"),
                       rec("f", [param("n"), param("t")], file="src/g.c")])
        got = {(r["file"], r["pos"]): (r["status"], r["new"], r["source"]) for r in rows}
        self.assertEqual(got[("include/f.h", 0)], ("copy", "count", "definition"))
        self.assertEqual(got[("include/f.h", 1)], ("copy", "table", "definition"))
        self.assertEqual({r["cls"] for r in rows}, {"copy-from-declaration"})
        self.assertEqual(len(rows), 2)                      # g.c has real names, nothing to do; the definition is never a target

    def test_declarations_that_disagree_conflict_without_a_definition(self):
        rows = decide([rec("f", [param()], file="a.h"), rec("f", [param("x")], file="b.h"), rec("f", [param("y")], file="c.h")])
        self.assertEqual([(r["status"], r["cands"]) for r in rows], [("conflict", ["x", "y"])])
        self.assertEqual(rows[0]["cls"], "none-named-elsewhere")

    def test_same_name_in_two_declarations_is_not_a_conflict(self):
        rows = decide([rec("f", [param()], file="a.h"), rec("f", [param("x")], file="b.h"), rec("f", [param("x")], file="c.h")])
        self.assertEqual([(r["status"], r["new"], r["source"]) for r in rows], [("copy", "x", "declaration")])

    def test_partly_named(self):
        rows = decide([rec("f", [param(), param("arg1")], file="a.h"), rec("f", [param("x"), param()], file="b.h")])
        mine = [r for r in rows if r["file"] == "a.h"]
        self.assertEqual([(r["pos"], r["status"]) for r in mine], [(0, "copy"), (1, "none")])
        self.assertEqual({r["cls"] for r in mine}, {"partly-named-elsewhere"})

    def test_none_named_elsewhere(self):
        rows = decide([rec("f", [param()], file="a.h"), rec("f", [param()], file="b.h")])
        self.assertEqual({(r["status"], r["cls"]) for r in rows}, {("none", "none-named-elsewhere")})

    def test_other_arity_and_k_and_r_do_not_count(self):
        rows = decide([rec("f", [param()], file="a.h"), rec("f", [param("x"), param("y")], file="b.h"),
                       rec("f", [], file="c.h", noproto=True)])
        self.assertEqual([r["status"] for r in rows], ["none"])

    def test_type_mismatch_is_refused_and_strict_types_keeps_only_exact(self):
        a = rec("f", [param(canon="void *", kind="ptr")], file="a.h")
        b = rec("f", [param("x", canon="float", kind="float")], file="b.h")
        self.assertEqual([r["status"] for r in decide([a, b])], ["none"])
        c = rec("f", [param("w", canon="struct Foo *", kind="ptr")], file="c.h")
        self.assertEqual([(r["status"], r["types"]) for r in decide([a, c])], [("copy", "compatible")])
        self.assertEqual([r["status"] for r in decide([a, c], strict_types=True)], ["none"])

    def test_blocked_names_are_never_copied(self):
        rows = decide([rec("f", [param()], file="a.h"), rec("f", [param("Vec")], file="b.h", is_def=True)])
        self.assertEqual([r["status"] for r in rows], ["blocked"])
        rows = decide([rec("f", [param()], file="a.h"), rec("f", [param("f")], file="b.h", is_def=True)])
        self.assertEqual([r["status"] for r in rows], ["blocked"])        # the function's own name

    def test_a_name_is_used_once_per_list(self):
        rows = decide([rec("f", [param("x"), param()], file="a.h"), rec("f", [param("p"), param("x")], file="b.h", is_def=True)])
        # position 1 would copy `x`, which position 0 keeps (it is real): refused, position 0 is not a target
        self.assertEqual([(r["pos"], r["status"]) for r in rows], [(1, "duplicate")])

    def test_sdk_named_unnamed_parameters_and_vendor_files_are_left_alone(self):
        rows = decide([rec("RwFooBar", [param()], file="a.h"), rec("RwFooBar", [param("x")], file="b.h", is_def=True)])
        self.assertEqual(rows, [])
        rows = decide([rec("RwFooBar", [param("param_1")], file="a.h"), rec("RwFooBar", [param("x")], file="b.h", is_def=True)])
        self.assertEqual([r["new"] for r in rows], ["x"])                  # a placeholder name in an SDK-named prototype does count
        rows = decide([rec("f", [param()], file="include/rw/x.h"), rec("f", [param("x")], file="b.h", is_def=True)])
        self.assertEqual(rows, [])                                          # a vendor header is a source, never a target
        rows = decide([rec("f", [param()], file="a.h"), rec("f", [param("x")], file="include/rw/x.h")])
        self.assertEqual([r["new"] for r in rows], ["x"])

    def test_static_functions_of_two_units_are_two_functions(self):
        rows = decide([rec("f", [param()], file="a.c", usr="c:a.c@F@f"), rec("f", [param("x")], file="b.c", usr="c:b.c@F@f")])
        self.assertEqual([(r["file"], r["status"]) for r in rows], [("a.c", "none")])    # b.c's name belongs to another function

    def test_definition_placeholders_are_not_targets(self):
        rows = decide([rec("f", [param("param_1")], is_def=True), rec("f", [param("x")], file="b.h")])
        self.assertEqual(rows, [])

    def test_disagreements(self):
        groups = {"u": [rec("f", [param("month")], file="a.h"), rec("f", [param("majorNo")], is_def=True, file="a.c"),
                        rec("f", [param("arg0")], file="b.h")],
                  "v": [rec("g", [param("x")], file="a.h"), rec("g", [param("x")], file="a.c")],
                  "w": [rec("h", [param("x")], file="a.h"), rec("h", [param("x"), param("y")], file="a.c")]}
        self.assertEqual(PN.disagreements(groups, BLOCKED), [("f", 0, ["majorNo", "month"])])


class EditProofTests(unittest.TestCase):
    def test_names_moved_only(self):
        old = "int f(u32, s32 param_2);\n"
        self.assertTrue(PN.only_names_moved(old, "int f(u32 count, s32 index);\n"))
        self.assertTrue(PN.only_names_moved(old, "int f(u32, s32 index);\n"))
        self.assertFalse(PN.only_names_moved(old, "int f(u32, u32 param_2);\n"))                 # a type moved
        self.assertFalse(PN.only_names_moved(old, "int f(u32, s32 param_2) ;\n int g;\n"))      # something was added
        self.assertFalse(PN.only_names_moved("int f(u32 work);\n", "int f(u32 item);\n"))       # a real name was replaced
        self.assertFalse(PN.only_names_moved(old, "int f(u32 1, s32 param_2);\n"))               # not an identifier

    def test_apply_file_is_exact_and_refuses_overlaps(self):
        text = "int f(u32, s32 param_2);"
        a = text.index("u32") + 3
        b = text.index("param_2")
        out = PN.apply_file(text, [(a, a, " count", None), (b, b + 7, "index", None)])
        self.assertEqual(out, "int f(u32 count, s32 index);")
        with self.assertRaises(ValueError):
            PN.apply_file(text, [(a, a + 2, "x", None), (a + 1, a + 3, "y", None)])


@unittest.skipUnless(HAVE_CLANG, "python clang bindings (libclang 18) not installed")
class TreeTests(unittest.TestCase):
    """A synthetic tree: header declarations with placeholders, a definition with names, a block-scope extern."""

    HEADER = ("typedef unsigned int u32;\ntypedef unsigned short u16;\ntypedef struct Work Work;\n"
              "int f(u32, void *);\nint g(int param_1, Work *);\nvoid h(u32 mode, void (*)(int));\nint k(u32[4]);\n")
    SOURCE = ('#include "t.h"\nint f(u32 count, void *table) { return count; }\n'
              "int g(int value, Work *work) { return value; }\n"
              "void h(u32 mode, void (*cb)(int)) { cb(mode); }\n"
              "int k(u32 items[4]) { return items[0]; }\n"
              "int user(void) { extern int g(int, Work *); return g(1, 0); }\n")

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        root = Path(self.tmp.name)
        (root / "include").mkdir()
        (root / "src").mkdir()
        (root / "include" / "t.h").write_bytes(self.HEADER.replace("\n", "\r\n").encode())
        (root / "src" / "a.c").write_bytes(self.SOURCE.encode())
        self.root = root
        self.old = (PN.REPO, PN.R.REPO)
        PN.REPO = root

    def tearDown(self):
        PN.REPO = self.old[0]
        self.tmp.cleanup()

    def groups(self):
        res, err = PN.collect_unit((str(self.root / "src" / "a.c"), False))
        self.assertEqual(err, "")
        groups = {}
        for r in res["recs"]:
            groups.setdefault(r["usr"], {}).setdefault((r["file"], r["off"]), r)
        return {u: list(d.values()) for u, d in groups.items()}, PN.C_KEYWORDS | PN.TYPE_WORDS | set(res["typedefs"])

    def test_collect_sees_definitions_declarations_and_block_scope_externs(self):
        groups, _blocked = self.groups()
        g = groups["c:@F@g"]
        self.assertEqual(sorted(r["is_def"] for r in g), [False, False, True])      # header, block-scope extern, definition
        self.assertEqual({r["file"] for r in g}, {"include/t.h", "src/a.c"})
        self.assertTrue(all(r["editable"] for r in g))

    def test_decide_and_apply(self):
        groups, blocked = self.groups()
        rows = PN.decide(groups, blocked)
        got = {(r["fn"], r["file"], r["pos"]): (r["old"], r["new"], r["cls"]) for r in rows}
        self.assertEqual(got[("f", "include/t.h", 0)], ("", "count", "copy-from-declaration"))
        self.assertEqual(got[("f", "include/t.h", 1)], ("", "table", "copy-from-declaration"))
        self.assertEqual(got[("g", "include/t.h", 0)], ("param_1", "value", "copy-from-declaration"))
        self.assertEqual(got[("g", "include/t.h", 1)][1], "work")
        self.assertEqual(got[("g", "src/a.c", 0)][1], "value")                # the block-scope extern of `user`
        self.assertEqual(got[("h", "include/t.h", 1)][1], "cb")
        self.assertEqual(got[("k", "include/t.h", 0)][1], "items")
        edits, skipped = PN.build_edits(rows)
        self.assertEqual(skipped, [])
        wrote, names, refused = PN.write_edits(edits, dry_run=False)
        self.assertEqual(refused, [])
        header = (self.root / "include" / "t.h").read_bytes()
        self.assertIn(b"int f(u32 count, void *table);\r\n", header)
        self.assertIn(b"int g(int value, Work *work);\r\n", header)
        self.assertIn(b"void h(u32 mode, void (*cb)(int));\r\n", header)
        self.assertIn(b"int k(u32 items[4]);\r\n", header)
        self.assertEqual(header.count(b"\r\n"), header.count(b"\n"))            # the line endings stayed
        src = (self.root / "src" / "a.c").read_bytes().decode()
        self.assertIn("extern int g(int value, Work *work);", src)
        self.assertEqual(wrote, 2)
        # a second collection finds nothing to copy: the lint is clean
        groups, blocked = self.groups()
        self.assertEqual([r for r in PN.decide(groups, blocked) if r["status"] == "copy"], [])
        self.assertEqual(PN.disagreements(groups, blocked), [])


class ViewTests(unittest.TestCase):
    """A retail view (config/retail_view_allowlist.txt) is matched by its text: naming its parameters rewrites the line."""

    EVIDENCE = "true: (s16, u16): the callee stores it with `sh $a1,0($v1)` (0x16d948); retail: the caller passes `addiu $a1,$zero,3` (0x100000)"
    CRLF = chr(13) + chr(10)

    def test_rewrite(self):
        crlf = self.CRLF
        with tempfile.TemporaryDirectory() as t:
            root = Path(t)
            (root / "src").mkdir()
            old_src = crlf.join(["extern void datSet(s16, s16);", "void user(void)", "{", "    datSet(1, 2);", "}", ""])
            new_src = old_src.replace("(s16, s16)", "(s16 pcId, s16 counter)")
            (root / "src" / "a.c").write_bytes(old_src.encode())
            views = root / "views.txt"
            views.write_bytes(crlf.join(["# header", "datSet | src/a.c | void datSet(s16, s16); | " + self.EVIDENCE, ""]).encode())
            row = {"fn": "datSet", "line": 1, "file": "src/a.c"}
            pending = PN.pending_views({"src/a.c": [(0, 0, "", row)]}, views, root)
            self.assertEqual(pending, [(2, "datSet", "src/a.c", 1)])
            self.assertEqual(PN.pending_views({"src/a.c": [(0, 0, "", {"fn": "other", "line": 1})]}, views, root), [])
            # the file gets its names (what apply does), then the line follows
            (root / "src" / "a.c").write_bytes(new_src.encode())
            self.assertEqual(PN.rewrite_views(pending, views, root), 1)
            text = views.read_bytes().decode()
            self.assertIn("datSet | src/a.c | extern void datSet(s16 pcId, s16 counter); | " + self.EVIDENCE, text)
            self.assertEqual(text.count(crlf), text.count(chr(10)))
            import proto_conflicts as PC
            e = PC.read_views(views)[0]
            self.assertIsNone(e["error"])
            self.assertEqual(PC.canon(PC.declaration_text("src/a.c", 1, root)), PC.canon(e["view"]))
            self.assertEqual(PN.rewrite_views([], views, root), 0)


if __name__ == "__main__":
    unittest.main()
