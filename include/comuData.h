#ifndef COMUDATA_H
#define COMUDATA_H

#include "comuEventTypes.h"

const char* Day_GetCurrentDayString(u32 month, u32 day);
u8* comuDataGetNextMeetingDayString(u32 month, u32 day);
const char* ComuData_FUN_003c4210(s32 idx);
const char* ComuData_GetUltSLPersonasString(u32 idx);
u8* comuDataGetLinkPairEntry(s32 secondLink, s32 firstLink);

u8 * FUN_003c43f0(void);

#endif