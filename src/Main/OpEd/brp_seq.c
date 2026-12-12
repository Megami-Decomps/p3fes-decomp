#include "Main/OpEd/op_fade.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "nmCmdList.h"
#include "Main/Battle/Result/br_lvpnl.h"
#include "Main/OpEd/brp_seq.h"
#include "libc.h"
#include "Main/Battle/Result/brp_param.h"
#include "Main/Battle/Result/brp_birth.h"
#include "Main/Battle/Data/datCalc.h"
#include "h_fade.h"
#include "Main/Battle/Result/br_item.h"
#include "pcId.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "hsndIds.h"
#include "Main/OpEd/brp_ids.h"
#include "Event/Fcl/fclRound2Ids.h"




typedef void (*OpFadeSetRenderState)(u32 state, u32 value);
typedef void (*OpFadeRenderQuad)(void* quad, u32 layer, u32 group, u32 pass, u32 blend);




#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
extern void brpBirthDraw(void);
extern void brpBirthCreate(void);
extern void brpBirthStartScene(void);
extern void brpBirthDestroy(void);
extern u32 brpPersonaIsLoading(void);
extern void brDataFindLearnRange(u8* entries, s32 capacity, s32 lowerBound, u8 range, u8* firstIndex, u8* indexCount);
extern u16 brDataChooseShiftPersona();
extern void brLvpnlDisableDrawing(void);
extern void brLvpnlEnableDrawing(void);
extern void sdkSndStartStream(s32 bank, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
extern void sdkSndStartStream(s32 bank, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
extern DatPersonaWork* datPersonaGetHeroPersonaById(u16 personaId);
extern s32 brpSeqCountSkillsToLearn(void);
extern u32 brpSeqHasBirthReward(void);
extern const char* gStatNameStrings[];
extern u32 datCreateEquipmentRolled(s16 id, DatEquipment* out);
/* Unprototyped: retail passes the halfword persona id zero-extended (lhu) to these two, while their definitions take an s16. */
extern u32 brDataRollGiftItem();
void brpSeqFinish(void);
void brpSeqStartSkillLearn(void);
void brpSeqStartBirthPrompt(void);
void brpSeqNextStage(void);
void brpSeqApplyReward(void);
void brpSeqStartStatGains(void);
void brpSeqStartSkillChangePrompt(void);
void brpSeqStartSkillForgetPrompt(void);
void brpSeqCommitSkillList(void);
void brpSeqAddEvolvedPersona(void);
void brpSeqFinishSkillLearn(void);
u32 brpSeqHasBirthReward(void);
void brpSeqCommitSkillListChecked(void);
void brpSeqCollectOwnedAndLearnableSkills(void* destination, s32* count);
void brpSeqRollSkillChange(void);
void brpSeqUpdateParamPanel(void);
u32 brpSeqHasUpcomingSkill(void);
u32 brpSeqGetUpcomingSkillId(void);
u32 brpSeqGetUpcomingSkillLevel(void);
s32 brpSeqCountFurtherUpcomingSkills(void);
#include "Main/OpEd/op_fade_mid.h"
#include "rw/rprandom.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Main/Battle/Result/br_res.h"
#include "h_pad.h"
#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)
#define opTexW(resource, frame) \
    ((s32)maestroBlobGetEntryWidth((u32 *)(uintptr_t)(resource), (frame)))
#define opTexH(resource, frame) \
    ((s32)maestroBlobGetEntryHeight((u32 *)(uintptr_t)(resource), (frame)))
#define opTexFrame(resource, frame) \
    (maestroBlobGetEntryRaster((u32 *)(uintptr_t)(resource), (frame)))

#define OP_ALLOC(size, flags) RwMalloc((size), (flags))


// FUN_00272330
void brpSeqInit(BrpSeqWork *work)
{
    K_ASSERT(gBrpSeqWork == NULL, 0xb7);
    work->flags = 0;
    gBrpSeqWork = work;
}

// FUN_00272380
void brpSeqShutdown(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    if ((work->flags & BRPSEQ_FLAG_WINDOW_OPEN) != 0)
        fclDestroyMessage();
    K_ASSERT(gBrpSeqWork != NULL, 0xc8);
    gBrpSeqWork = NULL;
}

/* measured: brpSeqStart 6 edit instructions (nd 15) -> 0 with opt_loop_invariants on: retail computes work + i (base first, `addu $v1, $s1, $a1`) and loads the
 * row field at a displacement from it (lhu 0x60 for the initial skills, lbu 0x5a for the stat gains, sh 0x1c4 + 8 * i for the unlocked skill rows), which is the
 * loop-invariant base of the plain `work->initialSkills[i]`, `work->initialBonus.statGains[i]` and `work->unlockedSkills[i]` subscripts. The same
 * pragma gives 0 on brpSeqCommitSkillList. opt_lifetimes alone, opt_propagation off, opt_common_subs off and opt_strength_reduction off: 6 or more. */
#pragma push
#pragma opt_loop_invariants on
/* Starts the level-up sequence for BrpSeqParam {unitId, personaId}: opens the result message window, rolls and
 * applies the persona's level-ups (initialBonus), snapshots its skills, counts the skills it learns and the
 * upcoming ones, notes the first / last stat with a gain and a pending birth reward, and sets the running flag. */
// FUN_00272400
void brpSeqStart(const BrpSeqParam *param)
{
    BrpSeqWork *work;
    u16 *skills;
    s32 skillCount;
    s32 skillIndex;
    s32 i;
    s32 resultCount;
    s32 resultIndex;
    DatPersonaLearnEntry *entry;
    const DatPersonaTableEntry *tableEntry;
    DatPersonaWork *persona;
    s32 difference;
    u32 levelDiff;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT((~work->flags & BRPSEQ_FLAG_RUNNING) != 0, 0xd6);
    K_ASSERT((~work->flags & BRPSEQ_FLAG_UNUSED_2) != 0, 0xd7);
    K_ASSERT((~work->flags & BRPSEQ_FLAG_BIRTH_REWARD) != 0, 0xd8);
    K_ASSERT((~work->flags & BRPSEQ_FLAG_SKILL_CHANGE) != 0, 0xd9);

    work->flags &= ~BRPSEQ_FLAG_EVOLVE_PENDING;
    work->flags &= ~BRPSEQ_FLAG_GIFT_PENDING;
    work->personaId = param->personaId;
    work->unitId = param->unitId;
    if ((~work->flags & BRPSEQ_FLAG_WINDOW_OPEN) != 0)
    {
        nmMesWindowOpenCurrent((void *)brResGetData());
        work->flags |= BRPSEQ_FLAG_WINDOW_OPEN;
    }

    work->persona = datPersonaGetHeroPersonaById(work->personaId);
    K_ASSERT(datPersonaCanLevelUp(work->persona) != 0, 0xe8);
    persona = work->persona;
    datPersonaRollLevelUps(persona, &work->initialBonus);
    work->growthTable = &gDatPersonaLearnTable[work->personaId];

    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    skills = datPersonaGetSkills(work->persona);
    for (skillIndex = 0; skillIndex < skillCount; skillIndex++)
        work->initialSkills[skillIndex] = skills[skillIndex];
    work->initialSkillCount = skillCount;

    persona = work->persona;
    difference = (s32)persona->level -
                 (s32)gPersonaTable[persona->id].baseLevel;
    levelDiff = work->initialBonus.levelsGained;
    brDataFindLearnRange((u8 *)work->growthTable->skills, 0x10, difference,
                 levelDiff, (u8 *)&work->nextGrowthIndex,
                 (u8 *)&work->growthCount);

    work->unlockedSkillCursor = 0;
    work->pendingSkillCount = brpSeqCountSkillsToLearn();
    persona = work->persona;
    datPersonaApplyLevelUps(persona, &work->initialBonus);
    if (brpSeqHasBirthReward() != 0)
        work->flags |= BRPSEQ_FLAG_BIRTH_REWARD;

    work->firstStatIndex = 0;
    for (i = 0; i < 5; i++)
    {
        if (work->initialBonus.statGains[i] != 0)
            break;
    }
    work->firstStatIndex = i;
    work->lastStatIndex = 0;
    for (i = 0; i < 5; i++)
    {
        if (work->initialBonus.statGains[i] != 0)
            work->lastStatIndex = i;
    }

    resultCount = (s32)brpSeqCountUpcomingSkills();
    work->unlockedSkillTotal = resultCount;
    for (resultIndex = 0; resultIndex < resultCount; resultIndex++)
    {
        entry = (DatPersonaLearnEntry *)brpSeqGetLearnEntry(resultIndex);
        work->unlockedSkills[resultIndex].skillId =
            entry->skillId;
        tableEntry = &gPersonaTable[work->persona->id];
        work->unlockedSkills[resultIndex].requiredLevel =
            (u32)entry->level + tableEntry->baseLevel;
    }

    work->state = BRPSEQ_STATE_WAIT_PORTRAIT;
    if (work->firstStatIndex < 5 && work->lastStatIndex < 5)
        brpParamShowStatGains();
    brpSeqUpdateParamPanel();
    work->flags |= BRPSEQ_FLAG_PORTRAIT_PENDING;
    work->flags |= BRPSEQ_FLAG_RUNNING;
}
#pragma pop

// FUN_002727C0
u32 brpSeqIsRunning(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    return work->flags & BRPSEQ_FLAG_RUNNING;
}

extern void brpPersonaSetStateBit10(void);
extern void brpPersonaSetStateBit8(void);
#define brpSeqBytes() work
/* SocialBig W419 negatives: named equal=slot==last probe (without scoped slot/last locals) was nd2332/3912B, 93 worse than the retained scoped shape nd2239/3912B; removing last and re-reading brpSeqU32(0x2c) regressed nd2460/3924B. */
// FUN_00272810
void brpSeqUpdate(void)
{
    BrpSeqWork* work;
    s32 close;
    s32 index;
    u16 skillId;
    char text[256];

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    if ((~work->flags & BRPSEQ_FLAG_RUNNING) == 0) {
        switch (work->state) {
        case BRPSEQ_STATE_WAIT_PORTRAIT:
            if ((work->flags & BRPSEQ_FLAG_PORTRAIT_PENDING) != 0 && brpPersonaIsLoading() == 0) {
                work->flags &= ~BRPSEQ_FLAG_PORTRAIT_PENDING;
            }
            break;
        case BRPSEQ_STATE_LEVEL_UP_MESSAGE:
            switch (work->subState) {
            case 0:
                nmMesWindowUpdateCurrent(0);
                if (nmMesWindowCurrentOpenState() == 0) {
                    if (work->firstStatIndex < 5 && work->lastStatIndex < 5) {
                        nmMesWindowCloseCurrent(0);
                        brpSeqStartStatGains();
                    } else {
                        nmMesWindowCloseCurrent(1);
                        work->state = BRPSEQ_STATE_STAT_GAINS;
                        brpSeqNextStage();
                    }
                }
                break;
            }
            break;
        case BRPSEQ_STATE_STAT_GAINS:
            switch (work->statStep) {
            case 0: {
                s32 slot;
                close = work->firstStatIndex == work->lastStatIndex;
                nmMesWindowUpdateCurrent(close);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(close);
                    slot = work->firstStatIndex;
                    if (slot < work->lastStatIndex) {
                        slot++;
                        while (slot < 5) {
                            u8* gain = &work->initialBonus.statGains[slot];
                            if (*gain != 0) {
                                break;
                            }
                            slot++;
                        }
                        work->firstStatIndex = slot;
                        sprintf(text, "%d", work->initialBonus.statGains[slot]);
                        nmMesWindowSetCurrentString(0, gStatNameStrings[work->firstStatIndex]);
                        nmMesWindowSetCurrentString(1, text);
                        nmMesWindowRequestCurrentMessage(BRP_MSG_PARAMUP);
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, 1);
                    } else {
                        brpParamStartStatGainFade();
                        work->statStep = 1;
                    }
                }
                break;
            }
            case 1:
                if (brpParamIsStatGainFadeActive() == 0) {
                    brpSeqNextStage();
                }
                break;
            }
            break;
        case BRPSEQ_STATE_SKILL_LEARN:
            switch (work->skillStep) {
            case 0:
                if (brpParamIsSkillTimerRunning() == 0) {
                    work->initialSkills[work->initialSkillCount] = work->unlockedSkills[work->unlockedSkillCursor].skillId;
                    work->initialSkillCount++;
                    nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                    nmMesWindowSetCurrentString(1, gSkillNameTable[work->unlockedSkills[work->unlockedSkillCursor].skillId]);
                    nmMesWindowRequestCurrentMessage(BRP_MSG_GETSKILL);
                    work->skillStep = 1;
                }
                break;
            case 1:
                close = work->initialSkillCount < 9;
                nmMesWindowUpdateCurrent(close);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(close);
                    if (work->initialSkillCount > 8) {
                        brpSeqStartSkillForgetPrompt();
                    } else {
                        brpSeqFinishSkillLearn();
                    }
                }
                break;
            case BRP_SKILL_OPEN_FORGET_CURSOR:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    brpParamEnableSkillCursor();
                    work->skillCursorColumn = 0;
                    work->skillCursorRow = 0;
                    brpParamSetCursor(work->skillCursorColumn, 0);
                    work->skillStep = 3;
                }
                break;
            case BRP_SKILL_SELECT_SKILL:
                if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                    if (work->skillCursorColumn == BRP_SKILL_COLUMN_NINTH_SKILL) {
                        index = 8;
                    } else {
                        index = work->skillCursorRow + work->skillCursorColumn * 4;
                    }
                    nmMesWindowSetCurrentString(0, gSkillNameTable[work->initialSkills[index]]);
                    nmMesWindowRequestCurrentMessage(BRP_MSG_RMSKILL_Q);
                    nmMesWindowQueueCurrentChoice(BRP_MSG_RMSKILL_Q_YN);
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    work->skillStep = 4;
                } else {
                    if (work->skillCursorColumn < BRP_SKILL_COLUMN_NINTH_SKILL && (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0) {
                        if (work->skillCursorRow < 3) {
                            work->skillCursorRow++;
                        } else {
                            work->skillCursorRow = 0;
                        }
                        if (work->skillCursorColumn == BRP_SKILL_COLUMN_NINTH_SKILL) {
                            brpParamSetCursor(work->skillCursorColumn, 1);
                        } else {
                            brpParamSetCursor(work->skillCursorColumn, work->skillCursorRow);
                        }
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    } else if (work->skillCursorColumn < BRP_SKILL_COLUMN_NINTH_SKILL && (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0) {
                        if (work->skillCursorRow > 0) {
                            work->skillCursorRow--;
                        } else {
                            work->skillCursorRow = 3;
                        }
                        if (work->skillCursorColumn == BRP_SKILL_COLUMN_NINTH_SKILL) {
                            brpParamSetCursor(work->skillCursorColumn, 1);
                        } else {
                            brpParamSetCursor(work->skillCursorColumn, work->skillCursorRow);
                        }
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) {
                        if (work->skillCursorColumn < BRP_SKILL_COLUMN_NINTH_SKILL) {
                            work->skillCursorColumn++;
                        } else {
                            work->skillCursorColumn = 0;
                        }
                        if (work->skillCursorColumn == BRP_SKILL_COLUMN_NINTH_SKILL) {
                            brpParamSetCursor(work->skillCursorColumn, 1);
                        } else {
                            brpParamSetCursor(work->skillCursorColumn, work->skillCursorRow);
                        }
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0) {
                        if (work->skillCursorColumn > 0) {
                            work->skillCursorColumn--;
                        } else {
                            work->skillCursorColumn = 2;
                        }
                        if (work->skillCursorColumn == BRP_SKILL_COLUMN_NINTH_SKILL) {
                            brpParamSetCursor(work->skillCursorColumn, 1);
                        } else {
                            brpParamSetCursor(work->skillCursorColumn, work->skillCursorRow);
                        }
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    }
                    if (work->skillCursorColumn == BRP_SKILL_COLUMN_NINTH_SKILL) {
                        index = 8;
                    } else {
                        index = work->skillCursorRow + work->skillCursorColumn * 4;
                    }
                    skillId = work->initialSkills[index];
                    if (skillId != 0) {
                        gBrpCursorSkillId = skillId;
                    } else {
                        gBrpCursorSkillId = -1;
                    }
                }
                break;
            case BRP_SKILL_CONFIRM_FORGET:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowGetCurrentChoice()) {
                    case 0: {
                        s32 slot;
                        nmMesWindowCloseCurrent(1);
                        if (work->skillCursorColumn == BRP_SKILL_COLUMN_NINTH_SKILL) {
                            index = 8;
                        } else {
                            index = work->skillCursorRow + work->skillCursorColumn * 4;
                        }
                        skillId = work->initialSkills[index];
                        slot = index;
                        while (slot < work->initialSkillCount - 1) {
                            u16* entry = &work->initialSkills[slot];
                            entry[0] = entry[1];
                            slot++;
                        }
                        work->initialSkillCount--;
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        nmMesWindowSetCurrentString(1, gSkillNameTable[skillId]);
                        if (index == 8) {
                            nmMesWindowRequestCurrentMessage(BRP_MSG_RMSKILL0);
                        } else {
                            nmMesWindowRequestCurrentMessage(BRP_MSG_RMSKILL1);
                        }
                        work->skillStep = 5;
                        break;
                    }
                    default:
                        nmMesWindowCloseCurrent(1);
                        work->skillStep = 3;
                        break;
                    }
                }
                break;
            case BRP_SKILL_WAIT_FORGET_MESSAGE:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    brpSeqFinishSkillLearn();
                }
                break;
            }
            break;
        case BRPSEQ_STATE_BIRTH:
            switch (work->birthStep) {
            case 0:
                nmMesWindowUpdateCurrent(0);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowGetCurrentChoice()) {
                    case 0:
                        nmMesWindowCloseCurrent(1);
                        if ((~work->persona->flags & 8) != 0) {
                            work->evolvePersonaId = brDataChooseShiftPersona(work->personaId);
                            work->rewardKind = BRPSEQ_REWARD_EVOLVE;
                            work->flags |= BRPSEQ_FLAG_EVOLVE_PENDING;
                            printf("shift %d\n", work->evolvePersonaId);
                            brpBirthCreate();
                            work->flags |= BRPSEQ_FLAG_BIRTH_SCENE;
                            brpBirthStartPersona(work->evolvePersonaId);
                            H_Fade_FadeOut();
                            H_Fade_SetType(HFADE_ANMAREA);
                            work->birthStep = 3;
                        } else {
                            work->giftItemId = brDataRollGiftItem(work->personaId) & 0xffff;
                            work->rewardKind = BRPSEQ_REWARD_GIFT;
                            work->flags |= BRPSEQ_FLAG_GIFT_PENDING;
                            printf("get item %d\n", work->giftItemId);
                            brpBirthCreate();
                            work->flags |= BRPSEQ_FLAG_BIRTH_SCENE;
                            brpBirthStartSuitCard();
                            H_Fade_FadeOut();
                            H_Fade_SetType(HFADE_ANMAREA);
                            work->birthStep = 3;
                        }
                        fclDestroyMessage();
                        break;
                    case 1:
                        nmMesWindowCloseCurrent(0);
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        nmMesWindowRequestCurrentMessage(BRP_MSG_SHIFT0);
                        work->birthStep = 1;
                        break;
                    }
                    work->persona->flags &= 0xfffb;
                    work->persona->flags &= 0xfff7;
                }
                break;
            case 1:
                nmMesWindowUpdateCurrent(0);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(0);
                    brpSeqNextStage();
                }
                break;
            case BRP_BIRTH_WAIT_LOAD_AND_FADE:
                if (brpBirthIsLoading() == 0 && H_Fade_IsFadeOutDone() != 0) {
                    brpPersonaSetStateBit10();
                    brpParamHide();
                    brLvpnlDisableDrawing();
                    brpBirthStartScene();
                    work->birthStep = 4;
                }
                break;
            case BRP_BIRTH_WAIT_SCENE_ENTRY:
                if (brpBirthIsTransitioning() == 0) {
                    nmMesWindowOpenCurrent((void*)brResGetData());
                    switch (work->rewardKind) {
                    case BRPSEQ_REWARD_EVOLVE:
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        nmMesWindowSetCurrentString(1, datPersonaGetRow(work->evolvePersonaId));
                        nmMesWindowRequestCurrentMessage(BRP_MSG_SHIFT1);
                        break;
                    case BRPSEQ_REWARD_GIFT:
                        switch (datGetItemCategory(work->giftItemId)) {
                        case FCL_SHOP_CAT_WEAPON:
                        case FCL_SHOP_CAT_ARMOR:
                        case FCL_SHOP_CAT_FOOTWEAR:
                        case FCL_SHOP_CAT_ACCESSORY:
                            datCreateEquipmentRolled(work->giftItemId, &work->giftWork);
                            nmMesWindowSetCurrentString(1, datGetItemName(work->giftItemId, work->giftWork.rank));
                            break;
                        case FCL_SHOP_CAT_ITEM:
                            nmMesWindowSetCurrentString(1, datGetItemName(work->giftItemId, 0));
                            break;
                        }
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        nmMesWindowRequestCurrentMessage(BRP_MSG_SHIFT2);
                        break;
                    }
                    work->birthStep = 2;
                }
                break;
            case BRP_BIRTH_WAIT_REWARD_MESSAGE:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    brpBirthBeginExit();
                    work->birthStep = 5;
                }
                break;
            case BRP_BIRTH_WAIT_SCENE_EXIT:
                if (brpBirthIsTransitioning() == 0) {
                    brpBirthDestroy();
                    work->flags &= ~BRPSEQ_FLAG_BIRTH_SCENE;
                    brpParamHide();
                    brpPersonaSetStateBit8();
                    brLvpnlEnableDrawing();
                    work->birthStep = 6;
                }
                break;
            case BRP_BIRTH_WAIT_FADE:
                if (H_Fade_IsFadeOutDone() != 0) {
                    brpSeqNextStage();
                }
                break;
            }
            break;
        case BRPSEQ_STATE_SKILL_CHANGE:
            switch (work->changeStep) {
            case 0:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    switch (nmMesWindowGetCurrentChoice()) {
                    case 0:
                        switch (work->swapMode) {
                        case 0:
                            nmMesWindowSetCurrentString(0, gSkillNameTable[work->oldSkillId]);
                            nmMesWindowSetCurrentString(1, gSkillNameTable[work->newSkillId]);
                            nmMesWindowRequestCurrentMessage(BRP_MSG_SKILLSHIFTUP);
                            sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, HSND_BSE_SKILL_SHIFT);
                            break;
                        case 1:
                            nmMesWindowSetCurrentString(0, gSkillNameTable[work->oldSkillId]);
                            nmMesWindowSetCurrentString(1, gSkillNameTable[work->newSkillId]);
                            nmMesWindowRequestCurrentMessage(BRP_MSG_SKILLSHIFTCHANGE);
                            sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, HSND_BSE_SKILL_SHIFT);
                            break;
                        }
                        datPersonaResetSkill(work->persona, work->oldSkillId);
                        datPersonaSetSkill(work->persona, work->newSkillId);
                        break;
                    case 1:
                        nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
                        nmMesWindowRequestCurrentMessage(BRP_MSG_SKILLSHIFTCANSEL);
                        break;
                    }
                    work->changeStep = 1;
                }
                break;
            case 1:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    brpSeqNextStage();
                }
                break;
            }
            break;
        }
        if ((work->flags & BRPSEQ_FLAG_BIRTH_SCENE) != 0) {
            brpBirthUpdate();
        }
    }
}
#undef brpSeqBytes
#undef brpSeqU32
#undef brpSeqS32
#undef brpSeqU16
#undef brpSeqS16
#undef brpSeqU8
#undef brpSeqPutU32
#undef brpSeqPutU16
#undef brpSeqPutU8
// FUN_002737a0

