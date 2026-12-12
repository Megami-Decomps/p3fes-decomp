#define LIBC_VIEW_MEMCPY
#include "Kosaka/Field/k_fldCamera.h"
#include "include_asm.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/k_assert.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/k_view.h"
#include "Graphics/Model/mdlManager.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "h_cdvd.h"
#include "libm.h"
#include "rw/std/math.h"
#include "temporary.h"

#include "Kosaka/Field/k_encount.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_event.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datPersona.h"
#include "Script/scrScriptProcess.h"
#include "rw/rprandom.h"
#include "Kosaka/Field/k_fldFilter.h"
#include "rw/rwcore.h"
#include "Yajima/y_misc_internal.h"
#include "rwEngineCalls.h"
#include "Kosaka/Field/k_majorIds.h"

/* This unit's retail view of memcpy: an int size (config/retail_view_allowlist.txt) */
void* memcpy(void* dst, const void* src, int size);
extern void func_004cb420(RwFrame* parent, RwFrame* child);
extern void func_004cb590(RwFrame* frame);
extern RwFrame* func_004caf10(void);
extern void* FldCamera_UpdateFieldCameraControlerTask(KwlnTask* cameraTask);
extern void FldCamera_DestroyFieldCameraControlerTask(KwlnTask* cameraTask);





typedef struct FldCameraResource
{
    u8 unkData[0x100];
    u32 type;               // 0x100
    f32 fov;                // 0x104
    const RwMatrix* matrix; // 0x108
    RwV3d posOffset;        // 0x10c
    f32 xzDeadZone;         // 0x118
    f32 yDeadZone;          // 0x11c
} FldCameraResource;

extern void FUN_0048d270(void* curve, s32 index, RwV3d* dst);
extern void FUN_0048d480(f32 time, void* curve, s32 mode, RwV3d* dst, void* aux);
extern void FUN_004cb7f0(RwFrame* frame, const RwMatrix* matrix, u32 combineOp);
extern void thunk_FUN_004c2330(RwMatrix* dst, const RwMatrix* src);
static const RwRGBA sFldCameraPointRed = { 255, 0, 0, 200 }; // 00683a8c
static const RwRGBA sFldCameraPointBlue = { 0, 0, 255, 200 }; // 00683a90
static const RwV3d sKFldCameraUpAxis = { 0.0f, 1.0f, 0.0f }; // 00683a98

/* Creates the field camera controller task: its own frame goes between the main camera's frame and that frame's parent.
 * measured: K_FldCamera_CreateFieldCameraControlerTask edits 20 -> 0 with optimization_level 1 + opt_common_subs on (level 1 alone: 1 edit, the frame
 * passed to func_004cb930 is reloaded). Retail colours work $s0, task $s1, frame $s2, parentFrame $s3, which needs the two
 * field-address locals to keep their declared virtual registers (tools/rareduce.py capture: v33, v34 below task v35 and
 * work v36). At level 2 b210 replaces a single-definition local by its expression temporary, numbered after every declared
 * local, so the addresses are coloured first: 24 declaration orders, parameter reuse, block scopes, initialisers, inline
 * helpers and 8 pointer/member mixes stay at 20-29 edits. No level-2 knob gives it: 31 documented knobs singly, the 26
 * subsets of common_subs / propagation / dead_assignments / dead_code / strength_reduction off, and 35 undocumented opt_*
 * names; level 1 with those five knobs back on is still 0 edits, so it is a level-gated backend copy pass with no knob.
 * H003 waiver, measured for this function only: the pair at file scope breaks 9 of the unit's 19 other functions, and the
 * neighbours by address FldCamera_UpdateFieldCameraControlerTask (0 -> 101 edits), K_FldFilter_InitQuads (0 -> 86), K_FldFilter_Main (183 -> 226) get worse. */
#pragma push
#pragma optimization_level 1
#pragma opt_common_subs on
/* Creates the 'field camera controler' task: allocates its 0xd0-byte work, creates its own camera frame and inserts
 * it between the main camera's frame and that frame's parent, and creates the dead-zone cylinder task. */
