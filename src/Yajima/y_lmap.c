#include "include_asm.h"
#include "Yajima/y_misc_internal.h"
#include "Yajima/y_lmap.h"
#include "Yajima/y_misc_callees.h"
#include "rw/rwcore.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Scene/mt_scene.h"
#include "h_cdvd.h"
#include "fr_font_internal.h"
#include "h_fade.h"
#include "h_snd.h"
#include "datCalendar.h"
#include "Script/scrScriptProcess.h"
#include "Kosaka/k_view.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "h_maestro.h"
#include "h_pad.h"
#include "uttmx.h"
#include "h_cutin.h"
#include "libm.h"
#include "temporary.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "h_cdvdFiles.h"

/* Yajima's lmap (map-of-the-labyrinth) support: the "y_lmap proc" loader task and the setters of the screen-sprite
 * tasks the lmap draws with. The 0x421760..0x423fe0 tail of what used to be src/sce/mc.c; the strings "field/script/lmap.bf",
 * "lmap/lmap_dat" and "y_lmap proc" are in its rodata. */

/* YLmapMenuWork.state. */
enum YLmapMenuState {
    Y_LMAP_MENU_RESET_SLIDE = 2,
    Y_LMAP_MENU_SLIDE_IN = 3,
    Y_LMAP_MENU_PLACE_SPRITES = 4,
    Y_LMAP_MENU_SELECT = 5,
    Y_LMAP_MENU_COLLAPSE_TO_SELECTION = 6,
    Y_LMAP_MENU_SELECTION_RELEASED = 10, // Provisional name: The menu parks at 10 after the selection is released; resumption and any other entry paths are unverified.
    Y_LMAP_MENU_DRAW_COLLAPSED = 12,
    Y_LMAP_MENU_STOP = 13,
};

/* YLmapProcWork.state. */
enum YLmapProcState {
    Y_LMAP_PROC_START_SCRIPT = 2,
    Y_LMAP_PROC_WAIT_SCRIPT = 3,
    Y_LMAP_PROC_LOAD_SCENE = 4,
    Y_LMAP_PROC_WAIT_SCENE = 5,
    Y_LMAP_PROC_SET_CAMERA_AND_BGM = 6,
    Y_LMAP_PROC_CREATE_MODEL_AND_MENU = 7,
    Y_LMAP_PROC_WAIT_CHILDREN = 8,
    Y_LMAP_PROC_WAIT_FADE = 9,
    Y_LMAP_PROC_SELECT_PLACE = 10,
    Y_LMAP_PROC_ADVANCE_TO_ROUTE_WAIT = 11, // Provisional name: No separate route-start operation occurs in 11. Its timing function between dispatch and first poll is uncertain.
    Y_LMAP_PROC_WAIT_ROUTE_SCRIPT = 12,
    Y_LMAP_PROC_BEGIN_QUIT = 14,
    Y_LMAP_PROC_DONE = 15,
};

/* Work of the "y_lmap proc" task: a state machine that loads field/script/lmap.bf and lmap/lmap_dat (Y_Misc_UpdateLmapProcTask). */
typedef struct YLmapProcWork
{
    s32 state;              /* 0x00 */
    u8 pad_0004[0xc];     /* 0x04 */
    u8 unused0010;                        /* 0x0010. unused: written 1 by Y_Misc_CreateLmapProcTask, never read */
    u8 unused0011;                        /* 0x0011. unused: written 6 (2 when param[3] == 2) by Y_Misc_CreateLmapProcTask, never read */
    u8 pad_0012[0x26];    /* 0x12 */
    s8 param[4];            /* 0x38 the four byte arguments of the creator */
    s8 location;            /* 0x3c the lmap location the menu and the map show */
    u8 pad_003d[3];       /* 0x3d */
    KwlnTask* menuTask;     /* 0x40 the lmap menu task */
    u8 pad_0044[0x18];    /* 0x44 */
    KwlnTask* scriptTask;   /* 0x5c task created from the lmap script */
    HCdvd* scriptRequest;   /* 0x60 */
    u32 scriptSize;         /* 0x64 */
    void* scriptBuffer;     /* 0x68 copy of the script, released with the task */
    u8 pad_006c[4];       /* 0x6c */
    HCdvd* dataRequest;     /* 0x70 request of lmap/lmap_dat */
    u8 pad_0074[0x1c];    /* 0x74 */
    KwlnTask* mapTask;      /* 0x90 the lmap map task */
    u8 pad_0094[8];       /* 0x94 */
} YLmapProcWork;

/* Work of a boxfill sprite task: four vertex colours, a rectangle, a depth and a position (400 bytes). */
typedef struct YBoxFillWork
{
    s8 state;               /* 0x000 */
    u8 pad_0001[0xf];     /* 0x001 */
    RwIm2DVertex vertex[4]; /* 0x010 */
    YajimaColor color[4];   /* 0x110 */
    YSpriteRect rect;       /* 0x120 */
    f32 depth;              /* 0x130 */
    YajimaVec2 position;    /* 0x134 */
    s16 unused013c;                       /* 0x013c. unused: written 0 by Y_Misc_CreateBoxfillProcTask, never read */
    s8 shown;               /* 0x13e */
} YBoxFillWork;

/* One six-byte slot of the lmap menu (the first halfword is the value the menu clears). */
typedef struct YLmapMenuEntry
{
    u16 value;              /* 0x00 */
    u16 pad_0002[2];      /* 0x02 */
} YLmapMenuEntry;

/* Three halfwords of eased animation state per slot: the second counts the frames of the current ease. */
typedef struct YLmapMenuAnim
{
    s16 unused0000;                       /* 0x0000. unused: zeroed with the slot ease records by Y_Misc_UpdateLMapMenuProcTask, never read */
    s16 frame;              /* 0x02 */
    s16 unused0004;                       /* 0x0004. unused: zeroed with the slot ease records by Y_Misc_UpdateLMapMenuProcTask, never read */
} YLmapMenuAnim;

