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
    ComuSasoiCandidate entries[COMU_SASOI_LINK_COUNT];   // 0x004. Records filled by FUN_003be8e0
    u32 mode;                                            // 0x694
} ComuSasoiCandidates;

// Pending invitation (global at 0x95b790)
typedef struct ComuSasoiRequest
{
    u32 active;     // 0x00
    s32 month;      // 0x04
    s32 day;        // 0x08
    ComuSasoiCandidate entry;    // 0x0c. Record filled by FUN_003be2a0
    u8 unk_44[0xc];              // 0x44
} ComuSasoiRequest;

extern ComuSasoiRequest gComuSasoiRequest;
extern ComuSasoiCandidates gComuSasoiCandidates;

// Engine routines this unit calls
ComuSasoiState* FUN_003bdd50(void);
u32 FUN_003be2a0(s32 advance, s32* choice, u32 comuId, u32 kind, void* record);
s32 comuDataGetLinkType(s32 comuId); // retail callers use the result as a plain int
u32 comuSasoiIsLinkBlackedOut(u32 comuId, u32 month, u32 day);
u8* FUN_00172c50(s16* outComuId); // returns the active link's record, NULL when none (g_data.c)

// This unit
u32 FUN_003c2630(u32 mode, const s32* excludedIds, s32 excludedCount);
ComuSasoiCandidates* comuSasoiGetCandidates(void);
ComuSasoiRule* FUN_003c2780(u32 comuId);
u32 FUN_003c28a0(u32 month, u32 day, const s32* excludedIds, s32 excludedCount, s32* outIds, s32* outCount);
u32 FUN_003c2ab0(u32 month, u32 day);
u32 FUN_003c2b40(s32* outMonth, s32* outDay);
u32 func_003c2c50(u32 comuId);
u32 FUN_003c2df0(u32 comuId);
ComuSasoiRequest* FUN_003c2ee0(s32 comuId);
ComuSasoiRequest* FUN_003c3050(u32 comuId);
u32 FUN_003c30b0(void);
u32 FUN_003c3120(void);
u32 FUN_003c3190(s32* outComuId);
ComuSasoiRequest* FUN_003c3390(void);

u32 func_003c2570(s32 comuId);

#endif
