#include "rw/rpworldTypes.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "include_asm.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_fldObject.h"
#include "Main/Battle/Data/datUnit.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/k_footstep.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffect.h"
#include "Graphics/primitive.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "libm.h"
#include "h_pad.h"
#include "rw/std/math.h"
#include "Kosaka/k_support.h"
#include "Yajima/y_misc.h"
#include "rwEngineCalls.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Kosaka/Field/k_minorIds.h"
#include "hsndIds.h"
#include "rw/rwResourceStream.h"
#include "g_flags.h"

/* FldFrameMoveWork.state. */
enum FldFrameMoverState {
    FLDFRAME_MOVER_PLAN_MOVE = 2,
    FLDFRAME_MOVER_ROTATE_FOR_MOVE = 3,
    FLDFRAME_MOVER_MOVE_FORWARD = 4,
    FLDFRAME_MOVER_WAIT = 5,
    FLDFRAME_MOVER_PLAN_TURN = 6,
    FLDFRAME_MOVER_ROTATE_IN_PLACE = 7,
};


/* RenderWare's retail globals place memFuncs at absolute offset 0x178. */
typedef void* (*KFldFrameRwCallocFunc)(u32 elemCount, u32 elemSize, u32 hint);


#define FLDFRAME_MOVER_FLAG_DRAW_POINTS 0x80000000u // Provisional name: The debug visualization is identifiable; no positive flag writer has been located.

#define COLLISCTL_SUBSTEPS 3

static RwRGBA sCollisionSphereColor = {0, 168, 168, 168}; // 0x007cc218
static RwRGBA sMoverDebugColor = {255, 0, 0, 255}; // 0x007cc21c: the collis mover's spline points have a copy of their own
static RwRGBA sDebugSphereColor = {255, 0, 0, 255};
static RwRGBA sDebugSphereColor2 = {255, 0, 0, 255}; // the second function has a copy of its own

KwlnTask* K_FldFrame_CreateCollisSphereTask(KwlnTask* parent);
void K_FldFrame_CollisSphereSetDrawEnabled(KwlnTask* collisSphereTask, u32 drawEnabled);

typedef struct FldFrameResourceCollision
{
    u8 pad_0000[8];
    void* collisionWorld;
} FldFrameResourceCollision;

extern RwSphere* func_004912b0(void* atomic);
// Output of an atomic material query: set of atomics carrying the wall material
typedef struct FldFrameTriangle
{
    u16 vertIndex[3];
    u16 matIndex;       // 0x06
} FldFrameTriangle;
typedef struct FldFrameGeometry
{
    u8 pad_0000[0x08];
    u32 flags;                 // 0x08
    u8 pad_000c[0x14];
    RpMaterial** materials;    // 0x20
    u8 pad_0024[0x08];
    FldFrameTriangle* triangles; // 0x2c
} FldFrameGeometry;
typedef struct FldFrameAtomic
{
    u8 pad_0000[0x18];
    FldFrameGeometry* geometry; // 0x18
} FldFrameAtomic;

// 44 bytes. Callback state passed through RenderWare field raycasts.
typedef struct FldFrameRaycast
{
    RwV3d* hitPointDst;          // 0x00
    u32 didHit;                  // 0x04
    RpIntersection intersection; // 0x08. t.line is the ray, type rpINTERSECTLINE
    f32 nearestFraction;         // 0x24
    void* hitObject;             // 0x28
} FldFrameRaycast;

typedef struct FldFrameAtomicQuery
{
    FldFrameAtomicOutput* output;
    RpIntersection intersection; // 0x04
    u8 pad_0020[0x10];
    void* atomic;               // 0x30
} FldFrameAtomicQuery;
typedef char FldFrameAtomicQuerySizeCheck[(sizeof(FldFrameAtomicQuery) == 0x34) ? 1 : -1];
extern s32 FldFrame_SphereSweepWorld(void* collisionWorld, const RwV3d* origin, RwV3d* vector, f32 radius);
extern s32 FldFrame_ResolveSphereMove(void* collisionWorld, const RwV3d* pos, RwV3d* translation,
                          f32 sphereCollisRadius, u16 resTypeId);
extern s32 K_FldFrame_GetMovePointCount(KwlnTask* task);
extern void* FldFrame_RaycastSector(const RwV3d* line, void* unused,
                           const void* triangle, FldFrameRaycast* raycast);
extern void* FldFrame_RaycastAtomicCallback(void* collisionWorld, FldFrameRaycast* raycast);
extern void func_00464020(void* collision, void* intersection, void* callback, void* param);
extern void func_00464120(void* collision, void* intersection, void* callback, void* context);
extern void RpClumpForAllAtomics(void* clump, void* callback, void* data);
extern RwV3d* func_004c6ca0(RwV3d* out, const RwV3d* in,
                            u32 count, const RwMatrix* matrix);


/* FldFrameMovePoint::kind: what the collision mover does at a queued point (K_FldFrame_UpdateCollisMoverTask; w4-kfld, reviewed).
 * Kinds 3, 4 and 5 stay numbers: 3 is queued by FldFrame_ResolveSphereMove for a follower the hero walks into and K_FldFrame_ClearMovePoints keeps a queue
 * whose first point is 3 or 4 (the review: the role "a queue that survives a clear" is visible, a name for it would be a guess); 4 also behaves
 * like WAIT in state 1; 5 skips the idle set-up; nothing in the tree creates 4 or 5. */
typedef enum FldFrameMovePointKind
{
    FLDFRAME_MOVEPOINT_WALK = 0, /* K_FldFrame_AddMovePoint (pathMode 0) and the pending-point copy: the mover walks to the point */
    FLDFRAME_MOVEPOINT_WAIT = 1, /* K_FldFrame_AddWaitPoint; state 5: idle animation for `duration` frames (the enemy wander code queues it with waitMin..waitMax) */
    FLDFRAME_MOVEPOINT_TURN = 2,  /* medium: K_FldFrame_AddTurnPoint (position, duration): states 6 / 7 aim at it over `duration` frames; used to look at the hero / a target */
    FLDFRAME_MOVEPOINT_PUSH = 3, // Provisional name: A push point survives a queue clear, but its gameplay purpose is uncertain.
    FLDFRAME_MOVEPOINT_PRESERVED_WAIT = 4, // Provisional name: This shares the wait path and survives a queue clear; no producer is known.
    FLDFRAME_MOVEPOINT_SKIP_MOVE_SETUP = 5, // Provisional name: This bypasses movement setup, but no producer identifies the intended action.
} FldFrameMovePointKind;
typedef struct FldFrameMovePoint
{
    u32 kind;
    RwV3d position;
    f32 duration;
    KwlnTask* drawTask;
} FldFrameMovePoint;
typedef struct FldFramePendingPoint
{
    RwV3d position;     // 0x00
    f32 duration;       // 0x0c
    u32 kind;           // 0x10
    KwlnTask* drawTask; // 0x14
} FldFramePendingPoint;
typedef char FldFramePendingPointSizeCheck[(sizeof(FldFramePendingPoint) == 0x18) ? 1 : -1];
typedef struct FldFrameMoveWork
{
    u32 state;
    u32 flags;
    u32 mode;
    ResrcModelChar* resource;
    s32 animation;
    s32 idleDelay;
    s32 pathMode;
    s32 pointCount;
    FldFrameMovePoint points[48];
    RwV3d startPosition;
    f32 currentAngle;
    f32 angleStep;
    u32 turnMode;
    u32 frame;
    RwV3d direction;
    f32 directionLength;
    RwMatrix* drawMatrix;
    s32 frameCount;
    f32 frameRemainder;
    s32 pendingPointCount;
    u8 pad_04dc[4];
    FldFramePendingPoint pendingPoints[8]; // 0x4e0
} FldFrameMoveWork;
typedef char FldFrameMoveWorkSizeCheck[(sizeof(FldFrameMoveWork) == 0x5a0) ? 1 : -1];
extern void* FUN_0048dab0(s32 count, s32 type, RwV3d* points);
extern void FUN_0048d480(void* curve, s32 mode, f32 time, RwV3d* dst, void* aux);
extern void FUN_0048da30(void* curve);
extern void K_Draw_SetPositionColor(KwlnTask* positionTask, const RwRGBA* color);
extern void K_Draw_SetPositionPos(KwlnTask* task, const RwV3d* position);
typedef struct FldFrameCollisionTriangle
{
    RwV3d normal;
    u8 pad_000c[16];
    const RwV3d* vertices[3];
} FldFrameCollisionTriangle;
/* PS2 RenderWare rpcollis.h: collision callbacks retain the distance argument
 * even when the query recomputes its own plane distance. */
typedef struct RpAtomic RpAtomic;
typedef struct RpWorld RpWorld;
typedef struct RpWorldSector RpWorldSector;
typedef struct RpCollisionTriangle
{
    RwV3d normal;
    RwV3d point;
    s32 index;
    RwV3d* vertices[3];
} RpCollisionTriangle;

/* Shared field collision state; the world and atomic producers use the same
 * parallel arrays and retain the atomic beside the intersection copy. */
typedef struct FldFrameCollisionCollector
{
    RwV3d points[64];
    RwV3d normals[64];
    f32 distances[64];
    RwV3d corrections[64];
    s32 flags[64];
    s32 mode;
    s32 count;
    s32 hitCount;
    RwV3d direction;
    RpIntersection intersection;
    RpAtomic* atomic;
} FldFrameCollisionCollector;
typedef struct FldFrameResourceSet
{
    u32 count;
    u32 pad_0004;
    void* items[64];
} FldFrameResourceSet;
typedef struct FldFrameResourceQuery
{
    void* output;
    u32 direction[6];
    u32 directionMode;
    RwV4d position;
    void* resource;
} FldFrameResourceQuery;
typedef struct FldFrameResourceTable
{
    u32 count;
    u8 pad_0004[4];
    void* items[64];
} FldFrameResourceTable;
typedef struct FldFrameMaterialWork
{
    u8 pad_0000[8];
    u32 flags;
    u8 pad_000c[0x14];
    RpMaterial** items;
    u32 itemCount;
    u8 pad_0028[4];
    RpTriangle* indices;
} FldFrameMaterialWork;
typedef struct FldFrameMaterialLink
{
    u8 pad_0000[0x18];
    FldFrameMaterialWork* work;
} FldFrameMaterialLink;
typedef struct FldFrameMaterialSet
{
    FldFrameResourceTable* table;
    u8 intersection[0x2c];
    FldFrameMaterialLink* link;
} FldFrameMaterialSet;
static const char sFldFrameMaterialName[] = "per3TrnsWall";
extern u32 FldFrame_RaycastWorld(void* collisionWorld, const RwLine* line, RwV3d* hitPointDst);
extern u32 K_FldFrame_AddPushPoint(KwlnTask* task, const RwV3d* position, f32 duration);
#include "Kosaka/k_clump.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Main/g_data.h"
#include "datCalendar.h"
#include "h_cdvd.h"
#include "h_snd.h"
#include "rw/rwplcore.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"
#include "temporary.h"
#include "Kosaka/Field/k_fldFrameTwinTypes.h"
#include "Kosaka/k_vpad.h"
#include "Kosaka/k_draw.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
void* FldFrame_SphereAtomicCallback(void* collisionWorld, void* state);
typedef void* (*KClumpCallback)(void* object, void* data);
typedef struct FldFrameRenderable
{
    u8 pad_0000[0x48];
    void (*renderCallBack)(void* object); // 0x48. RpAtomic render callback
} FldFrameRenderable;
typedef struct KClumpContainer
{
    u8 pad_0000[0x18];
    void* resources;     // 0x18
} KClumpContainer;
typedef struct KClumpResourceList
{
    u8 pad_0000[0x20];
    void** materials;     // 0x20
    u32 count;            // 0x24
} KClumpResourceList;
typedef struct FldFrameStepSoundWork
{
    FldUnit* unit; // 0x00
    u32 running;  // 0x04
    u32 timer;    // 0x08
} FldFrameStepSoundWork;
typedef struct KClumpUserDataContext
{
    char name[0x40];
    u32 count;
} KClumpUserDataContext;
extern void* func_004916d0(void* object, KClumpCallback callback, void* data);
extern void* mdlEffectFlushInLayer(void* effect, u16 layer);
extern void K_Clump_ApplyMaterialColorScale(void* atomic, f32* tint);
extern void* K_FldFrame_UpdateEplTask(KwlnTask* task);
extern s32 K_FldFrame_StartEplSlot(KwlnTask* eplTask, void* data);

/* qsort comparator: orders two nodes by their distance to the main camera (left minus right). */
// FUN_001a89c0
int K_FldFrame_CompareNodeCameraDistance(const void* leftArg, const void* rightArg)
{
    const KClumpMaterialNode* left = leftArg;
    const KClumpMaterialNode* right = rightArg;
    RwCamera* camera;
    RwMatrix* cameraMatrix;
    RwV3d leftDelta;
    RwV3d rightDelta;
    RwV3d cameraPosition;
    f32 leftDistance;
    f32 rightDistance;

    camera = kwlnGetMainCamera();
    cameraMatrix = RwFrameGetLTM(camera->object.object.parent);
    cameraPosition = cameraMatrix->pos;
    leftDelta.x = RwFrameGetLTM(((RwObjectHasFrame*)left->object)->object.parent)->pos.x - cameraPosition.x;
    leftDelta.y = RwFrameGetLTM(((RwObjectHasFrame*)left->object)->object.parent)->pos.y - cameraPosition.y;
    leftDelta.z = RwFrameGetLTM(((RwObjectHasFrame*)left->object)->object.parent)->pos.z - cameraPosition.z;
    rightDelta.x = RwFrameGetLTM(((RwObjectHasFrame*)right->object)->object.parent)->pos.x - cameraPosition.x;
    rightDelta.y = RwFrameGetLTM(((RwObjectHasFrame*)right->object)->object.parent)->pos.y - cameraPosition.y;
    rightDelta.z = RwFrameGetLTM(((RwObjectHasFrame*)right->object)->object.parent)->pos.z - cameraPosition.z;
    leftDistance = RwV3dLength(&leftDelta);
    rightDistance = RwV3dLength(&rightDelta);
    return (s32)(leftDistance - rightDistance);
}

/* Sorts the transparent field nodes by camera distance and draws them back to front with the alpha sky render states
 * chosen by node kind. */
// FUN_001a8b10
void K_FldFrame_DrawSortedTransNodes(KClumpNodeList* list)
{
    s32 i;
    KClumpMaterialNode* item;
    RwSphere* sphere;

    qsort(list->items, list->count, sizeof(KClumpMaterialNode),
          K_FldFrame_CompareNodeCameraDistance);
    for (i = list->count - 1; i >= 0; i--)
    {
        item = &list->items[i];
        sphere = func_004912b0(item->object);
        if (RwCameraFrustumTestSphere((RwCamera*)rwGlobals.currCamera, sphere) != rwSPHEREOUTSIDE)
        {
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(0xe, 0);
            }
            K_Clump_ApplyMaterialColorScale(item->object, item->colorScale);
            if (item->colorScale[3] < 1.0f && item->colorScale[3] > 0.0f)
            {
                RwRenderStateSet(6, 1);
                RwRenderStateSet(8, 1);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x72001);
                if (item->kind == K_CLUMP_MAT_DUAL_PASS)
                {
                    ((FldFrameRenderable*)item->object)->renderCallBack(item->object);
                }
                RwRenderStateSet(6, 1);
                RwRenderStateSet(8, 0);
                switch (item->kind)
                {
                case K_CLUMP_MAT_DUAL_PASS:
                {
                    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                }
                    break;
                case K_CLUMP_MAT_ALPHA42:
                {
                    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x42);
                    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                }
                    break;
                case K_CLUMP_MAT_ALPHA48:
                {
                    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
                    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                }
                    break;
                }
                ((FldFrameRenderable*)item->object)->renderCallBack(item->object);
            }
            if (item->fogDisabled == 1)
            {
                RwRenderStateSet(0xe, 1);
            }
        }
    }
}

