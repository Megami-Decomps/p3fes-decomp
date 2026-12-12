#include "temporary.h"
#include "itfMesIds.h"
#include "Graphics/primitive.h"
#include "Kernel/Kwln/kwln.h"
#include "sce/eestruct.h"
#include "libm.h"
#include "rw/rtanim.h"
extern void FUN_004c6be0(RwV3d* out, const RwV3d* in, const RwMatrix* matrix);

#define PRIM_RENDERSTATE_COUNT 6

// 8 bytes
typedef struct 
{
    RwRenderState renderState; // 0x00
    u32 val;         // 0x04
} PrimRenderState;

// 0069ce60
static const PrimRenderState sRenderStates[PRIM_RENDERSTATE_COUNT] =
{
    {rwRENDERSTATEFOGENABLE, false},
    {rwRENDERSTATEVERTEXALPHAENABLE, true}, 
    {rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD},
    {rwRENDERSTATECULLMODE, rwCULLMODECULLNONE},
    {rwRENDERSTATEZTESTENABLE, true},
    {rwRENDERSTATEZWRITEENABLE, false}
};

// 0069ce90
static const RwV3d sAxisDirs[3] =
{
    {1.0f, 0.0f, 0.0f}, // X
    {0.0f, 1.0f, 0.0f}, // Y
    {0.0f, 0.0f, 1.0f}  // Z
};

// 0069ceb8
static const RwRGBA sAxisColors[3] =
{
    {255, 0, 0, 255}, // X (red)
    {0, 0, 255, 255}, // Y (blue)
    {0, 255, 0, 255}  // Z (green)
};

static const RwV3d sSphereRotAxis = {1.0f, 0.0f, 0.0f}; // 0069cec8




/* ---- Recovered range 0x35A290-0x35AD50 (Ghidra reference, pending match) ---- */
typedef struct
{
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} PrimQuaternion;

typedef struct
{
    u8 pad0[4];
    f32 time;      // 0x04. Keyframe time, used by PrimInterpByTime
    PrimQuaternion quat; // 0x08
    f32 values[6]; // 0x18. Translation in [0..2]
    f32 value30;   // 0x30. Uniform scale
} PrimInterpData;

/* 0x34-byte serialized animation entry: the payload pointer is stored as an
 * offset from the entry array when a table is written out. */
typedef struct
{
    u8* data;          // 0x00. Absolute payload pointer in memory
    u8 payload[0x30];  // 0x04
} PrimAnimEntry;

typedef struct
{
    u8 pad0[4];
    s32 count;              // 0x04. Number of entries
    u8 pad8[8];
    PrimAnimEntry* entries; // 0x10
} PrimAnimData;

/* Render instance fields touched by PrimInterpToMatrix. */
typedef struct
{
    u8 pad0[0x0c];
    u32 flags;   // 0x0c
    u8 pad10[0x20];
    f32 x;       // 0x30
    f32 y;       // 0x34
    f32 z;       // 0x38
} PrimRenderInstance;

typedef void (*PrimFuncB)(PrimInterpData*, const PrimInterpData*,
                          PrimInterpData*, f32);
typedef void (*PrimFuncA)(PrimRenderInstance*, const PrimInterpData*);
typedef u32 (*PrimFuncC)(PrimAnimData*, void*);
typedef void* (*PrimFuncD)(void*, PrimAnimData*);
typedef void (*PrimFuncE)(void*, void*);
typedef void (*PrimFuncStub)(void);
typedef struct
{
    u32 hash;
    u32 size0;
    u32 size1;
    PrimFuncA funcA;
    PrimFuncB funcB;
    PrimFuncB funcB2;
    PrimFuncStub funcC;
    PrimFuncE funcD;
    PrimFuncD funcE;
    PrimFuncC funcF;
    PrimFuncStub funcG;
    u32 zero;
} PrimDesc;
#ifndef CONCAT11
#define CONCAT11(hi, lo) ((u16)((((u16)(u8)(hi)) << 8) | (u8)(lo)))
#endif
#ifndef CONCAT12
#define CONCAT12(hi, lo) ((u32)((((u32)(u8)(hi)) << 16) | (u16)(lo)))
#endif
extern void LAB_0035aa10(void);
s32 PrimGetSerializedEntriesSize(void* animation);
extern void* FUN_004c33d0(void* matrix, const void* scale, int combineOp);
extern void FUN_004c2f30(int dst, u8* left, float* right);
extern long FUN_004c1750(void* stream, void* buf, int size);
extern long FUN_004c17f0(void* stream, void* buf, int size);
/* These two entry points take the stream handle in one register at every
 * call site in this unit, so they are declared unprototyped. */
extern long FUN_004c18b0();
extern long func_004c1910();
extern long FUN_004b6680(void* desc);
void PrimInterpToMatrix(PrimRenderInstance* instance, const PrimInterpData* frame);
void PrimInterpSlerp(PrimInterpData* out, const PrimInterpData* first,
                     PrimInterpData* second, f32 weight);
