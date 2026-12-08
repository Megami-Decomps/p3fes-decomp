#include "Main/Battle/Data/datCalc.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Battle/btlSkillData.h"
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

extern f32 sqrtf(f32);
extern void* func_00170e90(s16 itemId);
/* W419 scenario prototype probe: datGetScenarioMode(void) changed FUN_00306e80
 * nd2428/object4584 to nd2780/object4584; retained old-style declaration. */
extern void datScriptSetCalculationResult(s32 value);
s32 FUN_00300750(u16 pcId, u16 effect);
u8 FUN_00300b60(DatUnit* unit, u32 statId);
s8 FUN_00300f60(DatUnit* unit, u8 index);
void FUN_00301030(DatUnit* unit, u8 index, s8 level);
void FUN_00301150(DatUnit* unit, u8 index, s8 level);
s8 FUN_00301230(DatUnit* unit, u8 buffIndex, s8 delta);
void FUN_00301540(DatUnit* unit, u32 buffIndex);
s8 FUN_00301750(DatUnit* unit, u32 buffIndex);
u32 FUN_00305970(u16 skillId, DatUnit* source, DatUnit* target);
u16 FUN_00308930(DatUnit* unit);
u16 datCalcGetSkillCardSkillId(u16 itemId);
void datCalcInitializeCharacter(u16 characterId);
extern f32 FUN_0030fdf0(u32 term, s32 parameter);
// 3 bytes. Rate of one buff-level step (-1, 0, +1) from the table at gDatBuffRateTable.
typedef struct DatCalcRateRow
{
    u8 rate[3];
} DatCalcRateRow;
extern DatCalcRateRow* gDatBuffRateTable;
extern void (*PTR_LAB_0069aa90[])(void);
extern void (*PTR_LAB_0069aae0[])(void);
extern void (*PTR_LAB_0069ab30[])(void);

extern u8 gp0xffff9d08[8];
extern u8* iGpffffb79c;


typedef struct DatCalcEquipmentEffect
{
    u8 unk_00[0x1c];
    u32 skillId;
    u8 unk_20[4];
} DatCalcEquipmentEffect;

u32 datCalc00308ba0(void);


static u32 sPrevPercentRand; // 007ce510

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
        rawBaseHp = func_0016cc00((s16)pcId);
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
        tableSp = (u16)func_0016ccb0((s16)baseSp);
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

/* Retail expands this into FUN_003068d0 (no caller before 0x3068d0 in this unit calls it); callee-scoped auto_inline. */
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

    count = (u16)datCalc00308ba0();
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
            accessoryEffect = func_00170e40((s16)equipmentId);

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
u32 func_00300700(DatUnit* unit, s16 skillId)
{
    s32 found;
    /* Retail's view in this function (config/retail_view_allowlist.txt): the u16 count is tested as the returned word, with the (u16) cast below as the only narrowing. */
    extern u32 func_00170760();

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        return 0;
    }
    found = (u16)func_00170760((s16)unit->id, skillId);
    return found > 0;
}

// FUN_00300750
s32 FUN_00300750(u16 pcId, u16 effect)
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
    target = effect & 0xffff;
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
s32 FUN_00300af0(u16 skillId)
{
    s32 index;
    BtlSkillData* skill;

    index = skillId;
    if (index >= 0x1D0) {
        return 0;
    }
    skill = gBtlSkillTable + index;
    if (skill->flags & 2) {
        return 0;
    }
    return (skill->flags2 & 1) != 0;
}





// FUN_00300b60
u8 FUN_00300b60(DatUnit* unit, u32 statId)
{
    u16 id;
    u8 value;
    u32 check;
    BtlEnemyData* table;
    /* Retail's view in this function (config/retail_view_allowlist.txt): statId goes to func_00173510 as the full word, with no andi 0xFFFF. */
    extern u8 func_00173510(u16 pcId, u32 statId);

    K_ASSERT((s32)(statId & 0xffff) >= 0 && (s32)(statId & 0xffff) < 5, 0x2e1);
    id = unit->id;
    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        K_ASSERT(id < 0x150, 0x2e8);
        table = gBtlEnemyDataTable;
        value = table[id].stats[(u16)statId];
    } else {
        check = id;
        K_ASSERT((s32)check < 0xb, 0x2eb);
        value = func_00173510(id, statId);
    }
    if ((s32)value <= 0) {
        value = 1;
    } else if (99 < value) {
        value = 99;
    }
    return value;
}





// FUN_00300c90
u8 FUN_00300c90(DatUnit* unit, u32 statId)
{
    u8 value;
    /* Retail's view in this function (config/retail_view_allowlist.txt): statId goes to func_001738d0 as the full word, with no andi 0xFFFF. */
    extern u8 func_001738d0(u16 pcId, u32 statId);

    K_ASSERT((s32)(statId & 0xffff) >= 0 && (s32)(statId & 0xffff) < 5, 0x304);
    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        value = FUN_00300b60(unit, statId);
    } else {
        K_ASSERT(unit->id < 11, 0x30b);
        value = func_001738d0(unit->id, statId);
    }
    if ((s32)value <= 0) {
        value = 1;
    } else if (99 < value) {
        value = 99;
    }
    return value;
}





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





// FUN_00300e90
u32 FUN_00300e90(DatUnit* unit, u16 skillId)
{
  char buffLevel;
  s16 weaponKind;
  u32 badStatus;
  
  /* At 00300EA4, a1 carries bpcInitEntry's skill ID through unchanged. */
  weaponKind = func_003082f0(NULL, skillId);
  badStatus = FUN_003080c0(weaponKind);
  if ((badStatus & ELEMENT_MASK_NO_DAMAGE) == 0) {
    if ((badStatus & (UNIT_BADSTATUS_DISTRESS | UNIT_BADSTATUS_DIZZY | UNIT_BADSTATUS_FEAR)) != 0) {
      buffLevel = FUN_00301750(unit, 0x11);
      if ('\0' < buffLevel) {
        return 1;
      }
    }
    else if ((badStatus & UNIT_BADSTATUS_ORGIA) == 0) {
      buffLevel = FUN_00301750(unit, 0x12);
      if ('\0' < buffLevel) {
        return 1;
      }
    }
  }
  return 0;
}




// FUN_00300f60
s8 FUN_00300f60(DatUnit* unit, u8 index)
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





// FUN_00301030
void FUN_00301030(DatUnit* unit, u8 index, s8 level)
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
void FUN_00301150(DatUnit* unit, u8 index, s8 level)
{
    u16 offset;
    u8 value;

    K_ASSERT(index < 0x15, 0x455);
    K_ASSERT(level >= 0, 0x456);
    offset = index >> 1;
    if (index & 1) {
        value = unit->secondaryLevels[offset];
        unit->secondaryLevels[offset] = (value & 0xf) | ((level & 0xf) << 4);
    } else {
        value = unit->secondaryLevels[offset];
        unit->secondaryLevels[offset] = (value & 0xf0) | (level & 0xf);
    }
}






/* Packed unit-state prefix shared by the buff and secondary-level helpers. */
// FUN_00301230
s8 FUN_00301230(DatUnit* unit, u8 buffIndex, s8 delta)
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
            unit->secondaryLevels[offset] &= 15;
        } else {
            unit->secondaryLevels[offset] &= 240;
        }
    } else {
        unit->buffFlags |= 1 << index;
    }
    return (s8)result;
}





// FUN_00301540
void FUN_00301540(DatUnit* unit, u32 buffIndex)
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
            unit->secondaryLevels[offset] = unit->secondaryLevels[offset] & 0xf;
        } else {
            unit->secondaryLevels[offset] = unit->secondaryLevels[offset] & 0xf0;
        }
    }
    unit->buffFlags = unit->buffFlags & ~(1 << index);
}

// FUN_00301690
void FUN_00301690(DatUnit* unit)
{
    u32 index;

    for (index = 0; index < 0x15; index = index + 1) {
        K_ASSERT((s32)(index & 0xff) < 0x15, 0x499);
        if ((s32)(index & 0xff) < 0x11) {
            FUN_00301030(unit, (u8)index, 0);
            FUN_00301150(unit, (u8)index, 0);
        }
        unit->buffFlags = unit->buffFlags & ~(1 << (index & 0xff));
    }
}





// FUN_00301750
s8 FUN_00301750(DatUnit* unit, u32 buffIndex)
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





/* Retail expands the buff level read into FUN_00301880 three times, with the packed-level read left as the call to FUN_00300f60. */
static inline s8 datCalcGetBuffLevelOrFlag(DatUnit* unit, u8 buffIndex)
{
    u8 result;
    s32 checked;

    checked = buffIndex & 0xff;
    K_ASSERT(checked < 0x15, 0x4b8);
    if (checked < 0x11)
    {
        return FUN_00300f60(unit, buffIndex);
    }
    result = (unit->buffFlags & 1 << checked) != 0;
    return result;
}

// FUN_00301880
f32 FUN_00301880(DatUnit* unit, u8 buffIndex, u16 skillId)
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
    case 0:
        rate = (&gDatBuffRateTable[enemy].rate[1])[level];
        result = (f32)rate / 100.0f;
        if (datCalcGetBuffLevelOrFlag(unit, 0x13) > 0)
        {
            result = result * 1.9f;
        }
        break;
    case 1:
        rate = (&gDatBuffRateTable[enemy].rate[1])[level];
        result = (f32)rate / 100.0f;
        if (datCalcGetBuffLevelOrFlag(unit, 0x14) > 0)
        {
            result = result * 1.9f;
        }
        break;
    case 2:
        rate = (&gDatBuffRateTable[enemy + 2].rate[1])[-level];
        result = (f32)rate / 100.0f;
        break;
    case 3:
        rate = (&gDatBuffRateTable[enemy].rate[1])[-level];
        result = (f32)rate / 100.0f;
        break;
    case 4:
        rate = (&gDatBuffRateTable[enemy + 2].rate[1])[level];
        result = (f32)rate / 100.0f;
        break;
    case 0x13:
        if (level > 0)
        {
            result = 1.9f;
        }
        break;
    case 0x14:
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