/* W420 operand-order probes for the loop address at offset 360:
 * direct pointer, scalar base+offset, base/offset inline, adjacent inline,
 * one-line inline, and opt_propagation-reset inline variants all grew the
 * object to 576/560 with nd192-193; replacing all indexed accesses stayed
 * nd143/560. The single-index helper was 576/560 nd193. Retain the nd2/552
 * indexed form. */
// FUN_001a8db0
void* K_FldFrame_UpdateEplTask(KwlnTask* task)
{
    KClumpStreamWork* work;
    s32 i;
    void** slot;
    u16* status;
    u32 mode;

    work = (KClumpStreamWork*)task->workData;
    switch (work->state)
    {
    case 0:
    {
        if (work->fromMemory == 0)
        {
            if (H_Cdvd_IsFileLoaded(work->cdvd) == 0)
            {
                break;
            }
            if (work->cdvd != NULL)
            {
                work->stream = mdlEffectCreateFromResource(work->cdvd->fileMemory);
                H_Cdvd_Destroy(work->cdvd);
                work->cdvd = NULL;
            }
        }
        else
        {
            work->stream = mdlEffectCreateFromResource(H_Cdvd_CacheFindFile(work->path, &mode));
        }
        work->state++;
    }
        break;
    case 1:
        break;
    case 2:
    {
        if (work->mode == 0 && work->count == 0)
        {
            work->state = 1;
        }
        else
        {
            if (work->mode == 1)
            {
                if (work->current < work->duration)
                {
                    mdlEffectCommitAndAdvance(work->stream);
                    mdlEffectFlushInLayer(work->stream, work->currentStatus);
                    work->current++;
                }
                else
                {
                    work->mode = 0;
                }
            }
            for (i = 0; i < 8; i++)
            {
                slot = &work->queuedStreams[i];
                if (*slot != NULL)
                {
                    if (work->queuedValues[i] < work->duration)
                    {
                        mdlEffectCommitAndAdvance(*slot);
                        status = &work->queuedStatus[i];
                        mdlEffectFlushInLayer(*slot, *status);
                        work->queuedValues[i]++;
                    }
                    else
                    {
                        mdlEffectDestroy(*slot);
                        *slot = NULL;
                        work->count--;
                    }
                }
            }
        }
    }
        break;
    case 3:
    {
        return KWLNTASK_STOP;
    }
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001a8fe0
void K_FldFrame_DestroyEplTask(KwlnTask* task)
{
    KClumpStreamWork* work;
    s32 i;

    work = (KClumpStreamWork*)task->workData;
    for (i = 0; i < 8; i++)
    {
        void** slot = &work->queuedStreams[i];

        if (*slot != NULL)
        {
            mdlEffectDestroy(*slot);
        }
    }
    if (work->stream != NULL)
    {
        mdlEffectDestroy(work->stream);
    }
    RwFree(task->workData);
}

/* Creates an 'epl(kosaka)' effect task that loads an .EPL file (own request, a given HCdvd or the pack cache) and
 * runs its instances for `duration` frames. */
// FUN_001a9080
KwlnTask* K_FldFrame_CreateEplTask(KwlnTask* parent, const char* path, u32 duration, HCdvd* cdvd)
{
    KwlnTask* task;
    KClumpStreamWork* work;

    work = (KClumpStreamWork*)RwCalloc(1, 0xb4, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "epl(kosaka)", KWLN_PRIO_KOSAKA_EPL,
                          K_FldFrame_UpdateEplTask,
                          K_FldFrame_DestroyEplTask, work);
    if (cdvd == NULL)
    {
        work->cdvd = H_Cdvd_Request(path, 0);
    }
    else
    {
        work->cdvd = cdvd;
        work->fromMemory = 1;
    }
    work->duration = duration;
    strcpy(work->path, path);
    return task;
}

// FUN_001a9180
u32 K_FldFrame_IsEplLoaded(const KwlnTask* task)
{
    if (task == NULL)
    {
        return true;
    }
    return *(s32*)task->workData >= 1;
}

/* Starts one instance of the loaded effect at a position: with the first instance running it takes the next free of
 * eight queued slots (returns its index), otherwise it uses the main stream (returns -1); sets the task's state to 2. */
// FUN_001a91b0
s32 K_FldFrame_StartEplSlot(KwlnTask* eplTask, void* data)
{
    KClumpStreamWork* work;
    s32 index;
    void* stream;

    work = (KClumpStreamWork*)eplTask->workData;
    index = -1;
    if (work->mode == 1)
    {
        index = 0;
        while (index < 8)
        {
            void** slot = &work->queuedStreams[index];

            if (*slot == NULL)
            {
                break;
            }
            index++;
        }
        work->queuedStreams[index] = mdlEffectClone(work->stream);
        stream = work->queuedStreams[index];
        mdlEffectSetChildPositionVec(stream, data);
        work->queuedValues[index] = 0;
        work->queuedStatus[index] = 2;
        work->count++;
    }
    else
    {
        mdlEffectStart(work->stream);
        mdlEffectSetChildPositionVec(work->stream, data);
        work->current = 0;
        work->mode = 1;
        work->currentStatus = 2;
    }
    work->state = 2;
    return index;
}

// FUN_001a92d0
void K_FldFrame_SetEplSlotPosition(KwlnTask* task, s32 index, void* pos)
{
    KClumpStreamWork* work = (KClumpStreamWork*)task->workData;
    void* stream;

    if (index >= 0)
    {
        stream = work->queuedStreams[index];
        if (stream != NULL)
        {
            mdlEffectSetChildPositionVec(stream, pos);
        }
    }
    else
    {
        mdlEffectSetChildPositionVec(work->stream, pos);
    }
}

// FUN_001a9330
void K_FldFrame_SetEplSlotMatrix(KwlnTask* task, s32 index, void* data)
{
    KClumpStreamWork* work = (KClumpStreamWork*)task->workData;
    void* stream;

    if (index >= 0)
    {
        stream = work->queuedStreams[index];
        if (stream != NULL)
        {
            mdlEffectSetMatrixPose(stream, data);
        }
    }
    else
    {
        mdlEffectSetMatrixPose((struct MdlEffectNode*)work->stream, data);
    }
}

// FUN_001a9390
void K_FldFrame_SetEplSlotStatus(KwlnTask* task, s32 index, u16 value)
{
    KClumpStreamWork* work = (KClumpStreamWork*)task->workData;

    if (index >= 0)
    {
        if (work->queuedStreams[index] != NULL)
        {
            work->queuedStatus[index] = value;
        }
    }
    else
    {
        work->currentStatus = value;
    }
}

// FUN_001a93d0
s32 K_FldFrame_GetEplSlotFrame(const KwlnTask* task, s32 index)
{
    const KClumpStreamWork* work = (const KClumpStreamWork*)task->workData;
    if (index >= 0)
    {
        return work->queuedValues[index];
    }
    return work->current;
}

// FUN_001a9400
void K_FldFrame_StopEplSlot(KwlnTask* task, s32 index)
{
    KClumpStreamWork* work = (KClumpStreamWork*)task->workData;
    if (index >= 0)
    {
        if (work->queuedStreams[index] != NULL)
        {
            mdlEffectDestroy(work->queuedStreams[index]);
            work->queuedStreams[index] = NULL;
            work->count--;
        }
    }
    else
    {
        work->mode = 0;
    }
}

/* Destroys all queued effect instances of an epl task and stops its main stream. */
// FUN_001a9470
void K_FldFrame_StopAllEplSlots(KwlnTask* task)
{
    KClumpStreamWork* work;
    s32 i;
    void** slot;

    if (task == NULL)
    {
        return;
    }
    work = (KClumpStreamWork*)task->workData;
    for (i = 0; i < 8; i++)
    {
        slot = &work->queuedStreams[i];
        if (*slot != NULL)
        {
            mdlEffectDestroy(*slot);
            *slot = NULL;
        }
    }
    work->count = 0;
    if (work->stream != NULL)
    {
        work->mode = 0;
    }
}

/* measured: K_FldFrame_UpdateEplDelayTask 2 -> 0 edit instructions with opt_loop_invariants on (the work base is formed once ahead of the shift loop, so the four array sums are base-first as retail; before it the member arrays at a nonzero offset gave the swapped `addu`, matching-levers E.5). */
#pragma push
#pragma opt_loop_invariants on
/* Update of the 'epl delay(kosaka)' task: every `delay` (20) frames takes the first queued (effect index, position,
 * sound, flags) entry, starts that battle effect slot at the position and the sound, and shifts the queue. */
// FUN_001a9500
void* K_FldFrame_UpdateEplDelayTask(KwlnTask* task)
{
    KClumpSoundWork* work;
    s32 i;

    work = (KClumpSoundWork*)task->workData;
    switch (work->state)
    {
    case 0:
        work->state++;
    case 1:
        if (work->count > 0)
        {
            K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[work->values[0]], &work->positions[0]);
            if ((s32)work->sounds[0] > -1)
            {
                sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, (s16)work->sounds[0], (s16)work->flags[0]);
            }
            work->count--;
            for (i = 1; i < 8; i++)
            {
                work->values[i - 1] = work->values[i];
                work->positions[i - 1] = work->positions[i];
                work->sounds[i - 1] = work->sounds[i];
                work->flags[i - 1] = work->flags[i];
            }
            work->timer = 0;
            work->state++;
        }
        break;
    case 2:
        if (work->timer < work->delay)
        {
            work->timer++;
        }
        else
        {
            work->state = 1;
        }
        break;
    case 3:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

#pragma pop

// FUN_001a9690
void K_FldFrame_DestroyEplDelayTask(KwlnTask* task)
{
    (rwGlobals.memFuncs.RwFree)(task->workData);
}

// FUN_001a96c0
KwlnTask* K_FldFrame_CreateEplDelayTask(KwlnTask* parent)
{
    KClumpSoundWork* work;
    KwlnTask* task;

    work = (KClumpSoundWork*)RwCalloc(1, 0xd0, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "epl delay(kosaka)",
                                          K_FldFrame_UpdateEplDelayTask,
                                          K_FldFrame_DestroyEplDelayTask, work);
    work->delay = 0x14;
    return task;
}


// FUN_001a9760
void K_FldFrame_QueueEplSound(KwlnTask* task, u32 value, const RwV3d* position, u32 sound, u32 flags)
{
    KClumpSoundWork* work;

    if (task == NULL)
    {
        return;
    }
    work = (KClumpSoundWork*)task->workData;
    if (work->count >= 8)
    {
        K_Assert("k_epl.c", 0x260);
    }
    work->values[work->count] = value;
    work->positions[work->count] = *position;
    work->sounds[work->count] = sound;
    work->flags[work->count] = flags;
    work->count++;
}

/* Starts the field's background music (nothing when `gFldBgmDisabled` is 1): a dungeon floor track (the aux data slot 1 first, then the scenario's floor bands), otherwise the
 * scene/flag rules (named fixed tracks, fades) and the calendar windows of the school and town fields. */
// FUN_001a9850
void K_FldFrame_StartFieldBgm(void)
{
    s32 floor;

    if (gFldBgmDisabled == 1)
    {
        return;
    }
    floor = K_FldDungeon_GetCurrentFloor();
    if (floor > 0)
    {
        /* Auxiliary slot 1 can override here above floor 1. Test for positive before passing the signed low
         * half, then return regardless of playback. */
        if (floor > 1 && datGetAuxData(1) > 0)
        {
            H_Snd_PlayBgm((s16)datGetAuxData(1), 1);
            return;
        }
        if (datGetScenarioMode() == 0)
        {
            if (floor >= 0x191)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_ARQA, 1);
                return;
            }
            if (floor >= 0x190)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_THEBEL, 1);
                return;
            }
            if (floor >= 0x122)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_THEBEL, 1);
                return;
            }
            if (floor >= 0xff)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_ADAMAH_2, 1);
                return;
            }
            if (floor >= 0xd7)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_ADAMAH_1, 1);
                return;
            }
            if (floor >= 0xa5)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_HARABAH, 1);
                return;
            }
            if (floor >= 0x73)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_TZIAH, 1);
                return;
            }
            if (floor >= 0x41)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_YABBASHAH, 1);
                return;
            }
            if (floor >= 0x11)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_ARQA, 1);
                return;
            }
            if (floor >= 2)
            {
                H_Snd_PlayBgm(HSND_BGM_TARTARUS_THEBEL, 1);
                return;
            }
            if (floor > 0)
            {
                H_Snd_PlayBgm(HSND_BGM_VOICE_SOMEONE_CALLS, 1);
                return;
            }
        }
        else
        {
            if (floor >= 0xa1)
            {
                H_Snd_PlayBgm(HSND_BGM_ABYSS_EMPYREAN, 1);
                return;
            }
            if (floor >= 0x83)
            {
                H_Snd_PlayBgm(HSND_BGM_ABYSS_JUDECCA, 1);
                return;
            }
            if (floor >= 0x65)
            {
                H_Snd_PlayBgm(HSND_BGM_ABYSS_PTOLOMEA, 1);
                return;
            }
            if (floor >= 0x47)
            {
                H_Snd_PlayBgm(HSND_BGM_ABYSS_ANTENORA, 1);
                return;
            }
            if (floor >= 0x29)
            {
                H_Snd_PlayBgm(HSND_BGM_ABYSS_CAINA, 1);
                return;
            }
            if (floor >= 0x15)
            {
                H_Snd_PlayBgm(HSND_BGM_ABYSS_COCYTUS, 1);
                return;
            }
            if (floor >= 2)
            {
                H_Snd_PlayBgm(HSND_BGM_ABYSS_MALEBOLGE, 1);
                return;
            }
            if (floor == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_ABYSS_DESERT_OF_DOORS, 1);
                return;
            }
        }
    }
    else
    {
        if ((gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_MEETING_ROOM) ||
            (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_MALL) ||
            (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL && gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_MALL))
        {
            if (datGetTime() == CALENDAR_TIME_DARK_HOUR)
            {
                H_Snd_PlayBgm(HSND_BGM_VOICE_SOMEONE_CALLS, 1);
                return;
            }
        }
        if (datGetFlag(FLG_DORM_EVENT_VARIANT) == 1)
        {
            H_Snd_PlayBgm(HSND_BGM_SHADOW, 1);
            return;
        }
        if (datGetFlag(FLG_SCHOOL_EVENT_VARIANT) == 1)
        {
            H_Snd_StopBgmFade(0x14);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_MONORAIL)
        {
            H_Snd_PlayBgm(HSND_BGM_DEEP_BREATH, 1);
            return;
        }
        if (datGetFlag(FLG_F033_DEEP_BREATH_BGM) == 1)
        {
            H_Snd_PlayBgm(HSND_BGM_DEEP_BREATH, 1);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            H_Snd_StopBgmFade(0x14);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_LOVE_HOTEL)
        {
            H_Snd_PlayBgm(HSND_BGM_DEEP_MENTALITY, 1);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_UNDERGROUND)
        {
            H_Snd_PlayBgm(HSND_BGM_BASEMENT, 1);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_MOONLIGHT_BRIDGE)
        {
            H_Snd_PlayBgm(HSND_BGM_VOICE_SOMEONE_CALLS, 1);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            H_Snd_StopBgmFade(0x14);
            return;
        }
        if ((gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_VELVET_ROOM) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_VELVET_ROOM))
        {
            H_Snd_PlayBgm(HSND_BGM_ARIA_OF_THE_SOUL, 1);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_BACK_ALLEY)
        {
            H_Snd_StopBgmFade(0x14);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_YOUR_ROOM && (datGetTime() <= 1 || datGetTime() >= 7))
        {
            H_Snd_StopBgmFade(0x14);
            return;
        }
        if ((gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_CLUB_ESCAPADE) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_CLUB_ESCAPADE))
        {
            H_Snd_PlayBgm(HSND_BGM_ADVENTURED_ACT, 1);
            return;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL || gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL || gMtScene->fldMajorId == FLD_MAJOR_STATION ||
            gMtScene->fldMajorId == FLD_MAJOR_SHRINE || (gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_ENTRANCE))
        {
            if (clndIsDateInRange(CALENDAR_MONTH_APRIL, 5, CALENDAR_MONTH_DECEMBER, 31) == 1 || clndIsDateInRange(CALENDAR_MONTH_MARCH, 1, CALENDAR_MONTH_MARCH, 5) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_MOON_REACHING_OUT_STARS, 1);
                return;
            }
            if (clndIsDateInRange(CALENDAR_MONTH_JANUARY, 1, CALENDAR_MONTH_FEBRUARY, 28) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_MEMORIES_OF_CITY, 1);
                return;
            }
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_MALL)
        {
            H_Snd_PlayBgm(HSND_BGM_MOON_REACHING_OUT_STARS, 1);
            return;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO)
        {
            H_Snd_PlayBgm(HSND_BGM_KYOTO, 1);
            return;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL)
        {
            if (clndIsDateInRange(CALENDAR_MONTH_APRIL, 5, CALENDAR_MONTH_AUGUST, 31) == 1 || clndIsDateInRange(CALENDAR_MONTH_MARCH, 1, CALENDAR_MONTH_MARCH, 5) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_WANT_TO_BE_CLOSE, 1);
                return;
            }
            if (clndIsDateInRange(CALENDAR_MONTH_SEPTEMBER, 1, CALENDAR_MONTH_DECEMBER, 31) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_CHANGING_SEASONS, 1);
                return;
            }
            if (clndIsDateInRange(CALENDAR_MONTH_JANUARY, 1, CALENDAR_MONTH_FEBRUARY, 28) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_MEMORIES_OF_SCHOOL_1, 1);
                return;
            }
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_DORM)
        {
            if (clndIsDateInRange(CALENDAR_MONTH_APRIL, 5, CALENDAR_MONTH_DECEMBER, 31) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_IWATODAI_DORM, 1);
                return;
            }
            if (clndIsDateInRange(CALENDAR_MONTH_JANUARY, 1, CALENDAR_MONTH_FEBRUARY, 28) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_LIVING_WITH_DETERMINATION_DORM, 1);
                return;
            }
            if (clndIsDateInRange(CALENDAR_MONTH_MARCH, 1, CALENDAR_MONTH_MARCH, 5) == 1)
            {
                H_Snd_PlayBgm(HSND_BGM_UNK_58, 1);
                return;
            }
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM)
        {
            H_Snd_PlayBgm(HSND_BGM_LIVING_WITH_DETERMINATION_DORM, 1);
            return;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01)
        {
            H_Snd_PlayBgm(HSND_BGM_ABYSS_DESERT_OF_DOORS, 1);
        }
    }
}

