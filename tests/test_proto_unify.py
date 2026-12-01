"""tools/proto_unify.py: the line-stable file model, the unification of one function, and the roll-back when any check fails.

The compiler is not needed: the compile, object-comparison, lint and header checks are replaced by stubs, on a throw-away repository
with one header, a definition and a caller that carries its own (disagreeing) declaration.
"""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "tools"))
import proto_unify as PU  # noqa: E402
import pu_edit as UN  # noqa: E402
import pu_scope as S  # noqa: E402
import pu_types as T  # noqa: E402

CRLF = "\r\n"
HEADER = "#ifndef A_H\n#define A_H\n\n#endif\n"
DEFINITION = "// FUN_00100000\nunsigned int f(unsigned short value)\n{\n    return value;\n}\n"
CALLER = '#include "Utils.h"\n\nextern int f(int);\n\nint g(int q)\n{\n    return f(q);\n}\n'


def conflict():
    """the analysis record of f: the definition (src/a.c:2) and the caller's local declaration (src/b.c:3)"""
    uint = ("unsigned int", ("unsigned short",), False)
    sint = ("int", ("int",), False)
    return {
        "ref": uint,
        "has_def": True,
        "rows": [
            {"file": "src/a.c", "line": 2, "kind": "def", "name": "f", "sig": uint, "block": False, "knr": False},
            {"file": "src/b.c", "line": 3, "kind": "decl", "name": "f", "sig": sint, "block": False, "knr": False},
        ],
        "bad": [{"file": "src/b.c", "line": 3, "kind": "decl", "name": "f", "sig": sint, "block": False, "knr": False}],
    }


class Repo(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / "include").mkdir()
        (self.root / "src").mkdir()
        self.files = {
            "include/a.h": HEADER,
            "src/a.c": DEFINITION,
            "src/b.c": CALLER.replace("\n", CRLF),       # one file with CRLF endings, the others LF
        }
        for rel, text in self.files.items():
            (self.root / rel).write_bytes(text.encode("latin-1"))
        UN._files.clear()
        self.addCleanup(UN._files.clear)
        patches = [
            mock.patch.object(S, "REPO", self.root),
            mock.patch.object(PU, "REPO", self.root),
            mock.patch.object(S, "unit_files", lambda rel: [rel]),
            mock.patch.object(T, "visible_names", lambda header, unit: ({"u8"}, set())),
            mock.patch.object(PU, "units_to_check", lambda files, deffile: sorted({f for f in files if f.endswith(".c")} | {deffile})),
            mock.patch.object(PU, "_CS", {"f": conflict()}),
            mock.patch.object(PU, "_AMAP", {"f": "f"}),
            mock.patch.object(PU, "compile_unit", lambda rel: (rel, 0, [])),
            mock.patch.object(PU, "object_diff", lambda rel: []),
            mock.patch.object(PU, "lint", lambda units: []),
            mock.patch.object(PU, "header_errors", lambda header, unit: []),
            mock.patch.object(PU, "units_mentioning", lambda names: []),
        ]
        for p in patches:
            p.start()
            self.addCleanup(p.stop)

    def disk(self):
        return {rel: (self.root / rel).read_bytes().decode("latin-1") for rel in self.files}

    def attempt(self):
        c = conflict()
        return PU.attempt("f", c, [r for r in c["rows"] if r["kind"] == "def"], {})


class FileModelTests(Repo):
    def test_a_deleted_line_and_an_insertion_keep_the_original_numbers_and_the_line_endings(self):
        f = UN.File("src/b.c")
        self.assertEqual(f.eol, CRLF)
        f.kill(2, 2)                          # `extern int f(int);` (original line 3)
        f.after[0].append('#include "a.h"')   # after the first line
        f.dirty = True
        self.assertEqual(f.lines[2], "extern int f(int);")
        f.save()
        text = (self.root / "src/b.c").read_bytes().decode("latin-1")
        self.assertEqual(text, '#include "Utils.h"\r\n#include "a.h"\r\n\r\n\r\nint g(int q)\r\n{\r\n    return f(q);\r\n}\r\n')

    def test_snapshot_and_restore_undo_edits_in_memory_and_on_disk(self):
        f = UN.F("src/b.c")
        snap = PU.snapshot_all()
        f.kill(2, 2)
        f.dirty = True
        f.save()
        self.assertNotIn("extern int f", self.disk()["src/b.c"])
        PU.restore_all(snap)
        self.assertEqual(self.disk(), self.files)
        self.assertEqual(f.dead, set())


