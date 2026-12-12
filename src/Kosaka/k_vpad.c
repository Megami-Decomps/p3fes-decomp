#define LIBC_VIEW_MEMCPY

#include "Graphics/Effect/eff_afterTypes.h"
#include "Graphics/Effect/effAfterIds.h"

typedef struct RuntimeFieldEditorWork RuntimeFieldEditorWork;
typedef struct RuntimeControllerWork RuntimeControllerWork;
#include "rw/rwplcore.h"
#include "rw/rpworldTypes.h"
#include "Kosaka/k_vpad.h"
#include "include_asm.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/k_support.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldCamera.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/k_lbox.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/g_data.h"
#include "h_pad.h"
#include "libm.h"
#include "Utils.h"
#include "h_cdvd.h"
#include "Kosaka/Field/k_fieldRuntime.h"
#include "Main/Battle/Result/br_root.h"
#include "Main/Battle/Data/datUnit.h"
#include "pcId.h"
#include "g_flags.h"

enum VpadMenuRow {
    VPAD_FIELD_MENU_CREATE_NPC = 2,
    VPAD_FIELD_MENU_LIST_NPC = 3,
    VPAD_FIELD_MENU_CREATE_POS = 4,
    VPAD_FIELD_MENU_LIST_POS = 5,
    VPAD_FIELD_MENU_GAP_AFTER_POS = 6,
    VPAD_FIELD_MENU_CLEAR_ALL = 7,
    VPAD_FIELD_MENU_SAVE = 8,
    VPAD_FIELD_MENU_GAP_AFTER_SAVE = 9,
    VPAD_FIELD_MENU_EXIT = 10,
};

/* NPC property list: sdkLboxGetValuePtr and sdkLboxGetSelectedId use these row numbers. */
enum VpadNpcEntry {
    VPAD_NPC_MODEL_MINOR_ID = 2,
    VPAD_NPC_SEPARATE_LIGHT = 3,
    VPAD_NPC_COLLISION_RADIUS = 4,
    VPAD_NPC_SHADOW_TYPE = 5,
    VPAD_NPC_SHADOW_RADIUS = 6,
    VPAD_NPC_CREATE = 7,
    VPAD_NPC_MOVE = 8,
    VPAD_NPC_DELETE = 9,
};

/* FieldNpcPlaceWork.state. */
enum VpadNpcCreateState {
    VPAD_NPC_CREATE_EDIT_NPC = 2,
    VPAD_NPC_CREATE_EDIT_POS = 3,
    VPAD_NPC_CREATE_LOAD_MODEL = 4,
    VPAD_NPC_CREATE_PLACE = 5,
    VPAD_NPC_CREATE_STOP = 6,
};

/* FieldNpcPlaceWork.state. */
enum VpadNpcListState {
    VPAD_NPC_LIST_EDIT_PROPERTIES = 3,
    VPAD_NPC_LIST_MOVE = 4,
    VPAD_NPC_LIST_CONFIRM_DELETE = 5,
    VPAD_NPC_LIST_STOP = 6,
};


/* This unit's retail view of memcpy: an int size (config/retail_view_allowlist.txt) */
void* memcpy(void* dst, const void* src, int size);
typedef struct RuntimeFieldEditorWork
{
    u32 state;
    void* controllerTask;
    void* noticeTask;
    void* menuTask;
    void* choiceTask;
    s32 selection;
} RuntimeFieldEditorWork;
typedef struct RuntimeControllerWork RuntimeControllerWork;
struct RuntimeControllerWork
{
    u32 state;
    void* windowTask;
    void* secondaryTask;
    u32 count;
    u16 majorId;
    u16 minorId;
    u16 resourceId;
    u8 type;
    u8 flags;
    f32 angle;
    u32 value;
    u8 sourceType;
    u8 sourceFlags;
    u8 pad_0022[2];
    f32 scale;
    void* model;
    void* controller;
};
extern Model* mdlCreateFromPath(u16 type, u16 id, const char* path, u32 readMode);
extern Model* mdlCreateAndResolvePath(u16 type, u16 id, u32 readMode);
extern s32 sdkLboxGetSelectedId(void* task);
static const KWindowEntryDescriptor sVpadMainMenuDescriptors[11] = // 00683e10
{
    { "CAMERA", 0, 0, 0, 0, 0, 0, 0 },
    { "", 0, 0, 0, 0, 0, 0, 0 },
    { "CREATE NPC", 0, 0, 0, 0, 0, 0, 0 },
    { "LIST NPC", 0, 0, 0, 0, 0, 0, 0 },
    { "CREATE POS", 0, 0, 0, 0, 0, 0, 0 },
    { "LIST POS", 0, 0, 0, 0, 0, 0, 0 },
    { "", 0, 0, 0, 0, 0, 0, 0 },
    { "ALL CLEAR", 0, 0, 0, 0, 0, 0, 0 },
    { "SAVE", 0, 0, 0, 0, 0, 0, 0 },
    { "", 0, 0, 0, 0, 0, 0, 0 },
    { "EXIT", 0, 0, 0, 0, 0, 0, 0 },
};
// "NO"/"YES" (007cc300/304): retail holds a second pair at 007cc324/28 for K_VPad_UpdateCreateNpcListTask, so one pooled literal
// cannot serve both reading sites (lit_accept: the references imply two addresses); these two stay addresses.
extern char sChoiceNoText;
extern char sChoiceYesText;
extern RuntimeWork* AfPackBindResource(const void* resourceData);
extern void AfPackStartSections(RuntimeWork* work);
extern void AfPackListAppend(void* node);
static const RwV3d sKVpadAxis = { 0.0f, 1.0f, 0.0f }; // 00684400
extern void func_00492d10(void* atomic, void* frame);
extern void func_00491a80(void* atomic);
#include "libc.h"
#include "rwEngineCalls.h"
#include "Graphics/Effect/eff_afpack.h"
s32 AfPackIsActive(RuntimeListNode* node);
#include "../src/Graphics/Effect/eff_after_geometry.inc"
#include "Graphics/Effect/eff_after.h"
void AfPackReleaseByOwner(void* owner);
FieldRuntimeResourceNode* K_VPad_AllocFieldResourceNode(void);
FieldRuntimeTaskNode* K_VPad_AllocFieldTaskNode(void);
extern HCdvd* K_Fldrc_GetFldPacCdvd(void);
extern char sHexFormatString;
extern char sIntPairFormatString;
static u32 sImageDumpIndex; // 007ce2c4
extern void* func_004bad50(void* file, const char* path);
extern void func_00195770(s32 enabled);
extern void func_004bf540();
extern void* func_00491880(void);
extern void func_004919b0(void* atomic, void* geometry, s32 flags);
extern void func_00493b60(void* geometry);
static const u16 sQuadTriangleIndices[6] = // 006844e8
{
    0, 2, 1, 1, 2, 3,
};
#define FIELD_RUNTIME_ALLOCATOR RwCalloc
extern u16 K_FldShadow_GetRenderTexMode(KwlnTask* renderTexTask);
extern f32 K_FldShadow_GetRingRadius(KwlnTask* renderTexTask);
extern void MT_Scene_DestroyRes(u16 resTypeId);
extern s32 K_VPad_SaveFieldEditorNodes();

extern void effAfterRunCommands(RuntimeCommandWork* work, u32* unused);
extern void brLvpnlUpdate(void);
extern void brpPersonaUpdate(void);
extern void brpParamUpdate(void);
extern void brLvpnlCreate(void);
extern void brpPersonaOpen(struct KwlnTask *statusTask, u16 personaId);
extern void brpPersonaSetStateBit2(void);
extern void brpParamCreate(void);
extern void brpSeqStartLevelUpMessage(void);
extern void brpParamReleaseTexts(void);


/* Retail addresses the controller state by absolute address. */

extern void K_FldCamera_RotateAroundUp(KwlnTask* cameraTask, f32 amount);
extern KwlnTask* K_FldCamera_CreateRotationToPlayerHeadingTask(KwlnTask* parent, s32 duration, s32 headingOffset);
extern KwlnTask* K_FldCamera_CreateRotationToHeadingTask(KwlnTask* parent, s32 duration, s32 heading);
extern void K_VPad_SetControlMode(KwlnTask* task, s32 controlMode);
extern s32 K_VPad_StartRotate(KwlnTask* rotateTask, f32 playerHeading, f32 inputHeading, const RwMatrix* matrix);
/* The two list heads are one object: the reset clears both with one memset. */
static FieldRuntimeLists sFieldRuntimeNodes; // 007ce2b8



static f32 sVPadMoveSpeed;
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */


extern RwMatrix* func_004c2fb0(RwMatrix* matrixOut, RwMatrix* matrixIn);
extern f32 K_FldStick_GetHeading(s32 padIndex, s32 stickIndex);
extern f32 KDraw_MatrixYawDeg(const RwMatrix* matrix);
void* K_VPad_UpdateTask(KwlnTask* task);
// FUN_001e05b0
/* The player's pad task on the field. State 1: the right stick or the shoulder buttons turn the field camera (with
 * circle: a 90-degree step, or a reset when neither is held), the left stick or d-pad turns the hero towards the
 * stick direction in camera space and walks or runs (13 below a deflection of 125, else up to 128 * gFldPadRunSpeedScale), and
 * standing still plays the standing animation, sets flag 0xC35 after 60 frames and plays an idle one every 300
 * more unless poisoned. State 2 waits for the event task. Three things read from retail: the camera is fetched into
 * an initialised local nothing reads (the call sits between the work pointer and the axis, 0x001e05d8);
 * K_VPad_StartRotate and K_FldFrame_CtlMoveForward take their float parameters where the callers' argument order puts
 * them (0x001e0dfc..0x001e0e04, 0x001e0ec8); animId and the three counters of VPadWork are ints (lw/sw, slti). */
