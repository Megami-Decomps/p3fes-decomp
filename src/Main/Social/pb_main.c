#include "Main/Social/sfl_res.h"
#include "rw/std/stdlib.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/Battle/Result/br_friend.h"
#include "Main/g_data.h"
#include "Main/datSkill.h"
#include "Main/Social/sfl_psel.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Main/Social/pb_main.h"
#include "Battle/battle.h"
#include "libc.h"
#include "GameIds/skillIds.h"









typedef struct PbPersonaEvent {
    u16 flags; // 0x00
    u16 pcId;  // 0x02: retail converts it for every s16 parameter (lh), one conversion shared by a double use
} PbPersonaEvent;

void func_001fc980(PbPersonaEvent* event, u16* result, s32* count);
void func_001fce20(u8* persona, u16* skills, s32 count);

static const f32 sPbLevelDiffRates[21] = // 00684d70
{
    0.021f, 0.024f, 0.03f, 0.039f, 0.048f, 0.06f, 0.078f, 0.096f,
    0.12f, 0.15f, 0.3f, 0.36f, 0.396f, 0.435f, 0.48f, 0.528f,
    0.579f, 0.639f, 0.702f, 0.771f, 0.849f,
};




/* Removing this loses brRewardHasEntry (MATCH nd0 -> MISMATCH nd57) - measured W161. */





#define datCreateEquipmentPlain datCreateEquipmentPlain
#define datSetEquipmentRecord datSetEquipmentRecord
#define FUN_0016da50 datSetEquipmentIdx
#undef datCreateEquipmentPlain
#undef datSetEquipmentRecord
#undef FUN_0016da50




/* Removing this loses func_001fb4b0 (MATCH nd0 -> MISMATCH nd118) - measured W161. */




/* Removing this loses FUN_001fc230 (MATCH nd0 -> MISMATCH nd78) - measured W161. */

// Retail uses separate 12-entry effect/skill result arrays and passes their counts to the selected dispatcher.
// FUN_001FC720


u32 func_001fc720(u8* event)
{
    s32 in_v1;
    s32 in_s0;
    u32 result;
    u16 effectResults[12];
    u32 skillResults[12];
    s32 effectCount;
    s32 skillCount;

    if (in_v1 / 3 < in_v1)
        return 0;

    if ((~*(u16*)event & 4) == 0)
        K_Assert("pb_main.c", 0xaa);

    func_001fc980((PbPersonaEvent*)event, effectResults, &effectCount);
    func_001fcb30(event, skillResults, &skillCount);
    if (in_s0 <= in_s0 * 30 / 100 && skillCount != 0)
    {
        func_001fd350(event, skillResults, skillCount);
        result = 1;
    }
    else if (effectCount != 0)
    {
        func_001fce20(event, effectResults, effectCount);
        result = 1;
    }
    else if (in_s0 >= in_s0 * 30 / 100 && skillCount != 0)
    {
        func_001fd350(event, skillResults, skillCount);
        result = 1;
    }
    else
    {
        result = 0;
    }

    return result;
}
/* Adds friend experience to a party member from an enemy's experience value (scaled by the level difference,
 * -10..+10, at least 1). */
// FUN_001FC870

int func_001fc870(u8* event, void* target)
{
    PbPersonaEvent* ev;
    DatUnit* unit;
    s32 raw;
    s32 delta;
    s32 level;
    s32 half;
    s32 index;
    f32 amount;

    ev = (PbPersonaEvent*)event;
    unit = (DatUnit*)target;
    raw = datCalcGetEnemyExperience(unit);
    amount = (f32)(u32)raw;

    level = datPersonaGetLevelByPcId(ev->pcId) & 0xff;
    delta = unit->level - level;
    if (delta < -10)
        delta = -10;
    if (delta > 10)
        delta = 10;

    index = delta + 10;
    amount *= sPbLevelDiffRates[index];
    if (amount < 1.0f)
        amount = 1.0f;
    brfAddFriendExperience(ev->pcId, (s32)amount);
    return (s32)amount;
}
/* Collects the party member's usable HP-restoring skills (Dia family). */
// FUN_001FC980


