#!/usr/bin/env python3
"""tools/rename_fields.py: plan validation, the byte-exact edit from a scan, the provisional registry and tags, and (with libclang) the scan."""

import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import field_scan as FS  # noqa: E402
import provisional as PV  # noqa: E402
import rename_fields as RF  # noqa: E402

try:
    import clang.cindex  # noqa: F401
    HAVE_CLANG = True
except ImportError:
    HAVE_CLANG = False

WHY = "every reader indexes it with the item id and the loader fills it"
UNSURE = "it may count records, not bytes"
MISSING = "the size the loader passes to its allocator"
TAG = "// Provisional name: " + UNSURE

HEADER = ("typedef unsigned int u32;\r\n"
          "typedef struct Pool {\r\n"
          "    u32 head;\r\n"
          "    u32 unk_04;\r\n"
          "} Pool;\r\n"
          "typedef struct Other {\r\n"
          "    u32 unk_04;\r\n"
          "} Other;\r\n")
SOURCE = ("#include \"pool.h\"\n"
          "u32 total(Pool* p, Other* o)\n"
          "{\n"
          "    p->unk_04 = 3;\n"
          "    return p->unk_04 + o->unk_04;\n"
          "}\n")


def provisional(**kw):
    e = {"struct": "Pool", "old": "unk_04", "new": "count", "source": "provisional", "offset": "0x4", "lane": "fields-apply3",
         "why": WHY, "unsure": UNSURE, "missing": MISSING}
    e.update(kw)
    return e


def write_plan(entries):
    handle = tempfile.NamedTemporaryFile("w", suffix=".json", delete=False, encoding="utf-8")
    json.dump(entries, handle)
    handle.close()
    return handle.name


def make_root(tmp):
    root = Path(tmp)
    (root / "include").mkdir()
    (root / "src").mkdir()
    (root / "config").mkdir()
    (root / "include" / "pool.h").write_bytes(HEADER.encode("latin-1"))
    (root / "src" / "a.c").write_bytes(SOURCE.encode("latin-1"))
    return root


def scan_json(root):
    """The scan the libclang pass would give for HEADER / SOURCE, built by hand: {file: [[offset, owner, old, kind]]}."""
    hdr = (root / "include" / "pool.h").read_bytes()
    src = (root / "src" / "a.c").read_bytes()
    hits = {"include/pool.h": [[hdr.index(b"unk_04"), "Pool", "unk_04", "decl"]],
            "src/a.c": []}
    pos = 0
    while True:
        pos = src.find(b"p->unk_04", pos)
        if pos < 0:
            break
        hits["src/a.c"].append([pos + 3, "Pool", "unk_04", "use"])
        pos += 1
    return {"hits": hits, "offsets": {"Pool.unk_04": 4}}


class PlanTests(unittest.TestCase):
    def test_a_high_rename_and_a_provisional_one_load(self):
        plan = RF.load_plan(write_plan([{"struct": "Pool", "old": "head", "new": "first"}, provisional()]))
        self.assertEqual([e["source"] for e in plan], ["inferred", "provisional"])
        e = plan[1]
        self.assertEqual((e["offset"], e["unsure"], e["lane"]), (4, UNSURE, "fields-apply3"))
        self.assertEqual(e["reason"], "provisional: %s; unsure: %s; missing: %s" % (WHY, UNSURE, MISSING))

    def test_bad_plans_are_refused(self):
        for bad in ([{"struct": "Pool", "old": "a", "new": "int"}],
                    [{"struct": "Pool", "old": "a", "new": "a"}],
                    [{"struct": "Pool", "old": "a", "new": "b"}, {"struct": "Pool", "old": "a", "new": "c"}],
                    [{"struct": "Pool", "old": "a", "new": "c"}, {"struct": "Pool", "old": "b", "new": "c"}],
                    [provisional(offset="")], [provisional(offset="zz")], [provisional(lane="")], [provisional(unsure="?")],
                    [provisional(unsure="a */ b is the doubt of this field")],
                    [{"struct": "Pool", "old": "a", "new": "b", "source": "upstream-map"}]):
            with self.assertRaises(RF.FieldError, msg=bad):
                RF.load_plan(write_plan(bad))
        # the same new name in two structs is fine
        RF.load_plan(write_plan([{"struct": "Pool", "old": "a", "new": "c"}, {"struct": "Other", "old": "a", "new": "c"}]))