/* Work of the lmap menu task: a state byte, six-byte entries, a count, the entry ids and the selected entry (0x1c4 bytes). */
typedef struct YLmapMenuWork
{
    s8 state;                   /* 0x00 */
    u8 pad_0001[0x51];        /* 0x01 */
    YLmapMenuEntry entry[5];    /* 0x52 the value of a sixth entry is at 0x70 (its tail overlaps slotCell[0]) */
    u8 pad_0070[4];           /* 0x70 */
    s32 slotCell[6];            /* 0x74 -1 for none */
    s16 unused008c;                       /* 0x008c. unused: written 0 by Y_Misc_CreateLMapMenuProcTask, never read */
    s8 count;                   /* 0x8e */
    s8 slotId[6];               /* 0x8f */
    s8 slideInStarted;          /* 0x95 */
    s8 selected;                /* 0x96 */
    u8 pad_0097[0x2d];        /* 0x97 */
    s8 unused00c4;                        /* 0x00c4. unused: written 0 by Y_Misc_CreateLMapMenuProcTask, never read */
    u8 pad_00c5[3];           /* 0xc5 */
    MaestroBlobNode* pack;      /* 0xc8 the sprite pack of the menu */
    MaestroRenderNode* sprite[25]; /* 0xcc */
    MaestroRenderNode* cellFront[6]; /* 0x130 */
    MaestroRenderNode* cellBack[6];  /* 0x148 */
    s16 slideInFrame;                /* 0x160 */
    s16 unused0162;                       /* 0x0162. unused: written 0 by Y_Misc_UpdateLMapMenuProcTask state 2, never read */
    s16 alpha;                  /* 0x164 */
    YLmapMenuAnim anim[6];      /* 0x166 */
    u8 pad_018a[2];          /* 0x18a */
    YajimaVec2 cellPos[6];      /* 0x18c */
    s8 delay[6];                /* 0x1bc */
    u8 pad_01c2[2];          /* 0x1c2 */
} YLmapMenuWork;

extern KwlnTask* gYLmapProcTask;

void Y_Misc_FreeScrCmdState(void);
void* Y_Misc_UpdateLmapProcTask(KwlnTask* task);
void Y_Misc_InitScrCmdState(void);
KwlnTask* Y_Misc_CreateLMapMenuProcTask(KwlnTask* parent, s8 slot0, s8 slot1, s8 slot2, s8 slot3, s8 slot4, s8 slot5, s8 location);
s8 Y_Misc_GetLMapMenuSelectedPlace(KwlnTask* task);
s8 Y_Misc_IsLMapMenuPlaceChosen(KwlnTask* task);
void Y_Misc_ReleaseLMapMenuSelection(KwlnTask* task);
s32 Y_Misc_IsLMapMenuReady(KwlnTask* task);
void Y_Misc_SelectLMapMenuPlace(KwlnTask* task, s8 slotId);
void Y_Misc_StartLMapMenuSlideIn(KwlnTask* task);
void Y_Misc_PlaceLMapMenuSprites(KwlnTask* task);
void* Y_Misc_UpdateBoxfillProcTask(KwlnTask* task);
void* Y_Misc_UpdateLMapMenuProcTask(KwlnTask* task);

// FUN_00421760
KwlnTask** Y_Misc_GetLmapProcTaskSlot(void)
{
    return &gYLmapProcTask;
}