void PrimInterpByTime(PrimInterpData* out, const PrimInterpData* first,
                      PrimInterpData* second, f32 time);
u32 PrimSerializeEntries(PrimAnimData* anim, void* stream);
void* PrimDeserializeEntries(void* stream, PrimAnimData* anim);
void PrimInterpDelta(void* destination, void* source);
typedef struct
{
    f32 m00;
    f32 m01;
    f32 m02;
    u32 mode;
    f32 m10;
    f32 m11;
    f32 m12;
    u32 pad1;
    f32 m20;
    f32 m21;
    f32 m22;
    u32 unused;
    u32 pad2;
    u32 pad3;
    u32 pad4;
} PrimMatrixData;


/* 3D primitive (never ran in the profiled routes; probably a debug aid): projects a world point into the main camera
 * and draws a screen-aligned square of `size` pixels around it at the depth of the point (skipped outside the near /
 * far planes); optionally sets and restores the six render states. */
// FUN_00358a30
void primQuad3D(const RwV3d* pos, const RwRGBA* col, f32 size, u32 saveAndRestoreRenderState)
{
    u32 i;
    u32 j;
    const PrimRenderState* currRenderState;
    u32* currSavedRenderState;
    RwV3d cameraPos;
    RwIm2DVertex vertices[4];
    u32 savedRenderStates[PRIM_RENDERSTATE_COUNT];
    f32 zBufferFar;
    f32 zBufferNear;
    f32 nearPlane;
    f32 farPlane;
    f32 screenZ;
    f32 recipZ;
    f32 screenX;
    f32 screenY;

    RwV3dTransformPoint(&cameraPos, pos, &kwlnGetMainCamera()->viewMatrix);
    zBufferFar = RwIm2DGetFarScreenZ();
    zBufferNear = RwIm2DGetNearScreenZ();
    farPlane = kwlnGetMainCamera()->farPlane;
    nearPlane = kwlnGetMainCamera()->nearPlane;

    if (cameraPos.z > nearPlane && cameraPos.z < farPlane)
    {

        size *= 0.5f;
        screenZ = zBufferFar + (nearPlane / cameraPos.z) *
                                      ((cameraPos.z - farPlane) * ((zBufferNear - zBufferFar) / (nearPlane - farPlane)));
        if (screenZ < 0.0f)
        {
            screenZ = 0.0f;
        }

        recipZ = 1.0f / screenZ;
        screenX = 640.0f * (cameraPos.x / cameraPos.z);
        screenY = 448.0f * (cameraPos.y / cameraPos.z);

        if (saveAndRestoreRenderState)
        {
            for (i = 0; i < PRIM_RENDERSTATE_COUNT; i++)
            {
                currRenderState = &sRenderStates[i];
                currSavedRenderState = &savedRenderStates[i];
                RwRenderStateGet(currRenderState->renderState, currSavedRenderState);
                RwRenderStateSet(currRenderState->renderState, currRenderState->val);
            }

            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA_1(0, 2, 0, 1, 0));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST_1(1, 0, 128, 1, 0, 0, 1, 3));
        }

        vertices[0].u.els.scrVertex.x = screenX - size;
        vertices[0].u.els.scrVertex.y = screenY - size;
        vertices[0].u.els.scrVertex.z = screenZ;
        vertices[0].u.els.recipZ = recipZ;
        vertices[0].u.els.color.r = (f32)col->r;
        vertices[0].u.els.color.g = (f32)col->g;
        vertices[0].u.els.color.b = (f32)col->b;
        vertices[0].u.els.color.a = (f32)col->a;

        vertices[1].u.els.scrVertex.x = screenX - size;
        vertices[1].u.els.scrVertex.y = screenY + size;
        vertices[1].u.els.scrVertex.z = screenZ;
        vertices[1].u.els.recipZ = recipZ;
        vertices[1].u.els.color.r = (f32)col->r;
        vertices[1].u.els.color.g = (f32)col->g;
        vertices[1].u.els.color.b = (f32)col->b;
        vertices[1].u.els.color.a = (f32)col->a;

        vertices[2].u.els.scrVertex.x = screenX + size;
        vertices[2].u.els.scrVertex.y = screenY - size;
        vertices[2].u.els.scrVertex.z = screenZ;
        vertices[2].u.els.recipZ = recipZ;
        vertices[2].u.els.color.r = (f32)col->r;
        vertices[2].u.els.color.g = (f32)col->g;
        vertices[2].u.els.color.b = (f32)col->b;
        vertices[2].u.els.color.a = (f32)col->a;

        vertices[3].u.els.scrVertex.x = screenX + size;
        vertices[3].u.els.scrVertex.y = screenY + size;
        vertices[3].u.els.scrVertex.z = screenZ;
        vertices[3].u.els.recipZ = recipZ;
        vertices[3].u.els.color.r = (f32)col->r;
        vertices[3].u.els.color.g = (f32)col->g;
        vertices[3].u.els.color.b = (f32)col->b;
        vertices[3].u.els.color.a = (f32)col->a;

        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

        if (saveAndRestoreRenderState)
        {
            for (j = 0; j < PRIM_RENDERSTATE_COUNT; j++)
            {
                RwRenderStateSet(sRenderStates[j].renderState, savedRenderStates[j]);
            }
        }
    }
}