void brpSeqDrawBirthScene(void)
{
    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    if ((gBrpSeqWork->flags & BRPSEQ_FLAG_BIRTH_SCENE) != 0) {
        brpBirthDraw();
    }
}

/* Advances the stage after the current one: stat gains -> new skills (brpSeqStartSkillLearn) -> skill change
 * prompt -> birth reward prompt -> apply the reward and finish; each stage that has nothing to do falls through to
 * the next. */
// FUN_00273800
void brpSeqNextStage(void)
{
    BrpSeqWork *work;
    s32 value;
    s32 state;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    state = work->state;
    for (;;)
    {
        switch (state)
        {
        case BRPSEQ_STATE_STAT_GAINS:
            value = work->pendingSkillCount;
            if (value == 0)
            {
                state = BRPSEQ_STATE_SKILL_LEARN;
                break;
            }
            if (value != 0)
            {
                brpSeqStartSkillLearn();
                return;
            }
            state = BRPSEQ_STATE_SKILL_LEARN;
            break;
        case BRPSEQ_STATE_SKILL_LEARN:
            brpSeqCommitSkillListChecked();
            brpSeqRollSkillChange();
            if ((work->flags & BRPSEQ_FLAG_SKILL_CHANGE) != 0)
            {
                brpSeqStartSkillChangePrompt();
                return;
            }
            state = BRPSEQ_STATE_SKILL_CHANGE;
            break;
        case BRPSEQ_STATE_SKILL_CHANGE:
            if ((work->flags & BRPSEQ_FLAG_BIRTH_REWARD) != 0)
            {
                brpSeqStartBirthPrompt();
                return;
            }
            state = BRPSEQ_STATE_BIRTH;
            break;
        case BRPSEQ_STATE_BIRTH:
            brpSeqApplyReward();
            brpSeqFinish();
            return;
        default:
            K_ASSERT(0, 0x39b);
            K_ASSERT(0, 0x39f);
            break;
        }
    }
}

