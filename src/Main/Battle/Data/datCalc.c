#include "Main/Battle/Data/datCalc.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Battle/btlSkillData.h"
#include "Battle/btlMessageIds.h"
#include "Kosaka/k_assert.h"
#include "Graphics/Effect/effMisc.h"
#include "datCalendar.h"
#include "Main/Battle/Data/datScript.h"
#include "GameIds/elementIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/skillIds.h"
#include "GameIds/charIds.h"
#include "pcId.h"
#include "GameIds/hitIds.h"
#include "GameIds/equipEffectIds.h"
#include "g_flags.h"
#include "GameIds/arcanaIds.h"
#include "Main/Battle/Data/datBuffIds.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "GameIds/equipTypes.h"
#include "GameIds/itemIds.h"

extern f32 sqrtf(f32);
extern void* datGetSkillCardRecord(s16 itemId);
/* W419 scenario prototype probe: datGetScenarioMode(void) changed datCalcGetUnitAffinity
 * nd2428/object4584 to nd2780/object4584; retained old-style declaration. */
extern void datScriptSetCalculationResult(s32 value);
s32 datCalcPcHasEquipmentEffect(u16 pcId, u16 equipEffectId);
u8 datCalcGetNaturalStat(DatUnit* unit, u32 statId);
s8 datCalcGetPackedBuffLevel(DatUnit* unit, u8 index);
void datCalcSetPackedBuffLevel(DatUnit* unit, u8 index, s8 level);
void datCalcSetPackedBuffTurns(DatUnit* unit, u8 index, s8 level);
s8 datCalcAddBuffLevel(DatUnit* unit, u8 buffIndex, s8 delta);
void datCalcClearBuff(DatUnit* unit, u32 buffIndex);
s8 datCalcGetBuffLevel(DatUnit* unit, u32 buffIndex);
u32 datCalcRollBadStatus(u16 skillId, DatUnit* source, DatUnit* target);
u16 datCalcGetAttackSkillId(DatUnit* unit);
u16 datCalcGetSkillCardSkillId(u16 itemId);
void datCalcInitializeCharacter(u16 characterId);
extern f32 datScriptEvalTerm(u32 term, s32 parameter);
// 3 bytes. Rate of one buff-level step (-1, 0, +1) from the table at gDatBuffRateTable.
typedef struct DatCalcRateRow
{
    u8 rate[3];
} DatCalcRateRow;
extern DatCalcRateRow* gDatBuffRateTable;

extern u8 gDatWeaponHitCounts[8];
extern u8* gDatWeaponAttackVariants;


typedef struct DatCalcEquipmentEffect
{
    u8 pad_00[0x1c];
    u32 skillId;
    u8 tradeValue[4];
} DatCalcEquipmentEffect;

u32 datCalcGetUnitSkillSlotCount(void);


static u32 sPrevPercentRand; // 007ce510

/* Return a random number below max. For max 100 (percent, DATCALC_RAND_PERCENT) it adds two 12-bit draws modulo 4096 and
 * divides by 41 (0..99); if that result is within 3 of the previous percent roll (sPrevPercentRand) it rolls once more.
 * Any other max uses one draw modulo max. */
// FUN_002ffbc0
u32 datCalcRand(u32 max)
{
    u32 rand;

    K_ASSERT(max != 0, 26);

    if (max == DATCALC_RAND_PERCENT)
    {
        rand = (((effMiscRand(NULL) % 4096) + (effMiscRand(NULL) % 4096)) % 4096) / 41;
        
        if (sPrevPercentRand >= rand - 3 && 
            sPrevPercentRand <= rand + 3)
        {
            rand = (((effMiscRand(NULL) % 4096) + (effMiscRand(NULL) % 4096)) % 4096) / 41;
        }

        sPrevPercentRand = rand;
    }
    else
    {
        rand = effMiscRand(NULL) % max;
    }

    return rand;
}

// FUN_002ffcc0
u8 datCalcGetLevel(DatUnit* unit){
    u8 level;
    DatPersonaWork* persona;

    if (unit->flags & UNIT_FLAG_ENEMY || IS_HERO(unit->id))
    {
        level = unit->level;
    }
    else
    {
        persona = datPersonaGetByPcId(unit->id);
        K_ASSERT(persona != NULL, 66);

        level = datPersonaGetLevel(persona);
    }

    K_ASSERT(level > 0, 70);

    return level;
}

// FUN_002ffd70
u16 datCalcGetHp(DatUnit* unit)
{
    return unit->hp;
}

// FUN_002ffd80
u16 datCalcGetSp(DatUnit* unit)
{
    return unit->sp;
}

// FUN_002ffd90
void datCalcSetHp(DatUnit* unit, u16 hp)
{
    if (hp > 999 && !(unit->flags & UNIT_FLAG_ENEMY))
    {
        hp = 999;
    }

    unit->hp = hp;
}

// FUN_002ffdc0
void datCalcSetSp(DatUnit* unit, u16 sp)
{
    if (sp > 999 && !(unit->flags & UNIT_FLAG_ENEMY))
    {
        sp = 999;
    }

    unit->sp = sp;
}

/* Maximum HP of a unit: the base HP (enemy table row or the party level table) plus the HP Up skills' percentages of
 * it, plus the flat HP of worn HP Up equipment (10..100 per piece); party members are capped at 999. */
// FUN_002ffdf0
u16 datCalcGetMaxHp(DatUnit* unit)
{
    s32 hp;
    s32 result;
    s32 baseHp;
    u16 rawBaseHp;
    u16 pcId;
    hp = 0;
    pcId = unit->id;

    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        K_ASSERT(pcId < 0x150, 169);
        rawBaseHp = gBtlEnemyDataTable[pcId].hp;
    }
    else
    {
        K_ASSERT(pcId < PC_MAX, 172);
        rawBaseHp = datGetBaseMaxHp((s16)pcId);
    }
    baseHp = rawBaseHp;

    if (datCalcHasSkill(unit, SKILL_HP_UP_1))
    {
        hp += (baseHp * 10) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_HP_UP_2))
    {
        hp += (baseHp * 20) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_HP_UP_3))
    {
        hp += (baseHp * 30) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_HP_UP_HIGH))
    {
        hp += (baseHp * 50) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_HP_UP))
    {
        hp += baseHp;
    }
    if (datCalcHasSkill(unit, SKILL_SP_UP))
    {
        hp -= (baseHp * 50) / 100;
    }

    hp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_HP_UP_10) * 10;
    hp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_HP_UP_20) * 20;
    hp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_HP_UP_30) * 30;
    hp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_HP_UP_40) * 40;
    hp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_HP_UP_50) * 50;
    hp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_HP_UP_100) * 100;
    result = baseHp + hp;

    if (!(unit->flags & UNIT_FLAG_ENEMY))
    {
        if (999 < result)
        {
            result = 999;
        }
    }

    return (u16)result;
}

/* Maximum SP of a unit: the base SP (enemy table row or the party level table) plus the SP Up skills' percentages of
 * it, plus the flat SP of worn SP Up equipment (10..100 per piece); party members are capped at 999. */
// FUN_00300100
u16 datCalcGetMaxSp(DatUnit* unit)
{
    s32 baseSp;
    s32 bonusSp;
    s32 maximumSp;
    u16 tableSp;

    bonusSp = 0;
    baseSp = unit->id;
    if ((unit->flags & UNIT_FLAG_ENEMY) != 0)
    {
        if ((u16)baseSp >= 0x150)
        {
            K_ASSERT(false, 0xc3);
        }
        tableSp = gBtlEnemyDataTable[baseSp & 0xFFFF].sp;
    }
    else
    {
        if ((u16)baseSp >= PC_MAX)
        {
            K_ASSERT(false, 0xc6);
        }
        tableSp = (u16)datGetBaseMaxSp((s16)baseSp);
    }
    baseSp = tableSp & 0xFFFF;
    if (datCalcHasSkill(unit, SKILL_SP_UP_1) != 0)
    {
        bonusSp += (baseSp * 0xA) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_SP_UP_2) != 0)
    {
        bonusSp += (baseSp * 0x14) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_SP_UP_3) != 0)
    {
        bonusSp += (baseSp * 0x1E) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_SP_UP_HIGH) != 0)
    {
        bonusSp += (baseSp * 0x32) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_HP_UP) != 0)
    {
        bonusSp -= (baseSp * 0x32) / 100;
    }
    if (datCalcHasSkill(unit, SKILL_SP_UP) != 0)
    {
        bonusSp += baseSp;
    }
    bonusSp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_SP_UP_10) * 0xA;
    bonusSp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_SP_UP_20) * 0x14;
    bonusSp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_SP_UP_30) * 0x1E;
    bonusSp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_SP_UP_40) * 0x28;
    bonusSp += datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_SP_UP_50) * 0x32;
    maximumSp = baseSp + (bonusSp + (datCalcCountEquipmentWithEffect(unit, EQUIP_EFFECT_SP_UP_100) * 0x64));
    if ((unit->flags & UNIT_FLAG_ENEMY) == 0)
    {
        if (maximumSp > 0x3E7)
        {
            maximumSp = 0x3E7;
        }
    }
    return maximumSp & 0xFFFF;
}

#pragma push
#pragma auto_inline on
// FUN_00300410
s32 datCalcAddHp(DatUnit *unit,s32 hpDelta)

{
  s32 maxHp;
  s32 newHp;

  newHp = unit->hp + hpDelta;
  if (newHp < 0) {
    newHp = 0;
  }
  maxHp = datCalcGetMaxHp(unit) & 0xFFFF;
  if (maxHp < newHp) {
    newHp = maxHp;
  }
  unit->hp = (u16)newHp;
  return newHp & 0xFFFF;
}
#pragma pop

#pragma push
#pragma auto_inline on
// FUN_00300480
s32 datCalcAddSp(DatUnit *unit,s32 spDelta)

{
  s32 maxSp;
  s32 newSp;

  newSp = unit->sp + spDelta;
  if (newSp < 0) {
    newSp = 0;
  }
  maxSp = datCalcGetMaxSp(unit);
  if (maxSp < newSp) {
    newSp = maxSp;
  }
  unit->sp = (u16)newSp;
  return newSp & 0xFFFF;
}
#pragma pop

#pragma push
#pragma auto_inline on
// FUN_003004f0
u32 datCalcSetBadStatus(DatUnit* unit, u32 badStatus)
{
    u32 low;

    low = badStatus & UNIT_BADSTATUS_STATUS_MASK;

    if (low != 0)
    {
        unit->bad = (unit->bad & UNIT_BADSTATUS_FLAG_MASK) | low;
    }

    return unit->bad |= (badStatus & UNIT_BADSTATUS_FLAG_MASK);
}
#pragma pop

// FUN_00300530
u32 datCalcGetBadStatusNoDown(DatUnit* unit)
{
    return unit->bad & UNIT_BADSTATUS_STATUS_MASK;
}

/* W323 measured: opt_loop_invariants on nd116 -> 93, object 280/288; reset nd116, object 284/288. */
// FUN_00300550
u32 datCalcGetBadStatus(DatUnit* unit)
{
    return unit->bad;
}
#pragma push
#pragma auto_inline on
// FUN_00300560
u32 datCalcClearBadStatus(DatUnit* unit, u32 badStatus)
{
    return unit->bad &= ~badStatus;
}
#pragma pop

/* Retail expands this into datCalcWouldSkillHaveEffect (no caller before 0x3068d0 in this unit calls it); callee-scoped auto_inline. */
#pragma push
#pragma auto_inline on
// FUN_00300580
u32 datCalcChkBadStatus(DatUnit* unit, u32 badStatus)
{
    return (unit->bad & badStatus) != 0;
}
#pragma pop

// FUN_003005a0
u32 datCalcGetUnitPhysicalCondition(DatUnit* unit)
{
    /* Retail's view in this function (config/retail_view_allowlist.txt): the returned halfword is handed on as the full word, with no andi 0xFFFF. */
    extern u32 datGetPhysicalCondition(s16 pcId);

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0)
    {
        return 0;
    }

    return datGetPhysicalCondition((s16)unit->id);
}

// W415 census recheck: datCalcHasSkill direct call sequence matches retail; no call-census defect.
/* measured: datCalcHasSkill MATCH only with opt_loop_invariants on (MISMATCH nd 102 without). */
#pragma opt_loop_invariants on
/* True when the unit knows the skill: it is among its skills, or (party) the worn accessory's effect stands in for it. */
// FUN_003005e0
u32 datCalcHasSkill(DatUnit* unit, u16 skillId)
{
    DatCalcEquipmentEffect* accessoryEffect;
    u16* skills;
    u16 count;
    u16 i;
    u16 pcId;
    s16 equipmentIdx;
    u16 equipmentId;

    count = (u16)datCalcGetUnitSkillSlotCount();
    skills = datCalcGetUnitSkills(unit);

    for (i = 0; i < count; i++)
    {
        if (skills[i] == skillId)
        {
            return 1;
        }
    }

    if (!(unit->flags & UNIT_FLAG_ENEMY))
    {
        pcId = unit->id;
        equipmentIdx = datGetEquipmentIdx(pcId, EQUIPMENT_TYPE_ACCESSORY);
        if (equipmentIdx >= 0)
        {
            equipmentId = datGetEquipmentId(pcId, equipmentIdx);
            accessoryEffect = datGetAccessoryRecord((s16)equipmentId);

            if (accessoryEffect != NULL && accessoryEffect->skillId == skillId)
            {
                return 1;
            }
        }
    }

    return 0;
}
#pragma opt_loop_invariants reset

// FUN_00300700
u32 datCalcUnitHasItem(DatUnit* unit, s16 itemId)
{
    s32 found;
    /* Retail's view in this function (config/retail_view_allowlist.txt): the u16 count is tested as the returned word, with the (u16) cast below as the only narrowing. */
    extern u32 datGetItemCount();

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        return 0;
    }
    found = (u16)datGetItemCount((s16)unit->id, itemId);
    return found > 0;
}

// FUN_00300750
s32 datCalcPcHasEquipmentEffect(u16 pcId, u16 equipEffectId)
{
    s32 pc;
    s16 equipmentIdx;
    u16 equipmentEffect;
    u32 target;
    /* Retail's view in this function (config/retail_view_allowlist.txt): the s16 index is taken from the returned word, with no sll/sra. */
    extern u32 datGetEquipmentIdx();
    /* Retail's view in this function (config/retail_view_allowlist.txt): the pc id goes to datGetEquipmentEffect as the full word, with no dsll32/dsra32. */
    extern u8 datGetEquipmentEffect(s32 pcId, s32 equipmentIdx);

    K_ASSERT(pcId < PC_MAX, 0x259);
    pc = (s16)pcId;
    target = equipEffectId & 0xffff;
    equipmentIdx = datGetEquipmentIdx(pc, EQUIPMENT_TYPE_WEAPON);
    equipmentEffect = datGetEquipmentEffect(pc, equipmentIdx);
    if (target == (equipmentEffect & 0xff)) {
        return true;
    }
    equipmentIdx = datGetEquipmentIdx(pc, EQUIPMENT_TYPE_ARMOR);
    equipmentEffect = datGetEquipmentEffect(pc, equipmentIdx);
    if (target == (equipmentEffect & 0xff)) {
        return true;
    }
    equipmentIdx = datGetEquipmentIdx((s16)pcId, EQUIPMENT_TYPE_BOOTS);
    equipmentEffect = datGetEquipmentEffect((s16)pcId, equipmentIdx);
    return target == (equipmentEffect & 0xff);
}


/* Counts how many of a pc's worn weapon, armor and boots carry the equipment effect id (pc id version of
 * datCalcCountEquipmentWithEffect). */
// FUN_00300870
u16 datCalcCountEquipmentWithEffectById(u16 pcId, u16 effect)
{
    u16 count;
    s16 equipmentIdx;
    u8 equipmentEffect;
    u32 effectId;
    s16 firstPcId;

    K_ASSERT(pcId < PC_MAX, 646);

    count = 0;
    firstPcId = (s16)pcId;
    effectId = effect;

    equipmentIdx = datGetEquipmentIdx(firstPcId, EQUIPMENT_TYPE_WEAPON);
    equipmentEffect = datGetEquipmentEffect(firstPcId, equipmentIdx);
    if (effectId == equipmentEffect)
    {
        count++;
    }

    equipmentIdx = datGetEquipmentIdx((s16)pcId, EQUIPMENT_TYPE_ARMOR);
    equipmentEffect = datGetEquipmentEffect((s16)pcId, equipmentIdx);
    if (effectId == equipmentEffect)
    {
        count++;
    }

    equipmentIdx = datGetEquipmentIdx((s16)pcId, EQUIPMENT_TYPE_BOOTS);
    equipmentEffect = datGetEquipmentEffect((s16)pcId, equipmentIdx);
    if (effectId == equipmentEffect)
    {
        count++;
    }

    return count;
}

/* Counts how many of a unit's worn weapon, armor and boots carry the equipment effect id; 0 for enemies. */
// FUN_003009a0
u16 datCalcCountEquipmentWithEffect(DatUnit* unit, u16 effect)
{
    u16 pcId;
    u16 count;
    s16 equipmentIdx;
    u8 equipmentEffect;
    u32 effectId;
    s16 firstPcId;

    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        return 0;
    }

    pcId = unit->id;
    K_ASSERT(pcId < PC_MAX, 646);

    count = 0;
    firstPcId = (s16)pcId;
    effectId = effect;

    equipmentIdx = datGetEquipmentIdx(firstPcId, EQUIPMENT_TYPE_WEAPON);
    equipmentEffect = datGetEquipmentEffect(firstPcId, equipmentIdx);
    if (effectId == equipmentEffect)
    {
        count++;
    }

    equipmentIdx = datGetEquipmentIdx((s16)pcId, EQUIPMENT_TYPE_ARMOR);
    equipmentEffect = datGetEquipmentEffect((s16)pcId, equipmentIdx);
    if (effectId == equipmentEffect)
    {
        count++;
    }

    equipmentIdx = datGetEquipmentIdx((s16)pcId, EQUIPMENT_TYPE_BOOTS);
    equipmentEffect = datGetEquipmentEffect((s16)pcId, equipmentIdx);
    if (effectId == equipmentEffect)
    {
        count++;
    }

    return count;
}





// FUN_00300af0
s32 datCalcIsSkillUsableInCamp(u16 skillId)
{
    s32 index;
    BtlSkillData* skill;

    index = skillId;
    if (index >= 0x1D0) {
        return 0;
    }
    skill = gBtlSkillTable + index;
    if (skill->flags & BTL_SKILL_FLAG_WEAPON) {
        return 0;
    }
    return (skill->flags2 & 1) != 0;
}





// Provisional name: ran (3 calls in a fight) but the 1..99 clamp and the enemy-table vs party-persona source are read from the body only
// FUN_00300b60
u8 datCalcGetNaturalStat(DatUnit* unit, u32 statId)
{
    u16 id;
    u8 value;
    u32 check;
    BtlEnemyData* table;
    /* Retail's view in this function (config/retail_view_allowlist.txt): statId goes to datPersonaGetNaturalStatByPcId as the full word, with no andi 0xFFFF. */
    extern u8 datPersonaGetNaturalStatByPcId(u16 pcId, u32 statId);

    K_ASSERT((s32)(statId & 0xffff) >= 0 && (s32)(statId & 0xffff) < 5, 0x2e1);
    id = unit->id;
    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        K_ASSERT(id < 0x150, 0x2e8);
        table = gBtlEnemyDataTable;
        value = table[id].stats[(u16)statId];
    } else {
        check = id;
        K_ASSERT((s32)check < 0xb, 0x2eb);
        value = datPersonaGetNaturalStatByPcId(id, statId);
    }
    if ((s32)value <= 0) {
        value = 1;
    } else if (99 < value) {
        value = 99;
    }
    return value;
}





// FUN_00300c90
u8 datCalcGetTotalStat(DatUnit* unit, u32 statId)
{
    u8 value;
    /* Retail's view in this function (config/retail_view_allowlist.txt): statId goes to datPersonaGetStatWithEquipmentByPcId as the full word, with no andi 0xFFFF. */
    extern u8 datPersonaGetStatWithEquipmentByPcId(u16 pcId, u32 statId);

    K_ASSERT((s32)(statId & 0xffff) >= 0 && (s32)(statId & 0xffff) < 5, 0x304);
    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        value = datCalcGetNaturalStat(unit, statId);
    } else {
        K_ASSERT(unit->id < 11, 0x30b);
        value = datPersonaGetStatWithEquipmentByPcId(unit->id, statId);
    }
    if ((s32)value <= 0) {
        value = 1;
    } else if (99 < value) {
        value = 99;
    }
    return value;
}





/* Builds the PASSIVESKILL_FLAG_* mask of the recovery passives the unit has (Regenerate 1-3, Invigorate 1-3, Spring of
 * Life 1-2), through datCalcHasSkill. */
// FUN_00300d80
u32 datCalcGetPassiveSkillFlags(DatUnit* unit)
{
    u32 flags;

    flags = 0;

    if (datCalcHasSkill(unit, SKILL_REGENERATE_1))
    {
        flags |= PASSIVESKILL_FLAG_REGENERATE1;
    }
    if (datCalcHasSkill(unit, SKILL_REGENERATE_2))
    {
        flags |= PASSIVESKILL_FLAG_REGENERATE2;
    }
    if (datCalcHasSkill(unit, SKILL_REGENERATE_3))
    {
        flags |= PASSIVESKILL_FLAG_REGENERATE3;
    }

    if (datCalcHasSkill(unit, SKILL_INVIGORATE_1))
    {
        flags |= PASSIVESKILL_FLAG_INVIGORATE1;
    }
    if (datCalcHasSkill(unit, SKILL_INVIGORATE_2))
    {
        flags |= PASSIVESKILL_FLAG_INVIGORATE2;
    }
    if (datCalcHasSkill(unit, SKILL_INVIGORATE_3))
    {
        flags |= PASSIVESKILL_FLAG_INVIGORATE3;
    }

    if (datCalcHasSkill(unit, SKILL_SPRING_OF_LIFE))
    {
        flags |= PASSIVESKILL_FLAG_SPRINGOFLIFE1;
    }
    if (datCalcHasSkill(unit, SKILL_SPRING_OF_LIFE_260))
    {
        flags |= PASSIVESKILL_FLAG_SPRINGOFLIFE2;
    }

    return flags;
}





