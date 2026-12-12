#include "Main/Battle/Result/br_data.h"
#include "include_asm.h"




// TODO


#include "Main/Social/sfl_res.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/g_data.h"
#include "Main/Social/sfl_psel.h"
#include "Main/Battle/Data/datEquipment.h"
#include "rw/rprandom.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Social/pb_main.h"
#include "Battle/battle.h"
#include "libc.h"
#include "pcId.h"










extern DatPersonaWork* datPersonaGetHeroPersonaById(s16 personaId);

extern u8* gBrGiftItemPool;
/* Packed lottery rows, terminated by an entry with id, skill and chance all zero. */
typedef struct BrDataSkillLottery {
    u16 personaId;
    u16 itemId;
    u8 chance;
    u8 pad_0005;
} BrDataSkillLottery;
typedef char BrDataSkillLotterySizeCheck[sizeof(BrDataSkillLottery) == 6 ? 1 : -1];
extern const BrDataSkillLottery* gBrGiftItemLottery;

extern const f32* gBrExpRateByLevelDiff;



/* W389 measured brRewardCupCardIsUseful opt_lifetimes on: nd 471 -> 465; object 1212/1216 -> 1212/1216. */

/* Removing this loses brRewardHasEntry (MATCH nd0 -> MISMATCH nd57) - measured W161. */




/* W389 measured brfAddFriendExperience opt_propagation off: nd 318 -> 317; object 572/576 -> 572/576. */
#define datCreateEquipmentPlain datCreateEquipmentPlain
#define datSetEquipmentRecord datSetEquipmentRecord
#define FUN_0016da50 datSetEquipmentIdx
#undef datCreateEquipmentPlain
#undef datSetEquipmentRecord
#undef FUN_0016da50


/* W389 measured brfEvolvePartyPersonaCommand opt_common_subs off: nd 325 -> 303; object 652/656 -> 656/656. */


/* Collect up to 8 skill ids the persona will still learn (learn-table entries above its level up to 99 that it does
 * not know), count in *outputCount; party personas use the party learn table (id - 0xc0), the others the normal one. */
// FUN_001FB1F0
void brDataGetUpcomingSkills(DatPersonaWork* persona, u16* output, s32* outputCount)
{
    u16* skills;
    s32 skillCount;
    DatPersonaLearnEntry* entries;
    DatPersonaLearnEntry* current;
    s32 firstIndex;
    s32 indexCount;
    s32 i;
    s32 outputSize;
    s32 j;

    skills = datPersonaGetSkills(persona);
    skillCount = datPersonaCountValidSkills(persona);
    if (datPersonaIsPartyPersona(persona) != 0)
    {
        BrDataPartyLearnTable* partyLearn = gDatPersonaPartyLearnTable;
        entries = partyLearn[persona->id - 0xc0].skills;
        brDataFindLearnRange(entries, 0x20, persona->level,
                      99 - persona->level, &firstIndex, &indexCount);
    }
    else
    {
        const DatPersonaTableEntry* personaInfo = gPersonaTable;
        entries = gDatPersonaLearnTable[persona->id].skills;
        brDataFindLearnRange(entries, 0x10,
                      persona->level - personaInfo[persona->id].baseLevel,
                      99 - persona->level, &firstIndex, &indexCount);
    }

    current = &entries[firstIndex];
    outputSize = 0;
    for (i = 0; i < indexCount; i++, current++)
    {
        switch (current->type)
        {
        case 1:
            j = 0;
            while (j < skillCount)
            {
                if (current->skillId == skills[j])
                    break;
                j++;
            }
            if (j == skillCount)
            {
                K_ASSERT(outputSize < 8, 0x5b);
                output[outputSize] = current->skillId;
                outputSize++;
            }
            break;
        }
        if (outputSize == 8)
            break;
    }
    *outputCount = outputSize;
}

#pragma optimization_level 2
#pragma opt_loop_invariants on
/* In a level-sorted preset table, write the first index and count for levels in (lowerBound, lowerBound + range],
 * or two zeros if empty. Four zero equipment IDs terminate the scan regardless of level. */
