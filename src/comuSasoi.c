#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "datCalendar.h"
#include "Main/g_data.h"
#include "Kosaka/k_assert.h"
#include "comuSasoi.h"
#include "g_flags.h"
#include "Event/Comu/comuFunction.h"
#include "comuSasoiData.h"

/* Comu_IsLinkCalled has no prototype here on purpose: the retail call in comuSasoiPickRandomInviter takes the full word (implicit int); a u8 prototype adds an andi (nd 161). */

// Called by comuSasoiGetRomancePromptColumn with the plain integer link id. Old-style on purpose, not in datSocialLink.h: the definition (g_data.c) takes
// (s32 socialLink, s32* outDate) and returns u16, but retail passes this function's s32 comuId register unconverted and keeps the whole
// return word; the real prototype adds dsll32/dsra32 before the call and an andi after it (comuSasoiGetRomancePromptColumn nd 111).
extern s32 datGetSocialLinkStatusAndDate();

// Membership test over an id list. Retail inlines it into comuSasoiCollectCandidateLinks: the loop index and the result share a register.
static inline s32 ComuSasoiIsExcluded(s32 comuId, const s32* excludedIds, s32 excludedCount)
{
    s32 i;

    for (i = 0; i < excludedCount; i++) {
        if (comuId == excludedIds[i]) {
            return 1;
        }
    }
    return 0;
}

// Same body as comuSasoiIsDateTaken. Retail inlines it into comuSasoiPickNextFreeHoliday and comuSasoiPickRandomInviter and calls comuSasoiIsDateTaken out of line from comuSasoiMakeInvitation.
static inline u32 ComuSasoiIsPairTaken(u32 month, u32 day)
{
    ComuSasoiState* state;
    ComuSasoiPair* pairs;
    s32 count;
    s32 index;
    state = Comu_GetSasoiState();
    pairs = state->pairs;
    count = state->pairCount;
    index = 0;
    while (index < count) {
        if (month == pairs[index].month && day == pairs[index].day) {
            return 1;
        }
        index = index + 1;
    }
    return 0;
}

// Membership test over the invitation table. Retail inlines it into comuSasoiCanInvite.
static inline s32 ComuSasoiHasEntry(ComuSasoiState* state, u32 comuId)
{
    ComuSasoiEntry* entries;
    s32 entryCount;
    s32 i;

    entries = state->entries;
    entryCount = state->entryCount;
    for (i = 0; i < entryCount; i++) {
        if (comuId == entries[i].comuId) {
            return 1;
        }
    }
    return 0;
}

/* measured: comuSasoiIsLinkBlackedOut nd 144 -> 0 with opt_loop_invariants on (retail recomputes the entry address from the index in each arm instead of caching it). */
#pragma push
#pragma opt_loop_invariants on
/* True when the link is in a blackout period today: a row of ComuTable.blackouts with that link whose start date
 * equals today (end month 0xff, a calendar condition) or whose date range contains today. */