// Provisional name: which skills the 'barrier' test is for (it shows in the command panel), no run read its result
// FUN_00300e90
u32 datCalcHasBarrierAgainstSkill(DatUnit* unit, u16 skillId)
{
  char buffLevel;
  s16 weaponKind;
  u32 badStatus;
  
  /* At 00300EA4, a1 carries bpcInitEntry's skill ID through unchanged. */
  weaponKind = datCalcGetSkillAttribute(NULL, skillId);
  badStatus = datCalcGetElementBit(weaponKind);
  if ((badStatus & ELEMENT_MASK_NO_DAMAGE) == 0) {
    if ((badStatus & (UNIT_BADSTATUS_DISTRESS | UNIT_BADSTATUS_DIZZY | UNIT_BADSTATUS_FEAR)) != 0) {
      buffLevel = datCalcGetBuffLevel(unit, DAT_BUFF_TETRAKARN);
      if ('\0' < buffLevel) {
        return 1;
      }
    }
    else if ((badStatus & UNIT_BADSTATUS_ORGIA) == 0) {
      buffLevel = datCalcGetBuffLevel(unit, DAT_BUFF_MAKARAKARN);
      if ('\0' < buffLevel) {
        return 1;
      }
    }
  }
  return 0;
}




// FUN_00300f60
s8 datCalcGetPackedBuffLevel(DatUnit* unit, u8 index)
{
    s8 level;
    u16 offset;

    K_ASSERT(index < 0x15, 0x406);
    offset = index >> 1;
    if (index & 1) {
        level = unit->buffLevels[offset] >> 4;
    } else {
        level = unit->buffLevels[offset] & 0xf;
    }
    if (level > 7) {
        level = level - 0xf;
    }
    return level;
}





/* Store a signed 4-bit buff level for a buff index.
 * K_ASSERT(index < 0x15, level in -7..7), writes the 4-bit level (negative levels stored + 0xf) into
 * DatUnit.buffLevels. */
// FUN_00301030
void datCalcSetPackedBuffLevel(DatUnit* unit, u8 index, s8 level)
{
    u16 offset;
    u8 value;

    K_ASSERT(index < 0x15, 0x438);
    K_ASSERT(level <= 7 && level >= -7, 0x439);
    offset = index >> 1;
    if (level < 0) {
        level = level + 0xf;
    }
    if (index & 1) {
        value = unit->buffLevels[offset];
        unit->buffLevels[offset] = (value & 0xf) | ((level & 0xf) << 4);
    } else {
        value = unit->buffLevels[offset];
        unit->buffLevels[offset] = (value & 0xf0) | (level & 0xf);
    }
}





// FUN_00301150
void datCalcSetPackedBuffTurns(DatUnit* unit, u8 index, s8 level)
{
    u16 offset;
    u8 value;

    K_ASSERT(index < 0x15, 0x455);
    K_ASSERT(level >= 0, 0x456);
    offset = index >> 1;
    if (index & 1) {
        value = unit->buffTurns[offset];
        unit->buffTurns[offset] = (value & 0xf) | ((level & 0xf) << 4);
    } else {
        value = unit->buffTurns[offset];
        unit->buffTurns[offset] = (value & 0xf0) | (level & 0xf);
    }
}






/* Packed unit-state prefix shared by the buff and secondary-level helpers. */
// FUN_00301230
s8 datCalcAddBuffLevel(DatUnit* unit, u8 buffIndex, s8 delta)
{
    /* Adjust one packed 4-bit buff level (two per byte, bias 15 for negative levels) by delta, clamped to [-1, 1], and keep the active-buff bitmask in sync. Returns the previous level when delta is 0, else the new level. */
    s32 index;
    u8 byteIndex;
    s32 halfIndex;
    u16 offset;
    s32 odd;
    s32 value;
    s32 current;
    s16 result;
    s8 packed;
    s8 checked;

    index = buffIndex;
    if (index >= 0x15) {
        K_Assert("datCalc.c", 0x46d);
    }
    result = 0;
    if (index < 0x11) {
        if (index >= 0x15) {
            K_Assert("datCalc.c", 0x406);
        }
        byteIndex = buffIndex;
        halfIndex = byteIndex >> 1;
        offset = halfIndex;
        odd = byteIndex & 1;
        if (odd) {
            value = (s8)(unit->buffLevels[offset] >> 4);
        } else {
            value = (s8)(unit->buffLevels[offset] & 15);
        }
        value = (s8)value;
        if (value > 7) {
            value = (s8)(value - 15);
        }
        current = (s8)value;
        if ((s8)delta == 0) {
            return (s8)current;
        }
        result = current + (s8)delta;
        if (result > 1) {
            result = 1;
        } else if (result < -1) {
            result = -1;
        }
        packed = result;
        if (index >= 0x15) {
            K_Assert("datCalc.c", 0x438);
        }
        checked = packed;
        if (checked > 7 || checked < -7) {
            K_Assert("datCalc.c", 0x439);
        }
        offset = halfIndex;
        if (checked < 0) {
            packed = (s8)(checked + 15);
        }
        if (odd) {
            unit->buffLevels[offset] = (unit->buffLevels[offset] & 15) | ((packed & 15) << 4);
        } else {
            unit->buffLevels[offset] = (unit->buffLevels[offset] & 240) | (packed & 15);
        }
        if (result == 0) {
            unit->buffFlags &= ~(1 << index);
        } else {
            unit->buffFlags |= 1 << index;
        }
        if (index >= 0x15) {
            K_Assert("datCalc.c", 0x455);
        }
        offset = halfIndex;
        if (odd) {
            unit->buffTurns[offset] &= 15;
        } else {
            unit->buffTurns[offset] &= 240;
        }
    } else {
        unit->buffFlags |= 1 << index;
    }
    return (s8)result;
}





/* Remove one buff or debuff from a unit.
 * Zeroes the buffLevels and buffTurns nibbles of buff `index` (< 0x11) and clears its bit in buffFlags. */
// FUN_00301540
void datCalcClearBuff(DatUnit* unit, u32 buffIndex)
{
    u16 offset;
    s32 index;

    index = buffIndex & 0xff;
    K_ASSERT(index < 0x15, 0x499);
    if (index < 0x11) {
        K_ASSERT(index < 0x15, 0x438);
        offset = index >> 1;
        if ((index & 1) != 0) {
            unit->buffLevels[offset] = unit->buffLevels[offset] & 0xf;
        } else {
            unit->buffLevels[offset] = unit->buffLevels[offset] & 0xf0;
        }
        K_ASSERT(index < 0x15, 0x455);
        offset = index >> 1;
        if ((index & 1) != 0) {
            unit->buffTurns[offset] = unit->buffTurns[offset] & 0xf;
        } else {
            unit->buffTurns[offset] = unit->buffTurns[offset] & 0xf0;
        }
    }
    unit->buffFlags = unit->buffFlags & ~(1 << index);
}

// FUN_00301690
void datCalcClearAllBuffs(DatUnit* unit)
{
    u32 index;

    for (index = 0; index < 0x15; index = index + 1) {
        K_ASSERT((s32)(index & 0xff) < 0x15, 0x499);
        if ((s32)(index & 0xff) < 0x11) {
            datCalcSetPackedBuffLevel(unit, (u8)index, 0);
            datCalcSetPackedBuffTurns(unit, (u8)index, 0);
        }
        unit->buffFlags = unit->buffFlags & ~(1 << (index & 0xff));
    }
}





/* Level of a buff index (-7..7), or 0/1 for the flag-only buffs 0x11..0x14.
 * For index < 0x11 the signed buff level (same result as datCalcGetPackedBuffLevel), for 0x11..0x14 whether the flag bit is set
 * (0/1); the static inline datCalcGetBuffLevelOrFlag in datCalc.c is the same body (keep the inline's name, name the
 * out-of-line copy ... */
// FUN_00301750
s8 datCalcGetBuffLevel(DatUnit* unit, u32 buffIndex)
{
    s8 level;
    u8 result;
    u8 index;
    u16 offset;
    s32 checked;

    checked = buffIndex & 0xff;
    K_ASSERT(checked < 0x15, 0x4b8);
    if (checked < 0x11) {
        K_ASSERT(checked < 0x15, 0x406);
        index = buffIndex;
        offset = index >> 1;
        if (index & 1) {
            level = unit->buffLevels[offset] >> 4;
        } else {
            level = unit->buffLevels[offset] & 0xf;
        }
        if (7 < level) {
            level = (s8)(level - 0xf);
        }
        return level;
    }
    result = (unit->buffFlags & 1 << checked) != 0;
    return result;
}





// FUN_00301870
void datCalcClearBuffQueue(DatUnit* unit)
{
    unit->buffClearFlags = 0;
}





/* Retail expands the buff level read into datCalcGetBuffMultiplier three times, with the packed-level read left as the call to datCalcGetPackedBuffLevel. */
static inline s8 datCalcGetBuffLevelOrFlag(DatUnit* unit, u8 buffIndex)
{
    u8 result;
    s32 checked;

    checked = buffIndex & 0xff;
    K_ASSERT(checked < 0x15, 0x4b8);
    if (checked < 0x11)
    {
        return datCalcGetPackedBuffLevel(unit, buffIndex);
    }
    result = (unit->buffFlags & 1 << checked) != 0;
    return result;
}

/* Damage/hit multiplier of a unit's buff (Tarukaja/Rakukaja-type levels) for a skill.
 * Float multiplier for buff index (asserts index < 0x15 and level in -1..1) by the unit's side (enemy or not) and the
 * skill id, default 1.0. */
// Provisional name: the meaning of the x1.9 factor ('charged' buffs 0x13 / 0x14) and the buff rate table rows
// FUN_00301880
f32 datCalcGetBuffMultiplier(DatUnit* unit, u8 buffIndex, u16 skillId)
{
    s32 index;
    s8 level;
    u16 enemy;
    u32 rate;
    f32 result;

    index = buffIndex & 0xff;
    K_ASSERT(index < 0x15, 0x4e8);
    level = datCalcGetBuffLevelOrFlag(unit, buffIndex);
    K_ASSERT(level >= -1 && level <= 1, 0x4ec);
    enemy = (unit->flags & UNIT_FLAG_ENEMY) ? 1 : 0;
    result = 1.0f;
    switch (index)
    {
    case DAT_BUFF_PHYSICAL_ATTACK:
        rate = (&gDatBuffRateTable[enemy].rate[1])[level];
        result = (f32)rate / 100.0f;
        if (datCalcGetBuffLevelOrFlag(unit, DAT_BUFF_POWER_CHARGE) > 0)
        {
            result = result * 1.9f;
        }
        break;
    case DAT_BUFF_MAGIC_ATTACK:
        rate = (&gDatBuffRateTable[enemy].rate[1])[level];
        result = (f32)rate / 100.0f;
        if (datCalcGetBuffLevelOrFlag(unit, DAT_BUFF_MIND_CHARGE) > 0)
        {
            result = result * 1.9f;
        }
        break;
    case DAT_BUFF_EVASION:
        rate = (&gDatBuffRateTable[enemy + 2].rate[1])[-level];
        result = (f32)rate / 100.0f;
        break;
    case DAT_BUFF_DEFENSE:
        rate = (&gDatBuffRateTable[enemy].rate[1])[-level];
        result = (f32)rate / 100.0f;
        break;
    case DAT_BUFF_HIT_RATE:
        rate = (&gDatBuffRateTable[enemy + 2].rate[1])[level];
        result = (f32)rate / 100.0f;
        break;
    case DAT_BUFF_POWER_CHARGE:
        if (level > 0)
        {
            result = 1.9f;
        }
        break;
    case DAT_BUFF_MIND_CHARGE:
        if (level > 0)
        {
            result = 1.9f;
        }
        break;
    default:
        break;
    }
    return result;
}





/* Whether a unit has the buffs/debuffs selected by a flag mask (up/down pairs per stat).
 * Flag mask of bit pairs (1 buff 0 up, 2 buff 0 down, 4 buff 1 up, 8 buff 1 down, 0x10/0x20 buff 2, 0x40/0x80 buff 3
 * ...): returns whether the unit's level of that buff is > 0 or < 0 (datCalcGetPackedBuffLevel). */
// FUN_00301ca0
u32 datCalcHasBuffStates(DatUnit* unit, u32 flags)
{
    s32 result;

    if (flags == 0)
    {
        result = false;
    }
    else if (flags & DAT_BUFFMASK_PHYSICAL_ATTACK_UP)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK) > 0;
    }
    else if (flags & DAT_BUFFMASK_PHYSICAL_ATTACK_DOWN)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK) < 0;
    }
    else if (flags & DAT_BUFFMASK_MAGIC_ATTACK_UP)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK) > 0;
    }
    else if (flags & DAT_BUFFMASK_MAGIC_ATTACK_DOWN)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK) < 0;
    }
    else if (flags & DAT_BUFFMASK_EVASION_UP)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_EVASION) > 0;
    }
    else if (flags & DAT_BUFFMASK_EVASION_DOWN)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_EVASION) < 0;
    }
    else if (flags & DAT_BUFFMASK_DEFENSE_UP)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_DEFENSE) > 0;
    }
    else if (flags & DAT_BUFFMASK_DEFENSE_DOWN)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_DEFENSE) < 0;
    }
    else if (flags & DAT_BUFFMASK_HIT_RATE_UP)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_HIT_RATE) > 0;
    }
    else if (flags & DAT_BUFFMASK_HIT_RATE_DOWN)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_HIT_RATE) < 0;
    }
    else if (flags & DAT_BUFFMASK_POWER_CHARGE)
    {
        result = datCalcGetBuffLevelOrFlag(unit, DAT_BUFF_POWER_CHARGE) != 0;
    }
    else if (flags & DAT_BUFFMASK_MIND_CHARGE)
    {
        result = datCalcGetBuffLevelOrFlag(unit, DAT_BUFF_MIND_CHARGE) != 0;
    }
    else if (flags & DAT_BUFFMASK_CRITICAL_UP)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_CRITICAL_UP) != 0;
    }
    else if (flags & DAT_BUFFMASK_CRITICAL_WAY_UP)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_CRITICAL_WAY_UP) != 0;
    }
    else if (flags & DAT_BUFFMASK_TETRAKARN)
    {
        result = datCalcGetBuffLevelOrFlag(unit, DAT_BUFF_TETRAKARN) != 0;
    }
    else if (flags & DAT_BUFFMASK_MAKARAKARN)
    {
        result = datCalcGetBuffLevelOrFlag(unit, DAT_BUFF_MAKARAKARN) != 0;
    }
    else if (flags & DAT_BUFFMASK_FIRE_BREAK)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_FIRE_BREAK) != 0;
    }
    else if (flags & DAT_BUFFMASK_ICE_BREAK)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_ICE_BREAK) != 0;
    }
    else if (flags & DAT_BUFFMASK_WIND_BREAK)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_WIND_BREAK) != 0;
    }
    else if (flags & DAT_BUFFMASK_ELEC_BREAK)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_ELEC_BREAK) != 0;
    }
    else if (flags & DAT_BUFFMASK_AILMENT_RATE_UP)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_AILMENT_RATE_UP) != 0;
    }
    else if (flags & DAT_BUFFMASK_INFINITY)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_INFINITY) != 0;
    }
    else if (flags & DAT_BUFFMASK_VALHALLA)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_VALHALLA) != 0;
    }
    else if (flags & DAT_BUFFMASK_CADENZA)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_CADENZA) != 0;
    }
    else if (flags & DAT_BUFFMASK_MOONLESS_GOWN)
    {
        result = datCalcGetPackedBuffLevel(unit, DAT_BUFF_MOONLESS_GOWN) != 0;
    }
    else if (flags & DAT_BUFFMASK_CLEAR_BUFFS)
    {
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK) > 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK) > 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_EVASION) > 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_DEFENSE) > 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_HIT_RATE) > 0)
        {
            result = false;
        }
        else
        {
            result = true;
        }
    }
    else if (flags & DAT_BUFFMASK_CLEAR_DEBUFFS)
    {
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK) < 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK) < 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_EVASION) < 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_DEFENSE) < 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_HIT_RATE) < 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_FIRE_BREAK) > 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_ICE_BREAK) > 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_WIND_BREAK) > 0 ||
            datCalcGetPackedBuffLevel(unit, DAT_BUFF_ELEC_BREAK) > 0)
        {
            result = false;
        }
        else
        {
            result = true;
        }
    }
    else
    {
        K_ASSERT(false, 0x5a2);
        result = false;
    }

    return result;
}





/* Apply a buff level change to the buffs selected by a bit mask.
 * For each set bit of `mask` calls datCalcAddBuffLevel for the buff index pair (+delta / -delta per pair of
 * attack-defence-agility style buffs). */
// Provisional name: what the mask bits stand for (the body maps each bit to a buff index pair, +delta / -delta, and clears opposing buffs, the bit meaning (skill effect flags) is not decoded)
// FUN_00302380
void datCalcAddBuffLevelsByMask(DatUnit* unit, u32 mask, s8 delta)
{
    if (mask == 0)
    {
        return;
    }
    if ((mask & DAT_BUFFMASK_PHYSICAL_ATTACK_UP) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK, delta);
    }
    if ((mask & DAT_BUFFMASK_PHYSICAL_ATTACK_DOWN) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK, -delta);
    }
    if ((mask & DAT_BUFFMASK_MAGIC_ATTACK_UP) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK, delta);
    }
    if ((mask & DAT_BUFFMASK_MAGIC_ATTACK_DOWN) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK, -delta);
    }
    if ((mask & DAT_BUFFMASK_EVASION_UP) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_EVASION, delta);
    }
    if ((mask & DAT_BUFFMASK_EVASION_DOWN) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_EVASION, -delta);
    }
    if ((mask & DAT_BUFFMASK_DEFENSE_UP) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_DEFENSE, delta);
    }
    if ((mask & DAT_BUFFMASK_DEFENSE_DOWN) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_DEFENSE, -delta);
    }
    if ((mask & DAT_BUFFMASK_HIT_RATE_UP) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_HIT_RATE, delta);
    }
    if ((mask & DAT_BUFFMASK_HIT_RATE_DOWN) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_HIT_RATE, -delta);
    }
    if ((mask & DAT_BUFFMASK_POWER_CHARGE) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_POWER_CHARGE, delta);
    }
    if ((mask & DAT_BUFFMASK_MIND_CHARGE) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_MIND_CHARGE, delta);
    }
    if ((mask & DAT_BUFFMASK_CLEAR_BUFFS) != 0)
    {
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_PHYSICAL_ATTACK, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x0);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_MAGIC_ATTACK, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x1);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_EVASION) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_EVASION, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_EVASION, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x2);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_DEFENSE) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_DEFENSE, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_DEFENSE, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x3);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_HIT_RATE) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_HIT_RATE, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_HIT_RATE, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x4);
        }
    }
    if ((mask & DAT_BUFFMASK_CLEAR_DEBUFFS) != 0)
    {
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK) < 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_PHYSICAL_ATTACK, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_PHYSICAL_ATTACK, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x0);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK) < 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_MAGIC_ATTACK, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_MAGIC_ATTACK, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x1);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_EVASION) < 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_EVASION, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_EVASION, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x2);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_DEFENSE) < 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_DEFENSE, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_DEFENSE, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x3);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_HIT_RATE) < 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_HIT_RATE, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_HIT_RATE, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x4);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_FIRE_BREAK) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_FIRE_BREAK, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_FIRE_BREAK, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0xd);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_ICE_BREAK) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_ICE_BREAK, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_ICE_BREAK, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0xe);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_WIND_BREAK) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_WIND_BREAK, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_WIND_BREAK, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0xf);
        }
        if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_ELEC_BREAK) > 0)
        {
            datCalcSetPackedBuffLevel(unit, DAT_BUFF_ELEC_BREAK, 0);
            datCalcSetPackedBuffTurns(unit, DAT_BUFF_ELEC_BREAK, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x10);
        }
    }
    if ((mask & DAT_BUFFMASK_CRITICAL_UP) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_CRITICAL_UP, delta);
    }
    if ((mask & DAT_BUFFMASK_CRITICAL_WAY_UP) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_CRITICAL_WAY_UP, delta);
    }
    if ((mask & DAT_BUFFMASK_TETRAKARN) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_TETRAKARN, delta);
    }
    if ((mask & DAT_BUFFMASK_MAKARAKARN) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_MAKARAKARN, delta);
    }
    if ((mask & DAT_BUFFMASK_FIRE_BREAK) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_FIRE_BREAK, delta);
    }
    if ((mask & DAT_BUFFMASK_ICE_BREAK) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_ICE_BREAK, delta);
    }
    if ((mask & DAT_BUFFMASK_WIND_BREAK) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_WIND_BREAK, delta);
    }
    if ((mask & DAT_BUFFMASK_ELEC_BREAK) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_ELEC_BREAK, delta);
    }
    if ((mask & DAT_BUFFMASK_AILMENT_RATE_UP) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_AILMENT_RATE_UP, delta);
    }
    if ((mask & DAT_BUFFMASK_INFINITY) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_INFINITY, delta);
    }
    if ((mask & DAT_BUFFMASK_VALHALLA) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_VALHALLA, delta);
    }
    if ((mask & DAT_BUFFMASK_CADENZA) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_CADENZA, delta);
    }
    if ((mask & DAT_BUFFMASK_MOONLESS_GOWN) != 0)
    {
        datCalcAddBuffLevel(unit, DAT_BUFF_MOONLESS_GOWN, delta);
    }
}





/* Apply the unit's queued buff clears.
 * For every bit of DatUnit.buffClearFlags clears that buff's levels and flag (the field comment in datUnit.h says
 * 'Buffs queued to be cleared (see datCalcApplyBuffClearQueue)'). */