/* Picks the environment sound by field, time of day and date window (ENV_001 / 003 / 004 / 005 / 007 / 008 / 010 /
 * 011 / 050 / 054.ADX) and starts it on stream channel 4, else stops that channel. */
// FUN_001aa1b0
void K_FldFrame_StartFieldAmbience(void)
{
    if (((gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_MAIN_LOBBY) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_CLASSROOM_2F) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_HALLWAY_2F) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_HALLWAY_1F) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_HALLWAY_1F_11) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_HALLWAY_1F_20)) &&
        (datGetTime() == CALENDAR_TIME_EARLY_MORNING || datGetTime() == CALENDAR_TIME_LUNCH || datGetTime() == CALENDAR_TIME_AFTER_SCHOOL))
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_001.ADX");
        return;
    }

    if (((gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_ENTRANCEWAY) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_ROOFTOP) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_CORRIDOR_1F)) &&
        (datGetTime() == CALENDAR_TIME_AFTER_SCHOOL || datGetTime() == CALENDAR_TIME_LUNCH) &&
        clndIsDateInRange(CALENDAR_MONTH_JULY, 0x12, CALENDAR_MONTH_SEPTEMBER, 0x14) == 1)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_003.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_YOUR_ROOM &&
        (datGetTime() == CALENDAR_TIME_AFTERNOON || datGetTime() == CALENDAR_TIME_AFTER_SCHOOL || datGetTime() == CALENDAR_TIME_EVENING || datGetTime() == CALENDAR_TIME_LATE_NIGHT) &&
        clndIsDateInRange(CALENDAR_MONTH_SEPTEMBER, 0x12, CALENDAR_MONTH_SEPTEMBER, 0x12) == 1)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_007.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_YOUR_ROOM &&
        datGetTime() == CALENDAR_TIME_AFTERNOON &&
        clndIsDateInRange(CALENDAR_MONTH_JULY, 0x12, CALENDAR_MONTH_SEPTEMBER, 0x14) == 1)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_003.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_YOUR_ROOM && datGetTime() == CALENDAR_TIME_LATE_NIGHT)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_008.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_YOUR_ROOM && datGetTime() == CALENDAR_TIME_EARLY_MORNING)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_005.ADX");
        return;
    }

    if (((gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_ENTRANCE) ||
         (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL && gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_MALL) ||
         (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL && gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_STATION) ||
         (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL && gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_MALL_07) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SHRINE && gMtScene->fldMinorId == 1)) &&
        (datGetTime() == CALENDAR_TIME_AFTER_SCHOOL || datGetTime() == CALENDAR_TIME_AFTERNOON) &&
        clndIsDateInRange(CALENDAR_MONTH_JULY, 0x12, CALENDAR_MONTH_SEPTEMBER, 0x14) == 1)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_003.ADX");
        return;
    }

    if (((gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_ENTRANCEWAY) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && gMtScene->fldMinorId == FLD_MINOR_SCHOOL_CORRIDOR_1F) ||
         (gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_ENTRANCE) ||
         (gMtScene->fldMajorId == FLD_MAJOR_SHRINE && gMtScene->fldMinorId == 1)) &&
        (datGetTime() == CALENDAR_TIME_AFTER_SCHOOL || datGetTime() == CALENDAR_TIME_AFTERNOON || datGetTime() == CALENDAR_TIME_EVENING || datGetTime() == CALENDAR_TIME_LATE_NIGHT) &&
        clndIsDateInRange(CALENDAR_MONTH_OCTOBER, 0x10, CALENDAR_MONTH_NOVEMBER, 0x19) == 1)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_004.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && datGetFlag(FLG_SCHOOL_EVENT_VARIANT) == 1)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_008.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_FISHING_AREA)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_050.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_011.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_FOREST && gMtScene->fldMinorId == 1)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_010.ADX");
        return;
    }

    if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
    {
        H_Snd_PlayBgmVolumeFile(HSND_CHANNEL_AMBIENCE, "ENV_054.ADX");
        return;
    }

    H_Snd_StopChannelNow(HSND_CHANNEL_AMBIENCE, 0);
}

/* Update of the Reaper's 'death se' task: plays sound 0x22 every 150 frames while `running` is 1, otherwise 0x21
 * every 150 frames when the unit is within 2600 units of the hero and 0x20 every 180 frames when it is farther. */
// FUN_001aa8f0
void* K_FldFrame_UpdateDeathSeTask(KwlnTask* task)
{
    FldFrameStepSoundWork* work = task->workData;
    if (work->running == 1)
    {
        if (work->timer > 0x96)
        {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 5, 1, HSND_COMSE_REAPER_RUNNING);
            work->timer = 0;
        }
    }
    else if (K_FldEvent_IsUnitWithinDistOfHero(work->unit, 2600.0f) == 1)
    {
        if (work->timer > 0x96)
        {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 5, 1, HSND_COMSE_REAPER_NEAR);
            work->timer = 0;
        }
    }
    else if (work->timer > 0xb4)
    {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 5, 1, HSND_COMSE_REAPER_FAR);
        work->timer = 0;
    }
    work->timer++;
    return NULL;
}

// FUN_001aa9f0
void K_FldFrame_DestroyDeathSeTask(KwlnTask* task)
{
    (rwGlobals.memFuncs.RwFree)(task->workData);
}
/*
 * Field movement-path work data.
 *
 * The retail task allocates 0x5a0 bytes. Keeping the point records explicit
 * is useful here: the public queue helpers below are also used by event code,
 * and the controller stores a complete 0x18-byte record for every point.
 */











/* Removing this worsens K_FldFrame_PopMovePoint (nd16 -> nd101) - measured W161. */
// FUN_001aaa20
KwlnTask* K_FldFrame_CreateDeathSeTask(KwlnTask* parent, FldUnit* unit)
{
    FldFrameStepSoundWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(*work), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "death se",
                                          K_FldFrame_UpdateDeathSeTask,
                                          K_FldFrame_DestroyDeathSeTask, work);
    work->unit = unit;
    return task;
}


// FUN_001aaac0
void K_FldFrame_SetDeathSeRunning(KwlnTask* task, u32 value)
{
    ((FldFrameStepSoundWork*)task->workData)->running = value;
}

/* W421 collision address probes: fldFrameAddOffset(offset, base) in one
 * loop gave nd9/object524/window528 (0.017176), both loops nd8/524/528
 * (0.015267), while base-first helper order returned nd10/524/528
 * (0.019084). Remaining register-role rows are offsets 236, 280, 348, 392:
 * candidate index uses $a2 where retail uses $a3 (offset 236 sll, 280 addu,
 * 348 sll, 392 addu). W422 offsetPc/offsetEc split, shared-offset merge,
 * and signed offset split each gave 9 differing fndiff words at
 * object524/window528; the a2/a3 role cycle remains. */
/* Project onto the plane perpendicular to the dominant normal component and test triangle crossing parity. */
// FUN_001aaad0
u32 K_FldFrame_IsPointInTriangle(const RwV3d* point, const RwV3d** tri, const RwV3d* normal)
{
    f32 absX;
    f32 absY;
    f32 absZ;
    s32 axis;
    s32 previous;
    s32 inside;

    inside = 0;
    absX = fabsf(normal->x);
    absY = fabsf(normal->y);
    absZ = fabsf(normal->z);
    axis = 0x7fffffff;
    if (absZ > absY)
    {
        axis = (absZ > absX) ? 2 : 0;
    }
    else
    {
        if (absY > absX)
        {
            axis = 1;
        }
        else
        {
            axis = 0;
        }
    }
    if (axis != 0x7fffffff)
    {
        previous = 2;
        switch (axis)
        {
        case 0:
        {
            f32 coord;
            s32 i;
            i = 0;
            coord = point->y;
            while (i < 3)
            {
                if ((tri[i]->y <= coord && coord < tri[previous]->y) ||
                    (tri[previous]->y <= coord && coord < tri[i]->y))
                {
                    if (point->z <
                        tri[i]->z +
                            ((coord - tri[i]->y) * (tri[previous]->z - tri[i]->z)) /
                                (tri[previous]->y - tri[i]->y))
                    {
                        inside = !inside;
                    }
                }
                previous = i;
                i += 1;
            }
            break;
        }
        case 1:
        {
            f32 coord;
            s32 i;
            i = 0;
            coord = point->z;
            while (i < 3)
            {
                if ((tri[i]->z <= coord && coord < tri[previous]->z) ||
                    (tri[previous]->z <= coord && coord < tri[i]->z))
                {
                    if (point->x <
                        tri[i]->x +
                            ((coord - tri[i]->z) * (tri[previous]->x - tri[i]->x)) /
                                (tri[previous]->z - tri[i]->z))
                    {
                        inside = !inside;
                    }
                }
                previous = i;
                i += 1;
            }
            break;
        }
        case 2:
        {
            f32 coord;
            s32 i;
            i = 0;
            coord = point->y;
            while (i < 3)
            {
                if ((tri[i]->y <= coord && coord < tri[previous]->y) ||
                    (tri[previous]->y <= coord && coord < tri[i]->y))
                {
                    if (point->x <
                        tri[i]->x +
                            ((coord - tri[i]->y) * (tri[previous]->x - tri[i]->x)) /
                                (tri[previous]->y - tri[i]->y))
                    {
                        inside = !inside;
                    }
                }
                previous = i;
                i += 1;
            }
            break;
        }
        }
    }
    return inside;
}

/* Closest point to `point` on the segment start..end: clamps the projection to the endpoints, otherwise start + edge
 * x fraction. */
// FUN_001aae10
RwV3d* FldFrame_ClosestPointOnSegment(RwV3d* dst, const RwV3d* point,
                     const RwV3d* start, const RwV3d* end)
{
    RwV3d edge;
    f32 projection;
    f32 edgeLengthSquared;
    f32 fraction;

    edge.x = end->x - start->x;
    edge.y = end->y - start->y;
    edge.z = end->z - start->z;
    projection = point->x * edge.x + point->y * edge.y + point->z * edge.z -
                 (start->x * edge.x + start->y * edge.y + start->z * edge.z);

    if (projection <= 0.0f)
    {
        *dst = *start;
    }
    else
    {
        edgeLengthSquared = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;
        if (projection < edgeLengthSquared)
        {
            fraction = projection / edgeLengthSquared;
            dst->x = edge.x * fraction;
            dst->y = edge.y * fraction;
            dst->z = edge.z * fraction;
            dst->x += start->x;
            dst->y += start->y;
            dst->z += start->z;
        }
        else
        {
            *dst = *end;
        }
    }

    return dst;
}

// Retail fully inlines fldFrameMoveWork/fldFrameMoveResolvePosition, and
// (pathMode==0 branch) fldFrameMoveAppend/fldFrameMoveCreateDebugPoint -
// none are called via jal. K_FldFrame_Raycast is duplicated per branch,
// not shared. Dispatch uses work->pathMode (0x18), not work->mode (0x8,
// a different field - see K_FldFrame_SetMoverUpdateMode/K_FldFrame_SetMovePathMode). Residual: a
// register-bank floor (764B vs 800B window); logic verified vs retail.
/* Find an exactly equal normal in the collected world-space planes. */
static inline s32 fldFrameFindPlane(FldFrameCollisionCollector* collector, const RwV3d* normal)
{
    s32 index;
    s32 count;

    index = 0;
    count = collector->count;
    while (index < count)
    {
        if (collector->normals[index].x == normal->x && collector->normals[index].y == normal->y &&
            collector->normals[index].z == normal->z)
        {
            return index;
        }
        index++;
    }
    return -1;
}