void* K_VPad_UpdateTask(KwlnTask* task)
{
    VPadWork* work = (VPadWork*)task->workData;
    RwCamera* camera = kwlnGetMainCamera();
    RwV3d axis = {0.0f, 1.0f, 0.0f};

    if (work->cameraTask != NULL && kwlnTaskExists(work->cameraTask) != 1)
    {
        work->cameraTask = NULL;
        work->cameraHeading = KDraw_MatrixYawDeg(RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent));
    }
    switch (work->state)
    {
    case 0:
        work->state++;
        break;
    case 1:
    {
        RwV3d move = {0};
        RwV3d look = {0};

        if (work->controlMode != 1 && work->controlFlags != 1)
        {
            move.z = (f32)gPads[HPAD_PORT_1].lstickY - 128.0f;
            if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP)
            {
                move.z = -128.0f;
            }
            else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN)
            {
                move.z = 128.0f;
            }
            move.x = (f32)gPads[HPAD_PORT_1].lstickX - 128.0f;
            if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT)
            {
                move.x = -128.0f;
            }
            else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT)
            {
                move.x = 128.0f;
            }
            look.z = (f32)gPads[HPAD_PORT_1].rstickY - 128.0f;
            look.x = (f32)gPads[HPAD_PORT_1].rstickX - 128.0f;
            if ((gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_R2 | HPAD_BTN_R1)) || !(look.x <= 48.0f))
            {
                if (K_FldCamera_GetType(K_Field_Get()->cameraCtlTask) == 0)
                {
                    if ((gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_R2 | HPAD_BTN_R1)) &&
                        (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_CIRCLE))
                    {
                        if (work->cameraTask == NULL)
                        {
                            work->cameraHeading -= 90.0f;
                            if (work->cameraHeading < 0.0f)
                            {
                                work->cameraHeading += 360.0f;
                            }
                            work->cameraTask = K_FldCamera_CreateRotationToHeadingTask(task, 10, (s32)work->cameraHeading);
                        }
                    }
                    else
                    {
                        f32 amount = -gFldPadCameraTurnStep;

                        if (datGetFlag(FLG_OPT_CAMERA_INVERT) == 1)
                        {
                            amount *= -1.0f;
                        }
                        K_FldCamera_RotateAroundUp(K_Field_Get()->cameraCtlTask, amount);
                    }
                }
            }
            else if ((gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_L2 | HPAD_BTN_L1)) || look.x < -48.0f)
            {
                if (K_FldCamera_GetType(K_Field_Get()->cameraCtlTask) == 0)
                {
                    if ((gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_L2 | HPAD_BTN_L1)) &&
                        (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_CIRCLE))
                    {
                        if (work->cameraTask == NULL)
                        {
                            work->cameraHeading += 90.0f;
                            if (!(work->cameraHeading <= 360.0f))
                            {
                                work->cameraHeading -= 360.0f;
                            }
                            work->cameraTask = K_FldCamera_CreateRotationToHeadingTask(task, 10, (s32)work->cameraHeading);
                        }
                    }
                    else
                    {
                        f32 amount = gFldPadCameraTurnStep;

                        if (datGetFlag(FLG_OPT_CAMERA_INVERT) == 1)
                        {
                            amount *= -1.0f;
                        }
                        K_FldCamera_RotateAroundUp(K_Field_Get()->cameraCtlTask, amount);
                    }
                }
            }
            else if (!(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_CROSS) &&
                     (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) &&
                     K_FldCamera_GetType(K_Field_Get()->cameraCtlTask) == 0)
            {
                work->cameraTask = K_FldCamera_CreateRotationToPlayerHeadingTask(task, 10, -1);
                break;
            }
            if (move.z < -48.0f || !(move.z <= 48.0f) || move.x < -48.0f || !(move.x <= 48.0f))
            {
                f32 speed = 0.0f;
                RwMatrix local;
                RwMatrix cameraMatrix;
                RwMatrix modelMatrix;
                f32 cameraYaw;
                f32 playerYaw;
                f32 stickYaw;
                f32 length;
                s32 turning;

                cameraMatrix = ((RwFrame*)((RwObject*)kwlnGetMainCamera())->parent)->modelling;
                func_004c2fb0(&cameraMatrix, &cameraMatrix);
                cameraYaw = (180.0f * -atan2f(cameraMatrix.right.z, cameraMatrix.right.x)) / 3.1415927f;
                modelMatrix = mdlGetClumpFrame(work->mdl)->modelling;
                func_004c2fb0(&modelMatrix, &modelMatrix);
                playerYaw = (180.0f * -atan2f(modelMatrix.right.z, modelMatrix.right.x)) / 3.1415927f;
                if (!(move.x < -48.0f) && move.x <= 48.0f)
                {
                    move.x = 0.0f;
                }
                if (!(move.z < -48.0f) && move.z <= 48.0f)
                {
                    move.z = 0.0f;
                }
                if (cameraYaw < 0.0f)
                {
                    cameraYaw += 360.0f;
                }
                if (playerYaw < 0.0f)
                {
                    playerYaw += 360.0f;
                }
                if (K_VPad_IsRotating(work->rotateTask) == 1)
                {
                    return KWLNTASK_CONTINUE;
                }
                stickYaw = K_FldStick_GetHeading(0, 0);
                local.at.z = 1.0f;
                local.up.y = 1.0f;
                local.right.x = 1.0f;
                local.up.x = 0.0f;
                local.right.z = 0.0f;
                local.right.y = 0.0f;
                local.at.y = 0.0f;
                local.at.x = 0.0f;
                local.up.z = 0.0f;
                local.pos.z = 0.0f;
                local.pos.y = 0.0f;
                local.pos.x = 0.0f;
                local.flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
                RwMatrixRotate(&local, &axis, cameraYaw, rwCOMBINEPRECONCAT);
                RwMatrixRotate(&local, &axis, stickYaw, rwCOMBINEPRECONCAT);
                turning = K_VPad_StartRotate(work->rotateTask, playerYaw, cameraYaw + stickYaw, &local);
                if (K_VPad_IsRotating(work->rotateTask) == 0)
                {
                    K_FldFrame_CtlUpdateMdlMat(work->collisCtlTask, &local);
                    length = RwV3dLength(&move);
                    if (!(length <= 128.0f))
                    {
                        length = 128.0f;
                    }
                    if (length < 125.0f)
                    {
                        speed = 13.0f;
                    }
                    else
                    {
                        speed = 128.0f * gFldPadRunSpeedScale * sinf((1.5707964f * length) / 128.0f);
                    }
                    K_FldFrame_CtlMoveForward(work->collisCtlTask, speed);
                }
                sVPadMoveSpeed = speed;
                if (turning == 0)
                {
                    if (speed <= 13.0f)
                    {
                        if (work->animId != K_Support_GetWalkAnimId(1))
                        {
                            if (work->animDebounce < 2)
                            {
                                work->animDebounce++;
                            }
                            else
                            {
                                work->animState = 0;
                                work->animId = K_Support_GetWalkAnimId(1);
                                work->animDebounce = 0;
                            }
                        }
                    }
                    else
                    {
                        if (work->animId != K_Support_GetRunAnimId(1))
                        {
                            if (work->animDebounce < 2)
                            {
                                work->animDebounce++;
                            }
                            else
                            {
                                work->animState = 0;
                                work->animId = K_Support_GetRunAnimId(1);
                                work->animDebounce = 0;
                            }
                        }
                    }
                    if (work->animState == 0)
                    {
                        mdlAnimSet(work->mdl, 0, work->animId, 6, 1);
                        work->animState = 1;
                    }
                }
                work->moveTimer = 0;
                work->stationaryFrames = 0;
            }
            else
            {
                s32 fidget = 0;

                if (work->stationaryFrames < 4)
                {
                    work->stationaryFrames++;
                }
                else
                {
                    if (work->moveTimer == 0)
                    {
                        datSetFlag(FLG_HERO_HANDS_IN_POCKET, 0);
                        mdlAnimSet(work->mdl, 0, K_Support_GetIdleAnimId(1), 4, 1);
                    }
                    work->moveTimer++;
                    if (work->moveTimer == 60)
                    {
                        datSetFlag(FLG_HERO_HANDS_IN_POCKET, 1);
                        work->animState = 1;
                    }
                    else if (work->moveTimer > 360)
                    {
                        if (!(datGetBadStatusNoDown(PC_HERO) & UNIT_BADSTATUS_POISON))
                        {
                            fidget = 1;
                        }
                        work->moveTimer = 61;
                    }
                    if (mdlAnimGetId(work->mdl, 0) >= 6 && work->mdl->animSlots[0].anim.isAnimEnd == 1)
                    {
                        work->animState = 1;
                    }
                    if (work->animState == 1)
                    {
                        mdlAnimSet(work->mdl, 0, K_Support_GetIdleAnimId(1), 8, 1);
                        work->animState = 0;
                    }
                    if (fidget == 1)
                    {
                        mdlAnimSet(work->mdl, 0, K_Support_GetFidgetAnimId(1), 8, 0);
                    }
                }
            }
        }
        break;
    }
    case 2:
        if (kwlnTaskExists(work->eventTask) != 1)
        {
            K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 0);
            K_FldEvent_SetInputLocked(K_Field_Get()->eventTask, 0);
            work->state = 1;
        }
        break;
    case 5:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
// FUN_001e1200
void K_VPad_DestroyTask(KwlnTask* rotatePcTask)
{
    RwFree(rotatePcTask->workData);
}

/* Creates the "player pad proc" task for the hero (collision controller and model) and its rotate task; the update
 * task reads the pad every frame. */