// FUN_00302c50
void datCalcApplyBuffClearQueue(DatUnit* unit)
{
    u32 index;
    u32 mask;

    mask = unit->buffClearFlags;
    if (mask != 0) {
        for (index = 0; index < 0x15; index++) {
            if ((mask & (1 << index)) != 0) {
                K_ASSERT((s32)(index & 0xff) < 0x15, 0x499);
                if ((s32)(index & 0xff) < 0x11) {
                    datCalcSetPackedBuffLevel(unit, (u8)index, 0);
                    datCalcSetPackedBuffTurns(unit, (u8)index, 0);
                }
                unit->buffFlags &= ~(1 << (index & 0xff));
            }
        }
        unit->buffClearFlags = 0;
    }
}





/* Read the turn counter of a buff from its packed nibble. */
static inline s8 datCalcGetBuffTurns(DatUnit *unit, u8 index)
{
    /* Getters/setters accept 24 indices, so indices 16..23 reach past buffTurns into the next state field. */
    u16 offset;
    u8* packed;
    /* Retail converts to a signed byte where the two branches merge. */
    s32 level;
    if ((s32)index >= 0x15)
        K_Assert("datCalc.c", 0x421);
    offset = index >> 1;
    if (index & 1)
    {
        packed = &unit->buffTurns[offset];
        level = (s8)(*packed >> 4);
    }
    else
    {
        packed = &unit->buffTurns[offset];
        level = (s8)(*packed & 15);
    }
    return (s8)level;
}

/* Update the turn counter nibble of a buff while retaining its neighbor. */
static inline void datCalcSetBuffTurns(DatUnit *unit, u8 index, s8 level)
{
    u16 offset;
    u8 value;
    u8* packed;

    if ((s32)index >= 0x15)
        K_Assert("datCalc.c", 0x455);
    if (level < 0)
        K_Assert("datCalc.c", 0x456);
    offset = index >> 1;
    if (index & 1) {
        packed = &unit->buffTurns[offset];
        value = *packed;
        *packed = (value & 0xf) | ((level & 0xf) << 4);
    } else {
        packed = &unit->buffTurns[offset];
        value = *packed;
        *packed = (value & 0xf0) | (level & 0xf);
    }
}
/* Advance the turn counter of every active buff of a unit by one.
 * For every buff index 0..0x10 that is active (level from datCalcGetPackedBuffLevel, or the flag bit) raises its turn counter
 * (DatUnit.buffTurns, an unsigned 4-bit counter capped at 15) by 1. */
// FUN_00302D40
void datCalcAdvanceBuffTurns(DatUnit* unit)
{
  s32 checked;
  u32 index;
  s8 active;
  s8 level;

  for (index = 0; index < 0x11; index++) {
    checked = (u8)index;
    if (checked >= 0x15)
      K_Assert("datCalc.c", 0x4b8);
    if (checked < 0x11)
      active = datCalcGetPackedBuffLevel(unit, index % 256U);
    else {
      u8 result = (unit->buffFlags & (1U << checked)) != 0;
      active = result;
    }
    level = datCalcGetBuffTurns(unit, index);
    if (active != 0 && level < 15)
      datCalcSetBuffTurns(unit, index, level + 1);
  }
}





/* Index of a buff that has run out (its turn counter reached 3), or -1.
 * Returns the first active buff index (0..0x10, skipping index 0xb) whose secondary level has reached 3 (indices 8
 * and 9 expire at > 0), else -1. */
// FUN_00302f50
s8 datCalcFindExpiredBuff(DatUnit* unit)
{
    s32 checked;
    u32 index;
    s8 active;
    s8 level;

    for (index = 0; index < 0x11; index++) {
        checked = (u8)index;
        if (checked >= 0x15)
            K_Assert("datCalc.c", 0x4b8);
        if (checked < 0x11)
            active = datCalcGetPackedBuffLevel(unit, index % 256U);
        else {
            u8 result = (unit->buffFlags & (1U << checked)) != 0;
            active = result;
        }
        level = datCalcGetBuffTurns(unit, index);
        if (active != 0 && index != DAT_BUFF_MOONLESS_GOWN) {
            switch (index) {
            case DAT_BUFF_INFINITY:
                if (level > 0) {
                    return (s8)index;
                }
                break;
            case DAT_BUFF_VALHALLA:
                if (level > 0) {
                    return (s8)index;
                }
                break;
            default:
                if (level >= 3) {
                    return (s8)index;
                }
                break;
            }
        }
    }
    return -1;
}





/* W323 measured: opt_common_subs off nd1570 -> 1489, object 2252/2256; reset nd1570. */
#pragma opt_lifetimes on
extern u16* gDatGetsuEiPhasePowerRates;
extern u16* gDatZanEiPhasePowerRates;
extern s32 datCalcPcHasEquipmentEffect(u16 pcId, u16 equipEffectId);

/* Equipment effect test with the enemy short-circuit, expanded in place by several functions of this unit. */
static inline s32 datCalcUnitHasEquipmentEffect(DatUnit* unit, u16 effect)
{
    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        return 0;
    }
    return datCalcPcHasEquipmentEffect(unit->id, effect);
}

/* Equipment effect count with the enemy short-circuit, expanded in place by datCalcCalcDamage. */
static inline u16 datCalcUnitCountEquipmentWithEffect(DatUnit* unit, u16 effect)
{
    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        return 0;
    }
    return datCalcCountEquipmentWithEffectById(unit->id, effect);
}

/* Physical condition of a party member (0 for enemies), expanded in place by datCalcCalcDamage. */
static inline u16 datCalcUnitPhysicalCondition(DatUnit* unit)
{
    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        return 0;
    }
    return datGetPhysicalCondition((s16)unit->id);
}

/* measured: datCalcCalcDamage materialises the flag test as a 0/1 value before branching (sltu, xori); a plain
   `datGetFlag() == 0` branches on the raw result. Same idiom as bpe_main.c firstMessage. */
static inline u32 datCalcFlagClear(s32 flag)
{
    return !(datGetFlag(flag) != 0);
}

/* measured: datCalcCalcDamage adds the bonus after the percentage term (addu operand order); written inline the
   compiler puts the sign-extended bonus first (nd 11 -> 5). */
static inline s32 datCalcAddBonus(s32 value, s32 bonus)
{
    return value + bonus;
}

/* Calculate damage or healing for one skill hit. Channel 1 selects the HP effect and power, channel 2 the SP
 * effect and power. The physical/magic distinction is separate from the choice of channel. */
// FUN_00303130
s32 datCalcCalcDamage(u16 skillId, DatUnit* source, DatUnit* target, u16 hitCount, u16 outcome, u16 hitKind, s32 options, u8 channel)
{
    s32 checkedSkill;
    f32 attack;
    f32 defense;
    f32 status;
    f32 passive;
    u16 current;
    s32 fixed;
    s16 power;
    u16 effect;
    u16 maximum;
    s16 bonus;
    s32 rawElement;
    s32 element;
    s32 work;
    s32 healing;
    s32 damage;

    checkedSkill = skillId;
    if (checkedSkill < 0 || checkedSkill >= 0x270)
    {
        K_Assert(__FILE__, 0x6c3);
    }
    if (checkedSkill >= 0x1d0)
    {
        K_Assert(__FILE__, 0x6c4);
    }
    attack = 1.0f;
    defense = 1.0f;
    status = 1.0f;
    passive = 1.0f;
    healing = 0;
    damage = 0;
    current = 0;
    maximum = 0;
    fixed = 1;
    switch (channel)
    {
    case 1:
        power = gBtlSkillTable[skillId].power;
        effect = gBtlSkillTable[skillId].effectKind;
        bonus = 0;
        current = target->hp;
        maximum = datCalcGetMaxHp(target);
        break;
    case 2:
        power = gBtlSkillTable[skillId].spPower;
        effect = gBtlSkillTable[skillId].spEffectKind;
        bonus = 0;
        current = target->sp;
        maximum = datCalcGetMaxSp(target);
        break;
    default:
        K_Assert(__FILE__, 0x6e3);
        break;
    }
    switch (effect)
    {
    case BTL_SKILL_EFFECT_NONE:
        break;
    case BTL_SKILL_EFFECT_HEAL_FIXED:
        healing = power + bonus;
        break;
    case BTL_SKILL_EFFECT_HEAL_RANDOM:
        healing = datCalcAddBonus(datCalcRand(power), bonus);
        break;
    case BTL_SKILL_EFFECT_HEAL_PERCENT_CURRENT:
        healing = datCalcAddBonus((s32)(current * power) / 100, bonus);
        if (healing <= 0)
        {
            healing = 1;
        }
        break;
    case BTL_SKILL_EFFECT_HEAL_PERCENT_MAX:
        healing = datCalcAddBonus((s32)(maximum * power) / 100, bonus);
        if (healing <= 0)
        {
            healing = 1;
        }
        break;
    case BTL_SKILL_EFFECT_HEAL_FORMULA:
        switch (gBtlSkillTable[skillId].damageClass)
        {
        case BTL_SKILL_DAMAGE_PHYSICAL:
            healing = datScriptRunFormula(DATFORMULA_PHYSICAL, source, target, skillId, channel);
            break;
        case BTL_SKILL_DAMAGE_MAGIC:
            healing = datScriptRunFormula(DATFORMULA_MAGIC_HEALING, source, target, skillId, channel);
            break;
        default:
            K_Assert(__FILE__, 0x710);
            break;
        }
        healing += bonus;
        if (healing <= 0)
        {
            healing = 1;
        }
        fixed = 0;
        break;
    case BTL_SKILL_EFFECT_HEAL_50:
        healing = 50;
        healing += bonus;
        if (healing <= 0)
        {
            healing = 1;
        }
        fixed = 0;
        break;
    case BTL_SKILL_EFFECT_DAMAGE_FIXED:
    case BTL_SKILL_EFFECT_DRAIN_FIXED:
        damage = power + bonus;
        if (effect == BTL_SKILL_EFFECT_DRAIN_FIXED)
        {
            if (current < damage)
            {
                damage = current;
            }
        }
        break;
    case BTL_SKILL_EFFECT_DAMAGE_PERCENT_CURRENT:
        damage = datCalcAddBonus((s32)(current * power) / 100, bonus);
        if (damage <= 0 && power > 0)
        {
            damage = 1;
        }
        break;
    case BTL_SKILL_EFFECT_DAMAGE_PERCENT_MAX:
        damage = datCalcAddBonus((s32)(maximum * power) / 100, bonus);
        if (damage <= 0 && power > 0)
        {
            damage = 1;
        }
        break;
    case BTL_SKILL_EFFECT_DAMAGE_FORMULA:
    case BTL_SKILL_EFFECT_DRAIN_FORMULA:
    case BTL_SKILL_EFFECT_DAMAGE_SPLIT:
        switch (gBtlSkillTable[skillId].damageClass)
        {
        case BTL_SKILL_DAMAGE_PHYSICAL:
            damage = datScriptRunFormula(DATFORMULA_PHYSICAL, source, target, skillId, channel);
            break;
        case BTL_SKILL_DAMAGE_MAGIC:
            damage = datScriptRunFormula(DATFORMULA_MAGIC_DAMAGE, source, target, skillId, channel);
            break;
        default:
            K_Assert(__FILE__, 0x759);
            break;
        }
        damage += bonus;
        switch (effect)
        {
        case BTL_SKILL_EFFECT_DRAIN_FORMULA:
        case BTL_SKILL_EFFECT_DRAIN_FIXED:
            if (current < damage)
            {
                damage = current;
            }
            break;
        }
        if (effect == BTL_SKILL_EFFECT_DAMAGE_SPLIT && hitCount > 1)
        {
            damage = damage / hitCount;
        }
        if (damage <= 0)
        {
            damage = 1;
        }
        fixed = 0;
        break;
    case BTL_SKILL_EFFECT_DAMAGE_50:
        damage = 50;
        damage += bonus;
        if (damage <= 0)
        {
            damage = 1;
        }
        fixed = 0;
        break;
    case BTL_SKILL_EFFECT_REDUCE_TO_POWER:
        if (power + bonus < current)
        {
            damage = current - (power + bonus);
        }
        break;
    case BTL_SKILL_EFFECT_ALL_OUT:
        damage = datCalcAddBonus(datScriptRunFormula(DATFORMULA_ALL_OUT_DAMAGE, source, target, skillId, channel), bonus);
        if (damage <= 0)
        {
            damage = 1;
        }
        fixed = 0;
        break;
    default:
        K_Assert(__FILE__, 0x790);
        break;
    }
    if (fixed == 0 && damage > 0 && !(options & DAT_DAMAGE_SKIP_MODIFIERS))
    {
        rawElement = datCalcGetSkillAttribute(source, skillId);
        switch (gBtlSkillTable[skillId].damageClass)
        {
        case BTL_SKILL_DAMAGE_PHYSICAL:
            attack = datCalcGetBuffMultiplier(source, DAT_BUFF_PHYSICAL_ATTACK, skillId);
            defense = datCalcGetBuffMultiplier(target, DAT_BUFF_DEFENSE, skillId);
            source->buffClearFlags |= DAT_BUFF_BIT(DAT_BUFF_POWER_CHARGE);
            break;
        case BTL_SKILL_DAMAGE_MAGIC:
            attack = datCalcGetBuffMultiplier(source, DAT_BUFF_MAGIC_ATTACK, skillId);
            defense = datCalcGetBuffMultiplier(target, DAT_BUFF_DEFENSE, skillId);
            source->buffClearFlags |= DAT_BUFF_BIT(DAT_BUFF_MIND_CHARGE);
            break;
        default:
            K_Assert(__FILE__, 0x7a8);
            break;
        }
        element = (s16)rawElement;
        switch (element)
        {
        case ELEMENT_FIRE:
            if (datCalcHasSkill(source, SKILL_FIRE_BOOST) || (datCalcUnitCountEquipmentWithEffect(source, EQUIP_EFFECT_FIRE_BOOST) & 0xffff))
            {
                passive *= 1.25f;
            }
            if (datCalcHasSkill(source, SKILL_FIRE_AMP))
            {
                passive *= 1.5f;
            }
            break;
        case ELEMENT_ICE:
            if (datCalcHasSkill(source, SKILL_ICE_BOOST) || (datCalcUnitCountEquipmentWithEffect(source, EQUIP_EFFECT_ICE_BOOST) & 0xffff))
            {
                passive *= 1.25f;
            }
            if (datCalcHasSkill(source, SKILL_ICE_AMP))
            {
                passive *= 1.5f;
            }
            break;
        case ELEMENT_ELEC:
            if (datCalcHasSkill(source, SKILL_ELEC_BOOST) || (datCalcUnitCountEquipmentWithEffect(source, EQUIP_EFFECT_ELEC_BOOST) & 0xffff))
            {
                passive *= 1.25f;
            }
            if (datCalcHasSkill(source, SKILL_ELEC_AMP))
            {
                passive *= 1.5f;
            }
            break;
        case ELEMENT_WIND:
            if (datCalcHasSkill(source, SKILL_WIND_BOOST) || (datCalcUnitCountEquipmentWithEffect(source, EQUIP_EFFECT_WIND_BOOST) & 0xffff))
            {
                passive *= 1.25f;
            }
            if (datCalcHasSkill(source, SKILL_WIND_AMP))
            {
                passive *= 1.5f;
            }
            break;
        }
        if (datCalcChkBadStatus(source, UNIT_BADSTATUS_RAGE) && datCalcHasSkill(source, SKILL_RAGING_TIGER))
        {
            /* Rage with this passive queues a skill-name candidate, not a message row.
             * Explicit result messages take priority. */
            source->passiveTrigger = BTLMSG_SKILL_NAME_BASE + SKILL_RAGING_TIGER;
            passive *= 2.0f;
        }
        if (datCalcIsWeaponSkill(skillId) && !(source->flags & UNIT_FLAG_ENEMY))
        {
            switch (datCalcGetHeldWeaponType(source) & 0xff)
            {
            case 0:
                if (datCalcHasSkill(source, SKILL_1HSWD_MASTER))
                {
                    passive *= 1.25f;
                }
                break;
            case 1:
                if (datCalcHasSkill(source, SKILL_2HSWD_MASTER))
                {
                    passive *= 1.25f;
                }
                break;
            case 2:
                if (datCalcHasSkill(source, SKILL_HEAVY_MASTER))
                {
                    passive *= 1.25f;
                }
                break;
            case 3:
                if (datCalcHasSkill(source, SKILL_FIST_MASTER))
                {
                    passive *= 1.25f;
                }
                break;
            case 4:
                if (datCalcHasSkill(source, SKILL_SPEAR_MASTER))
                {
                    passive *= 1.25f;
                }
                break;
            case 6:
                if (datCalcHasSkill(source, SKILL_BOW_MASTER))
                {
                    passive *= 1.25f;
                }
                break;
            case 7:
                break;
            }
        }
        if (!datCalcIsWeaponSkill(skillId))
        {
            switch (gBtlSkillTable[skillId].damageClass)
            {
            case BTL_SKILL_DAMAGE_PHYSICAL:
                if (datCalcHasSkill(source, SKILL_PHYS_SKILL_UP))
                {
                    passive *= 1.25f;
                }
                break;
            case BTL_SKILL_DAMAGE_MAGIC:
                if (datCalcHasSkill(source, SKILL_MAGIC_SKILL_UP))
                {
                    passive *= 1.25f;
                }
                break;
            default:
                K_Assert(__FILE__, 0x817);
                break;
            }
        }
        if (datCalcHasSkill(target, SKILL_FIRM_STANCE))
        {
            passive *= 0.5f;
        }
        if (datCalcChkBadStatus(source, UNIT_BADSTATUS_ORGIA))
        {
            datGetScenarioMode();
            status *= 1.5f;
        }
        /* Critical multiplies attack by 1.8 (2.2 for an enemy on Hard); double strike by 1.5. Status is separate:
         * source rage x1.5, target rage or overheat x3 each; target distress x1.2 or x1.5 on Hard, DOWN x1.2 or
         * x1.4 on Hard. */
        if (hitKind == BTL_HIT_KIND_CRITICAL)
        {
            if (!(source->flags & UNIT_FLAG_ENEMY))
            {
                datGetFlag(FLG_DIFFICULTY_HARD);
                attack *= 1.8f;
            }
            else
            {
                attack *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 1.8f : 2.2f;
            }
        }
        if (hitKind == BTL_HIT_KIND_DOUBLE_STRIKE)
        {
            datGetFlag(FLG_DIFFICULTY_HARD);
            attack *= 1.5f;
        }
        if (datCalcChkBadStatus(source, UNIT_BADSTATUS_RAGE))
        {
            status *= 1.5f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_RAGE))
        {
            status *= 3.0f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DISTRESS))
        {
            status *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 1.2f : 1.5f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_OVERHEAT))
        {
            status *= 3.0f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
        {
            status *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 1.2f : 1.4f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_ORGIA))
        {
            datGetScenarioMode();
            status *= 0.5f;
        }
        if (source->flags & UNIT_FLAG_ENEMY)
        {
            K_ASSERT(source->id < 0x150, 0x853);
            if (gBtlEnemyDataTable[source->id].flags & BTLENEMY_FLAG_ATTACK_SCALE_75)
            {
                attack *= 0.75f;
            }
        }
        if (datCalcUnitPhysicalCondition(source) == PHYSICAL_CONDITION_TIRED)
        {
            status *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 0.8f : 0.7f;
        }
        else if (datCalcUnitPhysicalCondition(source) == PHYSICAL_CONDITION_SICK)
        {
            status *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 0.8f : 0.5f;
        }
        if (datCalcUnitPhysicalCondition(target) == PHYSICAL_CONDITION_TIRED)
        {
            status *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 1.5f : 1.8f;
        }
        else if (datCalcUnitPhysicalCondition(target) == PHYSICAL_CONDITION_SICK)
        {
            status *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 1.5f : 2.0f;
        }
        switch (gBtlSkillTable[skillId].specialRule)
        {
        case BTL_SKILL_RULE_GETSU_EI:
        {
            u16 phase;

            phase = clndGetCurrentMoonPhase() & 0xff;
            K_ASSERT(phase < 0x1e, 0x86e);
            attack *= (f32)gDatGetsuEiPhasePowerRates[phase] / 100.0f;
            break;
        }
        case BTL_SKILL_RULE_ZAN_EI:
        {
            u16 phase;

            phase = clndGetCurrentMoonPhase() & 0xff;
            K_ASSERT(phase < 0x1e, 0x873);
            attack *= (f32)gDatZanEiPhasePowerRates[phase] / 100.0f;
            break;
        }
        case BTL_SKILL_RULE_VORPAL_BLADE:
        {
            u16 condition;

            condition = datCalcUnitPhysicalCondition(source);
            if (condition == PHYSICAL_CONDITION_GOOD)
            {
                attack *= 1.5f;
            }
            else if (condition == PHYSICAL_CONDITION_GREAT)
            {
                attack *= 2.0f;
            }
            break;
        }
        case BTL_SKILL_RULE_WEARY_THRUST:
        {
            u16 condition;

            condition = datCalcUnitPhysicalCondition(source);
            if (condition == PHYSICAL_CONDITION_TIRED)
            {
                attack *= 1.5f;
            }
            else if (condition == PHYSICAL_CONDITION_SLIGHTLY_SICK)
            {
                attack *= 1.875f;
            }
            else if (condition == PHYSICAL_CONDITION_SICK)
            {
                attack *= 2.2f;
            }
            break;
        }
        case BTL_SKILL_RULE_HEARTBREAKER:
            if (datCalcChkBadStatus(target, UNIT_BADSTATUS_CHARM))
            {
                attack *= 2.0f;
            }
            break;
        case BTL_SKILL_RULE_CRUEL_ATTACK:
            if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
            {
                attack *= 2.0f;
            }
            break;
        }
        if (datCalcIsWeaponSkill(skillId) && (target->flags & UNIT_FLAG_ENEMY) && !(source->flags & UNIT_FLAG_ENEMY))
        {
            K_ASSERT(target->id < 0x150, 0x89b);
            switch (gBtlEnemyDataTable[target->id].arcana)
            {
            case ARCANA_MAGICIAN:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_MAGICIAN))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_MAGICIAN))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_MAGICIAN))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_PRIESTESS:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_PRIESTESS))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_PRIESTESS))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_PRIESTESS))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_EMPRESS:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_EMPRESS))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_EMPRESS))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_EMPRESS))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_EMPEROR:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_EMPEROR))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_EMPEROR))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_EMPEROR))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_HIEROPHANT:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_HIEROPHANT))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_HIEROPHANT))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_HIEROPHANT))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_LOVERS:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_LOVERS))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_LOVERS))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_LOVERS))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_CHARIOT:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_CHARIOT))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_CHARIOT))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_CHARIOT))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_JUSTICE:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_JUSTICE))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_JUSTICE))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_JUSTICE))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_HERMIT:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_HERMIT))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_HERMIT))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_HERMIT))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_FORTUNE:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_FORTUNE))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_FORTUNE))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_FORTUNE))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_STRENGTH:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_STRENGTH))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_STRENGTH))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_STRENGTH))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_HANGED_MAN:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_HANGED_MAN))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_HANGED_MAN))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_HANGED_MAN))
                {
                    attack *= 1.75f;
                }
                break;
            case ARCANA_DEATH:
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_STRONG_VS_DEATH))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_EFFECTIVE_VS_DEATH))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_DEADLY_VS_DEATH))
                {
                    attack *= 1.75f;
                }
                break;
            }
        }
        if (!(target->flags & UNIT_FLAG_ENEMY))
        {
            switch (element)
            {
            case ELEMENT_SLASH:
            case ELEMENT_STRIKE:
            case ELEMENT_PIERCE:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_PHYS_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_PHYS_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_PHYS_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            }
            switch (element)
            {
            case ELEMENT_FIRE:
            case ELEMENT_ICE:
            case ELEMENT_ELEC:
            case ELEMENT_WIND:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_MAGIC_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_MAGIC_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_MAGIC_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            }
            switch (element)
            {
            case ELEMENT_SLASH:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_SLASH_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_SLASH_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_SLASH_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            case ELEMENT_STRIKE:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_STRIKE_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_STRIKE_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_STRIKE_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            case ELEMENT_PIERCE:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_PIERCE_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_PIERCE_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_PIERCE_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            case ELEMENT_FIRE:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_FIRE_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_FIRE_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_FIRE_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            case ELEMENT_ICE:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_ICE_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_ICE_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_ICE_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            case ELEMENT_ELEC:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_ELEC_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_ELEC_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_ELEC_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            case ELEMENT_WIND:
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_WIND_LOW))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_WIND_MED))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_RESIST_WIND_HIGH))
                {
                    attack *= 0.7f;
                }
                break;
            }
        }
        work = (s32)(passive * (status * (defense * ((f32)damage * attack))));
        if (hitKind == BTL_HIT_KIND_REPEL)
        {
            damage = DAT_DAMAGE_REPEL_KIND_VALUE;
        }
        else
        {
            if (work > 31000)
            {
                work = 31000;
            }
            else if (work < gBtlSkillTable[skillId].damageFloor)
            {
                work = gBtlSkillTable[skillId].damageFloor;
            }
            damage = (u32)(work * (datCalcRand(11) + 95)) / 100;
        }
        if (damage <= 0)
        {
            damage = 1;
        }
    }
    if (fixed == 0 && healing > 0 && !(options & DAT_DAMAGE_SKIP_MODIFIERS))
    {
        if (datCalcUnitPhysicalCondition(target) == PHYSICAL_CONDITION_SICK)
        {
            datGetFlag(FLG_DIFFICULTY_HARD);
            status *= 0.5f;
        }
        if (datCalcHasSkill(source, SKILL_DIVINE_GRACE))
        {
            passive *= 2.0f;
        }
        work = (s32)(passive * (status * (defense * ((f32)healing * attack))));
        if (work > 31000)
        {
            work = 31000;
        }
        else if (work < gBtlSkillTable[skillId].damageFloor)
        {
            work = gBtlSkillTable[skillId].damageFloor;
        }
        healing = (u32)(work * (datCalcRand(11) + 95)) / 100;
        if (healing <= 0)
        {
            healing = 1;
        }
    }
    if (outcome == BTL_HIT_OUTCOME_ABSORB && damage > 0)
    {
        healing = damage;
        damage = 0;
    }
    switch (outcome)
    {
    case BTL_HIT_OUTCOME_NULL:
    case 2:
    case BTL_HIT_OUTCOME_MISS:
        healing = 0;
        damage = 0;
        break;
    }
    if (damage > 0)
    {
        healing = -damage;
    }
    return healing;
}
#pragma opt_lifetimes reset
/* The status ailments a skill inflicts on the target (0 when it fails): the skill's status mask, or one random bit of
 * it for type 3, then the chance roll with the target's resistance, its condition and the user's boost skills. */