// FUN_00273980
void brpSeqFinish(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT((~work->flags & BRPSEQ_FLAG_UNUSED_2) != 0, 0x3a8);
    work->state = BRPSEQ_STATE_DONE;
    work->flags &= ~BRPSEQ_FLAG_RUNNING;
}

/* Gives the birth reward once accepted: flag 8 adds the gift equipment or one more of the gift item (capped at
 * 99); flag 4 adds the evolved persona (brpSeqAddEvolvedPersona). */
// FUN_00273A10
void brpSeqApplyReward(void)
{
    BrpSeqWork *work;
    s32 exp;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    if ((work->flags & BRPSEQ_FLAG_GIFT_PENDING) != 0)
    {
        switch (datGetItemCategory(work->giftItemId))
        {
        case FCL_SHOP_CAT_WEAPON:
        case FCL_SHOP_CAT_ARMOR:
        case FCL_SHOP_CAT_FOOTWEAR:
        case FCL_SHOP_CAT_ACCESSORY:
            datAddHeroEquipment(&work->giftWork);
            break;
        case FCL_SHOP_CAT_ITEM:
            exp = datGetItemCount(PC_HERO, (s16)work->giftItemId) + 1;
            if (exp > 99)
                exp = 99;
            datSetItemCount(PC_HERO, (s16)work->giftItemId, (u16)exp);
            break;
        }
        work->flags &= ~BRPSEQ_FLAG_GIFT_PENDING;
    }
    if ((work->flags & BRPSEQ_FLAG_EVOLVE_PENDING) != 0)
        brpSeqAddEvolvedPersona();
}

