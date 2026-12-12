#include "Kosaka/k_draw.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Graphics/primitive.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Graphics/Model/mdlManager.h"
#include "libm.h"
#include "h_pad.h"
#include "rw/rwplcore.h"
#include "rw/rpworldTypes.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/k_lbox.h"
#include "rwEngineCalls.h"

#define K_COLOR_BOX_X 256
#define K_COLOR_BOX_Y 200

/* List entries in the RGBA editor, not the NPC property list. */
enum KColorBoxEntry {
    K_COLOR_BOX_BLUE = 2,
    K_COLOR_BOX_ALPHA = 3,
};

extern KwlnTask* sdkLboxCreate(KwlnTask* parent, u32 x, u32 y);
extern void* sdkLboxGetValuePtr(KwlnTask* task, u32 id);

extern const char sColorBoxTaskName[];

extern RpAtomic* func_00491880(void);
extern void func_004919b0(void* atomic, void* renderObject, u32 flags);
extern RwBool func_00491a80(RpAtomic* atomic);
extern void* func_004912b0(void* atomic);
extern RpAtomic* func_00492d10(RpAtomic* atomic, RwFrame* frame);
extern void func_00492e20(void* morphTarget, RwSphere* bounds);
extern void func_00493210(void* renderObject, void* triangle, u32 vertex1, u32 vertex2, u32 vertex3);
extern RpGeometry* func_00493230(RpGeometry* geometry, RpTriangle* triangle, RpMaterial* material);
extern void* func_00493710(u32 vertexCount, u32 triangleCount, u32 format);
extern void func_00493b60(void* renderObject);
extern RpMaterial* func_00494be0(void);
extern RwBool func_00494cc0(RpMaterial* material);
extern RwFrame* func_004caf10(void);
extern RwMatrix* func_004c2fb0(RwMatrix* matrixOut, RwMatrix* matrixIn);

typedef struct KDrawResourceTaskWork
{
    u32 state;              // 0x00
    KwlnTask* renderTask;   // 0x04
    u8* color;              // 0x08
} KDrawResourceTaskWork;

typedef struct KDrawArcData
{
    f32 angle;               // 0x00
    f32 radius;              // 0x04
    RwV3d center;            // 0x08
    RpAtomic* manager; // 0x14
    RpMaterial* colorData; // 0x18
} KDrawArcData;

typedef struct KDrawArcTaskWork
{
    u32 state;               // 0x00
    Model* model;            // 0x04
    KDrawArcData* render;    // 0x08
} KDrawArcTaskWork;

static RwRGBA sCylinderColor = {0, 168, 168, 168}; // 007cc1b8

// FUN_001a4660
void* K_Draw_UpdatePointTask(KwlnTask* pointTask)
{
    PointDrawWork* work;    

    work = (PointDrawWork*)pointTask->workData;

    if (!work->drawEnabled)
    {
        return KWLNTASK_CONTINUE;
    }

    primSphereLine3D(&work->center, 10.0f, &work->color, 1);

    return KWLNTASK_CONTINUE;
}

// FUN_001a46c0
void K_Draw_DestroyPointTask(KwlnTask* pointTask)
{
    RwFree(pointTask->workData);
}

