#include "Kosaka/Field/k_shadow.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "rw/rwcore.h"
#include "rw/rwTextureInternal.h"
#include "rw/rpworld.h"
#include "libm.h"
#include "rw/rpgeometry.h"
#include "rw/rpworldTypes.h"
#include "Graphics/Model/mdlManager.h"
#include "Kernel/Kwln/kwln.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "sce/eekernel.h"
#include "libc.h"
#include "rwEngineCalls.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
s32 FldShadow_PollIntcBit13(void);
extern f32 cosf(f32 x);
extern f32 sinf(f32 x);
extern void* K_SPipe_UpdateRenderTexForShadowTask(KwlnTask* renderTexTask);
extern void K_SPipe_DestroyRenderTexForShadowTask(KwlnTask* renderTexTask);
extern void FldShadow_DestroyCamera(RwCamera* camera);
extern void FUN_004f1780(RwRaster* raster, u32 enabled);
extern void* func_004d0be0(RwTexture* texture, RwRaster* raster);
extern RwCamera* func_004ca090(void);
extern RwFrame* func_004caf10(void);
extern RwFrame* func_004cb930(RwFrame* frame);

extern s32 (**D_00882204[])(s32, s32, s32, u8 *, u8 *);
extern s32 EnableIntc(s32 cause);
extern s32 RemoveIntcHandler(s32 cause, s32 handle);

typedef struct FldShadowRingWork FldShadowRingWork;

typedef struct FldShadowRenderTex
{
    s32 state;              // 0x00
    u32 paused;             // 0x04. 1 while the render-texture shadow is paused (K_SPipe_UpdateRenderTexForShadowTask returns CONTINUE; set by K_FldShadow_SetRenderTexPaused)
    u16 resTypeId;          // 0x08
    u16 mode;               // 0x0a
    Resrc* res;             // 0x0c
    Model* model;           // 0x10
    void* largestAtomic;    // 0x14. Largest atomic of the shadow model (FldShadowBoundsAccum.largestAtomic from FldShadow_AccumulateAtomicBounds, stored in K_SPipe_UpdateRenderTexForShadowTask next to boundsCenter/boundsRadius); never read. FldShadowRenderTex is declared in both k_shadow.c and k_spipe.c with different splits of 0x1c-0x3b
    f32 projectionDistance; // 0x18
    u8 unk_1c[0x20];
    RwTexture* texture;     // 0x3c
    RwRaster* raster;       // 0x40
    RwCamera* camera;       // 0x44
    struct FldShadowProjectionWork* projectionWork; // 0x48. 0x54d0-byte projection work (RwCalloc'd for mode 1 in K_FldShadow_CreateRenderTexTask, passed as the projection argument, freed with the task)
    union
    {
        f32* radius;            // 0x4c. Field-shadow radius (RwV3d)
        FldShadowRingWork* ring; // 0x4c. Ring-shadow work
    };
    u8 unk_50[0x24];
    RwV3d sourcePosition;   // 0x74
    RwV3d projectionAxis;  // 0x80
} FldShadowRenderTex;

#define FLDSHADOW_RESOURCE_FLAGS_DRAW 0x00000002
#define FLDSHADOW_RESOURCE_FLAGS_MATRIX 0x80000000
#define FLDSHADOW_MODEL_FLAGS_SHADOWPASS 0x0004

/* Shadow-pass bookkeeping shared with the Kosaka scene pipe. */
#define FLDSHADOW_TASK_NAME ((const char*)0x00678930)
#define FLDSHADOW_SOURCE_FILE ((const char*)0x00678948)

extern RwMatrix* func_004c2fb0(RwMatrix* matrixOut, RwMatrix* matrixIn);
extern void mdlDraw(Model* model);
extern RwRGBA gFldShadowClearColor; // 007ce138
static s32 sFldShadowIntcHandler = -1; // 007cc148
static s32 sFldShadowIntcEnableResult; // 007ce13c

typedef struct FldShadowTriangle
{
    RwV3d normal;                 // 0x00
    u8 unk_0c[0x10];              // 0x0c
    const RwV3d* vertices[3];     // 0x1c
} FldShadowTriangle;

typedef struct FldShadowBoundsAccum
{
    RwV3d center;                 // 0x00
    f32 radius;                   // 0x0c
    s32 count;                    // 0x10
    void* largestAtomic;          // 0x14
} FldShadowBoundsAccum;