// FUN_001d5a90
KwlnTask* K_FldCamera_CreateFieldCameraControlerTask(KwlnTask* parentTask)
{
    RwFrame** parentFrame;
    RwFrame** frame;
    KwlnTask* task;
    FldCamera* work;

    work = RwCalloc(1, 0xd0, rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parentTask,
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          "field camera controler",
                                          FldCamera_UpdateFieldCameraControlerTask,
                                          FldCamera_DestroyFieldCameraControlerTask,
                                          work);
    frame = &work->frame;
    *frame = func_004caf10();
    if (*frame == NULL)
    {
        kwlnTaskDestroyWithHierarchy(task);
        return NULL;
    }
    func_004cb930(*frame);
    parentFrame = &work->parentFrame;
    *parentFrame = ((RwFrame*)kwlnGetMainCamera()->object.object.parent)->object.parent;
    if (*parentFrame != NULL)
    {
        func_004cb590(kwlnGetMainCamera()->object.object.parent);
        func_004cb420(*parentFrame, work->frame);
        func_004cb420(*frame, kwlnGetMainCamera()->object.object.parent);
    }
    else
    {
        K_Assert("k_fldCamera.c", 0x1b4);
    }
    K_Draw_CreateCylinderTask(task);
    return task;
}
#pragma opt_common_subs reset
#pragma pop

// FUN_001d5c00
u32 K_FldCamera_GetType(KwlnTask* fldCameraTask)
{
    return ((FldCamera*)fldCameraTask->workData)->type;
}

/* Stores the camera type; for types 3 and 4 it samples nine path points from the field's camera curve (every 0.125)
 * and shows the three debug point tasks, for the other types it destroys the dead-zone and point tasks. */
// FUN_001d5c10
void K_FldCamera_SetType(KwlnTask* fldCameraTask, u32 type)
{
    FldCamera* fldCamera;
    FldrcRes* res;
    void* curve;
    s32 i;
    RwV3d center;

    fldCamera = (FldCamera*)fldCameraTask->workData;
    fldCamera->type = type;
    if (fldCamera->type == FLDCAMERA_TYPE_CURVE_3 || fldCamera->type == FLDCAMERA_TYPE_CURVE_4)
    {
        curve = K_Field_Get()->rcRes[0]->curve;
        if (curve == NULL)
        {
            return;
        }
        for (i = 0; i < 9; i++)
        {
            res = K_Field_Get()->rcRes[0];
            FUN_0048d480((f32)i * 0.125f, res->curve, 10,
                         &fldCamera->cameraPoints[i], NULL);
        }
        if (fldCamera->pointTask0 == NULL)
        {
            fldCamera->pointTask0 = K_Draw_CreatePointTask(fldCameraTask);
            fldCamera->pointTask1 = K_Draw_CreatePointTask(fldCameraTask);
            fldCamera->pointTask2 = K_Draw_CreatePointTask(fldCameraTask);
        }
        K_Draw_SetPointDrawEnabled(fldCamera->pointTask0, true);
        K_Draw_SetPointDrawEnabled(fldCamera->pointTask1, true);
        K_Draw_SetPointDrawEnabled(fldCamera->pointTask2, true);
        curve = K_Field_Get()->rcRes[0]->curve;
        FUN_0048d270(curve, 0, &center);
        K_Draw_SetPointCenter(fldCamera->pointTask0, &center);
        K_Draw_SetPointColor(fldCamera->pointTask0,
                             &sFldCameraPointRed);
        K_Draw_SetPointColor(fldCamera->pointTask1,
                             &sFldCameraPointBlue);
        K_Draw_SetPointColor(fldCamera->pointTask2,
                             &sFldCameraPointBlue);
        return;
    }
    if (fldCamera->deadZoneTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(fldCamera->deadZoneTask);
        fldCamera->deadZoneTask = NULL;
    }
    if (fldCamera->pointTask0 != NULL)
    {
        kwlnTaskDestroyWithHierarchy(fldCamera->pointTask0);
        fldCamera->pointTask0 = NULL;
        kwlnTaskDestroyWithHierarchy(fldCamera->pointTask1);
        kwlnTaskDestroyWithHierarchy(fldCamera->pointTask2);
    }
}

// FUN_001d5e10
RwV3d* K_FldCamera_GetPos(KwlnTask* fldCameraTask)
{
    return &((FldCamera*)fldCameraTask->workData)->frame->modelling.pos;
}
/* For camera type 0 turns the main camera's frame about the world up axis by `amount` degrees and re-aims it at the
 * origin (K_CameraLookAtBasis). */
