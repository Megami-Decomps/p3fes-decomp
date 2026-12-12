#include "rw/rwcore.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "include_asm.h"
#include "comuTimerSequence.h"
#include "comuSasoi.h"
#include "datCalendar.h"
#include "Main/g_data.h"
#include "Main/datSocialLink.h"
#include "g_flags.h"
#include "Event/mt_evtMessage.h"
#include "Event/mt_miscRandom.h"
#include "Event/mt_misc.h"
#include "Kosaka/k_assert.h"
#include "Scene/mt_scene.h"
#include "Event/mt_evtMisc.h"
#include "Scene/mt_sceneFunc.h"
#include "Main/admini.h"
#include "Main/Battle/Data/datCalc.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "pcId.h"
#include "datCalendarCondition.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "hsndIds.h"
typedef u32 undefined3;
typedef u32 int3;

typedef enum RevMailSeqState
{
    REVMAIL_STATE_COLLECT_LINKS = 0x0, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_REQUEST_FILE = 0x1, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_WAIT_FILE = 0x2, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_INIT_INDEX = 0x3, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_REQUEST_INTRO_MESSAGE = 0x4, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_WAIT_INTRO_MESSAGE = 0x5, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_NEXT_MAIL = 0x6, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_START_MAIL_ANIMATION = 0x7, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_WAIT_MAIL_SOUND = 0x8, // Provisional name: The timer may belong to the animation rather than the sound
    REVMAIL_STATE_SHOW_LINK_NAMES = 0x9, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_WAIT_LINK_NAMES = 0xa, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_REQUEST_LINK_TEXT = 0xb, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_WAIT_LINK_TEXT_CHECK_REVERSAL = 0xc, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_REQUEST_REVERSAL_MESSAGE = 0xd, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_WAIT_REVERSAL_MESSAGE = 0xe, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_START_CARD_EFFECT = 0xf, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_WAIT_CARD_EFFECT = 0x10, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_START_PAUSE = 0x13, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_WAIT_PAUSE = 0x14, // Provisional name: The mail phase is inferred from the task, not a play trace
    REVMAIL_STATE_DONE = 0x15, // Provisional name: The mail phase is inferred from the task, not a play trace
} RevMailSeqState;

#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

extern u32 gComuTimerCancelLinkId;
extern s32 gComuTimerInvitingLinkId;
extern ComuSasoiCandidate gComuTimerPendingEvent;
// Provisional name: the tree code of that state sets state 3 when the gate is zero and then overwrites it so what the gate suppresses is not certain
extern u32 gComuTimerSchoolMorningSceneGate;

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void* comuTimerStepStartInvitation(KwlnTask* task);
void* comuTimerStepRollInvitation(KwlnTask* task);
void* comuTimerStepAsaHolidayHidukeMessage(KwlnTask* task);
void* comuTimerStepAsaHolidayMeeting(KwlnTask* task);
void* comuTimerStepCheckAppointment(KwlnTask* task);
void* comuTimerStepAsaHoliday(KwlnTask* task);
void* comuTimerStepAsaStoryEvent(KwlnTask* task);
void* comuTimerStepAsaAprilAssemblies(KwlnTask* task);
void* comuTimerStepAsaSchoolScene(KwlnTask* task);
void* comuTimerStepAsaSchoolHidukeMessage(KwlnTask* task);
void* comuTimerStepAsaCheckHidukeDue(KwlnTask* task);
void* comuTimerStepAsaSchoolDay(KwlnTask* task);
void* comuTimerStepEnterYourRoom(KwlnTask* task);
void* comuTimerStepGogoHoliday(KwlnTask* task);
u32 comuTimerFindClassEvent(u32 *eventId,u32 *eventArg1,u32 *eventArg2);
void* comuTimerStepClass(KwlnTask* task);
void* comuTimerStepHiruSasoi(KwlnTask* task);
void* comuTimerStepHiruyasumiEntry(KwlnTask* task);
void* comuTimerStepEnterClassroom2F(KwlnTask* task);
void* comuTimerStepHoukagoNoEvent(KwlnTask* task);
void* comuTimerStepHoukagoLinkEvent(KwlnTask* task);
void* comuTimerStepHoukago(KwlnTask* task);
void* comuTimerStepYoruEnterDorm(KwlnTask* task);
void comuTimerDestroyProcessTask(KwlnTask* task);
void* comuTimerUpdateRevMailSeqTask(KwlnTask* task);
void comuTimerDestroyRevMailSeqTask(KwlnTask* task);

s32 datCollectLinksMetToday(s32* outSocialLinks);
u32 MT_Scene_ChangeResMotionById(u16 resId, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed);
u8* comuGetLinkShortName(s32 socialLink);
s16 datGetSocialLinkDaysToReverse(s32 socialLink);
void datSetSocialLinkReversedFlag(s32 socialLink, s32 enabled);

/* Step helpers shared by the comu timer sequence functions */




static inline void ComuTimerWork_Reset(ComuTimerWork* work)
{
    work->state = 0;
    work->timer = 0;
    work->timerMax = 0;
    work->unused0c = 0;
    work->unused10 = 0;
    work->unused14 = 0;
}

