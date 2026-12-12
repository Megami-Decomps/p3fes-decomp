#include "rw/rwcore.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "comuData.h"
#include "nmCmdList.h"
#include "Main/g_data.h"
#include "datCalendar.h"
#include "Kosaka/k_assert.h"
extern u8 * comuDataGetNextMeetingDayString(u32 month, u32 day);



typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#endif
/* One 4-byte row per social link: the link type byte comuDataGetLinkType returns, then the resource id comuDataGetLinkResourceId returns. */
typedef struct ComuLinkTypeRow
{
    s8 type;
    u8 pad_01;
    u16 resourceId;
} ComuLinkTypeRow;
extern ComuLinkTypeRow gComuLinkTypeTable[];
// Provisional name: what the strings mean for a link pair (the accessor is named pair entry)
extern u8 * gComuLinkPairNames[];
extern u8 * gComuBlankText;
extern u8 * gComuUltimatePersonaNames[];
extern u8 * gComuNextMeetingDayStrings[8]; // 0x6a3be0: next Sunday .. next Saturday (weekday order), then tomorrow

static const char* daysStrings[CALENDAR_DAY_MAX] =
{
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

// 006a3ca0 (ultimate social link personas)
static const char* ultSLPersonasStrings[22] = 
{
    "Susano-o", "Surt", "Scathach",
    "Alilat", "Odin", "Kohryu",
    "Cybele", "Thor", "Melchizedek",
    "Arahabaki", "Norn", "Siegfried",
    "Attis", "Thanatos", "Yurlungur",
    "Beelzebub", "Chi You", "Helel",
    "Sandalphon", "Asura", "Messiah",
    "Metatron"
};

// 006a3b40: the five sales pitches of the TV shopping show (ComuDayEvent.pitchIdx 1..5)
static const char* sDayEventPitches[6] = 
{
    "\x81\xd1\x81\xf0\x82\x99\x81\x85\x80\xf7", // slot 0: ten bytes that are not text
    "A perfect gift to capture a woman's heart!",
    "This'll make you much stronger!",
    "Provides excellent protection!",
    "Functional and fashionable!",
    "Guaranteed to make your friends jealous!"
};



/* Region 0x390000-0x3CFFFF recovered prototypes */
const char* comuDataGetWeekdayName(u32 month, u32 day);
const char* comuDataGetDayEventPitch(s32 pitchIdx);

/* Region call-cast macros */
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
void nmListDestroyContext();

const char* ComuData_GetUltSLPersonasString(u32 idx)
{
    idx--;
    K_ASSERT(idx > 0 && idx < ARRAY_SIZE(ultSLPersonasStrings) - 1, 198);

    return ultSLPersonasStrings[idx];
}
// FUN_003C4040
u8 * comuDataGetLinkPairEntry(int secondLink,int firstLink)
{
  u8 **row;

  if (datIsRomanceSocialLink((s16)secondLink) == 0) {
    K_Assert("comuData.c", 0x30);
  }
  if (datIsRomanceSocialLink((s16)firstLink) == 0) {
    K_Assert("comuData.c", 0x32);
  }
  row = &gComuLinkPairNames[firstLink * 6];
  return row[secondLink];
}

// FUN_003C40F0


s8 comuDataGetLinkType(int socialLink)



{

  return gComuLinkTypeTable[socialLink].type;

}



// FUN_003C4110


u16 comuDataGetLinkResourceId(int socialLink)



{

  return gComuLinkTypeTable[socialLink].resourceId;

}
/* Name ('Sunday' .. 'Saturday') of the weekday of the given calendar date. */
// FUN_003c4130
const char* comuDataGetWeekdayName(u32 month, u32 day)
{
    const char* dayString;
    u32 currentDay;

    currentDay = clndGetDaysSinceStartFromDate(month, day);
    currentDay = clndGetWeekDay(currentDay);

    switch(currentDay)
    {
        case CALENDAR_DAY_SUNDAY:
            dayString = daysStrings[CALENDAR_DAY_SUNDAY];
            break;
        case CALENDAR_DAY_MONDAY:
            dayString = daysStrings[CALENDAR_DAY_MONDAY];
            break;
        case CALENDAR_DAY_TUESDAY:
            dayString = daysStrings[CALENDAR_DAY_TUESDAY];
            break;
        case CALENDAR_DAY_WEDNESDAY:
            dayString = daysStrings[CALENDAR_DAY_WEDNESDAY];
            break;
        case CALENDAR_DAY_THURSDAY:
            dayString = daysStrings[CALENDAR_DAY_THURSDAY];
            break;
        case CALENDAR_DAY_FRIDAY:
            dayString = daysStrings[CALENDAR_DAY_FRIDAY];
            break;
        case CALENDAR_DAY_SATURDAY:
            dayString = daysStrings[CALENDAR_DAY_SATURDAY];
            break;
        default:
            K_ASSERT(false, 136);
            dayString = NULL;
    }

    return dayString;
}
// FUN_003c4210
const char* comuDataGetDayEventPitch(s32 pitchIdx)
{
    K_ASSERT(pitchIdx < 6, 147);

    return sDayEventPitches[pitchIdx];
}
/* Text for the day of a meeting: the 'tomorrow' string when the date is tomorrow, otherwise 'next <weekday>' for that date. */
// FUN_003C4270
u8 * comuDataGetNextMeetingDayString(u32 month, u32 day)
{
    int targetDay;
    short currentDay;
    u8 *dayString;
    u32 weekday;

    targetDay = clndGetDaysSinceStartFromDate(month, day);
    currentDay = datGetDaysSinceApr5();
    if (targetDay == currentDay + 1) {
        return gComuNextMeetingDayStrings[7];
    }
    weekday = clndGetWeekDay(targetDay);
    switch (weekday) {
    case CALENDAR_DAY_SUNDAY:
        dayString = gComuNextMeetingDayStrings[0];
        break;
    case CALENDAR_DAY_MONDAY:
        dayString = gComuNextMeetingDayStrings[1];
        break;
    case CALENDAR_DAY_TUESDAY:
        dayString = gComuNextMeetingDayStrings[2];
        break;
    case CALENDAR_DAY_WEDNESDAY:
        dayString = gComuNextMeetingDayStrings[3];
        break;
    case CALENDAR_DAY_THURSDAY:
        dayString = gComuNextMeetingDayStrings[4];
        break;
    case CALENDAR_DAY_FRIDAY:
        dayString = gComuNextMeetingDayStrings[5];
        break;
    case CALENDAR_DAY_SATURDAY:
        dayString = gComuNextMeetingDayStrings[6];
        break;
    default:
        K_Assert("comuData.c", 0xba);
        dayString = gComuNextMeetingDayStrings[0];
    }
    return dayString;
}
// FUN_003C4390


u8 * comuDataGetUltimatePersonaName(int socialLink)
{
  int index;

  index = socialLink - 1;

  if ((0x15 < index) || (index < 0)) {

    K_Assert("comuData.c",0xc6);

  }

  return gComuUltimatePersonaNames[index];


}
// Provisional name: never ran, 'blank text' is inferred from the HanDenwa caller that clears three message slots with it
// FUN_003C43F0


u8 * comuDataGetBlankText(void)



{

  return gComuBlankText;

}