/* 3D primitive (never ran in the profiled routes; probably a debug aid): draws one 3D line between two points in one
 * colour with the Im3D pipeline (identity transform); optionally sets and restores the render states. */
// FUN_00359110
void primLine3D(const RwV3d* startPos, const RwV3d* endPos, const RwRGBA* color, u32 saveAndRestoreRenderState)
{
    u32 i;
    const PrimRenderState* currRenderState;
    u32* currSavedRenderState;
    RwIm3DVertex vertices[2];
    RwMatrix identity;
    u32 savedRenderStates[PRIM_RENDERSTATE_COUNT];
    u32 j;

    if (saveAndRestoreRenderState)
    {
        for (i = 0; i < PRIM_RENDERSTATE_COUNT; i++)
        {
            currRenderState = &sRenderStates[i];
            currSavedRenderState = &savedRenderStates[i];
            RwRenderStateGet(currRenderState->renderState, currSavedRenderState);
            RwRenderStateSet(currRenderState->renderState, currRenderState->val);
        }

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA_1(0, 2, 0, 1, 0));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST_1(1, 0, 128, 1, 0, 0, 1, 3));
    }

    RwMatrixSetIdentity(&identity);

    RwIm3DVertexSetPos(&vertices[0], startPos->x, startPos->y, startPos->z);
    RwIm3DVertexSetPos(&vertices[1], endPos->x, endPos->y, endPos->z);
    RwIm3DVertexSetRGBA(&vertices[0], color->r, color->g, color->b, color->a);
    RwIm3DVertexSetRGBA(&vertices[1], color->r, color->g, color->b, color->a);

    RwIm3DTransform(vertices, 2, &identity, rwIM3D_ALLOPAQUE);
    RwIm3DRenderLine(0, 1);

    if (saveAndRestoreRenderState)
    {
        for (j = 0; j < PRIM_RENDERSTATE_COUNT; j++)
        {
            RwRenderStateSet(sRenderStates[j].renderState, savedRenderStates[j]);
        }
    }
}

/* 3D primitive (never ran in the profiled routes; probably a debug aid): draws the three axes of a matrix as lines of
 * `length` from its position: X red, Y blue, Z green (sAxisColors); optionally sets and restores the render states. */
// FUN_00359380
void primAxisLine3D(const RwMatrix* mat, f32 length, u32 saveAndRestoreRenderState)
{
    u32 i;
    const PrimRenderState* currRenderState;
    u32 savedRenderStates[PRIM_RENDERSTATE_COUNT];
    u32 j;
    const RwV3d* currAxisDir;
    RwV3d finalAxisPoint;
    RwV3d axisPoint;

    if (saveAndRestoreRenderState)
    {
        for (i = 0; i < PRIM_RENDERSTATE_COUNT; i++)
        {
            currRenderState = &sRenderStates[i];
            RwRenderStateGet(currRenderState->renderState, &savedRenderStates[i]);
            RwRenderStateSet(currRenderState->renderState, currRenderState->val);
        }

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA_1(0, 2, 0, 1, 0));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST_1(1, 0, 128, 1, 0, 0, 1, 3));
    }

    for (j = 0; j < 3; j++)
    {
        currAxisDir = &sAxisDirs[j];

        axisPoint.x = length * currAxisDir->x;
        axisPoint.y = length * currAxisDir->y;
        axisPoint.z = length * currAxisDir->z;

        RwV3dTransformPoint(&finalAxisPoint, &axisPoint, mat);

        primLine3D(&mat->pos, &finalAxisPoint, &sAxisColors[j], false);
    }

    if (saveAndRestoreRenderState)
    {
        for (j = 0; j < PRIM_RENDERSTATE_COUNT; j++)
        {
            RwRenderStateSet(sRenderStates[j].renderState, savedRenderStates[j]);
        }
    }
}

/* 3D primitive (never ran in the profiled routes; probably a debug aid): draws a 3D circle of `radius` around
 * `center` in the plane of `sourceMatrix` (identity when NULL): 20 points in 18 degree steps projected to screen
 * space and drawn as a closed Im2D polyline in one colour; skipped when its bounding sphere is outside the camera
 * frustum. */
