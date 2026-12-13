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
                    if not k.endswith("_COUNT") and not k.endswith("_RANGE_END") and "_PARTY_" not in k and "_RECIPE_" not in k}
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

    def test_camp_config_field_rules_still_only_name_confirm(self):
        family = E.FAMILIES["campconfigrow"]
        self.assertEqual(family.all_names["CAMP_CONFIG_ROW_AUTO_ADVANCE"], 2)
        self.assertEqual(family.all_names["CAMP_CONFIG_ROW_BATTLE_WHEEL_DIRECTION"], 5)
        src = "if (work->configRow == 2 || work->configRow == 7) work->configRow = 5;"
        rules = [r for r in E.RULES if r["name"] in ("campconfigrow-cmp", "campconfigrow-assign")]
        got = {s: E.replacement(r, r["family"], r["kind"], s)
               for r, a, b, s in E.find_cmp("src/Camp/_h_camp_system.c", src, E.mask_text(src), rules)}
        self.assertEqual(got, {"2": None, "5": None, "7": "CAMP_CONFIG_ROW_CONFIRM"})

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

    def test_pair_minor_covers_the_block_majors_and_the_local_copies_of_the_major(self):
        # R5-E2: the Tartarus blocks share FldMinorIdBlock, major 39 has FldMinorIdAbyss, the Answer's mall (5) reuses the mall minors;
        # `major` / `mapMajor` / `fldMajor` are the locals the field helpers copy MtScene::fldMajorId into; the negated pair `!= X || != N` is the same pair
        src = ("void f(s32 major, MtScene* scene) {\n"
               "    if ((major == FLD_MAJOR_ADAMAH && scene->fldMinorId == 0x33) || (mapMajor == FLD_MAJOR_ABYSS_OF_TIME && minorId == 3) ||\n"
               "        (majorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL && minorId == 3) || (majorId == FLD_MAJOR_THEBEL && minorId == 7) ||\n"
               "        (50 == scene->fldMinorId && FLD_MAJOR_ANSWER_DUNGEON_47 == fldMajorId) || (xmajor == FLD_MAJOR_ADAMAH && minorId == 50) ||\n"
               "        (fldMajor == FLD_MAJOR_ADAMAH && scene->fldMinorId == 0x34) || (fldMajor != FLD_MAJOR_ABYSS_OF_TIME || scene->fldMinorId != 2)) {}\n}\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] == "fldminor-pair"]
        got = sorted((src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b])) for r, a, b, s in E.find_pairminor("t.c", src, m, rules))
        self.assertEqual(got, [("0x33", "FLD_MINOR_BLOCK_FIXED_51"), ("0x34", "FLD_MINOR_BLOCK_FIXED_52"), ("2", "FLD_MINOR_ABYSS_OF_TIME_02"),
                               ("3", "FLD_MINOR_ABYSS_OF_TIME_03"), ("3", "FLD_MINOR_PAULOWNIA_MALL_VELVET_ROOM"), ("7", None)])   # 50 == fldMinorId (reversed with a leading constant) is not a pair form; `xmajor` is another variable
        self.assertEqual(E.FAMILIES["minor_block"].name_of(51), "FLD_MINOR_BLOCK_FIXED_51")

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

    def test_a_subscripted_member_is_a_site_of_its_member_name(self):
        # `a->target.commandId[2] == 3` compares one element of a member array: find_cmp reads `names:` through one subscript
        src = ("void f(BtlAction* a, s16 commandId) {\n  if (a->target.commandId[2] == 3) {}\n"
               "  switch (a->target.commandId) { case 1: break; }\n  if (a->target.other[2] == 3) {}\n}\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] in ("command-assign", "command-cmp")]
        got = sorted((src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b])) for gen in (E.find_cmp("t.c", src, m, rules),)
                     for r, a, b, s in gen)
        self.assertEqual(got, [("1", "BTL_COMMAND_ATTACK"), ("3", "BTL_COMMAND_ITEM")])

    def test_status_expressions(self):
        self.assertEqual(E.badstatus_expr(0x80000), "UNIT_BADSTATUS_DEAD")
        self.assertEqual(E.badstatus_expr(0x180000), "UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN")
        self.assertEqual(E.badstatus_expr(0xfffff), "UNIT_BADSTATUS_STATUS_MASK")
        self.assertEqual(E.badstatus_expr(0xfff7ff7f), "~(UNIT_BADSTATUS_POISON | UNIT_BADSTATUS_DEAD)")
        self.assertIsNone(E.badstatus_expr(0x180375))  # more than four bits stay a literal

    def test_flag_bits_are_replaced_in_the_named_receivers_and_functions_only(self):
        src = ("s32 fclCombineConfirmUpdate(FclSelection* selection) {\n"
               "  selection->flags |= 4;\n  selection->flags &= ~4;\n  if ((selection->flags & 8) != 0) {}\n"
               "  if ((selection->fusion.flags & 2) != 0) {}\n  flags &= 0xfffeffff;\n}\n"
               "void other(FclList* work) { work->flags |= 1; work->flags &= 0xfffeffff; }\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] in ("fclconfirm-bits", "fcllist-bits", "fclresult-bits")]
        got = []
        for r, a, b, s in E.find_flagbits("src/Event/Fcl/fclCombineList.c", src, m, rules):
            if r.get("func") and not any(x <= a < y for x, y in E.func_ranges(m, r["func"])):
                continue
            got.append((r["name"], src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b])))
        self.assertIn(("fclconfirm-bits", "4", "FCL_CONFIRM_LEVEL_NOTICE"), got)
        self.assertIn(("fclconfirm-bits", "8", "FCL_CONFIRM_OWNED_NOTICE"), got)
        self.assertIn(("fclresult-bits", "2", "FCL_RESULT_ABOVE_LEVEL"), got)
        # the inverted mask of a clear is the bit of the picker's draw pass, and only inside the picker's functions
        self.assertEqual([g for g in got if g[0] == "fcllist-bits"], [])
        self.assertEqual(sorted(g[1] for g in got if g[0] == "fclconfirm-bits"), ["4", "4", "8"])

    def test_invert_width_long_spelling_and_compose_limit(self):
        """r5erev-e1: `invert: 8 | 16 | 32` names the clear masks of a narrow field and the long `x = x & MASK` spelling; `compose: N` raises the OR limit."""
        E.FAMILIES["t-inv"] = E.Family("t-inv", {"T_A": 1, "T_B": 2, "T_C": 4, "T_D": 8, "T_E": 0x10, "T_F": 0x20}, "t.h", compose=5)
        self.addCleanup(E.FAMILIES.pop, "t-inv", None)
        rule = dict(kind="flagbits", family="t-inv", member="flags", invert=8)
        self.assertEqual(E.replacement(rule, "t-inv", "flagbits", "0xdf"), "~T_F")                       # u8 `&= 0xdf` clears 0x20
        self.assertEqual(E.replacement(rule, "t-inv", "flagbits", "0xee"), "~(T_A | T_E)")               # 0xee = ~0x11
        self.assertEqual(E.replacement(dict(rule, invert=16), "t-inv", "flagbits", "0xfffe"), "~T_A")    # u16
        self.assertIsNone(E.replacement(rule, "t-inv", "flagbits", "0xc0"))                              # ~0xc0 = 6 bits: above compose: 5, stays a literal
        self.assertEqual(E.replacement(rule, "t-inv", "flagbits", "0xd4"), "~(T_A | T_B | T_D | T_F)")  # 4 parts: above the default limit 3, inside compose: 5
        src = "void f(void) {\n  packet->flags &= 0xdf;\n  gBtl->flags = gBtl->flags & 0xfffeffff;\n  packet->flags = packet->flags & 0xdf;\n}\n"
        m = E.mask_text(src)
        r = dict(rule, name="t", recv=None)
        got = [(src[a:b], x["invert"]) for x, a, b, _ in E.find_flagbits("src/Battle/x.c", src, m, [r])]
        self.assertEqual(sorted(got), [("0xdf", 0), ("0xdf", 8), ("0xfffeffff", 0)])   # u8: only the compound clear is a clear mask; the RHS literals keep their positive reading (0 = not inverted)
        r32 = dict(r, invert=32)
        got = sorted((src[a:b], x["invert"]) for x, a, b, _ in E.find_flagbits("src/Battle/x.c", src, m, [r32]))
        self.assertEqual(sorted(got), [("0xdf", 32), ("0xdf", 32), ("0xfffeffff", 32)])  # u32 (width 32 reads both spellings as clears): `&=` and `x = x & MASK` are clears

    def test_inverted_flag_masks_and_u_suffix_states(self):
        self.assertEqual(E.replacement(dict(kind="flagbits", invert=True), "fcllist", "flagbits", "0xfffeffff"), "~FCL_LIST_DRAW_FRONT")
        src = ("NmCallback fclCombineSpreadNodeUpdate(NmContext* c, NmNode* n) {\n"
               "  switch (work->state) { case 3: work->state = 4U; case 4: break; }\n}\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] in ("fclspreadstate-cmp", "fclspreadstate-assign")]
        got = sorted((src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b]))
                     for r, a, b, s in E.find_cmp("src/Event/Fcl/fclCombine.c", src, m, rules))
        self.assertEqual(got, [("3", "FCL_SPREAD_STATE_INGREDIENT_PICK_START"), ("4", "FCL_SPREAD_STATE_INGREDIENT_PICK"),
                               ("4U", "FCL_SPREAD_STATE_INGREDIENT_PICK")])

    def test_returns_and_call_argument_patterns(self):
        src = ("u32 fclCombineFuseNormal(void) { if (x) { return 2; } return 0; }\n"
               "u32 notFuse(void) { return 2; }\n"
               "void g(void) { FUN_003c5240(gFclCombineContext, 6, &d, 0, 2); FUN_003c5240((NmContext*)res, 1, &d, 0, 0); }\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] in ("fclfuse-ret", "fclnode-call")]
        got = []
        for gen in (E.find_returns("src/Event/Fcl/fclCombineMisc.c", src, m, rules), E.find_calls("src/Event/Fcl/fclCombine.c", src, m, rules)):
            for r, a, b, s in gen:
                if r.get("func") and not any(x <= a < y for x, y in E.func_ranges(m, r["func"])):
                    continue
                got.append((r["name"], src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b])))
        self.assertIn(("fclfuse-ret", "2", "FCL_FUSE_SPECIAL"), got)
        self.assertIn(("fclfuse-ret", "0", "FCL_FUSE_NONE"), got)
        self.assertEqual(len([g for g in got if g[0] == "fclfuse-ret"]), 2)  # not the return of an unrelated function
        # only the call on the fusion screen's context is a node id (the other one creates a resource node)
        self.assertEqual([g for g in got if g[0] == "fclnode-call"], [("fclnode-call", "6", "FCL_NODE_LOAD")])

    def test_new_id_headers(self):
        FCL = "include/Event/Fcl/fclCombineIds.h"
        msg = E.parse_enum(FCL, "FclCombineMessage")
        self.assertEqual((msg["FCL_COMBINE_MSG_SELECT_YES_NO"], msg["FCL_COMBINE_MSG_WILD_CARD"], msg["FCL_COMBINE_MSG_ARRIVAL_LAST"],
                          msg["FCL_COMBINE_MSG_HELP_8"], msg["FCL_COMBINE_MSG_LINK_PROMPT_LV10"], msg["FCL_COMBINE_MSG_LINK_PROMPT_NONE"]),
                         (0, 15, 58, 67, 77, 78))
        # the arrival lines are the 38 records 21..58, the prompts 68..77 (+ 78 for "no link"), HELP 59..67
        self.assertEqual(msg["FCL_COMBINE_MSG_ARRIVAL_LAST"] - msg["FCL_COMBINE_MSG_ARRIVAL_FIRST"] + 1, 38)
        spread = E.parse_enum(FCL, "FclCombineSpread")
        self.assertEqual([spread["FCL_SPREAD_" + n] + 2 for n in ("NORMAL", "TRIANGLE", "CROSS", "PENTAGON", "HEXAGON")], [2, 3, 4, 5, 6])
        self.assertEqual(sorted(E.parse_enum(FCL, "FclCombineSpreadState").values()), list(range(1, 40)))
        self.assertEqual(sorted(E.parse_enum(FCL, "FclCombineState").values()), list(range(1, 18)))
        # the flag macros are single bits, one family each
        for prefix in ("FCL_LIST_", "FCL_CONFIRM_", "FCL_COMBINE_MAIN_", "FCL_RESULT_", "FCL_SESSION_"):
            for name, v in E.parse_defines(FCL, prefix).items():
                self.assertEqual(bin(v).count("1"), 1, name)
        # calendar: slot 0 is a real slot, the moon enum has the quarter / full-moon values the draw code tests
        t = E.parse_enum("include/datCalendar.h", "CalendarTime")
        self.assertEqual((t["CALENDAR_TIME_SOUCHOU"], t["CALENDAR_TIME_DARK_HOUR"]), (0, 8))
        moon = E.parse_enum("include/datCalendar.h", "MoonPhases")
        self.assertEqual((moon["MOON_PHASE_FIRST_QUARTER"], moon["MOON_PHASE_FULL_MOON"], moon["MOON_PHASE_LAST_QUARTER"],
                          moon["MOON_PHASE_NEW_MOON"]), (6, 14, 22, 29))
        cond = E.parse_enum("include/datCalendarCondition.h", "CalendarCondition")
        self.assertEqual((cond["CALENDAR_COND_MONTH_START_OFFSET_AND_DAY"], cond["CALENDAR_COND_SATURDAY"], cond["CALENDAR_COND_HOLIDAY_OR_SUNDAY"],
                          cond["CALENDAR_COND_NOT_SUNDAY"]), (0, 7, 100, 101))
        aiges = E.parse_enum("include/datCalendar.h", "CalendarAigesState")
        self.assertEqual((aiges["CLND_AIGES_STATE_STOP_DELAY"], aiges["CLND_AIGES_STATE_DEBUG_BROWSER"]), (8, 10))
        # social: the Shuffle Time card types follow the retail debug strings, the event kinds are the eight of comuEventExecStep
        self.assertEqual(sorted(E.parse_enum("include/Main/Social/sfl_ids.h", "SflCardType").values()), [0, 1, 2])
        self.assertEqual(sorted(E.parse_enum("include/comuSasoiData.h", "ComuEventKind").values()), list(range(8)))
        self.assertEqual(sorted(E.parse_enum("include/comuSasoiData.h", "ComuEventState").values()), list(range(4)))

    def test_event_and_editor_id_headers(self):
        EVT, EVTM = "include/Event/mt_evtIds.h", "include/Event/mt_evtMenuIds.h"
        # the node kinds are the 51 rows of the label table: contiguous, the same count as gEvtMenuLabelRows / gEvtNodeOffsetParts
        kinds = E.parse_enum(EVT, "EvtNodeKind")
        self.assertEqual(sorted(v for k, v in kinds.items() if not k.endswith("_COUNT")), list(range(51)))
        self.assertEqual(kinds["EVT_NODE_KIND_COUNT"], 51)
        menu = (ROOT / "src/Event/mt_evtMenu.c").read_text(errors="replace")
        self.assertIn("EvtMenuLabelRow gEvtMenuLabelRows[51]", menu)
        # unit modes follow sUnitModeNames (11), custom event kinds gEvtCEventModeNames (14), the column kinds the 30-entry width table
        self.assertEqual(sorted(E.parse_enum(EVT, "EvtUnitMode").values()), list(range(11)))
        self.assertEqual(sorted(E.parse_enum(EVT, "EvtCustomEventKind").values()), list(range(14)))
        fields = E.parse_enum(EVTM, "EvtFieldKind")
        self.assertEqual(sorted(v for k, v in fields.items() if not k.endswith("_COUNT")), list(range(30)))
        self.assertIn("sLabelPartWidth[30]", menu)
        # the pages are slot ids of the 0x30-entry tables (evtMenuUpdateState asserts menuId < 0x30); 18..20 and 22 are null slots
        pages = E.parse_enum(EVTM, "EvtMenuPage")
        named = sorted(v for k, v in pages.items() if not k.endswith("_COUNT"))
        self.assertEqual(named, [v for v in range(48) if v not in (18, 19, 20, 22)])
        self.assertEqual(pages["EVT_MENU_PAGE_COUNT"], 0x30)
        # the pool ids index gEvtAllocationPoolBytes[13]; the flag macros are single bits
        pools = E.parse_enum(EVT, "EvtPool")
        self.assertEqual(sorted(v for k, v in pools.items() if not k.endswith("_COUNT")), [0, 1, 2] + list(range(4, 13)))
        self.assertEqual(pools["EVT_POOL_COUNT"], 13)
        for name, v in E.parse_defines(EVT, "EVT_FLAG_").items():
            self.assertEqual(bin(v).count("1"), 1, name)
        # the four values of the field script phase, and the ten battle effects in the order the dungeon creates their tasks
        self.assertEqual(sorted(E.parse_enum("include/Kosaka/Field/k_field.h", "FldScriptPhase").values()), [0, 1, 2, 3])
        effects = E.parse_enum("include/Kosaka/Field/k_field.h", "FldBattleEffect")
        dungeon = (ROOT / "src/Kosaka/Field/k_dungeon.c").read_text(errors="replace")
        files = re.findall(r'K_FldFrame_CreateEplTask\(NULL,\s*"field/btl_effect/(\w+)\.EPL"', dungeon)
        self.assertEqual(["FLDBATTLEEFFECT_" + f for f in files], [n for n, v in sorted(effects.items(), key=lambda kv: kv[1])])
        # field event states: every named state of the machine is a distinct value of 0..32; state 22 is the one left unnamed
        states = E.parse_enum("include/Kosaka/Field/k_event.h", "FldEventType")
        self.assertEqual(len(set(states.values())), len(states))
        self.assertEqual(sorted(set(range(33)) - set(states.values())), [22])

    def test_wave5_ui_id_headers(self):
        # camp: the 17 menu pages are the ids of the (target, current) dispatch table, the item tab states keep their direction after the renames
        pages = E.parse_enum("include/Camp/h_camp.h", "CampMenuPage")
        self.assertEqual(sorted(pages.values()), list(range(17)))
        self.assertEqual((pages["CAMP_PAGE_CLOSE"], pages["CAMP_PAGE_ROOT"], pages["CAMP_PAGE_ITEM_KEY_ITEMS"]), (0, 1, 12))
        items = E.parse_enum("src/Camp/_h_camp_comu.c", "CampItemScreenState")
        self.assertEqual(sorted(items.values()), list(range(31)))
        for state, name in ((14, "OPEN_ITEMS_FROM_KEY_ITEMS"), (15, "WAIT_ITEMS_FROM_KEY_ITEMS"), (20, "OPEN_EQUIPMENT_FROM_KEY_ITEMS"),
                            (25, "OPEN_KEY_ITEMS_FROM_EQUIPMENT"), (27, "KEY_ITEMS"), (29, "OPEN_KEY_ITEMS_FROM_ITEMS"), (30, "WAIT_KEY_ITEMS_FROM_ITEMS")):
            self.assertEqual(items["CAMP_ITEM_" + name], state, name)
        system = E.parse_enum("src/Camp/_h_camp_system.c", "CampSystemMenuState")
        self.assertEqual(sorted(system.values()), list(range(34)))
        for name in ("CONFIG", "OLD_DOCUMENTS", "FUSION_SPELLS", "QUEST"):  # the page names say the page; each has an ENTER / WAIT / page / LEAVE / WAIT_LEAVE run
            vals = [system[k] for k in system if k.endswith("_" + name) and k.startswith("CAMP_SYSTEM_")]
            self.assertEqual(len(vals), 5, name)
            self.assertEqual(vals, list(range(vals[0], vals[0] + 5)), name)
        rows = E.parse_enum("src/Camp/_h_camp_system.c", "CampSystemRow")
        self.assertEqual([rows[k] for k in sorted(rows, key=rows.get)], [0, 1, 2, 3, 4, 5])
        self.assertEqual(E.parse_enum("src/Camp/_h_camp_fr_status.c", "CampFrStatusCommand")["CAMP_FRSTATUS_CMD_CLOSE"], -1)
        # command lists: single-bit state flags, requests above them; fade states 0..5; update results 0..3
        NMI = "include/nmCmdListIds.h"
        flags = E.parse_defines(NMI, r"NMCMD_(?:FLAG|REQUEST)_")
        self.assertEqual(len(flags), 20)
        self.assertEqual(len(set(flags.values())), 20)
        for name, v in flags.items():
            self.assertEqual(bin(v).count("1"), 1, name)
        self.assertEqual(sorted(E.parse_enum(NMI, "NmCmdListFadeState").values()), list(range(6)))
        self.assertEqual(sorted(E.parse_enum(NMI, "NmCmdListUpdateResult").values()), [0, 1, 2, 3])
        self.assertEqual(sorted(E.parse_enum("include/nmMesWindow.h", "NmMesWindowState").values()), [0, 1, 2, 3])
        # memory card: the 29 rows of gMcMenuRows; opening / ending machines
        self.assertEqual(sorted(E.parse_enum("include/mc.h", "McMessageId").values()), list(range(29)))
        self.assertIn("29 rows at gMcMenuRows", (ROOT / "src/mc.c").read_text(errors="replace"))
        self.assertEqual(sorted(E.parse_enum("src/Main/OpEd/op_root.c", "OpRootMode").values()), list(range(19)))
        self.assertEqual(sorted(E.parse_enum("include/Main/OpEd/op_fade_mid.h", "BrpSeqState").values()), list(range(7)))
        self.assertEqual(sorted(E.parse_enum("include/Main/Battle/Data/datPersonaTypes.h", "DatPersonaLearnType").values()), list(range(5)))
        for name, v in E.parse_defines("include/Main/OpEd/op_fade_mid.h", "BRPSEQ_FLAG_").items():
            self.assertEqual(bin(v).count("1"), 1, name)
        # message window: window types 0..7, the 15 frame kinds (itfPnlRegist2 asserts kind < 0xf), phase fields in disjoint masks, option bits above them
        ITF = "include/itfMesIds.h"
        self.assertEqual(sorted(E.parse_enum(ITF, "ItfMesWindowType").values()), list(range(8)))
        kinds = E.parse_enum(ITF, "ItfPnlKind")
        self.assertEqual(sorted(v for k, v in kinds.items() if k != "ITF_PNL_COUNT"), list(range(15)))
        self.assertEqual(kinds["ITF_PNL_COUNT"], 15)
        masks = E.parse_defines(ITF, r"ITF_MES_\w*PHASE_MASK")
        self.assertEqual(sorted(masks.values()), [0x7, 0x38, 0x300, 0xc00, 0x3000])
        allmask = 0
        for v in masks.values():
            self.assertEqual(allmask & v, 0)
            allmask |= v
        for tag, mask in (("ItfMesFramePhase", "ITF_MES_FRAME_PHASE_MASK"), ("ItfMesChoiceFramePhase", "ITF_MES_CHOICE_FRAME_PHASE_MASK"),
                          ("ItfMesLabelFramePhase", "ITF_MES_LABEL_PHASE_MASK"), ("ItfMesRowPhase", "ITF_MES_ROW_PHASE_MASK"),
                          ("ItfMesChoicePhase", "ITF_MES_CHOICE_PHASE_MASK")):
            for name, v in E.parse_enum(ITF, tag).items():
                self.assertEqual(v & ~masks[mask], 0, name)
        outside = E.parse_defines(ITF, "ITF_MES_OUTSIDE_FLAG_MASK")["ITF_MES_OUTSIDE_FLAG_MASK"]
        for v, name in E.FAMILIES["itfmesflag"].by_value.items():
            self.assertEqual(bin(v).count("1"), 1, name)
            self.assertEqual(v & outside, v, name)
            self.assertEqual(v & allmask, 0, name)
        self.assertEqual(sorted(E.parse_enum(ITF, "ItfMesVariableFormat").values()), [0, 3, 4, 5, 6, 7, 8, 9, 16, 17])
        self.assertEqual(sorted(E.parse_enum(ITF, "ItfMesClubId").values()), list(range(8)))
        # font engine: the 74 handlers of the tag table (gFrFontTagHandlers[2..0x4b]), the wait tokens are tags 0x14 / 0x15 / 0x46 / 0x47 (two units) and 0x17
        FRF = "include/frFontIds.h"
        tags = E.parse_enum(FRF, "FrFontTag")
        self.assertEqual(sorted(tags.values()), list(range(2, 0x4c)))
        by_value = {v: k for k, v in tags.items()}
        waits = E.parse_enum(FRF, "FrFontWaitTag")
        self.assertEqual({k: 0xf000 | (v & 0xf00) | (v & 0xff) for k, v in waits.items()}, waits)
        for name, token in waits.items():
            self.assertIn(token & 0xff, by_value, name)
            suffix = by_value[token & 0xff].replace("FRFONT_TAG_", "")
            self.assertTrue(name.endswith(suffix.split("_")[0]) or "PENDING" in name or "WAIT" in name, (name, suffix))
        for prefix in ("FRFONT_STATE_", "FRFONT_GLYPH_", "FRFONT_ALIGN_"):
            for name, v in E.parse_defines(FRF, prefix).items():
                self.assertEqual(bin(v).count("1"), 1, name)
        self.assertEqual(sorted(E.parse_enum(FRF, "FrFontEffect").values()), [0, 1, 2])

    def test_flagbits_call_chains_long_or_and_composites(self):
        # `nmContextManager(ctx)->flags`, `x->flags = x->flags | BIT` and a flag word that is the OR of two named bits
        src = ("void f(NmContext* ctx, NmManager* mgr) {\n"
               "  if (nmContextManager(ctx)->flags & 0x400) {}\n"
               "  mgr->flags = mgr->flags | 0x400000;\n"
               "  gFrFontStateFlags = gFrFontStateFlags | 3;\n"
               "  gFrFontStateFlags &= ~0xff;\n}\n")
        m = E.mask_text(src)
        by = {r["name"]: r for r in E.RULES}
        got = []
        for name in ("nmcmdflag-ctx", "nmcmdflag-mgr", "frstate-bits"):
            r = by[name]
            for rr, a, b, s in E.find_flagbits("src/nmCmdList.c" if name != "frstate-bits" else "src/frTagTable.c", src, m, [r]):
                got.append((src[a:b], E.replacement(rr, rr["family"], rr["kind"], src[a:b])))
        self.assertEqual(sorted(got, key=lambda x: x[0]), [("0x400", "NMCMD_FLAG_INPUT_LOCKED"), ("0x400000", "NMCMD_REQUEST_FINISH"),
                                                           ("0xff", None), ("3", "FRFONT_STATE_END | FRFONT_STATE_NO_LABEL")])

    def test_switch_expression_and_table_rules(self):
        src = ("void f(EvtEventWork* menu, const s8* part, s32 kind) {\n"
               "  switch (gEvtFieldKinds[kind][menu->childCursor158]) { case 1: break; case 28: break; }\n"
               "  switch (*part) { case 0: break; case 9: break; case 99: break; }\n"
               "  switch (other) { case 1: break; }\n}\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] == "evtfield-switch"]
        got = sorted((src[a:b], E.replacement(r, r["family"], r["kind"], src[a:b]))
                     for r, a, b, s in E.find_switchexpr("src/Event/mt_evtMenu.c", src, m, rules))
        self.assertEqual(got, [("0", "EVT_FIELD_START"), ("1", "EVT_FIELD_LENG"), ("28", "EVT_FIELD_UNIQ_PARAM"), ("9", "EVT_FIELD_END"), ("99", None)])
        # only the first `count` parts of a label row are columns; the padding stays 0
        table = ("EvtMenuLabelRow gEvtMenuLabelRows[2] = {\n    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},\n"
                 "    {3, {0, 12, 19, 0, 0, 0, 0, 0}, 0, 0},\n};\n")
        tm = E.mask_text(table)
        toks = [tok for name, (a, b, tok) in E.table_sites("src/Event/mt_evtMenu.c", table, tm) if name == "evtfield-label-row"]
        self.assertEqual(toks, ["0", "12", "19"])

    def test_hpad_names_follow_the_sce_pad_bits(self):
        hpad = E.FAMILIES["hpad"].by_value
        text = (ROOT / "include/h_pad.h").read_text()
        for v, n in hpad.items():
            m = re.search(r"#define %s\s+\w+\s+// (0x[0-9a-fA-F]+)" % n, text)
            self.assertIsNotNone(m, n)
            self.assertEqual(int(m.group(1), 16), v, n)

    def test_wave6_header_shapes(self):
        # w6-sys: memory card, sound, async loader, kernel task and movie ids
        MC = "include/Kernel/h_memcard.h"
        res = E.parse_enum(MC, "H_MemcardResult")
        self.assertEqual(sorted(res.values()), [-9, -8, -7, -6, -5, -4, -3, -2, -1, 0, 1, 2, 4, 5, 100])
        self.assertEqual(E.parse_defines(MC, "H_MEMCARD_RESULT_")["H_MEMCARD_RESULT_PROBE_9003"], 3)
        self.assertEqual(res["H_MEMCARD_RESULT_ERROR_NEG7"], -7)  # low: neutral name; w6rev-sys: no verification step exists in StepSave
        for proposed in ("H_MEMCARD_RESULT_SAVE_VERIFY_FAILED", "H_MEMCARD_RESULT_SAVE_ERROR", "H_MEMCARD_RESULT_CARD_CHANGED"):  # low rows are not applied under their proposed names
            self.assertNotIn(proposed, res)
        self.assertEqual(sorted(E.parse_enum(MC, "HMemcardSaveStep").values()), list(range(14)))
        self.assertEqual(sorted(E.parse_enum(MC, "HMemcardFileKind").values()), [0, 1, 2])
        io = E.parse_enum(MC, "H_MemcardIoResult")
        self.assertEqual(sorted(io.values()), [0x02, 0x0d, 0x11, 0x13, 0x16, 0x1c, 0x2f, 0x9001, 0x9003])
        self.assertEqual(io["H_MEMCARD_IO_ACCESS_DENIED"], 0x0d)
        snd = "include/hsndIds.h"
        self.assertEqual(sorted(E.parse_enum(snd, "HsndBank").values()), [0, 1, 2])
        self.assertEqual(sorted(E.parse_enum(snd, "HsndBankSlotState").values()), [0, 1, 2, 3])
        self.assertEqual(sorted(E.parse_enum(snd, "HsndChannelIndex").values()), [0, 2, 4])  # channel 3 has a role-specific name only
        self.assertEqual(E.parse_defines(snd, "HSND_CHANNEL_")["HSND_CHANNEL_EVENT_ADX"], 3)
        self.assertEqual(sorted(E.parse_enum("include/h_sfd_async.h", "HSfdAsyncKind").values()), list(range(10)))
        movies = E.parse_enum("include/h_sfdply.h", "HSfdId")
        self.assertEqual(sorted(v for k, v in movies.items() if k != "HSFD_ORPHEUSAWAKENING"), list(range(44)))
        self.assertEqual(movies["HSFD_ORPHEUSAWAKENING"], movies["HSFD_P3CT005"])  # the older alias of id 7
        self.assertEqual(E.FAMILIES["hsfdid"].name_of(7), "HSFD_P3CT005")
        self.assertEqual(sorted(E.parse_enum("include/Kernel/Kwln/kwlnTask.h", "KwlnTaskScope").values()), [0, 1, 2, 3])
        self.assertEqual(sorted(E.FAMILIES["kwlnprio"].by_value), [
            5, 10, 14, 15, 16, 20, 100, 110, 1034, 2068, 2069, 2071, 2081, 2083, 2084, 2095, 2097, 2098, 2109, 3133,
            4167, 4168, 4169, 4170, 4171, 4172, 4173, 4174, 4182, 4183, 4184, 4185, 4186, 4196, 4197, 4207, 4208, 5231, 5241, 5242,
            5243, 5244, 5245, 5256, 5266, 5276, 6310, 6311, 6314, 6315, 6320, 6321, 6322, 6323, 6324, 6325, 6326, 6327, 6334, 6335,
            6336, 6337, 7359, 7364, 7369, 7378, 7379, 7380, 7381, 7382, 7383, 7384, 7396, 7407])
        self.assertEqual(E.FAMILIES["kwlnprio"].name_of(4184), "KWLN_PRIO_FIELD_ICON_MODE_1")  # K_Support_CreateFieldIconDrawTask:2
        self.assertEqual(E.FAMILIES["kwlnprio"].name_of(7378), "KWLN_PRIO_ETC_DRAW_END_MINUS_1")  # H_Maestro_CreateTask:1
        self.assertEqual(E.parse_defines("include/Kernel/Kwln/kwln.h", "KWLN_FLAG_")["KWLN_FLAG_HOLD_DRAW_TASKS"], 0x80000000)
        self.assertEqual(E.FAMILIES["kwlnflag"].name_of(0x80000000), "KWLN_FLAG_HOLD_DRAW_TASKS")
        self.assertEqual(sorted(E.parse_enum("include/h_pad.h", "HPadMainMode").values()), [0, 1, 2, 3])
        gs = E.parse_enum("src/Kernel/h_malloc.c", "GsRegisterAddress")
        self.assertEqual(sorted(gs.values()), [0x50, 0x51, 0x52, 0x53])
        self.assertEqual(sorted(E.parse_enum("src/Kernel/h_malloc.c", "DmaTagId").values()), [1, 3, 7])
        self.assertEqual(sorted(E.parse_defines("include/h_cdvd.h", "RTFS_OPEN_").values()), [1, 2, 4, 8])

    def test_wave6_model_effect_headers(self):
        MEI, MMH = "include/Graphics/Model/mdlEffectIds.h", "include/Graphics/Model/mdlManager.h"
        self.assertEqual(sorted(E.parse_enum(MEI, "MdlEffectLayer").values()), list(range(9)))
        slots = E.parse_enum(MEI, "MdlEffectPrimitiveSlot")
        self.assertEqual(sorted(slots.values()), list(range(13)))
        # the vocabulary choice: slot 7 re-arms the instance (RESET, not STOP), slots 8 / 9 take the child's position / orientation
        self.assertEqual((slots["MDL_EFFECT_SLOT_RESET"], slots["MDL_EFFECT_SLOT_SET_POSITION"], slots["MDL_EFFECT_SLOT_SET_ORIENTATION"]), (7, 8, 9))
        self.assertNotIn("MDL_EFFECT_SLOT_STOP", slots)
        kinds = E.parse_enum(MEI, "MdlEffectPrimitiveKind")
        self.assertEqual(len(kinds), 20)
        self.assertTrue(all(0 <= v < 32 for v in kinds.values()))
        epl = E.parse_enum(MEI, "BtlEplKind")
        self.assertEqual(sorted(epl.values()), list(range(13)))
        for wrong in ("BTL_EPL_KIND_SCALE_EFFECT", "BTL_EPL_KIND_MODEL_CURVE", "BTL_EPL_KIND_OVERLAY_SCALE"):  # w6rev-mdl: P4 module prefixes the P3 bodies contradict
            self.assertNotIn(wrong, epl)
        self.assertEqual((epl["BTL_EPL_KIND_UNIT_PLACEMENT"], epl["BTL_EPL_KIND_CAMERA_MODEL"], epl["BTL_EPL_KIND_CAMERA_FOV"]), (8, 9, 10))
        self.assertEqual(sorted(E.parse_enum(MEI, "BtlEplFadePhase").values()), [0, 1, 2])
        chunks = E.parse_enum(MMH, "MdlRmdChunk")
        self.assertEqual(len(chunks), 21)
        self.assertEqual(sorted(v for v in chunks.values() if v < 0xf0f00000), [0x0b, 0x0c, 0x10, 0x16, 0x1b, 0x23, 0x2b])
        for prefix in ("MDL_FLAG_", "MDLANIM_FLAG_", "MDLLOOKAT_FLAG_", "MDL_SHADOW_FLAG_"):
            for name, v in E.parse_defines(MMH, prefix).items():
                if not name.endswith("_MASK"):
                    self.assertEqual(bin(v).count("1"), 1, name)
        self.assertEqual(E.parse_defines(MMH, "MDLLOOKAT_FLAG_")["MDLLOOKAT_FLAG_MODE_MASK"], 0x1e0)
        flags = E.parse_defines(MMH, "MDL_FLAG_")
        self.assertEqual((flags["MDL_FLAG_SPECIAL_TRANS"], flags["MDL_FLAG_ATTACHED"], flags["MDL_FLAG_UNK8000"]), (0x20, 4, 0x8000))
        self.assertNotIn("MDL_FLAG_UNK20", flags)
        self.assertEqual(sorted(E.parse_enum(MMH, "MdlWpnSlot").values()), [0, 1, 3, 4])
        self.assertEqual(sorted(E.parse_enum(MMH, "MdlHelperId").values()), [500, 501])
        self.assertEqual(E.parse_enum(MMH, "ModelType")["MODEL_TYPE_EFFECT"], 6)
        matfx = E.parse_enum("include/rw/rpmatfx.h", "RpMatFXMaterialFlags")
        self.assertEqual(sorted(matfx.values()), list(range(7)))

    def test_wave6_effect_headers(self):
        DT = "include/Camp/DrawTransition.h"
        self.assertEqual(sorted(E.parse_enum(DT, "GsTransitionDrawMode").values()), [0, 1])
        self.assertEqual(sorted(E.parse_enum(DT, "GsTransitionPositionMode").values()), [0, 1, 2, 3])
        self.assertEqual(sorted(E.parse_enum(DT, "GsTransitionFadeMode").values()), [0, 1, 2])
        self.assertEqual(sorted(E.parse_enum("include/h_permixefc.h", "PartyPanelMode").values()), [0, 1, 2, 3])
        self.assertEqual(sorted(E.parse_enum("src/h_permixefc.c", "PartyPnlDrawMode").values()), [0, 1, 2, 3, 4])
        self.assertEqual(sorted(E.parse_enum("src/h_permixefc.c", "PerEfcMixraidState").values()), list(range(6)))
        self.assertEqual(sorted(E.parse_enum("src/h_permixefc.c", "BtlEscEfectMode").values()), list(range(6)))
        self.assertEqual(sorted(E.parse_enum("include/h_maestro.h", "MaestroCutInState").values()), [0, 1, 2, 3])
        self.assertEqual(sorted(E.parse_enum("src/h_perefect2.c", "PerEfect2State").values()), [3, 4, 5])
        EFA = "include/Graphics/Effect/effAfterIds.h"
        self.assertEqual(sorted(E.parse_enum(EFA, "AfterImageCommand").values()), [0, 1, 0x100, 0x101, 0x102, 0x200, 0x201, 0x202, 0x400])
        self.assertEqual(sorted(E.parse_enum(EFA, "AfPackKind").values()), [0x64, 0x65])
        self.assertEqual(sorted(E.parse_enum(EFA, "AfterRibbonLayout").values()), [0, 1, 2])
        # the TMX pixel formats are the PS2 GS pixel storage mode numbers
        self.assertEqual(sorted(E.parse_enum("include/tmx.h", "TmxPixelFormat").values()), [0x00, 0x01, 0x02, 0x0a, 0x13, 0x14, 0x1b, 0x24, 0x2c])

    def test_signed_literals_in_returns_and_case_labels(self):
        # w6-sys: the memory card results are negative: `return -3;`, `case -1:` and a `switch (result = H_Memcard_StepSave())`
        src = ("s32 H_Memcard_StepSave(void) {\n  if (a) return -3;\n  return 0;\n}\n"
               "s32 mcStepSaveOperation(McWindowWork* work) {\n  switch (status = H_Memcard_StepSave()) { case 100: break; case -1: break; case -7: break; case -12: break; }\n}\n")
        m = E.mask_text(src)
        by = {r["name"]: r for r in E.RULES}
        got = []
        for rr, a, b, s in E.find_returns("src/Kernel/h_memcard.c", src, m, [by["memres-ret"]]):
            got.append((src[a:b], E.replacement(rr, rr["family"], rr["kind"], src[a:b])))
        for rr, a, b, s in E.find_switchexpr("src/mc.c", src, m, [by["memres-switch"]]):
            got.append((src[a:b], E.replacement(rr, rr["family"], rr["kind"], src[a:b])))
        self.assertEqual(sorted(got, key=lambda x: x[0]), [("-1", "H_MEMCARD_RESULT_NOT_PS2_CARD"), ("-12", None), ("-3", "H_MEMCARD_RESULT_IO_ERROR"),
                                                           ("-7", "H_MEMCARD_RESULT_ERROR_NEG7"), ("0", "H_MEMCARD_RESULT_BUSY"), ("100", "H_MEMCARD_RESULT_DONE")])

    def test_r2_review_corrections_are_encoded_in_the_headers(self):
        terms = E.parse_enum("include/Main/Battle/Data/datScript.h", "DatScriptTerm")
        self.assertEqual(list(terms.values()), list(range(1, 35)))
        self.assertEqual([terms["DATSCRIPT_TERM_" + side + "_" + stat]
                          for side in ("SOURCE", "TARGET") for stat in ("EVASION", "DEFENSE")], [29, 30, 31, 32])
        bcm = "include/Main/Battle/Cmd/bcm_ids.h"
        states = E.parse_enum(bcm, "BcmMenuState")
        self.assertEqual([states["BCM_STATE_" + suffix] for suffix in
                          ("FUSION_SPELL_MESSAGE", "TARTARUS_TUTORIAL", "ORGIA_TUTORIAL")], [9, 10, 11])
        self.assertEqual(E.parse_enum(bcm, "BcmWheelEntry")["BCM_WHEEL_OPERATION"], 3)
        self.assertEqual(E.FAMILIES["btlcommand"].name_of(13), "BTL_COMMAND_RUSH")
        self.assertEqual(E.FAMILIES["r2maestroprio"].name_of(0x18bd), "KWLN_PRIO_MAESTRO_18BD")
        fcl = "include/Event/Fcl/fclRound2Ids.h"
        self.assertEqual(E.parse_enum(fcl, "FclCmbEffCmdId")["FCLCMBEFF_CMD_TILT_PANEL_RING"], 19)
        self.assertEqual(E.parse_enum(fcl, "FclCombineLoadAsset")["FCL_LOAD_SCENE"], 4)
        self.assertEqual(E.parse_enum(fcl, "FclShopLoadAsset")["FCL_SHOP_LOAD_MESSAGE_WINDOW"], 4)
        self.assertEqual(E.parse_enum(fcl, "FclShopLoadAsset")["FCL_SHOP_LOAD_SCENE"], 5)

    def test_flag_bank_matches_only_the_indexed_flag_argument(self):
        src = ("datGetFlag(socialLink + /* bank */ 0x900); datSetFlag(linkId + 0x9d0, 1);\n"
               "datGetFlag(resource->talkB->iconFlag + 0x940);\n"
               "datGetFlag(otherIdx + 0x900); datGetFlag(0x900);\n"
               "datSetFlag(offset, socialLink + 0x900); evaluate(socialLink + 0x900);\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] == "comuflagbank-link-call"]
        got = [(src[a:b], E.replacement(r, r["family"], r["kind"], s))
               for r, a, b, s in E.find_calls("src/comuFunction.c", src, m, rules)]
        self.assertEqual(got, [("0x900", "FLG_COMU_REVERSED_BASE"), ("0x9d0", "FLG_COMU_CALLED_BASE"),
                               ("0x940", "FLG_COMU_BROKEN_BASE")])

    def test_formula_switch_does_not_harvest_nested_element_cases(self):
        src = ("float datScriptEvalTerm(int term, int element) {\n"
               "  switch (term) {\n"
               "    case 15: if (term == 15) {} switch (element) { case 16: break; } break;\n"
               "    case 16: break;\n"
               "  }\n"
               "}\n")
        m = E.mask_text(src)
        rules = [r for r in E.RULES if r["name"] == "datscriptterm-cmp"]
        self.assertCountEqual([E.replacement(r, r["family"], r["kind"], s)
                               for r, a, b, s in E.find_cmp("src/Main/Battle/Data/datScript.c", src, m, rules)],
                              ["DATSCRIPT_TERM_SOURCE_ELEMENT_RATE", "DATSCRIPT_TERM_SOURCE_ELEMENT_RATE",
                               "DATSCRIPT_TERM_TARGET_ELEMENT_RATE"])

    def test_header_enumerators_match_literal_values(self):
        # every replacement is by value: the enumerator of a literal has exactly that value
        for fam in E.FAMILIES.values():
            for v, n in fam.by_value.items():
                self.assertIsInstance(v, int, n)


class DeclarativeRules(unittest.TestCase):
    """config/enum_rules.txt: a reviewed row becomes a family and a rule without a Python edit; --check says what is still missing."""

    HEADER = ("typedef enum FooKind {\n    FOO_KIND_NONE = 0,\n    FOO_KIND_RUN = 3,\n    FOO_KIND_STOP = 7,\n    FOO_KIND_COUNT\n} FooKind;\n"
              "#define FOO_FLAG_A 0x1\n#define FOO_FLAG_B 0x20\n#define FOO_FLAG_C 0x400\n")
    SRC = ("void fooUpdate(FooWork* work, FooWork* other) {\n"
           "    if (work->state == 3) { fooStart(work, 7); }\n"
           "    if (other->state == 3) { }\n"
           "    switch (work->state) { case 7: break; case 9: break; }\n"
           "    work->flags |= 0x20;\n"
           "    if (work->flags & 0x400) { }\n"
           "}\n")
    RULES_TEXT = (
        "# a reviewed row: FooWork.state\n"
        "family foo\n"
        "  enum: include/Test/fooIds.h FooKind\n"
        "  include: Test/fooIds.h\n"
        "  zero_ok: yes\n"
        "family fooflag\n"
        "  defines: include/Test/fooIds.h FOO_FLAG_\n"
        "  include: Test/fooIds.h\n"
        "rule foo-state-cmp\n"
        "  kind: cmp\n"
        "  family: foo\n"
        "  names: state\n"
        "  recv: ^work->$\n"
        "  files: ^src/foo\\.c$\n"
        "  evidence: FooWork.state is switched on in fooUpdate and stored by fooStart (the three states of the retail task)\n"
        "rule foo-start-call\n"
        "  kind: call\n"
        "  family: foo\n"
        "  calls: fooStart:1\n"
        "  evidence: the second argument of fooStart is the FooKind it stores in FooWork.state (fooStart's body)\n"
        "rule foo-flag-bits\n"
        "  kind: flagbits\n"
        "  family: fooflag\n"
        "  recv: ^work->$\n"
        "  func: fooUpdate\n"
        "  evidence: FooWork.flags words tested and set in fooUpdate; the bit meanings are the header's comments\n")

    def setUp(self):
        import tempfile
        self.tmp = tempfile.TemporaryDirectory()
        root = Path(self.tmp.name)
        (root / "include" / "Test").mkdir(parents=True)
        (root / "src").mkdir()
        (root / "include" / "Test" / "fooIds.h").write_text(self.HEADER, encoding="latin-1", newline="")
        (root / "src" / "foo.c").write_text(self.SRC, encoding="latin-1", newline="")
        self.root = root
        self.saved = (list(E.RULES), E.FAMILIES, dict(E.FAMILY_INCLUDE), E.SRC_ROOT, list(E._FILE_FAMILY_SPECS), list(E._FILE_RULES),
                      list(E.RULE_FILE_PROBLEMS), list(E.FAMILY_PROBLEMS), dict(E.RULE_LINES))     # copies: --rule-file extends the lists in place
        E.FAMILIES = E.load_families()

    def tearDown(self):
        (rules, E.FAMILIES, inc, E.SRC_ROOT, E._FILE_FAMILY_SPECS, E._FILE_RULES, E.RULE_FILE_PROBLEMS, probs, lines) = self.saved
        E.RULES[:] = rules
        E.FAMILY_INCLUDE.clear()
        E.FAMILY_INCLUDE.update(inc)
        E.FAMILY_PROBLEMS[:] = probs
        E.RULE_LINES.clear()
        E.RULE_LINES.update(lines)
        self.tmp.cleanup()

    def install(self, text):
        """Load RULES_TEXT-like `text` as the rule file, over the fixture tree."""
        fams, rules, problems = E.parse_rule_text(text, "enum_rules.txt")
        E._FILE_FAMILY_SPECS = []
        E.FAMILIES = E.load_families()          # the Python families alone: a second install replaces the first one's
        E._FILE_FAMILY_SPECS, E._FILE_RULES, E.RULE_FILE_PROBLEMS = fams, rules, problems
        E.RULES[:] = E.RULES[:E.NPY_RULES] + rules
        old = E.ROOT
        E.ROOT = str(self.root)
        try:
            declared, E.FAMILY_PROBLEMS[:] = E.make_declared_families(fams, taken=E.FAMILIES)
        finally:
            E.ROOT = old
        E.FAMILIES.update(declared)
        E.SRC_ROOT = str(self.root / "src")
        return problems

    def sites(self, only=None):
        _t, edits = E.scan(str(self.root / "src" / "foo.c"), only)
        return sorted((e.line, e.old, e.new) for e in edits)

    def test_every_python_rule_round_trips_through_the_file_format(self):
        py = E.RULES[:E.NPY_RULES]
        self.assertGreaterEqual(len(py), 488)
        text = "\n\n".join(E.rule_to_text(r) for r in py)
        fams, rules, problems = E.parse_rule_text(text, "export")
        self.assertEqual((fams, problems), ([], []))
        self.assertEqual([E.canonical_rule(r) for r in py], [E.canonical_rule(r) for r in rules])    # same rules, same order, same values
        self.assertEqual(text, "\n\n".join(E.rule_to_text(r) for r in rules))                         # and the text is a fixed point

    def test_a_declared_family_and_rules_rewrite_sites_like_python_rules(self):
        self.assertEqual(self.install(self.RULES_TEXT), [])
        self.assertEqual(E.FAMILY_PROBLEMS, [])
        self.assertEqual(E.FAMILY_INCLUDE["foo"], "Test/fooIds.h")
        self.assertEqual(E.rule_file_problems(), [])
        got = self.sites({"foo-state-cmp", "foo-start-call", "foo-flag-bits"})
        # `other->state` is another receiver; case 9 has no constant: both stay literals
        self.assertEqual(got, [(2, "3", "FOO_KIND_RUN"), (2, "7", "FOO_KIND_STOP"), (4, "7", "FOO_KIND_STOP"), (4, "9", None),
                               (5, "0x20", "FOO_FLAG_B"), (6, "0x400", "FOO_FLAG_C")])

    def test_positive_flagbits_exclude_complemented_tests_and_clears_only_when_requested(self):
        src = ("void fooUpdate(void) {\n"
               "    work->flags |= 1;\n"
               "    if (work->flags & 1) {}\n"
               "    work->flags = work->flags | 0x20;\n"
               "    if (~ /* gap */ work->flags & 1) {}\n"
               "    work->flags &= ~1;\n"
               "    work->flags &= 0xffffffdf;\n}\n")
        (self.root / "src/foo.c").write_text(src, encoding="latin-1")
        self.assertEqual(self.install(self.RULES_TEXT), [])
        self.assertEqual([line for line, _, _ in self.sites({"foo-flag-bits"})], [2, 3, 4, 5, 6, 7])
        opts = self.RULES_TEXT + "  positive_only: yes\n"
        self.assertEqual(self.install(opts), [])
        self.assertEqual([line for line, _, _ in self.sites({"foo-flag-bits"})], [2, 3, 4])
        self.assertTrue(any("cannot combine" in msg for msg in E.parse_rule_text(opts + "  invert: 32\n")[2]))

    def test_indirect_flagbits_keep_receiver_and_long_or_backreference(self):
        src = ("void fooUpdate(void) {\n"
               "    (*work)->flags |= 1;\n"
               "    (*work)->flags = (*work)->flags | 0x20;\n"
               "    (*other)->flags |= 1;\n"
               "    (*work)->flags = (*other)->flags | 1;\n}\n")
        (self.root / "src/foo.c").write_text(src, encoding="latin-1")
        opts = self.RULES_TEXT.replace("^work->$", r"^\(\*work\)->$")
        self.assertEqual(self.install(opts), [])
        self.assertEqual(self.sites({"foo-flag-bits"}), [])
        self.assertEqual(self.install(opts + "  indirect: yes\n  positive_only: yes\n"), [])
        self.assertEqual(self.sites({"foo-flag-bits"}), [(2, "1", "FOO_FLAG_A"), (3, "0x20", "FOO_FLAG_B")])
        rule = E.RULES[-1]
        self.assertEqual(E.parse_rule_text(E.rule_to_text(rule))[1], [rule])

    def test_bound_guard_distinguishes_multidimensional_receivers(self):
        src = "void f(void) { if (a[y][x].kind < 3 || b[y][x].kind < 3 || a[y][x].kind > 3) {} }"
        (self.root / "src/foo.c").write_text(src, encoding="latin-1")
        opts = self.RULES_TEXT + r'''
rule foo-bound
  kind: bound
  family: foo
  names: kind
  bounds: 3 FOO_KIND_RUN
  guard: a\[y\]\[x\]\.kind\s*<\s*$
  evidence: Only the lower bound of the first array is meaningful.
'''
        self.assertEqual(self.install(opts), [])
        self.assertEqual(self.sites({"foo-bound"}), [(1, "3", "FOO_KIND_RUN")])

    def test_after_guard_requires_the_paired_getter_at_this_literal(self):
        src = ("void fooUpdate(void) {\n"
               "    if (major(w) == 3 && minor(w) == 1) {}\n"
               "    if (major(w) == 3 && minor(w) == 10) {}\n"
               "    if (major(w) == 3 || (major(w) == 7 /* note */ && minor(w) == 1)) {}\n}\n")
        (self.root / "src/foo.c").write_text(src, encoding="latin-1")
        opts = self.RULES_TEXT + r'''
rule foo-pair
  kind: getcmp
  family: foo
  getters: major
  after: \s*&&\s*minor\(w\)\s*==\s*1\b
  evidence: Only entries of the first minor variant are named.
'''
        self.assertEqual(self.install(opts), [])
        self.assertEqual(self.sites({"foo-pair"}), [(2, "3", "FOO_KIND_RUN"), (4, "7", "FOO_KIND_STOP")])
        rule = E.RULES[-1]
        self.assertEqual(E.parse_rule_text(E.rule_to_text(rule))[1], [rule])
        self.assertTrue(E.parse_rule_text(opts.replace(r"\s*&&", "("))[2])

    def test_positive_bit_expressions_preserve_receivers_and_parentheses(self):
        src = ("void fooUpdate(void) {\n"
               "    use(work->flags | (1));\n"
               "    if (((FooWork*)task->workData)->flags & 0x20) {}\n"
               "    if (((Other*)task->workData)->flags & 0x20) {}\n"
               "    work->flags[i] |= 0x400;\n"
               "    if (~work->flags & 1) {}\n"
               "    other->work->flags |= 1;\n"
               "    other->flags |= 1;\n"
               "    work->flags &= ~1;\n"
               "    use(work->flags | (1 + 1));\n}\n")
        (self.root / "src/foo.c").write_text(src, encoding="latin-1")
        opts = self.RULES_TEXT.replace("^work->$", r"^(?:work|\(\(FooWork\*\)task->workData\))->$")
        opts += "  bitexpr: yes\n  positive_only: yes\n"
        self.assertTrue(E.parse_rule_text(opts)[2])  # missing file guard
        self.assertEqual(self.install(opts + "  files: ^src/foo\\.c$\n"), [])
        self.assertEqual(self.sites({"foo-flag-bits"}), [(2, "1", "FOO_FLAG_A"), (3, "0x20", "FOO_FLAG_B"), (5, "0x400", "FOO_FLAG_C")])
        self.assertTrue(E.rule_covers_key(E.RULES[-1], "L:fooUpdate:flags"))
        self.assertFalse(E.rule_covers_key(E.RULES[-1], "L:other:flags"))

    def test_block_guard_disambiguates_shadowed_receivers(self):
        src = ("void fooUpdate(void) {\n"
               "    { Foo* work = first; if (f()) { /* } */ } work->flags |= 1; }\n"
               "    { Other* work = second; work->flags |= 1; }\n}\n")
        (self.root / "src/foo.c").write_text(src, encoding="latin-1")
        opts = self.RULES_TEXT + r"  block_guard: ^\s*Foo\* work\b" + "\n"
        self.assertEqual(self.install(opts), [])
        self.assertEqual(self.sites({"foo-flag-bits"}), [(2, "1", "FOO_FLAG_A")])

    def test_indexed_switch_and_explicit_numeric_identity(self):
        src = ("void fooUpdate(void) {\n"
               "    switch (work->state[i]) { case 3: break; }\n"
               "    switch (work->state) { case 3: break; }\n}\n")
        (self.root / "src/foo.c").write_text(src, encoding="latin-1")
        opts = self.RULES_TEXT.replace("  names: state", "  names: state\n  indexed: yes")
        opts = opts.replace("  enum: include/Test/fooIds.h FooKind", "  values: CHAR_003=3")
        self.assertEqual(self.install(opts), [])
        self.assertEqual(self.sites({"foo-state-cmp"}), [(2, "3", None)])
        self.assertEqual(self.install(opts.replace("family foo\n", "family foo\n  numeric_ids: yes\n")), [])
        self.assertEqual(self.sites({"foo-state-cmp"}), [(2, "3", "CHAR_003")])
        self.assertTrue(E.parse_rule_text(self.RULES_TEXT.replace("family foo\n", "family foo\n  numeric_ids: yes\n"))[2])

    def test_the_file_rules_come_after_the_python_rules(self):
        self.install(self.RULES_TEXT)
        names = [r["name"] for r in E.RULES]
        self.assertEqual(names[E.NPY_RULES:], ["foo-state-cmp", "foo-start-call", "foo-flag-bits"])
        self.assertEqual(len(names), len(set(names)))

    def test_problems_name_the_line_and_the_record_and_load_nothing_half_way(self):
        text = ("rule r-bad-attr\n  kind: cmp\n  family: foo\n  names: state\n  colour: red\n  evidence: a sentence of what the code shows here\n"
                "rule r-no-evidence\n  kind: cmp\n  family: foo\n  names: state\n"
                "rule r-bad-kind\n  kind: frobnicate\n  family: foo\n  evidence: a sentence of what the code shows here\n"
                "rule r-no-selector\n  kind: call\n  family: foo\n  evidence: a sentence of what the code shows here\n"
                "rule r-bad-regex\n  kind: cmp\n  family: foo\n  names: state\n  recv: (unclosed\n  evidence: a sentence of what the code shows here\n"
                "rule r-bad-call\n  kind: call\n  family: foo\n  calls: fooStart\n  evidence: a sentence of what the code shows here\n"
                "rule r-twice\n  kind: cmp\n  family: foo\n  family: foo\n  names: state\n  evidence: a sentence of what the code shows here\n"
                "family f-two-sources\n  enum: include/Test/fooIds.h FooKind\n  values: A=1\n  include: -\n"
                "family f-no-include\n  enum: include/Test/fooIds.h FooKind\n"
                "rule r-good\n  kind: cmp\n  family: foo\n  names: state\n  recv: ^work->$\n  evidence: a sentence of what the code shows here\n"
                "oops this is not a record\n"
                "  names: orphan\n")
        fams, rules, problems = E.parse_rule_text(text, "enum_rules.txt")
        self.assertEqual([r["name"] for r in rules], ["r-good"])
        self.assertEqual(fams, [])
        joined = "\n".join(problems)
        for want in ("enum_rules.txt:1: rule r-bad-attr", "unknown attribute", "missing `evidence`", "not one of", "selects with `calls`",
                     "not a regular expression", "is not function:index", "given twice", "exactly one of", "missing `include:`",
                     "expected `rule NAME` or `family NAME`"):
            self.assertIn(want, joined)
        # a bare `attribute:` inside a record, and an attribute before any record
        self.assertTrue(any("inside a record" in p for p in E.parse_rule_text("  names: x\n", "t")[2]))
        self.assertTrue(any("has no value" in p for p in E.parse_rule_text("rule a\n  recv:\n", "t")[2]))

    def test_validation_against_the_families_and_the_python_rules(self):
        text = ("rule skill-cmp\n  kind: cmp\n  family: foo\n  names: state\n  recv: ^work->$\n  evidence: a sentence of what the code shows here\n"
                "rule r-nofamily\n  kind: cmp\n  family: nosuchfamily\n  names: state\n  recv: ^work->$\n  evidence: a sentence of what the code shows here\n"
                "rule r-short\n  kind: cmp\n  family: foo\n  names: state\n  recv: ^work->$\n  evidence: too short\n"
                "rule r-unguarded\n  kind: cmp\n  family: foo\n  names: state\n  evidence: a sentence of what the code shows here\n"
                "family skill\n  values: A=1\n  include: -\n")
        self.install(text)
        problems = E.rule_file_problems()
        joined = "\n".join(problems)
        self.assertIn("rule skill-cmp: the name is already a rule", joined)
        self.assertIn("nosuchfamily", joined)
        self.assertIn("evidence is a sentence", joined)
        self.assertIn("family skill: the name is already a family", joined)
        warn = [p for p in problems if "WARNING" in p]
        self.assertTrue(warn)   # an unguarded rule is a warning, not an error
        self.assertTrue(any("r-unguarded" in p for p in warn))

    def test_an_unreadable_family_is_a_problem_not_a_crash(self):
        self.install("family gone\n  enum: include/Test/noSuchHeader.h Nothing\n  include: Test/fooIds.h\n"
                     "family wrongtag\n  enum: include/Test/fooIds.h NoSuchEnum\n  include: Test/fooIds.h\n"
                     "family badinc\n  values: A=1\n  include: Test/missing.h\n")
        text = "\n".join(E.FAMILY_PROBLEMS)
        self.assertIn("family gone: cannot read the constants", text)
        self.assertIn("family wrongtag: cannot read the constants", text)
        self.assertIn("include/Test/missing.h does not exist", text)

    def test_read_proposal_rows_takes_the_lane_formats(self):
        a = self.root / "a.tsv"
        a.write_text("# comment\nFooKind\tF:FooWork.state\tFOO_KIND_RUN\t0x3\thigh\tCODE[x]\t\n"
                     "FooFlag\tF:FooWork.flags bit 5\tFOO_FLAG_B\t0x20 (bit 5)\tMEDIUM\tCODE\tProvisional\n", encoding="utf-8")
        rows = E.read_proposal_rows(str(a))
        self.assertEqual([(r["enum"], r["constant"], r["value"], r["confidence"]) for r in rows],
                         [("FooKind", "FOO_KIND_RUN", 3, "high"), ("FooFlag", "FOO_FLAG_B", 0x20, "medium")])
        b = self.root / "b.tsv"
        b.write_text("enum\tenumerator\tvalue\tconfidence\tevidence\nFooKind (FooWork.state)\tFOO_KIND_RUN\t3\thigh\tCODE\n"
                     "\tFOO_KIND_STOP\t1 << 3\tlow\tCODE\n", encoding="utf-8")
        rows = E.read_proposal_rows(str(b))
        self.assertEqual([(r["enum"], r["constant"], r["value"], r["confidence"]) for r in rows],
                         [("FooKind", "FOO_KIND_RUN", 3, "high"), ("FooKind", "FOO_KIND_STOP", 8, "low")])
        c = self.root / "c.tsv"
        c.write_text("key\tenum\tvalues\tconfidence\tverdict\nA:f:0\tFooKind\t3\thigh\tREJECT\n", encoding="utf-8")
        self.assertEqual(E.read_proposal_rows(str(c))[0]["verdict"], "reject")

    def test_check_rows_reports_each_way_a_row_can_be_unfinished(self):
        self.install(self.RULES_TEXT)
        row = lambda const, value, conf="high", key="F:FooWork.state", enum="FooKind": {   # noqa: E731
            "enum": enum, "key": key, "constant": const, "value": value, "confidence": conf, "verdict": "", "src": "t:1"}
        rows = [row("FOO_KIND_RUN", 3),                      # a rule would rewrite `work->state == 3`: literal-left
                row("FOO_KIND_STOP", 9),                     # the header says 7
                row("FOO_KIND_PAUSE", 5),                    # not in any header
                row("FOO_KIND_STOP", 7, "low"),              # low rows are not applied
                row("FOO_FLAG_A", 1, "medium", "F:FooWork.flags", "FooFlag"),  # constant exists, family has a rule, no site carries 1: ok
                row("FOO_KIND_NONE", None)]
        res = E.check_rows(rows, [str(self.root / "src" / "foo.c")])
        self.assertEqual([r["status"] for r in res], ["literal-left", "value-differs", "no-constant", "skipped", "ok", "unreadable"])
        self.assertIn("1 site(s)", res[0]["detail"])
        self.assertIn("src/foo.c:2", res[0]["detail"])
        self.assertIn("foo-state-cmp", res[0]["rules"])
        # a family nobody wrote a rule for
        self.install(self.RULES_TEXT.split("rule foo-state-cmp")[0])
        res = E.check_rows([row("FOO_KIND_RUN", 3)], [str(self.root / "src" / "foo.c")])
        self.assertEqual(res[0]["status"], "no-rule")
        self.assertIn("rule", res[0]["detail"])

    def test_minor_id_rows_are_covered_by_the_pair_rule(self):
        # R5-E2: a (major, minor) pair is rewritten by `fldminor-pair` for every minor_* family, so a minor id row needs no rule of its own
        self.install(self.RULES_TEXT)
        row = {"enum": "FldMinorIdBlock", "key": "F:MtScene.fldMinorId", "constant": "FLD_MINOR_BLOCK_FIXED_50", "value": 50,
               "confidence": "high", "verdict": "", "src": "t:1"}
        res = E.check_rows([row], [str(self.root / "src" / "foo.c")])[0]
        self.assertEqual(res["status"], "ok", res["detail"])
        self.assertIn("fldminor-pair", res["rules"])

    def test_a_row_whose_census_key_no_rule_selects_is_unfinished_even_when_the_family_has_rules(self):
        self.install(self.RULES_TEXT)
        row = lambda key, const, value, enum="FooKind": {   # noqa: E731
            "enum": enum, "key": key, "constant": const, "value": value, "confidence": "high", "verdict": "", "src": "t:1"}
        rows = [row("F:FooWork.state", "FOO_KIND_RUN", 3),            # foo-state-cmp names `state`: selected, and a site is left
                row("F:FooWork.mode", "FOO_KIND_RUN", 3),             # the family has rules, none names `mode`
                row("A:fooStart:1", "FOO_KIND_STOP", 7),              # foo-start-call: fooStart argument 1
                row("A:fooStart:0", "FOO_KIND_STOP", 7),              # argument 0 is not selected
                row("F:FooWork.flags", "FOO_FLAG_B", 0x20, "FooFlag"),   # foo-flag-bits: a flagbits rule's member defaults to `flags`
                row("F:FooWork.flags[]", "FOO_FLAG_B", 0x20, "FooFlag"),
                row("free text key", "FOO_KIND_RUN", 3)]              # not a census key: the family-level check only
        res = E.check_rows(rows, [str(self.root / "src" / "foo.c")])
        self.assertEqual([r["status"] for r in res],
                         ["literal-left", "no-rule-for-key", "literal-left", "no-rule-for-key", "literal-left", "literal-left", "literal-left"])
        self.assertEqual(res[0]["rules"], ["foo-state-cmp"])
        self.assertIn("F:FooWork.mode", res[1]["detail"])
        self.assertIn("magic_dossier.py F:FooWork.mode --rule", res[1]["detail"])
        self.assertEqual(res[2]["rules"], ["foo-start-call"])
        # rule_covers_key on its own
        by = {r["name"]: r for r in E.RULES[E.NPY_RULES:]}
        self.assertTrue(E.rule_covers_key(by["foo-state-cmp"], "F:FooWork.state"))
        self.assertFalse(E.rule_covers_key(by["foo-state-cmp"], "A:fooStart:1"))
        self.assertFalse(E.rule_covers_key(by["foo-start-call"], "F:FooWork.state"))
        self.assertTrue(E.rule_covers_key({"kind": "cmp", "names": ["local"], "func": "^foo"}, "L:fooMain:local"))
        self.assertFalse(E.rule_covers_key({"kind": "cmp", "names": ["local"], "func": "^foo"}, "L:barMain:local"))
        self.assertTrue(E.rule_covers_key({"kind": "cmp", "names": ["gThing"]}, "G:gThing"))
        self.assertTrue(E.rule_covers_key({"kind": "getcmp", "getters": ["datGetTime"]}, "C:datGetTime"))
        self.assertTrue(E.rule_covers_key({"kind": "mask", "ands": ["bad"]}, "F:DatUnit.bad"))
        self.assertTrue(E.rule_covers_key({"kind": "switchexpr", "switchexprs": ["x"]}, "F:Any.thing"))     # an expression selector: assumed to cover
        self.assertTrue(E.rule_covers_key({"kind": "call", "param": "skillId"}, "A:datCalcHasSkill:1"))       # by prototype parameter name

    def test_a_declaration_only_family_needs_no_rule(self):
        row = {"enum": "FooKind", "key": "", "constant": "FOO_KIND_STOP", "value": 7, "confidence": "high", "verdict": "", "src": "t:1"}
        foo = "family foo\n  enum: include/Test/fooIds.h FooKind\n  include: Test/fooIds.h\n"
        self.install(foo)
        self.assertEqual(E.check_rows([row], [str(self.root / "src" / "foo.c")])[0]["status"], "no-rule")
        self.install(foo + "  declaration_only: yes\n")
        res = E.check_rows([row], [str(self.root / "src" / "foo.c")])[0]
        self.assertEqual((res["status"], res["family"]), ("ok", "foo"))
        self.assertIn("declaration-only", res["detail"])
        self.assertTrue(E.FAMILIES["foo"].decl_only)

    def test_check_rows_is_ok_once_the_sites_are_rewritten_and_the_census_finds_nothing_left(self):
        self.install(self.RULES_TEXT)
        src = self.root / "src" / "foo.c"
        text = src.read_text(encoding="latin-1")
        _t, edits = E.scan(str(src), {"foo-state-cmp", "foo-start-call"})
        for e in sorted((e for e in edits if e.new), key=lambda e: -e.start):
            text = text[:e.start] + e.new + text[e.end:]
        src.write_text(text, encoding="latin-1", newline="")
        row = {"enum": "FooKind", "key": "F:FooWork.state", "constant": "FOO_KIND_RUN", "value": 3, "confidence": "high", "verdict": "", "src": "t:1"}
        self.assertEqual(E.check_rows([row], [str(src)])[0]["status"], "ok")
        # the census still sees a literal 3 at the key (a site no rule selects): census-left, with the file and line
        census = {("F:FooWork.state", 3): [("src/other.c", 12)]}
        res = E.check_rows([row], [str(src)], census)[0]
        self.assertEqual(res["status"], "census-left")
        self.assertIn("src/other.c:12", res["detail"])
        self.assertEqual(E.check_rows([dict(row, key="free text key")], [str(src)], census)[0]["status"], "ok")   # unparsable key: no census check

    def test_census_literals_reads_the_readability_raw_file(self):
        import json
        raw = self.root / "raw.json"
        raw.write_text(json.dumps({"units": 1, "raw": {"magic": [["src/a.c", 3, 1, "F:W.x", "cmp", 7, 0], ["src/a.c", 9, 1, "F:W.x", "mask", -1, 0]]}}))
        got = E.census_literals(str(raw))
        self.assertEqual(got[("F:W.x", 7)], [("src/a.c", 3)])
        self.assertEqual(got[("F:W.x", 0xffffffff)], [("src/a.c", 9)])

    def test_export_of_a_declared_rule_parses_back(self):
        self.install(self.RULES_TEXT)
        for r in E.RULES[E.NPY_RULES:]:
            back = E.parse_rule_text(E.rule_to_text(r))[1]
            self.assertEqual([E.canonical_rule(x) for x in back], [E.canonical_rule(r)])
        with self.assertRaises(ValueError):
            E.rule_to_text(dict(E.RULES[0], surprise=1))     # an attribute the format cannot hold is an error, never dropped

    def test_a_drafted_rule_file_runs_end_to_end_over_a_source_tree(self):
        """The workflow of a lane: a reviewed row -> a record in a rule file -> --list / --check / --apply, with no Python edit."""
        import contextlib
        import io
        src = self.root / "src" / "Battle"
        src.mkdir()
        (src / "x.c").write_text("void f(BtlUnit* unit, BtlUnit* other) {\n    switch (unit->charId) { case 2: break; case 9: break; case 0xc2: break; }\n"
                                 "    if (other->charId == 3) { }\n}\n", encoding="latin-1", newline="")
        draft = self.root / "draft.txt"
        draft.write_text("rule demo-party-switch\n  kind: cmp\n  family: pc\n  names: charId\n  recv: ^unit->$\n  files: ^src/Battle/x\\.c$\n"
                         "  evidence: BtlUnit.charId of a party member is a PcId 2..10 (the party switch of the voice code)\n", encoding="utf-8")
        old_src = E.SRC_ROOT
        try:
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                E.main(["--rule-file", str(draft), "--src", str(self.root / "src"), "--list", "demo-party-switch"])
            lines = [ln for ln in out.getvalue().splitlines() if ln.startswith("src/")]
            self.assertEqual(lines, ["src/Battle/x.c:2  2 -> PC_YUKARI", "src/Battle/x.c:2  9 -> PC_SHINJIRO_OR_METIS"])   # 0xc2: no PcId; `other->` not the receiver
            self.assertEqual([r["name"] for r in E.RULES][-1], "demo-party-switch")
            row = self.root / "rows.tsv"
            row.write_text("PcId\tF:BtlUnit.charId\tPC_YUKARI\t2\thigh\tevidence\t\n", encoding="utf-8")
            out = io.StringIO()
            with contextlib.redirect_stdout(out), self.assertRaises(SystemExit) as cm:
                E.main(["--rule-file", str(draft), "--src", str(self.root / "src"), "--check", "--rows", str(row)])
            self.assertEqual(cm.exception.code, 1)             # a site is still left to rewrite
            self.assertIn("LITERAL-LEFT", out.getvalue())
            self.assertIn("PC_YUKARI", out.getvalue())
        finally:
            E.SRC_ROOT = old_src

    def test_the_committed_rule_file_is_clean(self):
        errors = [p for p in E.rule_file_problems() if "WARNING" not in p]
        self.assertEqual(errors, [])


if __name__ == "__main__":
    unittest.main()