// FUN_00301ca0
u32 FUN_00301ca0(DatUnit* unit, u32 flags)
{
    s32 result;

    if (flags == 0)
    {
        result = false;
    }
    else if (flags & 1)
    {
        result = FUN_00300f60(unit, 0) > 0;
    }
    else if (flags & 2)
    {
        result = FUN_00300f60(unit, 0) < 0;
    }
    else if (flags & 4)
    {
        result = FUN_00300f60(unit, 1) > 0;
    }
    else if (flags & 8)
    {
        result = FUN_00300f60(unit, 1) < 0;
    }
    else if (flags & 0x10)
    {
        result = FUN_00300f60(unit, 2) > 0;
    }
    else if (flags & 0x20)
    {
        result = FUN_00300f60(unit, 2) < 0;
    }
    else if (flags & 0x40)
    {
        result = FUN_00300f60(unit, 3) > 0;
    }
    else if (flags & 0x80)
    {
        result = FUN_00300f60(unit, 3) < 0;
    }
    else if (flags & 0x100)
    {
        result = FUN_00300f60(unit, 4) > 0;
    }
    else if (flags & 0x200)
    {
        result = FUN_00300f60(unit, 4) < 0;
    }
    else if (flags & 0x400)
    {
        result = datCalcGetBuffLevelOrFlag(unit, 0x13) != 0;
    }
    else if (flags & 0x800)
    {
        result = datCalcGetBuffLevelOrFlag(unit, 0x14) != 0;
    }
    else if (flags & 0x4000)
    {
        result = FUN_00300f60(unit, 5) != 0;
    }
    else if (flags & 0x8000)
    {
        result = FUN_00300f60(unit, 6) != 0;
    }
    else if (flags & 0x10000)
    {
        result = datCalcGetBuffLevelOrFlag(unit, 0x11) != 0;
    }
    else if (flags & 0x20000)
    {
        result = datCalcGetBuffLevelOrFlag(unit, 0x12) != 0;
    }
    else if (flags & 0x40000)
    {
        result = FUN_00300f60(unit, 0xd) != 0;
    }
    else if (flags & 0x80000)
    {
        result = FUN_00300f60(unit, 0xe) != 0;
    }
    else if (flags & 0x100000)
    {
        result = FUN_00300f60(unit, 0xf) != 0;
    }
    else if (flags & 0x200000)
    {
        result = FUN_00300f60(unit, 0x10) != 0;
    }
    else if (flags & 0x400000)
    {
        result = FUN_00300f60(unit, 7) != 0;
    }
    else if (flags & 0x800000)
    {
        result = FUN_00300f60(unit, 8) != 0;
    }
    else if (flags & 0x1000000)
    {
        result = FUN_00300f60(unit, 9) != 0;
    }
    else if (flags & 0x2000000)
    {
        result = FUN_00300f60(unit, 10) != 0;
    }
    else if (flags & 0x4000000)
    {
        result = FUN_00300f60(unit, 0xb) != 0;
    }
    else if (flags & 0x1000)
    {
        if (FUN_00300f60(unit, 0) > 0 ||
            FUN_00300f60(unit, 1) > 0 ||
            FUN_00300f60(unit, 2) > 0 ||
            FUN_00300f60(unit, 3) > 0 ||
            FUN_00300f60(unit, 4) > 0)
        {
            result = false;
        }
        else
        {
            result = true;
        }
    }
    else if (flags & 0x2000)
    {
        if (FUN_00300f60(unit, 0) < 0 ||
            FUN_00300f60(unit, 1) < 0 ||
            FUN_00300f60(unit, 2) < 0 ||
            FUN_00300f60(unit, 3) < 0 ||
            FUN_00300f60(unit, 4) < 0 ||
            FUN_00300f60(unit, 0xd) > 0 ||
            FUN_00300f60(unit, 0xe) > 0 ||
            FUN_00300f60(unit, 0xf) > 0 ||
            FUN_00300f60(unit, 0x10) > 0)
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





// FUN_00302380
void FUN_00302380(DatUnit* unit, u32 mask, s8 delta)
{
    if (mask == 0)
    {
        return;
    }
    if ((mask & 0x1) != 0)
    {
        FUN_00301230(unit, 0x0, delta);
    }
    if ((mask & 0x2) != 0)
    {
        FUN_00301230(unit, 0x0, -delta);
    }
    if ((mask & 0x4) != 0)
    {
        FUN_00301230(unit, 0x1, delta);
    }
    if ((mask & 0x8) != 0)
    {
        FUN_00301230(unit, 0x1, -delta);
    }
    if ((mask & 0x10) != 0)
    {
        FUN_00301230(unit, 0x2, delta);
    }
    if ((mask & 0x20) != 0)
    {
        FUN_00301230(unit, 0x2, -delta);
    }
    if ((mask & 0x40) != 0)
    {
        FUN_00301230(unit, 0x3, delta);
    }
    if ((mask & 0x80) != 0)
    {
        FUN_00301230(unit, 0x3, -delta);
    }
    if ((mask & 0x100) != 0)
    {
        FUN_00301230(unit, 0x4, delta);
    }
    if ((mask & 0x200) != 0)
    {
        FUN_00301230(unit, 0x4, -delta);
    }
    if ((mask & 0x400) != 0)
    {
        FUN_00301230(unit, 0x13, delta);
    }
    if ((mask & 0x800) != 0)
    {
        FUN_00301230(unit, 0x14, delta);
    }
    if ((mask & 0x1000) != 0)
    {
        if (FUN_00300f60(unit, 0x0) > 0)
        {
            FUN_00301030(unit, 0x0, 0);
            FUN_00301150(unit, 0x0, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x0);
        }
        if (FUN_00300f60(unit, 0x1) > 0)
        {
            FUN_00301030(unit, 0x1, 0);
            FUN_00301150(unit, 0x1, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x1);
        }
        if (FUN_00300f60(unit, 0x2) > 0)
        {
            FUN_00301030(unit, 0x2, 0);
            FUN_00301150(unit, 0x2, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x2);
        }
        if (FUN_00300f60(unit, 0x3) > 0)
        {
            FUN_00301030(unit, 0x3, 0);
            FUN_00301150(unit, 0x3, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x3);
        }
        if (FUN_00300f60(unit, 0x4) > 0)
        {
            FUN_00301030(unit, 0x4, 0);
            FUN_00301150(unit, 0x4, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x4);
        }
    }
    if ((mask & 0x2000) != 0)
    {
        if (FUN_00300f60(unit, 0x0) < 0)
        {
            FUN_00301030(unit, 0x0, 0);
            FUN_00301150(unit, 0x0, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x0);
        }
        if (FUN_00300f60(unit, 0x1) < 0)
        {
            FUN_00301030(unit, 0x1, 0);
            FUN_00301150(unit, 0x1, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x1);
        }
        if (FUN_00300f60(unit, 0x2) < 0)
        {
            FUN_00301030(unit, 0x2, 0);
            FUN_00301150(unit, 0x2, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x2);
        }
        if (FUN_00300f60(unit, 0x3) < 0)
        {
            FUN_00301030(unit, 0x3, 0);
            FUN_00301150(unit, 0x3, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x3);
        }
        if (FUN_00300f60(unit, 0x4) < 0)
        {
            FUN_00301030(unit, 0x4, 0);
            FUN_00301150(unit, 0x4, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x4);
        }
        if (FUN_00300f60(unit, 0xd) > 0)
        {
            FUN_00301030(unit, 0xd, 0);
            FUN_00301150(unit, 0xd, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0xd);
        }
        if (FUN_00300f60(unit, 0xe) > 0)
        {
            FUN_00301030(unit, 0xe, 0);
            FUN_00301150(unit, 0xe, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0xe);
        }
        if (FUN_00300f60(unit, 0xf) > 0)
        {
            FUN_00301030(unit, 0xf, 0);
            FUN_00301150(unit, 0xf, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0xf);
        }
        if (FUN_00300f60(unit, 0x10) > 0)
        {
            FUN_00301030(unit, 0x10, 0);
            FUN_00301150(unit, 0x10, 0);
            unit->buffFlags = unit->buffFlags & ~(1 << 0x10);
        }
    }
    if ((mask & 0x4000) != 0)
    {
        FUN_00301230(unit, 0x5, delta);
    }
    if ((mask & 0x8000) != 0)
    {
        FUN_00301230(unit, 0x6, delta);
    }
    if ((mask & 0x10000) != 0)
    {
        FUN_00301230(unit, 0x11, delta);
    }
    if ((mask & 0x20000) != 0)
    {
        FUN_00301230(unit, 0x12, delta);
    }
    if ((mask & 0x40000) != 0)
    {
        FUN_00301230(unit, 0xd, delta);
    }
    if ((mask & 0x80000) != 0)
    {
        FUN_00301230(unit, 0xe, delta);
    }
    if ((mask & 0x100000) != 0)
    {
        FUN_00301230(unit, 0xf, delta);
    }
    if ((mask & 0x200000) != 0)
    {
        FUN_00301230(unit, 0x10, delta);
    }
    if ((mask & 0x400000) != 0)
    {
        FUN_00301230(unit, 0x7, delta);
    }
    if ((mask & 0x800000) != 0)
    {
        FUN_00301230(unit, 0x8, delta);
    }
    if ((mask & 0x1000000) != 0)
    {
        FUN_00301230(unit, 0x9, delta);
    }
    if ((mask & 0x2000000) != 0)
    {
        FUN_00301230(unit, 0xa, delta);
    }
    if ((mask & 0x4000000) != 0)
    {
        FUN_00301230(unit, 0xb, delta);
    }
}





// FUN_00302c50
void FUN_00302c50(DatUnit* unit)
{
    u32 index;
    u32 mask;

    mask = unit->buffClearFlags;
    if (mask != 0) {
        for (index = 0; index < 0x15; index++) {
            if ((mask & (1 << index)) != 0) {
                K_ASSERT((s32)(index & 0xff) < 0x15, 0x499);
                if ((s32)(index & 0xff) < 0x11) {
                    FUN_00301030(unit, (u8)index, 0);
                    FUN_00301150(unit, (u8)index, 0);
                }
                unit->buffFlags &= ~(1 << (index & 0xff));
            }
        }
        unit->buffClearFlags = 0;
    }
}





/* Read a signed secondary level from the indexed packed nibble. */
static inline s8 datCalcGetSecondaryLevel(DatUnit *unit, u8 index)
{
    /* Getters/setters accept 24 indices, so indices 16..23 reach past secondaryLevels into the next state field. */
    u16 offset;
    u8* packed;
    /* Retail converts to a signed byte where the two branches merge. */
    s32 level;
    if ((s32)index >= 0x15)
        K_Assert("datCalc.c", 0x421);
    offset = index >> 1;
    if (index & 1)
    {
        packed = &unit->secondaryLevels[offset];
        level = (s8)(*packed >> 4);
    }
    else
    {
        packed = &unit->secondaryLevels[offset];
        level = (s8)(*packed & 15);
    }
    return (s8)level;
}

/* Update the indexed secondary-level nibble while retaining its neighbor. */
static inline void datCalcSetSecondaryLevel(DatUnit *unit, u8 index, s8 level)
{
    u16 offset;
    u8 value;

    if ((s32)index >= 0x15)
        K_Assert("datCalc.c", 0x455);
    if (level < 0)
        K_Assert("datCalc.c", 0x456);
    offset = index >> 1;
    if (index & 1) {
        value = unit->secondaryLevels[offset];
        unit->secondaryLevels[offset] = (value & 0xf) | ((level & 0xf) << 4);
    } else {
        value = unit->secondaryLevels[offset];
        unit->secondaryLevels[offset] = (value & 0xf0) | (level & 0xf);
    }
}
// FUN_00302D40
void FUN_00302d40(u32 unit)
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
      active = FUN_00300f60((DatUnit*)unit, index % 256U);
    else {
      u8 result = (((DatUnit*)unit)->buffFlags & (1U << checked)) != 0;
      active = result;
    }
    level = datCalcGetSecondaryLevel((DatUnit *)unit, index);
    if (active != 0 && level < 15)
      datCalcSetSecondaryLevel((DatUnit *)unit, index, level + 1);
  }
}





// FUN_00302f50
s8 FUN_00302f50(DatUnit* unit)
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
            active = FUN_00300f60(unit, index % 256U);
        else {
            u8 result = (unit->buffFlags & (1U << checked)) != 0;
            active = result;
        }
        level = datCalcGetSecondaryLevel(unit, index);
        if (active != 0 && index != 0xb) {
            switch (index) {
            case 8:
                if (level > 0) {
                    return (s8)index;
                }
                break;
            case 9:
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
extern u16* iGpffffb7a4;
extern u16* iGpffffb7a8;
extern s32 FUN_00300750(u16 pcId, u16 effect);

/* Equipment effect test with the enemy short-circuit, expanded in place by several functions of this unit. */
static inline s32 datCalcUnitHasEquipmentEffect(DatUnit* unit, u16 effect)
{
    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        return 0;
    }
    return FUN_00300750(unit->id, effect);
}

/* Equipment effect count with the enemy short-circuit, expanded in place by FUN_00303130. */
static inline u16 datCalcUnitCountEquipmentWithEffect(DatUnit* unit, u16 effect)
{
    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        return 0;
    }
    return datCalcCountEquipmentWithEffectById(unit->id, effect);
}

/* Physical condition of a party member (0 for enemies), expanded in place by FUN_00303130. */
static inline u16 datCalcUnitPhysicalCondition(DatUnit* unit)
{
    if (unit->flags & UNIT_FLAG_ENEMY)
    {
        return 0;
    }
    return datGetPhysicalCondition((s16)unit->id);
}

/* measured: FUN_00303130 materialises the flag test as a 0/1 value before branching (sltu, xori); a plain
   `datGetFlag() == 0` branches on the raw result. Same idiom as bpe_main.c firstMessage. */
static inline u32 datCalcFlagClear(s32 flag)
{
    return !(datGetFlag(flag) != 0);
}

/* measured: FUN_00303130 adds the bonus after the percentage term (addu operand order); written inline the
   compiler puts the sign-extended bonus first (nd 11 -> 5). */
static inline s32 datCalcAddBonus(s32 value, s32 bonus)
{
    return value + bonus;
}

