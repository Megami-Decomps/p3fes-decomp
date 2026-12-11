#!/usr/bin/env python3
"""tools/readability.py: the name shapes, the libclang walker on synthetic units, and the ratchet arithmetic."""

import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import readability as R  # noqa: E402

try:
    import clang.cindex  # noqa: F401
    HAVE_CLANG = True
except ImportError:
    HAVE_CLANG = False


class NameShapeTests(unittest.TestCase):
    def test_placeholder_functions_and_data(self):
        for name in ("FUN_001a2b3c", "func_001a2b3c", "func_001a2b3c_typed", "DAT_007ce290", "D_0083AB30", "iGpffffb668",
                     "gp0xffff946c", "PTR_DAT_006a36a0", "s_evtMenu_0069ea10", "iVar1", "_gp"):
            self.assertTrue(R.is_placeholder(name), name)
        for name in ("btlMainUpdate", "gBtl", "H_Cdvd_Read", "bpRoot001ff350", "kwlnTaskCreate"):
            self.assertFalse(R.is_placeholder(name), name)

    def test_address_suffixed_names(self):
        self.assertTrue(R.is_addr_named("bpRoot001ff350"))
        self.assertTrue(R.is_addr_named("fclCombine003cf160"))
        self.assertTrue(R.is_addr_named("MT_Scene_003b6000"))
        self.assertFalse(R.is_addr_named("FUN_001ff350"))          # a placeholder, counted as one
        self.assertFalse(R.is_addr_named("btlMainUpdate"))
        self.assertFalse(R.is_addr_named("gBtl"))

    def test_placeholder_variables(self):
        for name in ("param_1", "arg0", "var3", "local_10", "iVar12", "uVar2", "pVar1", "auStack_20", "a0", "a3", "tmp1"):
            self.assertTrue(R.PH_VAR.match(name), name)
        for name in ("work", "i", "index", "a", "v0", "unit", "task", "a4x"):
            self.assertFalse(R.PH_VAR.match(name), name)

    def test_field_names(self):
        for name in ("unk_18", "unk", "unk2C", "unkDC", "unknown70", "reserved34", "gap_10", "dummy"):
            self.assertTrue(R.FIELD_UNK.match(name), name)
        for name in ("pad", "pad_0c", "_pad", "padding", "pad3"):
            self.assertTrue(R.FIELD_PAD.match(name), name)
        for name in ("state", "padCount", "unkind", "flags", "unknownState"):
            self.assertFalse(R.FIELD_UNK.match(name) or R.FIELD_PAD.match(name), name)

    def test_placeholder_matches_name_audit_on_the_registry(self):
        import name_audit
        names = set()
        for path in (R.REPO / "config" / "symbols_recovered.txt", R.REPO / "config" / "name_sources.txt"):
            if path.is_file():
                for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
                    first = line.split(None, 1)[0] if line.strip() and not line.startswith("#") else ""
                    if first:
                        names.add(first)
        self.assertTrue(names)
        for name in sorted(names):
            self.assertEqual(R.is_placeholder(name), name_audit.is_placeholder(name), name)

    def test_weak_reason(self):
        self.assertTrue(R.weak_reason(""))
        self.assertTrue(R.weak_reason("inferred: forwards to FUN_001a2b3c"))
        self.assertTrue(R.weak_reason("inferred: no function-level reason recorded (unit witnessed: assert x.c)"))
        self.assertFalse(R.weak_reason("inferred: draws the cursor quad: sets the render states and submits the vertex"))

    def test_vendor_scope(self):
        self.assertTrue(R.is_vendor_src("src/rw/b119/core/batextur.c"))
        self.assertTrue(R.is_vendor_src("src/libc_core.c"))
        self.assertFalse(R.is_vendor_src("src/Battle/btlMain.c"))
        self.assertTrue(R.is_vendor_inc("include/rw/rwplcore.h"))
        self.assertFalse(R.is_vendor_inc("include/Battle/battle.h"))

    def test_domains_and_areas(self):
        self.assertEqual(R.domain_of("src/Battle/btlMain.c"), "battle")
        self.assertEqual(R.domain_of("src/Main/Battle/Panel/bp_root.c"), "battle")
        self.assertEqual(R.domain_of("src/Main/Battle/Data/datCalc.c"), "persona-skill-item-data")
        self.assertEqual(R.domain_of("src/datCalendar.c"), "calendar-social")
        self.assertEqual(R.domain_of("src/Kosaka/Field/k_field.c"), "field-event-script")
        self.assertEqual(R.domain_of("src/Main/OpEd/op_root.c"), "ui-menu")
        self.assertEqual(R.domain_of("src/Camp/h_camp.c"), "ui-menu")
        self.assertEqual(R.domain_of("src/Event/Fcl/fclFacility.c"), "persona-skill-item-data")
        self.assertEqual(R.domain_of("src/uttmx.c"), "engine")
        self.assertEqual(R.area_of("src/Main/Battle/Panel/bp_root.c"), "Main/Battle/Panel")
        self.assertEqual(R.area_of("src/uttmx.c"), "(top)")
        self.assertEqual(R.area_of("include/Battle/battle.h"), "Battle")