// Counts the wait down; true on the frame it reaches the limit
static inline int ComuTimerWork_Tick(ComuTimerWork* work)
{
    int done;

    if (work->timer >= work->timerMax) {
        work->timer = 0;
        work->timerMax = 0;
        done = 1;
    } else {
        work->timer++;
        done = 0;
    }
    return done;
}

// True once the admini sequence requested by the step has finished
static inline int ComuAdminiSeqDone(void)
{
    int done;

    if (adminiGetNowSeqId() == 0 && adminiGetNextSeqId() == -1) {
        done = 1;
    } else {
        done = 0;
    }
    return done;
}
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */


/* Step: makes the inviting link the active social link and plays event 0x329 (the invitation message), then waits for
 * the sequence to end. */
// FUN_003BF720
void* comuTimerStepStartInvitation(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work) == 1) {
            ComuTimerSeqReq req;
            s32 invitingLink;

            datSetActiveSocialLink(gComuTimerInvitingLinkId);
            invitingLink = gComuTimerInvitingLinkId;
            memset(&req, 0, sizeof(req));
            req.eventId = COMU_EVENT_NO_INVITATION;
            req.variantId = 1;
            req.subVariantId = invitingLink;
            adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, sizeof(req), 0);
            work->state = 2;
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        if (evtGetCutFlag(0) == 0) {
            K_ASSERT(comuSasoiCommitInvitation() != 0, 0x1a9);
            return KWLNTASK_STOP;
        }
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003BF8E0
void* comuTimerStepRollInvitation(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;

    work = kwlnTaskGetWorkData(task);
    if (comuSasoiPickRandomInviter(&gComuTimerInvitingLinkId) == 1) {
        ComuTimerWork_Reset(work);
        next = (void*)comuTimerStepStartInvitation;
    } else {
        next = KWLNTASK_STOP;
    }
    return next;
}
/* Step: on the holiday early morning plays event 0x32b (the day's plans / notices, in the hero's room), then
 * continues with the invitation roll. */
// FUN_003BF950
void* comuTimerStepAsaHolidayHidukeMessage(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;

    work = kwlnTaskGetWorkData(task);
    datGetSocialLinkBlock();
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work) == 1) {
            memset(&req, 0, sizeof(req));
            req.eventId = COMU_EVENT_NO_HOLIDAY_HIDUKE_MESSAGE;
            req.variantId = 1;
            req.subVariantId = 0;
            adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
            work->state = 2;
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        ComuTimerWork_Reset(work);
        return comuTimerStepRollInvitation;
    }
    return KWLNTASK_CONTINUE;
}
/* Step: plays event 0x328, the day-off wake-up scene ('There's no school today. You are meeting someone today.') for
 * the pending appointment record, then stops. */
// FUN_003BFAE0
void* comuTimerStepAsaHolidayMeeting(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;

    work = kwlnTaskGetWorkData(task);
    datGetSocialLinkBlock();
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            memset(&req, 0, sizeof(req));
            req.eventId = COMU_EVENT_NO_HOLIDAY_WAKEUP;
            req.variantId = 1;
            req.subVariantId = 0;
            adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
            work->state = 2;
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
/* Step: plays event 0x32a, the text message with which a link cancels the day's plans, and clears the pending
 * appointment record; then continues with comuTimerStepAsaHolidayHidukeMessage. */
// FUN_003BFC50
void* comuTimerStepAppointmentCancelEvent(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;
    u32 linkId;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        linkId = gComuTimerCancelLinkId;
        memset(&req, 0, sizeof(req));
        req.eventId = COMU_EVENT_NO_APPOINTMENT_CANCEL_TEXT;
        req.variantId = 1;
        req.subVariantId = linkId;
        adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
        work->state = 2;
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            datCancelScheduledComuEvent();
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        ComuTimerWork_Reset(work);
        return comuTimerStepAsaHolidayHidukeMessage;
    }
    return KWLNTASK_CONTINUE;
}
/* Step: inspects the pending appointment record: maxed / reversed / broken link -> cancel step, otherwise commits its
 * request and plays the appointment event; no record -> the holiday morning event. */
// FUN_003BFDB0
void* comuTimerStepCheckAppointment(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;
    s16 linkId;
    char kind;

    work = kwlnTaskGetWorkData(task);
    if (datGetSecondComuEvent(&linkId) != 0) {
        kind = FUN_0016dba0(linkId);
        if (kind == 10) {
            gComuTimerCancelLinkId = linkId + 0x1e;
            ComuTimerWork_Reset(work);
            next = (void*)comuTimerStepAppointmentCancelEvent;
        } else if (datIsSocialLinkReversedOrPending(linkId) == 1 || datIsSocialLinkBroken(linkId) == 1) {
            gComuTimerCancelLinkId = (int)linkId;
            ComuTimerWork_Reset(work);
            next = (void*)comuTimerStepAppointmentCancelEvent;
        } else {
            K_ASSERT(comuSasoiRebuildInvitation(linkId) != 0, 0x249);
            K_ASSERT(comuSasoiRecommitInvitation() != 0, 0x24b);
            ComuTimerWork_Reset(work);
            next = (void*)comuTimerStepAsaHolidayMeeting;
        }
    } else {
        ComuTimerWork_Reset(work);
        next = (void*)comuTimerStepAsaHolidayHidukeMessage;
    }
    return next;
}
// FUN_003BFF40
void* comuTimerStepAsaHoliday(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    Comu_AdvanceReverseCountdowns();
    ComuTimerWork_Reset(work);
    return comuTimerStepCheckAppointment;
}
static inline u32 comuOutingDateMatches(const ComuFixedOuting* outing, s32 month, s32 day)
{
    u32 entryDay = outing->day;
    u32 entryMonth = outing->month;
    if (entryMonth == 0xff) {
        if (clndIsDateConditionMet(entryDay, month, day) == 1) {
            return 1;
        }
        return 0;
    }
    if (month == entryMonth && day == entryDay) {
        return 1;
    }
    return 0;
}