/* measured: datCalcRollBadStatus with opt_loop_invariants on: the constant 1 of `1 << index` is loaded before the
 * status-choice loop (20 edits without it). The skill record is written out at each use: the type compared twice in
 * one condition is what gives retail's `(table + 0x18) + offset` address at 00305a94. */
#pragma push
#pragma opt_loop_invariants on
/* Roll whether a skill inflicts its bad status on the target.
 * Chance of inflicting a bad status: rate = datScriptRunFormula(0x10), element/resistance from
 * datCalcGetUnitAffinity, passives and buffs, then datCalcRand. */
// FUN_00305970
u32 datCalcRollBadStatus(u16 skillId, DatUnit* source, DatUnit* target)
{
    f32 multiplier;
    s32 rate;
    u32 success;
    s32 roll;
    u16 choices[0x18];
    u32 resistance;
    u16 index;
    u16 count;
    u32 death;
    u32 statuses;
    s32 element;
    f32 percent;
    u32 percentage;

    K_ASSERT(skillId < SKILL_COUNT, 0xac9);
    multiplier = 1.0f;
    success = 0;
    statuses = gBtlSkillTable[skillId].badStatusMask & 0xffffff;
    if (gBtlSkillTable[skillId].type == BTL_SKILL_TYPE_INFLICT_ONE_OF)
    {
        count = 0;
        index = 0;
        while (index < 0x18)
        {
            if (statuses & (1 << index))
            {
                choices[count] = index;
                count++;
            }
            index++;
        }
        statuses = 1 << choices[datCalcRand(count)];
    }
    if (statuses != 0 && (gBtlSkillTable[skillId].type == BTL_SKILL_TYPE_INFLICT || gBtlSkillTable[skillId].type == BTL_SKILL_TYPE_INFLICT_ONE_OF))
    {
        switch (gBtlSkillTable[skillId].specialRule)
        {
        case BTL_SKILL_RULE_GHASTLY_WAIL:
            if (datCalcChkBadStatus(target, UNIT_BADSTATUS_FEAR))
            {
                return statuses;
            }
            break;
        }
        element = datCalcBadStatusFlagToElement(skillId, statuses);
        resistance = datCalcGetUnitAffinity(target, element);
        switch ((s16)element)
        {
        case ELEMENT_ICE:
            if (datCalcHasSkill(target, SKILL_NULL_FREEZE))
            {
                resistance |= 0x1000000;
            }
            break;
        case ELEMENT_ELEC:
            if (datCalcHasSkill(target, SKILL_NULL_SHOCK))
            {
                resistance |= 0x1000000;
            }
            break;
        }
        if (resistance & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB | AFFINITY_UNK_29))
        {
            return 0;
        }
        if (statuses & 0x100000)
        {
            if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
            {
                return 0;
            }
            if (target->flags & UNIT_FLAG_NO_KNOCKDOWN)
            {
                return 0;
            }
        }
        percentage = resistance & 0xffff;
        percent = (f32)percentage;
        multiplier = multiplier * (percent / 100.0f);
        death = statuses & 0x80000;
        if (death == 0)
        {
            if (datCalcUnitPhysicalCondition(target) == PHYSICAL_CONDITION_SICK || datCalcUnitPhysicalCondition(target) == PHYSICAL_CONDITION_SLIGHTLY_SICK)
            {
                multiplier *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 2.0f : 2.5f;
            }
            if (datCalcGetPackedBuffLevel(target, DAT_BUFF_AILMENT_RATE_UP) > 0)
            {
                multiplier *= 1.5f;
            }
        }
        element = datCalcGetSkillAttribute(source, skillId);
        switch (element)
        {
        case ELEMENT_CHARM:
            if (datCalcHasSkill(source, SKILL_CHARM_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case ELEMENT_POISON:
            if (datCalcHasSkill(source, SKILL_POISON_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case ELEMENT_DISTRESS:
            if (datCalcHasSkill(source, SKILL_DISTRESS_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case ELEMENT_PANIC:
            if (datCalcHasSkill(source, SKILL_PANIC_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case ELEMENT_FEAR:
            if (datCalcHasSkill(source, SKILL_FEAR_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case ELEMENT_RAGE:
            if (datCalcHasSkill(source, SKILL_RAGE_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case ELEMENT_LIGHT:
            if (datCalcHasSkill(source, SKILL_HAMA_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case ELEMENT_DARK:
            if (datCalcHasSkill(source, SKILL_MUDO_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        }
        if (death == 0 && datCalcHasSkill(source, SKILL_AILMENT_BOOST))
        {
            multiplier *= 1.25f;
        }
    }
    if (statuses == 0)
    {
        return 0;
    }
    if (gBtlSkillTable[skillId].statusRate >= 100)
    {
        success = 1;
    }
    else
    {
        rate = datScriptRunFormula(DATFORMULA_AILMENT_RATE, source, target, skillId, statuses);
        rate = (s32)(rate * multiplier);
        if (rate > 99)
        {
            rate = 99;
        }
        else if (rate < 0)
        {
            rate = 0;
        }
        roll = datCalcRand(DATCALC_RAND_PERCENT);
        if (roll < rate)
        {
            success = 1;
        }
    }
    switch (success)
    {
    case 0:
        statuses = 0;
        break;
    }
    return statuses;
}
#pragma pop





/* The call at 002d6ca8 (btlTargetCalcActionResults) passes the 32-bit option word as the sixth argument; the body never reads hitKind or options. */
// Provisional name: the weapon-effect rule (weapon skills use the weapon's inflict effect) is read from the body, no hit was matched to a status roll
// FUN_00306020
u32 datCalcRollInflictedBadStatus(u16 skillId, DatUnit* attackerUnit, DatUnit* targetUnit, u16 outcome, u16 hitKind, u32 options)
{
    u32 result;
    u16 effect;
    s16 pcId;
    u8 type;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0xb95);
    if (outcome != BTL_HIT_OUTCOME_HIT)
    {
        return 0;
    }
    type = gBtlSkillTable[skillId].type;
    if (type != 1 && type != 3)
    {
        if (datCalcIsWeaponSkill(skillId) != 0 && (targetUnit->bad & UNIT_BADSTATUS_STATUS_MASK) == 0)
        {
            if ((attackerUnit->flags & UNIT_FLAG_ENEMY) != 0)
            {
                effect = 0;
            }
            else
            {
                pcId = attackerUnit->id;
                K_ASSERT(pcId < PC_MAX, 0x2b9);
                effect = datGetEquipmentEffect(pcId, datGetEquipmentIdx(pcId, EQUIPMENT_TYPE_WEAPON));
            }
            switch (effect)
            {
            case EQUIP_EFFECT_INFLICT_CHARM_LOW:
                return datCalcRollBadStatus(SKILL_CHARM_LOW, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_CHARM_MED:
                return datCalcRollBadStatus(SKILL_CHARM_MED, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_CHARM_HIGH:
                return datCalcRollBadStatus(SKILL_CHARM_HIGH, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_DISTRESS_LOW:
                return datCalcRollBadStatus(SKILL_DISTRESS_LOW, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_DISTRESS_MED:
                return datCalcRollBadStatus(SKILL_DISTRESS_MED, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_DISTRESS_HIGH:
                return datCalcRollBadStatus(SKILL_DISTRESS_HIGH, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_PANIC_LOW:
                return datCalcRollBadStatus(SKILL_PANIC_LOW, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_PANIC_MED:
                return datCalcRollBadStatus(SKILL_PANIC_MED, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_PANIC_HIGH:
                return datCalcRollBadStatus(SKILL_PANIC_HIGH, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_FEAR_LOW:
                return datCalcRollBadStatus(SKILL_FEAR_LOW, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_FEAR_MED:
                return datCalcRollBadStatus(SKILL_FEAR_MED, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_FEAR_HIGH:
                return datCalcRollBadStatus(SKILL_FEAR_HIGH, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_RAGE_LOW:
                return datCalcRollBadStatus(SKILL_RAGE_LOW, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_RAGE_MED:
                return datCalcRollBadStatus(SKILL_RAGE_MED, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_RAGE_HIGH:
                return datCalcRollBadStatus(SKILL_RAGE_HIGH, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_POISON_LOW:
                return datCalcRollBadStatus(SKILL_POISON_LOW, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_POISON_MED:
                return datCalcRollBadStatus(SKILL_POISON_MED, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_POISON_HIGH:
                return datCalcRollBadStatus(SKILL_POISON_HIGH, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_ALL_LOW:
                return datCalcRollBadStatus(SKILL_INFLICT_ALL_LOW, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_ALL_MED:
                return datCalcRollBadStatus(SKILL_INFLICT_ALL_MED, attackerUnit, targetUnit);
            case EQUIP_EFFECT_INFLICT_ALL_HIGH:
                return datCalcRollBadStatus(SKILL_INFLICT_ALL_HIGH, attackerUnit, targetUnit);
            }
        }
        return 0;
    }
    result = datCalcRollBadStatus(skillId, attackerUnit, targetUnit);
    if ((targetUnit->bad & UNIT_BADSTATUS_STATUS_MASK) != 0 && (result & 0x180000) == 0)
    {
        result = 0;
    }
    return result;
}





/* Six parameters: the one out-of-line caller (btlTargetCalcActionResults, 0x002d6ccc) sets $a3, $t0 and $t1 unmasked from its u16 outcome and
 * hit kind and its flags, the list it has just given datCalcRollInflictedBadStatus. The body reads four. The three callers in this file are
 * expanded inline, so the last two values they pass leave no trace in retail: the `0, 0` there is a placeholder, not a reading. */
#pragma push
#pragma auto_inline on
/* Cure-skill status result of a skill hit.
 * For BTL_SKILL_TYPE_CURE skills (statusRate must be >= 100) returns datCalcRollBadStatus's result, else 0. */
// FUN_00306510
u32 datCalcRollCureBadStatus(u16 skillId, DatUnit* attacker, DatUnit* target, u16 mode, u16 hitKind, u32 options)
{
    u32 result;


    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0xbfa);
    if (mode != 1) {
        result = 0;
    } else {

        if (gBtlSkillTable[skillId].type != BTL_SKILL_TYPE_CURE) {
            result = 0;
        } else {
            K_ASSERT(gBtlSkillTable[skillId].statusRate >= 100, 0xc05);
            result = datCalcRollBadStatus(skillId, attacker, target);
        }
    }
    return result;
}
#pragma pop





/* Apply a skill's healing/status effect to a target (the camp menu use of a skill).
 * Asserts the skill id, runs datCalcCalcDamage for channel 1 and 2, datCalcRollInflictedBadStatus and datCalcRollCureBadStatus and applies the
 * results (datCalcSetBadStatus / ClearBadStatus / AddHp / AddSp) to the target. */
// Provisional name: the word 'OutsideBattle': ran in many runs but no call was tied to a camp skill use on screen
// FUN_00306610
u32 datCalcApplySkillOutsideBattle(u16 skillId, DatUnit* user, DatUnit* target, u32 extra)
{
    DatUnit* targetUnit;
    u32 specialFlags;
    u32 firstHit;
    u32 secondHit;
    u32 thirdHit;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0xc22);
    if (user != NULL && target != NULL)
    {
        targetUnit = target;
        firstHit = datCalcCalcDamage(skillId, user, target, 1, 1, 1, extra, DAT_DAMAGE_CHANNEL_HP);
        secondHit = datCalcCalcDamage(skillId, user, target, 1, 1, 1, extra, DAT_DAMAGE_CHANNEL_SP);
        thirdHit = datCalcRollInflictedBadStatus(skillId, user, target, 1, 1, 0);
        specialFlags = datCalcRollCureBadStatus(skillId, user, target, 1, 0, 0);
        if (firstHit == 0 && secondHit == 0 && thirdHit == 0 && specialFlags == 0)
        {
            return 0;
        }
        datCalcSetBadStatus(targetUnit, thirdHit);
        datCalcClearBadStatus(targetUnit, specialFlags);
        if (secondHit != 0)
        {
            datCalcAddSp(targetUnit, secondHit);
        }
        if (firstHit != 0)
        {
            datCalcAddHp(targetUnit, firstHit);
            if (targetUnit->hp == 0)
            {
                datCalcSetBadStatus(targetUnit, UNIT_BADSTATUS_DEAD);
            }
        }
    }
    return 1;
}





/* Whether using the skill on this target would have any effect.
 * Runs the same calculations with the target's HP/SP and max values and returns whether the skill would change
 * anything (full HP/SP -> no effect). */
// FUN_003068d0
u32 datCalcWouldSkillHaveEffect(u16 skillId, DatUnit* user, DatUnit* target, u32 extra)
{
    DatUnit* userUnit;
    DatUnit* targetUnit;
    u32 specialFlags;
    u16 currentSp;
    u16 currentHp;
    u16 maxSp;
    u16 maxHp;
    s32 locked;
    s32 firstHit;
    s32 secondHit;
    s32 thirdHit;
    u32 result;

    if (!(skillId < SKILL_ACTIVE_COUNT))
    {
        K_Assert("datCalc.c", 0xc67);
    }
    result = 0;
    if (user != NULL && target != NULL)
    {
        userUnit = user;
        targetUnit = target;

        firstHit = datCalcCalcDamage(skillId, user, target, 1, 1, 1, extra, DAT_DAMAGE_CHANNEL_HP);
        secondHit = datCalcCalcDamage(skillId, user, target, 1, 1, 1, extra, DAT_DAMAGE_CHANNEL_SP);
        thirdHit = datCalcRollInflictedBadStatus(skillId, user, target, 1, 1, 0);
        specialFlags = datCalcRollCureBadStatus(skillId, user, target, 1, 0, 0);

        userUnit->buffClearFlags = 0;
        targetUnit->buffClearFlags = 0;
        locked = datCalcChkBadStatus(targetUnit, UNIT_BADSTATUS_DEAD);
        if (firstHit == 0 && secondHit == 0 && thirdHit == 0 && specialFlags == 0)
        {
            result |= DAT_NOEFFECT_ALL;
        }
        if (specialFlags != 0)
        {
            if (!datCalcChkBadStatus(targetUnit, specialFlags))
            {
                result |= DAT_NOEFFECT_STATUS;
            }
            else
            {
                return 0;
            }
            if ((specialFlags & 0x80000) != 0 && (result & DAT_NOEFFECT_STATUS) != 0)
            {
                return result;
            }
        }
        if (!locked)
        {
            if (secondHit > 0)
            {
                currentSp = targetUnit->sp;
                maxSp = datCalcGetMaxSp(targetUnit);
                if (maxSp <= currentSp)
                {
                    result |= DAT_NOEFFECT_SP;
                }
                else
                {
                    return 0;
                }
            }
            if (firstHit > 0)
            {
                currentHp = targetUnit->hp;
                maxHp = datCalcGetMaxHp(targetUnit);
                if (maxHp <= currentHp)
                {
                    result |= DAT_NOEFFECT_HP;
                }
                else
                {
                    return 0;
                }
            }
        }
        else
        {
            return 0xffff;
        }
    }
    return result;
}





#pragma opt_lifetimes reset
/* W367 measured: opt_lifetimes on nd1919 -> 1916, object 4928/5008; baseline object 4928/5008. */
/* Compute requested damage channels and the cure mask without applying them. This clears both units' buff-clear queues,
 * so it is not a read-only evaluation. */
// Provisional name: whether 'Preview' is the full meaning (it also runs the effect into three out-values hp / sp / status and is shared with the camp skill use) | runev1 run, still open: the party was at full HP, so a heal preview is empty
// FUN_00306bc0
u32 datCalcPreviewSkillEffect(u16 skillId, DatUnit* attacker, DatUnit* target, u32 mode, u32* outPhys, u32* outMagic,
            u32* outSpecial)
{
  u32 result;


  if (!(skillId < SKILL_ACTIVE_COUNT)) {
    K_Assert("datCalc.c", 0xcc5);
  }
  if (attacker != NULL && target != NULL) {
    if (outPhys != NULL) {
      result = datCalcCalcDamage(skillId, attacker, target, 1, 1, 1, mode, DAT_DAMAGE_CHANNEL_HP);
      *outPhys = result;
    }
    if (outMagic != NULL) {
      result = datCalcCalcDamage(skillId, attacker, target, 1, 1, 1, mode, DAT_DAMAGE_CHANNEL_SP);
      *outMagic = result;
    }
    if (outSpecial != NULL) {
      result = datCalcRollCureBadStatus(skillId, attacker, target, 1, 0, 0);
      *outSpecial = result;
    }
    attacker->buffClearFlags = 0;
    target->buffClearFlags = 0;
    result = 1;
  } else {
    result = 0;
  }
  return result;
}

/* Unpacks an affinity table word: the high byte becomes AFFINITY_* flags and the low byte times 5 the rate; a missing
 * rate defaults to 125 for weak (150 on the hard setting when `applyHardMode` is set), 100 for null / repel / absorb,
 * 50 for resist. */
// FUN_00306d90
u32 datCalcUnpackAffinity(u16 applyHardMode, u16 packedWord)
{
  u32 highBits;
  s32 enabled;
  u32 lowScaled;
  u32 result;

  lowScaled = packedWord;
  highBits = (lowScaled & 0xff00) << 0x10;
  lowScaled = (lowScaled & 0xffff00ff) * 5;
  result = highBits | lowScaled;
  if ((result & 0xffff) == 0) {
    if ((result & AFFINITY_WEAK) != 0) {
      enabled = datGetFlag(FLG_DIFFICULTY_HARD);
      if (enabled == 0) {
        result = result | AFFINITY_RATE_WEAK;
      } else {
        if (applyHardMode == 0) {
          highBits = AFFINITY_RATE_WEAK;
        } else {
          highBits = AFFINITY_RATE_WEAK_HARD;
        }
        result = result | highBits;
      }
    } else if ((result & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB | AFFINITY_UNK_29)) != 0) {
      result = result | AFFINITY_RATE_NEUTRAL;
    } else if ((result & AFFINITY_RESIST) != 0) {
      result = result | AFFINITY_RATE_RESIST;
    }
  }
  return result;
}





typedef struct DatAffinityRow
{
    u16 element[0x10];
} DatAffinityRow;
extern DatAffinityRow* gDatEnemyAffinityRows;

/* Affinity flags (weak, resist, null, repel, absorb) of a unit against an element.
 * Affinity flags (AFFINITY_* weak / resist / null / repel / absorb) of a unit for an element index, from the passive
 * skills, equipment effects and the enemy table. */
// FUN_00306e80
u32 datCalcGetUnitAffinity(DatUnit* unit, s16 elementIndex)
{
    s32 element;
    u32 affinity;
    u32 passiveFlags;
    s32 resist;
    s32 equipFlag;
    u16 raw;
    u32 high;
    u32 low;

    passiveFlags = 0;
    resist = 0;
    equipFlag = 0;
    element = (s16)elementIndex;
    switch (element)
    {
    case -1:
        return 0;
    case ELEMENT_HEAL:
    case ELEMENT_SUPPORT:
    case ELEMENT_OTHER:
        return 100;
    }
    K_ASSERT(unit != NULL, 0xd2b);
    K_ASSERT(element < ELEMENT_COUNT && element >= 0, 0xd2c);
    if (!(unit->flags & UNIT_FLAG_ENEMY))
    {
        affinity = datPersonaGetAffinityByPcId(unit->id, (u16)elementIndex);
    }
    else
    {
        K_ASSERT(unit->id2 < CHAR_COUNT, 0xd37);
        raw = gDatEnemyAffinityRows[unit->id2].element[element];
        high = (u32)(raw & 0xff00) << 16;
        low = (raw & 0xffff00ff) * 5;
        affinity = high | low;
        if ((affinity & 0xffff) == 0)
        {
            if (affinity & AFFINITY_WEAK)
            {
                if (datGetFlag(FLG_DIFFICULTY_HARD) == 0)
                {
                    affinity |= AFFINITY_RATE_WEAK;
                }
                else
                {
                    affinity |= AFFINITY_RATE_WEAK_HARD;
                }
            }
            else if (affinity & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB | AFFINITY_UNK_29))
            {
                affinity |= AFFINITY_RATE_NEUTRAL;
            }
            else if (affinity & AFFINITY_RESIST)
            {
                affinity |= AFFINITY_RATE_RESIST;
            }
        }
    }
    switch (element)
    {
    case ELEMENT_SLASH:
    case ELEMENT_STRIKE:
    case ELEMENT_PIERCE:
        if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_PHYS_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_PHYS_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_PHYS_HIGH))
        {
            equipFlag = 1;
        }
        break;
    }
    switch (element)
    {
    case ELEMENT_FIRE:
    case ELEMENT_ICE:
    case ELEMENT_ELEC:
    case ELEMENT_WIND:
        if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_MAGIC_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_MAGIC_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_MAGIC_HIGH))
        {
            equipFlag = 1;
        }
        break;
    }
    switch (element)
    {
        case ELEMENT_SLASH:
            if (datCalcHasSkill(unit, SKILL_RESIST_SLASH))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_SLASH))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_SLASH))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_SLASH))
            {
                passiveFlags |= AFFINITY_ABSORB;
            }
            if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_SLASH_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_SLASH_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_SLASH_HIGH))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_STRIKE:
            if (datCalcHasSkill(unit, SKILL_RESIST_STRIKE))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_STRIKE))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_STRIKE))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_STRIKE))
            {
                passiveFlags |= AFFINITY_ABSORB;
            }
            if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_STRIKE_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_STRIKE_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_STRIKE_HIGH))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_PIERCE:
            if (datCalcHasSkill(unit, SKILL_RESIST_PIERCE))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_PIERCE))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_PIERCE))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_PIERCE))
            {
                passiveFlags |= AFFINITY_ABSORB;
            }
            if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_PIERCE_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_PIERCE_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_PIERCE_HIGH))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_FIRE:
            if (datCalcHasSkill(unit, SKILL_RESIST_FIRE))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_FIRE))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_FIRE))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_FIRE))
            {
                passiveFlags |= AFFINITY_ABSORB;
            }
            if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_FIRE_BREAK) > 0)
            {
                resist = 1;
            }
            if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_FIRE_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_FIRE_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_FIRE_HIGH))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_ICE:
            if (datCalcHasSkill(unit, SKILL_RESIST_ICE))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_ICE))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_ICE))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_ICE))
            {
                passiveFlags |= AFFINITY_ABSORB;
            }
            if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_ICE_BREAK) > 0)
            {
                resist = 1;
            }
            if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_ICE_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_ICE_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_ICE_HIGH))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_ELEC:
            if (datCalcHasSkill(unit, SKILL_RESIST_ELEC))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_ELEC))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_ELEC))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_ELEC))
            {
                passiveFlags |= AFFINITY_ABSORB;
            }
            if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_ELEC_BREAK) > 0)
            {
                resist = 1;
            }
            if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_ELEC_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_ELEC_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_ELEC_HIGH))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_WIND:
            if (datCalcHasSkill(unit, SKILL_RESIST_WIND))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_WIND))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_WIND))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_WIND))
            {
                passiveFlags |= AFFINITY_ABSORB;
            }
            if (datCalcGetPackedBuffLevel(unit, DAT_BUFF_WIND_BREAK) > 0)
            {
                resist = 1;
            }
            if (datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_WIND_LOW) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_WIND_MED) || datCalcUnitHasEquipmentEffect(unit, EQUIP_EFFECT_RESIST_WIND_HIGH))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_LIGHT:
            if (datCalcHasSkill(unit, SKILL_RESIST_LIGHT))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_LIGHT))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_LIGHT))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            break;
        case ELEMENT_DARK:
            if (datCalcHasSkill(unit, SKILL_RESIST_DARK))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_DARK))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_DARK))
            {
                passiveFlags |= AFFINITY_REPEL;
            }
            break;
        case ELEMENT_CHARM:
            if (datCalcHasSkill(unit, SKILL_RESIST_CHARM) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_CHARM) & 0xffff))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_CHARM))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            break;
        case ELEMENT_POISON:
            if (datCalcHasSkill(unit, SKILL_RESIST_POISON) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_POISON) & 0xffff))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_POISON))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            break;
        case ELEMENT_DISTRESS:
            if (datCalcHasSkill(unit, SKILL_RESIST_DISTRESS) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_DISTRESS) & 0xffff))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_DISTRESS))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            break;
        case ELEMENT_PANIC:
            if (datCalcHasSkill(unit, SKILL_RESIST_PANIC) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_PANIC) & 0xffff))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_PANIC))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            break;
        case ELEMENT_FEAR:
            if (datCalcHasSkill(unit, SKILL_RESIST_FEAR) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_FEAR) & 0xffff))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_FEAR))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            break;
        case ELEMENT_RAGE:
            if (datCalcHasSkill(unit, SKILL_RESIST_RAGE) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_RAGE) & 0xffff))
            {
                passiveFlags |= AFFINITY_RESIST;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_RAGE))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= AFFINITY_NULL;
            }
            break;
        }
    if (element != ELEMENT_ALMIGHTY && datCalcHasSkill(unit, SKILL_MASAKADOS))
    {
        passiveFlags |= AFFINITY_NULL;
    }
    if (equipFlag == 1 && (affinity & AFFINITY_WEAK))
    {
        affinity = (affinity & 0xf7ff0000) | AFFINITY_RATE_NEUTRAL;
    }
    if (passiveFlags != 0)
    {
        if ((passiveFlags & AFFINITY_RESIST) && !(affinity & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB)))
        {
            affinity = (((affinity & 0xf7ffffff) | 0x10000000) & 0xffff0000) | AFFINITY_RATE_RESIST;
        }
        if ((passiveFlags & AFFINITY_NULL) && !(affinity & (AFFINITY_REPEL | AFFINITY_ABSORB)))
        {
            affinity = (((affinity & 0xe7ffffff) | 0x1000000) & 0xffff0000) | AFFINITY_RATE_NEUTRAL;
        }
        if ((passiveFlags & AFFINITY_REPEL) && !(affinity & AFFINITY_ABSORB))
        {
            affinity = (((affinity & 0xe6ffffff) | 0x2000000) & 0xffff0000) | AFFINITY_RATE_NEUTRAL;
        }
        if (passiveFlags & AFFINITY_ABSORB)
        {
            affinity = (((affinity & 0xe4ffffff) | 0x4000000) & 0xffff0000) | AFFINITY_RATE_NEUTRAL;
        }
    }
    if (resist != 0 && (affinity & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB | AFFINITY_RESIST)))
    {
        affinity = (affinity & 0xe8ff0000) | AFFINITY_RATE_NEUTRAL;
    }
    return affinity;
}