// FUN_00303130
s32 FUN_00303130(u16 skillId, DatUnit* source, DatUnit* target, u16 hitCount, u16 outcome, u16 hitKind, s32 options, u8 channel)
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
        switch (gBtlSkillTable[skillId].unk_02)
        {
        case BTL_SKILL_DAMAGE_PHYSICAL:
            healing = FUN_0030fc40(1, source, target, skillId, channel);
            break;
        case BTL_SKILL_DAMAGE_MAGIC:
            healing = FUN_0030fc40(3, source, target, skillId, channel);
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
        switch (gBtlSkillTable[skillId].unk_02)
        {
        case BTL_SKILL_DAMAGE_PHYSICAL:
            damage = FUN_0030fc40(1, source, target, skillId, channel);
            break;
        case BTL_SKILL_DAMAGE_MAGIC:
            damage = FUN_0030fc40(2, source, target, skillId, channel);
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
        damage = datCalcAddBonus(FUN_0030fc40(15, source, target, skillId, channel), bonus);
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
    if (fixed == 0 && damage > 0 && !(options & 1))
    {
        rawElement = func_003082f0(source, skillId);
        switch (gBtlSkillTable[skillId].unk_02)
        {
        case BTL_SKILL_DAMAGE_PHYSICAL:
            attack = FUN_00301880(source, 0, skillId);
            defense = FUN_00301880(target, 3, skillId);
            source->buffClearFlags |= 0x80000;
            break;
        case BTL_SKILL_DAMAGE_MAGIC:
            attack = FUN_00301880(source, 1, skillId);
            defense = FUN_00301880(target, 3, skillId);
            source->buffClearFlags |= 0x100000;
            break;
        default:
            K_Assert(__FILE__, 0x7a8);
            break;
        }
        element = (s16)rawElement;
        switch (element)
        {
        case 3:
            if (datCalcHasSkill(source, SKILL_FIRE_BOOST) || (datCalcUnitCountEquipmentWithEffect(source, EQUIP_EFFECT_FIRE_BOOST) & 0xffff))
            {
                passive *= 1.25f;
            }
            if (datCalcHasSkill(source, SKILL_FIRE_AMP))
            {
                passive *= 1.5f;
            }
            break;
        case 4:
            if (datCalcHasSkill(source, SKILL_ICE_BOOST) || (datCalcUnitCountEquipmentWithEffect(source, EQUIP_EFFECT_ICE_BOOST) & 0xffff))
            {
                passive *= 1.25f;
            }
            if (datCalcHasSkill(source, SKILL_ICE_AMP))
            {
                passive *= 1.5f;
            }
            break;
        case 5:
            if (datCalcHasSkill(source, SKILL_ELEC_BOOST) || (datCalcUnitCountEquipmentWithEffect(source, EQUIP_EFFECT_ELEC_BOOST) & 0xffff))
            {
                passive *= 1.25f;
            }
            if (datCalcHasSkill(source, SKILL_ELEC_AMP))
            {
                passive *= 1.5f;
            }
            break;
        case 6:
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
            source->passiveTrigger = 0x121f;
            passive *= 2.0f;
        }
        if (FUN_003088b0(skillId) && !(source->flags & 4))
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
        if (!FUN_003088b0(skillId))
        {
            switch (gBtlSkillTable[skillId].unk_02)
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
        if (hitKind == BTL_HIT_KIND_CRITICAL)
        {
            if (!(source->flags & 4))
            {
                datGetFlag(0x1319);
                attack *= 1.8f;
            }
            else
            {
                attack *= datCalcFlagClear(0x1319) ? 1.8f : 2.2f;
            }
        }
        if (hitKind == BTL_HIT_KIND_DOUBLE_STRIKE)
        {
            datGetFlag(0x1319);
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
            status *= datCalcFlagClear(0x1319) ? 1.2f : 1.5f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_OVERHEAT))
        {
            status *= 3.0f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
        {
            status *= datCalcFlagClear(0x1319) ? 1.2f : 1.4f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_ORGIA))
        {
            datGetScenarioMode();
            status *= 0.5f;
        }
        if (source->flags & 4)
        {
            K_ASSERT(source->id < 0x150, 0x853);
            if (gBtlEnemyDataTable[source->id].flags & 0x20)
            {
                attack *= 0.75f;
            }
        }
        if (datCalcUnitPhysicalCondition(source) == 3)
        {
            status *= datCalcFlagClear(0x1319) ? 0.8f : 0.7f;
        }
        else if (datCalcUnitPhysicalCondition(source) == 5)
        {
            status *= datCalcFlagClear(0x1319) ? 0.8f : 0.5f;
        }
        if (datCalcUnitPhysicalCondition(target) == 3)
        {
            status *= datCalcFlagClear(0x1319) ? 1.5f : 1.8f;
        }
        else if (datCalcUnitPhysicalCondition(target) == 5)
        {
            status *= datCalcFlagClear(0x1319) ? 1.5f : 2.0f;
        }
        switch (gBtlSkillTable[skillId].unk_24)
        {
        case 2:
        {
            u16 phase;

            phase = clndGetCurrentMoonPhase() & 0xff;
            K_ASSERT(phase < 0x1e, 0x86e);
            attack *= (f32)iGpffffb7a4[phase] / 100.0f;
            break;
        }
        case 3:
        {
            u16 phase;

            phase = clndGetCurrentMoonPhase() & 0xff;
            K_ASSERT(phase < 0x1e, 0x873);
            attack *= (f32)iGpffffb7a8[phase] / 100.0f;
            break;
        }
        case 4:
        {
            u16 condition;

            condition = datCalcUnitPhysicalCondition(source);
            if (condition == 1)
            {
                attack *= 1.5f;
            }
            else if (condition == 2)
            {
                attack *= 2.0f;
            }
            break;
        }
        case 5:
        {
            u16 condition;

            condition = datCalcUnitPhysicalCondition(source);
            if (condition == 3)
            {
                attack *= 1.5f;
            }
            else if (condition == 4)
            {
                attack *= 1.875f;
            }
            else if (condition == 5)
            {
                attack *= 2.2f;
            }
            break;
        }
        case 7:
            if (datCalcChkBadStatus(target, UNIT_BADSTATUS_CHARM))
            {
                attack *= 2.0f;
            }
            break;
        case 8:
            if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
            {
                attack *= 2.0f;
            }
            break;
        }
        if (FUN_003088b0(skillId) && (target->flags & 4) && !(source->flags & 4))
        {
            K_ASSERT(target->id < 0x150, 0x89b);
            switch (gBtlEnemyDataTable[target->id].unk_02)
            {
            case 2:
                if (datCalcUnitHasEquipmentEffect(source, 0x24))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x90))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x91))
                {
                    attack *= 1.75f;
                }
                break;
            case 3:
                if (datCalcUnitHasEquipmentEffect(source, 0x25))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x92))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x93))
                {
                    attack *= 1.75f;
                }
                break;
            case 4:
                if (datCalcUnitHasEquipmentEffect(source, 0x26))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x94))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x95))
                {
                    attack *= 1.75f;
                }
                break;
            case 5:
                if (datCalcUnitHasEquipmentEffect(source, 0x27))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x96))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x97))
                {
                    attack *= 1.75f;
                }
                break;
            case 6:
                if (datCalcUnitHasEquipmentEffect(source, 0x28))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x98))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x99))
                {
                    attack *= 1.75f;
                }
                break;
            case 7:
                if (datCalcUnitHasEquipmentEffect(source, 0x29))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x9a))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x9b))
                {
                    attack *= 1.75f;
                }
                break;
            case 8:
                if (datCalcUnitHasEquipmentEffect(source, 0x2a))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x9c))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x9d))
                {
                    attack *= 1.75f;
                }
                break;
            case 9:
                if (datCalcUnitHasEquipmentEffect(source, 0x2b))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x9e))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0x9f))
                {
                    attack *= 1.75f;
                }
                break;
            case 10:
                if (datCalcUnitHasEquipmentEffect(source, 0x2c))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa0))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa1))
                {
                    attack *= 1.75f;
                }
                break;
            case 11:
                if (datCalcUnitHasEquipmentEffect(source, 0x2d))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa2))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa3))
                {
                    attack *= 1.75f;
                }
                break;
            case 12:
                if (datCalcUnitHasEquipmentEffect(source, 0x2e))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa4))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa5))
                {
                    attack *= 1.75f;
                }
                break;
            case 13:
                if (datCalcUnitHasEquipmentEffect(source, 0x2f))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa6))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa7))
                {
                    attack *= 1.75f;
                }
                break;
            case 14:
                if (datCalcUnitHasEquipmentEffect(source, 0x30))
                {
                    attack *= 1.25f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa8))
                {
                    attack *= 1.5f;
                }
                if (datCalcUnitHasEquipmentEffect(source, 0xa9))
                {
                    attack *= 1.75f;
                }
                break;
            }
        }
        if (!(target->flags & 4))
        {
            switch (element)
            {
            case 0:
            case 1:
            case 2:
                if (datCalcUnitHasEquipmentEffect(target, 0x52))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x53))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x54))
                {
                    attack *= 0.7f;
                }
                break;
            }
            switch (element)
            {
            case 3:
            case 4:
            case 5:
            case 6:
                if (datCalcUnitHasEquipmentEffect(target, 0x61))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x62))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x63))
                {
                    attack *= 0.7f;
                }
                break;
            }
            switch (element)
            {
            case 0:
                if (datCalcUnitHasEquipmentEffect(target, 0x4c))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x4d))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x4e))
                {
                    attack *= 0.7f;
                }
                break;
            case 1:
                if (datCalcUnitHasEquipmentEffect(target, 0x49))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x4a))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x4b))
                {
                    attack *= 0.7f;
                }
                break;
            case 2:
                if (datCalcUnitHasEquipmentEffect(target, 0x4f))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x50))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x51))
                {
                    attack *= 0.7f;
                }
                break;
            case 3:
                if (datCalcUnitHasEquipmentEffect(target, 0x55))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x56))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x57))
                {
                    attack *= 0.7f;
                }
                break;
            case 4:
                if (datCalcUnitHasEquipmentEffect(target, 0x58))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x59))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x5a))
                {
                    attack *= 0.7f;
                }
                break;
            case 5:
                if (datCalcUnitHasEquipmentEffect(target, 0x5e))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x5f))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x60))
                {
                    attack *= 0.7f;
                }
                break;
            case 6:
                if (datCalcUnitHasEquipmentEffect(target, 0x5b))
                {
                    attack *= 0.9f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x5c))
                {
                    attack *= 0.8f;
                }
                if (datCalcUnitHasEquipmentEffect(target, 0x5d))
                {
                    attack *= 0.7f;
                }
                break;
            }
        }
        work = (s32)(passive * (status * (defense * ((f32)damage * attack))));
        if (hitKind == BTL_HIT_KIND_REPEL)
        {
            damage = 500;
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
    if (fixed == 0 && healing > 0 && !(options & 1))
    {
        if (datCalcUnitPhysicalCondition(target) == 5)
        {
            datGetFlag(0x1319);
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
/* measured: FUN_00305970 with opt_loop_invariants on: the constant 1 of `1 << index` is loaded before the
 * status-choice loop (20 edits without it). The skill record is written out at each use: the type compared twice in
 * one condition is what gives retail's `(table + 0x18) + offset` address at 00305a94. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00305970
u32 FUN_00305970(u16 skillId, DatUnit* source, DatUnit* target)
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
        switch (gBtlSkillTable[skillId].unk_24)
        {
        case 1:
            if (datCalcChkBadStatus(target, UNIT_BADSTATUS_FEAR))
            {
                return statuses;
            }
            break;
        }
        element = FUN_00308120(skillId, statuses);
        resistance = FUN_00306e80(target, element);
        switch ((s16)element)
        {
        case 4:
            if (datCalcHasSkill(target, SKILL_NULL_FREEZE))
            {
                resistance |= 0x1000000;
            }
            break;
        case 5:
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
            if (target->flags & 0x10)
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
            if (datCalcUnitPhysicalCondition(target) == 5 || datCalcUnitPhysicalCondition(target) == 4)
            {
                multiplier *= datCalcFlagClear(0x1319) ? 2.0f : 2.5f;
            }
            if (FUN_00300f60(target, 7) > 0)
            {
                multiplier *= 1.5f;
            }
        }
        element = func_003082f0(source, skillId);
        switch (element)
        {
        case 10:
            if (datCalcHasSkill(source, SKILL_CHARM_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case 11:
            if (datCalcHasSkill(source, SKILL_POISON_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case 12:
            if (datCalcHasSkill(source, SKILL_DISTRESS_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case 13:
            if (datCalcHasSkill(source, SKILL_PANIC_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case 14:
            if (datCalcHasSkill(source, SKILL_FEAR_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case 15:
            if (datCalcHasSkill(source, SKILL_RAGE_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case 8:
            if (datCalcHasSkill(source, SKILL_HAMA_BOOST))
            {
                multiplier *= 1.25f;
            }
            break;
        case 9:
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
        rate = FUN_0030fc40(0x10, source, target, skillId, statuses);
        rate = (s32)(rate * multiplier);
        if (rate > 99)
        {
            rate = 99;
        }
        else if (rate < 0)
        {
            rate = 0;
        }
        roll = datCalcRand(100);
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





/* The call at 002d6ca8 (func_002d6620) passes the 32-bit option word as the sixth argument; the body never reads hitKind or options. */
// FUN_00306020
u32 FUN_00306020(u16 skillId, DatUnit* attackerUnit, DatUnit* targetUnit, u16 outcome, u16 hitKind, u32 options)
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
        if (FUN_003088b0(skillId) != 0 && (targetUnit->bad & UNIT_BADSTATUS_STATUS_MASK) == 0)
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
            case 0x31:
                return FUN_00305970(SKILL_CHARM_LOW, attackerUnit, targetUnit);
            case 0x32:
                return FUN_00305970(SKILL_CHARM_MED, attackerUnit, targetUnit);
            case 0x33:
                return FUN_00305970(SKILL_CHARM_HIGH, attackerUnit, targetUnit);
            case 0x34:
                return FUN_00305970(SKILL_DISTRESS_LOW, attackerUnit, targetUnit);
            case 0x35:
                return FUN_00305970(SKILL_DISTRESS_MED, attackerUnit, targetUnit);
            case 0x36:
                return FUN_00305970(SKILL_DISTRESS_HIGH, attackerUnit, targetUnit);
            case 0x37:
                return FUN_00305970(SKILL_PANIC_LOW, attackerUnit, targetUnit);
            case 0x38:
                return FUN_00305970(SKILL_PANIC_MED, attackerUnit, targetUnit);
            case 0x39:
                return FUN_00305970(SKILL_PANIC_HIGH, attackerUnit, targetUnit);
            case 0x3a:
                return FUN_00305970(SKILL_FEAR_LOW, attackerUnit, targetUnit);
            case 0x3b:
                return FUN_00305970(SKILL_FEAR_MED, attackerUnit, targetUnit);
            case 0x3c:
                return FUN_00305970(SKILL_FEAR_HIGH, attackerUnit, targetUnit);
            case 0x3d:
                return FUN_00305970(SKILL_RAGE_LOW, attackerUnit, targetUnit);
            case 0x3e:
                return FUN_00305970(SKILL_RAGE_MED, attackerUnit, targetUnit);
            case 0x3f:
                return FUN_00305970(SKILL_RAGE_HIGH, attackerUnit, targetUnit);
            case 0x40:
                return FUN_00305970(SKILL_POISON_LOW, attackerUnit, targetUnit);
            case 0x41:
                return FUN_00305970(0xb0, attackerUnit, targetUnit);
            case 0x42:
                return FUN_00305970(0xb1, attackerUnit, targetUnit);
            case 0xaa:
                return FUN_00305970(0xb2, attackerUnit, targetUnit);
            case 0xab:
                return FUN_00305970(0xb3, attackerUnit, targetUnit);
            case 0xac:
                return FUN_00305970(0xb4, attackerUnit, targetUnit);
            }
        }
        return 0;
    }
    result = FUN_00305970(skillId, attackerUnit, targetUnit);
    if ((targetUnit->bad & UNIT_BADSTATUS_STATUS_MASK) != 0 && (result & 0x180000) == 0)
    {
        result = 0;
    }
    return result;
}





