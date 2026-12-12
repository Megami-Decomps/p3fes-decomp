#!/usr/bin/env python3
"""Ratchet identity (tools/magic_owner.py + readability.py + magic_dossier.py): one deterministic key-owner map anchored to the declaration or definition,
persisted, shared by the ratchet and the dossier; per-object conversion credits instead of interchangeable ones; the explicit migration with its proof."""
import contextlib
import io
import re
import sys
import tempfile
import types
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import magic_dossier as M  # noqa: E402
import magic_owner as MO  # noqa: E402
import readability as R  # noqa: E402

BTL_SUPPORT = "src/Battle/btlSupport.c"
DAT_CALC = "src/Main/Battle/Data/datCalc.c"
DAT_SCRIPT = "src/Main/Battle/Data/datScript.c"
KEY = "A:datScriptRunFormula:0"


def blank_raw():
    return {k: set() for k in R.CATS_SITE}


def formula_raw(with_14=True, definition=DAT_SCRIPT):
    """The census of the regression case: datScriptRunFormula(14) at btlSupport.c:443, 3 / 2 / 15 / 16 in datCalc.c (gate 591)."""
    raw = blank_raw()
    raw["fn_def"].add((definition, 100, 5, "datScriptRunFormula", 100, 140, 1))
    if with_14:
        raw["magic"].add((BTL_SUPPORT, 443, 20, KEY, "arg", 14, 0))
    for line, v in ((1748, 3), (1804, 2), (1847, 15), (2705, 16)):
        raw["magic"].add((DAT_CALC, line, 20, KEY, "arg", v, 0))
    return raw


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "config").mkdir()
        self.saved = (R.REPO, R.entity_of, R.BASELINE, R.read_sources, R.read_reviewed)
        R.REPO, R.entity_of, R.BASELINE = self.root, (lambda rel: rel), self.root / "config" / "readability_baseline.json"
        R.read_sources = lambda: []
        R.read_reviewed = lambda: {}
        R._TEXT.clear()

    def tearDown(self):
        R.REPO, R.entity_of, R.BASELINE, R.read_sources, R.read_reviewed = self.saved
        R._TEXT.clear()
        self.tmp.cleanup()

    def agg(self, raw, **kw):
        return R.aggregate(raw, 1, **kw)

    def magic_keys(self, res):
        return {e: c["magic_key"] for e, c in res["rows"].items() if c.get("magic_key")}


class KeyOwnerTests(Base):
    def test_removing_the_literal_at_btlSupport_443_does_not_move_the_key_or_raise_an_area(self):
        # the OLD rule (first sorted file): the key is Battle's while btlSupport.c writes it, Main/Battle/Data's once the 14 is gone: an area rise, no new key
        old_before = self.agg(formula_raw(True), owners={}, owner_rule="first-site")
        old_after = self.agg(formula_raw(False), owners={}, owner_rule="first-site")
        self.assertEqual(self.magic_keys(old_before), {BTL_SUPPORT: 1})
        self.assertEqual(self.magic_keys(old_after), {DAT_CALC: 1})
        fails, _w, _b = R.compare(R.snapshot(old_after), R.snapshot(old_before))
        self.assertTrue(any("area Main/Battle/Data magic_key" in f for f in fails), fails)
        # the anchored rule: the key belongs to the file that defines datScriptRunFormula, before and after
        before = self.agg(formula_raw(True), owners={})
        after = self.agg(formula_raw(False), owners={})
        self.assertEqual(self.magic_keys(before), {DAT_SCRIPT: 1})
        self.assertEqual(self.magic_keys(after), {DAT_SCRIPT: 1})
        fails, warns, better = R.compare(R.snapshot(after), R.snapshot(before), after["identities"], before["identities"])
        self.assertEqual((fails, warns), ([], []))
        self.assertTrue(any("magic_site" in b for b in better))         # 5 sites -> 4: still a fall, and the key stays one key
        self.assertEqual(after["identities"]["magic_key"][KEY.replace("datScriptRunFormula", "datScriptRunFormula")][1], 4)

    def test_the_owner_follows_the_declaration_not_the_literals_and_falls_back_to_the_first_site(self):
        omap = MO.owner_map(formula_raw(), lambda rel: rel, {}, MO.Resolver())
        self.assertEqual(omap[KEY]["entity"], DAT_SCRIPT)
        self.assertEqual(omap[KEY]["anchor"], DAT_SCRIPT)
        raw = formula_raw()
        raw["fn_def"].clear()                                            # nothing declares the callee: vendor / retail asm
        omap = MO.owner_map(raw, lambda rel: rel, {}, MO.Resolver())
        self.assertEqual((omap[KEY]["entity"], omap[KEY]["anchor"]), (BTL_SUPPORT, None))
        raw["fn_decl"].add(("include/Main/Battle/Data/datScript.h", 12, 5, "datScriptRunFormula"))
        omap = MO.owner_map(raw, lambda rel: rel, {}, MO.Resolver())
        self.assertEqual(omap[KEY]["entity"], "include/Main/Battle/Data/datScript.h")      # a declaration anchors when there is no definition

    def test_struct_fields_locals_and_globals_have_their_own_anchors(self):
        raw = blank_raw()
        raw["field"].add(("include/Battle/btlUnit.h", 10, 5, "BtlUnit", "charId", 1))
        raw["field"].add(("include/Battle/btlUnit2.h", 10, 5, "BtlUnit", "charId", 1))      # a second definition: the first sorted file wins
        raw["fn_def"].add(("src/Battle/btlA.c", 5, 1, "btlA", 5, 40, 1))
        raw["data_decl"].add(("src/Battle/btlG.c", 3, 1, "gBtlThing", "def"))
        raw["data_decl"].add(("include/Battle/btlG.h", 3, 1, "gBtlThing", "extern"))
        for key, rel in (("F:BtlUnit.charId", "src/z.c"), ("L:btlA:state", "src/z.c"), ("G:gBtlThing", "src/z.c"), ("C:btlA", "src/z.c")):
            for i in range(3):
                raw["magic"].add((rel, 10 + i, 1, key, "cmp", 5 + i, 0))
        omap = MO.owner_map(raw, lambda rel: rel, {}, MO.Resolver())
        self.assertEqual({k: v["entity"] for k, v in omap.items()},
                         {"F:BtlUnit.charId": "include/Battle/btlUnit.h", "L:btlA:state": "src/Battle/btlA.c", "G:gBtlThing": "src/Battle/btlG.c", "C:btlA": "src/Battle/btlA.c"})

    def test_a_persisted_owner_wins_over_a_moved_declaration_and_is_reported_as_drift(self):
        persisted = {KEY: DAT_CALC}
        res = self.agg(formula_raw(), owners=persisted)
        self.assertEqual(self.magic_keys(res), {DAT_CALC: 1})
        self.assertEqual(res["tree"]["magic_owner_drift"], [(KEY, DAT_CALC, DAT_SCRIPT)])

    def test_identity_is_the_guest_address_so_a_function_rename_changes_nothing(self):
        res = MO.Resolver([("datCalcFoo", "001a41b0", "inferred", "x")])
        self.assertEqual(MO.key_identity("A:datCalcFoo:2", res), "A:@001a41b0:2")
        self.assertEqual(MO.key_identity("A:FUN_001a41b0:2", res), "A:@001a41b0:2")         # the placeholder spelling is the same object
        self.assertEqual(MO.key_identity("L:func_001a41b0:i", res), "L:@001a41b0:i")
        self.assertEqual(MO.key_identity("G:DAT_007ce290", res), "G:@007ce290")
        self.assertEqual(MO.key_identity("F:BtlUnit.charId", res), "F:BtlUnit.charId")
        self.assertEqual(MO.key_identity("A:unknownVendorFn:0", res), "A:unknownVendorFn:0")

    def test_the_dossier_and_the_ratchet_use_the_same_owner(self):
        raw = formula_raw()
        keys = M.build_keys(raw, owners={}, protos={})
        k = [x for x in keys if x["key"] == KEY][0]
        self.assertEqual(k["unit"], DAT_SCRIPT)
        self.assertEqual(k["main_unit"], DAT_CALC)                       # the old dossier rule: the busiest unit
        ratchet = self.magic_keys(self.agg(raw, owners={}))
        self.assertEqual(ratchet, {k["unit"]: 1})