// FUN_00359560
void primCircleLine3D(const RwV3d* center, f32 radius, const RwRGBA* colors, const RwMatrix* sourceMatrix, u32 preserveState)
{
    RwV3d localPoint;
    RwV3d worldPoint;
    RwV3d cameraPoint;
    RwIm2DVertex vertices[21];
    u32 savedStates[PRIM_RENDERSTATE_COUNT];
    RwMatrix matrix;
    RwSphere sphere;
    f32 angle;
    f32 farDepth;
    f32 nearPlane;
    f32 farPlane;
    f32 depthScale;
    u32 stateIndex;
    u32 restoreIndex;
    RwIm2DVertex* vertex;

    sphere.radius = radius;
    sphere.center.x = center->x;
    sphere.center.y = center->y;
    sphere.center.z = center->z;
    if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), &sphere) != 0)
    {
        const RwMatrix* view;
        farDepth = RwIm2DGetFarScreenZ();
        depthScale = RwIm2DGetNearScreenZ();
        farPlane = kwlnGetMainCamera()->farPlane;
        nearPlane = kwlnGetMainCamera()->nearPlane;
        view = &kwlnGetMainCamera()->viewMatrix;
        if (sourceMatrix != NULL)
        {
            matrix = *sourceMatrix;
        }
        else
        {
            RwMatrixSetIdentity(&matrix);
        }
        matrix.pos = *center;
        if (preserveState != 0)
        {
            for (stateIndex = 0; stateIndex < PRIM_RENDERSTATE_COUNT; stateIndex++)
            {
                const PrimRenderState* state = &sRenderStates[stateIndex];
                RwRenderStateGet(state->renderState, &savedStates[stateIndex]);
                RwRenderStateSet(state->renderState, state->val);
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA_1(0, 2, 0, 1, 0));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST_1(1, 0, 128, 1, 0, 0, 1, 3));
        }
        {
            u32 vertexIndex;
            vertex = vertices;
            angle = 0.0f;
            localPoint.y = 0.0f;
            vertexIndex = 0;
            depthScale = (depthScale - farDepth) / (nearPlane - farPlane);
            while (vertexIndex < 20)
            {
                f32 screenDepth;
                f32 ratio;
                f32 distance;
                f32 scaledDistance;
                localPoint.x = radius * cosf(angle);
                localPoint.z = radius * sinf(angle);
                FUN_004c6be0(&worldPoint, &localPoint, &matrix);
                FUN_004c6be0(&cameraPoint, &worldPoint, view);
                ratio = nearPlane / cameraPoint.z;
                distance = cameraPoint.z - farPlane;
                scaledDistance = distance * depthScale;
                screenDepth = farDepth + ratio * scaledDistance;
                cameraPoint.x = 640.0f * (cameraPoint.x / cameraPoint.z);
                cameraPoint.y = 448.0f * (cameraPoint.y / cameraPoint.z);
                vertex->u.els.scrVertex.x = cameraPoint.x;
                vertex->u.els.scrVertex.y = cameraPoint.y;
                vertex->u.els.scrVertex.z = screenDepth;
                vertex->u.els.recipZ = 1.0f / screenDepth;
                vertex->u.els.color.r = (f32)colors->r;
                vertex->u.els.color.g = (f32)colors->g;
                vertex->u.els.color.b = (f32)colors->b;
                vertex->u.els.color.a = (f32)colors->a;
                vertex++;
                angle += g18deg;
                vertexIndex++;
            }
            vertex->u.els.scrVertex.x = vertices[0].u.els.scrVertex.x;
            vertex->u.els.scrVertex.y = vertices[0].u.els.scrVertex.y;
            vertex->u.els.scrVertex.z = vertices[0].u.els.scrVertex.z;
            vertex->u.els.recipZ = vertices[0].u.els.recipZ;
            vertex->u.els.color.r = (f32)colors->r;
            vertex->u.els.color.g = (f32)colors->g;
            vertex->u.els.color.b = (f32)colors->b;
            vertex->u.els.color.a = (f32)colors->a;
            RwIm2DRenderPrimitive(rwPRIMTYPEPOLYLINE, vertices, 21);
        }
        if (preserveState != 0)
        {
            for (restoreIndex = 0; restoreIndex < PRIM_RENDERSTATE_COUNT; restoreIndex++)
            {
                const PrimRenderState* state = &sRenderStates[restoreIndex];
                RwRenderStateSet(state->renderState, savedStates[restoreIndex]);
            }
        }
    }
}

/* 3D primitive (never ran in the profiled routes; probably a debug aid): draws a wireframe sphere as two sets of nine
 * latitude rings (18 degree steps) built with primCircleLine3D, the second set rotated by 90 degrees; skipped when
 * the sphere is outside the frustum. */