// FUN_003C23F0
u32 comuSasoiIsLinkBlackedOut(u32 comuId, u32 month, u32 day)
{
    ComuSasoiBlackout* blackouts;
    s32 count;
    s32 i;
    s32 endMonth;

    blackouts = Comu_GetTable()->blackouts;
    count = Comu_GetTable()->blackoutCount;
    for (i = 0; i < count; i++) {
        if (comuId == blackouts[i].comuId) {
            endMonth = blackouts[i].endMonth;
            if (endMonth == 0xff && blackouts[i].startMonth != 0xff) {
                if (Comu_DateMatchesOrCondition(month, day, blackouts[i].startMonth, blackouts[i].startDay) == 1) {
                    return 1;
                }
            } else if (endMonth == 0xff && blackouts[i].startMonth == 0xff) {
                if (Comu_DateMatchesOrCondition(month, day, blackouts[i].startMonth, blackouts[i].startDay) == 1) {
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

/* Maps a romance link's status word (DatSocialLinkBlock.status through datGetSocialLinkStatusAndDate) to the column
 * 0..3 of its four romance-status prompts: below 2 -> 0, 2 -> 1, 3 -> 2, 4 and up -> 3; asserts the link is a romance
 * link. */
// FUN_003C2570


u32 comuSasoiGetRomancePromptColumn(s32 comuId)



{

  u32 result;

  int rank;

  int valid;

  u8 unused [4];

  

  rank = datGetSocialLinkStatusAndDate(comuId,unused);

  valid = datIsRomanceSocialLink((short)comuId);

  if (valid == 0) {

    K_Assert("comuSasoi.c",0x104);

  }

  if (rank < 2) {

    result = 0;

  }

  else if (rank < 3) {

    result = 1;

  }

  else if (rank < 4) {

    result = 2;

  }

  else {

    result = 3;

  }

  return result;

}
// FUN_003C2630
u32 comuSasoiBuildCandidates(u32 mode, const s32* excludedIds, s32 excludedCount)
{
    s32 candidateIds[31];
    s32 candidateCount;
    u32 month;
    u32 day;
    s32 i;

    candidateCount = 0;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    memset(&gComuSasoiCandidates, 0, sizeof(ComuSasoiCandidates));
    gComuSasoiCandidates.mode = mode;
    if (comuSasoiCollectCandidateLinks(month, day, excludedIds, excludedCount, candidateIds, &candidateCount) == 0) {
        return 0;
    }
    gComuSasoiCandidates.count = candidateCount;
    for (i = 0; i < candidateCount; i++) {
        K_ASSERT(Comu_BuildLinkEventCandidate(candidateIds[i], &gComuSasoiCandidates.entries[i]) != 0, 0x34a);
    }
    return 1;
}

// FUN_003C2770
ComuSasoiCandidates* comuSasoiGetCandidates(void)
{
    return &gComuSasoiCandidates;
}

/* Returns the invitation rule row (ComuTable.rules) of a link whose rank window contains the link's current rank;
 * asserts the link is open and that a rule exists. */
// Provisional name: ran in several runs, the rule rows (rank window, message lines) were not matched to a displayed line
// FUN_003C2780
ComuSasoiRule* comuSasoiFindRule(u32 comuId)
{
    ComuSasoiRule* rules;
    s32 ruleCount;
    s32 i;
    ComuSasoiRule* rule;
    s32 level;
    s32 ruleComuId;

    rules = Comu_GetTable()->rules;
    ruleCount = Comu_GetTable()->ruleCount;
    for (i = 0; i < ruleCount; i++) {
        rule = &rules[i];
        ruleComuId = rule->comuId;
        if (ruleComuId == comuId) {
            K_ASSERT(datSocialLinkLevelIsNotZero(ruleComuId) != 0, 0x3c1);
            level = datGetSocialLinkLevel(comuId);
            if (rule->minLevel <= level && rule->maxLevel >= level) {
                return rule;
            }
        }
    }
    K_ASSERT(false, 0x3cd);
    return NULL;
}

/* Collects the ids of the social links that may invite the hero on the given date. */
// FUN_003C28A0
u32 comuSasoiCollectCandidateLinks(u32 month, u32 day, const s32* excludedIds, s32 excludedCount, s32* outIds, s32* outCount)
{
    s32 candidateIds[31];
    s32 comuId;
    s32 count;
    s32 i;

    count = 0;
    comuId = 0;
    while (comuId < COMU_SASOI_LINK_COUNT) {
        if (datSocialLinkLevelIsNotZero(comuId) != 0
            && datGetSocialLinkLevel(comuId) != COMU_SASOI_MAX_LEVEL
            && comuDataGetLinkType(comuId) != 0
            && datIsSocialLinkReversedOrPending(comuId) != 1
            && datIsSocialLinkBroken(comuId) != 1) {
            if (ComuSasoiIsExcluded(comuId, excludedIds, excludedCount) != 1
                && comuSasoiIsLinkBlackedOut(comuId, month, day) != 1
                && datHasPendingSocialLinkRankUp(comuId) != 0
                && datIsFlagSet(comuId + 0x990) != 1) {
                candidateIds[count] = comuId;
                count++;
            }
        }
        comuId++;
    }
    if (count == 0) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        outIds[i] = candidateIds[i];
    }
    *outCount = count;
    return 1;
}

// FUN_003C2AB0
u32 comuSasoiIsDateTaken(u32 month, u32 day)
{
    ComuSasoiState* state;
    ComuSasoiPair* pairs;
    s32 count;
    s32 index;
    state = (ComuSasoiState*)Comu_GetSasoiState();
    pairs = state->pairs;
    count = state->pairCount;
    index = 0;
    while (index < count) {
        if (month == pairs[index].month && day == pairs[index].day) {
            return 1;
        }
        index = index + 1;
    }
    return 0;
}

// FUN_003C2B40
u32 comuSasoiPickNextFreeHoliday(s32* outMonth, s32* outDay)
{
    s16 month;
    s16 day;

    month = 0;
    day = 0;
    clndGetCurrentMonth();
    clndGetCurrentDay();
    if (clndFindNextHolidayOrSunday(&month, &day) == 0) {
        return 0;
    }
    if (ComuSasoiIsPairTaken(month, day) == 1) {
        return 0;
    }
    *outMonth = month;
    *outDay = day;
    return 1;
}

/* True when a social link is in a state to invite the hero out (open, rank 2..9, not reversed or broken, has an
 * invitation row, no invitation pending). */
// Provisional name: ran in many runs, the false conditions (rank 1 / 10, reversed, no entry) are read from the body only
// FUN_003C2C50
u32 comuSasoiCanInvite(u32 comuId)
{
    s16 activeComuId;

    if (datGetSecondComuEvent(&activeComuId) != 0 && comuId == activeComuId) {
        return 0;
    }
    if (datSocialLinkLevelIsNotZero(comuId) == 0) {
        return 0;
    }
    if (datIsSocialLinkReversedOrPending(comuId) == 1) {
        return 0;
    }
    if (datIsSocialLinkBroken(comuId) == 1) {
        return 0;
    }
    if (datGetSocialLinkLevel(comuId) == 1) {
        return 0;
    }
    if (datGetSocialLinkLevel(comuId) == COMU_SASOI_MAX_LEVEL) {
        return 0;
    }
    if (!ComuSasoiHasEntry(Comu_GetSasoiState(), comuId)) {
        return 0;
    }
    return datIsFlagSet(FLG_COMU_INVITED_BASE + comuId) != 1;
}

/* True when the date slot table reserves today for this link (or for any link). */
// FUN_003C2DF0
#pragma opt_loop_invariants on /* measured W161: without it nd 0 -> 82 */
u32 comuSasoiHasSlotToday(u32 comuId)
{
    ComuTable* data;
    ComuSasoiSlot* slot;
    u32 month;
    u32 day;
    s32 i;
    s32 slotCount;

    data = Comu_GetTable();
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    i = 0;
    slotCount = data->slotCount;
    while (i < slotCount) {
        slot = data->slots;
        slot += i;
        if (month == slot->month && day == slot->day && comuId == slot->comuId) {
            return 1;
        }
        if (month == slot->month && day == slot->day && slot->comuId == 0xff) {
            return 1;
        }
        i++;
    }
    return 0;
}
#pragma opt_loop_invariants off

/* Builds the pending invitation of a link for the next day off (kind 7 record + date) in gComuSasoiRequest; returns
 * it, or NULL when the link cannot invite. */
// FUN_003C2EE0
ComuSasoiRequest* comuSasoiMakeInvitation(s32 comuId)
{
    s16 month;
    s16 day;
    s32 requestMonth;
    s32 requestDay;
    s32 dayFree;

    datGetSocialLinkBlock();
    requestMonth = 0;
    requestDay = 0;
    gComuSasoiRequest.active = 0;
    K_ASSERT(comuId < COMU_SASOI_LINK_COUNT, 0x558);
    if (comuSasoiCanInvite(comuId) == 0) {
        return NULL;
    }
    month = 0;
    day = 0;
    clndGetCurrentMonth();
    clndGetCurrentDay();
    if (clndFindNextHolidayOrSunday(&month, &day) == 0) {
        dayFree = 0;
    } else if (comuSasoiIsDateTaken(month, day) == 1) {
        dayFree = 0;
    } else {
        dayFree = 1;
        requestMonth = month;
        requestDay = day;
    }
    if (!dayFree) {
        return NULL;
    }
    if (Comu_BuildEventCandidate(0, NULL, comuId, COMU_EVENT_INVITATION, &gComuSasoiRequest.entry) == 0) {
        return NULL;
    }
    gComuSasoiRequest.active = 1;
    gComuSasoiRequest.month = requestMonth;
    gComuSasoiRequest.day = requestDay;
    return &gComuSasoiRequest;
}

// Provisional name: what makes the invitation record 'NoDate' (it skips the holiday search)
// FUN_003C3050
ComuSasoiRequest* comuSasoiMakeInvitationNoDate(u32 comuId)
{
    if (Comu_BuildEventCandidate(0, NULL, comuId, COMU_EVENT_INVITATION, &gComuSasoiRequest.entry) == 0) {
        return NULL;
    }
    gComuSasoiRequest.active = 1;
    return &gComuSasoiRequest;
}

// FUN_003C30B0
u32 comuSasoiCommitInvitation(void)
{
    if (gComuSasoiRequest.active == 0) {
        return 0;
    }
    datScheduleComuEvent(gComuSasoiRequest.month, gComuSasoiRequest.day, &gComuSasoiRequest.entry, 1);
    gComuSasoiRequest.active = 0;
    return 1;
}

// Provisional name: "Alt" only says the commit passes the flag value 0 instead of 1 to datScheduleComuEvent, which ignores that argument, its one caller re-commits the appointment already on the calendar in comuTimerStepCheckAppointment
// FUN_003C3120
u32 comuSasoiCommitInvitationAlt(void)
{
    if (gComuSasoiRequest.active == 0) {
        return 0;
    }
    datScheduleComuEvent(gComuSasoiRequest.month, gComuSasoiRequest.day, &gComuSasoiRequest.entry, 0);
    gComuSasoiRequest.active = 0;
    return 1;
}

/* Picks the link that invites the hero today at random among the links that can invite, and prepares its invitation record. */
// FUN_003C3190
u32 comuSasoiPickRandomInviter(s32* outComuId)
{
    s32 candidateIds[31];
    s16 activeComuId;
    u32 month;
    u32 day;
    s32 candidateCount;
    s32 comuId;

    candidateCount = 0;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    gComuSasoiRequest.active = 0;
    if (mtMiscRandomPercentBelow(100) == 0) {
        return 0;
    }
    K_ASSERT(datGetSecondComuEvent(&activeComuId) == 0, 0x5b5);
    if (ComuSasoiIsPairTaken(month, day) == 1) {
        return 0;
    }
    for (comuId = 0; comuId < COMU_SASOI_LINK_COUNT; comuId++) {
        if (Comu_IsLinkCalled(comuId) != 1 && comuSasoiCanInvite(comuId) != 0 && comuSasoiHasSlotToday(comuId) != 1) {
            candidateIds[candidateCount] = comuId;
            candidateCount++;
        }
    }
    if (candidateCount == 0) {
        return 0;
    }
    comuId = candidateIds[mtMiscRandomRange(candidateCount)];
    *outComuId = comuId;
    K_ASSERT(Comu_BuildEventCandidate(0, NULL, comuId, COMU_EVENT_INVITATION, &gComuSasoiRequest.entry) != 0, 0x5d6);
    gComuSasoiRequest.active = 1;
    return 1;
}

// Provisional name: "prepared": the request is built by the Make* functions and cleared by the Commit* ones, but no run printed it between the two
// FUN_003C3390
ComuSasoiRequest* comuSasoiGetPreparedInvitation(void)
{
    ComuSasoiRequest* request;
    if (gComuSasoiRequest.active == 0) {
        request = NULL;
    } else {
        request = &gComuSasoiRequest;
    }
    return request;
}
