#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "include_asm.h"
#include "Main/g_data.h"
#include "temporary.h"
#include "Kosaka/k_assert.h"
#include "pcId.h"
#include "GameIds/personaIds.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "g_flags.h"

extern u32 datPersonaGetExpForLevel(DatPersonaWork* persona, u16 level);
u32 datGetScenarioMode(void);
void datPersonaInitSkills(DatPersonaWork* persona);
s16 datPersonaFindFreeHeroSlot(void);
u32 datPersonaRemoveHeroPersona(s16 heroPersonaIdx);
DatPersonaWork* datPersonaTryAddHeroPersona(u16 personaId);
u8 datPersonaSetEquippedHeroPersona(s16 heroPersonaIdx);
u16 datPersonaGetEquippedHeroPersonaId(void);
static inline void datPersonaCollectValidSkills(DatPersonaLearnEntry* skillData,
                                                u16* skills, s32* validSkills,
                                                s32 skillLimit)
{
    s32 skillIdx;

    for (skillIdx = 0; skillIdx < skillLimit; skillIdx++)
    {
        if (skillData[skillIdx].level == 0 && skillData[skillIdx].type == 1)
        {
            skills[*validSkills] = skillData[skillIdx].skillId;
            (*validSkills)++;
        }
    }
}




#include "Main/Battle/Data/datCalc.h"
extern s8 datPersonaGetEquipmentStatBonus(DatPersonaWork* persona, u16 statId);
#include "Script/scrTraceCode.h"
#include "datCalendar.h"

#define SOCIAL_DATA_POINTS_OFFSET 0xD2
#define SOCIAL_DATA_COUNTER_OFFSET 0xD6
extern char sDatNameFormat[8]; /* "%s %s"; sized, so it is gp-relative small data as in retail (E.4) */
#include "Camp/h_camp.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "h_snd.h"
#include "Utils.h"
typedef u8 undefined1;
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;
typedef int bool;
typedef unsigned long ulong;
#define CAMP_PTR64(value) ((undefined8)(uintptr_t)(value))





// FUN_00173220
const char* datPersonaGetRow(u16 personaId)
{
    K_ASSERT(personaId < PERSONA_COUNT, 0x18);
    return gDatPersonaNames[personaId].text;
}

// FUN_00173280
u8 datPersonaGetArcana(s32 personaId)
{
    const DatPersonaTableEntry* table;
    u16 id;

    K_ASSERT((personaId & 0xffff) < 0x100, 0x26);
    table = gPersonaTable;
    id = personaId;
    return table[id].arcana;
}

// FUN_001732f0
u8 datPersonaGetLevel(DatPersonaWork* persona)
{
    return persona->level;
}



// FUN_00173300
u8 datPersonaGetLevelByPcId(u16 pcId)
{
    DatPersonaWork* persona = datPersonaGetByPcId(pcId);
    return persona->level;
}

// FUN_00173330
u32 datPersonaGetExp(DatPersonaWork* persona)
{
    return persona->exp;
}

// FUN_00173340
u32 datPersonaGetExpForNextLevel(DatPersonaWork* persona)
{
    return datPersonaGetExpForLevel(persona, (u16)(persona->level + 1));
}

#pragma push
#pragma auto_inline on
// FUN_00173370
u16* datPersonaGetSkills(DatPersonaWork* persona)
{
    return persona->skills;
}
#pragma pop

/* Retail expands this into datComparePersonaToCompendium; callee-scoped auto_inline. */
#pragma push
#pragma auto_inline on
// was probably inlined
u8 datPersonaGetNaturalStat(DatPersonaWork* persona, u16 statId)
{
    K_ASSERT(statId < PERSONA_STAT_MAX, 316);

    return persona->naturalStats[statId];
}
#pragma pop

// FUN_00173380
u16* datPersonaGetSkillsByPcId(u16 pcId)
{
    DatPersonaWork* persona = datPersonaGetByPcId(pcId);

    return persona->skills;
}

/* measured: datPersonaGetAffinity nd 37 -> 0 */
#pragma optimization_level 1
// FUN_001733B0
s32 datPersonaGetAffinity(DatPersonaWork* persona, s32 elementIdx)
{
    K_ASSERT(persona->id < PERSONA_COUNT, 0x115);
    K_ASSERT((u16)elementIdx < 0x10, 0x116);
    return datCalcUnpackAffinity(0, gDatPersonaAffinityRows[persona->id].elements[(u16)elementIdx]);
}

#pragma optimization_level 2
#pragma optimization_level 2
// FUN_00173460
s32 datPersonaGetAffinityByPcId(u16 pcId, s32 elementIdx)
{
    DatPersonaWork* persona = datPersonaGetByPcId(pcId);

    K_ASSERT(persona->id < PERSONA_COUNT, 0x115);
    K_ASSERT((u16)elementIdx < 0x10, 0x116);
    return datCalcUnpackAffinity(0, gDatPersonaAffinityRows[persona->id].elements[(u16)elementIdx]);
}

// Provisional name: never ran as its own function (its only caller datCalcGetNaturalStat did run), named from the naturalStats field
// FUN_00173510
u8 datPersonaGetNaturalStatByPcId(u16 pcId, u16 statId)
{
    DatPersonaWork* persona = datPersonaGetByPcId(pcId);

    K_ASSERT(statId < PERSONA_STAT_MAX, 0x13C);
    return persona->naturalStats[statId];
}

// FUN_00173580
u8 datPersonaGetTotalStat(DatPersonaWork* persona, u16 statId)
{
    s16 naturalStat;
    s16 bonusStat;
    s8 stat3;
    s16 total;

    K_ASSERT(statId < PERSONA_STAT_MAX, 316);

    naturalStat = persona->naturalStats[statId];
    bonusStat = datPersonaGetBonusStat(persona, statId);
    stat3 = datPersonaGetStat3(persona, statId);
    total = naturalStat + bonusStat + stat3;

    if (total >= 99)
    {
        total = 99;
    }

    return total;
}

/* Total stat of a persona including equipment.
 * Natural + bonus (datPersonaGetBonusStat) + third (datPersonaGetStat3) + equipment (datPersonaGetEquipmentStatBonus)
 * of a persona record, clamped. */
// FUN_00173660
u8 datPersonaGetStatWithEquipment(DatPersonaWork* persona, u16 statId)
{
    s16 natural;
    s16 bonus;
    s16 third;
    s16 total;
    s8 equipment;

    K_ASSERT(statId < PERSONA_STAT_MAX, 0x13C);
    natural = persona->naturalStats[statId];
    bonus = datPersonaGetBonusStat(persona, statId);
    third = datPersonaGetStat3(persona, statId);
    equipment = datPersonaGetEquipmentStatBonus(persona, statId);
    total = natural + bonus + third + equipment;
    if (total > 99)
    {
        total = 99;
    }
    else if (total < 0)
    {
        total = 0;
    }
    return (u8)total;
}

/* Total stat including equipment of one of the hero's stocked personas.
 * The same sum for hero persona slot `heroPersonaIdx` (datPersonaGetHeroPersona). */
// Provisional name: the pairing with datPersonaGetStatWithEquipment (party member) is by body shape only, it never ran in the traced builds
// FUN_00173780
u8 datPersonaGetHeroPersonaStatWithEquipment(u16 heroPersonaIdx, u16 statId)
{
    DatPersonaWork* persona;
    s16 natural;
    s16 bonus;
    s16 third;
    s16 total;
    s8 equipment;

    persona = datPersonaGetHeroPersona(heroPersonaIdx);
    K_ASSERT(persona != NULL, 0x192);
    K_ASSERT(statId < PERSONA_STAT_MAX, 0x13C);
    natural = persona->naturalStats[statId];
    bonus = datPersonaGetBonusStat(persona, statId);
    third = datPersonaGetStat3(persona, statId);
    equipment = datPersonaGetEquipmentStatBonus(persona, statId);
    total = natural + bonus + third + equipment;
    if (total > 99)
    {
        total = 99;
    }
    else if (total < 0)
    {
        total = 0;
    }
    return (u8)total;
}

/* Total stat including equipment of a party member's persona.
 * The same sum for datPersonaGetByPcId(pcId). */
// FUN_001738D0
u8 datPersonaGetStatWithEquipmentByPcId(u16 pcId, u16 statId)
{
    DatPersonaWork* persona;
    s16 natural;
    s16 bonus;
    s16 third;
    s16 total;
    s8 equipment;

    persona = datPersonaGetByPcId(pcId);
    K_ASSERT(statId < PERSONA_STAT_MAX, 0x13C);
    natural = persona->naturalStats[statId];
    bonus = datPersonaGetBonusStat(persona, statId);
    third = datPersonaGetStat3(persona, statId);
    equipment = datPersonaGetEquipmentStatBonus(persona, statId);
    total = natural + bonus + third + equipment;
    if (total > 99)
    {
        total = 99;
    }
    else if (total < 0)
    {
        total = 0;
    }
    return (u8)total;
}

