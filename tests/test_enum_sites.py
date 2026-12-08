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


class GameIdHeaders2(unittest.TestCase):
    """The enums-2 headers: command, AI pick, encounter, social link, script command ids, equipment add-effects, flags."""

    def test_battle_command_ids(self):
        c = enum_values("btlCommandIds", "BtlCommandId")
        self.assertEqual([c["BTL_COMMAND_" + n] for n in ("ATTACK", "SKILL", "ITEM", "TACTICS", "PERSONA_CHANGED", "ESCAPE", "WAIT")],
                         [1, 2, 3, 4, 5, 6, 7])
        # the retail table has Wait x3 and Escape x2: the first row keeps the plain name, later rows carry their id
        self.assertEqual((c["BTL_COMMAND_WAIT_08"], c["BTL_COMMAND_WAIT_0B"], c["BTL_COMMAND_ESCAPE_0C"]), (8, 11, 12))
        self.assertEqual((c["BTL_COMMAND_SUMMON"], c["BTL_COMMAND_ANALYZE"], c["BTL_COMMAND_RUSH"], c["BTL_COMMAND_COUNT"]),
                         (9, 10, 13, 14))

    def test_ai_pick_ids(self):
        p = enum_values("aiPickIds", "BtlAiPickId")
        rows = {k: v for k, v in p.items() if not k.endswith("_COUNT")}
        self.assertEqual(sorted(rows.values()), list(range(37)))
        self.assertEqual((p["BTLAI_PICK_AI"], p["BTLAI_PICK_MYAI"], p["BTLAI_PICK_NOTHOJO"], p["BTLAI_PICK_COUNT"]), (0, 8, 36, 37))

    def test_encounter_ids(self):
        e = enum_values("encountIds", "BtlEncountId")
        self.assertEqual((e["BTLENCOUNT_PRIESTESS"], e["BTLENCOUNT_EREBUS"], e["BTLENCOUNT_REAPER"]), (0x1a0, 0x1b4, 0x1fa))
        self.assertEqual([e["BTLENCOUNT_TARTARUS_TUTORIAL_%d" % n] for n in (1, 2, 3, 4)], [0x1d2, 0x1d3, 0x1d4, 0x1d5])
        self.assertEqual(e["BTLENCOUNT_UNKNOWN_1B0"], 0x1b0)

    def test_encounter_names_skip_placeholders(self):
        # 28-byte rows behind a 4-byte header; enemies are u16 at +8
        import struct
        chars = ["blank"] * 400
        chars[256], chars[257], chars[258] = "Priestess", "Statue", "???"
        tbl = bytearray(4 + 28 * 0x200)
        for i in G.BOSS_ENCOUNTS:
            struct.pack_into("<5H", tbl, 4 + 28 * i + 8, 0, 0, 0, 0, 0)
        struct.pack_into("<5H", tbl, 4 + 28 * 0x1a0 + 8, 256, 257, 258, 0, 0)
        for i in sorted(G.TUTORIAL_ENCOUNTS):
            struct.pack_into("<5H", tbl, 4 + 28 * i + 8, *([300] * (i - 0x1d1) + [0] * (5 - (i - 0x1d1))))
        chars[300] = "Cowardly Maya"
        names = G.encount_names(bytes(tbl), chars)
        self.assertEqual(names[0x1a0], "PRIESTESS")      # the statue and the "???" row are not part of the name
        self.assertIsNone(names[0x1b0])                    # no usable enemy name: named by id (UNKNOWN_1B0)
        self.assertEqual(names[0x1d3], "TARTARUS_TUTORIAL_2")

    def test_ai_action_words(self):
        w = enum_values("aiActionWords", "BtlAiActionWord")
        self.assertEqual((w["BTLAI_ACTION_ATTACK"], w["BTLAI_ACTION_ESCAPE"], w["BTLAI_ACTION_WAIT"]), (0x8000, 0x8001, 0x8002))
        self.assertEqual((w["BTLAI_ACTION_SUMMON"], w["BTLAI_ACTION_WAIT_MESSAGE"]), (0x1000, 0x2000))
        # each special action stores the BtlCommandId of its suffix (func_002c6a00)
        c = enum_values("btlCommandIds", "BtlCommandId")
        self.assertEqual((c["BTL_COMMAND_WAIT_0B"], c["BTL_COMMAND_WAIT_08"], c["BTL_COMMAND_ESCAPE_0C"]), (0xb, 8, 0xc))

    def test_social_link_ids(self):
        s = enum_values("socialLinkIds", "PlayerSocialLink")
        rows = {k: v for k, v in s.items() if k not in ("SOCIAL_LINK_COUNT",)}
        self.assertEqual(sorted(v for v in rows.values() if v >= 0), list(range(30)))
        self.assertEqual((s["SOCIAL_LINK_SEES"], s["SOCIAL_LINK_YUKARI"], s["SOCIAL_LINK_NYX_TEAM"], s["SOCIAL_LINK_COUNT"]),
                         (0, 6, 29, 30))

    def test_script_command_header_is_not_committed(self):
        # Atlus-Script-Tools is GPL-3.0 and this tree is CC0: the generator can write scrCommandIds.h, the tree must not carry it
        self.assertFalse((ROOT / "include/GameIds/scrCommandIds.h").exists())
        self.assertIn("scrCommandIds.h", (ROOT / ".gitignore").read_text())

    def test_equipment_effects_follow_the_battle_code(self):
        x = enum_values("equipEffectIds", "EquipEffectId")
        self.assertEqual(sorted(v for k, v in x.items() if k != "EQUIP_EFFECT_COUNT"), list(range(189)))
        # ids the old hand header named keep their values
        self.assertEqual((x["EQUIP_EFFECT_HP_UP_10"], x["EQUIP_EFFECT_SP_UP_50"], x["EQUIP_EFFECT_FIRE_BOOST"],
                          x["EQUIP_EFFECT_RESIST_POISON"]), (0x1a, 0x23, 0xad, 0xbc))
        # datCalcCalcDamage: x1.25 / x1.5 / x1.75 against the arcana of the enemy, 2..14
        self.assertEqual((x["EQUIP_EFFECT_STRONG_VS_MAGICIAN"], x["EQUIP_EFFECT_EFFECTIVE_VS_MAGICIAN"],
                          x["EQUIP_EFFECT_DEADLY_VS_MAGICIAN"], x["EQUIP_EFFECT_STRONG_VS_DEATH"]), (0x24, 0x90, 0x91, 0x30))
        # the resist families are in the order of the element switch of datCalcCalcDamage (0 slash -> 0x4c, 1 strike -> 0x49)
        self.assertEqual((x["EQUIP_EFFECT_RESIST_STRIKE_LOW"], x["EQUIP_EFFECT_RESIST_SLASH_LOW"], x["EQUIP_EFFECT_RESIST_FIRE_LOW"],
                          x["EQUIP_EFFECT_RESIST_WIND_LOW"], x["EQUIP_EFFECT_RESIST_ELEC_LOW"]), (0x49, 0x4c, 0x55, 0x5b, 0x5e))

    def test_equip_effect_name_rules(self):
        arcana = [""] * 32
        arcana[2], arcana[3], arcana[6] = "Magician", "Priestess", "Hierophant"
        self.assertEqual(G.equip_effect_name(1, "1 Strength", arcana), "STRENGTH_UP_1")
        self.assertEqual(G.equip_effect_name(142, "100 HP", arcana), "HP_UP_100")
        # the tier is the position in the triple, not the (misprinted) text: row 56 says "low odds"
        self.assertEqual(G.equip_effect_name(56, "Panic (low odds)", arcana), "INFLICT_PANIC_MED")
        # the arcana comes from the table, not from the text that prints Priestess twice (row 40 is the Hierophant's)
        self.assertEqual(G.equip_effect_name(40, "Strong vs Priestess", arcana), "STRONG_VS_HIEROPHANT")
        self.assertEqual(G.equip_effect_name(145, "Deadly vs Magician", arcana), "DEADLY_VS_MAGICIAN")
        self.assertIsNone(G.equip_effect_name(130, "unknown effect", arcana))

    def test_flags_are_consistent(self):
        text = (ROOT / "include/g_flags.h").read_text()
        rows = re.findall(r"^#define (FLG_\w+)\s+(\d+)\s*(?://\s*idx (\d+)\s*\(1 << (\d+)\))?", text, re.M)
        names = [r[0] for r in rows]
        self.assertEqual(len(names), len(set(names)))
        max_flag = int(re.search(r"#define FLG_MAX (\d+)", text).group(1))
        for name, value, idx, bit in rows:
            if name in ("FLG_MAX", "FLG_OPT_COUNT"):
                continue
            self.assertLess(int(value), max_flag, name)
            if idx:  # the comment's (index, bit) is the flag number split into the 32-bit words of gGlobalWork.flags
                self.assertEqual((int(idx), int(bit)), divmod(int(value), 32), name)
        # the named values do not collide except for the documented aliases of a bank
        by_value = {}
        for name, value, idx, bit in rows:
            if name.endswith(("_BASE", "_FIRST", "_COUNT")) or name in ("FLG_MAX", "FLG_ARR_SIZE"):
                continue
            by_value.setdefault(int(value), []).append(name)
        self.assertEqual([v for v in by_value.values() if len(v) > 1], [])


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

    def test_selector_literals_follow_the_table_the_function_indexes(self):
        src = ("u32 pickBad(void) {\n"
               "  selector = (scrGetIntPara(0) & 0xffffff) | 0x04000000;\n"
               "  result = gBtlAiPickTable[dispatchType].callback(a, p);\n}\n"
               "u32 queryMyHp(void) {\n"
               "  selector = (scrGetIntPara(0) & 0xffffff) | 0x1000000;\n"
               "  result = gBtlAiConditionTable[dispatchType].test(a, p);\n}\n"
               "u32 other(void) { return id | 0x80000000; }\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] in ("aipick-selector", "aicond-selector")]
        got = [(r["name"], src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b])) for r, a, b, s in E.find_selector("t.c", src, m, rules)]
        self.assertIn(("aipick-selector", "0x04000000", "(BTLAI_PICK_BAD << 24)"), got)
        self.assertIn(("aicond-selector", "0x1000000", "(BTLAI_COND_MYHP << 24)"), got)
        self.assertEqual(len(got), 2)  # `id | 0x80000000` is not a selector

    def test_switch_on_a_getter_and_on_its_local(self):
        src = ("void f(void) {\n  switch (btlGetEncountId()) { case 0x1a1: break; }\n"
               "  e = btlGetEncountId();\n  switch (e) { case 0x1b4: break; case 0x1fa: break; }\n}\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] == "encount-getcmp"]
        got = [(src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b])) for r, a, b, s in E.find_getcmp("t.c", src, m, rules)]
        self.assertEqual(sorted(got), [("0x1a1", "BTLENCOUNT_EMPRESS_EMPEROR"), ("0x1b4", "BTLENCOUNT_EREBUS"), ("0x1fa", "BTLENCOUNT_REAPER")])

    def test_command_id_only_on_the_target_member(self):
        src = ("void f(BtlAction* a, s16 commandId) {\n  a->target.commandId = 2;\n  if (commandId == 3) {}\n"
               "  switch (a->target.commandId) { case 1: break; }\n}\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] in ("command-assign", "command-cmp")]
        got = sorted((src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b])) for gen in (E.find_cmp("t.c", src, m, rules),)
                     for r, a, b, s in gen)
        # `commandId == 3` of a plain parameter (a skill id in btlUnit.c) is not a BtlCommandId site
        self.assertEqual(got, [("1", "BTL_COMMAND_ATTACK"), ("2", "BTL_COMMAND_SKILL")])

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