// FUN_001e1230
KwlnTask* K_VPad_CreateTask(KwlnTask* parent, KwlnTask* collisCtlTask, Model* mdl)
{
    KwlnTask* task;
    VPadWork* work;

    work = RwCalloc(1, sizeof(VPadWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          "player pad proc",
                                          K_VPad_UpdateTask,
                                          K_VPad_DestroyTask,
                                          work);

    work->collisCtlTask = collisCtlTask;
    work->mdl = mdl;
    work->rotateTask = K_VPad_CreateRotateTask(task, collisCtlTask, mdl);

    return task;
}

// FUN_001e1300
void K_VPad_SetControlMode(KwlnTask* task, s32 controlMode)
{
    VPadWork* work;
    s16 animation;
    if (task == NULL)
    {
        return;
    }
    work = (VPadWork*)task->workData;
    work->animState = 0;
    work->controlMode = (u32)controlMode;
    animation = (s16)K_Support_GetIdleAnimId(1);
    mdlAnimSet(work->mdl, 0, animation, 8, 1);
}

// FUN_001e1360
void K_VPad_SetControlFlags(KwlnTask* task, s32 controlFlags)
{
    VPadWork* work;
    s16 animation;
    if (task == NULL)
    {
        return;
    }
    work = (VPadWork*)task->workData;
    work->animState = 0;
    work->controlFlags = (u32)controlFlags;
    animation = (s16)K_Support_GetIdleAnimId(1);
    mdlAnimSet(work->mdl, 0, animation, 8, 1);
}

// FUN_001e13c0
f32 K_VPad_GetMoveSpeed(void)
{
    f32 speed = sVPadMoveSpeed;
    if (speed <= 0.0f)
    {
        speed = gFldPadDefaultMoveSpeed;
    }
    return speed;
}

/* While rotating, applies one step of the turn (K_FldFrame_CtlRotate by `angle` about +Y); after maxSteps steps
 * updates the model matrix, releases the event task and returns to idle. */
// FUN_001e13f0
void* K_VPad_UpdateRotateTask(KwlnTask* rotatePcTask)
{
    static const RwV3d sAxis = { 0.0f, 1.0f, 0.0f }; // 00683da0
    PcRotateWork* work;
    RwV3d axis;

    work = (PcRotateWork*)rotatePcTask->workData;
    axis = sAxis;

    switch (work->state)
    {
        case PCROTATE_STATE_IDLE: break;

        case PCROTATE_STATE_ROTATING:
            work->steps++;

            K_FldFrame_CtlRotate(work->collisCtlTask, &axis, work->angle);

            if (work->steps >= work->maxSteps)
            {
                K_FldFrame_CtlUpdateMdlMat(work->collisCtlTask, &work->mat);
                K_FldEvent_SetInputLocked(K_Field_Get()->eventTask, false);
                work->state = PCROTATE_STATE_IDLE;
            }
    }

    return KWLNTASK_CONTINUE;
}
// FUN_001e14b0
void K_VPad_DestroyRotateTask(KwlnTask* rotatePcTask)
{
    RwFree(rotatePcTask->workData);
}

// FUN_001e14e0
KwlnTask* K_VPad_CreateRotateTask(KwlnTask* parent, KwlnTask* collisCtlTask, Model* mdl)
{
    PcRotateWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(PcRotateWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          "rotate pc",
                                          K_VPad_UpdateRotateTask,
                                          K_VPad_DestroyRotateTask,
                                          work);

    work->collisCtlTask = collisCtlTask;
    work->mdl = mdl;

    return task;
}

/* Starts the smooth turn of the hero towards the stick direction when it differs by more than 45 degrees. */
// FUN_001e1590
s32 K_VPad_StartRotate(KwlnTask* rotateTask, f32 playerHeading, f32 inputHeading, const RwMatrix* matrix)
{
    PcRotateWork* work;
    f32 direct;
    f32 wrapped;
    s32 maxSteps;
    s32 reverse;
    work = (PcRotateWork*)rotateTask->workData;
    if (work->state == PCROTATE_STATE_ROTATING)
    {
        return 0;
    }
    work->mat = *matrix;

    if (playerHeading > 360.0f)
    {
        playerHeading -= 360.0f;
    }
    work->startHeading = playerHeading;
    if (inputHeading > 360.0f)
    {
        inputHeading -= 360.0f;
    }
    work->targetHeading = inputHeading;
    if (playerHeading < inputHeading)
    {
        if (playerHeading > 359.999f)
        {
            playerHeading = 0.0f;
        }
        if (inputHeading > 359.999f)
        {
            inputHeading = 360.0f;
        }
        if (playerHeading < 0.001f)
        {
            playerHeading = 0.0f;
        }
        if (inputHeading < 0.001f)
        {
            inputHeading = 360.0f;
        }
        direct = inputHeading - playerHeading;
        wrapped = playerHeading + (360.0f - inputHeading);
        reverse = 0;
    }
    else
    {
        if (playerHeading > 359.999f)
        {
            playerHeading = 360.0f;
        }
        if (inputHeading > 359.999f)
        {
            inputHeading = 0.0f;
        }
        if (playerHeading < 0.001f)
        {
            playerHeading = 360.0f;
        }
        if (inputHeading < 0.001f)
        {
            inputHeading = 0.0f;
        }
        direct = playerHeading - inputHeading;
        wrapped = inputHeading + (360.0f - playerHeading);
        reverse = 1;
    }

    if (fabsf(direct) < fabsf(wrapped))
    {
        work->angle = direct;
        if (reverse == 1)
        {
            work->angle *= -1.0f;
        }
    }
    else
    {
        work->angle = wrapped;
        if (reverse == 0)
        {
            work->angle *= -1.0f;
        }
    }

    if (fabsf(work->angle) > 45.0f)
    {
        maxSteps = (s32)fabsf(work->angle) / 30;
        if (maxSteps <= 0)
        {
            maxSteps = 1;
        }
        work->maxSteps = maxSteps;
        work->steps = 0;
        work->angle /= (f32)work->maxSteps;
        work->state = PCROTATE_STATE_ROTATING;
        K_FldEvent_SetInputLocked(K_Field_Get()->eventTask, true);
        return 1;
    }
    return 0;
}

// FUN_001e1820
u32 K_VPad_IsRotating(KwlnTask* rotatePcTask)
{
    return ((PcRotateWork*)rotatePcTask->workData)->state == PCROTATE_STATE_ROTATING;
}

// FUN_001E1840
FieldRuntimeLists* K_VPad_GetFieldEditorNodes(void)
{
    return &sFieldRuntimeNodes;
}

/* State machine of the field editor (never ran in the 28 w4 routes): state 0 opens the 11-row ksk list box menu
 * (CAMERA, CREATE NPC, LIST NPC, CREATE POS, LIST POS, ALL CLEAR, SAVE, EXIT), state 2 starts the tool task of the
 * chosen row and state 3 waits for it. ALL CLEAR (4) and EXIT (5) ask NO / YES first; SAVE (6, 7) picks a file slot
 * 0..255 ("SAVEFILE = f%03d_%03d_%03d.FBN") and calls K_VPad_SaveFieldEditorNodes. */
// FUN_001E1850
void* K_VPad_UpdateFieldEditorTask(KwlnTask* task)
{
    RuntimeFieldEditorWork* work;
    u16 input;
    s32 result;
    char path[128];

    work = (RuntimeFieldEditorWork*)task->workData;
    switch (work->state)
    {
        case 0:
            work->menuTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
            sdkLboxAddDescriptors(work->menuTask, sVpadMainMenuDescriptors, 11);
            sdkLboxSetRequest(work->menuTask, 1);
            work->selection = gMtScene->fieldVariant;
            work->state++;
            break;

        case 1:
            work->state++;
            break;

        case K_FIELD_EDITOR_MENU:
            input = gPads[HPAD_PORT_1].btn.justPressed;
            if ((input & HPAD_BTN_CROSS) != 0)
            {
                result = sdkLboxGetSelectedId(work->menuTask);
                switch (result)
                {
                    case 0:
                        work->controllerTask = K_Support_CreateSetFreeCameraProcTask(task, kwlnGetMainCamera());
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x1ba, 0x38, 2);
                        K_SceneDraw_SetKskListBoxFlags(work->noticeTask, 1);
                        sdkLboxAddEntry(work->noticeTask, "FREE CAMERA MODE");
                        sdkLboxSetRequest(work->noticeTask, 1);
                        sdkLboxSetRequest(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case 1:
                        break;

                    case VPAD_FIELD_MENU_CREATE_NPC:
                        work->controllerTask = K_VPad_CreateCreateNpcTask(task);
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x256, 0x38, 2);
                        K_SceneDraw_SetKskListBoxFlags(work->noticeTask, 1);
                        sdkLboxAddEntry(work->noticeTask, "NPC");
                        sdkLboxSetRequest(work->noticeTask, 1);
                        sdkLboxSetRequest(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case VPAD_FIELD_MENU_LIST_NPC:
                        work->controllerTask = K_VPad_CreateCreateNpcListTask(task);
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x21a, 0x38, 2);
                        K_SceneDraw_SetKskListBoxFlags(work->noticeTask, 1);
                        sdkLboxAddEntry(work->noticeTask, "NPC LIST");
                        sdkLboxSetRequest(work->noticeTask, 1);
                        sdkLboxSetRequest(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case VPAD_FIELD_MENU_CREATE_POS:
                        work->controllerTask = K_FldPosEdit_CreateCreatePosTask(task);
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x256, 0x38, 2);
                        K_SceneDraw_SetKskListBoxFlags(work->noticeTask, 1);
                        sdkLboxAddEntry(work->noticeTask, "POS");
                        sdkLboxSetRequest(work->noticeTask, 1);
                        sdkLboxSetRequest(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case VPAD_FIELD_MENU_LIST_POS:
                        work->controllerTask = K_FldPosEdit_CreateCreateNpcListTask(task);
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x21a, 0x38, 2);
                        K_SceneDraw_SetKskListBoxFlags(work->noticeTask, 1);
                        sdkLboxAddEntry(work->noticeTask, "POS LIST");
                        sdkLboxSetRequest(work->noticeTask, 1);
                        sdkLboxSetRequest(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case VPAD_FIELD_MENU_GAP_AFTER_POS:
                        break;

                    case VPAD_FIELD_MENU_CLEAR_ALL:
                        work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x12c, 0xdc, 2);
                        sdkLboxAddEntry(work->choiceTask, &sChoiceNoText);
                        sdkLboxAddEntry(work->choiceTask, &sChoiceYesText);
                        sdkLboxSetRequest(work->choiceTask, 1);
                        sdkLboxSetRequest(work->menuTask, 0);
                        work->state = 4;
                        break;

                    case VPAD_FIELD_MENU_SAVE:
                        work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x40, 0x40, 2);
                        sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                                     gMtScene->fldMinorId, work->selection);
                        sdkLboxAddEntry(work->choiceTask, path);
                        sdkLboxSetRequest(work->choiceTask, 1);
                        sdkLboxSetRequest(work->menuTask, 0);
                        work->state = 6;
                        break;

                    case VPAD_FIELD_MENU_GAP_AFTER_SAVE:
                        break;

                    case VPAD_FIELD_MENU_EXIT:
                        work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x12c, 0xdc, 2);
                        sdkLboxAddEntry(work->choiceTask, &sChoiceNoText);
                        sdkLboxAddEntry(work->choiceTask, &sChoiceYesText);
                        sdkLboxSetRequest(work->choiceTask, 1);
                        sdkLboxSetRequest(work->menuTask, 0);
                        work->state = 5;
                        break;

                    default:
                        break;
                }
            }
            else if ((input & HPAD_BTN_CIRCLE) != 0)
            {
                work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x12c, 0xdc, 2);
                sdkLboxAddEntry(work->choiceTask, &sChoiceNoText);
                sdkLboxAddEntry(work->choiceTask, &sChoiceYesText);
                sdkLboxSetRequest(work->choiceTask, 1);
                sdkLboxSetRequest(work->menuTask, 0);
                work->state = 5;
            }
            break;

        case K_FIELD_EDITOR_WAIT_CONTROLLER:
            if (kwlnTaskExists(work->controllerTask) != 1)
            {
                sdkLboxSetRequest(work->menuTask, 1);
                if (work->noticeTask != NULL)
                {
                    kwlnTaskDestroyWithHierarchy(work->noticeTask);
                    work->noticeTask = NULL;
                }
                work->state = 2;
            }
            break;

        case K_FIELD_EDITOR_CONFIRM_CLEAR:
            input = gPads[HPAD_PORT_1].btn.justPressed;
            if ((input & HPAD_BTN_CROSS) != 0)
            {
                result = sdkLboxGetSelectedId(work->choiceTask);
                switch (result)
                {
                    case 0:
                        break;
                    case 1:
                        K_VPad_FreeAllFieldResourceNodes(1);
                        K_VPad_FreeAllFieldTaskNodes(1);
                        memset(&sFieldRuntimeNodes, 0, sizeof(sFieldRuntimeNodes));
                        break;
                    default:
                        break;
                }
                sdkLboxSetRequest(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            else if ((input & HPAD_BTN_CIRCLE) != 0)
            {
                sdkLboxSetRequest(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            break;

        case K_FIELD_EDITOR_CONFIRM_EXIT:
            input = gPads[HPAD_PORT_1].btn.justPressed;
            if ((input & HPAD_BTN_CROSS) != 0)
            {
                result = sdkLboxGetSelectedId(work->choiceTask);
                switch (result)
                {
                    case 0:
                        sdkLboxSetRequest(work->menuTask, 1);
                        kwlnTaskDestroyWithHierarchy(work->choiceTask);
                        work->state = 2;
                        break;
                    case 1:
                        work->state = 8;
                        break;
                    default:
                        break;
                }
            }
            else if ((input & HPAD_BTN_CIRCLE) != 0)
            {
                sdkLboxSetRequest(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            break;

        case K_FIELD_EDITOR_SELECT_SAVE_FILE:
            input = gPads[HPAD_PORT_1].btn.justPressedRepeat;
            if ((input & (HPAD_BTN_UP | HPAD_BTN_LEFT)) != 0)
            {
                work->selection++;
                if (work->selection > 0xff)
                {
                    work->selection = 0;
                }
                sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                             gMtScene->fldMinorId, work->selection);
                strcpy(sdkLboxGetEntryName(work->choiceTask, 0), path);
            }
            else if ((input & (HPAD_BTN_RIGHT | HPAD_BTN_DOWN)) != 0)
            {
                work->selection--;
                if (work->selection < 0)
                {
                    work->selection = 0xff;
                }
                sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                             gMtScene->fldMinorId, work->selection);
                strcpy(sdkLboxGetEntryName(work->choiceTask, 0), path);
            }
            else if ((input & (HPAD_BTN_R2 | HPAD_BTN_R1)) != 0)
            {
                work->selection += 10;
                if (work->selection > 0xff)
                {
                    work->selection = 0;
                }
                sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                             gMtScene->fldMinorId, work->selection);
                strcpy(sdkLboxGetEntryName(work->choiceTask, 0), path);
            }
            else if ((input & (HPAD_BTN_L2 | HPAD_BTN_L1)) != 0)
            {
                work->selection -= 10;
                if (work->selection < 0)
                {
                    work->selection = 0xff;
                }
                sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                             gMtScene->fldMinorId, work->selection);
                strcpy(sdkLboxGetEntryName(work->choiceTask, 0), path);
            }

            input = gPads[HPAD_PORT_1].btn.justPressed;
            if ((input & HPAD_BTN_CROSS) != 0)
            {
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x12c, 0xdc, 2);
                sdkLboxAddEntry(work->choiceTask, &sChoiceNoText);
                sdkLboxAddEntry(work->choiceTask, &sChoiceYesText);
                sdkLboxSetRequest(work->choiceTask, 1);
                work->state = 7;
            }
            else if ((input & HPAD_BTN_CIRCLE) != 0)
            {
                sdkLboxSetRequest(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            break;

        case K_FIELD_EDITOR_CONFIRM_SAVE:
            input = gPads[HPAD_PORT_1].btn.justPressed;
            if ((input & HPAD_BTN_CROSS) != 0)
            {
                result = sdkLboxGetSelectedId(work->choiceTask);
                switch (result)
                {
                    case 0:
                        break;
                    case 1:
                        if (K_VPad_SaveFieldEditorNodes((s16)work->selection) == 1)
                        {
                            K_SceneDraw_ShowDebugText((s32)task, 0, 0x190, "saved..");
                        }
                        else
                        {
                            K_SceneDraw_ShowDebugText((s32)task, 0, 0x190, "failed..");
                        }
                        break;
                    default:
                        break;
                }
                sdkLboxSetRequest(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            else if ((input & HPAD_BTN_CIRCLE) != 0)
            {
                sdkLboxSetRequest(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            break;

        case K_FIELD_EDITOR_EXIT:
            return KWLNTASK_STOP;

        default:
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001E2300. Tear down global field-transition state.
void K_VPad_DestroyFieldEditorTask(KwlnTask* task)
{
    K_VPad_FreeAllFieldResourceNodes(0);
    K_VPad_FreeAllFieldTaskNodes(0);
    memset(&sFieldRuntimeNodes, 0, sizeof(sFieldRuntimeNodes));
    RwFree(task->workData);
}

/* Creates the "field editor" task when a scene with a field is loaded (gMtScene->resManager set, fldMajorId != -1)
 * and fills the editor's node lists from it (K_VPad_BuildFieldEditorNodes). */
// FUN_001E2370. Create the field-transition task when scene state permits.
KwlnTask* K_VPad_CreateFieldEditorTask(KwlnTask* parent)
{
    RuntimeWork* work;
    KwlnTask* task;
    if (gMtScene->resManager == 0 || gMtScene->fldMajorId == FLD_MAJOR_NONE)
    {
        return NULL;
    }


    work = FIELD_RUNTIME_ALLOCATOR(1, 0x18, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "field editor", K_VPad_UpdateFieldEditorTask, K_VPad_DestroyFieldEditorTask, work);
    K_VPad_BuildFieldEditorNodes();
    return task;
}

/* measured: K_VPad_BuildFieldEditorNodes edits 14 -> 6 with opt_propagation off */
#pragma push
#pragma opt_propagation off
/* Fills the field editor's node lists from the scene's loaded NPC and position resources. */
// FUN_001E2430
void K_VPad_BuildFieldEditorNodes(void)
{
    ResrcModelNpc* npc;
    Resrc* resource;
    FieldRuntimeResourceNode* node;
    FieldRuntimeTaskNode* taskNode;
    RwMatrix* matrix;
    u32 flags;

    npc = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    resource = MT_Scene_GetResListHead(RESRC_TYPE_08);
    while (npc != NULL)
    {
        node = K_VPad_AllocFieldResourceNode();
        node->resource = npc->mdl;
        node->resourceId = npc->base.resTypeId;
        node->modelMajorId = npc->mdl->type;
        node->modelMinorId = npc->mdl->id;
        node->collisionRadius = K_FldFrame_CtlGetSphereCollisRadius(npc->collisCtlTask);
        if (npc->base.flags & RESRC_FLAG_CUSTOM_LIGHT)
        {
            node->flags |= FLDFBN_NPC_FLAG_CUSTOM_LIGHT;
        }
        else
        {
            node->flags &= ~1;
        }
        node->type = npc->fieldType;
        node->value = npc->fieldValue;
        node->sourceType = npc->sourceType;
        node->matrix = *mdlGetMatrix(npc->mdl);
        node->shadowType = K_FldShadow_GetRenderTexMode(npc->renderTexShadowTask);
        node->shadowRadius = K_FldShadow_GetRingRadius(npc->renderTexShadowTask);
        npc = (ResrcModelNpc*)npc->base.next;
    }
    while (resource != NULL)
    {
        taskNode = K_VPad_AllocFieldTaskNode();
        {
            RwV3d xAxis = {1.0f, 0.0f, 0.0f};
            RwV3d yAxis = {0.0f, 1.0f, 0.0f};
            RwV3d zAxis = {0.0f, 0.0f, 1.0f};
            RwMatrixTolerance tolerance;

            taskNode->resourceId = resource->resTypeId;
            taskNode->task = K_Draw_CreatePositionTask(NULL);
            K_Draw_GetPositionMatrix(taskNode->task)->at.z = 1.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->up.y = 1.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->right.x = 1.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->up.x = 0.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->right.z = 0.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->right.y = 0.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->at.y = 0.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->at.x = 0.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->up.z = 0.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->pos.z = 0.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->pos.y = 0.0f;
            K_Draw_GetPositionMatrix(taskNode->task)->pos.x = 0.0f;
            flags = K_Draw_GetPositionMatrix(taskNode->task)->flags | rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
            K_Draw_GetPositionMatrix(taskNode->task)->flags = flags;
            RwMatrixRotate(K_Draw_GetPositionMatrix(taskNode->task), &xAxis, resource->rotation.x, rwCOMBINEPOSTCONCAT);
            RwMatrixRotate(K_Draw_GetPositionMatrix(taskNode->task), &yAxis, resource->rotation.y, rwCOMBINEPOSTCONCAT);
            RwMatrixRotate(K_Draw_GetPositionMatrix(taskNode->task), &zAxis, resource->rotation.z, rwCOMBINEPOSTCONCAT);
            matrix = K_Draw_GetPositionMatrix(taskNode->task);
            matrix->pos = resource->position;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(K_Draw_GetPositionMatrix(taskNode->task), &tolerance);
            RwMatrixUpdate(K_Draw_GetPositionMatrix(taskNode->task));
            taskNode->matrix = *K_Draw_GetPositionMatrix(taskNode->task);
        }
        resource = resource->next;
    }
}
#pragma pop

// FUN_001E2810. Find a loaded field resource by its 16-bit identifier.
FieldRuntimeResourceNode* K_VPad_FindFieldResourceNode(u32 resourceId)
{
    FieldRuntimeResourceNode* node;

    node = sFieldRuntimeNodes.resources;
    resourceId = (u16)resourceId;
    while (node != NULL)
    {
        if (node->resourceId == resourceId)
        {
            break;
        }
        node = node->next;
    }
    return node;
}

// FUN_001E2850. Allocate and prepend a field resource node.
FieldRuntimeResourceNode* K_VPad_AllocFieldResourceNode(void)
{
    FieldRuntimeResourceNode* node;

    node = FIELD_RUNTIME_ALLOCATOR(1, 0x70, 0x40000);
    if (sFieldRuntimeNodes.resources != NULL)
    {
        sFieldRuntimeNodes.resources->previous = node;
    }
    node->next = sFieldRuntimeNodes.resources;
    sFieldRuntimeNodes.resources = node;
    return node;
}

// FUN_001E28A0. Unlink and release a field resource node.
void K_VPad_FreeFieldResourceNode(FieldRuntimeResourceNode* node, s32 releaseResource)
{
    if (releaseResource == 1)
    {
        MT_Scene_DestroyRes(node->resourceId);
    }
    if (node->previous != NULL)
    {
        node->previous->next = node->next;
    }
    else
    {
        sFieldRuntimeNodes.resources = node->next;
    }
    if (node->next != NULL)
    {
        node->next->previous = node->previous;
    }
    RwFree(node);
}

/* Clears the list of placed NPC nodes (with or without releasing their resources). */
// Provisional name: debug editor block: 'FreeAllFieldResourceNodes' role of the list | runev1 run, still open: which editor action calls them
// FUN_001E2930
void K_VPad_FreeAllFieldResourceNodes(s32 releaseResources)
{
    FieldRuntimeResourceNode* node;

    node = sFieldRuntimeNodes.resources;
    while (node != NULL)
    {
        if (releaseResources == 1)
        {
            MT_Scene_DestroyRes(node->resourceId);
        }
        if (node->previous != NULL)
        {
            node->previous->next = node->next;
        }
        else
        {
            sFieldRuntimeNodes.resources = node->next;
        }
        if (node->next != NULL)
        {
            node->next->previous = node->previous;
        }
        RwFree(node);
        node = node->next;
    }
}

// FUN_001E29E0. Find a field task by its 16-bit resource identifier.
FieldRuntimeTaskNode* K_VPad_FindFieldTaskNode(u32 resourceId)
{
    FieldRuntimeTaskNode* node;

    node = sFieldRuntimeNodes.tasks;
    resourceId = (u16)resourceId;
    while (node != NULL)
    {
        if (node->resourceId == resourceId)
        {
            break;
        }
        node = node->next;
    }
    return node;
}

// FUN_001E2A20. Allocate and prepend a field task node.
FieldRuntimeTaskNode* K_VPad_AllocFieldTaskNode(void)
{
    FieldRuntimeTaskNode* node;

    node = FIELD_RUNTIME_ALLOCATOR(1, 0x60, 0x40000);
    if (sFieldRuntimeNodes.tasks != NULL)
    {
        sFieldRuntimeNodes.tasks->previous = node;
    }
    node->next = sFieldRuntimeNodes.tasks;
    sFieldRuntimeNodes.tasks = node;
    return node;
}

// FUN_001E2A70. Unlink and release a field task node.
void K_VPad_FreeFieldTaskNode(FieldRuntimeTaskNode* node, s32 releaseResource)
{
    if (releaseResource == 1)
    {
        MT_Scene_DestroyRes(node->resourceId);
    }
    kwlnTaskDestroyWithHierarchy(node->task);
    if (node->previous != NULL)
    {
        node->previous->next = node->next;
    }
    else
    {
        sFieldRuntimeNodes.tasks = node->next;
    }
    if (node->next != NULL)
    {
        node->next->previous = node->previous;
    }
    RwFree(node);
}

/* Clears the list of placed position nodes. */
// Provisional name: debug editor block: the task node list role | runev1 run, still open: which editor action calls them
// FUN_001E2B10
void K_VPad_FreeAllFieldTaskNodes(s32 releaseResources)
{
    FieldRuntimeTaskNode* node;

    node = sFieldRuntimeNodes.tasks;
    while (node != NULL)
    {
        if (releaseResources == 1)
        {
            MT_Scene_DestroyRes(node->resourceId);
        }
        kwlnTaskDestroyWithHierarchy(node->task);
        if (node->previous != NULL)
        {
            node->previous->next = node->next;
        }
        else
        {
            sFieldRuntimeNodes.tasks = node->next;
        }
        if (node->next != NULL)
        {
            node->next->previous = node->previous;
        }
        RwFree(node);
        node = node->next;
    }
}

/* SAVE entry of the field editor: serialises the placed NPC and position nodes (FBN record layout) and reports
 * success. */
// Provisional name: 'SaveFieldEditorNodes': the tail that writes the buffer out was not re-read; refuses when gFldTalkModelSupplied == 1 or no field is loaded
// FUN_001E2BD0. Serialize and release the active field-transition lists.
s32 K_VPad_SaveFieldEditorNodes(void)
{
    typedef struct RuntimeSerializedHeader
    {
        u32 magic;
        u32 version;
        u32 firstCount;
        u32 firstSize;
        u32 secondCount;
        u32 secondSize;
    } RuntimeSerializedHeader;

    FieldRuntimeLists* heads;
    RuntimeSerializedHeader* header;
    FieldRuntimeResourceNode* first;
    FieldRuntimeTaskNode* second;
    FieldRuntimeTaskNode* initialSecond;
    u8* output;
    RuntimeSerializedHeader* allocation;
    s32 firstCount;
    s32 secondCount;

    heads = K_VPad_GetFieldEditorNodes();
    first = heads->resources;
    heads = K_VPad_GetFieldEditorNodes();
    initialSecond = heads->tasks;
    if (gFldTalkModelSupplied == 1)
    {
        return 0;
    }
    if (gMtScene->fldMajorId == FLD_MAJOR_NONE)
    {
        return 0;
    }

    firstCount = 0;
    while (first != NULL)
    {
        first = first->next;
        firstCount++;
    }
    secondCount = 0;
    while (initialSecond != NULL)
    {
        initialSecond = initialSecond->next;
        secondCount++;
    }

    allocation = FIELD_RUNTIME_ALLOCATOR(
        1, firstCount * sizeof(FieldRuntimeResourceNode) + sizeof(RuntimeSerializedHeader) +
               secondCount * sizeof(FieldRuntimeTaskNode),
        0x40000);
    header = allocation;
    header->magic = 0x12345678;
    header->version = 0x10001;
    header->firstCount = firstCount;
    header->firstSize = sizeof(FieldRuntimeResourceNode);
    header->secondCount = secondCount;
    header->secondSize = sizeof(FieldRuntimeTaskNode);
    output = (u8*)(header + 1);

    heads = K_VPad_GetFieldEditorNodes();
    first = heads->resources;
    while (first != NULL)
    {
        memcpy(output, first, sizeof(FieldRuntimeResourceNode));
        output += sizeof(FieldRuntimeResourceNode);
        first = first->next;
    }
    heads = K_VPad_GetFieldEditorNodes();
    second = heads->tasks;
    while (second != NULL)
    {
        memcpy(output, second, sizeof(FieldRuntimeTaskNode));
        output += sizeof(FieldRuntimeTaskNode);
        second = second->next;
    }
    RwFree(allocation);
    return 1;
}


/* The list entry's value slot: an int for the numeric entries, a 16-bit resource id for the "RESID" entry, a node
 * pointer in the list editors; each use says which. */
extern void sdkLboxRemoveEntry(KwlnTask* task, s32 id);
extern void func_001a0dc0(u16 resourceId, s32 value);
extern void K_FldFrame_CtlSetPosition(KwlnTask* collisCtlTask, const RwV3d* position);
extern void K_FldShadow_SetRingRadius(KwlnTask* renderTexTask, f32 radius);
/* Cross-unit split: the owner (src/Scene/mt_scene.c) defines the second parameter as u8, the callers here see an int.
 * K_VPad_UpdateCreateNpcTask loads the byte field and then the id (`lbu $a1,0x20($s2); daddu $a0,$s0,$zero` at 0x001e438c); with
 * the u8 prototype the converted argument is evaluated first and the two instructions swap. Only that call uses it. */
static const KWindowEntryDescriptor sVpadNpcCreateDescriptors[8] = // 00684120
{
    { "RESID", 3, 0, 0, 0, 1023, 0, 0 },
    { "MAJOR ID", 3, 0, 0, 0, 11, 0, 0 },
    { "MINOR ID", 3, 0, 0, 0, 65535, 0, 0 },
    { "SEPARATE LIGHT", 2, 0, 0, 0, 0, 0, 0 },
    { "COLLIS RADIUS", 3, 0, 60, 0, 300, 0, 0 },
    { "SHADOW TYPE", 3, 0, 3, 0, 4, 0, 0 },
    { "SHADOW RADIUS", 3, 0, 30, 0, 300, 0, 0 },
    { "CREATE!!", 0, 0, 0, 0, 0, 0, 0 },
};
static const KWindowEntryDescriptor sVpadPosCreateDescriptors[2] = // 00684220
{
    { "RESID", 3, 0, 0, 0, 1023, 0, 0 },
    { "CREATE!!", 0, 0, 0, 0, 0, 0, 0 },
};


/* NPC placement editor state: the entry window, the values read from it, the model being loaded and the collision
 * controller it is moved with. */
typedef struct FieldNpcPlaceWork
{
    u32 state;               // 0x00
    void* windowTask;        // 0x04
    void* confirmTask;       // 0x08
    s32 count;               // 0x0c
    u16 modelMajorId;              // 0x10
    u16 modelMinorId;              // 0x12
    u16 resourceId;          // 0x14
    u8 type;                 // 0x16
    u8 flags;                // 0x17
    f32 collisionRadius;              // 0x18
    u32 value;               // 0x1c
    u8 shadowType;               // 0x20
    u8 sourceType;           // 0x21
    f32 shadowRadius;               // 0x24
    Model* model;            // 0x28
    KwlnTask* collisCtlTask; // 0x2c
} FieldNpcPlaceWork;
void* K_VPad_UpdateCreateNpcTask(KwlnTask* task);
// FUN_001E3F10
/* NPC placement editor: STATIC (model major / minor id, collision radius, shadow type and shadow radius entered in a list window) or VIRTUAL
 * (field/editor.RMD), loads the model, creates the NPC resource 1000 units ahead of the camera, moves it with the
 * pad through its collision controller and registers it as a placed resource node. The record and the scene
 * resource take the type and value in one assignment each (one load, two stores: 0x001e49b4, 0x001e4a08). */
void* K_VPad_UpdateCreateNpcTask(KwlnTask* task)
{
    FieldNpcPlaceWork* work;
    u16 id;
    u16 key;

    work = (FieldNpcPlaceWork*)task->workData;
    switch (work->state)
    {
    case 0:
        work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 290, 220, 2);
        sdkLboxAddEntry(work->windowTask, "STATIC");
        sdkLboxAddEntry(work->windowTask, "VIRTUAL");
        sdkLboxSetRequest(work->windowTask, 1);
        work->state++;
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
        {
            switch (sdkLboxGetSelectedId(work->windowTask))
            {
            case 0:
                kwlnTaskDestroyWithHierarchy(work->windowTask);
                work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
                sdkLboxAddDescriptors(work->windowTask, sVpadNpcCreateDescriptors, 8);
                sdkLboxSetRequest(work->windowTask, 1);
                work->state = 2;
                break;
            case 1:
                kwlnTaskDestroyWithHierarchy(work->windowTask);
                work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
                sdkLboxAddDescriptors(work->windowTask, sVpadPosCreateDescriptors, 2);
                sdkLboxSetRequest(work->windowTask, 1);
                work->state = 3;
                break;
            }
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE)
        {
            work->state = 6;
        }
        break;
    case VPAD_NPC_CREATE_EDIT_NPC:
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
        {
            switch (sdkLboxGetSelectedId(work->windowTask))
            {
            case VPAD_NPC_CREATE:
                id = *(u16*)sdkLboxGetValuePtr(work->windowTask, 0);
                work->modelMajorId = *(s32*)sdkLboxGetValuePtr(work->windowTask, 1);
                work->modelMinorId = *(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_MODEL_MINOR_ID);
                work->collisionRadius = (f32)*(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_COLLISION_RADIUS);
                work->shadowType = *(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SHADOW_TYPE);
                work->shadowRadius = (f32)*(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SHADOW_RADIUS);
                work->sourceType = 0;
                if (*(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SEPARATE_LIGHT) == 1)
                {
                    work->flags |= FLDFBN_NPC_FLAG_CUSTOM_LIGHT;
                }
                else
                {
                    work->flags &= ~1;
                }
                key = RESRC_MAKE_TYPEID(id, RESRC_TYPE_MODELNPC);
                if (K_VPad_FindFieldResourceNode(key) != NULL)
                {
                    K_SceneDraw_ShowDebugText((s32)task, 0, 0xb4, "already exist resource ID");
                }
                else
                {
                    work->model = mdlCreateAndResolvePath(work->modelMajorId, work->modelMinorId, 0);
                    work->state = 4;
                }
                break;
            }
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE)
        {
            work->state = 6;
        }
        break;
    case VPAD_NPC_CREATE_EDIT_POS:
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
        {
            switch (sdkLboxGetSelectedId(work->windowTask))
            {
            case 1:
                id = *(u16*)sdkLboxGetValuePtr(work->windowTask, 0);
                work->modelMajorId = 4;
                work->modelMinorId = 0xffff;
                work->collisionRadius = 30.0f;
                work->shadowType = 3;
                work->shadowRadius = 60.0f;
                work->sourceType = 1;
                key = RESRC_MAKE_TYPEID(id, RESRC_TYPE_MODELNPC);
                if (K_VPad_FindFieldResourceNode(key) != NULL)
                {
                    K_SceneDraw_ShowDebugText((s32)task, 0, 0xb4, "already exist resource ID");
                }
                else
                {
                    work->model = mdlCreateFromPath(4, 0xffff, "field/editor.RMD", 0);
                    work->state = 4;
                }
                break;
            }
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE)
        {
            work->state = 6;
        }
        break;
    case VPAD_NPC_CREATE_LOAD_MODEL:
        id = *(u16*)sdkLboxGetValuePtr(work->windowTask, 0);
        if (mdlStreamRead(work->model) != 0)
        {
            RwMatrix* ltm;
            RwV3d position;
            RwV3d ahead;

            work->resourceId = MT_Scene_CreateResModelNpc(id, work->shadowType, work->model);
            func_001a0dc0(work->resourceId, 1);
            work->collisCtlTask = ((ResrcModelNpc*)MT_Scene_GetRes(work->resourceId))->collisCtlTask;
            K_FldFrame_CtlSetSphereCollisRadius(work->collisCtlTask, work->collisionRadius);
            K_FldFrame_CtlSetFlags(work->collisCtlTask, COLLISCTL_FLAG_DEBUGDRAW);
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            ltm = RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent);
            position = ltm->pos;
            ahead = ltm->at;
            RwV3dNormalize(&ahead, &ahead);
            RwV3dScale(&ahead, &ahead, 1000.0f);
            position.x += ahead.x;
            position.y += ahead.y;
            position.z += ahead.z;
            K_FldFrame_CtlSetPosition(work->collisCtlTask, &position);
            work->state++;
        }
        break;
    case VPAD_NPC_CREATE_PLACE:
    {
        RwV3d direction;
        RwV3d stick = {0};
        RwV3d axis = {0.0f, 1.0f, 0.0f};
        f32 yaw;

        yaw = KDraw_MatrixYawDeg(RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent));
        stick.z = (f32)(u32)gPads[HPAD_PORT_1].lstickY - 128.0f;
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP)
        {
            stick.z = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN)
        {
            stick.z = 128.0f;
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].lstickX - 128.0f;
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT)
        {
            stick.x = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT)
        {
            stick.x = 128.0f;
        }
        if (stick.z < -48.0f || !(stick.z <= 48.0f) || stick.x < -48.0f || !(stick.x <= 48.0f))
        {
            RwMatrix local;

            local.at.z = 1.0f;
            local.up.y = 1.0f;
            local.right.x = 1.0f;
            local.up.x = 0.0f;
            local.right.z = 0.0f;
            local.right.y = 0.0f;
            local.at.y = 0.0f;
            local.at.x = 0.0f;
            local.up.z = 0.0f;
            local.pos.z = 0.0f;
            local.pos.y = 0.0f;
            local.pos.x = 0.0f;
            local.flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
            RwMatrixRotate(&local, &axis, yaw, rwCOMBINEPRECONCAT);
            RwV3dNormalize(&direction, &stick);
            direction.x = -direction.x;
            direction.y = -direction.y;
            direction.z = -direction.z;
            RwV3dTransformPoint(&direction, &direction, &local);
            if (stick.x < 1.0f)
            {
                stick.x *= -1.0f;
            }
            if (stick.z < 1.0f)
            {
                stick.z *= -1.0f;
            }
            K_FldFrame_CtlMoveInDir(0.12f * (stick.x + stick.z) / 2.0f, work->collisCtlTask, &direction);
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].rstickX - 128.0f;
        if (stick.x < -48.0f || !(stick.x <= 48.0f))
        {
            K_FldFrame_CtlRotate(work->collisCtlTask, &axis, -0.025f * stick.x);
        }
        if (gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_R2 | HPAD_BTN_L1))
        {
            RwV3d lowered = K_FldFrame_CtlGetPos(work->collisCtlTask);

            lowered.y -= 10.0f;
            K_FldFrame_CtlSetPosition(work->collisCtlTask, &lowered);
        }
        else if (gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_L2 | HPAD_BTN_R1))
        {
            RwV3d raised = K_FldFrame_CtlGetPos(work->collisCtlTask);

            raised.y += 10.0f;
            K_FldFrame_CtlSetPosition(work->collisCtlTask, &raised);
        }
        else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_SQUARE)
        {
            K_FldFrame_SnapToGround(work->collisCtlTask);
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE)
        {
            MT_Scene_DestroyRes(work->resourceId);
            work->state = 0;
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
        {
            FieldRuntimeResourceNode* placed;
            ResrcModelNpc* resource;
            RwV3d rotation;

            placed = K_VPad_AllocFieldResourceNode();
            resource = (ResrcModelNpc*)MT_Scene_GetRes(work->resourceId);
            placed->resource = work->model;
            placed->resourceId = work->resourceId;
            placed->modelMajorId = work->modelMajorId;
            placed->modelMinorId = work->modelMinorId;
            placed->collisionRadius = work->collisionRadius;
            /* One value into two records: retail loads work->type once and stores twice (0x001e49b4). */
            resource->fieldType = placed->type = work->type;
            placed->flags = work->flags;
            placed->sourceType = work->sourceType;
            if (placed->flags & FLDFBN_NPC_FLAG_CUSTOM_LIGHT)
            {
                resource->base.flags |= RESRC_FLAG_CUSTOM_LIGHT;
            }
            else
            {
                resource->base.flags &= ~RESRC_FLAG_CUSTOM_LIGHT;
            }
            resource->fieldValue = placed->value = work->value;
            placed->matrix = *mdlGetMatrix(work->model);
            placed->shadowType = work->shadowType;
            placed->shadowRadius = work->shadowRadius;
            K_FldShadow_SetRingRadius(resource->renderTexShadowTask, work->shadowRadius);
            rotation.x = KDraw_MatrixPitchDeg(&placed->matrix);
            rotation.y = KDraw_MatrixYawDeg(&placed->matrix);
            rotation.z = KDraw_MatrixRollDeg(&placed->matrix);
            MT_Scene_SetResPlacement(placed->resourceId, &placed->matrix.pos, &rotation);
            K_FldFrame_CtlClearFlags(work->collisCtlTask, COLLISCTL_FLAG_DEBUGDRAW);
            RwMatrixUpdate(mdlGetMatrix(placed->resource));
            work->state = 0;
        }
        break;
    }
    case VPAD_NPC_CREATE_STOP:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001E4B10
void K_VPad_DestroyCreateNpcTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001E4B40. Create the primary field controller task.
void* K_VPad_CreateCreateNpcTask(void* parent)
{
    void* work;

    work = FIELD_RUNTIME_ALLOCATOR(1, 0x30, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    return kwlnTaskCreateWithAutoPriority(
        parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "create Npc",
        K_VPad_UpdateCreateNpcTask, K_VPad_DestroyCreateNpcTask, work);
}

void* K_VPad_UpdateCreateNpcListTask(KwlnTask* task);
// FUN_001E4BC0
/* Editor for the NPCs already placed: lists the resource nodes ("ResID=%04d Major=%d Minor=%03d"), flags the picked
 * one's collision controller, lets its radius / shadow / scale / flag be edited in the entry window, moves it with the
 * pad ("MOVE NPC") or deletes it after a NO/YES window ("DELETE NPC"), and writes the values back on circle. Retail
 * calls MT_Scene_SetResPlacement twice there, the first time before the rotation is computed (0x001e5214). */
void* K_VPad_UpdateCreateNpcListTask(KwlnTask* task)
{
    FieldNpcPlaceWork* work;
    FieldRuntimeResourceNode* node;
    ResrcModelNpc* resource;
    s32 i;
    char name[0x80];

    work = (FieldNpcPlaceWork*)task->workData;
    switch (work->state)
    {
    case 0:
        node = K_VPad_GetFieldEditorNodes()->resources;
        work->count = 0;
        work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
        while (node != NULL)
        {
            sprintf(name, "ResID=%04d Major=%d Minor=%03d", node->resourceId & 0x3ff, node->modelMajorId, node->modelMinorId);
            *(FieldRuntimeResourceNode**)sdkLboxGetValuePtr(work->windowTask, sdkLboxAddEntry(work->windowTask, name)) = node;
            work->count++;
            node = node->next;
        }
        if (work->count == 0)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->state = 6;
        }
        else
        {
            sdkLboxSetRequest(work->windowTask, 1);
            work->state++;
        }
        break;
    case 1:
    {
        FieldRuntimeResourceNode* entry;

        for (i = 0; i < work->count; i++)
        {
            entry = *(FieldRuntimeResourceNode**)sdkLboxGetValuePtr(work->windowTask, i);
            K_FldFrame_CtlClearFlags(((ResrcModelNpc*)MT_Scene_GetRes(entry->resourceId))->collisCtlTask, COLLISCTL_FLAG_DEBUGDRAW);
        }
        node = *(FieldRuntimeResourceNode**)sdkLboxGetValuePtr(work->windowTask, sdkLboxGetSelectedId(work->windowTask));
        K_FldFrame_CtlSetFlags(((ResrcModelNpc*)MT_Scene_GetRes(node->resourceId))->collisCtlTask, COLLISCTL_FLAG_DEBUGDRAW);
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->model = node->resource;
            work->resourceId = node->resourceId;
            work->modelMajorId = node->modelMajorId;
            work->modelMinorId = node->modelMinorId;
            work->collisionRadius = node->collisionRadius;
            work->flags = node->flags;
            work->type = node->type;
            work->value = node->value;
            work->shadowType = node->shadowType;
            work->shadowRadius = node->shadowRadius;
            resource = (ResrcModelNpc*)MT_Scene_GetRes(work->resourceId);
            work->collisCtlTask = resource->collisCtlTask;
            K_FldFrame_CtlSetFlags(work->collisCtlTask, COLLISCTL_FLAG_DEBUGDRAW);
            if (work->flags & FLDFBN_NPC_FLAG_CUSTOM_LIGHT)
            {
                resource->base.flags |= RESRC_FLAG_CUSTOM_LIGHT;
            }
            else
            {
                resource->base.flags &= ~RESRC_FLAG_CUSTOM_LIGHT;
            }
            work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
            sdkLboxAddDescriptors(work->windowTask, sVpadNpcCreateDescriptors, 8);
            *(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_COLLISION_RADIUS) = (s32)work->collisionRadius;
            *(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SHADOW_TYPE) = work->shadowType;
            *(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SHADOW_RADIUS) = (s32)work->shadowRadius;
            if (work->flags & FLDFBN_NPC_FLAG_CUSTOM_LIGHT)
            {
                *(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SEPARATE_LIGHT) = 1;
            }
            else
            {
                *(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SEPARATE_LIGHT) = 0;
            }
            sdkLboxRemoveEntry(work->windowTask, 1);
            sdkLboxRemoveEntry(work->windowTask, 2);
            sdkLboxRemoveEntry(work->windowTask, 0);
            sdkLboxRemoveEntry(work->windowTask, 7);
            sdkLboxAddEntry(work->windowTask, "MOVE NPC");
            sdkLboxAddEntry(work->windowTask, "DELETE NPC");
            sdkLboxSetRequest(work->windowTask, 1);
            work->state++;
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->state = 6;
        }
        break;
    }
    case 2:
        work->state++;
        break;
    case VPAD_NPC_LIST_EDIT_PROPERTIES:
        work->collisionRadius = (f32)*(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_COLLISION_RADIUS);
        K_FldFrame_CtlSetSphereCollisRadius(work->collisCtlTask, work->collisionRadius);
        work->shadowType = *(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SHADOW_TYPE);
        work->shadowRadius = (f32)*(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SHADOW_RADIUS);
        if (*(s32*)sdkLboxGetValuePtr(work->windowTask, VPAD_NPC_SEPARATE_LIGHT) == 1)
        {
            work->flags |= FLDFBN_NPC_FLAG_CUSTOM_LIGHT;
        }
        else
        {
            work->flags &= ~1;
        }
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
        {
            switch (sdkLboxGetSelectedId(work->windowTask))
            {
            case VPAD_NPC_MOVE:
                sdkLboxSetRequest(work->windowTask, 0);
                work->state++;
                break;
            case VPAD_NPC_DELETE:
                work->confirmTask = K_SceneDraw_CreateKskListBoxTask(task, 300, 220, 2);
                sdkLboxAddEntry(work->confirmTask, "NO");
                sdkLboxAddEntry(work->confirmTask, "YES");
                sdkLboxSetRequest(work->confirmTask, 1);
                sdkLboxSetRequest(work->windowTask, 0);
                work->state = 5;
                break;
            }
        }
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE)
        {
            RwV3d rotation;

            node = K_VPad_FindFieldResourceNode(work->resourceId);
            resource = (ResrcModelNpc*)MT_Scene_GetRes(work->resourceId);
            node->matrix = *mdlGetMatrix(work->model);
            node->collisionRadius = work->collisionRadius;
            node->flags = work->flags;
            if (node->flags & FLDFBN_NPC_FLAG_CUSTOM_LIGHT)
            {
                resource->base.flags |= RESRC_FLAG_CUSTOM_LIGHT;
            }
            else
            {
                resource->base.flags &= ~RESRC_FLAG_CUSTOM_LIGHT;
            }
            /* One value into two records, as in K_VPad_UpdateCreateNpcTask (lbu; sb; sh at 0x001e51f0). */
            resource->fieldType = node->type = work->type;
            resource->fieldValue = node->value = work->value;
            MT_Scene_SetResPlacement(node->resourceId, &node->matrix.pos, &rotation);
            node->shadowType = work->shadowType;
            node->shadowRadius = work->shadowRadius;
            K_FldShadow_SetRingRadius(resource->renderTexShadowTask, work->shadowRadius);
            rotation.x = KDraw_MatrixPitchDeg(&node->matrix);
            rotation.y = KDraw_MatrixYawDeg(&node->matrix);
            rotation.z = KDraw_MatrixRollDeg(&node->matrix);
            MT_Scene_SetResPlacement(node->resourceId, &node->matrix.pos, &rotation);
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            K_FldFrame_CtlClearFlags(work->collisCtlTask, COLLISCTL_FLAG_DEBUGDRAW);
            work->state = 0;
        }
        break;
    case VPAD_NPC_LIST_MOVE:
    {
        RwV3d direction;
        RwV3d stick = {0};
        RwV3d axis = {0.0f, 1.0f, 0.0f};
        f32 yaw;

        yaw = KDraw_MatrixYawDeg(RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent));
        stick.z = (f32)(u32)gPads[HPAD_PORT_1].lstickY - 128.0f;
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP)
        {
            stick.z = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN)
        {
            stick.z = 128.0f;
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].lstickX - 128.0f;
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT)
        {
            stick.x = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT)
        {
            stick.x = 128.0f;
        }
        if (stick.z < -48.0f || !(stick.z <= 48.0f) || stick.x < -48.0f || !(stick.x <= 48.0f))
        {
            RwMatrix local;

            local.at.z = 1.0f;
            local.up.y = 1.0f;
            local.right.x = 1.0f;
            local.up.x = 0.0f;
            local.right.z = 0.0f;
            local.right.y = 0.0f;
            local.at.y = 0.0f;
            local.at.x = 0.0f;
            local.up.z = 0.0f;
            local.pos.z = 0.0f;
            local.pos.y = 0.0f;
            local.pos.x = 0.0f;
            local.flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
            RwMatrixRotate(&local, &axis, yaw, rwCOMBINEPRECONCAT);
            RwV3dNormalize(&direction, &stick);
            direction.x = -direction.x;
            direction.y = -direction.y;
            direction.z = -direction.z;
            RwV3dTransformPoint(&direction, &direction, &local);
            if (stick.x < 1.0f)
            {
                stick.x *= -1.0f;
            }
            if (stick.z < 1.0f)
            {
                stick.z *= -1.0f;
            }
            K_FldFrame_CtlMoveInDir(0.12f * (stick.x + stick.z) / 2.0f, work->collisCtlTask, &direction);
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].rstickX - 128.0f;
        if (stick.x < -48.0f || !(stick.x <= 48.0f))
        {
            K_FldFrame_CtlRotate(work->collisCtlTask, &axis, -0.025f * stick.x);
        }
        if (gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_R2 | HPAD_BTN_L1))
        {
            RwV3d lowered = K_FldFrame_CtlGetPos(work->collisCtlTask);

            lowered.y -= 10.0f;
            K_FldFrame_CtlSetPosition(work->collisCtlTask, &lowered);
        }
        else if (gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_L2 | HPAD_BTN_R1))
        {
            RwV3d raised = K_FldFrame_CtlGetPos(work->collisCtlTask);

            raised.y += 10.0f;
            K_FldFrame_CtlSetPosition(work->collisCtlTask, &raised);
        }
        else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_SQUARE)
        {
            K_FldFrame_SnapToGround(work->collisCtlTask);
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & (HPAD_BTN_CROSS | HPAD_BTN_CIRCLE))
        {
            sdkLboxSetRequest(work->windowTask, 1);
            work->state = 3;
        }
        break;
    }
    case VPAD_NPC_LIST_CONFIRM_DELETE:
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
        {
            switch (sdkLboxGetSelectedId(work->confirmTask))
            {
            case 0:
                sdkLboxSetRequest(work->windowTask, 1);
                work->state = 3;
                break;
            case 1:
                K_VPad_FreeFieldResourceNode(K_VPad_FindFieldResourceNode(work->resourceId), 1);
                kwlnTaskDestroyWithHierarchy(work->windowTask);
                work->state = 0;
                break;
            }
            kwlnTaskDestroyWithHierarchy(work->confirmTask);
        }
        break;
    case VPAD_NPC_LIST_STOP:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001E5820
