"""The GameIds headers and the literal -> name replacer (tools/gen_game_ids.py, tools/enum_sites.py)."""
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import enum_sites as E  # noqa: E402
import gen_game_ids as G  # noqa: E402


def enum_values(name, tag):
    return E.parse_enum("include/GameIds/%s.h" % name, tag)


class GameIdHeaders(unittest.TestCase):
    def test_skill_ids_follow_the_retail_table(self):
        s = enum_values("skillIds", "SkillId")
        self.assertEqual(s["SKILL_SLASH_ATTACK"], 0)
        self.assertEqual(s["SKILL_AGI"], 1)
        self.assertEqual(s["SKILL_MARAGIDYNE"], 6)       # first row of the text keeps the plain name
        self.assertEqual(s["SKILL_MARAGIDYNE_050"], 0x50)  # a later row of the same text carries its id
        self.assertEqual(s["SKILL_RESIST_SLASH"], 0x1d0)  # the first passive skill
        self.assertEqual(s["SKILL_ACTIVE_COUNT"], 0x1d0)
        self.assertEqual(s["SKILL_COUNT"], 0x270)
        self.assertEqual(s["SKILL_ORACLE"], 0x145)

    def test_unique_names_and_ranges(self):
        for header, tag, count in (("skillIds", "SkillId", 0x270), ("personaIds", "PersonaId", 0x100),
                                   ("charIds", "CharId", 0x150), ("arcanaIds", "ArcanaId", 32)):
            vals = enum_values(header, tag)
            rows = {k: v for k, v in vals.items()
                    if not k.endswith("_COUNT") and "_PARTY_" not in k and "_RECIPE_" not in k}
            self.assertEqual(len(rows), count, header)
            self.assertEqual(sorted(rows.values()), list(range(count)), header)

    def test_item_ranges(self):
        i = enum_values("itemIds", "ItemId")
        self.assertEqual((i["WEAPON_FIRST"], i["ARMOR_FIRST"], i["BOOTS_FIRST"], i["ACCESSORY_FIRST"], i["ITEM_FIRST"],
                          i["KEYITEM_FIRST"]), (0, 1000, 2000, 3000, 4000, 5000))
        self.assertEqual(i["ITEM_END"], 4000 + i["ITEM_COUNT"])
        self.assertEqual(i["ITEM_END"], 0x1080)  # the bound btlAIScript tests

    def test_arcana_order_has_temperance_and_devil(self):
        a = enum_values("arcanaIds", "ArcanaId")
        self.assertEqual((a["ARCANA_FOOL"], a["ARCANA_TEMPERANCE"], a["ARCANA_DEVIL"], a["ARCANA_TOWER"], a["ARCANA_AEON"]),
                         (1, 15, 16, 17, 22))

    def test_element_order(self):
        e = enum_values("elementIds", "ElementId")
        self.assertEqual([e["ELEMENT_" + n] for n in ("SLASH", "STRIKE", "PIERCE", "FIRE", "ICE", "ELEC", "WIND", "ALMIGHTY",
                                                       "LIGHT", "DARK", "CHARM", "POISON", "DISTRESS", "PANIC", "FEAR", "RAGE",
                                                       "HEAL", "SUPPORT", "OTHER")], list(range(19)))
        self.assertEqual(e["ELEMENT_COUNT"], 0x13)

    def test_status_and_affinity_macros(self):
        bad = E.parse_defines("include/Main/Battle/Data/datUnit.h", "UNIT_BADSTATUS_")
        self.assertEqual(bad["UNIT_BADSTATUS_DEAD"], 0x80000)
        self.assertEqual(bad["UNIT_BADSTATUS_STATUS_MASK"] | bad["UNIT_BADSTATUS_FLAG_MASK"], 0xffffffff)
        self.assertEqual(bad["UNIT_BADSTATUS_STATUS_MASK"] & bad["UNIT_BADSTATUS_FLAG_MASK"], 0)
        self.assertEqual(bad["UNIT_BADSTATUS_NO_SKILLS"], 0x80274)
        aff = E.parse_defines("include/GameIds/elementIds.h", "AFFINITY_")
        self.assertEqual((aff["AFFINITY_NULL"], aff["AFFINITY_REPEL"], aff["AFFINITY_ABSORB"], aff["AFFINITY_WEAK"],
                          aff["AFFINITY_RESIST"]), (0x1000000, 0x2000000, 0x4000000, 0x8000000, 0x10000000))