/* measured: comuTimerFindSchoolSceneEvent nd 729 -> 0; keep the agenda table bases and the
 * independent counts/cursors live across the calendar and random calls. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Looks up today's school-morning scene in the comu table agenda: fixed-date lists A / B give events 0x322 / 0x323,
 * the random lists pick one of up to 10 matching rows with a 20 % chance; returns the event id, variant 1 and the
 * row's scene argument. */
// FUN_003bffa0
u32 comuTimerFindSchoolSceneEvent(u32* eventId, u32* argument1, u32* argument2)
{
    const ComuOutingAgenda* agenda;
    s32 i;
    s32 month;
    s32 day;
    u32 eventArgument;
    s32 matchCount;
    s32 eligible[10];
    u32 found;
    const ComuFixedOuting* fixedA;
    s32 fixedACount;
    const ComuFixedOuting* fixedB;
    s32 fixedBCount;
    const ComuRandomOuting* randomA;
    s32 randomACount;
    const ComuRandomOuting* randomB;
    s32 randomBCount;

    agenda = Comu_GetOutingAgenda();
    found = 0;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    fixedA = agenda->fixedA;
    fixedACount = agenda->fixedACount;

    for (i = 0; i < fixedACount; i++) {
        if (comuOutingDateMatches(&fixedA[i], month, day) == 1) {
            found = 1;
            eventArgument = fixedA[i].argument;
            break;
        }
    }
    if (found == 1) {
        *eventId = COMU_EVENT_NO_MORNING_SCENE_A;
        *argument1 = 1;
        *argument2 = eventArgument;
        return 1;
    }
    fixedB = agenda->fixedB;
    fixedBCount = agenda->fixedBCount;
    for (i = 0; i < fixedBCount; i++) {
        if (comuOutingDateMatches(&fixedB[i], month, day) == 1) {
            found = 1;
            eventArgument = fixedB[i].argument;
            break;
        }
    }
    if (found == 1) {
        *eventId = COMU_EVENT_NO_MORNING_SCENE_B;
        *argument1 = 1;
        *argument2 = eventArgument;
        return 1;
    }
    randomA = agenda->randomA;
    randomACount = agenda->randomACount;
    matchCount = 0;
    for (i = 0; i < randomACount; i++) {
        const ComuRandomOuting* outing = &randomA[i];
        if (Comu_IsDateInRange(month, day, outing->firstMonth, outing->firstDay,
                         outing->lastMonth, outing->lastDay) == 1) {
            eligible[matchCount] = i;
            matchCount++;
        }
        if (matchCount >= 10) {
            break;
        }
    }
    if (matchCount > 0) {
        s32 choice = eligible[mtMiscRandomRange(matchCount)];
        u32 argument = randomA[choice].argument;
        if (mtMiscRandomPercentBelow(20) == 1) {
            *eventId = COMU_EVENT_NO_MORNING_SCENE_A;
            *argument1 = 1;
            *argument2 = argument;
            return 1;
        }
    }
    /* The second range list has its own search count and cursor. */
    {
        s32 secondaryCount;
        s32 secondaryIndex;
        randomB = agenda->randomB;
        randomBCount = agenda->randomBCount;
        secondaryCount = 0;
        for (secondaryIndex = 0; secondaryIndex < randomBCount; secondaryIndex++) {
            const ComuRandomOuting* outing = &randomB[secondaryIndex];
            if (Comu_IsDateInRange(month, day, outing->firstMonth, outing->firstDay,
                             outing->lastMonth, outing->lastDay) == 1) {
                eligible[secondaryCount] = secondaryIndex;
                secondaryCount++;
            }
            if (secondaryCount >= 10) {
                break;
            }
        }
        if (secondaryCount > 0) {
            s32 choice = eligible[mtMiscRandomRange(secondaryCount)];
            u32 argument = randomB[choice].argument;
            if (mtMiscRandomPercentBelow(20) == 1) {
                *eventId = COMU_EVENT_NO_MORNING_SCENE_B;
                *argument1 = 1;
                *argument2 = argument;
                return 1;
            }
        }
    }
    return 0;
}

#pragma pop
/* Step: last step of the school-day early morning, starts event 0x8c (variant 4, a story briefing; its script decides
 * whether it plays) and stops. */