#pragma push
#pragma auto_inline on
// FUN_003080c0
s32 datCalcGetElementBit(s16 badStatus)
{
    K_ASSERT(badStatus < 0x13, 0xea8);
    return 1 << ((s32)badStatus + 1U);
}
#pragma pop





/* Element id that stands for a bad status in affinity lookups.
 * Maps a bad-status flag mask (1 Charm, 2 Distress, 4 Dizzy-panic ...) to the pseudo-element id (ELEMENT_CHARM,
 * ELEMENT_DISTRESS, ELEMENT_PANIC ...) used for affinity lookups. */
// Provisional name: what each one-bit status mask maps to (the element ids), no run printed the mapping
// FUN_00308120
short datCalcBadStatusFlagToElement(short kind, int elementMask)
{
  short result;

  if ((kind != -1) && ((result = datCalcGetSkillAttribute(NULL, kind)) == 8)) {
    return 8;
  }
  switch (elementMask) {
  case UNIT_BADSTATUS_CHARM:
    result = ELEMENT_CHARM;
    break;
  case UNIT_BADSTATUS_DISTRESS:
    result = ELEMENT_DISTRESS;
    break;
  case UNIT_BADSTATUS_DIZZY:
    result = ELEMENT_PANIC;
    break;
  case UNIT_BADSTATUS_FEAR:
    result = ELEMENT_FEAR;
    break;
  case UNIT_BADSTATUS_RAGE:
    result = ELEMENT_RAGE;
    break;
  case UNIT_BADSTATUS_FREEZE:
    result = ELEMENT_ICE;
    break;
  case UNIT_BADSTATUS_SHOCK:
    result = ELEMENT_ELEC;
    break;
  case UNIT_BADSTATUS_POISON:
    result = ELEMENT_POISON;
    break;
  case UNIT_BADSTATUS_ORGIA:
    result = ELEMENT_ALMIGHTY;
    break;
  case UNIT_BADSTATUS_OVERHEAT:
    result = ELEMENT_ALMIGHTY;
    break;
  case UNIT_BADSTATUS_ARMED_READY:
    result = ELEMENT_ALMIGHTY;
    break;
  case UNIT_BADSTATUS_DEAD:
    result = ELEMENT_DARK;
    break;
  case UNIT_BADSTATUS_DOWN:
    result = ELEMENT_ALMIGHTY;
    break;
  default:
    K_Assert("datCalc.c", 0xee9);
    break;
  }
  return result;
}

#pragma push
#pragma auto_inline on
/* Attribute (element) of a skill; weapon skills use the unit's weapon or attack skill.
 * Attribute (element/damage kind) of a skill: for weapon skills (flags & 2) of a party member the equipped weapon's
 * attr (datGetWeaponRecord), of an enemy its attack skill's, else gDatSkillAttrTable[skillId].attr. */
// FUN_003082f0
s16 datCalcGetSkillAttribute(DatUnit* unit, u16 skillId)
{
  s16 equipIdx;
  u16 weaponId;
  u16 index;

  index = skillId;
  if (unit != NULL && index < 0x1d0 && (gBtlSkillTable[index].flags & BTL_SKILL_FLAG_WEAPON) != 0) {
    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
      index = gBtlEnemyDataTable[unit->id].skillId;
    } else {
      DatCalcWeapon* weapon;
      equipIdx = datGetEquipmentIdx((s16)unit->id, EQUIPMENT_TYPE_WEAPON);
      weaponId = datGetEquipmentId((s16)unit->id, equipIdx);
      weapon = datGetWeaponRecord((s16)weaponId);
      return weapon->attr;
    }
  }
  return gDatSkillAttrTable[index].attr;
}
#pragma pop





/* A cost given as a percentage of `amount` (the unit's maximum HP or SP) plus the flat part. Retail expands it at both
 * uses: the amount is evaluated first, as an argument (jal at 003084f0, then the record offset again), and the record
 * offset is not shared with the caller's own (kept in s0 for the cost type and the flags). */
static inline u32 datCalcSkillRateCost(s32 amount, u16 skillId)
{
    s32 cost = amount * gBtlSkillTable[skillId].costRate / 100;

    cost += gBtlSkillTable[skillId].costBase;
    return cost;
}
/* The HP or SP a skill costs the unit: nothing while it is silenced in a scenario fight, half with the matching passive,
 * at least 1. */
// FUN_003083f0
u32 datCalcGetSkillCost(DatUnit* unit, u16 skillId)
{
    u32 cost;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0xf27);
    cost = 0;
    if (datGetScenarioMode() != 0 && datCalcChkBadStatus(unit, UNIT_BADSTATUS_ORGIA))
    {
        return 0;
    }
    switch (gBtlSkillTable[skillId].costType)
    {
    case BTL_SKILL_COST_HP:
        if (unit->flags & UNIT_FLAG_ENEMY)
        {
            K_ASSERT(unit->id < 0x150, 0xf38);
            return 0;
        }
        cost = datCalcSkillRateCost(datCalcGetMaxHp(unit), skillId);
        if (datCalcHasSkill(unit, SKILL_ARMS_MASTER))
        {
            cost >>= 1;
        }
        if (cost == 0)
        {
            cost = 1;
        }
        break;
    case BTL_SKILL_COST_SP:
        if (unit->flags & UNIT_FLAG_ENEMY)
        {
            K_ASSERT(unit->id < 0x150, 0xf51);
            if (gBtlEnemyDataTable[unit->id].flags & BTL_ENEMY_FLAG_FREE_SP_COST)
            {
                return 0;
            }
        }
        if (!(gBtlSkillTable[skillId].flags & BTL_SKILL_FLAG_COST_IS_PERCENT))
        {
            cost = gBtlSkillTable[skillId].costRate + gBtlSkillTable[skillId].costBase;
        }
        else
        {
            cost = datCalcSkillRateCost(datCalcGetMaxSp(unit), skillId);
        }
        if (cost != 0)
        {
            if (datCalcHasSkill(unit, SKILL_SPELL_MASTER))
            {
                cost >>= 1;
            }
            if (cost == 0)
            {
                cost = 1;
            }
        }
        break;
    }
    return cost;
}





// FUN_003086c0
u16 datCalcGetSkillCostType(DatUnit* unit, u16 skillId)
{
    return gBtlSkillTable[skillId].costType;
}





/* Whether a unit can currently use a skill (0 yes; non-zero reasons such as not enough HP/SP).
 * Returns 0 when the unit can pay the skill (cost from datCalcGetSkillCost vs hp/sp by costType, 3 when it has skill
 * 0x242 and pays HP), else 1/2;. */
// FUN_003086F0
u32 datCalcGetSkillUsability(DatUnit* unit, u16 skillId)
{
    u32 result;
    u32 cost;

    result = 0;
    K_ASSERT(skillId < SKILL_COUNT, 0xf93);
    cost = datCalcGetSkillCost(unit, skillId);
    switch (gBtlSkillTable[skillId].costType) {
    case BTL_SKILL_COST_HP:
        if (datCalcHasSkill(unit, 0x242) != 0) {
            result = 3;
        } else if ((gBtlSkillTable[skillId].flags & BTL_SKILL_FLAG_NO_HP_CHECK) == 0) {
            if (unit->hp <= cost) {
                result = 1;
            }
        } else if (unit->hp < cost) {
            result = 1;
        }
        break;
    case BTL_SKILL_COST_SP:
        if (datCalcHasSkill(unit, 0x241) != 0) {
            result = 3;
        } else if (unit->sp < cost) {
            result = 2;
        }
        break;
    }
    return result;
}





/* Retail has this switch twice: the standalone datCalcIsDiaOrMediaSkill (its own jump table) and an expanded copy with a second jump
 * table inside datCalcPickRandomDiaOrMediaSkill. auto_inline at the callee expands it into the later datCalcPickRandomDiaOrMediaSkill and keeps the standalone
 * function; a non-static `inline` loses datCalcIsDiaOrMediaSkill's symbol (no earlier same-unit call), and unit-wide -inline auto
 * loses datCalcClearAllBuffs/00302c50/00302d40. */
#pragma push
#pragma auto_inline on
// FUN_00308860
u32 datCalcIsDiaOrMediaSkill(u16 skillId)
{
    switch (skillId) {
    case SKILL_DIA:
    case SKILL_DIARAMA:
    case SKILL_DIARAHAN:
    case SKILL_MEDIA:
    case SKILL_MEDIARAMA:
    case SKILL_MEDIARAHAN:
        return 1;
    default:
        return 0;
    }
}
#pragma pop





/* measured: retail expands this into datCalcRollHitKind (callee-scoped auto_inline). */
#pragma push
#pragma auto_inline on
// FUN_003088b0
u32 datCalcIsWeaponSkill(u16 skillId)
{
    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0xfdb);
    return (gBtlSkillTable[skillId].flags & BTL_SKILL_FLAG_WEAPON) != 0;
}
#pragma pop





/* Skill id of a unit's normal attack (by weapon type for party members).
 * The unit's normal-attack skill id: enemies BtlEnemyData.skillId, party members by weapon attr 1..6 -> skill 0x15f,
 * 0x15e, 0x15d, 0x15c, 0x15b, 0x15a, 0 otherwise. */
// FUN_00308930
u16 datCalcGetAttackSkillId(DatUnit* unit)
{
  s16 equipIdx;
  u16 weaponId;
  DatCalcWeapon* weapon;

  if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {

    return gBtlEnemyDataTable[unit->id].skillId;
  }
  equipIdx = datGetEquipmentIdx((s16)unit->id, EQUIPMENT_TYPE_WEAPON);
  weaponId = datGetEquipmentId((s16)unit->id, equipIdx);
  weapon = datGetWeaponRecord((s16)weaponId);
  switch (weapon->attr) {
  case ELEMENT_SLASH:
    return 0;
  case ELEMENT_STRIKE:
    return 0x15f;
  case ELEMENT_PIERCE:
    return 0x15e;
  case ELEMENT_FIRE:
    return 0x15d;
  case ELEMENT_ELEC:
    return 0x15c;
  case ELEMENT_WIND:
    return 0x15b;
  case ELEMENT_ICE:
    return 0x15a;
  default:
    return 0;
  }
}





// FUN_00308a50
s32 datCalcIsFusionSpell(u16 skillId)
{
    u32 inRange;

    inRange = 0;
    if (skillId >= SKILL_FUSION_RECIPE_FIRST && skillId < SKILL_FUSION_RECIPE_END) {
        inRange = 1;
    }
    return inRange != 0;
}





/* measured: datCalcPickRandomDiaOrMediaSkill nd 144 -> 0 with opt_loop_invariants on and the Dia/Media switch expanded in place */
#pragma push
#pragma opt_loop_invariants on
/* Pick a random Dia / Media family skill (ids 0xc0-0xc5) of a unit.
 * Collects the unit's skills that datCalcIsDiaOrMediaSkill accepts (up to 16) and returns a random one (datCalcRand). */
// FUN_00308A80
u16 datCalcPickRandomDiaOrMediaSkill(DatUnit* unit)
{
    u16 items[16];
    u16 total;
    u16* skills;
    u16 count;
    u16 i;

    total = datCalcGetUnitSkillSlotCount();
    skills = datCalcGetUnitSkills(unit);
    count = 0;
    for (i = 0; i < total && count < ARRAY_SIZE(items); i++) {
        if (datCalcIsDiaOrMediaSkill(skills[i])) {
            items[count] = skills[i];
            count++;
        }
    }
    if (count == 0) {
        return 0;
    }
    return items[datCalcRand(count)];
}
#pragma pop





// FUN_00308ba0
u32 datCalcGetUnitSkillSlotCount(void)
{
    return 8;
}





// FUN_00308bb0
u16* datCalcGetUnitSkills(DatUnit* unit)
{
  if ((unit->flags & UNIT_FLAG_ENEMY) == 0) {
    if (unit->id >= PC_MAX) {
      K_Assert("datCalc.c", 0x1051);
    }
    return datPersonaGetSkillsByPcId(unit->id);
  } else {
    if (unit->id >= CHAR_COUNT) {
      K_Assert("datCalc.c", 0x1054);
    }
    return gBtlEnemyDataTable[unit->id].skills;
  }
}