// FUN_00421770
void* Y_Misc_UpdateLmapProcTask(KwlnTask* task)
{
    YLmapProcWork* work;
    RwMatrix matrix;

    work = task->workData;
    switch (work->state)
    {
        case 0:
            Y_Misc_InitScrCmdState();
            work->scriptRequest = H_Cdvd_Request("field/script/lmap.bf", 0);
            work->state = 1;
            break;
        case 1:
            if (H_Cdvd_IsFileLoaded(work->scriptRequest) == 0)
            {
                break;
            }
            work->dataRequest = H_Cdvd_Request("lmap/lmap_dat", 1);
            work->state = 2;
        case Y_LMAP_PROC_START_SCRIPT:
            if (H_Cdvd_IsFileLoaded(work->dataRequest) != 0)
            {
                /* (u16): retail reads the file size with lhu for the allocation and the copy length (0x00421834, 0x00421864), with lw for the stored size. */
                work->scriptBuffer = RwCalloc(1, (u16)work->scriptRequest->request.fileSize, rwMEMHINTDUR_GLOBAL);
                work->scriptSize = work->scriptRequest->request.fileSize;
                memcpy(work->scriptBuffer, work->scriptRequest->request.fileMemory, (u16)work->scriptRequest->request.fileSize);
                work->scriptTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, work->scriptBuffer, work->scriptSize, 0);
                if (work->scriptRequest != NULL)
                {
                    H_Cdvd_Destroy(work->scriptRequest);
                    work->scriptRequest = NULL;
                }
                work->state = 3;
            }
            break;
        case Y_LMAP_PROC_WAIT_SCRIPT:
            if (kwlnTaskExists(work->scriptTask) == 0)
            {
                work->state = 4;
            }
            break;
        case Y_LMAP_PROC_LOAD_SCENE:
            MT_Scene_Load(FLD_MAJOR_CITY, 1);
            MT_Scene_SetAltMinorId(K_Fldrc_GetAltMinorId(FLD_MAJOR_CITY, 1));
            work->state = 5;
        case Y_LMAP_PROC_WAIT_SCENE:
            if (MT_Scene_TryLoadFinish() == 1)
            {
                work->state = 6;
            }
            break;
        case Y_LMAP_PROC_SET_CAMERA_AND_BGM:
            matrix = *K_Scene_GetCameraResMatrix();
            K_View_SetFov(kwlnGetMainCamera(), K_Scene_GetCameraResFov());
            RwFrameTransform((RwFrame*)kwlnGetMainCamera()->object.object.parent, &matrix, rwCOMBINEREPLACE);
            if (clndIsDateInRange(CALENDAR_MONTH_APRIL, 5, CALENDAR_MONTH_DECEMBER, 31) == 1 || clndIsDateInRange(CALENDAR_MONTH_APRIL, 5, CALENDAR_MONTH_DECEMBER, 31) == 1 || clndIsDateInRange(CALENDAR_MONTH_MARCH, 1, CALENDAR_MONTH_MARCH, 5) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_MOON_REACHING_OUT_STARS, 1);
            }
            else if (clndIsDateInRange(CALENDAR_MONTH_JANUARY, 1, CALENDAR_MONTH_FEBRUARY, 28) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_MEMORIES_OF_CITY, 1);
            }
            work->state = 7;
        case Y_LMAP_PROC_CREATE_MODEL_AND_MENU:
            if (work->mapTask != NULL)
            {
                work->mapTask = NULL;
            }
            work->mapTask = Y_Misc_CreateLmapModelProcTask(task, work->location);
            if (work->menuTask != NULL)
            {
                work->menuTask = NULL;
            }
            work->menuTask = Y_Misc_CreateLMapMenuProcTask(task, gYScrCmdState->param[0], gYScrCmdState->param[1], gYScrCmdState->param[2],
                                          gYScrCmdState->param[3], gYScrCmdState->param[4], gYScrCmdState->param[5], work->location);
            work->state = 8;
            break;
        case Y_LMAP_PROC_WAIT_CHILDREN:
            Y_Misc_SetLmapModelProcHighlight(work->mapTask, Y_Misc_GetLMapMenuSelectedPlace(work->menuTask));
            if (Y_Misc_IsLmapModelProcBusy(work->mapTask) != 1 && Y_Misc_IsLMapMenuReady(work->menuTask) != 0)
            {
                if (work->dataRequest != NULL)
                {
                    H_Cdvd_Destroy(work->dataRequest);
                    work->dataRequest = NULL;
                }
                H_Fade_FadeIn();
                work->state = 9;
            }
            break;
        case Y_LMAP_PROC_WAIT_FADE:
            if (H_Fade_IsFadeOutDone() != 0)
            {
                Y_Misc_StartLMapMenuSlideIn(work->menuTask);
                if (gYScrCmdState->flag_09 == 1)
                {
                    Y_Misc_SelectLMapMenuPlace(work->menuTask, gYScrCmdState->queuedPlaceId);
                }
                work->state = 10;
            }
            break;
        case Y_LMAP_PROC_SELECT_PLACE:
            Y_Misc_SetLmapModelProcHighlight(work->mapTask, Y_Misc_GetLMapMenuSelectedPlace(work->menuTask));
            if (Y_Misc_IsLMapMenuPlaceChosen(work->menuTask) == 1)
            {
                Y_Misc_ConfirmLmapModelProc(work->mapTask);
                work->scriptTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, work->scriptBuffer, work->scriptSize, Y_Misc_GetLMapMenuSelectedPlace(work->menuTask) + 1);
                Y_Misc_SetLmapModelProcRoute(work->mapTask, work->location, Y_Misc_GetLMapMenuSelectedPlace(work->menuTask));
                work->state = 11;
            }
            break;
        case Y_LMAP_PROC_ADVANCE_TO_ROUTE_WAIT:
            work->state = 12;
        case Y_LMAP_PROC_WAIT_ROUTE_SCRIPT:
            if (kwlnTaskExists(work->scriptTask) == 0)
            {
                work->location = Y_Misc_GetLMapMenuSelectedPlace(work->menuTask);
                Y_Misc_SetLmapModelProcLocation(work->mapTask, work->location);
                work->state = 10;
                if (gYLmapQuitRequest == 1)
                {
                    work->state = 14;
                    if (kwlnTaskExists(work->menuTask) == 1)
                    {
                        kwlnTaskDestroyWithHierarchy(work->menuTask);
                    }
                    if (kwlnTaskExists(*Y_Misc_GetLmapMoveTaskSlot()) == 1)
                    {
                        kwlnTaskDestroyWithHierarchy(*Y_Misc_GetLmapMoveTaskSlot());
                    }
                    if (kwlnTaskExists(work->mapTask) == 1)
                    {
                        kwlnTaskDestroyWithHierarchy(work->mapTask);
                    }
                }
                else
                {
                    Y_Misc_ReleaseLMapMenuSelection(work->menuTask);
                }
            }
            break;
        case Y_LMAP_PROC_BEGIN_QUIT:
            work->state = 15;
            break;
        case Y_LMAP_PROC_DONE:
        case 16:
            break;
    }
    return NULL;
}

// FUN_00421D70
void Y_Misc_DestroyLmapProcTask(KwlnTask* task)
{
    YLmapProcWork* work;

    work = task->workData;
    Y_Misc_FreeScrCmdState();
    MT_Scene_Destroy();
    RwFree(work->scriptBuffer);
    RwFree(task->workData);
}

/* Create the 'y_lmap proc' task (priority 0x106f), clearing and filling gp0xffffb9b4 with it. Stores the start
 * location and four byte arguments from script command 119 in YLmapProcWork. */