// FUN_00173A00
s16 datPersonaGetTotalStat16(DatPersonaWork* persona, u16 statId)
{
    s16 natural;
    s16 bonus;
    s8 third;
    s16 total;

    K_ASSERT(statId < PERSONA_STAT_MAX, 0x1A7);
    K_ASSERT(statId < PERSONA_STAT_MAX, 0x13C);
    natural = persona->naturalStats[statId];
    bonus = datPersonaGetBonusStat(persona, statId);
    third = datPersonaGetStat3(persona, statId);
    total = natural + bonus + third;
    if (total >= 99)
    {
        total = 99;
    }
    return total;
}

#pragma push
#pragma auto_inline on
// FUN_00173b00
s8 datPersonaGetBonusStat(DatPersonaWork* persona, u16 statId)
{
    K_ASSERT(statId < PERSONA_STAT_MAX, 454);

    return persona->bonusStats[statId];
}
#pragma pop

// FUN_00173b60
void datPersonaSetBonusStatByPcId(u16 pcId, u16 statId, u8 amount)
{
    DatPersonaWork* persona = datPersonaGetByPcId(pcId);

    persona->bonusStats[statId] = amount;
}
// FUN_00173bb0
void datPersonaAddToBonusStatByPcId(u16 pcId, u16 statId, s8 amount)
{
    DatPersonaWork* persona = datPersonaGetByPcId(pcId);

    persona->bonusStats[statId] += amount;
}
#pragma push
#pragma auto_inline on
// FUN_00173c00
s8 datPersonaGetStat3(DatPersonaWork* persona, u16 statId)
{
    K_ASSERT(statId < PERSONA_STAT_MAX, 503);

    return persona->stats3[statId];
}
#pragma pop

/* One equipment-effect term of datPersonaGetEquipmentStatBonus: the count of worn pieces with the effect, scaled, narrowed to s16 (retail masks and
 * narrows each term; the unscaled terms too). 36 uses. */
static inline s16 personaEffectBonus(u16 owner, u16 effect, s32 weight)
{
    return datCalcCountEquipmentWithEffectById(owner, effect) * weight;
}

/* Stat bonus from a party member's equipment effects.
 * Sums the stat bonus of the party member's equipment effects (personaEffectBonus terms: count of worn pieces with an
 * effect id times a weight) for one stat. */
// FUN_00173C60
s8 datPersonaGetEquipmentStatBonus(DatPersonaWork* persona, u16 statId)
{
    s16 total;
    u16 owner;
    s16 equipmentIdx;
    u16 itemId;
    DatAccessoryRecord* item;
    DatPersonaPartyLearnTable* partyLearn;

    K_ASSERT(statId < PERSONA_STAT_MAX, 0x22d);
    total = 0;
    if (datPersonaIsPartyPersona(persona) != 0)
    {
        K_ASSERT(persona->id >= PERSONA_PARTY_FIRST && persona->id <= PERSONA_PARTY_LAST, 0x234);
        partyLearn = gDatPersonaPartyLearnTable;
        owner = partyLearn[persona->id - PERSONA_PARTY_FIRST].pcId;
    }
    else
    {
        owner = 1;
    }
    K_ASSERT(owner < PC_MAX, 0x239);
    equipmentIdx = datGetEquipmentIdx(owner, EQUIPMENT_TYPE_ACCESSORY);
    if (equipmentIdx >= 0)
    {
        itemId = datGetEquipmentId(owner, equipmentIdx);
        item = datGetResource3_impl(itemId);
        switch (statId)
        {
        case PERSONA_STAT_STRENGTH:
            total += item->strength;
            break;
        case PERSONA_STAT_ENDURANCE:
            total += item->endurance;
            break;
        case PERSONA_STAT_MAGIC:
            total += item->magic;
            break;
        case PERSONA_STAT_AGILITY:
            total += item->agility;
            break;
        case PERSONA_STAT_LUCK:
            total += item->luck;
            break;
        }
    }
    switch (statId)
    {
    case PERSONA_STAT_STRENGTH:
        total += personaEffectBonus(owner, 1, 1);
        total += personaEffectBonus(owner, 2, 2);
        total += personaEffectBonus(owner, 3, 3);
        total += personaEffectBonus(owner, 4, 4);
        total += personaEffectBonus(owner, 5, 5);
        total += personaEffectBonus(owner, 0x83, 10);
        break;
    case PERSONA_STAT_MAGIC:
        total += personaEffectBonus(owner, 0xB, 1);
        total += personaEffectBonus(owner, 0xC, 2);
        total += personaEffectBonus(owner, 0xD, 3);
        total += personaEffectBonus(owner, 0xE, 4);
        total += personaEffectBonus(owner, 0xF, 5);
        total += personaEffectBonus(owner, 0x85, 10);
        break;
    case PERSONA_STAT_ENDURANCE:
        total += personaEffectBonus(owner, 6, 1);
        total += personaEffectBonus(owner, 7, 2);
        total += personaEffectBonus(owner, 8, 3);
        total += personaEffectBonus(owner, 9, 4);
        total += personaEffectBonus(owner, 0xA, 5);
        total += personaEffectBonus(owner, 0x84, 10);
        break;
    case PERSONA_STAT_AGILITY:
        total += personaEffectBonus(owner, 0x10, 1);
        total += personaEffectBonus(owner, 0x11, 2);
        total += personaEffectBonus(owner, 0x12, 3);
        total += personaEffectBonus(owner, 0x13, 4);
        total += personaEffectBonus(owner, 0x14, 5);
        total += personaEffectBonus(owner, 0x86, 10);
        break;
    case PERSONA_STAT_LUCK:
        total += personaEffectBonus(owner, 0x15, 1);
        total += personaEffectBonus(owner, 0x16, 2);
        total += personaEffectBonus(owner, 0x17, 3);
        total += personaEffectBonus(owner, 0x18, 4);
        total += personaEffectBonus(owner, 0x19, 5);
        total += personaEffectBonus(owner, 0x87, 10);
        break;
    }
    total += personaEffectBonus(owner, 0x88, 1);
    total += personaEffectBonus(owner, 0x89, 2);
    total += personaEffectBonus(owner, 0x8A, 3);
    total += personaEffectBonus(owner, 0x8B, 4);
    total += personaEffectBonus(owner, 0x8C, 5);
    total += personaEffectBonus(owner, 0x8D, 10);
    return total;
}

// FUN_00174650
u16 datPersonaAddToNaturalStat(DatPersonaWork* persona, u16 statId, s8 amount)
{
    s16 naturalStat;
    s16 statTotal;

    K_ASSERT(statId < PERSONA_STAT_MAX, 722);

    naturalStat = (s16)(u16)persona->naturalStats[statId];
    statTotal = naturalStat + amount;
    if (statTotal > 99)
    {
        statTotal = 99;
    }
    else if (statTotal < 0)
    {
        statTotal = 0;
    }


    persona->naturalStats[statId] = statTotal;

    return (u8)statTotal;
}

/* Adds a signed amount to one natural stat of a hero persona (by stock index) and clamps the result to 0..99; returns
 * the new value. */
// FUN_00174710
u16 datPersonaAddToNaturalStatHeroPersona(u16 heroPersonaIdx, u16 statId, s8 amount)
{
    s16 naturalStat;
    s16 statTotal;
    DatPersonaWork* heroPersona = datPersonaGetHeroPersona(heroPersonaIdx);

    K_ASSERT(heroPersona != NULL, 747);
    K_ASSERT(statId < PERSONA_STAT_MAX, 722);

    naturalStat = (s16)(u16)heroPersona->naturalStats[statId];
    statTotal = naturalStat + amount;
    if (statTotal > 99)
    {
        statTotal = 99;
    }
    else if (statTotal < 0)
    {
        statTotal = 0;
    }


    heroPersona->naturalStats[statId] = statTotal;

    return (u8)statTotal;
}

// FUN_00174800
DatPersonaWork* datPersonaGetByPcId(u16 pcId)
{
    DatPersonaWork* persona;
    DatPc* pcsNoReserved;
    u32 idx;

    if (IS_HERO(pcId))
    {
        persona = datPersonaGetHeroPersona(gGlobalWork.heroPersona.equippedPersona);
    }
    else 
    {
        K_ASSERT(pcId < PC_MAX, 779);

        idx = pcId - PC_YUKARI;
        pcsNoReserved = &gPcs[PC_YUKARI];
        persona = &pcsNoReserved[idx].persona;
    }

    K_ASSERT(persona != NULL, 783);

    return persona;
}

// FUN_001748c0
s16 datPersonaFindFreeHeroSlot(void)
{
    u32 personaIdx;
    DatPersonaWork* persona;

    personaIdx = 0;
    while ((s32)(personaIdx & 0xffff) < (s32)(datPersonaGetHeroStockCapacity() & 0xffff))
    {
        persona = &gGlobalWork.heroPersona.personas[(u16)personaIdx];
        if ((persona->flags & PERSONA_FLAG_VALID) == 0)
        {
            return (s16)personaIdx;
        }

        personaIdx = (personaIdx + 1) & 0xffff;
    }

    return -1;
}

// FUN_00174960
s32 datPersonaHeroPersonaValid(s16 heroPersonaIdx)
{
    return (gGlobalWork.heroPersona.personas[heroPersonaIdx].flags & PERSONA_FLAG_VALID) != 0;
}

