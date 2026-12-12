#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "include_asm.h"
#include "comuData.h"
#include "Scene/mt_sceneFunc.h"
#include "g_flags.h"
#include "comuSasoi.h"
#include "Event/Comu/comuFunction.h"
#include "Main/datSocialLink.h"
#include "Main/g_data.h"
#include "pcId.h"
#include "comuSasoiData.h"
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))


extern u8 *gComuEventPlaceNames[42]; // 42 event place names, indexed by placeId (retail uses lui)


extern u8 *gComuLinkShortNames[30]; // short name of each social link (retail uses lui)
extern u8 *gComuLinkTitles[30]; // title of each social link (retail uses lui)

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
/* This unit does not include Main/g_data.h: retail reads datGetDaysSinceSocialLinkMet's result (days since the link was met) without re-extending it, so it is
 * declared s32 here instead of g_data.h's s16, and the other results below are read as full words with no mask after the call. */
extern s16 datGetActiveSocialLink(void);
extern s16 datGetDaysSinceApr5(void);
extern u16 datGetPhysicalCondition(s16 pcId);
extern void datAddSocialLinkProgress(s16 socialLink);
extern void datSetSocialLinkLastMetDay(s16 socialLink, s16 day);
extern void datClearPendingComuEvent(void);
extern void datCancelScheduledComuEvent(void);
extern s32 datIsComuEventRecordValid(const ComuSasoiPrompt* prompt);
extern u32 evtGetCutFlag(s32 index);
extern void datClearComuEventBits(void);
extern void datApplyPendingSocialLinkRankUp(s32 socialLink);
extern void datSetSocialLinkReversedFlag(s32 socialLink, s32 enabled);
extern void datSetSocialLinkBrokenFlag(s32 socialLink, s32 enabled);
extern void datSetLastRomanceLink(s16 socialLink);
extern void datClearSecondComuEvent(void);
extern u8 datIsHeroConditionFlagSet(void);
extern void Comu_ApplyRomanceJealousy(s32 socialLink);
extern const s8 gComuNeglectDays[];
extern u32 datIsSocialLinkIdValid(s16 socialLink);

/* Region call-cast macros */

/* One step of a community event record's state machine (state 0 start, 1 pick the next step, 2 run it, 3 finish); the record is the
 * ComuSasoiCandidate built by Comu_BuildLinkEventCandidate and kept at gGlobalWork.heroStatus.socialLink.event_1e4. Returns 0 once the record is finished. In state 2 the step asks the
 * player to choose between `*answerCount` prompts when `allowAnswers` is set.
 * Retail's state-1 dispatch has eight distinct jump-table targets (the kinds' bodies are identical but for kind 1), so the bodies stay separate. */
