#ifndef KWLNTASK_H
#define KWLNTASK_H

#include "Utils.h"

#define KWLNTASK_STATE_MASK 0xF

#define KWLNTASK_GET_STATE(task)        ((task)->stateAndFlags & KWLNTASK_STATE_MASK)
#define KWLNTASK_SET_STATE(task, state) \
        ((task)->stateAndFlags = ((task)->stateAndFlags & ~KWLNTASK_STATE_MASK) | (state))
#define KWLNTASK_RESET_STATE(task) \
        ((task)->stateAndFlags = ((task)->stateAndFlags) & ~KWLNTASK_STATE_MASK)

#define KWLNTASK_CONTINUE ((void*)0)
#define KWLNTASK_STOP     ((void*)0xFFFFFFFF)

#define KWLNTASK_FLAG_DISABLE_PAD (1 << 4) // 0x10. Present a neutral controller state to the task update.
#define KWLNTASK_FLAG_SUSPENDED   (1 << 5) // 0x20. Exclude the task from scheduler updates.

typedef enum
{
    KWLNTASK_STATE_NULL,
    KWLNTASK_STATE_STAGED,
    KWLNTASK_STATE_RUNNING,
    KWLNTASK_STATE_DESTROY
} KwlnTaskState;

/* The `scope` argument of kwlnTaskSetFlags / kwlnTaskEnableFlags / kwlnTaskDisableFlags: which tasks the flags are applied to (kwlnTaskSetFlags' `switch (scope)`).
 * Names and evidence: the w6-sys enum proposals and their review (docs/notes/recovery-inventory-64.md). */
typedef enum KwlnTaskScope
{
    KWLNTASK_SCOPE_SELF = 0,       /* only `task` (asserts on NULL) */
    KWLNTASK_SCOPE_ALL_OTHERS = 1, /* every task of the staged, running and destroy lists except `task` */
    KWLNTASK_SCOPE_HIERARCHY = 2,  /* the task and all its descendants (kwlnTaskSetFlagsRecursive) */
    KWLNTASK_SCOPE_ALL = 3         /* every task of the three lists */
} KwlnTaskScope;

/* The priorities of the draw skeleton tasks kwlnRootCreate* register (kwlnRoot.c; tasks run in ascending priority order). Each name is the retail task-name string passed
 * with the priority to kwlnTaskInit. Other units' tasks use the numbers between them as literals and keep them.
 * A `_PLUS_n` name states only the arithmetic (n slots above a retail-named task); it is not a task name of its own. */
#define KWLN_PRIO_2D_DRAW_BEGIN       4196 /* '2D Draw Begin' */
#define KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11 4207 /* 0x106f: not a retail task name, KWLN_PRIO_2D_DRAW_BEGIN + 11; the base priority of the calendar, y_smap / y_boxfill / y_TimeLimit draw, cut-in and file setup tasks */
#define KWLN_PRIO_2D_DRAW_PRE_END     5231 /* '2D Draw Pre End' */
#define KWLN_PRIO_2D_DRAW_END         5241 /* '2D Draw End' */
#define KWLN_PRIO_3D_ON_2D_ZCLEAR     5243 /* '3D on 2D Zclear' */
#define KWLN_PRIO_3D_ON_2D_DRAW_BEGIN 5245 /* '3D on 2D Draw Begin' */
#define KWLN_PRIO_DRAW_BUSTUP         5276 /* 'drawBustupProc' */
#define KWLN_PRIO_3D_ON_2D_DRAW_END   6320 /* '3D on 2D Draw End' */
#define KWLN_PRIO_ETC_DRAW_BEGIN      6323 /* 'etc Draw Begin' */
/* Common H_Maestro_CreateTask slot in Camp. The task tree's full draw order is
 * needed to distinguish this slot from its neighbours (0x18be..0x18c1, 0x1cd7). */
#define KWLN_PRIO_MAESTRO_18BD       0x18bd
#define KWLN_PRIO_ETC_DRAW           6335 /* 'etc Draw' */
#define KWLN_PRIO_ETC_DRAW_PLUS_1    6336 /* not a retail task name: KWLN_PRIO_ETC_DRAW + 1, the slot right above 'etc Draw'; the PerEfect2 / Mixraid cut-in players and their draw children, 'h_mix_word*_draw', 'h_DayChgDraw', 'h_Time25ChgDraw' and 'CustomEvent GameOver' are created here */
#define KWLN_PRIO_ETC_DRAW_END        7379 /* 'etc Draw End' */
#define KWLN_PRIO_SHOW_RASTER         7396 /* '<<< show raster >>>' */

/* kwlnTaskUpdate's skip ranges (half open). The band kwlnTaskUpdate skips while KWLN_FLAG_HOLD_DRAW_TASKS or KWLN_FLAG_ERR is set: from k_sceneDraw.c's first task
 * ('draw opac field', 0x816 = 2070) to just past '<<< show raster >>>' (7396), with the UI and loader tasks scheduled between them. */