/* Six parameters: the one out-of-line caller (func_002d6620, 0x002d6ccc) sets $a3, $t0 and $t1 unmasked from its u16 outcome and
 * hit kind and its flags, the list it has just given FUN_00306020. The body reads four. The three callers in this file are
 * expanded inline, so the last two values they pass leave no trace in retail: the `0, 0` there is a placeholder, not a reading. */
#pragma push
#pragma auto_inline on
// FUN_00306510
u32 FUN_00306510(u16 skillId, DatUnit* attacker, DatUnit* target, u16 mode, u16 hitKind, u32 options)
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
            result = FUN_00305970(skillId, attacker, target);
        }
    }
    return result;
}
#pragma pop





// FUN_00306610
u32 FUN_00306610(u16 skillId, DatUnit* user, DatUnit* target, u32 extra)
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
        firstHit = FUN_00303130(skillId, user, target, 1, 1, 1, extra, 1);
        secondHit = FUN_00303130(skillId, user, target, 1, 1, 1, extra, 2);
        thirdHit = FUN_00306020(skillId, user, target, 1, 1, 0);
        specialFlags = FUN_00306510(skillId, user, target, 1, 0, 0);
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





// FUN_003068d0
u32 FUN_003068d0(u16 skillId, DatUnit* user, DatUnit* target, u32 extra)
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

        firstHit = FUN_00303130(skillId, user, target, 1, 1, 1, extra, 1);
        secondHit = FUN_00303130(skillId, user, target, 1, 1, 1, extra, 2);
        thirdHit = FUN_00306020(skillId, user, target, 1, 1, 0);
        specialFlags = FUN_00306510(skillId, user, target, 1, 0, 0);

        userUnit->buffClearFlags = 0;
        targetUnit->buffClearFlags = 0;
        locked = datCalcChkBadStatus(targetUnit, UNIT_BADSTATUS_DEAD);
        if (firstHit == 0 && secondHit == 0 && thirdHit == 0 && specialFlags == 0)
        {
            result |= 0xffff;
        }
        if (specialFlags != 0)
        {
            if (!datCalcChkBadStatus(targetUnit, specialFlags))
            {
                result |= 4;
            }
            else
            {
                return 0;
            }
            if ((specialFlags & 0x80000) != 0 && (result & 4) != 0)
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
                    result |= 2;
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
                    result |= 1;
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
// FUN_00306bc0
u32
FUN_00306bc0(u16 skillId, DatUnit* attacker, DatUnit* target, u32 mode, u32* outPhys, u32* outMagic,
            u32* outSpecial)
{
  u32 result;


  if (!(skillId < SKILL_ACTIVE_COUNT)) {
    K_Assert("datCalc.c", 0xcc5);
  }
  if (attacker != NULL && target != NULL) {
    if (outPhys != NULL) {
      result = FUN_00303130(skillId, attacker, target, 1, 1, 1, mode, 1);
      *outPhys = result;
    }
    if (outMagic != NULL) {
      result = FUN_00303130(skillId, attacker, target, 1, 1, 1, mode, 2);
      *outMagic = result;
    }
    if (outSpecial != NULL) {
      result = FUN_00306510(skillId, attacker, target, 1, 0, 0);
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

// FUN_00306d90
u32 func_00306d90(u16 flag, u16 skillId)
{
  u32 highBits;
  s32 enabled;
  u32 lowScaled;
  u32 result;

  lowScaled = skillId;
  highBits = (lowScaled & 0xff00) << 0x10;
  lowScaled = (lowScaled & 0xffff00ff) * 5;
  result = highBits | lowScaled;
  if ((result & 0xffff) == 0) {
    if ((result & 0x8000000) != 0) {
      enabled = datGetFlag(0x1319);
      if (enabled == 0) {
        result = result | 0x7d;
      } else {
        if (flag == 0) {
          highBits = 0x7d;
        } else {
          highBits = 0x96;
        }
        result = result | highBits;
      }
    } else if ((result & 0x27000000) != 0) {
      result = result | 100;
    } else if ((result & 0x10000000) != 0) {
      result = result | 0x32;
    }
  }
  return result;
}





typedef struct DatAffinityRow
{
    u16 element[0x10];
} DatAffinityRow;
extern DatAffinityRow* iGpffffb724;

// FUN_00306e80
u32 FUN_00306e80(DatUnit* unit, s16 elementIndex)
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
    if (!(unit->flags & 4))
    {
        affinity = FUN_00173460(unit->id, (u16)elementIndex);
    }
    else
    {
        K_ASSERT(unit->id2 < CHAR_COUNT, 0xd37);
        raw = iGpffffb724[unit->id2].element[element];
        high = (u32)(raw & 0xff00) << 16;
        low = (raw & 0xffff00ff) * 5;
        affinity = high | low;
        if ((affinity & 0xffff) == 0)
        {
            if (affinity & AFFINITY_WEAK)
            {
                if (datGetFlag(0x1319) == 0)
                {
                    affinity |= 0x7d;
                }
                else
                {
                    affinity |= 0x96;
                }
            }
            else if (affinity & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB | AFFINITY_UNK_29))
            {
                affinity |= 0x64;
            }
            else if (affinity & AFFINITY_RESIST)
            {
                affinity |= 0x32;
            }
        }
    }
    switch (element)
    {
    case ELEMENT_SLASH:
    case ELEMENT_STRIKE:
    case ELEMENT_PIERCE:
        if (datCalcUnitHasEquipmentEffect(unit, 0x52) || datCalcUnitHasEquipmentEffect(unit, 0x53) || datCalcUnitHasEquipmentEffect(unit, 0x54))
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
        if (datCalcUnitHasEquipmentEffect(unit, 0x61) || datCalcUnitHasEquipmentEffect(unit, 0x62) || datCalcUnitHasEquipmentEffect(unit, 0x63))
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
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_SLASH))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_SLASH))
            {
                passiveFlags |= 0x2000000;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_SLASH))
            {
                passiveFlags |= 0x4000000;
            }
            if (datCalcUnitHasEquipmentEffect(unit, 0x4c) || datCalcUnitHasEquipmentEffect(unit, 0x4d) || datCalcUnitHasEquipmentEffect(unit, 0x4e))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_STRIKE:
            if (datCalcHasSkill(unit, SKILL_RESIST_STRIKE))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_STRIKE))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_STRIKE))
            {
                passiveFlags |= 0x2000000;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_STRIKE))
            {
                passiveFlags |= 0x4000000;
            }
            if (datCalcUnitHasEquipmentEffect(unit, 0x49) || datCalcUnitHasEquipmentEffect(unit, 0x4a) || datCalcUnitHasEquipmentEffect(unit, 0x4b))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_PIERCE:
            if (datCalcHasSkill(unit, SKILL_RESIST_PIERCE))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_PIERCE))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_PIERCE))
            {
                passiveFlags |= 0x2000000;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_PIERCE))
            {
                passiveFlags |= 0x4000000;
            }
            if (datCalcUnitHasEquipmentEffect(unit, 0x4f) || datCalcUnitHasEquipmentEffect(unit, 0x50) || datCalcUnitHasEquipmentEffect(unit, 0x51))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_FIRE:
            if (datCalcHasSkill(unit, SKILL_RESIST_FIRE))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_FIRE))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_FIRE))
            {
                passiveFlags |= 0x2000000;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_FIRE))
            {
                passiveFlags |= 0x4000000;
            }
            if (FUN_00300f60(unit, 0xd) > 0)
            {
                resist = 1;
            }
            if (datCalcUnitHasEquipmentEffect(unit, 0x55) || datCalcUnitHasEquipmentEffect(unit, 0x56) || datCalcUnitHasEquipmentEffect(unit, 0x57))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_ICE:
            if (datCalcHasSkill(unit, SKILL_RESIST_ICE))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_ICE))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_ICE))
            {
                passiveFlags |= 0x2000000;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_ICE))
            {
                passiveFlags |= 0x4000000;
            }
            if (FUN_00300f60(unit, 0xe) > 0)
            {
                resist = 1;
            }
            if (datCalcUnitHasEquipmentEffect(unit, 0x58) || datCalcUnitHasEquipmentEffect(unit, 0x59) || datCalcUnitHasEquipmentEffect(unit, 0x5a))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_ELEC:
            if (datCalcHasSkill(unit, SKILL_RESIST_ELEC))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_ELEC))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_ELEC))
            {
                passiveFlags |= 0x2000000;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_ELEC))
            {
                passiveFlags |= 0x4000000;
            }
            if (FUN_00300f60(unit, 0x10) > 0)
            {
                resist = 1;
            }
            if (datCalcUnitHasEquipmentEffect(unit, 0x5e) || datCalcUnitHasEquipmentEffect(unit, 0x5f) || datCalcUnitHasEquipmentEffect(unit, 0x60))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_WIND:
            if (datCalcHasSkill(unit, SKILL_RESIST_WIND))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_WIND))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_WIND))
            {
                passiveFlags |= 0x2000000;
            }
            if (datCalcHasSkill(unit, SKILL_ABSORB_WIND))
            {
                passiveFlags |= 0x4000000;
            }
            if (FUN_00300f60(unit, 0xf) > 0)
            {
                resist = 1;
            }
            if (datCalcUnitHasEquipmentEffect(unit, 0x5b) || datCalcUnitHasEquipmentEffect(unit, 0x5c) || datCalcUnitHasEquipmentEffect(unit, 0x5d))
            {
                equipFlag = 1;
            }
            break;
        case ELEMENT_LIGHT:
            if (datCalcHasSkill(unit, SKILL_RESIST_LIGHT))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_LIGHT))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_LIGHT))
            {
                passiveFlags |= 0x2000000;
            }
            break;
        case ELEMENT_DARK:
            if (datCalcHasSkill(unit, SKILL_RESIST_DARK))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_DARK))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_REPEL_DARK))
            {
                passiveFlags |= 0x2000000;
            }
            break;
        case ELEMENT_CHARM:
            if (datCalcHasSkill(unit, SKILL_RESIST_CHARM) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_CHARM) & 0xffff))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_CHARM))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= 0x1000000;
            }
            break;
        case ELEMENT_POISON:
            if (datCalcHasSkill(unit, SKILL_RESIST_POISON) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_POISON) & 0xffff))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_POISON))
            {
                passiveFlags |= 0x1000000;
            }
            break;
        case ELEMENT_DISTRESS:
            if (datCalcHasSkill(unit, SKILL_RESIST_DISTRESS) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_DISTRESS) & 0xffff))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_DISTRESS))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= 0x1000000;
            }
            break;
        case ELEMENT_PANIC:
            if (datCalcHasSkill(unit, SKILL_RESIST_PANIC) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_PANIC) & 0xffff))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_PANIC))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= 0x1000000;
            }
            break;
        case ELEMENT_FEAR:
            if (datCalcHasSkill(unit, SKILL_RESIST_FEAR) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_FEAR) & 0xffff))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_FEAR))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= 0x1000000;
            }
            break;
        case ELEMENT_RAGE:
            if (datCalcHasSkill(unit, SKILL_RESIST_RAGE) || (datCalcUnitCountEquipmentWithEffect(unit, EQUIP_EFFECT_RESIST_RAGE) & 0xffff))
            {
                passiveFlags |= 0x10000000;
            }
            if (datCalcHasSkill(unit, SKILL_NULL_RAGE))
            {
                passiveFlags |= 0x1000000;
            }
            if (datCalcHasSkill(unit, SKILL_UNSHAKEN_WILL))
            {
                passiveFlags |= 0x1000000;
            }
            break;
        }
    if (element != ELEMENT_ALMIGHTY && datCalcHasSkill(unit, SKILL_MASAKADOS))
    {
        passiveFlags |= 0x1000000;
    }
    if (equipFlag == 1 && (affinity & AFFINITY_WEAK))
    {
        affinity = (affinity & 0xf7ff0000) | 0x64;
    }
    if (passiveFlags != 0)
    {
        if ((passiveFlags & 0x10000000) && !(affinity & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB)))
        {
            affinity = (((affinity & 0xf7ffffff) | 0x10000000) & 0xffff0000) | 0x32;
        }
        if ((passiveFlags & 0x1000000) && !(affinity & (AFFINITY_REPEL | AFFINITY_ABSORB)))
        {
            affinity = (((affinity & 0xe7ffffff) | 0x1000000) & 0xffff0000) | 0x64;
        }
        if ((passiveFlags & 0x2000000) && !(affinity & AFFINITY_ABSORB))
        {
            affinity = (((affinity & 0xe6ffffff) | 0x2000000) & 0xffff0000) | 0x64;
        }
        if (passiveFlags & 0x4000000)
        {
            affinity = (((affinity & 0xe4ffffff) | 0x4000000) & 0xffff0000) | 0x64;
        }
    }
    if (resist != 0 && (affinity & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB | AFFINITY_RESIST)))
    {
        affinity = (affinity & 0xe8ff0000) | 0x64;
    }
    return affinity;
}