// FUN_001d5e30
void K_FldCamera_RotateAroundUp(KwlnTask* fldCameraTask, f32 amount)
{
    FldCamera* fldCamera;
    RwCamera* camera;
    RwFrame* cameraFrame;
    RwV3d cameraPosition;

    fldCamera = (FldCamera*)fldCameraTask->workData;
    if (fldCamera->type != FLDCAMERA_TYPE_0)
    {
        return;
    }

    camera = kwlnGetMainCamera();
    cameraFrame = (RwFrame*)camera->object.object.parent;
    cameraPosition = cameraFrame->modelling.pos;
    {
        RwV3d target = {0.0f, 0.0f, 0.0f};
        RwV3d axis = sKFldCameraUpAxis;

        RwFrameRotate(cameraFrame, &axis, amount, rwCOMBINEPOSTCONCAT);
        cameraPosition = cameraFrame->modelling.pos;
        camera = kwlnGetMainCamera();
        K_CameraLookAtBasis(camera, &cameraPosition, &target, NULL);
    }
}

// Reconstructed the complete camera-rotation state machine and gated look-at updates.
// Remaining differences are MWCC branch/layout scheduling and axis setup ordering.
// FUN_001d5f30
void K_FldCamera_SetPlayerResrcByTypeid(KwlnTask* fldCameraTask, u16 resTypeId)
{
    FldCamera* fldCam;

    fldCam = (FldCamera*)fldCameraTask->workData;

    if (RESRC_GET_TYPE(resTypeId) == RESRC_TYPE_MODELCHAR)
    {
        fldCam->playerResrc = (ResrcModelChar*)MT_Scene_GetRes(resTypeId);
    }
}