class AttemptTests(Repo):
    def test_a_clean_unification_keeps_the_header_prototype_and_drops_the_local_declaration(self):
        ok, message, names = self.attempt()
        self.assertTrue(ok, message)
        self.assertEqual(names, ["f"])
        disk = self.disk()
        self.assertIn("unsigned int f(unsigned short value);", disk["include/a.h"])
        self.assertNotIn("extern int f(int);", disk["src/b.c"])
        self.assertIn('#include "a.h"', disk["src/b.c"])
        self.assertIn(CRLF, disk["src/b.c"])               # the caller's endings survive
        self.assertEqual(disk["src/a.c"], DEFINITION)       # the definition is not touched

    def test_a_listed_retail_view_is_left_alone(self):
        c = conflict()
        c["rows"][1]["view"] = True
        c["bad"] = []
        ok, message, _names = PU.attempt("f", c, [r for r in c["rows"] if r["kind"] == "def"], {})
        self.assertTrue(ok, message)
        self.assertEqual((self.root / "src/b.c").read_bytes().decode("latin-1"), self.files["src/b.c"])    # its `extern int f(int);` stays

    def test_a_byte_change_rolls_every_file_back(self):
        with mock.patch.object(PU, "object_diff", lambda rel: ["g"] if rel == "src/b.c" else []):
            ok, message, names = self.attempt()
        self.assertFalse(ok)
        self.assertIn("bytes changed in g", message)
        self.assertEqual(names, [])
        self.assertEqual(self.disk(), self.files)

    def test_after_a_roll_back_the_same_attempt_can_succeed(self):
        with mock.patch.object(PU, "object_diff", lambda rel: ["g"]):
            self.assertFalse(self.attempt()[0])
        ok, message, _names = self.attempt()
        self.assertTrue(ok, message)
        self.assertNotIn("extern int f(int);", self.disk()["src/b.c"])

    def test_a_compile_error_rolls_back(self):
        with mock.patch.object(PU, "compile_unit", lambda rel: (rel, 1, ["# Error: illegal implicit conversion"])):
            ok, message, _names = self.attempt()
        self.assertFalse(ok)
        self.assertIn("illegal implicit conversion", message)
        self.assertEqual(self.disk(), self.files)

    def test_a_lint_failure_rolls_back(self):
        with mock.patch.object(PU, "lint", lambda units: ["GATE: src/b.c: 1 call(s) with no prototype"]):
            ok, message, _names = self.attempt()
        self.assertFalse(ok)
        self.assertIn("no prototype", message)
        self.assertEqual(self.disk(), self.files)

    def test_a_header_that_does_not_compile_alone_rolls_back(self):
        with mock.patch.object(PU, "header_errors", lambda header, unit: ["# Error: unknown type"]):
            ok, message, _names = self.attempt()
        self.assertFalse(ok)
        self.assertIn("included alone", message)
        self.assertEqual(self.disk(), self.files)

    def test_force_skips_only_the_object_comparison(self):
        c = conflict()
        with mock.patch.object(PU, "object_diff", lambda rel: ["g"]):
            ok, message, _names = PU.attempt("f", c, [r for r in c["rows"] if r["kind"] == "def"], {"force": True})
        self.assertTrue(ok, message)