// FUN_00421DE0
KwlnTask* Y_Misc_CreateLmapProcTask(s8 location, s8 param0, s8 param1, s8 param2, s8 param3)
{
    YLmapProcWork* work;
    KwlnTask* task;

    memset(&gYLmapProcTask, 0, 4);
    work = RwCalloc(1, sizeof(YLmapProcWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "y_lmap proc", Y_Misc_UpdateLmapProcTask, Y_Misc_DestroyLmapProcTask, work);
    work->state = 0;
    work->unused0010 = 1;
    work->param[0] = param0;
    work->param[1] = param1;
    work->param[2] = param2;
    work->param[3] = param3;
    work->location = location;
    work->unused0011 = 6;
    if (work->param[3] == 2)
    {
        work->unused0011 = 2;
    }
    gYLmapProcTask = task;
    return task;
}

// FUN_00421EF0
s32 Y_Misc_IsLmapProcDone(KwlnTask* task)
{
    return ((YLmapProcWork*)task->workData)->state == Y_LMAP_PROC_DONE;
}

// FUN_00421F10
HCdvd* Y_Misc_GetLmapProcDataRequest(KwlnTask* task)
{
    return ((YLmapProcWork*)task->workData)->dataRequest;
}

// FUN_00421F20
void Y_Misc_InitScrCmdState(void)
{
    gYScrCmdState = RwCalloc(1, sizeof(YScrCmdState), rwMEMHINTDUR_GLOBAL);
    gYScrCmdState->param[0] = 0;
    gYScrCmdState->param[1] = 0;
    gYScrCmdState->param[2] = 0;
    gYScrCmdState->param[3] = 0;
    gYScrCmdState->param[4] = 0;
    gYScrCmdState->param[5] = 0;
    gYScrCmdState->unused0007 = 0;
    gYScrCmdState->moveDone = 0;
    gYScrCmdState->flag_09 = 0;
    gYScrCmdState->queuedPlaceId = 0;
}

// FUN_00421FB0
void Y_Misc_FreeScrCmdState(void)
{
    RwFree(gYScrCmdState);
    gYScrCmdState = NULL;
}

/* measured: Y_Misc_EaseVec2 nd 231 -> 0 with auto_inline on at this definition (retail expands the ease into both coordinates; the standalone copy stays for y_stparts.c). */
#pragma push
#pragma auto_inline on
// FUN_00421FE0
f32 Y_Misc_EaseValue(s8 mode, s16 from, s16 to, s16 time, s16 duration)
{
    if (time == duration)
    {
        return (f32)to;
    }
    switch (mode)
    {
        case 0:
            return (f32)(from + (time * (to - from)) / duration);
        case 1:
            return (f32)from + (f32)(to - from) * sinf((f32)time * (3.14159265f / (f32)(duration * 2)));
        case 2:
            return (f32)to - (f32)(to - from) * cosf((f32)time * (3.14159265f / (f32)(duration * 2)));
        default:
            return -1.0f;
    }
}
#pragma pop

// FUN_004221A0
f32 fclEaseInterpolate(char mode, f32 from, f32 to, f32 time, f32 duration)
{
    if (time == duration)
    {
        return to;
    }
    switch (mode)
    {
        case 0:
            return from + (time * (to - from)) / duration;
        case 1:
            return from + (to - from) * sinf((3.14159265f / (2.0f * duration)) * time);
        case 2:
            return to - (to - from) * cosf((3.14159265f / (2.0f * duration)) * time);
        default:
            return -1.0f;
    }
}

// FUN_004222D0
void Y_Misc_EaseVec2(YajimaVec2* position, char mode, s16 fromX, s16 toX, s16 fromY, s16 toY, s16 frame, s16 duration)
{
    YajimaVec2 result;

    result.x = Y_Misc_EaseValue(mode, fromX, toX, frame, duration);
    result.y = Y_Misc_EaseValue(mode, fromY, toY, frame, duration);
    *position = result;
}

/* measured: Y_Misc_UpdateBoxfillProcTask edits 62 -> 0 with loop invariants on (the rwGlobals page address is formed once ahead of the vertex loop), as in H_Cursor_UpdateTask. */
#pragma push
#pragma opt_loop_invariants on
/* Update callback of the 'y_boxfill proc' tasks: sets the 2D render states and, unless `shown` is 1, draws the
 * four-corner filled rectangle (position, size, per-corner colour, depth) as a triangle strip; state 2 ends the
 * task. */
// FUN_00422670
void* Y_Misc_UpdateBoxfillProcTask(KwlnTask* task)
{
    YBoxFillWork* work = task->workData;
    f32 recipZ;
    s32 i;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(1, 0);
    if (work->shown == 1)
    {
        return NULL;
    }
    switch (work->state)
    {
        case 0:
        case 1:
            recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
            for (i = 0; i < 4; i++)
            {
                work->vertex[i].u.els.scrVertex.z = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].u.els.recipZ = recipZ;
                work->vertex[i].u.els.color.r = work->color[i].r;
                work->vertex[i].u.els.color.g = work->color[i].g;
                work->vertex[i].u.els.color.b = work->color[i].b;
                work->vertex[i].u.els.color.a = work->color[i].a;
            }
            work->vertex[0].u.els.scrVertex.x = work->position.x;
            work->vertex[0].u.els.scrVertex.y = work->position.y;
            work->vertex[1].u.els.scrVertex.x = work->position.x + (f32)work->rect.width;
            work->vertex[1].u.els.scrVertex.y = work->position.y;
            work->vertex[2].u.els.scrVertex.x = work->position.x;
            work->vertex[2].u.els.scrVertex.y = work->position.y + (f32)work->rect.height;
            work->vertex[3].u.els.scrVertex.x = work->position.x + (f32)work->rect.width;
            work->vertex[3].u.els.scrVertex.y = work->position.y + (f32)work->rect.height;
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work->vertex, 4);
            work->state = 1;
            break;
        case 2:
            return KWLNTASK_STOP;
    }
    return NULL;
}
#pragma pop

// FUN_004229A0
void Y_Misc_DestroyBoxfillProcTask(KwlnTask* task)
{
    RwFree(task->workData);
}

/* measured: Y_Misc_CreateBoxfillProcTask edits 18 -> 0 with loop invariants on (the colour constants 0xff and 0x80 are formed once ahead of the loop) and the declaration order. */
#pragma push
#pragma opt_loop_invariants on
/* Create a 'y_boxfill proc' task: type 0 auto priority 0x106f, 1 priority 0x1065, 2 priority 0x18a7, 3 priority
 * 0x18a6. White, half-alpha corners, depth 1, a default rectangle of 8 font heights. */