/* measured: retail hoists the collector base out of the inlined plane scan (loop-invariant motion on), which puts the base first in each element address. */
#pragma push
#pragma opt_loop_invariants on
// FUN_001aaf30
RpCollisionTriangle* FldFrame_SectorSphereHit(RpIntersection* intersection, RpWorldSector* sector,
                                              RpCollisionTriangle* collision, f32 callbackDistance,
                                              void* data)
{
    /* A sphere center begins the intersection input union. */
    RwV3d* point = (RwV3d*)intersection;
    RwV3d* triangle = &collision->normal;
    FldFrameCollisionCollector* collector = (FldFrameCollisionCollector*)data;
    RwV3d projected;
    RwV3d edgePoint;
    RwV3d delta;
    RwV3d* firstVertex;
    f32 projection;
    f32 distance;
    f32 edgeDistance;
    s32 i;
    f32 tx;
    f32 ty;
    f32 tz;

    ty = collision->normal.y;
    tx = collision->normal.x;
    tz = collision->normal.z;
    firstVertex = collision->vertices[0];
    projection = firstVertex->x * tx + firstVertex->y * ty + firstVertex->z * tz -
                 (point->x * tx + point->y * ty + point->z * tz);
    projected.x = tx * projection;
    projected.y = ty * projection;
    projected.z = tz * projection;
    projected.x += point->x;
    projected.y += point->y;
    projected.z += point->z;
    if (K_FldFrame_IsPointInTriangle(&projected, (const RwV3d**)collision->vertices, triangle) != 0)
    {
        s32 index;
        s32 count;
        distance = fabsf(projection);
        index = fldFrameFindPlane(collector, triangle);
        count = collector->count;
        if (index >= 0)
        {
            if (distance < collector->distances[index])
            {
                collector->points[index] = projected;
                collector->normals[index] = *triangle;
                collector->distances[index] = distance;
            }
        }
        else
        {
            if (distance < collector->distances[count])
            {
                collector->points[count] = projected;
                collector->normals[collector->count] = *triangle;
                collector->distances[collector->count] = distance;
                collector->count++;
            }
        }
    }
    else
    {
        for (i = 0; i < 3; i++)
        {
            s32 index;
            s32 count;
            FldFrame_ClosestPointOnSegment(&edgePoint, &projected, collision->vertices[i],
                                           collision->vertices[(i + 1) % 3]);
            delta.x = point->x - edgePoint.x;
            delta.y = point->y - edgePoint.y;
            delta.z = point->z - edgePoint.z;
            edgeDistance = RwV3dLength(&delta);
            index = fldFrameFindPlane(collector, triangle);
            count = collector->count;
            if (index >= 0)
            {
                if (edgeDistance < collector->distances[index])
                {
                    collector->points[index] = edgePoint;
                    collector->normals[index] = *triangle;
                    collector->distances[index] = edgeDistance;
                }
            }
            else
            {
                if (edgeDistance < collector->distances[count])
                {
                    collector->points[count] = projected;
                    collector->normals[collector->count] = *triangle;
                    collector->distances[collector->count] = edgeDistance;
                    collector->count++;
                }
            }
        }
    }
    return collision;
}
#pragma pop

// Same inlining pattern as K_FldFrame_AddMovePoint above (fldFrameMoveWork,
// fldFrameMoveResolvePosition, fldFrameMoveAppend/CreateDebugPoint all
// inlined; retail does not jal any of them) - simpler single-path variant
// with a fixed kind=3, no pathMode dispatch.
/* measured: FldFrame_SphereSweepWorld 5 -> 0 edit instructions with opt_loop_invariants on (the earlier residual note's "makes it worse (74)" was measured with opt_lifetimes on alongside; the loop-invariant pass alone keeps retail's member displacement on the distances loads). */
#pragma push
#pragma opt_loop_invariants on
// FUN_001ab390
s32 FldFrame_SphereSweepWorld(void* collisionWorld, const RwV3d* origin, RwV3d* vector, f32 radius)
{
    // Locals follow retail's frame: the vector delta highest, then the intersection and sphere (16-byte aligned, copied with lq/sq), the collector
    // last under a wrapper struct so its member displacement stays separate from the frame offset. The correction is written at each of its three
    // uses (matching-levers F.16), and `adjustX` reads `delta.x` before `dx` is cached, which is the order of retail's loads.
    RwV3d delta;
    RpIntersection query;
    RwSphere input;
    struct
    {
        FldFrameCollisionCollector collector;
        RwV3d zero;
    } work;
    f32 adjustX;
    f32 adjustY;
    f32 adjustZ;
    f32 dot;
    s32 result;
    s32 i;

    result = 0;
    input.center.x = origin->x + vector->x;
    input.center.y = origin->y + vector->y;
    input.center.z = origin->z + vector->z;
    input.radius = radius;
    query.type = 3;
    query.t.sphere = input;
    for (i = 0; i < 64; i++)
    {
        memset(&work.collector.points[i], 0, sizeof(RwV3d));
        memset(&work.collector.normals[i], 0, sizeof(RwV3d));
        work.collector.distances[i] = gFltMax;
    }
    work.collector.count = 0;
    if (collisionWorld == NULL)
    {
        return 0;
    }
    func_00464020(collisionWorld, &query, FldFrame_SectorSphereHit, &work.collector);
    for (i = 0; i < work.collector.count; i++)
    {
        if (work.collector.distances[i] < gFltMax)
        {
            RwV3d* point = &work.collector.points[i];
            f32 zero;

            delta.x = query.t.sphere.center.x - point->x;
            delta.y = query.t.sphere.center.y - point->y;
            delta.z = query.t.sphere.center.z - point->z;
            RwV3dNormalize(&delta, &delta);
            /* The signed contact displacement is recomputed after normalization. */
            adjustX = delta.x * (query.t.sphere.radius - work.collector.distances[i]);
            adjustY = delta.y * (query.t.sphere.radius - work.collector.distances[i]);
            adjustZ = delta.z * (query.t.sphere.radius - work.collector.distances[i]);
            dot = vector->x * delta.x + vector->y * delta.y + vector->z * delta.z;
            zero = 0.0f;
            if (dot < zero)
            {
                adjustX = delta.x * dot;
                adjustY = delta.y * dot;
                adjustZ = delta.z * dot;
                vector->x -= adjustX;
                vector->y -= adjustY;
                vector->z -= adjustZ;
                result = 1;
            }
            zero = 0.0f;
            if (vector->x == zero && vector->y == zero && vector->z == zero)
            {
                vector->x += adjustX;
                vector->y += adjustY;
                vector->z += adjustZ;
                result = 1;
            }
        }
    }
    return result;
}
#pragma pop
#pragma opt_propagation reset

// The existing model/matrix-derived position guess did not match retail
// at all - retail's bytes have NO fldFrameMoveModel/mdlGetMatrix calls
// and never write points[pointCount].position for this kind=1 point (it
// is a duration/kind-only marker point, position is left whatever it was).
/* Find an exactly equal transformed normal in the local collision collector. */
static inline s32 fldFrameFindLocalPlane(FldFrameCollisionCollector* collector, const RwV3d* normal)
{
    s32 index;
    s32 count;
    f32 nx;
    f32 ny;
    f32 nz;

    index = 0;
    nx = normal->x;
    ny = normal->y;
    nz = normal->z;
    count = collector->count;
    while (index < count)
    {
        if (collector->normals[index].x == nx && collector->normals[index].y == ny &&
            collector->normals[index].z == nz)
        {
            return index;
        }
        index++;
    }
    return -1;
}

/* Transform an atomic triangle to world space and merge its nearest plane contact into the shared
 * collector. Existing edge contacts use the closest edge point; new edge contacts keep the plane
 * projection, as retail does. */
/* measured: retail needs propagation disabled and loop-invariant motion enabled here. The distances element addresses use byte offsets so the scaled index is the first addu operand, as in retail. */
#pragma opt_propagation off
#pragma opt_loop_invariants on
// FUN_001ab640
RpCollisionTriangle* FldFrame_CollectSphereHits(RpIntersection* intersection,
                                                RpCollisionTriangle* triangle,
                                                f32 callbackDistance, void* data)
{
    const RwV3d* point = &intersection->t.sphere.center;
    FldFrameCollisionCollector* collector = (FldFrameCollisionCollector*)data;
    RwV3d projected;
    RwV3d normal;
    RwV3d* vertexPointers[3];
    RwV3d edgePoint;
    RwV3d delta;
    RwV3d vertices[3];
    s32 i;
    RwMatrix* matrix;
    f32 dot;
    f32 projection;
    f32 distance;
    f32 edgeDistance;
    f32 nx;
    f32 ny;
    f32 nz;

    normal = triangle->normal;
    matrix = RwFrameGetLTM(((RwObject*)collector->atomic)->parent);
    func_004c6ca0(&normal, &triangle->normal, 1, matrix);
    RwV3dNormalize(&normal, &normal);
    for (i = 0; i < 3; i++)
    {
        RwV3dTransformPoints(&vertices[i], triangle->vertices[i], 1, matrix);
        vertexPointers[i] = &vertices[i];
    }
    /* Retail reads direction before testing mode. Mode-one sphere queries leave it unwritten;
     * preserve that original omission. */
    dot = normal.x * collector->direction.x + normal.y * collector->direction.y +
          normal.z * collector->direction.z;
    if (dot >= 0.0f && collector->mode == 0)
    {
        return triangle;
    }
    if (fabsf(normal.y) > gSflPanelGlowPulse)
    {
        return triangle;
    }
    ny = normal.y;
    nx = normal.x;
    nz = normal.z;
    projection = vertexPointers[0]->x * nx + vertexPointers[0]->y * ny + vertexPointers[0]->z * nz -
                 (point->x * nx + point->y * ny + point->z * nz);
    projected.x = nx * projection;
    projected.y = ny * projection;
    projected.z = nz * projection;
    projected.x += point->x;
    projected.y += point->y;
    projected.z += point->z;
    if (K_FldFrame_IsPointInTriangle(&projected, (const RwV3d**)vertexPointers, &normal) != 0)
    {
        s32 index;
        s32 count;
        s32* flag;
        distance = fabsf(projection);
        index = fldFrameFindLocalPlane(collector, &normal);
        count = collector->count;
        if (index >= 0)
        {
            if (distance < collector->distances[index])
            {
                collector->points[index] = projected;
                collector->normals[index] = normal;
                collector->distances[index] = distance;
                if (collector->mode == 1)
                {
                    flag = &collector->flags[index];
                    if (*flag == 0)
                    {
                        collector->hitCount++;
                    }
                    *flag = 1;
                }
            }
        }
        else
        {
            if (distance < collector->distances[count])
            {
                collector->points[count] = projected;
                collector->normals[collector->count] = normal;
                collector->distances[collector->count] = distance;
                if (collector->mode == 1)
                {
                    if (collector->flags[collector->count] == 0)
                    {
                        collector->hitCount++;
                    }
                    {
                        s32 hitFlag = 1;
                        collector->flags[collector->count] = hitFlag;
                    }
                }
                collector->count++;
            }
        }
    }
    else
    {
        s32 edge;
        for (edge = 0; edge < 3; edge++)
        {
            s32 index;
            s32 count;
            f32* fraction;
            s32* flag;
            FldFrame_ClosestPointOnSegment(&edgePoint, &projected, vertexPointers[edge],
                                           vertexPointers[(edge + 1) % 3]);
            delta.x = point->x - edgePoint.x;
            delta.y = point->y - edgePoint.y;
            delta.z = point->z - edgePoint.z;
            edgeDistance = RwV3dLength(&delta);
            index = fldFrameFindLocalPlane(collector, &normal);
            count = collector->count;
            if (index >= 0)
            {
                fraction = &collector->distances[index];
                if (edgeDistance < *fraction)
                {
                    collector->points[index] = edgePoint;
                    collector->normals[index] = normal;
                    *fraction = edgeDistance;
                    if (collector->mode == 1)
                    {
                        flag = &collector->flags[index];
                        if (*flag == 0)
                        {
                            collector->hitCount++;
                        }
                        *flag = 1;
                    }
                }
            }
            else
            {
                fraction = &collector->distances[count];
                if (edgeDistance < *fraction)
                {
                    collector->points[count] = projected;
                    collector->normals[collector->count] = normal;
                    fraction = &collector->distances[collector->count];
                    *fraction = edgeDistance;
                    if (collector->mode == 1)
                    {
                        if (collector->flags[collector->count] == 0)
                        {
                            collector->hitCount++;
                        }
                        collector->flags[collector->count] = 1;
                    }
                    collector->count++;
                }
            }
        }
    }
    return triangle;
}
#pragma opt_propagation reset
#pragma opt_loop_invariants reset

// FUN_001ABCD0
void* FldFrame_SphereAtomicCallback(void* collisionWorld, void* state)
{
    FldFrameCollisionCollector *collector = state;
    collector->atomic = collisionWorld;
    func_00464120(collisionWorld, &collector->intersection,
                  FldFrame_CollectSphereHits, collector);
    return collisionWorld;
}

#pragma push
/* measured: FldFrame_ResolveSphereMove 234 -> 114 edit instructions with opt_loop_invariants on (the party unit base and the sphere reads are formed once per
 * iteration, as in retail), then 107 -> 60 with opt_lifetimes on (the counter shared by the loops colours per loop, as retail does) */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_001abd20