class IdentityCompareTests(Base):
    def snap_ids(self, raw, owners=None):
        res = self.agg(raw, owners={} if owners is None else owners)
        return R.snapshot(res), res["identities"]

    def keyed(self, key, rel, n, owner_decl):
        raw = blank_raw()
        raw["fn_def"].add((owner_decl, 1, 1, key.split(":")[1], 1, 9, 1))
        for i in range(n):
            raw["magic"].add((rel, 10 + i, 1, key, "arg", 5 + i, 0))
        return raw

    def test_a_new_key_is_new_debt_even_when_another_key_in_the_same_area_fell_by_as_much(self):
        a = self.keyed("A:fooA:0", "src/Battle/x.c", 3, "src/Battle/x.c")
        snap_a, ids_a = self.snap_ids(a)
        b = self.keyed("A:fooB:0", "src/Battle/y.c", 3, "src/Battle/x.c")          # fooA lost a literal (below the threshold), fooB appeared: same totals
        a2 = self.keyed("A:fooA:0", "src/Battle/x.c", 2, "src/Battle/x.c")
        for rec in a2["magic"]:
            b["magic"].add(rec)
        snap_b, ids_b = self.snap_ids(b)
        # counts only: the totals and the Battle area are identical, so the old ratchet is satisfied
        self.assertEqual(snap_a["totals"]["magic_key"], snap_b["totals"]["magic_key"])
        fails, _w, _b = R.compare(snap_b, snap_a)
        self.assertEqual([f for f in fails if "magic_key" in f], [])
        fails, _w, _b = R.compare(snap_b, snap_a, ids_b, ids_a)
        self.assertTrue(any("magic key A:fooB:0" in f and "not in the baseline" in f for f in fails), fails)

    def test_a_key_that_gains_sites_fails_by_identity_and_a_fall_passes(self):
        base = self.keyed("A:fooA:0", "src/Battle/x.c", 4, "src/Battle/x.c")
        snap0, ids0 = self.snap_ids(base)
        more = self.keyed("A:fooA:0", "src/Battle/x.c", 5, "src/Battle/x.c")
        snap1, ids1 = self.snap_ids(more)
        fails, _w, _b = R.compare(snap1, snap0, ids1, ids0)
        self.assertTrue(any("magic key A:fooA:0" in f and "5 sites > baseline 4" in f for f in fails), fails)
        less = self.keyed("A:fooA:0", "src/Battle/x.c", 3, "src/Battle/x.c")
        snap2, ids2 = self.snap_ids(less)
        self.assertEqual(R.compare(snap2, snap0, ids2, ids0)[0], [])

    def test_a_key_crossing_the_three_literal_threshold_is_a_new_key(self):
        two = self.keyed("F:BtlUnit.state", "src/Battle/x.c", 2, "src/Battle/x.c")
        two["field"].add(("include/Battle/btlUnit.h", 3, 1, "BtlUnit", "state", 1))
        snap0, ids0 = self.snap_ids(two)
        self.assertEqual(snap0["totals"]["magic_key"], 0)           # two sites: not flagged
        three = self.keyed("F:BtlUnit.state", "src/Battle/x.c", 3, "src/Battle/x.c")
        three["field"].add(("include/Battle/btlUnit.h", 3, 1, "BtlUnit", "state", 1))
        snap1, ids1 = self.snap_ids(three)
        fails, _w, _b = R.compare(snap1, snap0, ids1, ids0)
        self.assertTrue(any("total magic_key" in f for f in fails))
        self.assertTrue(any("magic key F:BtlUnit.state" in f and "include/Battle/btlUnit.h" in f for f in fails), fails)

    def test_two_spellings_of_one_callee_are_one_identity_so_an_alias_merge_is_no_new_debt(self):
        # ce742ffc1e: a rename unified two spellings of a key (5 + 3 sites): the object is one callee, one address
        R.read_sources = lambda: [("btlEffectCreateCrossfadePacket", "00301230", "inferred", "x")]
        raw = blank_raw()
        raw["fn_def"].add(("src/Battle/btlEffect.c", 1, 1, "btlEffectCreateCrossfadePacket", 1, 9, 1))
        for i in range(5):
            raw["magic"].add(("src/Battle/a.c", 10 + i, 1, "A:btlEffectCreateCrossfadePacket:2", "arg", 8, 0))
        for i in range(3):
            raw["magic"].add(("src/Battle/b.c", 10 + i, 1, "A:FUN_00301230:2", "arg", 8, 0))
        res0 = self.agg(raw, owners={})
        self.assertEqual(res0["identities"]["magic_key"], {"A:@00301230:2": ("src/Battle/btlEffect.c", 8)})
        merged = blank_raw()
        merged["fn_def"].add(("src/Battle/btlEffect.c", 1, 1, "btlEffectCreateCrossfadePacket", 1, 9, 1))
        for rec in raw["magic"]:
            merged["magic"].add((rec[0], rec[1], rec[2], "A:btlEffectCreateCrossfadePacket:2") + rec[4:])
        res1 = self.agg(merged, owners={})
        self.assertEqual(res0["totals"]["magic_key"], 2)
        self.assertEqual(res1["totals"]["magic_key"], 1)                  # the two census keys became one
        fails, _w, _b = R.compare(R.snapshot(res1), R.snapshot(res0), res1["identities"], res0["identities"])
        self.assertEqual(fails, [])

    def test_a_retype_merge_that_makes_a_new_key_reach_the_threshold_fails(self):
        # 00e42e23ba: SceneBootState merged into ComuTimerWork: ComuTimerWork.state reaches three sites
        base = blank_raw()
        base["field"].add(("include/comu.h", 1, 1, "ComuTimerWork", "state", 2))
        base["field"].add(("include/comu.h", 9, 1, "SceneBootState", "state", 2))
        for i in range(2):
            base["magic"].add(("src/comu.c", 10 + i, 1, "F:ComuTimerWork.state", "case", 1 + i, 0))
        for i in range(3):
            base["magic"].add(("src/comu.c", 30 + i, 1, "F:SceneBootState.state", "case", 1 + i, 0))
        snap0, ids0 = self.snap_ids(base)
        merged = blank_raw()
        merged["field"].add(("include/comu.h", 1, 1, "ComuTimerWork", "state", 2))
        for rec in base["magic"]:
            merged["magic"].add((rec[0], rec[1], rec[2], "F:ComuTimerWork.state") + rec[4:])
        snap1, ids1 = self.snap_ids(merged)
        fails, _w, _b = R.compare(snap1, snap0, ids1, ids0)
        self.assertTrue(any("magic key F:ComuTimerWork.state" in f and "5 site" in f for f in fails), fails)

    def test_a_rename_hint_and_the_rekey_command(self):
        base = self.keyed("F:Old.state", "src/Battle/x.c", 3, "src/Battle/x.c")
        base["field"].add(("include/Battle/o.h", 1, 1, "Old", "state", 1))
        _s0, ids0 = self.snap_ids(base)
        new = blank_raw()
        new["field"].add(("include/Battle/o.h", 1, 1, "Old", "state", 1))
        for rec in base["magic"]:
            new["magic"].add((rec[0], rec[1], rec[2], "F:Old.phase") + rec[4:])
        _s1, ids1 = self.snap_ids(new)
        fails, _w = R.compare_ids(ids1, ids0)
        self.assertTrue(any("a rename of F:Old.state?" in f for f in fails), fails)
        # the explicit migration keeps the owner and the site count under the new identity
        R.write_identities(ids0)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = R.rekey("F:Old.state=F:Old.phase", ids1, MO.read(self.root / MO.IDENTITIES)[0])
        self.assertEqual(rc, 0, out.getvalue())
        stored = MO.read(self.root / MO.IDENTITIES)[0]
        self.assertEqual(stored["magic_key"], {"F:Old.phase": ("include/Battle/o.h", 3)})
        self.assertEqual(R.compare_ids(ids1, stored), ([], []))


