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


if __name__ == "__main__":
    unittest.main()