class VariantTests(unittest.TestCase):
    def test_a_definition_retype_variant_is_taken_from_the_disagreeing_declaration(self):
        lines = {("src/b.c", 3): "extern int f(int a, short b);", ("src/a.c", 2): "unsigned int f(unsigned short value, int other)"}
        fake = mock.Mock()
        fake.lines = ["", "", "extern int f(int a, short b);"]
        with mock.patch.object(UN, "F", lambda rel: mock.Mock(lines=["", "", lines[(rel, 3)]] if rel == "src/b.c" else ["", lines[(rel, 2)]])):
            decl = {"file": "src/b.c", "line": 3, "kind": "decl", "name": "f", "block": False, "sig": ("int", ("int", "short"), False)}
            definition = {"file": "src/a.c", "line": 2, "kind": "def", "name": "f", "block": False, "sig": ("unsigned int", ("unsigned short", "int"), False)}
            c = {"ref": definition["sig"], "bad": [decl], "rows": [definition, decl]}
            variants = PU.all_variants(c, definition)
        self.assertIn({"ret": "int"}, variants)
        self.assertIn({"ptypes": {0: "int", 1: "short"}, "ret": "int"}, variants)


class MarkerTests(unittest.TestCase):
    def test_a_marker_comment_is_never_a_rename_target(self):
        self.assertTrue(UN.MARKER.match("// FUN_0024DC90"))
        self.assertTrue(UN.MARKER.match("  // FUN_001E6D50 NONMATCHING"))
        self.assertFalse(UN.MARKER.match("func_0024dc90(x);  // FUN_0024dc90"))
        self.assertFalse(UN.MARKER.match("// calls FUN_0024dc90"))

    def test_rename_leaves_the_marker_line_and_renames_the_code(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        (root / "src").mkdir()
        (root / "src/b.c").write_bytes("\n".join(["// FUN_00100000", "int g(int q)", "{", "    return FUN_00100000(q);", "}", ""]).encode())
        UN._files.clear()
        self.addCleanup(UN._files.clear)
        with mock.patch.object(S, "REPO", root), mock.patch.object(S, "unit_files", lambda rel: [rel]):
            n = UN.rename_in_unit("src/b.c", {"FUN_00100000"}, "func_00100000")
            UN.F("src/b.c").save()
        self.assertEqual(n, 1)
        text = (root / "src/b.c").read_text()
        self.assertTrue(text.startswith("// FUN_00100000\n"))
        self.assertIn("return func_00100000(q);", text)


class MarkerAttemptTests(Repo):
    def test_an_attempt_that_would_change_a_marker_is_rolled_back(self):
        c = conflict()
        original = UN.process

        def bad_process(name, conflict_, args):
            notes = original(name, conflict_, args)
            f = UN.F("src/a.c")
            f.lines[0] = "// FUN_00100001"           # a rename that reached the marker
            f.dirty = True
            return notes

        with mock.patch.object(UN, "process", bad_process):
            ok, message, _names = PU.attempt("f", c, [r for r in c["rows"] if r["kind"] == "def"], {})
        self.assertFalse(ok)
        self.assertIn("marker", message)
        self.assertEqual(self.disk(), self.files)

    def test_a_header_edit_compiles_every_unit_that_mentions_the_function_not_only_its_includers(self):
        (self.root / "src/c.c").write_bytes("\n".join(['#include "a.h"', "int h(int z)", "{", "    return f(z);", "}", ""]).encode())
        seen = []
        with mock.patch.object(PU, "units_mentioning", lambda names: seen.append(sorted(names)) or ["src/c.c"]), \
                mock.patch.object(PU, "object_diff", lambda rel: ["h"] if rel == "src/c.c" else []):
            ok, message, _names = self.attempt()
        self.assertEqual(len(seen), 1)
        self.assertIn("f", seen[0])
        self.assertFalse(ok)
        self.assertIn("src/c.c", message)
        self.assertEqual(self.disk(), self.files)


class ArgumentTests(unittest.TestCase):
    def test_names_written_with_crlf_are_names(self):
        args, names, variants, owner = PU.parse_apply_args(["func_0010a2e0\r", "datGetHp\r\n", "--owner", "src/Battle, src/Event\r", "--variants", "\r"])
        self.assertEqual(names, ["func_0010a2e0", "datGetHp"])
        self.assertEqual(owner, ["src/Battle", "src/Event"])
        self.assertTrue(variants)
        self.assertEqual(args, {})

    def test_measure_and_force_allow_a_header_retype(self):
        self.assertEqual(PU.parse_apply_args(["--measure"])[0], {"measure": True, "allow_retype": True})
        self.assertEqual(PU.parse_apply_args(["--force"])[0], {"force": True, "allow_retype": True})


class BothModesTests(unittest.TestCase):
    def test_a_unit_that_fails_only_in_the_link_compile_fails_and_says_so(self):
        bad = [sys.executable, "-c", "import sys; sys.stdout.write('Error: link only'); sys.exit(3)"]

        def command(rel, out, link=False):
            return bad if link else [sys.executable, "-c", "open(%r, 'wb').write(b'x')" % str(out)]

        with mock.patch.object(PU.OS, "command", command), tempfile.TemporaryDirectory() as tmp, mock.patch.object(PU.OS, "D", Path(tmp)):
            rel, code, lines = PU.compile_unit("src/x.c")
        self.assertEqual(code, 3)
        self.assertTrue(any("link compile" in x for x in lines))
        self.assertTrue(any("link only" in x for x in lines))

    def test_a_byte_change_in_the_link_compile_alone_is_reported(self):
        sigs = {False: {"src/x.c": {"funcs": {"f": "a"}, "other": "o"}}, True: {"src/x.c": {"funcs": {"f": "a"}, "other": "o"}}}
        now = {False: {"funcs": {"f": "a"}, "other": "o"}, True: {"funcs": {"f": "CHANGED"}, "other": "o"}}
        seen = []

        def fake_sig(path):
            link = "link" in Path(path).parts
            seen.append(link)
            return now[link]

        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(PU.OS, "D", Path(tmp)):
            for sub in ("", "link"):
                d = Path(tmp) / sub
                d.mkdir(exist_ok=True)
                (d / "src_x.c.o").write_bytes(b"x")
            with mock.patch.object(PU, "base_sigs", lambda link=False: sigs[link]), mock.patch.object(PU.OS, "sig", fake_sig):
                self.assertEqual(PU.object_diff("src/x.c"), ["link:f"])
        self.assertEqual(sorted(seen), [False, True])


class FailureTests(Repo):
    def test_an_exception_in_the_editor_rolls_everything_back_and_is_reported(self):
        c = conflict()
        original = UN.process

        def broken(name, conflict_, args):
            original(name, conflict_, args)          # the edits are made in memory (and a new file is read) ...
            UN.F("src/a.c").lines[1] = "unsigned int f(void)"
            UN.F("src/a.c").dirty = True
            raise ValueError("substring not found")   # ... then the editor fails

        with mock.patch.object(UN, "process", broken):
            ok, message, names = PU.attempt("f", c, [r for r in c["rows"] if r["kind"] == "def"], {})
        self.assertFalse(ok)
        self.assertIn("internal error", message)
        self.assertIn("ValueError", message)
        self.assertEqual(names, [])
        self.assertEqual(self.disk(), self.files)
        self.assertEqual(UN.F("src/a.c").lines[1], "unsigned int f(unsigned short value)")

    def test_a_failed_variant_leaves_the_definition_as_it_was(self):
        c = conflict()
        d = [r for r in c["rows"] if r["kind"] == "def"]
        with mock.patch.object(PU, "object_diff", lambda rel: ["g"]):
            ok, _message, _names = PU.attempt("f", c, d, {"ret": "int"})
        self.assertFalse(ok)
        self.assertEqual(self.disk(), self.files)
        self.assertEqual(UN.F("src/a.c").lines[1], "unsigned int f(unsigned short value)")

    def test_a_prototype_without_a_parameter_list_is_a_plan_failure_not_an_exception(self):
        self.assertIsNone(T.proto_type_ids("f;"))
        self.assertIsNone(T.proto_type_ids("unsigned int f"))
        self.assertEqual(T.proto_type_ids("unsigned int f(unsigned short value);"), ([], []))
        c = conflict()
        with mock.patch.object(UN, "def_prototype", lambda row: "unsigned int f;"):
            ok, message, _names = PU.attempt("f", c, [r for r in c["rows"] if r["kind"] == "def"], {})
        self.assertFalse(ok)
        self.assertIn("parameter list", message)
        self.assertEqual(self.disk(), self.files)


class NothingIsIdenticalByDefaultTests(unittest.TestCase):
    """check/apply must never call a unit identical on no evidence: no baseline, a stale baseline, a baseline from a modified tree, a compile
    that wrote nothing, a unit nobody compiled"""

    def setUp(self):
        self.stale = mock.patch.object(PU, "_STALE", set())
        self.stale.start()
        self.addCleanup(self.stale.stop)

    def run_check(self, args, baseline=None, compiled=None, edited=(), includers=None, meta=None, diff=""):
        """cmd_check with the compiler and git replaced; -> (return code, printed text, units compiled)"""
        import io
        from contextlib import redirect_stdout
        compiled = [] if compiled is None else compiled
        baseline = {"src/x.c": {"funcs": {"f": "a"}, "other": "o"}} if baseline is None else baseline
        meta = {"head": "aaaa", "dirty": []} if meta is None else meta

        def fake_compile(rel):
            compiled.append(rel)
            return rel, 0, []

        patches = [
            mock.patch.object(PU, "compile_unit", fake_compile),
            mock.patch.object(PU, "unit_root", lambda rel: rel),
            mock.patch.object(PU, "base_sigs", lambda link=False: baseline),
            mock.patch.object(PU.OS, "meta", lambda: meta),
            mock.patch.object(PU.OS, "head", lambda: "aaaa"),
            mock.patch.object(PU.OS, "edited_files", lambda: list(edited)),
            mock.patch.object(PU.OS, "git", lambda *a: diff),
            mock.patch.object(PU, "includers", lambda header: (includers or {}).get(header, [])),
            mock.patch.object(PU, "object_diff", PU.object_diff),
            mock.patch.object(PU.OS, "sig", lambda path: {"funcs": {"f": "a"}, "other": "o"}),
        ]
        for p in patches:
            p.start()
            self.addCleanup(p.stop)
        out = io.StringIO()
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(PU.OS, "D", Path(tmp)), redirect_stdout(out):
            (Path(tmp) / "link").mkdir()
            for sub in ("", "link"):
                (Path(tmp) / sub / "src_x.c.o").write_bytes(b"x")
                (Path(tmp) / sub / "src_y.c.o").write_bytes(b"x")
            rc = PU.cmd_check(args)
        return rc, out.getvalue(), compiled

    def test_a_unit_with_no_baseline_is_not_identical(self):
        rc, text, _c = self.run_check(["src/y.c"])
        self.assertEqual(rc, 1)
        self.assertIn("NO BASELINE src/y.c", text)
        self.assertNotIn("ALL IDENTICAL", text)

    def test_a_unit_with_a_baseline_and_the_same_object_is_identical(self):
        rc, text, _c = self.run_check(["src/x.c"])
        self.assertEqual(rc, 0)
        self.assertIn("ALL IDENTICAL", text)

    def test_the_units_that_include_an_edited_header_are_compiled_even_when_not_named(self):
        compiled = []
        rc, text, _c = self.run_check(["src/x.c"], compiled=compiled, edited=["include/a.h"], includers={"include/a.h": ["src/y.c", "src/z.c"]},
                                      baseline={"src/x.c": {"funcs": {"f": "a"}, "other": "o"}, "src/y.c": {"funcs": {"f": "a"}, "other": "o"},
                                                "src/z.c": {"funcs": {"f": "a"}, "other": "o"}})
        self.assertEqual(sorted(compiled), ["src/x.c", "src/y.c", "src/z.c"])
        self.assertIn("3 unit(s) to compile (2 from uncommitted edits)", text)

    def test_check_with_nothing_named_checks_what_is_edited(self):
        compiled = []
        rc, text, _c = self.run_check([], compiled=compiled, edited=["src/y.c"], baseline={"src/y.c": {"funcs": {"f": "a"}, "other": "o"}})
        self.assertEqual(compiled, ["src/y.c"])
        self.assertEqual(rc, 0)

    def test_a_baseline_without_provenance_or_from_a_modified_tree_is_refused(self):
        rc, text, compiled = self.run_check(["src/x.c"], meta={})
        self.assertEqual(rc, 0)      # `{}` is a meta with a head of None: nothing known to be wrong, the next two are the refusals
        with mock.patch.object(PU.OS, "meta", lambda: None):
            self.assertIn("no provenance", PU.guard_base()[0])
            self.assertEqual(PU.guard_base(trust=True), [])
        with mock.patch.object(PU.OS, "meta", lambda: {"head": "aaaa", "dirty": ["src/y.c"]}), mock.patch.object(PU.OS, "head", lambda: "aaaa"):
            self.assertIn("modified tree", PU.guard_base()[0])

    def test_a_unit_changed_after_the_baseline_commit_is_judged_only_when_it_still_equals_the_old_baseline(self):
        with mock.patch.object(PU.OS, "meta", lambda: {"head": "aaaa", "dirty": []}), mock.patch.object(PU.OS, "head", lambda: "bbbb"), \
                mock.patch.object(PU.OS, "git", lambda *a: "include/a.h\nsrc/q.c\n"), mock.patch.object(PU, "unit_root", lambda rel: rel), \
                mock.patch.object(PU, "includers", lambda header: ["src/x.c"] if header == "include/a.h" else []):
            self.assertEqual(PU.guard_base(), [])
            self.assertEqual(PU._STALE, {"src/x.c", "src/q.c"})
            sigs = {"src/x.c": {"funcs": {"f": "a"}, "other": "o"}}
            with mock.patch.object(PU, "base_sigs", lambda link=False: sigs), tempfile.TemporaryDirectory() as tmp, mock.patch.object(PU.OS, "D", Path(tmp)):
                (Path(tmp) / "link").mkdir()
                for sub in ("", "link"):
                    (Path(tmp) / sub / "src_x.c.o").write_bytes(b"x")
                with mock.patch.object(PU.OS, "sig", lambda path: {"funcs": {"f": "a"}, "other": "o"}):
                    self.assertEqual(PU.object_diff("src/x.c"), [])                  # still equal to the old baseline: identical
                with mock.patch.object(PU.OS, "sig", lambda path: {"funcs": {"f": "CHANGED"}, "other": "o"}):
                    self.assertEqual(PU.object_diff("src/x.c"), [PU.STALE_BASE])     # differs: the edit or the merged change, not judged

    def test_a_config_allowlist_change_stales_nothing_but_a_flag_table_does(self):
        listing = "config/retail_view_allowlist.txt" + chr(10) + "config/proto_conflicts_baseline.txt" + chr(10)
        with mock.patch.object(PU.OS, "meta", lambda: {"head": "aaaa", "dirty": []}), mock.patch.object(PU.OS, "head", lambda: "bbbb"), \
                mock.patch.object(PU.OS, "git", lambda *a: listing):
            PU.guard_base()
            self.assertEqual(PU._STALE, set())

    def test_a_config_change_makes_every_unit_stale(self):
        with mock.patch.object(PU.OS, "meta", lambda: {"head": "aaaa", "dirty": []}), mock.patch.object(PU.OS, "head", lambda: "bbbb"), \
                mock.patch.object(PU.OS, "git", lambda *a: "config/cflags.txt\n"), mock.patch.object(PU, "base_sigs", lambda link=False: {"src/x.c": {}, "src/y.c": {}}):
            PU.guard_base()
            self.assertEqual(PU._STALE, {"src/x.c", "src/y.c"})

    def test_a_compile_that_returns_zero_and_writes_nothing_fails(self):
        nothing = [sys.executable, "-c", "pass"]
        with mock.patch.object(PU.OS, "command", lambda rel, out, link=False: nothing):
            rel, code, lines = PU.compile_unit("src/x.c")
        self.assertNotEqual(code, 0)
        self.assertTrue(any("wrote no object" in x for x in lines))

    def test_base_refuses_a_modified_tree_unless_forced(self):
        with mock.patch.object(PU.OS, "edited_files", lambda: ["src/a.c", "include/b.h"]):
            with self.assertRaises(SystemExit) as caught:
                PU.OS.build_base()
        self.assertIn("uncommitted changes", str(caught.exception))
        self.assertIn("src/a.c", str(caught.exception))


class ProtoNoDefinitionTests(Repo):
    """a function with no C definition: the prototype typed on the command line is the reference"""

    def setUp(self):
        super().setUp()
        # `ext` has no definition: a caller (src/b.c) declares it its own way, the owner header include/e.h not at all
        self.files["include/e.h"] = HEADER.replace("A_H", "E_H")
        self.files["src/b.c"] = CALLER.replace("extern int f(int);", "extern int ext(int);").replace("return f(q);", "return ext(q);").replace("\n", CRLF)
        for rel in ("include/e.h", "src/b.c"):
            (self.root / rel).write_bytes(self.files[rel].encode("latin-1"))
        UN._files.clear()
        self.rows = [{"file": "src/b.c", "line": 3, "kind": "decl", "name": "ext", "sig": ("int", ("int",), False), "block": False, "units": ["src/b.c"]}]
        self.c = {"ref": ("int", ("int",), False), "has_def": False, "rows": self.rows, "bad": []}
        p = mock.patch.object(PU, "_CS", {"ext": self.c})
        p.start()
        self.addCleanup(p.stop)
        q = mock.patch.object(PU, "_AMAP", {"ext": "ext"})
        q.start()
        self.addCleanup(q.stop)

    def apply(self, proto="void* ext(unsigned char* buffer);", header="include/e.h"):
        args = {"proto_for": {"ext": proto}, "header": header, "allow_retype": True}
        d = [{"name": "ext", "file": "src/b.c", "line": 0, "kind": "proto", "knr": False}]
        return PU.attempt("ext", self.c, d, args)

    def test_the_prototype_goes_into_the_header_and_the_callers_declaration_goes(self):
        ok, message, names = self.apply()
        self.assertTrue(ok, message)
        self.assertEqual(names, ["ext"])
        disk = {rel: (self.root / rel).read_bytes().decode("latin-1") for rel in self.files}
        self.assertIn("void* ext(unsigned char* buffer);", disk["include/e.h"])
        self.assertNotIn("extern int ext(int);", disk["src/b.c"])
        self.assertIn('#include "e.h"', disk["src/b.c"])
        self.assertIn(CRLF, disk["src/b.c"])

    def test_a_declaration_the_owner_header_already_has_is_retyped_not_declared_twice(self):
        self.files["include/e.h"] = "#ifndef E_H\n#define E_H\n\nint ext(int);\n\n#endif\n"
        (self.root / "include/e.h").write_bytes(self.files["include/e.h"].encode("latin-1"))
        UN._files.clear()
        self.rows.append({"file": "include/e.h", "line": 4, "kind": "decl", "name": "ext", "sig": ("int", ("int",), False), "block": False, "units": ["src/b.c"]})
        ok, message, _names = self.apply("unsigned int ext(int value);")
        self.assertTrue(ok, message)
        header = (self.root / "include/e.h").read_text()
        self.assertEqual(header.count("ext("), 1)
        self.assertIn("unsigned int ext(int value);", header)

    def test_a_byte_change_rolls_the_proto_edit_back(self):
        with mock.patch.object(PU, "object_diff", lambda rel: ["g"]):
            ok, message, _names = self.apply()
        self.assertFalse(ok)
        self.assertIn("bytes changed", message)
        self.assertEqual({rel: (self.root / rel).read_bytes().decode("latin-1") for rel in self.files}, self.files)

    def test_a_function_with_a_definition_refuses_a_proto(self):
        c = conflict()
        args = {"proto_for": {"f": "unsigned int f(unsigned short value);"}, "header": "include/a.h", "allow_retype": True}
        ok, message, _names = PU.attempt("f", c, [r for r in c["rows"] if r["kind"] == "def"], args)
        self.assertFalse(ok)
        self.assertIn("no C definition", message)
        self.assertEqual(self.disk(), {k: v for k, v in self.files.items() if k in self.disk()})

    def test_a_proto_needs_a_header_and_a_parameter_list(self):
        d = [{"name": "ext", "file": "src/b.c", "line": 0, "kind": "proto", "knr": False}]
        ok, message, _n = PU.attempt("ext", self.c, d, {"proto_for": {"ext": "void* ext(unsigned char* buffer);"}, "allow_retype": True})
        self.assertFalse(ok)
        self.assertIn("--header", message)
        ok, message, _n = PU.attempt("ext", self.c, d, {"proto_for": {"ext": "ext"}, "header": "include/e.h", "allow_retype": True})
        self.assertFalse(ok)
        self.assertIn("parameter list", message)

    def _with_second_function(self):
        """`ext2` is declared by the same caller too (so one apply has to carry both, as RwStreamOpen/Read/Close do)"""
        b = (self.root / "src/b.c").read_bytes().decode("latin-1").replace("extern int ext(int);", "extern int ext(int);" + CRLF + "extern int ext2(int);")
        (self.root / "src/b.c").write_bytes(b.encode("latin-1"))
        self.files["src/b.c"] = b
        UN._files.clear()
        c2 = {"ref": ("int", ("int",), False), "has_def": False, "bad": [],
              "rows": [{"file": "src/b.c", "line": 4, "kind": "decl", "name": "ext2", "sig": ("int", ("int",), False), "block": False, "units": ["src/b.c"]}]}
        mock.patch.dict(PU._CS, {"ext2": c2}).start()
        self.addCleanup(mock.patch.stopall)
        return c2

    def test_a_second_function_in_the_same_files_takes_its_own_prototype(self):
        self._with_second_function()
        d = [{"name": "ext", "file": "src/b.c", "line": 0, "kind": "proto", "knr": False}]
        args = {"proto_for": {"ext": "void* ext(unsigned char* buffer);", "ext2": "unsigned int ext2(int value);"}, "header": "include/e.h", "allow_retype": True}
        ok, message, names = PU.attempt("ext", self.c, d, args, ["ext2"])
        self.assertTrue(ok, message)
        self.assertEqual(names, ["ext", "ext2"])
        header = (self.root / "include/e.h").read_text()
        self.assertIn("void* ext(unsigned char* buffer);", header)
        self.assertIn("unsigned int ext2(int value);", header)
        self.assertNotIn("extern int ext", (self.root / "src/b.c").read_bytes().decode("latin-1"))

    def test_a_second_function_without_a_prototype_is_refused_and_nothing_changes(self):
        self._with_second_function()
        d = [{"name": "ext", "file": "src/b.c", "line": 0, "kind": "proto", "knr": False}]
        args = {"proto_for": {"ext": "void* ext(unsigned char* buffer);"}, "header": "include/e.h", "allow_retype": True}
        ok, message, _names = PU.attempt("ext", self.c, d, args, ["ext2"])
        self.assertFalse(ok)
        self.assertIn("no definition", message)
        self.assertEqual({rel: (self.root / rel).read_bytes().decode("latin-1") for rel in self.files}, self.files)

    def test_the_command_line_takes_the_prototype_and_allows_the_header_retype(self):
        args, names, variants, owner = PU.parse_apply_args(["--proto", "void* ext(u8* p);", "--proto", "int other(void);", "--header", "include/e.h", "--owner", "src/Event"])
        self.assertEqual(names, [])
        self.assertEqual(args["protos"], ["void* ext(u8* p);", "int other(void);"])
        self.assertTrue(args["allow_retype"])
        self.assertEqual(args["header"], "include/e.h")
        self.assertEqual(owner, ["src/Event"])

    def test_the_given_prototype_is_normalised(self):
        self.assertEqual(UN.given_prototype("extern  void*  ext( u8* p )"), ("void* ext( u8* p );", "ext"))
        self.assertEqual(UN.given_prototype("ext"), (None, None))


if __name__ == "__main__":
    unittest.main()