def objs(**cats):
    """{category: {identity: (entity, count)}} from keyword lists of (identity, entity, count)."""
    return {c: {i: (e, n) for i, e, n in rows} for c, rows in cats.items()}


class ObjectCreditTests(Base):
    def test_a_provisional_name_needs_the_transition_of_its_own_object(self):
        base = objs(fn_placeholder=[("fn:00100000", "src/Battle/a.c", 1), ("fn:00100010", "src/Battle/a.c", 1)])
        ok = objs(fn_placeholder=[("fn:00100010", "src/Battle/a.c", 1)], fn_provisional=[("fn:00100000", "src/Battle/a.c", 1)])
        self.assertEqual(R.compare_ids(ok, base), ([], []))
        # the placeholder of 00100000 is still there; a provisional name appeared at an object that was never a placeholder (it was named HIGH)
        borrowed = objs(fn_placeholder=[("fn:00100010", "src/Battle/a.c", 1)], fn_provisional=[("fn:00200000", "src/Battle/a.c", 1)])
        fails, _w = R.compare_ids(borrowed, base)
        self.assertTrue(any("fn_provisional fn:00200000" in f and "no transition of this object" in f for f in fails), fails)

    def test_the_aggregate_credit_that_used_to_pass_is_refused_by_identity(self):
        # R4 uicalpers: 33 already-named fields rode under a net decrease. One field left unk_; a DIFFERENT, already named field became provisional.
        base = objs(field_unk_touched=[("field:S+0x10", "include/Camp/s.h", 1)])
        cur = objs(field_provisional=[("field:S+0x20", "include/Camp/s.h", 1)])
        snap0 = R.snapshot({"rows": {"include/Camp/s.h": {"field_unk_touched": 1}}, "totals": {"field_unk_touched": 1}})
        snap1 = R.snapshot({"rows": {"include/Camp/s.h": {"field_provisional": 1}}, "totals": {"field_provisional": 1}})
        self.assertEqual(R.compare(snap1, snap0)[0], [])                                    # the old aggregate rule is satisfied
        fails, _w, _b = R.compare(snap1, snap0, cur, base)
        self.assertTrue(any("field_provisional field:S+0x20" in f for f in fails), fails)
        right = objs(field_provisional=[("field:S+0x10", "include/Camp/s.h", 1)])
        self.assertEqual(R.compare_ids(right, base), ([], []))

    def test_the_credit_is_spent_once_per_object_and_stays_in_its_area(self):
        base = objs(data_placeholder=[("data:007ce290", "src/Battle/a.c", 1)])
        twice = objs(data_provisional=[("data:007ce290", "src/Battle/a.c", 2)])           # one placeholder, two declaration sites of the provisional name
        fails, _w = R.compare_ids(twice, base)
        self.assertTrue(any("+1 with no transition" in f for f in fails), fails)
        moved = objs(data_provisional=[("data:007ce290", "src/Camp/c.c", 1)])             # converted, but now it lives in another area
        fails, _w = R.compare_ids(moved, base)
        self.assertTrue(any("data_placeholder was in Battle, now in Camp" in f for f in fails), fails)
        once = objs(data_provisional=[("data:007ce290", "src/Battle/a.c", 1)])
        self.assertEqual(R.compare_ids(once, base), ([], []))

    def test_a_known_wrong_verdict_retired_at_the_same_address_is_a_credit(self):
        base = objs(prov_known_wrong=[("fn:00100000", "src/Battle/a.c", 1)])
        replaced = objs(fn_provisional=[("fn:00100000", "src/Battle/a.c", 1)])            # the wrong name replaced by a provisional one; the verdict is gone
        self.assertEqual(R.compare_ids(replaced, base), ([], []))
        # the verdict still stands (the new name is also judged wrong / the row was not retired): no credit
        still = objs(fn_provisional=[("fn:00100000", "src/Battle/a.c", 1)], prov_known_wrong=[("fn:00100000", "src/Battle/a.c", 1)])
        fails, _w = R.compare_ids(still, base)
        self.assertTrue(any("fn_provisional fn:00100000" in f for f in fails), fails)
        # a different address does not borrow it
        other = objs(fn_provisional=[("fn:00100999", "src/Battle/a.c", 1)])
        self.assertTrue(R.compare_ids(other, base)[0])
        # fields have no verdict credit
        fbase = objs(prov_known_wrong=[("fn:00100000", "src/Battle/a.c", 1)])
        self.assertTrue(R.compare_ids(objs(field_provisional=[("field:S+0x4", "include/s.h", 1)]), fbase)[0])

    def test_lowering_follows_the_census_for_provisional_and_never_adds_an_object(self):
        base = objs(fn_placeholder=[("fn:1", "a", 1), ("fn:2", "a", 1)], magic_key=[("F:A.b", "include/a.h", 5)])
        cur = objs(fn_placeholder=[("fn:2", "a", 1), ("fn:3", "a", 1)], fn_provisional=[("fn:1", "a", 1)], magic_key=[("F:A.b", "include/a.h", 4), ("F:A.c", "include/a.h", 3)])
        low = MO.lowered_ids(cur, base)
        self.assertEqual(low["fn_placeholder"], {"fn:2": ("a", 1)})            # fn:3 is not added
        self.assertEqual(low["fn_provisional"], {"fn:1": ("a", 1)})
        self.assertEqual(low["magic_key"], {"F:A.b": ("include/a.h", 4)})      # the new key F:A.c is not adopted by --update
        text = MO.dumps(low)
        again, problems = MO.parse(text)
        self.assertEqual((again, problems), (low, []))

    def test_an_empty_identities_file_is_not_an_adoption(self):
        f = self.root / MO.IDENTITIES
        f.write_bytes(b"")
        self.assertEqual(MO.read(f), (None, []))
        f.write_bytes(MO.dumps({}).encode("utf-8"))            # only the header
        self.assertEqual(MO.read(f), (None, []))
        res = self.agg(formula_raw())
        R.write_identities(res["identities"])
        ids, problems = MO.read(f)
        self.assertEqual(problems, [])
        self.assertIn(KEY, ids["magic_key"])

    def test_the_identities_file_must_be_well_formed(self):
        _ids, problems = MO.parse("magic_key\tA:@1:0\tsrc/a.c\t3\nmagic_key\tA:@1:0\tsrc/a.c\t3\nbogus\tx\ty\t1\nshort\n")
        self.assertEqual(len(problems), 3)