typedef struct FldShadowProjectionWork
{
    u8 vertexBuffer[0x5460];      // 0x0000
    s32 vertexCount;              // 0x5460
    s32 triangleCount;            // 0x5464
    u8 unk_5468[0x08];            // 0x5468
    RwV3d projectionNormal;       // 0x5470
    u32 unk_547c;                  // 0x547c
    RwMatrix projectionMatrix;    // 0x5480
    u8 alpha;                     // 0x54c0
    u8 unk_54c1[0x03];            // 0x54c1
    s32 depthAlpha;               // 0x54c4
    s32 flushedTriangles;         // 0x54c8
} FldShadowProjectionWork;

typedef struct FldShadowAtomicContext
{
    void* geometry;               // 0x00
    FldShadowProjectionWork* work; // 0x04
    void* atomic;                 // 0x08
} FldShadowAtomicContext;



/* W377: stacking opt_loop_invariants on and opt_propagation off improves func_0019a420 (nd1122 -> nd1083; object 1748/1808). */



typedef struct
{
    RwRGBA col1;
    RwRGBA col2;
    RwRGBA col3;
    RwRGBA col4;
} ShadowColors;

// 00678960
static ShadowColors gShadowColors =
{
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 255},
    {0, 0, 0, 255}
};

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

#define FLDSHADOW_RING_COLOR ((const RwRGBA*)0x007cc140)
#define FLDSHADOW_RING_ANGLE_STEP 0.19634955f


/* Removing this worsens FldShadow_ProjectOntoWorld (nd1126 -> nd1129) - measured W161. */