static inline s16 datFindFreeHeroSlot(void)
{
    u32 personaIdx;
    DatPersonaWork* persona;

    personaIdx = 0;
    while ((s32)(personaIdx & 0xffff) < (s32)(datPersonaGetHeroStockCapacity() & 0xffff))
    {
        persona = &gGlobalWork.heroPersona.personas[(u16)personaIdx];
        if ((persona->flags & PERSONA_FLAG_VALID) == 0)
        {
            return (s16)personaIdx;
        }
        personaIdx = (personaIdx + 1) & 0xffff;
    }
    return -1;
}

static inline s16 datFindHeroPersonaById(s16 personaId)
{
    u32 personaIdx;
    s32 targetPersonaId;

    personaIdx = 0;
    targetPersonaId = personaId;
    while ((s32)(personaIdx & 0xffff) < (s32)(datPersonaGetHeroStockCapacity() & 0xffff))
    {
        if ((gGlobalWork.heroPersona.personas[(u16)personaIdx].flags & PERSONA_FLAG_VALID) != 0 &&
            gGlobalWork.heroPersona.personas[(u16)personaIdx].id == targetPersonaId)
        {
            return (s16)personaIdx;
        }
        personaIdx = (personaIdx + 1) & 0xffff;
    }
    return -1;
}

// datHeroPersonaMaxCount: the hero persona slot count the current mode allows.
// Note: datPersonaCountHeroPersonas keeps its own copy of this chain (MATCH); the helper is shared with datPersonaSetPcPersona.
static inline u16 datHeroPersonaMaxCount(void)
{
    u32 modeFlags;
    u16 maxPersonaCount;

    modeFlags = gGlobalWork.flags[0x90];
    if (modeFlags & FLG_MASK_PERSONA_STOCK_12)
    {
        maxPersonaCount = 0xc;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_10)
    {
        maxPersonaCount = 10;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_9)
    {
        maxPersonaCount = 9;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_8)
    {
        maxPersonaCount = 8;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_6)
    {
        maxPersonaCount = 6;
    }
    else
    {
        maxPersonaCount = 4;
    }
    return maxPersonaCount;
}

/* measured: share the indexed persona base inside the ID lookup (opt_loop_invariants on, nd 111 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_001749a0
DatPersonaWork* datPersonaGetHeroPersonaById(s16 personaId)
{
    s16 foundIdx;

    foundIdx = datFindHeroPersonaById(personaId);
    if (foundIdx == -1)
    {
        return NULL;
    }

    return datPersonaGetHeroPersona(foundIdx);
}
#pragma pop

// FUN_00174a90
DatPersonaWork* datPersonaGetHeroPersona(s16 heroPersonaIdx)
{
    if (heroPersonaIdx < 0 || heroPersonaIdx >= (u16)datPersonaGetHeroStockCapacity())
    {
        K_ASSERT(0, 848);
    }

    if ((gGlobalWork.heroPersona.personas[heroPersonaIdx].flags & PERSONA_FLAG_VALID) == 0)
    {
        return NULL;
    }

    return &gGlobalWork.heroPersona.personas[heroPersonaIdx];
}

/* measured: opt_loop_invariants on shares the indexed persona base while
 * keeping flags and ID as separate field loads (direct indexing nd 88 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00174b40
s32 datPersonaRemoveHeroPersonaById(u16 personaId)
{
    return datPersonaRemoveHeroPersona(datFindHeroPersonaById(personaId));
}

#pragma pop
/* measured: share the indexed persona base inside the ID lookup (opt_loop_invariants on, nd 113 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Remove a persona from the hero's stock by slot (closing the gap).
 * Asserts the index < stock capacity, returns 0 for an invalid slot, shifts the later records down with memcpy,
 * clears slot 11 with memset and re-equips the previously equipped persona by id. */
// FUN_00174c10
u32 datPersonaRemoveHeroPersona(s16 heroPersonaIdx)
{
    s16 selectedPersonaId;
    s16 foundPersonaIdx;

    if (heroPersonaIdx < 0 || heroPersonaIdx >= (s32)(datPersonaGetHeroStockCapacity() & 0xffff))
    {
        K_ASSERT(false, 0x369);
    }

    if ((gGlobalWork.heroPersona.personas[heroPersonaIdx].flags & PERSONA_FLAG_VALID) == 0)
    {
        return 0;
    }

    selectedPersonaId = (s16)datPersonaGetEquippedHeroPersonaId();
    heroPersonaIdx = (s16)heroPersonaIdx;
    for (; heroPersonaIdx < 0xb; heroPersonaIdx++)
    {
        memcpy(&gGlobalWork.heroPersona.personas[heroPersonaIdx],
               &gGlobalWork.heroPersona.personas[heroPersonaIdx + 1],
               sizeof(DatPersonaWork));
    }
    memset(&gGlobalWork.heroPersona.personas[11], 0, sizeof(DatPersonaWork));
    foundPersonaIdx = datFindHeroPersonaById(selectedPersonaId);
    if (foundPersonaIdx != -1)
    {
        datPersonaSetEquippedHeroPersona(foundPersonaIdx);
    }

    return 1;
}
#pragma pop

/* Removing this loses datPersonaCountHeroPersonas (MATCH nd0 -> MISMATCH nd37) - measured W161. */
// FUN_00174e20
DatPersonaWork* datPersonaAddHeroPersona(u16 personaId)
{
    DatPersonaWork* persona;

    persona = datPersonaTryAddHeroPersona(personaId);
    if (persona == NULL)
    {
        K_ASSERT(false, 0x38c);
    }

    return persona;
}
// FUN_00174e70
DatPersonaWork* datPersonaTryAddHeroPersona(u16 personaId)
{
    s16 foundPersonaIdx;
    DatPersonaWork* persona;

    foundPersonaIdx = datFindFreeHeroSlot();
    if (foundPersonaIdx == -1)
    {
        return NULL;
    }

    persona = &gGlobalWork.heroPersona.personas[foundPersonaIdx];
    datPersonaInit(persona, personaId);
    gGlobalWork.heroPersona.personas[foundPersonaIdx].flags &= PERSONA_FLAG_HEART_ITEM | PERSONA_FLAG_HEART_ITEM_ROLLED;
    gGlobalWork.heroPersona.personas[foundPersonaIdx].flags |= PERSONA_FLAG_VALID;
    datRegisterInCompendium(persona);
    return persona;
}
/* Add a copy of a persona record to the hero's stock.
 * Asserts the source record (id 1..0xff), takes a free slot and memcpy's the whole DatPersonaWork. */
// FUN_00174fb0
u8 datPersonaAddHeroPersonaCopy(DatPersonaWork* source)
{
    s16 foundPersonaIdx;
    DatPersonaWork* persona;

    K_ASSERT(source != NULL, 0x3b0);
    K_ASSERT(source->id != 0 && source->id < 0x100, 0x3b1);

    foundPersonaIdx = datFindFreeHeroSlot();
    if (foundPersonaIdx == -1)
    {
        return 0;
    }

    persona = &gGlobalWork.heroPersona.personas[foundPersonaIdx];
    memcpy(persona, source, sizeof(DatPersonaWork));
    gGlobalWork.heroPersona.personas[foundPersonaIdx].flags &= PERSONA_FLAG_HEART_ITEM | PERSONA_FLAG_HEART_ITEM_ROLLED;
    gGlobalWork.heroPersona.personas[foundPersonaIdx].flags |= PERSONA_FLAG_VALID;
    datRegisterInCompendium(persona);
    return 1;
}
/* measured: opt_loop_invariants on shares the indexed persona base while
 * keeping flags and ID as separate field loads (direct indexing nd 88 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00175130
void datPersonaEquipHeroPersonaById(u16 personaId)
{
    datPersonaSetEquippedHeroPersona(datFindHeroPersonaById(personaId));
}
#pragma pop
// FUN_00175200
u8 datPersonaSetEquippedHeroPersona(s16 heroPersonaIdx)
{

    if (heroPersonaIdx >= 0 && heroPersonaIdx < (u16)datPersonaGetHeroStockCapacity())
    {
    }
    else
    {
        K_ASSERT(false, 0x3ca);
    }

    if ((gGlobalWork.heroPersona.personas[heroPersonaIdx].flags & PERSONA_FLAG_VALID) == 0)
    {
        return 0;
    }

    gGlobalWork.heroPersona.equippedPersona = heroPersonaIdx;
    return 1;
}
// FUN_001752b0
u16 datPersonaGetEquippedHeroPersonaId(void)
{
    s16 heroPersonaIdx;

    heroPersonaIdx = gGlobalWork.heroPersona.equippedPersona;
    if (heroPersonaIdx >= 0 && heroPersonaIdx < (u16)datPersonaGetHeroStockCapacity())
    {
    }
    else
    {
        K_ASSERT(false, 0x3dd);
    }

    if ((gGlobalWork.heroPersona.personas[heroPersonaIdx].flags & PERSONA_FLAG_VALID) == 0)
    {
        K_ASSERT(false, 0x3de);
    }

    return gGlobalWork.heroPersona.personas[heroPersonaIdx].id;
}
// FUN_00175360
s16 datPersonaGetEquippedHeroPersonaSlot(void)
{
    s16 heroPersonaIdx;

    heroPersonaIdx = gGlobalWork.heroPersona.equippedPersona;
    if (heroPersonaIdx >= 0 && heroPersonaIdx < (u16)datPersonaGetHeroStockCapacity())
    {
    }
    else
    {
        K_ASSERT(false, 0x3e8);
    }

    if ((gGlobalWork.heroPersona.personas[heroPersonaIdx].flags & PERSONA_FLAG_VALID) == 0)
    {
        K_ASSERT(false, 0x3e9);
    }

    return heroPersonaIdx;
}
/* Number of persona slots the hero's stock currently has (4, 6, 8, 9, 10 or 12).
 * Returns 12 / 10 / 9 / 8 / 6 / 4 by the flag bits 4, 2, 1, 0x2000, 0x1000 of gGlobalWork.flags[0x90] (set by
 * datPersonaSetStockCapacityTier), default 4. */
