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

/* The task flag setters reserve both the state nibble and the high nibble. */
#define KWLNTASK_SETTABLE_FLAGS_MASK 0x0ffffff0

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

/* Tasks run in ascending priority order. Slot names come from the retail task label
 * at that priority, not necessarily the task occupying it here. PLUS / MINUS names
 * give an offset from such a slot; unanchored priorities stay numeric. */
#define KWLN_PRIO_3D_DRAW                           5 /* '3D Draw' */
#define KWLN_PRIO_GAME_ROOT_BASE                   10 /* 'game root' */
#define KWLN_PRIO_COMU_TIMER                       14 /* 'comuTimerProcess' */
#define KWLN_PRIO_EVENT_VIEWER                     15 /* '(ZikkiPlayMode)EventViewer' */
#define KWLN_PRIO_EVENT_VIEWER_PLUS_1              16
#define KWLN_PRIO_KOSAKA_EPL                       20 /* 'epl(kosaka)' */
#define KWLN_PRIO_FR_STATUS_DISP                  100 /* 'H_FRStatusDisp' */
#define KWLN_PRIO_SCENE_MANAGER                   110 /* 'SceneManager Task' */
#define KWLN_PRIO_EFFECT_PROGRAM                 1034 /* 'effect_program' */
#define KWLN_PRIO_SHADOW_MAP_CAMERA              2068 /* 'shadow map camera' */
#define KWLN_PRIO_SHADOW_NODE                    2069 /* 'shadow node(camera all clear)' */
#define KWLN_PRIO_FIELD_OPAQUE_OBJECT            2071 /* 'draw opac field object' */
#define KWLN_PRIO_BATTLE_DRAW_3D                 2081 /* 'battle_draw_3d' */
#define KWLN_PRIO_EFFECT_BACK                    2083 /* 'effect_back' */
#define KWLN_PRIO_DRAW_CHARACTER_MODEL           2084 /* 'draw character model' */
#define KWLN_PRIO_EFFECT_ATTACH                  2095 /* 'effect_attach' */
#define KWLN_PRIO_LMAP_MODEL                     2097 /* 'y_lmap_model proc' */
#define KWLN_PRIO_3D_DRAW_BEGIN                  2098 /* '3D Draw Begin' */
#define KWLN_PRIO_3D_DRAW_BEGIN_PLUS_11          2109
#define KWLN_PRIO_EFFECT_3D                      3133 /* 'effect_3d' */
#define KWLN_PRIO_3D_DRAW_END                    4167 /* '3D Draw End' */
#define KWLN_PRIO_DRAW_PERSONA_MODEL             4168 /* 'draw persona model' */
#define KWLN_PRIO_BATTLE_DRAW_3D_FRONT           4169 /* 'battle_draw_3d_front' */
#define KWLN_PRIO_AFTER_EFFECT_RENDER            4170 /* 'after effect render' */
#define KWLN_PRIO_RENDER_TEX_FOR_SHADOW          4171 /* 'renderTex for shadow' */
#define KWLN_PRIO_FIELD_TRANS_OBJECT             4172 /* 'draw trans field object' */
#define KWLN_PRIO_FIELD_TRANS                    4173 /* 'draw trans field' */
#define KWLN_PRIO_FIELD_TRANS_PLUS_1             4174
#define KWLN_PRIO_EFFECT_FRONT                   4182 /* 'effect_front' */
#define KWLN_PRIO_FIELD_TRANS_SORT               4183 /* 'draw trans field(sort)' */
#define KWLN_PRIO_EFFECT_CROSSFADE               4185 /* 'effect_crossfade' */
#define KWLN_PRIO_EFFECT_CUSTOM                  4186 /* 'effect_custom' */
#define KWLN_PRIO_FIELD_ICON_MODE_1           0x1058
#define KWLN_PRIO_2D_DRAW_BEGIN       4196 /* '2D Draw Begin' */
#define KWLN_PRIO_2D_DRAW_BEGIN_PLUS_1           4197
#define KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11 4207 /* 0x106f: not a retail task name, KWLN_PRIO_2D_DRAW_BEGIN + 11; the base priority of the calendar, y_smap / y_boxfill / y_TimeLimit draw, cut-in and file setup tasks */
#define KWLN_PRIO_2D_DRAW_BEGIN_PLUS_12 4208 /* 0x1070: not a retail task name, KWLN_PRIO_2D_DRAW_BEGIN + 12 */
#define KWLN_PRIO_2D_DRAW_PRE_END     5231 /* '2D Draw Pre End' */
#define KWLN_PRIO_2D_DRAW_END         5241 /* '2D Draw End' */
#define KWLN_PRIO_FCL_COMBINE_DRAW_SP            5242 /* 'fclCmbEffDrawSP' */
#define KWLN_PRIO_3D_ON_2D_ZCLEAR     5243 /* '3D on 2D Zclear' */
#define KWLN_PRIO_3D_ON_2D_DRAW_BEGIN_MINUS_1 5244 /* 0x147c: not a retail task name, KWLN_PRIO_3D_ON_2D_DRAW_BEGIN - 1 */
#define KWLN_PRIO_3D_ON_2D_DRAW_BEGIN 5245 /* '3D on 2D Draw Begin' */
#define KWLN_PRIO_2D_DRAW_PRE_END_PLUS_25        5256
#define KWLN_PRIO_EFFECT_2D                      5266 /* 'effect_2d' */
#define KWLN_PRIO_DRAW_BUSTUP         5276 /* 'drawBustupProc' */
#define KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_10     6310
#define KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_9      6311
#define KWLN_PRIO_ETC_DRAW_MINUS_21              6314
#define KWLN_PRIO_ETC_DRAW_MINUS_20              6315
#define KWLN_PRIO_3D_ON_2D_DRAW_END   6320 /* '3D on 2D Draw End' */
#define KWLN_PRIO_EFFECT_BUSTUP                  6321 /* 'effect_bustup' */
#define KWLN_PRIO_GOJITU_DAY_PARTS_DRAW          6322 /* 'GojituDayPartsDraw' */
#define KWLN_PRIO_ETC_DRAW_BEGIN      6323 /* 'etc Draw Begin' */
#define KWLN_PRIO_ETC_DRAW_MINUS_11              6324
#define KWLN_PRIO_ETC_DRAW_MINUS_10              6325
#define KWLN_PRIO_ETC_DRAW_MINUS_9               6326
#define KWLN_PRIO_ETC_DRAW_MINUS_8               6327
/* Common H_Maestro_CreateTask slot in Camp. The task tree's full draw order is
 * needed to distinguish this slot from its neighbours (0x18be..0x18c1, 0x1cd7). */
