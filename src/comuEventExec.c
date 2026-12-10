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


extern u8 *PTR_DAT_006a3590[]; // per-entry command table (retail uses lui)


extern u8 *PTR_DAT_006a36a0[]; // per-entry command table (retail uses lui)
extern u8 *PTR_DAT_006a38e0[]; // per-entry command table (retail uses lui)

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
/* This unit does not include Main/g_data.h: retail reads func_0016e850's result (days since the link was met) without re-extending it, so it is
 * declared s32 here instead of g_data.h's s16, and the other results below are read as full words with no mask after the call. */
extern s16 datGetActiveSocialLink(void);
extern s16 datGetDaysSinceApr5(void);
extern u16 datGetPhysicalCondition(s16 pcId);
extern void func_0016e670(s16 socialLink);
extern void func_0016e7a0(s16 socialLink, s16 day);
extern void FUN_00172890(void);
extern void FUN_00172b20(void);
extern s32 FUN_00172750(const ComuSasoiPrompt* prompt);
extern u32 evtGetCutFlag(s32 index);
extern void FUN_001727e0(void);
extern void FUN_001725a0(s32 socialLink);
extern void datSetSocialLinkReversedFlag(s32 socialLink, s32 enabled);
extern void FUN_00172200(s32 socialLink, s32 enabled);
extern void FUN_00172ab0(s16 personaId);
extern void FUN_00172ae0(void);
extern u8 FUN_00172860(void);
extern void FUN_003bdbd0(s32 socialLink);
extern const s8 gComuNeglectDays[];
extern u32 datIsSocialLinkIdValid(s16 socialLink);

/* Region call-cast macros */

/* One step of a community event record's state machine (state 0 start, 1 pick the next step, 2 run it, 3 finish); the record is the
 * ComuSasoiCandidate built by FUN_003be8e0 and kept at gGlobalWork.heroStatus.socialLink.event_1e4. Returns 0 once the record is finished. In state 2 the step asks the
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
        FUN_001727e0();
        socialLink = record->comuId;
        if (func_0016e850(socialLink) > gComuNeglectDays[socialLink])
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
                    FUN_001725a0(record->comuId);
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
                    if (FUN_00172750(&record->prompts[1]) == 1)
                    {
                        if (FUN_00172a30() == 1)
                        {
                            record->step = 1;
                        }
                        else if (FUN_003be1a0(record) == 1)
                        {
                            datSetActiveSocialLink(record->socialLink);
                            record->step = 2;
                        }
                        else
                        {
                            record->step = 4;
                        }
                    }
                    else if (FUN_003be1a0(record) == 1)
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
                    if (FUN_003be1a0(record) == 1)
                    {
                        socialLink = record->socialLink;
                        datSetActiveSocialLink(socialLink);
                        if (func_0016e850(socialLink) > gComuNeglectDays[socialLink])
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
                        func_0016e7a0(record->socialLink, datGetDaysSinceApr5());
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
                    if (FUN_00172750(&record->prompts[1]) == 1)
                    {
                        s32 mode = evtGetCutFlag(9);

                        if (mode == 0)
                        {
                            record->step = 1;
                        }
                        else if (mode == 1)
                        {
                            if (FUN_00172750(&record->prompts[2]) == 1)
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
                    if (FUN_00172750(&record->prompts[2]) == 1)
                    {
                        record->step = 2;
                    }
                    else
                    {
                        record->step = 4;
                    }
                    break;
                case 2:
                    if (FUN_00172750(&record->prompts[3]) == 1)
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
                    if (FUN_00172750(&record->prompts[1]) == 0)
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
                FUN_00172200(datGetActiveSocialLink(), 1);
            }
            if (datIsFlagSet(FLG_COMU_REQ_MEND_LINK) == 1)
            {
                FUN_00172200(datGetActiveSocialLink(), 0);
            }
            if (evtGetCutFlag(7) == 0 || evtGetCutFlag(7) == 2)
            {
                if (evtGetCutFlag(7) == 2)
                {
                    if (FUN_00172c50(&activeLink) == 0)
                    {
                        K_Assert(__FILE__, 0x1ca);
                    }
                    FUN_00172cc0(activeLink);
                    FUN_00172b20();
                }
                if (FUN_003c30b0() == 0)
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
            func_0016e670(record->comuId);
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
            if (FUN_00172a50(record->comuId) == 1)
            {
                FUN_00172ab0(record->comuId);
                FUN_003bdbd0(record->comuId);
            }
            break;
        }
        func_0016e7a0(record->comuId, datGetDaysSinceApr5());
        datGetPhysicalCondition(PC_HERO);
        FUN_00172860();
        switch (record->kind)
        {
        case COMU_EVENT_HANGOUT:
        case COMU_EVENT_RANKUP:
        case COMU_EVENT_RANKUP_RECORD:
        case COMU_EVENT_REVERSED:
        case COMU_EVENT_BROKEN:
        case COMU_EVENT_MAX_RANK:
        case COMU_EVENT_ROMANCE_STATUS:
            FUN_00172890();
            break;
        case COMU_EVENT_INVITATION:
            FUN_00172ae0();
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
u32 func_003c3e80(ComuSasoiCandidate *event)
{
  s32 answerCount;
  ComuSasoiPrompt *answer;

  answerCount = 0;
  if (comuEventExecStep(event, &answerCount,
                   event->state == 2 && FUN_003bf130() == 1) == 1) {
    if (answerCount != 0) {
      answer = &event->prompts[answerCount - 1];
      FUN_003bf180(answer->eventId, answer->arg, answer->flag);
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

  return PTR_DAT_006a3590[index];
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
    result = PTR_DAT_006a38e0[socialLink];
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
    result = PTR_DAT_006a36a0[socialLink];
  }

  return result;
}