SRC = r'''
typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;
struct Work {
    s32 state;
    s32 unk_04;        /* touched below */
    s32 unk_08;        /* never touched */
    u8 pad_0c[4];
    void *payload;
    u32 handle;
};
typedef struct Work Work;
struct Other { s32 x; };
enum Mode { MODE_A = 2, MODE_B = 3 };
#define FLAG_ALPHA 0x20
void FUN_00100000(s32 param_1, Work *w);
extern s32 DAT_00700000;
extern void H_Draw(s32 id, s32 mode);
static const s32 sTable[3] = { 1, 2, 3 }; // 00700010
static const s32 sNoAddress[2] = { 1, 2 };

// FUN_00100010
void func_00100010(s32 param_1, Work *w)
{
    s32 iVar1;
    iVar1 = w->unk_04 + param_1;
    FUN_00100000(iVar1, w);
}

// FUN_00100100
s32 workStep(Work *w, void *p, u32 raw)
{
    /* a comment inside */
    s32 r = 0;
    s32 k = DAT_00700000;
    struct Other *o = (struct Other *)p;
    struct Other *o2 = (struct Other *)raw;
    if (w->state == 3) { r += 1; }
    if (w->state == 4) { r += 2; }
    if (w->state == 5) { r += 3; }
    if (w->state == MODE_A) { r += 4; }
    switch (k) { case 7: r++; break; case 8: r++; break; case 9: r++; break; }
    w->unk_04 |= 0x40;
    w->unk_04 |= 0x80;
    w->unk_04 |= 0x100;
    w->unk_04 |= FLAG_ALPHA;
    H_Draw(10, 1); H_Draw(10, 2); H_Draw(11, 3);
    *(s32 *)((u8 *)w + 0x18) = 1;
    ((u8 *)w)[0x17] = 0;
    r += ((struct Other *)(raw + 0x10))->x;
    return r + o->x + o2->x + *(s32 *)0x00700000;
}

void stepNoComment(Work *w)
{
    s32 a = 0;
    a += 1;
    a += 2;
    a += 3;
    a += 4;
    a += 5;
    a += 6;
    a += 7;
    a += 8;
    w->state = a;
}
'''


