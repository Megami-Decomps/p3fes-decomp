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
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

extern u32 DAT_007ce670;
extern u32 DAT_007ce674;
extern s32 gComuTimerInvitingLinkId;
extern ComuSasoiCandidate DAT_0095b750;
extern u32 uGpffffb980;

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void* FUN_003bf720(KwlnTask* task);
void* FUN_003bf8e0(KwlnTask* task);
void* FUN_003bf950(KwlnTask* task);
void* FUN_003bfae0(KwlnTask* task);
void* FUN_003bfdb0(KwlnTask* task);
void* FUN_003bff40(KwlnTask* task);
void* FUN_003c03f0(KwlnTask* task);
void* FUN_003c0570(KwlnTask* task);
void* FUN_003c07c0(KwlnTask* task);
void* FUN_003c09a0(KwlnTask* task);
void* FUN_003c0b30(KwlnTask* task);
void* FUN_003c0bd0(KwlnTask* task);
void* FUN_003c0c30(KwlnTask* task);
void* FUN_003c0d20(KwlnTask* task);
u32 FUN_003c0db0(u32 *,u32 *,u32 *);
void* FUN_003c0f20(KwlnTask* task);
void* FUN_003c1150(KwlnTask* task);
void* FUN_003c1300(KwlnTask* task);
void* FUN_003c1340(KwlnTask* task);
void* FUN_003c1440(KwlnTask* task);
void* FUN_003c15d0(KwlnTask* task);
void* FUN_003c1810(KwlnTask* task);
void* FUN_003c18c0(KwlnTask* task);
void comuTimerDestroyProcessTask(KwlnTask* task);
void* comuTimerUpdateRevMailSeqTask(KwlnTask* task);
void comuTimerDestroyRevMailSeqTask(KwlnTask* task);

s32 FUN_00172d70(s32* outSocialLinks);
u32 FUN_003b91c0(u16 resId, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed);
u8* FUN_003c3fe0(s32 socialLink);
s16 datGetSocialLinkDaysToReverse(s32 socialLink);
void datSetSocialLinkReversedFlag(s32 socialLink, s32 enabled);

/* Step helpers shared by the comu timer sequence functions */