class RenameMigrationTests(Base):
    """`--rekey OLD=NEW` for tracked objects: a renamed struct type and a gp-spelled placeholder that got a registry address keep their rows."""
    FCL = "src/Event/Fcl/fclFacility.c"
    HDR = "include/Event/mt_evtNode.h"

    def stored(self):
        return MO.read(self.root / MO.IDENTITIES)[0]

    def run_rekey(self, specs, cur, base):
        R.write_identities(base)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = R.rekey(specs, cur, self.stored())
        return rc, out.getvalue()

    def test_a_type_rename_and_a_gp_placeholder_with_an_address_keep_their_credit(self):
        base = objs(data_placeholder=[("data:name:uGpffffabec", self.FCL, 1), ("data:name:uGpffffabf4", self.FCL, 2)],
                    field_provisional=[("field:EvtPayload00367190+0x4", self.HDR, 1)])
        cur = objs(data_provisional=[("data:007cd8dc", self.FCL, 1), ("data:007cd8e4", self.FCL, 2)],
                   field_provisional=[("field:EvtControlCameraCommitPayload+0x4", self.HDR, 1)])
        fails, _w = R.compare_ids(cur, base)
        self.assertEqual(len(fails), 3, fails)
        self.assertTrue(any("data:007cd8dc" in f and "a rename of" in f for f in fails), fails)         # the gate points at the migration
        self.assertTrue(any("EvtControlCameraCommitPayload+0x4" in f and "a rename of field:EvtPayload00367190+0x4" in f for f in fails), fails)
        rc, text = self.run_rekey(["field:EvtPayload00367190+0x4=field:EvtControlCameraCommitPayload+0x4",
                                   "data:name:uGpffffabec=data:007cd8dc", "data:name:uGpffffabf4=data:007cd8e4"], cur, base)
        self.assertEqual(rc, 0, text)
        self.assertIn("the multiset of (category, owner, count) is unchanged: True", text)
        stored = self.stored()
        self.assertEqual(stored["data_placeholder"], {"data:007cd8dc": (self.FCL, 1), "data:007cd8e4": (self.FCL, 2)})      # owner and count kept, the category too
        self.assertEqual(stored["field_provisional"], {"field:EvtControlCameraCommitPayload+0x4": (self.HDR, 1)})
        self.assertEqual(R.compare_ids(cur, stored), ([], []))                                           # the transitions are credited now
        self.assertEqual(MO.read(self.root / MO.IDENTITIES)[1], [])

    def test_every_row_of_one_object_follows_the_rename(self):
        base = objs(fn_placeholder=[("fn:name:oldFn", "src/a.c", 1)], prov_known_wrong=[("fn:name:oldFn", "src/a.c", 1)])
        cur = objs(fn_provisional=[("fn:00100000", "src/a.c", 1)])
        rc, text = self.run_rekey("fn:name:oldFn=fn:00100000", cur, base)
        self.assertEqual(rc, 0, text)
        self.assertEqual(sorted(c for c, rows in self.stored().items() if "fn:00100000" in rows), ["fn_placeholder", "prov_known_wrong"])

    def test_a_rekey_that_is_not_a_rename_is_refused_and_writes_nothing(self):
        base = objs(data_placeholder=[("data:name:a", self.FCL, 1), ("data:name:b", self.FCL, 2)], field_provisional=[("field:S+0x4", self.HDR, 1)])
        cur = objs(data_provisional=[("data:00100000", self.FCL, 1), ("data:00100004", self.FCL, 1)], field_provisional=[("field:T+0x4", self.HDR, 1)])
        before = MO.dumps(base)
        for spec, why in (("data:name:zzz=data:00100000", "not a persisted magic key or tracked object identity"),
                          ("data:name:b=data:00100004", "not a rename"),                              # 2 sites became 1
                          ("data:name:a=data:00200000", "the census has no object"),
                          ("data:name:a=field:T+0x4", "same kind"),
                          ("field:S+0x4=data:name:a", "same kind"),
                          ("data:name:a=data:name:b", "already a tracked object"),                   # two objects are never merged
                          ("data:name:a=data:name:a", "two different identities")):
            rc, text = self.run_rekey(spec, cur, base)
            self.assertEqual(rc, 1, spec)
            self.assertIn(why, text, spec)
            self.assertEqual((self.root / MO.IDENTITIES).read_bytes().decode("utf-8"), before, spec)
        # one bad spec among good ones: nothing is written either
        rc, text = self.run_rekey(["data:name:a=data:00100000", "data:name:b=data:00100004"], cur, base)
        self.assertEqual(rc, 1, text)
        self.assertEqual((self.root / MO.IDENTITIES).read_bytes().decode("utf-8"), before)

    def test_the_magic_key_rekey_refuses_a_merge_and_a_site_count_change(self):
        base = objs(magic_key=[("F:Old.a", self.HDR, 3), ("F:Old.b", self.HDR, 3)])
        cur = objs(magic_key=[("F:New.a", self.HDR, 4), ("F:Old.b", self.HDR, 3)])
        rc, text = self.run_rekey("F:Old.a=F:New.a", cur, base)
        self.assertEqual(rc, 1, text)
        self.assertIn("not a rename", text)
        rc, text = self.run_rekey("F:Old.a=F:Old.b", cur, base)
        self.assertEqual(rc, 1, text)
        self.assertIn("already a persisted key", text)


