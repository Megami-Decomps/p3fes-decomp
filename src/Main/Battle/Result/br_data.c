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

extern u8* pbGpffffb758;
/* Packed lottery rows, terminated by an entry with id, skill and chance all zero. */
typedef struct BrDataSkillLottery {
    u16 personaId;
    u16 skillId;
    u8 chance;
    u8 reserved;
} BrDataSkillLottery;
typedef char BrDataSkillLotterySizeCheck[sizeof(BrDataSkillLottery) == 6 ? 1 : -1];
extern const BrDataSkillLottery* psGpffffb754;

extern u8* iGpffffb7ac;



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


// FUN_001FB1F0
void func_001fb1f0(DatPersonaWork* persona, u16* output, s32* outputCount)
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
        func_001fb4b0(entries, 0x20, persona->level,
                      99 - persona->level, &firstIndex, &indexCount);
    }
    else
    {
        const DatPersonaTableEntry* personaInfo = gPersonaTable;
        entries = gDatPersonaLearnTable[persona->id].skills;
        func_001fb4b0(entries, 0x10,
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

/* Index range of the equipment presets within a level interval.
 * The same search over BrDataEquipmentPreset rows by level. */
// FUN_001FB3F0
#pragma optimization_level 2
#pragma opt_loop_invariants on
void func_001fb3f0(const BrDataEquipmentPreset* entries, s32 lowerBound, s32 range,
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
/* Index range of the persona skill-learn entries within a level interval.
 * In a level-sorted DatPersonaLearnEntry table finds the first index and the count of entries whose level lies in
 * [lowerBound, lowerBound + range) (outputs firstIndex / indexCount). */
// FUN_001FB4B0
#pragma opt_loop_invariants on
void func_001fb4b0(DatPersonaLearnEntry* entries, s32 capacity, s32 lowerBound,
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
    u8 reserved;
} BrDataPersonaEvolution;
typedef char BrDataPersonaEvolution_size_must_be_6[sizeof(BrDataPersonaEvolution) == 6 ? 1 : -1];

extern const BrDataPersonaEvolution* sBrDataPersonaEvolutions;
extern const u16* sBrDataPersonaFallbacks;

/* measured: FUN_001FB560 nd 756 -> 0 with level 2, loop invariants and lifetimes. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Pick the persona a birth/shift entry turns into (evolution list check).
 * Walks the evolution table (BrDataPersonaEvolution) for the entry's persona against the player level and owned
 * personas and returns the persona id to shift to. */
// FUN_001FB560
u16 func_001fb560(s16 entryId)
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
/* measured: func_001fba70 nd 46 -> 0 by hoisting the persona ID from the first scan. */
#pragma push
#pragma opt_loop_invariants on
// FUN_001FBA70
u32 func_001fba70(s16 personaId)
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
    u32 skillId;
    u32 itemCount;

    persona = datPersonaGetHeroPersonaById(personaId);
    cursor = psGpffffb754;
    matchCount = 0;
    index = 0;
    firstMatch = -1;
    for (;;) {
        if (cursor->personaId == 0 && cursor->skillId == 0 && cursor->chance == 0)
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
        entry = &psGpffffb754[firstMatch + i];
        printf("id:%x\n", entry->skillId);
        roll = RpRandom() % 100;
        printf("r<p : %d<%d\n", roll, entry->chance);
        if (roll < entry->chance) {
            printf("hit\n");
            skillId = entry->skillId;
            selectionFlags |= PERSONA_LOTTERY_SELECTED;
            break;
        }
        printf("through\n");
    }
    if (selectionFlags & PERSONA_LOTTERY_SELECTED)
        return skillId;

    printf("through\n");
    itemCount = func_001fbca0(persona->level);
    printf("item num %d\n", itemCount);
    K_ASSERT(itemCount != 0, 0x1b3);
    roll = RpRandom() % itemCount;
    printf("rand %d\n", roll);
    return func_001fbd50(persona->level, roll)->data;
}

#pragma pop

// FUN_001fbca0
s32 func_001fbca0(u16 id)
{
    BrDataArcanaRangeEntry* entry;
    s32 count;
    s32 target;
    u8 lower;

    count = 0;
    entry = (BrDataArcanaRangeEntry*)pbGpffffb758;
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


// FUN_001fbd50
BrDataArcanaRangeEntry* func_001fbd50(u16 id, s32 index)
{
    BrDataArcanaRangeEntry* entry;
    s32 matchIndex;
    s32 target;

    entry = (BrDataArcanaRangeEntry*)pbGpffffb758;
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
        rates = (const f32*)iGpffffb7ac;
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
// FUN_001FBFA0
s32 func_001fbfa0(s32 personaLevel, s32 enemyLevel, s32 amount, u16 growthSkill, s32 category, s32 scaleMode)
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
    rates = (const f32*)iGpffffb7ac;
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
    if ((entry->flags & 0x80) != 0) {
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

// FUN_001FC1F0


void func_001fc1f0(void)
{
    DatPersonaWork* persona;

    persona = datPersonaGetByPcId(PC_HERO);
    datPersonaAddExp(persona, 0x18);
}
#pragma optimization_level 2
/* Removing this loses FUN_001fc230 (MATCH nd0 -> MISMATCH nd78) - measured W161. */
#pragma opt_loop_invariants on
// FUN_001FC230
u32 func_001fc230(DatPersonaWork* persona)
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
        func_001fb4b0(entries, 0x20, persona->level,
                      99 - persona->level, &firstIndex, &indexCount);
    }
    else
    {
        const DatPersonaTableEntry* personaInfo = gPersonaTable;
        entries = gDatPersonaLearnTable[persona->id].skills;
        func_001fb4b0(entries, 0x10,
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
// FUN_001FC3C0
u32 func_001fc3c0(DatPersonaWork* persona)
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
        func_001fb4b0(entries, 0x20, persona->level,
                      99 - persona->level, &firstIndex, &indexCount);
    }
    else
    {
        const DatPersonaTableEntry* personaInfo = gPersonaTable;
        entries = gDatPersonaLearnTable[persona->id].skills;
        func_001fb4b0(entries, 0x10,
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

// FUN_001FC590
u32 func_001fc590(DatUnit* unit, DatUnit* target)
{
    u32 result = 0;
    s32 damage;
    u32 criticalDamage;
    u16 skill;

    skill = datCalcGetAttackSkillId(unit);
    damage = datCalcCalcDamage(skill, unit, target, 1, 1, 1, 0, 1);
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
