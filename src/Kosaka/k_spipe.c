#include "Kosaka/k_spipe.h"
#include "rwEngineCalls.h"
#include "Kosaka/k_clump.h"
#include "include_asm.h"
#include "rw/rwplcore.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/g_data.h"
#include "rw/rwcore.h"
#include "rw/rpgeometry.h"
#include "rw/rpworldTypes.h"
#include "Kosaka/Field/k_fldrc.h"
#include "temporary.h"
#include "Kosaka/Field/k_majorIds.h"




extern u32 kwlnTaskIsPriorityGateAOpen(void);



#include "Kosaka/Field/k_shadow.h"
#include "Graphics/Model/mdlManager.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_sceneDraw.h"
typedef struct FldShadowRingWork FldShadowRingWork;
typedef struct FldShadowRenderTex
{
    s32 state;              // 0x00
    u32 paused;             // 0x04. 1 while the render-texture shadow is paused (K_SPipe_UpdateRenderTexForShadowTask returns CONTINUE; set by K_FldShadow_SetRenderTexPaused)
    u16 resTypeId;          // 0x08
    u16 mode;               // 0x0a
    Resrc* res;             // 0x0c
    Model* model;           // 0x10
    RpAtomic* largestAtomic;    // 0x14. Largest atomic of the shadow model (FldShadowBoundsAccum.largestAtomic from FldShadow_AccumulateAtomicBounds, stored in K_SPipe_UpdateRenderTexForShadowTask next to boundsCenter/boundsRadius); never read. FldShadowRenderTex is declared in both k_shadow.c and k_spipe.c with different splits of 0x1c-0x3b
    f32 projectionDistance; // 0x18
    u8 pad_001c[0x10];
    RwV3d boundsCenter;     // 0x2c. Centre of the model's largest atomic (x and z are cleared)
    f32 boundsRadius;       // 0x38. Summed atomic bounding radius
    void* texture;          // 0x3c
    RwRaster* raster;       // 0x40
    RwCamera* camera;       // 0x44
    struct FldShadowProjectionWork* projectionWork; // 0x48. 0x54d0-byte projection work (RwCalloc'd for mode 1 in K_FldShadow_CreateRenderTexTask, passed as the projection argument, freed with the task)
    FldShadowRingWork* ring;       // 0x4c
    u8 pad_0050[0x24];
    RwV3d sourcePosition;   // 0x74
    RwV3d projectionAxis;   // 0x80
} FldShadowRenderTex;
#define FLDSHADOW_MODEL_FLAGS_SHADOWPASS 0x0004
extern void FUN_004f1780(RwRaster* raster, u32 enabled);
extern void* func_004d0be0(void* texture, RwRaster* raster);
extern void mdlDraw(Model* model);
extern void* func_004ca030(void* camera);
extern RwSphere* func_004912b0(void* atomic);
extern void* func_00464120(void* atomic, void* intersection, void* callback, void* context);
extern void func_004f2150(s32 primitiveType);
extern void func_004f1f80(void);
extern RwRGBA gFldShadowRingColor;
extern RwBool func_00494cc0(RpMaterial* material);
extern RwBool func_00491a80(RpAtomic* atomic);
extern RpMaterial* func_00494be0(void);
extern RpGeometry* func_00493710(s32 numVertices, s32 triangleCount, u32 format);
extern RpGeometry* func_00493210(RpGeometry* geometry, RpTriangle* triangle, RwUInt16 vertex1, RwUInt16 vertex2, RwUInt16 vertex3);
extern RpGeometry* func_00493230(RpGeometry* geometry, RpTriangle* triangle, RpMaterial* material);
extern RwSphere* func_00492e20(RpMorphTarget* morphTarget, RwSphere* sphere);
extern RpAtomic* func_00491880(void);
extern RpAtomic* func_004919b0(RpAtomic* atomic, RpGeometry* geometry, u32 flags);
extern void func_00493b60(RpGeometry* geometry);
extern RwFrame* func_004caf10(void);
extern RpAtomic* func_00492d10(RpAtomic* atomic, RwFrame* frame);
extern RwFrame* func_004cb930(RwFrame* frame);
extern f32 cosf(f32 x);
extern f32 sinf(f32 x);
typedef struct FldShadowTriangle
{
    RwV3d normal;                 // 0x00
    u8 pad_000c[0x10];              // 0x0c
    const RwV3d* vertices[3];     // 0x1c
} FldShadowTriangle;
typedef struct FldShadowBoundsAccum
{
    RwV3d center;                 // 0x00
    f32 radius;                   // 0x0c
    s32 count;                    // 0x10
    RpAtomic* largestAtomic;          // 0x14
} FldShadowBoundsAccum;
typedef struct FldShadowProjectionTail
{
    RwV3d projectionNormal;       // 0x5470
    u32 pad_000c;                 // 0x547c
    RwMatrix projectionMatrix;    // 0x5480
    u8 alpha;                     // 0x54c0
    u8 pad_0051[0x03];            // 0x54c1
    s32 depthAlpha;               // 0x54c4
    s32 flushedTriangles;         // 0x54c8
    u8 pad_005c[0x04];            // 0x54cc
} FldShadowProjectionTail;
typedef struct FldShadowProjectionWork
{
    RwIm3DVertex vertexBuffer[600]; // 0x0000
    u32 vertexCount;              // 0x5460
    s32 triangleCount;            // 0x5464
    u8 pad_5468[0x08];            // 0x5468
    FldShadowProjectionTail tail; // 0x5470
} FldShadowProjectionWork;
typedef struct FldShadowAtomicContext
{
    struct RpIntersection* intersection; // 0x00
    FldShadowProjectionWork* work; // 0x04
    RpAtomic* atomic;             // 0x08
} FldShadowAtomicContext;
extern void* func_00464020(void* world, void* intersection, void* callback, void* data);
void* FldShadow_ProjectTriangle(void* ignored1,
                    void* ignored2,
                    const FldShadowTriangle* tri,
                    void* data);