// FUN_003C33C0
u32 comuEventExecStep(ComuSasoiCandidate* record, s32* answerCount, s32 allowAnswers)
{
    s32 state;
    s32 step;
    s16 socialLink;
    s16 activeLink;

    state = record->state;
    *answerCount = 0;
    step = record->step;
    switch (record->state)
    {
    case COMU_EVENT_STATE_START:
        datSetActiveSocialLink(record->comuId);
        datClearComuEventBits();
        socialLink = record->comuId;
        if (datGetDaysSinceSocialLinkMet(socialLink) > gComuNeglectDays[socialLink])
        {
            datSetFlag(FLG_COMU_NEGLECTED, 1);
        }
        else
        {
            datSetFlag(FLG_COMU_NEGLECTED, 0);
        }
        record->step = 0;
        record->state = COMU_EVENT_STATE_PICK_STEP;
        break;
    case COMU_EVENT_STATE_PICK_STEP:
        switch (record->kind)
        {
        case COMU_EVENT_HANGOUT:
            if (step < 4)
            {
                record->state = COMU_EVENT_STATE_RUN_STEP;
            }
            else
            {
                record->state = COMU_EVENT_STATE_DONE;
            }
            break;
        case COMU_EVENT_RANKUP:
            if (step < 4)
            {
                if (step == 0)
                {
                    datApplyPendingSocialLinkRankUp(record->comuId);
                }
                record->state = COMU_EVENT_STATE_RUN_STEP;
            }
            else
            {
                record->state = COMU_EVENT_STATE_DONE;
            }
            break;
        case COMU_EVENT_RANKUP_RECORD:
            if (step < 4)
            {
                record->state = COMU_EVENT_STATE_RUN_STEP;
            }
            else
            {
                record->state = COMU_EVENT_STATE_DONE;
            }
            break;
        case COMU_EVENT_REVERSED:
            if (step < 4)
            {
                record->state = COMU_EVENT_STATE_RUN_STEP;
            }
            else
            {
                record->state = COMU_EVENT_STATE_DONE;
            }
            break;
        case COMU_EVENT_BROKEN:
            if (step < 4)
            {
                record->state = COMU_EVENT_STATE_RUN_STEP;
            }
            else
            {
                record->state = COMU_EVENT_STATE_DONE;
            }
            break;
        case COMU_EVENT_MAX_RANK:
            if (step < 4)
            {
                record->state = COMU_EVENT_STATE_RUN_STEP;
            }
            else
            {
                record->state = COMU_EVENT_STATE_DONE;
            }
            break;
        case COMU_EVENT_ROMANCE_STATUS:
            if (step < 4)
            {
                record->state = COMU_EVENT_STATE_RUN_STEP;
            }
            else
            {
                record->state = COMU_EVENT_STATE_DONE;
            }
            break;
        case COMU_EVENT_INVITATION:
            if (step < 4)
            {
                record->state = COMU_EVENT_STATE_RUN_STEP;
            }
            else
            {
                record->state = COMU_EVENT_STATE_DONE;
            }
            break;
        default:
            K_Assert(__FILE__, 0xfb);
            break;
        }
        if (record->state == COMU_EVENT_STATE_RUN_STEP)
        {
            *answerCount = record->step + 1;
            datSetFlag(FLG_COMU_REQ_REVERSE_LINK, 0);
            datSetFlag(FLG_COMU_REQ_REPAIR_LINK, 0);
            datSetFlag(FLG_COMU_REQ_BREAK_LINK, 0);
            datSetFlag(FLG_COMU_REQ_MEND_LINK, 0);
        }
        break;
    case COMU_EVENT_STATE_RUN_STEP:
        if (allowAnswers != 0)
        {
            switch (record->kind)
            {
            case COMU_EVENT_HANGOUT:
                switch (step)
                {
                case 0:
                    if (datIsComuEventRecordValid(&record->prompts[1]) == 1)
                    {
                        if (datIsPendingComuEventMode1() == 1)
                        {
                            record->step = 1;
                        }
                        else if (Comu_HasSpotLink(record) == 1)
                        {
                            datSetActiveSocialLink(record->socialLink);
                            record->step = 2;
                        }
                        else
                        {
                            record->step = 4;
                        }
                    }
                    else if (Comu_HasSpotLink(record) == 1)
                    {
                        datSetActiveSocialLink(record->socialLink);
                        record->step = 2;
                    }
                    else
                    {
                        record->step = 4;
                    }
                    break;
                case 1:
                    datSetFlagOn(FLG_COMU_UNK_0989);
                    if (Comu_HasSpotLink(record) == 1)
                    {
                        socialLink = record->socialLink;
                        datSetActiveSocialLink(socialLink);
                        if (datGetDaysSinceSocialLinkMet(socialLink) > gComuNeglectDays[socialLink])
                        {
                            datSetFlag(FLG_COMU_NEGLECTED, 1);
                        }
                        else
                        {
                            datSetFlag(FLG_COMU_NEGLECTED, 0);
                        }
                        record->step = 2;
                    }
                    else
                    {
                        record->step = 4;
                    }
                    break;
                case 2:
                    if (datSocialLinkLevelIsNotZero(record->socialLink) == 1)
                    {
                        datSetSocialLinkLastMetDay(record->socialLink, datGetDaysSinceApr5());
                    }
                    record->step = 4;
                    break;
                default:
                    K_Assert(__FILE__, 0x14a);
                    break;
                }
                break;
            case COMU_EVENT_RANKUP:
                switch (step)
                {
                case 0:
                    if (datIsComuEventRecordValid(&record->prompts[1]) == 1)
                    {
                        s32 mode = evtGetCutFlag(COMU_CUT_RANKUP_BRANCH);

                        if (mode == 0)
                        {
                            record->step = 1;
                        }
                        else if (mode == 1)
                        {
                            if (datIsComuEventRecordValid(&record->prompts[2]) == 1)
                            {
                                record->step = 2;
                            }
                            else
                            {
                                record->step = 4;
                            }
                        }
                        else
                        {
                            record->step = 1;
                        }
                    }
                    else
                    {
                        record->step = 4;
                    }
                    break;
                case 1:
                    if (datIsComuEventRecordValid(&record->prompts[2]) == 1)
                    {
                        record->step = 2;
                    }
                    else
                    {
                        record->step = 4;
                    }
                    break;
                case 2:
                    if (datIsComuEventRecordValid(&record->prompts[3]) == 1)
                    {
                        record->step = 3;
                    }
                    else
                    {
                        record->step = 4;
                    }
                    break;
                case 3:
                    record->step = 4;
                    break;
                default:
                    K_Assert(__FILE__, 0x182);
                    break;
                }
                break;
            case COMU_EVENT_RANKUP_RECORD:
                record->step = 4;
                break;
            case COMU_EVENT_REVERSED:
                record->step = 4;
                break;
            case COMU_EVENT_BROKEN:
                record->step = 4;
                break;
            case COMU_EVENT_MAX_RANK:
                record->step = 4;
                break;
            case COMU_EVENT_ROMANCE_STATUS:
                record->step = 4;
                break;
            case COMU_EVENT_INVITATION:
                switch (step)
                {
                case 0:
                    if (datIsComuEventRecordValid(&record->prompts[1]) == 0)
                    {
                        K_Assert(__FILE__, 0x199);
                    }
                    if (evtGetCutFlag(8) == 0)
                    {
                        record->step = 1;
                    }
                    else
                    {
                        record->step = 4;
                    }
                    break;
                default:
                    record->step = 4;
                    break;
                }
                break;
            default:
                K_Assert(__FILE__, 0x1aa);
                break;
            }
            record->state = COMU_EVENT_STATE_PICK_STEP;
            if (datIsFlagSet(FLG_COMU_REQ_REVERSE_LINK) == 1)
            {
                datSetSocialLinkReversedFlag(datGetActiveSocialLink(), 1);
            }
            if (datIsFlagSet(FLG_COMU_REQ_REPAIR_LINK) == 1)
            {
                datSetSocialLinkReversedFlag(datGetActiveSocialLink(), 0);
            }
            if (datIsFlagSet(FLG_COMU_REQ_BREAK_LINK) == 1)
            {
                datSetSocialLinkBrokenFlag(datGetActiveSocialLink(), 1);
            }
            if (datIsFlagSet(FLG_COMU_REQ_MEND_LINK) == 1)
            {
                datSetSocialLinkBrokenFlag(datGetActiveSocialLink(), 0);
            }
            if (evtGetCutFlag(COMU_CUT_INVITATION_COMMIT_GATE) == 0 || evtGetCutFlag(COMU_CUT_INVITATION_COMMIT_GATE) == 2)
            {
                if (evtGetCutFlag(COMU_CUT_INVITATION_COMMIT_GATE) == 2)
                {
                    if (datGetSecondComuEvent(&activeLink) == 0)
                    {
                        K_Assert(__FILE__, 0x1ca);
                    }
                    datStampSocialLinkMeetDate(activeLink);
                    datCancelScheduledComuEvent();
                }
                if (comuSasoiCommitInvitation() == 0)
                {
                    K_Assert(__FILE__, 0x1d0);
                }
            }
        }
        break;
    case COMU_EVENT_STATE_DONE:
        switch (record->kind)
        {
        case COMU_EVENT_HANGOUT:
            datAddSocialLinkProgress(record->comuId);
            datResetSocialLinkDaysToReverse(record->comuId);
            break;
        case COMU_EVENT_RANKUP:
            datClearFlag(FLG_COMU_INVITED_BASE + record->comuId);
            datClearFlag(record->comuId + 0x990);
            datResetSocialLinkDaysToReverse(record->comuId);
            break;
        case COMU_EVENT_RANKUP_RECORD:
            datResetSocialLinkDaysToReverse(record->comuId);
            break;
        case COMU_EVENT_REVERSED:
        case COMU_EVENT_BROKEN:
        case COMU_EVENT_ROMANCE_STATUS:
            break;
        case COMU_EVENT_MAX_RANK:
            datResetSocialLinkDaysToReverse(record->comuId);
            break;
        case COMU_EVENT_INVITATION:
            datSetFlagOn(FLG_COMU_INVITED_BASE + record->comuId);
            datResetSocialLinkDaysToReverse(record->comuId);
            break;
        default:
            K_Assert(__FILE__, 0x1f6);
            break;
        }
        switch (record->kind)
        {
        case COMU_EVENT_HANGOUT:
        case COMU_EVENT_RANKUP:
        case COMU_EVENT_INVITATION:
            if (datIsRomanceSocialLink(record->comuId) == 1)
            {
                datSetLastRomanceLink(record->comuId);
                Comu_ApplyRomanceJealousy(record->comuId);
            }
            break;
        }
        datSetSocialLinkLastMetDay(record->comuId, datGetDaysSinceApr5());
        datGetPhysicalCondition(PC_HERO);
        datIsHeroConditionFlagSet();
        switch (record->kind)
        {
        case COMU_EVENT_HANGOUT:
        case COMU_EVENT_RANKUP:
        case COMU_EVENT_RANKUP_RECORD:
        case COMU_EVENT_REVERSED:
        case COMU_EVENT_BROKEN:
        case COMU_EVENT_MAX_RANK:
        case COMU_EVENT_ROMANCE_STATUS:
            datClearPendingComuEvent();
            break;
        case COMU_EVENT_INVITATION:
            datClearSecondComuEvent();
            break;
        default:
            K_Assert(__FILE__, 0x218);
            break;
        }
        break;
    default:
        K_Assert(__FILE__, 0x21c);
        break;
    }
    return state != 3;
}
// FUN_003C3E80
u32 comuEventExecUpdate(ComuSasoiCandidate *event)
{
  s32 answerCount;
  ComuSasoiPrompt *answer;

  answerCount = 0;
  if (comuEventExecStep(event, &answerCount,
                   event->state == 2 && Comu_IsSequenceIdle() == 1) == 1) {
    if (answerCount != 0) {
      answer = &event->prompts[answerCount - 1];
      Comu_StartFieldEventSeq(answer->eventId, answer->variantId, answer->flag);
    }
  } else {
    return 0;
  }
  return 1;
}

// FUN_003C3F40


u8 *comuGetEventPlaceName(u32 placeId)
{
  int index;

  index = placeId & 0xff;
  if (index >= 0x2a) {
    return 0;
  }

  return gComuEventPlaceNames[index];
}

// FUN_003C3F80


u8* comuGetLinkTitle(s32 socialLink)
{
  u8* result;

  if (datIsSocialLinkIdValid(socialLink) == 0)
  {
    result = NULL;
  }
  else
  {
    result = gComuLinkTitles[socialLink];
  }

  return result;
}

// FUN_003C3FE0


u8* comuGetLinkShortName(s32 socialLink)
{
  u8* result;

  if (datIsSocialLinkIdValid(socialLink) == 0)
  {
    result = NULL;
  }
  else
  {
    result = gComuLinkShortNames[socialLink];
  }

  return result;
}

