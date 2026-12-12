#ifndef Y_NAMEENTRY_H
#define Y_NAMEENTRY_H

/* Name-entry screen of src/Yajima/y_timeLimit.c: the tween "track" API and the work of the
 * screen task. Layouts follow the Persona 4 twins (NameEntryWork in its name_entry_internal.h);
 * the P3 task is 0x1c68 bytes, the P4 one has a trailing background frame counter. */

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Yajima/y_timeLimitTwinTypes.h"

/* Tween tracks: the callers hand over the address of a NameTweenState inside the screen work. */

/* Queues the mode transition key of the name grid; task is the address of the screen task. */

typedef struct NameEntrySelectionTweens {
    NameTweenState slide;       /* 0x00 */
    NameTweenState pulse;       /* 0x98 */
} NameEntrySelectionTweens;

/* A selection button: 0 unavailable (drawn at half strength), 1 available, 3 not shown yet (it slides in). */
typedef struct YNameEntrySlot {
    s16 status;                 /* 0x00 */
    s16 shown;                  /* 0x02 the status yTimeLimitDrawButton last started a tween for */
} YNameEntrySlot;

/* Work of the name-entry screen task (0x1c68 bytes, allocated by the launcher Y_TimeLimit_UpdateMNameEntryTask). */
typedef struct YNameEntryWork {
    s32 unused0000;                       /* 0x0000. unused: written 0 by Y_TimeLimit_UpdateMNameKeyProcTask case 0, never read */
    s32 phase;                  /* 0x0004 */
    s32 transitionStarted;      /* 0x0008 set while a reveal tween has been queued */
    s32 transitionStep;         /* 0x000c */
    s32 mode;                   /* 0x0010 step of the confirmation message window */
    s32 state;                  /* 0x0014 */
    s32 timer;                  /* 0x0018 frame counter of the reveal steps */
    s32 cursorColumn;           /* 0x001c */
    s32 cursorRow;              /* 0x0020 */
    s32 cellIndex;              /* 0x0024 */
    s32 previousColumn;         /* 0x0028 */
    s32 previousRow;            /* 0x002c */
    s32 previousCellIndex;      /* 0x0030 */
    s32 changedColumn;          /* 0x0034 */
    s32 changedRow;             /* 0x0038 */
    s32 changedCellIndex;       /* 0x003c */
    u8 pad_40[0xa0];            /* 0x0040 */
    NameTweenState cursorPulse; /* 0x00e0 */
    NameTweenState background;  /* 0x0178 */
    NameTweenState rowOrigin;   /* 0x0210 */
    NameTweenState modeTransition; /* 0x02a8 */
    NameTweenState cells[24];   /* 0x0340 four columns of six rows */
    NameTweenState rows[6];     /* 0x1180 */
    NameEntrySelectionTweens selection[6]; /* 0x1510 */
    s32 idleFrames;               /* 0x1c30 */
    s32 rowTransitionMode;               /* 0x1c34 */ // Provisional name: runev2 ne1-name: 0 until flip 10242, then 1 exactly on the 8th Cross of the route (the caret moves to the second row of the name box) and it stays 1; the value 2 (L1 back across the row boundary, y_timeLimit.c:1273) was never set and no picture of the row slide was taken
    YNameEntrySlot slot[6];     /* 0x1c38 */
    s32 selectionFlash[6];      /* 0x1c50 */
} YNameEntryWork;

typedef char NameTweenEntrySize[(sizeof(NameTweenEntry) == 0x20) ? 1 : -1];
typedef char NameTweenStateSize[(sizeof(NameTweenState) == 0x98) ? 1 : -1];
typedef char YNameEntryWorkSize[(sizeof(YNameEntryWork) == 0x1c68) ? 1 : -1];

/* YNameEntryWork.state. */
enum YNameEntryState {
    Y_NAME_ENTRY_CONFIRM_AND_EXIT = 3,
};

/* Circle-button erase operations in yTimeLimitUpdateInput. */
enum YNameEraseOp {
    Y_NAME_ERASE_PAGE_CELL = 10,
    Y_NAME_ERASE_ROW0_SHIFT_LEFT = 20,
    Y_NAME_ERASE_ROW0_BLANK_CELL = 21,
    Y_NAME_ERASE_ROW1_SHIFT_LEFT = 30,
    Y_NAME_ERASE_ROW1_BLANK_CELL = 31,
};

/* YNameEntryLauncher.phase. */
enum YNameLaunchPhase {
    Y_NAME_LAUNCH_WAIT_PACK_AND_CREATE_SCREEN = 2,
    Y_NAME_LAUNCH_CLEAR_UNUSED = 3, // Provisional name: The zeroed word is unread; clearing it is the only side effect beside the phase change.
    Y_NAME_LAUNCH_WAIT_SCREEN_END = 5,
    Y_NAME_LAUNCH_STOP = 6,
};

/* NameTweenState.flags: appending a key activates the track and clears FINISHED; a finished track may still be active. */
#define Y_NAME_TWEEN_ACTIVE   0x1
#define Y_NAME_TWEEN_FINISHED 0x2u

#endif