// FUN_00273B30
void brpSeqStartStatGains(void)
{
    char text[256];
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    sprintf(text, "%d", work->initialBonus.statGains[work->firstStatIndex]);
    nmMesWindowSetCurrentString(0, gStatNameStrings[work->firstStatIndex]);
    nmMesWindowSetCurrentString(1, text);
    nmMesWindowRequestCurrentMessage(BRP_MSG_PARAMUP);
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, 1);
    work->statStep = 0;
    work->state = BRPSEQ_STATE_STAT_GAINS;
}

// FUN_00273c00
void brpSeqStartSkillLearn(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    brpParamStartSkillTimer();
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, HSND_BSE_SKILL_LEARN);
    work->skillStep = 0;
    work->state = BRPSEQ_STATE_SKILL_LEARN;
}

// Provisional name: message 8 / choice 9 are only inferred to be the birth prompt from the state name BRPSEQ_STATE_BIRTH; no .bmd row text was read
// FUN_00273c70
void brpSeqStartBirthPrompt(void)
{
    BrpSeqWork *work;
    const char* name;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    work->flags &= ~BRPSEQ_FLAG_BIRTH_REWARD;
    K_ASSERT((~work->unitId & 1) != 0, 0x3ef);
    name = datPersonaGetRow(work->personaId);
    nmMesWindowSetCurrentString(0, name);
    nmMesWindowRequestCurrentMessage(BRP_MSG_SHIFT);
    nmMesWindowQueueCurrentChoice(BRP_MSG_SHIFT_YN);
    nmMesWindowSetCurrentDefaultChoice(0);
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, HSND_BSE_BIRTH_PROMPT);
    work->birthStep = 0;
    work->state = BRPSEQ_STATE_BIRTH;
}