// FUN_001d5f90. Retail repeats the body of K_FldCamera_RotateAroundUp inline for both rotation steps.
void* K_FldCamera_UpdateFieldCameraRotationTask(KwlnTask* cameraRotationTask)
{
    FldCameraRotationWork* work;
    f32 initialRotation;
    f32 sine;
    f32 sineDelta;
    RwCamera* camera;
    RwFrame* cameraFrame;
    Field* field;

    work = (FldCameraRotationWork*)cameraRotationTask->workData;
    switch (work->state)
    {
    case 0:
        initialRotation = work->initialRotation;
        field = K_Field_Get();
        if (((FldCamera*)field->cameraCtlTask->workData)->type == FLDCAMERA_TYPE_0)
        {
            RwV3d cameraPosition;

            camera = kwlnGetMainCamera();
            cameraFrame = (RwFrame*)camera->object.object.parent;
            cameraPosition = cameraFrame->modelling.pos;
            {
                RwV3d target = {0.0f, 0.0f, 0.0f};
                RwV3d axis = sKFldCameraUpAxis;

                RwFrameRotate(cameraFrame, &axis, initialRotation, rwCOMBINEPOSTCONCAT);
                cameraPosition = cameraFrame->modelling.pos;
                camera = kwlnGetMainCamera();
                K_CameraLookAtBasis(camera, &cameraPosition, &target, NULL);
            }
        }
        work->state++;
        /* fall through */
    case 1:
        if (work->frame < work->duration)
        {
            work->frame++;
            sine = sinf((1.5707964f * (f32)work->frame) / (f32)work->duration);
            sineDelta = work->angleDelta * (sine - work->lastSine);
            field = K_Field_Get();
            if (((FldCamera*)field->cameraCtlTask->workData)->type == FLDCAMERA_TYPE_0)
            {
                RwV3d cameraPosition;

                camera = kwlnGetMainCamera();
                cameraFrame = (RwFrame*)camera->object.object.parent;
                cameraPosition = cameraFrame->modelling.pos;
                {
                    RwV3d target = {0.0f, 0.0f, 0.0f};
                    RwV3d axis = sKFldCameraUpAxis;

                    RwFrameRotate(cameraFrame, &axis, sineDelta, rwCOMBINEPOSTCONCAT);
                    cameraPosition = cameraFrame->modelling.pos;
                    camera = kwlnGetMainCamera();
                    K_CameraLookAtBasis(camera, &cameraPosition, &target, NULL);
                }
            }
            work->lastSine = sine;
        }
        else
        {
            work->state++;
        }
        break;
    case 2:
        return KWLNTASK_STOP;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_001d6240
void K_FldCamera_DestroyFieldCameraRotationTask(KwlnTask* cameraRotationTask)
{
    RwFree(cameraRotationTask->workData);
}

extern f32 KDraw_MatrixYawDeg(const RwMatrix* matrix);

/* measured: K_FldCamera_CreateRotationToPlayerHeadingTask nd 244 -> 0 with opt_loop_invariants for the angle wraps. */
#pragma push
#pragma opt_loop_invariants on
/* Creates the 'field camera rotation' task; its angleDelta turns the camera to the hero's yaw (headingOffset -1: snapped to
 * the nearest 0 / 90 / 180 / 270 degrees, otherwise yaw + headingOffset) by the shorter way round. */
// FUN_001D6270
KwlnTask* K_FldCamera_CreateRotationToPlayerHeadingTask(KwlnTask* parentTask, s32 duration, s32 headingOffset)
{
    KwlnTask* task;
    FldCameraRotationWork* work;
    RwFrame* cameraFrame;
    f32 desiredHeading;
    f32 cameraHeading;
    f32 directDelta;
    f32 wrappedDelta;

    task = NULL;
    if (gFldUnitsPc[0].genusBase != NULL) {
        work = RwCalloc(1, sizeof(*work), rwMEMHINTDUR_GLOBAL);
        if (work == NULL) {
            return NULL;
        }
        task = kwlnTaskCreateWithAutoPriority(parentTask, KWLN_PRIO_GAME_ROOT_BASE, "field camera rotation",
                                             K_FldCamera_UpdateFieldCameraRotationTask, K_FldCamera_DestroyFieldCameraRotationTask, work);
        work->duration = duration;
        desiredHeading = KDraw_MatrixYawDeg(mdlGetMatrix(gFldUnitsPc[0].mdl));
        if (desiredHeading < 0.0f) {
            desiredHeading += 360.0f;
        }
        cameraFrame = (RwFrame*)kwlnGetMainCamera()->object.object.parent;
        cameraHeading = KDraw_MatrixYawDeg(RwFrameGetLTM(cameraFrame));
        if (cameraHeading < 0.0f) {
            cameraHeading += 360.0f;
        }
        if (headingOffset == -1) {
            if (desiredHeading < 45.0f || !(desiredHeading < 315.0f)) {
                desiredHeading = 0.0f;
            } else if (desiredHeading < 135.0f && !(desiredHeading < 45.0f)) {
                desiredHeading = 90.0f;
            } else if (desiredHeading < 225.0f && !(desiredHeading < 135.0f)) {
                desiredHeading = 180.0f;
            } else if (desiredHeading < 315.0f && !(desiredHeading < 225.0f)) {
                desiredHeading = 270.0f;
            } else {
                K_Assert("k_fldCamera.c", 0x34e);
            }
        } else {
            desiredHeading += (f32)headingOffset;
            while (desiredHeading > 360.0f) {
                desiredHeading -= 360.0f;
            }
        }
        directDelta = desiredHeading - cameraHeading;
        if (!(cameraHeading <= 180.0f)) {
            wrappedDelta = (360.0f - cameraHeading) + desiredHeading;
        } else {
            wrappedDelta = -((360.0f - desiredHeading) + cameraHeading);
        }
        while (directDelta > 360.0f) {
            directDelta -= 360.0f;
        }
        while (wrappedDelta > 360.0f) {
            wrappedDelta -= 360.0f;
        }
        if (fabs(directDelta) < fabs(wrappedDelta)) {
            work->angleDelta = directDelta;
        } else {
            work->angleDelta = wrappedDelta;
        }
    }
    return task;
}
#pragma pop

/* measured: K_FldCamera_CreateRotationToHeadingTask nd 179 -> 0 with opt_loop_invariants for the angle wraps. */
#pragma push
#pragma opt_loop_invariants on
// FUN_001d6630
KwlnTask* K_FldCamera_CreateRotationToHeadingTask(KwlnTask* parentTask, s32 duration, s32 heading)
{
    KwlnTask* task;
    FldCameraRotationWork* work;
    RwFrame* cameraFrame;
    f32 desiredHeading;
    f32 cameraHeading;
    f32 directDelta;
    f32 wrappedDelta;

    task = NULL;
    if (gFldUnitsPc[0].genusBase != NULL)
    {
        work = RwCalloc(1, sizeof(*work), rwMEMHINTDUR_GLOBAL);
        if (work == NULL)
        {
            return NULL;
        }
        task = kwlnTaskCreateWithAutoPriority(parentTask, KWLN_PRIO_GAME_ROOT_BASE,
                                              "field camera rotation",
                                              K_FldCamera_UpdateFieldCameraRotationTask,
                                              K_FldCamera_DestroyFieldCameraRotationTask,
                                              work);
        work->duration = duration;

        /* Retail calls the yaw helper for the player model before reading the camera yaw. */
        KDraw_MatrixYawDeg(mdlGetMatrix(gFldUnitsPc[0].mdl));
        cameraFrame = (RwFrame*)kwlnGetMainCamera()->object.object.parent;
        cameraHeading = KDraw_MatrixYawDeg(RwFrameGetLTM(cameraFrame));
        if (cameraHeading < 0.0f)
        {
            cameraHeading += 360.0f;
        }

        desiredHeading = (f32)heading;
        while (desiredHeading > 360.0f)
        {
            desiredHeading -= 360.0f;
        }
        while (desiredHeading < -360.0f)
        {
            desiredHeading += 360.0f;
        }

        directDelta = desiredHeading - cameraHeading;
        if (cameraHeading > 180.0f)
        {
            wrappedDelta = (360.0f - cameraHeading) + desiredHeading;
        }
        else
        {
            wrappedDelta = -((360.0f - desiredHeading) + cameraHeading);
        }
        while (directDelta > 360.0f)
        {
            directDelta -= 360.0f;
        }
        while (wrappedDelta > 360.0f)
        {
            wrappedDelta -= 360.0f;
        }

        if (fabs(directDelta) < fabs(wrappedDelta))
        {
            work->angleDelta = directDelta;
        }
        else
        {
            work->angleDelta = wrappedDelta;
        }
    }
    return task;
}
#pragma pop

// FUN_001d68e0
void K_FldCamera_SaveCmr(FldCameraRuntimeCmr* cmr, KwlnTask* fldCameraTask)
{
    u8 data[0x60] __attribute__((aligned(16)));
    FldCamera* fldCamera;
    RwCamera* camera;
    RwFrame* cameraFrame;

    fldCamera = (FldCamera*)fldCameraTask->workData;
    camera = kwlnGetMainCamera();
    cameraFrame = (RwFrame*)camera->object.object.parent;
    memset(data, 0, 0x60);
    ((FldCameraRuntimeCmr*)data)->fov =
        K_View_GetFov(kwlnGetMainCamera());
    ((FldCameraRuntimeCmr*)data)->mat = cameraFrame->modelling;
    ((FldCameraRuntimeCmr*)data)->type = (u16)fldCamera->type;
    ((FldCameraRuntimeCmr*)data)->posOffset = fldCamera->posOffset;
    ((FldCameraRuntimeCmr*)data)->xzDeadZone = fldCamera->xzDeadZone;
    ((FldCameraRuntimeCmr*)data)->yDeadZone = fldCamera->yDeadZone;
    *cmr = *(FldCameraRuntimeCmr*)data;
}

/* Restores a saved camera record (K_FldCamera_SaveCmr): fov, frame matrix, type (K_FldCamera_SetType), offsets and
 * dead zones, then re-aims for types 0 / 5 (rotate by 0) and 2 (look at the target frame). */
// FUN_001d69e0
void K_FldCamera_RestoreCmr(KwlnTask* fldCameraTask, const FldCameraRuntimeCmr* cmr)
{
    KwlnTask* task;
    const FldCameraRuntimeCmr* runtime;
    RwFrame* cameraFrame;
    RwCamera* mainCamera;
    RwV3d* targetPosition;

    runtime = cmr;
    task = fldCameraTask;
    K_View_SetFov(kwlnGetMainCamera(), runtime->fov);
    FUN_004cb7f0(
        (RwFrame*)kwlnGetMainCamera()->object.object.parent,
        &runtime->mat, 0);
    K_FldCamera_SetType(task, runtime->type);

    ((FldCamera*)task->workData)->posOffset = runtime->posOffset;
    ((FldCamera*)task->workData)->xzDeadZone = runtime->xzDeadZone;
    ((FldCamera*)task->workData)->yDeadZone = runtime->yDeadZone;

    switch (((FldCamera*)task->workData)->type)
    {
        case FLDCAMERA_TYPE_0:
        case FLDCAMERA_TYPE_5:
            K_FldCamera_RotateAroundUp(K_Field_Get()->cameraCtlTask, 0.0f);
            break;
        case FLDCAMERA_TYPE_TRACK_FRAME:
            cameraFrame =
                (RwFrame*)kwlnGetMainCamera()->object.object.parent;
            targetPosition =
                &((FldCamera*)task->workData)->frame->modelling.pos;
            mainCamera = kwlnGetMainCamera();
            K_CameraLookAtBasis(
                mainCamera, &cameraFrame->modelling.pos,
                targetPosition, NULL);
            break;
    }
}
/* Requests the field's .CMR camera file ('field/env/fNNN_NNN.CMR') when it exists; returns NULL without a field,
 * (HCdvd*)1 when a field pack is in use. */
// FUN_001d6b10
HCdvd* K_FldCamera_RequestCmr(void)
{
    char path[128];
    HCdvd* result;

    if (gMtScene->fldMajorId == FLD_MAJOR_NONE)
    {
        return NULL;
    }

    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        sprintf(path, "field/env/f%03d_%03d.CMR", gMtScene->fldMajorId, gMtScene->fldMinorId);
        if (H_Cdvd_FileExists(path) == false)
        {
            return NULL;
        }
        result = H_Cdvd_Request(path, HCDVD_FILENORMAL);
    }
    else
    {
        result = (HCdvd*)1;
    }
    return result;
}

// CMR apply step shared by the request and the cache lookups of K_FldCamera_ReadCmr.
static inline void FldCamera_ApplyCmr(CmrFile* cmr)
{
    RwFrame* cameraFrame;
    KwlnTask* cameraTask;
    RwV3d* focus;

    K_View_SetFov(kwlnGetMainCamera(), cmr->fov);
    cameraFrame = (RwFrame*)kwlnGetMainCamera()->object.object.parent;
    FUN_004cb7f0(cameraFrame, &cmr->mat, 0);
    K_FldCamera_SetType(K_Field_Get()->cameraCtlTask, cmr->type);
    ((FldCamera*)K_Field_Get()->cameraCtlTask->workData)->posOffset = cmr->posOffset;
    if (cmr->xzDeadZone == 0.0f && K_Scene_IsRandomDungeonFloor() == false)
    {
        cmr->xzDeadZone = 50.0f;
    }
    ((FldCamera*)K_Field_Get()->cameraCtlTask->workData)->xzDeadZone = cmr->xzDeadZone;
    ((FldCamera*)K_Field_Get()->cameraCtlTask->workData)->yDeadZone = cmr->yDeadZone;
    cameraTask = K_Field_Get()->cameraCtlTask;
    switch (((FldCamera*)cameraTask->workData)->type)
    {
    case FLDCAMERA_TYPE_0:
    case FLDCAMERA_TYPE_5:
        K_FldCamera_RotateAroundUp(K_Field_Get()->cameraCtlTask, 0.0f);
        break;
    case FLDCAMERA_TYPE_TRACK_FRAME:
        cameraFrame = (RwFrame*)kwlnGetMainCamera()->object.object.parent;
        focus = &((FldCamera*)cameraTask->workData)->frame->modelling.pos;
        K_CameraLookAtBasis(kwlnGetMainCamera(), &cameraFrame->modelling.pos, focus, NULL);
        break;
    }
}

/* measured: K_FldCamera_ReadCmr nd 446 -> 0 with opt_propagation off (keeps the look-at focus address across the second camera call). */
#pragma push
#pragma opt_propagation off
// FUN_001d6bc0
u32 K_FldCamera_ReadCmr(HCdvd* cmrRequest, RwMatrix* matrix, f32* fov, u32* type,
                  RwV3d* posOffset, f32* xzDeadZone, f32* yDeadZone)
{
    CmrFile* cmr;
    char path[76];
    u32 fileSize;

    if (cmrRequest == NULL)
    {
        return true;
    }

    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        if (H_Cdvd_IsFileLoaded(cmrRequest))
        {
            cmr = (CmrFile*)cmrRequest->request.fileMemory;
            if (matrix != NULL)
            {
                *matrix = cmr->mat;
                *fov = cmr->fov;
                *type = cmr->type;
                *posOffset = cmr->posOffset;
                *xzDeadZone = cmr->xzDeadZone;
                *yDeadZone = cmr->yDeadZone;
            }
            else
            {
                FldCamera_ApplyCmr(cmr);
            }
            H_Cdvd_Destroy(cmrRequest);
            return true;
        }
    }
    else
    {
        sprintf(path, "field/pack/f%03d_%03d.CMR", gMtScene->fldMajorId, gMtScene->fldMinorId);
        cmr = (CmrFile*)H_Cdvd_CacheFindFile(path, &fileSize);
        if (cmr != NULL)
        {
            if (matrix != NULL)
            {
                *matrix = cmr->mat;
                *fov = cmr->fov;
                *type = cmr->type;
                *posOffset = cmr->posOffset;
                *xzDeadZone = cmr->xzDeadZone;
                *yDeadZone = cmr->yDeadZone;
            }
            else
            {
                FldCamera_ApplyCmr(cmr);
            }
            return true;
        }
        return true; /* retail ends the cache lookup with a second return-true block */
    }

    return false;
}
#pragma pop

