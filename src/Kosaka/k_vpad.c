typedef struct RuntimeWork RuntimeWork;
typedef struct RuntimeSampleObject RuntimeSampleObject;
typedef struct RuntimeListNode RuntimeListNode;
typedef struct RuntimeFieldEditorWork RuntimeFieldEditorWork;
typedef struct RuntimeControllerWork RuntimeControllerWork;
typedef struct RuntimeResetWork RuntimeResetWork;
typedef struct RuntimePathWork RuntimePathWork;
typedef struct RuntimeDistanceWork RuntimeDistanceWork;
typedef struct RuntimeCommandWork RuntimeCommandWork;
#include "rw/rwplcore.h"
#include "rw/rpworldTypes.h"
#include "Kosaka/k_vpad.h"
#include "include_asm.h"
#include "Kosaka/Field/k_fldFrame.h"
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

typedef struct RuntimeWork RuntimeWork;
typedef struct RuntimeListNode RuntimeListNode;
struct RuntimeSampleObject
{
    u8 reserved[0x2c];
    u8* entries;
};

struct RuntimeWork
{
    u32 flags;
    void* requestFlags;
    u32 completedFlags;
    u32 state;
    void* phase;
    void* selection;
    RuntimeSampleObject* currentObject;
    u32 count;
    void* owner;
    void* resource;
    void* renderData;
    void* childTask;
    RuntimeListNode* previous;
    RuntimeListNode* next;
    RwV3d* positions;
    RwV3d* normals;
    u32 slots[1024];
};
// View of the field interpolation objects (func_001ed080 and friends)
typedef struct RuntimeInterpolation
{
    RuntimeRibbonConfig* config;   // 0x00
    u32 flags;          // 0x04. Bit 0: interpolation requested, bit 1: colours built
    s32 count;          // 0x08. Samples queued
    s32 writeIndex;     // 0x0c
    RwV3d* vectors[2];  // 0x10. Sampled positions and normals
    RwV3d* offsets[2][2]; // 0x18. Per vector set, the two offset rings
    u8 unk_28[0x10];
    u32 phase;          // 0x38
    f32 time;           // 0x3c
    f32 from;           // 0x40
    f32 to;             // 0x44
    s16 mode;           // 0x48. Ribbon layout
    u8 unk_4a[2];
} RuntimeInterpolation;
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
    u8 reserved22[2];
    f32 scale;
    void* model;
    void* controller;
};
typedef struct RuntimeResetWork
{
    u32 flags;
    u32 value;
    u32 completedFlags;
    u32 reserved;
    void* work;
} RuntimeResetWork;
typedef struct RuntimePathWork
{
    u32 flags;
    RwV3d* firstVectors;
    RwV3d* secondVectors;
    RwV3d* thirdVectors;
    RwMatrix* matrix;
    u32 rowCount;
    u32 columnCount;
    u32 reserved;
    u8 color[4];
} RuntimePathWork;
/* One entry of the pair table: two frame keys of the owner model. */
typedef struct RuntimeSelectionEntry
{
    u32 first;
    u32 second;
} RuntimeSelectionEntry;

/* Selection list: a 16-bit count at 0x04, a pair table at 0x18 and the
 * owner model the frame matrices are read from at 0x20. */
typedef struct RuntimeSelectionList
{
    u32 reserved00;
    s16 count;            /* 0x04 */
    u8 pad06[0x12];
    RuntimeSelectionEntry* entries; /* 0x18 */
    u8 pad1c[0x04];
    Model* owner;         /* 0x20 */
} RuntimeSelectionList;

/* Two cached translation vectors per selection entry. */
typedef struct RuntimeSelectedPair
{
    RwV3d first;
    RwV3d second;
} RuntimeSelectedPair;
// Material of a render-object slot: flags and the vertex colour the node applies
typedef struct RuntimeNodeMaterial
{
    u32 flags;     // 0x00
    RwRGBA color;  // 0x04
} RuntimeNodeMaterial;
// One padded slot of the node's render-object array
typedef struct RuntimeNodeSlot
{
    RpAtomic* atomic;              // 0x00. The render object: its frame is the parent
    RuntimeNodeMaterial* material; // 0x04
} RuntimeNodeSlot;
// Field runtime render node: per-entry samples, commands, render objects and world-space vectors
struct RuntimeListNode
{
    u32 flags;                       // 0x00. 0x02/0x08/0x10 select the push mode and the colour override
    RuntimeSelectionList* work;      // 0x04
    RuntimeInterpolation* vertices;  // 0x08. Per-entry sample queues, 0x4c bytes each
    RuntimeNodeSlot* renderObjects;  // 0x0c
    RuntimeCommandWork* entries;     // 0x10. Per-entry command streams, 0x20 bytes each
    RuntimeSelectedPair* pairs;      // 0x14. A position and a normal per entry
    RuntimeListNode* previous;       // 0x18
    RuntimeListNode* next;           // 0x1c
    RwRGBA color;                    // 0x20
};


typedef struct RuntimeDistanceConfig
{
    u8 reserved00[0x2c];
    f32 scale;         /* 0x2c. Distance-to-length factor */
} RuntimeDistanceConfig;

typedef struct RuntimeDistanceWork
{
    RuntimeDistanceConfig** config;
    u8 reserved04[4];
    s32 count;
    u8 reserved0c[4];
    RwV3d* firstVectors;
    RwV3d* secondVectors;
} RuntimeDistanceWork;
/* The bytecode stores the 16-bit opcode at +0x00 and the 32-bit duration
 * at +0x02. Each record is only halfword aligned (six bytes total). */
#pragma pack(push)
#pragma pack(2)
typedef struct RuntimeDurationCommand {
    u16 opcode;
    u32 duration;
} RuntimeDurationCommand;
#pragma pack(pop)
typedef char RuntimeDurationCommandSize[(sizeof(RuntimeDurationCommand) == 6) ? 1 : -1];

typedef struct RuntimeCommandWork
{
    u32 flags;
    u16* cursor;
    u8 reserved08[8];
    RuntimeWork* target;
    u32 elapsed;
    u16 delay;
    u16 reserved1a;
    u32 duration;
} RuntimeCommandWork;
typedef struct Model Model;
extern Model* mdlCreateFromPath(u16 type, u16 id, const char* path, u32 readMode);
extern Model* mdlCreateAndResolvePath(u16 type, u16 id, u32 readMode);
extern void sdkLboxAddDescriptors(void* task, const void* descriptors, u32 count);
extern s32 func_001a4510(void* task);
extern void* func_001a4010(void* task, u32 index);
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
extern char D_007CC300;
extern char D_007CC304;
extern u32 func_001a3f20(void* task, const char* name);
extern s32 func_004c3880(void* matrix);
extern RuntimeWork* func_001ee2e0(const void* data);
extern RuntimeWork* func_001eeb90();
extern void func_001eee40(RuntimeWork* work);
extern void AfPackListAppend(void* node);
static const RwV3d sKVpadAxis = { 0.0f, 1.0f, 0.0f }; // 00684400
extern void func_00492d10(void* manager, void* frame);
extern void func_00491a80(void* manager);
#include "libc.h"
extern s32 D_007CE2C0;
s32 AfPackIsActive(RuntimeListNode* node);
extern void func_00493230();
void func_001ef340(void* owner);
extern u32 func_001b0910(void);
FieldRuntimeResourceNode* func_001e2850(void);
FieldRuntimeTaskNode* func_001e2a20(void);
extern HCdvd* K_Fldrc_GetFldPacCdvd(void);
extern char D_007CC348;
extern char D_007CC350;
static u32 sImageDumpIndex; // 007ce2c4
extern u32 D_007CDF38;
extern void* func_004bad50(void* file, const char* path);
extern void func_00195770(s32 enabled);
extern void func_004bf540();
extern void* func_00493710(s32 vertexCount, s32 triangleCount, u32 flags);
extern void func_00493210(void* geometry, void* triangle, u16 a, u16 b, u16 c);
extern void* func_00491880(void);
extern void func_004919b0(void* manager, void* geometry, s32 index);
extern void func_00493b60(void* geometry);
extern void* func_004ca5b0(void);
extern void func_004ca560(void* dimensions, void* context);
static const u16 sQuadTriangleIndices[6] = // 006844e8
{
    0, 2, 1, 1, 2, 3,
};
#define FIELD_RUNTIME_ALLOCATOR RwCalloc
#define FIELD_RUNTIME_PRIMARY_ALLOCATOR RwMalloc
extern u16 func_0019c300(KwlnTask* renderTexTask);
extern f32 func_0019c490(KwlnTask* renderTexTask);
extern void* K_Support_CreateSetFreeCameraProcTask(void* task, void* camera);
extern void FUN_003b7090(u16 resourceId);
extern s32 func_001e2bd0();
typedef struct RuntimeSurfaceQueue
{
    RuntimeRibbonConfig* config; // 0x00
    u32 reserved;
    s32 count;
    s32 cursor;
    RwV3d* vectors[2];    // 0x10. Sampled positions and normals
    RwV3d* offsets[2][2]; // 0x18. Per vector set, the two offset rings
} RuntimeSurfaceQueue;

extern void effAfterRunCommands(RuntimeCommandWork* work, u32* result);
extern void func_001ebd80(RuntimeSurfaceQueue* queue, s32 param2);
extern void func_00275bc0(void);
extern void func_00276930(void);
extern void func_002770f0(void);
extern void func_00275a90(void);
extern void func_002769c0(struct KwlnTask *arg0, u16 arg1);
extern void func_00276ba0(void);
extern void func_00276d90(void);
extern void func_002753c0(void);
extern void func_00277070(void);

extern void func_001ed0f0(const RuntimeWork* work, s32 channel, f32 amount,
                          RwRGBA* output);
extern void func_004c6c20(RwV3d* destination,
                          const RwV3d* source, s32 count,
                          RwMatrix* matrix);

/* Retail addresses the controller state by absolute address. */

extern void func_001d5e30(KwlnTask* cameraTask, f32 amount);
extern KwlnTask* func_001d6270(KwlnTask* parent, s32 mode, s32 duration);
extern KwlnTask* func_001d6630(KwlnTask* parent, s32 mode, s32 heading);
extern void func_001e1300(KwlnTask* task, s32 arg);
extern s32 func_001e1590(KwlnTask* rotateTask, f32 playerHeading, f32 inputHeading, const RwMatrix* matrix);
/* The two list heads are one object: the reset clears both with one memset. */
static FieldRuntimeLists sFieldRuntimeNodes; // 007ce2b8



static f32 sVPadMoveSpeed;
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */


extern RwMatrix* func_004c2fb0(RwMatrix* matrixOut, RwMatrix* matrixIn);
extern f32 func_001b02c0(s32 padIndex, s32 stickIndex);
extern f32 KDraw_MatrixYawDeg(const RwMatrix* matrix);
void* K_VPad_UpdateTask(KwlnTask* task);
// FUN_001e05b0
/* The player's pad task on the field. State 1: the right stick or the shoulder buttons turn the field camera (with
 * circle: a 90-degree step, or a reset when neither is held), the left stick or d-pad turns the hero towards the
 * stick direction in camera space and walks or runs (13 below a deflection of 125, else up to 128 * gFldPadRunSpeedScale), and
 * standing still plays the standing animation, sets flag 0xC35 after 60 frames and plays an idle one every 300
 * more unless poisoned. State 2 waits for the event task. Three things read from retail: the camera is fetched into
 * an initialised local nothing reads (the call sits between the work pointer and the axis, 0x001e05d8);
 * func_001e1590 and K_FldFrame_CtlMoveForward take their float parameters where the callers' argument order puts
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
            if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP)
            {
                move.z = -128.0f;
            }
            else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN)
            {
                move.z = 128.0f;
            }
            move.x = (f32)gPads[HPAD_PORT_1].lstickX - 128.0f;
            if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT)
            {
                move.x = -128.0f;
            }
            else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT)
            {
                move.x = 128.0f;
            }
            look.z = (f32)gPads[HPAD_PORT_1].rstickY - 128.0f;
            look.x = (f32)gPads[HPAD_PORT_1].rstickX - 128.0f;
            if ((gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_R2 | HPAD_BTN_R1)) || !(look.x <= 48.0f))
            {
                if (K_FldCamera_GetType(K_Field_Get()->cameraCtlTask) == 0)
                {
                    if ((gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_R2 | HPAD_BTN_R1)) &&
                        (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_CIRCLE))
                    {
                        if (work->cameraTask == NULL)
                        {
                            work->cameraHeading -= 90.0f;
                            if (work->cameraHeading < 0.0f)
                            {
                                work->cameraHeading += 360.0f;
                            }
                            work->cameraTask = func_001d6630(task, 10, (s32)work->cameraHeading);
                        }
                    }
                    else
                    {
                        f32 amount = -gFldPadCameraTurnStep;

                        if (datGetFlag(0x189) == 1)
                        {
                            amount *= -1.0f;
                        }
                        func_001d5e30(K_Field_Get()->cameraCtlTask, amount);
                    }
                }
            }
            else if ((gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_L2 | HPAD_BTN_L1)) || look.x < -48.0f)
            {
                if (K_FldCamera_GetType(K_Field_Get()->cameraCtlTask) == 0)
                {
                    if ((gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_L2 | HPAD_BTN_L1)) &&
                        (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_CIRCLE))
                    {
                        if (work->cameraTask == NULL)
                        {
                            work->cameraHeading += 90.0f;
                            if (!(work->cameraHeading <= 360.0f))
                            {
                                work->cameraHeading -= 360.0f;
                            }
                            work->cameraTask = func_001d6630(task, 10, (s32)work->cameraHeading);
                        }
                    }
                    else
                    {
                        f32 amount = gFldPadCameraTurnStep;

                        if (datGetFlag(0x189) == 1)
                        {
                            amount *= -1.0f;
                        }
                        func_001d5e30(K_Field_Get()->cameraCtlTask, amount);
                    }
                }
            }
            else if (!(gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_CROSS) &&
                     (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) &&
                     K_FldCamera_GetType(K_Field_Get()->cameraCtlTask) == 0)
            {
                work->cameraTask = func_001d6270(task, 10, -1);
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
                stickYaw = func_001b02c0(0, 0);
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
                local.flags |= 0x20003;
                RwMatrixRotate(&local, &axis, cameraYaw, rwCOMBINEPRECONCAT);
                RwMatrixRotate(&local, &axis, stickYaw, rwCOMBINEPRECONCAT);
                turning = func_001e1590(work->rotateTask, playerYaw, cameraYaw + stickYaw, &local);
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
                        if (work->animId != func_001de630(1))
                        {
                            if (work->animDebounce < 2)
                            {
                                work->animDebounce++;
                            }
                            else
                            {
                                work->animState = 0;
                                work->animId = func_001de630(1);
                                work->animDebounce = 0;
                            }
                        }
                    }
                    else
                    {
                        if (work->animId != func_001ded40(1))
                        {
                            if (work->animDebounce < 2)
                            {
                                work->animDebounce++;
                            }
                            else
                            {
                                work->animState = 0;
                                work->animId = func_001ded40(1);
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
                        datSetFlag(0xC35, 0);
                        mdlAnimSet(work->mdl, 0, func_001dde00(1), 4, 1);
                    }
                    work->moveTimer++;
                    if (work->moveTimer == 60)
                    {
                        datSetFlag(0xC35, 1);
                        work->animState = 1;
                    }
                    else if (work->moveTimer > 360)
                    {
                        if (!(datGetBadStatusNoDown(1) & 0x80))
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
                        mdlAnimSet(work->mdl, 0, func_001dde00(1), 8, 1);
                        work->animState = 0;
                    }
                    if (fidget == 1)
                    {
                        mdlAnimSet(work->mdl, 0, func_001df450(1), 8, 0);
                    }
                }
            }
        }
        break;
    }
    case 2:
        if (kwlnTaskExists(work->eventTask) != 1)
        {
            func_001e1300(K_Field_Get()->playerPadTask, 0);
            K_FldEvent_001cd650(K_Field_Get()->eventTask, 0);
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
                                          10,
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
void func_001e1300(KwlnTask* task, s32 controlMode)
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
    animation = (s16)func_001dde00(1);
    mdlAnimSet(work->mdl, 0, animation, 8, 1);
}

// FUN_001e1360
void func_001e1360(KwlnTask* task, s32 controlFlags)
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
    animation = (s16)func_001dde00(1);
    mdlAnimSet(work->mdl, 0, animation, 8, 1);
}

// FUN_001e13c0
f32 func_001e13c0(void)
{
    f32 speed = sVPadMoveSpeed;
    if (speed <= 0.0f)
    {
        speed = gFldPadDefaultMoveSpeed;
    }
    return speed;
}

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
                K_FldEvent_001cd650(K_Field_Get()->eventTask, false);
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
                                          10,
                                          "rotate pc",
                                          K_VPad_UpdateRotateTask,
                                          K_VPad_DestroyRotateTask,
                                          work);

    work->collisCtlTask = collisCtlTask;
    work->mdl = mdl;

    return task;
}

// FUN_001e1590
s32 func_001e1590(KwlnTask* rotateTask, f32 playerHeading, f32 inputHeading, const RwMatrix* matrix)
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
        K_FldEvent_001cd650(K_Field_Get()->eventTask, true);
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
FieldRuntimeLists* func_001e1840(void)
{
    return &sFieldRuntimeNodes;
}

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
            func_001a3bf0(work->menuTask, 1);
            work->selection = gMtScene->unk_14;
            work->state++;
            break;

        case 1:
            work->state++;
            break;

        case 2:
            input = gPads[HPAD_PORT_1].btn[0].justPressed;
            if ((input & 0x40) != 0)
            {
                result = func_001a4510(work->menuTask);
                switch (result)
                {
                    case 0:
                        work->controllerTask = K_Support_CreateSetFreeCameraProcTask(task, kwlnGetMainCamera());
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x1ba, 0x38, 2);
                        func_001a3be0(work->noticeTask, 1);
                        func_001a3f20(work->noticeTask, "FREE CAMERA MODE");
                        func_001a3bf0(work->noticeTask, 1);
                        func_001a3bf0(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case 1:
                        break;

                    case 2:
                        work->controllerTask = K_VPad_CreateCreateNpcTask(task);
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x256, 0x38, 2);
                        func_001a3be0(work->noticeTask, 1);
                        func_001a3f20(work->noticeTask, "NPC");
                        func_001a3bf0(work->noticeTask, 1);
                        func_001a3bf0(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case 3:
                        work->controllerTask = K_VPad_CreateCreateNpcListTask(task);
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x21a, 0x38, 2);
                        func_001a3be0(work->noticeTask, 1);
                        func_001a3f20(work->noticeTask, "NPC LIST");
                        func_001a3bf0(work->noticeTask, 1);
                        func_001a3bf0(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case 4:
                        work->controllerTask = K_FldPosEdit_CreateCreatePosTask(task);
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x256, 0x38, 2);
                        func_001a3be0(work->noticeTask, 1);
                        func_001a3f20(work->noticeTask, "POS");
                        func_001a3bf0(work->noticeTask, 1);
                        func_001a3bf0(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case 5:
                        work->controllerTask = K_FldPosEdit_CreateCreateNpcListTask(task);
                        work->noticeTask = K_SceneDraw_CreateKskListBoxTask(task, 0x21a, 0x38, 2);
                        func_001a3be0(work->noticeTask, 1);
                        func_001a3f20(work->noticeTask, "POS LIST");
                        func_001a3bf0(work->noticeTask, 1);
                        func_001a3bf0(work->menuTask, 0);
                        work->state = 3;
                        break;

                    case 6:
                        break;

                    case 7:
                        work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x12c, 0xdc, 2);
                        func_001a3f20(work->choiceTask, &D_007CC300);
                        func_001a3f20(work->choiceTask, &D_007CC304);
                        func_001a3bf0(work->choiceTask, 1);
                        func_001a3bf0(work->menuTask, 0);
                        work->state = 4;
                        break;

                    case 8:
                        work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x40, 0x40, 2);
                        sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                                     gMtScene->fldMinorId, work->selection);
                        func_001a3f20(work->choiceTask, path);
                        func_001a3bf0(work->choiceTask, 1);
                        func_001a3bf0(work->menuTask, 0);
                        work->state = 6;
                        break;

                    case 9:
                        break;

                    case 10:
                        work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x12c, 0xdc, 2);
                        func_001a3f20(work->choiceTask, &D_007CC300);
                        func_001a3f20(work->choiceTask, &D_007CC304);
                        func_001a3bf0(work->choiceTask, 1);
                        func_001a3bf0(work->menuTask, 0);
                        work->state = 5;
                        break;

                    default:
                        break;
                }
            }
            else if ((input & 0x20) != 0)
            {
                work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x12c, 0xdc, 2);
                func_001a3f20(work->choiceTask, &D_007CC300);
                func_001a3f20(work->choiceTask, &D_007CC304);
                func_001a3bf0(work->choiceTask, 1);
                func_001a3bf0(work->menuTask, 0);
                work->state = 5;
            }
            break;

        case 3:
            if (kwlnTaskExists(work->controllerTask) != 1)
            {
                func_001a3bf0(work->menuTask, 1);
                if (work->noticeTask != NULL)
                {
                    kwlnTaskDestroyWithHierarchy(work->noticeTask);
                    work->noticeTask = NULL;
                }
                work->state = 2;
            }
            break;

        case 4:
            input = gPads[HPAD_PORT_1].btn[0].justPressed;
            if ((input & 0x40) != 0)
            {
                result = func_001a4510(work->choiceTask);
                switch (result)
                {
                    case 0:
                        break;
                    case 1:
                        func_001e2930(1);
                        func_001e2b10(1);
                        memset(&sFieldRuntimeNodes, 0, sizeof(sFieldRuntimeNodes));
                        break;
                    default:
                        break;
                }
                func_001a3bf0(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            else if ((input & 0x20) != 0)
            {
                func_001a3bf0(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            break;

        case 5:
            input = gPads[HPAD_PORT_1].btn[0].justPressed;
            if ((input & 0x40) != 0)
            {
                result = func_001a4510(work->choiceTask);
                switch (result)
                {
                    case 0:
                        func_001a3bf0(work->menuTask, 1);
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
            else if ((input & 0x20) != 0)
            {
                func_001a3bf0(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            break;

        case 6:
            input = gPads[HPAD_PORT_1].btn[0].justReleased;
            if ((input & 0x9000) != 0)
            {
                work->selection++;
                if (work->selection > 0xff)
                {
                    work->selection = 0;
                }
                sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                             gMtScene->fldMinorId, work->selection);
                strcpy(func_001a4010(work->choiceTask, 0), path);
            }
            else if ((input & 0x6000) != 0)
            {
                work->selection--;
                if (work->selection < 0)
                {
                    work->selection = 0xff;
                }
                sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                             gMtScene->fldMinorId, work->selection);
                strcpy(func_001a4010(work->choiceTask, 0), path);
            }
            else if ((input & 0x0a) != 0)
            {
                work->selection += 10;
                if (work->selection > 0xff)
                {
                    work->selection = 0;
                }
                sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                             gMtScene->fldMinorId, work->selection);
                strcpy(func_001a4010(work->choiceTask, 0), path);
            }
            else if ((input & 0x05) != 0)
            {
                work->selection -= 10;
                if (work->selection < 0)
                {
                    work->selection = 0xff;
                }
                sprintf(path, "SAVEFILE = f%03d_%03d_%03d.FBN", gMtScene->fldMajorId,
                             gMtScene->fldMinorId, work->selection);
                strcpy(func_001a4010(work->choiceTask, 0), path);
            }

            input = gPads[HPAD_PORT_1].btn[0].justPressed;
            if ((input & 0x40) != 0)
            {
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->choiceTask = K_SceneDraw_CreateKskListBoxTask(task, 0x12c, 0xdc, 2);
                func_001a3f20(work->choiceTask, &D_007CC300);
                func_001a3f20(work->choiceTask, &D_007CC304);
                func_001a3bf0(work->choiceTask, 1);
                work->state = 7;
            }
            else if ((input & 0x20) != 0)
            {
                func_001a3bf0(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            break;

        case 7:
            input = gPads[HPAD_PORT_1].btn[0].justPressed;
            if ((input & 0x40) != 0)
            {
                result = func_001a4510(work->choiceTask);
                switch (result)
                {
                    case 0:
                        break;
                    case 1:
                        if (func_001e2bd0((s16)work->selection) == 1)
                        {
                            func_001a1540((s32)task, 0, 0x190, "saved..");
                        }
                        else
                        {
                            func_001a1540((s32)task, 0, 0x190, "failed..");
                        }
                        break;
                    default:
                        break;
                }
                func_001a3bf0(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            else if ((input & 0x20) != 0)
            {
                func_001a3bf0(work->menuTask, 1);
                kwlnTaskDestroyWithHierarchy(work->choiceTask);
                work->state = 2;
            }
            break;

        case 8:
            return KWLNTASK_STOP;

        default:
            break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001E2300. Tear down global field-transition state.
void K_VPad_DestroyFieldEditorTask(KwlnTask* task)
{
    func_001e2930(0);
    func_001e2b10(0);
    memset(&sFieldRuntimeNodes, 0, sizeof(sFieldRuntimeNodes));
    RwFree(task->workData);
}

// FUN_001E2370. Create the field-transition task when scene state permits.
KwlnTask* K_VPad_CreateFieldEditorTask(KwlnTask* parent)
{
    RuntimeWork* work;
    KwlnTask* task;
    if (gMtScene->resManager == 0 || gMtScene->fldMajorId == -1)
    {
        return NULL;
    }


    work = FIELD_RUNTIME_ALLOCATOR(1, 0x18, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, 10, "field editor", K_VPad_UpdateFieldEditorTask, K_VPad_DestroyFieldEditorTask, work);
    func_001e2430();
    return task;
}

/* measured: func_001e2430 edits 14 -> 6 with opt_propagation off */
#pragma push
#pragma opt_propagation off
// FUN_001E2430
void func_001e2430(void)
{
    ResrcModelNpc* npc;
    Resrc* resource;
    FieldRuntimeResourceNode* node;
    FieldRuntimeTaskNode* taskNode;
    RwMatrix* matrix;
    u32 flags;

    npc = (ResrcModelNpc*)MT_Scene_GetResListHead(3);
    resource = MT_Scene_GetResListHead(8);
    while (npc != NULL)
    {
        node = func_001e2850();
        node->resource = npc->mdl;
        node->resourceId = npc->base.resTypeId;
        node->areaId = npc->mdl->type;
        node->roomId = npc->mdl->id;
        node->angle = K_FldFrame_CtlGetSphereCollisRadius(npc->collisCtlTask);
        if (npc->base.flags & 0x80000000)
        {
            node->flags |= 1;
        }
        else
        {
            node->flags &= ~1;
        }
        node->type = npc->fieldType;
        node->value = npc->fieldValue;
        node->sourceType = npc->sourceType;
        node->matrix = *mdlGetMatrix(npc->mdl);
        node->state = func_0019c300(npc->renderTexShadowTask);
        node->scale = func_0019c490(npc->renderTexShadowTask);
        npc = (ResrcModelNpc*)npc->base.next;
    }
    while (resource != NULL)
    {
        taskNode = func_001e2a20();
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
            flags = K_Draw_GetPositionMatrix(taskNode->task)->flags | 0x20003;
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
FieldRuntimeResourceNode* func_001e2810(u32 resourceId)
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
FieldRuntimeResourceNode* func_001e2850(void)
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
void func_001e28a0(FieldRuntimeResourceNode* node, s32 releaseResource)
{
    if (releaseResource == 1)
    {
        FUN_003b7090(node->resourceId);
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

// FUN_001E2930
void func_001e2930(s32 enabled)
{
    FieldRuntimeResourceNode* node;

    node = sFieldRuntimeNodes.resources;
    while (node != NULL)
    {
        if (enabled == 1)
        {
            FUN_003b7090(node->resourceId);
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
FieldRuntimeTaskNode* func_001e29e0(u32 resourceId)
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
FieldRuntimeTaskNode* func_001e2a20(void)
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
void func_001e2a70(FieldRuntimeTaskNode* node, s32 releaseResource)
{
    if (releaseResource == 1)
    {
        FUN_003b7090(node->resourceId);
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

// FUN_001E2B10
void func_001e2b10(s32 enabled)
{
    FieldRuntimeTaskNode* node;

    node = sFieldRuntimeNodes.tasks;
    while (node != NULL)
    {
        if (enabled == 1)
        {
            FUN_003b7090(node->resourceId);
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

// FUN_001E2BD0. Serialize and release the active field-transition lists.
s32 func_001e2bd0(void)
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
    void* allocation;
    s32 firstCount;
    s32 secondCount;

    heads = func_001e1840();
    first = heads->resources;
    heads = func_001e1840();
    initialSecond = heads->tasks;
    if (D_007CE2C0 == 1)
    {
        return 0;
    }
    if (gMtScene->fldMajorId == -1)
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

    heads = func_001e1840();
    first = heads->resources;
    while (first != NULL)
    {
        memcpy(output, first, sizeof(FieldRuntimeResourceNode));
        output += sizeof(FieldRuntimeResourceNode);
        first = first->next;
    }
    heads = func_001e1840();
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
extern void* sdkLboxGetValuePtr(void* task, u32 id);
extern void func_001a4380(KwlnTask* task, s32 id);
extern void func_001a0dc0(u16 resourceId, s32 value);
extern void func_001adc20(KwlnTask* collisCtlTask, const RwV3d* position);
extern void func_0019c320(KwlnTask* renderTexTask, f32 radius);
/* Cross-unit split: the owner (src/Scene/mt_scene.c) defines the second parameter as u8, the callers here see an int.
 * K_VPad_UpdateCreateNpcTask loads the byte field and then the id (`lbu $a1,0x20($s2); daddu $a0,$s0,$zero` at 0x001e438c); with
 * the u8 prototype the converted argument is evaluated first and the two instructions swap. Only that call uses it. */
extern u16 MT_Scene_CreateResModelNpc(u16 resId, s32 shadowParam, Model* mdl);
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
    u16 areaId;              // 0x10
    u16 roomId;              // 0x12
    u16 resourceId;          // 0x14
    u8 type;                 // 0x16
    u8 flags;                // 0x17
    f32 radius;              // 0x18
    u32 value;               // 0x1c
    u8 shadow;               // 0x20
    u8 sourceType;           // 0x21
    f32 scale;               // 0x24
    Model* model;            // 0x28
    KwlnTask* collisCtlTask; // 0x2c
} FieldNpcPlaceWork;
void* K_VPad_UpdateCreateNpcTask(KwlnTask* task);
// FUN_001E3F10
/* NPC placement editor: STATIC (area / room / radius / shadow / scale entered in a list window) or VIRTUAL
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
        func_001a3f20(work->windowTask, "STATIC");
        func_001a3f20(work->windowTask, "VIRTUAL");
        func_001a3bf0(work->windowTask, 1);
        work->state++;
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            switch (func_001a4510(work->windowTask))
            {
            case 0:
                kwlnTaskDestroyWithHierarchy(work->windowTask);
                work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
                sdkLboxAddDescriptors(work->windowTask, sVpadNpcCreateDescriptors, 8);
                func_001a3bf0(work->windowTask, 1);
                work->state = 2;
                break;
            case 1:
                kwlnTaskDestroyWithHierarchy(work->windowTask);
                work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
                sdkLboxAddDescriptors(work->windowTask, sVpadPosCreateDescriptors, 2);
                func_001a3bf0(work->windowTask, 1);
                work->state = 3;
                break;
            }
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE)
        {
            work->state = 6;
        }
        break;
    case 2:
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            switch (func_001a4510(work->windowTask))
            {
            case 7:
                id = *(u16*)sdkLboxGetValuePtr(work->windowTask, 0);
                work->areaId = *(s32*)sdkLboxGetValuePtr(work->windowTask, 1);
                work->roomId = *(s32*)sdkLboxGetValuePtr(work->windowTask, 2);
                work->radius = (f32)*(s32*)sdkLboxGetValuePtr(work->windowTask, 4);
                work->shadow = *(s32*)sdkLboxGetValuePtr(work->windowTask, 5);
                work->scale = (f32)*(s32*)sdkLboxGetValuePtr(work->windowTask, 6);
                work->sourceType = 0;
                if (*(s32*)sdkLboxGetValuePtr(work->windowTask, 3) == 1)
                {
                    work->flags |= 1;
                }
                else
                {
                    work->flags &= ~1;
                }
                key = RESRC_MAKE_TYPEID(id, RESRC_TYPE_MODELNPC);
                if (func_001e2810(key) != NULL)
                {
                    func_001a1540((s32)task, 0, 0xb4, "already exist resource ID");
                }
                else
                {
                    work->model = mdlCreateAndResolvePath(work->areaId, work->roomId, 0);
                    work->state = 4;
                }
                break;
            }
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE)
        {
            work->state = 6;
        }
        break;
    case 3:
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            switch (func_001a4510(work->windowTask))
            {
            case 1:
                id = *(u16*)sdkLboxGetValuePtr(work->windowTask, 0);
                work->areaId = 4;
                work->roomId = 0xffff;
                work->radius = 30.0f;
                work->shadow = 3;
                work->scale = 60.0f;
                work->sourceType = 1;
                key = RESRC_MAKE_TYPEID(id, RESRC_TYPE_MODELNPC);
                if (func_001e2810(key) != NULL)
                {
                    func_001a1540((s32)task, 0, 0xb4, "already exist resource ID");
                }
                else
                {
                    work->model = mdlCreateFromPath(4, 0xffff, "field/editor.RMD", 0);
                    work->state = 4;
                }
                break;
            }
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE)
        {
            work->state = 6;
        }
        break;
    case 4:
        id = *(u16*)sdkLboxGetValuePtr(work->windowTask, 0);
        if (mdlStreamRead(work->model) != 0)
        {
            RwMatrix* ltm;
            RwV3d position;
            RwV3d ahead;

            work->resourceId = MT_Scene_CreateResModelNpc(id, work->shadow, work->model);
            func_001a0dc0(work->resourceId, 1);
            work->collisCtlTask = ((ResrcModelNpc*)MT_Scene_GetRes(work->resourceId))->collisCtlTask;
            K_FldFrame_CtlSetSphereCollisRadius(work->collisCtlTask, work->radius);
            K_FldFrame_CtlSetFlags(work->collisCtlTask, 0x80000000);
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            ltm = RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent);
            position = ltm->pos;
            ahead = ltm->at;
            RwV3dNormalize(&ahead, &ahead);
            RwV3dScale(&ahead, &ahead, 1000.0f);
            position.x += ahead.x;
            position.y += ahead.y;
            position.z += ahead.z;
            func_001adc20(work->collisCtlTask, &position);
            work->state++;
        }
        break;
    case 5:
    {
        RwV3d direction;
        RwV3d stick = {0};
        RwV3d axis = {0.0f, 1.0f, 0.0f};
        f32 yaw;

        yaw = KDraw_MatrixYawDeg(RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent));
        stick.z = (f32)(u32)gPads[HPAD_PORT_1].lstickY - 128.0f;
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP)
        {
            stick.z = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN)
        {
            stick.z = 128.0f;
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].lstickX - 128.0f;
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT)
        {
            stick.x = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT)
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
            local.flags |= 0x20003;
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
        if (gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_R2 | HPAD_BTN_L1))
        {
            RwV3d lowered = K_FldFrame_CtlGetPos(work->collisCtlTask);

            lowered.y -= 10.0f;
            func_001adc20(work->collisCtlTask, &lowered);
        }
        else if (gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_L2 | HPAD_BTN_R1))
        {
            RwV3d raised = K_FldFrame_CtlGetPos(work->collisCtlTask);

            raised.y += 10.0f;
            func_001adc20(work->collisCtlTask, &raised);
        }
        else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_SQUARE)
        {
            func_001ae0d0(work->collisCtlTask);
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE)
        {
            FUN_003b7090(work->resourceId);
            work->state = 0;
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            FieldRuntimeResourceNode* placed;
            ResrcModelNpc* resource;
            RwV3d rotation;

            placed = func_001e2850();
            resource = (ResrcModelNpc*)MT_Scene_GetRes(work->resourceId);
            placed->resource = work->model;
            placed->resourceId = work->resourceId;
            placed->areaId = work->areaId;
            placed->roomId = work->roomId;
            placed->angle = work->radius;
            /* One value into two records: retail loads work->type once and stores twice (0x001e49b4). */
            resource->fieldType = placed->type = work->type;
            placed->flags = work->flags;
            placed->sourceType = work->sourceType;
            if (placed->flags & 1)
            {
                resource->base.flags |= 0x80000000;
            }
            else
            {
                resource->base.flags &= ~0x80000000;
            }
            resource->fieldValue = placed->value = work->value;
            placed->matrix = *mdlGetMatrix(work->model);
            placed->state = work->shadow;
            placed->scale = work->scale;
            func_0019c320(resource->renderTexShadowTask, work->scale);
            rotation.x = KDraw_MatrixPitchDeg(&placed->matrix);
            rotation.y = KDraw_MatrixYawDeg(&placed->matrix);
            rotation.z = KDraw_MatrixRollDeg(&placed->matrix);
            MT_Scene_SetResPlacement(placed->resourceId, &placed->matrix.pos, &rotation);
            K_FldFrame_CtlClearFlags(work->collisCtlTask, 0x80000000);
            RwMatrixUpdate(mdlGetMatrix(placed->resource));
            work->state = 0;
        }
        break;
    }
    case 6:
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
        parent, 0x106f, "create Npc",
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
        node = func_001e1840()->resources;
        work->count = 0;
        work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
        while (node != NULL)
        {
            sprintf(name, "ResID=%04d Major=%d Minor=%03d", node->resourceId & 0x3ff, node->areaId, node->roomId);
            *(FieldRuntimeResourceNode**)sdkLboxGetValuePtr(work->windowTask, func_001a3f20(work->windowTask, name)) = node;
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
            func_001a3bf0(work->windowTask, 1);
            work->state++;
        }
        break;
    case 1:
    {
        FieldRuntimeResourceNode* entry;

        for (i = 0; i < work->count; i++)
        {
            entry = *(FieldRuntimeResourceNode**)sdkLboxGetValuePtr(work->windowTask, i);
            K_FldFrame_CtlClearFlags(((ResrcModelNpc*)MT_Scene_GetRes(entry->resourceId))->collisCtlTask, 0x80000000);
        }
        node = *(FieldRuntimeResourceNode**)sdkLboxGetValuePtr(work->windowTask, func_001a4510(work->windowTask));
        K_FldFrame_CtlSetFlags(((ResrcModelNpc*)MT_Scene_GetRes(node->resourceId))->collisCtlTask, 0x80000000);
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->model = node->resource;
            work->resourceId = node->resourceId;
            work->areaId = node->areaId;
            work->roomId = node->roomId;
            work->radius = node->angle;
            work->flags = node->flags;
            work->type = node->type;
            work->value = node->value;
            work->shadow = node->state;
            work->scale = node->scale;
            resource = (ResrcModelNpc*)MT_Scene_GetRes(work->resourceId);
            work->collisCtlTask = resource->collisCtlTask;
            K_FldFrame_CtlSetFlags(work->collisCtlTask, 0x80000000);
            if (work->flags & 1)
            {
                resource->base.flags |= 0x80000000;
            }
            else
            {
                resource->base.flags &= ~0x80000000;
            }
            work->windowTask = K_SceneDraw_CreateKskListBoxTask(task, 0x20, 0x20, 2);
            sdkLboxAddDescriptors(work->windowTask, sVpadNpcCreateDescriptors, 8);
            *(s32*)sdkLboxGetValuePtr(work->windowTask, 4) = (s32)work->radius;
            *(s32*)sdkLboxGetValuePtr(work->windowTask, 5) = work->shadow;
            *(s32*)sdkLboxGetValuePtr(work->windowTask, 6) = (s32)work->scale;
            if (work->flags & 1)
            {
                *(s32*)sdkLboxGetValuePtr(work->windowTask, 3) = 1;
            }
            else
            {
                *(s32*)sdkLboxGetValuePtr(work->windowTask, 3) = 0;
            }
            func_001a4380(work->windowTask, 1);
            func_001a4380(work->windowTask, 2);
            func_001a4380(work->windowTask, 0);
            func_001a4380(work->windowTask, 7);
            func_001a3f20(work->windowTask, "MOVE NPC");
            func_001a3f20(work->windowTask, "DELETE NPC");
            func_001a3bf0(work->windowTask, 1);
            work->state++;
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE)
        {
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            work->state = 6;
        }
        break;
    }
    case 2:
        work->state++;
        break;
    case 3:
        work->radius = (f32)*(s32*)sdkLboxGetValuePtr(work->windowTask, 4);
        K_FldFrame_CtlSetSphereCollisRadius(work->collisCtlTask, work->radius);
        work->shadow = *(s32*)sdkLboxGetValuePtr(work->windowTask, 5);
        work->scale = (f32)*(s32*)sdkLboxGetValuePtr(work->windowTask, 6);
        if (*(s32*)sdkLboxGetValuePtr(work->windowTask, 3) == 1)
        {
            work->flags |= 1;
        }
        else
        {
            work->flags &= ~1;
        }
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            switch (func_001a4510(work->windowTask))
            {
            case 8:
                func_001a3bf0(work->windowTask, 0);
                work->state++;
                break;
            case 9:
                work->confirmTask = K_SceneDraw_CreateKskListBoxTask(task, 300, 220, 2);
                func_001a3f20(work->confirmTask, "NO");
                func_001a3f20(work->confirmTask, "YES");
                func_001a3bf0(work->confirmTask, 1);
                func_001a3bf0(work->windowTask, 0);
                work->state = 5;
                break;
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE)
        {
            RwV3d rotation;

            node = func_001e2810(work->resourceId);
            resource = (ResrcModelNpc*)MT_Scene_GetRes(work->resourceId);
            node->matrix = *mdlGetMatrix(work->model);
            node->angle = work->radius;
            node->flags = work->flags;
            if (node->flags & 1)
            {
                resource->base.flags |= 0x80000000;
            }
            else
            {
                resource->base.flags &= ~0x80000000;
            }
            /* One value into two records, as in K_VPad_UpdateCreateNpcTask (lbu; sb; sh at 0x001e51f0). */
            resource->fieldType = node->type = work->type;
            resource->fieldValue = node->value = work->value;
            MT_Scene_SetResPlacement(node->resourceId, &node->matrix.pos, &rotation);
            node->state = work->shadow;
            node->scale = work->scale;
            func_0019c320(resource->renderTexShadowTask, work->scale);
            rotation.x = KDraw_MatrixPitchDeg(&node->matrix);
            rotation.y = KDraw_MatrixYawDeg(&node->matrix);
            rotation.z = KDraw_MatrixRollDeg(&node->matrix);
            MT_Scene_SetResPlacement(node->resourceId, &node->matrix.pos, &rotation);
            kwlnTaskDestroyWithHierarchy(work->windowTask);
            K_FldFrame_CtlClearFlags(work->collisCtlTask, 0x80000000);
            work->state = 0;
        }
        break;
    case 4:
    {
        RwV3d direction;
        RwV3d stick = {0};
        RwV3d axis = {0.0f, 1.0f, 0.0f};
        f32 yaw;

        yaw = KDraw_MatrixYawDeg(RwFrameGetLTM(((RwObject*)kwlnGetMainCamera())->parent));
        stick.z = (f32)(u32)gPads[HPAD_PORT_1].lstickY - 128.0f;
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP)
        {
            stick.z = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN)
        {
            stick.z = 128.0f;
        }
        stick.x = (f32)(u32)gPads[HPAD_PORT_1].lstickX - 128.0f;
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT)
        {
            stick.x = -128.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT)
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
            local.flags |= 0x20003;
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
        if (gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_R2 | HPAD_BTN_L1))
        {
            RwV3d lowered = K_FldFrame_CtlGetPos(work->collisCtlTask);

            lowered.y -= 10.0f;
            func_001adc20(work->collisCtlTask, &lowered);
        }
        else if (gPads[HPAD_PORT_1].btn[0].pressed & (HPAD_BTN_L2 | HPAD_BTN_R1))
        {
            RwV3d raised = K_FldFrame_CtlGetPos(work->collisCtlTask);

            raised.y += 10.0f;
            func_001adc20(work->collisCtlTask, &raised);
        }
        else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_SQUARE)
        {
            func_001ae0d0(work->collisCtlTask);
        }
        else if (gPads[HPAD_PORT_1].btn[0].justPressed & (HPAD_BTN_CROSS | HPAD_BTN_CIRCLE))
        {
            func_001a3bf0(work->windowTask, 1);
            work->state = 3;
        }
        break;
    }
    case 5:
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS)
        {
            switch (func_001a4510(work->confirmTask))
            {
            case 0:
                func_001a3bf0(work->windowTask, 1);
                work->state = 3;
                break;
            case 1:
                func_001e28a0(func_001e2810(work->resourceId), 1);
                kwlnTaskDestroyWithHierarchy(work->windowTask);
                work->state = 0;
                break;
            }
            kwlnTaskDestroyWithHierarchy(work->confirmTask);
        }
        break;
    case 6:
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
        parent, 0x106f, "create Npc list",
        K_VPad_UpdateCreateNpcListTask, K_VPad_DestroyCreateNpcListTask, work);
}

// FUN_001E6AF0
void Vpad_BuildRotatedQuad(RwV3d* vertices, const RwV3d* translation,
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
    matrix->flags |= 0x20003;

    RwMatrixRotate(matrix, (const RwV3d*)(&axis), angle, 2);
    func_004c6c20(vertices, vertices, 4, matrix);
    RwMatrixDestroy(matrix);
    for (i = 0; i < 4; i++)
    {
        vertices[i].x += translation->x;
        vertices[i].y += translation->y;
        vertices[i].z += translation->z;
    }
}

// FUN_001E6CB0. Request the field-specific resource archive.
HCdvd* func_001e6cb0(u16 majorId, u16 minorId)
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
// FUN_001E6D50 NONMATCHING
u32 func_001e6d50(HCdvd* request, void** outFile, u16 majorId, u16 minorId)
{
    // Residual: 21 edit words at 336 B. Scheduling only: retail loads the memcpy size argument (`lw $a2,...`) before it moves dst and src
    // into $a0/$a1, as if a signed size parameter converted it first; libc.h's size_t memcpy has no conversion node and the load
    // schedules after the moves. The 0-edit spellings were a local `memcpy(void*, const void*, s32 size)` prototype or an `(s32)` cast on
    // the size (both a second opinion about memcpy, banned); a shared `static inline` s32 helper (include/Kosaka/k_copy.h) matches
    // func_001e6d50 but adds spill temporaries here (frame 0x90 against retail's 0x80, nd 256).
    char path[76];
    void* cached;
    u32 size;

    if (request == NULL)
    {
        return 1;
    }
    if (func_001b0910() == 0)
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
#pragma opt_lifetimes on /* measured: func_001e6ea0 nd 89 -> 21, then 0 with the loop-increment order and the resource local */
// FUN_001E6EA0
void func_001e6ea0(void* fileMemory)
{
    HbnHeader* header;
    u32 lightIndex;
    HbnLight* lightCursor;
    HbnPoint* pointCursor;
    u32 pointIndex;
    u32 extraIndex;
    ResrcFldHit* resource;

    header = fileMemory;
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
            if (K_Scene_001a0250() == 0)
            {
                FUN_003b6870(lightCursor->id & 0x3ff, &lightCursor->position, lightCursor->first, lightCursor->second, lightCursor->third,
                              lightCursor->color);
            }
            lightIndex++;
            lightCursor++;
        }
        pointCursor = (HbnPoint*)lightCursor;
        for (pointIndex = 0; pointIndex < header->pointCount;)
        {
            FUN_003b6ad0(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
            pointIndex++;
            pointCursor++;
        }
        if (K_Scene_001a0250() == 0)
        {
            for (pointIndex = 0; pointIndex < header->pointAltCount;)
            {
                FUN_003b6b90(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                pointIndex++;
                pointCursor++;
            }
            for (extraIndex = 0; extraIndex < header->pointExtraCount;)
            {
                FUN_003b6c50(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                extraIndex++;
                pointCursor++;
            }
            if (header->version > 0x10000)
            {
                for (extraIndex = 0; extraIndex < header->pointExtendedCount;)
                {
                    FUN_003b6d10(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                    extraIndex++;
                    pointCursor++;
                }
            }
            if (header->version > 0x10001)
            {
                lightCursor = (HbnLight*)pointCursor;
                for (lightIndex = 0; lightIndex < header->lightExtendedCount;)
                {
                    FUN_003b69a0(lightCursor->id & 0x3ff, &lightCursor->position, lightCursor->first, lightCursor->second, lightCursor->third,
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
                    FUN_003b6dd0(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                    lightIndex++;
                    pointCursor++;
                }
                for (lightIndex = 0; lightIndex < header->pointFinalCount;)
                {
                    FUN_003b6e90(pointCursor->id & 0x3ff, &pointCursor->position, pointCursor->radius);
                    lightIndex++;
                    pointCursor++;
                }
            }
        }
        if (header->version < 0x10003)
        {
            func_001a1540(0, 0, 0x184, "CAUTION!! READ OLD VER HIT DATA");
        }
    }
}
#pragma pop

// FUN_001E7200. Request the field event archive.
void* func_001e7200(u16 majorId)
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
// FUN_001E7290 NONMATCHING
s32 func_001e7290(HCdvd* request, u16 majorId)
{
    // Residual: 22 edit words at 384 B. Scheduling only: retail loads the memcpy size argument (`lw $a2,...`) before it moves dst and src
    // into $a0/$a1, as if a signed size parameter converted it first; libc.h's size_t memcpy has no conversion node and the load
    // schedules after the moves. The 0-edit spellings were a local `memcpy(void*, const void*, s32 size)` prototype or an `(s32)` cast on
    // the size (both a second opinion about memcpy, banned); a shared `static inline` s32 helper (include/Kosaka/k_copy.h) matches
    // func_001e6d50 but adds spill temporaries here (frame 0x90 against retail's 0x80, nd 256).
    char path[76];
    u32 size;
    void* source;

    if (request == NULL)
    {
        return 1;
    }

    if (func_001b0910() == 0)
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
void func_001e7410(void)
{
    if (K_Field_Get()->fieldBuffer != NULL)
    {
        RwFree(K_Field_Get()->fieldBuffer);
        K_Field_Get()->fieldBuffer = NULL;
    }
}

// FUN_001E7470
HCdvd* func_001e7470(u16 majorId, u16 minorId)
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
s32 func_001e74e0(void* request)
{
    if (request == NULL)
    {
        return 1;
    }
    return H_Cdvd_IsFileLoaded(request) != 0;
}

// FUN_001E7520. Release a loaded field resource.
void func_001e7520(void* request)
{
    H_Cdvd_Destroy(request);
}

// FUN_001E7540. Load a formatted field resource and register it.
void* func_001e7540(void* file, const char* name, void* callback)
{
    char path[64];
    void* result;

    sprintf(path, "hst:image%d_%d_%d.bmp", sImageDumpIndex, name, callback);
    D_007CDF38 = 0;
    result = func_004bad50(file, path);
    printf(&D_007CC348, result);
    return file;
}

// FUN_001E75B0. Restore the main camera from a saved runtime snapshot.
void* func_001e75b0(void* cameraBackup)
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
        u8 reserved0[0x20];
        RuntimeBlock40 block20;
        u8 reserved60[8];
        RuntimeBlock8 block68;
        u8 reserved70[8];
        RuntimeBlock8 block78;
        u8 reserved80[0x14];
        RuntimeBlock78 block94;
        RuntimeBlock18 block10c;
        RuntimeBlock60 block124;
    } RuntimeCameraState;

    RuntimeCameraState* source;
    RuntimeCameraState* camera;

    source = cameraBackup;
    printf(&D_007CC350);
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

// FUN_001E7720. Reconfigure the main camera while preserving runtime state.
void func_001e7720(void)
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
        u8 reserved0[0x20];
        RuntimeBlock40 block20;
        u8 reserved60[8];
        RuntimeBlock8 block68;
        u8 reserved70[8];
        RuntimeBlock8 block78;
        u8 reserved80[0x14];
        RuntimeBlock78 block94;
        RuntimeBlock18 block10c;
        RuntimeBlock60 block124;
        u8 reserved184[0x0c];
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
        func_001e75b0, func_001e7540, 0);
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

// FUN_001E78C0. Build the field quad geometry and attach its render manager.
void* func_001e78c0(s32 count, u32 flags)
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

    geometry = func_00493710(count * 4, count * 2, flags);
    triangle = geometry->triangles;
    base = 0;
    for (i = 0; i < count; i++)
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

// FUN_001E7A60. Detach and destroy a field render manager.
void func_001e7a60(void* renderData)
{
    func_00492d10(renderData, NULL);
    func_00491a80(renderData);
}

#pragma push
#pragma opt_propagation off
// FUN_001E7AA0. Submit both halves of a field render sample.
void func_001e7aa0(RuntimeWork* work, s32 index, void* data)
{
    // measured: opt_propagation off nd 9 -> 0.

    u8* entry;
    u8* secondEntry;

    entry = work->currentObject->entries + index * 0x10;
    secondEntry = entry + 8;
    func_00493230(work->currentObject, entry);
    func_00493230(work->currentObject, secondEntry, data);
}
#pragma pop

/* measured: func_001e7b10 nd 120 -> 0 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
// FUN_001E7B10
void func_001e7b10(RwV3d* vertices, f32 scale)
{
    typedef struct RuntimeDimensions
    {
        s32 width;
        s32 height;
        s32 reserved[6];
    } RuntimeDimensions;

    u32 i;
    RwCamera* camera;
    RwV2d* viewWindow;
    void* context;
    RuntimeDimensions dimensions;
    f32 scaledWidth;
    f32 scaledHeight;
    f32 half;

    camera = (RwCamera*)kwlnGetMainCamera();
    viewWindow = &camera->viewWindow;
    kwlnGetMainCamera();
    scaledWidth = viewWindow->x * scale * 2.0f;
    scaledHeight = viewWindow->y * scale * 2.0f;
    context = func_004ca5b0();
    func_004ca560(&dimensions, context);

    half = 0.5f;
    for (i = 0; i < 4; i++)
    {
        vertices[i].x = scaledWidth * (-vertices[i].x / (f32)dimensions.width + half);
        vertices[i].y = scaledHeight * (-vertices[i].y / (f32)dimensions.height + half);
        vertices[i].z = scale;
    }
}
#pragma pop
#pragma opt_loop_invariants reset
// FUN_001E7C20. Convert a depth-buffer value through the camera projection.
f32 func_001e7c20(u32 depth)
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

// FUN_001E7CE0. Allocate and initialize sampled field path storage.
RuntimePathWork* func_001e7ce0(u32 columns, u32 rows)
{
    RuntimePathWork* work;
    u8* block;
    u8* cursor;
    u32 firstSize;
    u32 secondSize;
    u32 size;

    firstSize = columns * 0x18;
    secondSize = (columns + 1) * 0x0c;
    size = (rows + 1) * 0x24;
    size += firstSize;
    size += secondSize;
    block = (u8*)FIELD_RUNTIME_PRIMARY_ALLOCATOR(size, 0x40000);
    work = (RuntimePathWork*)block;

    cursor = block + sizeof(RuntimePathWork);
    work->firstVectors = (RwV3d*)cursor;
    cursor += firstSize;
    work->secondVectors = (RwV3d*)cursor;
    cursor += secondSize;
    work->thirdVectors = (RwV3d*)cursor;

    work->matrix = RwMatrixCreate();
    work->flags = 0;
    work->reserved = 0;
    work->columnCount = columns;
    work->rowCount = rows;
    work->color[0] = 0xff;
    work->color[1] = 0xff;
    work->color[2] = 0xff;
    work->color[3] = 0xff;
    work->flags |= 1;
    work->flags |= 2;
    return work;
}

// FUN_001E7DE0
void func_001e7de0(RuntimePathWork* work)
{
    RwMatrixDestroy(work->matrix);
    RwFree(work);
}

/* Measured: preserve the sum before the scale load and fused accumulation (nd 43 -> 0). */
#pragma push
#pragma opt_propagation off
// FUN_001E7E30
f32 Vpad_GetSegmentLength(const RuntimeDistanceWork* work, s32 index)
{
    s32 firstIndex;
    s32 nextIndex;
    RwV3d delta;
    f32 total;
    f32 result;
    f32 length;
    RuntimeDistanceConfig* config;
    f32 sum;

    firstIndex = effAfterHistoryIndex((const RuntimeWork*)work, index);
    nextIndex = effAfterHistoryIndex((const RuntimeWork*)work, index + 1);
    total = 0.0f;

    delta.x = work->firstVectors[nextIndex].x -
              work->firstVectors[firstIndex].x;
    delta.y = work->firstVectors[nextIndex].y -
              work->firstVectors[firstIndex].y;
    delta.z = work->firstVectors[nextIndex].z -
              work->firstVectors[firstIndex].z;
    total += RwV3dLength(&delta);

    delta.x = work->secondVectors[nextIndex].x -
              work->secondVectors[firstIndex].x;
    delta.y = work->secondVectors[nextIndex].y -
              work->secondVectors[firstIndex].y;
    delta.z = work->secondVectors[nextIndex].z -
              work->secondVectors[firstIndex].z;
    length = RwV3dLength(&delta);
    sum = total + length;
    /* Retail starts the scaled sum at zero (ADDA.S), then accumulates with MADD.S. */
    result = 0.0f;
    config = work->config[0];
    result += sum * config->scale;
    return result;
}
#pragma pop
#pragma opt_propagation reset

// FUN_001E7F90. Resolve a normalized path distance to a segment and fraction.
void func_001e7f90(const RuntimeDistanceWork* data, f32 distance, u32* section,
                   f32* fraction)
{
    RwV3d leadingDelta;
    RwV3d trailingDelta;
    u8* vectorBase;
    RwV3d* nextSample;
    RwV3d* firstSample;
    s32 firstOffset;
    s32 nextOffset;
    s32 leadingIndex;
    s32 trailingIndex;
    s32 firstIndex;
    s32 nextIndex;
    s32 totalIndex;
    s32 currentSection;
    f32 previous;
    f32 cumulative;
    f32 total;
    f32 scaledLength;
    f32 sectionLength;
    f32 nextX;
    f32 targetDistance = distance;
    total = 0.0f;
    for (totalIndex = 0; totalIndex < data->count - 1; totalIndex++)
    {
        total += Vpad_GetSegmentLength(data, totalIndex);
    }

    if (total <= 0.0f)
    {
        *section = 0;
        *fraction = 0.0f;
        return;
    }

    currentSection = 0;
    while (currentSection < data->count - 1)
    {

        cumulative = 0.0f;
        for (leadingIndex = 0; leadingIndex < currentSection + 1;
             leadingIndex++)
        {
            firstIndex = effAfterHistoryIndex((const RuntimeWork*)data, leadingIndex);
            nextIndex =
                effAfterHistoryIndex((const RuntimeWork*)data, leadingIndex + 1);
            sectionLength = 0.0f;
            vectorBase = (u8*)data->firstVectors;
            firstOffset = firstIndex * sizeof(RwV3d);
            nextOffset = nextIndex * sizeof(RwV3d);
            nextSample = (RwV3d*)(vectorBase + nextOffset);
            nextX = nextSample->x;
            firstSample = (RwV3d*)(vectorBase + firstOffset);
            leadingDelta.x = nextX - firstSample->x;
            leadingDelta.y = nextSample->y - firstSample->y;
            leadingDelta.z = nextSample->z - firstSample->z;
            sectionLength += RwV3dLength(&leadingDelta);

            vectorBase = (u8*)data->secondVectors;
            nextSample = (RwV3d*)(vectorBase + nextOffset);
            nextX = nextSample->x;
            firstSample = (RwV3d*)(vectorBase + firstOffset);
            leadingDelta.x = nextX - firstSample->x;
            leadingDelta.y = nextSample->y - firstSample->y;
            leadingDelta.z = nextSample->z - firstSample->z;
            sectionLength += RwV3dLength(&leadingDelta);
            scaledLength = 0.0f;
            scaledLength +=
                sectionLength *
                data->config[0]->scale;
            cumulative += scaledLength / total;
        }
        if (targetDistance < cumulative)
        {
            break;
        }
        currentSection++;
    }

    if (currentSection == 0)
    {
        previous = 0.0f;
    }
    else
    {
        previous = 0.0f;
        for (trailingIndex = 0; trailingIndex < currentSection;
             trailingIndex++)
        {
            firstIndex = effAfterHistoryIndex((const RuntimeWork*)data, trailingIndex);
            nextIndex =
                effAfterHistoryIndex((const RuntimeWork*)data, trailingIndex + 1);
            sectionLength = 0.0f;
            vectorBase = (u8*)data->firstVectors;
            firstOffset = firstIndex * sizeof(RwV3d);
            nextOffset = nextIndex * sizeof(RwV3d);
            nextSample = (RwV3d*)(vectorBase + nextOffset);
            nextX = nextSample->x;
            firstSample = (RwV3d*)(vectorBase + firstOffset);
            trailingDelta.x = nextX - firstSample->x;
            trailingDelta.y = nextSample->y - firstSample->y;
            trailingDelta.z = nextSample->z - firstSample->z;
            sectionLength += RwV3dLength(&trailingDelta);
            vectorBase = (u8*)data->secondVectors;

            nextSample = (RwV3d*)(vectorBase + nextOffset);
            nextX = nextSample->x;
            firstSample = (RwV3d*)(vectorBase + firstOffset);
            trailingDelta.x = nextX - firstSample->x;
            trailingDelta.y = nextSample->y - firstSample->y;
            trailingDelta.z = nextSample->z - firstSample->z;
            sectionLength += RwV3dLength(&trailingDelta);
            scaledLength = 0.0f;
            scaledLength +=
                sectionLength *
                data->config[0]->scale;
            previous += scaledLength / total;
        }
    }

    *section = currentSection;
    sectionLength = cumulative - previous;
    if (sectionLength <= 0.0f)
    {
        K_Assert("eff_after.c", 0x81);
    }
    *fraction = (targetDistance - previous) / sectionLength;
}

// FUN_001E8330. Translate a logical sample index into the ring buffer.
s32 effAfterHistoryIndex(const RuntimeWork* work, s32 index)
{
    s32 result;

    result = (s32)work->state - 1 - index;
    if (result < 0)
    {
        result += (s32)work->completedFlags;
    }
    return result;
}


// FUN_001E8360. Build a path surface direction for one segment side.
void func_001e8360(void* work, s32 section, s32 side, RwV3d* output)
{
    typedef struct RuntimeSurfaceWork
    {
        void* config;
        u32 state;
        s32 count;
        s32 cursor;
        RwV3d* vectors[2];
    } RuntimeSurfaceWork;

    RuntimeSurfaceWork* data;
    RwV3d* points[2][2];
    RwV3d sideDelta;
    RwV3d forward;
    RwV3d normal;
    RwV3d axis;
    RwV3d frameNormal;
    RwV3d* point;
    RwV3d** pointRow;
    s32 firstIndex;
    u32 selected;
    u32 other;
    f32 projection;

    data = work;
    if (data->count < 2)
    {
        K_Assert("eff_after.c", 0xad);
    }

    if (section == data->count - 1)
    {
        s32 secondIndex;
        secondIndex = data->cursor - 1 - section;
        if (secondIndex < 0)
        {
            secondIndex += data->count;
        }
        firstIndex = data->cursor - section;
        if (firstIndex < 0)
        {
            firstIndex += data->count;
        }

        func_001e88f0(work, section, &frameNormal);
        points[0][0] = &data->vectors[(other = side & 1)][secondIndex];
        selected = (side + 1) & 1;
        points[0][1] = &data->vectors[selected][secondIndex];
        points[1][0] = &data->vectors[other][firstIndex];
        points[1][1] = &data->vectors[selected][firstIndex];

        pointRow = points[other];
        point = pointRow[selected];
        sideDelta.x = point->x - points[0][0]->x;
        sideDelta.y = point->y - points[0][0]->y;
        sideDelta.z = point->z - points[0][0]->z;
        RwV3dNormalize(&sideDelta, &sideDelta);

        pointRow = points[selected];
        point = pointRow[other];
        projection = point->x;
        forward.x = projection - points[0][0]->x;
        forward.y = point->y - points[0][0]->y;
        forward.z = point->z - points[0][0]->z;
        RwV3dNormalize(&forward, &forward);

        normal.x = sideDelta.y * forward.z - sideDelta.z * forward.y;
        normal.y = sideDelta.z * forward.x - sideDelta.x * forward.z;
        normal.z = sideDelta.x * forward.y - sideDelta.y * forward.x;
        RwV3dNormalize(&normal, &normal);

        switch (side)
        {
        case 0:
            axis.x = normal.y * sideDelta.z - normal.z * sideDelta.y;
            axis.y = normal.z * sideDelta.x - normal.x * sideDelta.z;
            axis.z = normal.x * sideDelta.y - normal.y * sideDelta.x;
            break;
        case 1:
            axis.x = forward.y * normal.z - forward.z * normal.y;
            axis.y = forward.z * normal.x - forward.x * normal.z;
            axis.z = forward.x * normal.y - forward.y * normal.x;
            break;
        }

        projection =
            axis.x * frameNormal.x + axis.y * frameNormal.y + axis.z * frameNormal.z;
        axis.x *= projection;
        axis.y *= projection;
        axis.z *= projection;
        RwV3dNormalize(output, &axis);
    }
    else
    {
        s32 secondIndex;
        secondIndex = data->cursor - 1 - section;
        if (secondIndex < 0)
        {
            secondIndex += data->count;
        }
        firstIndex = -2 - section;
        firstIndex += data->cursor;
        if (firstIndex < 0)
        {
            firstIndex += data->count;
        }

        func_001e88f0(work, section, &frameNormal);
        points[0][0] = &data->vectors[(other = side & 1)][secondIndex];
        selected = (side + 1) & 1;
        points[0][1] = &data->vectors[selected][secondIndex];
        points[1][0] = &data->vectors[other][firstIndex];
        points[1][1] = &data->vectors[selected][firstIndex];

        pointRow = points[other];
        point = pointRow[selected];
        sideDelta.x = point->x - points[0][0]->x;
        sideDelta.y = point->y - points[0][0]->y;
        sideDelta.z = point->z - points[0][0]->z;
        RwV3dNormalize(&sideDelta, &sideDelta);

        pointRow = points[selected];
        point = pointRow[other];
        projection = point->x;
        forward.x = projection - points[0][0]->x;
        forward.y = point->y - points[0][0]->y;
        forward.z = point->z - points[0][0]->z;
        RwV3dNormalize(&forward, &forward);

        normal.x = sideDelta.y * forward.z - sideDelta.z * forward.y;
        normal.y = sideDelta.z * forward.x - sideDelta.x * forward.z;
        normal.z = sideDelta.x * forward.y - sideDelta.y * forward.x;
        RwV3dNormalize(&normal, &normal);

        switch (side)
        {
        case 0:
            axis.x = sideDelta.y * normal.z - sideDelta.z * normal.y;
            axis.y = sideDelta.z * normal.x - sideDelta.x * normal.z;
            axis.z = sideDelta.x * normal.y - sideDelta.y * normal.x;
            break;
        case 1:
            axis.x = normal.y * forward.z - normal.z * forward.y;
            axis.y = normal.z * forward.x - normal.x * forward.z;
            axis.z = normal.x * forward.y - normal.y * forward.x;
            break;
        }

        projection =
            axis.x * frameNormal.x + axis.y * frameNormal.y + axis.z * frameNormal.z;
        axis.x *= projection;
        axis.y *= projection;
        axis.z *= projection;
        RwV3dNormalize(output, &axis);
    }
}

// FUN_001E88F0. Build the path frame normal for a ring-buffer segment.
void func_001e88f0(RuntimeWork* work, s32 section, RwV3d* output)
{
    typedef struct RuntimeFrameWork
    {
        void* config;
        u32 state;
        s32 count;
        s32 cursor;
        RwV3d* firstVectors;
        RwV3d* secondVectors;
    } RuntimeFrameWork;

    RuntimeFrameWork* data;
    RwV3d* firstLeading;
    RwV3d* firstTrailing;
    RwV3d* secondLeading;
    RwV3d* secondTrailing;
    RwV3d leadingDelta;
    RwV3d secondSide;
    RwV3d normal;
    s32 firstIndex;
    f32 leadingLength;
    f32 trailingLength;

    data = (RuntimeFrameWork*)work;
    if (data->count < 2)
    {
        K_Assert("eff_after.c", 0xfa);
    }

    if (section == data->count - 1)
    {
        s32 secondIndex;
        firstIndex = data->cursor - 1 - section;
        if (firstIndex < 0)
        {
            firstIndex += data->count;
        }
        firstLeading = &data->firstVectors[firstIndex];
        firstTrailing = &data->secondVectors[firstIndex];

        secondIndex = data->cursor - section;
        if (secondIndex < 0)
        {
            secondIndex += data->count;
        }
        secondLeading = &data->firstVectors[secondIndex];
        secondTrailing = &data->secondVectors[secondIndex];

        leadingDelta.x = firstLeading->x - secondLeading->x;
        leadingDelta.y = firstLeading->y - secondLeading->y;
        leadingDelta.z = firstLeading->z - secondLeading->z;
        leadingLength = RwV3dLength(&leadingDelta);

        leadingDelta.x = firstTrailing->x - secondTrailing->x;
        leadingDelta.y = firstTrailing->y - secondTrailing->y;
        leadingDelta.z = firstTrailing->z - secondTrailing->z;
        trailingLength = RwV3dLength(&leadingDelta);

        leadingDelta.x = firstTrailing->x - firstLeading->x;
        leadingDelta.y = firstTrailing->y - firstLeading->y;
        leadingDelta.z = firstTrailing->z - firstLeading->z;
        RwV3dNormalize(&leadingDelta, &leadingDelta);

        secondSide.x = secondTrailing->x - secondLeading->x;
        secondSide.y = secondTrailing->y - secondLeading->y;
        secondSide.z = secondTrailing->z - secondLeading->z;
        RwV3dNormalize(&secondSide, &secondSide);

        normal.x = leadingDelta.y * secondSide.z - leadingDelta.z * secondSide.y;
        normal.y = leadingDelta.z * secondSide.x - leadingDelta.x * secondSide.z;
        normal.z = leadingDelta.x * secondSide.y - leadingDelta.y * secondSide.x;
        RwV3dNormalize(&normal, &normal);

        *output = normal;
        if (!(leadingLength <= trailingLength))
        {
            output->x = leadingDelta.y * normal.z - leadingDelta.z * normal.y;
            output->y = leadingDelta.z * normal.x - leadingDelta.x * normal.z;
            output->z = leadingDelta.x * normal.y - leadingDelta.y * normal.x;
        }
        else
        {
            output->x = normal.y * leadingDelta.z - normal.z * leadingDelta.y;
            output->y = normal.z * leadingDelta.x - normal.x * leadingDelta.z;
            output->z = normal.x * leadingDelta.y - normal.y * leadingDelta.x;
        }
    }
    else
    {
        s32 secondIndex;
        firstIndex = data->cursor - 1 - section;
        if (firstIndex < 0)
        {
            firstIndex += data->count;
        }
        firstLeading = &data->firstVectors[firstIndex];
        firstTrailing = &data->secondVectors[firstIndex];

        secondIndex = -2 - section;
        secondIndex += data->cursor;
        if (secondIndex < 0)
        {
            secondIndex += data->count;
        }
        secondLeading = &data->firstVectors[secondIndex];
        secondTrailing = &data->secondVectors[secondIndex];

        leadingDelta.x = firstLeading->x - secondLeading->x;
        leadingDelta.y = firstLeading->y - secondLeading->y;
        leadingDelta.z = firstLeading->z - secondLeading->z;
        leadingLength = RwV3dLength(&leadingDelta);

        leadingDelta.x = firstTrailing->x - secondTrailing->x;
        leadingDelta.y = firstTrailing->y - secondTrailing->y;
        leadingDelta.z = firstTrailing->z - secondTrailing->z;
        trailingLength = RwV3dLength(&leadingDelta);

        leadingDelta.x = firstTrailing->x - firstLeading->x;
        leadingDelta.y = firstTrailing->y - firstLeading->y;
        leadingDelta.z = firstTrailing->z - firstLeading->z;
        RwV3dNormalize(&leadingDelta, &leadingDelta);

        secondSide.x = secondTrailing->x - secondLeading->x;
        secondSide.y = secondTrailing->y - secondLeading->y;
        secondSide.z = secondTrailing->z - secondLeading->z;
        RwV3dNormalize(&secondSide, &secondSide);

        normal.x = secondSide.y * leadingDelta.z - secondSide.z * leadingDelta.y;
        normal.y = secondSide.z * leadingDelta.x - secondSide.x * leadingDelta.z;
        normal.z = secondSide.x * leadingDelta.y - secondSide.y * leadingDelta.x;
        RwV3dNormalize(&normal, &normal);

        *output = normal;
        if (!(leadingLength <= trailingLength))
        {
            output->x = leadingDelta.y * normal.z - leadingDelta.z * normal.y;
            output->y = leadingDelta.z * normal.x - leadingDelta.x * normal.z;
            output->z = leadingDelta.x * normal.y - leadingDelta.y * normal.x;
        }
        else
        {
            output->x = normal.y * leadingDelta.z - normal.z * leadingDelta.y;
            output->y = normal.z * leadingDelta.x - normal.x * leadingDelta.z;
            output->z = normal.x * leadingDelta.y - normal.y * leadingDelta.x;
        }
    }
}

#pragma push
/* measured: func_001e8e80 nd 284 -> 219 -> 0 with opt_loop_invariants on (retail hoists the section-count loads out of the build loops). */
#pragma opt_loop_invariants on
// FUN_001E8E80. Build the ribbon geometry: index, color and texture coordinates for the queue layout.
void* func_001e8e80(RuntimeWork* work, void* material)
{
    RuntimeInterpolation* queue;
    RuntimeRibbonConfig* cfg;
    RwSphere bounds;
    RpGeometry* geometry;
    RpTriangle* triangle;
    RpTriangle* firstStripTriangle;
    RpTriangle* secondStripTriangle;
    RpTriangle* attributeTriangle;
    RwRGBA* color;
    RwV2d* uv;
    s32 vertexCount;
    s32 triangleCount;
    u32 flags;
    s32 sections;
    s32 lastIndex;
    s32 v;
    s32 i;
    f32 t;
    f32 denominator;

    queue = (RuntimeInterpolation*)work;
    flags = 0x4a;
    if ((((RuntimeInterpolation*)work)->config->material->flags & 1) != 0)
    {
        flags |= 4;
    }
    triangleCount = 0;
    vertexCount = 0;
    switch (queue->mode)
    {
    case 0:
        sections = queue->config->sectionCount;
        triangleCount = (sections - 1) * 2 + 1;
        vertexCount = sections * 2 + 1;
        break;
    case 1:
        sections = queue->config->sectionCount;
        triangleCount = sections * 4 + 4;
        vertexCount = sections * 3 + 6;
        break;
    case 2:
        sections = queue->config->sectionCount;
        triangleCount = sections * 4 + 4;
        vertexCount = sections * 3 + 6;
        break;
    }
    geometry = func_00493710(vertexCount, triangleCount, flags);
    triangle = geometry->triangles;
    switch (queue->mode)
    {
    case 0:
        for (i = 0; i < queue->config->sectionCount - 1; i++)
        {
            s32 next;
            s32 mid;

            v = i * 2;
            next = v + 2;
            mid = v + 1;
            func_00493210(geometry, &triangle[0], v, mid, next);
            func_00493210(geometry, &triangle[1], mid, v + 3, next);
            triangle += 2;
        }
        v = i * 2;
        func_00493210(geometry, &triangle[0], v, v + 1, v + 2);
        break;
    case 1:
    {
        s32 section;
        u16 stripVertex;

        firstStripTriangle = triangle;
        func_00493210(geometry, &firstStripTriangle[0], 0, 3, 2);
        func_00493210(geometry, &firstStripTriangle[1], 2, 4, 1);
        firstStripTriangle += 2;
        stripVertex = 2;
        for (section = 0; section < queue->config->sectionCount; section++)
        {
            s32 base;
            s32 next;
            s32 a;
            s32 b;

            base = stripVertex;
            next = base + 3;
            a = base + 1;
            func_00493210(geometry, &firstStripTriangle[0], stripVertex, a, next);
            b = base + 2;
            func_00493210(geometry, &firstStripTriangle[1], stripVertex, next, b);
            func_00493210(geometry, &firstStripTriangle[2], a, base + 4, next);
            func_00493210(geometry, &firstStripTriangle[3], b, next, base + 5);
            firstStripTriangle += 4;
            stripVertex += 3;
        }
        {
            s32 base;
            s32 next;

            base = stripVertex;
            next = base + 3;
            func_00493210(geometry, &firstStripTriangle[0], stripVertex, base + 1, next);
            func_00493210(geometry, &firstStripTriangle[1], stripVertex, next, base + 2);
        }
    }
    break;
    case 2:
    {
        s32 section;
        u16 stripVertex;

        secondStripTriangle = triangle;
        func_00493210(geometry, &secondStripTriangle[0], 0, 3, 2);
        func_00493210(geometry, &secondStripTriangle[1], 2, 4, 1);
        secondStripTriangle += 2;
        stripVertex = 2;
        for (section = 0; section < queue->config->sectionCount; section++)
        {
            s32 base;
            s32 next;
            s32 a;
            s32 b;

            base = stripVertex;
            next = base + 3;
            a = base + 1;
            func_00493210(geometry, &secondStripTriangle[0], stripVertex, a, next);
            b = base + 2;
            func_00493210(geometry, &secondStripTriangle[1], stripVertex, next, b);
            func_00493210(geometry, &secondStripTriangle[2], a, base + 4, next);
            func_00493210(geometry, &secondStripTriangle[3], b, next, base + 5);
            secondStripTriangle += 4;
            stripVertex += 3;
        }
        {
            s32 base;
            s32 next;

            base = stripVertex;
            next = base + 3;
            func_00493210(geometry, &secondStripTriangle[0], stripVertex, base + 1, next);
            func_00493210(geometry, &secondStripTriangle[1], stripVertex, next, base + 2);
        }
    }
    break;
    }
    {
        s32 index;

        attributeTriangle = geometry->triangles;
        for (index = 0; index < triangleCount;)
        {
            func_00493230(geometry, attributeTriangle, material);
            index++;
            attributeTriangle++;
        }
        switch (queue->mode)
        {
        case 0:
            color = geometry->preLitLum;
            for (index = 0; index < queue->config->sectionCount;)
            {
                if (index == 0)
                {
                    t = (f32)index / (f32)(queue->config->sectionCount - 1);
                }
                else
                {
                    t = ((f32)index - 0.5f) / (f32)(queue->config->sectionCount - 1);
                }
                func_001ed0f0(work, 0, t, color);
                index++;
                color += 2;
            }
            func_001ed0f0(work, 0, 1.0f, color);
            {
                s32 rightIndex;
                RwRGBA* rightColor;

                rightColor = geometry->preLitLum + 1;
                for (rightIndex = 0; rightIndex < queue->config->sectionCount;)
                {
                    t = (f32)rightIndex / (f32)(queue->config->sectionCount - 1);
                    func_001ed0f0(work, 1, t, rightColor);
                    rightIndex++;
                    rightColor += 2;
                }
            }
            break;
        case 1:
        {
            s32 k;
            RwRGBA* c;

            c = geometry->preLitLum;
            for (k = 0; k < vertexCount;)
            {
                c->r = 0;
                c->g = 0;
                c->b = 0;
                c->a = 0;
                k++;
                c++;
            }
        }
        break;
        case 2:
        {
            s32 k;
            RwRGBA* c;

            c = geometry->preLitLum;
            for (k = 0; k < vertexCount;)
            {
                c->r = 0;
                c->g = 0;
                c->b = 0;
                c->a = 0;
                k++;
                c++;
            }
        }
        break;
        }
        cfg = queue->config;
        if ((cfg->material->flags & 1) != 0)
        {
            switch (queue->mode)
            {
            case 0:
                uv = geometry->texCoords[0];
                for (index = 0; index < queue->config->sectionCount;)
                {
                    if (queue->config->sectionCount - 1 <= 0)
                    {
                        K_Assert("eff_after.c", 0x229);
                    }
                    if (index == 0)
                    {
                        uv[0].x = (f32)index / (f32)(queue->config->sectionCount - 1);
                    }
                    else
                    {
                        uv[0].x = ((f32)index - 0.5f) / (f32)(queue->config->sectionCount - 1);
                    }
                    uv[0].y = 0.0f;
                    index++;
                    uv += 2;
                }
                uv[0].x = 1.0f;
                uv[0].y = 0.0f;
                {
                    s32 rightIndex;
                    RwV2d* rightUv;

                    rightUv = geometry->texCoords[0] + 1;
                    for (rightIndex = 0; rightIndex < queue->config->sectionCount;)
                    {
                        if (queue->config->sectionCount - 1 <= 0)
                        {
                            K_Assert("eff_after.c", 0x237);
                        }
                        rightUv[0].x = (f32)rightIndex / (f32)(queue->config->sectionCount - 1);
                        rightUv[0].y = 1.0f;
                        rightIndex++;
                        rightUv += 2;
                    }
                }
                break;
            case 1:
                uv = geometry->texCoords[0];
                sections = cfg->sectionCount;
                lastIndex = sections * 3 + 6;
                denominator = 0.5f + (f32)sections;
                uv[0].x = 0.0f;
                uv[0].y = 0.0f;
                uv[1].x = 0.0f;
                uv[1].y = 1.0f;
                uv[2].x = 0.0f;
                uv[2].y = 0.5f;
                uv[lastIndex - 3].x = 1.0f;
                uv[lastIndex - 3].y = 0.0f;
                uv[lastIndex - 2].x = 1.0f;
                uv[lastIndex - 2].y = 1.0f;
                uv[lastIndex - 1].x = 1.0f;
                uv[lastIndex - 1].y = 0.5f;
                {
                    RwV2d* q;
                    s32 k;
                    f32 h;
                    f32 step;
                    f32 u;

                    u = 1.0f / denominator;
                    step = u;
                    h = 0.5f / denominator;
                    q = uv + 3;
                    k = 0;
                    while (k < queue->config->sectionCount)
                    {
                        q[0].x = h;
                        q[0].y = 0.0f;
                        q[1].x = h;
                        q[1].y = 1.0f;
                        q += 3;
                        k++;
                        h += step;
                    }
                    {
                        s32 centerIndex;
                        RwV2d* center;

                        center = uv + 5;
                        centerIndex = 0;
                        while (centerIndex < queue->config->sectionCount)
                        {
                            center[0].x = u;
                            center[0].y = 0.5f;
                            centerIndex++;
                            u += step;
                            center += 3;
                        }
                    }
                }
                break;
            case 2:
                uv = geometry->texCoords[0];
                sections = cfg->sectionCount;
                lastIndex = sections * 3 + 6;
                denominator = 0.5f + (f32)sections;
                uv[0].x = 0.0f;
                uv[0].y = 0.0f;
                uv[1].x = 0.0f;
                uv[1].y = 1.0f;
                uv[2].x = 0.0f;
                uv[2].y = 0.5f;
                uv[lastIndex - 3].x = 1.0f;
                uv[lastIndex - 3].y = 0.0f;
                uv[lastIndex - 2].x = 1.0f;
                uv[lastIndex - 2].y = 1.0f;
                uv[lastIndex - 1].x = 1.0f;
                uv[lastIndex - 1].y = 0.5f;
                {
                    s32 k;
                    RwV2d* q;
                    f32 u;
                    f32 step;
                    f32 h;

                    u = 1.0f / denominator;
                    step = u;
                    h = 0.5f / denominator;
                    q = uv + 3;
                    k = 0;
                    while (k < queue->config->sectionCount)
                    {
                        q[0].x = h;
                        q[0].y = 0.0f;
                        q[1].x = h;
                        q[1].y = 1.0f;
                        q += 3;
                        k++;
                        h += step;
                    }
                    {
                        s32 centerIndex;
                        RwV2d* center;

                        center = uv + 5;
                        centerIndex = 0;
                        while (centerIndex < queue->config->sectionCount)
                        {
                            center[0].x = u;
                            center[0].y = 0.5f;
                            centerIndex++;
                            u += step;
                            center += 3;
                        }
                    }
                }
                break;
            }
        }
    }
    bounds.center.x = 0.0f;
    bounds.center.y = 0.0f;
    bounds.center.z = 0.0f;
    bounds.radius = 1000000000;
    geometry->morphTarget->boundingSphere = bounds;
    return geometry;
}
#pragma pop

/* Measured: retain the two path word counts until the byte-size calculation (nd 204 -> 0). */
#pragma push
#pragma opt_dead_assignments off
// FUN_001E9920
void func_001e9920(void* outputData, const void* configData)
{
    typedef struct RuntimePathConfig
    {
        u8 reserved0[8];
        u32 firstCount;
        u32 secondCount;
        u32 value;
    } RuntimePathConfig;
    typedef struct RuntimePathObject
    {
        const RuntimePathConfig* config;
        u32 state;
        u32 currentIndex;
        u32 count;
        RwV3d* vectors[6];
        RuntimePathWork* firstPath;
        RuntimePathWork* secondPath;
        void* extraData;
        RwMatrix* matrix;
        u8 reserved38[0x10];
        s16 value;
    } RuntimePathObject;

    RuntimePathObject* output;
    const RuntimePathConfig* config;
    u32 size;
    u32 pathDataWords;
    u32 pathExtraWords;

    output = outputData;
    config = configData;
    size = 0;
    size += config->firstCount * 0x18;
    size += config->firstCount * 0x30;
    pathExtraWords = config->secondCount * 2;
    pathDataWords = config->secondCount * 16;
    size += (pathDataWords + pathExtraWords) * sizeof(u32);
    output->vectors[0] = FIELD_RUNTIME_PRIMARY_ALLOCATOR(size, 0x40000);
    output->vectors[1] = output->vectors[0] + config->firstCount;
    output->vectors[2] = output->vectors[1] + config->firstCount;
    output->vectors[3] = output->vectors[2] + config->firstCount;
    output->vectors[4] = output->vectors[3] + config->firstCount;
    output->vectors[5] = output->vectors[4] + config->firstCount;
    output->extraData = output->vectors[5] + config->firstCount;

    output->state = 0;
    output->config = config;
    output->currentIndex = 0;
    output->count = 0;
    output->firstPath = func_001e7ce0(config->firstCount - 1, 0x40);
    output->secondPath = func_001e7ce0(config->firstCount - 1, 0x40);
    output->matrix = RwMatrixCreate();
    output->value = (s16)config->value;
}
#pragma pop
#pragma opt_dead_assignments reset

// FUN_001E9A90. Release a field runtime object's owned resources.
void func_001e9a90(void* workData)
{
    RuntimeWork* work;

    work = (RuntimeWork*)workData;
    func_004c3880(work->next);
    func_001e7de0((RuntimePathWork*)work->renderData);
    func_001e7de0((RuntimePathWork*)work->childTask);
    RwFree(work->phase);
}

/* measured: func_001e9af0 (P4 sibling effAfterRebuildTrailMesh) needs these settings together. */
/* measured: func_001e9af0 edits 890 -> 0 with opt_lifetimes on + opt_loop_invariants on (tools/pragma_search.py), the ring base loaded into a `ring` local before the scaled ring index, and the colour tail written as `colors[index - 1]` rather than through a cursor. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
// FUN_001E9AF0
void func_001e9af0(void* work, RpGeometry** geometry)
{
    RuntimeInterpolation* queue = work;
    RwV3d* cameraPosition;
    RwV3d* controlEnd;
    RwV3d* controlStart;
    s32 index;
    s32 firstOffset;
    s32 secondIndex;
    RwRGBA* colorCursor;
    s32 sampleIndex;
    RwRGBA* colors;
    RwV3d* vertexCursor;
    s32 countOrAddress;
    u32 cachedSection;
    RwV3d* outputVertex;
    RwV3d* vectorCursor;
    RwV3d* vertexBase;
    RwV3d* ring;
    f32 blend;
    f32 weight;
    f32 sampleFraction;
    f32 sampleStep;
    f32 halfWidth;
    f32 fraction;
    u32 section;
    RwV3d toCamera;
    RwV3d cur;
    RwV3d prev;
    RwV3d tangent;
    RwV3d sideOffset;
    RwV3d first;
    RwV3d last;
    RwSphere bound;
    RwV3d ctrl[4];

    RpGeometryLock(*geometry, 0x1a);
    if ((queue->flags & 1) != 0 || (~queue->flags & 2) != 0)
    {
        switch (queue->mode)
        {
        case 0:
        {
            s32 i;
            RwRGBA* col;

            col = (*geometry)->preLitLum;
            for (i = 0; i < queue->config->sectionCount;)
            {
                if (queue->config->sectionCount - 1 < 1)
                {
                    K_Assert("eff_after.c", 0x3d4);
                }
                if (i == 0)
                {
                    fraction = (f32)i / (f32)(queue->config->sectionCount - 1);
                }
                else
                {
                    fraction = ((f32)i - 0.5f) / (f32)(queue->config->sectionCount - 1);
                }
                func_001ed0f0(work, 0, fraction, col);
                i++;
                col += 2;
            }
            func_001ed0f0(work, 0, 1.0f, col);
            col = (*geometry)->preLitLum + 1;
            for (i = 0; i < queue->config->sectionCount;)
            {
                if (queue->config->sectionCount - 1 < 1)
                {
                    K_Assert("eff_after.c", 0x3df);
                }
                fraction = (f32)i / (f32)(queue->config->sectionCount - 1);
                func_001ed0f0(work, 1, fraction, col);
                i++;
                col += 2;
            }
        }
        break;
        case 1:
        {
            colors = (*geometry)->preLitLum;
            func_001ed0f0(work, 0, 0.0f, colors);
            func_001ed0f0(work, 1, 0.0f, colors + 1);
            colors[2].r = (colors[0].r + colors[1].r) >> 1;
            colors[2].g = (colors[0].g + colors[1].g) >> 1;
            colors[2].b = (colors[0].b + colors[1].b) >> 1;
            colors[2].a = (colors[0].a + colors[1].a) >> 1;
            index = queue->config->sectionCount * 3 + 6;
            func_001ed0f0(work, 0, 1.0f, colors + (index - 3));
            func_001ed0f0(work, 1, 1.0f, colors + (index - 2));
            colors[index - 1].r = (colors[index - 3].r + colors[index - 2].r) >> 1;
            colors[index - 1].g = (colors[index - 3].g + colors[index - 2].g) >> 1;
            colors[index - 1].b = (colors[index - 3].b + colors[index - 2].b) >> 1;
            colors[index - 1].a = (colors[index - 3].a + colors[index - 2].a) >> 1;
            blend = 0.5f + (f32)queue->config->sectionCount;
            sampleStep = 1.0f / blend;
            colorCursor = colors + 3;
            sampleFraction = 0.5f / blend;
            for (countOrAddress = 0; countOrAddress < queue->config->sectionCount;)
            {
                func_001ed0f0(work, 0, sampleFraction, colorCursor++);
                func_001ed0f0(work, 1, sampleFraction, colorCursor++);
                colorCursor++;
                countOrAddress++;
                sampleFraction += sampleStep;
            }
            {
                s32 j;
                RwRGBA* c;

                c = colors + 5;
                for (j = 0; j < queue->config->sectionCount;)
                {
                    c->r = (c[2].r + (c[1].r + (c[-2].r + c[-1].r))) >> 2;
                    c->g = (c[2].g + (c[1].g + (c[-2].g + c[-1].g))) >> 2;
                    c->b = (c[2].b + (c[1].b + (c[-2].b + c[-1].b))) >> 2;
                    c->a = (c[2].a + (c[1].a + (c[-2].a + c[-1].a))) >> 2;
                    j++;
                    c += 3;
                }
            }
        }
        break;

        case 2:
        {
            s32 i;
            s32 k;
            RwRGBA* col;
            RwRGBA* cur;
            s32 lim;
            f32 den;
            f32 step;
            f32 t;

            col = (*geometry)->preLitLum;
            func_001ed0f0(work, 1, 0.0f, col);
            func_001ed0f0(work, 1, 0.0f, col + 1);
            lim = queue->config->sectionCount * 3 + 6;
            func_001ed0f0(work, 1, 1.0f, col + (lim - 3));
            func_001ed0f0(work, 1, 1.0f, col + (lim - 2));
            den = 0.5f + (f32)queue->config->sectionCount;
            step = 1.0f / den;
            cur = col + 3;
            t = 0.5f / den;
            for (i = 0; i < queue->config->sectionCount;)
            {
                func_001ed0f0(work, 1, t, cur++);
                func_001ed0f0(work, 1, t, cur++);
                cur++;
                i++;
                t += step;
            }
            func_001ed0f0(work, 0, 0.0f, col + 2);
            func_001ed0f0(work, 0, 1.0f, col + (lim - 1));
            step = 1.0f / (f32)den;
            t = step;
            col += 5;
            for (k = 0; k < queue->config->sectionCount;)
            {
                func_001ed0f0(work, 0, t, col);
                k++;
                t += step;
                col += 3;
            }
        }
        }
        queue->flags = queue->flags | 2;
    }
    if (queue->count < 2)
    {
        switch (queue->mode)
        {
        case 0:
        {
            RwV3d* end;

            vertexCursor = (*geometry)->morphTarget->verts;
            end = vertexCursor + (*geometry)->numVertices;
            for (countOrAddress = 0; countOrAddress < queue->config->sectionCount + 1;)
            {
                if (end == vertexCursor)
                {
                    K_Assert("eff_after.c", 0x43f);
                }
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                countOrAddress++;
                vertexCursor += 2;
            }
            vertexCursor = (*geometry)->morphTarget->verts + 1;
            for (countOrAddress = 0; countOrAddress < queue->config->sectionCount;)
            {
                if (end == vertexCursor)
                {
                    K_Assert("eff_after.c", 0x449);
                }
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                countOrAddress++;
                vertexCursor += 2;
            }
        }
        break;
        case 1:
        {
            countOrAddress = queue->config->sectionCount * 3 + 6;
            vertexCursor = (*geometry)->morphTarget->verts;
            for (index = 0; index < countOrAddress;)
            {
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                index++;
                vertexCursor++;
            }
        }
        break;
        case 2:
        {
            countOrAddress = queue->config->sectionCount * 3 + 6;
            vertexCursor = (*geometry)->morphTarget->verts;
            for (index = 0; index < countOrAddress;)
            {
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                index++;
                vertexCursor++;
            }
        }
        }
    }
    else
    {
        switch (queue->mode)
        {
        case 0:
        {
            RwV3d* out;
            u32 cache;
            s32 side;
            s32 jj;
            RwV3d* base;
            RwV3d* lim;
            s32 span;
            s32 ia;
            s32 ib;
            RwV3d* pa;
            RwV3d* pb;
            RwV3d* ring;
            f32 s;

            base = (*geometry)->morphTarget->verts;
            lim = base + (*geometry)->numVertices;
            for (side = 0; side < 2;)
            {
                out = base + side;
                cache = 0xffffffff;
                switch (side)
                {
                case 0:
                    span = queue->config->sectionCount;
                    break;
                case 1:
                    span = queue->config->sectionCount - 1;
                    break;
                }
                for (jj = 0; jj < span;)
                {
                    if (queue->config->sectionCount - 1 < 1)
                    {
                        K_Assert("eff_after.c", 0x483);
                    }
                    if (side == 0)
                    {
                        if (jj == 0)
                        {
                            func_001e7f90(work, (f32)jj / (f32)(queue->config->sectionCount - 1), &section, &fraction);
                        }
                        else
                        {
                            func_001e7f90(work, ((f32)jj - 0.5f) / (f32)(queue->config->sectionCount - 1), &section, &fraction);
                        }
                    }
                    else
                    {
                        func_001e7f90(work, (f32)jj / (f32)(queue->config->sectionCount - 1), &section, &fraction);
                    }
                    if (section != cache)
                    {
                        cache = section;
                        ia = (queue->writeIndex - 1) - section;
                        if (ia < 0)
                        {
                            ia = ia + queue->count;
                        }
                        ib = (queue->writeIndex - 1) - (section + 1);
                        if (ib < 0)
                        {
                            ib = ib + queue->count;
                        }
                        ring = queue->vectors[side];
                        pa = &ring[ia];
                        ctrl[0] = *pa;
                        pb = &queue->offsets[side][0][ia];
                        ctrl[1].x = pa->x - pb->x;
                        ctrl[1].y = pa->y - pb->y;
                        ctrl[1].z = pa->z - pb->z;
                        pa = &queue->offsets[side][1][ia];
                        pb = &ring[ib];
                        ctrl[2].x = pb->x + pa->x;
                        ctrl[2].y = pb->y + pa->y;
                        ctrl[2].z = pb->z + pa->z;
                        ctrl[3] = *pb;
                    }
                    s = 1.0f - fraction;
                    if (!(out < lim))
                    {
                        K_Assert("eff_after.c", 0x4a0);
                    }
                    out->x = ctrl[0].x * s * s * s + 3.0f * ctrl[1].x * fraction * s * s + 3.0f * ctrl[2].x * fraction * fraction * s + ctrl[3].x * fraction * fraction * fraction;
                    out->y = ctrl[0].y * s * s * s + 3.0f * ctrl[1].y * fraction * s * s + 3.0f * ctrl[2].y * fraction * fraction * s + ctrl[3].y * fraction * fraction * fraction;
                    out->z = ctrl[0].z * s * s * s + 3.0f * ctrl[1].z * fraction * s * s + 3.0f * ctrl[2].z * fraction * fraction * s + ctrl[3].z * fraction * fraction * fraction;
                    jj++;
                    out = out + 2;
                }
                jj = queue->writeIndex - queue->count;
                if (jj < 0)
                {
                    jj = jj + queue->count;
                }
                if (out >= lim)
                {
                    K_Assert("eff_after.c", 0x4b1);
                }
                pb = &queue->vectors[side][jj];
                *out = *pb;
                if (queue->count < queue->config->capacity)
                {
                    section = 0;
                }
                else
                {
                    section = queue->writeIndex;
                }
                side++;
            }
        }
        break;
        case 1:
        {
            countOrAddress = queue->config->sectionCount * 3 + 6;
            vertexCursor = (*geometry)->morphTarget->verts;
            for (index = 0; index < countOrAddress;)
            {
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                index++;
                vertexCursor++;
            }
            vertexBase = (*geometry)->morphTarget->verts;
            countOrAddress = queue->writeIndex - 1;
            if (countOrAddress < 0)
            {
                countOrAddress = countOrAddress + queue->count;
            }
            vectorCursor = &queue->vectors[0][countOrAddress];
            vertexBase[0] = *vectorCursor;
            vectorCursor = &queue->vectors[1][countOrAddress];
            vertexBase[1] = *vectorCursor;
            vertexBase[2].x = vertexBase[0].x + vertexBase[1].x;
            vertexBase[2].y = vertexBase[0].y + vertexBase[1].y;
            vertexBase[2].z = vertexBase[0].z + vertexBase[1].z;
            vertexBase[2].x = vertexBase[2].x * 0.5f;
            vertexBase[2].y = vertexBase[2].y * 0.5f;
            vertexBase[2].z = vertexBase[2].z * 0.5f;
            countOrAddress = queue->config->sectionCount * 3 + 6;
            index = queue->writeIndex - queue->count;
            if (index < 0)
            {
                index = index + queue->count;
            }
            vertexBase[countOrAddress - 3] = queue->vectors[0][index];
            vertexBase[countOrAddress - 2] = queue->vectors[1][index];
            vertexBase[countOrAddress - 1].x = vertexBase[countOrAddress - 3].x + vertexBase[countOrAddress - 2].x;
            vertexBase[countOrAddress - 1].y = vertexBase[countOrAddress - 3].y + vertexBase[countOrAddress - 2].y;
            vertexBase[countOrAddress - 1].z = vertexBase[countOrAddress - 3].z + vertexBase[countOrAddress - 2].z;
            vertexBase[countOrAddress - 1].x = vertexBase[countOrAddress - 1].x * 0.5f;
            vertexBase[countOrAddress - 1].y = vertexBase[countOrAddress - 1].y * 0.5f;
            vertexBase[countOrAddress - 1].z = vertexBase[countOrAddress - 1].z * 0.5f;
            vertexBase = (*geometry)->morphTarget->verts;
            blend = (f32)queue->config->sectionCount + 0.5f;
            sampleStep = 1.0f / blend;
            for (index = 0; index < 2; index = index + 1)
            {
                switch (index)
                {
                case 0:
                    outputVertex = vertexBase + 3;
                    break;
                case 1:
                    outputVertex = vertexBase + 4;
                    break;
                }
                sampleFraction = 0.5f / blend;
                cachedSection = 0xffffffff;
                for (sampleIndex = 0; sampleIndex < queue->config->sectionCount;)
                {
                    func_001e7f90(work, sampleFraction, &section, &fraction);
                    if (section != cachedSection)
                    {
                        cachedSection = section;
                        firstOffset = (queue->writeIndex - 1) - section;
                        if (firstOffset < 0)
                        {
                            firstOffset = firstOffset + queue->count;
                        }
                        secondIndex = (queue->writeIndex - 1) - (section + 1);
                        if (secondIndex < 0)
                        {
                            secondIndex = secondIndex + queue->count;
                        }
                        ring = queue->vectors[index];
                        vectorCursor = &ring[firstOffset];
                        ctrl[0] = *vectorCursor;
                        controlStart = &queue->offsets[index][0][firstOffset];
                        ctrl[1].x = vectorCursor->x - controlStart->x;
                        ctrl[1].y = vectorCursor->y - controlStart->y;
                        ctrl[1].z = vectorCursor->z - controlStart->z;
                        vectorCursor = &queue->offsets[index][1][firstOffset];
                        controlStart = &ring[secondIndex];
                        ctrl[2].x = controlStart->x + vectorCursor->x;
                        ctrl[2].y = controlStart->y + vectorCursor->y;
                        ctrl[2].z = controlStart->z + vectorCursor->z;
                        ctrl[3] = *controlStart;
                    }
                    weight = 1.0f - fraction;
                    outputVertex->x = ctrl[0].x * weight * weight * weight + 3.0f * ctrl[1].x * fraction * weight * weight + 3.0f * ctrl[2].x * fraction * fraction * weight + ctrl[3].x * fraction * fraction * fraction;
                    outputVertex->y = ctrl[0].y * weight * weight * weight + 3.0f * ctrl[1].y * fraction * weight * weight + 3.0f * ctrl[2].y * fraction * fraction * weight + ctrl[3].y * fraction * fraction * fraction;
                    outputVertex->z = ctrl[0].z * weight * weight * weight + 3.0f * ctrl[1].z * fraction * weight * weight + 3.0f * ctrl[2].z * fraction * fraction * weight + ctrl[3].z * fraction * fraction * fraction;
                    sampleFraction = sampleFraction + sampleStep;
                    sampleIndex++;
                    outputVertex = outputVertex + 3;
                }
                outputVertex = vertexBase + 5;
                for (sampleIndex = 0; sampleIndex < queue->config->sectionCount;)
                {
                    outputVertex->x = outputVertex[-2].x + outputVertex[-1].x;
                    outputVertex->y = outputVertex[-2].y + outputVertex[-1].y;
                    outputVertex->z = outputVertex[-2].z + outputVertex[-1].z;
                    outputVertex->x = outputVertex->x + outputVertex[1].x;
                    outputVertex->y = outputVertex->y + outputVertex[1].y;
                    outputVertex->z = outputVertex->z + outputVertex[1].z;
                    outputVertex->x = outputVertex->x + outputVertex[2].x;
                    outputVertex->y = outputVertex->y + outputVertex[2].y;
                    outputVertex->z = outputVertex->z + outputVertex[2].z;
                    outputVertex->x = outputVertex->x * 0.25f;
                    outputVertex->y = outputVertex->y * 0.25f;
                    outputVertex->z = outputVertex->z * 0.25f;
                    sampleIndex++;
                    outputVertex = outputVertex + 3;
                }
            }
        }
        break;
        case 2:
        {
            halfWidth = queue->config->width / 2.0f;
            cameraPosition = &((RwFrame*)((RwObject*)kwlnGetMainCamera())->parent)->modelling.pos;
            vertexBase = (*geometry)->morphTarget->verts;
            weight = 0.5f + (f32)queue->config->sectionCount;
            sampleFraction = 1.0f / weight;
            weight = 0.5f / weight;
            cachedSection = 0xffffffff;
            vectorCursor = vertexBase + 3;
            index = queue->writeIndex - 1;
            if (index < 0)
            {
                index = index + queue->count;
            }
            prev = queue->vectors[0][index];
            for (index = 0; index < queue->config->sectionCount;)
            {
                func_001e7f90(work, weight, &section, &fraction);
                if (section != cachedSection)
                {
                    cachedSection = section;
                    sampleIndex = (queue->writeIndex - 1) - section;
                    if (sampleIndex < 0)
                    {
                        sampleIndex = sampleIndex + queue->count;
                    }
                    secondIndex = (queue->writeIndex - 1) - (section + 1);
                    if (secondIndex < 0)
                    {
                        secondIndex = secondIndex + queue->count;
                    }
                    ring = queue->vectors[0];
                    controlStart = &ring[sampleIndex];
                    ctrl[0] = *controlStart;
                    controlEnd = &queue->offsets[0][0][sampleIndex];
                    ctrl[1].x = controlStart->x - controlEnd->x;
                    ctrl[1].y = controlStart->y - controlEnd->y;
                    ctrl[1].z = controlStart->z - controlEnd->z;
                    controlStart = &queue->offsets[0][1][sampleIndex];
                    controlEnd = &ring[secondIndex];
                    ctrl[2].x = controlEnd->x + controlStart->x;
                    ctrl[2].y = controlEnd->y + controlStart->y;
                    ctrl[2].z = controlEnd->z + controlStart->z;
                    ctrl[3] = *controlEnd;
                }
                blend = 1.0f - fraction;
                cur.x = ctrl[0].x * blend * blend * blend + 3.0f * ctrl[1].x * fraction * blend * blend + 3.0f * ctrl[2].x * fraction * fraction * blend + ctrl[3].x * fraction * fraction * fraction;
                cur.y = ctrl[0].y * blend * blend * blend + 3.0f * ctrl[1].y * fraction * blend * blend + 3.0f * ctrl[2].y * fraction * fraction * blend + ctrl[3].y * fraction * fraction * fraction;
                cur.z = ctrl[0].z * blend * blend * blend + 3.0f * ctrl[1].z * fraction * blend * blend + 3.0f * ctrl[2].z * fraction * fraction * blend + ctrl[3].z * fraction * fraction * fraction;
                if (index == 0)
                {
                    first = cur;
                }
                toCamera.x = cameraPosition->x - cur.x;
                toCamera.y = cameraPosition->y - cur.y;
                toCamera.z = cameraPosition->z - cur.z;
                RwV3dNormalize(&toCamera, &toCamera);
                tangent.x = prev.x - cur.x;
                tangent.y = prev.y - cur.y;
                tangent.z = prev.z - cur.z;
                RwV3dNormalize(&tangent, &tangent);
                sideOffset.x = toCamera.y * tangent.z - toCamera.z * tangent.y;
                sideOffset.y = toCamera.z * tangent.x - toCamera.x * tangent.z;
                sideOffset.z = toCamera.x * tangent.y - toCamera.y * tangent.x;
                RwV3dNormalize(&sideOffset, &sideOffset);
                blend = toCamera.x * tangent.x + toCamera.y * tangent.y + toCamera.z * tangent.z;
                if (blend < 0.0f)
                {
                    blend = blend * -1.0f;
                }
                blend = blend * (blend * blend);
                blend = halfWidth * (1.0f - blend);
                sideOffset.x = sideOffset.x * blend;
                sideOffset.y = sideOffset.y * blend;
                sideOffset.z = sideOffset.z * blend;
                vectorCursor[0].x = cur.x + sideOffset.x;
                vectorCursor[0].y = cur.y + sideOffset.y;
                vectorCursor[0].z = cur.z + sideOffset.z;
                vectorCursor[1].x = cur.x - sideOffset.x;
                vectorCursor[1].y = cur.y - sideOffset.y;
                vectorCursor[1].z = cur.z - sideOffset.z;
                vectorCursor += 3;
                prev = cur;
                weight = weight + sampleFraction;
                index++;
            }
            sampleIndex = queue->config->sectionCount * 3 + 6;
            vectorCursor = vertexBase + (sampleIndex - 3);
            index = queue->writeIndex - queue->count;
            if (index < 0)
            {
                index = index + queue->count;
            }
            controlEnd = &queue->vectors[0][index];
            cur = *controlEnd;
            toCamera.x = cameraPosition->x - cur.x;
            toCamera.y = cameraPosition->y - cur.y;
            toCamera.z = cameraPosition->z - cur.z;
            RwV3dNormalize(&toCamera, &toCamera);
            tangent.x = prev.x - cur.x;
            tangent.y = prev.y - cur.y;
            tangent.z = prev.z - cur.z;
            RwV3dNormalize(&tangent, &tangent);
            sideOffset.x = toCamera.y * tangent.z - toCamera.z * tangent.y;
            sideOffset.y = toCamera.z * tangent.x - toCamera.x * tangent.z;
            sideOffset.z = toCamera.x * tangent.y - toCamera.y * tangent.x;
            RwV3dNormalize(&sideOffset, &sideOffset);
            weight = toCamera.x * tangent.x + toCamera.y * tangent.y + toCamera.z * tangent.z;
            if (weight < 0.0f)
            {
                weight = weight * -1.0f;
            }
            weight = weight * (weight * weight);
            weight = halfWidth * (1.0f - weight);
            sideOffset.x = sideOffset.x * weight;
            sideOffset.y = sideOffset.y * weight;
            sideOffset.z = sideOffset.z * weight;
            vectorCursor[0].x = cur.x + sideOffset.x;
            vectorCursor[0].y = cur.y + sideOffset.y;
            vectorCursor[0].z = cur.z + sideOffset.z;
            vectorCursor[1].x = cur.x - sideOffset.x;
            vectorCursor[1].y = cur.y - sideOffset.y;
            vectorCursor[1].z = cur.z - sideOffset.z;
            vertexBase[sampleIndex - 1].x = vertexBase[sampleIndex - 3].x + vertexBase[sampleIndex - 2].x;
            vertexBase[sampleIndex - 1].y = vertexBase[sampleIndex - 3].y + vertexBase[sampleIndex - 2].y;
            vertexBase[sampleIndex - 1].z = vertexBase[sampleIndex - 3].z + vertexBase[sampleIndex - 2].z;
            vertexBase[sampleIndex - 1].x = vertexBase[sampleIndex - 1].x * 0.5f;
            vertexBase[sampleIndex - 1].y = vertexBase[sampleIndex - 1].y * 0.5f;
            vertexBase[sampleIndex - 1].z = vertexBase[sampleIndex - 1].z * 0.5f;
            index = queue->writeIndex - 1;
            if (index < 0)
            {
                index = index + queue->count;
            }
            vectorCursor = &queue->vectors[0][index];
            last = *vectorCursor;
            toCamera.x = cameraPosition->x - last.x;
            toCamera.y = cameraPosition->y - last.y;
            toCamera.z = cameraPosition->z - last.z;
            RwV3dNormalize(&toCamera, &toCamera);
            tangent.x = last.x - first.x;
            tangent.y = last.y - first.y;
            tangent.z = last.z - first.z;
            RwV3dNormalize(&tangent, &tangent);
            sideOffset.x = toCamera.y * tangent.z - toCamera.z * tangent.y;
            sideOffset.y = toCamera.z * tangent.x - toCamera.x * tangent.z;
            sideOffset.z = toCamera.x * tangent.y - toCamera.y * tangent.x;
            RwV3dNormalize(&sideOffset, &sideOffset);
            weight = toCamera.x * tangent.x + toCamera.y * tangent.y + toCamera.z * tangent.z;
            if (weight < 0.0f)
            {
                weight = weight * -1.0f;
            }
            weight = weight * (weight * weight);
            halfWidth = halfWidth * (1.0f - weight);
            sideOffset.x = sideOffset.x * halfWidth;
            sideOffset.y = sideOffset.y * halfWidth;
            sideOffset.z = sideOffset.z * halfWidth;
            vertexBase[0].x = last.x + sideOffset.x;
            vertexBase[0].y = last.y + sideOffset.y;
            vertexBase[0].z = last.z + sideOffset.z;
            vertexBase[1].x = last.x - sideOffset.x;
            vertexBase[1].y = last.y - sideOffset.y;
            vertexBase[1].z = last.z - sideOffset.z;
            vertexBase[2].x = vertexBase[0].x + vertexBase[1].x;
            vertexBase[2].y = vertexBase[0].y + vertexBase[1].y;
            vertexBase[2].z = vertexBase[0].z + vertexBase[1].z;
            vertexBase[2].x = vertexBase[2].x * 0.5f;
            vertexBase[2].y = vertexBase[2].y * 0.5f;
            vertexBase[2].z = vertexBase[2].z * 0.5f;
            vertexBase = vertexBase + 5;
            for (countOrAddress = 0; countOrAddress < queue->config->sectionCount;)
            {
                vertexBase->x = vertexBase[-2].x + vertexBase[-1].x;
                vertexBase->y = vertexBase[-2].y + vertexBase[-1].y;
                vertexBase->z = vertexBase[-2].z + vertexBase[-1].z;
                vertexBase->x = vertexBase->x + vertexBase[1].x;
                vertexBase->y = vertexBase->y + vertexBase[1].y;
                vertexBase->z = vertexBase->z + vertexBase[1].z;
                vertexBase->x = vertexBase->x + vertexBase[2].x;
                vertexBase->y = vertexBase->y + vertexBase[2].y;
                vertexBase->z = vertexBase->z + vertexBase[2].z;
                vertexBase->x = vertexBase->x * 0.25f;
                vertexBase->y = vertexBase->y * 0.25f;
                vertexBase->z = vertexBase->z * 0.25f;
                countOrAddress++;
                vertexBase = vertexBase + 3;
            }
        }
        }
    }
    RpGeometryUnlock(*geometry);
    (*geometry)->lockedSinceLastInst = (*geometry)->lockedSinceLastInst | 1;
    bound.center.x = 0.0f;
    bound.center.y = 0.0f;
    bound.center.z = 0.0f;
    bound.radius = 1000000000;
    (*geometry)->morphTarget->boundingSphere = bound;
}
#pragma pop

// FUN_001EB920. Append a position-normal sample and refresh queue state.
void func_001eb920(void* data, const RwV3d* position, const RwV3d* normal)
{
    typedef struct RuntimeSampleConfig
    {
        u8 reserved0[8];
        s32 capacity; // 0x08
    } RuntimeSampleConfig;
    typedef struct RuntimeSampleQueue
    {
        RuntimeSampleConfig* config;
        u32 reserved;
        s32 count;
        s32 writeIndex;
        RwV3d* positions;
        RwV3d* normals;
    } RuntimeSampleQueue;

    RuntimeSampleQueue* queue;
    s32 index;

    queue = data;
    index = queue->writeIndex;
    queue->positions[index] = *position;
    queue->normals[index] = *normal;

    if (queue->count < queue->config->capacity)
    {
        queue->count++;
    }
    queue->writeIndex++;
    queue->writeIndex %= queue->config->capacity;

    switch (queue->count)
    {
    case 0:
        K_Assert("eff_after.c", 0x5be);
        break;
    case 1:
        break;
    case 2:
        func_001ebd80((RuntimeSurfaceQueue*)queue, 0);
        break;
    default:
        func_001ebd80((RuntimeSurfaceQueue*)queue, 1);
        func_001ebd80((RuntimeSurfaceQueue*)queue, 0);
        break;
    }
}

// FUN_001EBA50
void effAfterResetCommand(RuntimeResetWork* work)
{
    work->value = work->completedFlags;
    work->flags = 0;
    func_001ed0b0(work->work);
}

#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on /* measured: effAfterRunCommands nd 4 -> 0 together with opt_pulloutconstants off */
#pragma opt_pulloutconstants off
// FUN_001EBA80 NONMATCHING
void effAfterRunCommands(RuntimeCommandWork* work, u32* unused)
{
    // Residual: 72 edits (152 instructions against retail's 191). The 32-bit duration of the six-byte record is read as
    // two halfwords and combined in registers. Retail tests bit 1 of the field's address and, when the field is not word
    // aligned, stores the two halfwords into a stack word and loads that word back; the 0-edit spelling was that test plus
    // `union { u32 value; u16 halves[2]; } duration` filled through `halves` and read through `value` (an untagged width
    // overlay that this body does not keep).
    u16* cursor;
    u32 duration;
    RuntimeWork* target;
    s32 stop;

    cursor = work->cursor;
    stop = 0;
    do
    {
        switch (*cursor)
        {
        case 0:
            stop = 1;
            break;
        case 1:
            if ((~work->flags & 1) != 0)
            {
                duration = cursor[1] | ((u32)cursor[2] << 16);
                work->flags |= 1;
                work->elapsed = 0;
            }
            else
            {
                work->elapsed++;
            }
            duration = cursor[1] | ((u32)cursor[2] << 16);
            stop = 1;
            if (work->elapsed >= duration)
            {
                cursor += 3;
                work->flags &= ~1;
                stop = 0;
            }
            break;
        case 0x100:
            work->flags |= 2;
            cursor++;
            break;
        case 0x101:
            work->flags &= ~2;
            cursor++;
            break;
        case 0x102:
            target = work->target;
            target->completedFlags = 0;
            target->state = 0;
            cursor++;
            break;
        case 0x200:
            switch (work->delay)
            {
            case 0:
                if (work->duration != 0)
                {
                    func_001ed080((f32)work->duration / 30.0f, work->target);
                }
                break;
            }
            cursor++;
            break;
        case 0x201:
            work->delay = (s16)cursor[1];
            cursor += 2;
            break;
        case 0x202:
            duration = cursor[1] | ((u32)cursor[2] << 16);
            work->duration = duration;
            cursor += 3;
            break;
        case 0x400:
            work->flags |= 8;
            cursor++;
            break;
        }
    } while (!stop);
    work->cursor = cursor;
}
#pragma pop

// FUN_001EBD80. Build the four offset rings (position/normal, this and the following section) of one ribbon section.
void func_001ebd80(RuntimeSurfaceQueue* queue, s32 section)
{
    RwV3d acc;
    RwV3d dir;
    f32 widths[2];
    f32 alphas[2];
    f32 mid0;
    f32 w0;
    f32 w1;
    f32 a1;
    f32 a0;
    f32 prev0;
    f32 next0;
    f32 scale;
    f32 term;
    f32 scale2;
    f32 mid1;
    f32 next1;
    f32 prev1;
    f32 *pw;
    s32 sel;
    s32 following;

    widths[0] = queue->config->param->width[0];
    alphas[0] = queue->config->param->alpha[0];
    widths[1] = queue->config->param->width[1];
    alphas[1] = queue->config->param->alpha[1];
    sel = !(func_001ecd90(queue, section, 0) > func_001ecd90(queue, section, 1));
    if (queue->count == 2) {
        mid0 = queue->config->param->headMid;
        next0 = queue->config->param->headNext;
        prev0 = 0.0f;
    } else if (section == 0) {
        mid0 = queue->config->param->headMid;
        next0 = queue->config->param->headNext;
        prev0 = 0.0f;
    } else {
        mid0 = queue->config->param->mid[0];
        next0 = queue->config->param->mid[2];
        prev0 = queue->config->param->mid[1];
    }

    /* This section, position side. */
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    pw = &widths[sel & 1];
    w0 = *pw;
    scale = w0 * func_001ecd90(queue, section, 0);
    pw = &alphas[sel & 1];
    a0 = *pw;
    term = a0 * func_001ecec0(queue, section);
    scale = scale + term;
    func_001e8360(queue, section, 0, &dir);
    dir.x *= mid0;
    dir.y *= mid0;
    dir.z *= mid0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x151);
    }
    if (section == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - section;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = queue->cursor - section;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[0][ib].x - queue->vectors[0][ia].x;
        dir.y = queue->vectors[0][ib].y - queue->vectors[0][ia].y;
        dir.z = queue->vectors[0][ib].z - queue->vectors[0][ia].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= prev0;
    dir.y *= prev0;
    dir.z *= prev0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x13A);
    }
    if (section == queue->count - 1) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - section;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = -2 - section + queue->cursor;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[0][ia].x - queue->vectors[0][ib].x;
        dir.y = queue->vectors[0][ia].y - queue->vectors[0][ib].y;
        dir.z = queue->vectors[0][ia].z - queue->vectors[0][ib].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= next0;
    dir.y *= next0;
    dir.z *= next0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    RwV3dNormalize(&acc, &acc);
    acc.x *= scale;
    acc.y *= scale;
    acc.z *= scale;
    {
        s32 ia = queue->cursor - 1 - section;

        if (ia < 0) {
            ia += queue->count;
        }
        queue->offsets[0][0][ia] = acc;
    }

    /* This section, normal side. */
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    pw = &widths[(sel + 1) & 1];
    w1 = *pw;
    scale = w1 * func_001ecd90(queue, section, 1);
    pw = &alphas[(sel + 1) & 1];
    a1 = *pw;
    term = a1 * func_001ecec0(queue, section);
    scale = scale + term;
    func_001e8360(queue, section, 1, &dir);
    dir.x *= mid0;
    dir.y *= mid0;
    dir.z *= mid0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x151);
    }
    if (section == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - section;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = queue->cursor - section;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[1][ib].x - queue->vectors[1][ia].x;
        dir.y = queue->vectors[1][ib].y - queue->vectors[1][ia].y;
        dir.z = queue->vectors[1][ib].z - queue->vectors[1][ia].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= prev0;
    dir.y *= prev0;
    dir.z *= prev0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x13A);
    }
    if (section == queue->count - 1) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - section;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = -2 - section + queue->cursor;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[1][ia].x - queue->vectors[1][ib].x;
        dir.y = queue->vectors[1][ia].y - queue->vectors[1][ib].y;
        dir.z = queue->vectors[1][ia].z - queue->vectors[1][ib].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= next0;
    dir.y *= next0;
    dir.z *= next0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    RwV3dNormalize(&acc, &acc);
    acc.x *= scale;
    acc.y *= scale;
    acc.z *= scale;
    {
        s32 ia = queue->cursor - 1 - section;

        if (ia < 0) {
            ia += queue->count;
        }
        queue->offsets[1][0][ia] = acc;
    }

    if (queue->count == 2 || (queue->count == 3 && section == 1)) {
        mid1 = queue->config->param->tailMid;
        next1 = 0.0f;
        prev1 = queue->config->param->tailPrev;
    } else {
        mid1 = queue->config->param->mid[0];
        next1 = queue->config->param->mid[2];
        prev1 = queue->config->param->mid[1];
    }

    /* Following section, position side. */
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    following = section + 1;
    w0 *= func_001ecd90(queue, section, 0);
    term = a0 * func_001ecec0(queue, section);
    scale2 = w0 + term;
    func_001e8360(queue, following, 0, &dir);
    dir.x *= mid1;
    dir.y *= mid1;
    dir.z *= mid1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x151);
    }
    if (following == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - following;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = queue->cursor - following;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[0][ib].x - queue->vectors[0][ia].x;
        dir.y = queue->vectors[0][ib].y - queue->vectors[0][ia].y;
        dir.z = queue->vectors[0][ib].z - queue->vectors[0][ia].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= prev1;
    dir.y *= prev1;
    dir.z *= prev1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x13A);
    }
    if (following == queue->count - 1) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - following;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = -2 - following + queue->cursor;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[0][ia].x - queue->vectors[0][ib].x;
        dir.y = queue->vectors[0][ia].y - queue->vectors[0][ib].y;
        dir.z = queue->vectors[0][ia].z - queue->vectors[0][ib].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= next1;
    dir.y *= next1;
    dir.z *= next1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    RwV3dNormalize(&acc, &acc);
    acc.x *= scale2;
    acc.y *= scale2;
    acc.z *= scale2;
    {
        s32 ia = queue->cursor - 1 - section;

        if (ia < 0) {
            ia += queue->count;
        }
        queue->offsets[0][1][ia] = acc;
    }

    /* Following section, normal side. */
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    following = section + 1;
    scale2 = w1 * func_001ecd90(queue, section, 1);
    term = a1 * func_001ecec0(queue, section);
    scale2 = scale2 + term;
    func_001e8360(queue, following, 1, &dir);
    dir.x *= mid1;
    dir.y *= mid1;
    dir.z *= mid1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x151);
    }
    if (following == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - following;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = queue->cursor - following;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[1][ib].x - queue->vectors[1][ia].x;
        dir.y = queue->vectors[1][ib].y - queue->vectors[1][ia].y;
        dir.z = queue->vectors[1][ib].z - queue->vectors[1][ia].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= prev1;
    dir.y *= prev1;
    dir.z *= prev1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x13A);
    }
    if (following == queue->count - 1) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - following;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = -2 - following + queue->cursor;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[1][ia].x - queue->vectors[1][ib].x;
        dir.y = queue->vectors[1][ia].y - queue->vectors[1][ib].y;
        dir.z = queue->vectors[1][ia].z - queue->vectors[1][ib].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= next1;
    dir.y *= next1;
    dir.z *= next1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    RwV3dNormalize(&acc, &acc);
    acc.x *= scale2;
    acc.y *= scale2;
    acc.z *= scale2;
    {
        s32 ia = queue->cursor - 1 - section;

        if (ia < 0) {
            ia += queue->count;
        }
        queue->offsets[1][1][ia] = acc;
    }
}

