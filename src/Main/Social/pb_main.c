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

void pbCollectHealSkills(PbPersonaEvent* event, u16* result, s32* count);
void pbUseBestHealSkill(u8* persona, u16* skills, s32 count);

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




/* Removing this loses brDataFindLearnRange (MATCH nd0 -> MISMATCH nd118) - measured W161. */




/* Removing this loses brDataHasUpcomingSkill (MATCH nd0 -> MISMATCH nd78) - measured W161. */

// Retail uses separate 12-entry effect/skill result arrays and passes their counts to the selected dispatcher.
/* Field auto-heal decision of a party member (a follower in the field brawl): collects its usable healing skills
 * (pbCollectHealSkills) and healing skill cards (pbCollectHealSkillCards), then uses a card first when its HP is at
 * or below 30 % of the maximum and a card exists, else casts the best skill (pbUseBestHealSkill), else uses the best
 * card (pbUseBestHealSkillCard); returns 1 when it healed and 0 when it had nothing to heal with.
 * The two HP operands of the 30 % tests are not loaded in the current source, so the rule rests on the shape of the
 * tests and the traced behaviour. */
// FUN_001FC720


u32 pbTryAutoHeal(u8* event)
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

    pbCollectHealSkills((PbPersonaEvent*)event, effectResults, &effectCount);
    pbCollectHealSkillCards(event, skillResults, &skillCount);
    if (in_s0 <= in_s0 * 30 / 100 && skillCount != 0)
    {
        pbUseBestHealSkillCard(event, skillResults, skillCount);
        result = 1;
    }
    else if (effectCount != 0)
    {
        pbUseBestHealSkill(event, effectResults, effectCount);
        result = 1;
    }
    else if (in_s0 >= in_s0 * 30 / 100 && skillCount != 0)
    {
        pbUseBestHealSkillCard(event, skillResults, skillCount);
        result = 1;
    }
    else
    {
        result = 0;
    }

    return result;
}
/* Adds friend experience to a party member from an enemy's experience value, scaled by the level difference (enemy
 * level - member level, clamped -10..+10, table sPbLevelDiffRates) and at least 1 (brfAddFriendExperience); returns
 * the amount given. */
// FUN_001FC870

int pbAddFriendExpFromEnemy(u8* event, DatUnit* target)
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
/* Collects the party member's skills that can be used outside battle and heal HP (Dia, Diarama, Diarahan with a
 * positive HP preview and skill kind 0) into result[] and *count (pbCollectHealSkills); prints the previews and the
 * count (debug text). */
// FUN_001FC980


void pbCollectHealSkills(PbPersonaEvent* event, u16* result, s32* count)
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
            datPreviewPcSkillEffect(event->pcId, event->pcId, skill, 0,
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
void pbCollectHealSkillCards(u8* event, u32* result, s32* count)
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
        /* Copied to an int local as pbUseBestHealSkillCard does: retail loads it (0x001fcbdc) before it copies the second argument. */
        cardSkill = entry->skillId;
        datPreviewPcSkillEffect(ev->pcId, ev->pcId, cardSkill, 1, &hp, &sp, &status);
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
void pbUseSkillCard(u8* src, u8* dst, u32 skillId)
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
 * measured: pbUseBestHealSkill 4 edits -> 0 with opt_propagation off and the bestSkill pointer (retail forms &other[best] with
 * its own addiu at 0x001FD0D8 before the load, as its twin pbUseBestHealSkillCard does for &gap[i]). */
#pragma push
#pragma opt_propagation off
/* Chooses and casts the best HP-restoring skill. */
// FUN_001FCE20
void pbUseBestHealSkill(u8* persona, u16* skills, s32 count)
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
        if (datIsFullHealSkill(skill) != 0)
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
        datPreviewPcSkillEffect(ev->pcId, ev->pcId, skill, 0, &heal, &sp, &status);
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
    datPreviewPcSkillEffect(ev->pcId, ev->pcId, skill, 0, &heal, &sp, &status);
    heal += hp;
    if (heal <= maxHp * 0x50 / 100 && healingCount != 0)
        pbUseHealSkill(persona, healing[0]);
    else
        pbUseHealSkill(persona, skill);
}
#pragma opt_propagation reset
#pragma pop
/* measured: pbUseBestHealSkillCard nd 209 -> 0 with opt_propagation off plus the gapEntry pointer (retail forms &gap[i] with a separate addiu before the load). */
#pragma push
#pragma opt_propagation off
/* Chooses and uses the best HP-restoring skill card. */
// FUN_001FD350
void pbUseBestHealSkillCard(u8* persona, u32* skills, s32 count)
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
        pbUseSkillCard(persona, persona, skills[0]);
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
        if (datIsFullHealSkill(card->skillId) != 0)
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
        datPreviewPcSkillEffect(ev->pcId, ev->pcId, cardSkill, 1, &heal, &sp, &status);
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
    datPreviewPcSkillEffect(ev->pcId, ev->pcId, cardSkill, 1, &heal, &sp, &status);
    heal += hp;
    if (heal <= maxHp * 0x50 / 100 && healingCount != 0)
        pbUseSkillCard(persona, persona, healing[0]);
    else
        pbUseSkillCard(persona, persona, other[best]);
}
#pragma pop