s32 FldFrame_ResolveSphereMove(void* collisionWorld, const RwV3d* pos, RwV3d* translation,
                  f32 sphereCollisRadius, u16 resTypeId)
{
    // Retail clears a RwV3d after the collector (memset call at 0x001abe9c) that nothing reads; it sits at 0xC18, in
    // front of the 16-byte aligned sphere and intersection.
    // The correction `radius - distances[i]` is written at each of its three uses: the block then holds three occurrences of the
    // `distances` address and forms its own after the RwV3dNormalize call, as retail does (one cached `correction` shared the loop
    // test's `&distances[i]` pointer, 10 edits; matching-levers F.16).
    RpIntersection query;
    RwSphere input;
    struct
    {
        FldFrameCollisionCollector collector;
        RwV3d zero;
    } work;
    ResrcModelNpc* npcModel;
    s32 i;
    s32 allFlagged;
    s32 result;
    s32 gridX;
    ResrcModelFld* fldModel;
    s32 gridZ;

    result = 0;
    fldModel = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
    npcModel = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    input.center.x = pos->x + translation->x;
    input.center.y = pos->y + translation->y;
    input.center.z = pos->z + translation->z;
    input.radius = sphereCollisRadius;
    query.type = 3;
    query.t.sphere = input;
    for (i = 0; i < 64; i++)
    {
        memset(&work.collector.points[i], 0, sizeof(RwV3d));
        memset(&work.collector.normals[i], 0, sizeof(RwV3d));
        work.collector.distances[i] = gFltMax;
        work.collector.flags[i] = 0;
    }
    work.collector.hitCount = 0;
    work.collector.count = 0;
    work.collector.intersection = query;
    RwV3dNormalize(&work.collector.direction, translation);
    memset(&work.zero, 0, sizeof(RwV3d)); /* retail 0x001abe9c: a call, so a plain clear and not an initialiser */
    if (collisionWorld == NULL)
    {
        return 0;
    }
    work.collector.mode = 1;
    func_004916d0(collisionWorld, FldFrame_SphereAtomicCallback, &work.collector);
    while (fldModel != NULL)
    {
        if ((fldModel->base.flags & RESRC_FLAG_VISIBLE) && fldModel->overlay == 1 && (fldModel->base.flags & RESRC_FLAG_VISIBLE)) /* retail tests the flag twice (0x001abee4, 0x001abf00) */
        {
            RwLine line;
            RwV3d hit;

            func_004916d0(mdlGetClump(fldModel->mdl), FldFrame_SphereAtomicCallback, &work.collector);
            line.end = *pos;
            line.start = line.end;
            line.start.y += 400.0f;
            line.end.y -= 600.0f;
            if (FldFrame_RaycastWorld(mdlGetClump(fldModel->mdl), &line, &hit) == 1)
            {
                translation->y = -((pos->y - sphereCollisRadius) - hit.y);
            }
        }
        fldModel = (ResrcModelFld*)fldModel->base.next;
    }
    work.collector.mode = 0;
    gridX = 0;
    if (K_Scene_IsRandomDungeonFloor() != 0)
    {
        gridX = (s32)((s32)(pos->x + 400.0f) / 800.0f) / 4;
    }
    gridZ = 0;
    if (K_Scene_IsRandomDungeonFloor() != 0)
    {
        gridZ = (s32)((s32)(pos->z + 400.0f) / 800.0f) / 4;
    }
    for (i = 0; i < 4; i++)
    {
        if (K_FldUnit_IsPcActive(i))
        {
            if (resTypeId != gFldUnitsPc[i].resrc->base.resTypeId)
            {
                if (gFldUnitsPc[i].resrc->baseMdl != NULL)
                {
                    func_004916d0(mdlGetClump(gFldUnitsPc[i].resrc->baseMdl), FldFrame_SphereAtomicCallback, &work.collector);
                }
                if (resTypeId == 0x400)
                {
                    RwV3d heroPos;
                    RwV3d unitPos;
                    RwV3d dir;

                    heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
                    unitPos = mdlGetMatrix(gFldUnitsPc[i].mdl)->pos;
                    dir.x = unitPos.x - heroPos.x;
                    dir.y = unitPos.y - heroPos.y;
                    dir.z = unitPos.z - heroPos.z;
                    if (RwV3dNormalize(&dir, &dir) < 97.0f)
                    {
                        if (K_FldFrame_GetMovePointCount(gFldUnitsPc[i].moverTask) == 0 && datUnitIsGenusDefeated(gFldUnitsPc[i].genusBase) == 0 &&
                            Y_Misc_GetUnitThinkMode(&gFldUnitsPc[i]) != 5)
                        {
                            dir.x *= 50.0f;
                            dir.y *= 50.0f;
                            dir.z *= 50.0f;
                            dir.x += unitPos.x;
                            dir.y += unitPos.y;
                            dir.z += unitPos.z;
                            K_FldFrame_AddPushPoint(gFldUnitsPc[i].moverTask, &dir, gFldPadDefaultMoveSpeed);
                        }
                    }
                }
            }
        }
    }
    if ((resTypeId & 0x3ff) < 100)
    {
        i = 0;
        for (;;)
        {
            FldUnit* unit = gFldEventUnitGrid.cells[gridZ][gridX].units[i];

            if (unit == NULL)
            {
                break;
            }
            if (K_FldUnit_HasResources(unit) && (unit->resrc->base.flags & RESRC_FLAG_VISIBLE) && unit->resrc->baseMdl != NULL)
            {
                func_004916d0(mdlGetClump(unit->resrc->baseMdl), FldFrame_SphereAtomicCallback, &work.collector);
            }
            i++;
        }
    }
    while (npcModel != NULL)
    {
        if ((npcModel->base.flags & RESRC_FLAG_VISIBLE) && npcModel->baseMdl != NULL)
        {
            func_004916d0(mdlGetClump(npcModel->baseMdl), FldFrame_SphereAtomicCallback, &work.collector);
        }
        npcModel = (ResrcModelNpc*)npcModel->base.next;
    }
    for (i = 0; gFldEventUnitGrid.cells[gridZ][gridX].entries[i] != NULL; i++)
    {
        if (gFldEventUnitGrid.cells[gridZ][gridX].entries[i]->active != 0)
        {
            func_004916d0(mdlGetClump(gFldEventUnitGrid.cells[gridZ][gridX].entries[i]->shadowMdl),
                          FldFrame_SphereAtomicCallback, &work.collector);
        }
    }
    if (gFldEventUnitGrid.cells[gridZ][gridX].teleport != NULL)
    {
        if (gFldEventUnitGrid.cells[gridZ][gridX].teleport->shadowMdl != NULL)
        {
            func_004916d0(mdlGetClump(gFldEventUnitGrid.cells[gridZ][gridX].teleport->shadowMdl),
                          FldFrame_SphereAtomicCallback, &work.collector);
        }
    }
    i = 0;
    allFlagged = 1;
    for (; i < work.collector.count; i++)
    {
        if (work.collector.flags[i] == 0)
        {
            allFlagged = 0;
            break;
        }
    }
    for (i = 0; i < work.collector.count; i++)
    {
        if (work.collector.distances[i] < gFltMax)
        {
            RwV3d delta;
            f32 dot;
            f32 sideDot;
            f32 zero;
            f32 adjustX;
            f32 adjustY;
            f32 adjustZ;

            delta.x = query.t.sphere.center.x - work.collector.points[i].x;
            delta.y = query.t.sphere.center.y - work.collector.points[i].y;
            delta.z = query.t.sphere.center.z - work.collector.points[i].z;
            RwV3dNormalize(&delta, &delta);
            adjustX = delta.x * (query.t.sphere.radius - work.collector.distances[i]);
            adjustY = delta.y * (query.t.sphere.radius - work.collector.distances[i]);
            adjustZ = delta.z * (query.t.sphere.radius - work.collector.distances[i]);
            sideDot = -1.0f;
            if (allFlagged == 1)
            {
                sideDot = translation->x * work.collector.normals[i].x + translation->y * work.collector.normals[i].y + translation->z * work.collector.normals[i].z;
            }
            dot = translation->x * delta.x + translation->y * delta.y + translation->z * delta.z;
            if ((dot < 0.0f || work.collector.flags[i] == 1) && sideDot < 0.0f)
            {
                translation->x += adjustX;
                translation->y += adjustY;
                translation->z += adjustZ;
                result = 1;
            }
            zero = 0.0f;
            if (translation->x == zero && translation->y == zero && translation->z == zero)
            {
                translation->x += adjustX;
                translation->y += adjustY;
                translation->z += adjustZ;
                result = 1;
            }
        }
    }
    {
        RwV3d direction;

        if (RwV3dNormalize(&direction, translation) > 9.0f)
        {
            translation->x = 8.5f * direction.x;
            translation->y = 8.5f * direction.y;
            translation->z = 8.5f * direction.z;
        }
    }
    return result;
}
#pragma pop

/* Collision step for a controlled model: with a static field world it sweeps the sphere through it
 * (FldFrame_SphereSweepWorld), otherwise it picks the collision world of the unit's grid cell (dungeon floors: the
 * FLD resource of the cell) or the field's dynamic one and resolves the move with FldFrame_ResolveSphereMove. */
// FUN_001ac750
void K_FldFrame_HandleCollis(const RwV3d* pos, RwV3d* translation, f32 sphereCollisRadius,
                             u16 resTypeId)
{
    Resrc* res;
    void* collisionWorld;
    Resrc* fldRes;
    s32 xGrid;
    s32 zGrid;
    u32 gridResTypeId;
    u32 hit;

    if (K_Field_Get()->rcRes[0]->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD)
    {
        FldFrame_SphereSweepWorld(K_Field_Get()->rcRes[0]->staticCollision,
                                  pos, translation, sphereCollisRadius);
        return;
    }

    collisionWorld = NULL;
    if (K_Scene_IsRandomDungeonFloor() == true ||
        (gMtScene->fldMajorId >= FLD_MAJOR_BOSS_FIRST && gMtScene->fldMajorId < FLD_MAJOR_ANSWER_BOSS_LAST + 1))
    {
        fldRes = MT_Scene_GetResListHead(RESRC_TYPE_FLD);
        res = MT_Scene_GetRes(resTypeId);
        if (RESRC_GET_TYPE(resTypeId) == RESRC_TYPE_MODELCHAR)
        {
            xGrid = K_FldFrame_CtlGetXGrid(((ResrcModelChar*)res)->collisCtlTask);
            zGrid = K_FldFrame_CtlGetZGrid(((ResrcModelChar*)res)->collisCtlTask);
        }
        else
        {
            xGrid = K_FldFrame_CtlGetXGrid(((ResrcModelNpc*)res)->collisCtlTask);
            zGrid = K_FldFrame_CtlGetZGrid(((ResrcModelNpc*)res)->collisCtlTask);
        }
        gridResTypeId = K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId;

        while (fldRes != NULL)
        {
            if (fldRes->resTypeId == gridResTypeId)
            {
                collisionWorld = ((FldFrameResourceCollision*)((ResrcFld*)fldRes)->fieldData)->collisionWorld;
                break;
            }
            fldRes = fldRes->next;
        }
    }
    else
    {
        collisionWorld = K_Field_Get()->rcRes[0]->collisionWorld;
    }

    FldFrame_ResolveSphereMove(collisionWorld, pos, translation, sphereCollisRadius, resTypeId);
}

#pragma opt_propagation off
/* Triangle callback of the sector raycast: intersects the line with the triangle's plane and stores the hit point
 * (always counts as a hit, ends the walk by returning NULL). */
// FUN_001ac950
void* FldFrame_RaycastSector(const RwV3d* line, void* unused,
                    const void* triangle, FldFrameRaycast* raycast)
{
    const FldFrameCollisionTriangle* candidate;
    const RwV3d* normal;
    const RwV3d* vertex;
    RwLine lineCopy;
    f32 startX;
    f32 deltaX;
    f32 startY;
    f32 deltaY;
    f32 startZ;
    f32 deltaZ;
    f32 normalX;
    f32 normalY;
    f32 normalZ;
    f32 numerator;
    f32 denominator;
    f32 fraction;

    lineCopy = *(const RwLine*)line;
    startX = lineCopy.start.x;
    deltaX = startX - lineCopy.end.x;
    startY = lineCopy.start.y;
    deltaY = startY - lineCopy.end.y;
    startZ = lineCopy.start.z;
    deltaZ = startZ - lineCopy.end.z;
    normal = (const RwV3d*)triangle;
    normalY = normal->y;
    normalX = normal->x;
    normalZ = normal->z;
    denominator = normalX * deltaX + normalY * deltaY + normalZ * deltaZ;
    candidate = (const FldFrameCollisionTriangle*)triangle;
    vertex = candidate->vertices[0];
    numerator = -(-(normalX * vertex->x + normalY * vertex->y +
                    normalZ * vertex->z) +
                   (normalX * startX + normalY * startY +
                    normalZ * startZ));
    fraction = numerator / denominator;
    raycast->hitPointDst->x = fraction * deltaX + startX;
    raycast->hitPointDst->y = fraction * deltaY + startY;
    raycast->hitPointDst->z = fraction * deltaZ + startZ;
    raycast->didHit = 1;
    return NULL;
}
#pragma opt_propagation on

// FUN_001aca40
void* FldFrame_RaycastHitCallback(f32 fraction, const RwV3d* line,
                    void* unused, FldFrameRaycast* raycast)
{
    RwLine lineCopy;
    RwV3d segment;

    lineCopy = *(const RwLine*)line;
    if (raycast->nearestFraction > fraction)
    {
        segment.x = lineCopy.end.x - lineCopy.start.x;
        segment.y = lineCopy.end.y - lineCopy.start.y;
        segment.z = lineCopy.end.z - lineCopy.start.z;
        segment.x *= fraction;
        segment.y *= fraction;
        segment.z *= fraction;
        segment.x += lineCopy.start.x;
        segment.y += lineCopy.start.y;
        segment.z += lineCopy.start.z;
        *raycast->hitPointDst = segment;
        raycast->didHit = true;
        raycast->nearestFraction = fraction;
    }
    return unused;
}

// FUN_001acb20
void* FldFrame_RaycastAtomicCallback(void* collisionWorld, FldFrameRaycast* raycast)
{
    raycast->hitObject = collisionWorld;
    func_00464120(collisionWorld, &raycast->intersection,
                  FldFrame_RaycastHitCallback, raycast);
    return collisionWorld;
}

// FUN_001acb70
u32 FldFrame_RaycastWorld(void* collisionWorld, const RwLine* line,
                  RwV3d* hitPointDst)
{
    RwLine lineCopy;
    RpIntersection intersection;
    FldFrameRaycast raycast;

    lineCopy = *line;
    raycast.hitPointDst = hitPointDst;
    raycast.didHit = false;
    raycast.nearestFraction = gFltMax;
    intersection.type = 1;
    intersection.t.line = lineCopy;
    raycast.intersection = intersection;

    if (collisionWorld == NULL)
    {
        return false;
    }
    RpClumpForAllAtomics(collisionWorld, FldFrame_RaycastAtomicCallback, &raycast);
    return raycast.didHit;
}

// FUN_001acc30
u32 K_FldFrame_Raycast(RwLine line, RwV3d* hitPointDst)
{
    RpIntersection staticIntersection;
    FldFrameRaycast staticRaycast;
    RpIntersection intersection;
    FldFrameRaycast raycast;
    void* collisionWorld;
    Resrc* fldRes;
    s32 xGrid;
    s32 zGrid;
    u32 gridResTypeId;
    u32 hit;

    if (K_Field_Get()->rcRes[0]->flags & FLDFRAME_COLLIS_FLAG_STATICWORLD)
    {
        void* staticCollision = K_Field_Get()->rcRes[0]->staticCollision;

        staticRaycast.hitPointDst = hitPointDst;
        staticRaycast.didHit = false;
        staticIntersection.type = 1; // rpINTERSECTLINE
        staticIntersection.t.line = line;
        if (staticCollision == NULL)
        {
            hit = false;
        }
        else
        {
            func_00464020(staticCollision, &staticIntersection, FldFrame_RaycastSector, &staticRaycast);
            hit = staticRaycast.didHit;
        }
        return hit;
    }

    collisionWorld = NULL;
    if (K_Scene_IsRandomDungeonFloor() == true ||
        (gMtScene->fldMajorId >= FLD_MAJOR_BOSS_FIRST && gMtScene->fldMajorId < FLD_MAJOR_ANSWER_BOSS_LAST + 1))
    {
        fldRes = MT_Scene_GetResListHead(RESRC_TYPE_FLD);
        zGrid = (400.0f + line.start.z) / 800.0f;
        xGrid = (400.0f + line.start.x) / 800.0f;
        gridResTypeId = K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId;
        while (fldRes != NULL)
        {
            if (fldRes->resTypeId == gridResTypeId)
            {
                collisionWorld = ((FldFrameResourceCollision*)((ResrcFld*)fldRes)->fieldData)->collisionWorld;
                break;
            }
            fldRes = fldRes->next;
        }
    }
    else
    {
        collisionWorld = K_Field_Get()->rcRes[0]->collisionWorld;
    }

    raycast.hitPointDst = hitPointDst;
    raycast.didHit = false;
    raycast.nearestFraction = gFltMax;
    intersection.type = 1; // rpINTERSECTLINE
    intersection.t.line = line;
    raycast.intersection = intersection;
    if (collisionWorld == NULL)
    {
        return false;
    }
    RpClumpForAllAtomics(collisionWorld, FldFrame_RaycastAtomicCallback, &raycast);
    return raycast.didHit;
}

/* When the hit triangle's material carries the 'per3TrnsWall' user data, adds the clump's items to the output table
 * (max 64, no duplicates). */