// FUN_00273D50
void brpSeqStartSkillChangePrompt(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
    nmMesWindowSetCurrentString(1, gSkillNameTable[work->oldSkillId]);
    nmMesWindowRequestCurrentMessage(BRP_MSG_SKILLSHIFT);
    nmMesWindowQueueCurrentChoice(BRP_MSG_SHIFT_YN);
    work->flags &= ~BRPSEQ_FLAG_SKILL_CHANGE;
    work->changeStep = 0;
    work->state = BRPSEQ_STATE_SKILL_CHANGE;
}

// FUN_00273e10
void brpSeqStartSkillForgetPrompt(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT(work->initialSkillCount == 9, 0x40e);
    nmMesWindowRequestCurrentMessage(BRP_MSG_RMSKILL);
    work->skillStep = 2;
}

/* measured: brpSeqCommitSkillList 10 edit instructions -> 0 with opt_loop_invariants on: retail keeps work + addIndex * 2 (base first) in a register across the
 * inner scan and loads each row field at the displacement 0x60 from it (lhu 0x60($a1)), which is the loop-invariant `work->initialSkills[addIndex]`
 * read written out in the scan test and the call (an element pointer folds the 0x60 into the address first, 10 edits at every pragma setting; the
 * direct read without the pragma recomputes the base per iteration, 20). opt_lifetimes alone: 20. */
#pragma push
#pragma opt_loop_invariants on
/* Writes the sequence's skill list back to the persona: resets the skills it no longer has, sets the ones it
 * gained. */
// FUN_00273E90
void brpSeqCommitSkillList(void)
{
    s32 existingCount;
    s32 removeIndex;
    s32 addIndex;
    s32 copyIndex;
    s32 currentIndex;
    s32 existingIndex;
    u16 *skills;
    s32 count;
    BrpSeqWork *work;
    u16 *oldSkill;
    u16 current[8];

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);

    work = gBrpSeqWork;
    count = datPersonaCountValidSkills(work->persona);
    skills = datPersonaGetSkills(work->persona);
    for (copyIndex = 0; copyIndex < count; copyIndex++)
        current[copyIndex] = skills[copyIndex];
    for (removeIndex = 0; removeIndex < count; removeIndex++)
    {
        existingIndex = 0;
        oldSkill = &current[removeIndex];
        existingCount = work->initialSkillCount;
        while (existingIndex < existingCount)
        {
            u16 *existingSkill = &work->initialSkills[existingIndex];
            if (*existingSkill == *oldSkill)
                break;
            existingIndex++;
        }
        if (existingIndex >= existingCount)
            datPersonaResetSkill(work->persona, *oldSkill);
    }
    for (addIndex = 0; addIndex < work->initialSkillCount; addIndex++)
    {
        currentIndex = 0;
        while (currentIndex < count)
        {
            if (work->initialSkills[addIndex] == current[currentIndex])
                break;
            currentIndex++;
        }
        if (currentIndex >= count)
            datPersonaSetSkill(work->persona, work->initialSkills[addIndex]);
    }
}
#pragma pop
// Provisional name: the birth / evolution step is read from the body and its callers (Adds the evolved persona to the hero's stock and copies the old ...), the function never ran in the traced routes
// FUN_00274030
void brpSeqAddEvolvedPersona(void)
{
    BrpSeqWork *work;
    u16 current;
    DatPersonaWork *currentPersona;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    current = (u16)datPersonaCountHeroPersonas();
    K_ASSERT(current < (u16)datPersonaGetHeroStockCapacity(), 0x447);
    datPersonaAddHeroPersona(work->evolvePersonaId);
    currentPersona = datPersonaGetHeroPersonaById(work->personaId);
    datPersonaCopyEvolutionBonusStats(datPersonaGetHeroPersonaById(work->evolvePersonaId), currentPersona);
    work->flags &= ~BRPSEQ_FLAG_EVOLVE_PENDING;
}