// FUN_00308C60
u32 datCalcGetHeldWeaponType(DatUnit* unit)
{
    /* Residual: retail shares one tail for the two default returns; without the goto the branch targets after the weapon switch sit one instruction off. */
    s16 weaponIdx;
    u16 weaponId;
    DatCalcWeapon* weapon;
    u32 category;

    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        return WEAPON_TYPE_1H_SWORD;
    }

    switch (unit->id)
    {
        case PC_HERO:
            weaponIdx = datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_WEAPON);
            weaponId = datGetEquipmentId(PC_HERO, weaponIdx);
            weapon = datGetWeaponRecord((s16)weaponId);
            category = weapon->category;

            switch (category)
            {
                case WEAPON_CATEGORY_2H_SWORD:
                case WEAPON_CATEGORY_FUSED_2H_SWORD:
                    return WEAPON_TYPE_2H_SWORD;
                case WEAPON_CATEGORY_1H_SWORD:
                case WEAPON_CATEGORY_FUSED_1H_SWORD:
                    return WEAPON_TYPE_1H_SWORD;
                case WEAPON_CATEGORY_BOW:
                case WEAPON_CATEGORY_FUSED_BOW:
                    return WEAPON_TYPE_BOW;
                case WEAPON_CATEGORY_SPEAR:
                case WEAPON_CATEGORY_FUSED_SPEAR:
                    return WEAPON_TYPE_SPEAR;
                case WEAPON_CATEGORY_AXE:
                case WEAPON_CATEGORY_FUSED_AXE:
                    return WEAPON_TYPE_AXE;
                case WEAPON_CATEGORY_FIST:
                case WEAPON_CATEGORY_FUSED_FIST:
                    return WEAPON_TYPE_FIST;
                case WEAPON_CATEGORY_GUN:
                case WEAPON_CATEGORY_FUSED_GUN:
                    return WEAPON_TYPE_GUN;
                case WEAPON_CATEGORY_KNIFE:
                case WEAPON_CATEGORY_FUSED_KNIFE:
                    return WEAPON_TYPE_KNIFE;
                default:
                    K_ASSERT(false, 4237);
                    break;
            }
            break;
        case PC_YUKARI:
            return WEAPON_TYPE_BOW;
        case PC_AIGIS:
            return WEAPON_TYPE_GUN;
        case PC_MITSURU:
            return WEAPON_TYPE_1H_SWORD;
        case PC_JUNPEI:
            return WEAPON_TYPE_2H_SWORD;
        case PC_FUUKA:
            return WEAPON_TYPE_1H_SWORD;
        case PC_AKIHIKO:
            return WEAPON_TYPE_FIST;
        case PC_KEN:
            return WEAPON_TYPE_SPEAR;
        case PC_SHINJIRO_OR_METIS:
            return WEAPON_TYPE_AXE;
        case PC_KOROMARU:
            return WEAPON_TYPE_KNIFE;
        default:
            K_ASSERT(false, 4259);
            break;
    }
    return WEAPON_TYPE_1H_SWORD;
}





/* W323 measured: opt_common_subs off nd152 -> 147, object 236/288; reset nd152. */
// FUN_00308ed0
u16 datCalcGetWeaponId(DatUnit* unit)
{
    u16 result;

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        return 0;
    }
    K_ASSERT(unit->id < 0xb, 0x10b8);
    result = datGetEquipmentId((s16)unit->id, datGetEquipmentIdx((s16)unit->id, EQUIPMENT_TYPE_WEAPON));
    K_ASSERT(result < 0xff, 0x10bd);
    return result;
}





/* Return the held weapon type's hit count from the 8-byte table gDatWeaponHitCounts (3 for the six melee types, 1 for bow
 * and gun), or 1 for an enemy. btlAction.c runs that many weapon strikes on a weak or critical hit (through
 * datCalcGetWeaponHitCountForKind), and a value >= 2 is what lets datCalcRollHitKind roll a double strike.
 * measured: retail expands this into datCalcRollHitKind (0030adf4, with the unit's enemy test a second time behind it);
 * callee-scoped auto_inline. */
#pragma push
#pragma auto_inline on
// FUN_00308f80
u8 datCalcGetWeaponHitCount(DatUnit* unit)
{
    u32 weaponType;

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0)
    {
        return 1;
    }
    weaponType = datCalcGetHeldWeaponType(unit);
    return gDatWeaponHitCounts[weaponType & 0xff];
}
#pragma pop





/* Retail expands this into the later datCalcRollHitCount (its own enemy-flag test sits in front of the expanded copy, the same test a
 * second time); callee-scoped auto_inline, the only caller before 0x30b9a0 is in another unit. */
#pragma push
#pragma auto_inline on
/* Number of weapon hits of an attack for a hit kind: 1 for an enemy or a single-hit weapon; the weapon's table value (3
 * for melee) for a critical or weak hit; 2 for a double strike (BTL_HIT_KIND_DOUBLE_STRIKE); otherwise 1. btlTarget
 * stores it in the target record, uses it as the column of the weapon hit-rate table, and btlAction plays that many
 * strike animations. */
// FUN_00308fd0
u8 datCalcGetWeaponHitCountForKind(DatUnit* unit, u16 effect)
{
    u8 mode;

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        mode = 1;
    } else {
        u32 weaponType = datCalcGetHeldWeaponType(unit);
        mode = gDatWeaponHitCounts[weaponType & 0xff];
    }
    if (mode == 1) {
        return 1;
    }
    if ((effect & 6) != 0) {
        return mode;
    }
    if (effect == 8) {
        return 2;
    }
    return 1;
}
#pragma pop





// Provisional name: which = 0 / 1 as attack / accuracy: read from the body and its formula-term caller only
// FUN_00309080
u32 datCalcGetPhysicalAttackStat(DatUnit* unit, u8 which)
{
    u16 id;
    s32 equipmentIdx;
    /* Retail's views in this function (config/retail_view_allowlist.txt): the returned halfword is handed on as the full word, with no andi 0xFFFF. */
    extern u32 datGetEquipmentAttack(s16 pcId, s32 equipmentIdx);
    extern u32 datGetEquipmentAccuracy(s16 pcId, s32 equipmentIdx);

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        id = unit->id;
        K_ASSERT(id < 0x150, 0x1106);
        K_ASSERT((gBtlSkillTable[gBtlEnemyDataTable[id].skillId].flags & 2) != 0, 0x1108);
        switch (which) {
        case 0:
            return gBtlEnemyDataTable[id].attackPower;
        case 1:
            return gBtlEnemyDataTable[id].attackHitRate;
        default:
            K_ASSERT(false, 0x1112);
        }
    } else {
        id = unit->id;
        K_ASSERT(id < 11, 0x1116);
        equipmentIdx = datGetEquipmentIdx((s16)id, EQUIPMENT_TYPE_WEAPON);
        switch (which) {
        case 0:
            return datGetEquipmentAttack((s16)id, equipmentIdx);
        case 1:
            return datGetEquipmentAccuracy((s16)id, equipmentIdx);
        default:
            K_ASSERT(false, 0x111f);
        }
    }
    return 0;
}





// FUN_00309250
u32 datCalcGetDefenseEquipmentStat(DatUnit* unit, u8 which)
{
    u16 id;
    s16 equipmentIdx;
    /* Retail's views in this function (config/retail_view_allowlist.txt): the returned halfword is handed on as the full word, with no andi 0xFFFF. */
    extern u32 datGetEquipmentEvasion(s16 pcId, s32 equipmentIdx);
    extern u32 datGetEquipmentDefense(s16 pcId, s32 equipmentIdx);
    /* Retail's view in this function (config/retail_view_allowlist.txt): the s16 index is taken from the returned word, with no sll/sra. */
    extern u32 datGetEquipmentIdx();

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        switch (which) {
        case 0:
            return 10;
        case 1:
            return 10;
        default:
            K_ASSERT(false, 0x113d);
        }
    } else {
        id = unit->id;
        K_ASSERT(id < 0xb, 0x1141);
        switch (which) {
        case 0:
            equipmentIdx = datGetEquipmentIdx((s16)id, EQUIPMENT_TYPE_BOOTS);
            return datGetEquipmentEvasion((s16)id, equipmentIdx);
        case 1:
            equipmentIdx = datGetEquipmentIdx((s16)id, EQUIPMENT_TYPE_ARMOR);
            return datGetEquipmentDefense((s16)id, equipmentIdx);
        default:
            K_ASSERT(false, 0x114b);
        }
    }
    return 0;
}





// Provisional name: whether it draws (the effect may only appear in other battle starts - ambush / first-strike - or inside the unit-load fade that the shots miss)
// FUN_003093A0
u8 datCalcGetWeaponAttackVariant(DatUnit* unit)
{
    s16 equipmentIdx;
    u16 result;
    u32 value;

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        value = 0;
    } else {
        K_ASSERT(unit->id < 0xb, 0x10b8);
        equipmentIdx = datGetEquipmentIdx((s16)unit->id, EQUIPMENT_TYPE_WEAPON);
        result = datGetEquipmentId((s16)unit->id, equipmentIdx);
        K_ASSERT(result < 0xff, 0x10bd);
        value = result;
    }
    result = value;
    K_ASSERT(result >= 0xc0 && result < 0xe0, 0x115f);
    return gDatWeaponAttackVariants[result - 0xc0];
}





/* Whether a physical skill reaches its target: 1 hit, 4 miss, 0x100 / 0x200 / 0x400 the target's block, repel and absorb
 * (a shield, a counter passive or its affinity). The skill record is written out at each use (accuracy compared twice:
 * `(table + 0xe) + offset` at 0030992c). The charm test of an always-hitting skill is a switch on the test's result:
 * retail jumps straight to the exit for 1 (0030954c), where `if (...) return 1; return 4;` joins the two returns. */
// FUN_00309490
s32 datCalcRollHitOutcome(DatUnit* source, DatUnit* target, u16 skillId, s32 options)
{
    s32 evadeBonus;
    s32 rate;
    s32 roll;
    f32 defenseRate;
    f32 attackRate;
    f32 evadeMultiplier;
    f32 hitMultiplier;
    s32 trigger;
    s16 chance;
    s32 mask;
    s16 element;
    s32 hit;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0x1175);
    switch (gBtlSkillTable[skillId].specialRule)
    {
    case BTL_SKILL_RULE_GHASTLY_WAIL:
        switch (datCalcChkBadStatus(target, UNIT_BADSTATUS_FEAR))
        {
        case 0:
            break;
        default:
            return 1;
        }
        return 4;
    }
    element = datCalcGetSkillAttribute(source, skillId);
    mask = datCalcGetElementBit(element);
    if (!(mask & ELEMENT_MASK_NO_DAMAGE))
    {
        if (mask & ELEMENT_MASK_PHYSICAL)
        {
            if (datCalcGetBuffLevelOrFlag(target, DAT_BUFF_TETRAKARN) > 0)
            {
                target->buffClearFlags |= DAT_BUFF_BIT(DAT_BUFF_TETRAKARN);
                return 0x200;
            }
            if (!(options & 2))
            {
                chance = 0;
                if (datCalcHasSkill(target, SKILL_HIGH_COUNTER) || (datCalcUnitCountEquipmentWithEffect(target, EQUIP_EFFECT_HIGH_COUNTER) & 0xffff))
                {
                    chance = 0x14;
                    trigger = 0x1222;
                }
                else if (datCalcHasSkill(target, SKILL_COUNTERSTRIKE) || (datCalcUnitCountEquipmentWithEffect(target, EQUIP_EFFECT_COUNTERSTRIKE) & 0xffff))
                {
                    chance = 0xf;
                    trigger = 0x1221;
                }
                else if (datCalcHasSkill(target, SKILL_COUNTER) || (datCalcUnitCountEquipmentWithEffect(target, EQUIP_EFFECT_COUNTER) & 0xffff))
                {
                    chance = 0xa;
                    trigger = 0x1220;
                }
                if (chance != 0 && (roll = datCalcRand(DATCALC_RAND_PERCENT)) < chance)
                {
                    target->passiveTrigger = trigger;
                    return 0x200;
                }
            }
        }
        else if (!(mask & ELEMENT_BIT(ELEMENT_ALMIGHTY)) && datCalcGetBuffLevelOrFlag(target, DAT_BUFF_MAKARAKARN) > 0)
        {
            target->buffClearFlags |= DAT_BUFF_BIT(DAT_BUFF_MAKARAKARN);
            return 0x200;
        }
        if (datCalcGetPackedBuffLevel(target, DAT_BUFF_MOONLESS_GOWN) > 0)
        {
            return 0x200;
        }
        if (datCalcGetPackedBuffLevel(target, DAT_BUFF_INFINITY) > 0)
        {
            return 0x100;
        }
        if (datCalcGetPackedBuffLevel(target, DAT_BUFF_VALHALLA) > 0)
        {
            return 0x100;
        }
        rate = datCalcGetUnitElementAffinity(target, element);
        if (rate & AFFINITY_REPEL)
        {
            return 0x200;
        }
        if (rate & AFFINITY_ABSORB)
        {
            return 0x400;
        }
        if (rate & AFFINITY_NULL)
        {
            return 0x100;
        }
    }
    if (gBtlSkillTable[skillId].hitRate == 0)
    {
        return 4;
    }
    if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
    {
        return 1;
    }
    if (gBtlSkillTable[skillId].hitRate >= 100)
    {
        return 1;
    }
    if (target->flags & UNIT_FLAG_ALWAYS_HIT)
    {
        return 1;
    }
    switch (target->bad & UNIT_BADSTATUS_STATUS_MASK)
    {
    case UNIT_BADSTATUS_FREEZE:
    case UNIT_BADSTATUS_SHOCK:
    case UNIT_BADSTATUS_DISTRESS:
    case UNIT_BADSTATUS_OVERHEAT:
        return 1;
    }
    attackRate = datCalcGetBuffMultiplier(source, DAT_BUFF_HIT_RATE, skillId);
    defenseRate = datCalcGetBuffMultiplier(target, DAT_BUFF_EVASION, skillId);
    evadeMultiplier = 1.0f;
    hitMultiplier = 1.0f;
    evadeBonus = 0;
    trigger = 0;
    if (datCalcUnitPhysicalCondition(source) == PHYSICAL_CONDITION_SICK || datCalcUnitPhysicalCondition(source) == PHYSICAL_CONDITION_SLIGHTLY_SICK)
    {
        evadeMultiplier *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 0.5f : 0.4f;
    }
    if (datCalcUnitPhysicalCondition(target) == PHYSICAL_CONDITION_SICK || datCalcUnitPhysicalCondition(target) == PHYSICAL_CONDITION_SLIGHTLY_SICK)
    {
        evadeMultiplier *= datCalcFlagClear(FLG_DIFFICULTY_HARD) ? 2.0f : 2.2f;
    }
    else if (datCalcUnitPhysicalCondition(target) != PHYSICAL_CONDITION_GOOD)
    {
        if (datCalcUnitPhysicalCondition(target) == PHYSICAL_CONDITION_GREAT)
        {
            evadeMultiplier *= 0.9f;
        }
    }
    if (!(options & 2))
    {
        switch (element)
        {
        case ELEMENT_SLASH:
            if (datCalcHasSkill(target, SKILL_EVADE_SLASH))
            {
                hitMultiplier *= 0.6f;
                trigger = 0x11fd;
            }
            else if (datCalcHasSkill(target, SKILL_DODGE_SLASH))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x11fc;
            }
            break;
        case ELEMENT_STRIKE:
            if (datCalcHasSkill(target, SKILL_EVADE_STRIKE))
            {
                hitMultiplier *= 0.6f;
                trigger = 0x11ff;
            }
            else if (datCalcHasSkill(target, SKILL_DODGE_STRIKE))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x11fe;
            }
            break;
        case ELEMENT_PIERCE:
            if (datCalcHasSkill(target, SKILL_EVADE_PIERCE))
            {
                hitMultiplier *= 0.6f;
                trigger = 0x1201;
            }
            else if (datCalcHasSkill(target, SKILL_DODGE_PIERCE))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x1200;
            }
            break;
        case ELEMENT_FIRE:
            if (datCalcHasSkill(target, SKILL_EVADE_FIRE))
            {
                hitMultiplier *= 0.6f;
                trigger = 0x1203;
            }
            else if (datCalcHasSkill(target, SKILL_DODGE_FIRE))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x1202;
            }
            break;
        case ELEMENT_ICE:
            if (datCalcHasSkill(target, SKILL_EVADE_ICE))
            {
                hitMultiplier *= 0.6f;
                trigger = 0x1205;
            }
            else if (datCalcHasSkill(target, SKILL_DODGE_ICE))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x1204;
            }
            break;
        case ELEMENT_WIND:
            if (datCalcHasSkill(target, SKILL_EVADE_WIND))
            {
                hitMultiplier *= 0.6f;
                trigger = 0x1207;
            }
            else if (datCalcHasSkill(target, SKILL_DODGE_WIND))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x1206;
            }
            break;
        case ELEMENT_ELEC:
            if (datCalcHasSkill(target, SKILL_EVADE_ELEC))
            {
                hitMultiplier *= 0.6f;
                trigger = 0x1209;
            }
            else if (datCalcHasSkill(target, SKILL_DODGE_ELEC))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x1208;
            }
            break;
        }
        if (hitMultiplier == 1.0f)
        {
            if ((mask & ELEMENT_MASK_PHYSICAL) && datCalcHasSkill(target, SKILL_PREMONITION))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x120e;
            }
            if ((mask & 0x6f0) && datCalcHasSkill(target, SKILL_ANGELIC_GRACE))
            {
                hitMultiplier *= 0.85f;
                trigger = 0x120f;
            }
        }
        if (datCalcHasSkill(target, SKILL_FIRM_STANCE))
        {
            return 1;
        }
        if (datCalcHasSkill(target, SKILL_ALI_DANCE))
        {
            hitMultiplier *= 0.5f;
        }
        if (datCalcGetPackedBuffLevel(target, DAT_BUFF_CADENZA) > 0)
        {
            hitMultiplier *= 0.7f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_ORGIA))
        {
            datGetScenarioMode();
            evadeMultiplier *= 0.5f;
        }
    }
    hit = datScriptRunFormula(DATFORMULA_HIT_RATE, source, target, skillId, 0);
    if (!(target->flags & UNIT_FLAG_ENEMY))
    {
        switch (element)
        {
        case ELEMENT_SLASH:
        case ELEMENT_STRIKE:
        case ELEMENT_PIERCE:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_PHYS_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_PHYS_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_PHYS_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        }
        switch (element)
        {
        case ELEMENT_FIRE:
        case ELEMENT_ICE:
        case ELEMENT_ELEC:
        case ELEMENT_WIND:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_MAGIC_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_MAGIC_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_MAGIC_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        }
        switch (element)
        {
        case ELEMENT_SLASH:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_SLASH_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_SLASH_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_SLASH_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        case ELEMENT_STRIKE:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_STRIKE_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_STRIKE_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_STRIKE_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        case ELEMENT_PIERCE:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_PIERCE_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_PIERCE_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_PIERCE_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        case ELEMENT_FIRE:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_FIRE_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_FIRE_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_FIRE_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        case ELEMENT_ICE:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_ICE_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_ICE_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_ICE_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        case ELEMENT_ELEC:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_ELEC_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_ELEC_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_ELEC_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        case ELEMENT_WIND:
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_WIND_LOW))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_WIND_MED))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, EQUIP_EFFECT_EVADE_WIND_HIGH))
            {
                evadeBonus += 0xf;
            }
            break;
        }
    }
    rate = (s32)(hitMultiplier * (evadeMultiplier * (defenseRate * ((f32)hit * attackRate)))) - evadeBonus;
    if (rate > 99)
    {
        rate = 99;
    }
    else if (rate < 50)
    {
        rate = 50;
    }
    roll = datCalcRand(DATCALC_RAND_PERCENT);
    if (roll >= rate)
    {
        target->passiveTrigger = trigger;
        return 4;
    }
    return 1;
}





/* Roll hit kind, not outcome: 1 plain, 2 critical, 4 weakness, 8 a second weapon strike. Absorb is outcome 0x400
 * and can convert damage to healing.
 * The skill record is written out at each use: the critical rate compared twice gives
 * retail's `(table + 0x25) + offset` address (0030a9a8), and the offset is kept for the expanded datCalcIsWeaponSkill.
 * `options` is never read: the call at 002d6a50 (btlTargetCalcActionResults) sets $a4 from the action's option word, and the
 * outcome travels as the u16 it is there (an s32 parameter adds an andi per call). */
