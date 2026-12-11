#ifndef DAT_CALENDAR_WORK_H
#define DAT_CALENDAR_WORK_H

#include "Utils.h"
#include "rw/std/stddef.h"

// 4 bytes. One social link meeting on the calendar. A month of zero marks the first free entry.
typedef struct DatSocialLinkDate
{
    u8 month;      // 0x00
    u8 day;        // 0x01
    u8 linkId;     // 0x02
    u8 unused0003; // 0x03
} DatSocialLinkDate;

// 0x40c bytes at gGlobalWork + 0x59c. The date list has no alignment, so it starts right after timeSkipTarget (+0xb).
typedef struct CalendarWork
{
    s16 daysSinceApr5;  // days since start of the game
    u8 time;
    u32 skipToTarget;   // 0 no skip, 1 skip
    s16 daysSkipTarget; // in days since april 5th (for example: daysSkipTarget = 40 -> will skip to may 15th)
    s8 timeSkipTarget;  // see enum 'CalendarTime'
    DatSocialLinkDate dates[256]; // 0x0b. Saved as one 0x400 byte chunk
} CalendarWork;

typedef char CalendarWorkSizeCheck[(sizeof(CalendarWork) == 0x40c) ? 1 : -1];
typedef char CalendarWorkDatesCheck[(offsetof(CalendarWork, dates) == 0xb) ? 1 : -1];

#endif
