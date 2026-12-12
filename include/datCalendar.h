#ifndef DATCALENDAR_H
#define DATCALENDAR_H

#include "Utils.h"
#include "datCalendarCondition.h"
#include "Camp/DrawTransition.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Main/datCalendarWork.h"

#define CLND_START_OVERRIDE_DAY_OFFSET 2

typedef struct KwlnTask KwlnTask;

/* 0x44 bytes per entry, shared by calendar, cut-in, fusion and Camp draw lists.
 * h_permixefcStepTransition advances elapsed and stores the current position and fade;
 * the Camp draw callbacks also use depth and endPos.x directly. */
typedef struct GsTransition
{
    void* sprite;          // 0x00
    u32 enabled;           // 0x04
    s32 drawMode;          // 0x08
    s32 positionMode;      // 0x0c
    s32 alphaMode;         // 0x10
    s32 tile;              // 0x14
    s32 elapsed;           // 0x18
    s32 start;             // 0x1c
    s32 end;               // 0x20
    f32 depth;             // 0x24
    CampPair startPos;     // 0x28
    CampPair endPos;       // 0x30
    CampPair position;     // 0x38
    s32 fade;             // 0x40 // Provisional name: it is passed on as an alpha cutoff by the sprite draws so some users may read it as an alpha and the struct is shared by many camp and field callers
} GsTransition;
typedef char GsTransitionSizeCheck[sizeof(GsTransition) == 0x44 ? 1 : -1];

// 4 bytes. Dated calendar event record.
typedef struct CalendarDateRecord
{
    u8 month;
    u8 day;
    u8 pcId;
    u8 condition;
} CalendarDateRecord;
typedef char CalendarDateRecordSizeCheck[(sizeof(CalendarDateRecord) == 4) ? 1 : -1];

typedef struct CalendarDateTable
{
    u8* records;
    u32 total;
} CalendarDateTable;

typedef enum
{
    CALENDAR_TIME_SOUCHOU, // 0. A real slot (medium): clndUpdateTask runs clndSouchouSeq for it, the debug date overlay prints the retail label '(SOUCHOU)', the HUD draws the Late Night label for it (the sprite of slot 7) and the clock steps to it from the Dark Hour
    CALENDAR_TIME_EARLY_MORNING,
    CALENDAR_TIME_MORNING,
    CALENDAR_TIME_LUNCH,
    CALENDAR_TIME_AFTERNOON,
    CALENDAR_TIME_AFTER_SCHOOL,
    CALENDAR_TIME_EVENING,
    CALENDAR_TIME_LATE_NIGHT,
    CALENDAR_TIME_DARK_HOUR
} CalendarTime;

typedef enum
{
    CALENDAR_MONTH_JANUARY = 1,
    CALENDAR_MONTH_FEBRUARY,
    CALENDAR_MONTH_MARCH,
    CALENDAR_MONTH_APRIL,
    CALENDAR_MONTH_MAY,
    CALENDAR_MONTH_JUNE,
    CALENDAR_MONTH_JULY,
    CALENDAR_MONTH_AUGUST,
    CALENDAR_MONTH_SEPTEMBER,
    CALENDAR_MONTH_OCTOBER,
    CALENDAR_MONTH_NOVEMBER,
    CALENDAR_MONTH_DECEMBER,
    CALENDAR_MONTH_MAX
} CalendarMonths;

typedef enum
{
    CALENDAR_DAY_SUNDAY,
    CALENDAR_DAY_MONDAY,
    CALENDAR_DAY_TUESDAY,
    CALENDAR_DAY_WEDNESDAY,
    CALENDAR_DAY_THURSDAY,
    CALENDAR_DAY_FRIDAY,
    CALENDAR_DAY_SATURDAY,
    CALENDAR_DAY_MAX
} CalendarDays;