@unittest.skipUnless(HAVE_CLANG, "python clang bindings (libclang 18) not installed")
class WalkerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        root = Path(cls.tmp.name)
        (root / "src").mkdir()
        (root / "include").mkdir()
        (root / "src" / "unit.c").write_text(SRC, encoding="latin-1")
        cls.old_repo = R.REPO
        R.REPO = root
        R._TEXT.clear()
        w = R.Walker(str(root / "src" / "unit.c"), False, {})
        cls.rec = w.run(set())
        cls.agg = R.aggregate({k: {tuple(x) for x in cls.rec.get(k, [])} for k in R.CATS_SITE}, 1)

    @classmethod
    def tearDownClass(cls):
        R.REPO = cls.old_repo
        R._TEXT.clear()
        cls.tmp.cleanup()

    def totals(self, key):
        return self.agg["totals"].get(key, 0)

    def test_placeholder_function_and_references(self):
        self.assertEqual(self.totals("fn_placeholder"), 1)           # func_00100010
        self.assertGreaterEqual(self.totals("fn_ph_refs"), 1)        # the call to FUN_00100000
        self.assertEqual(self.totals("fn_total"), 3)
        self.assertEqual(self.totals("fn_named"), 2)

    def test_placeholder_names_of_params_locals_data(self):
        self.assertEqual(self.totals("param_ph_def"), 1)             # param_1 of the definition
        self.assertEqual(self.totals("param_ph_proto"), 1)           # param_1 of the prototype
        self.assertEqual(self.totals("local_ph_def"), 1)             # iVar1
        self.assertEqual(self.totals("data_placeholder"), 1)         # DAT_00700000
        self.assertGreaterEqual(self.totals("data_ph_refs"), 1)

    def test_fields(self):
        self.assertEqual(self.totals("field_unk_touched"), 1)        # unk_04
        self.assertEqual(self.totals("field_unk_untouched"), 1)      # unk_08
        self.assertEqual(self.totals("field_pad_untouched"), 1)      # pad_0c
        self.assertEqual(self.totals("fields_total"), 7)       # six of Work, one of Other

    def test_untyped_views(self):
        self.assertEqual(self.totals("untyped_decl"), 2)             # void *p and u32 raw, both cast to struct Other *
        keys = {t for _r, t in self.agg["sites"]["untyped_decl"]}
        self.assertTrue(any("void *" in k and "Other" in k for k in keys), keys)
        self.assertTrue(any("u32" in k and "Other" in k for k in keys), keys)

    def test_magic_numbers(self):
        # w->state == 3,4,5 (3 literal sites + one enumerator = a name peer), switch (k) case 7,8,9, w->unk_04 |= 0x40,0x80,0x100,
        # H_Draw's first argument 10,10,11 (second argument values 1,2,3: 2 and 3 only: two sites, no key)
        self.assertEqual(self.totals("magic_key"), 4)
        self.assertEqual(self.totals("magic_site"), 3 + 3 + 3 + 3)
        self.assertGreaterEqual(self.totals("named_sites"), 2)       # MODE_A, FLAG_ALPHA
        self.assertEqual(self.totals("magic_with_name_peer"), 3 + 3)  # state (enum peer) and unk_04 (macro peer)

    def test_raw_offsets(self):
        self.assertEqual(self.totals("raw_byte_offset"), 1)          # (u8 *)w + 0x18
        self.assertEqual(self.totals("raw_byte_index"), 1)           # ((u8 *)w)[0x17]
        self.assertEqual(self.totals("raw_int_sum_cast"), 1)         # (struct Other *)(raw + 0x10)
        self.assertEqual(self.totals("raw_literal_ptr"), 1)          # *(s32 *)0x00700000

    def test_tables_with_a_retail_address(self):
        self.assertEqual(self.agg["tree"]["tables"], 1)              # sTable, 12 bytes; sNoAddress names no retail address
        self.assertEqual(self.agg["tree"]["table_bytes"], 12)

    def test_comment_census(self):
        self.assertEqual(self.totals("fn_documented"), 1)            # workStep: a comment inside
        self.assertEqual(self.totals("fn_nocomment"), 0)             # 11 lines: under the 25-line threshold
        self.assertEqual(self.totals("fn_long"), 0)


class DocumentedTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.old = R.REPO
        R.REPO = Path(self.tmp.name)
        R._TEXT.clear()
        (R.REPO / "src").mkdir()

    def tearDown(self):
        R.REPO = self.old
        R._TEXT.clear()
        self.tmp.cleanup()

    def doc(self, text, a, b):
        (R.REPO / "src" / "f.c").write_text(text, encoding="latin-1")
        R._TEXT.clear()
        return R._documented({}, "src/f.c", a, b)

    def test_marker_is_not_a_comment(self):
        self.assertEqual(self.doc("// FUN_00100000\nvoid f(void)\n{\n}\n", 2, 4), 0)

    def test_comment_block_above_the_marker(self):
        self.assertEqual(self.doc("/* Draws the cursor. */\n// FUN_00100000\nvoid f(void)\n{\n}\n", 3, 5), 1)
        self.assertEqual(self.doc("int x;\n\n// FUN_00100000\nvoid f(void)\n{\n}\n", 4, 6), 0)

    def test_a_provisional_tag_is_not_documentation(self):
        # the tag says the NAME is doubtful, it does not describe the function
        self.assertEqual(self.doc("// Provisional name: the second callback may be a destroy hook\n// FUN_00100000\nvoid f(void)\n{\n}\n", 3, 5), 0)
        self.assertEqual(self.doc("/* Draws the cursor. */\n// Provisional name: the second callback may be a destroy hook\n// FUN_00100000\nvoid f(void)\n{\n}\n", 4, 6), 1)

    def test_comment_inside_and_strings_do_not_count(self):
        self.assertEqual(self.doc('// FUN_00100000\nvoid f(void)\n{\n    s = "a // b";\n}\n', 2, 5), 0)
        self.assertEqual(self.doc("// FUN_00100000\nvoid f(void)\n{\n    x = 1; // why\n}\n", 2, 5), 1)