// Provisional name: 'Range' = first index + count of presets whose level lies in (lower, lower+range]; ran once (date 5/10)
// FUN_001FB3F0
void brDataFindEquipmentPresetRange(const BrDataEquipmentPreset* entries, s32 lowerBound, s32 range,
                   s32* firstIndex, s32* indexCount)
{
    s32 first;
    s32 last;
    s32 foundStart;
    s32 upperBound;
    s32 i;
    const BrDataEquipmentPreset* entry;

    upperBound = lowerBound + range;
    foundStart = 0;
    i = 0;
    while (1)
    {
        entry = &entries[i];
        if (entry->equipmentIds[0] == 0 && entry->equipmentIds[1] == 0 &&
            entry->equipmentIds[2] == 0 && entry->equipmentIds[3] == 0)
        {
            break;
        }
        if (lowerBound < (s32)entry->level && (s32)entry->level <= upperBound)
        {
            if (!foundStart)
            {
                first = i;
                foundStart = 1;
            }
            last = i;
        }
        i = i + 1;
    }
    if (foundStart)
    {
        *firstIndex = first;
        *indexCount = (last + 1) - first;
    }
    else
    {
        *firstIndex = 0;
        *indexCount = 0;
    }
}
#pragma opt_loop_invariants off
#pragma optimization_level 2
#pragma opt_loop_invariants on
/* Scan level-sorted entries up to capacity or type 0. Write the number of rows in (lowerBound, lowerBound + range]
 * to *indexCount. Even if the count is zero, set *firstIndex to the index of the first row above lowerBound, or
 * zero if none exists. */
// Provisional name: 'Range' = first index + count of learn entries whose level lies in (lower, lower+range] (note: the in-tree comment says [lower, lower+range))
// FUN_001FB4B0
void brDataFindLearnRange(DatPersonaLearnEntry* entries, s32 capacity, s32 lowerBound,
                   s32 range, s32* firstIndex, s32* indexCount)
{
    s32 upperBound;
    s32 i;
    s32 first;
    s32 last;
    s32 foundStart;
    s32 foundRange;
    u32 value;
    DatPersonaLearnEntry* entry;

    upperBound = lowerBound + range;
    first = 0;
    foundStart = 0;
    foundRange = 0;
    i = 0;
    while (i < capacity)
    {
        entry = &entries[i];
        if (entry->type == 0)
        {
            break;
        }
        value = entry->level;
        if (lowerBound < (s32)value)
        {
            if (!foundStart)
            {
                foundStart = 1;
                first = i;
                last = i;
            }
            if ((s32)value <= upperBound)
            {
                foundRange = 1;
                last = i;
            }
        }
        i = i + 1;
    }
    if (foundRange)
    {
        *firstIndex = first;
        *indexCount = (last + 1) - first;
    }
    else
    {
        *firstIndex = first;
        *indexCount = 0;
    }
}
#pragma opt_loop_invariants off
#pragma optimization_level 3
typedef struct BrDataPersonaEvolution {
    u16 from;
    u16 to;
    u8 chance;
    u8 pad_0005;
} BrDataPersonaEvolution;
typedef char BrDataPersonaEvolution_size_must_be_6[sizeof(BrDataPersonaEvolution) == 6 ? 1 : -1];

extern const BrDataPersonaEvolution* sBrDataPersonaEvolutions;
extern const u16* sBrDataPersonaFallbacks;

/* measured: brDataChooseShiftPersona nd 756 -> 0 with level 2, loop invariants and lifetimes. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Pick the persona a birth/shift entry turns into (evolution list check).
 * Walks the evolution table (BrDataPersonaEvolution) for the entry's persona against the player level and owned
 * personas and returns the persona id to shift to. */