// FUN_003C03F0
void* comuTimerStepAsaStoryEvent(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        if (gComuTimerSchoolMorningSceneGate == 0) {
            work->state = 3;
        }
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            memset(&req, 0, sizeof(req));
            req.eventId = COMU_EVENT_NO_STORY_BRIEFING;
            req.variantId = 4;
            req.subVariantId = 0;
            adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
            work->state = 2;
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
/* Step: on April 21 / April 27 raises the started flag and plays the morning assembly event 0x8d / 0x6f, any other
 * day does nothing; continues with comuTimerStepAsaStoryEvent. */
// FUN_003C0570
void* comuTimerStepAsaAprilAssemblies(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq reqApr21;
    ComuTimerSeqReq reqApr27;
    int month;
    int day;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            month = clndGetCurrentMonth();
            day = clndGetCurrentDay();
            if (month == CALENDAR_MONTH_APRIL && day == 0x15) {
                datSetFlagOn(FLG_EVENT_APR_21_STARTED);
                gComuTimerSchoolMorningSceneGate = 0;
                memset(&reqApr21, 0, sizeof(reqApr21));
                reqApr21.eventId = 0x8d;
                reqApr21.variantId = 1;
                reqApr21.subVariantId = 0;
                adminiChangeSeq(ADMINI_SEQ_FIELD2, &reqApr21, 0x1c, 0);
                work->state = 2;
            } else if (month == CALENDAR_MONTH_APRIL && day == 0x1b) {
                datSetFlagOn(FLG_EVENT_APR_27_STARTED);
                gComuTimerSchoolMorningSceneGate = 0;
                memset(&reqApr27, 0, sizeof(reqApr27));
                reqApr27.eventId = 0x6f;
                reqApr27.variantId = 2;
                reqApr27.subVariantId = 0;
                adminiChangeSeq(ADMINI_SEQ_FIELD2, &reqApr27, 0x1c, 0);
                work->state = 2;
            } else {
                work->state = 3;
            }
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        ComuTimerWork_Reset(work);
        return comuTimerStepAsaStoryEvent;
    }
    return KWLNTASK_CONTINUE;
}
/* Step: plays today's school-morning scene from comuTimerFindSchoolSceneEvent when there is one, then continues with the April assemblies. */
// FUN_003C07C0
void* comuTimerStepAsaSchoolScene(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;
    u32 eventId;
    u32 variantId;
    u32 subVariantId;
    u32 reqEventId;
    u32 reqParam1;
    u32 reqParam2;

    work = kwlnTaskGetWorkData(task);
    eventId = 0;
    variantId = 0;
    subVariantId = 0;
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            if (comuTimerFindSchoolSceneEvent(&eventId, &variantId, &subVariantId) == 0) {
                work->state = 3;
            } else {
                gComuTimerSchoolMorningSceneGate = 0;
                reqParam2 = subVariantId;
                reqParam1 = variantId;
                reqEventId = eventId;
                memset(&req, 0, sizeof(req));
                req.eventId = reqEventId;
                req.variantId = reqParam1;
                req.subVariantId = reqParam2;
                adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
                work->state = 2;
            }
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        ComuTimerWork_Reset(work);
        return comuTimerStepAsaAprilAssemblies;
    }
    return KWLNTASK_CONTINUE;
}
/* Step: plays event 0x321 (taken when FLG_CLND_MORNING_EVENT_321_DUE is set), then continues with the school-morning scene step
 * comuTimerStepAsaSchoolScene. */