void K_VPad_DestroyCreateNpcListTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001E5850. Create the field controller task.
void* K_VPad_CreateCreateNpcListTask(void* parent)
{
    void* work;

    work = FIELD_RUNTIME_ALLOCATOR(1, 0x30, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    return kwlnTaskCreateWithAutoPriority(
        parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "create Npc list",
        K_VPad_UpdateCreateNpcListTask, K_VPad_DestroyCreateNpcListTask, work);
}

/* Builds a width x depth rectangle in the XZ plane around the origin, rotates it by `angle` about the axis sKVpadAxis
 * and moves it by `translation`; writes the 4 vertices (used for field hit areas: mt_scene.c hit resources, the k_dungeon.c light quads).
 * The quad lies in the XZ plane (y = 0). The Persona 4 function with the same bytes is called vpadBuildRotatedQuad: a hint only, the
 * `Vpad` word has no P3 witness, and the function sits in k_vpad.c by address, not by role. */
// FUN_001E6AF0
void K_BuildRotatedXzQuad(RwV3d* vertices, const RwV3d* translation,
                   f32 width, f32 depth, f32 angle)
{
    RwMatrix* matrix;
    RwV3d axis;
    s32 i;

    matrix = RwMatrixCreate();
    axis = sKVpadAxis;
    vertices[0].x = -width / 2.0f;
    vertices[0].y = 0.0f;
    vertices[0].z = -depth / 2.0f;
    vertices[1].x = width / 2.0f;
    vertices[1].y = 0.0f;
    vertices[1].z = -depth / 2.0f;
    vertices[2].x = -width / 2.0f;
    vertices[2].y = 0.0f;
    vertices[2].z = depth / 2.0f;
    vertices[3].x = width / 2.0f;
    vertices[3].y = 0.0f;
    vertices[3].z = depth / 2.0f;

    matrix->at.z = 1.0f;
    matrix->up.y = 1.0f;
    matrix->right.x = 1.0f;
    matrix->up.x = 0.0f;
    matrix->right.z = 0.0f;
    matrix->right.y = 0.0f;
    matrix->at.y = 0.0f;
    matrix->at.x = 0.0f;
    matrix->up.z = 0.0f;
    matrix->pos.z = 0.0f;
    matrix->pos.y = 0.0f;
    matrix->pos.x = 0.0f;
    matrix->flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;

    RwMatrixRotate(matrix, (&axis), angle, 2);
    RwV3dTransformPoints(vertices, vertices, 4, matrix);
    RwMatrixDestroy(matrix);
    for (i = 0; i < 4; i++)
    {
        vertices[i].x += translation->x;
        vertices[i].y += translation->y;
        vertices[i].z += translation->z;
    }
}

// FUN_001E6CB0. Request the field-specific resource archive.
HCdvd* K_VPad_RequestHbn(u16 majorId, u16 minorId)
{
    char path[128];
    HCdvd* result;

    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        sprintf(path, "field/data/f%03d_%03d.HBN", majorId, minorId);
        if (H_Cdvd_FileExists(path) == 0)
        {
            result = NULL;
        }
        else
        {
            result = H_Cdvd_Request(path, HCDVD_FILENORMAL);
        }
    }
    else
    {
        result = (HCdvd*)1;
    }
    return result;
}