// Provisional name: never ran; the retail strings say 'shift' ('get shift id:%x') while the tree's table is called an evolution table: the function rolls the evolution table first, then falls back to a random unowned persona within +10 levels of the base: it is not only an evolution
// FUN_001FB560
u16 brDataChooseShiftPersona(s16 entryId)
{
    enum { EVOLUTION_SELECTED = 1 };
    u16 candidates[256];
    u16 ownedPersonas[16];
    const BrDataPersonaEvolution* evolution;
    const DatPersonaTableEntry* definition;
    const u16* fallback;
    s32 i;
    s32 owned;
    s32 ownedCount;
    s32 candidateCount;
    s32 evolutionCount;
    s32 firstEvolution;
    u32 status;
    u32 evolvedId;
    s32 playerLevel;
    s32 baseLevel;
    u16 personaId;

    personaId = entryId;
    printf("get shift id:%x\n", personaId);
    playerLevel = datLevelFromExp(datGetExp(PC_HERO));
    baseLevel = datPersonaGetHeroPersonaById(entryId)->level;
    ownedCount = datPersonaCountHeroPersonas();
    for (i = 0; i < ownedCount; ++i) {
        ownedPersonas[i] = datPersonaGetHeroPersona(i)->id;
    }

    printf("check evo list\n");
    firstEvolution = -1;
    evolution = sBrDataPersonaEvolutions;
    evolutionCount = 0;
    i = 0;
    for (;;) {
        if (evolution->from == 0 && evolution->to == 0 && evolution->chance == 0) {
            break;
        }
        if (evolution->from == personaId) {
            if (firstEvolution == -1) {
                firstEvolution = i;
            }
            ++evolutionCount;
        }
        ++i;
        ++evolution;
    }
    printf("evo num : %d\n", evolutionCount);

    status = 0;
    for (i = 0; i < evolutionCount; ++i) {
        evolution = &sBrDataPersonaEvolutions[firstEvolution + i];
        for (owned = 0; owned < ownedCount; ++owned) {
            if (evolution->to == ownedPersonas[owned]) {
                break;
            }
        }
        if (owned >= ownedCount) {
            u32 roll;

            printf("id:%x\n", evolution->to);
            roll = RpRandom() % 100;
            printf("r<p : %d<%d\n", roll, evolution->chance);
            if (roll < evolution->chance) {
                printf("hit\n");
                evolvedId = evolution->to;
                status |= EVOLUTION_SELECTED;
                break;
            }
            printf("through\n");
        }
    }
    if (status & EVOLUTION_SELECTED) {
        s32 requiredLevel;

        printf("lv_dest <= lv_player  : %d <= %d\n", gPersonaTable[evolvedId].baseLevel, playerLevel);
        requiredLevel = gPersonaTable[evolvedId].baseLevel;
        if (requiredLevel <= playerLevel) {
            printf("hit\n");
            return evolution->to;
        }
    }
    printf("through\n");

    printf("search persona\n");
    candidateCount = 0;
    definition = gPersonaTable;
    for (i = 0; i < 256;) {
        if (!(definition->flags & 8) && !(definition->flags & 0x10) &&
            !(definition->flags & 4) && !(definition->flags & 2)) {
            s32 level = definition->baseLevel;

            if (level >= baseLevel && level <= baseLevel + 10 && level <= playerLevel) {
                for (owned = 0; owned < ownedCount; ++owned) {
                    if (i == ownedPersonas[owned]) {
                        break;
                    }
                }
                if (owned >= ownedCount) {
                    candidates[candidateCount++] = i;
                }
            }
        }
        ++i;
        ++definition;
    }
    printf("persona num : %d\n", candidateCount);
    if (candidateCount != 0) {
        u32 choice;

        printf("hit\n");
        printf("list dump\n");
        for (i = 0; i < candidateCount; ++i) {
            printf("[%d]%d\n", i, candidates[i]);
        }
        choice = RpRandom() % candidateCount;
        printf("rand : %d\n", choice);
        return candidates[choice];
    }
    printf("through\n");

    fallback = sBrDataPersonaFallbacks;
    for (i = 0; i < 13;) {
        for (owned = 0; owned < ownedCount; ++owned) {
            if (*fallback == ownedPersonas[owned]) {
                break;
            }
        }
        if (owned >= ownedCount) {
            return *fallback;
        }
        ++i;
        ++fallback;
    }
    K_ASSERT(false, 0x169);
    return 0;
}
#pragma pop
#pragma optimization_level 2
/* measured: brDataRollGiftItem nd 46 -> 0 by hoisting the persona ID from the first scan. */
#pragma push
#pragma opt_loop_invariants on
// FUN_001FBA70
u32 brDataRollGiftItem(s16 personaId)
{
    enum { PERSONA_LOTTERY_SELECTED = 1 };  /* Retail records a hit in bit 0 before the fallback check. */
    const BrDataSkillLottery* cursor;
    const BrDataSkillLottery* entry;
    DatPersonaWork* persona;
    s32 matchCount;
    s32 index;
    s32 firstMatch;
    s32 i;
    u32 selectionFlags;
    u32 roll;
    u32 itemId;
    u32 itemCount;

    persona = datPersonaGetHeroPersonaById(personaId);
    cursor = gBrGiftItemLottery;
    matchCount = 0;
    index = 0;
    firstMatch = -1;
    for (;;) {
        if (cursor->personaId == 0 && cursor->itemId == 0 && cursor->chance == 0)
            break;
        if (cursor->personaId == (u16)personaId) {
            if (firstMatch == -1)
                firstMatch = index;
            matchCount++;
        }
        index++;
        cursor++;
    }
    printf("dpeis num : %d\n", matchCount);
    selectionFlags = 0;
    for (i = 0; i < matchCount; i++) {
        entry = &gBrGiftItemLottery[firstMatch + i];
        printf("id:%x\n", entry->itemId);
        roll = RpRandom() % 100;
        printf("r<p : %d<%d\n", roll, entry->chance);
        if (roll < entry->chance) {
            printf("hit\n");
            itemId = entry->itemId;
            selectionFlags |= PERSONA_LOTTERY_SELECTED;
            break;
        }
        printf("through\n");
    }
    if (selectionFlags & PERSONA_LOTTERY_SELECTED)
        return itemId;

    printf("through\n");
    itemCount = brDataCountGiftItemPool(persona->level);
    printf("item num %d\n", itemCount);
    K_ASSERT(itemCount != 0, 0x1b3);
    roll = RpRandom() % itemCount;
    printf("rand %d\n", roll);
    return brDataGetGiftItemPoolEntry(persona->level, roll)->data;
}