/* measured: opt_loop_invariants on hoists the loop's constants (1.0f, 4, 1) as retail does: K_FldShadow_CreateRenderTexTask edit instructions 83 -> 70. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0019beb0
KwlnTask* K_FldShadow_CreateRenderTexTask(KwlnTask* parent, u16 resTypeId, u16 shadowParam)
{
    // shadowParam is u16: retail stores it with a bare `sh` and its callers (MT_Scene_CreateResModelChar and MT_Scene_CreateResModelNpc, which take u16 too) pass it
    // unmasked, where a u8 parameter re-masks it with andi 0xFF.
    // Retail keeps the member addresses it reuses in registers (&shadow->mode, &texture, &raster, &camera, &radius, and &camera->parent after the
    // first parent read): written as pointer locals at those places, the camera setup as one shared failure exit (a forward goto: the destroy
    // call is reached from the three tests) and `case 4: case 3:` for retail's compare order.
    static const RwV3d cameraOffset = {0.0f, 150.0f, -150.0f};
    FldShadowRenderTex* shadow;
    s32 markerIndex;
    RwRaster* raster;
    Resrc* source;
    ResrcVecParam* marker;
    KwlnTask* task;
    RwCamera* camera;
    RwRaster* zBuffer;
    RwV3d offset;
    RwTexture** texture;
    RwRaster** rasterSlot;
    RwCamera** cameraSlot;
    void** cameraParent;
    f32** radiusSlot;
    u16* mode;

    markerIndex = 0;
    shadow = (FldShadowRenderTex*)RwCalloc(1, sizeof(FldShadowRenderTex), rwMEMHINTDUR_GLOBAL);
    if (shadow == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent, "renderTex for shadow", 4171, K_SPipe_UpdateRenderTexForShadowTask, K_SPipe_DestroyRenderTexForShadowTask, shadow);
    shadow->resTypeId = resTypeId;
    mode = &shadow->mode;
    *mode = shadowParam;

    marker = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_19);
    while (marker != NULL)
    {
        if (markerIndex == 0)
        {
            shadow->sourcePosition = marker->vec100;
        }
        if (markerIndex == 1)
        {
            if (fabsf(shadow->sourcePosition.x - marker->vec100.x) > fabsf(shadow->sourcePosition.z - marker->vec100.z))
            {
                shadow->projectionAxis.x = 1.0f;
                shadow->projectionAxis.y = 0.0f;
                shadow->projectionAxis.z = 0.0f;
            }
            else
            {
                shadow->projectionAxis.x = 0.0f;
                shadow->projectionAxis.y = 0.0f;
                shadow->projectionAxis.z = 1.0f;
            }
            *mode = 4;
        }
        markerIndex++;
        marker = (ResrcVecParam*)marker->base.next;
    }

    switch (*mode)
    {
    case 1:
        texture = &shadow->texture;
        if ((*texture = RwTextureCreate(NULL)) == NULL)
        {
            K_Assert("k_shadow.c", 1517);
        }
        shadow->texture->filterAddressing = (shadow->texture->filterAddressing & ~0xFF) | rwFILTERLINEAR;
        shadow->texture->filterAddressing = (shadow->texture->filterAddressing & ~0xFF00) | 0x3300; /* clamp in U and V */
        raster = RwRasterCreate(0x80, 0x80, 0x20, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888);
        if (raster != NULL)
        {
            FUN_004f1780(raster, 1);
        }
        rasterSlot = &shadow->raster;
        *rasterSlot = raster;
        func_004d0be0(*texture, raster);
        camera = func_004ca090();
        if (camera != NULL)
        {
            offset = cameraOffset;
            func_004d1840(camera, func_004caf10());
            cameraParent = &camera->object.object.parent;
            func_004cb930((RwFrame*)camera->object.object.parent);
            RwFrameTranslate((RwFrame*)*cameraParent, &offset, rwCOMBINEREPLACE);
            if (*cameraParent != NULL && (zBuffer = RwRasterCreate(0x80, 0x80, 0, rwRASTERTYPEZBUFFER)) != NULL)
            {
                camera->zBuffer = zBuffer;
                RwCameraSetProjectionType(camera, rwPARALLEL);
                goto cameraReady; /* shared exit: retail reaches the one FldShadow_DestroyCamera call from all three tests; the success path jumps over it. */
            }
        }
        FldShadow_DestroyCamera(camera);
        camera = NULL;
    cameraReady:
        cameraSlot = &shadow->camera;
        *cameraSlot = camera;
        RpWorldAddCamera(kwlnGetWorld(gCurrWorldIdx), *cameraSlot);
        (*cameraSlot)->frameBuffer = *rasterSlot;
        shadow->projectionWork = RwCalloc(1, 0x54d0, rwMEMHINTDUR_GLOBAL);
        break;
    case 4:
    case 3:
        radiusSlot = &shadow->radius;
        *radiusSlot = (f32*)RwCalloc(1, sizeof(RwV3d), rwMEMHINTDUR_GLOBAL);
        **radiusSlot = 30.0f;
        break;
    }

    if (RESRC_GET_TYPE(resTypeId) == RESRC_TYPE_MODELCHAR)
    {
        source = MT_Scene_GetRes(resTypeId);
        shadow->res = source;
        if (source == NULL)
        {
            K_Assert("k_shadow.c", 1546);
        }
        shadow->model = ((ResrcModelChar*)source)->mdl;
    }
    else if (RESRC_GET_TYPE(resTypeId) == RESRC_TYPE_MODELNPC)
    {
        source = MT_Scene_GetRes(resTypeId);
        shadow->res = source;
        if (source == NULL)
        {
            K_Assert("k_shadow.c", 1555);
        }
        shadow->model = ((ResrcModelNpc*)source)->mdl;
    }
    return task;
}
#pragma pop


typedef struct FldShadowRingWork
{
    f32 radius;       // 0x00
    RpAtomic* renderObject; // 0x04
    void* colorData;  // 0x08
} FldShadowRingWork;

// FUN_0019c2f0
void K_FldShadow_SetRenderTexPaused(KwlnTask* renderTexTask, u32 value)
{
    FldShadowRenderTex* shadow;

    shadow = (FldShadowRenderTex*)renderTexTask->workData;
    shadow->paused = value;
}

// FUN_0019c300
u16 K_FldShadow_GetRenderTexMode(KwlnTask* renderTexTask)
{
    return ((FldShadowRenderTex*)renderTexTask->workData)->mode;
}

// FUN_0019c310
void K_FldShadow_SetRenderTexMode(KwlnTask* renderTexTask, u16 mode)
{
    ((FldShadowRenderTex*)renderTexTask->workData)->mode = mode;
}

/* Stores the radius in the ring work and rewrites the 34 vertices of the ring atomic (centre at y 5, 32 points on the
 * circle, closing point). */
