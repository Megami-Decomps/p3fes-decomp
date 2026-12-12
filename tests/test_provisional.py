#!/usr/bin/env python3
"""tools/provisional.py: the registry line, the ledger row and the source tag of a provisional name, the gate's checks on
synthetic registries, tag insertion / removal that keeps line endings, and the promotion path on a scratch repo."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import field_scan as FS  # noqa: E402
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
    trailing comment. These have a separate registry; the function checks never see them."""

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
            # Function checks alone do not validate the enum registry.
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

    def test_a_data_registry_line_needs_a_data_tag_not_a_function_tag(self):
        existing, found, ledger, owned, stray = fixture()
        found["fooUpdate"] = (0x100000, "inferred", "", "data")
        out = self.problems(existing, found, ledger, owned, stray)         # the function tag above a marker is not a data tag
        self.assertIn("directly above a declaration of the object", out[0][1])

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
        data = P.data_names()
        prov = {n for n, v in existing.items() if v[1] == P.CLASS}
        prov_data = {n for n in prov if n in data}
        # every tag has a provisional line, every provisional line has a tag and a ledger row
        self.assertEqual(stray, [])
        tagged_addrs = set(owned)
        prov_addrs = {int(existing[n][0], 16) for n in prov - prov_data}
        self.assertEqual(tagged_addrs, prov_addrs)
        for n in prov:
            self.assertEqual(ledger.get(n, ("", "", "", ""))[1:3], (P.VERDICT, P.CONFIDENCE), n)
        # data objects: one data tag each; fields: the registry and the trailing tags agree
        data_owned = P.collect_data_tags(P.REPO, data)
        self.assertEqual({n for n in data_owned if n in prov}, prov_data)
        entries, errors = P.read_field_registry()
        bodies, macros, lines = P.collect_field_bodies()
        self.assertEqual(P.check_fields(entries, errors, bodies, macros, lines), [])


# ====================================================================================== data objects (owner decision 12/10, provisional-2)
DUNSURE = "the table may hold the second record layout, not the first"
DEVIDENCE = "provisional: indexed by the item id in three callers; unsure: %s; missing: a retail dump of the table owner" % DUNSURE
DTAG = "// Provisional name: " + DUNSURE


def data_fixture():
    """One provisional data object `gItemRecords` (0x7ce290) with its tag, plus an ordinary one."""
    existing = {"gItemRecords": ("007ce290", "provisional", DEVIDENCE),
                "gPlain": ("007ce2a0", "inferred", "inferred: the plain counter")}
    found = {"gItemRecords": (0x7ce290, "inferred", "", "data"), "gPlain": (0x7ce2a0, "inferred", "", "data")}
    ledger = {"gItemRecords": ("007ce290", "provisional", "medium", "fields-apply3")}
    data_owned = {"gItemRecords": [{"file": "include/item.h", "line": 7, "text": DUNSURE, "raw": DTAG, "names": ["gItemRecords"]}]}
    return existing, found, ledger, {}, [], data_owned