// Load a field runtime archive from disc or the cache.
// FUN_001E6D50
u32 K_VPad_ReadHbn(HCdvd* request, HbnHeader** outFile, u16 majorId, u16 minorId)
{
    char path[76];
    void* cached;
    u32 size;

    if (request == NULL)
    {
        return 1;
    }
    if (K_Fldrc_GetFldPacCdvd() == 0)
    {
        if (H_Cdvd_IsFileLoaded(request) != 0)
        {
            s32 fileSize = request->fileSize;
            *outFile = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            memcpy(*outFile, request->fileMemory, request->fileSize);
            H_Cdvd_Destroy(request);
            return 1;
        }
    }
    else
    {
        sprintf(path, "field/pack/f%03d_%03d.HBN", majorId, minorId);
        cached = H_Cdvd_CacheFindFile(path, &size);
        if (cached != NULL)
        {
            s32 fileSize = size;
            *outFile = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            memcpy(*outFile, cached, size);
        }
        return 1;
    }
    return 0;
}

/* Spawn the field's HBN lights and point effects: the table at the start of the file lists them by kind, version 0x10001..0x10003 add kinds. */
#pragma push
#pragma opt_lifetimes on /* measured: K_VPad_CreateHbnResources nd 89 -> 21, then 0 with the loop-increment order and the resource local */
// FUN_001E6EA0
void K_VPad_CreateHbnResources(HbnHeader* header)
{
    u32 lightIndex;
    HbnLight* lightCursor;
    HbnPoint* pointCursor;
    u32 pointIndex;
    u32 extraIndex;
    ResrcFldHit* resource;

    if (header != NULL)
    {
        if (header->version == 0x10000)
        {
            lightCursor = (HbnLight*)&header->pointExtendedCount;
        }
        else if (header->version == 0x10001)
        {
            lightCursor = (HbnLight*)&header->lightExtendedCount;
        }
        else if (header->version == 0x10002)
        {
            lightCursor = (HbnLight*)&header->pointLateCount;
        }
        else
        {
            lightCursor = (HbnLight*)(header + 1);
        }
        for (lightIndex = 0; lightIndex < header->lightCount;)
        {
            if (K_Scene_IsRandomDungeonFloor() == 0)
            {
                MT_Scene_CreateResFldHit(lightCursor->id & 0x3ff, &lightCursor->position, lightCursor->first, lightCursor->second, lightCursor->third,
                              lightCursor->color);
            }
            lightIndex++;
            lightCursor++;
        }
        pointCursor = (HbnPoint*)lightCursor;
        for (pointIndex = 0; pointIndex < header->pointCount;)
        {
            MT_Scene_CreateResType14(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
            pointIndex++;
            pointCursor++;
        }
        if (K_Scene_IsRandomDungeonFloor() == 0)
        {
            for (pointIndex = 0; pointIndex < header->pointAltCount;)
            {
                MT_Scene_CreateResType15(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                pointIndex++;
                pointCursor++;
            }
            for (extraIndex = 0; extraIndex < header->pointExtraCount;)
            {
                MT_Scene_CreateResType16(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                extraIndex++;
                pointCursor++;
            }
            if (header->version > 0x10000)
            {
                for (extraIndex = 0; extraIndex < header->pointExtendedCount;)
                {
                    MT_Scene_CreateResType17(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                    extraIndex++;
                    pointCursor++;
                }
            }
            if (header->version > 0x10001)
            {
                lightCursor = (HbnLight*)pointCursor;
                for (lightIndex = 0; lightIndex < header->lightExtendedCount;)
                {
                    MT_Scene_CreateResType21(lightCursor->id & 0x3ff, &lightCursor->position, lightCursor->first, lightCursor->second, lightCursor->third,
                                  lightCursor->color);
                    resource = (ResrcFldHit*)MT_Scene_GetRes((lightCursor->id & 0x3ff) | 0x5400);
                    resource->materialId = lightCursor->parameter;
                    lightIndex++;
                    lightCursor++;
                }
            }
            if (header->version > 0x10002)
            {
                pointCursor = (HbnPoint*)lightCursor;
                for (lightIndex = 0; lightIndex < header->pointLateCount;)
                {
                    MT_Scene_CreateResType18(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                    lightIndex++;
                    pointCursor++;
                }
                for (lightIndex = 0; lightIndex < header->pointFinalCount;)
                {
                    MT_Scene_CreateResType19(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                    lightIndex++;
                    pointCursor++;
                }
            }
        }
        if (header->version < 0x10003)
        {
            K_SceneDraw_ShowDebugText(0, 0, 0x184, "CAUTION!! READ OLD VER HIT DATA");
        }
    }
}
#pragma pop

// FUN_001E7200. Request the field event archive.
void* K_VPad_RequestFieldScript(u16 majorId)
{
    char path[128];
    void* result;

    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        sprintf(path, "field/script/f%03d.bf", majorId);
        if (H_Cdvd_FileExists(path) == 0)
        {
            result = NULL;
        }
        else
        {
            result = H_Cdvd_Request(path, HCDVD_FILENORMAL);
        }
    }
    else
    {
        result = (void*)1;
    }
    return result;
}

// Load the current field archive into the global field buffer.
// FUN_001E7290
s32 K_VPad_InstallFieldScript(HCdvd* request, u16 majorId)
{
    char path[76];
    u32 size;
    void* source;

    if (request == NULL)
    {
        return 1;
    }

    if (K_Fldrc_GetFldPacCdvd() == 0)
    {
        if (H_Cdvd_IsFileLoaded(request) != 0)
        {
            u32 fileSize = request->fileSize;
            K_Field_Get()->fieldBuffer = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            K_Field_Get()->fieldBufferSize = request->fileSize;
            memcpy(K_Field_Get()->fieldBuffer, request->fileMemory, request->fileSize);
            H_Cdvd_Destroy(request);
            return 1;
        }
    }
    else
    {
        sprintf(path, "field/pack/f%03d.bf", majorId);
        source = H_Cdvd_CacheFindFile(path, &size);
        if (source != NULL)
        {
            u32 fileSize = size;
            K_Field_Get()->fieldBuffer = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            K_Field_Get()->fieldBufferSize = size;
            memcpy(K_Field_Get()->fieldBuffer, source, size);
        }
        return 1;
    }
    return 0;
}

// FUN_001E7410. Release the field-global loaded buffer.
void K_VPad_ReleaseFieldBuffer(void)
{
    if (K_Field_Get()->fieldBuffer != NULL)
    {
        RwFree(K_Field_Get()->fieldBuffer);
        K_Field_Get()->fieldBuffer = NULL;
    }
}

// FUN_001E7470
HCdvd* K_VPad_RequestMap(u16 majorId, u16 minorId)
{
    char path[128];

    sprintf(path, "field/map/f%03d_%03d.MAP", majorId, minorId);
    if (H_Cdvd_FileExists(path) == 0)
    {
        return NULL;
    }
    return H_Cdvd_Request(path, HCDVD_FILENORMAL);
}

// FUN_001E74E0
s32 K_VPad_IsRequestLoaded(void* request)
{
    if (request == NULL)
    {
        return 1;
    }
    return H_Cdvd_IsFileLoaded(request) != 0;
}

// FUN_001E7520. Release a loaded field resource.
void K_VPad_DestroyRequest(void* request)
{
    H_Cdvd_Destroy(request);
}

// FUN_001E7540. Load a formatted field resource and register it.
void* K_VPad_DumpImageToHost(void* file, const char* name, void* callback)
{
    char path[64];
    void* result;

    sprintf(path, "hst:image%d_%d_%d.bmp", sImageDumpIndex, name, callback);
    gHCdvdArchiveFsReady = 0;
    result = func_004bad50(file, path);
    printf(&sHexFormatString, result);
    return file;
}

/* Capture frame callback: prints "%d %d", copies six blocks of the saved camera state back into the main camera and runs one frame of the task
 * system (kwlnTaskMain), returning the backup pointer; handed to the screenshot capture routine by K_VPad_CaptureScreenshotToHost. */
// Provisional name: role as the capture's frame callback: the vendor-side caller func_004bf540 is unnamed
// FUN_001E75B0. Restore the main camera from a saved runtime snapshot.
void* K_VPad_RenderCaptureFrame(void* cameraBackup)
{
    typedef struct RuntimeBlock8
    {
        u32 words[2];
    } RuntimeBlock8;
    typedef struct RuntimeBlock18
    {
        u32 words[6];
    } RuntimeBlock18;
    typedef struct RuntimeBlock40
    {
        u32 words[16];
    } RuntimeBlock40;
    typedef struct RuntimeBlock60
    {
        u32 words[24];
    } RuntimeBlock60;
    typedef struct RuntimeBlock78
    {
        u32 words[30];
    } RuntimeBlock78;
    typedef struct RuntimeCameraState
    {
        u8 pad_0000[0x20];
        RuntimeBlock40 block20;
        u8 pad_0060[8];
        RuntimeBlock8 block68;
        u8 pad_0070[8];
        RuntimeBlock8 block78;
        u8 pad_0080[0x14];
        RuntimeBlock78 block94;
        RuntimeBlock18 block10c;
        RuntimeBlock60 block124;
    } RuntimeCameraState;

    RuntimeCameraState* source;
    RuntimeCameraState* camera;

    source = cameraBackup;
    printf(&sIntPairFormatString);
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block20 = source->block20;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block68 = source->block68;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block78 = source->block78;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block94 = source->block94;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block10c = source->block10c;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block124 = source->block124;
    func_00195770(0);
    kwlnTaskMain();
    func_00195770(1);
    return cameraBackup;
}

/* Debug screenshot: snapshots the main camera, calls the capture routine func_004bf540 for a 1280 x 896 image in 640 x 448 tiles with the frame
 * callback K_VPad_RenderCaptureFrame and the image writer K_VPad_DumpImageToHost ("hst:image%d_%d_%d.bmp" on the development host), restores the
 * camera blocks and increments the dump index. */
// FUN_001E7720. Reconfigure the main camera while preserving runtime state.
void K_VPad_CaptureScreenshotToHost(void)
{
    typedef struct RuntimeBlock8
    {
        u32 words[2];
    } RuntimeBlock8;
    typedef struct RuntimeBlock18
    {
        u32 words[6];
    } RuntimeBlock18;
    typedef struct RuntimeBlock40
    {
        u32 words[16];
    } RuntimeBlock40;
    typedef struct RuntimeBlock60
    {
        u32 words[24];
    } RuntimeBlock60;
    typedef struct RuntimeBlock78
    {
        u32 words[30];
    } RuntimeBlock78;
    typedef struct RuntimeCameraState
    {
        u8 pad_0000[0x20];
        RuntimeBlock40 block20;
        u8 pad_0060[8];
        RuntimeBlock8 block68;
        u8 pad_0070[8];
        RuntimeBlock8 block78;
        u8 pad_0080[0x14];
        RuntimeBlock78 block94;
        RuntimeBlock18 block10c;
        RuntimeBlock60 block124;
        u8 pad_0184[0x0c];
    } RuntimeCameraState;
    typedef unsigned int RuntimeU128 __attribute__((mode(TI)));
    typedef union RuntimeCameraSnapshot
    {
        RuntimeCameraState state;
        RuntimeU128 aligned[25];
    } RuntimeCameraSnapshot;

    RuntimeCameraSnapshot snapshot;
    RuntimeCameraState* camera;

    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    snapshot = *(RuntimeCameraSnapshot*)camera;
    func_004bf540(
        kwlnGetMainCamera(), 0x500, 0x380, 0x280, 0x1c0,
        K_VPad_RenderCaptureFrame, K_VPad_DumpImageToHost, 0);
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block20 = snapshot.state.block20;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block68 = snapshot.state.block68;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block78 = snapshot.state.block78;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block94 = snapshot.state.block94;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block10c = snapshot.state.block10c;
    camera = (RuntimeCameraState*)kwlnGetMainCamera();
    camera->block124 = snapshot.state.block124;
    sImageDumpIndex++;
}

/* Creates the screen-space quad set (and its render manager) a ksk window / list box draws its borders, fill and
 * cursor bar with. */
// Provisional name: 'ScreenQuads': purpose (ksk window borders, fill and cursor bar) is the callers' reading
// FUN_001E78C0. Build the field quad geometry and attach its render manager.
void* K_SceneDraw_CreateScreenQuads(s32 quadCount, u32 flags)
{
    RpGeometry* geometry;
    RpTriangle* triangle;
    const u16* indices;
    RpMorphTarget* vertexData;
    void* manager;
    RwSphere bounds;
    s32 base;
    s32 i;
    s32 j;

    geometry = func_00493710(quadCount * 4, quadCount * 2, flags);
    triangle = geometry->triangles;
    base = 0;
    for (i = 0; i < quadCount; i++)
    {
        for (j = 0; j < 6; j += 3)
        {
            indices = &sQuadTriangleIndices[j];
            func_00493210(
                geometry,
                triangle,
                base + indices[0],
                base + indices[1],
                base + indices[2]);
            triangle++;
        }
        base += 4;
    }

    vertexData = geometry->morphTarget;
    bounds.center.x = 0.0f;
    bounds.center.y = 0.0f;
    bounds.center.z =
        (((RwCamera*)kwlnGetMainCamera())->nearPlane +
         ((RwCamera*)kwlnGetMainCamera())->farPlane) /
        2.0f;
    bounds.radius = 0.0f;
    vertexData->boundingSphere = bounds;

    manager = func_00491880();
    func_004919b0(manager, geometry, 0);
    func_00493b60(geometry);
    func_00492d10(manager, ((RwCamera*)kwlnGetMainCamera())->object.object.parent);
    return manager;
}

// Provisional name: 'DestroyScreenQuads' pairs with CreateScreenQuads (purpose unproven)
// FUN_001E7A60. Detach and destroy a field render manager.
void K_SceneDraw_DestroyScreenQuads(void* renderData)
{
    func_00492d10(renderData, NULL);
    func_00491a80(renderData);
}

#pragma push
#pragma opt_propagation off
// Provisional name: 'SetScreenQuadMaterial': which triangle halves the 0x10-byte entry holds
// FUN_001E7AA0. Submit both halves of a field render sample.
void K_SceneDraw_SetScreenQuadMaterial(RuntimeWork* work, s32 quadIndex, KWindowColorData* data)
{
    // measured: opt_propagation off nd 9 -> 0.

    u8* entry;
    u8* secondEntry;

    entry = work->currentObject->entries + quadIndex * 0x10;
    secondEntry = entry + 8;
    func_00493230(work->currentObject, entry);
    func_00493230(work->currentObject, secondEntry, data);
}
#pragma pop

/* measured: K_SceneDraw_ProjectScreenQuad nd 120 -> 0 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
/* Converts the four pixel-space corners of a quad to camera-space coordinates at a given depth. */
// Provisional name: 'ProjectScreenQuad': pixel-space corners to camera-space points at depth `scale`; purpose unproven
// FUN_001E7B10
void K_SceneDraw_ProjectScreenQuad(RwV3d* vertices, f32 depth)
{
    u32 i;
    RwCamera* camera;
    RwV2d* viewWindow;
    s32 mode;
    RwVideoMode dimensions;
    f32 scaledWidth;
    f32 scaledHeight;
    f32 half;

    camera = (RwCamera*)kwlnGetMainCamera();
    viewWindow = &camera->viewWindow;
    kwlnGetMainCamera();
    scaledWidth = viewWindow->x * depth * 2.0f;
    scaledHeight = viewWindow->y * depth * 2.0f;
    mode = func_004ca5b0();
    func_004ca560(&dimensions, mode);

    half = 0.5f;
    for (i = 0; i < 4; i++)
    {
        vertices[i].x = scaledWidth * (-vertices[i].x / (f32)dimensions.width + half);
        vertices[i].y = scaledHeight * (-vertices[i].y / (f32)dimensions.height + half);
        vertices[i].z = depth;
    }
}
#pragma pop
#pragma opt_loop_invariants reset
// Provisional name: 'DepthToViewZ': the exact formula (z = -65535 * near * far / (...)) and the role
// FUN_001E7C20. Convert a depth-buffer value through the camera projection.
f32 K_SceneDraw_DepthToViewZ(u32 depth)
{
    f32 firstPlane;
    f32 secondPlane;
    f32 negativeMaximum;
    f32 value;
    s32 maximum;

    firstPlane = ((RwCamera*)kwlnGetMainCamera())->nearPlane;
    secondPlane = ((RwCamera*)kwlnGetMainCamera())->farPlane;
    maximum = 0xffff;
    negativeMaximum = -(f32)maximum;
    value = (f32)depth;
    return (negativeMaximum * firstPlane * secondPlane) /
           (negativeMaximum * secondPlane -
            (value - 65535.0f) * (secondPlane - firstPlane));
}

// FUN_001ED080. Initialize the field interpolation target.
void effAfterStartFade(f32 value, RuntimeWork* work)
{
    RuntimeInterpolation* interp = (RuntimeInterpolation*)work;

    interp->phase = 0;
    interp->from = interp->time;
    interp->to = value;
    interp->flags |= AFTER_INTERP_REQUESTED;
}

// FUN_001ED0B0. Reset field interpolation state.
void effAfterResetTrail(RuntimeWork* work)
{
    RuntimeInterpolation* interp = (RuntimeInterpolation*)work;

    interp->flags = 0;
    interp->time = 0.0f;
    interp->count = 0;
    interp->writeIndex = 0;
}

// Accumulate field interpolation time.
// FUN_001ED0D0
void effAfterAdvanceTime(RuntimeInterpolation* work, const f32* delta)
{
    work->time += *delta;
}

// Interpolate one path color pair with the active fade.
// FUN_001ED0F0
void effAfterGetBlendedColor(const RuntimeWork* work, s32 channel, f32 amount, RwRGBA* output)
{
    const RuntimeInterpolation* interp = (const RuntimeInterpolation*)work;
    const u8* colors[2] = {0};
    f32 inverseAmount;
    f32 duration;
    f32 fade;

    colors[0] = interp->config->material->pairs[channel].color[0];
    colors[1] = interp->config->material->pairs[channel].color[1];
    inverseAmount = 1.0f - amount;

    if ((interp->flags & AFTER_INTERP_REQUESTED) != 0)
    {
        duration = interp->to;
        if (duration > 0.0f)
        {
            fade = 1.0f - (interp->time - interp->from) / duration;
            if (fade < 0.0f)
            {
                fade = 0.0f;
            }
        }
        else if (duration == 0.0f)
        {
            if (interp->time >= interp->from)
            {
                fade = 0.0f;
            }
            else
            {
                fade = 1.0f;
            }
        }

        output->r = (u8)(fade * (amount * colors[1][0] + inverseAmount * colors[0][0]));
        output->g = (u8)(fade * (amount * colors[1][1] + inverseAmount * colors[0][1]));
        output->b = (u8)(fade * (amount * colors[1][2] + inverseAmount * colors[0][2]));
        output->a = (u8)(fade * (amount * colors[1][3] + inverseAmount * colors[0][3]));
    }
    else
    {
        output->r = (u8)(amount * colors[1][0] + inverseAmount * colors[0][0]);
        output->g = (u8)(amount * colors[1][1] + inverseAmount * colors[0][1]);
        output->b = (u8)(amount * colors[1][2] + inverseAmount * colors[0][2]);
        output->a = (u8)(amount * colors[1][3] + inverseAmount * colors[0][3]);
    }
}

typedef struct RuntimePathParams
{
    u8 pad_0000[8];
    u32 firstCount;  // 0x08
    u32 secondCount; // 0x0c
    u32 value;       // 0x10
} RuntimePathParams;
// Field path object (see effAfterInitTrail); only the part effAfterClearGeometry reads
typedef struct RuntimePathHeader
{
    const RuntimePathParams* params; // 0x00
    u8 pad_0004[0x44];
    s16 type;                        // 0x48
} RuntimePathHeader;
/* Blanks the vertex colours and positions of a trail's geometry when it is created. */
// FUN_001ED8A0. Clear generated colors, vertices, and render bounds.
void effAfterClearGeometry(void* work, RpGeometry* render)
{
    RuntimePathHeader* path;
    RwV3d* vertices;
    s32 colorIndex;
    RwRGBA* colors;
    RwSphere bounds;
    s32 count;
    s32 i;
    s16 type;

    path = (RuntimePathHeader*)work;
    type = path->type;
    switch (type)
    {
        case 0:
            count = path->params->secondCount * 2 + 1;
            break;
        case 1:
            count = path->params->secondCount * 3 + 6;
            break;
        case 2:
            count = path->params->secondCount * 3 + 6;
            break;
    }

    colors = render->preLitLum;
    for (colorIndex = 0; colorIndex < count; colorIndex++, colors++)
    {
        colors->r = 0;
        colors->g = 0;
        colors->b = 0;
        colors->a = 0;
    }

    vertices = render->morphTarget->verts;
    for (i = 0; i < count; i++, vertices++)
    {
        vertices->x = 0.0f;
        vertices->y = 0.0f;
        vertices->z = 0.0f;
    }

    bounds.center.x = 0.0f;
    bounds.center.y = 0.0f;
    bounds.center.z = 0.0f;
    bounds.radius = 1000000000;
    render->morphTarget->boundingSphere = bounds;
}

// FUN_001ED9E0. Check whether the field resource contains any entries.
s32 AfPackHasEntries(void* workData)
{
    RuntimeWork* work;

    work = (RuntimeWork*)workData;
    return *(u16*)work->requestFlags != 0;
}

// FUN_001EDA00. Build and register a field render object.
void* AfPackCreate(void* resource, void* owner)
{
    RuntimeWork* initial;
    RuntimeWork* object;

    if (datGetFlag(0x1400) != 0)
    {
        return NULL;
    }
    initial = AfPackBindResource(resource);
    initial->owner = owner;
    object = AfPackCreateInstance(initial);
    AfPackListAppend(object);
    AfPackStartSections(object);
    return object;
}

#pragma push
#pragma opt_loop_invariants on /* measured: AfPackRefreshEndpoints nd 8 -> 0 (the scaled entry index is formed once per iteration) */
// FUN_001EDA90
void AfPackRefreshEndpoints(RuntimeWork* work)
{
    s32 i;
    RwMatrix* firstMatrix;
    RwMatrix* secondMatrix;

    if (AfPackIsActive((RuntimeListNode*)work) == 0)
    {
        return;
    }

    firstMatrix = RwMatrixCreate();
    secondMatrix = RwMatrixCreate();
    i = 0;
    while (i < ((RuntimeSelectionList*)work->requestFlags)->count)
    {
        mdlGetHelperMatrix(((RuntimeSelectionList*)work->requestFlags)->owner,
                     ((RuntimeSelectionList*)work->requestFlags)->entries[i].first, firstMatrix);
        mdlGetHelperMatrix(((RuntimeSelectionList*)work->requestFlags)->owner,
                     ((RuntimeSelectionList*)work->requestFlags)->entries[i].second, secondMatrix);
        ((RuntimeSelectedPair*)work->selection)[i].first =
            firstMatrix->pos;
        ((RuntimeSelectedPair*)work->selection)[i].second =
            secondMatrix->pos;
        i++;
    }

    work->flags |= AFTER_NODE_REQUEST_UPDATE;
    RwMatrixDestroy(firstMatrix);
    RwMatrixDestroy(secondMatrix);
}
#pragma pop

extern void effAfterRebuildTrailMesh(void* work, RpGeometry** geometry);

/* Per-frame update of an after-effect pack: runs its commands and refreshes the trail meshes. */
// FUN_001EDBE0. Advance a field runtime node: run each entry's commands, push its world-space sample and refresh the trail mesh.
void AfPackUpdate(RuntimeListNode* pack)
{
    RpGeometry* geometry;
    RuntimeSelectedPair world;
    u32 unused;
    f32 delta;
    s32 i;
    s32 hasField;
    RwMatrix* matrix;
    RuntimeSelectedPair* pair;
    RuntimeNodeSlot* slot;
    RwRGBA color;
    Model* owner;

    hasField = 0;
    if (pack->work->owner->animSlots[0].anim.speed != 0.0f)
    {
        hasField = 1;
    }
    for (i = 0; i < pack->work->count; i++)
    {
        if (hasField != 0)
        {
            effAfterRunCommands(&pack->entries[i], &unused);
            if ((~pack->flags & 8) != 0)
            {
                if ((pack->entries[i].flags & AFTER_COMMAND_PUSH_TRAIL) != 0)
                {
                    if ((pack->entries[i].flags & AFTER_COMMAND_DIRECT_ENDPOINTS) != 0)
                    {
                        pair = &pack->pairs[i];
                        effAfterQueuePush(&pack->vertices[i], &pair->first, &pair->second);
                    }
                    else
                    {
                        matrix = RwMatrixCreate();
                        owner = pack->work->owner;
                        if ((~owner->flags & 0x8000) != 0)
                        {
                            RwMatrixInvert(matrix, mdlGetMatrix(owner));
                        }
                        else
                        {
                            RwMatrixInvert(matrix, &owner->attachMat);
                        }
                        RwV3dTransformPoint(&world.first, &pack->pairs[i].first, matrix);
                        RwV3dTransformPoint(&world.second, &pack->pairs[i].second, matrix);
                        effAfterQueuePush(&pack->vertices[i], &world.first, &world.second);
                        RwMatrixDestroy(matrix);
                    }
                }
            }
        }
        if (hasField != 0)
        {
            delta = gFrameDuration;
        }
        else
        {
            delta = 0.0f;
        }
        if ((pack->flags & AFTER_NODE_OVERRIDE_COLOR) != 0)
        {
            color = pack->color;
            if (color.a == 0xFF)
            {
                color.a = 0xFE;
            }
            slot = &pack->renderObjects[i];
            slot->material->color = color;
        }
        effAfterAdvanceTime(&pack->vertices[i], &delta);
        geometry = pack->renderObjects[i].atomic->geometry;
        effAfterRebuildTrailMesh(&pack->vertices[i], &geometry);
    }
}

// FUN_001EDED0. Mark an active field runtime node for processing.
void AfPackMarkDirty(RuntimeWork* work)
{
    if (AfPackIsActive((RuntimeListNode*)work) != 0)
    {
        work->flags |= AFTER_NODE_REQUEST_DRAW;
    }
}

extern RwFrame* func_004cb930(RwFrame* frame);

/* Render every geometry entry with temporary render state. */
#pragma push
#pragma opt_loop_invariants on /* measured: AfPackDraw nd 9 -> 0 */
// FUN_001EDF10
void AfPackDraw(RuntimeListNode* pack)
{
    u32 cullMode;
    u32 srcBlend;
    u32 destBlend;
    u32 zTest;
    u32 zWrite;
    u32 fog;
    RwFrame* frame;
    s32 i;

    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &destBlend);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
    RwRenderStateSet(rwRENDERSTATECULLMODE, 1);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    for (i = 0; i < ((RuntimeSelectionList*)pack->work)->count; i++)
    {
        RpSkyRenderStateSet(2, (void*)0x48);
        RpSkyRenderStateSet(3, (void*)0x71801);
        frame = pack->renderObjects[i].atomic->object.object.parent;
        if ((pack->entries[i].flags & AFTER_COMMAND_DIRECT_ENDPOINTS) != 0)
        {
            func_004cb930(frame);
        }
        else
        {
            Model* owner;

            func_004cb930(frame);
            owner = ((RuntimeSelectionList*)pack->work)->owner;
            if ((~owner->flags & 0x8000) != 0)
            {
                RwFrameTransform(frame, mdlGetMatrix(owner), rwCOMBINEREPLACE);
            }
            else
            {
                RwFrameTransform(frame, &owner->attachMat, rwCOMBINEREPLACE);
            }
        }
        pack->renderObjects[i].atomic->renderCallBack(pack->renderObjects[i].atomic);
    }
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, fog);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, destBlend);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, srcBlend);
    RwRenderStateSet(rwRENDERSTATECULLMODE, cullMode);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, zWrite);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, zTest);
}
#pragma pop