/* Takes the scene's RESRC_TYPE_20 camera resource and sets the main camera's fov, matrix, type, offsets and dead
 * zones from it (xzDeadZone 50 when 0 outside a dungeon), then re-aims for types 0 / 5 and 2. */
// FUN_001d70a0
void K_FldCamera_ApplySceneCameraResource(void)
{
    FldCameraResource* resource;
    KwlnTask* task;
    RwCamera* camera;
    RwFrame* cameraFrame;
    RwV3d* targetPosition;
    RwMatrix matrix;
    f32 xzDeadZone;
    f32 yDeadZone;

    resource = (FldCameraResource*)MT_Scene_GetResListHead(RESRC_TYPE_20);
    if (resource == NULL)
    {
        return;
    }

    K_View_SetFov(kwlnGetMainCamera(), resource->fov);
    thunk_FUN_004c2330(&matrix, resource->matrix);
    FUN_004cb7f0((RwFrame*)kwlnGetMainCamera()->object.object.parent,
                 &matrix, 0);
    K_FldCamera_SetType(K_Field_Get()->cameraCtlTask, resource->type);
    ((FldCamera*)K_Field_Get()->cameraCtlTask->workData)->posOffset =
        resource->posOffset;

    if (resource->xzDeadZone == 0.0f && K_Scene_IsRandomDungeonFloor() == false)
    {
        resource->xzDeadZone = 50.0f;
    }
    xzDeadZone = resource->xzDeadZone;
    ((FldCamera*)K_Field_Get()->cameraCtlTask->workData)->xzDeadZone =
        xzDeadZone;
    yDeadZone = resource->yDeadZone;
    ((FldCamera*)K_Field_Get()->cameraCtlTask->workData)->yDeadZone =
        yDeadZone;

    task = K_Field_Get()->cameraCtlTask;
    switch (((FldCamera*)task->workData)->type)
    {
    case FLDCAMERA_TYPE_0:
    case FLDCAMERA_TYPE_5:
        K_FldCamera_RotateAroundUp(K_Field_Get()->cameraCtlTask, 0.0f);
        break;
    case FLDCAMERA_TYPE_TRACK_FRAME:
        cameraFrame =
            (RwFrame*)kwlnGetMainCamera()->object.object.parent;
        targetPosition =
            &((FldCamera*)task->workData)->frame->modelling.pos;
        camera = kwlnGetMainCamera();
        K_CameraLookAtBasis(camera, &cameraFrame->modelling.pos,
                     targetPosition, NULL);
        break;
    }
}