class DataTagTests(unittest.TestCase):
    def test_a_tag_directly_above_a_declaration_of_a_data_name_is_a_data_tag(self):
        lines = ["int x;", DTAG, "extern u32 gItemRecords[256];", "extern u32 gPlain;"]
        tags = P.scan_data_tags(lines, {"gItemRecords", "gPlain"})
        self.assertEqual([(t["line"], t["names"], t["text"]) for t in tags], [(2, ["gItemRecords"], DUNSURE)])

    def test_a_marker_adjacent_tag_is_a_function_tag_not_a_data_tag(self):
        lines = [DTAG, "// FUN_00100000", "void gItemRecords(void)", "{", "}"]
        self.assertEqual(P.scan_data_tags(lines, {"gItemRecords"}), [])
        self.assertEqual(len(P.scan_tags(lines)), 1)

    def test_a_full_line_tag_above_something_else_is_an_enumerator_tag(self):
        lines = [DTAG, "#define FLG_A 3", "extern u32 gItemRecords;"]
        self.assertEqual(P.scan_data_tags(lines, {"gItemRecords"}), [])
        self.assertEqual(len(P.scan_decl_tags(lines)), 1)

    def test_malformed_data_tags_are_found(self):
        tags = P.scan_data_tags(["// provisional name: x", "extern u32 gItemRecords;"], {"gItemRecords"})
        self.assertEqual(len(tags), 1)
        self.assertIsNone(tags[0]["text"])

    def test_the_name_inside_a_comment_on_the_next_line_does_not_count(self):
        self.assertEqual(P.scan_data_tags([DTAG, "/* gItemRecords */ extern u32 other;"], {"gItemRecords"}), [])

    def test_set_decl_tag_insert_replace_remove_and_endings(self):
        text = "extern u32 a;\nextern u32 gItemRecords[256];\nextern u32 b;\n"
        new, changed = P.set_decl_tag(text, 2, DUNSURE)
        self.assertTrue(changed)
        self.assertEqual(new, "extern u32 a;\n%s\nextern u32 gItemRecords[256];\nextern u32 b;\n" % DTAG)
        again, changed = P.set_decl_tag(new, 3, DUNSURE)
        self.assertEqual((again, changed), (new, False))
        other, _ = P.set_decl_tag(new, 3, "a different doubt")
        self.assertEqual(other.count("Provisional name"), 1)
        self.assertIn("// Provisional name: a different doubt\nextern u32 gItemRecords", other)
        self.assertEqual(P.set_decl_tag(new, 3, None)[0], text)
        crlf = text.replace("\n", "\r\n")
        new_crlf, _ = P.set_decl_tag(crlf, 2, DUNSURE)
        self.assertEqual(new_crlf.count("\r\n"), new_crlf.count("\n"))
        self.assertEqual(P.set_decl_tag(new_crlf, 3, None)[0], crlf)
        self.assertEqual(P.set_decl_tag(text, 2, None), (text, False))
        with self.assertRaises(ValueError):
            P.set_decl_tag(text, 9, DUNSURE)

    def test_remove_tag_line_refuses_a_line_that_is_no_tag(self):
        text = "%s\nextern u32 gItemRecords;\n" % DTAG
        self.assertEqual(P.remove_tag_line(text, 1), ("extern u32 gItemRecords;\n", True))
        with self.assertRaises(ValueError):
            P.remove_tag_line(text, 2)

    def test_the_declaration_that_carries_the_tag(self):
        decls = [FS.Decl("g", 3, True, False, False, "src/b.c"), FS.Decl("g", 9, True, False, False, "include/g.h"),
                 FS.Decl("g", 5, False, False, True, "src/a.c"), FS.Decl("g", 1, True, False, False, "src/a.c")]
        self.assertEqual(P.pick_declaration(decls).file, "src/a.c")           # the definition first
        self.assertEqual(P.pick_declaration(decls).line, 5)
        self.assertEqual(P.pick_declaration(decls[:2]).file, "include/g.h")    # else the header
        self.assertEqual((P.pick_declaration(decls[:1] + decls[3:]).file, P.pick_declaration(decls[:1] + decls[3:]).line), ("src/a.c", 1))
        self.assertEqual(P.pick_declaration(decls, "src/b.c").file, "src/b.c")  # a plan's choice
        self.assertIsNone(P.pick_declaration(decls, "src/none.c"))
        self.assertIsNone(P.pick_declaration([]))


