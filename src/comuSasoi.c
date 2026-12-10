#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "datCalendar.h"
#include "Main/g_data.h"
#include "Kosaka/k_assert.h"
#include "comuSasoi.h"
#include "g_flags.h"
#include "Event/Comu/comuFunction.h"
#include "comuSasoiData.h"

/* FUN_003bebd0 has no prototype here on purpose: the retail call in FUN_003c3190 takes the full word (implicit int); a u8 prototype adds an andi (nd 161). */

// Called by func_003c2570 with the plain integer link id. Old-style on purpose, not in datSocialLink.h: the definition (g_data.c) takes
// (s32 socialLink, s32* outDate) and returns u16, but retail passes this function's s32 comuId register unconverted and keeps the whole
// return word; the real prototype adds dsll32/dsra32 before the call and an andi after it (func_003c2570 nd 111).
extern s32 FUN_001720c0();

// Membership test over an id list. Retail inlines it into FUN_003c28a0: the loop index and the result share a register.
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

// Same body as FUN_003c2ab0. Retail inlines it into FUN_003c2b40 and FUN_003c3190 and calls FUN_003c2ab0 out of line from FUN_003c2ee0.
static inline u32 ComuSasoiIsPairTaken(u32 month, u32 day)
{
    ComuSasoiState* state;
    ComuSasoiPair* pairs;
    s32 count;
    s32 index;
    state = FUN_003bdd50();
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

// Membership test over the invitation table. Retail inlines it into func_003c2c50.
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

/* Maps a romance link's status word to 0..3, the column of its four kind-6 prompts. */
// FUN_003C2570


u32 func_003c2570(s32 comuId)



{

  u32 result;

  int rank;

  int valid;

  u8 unused [4];

  

  rank = FUN_001720c0(comuId,unused);

  valid = FUN_00172a50((short)comuId);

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
u32 FUN_003c2630(u32 mode, const s32* excludedIds, s32 excludedCount)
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
    if (FUN_003c28a0(month, day, excludedIds, excludedCount, candidateIds, &candidateCount) == 0) {
        return 0;
    }
    gComuSasoiCandidates.count = candidateCount;
    for (i = 0; i < candidateCount; i++) {
        K_ASSERT(FUN_003be8e0(candidateIds[i], &gComuSasoiCandidates.entries[i]) != 0, 0x34a);
    }
    return 1;
}

// FUN_003C2770
ComuSasoiCandidates* comuSasoiGetCandidates(void)
{
    return &gComuSasoiCandidates;
}

// FUN_003C2780
ComuSasoiRule* FUN_003c2780(u32 comuId)
{
    ComuSasoiRule* rules;
    s32 ruleCount;
    s32 i;
    ComuSasoiRule* rule;
    s32 level;
    s32 ruleComuId;

    rules = FUN_003bd870()->rules;
    ruleCount = FUN_003bd870()->ruleCount;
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
u32 FUN_003c28a0(u32 month, u32 day, const s32* excludedIds, s32 excludedCount, s32* outIds, s32* outCount)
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
            && FUN_001717c0(comuId) != 1
            && FUN_00172160(comuId) != 1) {
            if (ComuSasoiIsExcluded(comuId, excludedIds, excludedCount) != 1
                && comuSasoiIsLinkBlackedOut(comuId, month, day) != 1
                && FUN_00172660(comuId) != 0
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
u32 FUN_003c2ab0(u32 month, u32 day)
{
    ComuSasoiState* state;
    ComuSasoiPair* pairs;
    s32 count;
    s32 index;
    state = (ComuSasoiState*)FUN_003bdd50();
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
u32 FUN_003c2b40(s32* outMonth, s32* outDay)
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
// FUN_003C2C50
u32 func_003c2c50(u32 comuId)
{
    s16 activeComuId;

    if (FUN_00172c50(&activeComuId) != 0 && comuId == activeComuId) {
        return 0;
    }
    if (datSocialLinkLevelIsNotZero(comuId) == 0) {
        return 0;
    }
    if (FUN_001717c0(comuId) == 1) {
        return 0;
    }
    if (FUN_00172160(comuId) == 1) {
        return 0;
    }
    if (datGetSocialLinkLevel(comuId) == 1) {
        return 0;
    }
    if (datGetSocialLinkLevel(comuId) == COMU_SASOI_MAX_LEVEL) {
        return 0;
    }
    if (!ComuSasoiHasEntry(FUN_003bdd50(), comuId)) {
        return 0;
    }
    return datIsFlagSet(FLG_COMU_INVITED_BASE + comuId) != 1;
}

/* True when the date slot table reserves today for this link (or for any link). */
// FUN_003C2DF0
#pragma opt_loop_invariants on /* measured W161: without it nd 0 -> 82 */
u32 FUN_003c2df0(u32 comuId)
{
    ComuTable* data;
    ComuSasoiSlot* slot;
    u32 month;
    u32 day;
    s32 i;
    s32 slotCount;

    data = FUN_003bd870();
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
ComuSasoiRequest* FUN_003c2ee0(s32 comuId)
{
    s16 month;
    s16 day;
    s32 requestMonth;
    s32 requestDay;
    s32 dayFree;

    datGetActiveSocialLinkPtr();
    requestMonth = 0;
    requestDay = 0;
    gComuSasoiRequest.active = 0;
    K_ASSERT(comuId < COMU_SASOI_LINK_COUNT, 0x558);
    if (func_003c2c50(comuId) == 0) {
        return NULL;
    }
    month = 0;
    day = 0;
    clndGetCurrentMonth();
    clndGetCurrentDay();
    if (clndFindNextHolidayOrSunday(&month, &day) == 0) {
        dayFree = 0;
    } else if (FUN_003c2ab0(month, day) == 1) {
        dayFree = 0;
    } else {
        dayFree = 1;
        requestMonth = month;
        requestDay = day;
    }
    if (!dayFree) {
        return NULL;
    }
    if (FUN_003be2a0(0, NULL, comuId, COMU_EVENT_INVITATION, &gComuSasoiRequest.entry) == 0) {
        return NULL;
    }
    gComuSasoiRequest.active = 1;
    gComuSasoiRequest.month = requestMonth;
    gComuSasoiRequest.day = requestDay;
    return &gComuSasoiRequest;
}

// FUN_003C3050
ComuSasoiRequest* FUN_003c3050(u32 comuId)
{
    if (FUN_003be2a0(0, NULL, comuId, COMU_EVENT_INVITATION, &gComuSasoiRequest.entry) == 0) {
        return NULL;
    }
    gComuSasoiRequest.active = 1;
    return &gComuSasoiRequest;
}

// FUN_003C30B0
u32 FUN_003c30b0(void)
{
    if (gComuSasoiRequest.active == 0) {
        return 0;
    }
    FUN_00172b80(gComuSasoiRequest.month, gComuSasoiRequest.day, &gComuSasoiRequest.entry, 1);
    gComuSasoiRequest.active = 0;
    return 1;
}

// FUN_003C3120
u32 FUN_003c3120(void)
{
    if (gComuSasoiRequest.active == 0) {
        return 0;
    }
    FUN_00172b80(gComuSasoiRequest.month, gComuSasoiRequest.day, &gComuSasoiRequest.entry, 0);
    gComuSasoiRequest.active = 0;
    return 1;
}

/* Picks the link that invites the hero today at random among the links that can invite, and prepares its invitation record. */
// FUN_003C3190
u32 FUN_003c3190(s32* outComuId)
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
    K_ASSERT(FUN_00172c50(&activeComuId) == 0, 0x5b5);
    if (ComuSasoiIsPairTaken(month, day) == 1) {
        return 0;
    }
    for (comuId = 0; comuId < COMU_SASOI_LINK_COUNT; comuId++) {
        if (FUN_003bebd0(comuId) != 1 && func_003c2c50(comuId) != 0 && FUN_003c2df0(comuId) != 1) {
            candidateIds[candidateCount] = comuId;
            candidateCount++;
        }
    }
    if (candidateCount == 0) {
        return 0;
    }
    comuId = candidateIds[mtMiscRandomRange(candidateCount)];
    *outComuId = comuId;
    K_ASSERT(FUN_003be2a0(0, NULL, comuId, COMU_EVENT_INVITATION, &gComuSasoiRequest.entry) != 0, 0x5d6);
    gComuSasoiRequest.active = 1;
    return 1;
}

// FUN_003C3390
ComuSasoiRequest* FUN_003c3390(void)
{
    ComuSasoiRequest* request;
    if (gComuSasoiRequest.active == 0) {
        request = NULL;
    } else {
        request = &gComuSasoiRequest;
    }
    return request;
}