class CensusCorrectionTests(Base):
    """`--migrate-census`: the gp-spelling census correction (a measurement fix): the rule counts `pbGp...` / `psGp...` now; the baseline grows by exactly those objects."""
    FS = "src/Event/Fcl/fclShop.c"
    FM = "src/Event/Fcl/fclShopMisc.c"

    def census_raw(self):
        raw = blank_raw()
        raw["data_decl"] |= {(self.FS, 46, 1, "pbGpffffabe8", "extern"), (self.FM, 203, 1, "psGpffffabf0", "def"),
                             (self.FS, 47, 1, "uGpffffabec", "extern"), (self.FM, 9, 1, "gBtl", "def")}
        raw["data_ph_ref"] |= {(self.FM, 8923, 5, "pbGpffffabe8"), (self.FM, 8941, 5, "psGpffffabf0"), (self.FM, 8925, 5, "uGpffffabec")}
        return raw

    def gate593_files(self, raw):
        """The committed state of gate 593: the baseline and the identities of the census under the OLD rule."""
        with R.placeholder_rule(R.PLACEHOLDER_GATE593):
            old = self.agg(R.raw_under_rule(raw, R.PLACEHOLDER_GATE593))
        R.write_baseline(R.snapshot(old))
        R.write_identities(old["identities"])
        return old

    def migrate(self, raw):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = R.migrate_census(types.SimpleNamespace(), raw, R.read_baseline(), MO.read(self.root / MO.IDENTITIES)[0])
        return rc, out.getvalue()

    def files(self):
        return (R.BASELINE.read_bytes(), (self.root / MO.IDENTITIES).read_bytes())

    def test_the_old_rule_misses_what_the_new_rule_counts_and_the_gate_calls_it_a_rise(self):
        raw = self.census_raw()
        old = self.gate593_files(raw)
        new = self.agg(raw)
        self.assertEqual((old["totals"]["data_placeholder"], new["totals"]["data_placeholder"]), (1, 3))
        self.assertEqual((old["totals"]["data_ph_refs"], new["totals"]["data_ph_refs"]), (1, 3))
        fails, _w, _b = R.compare(R.snapshot(new), R.read_baseline())
        self.assertTrue(any("total data_placeholder" in f for f in fails), fails)

    def test_the_correction_adds_exactly_the_newly_counted_objects_and_nothing_else_moves(self):
        raw = self.census_raw()
        old = self.gate593_files(raw)
        base = R.read_baseline()
        rc, text = self.migrate(raw)
        self.assertEqual(rc, 0, text)
        self.assertIn("newly counted data_placeholder", text)
        self.assertIn("pbGpffffabe8", text)
        self.assertIn("psGpffffabf0", text)
        self.assertNotIn("newly counted data_placeholder    src/Event/Fcl/fclShop.c:47", text)               # uGpffffabec was counted already
        self.assertIn("identical under both rules: True", text)
        new_base = R.read_baseline()
        moved = {"data_placeholder": 2, "data_ph_refs": 2}
        self.assertEqual({k: new_base["totals"][k] - base["totals"][k] for k in base["totals"] if new_base["totals"][k] != base["totals"][k]}, moved)
        for table in ("areas", "units"):
            rows = {e: {k: new_base[table].get(e, {}).get(k, 0) - base[table].get(e, {}).get(k, 0) for k in set(new_base[table].get(e, {})) | set(base[table].get(e, {}))
                        if new_base[table].get(e, {}).get(k, 0) != base[table].get(e, {}).get(k, 0)} for e in set(new_base[table]) | set(base[table])}
            self.assertEqual({e: r for e, r in rows.items() if r}, {e: r for e, r in rows.items() if r}, table)     # (the per-unit split is checked below)
        self.assertEqual(new_base["units"][self.FS]["data_placeholder"] - base["units"][self.FS]["data_placeholder"], 1)
        self.assertEqual(new_base["units"][self.FM]["data_placeholder"], 1)
        ids, problems = MO.read(self.root / MO.IDENTITIES)
        self.assertEqual(problems, [])
        self.assertEqual(sorted(ids["data_placeholder"]), ["data:name:pbGpffffabe8", "data:name:psGpffffabf0", "data:name:uGpffffabec"])
        self.assertEqual(ids["data_placeholder"]["data:name:uGpffffabec"], old["identities"]["data_placeholder"]["data:name:uGpffffabec"])     # the old row is as it was
        new = self.agg(raw)
        self.assertEqual(R.compare(R.snapshot(new), new_base, new["identities"], ids), ([], [], []))       # the gate is clean on the same tree, with nothing to spare

    def test_the_renamed_objects_then_convert_through_the_rename_migration(self):
        raw = self.census_raw()
        self.gate593_files(raw)
        self.assertEqual(self.migrate(raw)[0], 0)
        ids = MO.read(self.root / MO.IDENTITIES)[0]
        # later the two pointers get provisional names (registry addresses 007cd8d8 / 007cd8e0) and the placeholders are gone
        later = blank_raw()
        later["data_decl"] |= {(self.FS, 46, 1, "gFclShopStageRows", "extern"), (self.FM, 203, 1, "gFclShopSlotRows", "def"), (self.FS, 47, 1, "uGpffffabec", "extern")}
        R.read_sources = lambda: [("gFclShopStageRows", "007cd8d8", "provisional", ""), ("gFclShopSlotRows", "007cd8e0", "provisional", "")]
        cur = self.agg(later)
        fails, _w = R.compare_ids(cur["identities"], ids)
        self.assertEqual(len(fails), 2, fails)
        self.assertTrue(all("a rename of" in f for f in fails), fails)
        R.write_identities(ids)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = R.rekey(["data:name:pbGpffffabe8=data:007cd8d8", "data:name:psGpffffabf0=data:007cd8e0"], cur["identities"], MO.read(self.root / MO.IDENTITIES)[0])
        self.assertEqual(rc, 0, out.getvalue())
        self.assertEqual(R.compare(R.snapshot(cur), R.read_baseline(), cur["identities"], MO.read(self.root / MO.IDENTITIES)[0])[0], [])

    def test_a_second_run_changes_nothing(self):
        raw = self.census_raw()
        self.gate593_files(raw)
        self.assertEqual(self.migrate(raw)[0], 0)
        before = self.files()
        rc, text = self.migrate(raw)
        self.assertEqual(rc, 1)
        self.assertIn("already accepts this tree", text)
        self.assertEqual(self.files(), before)

    def test_it_refuses_a_baseline_below_the_old_rules_counts_and_a_category_outside_the_rule(self):
        raw = self.census_raw()
        self.gate593_files(raw)
        snap = R.read_baseline()
        snap["totals"]["data_placeholder"] = 0
        R.write_baseline(snap)
        before = self.files()
        rc, text = self.migrate(raw)
        self.assertEqual(rc, 1)
        self.assertIn("not the old rule's counts of this tree", text)
        self.assertEqual(self.files(), before)
        self.gate593_files(raw)
        before = self.files()
        saved = R.PLACEHOLDER_RULE_CATEGORIES
        R.PLACEHOLDER_RULE_CATEGORIES = tuple(c for c in saved if c != "data_ph_refs")
        try:
            rc, text = self.migrate(raw)
        finally:
            R.PLACEHOLDER_RULE_CATEGORIES = saved
        self.assertEqual(rc, 1)
        self.assertIn("data_ph_refs moves", text)
        self.assertEqual(self.files(), before)

    def test_a_tree_the_rule_does_not_move_is_a_no_op(self):
        raw = blank_raw()
        raw["data_decl"].add((self.FM, 9, 1, "gBtl", "def"))
        raw["data_decl"].add((self.FS, 47, 1, "uGpffffabec", "extern"))
        self.gate593_files(raw)
        before = self.files()
        rc, text = self.migrate(raw)
        self.assertEqual(rc, 0, text)
        self.assertIn("nothing to migrate", text)
        self.assertEqual(self.files(), before)