#pragma pop

/* Count the {minVal, maxVal, data} range-table entries (table at gBrGiftItemPool, terminated by an all-zero record)
 * whose range contains the given level; prints each match ('%d <= %d < %d'). */
// Provisional name: never ran; 'pool' wording: counts the {minVal,maxVal,data} entries whose level range contains the persona level and prints '%d <= %d < %d'; the caller prints it as 'item num %d'
// FUN_001fbca0
s32 brDataCountGiftItemPool(u16 id)
{
    BrDataArcanaRangeEntry* entry;
    s32 count;
    s32 target;
    u8 lower;

    count = 0;
    entry = (BrDataArcanaRangeEntry*)gBrGiftItemPool;
    target = id;
    for (;;)
    {
        lower = entry->minVal;
        if (lower == 0 && entry->maxVal == 0 && entry->data == 0)
        {
            break;
        }
        if (target >= lower && target < entry->maxVal)
        {
            printf("%d <= %d < %d\n", lower, target, entry->maxVal);
            count++;
        }
        entry++;
    }
    return count;
}


/* Return the index-th range-table entry whose range contains the given level (asserts when there are fewer). */
// Provisional name: never ran; returns the index-th range entry whose level range holds the persona level (the data field is the gift item id)
// FUN_001fbd50
BrDataArcanaRangeEntry* brDataGetGiftItemPoolEntry(u16 id, s32 index)
{
    BrDataArcanaRangeEntry* entry;
    s32 matchIndex;
    s32 target;

    entry = (BrDataArcanaRangeEntry*)gBrGiftItemPool;
    matchIndex = 0;
    target = id;
    for (;;)
    {
        if (entry->minVal == 0 && entry->maxVal == 0 && entry->data == 0)
        {
            break;
        }
        if (target >= entry->minVal && target < entry->maxVal)
        {
            if (matchIndex == index)
            {
                return entry;
            }
            matchIndex++;
        }
        entry++;
    }
    K_ASSERT(false, 0x1f3);
    return NULL;
}

/* Level-adjusted experience of the battle for the hero.
 * Scales the experience amount by the level difference start -> end over a table (rate steps) honouring
 * gEncountTbl[category].flags and the scale mode. */