// FUN_00175410
u16 datPersonaGetHeroStockCapacity(void)
{
    u32 modeFlags;

    modeFlags = gGlobalWork.flags[0x90];
    if (modeFlags & FLG_MASK_PERSONA_STOCK_12)
    {
        return 0xc;
    }
    if (modeFlags & FLG_MASK_PERSONA_STOCK_10)
    {
        return 10;
    }
    if (modeFlags & FLG_MASK_PERSONA_STOCK_9)
    {
        return 9;
    }
    if (modeFlags & FLG_MASK_PERSONA_STOCK_8)
    {
        return 8;
    }
    if (modeFlags & FLG_MASK_PERSONA_STOCK_6)
    {
        return 6;
    }

    return 4;
}

/* Removing this loses FUN_00176510 (MATCH nd0 -> MISMATCH nd76) - measured W161. */
// FUN_001754a0
void datPersonaSetStockCapacityTier(u32 mode)
{

    gGlobalWork.flags[0x90] &= ~FLG_MASK_PERSONA_STOCK_6;
    gGlobalWork.flags[0x90] &= ~FLG_MASK_PERSONA_STOCK_8;
    gGlobalWork.flags[0x90] &= ~FLG_MASK_PERSONA_STOCK_9;
    gGlobalWork.flags[0x90] &= ~FLG_MASK_PERSONA_STOCK_10;
    gGlobalWork.flags[0x90] &= ~FLG_MASK_PERSONA_STOCK_12;

    switch (mode & 0xffff)
    {
        case 0:
            break;
        case 1:
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_6;
            break;
        case 2:
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_6;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_8;
            break;
        case 3:
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_6;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_8;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_9;
            break;
        case 4:
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_6;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_8;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_9;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_10;
            break;
        case 5:
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_6;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_8;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_9;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_10;
            gGlobalWork.flags[0x90] |= FLG_MASK_PERSONA_STOCK_12;
            break;
        default:
            K_ASSERT(false, 0x42a);
            break;
    }
}
/* Reads the persona stock capacity bits of flags[0x90] (12, 10, 9, 8, 6 or the base 4 slots) and returns the capacity
 * tier 5..0. */
// FUN_001755c0
u32 datPersonaGetStockCapacityTier(void)
{
    u32 modeFlags;
    u16 personaCount;

    modeFlags = gGlobalWork.flags[0x90];
    if (modeFlags & FLG_MASK_PERSONA_STOCK_12)
    {
        personaCount = 0xc;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_10)
    {
        personaCount = 10;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_9)
    {
        personaCount = 9;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_8)
    {
        personaCount = 8;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_6)
    {
        personaCount = 6;
    }
    else
    {
        personaCount = 4;
    }

    switch ((u16)personaCount)
    {
        case 4:
            return 0;
        case 6:
            return 1;
        case 8:
            return 2;
        case 9:
            return 3;
        case 10:
            return 4;
        case 0xc:
            return 5;
        default:
            K_ASSERT(false, 0x43e);
            return 0xffff;
    }
}

/* Removing this loses FUN_001768e0 (MATCH nd0 -> MISMATCH nd28) - measured W161. */
#pragma opt_loop_invariants on
/* Number of personas in the hero's stock.
 * Counts the valid personas in the first `capacity` slots. */
// FUN_001756f0
u16 datPersonaCountHeroPersonas(void)
{
    u16 validCount;
    u32 modeFlags;
    u16 maxPersonaCount;
    s32 personaCount;
    u16 personaIdx;
    u8 valid;

    validCount = 0;
    modeFlags = gGlobalWork.flags[0x90];
    if (modeFlags & FLG_MASK_PERSONA_STOCK_12)
    {
        maxPersonaCount = 0xc;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_10)
    {
        maxPersonaCount = 10;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_9)
    {
        maxPersonaCount = 9;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_8)
    {
        maxPersonaCount = 8;
    }
    else if (modeFlags & FLG_MASK_PERSONA_STOCK_6)
    {
        maxPersonaCount = 6;
    }
    else
    {
        maxPersonaCount = 4;
    }
    personaIdx = 0;
    personaCount = (u16)maxPersonaCount;
    for (; personaIdx < personaCount; personaIdx++)
    {
        valid = (gGlobalWork.heroPersona.personas[(s16)personaIdx].flags &
                 PERSONA_FLAG_VALID) != 0;
        if (valid)
        {
            validCount++;
        }
    }

    return validCount;
}
#pragma opt_loop_invariants reset
// FUN_001757f0
void datPersonaClearHeroPersonas(void)
{
    memset(gGlobalWork.heroPersona.personas, 0, sizeof(gGlobalWork.heroPersona.personas));
}
/* measured: datPersonaSetPcPersona MATCH only with opt_loop_invariants on (MISMATCH nd 468 without). */
#pragma opt_loop_invariants on
/* Give a party member (or the hero) a persona by id.
 * `mode` is a party id: 1 (the hero) takes a free stock slot (datPersonaFindFreeHeroSlot) and initialises it, any other id
 * initialises that member's persona (datPersonaInit). */
// FUN_00175820
u32 datPersonaSetPcPersona(u16 mode, u16 personaId)
{
    DatPersonaWork* persona;
    DatPc* pcsNoReserved;
    s16 selectedIdx;

    if (mode == 1)
    {
        selectedIdx = datPersonaFindFreeHeroSlot();
        if (selectedIdx == -1)
        {
            persona = NULL;
        }
        else
        {
            persona = &gGlobalWork.heroPersona.personas[selectedIdx];
            datPersonaInit(persona, personaId);
            gGlobalWork.heroPersona.personas[selectedIdx].flags &= PERSONA_FLAG_HEART_ITEM | PERSONA_FLAG_HEART_ITEM_ROLLED;
            gGlobalWork.heroPersona.personas[selectedIdx].flags |= PERSONA_FLAG_VALID;
            datRegisterInCompendium(persona);
        }

        K_ASSERT(persona != NULL, 0x38c);
        selectedIdx = datFindHeroPersonaById((s16)personaId);

        K_ASSERT(selectedIdx >= 0 && selectedIdx < datHeroPersonaMaxCount(), 0x486);
        K_ASSERT(selectedIdx >= 0 && selectedIdx < (u16)datPersonaGetHeroStockCapacity(), 0x3ca);

        if ((gGlobalWork.heroPersona.personas[selectedIdx].flags &
             PERSONA_FLAG_VALID) != 0)
        {
            gGlobalWork.heroPersona.equippedPersona = selectedIdx;
        }
    }
    else
    {
        if (mode == 1)
        {
            selectedIdx = gGlobalWork.heroPersona.equippedPersona;
            K_ASSERT(selectedIdx >= 0 && selectedIdx < (u16)datPersonaGetHeroStockCapacity(), 0x350);

            persona = (gGlobalWork.heroPersona.personas[selectedIdx].flags &
                       PERSONA_FLAG_VALID) != 0
                          ? &gGlobalWork.heroPersona.personas[selectedIdx]
                          : NULL;
        }
        else
        {
            K_ASSERT(mode < 11, 0x30b);
            pcsNoReserved = &gPcs[PC_YUKARI];
            persona = &pcsNoReserved[mode - PC_YUKARI].persona;
        }

        K_ASSERT(persona != NULL, 0x30f);
        datPersonaInit(persona, personaId);
        persona->flags = PERSONA_FLAG_VALID;
    }

    return 1;
}
#pragma opt_loop_invariants reset

// FUN_00175be0
void datInitPersona(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        gGlobalWork.heroPersona.equippedPersona = -1;
        memset(gGlobalWork.heroPersona.personas, 0, sizeof(gGlobalWork.heroPersona.personas));

        return;
    }

    pc = &gPcs[2];

    memset(&pc[pcId - 2].persona, 0, sizeof(DatPersonaWork));
}

// FUN_00175c70
void datCompendiumInit()
{
    memset(gGlobalWork.compendium, 0, sizeof(gGlobalWork.compendium));
}


/* measured: datPersonaRollLevelUps inlines the party test as retail does (auto_inline on; call kept: nd 580 words 264/266 -> 0). */
#pragma push
#pragma auto_inline on
// FUN_00175ca0
s32 datPersonaIsPartyPersona(DatPersonaWork* persona)
{
    s32 result;

    if (persona->id >= PERSONA_PARTY_FIRST && persona->id <= PERSONA_PARTY_LAST)
    {
        result = 1;
    }
    else
    {
        result = 0;
    }

    return result;
}
#pragma pop

