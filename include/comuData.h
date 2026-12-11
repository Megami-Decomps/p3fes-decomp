#ifndef COMUDATA_H
#define COMUDATA_H

#include "comuEventTypes.h"

const char* comuDataGetWeekdayName(u32 month, u32 day);
u8* comuDataGetNextMeetingDayString(u32 month, u32 day);
const char* comuDataGetDayEventPitch(s32 pitchIdx);
const char* ComuData_GetUltSLPersonasString(u32 idx);
u8* comuDataGetLinkPairEntry(s32 secondLink, s32 firstLink);

u8 * comuDataGetBlankText(void);

#endif