// FUN_00359b40
void primSphereLine3D(const RwV3d* center, f32 radius, const RwRGBA* color, u32 preserveState)
{
    RwV3d ringCenter;
    RwV3d rotationAxis;
    RwMatrix matrix;
    u32 savedStates[PRIM_RENDERSTATE_COUNT];
    RwSphere sphere;
    f32 ringRadius;
    f32 crossRadius;
    f32 sliceValue;
    f32 ringValue;
    u32 arcIndex;
    u32 arcIndexB;
    u32 restoreIndex;
    u32 saveIndex;
    const PrimRenderState* stateEntry;

    rotationAxis = sSphereRotAxis;
    sphere.radius = radius;
    sphere.center.x = center->x;
    sphere.center.y = center->y;
    sphere.center.z = center->z;
    if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), &sphere) != rwSPHEREOUTSIDE)
    {
        if (preserveState != 0)
        {
            for (saveIndex = 0; saveIndex < PRIM_RENDERSTATE_COUNT; saveIndex++)
            {
                stateEntry = &sRenderStates[saveIndex];
                RwRenderStateGet(stateEntry->renderState, &savedStates[saveIndex]);
                RwRenderStateSet(stateEntry->renderState, stateEntry->val);
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA_1(0, 2, 0, 1, 0));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST_1(1, 0, 128, 1, 0, 0, 1, 3));
        }
        RwMatrixSetIdentity(&matrix);
        ringValue = 0.0f;
        for (arcIndex = 0; arcIndex < 9; arcIndex++)
        {
            ringValue += g18deg;
            sliceValue = radius * cosf(ringValue);
            ringRadius = radius * sinf(ringValue);
            ringCenter.x = center->x;
            ringCenter.y = center->y + sliceValue;
            ringCenter.z = center->z;
            primCircleLine3D(&ringCenter, ringRadius, color, &matrix, false);
        }
        RwMatrixRotate(&matrix, &rotationAxis, 90.0f, rwCOMBINEPOSTCONCAT);
        sliceValue = 0.0f;
        for (arcIndexB = 0; arcIndexB < 9; arcIndexB++)
        {
            sliceValue += g18deg;
            ringValue = radius * cosf(sliceValue);
            crossRadius = radius * sinf(sliceValue);
            ringCenter.x = center->x;
            ringCenter.y = center->y;
            ringCenter.z = center->z + ringValue;
            primCircleLine3D(&ringCenter, crossRadius, color, &matrix, false);
        }
        if (preserveState != 0)
        {
            for (restoreIndex = 0; restoreIndex < PRIM_RENDERSTATE_COUNT; restoreIndex++)
            {
                RwRenderStateSet(sRenderStates[restoreIndex].renderState, savedStates[restoreIndex]);
            }
        }
    }
}


/* Draw a wireframe cylinder using circular slices and paired line endpoints; the ring API takes
 * radius second. */
// FUN_00359e50
void primCylinderLine3D(const RwV3d* center, f32 radius, f32 height, const RwRGBA* color, u32 setStates)
{
    RwV3d circlePosition;
    RwV3d endpoints[2];
    u32 savedStates[PRIM_RENDERSTATE_COUNT];
    RwSphere sphere;
    f32 sideAngle;
    f32 verticalOffset;
    f32 oppositeAngle;
    f32 x;
    f32 z;
    f32 oppositeX;
    f32 edgeZ;
    f32 oppositeZ;
    f32 scratch;
    f32 angle;
    f32 halfHeight;
    u32 restoreIndex;
    u32 segmentIndex;
    u32 stateIndex;
    const PrimRenderState* stateEntry;

    if (radius > height)
    {
        scratch = radius;
    }
    else
    {
        scratch = height;
    }
    sphere.radius = scratch;
    sphere.center.x = center->x;
    sphere.center.y = center->y;
    sphere.center.z = center->z;
    if (RwCameraFrustumTestSphere(RwCameraGetCurrentCamera(), &sphere) != rwSPHEREOUTSIDE)
    {
        if (setStates != 0)
        {
            for (stateIndex = 0; stateIndex < PRIM_RENDERSTATE_COUNT; stateIndex++)
            {
                stateEntry = &sRenderStates[stateIndex];
                RwRenderStateGet(stateEntry->renderState, &savedStates[stateIndex]);
                RwRenderStateSet(stateEntry->renderState, stateEntry->val);
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)SCE_GS_SET_ALPHA_1(0, 2, 0, 1, 0));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)SCE_GS_SET_TEST_1(1, 0, 128, 1, 0, 0, 1, 3));
        }
        verticalOffset = height / 7.0f;
        circlePosition.x = center->x;
        halfHeight = 0.5f * height;
        circlePosition.y = center->y - halfHeight;
        circlePosition.z = center->z;
        segmentIndex = 0;
        for (; segmentIndex < 8; segmentIndex++)
        {
            primCircleLine3D(&circlePosition, radius, color, NULL, false);
            circlePosition.y += verticalOffset;
        }
        sideAngle = 0.0f;
        segmentIndex = 0;
        scratch = -height;
        verticalOffset = 0.5f * scratch;
        for (; segmentIndex < 10; segmentIndex++)
        {
            endpoints[0].x = radius * cosf(sideAngle);
            endpoints[0].y = verticalOffset;
            edgeZ = radius * sinf(sideAngle);
            endpoints[0].z = edgeZ;
            endpoints[1].x = endpoints[0].x;
            endpoints[1].y = halfHeight;
            endpoints[1].z = edgeZ;
            endpoints[0].x = endpoints[0].x + center->x;
            endpoints[0].y = endpoints[0].y + center->y;
            endpoints[0].z = endpoints[0].z + center->z;
            endpoints[1].x = endpoints[0].x;
            endpoints[1].y = halfHeight + center->y;
            endpoints[1].z = endpoints[0].z;
            primLine3D(&endpoints[0], &endpoints[1], color, false);
            sideAngle += 0.62831855f;
        }
        angle = 0.0f;
        segmentIndex = 0;
        for (; segmentIndex < 5; segmentIndex++)
        {
            x = radius * cosf(angle);
            endpoints[0].x = x;
            endpoints[0].y = verticalOffset;
            z = radius * sinf(angle);
            endpoints[0].z = z;
            oppositeAngle = 3.1415927f + angle;
            oppositeX = radius * cosf(oppositeAngle);
            endpoints[1].x = oppositeX;
            endpoints[1].y = verticalOffset;
            oppositeZ = radius * sinf(oppositeAngle);
            endpoints[1].z = oppositeZ;
            endpoints[0].x = endpoints[0].x + center->x;
            endpoints[0].y = endpoints[0].y + center->y;
            endpoints[0].z = endpoints[0].z + center->z;
            endpoints[1].x = endpoints[1].x + center->x;
            endpoints[1].y = endpoints[1].y + center->y;
            endpoints[1].z = endpoints[1].z + center->z;
            primLine3D(&endpoints[0], &endpoints[1], color, false);
            endpoints[0].y = endpoints[0].y + height;
            endpoints[1].y = endpoints[1].y + height;
            primLine3D(&endpoints[0], &endpoints[1], color, false);
            angle += 0.62831855f;
        }
        if (setStates != 0)
        {
            for (restoreIndex = 0; restoreIndex < PRIM_RENDERSTATE_COUNT; restoreIndex++)
            {
                RwRenderStateSet(sRenderStates[restoreIndex].renderState, savedStates[restoreIndex]);
            }
        }
    }
}