// FUN_0030a740
s32 datCalcRollHitKind(DatUnit* source, DatUnit* target, u16 skillId, u16 outcome, u32 options)
{
    s16 element;
    s32 mask;
    s32 affinity;
    s32 base;
    s32 threshold;
    f32 multiplier;
    s32 bonus;
    s32 scaled;
    s32 total;
    s32 rate;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0x139b);
    switch (outcome & 0xffff)
    {
    case 0x200:
    case 0x400:
    case 0x100:
    case 2:
    case 4:
        return 1;
    }
    element = datCalcGetSkillAttribute(source, skillId);
    mask = datCalcGetElementBit(element);
    if (mask & ELEMENT_MASK_NO_DAMAGE)
    {
        return 1;
    }
    affinity = datCalcGetUnitElementAffinity(target, element);
    if (!(mask & ELEMENT_MASK_PHYSICAL) && (!(mask & ELEMENT_BIT(ELEMENT_ALMIGHTY)) || gBtlSkillTable[skillId].damageClass != BTL_SKILL_DAMAGE_PHYSICAL))
    {
        if (affinity & AFFINITY_WEAK)
        {
            return 4;
        }
        return 1;
    }
    if (gBtlSkillTable[skillId].critRate == 0)
    {
        return (affinity & AFFINITY_WEAK) ? 4 : 1;
    }
    if (target->flags & UNIT_FLAG_NO_CRITICAL)
    {
        return (affinity & AFFINITY_WEAK) ? 4 : 1;
    }
    if (affinity & AFFINITY_WEAK)
    {
        return 4;
    }
    bonus = 0;
    threshold = 0;
    multiplier = 1.0f;
    if (gBtlSkillTable[skillId].critRate == 100)
    {
        bonus = 100;
        threshold = 100;
    }
    switch (gBtlSkillTable[skillId].damageClass)
    {
    case BTL_SKILL_DAMAGE_PHYSICAL:
        if (bonus == 0)
        {
            bonus = datScriptRunFormula(DATFORMULA_CRITICAL, source, target, skillId, 0);
        }
        if (datCalcHasSkill(target, SKILL_SHARP_STUDENT))
        {
            multiplier *= 0.5f;
        }
        if (datCalcHasSkill(source, SKILL_APT_PUPIL))
        {
            multiplier *= 2.0f;
        }
        scaled = (s32)((f32)bonus * multiplier);
        base = 0;
        switch (target->bad & UNIT_BADSTATUS_STATUS_MASK)
        {
        case UNIT_BADSTATUS_DISTRESS:
            base += 50;
            break;
        case UNIT_BADSTATUS_DIZZY:
            base += 40;
            break;
        case UNIT_BADSTATUS_FEAR:
            base += 100;
            break;
        case UNIT_BADSTATUS_SHOCK:
            base += 100;
            break;
        }
        if (datCalcUnitPhysicalCondition(source) != PHYSICAL_CONDITION_GOOD)
        {
            if (datCalcUnitPhysicalCondition(source) == PHYSICAL_CONDITION_GREAT)
            {
                base += 15;
            }
        }
        if (datCalcIsWeaponSkill(skillId))
        {
            if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_CRIT_UP_LOW))
            {
                base += 5;
            }
            if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_CRIT_UP_MED))
            {
                base += 10;
            }
            if (datCalcUnitHasEquipmentEffect(source, EQUIP_EFFECT_CRIT_UP_HIGH))
            {
                base += 15;
            }
        }
        if (datCalcGetPackedBuffLevel(source, DAT_BUFF_CRITICAL_UP) > 0)
        {
            base += 7;
        }
        if (datCalcGetPackedBuffLevel(source, DAT_BUFF_CRITICAL_WAY_UP) > 0)
        {
            base += 15;
        }
        total = scaled + base;
        if (total > 100)
        {
            total = 100;
        }
        else if (total < 0)
        {
            total = 0;
        }
        if ((s32)datCalcRand(DATCALC_RAND_PERCENT) < threshold)
        {
            return 2;
        }
        if ((s32)datCalcRand(DATCALC_RAND_PERCENT) < 0)
        {
            return 2;
        }
        if ((s32)datCalcRand(DATCALC_RAND_PERCENT) < total)
        {
            return 2;
        }
        if (datCalcIsWeaponSkill(skillId))
        {
            if (datCalcGetWeaponHitCount(source) >= 2 && !(source->flags & UNIT_FLAG_ENEMY))
            {
                rate = (s32)(2.0f * (f32)total);
                if (rate > 50)
                {
                    rate = 50;
                }
                else if (rate < 0)
                {
                    rate = 0;
                }
                if ((s32)datCalcRand(DATCALC_RAND_PERCENT) < rate)
                {
                    return 8;
                }
            }
        }
        break;
    case BTL_SKILL_DAMAGE_MAGIC:
        break;
    default:
        K_Assert(__FILE__, 0x147e);
        break;
    }
    return 1;
}





/* Whether a hit on this target can knock it down at all.
 * Asserts skillId < SKILL_ACTIVE_COUNT, returns 0 for a target already DOWN or when the outcome is not a hit or
 * target flag 0x10, and checks the skill's effectKind. */
// FUN_0030af00
u32 datCalcCanKnockDown(DatUnit* attacker, DatUnit* target, u16 skillId, u16 flags, u16 mode)
{
    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0x1494);
    if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
    {
        return 0;
    }
    if (flags != 1)
    {
        return 0;
    }
    if ((target->flags & UNIT_FLAG_NO_KNOCKDOWN) != 0)
    {
        return 0;
    }
    if (gBtlSkillTable[skillId].effectKind == BTL_SKILL_EFFECT_NONE &&
        !(gBtlSkillTable[skillId].type == BTL_SKILL_TYPE_INFLICT && (gBtlSkillTable[skillId].badStatusMask & 0x80000) != 0))
    {
        return 0;
    }
    if ((datCalcGetElementBit(datCalcGetSkillAttribute(attacker, skillId)) & ELEMENT_MASK_NO_DAMAGE) != 0)
    {
        return 0;
    }
    return 1;
}





/* `options` is never read: the call at 002d6c10 (btlTargetCalcActionResults) sets $a5 from the action's option word. */
// FUN_0030b130
u32
datCalcCheckKnockDown(DatUnit* attacker, DatUnit* target, u16 skillId, u16 outcome, u16 hitKind, u32 options)
{
  u32 result;
  s32 applied;

  if (skillId >= SKILL_ACTIVE_COUNT) {
    K_Assert("datCalc.c", 0x14c2);
  }
  applied = datCalcCanKnockDown(attacker, target, skillId, outcome, hitKind);
  if (applied == 0) {
    result = 0;
  } else if (((hitKind & 0xffff) == 2) || ((hitKind & 0xffff) == 4)) {
    result = 1;
  } else {
    result = 0;
  }
  return result;
}






/* `hitKind` and `options` are never read: the call at 002d6c34 (btlTargetCalcActionResults) sets $a4 and $a5 as well, and the
 * outcome is an unsigned halfword there (an s16 view re-extends it with dsll32/dsra32). */
/* Rolls whether the attacker stumbles (slips) after a physical skill missed a target: 70% for party members, 100% for
 * enemies, 80 / 50 / 0 with the stumble-reduce (low / high) and stumble-prevent equipment effects.
 * Not for downed targets, the hero's ranged weapons or Yukari and Aigis. The result becomes flag 4 of the target
 * result: the attacker plays a recover animation under the ATTACK_SLIP camera state. */
// FUN_0030b210
u32 datCalcRollStumbleOnMiss(DatUnit* attacker, DatUnit* target, u16 skillId, u16 outcome, u16 hitKind, u32 options)
{
    u16 chance;
    s32 roll;
    u8 weapon;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0x14f5);
    if ((gBtlSkillTable[skillId].flags & BTL_SKILL_FLAG_WEAPON) == 0)
    {
        return 0;
    }
    if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
    {
        return 0;
    }
    if ((attacker->flags & UNIT_FLAG_NO_STUMBLE) != 0)
    {
        return 0;
    }
    if ((attacker->flags & UNIT_FLAG_ENEMY) == 0)
    {
        K_ASSERT(attacker->id < 11, 0x1506);
        switch (attacker->id)
        {
        case 1:
            weapon = datCalcGetHeldWeaponType(attacker);
            if (weapon == 6 || weapon == 7)
            {
                return 0;
            }
            break;
        case PC_YUKARI:
        case PC_AIGIS:
            return 0;
        }
    }
    if (outcome != BTL_HIT_OUTCOME_MISS && outcome != 2)
    {
        return 0;
    }
    if (attacker->flags & UNIT_FLAG_ENEMY)
    {
        chance = 100;
    }
    else
    {
        chance = 70;
    }
    if (datCalcUnitHasEquipmentEffect(attacker, EQUIP_EFFECT_STUMBLE_REDUCE_LOW))
    {
        chance = 80;
    }
    if (datCalcUnitHasEquipmentEffect(attacker, EQUIP_EFFECT_STUMBLE_REDUCE_HIGH))
    {
        chance = 50;
    }
    if (datCalcUnitHasEquipmentEffect(attacker, EQUIP_EFFECT_STUMBLE_PREVENT))
    {
        chance = 0;
    }
    roll = datCalcRand(DATCALC_RAND_PERCENT);
    if (roll < chance)
    {
        return 1;
    }
    return 0;
}





/* Affinity flags of a unit for a skill's element: 0 for element -1, 100 for the non-damage elements, else
 * datCalcGetUnitAffinity. */
// Provisional name: how it differs from datCalcGetUnitAffinity: it repeats that function's element -1 / non-damage prelude with its own asserts and then calls it
// FUN_0030b4b0
u32 datCalcGetUnitElementAffinity(DatUnit* unit, s16 element)
{
  u32 result;
  u32 mask;
  short elemId;

  elemId = element;
  if (elemId == -1) {
    result = 0;
  } else {
    if (elemId >= 0x13) {
      K_Assert("datCalc.c", 0x154b);
    }
    if (elemId >= 0x13) {
      K_Assert("datCalc.c", 0xea8);
    }
    mask = 1 << ((int)elemId + 1);
    if ((mask & 1) != 0) {
      result = 0;
    } else if ((mask & 0xe0000) != 0) {
      result = 100;
    } else {
      {
        result = datCalcGetUnitAffinity(unit, element);
      }
    }
  }
  return result;
}





// FUN_0030b5a0
s32 datCalcIsDead(const DatUnit* unit, s32 hpDelta)
{
    if (unit->bad & UNIT_BADSTATUS_DEAD ? 1 : 0)
    {
        return true;
    }

    return (unit->hp + hpDelta) <= 0;
}





// FUN_0030b5e0
u32 datCalcIsLowHp(DatUnit* unit)
{
    u16 hp;

    hp = unit->hp;

    return ((hp * 100) / datCalcGetMaxHp(unit)) < 26; // is hp below 26%
}





/* Roll which guard (item or passive) protects a unit from a light/dark instant-kill skill; returns its skill id or
 * -1.
 * For a skill of attribute 8 (light) or 9 (dark) returns the id of the guard skill that triggers for the unit (the
 * held item 0xfc7 gives 0x1b6; SKILL_ROSARY / SKILL_PRAYER_BEADS 10%, SKILL_SURVIVE_LIGHT / SKILL_SURVIVE_DARK 50%,
 * SKILL_ENDURE_LIGHT / ... */
// Provisional name: which skills the guard applies to (instant-kill attribute 8 and item 0xfc7 are read from the body only)
// FUN_0030b640
s16 datCalcRollInstantKillGuard(DatUnit* unit, u16 skillId)
{
    s16 result;
    s16 attr;
    u32 hasItem;
    s32 roll;

    result = -1;
    if ((unit->flags & UNIT_FLAG_FORCE_ENDURE_RESULT) != 0)
    {
        return 0;
    }
    attr = datCalcGetSkillAttribute(unit, skillId);
    if (attr == 8)
    {
        if ((unit->flags & UNIT_FLAG_ENEMY) != 0)
        {
            hasItem = 0;
        }
        else
        {
            hasItem = datGetItemCount(unit->id, ITEM_HOMUNCULUS) > 0;
        }
        if (hasItem != 0)
        {
            result = 0x1b6;
        }
        if (datCalcHasSkill(unit, SKILL_ROSARY) != 0)
        {
            roll = datCalcRand(DATCALC_RAND_PERCENT);
            if (roll < 10)
            {
                result = 0x244;
            }
        }
        if (datCalcHasSkill(unit, SKILL_SURVIVE_LIGHT) != 0)
        {
            roll = datCalcRand(DATCALC_RAND_PERCENT);
            if (roll < 50)
            {
                result = 0x24b;
            }
        }
        if (datCalcHasSkill(unit, SKILL_ENDURE_LIGHT) != 0)
        {
            result = 0x259;
        }
    }
    else if (attr == 9)
    {
        if ((unit->flags & UNIT_FLAG_ENEMY) != 0)
        {
            hasItem = 0;
        }
        else
        {
            hasItem = datGetItemCount(unit->id, ITEM_HOMUNCULUS) > 0;
        }
        if (hasItem != 0)
        {
            result = 0x1b6;
        }
        if (datCalcHasSkill(unit, SKILL_PRAYER_BEADS) != 0)
        {
            roll = datCalcRand(DATCALC_RAND_PERCENT);
            if (roll < 10)
            {
                result = 0x245;
            }
        }
        if (datCalcHasSkill(unit, SKILL_SURVIVE_DARK) != 0)
        {
            roll = datCalcRand(DATCALC_RAND_PERCENT);
            if (roll < 50)
            {
                result = 0x24c;
            }
        }
        if (datCalcHasSkill(unit, SKILL_ENDURE_DARK) != 0)
        {
            result = 0x25a;
        }
    }
    if (result == -1)
    {
        if ((unit->flags & UNIT_FLAG_ENDURING_SOUL_USED) == 0 && datCalcHasSkill(unit, SKILL_ENDURING_SOUL) != 0)
        {
            result = 0x23c;
        }
        else if ((unit->flags & UNIT_FLAG_ENDURE_USED) == 0 && datCalcHasSkill(unit, SKILL_ENDURE) != 0)
        {
            result = 0x23b;
        }
    }
    if (datCalcHasSkill(unit, SKILL_FOR_DEBUG) != 0)
    {
        result = 0x261;
    }
    return result;
}





/* Weapon skills return 1 for enemies, otherwise datCalcGetWeaponHitCountForKind. For other skills both bounds
 * must be positive: return minHits if minHits >= maxHits, otherwise draw in [minHits, maxHits). */
// FUN_0030b9a0
u8 datCalcRollHitCount(DatUnit* unit, u16 skillId, u16 effect)
{
    u8 minHits;
    u8 maxHits;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0x160b);
    if ((gBtlSkillTable[skillId].flags & BTL_SKILL_FLAG_WEAPON) != 0) {
        if ((unit->flags & UNIT_FLAG_ENEMY) == 0) {
            return datCalcGetWeaponHitCountForKind(unit, effect);
        }
        return 1;
    }
    minHits = gBtlSkillTable[skillId].minHits;
    maxHits = gBtlSkillTable[skillId].maxHits;
    K_ASSERT(minHits > 0 && maxHits > 0, 0x1619);
    if (minHits >= maxHits) {
        return minHits;
    }
    return (u8)(minHits + datCalcRand(maxHits - minHits));
}





// FUN_0030bb40
const char* datCalcGetSkillName(u16 skillId)
{
  if (skillId < SKILL_COUNT) {
  } else {
    K_Assert("datCalc.c", 0x162a);
  }
  return gSkillNameTable[skillId];
}

// FUN_0030bbb0
const char* datCalcGetArcanaName(u8 index)
{
  if (index < 0x20) {
  } else {
    K_Assert("datCalc.c", 0x1638);
  }
  return gDatArcanaNames[index].text;
}

// FUN_0030bc20
u16 datCalcGetSkillCardSkillId(u16 itemId)
{
  DatCalcSkillCard* card;

  card = (DatCalcSkillCard*)datGetSkillCardRecord(itemId);
  return card->skillId;
}

/* Experience an enemy unit gives.
 * BtlEnemyData.exp of the unit's enemy id (K_Assert id < 0x150), x1.3 when flag 0xbd0 and x1.2 when flag 0x1311. */
// FUN_0030bc50
u32 datCalcGetEnemyExperience(DatUnit* unit)
{
  s32 doubled;
  u32 exp;
  BtlEnemyData* enemy;

  if (unit->id >= CHAR_COUNT) {
    K_Assert("datCalc.c", 0x165b);
  }
  enemy = &gBtlEnemyDataTable[unit->id];
  exp = enemy->exp;
  doubled = datGetFlag(FLG_ENEMY_EXP_X1_3);
  if (doubled == 1) {
    exp = (u32)(1.3f * (float)exp);
  }
  doubled = datGetFlag(FLG_DIFFICULTY_EASY);
  if (doubled == 1) {
    exp = (u32)(1.2f * (float)exp);
  }
  return exp;
}





/* W323 measured: opt_loop_invariants on nd407 -> 404, object 716/736; reset nd407. */
#pragma opt_loop_invariants on
// One slot entry of the 0x3e-byte record: a skill id and its selection weight.


/* Roll the item/card spoils of a defeated enemy.
 * Asserts the unit is an enemy, rolls the weighted spoils table (DatCalcSlotEntry) with datCalcRand and the special
 * spoil with its flag. */
// FUN_0030bde0
u16 datCalcRollEnemySpoils(DatUnit* unit, s32* outFlag)
{
    u16 result;
    BtlEnemyData* record;
    u16 limit;
    u16 totalWeight;
    u16 cumulative;
    u16 index;
    u8 roll;
    u16 weightRoll;
    f32 limitScale;

    if ((unit->flags & UNIT_FLAG_ENEMY) == 0)
    {
        K_Assert("datCalc.c", 0x167b);
    }
    if (unit->id >= CHAR_COUNT)
    {
        K_Assert("datCalc.c", 0x167c);
    }
    record = gBtlEnemyDataTable + unit->id;
    result = 0;
    if (outFlag != NULL)
    {
        *outFlag = 0;
    }
    if (record->specialSpoilId != 0 && record->specialSpoilFlag != 0 && datGetFlag(record->specialSpoilFlag) != 0)
    {
        roll = datCalcRand(DATCALC_RAND_PERCENT);
        if (roll < record->specialSpoilChance)
        {
            result = record->specialSpoilId;
            if (outFlag != NULL)
            {
                *outFlag = 1;
            }
        }
    }
    if (result == 0)
    {
        totalWeight = 0;
        for (index = 0; index < 4; index++)
        {
            if (record->entries[index].id != 0 && (record->entries[index].id < 5000 || datIsFlagSet(0x1588 - record->entries[index].id) == 0))
            {
                totalWeight += record->entries[index].weight;
            }
        }
        limit = 200;
        if (datGetFlag(FLG_HARVEST_SPOILS_ROLL) == 1)
        {
            limitScale = 200.0f / 3.0f;
            limit = limitScale;
            if (limit == 0)
            {
                limit = 1;
            }
        }
        if (totalWeight > 0)
        {
            weightRoll = datCalcRand(limit);
            if (weightRoll < totalWeight)
            {
                totalWeight = datCalcRand(totalWeight);
                cumulative = 0;
                for (index = 0; index < 4; index++)
                {
                    if (record->entries[index].id != 0 && (record->entries[index].id < 5000 || datIsFlagSet(0x1588 - record->entries[index].id) == 0))
                    {
                        cumulative += record->entries[index].weight;
                        if (totalWeight < cumulative)
                        {
                            result = record->entries[index].id;
                            break;
                        }
                    }
                }
            }
        }
    }
    return result;
}
#pragma opt_loop_invariants reset





/* measured: datCalcGetAvailableFusionSpell nd 234 -> 0 with scoped opt_loop_invariants, the recipe table indexed directly (retail keeps only the scaled
 * row offset across the calls) and the party persona held in a pointer local (the id compare then takes (id, partner)). */
#pragma push
#pragma opt_loop_invariants on
/* The fusion spell the hero can cast now (equipped persona + a stocked partner), or NULL.
 * NULL in scenario mode (The Answer); otherwise looks for a row of gDatFusionSpellRecipes (32 rows) whose
 * first/second persona is the equipped hero persona (datPersonaGetEquippedHeroPersonaId) and whose partner is in the
 * stock (datPersonaGetHeroPersona) and returns the matching recipe row. */
// FUN_0030c0c0
const DatCalcRecipeRow* datCalcGetAvailableFusionSpell(void)
{
    u16 current;
    u16 count;
    u16 row;
    u16 member;
    u16 partner;
    DatPersonaWork* persona;

    if (datGetScenarioMode() != 0) {
        return NULL;
    }
    current = datPersonaGetEquippedHeroPersonaId();
    count = datPersonaGetHeroStockCapacity();
    for (row = 0; row < 0x20; row++) {
        if (current == gDatFusionSpellRecipes[row].first) {
            partner = gDatFusionSpellRecipes[row].second;
        } else if (current == gDatFusionSpellRecipes[row].second) {
            partner = gDatFusionSpellRecipes[row].first;
        } else {
            continue;
        }
        for (member = 0; member < count; member++) {
            if (datPersonaHeroPersonaValid(member)) {
                persona = datPersonaGetHeroPersona(member);
                if (persona->id == partner) {
                    return &gDatFusionSpellRecipes[row];
                }
            }
        }
    }
    return NULL;
}
#pragma pop





// FUN_0030c220
const DatCalcRecipeRow* datCalcGetFusionSpellRecipe(u16 skillId)
{
  s32 index;
  s32 valid;

  valid = 0;
  index = skillId;
  if ((index >= 0x110) && (index < 0x131)) {
    valid = 1;
  }
  K_ASSERT(!!valid == 1, 0x170D);
  return &gDatFusionSpellRecipes[index - 0x110];
}

/* Roll whether an escape attempt succeeds.
 * Chance = datScriptRunFormula(7 = escape chance), +10 with SKILL_FAST_RETREAT, clamped to 0x32..0x5a (flag 0x1319
 * clear) or 5..0x5a, then datCalcRand. */
// Provisional name: that a non-zero result means the escape SUCCEEDED: the body returns roll < chance (chance = escape formula 7 + 10 with Fast Retreat, clamped), and btlActionUpdateStateEscape ORs it with "all enemies down" and "opening side 1" and then ends the battle with endMode 3, so its local named noFlee looks inverted | runev1 run, still open: endMode 3 and the success branch were not reached
// FUN_0030c2a0
u32 datCalcRollEscape(DatUnit* unit)
{
  u16 chance;
  u16 roll;
  s32 flag;

  chance = datScriptRunFormula(DATFORMULA_ESCAPE, unit, unit, 0, 0);
  flag = datCalcHasSkill(unit, SKILL_FAST_RETREAT);
  if (flag != 0) {
    chance += 10;
  }
  flag = datGetFlag(FLG_DIFFICULTY_HARD);
  if (flag == 0) {
    if (chance > 0x5a) {
      chance = 0x5a;
    } else if (chance < 0x32) {
      chance = 0x32;
    }
  } else {
    if (chance > 0x5a) {
      chance = 0x5a;
    } else if (chance < 5) {
      chance = 5;
    }
  }
  roll = datCalcRand(DATCALC_RAND_PERCENT);
  return roll < chance;
}

// FUN_0030c3a0
u32 datCalcEnemyHasTableFlag(DatUnit* unit)
{
  u32 result;

  if ((unit->flags & UNIT_FLAG_ENEMY) == 0) {
    result = 0;
  } else {
    if (unit->id >= CHAR_COUNT) {
      K_Assert("datCalc.c", 0x174d);
    }
    if ((gBtlEnemyDataTable[unit->id].flags & BTL_ENEMY_FLAG_STORY_BOSS) != 0) {
      result = 1;
    } else {
      result = 0;
    }
  }
  return result;
}





// FUN_0030C440
void datCalcInitializeCharacters(void)
{
    u16 characterId;

    for (characterId = 1; characterId < 0xb; characterId++) {
        datCalcInitializeCharacter(characterId);
    }
}