KwlnTask* K_SPipe_CreateShadowNodeTask(KwlnTask* draw3DTask);
typedef struct FldShadowRingWork
{
    f32 radius;           // 0x00
    RpAtomic* renderObject; // 0x04
    RpMaterial* colorData;  // 0x08
} FldShadowRingWork;
#define KWLN_ALLOC2(size, flags) RwMalloc((size), (flags))
#define KWLN_FREE(memory) RwFree(memory)
#define KWLN_ALLOC3(count, size, flags) RwCalloc((count), (size), (flags))
void H_Snd_StopBgm();
typedef struct KwlnDraw3DWork
{
    u32 rasterA;
    u32 rasterB;
} KwlnDraw3DWork;


// FUN_00199410
void K_SPipe_Destroy3DDrwTask(KwlnTask* draw3DTask)
{
    KWLN_FREE(draw3DTask->workData);
    gDraw3DTask = NULL;
}

/* Creates the "3D Draw" task under the root (asserts it is the only one) with the two show rasters and its
 * shadow-node, begin and end child tasks. */
// FUN_00199440
KwlnTask* K_SPipe_Create3DDrwTask(KwlnTask* rootTask)
{
    KwlnDraw3DWork* work;

    if (gDraw3DTask != NULL)
    {
        K_Assert("k_spipe.c", 0x76);
    }

    work = (KwlnDraw3DWork*)KWLN_ALLOC3(1, sizeof(KwlnDraw3DWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    gDraw3DTask = kwlnTaskCreate(rootTask, "3D Draw", KWLN_PRIO_3D_DRAW, NULL, K_SPipe_Destroy3DDrwTask, work);
    work->rasterA = gShowRasterRasterB;
    work->rasterB = gShowRasterRasterA;
    K_SPipe_CreateShadowNodeTask(gDraw3DTask);
    K_SPipe_Create3DDrwBeginTask(gDraw3DTask);
    K_SPipe_Create3DDrwEndTask(gDraw3DTask);

    return gDraw3DTask;
}

// FUN_00199520
void* K_SPipe_Update3DDrwBeginTask(KwlnTask* draw3DBeginTask)
{
    if (kwlnCameraBeginUpdate() != NULL)
    {
        kwlnSetFlags(KWLN_FLAG_ERR | KWLN_FLAG_3DDRAW, false);
        kwlnSetFlags(KWLN_FLAG_3DDRAW, true);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
        kwlnTaskIsPriorityGateAOpen();
    }
    else
    {
        K_Assert("k_spipe.c", 385);
        kwlnSetFlags(KWLN_FLAG_ERR, true);
    }

    return KWLNTASK_CONTINUE;
}

// FUN_001995f0
void* K_SPipe_Update3DDrwEndTask(KwlnTask* draw3DEndTask)
{
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, false);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
    RwRenderStateSet(rwRENDERSTATEFOGCOLOR, PACK_RWRGBA(gFogRed, gFogGreen, gFogBlue, gFogAlpha));
    RwRenderStateSet(rwRENDERSTATEFOGTYPE, rwFOGTYPELINEAR);

    kwlnCameraEndUpdate();

    kwlnSetFlags(KWLN_FLAG_2DDRAW | KWLN_FLAG_3DDRAW, false);

    return KWLNTASK_CONTINUE;
}

// FUN_001996c0
KwlnTask* K_SPipe_Create3DDrwBeginTask(KwlnTask* draw3DTask)
{
    return kwlnTaskCreate(draw3DTask, "3D Draw Begin", KWLN_PRIO_3D_DRAW_BEGIN, K_SPipe_Update3DDrwBeginTask, NULL, NULL);
}

// FUN_00199700
KwlnTask* K_SPipe_Create3DDrwEndTask(KwlnTask* draw3DTask)
{
    return kwlnTaskCreate(draw3DTask, "3D Draw End", KWLN_PRIO_3D_DRAW_END, K_SPipe_Update3DDrwEndTask, NULL, NULL);
}

/* Per frame: clears the main camera (colour and Z) and empties the field clump blend list (gKClumpBlendList) before
 * the frame's draw tasks. */
// FUN_00199740
void* K_SPipe_UpdateShadowNodeTask(KwlnTask* shadowNodeTask)
{
    RwCameraClear(kwlnGetMainCamera(), kwlnGetClearColor(), rwCAMERACLEAR1 | rwCAMERACLEARZ);
    K_Clump_ClearNodeList(&gKClumpBlendList);

    return KWLNTASK_CONTINUE;
}


















// FUN_001997a0
KwlnTask* K_SPipe_CreateShadowNodeTask(KwlnTask* draw3DTask)
{
    return kwlnTaskCreate(draw3DTask, "shadow node(camera all clear)", KWLN_PRIO_SHADOW_NODE, K_SPipe_UpdateShadowNodeTask, NULL, NULL);
}

/* Draws a screen-aligned gradient quad (top colour to bottom colour) between the given corners at the given depth
 * with RwIm2D. */
// FUN_001997e0
u32 K_FldShadow_Draw(f32 xLeft, f32 yTop,
                     f32 xRight, f32 yBot,
                     const RwRGBA* topColor, const RwRGBA* botColor,
                     f32 zBufferNear, f32 recipZ)
{
    RwIm2DVertex vertices[4];

    vertices[0].u.els.scrVertex.x = xLeft;
    vertices[0].u.els.scrVertex.y = yTop;
    vertices[0].u.els.scrVertex.z = zBufferNear;
    vertices[0].u.els.color.r = topColor->r;
    vertices[0].u.els.color.g = topColor->g;
    vertices[0].u.els.color.b = topColor->b;
    vertices[0].u.els.color.a = topColor->a;
    vertices[0].u.els.recipZ = recipZ;

    vertices[1].u.els.scrVertex.x = xLeft;
    vertices[1].u.els.scrVertex.y = yBot;
    vertices[1].u.els.scrVertex.z = zBufferNear;
    vertices[1].u.els.color.r = botColor->r;
    vertices[1].u.els.color.g = botColor->g;
    vertices[1].u.els.color.b = botColor->b;
    vertices[1].u.els.color.a = botColor->a;
    vertices[1].u.els.recipZ = recipZ;

    vertices[2].u.els.scrVertex.x = xRight;
    vertices[2].u.els.scrVertex.y = yTop;
    vertices[2].u.els.scrVertex.z = zBufferNear;
    vertices[2].u.els.color.r = topColor->r;
    vertices[2].u.els.color.g = topColor->g;
    vertices[2].u.els.color.b = topColor->b;
    vertices[2].u.els.color.a = topColor->a;
    vertices[2].u.els.recipZ = recipZ;

    vertices[3].u.els.scrVertex.x = xRight;
    vertices[3].u.els.scrVertex.y = yBot;
    vertices[3].u.els.scrVertex.z = zBufferNear;
    vertices[3].u.els.color.r = botColor->r;
    vertices[3].u.els.color.g = botColor->g;
    vertices[3].u.els.color.b = botColor->b;
    vertices[3].u.els.color.a = botColor->a;
    vertices[3].u.els.recipZ = recipZ;

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

    return true;
}

/* Tear down a partially built shadow camera, detaching and destroying its frame and depth raster but only
 * detaching its color raster. Null is safe. */
// FUN_00199c60
void FldShadow_DestroyCamera(RwCamera* camera)
{
    RwFrame* frame;
    RwRaster* zBuffer;

    if (camera == NULL)
    {
        return;
    }

    frame = (RwFrame*)camera->object.object.parent;
    if (frame != NULL)
    {
        func_004d1840(camera, NULL);
        FUN_004caf80(frame);
    }

    zBuffer = camera->zBuffer;
    if (zBuffer != NULL)
    {
        camera->zBuffer = NULL;
        func_004cde90(zBuffer);
    }

    if (camera->frameBuffer != NULL)
    {
        camera->frameBuffer = NULL;
    }
    func_004ca030(camera);
}

/* W377: stacking opt_loop_invariants on and opt_propagation off improves func_0019a420 (nd1122 -> nd1083; object 1748/1808). */
// FUN_00199cf0
RpAtomic* FldShadow_AccumulateAtomicBounds(RpAtomic* atomic, void* data)
{
    FldShadowBoundsAccum* accum = data;
    const RwSphere* sphere;

    sphere = func_004912b0(atomic);
    if (sphere->radius > accum->radius)
    {
        sphere = func_004912b0(atomic);
        accum->center = sphere->center;
        accum->largestAtomic = atomic;
    }
    sphere = func_004912b0(atomic);
    accum->radius += sphere->radius;
    accum->count++;
    return atomic;
}

/* Cull by facing and projection bounds, then append three offset vertices with shadow UVs and optional depth fade,
 * flushing a full batch first. Return the input triangle even when culled. */
// FUN_00199d90
void* FldShadow_ProjectTriangle(void* ignored1,
                    void* ignored2,
                    const FldShadowTriangle* tri,
                    void* data)
{
    FldShadowProjectionWork* work = data;
    FldShadowProjectionTail* base = &work->tail;
    RwV3d positions[3];
    RwV3d projected[3];
    RwV3d firstPosition;
    RwV3d secondPosition;
    RwV3d thirdPosition;
    const RwV3d* normal = &tri->normal;
    const RwV3d* direction = &base->projectionNormal;
    f32 dot;
    f32 normalOffsetX;
    f32 normalOffsetY;
    f32 normalOffsetZ;
    u32 vertexCount;
    RwIm3DVertex* output;

    (void)ignored1;
    (void)ignored2;
    dot = normal->x * direction->x + normal->y * direction->y + normal->z * direction->z;
    if (dot > 0.0f)
    {
        return (void*)tri;
    }
    positions[0] = *tri->vertices[0];
    positions[1] = *tri->vertices[1];
    positions[2] = *tri->vertices[2];
    RwV3dTransformPoints(projected, positions, 3, &base->projectionMatrix);
    normalOffsetX = 1.5f * normal->x;
    normalOffsetY = 1.5f * normal->y;
    normalOffsetZ = 1.5f * normal->z;
    positions[0].x += normalOffsetX;
    positions[0].y += normalOffsetY;
    positions[0].z += normalOffsetZ;
    positions[1].x += normalOffsetX;
    positions[1].y += normalOffsetY;
    positions[1].z += normalOffsetZ;
    positions[2].x += normalOffsetX;
    positions[2].y += normalOffsetY;
    positions[2].z += normalOffsetZ;
    if (!((projected[0].z >= 0.0f || projected[1].z >= 0.0f || projected[2].z >= 0.0f) &&
          (projected[0].x >= 0.0f || projected[1].x >= 0.0f || projected[2].x >= 0.0f) &&
          (projected[0].x <= 1.0f || projected[1].x <= 1.0f || projected[2].x <= 1.0f) &&
          (projected[0].y >= 0.0f || projected[1].y >= 0.0f || projected[2].y >= 0.0f) &&
          (projected[0].y <= 1.0f || projected[1].y <= 1.0f || projected[2].y <= 1.0f)))
    {
        return (void*)tri;
    }
    vertexCount = work->vertexCount;
    if (vertexCount > 0x255U)
    {
        if (RwIm3DTransform(work->vertexBuffer, vertexCount, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != 0)
        {
            func_004f2150(rwPRIMTYPETRILIST);
            func_004f1f80();
        }
        base->flushedTriangles++;
        work->vertexCount = 0;
    }
    output = &work->vertexBuffer[work->vertexCount];
    firstPosition.x = positions[0].x;
    firstPosition.y = positions[0].y;
    firstPosition.z = positions[0].z;
    output[0].objVertex = firstPosition;
    secondPosition.x = positions[1].x;
    secondPosition.y = positions[1].y;
    secondPosition.z = positions[1].z;
    output[1].objVertex = secondPosition;
    thirdPosition.x = positions[2].x;
    thirdPosition.y = positions[2].y;
    thirdPosition.z = positions[2].z;
    output[2].objVertex = thirdPosition;
    output[0].u = projected[0].x;
    output[1].u = projected[1].x;
    output[2].u = projected[2].x;
    output[0].v = projected[0].y;
    output[1].v = projected[1].y;
    output[2].v = projected[2].y;
    if (base->depthAlpha != 0)
    {
        {
            f32 z0 = projected[0].z;
            f32 firstFade = 1.0f - z0 * z0;
            u32 firstAlpha;
            if (firstFade < 0.0f)
            {
                firstAlpha = 0;
            }
            else
            {
                u8 firstBaseAlpha = base->alpha;
                f32 firstAlphaScale = (f32)(u32)firstBaseAlpha;
                firstAlpha = (u8)(firstFade * firstAlphaScale);
            }
            output[0].c.color.r = firstAlpha;
            output[0].c.color.g = firstAlpha;
            output[0].c.color.b = firstAlpha;
            output[0].c.color.a = firstAlpha;
        }
        {
            f32 z1 = projected[1].z;
            f32 secondFade = 1.0f - z1 * z1;
            u32 secondAlpha;
            if (secondFade < 0.0f)
            {
                secondAlpha = 0;
            }
            else
            {
                u8 secondBaseAlpha = base->alpha;
                f32 secondAlphaScale = (f32)(u32)secondBaseAlpha;
                secondAlpha = (u8)(secondFade * secondAlphaScale);
            }
            output[1].c.color.r = secondAlpha;
            output[1].c.color.g = secondAlpha;
            output[1].c.color.b = secondAlpha;
            output[1].c.color.a = secondAlpha;
        }
        {
            f32 z2 = projected[2].z;
            f32 thirdFade = 1.0f - z2 * z2;
            u32 thirdAlpha;
            if (thirdFade < 0.0f)
            {
                thirdAlpha = 0;
            }
            else
            {
                u8 thirdBaseAlpha = base->alpha;
                f32 thirdAlphaScale = (f32)(u32)thirdBaseAlpha;
                thirdAlpha = (u8)(thirdFade * thirdAlphaScale);
            }
            output[2].c.color.r = thirdAlpha;
            output[2].c.color.g = thirdAlpha;
            output[2].c.color.b = thirdAlpha;
            output[2].c.color.a = thirdAlpha;
        }
    }
    else
    {
        u8 b = base->alpha;
        output[0].c.color.r = b;
        output[0].c.color.g = b;
        output[0].c.color.b = b;
        output[0].c.color.a = b;
        output[1].c.color.r = b;
        output[1].c.color.g = b;
        output[1].c.color.b = b;
        output[1].c.color.a = b;
        output[2].c.color.r = b;
        output[2].c.color.g = b;
        output[2].c.color.b = b;
        output[2].c.color.a = b;
    }
    work->vertexCount += 3;
    return (void*)tri;
}



// 00678960

//
// to help visualizing:
//
// (xLeft, yTop)  [0] --------- [2] (xRigth, yTop)
//                |   \           |
//                |     \         |
//                |       \       |
//                |         \     |
//                |           \   |
// (xLeft, yBot)  [1] --------- [3]  (xRight, yBot)
/* measured: retail needs loop-invariant motion enabled here. */
#pragma opt_loop_invariants on
/* Transform the atomic's vertices by its frame, but use the supplied normal for culling and offset. Batch
 * surviving triangles with projected UVs and optional depth fade; always return the input triangle. */
// FUN_0019a420
void* FldShadow_ProjectSkinnedTriangle(void* ignored,
                    const FldShadowTriangle* triangle,
                    void* data)
{
    FldShadowAtomicContext* context = data;
    FldShadowProjectionTail* base = &context->work->tail;
    RwV3d normal;
    RwV3d positions[3];
    RwV3d projected[3];
    RwV3d skinned[3];
    RwV3d firstPosition;
    RwV3d secondPosition;
    RwV3d thirdPosition;
    f32 component;
    RwV3d* direction = &base->projectionNormal;
    f32 dot;
    f32 normalOffsetX;
    f32 normalOffsetY;
    f32 normalOffsetZ;
    u32 vertexCount;
    RwIm3DVertex* output;
    s32 i;

    (void)ignored;
    normal = triangle->normal;
    for (i = 0; i < 3; i++)
    {
        RwV3dTransformPoints(&skinned[i], triangle->vertices[i], 1,
                      RwFrameGetLTM(context->atomic->object.object.parent));
    }
    dot = normal.x * direction->x + normal.y * direction->y + normal.z * direction->z;
    if (dot > 0.0f)
    {
        return (void*)triangle;
    }
    positions[0] = skinned[0];
    positions[1] = skinned[1];
    positions[2] = skinned[2];
    RwV3dTransformPoints(projected, positions, 3, &base->projectionMatrix);
    normalOffsetX = 1.5f * normal.x;
    normalOffsetY = 1.5f * normal.y;
    normalOffsetZ = 1.5f * normal.z;
    positions[0].x += normalOffsetX;
    positions[0].y += normalOffsetY;
    positions[0].z += normalOffsetZ;
    positions[1].x += normalOffsetX;
    positions[1].y += normalOffsetY;
    positions[1].z += normalOffsetZ;
    positions[2].x += normalOffsetX;
    positions[2].y += normalOffsetY;
    positions[2].z += normalOffsetZ;
    if (!((projected[0].z >= 0.0f || projected[1].z >= 0.0f || projected[2].z >= 0.0f) &&
          (projected[0].x >= 0.0f || projected[1].x >= 0.0f || projected[2].x >= 0.0f) &&
          (projected[0].x <= 1.0f || projected[1].x <= 1.0f || projected[2].x <= 1.0f) &&
          (projected[0].y >= 0.0f || projected[1].y >= 0.0f || projected[2].y >= 0.0f) &&
          (projected[0].y <= 1.0f || projected[1].y <= 1.0f || projected[2].y <= 1.0f)))
    {
        return (void*)triangle;
    }
    vertexCount = context->work->vertexCount;
    if (vertexCount > 0x255U)
    {
        if (RwIm3DTransform(context->work->vertexBuffer, vertexCount, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != 0)
        {
            func_004f2150(rwPRIMTYPETRILIST);
            func_004f1f80();
        }
        base->flushedTriangles++;
        context->work->vertexCount = 0;
    }
    output = &context->work->vertexBuffer[context->work->vertexCount];
    firstPosition.x = positions[0].x;
    firstPosition.y = positions[0].y;
    firstPosition.z = positions[0].z;
    output[0].objVertex = firstPosition;
    secondPosition.x = positions[1].x;
    secondPosition.y = positions[1].y;
    secondPosition.z = positions[1].z;
    output[1].objVertex = secondPosition;
    thirdPosition.x = positions[2].x;
    thirdPosition.y = positions[2].y;
    thirdPosition.z = positions[2].z;
    output[2].objVertex = thirdPosition;
    output[0].u = projected[0].x;
    output[1].u = projected[1].x;
    output[2].u = projected[2].x;
    output[0].v = projected[0].y;
    output[1].v = projected[1].y;
    output[2].v = projected[2].y;
    if (base->depthAlpha != 0)
    {
        {
            f32 z0 = projected[0].z;
            f32 firstFade = 1.0f - z0 * z0;
            u32 firstAlpha;
            if (firstFade < 0.0f)
            {
                firstAlpha = 0;
            }
            else
            {
                u8 firstBaseAlpha = base->alpha;
                f32 firstAlphaScale = (f32)(u32)firstBaseAlpha;
                firstAlpha = (u8)(firstFade * firstAlphaScale);
            }
            output[0].c.color.r = firstAlpha;
            output[0].c.color.g = firstAlpha;
            output[0].c.color.b = firstAlpha;
            output[0].c.color.a = firstAlpha;
        }
        {
            f32 z1 = projected[1].z;
            f32 secondFade = 1.0f - z1 * z1;
            u32 secondAlpha;
            if (secondFade < 0.0f)
            {
                secondAlpha = 0;
            }
            else
            {
                u8 secondBaseAlpha = base->alpha;
                f32 secondAlphaScale = (f32)(u32)secondBaseAlpha;
                secondAlpha = (u8)(secondFade * secondAlphaScale);
            }
            output[1].c.color.r = secondAlpha;
            output[1].c.color.g = secondAlpha;
            output[1].c.color.b = secondAlpha;
            output[1].c.color.a = secondAlpha;
        }
        {
            f32 z2 = projected[2].z;
            f32 thirdFade = 1.0f - z2 * z2;
            u32 thirdAlpha;
            if (thirdFade < 0.0f)
            {
                thirdAlpha = 0;
            }
            else
            {
                u8 thirdBaseAlpha = base->alpha;
                f32 thirdAlphaScale = (f32)(u32)thirdBaseAlpha;
                thirdAlpha = (u8)(thirdFade * thirdAlphaScale);
            }
            output[2].c.color.r = thirdAlpha;
            output[2].c.color.g = thirdAlpha;
            output[2].c.color.b = thirdAlpha;
            output[2].c.color.a = thirdAlpha;
        }
    }
    else
    {
        u8 b = base->alpha;
        output[0].c.color.r = b;
        output[0].c.color.g = b;
        output[0].c.color.b = b;
        output[0].c.color.a = b;
        output[1].c.color.r = b;
        output[1].c.color.g = b;
        output[1].c.color.b = b;
        output[1].c.color.a = b;
        output[2].c.color.r = b;
        output[2].c.color.g = b;
        output[2].c.color.b = b;
        output[2].c.color.a = b;
    }
    context->work->vertexCount += 3;
    return (void*)triangle;
}
#pragma opt_loop_invariants reset




/* Removing this worsens FldShadow_ProjectOntoWorld (nd1126 -> nd1129) - measured W161. */
// FUN_0019ab30
RpAtomic* FldShadow_ProjectAtomic(RpAtomic* atomic, void* data)
{
    FldShadowAtomicContext* context = data;

    context->atomic = atomic;
    func_00464120(atomic, context->intersection, FldShadow_ProjectSkinnedTriangle, context);
    return atomic;
}







/* P4 sibling FldShadow_DrawProjection. */
/* measured: FldShadow_ProjectOntoWorld edits 70 -> 0 with opt_loop_invariants on and 36 -> 0 with opt_lifetimes on. What closed the last 56:
 * - RwRenderStateSet instead of a pointer local to the device slot (56 -> 19);
 * - the dungeon ranges as `>= 0x33 && <= 0x3a` (k_fldrc's spelling; retail's `slti $at` at 0x0019AE1C), read from gMtScene per term;
 * - FldrcRes::entries is an array in the record (retail indexes the record address and loads at 0x18, 0x0019B100);
 * - FldShadowProjectionWork::vertexCount is unsigned, as RwIm3DTransform takes it (retail loads it after the buffer argument);
 * - the camera matrix address is formed before the at-vector copy (0x0019AC9C). */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Project the shadow raster onto world triangles (kind 0) or scene atomics (1). Opacity sign selects blending;
 * magnitude sets alpha. Change render state, flush the batch and record triangleCount; return 1 even if empty. */
// FUN_0019AB80
s32 FldShadow_ProjectOntoWorld(RwCamera* shadowCamera, RwRaster* shadowRaster, s32 collisionKind, RpIntersection* intersection, f32 opacity, f32 depth,
                  s32 fadeWithDepth, FldShadowProjectionWork* projection)
{
    s32 index;
    u16 ids[8];
    s32 i;
    s32 count;
    s32 xGrid;
    FldrcRes* field;
    s32 zGrid;
    ResrcFld* sceneResource;
    f32 viewWindow;
    RwV3d scale;
    RwV3d translation;
    ResrcModelChar* tile;
    FldShadowAtomicContext context;
    void* collisionWorld;
    RwFrame* frame;
    RwMatrix* cameraMatrix;
    ResrcFld* resources[8];

    sceneResource = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, shadowRaster);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, 3);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, 5);
    if (opacity < 0.0f)
    {
        opacity = -opacity;
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, 5);
    }
    else
    {
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, 6);
    }
    frame = (RwFrame*)shadowCamera->object.object.parent;
    cameraMatrix = &frame->modelling;
    projection->tail.projectionNormal = cameraMatrix->at;
    viewWindow = shadowCamera->viewWindow.x;
    RwMatrixInvert(&projection->tail.projectionMatrix, cameraMatrix);
    scale.y = -0.5f / viewWindow;
    scale.x = scale.y;
    scale.z = 1.0f / (depth + viewWindow);
    RwMatrixScale(&projection->tail.projectionMatrix, &scale, rwCOMBINEPOSTCONCAT);
    translation.y = 0.5f;
    translation.x = 0.5f;
    translation.z = 0.0f;
    RwMatrixTranslate(&projection->tail.projectionMatrix, &translation, rwCOMBINEPOSTCONCAT);
    projection->tail.depthAlpha = fadeWithDepth;
    projection->tail.alpha = (u8)(255.0f * opacity);
    projection->tail.flushedTriangles = 0;
    projection->vertexCount = 0;
    if (collisionKind == 0)
    {
        field = sceneResource->fieldData;
        if (field->shadowWorldOrClump != NULL)
        {
            collisionWorld = field->shadowWorldOrClump;
        }
        else
        {
            collisionWorld = field->primaryWorldOrClump;
        }
        func_00464020(collisionWorld, intersection, FldShadow_ProjectTriangle, projection);
    }
    else if (collisionKind == 1)
    {
        count = 0;
        context.intersection = intersection;
        context.work = projection;
        if (K_Scene_IsRandomDungeonFloor() == 1 || (gMtScene->fldMajorId >= FLD_MAJOR_BOSS_FIRST && gMtScene->fldMajorId <= FLD_MAJOR_BOSS_LAST) ||
            (gMtScene->fldMajorId >= FLD_MAJOR_ANSWER_BOSS_FIRST && gMtScene->fldMajorId <= FLD_MAJOR_ANSWER_BOSS_LAST))
        {
            tile = (ResrcModelChar*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
            xGrid = K_FldFrame_CtlGetXGrid(tile->collisCtlTask);
            zGrid = K_FldFrame_CtlGetZGrid(tile->collisCtlTask);
            ids[0] = K_Field_Get()->dungeonCells[zGrid][xGrid].resourceId;
            resources[0] = (ResrcFld*)MT_Scene_GetRes(ids[0]);
            if (resources[0] != NULL)
            {
                count++;
            }
            ids[1] = K_Field_Get()->dungeonCells[zGrid][xGrid + 1].resourceId;
            for (i = 0; i < count; i++)
            {
                if (ids[1] == ids[i])
                {
                    break;
                }
            }
            if (i >= count)
            {
                resources[count] = (ResrcFld*)MT_Scene_GetRes(ids[1]);
                if (resources[count] != NULL)
                {
                    count++;
                }
            }
            ids[2] = K_Field_Get()->dungeonCells[zGrid][xGrid - 1].resourceId;
            for (i = 0; i < count; i++)
            {
                if (ids[2] == ids[i])
                {
                    break;
                }
            }
            if (i >= count)
            {
                resources[count] = (ResrcFld*)MT_Scene_GetRes(ids[2]);
                if (resources[count] != NULL)
                {
                    count++;
                }
            }
            ids[3] = K_Field_Get()->dungeonCells[zGrid + 1][xGrid].resourceId;
            for (i = 0; i < count; i++)
            {
                if (ids[3] == ids[i])
                {
                    break;
                }
            }
            if (i >= count)
            {
                resources[count] = (ResrcFld*)MT_Scene_GetRes(ids[3]);
                if (resources[count] != NULL)
                {
                    count++;
                }
            }
            ids[4] = K_Field_Get()->dungeonCells[zGrid - 1][xGrid].resourceId;
            for (i = 0; i < count; i++)
            {
                if (ids[4] == ids[i])
                {
                    break;
                }
            }
            if (i >= count)
            {
                resources[count] = (ResrcFld*)MT_Scene_GetRes(ids[4]);
                if (resources[count] != NULL)
                {
                    count++;
                }
            }
        }
        else
        {
            resources[0] = sceneResource;
            count++;
        }
        for (index = 0; index < count; index++)
        {
            ResrcFld* resource = resources[index];

            field = resource->fieldData;
            if (field->shadowWorldOrClump != NULL)
            {
                func_004916d0(field->shadowWorldOrClump, FldShadow_ProjectAtomic, &context);
            }
            else
            {
                u32 k;

                for (k = 0; k < ((FldrcRes*)resource->fieldData)->entryCount; k++)
                {
                    func_004916d0(((FldrcRes*)resources[index]->fieldData)->entries[k], FldShadow_ProjectAtomic, &context);
                }
            }
        }
    }
    projection->triangleCount = (projection->vertexCount + projection->tail.flushedTriangles * 600) / 3U;
    if (projection->vertexCount != 0)
    {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, shadowRaster);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
        if (RwIm3DTransform(projection->vertexBuffer, projection->vertexCount, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != NULL)
        {
            func_004f2150(rwPRIMTYPETRILIST);
            func_004f1f80();
        }
        if (gFogEnabled == 1)
        {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
        }
        projection->vertexCount = 0;
    }
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, 6);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, 5);
    return 1;
}
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset

/* The render-texture shadow task: state 0 loads the model and prepares the mode's resources (the ring shadow's geometry for modes 3
 * and 4), state 1 draws every frame, state 2 ends the task. Returns KWLNTASK_STOP to end it. */
// FUN_0019b2b0
void* K_SPipe_UpdateRenderTexForShadowTask(KwlnTask* renderTexTask)
{
    FldShadowRenderTex* shadow;
    RpIntersection intersection;
    FldShadowBoundsAccum bounds;
    RwSphere sphere;

    shadow = (FldShadowRenderTex*)renderTexTask->workData;
    if (!(shadow->res->flags & RESRC_FLAG_VISIBLE))
    {
        return KWLNTASK_CONTINUE;
    }
    if (shadow->paused == 1)
    {
        return KWLNTASK_CONTINUE;
    }
    switch (shadow->state)
    {
    case 0:
        switch (shadow->mode)
        {
        case 0:
            shadow->state++;
            break;
        case 1:
            if (mdlStreamRead(shadow->model) != 0)
            {
                memset(&bounds, 0, sizeof(FldShadowBoundsAccum));
                func_004916d0(mdlGetClump(shadow->model), FldShadow_AccumulateAtomicBounds, &bounds);
                shadow->largestAtomic = bounds.largestAtomic;
                shadow->projectionDistance = 90.0f;
                shadow->boundsCenter = bounds.center;
                shadow->boundsCenter.x = 0.0f;
                shadow->boundsCenter.z = 0.0f;
                shadow->boundsRadius = bounds.radius;
                shadow->state++;
            }
            break;
        case FLD_SHADOW_FULL_MODEL:
            if (mdlStreamRead(shadow->model) != 0)
            {
                mdlEnableFullShadow(shadow->model);
                shadow->state++;
            }
            break;
        case FLD_SHADOW_PROJECTED_RING:
        case FLD_SHADOW_RING:
            if (mdlStreamRead(shadow->model) != 0)
            {
                RpGeometry* geometry;
                RpTriangle* triangle;
                RwV3d* vertices;
                RwRGBA* colors;
                RpMorphTarget* morphTarget;
                f32 angle;
                s32 i;
                s32 j;
                s32 k;

                shadow->ring->colorData = func_00494be0();
                shadow->ring->colorData->color = gFldShadowRingColor;
                geometry = func_00493710(0x22, 0x20, 0x4a);
                triangle = geometry->triangles;
                for (i = 0; i < 0x20; i++)
                {
                    func_00493210(geometry, triangle, 0, i + 2, i + 1);
                    func_00493230(geometry, triangle, shadow->ring->colorData);
                    triangle++;
                }
                vertices = geometry->morphTarget->verts;
                angle = 0.0f;
                vertices[0].x = 0.0f;
                vertices[0].y = 5.0f;
                vertices[0].z = 0.0f;
                for (j = 0; j < 0x20; j++)
                {
                    RwV3d* vertex = &vertices[j];

                    vertex[1].x = shadow->ring->radius * cosf(angle);
                    vertex[1].y = 5.0f;
                    vertex[1].z = shadow->ring->radius * sinf(angle);
                    angle += 0.19634955f;
                }
                vertices[j + 1].x = shadow->ring->radius * cosf(0.0f);
                vertices[j + 1].y = 5.0f;
                vertices[j + 1].z = shadow->ring->radius * sinf(0.0f);
                colors = geometry->preLitLum;
                colors[0].r = 0;
                colors[0].g = 0;
                colors[0].b = 0;
                colors[0].a = 0x80;
                for (k = 0; k < 0x21; k++)
                {
                    RwRGBA* color = &colors[k];

                    color[1].r = 0;
                    color[1].g = 0;
                    color[1].b = 0;
                    color[1].a = 0;
                }
                RpGeometryUnlock(geometry);
                morphTarget = geometry->morphTarget;
                func_00492e20(morphTarget, &sphere);
                morphTarget->boundingSphere = sphere;
                shadow->ring->renderObject = func_00491880();
                func_004919b0(shadow->ring->renderObject, geometry, 0);
                func_00493b60(geometry);
                func_00492d10(shadow->ring->renderObject, func_004caf10());
                func_004cb930((RwFrame*)shadow->ring->renderObject->object.object.parent);
                shadow->state++;
            }
            break;
        }
        break;
    case 1:
        switch (shadow->mode)
        {
        case 0:
            break;
        case 1:
        {
            f32 extent;
            ResrcFld* fieldRes;

            intersection.type = rpINTERSECTBOX;
            extent = shadow->projectionDistance;
            intersection.t.box.sup.x = extent + mdlGetMatrix(shadow->model)->pos.x;
            intersection.t.box.sup.y = extent + mdlGetMatrix(shadow->model)->pos.y;
            intersection.t.box.sup.z = extent + mdlGetMatrix(shadow->model)->pos.z;
            intersection.t.box.inf.x = mdlGetMatrix(shadow->model)->pos.x - extent;
            intersection.t.box.inf.y = mdlGetMatrix(shadow->model)->pos.y - extent;
            intersection.t.box.inf.z = mdlGetMatrix(shadow->model)->pos.z - extent;
            if (RwCameraBeginUpdate(kwlnGetMainCamera()) != 0)
            {
                fieldRes = (ResrcFld*)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
                if (fieldRes != NULL)
                {
                    if (((FldrcRes*)fieldRes->fieldData)->flags & 1)
                    {
                        FldShadow_ProjectOntoWorld(shadow->camera, shadow->raster, 0, &intersection, 1.0f,
                                      shadow->projectionDistance / 2.0f, 0, shadow->projectionWork);
                    }
                    else
                    {
                        intersection.type = rpINTERSECTSPHERE;
                        intersection.t.sphere.center = mdlGetMatrix(shadow->model)->pos;
                        intersection.t.sphere.radius = shadow->projectionDistance;
                        FldShadow_ProjectOntoWorld(shadow->camera, shadow->raster, 1, &intersection, 1.0f,
                                      shadow->projectionDistance / 2.0f, 0, shadow->projectionWork);
                    }
                    if (gFogEnabled == 1)
                    {
                        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
                    }
                    RwCameraEndUpdate(kwlnGetMainCamera());
                }
            }
            break;
        }
        case FLD_SHADOW_FULL_MODEL:
            break;
        case FLD_SHADOW_PROJECTED_RING:
            if (RwCameraBeginUpdate(kwlnGetMainCamera()) != 0)
            {
                RwV3d clearedOrigin = {0.0f, 0.0f, 0.0f}; /* retail clears these 12 bytes in a byte loop (0x0019b948) and never reads them */
                RwMatrix savedMatrix;
                RwMatrix mirrorMatrix;
                RwV3d scale;
                RwMatrixTolerance tolerance;

                savedMatrix = *mdlGetMatrix(shadow->model);
                mirrorMatrix = savedMatrix;
                if (!(shadow->projectionAxis.x <= shadow->projectionAxis.z))
                {
                    scale.x = 1.0f;
                    scale.y = 1.0f;
                    scale.z = -1.0f;
                    mirrorMatrix.pos.z = shadow->sourcePosition.z + shadow->sourcePosition.z - mirrorMatrix.pos.z;
                }
                else
                {
                    scale.x = -1.0f;
                    scale.y = 1.0f;
                    scale.z = 1.0f;
                    mirrorMatrix.pos.x = shadow->sourcePosition.x + shadow->sourcePosition.x - mirrorMatrix.pos.x;
                }
                shadow->model->flags |= FLDSHADOW_MODEL_FLAGS_SHADOWPASS;
                mdlScale(shadow->model, &scale, rwCOMBINEPOSTCONCAT);
                mdlGetMatrix(shadow->model)->pos = mirrorMatrix.pos;
                RwEngineGetMatrixTolerances(&tolerance);
                RwMatrixOptimize(mdlGetMatrix(shadow->model), &tolerance);
                RwMatrixUpdate(mdlGetMatrix(shadow->model));
                shadow->model->flags |= MDL_FLAG_CULLFRONT;
                mdlUpdateModelMatrix(shadow->model);
                mdlUpdatePoseMatrices(shadow->model);
                mdlDraw(shadow->model);
                shadow->model->flags &= ~MDL_FLAG_CULLFRONT;
                RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
                *mdlGetMatrix(shadow->model) = savedMatrix;
                shadow->model->flags &= ~FLDSHADOW_MODEL_FLAGS_SHADOWPASS;
                mdlUpdateModelMatrix(shadow->model);
                mdlUpdatePoseMatrices(shadow->model);
                RwCameraEndUpdate(kwlnGetMainCamera());
            }
            /* fall through */
        case FLD_SHADOW_RING:
        {
            RwV3d position;

            position = mdlGetMatrix(shadow->model)->pos;
            RwFrameTranslate((RwFrame*)shadow->ring->renderObject->object.object.parent, &position, rwCOMBINEREPLACE);
            if (RwCameraBeginUpdate(kwlnGetMainCamera()) != 0)
            {
                RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
                RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                shadow->ring->renderObject->renderCallBack(shadow->ring->renderObject);
                if (gFogEnabled == 1)
                {
                    RwRenderStateSet(rwRENDERSTATEFOGENABLE, 1);
                }
                RwCameraEndUpdate(kwlnGetMainCamera());
            }
            break;
        }
        }
        break;
    case 2:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}













/* W377: opt_dead_assignments off improves K_FldShadow_UpdateShadowMapTask (nd2297 -> nd2260; object 3520/3520). */



































#include "Kernel/Kwln/kwlnRoot.h"
#include "h_snd.h"
#include "h_fade.h"
#include "h_dbprt.h"
#include "Main/Game/gm_root.h"
#include "h_chrdsp.h"
#include "Yajima/y_misc.h"
#include "rw/rprandom.h"
#include "sce/eeregs.h"
// FUN_0019bcf0
void K_SPipe_DestroyRenderTexForShadowTask(KwlnTask* renderTexTask)
{
    KwlnTask* task;
    FldShadowRenderTex* shadow;
    RwCamera* camera;
    RwFrame* frame;
    RwRaster* raster;

    task = renderTexTask;
    shadow = (FldShadowRenderTex*)task->workData;
    switch (shadow->mode)
    {
    case 1:
        RpWorldRemoveCamera(kwlnGetWorld(gCurrWorldIdx), shadow->camera);
    camera = shadow->camera;
    if (camera != NULL)
    {
        frame = (RwFrame*)camera->object.object.parent;
        if (frame != NULL)
        {
            func_004d1840(camera, NULL);
            FUN_004caf80(frame);
        }
        raster = camera->zBuffer;
        if (raster != NULL)
        {
            camera->zBuffer = NULL;
            func_004cde90(raster);
        }
        if (camera->frameBuffer != NULL)
        {
            camera->frameBuffer = NULL;
        }
        func_004ca030(camera);
    }
    FUN_004f1780(shadow->raster, false);
    func_004cde90(shadow->raster);
    func_004d0be0(shadow->texture, NULL);
    RwTextureDestroy(shadow->texture);
    if (shadow->projectionWork != NULL)
    {
        RwFree(shadow->projectionWork);
    }
    /* fallthrough */

    case FLD_SHADOW_PROJECTED_RING:
    case FLD_SHADOW_RING:
    default:
        break;
    }

    if (shadow->ring != NULL)
    {
        if (shadow->ring->colorData != NULL)
        {
            func_00494cc0(shadow->ring->colorData);
        }
        if (shadow->ring->renderObject != NULL)
        {
            frame = (RwFrame*)shadow->ring->renderObject->object.object.parent;
            FUN_004caf80(frame);
            func_00491a80(shadow->ring->renderObject);
        }
        RwFree(shadow->ring);
    }
    RwFree(task->workData);
}
