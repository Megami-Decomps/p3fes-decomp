#ifndef DAT_CALENDAR_CONDITION_H
#define DAT_CALENDAR_CONDITION_H

#include "type.h"

/* Condition codes of clndIsDateConditionMet (the data rows carry them: ComuFixedSchoolScene.day, ComuSasoiBlackout). Any other value is
 * (week of the month, weeks starting on Sunday) * 10 + weekday + 1. */
typedef enum CalendarCondition {
    CALENDAR_COND_DATE = 0, /* the given month / day */
    CALENDAR_COND_SUNDAY = 1, /* 1..7: the weekday, Sunday .. Saturday */
    CALENDAR_COND_MONDAY = 2,
    CALENDAR_COND_TUESDAY = 3,
    CALENDAR_COND_WEDNESDAY = 4,
    CALENDAR_COND_THURSDAY = 5,
    CALENDAR_COND_FRIDAY = 6,
    CALENDAR_COND_SATURDAY = 7,
    CALENDAR_COND_HOLIDAY_OR_SUNDAY = 100,
    CALENDAR_COND_NOT_SUNDAY = 101
} CalendarCondition;

u32 clndIsDateConditionMet(s32 condition, s32 month, s32 day);

#endif