// FUN_001a46f0. Tiny sphere
KwlnTask* K_Draw_CreatePointTask(KwlnTask* parent)
{
    PointDrawWork* work;

    work = RwCalloc(1, sizeof(PointDrawWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    return kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_3D_DRAW_BEGIN_PLUS_11,
                                          "draw point",
                                          K_Draw_UpdatePointTask,
                                          K_Draw_DestroyPointTask,
                                          work);
}

// FUN_001a4770
void K_Draw_SetPointDrawEnabled(KwlnTask* pointTask, u32 drawEnabled)
{
    ((PointDrawWork*)pointTask->workData)->drawEnabled = drawEnabled;
}

// FUN_001a4780
void K_Draw_SetPointCenter(KwlnTask* pointTask, const RwV3d* center)
{
    ((PointDrawWork*)pointTask->workData)->center = *center;
}

// FUN_001a47b0
void K_Draw_SetPointColor(KwlnTask* pointTask, const RwRGBA* color)
{
    ((PointDrawWork*)pointTask->workData)->color = *color;
}

// FUN_001a47e0
void* K_Draw_UpdateCylinderTask(KwlnTask* cylinderTask)
{
    CylinderDrawWork* work;

    work = (CylinderDrawWork*)cylinderTask->workData;

    if (work->drawEnabled)
    {
        primCylinderLine3D(&work->center, work->radius, work->height, &sCylinderColor, 1);
    }

    return KWLNTASK_CONTINUE;
}

// FUN_001a4830
void K_Draw_DestroyCylinderTask(KwlnTask* cylinderTask)
{
    RwFree(cylinderTask->workData);
}

// FUN_001a4860
KwlnTask* K_Draw_CreateCylinderTask(KwlnTask* parent)
{
    CylinderDrawWork* work;

    work = RwCalloc(1, sizeof(CylinderDrawWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    return kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_3D_DRAW_BEGIN_PLUS_11,
                                          "field camera cylinder",  // this name is horrible btw
                                          K_Draw_UpdateCylinderTask,
                                          K_Draw_DestroyCylinderTask,
                                          work);
}

// FUN_001a48e0
void K_Draw_SetCylinderDrawEnabled(KwlnTask* cylinderTask, u32 drawEnabled)
{
    ((CylinderDrawWork*)cylinderTask->workData)->drawEnabled = drawEnabled;
}

// FUN_001a48f0
void K_Draw_SetCylinderCenter(KwlnTask* cylinderTask, const RwV3d* center)
{
    ((CylinderDrawWork*)cylinderTask->workData)->center = *center;
}

// FUN_001a4920
void K_Draw_SetCylinderRadius(KwlnTask* cylinderTask, f32 radius)
{
    ((CylinderDrawWork*)cylinderTask->workData)->radius = radius;
}

// FUN_001a4930
void K_Draw_SetCylinderHeight(KwlnTask* cylinderTask, f32 height)
{
    ((CylinderDrawWork*)cylinderTask->workData)->height = height;
}

/* Colour box task: state 0 opens a RED / GREEN / BLUE / ALPHA list box (0..255) filled from the four colour bytes, state 1 copies the box values
 * back into the colour every frame and ends on the 0x20 press, state 2 stops. */
// FUN_001A4940
void* K_Draw_UpdateColorBoxTask(KwlnTask* task)
{
    KDrawResourceTaskWork* work;

    work = (KDrawResourceTaskWork*)task->workData;

    switch (work->state)
    {
    case 0:
        work->renderTask = sdkLboxCreate(task, K_COLOR_BOX_X, K_COLOR_BOX_Y);
        sdkLboxSetEntryInt(work->renderTask,
                      sdkLboxAddEntry(work->renderTask,
                                    "RED"),
                      work->color[0], 0, 0xff, 0);
        sdkLboxSetEntryInt(work->renderTask,
                      sdkLboxAddEntry(work->renderTask,
                                    "GREEN"),
                      work->color[1], 0, 0xff, 0);
        sdkLboxSetEntryInt(work->renderTask,
                      sdkLboxAddEntry(work->renderTask,
                                    "BLUE"),
                      work->color[2], 0, 0xff, 0);
        sdkLboxSetEntryInt(work->renderTask,
                      sdkLboxAddEntry(work->renderTask,
                                    "ALPHA"),
                      work->color[3], 0, 0xff, 0);
        sdkLboxSetRequest(work->renderTask, 1);
        work->state++;
        break;
    case 1:
        work->color[0] = (u8)*(u32*)sdkLboxGetValuePtr(work->renderTask, 0);
        work->color[1] = (u8)*(u32*)sdkLboxGetValuePtr(work->renderTask, 1);
        work->color[2] = (u8)*(u32*)sdkLboxGetValuePtr(work->renderTask, K_COLOR_BOX_BLUE);
        work->color[3] = (u8)*(u32*)sdkLboxGetValuePtr(work->renderTask, K_COLOR_BOX_ALPHA);
        if (HPAD_CHKBTN_JUSTPRESSED(0, 0x20))
        {
            work->state = 2;
        }
        break;
    case 2:
        return KWLNTASK_STOP;
    default:
        break;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_001A4B40
void K_Draw_DestroyColorBoxTask(KwlnTask* task)
{
    RwFree(task->workData);
}
// FUN_001A4B70
KwlnTask* K_Draw_CreateColorBoxTask(KwlnTask* parent, u8* color)
{
    KDrawResourceTaskWork* work;
    KwlnTask* task;

    work = (KDrawResourceTaskWork*)RwCalloc(1, sizeof(KDrawResourceTaskWork),
                                            rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent,
                                          KWLN_PRIO_GAME_ROOT_BASE,
                                          sColorBoxTaskName,
                                          K_Draw_UpdateColorBoxTask,
                                          K_Draw_DestroyColorBoxTask,
                                          work);
    work->color = color;
    return task;
}

// FUN_001a4c10
void* K_Draw_UpdatePositionTask(KwlnTask* positionTask)
{
    PositionDrawWork* work;

    work = (PositionDrawWork*)positionTask->workData;

    if (kwlnCameraBeginUpdate() != NULL)
    {
        primAxisLine3D(&work->mat, 60.0f, 1);
        primSphereLine3D(&work->mat.pos, 20.0f, &work->color, 1);

        kwlnCameraEndUpdate();
    }

    return KWLNTASK_CONTINUE;
}

// FUN_001a4ca0
void K_Draw_DestroyPositionTask(KwlnTask* positionTask)
{
    RwFree(positionTask->workData);
}

/* Creates the "position draw" task (priority 4174) with an identity matrix and a red colour, the debug marker the
 * field editors place. */
// FUN_001a4cd0
KwlnTask* K_Draw_CreatePositionTask(KwlnTask* parent)
{
    PositionDrawWork* work;
    KwlnTask* positionTask;

    work = RwCalloc(1, sizeof(PositionDrawWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    positionTask = kwlnTaskCreate(parent,
                                  "position draw",
                                  KWLN_PRIO_FIELD_TRANS_PLUS_1,
                                  K_Draw_UpdatePositionTask,
                                  K_Draw_DestroyPositionTask,
                                  work);

    RwMatrixSetIdentity(&work->mat);
    work->color.r = 255;
    work->color.g = 0;
    work->color.b = 0;
    work->color.a = 255;

    return positionTask;
}

// FUN_001a4dc0
void K_Draw_SetPositionColor(KwlnTask* positionTask, const RwRGBA* color)
{
    ((PositionDrawWork*)positionTask->workData)->color = *color;
}

// FUN_001a4df0
/* Returns the marker position by value (the hidden result pointer is $a0): the caller in k_vpad.c passes a stack
 * temporary and copies it into its local. The zero-initialised `center` is never used, as in retail (the byte loop
 * at 0x001a4e00). */
RwV3d K_Draw_CopyPositionCenter(KwlnTask* positionTask)
{
    PositionDrawWork* work = (PositionDrawWork*)positionTask->workData;
    RwV3d center = {0};

    return work->mat.pos;
}

// FUN_001a4e50
RwMatrix* K_Draw_GetPositionMatrix(KwlnTask* positionTask)
{
    return &((PositionDrawWork*)positionTask->workData)->mat;
}

// FUN_001a4e60. Dumb name ngl
void K_Draw_SetPositionPos(KwlnTask* positionTask, const RwV3d* pos)
{
    PositionDrawWork* work;
    RwMatrixTolerance matTolerance;

    work = (PositionDrawWork*)positionTask->workData;

    work->mat.pos = *pos;

    RwEngineGetMatrixTolerances(&matTolerance);
    RwMatrixOptimize(&work->mat, &matTolerance);
    RwMatrixUpdate(&work->mat);
}

// FUN_001a4ed0
void K_Draw_MovePositionInDir(f32 dist, KwlnTask* positionTask, const RwV3d* dir)
{
    PositionDrawWork* work;
    RwV3d translation;

    work = (PositionDrawWork*)positionTask->workData;

    translation = *dir;

    translation.x *= dist;
    translation.y *= dist;
    translation.z *= dist;

    RwMatrixTranslate(&work->mat, &translation, rwCOMBINEPOSTCONCAT);
}

// FUN_001a4f40
void K_Draw_RotatePosition(KwlnTask* positionTask, const RwV3d* axis, f32 angle)
{
    RwV3d originalPos;
    RwV3d negPos;
    PositionDrawWork* work;

    work = (PositionDrawWork*)positionTask->workData;
    originalPos = work->mat.pos;

    negPos.x = originalPos.x * -1.0f;
    negPos.y = originalPos.y * -1.0f;
    negPos.z = originalPos.z * -1.0f;

    RwMatrixTranslate(&work->mat, &negPos, rwCOMBINEPOSTCONCAT);
    RwMatrixRotate(&work->mat, axis, angle, rwCOMBINEPOSTCONCAT);
    RwMatrixTranslate(&work->mat, &originalPos, rwCOMBINEPOSTCONCAT);
}
/* Drops a position marker onto the floor below it (debug position editor). */
// Provisional name: 'SnapPositionToGround': the editor purpose; the body raycasts 800 units straight down from the marker's matrix origin and moves the marker
// FUN_001A5000
void K_Draw_SnapPositionToGround(KwlnTask* task)
{
    RwLine line;
    RwV3d hitPoint;
    RwMatrixTolerance matTolerance;
    u32 hit;
    PositionDrawWork* work;

    line.end = ((PositionDrawWork*)task->workData)->mat.pos;
    line.start = line.end;
    line.end.y -= 800.0f;

    hit = K_FldFrame_Raycast(line, &hitPoint);
    if (hit == 1)
    {
        hitPoint.y += 3.0f;
        work = (PositionDrawWork*)task->workData;
        work->mat.pos = hitPoint;
        RwEngineGetMatrixTolerances(&matTolerance);
        RwMatrixOptimize(&work->mat, &matTolerance);
        RwMatrixUpdate(&work->mat);
    }

    return;
}

/* Per-frame draw of a circle / arc (sight cone) task: draws its translucent disc over the ground at the followed model. */
// FUN_001A50F0
void* K_Draw_UpdateCircleTask(KwlnTask* task)
{
    KDrawArcTaskWork* work;
    u8 unused[0x10];
    RwMatrix modelMatrix;
    RwSphere* sphere;

    work = (KDrawArcTaskWork*)task->workData;
    if (work->state == 0)
    {
        return KWLNTASK_CONTINUE;
    }

    if (work->model != NULL)
    {
        modelMatrix = *mdlGetMatrix(work->model);
        RwFrameTransform(work->render->manager->object.object.parent, &modelMatrix, 0);
    }

    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
    {
        RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, false);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);

        sphere = func_004912b0(work->render->manager);
        if (RwCameraFrustumTestSphere((RwCamera*)rwGlobals.currCamera, sphere) != 0)
        {
            work->render->manager->renderCallBack(work->render->manager);
        }

        RwCameraEndUpdate(kwlnGetMainCamera());
    }

    return KWLNTASK_CONTINUE;
}

// FUN_001A5280
void K_Draw_DestroyCircleTask(KwlnTask* task)
{
    KDrawArcTaskWork* work;

    work = (KDrawArcTaskWork*)task->workData;
    func_00494cc0(work->render->colorData);
    FUN_004caf80(work->render->manager->object.object.parent);
    func_00491a80(work->render->manager);
    RwFree(work->render);
    RwFree(task->workData);
}

/* measured: K_Draw_CreateCircleTask nd 173 -> 0 with scoped opt_loop_invariants, the colour table typed as RwRGBA and the geometry held in a local across the bounds call. */
#pragma push
#pragma opt_loop_invariants on
// FUN_001A5320
KwlnTask* K_Draw_CreateCircleTask(KwlnTask* parent)
{
    KDrawArcTaskWork* work;
    RpGeometry* renderObject;
    RpTriangle* triangle;
    RwRGBA* colors;
    RwV3d* vertices;
    RwRGBA color = { 255, 255, 255, 254 };
    RwSphere bounds;
    f32 theta;
    s32 i;
    s32 j;
    s32 k;
    u32 colorR;
    u32 colorA;
    KwlnTask* task;
    RpMorphTarget* geometry;

    work = (KDrawArcTaskWork*)RwCalloc(1, sizeof(KDrawArcTaskWork),
                                             rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent,
                          sColorBoxTaskName + 0x20,
                          KWLN_PRIO_FIELD_TRANS_PLUS_1,
                          K_Draw_UpdateCircleTask,
                          K_Draw_DestroyCircleTask,
                          work);

    work->render = (KDrawArcData*)RwCalloc(1, sizeof(KDrawArcData),
                                                rwMEMHINTDUR_GLOBAL);
    work->render->center.x = 0.0f;
    work->render->center.y = 0.0f;
    work->render->center.z = 0.0f;
    work->render->radius = 400.0f;
    work->render->colorData = func_00494be0();
    work->render->colorData->color = color;
    renderObject = (RpGeometry*)func_00493710(0x22, 0x20, 0x4a);
    triangle = renderObject->triangles;
    for (i = 0; i < 0x20; i++)
    {
        func_00493210(renderObject,
                      triangle,
                      0,
                      (i + 2) & 0xffff,
                      (i + 1) & 0xffff);
        func_00493230(renderObject,
                      triangle,
                      work->render->colorData);
        triangle++;
    }

    vertices = renderObject->morphTarget->verts;
    vertices[0].x = 0.0f;
    vertices[0].y = 5.0f;
    vertices[0].z = 0.0f;
    theta = 0.0f;
    for (j = 0; j < 0x20; j++)
    {
        vertices[j + 1].x = work->render->radius * cosf(theta);
        vertices[j + 1].y = 5.0f;
        vertices[j + 1].z = work->render->radius * sinf(theta);
        theta += 0.19634955f; /* pi / 16, pooled at 0x007cb130 */
    }
    vertices[j + 1].x = work->render->radius * cosf(0.0f);
    vertices[j + 1].y = 5.0f;
    vertices[j + 1].z = work->render->radius * sinf(0.0f);


    colorR = 0xff;
    colorA = 0x80;
    colors = renderObject->preLitLum;
    colors[0].r = colorR;
    colors[0].g = 0;
    colors[0].b = 0;
    colors[0].a = colorA;
    for (k = 0; k < 0x21; k++)
    {
        colors[k + 1].r = colorR;
        colors[k + 1].g = 0;
        colors[k + 1].b = 0;
        colors[k + 1].a = colorA;
    }
    RpGeometryUnlock(renderObject);
    geometry = renderObject->morphTarget;
    func_00492e20(geometry, &bounds);
    geometry->boundingSphere = bounds;
    work->render->manager = func_00491880();
    func_004919b0(work->render->manager, renderObject, 0);
    func_00493b60(renderObject);
    func_00492d10(work->render->manager, func_004caf10());
    func_004cb930(work->render->manager->object.object.parent);

    return task;
}
#pragma pop

// FUN_001A56B0
void K_Draw_SetCircleDrawEnabled(KwlnTask* task, u32 state)
{
    ((KDrawArcTaskWork*)task->workData)->state = state;
}

// FUN_001A56C0
void K_Draw_SetCircleModel(KwlnTask* task, Model* model)
{
    ((KDrawArcTaskWork*)task->workData)->model = model;
}

// FUN_001A56D0
void K_Draw_SetCircleCenter(KwlnTask* task, const RwV3d* center)
{
    KDrawArcData* render;

    render = ((KDrawArcTaskWork*)task->workData)->render;
    render->center = *center;
}

// FUN_001A5700
void K_Draw_SetCircleColor(KwlnTask* task, const RwRGBA* color)
{
    KDrawArcTaskWork* work;
    RpGeometry* renderObject;
    s32 i;
    RwRGBA* colors;

    work = (KDrawArcTaskWork*)task->workData;
    renderObject = work->render->manager->geometry;
    RpGeometryLock(renderObject, 0xfff);
    colors = renderObject->preLitLum;
    for (i = 0; i < 0x22; i++)
    {
        colors[i] = *color;
    }
    RpGeometryUnlock(renderObject);
}

/* Removing this worsens K_Draw_SetCircleArc (nd395 -> nd409) - measured W161. */
#pragma opt_loop_invariants on
/* Rewrite the task's XZ arc at the given radius, clamping the sweep to 0-360 degrees. The last vertex repeats the
 * first rim point for a full circle and the preceding point otherwise. */
// FUN_001A57A0
void K_Draw_SetCircleArc(KwlnTask* task, f32 angle, f32 radius)
{
    KDrawArcTaskWork* work;
    RpGeometry* renderObject;
    s32 i;
    RwV3d* vertices;
    f32 normalizedAngle;
    f32 startAngle;
    f32 fullAngle;
    f32 theta;

    work = (KDrawArcTaskWork*)task->workData;
    work->render->radius = radius;
    work->render->angle = angle;

    if (work->render->angle < 0.0f)
    {
        work->render->angle = 0.0f;
    }
    if (work->render->angle > 360.0f)
    {
        work->render->angle = 360.0f;
    }

    normalizedAngle = work->render->angle / 360.0f;
    if (normalizedAngle <= 0.5f)
    {
        fullAngle = 6.2831855f;
        startAngle = (fullAngle * (0.5f - normalizedAngle)) / 2.0f;
    }
    else
    {
        fullAngle = 6.2831855f;
        startAngle = fullAngle * -((normalizedAngle - 0.5f) / 2.0f);
    }

    renderObject = work->render->manager->geometry;
    RpGeometryLock(renderObject, 0xfff);
    vertices = renderObject->morphTarget->verts;
    vertices[0].x = work->render->center.x;
    vertices[0].y = work->render->center.y;
    vertices[0].z = work->render->center.z;
    fullAngle = (fullAngle * normalizedAngle) / 32.0f;
    i = 0;
    theta = startAngle;
    for (; i < 0x20; i++)
    {
        vertices[i + 1].x =
            work->render->radius * cosf(theta) + work->render->center.x;
        vertices[i + 1].y = work->render->center.y;
        vertices[i + 1].z =
            work->render->radius * sinf(theta) + work->render->center.z;
        theta += fullAngle;
    }

    if (work->render->angle == 360.0f)
    {
        vertices[i + 1].x =
            work->render->radius * cosf(startAngle) + work->render->center.x;
        vertices[i + 1].y = work->render->center.y;
        vertices[i + 1].z =
            work->render->radius * sinf(startAngle) + work->render->center.z;
    }
    else
    {
        vertices[i + 1].x = vertices[i].x;
        vertices[i + 1].y = vertices[i].y;
        vertices[i + 1].z = vertices[i].z;
    }
    RpGeometryUnlock(renderObject);
}
#pragma opt_loop_invariants off


// FUN_001A5AA0
f32 KDraw_MatrixYawDeg(const RwMatrix* matrix)
{
    RwMatrix normalized;

    normalized = *matrix;
    func_004c2fb0(&normalized, &normalized);
    return (-atan2f(normalized.right.z, normalized.right.x) * 180.0f) / gPI;
}

// FUN_001A5B30
f32 KDraw_MatrixPitchDeg(const RwMatrix* matrix)
{
    RwMatrix normalized;
    RwV3d* up;

    normalized = *matrix;
    func_004c2fb0(&normalized, &normalized);
    up = &normalized.up;
    return (-atan2f(up->z, up->y) * 180.0f) / gPI;
}

// FUN_001A5BC0
f32 KDraw_MatrixRollDeg(const RwMatrix* matrix)
{
    RwMatrix normalized;
    RwV3d* up;

    normalized = *matrix;
    func_004c2fb0(&normalized, &normalized);
    up = &normalized.up;
    return (atan2f(up->x, up->y) * 180.0f) / gPI;
}