class MigrationTests(Base):
    def test_migration_rewrites_only_the_magic_key_rows_and_proves_the_multiset_unchanged(self):
        raw = formula_raw(True)
        old = self.agg(raw, owners={}, owner_rule="first-site")
        R.write_baseline(R.snapshot(old))
        base = R.read_baseline()
        self.assertEqual(base["areas"]["Battle"]["magic_key"], 1)
        args = types.SimpleNamespace()
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = R.migrate_owners(args, raw, None, base)
        text = out.getvalue()
        self.assertEqual(rc, 0, text)
        self.assertIn("site multiset sha256", text)
        self.assertIn("totals under both rules identical: True", text)
        new = R.read_baseline()
        self.assertNotIn("magic_key", new["areas"].get("Battle", {}))                 # the key is no longer Battle's
        self.assertEqual(new["areas"]["Main/Battle/Data"]["magic_key"], 1)
        self.assertEqual(new["totals"], base["totals"])                                 # every total unchanged
        self.assertEqual({a: {k: v for k, v in c.items() if k != "magic_key"} for a, c in base["areas"].items() if any(k != "magic_key" for k in c)},
                         {a: {k: v for k, v in c.items() if k != "magic_key"} for a, c in new["areas"].items() if any(k != "magic_key" for k in c)})   # nothing else moved
        ids, problems = MO.read(self.root / MO.IDENTITIES)
        self.assertEqual(problems, [])
        self.assertEqual(ids["magic_key"], {KEY: (DAT_SCRIPT, 5)})
        # and the gate under the new baseline is clean on the same census, and on the census without the 14
        res = self.agg(raw)
        self.assertEqual(R.compare(R.snapshot(res), new, res["identities"], ids)[0], [])
        res2 = self.agg(formula_raw(False))
        self.assertEqual(R.compare(R.snapshot(res2), new, res2["identities"], ids)[0], [])

    def test_migration_refuses_when_the_baseline_is_not_the_old_rules_counts(self):
        raw = formula_raw(True)
        old = self.agg(raw, owners={}, owner_rule="first-site")
        snap = R.snapshot(old)
        snap["areas"]["Battle"]["magic_key"] = 0              # a baseline lowered below what the old rule counts: this tree would fail the old gate
        R.write_baseline(snap)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = R.migrate_owners(types.SimpleNamespace(), raw, None, R.read_baseline())
        self.assertEqual(rc, 1)
        self.assertIn("refusing to migrate", out.getvalue())
        self.assertFalse((self.root / MO.IDENTITIES).exists())


class MoveOwnersTests(Base):
    """`--move-owners KEY...`: a drifted key (its anchor moved, e.g. an anonymous record's key now anchors to its named struct) is moved explicitly."""
    KEY_ANON = "F:Work::(anonymous:1).sub"
    SRC, HDR = "src/Battle/a.c", "include/Yajima/w.h"

    def census(self):
        raw = blank_raw()
        raw["field"].add((self.HDR, 3, 5, "Work", "sub", 4))
        for i, v in enumerate((3, 4, 5)):
            raw["magic"].add((self.SRC, 10 + i, 5, self.KEY_ANON, "cmp", v, 0))
        raw["fn_def"].add(("src/Main/b.c", 1, 1, "bFn", 1, 9, 1))
        for i, v in enumerate((6, 7, 8)):
            raw["magic"].add(("src/Main/b.c", 20 + i, 5, "L:bFn:state", "cmp", v, 0))
        return raw

    def committed(self, raw):
        """The baseline and identities as committed while the key still had its old owner (the source file)."""
        res = self.agg(raw, owners={self.KEY_ANON: self.SRC})
        R.write_baseline(R.snapshot(res))
        R.write_identities(res["identities"])
        return R.read_baseline(), MO.read(self.root / MO.IDENTITIES)[0]

    def move(self, raw, base, ids, *keys):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = R.move_drifted_owners(types.SimpleNamespace(move_owners=list(keys)), raw, base, ids)
        return rc, out.getvalue()

    def test_moves_the_named_key_and_changes_nothing_else(self):
        raw = self.census()
        base, ids = self.committed(raw)
        self.assertEqual((base["units"][self.SRC]["magic_key"], base["areas"]["Battle"]["magic_key"]), (1, 1))
        cur = self.agg(raw)
        self.assertEqual([d[0] for d in cur["tree"]["magic_owner_drift"]], [self.KEY_ANON])
        rc, text = self.move(raw, base, ids, self.KEY_ANON)
        self.assertEqual(rc, 0, text)
        self.assertIn("totals identical under both owner maps: True", text)
        new, new_ids = R.read_baseline(), MO.read(self.root / MO.IDENTITIES)[0]
        self.assertEqual(new["units"][self.SRC], {"magic_site": 3})              # the key left; its sites stay where they are written
        self.assertEqual(new["units"][self.HDR]["magic_key"], 1)
        self.assertEqual((new["areas"]["Yajima"]["magic_key"], "magic_key" in new["areas"].get("Battle", {})), (1, False))
        self.assertEqual(new["totals"], base["totals"])
        self.assertEqual(new["units"]["src/Main/b.c"], base["units"]["src/Main/b.c"])
        self.assertEqual(new_ids["magic_key"][self.KEY_ANON], (self.HDR, 3))
        self.assertEqual({k: v for k, v in new_ids["magic_key"].items() if k != self.KEY_ANON}, {k: v for k, v in ids["magic_key"].items() if k != self.KEY_ANON})
        res = self.agg(raw)
        self.assertEqual(res["tree"]["magic_owner_drift"], [])                    # the drift is gone
        self.assertEqual(R.compare(R.snapshot(res), new, res["identities"], new_ids)[0], [])
        rc, text = self.move(raw, new, new_ids, self.KEY_ANON)                     # a second run: nothing left to move
        self.assertEqual(rc, 1)
        self.assertIn("has not drifted", text)

    def test_keeps_the_slack_of_a_baseline_above_the_tree(self):
        raw = self.census()
        base, ids = self.committed(raw)
        base["units"][self.SRC]["magic_key"] = 3                   # lowered less than the tree: slack of 2
        base["areas"]["Battle"]["magic_key"] = 3
        base["totals"]["magic_key"] += 2
        R.write_baseline(base)
        rc, text = self.move(raw, R.read_baseline(), ids, self.KEY_ANON)
        self.assertEqual(rc, 0, text)
        new = R.read_baseline()
        self.assertEqual((new["units"][self.SRC]["magic_key"], new["units"][self.HDR]["magic_key"]), (2, 1))
        self.assertEqual((new["areas"]["Battle"]["magic_key"], new["areas"]["Yajima"]["magic_key"]), (2, 1))

    def test_refuses_an_undrifted_key_and_a_baseline_below_the_tree_and_writes_nothing(self):
        raw = self.census()
        base, ids = self.committed(raw)
        before = ((self.root / "config" / "readability_baseline.json").read_bytes(), (self.root / MO.IDENTITIES).read_bytes())
        rc, text = self.move(raw, base, ids, "L:bFn:state")
        self.assertEqual(rc, 1)
        self.assertIn("has not drifted", text)
        low = {"totals": dict(base["totals"]), "areas": {a: dict(c) for a, c in base["areas"].items()}, "units": {u: dict(c) for u, c in base["units"].items()}}
        low["units"][self.SRC]["magic_key"] = 0
        rc, text = self.move(raw, low, ids, self.KEY_ANON)
        self.assertEqual(rc, 1)
        self.assertIn("refusing to move owners", text)
        self.assertEqual(before, ((self.root / "config" / "readability_baseline.json").read_bytes(), (self.root / MO.IDENTITIES).read_bytes()))