typedef enum
{
    MOON_PHASE_WAXING_CRESCENT_1,
    MOON_PHASE_WAXING_CRESCENT_2,
    MOON_PHASE_WAXING_CRESCENT_3,
    MOON_PHASE_WAXING_CRESCENT_4,
    MOON_PHASE_WAXING_CRESCENT_5,
    MOON_PHASE_WAXING_CRESCENT_6,
    MOON_PHASE_FIRST_QUARTER,
    MOON_PHASE_WAXING_GIBBOUS_1,
    MOON_PHASE_WAXING_GIBBOUS_2,
    MOON_PHASE_WAXING_GIBBOUS_3,
    MOON_PHASE_WAXING_GIBBOUS_4,
    MOON_PHASE_WAXING_GIBBOUS_5,
    MOON_PHASE_WAXING_GIBBOUS_6,
    MOON_PHASE_WAXING_GIBBOUS_7,
    MOON_PHASE_FULL_MOON,
    MOON_PHASE_WANING_GIBBOUS_1,
    MOON_PHASE_WANING_GIBBOUS_2,
    MOON_PHASE_WANING_GIBBOUS_3,
    MOON_PHASE_WANING_GIBBOUS_4,
    MOON_PHASE_WANING_GIBBOUS_5,
    MOON_PHASE_WANING_GIBBOUS_6,
    MOON_PHASE_WANING_GIBBOUS_7,
    MOON_PHASE_LAST_QUARTER,
    MOON_PHASE_WANING_CRESCENT_1,
    MOON_PHASE_WANING_CRESCENT_2,
    MOON_PHASE_WANING_CRESCENT_3,
    MOON_PHASE_WANING_CRESCENT_4,
    MOON_PHASE_WANING_CRESCENT_5,
    MOON_PHASE_WANING_CRESCENT_6,
    MOON_PHASE_NEW_MOON
} MoonPhases;


typedef enum
{
    CLNDTASK_STATE_DEBUG_INIT,
    CLNDTASK_STATE_DEBUG_UPDATE,
    CLNDTASK_STATE_DEBUG_WAIT_OPEN,
    CLNDTASK_STATE_START, // 3. The normal start state (medium): clndCreateNewGameTask and clndCreateTask on day 2 start the task in it; it waits for the HUD to be idle, snaps the HUD to the current date unless a skip is pending, frees the debug cursors and enters BEGIN_DAY_05. The Answer's calendar task is another task (CalendarAigesState): state number 3 there is CLND_AIGES_STATE_PARK
    CLNDTASK_STATE_BEGIN_DAY,
    CLNDTASK_STATE_BEGIN_DAY_05,
    CLNDTASK_STATE_BEGIN_DAY_06,
    CLNDTASK_STATE_BEGIN_DAY_07,
    CLNDTASK_STATE_BEGIN_DAY_08,
    CLNDTASK_STATE_BEGIN_DAY_09,
    CLNDTASK_STATE_BEGIN_DAY_10,
    CLNDTASK_STATE_BEGIN_DAY_11,
    CLNDTASK_STATE_BEGIN_DAY_12,
    CLNDTASK_STATE_SELECT_TIME_ACTION,
    CLNDTASK_STATE_WAIT_ACTION_START,
    CLNDTASK_STATE_WAIT_ACTION_FINISH,
    CLNDTASK_STATE_CONFIRM_DAY_CHANGE,
    CLNDTASK_STATE_WAIT_SKIP_CONFIRM,
    CLNDTASK_STATE_REQSKIP,
    CLNDTASK_STATE_CREATE_SKIP_MESSAGE,
    CLNDTASK_STATE_WAIT_SKIP_MESSAGE,
    CLNDTASK_STATE_AFTER_LOAD, // 21 (medium): after a load (gMcSaveLoaded): create the HUD if needed, wait for idle, set it to the current date, clndEnterSavedLocation, go to CONFIRM_DAY_CHANGE; otherwise back to START. Nothing here skips
    CLNDTASK_STATE_ADVANCE_TIME, // 22 (high): the clock advance, inside `if (work->advanceTime == 1)`: skip-target jump, Saturday / holiday slot rules, day increment; every slot of the day loop passes through it
    CLNDTASK_STATE_START_LOADED, // 23 (medium): the initial state of clndCreateTask, the task created for a continued game: the same sequence as AFTER_LOAD, with advanceTime set
    CLNDTASK_STATE_STOP_DELAY
} CalendarTaskState;

/* State of the Answer's calendar task (clndUpdateAigesCalendarTask, work CalendarAigesWork): it walks the rows of event/AEGIS_seq.bin. Names are
 * medium (read from the code of the switch); states 6 and 7 only do nothing and stay numbers. clndAbortAction and clndReqStop write
 * states 3, 4 and 8 into this word through CalendarTaskWork when the Answer is running (the two tasks share the layout of state / actionTask). */