// FUN_003C09A0
void* comuTimerStepAsaSchoolHidukeMessage(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            gComuTimerSchoolMorningSceneGate = 0;
            memset(&req, 0, sizeof(req));
            req.eventId = COMU_EVENT_NO_SCHOOL_HIDUKE_MESSAGE;
            req.variantId = 1;
            req.subVariantId = 0;
            adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
            work->state = 2;
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            if (evtGetCutFlag(0) == 0) {
                return KWLNTASK_STOP;
            }
            ComuTimerWork_Reset(work);
            return comuTimerStepAsaSchoolScene;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
// Provisional name: what the flag FLG_CLND_MORNING_EVENT_321_DUE means (the name follows the two next steps, 'Hiduke' = date message) | runev1 run, still open: what the flag means (it was never set)
// FUN_003C0B30
void* comuTimerStepAsaCheckHidukeDue(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;

    work = kwlnTaskGetWorkData(task);
    datGetPhysicalCondition(PC_HERO);
    if (datIsFlagSet(FLG_CLND_MORNING_EVENT_321_DUE) == 1) {
        ComuTimerWork_Reset(work);
        next = (void*)comuTimerStepAsaSchoolHidukeMessage;
    } else {
        ComuTimerWork_Reset(work);
        next = (void*)comuTimerStepAsaSchoolScene;
    }
    return next;
}
// FUN_003C0BD0
void* comuTimerStepAsaSchoolDay(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    Comu_AdvanceReverseCountdowns();
    gComuTimerSchoolMorningSceneGate = 1;
    ComuTimerWork_Reset(work);
    return comuTimerStepAsaCheckHidukeDue;
}
// FUN_003C0C30
void* comuTimerStepEnterYourRoom(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuFieldSeqReq req;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        memset(&req, 0, sizeof(req));
        req.majorId = 7;
        req.minorId = 1;
        req.entryId = 0;
        req.altMinorId = 0;
        adminiChangeSeq(ADMINI_SEQ_FIELD, &req, 0x1c, 0);
        work->state = 1;
        break;
    case 1:
        if (ComuAdminiSeqDone() == 1) {
            return KWLNTASK_STOP;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C0D20
void* comuTimerStepGogoHoliday(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;
    s16 linkId;

    work = kwlnTaskGetWorkData(task);
    if (datGetSecondComuEvent(&linkId) != 0) {
        ComuTimerWork_Reset(work);
        next = (void*)comuTimerStepRunSecondEvent;
    } else {
        ComuTimerWork_Reset(work);
        next = (void*)comuTimerStepEnterYourRoom;
    }
    return next;
}
/* measured: comuTimerFindClassEvent nd 112 -> 0 with opt_loop_invariants on */
#pragma push
#pragma opt_loop_invariants on
// FUN_003C0DB0
u32 comuTimerFindClassEvent(u32* eventId, u32* eventArg1, u32* eventArg2)
{
    ComuTable* data;
    const ComuClassEvent* row;
    s32 count;
    s32 index;
    u32 month;
    u32 day;
    u32 phase;

    data = Comu_GetTable();
    count = data->classEventCount;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    phase = datGetTime();

    for (index = 0; index < count; ++index) {
        const ComuClassEvent* events = data->classEvents;
        row = &events[index];
        if (month == row->month && day == row->day) {
            if (row->afternoon == 0) {
                if (phase == CALENDAR_TIME_MORNING) {
                    // Output writes can alias the schedule pointer; retail reloads it.
                    *eventId = row->eventId;
                    events = data->classEvents;
                    *eventArg1 = events[index].arg1;
                    events = data->classEvents;
                    *eventArg2 = events[index].arg2;
                    return 1;
                }
            } else if (phase == CALENDAR_TIME_AFTERNOON) {
                *eventId = row->eventId;
                events = data->classEvents;
                *eventArg1 = events[index].arg1;
                events = data->classEvents;
                *eventArg2 = events[index].arg2;
                return 1;
            }
        }
    }
    return 0;
}
#pragma pop
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset

/* Step: plays the day's class scene of the morning or afternoon period (comuTimerFindClassEvent, events 0x325..0x327)
 * and remembers in FLG_COMU_MORNING_CLASS_DONE that the morning one ran. */
// FUN_003C0F20
void* comuTimerStepClass(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;
    u32 eventId;
    u32 variantId;
    u32 subVariantId;
    u32 reqEventId;
    u32 reqParam1;
    u32 reqParam2;
    u8 timeSlot;

    work = kwlnTaskGetWorkData(task);
    datGetSocialLinkBlock();
    clndGetCurrentMonth();
    clndGetCurrentDay();
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        timeSlot = datGetTime();
        if (timeSlot == CALENDAR_TIME_AFTERNOON && datIsFlagSet(FLG_COMU_MORNING_CLASS_DONE) == 1) {
            return KWLNTASK_STOP;
        }
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            if (comuTimerFindClassEvent(&eventId, &variantId, &subVariantId) == 1) {
                reqParam2 = subVariantId;
                reqParam1 = variantId;
                reqEventId = eventId;
                memset(&req, 0, sizeof(req));
                req.eventId = reqEventId;
                req.variantId = reqParam1;
                req.subVariantId = reqParam2;
                adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
                work->state = 2;
            } else {
                return KWLNTASK_STOP;
            }
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        timeSlot = datGetTime();
        if (timeSlot == CALENDAR_TIME_MORNING) {
            datSetFlagOn(FLG_COMU_MORNING_CLASS_DONE);
        }
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
/* Step: builds the list of links that may invite at lunch (comuSasoi) and plays event 0x32c (variant 2), the noon invitation. */
// FUN_003C1150
void* comuTimerStepHiruSasoi(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            if (comuSasoiBuildCandidates(0, 0, 0) == 1) {
                work->state = 2;
            } else {
                return KWLNTASK_STOP;
            }
        }
        break;
    case 2:
        memset(&req, 0, sizeof(req));
        req.eventId = COMU_EVENT_NO_LUNCH_INVITATION;
        req.variantId = 2;
        req.subVariantId = 0;
        adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
        work->state = 3;
        break;
    case 3:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 4;
        }
        break;
    case COMU_TIMER_PHASE_LUNCH_FINISH:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C1300
void* comuTimerStepHiruyasumiEntry(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    ComuTimerWork_Reset(work);
    return comuTimerStepHiruSasoi;
}
// FUN_003C1340
void* comuTimerStepEnterClassroom2F(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuFieldSeqReq req;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        memset(&req, 0, sizeof(req));
        req.majorId = 6;
        req.minorId = 3;
        req.entryId = 2;
        req.altMinorId = 0;
        adminiChangeSeq(ADMINI_SEQ_FIELD, &req, 0x1c, 0);
        work->state = 1;
        break;
    case 1:
        if (ComuAdminiSeqDone() == 1) {
            return KWLNTASK_STOP;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
// Provisional name: that the record it returns is owned by the 'comu timer sequence' (named from its only caller mt_evtLoadSave)
// FUN_003C1430


ComuSasoiCandidate* comuTimerGetPendingEvent(void)



{

  return &gComuTimerPendingEvent;

}
/* Step: After School with no pending social event; waits two frames and continues with the Classroom 2-F entry. */
// FUN_003C1440
void* comuTimerStepHoukagoNoEvent(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            ComuTimerWork_Reset(work);
            return comuTimerStepEnterClassroom2F;
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            if (evtGetCutFlag(0) == 0) {
                datSetPendingComuEvent(&gComuTimerPendingEvent);
                ComuTimerWork_Reset(work);
                return comuTimerStepRunPendingEventThenField2;
            }
            ComuTimerWork_Reset(work);
            return comuTimerStepEnterClassroom2F;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
/* Step: After School with a pending social event: plays the lead-in event 0x334 (link types 0 / 2) or 0x335 (type 1)
 * for its link, then runs the pending event. */
// Provisional name: never ran in a social-link After School: the lead-in events 0x334 / 0x335 are read from the body and E820_001
// FUN_003C15D0
void* comuTimerStepHoukagoLinkEvent(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq reqA;
    ComuTimerSeqReq reqB;
    int linkId;
    int type;

    work = kwlnTaskGetWorkData(task);
    work->snapshot
 = datGetSocialLinkBlock()->event_1e4;
    linkId = work->snapshot.comuId;
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 3;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            type = comuDataGetLinkType(linkId);
            switch (type) {
            case 0:
            case 2:
                memset(&reqA, 0, sizeof(reqA));
                reqA.eventId = 0x334;
                reqA.variantId = 1;
                reqA.subVariantId = linkId;
                adminiChangeSeq(ADMINI_SEQ_FIELD2, &reqA, 0x1c, 0);
                break;
            case 1:
                memset(&reqB, 0, sizeof(reqB));
                reqB.eventId = 0x335;
                reqB.variantId = 1;
                reqB.subVariantId = linkId;
                adminiChangeSeq(ADMINI_SEQ_FIELD2, &reqB, 0x1c, 0);
                break;
            }
            work->state = 2;
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case COMU_TIMER_PHASE_FINISH:
        ComuTimerWork_Reset(work);
        return comuTimerStepRunPendingEventThenField2;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C1810
void* comuTimerStepHoukago(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        if (datHasPendingComuEvent() == 1) {
            ComuTimerWork_Reset(work);
            next = (void*)comuTimerStepHoukagoLinkEvent;
        } else {
            ComuTimerWork_Reset(work);
            next = (void*)comuTimerStepHoukagoNoEvent;
        }
        break;
    default:
        next = KWLNTASK_CONTINUE;
        break;
    }
    return next;
}
/* Step: the evening start: puts the player in his room (FLG_CLND_EVENING_IN_ROOM) or the dorm lounge. */
// FUN_003C18C0
void* comuTimerStepYoruEnterDorm(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuFieldSeqReq reqA;
    ComuFieldSeqReq reqB;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case COMU_TIMER_PHASE_DELAY:
        if (ComuTimerWork_Tick(work)) {
            if (datIsFlagSet(FLG_CLND_EVENING_IN_ROOM) == 1) {
                memset(&reqA, 0, sizeof(reqA));
                reqA.majorId = 7;
                reqA.minorId = 1;
                reqA.entryId = 5;
                reqA.altMinorId = 0;
                adminiChangeSeq(ADMINI_SEQ_FIELD, &reqA, 0x1c, 0);
            } else {
                memset(&reqB, 0, sizeof(reqB));
                reqB.majorId = 7;
                reqB.minorId = 2;
                reqB.entryId = 0;
                reqB.altMinorId = 0;
                adminiChangeSeq(ADMINI_SEQ_FIELD, &reqB, 0x1c, 0);
            }
            work->state = 2;
        }
        break;
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
        if (ComuAdminiSeqDone() == 1) {
            return KWLNTASK_STOP;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_003C1A70
void comuTimerDestroyProcessTask(KwlnTask* task)
{
    void* work;

    work = kwlnTaskGetWorkData(task);
    RwFree(work);
}
/* W389 pragma pair: opt_lifetimes on + opt_propagation off; without nd=91/object=624, with nd=40/object=624; window=624. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_propagation off
/* Creates the 'comuTimerProcess' task for a time slot: picks the first step by slot and holiday test (1 early
 * morning: comuTimerStepAsaHoliday on a Sunday / holiday, comuTimerStepAsaSchoolDay otherwise; 2 morning and 4
 * afternoon: comuTimerStepClass on school days, on a holiday afternoon comuTimerStepGogoHoliday; 3 lunch:
 * comuTimerStepHiruyasumiEntry, not on a holiday; 5 After School: comuTimerStepHoukago, not on a holiday; 6 evening:
 * comuTimerStepYoruEnterDorm; 7 late night: comuTimerStepLateNightEnterYourRoom), allocates a ComuTimerWork and returns the task, or 0 when
 * the slot has no step. */
// FUN_003C1AB0
u32 comuTimerCreateProcessTask(KwlnTask* parent, u32 timeSlot)
{
    KwlnTaskUpdateFunc step;
    s32 month;
    s32 day;
    ComuTimerWork* work;

    step = NULL;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    switch (timeSlot) {
    case CALENDAR_TIME_EARLY_MORNING:
        if (clndIsDateConditionMet(CALENDAR_COND_HOLIDAY_OR_SUNDAY, month, day) == 1) {
            step = comuTimerStepAsaHoliday;
        } else {
            step = comuTimerStepAsaSchoolDay;
        }
        break;
    case CALENDAR_TIME_MORNING:
        if (clndIsDateConditionMet(CALENDAR_COND_HOLIDAY_OR_SUNDAY, month, day) != 1) {
            step = comuTimerStepClass;
        }
        break;
    case CALENDAR_TIME_LUNCH:
        if (clndIsDateConditionMet(CALENDAR_COND_HOLIDAY_OR_SUNDAY, month, day) == 0) {
            step = comuTimerStepHiruyasumiEntry;
        }
        break;
    case CALENDAR_TIME_AFTERNOON:
        if (clndIsDateConditionMet(CALENDAR_COND_HOLIDAY_OR_SUNDAY, month, day) == 1) {
            Comu_ClearLinkCalledFlags();
            step = comuTimerStepGogoHoliday;
        } else if (clndGetCurrentWeekDay() != CALENDAR_DAY_SATURDAY && clndIsDateConditionMet(CALENDAR_COND_HOLIDAY_OR_SUNDAY, month, day) == 0) {
            step = comuTimerStepClass;
        }
        break;
    case CALENDAR_TIME_AFTER_SCHOOL:
        if (clndIsDateConditionMet(CALENDAR_COND_HOLIDAY_OR_SUNDAY, month, day) == 0) {
            step = comuTimerStepHoukago;
        }
        break;
    case CALENDAR_TIME_EVENING:
        step = comuTimerStepYoruEnterDorm;
        break;
    case CALENDAR_TIME_LATE_NIGHT:
        step = comuTimerStepLateNightEnterYourRoom;
    case CALENDAR_TIME_DARK_HOUR:
        break;
    }
    if (step == NULL) {
        return 0;
    }
    work = RwMalloc(sizeof(ComuTimerWork), rwMEMHINTDUR_GLOBAL);
    K_ASSERT(work != NULL, 0x836);
    memset(work, 0, sizeof(ComuTimerWork));
    return (u32)(work->task = kwlnTaskCreate(parent, "comuTimerProcess", KWLN_PRIO_COMU_TIMER, step,
                                              comuTimerDestroyProcessTask, work));
}
#pragma pop
#pragma opt_propagation reset
#pragma opt_lifetimes reset
/* The two mail-delay states advance the timer without clearing it. */
static inline s32 RevMailSeqWait(RevMailSeqWork* work)
{
    if (work->timerMax <= work->timer) {
        return 1;
    }
    work->timer++;
    return 0;
}

/* Update of the 'RevMailSeq' task: loads event/sys/revmail.pak / .bmd, then for every link in the list datCollectLinksMetToday
 * returned shows the mail window with the link and arcana names; a link whose days-to-reverse countdown has run out
 * and that is neither reversed nor broken gets the reversal flag after the follow-up task, then the task closes.
 * 21 numbered states; 19 / 20 are the 30 frame pause between mails. */
// FUN_003C1D20
void* comuTimerUpdateRevMailSeqTask(KwlnTask* task)
{
    RevMailSeqWork* work;
    EvtMessageWindow* window;

    work = task->workData;
    window = &work->msgWindow;
    switch (work->state) {
    case REVMAIL_STATE_COLLECT_LINKS: {
        s32 count = datCollectLinksMetToday(work->socialLinks);
        work->mailCount = count;
        if (count == 0) {
            work->state = 21;
        } else {
            work->state = 1;
        }
        break;
    }
    case REVMAIL_STATE_REQUEST_FILE:
        work->fileHandle = H_Cdvd_Request("event/sys/revmail.pak", 1);
        work->state = 2;
        break;
    case REVMAIL_STATE_WAIT_FILE:
        if (H_Cdvd_IsFileLoaded(work->fileHandle) == 1) {
            u32 fileSize;
            BmdHeader* data = H_Cdvd_CacheFindFile("event/sys/revmail.bmd", &fileSize);
            evtMessageWindowOpenType0(window, data);
            work->state = 3;
        }
        break;
    case REVMAIL_STATE_INIT_INDEX:
        work->mailIdx = 0;
        work->state = 4;
        break;
    case REVMAIL_STATE_REQUEST_INTRO_MESSAGE:
        evtMessageWindowRequest(window, 3, -1, -1);
        work->state = 5;
        break;
    case REVMAIL_STATE_WAIT_INTRO_MESSAGE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->state = 6;
        }
        break;
    case REVMAIL_STATE_NEXT_MAIL:
        if (work->mailIdx >= work->mailCount) {
            work->state = 21;
        } else {
            Comu_GetLinkRevMailFlag(work->socialLinks[work->mailIdx]);
            work->state = 7;
        }
        break;
    case REVMAIL_STATE_START_MAIL_ANIMATION:
        MT_Scene_SetModelIconById(work->sceneResourceId, 0x11);
        mtMiscPlayEventAdx(0, 0x65, HSND_CHANNEL_EVENT_ADX);
        work->timer = 0;
        work->timerMax = 50;
        work->state = 8;
        break;
    case REVMAIL_STATE_WAIT_MAIL_SOUND:
        if (RevMailSeqWait(work)) {
            MT_Scene_ChangeResMotionById(work->sceneResourceId, 0, 0x13, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->sceneResourceId, 0, 0x14, 0, 1, 0, 1.0f);
            work->state = 9;
        }
        break;
    case REVMAIL_STATE_SHOW_LINK_NAMES: {
        const u8* name;
        s8 arcana;
        const char* personaName;

        name = comuGetLinkShortName(work->socialLinks[work->mailIdx]);
        evtMessageWindowSetTextArg(window, 0, name);
        arcana = datGetSocialLinkArcana(work->socialLinks[work->mailIdx]);
        personaName = datCalcGetArcanaName(arcana);
        evtMessageWindowSetTextArg(window, 1, personaName);
        evtMessageWindowRequest(window, 0, -1, -1);
        work->state = 10;
        break;
    }
    case REVMAIL_STATE_WAIT_LINK_NAMES:
        if (evtMessageWindowIsDone(window) == 1) {
            work->state = 11;
        }
        break;
    case REVMAIL_STATE_REQUEST_LINK_TEXT: {
        s32 message = work->socialLinks[work->mailIdx] + 5;
        evtMessageWindowRequest(window, message, -1, -1);
        work->state = 12;
        break;
    }
    case REVMAIL_STATE_WAIT_LINK_TEXT_CHECK_REVERSAL:
        if (evtMessageWindowIsDone(window) == 1) {
            s32 socialLink = work->socialLinks[work->mailIdx];
            if (datGetSocialLinkDaysToReverse(socialLink) > 0) {
                work->state = 19;
            } else if (datIsSocialLinkReversedOrPending(socialLink) == 1 || datIsSocialLinkBroken(socialLink) == 1) {
                work->state = 19;
            } else {
                work->state = 13;
            }
        }
        break;
    case REVMAIL_STATE_REQUEST_REVERSAL_MESSAGE:
        evtMessageWindowRequest(window, 1, -1, -1);
        work->state = 14;
        break;
    case REVMAIL_STATE_WAIT_REVERSAL_MESSAGE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->state = 15;
        }
        break;
    case REVMAIL_STATE_START_CARD_EFFECT:
        work->taskHandle = evtCardEffectCreateTask(task, work->socialLinks[work->mailIdx], 2, work->sceneResourceId);
        work->state = 16;
        break;
    case REVMAIL_STATE_WAIT_CARD_EFFECT:
        if (!kwlnTaskExists(work->taskHandle)) {
            datSetSocialLinkReversedFlag(work->socialLinks[work->mailIdx], 1);
            work->state = 19;
        }
        break;
    case REVMAIL_STATE_START_PAUSE:
        work->state = 20;
        MT_Scene_ChangeResMotionById(work->sceneResourceId, 0, 0x15, 0, 0, 0, 1.0f);
        MT_Scene_QueueResMotionById(work->sceneResourceId, 0, 0, 0, 1, 0, 1.0f);
        work->timer = 0;
        work->timerMax = 30;
        break;
    case REVMAIL_STATE_WAIT_PAUSE:
        if (RevMailSeqWait(work)) {
            work->mailIdx++;
            work->state = 6;
        }
        break;
    case REVMAIL_STATE_DONE:
        return KWLNTASK_STOP;
    }
    evtMessageWindowUpdate(window);
    return KWLNTASK_CONTINUE;
}
// FUN_003C22F0
void comuTimerDestroyRevMailSeqTask(KwlnTask* task)
{
    RevMailSeqWork* work;

    work = task->workData;
    if (work->fileHandle != 0) {
        H_Cdvd_Destroy(work->fileHandle);
        work->fileHandle = 0;
    }
    evtMessageWindowClose(&work->msgWindow);
    RwFree(work);
}
// FUN_003C2350
KwlnTask* comuTimerCreateRevMailSeqTask(KwlnTask* parent, u16 sceneResourceId)
{
    RevMailSeqWork* work;

    work = RwMalloc(sizeof(RevMailSeqWork), rwMEMHINTDUR_GLOBAL);
    memset(work, 0, sizeof(RevMailSeqWork));
    work->sceneResourceId = sceneResourceId;
    return kwlnTaskCreate(parent, "RevMailSeq", KWLN_PRIO_EVENT_VIEWER_PLUS_1, comuTimerUpdateRevMailSeqTask, comuTimerDestroyRevMailSeqTask, work);
}