static inline void ComuTimerWork_Reset(ComuTimerWork* work)
{
    work->state = 0;
    work->timer = 0;
    work->timerMax = 0;
    work->unk_0c = 0;
    work->unk_10 = 0;
    work->unk_14 = 0;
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


// FUN_003BF720
void* FUN_003bf720(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work) == 1) {
            ComuTimerSeqReq req;
            s32 invitingLink;

            datSetActiveSocialLink(gComuTimerInvitingLinkId);
            invitingLink = gComuTimerInvitingLinkId;
            memset(&req, 0, sizeof(req));
            req.eventId = 0x329;
            req.variantId = 1;
            req.unk_14 = invitingLink;
            adminiChangeSeq(3, &req, sizeof(req), 0);
            work->state = 2;
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case 3:
        if (FUN_0038d6f0(0) == 0) {
            K_ASSERT(FUN_003c30b0() != 0, 0x1a9);
            return KWLNTASK_STOP;
        }
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003BF8E0
void* FUN_003bf8e0(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;

    work = kwlnTaskGetWorkData(task);
    if (FUN_003c3190(&gComuTimerInvitingLinkId) == 1) {
        ComuTimerWork_Reset(work);
        next = (void*)FUN_003bf720;
    } else {
        next = KWLNTASK_STOP;
    }
    return next;
}
// FUN_003BF950
void* FUN_003bf950(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;

    work = kwlnTaskGetWorkData(task);
    datGetActiveSocialLinkPtr();
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work) == 1) {
            memset(&req, 0, sizeof(req));
            req.eventId = 0x32b;
            req.variantId = 1;
            req.unk_14 = 0;
            adminiChangeSeq(3, &req, 0x1c, 0);
            work->state = 2;
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case 3:
        ComuTimerWork_Reset(work);
        return FUN_003bf8e0;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003BFAE0
void* FUN_003bfae0(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;

    work = kwlnTaskGetWorkData(task);
    datGetActiveSocialLinkPtr();
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            memset(&req, 0, sizeof(req));
            req.eventId = 0x328;
            req.variantId = 1;
            req.unk_14 = 0;
            adminiChangeSeq(3, &req, 0x1c, 0);
            work->state = 2;
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case 3:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003BFC50
void* FUN_003bfc50(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;
    u32 linkId;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        linkId = DAT_007ce674;
        memset(&req, 0, sizeof(req));
        req.eventId = 0x32a;
        req.variantId = 1;
        req.unk_14 = linkId;
        adminiChangeSeq(3, &req, 0x1c, 0);
        work->state = 2;
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            FUN_00172b20();
            work->state = 3;
        }
        break;
    case 3:
        ComuTimerWork_Reset(work);
        return FUN_003bf950;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003BFDB0
void* FUN_003bfdb0(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;
    s16 linkId;
    char kind;

    work = kwlnTaskGetWorkData(task);
    if (FUN_00172c50(&linkId) != 0) {
        kind = FUN_0016dba0(linkId);
        if (kind == 10) {
            DAT_007ce674 = linkId + 0x1e;
            ComuTimerWork_Reset(work);
            next = (void*)FUN_003bfc50;
        } else if (FUN_001717c0(linkId) == 1 || FUN_00172160(linkId) == 1) {
            DAT_007ce674 = (int)linkId;
            ComuTimerWork_Reset(work);
            next = (void*)FUN_003bfc50;
        } else {
            K_ASSERT(FUN_003c3050(linkId) != 0, 0x249);
            K_ASSERT(FUN_003c3120() != 0, 0x24b);
            ComuTimerWork_Reset(work);
            next = (void*)FUN_003bfae0;
        }
    } else {
        ComuTimerWork_Reset(work);
        next = (void*)FUN_003bf950;
    }
    return next;
}
// FUN_003BFF40
void* FUN_003bff40(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    FUN_003bdde0();
    ComuTimerWork_Reset(work);
    return FUN_003bfdb0;
}
static inline u32 comuOutingDateMatches(const ComuFixedOuting* outing, s32 month, s32 day)
{
    u32 entryDay = outing->day;
    u32 entryMonth = outing->month;
    if (entryMonth == 0xff) {
        if (func_0017e050(entryDay, month, day) == 1) {
            return 1;
        }
        return 0;
    }
    if (month == entryMonth && day == entryDay) {
        return 1;
    }
    return 0;
}

/* measured: FUN_003bffa0 nd 729 -> 0; keep the agenda table bases and the
 * independent counts/cursors live across the calendar and random calls. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_003bffa0
u32 FUN_003bffa0(u32* eventId, u32* argument1, u32* argument2)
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

    agenda = FUN_003bdd40();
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
        *eventId = 0x322;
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
        *eventId = 0x323;
        *argument1 = 1;
        *argument2 = eventArgument;
        return 1;
    }
    randomA = agenda->randomA;
    randomACount = agenda->randomACount;
    matchCount = 0;
    for (i = 0; i < randomACount; i++) {
        const ComuRandomOuting* outing = &randomA[i];
        if (FUN_003bf270(month, day, outing->firstMonth, outing->firstDay,
                         outing->lastMonth, outing->lastDay) == 1) {
            eligible[matchCount] = i;
            matchCount++;
        }
        if (matchCount >= 10) {
            break;
        }
    }
    if (matchCount > 0) {
        s32 choice = eligible[FUN_00395200(matchCount)];
        u32 argument = randomA[choice].argument;
        if (FUN_00395230(20) == 1) {
            *eventId = 0x322;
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
            if (FUN_003bf270(month, day, outing->firstMonth, outing->firstDay,
                             outing->lastMonth, outing->lastDay) == 1) {
                eligible[secondaryCount] = secondaryIndex;
                secondaryCount++;
            }
            if (secondaryCount >= 10) {
                break;
            }
        }
        if (secondaryCount > 0) {
            s32 choice = eligible[FUN_00395200(secondaryCount)];
            u32 argument = randomB[choice].argument;
            if (FUN_00395230(20) == 1) {
                *eventId = 0x323;
                *argument1 = 1;
                *argument2 = argument;
                return 1;
            }
        }
    }
    return 0;
}

#pragma pop
// FUN_003C03F0
void* FUN_003c03f0(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        if (DAT_007ce670 == 0) {
            work->state = 3;
        }
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            memset(&req, 0, sizeof(req));
            req.eventId = 0x8c;
            req.variantId = 4;
            req.unk_14 = 0;
            adminiChangeSeq(3, &req, 0x1c, 0);
            work->state = 2;
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case 3:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C0570
void* FUN_003c0570(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq reqApr21;
    ComuTimerSeqReq reqApr27;
    int month;
    int day;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            month = clndGetCurrentMonth();
            day = clndGetCurrentDay();
            if (month == CALENDAR_MONTH_APRIL && day == 0x15) {
                datSetFlagOn(FLG_EVENT_APR_21_STARTED);
                DAT_007ce670 = 0;
                memset(&reqApr21, 0, sizeof(reqApr21));
                reqApr21.eventId = 0x8d;
                reqApr21.variantId = 1;
                reqApr21.unk_14 = 0;
                adminiChangeSeq(3, &reqApr21, 0x1c, 0);
                work->state = 2;
            } else if (month == CALENDAR_MONTH_APRIL && day == 0x1b) {
                datSetFlagOn(FLG_EVENT_APR_27_STARTED);
                DAT_007ce670 = 0;
                memset(&reqApr27, 0, sizeof(reqApr27));
                reqApr27.eventId = 0x6f;
                reqApr27.variantId = 2;
                reqApr27.unk_14 = 0;
                adminiChangeSeq(3, &reqApr27, 0x1c, 0);
                work->state = 2;
            } else {
                work->state = 3;
            }
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case 3:
        ComuTimerWork_Reset(work);
        return FUN_003c03f0;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C07C0
void* FUN_003c07c0(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;
    u32 eventId;
    u32 param1;
    u32 param2;
    u32 reqEventId;
    u32 reqParam1;
    u32 reqParam2;

    work = kwlnTaskGetWorkData(task);
    eventId = 0;
    param1 = 0;
    param2 = 0;
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            if (FUN_003bffa0(&eventId, &param1, &param2) == 0) {
                work->state = 3;
            } else {
                DAT_007ce670 = 0;
                reqParam2 = param2;
                reqParam1 = param1;
                reqEventId = eventId;
                memset(&req, 0, sizeof(req));
                req.eventId = reqEventId;
                req.variantId = reqParam1;
                req.unk_14 = reqParam2;
                adminiChangeSeq(3, &req, 0x1c, 0);
                work->state = 2;
            }
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case 3:
        ComuTimerWork_Reset(work);
        return FUN_003c0570;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C09A0
void* FUN_003c09a0(KwlnTask* task)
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
            uGpffffb980 = 0;
            memset(&req, 0, sizeof(req));
            req.eventId = 0x321;
            req.variantId = 1;
            req.unk_14 = 0;
            adminiChangeSeq(3, &req, 0x1c, 0);
            work->state = 2;
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            if (FUN_0038d6f0(0) == 0) {
                return KWLNTASK_STOP;
            }
            ComuTimerWork_Reset(work);
            return FUN_003c07c0;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C0B30
void* FUN_003c0b30(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;

    work = kwlnTaskGetWorkData(task);
    datGetPhysicalCondition(PC_HERO);
    if (datIsFlagSet(0xbde) == 1) {
        ComuTimerWork_Reset(work);
        next = (void*)FUN_003c09a0;
    } else {
        ComuTimerWork_Reset(work);
        next = (void*)FUN_003c07c0;
    }
    return next;
}
// FUN_003C0BD0
void* FUN_003c0bd0(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    FUN_003bdde0();
    uGpffffb980 = 1;
    ComuTimerWork_Reset(work);
    return FUN_003c0b30;
}
// FUN_003C0C30
void* FUN_003c0c30(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuFieldSeqReq req;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        memset(&req, 0, sizeof(req));
        req.majorId = 7;
        req.minorId = 1;
        req.unk_04 = 0;
        req.altMinorId = 0;
        adminiChangeSeq(2, &req, 0x1c, 0);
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
void* FUN_003c0d20(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;
    s16 linkId;

    work = kwlnTaskGetWorkData(task);
    if (FUN_00172c50(&linkId) != 0) {
        ComuTimerWork_Reset(work);
        next = (void*)FUN_003bf510;
    } else {
        ComuTimerWork_Reset(work);
        next = (void*)FUN_003c0c30;
    }
    return next;
}
/* measured: FUN_003c0db0 nd 112 -> 0 with opt_loop_invariants on */
#pragma push
#pragma opt_loop_invariants on
// FUN_003C0DB0
u32 FUN_003c0db0(u32* eventId, u32* eventArg1, u32* eventArg2)
{
    ComuTable* data;
    const ComuSasoiTimeEvent* row;
    s32 count;
    s32 index;
    u32 month;
    u32 day;
    u32 phase;

    data = FUN_003bd870();
    count = data->timeEventCount;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    phase = datGetTime();

    for (index = 0; index < count; ++index) {
        const ComuSasoiTimeEvent* events = data->timeEvents;
        row = &events[index];
        if (month == row->month && day == row->day) {
            if (row->evening == 0) {
                if (phase == CALENDAR_TIME_MORNING) {
                    // Output writes can alias the schedule pointer; retail reloads it.
                    *eventId = row->eventId;
                    events = data->timeEvents;
                    *eventArg1 = events[index].arg1;
                    events = data->timeEvents;
                    *eventArg2 = events[index].arg2;
                    return 1;
                }
            } else if (phase == CALENDAR_TIME_AFTERNOON) {
                *eventId = row->eventId;
                events = data->timeEvents;
                *eventArg1 = events[index].arg1;
                events = data->timeEvents;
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

// FUN_003C0F20
void* FUN_003c0f20(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq req;
    u32 eventId;
    u32 param1;
    u32 param2;
    u32 reqEventId;
    u32 reqParam1;
    u32 reqParam2;
    u8 kind;

    work = kwlnTaskGetWorkData(task);
    datGetActiveSocialLinkPtr();
    clndGetCurrentMonth();
    clndGetCurrentDay();
    switch (work->state) {
    case 0:
        kind = datGetTime();
        if (kind == CALENDAR_TIME_AFTERNOON && datIsFlagSet(0x98c) == 1) {
            return KWLNTASK_STOP;
        }
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            if (FUN_003c0db0(&eventId, &param1, &param2) == 1) {
                reqParam2 = param2;
                reqParam1 = param1;
                reqEventId = eventId;
                memset(&req, 0, sizeof(req));
                req.eventId = reqEventId;
                req.variantId = reqParam1;
                req.unk_14 = reqParam2;
                adminiChangeSeq(3, &req, 0x1c, 0);
                work->state = 2;
            } else {
                return KWLNTASK_STOP;
            }
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case 3:
        kind = datGetTime();
        if (kind == CALENDAR_TIME_MORNING) {
            datSetFlagOn(0x98c);
        }
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C1150
void* FUN_003c1150(KwlnTask* task)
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
            if (FUN_003c2630(0, 0, 0) == 1) {
                work->state = 2;
            } else {
                return KWLNTASK_STOP;
            }
        }
        break;
    case 2:
        memset(&req, 0, sizeof(req));
        req.eventId = 0x32c;
        req.variantId = 2;
        req.unk_14 = 0;
        adminiChangeSeq(3, &req, 0x1c, 0);
        work->state = 3;
        break;
    case 3:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 4;
        }
        break;
    case 4:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C1300
void* FUN_003c1300(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    ComuTimerWork_Reset(work);
    return FUN_003c1150;
}
// FUN_003C1340
void* FUN_003c1340(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuFieldSeqReq req;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        memset(&req, 0, sizeof(req));
        req.majorId = 6;
        req.minorId = 3;
        req.unk_04 = 2;
        req.altMinorId = 0;
        adminiChangeSeq(2, &req, 0x1c, 0);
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
// FUN_003C1430


ComuSasoiCandidate* FUN_003c1430(void)



{

  return &DAT_0095b750;

}
// FUN_003C1440
void* FUN_003c1440(KwlnTask* task)
{
    ComuTimerWork* work;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            ComuTimerWork_Reset(work);
            return FUN_003c1340;
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            if (FUN_0038d6f0(0) == 0) {
                FUN_001728d0(&DAT_0095b750);
                ComuTimerWork_Reset(work);
                return FUN_003bf370;
            }
            ComuTimerWork_Reset(work);
            return FUN_003c1340;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C15D0
void* FUN_003c15d0(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuTimerSeqReq reqA;
    ComuTimerSeqReq reqB;
    int linkId;
    int type;

    work = kwlnTaskGetWorkData(task);
    work->snapshot
 = datGetActiveSocialLinkPtr()->event_1e4;
    linkId = work->snapshot.comuId;
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 3;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            type = comuDataGetLinkType(linkId);
            switch (type) {
            case 0:
            case 2:
                memset(&reqA, 0, sizeof(reqA));
                reqA.eventId = 0x334;
                reqA.variantId = 1;
                reqA.unk_14 = linkId;
                adminiChangeSeq(3, &reqA, 0x1c, 0);
                break;
            case 1:
                memset(&reqB, 0, sizeof(reqB));
                reqB.eventId = 0x335;
                reqB.variantId = 1;
                reqB.unk_14 = linkId;
                adminiChangeSeq(3, &reqB, 0x1c, 0);
                break;
            }
            work->state = 2;
        }
        break;
    case 2:
        if (ComuAdminiSeqDone() == 1) {
            work->state = 3;
        }
        break;
    case 3:
        ComuTimerWork_Reset(work);
        return FUN_003bf370;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_003C1810
void* FUN_003c1810(KwlnTask* task)
{
    ComuTimerWork* work;
    void* next;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        if (datHasPendingComuEvent() == 1) {
            ComuTimerWork_Reset(work);
            next = (void*)FUN_003c15d0;
        } else {
            ComuTimerWork_Reset(work);
            next = (void*)FUN_003c1440;
        }
        break;
    default:
        next = KWLNTASK_CONTINUE;
        break;
    }
    return next;
}
// FUN_003C18C0
void* FUN_003c18c0(KwlnTask* task)
{
    ComuTimerWork* work;
    ComuFieldSeqReq reqA;
    ComuFieldSeqReq reqB;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        if (ComuTimerWork_Tick(work)) {
            if (datIsFlagSet(0xbd4) == 1) {
                memset(&reqA, 0, sizeof(reqA));
                reqA.majorId = 7;
                reqA.minorId = 1;
                reqA.unk_04 = 5;
                reqA.altMinorId = 0;
                adminiChangeSeq(2, &reqA, 0x1c, 0);
            } else {
                memset(&reqB, 0, sizeof(reqB));
                reqB.majorId = 7;
                reqB.minorId = 2;
                reqB.unk_04 = 0;
                reqB.altMinorId = 0;
                adminiChangeSeq(2, &reqB, 0x1c, 0);
            }
            work->state = 2;
        }
        break;
    case 2:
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
// FUN_003C1AB0
u32 comuTimerCreateProcessTask(KwlnTask* parent, u32 kind)
{
    KwlnTaskUpdateFunc step;
    s32 month;
    s32 day;
    ComuTimerWork* work;

    step = NULL;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    switch (kind) {
    case 1:
        if (func_0017e050(100, month, day) == 1) {
            step = FUN_003bff40;
        } else {
            step = FUN_003c0bd0;
        }
        break;
    case 2:
        if (func_0017e050(100, month, day) != 1) {
            step = FUN_003c0f20;
        }
        break;
    case 3:
        if (func_0017e050(100, month, day) == 0) {
            step = FUN_003c1300;
        }
        break;
    case 4:
        if (func_0017e050(100, month, day) == 1) {
            FUN_003bec50();
            step = FUN_003c0d20;
        } else if (clndGetCurrentWeekDay() != CALENDAR_DAY_SATURDAY && func_0017e050(100, month, day) == 0) {
            step = FUN_003c0f20;
        }
        break;
    case 5:
        if (func_0017e050(100, month, day) == 0) {
            step = FUN_003c1810;
        }
        break;
    case 6:
        step = FUN_003c18c0;
        break;
    case 7:
        step = FUN_003bf610;
    case 8:
        break;
    }
    if (step == NULL) {
        return 0;
    }
    work = RwMalloc(sizeof(ComuTimerWork), rwMEMHINTDUR_GLOBAL);
    K_ASSERT(work != NULL, 0x836);
    memset(work, 0, sizeof(ComuTimerWork));
    return (u32)(work->task = kwlnTaskCreate(parent, "comuTimerProcess", 0xe, step,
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

// FUN_003C1D20
void* comuTimerUpdateRevMailSeqTask(KwlnTask* task)
{
    RevMailSeqWork* work;
    EvtMessageWindow* window;

    work = task->workData;
    window = &work->msgWindow;
    switch (work->state) {
    case 0: {
        s32 count = FUN_00172d70(work->socialLinks);
        work->mailCount = count;
        if (count == 0) {
            work->state = 21;
        } else {
            work->state = 1;
        }
        break;
    }
    case 1:
        work->fileHandle = H_Cdvd_Request("event/sys/revmail.pak", 1);
        work->state = 2;
        break;
    case 2:
        if (H_Cdvd_IsFileLoaded(work->fileHandle) == 1) {
            u32 fileSize;
            BmdHeader* data = H_Cdvd_CacheFindFile("event/sys/revmail.bmd", &fileSize);
            func_0039ec70(window, data);
            work->state = 3;
        }
        break;
    case 3:
        work->mailIdx = 0;
        work->state = 4;
        break;
    case 4:
        FUN_0039f210(window, 3, -1, -1);
        work->state = 5;
        break;
    case 5:
        if (evtMessageWindowIsDone(window) == 1) {
            work->state = 6;
        }
        break;
    case 6:
        if (work->mailIdx >= work->mailCount) {
            work->state = 21;
        } else {
            FUN_003bdfc0(work->socialLinks[work->mailIdx]);
            work->state = 7;
        }
        break;
    case 7:
        func_003bb010(work->sceneResourceId, 0x11);
        mtMiscPlayEventAdx(0, 0x65, 3);
        work->timer = 0;
        work->timerMax = 50;
        work->state = 8;
        break;
    case 8:
        if (RevMailSeqWait(work)) {
            FUN_003b91c0(work->sceneResourceId, 0, 0x13, 0, 0, 0, 1.0f);
            FUN_003b9320(work->sceneResourceId, 0, 0x14, 0, 1, 0, 1.0f);
            work->state = 9;
        }
        break;
    case 9: {
        const u8* name;
        s8 arcana;
        const char* personaName;

        name = FUN_003c3fe0(work->socialLinks[work->mailIdx]);
        FUN_0039ef30(window, 0, name);
        arcana = datGetSocialLinkArcana(work->socialLinks[work->mailIdx]);
        personaName = datCalcGetArcanaName(arcana);
        FUN_0039ef30(window, 1, personaName);
        FUN_0039f210(window, 0, -1, -1);
        work->state = 10;
        break;
    }
    case 10:
        if (evtMessageWindowIsDone(window) == 1) {
            work->state = 11;
        }
        break;
    case 11: {
        s32 message = work->socialLinks[work->mailIdx] + 5;
        FUN_0039f210(window, message, -1, -1);
        work->state = 12;
        break;
    }
    case 12:
        if (evtMessageWindowIsDone(window) == 1) {
            s32 socialLink = work->socialLinks[work->mailIdx];
            if (datGetSocialLinkDaysToReverse(socialLink) > 0) {
                work->state = 19;
            } else if (FUN_001717c0(socialLink) == 1 || FUN_00172160(socialLink) == 1) {
                work->state = 19;
            } else {
                work->state = 13;
            }
        }
        break;
    case 13:
        FUN_0039f210(window, 1, -1, -1);
        work->state = 14;
        break;
    case 14:
        if (evtMessageWindowIsDone(window) == 1) {
            work->state = 15;
        }
        break;
    case 15:
        work->taskHandle = FUN_003a2090(task, work->socialLinks[work->mailIdx], 2, work->sceneResourceId);
        work->state = 16;
        break;
    case 16:
        if (!kwlnTaskExists(work->taskHandle)) {
            datSetSocialLinkReversedFlag(work->socialLinks[work->mailIdx], 1);
            work->state = 19;
        }
        break;
    case 19:
        work->state = 20;
        FUN_003b91c0(work->sceneResourceId, 0, 0x15, 0, 0, 0, 1.0f);
        FUN_003b9320(work->sceneResourceId, 0, 0, 0, 1, 0, 1.0f);
        work->timer = 0;
        work->timerMax = 30;
        break;
    case 20:
        if (RevMailSeqWait(work)) {
            work->mailIdx++;
            work->state = 6;
        }
        break;
    case 21:
        return KWLNTASK_STOP;
    }
    FUN_0039f410(window);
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
    FUN_0039ee80(&work->msgWindow);
    RwFree(work);
}
// FUN_003C2350
KwlnTask* comuTimerCreateRevMailSeqTask(KwlnTask* parent, u16 sceneResourceId)
{
    RevMailSeqWork* work;

    work = RwMalloc(sizeof(RevMailSeqWork), rwMEMHINTDUR_GLOBAL);
    memset(work, 0, sizeof(RevMailSeqWork));
    work->sceneResourceId = sceneResourceId;
    return kwlnTaskCreate(parent, "RevMailSeq", 0x10, comuTimerUpdateRevMailSeqTask, comuTimerDestroyRevMailSeqTask, work);
}
/* measured: FUN_003c23f0 nd 144 -> 0 with opt_loop_invariants on (retail recomputes the entry address from the index in each arm instead of caching it). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003C23F0
u32 FUN_003c23f0(u32 comuId, u32 month, u32 day)
{
    ComuSasoiBlackout* blackouts;
    s32 count;
    s32 i;
    s32 endMonth;

    blackouts = FUN_003bd870()->blackouts;
    count = FUN_003bd870()->blackoutCount;
    for (i = 0; i < count; i++) {
        if (comuId == blackouts[i].comuId) {
            endMonth = blackouts[i].endMonth;
            if (endMonth == 0xff && blackouts[i].startMonth != 0xff) {
                if (FUN_003bf200(month, day, blackouts[i].startMonth, blackouts[i].startDay) == 1) {
                    return 1;
                }
            } else if (endMonth == 0xff && blackouts[i].startMonth == 0xff) {
                if (FUN_003bf200(month, day, blackouts[i].startMonth, blackouts[i].startDay) == 1) {
                    return 1;
                }
            } else {
                if (clndIsDateInRangeFromDate(month, day, blackouts[i].startMonth, blackouts[i].startDay, endMonth, blackouts[i].endDay) == 1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
#pragma pop