#define KWLN_PRIO_DRAW_FIRST 0x816 // Provisional name: the band ends are read from two task priorities (k_sceneDraw.c's first task, just past "<<< show raster >>>"); "draw / UI band" is the description.
#define KWLN_PRIO_DRAW_END   0x1CE6 // Provisional name: see DRAW_FIRST: the exclusive end is 2 past the last named task.
/* The ranges sTaskPriorityGateA / sTaskPriorityGateB suspend while the gate is set (the names are those two statics; what is unmapped is which tasks the ranges cover). No code ever sets either gate (kwlnTaskSetPriorityGateB has no caller, only a getter whose result k_spipe.c
 * discards); the tasks in range A were not mapped, range B covers the draw tasks of kwlnRoot.c from '2D Draw Begin' (4196) up to 'etc Draw End' (7379). */
#define KWLN_PRIO_GATE_A_BEGIN 0x833
#define KWLN_PRIO_GATE_A_END   0x103E
#define KWLN_PRIO_GATE_B_BEGIN 0x1064
#define KWLN_PRIO_GATE_B_END   0x1CDA

typedef struct KwlnTask KwlnTask;

typedef void* (*KwlnTaskUpdateFunc)(KwlnTask* task);
typedef void  (*KwlnTaskDestroyFunc)(KwlnTask* task);

// 104 bytes
struct KwlnTask
{
    char name[24];                // 0x00
    u32 nameHash;                 // 0x18. Sum of each char of the name
    u32 stateAndFlags;            // 0x1c. bits 0 to 3 are for state, bits 4 to 31 are maybe for flags. See enum 'KwlnTaskState'
    u32 priority;                 // 0x20
    u32 unused0024;                   // 0x24. kwlnTaskInit, kwlnTaskInitEx and kwlnTaskMain store 0; nothing reads it
    u32 timer;                    // 0x28. Number of frames since the creation of the task
    s32 runningDelay;             // 0x2c. Number of frames until the task can transition from state 'CREATED' to 'RUNNING'
    s32 destroyDelay;             // 0x30. Number of frames until task can be destroyed
    KwlnTaskUpdateFunc update;    // 0x34. return KWLN_TASK_CONTINUE to continue, return KWLN_TASK_STOP to destroy
    KwlnTaskDestroyFunc destroy;  // 0x38
    void* workData;               // 0x3c. Pointer to data specific to the current task
    KwlnTask* next;               // 0x40
    KwlnTask* prev;               // 0x44
    KwlnTask* prevCopy;             // 0x48 // Provisional name: the exact intent (re-walk after a task destroyed itself) is inferred; the name says only that it is a stale copy of prev
    KwlnTask* parent;             // 0x4c
    KwlnTask* child;              // 0x50. First child of the task
    KwlnTask* sibling;            // 0x54. Next task sharing the same parent
    s32 unused0058;                   // 0x58. kwlnTaskInit / kwlnTaskInitEx store 0; nothing reads it
    s32 unused005c;                   // 0x5c. kwlnTaskInit / kwlnTaskInitEx store 0; nothing reads it
    s32 unused0060;                   // 0x60. kwlnTaskInit / kwlnTaskInitEx store 0; nothing reads it
    s32 unused0064;                   // 0x64. kwlnTaskInit / kwlnTaskInitEx store 0; nothing reads it
};

u32 kwlnTaskMain(void);

void kwlnTaskPrintRecursive(const KwlnTask* task, s32 indentDepth);
void kwlnTaskPrintTrees();
KwlnTask* kwlnTaskCreate(KwlnTask* parentTask, const char* name, u32 priority, KwlnTaskUpdateFunc update, KwlnTaskDestroyFunc destroy, void* workData);
KwlnTask* kwlnTaskCreateWithAutoPriority(KwlnTask* parentTask, u32 priority, const char* name, KwlnTaskUpdateFunc update, KwlnTaskDestroyFunc destroy, void* workData);
KwlnTask* kwlnTaskInit(const char* name, u32 priority, KwlnTaskUpdateFunc update, KwlnTaskDestroyFunc destroy, void* workData);
KwlnTask* kwlnTaskInitEx(const char* name, u32 priority, s32 runningDelay, s32 destroyDelay, KwlnTaskUpdateFunc update, KwlnTaskDestroyFunc destroy, void* workData);
u8 kwlnTaskDestroyWithHierarchyByName(const char* name);
u8 kwlnTaskDestroyWithHierarchy(KwlnTask* task);
u32 kwlnTaskGetState(KwlnTask* task);
KwlnTask* kwlnTaskGetTaskByName(const char* name);
KwlnTask* kwlnTaskGetUpdating();
u32 kwlnTaskExists(KwlnTask* task);
u32 kwlnTaskGetTimer(KwlnTask* task);
void kwlnTaskSetWorkData(KwlnTask* task, void* workData);
void* kwlnTaskGetWorkData(KwlnTask* task);
void kwlnTaskAddChild(KwlnTask* parentTask, KwlnTask* childTask);
void kwlnTaskDetachParent(KwlnTask* childTask);
void kwlnTaskEnableFlags(KwlnTask* task, u32 flags, u32 scope);

#endif