// FUN_0019c320
void K_FldShadow_SetRingRadius(KwlnTask* renderTexTask, f32 radius)
{
    FldShadowRenderTex* shadow;
    RpGeometry* geometry;
    RpMorphTarget* morphTarget;
    RwV3d* vertices;
    RwV3d* vertex;
    f32 ringAngle;
    s32 i;

    shadow = (FldShadowRenderTex*)renderTexTask->workData;
    if (shadow->ring == NULL)
    {
        return;
    }

    shadow->ring->radius = radius;
    if (shadow->ring->renderObject == NULL)
    {
        return;
    }

    geometry = shadow->ring->renderObject->geometry;
    RpGeometryLock(geometry, 0xfff);
    morphTarget = geometry->morphTarget;
    vertices = morphTarget->verts;
    vertices[0].x = 0.0f;
    vertices[0].y = 5.0f;
    vertices[0].z = 0.0f;
    ringAngle = 0.0f;
    for (i = 0; i < 0x20; i++)
    {
        vertex = vertices + i;
        vertex[1].x = shadow->ring->radius * cosf(ringAngle);
        vertex[1].y = 5.0f;
        vertex[1].z = shadow->ring->radius * sinf(ringAngle);
        ringAngle += FLDSHADOW_RING_ANGLE_STEP;
    }
    vertices[i + 1].x = shadow->ring->radius * cosf(0.0f);
    vertices[i + 1].y = 5.0f;
    vertices[i + 1].z = shadow->ring->radius * sinf(0.0f);

    RpGeometryUnlock(geometry);
}

// FUN_0019c490
f32 K_FldShadow_GetRingRadius(KwlnTask* renderTexTask)
{
    FldShadowRenderTex* shadow = (FldShadowRenderTex*)renderTexTask->workData;
    f32 radius = 0.0f;

    if (shadow->radius != NULL)
    {
        radius = *shadow->radius;
    }
    return radius;
}