// FUN_004229D0
KwlnTask* Y_Misc_CreateBoxfillProcTask(KwlnTask* parent, YajimaVec2 position, s8 type)
{
    s16 i;
    KwlnTask* task;
    YBoxFillWork* work;

    task = NULL;
    work = RwCalloc(1, sizeof(YBoxFillWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    switch (type)
    {
        case 0:
            task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "y_boxfill proc", Y_Misc_UpdateBoxfillProcTask, Y_Misc_DestroyBoxfillProcTask, work);
            break;
        case 1:
            task = kwlnTaskCreate(parent, "y_boxfill proc", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_1, Y_Misc_UpdateBoxfillProcTask, Y_Misc_DestroyBoxfillProcTask, work);
            break;
        case 2:
            task = kwlnTaskCreate(parent, "y_boxfill proc", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_9, Y_Misc_UpdateBoxfillProcTask, Y_Misc_DestroyBoxfillProcTask, work);
            break;
        case 3:
            task = kwlnTaskCreate(parent, "y_boxfill proc", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_10, Y_Misc_UpdateBoxfillProcTask, Y_Misc_DestroyBoxfillProcTask, work);
            break;
    }
    work->state = 0;
    for (i = 0; i < 4; i++)
    {
        work->color[i].g = 0xff;
        work->color[i].b = 0xff;
        work->color[i].r = 0xff;
        work->color[i].a = 0x80;
    }
    work->depth = 1.0f;
    work->rect.height = frFontGetHeight(1);
    work->rect.width = frFontGetHeight(1) * 8;
    work->position.x = position.x;
    work->position.y = position.y;
    work->unused013c = 0;
    work->shown = 0;
    return task;
}
#pragma pop


// FUN_00422C10
void Y_Misc_SetBoxfillDepth(KwlnTask* task, s32 depth)
{
    ((YBoxFillWork*)task->workData)->depth = (f32)depth;
}

// FUN_00422C30
void Y_Misc_SetBoxfillRect(KwlnTask* task, YajimaVec2 position, YSpriteRect rect)
{
    YBoxFillWork* work;

    work = task->workData;
    work->position.x = position.x;
    work->position.y = position.y;
    work->rect.height = rect.height;
    work->rect.width = rect.width;
}

// FUN_00422C90
void Y_Misc_SetBoxfillColor(KwlnTask* task, u8 red, u8 green, u8 blue, u8 alpha)
{
    YBoxFillWork* work;
    YajimaColor* color;
    s32 i;

    work = task->workData;
    for (i = 0; i < 4; i++)
    {
        color = &work->color[i];
        color->r = red;
        color->g = green;
        color->b = blue;
        color->a = alpha;
    }
}

// FUN_00422CD0
void Y_Misc_SetBoxfillShown(KwlnTask* task, u8 shown)
{
    ((YBoxFillWork*)task->workData)->shown = shown;
}

/* Queues the menu's backdrop sprite for this frame through the caller's sprite local (output 24 of the pack, drawn at the same place by every state
 * of Y_Misc_UpdateLMapMenuProcTask; retail has the expansion in each state, so it is not a call). */
#define Y_LMAP_MENU_DRAW_BACKDROP(work, sprite)                  do                                                           {                                                                (sprite) = campD8MakeSprite(NULL, (work)->pack, 24);         (sprite)->x = 81.0f;                                         (sprite)->y = 0.0f;                                          (sprite)->depth = 10.0f;                                     (sprite)->alphaCutoff = 0;                                   campD8SetSprite((sprite), 1);                                campD8SubmitSprite((sprite));                            } while (0)

/* Residual: 15 edits of 684 instructions (same length), all register colouring in state 6's loop: retail keeps the cell index in $s4 and the frame in $s5
 * (ours: $s5 and $s4) and the selected cell's y in $s7 with the cell's own y in $s6 (ours: the reverse); ra_want finds the pair is a single vreg-order
 * swap (v33 vs v110) that no declaration or statement order reached (declaration hill-climb 80 steps, the four orders of frame/targetY/y: 18-31).
 * 1,774 -> 15 edits came from: dont_inline on (the ease Y_Misc_EaseValue is a call here, inlined in Y_Misc_EaseVec2), the backdrop as a macro (retail expands it
 * in every state; a static inline helper is not expanded under dont_inline), the sprite-name if chain (6, 7, not 24; a switch tests the labels in the
 * other order), direct subscripts, opt_lifetimes on (529 -> 480 nd), opt_loop_invariants on (164 -> 35: the -219.0f and 19.0f loop constants are formed
 * ahead of their loops), `return NULL` for the unconfirmed state-3 exit (35 -> 26; a `break` jumps to the shared exit), the clamp comparing against
 * `work->count * 5` directly instead of a second s16 `limit` (retail does not narrow it), and one YajimaVec2 `result` per ease loop (26 -> 15: retail's
 * frame is 0xC0, a slot for each loop).
 * measured: Y_Misc_UpdateLMapMenuProcTask nd 1,973 -> 480 with dont_inline on and opt_lifetimes on; opt_loop_invariants on 164 -> 35 edits. */
#pragma push
#pragma dont_inline on
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Update callback of the 'y_LMapMenu proc' task (the lmap place menu): 0 loads the sprite pack from the lmap
 * archive, 1 builds the sprites and cell positions, 2-3 wait for the show request, 3 slides the entries in, 5
 * handles Up / Down / Cross, 6 collapses the chosen entry, 12 settled, 13 ends. */
// FUN_00422CE0
void* Y_Misc_UpdateLMapMenuProcTask(KwlnTask* task)
{
    s8 moving;
    f32 ratio;
    u32 size;
    s32 i;
    s16 y;
    MaestroRenderNode* backdrop;
    YLmapMenuWork* work;
    s32 k;
    s16 frame;
    s16 limit;
    u8 alpha;

    work = task->workData;
    switch (work->state)
    {
        case 0:
            work->pack = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(Y_Misc_GetLmapProcDataRequest(*Y_Misc_GetLmapProcTaskSlot()), YLMAP_DAT_MAP_SPRITE, &size));
            work->state = 1;
        case 1:
            if (campD8IsSpritePackLoaded(&work->pack->state) == 1)
            {
                for (i = 0; i < 24; i++)
                {
                    if (i + 1 == 6)
                    {
                        for (k = 0; k < 6; k++)
                        {
                            work->cellFront[k] = campD8MakeSprite(NULL, work->pack, 6);
                            work->cellFront[k]->alphaCutoff = 0xff;
                        }
                    }
                    else if (i + 1 == 7)
                    {
                        for (k = 0; k < 6; k++)
                        {
                            work->cellBack[k] = campD8MakeSprite(NULL, work->pack, 7);
                            work->cellBack[k]->alphaCutoff = 0xff;
                        }
                    }
                    else if (i + 1 != 24)
                    {
                        work->sprite[i + 1] = campD8MakeSprite(NULL, work->pack, i + 1);
                        work->sprite[i + 1]->alphaCutoff = 0xff;
                    }
                }
                for (i = 0; i < 6; i++)
                {
                    work->cellPos[i].x = -219.0f;
                    work->cellPos[i].y = (f32)(i * 33 + 233);
                }
                Y_LMAP_MENU_DRAW_BACKDROP(work, backdrop);
                work->state = 2;
            }
            break;
        case Y_LMAP_MENU_RESET_SLIDE:
            work->slideInFrame = 0;
            work->alpha = 0;
            work->unused0162 = 0;
            for (i = 0; i < 6; i++)
            {
                work->anim[i].unused0000 = 0;
                work->anim[i].unused0004 = 0;
                work->anim[i].frame = 0;
                work->delay[i] = i * 5;
            }
            Y_LMAP_MENU_DRAW_BACKDROP(work, backdrop);
            work->state = 3;
            break;
        case Y_LMAP_MENU_SLIDE_IN:
            Y_LMAP_MENU_DRAW_BACKDROP(work, backdrop);
            if (work->slideInStarted == 0)
            {
                return NULL;
            }
            moving = 0;
            work->sprite[1]->x = 426.0f;
            work->sprite[1]->y = 406.0f;
            work->sprite[1]->alphaCutoff = 255 - work->alpha;
            limit = work->count * 5;
            if (work->slideInFrame == limit)
            {
                ratio = 255.0f;
            }
            else
            {
                ratio = (f32)(work->slideInFrame * 255 / limit);
            }
            alpha = ratio;
            work->alpha = alpha;
            if (work->slideInFrame >= work->count * 5)
            {
                work->slideInFrame = work->count * 5;
            }
            else
            {
                work->slideInFrame = work->slideInFrame + 1;
                moving = 1;
            }
            for (i = 0; i < work->count; i++)
            {
                if (work->delay[i] <= 0)
                {
                    YajimaVec2 result;

                    frame = work->anim[i].frame;
                    y = work->cellPos[i].y;
                    result.x = Y_Misc_EaseValue(1, -219, 19, frame, 15);
                    result.y = Y_Misc_EaseValue(1, y, y, frame, 15);
                    work->cellPos[i] = result;
                    if (work->anim[i].frame < 15)
                    {
                        work->anim[i].frame++;
                        moving = 1;
                    }
                }
                else
                {
                    work->delay[i] = work->delay[i] - 1;
                    moving = 1;
                }
            }
            Y_Misc_PlaceLMapMenuSprites(task);
            if (moving == 0)
            {
                work->state = 4;
                for (i = 0; i < work->count; i++)
                {
                    work->cellPos[i].x = 19.0f;
                }
                for (i = 0; i < 6; i++)
                {
                    work->anim[i].unused0000 = 0;
                    work->anim[i].unused0004 = 0;
                    work->anim[i].frame = 0;
                }
            }
            break;
        case Y_LMAP_MENU_PLACE_SPRITES:
            Y_Misc_PlaceLMapMenuSprites(task);
            Y_LMAP_MENU_DRAW_BACKDROP(work, backdrop);
            work->state = 5;
            break;
        case Y_LMAP_MENU_SELECT:
            if (gYScrCmdState->flag_09 != 1)
            {
                if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0)
                {
                    if (work->selected > 0)
                    {
                        work->selected = work->selected - 1;
                    }
                    else
                    {
                        work->selected = work->count - 1;
                    }
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                }
                else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0)
                {
                    if (work->selected < work->count - 1)
                    {
                        work->selected = work->selected + 1;
                    }
                    else
                    {
                        work->selected = 0;
                    }
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                }
                else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CROSS) != 0)
                {
                    for (i = 0; i < work->count; i++)
                    {
                        work->entry[i].value = 0;
                    }
                    work->state = 6;
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                }
            }
            Y_Misc_PlaceLMapMenuSprites(task);
            Y_LMAP_MENU_DRAW_BACKDROP(work, backdrop);
            break;
        case Y_LMAP_MENU_COLLAPSE_TO_SELECTION:
            for (i = 0; i < work->count; i++)
            {
                YajimaVec2 result;
                s16 elapsed;
                s16 currentY;
                s16 selectedY;

                elapsed = work->anim[i].frame;
                selectedY = work->cellPos[work->selected].y;
                currentY = work->cellPos[i].y;
                result.x = Y_Misc_EaseValue(1, work->cellPos[i].x, work->cellPos[i].x, elapsed, 15);
                result.y = Y_Misc_EaseValue(1, currentY, selectedY, elapsed, 15);
                work->cellPos[i] = result;
                work->anim[i].frame++;
                if (work->anim[i].frame >= 15)
                {
                    work->cellPos[i].y = work->cellPos[work->selected].y;
                }
            }
            if (work->anim[0].frame > 10)
            {
                for (i = 0; i < work->count; i++)
                {
                    work->cellPos[i].y = work->cellPos[work->selected].y;
                }
                for (i = 0; i < 6; i++)
                {
                    work->anim[i].unused0000 = 0;
                    work->anim[i].unused0004 = 0;
                    work->anim[i].frame = 0;
                }
                work->state = 12;
            }
            Y_Misc_PlaceLMapMenuSprites(task);
            Y_LMAP_MENU_DRAW_BACKDROP(work, backdrop);
            break;
        case Y_LMAP_MENU_DRAW_COLLAPSED:
            Y_Misc_PlaceLMapMenuSprites(task);
            Y_LMAP_MENU_DRAW_BACKDROP(work, backdrop);
            break;
        case Y_LMAP_MENU_STOP:
            return KWLNTASK_STOP;
        case 7:
        case 8:
        case 9:
        case Y_LMAP_MENU_SELECTION_RELEASED:
        case 11:
            break;
    }
    return NULL;
}

