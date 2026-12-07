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


if __name__ == "__main__":
    unittest.main()