// FUN_001ace90
void* FldFrame_TransWallClumpTriangleCallback(void* resource, RpCollisionTriangle* triangle, FldFrameMaterialSet* set)
{
    FldFrameMaterialWork* work;
    RpTriangle* indices;
    FldFrameResourceTable* table;
    void** slot;
    RpMaterial* item;
    s32 count;
    s32 j;
    s32 i;
    u16 index;
    work = set->link->work;
    indices = work->indices;
    work->flags |= 0x40;
    index = indices[triangle->index].matIndex;
    item = work->items[index];
    if (!K_Clump_MatUsrDataHasData(item, sFldFrameMaterialName))
    {
        return triangle;
    }

    count = work->itemCount;
    i = 0;
    while (i < count)
    {
        item = work->items[i];
        j = 0;
        while (j < 0x40)
        {
            table = set->table;
            slot = &table->items[j];
            if (*slot == NULL)
            {
                *slot = item;
                table = set->table;
                table->count++;
                break;
            }
            if (*slot == item)
            {
                break;
            }
            j++;
        }
        i++;
    }
    return triangle;
}

/*
 * The collision package passes triangle data as a small, engine-private
 * record.  Keeping the record definition here makes the callback code
 * readable without exposing that implementation detail in the public header.
 */















// FUN_001acfc0
void* FldFrame_TransWallAtomicCallback(void* resource, FldFrameMaterialSet* set)
{
    RwSphere* sphere;

    func_004912b0(resource);
    sphere = func_004912b0(resource);
    if (RwCameraFrustumTestSphere((RwCamera*)rwGlobals.currCamera, sphere) != rwSPHEREOUTSIDE)
    {
        set->link = (FldFrameMaterialLink*)resource;
        func_00464120(resource, set->intersection, FldFrame_TransWallClumpTriangleCallback, set);
    }
    return resource;
}

// FUN_001ad050
void K_FldFrame_FindTransWallsInClump(RpClump* collisionWorld, const RwSphere* sphere, const RwLine* line, FldFrameAtomicOutput* result)
{
    struct
    {
        void* output;
        RwLine line;
        u32 directionMode;
        RwSphere sphere;
        u32 pad_0030;
    } resources;

    memset(&resources, 0, sizeof(resources));
    resources.directionMode = 1;
    resources.line = *line;
    resources.sphere = *sphere;
    resources.output = result;
    RpClumpForAllAtomics(collisionWorld, FldFrame_TransWallAtomicCallback, &resources);
}

/* When the hit triangle's material carries 'per3TrnsWall', stores the query's atomic in the output (max 64, no
 * duplicates). */
// FUN_001ad120
void* FldFrame_TransWallAtomicTriangleCallback(void* unused, RpCollisionTriangle* triangle, FldFrameAtomicQuery* query)
{
    FldFrameGeometry* geometry;
    FldFrameTriangle* triangles;
    u16 matIndex;
    FldFrameAtomicOutput* output;
    RpMaterial* material;
    s32 i;

    geometry = ((FldFrameAtomic*)query->atomic)->geometry;
    triangles = geometry->triangles;
    geometry->flags |= 0x40;
    matIndex = triangles[triangle->index].matIndex;
    material = geometry->materials[matIndex];
    if (!K_Clump_MatUsrDataHasData(material, sFldFrameMaterialName))
    {
        return triangle;
    }

    for (i = 0; i < 64; i++)
    {
        void** slot;

        output = query->output;
        slot = &output->atomics[i];
        if (output->atomics[i] == NULL)
        {
            *slot = query->atomic;
            query->output->count++;
            break;
        }
        if (output->atomics[i] == query->atomic)
        {
            break;
        }
    }
    return triangle;
}

// FUN_001ad220
void K_FldFrame_FindTransWallsInAtomic(DungeonNode* object, const RwLine* line, FldFrameAtomicOutput* result)
{
    FldFrameAtomicQuery query;
    RwSphere* sphere;

    memset(&query, 0, sizeof(query));
    query.intersection.type = 1; // rpINTERSECTLINE
    query.intersection.t.line = *line;
    query.output = result;
    sphere = func_004912b0(object->atomic);
    if (RwCameraFrustumTestSphere((RwCamera*)rwGlobals.currCamera, sphere) != rwSPHEREOUTSIDE)
    {
        query.atomic = object->atomic;
        func_00464120(query.atomic, &query.intersection,
                      FldFrame_TransWallAtomicTriangleCallback, &query);
    }
}
// FUN_001ad2f0
void* K_FldFrame_UpdateCtlTask(KwlnTask* collisCtlTask)
{
    CollisCtl* ctl;
    ResrcModelChar* charList; // unused
    ResrcModelNpc* npcList;   // unused
    RwMatrix* mdlMatrix;
    RwLine line;
    RwV3d hitPoint;
    RwV3d translation;
    RwV3d pos;
    s32 i;

    ctl = (CollisCtl*)collisCtlTask->workData;

    charList = (ResrcModelChar*)MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    npcList = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);

    if (ctl->flags & COLLISCTL_FLAG_NOUPDATE)
    {
        return KWLNTASK_CONTINUE;
    }

    switch (ctl->state)
    {
        case COLLISCTL_STATE_DIRTY:
            mdlMatrix = mdlGetMatrix(ctl->mdl);
            pos = mdlMatrix->pos;

            if (ctl->flags & COLLISCTL_FLAG_GROUNDSNAP && 
                !(ctl->flags & COLLISCTL_FLAG_NOCOLLIS))
            {
                line.start = line.end = pos;

                if (K_Scene_IsRandomDungeonFloor())
                {
                    line.start.y += 600.0f;
                }
                else
                {
                    line.start.y += 200.0f;
                }

                line.end.y -= 1000.0f;

                if (K_FldFrame_Raycast(line, &hitPoint) == true)
                {
                    ctl->velocity.y = -(pos.y - hitPoint.y);
                }
            }

            for (i = 0; i < COLLISCTL_SUBSTEPS; i++)
            {
                translation.x = ctl->velocity.x / COLLISCTL_SUBSTEPS;
                translation.y = ctl->velocity.y / COLLISCTL_SUBSTEPS;
                translation.z = ctl->velocity.z / COLLISCTL_SUBSTEPS;

                pos = mdlGetMatrix(ctl->mdl)->pos;
                pos.y += ctl->sphereCollisRadius;

                if (!(ctl->flags & COLLISCTL_FLAG_NOCOLLIS))
                {
                    K_FldFrame_HandleCollis(&pos, &translation, ctl->sphereCollisRadius, ctl->resTypeId);
                }

                mdlTranslate(ctl->mdl, &translation, rwCOMBINEPOSTCONCAT);
            }

            ctl->xGrid = (mdlMatrix->pos.x + 400.0f) / 800.0f;
            ctl->zGrid = (mdlMatrix->pos.z + 400.0f) / 800.0f;

            if (RESRC_GET_ID(ctl->resTypeId) < 100)
            {
                K_Footstep_Update(ctl->mdl, ctl->charId, ctl->resTypeId);
            }

            ctl->state++; // COLLISCTL_STATE_NOTDIRTY
            break;

        case COLLISCTL_STATE_NOTDIRTY:
            mdlMatrix = mdlGetMatrix(ctl->mdl);

            if (ctl->flags & COLLISCTL_FLAG_DEBUGDRAW)
            {
                K_FldFrame_CollisSphereSetDrawEnabled(collisCtlTask->child, true);
            }
            else
            {
                K_FldFrame_CollisSphereSetDrawEnabled(collisCtlTask->child, false);
            }
            break;
        
        case COLLISCTL_STATE_IDLE: break;
    }

    return KWLNTASK_CONTINUE;
}


// Remaining: post-grid collision processing (type1 walk, final apply, dampening)
// FUN_001ad630
void K_FldFrame_DestroyCtlTask(KwlnTask* collisCtlTask)
{
    RwFree(collisCtlTask->workData);
}
/* measured: K_FldFrame_CreateCtlTask nd 58 -> 0; hoist the two unit table bases. */
#pragma push
#pragma opt_loop_invariants on
/* Creates the 'collision controler' task of a character or npc resource: the work keeps the resource id, sphere
 * radius, the model and (for characters) the matching party / enemy unit with its charId, and a collision-sphere
 * debug child task. */
// FUN_001ad660
KwlnTask* K_FldFrame_CreateCtlTask(KwlnTask* parent, u32 resTypeId, s32 unused, f32 sphereCollisRadius)
{
    KwlnTask* task;
    CollisCtl* ctl;
    Resrc* res;
    s32 i;
    FldUnit* units;

    ctl = RwCalloc(1, sizeof(CollisCtl), rwMEMHINTDUR_GLOBAL);
    if (ctl == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          "collision controler",
                                          K_FldFrame_UpdateCtlTask,
                                          K_FldFrame_DestroyCtlTask,
                                          ctl);

    ctl->state = COLLISCTL_STATE_NOTDIRTY;
    ctl->resTypeId = resTypeId;
    ctl->sphereCollisRadius = sphereCollisRadius;
    ctl->unused0024 = 0;

    if (RESRC_GET_TYPE(resTypeId) == RESRC_TYPE_MODELCHAR)
    {
        res = MT_Scene_GetRes(resTypeId);
        if (res != NULL)
        {
            ctl->mdl = ((ResrcModelChar*)res)->mdl;
        }
        for (i = 0; i < FLDUNIT_PC_MAX; i++)
        {
            units = &gFldUnitsPc[i];
            if (units->genusBase != NULL &&
                units->mdl == ((ResrcModelChar*)res)->mdl)
            {
                ctl->charId = gFldUnitsPc[i].charId;
                ctl->fldUnit = units;
                break;
            }
        }

        for (i = 0; i < FLDUNIT_EC_MAX; i++)
        {
            units = &gFldUnitsEc[i];
            if (units->genusBase != NULL &&
                units->mdl == ((ResrcModelChar*)res)->mdl)
            {
                ctl->charId = gFldUnitsEc[i].charId;
                ctl->fldUnit = units;
                break;
            }
        }
    }
    else if (RESRC_GET_TYPE(resTypeId) == RESRC_TYPE_MODELNPC)
    {
        res = MT_Scene_GetRes(resTypeId);
        if (res != NULL)
        {
            ctl->mdl = ((ResrcModelNpc*)res)->mdl;
        }
    }

    K_FldFrame_CreateCollisSphereTask(task);

    return task;
}
#pragma pop

// FUN_001ad870
void K_FldFrame_CtlSetFlags(KwlnTask* collisCtlTask, u32 flags)
{
    ((CollisCtl*)collisCtlTask->workData)->flags |= flags;
}

// FUN_001ad890
void K_FldFrame_CtlClearFlags(KwlnTask* collisCtlTask, u32 flags)
{
    ((CollisCtl*)collisCtlTask->workData)->flags &= ~flags;
}

// FUN_001ad8b0
f32 K_FldFrame_CtlGetSphereCollisRadius(KwlnTask* collisCtlTask)
{
    return ((CollisCtl*)collisCtlTask->workData)->sphereCollisRadius;
}

// FUN_001ad8c0
void K_FldFrame_CtlSetSphereCollisRadius(KwlnTask* collisCtlTask, f32 radius)
{
    CollisCtl* ctl;

    ctl = (CollisCtl*)collisCtlTask->workData;
    ctl->sphereCollisRadius = radius;

    if (radius == 0.0f)
    {
        ctl->flags |= COLLISCTL_FLAG_NOCOLLIS;
        return;
    }

    ctl->flags &= ~COLLISCTL_FLAG_NOCOLLIS;
}

// FUN_001ad910
s32 K_FldFrame_CtlGetXGrid(KwlnTask* collisCtlTask)
{
    return ((CollisCtl*)collisCtlTask->workData)->xGrid;
}

// FUN_001ad920
s32 K_FldFrame_CtlGetZGrid(KwlnTask* collisCtlTask)
{
    return ((CollisCtl*)collisCtlTask->workData)->zGrid;
}

// FUN_001ad930
u32 K_FldFrame_CtlGetTotalDist(KwlnTask* collisCtlTask)
{
    return ((CollisCtl*)collisCtlTask->workData)->totalDist;
}

// FUN_001ad940
RwV3d K_FldFrame_CtlGetPos(KwlnTask* collisCtlTask)
{
    CollisCtl* ctl = (CollisCtl*)collisCtlTask->workData;
    RwV3d vec = {0};

    if (ctl->mdl != NULL)
    {
        vec = mdlGetMatrix(ctl->mdl)->pos;
    }

    return vec;
}

/* Replaces the rotation of the controlled model with `mat` while keeping its position: zeroes the position, copies
 * right / up / at, re-applies the unit's scale and restores the position. */
// FUN_001ad9e0
void K_FldFrame_CtlUpdateMdlMat(KwlnTask* collisCtlTask, const RwMatrix* mat)
{
    CollisCtl* ctl = (CollisCtl*)collisCtlTask->workData;
    RwV3d originalPos;
    RwV3d zeroPos = {0};
    RwMatrixTolerance initialTolerance;
    RwMatrixTolerance rotatedTolerance;
    RwMatrixTolerance finalTolerance;

    if (ctl->mdl != NULL)
    {
        originalPos = mdlGetMatrix(ctl->mdl)->pos;
        mdlGetMatrix(ctl->mdl)->pos = zeroPos;
        RwEngineGetMatrixTolerances(&initialTolerance);
        RwMatrixOptimize(mdlGetMatrix(ctl->mdl), &initialTolerance);
        RwMatrixUpdate(mdlGetMatrix(ctl->mdl));

        mdlGetMatrix(ctl->mdl)->right = mat->right;
        mdlGetMatrix(ctl->mdl)->up = mat->up;
        mdlGetMatrix(ctl->mdl)->at = mat->at;
        RwEngineGetMatrixTolerances(&rotatedTolerance);
        RwMatrixOptimize(mdlGetMatrix(ctl->mdl), &rotatedTolerance);
        RwMatrixUpdate(mdlGetMatrix(ctl->mdl));

        if (ctl->fldUnit != NULL)
        {
            mdlScale(ctl->mdl, &gFldUnitScales[ctl->fldUnit->scaleIdx], rwCOMBINEPOSTCONCAT);
        }

        mdlGetMatrix(ctl->mdl)->pos = originalPos;
        RwEngineGetMatrixTolerances(&finalTolerance);
        RwMatrixOptimize(mdlGetMatrix(ctl->mdl), &finalTolerance);
        RwMatrixUpdate(mdlGetMatrix(ctl->mdl));
    }
}

// FUN_001adc20
void K_FldFrame_CtlSetPosition(KwlnTask* collisCtlTask, const RwV3d* position)
{
    CollisCtl* ctl;
    RwMatrixTolerance tolerance;

    ctl = (CollisCtl*)collisCtlTask->workData;
    if (ctl->mdl == NULL)
    {
        return;
    }

    mdlGetMatrix(ctl->mdl)->pos = *position;
    RwEngineGetMatrixTolerances(&tolerance);
    RwMatrixOptimize(mdlGetMatrix(ctl->mdl), &tolerance);
    RwMatrixUpdate(mdlGetMatrix(ctl->mdl));
    ctl->xGrid = (mdlGetMatrix(ctl->mdl)->pos.x + 400.0f) / 800.0f;
    ctl->zGrid = (mdlGetMatrix(ctl->mdl)->pos.z + 400.0f) / 800.0f;
}
// FUN_001add40
void K_FldFrame_UpdateCollisGrid(KwlnTask* collisCtlTask)
{
    CollisCtl* ctl;

    ctl = (CollisCtl*)collisCtlTask->workData;
    ctl->xGrid = (mdlGetMatrix(ctl->mdl)->pos.x + 400.0f) / 800.0f;
    ctl->zGrid = (mdlGetMatrix(ctl->mdl)->pos.z + 400.0f) / 800.0f;

}