#pragma pop

/* measured: Y_Misc_DestroyLMapMenuProcTask 8 edits -> 0 with opt_loop_invariants on and the plain subscripts: retail keeps `work + i * 4` (base first) as one value across the
 * front/back cell tests and forms `&cellBack[i]` for the store after the back test; with a handle pointer, or without the pragma, the shared value is the
 * index-first `i * 4` (8 to 11). */
#pragma push
#pragma opt_loop_invariants on
/* Destroy callback of the lmap menu: submits all sprites (25 label sprites, six front and back cells), releases
 * the sprite pack and frees the work. */
// FUN_00423790
void Y_Misc_DestroyLMapMenuProcTask(KwlnTask* task)
{
    YLmapMenuWork* work;
    s32 i;

    work = task->workData;
    for (i = 0; i < 25; i++)
    {
        if (work->sprite[i] != NULL)
        {
            campD8SubmitSprite(work->sprite[i]);
            work->sprite[i] = NULL;
        }
    }
    for (i = 0; i < 6; i++)
    {
        if (work->cellFront[i] != NULL)
        {
            campD8SubmitSprite(work->cellFront[i]);
            work->cellFront[i] = NULL;
        }
        if (work->cellBack[i] != NULL)
        {
            campD8SubmitSprite(work->cellBack[i]);
            work->cellBack[i] = NULL;
        }
    }
    if (work->pack != NULL)
    {
        campD8FreeSpritePack(work->pack);
        work->pack = NULL;
    }
    RwFree(task->workData);
}
#pragma pop