// FUN_0019c4b0
void* K_FldShadow_UpdateShadowMapTask(KwlnTask* fldShadowMapTask)
{
    FldShadowMap* shadowMap;
    ResrcModelChar* character;
    ResrcModelNpc* npc;
    u32 directionalLightFlags;
    u32 secondaryLightFlags;
    u32 ambientLightFlags;
    FldShadowRenderTex* shadow;
    RwCamera* camera;
    f32 projectionDistance;
    RwV3d characterPosition;
    RwV3d npcPosition;
    RwFrame* frame;

    shadowMap = (FldShadowMap*)fldShadowMapTask->workData;
    character = (ResrcModelChar*)MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    npc = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);

    switch (shadowMap->state)
    {
        case FLDSHADOWMAP_STATE_INIT:
            shadowMap->state++;
            break;

        case FLDSHADOWMAP_STATE_DRAW:
            directionalLightFlags = RpLightGetFlags(kwlnGetDirectionalLight());
            RpLightSetFlags(kwlnGetDirectionalLight(), 0);
            secondaryLightFlags = RpLightGetFlags(kwlnGetSecondaryLight());
            RpLightSetFlags(kwlnGetSecondaryLight(), 0);
            ambientLightFlags = RpLightGetFlags(kwlnGetAmbientLight());
            RpLightSetFlags(kwlnGetAmbientLight(), 0);

            while (character != NULL)
            {
                if ((character->base.flags & FLDSHADOW_RESOURCE_FLAGS_DRAW) != 0)
                {
                    shadow = (FldShadowRenderTex*)character->renderTexShadowTask->workData;
                    if (shadow->mode == 1)
                    {
                        camera = shadow->camera;
                        projectionDistance = shadow->projectionDistance;
                        if (shadow->state > 0)
                        {
                            characterPosition = mdlGetMatrix(character->mdl)->pos;
                            if ((character->base.flags & FLDSHADOW_RESOURCE_FLAGS_MATRIX) != 0)
                            {
                                RwMatrixTolerance tolerance;

                                frame = (RwFrame*)rwObjectGetParent(camera);
                                frame->modelling.right = character->customDirMat.right;
                                frame->modelling.up = character->customDirMat.up;
                                frame->modelling.at = character->customDirMat.at;
                                RwEngineGetMatrixTolerances(&tolerance);
                                RwMatrixOptimize(&frame->modelling, &tolerance);
                                RwMatrixUpdate(&frame->modelling);
                            }
                            else
                            {
                                RwMatrixTolerance tolerance;
                                RwMatrix* matrix;

                                matrix = K_Scene_GetCharDirLightMat();
                                frame = (RwFrame*)rwObjectGetParent(camera);
                                frame->modelling.right = matrix->right;
                                frame->modelling.up = matrix->up;
                                frame->modelling.at = matrix->at;
                                RwEngineGetMatrixTolerances(&tolerance);
                                RwMatrixOptimize(&frame->modelling, &tolerance);
                                RwMatrixUpdate(&frame->modelling);
                            }
                            {
                                RwV2d viewWindow;
                                RwV3d translation;
                                RwMatrix* ltm;
                                f32 scale;

                                scale = 1.1f * projectionDistance;
                                RwCameraSetFarClipPlane(camera, 10.0f * scale);
                                RwCameraSetNearClipPlane(camera, 0.001f * scale);
                                if (K_Scene_IsDarkHourField() == 1)
                                {
                                    viewWindow.x = 2.0f * (1.1f * projectionDistance);
                                    viewWindow.y = 2.0f * (1.1f * projectionDistance);
                                }
                                else
                                {
                                    viewWindow.x = 1.4f * (1.1f * projectionDistance);
                                    viewWindow.y = 1.4f * (1.1f * projectionDistance);
                                }
                                RwCameraSetViewWindow(camera, &viewWindow);
                                characterPosition.y += projectionDistance / 2.0f;
                                frame = (RwFrame*)rwObjectGetParent(camera);
                                translation.x = -frame->modelling.pos.x;
                                translation.y = -frame->modelling.pos.y;
                                translation.z = -frame->modelling.pos.z;
                                translation.x += characterPosition.x;
                                translation.y += characterPosition.y;
                                translation.z += characterPosition.z;
                                translation.x += frame->modelling.at.x * (-0.5f * camera->farPlane);
                                translation.y += frame->modelling.at.y * (-0.5f * camera->farPlane);
                                translation.z += frame->modelling.at.z * (-0.5f * camera->farPlane);
                                RwFrameTranslate(frame, &translation, rwCOMBINEPOSTCONCAT);
                                ltm = RwFrameGetLTM(frame);
                                func_004c2fb0(ltm, ltm);
                            }
                            RwCameraClear(camera, &gFldShadowClearColor, rwCAMERACLEAR1 | rwCAMERACLEARZ);
                            if (RwCameraBeginUpdate(camera) != NULL)
                            {
                                RwRGBA originalColor = *mdlGetColor(character->mdl);
                                RwRGBA tint = {0, 0, 0, 255};

                                mdlSetColor(character->mdl, &tint);
                                {
                                    s32 i;

                                    for (i = 0; i < 5; i++)
                                    {
                                        MdlAttachedWpn* wpn = &character->mdl->attachedWpns[i];
                                        wpn->flags &= ~1;
                                    }
                                }
                                gFldShadowRenderActive = true;
                                /* Retail compares the model id with 7 twice. */
                                if (character->mdl->type == MODEL_TYPE_BTLCHAR &&
                                    (character->mdl->id == 2 || character->mdl->id == 4 || character->mdl->id == 5 ||
                                     character->mdl->id == 7 || character->mdl->id == 7 || character->mdl->id == 8))
                                {
                                    gFldShadowCharRenderGuard = false;
                                }
                                character->mdl->flags |= FLDSHADOW_MODEL_FLAGS_SHADOWPASS;
                                mdlDraw(character->mdl);
                                character->mdl->flags &= ~FLDSHADOW_MODEL_FLAGS_SHADOWPASS;
                                gFldShadowCharRenderGuard = true;
                                gFldShadowRenderActive = false;
                                {
                                    s32 i;

                                    for (i = 0; i < 5; i++)
                                    {
                                        MdlAttachedWpn* wpn = &character->mdl->attachedWpns[i];
                                        wpn->flags |= 1;
                                    }
                                }
                                mdlSetColor(character->mdl, &originalColor);
                                RwRenderStateSet(rwRENDERSTATEFOGENABLE, false);
                                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, false);
                                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, false);
                                RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
                                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                                K_FldShadow_Draw(0.0f, 0.0f, 128.0f, 48.0f, &gShadowColors.col1, &gShadowColors.col2,
                                                 RwIm2DGetNearScreenZ(), 1.0f / camera->nearPlane);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x3c803);
                                K_FldShadow_Draw(0.0f, 48.0f, 128.0f, 76.0f, &gShadowColors.col2, &gShadowColors.col3,
                                                 RwIm2DGetNearScreenZ(), 1.0f / camera->nearPlane);
                                K_FldShadow_Draw(0.0f, 76.0f, 128.0f, 128.0f, &gShadowColors.col3, &gShadowColors.col4,
                                                 RwIm2DGetNearScreenZ(), 1.0f / camera->nearPlane);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                                RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
                                if (gFogEnabled == true)
                                {
                                    RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
                                }
                                RwCameraEndUpdate(camera);
                            }
                            else
                            {
                                K_Assert("k_shadow.c", 1903);
                            }
                        }
                    }
                }
                character = (ResrcModelChar*)character->base.next;
            }

            while (npc != NULL)
            {
                if ((npc->base.flags & FLDSHADOW_RESOURCE_FLAGS_DRAW) != 0)
                {
                    shadow = (FldShadowRenderTex*)npc->renderTexShadowTask->workData;
                    if (shadow->mode == 1)
                    {
                        camera = shadow->camera;
                        projectionDistance = shadow->projectionDistance;
                        if (shadow->state > 0)
                        {
                            npcPosition = mdlGetMatrix(npc->mdl)->pos;
                            if ((npc->base.flags & FLDSHADOW_RESOURCE_FLAGS_MATRIX) != 0)
                            {
                                RwMatrixTolerance tolerance;

                                frame = (RwFrame*)rwObjectGetParent(camera);
                                frame->modelling.right = npc->customDirMat.right;
                                frame->modelling.up = npc->customDirMat.up;
                                frame->modelling.at = npc->customDirMat.at;
                                RwEngineGetMatrixTolerances(&tolerance);
                                RwMatrixOptimize(&frame->modelling, &tolerance);
                                RwMatrixUpdate(&frame->modelling);
                            }
                            else
                            {
                                RwMatrixTolerance tolerance;
                                RwMatrix* matrix;

                                matrix = K_Scene_GetNpcDirLightMat();
                                frame = (RwFrame*)rwObjectGetParent(camera);
                                frame->modelling.right = matrix->right;
                                frame->modelling.up = matrix->up;
                                frame->modelling.at = matrix->at;
                                RwEngineGetMatrixTolerances(&tolerance);
                                RwMatrixOptimize(&frame->modelling, &tolerance);
                                RwMatrixUpdate(&frame->modelling);
                            }
                            {
                                RwV2d viewWindow;
                                RwV3d translation;
                                RwMatrix* ltm;
                                f32 scale;

                                scale = 1.1f * projectionDistance;
                                RwCameraSetFarClipPlane(camera, 10.0f * scale);
                                RwCameraSetNearClipPlane(camera, 0.001f * scale);
                                if (K_Scene_IsDarkHourField() == 1)
                                {
                                    viewWindow.x = 2.0f * (1.1f * projectionDistance);
                                    viewWindow.y = 2.0f * (1.1f * projectionDistance);
                                }
                                else
                                {
                                    viewWindow.x = 1.4f * (1.1f * projectionDistance);
                                    viewWindow.y = 1.4f * (1.1f * projectionDistance);
                                }
                                RwCameraSetViewWindow(camera, &viewWindow);
                                npcPosition.y += projectionDistance / 2.0f;
                                frame = (RwFrame*)rwObjectGetParent(camera);
                                translation.x = -frame->modelling.pos.x;
                                translation.y = -frame->modelling.pos.y;
                                translation.z = -frame->modelling.pos.z;
                                translation.x += npcPosition.x;
                                translation.y += npcPosition.y;
                                translation.z += npcPosition.z;
                                translation.x += frame->modelling.at.x * (-0.5f * camera->farPlane);
                                translation.y += frame->modelling.at.y * (-0.5f * camera->farPlane);
                                translation.z += frame->modelling.at.z * (-0.5f * camera->farPlane);
                                RwFrameTranslate(frame, &translation, rwCOMBINEPOSTCONCAT);
                                ltm = RwFrameGetLTM(frame);
                                func_004c2fb0(ltm, ltm);
                            }
                            RwCameraClear(camera, &gFldShadowClearColor, rwCAMERACLEAR1 | rwCAMERACLEARZ);
                            if (RwCameraBeginUpdate(camera) != NULL)
                            {
                                {
                                    s32 i;

                                    for (i = 0; i < 5; i++)
                                    {
                                        MdlAttachedWpn* wpn = &npc->mdl->attachedWpns[i];
                                        wpn->flags &= ~1;
                                    }
                                }
                                gFldShadowRenderActive = true;
                                npc->mdl->flags |= FLDSHADOW_MODEL_FLAGS_SHADOWPASS;
                                mdlDraw(npc->mdl);
                                npc->mdl->flags &= ~FLDSHADOW_MODEL_FLAGS_SHADOWPASS;
                                gFldShadowRenderActive = false;
                                {
                                    s32 i;

                                    for (i = 0; i < 5; i++)
                                    {
                                        MdlAttachedWpn* wpn = &npc->mdl->attachedWpns[i];
                                        wpn->flags |= 1;
                                    }
                                }
                                RwRenderStateSet(rwRENDERSTATEFOGENABLE, false);
                                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, false);
                                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, false);
                                RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
                                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                                K_FldShadow_Draw(0.0f, 0.0f, 128.0f, 48.0f, &gShadowColors.col1, &gShadowColors.col2,
                                                 RwIm2DGetNearScreenZ(), 1.0f / camera->nearPlane);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x3c803);
                                K_FldShadow_Draw(0.0f, 48.0f, 128.0f, 128.0f, &gShadowColors.col2, &gShadowColors.col3,
                                                 RwIm2DGetNearScreenZ(), 1.0f / camera->nearPlane);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                                RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
                                if (gFogEnabled == true)
                                {
                                    RwRenderStateSet(rwRENDERSTATEFOGENABLE, true);
                                }
                                RwCameraEndUpdate(camera);
                            }
                            else
                            {
                                K_Assert("k_shadow.c", 2032);
                            }
                        }
                    }
                }
                npc = (ResrcModelNpc*)npc->base.next;
            }

            RpLightSetFlags(kwlnGetDirectionalLight(), directionalLightFlags);
            RpLightSetFlags(kwlnGetSecondaryLight(), secondaryLightFlags);
            RpLightSetFlags(kwlnGetAmbientLight(), ambientLightFlags);
            break;

        case FLDSHADOWMAP_STATE_STOP:
            return KWLNTASK_STOP;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_0019d270