// FUN_001EE1D0. Release an active field runtime node: it turns inactive (flag 8) and every pack of its model is unlinked and freed.
void AfPackRelease(RuntimeWork* work)
{
    RuntimeWork* linked;

    if (AfPackIsActive((RuntimeListNode*)work) != 0)
    {
        work->flags |= AFTER_NODE_RELEASED;
        linked = (RuntimeWork*)work->requestFlags;
        AfPackReleaseByOwner(linked->owner);
    }
}

// Provisional name: the module word AfPack is read from the neighbours and from the caller's argument; the empty body shows no role, so when the hook is called is left out of the name
// FUN_001EE220. Reserved field-runtime hook.
void AfPackNoop(void)
{
}

/* Ignore inactive effects. For an active effect, supply four RGBA bytes. If any channel differs, copy all four
 * bytes and set flag 0x10; otherwise leave the effect unchanged. */
// FUN_001EE230
void AfPackSetColor(RuntimeWork* work, const u8* color)
{
    typedef struct RuntimeColor
    {
        u8 red;
        u8 green;
        u8 blue;
        u8 alpha;
    } RuntimeColor;
    typedef struct RuntimeColorWork
    {
        u32 flags;
        u8 pad_0004[0x1c];
        RuntimeColor color;
    } RuntimeColorWork;
    RuntimeColorWork* colorWork;
    const RuntimeColor* requested;

    colorWork = (RuntimeColorWork*)work;
    requested = (const RuntimeColor*)color;
    if (AfPackIsActive((RuntimeListNode*)work) == 0)
    {
        return;
    }

    if (colorWork->color.red != requested->red ||
        colorWork->color.green != requested->green ||
        colorWork->color.blue != requested->blue ||
        colorWork->color.alpha != requested->alpha)
    {
        colorWork->color = *requested;
        colorWork->flags |= 0x10;
    }
}










/* Retail request completion and all thirteen top-level runtime states are
 * reconstructed, including the nested result and persona resource flows. */
