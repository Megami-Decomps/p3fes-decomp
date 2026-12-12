#ifndef COMUFUNCTION_H
#define COMUFUNCTION_H

#include "Utils.h"
#include "comuTable.h"

SiteibiEventTable* Comu_GetSiteibiEvtTable();

// Max level a social link can reach (10 for the links that cap out, mt_sceneFunc.c).
// 1 when the link still owes this event its next rank (mt_sceneFunc.c).
u32 Comu_IsRankRecordFlagClear();  // (socialLink, level): the link id is passed with the full width of the u64 source value
// Whether the command's social link is left unranked (mt_sceneFunc.c).
u32 Comu_HasSpotLink(ComuSasoiCandidate* record);
// Stores the rank the command reached into the entry (mt_sceneFunc.c).
u32 Comu_BuildLinkEventCandidate(s32 socialLink, ComuSasoiCandidate* candidate);

#endif