typedef enum
{
    CLND_AIGES_STATE_START_ROW = 0,   // load the current AEGIS_seq row (date, time, flags, HUD task, event script) or, after a load, re-enter the saved location and go to 4
    CLND_AIGES_STATE_WAIT_ACTION = 1, // wait for the row's script task; a FIELD / FIELD2 sequence in progress -> 2; when the task is destroyed advance gGlobalWork.scenarioIndex (or state 9 for a special action) and return to 0
    CLND_AIGES_STATE_WAIT_FIELD = 2,  // low: empty case, idle while a field sequence runs
    CLND_AIGES_STATE_PARK = 3,        // written by clndAbortAction when a script or the field root changes the scene; steps to 4
    CLND_AIGES_STATE_IDLE_AFTER_LOAD = 4, // low: empty case reached from state 0 after a load
    CLND_AIGES_STATE_WAIT_SEQ_END = 5, // when adminiGetNowSeqId() == 0 advance the scenario index (or state 9) and return to 0
    CLND_AIGES_STATE_STOP_DELAY = 8,  // timer-- and KWLNTASK_STOP at 0 (clndReqStop's 60-frame count-down)
    CLND_AIGES_STATE_DEBUG_FADE_IN = 9, // low: H_Fade_FadeIn() then state 10
    CLND_AIGES_STATE_DEBUG_BROWSER = 10 // Cross -> state 0; up / down pad edges step the scenario index; prints 'SEQUENCE NUM = n'
} CalendarAigesState;

// 44 bytes
typedef struct CalendarTaskWork
{
    u32 state;                    // 0x00. See CalendarTaskState.
    KwlnTask* debugCursor;        // 0x04. Red cursor for the debug menu.
    KwlnTask* debugCursorBg;      // 0x08. Blue background for the debug menu. The Answer's stop request stores its 60-frame count-down here
    KwlnTask* actionTask;         // 0x0c. Current time-of-day action task.
    KwlnTask* dayPartsTask;       // 0x10. The date / time HUD task (H_DayPartsDraw).
    u32 pad_14;               // 0x14
    u32 pad_18;               // 0x18
    u32 pad_1c;               // 0x1c
    u32 stopDelay;                // 0x20. Frames remaining before task termination.
    u32 advanceTime;              // 0x24. Whether the ADVANCE_TIME state advances the clock after the current action.
    u32 pad_28;               // 0x28
} CalendarTaskWork;

extern s16 gNumOfDaysInMonths[CALENDAR_MONTH_MAX - 1];

s32 clndGetMonthFromDaysSinceApr5(s32 daysSinceApr5);
s32 clndGetDaysSinceStartFromDate(s32 month, s32 day);
s32 clndGetCurrentMonth(void);
s32 clndGetDayOfMonthFromDaysSinceApr5(s32 daysSinceApr5);
s32 clndGetCurrentDay(void);
s32 clndGetWeekDay(s32 daysSinceApr5);
u32 clndGetCurrentWeekDay();
s32 clndIsHolidayOrSunday(void);
u32 clndIsDateInRange(u32 startMonth, u32 startDay, u32 endMonth, u32 endDay);
u32 clndIsDateInRangeFromDate(u32 monthToTest, u32 dayToTest, u32 startMonth, u32 startDay, u32 endMonth, u32 endDay);
int clndIsDateInRangeFromStart(u32 month, u32 day, u32 range);
void clndReqSkip();
KwlnTask* clndCreateTask(void);
KwlnTask* clndCreateNewGameTask(void);
KwlnTask* clndCreateAigesCalendarTask(KwlnTask* parent);
u8 clndGetCurrentMoonPhase(void);
u8 clndGetMoonPhase(u32 daysSinceApr5);

/* One row of the scenario table event/AEGIS_seq.bin is loaded into (gCalendarScenarioTable, 0083ab30), read by the calendar task. */
typedef struct CalendarScenarioEntry
{
    u16 procedure;
    u8 argument;
    u8 mode;
    u8 month;
    u8 day;
    u8 time;
    u8 pad_07;
    s16 flagsOn[10];
    s16 flagsOff[6];
} CalendarScenarioEntry;
extern CalendarScenarioEntry gCalendarScenarioTable[]; // 0083ab30

u32 clndScrCmd_SET_DATE();
void clndAbortAction(void);
u32 datCreateEquipmentWithRank(s16 id, u8 rank, u8 effect, DatEquipment* out);
s32 clndFindNextHolidayOrSunday(s16 *month, s16 *day);

#endif