#pragma push
#pragma auto_inline on
// FUN_003080c0
s32 FUN_003080c0(s16 badStatus)
{
    K_ASSERT(badStatus < 0x13, 0xea8);
    return 1 << ((s32)badStatus + 1U);
}
#pragma pop





// FUN_00308120
short FUN_00308120(short kind, int elementMask)
{
  short result;

  if ((kind != -1) && ((result = func_003082f0(NULL, kind)) == 8)) {
    return 8;
  }
  switch (elementMask) {
  case 1:
    result = ELEMENT_CHARM;
    break;
  case 2:
    result = ELEMENT_DISTRESS;
    break;
  case 4:
    result = ELEMENT_PANIC;
    break;
  case 8:
    result = ELEMENT_FEAR;
    break;
  case 0x10:
    result = ELEMENT_RAGE;
    break;
  case 0x20:
    result = ELEMENT_ICE;
    break;
  case 0x40:
    result = ELEMENT_ELEC;
    break;
  case 0x80:
    result = ELEMENT_POISON;
    break;
  case 0x100:
    result = ELEMENT_ALMIGHTY;
    break;
  case 0x200:
    result = ELEMENT_ALMIGHTY;
    break;
  case 0x400:
    result = ELEMENT_ALMIGHTY;
    break;
  case 0x80000:
    result = ELEMENT_DARK;
    break;
  case 0x100000:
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
// FUN_003082f0
s16 func_003082f0(DatUnit* unit, u16 skillId)
{
  s16 equipIdx;
  u16 weaponId;
  u16 index;

  index = skillId;
  if (unit != NULL && index < 0x1d0 && (gBtlSkillTable[index].flags & 2) != 0) {
    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
      index = gBtlEnemyDataTable[unit->id].skillId;
    } else {
      DatCalcWeapon* weapon;
      equipIdx = datGetEquipmentIdx((s16)unit->id, EQUIPMENT_TYPE_WEAPON);
      weaponId = datGetEquipmentId((s16)unit->id, equipIdx);
      weapon = func_00170d60((s16)weaponId);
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
            if (gBtlEnemyDataTable[unit->id].flags & 2)
            {
                return 0;
            }
        }
        if (!(gBtlSkillTable[skillId].flags & 0x10))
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





// FUN_003086F0
u32 FUN_003086f0(DatUnit* unit, u16 skillId)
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
        } else if ((gBtlSkillTable[skillId].flags & 1) == 0) {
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





/* Retail has this switch twice: the standalone FUN_00308860 (its own jump table) and an expanded copy with a second jump
 * table inside FUN_00308a80. auto_inline at the callee expands it into the later FUN_00308a80 and keeps the standalone
 * function; a non-static `inline` loses FUN_00308860's symbol (no earlier same-unit call), and unit-wide -inline auto
 * loses FUN_00301690/00302c50/00302d40. */
#pragma push
#pragma auto_inline on
// FUN_00308860
u32 datCalcIsSpecialItem(u16 item)
{
    switch (item) {
    case 0xc0:
    case 0xc1:
    case 0xc2:
    case 0xc3:
    case 0xc4:
    case 0xc5:
        return 1;
    default:
        return 0;
    }
}
#pragma pop





/* measured: retail expands this into FUN_0030a740 (callee-scoped auto_inline). */
#pragma push
#pragma auto_inline on
// FUN_003088b0
u32 FUN_003088b0(u16 skillId)
{
    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0xfdb);
    return (gBtlSkillTable[skillId].flags & 2) != 0;
}
#pragma pop





// FUN_00308930
u16 FUN_00308930(DatUnit* unit)
{
  s16 equipIdx;
  u16 weaponId;
  DatCalcWeapon* weapon;

  if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {

    return gBtlEnemyDataTable[unit->id].skillId;
  }
  equipIdx = datGetEquipmentIdx((s16)unit->id, EQUIPMENT_TYPE_WEAPON);
  weaponId = datGetEquipmentId((s16)unit->id, equipIdx);
  weapon = func_00170d60((s16)weaponId);
  switch (weapon->attr) {
  case 0:
    return 0;
  case 1:
    return 0x15f;
  case 2:
    return 0x15e;
  case 3:
    return 0x15d;
  case 5:
    return 0x15c;
  case 6:
    return 0x15b;
  case 4:
    return 0x15a;
  default:
    return 0;
  }
}





// FUN_00308a50
s32 FUN_00308a50(u16 skillId)
{
    u32 inRange;

    inRange = 0;
    if (skillId >= SKILL_FUSION_RECIPE_FIRST && skillId < SKILL_FUSION_RECIPE_END) {
        inRange = 1;
    }
    return inRange != 0;
}





/* measured: FUN_00308a80 nd 144 -> 0 with opt_loop_invariants on and the special-item switch expanded in place */
#pragma push
#pragma opt_loop_invariants on
// FUN_00308A80
u16 FUN_00308a80(DatUnit* unit)
{
    u16 items[16];
    u16 total;
    u16* skills;
    u16 count;
    u16 i;

    total = datCalc00308ba0();
    skills = datCalcGetUnitSkills(unit);
    count = 0;
    for (i = 0; i < total && count < ARRAY_SIZE(items); i++) {
        if (datCalcIsSpecialItem(skills[i])) {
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
u32 datCalc00308ba0(void)
{
    return 8;
}





// FUN_00308bb0
u16* datCalcGetUnitSkills(DatUnit* unit)
{
  if ((unit->flags & UNIT_FLAG_ENEMY) == 0) {
    if (unit->id >= 0xb) {
      K_Assert("datCalc.c", 0x1051);
    }
    return datPersonaGetSkillsByPcId(unit->id);
  } else {
    if (unit->id >= 0x150) {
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
            weapon = func_00170d60((s16)weaponId);
            category = weapon->category;

            switch (category)
            {
                case 0x1:
                case 0x100:
                    return WEAPON_TYPE_2H_SWORD;
                case 0x2:
                case 0x200:
                    return WEAPON_TYPE_1H_SWORD;
                case 0x4:
                case 0x400:
                    return WEAPON_TYPE_BOW;
                case 0x8:
                case 0x800:
                    return WEAPON_TYPE_SPEAR;
                case 0x10:
                case 0x1000:
                    return WEAPON_TYPE_AXE;
                case 0x20:
                case 0x2000:
                    return WEAPON_TYPE_FIST;
                case 0x40:
                case 0x4000:
                    return WEAPON_TYPE_GUN;
                case 0x80:
                case 0x8000:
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
u16 func_00308ed0(DatUnit* unit)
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





/* The number of hits of the unit's weapon class (1 for enemies). measured: retail expands this into FUN_0030a740
 * (0030adf4, with the unit's enemy test a second time behind it); callee-scoped auto_inline. */
#pragma push
#pragma auto_inline on
// FUN_00308f80
u8 FUN_00308f80(DatUnit* unit)
{
    u32 weaponType;

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0)
    {
        return 1;
    }
    weaponType = datCalcGetHeldWeaponType(unit);
    return gp0xffff9d08[weaponType & 0xff];
}
#pragma pop





/* Retail expands this into the later FUN_0030b9a0 (its own enemy-flag test sits in front of the expanded copy, the same test a
 * second time); callee-scoped auto_inline, the only caller before 0x30b9a0 is in another unit. */
#pragma push
#pragma auto_inline on
// FUN_00308fd0
u8 FUN_00308fd0(DatUnit* unit, u16 effect)
{
    u8 mode;

    if ((unit->flags & UNIT_FLAG_ENEMY) != 0) {
        mode = 1;
    } else {
        u32 weaponType = datCalcGetHeldWeaponType(unit);
        mode = gp0xffff9d08[weaponType & 0xff];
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





// FUN_00309080
u32 FUN_00309080(DatUnit* unit, u8 which)
{
    u16 id;
    s32 equipmentIdx;
    /* Retail's views in this function (config/retail_view_allowlist.txt): the returned halfword is handed on as the full word, with no andi 0xFFFF. */
    extern u32 func_0016f9f0(s16 pcId, s32 equipmentIdx);
    extern u32 func_0016fae0(s16 pcId, s32 equipmentIdx);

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
            return func_0016f9f0((s16)id, equipmentIdx);
        case 1:
            return func_0016fae0((s16)id, equipmentIdx);
        default:
            K_ASSERT(false, 0x111f);
        }
    }
    return 0;
}





// FUN_00309250
u32 FUN_00309250(DatUnit* unit, u8 which)
{
    u16 id;
    s16 equipmentIdx;
    /* Retail's views in this function (config/retail_view_allowlist.txt): the returned halfword is handed on as the full word, with no andi 0xFFFF. */
    extern u32 func_0016fcc0(s16 pcId, s32 equipmentIdx);
    extern u32 func_0016fbd0(s16 pcId, s32 equipmentIdx);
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
            return func_0016fcc0((s16)id, equipmentIdx);
        case 1:
            equipmentIdx = datGetEquipmentIdx((s16)id, EQUIPMENT_TYPE_ARMOR);
            return func_0016fbd0((s16)id, equipmentIdx);
        default:
            K_ASSERT(false, 0x114b);
        }
    }
    return 0;
}





// FUN_003093A0
u8 FUN_003093a0(DatUnit* unit)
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
    return iGpffffb79c[result - 0xc0];
}





/* Whether a physical skill reaches its target: 1 hit, 4 miss, 0x100 / 0x200 / 0x400 the target's block, repel and absorb
 * (a shield, a counter passive or its affinity). The skill record is written out at each use (accuracy compared twice:
 * `(table + 0xe) + offset` at 0030992c). The charm test of an always-hitting skill is a switch on the test's result:
 * retail jumps straight to the exit for 1 (0030954c), where `if (...) return 1; return 4;` joins the two returns. */
// FUN_00309490
s32 FUN_00309490(DatUnit* source, DatUnit* target, u16 skillId, s32 options)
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
    switch (gBtlSkillTable[skillId].unk_24)
    {
    case 1:
        switch (datCalcChkBadStatus(target, UNIT_BADSTATUS_FEAR))
        {
        case 0:
            break;
        default:
            return 1;
        }
        return 4;
    }
    element = func_003082f0(source, skillId);
    mask = FUN_003080c0(element);
    if (!(mask & ELEMENT_MASK_NO_DAMAGE))
    {
        if (mask & ELEMENT_MASK_PHYSICAL)
        {
            if (datCalcGetBuffLevelOrFlag(target, 0x11) > 0)
            {
                target->buffClearFlags |= 0x20000;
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
                if (chance != 0 && (roll = datCalcRand(100)) < chance)
                {
                    target->passiveTrigger = trigger;
                    return 0x200;
                }
            }
        }
        else if (!(mask & ELEMENT_BIT(ELEMENT_ALMIGHTY)) && datCalcGetBuffLevelOrFlag(target, 0x12) > 0)
        {
            target->buffClearFlags |= 0x40000;
            return 0x200;
        }
        if (FUN_00300f60(target, 0xb) > 0)
        {
            return 0x200;
        }
        if (FUN_00300f60(target, 8) > 0)
        {
            return 0x100;
        }
        if (FUN_00300f60(target, 9) > 0)
        {
            return 0x100;
        }
        rate = FUN_0030b4b0(target, element);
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
    if (target->flags & 0x80)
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
    attackRate = FUN_00301880(source, 4, skillId);
    defenseRate = FUN_00301880(target, 2, skillId);
    evadeMultiplier = 1.0f;
    hitMultiplier = 1.0f;
    evadeBonus = 0;
    trigger = 0;
    if (datCalcUnitPhysicalCondition(source) == 5 || datCalcUnitPhysicalCondition(source) == 4)
    {
        evadeMultiplier *= datCalcFlagClear(0x1319) ? 0.5f : 0.4f;
    }
    if (datCalcUnitPhysicalCondition(target) == 5 || datCalcUnitPhysicalCondition(target) == 4)
    {
        evadeMultiplier *= datCalcFlagClear(0x1319) ? 2.0f : 2.2f;
    }
    else if (datCalcUnitPhysicalCondition(target) != 1)
    {
        if (datCalcUnitPhysicalCondition(target) == 2)
        {
            evadeMultiplier *= 0.9f;
        }
    }
    if (!(options & 2))
    {
        switch (element)
        {
        case 0:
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
        case 1:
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
        case 2:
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
        case 3:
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
        case 4:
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
        case 6:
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
        case 5:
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
        if (FUN_00300f60(target, 0xa) > 0)
        {
            hitMultiplier *= 0.7f;
        }
        if (datCalcChkBadStatus(target, UNIT_BADSTATUS_ORGIA))
        {
            datGetScenarioMode();
            evadeMultiplier *= 0.5f;
        }
    }
    hit = FUN_0030fc40(4, source, target, skillId, 0);
    if (!(target->flags & 4))
    {
        switch (element)
        {
        case 0:
        case 1:
        case 2:
            if (datCalcUnitHasEquipmentEffect(target, 0x70))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x71))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x72))
            {
                evadeBonus += 0xf;
            }
            break;
        }
        switch (element)
        {
        case 3:
        case 4:
        case 5:
        case 6:
            if (datCalcUnitHasEquipmentEffect(target, 0x7f))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x80))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x81))
            {
                evadeBonus += 0xf;
            }
            break;
        }
        switch (element)
        {
        case 0:
            if (datCalcUnitHasEquipmentEffect(target, 0x6a))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x6b))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x6c))
            {
                evadeBonus += 0xf;
            }
            break;
        case 1:
            if (datCalcUnitHasEquipmentEffect(target, 0x67))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x68))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x69))
            {
                evadeBonus += 0xf;
            }
            break;
        case 2:
            if (datCalcUnitHasEquipmentEffect(target, 0x6d))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x6e))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x6f))
            {
                evadeBonus += 0xf;
            }
            break;
        case 3:
            if (datCalcUnitHasEquipmentEffect(target, 0x73))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x74))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x75))
            {
                evadeBonus += 0xf;
            }
            break;
        case 4:
            if (datCalcUnitHasEquipmentEffect(target, 0x76))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x77))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x78))
            {
                evadeBonus += 0xf;
            }
            break;
        case 5:
            if (datCalcUnitHasEquipmentEffect(target, 0x7c))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x7d))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x7e))
            {
                evadeBonus += 0xf;
            }
            break;
        case 6:
            if (datCalcUnitHasEquipmentEffect(target, 0x79))
            {
                evadeBonus += 5;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x7a))
            {
                evadeBonus += 0xa;
            }
            if (datCalcUnitHasEquipmentEffect(target, 0x7b))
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
    roll = datCalcRand(100);
    if (roll >= rate)
    {
        target->passiveTrigger = trigger;
        return 4;
    }
    return 1;
}