// FUN_001addf0
void K_FldFrame_CtlMoveInDir(f32 dist, KwlnTask* collisCtlTask, const RwV3d* normalizedDir)
{
    CollisCtl* ctl;
    RwV3d velocity;

    ctl = (CollisCtl*)collisCtlTask->workData;
    velocity = *normalizedDir;

    if (ctl->state == COLLISCTL_STATE_NOTDIRTY)
    {
        velocity.x *= dist;
        velocity.y *= dist;
        velocity.z *= dist;
        
        ctl->totalDist += (u32)dist;
        ctl->velocity = velocity;

        ctl->state = COLLISCTL_STATE_DIRTY;
    }
}





/* The retail code uses these engine entry points through the split executable. */










































/* measured: retail inlines K_FldFrame_CtlMoveForward and K_FldFrame_CtlRotate into the collis mover update (K_FldFrame_UpdateCollisMoverTask) with no jal; auto_inline on around
 * their two definitions does that (535 -> 176 edit instructions on the first typed draft); the unit itself is not built with -inline auto. */
#pragma push
#pragma auto_inline on
// FUN_001adec0
void K_FldFrame_CtlMoveForward(KwlnTask* collisCtlTask, f32 dist)
{
    CollisCtl* ctl = (CollisCtl*)collisCtlTask->workData;
    RwV3d velocity = {0};

    if (ctl->state == COLLISCTL_STATE_NOTDIRTY)
    {
        velocity = mdlGetMatrix(ctl->mdl)->at;
        RwV3dNormalize(&velocity, &velocity);
        
        velocity.x *= dist;
        velocity.y *= dist;
        velocity.z *= dist;

        ctl->totalDist += (u32)dist;
        ctl->velocity = velocity;

        ctl->state = COLLISCTL_STATE_DIRTY;
    }
}

// FUN_001adff0
void K_FldFrame_CtlRotate(KwlnTask* collisCtlTask, const RwV3d* axis, f32 angle)
{
    CollisCtl* ctl;
    RwV3d originalPos;
    RwV3d negPos;

    ctl = (CollisCtl*)collisCtlTask->workData;

    if (ctl->mdl != NULL)
    {
        originalPos = mdlGetMatrix(ctl->mdl)->pos;

        negPos.x = originalPos.x * -1.0f;
        negPos.y = originalPos.y * -1.0f;
        negPos.z = originalPos.z * -1.0f;

        mdlTranslate(ctl->mdl, &negPos, rwCOMBINEPOSTCONCAT); // basically just do pos + (-pos) = (0, 0, 0)
        mdlRotate(ctl->mdl, axis, angle, rwCOMBINEPOSTCONCAT);
        mdlTranslate(ctl->mdl, &originalPos, rwCOMBINEPOSTCONCAT);
    }
}
#pragma pop

/* Raycasts 800 units down from the model (+ sphere radius) and moves the model to the hit point + 3 with a refreshed
 * grid cell. */
// FUN_001ae0d0
void K_FldFrame_SnapToGround(KwlnTask* collisCtlTask)
{
    CollisCtl* ctl;
    RwMatrix* matrix;
    RwLine line;
    RwV3d hitPoint;
    RwMatrixTolerance tolerance;

    ctl = (CollisCtl*)collisCtlTask->workData;
    matrix = mdlGetMatrix(ctl->mdl);
    line.end = matrix->pos;
    line.start = line.end;
    line.start.y += ctl->sphereCollisRadius;
    line.end.y -= 800.0f;
    if (K_FldFrame_Raycast(line, &hitPoint) == true)
    {
        hitPoint.y += 3.0f;
        ctl = (CollisCtl*)collisCtlTask->workData;
        if (ctl->mdl != NULL)
        {
            mdlGetMatrix(ctl->mdl)->pos = hitPoint;
            RwEngineGetMatrixTolerances(&tolerance);
            RwMatrixOptimize(mdlGetMatrix(ctl->mdl), &tolerance);
            RwMatrixUpdate(mdlGetMatrix(ctl->mdl));
            ctl->xGrid = (mdlGetMatrix(ctl->mdl)->pos.x + 400.0f) / 800.0f;
            ctl->zGrid = (mdlGetMatrix(ctl->mdl)->pos.z + 400.0f) / 800.0f;
        }
    }
}

/* measured: keep the separate model-position snapshot and sphere-center copy (opt_propagation off, nd 101 -> 0). */
#pragma push
#pragma opt_propagation off
/* Debug draw child of the collision controller: while drawEnabled is set it draws the controlled model's collision
 * sphere (radius at y + radius) in a debug colour. */