// FUN_001ECD90
f32 func_001ecd90(void* data, s32 index, s32 vectorSet)
{
    typedef struct RuntimeVectorHistory
    {
        u32 reserved[2];
        s32 count;
        s32 current;
        RwV3d* vectors[2];
    } RuntimeVectorHistory;

    RuntimeVectorHistory* history;
    s32 sampleIndex;
    RwV3d delta;

    history = data;
    if (index == history->count - 1)
    {
        K_Assert("eff_after.c", 0x6fb);
    }

    sampleIndex = (-2 - index) + history->current;
    if (sampleIndex < 0)
    {
        sampleIndex += history->count;
    }
    delta = history->vectors[vectorSet][sampleIndex];
    sampleIndex = (history->current - 1) - index;
    if (sampleIndex < 0)
    {
        sampleIndex += history->count;
    }
    delta.x -= history->vectors[vectorSet][sampleIndex].x;
    delta.y -= history->vectors[vectorSet][sampleIndex].y;
    delta.z -= history->vectors[vectorSet][sampleIndex].z;
    return RwV3dLength(&delta);
}

// FUN_001ECEC0. Measure the bend between adjacent sampled directions.
f32 func_001ecec0(void* data, s32 index)
{
    typedef struct RuntimeVectorHistory
    {
        u32 reserved[2];
        s32 count;
        s32 current;
        RwV3d* positions;
        RwV3d* normals;
    } RuntimeVectorHistory;

    RuntimeVectorHistory* history;
    s32 sampleIndex;
    RwV3d first;
    RwV3d second;

    history = data;
    if (index == history->count - 1)
    {
        K_Assert("eff_after.c", 0x70c);
    }

    sampleIndex = (history->current - 1) - index;
    if (sampleIndex < 0)
    {
        sampleIndex += history->count;
    }
    first = history->normals[sampleIndex];
    first.x -= history->positions[sampleIndex].x;
    first.y -= history->positions[sampleIndex].y;
    first.z -= history->positions[sampleIndex].z;
    RwV3dNormalize(&first, &first);

    sampleIndex = (-2 - index) + history->current;
    if (sampleIndex < 0)
    {
        sampleIndex += history->count;
    }
    second = history->normals[sampleIndex];
    second.x -= history->positions[sampleIndex].x;
    second.y -= history->positions[sampleIndex].y;
    second.z -= history->positions[sampleIndex].z;
    RwV3dNormalize(&second, &second);

    return (1.0f - (first.x * second.x + first.y * second.y + first.z * second.z)) / 2.0f;
}