class CliTests(unittest.TestCase):
    def test_dry_run_with_saved_scan_writes_nothing(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            plan, scan = root / "plan.json", root / "scan.json"
            plan.write_text(json.dumps([provisional()]), encoding="utf-8")
            scan.write_text(json.dumps(scan_json(root)), encoding="utf-8")

            def snapshot():
                return {p: p.read_bytes() for p in root.rglob("*") if p.is_file()}

            before = snapshot()
            with patch.object(RF, "REPO", root):
                self.assertEqual(RF.main([str(plan), "--scan", str(scan), "--dry-run"]), 0)
            self.assertEqual(snapshot(), before)


class EditTests(unittest.TestCase):
    def test_only_the_owner_structs_member_is_renamed_byte_for_byte(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            plan = RF.load_plan(write_plan([{"struct": "Pool", "old": "unk_04", "new": "count"}]))
            files, decls, skipped, counts = RF.apply_hits(plan, scan_json(root), root)
            self.assertEqual(files["include/pool.h"], HEADER.replace("    u32 unk_04;\r\n} Pool;", "    u32 count;\r\n} Pool;").encode("latin-1"))
            self.assertEqual(files["src/a.c"], SOURCE.replace("p->unk_04", "p->count").encode("latin-1"))
            self.assertEqual(decls, {("Pool", "unk_04"): [("include/pool.h", 4)]})
            self.assertEqual((skipped, counts), ([], {("Pool", "unk_04"): [1, 2]}))

    def test_a_hit_that_is_not_the_old_name_aborts(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            plan = RF.load_plan(write_plan([{"struct": "Pool", "old": "unk_04", "new": "count"}]))
            scan = scan_json(root)
            scan["hits"]["src/a.c"][0][0] += 1
            with self.assertRaises(RF.FieldError):
                RF.apply_hits(plan, scan, root)
            # a declaration hit may be skipped on request (a macro argument), a use never
            scan["hits"]["include/pool.h"][0] = [3, "Pool", "unk_04", "decl"]
            scan["hits"]["src/a.c"][0][0] -= 1
            files, decls, skipped, _ = RF.apply_hits(plan, scan, root, allow_decl_mismatch=True)
            self.assertEqual(skipped, [("include/pool.h", "Pool", "unk_04")])
            self.assertNotIn("include/pool.h", files)
            with self.assertRaises(RF.FieldError):
                RF.apply_hits(plan, scan, root)

    def test_an_untouched_unk_field_becomes_pad_or_unused_without_a_registry_line_or_a_tag(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            plan = RF.load_plan(write_plan([{"struct": "Pool", "old": "unk_04", "new": "pad_04"}, {"struct": "Other", "old": "unk_04", "new": "unused0000"},
                                            {"struct": "Pool", "old": "head", "new": "raw_0"}]))
            scan = scan_json(root)
            scan["hits"]["include/pool.h"].append([HEADER.encode("latin-1").index(b"unk_04", HEADER.index("unk_04") + 1), "Other", "unk_04", "decl"])
            files, decls, _skipped, counts = RF.apply_hits(plan, scan, root)
            text = files["include/pool.h"].decode("latin-1")
            self.assertIn("    u32 pad_04;\r\n} Pool;", text)
            self.assertIn("    u32 unused0000;\r\n} Other;", text)
            self.assertEqual(RF.set_tags(text, plan, {k: [ln for _f, ln in v] for k, v in decls.items()}, set()), text)      # no tag
            self.assertEqual(RF.nprov_entries(plan), 0)                                                                    # no registry line: an absent file stays absent
            self.assertEqual(RF.duplicate_members({"include/pool.h": text}, {"Pool", "Other"}), [])

    def test_a_name_that_continues_is_not_the_old_name(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            (root / "src" / "a.c").write_bytes(b"x->unk_04_extra\n")
            plan = RF.load_plan(write_plan([{"struct": "Pool", "old": "unk_04", "new": "count"}]))
            with self.assertRaises(RF.FieldError):
                RF.apply_hits(plan, {"hits": {"src/a.c": [[3, "Pool", "unk_04", "use"]]}}, root)

    def test_the_plan_needs_a_declaration_and_the_compilers_offset(self):
        plan = RF.load_plan(write_plan([provisional()]))
        RF.check_plan_against_scan(plan, {("Pool", "unk_04"): [("include/pool.h", 4)]}, {"Pool.unk_04": 4})
        with self.assertRaises(RF.FieldError):
            RF.check_plan_against_scan(plan, {}, {})
        with self.assertRaises(RF.FieldError) as ctx:
            RF.check_plan_against_scan(plan, {("Pool", "unk_04"): [("include/pool.h", 4)]}, {"Pool.unk_04": 8})
        self.assertIn("plan says offset 0x4, the compiler says 0x8", str(ctx.exception))
        RF.check_plan_against_scan(plan, {("Pool", "unk_04"): [("include/pool.h", 4)]}, {})        # a scan with no offsets: not checked

    def test_set_tags_on_the_declaration_lines_of_this_file(self):
        plan = RF.load_plan(write_plan([provisional(), {"struct": "Other", "old": "unk_04", "new": "size", "source": "inferred"}]))
        text = HEADER.replace("unk_04", "count", 1)
        out = RF.set_tags(text, plan, {("Pool", "unk_04"): [4]}, set())
        self.assertEqual(out.splitlines()[3], "    u32 count; " + TAG)
        self.assertTrue(out.endswith("\r\n") and out.count("\r\n") == out.count("\n"))
        # a rename away from a provisional field strips its tag; an ordinary rename leaves the line alone
        tagged = "struct Other {\n    u32 size; " + TAG + "\n};\n"
        self.assertEqual(RF.set_tags(tagged, plan, {("Other", "unk_04"): [2]}, {("Other", "unk_04")}), "struct Other {\n    u32 size;\n};\n")
        self.assertEqual(RF.set_tags(tagged, plan, {("Other", "unk_04"): [2]}, set()), tagged)

    def test_the_registry_text(self):
        plan = RF.load_plan(write_plan([provisional(), provisional(struct="Zed", offset="0x10", new="count", old="unk_10")]))
        text = RF.registry_text("", plan, set())
        lines = text.splitlines()
        self.assertEqual(lines[:len(RF.HEADER)], RF.HEADER)
        self.assertEqual(lines[len(RF.HEADER):], [
            "Pool 0x4 count provisional provisional: %s; unsure: %s; missing: %s" % (WHY, UNSURE, MISSING),
            "Zed 0x10 count provisional provisional: %s; unsure: %s; missing: %s" % (WHY, UNSURE, MISSING)])
        # a promotion by rename: the old name's line goes, the file keeps its header, its endings and its order
        crlf = text.replace("\n", "\r\n")
        plan2 = RF.load_plan(write_plan([{"struct": "Pool", "old": "count", "new": "recordCount"}]))
        out = RF.registry_text(crlf, plan2, {("Pool", "count")})
        self.assertNotIn("Pool", out)
        self.assertIn("Zed 0x10 count provisional", out)
        self.assertEqual(out.count("\r\n"), out.count("\n"))
        # a provisional field renamed to another provisional name replaces its line
        plan3 = RF.load_plan(write_plan([provisional(old="count", new="recordCount")]))
        again = RF.registry_text(text, plan3, {("Pool", "count")})
        self.assertIn("Pool 0x4 recordCount provisional", again)
        self.assertNotIn("Pool 0x4 count ", again)
        # the entries are sorted by struct, offset
        many = RF.registry_text(text, RF.load_plan(write_plan([provisional(struct="Alpha", old="x", new="y", offset="0x20")])), set())
        self.assertEqual([ln.split()[0] for ln in many.splitlines() if not ln.startswith("#")], ["Alpha", "Pool", "Zed"])

    def test_two_lines_for_one_field_are_refused(self):
        text = "Pool 0x4 count provisional provisional: a statement here; unsure: a statement here; missing: a statement here\n"
        with self.assertRaises(RF.FieldError):
            RF.registry_text(text, RF.load_plan(write_plan([provisional()])), set())

    def test_a_new_name_that_is_already_a_member_is_found(self):
        out = RF.duplicate_members({"include/pool.h": HEADER.replace("unk_04", "head", 1)}, {"Pool"})
        self.assertEqual(out, [("Pool", "head")])
        self.assertEqual(RF.duplicate_members({"include/pool.h": HEADER}, {"Pool"}), [])

    def test_the_tags_and_the_registry_pass_the_gates_check(self):
        """End to end without libclang: apply a provisional plan, then the field check of the gate agrees with what was written."""
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            plan = RF.load_plan(write_plan([provisional()]))
            files, decls, _skipped, _counts = RF.apply_hits(plan, scan_json(root), root)
            texts = {}
            for rel, data in files.items():
                per = {k: [ln for r, ln in v if r == rel] for k, v in decls.items()}
                texts[rel] = RF.set_tags(data.decode("latin-1"), plan, per, set())
            registry = RF.registry_text("", plan, set())
            reg_path = root / "config" / "field_sources.txt"
            reg_path.write_bytes(registry.encode("latin-1"))
            for rel, text in texts.items():
                (root / rel).write_bytes(text.encode("latin-1"))
            entries, errors = PV.read_field_registry(reg_path)
            bodies, macros, lines = PV.collect_field_bodies(root)
            self.assertEqual(PV.check_fields(entries, errors, bodies, macros, lines), [])
            self.assertIn(b"    u32 count; // Provisional name: " + UNSURE.encode() + b"\r\n", (root / "include" / "pool.h").read_bytes())
            # and promoting it undoes both
            PV.promote_field("Pool", "count", "review9", root=root)
            self.assertNotIn(b"Provisional", (root / "include" / "pool.h").read_bytes())
            self.assertEqual(PV.read_field_registry(reg_path)[0], [])


class MacroFieldTests(unittest.TestCase):
    """A member of a #define field list has no declaration hit in the macro body (libclang spells it at the invocation): the text scan finds it."""

    MACRO = ("#define LIST(W) \\\n"
             "    u32 head;                   /* 0x00 */ \\\n"
             "    u32 unk_04;                 /* 0x04 */ \\\n"
             "    W\n"
             "typedef struct A {\n    LIST(u8 a;)\n} A;\n"
             "typedef struct B {\n    LIST(u8 b;)\n} B;\n")

    def root(self, tmp, text=None):
        root = Path(tmp)
        (root / "include").mkdir()
        (root / "include" / "list.h").write_bytes((text or self.MACRO).replace("\n", "\r\n").encode("latin-1"))
        return root

    def plan(self, structs=("A", "B")):
        return RF.load_plan(write_plan([provisional(struct=s) for s in structs]))

    def test_the_member_is_edited_in_the_macro_body_and_tagged_in_block_form(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.root(tmp)
            plan = self.plan()
            files, decls, resolved = RF.macro_declarations(plan, {}, {}, root)
            self.assertEqual(resolved, {("A", "unk_04"), ("B", "unk_04")})
            self.assertEqual(decls, {("A", "unk_04"): [("include/list.h", 3)], ("B", "unk_04"): [("include/list.h", 3)]})
            text = files["include/list.h"].decode("latin-1")
            self.assertIn("    u32 count;                 /* 0x04 */ \\\r\n", text)        # the identifier is shorter by one, the padding is not touched
            tagged = RF.set_tags(text, plan, {k: [ln for _f, ln in v] for k, v in decls.items()}, set())
            self.assertIn("/* 0x04 */ /* Provisional name: %s */ \\\r\n" % UNSURE, tagged)
            self.assertEqual(tagged.count("Provisional name"), 1)                  # one tag for both structs

    def test_every_struct_that_includes_the_list_needs_its_entry(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.root(tmp)
            with self.assertRaises(RF.FieldError) as ctx:
                RF.macro_declarations(self.plan(("A",)), {}, {}, root)
            self.assertIn("which B includes too", str(ctx.exception))

    def test_a_member_with_a_declaration_hit_is_left_to_the_compiler_scan(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.root(tmp)
            plan = self.plan(("A",))
            files, decls, resolved = RF.macro_declarations(plan, {("A", "unk_04"): [("include/list.h", 3)]}, {}, root)
            self.assertEqual((files, resolved), ({}, set()))

    def test_a_struct_without_the_member_is_no_user_of_the_edit(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.root(tmp, self.MACRO.replace("    u32 unk_04;                 /* 0x04 */ \\\n", "    u32 unk_04;                 /* 0x04 */ \\\n")
                             + "typedef struct C {\n    u8 own;\n} C;\n")
            files, decls, resolved = RF.macro_declarations(self.plan(), {}, {}, root)      # C does not include the list: nothing to add for it
            self.assertEqual(sorted(resolved), [("A", "unk_04"), ("B", "unk_04")])


@unittest.skipUnless(HAVE_CLANG, "python clang bindings (libclang 18) not installed")
class ScanTests(unittest.TestCase):
    """The libclang scan on a scratch tree: owner-scoped hits, both arms, offsets of the members."""

    def test_the_scan_finds_the_owners_members_only_and_their_offsets(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            (root / "src" / "a.c").write_bytes((SOURCE + "#ifdef NON_MATCHING\nvoid arm(Pool* p) { p->unk_04 = 9; }\n#endif\n").encode("latin-1"))
            plan = RF.load_plan(write_plan([provisional()]))
            got = RF.scan(plan, root, jobs=1)
            self.assertEqual(got["fail"], [])
            kinds = sorted((f, k) for f, hs in got["hits"].items() for _o, own, _n, k in hs if own == "Pool")
            self.assertEqual(kinds, [("include/pool.h", "decl"), ("src/a.c", "use"), ("src/a.c", "use"), ("src/a.c", "use")])
            self.assertFalse(any(own == "Other" for hs in got["hits"].values() for _o, own, _n, _k in hs))
            self.assertEqual(got["offsets"], {"Pool.unk_04": 4})
            files, decls, _skipped, counts = RF.apply_hits(plan, got, root)
            self.assertEqual(counts[("Pool", "unk_04")], [1, 3])
            self.assertIn(b"o->unk_04", files["src/a.c"])                 # the other struct's member is untouched
            RF.check_plan_against_scan(plan, decls, got["offsets"])

    def test_a_wrong_offset_in_the_plan_is_caught_by_the_compiler(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            plan = RF.load_plan(write_plan([provisional(offset="0x8")]))
            got = RF.scan(plan, root, jobs=1)
            _files, decls, _s, _c = RF.apply_hits(plan, got, root)
            with self.assertRaises(RF.FieldError):
                RF.check_plan_against_scan(plan, decls, got["offsets"])


if __name__ == "__main__":
    unittest.main()