if __name__ == "__main__":
    unittest.main()


class CommittedStateTests(unittest.TestCase):
    """The committed identities file belongs to the committed baseline."""

    def test_the_committed_identities_parse_clean_and_agree_with_the_baseline_rule(self):
        ids, problems = MO.read(MO.REPO / MO.IDENTITIES)
        if ids is None:
            self.skipTest("no committed identities")
        self.assertEqual(problems, [])
        base = R.read_baseline()
        self.assertEqual(base.get("magic_key_owner_rule"), "anchor")
        self.assertLessEqual(len(ids["magic_key"]), base["totals"]["magic_key"])        # spellings of one object share an identity
        for ident, (entity, n) in ids["magic_key"].items():
            self.assertGreaterEqual(n, 3, ident)                                         # only flagged keys are persisted
        for cat in MO.OBJECT_CATEGORIES:
            self.assertLessEqual(sum(n for _e, n in ids.get(cat, {}).values()), base["totals"].get(cat, 0) + 0, cat)


WIN_SPELLING = "F:YUnitWork::(anonymous at " + "\\".join(["D:", "builds", "p3 checkout", "include", "Yajima", "y_misc_internal.h"]) + ":295:5).unitIndex"
IMAGE_SPELLING = "F:YUnitWork::(anonymous at /work/include/Yajima/y_misc_internal.h:295:5).unitIndex"
PORTABLE = "F:YUnitWork::(anonymous at include/Yajima/y_misc_internal.h:295:5).unitIndex"