// FUN_001ED080. Initialize the field interpolation target.
void func_001ed080(f32 value, RuntimeWork* work)
{
    RuntimeInterpolation* interp = (RuntimeInterpolation*)work;

    interp->phase = 0;
    interp->from = interp->time;
    interp->to = value;
    interp->flags |= 1;
}

// FUN_001ED0B0. Reset field interpolation state.
void func_001ed0b0(RuntimeWork* work)
{
    RuntimeInterpolation* interp = (RuntimeInterpolation*)work;

    interp->flags = 0;
    interp->time = 0.0f;
    interp->count = 0;
    interp->writeIndex = 0;
}

// Accumulate field interpolation time.
// FUN_001ED0D0
void func_001ed0d0(RuntimeInterpolation* work, const f32* delta)
{
    work->time += *delta;
}

// Interpolate one path color pair with the active fade.
// FUN_001ED0F0
void func_001ed0f0(const RuntimeWork* work, s32 channel, f32 amount, RwRGBA* output)
{
    const RuntimeInterpolation* interp = (const RuntimeInterpolation*)work;
    const u8* colors[2] = {0};
    f32 inverseAmount;
    f32 duration;
    f32 fade;

    colors[0] = interp->config->material->pairs[channel].color[0];
    colors[1] = interp->config->material->pairs[channel].color[1];
    inverseAmount = 1.0f - amount;

    if ((interp->flags & 1) != 0)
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
    u8 reserved0[8];
    u32 firstCount;  // 0x08
    u32 secondCount; // 0x0c
    u32 value;       // 0x10
} RuntimePathParams;
// Field path object (see func_001e9920); only the part func_001ed8a0 reads
typedef struct RuntimePathHeader
{
    const RuntimePathParams* params; // 0x00
    u8 reserved04[0x44];
    s16 type;                        // 0x48
} RuntimePathHeader;
// FUN_001ED8A0. Clear generated colors, vertices, and render bounds.
void func_001ed8a0(void* work, void* renderData)
{
    RuntimePathHeader* path;
    RpGeometry* render;
    RwV3d* vertices;
    s32 colorIndex;
    RwRGBA* colors;
    RwSphere bounds;
    s32 count;
    s32 i;
    s16 type;

    render = (RpGeometry*)renderData;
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
s32 Vpad_HasEntries(void* workData)
{
    RuntimeWork* work;

    work = (RuntimeWork*)workData;
    return *(u16*)work->requestFlags != 0;
}

// FUN_001EDA00. Build and register a field render object.
void* func_001eda00(void* work, void* value)
{
    RuntimeWork* initial;
    RuntimeWork* object;

    if (datGetFlag(0x1400) != 0)
    {
        return NULL;
    }
    initial = func_001ee2e0(work);
    initial->owner = value;
    object = func_001eeb90(initial);
    AfPackListAppend(object);
    func_001eee40(object);
    return object;
}

#pragma push
#pragma opt_loop_invariants on /* measured: Vpad_RefreshSelection nd 8 -> 0 (the scaled entry index is formed once per iteration) */
// FUN_001EDA90
void Vpad_RefreshSelection(RuntimeWork* work)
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
        func_00318d10(((RuntimeSelectionList*)work->requestFlags)->owner,
                     ((RuntimeSelectionList*)work->requestFlags)->entries[i].first, firstMatrix);
        func_00318d10(((RuntimeSelectionList*)work->requestFlags)->owner,
                     ((RuntimeSelectionList*)work->requestFlags)->entries[i].second, secondMatrix);
        ((RuntimeSelectedPair*)work->selection)[i].first =
            firstMatrix->pos;
        ((RuntimeSelectedPair*)work->selection)[i].second =
            secondMatrix->pos;
        i++;
    }

    work->flags |= 2;
    RwMatrixDestroy(firstMatrix);
    RwMatrixDestroy(secondMatrix);
}
#pragma pop