class DataCheckTests(unittest.TestCase):
    def problems(self, existing, found, ledger, owned, stray, data_owned):
        return P.check(existing, found, ledger, owned, stray, data_owned)

    def test_a_consistent_provisional_data_object_passes(self):
        self.assertEqual(self.problems(*data_fixture()), [])

    def test_missing_extra_malformed_and_differing_tags(self):
        existing, found, ledger, owned, stray, data_owned = data_fixture()
        out = self.problems(existing, found, ledger, owned, stray, {})
        self.assertIn("directly above a declaration of the object", out[0][1])
        two = {"gItemRecords": data_owned["gItemRecords"] * 2}
        self.assertIn("2 provisional tags for one data object", self.problems(existing, found, ledger, owned, stray, two)[0][1])
        bad = {"gItemRecords": [dict(data_owned["gItemRecords"][0], text=None)]}
        self.assertIn("malformed tag", self.problems(existing, found, ledger, owned, stray, bad)[0][1])
        diff = {"gItemRecords": [dict(data_owned["gItemRecords"][0], text="something else")]}
        self.assertIn("differs from the registry's `unsure:`", self.problems(existing, found, ledger, owned, stray, diff)[0][1])
        ws = {"gItemRecords": [dict(data_owned["gItemRecords"][0], text=DUNSURE.replace(" ", "   "))]}
        self.assertEqual(self.problems(existing, found, ledger, owned, stray, ws), [])

    def test_the_ledger_row_is_needed_like_a_functions(self):
        existing, found, _ledger, owned, stray, data_owned = data_fixture()
        out = self.problems(existing, found, {}, owned, stray, data_owned)
        self.assertEqual(len(out), 1)
        self.assertIn("name_reviewed.txt row", out[0][1])
        out = self.problems(existing, found, {"gItemRecords": ("007ce294", "provisional", "medium", "x")}, owned, stray, data_owned)
        self.assertIn("ledger address", out[0][1])

    def test_a_data_tag_for_a_name_that_is_not_provisional(self):
        existing, found, ledger, owned, stray, data_owned = data_fixture()
        existing["gItemRecords"] = ("007ce290", "inferred", "inferred: the item records the parser fills")
        ledger = {}
        out = self.problems(existing, found, ledger, owned, stray, data_owned)
        self.assertEqual([n for n, _m in out], ["gItemRecords"])
        self.assertIn("registry class is inferred", out[0][1])
        data_owned = {"gPlain": [{"file": "src/a.c", "line": 3, "text": DUNSURE, "raw": DTAG, "names": ["gPlain"]}]}
        out = self.problems(existing, found, ledger, owned, stray, data_owned)
        self.assertTrue(any(n == "gPlain" and "registry class is inferred" in m for n, m in out))

    def test_a_provisional_data_line_for_a_name_without_a_symbol_registration(self):
        existing, found, ledger, owned, stray, data_owned = data_fixture()
        del found["gItemRecords"]
        self.assertIn("type:data", self.problems(existing, found, ledger, owned, stray, {})[0][1])


