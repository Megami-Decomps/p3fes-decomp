#include "Kernel/Kwln/kwlnTask.h"
#include "mc.h"
#include "Kernel/h_memcard.h"
#include "Main/datAuxData.h"
#include "include_asm.h"
#include "h_sfd_async.h"
#include "Kernel/Kwln/kwln.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"
#include "Script/scrTraceCode.h"
#include "uttmx.h"
#include "fr_font_internal.h"
#include "h_cutin.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Main/Battle/Result/br_friend.h"

#include "Main/Game/game_support.h"
#include "Event/Comu/comuFunction.h"
#include "Main/admini.h"
#include "Kosaka/k_sequence.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datEquipment.h"
#include "h_cursor.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "h_maestro.h"
#include "h_pad.h"
#include "h_sfdply.h"
#include "temporary.h"
#include "Scene/mt_sceneFunc.h"
#include "rwEngineCalls.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
#include "datCalendar.h"
#include "g_flags.h"
#include "datCalendarCondition.h"
#include "frFontIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "hsndIds.h"
typedef struct
{
    f32 x;
    f32 y;
} CalendarPackedPosition;

typedef struct
{
    s16 month;
    s16 day;
} Holiday;

// 005e3a40
static const Holiday sHolidays[] = 
{
    {CALENDAR_MONTH_APRIL, 29}, {CALENDAR_MONTH_MAY, 4}, {CALENDAR_MONTH_MAY, 5},
    {CALENDAR_MONTH_JULY, 20}, {CALENDAR_MONTH_JULY, 21}, {CALENDAR_MONTH_JULY, 22},
    {CALENDAR_MONTH_JULY, 23}, {CALENDAR_MONTH_JULY, 26}, {CALENDAR_MONTH_JULY, 27},
    {CALENDAR_MONTH_JULY, 28}, {CALENDAR_MONTH_JULY, 29}, {CALENDAR_MONTH_JULY, 30},
    {CALENDAR_MONTH_JULY, 31}, {CALENDAR_MONTH_AUGUST, 1}, {CALENDAR_MONTH_AUGUST, 2},
    {CALENDAR_MONTH_AUGUST, 3}, {CALENDAR_MONTH_AUGUST, 4}, {CALENDAR_MONTH_AUGUST, 5},
    {CALENDAR_MONTH_AUGUST, 6}, {CALENDAR_MONTH_AUGUST, 7}, {CALENDAR_MONTH_AUGUST, 8},
    {CALENDAR_MONTH_AUGUST, 9}, {CALENDAR_MONTH_AUGUST, 10}, {CALENDAR_MONTH_AUGUST, 11},
    {CALENDAR_MONTH_AUGUST, 12}, {CALENDAR_MONTH_AUGUST, 13}, {CALENDAR_MONTH_AUGUST, 14} ,
    {CALENDAR_MONTH_AUGUST, 15}, {CALENDAR_MONTH_AUGUST, 16}, {CALENDAR_MONTH_AUGUST, 17},
    {CALENDAR_MONTH_AUGUST, 18}, {CALENDAR_MONTH_AUGUST, 19}, {CALENDAR_MONTH_AUGUST, 20},
    {CALENDAR_MONTH_AUGUST, 21}, {CALENDAR_MONTH_AUGUST, 22}, {CALENDAR_MONTH_AUGUST, 23},
    {CALENDAR_MONTH_AUGUST, 24},
    {CALENDAR_MONTH_AUGUST, 25}, {CALENDAR_MONTH_AUGUST, 26}, {CALENDAR_MONTH_AUGUST, 27},
    {CALENDAR_MONTH_AUGUST, 28}, {CALENDAR_MONTH_AUGUST, 29}, {CALENDAR_MONTH_AUGUST, 30},
    {CALENDAR_MONTH_AUGUST, 31}, {CALENDAR_MONTH_SEPTEMBER, 21}, {CALENDAR_MONTH_SEPTEMBER, 22},
    {CALENDAR_MONTH_SEPTEMBER, 23}, {CALENDAR_MONTH_OCTOBER, 12}, {CALENDAR_MONTH_NOVEMBER, 3},
    {CALENDAR_MONTH_NOVEMBER, 17}, {CALENDAR_MONTH_NOVEMBER, 18}, {CALENDAR_MONTH_NOVEMBER, 19},
    {CALENDAR_MONTH_NOVEMBER, 20}, {CALENDAR_MONTH_NOVEMBER, 23}, {CALENDAR_MONTH_DECEMBER, 23},
    {CALENDAR_MONTH_DECEMBER, 27}, {CALENDAR_MONTH_DECEMBER, 28}, {CALENDAR_MONTH_DECEMBER, 29},
    {CALENDAR_MONTH_DECEMBER, 30}, {CALENDAR_MONTH_DECEMBER, 31}, {CALENDAR_MONTH_JANUARY, 1},
    {CALENDAR_MONTH_JANUARY, 2}, {CALENDAR_MONTH_JANUARY, 3}, {CALENDAR_MONTH_JANUARY, 4},
    {CALENDAR_MONTH_JANUARY, 5}, {CALENDAR_MONTH_JANUARY, 6}, {CALENDAR_MONTH_JANUARY, 7},
    {CALENDAR_MONTH_JANUARY, 10}, {CALENDAR_MONTH_JANUARY, 11}, {CALENDAR_MONTH_FEBRUARY, 11},
    {CALENDAR_MONTH_MARCH, 22}, {-1, -1},
};