/* measured: datPersonaRollLevelUps nd 713 -> 0 (hoists the persona row offset and the table row address). */
#pragma push
#pragma opt_loop_invariants on

/* Roll the stat growth a persona gains from its stored experience.
 * Starting at level + 1 it loops while the experience curve (datPersonaGetExpForLevel) is reached, up to level 99:
 * each gained level adds 3 weighted-random natural-stat points (persona) or the party growth row (party persona) to
 * result->statGains, capped at 99, and counts result->levelsGained. */
// FUN_00175CE0
void datPersonaRollLevelUps(DatPersonaWork* persona, DatPersonaLevelUpResult* levelUps)
{
    u16 stats[PERSONA_STAT_MAX];
    DatPersonaPartyLearnTable* partyLearn;
    u16 id;
    u16 level;
    u16 statIdx;
    u16 pointIdx;
    u16 total;
    u16 weightIdx;
    u16 roll;
    u16 sum;
    u16 pickIdx;
    u16 growIdx;
    u32 exp;

    id = persona->id;
    if (id != 0 && id < 0x100)
    {
    }
    else
    {
        K_ASSERT(false, 0x4c1);
    }
    memset(levelUps, 0, sizeof(DatPersonaLevelUpResult));
    for (statIdx = 0; statIdx < PERSONA_STAT_MAX; statIdx++)
    {
        stats[statIdx] = datPersonaGetNaturalStat(persona, statIdx);
        stats[statIdx] += datPersonaGetBonusStat(persona, statIdx);
        stats[statIdx] += datPersonaGetStat3(persona, statIdx);
    }
    level = persona->level + 1;
    exp = persona->exp;
    while (datPersonaGetExpForLevel(persona, level) <= exp && level <= 99)
    {
        if (datPersonaIsPartyPersona(persona) == 0)
        {
            for (pointIdx = 0; pointIdx < 3; pointIdx++)
            {
                total = 0;
                for (weightIdx = 0; weightIdx < PERSONA_STAT_MAX; weightIdx++)
                {
                    if (levelUps->statGains[weightIdx] + stats[weightIdx] < 99)
                    {
                        total += gDatPersonaLearnTable[id].statWeight[weightIdx];
                    }
                }
                if (total > 0)
                {
                    roll = datCalcRand(total) + 1;
                    sum = 0;
                    for (pickIdx = 0; pickIdx < PERSONA_STAT_MAX; pickIdx++)
                    {
                        if (levelUps->statGains[pickIdx] + stats[pickIdx] < 99)
                        {
                            sum += gDatPersonaLearnTable[id].statWeight[pickIdx];
                            if (roll <= sum)
                            {
                                levelUps->statGains[pickIdx]++;
                                break;
                            }
                        }
                    }
                }
            }
        }
        else
        {
            if (persona->id < PERSONA_PARTY_FIRST || persona->id > PERSONA_PARTY_LAST)
            {
                K_ASSERT(false, 0x4f3);
            }
            partyLearn = &gDatPersonaPartyLearnTable[persona->id - PERSONA_PARTY_FIRST];
            if (level >= 2)
            {
                for (growIdx = 0; growIdx < PERSONA_STAT_MAX; growIdx++)
                {
                    if (levelUps->statGains[growIdx] + stats[growIdx] < 99)
                    {
                        levelUps->statGains[growIdx] += partyLearn->statGrowth[level - 2][growIdx];
                        if (levelUps->statGains[growIdx] + stats[growIdx] > 99)
                        {
                            levelUps->statGains[growIdx] = 99 - stats[growIdx];
                        }
                    }
                }
            }
        }
        level++;
        levelUps->levelsGained++;
    }
}
#pragma pop

// FUN_00176100
void datPersonaApplyLevelUps(DatPersonaWork* persona, DatPersonaLevelUpResult* levelUps)
{
    u16 statIdx;
    u8* growthStat;
    u8* naturalStat;

    if (persona->id != 0 && persona->id < PERSONA_COUNT)
    {
    }
    else
    {
        K_ASSERT(false, 0x552);
    }
    persona->level += levelUps->levelsGained;
    for (statIdx = 0; statIdx < PERSONA_STAT_MAX; statIdx++)
    {
        growthStat = &levelUps->statGains[statIdx];
        naturalStat = &persona->naturalStats[statIdx];
        *naturalStat += *growthStat;
    }
}

// FUN_001761B0


u32 datPersonaCanLevelUp(DatPersonaWork* persona)
{
    if (persona->level >= 99)
    {
        return false;
    }
    return datPersonaGetExpForLevel(persona, (u16)(persona->level + 1)) <= persona->exp;
}

/* W414 full fndiff/JAL review: retail and candidate call K_ASSERT x3 then datGetScenarioMode once in order; global-first expression and cached-base probes stayed nd24/668B (window 672B), reverted. Remaining rows are commutative products plus address/scheduling differences. */


/* Total experience a persona needs to reach a level.
 * Experience curve of a persona for a level 2..99 (growth type from the party learn table or persona table; 0 below
 * 2). */
// FUN_00176210
u32 datPersonaGetExpForLevel(DatPersonaWork* persona, u16 level)
{
    f32 levelF;
    f32 baseLevelF;
    DatPersonaPartyLearnTable* partyLearn;
    u16 pcId;

    if (level < 2)
    {
        return 0;
    }
    if (level > 99)
    {
        level = 99;
    }
    if (datPersonaIsPartyPersona(persona) == 0)
    {
        K_ASSERT(persona->id < PERSONA_COUNT, 0x599);
        levelF = level;
        baseLevelF = gPersonaTable[persona->id].baseLevel;
        if (datGetScenarioMode() == 0)
        {
            return (s32)((3.1f - 0.019f * baseLevelF) * (levelF * (1.4f * levelF * levelF)) + 10.0f);
        }
        return (s32)((2.5f - 0.015f * baseLevelF) * (levelF * (1.4f * levelF * levelF)) + 10.0f);
    }
    K_ASSERT(persona->id >= PERSONA_PARTY_FIRST && persona->id <= PERSONA_PARTY_LAST, 0x5a4);
    partyLearn = gDatPersonaPartyLearnTable;
    pcId = partyLearn[persona->id - PERSONA_PARTY_FIRST].pcId;
    if (pcId <= 1 || pcId >= PC_MAX)
    {
        K_ASSERT(false, 0x5a6);
    }
    return gDatPartyExpCurves[pcId - 2][level - 2];
}

/* Removing this loses datPersonaCollectInnateSkills (MATCH nd0 -> MISMATCH nd62) - measured W161. */
#pragma opt_loop_invariants on

// FUN_001764b0
void datPersonaAddExp(DatPersonaWork* persona, s32 exp)
{
    K_ASSERT(exp >= 0, 1458);

    persona->exp += exp;
}
#pragma opt_loop_invariants reset
/* measured: datPersonaMoveValidSkillsOnTop MATCH only with opt_loop_invariants on (MISMATCH nd 76 without). */
#pragma opt_loop_invariants on
/* Compacts a persona's eight skill slots: the slots that hold SKILL_SLASH_ATTACK (the empty marker) are moved behind
 * the filled ones. */
// FUN_00176510
void datPersonaMoveValidSkillsOnTop(DatPersonaWork* persona)
{
    DatPersonaWork* persona_p = persona;
    s32 skillIdx;
    s32 nextSkillIdx;
    s32 maxSkills;

    K_ASSERT(persona_p != NULL, 1478);
    maxSkills = PERSONA_MAX_SKILLS;
    skillIdx = 0;
    nextSkillIdx = 0;
    while (skillIdx < maxSkills)
    {
        if (persona_p->skills[skillIdx] == SKILL_SLASH_ATTACK)
        {
            nextSkillIdx = skillIdx + 1;

            while (nextSkillIdx < maxSkills)
            {
                if (persona_p->skills[nextSkillIdx] != SKILL_SLASH_ATTACK)
                {
                    break;
                }
                nextSkillIdx++;
            }

            if (nextSkillIdx == maxSkills)
            {
                return;
            }
        }

        if (skillIdx != nextSkillIdx)
        {
            if (nextSkillIdx < maxSkills)
            {
                persona_p->skills[skillIdx] = persona_p->skills[nextSkillIdx];
            }
            else
            {
                persona_p->skills[skillIdx] = SKILL_SLASH_ATTACK;
            }
        }
        skillIdx++;
        nextSkillIdx++;
    }
}
#pragma opt_loop_invariants reset

// FUN_00176600
u32 datPersonaGetHeartItemState(DatPersonaWork* persona)
{
    K_ASSERT(persona != NULL, 1497);

    if (persona->flags & PERSONA_FLAG_HEART_ITEM)
    {
        if (persona->flags & PERSONA_FLAG_HEART_ITEM_ROLLED)
        {
            return 2;
        }
        return 1;
    }
    return 0;
}