class RatchetTests(unittest.TestCase):
    def res(self, per_unit):
        rows = {u: dict(c) for u, c in per_unit.items()}
        totals = {}
        for c in rows.values():
            for k, v in c.items():
                totals[k] = totals.get(k, 0) + v
        return {"rows": rows, "totals": totals}

    def test_snapshot_groups_by_area_and_skips_zero(self):
        snap = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3, "fn_total": 9}, "src/Battle/b.c": {"fn_placeholder": 1},
                                    "src/uttmx.c": {"magic_site": 0, "fn_nocomment": 2}}))
        self.assertEqual(snap["totals"]["fn_placeholder"], 4)
        self.assertEqual(snap["areas"]["Battle"], {"fn_placeholder": 4})
        self.assertEqual(snap["areas"]["(top)"], {"fn_nocomment": 2})
        self.assertNotIn("fn_total", snap["totals"])             # a measure of what is good is not ratcheted
        self.assertEqual(snap["units"]["src/Battle/b.c"], {"fn_placeholder": 1})

    def test_compare_fails_on_a_rise_and_reports_a_fall(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3}, "src/Camp/c.c": {"magic_site": 5}}))
        same = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3}, "src/Camp/c.c": {"magic_site": 5}}))
        self.assertEqual(R.compare(same, base)[0], [])
        fell = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 2}, "src/Camp/c.c": {"magic_site": 5}}))
        fails, warns, better = R.compare(fell, base)
        self.assertEqual(fails, [])
        self.assertTrue(better)
        rose = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 4}, "src/Camp/c.c": {"magic_site": 5}}))
        fails, warns, better = R.compare(rose, base)
        self.assertTrue(any("total fn_placeholder" in f for f in fails))
        self.assertTrue(any("area Battle" in f for f in fails))

    def test_a_move_between_units_of_one_area_passes_the_gate(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3}, "src/Battle/b.c": {"fn_placeholder": 1}}))
        moved = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 1}, "src/Battle/b.c": {"fn_placeholder": 3}}))
        fails, warns, better = R.compare(moved, base)
        self.assertEqual(fails, [])
        self.assertTrue(any("src/Battle/b.c" in w for w in warns))

    def test_a_rise_in_a_new_area_fails(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3}}))
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 1}, "src/Kernel/k.c": {"fn_placeholder": 2}}))
        fails, _w, _b = R.compare(cur, base)
        self.assertTrue(any("area Kernel" in f for f in fails), fails)

    def test_lowered_never_raises_or_adds(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3, "magic_site": 2}}))
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 1, "magic_site": 5}, "src/Kernel/k.c": {"fn_placeholder": 9}}))
        low = R.lowered(cur, base)
        self.assertEqual(low["totals"]["fn_placeholder"], 3)         # the current total (10) is above the baseline: kept
        self.assertEqual(low["totals"]["magic_site"], 2)
        self.assertEqual(low["areas"]["Battle"], {"fn_placeholder": 1, "magic_site": 2})
        self.assertNotIn("Kernel", low["areas"])
        self.assertNotIn("src/Kernel/k.c", low["units"])

    # ---- fn_provisional: may rise only by converting placeholders, falls on promotion
    def test_provisional_may_rise_by_the_placeholders_it_replaced(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 5}}))
        # 3 placeholders became provisional names: placeholder 5 -> 2, provisional 0 -> 3
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 2, "fn_provisional": 3}}))
        fails, warns, _better = R.compare(cur, base)
        self.assertEqual((fails, warns), ([], []))
        # 4 would exceed it
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 2, "fn_provisional": 4}}))
        fails, warns, _better = R.compare(cur, base)
        self.assertTrue(any("total fn_provisional" in f and "3 fn_placeholder" in f for f in fails), fails)
        self.assertTrue(any("area Battle fn_provisional" in f for f in fails), fails)
        self.assertTrue(any("unit src/Battle/a.c fn_provisional" in w for w in warns), warns)

    def test_an_address_named_function_may_become_provisional(self):
        # `bpRoot001ff350` style names are converted too: 2 address-named functions became provisional names, 1 placeholder as well
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 4, "fn_addr_named": 3}}))
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3, "fn_addr_named": 1, "fn_provisional": 3}}))
        fails, warns, _better = R.compare(cur, base)
        self.assertEqual((fails, warns), ([], []))
        # a fourth provisional name would exceed the 3 functions that left the two categories
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3, "fn_addr_named": 1, "fn_provisional": 4}}))
        fails, warns, _better = R.compare(cur, base)
        self.assertTrue(any("total fn_provisional" in f and "1 fn_placeholder + 2 fn_addr_named" in f for f in fails), fails)
        self.assertTrue(any("area Battle fn_provisional" in f for f in fails), fails)
        # the area is judged on its own rows: the address-named functions left Camp, the provisional names appeared in Battle
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_addr_named": 2}, "src/Camp/c.c": {"fn_addr_named": 2}}))
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_addr_named": 2, "fn_provisional": 2}, "src/Camp/c.c": {}}))
        fails, _w, _b = R.compare(cur, base)
        self.assertEqual([f for f in fails if "total" in f], [])
        self.assertTrue(any("area Battle fn_provisional" in f for f in fails), fails)

    def test_a_name_that_was_not_a_placeholder_cannot_become_provisional(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 5}}))
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 5, "fn_provisional": 1}}))
        fails, _w, _b = R.compare(cur, base)
        self.assertTrue(any("total fn_provisional" in f for f in fails), fails)

    def test_provisional_conversion_is_judged_per_area(self):
        # the placeholders left in Camp; the provisional names appeared in Battle: the Battle area fails
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 5}, "src/Camp/c.c": {"fn_placeholder": 5}}))
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 5, "fn_provisional": 2}, "src/Camp/c.c": {"fn_placeholder": 3}}))
        fails, _w, _b = R.compare(cur, base)
        self.assertEqual([f for f in fails if "total" in f], [])
        self.assertTrue(any("area Battle fn_provisional" in f for f in fails), fails)

    def test_promotion_lowers_provisional_and_placeholders_may_only_fall(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 2, "fn_provisional": 3}}))
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 2, "fn_provisional": 1}}))
        fails, _w, better = R.compare(cur, base)
        self.assertEqual(fails, [])
        self.assertTrue(any("total fn_provisional: 1 < baseline 3" in b for b in better), better)
        rose = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3, "fn_provisional": 3}}))
        self.assertTrue(any("total fn_placeholder" in f for f in R.compare(rose, base)[0]))

    def test_update_carries_the_converted_names_into_the_baseline(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 5, "fn_ph_refs": 9}}))
        cur = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 2, "fn_provisional": 3, "fn_ph_refs": 9},
                                   "src/Kernel/k.c": {"fn_provisional": 7}}))
        low = R.lowered(cur, base)
        self.assertEqual(low["totals"]["fn_placeholder"], 2)
        self.assertEqual(low["totals"]["fn_provisional"], 3 + 0)          # 10 asked, only the 3 converted placeholders count
        self.assertEqual(low["areas"]["Battle"], {"fn_placeholder": 2, "fn_provisional": 3, "fn_ph_refs": 9})
        self.assertNotIn("Kernel", low["areas"])
        self.assertEqual(low["units"]["src/Battle/a.c"]["fn_provisional"], 3)
        # and the lowered baseline passes the gate it was written for
        self.assertEqual(R.compare(R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 2, "fn_provisional": 3, "fn_ph_refs": 9}})),
                                   low)[0], [])
        # a later promotion lowers it again
        later = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 2, "fn_provisional": 1, "fn_ph_refs": 9}}))
        self.assertEqual(R.lowered(later, low)["totals"]["fn_provisional"], 1)

    def test_after_a_baseline_conflict_either_side_still_updates_correctly(self):
        # two lanes from one base each converted placeholders; the merged tree has both; the baseline of EITHER side, --update on the merge
        lane_a = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 7, "fn_provisional": 3}, "src/Camp/c.c": {"fn_placeholder": 10}}))
        lane_b = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 10}, "src/Camp/c.c": {"fn_placeholder": 8, "fn_provisional": 2}}))
        merged = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 7, "fn_provisional": 3},
                                      "src/Camp/c.c": {"fn_placeholder": 8, "fn_provisional": 2}}))
        for side in (lane_a, lane_b):
            self.assertEqual(R.compare(merged, side)[0], [])
            low = R.lowered(merged, side)
            self.assertEqual(low["totals"]["fn_provisional"], 5)
            self.assertEqual(low["totals"]["fn_placeholder"], 15)
            self.assertEqual(R.compare(merged, low)[0], [])

    def test_update_without_any_provisional_changes_nothing(self):
        base = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3, "magic_site": 2}, "src/Camp/c.c": {"magic_site": 5}}))
        self.assertEqual(R.lowered(base, base), {"totals": base["totals"], "areas": base["areas"], "units": base["units"]})

    def test_fn_provisional_is_a_ratcheted_category_with_a_baseline_entry(self):
        self.assertIn("fn_provisional", {k for k, _g, _l, ratch in R.CATEGORIES if ratch})
        self.assertIn("fn_provisional", R.WEIGHT_MIN)
        self.assertEqual(R.CONVERTS, {"fn_provisional": ("fn_placeholder", "fn_addr_named")})
        base = R.read_baseline()
        if base is not None:
            self.assertEqual(base["totals"]["fn_provisional"], sum(c.get("fn_provisional", 0) for c in base["areas"].values()))

    def test_baseline_round_trip(self):
        snap = R.snapshot(self.res({"src/Battle/a.c": {"fn_placeholder": 3}, "src/uttmx.c": {"magic_site": 2}}))
        old = R.BASELINE
        with tempfile.TemporaryDirectory() as d:
            R.BASELINE = Path(d) / "b.json"
            R.write_baseline(snap)
            back = R.read_baseline()
            R.BASELINE = old
        self.assertEqual(back["totals"], snap["totals"])
        self.assertEqual(back["areas"], snap["areas"])
        self.assertEqual(back["units"], snap["units"])

    def test_hours_uses_the_weights(self):
        self.assertAlmostEqual(R.hours({"fn_placeholder": 12}), 12 * R.WEIGHT_MIN["fn_placeholder"] / 60.0)
        self.assertEqual(R.hours({"fn_total": 1000}), 0.0)

    def test_committed_baseline_is_well_formed(self):
        base = R.read_baseline()
        if base is None:
            self.skipTest("no committed baseline")
        keys = {k for k, _g, _l, ratch in R.CATEGORIES if ratch}
        self.assertEqual(set(base["totals"]), keys)
        self.assertEqual(base["min_fn_lines"], R.MIN_FN_LINES)
        for area, c in base["areas"].items():
            self.assertTrue(set(c) <= keys, area)
        total = {k: 0 for k in keys}
        for c in base["areas"].values():
            for k, v in c.items():
                total[k] += v
        for k in keys:
            # the totals count the sites no unit owns (the unattributed registry names) as well
            self.assertGreaterEqual(base["totals"][k], total[k], k)