s16 gNumOfDaysInMonths[CALENDAR_MONTH_MAX - 1] =
{  /*JAN FEB MAR APR MAY JUN JUL AUG SEP OCT NOV DEC*/
     31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

// 005e38d0. Moon phases from April 5, 2009 through April 4, 2010.
// Values intentionally use MoonPhases' retail enum order; the final four entries are zero.
static const u8 daysMoonPhases[365] =
{
    10, 11, 12, 13, 14, 15, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28,
    29, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18, 19,
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18, 19, 20,
    21, 22, 23, 24, 25, 26, 27, 28, 29, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 29, 0, 1,
    2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 13, 14, 15, 16, 17, 18, 19, 20,
    21, 22, 23, 24, 25, 26, 27, 29, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
    12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 29, 0, 1, 2,
    3, 4, 5, 6, 7, 8, 9, 10, 11, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
    22, 23, 24, 25, 26, 27, 29, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
    13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 29, 0, 1, 2, 3,
    4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 17, 18, 19, 20, 21, 22,
    23, 24, 25, 26, 27, 29, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 12,
    13, 14, 15, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 0, 1, 2, 3,
    4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
    25, 26, 27, 28, 28, 29, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14,
    15, 0, 0, 0, 0,
};

static KwlnTask* sClndTask; // 007cdfec. Task name = "CalenderDraw"

s32 clndFindAndExecSiteibiEvents();
u32 clndIsHolidayOrSundayAt(s16 daysSinceApr5);
KwlnTask* clndSinyaSeq(KwlnTask* clndTask);
KwlnTask* clndSouchouSeq(KwlnTask* clndTask);
KwlnTask* clndAsaSeq(KwlnTask* clndTask);
void clndResetDailyGuards(void);
KwlnTask* clndGozenSeq(KwlnTask* clndTask);
KwlnTask* clndHiruyasumiSeq(KwlnTask* clndTask);
KwlnTask* clndGogoSeq(KwlnTask* clndTask);
KwlnTask* clndHoukagoSeq(KwlnTask* clndTask);
KwlnTask* clndYoruSeq(KwlnTask* clndTask);
KwlnTask* clnd25Seq(KwlnTask* clndTask, u32* specialAction);
void clndEnterSavedLocation(void);
void clndDayPartsStartTransition(KwlnTask* task, u32 confirmed);
void clndDayPartsSetCurrent(KwlnTask* task, u32 confirmed);
KwlnTask* clndCreateDayPartsDrawTask(KwlnTask* parent);
KwlnTask* clndCreateConditionHelpDrawTask(KwlnTask* parent);
void* clndUpdateDayChgDrawTask(KwlnTask* task);
void clndDestroyDayChgDrawTask(KwlnTask* task);
KwlnTask* clndCreateDayChgDrawTask(KwlnTask* parent, s16 sourceMonth, s16 sourceDay, s16 targetMonth, s16 targetDay);
void clndDrawDayChgYearAndMonth(void* resource, CalendarPackedPosition position, s16 alpha, s16 month);
void clndDrawDayChgTodayMarker(void* resource, CalendarPackedPosition position, s16 alpha, s16 day);
void clndDrawDayChgDayStrip(void* resource, CalendarPackedPosition position, s16 alpha, s16 month, s16 day);
void clndDrawDayChgStripFrame(void* resource, CalendarPackedPosition position, s16 alpha);
void clndDrawDayChgTopBar(void* resource, CalendarPackedPosition position, s16 alpha);
void clndDrawDayChgBottomBar(void* resource, CalendarPackedPosition position, s16 alpha);
void* clndUpdateTimeChgDrawTask(KwlnTask* task);
void clndDestroyTimeChgDrawTask(KwlnTask* task);
KwlnTask* clndCreateTimeChgDrawTask(KwlnTask* parent, s32 currentValue, s32 targetValue);
void clndDrawTimeChgLabelUpper(MaestroBlobNode* resource, CalendarPackedPosition position, u32 alpha, s16 selection);
void clndDrawTimeChgLabelLower(MaestroBlobNode* resource, CalendarPackedPosition position, u32 alpha, s16 selection);
void* clndUpdateTime25ChgDrawTask(KwlnTask* task);
void clndDestroyTime25ChgDrawTask(KwlnTask* task);
KwlnTask* clndCreateTime25ChgDrawTask(KwlnTask* parent);
void* clndUpdateConditionHelpDrawTask(KwlnTask* task);
void nowLoadingDrawIcon(s32 tilt, s32 spinPhase, s32 alpha);
void* nowLoadingUpdateTask(KwlnTask* task);
void clndDrawGojituDayParts(KwlnTask* task, s32 month, s32 day, s32 time);
void* clndUpdateGojituDayPartsDrawTask(KwlnTask* task);
void clndDestroyGojituDayPartsDrawTask(KwlnTask* task);
void clndSetGojituDayPartsDate(KwlnTask* task, s32 month, s32 day, s32 time);
KwlnTask* clndCreateGojituDayPartsDrawTask(KwlnTask* parent, s32 month, s32 day, s32 time);
u32 clndDayPartsIsIdle(KwlnTask* task);
KwlnTask* clndExecSiteibiEvent(KwlnTask* clndTask, s32 eventIndex);
// Table behind Comu_GetFlagChangeTable: flag changes that apply on a calendar date
typedef struct CalendarFlagRecord
{
    u8 month;      // 0x00
    u8 day;        // 0x01
    u16 setFlag;   // 0x02. Flag set on that date, 0 for none
    u16 clearFlag; // 0x04. Flag cleared on that date, 0 for none
} CalendarFlagRecord;

typedef struct CalendarFlagTable
{
    CalendarFlagRecord* records;
    u32 total;
} CalendarFlagTable;

extern s32 clndGetMonthFromDaysSinceApr5(s32 daysSinceApr5);
extern s32 clndGetDayOfMonthFromDaysSinceApr5(s32 daysSinceApr5);
extern void btlRollPartyFatigue(void);
extern CalendarDateTable* Comu_GetPhysicalConditionTable(void);
extern CalendarFlagTable* Comu_GetFlagChangeTable(void);
extern void K_Misc_UpdateDayTypeFlags(void);
extern KwlnTask* comuTimerCreateProcessTask(KwlnTask* parent, u8 time);
extern KwlnTask* K_Field_CreateRootTask(KwlnTask* parent, ...);

extern const DatPcEquipPair gPcDefaultItemSlots[9][12]; /* row pcId - 2: what datScrCmd_RESET_PARTY_ITEM_SLOTS and clndStartDay copy into gPcs[pcId].itemSlots */
extern s32 sCalendarMoonBlinkCount;
void* clndUpdateTask(KwlnTask* clndTask);
void clndDestroyTask(KwlnTask* clndTask);

 

// W295: fell to volatile lhu arg pin + pointer-cast offset addu orientation; not a floor.





#pragma push
/* Removing this loses FUN_0017d830 (MATCH nd0 -> MISMATCH nd93) and 4 more - measured W161. */
#pragma opt_loop_invariants on
 
/* Month (1..12) of a day count since 4/5: adds 4 (4/5 is day 4 of April), subtracts the month lengths of
 * gNumOfDaysInMonths from April on and wraps December to January.
 * Retail keeps the table base in a register (opt_loop_invariants). */
// FUN_0017d830 MATCHING
s32 clndGetMonthFromDaysSinceApr5(s32 daysSinceApr5)
{
    s16 days;
    s16 month;

    month = CALENDAR_MONTH_APRIL;
    days = daysSinceApr5 + 4;

    while (true)
    {
        if (days < gNumOfDaysInMonths[month - 1])
        {
            break;
        }

        days -= gNumOfDaysInMonths[month - 1];
        month++;

        if (month > CALENDAR_MONTH_DECEMBER)
        {
            month = CALENDAR_MONTH_JANUARY;
        }
    }

    return month;
}

#pragma opt_propagation on
// FUN_0017d8b0 MATCHING
s32 clndGetDaysSinceStartFromDate(s32 month, s32 day)
{
    s32 dayAccumulator = 0;
    s32 m = CALENDAR_MONTH_APRIL;
    s32 monthEnd = CALENDAR_MONTH_MAX;
    s32 monthsInYear = CALENDAR_MONTH_DECEMBER;
    s32 firstMonth = CALENDAR_MONTH_JANUARY;
    s32 startMonth;
    startMonth = m;

    for (;;)
    {
        if (month == startMonth)
        {
            break;
        }

        dayAccumulator += gNumOfDaysInMonths[m - 1];
        m++;
        month--;

        if (month == 0)
        {
            month = monthsInYear;
        }
        if (m == monthEnd)
        {
            m = firstMonth;
        }
    }

    return dayAccumulator + (day - 5); // - 5 because the game starts in april 5th
}

/* Month (1..12) of today (datGetDaysSinceApr5()), same scan as clndGetMonthFromDaysSinceApr5. */
// FUN_0017d920 MATCHING
s32 clndGetCurrentMonth(void)
{
    s16 daysSinceApr5;
    s16 month;

    daysSinceApr5 = datGetDaysSinceApr5();
    month = CALENDAR_MONTH_APRIL;
    daysSinceApr5 += 4;
    while (true)
    {
        if (daysSinceApr5 < gNumOfDaysInMonths[month - 1])
        {
            break;
        }

        daysSinceApr5 -= gNumOfDaysInMonths[month - 1];
        month++;
        if (month > CALENDAR_MONTH_DECEMBER)
        {
            month = CALENDAR_MONTH_JANUARY;
        }
    }

    return month;
}

/* Day of the month of a day count since 4/5: the remainder of the month scan of clndGetMonthFromDaysSinceApr5, plus 1. */
// FUN_0017d9c0 MATCHING
s32 clndGetDayOfMonthFromDaysSinceApr5(s32 daysSinceApr5)
{
    s16 days;
    s16 month;

    month = CALENDAR_MONTH_APRIL;
    days = daysSinceApr5 + 4;

    while (true)
    {
        if (days < gNumOfDaysInMonths[month - 1])
        {
            break;
        }

        days -= gNumOfDaysInMonths[month - 1];
        month++;

        if (month > CALENDAR_MONTH_DECEMBER)
        {
            month = CALENDAR_MONTH_JANUARY;
        }
    }

    return days + 1;
}

// FUN_0017da40. Return the current day of the month MATCHING
s32 clndGetCurrentDay(void)
{
    s16 daysSinceApr5;
    s16 month;
    daysSinceApr5 = datGetDaysSinceApr5();
    month = CALENDAR_MONTH_APRIL;
    daysSinceApr5 += 4;
    while (true)
    {
        if (daysSinceApr5 < gNumOfDaysInMonths[month - 1])
        {
            break;
        }

        daysSinceApr5 -= gNumOfDaysInMonths[month - 1];
        month++;
        if (month > CALENDAR_MONTH_DECEMBER)
        {
            month = CALENDAR_MONTH_JANUARY;
        }
    }

    return daysSinceApr5 + 1;
}
#pragma pop

// FUN_0017dae0
s32 clndGetWeekDay(s32 daysSinceApr5)
{
    return (daysSinceApr5 + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX;
}

// FUN_0017db00
u32 clndGetCurrentWeekDay()
{
    s32 daysSinceApr5 = datGetDaysSinceApr5();

    return (daysSinceApr5 + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX;
}
/* Retail expands the month and day computations (the bodies of clndGetMonthFromDaysSinceApr5 and
 * clndGetDayOfMonthFromDaysSinceApr5) into clndIsHolidayOrSundayAt and clndFindNextHolidayOrSunday while every other caller keeps the jal. */
static inline s32 clndInlineMonth(s32 daysSinceApr5)
{
    s16 days;
    s16 month;

    month = CALENDAR_MONTH_APRIL;
    days = daysSinceApr5 + 4;
    while (true)
    {
        if (days < gNumOfDaysInMonths[month - 1])
        {
            break;
        }
        days -= gNumOfDaysInMonths[month - 1];
        month++;
        if (month > CALENDAR_MONTH_DECEMBER)
        {
            month = CALENDAR_MONTH_JANUARY;
        }
    }
    return month;
}

static inline s32 clndInlineDay(s32 daysSinceApr5)
{
    s16 days;
    s16 month;

    month = CALENDAR_MONTH_APRIL;
    days = daysSinceApr5 + 4;
    while (true)
    {
        if (days < gNumOfDaysInMonths[month - 1])
        {
            break;
        }
        days -= gNumOfDaysInMonths[month - 1];
        month++;
        if (month > CALENDAR_MONTH_DECEMBER)
        {
            month = CALENDAR_MONTH_JANUARY;
        }
    }
    return days + 1;
}

/* measured: clndIsHolidayOrSundayAt 94 differing words -> 0 with opt_loop_invariants (retail hoists the table base out of the month and day scans) */
#pragma opt_loop_invariants on
/* True when the given day count is a Sunday or one of the sHolidays dates (month / day against the table up to its -1
 * sentinel).
 * Same test as clndIsHolidayOrSunday, for a given day count instead of today. */
// FUN_0017DB40
u32 clndIsHolidayOrSundayAt(s16 daysSinceApr5)
{
    s16 month;
    s16 day;
    s16 i;

    if ((daysSinceApr5 + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX ==
        CALENDAR_DAY_SUNDAY)
    {
        return true;
    }

    month = clndInlineMonth(daysSinceApr5);
    day = clndInlineDay(daysSinceApr5);
    for (i = 0; i < 0x164; i++)
    {
        if (sHolidays[i].month == -1)
        {
            break;
        }
        if (sHolidays[i].month == month && sHolidays[i].day == day)
        {
            return true;
        }
    }
    return false;
}
#pragma opt_loop_invariants reset
#pragma push
#pragma opt_loop_invariants on
/* True when today is a Sunday or listed in sHolidays (the FLG_DAY_IS_DAYOFF test): month and day come from the two
 * scans, then the table is searched up to the -1 sentinel. */
// FUN_0017dcf0
s32 clndIsHolidayOrSunday(void)
{
    s16 daysSinceApr5;
    s16 currDayOfMonth;
    s16 currMonth;
    s16 i;
    s32 month;
    const Holiday* holidays;
    s32 day;
    s16 sentinel;

    daysSinceApr5 = datGetDaysSinceApr5();
    if ((daysSinceApr5 + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_SUNDAY)
    {
        return true;
    }

    currMonth = clndGetMonthFromDaysSinceApr5(daysSinceApr5);
    currDayOfMonth = clndGetDayOfMonthFromDaysSinceApr5(daysSinceApr5);
    i = 0;
    month = currMonth;
    day = currDayOfMonth;
    holidays = sHolidays;
    sentinel = -1;
    for (; i < 0x164; i++)
    {
        if (holidays[i].month == sentinel)
        {
            break;
        }
        if (month == holidays[i].month && day == holidays[i].day)
        {
            return true;
        }
    }

    return false;
}
#pragma pop
/* Retail searches for the next holiday through the same Sunday-or-holiday test as clndIsHolidayOrSundayAt, expanded in place (the v0 = 1 / v0 = 0 merge of an inlined return). */
static inline s32 clndIsHolidayAt(s16 daysSinceApr5)
{
    s16 month;
    s16 day;
    s16 i;

    if ((daysSinceApr5 + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_SUNDAY)
    {
        return true;
    }
    month = clndGetMonthFromDaysSinceApr5(daysSinceApr5);
    day = clndGetDayOfMonthFromDaysSinceApr5(daysSinceApr5);
    for (i = 0; i < 0x164; i++)
    {
        if (sHolidays[i].month == -1)
        {
            break;
        }
        if (month == sHolidays[i].month && day == sHolidays[i].day)
        {
            return true;
        }
    }
    return false;
}

/* measured: clndFindNextHolidayOrSunday nd 367 -> 0 with opt_loop_invariants on, the expanded holiday test below and s32 resultDay. */
#pragma push
#pragma opt_loop_invariants on
/* Searches from tomorrow up to day 351 for the next Sunday or holiday and returns its month and day through the
 * pointers (1), or 0 when there is none left. */
// FUN_0017DDF0
s32 clndFindNextHolidayOrSunday(s16 *month, s16 *day)
{
    s16 daysSinceApr5;
    s32 holiday;
    s16 resultMonth;
    s32 resultDay;

    daysSinceApr5 = datGetDaysSinceApr5() + 1;
    while (true)
    {
        if (daysSinceApr5 >= 0x15f)
        {
            return 0;
        }
        holiday = clndIsHolidayAt(daysSinceApr5);
        if (holiday == 0)
        {
            daysSinceApr5++;
            continue;
        }
        resultMonth = clndInlineMonth(daysSinceApr5);
        resultDay = clndInlineDay(daysSinceApr5);
        *month = resultMonth;
        *day = resultDay;
        return 1;
    }
}
#pragma pop

/* measured: clndIsDateConditionMet nd 245 -> 116 with opt_loop_invariants (retail hoists the table base out of the month scan); the rest is the default arm, where the weekday call comes before the second div */
#pragma push
#pragma opt_loop_invariants on
/* Tests a calendar condition code against today: 0 = the given month / day, 1..7 = weekday Sunday..Saturday, 100 =
 * Sunday or holiday, 101 = not Sunday, otherwise week and weekday (condition / 10 - 1 = Sunday boundaries between the
 * 1st and today, i.e. the calendar week of the month with weeks starting on Sunday; condition % 10 - 1 = weekday, 0 =
 * Sunday).
 * The month / day arguments are only used by condition 0. */
// FUN_0017E050
u32 clndIsDateConditionMet(s32 condition, s32 month, s32 day)
{
    s16 monthIndex;
    s16 days;
    s16 elapsed;
    s16 weekDay;
    s16 step;
    s16 weekIndex;
    s32 weekdayNow;

    monthIndex = CALENDAR_MONTH_APRIL;
    days = datGetDaysSinceApr5() + 4;
    elapsed = 0;
    while (true)
    {
        if (days < gNumOfDaysInMonths[monthIndex - 1])
        {
            break;
        }
        days -= gNumOfDaysInMonths[monthIndex - 1];
        elapsed += gNumOfDaysInMonths[monthIndex - 1];
        monthIndex++;
        if (monthIndex > CALENDAR_MONTH_DECEMBER)
        {
            monthIndex = CALENDAR_MONTH_JANUARY;
        }
    }
    weekDay = (elapsed + 3) % CALENDAR_DAY_MAX;
    weekIndex = 0;
    step = 0;
    while (step < days)
    {
        weekDay++;
        if (weekDay == CALENDAR_DAY_MAX)
        {
            weekIndex++;
            weekDay = 0;
        }
        step++;
    }
    switch (condition)
    {
    case CALENDAR_COND_DATE:
        if (month == elapsed && day == days + 1)
        {
            return true;
        }
        break;
    case CALENDAR_COND_SUNDAY:
        if ((datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_SUNDAY)
        {
            return true;
        }
        break;
    case CALENDAR_COND_MONDAY:
        if ((datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_MONDAY)
        {
            return true;
        }
        break;
    case CALENDAR_COND_TUESDAY:
        if ((datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_TUESDAY)
        {
            return true;
        }
        break;
    case CALENDAR_COND_WEDNESDAY:
        if ((datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_WEDNESDAY)
        {
            return true;
        }
        break;
    case CALENDAR_COND_THURSDAY:
        if ((datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_THURSDAY)
        {
            return true;
        }
        break;
    case CALENDAR_COND_FRIDAY:
        if ((datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_FRIDAY)
        {
            return true;
        }
        break;
    case CALENDAR_COND_SATURDAY:
        if ((datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX == CALENDAR_DAY_SATURDAY)
        {
            return true;
        }
        break;
    case CALENDAR_COND_HOLIDAY_OR_SUNDAY:
        if (clndIsHolidayOrSundayAt(datGetDaysSinceApr5()) != 0)
        {
            return true;
        }
        break;
    case CALENDAR_COND_NOT_SUNDAY:
        if ((datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX != CALENDAR_DAY_SUNDAY)
        {
            return true;
        }
        break;
    default:
        if (weekIndex == condition / 10 - 1)
        {
            weekdayNow = (datGetDaysSinceApr5() + CALENDAR_DAY_MAX) % CALENDAR_DAY_MAX;
            if (condition % 10 - 1 == weekdayNow)
            {
                return true;
            }
        }
        break;
    }
    return false;
}
#pragma pop
// FUN_0017e480
u32 clndIsDateInRange(u32 startMonth, u32 startDay, u32 endMonth, u32 endDay)
{
    s32 startDate = clndGetDaysSinceStartFromDate(startMonth, startDay);
    s32 endDate = clndGetDaysSinceStartFromDate(endMonth, endDay);

    if (datGetDaysSinceApr5() >= startDate && datGetDaysSinceApr5() <= endDate)
    {
        return true;
    }

    return false;
}


 



// FUN_0017e520
u32 clndIsDateInRangeFromDate(u32 monthToTest, u32 dayToTest,
                                  u32 startMonth, u32 startDay,
                                  u32 endMonth, u32 endDay)
{
    s32 startDate = clndGetDaysSinceStartFromDate(startMonth, startDay);
    s32 endDate = clndGetDaysSinceStartFromDate(endMonth, endDay);
    s32 testDate = clndGetDaysSinceStartFromDate(monthToTest, dayToTest);

    if (testDate >= startDate && testDate <= endDate)
    {
        return true;
    }

    return false;
}

// FUN_0017e5d0
int clndIsDateInRangeFromStart(u32 month, u32 day, u32 range)
{
    s32 startDate;
    s32 endDate;

    if (range == 0)
    {
        H_Dbprt_FmtLog("Calender chk range is 0 ");
        return false;
    }

    startDate = clndGetDaysSinceStartFromDate(month, day);
    endDate = startDate + (range - 1);

    if (datGetDaysSinceApr5() >= startDate && datGetDaysSinceApr5() <= endDate)
    {
        return true;
    }

    return false;
}

/* measured: clndUpdateTask 0 edit instructions with opt_loop_invariants on (hoists the month-table base out of the date loops; the setting stays on for the rest of the unit). */
#pragma opt_loop_invariants on
/* Update of the 'CalenderDraw' calendar task, one case per CalendarTaskState: the debug date browser (pad keys move
 * the date and time), then the day loop BEGIN_DAY -> SELECT_TIME_ACTION (runs the sequence of the current time slot:
 * clndSouchouSeq .. clnd25Seq) -> WAIT_ACTION_* -> SKIP, which advances the clock (Saturday school day: Morning ->
 * After School, holiday: Early Morning -> Afternoon -> Evening, a pending skip target) and loops.
 * The load / restart states re-confirm the HUD and re-enter the saved location; STOP_DELAY ends the task. */
// FUN_0017e680
void* clndUpdateTask(KwlnTask* clndTask)
{
    CalendarTaskWork* work = clndTask->workData;
    RwRGBA color;
    RwV2d cursorPos;
    RwV2d pos;
    RwRect rect;
    s32 curMonth;
    s16 daysSinceApr5;
    s16 month;
    s16 totalDaysBeforeMonth;
    s16 dayOfWeek;
    s16 weekday;
    s32 currentDay;
    s16 dayCount;
    s32 firstWeekday;
    s16 i;
    u16 padState;
    u32 specialAction;
    u32 time;
    KwlnTask* actionTask;

    switch (work->state)
    {
        case CLNDTASK_STATE_DEBUG_INIT:
        {
            rect.x = 0;
            rect.y = 0;
            rect.w = 252;
            rect.h = 168;
            cursorPos.x = 24.0f;
            cursorPos.y = 84.0f;
            color.a = 255;
            color.r = 0;
            color.b = 100;
            color.g = 0;
            work->debugCursorBg = H_Cursor_CreateTask(clndTask, 2.0f, cursorPos, rect, color);
            rect.x = 0;
            rect.y = 0;
            rect.w = 36;
            rect.h = 12;
            cursorPos.x = 24.0f;
            cursorPos.y = 84.0f;
            color.a = 255;
            color.r = 120;
            color.b = 0;
            color.g = 0;
            work->debugCursor = H_Cursor_CreateTask(clndTask, 1.0f, cursorPos, rect, color);
            work->state = CLNDTASK_STATE_DEBUG_UPDATE;
            break;
        }

        case CLNDTASK_STATE_DEBUG_UPDATE:
        {
            padState = gPads[HPAD_PORT_1].btn.justPressedRepeat;
            if (padState & HPAD_BTN_LEFT)
            {
                daysSinceApr5 = datGetDaysSinceApr5() - 1;
                datSetDaysSinceApr5(daysSinceApr5);
                if (datGetDaysSinceApr5() < 0)
                {
                    datSetDaysSinceApr5(364);
                }
            }
            else if (padState & HPAD_BTN_RIGHT)
            {
                daysSinceApr5 = datGetDaysSinceApr5() + 1;
                datSetDaysSinceApr5(daysSinceApr5);
                if (datGetDaysSinceApr5() > 364)
                {
                    datSetDaysSinceApr5(0);
                }
            }
            else if (padState & HPAD_BTN_UP)
            {
                daysSinceApr5 = datGetDaysSinceApr5() - 7;
                datSetDaysSinceApr5(daysSinceApr5);
                if (datGetDaysSinceApr5() < 0)
                {
                    datSetDaysSinceApr5(0);
                }
            }
            else if (padState & HPAD_BTN_DOWN)
            {
                daysSinceApr5 = datGetDaysSinceApr5() + 7;
                datSetDaysSinceApr5(daysSinceApr5);
                if (datGetDaysSinceApr5() > 364)
                {
                    datSetDaysSinceApr5(364);
                }
            }
            else if (padState & HPAD_BTN_L1)
            {
                if (datGetTime() == CALENDAR_TIME_SOUCHOU)
                {
                    datSetTime(CALENDAR_TIME_DARK_HOUR);
                    if (datGetDaysSinceApr5() != 0)
                    {
                        datSetDaysSinceApr5(datGetDaysSinceApr5() - 1);
                    }
                }
                else
                {
                    datSetTime(datGetTime() - 1);
                }
            }
            else if (padState & HPAD_BTN_R1)
            {
                if (datGetTime() == CALENDAR_TIME_DARK_HOUR)
                {
                    datSetTime(CALENDAR_TIME_SOUCHOU);
                    if (datGetDaysSinceApr5() != 0)
                    {
                        datSetDaysSinceApr5(datGetDaysSinceApr5() + 1);
                    }
                }
                else
                {
                    datSetTime(datGetTime() + 1);
                }
            }
            else if (padState & HPAD_BTN_L2)
            {
                if (clndGetMonthFromDaysSinceApr5(datGetDaysSinceApr5()) != CALENDAR_MONTH_APRIL)
                {
                    curMonth = clndGetMonthFromDaysSinceApr5(datGetDaysSinceApr5());
                    datSetDaysSinceApr5(datGetDaysSinceApr5() - gNumOfDaysInMonths[curMonth - 1]);
                    if (datGetDaysSinceApr5() < 0)
                    {
                        datSetDaysSinceApr5(0);
                    }
                }
            }
            else if (padState & HPAD_BTN_R2)
            {
                if (clndGetMonthFromDaysSinceApr5(datGetDaysSinceApr5()) != CALENDAR_MONTH_MARCH)
                {
                    curMonth = clndGetMonthFromDaysSinceApr5(datGetDaysSinceApr5());
                    currentDay = datGetDaysSinceApr5();
                    datSetDaysSinceApr5(currentDay + gNumOfDaysInMonths[curMonth - 1]);
                    if (datGetDaysSinceApr5() > 364)
                    {
                        datSetDaysSinceApr5(364);
                    }
                }
            }
            else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
            {
                datSetFlag(FLG_HERO_DIED, false);
                work->state = CLNDTASK_STATE_DEBUG_WAIT_OPEN;
            }

            month = CALENDAR_MONTH_APRIL;
            daysSinceApr5 = datGetDaysSinceApr5() + 4;
            totalDaysBeforeMonth = 0;
            for (;;)
            {
                if (daysSinceApr5 < gNumOfDaysInMonths[month - 1])
                {
                    break;
                }
                daysSinceApr5 -= gNumOfDaysInMonths[month - 1];
                totalDaysBeforeMonth += gNumOfDaysInMonths[month - 1];
                month++;
                if (month > CALENDAR_MONTH_MAX - 1)
                {
                    month = CALENDAR_MONTH_JANUARY;
                }
            }

            firstWeekday = (totalDaysBeforeMonth + 3) % CALENDAR_DAY_MAX;
            dayOfWeek = firstWeekday;
            pos.x = 2.0f;
            pos.y = 9.0f;
            pos.x = pos.x + 3.0f * (f32)dayOfWeek;
            for (i = 0; i < gNumOfDaysInMonths[month - 1]; i++)
            {
                H_Dbprt_FmtAt(pos, "%3d", i + 1);
                pos.x += 3.0f;
                dayOfWeek++;
                if (dayOfWeek > CALENDAR_DAY_MAX - 1)
                {
                    dayOfWeek -= CALENDAR_DAY_MAX;
                    pos.x -= 21.0f;
                    pos.y += 2.0f;
                }
            }

            pos.x = 2.0f;
            pos.y = 7.0f;
            H_Dbprt_FmtAt(pos, "%2d/%3d", month, daysSinceApr5 + 1, datGetTime());
            pos.x = 10.0f;
            pos.y = 7.0f;
            switch (datGetTime())
            {
                case CALENDAR_TIME_SOUCHOU:          H_Dbprt_FmtAt(pos, "(SOUCHOU)"); break;
                case CALENDAR_TIME_EARLY_MORNING: H_Dbprt_FmtAt(pos, "(ASA)"); break;
                case CALENDAR_TIME_MORNING:       H_Dbprt_FmtAt(pos, "(GOZEN)"); break;
                case CALENDAR_TIME_LUNCH:         H_Dbprt_FmtAt(pos, "(HIRUYASUMI)"); break;
                case CALENDAR_TIME_AFTERNOON:     H_Dbprt_FmtAt(pos, "(GOGO)"); break;
                case CALENDAR_TIME_AFTER_SCHOOL:  H_Dbprt_FmtAt(pos, "(HOUKAGO)"); break;
                case CALENDAR_TIME_EVENING:       H_Dbprt_FmtAt(pos, "(YORU)"); break;
                case CALENDAR_TIME_LATE_NIGHT:    H_Dbprt_FmtAt(pos, "(SINYA)"); break;
                case CALENDAR_TIME_DARK_HOUR:     H_Dbprt_FmtAt(pos, "(25)"); break;
            }

            pos.x = 24.0f;
            pos.y = 108.0f;
            weekday = firstWeekday;
            pos.x = pos.x + 12.0f * (3.0f * (f32)weekday);
            for (dayCount = 0; dayCount < daysSinceApr5; dayCount++)
            {
                pos.x += 36.0f;
                weekday++;
                if (weekday == CALENDAR_DAY_MAX)
                {
                    weekday = CALENDAR_DAY_SUNDAY;
                    pos.y += 24.0f;
                    pos.x -= 252.0f;
                }
            }
            H_Cursor_SetPos(work->debugCursor, pos);
            break;
        }

        case CLNDTASK_STATE_DEBUG_WAIT_OPEN:
            if (work->dayPartsTask == NULL)
            {
                work->dayPartsTask = clndCreateDayPartsDrawTask(clndTask);
            }
            if (!clndDayPartsIsIdle(work->dayPartsTask))
            {
                return KWLNTASK_CONTINUE;
            }
            work->state = CLNDTASK_STATE_START;
            break;

        case CLNDTASK_STATE_START:
            if (work->dayPartsTask == NULL)
            {
                work->dayPartsTask = clndCreateDayPartsDrawTask(clndTask);
            }
            if (!clndDayPartsIsIdle(work->dayPartsTask))
            {
                return KWLNTASK_CONTINUE;
            }
            if (datGetSkipToTarget() == 0)
            {
                clndDayPartsSetCurrent(work->dayPartsTask, true);
            }
            else
            {
                printf("####  next time skip\n");
            }
            if (work->debugCursorBg != NULL)
            {
                kwlnTaskDestroyWithHierarchy(work->debugCursorBg);
            }
            if (work->debugCursor != NULL)
            {
                kwlnTaskDestroyWithHierarchy(work->debugCursor);
            }
            work->debugCursorBg = NULL;
            work->debugCursor = NULL;
            work->state = CLNDTASK_STATE_BEGIN_DAY_05;
            break;

        case CLNDTASK_STATE_BEGIN_DAY:
            work->state = CLNDTASK_STATE_BEGIN_DAY_05;
            break;

        case CLNDTASK_STATE_BEGIN_DAY_05:
            work->state = CLNDTASK_STATE_BEGIN_DAY_06;
            break;

        case CLNDTASK_STATE_BEGIN_DAY_06:
            work->state = CLNDTASK_STATE_BEGIN_DAY_07;
            break;

        case CLNDTASK_STATE_BEGIN_DAY_07:
            work->state = CLNDTASK_STATE_BEGIN_DAY_08;
            break;

        case CLNDTASK_STATE_BEGIN_DAY_08:
            work->state = CLNDTASK_STATE_BEGIN_DAY_09;
            break;

        case CLNDTASK_STATE_BEGIN_DAY_09:
            work->state = CLNDTASK_STATE_BEGIN_DAY_10;
            break;

        case CLNDTASK_STATE_BEGIN_DAY_10:
            work->state = CLNDTASK_STATE_BEGIN_DAY_11;
            break;

        case CLNDTASK_STATE_BEGIN_DAY_11:
            work->state = CLNDTASK_STATE_BEGIN_DAY_12;
            break;

        case CLNDTASK_STATE_BEGIN_DAY_12:
            work->state = CLNDTASK_STATE_SELECT_TIME_ACTION;
            break;

        case CLNDTASK_STATE_SELECT_TIME_ACTION:
            actionTask = NULL;
            work->advanceTime = true;
            specialAction = false;
            datSetFlag(FLG_CLND_ACTION_RUNNING, true);
            switch (datGetTime())
            {
                case CALENDAR_TIME_SOUCHOU:          actionTask = clndSouchouSeq(clndTask); break;
                case CALENDAR_TIME_EARLY_MORNING: actionTask = clndAsaSeq(clndTask); break;
                case CALENDAR_TIME_MORNING:       actionTask = clndGozenSeq(clndTask); break;
                case CALENDAR_TIME_LUNCH:         actionTask = clndHiruyasumiSeq(clndTask); break;
                case CALENDAR_TIME_AFTERNOON:     actionTask = clndGogoSeq(clndTask); break;
                case CALENDAR_TIME_AFTER_SCHOOL:  actionTask = clndHoukagoSeq(clndTask); break;
                case CALENDAR_TIME_EVENING:       actionTask = clndYoruSeq(clndTask); break;
                case CALENDAR_TIME_LATE_NIGHT:    actionTask = clndSinyaSeq(clndTask); break;
                case CALENDAR_TIME_DARK_HOUR:     actionTask = clnd25Seq(clndTask, &specialAction); break;
            }
            if (specialAction != 0)
            {
                work->state = CLNDTASK_STATE_CONFIRM_DAY_CHANGE;
            }
            else if (actionTask != NULL)
            {
                work->actionTask = actionTask;
                work->state = CLNDTASK_STATE_WAIT_ACTION_START;
            }
            else
            {
                work->state = CLNDTASK_STATE_ADVANCE_TIME;
            }
            break;

        case CLNDTASK_STATE_WAIT_ACTION_START:
            if (adminiGetNowSeqId() == ADMINI_SEQ_FIELD2 || adminiGetNowSeqId() == ADMINI_SEQ_FIELD)
            {
                if (datGetTime() == CALENDAR_TIME_SOUCHOU)
                {
                    clndDayPartsSetCurrent(work->dayPartsTask, true);
                }
                else
                {
                    clndDayPartsStartTransition(work->dayPartsTask, true);
                }
                work->state = CLNDTASK_STATE_WAIT_ACTION_FINISH;
            }
            if (kwlnTaskGetState(work->actionTask) == KWLNTASK_STATE_DESTROY)
            {
                work->actionTask = NULL;
                work->state = CLNDTASK_STATE_ADVANCE_TIME;
            }
            break;

        case CLNDTASK_STATE_WAIT_ACTION_FINISH:
            if (kwlnTaskGetState(work->actionTask) == KWLNTASK_STATE_DESTROY)
            {
                work->actionTask = NULL;
                work->state = CLNDTASK_STATE_ADVANCE_TIME;
            }
            break;

        case CLNDTASK_STATE_CONFIRM_DAY_CHANGE:
            if (datGetTime() == CALENDAR_TIME_SOUCHOU)
            {
                clndDayPartsSetCurrent(work->dayPartsTask, true);
            }
            else
            {
                clndDayPartsStartTransition(work->dayPartsTask, true);
            }
            work->state = CLNDTASK_STATE_WAIT_SKIP_CONFIRM;
            break;

        case CLNDTASK_STATE_WAIT_SKIP_CONFIRM:
            break;

        case CLNDTASK_STATE_REQSKIP:
            if (adminiGetNowSeqId() == ADMINI_SEQ_NULL)
            {
                work->actionTask = NULL;
                work->state = CLNDTASK_STATE_ADVANCE_TIME;
            }
            break;

        case CLNDTASK_STATE_ADVANCE_TIME:
            if (!clndDayPartsIsIdle(work->dayPartsTask))
            {
                return KWLNTASK_CONTINUE;
            }
            if (work->advanceTime == 1)
            {
                if (datGetSkipToTarget() == 1)
                {
                    currentDay = datGetDaysSinceApr5();
                    if (datGetDaysSkipTarget() - currentDay >= 6)
                    {
                        datSetDaysSinceApr5(datGetDaysSkipTarget());
                        datSetTime(datGetTimeSkipTarget());
                        datSetSkipToTarget(false);
                        work->state = CLNDTASK_STATE_BEGIN_DAY;
                        return KWLNTASK_CONTINUE;
                    }
                    currentDay = datGetDaysSinceApr5();
                    if (currentDay == datGetDaysSkipTarget())
                    {
                        time = datGetTime();
                        if (time == datGetTimeSkipTarget())
                        {
                            datSetDaysSinceApr5(datGetDaysSkipTarget());
                            datSetTime(datGetTimeSkipTarget());
                            datSetSkipToTarget(false);
                            work->state = CLNDTASK_STATE_BEGIN_DAY;
                            return KWLNTASK_CONTINUE;
                        }
                    }
                }

                switch (datGetTime())
                {
                    case CALENDAR_TIME_EARLY_MORNING:
                        clndResetDailyGuards();
                        break;
                }
                if (datGetTime() != CALENDAR_TIME_DARK_HOUR)
                {
                    if (clndIsHolidayOrSundayAt(datGetDaysSinceApr5()) == 0 &&
                        (datGetDaysSinceApr5() + 7) % CALENDAR_DAY_MAX == CALENDAR_DAY_SATURDAY &&
                        datGetTime() == CALENDAR_TIME_MORNING)
                    {
                        datSetTime(CALENDAR_TIME_AFTER_SCHOOL);
                    }
                    else if (clndIsHolidayOrSundayAt(datGetDaysSinceApr5()) == 1 && datGetTime() == CALENDAR_TIME_EARLY_MORNING)
                    {
                        datSetTime(CALENDAR_TIME_AFTERNOON);
                    }
                    else if (clndIsHolidayOrSundayAt(datGetDaysSinceApr5()) == 1 && datGetTime() == CALENDAR_TIME_AFTERNOON)
                    {
                        datSetTime(CALENDAR_TIME_EVENING);
                    }
                    else
                    {
                        datSetTime(datGetTime() + 1);
                    }
                }
                else
                {
                    datSetTime(CALENDAR_TIME_SOUCHOU);
                    datSetDaysSinceApr5(datGetDaysSinceApr5() + 1);
                }

                if (datGetSkipToTarget() == 1)
                {
                    currentDay = datGetDaysSinceApr5();
                    if (currentDay == datGetDaysSkipTarget())
                    {
                        time = datGetTime();
                        if (time == datGetTimeSkipTarget())
                        {
                            datSetSkipToTarget(false);
                        }
                    }
                }
            }
            work->state = CLNDTASK_STATE_BEGIN_DAY;
            break;

        case CLNDTASK_STATE_CREATE_SKIP_MESSAGE:
            work->debugCursor = clndCreateSkipMessageTaskStub();
            work->state = CLNDTASK_STATE_WAIT_SKIP_MESSAGE;
            break;

        case CLNDTASK_STATE_WAIT_SKIP_MESSAGE:
            if (kwlnTaskGetState(work->debugCursor) == KWLNTASK_STATE_DESTROY)
            {
                work->debugCursor = NULL;
                work->state = CLNDTASK_STATE_AFTER_LOAD;
            }
            break;

        case CLNDTASK_STATE_AFTER_LOAD:
            if (gMcSaveLoaded != 0)
            {
                if (work->dayPartsTask == NULL)
                {
                    work->dayPartsTask = clndCreateDayPartsDrawTask(clndTask);
                }
                if (!clndDayPartsIsIdle(work->dayPartsTask))
                {
                    return KWLNTASK_CONTINUE;
                }
                clndDayPartsSetCurrent(work->dayPartsTask, true);
                clndEnterSavedLocation();
                work->state = CLNDTASK_STATE_CONFIRM_DAY_CHANGE;
                gMcSaveLoaded = 0;
                work->advanceTime = true;
                break;
            }
            work->state = CLNDTASK_STATE_START;
            break;

        case CLNDTASK_STATE_START_LOADED:
            if (work->dayPartsTask == NULL)
            {
                work->dayPartsTask = clndCreateDayPartsDrawTask(clndTask);
            }
            if (!clndDayPartsIsIdle(work->dayPartsTask))
            {
                return KWLNTASK_CONTINUE;
            }
            clndDayPartsSetCurrent(work->dayPartsTask, true);
            clndEnterSavedLocation();
            work->advanceTime = true;
            work->state = CLNDTASK_STATE_CONFIRM_DAY_CHANGE;
            break;

        case CLNDTASK_STATE_STOP_DELAY:
            work->stopDelay--;
            if (work->stopDelay == 0)
            {
                return KWLNTASK_STOP;
            }
            break;
    }

    return KWLNTASK_CONTINUE;
}

#pragma opt_loop_invariants reset
/* Ends the running time-slot action: destroys the action task and sends the calendar task on (Journey: to
 * CONFIRM_DAY_CHANGE unless it waits in WAIT_SKIP_CONFIRM; The Answer: writes CLND_AIGES_STATE_PARK, which in the Aiges
 * task steps to state 4).
 * Called whenever a script or the field root changes the scene. */
// Provisional name: which actions it aborts: it destroys the running time action task, but ran only at load / day change, never during a visible abort
// FUN_0017F8D0
void clndAbortAction(void)
{
    CalendarTaskWork* work;

    if (sClndTask == NULL)
    {
        return;
    }

    if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
    {
        work = sClndTask->workData;
        if (work->state != CLNDTASK_STATE_WAIT_SKIP_CONFIRM)
        {
            work->state = CLNDTASK_STATE_CONFIRM_DAY_CHANGE;
        }
        if (work->actionTask != NULL)
        {
            kwlnTaskDestroyWithHierarchy(work->actionTask);
            work->actionTask = NULL;
        }
    }
    else
    {
        work = sClndTask->workData;
        if (work->state != CLND_AIGES_STATE_IDLE_AFTER_LOAD)
        {
            work->state = CLND_AIGES_STATE_PARK;
        }
        if (work->actionTask != NULL)
        {
            kwlnTaskDestroyWithHierarchy(work->actionTask);
            work->actionTask = NULL;
        }
    }
}

// FUN_0017F990
u32 clndReqStop(void)
{
    CalendarTaskWork* work;

    if (sClndTask == NULL)
    {
        return true;
    }

    if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
    {
        work = sClndTask->workData;
        work->stopDelay = 0x3c;
        work->state = CLNDTASK_STATE_STOP_DELAY;
    }
    else
    {
        work = sClndTask->workData;
        work->debugCursorBg = (KwlnTask*)(uintptr_t)0x3c;
        work->state = CLND_AIGES_STATE_STOP_DELAY;
    }

    return true;
}
// FUN_0017fa10
void clndReqSkip()
{
    if (sClndTask != NULL)
    {
        if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
        {
            ((CalendarTaskWork*)sClndTask->workData)->state = CLNDTASK_STATE_REQSKIP;
            adminiChangeSeq(ADMINI_SEQ_NULL, NULL, 0, false);
        }
        else
        {
            ((CalendarTaskWork*)sClndTask->workData)->state = CLNDTASK_STATE_BEGIN_DAY_05;
            adminiChangeSeq(ADMINI_SEQ_NULL, NULL, 0, false);
        }
    }
}

// FUN_0017faa0
void clndDestroyTask(KwlnTask* clndTask)
{
    RwFree(clndTask->workData);
    sClndTask = NULL;
}

// FUN_0017FAD0
KwlnTask* clndCreateNewGameTask(void)
{
    KwlnTask* task;
    CalendarTaskWork* work;

    work = RwCalloc(1, sizeof(CalendarTaskWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "CalenderDraw",
                                          clndUpdateTask, clndDestroyTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    sClndTask = task;
    work->state = CLNDTASK_STATE_START;
    H_SfdPlay_CreateTaskIdle(task);
    return task;
}
/* On successful creation the 'CalenderDraw' task (priority 0x106f) first gets CLNDTASK_STATE_START_LOADED.
 * On day 2 (4/7, daysSinceApr5 == 2), CLNDTASK_STATE_START overrides it. */
// FUN_0017fb90
KwlnTask* clndCreateTask(void)
{
    KwlnTask* clndTask;
    CalendarTaskWork* work;

    work = RwCalloc(1, sizeof(CalendarTaskWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    clndTask = kwlnTaskCreateWithAutoPriority(NULL,
                                              KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11,
                                              "CalenderDraw",
                                              clndUpdateTask,
                                              clndDestroyTask,
                                              work);
    if (clndTask == NULL)
    {
        return NULL;
    }

    sClndTask = clndTask;

    work->state = CLNDTASK_STATE_START_LOADED;
    H_SfdPlay_CreateTaskIdle(clndTask);
    if (datGetDaysSinceApr5() == 2)
    {
        work->state = CLNDTASK_STATE_START;
    }

    return clndTask;
}

/* W212: first divergence is the prologue (ours 0x50-byte frame, retail 0x60).
 * Delaying the event pointer and retaining startTime across its call reconciled
 * the frame but regressed nd298 -> nd329 (512/560), so the probe was reverted. */
// FUN_0017FC70
KwlnTask* clndSinyaSeq(KwlnTask* clndTask)
{
    s32 eventIndex;
    KwlnTask* task = clndTask;
    KwlnTask* actionTask = NULL;

    if (datGetSkipToTarget() == 0)
    {
        if (datGetFlag(FLG_CLND_SKIP_LATE_NIGHT_SEQ) != 1)
        {
            eventIndex = clndFindAndExecSiteibiEvents();
            if (eventIndex != -1)
            {
                return clndExecSiteibiEvent(task, eventIndex);
            }
            else
            {
                printf("!!!!!!!!sinya seq\n");
                {
                    u8 time = datGetTime() & 0xff;
                    actionTask = comuTimerCreateProcessTask(task, time);
                }
            }
        }
    }

    return actionTask;
}

/* measured: datScrCmd_RESET_PARTY_ITEM_SLOTS 13 -> 0 edit instructions with opt_loop_invariants on and opt_propagation off: the default-item rows are read straight off
 * gPcDefaultItemSlots[pcId - 2][index], so the row base is hoisted as table + pcId * 0x30 and the `- 2` bias folds into the load displacement (lh -0x60). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
// FUN_0017FD30
u32 datScrCmd_RESET_PARTY_ITEM_SLOTS(void)
{
    s32 pcId;
    s32 index;
    DatPcEquipPair* destination;
    s16 value;

    for (pcId = 2; pcId < PC_MAX; pcId++)
    {
        for (index = 0; index < 0xc; index++)
        {
            value = gPcDefaultItemSlots[pcId - 2][index].id;
            destination = datGetItemSlotPtr(pcId, index);
            destination->id = value;
            value = gPcDefaultItemSlots[pcId - 2][index].value;
            destination = datGetItemSlotPtr(pcId, index);
            destination->value = value;
        }
    }

    return true;
}
#pragma pop

/* measured: clndStartDay 13 -> 0 edit instructions with opt_loop_invariants on and opt_propagation off (the default-item rows are read straight off
 * gPcDefaultItemSlots[month - 2][day]: the row base is hoisted and the `- 2` bias folds into the load displacement, as in datScrCmd_RESET_PARTY_ITEM_SLOTS). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* Start of the early-morning pass: clears the daily flag block 0xbd0..0xbff and flags FLG_CLND_SKIP_EVENING_SEQ / FLG_CLND_SKIP_LATE_NIGHT_SEQ / 0xa04, resets
 * the party's default item slots, applies today's rows of the flagChanges table (set / clear a flag) and returns the
 * 'everyday script' task. */
// FUN_0017FE10
KwlnTask* clndStartDay(KwlnTask* clndTask)
{
    CalendarFlagTable* table;
    CalendarFlagRecord* record;
    s32 i;
    s32 day;
    s32 month;
    s32 recordVal;
    u16 flag;
    u32 index;
    s16 value;
    DatPcEquipPair* destination;

    for (i = 0xbd0; i < 0xc00; i++)
    {
        datSetFlag(i, false);
    }
    datSetFlag(FLG_CLND_SKIP_EVENING_SEQ, false);
    datSetFlag(FLG_CLND_SKIP_LATE_NIGHT_SEQ, false);
    datSetFlag(FLG_DORM_SLEEP_SELECTED, false);
    table = Comu_GetFlagChangeTable();
    for (month = 2; month < 0xb; month++)
    {
        for (day = 0; day < 0xc; day++)
        {
            value = gPcDefaultItemSlots[month - 2][day].id;
            destination = datGetItemSlotPtr(month, day);
            destination->id = value;
            value = gPcDefaultItemSlots[month - 2][day].value;
            destination = datGetItemSlotPtr(month, day);
            destination->value = value;
        }
    }
    for (index = 0; index < table->total; index++)
    {
        month = clndGetMonthFromDaysSinceApr5(datGetDaysSinceApr5());
        recordVal = table->records[index].month;
        if (recordVal != month)
        {
            continue;
        }
        day = clndGetDayOfMonthFromDaysSinceApr5(datGetDaysSinceApr5());
        record = table->records + index;
        recordVal = record->day;
        if (recordVal != day)
        {
            continue;
        }
        flag = record->setFlag;
        if (flag != 0)
        {
            datSetFlag(flag, true);
        }
        record = table->records + index;
        flag = record->clearFlag;
        if (flag != 0)
        {
            datSetFlag(flag, false);
        }
    }
    return K_Fldrc_CreateEverydayScriptTask(clndTask);
}
#pragma pop

/* W212: first divergence is the prologue (ours 0x60-byte frame, retail 0x40).
 * Recomputing dates in-loop measured nd202 -> nd296 (424/496), and additionally
 * recomputing the record measured nd342 (480/496); both honest probes were reverted. */
/* With the date fields staged, measured nd 1 -> 0 at the same 492 bytes:
 * retail reloads the record base before scaling the index. */
#pragma push
#pragma opt_loop_invariants on
/* Applies the calendar's scheduled condition changes of today: for every physicalConditions row dated today it
 * datSetPhysicalCondition(pcId, condition) and, for the hero, resets the condition-help flags and raises the
 * scheduled sick / tired / great one. */
// FUN_00180030
void clndApplyScheduledConditions(void)
{
    CalendarDateTable* table;
    u32 i;
    s32 currentDate;
    s32 eventMonth;
    s32 eventDay;

    table = Comu_GetPhysicalConditionTable();
    for (i = 0; i < table->total; i++)
    {
        currentDate = clndGetMonthFromDaysSinceApr5(datGetDaysSinceApr5());
        eventMonth = ((CalendarDateRecord*)table->records)[i].month;
        if (eventMonth != currentDate)
        {
            continue;
        }
        currentDate = clndGetDayOfMonthFromDaysSinceApr5(datGetDaysSinceApr5());
        eventDay = ((CalendarDateRecord*)table->records)[i].day;
        if (eventDay != currentDate)
        {
            continue;
        }
        if (((CalendarDateRecord*)table->records)[i].pcId == 1)
        {
            datSetFlag(FLG_COND_HELP_SICK_TO_GOOD, false);
            datSetFlag(FLG_COND_HELP_STAY_SICK, false);
            datSetFlag(FLG_COND_HELP_TIRED_TO_SICK, false);
            datSetFlag(FLG_COND_HELP_SCHEDULED_SICK, false);
            datSetFlag(FLG_COND_HELP_SCHEDULED_TIRED, false);
            datSetFlag(FLG_COND_HELP_TIRED_TO_GOOD, false);
            datSetFlag(FLG_HERO_FORCE_GREAT, false);
            datSetFlag(FLG_COND_HELP_GOOD_TO_GREAT, false);
            datSetFlag(FLG_COND_HELP_GREAT_TO_GOOD, false);
            if (((CalendarDateRecord*)table->records)[i].condition == PHYSICAL_CONDITION_SICK)
            {
                datSetFlag(FLG_COND_HELP_SCHEDULED_SICK, true);
            }
            if (((CalendarDateRecord*)table->records)[i].condition == PHYSICAL_CONDITION_TIRED)
            {
                datSetFlag(FLG_COND_HELP_SCHEDULED_TIRED, true);
            }
            if (((CalendarDateRecord*)table->records)[i].condition == PHYSICAL_CONDITION_GREAT)
            {
                datSetFlag(FLG_COND_HELP_GOOD_TO_GREAT, true);
            }
        }
        {
            CalendarDateRecord* records = (CalendarDateRecord*)table->records;
            datSetPhysicalCondition(records[i].pcId, records[i].condition);
        }
    }
}
#pragma pop

/* True when the siteibi event table has an entry for this party member on today's date. */
static inline s32 clndPcHasEventToday(s16 pcId)
{
    CalendarDateTable* table;
    u32 i;
    s32 currentDate;
    s32 eventMonth;
    s32 eventDay;

    table = Comu_GetPhysicalConditionTable();
    for (i = 0; i < table->total; i++)
    {
        currentDate = clndGetMonthFromDaysSinceApr5(datGetDaysSinceApr5());
        eventMonth = ((CalendarDateRecord*)table->records)[i].month;
        if (eventMonth != currentDate)
        {
            continue;
        }
        currentDate = clndGetDayOfMonthFromDaysSinceApr5(datGetDaysSinceApr5());
        eventDay = ((CalendarDateRecord*)table->records)[i].day;
        if (eventDay != currentDate)
        {
            continue;
        }
        if (pcId == ((CalendarDateRecord*)table->records)[i].pcId)
        {
            return 1;
        }
    }
    return 0;
}

void clndUpdatePartyConditions(void);
#pragma push
#pragma opt_loop_invariants on
// FUN_00180220
void clndUpdatePartyConditions(void)
{
    // pcId + 0x19 / + 0xf are formed per call (datGetAuxData/datSetAuxData take s32, so b210 does not CSE them);
    // the random remainder is evaluated before the aux read, as its own statement.
    s32 pcId;
    u16 condition;
    u16 previousCondition;
    s32 tired;
    s32 recovery;
    u32 roll;

    for (pcId = 1; pcId < PC_MAX; pcId++)
    {
        if (clndPcHasEventToday(pcId) == 0)
        {
            condition = datGetPhysicalCondition(pcId);
            previousCondition = condition;
            datSetAuxData(pcId + 0x19, datGetAuxData(pcId + 0x19));
            switch (condition)
            {
            case PHYSICAL_CONDITION_NORMAL:
                break;
            case PHYSICAL_CONDITION_SICK:
                tired = datGetAuxData(pcId + 0x19);
                if (tired < 0)
                {
                    tired = 0;
                }
                datSetAuxData(pcId + 0x19, tired);
                roll = RpRandom() % 40;
                recovery = datGetAuxData(pcId + 0xf) - (roll + 0x14);
                if (pcId == PC_HERO)
                {
                    if (datGetFlag(FLG_HERO_SICK_RECOVERY_30) != 0)
                    {
                        recovery -= 0x1e;
                    }
                    else if (datGetFlag(FLG_HERO_SICK_RECOVERY_60) != 0)
                    {
                        recovery -= 0x3c;
                    }
                }
                else
                {
                    if (datGetFlag(FLG_SICK_RECOVERY_30_BASE - pcId) != 0)
                    {
                        recovery -= 0x1e;
                    }
                    if (datGetFlag(FLG_SICK_RECOVERY_60_BASE - pcId) != 0)
                    {
                        recovery -= 0x3c;
                    }
                }
                if (recovery <= 0)
                {
                    recovery = 0;
                }
                datSetAuxData(pcId + 0xf, recovery);
                if (recovery == 0)
                {
                    condition = PHYSICAL_CONDITION_NORMAL;
                }
                if (pcId == PC_HERO && datGetFlag(FLG_HERO_CURED) != 0)
                {
                    condition = PHYSICAL_CONDITION_NORMAL;
                }
                break;
            case PHYSICAL_CONDITION_TIRED:
                tired = datGetAuxData(pcId + 0x19);
                if (tired < 0)
                {
                    tired = 0;
                }
                datSetAuxData(pcId + 0x19, tired);
                if (pcId != PC_AIGIS)
                {
                    if (RpRandom() % 100 < 0x15)
                    {
                        condition = PHYSICAL_CONDITION_SICK;
                    }
                    else
                    {
                        roll = RpRandom() % 20;
                        recovery = datGetAuxData(pcId + 0xf) - (roll + 0x19);
                        if (recovery < 0)
                        {
                            recovery = 0;
                        }
                        datSetAuxData(pcId + 0xf, recovery);
                        if (recovery == 0)
                        {
                            condition = PHYSICAL_CONDITION_NORMAL;
                        }
                    }
                }
                else
                {
                    roll = RpRandom() % 20;
                    recovery = datGetAuxData(pcId + 0xf) - (roll + 0x19);
                    if (recovery < 0)
                    {
                        recovery = 0;
                    }
                    datSetAuxData(pcId + 0xf, recovery);
                    if (recovery == 0)
                    {
                        condition = PHYSICAL_CONDITION_NORMAL;
                    }
                }
                if (pcId == PC_HERO && datGetFlag(FLG_HERO_CURED) != 0)
                {
                    condition = PHYSICAL_CONDITION_NORMAL;
                }
                break;
            case PHYSICAL_CONDITION_GREAT:
                recovery = datGetAuxData(pcId + 0xf) - 1;
                if (recovery < 0)
                {
                    recovery = 0;
                }
                datSetAuxData(pcId + 0xf, recovery);
                if (recovery == 0)
                {
                    condition = PHYSICAL_CONDITION_NORMAL;
                }
                break;
            }
            if (pcId != PC_AIGIS && datGetAuxData(pcId + 0x19) >= 100)
            {
                condition = PHYSICAL_CONDITION_GREAT;
            }
            datSetPhysicalCondition(pcId, condition);
            if (pcId == PC_HERO)
            {
                datSetFlag(FLG_COND_HELP_SICK_TO_GOOD, 0);
                datSetFlag(FLG_COND_HELP_STAY_SICK, 0);
                datSetFlag(FLG_COND_HELP_TIRED_TO_SICK, 0);
                datSetFlag(FLG_COND_HELP_SCHEDULED_SICK, 0);
                datSetFlag(FLG_COND_HELP_SCHEDULED_TIRED, 0);
                datSetFlag(FLG_COND_HELP_TIRED_TO_GOOD, 0);
                datSetFlag(FLG_COND_HELP_GOOD_TO_GREAT, 0);
                datSetFlag(FLG_COND_HELP_GREAT_TO_GOOD, 0);
                datSetFlag(FLG_COND_HELP_SICK_CURED, 0);
                datSetFlag(FLG_COND_HELP_TIRED_CURED, 0);
                datSetFlag(FLG_COND_HELP_SICK_RECOVERY_BONUS, 0);
                if (datGetFlag(FLG_HERO_FORCE_GREAT) == 1)
                {
                    datSetPhysicalCondition(PC_HERO, PHYSICAL_CONDITION_GREAT);
                }
                else
                {
                    switch (condition)
                    {
                    case PHYSICAL_CONDITION_NORMAL:
                        switch (previousCondition)
                        {
                        case PHYSICAL_CONDITION_SICK:
                            if (datGetFlag(FLG_HERO_SICK_RECOVERY_30) != 0 || datGetFlag(FLG_HERO_SICK_RECOVERY_60) != 0)
                            {
                                datSetFlag(FLG_COND_HELP_SICK_RECOVERY_BONUS, 1);
                            }
                            else if (datGetFlag(FLG_HERO_CURED) != 0)
                            {
                                datSetFlag(FLG_COND_HELP_SICK_CURED, 1);
                            }
                            else
                            {
                                datSetFlag(FLG_COND_HELP_SICK_TO_GOOD, 1);
                            }
                            break;
                        case PHYSICAL_CONDITION_TIRED:
                            if (datGetFlag(FLG_HERO_CURED) != 0)
                            {
                                datSetFlag(FLG_COND_HELP_TIRED_CURED, 1);
                            }
                            else
                            {
                                datSetFlag(FLG_COND_HELP_TIRED_TO_GOOD, 1);
                            }
                            break;
                        case PHYSICAL_CONDITION_GREAT:
                            datSetFlag(FLG_COND_HELP_GREAT_TO_GOOD, 1);
                            break;
                        }
                        break;
                    case PHYSICAL_CONDITION_SICK:
                        switch (previousCondition)
                        {
                        case PHYSICAL_CONDITION_SICK:
                            datSetFlag(FLG_COND_HELP_STAY_SICK, 1);
                            break;
                        case PHYSICAL_CONDITION_TIRED:
                            datSetFlag(FLG_COND_HELP_TIRED_TO_SICK, 1);
                            break;
                        }
                        break;
                    case PHYSICAL_CONDITION_TIRED:
                        switch (previousCondition)
                        {
                        case PHYSICAL_CONDITION_TIRED:
                            datSetFlag(FLG_COND_HELP_STAY_TIRED, 1);
                            break;
                        }
                        break;
                    case PHYSICAL_CONDITION_GREAT:
                        switch (previousCondition)
                        {
                        case PHYSICAL_CONDITION_NORMAL:
                            datSetFlag(FLG_COND_HELP_GOOD_TO_GREAT, 1);
                            break;
                        }
                        break;
                    }
                }
            }
            if (pcId == PC_HERO)
            {
                datSetFlag(FLG_HERO_SICK_RECOVERY_30, 0);
                datSetFlag(FLG_HERO_SICK_RECOVERY_60, 0);
                datSetFlag(FLG_HERO_CURED, 0);
            }
            else
            {
                datSetFlag(FLG_SICK_RECOVERY_30_BASE - pcId, 0);
                datSetFlag(FLG_SICK_RECOVERY_60_BASE - pcId, 0);
            }
        }
    }
    datSetFlag(FLG_CLND_CONDITION_UPDATED, 1);
    for (pcId = 1; pcId < PC_MAX; pcId++)
    {
        datSetHp(pcId, datGetMaxHp(pcId));
        datSetSp(pcId, datGetMaxSp(pcId));
        datClearBadStatus(pcId, UNIT_BADSTATUS_DEAD);
    }
}
#pragma pop

/* Sequence of time slot 0 (retail debug label '(SOUCHOU)'): clears the FLG_TIME_IS_* flags, runs a due Siteibi event
 * or, when no skip is active, records today as the skip target once and starts script event 0x320 when flag 0xbdf is
 * set. */
// FUN_00180A20
KwlnTask* clndSouchouSeq(KwlnTask* clndTask)
{
    s32 eventIndex;
    KwlnTask* task;
    CalendarTaskWork* work;

    task = clndTask;
    work = task->workData;

    datSetFlag(FLG_TIME_IS_EARLY_MORN, false);
    datSetFlag(FLG_TIME_IS_MORNING, false);
    datSetFlag(FLG_TIME_IS_LUNCH, false);
    datSetFlag(FLG_TIME_IS_AFTERNOON, false);
    datSetFlag(FLG_TIME_IS_AFTER_SCHOOL, false);
    datSetFlag(FLG_TIME_IS_EVENING, false);
    datSetFlag(FLG_TIME_IS_LATE_NIGHT, false);
    datSetFlag(FLG_TIME_IS_DARK_HOUR, false);

    if (datGetSkipToTarget() == 0)
    {
        eventIndex = clndFindAndExecSiteibiEvents();
        if (eventIndex != -1)
        {
            return clndExecSiteibiEvent(task, eventIndex);
        }
        if (datGetFlag(FLG_CLND_SKIP_SOUCHOU_ACTION) == 1)
        {
            return NULL;
        }
        if (datGetSkipToTarget() == 0)
        {
            if (datGetFlag(FLG_CLND_SKIP_TARGET_SET) == 0)
            {
                datSetFlag(FLG_CLND_SKIP_TARGET_SET, true);
                datSetDaysSkipTarget(datGetDaysSinceApr5());
                datSetTimeSkipTarget(datGetTime());
                datSetSkipToTarget(true);
                if (datGetFlag(FLG_MORNING_SKIP_DAYPART_GATE) == 1)
                {
                    if ((datGetTime() & 0xff) == 0)
                    {
                        clndDayPartsSetCurrent(work->dayPartsTask, true);
                    }
                    else
                    {
                        clndDayPartsStartTransition(work->dayPartsTask, true);
                    }
                    return K_Field_CreateRootTask(task, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x320, 1, 0, 0);
                }
            }
        }
    }

    return NULL;
}

/* Sequence of the early-morning slot: sets FLG_TIME_IS_EARLY_MORN, on the first pass rolls the party fatigue and
 * starts the day (clndStartDay); on the second pass runs the condition update and the scheduled conditions once, then
 * a Siteibi event or the comu timer process for the slot. */
// FUN_00180C40
KwlnTask* clndAsaSeq(KwlnTask* clndTask)
{
    CalendarTaskWork* work;
    KwlnTask* everydayTask;
    s32 eventIndex;

    work = clndTask->workData;
    printf("!!!!!!!asa seq\n");
    datSetFlag(FLG_TIME_IS_EARLY_MORN, true);
    datSetFlag(FLG_TIME_IS_MORNING, false);
    datSetFlag(FLG_TIME_IS_LUNCH, false);
    datSetFlag(FLG_TIME_IS_AFTERNOON, false);
    datSetFlag(FLG_TIME_IS_AFTER_SCHOOL, false);
    datSetFlag(FLG_TIME_IS_EVENING, false);
    datSetFlag(FLG_TIME_IS_LATE_NIGHT, false);
    datSetFlag(FLG_TIME_IS_DARK_HOUR, false);
    if (datGetFlag(FLG_CLND_MORNING_ROLL_DONE) == 0)
    {
        datSetFlag(FLG_CLND_MORNING_ROLL_DONE, true);
        datSetFlag(FLG_FATIGUE_DOUBLE, false);
        btlRollPartyFatigue();
        brfUpdateFriendEquip();
        everydayTask = clndStartDay(clndTask);
        work->advanceTime = false;
        return everydayTask;
    }
    else
    {
        if (datGetFlag(FLG_CLND_CONDITION_UPDATE_DONE) == 0)
        {
            datSetFlag(FLG_CLND_CONDITION_UPDATE_DONE, true);
            clndUpdatePartyConditions();
            K_Misc_UpdateDayTypeFlags();
        }
        if (datGetFlag(FLG_CLND_SCHEDULED_CONDITION_DONE) == 0)
        {
            datSetFlag(FLG_CLND_SCHEDULED_CONDITION_DONE, true);
            clndApplyScheduledConditions();
        }
        if (datGetSkipToTarget() == 0)
        {
            eventIndex = clndFindAndExecSiteibiEvents();
            if (eventIndex != -1)
            {
                return clndExecSiteibiEvent(clndTask, eventIndex);
            }
            if (clndIsHolidayOrSundayAt(datGetDaysSinceApr5()) == 0)
            {
                u8 time = datGetTime() & 0xff;
                return comuTimerCreateProcessTask(clndTask, time);
            }
            return comuTimerCreateProcessTask(clndTask, datGetTime() & 0xff);
        }
        return NULL;
    }
}

// FUN_00180E60
void clndResetDailyGuards(void)
{
    datSetFlag(FLG_CLND_MORNING_ROLL_DONE, false);
    datSetFlag(FLG_CLND_SKIP_TARGET_SET, false);
    datSetFlag(0x1404, false);
    datSetFlag(FLG_CLND_SCHEDULED_CONDITION_DONE, false);
    datSetFlag(FLG_CLND_CONDITION_UPDATE_DONE, false);
    datSetFlag(FLG_CLND_SKIP_SOUCHOU_ACTION, false);
}

/* Sequence of the morning slot: sets FLG_TIME_IS_MORNING and, when no skip target is active, runs a due Siteibi event
 * or creates the comu timer process task for the slot. */
// FUN_00180EE0
KwlnTask* clndGozenSeq(KwlnTask* clndTask)
{
    s32 eventIndex;
    KwlnTask* task = clndTask;
    KwlnTask* actionTask = NULL;

    printf("!!!!!!!gozen seq\n");
    datSetFlag(FLG_TIME_IS_EARLY_MORN, false);
    datSetFlag(FLG_TIME_IS_MORNING, true);
    datSetFlag(FLG_TIME_IS_LUNCH, false);
    datSetFlag(FLG_TIME_IS_AFTERNOON, false);
    datSetFlag(FLG_TIME_IS_AFTER_SCHOOL, false);
    datSetFlag(FLG_TIME_IS_EVENING, false);
    datSetFlag(FLG_TIME_IS_LATE_NIGHT, false);
    datSetFlag(FLG_TIME_IS_DARK_HOUR, false);

    if (datGetSkipToTarget() == 0)
    {
        eventIndex = clndFindAndExecSiteibiEvents();
        if (eventIndex != -1)
        {
            return clndExecSiteibiEvent(task, eventIndex);
        }
        clndIsHolidayOrSundayAt(datGetDaysSinceApr5());
        actionTask = comuTimerCreateProcessTask(task, datGetTime() & 0xff);
    }
    return actionTask;
}

/* Sequence of the lunch slot: sets FLG_TIME_IS_LUNCH; runs a due Siteibi event or, except on a Saturday (holiday or
 * not), the comu timer process task. */
// FUN_00181010
KwlnTask* clndHiruyasumiSeq(KwlnTask* clndTask)
{
    s32 eventIndex;
    KwlnTask* result;

    result = NULL;
    datSetFlag(FLG_TIME_IS_EARLY_MORN, false);
    datSetFlag(FLG_TIME_IS_MORNING, false);
    datSetFlag(FLG_TIME_IS_LUNCH, true);
    datSetFlag(FLG_TIME_IS_AFTERNOON, false);
    datSetFlag(FLG_TIME_IS_AFTER_SCHOOL, false);
    datSetFlag(FLG_TIME_IS_EVENING, false);
    datSetFlag(FLG_TIME_IS_LATE_NIGHT, false);
    datSetFlag(FLG_TIME_IS_DARK_HOUR, false);
    if (datGetSkipToTarget() == 0)
    {
        printf("!!!!!!!hiruyasumi seq\n");
        eventIndex = clndFindAndExecSiteibiEvents();
        if (eventIndex != -1)
        {
            return clndExecSiteibiEvent(clndTask, eventIndex);
        }
        if ((datGetDaysSinceApr5() + 7) % 7 == 6)
        {
            return NULL;
        }
        result = comuTimerCreateProcessTask(clndTask, datGetTime() & 0xff);
    }
    return result;
}

/* Sequence of the afternoon slot: sets FLG_TIME_IS_AFTERNOON; runs a due Siteibi event, then the comu timer process
 * (on a Saturday school day the slot is skipped). */
// FUN_00181170
KwlnTask* clndGogoSeq(KwlnTask* clndTask)
{
    KwlnTask* result;
    s32 eventIndex;

    result = NULL;
    datSetFlag(FLG_TIME_IS_EARLY_MORN, false);
    datSetFlag(FLG_TIME_IS_MORNING, false);
    datSetFlag(FLG_TIME_IS_LUNCH, false);
    datSetFlag(FLG_TIME_IS_AFTERNOON, true);
    datSetFlag(FLG_TIME_IS_AFTER_SCHOOL, false);
    datSetFlag(FLG_TIME_IS_EVENING, false);
    datSetFlag(FLG_TIME_IS_LATE_NIGHT, false);
    datSetFlag(FLG_TIME_IS_DARK_HOUR, false);
    if (datGetSkipToTarget() == 0)
    {
        printf("!!!!!!!gogo seq\n");
        eventIndex = clndFindAndExecSiteibiEvents();
        if (eventIndex != -1)
        {
            return clndExecSiteibiEvent(clndTask, eventIndex);
        }
        if (clndIsHolidayOrSundayAt(datGetDaysSinceApr5()) != 0)
        {
            result = comuTimerCreateProcessTask(clndTask, datGetTime() & 0xff);
        }
        else
        {
            if ((datGetDaysSinceApr5() + 7) % 7 == 6)
            {
                return NULL;
            }
            result = comuTimerCreateProcessTask(clndTask, datGetTime() & 0xff);
        }
    }
    return result;
}

/* Sequence of the After School slot: sets FLG_TIME_IS_AFTER_SCHOOL and, when no skip target is active, runs a due
 * Siteibi event or the comu timer process task. */
// FUN_00181310
KwlnTask* clndHoukagoSeq(KwlnTask* clndTask)
{
    s32 eventIndex;
    KwlnTask* task = clndTask;
    KwlnTask* actionTask = NULL;

    datSetFlag(FLG_TIME_IS_EARLY_MORN, false);
    datSetFlag(FLG_TIME_IS_MORNING, false);
    datSetFlag(FLG_TIME_IS_LUNCH, false);
    datSetFlag(FLG_TIME_IS_AFTERNOON, false);
    datSetFlag(FLG_TIME_IS_AFTER_SCHOOL, true);
    datSetFlag(FLG_TIME_IS_EVENING, false);
    datSetFlag(FLG_TIME_IS_LATE_NIGHT, false);
    datSetFlag(FLG_TIME_IS_DARK_HOUR, false);

    if (datGetSkipToTarget() == 0)
    {
        printf("!!!!!!!houkago seq\n");
        eventIndex = clndFindAndExecSiteibiEvents();
        if (eventIndex != -1)
        {
            return clndExecSiteibiEvent(task, eventIndex);
        }
        actionTask = comuTimerCreateProcessTask(task, datGetTime() & 0xff);
    }
    return actionTask;
}

/* Sequence of the evening slot: sets FLG_TIME_IS_EVENING; unless FLG_CLND_SKIP_EVENING_SEQ is set runs a due Siteibi event or the
 * comu timer process task, then clears the flag. */
// FUN_00181430
KwlnTask* clndYoruSeq(KwlnTask* clndTask)
{
    KwlnTask* result;
    s32 eventIndex;

    result = NULL;
    datSetFlag(FLG_TIME_IS_EARLY_MORN, false);
    datSetFlag(FLG_TIME_IS_MORNING, false);
    datSetFlag(FLG_TIME_IS_LUNCH, false);
    datSetFlag(FLG_TIME_IS_AFTERNOON, false);
    datSetFlag(FLG_TIME_IS_AFTER_SCHOOL, false);
    datSetFlag(FLG_TIME_IS_EVENING, true);
    datSetFlag(FLG_TIME_IS_LATE_NIGHT, false);
    datSetFlag(FLG_TIME_IS_DARK_HOUR, false);
    printf("!!!!!!!yoru seq\n");
    if (datGetSkipToTarget() == 0)
    {
        if (datGetFlag(FLG_CLND_SKIP_EVENING_SEQ) != 1)
        {
            eventIndex = clndFindAndExecSiteibiEvents();
            if (eventIndex != -1)
            {
                return clndExecSiteibiEvent(clndTask, eventIndex);
            }
            result = comuTimerCreateProcessTask(clndTask, datGetTime() & 0xff);
        }
        datSetFlag(FLG_CLND_SKIP_EVENING_SEQ, false);
    }
    return result;
}

/* Sequence of time slot 8, the Dark Hour: when FLG_PENDING_DUNGEON is set starts the Tartarus sequence and reports a
 * special action, otherwise (FLG_CLND_DARK_HOUR_SEQ_ENABLED) a Siteibi event or the comu timer process task. */
// FUN_00181580
KwlnTask* clnd25Seq(KwlnTask* clndTask, u32* specialAction)
{
    u32 sequenceData[2];
    s32 eventIndex;
    KwlnTask* result;

    result = NULL;
    datSetFlag(FLG_TIME_IS_EARLY_MORN, false);
    datSetFlag(FLG_TIME_IS_MORNING, false);
    datSetFlag(FLG_TIME_IS_LUNCH, false);
    datSetFlag(FLG_TIME_IS_AFTERNOON, false);
    datSetFlag(FLG_TIME_IS_AFTER_SCHOOL, false);
    datSetFlag(FLG_TIME_IS_EVENING, false);
    datSetFlag(FLG_TIME_IS_LATE_NIGHT, false);
    datSetFlag(FLG_TIME_IS_DARK_HOUR, true);
    if (datGetSkipToTarget() == 0)
    {
        if (datGetFlag(FLG_PENDING_DUNGEON) == 1)
        {
            sequenceData[0] = 1;
            sequenceData[1] = 0;
            adminiChangeSeq(ADMINI_SEQ_DUNGEON, sequenceData, 8, false);
            *specialAction = true;
            datSetFlag(FLG_PENDING_DUNGEON, false);
            return NULL;
        }
        if (datGetFlag(FLG_CLND_DARK_HOUR_SEQ_ENABLED) == 1)
        {
            datSetFlag(FLG_CLND_DARK_HOUR_SEQ_ENABLED, false);
            eventIndex = clndFindAndExecSiteibiEvents();
            if (eventIndex != -1)
            {
                return clndExecSiteibiEvent(clndTask, eventIndex);
            }
            else
            {
                result = comuTimerCreateProcessTask(clndTask, datGetTime() & 0xff);
            }
        }
    }
    return result;
}
/* measured: clndFindAndExecSiteibiEvents nd 175 -> 0 with scoped opt_loop_invariants (index and base hoisted as in retail), enabled declared before i
 * (saved registers $s3/$s4) and the month test read through the event pointer (operand order of the bne). */
#pragma push
#pragma opt_loop_invariants on
/* Scans the Siteibi event table for the first row whose start date and time are now, whose four required flags hold
 * and whose social link (if any) has the required rank; sets its activation flag and returns its index, or -1. */
// FUN_00181720
s32 clndFindAndExecSiteibiEvents()
{
    SiteibiEventTable* eventTable;
    SiteibiEvent* event;
    u32 enabled;
    u32 i;
    s32 month;
    s32 day;

    eventTable = Comu_GetSiteibiEvtTable();
    for (i = 0; i < eventTable->total; i++)
    {
        month = clndGetMonthFromDaysSinceApr5(datGetDaysSinceApr5());
        event = &eventTable->events[i];
        if (event->startMonth != month)
            continue;
        day = clndGetDayOfMonthFromDaysSinceApr5(datGetDaysSinceApr5());
        event = &eventTable->events[i];
        if (event->startDay != day)
            continue;
        if (datGetTime() != event->startTime)
            continue;
        enabled = 1;
        if (event->flagReqOn1 != 0 && datGetFlag(event->flagReqOn1) == 0)
            enabled = 0;
        event = &eventTable->events[i];
        if (event->flagReqOn2 != 0 && datGetFlag(event->flagReqOn2) == 0)
            enabled = 0;
        event = &eventTable->events[i];
        if (event->flagReqOff1 != 0 && datGetFlag(event->flagReqOff1) == 1)
            enabled = 0;
        event = &eventTable->events[i];
        if (event->flagReqOff2 != 0 && datGetFlag(event->flagReqOff2) == 1)
            enabled = 0;
        if (eventTable->events[i].slID != 0xff &&
            datGetSocialLinkLevel(eventTable->events[i].slID) < eventTable->events[i].slLvlReq)
            enabled = 0;
        if (enabled)
        {
            printf("## EXEC EVENT = %d ##\n", i);
            datSetFlag(eventTable->events[i].flagToActivate, 1);
            return i;
        }
    }
    printf("## NO EVENT ##\n");
    return -1;
}
#pragma pop

/* Starts the Siteibi event row: a row with a second selector byte runs its scene through K_Field_CreateRootTask and confirms
 * the HUD, otherwise its script procedure through Comu_StartSiteibiEventProcedure; then sets the skip target to the row's end date and
 * time. */
// FUN_00181950
KwlnTask* clndExecSiteibiEvent(KwlnTask* clndTask, s32 eventIndex)
{
    CalendarTaskWork* work;
    SiteibiEventTable* eventTable;
    KwlnTask* actionTask;

    work = clndTask->workData;
    eventTable = Comu_GetSiteibiEvtTable();
    if (eventTable->events[eventIndex].eventSubVariantId != 0xff)
    {
        H_Dbprt_FmtLog("Exe Event = %d",
                       eventTable->events[eventIndex].scrPrcdIdx);
        actionTask = K_Field_CreateRootTask(
            clndTask, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            eventTable->events[eventIndex].scrPrcdIdx,
            eventTable->events[eventIndex].eventVariantId,
            eventTable->events[eventIndex].eventSubVariantId, 0);
        if (datGetTime() == CALENDAR_TIME_SOUCHOU)
        {
            clndDayPartsSetCurrent(work->dayPartsTask, true);
        }
        else
        {
            clndDayPartsStartTransition(work->dayPartsTask, true);
        }
    }
    else
    {
        H_Dbprt_FmtLog("Exe script = %d",
                       eventTable->events[eventIndex].scrPrcdIdx);
        actionTask = Comu_StartSiteibiEventProcedure(0xf, eventTable->events[eventIndex].scrPrcdIdx);
    }

    datSetDaysSkipTarget(clndGetDaysSinceStartFromDate(
        eventTable->events[eventIndex].endMonth,
        eventTable->events[eventIndex].endDay));
    datSetTimeSkipTarget(eventTable->events[eventIndex].endTime);
    datSetSkipToTarget(true);
    return actionTask;
}
// FUN_00181b10
u8 clndGetCurrentMoonPhase(void)
{
    s16 daysSinceApr5 = datGetDaysSinceApr5();

    return daysMoonPhases[daysSinceApr5];
}

// FUN_00181b50
u8 clndGetMoonPhase(u32 daysSinceApr5)
{
    return daysMoonPhases[daysSinceApr5];
}

typedef struct
{
    u32 state;
    u32 pad_04;
    s32 timer;
    KwlnTask* actionTask;
    u32 specialAction;
    KwlnTask* calendarDisplayTask;
} CalendarAigesWork;


typedef struct
{
    u32 pad_00;
    s32 timer;
    f32 current;
    u32 pad_0c;
    f32 target;
    u32 pad_14;
    f32 start;
    u32 pad_1c;
    s32 active;
} CalendarDayPartsPosWork;
// 28 bytes. Payload of adminiChangeSeq(ADMINI_SEQ_FIELD): enter the saved field map (same layout as FieldSequenceData in k_dungeon.c)
typedef struct
{
    u16 majorId; // 0x00. Field major id (gGlobalWork.savedFldMajorId)
    u16 minorId; // 0x02. Field minor id (gGlobalWork.savedFldMinorId)
    u16 entryId; // 0x04. Entry marker id (0xff in both calendar writers)
    u16 fieldVariant; // 0x06. Never written by either writer (clndEnterSavedLocation, the calendar task): K_Seq_CallField passes it on as params[3]
                // (K_Field_CreateRootTask, then MT_Scene_SetFieldVariant -> MtScene.unk_14). Measured on retail (5/11 lounge load): 0, and the lounge's NPC models load;
                // a nonzero value names a field pack that doesn't exist and they don't. A port must zero this local (stack garbage otherwise).
    u16 altMinorId; // 0x08. Alternate minor id, 0: the field root derives it with K_Fldrc_GetAltMinorId
    u8 unused0a[0x12];
} CalendarFieldSequenceData;



extern void* campD8LoadSpritePack(const char* path);

extern f32 sClndDayPartsOffsetX;
extern void campD8DrawSpriteTintedKeepStates(u32 unused, MaestroBlobNode* atlas, s32 outputIndex, f32 x, f32 y,
                           u8 alpha, u8 red, u8 green, u8 blue, f32 depth);


/* After a load: ends the running action, then enters the saved field map (ADMINI_SEQ_FIELD) or, when a Tartarus floor
 * was saved, that floor (ADMINI_SEQ_DUNGEON). */
// FUN_00181B70
void clndEnterSavedLocation(void)
{
    CalendarFieldSequenceData fieldData;
    SeqDungeon dungeonData;

    if (gGlobalWork.savedDungeonFloor == 0)
    {
        clndAbortAction();
        fieldData.majorId = (u16)gGlobalWork.savedFldMajorId;
        fieldData.minorId = (u16)gGlobalWork.savedFldMinorId;
        fieldData.entryId = 0xff;
        fieldData.altMinorId = 0;
        adminiChangeSeq(ADMINI_SEQ_FIELD, &fieldData, 0x1c, false);
    }
    else
    {
        dungeonData.floor = datGetAuxData(DATAUX_SAVED_DUNGEON_FLOOR);
        dungeonData.entryId = 0xff;
        adminiChangeSeq(ADMINI_SEQ_DUNGEON, &dungeonData, 8, false);
    }
}

/* Script command (index 295): skips N time slots ahead (9 per day) by setting the calendar skip target. */
// FUN_00181C20
u32 clndScrCmd_SKIP_TIME_SLOTS(void)
{
    s32 timeSkip;
    s32 days;
    u32 currentTime;

    timeSkip = scrGetIntPara(0);
    days = datGetDaysSinceApr5();
    currentTime = datGetTime() & 0xff;
    timeSkip = currentTime + timeSkip;
    while (true)
    {
        if (timeSkip <= 8)
        {
            break;
        }

        timeSkip -= 9;
        days++;
    }
    datSetDaysSkipTarget(days);
    datSetTimeSkipTarget(timeSkip);
    datSetSkipToTarget(1);
    return 1;
}

/* Update of the Answer's 'AigesCalenderTask': state 0 loads the AEGIS_seq scenario row of the current index (date,
 * time, flags on / off, HUD task, event script), state 1 waits for it and advances the index, 8 stops, 9 / 10 are a
 * pad-driven debug browser ('SEQUENCE NUM'). */
// FUN_00181CC0
void* clndUpdateAigesCalendarTask(KwlnTask* task)
{
    CalendarAigesWork* work;
    KwlnTask* parent;
    CalendarScenarioEntry* scenarioTable;
    KwlnTask* displayTask;
    s32 time;
    u16 procedure;
    s32 month;
    s32 day;
    RwV2d position;
    SeqDungeon dungeonData;
    CalendarFieldSequenceData fieldData;
    parent = task;
    work = (CalendarAigesWork*)parent->workData;
    scenarioTable = gCalendarScenarioTable;
    switch (work->state)
    {
        case CLND_AIGES_STATE_START_ROW:
            if (gMcSaveLoaded != 0)
            {
                month = datGetDaysSinceApr5();
                month = clndGetMonthFromDaysSinceApr5(month);
                day = datGetDaysSinceApr5();
                day = clndGetDayOfMonthFromDaysSinceApr5(day);
                time = datGetTime() & 0xff;
                displayTask = work->calendarDisplayTask;
                if (displayTask == NULL)
                {
                    work->calendarDisplayTask = clndCreateGojituDayPartsDrawTask(parent, month, day, time);
                }
                else
                {
                    clndSetGojituDayPartsDate(displayTask, month, day, time);
                }

                if (gGlobalWork.savedDungeonFloor == 0)
                {
                    clndAbortAction();
                    fieldData.majorId = (u16)gGlobalWork.savedFldMajorId;
                    fieldData.minorId = (u16)gGlobalWork.savedFldMinorId;
                    fieldData.entryId = 0xff;
                    fieldData.altMinorId = 0;
                    adminiChangeSeq(ADMINI_SEQ_FIELD, &fieldData, 0x1c, false);
                }
                else
                {
                    dungeonData.floor = datGetAuxData(DATAUX_SAVED_DUNGEON_FLOOR);
                    dungeonData.entryId = 0xff;
                    adminiChangeSeq(ADMINI_SEQ_DUNGEON, &dungeonData, 8, false);
                }
                work->state = CLND_AIGES_STATE_IDLE_AFTER_LOAD;
                gMcSaveLoaded = 0;
                break;
            }

            {
                s32 scenarioMonth;
                s32 scenarioDay;
                s32 scenarioTime;
                scenarioMonth = scenarioTable[datGetScenarioIndex()].month;
                scenarioDay = scenarioTable[datGetScenarioIndex()].day;
                scenarioTime = scenarioTable[datGetScenarioIndex()].time;
                datSetDaysSinceApr5(clndGetDaysSinceStartFromDate(scenarioMonth, scenarioDay));
                datSetTime((u8)scenarioTime);

            if (scenarioTable[datGetScenarioIndex()].flagsOn[0] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[0], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[1] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[1], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[2] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[2], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[3] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[3], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[4] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[4], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[5] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[5], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[6] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[6], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[7] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[7], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[8] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[8], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOn[9] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOn[9], true);
            if (scenarioTable[datGetScenarioIndex()].flagsOff[0] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOff[0], false);
            if (scenarioTable[datGetScenarioIndex()].flagsOff[1] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOff[1], false);
            if (scenarioTable[datGetScenarioIndex()].flagsOff[2] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOff[2], false);
            if (scenarioTable[datGetScenarioIndex()].flagsOff[3] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOff[3], false);
            if (scenarioTable[datGetScenarioIndex()].flagsOff[4] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOff[4], false);
            if (scenarioTable[datGetScenarioIndex()].flagsOff[5] != -1)
                datSetFlag(scenarioTable[datGetScenarioIndex()].flagsOff[5], false);

            displayTask = work->calendarDisplayTask;
            if (displayTask == NULL)
            {
                work->calendarDisplayTask = clndCreateGojituDayPartsDrawTask(parent, scenarioMonth, scenarioDay, scenarioTime);
            }
            else
            {
                clndSetGojituDayPartsDate(displayTask, scenarioMonth, scenarioDay, scenarioTime);
            }

            if (scenarioTable[datGetScenarioIndex()].mode != 0xff)
            {
                displayTask = K_Field_CreateRootTask(parent,
                                            0, 0, 0, 0, 0, 0, 0, 0, 0,
                                            scenarioTable[datGetScenarioIndex()].procedure,
                                            scenarioTable[datGetScenarioIndex()].argument,
                                            scenarioTable[datGetScenarioIndex()].mode,
                                            0);
            }
            else
            {
                procedure = scenarioTable[datGetScenarioIndex()].procedure;
                displayTask = Comu_StartSiteibiEventProcedure(0xf, procedure);
            }
            work->actionTask = displayTask;
            work->state = CLND_AIGES_STATE_WAIT_ACTION;
            break;
            }

        case CLND_AIGES_STATE_WAIT_ACTION:
            if (adminiGetNowSeqId() == ADMINI_SEQ_FIELD2 || adminiGetNowSeqId() == ADMINI_SEQ_FIELD)
            {
                work->state = CLND_AIGES_STATE_WAIT_FIELD;
            }
            else if (kwlnTaskGetState(work->actionTask) == KWLNTASK_STATE_DESTROY)
            {
                work->actionTask = NULL;
                if (work->specialAction != 0)
                {
                    work->state = CLND_AIGES_STATE_DEBUG_FADE_IN;
                }
                else
                {
                    datSetScenarioIndex(datGetScenarioIndex() + 1);
                    work->state = CLND_AIGES_STATE_START_ROW;
                }
            }
            break;
        case CLND_AIGES_STATE_WAIT_FIELD:
            break;

        case CLND_AIGES_STATE_PARK:
            work->state = CLND_AIGES_STATE_IDLE_AFTER_LOAD;
            break;

        case CLND_AIGES_STATE_IDLE_AFTER_LOAD:
            break;
        case CLND_AIGES_STATE_WAIT_SEQ_END:
            if (adminiGetNowSeqId() == 0)
            {
                work->actionTask = NULL;
                if (work->specialAction != 0)
                {
                    work->state = CLND_AIGES_STATE_DEBUG_FADE_IN;
                }
                else
                {
                    datSetScenarioIndex(datGetScenarioIndex() + 1);
                    work->state = CLND_AIGES_STATE_START_ROW;
                }
            }
            break;

        case 6:
            break;
        case 7:
            break;

        case CLND_AIGES_STATE_DEBUG_FADE_IN:
            H_Fade_FadeIn();
            work->state = CLND_AIGES_STATE_DEBUG_BROWSER;
            break;

        case CLND_AIGES_STATE_DEBUG_BROWSER:
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0)
            {
                work->state = CLND_AIGES_STATE_START_ROW;
            }
            else
            {
                u16 debugPad = gPads[HPAD_PORT_1].btn.justPressedRepeat;
                if ((debugPad & HPAD_BTN_UP) != 0)
                {
                    datSetScenarioIndex(datGetScenarioIndex() + 1);
                }
                else if ((debugPad & HPAD_BTN_DOWN) != 0 && datGetScenarioIndex() != 0)
                {
                    datSetScenarioIndex(datGetScenarioIndex() - 1);
                }
            }
            position.x = 2.0f;
            position.y = 2.0f;
            {
                u32 debugIndex = datGetScenarioIndex();
                H_Dbprt_FmtAt(position,
                              "SEQUENCE NUM = %3d",
                              debugIndex);
            }
            break;
        case CLND_AIGES_STATE_STOP_DELAY:
            work->timer--;
            if (work->timer == 0)
            {
                return KWLNTASK_STOP;
            }
            break;
    }
    return KWLNTASK_CONTINUE;
}


// FUN_00182720
void clndDestroyAigesCalendarTask(KwlnTask* task)
{
    RwFree(task->workData);
    sClndTask = NULL;
}

/* Creates the Answer's 'AigesCalenderTask' (update clndUpdateAigesCalendarTask) and registers it as the calendar task. */
// FUN_00182750
KwlnTask* clndCreateAigesCalendarTask(KwlnTask* parent)
{
    KwlnTask* task;
    void* work;

    work = RwCalloc(1, 0x18, rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11,
                                          "AigesCalenderTask",
                                          clndUpdateAigesCalendarTask,
                                          clndDestroyAigesCalendarTask,
                                          work);
    if (task == NULL)
    {
        return NULL;
    }
    sClndTask = task;
    *(u32*)work = 0;
    H_SfdPlay_CreateTaskIdle(task);
    return task;
}

// FUN_00182810
u8 datRollEquipmentRank(u32 index)
{
    u8* weights;
    s32 random;

    weights = datGetRankWeightRow(index);
    random = RpRandom() % 100;
    if (random < weights[4])
    {
        return 4;
    }
    if (random < weights[3] + weights[4])
    {
        return 3;
    }
    if (random < weights[2] + weights[3] + weights[4])
    {
        return 2;
    }
    return random < weights[1] + weights[2] + weights[3] + weights[4];
}

/* Min and max percentage a rolled stat may take at one rank. */
typedef struct DatStatRange
{
    u16 min;
    u16 max;
} DatStatRange;


/* Percentage of an item stat rolled between the rank's min and max. */
static inline u16 datRollStatPercent(u16 table, u32 rank)
{
    DatStatRange* range;
    u16 min;
    u16 max;
    s32 roll;

    range = (DatStatRange*)datGetStatRangeRow(table) + rank;
    min = range->min;
    max = range->max;
    roll = RpRandom() % 100 + 1;
    return min + roll * (max - min) / 100;
}

/* Builds an equipment instance for an item id: accessories rank 2, footwear / armor / weapons roll their rank, scale
 * the base stat by datRollStatPercent and roll the effect; returns 0 for item ids from ITEM_FIRST up. */
// FUN_001828D0
u32 datCreateEquipmentRolled(s16 id, DatEquipment* out)
{
    if (id >= ITEM_FIRST)
    {
        return 0;
    }
    if (id >= ACCESSORY_FIRST)
    {
        DatAccessoryRecord* resource = (DatAccessoryRecord*)datGetAccessoryRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = 2;
        out->effect = 0;
        return 1;
    }
    if (id >= BOOTS_FIRST)
    {
        DatFootwearRecord* resource = (DatFootwearRecord*)datGetFootwearRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = datRollEquipmentRank(resource->rankTable);
        out->evasion = resource->evasion * datRollStatPercent(resource->statTable, out->rank) / 100;
        out->effect = datRollEquipmentEffect(out->rank, out->type, resource->tableIndex);
        return 1;
    }
    if (id >= ARMOR_FIRST)
    {
        DatArmorRecord* resource = (DatArmorRecord*)datGetArmorRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = datRollEquipmentRank(resource->rankTable);
        out->defense = resource->defense * datRollStatPercent(resource->statTable, out->rank) / 100;
        out->effect = datRollEquipmentEffect(out->rank, out->type, resource->tableIndex);
        return 1;
    }
    {
        DatWeaponRecord* resource = (DatWeaponRecord*)datGetWeaponRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = datRollEquipmentRank(resource->rankTable);
        out->attack = resource->attack * datRollStatPercent(resource->statTable, out->rank) / 100;
        out->accuracy = resource->accuracy * datRollStatPercent(resource->secondStatTable, out->rank) / 100;
        out->effect = datRollEquipmentEffect(out->rank, out->type, resource->tableIndex);
    }
    return 1;
}

/* Builds an equipment instance with the item's base stats, rank 2 and no effect. */
// FUN_00182C50
u32 datCreateEquipmentPlain(s16 id, DatEquipment* out)
{
    if (id >= ITEM_FIRST)
    {
        return 0;
    }
    if (id >= ACCESSORY_FIRST)
    {
        DatAccessoryRecord* resource = (DatAccessoryRecord*)datGetAccessoryRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = 2;
        out->effect = 0;
        return 1;
    }
    if (id >= BOOTS_FIRST)
    {
        DatFootwearRecord* resource = (DatFootwearRecord*)datGetFootwearRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = 2;
        out->evasion = resource->evasion;
        out->effect = 0;
        return 1;
    }
    if (id >= ARMOR_FIRST)
    {
        DatArmorRecord* resource = (DatArmorRecord*)datGetArmorRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = 2;
        out->defense = resource->defense;
        out->effect = 0;
        return 1;
    }
    {
        DatWeaponRecord* resource = (DatWeaponRecord*)datGetWeaponRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = 2;
        out->attack = resource->attack;
        out->accuracy = resource->accuracy;
        out->effect = 0;
    }
    return 1;
}

/* Builds an equipment instance of a given rank and effect: the base stat is scaled by a datRollStatPercent roll at
 * that rank; accessories ignore the arguments. */
// FUN_00182D90
u32 datCreateEquipmentWithRank(s16 id, u8 rank, u8 effect, DatEquipment* out)
{
    if (id >= ITEM_FIRST)
    {
        return 0;
    }
    if (id >= ACCESSORY_FIRST)
    {
        DatAccessoryRecord* resource = (DatAccessoryRecord*)datGetAccessoryRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = 2;
        out->effect = 0;
        return 1;
    }
    if (id >= BOOTS_FIRST)
    {
        DatFootwearRecord* resource = (DatFootwearRecord*)datGetFootwearRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = rank;
        out->evasion = resource->evasion * datRollStatPercent(resource->statTable, out->rank) / 100;
        out->effect = effect;
        return 1;
    }
    if (id >= ARMOR_FIRST)
    {
        DatArmorRecord* resource = (DatArmorRecord*)datGetArmorRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = rank;
        out->defense = resource->defense * datRollStatPercent(resource->statTable, out->rank) / 100;
        out->effect = effect;
        return 1;
    }
    {
        DatWeaponRecord* resource = (DatWeaponRecord*)datGetWeaponRecord(id);
        out->id = id;
        out->type = resource->type;
        out->rank = rank;
        out->attack = resource->attack * datRollStatPercent(resource->statTable, out->rank) / 100;
        out->accuracy = resource->accuracy * datRollStatPercent(resource->secondStatTable, out->rank) / 100;
        out->effect = effect;
    }
    return 1;
}

// FUN_001830C0
u32 datAddHeroEquipment(const DatEquipment* record)
{
    s32 slot;

    for (slot = 0; slot < 300; slot++)
    {
        if (datGetEquipmentId(PC_HERO, slot) == 0)
        {
            datSetEquipmentId(PC_HERO, slot, record->id);
            datSetEquipmentType(PC_HERO, slot, record->type);
            datSetEquipmentRank(PC_HERO, slot, record->rank);
            datSetEquipmentEffect(PC_HERO, slot, record->effect);
            datSetEquipmentAttack(PC_HERO, slot, record->attack);
            datSetEquipmentAccuracy(PC_HERO, slot, record->accuracy);
            datSetEquipmentDefense(PC_HERO, slot, record->defense);
            datSetEquipmentEvasion(PC_HERO, slot, record->evasion);
            return 1;
        }
    }
    return 0;
}

// FUN_001831E0
u32 datSetEquipmentRecord(s16 pcId, s16 slot, const DatEquipment* record)
{
    datSetEquipmentId(pcId, slot, record->id);
    datSetEquipmentType(pcId, slot, record->type);
    datSetEquipmentRank(pcId, slot, record->rank);
    datSetEquipmentEffect(pcId, slot, record->effect);
    datSetEquipmentAttack(pcId, slot, record->attack);
    datSetEquipmentAccuracy(pcId, slot, record->accuracy);
    datSetEquipmentDefense(pcId, slot, record->defense);
    datSetEquipmentEvasion(pcId, slot, record->evasion);
    return 1;
}

/* Slides the date HUD: while FLG_HERO_DIED or FLG_HIDE_DATE_HUD is set it moves the offset to 400 (off screen),
 * otherwise back to 0, linearly over 10 frames; publishes the offset in sClndDayPartsOffsetX. */
// FUN_001832C0
void* clndUpdateDayPartsPosTask(KwlnTask* task)
{
    CalendarDayPartsPosWork* work;

    work = (CalendarDayPartsPosWork*)task->workData;
    if (work->active != 0)
    {
        if (datGetFlag(FLG_HERO_DIED) != 0 || datGetFlag(FLG_HIDE_DATE_HUD) != 0)
        {
            work->active = 0;
            work->start = work->current;
            work->target = 400.0f;
            work->timer = 10;
        }
    }
    else
    {
        if (datGetFlag(FLG_HERO_DIED) == 0 && datGetFlag(FLG_HIDE_DATE_HUD) == 0)
        {
            work->active = 1;
            work->start = work->current;
            work->target = 0.0f;
            work->timer = 10;
        }
    }
    if (work->timer != 0)
    {
        work->timer--;
    }
    work->current = work->start +
                    ((f32)(10 - work->timer) * (work->target - work->start)) / 10.0f;
    sClndDayPartsOffsetX = work->current;
    return KWLNTASK_CONTINUE;
}
// FUN_001833e0
void clndDestroyDayPartsPosTask(KwlnTask* task)
{
    RwFree(task->workData);
}

typedef struct
{
    s32 state;
    u32 confirmed;
    u32 drawReady;
    u32 unused0c; // 0x0c. Only clndDayPartsStartTransition stores 0x280 here, nothing reads it
    u32 pad_10;
    u32 transitionPending;
    s32 month;
    s32 day;
    s32 time;
    s32 pad_24;
    s32 timer;
    s32 frame;
    s32 oldMonth;
    s32 oldDay;
    s32 oldTime;
    s32 pad_3c;
    s32 targetMonth;
    s32 targetDay;
    s32 targetTime;
    s32 pad_4c;
    u8 renderContext[0x148];
    void* resource;
    KwlnTask* child;
} CalendarDayPartsWork;

/* CalendarDayPartsWork.state 2: the idle display state of clndUpdateDayPartsDrawTask (no day / time animation running). */
enum CLND_DAYPARTS_STATE
{
    CLND_DAYPARTS_STATE_LOAD_SPRITES = 0, // Provisional name: The HUD phase is inferred from the child task and timer
    CLND_DAYPARTS_STATE_WAIT_SPRITES = 1, // Provisional name: The HUD phase is inferred from the child task and timer
    CLND_DAYPARTS_STATE_IDLE = 2,
    CLND_DAYPARTS_STATE_START_DAY_CHANGE = 4, // Provisional name: The HUD phase is inferred from the child task and timer
    CLND_DAYPARTS_STATE_WAIT_DAY_CHANGE = 5, // Provisional name: The HUD phase is inferred from the child task and timer
    CLND_DAYPARTS_STATE_START_TIME_CHANGE = 6, // Provisional name: The HUD phase is inferred from the child task and timer
    CLND_DAYPARTS_STATE_WAIT_TIME_CHANGE = 7, // Provisional name: The HUD phase is inferred from the child task and timer
    CLND_DAYPARTS_STATE_FADE_IN = 8, // Provisional name: The HUD phase is inferred from the child task and timer
};

// Provisional name: it is write-only in this binary so the intended consumer is not present
extern void* sClndDayPartsResource;
extern void clndDrawDayParts(KwlnTask* task,
                          s32 month,
                          s32 day,
                          s32 time,
                          s32 timer,
                          s32 frame,
                          void* context);


/* Update of the date HUD task 'H_DayPartsDraw' inside a camera update: state 0 / 1 load 'camp/i_moon_00.spr', 2 draws
 * the HUD, 4 / 5 run the day-change task, 6 / 7 / 8 the time-change animation and fade the HUD back in;
 * FLG_CLND_ACTION_RUNNING is cleared when the change is over. */
// FUN_00183410
void* clndUpdateDayPartsDrawTask(KwlnTask* task)
{
    CalendarDayPartsWork* work;
    u32 oldState;

    work = (CalendarDayPartsWork*)task->workData;
    if (RwCameraBeginUpdate(kwlnGetMainCamera()) == NULL)
    {
        return KWLNTASK_CONTINUE;
    }

    rwGlobals.device.getRenderState(14, &oldState);
    RwRenderStateSet(14, 0);
    work->frame++;
    work->frame %= 0x168;

    if (work->state >= 2 && work->confirmed == 0)
    {
        RwRenderStateSet(14, oldState);
        RwCameraEndUpdate(kwlnGetMainCamera());
        return KWLNTASK_CONTINUE;
    }

        switch (work->state)
        {
            case CLND_DAYPARTS_STATE_LOAD_SPRITES:
                work->resource = campD8LoadSpritePack("camp/i_moon_00.spr");
                work->state = 1;
                break;

            case CLND_DAYPARTS_STATE_WAIT_SPRITES:
                if (campD8IsSpritePackLoaded(work->resource) == 1)
                {
                    sClndDayPartsResource = work->resource;
                    work->timer = 60;
                    work->state = 2;
                }
                break;

            case 2:
                datSetFlag(FLG_NOW_LOADING_HIDDEN, false);
                if (work->drawReady != 0)
                {
                    if (work->timer < 60)
                    {
                        work->timer++;
                    }
                    clndDrawDayParts(task,
                                  work->month,
                                  work->day,
                                  work->time,
                                  work->timer,
                                  work->frame,
                                  work->renderContext);
                }
                else
                {
                    printf("NO\n");
                }
                break;

            case 3:
                break;
            case CLND_DAYPARTS_STATE_START_DAY_CHANGE:
                datSetFlag(FLG_NOW_LOADING_HIDDEN, true);
                work->child = clndCreateDayChgDrawTask(task,
                                            (s16)work->month,
                                            (s16)work->day,
                                            (s16)work->targetMonth,
                                            (s16)work->targetDay);
                work->state = 5;
                break;

            case CLND_DAYPARTS_STATE_WAIT_DAY_CHANGE:
                if (kwlnTaskGetState(work->child) == KWLNTASK_STATE_DESTROY)
                {
                    work->timer = 60;
                    work->month = work->targetMonth;
                    work->day = work->targetDay;
                    work->time = work->targetTime;
                    work->drawReady = 1;
                    work->state = 2;
                    datSetFlag(FLG_CLND_ACTION_RUNNING, false);
                }
                break;

            case CLND_DAYPARTS_STATE_START_TIME_CHANGE:
                datSetFlag(FLG_NOW_LOADING_HIDDEN, true);
                clndDrawDayParts(task,
                              work->month,
                              work->day,
                              work->time,
                              work->timer,
                              work->frame,
                              work->renderContext);
                work->child = clndCreateTimeChgDrawTask(task, work->time, work->targetTime);
                work->state = 7;
                break;

            case CLND_DAYPARTS_STATE_WAIT_TIME_CHANGE:
                if (work->timer != 0)
                {
                    work->timer -= 6;
                    if (work->timer < 0)
                    {
                        work->timer = 0;
                    }
                }
                clndDrawDayParts(task,
                              work->month,
                              work->day,
                              work->time,
                              work->timer,
                              work->frame,
                              work->renderContext);
                if (kwlnTaskGetState(work->child) == KWLNTASK_STATE_DESTROY)
                {
                    work->timer = 0;
                    work->month = work->targetMonth;
                    work->day = work->targetDay;
                    work->time = work->targetTime;
                    work->drawReady = 1;
                    work->state = 8;
                }
                break;

            case CLND_DAYPARTS_STATE_FADE_IN:
                if (work->drawReady != 0)
                {
                    if (work->timer < 60)
                    {
                        work->timer += 20;
                        if (work->timer > 60)
                        {
                            work->timer = 60;
                        }
                    }
                    else
                    {
                        datSetFlag(FLG_CLND_ACTION_RUNNING, false);
                        work->state = 2;
                    }
                    clndDrawDayParts(task,
                                  work->month,
                                  work->day,
                                  work->time,
                                  work->timer,
                                  work->frame,
                                  work->renderContext);
                }
                break;
        }

    RwRenderStateSet(14, oldState);
    RwCameraEndUpdate(kwlnGetMainCamera());
    return KWLNTASK_CONTINUE;
}

#pragma opt_common_subs reset
/* measured: clndDrawMoonPhase nd 0 with opt_propagation off and opt_common_subs off; without propagation off nd 308, without common_subs off nd 601, without both nd 397. */
#pragma opt_propagation off
#pragma opt_common_subs off
/* Draws the moon of the date HUD: the base sprite, the frame of the day's phase from daysMoonPhases, a blinking glow
 * while waxing and the new / quarter / full moon caption. */
// FUN_00183840
void clndDrawMoonPhase(void* resource,
                   f32 baseX,
                   f32 baseY,
                   s32 alpha,
                   s32 month,
                   s32 day,
                   void* context)
{
    s32 index;
    s32 phase;
    s32 blink;
    void* unused;
    f32 drawY;

    index = clndGetDaysSinceStartFromDate(month, day);
    phase = daysMoonPhases[index];
    if (phase != MOON_PHASE_NEW_MOON)
    {
        campD8DrawSprite(unused, resource, 0x2e, baseX + 584.0f, baseY + 57.0f, alpha & 0xff, 50.0f);
    }

    switch (phase)
    {
        case MOON_PHASE_NEW_MOON:
            index = 18;
            break;
        case 0:
        case MOON_PHASE_WAXING_CRESCENT_2:
            index = 3;
            break;
        case MOON_PHASE_WAXING_CRESCENT_3:
        case MOON_PHASE_WAXING_CRESCENT_4:
            index = 4;
            break;
        case MOON_PHASE_WAXING_CRESCENT_5:
        case MOON_PHASE_WAXING_CRESCENT_6:
            index = 5;
            break;
        case MOON_PHASE_FIRST_QUARTER:
            index = 6;
            break;
        case MOON_PHASE_WAXING_GIBBOUS_1:
        case MOON_PHASE_WAXING_GIBBOUS_2:
            index = 7;
            break;
        case MOON_PHASE_WAXING_GIBBOUS_3:
        case MOON_PHASE_WAXING_GIBBOUS_4:
        case MOON_PHASE_WAXING_GIBBOUS_5:
            index = 8;
            break;
        case MOON_PHASE_WAXING_GIBBOUS_6:
        case MOON_PHASE_WAXING_GIBBOUS_7:
            index = 9;
            break;
        case MOON_PHASE_FULL_MOON:
            index = 10;
            break;
        case MOON_PHASE_WANING_GIBBOUS_1:
        case MOON_PHASE_WANING_GIBBOUS_2:
            index = 11;
            break;
        case MOON_PHASE_WANING_GIBBOUS_3:
        case MOON_PHASE_WANING_GIBBOUS_4:
        case MOON_PHASE_WANING_GIBBOUS_5:
            index = 12;
            break;
        case MOON_PHASE_WANING_GIBBOUS_6:
        case MOON_PHASE_WANING_GIBBOUS_7:
            index = 13;
            break;
        case MOON_PHASE_LAST_QUARTER:
            index = 14;
            break;
        case MOON_PHASE_WANING_CRESCENT_1:
        case MOON_PHASE_WANING_CRESCENT_2:
            index = 15;
            break;
        case MOON_PHASE_WANING_CRESCENT_3:
        case MOON_PHASE_WANING_CRESCENT_4:
            index = 16;
            break;
        case MOON_PHASE_WANING_CRESCENT_5:
        case MOON_PHASE_WANING_CRESCENT_6:
            index = 17;
            break;
        default:
            break;
    }
    drawY = baseY + 67.0f;
    campD8DrawSprite(unused, resource, index, baseX + 595.0f, drawY, alpha & 0xff, 50.0f);

    if (phase >= 0 && phase < MOON_PHASE_WANING_GIBBOUS_1)
    {
        if (++sCalendarMoonBlinkCount > 0x28)
        {
            sCalendarMoonBlinkCount = 0;
        }
        blink = sCalendarMoonBlinkCount;
        if (blink > 0x14)
        {
            blink = 0x28 - blink;
        }
        campD8DrawSpriteFaded(unused, resource, index + 0x39, baseX + 584.0f,
                      baseY + 57.0f, alpha & 0xff, (blink * 0xff) / 0x14, 50.0f);
    }

    if (phase == MOON_PHASE_NEW_MOON)
    {
        campD8DrawSprite(unused, resource, 2, baseX + 540.0f, baseY + 80.0f, alpha & 0xff, 50.0f);
    }
    else if (phase == MOON_PHASE_FIRST_QUARTER || phase == MOON_PHASE_LAST_QUARTER)
    {
        campD8DrawSprite(unused, resource, 0, baseX + 540.0f, baseY + 80.0f, alpha & 0xff, 50.0f);
    }
    else if (phase == MOON_PHASE_FULL_MOON)
    {
        campD8DrawSprite(unused, resource, 1, baseX + 540.0f, drawY, alpha & 0xff, 50.0f);
    }
}

#pragma opt_propagation reset
#pragma opt_common_subs reset
// FUN_00183BE0
void clndDrawDateAndWeekday(void* resource, f32 baseX, f32 baseY, s32 alpha, s32 month, s32 day)
{
    void* unused; // retail passes the uninitialised saved register $s6 as the first argument
    s32 days;
    s32 red;
    s32 green;
    s32 blue;
    s32 weekday;
    f32 drawY;

    if (alpha < 0x28)
    {
        alpha = 0x28;
    }
    if (month >= 10)
    {
        campD8DrawSpriteTinted(unused, resource, 0x24, baseX + 515.0f, baseY + 15.0f, alpha, 0, 0x0e, 2, 50.0f);
    }
    drawY = baseY + 15.0f;
    campD8DrawSpriteTinted(unused, resource, (month % 10) + 0x23, baseX + 532.0f, drawY, alpha, 0, 0x0e, 2, 50.0f);
    campD8DrawSpriteTinted(unused, resource, 0x2d, baseX + 548.0f, drawY, alpha, 0, 0x0e, 2, 50.0f);
    if (day >= 10)
    {
        campD8DrawSpriteTinted(unused, resource, (day / 10) + 0x23, baseX + 557.0f, drawY, alpha, 0, 0x0e, 2, 50.0f);
    }
    campD8DrawSpriteTinted(unused, resource, (day % 10) + 0x23, baseX + 574.0f, drawY, alpha, 0, 0x0e, 2, 50.0f);
    days = clndGetDaysSinceStartFromDate(month, day);
    if (clndIsHolidayOrSundayAt(days) == 1)
    {
        red = 0x5f;
        green = 0x2a;
        blue = 0x50;
    }
    else
    {
        if (clndGetWeekDay(days) == CALENDAR_DAY_SATURDAY)
        {
            red = 6;
            green = 0x4e;
            blue = 0x7e;
        }
        else
        {
            red = 0x32;
            green = 0x3c;
            blue = 0x42;
        }
    }
    weekday = clndGetWeekDay(days);
    switch (weekday)
    {
        case CALENDAR_DAY_SUNDAY: weekday = 0x22; break;
        case CALENDAR_DAY_MONDAY: weekday = 0x1c; break;
        case CALENDAR_DAY_TUESDAY: weekday = 0x1d; break;
        case CALENDAR_DAY_WEDNESDAY: weekday = 0x1e; break;
        case CALENDAR_DAY_THURSDAY: weekday = 0x1f; break;
        case CALENDAR_DAY_FRIDAY: weekday = 0x20; break;
        case CALENDAR_DAY_SATURDAY: weekday = 0x21; break;
    }
    campD8DrawSpriteTinted(unused, resource, weekday, baseX + 592.0f, baseY + 13.0f, alpha, red, green, blue, 50.0f);
}

#pragma opt_propagation reset
/* Draws the time-of-day name of the date HUD: one sprite per slot, a shared 'daytime' sprite on holidays for slots 2..5. */
// FUN_00183F60
void clndDrawTimeOfDay(void* resource,
                   f32 baseX,
                   f32 baseY,
                   s32 alpha,
                   s32 month,
                   s32 day,
                   s32 time)
{
    s32 days;
    void* unused;

    days = clndGetDaysSinceStartFromDate(month, day);
    if (clndIsHolidayOrSundayAt(days) == 1 && (u32)(time - CALENDAR_TIME_MORNING) < 4)
    {
        campD8DrawSprite(unused, resource, 0x36, baseX + 525.0f, baseY + 29.0f, alpha & 0xff, 50.0f);
        return;
    }

    switch (time)
    {
        case CALENDAR_TIME_EARLY_MORNING:
            campD8DrawSprite(unused, resource, 0x2f, baseX + 452.0f, baseY + 29.0f, alpha & 0xff, 50.0f);
            return;
        case CALENDAR_TIME_MORNING:
            campD8DrawSprite(unused, resource, 0x30, baseX + 524.0f, baseY + 29.0f, alpha & 0xff, 50.0f);
            return;
        case CALENDAR_TIME_LUNCH:
            campD8DrawSprite(unused, resource, 0x31, baseX + 495.0f, baseY + 29.0f, alpha & 0xff, 50.0f);
            return;
        case CALENDAR_TIME_AFTERNOON:
            campD8DrawSprite(unused, resource, 0x32, baseX + 499.0f, baseY + 29.0f, alpha & 0xff, 50.0f);
            return;
        case CALENDAR_TIME_AFTER_SCHOOL:
            campD8DrawSprite(unused, resource, 0x33, baseX + 467.0f, baseY + 29.0f, alpha & 0xff, 50.0f);
            return;
        case CALENDAR_TIME_EVENING:
            campD8DrawSprite(unused, resource, 0x34, baseX + 528.0f, baseY + 29.0f, alpha & 0xff, 50.0f);
            return;
        case CALENDAR_TIME_SOUCHOU:
        case CALENDAR_TIME_LATE_NIGHT:
            campD8DrawSprite(unused, resource, 0x35, baseX + 491.0f, baseY + 29.0f, alpha & 0xff, 50.0f);
            return;
        case CALENDAR_TIME_DARK_HOUR:
            campD8DrawSprite(unused, resource, 0x37, baseX + 500.0f, baseY + 26.0f, alpha & 0xff, 50.0f);
            return;
        default:
            return;
    }
}

/* measured: clndDrawDayParts 0 edit instructions with opt_loop_invariants on (the month-table base is formed after the loop counter initialisation). */
#pragma opt_loop_invariants on

// FUN_001842C0
void clndDrawDayParts(KwlnTask* task,
                   s32 month,
                   s32 day,
                   s32 time,
                   s32 timer,
                   s32 frame,
                   void* context)
{
    CalendarDayPartsWork* work;
    void* unused; // retail passes the uninitialised saved register $s5 as the first argument of every draw call
    s32 i;
    s32 red;
    s32 moonOffset; // read uninitialised when no moon marker is found (retail tests saved register $s1 as is)
    s32 green;
    s32 blue;
    s32 dayIndex;

    work = (CalendarDayPartsWork*)task->workData;

    campD8DrawSprite(unused, work->resource, 0x3a, sClndDayPartsOffsetX + 514.0f, 23.0f, 0, 50.0f);
    if (time == CALENDAR_TIME_DARK_HOUR)
    {
        campD8DrawSpriteTinted(unused, work->resource, 0x39, sClndDayPartsOffsetX + 390.0f, -8.0f, 0, 0x7c, 0xff, 0x90, 50.0f);
    }
    else
    {
        campD8DrawSpriteTinted(unused, work->resource, 0x39, sClndDayPartsOffsetX + 390.0f, -8.0f, 0, 0x4c, 0x9a, 0xff, 50.0f);
    }

    clndDrawMoonPhase(work->resource, sClndDayPartsOffsetX, 0.0f, 0, month, day, context);
    clndDrawDateAndWeekday(work->resource, sClndDayPartsOffsetX, 0.0f, 0, month, day);
    clndDrawTimeOfDay(work->resource, sClndDayPartsOffsetX, 0.0f, ((60 - timer) * 0xff) / 60, month, day, time);

    if (datGetFlag(FLG_CLND_HIDE_MOON_COUNTDOWN) == 0)
    {
        if (time != CALENDAR_TIME_DARK_HOUR)
        {
            red = 0x4a;
            green = 0x9a;
            blue = 0xff;
        }
        else
        {
            red = 0x7c;
            green = 0xff;
            blue = 0x90;
        }
        dayIndex = clndGetDaysSinceStartFromDate(month, day);
        for (i = 0; i < 100; i++)
        {
            if (daysMoonPhases[dayIndex + i] == MOON_PHASE_FULL_MOON)
            {
                moonOffset = i;
                break;
            }
        }
        if (moonOffset != 0)
        {
            if (moonOffset >= 10)
            {
                campD8DrawSprite(unused, work->resource, 0x4c, sClndDayPartsOffsetX + 497.0f, 66.0f, 0, 50.0f);
                RwRenderStateSet(6, 1);
                RwRenderStateSet(7, 2);
                RwRenderStateSet(8, 1);
                RwRenderStateSet(9, 2);
                RwRenderStateSet(0xc, 1);
                RwRenderStateSet(0xb, 6);
                RwRenderStateSet(0xa, 5);
                RwRenderStateSet(2, 4);
                RwRenderStateSet(0xe, 0);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                campD8DrawSpriteTintedKeepStates((u32)unused, work->resource, moonOffset / 10 + 0x23, sClndDayPartsOffsetX + 554.0f, 67.0f, 0, red, green, blue, 50.0f);
                campD8DrawSpriteTintedKeepStates((u32)unused, work->resource, moonOffset % 10 + 0x23, sClndDayPartsOffsetX + 571.0f, 67.0f, 0, red, green, blue, 50.0f);
                return;
            }
            campD8DrawSprite(unused, work->resource, 0x4c, sClndDayPartsOffsetX + 514.0f, 66.0f, 0, 50.0f);
            RwRenderStateSet(6, 1);
            RwRenderStateSet(7, 2);
            RwRenderStateSet(8, 1);
            RwRenderStateSet(9, 2);
            RwRenderStateSet(0xc, 1);
            RwRenderStateSet(0xb, 6);
            RwRenderStateSet(0xa, 5);
            RwRenderStateSet(2, 4);
            RwRenderStateSet(0xe, 0);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
            campD8DrawSpriteTintedKeepStates((u32)unused, work->resource, moonOffset % 10 + 0x23, sClndDayPartsOffsetX + 571.0f, 67.0f, 0, red, green, blue, 50.0f);
        }
    }
}


#pragma opt_loop_invariants reset
// FUN_00184890
void clndDestroyDayPartsDrawTask(KwlnTask* task)
{
    CalendarDayPartsWork* work;

    work = (CalendarDayPartsWork*)task->workData;
    if (work->resource != NULL)
    {
        campD8FreeSpritePack(work->resource);
        work->resource = NULL;
    }
    sClndDayPartsResource = NULL;
    RwFree(work);
}

/* Moves the date HUD to the current date and time: snaps when flag 0x14f is set or the date is 6+ days away,
 * otherwise starts the day-change (state 4) or time-change (state 6) animation; unconfirmed it only marks the
 * transition pending. */
// FUN_001848F0
void clndDayPartsStartTransition(KwlnTask* task, u32 confirmed)
{
    CalendarDayPartsWork* work;
    s16 currentMonth;
    s16 currentDay;
    s16 currentTime;
    s16 currentDays;
    s16 oldDays;

    work = task->workData;
    work->confirmed = confirmed;
    if (confirmed != 0) {
        if (datGetFlag(FLG_EARLY_END_DAYPART_TRANSITION) != 0) {
            datSetFlag(FLG_CLND_ACTION_RUNNING, false);
            work->month = clndGetCurrentMonth();
            work->day = clndGetCurrentDay();
            work->time = datGetTime();
            return;
        }
        currentMonth = clndGetCurrentMonth();
        currentDay = clndGetCurrentDay();
        currentTime = datGetTime();
        currentDays = clndGetDaysSinceStartFromDate(currentMonth, currentDay);
        oldDays = clndGetDaysSinceStartFromDate(work->month, work->day);
        if (currentDays - oldDays >= 6) {
            clndDayPartsSetCurrent(task, confirmed);
        }
        if (clndIsHolidayOrSundayAt(currentDays) == 1 &&
            clndIsHolidayOrSundayAt(oldDays) == 1 &&
            (currentTime == CALENDAR_TIME_MORNING || currentTime == CALENDAR_TIME_LUNCH || currentTime == CALENDAR_TIME_AFTERNOON || currentTime == CALENDAR_TIME_AFTER_SCHOOL) &&
            (work->time == CALENDAR_TIME_MORNING || work->time == CALENDAR_TIME_LUNCH || work->time == CALENDAR_TIME_AFTERNOON || work->time == CALENDAR_TIME_AFTER_SCHOOL)) {
            if (work->month != currentMonth || work->day != currentDay) {
                work->unused0c = 0x280;
                work->transitionPending = 1;
                work->oldMonth = work->month;
                work->oldDay = work->day;
                work->oldTime = work->time;
                work->targetMonth = currentMonth;
                work->targetDay = currentDay;
                work->targetTime = currentTime;
                work->state = 4;
                return;
            }
            work->month = currentMonth;
            work->day = currentDay;
            work->time = currentTime;
            work->state = 2;
            datSetFlag(FLG_CLND_ACTION_RUNNING, false);
            work->drawReady = 1;
            return;
        }
        if (work->month != currentMonth || work->day != currentDay || work->time != currentTime) {
            work->unused0c = 0x280;
            work->transitionPending = 1;
            work->oldMonth = work->month;
            work->oldDay = work->day;
            work->oldTime = work->time;
            work->targetMonth = currentMonth;
            work->targetDay = currentDay;
            work->targetTime = currentTime;
            if (work->month != work->targetMonth || work->day != work->targetDay) {
                work->timer = 0;
                work->state = 4;
            } else {
                work->state = 6;
            }
            datSetFlag(FLG_CLND_ACTION_RUNNING, true);
            return;
        }
        datSetFlag(FLG_CLND_ACTION_RUNNING, false);
        work->state = 2;
        work->drawReady = 1;
        return;
    }
    work->transitionPending = 1;
    work->state = 2;
    datSetFlag(FLG_CLND_ACTION_RUNNING, false);
}

/* Sets the date HUD to the current date and time without animation: state 2, FLG_CLND_ACTION_RUNNING cleared,
 * drawable when confirmed. */
// Provisional name: runev2p-kjp ablation (clndDayPartsSetCurrent patched to ret): only the first three shots (flips 1256-1264, calendar widget 'Late Night 9/3 Th') differ in a ~1,100 px region at the top right: the sun / moon icon of the strip is drawn slightly differently; from the day-change black screen on base and ablated are identical; the function ran at flip 746 after load; snap versus transition is not told apart
// FUN_00184C80
void clndDayPartsSetCurrent(KwlnTask* task, u32 confirmed)
{
    CalendarDayPartsWork* work;
    s16 currentMonth;
    s16 currentDay;
    s16 currentTime;

    work = (CalendarDayPartsWork*)task->workData;
    work->confirmed = confirmed;
    currentMonth = clndGetCurrentMonth();
    currentDay = clndGetCurrentDay();
    currentTime = datGetTime() & 0xff;
    (void)clndGetDaysSinceStartFromDate(currentMonth, currentDay);
    (void)clndGetDaysSinceStartFromDate(work->month, work->day);
    work->month = currentMonth;
    work->day = currentDay;
    work->time = currentTime;
    work->state = 2;
    datSetFlag(FLG_CLND_ACTION_RUNNING, false);
    if (confirmed != 0)
    {
        work->drawReady = 1;
    }
    else
    {
        work->transitionPending = 1;
        work->state = 2;
    }
}

// FUN_00184d90
u32 clndDayPartsIsIdle(KwlnTask* task)
{
    return ((CalendarDayPartsWork*)task->workData)->state == CLND_DAYPARTS_STATE_IDLE;
}


void H_Free(void* memory);



 
#include "h_maestro.h"
#include "h_fade.h"
#include "h_cdvd.h"
#include "Kernel/h_malloc.h"
#include "h_cdvd.h"
#include "libm.h"

/* Retail interfaces whose headers use a different (decompiler-friendly) ABI. */
extern u32 H_Maestro_IsCutInLoaded(KwlnTask* task);
extern s32 H_Maestro_ReleaseCutInHold(KwlnTask* task);
extern void H_Maestro_SetCutInHoldFrame(KwlnTask* task, s16 count);
extern u32 H_Maestro_StartCutIn(KwlnTask* task);
extern void H_Maestro_RequestCutInDrawCancel(KwlnTask* task);
extern void H_Maestro_DrawCutInFrame(KwlnTask* task);

extern s32 sprintf(char* buffer, const char* format, ...);
extern char* strcpy(char* destination, const char* source);

/* Runtime allocator/free-function tables. */

/* Render-state callback table and data resources. */




/* Target work blocks use the retail 32-bit offsets. */






// 0xa74 bytes. Calendar event task work block.
typedef struct GsB380Work
{
    u32 state;                 // 0x00
    u32 arg;                   // 0x04
    u8 pad_08[0x0c];
    KwlnTask* tasks[3];        // 0x14
    u8 pad_20[0x18];
    u32 payload38;            // 0x38
    u32 payload3c;            // 0x3c
    u8 pad_40[0xa30];
    s32 status;                // 0xa70
} GsB380Work;
typedef char GsB380WorkSizeCheck[(sizeof(GsB380Work) == 0xa74) ? 1 : -1];

typedef struct GsCommandWork
{
    u8 pad_00[0x0c];
    u32 payload;               // 0x0c
} GsCommandWork;
typedef char GsCommandWorkSizeCheck[(sizeof(GsCommandWork) == 0x10) ? 1 : -1];

// 0x218 bytes. Calendar resource task work block.
typedef struct GsE8Work
{
    u32 state;                 // 0x00
    u8 pad_04[0x208];
    u32 visible;               // 0x20c
    KwlnTask* transitionTask;  // 0x210
    void* resource;            // 0x214
} GsE8Work;
typedef char GsE8WorkSizeCheck[(sizeof(GsE8Work) == 0x218) ? 1 : -1];

// 0x3d0 bytes. Party calendar task work block.
typedef struct GsEb40Work
{
    u32 mode;                  // 0x00
    u32 arg;                   // 0x04
    KwlnTask* childTask;       // 0x08
    u8 pad_0c[0x54];
    s32 frame;                 // 0x60
    u32 pad_64;            // 0x64
    u32 release;               // 0x68
    u8 pad_6c[0x364];
} GsEb40Work;
typedef char GsEb40WorkSizeCheck[(sizeof(GsEb40Work) == 0x3d0) ? 1 : -1];












// 0x74 bytes. Calendar drawing task work block.

// 0x74 bytes. Party selection task work block.








/* Removing this loses h_permixefcUpdatePartyPanelDrawProcTask (MATCH nd0 -> MISMATCH nd24) - measured W161. */































 

extern void* clndUpdateDayPartsPosTask(KwlnTask* task);
extern void* clndUpdateDayPartsDrawTask(KwlnTask* task);
extern void clndDestroyDayPartsDrawTask(KwlnTask* task);
extern void H_Snd_StopBgm();
extern u8 H_Snd_StopChannelNow(s16 channelIndex, s16 mappedChannelIndex);
static const RwV3d sZAxis = {0.0f, 0.0f, 1.0f};
static const char* const sConditionMessages[13] = // 005e4150
{
    "You recovered from your cold.", "Your cold is not gone yet...", "Your cold worsened because you're tired.",
    "You've caught a cold.", "You've become tired.", "You're not tired anymore.",
    "Your condition improved because you rested.", "Your condition has improved.", "You are no longer in great condition.",
    "You're still tired.", "You're no longer sick because you rested.", "You're no longer tired because you rested.",
    "The medicine cured your illness."
};
extern void* H_Calloc(u32 count, size_t size);
extern f32 sinf(f32 angle);


typedef struct
{
    u32 state;
    void* resource;
    s16 sourceMonth;
    s16 sourceDay;
    s16 frame;
    s16 padding;
    s16 currentMonth;
    s16 currentDay;
    s16 targetMonth;
    s16 targetDay;
    KwlnTask* conditionHelpTask;
} CalendarDateTransitionWork;

typedef enum CalendarDateTransitionState
{
    CLND_DAYCHG_STATE_LOAD_SPRITES = 0x0, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_WAIT_SPRITES = 0x1, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_INTRO_DELAY = 0x2, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_SLIDE_BARS_IN = 0x3, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_FADE_STRIP_IN = 0x4, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_SCROLL_DAYS = 0x5, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_HOLD_TARGET = 0x6, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_FADE_OUT = 0x7, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_CHECK_CONDITION_HELP = 0x8, // Provisional name: The phase is inferred from the day-change drawing code
    CLND_DAYCHG_STATE_WAIT_CONDITION_HELP = 0x9, // Provisional name: The phase is inferred from the day-change drawing code
} CalendarDateTransitionState;

typedef struct
{
    u32 state;
    MaestroBlobNode* resource;
    s32 currentValue;
    s32 selectedValue;
    s32 targetValue;
    s32 timer;
    KwlnTask* time25Task;
    KwlnTask* conditionHelpTask;
    HCdvd* archive;
} CalendarTimeChgWork;

/* The `alpha` argument of clndDrawTimeChgLabelUpper / Lower is campD8DrawSprite's alphaCutoff: campD8SetSprite subtracts
 * it (saturating at 0) from the vertex alpha of 255, so 0 draws the tile fully and 255 hides it. A cutoff that falls over
 * the updates fades a label IN, one that rises fades it OUT. */
typedef enum CalendarTimeChangeState
{
    CLND_TIMECHG_STATE_WAIT_ARCHIVE = 0x0, // Provisional name: The label phase is inferred from the draw sequence
    CLND_TIMECHG_STATE_WAIT_SPRITES = 0x1, // Provisional name: The label phase is inferred from the draw sequence
    CLND_TIMECHG_STATE_FADE_IN_LABEL = 0x2, // current label, upper and lower row: cutoff 204, 153, 102, 51, 0 over five updates (vertex alpha 51 .. 255)
    CLND_TIMECHG_STATE_HOLD = 0x3, // Provisional name: The label phase is inferred from the draw sequence
    CLND_TIMECHG_STATE_SLIDE_OUT = 0x4, // Provisional name: The label phase is inferred from the draw sequence
    CLND_TIMECHG_STATE_SLIDE_IN = 0x5, // Provisional name: The label phase is inferred from the draw sequence
    CLND_TIMECHG_STATE_RAMP_LOWER_ROW_ALPHA = 0x6, // target upper row held at cutoff 0, only its lower row ramps: vertex alpha 25 .. 255 by tick 10, held to tick 20
    CLND_TIMECHG_STATE_FINISH = 0x7, // Provisional name: The label phase is inferred from the draw sequence
    CLND_TIMECHG_STATE_FADE_OUT_BEFORE_TIME25 = 0x8, // current label (state 4 is skipped): cutoff 25 .. 255 over ten updates, then state 9 starts the Time25 child
    CLND_TIMECHG_STATE_START_TIME25 = 0x9, // Provisional name: The label phase is inferred from the draw sequence
    CLND_TIMECHG_STATE_WAIT_TIME25 = 0xa, // Provisional name: The label phase is inferred from the draw sequence
    CLND_TIMECHG_STATE_WAIT_CONDITION_HELP = 0xb, // Provisional name: The label phase is inferred from the draw sequence
} CalendarTimeChangeState;

typedef struct
{
    u32 state;
    s32 fadeTimer;
    s32 transitionTimer;
    KwlnTask* tasks[2];
    u8 pad_14[4];
} CalendarTime25ChgWork;

typedef enum CalendarTime25State
{
    CLND_TIME25_STATE_CREATE_ANIMATIONS = 0x0, // Provisional name: The animation phase has not been seen in a trace
    CLND_TIME25_STATE_WAIT_INIT = 0x1, // Provisional name: The animation phase has not been seen in a trace
    CLND_TIME25_STATE_PLAY_FIRST = 0x2, // Provisional name: The animation phase has not been seen in a trace
    CLND_TIME25_STATE_SWITCH = 0x3, // Provisional name: The animation phase has not been seen in a trace
    CLND_TIME25_STATE_PLAY_SECOND = 0x4, // Provisional name: The animation phase has not been seen in a trace
} CalendarTime25State;

typedef struct
{
    u32 state;
    s32 messageIndex;
    s32 timer;
} CalendarConditionHelpWork;

typedef struct
{
    u32 state;
    s32 timer;
    s32 alpha;
    s32 spinPhase; // 0x0c. Phase of the x squash, +10 per frame
    s32 tilt;      // 0x10. Rotation about Z in degrees (constant 40)
} NowLoadingWork;

typedef struct
{
    u32 state;
    s32 month;
    s32 day;
    s32 time;
    void* resource;
} CalendarGojituDayPartsWork;



static inline CalendarPackedPosition clndPackPosition(CalendarPackedPosition* position,
                                                            f32 x,
                                                            f32 y)
{
    position->x = x;
    position->y = y;
    return *position;
}

static inline s16 clndFadeComplement(s16 alpha)
{
    return 0xff - alpha;
}



/* W414 negative: clnd global-store and union probes stayed nd29/object324; no retained change. */
// FUN_00184DB0
KwlnTask* clndCreateDayPartsDrawTask(KwlnTask* parent)
{
    CalendarDayPartsWork* work;
    KwlnTask* task;
    KwlnTask* child;
    CalendarDayPartsPosWork* childWork;
    f32 calendarX;
    work = (CalendarDayPartsWork*)RwCalloc(1, sizeof(CalendarDayPartsWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent,
                          "H_DayPartsDraw",
                          KWLN_PRIO_DAY_PARTS,
                          clndUpdateDayPartsDrawTask,
                          clndDestroyDayPartsDrawTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }

    work->month = clndGetCurrentMonth();
    work->day = clndGetCurrentDay();
    work->time = datGetTime() & 0xff;

    childWork = (CalendarDayPartsPosWork*)RwCalloc(1, sizeof(CalendarDayPartsPosWork), 0x40000);
    if (childWork != NULL)
    {
        child = kwlnTaskCreate(task,
                               "H_DayPartsPos",
                               KWLN_PRIO_DAY_PARTS,
                               clndUpdateDayPartsPosTask,
                               clndDestroyDayPartsPosTask,
                               childWork);
        if (child != NULL)
        {
            childWork->target = 400.0f;
            calendarX = childWork->target;
            childWork->current = 400.0f;
            sClndDayPartsOffsetX = calendarX;
        }
    }

    return task;
}

/* Retail fills the packed position field by field (x, y; the all-zero packs store y first) and stores the
 * slide offset once raw and once negated; days is a separate local because the +1 date is the CSE'd expression. */
/* Update of the day-change screen 'h_DayChgDraw' (states 0..9): loads 'camp/i_date_change01.spr', slides in the bars,
 * scrolls the day strip one day per 15 frames from the source to the target date, then shows the condition help
 * message if the night's update set FLG_CLND_CONDITION_UPDATED and fades out. */
// FUN_00184F00
void* clndUpdateDayChgDrawTask(KwlnTask* task)
{
    CalendarDateTransitionWork* work;
    CalendarPackedPosition position;
    s16 frame;
    s16 alpha;
    s32 days;
    f32 wave;

    work = (CalendarDateTransitionWork*)task->workData;
    switch (work->state)
    {
        case CLND_DAYCHG_STATE_LOAD_SPRITES:
            work->resource = campD8LoadSpritePack("camp/i_date_change01.spr");
            work->state = 1;
            break;

        case CLND_DAYCHG_STATE_WAIT_SPRITES:
            if (campD8IsSpritePackLoaded(work->resource) == 1)
            {
                work->frame = 0;
                work->currentMonth = work->sourceMonth;
                work->currentDay = work->sourceDay;
                work->state = 2;
            }
            break;

        case CLND_DAYCHG_STATE_INTRO_DELAY:
            work->frame++;
            if (work->frame > 60)
            {
                work->frame = 0;
                work->state = 3;
            }
            break;

        case CLND_DAYCHG_STATE_SLIDE_BARS_IN:
            position.x = 0.0f;
            position.y = (-80.0f * (f32)(30 - work->frame)) / 30.0f;
            clndDrawDayChgTopBar(work->resource, position, 0);
            position.x = 0.0f;
            position.y = (80.0f * (f32)(30 - work->frame)) / 30.0f;
            clndDrawDayChgBottomBar(work->resource, position, 0);
            work->frame++;
            if (work->frame == 30)
            {
                work->frame = 0;
                work->state = 4;
            }
            break;

        case CLND_DAYCHG_STATE_FADE_STRIP_IN:
            work->frame++;
            if (work->frame < 15)
            {
                position.x = 0.0f;
                position.y = ((15 - work->frame) * 20) / 15;
                position.y = -position.y;
                alpha = ((15 - work->frame) * 0xff) / 15;
            }
            else
            {
                position.x = 0.0f;
                position.y = 0.0f;
                position.y = -position.y;
                alpha = 0;
            }
            clndDrawDayChgYearAndMonth(work->resource, position, alpha, work->currentMonth);
            clndDrawDayChgTodayMarker(work->resource, position, alpha, work->currentMonth);
            alpha = ((60 - work->frame) * 0xff) / 60;
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgDayStrip(work->resource, position, alpha, work->currentMonth, work->sourceDay);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgStripFrame(work->resource, position, alpha);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgTopBar(work->resource, position, 0);
            clndDrawDayChgBottomBar(work->resource, position, 0);
            if (work->frame == 60)
            {
                work->frame = 0;
                work->state = 5;
            }
            break;

        case CLND_DAYCHG_STATE_SCROLL_DAYS:
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgYearAndMonth(work->resource, position, 0, work->currentMonth);
            frame = work->frame;
            if (frame < 10)
            {
                clndDrawDayChgTodayMarker(work->resource, position, 0, work->currentMonth);
            }
            else
            {
                switch (frame)
                {
                    case 11: position.y = 1.0f; break;
                    case 12: position.y = 3.0f; break;
                    case 13: position.y = 4.0f; break;
                    case 14: position.y = 5.0f; break;
                    case 15: position.y = 2.0f; break;
                    default: position.y = 0.0f; break;
                }
                clndDrawDayChgTodayMarker(work->resource, position, 0, work->currentMonth);
            }
            work->frame++;
            wave = sinf((3.1415927f * (f32)((work->frame * 0x5a) / 15)) / 180.0f);
            position.x = 87.0f * wave;
            position.x = -position.x;
            position.y = 0.0f;
            clndDrawDayChgDayStrip(work->resource, position, 0, work->currentMonth, work->currentDay);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgStripFrame(work->resource, position, 0);
            clndDrawDayChgTopBar(work->resource, position, 0);
            clndDrawDayChgBottomBar(work->resource, position, 0);
            if (work->frame == 15)
            {
                days = clndGetDaysSinceStartFromDate(work->currentMonth, work->currentDay);
                if (days + 1 == clndGetDaysSinceStartFromDate(work->targetMonth, work->targetDay))
                {
                    work->frame = 0;
                    work->state = 6;
                }
                else
                {
                    work->currentMonth = clndGetMonthFromDaysSinceApr5(days + 1);
                    work->currentDay = clndGetDayOfMonthFromDaysSinceApr5(days + 1);
                    work->frame = 0;
                }
            }
            break;

        case CLND_DAYCHG_STATE_HOLD_TARGET:
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgYearAndMonth(work->resource, position, 0, work->targetMonth);
            clndDrawDayChgTodayMarker(work->resource, position, 0, work->targetMonth);
            clndDrawDayChgDayStrip(work->resource, position, 0, work->targetMonth, work->targetDay);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgStripFrame(work->resource, position, 0);
            clndDrawDayChgTopBar(work->resource, position, 0);
            clndDrawDayChgBottomBar(work->resource, position, 0);
            work->frame++;
            if (work->frame == 20)
            {
                work->frame = 0;
                work->state = 8;
            }
            break;

        case CLND_DAYCHG_STATE_CHECK_CONDITION_HELP:
            if (datGetFlag(FLG_CLND_CONDITION_UPDATED) != 0)
            {
                work->conditionHelpTask = clndCreateConditionHelpDrawTask(task);
                work->state = 9;
                datSetFlag(FLG_CLND_CONDITION_UPDATED, 0);
            }
            else
            {
                work->state = 7;
            }
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgYearAndMonth(work->resource, position, 0, work->targetMonth);
            clndDrawDayChgTodayMarker(work->resource, position, 0, work->targetMonth);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgDayStrip(work->resource, position, 0, work->targetMonth, work->targetDay);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgStripFrame(work->resource, position, 0);
            clndDrawDayChgTopBar(work->resource, position, 0);
            clndDrawDayChgBottomBar(work->resource, position, 0);
            break;

        case CLND_DAYCHG_STATE_WAIT_CONDITION_HELP:
            if (kwlnTaskGetState(work->conditionHelpTask) == KWLNTASK_STATE_DESTROY)
            {
                work->state = 7;
            }
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgYearAndMonth(work->resource, position, 0, work->targetMonth);
            clndDrawDayChgTodayMarker(work->resource, position, 0, work->targetMonth);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgDayStrip(work->resource, position, 0, work->targetMonth, work->targetDay);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgStripFrame(work->resource, position, 0);
            clndDrawDayChgTopBar(work->resource, position, 0);
            clndDrawDayChgBottomBar(work->resource, position, 0);
            break;

        case CLND_DAYCHG_STATE_FADE_OUT:
            work->frame++;
            alpha = (work->frame * 0xff) / 15;
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgYearAndMonth(work->resource, position, alpha, work->targetMonth);
            clndDrawDayChgTodayMarker(work->resource, position, alpha, work->targetMonth);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgDayStrip(work->resource, position, alpha, work->targetMonth, work->targetDay);
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawDayChgStripFrame(work->resource, position, alpha);
            clndDrawDayChgTopBar(work->resource, position, alpha);
            clndDrawDayChgBottomBar(work->resource, position, alpha);
            if (work->frame == 15)
            {
                return KWLNTASK_STOP;
            }
            break;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_00185830
void clndDestroyDayChgDrawTask(KwlnTask* task)
{
    CalendarDateTransitionWork* work;

    work = (CalendarDateTransitionWork*)task->workData;
    if (work->resource != NULL)
    {
        campD8FreeSpritePack(work->resource);
        work->resource = NULL;
    }
    RwFree(work);
}

/* Creates the day-change task 'h_DayChgDraw' for a source and target date and selects the HFADE_TRANSITION2 fade type. */
// FUN_00185880
KwlnTask* clndCreateDayChgDrawTask(KwlnTask* parent,
                        s16 sourceMonth,
                        s16 sourceDay,
                        s16 targetMonth,
                        s16 targetDay)
{
    KwlnTask* task;
    CalendarDateTransitionWork* work;

    work = RwCalloc(1, sizeof(CalendarDateTransitionWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent,
                          "h_DayChgDraw",
                          KWLN_PRIO_ETC_DRAW_PLUS_1,
                          clndUpdateDayChgDrawTask,
                          clndDestroyDayChgDrawTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }

    work->sourceMonth = sourceMonth;
    work->sourceDay = sourceDay;
    work->targetMonth = targetMonth;
    work->targetDay = targetDay;
    H_Fade_SetType(HFADE_TRANSITION2);
    return task;
}

/* Expanded four times in 00185980 and once in 00185ae0: depth-50 signed-alpha date header draws.
 * The depth-48 background and unsigned-alpha holiday overlays use different calls. */
static inline void clndDrawDateHeaderTile(void* parent, MaestroBlobNode* atlas, s32 frame,
                                         const CalendarPackedPosition* position, s16 alpha)
{
    campD8DrawSprite(parent, atlas, frame, position->x, position->y, alpha, 50.0f);
}

#pragma push
/* measured: opt_common_subs off keeps the signed halfword month test and later tile-index calculation separate
 * (13 edit instructions with common subexpressions on, 0 with them off). */
#pragma opt_common_subs off
// FUN_00185980
void clndDrawDayChgYearAndMonth(void* resource, CalendarPackedPosition position, s16 alpha, s16 month)
{
    /* Retail forwards the inherited $s0 in the unused first draw argument. */
    void* unused;
    CalendarPackedPosition banner;
    CalendarPackedPosition tile;
    f32 y;
    s32 signedMonth;

    y = position.y;
    banner.x = position.x + 289.0f;
    banner.y = y + 112.0f;
    if (month < 4)
    {
        clndDrawDateHeaderTile(unused, resource, 0x50, &banner, alpha);
    }
    else
    {
        clndDrawDateHeaderTile(unused, resource, 0x4f, &banner, alpha);
    }
    tile.x = position.x + 251.0f;
    tile.y = y + 131.0f;
    signedMonth = month;
    clndDrawDateHeaderTile(unused, resource, signedMonth - 1, &tile, alpha);
    tile.y = y + 163.0f;
    clndDrawDateHeaderTile(unused, resource, signedMonth + 0xb, &tile, alpha);
}
#pragma pop

// FUN_00185AE0
void clndDrawDayChgTodayMarker(void* resource, CalendarPackedPosition position, s16 alpha, s16 day)
{
    CalendarPackedPosition tile;

    (void)day;
    tile.x = position.x + 305.0f;
    tile.y = position.y + 188.0f;
    clndDrawDateHeaderTile(resource, resource, 0x4e, &tile, alpha);
}

/* measured: clndDrawDayChgDayStrip 5 -> 0 edit instructions with opt_dead_assignments off + opt_pulloutconstants off together (alone: 18 / 5); the 0xff of the fade complement is loaded after the argument conversion, as retail. No dead store is kept by this pair. */
#pragma push
#pragma opt_dead_assignments off
#pragma opt_pulloutconstants off
// FUN_00185B40
void clndDrawDayChgDayStrip(void* resource, CalendarPackedPosition position, s16 alpha, s16 month, s16 day)
{
    /* Seven-day strip. unused is retail's uninitialised saved register $s7 (passed as the first argument of every draw call) and tile
     * keeps $s3 for weekdays above 6 (the switch has no default); alpha is the halfword spilled to 0xE6($sp); the column x is
     * 0.0f + base + 87.0f * column (adda.s with 0.0f, then madd.s). */
    void* unused;
    s32 today;
    s32 date;
    s16 column;
    s32 inverse;
    u32 cellAlpha;
    s32 dayOfMonth;
    s32 tile;
    u8 red;
    u8 green;
    u8 blue;
    f32 posY;
    f32 baseX;
    f32 baseY;
    f32 x;
    f32 y;

    posY = position.y;
    H_Maestro_DrawFilledRect(49.0f, 0xffffff00U, 627.0f, 190.0f, 30, 30);
    H_Maestro_DrawFilledRect(49.0f, 0xffffff00U, 0.0f, 190.0f, 21, 30);
    today = clndGetDaysSinceStartFromDate(month, day);
    date = today - 3;
    column = 0;
    inverse = 0xff - alpha;
    baseX = 17.0f + position.x;
    baseY = 213.0f + posY;
    while (column < 8)
    {
        if (column == 3)
        {
            cellAlpha = alpha;
        }
        else
        {
            cellAlpha = clndFadeComplement(inverse);
        }
        if (date >= 0)
        {
            x = baseX + 87.0f * column + 0.0f;
            dayOfMonth = clndGetDayOfMonthFromDaysSinceApr5(date);
            if (date == today)
            {
                if (clndIsHolidayOrSundayAt(date) != 0)
                {
                    red = 0xff;
                    green = 0xa2;
                    blue = 0xba;
                }
                else
                {
                    switch (clndGetWeekDay(date))
                    {
                        case CALENDAR_DAY_SATURDAY:
                            red = 0xa8;
                            green = 0xaa;
                            blue = 0xff;
                            break;
                        default:
                            red = 0xff;
                            green = 0xff;
                            blue = 0xff;
                            break;
                    }
                }
            }
            else
            {
                if (clndIsHolidayOrSundayAt(date) != 0)
                {
                    red = 0x88;
                    green = 0x5c;
                    blue = 0x62;
                }
                else
                {
                    switch (clndGetWeekDay(date))
                    {
                        case CALENDAR_DAY_SATURDAY:
                            red = 0x5c;
                            green = 0x72;
                            blue = 0x88;
                            break;
                        default:
                            red = 0x58;
                            green = 0x64;
                            blue = 0x6a;
                            break;
                    }
                }
            }
            if (dayOfMonth >= 10)
            {
                y = 10.0f + baseY;
                campD8DrawSpriteTinted(unused, resource, dayOfMonth / 10 + 0x18, 10.0f + x, y, cellAlpha, red, green, blue, 50.0f);
                campD8DrawSpriteTinted(unused, resource, dayOfMonth % 10 + 0x18, 39.0f + x, y, cellAlpha, red, green, blue, 50.0f);
            }
            else
            {
                campD8DrawSpriteTinted(unused, resource, dayOfMonth + 0x18, 25.0f + x, 10.0f + baseY, cellAlpha, red, green, blue, 50.0f);
            }
            switch (clndGetWeekDay(date))
            {
                case CALENDAR_DAY_SUNDAY: tile = 0x28; break;
                case CALENDAR_DAY_MONDAY: tile = 0x22; break;
                case CALENDAR_DAY_TUESDAY: tile = 0x23; break;
                case CALENDAR_DAY_WEDNESDAY: tile = 0x24; break;
                case CALENDAR_DAY_THURSDAY: tile = 0x25; break;
                case CALENDAR_DAY_FRIDAY: tile = 0x26; break;
                case CALENDAR_DAY_SATURDAY: tile = 0x27; break;
            }
            campD8DrawSpriteTinted(unused, resource, tile, 17.0f + x, 45.0f + baseY, cellAlpha, red, green, blue, 50.0f);
            campD8DrawSpriteTinted(unused, resource, clndGetMoonPhase(date) + 0x2f, 25.0f + x, 59.0f + baseY, cellAlpha, 0xff, 0xff, 0xff, 50.0f);
        }
        date++;
        column++;
    }
}
#pragma pop

#pragma push
/* Removing this worsens clndDrawDayChgStripFrame (nd29 -> nd37) - measured W161. */
#pragma opt_common_subs off
/* W357 measured opt_propagation off: without nd24/object172, with nd0/object172; window 176; retained. */
#pragma opt_propagation off
// Provisional name: runev2p-kjs: clndDrawDayChgStripFrame patched to ret leaves all 22 shots (flips 1256-1344) identical: the strip's first call is at flip 1263 and the screen is a black fade during the window
// FUN_00186050
void clndDrawDayChgStripFrame(void* resource, CalendarPackedPosition position, s16 alpha)
{
    f32 y;
    f32 x;
    void* unused;

    y = position.y;
    campD8DrawSprite(unused, resource, 0x2b, position.x, y, alpha, 48.0f);
    x = position.x + 449.0f;
    campD8DrawSprite(unused, resource, 0x2c, x, y, alpha, 48.0f);
}
#pragma pop

#pragma opt_propagation reset
// FUN_00186100
void clndDrawDayChgTopBar(void* resource, CalendarPackedPosition position, s16 alpha)
{
    f32 x;
    f32 y;

    y = position.y;
    x = position.x;
    campD8DrawSprite(resource, resource, 0x29, x, y, alpha, 48.0f);
}

// FUN_00186140
void clndDrawDayChgBottomBar(void* resource, CalendarPackedPosition position, s16 alpha)
{
    f32 x;
    f32 y;

    y = position.y + 404.0f;
    x = position.x;
    campD8DrawSprite(resource, resource, 0x2a, x, y, alpha, 48.0f);
}
/* Update of 'h_TimeChgDraw' (states 0..0xb): loads camp/time_chg.pak, shows the time-of-day labels sliding from the
 * current to the target slot (including the condition-help task after the early morning and the Time25 task for the
 * Dark Hour) and stops. The label helpers' alpha is a cutoff subtracted from the vertex alpha (see CalendarTimeChangeState):
 * state 2 fades the current label in, state 8 fades it out before the Time25 child starts, and state 6 ramps one lower
 * row; the lower crops of the US time_chg.pak are fully transparent, so nothing of it is visible there. */
// FUN_00186190
void* clndUpdateTimeChgDrawTask(KwlnTask* task)
{
    CalendarTimeChgWork* work;
    CalendarPackedPosition position;
    u32 archiveEntry;
    void* source;
    s16 alpha;
    work = task->workData;
    switch (work->state)
    {
        case CLND_TIMECHG_STATE_WAIT_ARCHIVE:
            if (H_Cdvd_IsFileLoaded(work->archive))
            {
                source = H_Cdvd_ArchiveGetFile(work->archive, 0, &archiveEntry);
                work->resource = campD8LoadSpritePackFromMemory(source);
                work->state = 1;
            }
            break;

        case CLND_TIMECHG_STATE_WAIT_SPRITES:
            if (campD8IsSpritePackLoaded(&work->resource->state) == true)
            {
                work->timer = 0;
                work->selectedValue = work->currentValue;
                work->state = 2;
            }
            break;

        case CLND_TIMECHG_STATE_FADE_IN_LABEL:
            ++work->timer;
            position.y = 0.0f;
            position.x = 0.0f;
            alpha = ((5 - work->timer) * 0xff) / 5;
            clndDrawTimeChgLabelUpper(work->resource, position,
                          alpha, (s16)work->selectedValue);
            clndDrawTimeChgLabelLower(work->resource, position,
                          alpha, (s16)work->selectedValue);
            if (work->timer == 5)
            {
                work->timer = 0;
                work->state = 3;
            }
            break;

        case CLND_TIMECHG_STATE_HOLD:
            ++work->timer;
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawTimeChgLabelUpper(work->resource, position,
                          0, (s16)work->selectedValue);
            clndDrawTimeChgLabelLower(work->resource, position,
                          0, (s16)work->selectedValue);
            if (work->timer == 5)
            {
                work->timer = 0;
                work->state = 4;
                if (work->targetValue == 8)
                {
                    work->state = 8;
                }
            }
            break;
        case CLND_TIMECHG_STATE_WAIT_CONDITION_HELP:
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawTimeChgLabelUpper(work->resource, position,
                          0, (s16)work->selectedValue);
            clndDrawTimeChgLabelLower(work->resource, position,
                          0, (s16)work->selectedValue);
            if (kwlnTaskGetState(work->conditionHelpTask) == KWLNTASK_STATE_DESTROY)
            {
                work->timer = 0;
                if (work->selectedValue == work->targetValue)
                {
                    work->state = 7;
                }
                else
                {
                    work->state = 3;
                }
            }
            break;

        case CLND_TIMECHG_STATE_SLIDE_OUT:
        {
            f32 motion;
            ++work->timer;
            motion = sinf((3.1415927f * (f32)((work->timer * 0x5a) / 10)) / 180.0f);
            motion *= 300.0f;
            clndPackPosition(&position, motion, 0.0f);
            alpha = (work->timer * 0xff) / 10;
            clndDrawTimeChgLabelUpper(work->resource,
                          position,
                          alpha,
                          (s16)work->selectedValue);
            clndDrawTimeChgLabelLower(work->resource,
                          position,
                          alpha,
                          (s16)work->selectedValue);
            if (work->timer == 10)
            {
                work->selectedValue = work->targetValue;
                work->timer = 0;
                work->state = 5;
            }
            break;
        }

        case CLND_TIMECHG_STATE_SLIDE_IN:
        {
            f32 motion;
            s32 timer;
            timer = ++work->timer;
            /* Stage the fixed Y before computing the slide (001864D8).
             * Packing the final position also writes Y (00186564). */
            position.y = 0.0f;
            timer = 10 - timer;
            alpha = (timer * 0xff) / 10;
            motion = sinf((3.1415927f * (f32)((timer * 0x5a) / 10)) / 180.0f);
            motion *= -300.0f;
            clndPackPosition(&position, motion, 0.0f);
            clndDrawTimeChgLabelUpper(work->resource,
                          position,
                          alpha,
                          (s16)work->selectedValue);
            if (work->timer == 10)
            {
                work->timer = 0;
                work->state = 6;
            }
            break;
        }

        case CLND_TIMECHG_STATE_RAMP_LOWER_ROW_ALPHA:
            ++work->timer;
            position.y = 0.0f;
            position.x = 0.0f;
            clndDrawTimeChgLabelUpper(work->resource, position,
                          0, (s16)work->selectedValue);
            if (work->timer < 10)
            {
                alpha = 0xff - (s16)((work->timer * 0xff) / 10);
                clndDrawTimeChgLabelLower(work->resource,
                              position,
                              alpha,
                              (s16)work->selectedValue);
            }
            else
            {
                clndDrawTimeChgLabelLower(work->resource,
                              position,
                              0,
                              (s16)work->selectedValue);
            }
            if (work->timer == 20)
            {
                work->timer = 0;
                if (work->selectedValue == work->targetValue)
                {
                    work->state = 7;
                }
                else
                {
                    work->state = 3;
                }
                if (work->selectedValue == 1 && datGetFlag(FLG_CLND_CONDITION_UPDATED))
                {
                    work->conditionHelpTask = clndCreateConditionHelpDrawTask(task);
                    work->state = 0xb;
                }
            }
            break;

        case CLND_TIMECHG_STATE_FINISH:
        {
            f32 motion;
            ++work->timer;
            motion = sinf((3.1415927f * (f32)((work->timer * 0x5a) / 5)) / 180.0f);
            motion *= 183.33333f;
            position.x = motion;
            motion = sinf((3.1415927f * (f32)((work->timer * 0x5a) / 5)) / 180.0f);
            motion *= -63.333332f;
            position.y = motion;
            alpha = (work->timer * 0xff) / 5;
            clndDrawTimeChgLabelUpper(work->resource,
                          position,
                          alpha,
                          (s16)work->selectedValue);
            clndDrawTimeChgLabelLower(work->resource,
                          position,
                          alpha,
                          (s16)work->selectedValue);
            if (work->timer == 5)
            {
                return KWLNTASK_STOP;
            }
            break;
        }

        case CLND_TIMECHG_STATE_FADE_OUT_BEFORE_TIME25:
            ++work->timer;
            position.y = 0.0f;
            position.x = 0.0f;
            alpha = (work->timer * 0xff) / 10;
            clndDrawTimeChgLabelUpper(work->resource, position,
                          alpha, (s16)work->selectedValue);
            clndDrawTimeChgLabelLower(work->resource, position,
                          alpha, (s16)work->selectedValue);
            if (work->timer == 10)
            {
                work->timer = 0;
                work->state = 9;
            }
            break;

        case CLND_TIMECHG_STATE_START_TIME25:
            work->time25Task = clndCreateTime25ChgDrawTask(task);
            work->state = 10;
            break;

        case CLND_TIMECHG_STATE_WAIT_TIME25:
            if (kwlnTaskGetState(work->time25Task) == KWLNTASK_STATE_DESTROY)
            {
                return KWLNTASK_STOP;
            }
            break;

    }
    return KWLNTASK_CONTINUE;
}

// FUN_001868F0
void clndDestroyTimeChgDrawTask(KwlnTask* task)
{
    CalendarTimeChgWork* work;

    work = (CalendarTimeChgWork*)task->workData;
    if (work->resource != NULL)
    {
        campD8FreeSpritePack(work->resource);
        work->resource = NULL;
    }
    if (work->archive != NULL)
    {
        H_Cdvd_Destroy(work->archive);
        work->archive = NULL;
    }
    RwFree(work);
}

/* Creates the 'h_TimeChgDraw' task between two time slots and requests camp/time_chg.pak. */
// FUN_00186960
KwlnTask* clndCreateTimeChgDrawTask(KwlnTask* parent, s32 currentValue, s32 targetValue)
{
    KwlnTask* task;
    CalendarTimeChgWork* work;

    work = RwCalloc(1, sizeof(CalendarTimeChgWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent,
                          "h_TimeChgDraw",
                          KWLN_PRIO_ETC_DRAW,
                          clndUpdateTimeChgDrawTask,
                          clndDestroyTimeChgDrawTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }
    work->currentValue = currentValue;
    work->targetValue = targetValue;
    work->archive = H_Cdvd_Request("camp/time_chg.pak", 1);
    return task;
}

/* Draws the upper label row of the time-change animation for a slot: one tile per slot, a shared tile on holidays for
 * slots 2..5. */
// FUN_00186A40
void clndDrawTimeChgLabelUpper(MaestroBlobNode* resource, CalendarPackedPosition position, u32 alpha, s16 selection)
{
    void* unused;
    s32 tile;
    f32 x;
    f32 y;

    x = position.x + 207.0f;
    y = position.y + 183.0f;
    tile = 0;
    if (clndIsHolidayOrSunday() == true &&
        (selection == CALENDAR_TIME_MORNING || selection == CALENDAR_TIME_LUNCH || selection == CALENDAR_TIME_AFTERNOON || selection == CALENDAR_TIME_AFTER_SCHOOL))
    {
        tile = 7;
    }
    else
    {
        switch (selection)
        {
            case CALENDAR_TIME_EARLY_MORNING: tile = 0; break;
            case CALENDAR_TIME_MORNING: tile = 1; break;
            case CALENDAR_TIME_LUNCH: tile = 2; break;
            case CALENDAR_TIME_AFTERNOON: tile = 3; break;
            case CALENDAR_TIME_AFTER_SCHOOL: tile = 4; break;
            case CALENDAR_TIME_EVENING: tile = 5; break;
            case CALENDAR_TIME_SOUCHOU:
            case CALENDAR_TIME_LATE_NIGHT: tile = 6; break;
            case CALENDAR_TIME_DARK_HOUR: tile = 8; break;
            default: break;
        }
    }
    campD8DrawSprite(unused, resource, tile, x, y, alpha & 0xff, 50.0f);
}

/* W422 MATCH: declaration order `void* unused; s32 tile;` fixed every s0/s1 role row; campD8DrawSprite((u32)unused, resource, tile, x, y, alpha, depth) forced retail coordinate-before-alpha evaluation. fndiff was zero-row at nd9 while verify's owned_relocation_diffs exposed the switch's own jump table. Case map [1,2,3,4,5,6,0,7,8], with case 0/case 7 falling through at tile 0x10 and case 8 at tile 0x12, matched that table; naive [6,0..5,7,8] changed the body (first diffs 196-268, nd16), while the working map did not. Final nd0/object384/window384. */
// FUN_00186BD0
void clndDrawTimeChgLabelLower(MaestroBlobNode* resource, CalendarPackedPosition position, u32 alpha, s16 selection)
{
    void* unused;
    s32 tile;

    if (alpha == 0xff)
    {
        return;
    }
    tile = 0;
    if (clndIsHolidayOrSunday() == true &&
        (selection == CALENDAR_TIME_MORNING || selection == CALENDAR_TIME_LUNCH || selection == CALENDAR_TIME_AFTERNOON || selection == CALENDAR_TIME_AFTER_SCHOOL))
    {
        tile = 0x11;
    }
    else
    {
    switch (selection)
    {
        case CALENDAR_TIME_EARLY_MORNING: tile = 0xa; break;
        case CALENDAR_TIME_MORNING: tile = 0xb; break;
        case CALENDAR_TIME_LUNCH: tile = 0xc; break;
        case CALENDAR_TIME_AFTERNOON: tile = 0xd; break;
        case CALENDAR_TIME_AFTER_SCHOOL: tile = 0xe; break;
        case CALENDAR_TIME_EVENING: tile = 0xf; break;
        case CALENDAR_TIME_SOUCHOU:
        case CALENDAR_TIME_LATE_NIGHT: tile = 0x10; break;
        case CALENDAR_TIME_DARK_HOUR: tile = 0x12; break;
        default: break;
    }
    }
    campD8DrawSprite(unused, resource, tile, position.x + 207.0f, position.y + 211.0f, alpha & 0xff, 50.0f);
}

/* Update of 'h_Time25ChgDraw' (the Dark Hour transition): loads two maestro animations camp/if_t25_5a / 5b, fades the
 * first in, fades the screen out around frame 20, plays the sound EVE_138 at frame 25, then shows the second and
 * stops when it finishes. */
// FUN_00186D50
void* clndUpdateTime25ChgDrawTask(KwlnTask* task)
{
    CalendarTime25ChgWork* work;
    s32 initialized;
    KwlnTask** entry;
    s32 i;

    work = (CalendarTime25ChgWork*)task->workData;
    switch (work->state)
    {
        case CLND_TIME25_STATE_CREATE_ANIMATIONS:
            work->tasks[0] = H_Maestro_CreateTask(NULL, 0x1cd2, "camp/if_t25_5a.anm");
            work->tasks[1] = H_Maestro_CreateTask(NULL, 0x1cd2, "camp/if_t25_5b.anm");
            work->state = 1;
            break;

        case CLND_TIME25_STATE_WAIT_INIT:
            initialized = 1;
            for (i = 0; i < 2; i++)
            {
                entry = &work->tasks[i];
                if (!H_Maestro_FinishedInit(*entry))
                {
                    initialized = 0;
                }
            }
            if (initialized)
            {
                H_Maestro_SetHoldAtEnd(work->tasks[0], 1);
                H_Maestro_RequestDraw(work->tasks[0]);
                work->transitionTimer = 0;
                H_Maestro_SetAlphaMult(work->tasks[0], 0.0f);
                work->fadeTimer = 0;
                work->state = 2;
            }
            break;

        case CLND_TIME25_STATE_PLAY_FIRST:
            work->transitionTimer++;
            if (work->transitionTimer == 0x19)
            {
                H_Snd_PlayFile(3, "SOUND2/EVENT/EVE_138.ADX");
            }
            if (work->transitionTimer == 0x14 && H_Fade_IsHolding() == 0)
            {
                H_Fade_FadeOut();
                H_Fade_SetType(HFADE_TRANSITION2);
            }
            if (work->fadeTimer != 0x14)
            {
                work->fadeTimer++;
            }
            H_Maestro_SetAlphaMult(work->tasks[0],
                                   (f32)work->fadeTimer / 20.0f);
            if (H_Maestro_IsAnimationFinished(work->tasks[0]))
            {
                work->state = 3;
            }
            break;

        case CLND_TIME25_STATE_SWITCH:
            if (H_Maestro_FinishedInit(work->tasks[1]))
            {
                H_Fade_SetType(HFADE_DAY);
                H_Fade_SetDuration(0x28);
                if (work->tasks[0] != NULL)
                {
                    kwlnTaskDestroyWithHierarchy(work->tasks[0]);
                    work->tasks[0] = NULL;
                }
                H_Maestro_RequestDraw(work->tasks[1]);
                work->fadeTimer = 0;
                work->state = 4;
            }
            break;

        case CLND_TIME25_STATE_PLAY_SECOND:
            work->fadeTimer++;
            if (work->fadeTimer > 40 && work->fadeTimer < 140)
            {
                H_Maestro_SetAlphaMult(work->tasks[1],
                                       (100.0f - (f32)work->fadeTimer) / 100.0f);
            }
            if (kwlnTaskGetState(work->tasks[1]) == KWLNTASK_STATE_DESTROY)
            {
                work->tasks[1] = NULL;
                H_Snd_StopChannelNow(HSND_CHANNEL_EVENT_ADX, 0);
                return KWLNTASK_STOP;
            }
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00187050
void clndDestroyTime25ChgDrawTask(KwlnTask* task)
{
    CalendarTime25ChgWork* work;
    KwlnTask** child;
    s32 i;

    work = (CalendarTime25ChgWork*)task->workData;
    for (i = 0; i < 2; i++)
    {
        child = &work->tasks[0] + i;
        if (*child != NULL)
        {
            kwlnTaskDestroyWithHierarchy(*child);
            *child = NULL;
        }
    }
    RwFree(work);
}

// FUN_001870E0
KwlnTask* clndCreateTime25ChgDrawTask(KwlnTask* parent)
{
    CalendarTime25ChgWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CalendarTime25ChgWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    H_Snd_StopBgm();
    task = kwlnTaskCreate(parent,
                          "h_Time25ChgDraw",
                          KWLN_PRIO_ETC_DRAW_PLUS_1,
                          clndUpdateTime25ChgDrawTask,
                          clndDestroyTime25ChgDrawTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }
    datSetFlag(FLG_TIME25_FADE_PENDING, true);
    return task;
}

/* Update of 'h_ConditionHelpDraw': picks the message index (0..12) of the highest condition-help flag set, clears all
 * those flags and shows the matching sConditionMessages line for 90 frames with a fade in and out. */
// FUN_001871A0
void* clndUpdateConditionHelpDrawTask(KwlnTask* task)
{
    CalendarConditionHelpWork* work;
    u32 color;

    work = (CalendarConditionHelpWork*)task->workData;
    switch (work->state)
    {
    case 0:
        work->messageIndex = -1;
        if (datGetFlag(FLG_COND_HELP_SICK_TO_GOOD) != 0)
            work->messageIndex = 0;
        if (datGetFlag(FLG_COND_HELP_STAY_SICK) != 0)
            work->messageIndex = 1;
        if (datGetFlag(FLG_COND_HELP_TIRED_TO_SICK) != 0)
            work->messageIndex = 2;
        if (datGetFlag(FLG_COND_HELP_SCHEDULED_SICK) != 0)
            work->messageIndex = 3;
        if (datGetFlag(FLG_COND_HELP_SCHEDULED_TIRED) != 0)
            work->messageIndex = 4;
        if (datGetFlag(FLG_COND_HELP_TIRED_TO_GOOD) != 0)
            work->messageIndex = 5;
        if (datGetFlag(FLG_HERO_FORCE_GREAT) != 0)
            work->messageIndex = 6;
        if (datGetFlag(FLG_COND_HELP_GOOD_TO_GREAT) != 0)
            work->messageIndex = 7;
        if (datGetFlag(FLG_COND_HELP_GREAT_TO_GOOD) != 0)
            work->messageIndex = 8;
        if (datGetFlag(FLG_COND_HELP_STAY_TIRED) != 0)
            work->messageIndex = 9;
        if (datGetFlag(FLG_COND_HELP_SICK_CURED) != 0)
            work->messageIndex = 10;
        if (datGetFlag(FLG_COND_HELP_TIRED_CURED) != 0)
            work->messageIndex = 11;
        if (datGetFlag(FLG_COND_HELP_SICK_RECOVERY_BONUS) != 0)
            work->messageIndex = 12;

        datSetFlag(FLG_COND_HELP_SICK_TO_GOOD, false);
        datSetFlag(FLG_COND_HELP_STAY_SICK, false);
        datSetFlag(FLG_COND_HELP_TIRED_TO_SICK, false);
        datSetFlag(FLG_COND_HELP_SCHEDULED_SICK, false);
        datSetFlag(FLG_COND_HELP_SCHEDULED_TIRED, false);
        datSetFlag(FLG_COND_HELP_TIRED_TO_GOOD, false);
        datSetFlag(FLG_HERO_FORCE_GREAT, false);
        datSetFlag(FLG_COND_HELP_GOOD_TO_GREAT, false);
        datSetFlag(FLG_COND_HELP_GREAT_TO_GOOD, false);
        datSetFlag(FLG_COND_HELP_STAY_TIRED, false);
        datSetFlag(FLG_COND_HELP_SICK_CURED, false);
        datSetFlag(FLG_COND_HELP_TIRED_CURED, false);
        datSetFlag(FLG_COND_HELP_SICK_RECOVERY_BONUS, false);

        if (work->messageIndex == -1)
            return KWLNTASK_STOP;
        work->state = 1;
        break;
    case 1:
        if (work->timer < 10)
            color = (u32)((work->timer * 0xff) / 10);
        else if (work->timer > 0x50)
            color = (u32)(((0x5a - work->timer) * 0xff) / 10);
        else
            color = 0xff;

        frFontDrawText(0x140,
                      0x17c,
                      0.0f,
                      color | 0xffffff00,
                      6,
                      1,
                      sConditionMessages[work->messageIndex],
                      FRFONT_ALIGN_CENTER_X | FRFONT_ALIGN_MIDDLE,
                      0);
        work->timer++;
        if (work->timer >= 0x5a)
            return KWLNTASK_STOP;
        break;
    default:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00187520
void clndDestroyConditionHelpDrawTask(KwlnTask* task)
{
    RwFree(task->workData);
}
// FUN_00187550
KwlnTask* clndCreateConditionHelpDrawTask(KwlnTask* parent)
{
    CalendarConditionHelpWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CalendarConditionHelpWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent,
                          "h_ConditionHelpDraw",
                          KWLN_PRIO_ETC_DRAW_PLUS_2,
                          clndUpdateConditionHelpDrawTask,
                          clndDestroyConditionHelpDrawTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }
    return task;
}

/* measured: nowLoadingDrawIcon nd 1010 -> 0 with opt_loop_invariants on (the 180/-180/360 constants and the vertex-fill constants are
 * hoisted before their loops, as retail). Retail's sin/cos are the inlined Horner polynomials (adda.s/madd.s on the .sdata
 * coefficients), not calls. Both angle wrap loops test `!kwlnDegreesWithinHalfTurn(x)` (Kernel/Kwln/kwln.h): retail materialises the
 * half-turn compare as a 0/1 value, flips it with `xori $v0,$v0,1` and branches with `bnez` to the `< -180.0f` arm, which only the shared
 * boolean-returning inline reproduces; campD8SetSprite (h_cutin.c) wraps its angle through the same helper. */
#pragma push
#pragma opt_loop_invariants on
/* Draws the NOW LOADING icon: a blue quad in the bottom-right corner, rotated about Z by its first argument (the
 * update task passes the constant tilt 40) and squeezed in x by the cosine of its second (the spin phase, +10 per
 * frame). */
// FUN_001875F0
void nowLoadingDrawIcon(s32 tilt, s32 spinPhase, s32 alpha)
{
    RwCamera* camera;
    RwMatrix* matrix;
    RwV3d local[4];
    RwV3d transformed[4];
    RwIm2DVertex vertices[4];
    f32 polynomial;
    s32 changed;
    RwV3d* point;
    RwSky2DVertexFields* vertex;
    f32 scale;
    f32 sine;
    f32 cosine;
    f32 radians;
    f32 recipZ;
    f32 angleSquared;
    s32 i;
    s32 j;
    s32 k;

    camera = kwlnGetMainCamera();
    recipZ = 1.0f / camera->nearPlane;
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, 2);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet((RwRenderState)0xb, 6);
    RwRenderStateSet((RwRenderState)0xa, 5);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, 4);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);

    local[0].x = -15.0f;
    local[0].y = -22.0f;
    local[0].z = 0.0f;
    local[1].x = 15.0f;
    local[1].y = -22.0f;
    local[1].z = 0.0f;
    local[2].x = -15.0f;
    local[2].y = 22.0f;
    local[2].z = 0.0f;
    local[3].x = 15.0f;
    local[3].y = 22.0f;
    local[3].z = 0.0f;
    for (k = 0; k < 4; k++)
    {
        transformed[k] = local[k];
    }

    do
    {
        changed = 0;
        if (!kwlnDegreesWithinHalfTurn((f32)tilt))
        {
            tilt -= 360.0f;
            changed = 1;
        }
        else if ((f32)tilt < -180.0f)
        {
            tilt += 360.0f;
            changed = 1;
        }
    } while (changed != 0);
    radians = 3.1415927f * (f32)tilt / 180.0f;
    angleSquared = radians * radians;
    polynomial = -1.13596476e-11f * angleSquared + 2.08757234e-09f;
    polynomial = angleSquared * polynomial + -2.75573143e-07f;
    polynomial = angleSquared * polynomial + 2.48015876e-05f;
    polynomial = angleSquared * polynomial + -0.00138888892f;
    polynomial = angleSquared * polynomial + 0.0416666679f;
    cosine = 0.5f * angleSquared - angleSquared * (angleSquared * polynomial);
    cosine = 1.0f - cosine;
    matrix = RwMatrixRotateOneMinusCosineSine(RwMatrixCreate(),
                  &sZAxis,
                  1.0f - cosine,
                  radians + (angleSquared * radians) * (angleSquared * (angleSquared * (angleSquared * (angleSquared * (1.58969102e-10f * angleSquared + -2.50507597e-08f) + 2.75573143e-06f) + -0.000198412701f) + 0.00833333377f) + -0.166666672f),
                  rwCOMBINEREPLACE);
    RwV3dTransformPoints(transformed, local, 4, matrix);
    RwMatrixDestroy(matrix);
    do
    {
        changed = 0;
        if (!kwlnDegreesWithinHalfTurn((f32)spinPhase))
        {
            spinPhase -= 360.0f;
            changed = 1;
        }
        else if ((f32)spinPhase < -180.0f)
        {
            spinPhase += 360.0f;
            changed = 1;
        }
    } while (changed != 0);
    radians = 3.1415927f * (f32)spinPhase / 180.0f;
    angleSquared = radians * radians;
    polynomial = -1.13596476e-11f * angleSquared + 2.08757234e-09f;
    polynomial = angleSquared * polynomial + -2.75573143e-07f;
    polynomial = angleSquared * polynomial + 2.48015876e-05f;
    polynomial = angleSquared * polynomial + -0.00138888892f;
    polynomial = angleSquared * polynomial + 0.0416666679f;
    scale = 1.0f - (0.5f * angleSquared - angleSquared * (angleSquared * polynomial));
    for (i = 0; i < 4; i++)
    {
        point = &transformed[i];
        point->x *= scale;
    }
    for (j = 0; j < 4; j++)
    {
        vertex = &vertices[j].u.els;
        vertex->scrVertex.z = RwIm2DGetNearScreenZ();
        vertex->recipZ = recipZ;
        vertex->color.r = 14.0f;
        vertex->color.g = 139.0f;
        vertex->color.b = 236.0f;
        vertex->color.a = (f32)alpha;
        point = &transformed[j];
        vertex->scrVertex.x = 585.0f + point->x;
        vertex->scrVertex.y = 406.0f + point->y;
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
#pragma pop

/* Update of the 'NOW LOADING' task: fades the icon in after a short wait and spins it; state 3 (requested by
 * nowLoadingRequestFadeOut) fades it out and stops. */
// FUN_00187BE0
void* nowLoadingUpdateTask(KwlnTask* task)
{
    NowLoadingWork* work;
    u32 oldState;

    work = (NowLoadingWork*)task->workData;
    if (RwCameraBeginUpdate(kwlnGetMainCamera()) == NULL)
    {
        return KWLNTASK_CONTINUE;
    }
    rwGlobals.device.getRenderState(0xe, &oldState);
    RwRenderStateSet(0xe, 0);

    switch (work->state)
    {
        case 0:
            work->alpha = 0;
            work->timer = 10;
            work->tilt = 0x28;
            work->spinPhase = 0;
            work->state = 1;
            break;

        case 1:
            work->timer--;
            if (work->timer < 0)
            {
                work->state = 2;
            }
            break;

        case 2:
            if (datGetFlag(FLG_NOW_LOADING_HIDDEN) == 0)
            {
                nowLoadingDrawIcon(work->tilt, work->spinPhase, work->alpha);
                work->spinPhase += 10;
                work->alpha += 20;
                if (work->alpha >= 0xff)
                {
                    work->alpha = 0xff;
                }
            }
            else
            {
                work->alpha = 0;
            }
            break;

        case 3:
            nowLoadingDrawIcon(work->tilt, work->spinPhase, work->alpha);
            RwRenderStateSet(0xe, oldState);
            RwCameraEndUpdate(kwlnGetMainCamera());
            work->spinPhase += 10;
            work->alpha -= 20;
            if (work->alpha < 0)
            {
                return KWLNTASK_STOP;
            }
            return KWLNTASK_CONTINUE;
    }

    RwRenderStateSet(0xe, oldState);
    RwCameraEndUpdate(kwlnGetMainCamera());
    return KWLNTASK_CONTINUE;
}

// FUN_00187df0
void nowLoadingDestroyTask(KwlnTask* task)
{
    H_Free(task->workData);
}
// FUN_00187E20
KwlnTask* nowLoadingCreateTask(void)
{
    NowLoadingWork* work;
    KwlnTask* task;

    work = H_Calloc(1, sizeof(NowLoadingWork));
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(NULL,
                          "NOW LOADING",
                          KWLN_PRIO_NOW_LOADING,
                          nowLoadingUpdateTask,
                          nowLoadingDestroyTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }
    return task;
}

// FUN_00187ea0
void nowLoadingRequestFadeOut(KwlnTask* task)
{
    ((NowLoadingWork*)task->workData)->state = 3;
}
/* Draws the Answer's HUD plate and the caption sprite of the current scenario date. */
// FUN_00187EC0
void clndDrawGojituDayParts(KwlnTask* task, s32 month, s32 day, s32 time)
{
    CalendarGojituDayPartsWork* work;
    void* parent;

    work = (CalendarGojituDayPartsWork*)task->workData;
    if (datGetFlag(FLG_HERO_DIED) != 0 || datGetFlag(FLG_HIDE_DATE_HUD) != 0)
    {
        return;
    }

    campD8DrawSprite(parent, work->resource, 0x3a, sClndDayPartsOffsetX + 514.0f, 23.0f, 0, 50.0f);
    if (time == CALENDAR_TIME_DARK_HOUR)
    {
        campD8DrawSpriteTinted(parent, work->resource, 0x39, sClndDayPartsOffsetX + 390.0f, -8.0f, 0, 0x7c, 0xff, 0x90, 50.0f);
    }
    else
    {
        campD8DrawSpriteTinted(parent, work->resource, 0x39, sClndDayPartsOffsetX + 390.0f, -8.0f, 0, 0x4c, 0x9a, 0xff, 50.0f);
    }

    if (month == CALENDAR_MONTH_MARCH && day == 0x1f && time == CALENDAR_TIME_AFTERNOON)
    {
        campD8DrawSprite(parent, work->resource, 0x50, sClndDayPartsOffsetX + 416.0f, 14.0f, 0, 50.0f);
    }
    else if (month == CALENDAR_MONTH_MARCH && day == 0x1f && time == CALENDAR_TIME_EVENING)
    {
        campD8DrawSprite(parent, work->resource, 0x51, sClndDayPartsOffsetX + 416.0f, 14.0f, 0, 50.0f);
    }
    else if (month == CALENDAR_MONTH_MARCH && day == 0x1f && time == CALENDAR_TIME_LATE_NIGHT)
    {
        campD8DrawSprite(parent, work->resource, 0x52, sClndDayPartsOffsetX + 416.0f, 14.0f, 0, 50.0f);
    }
    else if (month == CALENDAR_MONTH_APRIL && day == 2 && time == CALENDAR_TIME_LATE_NIGHT)
    {
        campD8DrawSprite(parent, work->resource, 0x53, sClndDayPartsOffsetX + 416.0f, 14.0f, 0, 50.0f);
    }
    else if (month == CALENDAR_MONTH_APRIL && day == 1 && time == CALENDAR_TIME_MORNING)
    {
        campD8DrawSprite(parent, work->resource, 0x54, sClndDayPartsOffsetX + 416.0f, 14.0f, 0, 50.0f);
    }
    else
    {
        campD8DrawSprite(parent, work->resource, 0x55, sClndDayPartsOffsetX + 416.0f, 14.0f, 0, 50.0f);
    }
}

/* Update of the Answer's 'GojituDayPartsDraw' task: loads 'camp/i_moon_00.spr' and then draws the plate and caption
 * for today's date every frame. */
// FUN_00188250
void* clndUpdateGojituDayPartsDrawTask(KwlnTask* task)
{
    CalendarGojituDayPartsWork* work;
    u32 oldState;

    work = (CalendarGojituDayPartsWork*)task->workData;
    switch (work->state)
    {
        case 0:
            work->resource = campD8LoadSpritePack("camp/i_moon_00.spr");
            work->state = 1;
            break;

        case 1:
            if (campD8IsSpritePackLoaded(work->resource) == true)
            {
                work->state = 2;
            }
            break;

        case 2:
            sClndDayPartsOffsetX = 0.0f;
            work->month = clndGetCurrentMonth();
            work->day = clndGetCurrentDay();
            work->time = datGetTime() & 0xff;
            if (RwCameraBeginUpdate(kwlnGetMainCamera()) == NULL)
            {
                return KWLNTASK_CONTINUE;
            }
            rwGlobals.device.getRenderState(0xe, &oldState);
            RwRenderStateSet(0xe, 0);
            clndDrawGojituDayParts(task, work->month, work->day, work->time);
            RwRenderStateSet(0xe, oldState);
            RwCameraEndUpdate(kwlnGetMainCamera());
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001883D0
void clndDestroyGojituDayPartsDrawTask(KwlnTask* task)
{
    CalendarGojituDayPartsWork* work;

    work = (CalendarGojituDayPartsWork*)task->workData;
    if (work->resource != NULL)
    {
        campD8FreeSpritePack(work->resource);
        work->resource = NULL;
    }
    RwFree(work);
}

// FUN_00188420
void clndSetGojituDayPartsDate(KwlnTask* task, s32 month, s32 day, s32 time)
{
    CalendarGojituDayPartsWork* work;

    work = (CalendarGojituDayPartsWork*)task->workData;
    work->month = month;
    work->day = day;
    work->time = time;
}

/* Creates the Answer's date HUD task 'GojituDayPartsDraw' with the given month, day and time. */
// FUN_00188440
KwlnTask* clndCreateGojituDayPartsDrawTask(KwlnTask* parent, s32 month, s32 day, s32 time)
{
    CalendarGojituDayPartsWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CalendarGojituDayPartsWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent,
                          "GojituDayPartsDraw",
                          KWLN_PRIO_GOJITU_DAY_PARTS_DRAW,
                          clndUpdateGojituDayPartsDrawTask,
                          clndDestroyGojituDayPartsDrawTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }
    work->month = month;
    work->day = day;
    work->time = time;
    return task;
}

#include "Kosaka/Field/k_dungeon.h"




/*
 * These helpers are implemented by the game-support and memory-card modules.
 * Their retail symbols are kept here until those modules are decompiled.
 */
extern KwlnTask* mcCreateProcTask(KwlnTask* parentTask, u32 mode);
extern void H_Memcard_Reset(void);
extern s32 H_Memcard_StepBootAreaCheck(void);
extern void kwlnResetGameDataForNewCycle(void);

/* Retail small-data globals used by the two game-support state machines. */
extern KwlnTask* sClndSaveWindowTask;
extern KwlnTask* sGameClearDrawTask;

/* Runtime allocator/free-function tables. */

/* Task names live in the retail read-only data segment. */

/* bootupCheckMemcardUpdateTask: GameSupportMemcardWork.state (one step per frame, the retry answer goes back to SHOW_CHECKING). */
typedef enum BootupCheckMemcardState
{
    BOOTCHECK_STATE_CREATE_WINDOW = 0x0,
    BOOTCHECK_STATE_SHOW_CHECKING = 0x1,
    BOOTCHECK_STATE_WAIT_RESET = 0x2,
    BOOTCHECK_STATE_POLL_CHECK = 0x3,
    BOOTCHECK_STATE_SHOW_FAILURE = 0x4,
    BOOTCHECK_STATE_WAIT_ANSWER = 0x5
} BootupCheckMemcardState;

/* clndUpdateGameClearDrawTask: GameSupportLoadWork.state (the New Game+ save flow after the game clear). */
typedef enum GameClearDrawState
{
    GAMECLEAR_STATE_INIT = 0x0,
    GAMECLEAR_STATE_SHOW_SAVE_PROMPT = 0x1,
    GAMECLEAR_STATE_WAIT_SAVE_ANSWER = 0x2,
    GAMECLEAR_STATE_WAIT_TITLE_ANSWER = 0x3,
    GAMECLEAR_STATE_WAIT_NOTICE = 0x4,
    GAMECLEAR_STATE_WAIT_SAVE_WINDOW = 0x5
} GameClearDrawState;

typedef struct GameSupportMemcardWork
{
    u32 state;
    s32 result;
    u32 timer;
    KwlnTask* task;
} GameSupportMemcardWork;

typedef struct GameSupportLoadWork
{
    u32 state;
    KwlnTask* task;
    KwlnTask* transitionTask;
} GameSupportLoadWork;

// FUN_00188510
u32 clndScrCmd_SET_DATE()
{
    u32 month;
    u32 day;
    s32 time;
    u32 daysSinceApr5;

    month = scrGetIntPara(0);
    day = scrGetIntPara(1);
    time = scrGetIntPara(2);

    daysSinceApr5 = clndGetDaysSinceStartFromDate(month, day);

    datSetDaysSinceApr5(daysSinceApr5);
    datSetTime(time);

    return true;
}
// FUN_001885A0
u32 clndScrCmdStartSaveWindow(void)
{
    u32 floor;

    floor = K_FldDungeon_GetCurrentFloor();
    datSetAuxData(DATAUX_SAVED_DUNGEON_FLOOR, floor);
    gMcOtherGameSaveMode = 0;
    sClndSaveWindowTask = mcCreateProcTask(NULL, 1);
    return 1;
}

// FUN_001885F0
u32 clndScrCmdPollSaveWindow(void)
{
    u32 state;

    state = kwlnTaskGetState(sClndSaveWindowTask);
    if (state == 3)
    {
        sClndSaveWindowTask = NULL;
        return 1;
    }

    return 0;
}

// Provisional name: never ran, 'skip message' is the name of a debug task of the release build's empty stub
// FUN_00188640
KwlnTask* clndCreateSkipMessageTaskStub(void)
{
    return 0;
}

/* Empty hook; k_field.c calls it when majorId == FLD_MAJOR_DUNGEON && minorId == FLD_MINOR_DUNGEON_FIRST_FLOOR, before the entrance fade-in. */
// Provisional name: The tree enum calls minor 2 FLD_MINOR_DUNGEON_FIRST_FLOOR and minor 1 FLD_MINOR_DUNGEON_ENTRANCE, but every trace that loads the "Tartarus entrance" fixture runs f032_002: either the enum labels or the "entrance" fixture label is off
// FUN_00188650
void clndTartarusEntranceLoadStub(void)
{
    return;
}

// Provisional name: what the two call sites test (the Game Over events config bit 8 branch and the assert in gmRootStartCalendarTask); the body is a constant 0
// FUN_00188660
u32 clndReturnZeroStub(void)
{
    return 0;
}

// Provisional name: what the hook did in the debug build (the body is empty, only its call site and the once-per-New-Game timing are known)
// FUN_00188670
void clndNewGameStartStub(s32 arg)
{
    return;
}

// Provisional name: Whether the hook once did more than restart-time setup
// FUN_00188680
void clndBeforeGameOverCalendarRestartStub(void)
{
    return;
}

/* Update of the boot-time 'BootupCheckMemcard' task: shows a memory-card check message window, resets the card after
 * 60 frames, polls its status and shows the matching message (retry choice on failure). */
// FUN_00188690
void* bootupCheckMemcardUpdateTask(KwlnTask* task)
{
    GameSupportMemcardWork* work;
    u32 status;

    work = (GameSupportMemcardWork*)task->workData;

    switch (work->state)
    {
        case BOOTCHECK_STATE_CREATE_WINDOW:
            work->task = mcCreateWndProcTask(task, 1);
            work->state = 1;
            break;

        case BOOTCHECK_STATE_SHOW_CHECKING:
            mcShowMessage(work->task, MC_MSG_CHECKING_CARD);
            work->timer = 0x3c;
            work->state = 2;
            break;

        case BOOTCHECK_STATE_WAIT_RESET:
            work->timer--;
            if (work->timer == 0)
            {
                H_Memcard_Reset();
                work->state = 3;
            }
            break;

        case BOOTCHECK_STATE_POLL_CHECK:
            status = (u32)H_Memcard_StepBootAreaCheck();
            work->result = (s32)status;
            if (status != H_MEMCARD_RESULT_BUSY)
            {
                if (status == H_MEMCARD_RESULT_DONE)
                {
                    mcCloseMessage(work->task);
                    return KWLNTASK_STOP;
                }
                work->state = 4;
            }
            break;

        case BOOTCHECK_STATE_SHOW_FAILURE:
            if (work->result == H_MEMCARD_RESULT_NO_SPACE)
            {
                mcShowMessage(work->task, MC_MSG_NO_SPACE_START_ANYWAY);
            }
            else
            {
                mcShowMessage(work->task, MC_MSG_NO_CARD_START_ANYWAY);
            }
            work->state = 5;
            break;

        case BOOTCHECK_STATE_WAIT_ANSWER:
            status = mcPollMessageAnswer(work->task);
            if (status == MC_ANSWER_YES)
            {
                mcCloseMessage(work->task);
                return KWLNTASK_STOP;
            }
            if (status == MC_ANSWER_NO)
            {
                work->state = 1;
            }
            break;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_00188830
void bootupCheckMemcardDestroyTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_00188860
KwlnTask* bootupCheckMemcardCreateTask(KwlnTask* parentTask)
{
    void* work;
    KwlnTask* task;

    work = RwCalloc(1, 0x10, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parentTask,
                                          KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11,
                                          "BootupCheckMemcard",
                                          bootupCheckMemcardUpdateTask,
                                          bootupCheckMemcardDestroyTask,
                                          work);
    if (task == NULL)
    {
        return NULL;
    }
    return task;
}

/* Update of the 'GameClearDraw' task: asks through a message window whether to save, and on the yes answer opens the
 * memory-card save window and waits for it; offers a retry when it failed. */
// FUN_00188900
void* clndUpdateGameClearDrawTask(KwlnTask* task)
{
    GameSupportLoadWork* work;
    u32 status;

    work = (GameSupportLoadWork*)task->workData;

    switch (work->state)
    {
        case GAMECLEAR_STATE_INIT:
            kwlnResetGameDataForNewCycle();
            work->task = mcCreateWndProcTask(task, 1);
            work->state = 1;
            break;

        case GAMECLEAR_STATE_SHOW_SAVE_PROMPT:
            mcShowMessage(work->task, MC_MSG_SAVE_NEW_CYCLE_PROMPT);
            work->state = 2;
            break;

        case GAMECLEAR_STATE_WAIT_SAVE_ANSWER:
            status = mcPollMessageAnswer(work->task);
            if (status == MC_ANSWER_YES)
            {
                mcShowMessage(work->task, MC_MSG_CYCLE_NOTICE);
                work->state = 4;
            }
            else if (status == MC_ANSWER_NO)
            {
                mcShowMessage(work->task, MC_MSG_RETURN_TO_TITLE_PROMPT);
                work->state = 3;
            }
            break;

        case GAMECLEAR_STATE_WAIT_TITLE_ANSWER:
            status = mcPollMessageAnswer(work->task);
            if (status == MC_ANSWER_YES)
            {
                mcCloseMessage(work->task);
                return KWLNTASK_STOP;
            }
            if (status == MC_ANSWER_NO)
            {
                work->state = 1;
            }
            break;

        case GAMECLEAR_STATE_WAIT_NOTICE:
            status = mcPollMessageAnswer(work->task);
            if (status == MC_ANSWER_YES)
            {
                mcCloseMessage(work->task);
                gMcOtherGameSaveMode = 0;
                work->transitionTask = mcCreateProcTask(task, 1);
                work->state = 5;
            }
            break;

        case GAMECLEAR_STATE_WAIT_SAVE_WINDOW:
            status = kwlnTaskGetState(work->transitionTask);
            if (status == KWLNTASK_STATE_DESTROY)
            {
                status = mcIsSaveCompleted(work->transitionTask);
                if (status == 0)
                {
                    work->task = mcCreateWndProcTask(task, 1);
                    mcShowMessage(work->task, MC_MSG_RETURN_TO_TITLE_PROMPT);
                    work->state = 3;
                }
                else
                {
                    mcCloseMessage(work->task);
                    return KWLNTASK_STOP;
                }
            }
            break;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_00188B20
void clndDestroyGameClearDrawTask(KwlnTask* task)
{
    RwFree(task->workData);
}

/* Script command (index 480): creates the 'GameClearDraw' save task and keeps it in sGameClearDrawTask for the poll command. */
// FUN_00188B50
u32 clndCreateGameClearDrawTask(void)
{
    void* work;
    KwlnTask* created;

    work = RwCalloc(1, 0xc, 0x40000);
    if (work == NULL)
    {
        created = NULL;
    }
    else
    {
        created = kwlnTaskCreateWithAutoPriority(NULL,
                                                 KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11,
                                                 "GameClearDraw",
                                                 clndUpdateGameClearDrawTask,
                                                 clndDestroyGameClearDrawTask,
                                                 work);
        if (created == NULL)
        {
            created = NULL;
        }
    }
    sGameClearDrawTask = created;

    return 1;
}

// FUN_00188BE0
u32 clndIsGameClearDrawTaskDone(void)
{
    u32 state;

    state = kwlnTaskGetState(sGameClearDrawTask);
    if (state == 3)
    {
        sGameClearDrawTask = NULL;
        return 1;
    }

    return 0;
}
















#include "type.h"


typedef struct CalendarMoveSpriteWork
{
    u32 state;
    s32 frame;
    s32 scaleFrame;
    const RwTexture* texture;
} CalendarMoveSpriteWork;

typedef enum MixWordFlightState
{
    MIXWORD_STATE_DELAY = 0x0, // Provisional name: The segment boundaries are inferred from the keyframes
    MIXWORD_STATE_HOLD = 0x1, // Provisional name: The segment boundaries are inferred from the keyframes
    MIXWORD_STATE_FLIGHT_1 = 0x2, // Provisional name: The segment boundaries are inferred from the keyframes
    MIXWORD_STATE_FLIGHT_2 = 0x3, // Provisional name: The segment boundaries are inferred from the keyframes
    MIXWORD_STATE_FLIGHT_3 = 0x4, // Provisional name: The segment boundaries are inferred from the keyframes
    MIXWORD_STATE_FLIGHT_4 = 0x5, // Provisional name: The segment boundaries are inferred from the keyframes
    MIXWORD_STATE_FLIGHT_5 = 0x6, // Provisional name: The segment boundaries are inferred from the keyframes
    MIXWORD_STATE_FADE_OUT = 0x7, // Provisional name: The segment boundaries are inferred from the keyframes
} MixWordFlightState;

/* The two case-3/case-5 additions require retail's offset-first operand order. */
/* Keep this helper static inline so it does not add a call or change the window. */
static inline f32 datCalendarAddOffsetFirst(f32 offset, f32 base)
{
    return offset + base;
}

/* Update of the Mixraid effect's 'h_mix_word1_draw' task: one texture (the payload) flies along a keyframed path with
 * a growing scale and fades out in 50 frames; the other four word tasks use the same 7-state pattern with their own
 * keyframes. */
// FUN_00188C30
void* h_permixefcUpdateMixWord1DrawTask(KwlnTask* task)
{
    CalendarMoveSpriteWork* work = task->workData;
    s32 scale;
    s32 frame;
    s32 alpha;
    f32 xOffset;
    s32 delta;
    s32 side;
    f32 x;
    f32 y;

    work->frame++;
    work->scaleFrame++;
    switch (work->state)
    {
        case MIXWORD_STATE_DELAY:
            if (work->frame == 3)
            {
                work->frame = 0;
                work->scaleFrame = 0;
                work->state = 1;
            }
            break;

        case MIXWORD_STATE_HOLD:
            if (work->frame == 5)
            {
                work->state = 2;
            }
            break;

        case MIXWORD_STATE_FLIGHT_1:
            if (work->frame == 8)
            {
                work->state = 3;
            }
            x = 190.0f - (f32)(work->frame + -6) / 2.0f;
            y = 20.0f - ((f32)(work->frame + -6) * 4.0f) / 2.0f;
            scale = (((work->scaleFrame * 0x1e) / 0x32 + 0x5f) * 0x1000) / 100;
            scale = scale * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_2:
            if (work->frame == 10)
            {
                work->state = 4;
            }
            x = 189.0f - (f32)(work->frame + -8) / 2.0f;
            y = datCalendarAddOffsetFirst(
                ((f32)(work->frame + -8) * 4.0f) / 2.0f, 16.0f);
            scale = ((((work->scaleFrame * 0x1e) / 0x32 + 0x5f) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_3:
            if (work->frame == 0xe)
            {
                work->state = 5;
            }
            x = 185.0f - ((f32)(work->frame + -10) * 3.0f) / 4.0f;
            y = 20.0f - ((f32)(work->frame + -10) * 11.0f) / 4.0f;
            scale = ((((work->scaleFrame * 0x1e) / 0x32 + 0x5f) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_4:
            if (work->frame == 0x10)
            {
                work->state = 6;
            }
            x = 185.0f - ((f32)(work->frame + -0xe) * 2.0f) / 2.0f;
            y = datCalendarAddOffsetFirst(
                ((f32)(work->frame + -0xe) * 7.0f) / 2.0f, 9.0f);
            scale = ((((work->scaleFrame * 0x1e) / 0x32 + 0x5f) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_5:
            if (work->frame == 0x27)
            {
                work->state = 7;
            }
            x = 183.0f - ((f32)(work->frame + -0x10) * 41.0f) / 34.0f;
            y = 16.0f - ((f32)(work->frame + -0x10) * 50.0f) / 34.0f;
            scale = ((((work->scaleFrame * 0x1e) / 0x32 + 0x5f) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FADE_OUT:
            frame = work->frame;
            if (frame == 50)
            {
                return KWLNTASK_STOP;
            }
            delta = frame - 16;
            xOffset = (f32)delta * 41.0f;
            x = 183.0f - xOffset / 34.0f;
            y = 16.0f - ((f32)delta * 50.0f) / 34.0f;
            alpha = 255 - ((frame - 39) * 255) / 11;
            scale = ((((work->scaleFrame * 30) / 50 + 95) * 4096) / 100) * 128;
            side = scale >> 12;
            if (scale < 0)
            {
                side = (scale + 4095) >> 12;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffff00U | alpha, x, y, side, side, work->texture);
            break;
    }
    return KWLNTASK_CONTINUE;
}

/* Update of the Mixraid effect's 'h_mix_word2_draw' task (keyframed flight, scale and fade of one texture). */
// FUN_00189230
void* h_permixefcUpdateMixWord2DrawTask(KwlnTask* task)
{
    CalendarMoveSpriteWork* work = task->workData;
    s32 scale;
    s32 side;
    s32 frame;
    s32 alpha;
    s32 delta;
    f32 xOffset;
    f32 x;
    f32 y;
    f32 offset;

    work->frame++;
    work->scaleFrame++;
    switch (work->state)
    {
        case MIXWORD_STATE_DELAY:
            if (work->frame == 3)
            {
                work->frame = 0;
                work->scaleFrame = 0;
                work->state = 1;
            }
            break;

        case MIXWORD_STATE_HOLD:
            if (work->frame == 8)
            {
                work->state = 2;
            }
            break;

        case MIXWORD_STATE_FLIGHT_1:
            if (work->frame == 0xb)
            {
                work->state = 3;
            }
            x = 230.0f - ((f32)(work->frame + -9) * 3.0f) / 2.0f;
            y = 89.0f - ((f32)(work->frame + -9) * 7.0f) / 2.0f;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x5a) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_2:
            if (work->frame == 0xd)
            {
                work->state = 4;
            }
            x = datCalendarAddOffsetFirst(((f32)(work->frame + -0xb) * 2.0f) / 2.0f, 227.0f);
            y = datCalendarAddOffsetFirst(((f32)(work->frame + -0xb) * 6.0f) / 2.0f, 83.0f);
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x5a) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_3:
            if (work->frame == 0x11)
            {
                work->state = 5;
            }
            x = 229.0f - ((f32)(work->frame + -0xd) * 6.0f) / 4.0f;
            y = 89.0f - ((f32)(work->frame + -0xd) * 7.0f) / 4.0f;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x5a) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_4:
            if (work->frame == 0x13)
            {
                work->state = 6;
            }
            x = 223.0f - (f32)(work->frame + -0x11) / 2.0f;
            y = datCalendarAddOffsetFirst(((f32)(work->frame + -0x11) * 5.0f) / 2.0f, 82.0f);
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x5a) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_5:
            if (work->frame == 0x27)
            {
                work->state = 7;
            }
            delta = work->frame - 0x13;
            xOffset = (f32)delta * 17.0f;
            offset = xOffset / 31.0f;
            x = 222.0f - offset;
            y = 87.0f - offset;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x5a) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FADE_OUT:
            frame = work->frame;
            if (frame == 50)
            {
                return KWLNTASK_STOP;
            }
            delta = frame - 0x13;
            xOffset = (f32)delta * 17.0f;
            offset = xOffset / 31.0f;
            x = 222.0f - offset;
            y = 87.0f - offset;
            alpha = 255 - ((frame - 39) * 255) / 11;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x5a) * 0x1000) / 100) * 0x80;
            side = scale >> 12;
            if (scale < 0)
            {
                side = (scale + 4095) >> 12;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffff00U | alpha, x, y,
                          side, side, work->texture);
            break;
    }
    return KWLNTASK_CONTINUE;
}

/* Update of the Mixraid effect's 'h_mix_word3_draw' task (keyframed flight, scale and fade of one texture). */
// FUN_00189810
void* h_permixefcUpdateMixWord3DrawTask(KwlnTask* task)
{
    CalendarMoveSpriteWork* work = task->workData;
    s32 scale;
    s32 side;
    s32 frame;
    s32 alpha;
    s32 delta;
    f32 xOffset;
    f32 x;
    f32 y;
    f32 offset;

    work->frame++;
    work->scaleFrame++;
    switch (work->state)
    {
        case MIXWORD_STATE_DELAY:
            if (work->frame == 3)
            {
                work->frame = 0;
                work->scaleFrame = 0;
                work->state = 1;
            }
            break;

        case MIXWORD_STATE_HOLD:
            if (work->frame == 0xb)
            {
                work->state = 2;
            }
            break;

        case MIXWORD_STATE_FLIGHT_1:
            if (work->frame == 0xe)
            {
                work->state = 3;
            }
            x = (f32)(work->frame + -0xc) / 2.0f;
            x += 311.0f;
            y = ((f32)(work->frame + -0xc) * 7.0f) / 2.0f;
            y += 125.0f;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x50) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_2:
            if (work->frame == 0x10)
            {
                work->state = 4;
            }
            x = (f32)(work->frame + -0xe) / 2.0f;
            x = 312.0f - x;
            y = ((f32)(work->frame + -0xe) * 10.0f) / 2.0f;
            y = 132.0f - y;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x50) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_3:
            if (work->frame == 0x14)
            {
                work->state = 5;
            }
            x = (f32)(work->frame + -0x10) / 4.0f;
            x = 311.0f - x;
            y = ((f32)(work->frame + -0x10) * 9.0f) / 4.0f;
            y += 122.0f;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x50) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_4:
            if (work->frame == 0x16)
            {
                work->state = 6;
            }
            x = (f32)(work->frame + -0x14) / 2.0f;
            x += 310.0f;
            y = ((f32)(work->frame + -0x14) * 6.0f) / 2.0f;
            y = 131.0f - y;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x50) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_5:
            if (work->frame == 0x27)
            {
                work->state = 7;
            }
            delta = work->frame - 0x16;
            xOffset = (f32)delta * 4.0f;
            offset = xOffset / 28.0f;
            x = datCalendarAddOffsetFirst(offset, 311.0f);
            y = 125.0f - offset;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x50) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FADE_OUT:
            frame = work->frame;
            if (frame == 50)
            {
                return KWLNTASK_STOP;
            }
            delta = frame - 0x16;
            xOffset = (f32)delta * 4.0f;
            offset = xOffset / 28.0f;
            x = datCalendarAddOffsetFirst(offset, 311.0f);
            y = 125.0f - offset;
            alpha = 255 - ((frame - 39) * 255) / 11;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x50) * 0x1000) / 100) * 0x80;
            side = scale >> 12;
            if (scale < 0)
            {
                side = (scale + 4095) >> 12;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffff00U | alpha, x, y,
                          side, side, work->texture);
            break;
    }
    return KWLNTASK_CONTINUE;
}

/* Update of the Mixraid effect's 'h_mix_word4_draw' task (keyframed flight, scale and fade of one texture). */
// FUN_00189DF0
void* h_permixefcUpdateMixWord4DrawTask(KwlnTask* task)
{
    CalendarMoveSpriteWork* work = task->workData;
    s32 scale;
    s32 side;
    s32 frame;
    s32 alpha;
    s32 delta;
    f32 xOffset;
    f32 x;
    f32 y;

    work->frame++;
    work->scaleFrame++;
    switch (work->state)
    {
        case MIXWORD_STATE_DELAY:
            if (work->frame == 3)
            {
                work->frame = 0;
                work->scaleFrame = 0;
                work->state = 1;
            }
            break;

        case MIXWORD_STATE_HOLD:
            if (work->frame == 0xe)
            {
                work->state = 2;
            }
            break;

        case MIXWORD_STATE_FLIGHT_1:
            if (work->frame == 0x11)
            {
                work->state = 3;
            }
            x = datCalendarAddOffsetFirst((f32)(work->frame + -0xf) / 2.0f, 351.0f);
            y = datCalendarAddOffsetFirst(((f32)(work->frame + -0xf) * 3.0f) / 2.0f, 207.0f);
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x46) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_2:
            if (work->frame == 0x13)
            {
                work->state = 4;
            }
            x = 352.0f - ((f32)(work->frame + -0x11) * 2.0f) / 2.0f;
            y = 204.0f - ((f32)(work->frame + -0x11) * 9.0f) / 2.0f;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x46) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_3:
            if (work->frame == 0x17)
            {
                work->state = 5;
            }
            x = datCalendarAddOffsetFirst((f32)(work->frame + -0x13) / 4.0f, 350.0f);
            y = 213.0f - ((f32)(work->frame + -0x13) * 8.0f) / 4.0f;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x46) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_4:
            if (work->frame == 0x19)
            {
                work->state = 6;
            }
            x = datCalendarAddOffsetFirst((f32)(work->frame + -0x17) / 2.0f, 351.0f);
            y = 205.0f - ((f32)(work->frame + -0x17) * 9.0f) / 2.0f;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x46) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_5:
            if (work->frame == 0x27)
            {
                work->state = 7;
            }
            x = datCalendarAddOffsetFirst(((f32)(work->frame + -0x19) * 9.0f) / 25.0f, 352.0f);
            y = datCalendarAddOffsetFirst(((f32)(work->frame + -0x19) * 3.0f) / 25.0f, 214.0f);
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x46) * 0x1000) / 100) * 0x80;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FADE_OUT:
            frame = work->frame;
            if (frame == 50)
            {
                return KWLNTASK_STOP;
            }
            delta = frame - 25;
            xOffset = (f32)delta * 9.0f;
            x = datCalendarAddOffsetFirst(xOffset / 25.0f, 352.0f);
            y = datCalendarAddOffsetFirst(((f32)delta * 3.0f) / 25.0f, 214.0f);
            alpha = 255 - ((frame - 39) * 255) / 11;
            scale = ((((work->scaleFrame * 0x14) / 0x32 + 0x46) * 0x1000) / 100) * 0x80;
            side = scale >> 12;
            if (scale < 0)
            {
                side = (scale + 4095) >> 12;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffff00U | alpha, x, y,
                          side, side, work->texture);
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0018A3F0
void* h_permixefcUpdateMixWord5DrawTask(KwlnTask* task)
{
    CalendarMoveSpriteWork* work = task->workData;
    s32 scale;
    s32 side;
    s32 frame;
    s32 alpha;
    s32 delta;
    f32 xOffset;
    f32 x;
    f32 y;
    f32 offset;
    const RwTexture* texture;

    work->frame++;
    work->scaleFrame++;
    switch (work->state)
    {
        case MIXWORD_STATE_DELAY:
            if (work->frame == 3)
            {
                work->frame = 0;
                work->scaleFrame = 0;
                work->state = 1;
            }
            break;

        case MIXWORD_STATE_HOLD:
            if (work->frame == 0x11)
            {
                work->state = 2;
            }
            break;

        case MIXWORD_STATE_FLIGHT_1:
            if (work->frame == 0x14)
            {
                work->state = 3;
            }
            delta = work->frame - 18;
            /* This segment has no horizontal slide: 0018A4A8 loads its
             * zero offset, then 0018A4BC adds the same X base as the next segment. */
            x = 0.0f;
            x += 419.0f;
            y = 273.0f - ((f32)delta * 2.0f) / 2.0f;
            scale = ((((work->scaleFrame * 5) / 0x32 + 0x5a) * 0x1000) / 100) * 0x40;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            texture = work->texture;
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, texture);
            break;

        case MIXWORD_STATE_FLIGHT_2:
            if (work->frame == 0x16)
            {
                work->state = 4;
            }
            x = datCalendarAddOffsetFirst(((f32)(work->frame + -0x14) * 4.0f) / 2.0f, 419.0f);
            y = datCalendarAddOffsetFirst(((f32)(work->frame + -0x14) * 9.0f) / 2.0f, 271.0f);
            scale = ((((work->scaleFrame * 5) / 0x32 + 0x5a) * 0x1000) / 100) * 0x40;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_3:
            if (work->frame == 0x1a)
            {
                work->state = 5;
            }
            x = datCalendarAddOffsetFirst((f32)(work->frame + -0x16) / 4.0f, 423.0f);
            y = 280.0f - ((f32)(work->frame + -0x16) * 4.0f) / 4.0f;
            scale = ((((work->scaleFrame * 5) / 0x32 + 0x5a) * 0x1000) / 100) * 0x40;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_4:
            if (work->frame == 0x1c)
            {
                work->state = 6;
            }
            x = datCalendarAddOffsetFirst((f32)(work->frame + -0x1a) / 2.0f, 428.0f);
            y = datCalendarAddOffsetFirst(((f32)(work->frame + -0x1a) * 10.0f) / 2.0f, 276.0f);
            scale = ((((work->scaleFrame * 5) / 0x32 + 0x5a) * 0x1000) / 100) * 0x40;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FLIGHT_5:
            if (work->frame == 0x27)
            {
                work->state = 7;
            }
            x = datCalendarAddOffsetFirst(((f32)(work->frame + -0x1c) * 22.0f) / 22.0f, 429.0f);
            y = datCalendarAddOffsetFirst(((f32)(work->frame + -0x1c) * 18.0f) / 22.0f, 286.0f);
            scale = ((((work->scaleFrame * 5) / 0x32 + 0x5a) * 0x1000) / 100) * 0x40;
            side = scale >> 0xc;
            if (scale < 0)
            {
                scale = scale + 0xfff;
                side = scale >> 0xc;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffffffU, x, y,
                          side, side, work->texture);
            break;

        case MIXWORD_STATE_FADE_OUT:
            frame = work->frame;
            if (frame == 50)
            {
                return KWLNTASK_STOP;
            }
            delta = frame - 28;
            xOffset = (f32)delta * 22.0f;
            x = datCalendarAddOffsetFirst(xOffset / 22.0f, 429.0f);
            y = datCalendarAddOffsetFirst(((f32)delta * 18.0f) / 22.0f, 286.0f);
            alpha = 255 - ((frame - 39) * 255) / 11;
            scale = ((((work->scaleFrame * 5) / 0x32 + 0x5a) * 0x1000) / 100) * 0x40;
            side = scale >> 12;
            if (scale < 0)
            {
                side = (scale + 4095) >> 12;
            }
            H_Maestro_DrawTexturedRect(0.0f, 0xffffff00U | alpha, x, y,
                          side, side, work->texture);
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0018A9C0
void h_permixefcDestroyMixWordDrawTask(KwlnTask* task)
{
    RwFree(task->workData);
}
/* W420 collateral from H_Maestro_DrawFilledRect ABI reorder: nd1063,obj2160/window2176 (rate 0.492130) -> nd1076,obj2156/window2176 (rate 0.499072); retained for twin improvement. */
/* measured: retail forms the cache addresses base first in both accesses (nd 4 -> 0, same 240 bytes). */
#pragma push
#pragma opt_loop_invariants on
#pragma pop

/* Removing this loses h_permixefcUpdatePartyPanelDrawProcTask (MATCH nd0 -> MISMATCH nd24) - measured W161. */

/* W375 measured opt_loop_invariants off: without nd0/object192, with nd0/object192; window 192; retained. */
#pragma opt_loop_invariants off
#pragma opt_loop_invariants reset

/* W357 measured opt_common_subs off: without nd1165/object1568, with nd984/object1564; window 1584; retained. */
#pragma opt_common_subs off
#pragma opt_common_subs reset
/* W357 measured opt_common_subs off: without nd815/object1152, with nd782/object1088; window 1232; retained. */
#pragma opt_common_subs off
/* W375 measured opt_propagation off: without nd782/object1088, with nd771/object1088; window 1232; retained. */
#pragma opt_propagation off
#pragma opt_propagation reset

#pragma opt_common_subs reset
/* W357 measured opt_propagation off: without nd1487/object2016, with nd1359/object1884; window 2048; retained. */
#pragma opt_propagation off
#pragma opt_propagation reset
/* W419 operand-order probes at atlas = pcId*4 + object + 0x3c: pointer,
 * integer-cast, and opt_common_subs-off variants stayed 696/704 nd2; an
 * add-helper variant was 704/704 nd351; retained direct expression. */
/* W419 offset-first integer inline: nd2/object696 -> nd0/object696; window 704. */
/* W389 pragma: opt_dead_assignments off preserves retail alpha load placement across draws in h_permixefcDrawPartyPnlSub (nd 187 -> 0 MATCH). */
#pragma push
#pragma opt_dead_assignments off
#pragma pop

/* W357 measured opt_common_subs off: without nd852/object1204, with nd819/object1220; window 1232; retained. */
#pragma opt_common_subs off
#pragma opt_common_subs reset
