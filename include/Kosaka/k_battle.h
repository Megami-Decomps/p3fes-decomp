#ifndef KOSAKA_K_BATTLE_H
#define KOSAKA_K_BATTLE_H

#include "Utils.h"
#include "Kosaka/Field/k_encount.h"
void K_Encount_SetPaused(u32 paused);
/* Party scans of the periodic field events (K_Support_UpdateSupporterProcTask): each clears the record, lists the active party members
 * (slots 1..3) that qualify and returns 1 when it listed any. */
s32 K_Encount_ListFollowersBelow30PercentHp(EncounterRecord* record);
s32 K_Encount_ListPoisonedFollowersAtLeast30PercentHp(EncounterRecord* record);
s32 K_Encount_ListFollowersFrom30ToUnder60PercentHp(EncounterRecord* record);

#endif