// FUN_0030C490
void datCalcInitializeCharacter(u16 characterId)
{
    s16 id;
    s16 value;

    id = (s16)characterId;
    value = (s16)datGetMaxHp(id);
    datSetHp(id, value);
    value = (s16)datGetMaxSp(id);
    datSetSp(id, value);
    datClearBadStatus(id, -1);
}





// FUN_0030c510
void datCalcFormulaNoOp(void)
{
}

/* Formula 1 (physical damage (also used for physical healing)) of the default table.
 * Physical damage (also used for physical healing). */
// FUN_0030c520
void datCalcFormulaPhysicalDamage(void)
{
  float value;
  float product;

  if (datScriptIsWeaponSkill() != 0) {
    if (datScriptIsSourcePc() != 0) {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) + (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
      value = (((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) - 30.0f) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    } else {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      product = value * (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
      value = 0.9f * product;
    }
  } else {
    if (datScriptIsSourcePc() != 0) {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) + (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    } else {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
      value *= 0.9f;
      value -= 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
    }
  }
  datScriptSetCalculationResult((int)value);
}





/* Formula 2 (magic damage) of the default table.
 * Magic damage. */
// FUN_0030c930
void datCalcFormulaMagicDamage(void)
{
  float value;
  float result;
  float factor;

  if (datScriptIsSourcePc() != 0) {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
    value += (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
    value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
    value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_MAGIC) / 5.0f;
    result = sqrtf(value) * 10.0f;
    result *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
    factor = (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    factor = result * factor + (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER10_POWER, 0);
  } else {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
    value = gFloat0p8 *
            ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
    value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
    value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_MAGIC) / 5.0f;
    result = sqrtf(value) * 10.0f;
    factor = (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    factor = result * factor + (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER10_POWER, 0);
    factor *= 0.9f;
    factor -= 10.0f;
    factor *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
  }
  datScriptSetCalculationResult((int)factor);
}





/* Formula 3 (magic healing) of the default table.
 * Magic healing. */
// FUN_0030cb90
void datCalcFormulaHealing(void)
{
  s32 hasBonus;
  float extra;
  float total;
  float scaled;

  hasBonus = datScriptIsSourcePc();
  if (hasBonus != 0) {
    total = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER,0);
    extra = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER5_POWER,0);
    total = total + extra;
  }
  else {
    scaled = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER5_POWER,0);
    total = 0.6f * scaled + (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER,0);
  }
  datScriptSetCalculationResult((int)total);
  return;
}





/* Formula 4 (hit rate (accuracy)) of the default table.
 * Hit rate (accuracy). */
// FUN_0030cc40
void datCalcFormulaHitRate(void)
{
  float ratio;
  float value;
  float output;

  if (datScriptIsSourcePc() != 0) {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY) + 200.0f;
    value /= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_AGILITY) + 200.0f;
    output = value * (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_HIT_RATE, 0);
  } else {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY) + 200.0f;
    ratio = value / ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_AGILITY) + 200.0f);
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY) + 200.0f;
    value /= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_EVASION, 0) / 2.0f + 200.0f;
    output = ratio * value * (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_HIT_RATE, 0);
  }
  datScriptSetCalculationResult((int)output);
}





/* Formula 5 (critical rate) of the default table.
 * Critical rate. */
// FUN_0030cdb0
void datCalcFormulaCriticalRate(void)
{
  s32 hasBonus;
  float ratio;
  float divisor;
  float product;
  float result;

  hasBonus = datScriptIsSourcePc();
  if (hasBonus != 0) {
    ratio = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_LUCK) + 50.0f;
    divisor = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_LUCK) + 50.0f;
    ratio = ratio / divisor;
    product = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_CRIT_RATE,0);
    product = product * ratio;
    result = product;
  }
  else {
    ratio = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_LUCK) + 50.0f;
    divisor = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_LUCK) + 50.0f;
    ratio = ratio / divisor;
    product = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_CRIT_RATE,0);
    product = product * ratio;
    result = gFloat0p8 * product;
  }
  datScriptSetCalculationResult((int)result);
  return;
}





// FUN_0030CEC0
void datCalcFormulaTerm21(void)
{
    datScriptIsSourcePc();
    datScriptSetCalculationResult(datScriptEvalTerm(DATSCRIPT_TERM_SKILL_RAW_COLUMN, 0));
}





// FUN_0030CF00
void datCalcFormulaEscapeChance(void)
{
    f32 firstRatio;
    f32 result;

    result = 100.0f + datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY);
    firstRatio = result / (100.0f + datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_AGILITY));
    result = 100.0f + datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK);
    result = 75.0f * (firstRatio * (result / (100.0f + datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_LUCK))));
    result += 5.0f * datScriptEvalTerm(DATSCRIPT_TERM_ESCAPE_ATTEMPTS, 0);
    datScriptSetCalculationResult(result);
}





// FUN_0030D000
void datCalcFormulaCharmRecovery(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}




// FUN_0030D0E0
void datCalcFormulaDistressRecovery(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030D1C0
void datCalcFormulaDizzyRecovery(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030D2A0
void datCalcFormulaFearRecovery(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 40.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030D380
void datCalcFormulaRageRecovery(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 30.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030d460
void datCalcFormulaFreezeRecovery(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}

// FUN_0030d4a0
void datCalcFormulaShockRecovery(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}





// FUN_0030d4e0
void datCalcFormulaAllOutDamage(void)
{
  float value;

  value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
  value += (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
  value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) - 30.0f) * 30.0f /
          (value * 5.0f);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
  value = sqrtf(value) * 10.0f;
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_ROUND_UP_COUNT_PLUS_1, 0);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE_BATTLE, 0);
  datScriptSetCalculationResult((int)(value * gFloat0p8));
}





/* Formula 16 of the default table: chance of inflicting a bad status.
 * Ratio of products with the bonus flag. */
// FUN_0030d610
void datCalcFormulaAilmentRate(void)
{
  s32 hasBonus;
  float product;
  float ratio;
  float result;

  hasBonus = datScriptIsSourcePc();
  if (hasBonus != 0) {
    product = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_STATUS_RATE,0);
    product *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE,0);
    product *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_LUCK) + 100.0f;
    ratio = product / ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_LUCK) + 100.0f);
    result = ratio;
  }
  else {
    product = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_STATUS_RATE,0);
    product *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE,0);
    product *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_LUCK) + 100.0f;
    ratio = product / ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_LUCK) + 100.0f);
    result = gFloat0p8 * ratio;
  }
  datScriptSetCalculationResult((int)result);
  return;
}

// FUN_0030d750
void datCalcFormulaNoOpEasy(void)
{
}





/* Formula 1 (physical damage (also used for physical healing)) of the Easy difficulty table.
 * Physical damage (also used for physical healing). */
// FUN_0030d760
void datCalcFormulaPhysicalDamageEasy(void)
{
  float value;
  float product;

  if (datScriptIsWeaponSkill() != 0) {
    if (datScriptIsSourcePc() != 0) {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) + (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
      value = (((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) - 30.0f) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      product = value * (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
      value = 1.3f * product;
    } else {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      product = value * (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
      value = 0.6f * product;
    }
  } else {
    if (datScriptIsSourcePc() != 0) {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) + (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      product = value * (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
      value = 1.3f * product;
    } else {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
      value *= 0.6f;
      value -= 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
    }
  }
  datScriptSetCalculationResult((int)value);
}





/* Formula 2 (magic damage) of the Easy difficulty table.
 * Magic damage. */
// FUN_0030db80
void datCalcFormulaMagicDamageEasy(void)
{
  float value;
  float result;
  float factor;

  if (datScriptIsSourcePc() != 0) {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
    value += (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
    value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
    value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_MAGIC) / 5.0f;
    result = sqrtf(value) * 10.0f;
    result *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
    factor = (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    factor = result * factor + (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER10_POWER, 0);
    factor *= 1.3f;
  } else {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
    value = gFloat0p8 *
            ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
    value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
    value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_MAGIC) / 5.0f;
    result = sqrtf(value) * 10.0f;
    factor = (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    factor = result * factor + (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER10_POWER, 0);
    factor *= 0.6f;
    factor -= 10.0f;
    factor *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
  }
  datScriptSetCalculationResult((int)factor);
}

// FUN_0030ddf0
void datCalcFormulaHealingEasy(void)
{
  float value;
  float factor;

  if (datScriptIsSourcePc() != 0) {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0);
    factor = value + (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER5_POWER, 0);
    value = 1.5f * factor;
  } else {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER5_POWER, 0);
    factor = 0.5f;
    value = factor * value + (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0);
  }
  datScriptSetCalculationResult((int)value);
}





/* Formula 4 (hit rate (accuracy)) of the Easy difficulty table.
 * Hit rate (accuracy). */
// FUN_0030dec0
void datCalcFormulaHitRateEasy(void)
{
  float ratio;
  float value;
  float output;

  if (datScriptIsSourcePc() != 0) {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY) + 200.0f;
    value /= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_AGILITY) + 200.0f;
    output = value * (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_HIT_RATE, 0);
  } else {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY) + 200.0f;
    ratio = value / ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_AGILITY) + 200.0f);
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY) + 200.0f;
    value /= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_EVASION, 0) / 2.0f + 200.0f;
    output = ratio * value * (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_HIT_RATE, 0);
  }
  datScriptSetCalculationResult((int)output);
}





/* Formula 5 (critical rate) of the Easy difficulty table.
 * Critical rate. */
// FUN_0030e030
void datCalcFormulaCriticalRateEasy(void)
{
  s32 active;
  float term;
  float base;
  float ratio;

  active = datScriptIsSourcePc();
  if (active != 0) {
    term = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK);
    base = 50.0f;
    ratio = base + term;
    term = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_LUCK);
    base = 50.0f;
    base = base + term;
    ratio = ratio / base;
    base = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_CRIT_RATE, 0);
    base = base * ratio;
  } else {
    term = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK);
    base = 50.0f;
    ratio = base + term;
    term = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_LUCK);
    base = 50.0f;
    base = base + term;
    ratio = ratio / base;
    base = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_CRIT_RATE, 0);
    base = base * ratio * 0.5f;
  }
  datScriptSetCalculationResult((int)base);
}





// FUN_0030E140
void datCalcFormulaTerm21Easy(void)
{
    datScriptIsSourcePc();
    datScriptSetCalculationResult(datScriptEvalTerm(DATSCRIPT_TERM_SKILL_RAW_COLUMN, 0));
}





/* Formula 7 (chance of a successful escape) of the Easy difficulty table.
 * Chance of a successful escape. */
// FUN_0030e180
void datCalcFormulaEscapeChanceEasy(void)
{
  float ratio;
  float numerator;
  float value;
  float denominator;
  
  value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_AGILITY);
  denominator = 60.0f;
  numerator = denominator + value;
  value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_AGILITY);
  denominator = 60.0f;
  denominator = denominator + value;
  ratio = numerator / denominator;
  value = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_LUCK);
  denominator = 30.0f;
  numerator = denominator + value;
  value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_LUCK);
  denominator = 30.0f;
  denominator = denominator + value;
  denominator = numerator / denominator;
  value = ratio * denominator;
  numerator = value * 85.0f;
  denominator = (float)datScriptEvalTerm(DATSCRIPT_TERM_ESCAPE_ATTEMPTS,0);
  denominator = denominator * 5.0f + numerator;
  datScriptSetCalculationResult((int)(denominator));
  return;
}





// FUN_0030E280
void datCalcFormulaCharmRecoveryEasy(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030E360
void datCalcFormulaDistressRecoveryEasy(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030E440
void datCalcFormulaDizzyRecoveryEasy(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030E520
void datCalcFormulaFearRecoveryEasy(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 40.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030E600
void datCalcFormulaRageRecoveryEasy(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 30.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030e6e0
void datCalcFormulaFreezeRecoveryEasy(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}

// FUN_0030e720
void datCalcFormulaShockRecoveryEasy(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}





// FUN_0030e760
void datCalcFormulaAllOutDamageEasy(void)
{
  float value;
  float product;

  value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
  value += (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
  value = (((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) - 30.0f) * 30.0f) /
          (value * 5.0f);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
  value = sqrtf(value) * 10.0f;
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
  product = value * (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
  value = 2.0f * product;
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_ROUND_UP_COUNT_PLUS_1, 0);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE_BATTLE, 0);
  datScriptSetCalculationResult((int)(value * gFloat0p8));
}





/* Formula 16 (chance of inflicting a bad status) of the Easy difficulty table.
 * Chance of inflicting a bad status. */
// FUN_0030e8a0
void datCalcFormulaAilmentRateEasy(void)
{
  s32 active;
  float termA;
  float termB;
  float numer;
  float halfScale;

  active = datScriptIsSourcePc();
  if (active != 0) {
    termA = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_STATUS_RATE, 0);
    termB = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    termA = termA * termB;
    numer = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK);
    termA = termA * (numer + 100.0f);
    numer = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_LUCK);
    numer = termA / (numer + 100.0f);
  } else {
    termA = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_STATUS_RATE, 0);
    termB = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    termA = termA * termB;
    numer = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK);
    termA = termA * (numer + 100.0f);
    numer = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_LUCK);
    numer = termA / (numer + 100.0f);
    halfScale = 0.5f;
    termB = halfScale * numer;
    numer = termB;
  }
  datScriptSetCalculationResult((int)numer);
}

// FUN_0030e9f0
void datCalcFormulaNoOpHard(void)
{
}





/* Formula 1 (physical damage (also used for physical healing)) of the Hard difficulty table.
 * Physical damage (also used for physical healing). */
// FUN_0030ea00
void datCalcFormulaPhysicalDamageHard(void)
{
  float value;
  float product;

  if (datScriptIsWeaponSkill() != 0) {
    if (datScriptIsSourcePc() != 0) {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) + (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
      value = (((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) - 30.0f) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    } else {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      product = value * (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
      value = 1.35f * product;
    }
  } else {
    if (datScriptIsSourcePc() != 0) {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) + (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    } else {
      value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
      value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
      value *= 1.35f;
      value -= 10.0f;
      value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
    }
  }
  datScriptSetCalculationResult((int)value);
}





/* Formula 2 (magic damage) of the Hard difficulty table.
 * Magic damage. */
// FUN_0030ee10
void datCalcFormulaMagicDamageHard(void)
{
  float value;
  float result;
  float factor;

  if (datScriptIsSourcePc() != 0) {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
    value += (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
    value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
    value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_MAGIC) / 5.0f;
    result = sqrtf(value) * 10.0f;
    result *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
    factor = (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    factor = result * factor + (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER10_POWER, 0);
  } else {
    value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_DEFENSE, 0) / 2.0f;
    value = gFloat0p8 *
            ((float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE) * 2.0f + value / 2.0f);
    value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) * 30.0f) / (value * 5.0f);
    value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_MAGIC) / 5.0f;
    result = sqrtf(value) * 10.0f;
    factor = (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
    factor = result * factor + (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER10_POWER, 0);
    factor *= 1.35f;
    factor -= 10.0f;
    factor *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
  }
  datScriptSetCalculationResult((int)factor);
}





/* Formula 3 (magic healing) of the Hard difficulty table.
 * Magic healing. */
// FUN_0030f070
void datCalcFormulaHealingHard(void)

{
  s32 hasBonus;
  float extra;
  float total;
  float scaled;
  
  hasBonus = datScriptIsSourcePc();
  if (hasBonus != 0) {
    total = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER,0);
    extra = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER5_POWER,0);
    total = total + extra;
  }
  else {
    scaled = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT1_TIER5_POWER,0);
    total = 0.6f * scaled + (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER,0);
  }
  datScriptSetCalculationResult((int)total);
  return;
}





/* Formula 4 (hit rate (accuracy)) of the Hard difficulty table.
 * Hit rate (accuracy). */
// FUN_0030f120
void datCalcFormulaHitRateHard(void)
{
  s32 active;
  float termA;
  float base;
  float statVal;
  float ratioA;
  float denom;
  float result;

  active = datScriptIsSourcePc();
  if (active != 0) {
    termA = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY);
    base = 200.0f;
    ratioA = base + termA;
    termA = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_AGILITY);
    base = 200.0f;
    base = base + termA;
    ratioA = ratioA / base;
    statVal = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_HIT_RATE, 0);
    base = ratioA * statVal;
    statVal = base;
    result = statVal;
  } else {
    termA = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY);
    base = 200.0f;
    ratioA = base + termA;
    termA = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_AGILITY);
    base = 200.0f;
    base = base + termA;
    termA = ratioA / base;
    statVal = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_AGILITY);
    base = 200.0f;
    ratioA = base + statVal;
    base = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_EVASION, 0);
    base = base / 2.0f;
    statVal = 200.0f;
    denom = statVal + base;
    base = denom;
    ratioA = ratioA / base;
    statVal = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_HIT_RATE, 0);
    base = termA * ratioA;
    result = base * statVal;
  }
  datScriptSetCalculationResult((int)result);
}





/* Formula 5 (critical rate) of the Hard difficulty table.
 * Critical rate. */
// FUN_0030f290
void datCalcFormulaCriticalRateHard(void)
{
  s32 hasBonus;
  float ratio;
  float divisor;
  float product;
  float result;
  
  hasBonus = datScriptIsSourcePc();
  if (hasBonus != 0) {
    ratio = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_LUCK) + 50.0f;
    divisor = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_LUCK) + 50.0f;
    ratio = ratio / divisor;
    product = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_CRIT_RATE,0);
    product = product * ratio;
    result = product;
  }
  else {
    ratio = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_LUCK) + 50.0f;
    divisor = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_LUCK) + 50.0f;
    ratio = ratio / divisor;
    product = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_CRIT_RATE,0);
    product = product * ratio;
    result = gFloat0p8 * product;
  }
  datScriptSetCalculationResult((int)result);
  return;
}





// FUN_0030F3A0
void datCalcFormulaTerm21Hard(void)
{
    datScriptIsSourcePc();
    datScriptSetCalculationResult(datScriptEvalTerm(DATSCRIPT_TERM_SKILL_RAW_COLUMN, 0));
}





// FUN_0030f3e0
void datCalcFormulaEscapeChanceHard(void)

{
  float ratio;
  float denominator;
  float numerator;
  
  numerator = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_AGILITY) + 150.0f;
  denominator = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_AGILITY) + 150.0f;
  ratio = numerator / denominator;
  numerator = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT,PERSONA_STAT_LUCK) + 150.0f;
  denominator = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT,PERSONA_STAT_LUCK) + 150.0f;
  numerator = numerator / denominator;
  denominator = ratio * numerator * 30.0f;
  numerator = (float)datScriptEvalTerm(DATSCRIPT_TERM_ESCAPE_ATTEMPTS,0);
  datScriptSetCalculationResult((int)(numerator * 5.0f + denominator));
  return;
}





// FUN_0030F4E0
void datCalcFormulaCharmRecoveryHard(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030F5C0
void datCalcFormulaDistressRecoveryHard(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030F6A0
void datCalcFormulaDizzyRecoveryHard(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 50.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030F780
void datCalcFormulaFearRecoveryHard(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 40.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030F860
void datCalcFormulaRageRecoveryHard(void)
{
    f32 result;

    result = 3.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_LEVEL, 0) - 1.0f) + 2.0f;
    result *= datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    if (result > 0.0f) {
        result = 30.0f * (datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030f940
void datCalcFormulaFreezeRecoveryHard(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}

// FUN_0030f980
void datCalcFormulaShockRecoveryHard(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}





// FUN_0030f9c0
void datCalcFormulaAllOutDamageHard(void)
{
  float value;

  value = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
  value += (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_ENDURANCE);
  value = ((float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_POWER, 0) - 30.0f) * 30.0f /
          (value * 5.0f);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_STRENGTH) / 5.0f;
  value = sqrtf(value) * 10.0f;
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_SKILL_ELEMENT_AFFINITY, 0);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE, 0);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_ROUND_UP_COUNT_PLUS_1, 0);
  value *= (float)datScriptEvalTerm(DATSCRIPT_TERM_LEVEL_DIFF_SCALE_BATTLE, 0);
  datScriptSetCalculationResult((int)(value * gFloat0p8));
}





/* Formula 16 (chance of inflicting a bad status) of the Hard difficulty table.
 * Chance of inflicting a bad status. */
// FUN_0030faf0
void datCalcFormulaAilmentRateHard(void)
{
  s32 active;
  float termA;
  float termB;
  float numer;
  float bonusScale;

  active = datScriptIsSourcePc();
  if (active != 0) {
    termA = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_STATUS_RATE, 0);
    termB = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    termA = termA * termB;
    numer = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK);
    termA = termA * (numer + 100.0f);
    numer = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_LUCK);
    numer = termA / (numer + 100.0f);
  } else {
    termA = (float)datScriptEvalTerm(DATSCRIPT_TERM_SKILL_STATUS_RATE, 0);
    termB = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_ELEMENT_RATE, 0);
    termA = termA * termB;
    numer = (float)datScriptEvalTerm(DATSCRIPT_TERM_SOURCE_STAT, PERSONA_STAT_LUCK);
    termA = termA * (numer + 100.0f);
    numer = (float)datScriptEvalTerm(DATSCRIPT_TERM_TARGET_STAT, PERSONA_STAT_LUCK);
    numer = termA / (numer + 100.0f);
    bonusScale = 1.5f;
    termB = bonusScale * numer;
    numer = termB;
  }
  datScriptSetCalculationResult((int)numer);
}















 

// Recovered sibling: datScriptEvalTerm's Ghidra window ran to 0x00311190, but its own
// `jr $ra` is at 0x0031116c followed by four padding nops. A separate 16-byte
// function begins at 0x00311180 (addiu $v0, $zero, 1 / jr $ra / nop / nop) and is
// reached only through a raw pointer stored at ELF file offset 0x6b94b8, never by
// a direct jal, which is why Ghidra never split it out.




#pragma opt_lifetimes reset