class DataTreeTests(unittest.TestCase):
    """collect_data_tags / data_declarations / collect_decl_tags on a scratch tree."""

    def make(self, tmp):
        root = Path(tmp)
        for d in ("config", "src", "include"):
            (root / d).mkdir()
        (root / "config" / "symbols_recovered.txt").write_bytes(
            b"gItemRecords = 0x007ce290; // type:data\r\ngPlain = 0x007ce2a0; // type:data\r\nfooUpdate = 0x00100000; // type:func\r\n")
        (root / "config" / "name_sources.txt").write_text("gItemRecords 007ce290 provisional %s\n" % DEVIDENCE)
        (root / "include" / "item.h").write_bytes(("%s\r\nextern u32 gItemRecords[256];\r\nextern u32 gPlain;\r\n" % DTAG).encode("latin-1"))
        (root / "src" / "a.c").write_text("extern u32 gItemRecords[256];\nu32 gPlain;\n/* Provisional name: a guess */\n#define FLG 3\n")
        return root

    def test_names_come_from_the_symbol_registrations(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(P.data_names(self.make(tmp)), {"gItemRecords", "gPlain"})

    def test_collect_data_tags_and_declarations(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            owned = P.collect_data_tags(root)
            self.assertEqual(list(owned), ["gItemRecords"])
            self.assertEqual((owned["gItemRecords"][0]["file"], owned["gItemRecords"][0]["line"], owned["gItemRecords"][0]["text"]),
                             ("include/item.h", 1, DUNSURE))
            decls = P.data_declarations(root, "gItemRecords")
            self.assertEqual(sorted((d.file, d.line, d.extern) for d in decls), [("include/item.h", 2, True), ("src/a.c", 1, True)])
            self.assertEqual(P.pick_declaration(decls).file, "include/item.h")

    def test_the_census_does_not_count_data_tags_or_field_tags_as_enumerator_tags(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            (root / "include" / "s.h").write_text("struct S {\n    u32 a; // Provisional name: a guess\n};\n#define FLG_B 4 // Provisional name: the bit is one branch\n")
            decl = P.collect_decl_tags(root)
            self.assertEqual(sorted((f, n) for f, n, _t in decl), [("include/s.h", 4), ("src/a.c", 3)])

    def test_check_all_on_a_scratch_tree(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            (root / "config" / "name_reviewed.txt").write_text("gItemRecords 007ce290 provisional medium fields-apply3\n")
            existing = {"gItemRecords": ("007ce290", "provisional", DEVIDENCE), "gPlain": ("007ce2a0", "inferred", "inferred: x counter")}
            found = {"gItemRecords": (0x7ce290, "inferred", "", "data"), "gPlain": (0x7ce2a0, "inferred", "", "data")}
            # Formerly ignored, the standalone comment above FLG is now an orphan.
            ledger = P.read_ledger(root / "config" / "name_reviewed.txt")
            self.assertIn("orphan", P.check_all(existing, found, ledger, root)[0][1])
            (root / "src" / "a.c").write_text("extern u32 gItemRecords[256];\nu32 gPlain;\n#define FLG 3\n")
            self.assertEqual(P.check_all(existing, found, ledger, root), [])
            (root / "include" / "item.h").write_text("extern u32 gItemRecords[256];\n")
            out = P.check_all(existing, found, P.read_ledger(root / "config" / "name_reviewed.txt"), root)
            self.assertEqual(len(out), 1)
            self.assertIn("directly above a declaration", out[0][1])


class DataPromoteTests(unittest.TestCase):
    def make(self, tmp):
        root = Path(tmp)
        for d in ("config", "src", "include"):
            (root / d).mkdir()
        (root / "config" / "symbols_recovered.txt").write_text("gItemRecords = 0x007ce290; // type:data\n")
        (root / "config" / "name_sources.txt").write_text("# header\ngItemRecords 007ce290 provisional %s\n" % DEVIDENCE)
        (root / "config" / "name_reviewed.txt").write_text("gItemRecords 007ce290 provisional medium fields-apply3\n")
        (root / "include" / "item.h").write_text("%s\nextern u32 gItemRecords[256];\n" % DTAG)
        return root

    def test_promote_a_data_object(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            changed = P.promote("gItemRecords", "inferred", "inferred: the parser of the item table fills it and 3 readers index it by id", "review8", root)
            self.assertEqual(len(changed), 3)
            self.assertEqual((root / "include" / "item.h").read_text(), "extern u32 gItemRecords[256];\n")
            self.assertIn("gItemRecords 007ce290 inferred inferred: the parser", (root / "config" / "name_sources.txt").read_text())
            self.assertEqual(P.read_ledger(root / "config" / "name_reviewed.txt")["gItemRecords"], ("007ce290", "right", "high", "review8"))

    def test_a_data_object_with_two_tags_is_not_promoted(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            (root / "src" / "a.c").write_text("%s\nextern u32 gItemRecords[256];\n" % DTAG)
            with self.assertRaises(ValueError):
                P.promote("gItemRecords", "inferred", "inferred: the parser of the item table fills it and 3 readers index it", "x", root)


# ====================================================================================== struct fields
FWHY = "every reader indexes it with the item id and the loader fills it"
FUNSURE = "it may count records, not bytes"
FMISSING = "the size the loader passes to its allocator"
FEVIDENCE = "provisional: %s; unsure: %s; missing: %s" % (FWHY, FUNSURE, FMISSING)
FTAG = "// Provisional name: " + FUNSURE


def entry(struct, offset, name, evidence=FEVIDENCE, cls="provisional", lineno=1):
    return P.FieldLine(struct, offset, name, cls, evidence, lineno)


def scan_files(files):
    """{relative path: text} -> the (bodies, macros, lines) check_fields takes."""
    bodies, lines = [], {}
    for rel, text in files.items():
        bodies += FS.scan_text(text, rel)
        lines[rel] = FS.split_plain(text)
    macros = {}
    for b in bodies:
        if b.kind == "macro":
            macros.setdefault(b.tag, b)
    return bodies, macros, lines


GOOD = ("typedef struct Pool {\n"
        "    u32 head;\n"
        "    u32 count; %s\n"
        "} Pool;\n" % FTAG)


class FieldRegistryTests(unittest.TestCase):
    def test_the_line_round_trips(self):
        line = P.field_registry_line("Pool", 0x4, "count", FWHY, FUNSURE, FMISSING)
        self.assertEqual(line, "Pool 0x4 count provisional " + FEVIDENCE)
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "field_sources.txt"
            path.write_text("# header\n\n%s\nBad line\nPool 0xzz x provisional y\n" % line)
            entries, errors = P.read_field_registry(path)
            self.assertEqual([(e.struct, e.offset, e.name, e.cls, e.lineno) for e in entries], [("Pool", 4, "count", "provisional", 3)])
            self.assertEqual([n for n, _m in errors], [4, 5])
            self.assertEqual(P.read_field_registry(Path(tmp) / "none.txt"), ([], []))

    def test_a_part_that_would_break_the_parse_is_refused(self):
        with self.assertRaises(ValueError):
            P.field_registry_line("Pool", 4, "count", FWHY, "it; missing: x", FMISSING)


class FieldTagLineTests(unittest.TestCase):
    def test_a_plain_line_takes_the_trailing_comment(self):
        self.assertEqual(P.set_field_tag_line("    u32 count;\n", FUNSURE), "    u32 count; " + FTAG + "\n")
        self.assertEqual(P.set_field_tag_line("    u32 count;", FUNSURE), "    u32 count; " + FTAG)

    def test_an_existing_comment_stays_and_the_tag_comes_last(self):
        self.assertEqual(P.set_field_tag_line("    u32 count; /* 0x04 */\r\n", FUNSURE), "    u32 count; /* 0x04 */ " + FTAG + "\r\n")
        self.assertEqual(P.set_field_tag_line("    u32 count; // 0x04 the count\n", FUNSURE), "    u32 count; // 0x04 the count " + FTAG + "\n")
        self.assertEqual(FS.tag_of_line(P.set_field_tag_line("    u32 count; // 0x04 the count\n", FUNSURE)), (FUNSURE, None))

    def test_replace_and_remove_keep_the_rest_of_the_line(self):
        tagged = P.set_field_tag_line("    u32 count; // 0x04 the count\n", FUNSURE)
        self.assertEqual(P.set_field_tag_line(tagged, "another doubt entirely"), "    u32 count; // 0x04 the count // Provisional name: another doubt entirely\n")
        self.assertEqual(P.set_field_tag_line(tagged, None), "    u32 count; // 0x04 the count\n")
        self.assertEqual(P.set_field_tag_line("    u32 count;\n", None), "    u32 count;\n")
        self.assertEqual(P.set_field_tag_line(P.set_field_tag_line("    u32 count;\n", FUNSURE), None), "    u32 count;\n")

    def test_a_macro_body_line_takes_the_block_form_before_its_backslash(self):
        line = "    u32 count;                  /* 0x0004 */ \\\n"
        new = P.set_field_tag_line(line, FUNSURE)
        self.assertEqual(new, "    u32 count;                  /* 0x0004 */ /* Provisional name: %s */ \\\n" % FUNSURE)
        self.assertEqual(FS.tag_of_line(new), (FUNSURE, None))
        self.assertEqual(P.set_field_tag_line(new, None), "    u32 count;                  /* 0x0004 */ \\\n")
        self.assertEqual(P.set_field_tag_line(new, "another doubt"), "    u32 count;                  /* 0x0004 */ /* Provisional name: another doubt */ \\\n")
        with self.assertRaises(ValueError):
            P.set_field_tag_line(line, "a */ b")


class FieldCheckTests(unittest.TestCase):
    def check(self, files, entries, errors=()):
        bodies, macros, lines = scan_files(files)
        return P.check_fields(entries, list(errors), bodies, macros, lines)

    def test_a_registered_field_with_its_tag_passes(self):
        self.assertEqual(self.check({"include/pool.h": GOOD}, [entry("Pool", 4, "count")]), [])

    def test_no_provisional_fields_and_no_tags_is_fine(self):
        self.assertEqual(self.check({"include/pool.h": GOOD.replace(" " + FTAG, "")}, []), [])

    def test_registry_line_without_a_tag(self):
        out = self.check({"include/pool.h": GOOD.replace(" " + FTAG, "")}, [entry("Pool", 4, "count")])
        self.assertEqual([n for n, _m in out], ["Pool.count"])
        self.assertIn("include/pool.h:3: no `// Provisional name: <unsure>` comment on the declaration", out[0][1])

    def test_tag_without_a_registry_line(self):
        out = self.check({"include/pool.h": GOOD}, [])
        self.assertEqual(len(out), 1)
        self.assertEqual(out[0][0], "Pool.count")
        self.assertIn("no `provisional` line for Pool.count", out[0][1])

    def test_a_tag_whose_text_differs_or_is_malformed(self):
        out = self.check({"include/pool.h": GOOD.replace(FUNSURE, "something else")}, [entry("Pool", 4, "count")])
        self.assertIn("differs from the registry's `unsure:`", out[0][1])
        out = self.check({"include/pool.h": GOOD.replace("Provisional name", "provisional name")}, [entry("Pool", 4, "count")])
        self.assertTrue(any("malformed tag" in m for _n, m in out))
        ws = GOOD.replace(FUNSURE, FUNSURE.replace(" ", "   "))
        self.assertEqual(self.check({"include/pool.h": ws}, [entry("Pool", 4, "count")]), [])

    def test_every_copy_of_a_struct_carries_the_tag(self):
        files = {"include/pool.h": GOOD, "src/a.c": GOOD.replace(" " + FTAG, "")}
        out = self.check(files, [entry("Pool", 4, "count")])
        self.assertEqual(len(out), 1)
        self.assertIn("src/a.c:3: no `// Provisional name:", out[0][1])
        files["src/a.c"] = GOOD
        self.assertEqual(self.check(files, [entry("Pool", 4, "count")]), [])

    def test_a_copy_without_the_member_is_reported(self):
        files = {"include/pool.h": GOOD, "src/a.c": "typedef struct Pool {\n    u32 head;\n    u32 unk_04;\n} Pool;\n"}
        out = self.check(files, [entry("Pool", 4, "count")])
        self.assertEqual(len(out), 1)
        self.assertIn("src/a.c:1 has no member `count`", out[0][1])

    def test_resolved_unknowns_are_ordinary_members_for_the_gate(self):
        # `pad_XXXX` (a layout gap) and `unusedXXXX` (part of a whole-struct copy nothing reads) are plain names: no tag, no registry line
        text = ("typedef struct Pool {\n    u32 head;\n    u32 pad_0004;\n    u8 pad_0008[4];\n    u32 unused000c;\n    u32 count; %s\n} Pool;\n" % FTAG)
        self.assertEqual(self.check({"include/pool.h": text}, [entry("Pool", 0x10, "count")]), [])
        out = self.check({"include/pool.h": text.replace("    u32 unused000c;\n", "    u32 unused000c; " + FTAG + "\n")}, [entry("Pool", 0x10, "count")])
        self.assertEqual([n for n, _m in out], ["Pool.unused000c"])          # a tag on one needs its registry line like any field

    def test_a_struct_that_is_not_defined(self):
        out = self.check({"include/pool.h": GOOD}, [entry("Pool", 4, "count"), entry("Missing", 0, "x")])
        self.assertEqual([n for n, _m in out], ["Missing.x"])
        self.assertIn("struct Missing is not defined", out[0][1])

    def test_a_field_of_an_anonymous_union_belongs_to_the_struct(self):
        text = "struct Pool {\n    union {\n        u32 whole;\n        u16 half; %s\n    };\n};\n" % FTAG
        self.assertEqual(self.check({"include/pool.h": text}, [entry("Pool", 0, "half")]), [])

    def test_a_macro_field_carries_one_tag_for_every_struct_that_includes_the_list(self):
        macro = ("#define LIST(W) \\\n    u32 head; \\\n    u32 count;  /* 0x04 */ /* Provisional name: %s */ \\\n    W\n"
                 "struct A {\n    LIST(u8 a;)\n};\nstruct B {\n    LIST(u8 b;)\n    u8 own;\n};\n" % FUNSURE)
        files = {"include/list.h": macro}
        self.assertEqual(self.check(files, [entry("A", 4, "count"), entry("B", 4, "count")]), [])
        out = self.check(files, [entry("A", 4, "count")])
        self.assertEqual([n for n, _m in out], ["B.count"])
        self.assertIn("no `provisional` line for B.count", out[0][1])
        out = self.check({"include/list.h": macro.split("struct A")[0]}, [])
        self.assertIn("which no struct includes", out[0][1])

    def test_registry_problems_are_reported(self):
        files = {"include/pool.h": GOOD}
        out = self.check(files, [entry("Pool", 4, "count"), entry("Pool", 4, "count", lineno=2)])
        self.assertTrue(any("repeats line 1" in m for _n, m in out))
        out = self.check(files, [entry("Pool", 4, "count", cls="inferred")])
        self.assertTrue(any("class 'inferred'" in m for _n, m in out))
        out = self.check(files, [entry("Pool", 4, "count", evidence="provisional: only a why")])
        self.assertTrue(any("registry evidence is not" in m for _n, m in out))
        out = self.check(files, [entry("Pool", 4, "count", evidence="provisional: %s; unsure: ?; missing: %s" % (FWHY, FMISSING))])
        self.assertTrue(any("`unsure:` is not a statement" in m for _n, m in out))
        out = self.check(files, [entry("Pool", 4, "count")], errors=[(7, "not `Struct 0xOFFSET name class evidence`: 'bad'")])
        self.assertEqual([n for n, _m in out], ["config/field_sources.txt:7"])


class FieldPromoteTests(unittest.TestCase):
    def make(self, tmp):
        root = Path(tmp)
        (root / "config").mkdir()
        (root / "include").mkdir()
        (root / "src").mkdir()
        (root / "config" / "field_sources.txt").write_text(
            "# header\n%s\n%s\n" % (P.field_registry_line("Other", 8, "size", FWHY, FUNSURE, FMISSING),
                                    P.field_registry_line("Pool", 4, "count", FWHY, FUNSURE, FMISSING)))
        (root / "include" / "pool.h").write_bytes(GOOD.replace("\n", "\r\n").encode())
        (root / "src" / "a.c").write_text(GOOD)
        (root / "include" / "other.h").write_text("struct Other {\n    u32 a;\n    u32 b;\n    u32 size; %s\n};\n" % FTAG)
        return root

    def test_promote_field_removes_the_line_and_every_tag(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            changed = P.promote_field("Pool", "count", "review9", "the allocator size", root)
            self.assertEqual(len(changed), 4)        # the registry line, two tags, the lane note
            self.assertEqual((root / "include" / "pool.h").read_bytes(), GOOD.replace(" " + FTAG, "").replace("\n", "\r\n").encode())
            self.assertEqual((root / "src" / "a.c").read_text(), GOOD.replace(" " + FTAG, ""))
            reg = (root / "config" / "field_sources.txt").read_text()
            self.assertNotIn("Pool", reg)
            self.assertIn("Other 0x8 size provisional", reg)                       # the other field keeps its line and its tag
            self.assertIn("Provisional name", (root / "include" / "other.h").read_text())
            entries, errors = P.read_field_registry(root / "config" / "field_sources.txt")
            bodies, macros, lines = P.collect_field_bodies(root)
            self.assertEqual(P.check_fields(entries, errors, bodies, macros, lines), [])

    def test_structs_that_share_a_field_list_are_promoted_together(self):
        macro = ("#define LIST(W) \\\n    u32 head; \\\n    u32 count;  /* 0x04 */ /* Provisional name: %s */ \\\n    W\n"
                 "struct A {\n    LIST(u8 a;)\n};\nstruct B {\n    LIST(u8 b;)\n};\n" % FUNSURE)
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "config").mkdir()
            (root / "include").mkdir()
            (root / "config" / "field_sources.txt").write_text("%s\n%s\n" % (P.field_registry_line("A", 4, "count", FWHY, FUNSURE, FMISSING),
                                                                          P.field_registry_line("B", 4, "count", FWHY, FUNSURE, FMISSING)))
            (root / "include" / "list.h").write_text(macro)
            with self.assertRaises(ValueError) as ctx:
                P.promote_field("A", "count", "review9", root=root)
            self.assertIn("promote them together (`A,B`)", str(ctx.exception))
            changed = P.promote_field("A,B", "count", "review9", root=root)
            self.assertEqual(len(changed), 4)                    # two registry lines, the one shared tag, the lane note
            self.assertEqual((root / "config" / "field_sources.txt").read_text(), "")
            self.assertNotIn("Provisional", (root / "include" / "list.h").read_text())

    def test_promote_takes_struct_dot_name_for_a_field(self):
        import contextlib
        import io
        calls = []
        real = P.promote_field
        P.promote_field = lambda *a, **k: calls.append((a, k)) or ["changed"]
        try:
            with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
                self.assertEqual(P.main(["promote", "Pool.count", "--lane", "review9", "--dry-run"]), 0)
                self.assertEqual(P.main(["promote", "A,B.count", "--lane", "review9", "--evidence", "the size", "--dry-run"]), 0)
                self.assertEqual(P.main(["promote", "fooUpdate", "--lane", "review9"]), 2)         # a function needs --to and --evidence
        finally:
            P.promote_field = real
        self.assertEqual([c[0][:3] for c in calls], [("Pool", "count", "review9"), ("A,B", "count", "review9")])

    def test_dry_run_writes_nothing_and_refusals(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            before = {p: p.read_bytes() for p in root.rglob("*") if p.is_file()}
            P.promote_field("Pool", "count", "review9", root=root, dry_run=True)
            self.assertEqual(before, {p: p.read_bytes() for p in root.rglob("*") if p.is_file()})
            for args in (("Pool", "head", "x"), ("Nope", "count", "x"), ("Pool", "count", " ")):
                with self.assertRaises(ValueError, msg=args):
                    P.promote_field(*args, root=root)

    def test_check_all_includes_the_fields(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.make(tmp)
            (root / "config" / "name_sources.txt").write_text("")
            (root / "config" / "name_reviewed.txt").write_text("")
            self.assertEqual(P.check_all({}, {}, {}, root), [])
            (root / "include" / "other.h").write_text("struct Other {\n    u32 a;\n    u32 b;\n    u32 size;\n};\n")
            out = P.check_all({}, {}, {}, root)
            self.assertEqual([n for n, _m in out], ["Other.size"])


if __name__ == "__main__":
    unittest.main()