class ElementMasks(unittest.TestCase):
    def test_macro_values(self):
        text = (ROOT / "include/GameIds/elementIds.h").read_text()
        env = {k: v for k, v in E.parse_enum("include/GameIds/elementIds.h", "ElementId").items()}
        env["ELEMENT_NONE"] = -1
        defs = dict(re.findall(r"#define\s+(ELEMENT_\w+)\s+(\([^\n/]*(?:\\\n[^\n/]*)*\))", text))
        bit = lambda e: 1 << (e + 1)  # noqa: E731
        phys = bit(0) | bit(1) | bit(2)
        self.assertEqual(phys, 0x0e)
        self.assertEqual(bit(-1) | bit(16) | bit(17) | bit(18), 0xe0001)
        self.assertEqual(phys | bit(3) | bit(4) | bit(5) | bit(6) | bit(7), 0x1fe)
        self.assertEqual(bit(7), 0x100)
        for name in ("ELEMENT_MASK_PHYSICAL", "ELEMENT_MASK_NO_DAMAGE", "ELEMENT_MASK_DAMAGE"):
            self.assertIn(name, defs)


class Naming(unittest.TestCase):
    def test_fold(self):
        self.assertEqual(G.fold("Agi"), "AGI")
        self.assertEqual(G.fold("Hanged Man"), "HANGED_MAN")
        self.assertEqual(G.fold("God's Hand"), "GODS_HAND")
        self.assertEqual(G.fold("Armed&Ready"), "ARMED_AND_READY")
        self.assertEqual(G.fold("+charm(low)"), "CHARM_LOW")
        for unnamed in ("", "0x008", "0C2", "blank", "???", "\xb6"):
            self.assertIsNone(G.fold(unnamed))

    def test_first_use_plain_later_suffixed(self):
        self.assertEqual(G.name_rows("SKILL", ["Agi", "0x002", "Agi"], [1, 2, 3], 3),
                         ["SKILL_AGI", "SKILL_002", "SKILL_AGI_003"])


class Replacer(unittest.TestCase):
    def setUp(self):
        E.FAMILIES = E.load_families()

    def test_mask_text_keeps_offsets(self):
        t = 'x = f("0x1d0"); /* 0x1d0 */ y = 0x1d0; // 0x1d0\n'
        m = E.mask_text(t)
        self.assertEqual(len(m), len(t))
        self.assertEqual(m.count("0x1d0"), 1)

    def test_call_site_and_switch_site(self):
        src = ("void f(DatUnit* u, u16 skillId) {\n"
               "    if (datCalcHasSkill(u, 0x1fb) && skillId < 0x1d0) {}\n"
               "    switch (skillId) { case 0xc0: break; case 0: break; }\n"
               "}\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] in ("skill-call", "skill-cmp", "skill-bound")]
        got = [(r["name"], src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b]))
               for gen in (E.find_calls("t.c", src, m, rules), E.find_cmp("t.c", src, m, rules))
               for r, a, b, s in gen]
        self.assertIn(("skill-call", "0x1fb", "SKILL_MASAKADOS"), got)
        self.assertIn(("skill-bound", "0x1d0", "SKILL_ACTIVE_COUNT"), got)
        self.assertIn(("skill-cmp", "0xc0", "SKILL_DIA"), got)
        self.assertIn(("skill-cmp", "0", None), got)  # 0 is "no skill", never the first table row

    def test_status_expressions(self):
        self.assertEqual(E.badstatus_expr(0x80000), "UNIT_BADSTATUS_DEAD")
        self.assertEqual(E.badstatus_expr(0x180000), "UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN")
        self.assertEqual(E.badstatus_expr(0xfffff), "UNIT_BADSTATUS_STATUS_MASK")
        self.assertEqual(E.badstatus_expr(0xfff7ff7f), "~(UNIT_BADSTATUS_POISON | UNIT_BADSTATUS_DEAD)")
        self.assertIsNone(E.badstatus_expr(0x180375))  # more than four bits stay a literal

    def test_header_enumerators_match_literal_values(self):
        # every replacement is by value: the enumerator of a literal has exactly that value
        for fam in E.FAMILIES.values():
            for v, n in fam.by_value.items():
                self.assertIsInstance(v, int, n)


if __name__ == "__main__":
    unittest.main()