void func_001fc980(PbPersonaEvent* event, u16* result, s32* count)
{
    DatPersonaWork* persona;
    u16* skills;
    s32 skillCount;
    u16 skill;
    u32 resultCount;
    s32 i;
    s32 hp;
    u32 sp;
    u32 status;

    persona = datPersonaGetByPcId(event->pcId);
    skills = datPersonaGetSkills(persona);
    skillCount = datPersonaCountValidSkills(persona);
    resultCount = 0;
    for (i = 0; i < skillCount; i++)
    {
        skill = skills[i];
        if (datCalcIsSkillUsableInCamp(skill) == 0)
            continue;
        if (datGetPcSkillUsability(event->pcId, skill) != 0)
            continue;
        switch (skill)
        {
        case SKILL_DIA:
        case SKILL_DIARAMA:
        case SKILL_DIARAHAN:
            FUN_0017be10(event->pcId, event->pcId, skill, 0,
                         &hp, &sp, &status);
            printf("hp:%d, sp:%d, bad:%x \n", hp, sp, status);
            if (hp > 0 && datGetSkillKind(skill) == 0)
            {
                result[resultCount] = skill;
                resultCount++;
            }
            break;
        default:
            continue;
        }
    }
    *count = resultCount;
    printf("num_skill : %d\n", resultCount);
}
/* Collects the party member's skill cards that would restore HP. */
// FUN_001FCB30
void func_001fcb30(u8* event, u32* result, s32* count)
{
    PbPersonaEvent* ev;
    DatCalcSkillCard* entry;
    s32 i;
    s32 resultCount;
    s32 hp;
    u32 sp;
    u32 status;
    u32 skill;
    s32 cardSkill;

    ev = (PbPersonaEvent*)event;
    resultCount = 0;
    for (i = 0; i < 0xc; i++)
    {
        if (datGetItemSlotValue(ev->pcId, i) == 0)
            continue;
        skill = datGetItemSlotId(ev->pcId, i);
        entry = (DatCalcSkillCard*)datGetSkillCardRecord((s16)skill);
        if (datIsSkillUsableInCamp(entry->skillId) == 0)
            continue;
        /* Copied to an int local as func_001fd350 does: retail loads it (0x001fcbdc) before it copies the second argument. */
        cardSkill = entry->skillId;
        FUN_0017be10(ev->pcId, ev->pcId, cardSkill, 1, &hp, &sp, &status);
        printf("hp:%d, sp:%d, bad:%x \n", hp, sp, status);
        if (hp > 0)
        {
            switch (skill)
            {
            case 0xfa1:
            case 0xfa2:
                result[resultCount] = datGetItemSlotId(ev->pcId, i);
                resultCount++;
                break;
            }
        }
    }
    *count = resultCount;
    printf("num_item : %d\n", resultCount);
}


/* Uses a skill card on a party member and consumes one copy. */
// FUN_001FCCC0
void func_001fccc0(u8* src, u8* dst, u32 skillId)
{
    PbPersonaEvent* srcEvent;
    PbPersonaEvent* dstEvent;
    u16 skill;
    DatCalcSkillCard* entry;
    s32 i;
    s16 currentSkill;

    srcEvent = (PbPersonaEvent*)src;
    dstEvent = (PbPersonaEvent*)dst;
    entry = (DatCalcSkillCard*)datGetSkillCardRecord((s16)skillId);
    skill = entry->skillId;
    if (datIsSkillUsableInCamp(skill) == 0)
        K_Assert("pb_main.c", 0x23a);

    datApplyPcSkill(dstEvent->pcId, srcEvent->pcId, skill, 1);
    for (i = 0; i < 0xc; i++) {
        currentSkill = datGetItemSlotValue(srcEvent->pcId, (s16)i);
        if (currentSkill != 0) {
            if (skillId == (u32)(datGetItemSlotId(srcEvent->pcId, (s16)i) & 0xffff))
                break;
        }
    }
    if (i >= 0xc)
        K_Assert("pb_main.c", 0x249);
    currentSkill = datGetItemSlotValue(srcEvent->pcId, (s16)i);
    datSetItemSlotValue(srcEvent->pcId, i, currentSkill - 1);
}

/* Uses a skill on the persona's own unit and pays its cost out of HP or SP (the type from datGetPcSkillCostType). */
static inline void pbUseHealSkill(u8* persona, u16 skillId)
{
    PbPersonaEvent* ev;
    s32 cost;
    s32 value;

    ev = (PbPersonaEvent*)persona;
    if (datGetPcSkillUsability(ev->pcId, skillId) != 0)
        K_Assert("pb_main.c", 0x215);
    cost = datGetPcSkillCost(ev->pcId, skillId);
    datApplyPcSkill(ev->pcId, ev->pcId, skillId, 0);
    switch (datGetPcSkillCostType(ev->pcId, skillId))
    {
    case 1:
        value = datGetHp(ev->pcId) - cost;
        datSetHp(ev->pcId, value);
        break;
    case 2:
        value = datGetSp(ev->pcId) - cost;
        datSetSp(ev->pcId, value);
        break;
    }
}

/* Picks the skill to use from the usable ones: a single skill directly; otherwise the non-healing skill whose result
 * comes closest to full HP, or the first healing skill while that result stays at or under 80% of the maximum.
 * measured: func_001fce20 4 edits -> 0 with opt_propagation off and the bestSkill pointer (retail forms &other[best] with
 * its own addiu at 0x001FD0D8 before the load, as its twin func_001fd350 does for &gap[i]). */