#pragma push
// measured: opt_propagation off keeps the three translation loads together, nd 6 -> 0.
#pragma opt_propagation off
/* Convert the quaternion of an interpolation frame into the rotation matrix of a primitive render instance. */
// FUN_0035A290
void PrimInterpToMatrix(PrimRenderInstance* instance, const PrimInterpData* frame)
{
    u8 buffer[64];
    PrimMatrixData matrix;
    f32 xx;
    f32 yy;
    f32 zz;
    f32 yz;
    f32 zx;
    f32 xy;
    f32 wx;
    f32 wy;
    f32 wz;
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    x = frame->quat.x;
    y = frame->quat.y;
    z = frame->quat.z;
    w = frame->quat.w;
    xx = x * x;
    yy = y * y;
    zz = z * z;
    yz = y * z;
    zx = z * x;
    xy = x * y;
    wx = w * x;
    wy = w * y;
    wz = w * z;

    {
        f32 diagonalSum = yy + zz;
        matrix.m00 = 1.0f - diagonalSum * 2.0f;
    }
    matrix.m01 = (xy + wz) * 2.0f;
    matrix.m02 = (zx - wy) * 2.0f;
    matrix.m10 = (xy - wz) * 2.0f;
    matrix.m11 = 1.0f - (xx + zz) * 2.0f;
    matrix.m12 = (yz + wx) * 2.0f;
    matrix.m20 = (zx + wy) * 2.0f;
    matrix.m21 = (yz - wx) * 2.0f;
    matrix.m22 = 1.0f - (xx + yy) * 2.0f;

    matrix.pad2 = 0;
    matrix.pad3 = 0;
    matrix.pad4 = 0;
    matrix.mode = 3;

    FUN_004c33d0(buffer, &frame->values[3], 0);
    FUN_004c2f30((int)instance, buffer, (f32*)&matrix);

    {
        f32 xPos = frame->values[0];
        f32 yPos = frame->values[1];
        f32 zPos = frame->values[2];

        instance->x = xPos;
        instance->y = yPos;
        instance->z = zPos;
    }
    instance->flags &= 0xfffdffff;
}
#pragma opt_propagation reset
#pragma pop

/* Spherical interpolation of two animation frames by `weight`: flips the second quaternion for the shorter arc,
 * blends the quaternions with sine weights (linear when nearly parallel) and linearly blends the six translation /
 * scale values. (RtAnim keyframe blend callback of PrimInterpRegister.) */