// FUN_001d7260
void K_FldCamera_LoadOpmap(void)
{
    char path[128];
    u32 fileSize;
    HCdvd* object;
    void* opmap;

    sprintf(path, "field/table/opmap.bin");
    object = (HCdvd*)H_Cdvd_Request(path, 0);
    H_Cdvd_ReadSync(object);
    fileSize = object->request.fileSize;
    opmap = sSmapFloors = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
    fileSize = object->request.fileSize;
    memcpy(opmap, object->request.fileMemory, fileSize);
    H_Cdvd_Destroy(object);
}


/* Measured: opt_loop_invariants hoists the table-record address out of both slot loops (retail loads it once before each); nd 24 -> 5 -> 0 with a separate accumulator for the second loop. */
#pragma push
#pragma opt_loop_invariants on
/* Reads the area's EncountTable (dungeon maps only, -1 otherwise), picks a rate bucket from rates[0..2] (kind 1 =
 * slots 0..19, 2 = slots 20..24, 4 = slots 25..29; the floor effect 3 forces kind 4), then a weighted slot; returns
 * (kind << 16) | encounter id. */
// FUN_001d7300
u32 K_Encount_PickEnemyEncounter(u32 mapId, u16 flag, u32 areaId)
{
    EncounterAreaData* areas;
    EncountTable* table;
    s32 map;
    u16 groupId;
    u16 id;
    u32 total;
    s32 roll;
    s32 kind;
    s32 first;
    s32 last;
    s32 i;
    s32 sum;
    u32 weightSum;

    id = 0xffff;
    map = mapId & 0xffff;
    if ((0x14 <= map && map < 0x1d && flag == 0) ||
        (0x28 <= map && map < 0x31 && flag == 0) ||
        (0x33 <= map && map <= 0x3a) ||
        (0x47 <= map && map < 0x4f))
    {
        areas = gFldEncountAreas;
        groupId = areas[areaId & 0xffff].groupId;
    }
    else if (0x1f <= map && map < 0x28)
    {
        groupId = gFldEncountMaps[map - 31].areas[(flag & 0xffff) - 1].groupId;
    }
    else
    {
        return -1;
    }
    table = &gFldEncountGroupTables[groupId];
    total = table->rates[0] + table->rates[1] + table->rates[2];
    roll = RpRandom() % total;
    if (roll < gFldEncountGroupTables[groupId].rates[0])
    {
        kind = FLDENCOUNT_KIND_NORMAL;
        first = 0;
        last = 20;
    }
    else if (roll < gFldEncountGroupTables[groupId].rates[0] + gFldEncountGroupTables[groupId].rates[1])
    {
        kind = FLDENCOUNT_KIND_CRIMSON;
        first = 20;
        last = 25;
    }
    else
    {
        kind = FLDENCOUNT_KIND_GOLD;
        first = 25;
        last = 30;
    }
    if (K_FldDungeon_GetFloorEffect() == FLDDUNGEON_FLOOR_EFFECT_GOLD_SHADOWS)
    {
        kind = FLDENCOUNT_KIND_GOLD;
        first = 25;
        last = 30;
    }
    weightSum = 0;
    for (i = first; i < last; i++)
    {
        if (gFldEncountGroupTables[groupId].slots[i].id != 0)
        {
            weightSum += gFldEncountGroupTables[groupId].slots[i].weight;
        }
    }
    if (weightSum == 0)
    {
        return -1;
    }
    roll = RpRandom() % weightSum;
    sum = 0;
    for (; first < last; first++)
    {
        sum += gFldEncountGroupTables[groupId].slots[first].weight;
        if (roll < sum)
        {
            id = gFldEncountGroupTables[groupId].slots[first].id;
            break;
        }
    }
    return (kind << 16) | id;
}
#pragma pop