/* Whether a physical hit turns critical (2), is absorbed by the target's affinity (4), earns a second weapon swing (8)
 * or stays a plain hit (1). The skill record is written out at each use: the critical rate compared twice gives
 * retail's `(table + 0x25) + offset` address (0030a9a8), and the offset is kept for the expanded FUN_003088b0.
 * `options` is never read: the call at 002d6a50 (func_002d6620) sets $a4 from the action's option word, and the
 * outcome travels as the u16 it is there (an s32 parameter adds an andi per call). */
// FUN_0030a740
s32 FUN_0030a740(DatUnit* source, DatUnit* target, u16 skillId, u16 outcome, u32 options)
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
    element = func_003082f0(source, skillId);
    mask = FUN_003080c0(element);
    if (mask & ELEMENT_MASK_NO_DAMAGE)
    {
        return 1;
    }
    affinity = FUN_0030b4b0(target, element);
    if (!(mask & ELEMENT_MASK_PHYSICAL) && (!(mask & ELEMENT_BIT(ELEMENT_ALMIGHTY)) || gBtlSkillTable[skillId].unk_02 != BTL_SKILL_DAMAGE_PHYSICAL))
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
    if (target->flags & 0x100)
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
    switch (gBtlSkillTable[skillId].unk_02)
    {
    case BTL_SKILL_DAMAGE_PHYSICAL:
        if (bonus == 0)
        {
            bonus = FUN_0030fc40(5, source, target, skillId, 0);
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
        if (datCalcUnitPhysicalCondition(source) != 1)
        {
            if (datCalcUnitPhysicalCondition(source) == 2)
            {
                base += 15;
            }
        }
        if (FUN_003088b0(skillId))
        {
            if (datCalcUnitHasEquipmentEffect(source, 0x43))
            {
                base += 5;
            }
            if (datCalcUnitHasEquipmentEffect(source, 0x44))
            {
                base += 10;
            }
            if (datCalcUnitHasEquipmentEffect(source, 0x45))
            {
                base += 15;
            }
        }
        if (FUN_00300f60(source, 5) > 0)
        {
            base += 7;
        }
        if (FUN_00300f60(source, 6) > 0)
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
        if ((s32)datCalcRand(100) < threshold)
        {
            return 2;
        }
        if ((s32)datCalcRand(100) < 0)
        {
            return 2;
        }
        if ((s32)datCalcRand(100) < total)
        {
            return 2;
        }
        if (FUN_003088b0(skillId))
        {
            if (FUN_00308f80(source) >= 2 && !(source->flags & 4))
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
                if ((s32)datCalcRand(100) < rate)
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





// FUN_0030af00
u32 FUN_0030af00(DatUnit* attacker, DatUnit* target, u16 skillId, u16 flags, u16 mode)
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
    if ((target->flags & 0x10) != 0)
    {
        return 0;
    }
    if (gBtlSkillTable[skillId].effectKind == BTL_SKILL_EFFECT_NONE &&
        !(gBtlSkillTable[skillId].type == BTL_SKILL_TYPE_INFLICT && (gBtlSkillTable[skillId].badStatusMask & 0x80000) != 0))
    {
        return 0;
    }
    if ((FUN_003080c0(func_003082f0(attacker, skillId)) & ELEMENT_MASK_NO_DAMAGE) != 0)
    {
        return 0;
    }
    return 1;
}





/* `options` is never read: the call at 002d6c10 (func_002d6620) sets $a5 from the action's option word. */
// FUN_0030b130
u32
FUN_0030b130(DatUnit* attacker, DatUnit* target, u16 skillId, u16 outcome, u16 hitKind, u32 options)
{
  u32 result;
  s32 applied;

  if (skillId >= SKILL_ACTIVE_COUNT) {
    K_Assert("datCalc.c", 0x14c2);
  }
  applied = FUN_0030af00(attacker, target, skillId, outcome, hitKind);
  if (applied == 0) {
    result = 0;
  } else if (((hitKind & 0xffff) == 2) || ((hitKind & 0xffff) == 4)) {
    result = 1;
  } else {
    result = 0;
  }
  return result;
}






/* `hitKind` and `options` are never read: the call at 002d6c34 (func_002d6620) sets $a4 and $a5 as well, and the
 * outcome is an unsigned halfword there (an s16 view re-extends it with dsll32/dsra32). */
// FUN_0030b210
u32 FUN_0030b210(DatUnit* attacker, DatUnit* target, u16 skillId, u16 outcome, u16 hitKind, u32 options)
{
    u16 chance;
    s32 roll;
    u8 weapon;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0x14f5);
    if ((gBtlSkillTable[skillId].flags & 2) == 0)
    {
        return 0;
    }
    if (datCalcChkBadStatus(target, UNIT_BADSTATUS_DOWN))
    {
        return 0;
    }
    if ((attacker->flags & 0x20) != 0)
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
        case 2:
        case 3:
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
    if (datCalcUnitHasEquipmentEffect(attacker, 0x64))
    {
        chance = 80;
    }
    if (datCalcUnitHasEquipmentEffect(attacker, 0x65))
    {
        chance = 50;
    }
    if (datCalcUnitHasEquipmentEffect(attacker, 0x66))
    {
        chance = 0;
    }
    roll = datCalcRand(100);
    if (roll < chance)
    {
        return 1;
    }
    return 0;
}





// FUN_0030b4b0
u32 FUN_0030b4b0(DatUnit* attacker, s16 element)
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
        result = FUN_00306e80(attacker, element);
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





// FUN_0030b640
s16 FUN_0030b640(DatUnit* unit, u16 skillId)
{
    s16 result;
    s16 attr;
    u32 hasItem;
    s32 roll;

    result = -1;
    if ((unit->flags & 0x40) != 0)
    {
        return 0;
    }
    attr = func_003082f0(unit, skillId);
    if (attr == 8)
    {
        if ((unit->flags & UNIT_FLAG_ENEMY) != 0)
        {
            hasItem = 0;
        }
        else
        {
            hasItem = func_00170760(unit->id, 0xfc7) > 0;
        }
        if (hasItem != 0)
        {
            result = 0x1b6;
        }
        if (datCalcHasSkill(unit, SKILL_ROSARY) != 0)
        {
            roll = datCalcRand(100);
            if (roll < 10)
            {
                result = 0x244;
            }
        }
        if (datCalcHasSkill(unit, SKILL_SURVIVE_LIGHT) != 0)
        {
            roll = datCalcRand(100);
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
            hasItem = func_00170760(unit->id, 0xfc7) > 0;
        }
        if (hasItem != 0)
        {
            result = 0x1b6;
        }
        if (datCalcHasSkill(unit, SKILL_PRAYER_BEADS) != 0)
        {
            roll = datCalcRand(100);
            if (roll < 10)
            {
                result = 0x245;
            }
        }
        if (datCalcHasSkill(unit, SKILL_SURVIVE_DARK) != 0)
        {
            roll = datCalcRand(100);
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
        if ((unit->flags & 0x400) == 0 && datCalcHasSkill(unit, SKILL_ENDURING_SOUL) != 0)
        {
            result = 0x23c;
        }
        else if ((unit->flags & 8) == 0 && datCalcHasSkill(unit, SKILL_ENDURE) != 0)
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





// FUN_0030b9a0
u8 FUN_0030b9a0(DatUnit* unit, u16 skillId, u16 effect)
{
    u8 minHits;
    u8 maxHits;

    K_ASSERT(skillId < SKILL_ACTIVE_COUNT, 0x160b);
    if ((gBtlSkillTable[skillId].flags & 2) != 0) {
        if ((unit->flags & UNIT_FLAG_ENEMY) == 0) {
            return FUN_00308fd0(unit, effect);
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

  card = (DatCalcSkillCard*)func_00170e90(itemId);
  return card->skillId;
}

// FUN_0030bc50
u32 FUN_0030bc50(DatUnit* unit)
{
  s32 doubled;
  u32 exp;
  BtlEnemyData* enemy;

  if (unit->id >= 0x150) {
    K_Assert("datCalc.c", 0x165b);
  }
  enemy = &gBtlEnemyDataTable[unit->id];
  exp = enemy->exp;
  doubled = datGetFlag(0xbd0);
  if (doubled == 1) {
    exp = (u32)(1.3f * (float)exp);
  }
  doubled = datGetFlag(0x1311);
  if (doubled == 1) {
    exp = (u32)(1.2f * (float)exp);
  }
  return exp;
}





/* W323 measured: opt_loop_invariants on nd407 -> 404, object 716/736; reset nd407. */
#pragma opt_loop_invariants on
// One slot entry of the 0x3e-byte record: a skill id and its selection weight.


// FUN_0030bde0
u16 FUN_0030bde0(DatUnit* unit, s32* outFlag)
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

    if ((unit->flags & 4) == 0)
    {
        K_Assert("datCalc.c", 0x167b);
    }
    if (unit->id >= 0x150)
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
        roll = datCalcRand(100);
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
        if (datGetFlag(0xbd8) == 1)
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





/* measured: FUN_0030c0c0 nd 234 -> 0 with scoped opt_loop_invariants, the recipe table indexed directly (retail keeps only the scaled
 * row offset across the calls) and the party persona held in a pointer local (the id compare then takes (id, partner)). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0030c0c0
void* FUN_0030c0c0(void)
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
    current = FUN_001752b0();
    count = FUN_00175410();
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
const DatCalcRecipeRow* FUN_0030c220(u16 skillId)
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

// FUN_0030c2a0
u32 FUN_0030c2a0(DatUnit* unit)
{
  u16 chance;
  u16 roll;
  s32 flag;

  chance = FUN_0030fc40(7, unit, unit, 0, 0);
  flag = datCalcHasSkill(unit, SKILL_FAST_RETREAT);
  if (flag != 0) {
    chance += 10;
  }
  flag = datGetFlag(0x1319);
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
  roll = datCalcRand(100);
  return roll < chance;
}

// FUN_0030c3a0
u32 datCalcEnemyHasTableFlag(DatUnit* unit)
{
  u32 result;

  if ((unit->flags & UNIT_FLAG_ENEMY) == 0) {
    result = 0;
  } else {
    if (unit->id >= 0x150) {
      K_Assert("datCalc.c", 0x174d);
    }
    if ((gBtlEnemyDataTable[unit->id].flags & 4) != 0) {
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
    value = (s16)func_0016c670(id);
    datSetSp(id, value);
    datClearBadStatus(id, -1);
}





// FUN_0030c510
void datCalcNoOp(void)
{
}

// FUN_0030c520
void FUN_0030c520(void)
{
  float value;
  float product;

  if (datScript00311250() != 0) {
    if (datScript003111f0() != 0) {
      value = (float)FUN_0030fdf0(0xe, 2) + (float)FUN_0030fdf0(0xe, 2);
      value = (((float)FUN_0030fdf0(0x13, 0) - 30.0f) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      value *= (float)FUN_0030fdf0(0x17, 0);
    } else {
      value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      product = value * (float)FUN_0030fdf0(0x17, 0);
      value = 0.9f * product;
    }
  } else {
    if (datScript003111f0() != 0) {
      value = (float)FUN_0030fdf0(0xe, 2) + (float)FUN_0030fdf0(0xe, 2);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      value *= (float)FUN_0030fdf0(0x17, 0);
    } else {
      value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0x17, 0);
      value *= 0.9f;
      value -= 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
    }
  }
  datScriptSetCalculationResult((int)value);
}





// FUN_0030c930
void FUN_0030c930(void)
{
  float value;
  float result;
  float factor;

  if (datScript003111f0() != 0) {
    value = (float)FUN_0030fdf0(0xe, 2);
    value += (float)FUN_0030fdf0(0xe, 2);
    value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
    value *= (float)FUN_0030fdf0(0xd, 1) / 5.0f;
    result = sqrtf(value) * 10.0f;
    result *= (float)FUN_0030fdf0(0xc, 0);
    factor = (float)FUN_0030fdf0(0x17, 0);
    factor = result * factor + (float)FUN_0030fdf0(0x19, 0);
  } else {
    value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
    value = gFloat0p8 *
            ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
    value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
    value *= (float)FUN_0030fdf0(0xd, 1) / 5.0f;
    result = sqrtf(value) * 10.0f;
    factor = (float)FUN_0030fdf0(0x17, 0);
    factor = result * factor + (float)FUN_0030fdf0(0x19, 0);
    factor *= 0.9f;
    factor -= 10.0f;
    factor *= (float)FUN_0030fdf0(0xc, 0);
  }
  datScriptSetCalculationResult((int)factor);
}





// FUN_0030cb90
void FUN_0030cb90(void)
{
  s32 hasBonus;
  float extra;
  float total;
  float scaled;

  hasBonus = datScript003111f0();
  if (hasBonus != 0) {
    total = (float)FUN_0030fdf0(0x13,0);
    extra = (float)FUN_0030fdf0(0x1a,0);
    total = total + extra;
  }
  else {
    scaled = (float)FUN_0030fdf0(0x1a,0);
    total = 0.6f * scaled + (float)FUN_0030fdf0(0x13,0);
  }
  datScriptSetCalculationResult((int)total);
  return;
}





// FUN_0030cc40
void FUN_0030cc40(void)
{
  float ratio;
  float value;
  float output;

  if (datScript003111f0() != 0) {
    value = (float)FUN_0030fdf0(0xd, 3) + 200.0f;
    value /= (float)FUN_0030fdf0(0xe, 3) + 200.0f;
    output = value * (float)FUN_0030fdf0(0x11, 0);
  } else {
    value = (float)FUN_0030fdf0(0xd, 3) + 200.0f;
    ratio = value / ((float)FUN_0030fdf0(0xe, 3) + 200.0f);
    value = (float)FUN_0030fdf0(0xd, 3) + 200.0f;
    value /= (float)FUN_0030fdf0(0x1f, 0) / 2.0f + 200.0f;
    output = ratio * value * (float)FUN_0030fdf0(0x11, 0);
  }
  datScriptSetCalculationResult((int)output);
}





// FUN_0030cdb0
void FUN_0030cdb0(void)
{
  s32 hasBonus;
  float ratio;
  float divisor;
  float product;
  float result;

  hasBonus = datScript003111f0();
  if (hasBonus != 0) {
    ratio = (float)FUN_0030fdf0(0xd,4) + 50.0f;
    divisor = (float)FUN_0030fdf0(0xe,4) + 50.0f;
    ratio = ratio / divisor;
    product = (float)FUN_0030fdf0(0x14,0);
    product = product * ratio;
    result = product;
  }
  else {
    ratio = (float)FUN_0030fdf0(0xd,4) + 50.0f;
    divisor = (float)FUN_0030fdf0(0xe,4) + 50.0f;
    ratio = ratio / divisor;
    product = (float)FUN_0030fdf0(0x14,0);
    product = product * ratio;
    result = gFloat0p8 * product;
  }
  datScriptSetCalculationResult((int)result);
  return;
}





// FUN_0030CEC0
void FUN_0030cec0(void)
{
    datScript003111f0();
    datScriptSetCalculationResult(FUN_0030fdf0(0x15, 0));
}





// FUN_0030CF00
void FUN_0030cf00(void)
{
    f32 firstRatio;
    f32 result;

    result = 100.0f + FUN_0030fdf0(0xD, 3);
    firstRatio = result / (100.0f + FUN_0030fdf0(0xE, 3));
    result = 100.0f + FUN_0030fdf0(0xD, 4);
    result = 75.0f * (firstRatio * (result / (100.0f + FUN_0030fdf0(0xE, 4))));
    result += 5.0f * FUN_0030fdf0(0x22, 0);
    datScriptSetCalculationResult(result);
}





// FUN_0030D000
void FUN_0030d000(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}




// FUN_0030D0E0
void FUN_0030d0e0(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030D1C0
void FUN_0030d1c0(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030D2A0
void FUN_0030d2a0(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 40.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030D380
void FUN_0030d380(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 30.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030d460
void FUN_0030d460(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}

// FUN_0030d4a0
void FUN_0030d4a0(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}





// FUN_0030d4e0
void FUN_0030d4e0(void)
{
  float value;

  value = (float)FUN_0030fdf0(0xe, 2);
  value += (float)FUN_0030fdf0(0xe, 2);
  value = ((float)FUN_0030fdf0(0x13, 0) - 30.0f) * 30.0f /
          (value * 5.0f);
  value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
  value = sqrtf(value) * 10.0f;
  value *= (float)FUN_0030fdf0(0xc, 0);
  value *= (float)FUN_0030fdf0(0x17, 0);
  value *= (float)FUN_0030fdf0(0x1b, 0);
  value *= (float)FUN_0030fdf0(0x21, 0);
  datScriptSetCalculationResult((int)(value * gFloat0p8));
}





// FUN_0030d610
void datCalcFormulaRatioOfProducts(void)
{
  s32 hasBonus;
  float product;
  float ratio;
  float result;

  hasBonus = datScript003111f0();
  if (hasBonus != 0) {
    product = (float)FUN_0030fdf0(0x12,0);
    product *= (float)FUN_0030fdf0(0x10,0);
    product *= (float)FUN_0030fdf0(0xd,4) + 100.0f;
    ratio = product / ((float)FUN_0030fdf0(0xe,4) + 100.0f);
    result = ratio;
  }
  else {
    product = (float)FUN_0030fdf0(0x12,0);
    product *= (float)FUN_0030fdf0(0x10,0);
    product *= (float)FUN_0030fdf0(0xd,4) + 100.0f;
    ratio = product / ((float)FUN_0030fdf0(0xe,4) + 100.0f);
    result = gFloat0p8 * ratio;
  }
  datScriptSetCalculationResult((int)result);
  return;
}

// FUN_0030d750
void FUN_0030d750(void)
{
}





// FUN_0030d760
void FUN_0030d760(void)
{
  float value;
  float product;

  if (datScript00311250() != 0) {
    if (datScript003111f0() != 0) {
      value = (float)FUN_0030fdf0(0xe, 2) + (float)FUN_0030fdf0(0xe, 2);
      value = (((float)FUN_0030fdf0(0x13, 0) - 30.0f) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      product = value * (float)FUN_0030fdf0(0x17, 0);
      value = 1.3f * product;
    } else {
      value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      product = value * (float)FUN_0030fdf0(0x17, 0);
      value = 0.6f * product;
    }
  } else {
    if (datScript003111f0() != 0) {
      value = (float)FUN_0030fdf0(0xe, 2) + (float)FUN_0030fdf0(0xe, 2);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      product = value * (float)FUN_0030fdf0(0x17, 0);
      value = 1.3f * product;
    } else {
      value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0x17, 0);
      value *= 0.6f;
      value -= 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
    }
  }
  datScriptSetCalculationResult((int)value);
}





// FUN_0030db80
void FUN_0030db80(void)
{
  float value;
  float result;
  float factor;

  if (datScript003111f0() != 0) {
    value = (float)FUN_0030fdf0(0xe, 2);
    value += (float)FUN_0030fdf0(0xe, 2);
    value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
    value *= (float)FUN_0030fdf0(0xd, 1) / 5.0f;
    result = sqrtf(value) * 10.0f;
    result *= (float)FUN_0030fdf0(0xc, 0);
    factor = (float)FUN_0030fdf0(0x17, 0);
    factor = result * factor + (float)FUN_0030fdf0(0x19, 0);
    factor *= 1.3f;
  } else {
    value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
    value = gFloat0p8 *
            ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
    value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
    value *= (float)FUN_0030fdf0(0xd, 1) / 5.0f;
    result = sqrtf(value) * 10.0f;
    factor = (float)FUN_0030fdf0(0x17, 0);
    factor = result * factor + (float)FUN_0030fdf0(0x19, 0);
    factor *= 0.6f;
    factor -= 10.0f;
    factor *= (float)FUN_0030fdf0(0xc, 0);
  }
  datScriptSetCalculationResult((int)factor);
}

// FUN_0030ddf0
void FUN_0030ddf0(void)
{
  float value;
  float factor;

  if (datScript003111f0() != 0) {
    value = (float)FUN_0030fdf0(0x13, 0);
    factor = value + (float)FUN_0030fdf0(0x1a, 0);
    value = 1.5f * factor;
  } else {
    value = (float)FUN_0030fdf0(0x1a, 0);
    factor = 0.5f;
    value = factor * value + (float)FUN_0030fdf0(0x13, 0);
  }
  datScriptSetCalculationResult((int)value);
}





// FUN_0030dec0
void FUN_0030dec0(void)
{
  float ratio;
  float value;
  float output;

  if (datScript003111f0() != 0) {
    value = (float)FUN_0030fdf0(0xd, 3) + 200.0f;
    value /= (float)FUN_0030fdf0(0xe, 3) + 200.0f;
    output = value * (float)FUN_0030fdf0(0x11, 0);
  } else {
    value = (float)FUN_0030fdf0(0xd, 3) + 200.0f;
    ratio = value / ((float)FUN_0030fdf0(0xe, 3) + 200.0f);
    value = (float)FUN_0030fdf0(0xd, 3) + 200.0f;
    value /= (float)FUN_0030fdf0(0x1f, 0) / 2.0f + 200.0f;
    output = ratio * value * (float)FUN_0030fdf0(0x11, 0);
  }
  datScriptSetCalculationResult((int)output);
}





// FUN_0030e030
void FUN_0030e030(void)
{
  s32 active;
  float term;
  float base;
  float ratio;

  active = datScript003111f0();
  if (active != 0) {
    term = (float)FUN_0030fdf0(0xd, 4);
    base = 50.0f;
    ratio = base + term;
    term = (float)FUN_0030fdf0(0xe, 4);
    base = 50.0f;
    base = base + term;
    ratio = ratio / base;
    base = (float)FUN_0030fdf0(0x14, 0);
    base = base * ratio;
  } else {
    term = (float)FUN_0030fdf0(0xd, 4);
    base = 50.0f;
    ratio = base + term;
    term = (float)FUN_0030fdf0(0xe, 4);
    base = 50.0f;
    base = base + term;
    ratio = ratio / base;
    base = (float)FUN_0030fdf0(0x14, 0);
    base = base * ratio * 0.5f;
  }
  datScriptSetCalculationResult((int)base);
}





// FUN_0030E140
void FUN_0030e140(void)
{
    datScript003111f0();
    datScriptSetCalculationResult(FUN_0030fdf0(0x15, 0));
}





// FUN_0030e180
void FUN_0030e180(void)
{
  float ratio;
  float numerator;
  float value;
  float denominator;
  
  value = (float)FUN_0030fdf0(0xd,3);
  denominator = 60.0f;
  numerator = denominator + value;
  value = (float)FUN_0030fdf0(0xe,3);
  denominator = 60.0f;
  denominator = denominator + value;
  ratio = numerator / denominator;
  value = (float)FUN_0030fdf0(0xd,4);
  denominator = 30.0f;
  numerator = denominator + value;
  value = (float)FUN_0030fdf0(0xe,4);
  denominator = 30.0f;
  denominator = denominator + value;
  denominator = numerator / denominator;
  value = ratio * denominator;
  numerator = value * 85.0f;
  denominator = (float)FUN_0030fdf0(0x22,0);
  denominator = denominator * 5.0f + numerator;
  datScriptSetCalculationResult((int)(denominator));
  return;
}





// FUN_0030E280
void FUN_0030e280(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030E360
void FUN_0030e360(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030E440
void FUN_0030e440(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030E520
void FUN_0030e520(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 40.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030E600
void FUN_0030e600(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 30.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030e6e0
void FUN_0030e6e0(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}

// FUN_0030e720
void FUN_0030e720(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}





// FUN_0030e760
void FUN_0030e760(void)
{
  float value;
  float product;

  value = (float)FUN_0030fdf0(0xe, 2);
  value += (float)FUN_0030fdf0(0xe, 2);
  value = (((float)FUN_0030fdf0(0x13, 0) - 30.0f) * 30.0f) /
          (value * 5.0f);
  value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
  value = sqrtf(value) * 10.0f;
  value *= (float)FUN_0030fdf0(0xc, 0);
  product = value * (float)FUN_0030fdf0(0x17, 0);
  value = 2.0f * product;
  value *= (float)FUN_0030fdf0(0x1b, 0);
  value *= (float)FUN_0030fdf0(0x21, 0);
  datScriptSetCalculationResult((int)(value * gFloat0p8));
}





// FUN_0030e8a0
void FUN_0030e8a0(void)
{
  s32 active;
  float termA;
  float termB;
  float numer;
  float halfScale;

  active = datScript003111f0();
  if (active != 0) {
    termA = (float)FUN_0030fdf0(0x12, 0);
    termB = (float)FUN_0030fdf0(0x10, 0);
    termA = termA * termB;
    numer = (float)FUN_0030fdf0(0xd, 4);
    termA = termA * (numer + 100.0f);
    numer = (float)FUN_0030fdf0(0xe, 4);
    numer = termA / (numer + 100.0f);
  } else {
    termA = (float)FUN_0030fdf0(0x12, 0);
    termB = (float)FUN_0030fdf0(0x10, 0);
    termA = termA * termB;
    numer = (float)FUN_0030fdf0(0xd, 4);
    termA = termA * (numer + 100.0f);
    numer = (float)FUN_0030fdf0(0xe, 4);
    numer = termA / (numer + 100.0f);
    halfScale = 0.5f;
    termB = halfScale * numer;
    numer = termB;
  }
  datScriptSetCalculationResult((int)numer);
}

// FUN_0030e9f0
void FUN_0030e9f0(void)
{
}





// FUN_0030ea00
void FUN_0030ea00(void)
{
  float value;
  float product;

  if (datScript00311250() != 0) {
    if (datScript003111f0() != 0) {
      value = (float)FUN_0030fdf0(0xe, 2) + (float)FUN_0030fdf0(0xe, 2);
      value = (((float)FUN_0030fdf0(0x13, 0) - 30.0f) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      value *= (float)FUN_0030fdf0(0x17, 0);
    } else {
      value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      product = value * (float)FUN_0030fdf0(0x17, 0);
      value = 1.35f * product;
    }
  } else {
    if (datScript003111f0() != 0) {
      value = (float)FUN_0030fdf0(0xe, 2) + (float)FUN_0030fdf0(0xe, 2);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
      value *= (float)FUN_0030fdf0(0x17, 0);
    } else {
      value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
      value = gFloat0p8 *
              ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
      value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
      value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
      value = sqrtf(value) * 10.0f;
      value *= (float)FUN_0030fdf0(0x17, 0);
      value *= 1.35f;
      value -= 10.0f;
      value *= (float)FUN_0030fdf0(0xc, 0);
    }
  }
  datScriptSetCalculationResult((int)value);
}





// FUN_0030ee10
void FUN_0030ee10(void)
{
  float value;
  float result;
  float factor;

  if (datScript003111f0() != 0) {
    value = (float)FUN_0030fdf0(0xe, 2);
    value += (float)FUN_0030fdf0(0xe, 2);
    value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
    value *= (float)FUN_0030fdf0(0xd, 1) / 5.0f;
    result = sqrtf(value) * 10.0f;
    result *= (float)FUN_0030fdf0(0xc, 0);
    factor = (float)FUN_0030fdf0(0x17, 0);
    factor = result * factor + (float)FUN_0030fdf0(0x19, 0);
  } else {
    value = (float)FUN_0030fdf0(0x20, 0) / 2.0f;
    value = gFloat0p8 *
            ((float)FUN_0030fdf0(0xe, 2) * 2.0f + value / 2.0f);
    value = ((float)FUN_0030fdf0(0x13, 0) * 30.0f) / (value * 5.0f);
    value *= (float)FUN_0030fdf0(0xd, 1) / 5.0f;
    result = sqrtf(value) * 10.0f;
    factor = (float)FUN_0030fdf0(0x17, 0);
    factor = result * factor + (float)FUN_0030fdf0(0x19, 0);
    factor *= 1.35f;
    factor -= 10.0f;
    factor *= (float)FUN_0030fdf0(0xc, 0);
  }
  datScriptSetCalculationResult((int)factor);
}





// FUN_0030f070
void FUN_0030f070(void)

{
  s32 hasBonus;
  float extra;
  float total;
  float scaled;
  
  hasBonus = datScript003111f0();
  if (hasBonus != 0) {
    total = (float)FUN_0030fdf0(0x13,0);
    extra = (float)FUN_0030fdf0(0x1a,0);
    total = total + extra;
  }
  else {
    scaled = (float)FUN_0030fdf0(0x1a,0);
    total = 0.6f * scaled + (float)FUN_0030fdf0(0x13,0);
  }
  datScriptSetCalculationResult((int)total);
  return;
}





// FUN_0030f120
void FUN_0030f120(void)
{
  s32 active;
  float termA;
  float base;
  float statVal;
  float ratioA;
  float denom;
  float result;

  active = datScript003111f0();
  if (active != 0) {
    termA = (float)FUN_0030fdf0(0xd, 3);
    base = 200.0f;
    ratioA = base + termA;
    termA = (float)FUN_0030fdf0(0xe, 3);
    base = 200.0f;
    base = base + termA;
    ratioA = ratioA / base;
    statVal = (float)FUN_0030fdf0(0x11, 0);
    base = ratioA * statVal;
    statVal = base;
    result = statVal;
  } else {
    termA = (float)FUN_0030fdf0(0xd, 3);
    base = 200.0f;
    ratioA = base + termA;
    termA = (float)FUN_0030fdf0(0xe, 3);
    base = 200.0f;
    base = base + termA;
    termA = ratioA / base;
    statVal = (float)FUN_0030fdf0(0xd, 3);
    base = 200.0f;
    ratioA = base + statVal;
    base = (float)FUN_0030fdf0(0x1f, 0);
    base = base / 2.0f;
    statVal = 200.0f;
    denom = statVal + base;
    base = denom;
    ratioA = ratioA / base;
    statVal = (float)FUN_0030fdf0(0x11, 0);
    base = termA * ratioA;
    result = base * statVal;
  }
  datScriptSetCalculationResult((int)result);
}





// FUN_0030f290
void FUN_0030f290(void)
{
  s32 hasBonus;
  float ratio;
  float divisor;
  float product;
  float result;
  
  hasBonus = datScript003111f0();
  if (hasBonus != 0) {
    ratio = (float)FUN_0030fdf0(0xd,4) + 50.0f;
    divisor = (float)FUN_0030fdf0(0xe,4) + 50.0f;
    ratio = ratio / divisor;
    product = (float)FUN_0030fdf0(0x14,0);
    product = product * ratio;
    result = product;
  }
  else {
    ratio = (float)FUN_0030fdf0(0xd,4) + 50.0f;
    divisor = (float)FUN_0030fdf0(0xe,4) + 50.0f;
    ratio = ratio / divisor;
    product = (float)FUN_0030fdf0(0x14,0);
    product = product * ratio;
    result = gFloat0p8 * product;
  }
  datScriptSetCalculationResult((int)result);
  return;
}





// FUN_0030F3A0
void FUN_0030f3a0(void)
{
    datScript003111f0();
    datScriptSetCalculationResult(FUN_0030fdf0(0x15, 0));
}





// FUN_0030f3e0
void FUN_0030f3e0(void)

{
  float ratio;
  float denominator;
  float numerator;
  
  numerator = (float)FUN_0030fdf0(0xd,3) + 150.0f;
  denominator = (float)FUN_0030fdf0(0xe,3) + 150.0f;
  ratio = numerator / denominator;
  numerator = (float)FUN_0030fdf0(0xd,4) + 150.0f;
  denominator = (float)FUN_0030fdf0(0xe,4) + 150.0f;
  numerator = numerator / denominator;
  denominator = ratio * numerator * 30.0f;
  numerator = (float)FUN_0030fdf0(0x22,0);
  datScriptSetCalculationResult((int)(numerator * 5.0f + denominator));
  return;
}





// FUN_0030F4E0
void FUN_0030f4e0(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030F5C0
void FUN_0030f5c0(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030F6A0
void FUN_0030f6a0(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 50.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030F780
void FUN_0030f780(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 40.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030F860
void FUN_0030f860(void)
{
    f32 result;

    result = 3.0f * (FUN_0030fdf0(1, 0) - 1.0f) + 2.0f;
    result *= FUN_0030fdf0(0x10, 0);
    if (result > 0.0f) {
        result = 30.0f * (FUN_0030fdf0(0xD, 4) / result);
    } else {
        result = 1.0f;
    }
    datScriptSetCalculationResult(result);
}





// FUN_0030f940
void FUN_0030f940(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}

// FUN_0030f980
void FUN_0030f980(void)
{
  float rate = 100.0f;
  datScriptSetCalculationResult(rate);
}





// FUN_0030f9c0
void FUN_0030f9c0(void)
{
  float value;

  value = (float)FUN_0030fdf0(0xe, 2);
  value += (float)FUN_0030fdf0(0xe, 2);
  value = ((float)FUN_0030fdf0(0x13, 0) - 30.0f) * 30.0f /
          (value * 5.0f);
  value *= (float)FUN_0030fdf0(0xd, 0) / 5.0f;
  value = sqrtf(value) * 10.0f;
  value *= (float)FUN_0030fdf0(0xc, 0);
  value *= (float)FUN_0030fdf0(0x17, 0);
  value *= (float)FUN_0030fdf0(0x1b, 0);
  value *= (float)FUN_0030fdf0(0x21, 0);
  datScriptSetCalculationResult((int)(value * gFloat0p8));
}





// FUN_0030faf0
void FUN_0030faf0(void)
{
  s32 active;
  float termA;
  float termB;
  float numer;
  float bonusScale;

  active = datScript003111f0();
  if (active != 0) {
    termA = (float)FUN_0030fdf0(0x12, 0);
    termB = (float)FUN_0030fdf0(0x10, 0);
    termA = termA * termB;
    numer = (float)FUN_0030fdf0(0xd, 4);
    termA = termA * (numer + 100.0f);
    numer = (float)FUN_0030fdf0(0xe, 4);
    numer = termA / (numer + 100.0f);
  } else {
    termA = (float)FUN_0030fdf0(0x12, 0);
    termB = (float)FUN_0030fdf0(0x10, 0);
    termA = termA * termB;
    numer = (float)FUN_0030fdf0(0xd, 4);
    termA = termA * (numer + 100.0f);
    numer = (float)FUN_0030fdf0(0xe, 4);
    numer = termA / (numer + 100.0f);
    bonusScale = 1.5f;
    termB = bonusScale * numer;
    numer = termB;
  }
  datScriptSetCalculationResult((int)numer);
}















 

// Recovered sibling: FUN_0030fdf0's Ghidra window ran to 0x00311190, but its own
// `jr $ra` is at 0x0031116c followed by four padding nops. A separate 16-byte
// function begins at 0x00311180 (addiu $v0, $zero, 1 / jr $ra / nop / nop) and is
// reached only through a raw pointer stored at ELF file offset 0x6b94b8, never by
// a direct jal, which is why Ghidra never split it out.




#pragma opt_lifetimes reset