#pragma push
#pragma opt_propagation off
/* Chooses and casts the best HP-restoring skill. */
// FUN_001FCE20
void func_001fce20(u8* persona, u16* skills, s32 count)
{
    s32 hp;
    s32 heal;
    u32 sp;
    u32 status;
    s32 gap[8];
    u16 other[8];
    u16 healing[8];
    s32 i;
    u16 skill;
    s32 otherCount;
    PbPersonaEvent* ev;
    u16* bestSkill;
    s32 best;
    s32 healingCount;
    s32 maxHp;
    s32 bestGap;

    ev = (PbPersonaEvent*)persona;
    if (count == 0)
        K_Assert("pb_main.c", 0x29b);
    if (count == 1)
    {
        pbUseHealSkill(persona, skills[0]);
        return;
    }
    hp = datCalcGetHp((DatUnit*)persona);
    maxHp = datCalcGetMaxHp((DatUnit*)persona);
    otherCount = 0;
    healingCount = 0;
    for (i = 0; i < count; i++)
    {
        skill = skills[i];
        if (FUN_0017c070(skill) != 0)
        {
            healing[healingCount] = skill;
            healingCount++;
        }
        else
        {
            other[otherCount] = skill;
            otherCount++;
        }
    }
    for (i = 0; i < otherCount; i++)
    {
        skill = other[i];
        FUN_0017be10(ev->pcId, ev->pcId, skill, 0, &heal, &sp, &status);
        gap[i] = hp + heal - maxHp;
    }
    bestGap = abs(gap[0]);
    best = 0;
    for (i = 1; i < otherCount; i++)
    {
        if (abs(gap[i]) < bestGap)
        {
            best = i;
            bestGap = abs(gap[i]);
        }
    }
    bestSkill = &other[best];
    skill = *bestSkill;
    FUN_0017be10(ev->pcId, ev->pcId, skill, 0, &heal, &sp, &status);
    heal += hp;
    if (heal <= maxHp * 0x50 / 100 && healingCount != 0)
        pbUseHealSkill(persona, healing[0]);
    else
        pbUseHealSkill(persona, skill);
}
#pragma opt_propagation reset
#pragma pop
/* measured: func_001fd350 nd 209 -> 0 with opt_propagation off plus the gapEntry pointer (retail forms &gap[i] with a separate addiu before the load). */
#pragma push
#pragma opt_propagation off
/* Chooses and uses the best HP-restoring skill card. */
// FUN_001FD350
void func_001fd350(u8* persona, u32* skills, s32 count)
{
    PbPersonaEvent* ev;
    DatCalcSkillCard* card;
    s32 gap[8];
    u32 other[8];
    u32 healing[8];
    s32 hp;
    s32 maxHp;
    u32 skill;
    s32 i;
    s32 otherCount;
    s32 healingCount;
    s32 best;
    s32 bestGap;
    s32 gapValue;
    s32 heal;
    u32 sp;
    u32 status;
    u16 cardSkill;
    s32* gapEntry;

    ev = (PbPersonaEvent*)persona;
    if (count == 0)
        K_Assert("pb_main.c", 0x2fa);
    if (count == 1)
    {
        func_001fccc0(persona, persona, skills[0]);
        return;
    }
    hp = datCalcGetHp((DatUnit*)persona);
    maxHp = datCalcGetMaxHp((DatUnit*)persona);
    otherCount = 0;
    healingCount = 0;
    for (i = 0; i < count; i++)
    {
        skill = skills[i];
        card = (DatCalcSkillCard*)datGetSkillCardRecord((s16)skill);
        if (FUN_0017c070(card->skillId) != 0)
        {
            healing[healingCount] = skill;
            healingCount++;
        }
        else
        {
            other[otherCount] = skill;
            otherCount++;
        }
    }
    for (i = 0; i < otherCount; i++)
    {
        card = (DatCalcSkillCard*)datGetSkillCardRecord((s16)skills[i]);
        cardSkill = card->skillId;
        FUN_0017be10(ev->pcId, ev->pcId, cardSkill, 1, &heal, &sp, &status);
        gap[i] = hp + heal - maxHp;
    }
    bestGap = abs(gap[0]);
    best = 0;
    for (i = 1; i < otherCount; i++)
    {
        gapEntry = &gap[i];
        gapValue = *gapEntry;
        if (abs(gapValue) < bestGap)
        {
            best = i;
            bestGap = abs(gapValue);
        }
    }
    card = (DatCalcSkillCard*)datGetSkillCardRecord((s16)skills[best]);
    cardSkill = card->skillId;
    FUN_0017be10(ev->pcId, ev->pcId, cardSkill, 1, &heal, &sp, &status);
    heal += hp;
    if (heal <= maxHp * 0x50 / 100 && healingCount != 0)
        func_001fccc0(persona, persona, healing[0]);
    else
        func_001fccc0(persona, persona, other[best]);
}
#pragma pop