extern void func_001e9af0(void* work, RpGeometry** geometry);

// FUN_001EDBE0. Advance a field runtime node: run each entry's commands, push its world-space sample and refresh the trail mesh.
void func_001edbe0(RuntimeListNode* node)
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
    if (node->work->owner->animSlots[0].anim.speed != 0.0f)
    {
        hasField = 1;
    }
    for (i = 0; i < node->work->count; i++)
    {
        if (hasField != 0)
        {
            effAfterRunCommands(&node->entries[i], &unused);
            if ((~node->flags & 8) != 0)
            {
                if ((node->entries[i].flags & 2) != 0)
                {
                    if ((node->entries[i].flags & 8) != 0)
                    {
                        pair = &node->pairs[i];
                        func_001eb920(&node->vertices[i], &pair->first, &pair->second);
                    }
                    else
                    {
                        matrix = RwMatrixCreate();
                        owner = node->work->owner;
                        if ((~owner->flags & 0x8000) != 0)
                        {
                            RwMatrixInvert(matrix, mdlGetMatrix(owner));
                        }
                        else
                        {
                            RwMatrixInvert(matrix, &owner->attachMat);
                        }
                        RwV3dTransformPoint(&world.first, &node->pairs[i].first, matrix);
                        RwV3dTransformPoint(&world.second, &node->pairs[i].second, matrix);
                        func_001eb920(&node->vertices[i], &world.first, &world.second);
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
        if ((node->flags & 0x10) != 0)
        {
            color = node->color;
            if (color.a == 0xFF)
            {
                color.a = 0xFE;
            }
            slot = &node->renderObjects[i];
            slot->material->color = color;
        }
        func_001ed0d0(&node->vertices[i], &delta);
        geometry = node->renderObjects[i].atomic->geometry;
        func_001e9af0(&node->vertices[i], &geometry);
    }
}

// FUN_001EDED0. Mark an active field runtime node for processing.
void Vpad_MarkDirty(RuntimeWork* work)
{
    if (AfPackIsActive((RuntimeListNode*)work) != 0)
    {
        work->flags |= 4;
    }
}

extern RwFrame* func_004cb930(RwFrame* frame);

/* Render every geometry entry with temporary render state. */
#pragma push
#pragma opt_loop_invariants on /* measured: func_001edf10 nd 9 -> 0 */
// FUN_001EDF10
void func_001edf10(RuntimeListNode* node)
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
    for (i = 0; i < ((RuntimeSelectionList*)node->work)->count; i++)
    {
        RpSkyRenderStateSet(2, (void*)0x48);
        RpSkyRenderStateSet(3, (void*)0x71801);
        frame = node->renderObjects[i].atomic->object.object.parent;
        if ((node->entries[i].flags & 8) != 0)
        {
            func_004cb930(frame);
        }
        else
        {
            Model* owner;

            func_004cb930(frame);
            owner = ((RuntimeSelectionList*)node->work)->owner;
            if ((~owner->flags & 0x8000) != 0)
            {
                RwFrameTransform(frame, mdlGetMatrix(owner), rwCOMBINEREPLACE);
            }
            else
            {
                RwFrameTransform(frame, &owner->attachMat, rwCOMBINEREPLACE);
            }
        }
        node->renderObjects[i].atomic->renderCallBack(node->renderObjects[i].atomic);
    }
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, fog);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, destBlend);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, srcBlend);
    RwRenderStateSet(rwRENDERSTATECULLMODE, cullMode);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, zWrite);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, zTest);
}
#pragma pop

// FUN_001EE1D0. Activate a field runtime node and its owner.
void Vpad_Activate(RuntimeWork* work)
{
    RuntimeWork* linked;

    if (AfPackIsActive((RuntimeListNode*)work) != 0)
    {
        work->flags |= 8;
        linked = (RuntimeWork*)work->requestFlags;
        func_001ef340(linked->owner);
    }
}

// FUN_001EE220. Reserved field-runtime hook.
void func_001ee220(void)
{
}

// FUN_001EE230. Update the render color and mark it dirty.
void Vpad_SetColor(RuntimeWork* work, const u8* color)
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
        u8 reserved[0x1c];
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