// FUN_00274100
void brpSeqFinishSkillLearn(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    work->unlockedSkillCursor += 1;
    brpParamReleaseSkillTexts();
    brpParamReleaseLabel();
    brpSeqUpdateParamPanel();
    brpParamDisableSkillCursor();
    if (work->unlockedSkillCursor < work->pendingSkillCount)
    {
        K_ASSERT(gBrpSeqWork != NULL, 0xb0);
        work = gBrpSeqWork;
        brpParamStartSkillTimer();
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_RESULTS, HSND_BSE_SKILL_LEARN);
        work->skillStep = 0;
        work->state = BRPSEQ_STATE_SKILL_LEARN;
    }
    else
        brpSeqNextStage();
}

/* Removing this loses brpSeqHasBirthReward (MATCH nd0 -> MISMATCH nd51) - measured W161. */
#pragma opt_loop_invariants on
/* Return 1 for a reached birth entry if unitId bit 0 is clear and Persona flag 0x4 is set. Levels are relative to
 * base. Require room in hero stock, or in equipment instead if flag 0x8 is set. */
// Provisional name: the birth / evolution step is read from the body and its callers (Returns 1 when the persona reached a type-4 (birth) entry of its ...) | runev1 run, still open: the return value at a real birth level
// FUN_002741F0
u32 brpSeqHasBirthReward(void)
{
    u32 pad;
    u16 currentLevel;
    BrpSeqWork *work;
    u32 flags;
    DatPersonaWork *persona;
    s32 levelDiff;
    s8 kind;
    s32 i;
    DatPersonaLearnEntry *entry;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    if ((work->unitId & 1) != 0)
        return 0;
    flags = ~work->persona->flags;
    if ((flags & 4) != 0)
        return 0;
    if ((flags & 8) != 0)
    {
        currentLevel = (u16)datPersonaCountHeroPersonas();
        K_ASSERT(currentLevel <= (u16)datPersonaGetHeroStockCapacity(), 0x474);
        currentLevel = (u16)datPersonaCountHeroPersonas();
        if (currentLevel == (u16)datPersonaGetHeroStockCapacity())
            return 0;
    }
    else if (datCountEquipments(PC_HERO) == 300)
        return 0;
    persona = work->persona;
    levelDiff = persona->level -
                gPersonaTable[persona->id].baseLevel;
    for (i = 0; i < 0x10; i++)
    {
        entry = &work->growthTable->skills[i];
        kind = entry->type;
        if (kind == PERSONA_LEARN_END)
            break;
        if (entry->level <= levelDiff && kind == PERSONA_LEARN_BIRTH)
            return 1;
    }
    return 0;
}
#pragma opt_loop_invariants reset

// FUN_002743A0
void brpSeqCommitSkillListChecked(void)
{
    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    brpSeqCommitSkillList();
}

/* Collects into `destination` the persona's current skills plus every type-1 learn entry from the current growth
 * index on; returns the count (types 2 / 3 assert). */