// FUN_0035A3F0
void PrimInterpSlerp(PrimInterpData* out, const PrimInterpData* first,
                     PrimInterpData* second, f32 weight)
{
    f32 dot;
    f32 firstWeight;
    f32 secondWeight;
    f32 angle;
    f32 invSin;

    dot = first->quat.x * second->quat.x +
          first->quat.y * second->quat.y +
          first->quat.z * second->quat.z +
          first->quat.w * second->quat.w;
    if (dot < 0.0f)
    {
        dot = -dot;
        second->quat.x = -second->quat.x;
        second->quat.y = -second->quat.y;
        second->quat.z = -second->quat.z;
        second->quat.w = -second->quat.w;
    }

    firstWeight = 1.0f - weight;
    secondWeight = weight;
    if (dot < 0.999f)
    {
        angle = acosf(dot);
        invSin = 1.0f / sinf(angle);
        firstWeight = invSin * sinf(firstWeight * angle);
        secondWeight = invSin * sinf(secondWeight * angle);
    }

    out->quat.x = firstWeight * first->quat.x + secondWeight * second->quat.x;
    out->quat.y = firstWeight * first->quat.y + secondWeight * second->quat.y;
    out->quat.z = firstWeight * first->quat.z + secondWeight * second->quat.z;
    out->quat.w = firstWeight * first->quat.w + secondWeight * second->quat.w;

    out->values[0] = secondWeight * (second->values[0] - first->values[0]) + first->values[0];
    out->values[1] = secondWeight * (second->values[1] - first->values[1]) + first->values[1];
    out->values[2] = secondWeight * (second->values[2] - first->values[2]) + first->values[2];
    out->values[3] = secondWeight * (second->values[3] - first->values[3]) + first->values[3];
    out->values[4] = secondWeight * (second->values[4] - first->values[4]) + first->values[4];
    out->values[5] = secondWeight * (second->values[5] - first->values[5]) + first->values[5];
}

// FUN_0035A620


void PrimInterpByTime(PrimInterpData* out, const PrimInterpData* first,
                      PrimInterpData* second, f32 time)
{
    f32 firstTime;
    f32 secondTime;
    f32 t;

    firstTime = first->time;
    secondTime = second->time;
    t = (time - firstTime) / (secondTime - firstTime);
    PrimInterpSlerp(out, first, second, t);
    out->value30 = first->value30 * second->value30;
}

// FUN_0035A6A0


u32 PrimSerializeEntries(PrimAnimData* anim, void* stream)
{
    PrimAnimEntry* entries;
    PrimAnimEntry* entry;
    long result;
    s32 offset;
    s32 i;

    entries = anim->entries;
    for (i = 0; i < anim->count; i++)
    {
        entry = entries + i;
        offset = (s32)entry->data - (s32)entries;
        if ((result = FUN_004c1750(stream, entry->payload, 0x30)) == 0 ||
            (result = FUN_004c17f0(stream, &offset, 4)) == 0)
        {
            return 0;
        }
    }
    return 1;
}

// FUN_0035A770


void* PrimDeserializeEntries(void* stream, PrimAnimData* anim)
{
    PrimAnimEntry* entries;
    PrimAnimEntry* entry;
    u8* entryBytes;
    long result;
    s32 offset;
    s32 i;

    entries = anim->entries;
    /* The serialized entry block is a byte stream; each entry's data field is a
     * byte offset into it, so the base is addressed as bytes once. */
    entryBytes = (u8*)entries;
    for (i = 0; i < anim->count; i++)
    {
        entry = entries + i;
        if ((result = FUN_004c18b0(stream, entry->payload, 0x30)) == 0 ||
            (result = func_004c1910(stream, &offset, 4)) == 0)
        {
            return NULL;
        }
        entry->data = entryBytes + offset;
    }
    return anim;
}
// FUN_0035A850
s32 PrimGetSerializedEntriesSize(void* animation)
{
    return ((const RtAnimAnimation *)animation)->numFrames * 0x34;
}

/* Stores the difference of two frames in out: the quaternion becomes the product of the inverse of
 * in's quaternion and out's saved quaternion, and in's six values are subtracted from out's. For a
 * zero-norm source quaternion, retail leaves `inverse` unset and reads it anyway; the C does the
 * same. */
// FUN_0035A870
void PrimInterpDelta(void* destination, void* source)
{
    PrimInterpData* out = (PrimInterpData*)destination;
    const PrimInterpData* in = (const PrimInterpData*)source;
    PrimQuaternion inverse;
    f32 inputY;
    f32 inputX;
    f32 inputZ;
    f32 inputW;
    f32 norm;
    f32 reciprocal;
    PrimQuaternion saved;

    saved = out->quat;
    inputY = in->quat.y;
    inputX = in->quat.x;
    inputZ = in->quat.z;
    inputW = in->quat.w;
    norm = inputX * inputX + inputY * inputY + inputZ * inputZ + inputW * inputW;
    if (!(norm <= 0.0f)) {
        reciprocal = 1.0f / norm;
        inverse.w = inputW * reciprocal;
        reciprocal = -reciprocal;
        inverse.x = inputX * reciprocal;
        inverse.y = inputY * reciprocal;
        inverse.z = inputZ * reciprocal;
    }
    out->quat.w = inverse.w * saved.w -
                  (inverse.x * saved.x + inverse.y * saved.y + inverse.z * saved.z);
    out->quat.x = inverse.y * saved.z - inverse.z * saved.y;
    out->quat.y = inverse.z * saved.x - inverse.x * saved.z;
    out->quat.z = inverse.x * saved.y - inverse.y * saved.x;
    out->quat.x = out->quat.x + saved.x * inverse.w;
    out->quat.y = out->quat.y + saved.y * inverse.w;
    out->quat.z = out->quat.z + saved.z * inverse.w;
    out->quat.x = out->quat.x + inverse.x * saved.w;
    out->quat.y = out->quat.y + inverse.y * saved.w;
    out->quat.z = out->quat.z + inverse.z * saved.w;
    out->values[0] -= in->values[0];
    out->values[1] -= in->values[1];
    out->values[2] -= in->values[2];
    out->values[3] -= in->values[3];
    out->values[4] -= in->values[4];
    out->values[5] -= in->values[5];
}
/* Composes two animation frames: the quaternion product of the two and the sum of the six translation / scale values.
 * (Registered by PrimInterpRegister, address 0x35aa10 is stored as the descriptor's `funcC`.) */