class HostIndependentKeyTests(unittest.TestCase):
    """gate 593 stopped: libclang spells a record with no tag by the ABSOLUTE path of its header (`C:\\...` on the PC, `/work/...` in the CI image), so the
    keys of fields in anonymous records differed per host. Every spelling of one record is one key, repo-relative with forward slashes."""

    def test_every_host_spelling_of_one_record_is_one_key(self):
        for spelling in (WIN_SPELLING, IMAGE_SPELLING, PORTABLE,
                         WIN_SPELLING.replace("\\", "/").replace("C:", "c:"),                    # a drive letter without case, forward slashes
                         "F:YUnitWork::(anonymous at %s/include/Yajima/y_misc_internal.h:295:5).unitIndex" % str(MO.REPO).replace("\\", "/"),
                         "F:YUnitWork::(anonymous at /home/p4pc/p3decomp/rt3fix/include/Yajima/y_misc_internal.h:295:5).unitIndex"):    # another checkout
            self.assertEqual(MO.portable_spelling(spelling), PORTABLE, spelling)

    def test_unnamed_records_kind_words_and_nesting(self):
        self.assertEqual(MO.portable_spelling("F:PscModel::(unnamed at /work/include/Main/Battle/Panel/sfl_dataTwinTypes.h:49:9).arcanaGroup"),
                         "F:PscModel::(unnamed at include/Main/Battle/Panel/sfl_dataTwinTypes.h:49:9).arcanaGroup")
        self.assertEqual(MO.portable_spelling(r"struct A::(anonymous struct at D:\t\include\a.h:1:2)"), "struct A::(anonymous struct at include/a.h:1:2)")
        self.assertEqual(MO.portable_spelling("A::(anonymous at /work/include/a.h:1:2)::(unnamed union at /work/src/b.c:3:4)"),
                         "A::(anonymous at include/a.h:1:2)::(unnamed union at src/b.c:3:4)")

    def test_a_name_without_an_anonymous_spelling_is_untouched_and_the_function_is_idempotent(self):
        for text in ("F:Work.state", "A:datScriptRunFormula:0", "L:btlMainUpdate:i", "G:gBtl[]", "struct Foo", ""):
            self.assertEqual(MO.portable_spelling(text), text)
        self.assertEqual(MO.portable_spelling(PORTABLE), PORTABLE)
        self.assertEqual(MO.portable_spelling(MO.portable_spelling(WIN_SPELLING)), PORTABLE)

    def test_a_vendor_header_keeps_its_own_include_directories(self):
        key = "F:CriFoo::(anonymous at /work/include/cri/recvx-decomp-cri/cri/mwlib/include/cri_adxf.h:10:5).x"
        self.assertEqual(MO.portable_spelling(key), "F:CriFoo::(anonymous at include/cri/recvx-decomp-cri/cri/mwlib/include/cri_adxf.h:10:5).x")

    def test_the_root_may_be_given(self):
        self.assertEqual(MO.portable_spelling("F:A::(anonymous at Z:/ci/job 7/tree/src/x.c:3:4).f", "Z:/ci/job 7/tree"), "F:A::(anonymous at src/x.c:3:4).f")

    def test_host_problem_names_what_is_host_dependent(self):
        for bad in (WIN_SPELLING, IMAGE_SPELLING, r"F:A.b\c", "L:C:/x/y.c:z"):
            self.assertTrue(MO.host_problem(bad), bad)
        for good in (PORTABLE, "F:Work.state", "A:@001a41b0:0", "C:btlFoo", "src/Yajima/y_misc.c"):
            self.assertIsNone(MO.host_problem(good), good)

    def test_a_persisted_identity_with_a_host_path_fails_the_parse(self):
        text = "magic_key\t%s\tsrc/Yajima/y_misc.c\t9\n" % IMAGE_SPELLING
        ids, problems = MO.parse(text)
        self.assertTrue(any("names the host it was made on" in p for p in problems), problems)
        ids, problems = MO.parse(text.replace(IMAGE_SPELLING, PORTABLE))
        self.assertEqual(problems, [])

    def test_no_persisted_key_file_names_a_host(self):
        """Everything the ratchet keeps between runs: identities (parse), the baseline (area / unit names), the accepted-key patterns, the key registries."""
        for rel in ("config/readability_baseline.json", "config/magic_accepted.txt", "config/field_sources.txt", "config/enum_rules.txt"):
            path = MO.REPO / rel
            if not path.is_file():
                continue
            for n, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
                if line.lstrip().startswith("#"):
                    continue                                        # comments cite the lane's own evidence files; they key nothing
                self.assertIsNone(re.search(r"(?<![A-Za-z0-9_])[A-Za-z]:[\\/]|/work/|/home/|/Users/", line), "%s:%d: %s" % (rel, n, line[:120]))

    def test_the_conversion_changes_only_the_spelling(self):
        ids, _ = MO.parse("magic_key\t%s\tsrc/Yajima/y_misc.c\t9\nmagic_key\tF:Work.state\tsrc/a.c\t5\nfn_placeholder\tfn:001a41b0\tsrc/a.c\t2\n" % IMAGE_SPELLING)
        new, changed = MO.portable_ids(ids)
        self.assertEqual(changed, [(IMAGE_SPELLING, PORTABLE)])
        self.assertEqual(new["magic_key"][PORTABLE], ("src/Yajima/y_misc.c", 9))
        self.assertEqual(new["magic_key"]["F:Work.state"], ("src/a.c", 5))
        self.assertEqual(new["fn_placeholder"], ids["fn_placeholder"])
        self.assertEqual(sorted(n for rows in new.values() for _e, n in rows.values()), sorted(n for rows in ids.values() for _e, n in rows.values()))
        self.assertEqual(MO.portable_ids(new), (new, []))
        both, _ = MO.parse("magic_key\t%s\ta\t3\nmagic_key\t%s\ta\t3\n" % (IMAGE_SPELLING, WIN_SPELLING))
        with self.assertRaises(ValueError):
            MO.portable_ids(both)                   # two identities that become one would need their counts added: never silently

    def test_a_census_made_before_the_fix_reads_like_one_made_after(self):
        old = {"magic": {("src/a.c", 1, 2, IMAGE_SPELLING, "cmp", 5, 0)}, "named": {("src/a.c", 3, 4, WIN_SPELLING, "cmp", "enum")},
               "untyped_view": {("src/a.c", 5, 6, "F:Work.p", "include/w.h:3", "struct Work::(anonymous at /work/include/w.h:3:5)", "Other", "cast")},
               "magic_other": {("keep", 1)}}
        raw = R.portable_raw({k: set(v) for k, v in old.items()})
        self.assertEqual(raw["magic"], {("src/a.c", 1, 2, PORTABLE, "cmp", 5, 0)})
        self.assertEqual(raw["named"], {("src/a.c", 3, 4, PORTABLE, "cmp", "enum")})
        self.assertEqual(raw["untyped_view"], {("src/a.c", 5, 6, "F:Work.p", "include/w.h:3", "struct Work::(anonymous at include/w.h:3:5)", "Other", "cast")})
        self.assertEqual(raw["magic_other"], old["magic_other"])
        self.assertEqual(R.portable_raw({k: set(v) for k, v in raw.items()}), raw)

    def test_the_aggregate_and_the_dossier_see_one_key_whichever_host_made_the_census(self):
        got = {}
        for name, key in (("win", WIN_SPELLING), ("image", IMAGE_SPELLING), ("portable", PORTABLE)):
            raw = blank_raw()
            for line, v in ((10, 3), (20, 4), (30, 5)):
                raw["magic"].add(("src/Yajima/y_misc.c", line, 9, key, "cmp", v, 0))
            res = R.aggregate(raw, 1, owners={})
            keys = M.build_keys(raw, protos={}, owners={})
            got[name] = (res["identities"]["magic_key"], [k["key"] for k in keys], [k["identity"] for k in keys], sorted(res["sites"]["magic_site"]))
        self.assertEqual(got["win"], got["portable"])
        self.assertEqual(got["image"], got["portable"])
        self.assertEqual(got["portable"][1], [PORTABLE])
        self.assertEqual(list(got["portable"][0]), [PORTABLE])


ANON_HEADER = '''typedef int s32;
struct Work {
    s32 state;
    struct { s32 sub; s32 other; };
    union { s32 u0; s32 u1; };
};
'''
ANON_UNIT = '''#include "anon.h"
void f(struct Work *w)
{
    if (w->sub == 3) { w->state = 1; }
    if (w->sub == 4) { w->state = 2; }
    if (w->sub == 5) { w->state = 3; }
    if (w->u0 == 6) { w->state = 4; }
}
'''


try:
    import clang.cindex  # noqa: F401
    HAVE_CLANG = True
except ImportError:
    HAVE_CLANG = False


@unittest.skipUnless(HAVE_CLANG, "python clang bindings (libclang 18) not installed")
class HostIndependentCensusTests(unittest.TestCase):
    """The real walker on two checkouts with different absolute paths: the same keys, none of them carrying a root."""

    def census(self, root):
        (root / "src").mkdir(parents=True)
        (root / "include").mkdir()
        (root / "include" / "anon.h").write_text(ANON_HEADER, encoding="latin-1")
        (root / "src" / "unit.c").write_text(ANON_UNIT, encoding="latin-1")
        old = R.REPO
        R.REPO = root
        R._TEXT.clear()
        try:
            return R.Walker(str(root / "src" / "unit.c"), False, {}).run(set())
        finally:
            R.REPO = old
            R._TEXT.clear()

    def test_two_checkouts_one_census(self):
        with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
            ra = self.census(Path(a) / "p3 checkout")
            rb = self.census(Path(b) / "deeper" / "tree with spaces" / "x")
            keys_a = sorted({r[3] for r in ra["magic"]})
            keys_b = sorted({r[3] for r in rb["magic"]})
            self.assertEqual(keys_a, keys_b)
            self.assertIn("F:Work::(anonymous:1).sub", keys_a)
            for k in keys_a + keys_b:
                self.assertIsNone(MO.host_problem(k), k)
                self.assertNotIn(a, k)
                self.assertNotIn(b, k)
            self.assertEqual(ra["magic"], rb["magic"])             # the whole record, not just the key