/* measured: datPersonaInit MATCH only with opt_loop_invariants on (MISMATCH nd 6 without). */
#pragma opt_loop_invariants on
/* Initialise a persona record from a persona id (level, exp, stats, skills).
 * Asserts persona and id (assert file datPersona.c), id = personaId, level = table baseLevel, exp =
 * datPersonaGetExpForLevel, stats from the table with datPersonaRollLevelUps, skills with datPersonaInitSkills. */
// FUN_00176680
void datPersonaInit(DatPersonaWork* persona, u16 personaId)
{
    DatPersonaLevelUpResult bonus;
    DatPersonaTableEntry* info;
    u32 statIdx;

    K_ASSERT(persona != NULL, 1515);
    K_ASSERT(personaId != 0 && personaId < PERSONA_COUNT, 1516);

    info = &gPersonaTable[(u16)personaId];
    persona->id = personaId;
    persona->level = info->baseLevel;
    /* Copy definition byte +9 to instance +5 and clear words +0x2c/+0x30. In both retail PERSONA banks
     * +9 is 30 for ten party definitions and zero elsewhere; it is not the inheritance weight row (+0xa). */
    persona->unused0005 = info->unk_09;
    persona->unused0030 = 0;
    persona->exp = datPersonaGetExpForLevel(persona, info->baseLevel);
    persona->unused002c = 0;
    memcpy(persona->naturalStats,
           gPersonaTable[(u16)personaId].naturalStats,
           PERSONA_STAT_MAX);
    memset(persona->bonusStats, 0, PERSONA_STAT_MAX);
    memset(persona->stats3, 0, PERSONA_STAT_MAX);
    memset(persona->skills, 0, sizeof(persona->skills));

    datPersonaRollLevelUps(persona, &bonus);

    K_ASSERT(persona->id != 0 && persona->id < PERSONA_COUNT, 1362);
    persona->level = persona->level + bonus.levelsGained;
    statIdx = 0;
    while ((s32)(statIdx & 0xffff) < PERSONA_STAT_MAX)
    {
        persona->naturalStats[(u16)statIdx] += bonus.statGains[(u16)statIdx];
        statIdx = (statIdx + 1) & 0xffff;
    }

    datPersonaInitSkills(persona);
}
#pragma opt_loop_invariants reset


// FUN_00176840
u8 datPersonaSetSkill(DatPersonaWork* persona, u16 skillId)
{
    s32 skillIdx;
    u16* skillSlot;

    K_ASSERT(persona != NULL && skillId != SKILL_SLASH_ATTACK, 1546);

    for (skillIdx = 0; skillIdx < PERSONA_MAX_SKILLS; skillIdx++)
    {
        skillSlot = &persona->skills[skillIdx];
        if (*skillSlot == PERSONA_SKILL_SLOT_EMPTY)
        {
            *skillSlot = skillId;
            return true;
        }
    }

    return false;
}

/* Removing this loses datPersonaGetAffinity (MATCH nd0 -> MISMATCH nd37) - measured W161. */
#pragma opt_loop_invariants on
// FUN_001768e0
u8 datPersonaResetSkill(DatPersonaWork* persona, u16 skillId)
{
    u16 skillId_p = skillId;
    DatPersonaWork* personaWork = persona;
    s32 skillIdx;

    K_ASSERT(personaWork != NULL && skillId_p != SKILL_SLASH_ATTACK, 1560);

    for (skillIdx = 0; skillIdx < PERSONA_MAX_SKILLS; skillIdx++)
    {
        if (personaWork->skills[skillIdx] == skillId)
        {
            personaWork->skills[skillIdx] = PERSONA_SKILL_SLOT_EMPTY;
            datPersonaMoveValidSkillsOnTop(personaWork);
            return true;
        }
    }

    return false;
}
#pragma opt_loop_invariants off

/* Removing this loses FUN_00176990 (MATCH nd0 -> MISMATCH nd25) - measured W161. */
/* measured: datPersonaFindSkillIdx MATCH only with opt_loop_invariants on (MISMATCH nd 25 without). */
#pragma opt_loop_invariants on
// FUN_00176990
s32 datPersonaFindSkillIdx(DatPersonaWork* persona, u16 skillId)
{
    s32 skillIdx;

    K_ASSERT(persona != NULL && skillId != SKILL_SLASH_ATTACK, 1588);

    for (skillIdx = 0; skillIdx < PERSONA_MAX_SKILLS; skillIdx++)
    {
        if (persona->skills[skillIdx] == skillId)
        {
            return skillIdx;
        }
    }

    return -1;
}
#pragma opt_loop_invariants reset

// FUN_00176a30
u32 datPersonaCountValidSkills(DatPersonaWork* persona)
{
    s32 skillIdx;
    u16* skillSlot;
    u32 validSkills = 0;

    K_ASSERT(persona != NULL, 1601);

    for (skillIdx = 0; skillIdx < PERSONA_MAX_SKILLS; skillIdx++)
    {
        skillSlot = &persona->skills[skillIdx];
        if (*skillSlot != SKILL_SLASH_ATTACK)
            validSkills++;
    }

    return validSkills;
}

/* measured: datPersonaInheritStats MATCH only with opt_loop_invariants on (MISMATCH nd 2 without); datPersonaCopyBonusStats MATCH only with opt_loop_invariants on (MISMATCH nd 8 without); datPersonaCopyEvolutionBonusStats MATCH only with opt_loop_invariants on (MISMATCH nd 4 without); datPersonaInitSkills MATCH only with opt_loop_invariants on (MISMATCH nd 4 without); datPersonaCollectInnateSkills MATCH only with opt_loop_invariants on (MISMATCH nd 62 without). */
#pragma opt_loop_invariants on
/* Fusion stat inheritance: sums bonusStats and stats3 over the ingredient personas and adds the bonus total plus the
 * averaged stats3 to the new persona's stats3, capped at 99. */
// FUN_00176ac0
s32 datPersonaInheritStats(DatPersonaWork* persona, DatPersonaWork* const* personas, s32 personaCount)
{
    s32 totals[PERSONA_STAT_MAX * 2];
    s32* total_p;
    u8* stat_p;
    u8* stat_dest;
    s32 statIdx;
    s32 personaIdx;
    s32 statIdx2;
    s32 statDelta;
    u32 currentStat;

    K_ASSERT(persona != NULL && personas != NULL && personaCount != 0, 1671);
    memset(totals, 0, 0x28);

    for (statIdx = 0; statIdx < PERSONA_STAT_MAX; statIdx++)
    {
        personaIdx = 0;
        total_p = &totals[statIdx * 2];
        for (; personaIdx < personaCount; personaIdx++)
        {
            total_p[0] += personas[personaIdx]->bonusStats[statIdx];
            total_p[1] += personas[personaIdx]->stats3[statIdx];
        }
    }

    for (statIdx2 = 0; statIdx2 < PERSONA_STAT_MAX; statIdx2++)
    {
        total_p = &totals[statIdx2 * 2];
        statDelta = total_p[0] + total_p[1] / (u32)personaCount;
        K_ASSERT(persona != NULL && (u8)statIdx2 < PERSONA_STAT_MAX, 1623);
        currentStat = persona->stats3[(u8)statIdx2];
        if (currentStat + statDelta < 100)
        {
            persona->stats3[(u8)statIdx2] = (u8)(currentStat + (u8)statDelta);
        }
        else
        {
            persona->stats3[(u8)statIdx2] = (u8)(currentStat + (u8)(0x63 - currentStat));
        }
    }
    return 0;
}

/* Copy the source Persona's bonusStats and stats3 arrays into the destination; natural stats are not copied. */
// Provisional name: never ran, only the two combine callers (accident / wild card Persona) name its role
// FUN_00176c80
s32 datPersonaCopyBonusStats(DatPersonaWork* persona, DatPersonaWork* source)
{
    u8* personaBytes;
    u8* sourceBytes;
    s32 statIdx;

    K_ASSERT(persona != NULL && source != NULL, 1691);

    for (statIdx = 0; statIdx < PERSONA_STAT_MAX; statIdx++)
    {
        persona->bonusStats[statIdx] = source->bonusStats[statIdx];
        persona->stats3[statIdx] = source->stats3[statIdx];
    }
    return 0;
}

/* Copy the source Persona's bonus stats into the destination's stats3 layer. The evolution path does this after adding the
 * evolved Persona; it does not write the destination's bonusStats array. */
// Provisional name: What stats3 means and why the evolution inherits the old persona's incense bonus into it is not decoded
// FUN_00176d10
s32 datPersonaCopyEvolutionBonusStats(DatPersonaWork* persona, DatPersonaWork* source)
{
    s32 statIdx;

    K_ASSERT(persona != NULL && source != NULL, 1704);

    for (statIdx = 0; statIdx < PERSONA_STAT_MAX; statIdx++)
    {
        persona->stats3[statIdx] = source->bonusStats[statIdx];
    }
    return 0;
}

/* Fill a new persona's skill slots from its learn table.
 * Fills persona skill slots from the learn table for its id and level (party personas use the party table). */