// FUN_001d75f0
u32 K_Encount_GetFloorEnemyCount(u16 mapId, u16 flag, u16 areaId)
{
    u32 result;
    int map;

    result = 0;
    map = mapId;
    if ((0x14 <= map && map < 0x1d && flag == 0) ||
        (0x28 <= map && map < 0x31 && flag == 0) ||
        (0x33 <= map && map <= 0x3a) ||
        (0x47 <= map && map < 0x4f))
    {
        result = gFldEncountAreas[areaId].enemyCount;
    }
    else if (0x1e <= map && map < 0x28)
    {
        result = gFldEncountMaps[map - 30].areas[0].enemyCount;
    }
    return result;
}

// Provisional name: run (c4-blk/pty/ord/rpr, 17+ calls): returns 2 on the random Tartarus floors, 1 on two later areas, 0 on the Entrance and the fixed floors; the enemy pop scheduler state 2 (k_unit.c:2479) spawns while gFldUnitsEcCount is below it (read in code), but the refill itself was not traced
// FUN_001d76e0
u32 K_Encount_GetFloorEnemyMinCount(u16 mapId, u16 flag, u16 areaId)
{
    u32 result;
    int map;

    result = 0;
    map = mapId;
    if ((0x14 <= map && map < 0x1d && flag == 0) ||
        (0x28 <= map && map < 0x31 && flag == 0) ||
        (0x33 <= map && map <= 0x3a) ||
        (0x47 <= map && map < 0x4f))
    {
        result = gFldEncountAreas[areaId].floorEnemyMinCount;
    }
    else if (0x1e <= map && map < 0x28)
    {
        result = gFldEncountMaps[map - 30].areas[0].floorEnemyMinCount;
    }
    return result;
}

// FUN_001d77d0
u8 K_Encount_GetFloorObjectCount(u32 mapId, u16 minor, u32 areaId)
{
    u8 result;
    int map;

    result = 0;
    map = mapId & 0xffff;
    if ((0x14 <= map && map < 0x1d && minor == 0) ||
        (0x28 <= map && map < 0x31 && minor == 0) ||
        (0x33 <= map && map <= 0x3a) ||
        (0x47 <= map && map < 0x4f))
    {
        EncounterAreaData* table = gFldEncountAreas;

        result = table[areaId & 0xffff].objectCount;
    }
    else if (0x1e <= map && map < 0x28)
    {
        EncounterMapData* table = gFldEncountMaps;

        result = table[map - 30].areas[0].objectCount;
    }
    return result;
}