// Provisional name: the birth / evolution step is read from the body and its callers (Collects the skill ids the persona has or will learn (so a skill ...) | runev1 run, still open: the output list contents
// FUN_002743E0
void brpSeqCollectOwnedAndLearnableSkills(void *destination, s32 *count)
{
    s32 outCount;
    BrpSeqWork *work;
    u16 *skills;
    s32 skillCount;
    s32 copyIndex;
    s32 i;
    DatPersonaLearnEntry *growth;
    s8 kind;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    outCount = 0;
    for (copyIndex = 0; copyIndex < skillCount; copyIndex++)
        ((u16 *)destination)[outCount++] = skills[copyIndex];
    for (i = work->nextGrowthIndex; i < 0x10; i++)
    {
        growth = &work->growthTable->skills[i];
        kind = growth->type;
        switch (kind)
        {
        case PERSONA_LEARN_UNUSED_2:
            K_ASSERT(0, 0x4bc);
            break;
        case PERSONA_LEARN_END:
        case PERSONA_LEARN_BIRTH:
            break;
        case PERSONA_LEARN_SKILL:
            K_ASSERT(outCount < 16, 0x4c4);
            ((u16 *)destination)[outCount++] = growth->skillId;
            break;
        case PERSONA_LEARN_UNUSED_3:
            K_ASSERT(0, 0x4cc);
            break;
        default:
            break;
        }
    }
    *count = outCount;
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Measured nd 205 -> 0: scoped opt_loop_invariants + opt_lifetimes; the table scans are top-tested loops; signed picks; each pass has its own loop counters (retail uses different registers per pass). */
// FUN_00274590
void brpSeqRollSkillChange(void)
{
    BrpSeqWork* work;
    u16* skills;
    s32 skillCount;
    s32 slotIndex[8];
    u16 newSkills[8];
    s32 order[2];
    s32 candidateCount;
    u16 candidates[16];
    u32 roll;
    s32 level;
    s32 change;
    s32 i;
    char* rankMap;
    BrpSkillUpgrade* upgrade;
    s32 count;
    s32 skillIndex;
    s32 candidateIndex;
    s32 candidateIndexB;
    s32 skillIndexB;
    s32 pick;
    u16 oldSkill;
    u16 newSkill;
    s32 rank;
    char* mapEntry;
    s32 candidateIndexC;
    s32 mapIndex;
    s32 seen;
    s32 mapIndexB;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    rankMap = fclCombineGetSkillRankMap();
    brpSeqCollectOwnedAndLearnableSkills(candidates, &candidateCount);
    printf("skill power up change check\n");
    roll = RpRandom() % 100U;
    level = datGetLevel(PC_HERO);
    printf("player lv : %d\n", level);
    printf("%d > %d\n", level, 10);
    if (level <= 10)
    {
        printf("through\n");
        return;
    }
    printf("hit\n");
    printf("%d<%d\n", roll, 12);
    if (roll >= 12U)
    {
        printf("through\n");
        return;
    }
    printf("hit\n");
    change = RpRandom() & 0xff;
    printf("rand_change : %d < %d\n", change, 1);
    if (change == 0)
    {
        order[0] = 0;
        order[1] = 1;
    }
    else
    {
        order[0] = 1;
        order[1] = 0;
    }
    for (i = 0; i < 2; i++)
    {
        switch (order[i])
        {
        case 0:
            count = 0;
            upgrade = gBrpSkillUpgrades;
            while (true)
            {
                if (upgrade->from == 0 && upgrade->to == 0)
                {
                    break;
                }
                for (skillIndex = 0; skillIndex < skillCount; skillIndex++)
                {
                    if (upgrade->from == skills[skillIndex])
                    {
                        break;
                    }
                }
                if (skillIndex < skillCount)
                {
                    for (candidateIndex = 0; candidateIndex < candidateCount; candidateIndex++)
                    {
                        if (upgrade->to == candidates[candidateIndex])
                        {
                            break;
                        }
                    }
                    if (candidateIndex == candidateCount)
                    {
                        slotIndex[count] = skillIndex;
                        newSkills[count] = upgrade->to;
                        count++;
                    }
                }
                upgrade++;
            }
            printf("skill num %d\n", count);
            if (count == 0)
            {
                printf("through\n");
                break;
            }
            printf("hit\n");
            pick = (s32)RpRandom() % count;
            printf("skill index : %d\n", pick);
            oldSkill = skills[slotIndex[pick]];
            newSkill = newSkills[pick];
            printf("skill power up %x -> %x\n", oldSkill, newSkill);
            work->oldSkillId = oldSkill;
            work->newSkillId = newSkill;
            work->swapMode = 0;
            work->flags |= BRPSEQ_FLAG_SKILL_CHANGE;
            return;
        case 1:
            count = 0;
            upgrade = gBrpSkillUpgrades;
            while (true)
            {
                if (upgrade->from == 0 && upgrade->to == 0)
                {
                    break;
                }
                for (skillIndexB = 0; skillIndexB < skillCount; skillIndexB++)
                {
                    if (upgrade->from == skills[skillIndexB])
                    {
                        break;
                    }
                }
                if (skillIndexB < skillCount)
                {
                    for (candidateIndexB = 0; candidateIndexB < candidateCount; candidateIndexB++)
                    {
                        if (upgrade->to == candidates[candidateIndexB])
                        {
                            break;
                        }
                    }
                    if (candidateIndexB == candidateCount)
                    {
                        slotIndex[count] = skillIndexB;
                        newSkills[count] = upgrade->to;
                        count++;
                    }
                }
                upgrade++;
            }
            printf("skill num %d\n", count);
            if (count == 0)
            {
                printf("through\n");
                break;
            }
            printf("hit\n");
            pick = (s32)RpRandom() % count;
            printf("skill index : %d\n", pick);
            oldSkill = skills[slotIndex[pick]];
            rank = rankMap[oldSkill] + 1;
            mapEntry = rankMap;
            count = 0;
            mapIndex = 0;
            while (mapIndex < 0x270)
            {
                if (*mapEntry == rank)
                {
                    for (candidateIndexC = 0; candidateIndexC < candidateCount; candidateIndexC++)
                    {
                        if (mapIndex == candidates[candidateIndexC])
                        {
                            break;
                        }
                    }
                    if (candidateIndexC == candidateCount)
                    {
                        count++;
                    }
                }
                mapIndex++;
                mapEntry++;
            }
            printf("skill num : %d\n", count);
            if (count == 0)
            {
                printf("through\n");
                break;
            }
            printf("hit\n");
            pick = (s32)RpRandom() % count;
            seen = 0;
            mapIndexB = 0;
            while (mapIndexB < 0x270)
            {
                if (*rankMap == rank)
                {
                    for (candidateIndexB = 0; candidateIndexB < candidateCount; candidateIndexB++)
                    {
                        if (mapIndexB == candidates[candidateIndexB])
                        {
                            break;
                        }
                    }
                    if (candidateIndexB == candidateCount)
                    {
                        if (seen == pick)
                        {
                            break;
                        }
                        seen++;
                    }
                }
                mapIndexB++;
                rankMap++;
            }
            newSkill = mapIndexB;
            printf("skill change %x -> %x\n", oldSkill, newSkill);
            work->oldSkillId = oldSkill;
            work->newSkillId = newSkill;
            work->swapMode = 1;
            work->flags |= BRPSEQ_FLAG_SKILL_CHANGE;
            return;
        }
    }
}
#pragma pop

/* Removing this loses brpSeqUpdateParamPanel (MATCH nd0 -> MISMATCH nd8) - measured W161. */
#pragma optimization_level 1
/* Append skill names to the level-up panel, show the next skill and required level when present and set the number
 * that follow. Refresh all five stat totals and their rolled gains. */
// FUN_00274C00
void brpSeqUpdateParamPanel(void)
{
    s32 i;
    BrpSeqWork *work;
    DatPersonaWork *persona;
    u16 stat;
    u32 value;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    for (i = 0; i < work->initialSkillCount; i++)
    {
        u16 *skill = &work->initialSkills[i];
        brpParamAddSkillText(*skill);
    }
    if (brpSeqHasUpcomingSkill() != 0)
    {
        brpParamSetLabel(brpSeqGetUpcomingSkillId());
        brpParamSetUnlockedSkillLevel(brpSeqGetUpcomingSkillLevel());
    }
    brpParamSetUnlockedSkillIndex((u32)brpSeqCountFurtherUpcomingSkills());
    for (i = 0; i < 5; i++)
    {
        u8 *gain;
        stat = (u16)i;
        persona = work->persona;
        value = (u8)datPersonaGetTotalStat(persona, stat);
        brpParamSetStatNumber(i, value);
        brpParamSetStatValue(i, value);
        gain = &work->initialBonus.statGains[i];
        brpParamSetStatGain(i, *gain);
    }
}
#pragma optimization_level 2

// FUN_00274D40
u32 brpSeqHasUpcomingSkill(void)
{
    BrpSeqWork *work;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    return work->unlockedSkillCursor < work->unlockedSkillTotal;
}

// FUN_00274D90
u32 brpSeqGetUpcomingSkillId(void)
{
    BrpSeqWork *work;
    s32 idx;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT(work->unlockedSkillCursor < work->unlockedSkillTotal, 0x5de);
    idx = work->unlockedSkillCursor;
    return work->unlockedSkills[idx].skillId;
}

// FUN_00274E10
u32 brpSeqGetUpcomingSkillLevel(void)
{
    BrpSeqWork *work;
    s32 idx;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    K_ASSERT(work->unlockedSkillCursor < work->unlockedSkillTotal, 0x5e6);
    idx = work->unlockedSkillCursor;
    return work->unlockedSkills[idx].requiredLevel;
}

// Provisional name: the birth / evolution step is read from the body and its callers (Returns how many upcoming skills follow the one currently shown), the function never ran in the traced routes
// FUN_00274E90
s32 brpSeqCountFurtherUpcomingSkills(void)
{
    BrpSeqWork *work;
    s32 remaining;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    remaining = work->unlockedSkillTotal - work->unlockedSkillCursor;
    return remaining < 2 ? 0 : remaining - 1;
}

/* Counts the type-1 learn entries among the next growthCount ones that the persona does not know yet (the skills
 * this level-up teaches). */
// FUN_00274F00
s32 brpSeqCountSkillsToLearn(void)
{
    BrpSeqWork *work;
    u16 *skills;
    s32 skillCount;
    s32 i;
    s32 j;
    s32 count;
    s8 kind;
    DatPersonaLearnEntry *entry;

    K_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    if (work->growthCount == 0)
        return 0;
    i = 0;
    count = 0;
    do
    {
        s32 idx = work->nextGrowthIndex + (u32)i;
        entry = &work->growthTable->skills[idx];
        kind = entry->type;
        if (kind == PERSONA_LEARN_END)
            break;
        if (kind == PERSONA_LEARN_BIRTH)
            continue;
        if (kind != PERSONA_LEARN_SKILL)
        {
            K_ASSERT(0, 0x612);
            continue;
        }
        j = 0;
        while (j < skillCount)
        {
            if (skills[j] == entry->skillId)
                break;
            j++;
        }
        if (j == skillCount)
            count++;
    } while (++i != work->growthCount);
    return count;
}




/* Retail helpers used by the opening/ending result state. */



/* Returns the index-th type-1 learn entry (from nextGrowthIndex on) whose skill the persona lacks; asserts the
 * index and the 0x10-entry table bound. */
// FUN_00275050
DatPersonaLearnEntry* brpSeqGetLearnEntry(s32 index)
{
    BrpSeqWork *work;
    u16 *skills;
    s32 skillCount;
    s32 slot;
    s32 skillIndex;
    s32 recordIndex;
    s32 unavailable;
    s8 kind;
    DatPersonaLearnEntry *entry;

    if (gBrpSeqWork == NULL)
        K_Assert("brp_seq.c", 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    OP_MATCH_ASSERT(index < work->unlockedSkillTotal, 0x638);
    slot = 0;
    unavailable = 0;

    for (;;)
    {
        recordIndex = work->nextGrowthIndex + slot;
        entry = &work->growthTable->skills[recordIndex];
        kind = entry->type;
        if (kind != PERSONA_LEARN_BIRTH)
        {
            if (kind != PERSONA_LEARN_SKILL)
            {
                K_Assert("brp_seq.c", 0x644);
            }
            else
            {
                skillIndex = 0;
                while (skillIndex < skillCount)
                {
                    if (skills[skillIndex] == entry->skillId)
                        break;
                    skillIndex++;
                }
                if (skillIndex == skillCount)
                {
                    if (unavailable == index)
                        return entry;
                    unavailable++;
                }
            }
        }
        slot++;
        if (work->nextGrowthIndex + slot >= 0x10)
            K_Assert("brp_seq.c", 0x65b);
    }
}

/* Counts the type-1 learn entries above the persona's pre-level-up level (level - base level - levels gained)
 * whose skill it lacks: the skills this level-up teaches and the later ones. */
// FUN_002751e0
s32 brpSeqCountUpcomingSkills(void)
{
    s32 remaining;
    s32 slot;
    s32 unavailable;
    s32 i;
    u16 *skills;
    s32 skillCount;
    BrpSeqWork *work;
    DatPersonaLearnEntry *entry;
    DatPersonaWork *persona;

    if (gBrpSeqWork == NULL)
        K_Assert("brp_seq.c", 0xb0);
    work = gBrpSeqWork;
    skills = datPersonaGetSkills(work->persona);
    skillCount = (s32)datPersonaCountValidSkills(work->persona);
    slot = 0;
    unavailable = 0;
    persona = work->persona;
    remaining = persona->level -
                gPersonaTable[persona->id].baseLevel -
                work->initialBonus.levelsGained;

    for (;;)
    {
        s32 idx = work->nextGrowthIndex + slot;
        entry = &work->growthTable->skills[idx];
        if (entry->type == PERSONA_LEARN_END)
            break;
        switch (entry->type)
        {
        default:
            K_Assert("brp_seq.c", 0x686);
            break;
        case PERSONA_LEARN_SKILL:
            if (remaining < (s32)entry->level)
            {
                for (i = 0; i < skillCount; i++)
                {
                    if (entry->skillId == skills[i])
                        break;
                }
                if (i == skillCount)
                    unavailable++;
            }
            break;
        case PERSONA_LEARN_BIRTH:
            break;
        }
        slot++;
        if (work->nextGrowthIndex + slot == 0x10)
            break;
    }
    return unavailable;
}

// Provisional name: whether the flag is set until the portrait is loaded (polling is seen, the value is not)
// FUN_00275370
u32 brpSeqIsPortraitPending(void)
{
    OP_MATCH_ASSERT(gBrpSeqWork != NULL, 0xb0);
    return gBrpSeqWork->flags & BRPSEQ_FLAG_PORTRAIT_PENDING;
}

// FUN_002753c0
void brpSeqStartLevelUpMessage(void)
{
    BrpSeqWork *work;
    OP_MATCH_ASSERT(gBrpSeqWork != NULL, 0xb0);
    work = gBrpSeqWork;
    brLvpnlStartEntranceAnimation();
    nmMesWindowSetCurrentString(0, datPersonaGetRow(work->personaId));
    nmMesWindowRequestCurrentMessage(BRP_MSG_START);
    work->subState = 0;
    work->state = BRPSEQ_STATE_LEVEL_UP_MESSAGE;
}

// FUN_00275440
void brpCreatePersonaGrowTasks(void)
{
    BrpRootWork *work = (BrpRootWork *)OP_ALLOC(0x4510, 0x40000);
    work->flags = 0;
    brpSeqInit(&work->seq);
    brResInit(&work->res);
    brLvpnlInit(&work->lvpnl);
    brpPersonaInit(&work->persona);
    brpParamInit(&work->brpParam);
    work->growTask = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_GAME_ROOT_BASE, "persona grow",
                                       brpRootUpdatePersonaGrowTask, NULL, NULL);
    work->growDrawTask = kwlnTaskInitEx("persona grow draw", KWLN_PRIO_ETC_DRAW_MINUS_20,
                                      1, 2, brpRootUpdatePersonaGrowDrawTask, NULL, NULL);
    gBrpRootWork = work;
}



