// FUN_00176da0
void datPersonaInitSkills(DatPersonaWork* persona)
{
    u16 personaId;
    DatPersonaLearnEntry* skillData;
    u16 skillId;
    s32 skillIdx;
    s32 skillSlotIdx;
    u32 scenarioPersona;

    personaId = persona->id;
    if (personaId >= PERSONA_PARTY_FIRST && personaId <= PERSONA_PARTY_LAST)
    {
        scenarioPersona = 1;
    }
    else
    {
        scenarioPersona = 0;
    }
    if (scenarioPersona)
    {
        DatPersonaPartyLearnTable* partyLearn = gDatPersonaPartyLearnTable;
        skillData = partyLearn[personaId - PERSONA_PARTY_FIRST].skills;
        for (skillIdx = 0; skillIdx < PERSONA_PARTY_LEARN_SLOTS; skillIdx++)
        {
            if (skillData[skillIdx].level == 0 && skillData[skillIdx].type == PERSONA_LEARN_SKILL)
            {
                skillId = skillData[skillIdx].skillId;
                K_ASSERT(persona != NULL && skillId != 0, 1546);
                for (skillSlotIdx = 0; skillSlotIdx < PERSONA_MAX_SKILLS; skillSlotIdx++)
                {
                    if (persona->skills[skillSlotIdx] == PERSONA_SKILL_SLOT_EMPTY)
                    {
                        persona->skills[skillSlotIdx] = skillId;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        skillData = gDatPersonaLearnTable[personaId].skills;
        for (skillIdx = 0; skillIdx < PERSONA_NORMAL_LEARN_SLOTS; skillIdx++)
        {
            if (skillData[skillIdx].level == 0 && skillData[skillIdx].type == PERSONA_LEARN_SKILL)
            {
                skillId = skillData[skillIdx].skillId;
                K_ASSERT(persona != NULL && skillId != 0, 1546);
                for (skillSlotIdx = 0; skillSlotIdx < PERSONA_MAX_SKILLS; skillSlotIdx++)
                {
                    if (persona->skills[skillSlotIdx] == PERSONA_SKILL_SLOT_EMPTY)
                    {
                        persona->skills[skillSlotIdx] = skillId;
                        break;
                    }
                }
            }
        }
    }
}

/* Collect the Persona's starting skills: only type-1 learn-table entries with level zero (datPersonaCollectValidSkills).
 * Use the party table (0x20 rows) for party Persona IDs 0xc0..0xdf and the regular table (0x10 rows) otherwise. */
// Provisional name: never ran, 'innate' = the level-0 learn entries of the persona, a guess from the learn table layout
// FUN_00176FB0
void datPersonaCollectInnateSkills(u16 personaId, u16* skills, s32* skillCount)
{
    DatPersonaLearnEntry* skillData;
    s32 validSkills;

    validSkills = 0;
    if (personaId >= PERSONA_PARTY_FIRST && personaId <= PERSONA_PARTY_LAST)
    {
        DatPersonaPartyLearnTable* partyLearn = gDatPersonaPartyLearnTable;
        skillData = partyLearn[personaId - 0xc0].skills;
        datPersonaCollectValidSkills(skillData, skills, &validSkills, 0x20);
    }
    else
    {
        skillData = gDatPersonaLearnTable[personaId].skills;
        datPersonaCollectValidSkills(skillData, skills, &validSkills, 0x10);
    }

    *skillCount = validSkills;
}
#pragma opt_loop_invariants reset


/* Removing this loses datPersonaGetLevelLearnedSkillOrder (MATCH nd0 -> MISMATCH nd84) - measured W161. */
#pragma opt_loop_invariants on
/* Return the zero-based order of the requested skill among preceding type-1, nonzero-level learn entries (party table for
 * ids 0xc0.., else gDatPersonaLearnTable). Assert a match in the first 16 rows (the party scan itself looks through 32).
 * The result screen uses the order to select a Fuuka learned-skill message. */
// FUN_001770D0
s32 datPersonaGetLevelLearnedSkillOrder(u16 personaId, u16 skillId)
{
    DatPersonaLearnEntry* skillData;
    s32 skillIdx;
    s32 skillOrder;

    skillOrder = 0;
    if (personaId >= PERSONA_PARTY_FIRST && personaId <= PERSONA_PARTY_LAST)
    {
        DatPersonaPartyLearnTable* partyLearn = gDatPersonaPartyLearnTable;
        skillData = partyLearn[personaId - 0xc0].skills;
        for (skillIdx = 0; skillIdx < 0x20; skillIdx++)
        {
            if (skillData[skillIdx].level != 0 && skillData[skillIdx].type == 1)
            {
                if (skillId == skillData[skillIdx].skillId)
                {
                    break;
                }
                skillOrder++;
            }
        }

        if (skillIdx >= 0x10 || skillData[skillIdx].type != 1)
        {
            K_Assert(__FILE__, 1829);
        }
    }
    else
    {
        skillData = gDatPersonaLearnTable[personaId].skills;
        for (skillIdx = 0; skillIdx < 0x10; skillIdx++)
        {
            if (skillData[skillIdx].level != 0 && skillData[skillIdx].type == 1)
            {
                if (skillId == skillData[skillIdx].skillId)
                {
                    break;
                }
                skillOrder++;
            }
        }

        if (skillIdx >= 0x10 || skillData[skillIdx].type != 1)
        {
            K_Assert(__FILE__, 1848);
        }
    }

    return skillOrder;
}
#pragma opt_loop_invariants reset

// FUN_00177270
void datPersonaNoOp(void)
{
    return;
}


/* Removing this loses func_00177280 (MATCH nd0 -> MISMATCH nd26) and 2 more - measured W161. */
#pragma opt_loop_invariants on
// FUN_00177280
s16 datGetAcademicLevel(s16 academicPoint)
{
    s16 idx;

    for (idx = 5; ; idx--)
    {
        if (academicLevelThreshold[idx] <= academicPoint)
        {
            return idx + 1;
        }
    }
}

// FUN_001772f0
s16 datGetCharmLevel(s16 charmPoint)
{
    s16 idx;

    for (idx = 5; ; idx--)
    {
        if (charmLevelThreshold[idx] <= charmPoint)
        {
            return idx + 1;
        }
    }
}

// FUN_00177360
s16 datGetCourageLevel(s16 couragePoint)
{
    s16 idx;

    for (idx = 5; ; idx--)
    {
        if (courageLevelThreshold[idx] <= couragePoint)
        {
            return idx + 1;
        }
    }
}
#pragma opt_loop_invariants off

// FUN_001773D0
void datPersonaClearHeroName(void)
{
    gDatNameWork.firstName[0] = 0;
    gDatNameWork.secondName[0] = 0;
    gDatNameWork.fullName[0] = 0;
    datSetHeroNameParts("", "");
}
/* Removing this loses func_00177410 (MATCH nd0 -> MISMATCH nd89) - measured W161. */
#pragma opt_loop_invariants on
/* Stores the hero's two name parts (first, second; up to 0x12 characters each) into gGlobalWork.heroName and rebuilds
 * the display names. */
// FUN_00177410
void datSetHeroNameParts(const char* first, const char* second)
{
    s32 index;
    s8 value;

    memset(gGlobalWork.heroName, 0, 0x24);
    index = 0;

    for (; index < 0x12; index = index + 1)
    {
        value = first[index];
        if (value == '\0')
        {
            break;
        }
        gGlobalWork.heroName[index] = value;
    }

    index = 0;
    for (; index < 0x12; index = index + 1)
    {
        value = second[index];
        if (value == '\0')
        {
            break;
        }
        gGlobalWork.heroName[index + 0x12] = value;
    }

    datBuildPersonaDisplayName();
}
#pragma opt_loop_invariants off
// FUN_001774E0


void datBuildPersonaDisplayName(void)



{

  memset(gDatNameWork.firstName, 0, 0x12);

  memset(gDatNameWork.secondName, 0, 0x12);

  memset(gDatNameWork.fullName, 0, 0x24);

  memcpy(gDatNameWork.firstName, gGlobalWork.heroName, 0x12);

  memcpy(gDatNameWork.secondName, &gGlobalWork.heroName[0x12], 0x12);

  sprintf(gDatNameWork.fullName, sDatNameFormat, gDatNameWork.secondName, gDatNameWork.firstName);

  return;

}
static const char *const sDatPcFullNames[104] = // 005e35e0
{
    "Metis",
    "Main Char",
    "Yukari Takeba",
    "Aigis",
    "Mitsuru Kirijo",
    "Junpei Iori",
    "Fuuka Yamagishi",
    "Akihiko Sanada",
    "Ken Amada",
    "Shinjiro Aragaki",
    "Koromaru",
    "Shuji Ikutsuki",
    "Pharos",
    "Ryoji Mochizuki",
    "Takeharu Kirijo",
    "Takaya",
    "Jin",
    "Chidori",
    "Natsuki Moriyama",
    "Bully Girl",
    "Bully Girl",
    "Bully Girl",
    "Punk",
    "Punk",
    "Punk",
    "Punk",
    "Kazushi Miyamoto",
    "Yuko Nishiwaki",
    "Track Team",
    "Track Team",
    "Kendo Team",
    "Kendo Team",
    "Kendo Team",
    "Swim Team",
    "Swim Team",
    "Swim Team",
    "Other School's Athlete",
    "Other School's Athlete",
    "Other School's Athlete",
    "Other School's Athlete",
    "Other School's Athlete",
    "Other School's Athlete",
    "Other School's Athlete",
    "Other School's Athlete",
    "Keisuke Hiraga",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Music Club",
    "Art Club",
    "Art Club",
    "Art Club",
    "Photography Club",
    "Hidetoshi Odagiri",
    "Chihiro Fushimi",
    "Student Council",
    "Student Council",
    "Kenji Tomochika",
    "Bebe",
    "Mamoru Hayase",
    "Bunkichi",
    "Maiko",
    "Mitsuko",
    "Maya",
    "Punk",
    "President Tanaka",
    "Nozomi Suemitsu",
    "Not Used",
    "Not Used",
    "Not Used",
    "Monk",
    "Not Used",
    "Not Used",
    "Akinari Kamiki",
    "Male Teacher",
    "Male Teacher",
    "Male Teacher",
    "Male Teacher",
    "Ms. Toriumi",
    "Male Teacher",
    "Male Teacher",
    "Male Teacher",
    "Female Teacher",
    "Female Teacher",
    "Health Teacher",
    "Student Shop",
    "Lottery Stand",
    "Officer Kurosawa",
    "Accessory Shop",
    "Antique Shop",
    "Pharmacy",
    "Igor",
    "Elizabeth",
};

/* Full name text of a party member or the hero.
 * In the Journey the hero's gDatNameWork.fullName, a party member's sDatPcFullNames[pcId]; scenario mode swaps to its
 * own table. */
// FUN_001775A0
const char* datPersonaGetFullName(s16 pcId)
{
    const char* result;
    s32 mode;

    mode = datGetScenarioMode();
    if (mode == 0)
    {
        if (pcId == PC_HERO)
        {
            result = gDatNameWork.fullName;
        }
        else
        {
            result = sDatPcFullNames[pcId];
        }
        return result;
    }
    else
    {
        if (pcId == PC_HERO)
        {
            result = sDatPcFullNames[3];
        }
        else if (pcId == PC_SHINJIRO_OR_METIS)
        {
            result = sDatPcFullNames[0];
        }
        else
        {
            result = sDatPcFullNames[pcId];
        }
    }
    return result;
}
static const char *const sDatPcFamilyNames[12] = // 005e3790
{
    "Metis",
    "Main Char",
    "Takeba",
    "Aigis",
    "Kirijo",
    "Iori",
    "Yamagishi",
    "Sanada",
    "Amada",
    "Aragaki",
    "Koromaru",
    0,
};

/* Family name text of a party member (the hero's first-entered name).
 * Hero gDatNameWork.firstName, party sDatPcFamilyNames[pcId] (the tree's own static array name). */
// FUN_00177670
const char* datPersonaGetFamilyName(s16 pcId)
{
    const char* result;
    s32 mode;

    mode = datGetScenarioMode();
    if (mode == 0)
    {
        if (pcId == PC_HERO)
        {
            return gDatNameWork.firstName;
        }
        else if (pcId < PC_MAX)
        {
            result = sDatPcFamilyNames[pcId];
        }
        else
        {
            result = sDatPcFullNames[pcId];
        }
        return result;
    }
    else
    {
        if (pcId == PC_HERO)
        {
            result = sDatPcFamilyNames[3];
        }
        else if (pcId < PC_MAX)
        {
            if (pcId == PC_SHINJIRO_OR_METIS)
            {
                result = sDatPcFamilyNames[0];
            }
            else
            {
                result = sDatPcFamilyNames[pcId];
            }
            return result;
        }
        else
        {
            result = sDatPcFullNames[pcId];
        }
    }
    return result;
}
static const char *const sDatPcGivenNames[12] = // 005e37d0
{
    "Metis",
    "Main Char",
    "Yukari",
    "Aigis",
    "Mitsuru",
    "Junpei",
    "Fuuka",
    "Akihiko",
    "Ken",
    "Shinjiro",
    "Koromaru",
    0,
};

/* Given name text of a party member (the hero's second entered name).
 * Hero gDatNameWork.secondName, party sDatPcGivenNames[pcId]. */
// FUN_00177790
const char* datPersonaGetGivenName(s16 pcId)
{
    const char* result;
    s32 mode;

    mode = datGetScenarioMode();
    if (mode == 0)
    {
        if (pcId == PC_HERO)
        {
            return gDatNameWork.secondName;
        }
        else if (pcId < PC_MAX)
        {
            result = sDatPcGivenNames[pcId];
        }
        else
        {
            result = sDatPcFullNames[pcId];
        }
        return result;
    }
    else
    {
        if (pcId == PC_HERO)
        {
            result = sDatPcGivenNames[3];
        }
        else if (pcId < PC_MAX)
        {
            if (pcId == PC_SHINJIRO_OR_METIS)
            {
                result = sDatPcGivenNames[0];
            }
            else
            {
                result = sDatPcGivenNames[pcId];
            }
            return result;
        }
        else
        {
            result = sDatPcFullNames[pcId];
        }
    }
    return result;
}
/* Name text of a party member as shown in battle messages.
 * Per party id returns the given name (datPersonaGetGivenName) or the family name (datPersonaGetFamilyName): the form
 * of address used in battle messages. */
// FUN_001778B0
const char* datPersonaGetBattleName(s16 pcId)
{
    const char* result;

    switch (pcId)
    {
    case PC_HERO:
        result = datPersonaGetGivenName(pcId);
        break;
    case PC_YUKARI:
        result = datPersonaGetGivenName(pcId);
        break;
    case PC_AIGIS:
        result = datPersonaGetFamilyName(pcId);
        break;
    case PC_MITSURU:
        result = datPersonaGetGivenName(pcId);
        break;
    case PC_JUNPEI:
        result = datPersonaGetGivenName(pcId);
        break;
    case PC_FUUKA:
        result = datPersonaGetGivenName(pcId);
        break;
    case PC_AKIHIKO:
        result = datPersonaGetGivenName(pcId);
        break;
    case PC_KEN:
        result = datPersonaGetGivenName(pcId);
        break;
    case PC_SHINJIRO_OR_METIS:
        result = datPersonaGetGivenName(pcId);
        break;
    case PC_KOROMARU:
        result = datPersonaGetFamilyName(pcId);
        break;
    default:
        result = datPersonaGetFamilyName(pcId);
        break;
    }
    return result;
}


/* measured: opt_loop_invariants hoists the party table and current row; opt_lifetimes gives the two
 * uses of j distinct registers, as retail does for the equipment and flag loops. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_001779A0
void datClearPartySavedEquipments(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        for (j = 0; j < 4; j++) {
            gPartyPcs[i].savedEquipments[j].id = 0;
        }
        for (j = 0; j < 4; j++) {
            gPartyPcs[i].slotFlags[j] = 0;
        }
    }
}
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
/* True when the party member has a saved equipment in a slot.
 * gPcs[pcId].savedEquipments[slot].id != 0. */
// FUN_00177A40
u8 datHasSavedEquipment(u32 pcId, s32 slot)
{
    return gPcs[pcId & 0xffff].savedEquipments[slot].id != 0;
}



















/* Camp/data bridge functions at retail 0x001675B0-0x0016C2F0. */


/* Retail globals shared by the Camp bridge state machines. */
/* Retail accesses these flag words by absolute address. */

/* Data bridge globals initialized by datPsModelLoadTable/datParseItemTblFile. */

/* Unresolved retail helpers. Old-style declarations preserve the mixed-width
 * call ABI recovered from the stripped executable. */

/* These task archive names are addressed absolutely by retail. */

/* Target entry prototypes keep all callbacks visible before their first use. */



/* Work area for the 0x14-byte state task (the first five words overlap the
 * screen work above but carry different meanings). */

/* Work area allocated by h_campFrStatusUpdatePersonaDrawTask for the persona display child. */

/* Work area allocated by h_campFrStatusCreateFrStatusFlashDrawTask (0x1c bytes). */


/* Work area used by h_campTradeUpdateEquipmentSwapDrawTask/h_campTradeDestroyEquipmentSwapDrawTask. */

/* Work area used by h_campTradeUpdateItemDiscardDrawTask/h_campTradeDestroyItemDiscardDrawTask. */

























/* opt_loop_invariants on: baseline nd1045/2096B -> on nd1038/2096B; retained. */

#pragma opt_loop_invariants reset




/* opt_loop_invariants on: baseline nd1082/1628B -> on nd1079/1628B; opt_propagation off nd1070/1600B; stacked nd1045/1596B; retained. */

#pragma opt_propagation reset
#pragma opt_loop_invariants reset
/* Existing lifetime/propagation scope: baseline nd555/812B; single probes nd552/812B and nd552/808B; stacked probe nd551/808B; retained. */

/* opt_lifetimes on and opt_propagation off are both active for this draw helper. */

#pragma opt_propagation reset
#pragma opt_lifetimes reset
/* opt_lifetimes on: baseline nd1098/1576B -> on nd1087/1576B; propagation off nd1093/1576B; stacked nd1099/1576B; lifetimes retained. */



/* opt_lifetimes on: baseline nd1526/2180B -> on nd1518/2180B; retained. */

/* opt_propagation off: baseline nd1935/2576B -> off nd1912/2464B; retained. */