#define KWLN_PRIO_MAESTRO_18BD       0x18bd
#define KWLN_PRIO_ETC_DRAW_MINUS_1               6334
#define KWLN_PRIO_ETC_DRAW           6335 /* 'etc Draw' */
#define KWLN_PRIO_ETC_DRAW_PLUS_1    6336 /* not a retail task name: KWLN_PRIO_ETC_DRAW + 1, the slot right above 'etc Draw'; the PerEfect2 / Mixraid cut-in players and their draw children, 'h_mix_word*_draw', 'h_DayChgDraw', 'h_Time25ChgDraw' and 'CustomEvent GameOver' are created here */
#define KWLN_PRIO_ETC_DRAW_PLUS_2                6337
#define KWLN_PRIO_BATTLE_ENCOUNT_FADE            7359 /* 'battle_encount_fade' */
#define KWLN_PRIO_MC_PROC_DRAW                   7364 /* 'mcProcDraw' */
#define KWLN_PRIO_MC_WND_PROC_DRAW               7369 /* 'mcWNDProcDraw' */
#define KWLN_PRIO_ETC_DRAW_END_MINUS_1        0x1cd2
#define KWLN_PRIO_ETC_DRAW_END        7379 /* 'etc Draw End' */
#define KWLN_PRIO_EFFECT_FADE                    7380 /* 'effect_fade' */
#define KWLN_PRIO_DAY_PARTS                      7381 /* 'H_DayPartsDraw' */
#define KWLN_PRIO_NOW_LOADING                    7382 /* 'NOW LOADING' */
#define KWLN_PRIO_SFD_PLAY                       7383 /* 'H_SfdPlay' */
#define KWLN_PRIO_EDSR_DRAW                      7384 /* 'edsr draw' */
#define KWLN_PRIO_SHOW_RASTER         7396 /* '<<< show raster >>>' */
#define KWLN_PRIO_ICON_EPL_DESTROY               7407 /* 'IconEplDestroyDell' */

/* kwlnTaskUpdate's skip ranges (half open). The band kwlnTaskUpdate skips while KWLN_FLAG_HOLD_DRAW_TASKS or KWLN_FLAG_ERR is set: from k_sceneDraw.c's first task
 * ('draw opac field', 0x816 = 2070) to just past '<<< show raster >>>' (7396), with the UI and loader tasks scheduled between them. */
#define KWLN_PRIO_DRAW_FIRST 0x816
#define KWLN_PRIO_DRAW_END   0x1CE6
/* kwlnTaskUpdate skips the corresponding priority range while a gate is set. Range A is unmapped.
 * Range B is [KWLN_PRIO_GATE_B_BEGIN, KWLN_PRIO_GATE_B_END) = [4196, 7386): from '2D Draw Begin' (4196) through 7385, so it also holds H_SfdPlay (7383) and
 * 'edsr draw' (7384) beyond 'etc Draw End' (7379); 7385 is inside the range though no task is known there. k_vpad.c
 * closes gate B for the kwlnTaskMain call during screenshot capture, then reopens it. */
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
    KwlnTask* prevCopy;             // 0x48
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
void kwlnTaskDisableFlags(KwlnTask* task, u32 flags, u32 scope);
void kwlnTaskSetPriorityGateB(u32 enabled);
u32 kwlnTaskIsPriorityGateBOpen(void);
void kwlnTaskMoveAfter(KwlnTask* sourceTask, KwlnTask* task);
void kwlnTaskMoveBefore(KwlnTask* sourceTask, KwlnTask* task);

#endif