// FUN_001FBDF0
s32 brDataAdjustExperience(s32 start, s32 end, s32 amount, s32 category, s32 scaleMode)
{
    u32* flags;
    f32 value;
    f32 factor;
    s32 i;
    s32 result;

    flags = &gEncountTbl[category].flags;
    switch (scaleMode)
    {
    case 1:
        factor = 0.43f;
        break;
    case 2:
        factor = 0.73f;
        break;
    case 3:
        factor = 1.0f;
        break;
    case 4:
        factor = 1.2f;
        break;
    default:
        K_ASSERT(false, 0x21e);
        break;
    }

    if ((*flags & 0x80) != 0)
    {
        result = (s32)((f32)amount * factor);
    }
    else
    {
        f32 rate;
        const f32* rates;
        i = end - start;
        if (i >= 10)
            i = 0x14;
        else if (i < -9)
            i = 0;
        else
            i += 10;
        K_ASSERT(i >= 0 && i < 0x15, 0x20b);
        rates = gBrExpRateByLevelDiff;
        rate = rates[i];
        value = (f32)amount * rate;
        result = (s32)(factor * value);
    }
    if (result > 0xffff)
        result = 0xffff;
    return result;
}
/* Level-adjusted experience of the battle for a persona, boosted by Growth skills.
 * Like brDataAdjustExperience for a persona level with the growth skills (enum GROWTH_1..3 = 0x229..0x22b) boosting
 * the rate. */
// Provisional name: never ran; 'Adjust' = the 68-line level/growth-skill scaling (sibling of brDataAdjustExperience)
// FUN_001FBFA0
s32 brDataAdjustPersonaExperience(s32 personaLevel, s32 enemyLevel, s32 amount, u16 growthSkill, s32 category, s32 scaleMode)
{
    enum { GROWTH_1 = 0x229, GROWTH_2, GROWTH_3 };
    const BtlEncountTable* entry;
    s32 levelDifference;
    s32 rateIndex;
    const f32* rates;
    f32 growthRate;
    f32 battleRate;
    f32 rate;
    f32 value;
    s32 result;

    entry = &gEncountTbl[category];
    levelDifference = enemyLevel - personaLevel;
    if (levelDifference >= 10) {
        rateIndex = 20;
    } else if (levelDifference < -9) {
        rateIndex = 0;
    } else {
        rateIndex = levelDifference + 10;
    }
    K_ASSERT(rateIndex >= 0 && rateIndex < 21, 0x20b);
    rates = gBrExpRateByLevelDiff;
    rate = rates[rateIndex];
    growthRate = 0.0f;
    switch (growthSkill) {
    case GROWTH_3:
        growthRate = 1.0f;
        break;
    case GROWTH_2:
        growthRate = 0.5f;
        break;
    case GROWTH_1:
        growthRate = 0.25f;
        break;
    default:
        K_ASSERT(false, 0x243);
        break;
    }
    switch (scaleMode) {
    case 1:
        battleRate = 0.43f;
        break;
    case 2:
        battleRate = 0.73f;
        break;
    case 3:
        battleRate = 1.0f;
        break;
    case 4:
        battleRate = 1.2f;
        break;
    default:
        K_ASSERT(false, 0x24e);
        break;
    }
    if ((entry->flags & BTLENCOUNT_FLAG_IGNORE_EXP_LEVEL_DIFFERENCE) != 0) {
        value = (f32)amount * growthRate;
        result = (s32)(battleRate * value);
    } else {
        value = growthRate * ((f32)amount * rate);
        result = (s32)(battleRate * value);
    }
    if (result > 0xffff)
        result = 0xffff;
    return result;
}

// Provisional name: called at game initialisation with 0x18; 'start exp' reading
// FUN_001FC1F0


void brDataGiveHeroStartExp(void)
{
    DatPersonaWork* persona;

    persona = datPersonaGetByPcId(PC_HERO);
    datPersonaAddExp(persona, 0x18);
}
#pragma optimization_level 2
/* Removing this loses brDataHasUpcomingSkill (MATCH nd0 -> MISMATCH nd78) - measured W161. */
#pragma opt_loop_invariants on
/* True when the persona has a skill left to learn above its level (the same learn-table scan as brDataGetUpcomingSkills). */
// FUN_001FC230
u32 brDataHasUpcomingSkill(DatPersonaWork* persona)
{
    u16* skills;
    s32 count;
    DatPersonaLearnEntry* entries;
    DatPersonaLearnEntry* current;
    s32 firstIndex;
    s32 indexCount;
    s32 i;
    s32 j;

    skills = datPersonaGetSkills(persona);
    count = datPersonaCountValidSkills(persona);
    if (datPersonaIsPartyPersona(persona) != 0)
    {
        BrDataPartyLearnTable* partyLearn = gDatPersonaPartyLearnTable;
        entries = partyLearn[persona->id - 0xc0].skills;
        brDataFindLearnRange(entries, 0x20, persona->level,
                      99 - persona->level, &firstIndex, &indexCount);
    }
    else
    {
        const DatPersonaTableEntry* personaInfo = gPersonaTable;
        entries = gDatPersonaLearnTable[persona->id].skills;
        brDataFindLearnRange(entries, 0x10,
                      persona->level - personaInfo[persona->id].baseLevel,
                      99 - persona->level, &firstIndex, &indexCount);
    }

    current = &entries[firstIndex];
    for (i = 0; i < indexCount; i++, current++)
    {
        if (current->type == 1)
        {
            j = 0;
            while (j < count)
            {
                if (current->skillId == skills[j])
                    break;
                j++;
            }
            if (j == count)
                break;
        }
    }
    return i < indexCount;
}
/* Level at which the persona learns its next unknown skill (the level of the first unknown learn-table entry; plus
 * the persona's base level for non-party personas). */