// FUN_0035AA10
void PrimInterpCompose(void *destination, void *first, void *second)
{
    PrimInterpData *out;
    const PrimInterpData *a;
    const PrimInterpData *b;

    out = (PrimInterpData *)destination;
    a = (const PrimInterpData *)first;
    b = (const PrimInterpData *)second;

    out->quat.w = a->quat.w * b->quat.w -
                  (a->quat.x * b->quat.x +
                   a->quat.y * b->quat.y +
                   a->quat.z * b->quat.z);
    out->quat.x = a->quat.y * b->quat.z - a->quat.z * b->quat.y;
    out->quat.y = a->quat.z * b->quat.x - a->quat.x * b->quat.z;
    out->quat.z = a->quat.x * b->quat.y - a->quat.y * b->quat.x;
    out->quat.x += b->quat.x * a->quat.w;
    out->quat.y += b->quat.y * a->quat.w;
    out->quat.z += b->quat.z * a->quat.w;
    out->quat.x += a->quat.x * b->quat.w;
    out->quat.y += a->quat.y * b->quat.w;
    out->quat.z += a->quat.z * b->quat.w;
    out->values[0] = a->values[0] + b->values[0];
    out->values[1] = a->values[1] + b->values[1];
    out->values[2] = a->values[2] + b->values[2];
    out->values[3] = a->values[3] + b->values[3];
    out->values[4] = a->values[4] + b->values[4];
    out->values[5] = a->values[5] + b->values[5];
}

// FUN_0035ABA0


u32 PrimInterpRegister(void)
{
    PrimDesc desc;
    long result;

    desc.hash = 0x44a07195;
    desc.size1 = 0x34;
    desc.size0 = 0x34;
    desc.funcA = PrimInterpToMatrix;
    desc.funcB = PrimInterpSlerp;
    desc.funcB2 = PrimInterpByTime;
    desc.funcC = &LAB_0035aa10;
    desc.funcD = PrimInterpDelta;
    desc.funcE = PrimDeserializeEntries;
    desc.funcF = PrimSerializeEntries;
    desc.funcG = (void (*)())PrimGetSerializedEntriesSize;
    desc.zero = 0;

    result = FUN_004b6680(&desc);
    return result != 0;
}

// Provisional name: Whether the helper is font-specific; callers pass an extra argument that is never formatted
// FUN_0035AC50
void H_PrintMessageForever(const char* message)
{
    while (true)
    {
        printf("%s\n", message);
    }
}

// Provisional name: the H_ module word is read from the neighbouring H_ library functions at 0x35ac50 / 0x35ac90 only; what the call once did (a free of the work memory) is not shown by the empty body
// FUN_0035AC80


void H_NoopOneArg(u32 unused)



{

  return;

}

/* Each control byte holds a 1-, 2- or 3-byte word offset (low bits select the form) or a run of consecutive words. */
/* Apply relocSize bytes of BMD fixups in place. Add base to each selected word, advancing by encoded word deltas
 * or runs of 2 to 33 consecutive words. */
// FUN_0035AC90
void itfMesApplyRelocs(int* data, s32 base, u8* relocs, s32 relocSize)
{
    u8* cursor;
    s32 offset;
    s32 i;

    cursor = relocs;
    while ((s32)(cursor - relocs) < relocSize)
    {
        u8 control = *cursor++;

        if ((control & ITF_RELOC_PREFIX_EXTENDED) == 0)
        {
            offset = control >> 1;
        }
        else if ((control & ITF_RELOC_PREFIX_THIRD_BIT_FOLLOWS) == 0)
        {
            offset = (control | (*cursor << 8)) >> 2;
            cursor++;
        }
        else if ((control & ITF_RELOC_PREFIX_RUN) == 0)
        {
            offset = (control | (cursor[0] << 8) | (cursor[1] << 16)) >> 3;
            cursor += 2;
        }
        else
        {
            s32 count = (control >> 3) + 2;

            for (i = 0; i < count; i++)
            {
                data++;
                *data += base;
            }
            continue;
        }
        data += offset;
        *data += base;
    }
}
