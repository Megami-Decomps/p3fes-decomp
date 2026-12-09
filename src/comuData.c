#include "rw/rwcore.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "comuData.h"
#include "nmCmdList.h"
#include "Main/g_data.h"
#include "datCalendar.h"
#include "Kosaka/k_assert.h"
extern u8 * comuDataGetNextMeetingDayString(u32 arg0, u32 arg1);



typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#endif
/* One 4-byte row per social link: the link type byte comuDataGetLinkType returns, then the resource id comuDataGetLinkResourceId returns. */
typedef struct ComuLinkTypeRow
{
    s8 type;
    u8 unk_01;
    u16 resourceId;
} ComuLinkTypeRow;
extern ComuLinkTypeRow gComuLinkTypeTable[];
extern u8 * PTR_DAT_006a38e8[];
extern u8 * PTR_DAT_007cd6ec;
extern u8 * PTR_s_Susano_o_006a3ca0[];
extern u8 * PTR_s_next_Friday_006a3bf4[];
extern u8 * PTR_s_next_Monday_006a3be4[];
extern u8 * PTR_s_next_Saturday_006a3bf8[];
extern u8 * PTR_s_next_Sunday_006a3be0[];
extern u8 * PTR_s_next_Thursday_006a3bf0[];
extern u8 * PTR_s_next_Tuesday_006a3be8[];
extern u8 * PTR_s_next_Wednesday_006a3bec[];
extern u8 * PTR_s_tomorrow_006a3bfc[];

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

  if (FUN_00172a50((s16)secondLink) == 0) {
    K_Assert("comuData.c", 0x30);
  }
  if (FUN_00172a50((s16)firstLink) == 0) {
    K_Assert("comuData.c", 0x32);
  }
  row = &PTR_DAT_006a38e8[firstLink * 6];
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
u8 * comuDataGetNextMeetingDayString(u32 arg0, u32 arg1)
{
    int targetDay;
    short currentDay;
    u8 *dayString;
    u32 weekday;

    targetDay = clndGetDaysSinceStartFromDate(arg0, arg1);
    currentDay = datGetDaysSinceApr5();
    if (targetDay == currentDay + 1) {
        return PTR_s_tomorrow_006a3bfc[0];
    }
    weekday = clndGetWeekDay(targetDay);
    switch (weekday) {
    case CALENDAR_DAY_SUNDAY:
        dayString = PTR_s_next_Sunday_006a3be0[0];
        break;
    case CALENDAR_DAY_MONDAY:
        dayString = PTR_s_next_Monday_006a3be4[0];
        break;
    case CALENDAR_DAY_TUESDAY:
        dayString = PTR_s_next_Tuesday_006a3be8[0];
        break;
    case CALENDAR_DAY_WEDNESDAY:
        dayString = PTR_s_next_Wednesday_006a3bec[0];
        break;
    case CALENDAR_DAY_THURSDAY:
        dayString = PTR_s_next_Thursday_006a3bf0[0];
        break;
    case CALENDAR_DAY_FRIDAY:
        dayString = PTR_s_next_Friday_006a3bf4[0];
        break;
    case CALENDAR_DAY_SATURDAY:
        dayString = PTR_s_next_Saturday_006a3bf8[0];
        break;
    default:
        K_Assert("comuData.c", 0xba);
        dayString = PTR_s_next_Sunday_006a3be0[0];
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

  return PTR_s_Susano_o_006a3ca0[index];


}
// FUN_003C43F0


u8 * FUN_003c43f0(void)



{

  return PTR_DAT_007cd6ec;

}