PROV_SRC = r'''
typedef int s32;
// FUN_00100000
void func_00100000(s32 a)
{
    a += 1;
}

// Provisional name: the second callback may be a destroy hook
// FUN_00100010
void fooUpdate(s32 a)
{
    a += 2;
}

// FUN_00100020
void barInit(s32 a)
{
    a += 3;
}
'''


@unittest.skipUnless(HAVE_CLANG, "python clang bindings (libclang 18) not installed")
class ProvisionalCountTests(unittest.TestCase):
    """A provisional name is a real name (fn_named) counted apart (fn_provisional); it is not a placeholder."""

    def test_fn_provisional_counts_registry_class_provisional_functions(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            (root / "include").mkdir()
            (root / "src" / "unit.c").write_text(PROV_SRC, encoding="latin-1")
            old_repo, old_read = R.REPO, R.read_sources
            R.REPO = root
            R._TEXT.clear()
            R.read_sources = lambda: [
                ("fooUpdate", "00100010", "provisional", "provisional: reads the task name string; unsure: the second callback; missing: a trace"),
                ("barInit", "00100020", "inferred", "inferred: clears the work area before the first frame")]
            try:
                rec = R.Walker(str(root / "src" / "unit.c"), False, {}).run(set())
                agg = R.aggregate({k: {tuple(x) for x in rec.get(k, [])} for k in R.CATS_SITE}, 1)
            finally:
                R.REPO, R.read_sources = old_repo, old_read
                R._TEXT.clear()
        totals = agg["totals"]
        self.assertEqual(totals["fn_total"], 3)
        self.assertEqual(totals["fn_placeholder"], 1)             # func_00100000
        self.assertEqual(totals["fn_provisional"], 1)             # fooUpdate
        self.assertEqual(totals["fn_named"], 2)                   # fooUpdate and barInit: provisional names are real names
        self.assertEqual(totals.get("fn_documented", 0), 0)       # the tag is not a comment about the function
        self.assertEqual(agg["tree"]["provisional_decl_tags"], 0)  # the function's own tag is not an enumerator tag
        self.assertEqual([t for _r, t in agg["sites"]["fn_provisional"]], ["11 fooUpdate"])         # line 11: the source starts with a blank line


class RenderTests(unittest.TestCase):
    def test_every_table_row_has_as_many_cells_as_its_header(self):
        rows = {"src/Battle/a.c": {"fn_total": 9, "fn_named": 5, "fn_placeholder": 3, "fn_provisional": 2, "lines": 120, "fn_nocomment": 1},
                "src/Camp/c.c": {"fn_total": 4, "fn_named": 4, "lines": 40},
                "include/Battle/battle.h": {"lines": 10}}
        totals = {}
        for c in rows.values():
            for k, v in c.items():
                totals[k] = totals.get(k, 0) + v
        res = {"rows": rows, "totals": totals, "tree": {"name_classes": {"inferred": 5, "provisional": 2}}, "sites": {}, "units": 2}
        text = R.render(res, None)
        self.assertIn("`fn_provisional`", text)
        self.assertIn("a provisional name", text)
        block = []
        for line in text.splitlines() + [""]:
            if line.startswith("|"):
                block.append(line)
                continue
            if block:
                cells = {len(row.strip().strip("|").split(" | ")) for row in block}
                self.assertEqual(len(cells), 1, "uneven table: %s" % block[0][:80])
            block = []


if __name__ == "__main__":
    unittest.main()