// FUN_001FC3C0
u32 brDataGetNextSkillLevel(DatPersonaWork* persona)
{
    u16* skills;
    s32 count;
    DatPersonaLearnEntry* entries;
    DatPersonaLearnEntry* current;
    s32 firstIndex;
    s32 indexCount;
    s32 i;
    s32 j;
    u32 result;

    skills = datPersonaGetSkills(persona);
    count = datPersonaCountValidSkills(persona);
    if (datPersonaIsPartyPersona(persona) != 0)
    {
        BrDataPartyLearnTable* partyLearn = gDatPersonaPartyLearnTable;
        entries = partyLearn[persona->id - 0xc0].skills;
        brDataFindLearnRange(entries, 0x20, persona->level,
                      99 - persona->level, &firstIndex, &indexCount);
    }
    else
    {
        const DatPersonaTableEntry* personaInfo = gPersonaTable;
        entries = gDatPersonaLearnTable[persona->id].skills;
        brDataFindLearnRange(entries, 0x10,
                      persona->level - personaInfo[persona->id].baseLevel,
                      99 - persona->level, &firstIndex, &indexCount);
    }

    current = &entries[firstIndex];
    for (i = 0; i < indexCount; i++, current++)
    {
        if (current->type == 1)
        {
            j = 0;
            while (j < count)
            {
                if (current->skillId == skills[j])
                    break;
                j++;
            }
            if (j == count)
                break;
        }
    }

    if (datPersonaIsPartyPersona(persona) != 0)
    {
        result = current->level;
    }
    else
    {
        const DatPersonaTableEntry* personaInfo = gPersonaTable;
        result = current->level + personaInfo[persona->id].baseLevel;
    }
    return result;
}
#pragma opt_loop_invariants reset

/* One simulated hit between two field combatants: damage = datCalcCalcDamage with the attacker's attack skill, enemy
 * attackers x0.5 with a 20% chance of 0, party attackers x1.5 with a 20% chance of x3 (RpRandom() % 500 < 100); the
 * HP is applied, a dead target gets the Dead status (Poison cleared) and a party attacker's kill calls func_001fc870. */
// Provisional name: The return value is a separate kill follow-up result (0x001fc870); the two sides have different damage scaling that the name does not describe
// FUN_001FC590
u32 brDataApplyFieldAutoAttack(DatUnit* unit, DatUnit* target)
{
    u32 result = 0;
    s32 damage;
    u32 criticalDamage;
    u16 skill;

    skill = datCalcGetAttackSkillId(unit);
    damage = datCalcCalcDamage(skill, unit, target, 1, 1, 1, 0, DAT_DAMAGE_CHANNEL_HP);
    if ((unit->flags & UNIT_FLAG_ENEMY) != 0)
    {
        damage = (s32)((f32)damage * 0.5f);
        criticalDamage = RpRandom();
        if ((u32)(criticalDamage % 500) < 100)
            damage = 0;
    }
    else
    {
        damage = (s32)((f32)damage * 1.5f);
        criticalDamage = RpRandom();
        if ((u32)(criticalDamage % 500) < 100)
            damage *= 3;
    }

    datCalcAddHp(target, damage);
    if (datCalcIsDead(target, 0) != 0)
    {
        if ((unit->flags & UNIT_FLAG_ENEMY) == 0)
            result = pbAddFriendExpFromEnemy((u8*)unit, target);
        datCalcClearBadStatus(target, UNIT_BADSTATUS_POISON);
        datCalcSetBadStatus(target, UNIT_BADSTATUS_DEAD);
    }
    return result;
}
