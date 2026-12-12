#ifndef COMU_SASOI_H
#define COMU_SASOI_H

// Social link invitations ("sasoi"): which link may invite the hero on a given day.

#include "Utils.h"
#include "Main/datSocialLink.h"
#include "comuSasoiData.h"
#include "comuTable.h"
#include "Event/mt_miscRandom.h"

#define COMU_SASOI_LINK_COUNT 30     // Social links that can invite
#define COMU_SASOI_MAX_LEVEL 10

// Link ids that may invite today (global at 0x95b7e0)
typedef struct ComuSasoiCandidates
{
    s32 count;                                           // 0x000
    ComuSasoiCandidate entries[COMU_SASOI_LINK_COUNT];   // 0x004. Records filled by Comu_BuildLinkEventCandidate
    u32 mode;                                            // 0x694
} ComuSasoiCandidates;

// Invitation request (0x95b790), separate from event_248. Rebuilding the entry leaves month and day unchanged.
typedef struct ComuSasoiRequest
{
    u32 active;     // 0x00
    s32 month;      // 0x04
    s32 day;        // 0x08
    ComuSasoiCandidate entry;    // 0x0c. Record filled by Comu_BuildEventCandidate
    u8 pad_44[0xc];              // 0x44
} ComuSasoiRequest;

extern ComuSasoiRequest gComuSasoiRequest;
extern ComuSasoiCandidates gComuSasoiCandidates;

// Engine routines this unit calls
ComuSasoiState* Comu_GetSasoiState(void);
u32 Comu_BuildEventCandidate(s32 advance, s32* choice, u32 comuId, u32 kind, ComuSasoiCandidate* candidate);
s32 comuDataGetLinkType(s32 comuId); // retail callers use the result as a plain int
u32 comuSasoiIsLinkBlackedOut(u32 comuId, u32 month, u32 day);
u8* datGetSecondComuEvent(s16* outComuId); // returns the active link's record, NULL when none (g_data.c)

// This unit
u32 comuSasoiBuildCandidates(u32 mode, const s32* excludedIds, s32 excludedCount);
ComuSasoiCandidates* comuSasoiGetCandidates(void);
ComuSasoiRule* comuSasoiFindRule(u32 comuId);
u32 comuSasoiCollectCandidateLinks(u32 month, u32 day, const s32* excludedIds, s32 excludedCount, s32* outIds, s32* outCount);
u32 comuSasoiIsDateTaken(u32 month, u32 day);
u32 comuSasoiGetNextHolidayIfFree(s32* outMonth, s32* outDay);
u32 comuSasoiCanInvite(u32 comuId);
u32 comuSasoiHasSlotToday(u32 comuId);
ComuSasoiRequest* comuSasoiMakeInvitation(s32 comuId);
ComuSasoiRequest* comuSasoiRebuildInvitation(u32 comuId);
u32 comuSasoiCommitInvitation(void);
u32 comuSasoiRecommitInvitation(void);
u32 comuSasoiPickRandomInviter(s32* outComuId);
ComuSasoiRequest* comuSasoiGetPreparedInvitation(void);

u32 comuSasoiGetRomancePromptColumn(s32 comuId);

#endif