/* measured: Y_Misc_CreateLMapMenuProcTask edits 15 -> 0 with loop invariants on (the s8 location is narrowed once ahead of the search loop). */
#pragma push
#pragma opt_loop_invariants on
/* Create the 'y_LMapMenu proc' task: the six slot arguments say which places are offered (slotN == 1 adds place N
 * to slotId[]); the entry for `location` starts selected. */
// FUN_004238B0
KwlnTask* Y_Misc_CreateLMapMenuProcTask(KwlnTask* parent, s8 slot0, s8 slot1, s8 slot2, s8 slot3, s8 slot4, s8 slot5, s8 location)
{
    YLmapMenuWork* work;
    KwlnTask* task;
    s16 i;

    work = RwCalloc(1, sizeof(YLmapMenuWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "y_LMapMenu proc", Y_Misc_UpdateLMapMenuProcTask, Y_Misc_DestroyLMapMenuProcTask, work);
    work->state = 0;
    work->selected = 0;
    for (i = 0; i < 6; i++)
    {
        work->slotCell[i] = -1;
    }
    work->unused008c = 0;
    work->unused00c4 = 0;
    work->slideInStarted = 0;
    work->count = 0;
    if (slot0 == 1)
    {
        work->slotId[work->count] = 0;
        work->count++;
    }
    if (slot1 == 1)
    {
        work->slotId[work->count] = 1;
        work->count++;
    }
    if (slot2 == 1)
    {
        work->slotId[work->count] = 2;
        work->count++;
    }
    if (slot3 == 1)
    {
        work->slotId[work->count] = 3;
        work->count++;
    }
    if (slot4 == 1)
    {
        work->slotId[work->count] = 4;
        work->count++;
    }
    if (slot5 == 1)
    {
        work->slotId[work->count] = 5;
        work->count++;
    }
    for (i = 0; i < work->count; i++)
    {
        if (work->slotId[i] == location)
        {
            work->selected = i;
            i = work->count;
        }
    }
    return task;
}
#pragma pop

// FUN_00423B50
s8 Y_Misc_GetLMapMenuSelectedPlace(KwlnTask* task)
{
    YLmapMenuWork* work;

    work = task->workData;
    return work->slotId[work->selected];
}

// FUN_00423B70
s8 Y_Misc_IsLMapMenuPlaceChosen(KwlnTask* task)
{
    s8 state;

    state = ((YLmapMenuWork*)task->workData)->state;
    if (state == 6)
    {
        return 1;
    }
    return state == 0xc;
}

// Provisional name: 'Release': resets the entries (value = 0) and parks the menu in state 10 after a place's script ended; never ran standalone
// FUN_00423BA0
void Y_Misc_ReleaseLMapMenuSelection(KwlnTask* task)
{
    YLmapMenuWork* work;
    YLmapMenuEntry* entry;
    s32 i;

    work = task->workData;
    for (i = 0; i < work->count; i++)
    {
        entry = &work->entry[i];
        entry->value = 0;
    }
    work->state = 10;
}

// FUN_00423BF0
s32 Y_Misc_IsLMapMenuReady(KwlnTask* task)
{
    return ((YLmapMenuWork*)task->workData)->state > 1;
}

/* measured: Y_Misc_SelectLMapMenuPlace nd 130 -> 0 with loop invariants on (the s8 id is narrowed once ahead of the loop) and the declaration order. */
#pragma push
#pragma opt_loop_invariants on
/* Choose a place in the lmap menu by place id without input. Finds the entry whose slotId == the place id, sets
 * selected to it, clears the entry values, state = 6 (as if Cross was pressed) and gYScrCmdState->unk_07 = 1. */
// FUN_00423C10
void Y_Misc_SelectLMapMenuPlace(KwlnTask* task, s8 slotId)
{
    s32 i;
    YLmapMenuEntry* entry;
    s8 found;
    YLmapMenuWork* work;
    s32 j;

    work = task->workData;
    found = 0;
    for (i = 0; i < work->count; i++)
    {
        if (work->slotId[i] == slotId)
        {
            work->selected = i;
            i = work->count;
            found = 1;
        }
    }
    if (found == 1)
    {
        for (j = 0; j < work->count; j++)
        {
            entry = &work->entry[j];
            entry->value = 0;
        }
        work->state = 6;
        gYScrCmdState->unused0007 = 1;
    }
}
#pragma pop

/* measured: Y_Misc_PlaceLMapMenuSprites edits 371 -> 0 with loop invariants on (the float and colour constants are formed once ahead of the loop) and the sprite index kept in a local
 * (each store address is the shared work + index * 4, not the distributed form). */
#pragma push
#pragma opt_loop_invariants on
/* Position and show/hide the sprites of every entry of the lmap menu from the cell positions. For every menu
 * entry: sets the two label sprites (slotId * 2 + 0xb / + 0xc; the selected one shows the highlighted variant at
 * depth 10). */
// FUN_00423CD0
void Y_Misc_PlaceLMapMenuSprites(KwlnTask* task)
{
    YLmapMenuWork* work;
    s32 i;
    s32 spriteIndex;

    work = task->workData;
    for (i = 0; i < work->count; i++)
    {
        if (i != work->selected)
        {
            spriteIndex = work->slotId[i] * 2 + 0xb;
            work->sprite[spriteIndex]->alphaCutoff = 0;
            work->sprite[spriteIndex]->depth = 12.0f;
            work->sprite[spriteIndex]->x = 13.0f + work->cellPos[i].x;
            work->sprite[spriteIndex]->y = 3.0f + work->cellPos[i].y;
            spriteIndex = work->slotId[i] * 2 + 0xc;
            work->sprite[spriteIndex]->alphaCutoff = 0xff;
            work->sprite[spriteIndex]->depth = 12.0f;
            work->sprite[spriteIndex]->x = 13.0f + work->cellPos[i].x;
            work->sprite[spriteIndex]->y = 3.0f + work->cellPos[i].y;
        }
        else
        {
            spriteIndex = work->slotId[i] * 2 + 0xc;
            work->sprite[spriteIndex]->alphaCutoff = 0;
            work->sprite[spriteIndex]->depth = 10.0f;
            work->sprite[spriteIndex]->x = 13.0f + work->cellPos[i].x;
            work->sprite[spriteIndex]->y = 3.0f + work->cellPos[i].y;
            spriteIndex = work->slotId[i] * 2 + 0xb;
            work->sprite[spriteIndex]->alphaCutoff = 0xff;
            work->sprite[spriteIndex]->depth = 10.0f;
            work->sprite[spriteIndex]->x = 13.0f + work->cellPos[i].x;
            work->sprite[spriteIndex]->y = 3.0f + work->cellPos[i].y;
            work->sprite[8]->alphaCutoff = 0;
            work->sprite[8]->depth = 11.0f;
            work->sprite[8]->x = work->cellPos[i].x;
            work->sprite[8]->y = work->cellPos[i].y;
            work->sprite[9]->alphaCutoff = 0;
            work->sprite[9]->depth = 11.0f;
            work->sprite[9]->x = 181.0f + work->cellPos[i].x;
            work->sprite[9]->y = work->cellPos[i].y;
            work->sprite[4]->alphaCutoff = 0;
            work->sprite[4]->depth = 11.0f;
            work->sprite[4]->x = 4.0f + work->cellPos[i].x;
            work->sprite[4]->y = 19.0f + work->cellPos[i].y;
            work->sprite[5]->alphaCutoff = 0;
            work->sprite[5]->depth = 11.0f;
            work->sprite[5]->x = 183.0f + work->cellPos[i].x;
            work->sprite[5]->y = 19.0f + work->cellPos[i].y;
        }
        work->cellFront[i]->alphaCutoff = 0;
        work->cellFront[i]->depth = 12.0f;
        work->cellFront[i]->x = work->cellPos[i].x;
        work->cellFront[i]->y = work->cellPos[i].y;
        work->cellBack[i]->alphaCutoff = 0;
        work->cellBack[i]->depth = 12.0f;
        work->cellBack[i]->x = 181.0f + work->cellPos[i].x;
        work->cellBack[i]->y = work->cellPos[i].y;
    }
    work->sprite[1]->depth = 10.0f;
    work->sprite[1]->x = 426.0f;
    work->sprite[1]->y = 406.0f;
}
#pragma pop

// FUN_00423FC0
void Y_Misc_StartLMapMenuSlideIn(KwlnTask* task)
{
    ((YLmapMenuWork*)task->workData)->slideInStarted = 1;
}

// Provisional name: 'GetCenteredOffset' fits mode 2 only: the function holds three centring conventions selected by `mode`
// FUN_00423FE0
YajimaVec2 Y_Misc_GetCenteredOffset(s8 mode, s16 areaWidth, s16 areaHeight, s16 boxWidth, s16 boxHeight)
{
    YajimaVec2 result;

    if (mode == 0)
    {
        result.x = (f32)(areaWidth / 2);
        result.y = (f32)(areaHeight / 2);
    }
    else if (mode == 1)
    {
        result.x = (f32)(boxWidth / 2 + (areaWidth - boxWidth) / 2);
        result.y = (f32)(boxHeight / 2 + (areaHeight - boxHeight) / 2);
    }
    else if (mode == 2)
    {
        result.x = (f32)(areaWidth / 2 - boxWidth / 2);
        result.y = (f32)(areaHeight / 2 - boxHeight / 2);
    }
    return result;
}