// FUN_001ae290
void* K_FldFrame_UpdateCollisSphereTask(KwlnTask* collisSphereTask)
{
    CollisSphereDebug* debug;
    CollisCtl* ctl;
    f32 radius;

    debug = (CollisSphereDebug*)collisSphereTask->workData;
    ctl = (CollisCtl*)collisSphereTask->parent->workData;
    radius = ctl->sphereCollisRadius;

    {
        RwV3d spherePos;
        RwV3d modelPos;
        RwV3d pos = {0};
        RwRGBA color;

        if (ctl->mdl != NULL)
        {
            pos = mdlGetMatrix(ctl->mdl)->pos;
        }

        modelPos = pos;
        spherePos = modelPos;
        color = sCollisionSphereColor;

        if (debug->drawEnabled == 0)
        {
            return KWLNTASK_CONTINUE;
        }

        spherePos.y += radius;
        if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
        {
            primSphereLine3D(&spherePos, radius, &color, true);
            RwCameraEndUpdate(kwlnGetMainCamera());
        }
    }

    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_001ae3c0
void K_FldFrame_DestroyCollisSphereTask(KwlnTask* collisSphereTask)
{
    RwFree(collisSphereTask->workData);
}

// FUN_001ae3f0
KwlnTask* K_FldFrame_CreateCollisSphereTask(KwlnTask* parent)
{
    CollisSphereDebug* work;

    work = RwCalloc(1, sizeof(CollisSphereDebug), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    return kwlnTaskCreate(parent,
                          "collis sphere",
                          KWLN_PRIO_FIELD_TRANS_PLUS_1,
                          K_FldFrame_UpdateCollisSphereTask,
                          K_FldFrame_DestroyCollisSphereTask,
                          work);
}

// FUN_001ae470
void K_FldFrame_CollisSphereSetDrawEnabled(KwlnTask* collisSphereTask, u32 drawEnabled)
{
    ((CollisSphereDebug*)collisSphereTask->workData)->drawEnabled = drawEnabled;
}

#pragma opt_loop_invariants on

/* Removes the first queued point of a mover's path, destroying its debug draw task, and shifts the rest down. */
// FUN_001ae480
u32 K_FldFrame_PopMovePoint(KwlnTask* task)
{
    FldFrameMoveWork* work;
    s32 i;

    work = (FldFrameMoveWork*)task->workData;
    if (work->pointCount > 0)
    {
        if ((work->flags & FLDFRAME_MOVER_FLAG_DRAW_POINTS) != 0 &&
            work->points[0].drawTask != NULL)
        {
            kwlnTaskDestroyWithHierarchy(work->points[0].drawTask);
            work->points[0].drawTask = NULL;
        }
        memset(&work->points[0], 0, sizeof(FldFrameMovePoint));
        work->pointCount--;
        for (i = 0; i < work->pointCount; i++)
        {
            work->points[i] = work->points[i + 1];
            work->points[i + 1].drawTask = NULL;
        }
        return true;
    }
    return false;
}
#pragma opt_loop_invariants reset

void* K_FldFrame_UpdateCollisMoverTask(KwlnTask* task);
#pragma push
#pragma opt_loop_invariants on
/* Collision mover task update. States: 0 create the draw matrix; 1 idle, picks the next state from the first queued
 * point's kind; 2 move the pending points into the path and aim at the first point; 3 turn in place, then 4 walk toward it;
 * 5 wait and look around; 6 aim at the point, 7 turn over `duration` frames; 8 finished.
 * measured: opt_loop_invariants on gives retail's base-first element addresses in the pending-point copy loops (127 -> 119
 * edit instructions at that point; the rest were locals). K_FldFrame_CtlRotate and K_FldFrame_CtlMoveForward are inlined
 * (unit flag -inline auto, config/cflags.txt). */
// FUN_001ae580
void* K_FldFrame_UpdateCollisMoverTask(KwlnTask* task)
{
    FldFrameMoveWork* work = (FldFrameMoveWork*)task->workData;
    RwRGBA debugColor;
    RwV3d axisY = {0.0f, 1.0f, 0.0f};
    RwV3d forward = {0.0f, 0.0f, 1.0f};
    RwV3d target;
    RwV3d controlPoints[9];
    void* curve;
    s32 i;
    s32 j;
    s32 k;
    s32 index;
    s32 animationId;
    f32 angle;
    f32 current;
    f32 heading;
    f32 wrapped;
    f32 direct;
    f32 step;
    f32 speed;
    f32 pitch;

    if (work->mode == 1)
    {
        return NULL;
    }
    switch (work->state)
    {
    case 0:
        work->drawMatrix = RwMatrixCreate();
        work->state++;
        break;
    case 1:
        if (work->pointCount > 0 || work->pendingPointCount > 0)
        {
            if (work->points[0].kind == FLDFRAME_MOVEPOINT_WAIT || work->points[0].kind == FLDFRAME_MOVEPOINT_PRESERVED_WAIT)
            {
                if (RESRC_GET_ID(work->resource->base.resTypeId) < 100)
                {
                    mdlAnimSet(work->resource->mdl, 0, K_Support_GetIdleAnimId(work->animation), 2, 1);
                    mdlAnimSetSpeed(work->resource->mdl, 0, 1.0f);
                }
                else
                {
                    mdlAnimSet(work->resource->mdl, 0, 0, 8, 1);
                    mdlAnimSetSpeed(work->resource->mdl, 0, 1.0f);
                }
                work->frameCount = (s32)work->points[0].duration;
                work->state = 5;
            }
            else if (work->points[0].kind == FLDFRAME_MOVEPOINT_TURN)
            {
                if (RESRC_GET_ID(work->resource->base.resTypeId) < 100)
                {
                    mdlAnimSet(work->resource->mdl, 0, K_Support_GetIdleAnimId(work->animation), 2, 1);
                    mdlAnimSetSpeed(work->resource->mdl, 0, 1.0f);
                }
                else
                {
                    mdlAnimSet(work->resource->mdl, 0, 1, 8, 1);
                    mdlAnimSetSpeed(work->resource->mdl, 0, 1.0f);
                }
                work->frameCount = (s32)work->points[0].duration;
                work->state = 6;
            }
            else if (work->points[0].kind != FLDFRAME_MOVEPOINT_SKIP_MOVE_SETUP)
            {
                if (RESRC_GET_ID(work->resource->base.resTypeId) < 100)
                {
                    if (mdlAnimGetId(work->resource->mdl, 0) != K_Support_GetRunAnimId(work->animation))
                    {
                        mdlAnimSet(work->resource->mdl, 0, K_Support_GetRunAnimId(work->animation), 8, 1);
                    }
                }
                else if (mdlAnimGetId(work->resource->mdl, 0) != 1)
                {
                    mdlAnimSet(work->resource->mdl, 0, 1, 8, 1);
                }
                work->idleDelay = 8;
                work->state = 2;
            }
        }
        else if (work->idleDelay <= 0)
        {
            animationId = mdlAnimGetId(work->resource->mdl, 0);
            if (RESRC_GET_ID(work->resource->base.resTypeId) < 100)
            {
                if (animationId != FLD_ANIM_PC_ATTACK && animationId != FLD_ANIM_PC_KNOCKED_OUT && animationId != K_Support_GetIdleAnimId(work->animation))
                {
                    mdlAnimSet(work->resource->mdl, 0, K_Support_GetIdleAnimId(work->animation), 8, 1);
                    mdlAnimSetSpeed(work->resource->mdl, 0, 1.0f);
                }
            }
            else if (animationId != FLD_ANIM_ENEMY_STRIKE && animationId != 0)
            {
                mdlAnimSet(work->resource->mdl, 0, 0, 8, 1);
                mdlAnimSetSpeed(work->resource->mdl, 0, 1.0f);
            }
        }
        else
        {
            work->idleDelay--;
        }
        break;
    case FLDFRAME_MOVER_PLAN_MOVE:
        if (work->pendingPointCount > 0)
        {
            if (work->pendingPointCount < 3)
            {
                if (work->pointCount + work->pendingPointCount < 0x30)
                {
                    for (i = 0; i < work->pendingPointCount; i++)
                    {
                        work->points[work->pointCount].position = work->pendingPoints[i].position;
                        work->points[work->pointCount].duration = work->pendingPoints[i].duration;
                        work->points[work->pointCount].kind = FLDFRAME_MOVEPOINT_WALK;
                        work->pointCount++;
                    }
                    work->pendingPointCount = 0;
                }
            }
            else if (work->pointCount + work->pendingPointCount * 4 < 0x30)
            {
                if (work->pointCount > 0)
                {
                    index = work->pointCount - 1;
                    while (index >= 0)
                    {
                        if (work->points[index].kind == FLDFRAME_MOVEPOINT_WALK)
                        {
                            break;
                        }
                        index--;
                    }
                    if (index < 0)
                    {
                        controlPoints[0] = mdlGetMatrix(work->resource->mdl)->pos;
                    }
                    else
                    {
                        controlPoints[0] = work->points[index].position;
                    }
                }
                else
                {
                    controlPoints[0] = mdlGetMatrix(work->resource->mdl)->pos;
                }
                for (j = 0; j < work->pendingPointCount; j++)
                {
                    controlPoints[j + 1] = work->pendingPoints[j].position;
                }
                curve = FUN_0048dab0(work->pendingPointCount + 1, 1, controlPoints);
                step = 1.0f / (f32)(work->pendingPointCount * 4);
                for (k = 1; k < work->pendingPointCount * 4; k++)
                {
                    FUN_0048d480(curve, SPLINE_TIME_LINEAR, (f32)k * step, &work->points[work->pointCount].position, NULL);
                    work->points[work->pointCount].duration = work->pendingPoints[work->pendingPointCount / 4].duration;
                    work->points[work->pointCount].kind = FLDFRAME_MOVEPOINT_WALK;
                    if ((work->flags & FLDFRAME_MOVER_FLAG_DRAW_POINTS) != 0)
                    {
                        debugColor = sMoverDebugColor;
                        work->points[work->pointCount].drawTask = K_Draw_CreatePositionTask(0);
                        K_Draw_SetPositionColor(work->points[work->pointCount].drawTask, &debugColor);
                        K_Draw_SetPositionPos(work->points[work->pointCount].drawTask,
                                              &work->points[work->pointCount].position);
                    }
                    work->pointCount++;
                }
                work->pendingPointCount = 0;
                FUN_0048da30(curve);
            }
        }
        if (work->pointCount <= 0)
        {
            work->state = 1;
            break;
        }
        work->startPosition = mdlGetMatrix(work->resource->mdl)->pos;
        target = work->points[0].position;
        work->startPosition.y = 0.0f;
        target.y = 0.0f;
        work->direction.x = target.x - work->startPosition.x;
        work->direction.y = target.y - work->startPosition.y;
        work->direction.z = target.z - work->startPosition.z;
        work->directionLength = RwV3dNormalize(&work->direction, &work->direction);
        angle = 57.295776f * acosf(work->direction.x * forward.x + work->direction.y * forward.y +
                                          work->direction.z * forward.z);
        if (work->direction.x < 0.0f)
        {
            angle *= -1.0f;
        }
        if (work->turnMode != 0)
        {
            current = 180.0f + KDraw_MatrixYawDeg(mdlGetMatrix(work->resource->mdl));
            work->currentAngle = current;
            heading = 180.0f + angle;
            if (heading > current)
            {
                wrapped = (360.0f - heading) + current;
            }
            else
            {
                wrapped = (360.0f - current) + heading;
            }
            direct = heading - current;
            if (fabs(wrapped) > fabs(direct))
            {
                wrapped = direct;
            }
            work->frame = 0;
            work->angleStep = wrapped / (f32)work->turnMode;
            work->currentAngle = heading;
        }
        else
        {
            work->currentAngle = 180.0f + angle;
        }
        work->frameCount = (s32)(work->directionLength / work->points[0].duration);
        work->frameRemainder = work->directionLength - work->points[0].duration * (f32)work->frameCount;
        if (work->frameRemainder > 0.0f)
        {
            work->frameCount++;
        }
        work->state = 3;
        /* fallthrough */
    case FLDFRAME_MOVER_ROTATE_FOR_MOVE:
        if (work->frame < work->turnMode)
        {
            RwV3d axis = {0.0f, 1.0f, 0.0f};

            K_FldFrame_CtlRotate(work->resource->collisCtlTask, &axis, work->angleStep);
            work->frame++;
            break;
        }
        RwMatrixSetIdentity(work->drawMatrix);
        RwMatrixRotate(work->drawMatrix, &axisY, 180.0f + work->currentAngle, rwCOMBINEPOSTCONCAT);
        K_FldFrame_CtlUpdateMdlMat(work->resource->collisCtlTask, work->drawMatrix);
        work->state = 4;
        /* fallthrough */
    case FLDFRAME_MOVER_MOVE_FORWARD:
        if (RESRC_GET_ID(work->resource->base.resTypeId) < 100)
        {
            animationId = mdlAnimGetId(work->resource->mdl, 0);
            if (animationId != K_Support_GetRunAnimId(work->animation))
            {
                mdlAnimSet(work->resource->mdl, 0, K_Support_GetRunAnimId(work->animation), 2, 1);
            }
        }
        K_FldFrame_CtlMoveForward(work->resource->collisCtlTask, work->points[0].duration);
        if (RESRC_GET_ID(work->resource->base.resTypeId) >= 100)
        {
            speed = work->points[0].duration / 7.6800003f; /* pool word 0x40F5C290, one ulp above 7.68f */
            speed *= 2.0f;
            if (work->resource->mdl->id == 3)
            {
                speed = 1.0f;
            }
            mdlAnimSetSpeed(work->resource->mdl, 0, speed);
        }
        if (--work->frameCount < 0)
        {
            K_FldFrame_PopMovePoint(task);
            if (work->points[0].kind == FLDFRAME_MOVEPOINT_WAIT || work->points[0].kind == FLDFRAME_MOVEPOINT_PRESERVED_WAIT)
            {
                work->state = 1;
            }
            else if (work->points[0].kind == FLDFRAME_MOVEPOINT_TURN)
            {
                work->state = 1;
            }
            else
            {
                work->state = 2;
            }
        }
        break;
    case FLDFRAME_MOVER_WAIT:
        if (RESRC_GET_ID(work->resource->base.resTypeId) < 100)
        {
            pitch = 180.0f * fabsf(sinf((6.2831855f * (f32)work->frameCount) / work->points[0].duration)) - 90.0f;
            mdlLookAtSetTargetPosXY(work->resource->mdl, 0.0f, pitch);
        }
        if (--work->frameCount < 0)
        {
            if (RESRC_GET_ID(work->resource->base.resTypeId) < 100)
            {
                mdlLookAtSetBlendRotFactor(work->resource->mdl, 0.2f);
                mdlLookAtDisableTarget(work->resource->mdl);
            }
            K_FldFrame_PopMovePoint(task);
            work->state = 1;
        }
        break;
    case FLDFRAME_MOVER_PLAN_TURN:
        work->startPosition = mdlGetMatrix(work->resource->mdl)->pos;
        work->direction.x = work->points[0].position.x - work->startPosition.x;
        work->direction.y = work->points[0].position.y - work->startPosition.y;
        work->direction.z = work->points[0].position.z - work->startPosition.z;
        work->directionLength = RwV3dNormalize(&work->direction, &work->direction);
        angle = 57.295776f * acosf(work->direction.x * forward.x + work->direction.y * forward.y +
                                          work->direction.z * forward.z);
        if (work->direction.x < 0.0f)
        {
            angle *= -1.0f;
        }
        current = 180.0f + KDraw_MatrixYawDeg(mdlGetMatrix(work->resource->mdl));
        work->currentAngle = current;
        heading = 180.0f + angle;
        if (heading > current)
        {
            wrapped = (360.0f - heading) + current;
        }
        else
        {
            wrapped = (360.0f - current) + heading;
        }
        direct = heading - current;
        if (fabs(wrapped) > fabs(direct))
        {
            wrapped = direct;
        }
        work->frame = 0;
        work->angleStep = wrapped / work->points[0].duration;
        work->currentAngle = heading;
        work->state = 7;
        /* fallthrough */
    case FLDFRAME_MOVER_ROTATE_IN_PLACE:
        if (work->frame < (s32)work->points[0].duration)
        {
            RwV3d axis = {0.0f, 1.0f, 0.0f};

            K_FldFrame_CtlRotate(work->resource->collisCtlTask, &axis, work->angleStep);
            work->frame++;
        }
        else
        {
            RwMatrixSetIdentity(work->drawMatrix);
            RwMatrixRotate(work->drawMatrix, &axisY, work->currentAngle - 180.0f, rwCOMBINEPRECONCAT);
            K_FldFrame_CtlUpdateMdlMat(work->resource->collisCtlTask, work->drawMatrix);
            K_FldFrame_PopMovePoint(task);
            work->state = 1;
        }
        break;
    case 8: /* retail's jump table has nine entries; slot 8 leaves the task alone */
        break;
    }
    return NULL;
}
#pragma pop

// FUN_001af8e0
void K_FldFrame_DestroyCollisMoverTask(KwlnTask* task)
{
    FldFrameMoveWork* work = (FldFrameMoveWork*)task->workData;

    if (work->drawMatrix != NULL)
    {
        RwMatrixDestroy(work->drawMatrix);
    }
    RwFree(task->workData);
}

/* Creates the 'collis mover' task for a character / npc resource: a 0x5a0-byte FldFrameMoveWork (up to 47 queued
 * points and 7 pending ones); resource ids below 100 (party units) take their animation set from the model id and
 * turn at once, the others turn over 5 frames. */
// FUN_001af930
KwlnTask* K_FldFrame_CreateCollisMoverTask(KwlnTask* parent, ResrcModelChar* resource)
{
    u32 animation;
    FldFrameMoveWork* work;
    KwlnTask* task;
    work = (FldFrameMoveWork*)RwCalloc(1, 0x5a0, rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          "collis mover",
                                          K_FldFrame_UpdateCollisMoverTask,
                                          K_FldFrame_DestroyCollisMoverTask,
                                          work);
    work->resource = resource;
    if (RESRC_GET_ID(resource->base.resTypeId) < 100)
    {
        animation = resource->mdl->id;
        if (animation > 0xff)
        {
            work->animation = animation >> 8;
        }
        else
        {
            work->animation = animation;
        }
        work->turnMode = 0;
    }
    else
    {
        work->turnMode = 5;
    }
    return task;
}

// Replacing both 12-byte typed memcpy calls with direct RwV3d stores removes the retail-extra calls but worsens normalized_diff 363 -> 379 (object 784 -> 792, window 800); retain typed helpers (measured W414).
// FUN_001AFA20
u32 K_FldFrame_AddMovePoint(KwlnTask* task, const RwV3d* position, f32 duration)
{
    FldFrameMoveWork* work;
    RwLine line;
    RwV3d resolved;
    RwRGBA debugColor;

    work = (FldFrameMoveWork*)task->workData;
    line.end = *position;
    line.start = line.end;
    if (K_Scene_IsRandomDungeonFloor() != false)
    {
        line.start.y += 600.0f;
    }
    else
    {
        line.start.y += 200.0f;
    }
    line.end.y -= 1000.0f;
    switch (work->pathMode)
    {
    case 0:
        if (work->pointCount < 47)
        {
            if (K_FldFrame_Raycast(line, &resolved) == true)
            {
                work->points[work->pointCount].position = resolved;
            }
            else
            {
                work->points[work->pointCount].position = *position;
            }
            work->points[work->pointCount].duration = duration;
            work->points[work->pointCount].kind = FLDFRAME_MOVEPOINT_WALK;
            if ((work->flags & FLDFRAME_MOVER_FLAG_DRAW_POINTS) != 0)
            {
                debugColor = sDebugSphereColor;
                work->points[work->pointCount].drawTask = K_Draw_CreatePositionTask(0);
                K_Draw_SetPositionColor(work->points[work->pointCount].drawTask,
                                        &debugColor);
                K_Draw_SetPositionPos(work->points[work->pointCount].drawTask,
                                      &work->points[work->pointCount].position);
            }
            work->pointCount++;
            return true;
        }
        return false;
    case 1:
        if (work->pendingPointCount < 7)
        {
            if (K_FldFrame_Raycast(line, &resolved) == true)
            {
                work->pendingPoints[work->pendingPointCount].position = resolved;
            }
            else
            {
                work->pendingPoints[work->pendingPointCount].position = *position;
            }
            work->pendingPoints[work->pendingPointCount].duration = duration;
            work->pendingPointCount++;
            return true;
        }
        return false;
    default:
        return false;
    }
}

/* Appends a kind-3 point at the ground below `position` (raycast from 600 / 200 units above); kind 3 points survive
 * K_FldFrame_ClearMovePoints. */
// Provisional name: 'Push': one caller's purpose; the kind-3 point is only known to survive K_FldFrame_ClearMovePoints
// FUN_001AFD40
u32 K_FldFrame_AddPushPoint(KwlnTask* task, const RwV3d* position, f32 duration)
{
    FldFrameMoveWork* work;
    RwLine line;
    RwV3d resolved;
    RwRGBA debugColor;

    work = (FldFrameMoveWork*)task->workData;
    line.end = *position;
    line.start = line.end;
    if (K_Scene_IsRandomDungeonFloor() != false)
    {
        line.start.y += 600.0f;
    }
    else
    {
        line.start.y += 200.0f;
    }
    line.end.y -= 1000.0f;
    if (work->pointCount < 47)
    {
        if (K_FldFrame_Raycast(line, &resolved) == true)
        {
            work->points[work->pointCount].position = resolved;
        }
        else
        {
            work->points[work->pointCount].position = *position;
        }
        work->points[work->pointCount].duration = duration;
        work->points[work->pointCount].kind = 3;
        if ((work->flags & FLDFRAME_MOVER_FLAG_DRAW_POINTS) != 0)
        {
            debugColor = sDebugSphereColor2;
            work->points[work->pointCount].drawTask = K_Draw_CreatePositionTask(0);
            K_Draw_SetPositionColor(work->points[work->pointCount].drawTask,
                                    &debugColor);
            K_Draw_SetPositionPos(work->points[work->pointCount].drawTask,
                                  &work->points[work->pointCount].position);
        }
        work->pointCount++;
        return true;
    }
    return false;
}

// FUN_001AFF70
u32 K_FldFrame_AddWaitPoint(KwlnTask* task, s32 duration)
{
    FldFrameMoveWork* work;

    work = (FldFrameMoveWork*)task->workData;
    if (work->pointCount < 47)
    {
        if (work->pointCount > 0 &&
            work->points[work->pointCount - 1].kind == FLDFRAME_MOVEPOINT_WAIT)
        {
            return false;
        }
        work->points[work->pointCount].kind = FLDFRAME_MOVEPOINT_WAIT;
        work->points[work->pointCount].duration = (f32)duration;
        work->pointCount++;
        return true;
    }
    return false;
}

// FUN_001b0020
u32 K_FldFrame_AddTurnPoint(KwlnTask* task, const RwV3d* position, s32 duration)
{
    FldFrameMoveWork* work;

    work = (FldFrameMoveWork*)task->workData;
    if (work->pointCount < 47)
    {
        work->points[work->pointCount].kind = FLDFRAME_MOVEPOINT_TURN;
        work->points[work->pointCount].position = *position;
        work->points[work->pointCount].duration = (f32)duration;
        work->pointCount++;
        return true;
    }
    return false;
}

/* Clears a mover's queued and pending points (and their debug draw tasks) and returns it to the idle state; does
 * nothing while the first point is of kind 3 or 4. */
// FUN_001b00c0
void K_FldFrame_ClearMovePoints(KwlnTask* task)
{
    FldFrameMoveWork* work;
    KwlnTask** drawTask;
    s32 i;

    work = (FldFrameMoveWork*)task->workData;
    if (work->points[0].kind == FLDFRAME_MOVEPOINT_PUSH)
    {
        return;
    }
    if (work->points[0].kind == FLDFRAME_MOVEPOINT_PRESERVED_WAIT)
    {
        return;
    }
    if ((work->flags & FLDFRAME_MOVER_FLAG_DRAW_POINTS) != 0)
    {
        for (i = 0; i < work->pointCount; i++)
        {
            drawTask = &work->points[i].drawTask;
            if (*drawTask != NULL)
            {
                kwlnTaskDestroyWithHierarchy(*drawTask);
            }
            *drawTask = NULL;
        }
    }
    if (work->pointCount != 0)
    {
        mdlLookAtDisableTarget(work->resource->mdl);
    }
    memset(work->points, 0, sizeof(work->points));
    work->pointCount = 0;
    work->pendingPointCount = 0;
    work->state = 1;
}

// FUN_001b01b0
u32* K_FldFrame_GetMovePoint(KwlnTask* task, s32 index)
{
    return &((FldFrameMoveWork*)task->workData)->points[index].kind;
}

// FUN_001b01d0
void K_FldFrame_SetMovePoint(KwlnTask* task, s32 index, const FldFrameMovePoint* point)
{
    FldFrameMoveWork* work;

    work = (FldFrameMoveWork*)task->workData;
    work->points[index] = *point;
}

// FUN_001b0220
s32 K_FldFrame_GetMovePointCount(KwlnTask* task)
{
    return ((FldFrameMoveWork*)task->workData)->pointCount;
}

// Retail offsets 0x000-0x730: scene/time/date dispatch and 13 audio-table branches; 0x734-0x73f is tail padding.
// FUN_001b0230
void K_FldFrame_SetMovePointCount(KwlnTask* task, s32 pointCount)
{
    ((FldFrameMoveWork*)task->workData)->pointCount = pointCount;
}

// FUN_001b0240
void K_FldFrame_SetMovePathMode(KwlnTask* task, s32 mode)
{
    ((FldFrameMoveWork*)task->workData)->pathMode = mode;
}

// FUN_001b0250
void K_FldFrame_SetMoveTurnMode(KwlnTask* task, s32 turnFrames)
{
    ((FldFrameMoveWork*)task->workData)->turnMode = turnFrames;
}

// FUN_001b0260
void K_FldFrame_SetMoverUpdateMode(KwlnTask* task, s32 mode)
{
    FldFrameMoveWork* work;
    CollisCtl* ctl;

    work = (FldFrameMoveWork*)task->workData;
    work->mode = mode;
    if (mode == 1)
    {
        ctl = (CollisCtl*)work->resource->collisCtlTask->workData;
        ctl->flags |= COLLISCTL_FLAG_NOUPDATE;
    }
    else
    {
        ctl = (CollisCtl*)work->resource->collisCtlTask->workData;
        ctl->flags &= ~COLLISCTL_FLAG_NOUPDATE;
    }
}