void K_FldShadow_DestroyShadowMapTask(KwlnTask* fldShadowMapTask)
{
    RwFree(fldShadowMapTask->workData);
}

// FUN_0019d2a0
KwlnTask* K_FldShadow_CreateShadowMapTask(KwlnTask* fldSceneDrawTask)
{
    FldShadowMap* fldShadowMap;

    fldShadowMap = (FldShadowMap*)RwCalloc(1, sizeof(FldShadowMap), rwMEMHINTDUR_GLOBAL);
    if (fldShadowMap == NULL)
    {
        return NULL;
    }

    return kwlnTaskCreate(fldSceneDrawTask, "shadow map camera", 2068, K_FldShadow_UpdateShadowMapTask, K_FldShadow_DestroyShadowMapTask, fldShadowMap);
}

/* Interrupt handler body: reads INTC_STAT (0x12001000), returns -1 when bit 13 is clear and 0 when set, executing
 * sync + ei in both cases. */
// FUN_0019D320
s32 FldShadow_PollIntcBit13(void)
{
    u64* intcStat = (u64*)0x12001000;

    if (((*intcStat >> 13) & 1) == 0)
    {
        __asm__ volatile(
            ".set noreorder\n"
            "sync\n"
            "ei\n"
            ".set reorder"
            :
            :
            : "memory"
        );
        return -1;
    }

    __asm__ volatile(
        ".set noreorder\n"
        "sync\n"
        "ei\n"
        ".set reorder"
        :
        :
        : "memory"
    );
    return 0;
}

// FUN_0019d360
s32 FldShadow_InstallIntcHandler(void)
{
    s32 handle;

    handle = AddIntcHandler(2, (s32 (*)(s32))FldShadow_PollIntcBit13, 0);
    sFldShadowIntcHandler = handle;
    if (handle == -1)
    {
        return 0;
    }

    handle = EnableIntc(2);
    sFldShadowIntcEnableResult = handle;
    if (handle == -1)
    {
        RemoveIntcHandler(2, sFldShadowIntcHandler);
        sFldShadowIntcHandler = -1;
        return 0;
    }

    return 1;
}