#!/usr/bin/env python3
"""tools/provisional.py: the registry line, the ledger row and the source tag of a provisional name, the gate's checks on
synthetic registries, tag insertion / removal that keeps line endings, and the promotion path on a scratch repo."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import provisional as P  # noqa: E402

WHY = "reads the task name string and registers the update callback"
UNSURE = "the second callback may be a destroy hook, not an update"
MISSING = "a retail trace of the task running this callback"
EVIDENCE = "provisional: %s; unsure: %s; missing: %s" % (WHY, UNSURE, MISSING)
TAG = "// Provisional name: " + UNSURE


def fixture(extra_lines=""):
    """One provisional name, `fooUpdate` at 0x100000, with its tag, plus an ordinary one."""
    existing = {"fooUpdate": ("00100000", "provisional", EVIDENCE),
                "barInit": ("00100100", "inferred", "inferred: clears the work area before the first frame")}
    found = {"fooUpdate": (0x100000, "inferred", "", "func"), "barInit": (0x100100, "inferred", "", "func")}
    ledger = {"fooUpdate": ("00100000", "provisional", "medium", "names-apply5")}
    owned = {0x100000: [{"file": "src/a.c", "line": 1, "text": UNSURE, "addr": 0x100000, "raw": TAG}]}
    return existing, found, ledger, owned, []


class FormatTests(unittest.TestCase):
    def test_evidence_round_trip(self):
        text = P.format_evidence(WHY, UNSURE, MISSING)
        self.assertEqual(text, EVIDENCE)
        self.assertEqual(P.parse_evidence(text), {"why": WHY, "unsure": UNSURE, "missing": MISSING})

    def test_a_part_that_would_break_the_parse_is_refused(self):
        with self.assertRaises(ValueError):
            P.format_evidence("it fits; unsure: really", UNSURE, MISSING)
        with self.assertRaises(ValueError):
            P.format_evidence(WHY, "a; missing: b", MISSING)

    def test_not_the_shape_is_none(self):
        self.assertIsNone(P.parse_evidence("inferred: draws the cursor quad"))
        self.assertIsNone(P.parse_evidence("provisional: reads a string"))
        self.assertIsNone(P.parse_evidence("provisional: a; unsure: b"))

    def test_weak_parts(self):
        self.assertTrue(P.weak_text(""))
        self.assertTrue(P.weak_text("short"))
        self.assertTrue(P.weak_text("forwards to FUN_00100000"))
        self.assertTrue(P.weak_text("no function-level reason recorded"))
        self.assertFalse(P.weak_text(WHY))
        self.assertEqual(P.part_problems({"why": WHY, "unsure": UNSURE, "missing": MISSING}), [])
        self.assertEqual(len(P.part_problems({"why": WHY, "unsure": "?", "missing": "tbd"})), 2)

    def test_the_three_lines(self):
        self.assertEqual(P.registry_line("fooUpdate", "00100000", WHY, UNSURE, MISSING), "fooUpdate 00100000 provisional " + EVIDENCE)
        self.assertEqual(P.ledger_line("fooUpdate", 0x100000, "names-apply5"), "fooUpdate 00100000 provisional medium names-apply5")
        self.assertEqual(P.format_tag("  the  second   callback "), "// Provisional name: the second callback")


class TagScanTests(unittest.TestCase):
    def test_a_tag_directly_above_a_marker_is_owned_by_it(self):
        lines = ["int x;", TAG, "// FUN_00100000", "void fooUpdate(void)", "{", "}"]
        tags = P.scan_tags(lines)
        self.assertEqual(len(tags), 1)
        self.assertEqual((tags[0]["addr"], tags[0]["text"], tags[0]["line"]), (0x100000, UNSURE, 2))

    def test_the_marker_may_carry_nonmatching_and_a_doc_comment_may_sit_above_the_tag(self):
        lines = ["/* explains the function", " * over two lines */", TAG, "// FUN_00100000 NONMATCHING", "void f(void)", "{", "}"]
        self.assertEqual(P.scan_tags(lines)[0]["addr"], 0x100000)

    def test_a_tag_directly_below_a_marker_is_misplaced(self):
        tags = P.scan_tags(["// FUN_00100000", TAG, "void f(void)", "{", "}"])
        self.assertEqual([(t["addr"], t["line"]) for t in tags], [(None, 2)])

    def test_a_full_line_comment_next_to_no_marker_is_a_declaration_tag_not_a_function_tag(self):
        # inside a body, after a function, above a blank line or another comment: the enumerator convention, never a function tag
        for lines in (["// FUN_00100000", "void f(void)", "{", "    " + TAG, "}"],
                      ["// FUN_00100000", "void f(void)", "{", "}", TAG],
                      [TAG, "", "// FUN_00100000", "void f(void)", "{", "}"],
                      [TAG, "/* note */", "// FUN_00100000", "void f(void)", "{", "}"]):
            self.assertEqual(P.scan_tags(lines), [], lines)
            self.assertEqual(len(P.scan_decl_tags(lines)), 1, lines)

    def test_a_mistyped_tag_is_found_and_malformed(self):
        for bad in ("// provisional name: x is unsure", "//Provisional name: x is unsure", "// Provisional name:x is unsure",
                    "// Provisional name:  ", "/* Provisional name: x is unsure */"):
            tags = P.scan_tags([bad, "// FUN_00100000", "void f(void)", "{", "}"])
            self.assertEqual(len(tags), 1, bad)
            self.assertIsNone(tags[0]["text"], bad)

    def test_a_comment_that_merely_says_provisional_is_not_a_tag(self):
        self.assertEqual(P.scan_tags(["// a provisional reading of the callback", "// FUN_00100000", "void f(void)", "{", "}"]), [])

    def test_collect_tags_over_a_tree(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            (root / "include").mkdir()
            (root / "src" / "a.c").write_bytes(("%s\r\n// FUN_00100000\r\nvoid fooUpdate(void)\r\n{\r\n}\r\n" % TAG).encode("latin-1"))
            (root / "src" / "b.c").write_text("// FUN_00100100\n%s\nvoid late(void)\n{\n}\n" % TAG)
            owned, stray = P.collect_tags(root)
            self.assertEqual(list(owned), [0x100000])
            self.assertEqual(owned[0x100000][0]["file"], "src/a.c")
            self.assertEqual([(t["file"], t["line"]) for t in stray], [("src/b.c", 2)])


class EnumTagCompatTests(unittest.TestCase):
    """The enums lanes (enums-6) mark MEDIUM enumerators and constants with the same words: `Provisional name: <what is unsure>` starting a
    trailing comment. Those need no registry line and the function checks never see them."""

    HEADER = [
        "enum GsTransitionPos {",
        '    GS_TRANSITION_POS_EASE_COSINE = 3  /* Provisional name: cosine curve on the reflected start: "ease" is a guess. end - (start - end) */',
        "};",
        '#define MDL_FLAG_KEEP_EFFECT_COLOR (1 << 7) // Provisional name: the bit is one branch in mdlDraw: "keep" may be the inverse. 0x80.',
        "    MDL_RMD_CHUNK_MATANIM_CHANNEL1 = 0xf0f00081,  /* Provisional name: see CHANNEL0. channel 1 */",
    ]

    def test_enumerator_tags_are_declaration_tags_and_are_counted(self):
        tags = P.scan_decl_tags(self.HEADER)
        self.assertEqual([n for n, _t in tags], [2, 4, 5])
        self.assertTrue(tags[0][1].startswith("cosine curve on the reflected start"))
        self.assertEqual(P.scan_tags(self.HEADER), [])

    def test_the_gate_ignores_them_in_headers_and_in_c_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            (root / "include").mkdir()
            (root / "include" / "ids.h").write_text("\n".join(self.HEADER) + "\n")
            (root / "src" / "e.c").write_text("enum { A = 1, /* Provisional name: a guess */ B = 2 };\n// FUN_00100000\nvoid f(void)\n{\n}\n")
            owned, stray = P.collect_tags(root)
            self.assertEqual((owned, stray), ({}, []))
            decl = P.collect_decl_tags(root)
            self.assertEqual(sorted((f, n) for f, n, _t in decl), [("include/ids.h", 2), ("include/ids.h", 4), ("include/ids.h", 5), ("src/e.c", 1)])
            # no provisional registry line: nothing to complain about
            existing, found = {"f": ("00100000", "inferred", "inferred: does the thing")}, {"f": (0x100000, "inferred", "", "func")}
            self.assertEqual(P.check(existing, found, {}, owned, stray), [])

    def test_a_function_tag_and_an_enumerator_tag_can_share_a_file(self):
        lines = self.HEADER + [TAG, "// FUN_00100000", "void fooUpdate(void)", "{", "}"]
        self.assertEqual([t["addr"] for t in P.scan_tags(lines)], [0x100000])
        self.assertEqual(len(P.scan_decl_tags(lines)), 3)          # the function's own tag is not an enumerator tag


class SetTagTests(unittest.TestCase):
    TEXT = "int x;\n// FUN_00100000\nvoid fooUpdate(void)\n{\n}\n"

    def test_insert_above_the_marker_and_remove_again(self):
        new, changed = P.set_tag(self.TEXT, 0x100000, UNSURE)
        self.assertTrue(changed)
        self.assertEqual(new, "int x;\n%s\n// FUN_00100000\nvoid fooUpdate(void)\n{\n}\n" % TAG)
        back, changed = P.set_tag(new, 0x100000, None)
        self.assertTrue(changed)
        self.assertEqual(back, self.TEXT)

    def test_replace_changes_the_text_and_is_idempotent(self):
        once, _ = P.set_tag(self.TEXT, 0x100000, UNSURE)
        twice, changed = P.set_tag(once, 0x100000, UNSURE)
        self.assertFalse(changed)
        self.assertEqual(once, twice)
        other, changed = P.set_tag(once, 0x100000, "a different doubt")
        self.assertTrue(changed)
        self.assertIn("// Provisional name: a different doubt\n// FUN_00100000\n", other)
        self.assertEqual(other.count("Provisional name"), 1)

    def test_crlf_files_keep_their_line_endings(self):
        text = self.TEXT.replace("\n", "\r\n")
        new, _ = P.set_tag(text, 0x100000, UNSURE)
        self.assertEqual(new.count("\r\n"), new.count("\n"))
        self.assertIn("%s\r\n// FUN_00100000\r\nvoid" % TAG, new)
        self.assertEqual(P.set_tag(new, 0x100000, None)[0], text)

    def test_the_marker_must_be_there_exactly_once(self):
        with self.assertRaises(ValueError):
            P.set_tag("void f(void)\n{\n}\n", 0x100000, UNSURE)
        with self.assertRaises(ValueError):
            P.set_tag(self.TEXT + self.TEXT, 0x100000, UNSURE)

    def test_removing_a_tag_that_is_not_there_changes_nothing(self):
        self.assertEqual(P.set_tag(self.TEXT, 0x100000, None), (self.TEXT, False))

    def test_the_marker_stays_immediately_above_the_definition(self):
        # AGENTS.md: a marker is immediately above its definition with no intervening comment; the tag goes above the marker
        text = "/* Returns the count. */\n// FUN_00100000\nint f(void)\n{\n}\n"
        new, _ = P.set_tag(text, 0x100000, UNSURE)
        self.assertEqual(new, "/* Returns the count. */\n%s\n// FUN_00100000\nint f(void)\n{\n}\n" % TAG)
        self.assertEqual(P.scan_tags(new.splitlines())[0]["addr"], 0x100000)


class LedgerTests(unittest.TestCase):
    def test_last_row_wins_and_comments_are_skipped(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "name_reviewed.txt"
            path.write_text("# header\nfooUpdate 00100000 provisional medium names-apply5\nfooUpdate 00100000 right high review9\n")
            ledger = P.read_ledger(path)
            self.assertEqual(ledger["fooUpdate"], ("00100000", "right", "high", "review9"))

    def test_append_keeps_the_files_line_endings(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "name_reviewed.txt"
            path.write_bytes(b"# h\r\na 00100000 right high x")
            P.append_ledger(["b 00100010 provisional medium y"], path)
            self.assertEqual(path.read_bytes(), b"# h\r\na 00100000 right high x\r\nb 00100010 provisional medium y\r\n")


class CheckTests(unittest.TestCase):
    def problems(self, existing, found, ledger, owned, stray):
        return P.check(existing, found, ledger, owned, stray)

    def test_a_consistent_provisional_name_passes(self):
        self.assertEqual(self.problems(*fixture()), [])

    def test_no_provisional_names_means_nothing_to_check(self):
        existing, found, ledger, owned, stray = fixture()
        existing["fooUpdate"] = ("00100000", "inferred", "inferred: registers the update callback of the task")
        owned, ledger = {}, {}
        self.assertEqual(self.problems(existing, found, ledger, owned, stray), [])

    def test_registry_line_without_a_tag(self):
        existing, found, ledger, _owned, stray = fixture()
        out = self.problems(existing, found, ledger, {}, stray)
        self.assertEqual([n for n, _m in out], ["fooUpdate"])
        self.assertIn("no `// Provisional name: <unsure>` tag on the line directly above", out[0][1])

    def test_tag_without_a_provisional_registry_line(self):
        existing, found, ledger, owned, stray = fixture()
        existing["fooUpdate"] = ("00100000", "inferred", "inferred: registers the update callback of the task")
        ledger = {}
        out = self.problems(existing, found, ledger, owned, stray)
        self.assertEqual(len(out), 1)
        self.assertEqual(out[0][0], "fooUpdate")
        self.assertIn("registry class is inferred", out[0][1])

    def test_a_tag_whose_text_differs_from_the_registry(self):
        existing, found, ledger, owned, stray = fixture()
        owned[0x100000][0]["text"] = "something else entirely"
        out = self.problems(existing, found, ledger, owned, stray)
        self.assertEqual(len(out), 1)
        self.assertIn("differs from the registry's `unsure:`", out[0][1])

    def test_whitespace_differences_between_tag_and_registry_are_fine(self):
        existing, found, ledger, owned, stray = fixture()
        owned[0x100000][0]["text"] = UNSURE.replace(" ", "  ")
        self.assertEqual(self.problems(existing, found, ledger, owned, stray), [])

    def test_malformed_and_duplicate_tags(self):
        existing, found, ledger, owned, stray = fixture()
        owned[0x100000][0]["text"] = None
        self.assertIn("malformed tag", self.problems(existing, found, ledger, owned, stray)[0][1])
        existing, found, ledger, owned, stray = fixture()
        owned[0x100000].append(dict(owned[0x100000][0], line=9))
        self.assertIn("2 provisional tags", self.problems(existing, found, ledger, owned, stray)[0][1])

    def test_a_tag_below_its_marker_is_reported(self):
        existing, found, ledger, owned, _ = fixture()
        out = self.problems(existing, found, ledger, owned, [{"file": "src/a.c", "line": 3, "raw": TAG, "text": UNSURE, "addr": None}])
        self.assertEqual(len(out), 1)
        self.assertIn("src/a.c:3", out[0][1])
        self.assertIn("BELOW", out[0][1])

    def test_ledger_row_missing_or_wrong(self):
        existing, found, _ledger, owned, stray = fixture()
        self.assertIn("name_reviewed.txt row", self.problems(existing, found, {}, owned, stray)[0][1])
        for row, text in ((("00100000", "right", "high", "x"), "a provisional name needs"),
                          (("00100000", "provisional", "high", "x"), "a provisional name needs"),
                          (("00100000", "provisional", "medium", ""), "no lane"),
                          (("00100004", "provisional", "medium", "x"), "ledger address")):
            out = self.problems(existing, found, {"fooUpdate": row}, owned, stray)
            self.assertEqual(len(out), 1, row)
            self.assertIn(text, out[0][1])

    def test_a_ledger_provisional_row_for_a_name_that_is_not_provisional(self):
        existing, found, ledger, owned, stray = fixture()
        ledger["barInit"] = ("00100100", "provisional", "medium", "x")
        out = self.problems(existing, found, ledger, owned, stray)
        self.assertEqual([n for n, _m in out], ["barInit"])
        self.assertIn("registry class is inferred", out[0][1])
        # a row for a name that left the tree is history, not an error
        ledger = {"fooUpdate": ledger["fooUpdate"], "oldName": ("00100200", "provisional", "medium", "x")}
        self.assertEqual(self.problems(existing, found, ledger, owned, stray), [])

    def test_bad_registry_evidence(self):
        existing, found, ledger, owned, stray = fixture()
        existing["fooUpdate"] = ("00100000", "provisional", "provisional: reads a string")
        out = self.problems(existing, found, ledger, owned, stray)
        self.assertTrue(any("registry evidence is not" in m for _n, m in out))
        existing["fooUpdate"] = ("00100000", "provisional", "provisional: %s; unsure: ?; missing: %s" % (WHY, MISSING))
        out = self.problems(existing, found, ledger, owned, stray)
        self.assertTrue(any("`unsure:` is not a statement" in m for _n, m in out))

    def test_functions_only(self):
        existing, found, ledger, owned, stray = fixture()
        found["fooUpdate"] = (0x100000, "inferred", "", "data")
        self.assertIn("function names only", self.problems(existing, found, ledger, owned, stray)[0][1])

    def test_a_provisional_line_for_a_name_no_longer_in_the_tree(self):
        existing, found, ledger, owned, stray = fixture()
        del found["fooUpdate"]
        owned = {}
        self.assertIn("not in the tree", self.problems(existing, found, ledger, owned, stray)[0][1])


class PromoteTests(unittest.TestCase):
    """The promotion path on a scratch repo: registry class change, tag removal and a `right high` ledger row, all or nothing."""

    def make(self, tmp):
        root = Path(tmp)
        (root / "config").mkdir()
        (root / "src").mkdir()
        (root / "config" / "name_sources.txt").write_text(
            "# header\nbarInit 00100100 inferred inferred: clears the work area before the first frame\n"
            "fooUpdate 00100000 provisional %s\n" % EVIDENCE)
        (root / "config" / "name_reviewed.txt").write_text("# header\nfooUpdate 00100000 provisional medium names-apply5\n")
        (root / "src" / "a.c").write_text("%s\n// FUN_00100000\nvoid fooUpdate(void)\n{\n}\n" % TAG)
        return root

    def test_promote_to_inferred(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            changed = P.promote("fooUpdate", "inferred", "inferred: the update callback of the task named by the retail string", "review7", root)
            self.assertEqual(len(changed), 3)
            reg = (root / "config" / "name_sources.txt").read_text()
            self.assertIn("fooUpdate 00100000 inferred inferred: the update callback of the task named by the retail string\n", reg)
            self.assertNotIn("provisional ", reg.split("# header")[1])
            self.assertEqual((root / "src" / "a.c").read_text(), "// FUN_00100000\nvoid fooUpdate(void)\n{\n}\n")
            ledger = P.read_ledger(root / "config" / "name_reviewed.txt")
            self.assertEqual(ledger["fooUpdate"], ("00100000", "right", "high", "review7"))

    def test_promote_dry_run_writes_nothing(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            before = {p: p.read_bytes() for p in root.rglob("*") if p.is_file()}
            P.promote("fooUpdate", "inferred", "inferred: the update callback of the task named by the retail string", "review7", root, dry_run=True)
            self.assertEqual(before, {p: p.read_bytes() for p in root.rglob("*") if p.is_file()})

    def test_promotion_refusals(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            for args in (("barInit", "sdk", "vendor symbol", "x"),                       # not provisional
                         ("fooUpdate", "provisional", "x", "x"),                           # to the same class
                         ("fooUpdate", "bogus", "x", "x"),                                 # not a class
                         ("fooUpdate", "inferred", "inferred: forwards to FUN_00100000", "x"),   # not a reason
                         ("fooUpdate", "inferred", "inferred: the real reason is here", " "),    # no lane
                         ("noSuchName", "inferred", "inferred: the real reason is here", "x")):
                with self.assertRaises(ValueError, msg=args):
                    P.promote(*args, root=root)
            self.assertIn("provisional", (root / "config" / "name_sources.txt").read_text())


class TreeTests(unittest.TestCase):
    def test_the_committed_tree_has_no_provisional_tag_or_line_without_its_partners(self):
        import name_audit as NA
        existing, _order = NA.read_sources()
        owned, stray = P.collect_tags()
        ledger = P.read_ledger()
        prov = {n for n, v in existing.items() if v[1] == P.CLASS}
        # every tag has a provisional line, every provisional line has a tag and a ledger row
        self.assertEqual(stray, [])
        tagged_addrs = set(owned)
        prov_addrs = {int(existing[n][0], 16) for n in prov}
        self.assertEqual(tagged_addrs, prov_addrs)
        for n in prov:
            self.assertEqual(ledger.get(n, ("", "", "", ""))[1:3], (P.VERDICT, P.CONFIDENCE), n)


if __name__ == "__main__":
    unittest.main()
