#include "Main/Social/sfl_res.h"
#include "include_asm.h"
#include "h_cdvd.h"
#include "Main/g_data.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Social/gc_res.h"
#include "Main/Social/gc_model.h"

/* Vertex of the sprite quad (0x24 bytes). */
typedef struct SflQuadVertex
{
    RwV3d position;             /* 0x00 */
    u8 color[4];                /* 0x0c */
    u8 pad_10[0xc];
    f32 u;                      /* 0x1c */
    f32 v;                      /* 0x20 */
} SflQuadVertex;

/* Sprite work of the social-link panels (partial). */
typedef struct SflSprite
{
    u32 flags;                  /* 0x000 */
    u32 kind;                   /* 0x004 */
    u8 pad_008[0x18];
    RwV3d position;             /* 0x020 */
    u8 pad_02c[0xb0];
    void* resource;             /* 0x0dc */
    SflQuadVertex vertices[4];  /* 0x0e0 */
    u32 value;                  /* 0x170 */
    union {
        u32 valueB;             /* 0x174 */
        s16 shortValue;         /* 0x174 */
    };
    u8 pad_178[0x1b0];
    f32 scale;                  /* 0x328 */
} SflSprite;



#include "Utils.h"
#include "Main/Social/gc_modelTwinTypes.h"
#include "Main/Battle/Panel/sfl_dataTwinTypes.h"
#include "libc.h"
#include "rwEngineCalls.h"

/* Camera prefix up to the view window (RwCamera prefix). */
typedef struct GcCameraView
{
    u8  pad_00[0x68];
    f32 windowX; // 0x68
    f32 windowY; // 0x6c
} GcCameraView;

extern void pscBuildModelMatrix(RwMatrix* output, const PscModel* transform);
static const RwV3d sGcModelLightAxis = { 0.0f, 0.0f, 1.0f }; // 0068e0c8
static const RwV3d sGcModelModelNormal = { 0.0f, 0.0f, 1.0f }; // 0068e0d8
static const RwV3d sGcModelFlipAxis = { 0.0f, 1.0f, 0.0f }; // 0068e0e8
static const RwV3d sGcModelWorldNormal = { 0.0f, 0.0f, 1.0f }; // 0068e0f8
extern int sprintf(char*, const char*, ...);
extern u32 strlen(const char*);
extern const char sGcmInitializeFmt[];
extern void pscModelInitTileMesh(PanelTileMesh* mesh);
static const u16 sGcModelQuadIndices[6] = // 0068e090
{
    0, 1, 3, 1, 2, 3,
};







static const RwV3d sGcModelSpriteAxis = { 0.0f, 1.0f, 0.0f }; // 0068e108
extern u16 gSflTileMeshIndices[];
extern void func_004f1ed0(void* vertices, u32 count, void* matrix, u32 flags);
extern void func_004f1fd0(u32 primitive, const void* indices, u32 count);
extern void func_004f1f80(void);
struct SflGroundRasterResource;
void sflResLoadGroundRasters(struct SflGroundRasterResource* resource);
void sflResDestroyTutorialFiles(void);
void sflResDestroyPersonaChangeSprite(void);



/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
void pscModelSetAxisScale(void* work, const f32* value);
void pscModelSetSpriteRotation(void* work, const f32* value);


/* Draws one card panel model (three modes: persona, suit, blank) with its textures, colour and alpha. */
// FUN_0020B250
void pscModelDraw(PscModel* model)
{
    PscColor tint;
    RwMatrix* matrix;
    PscModel* modeZeroModel;
    PscModel* modeOneModel;
    PscModel* modeTwoModel;
    PscLight* lightQuad;
    u32 alpha;
    void* raster;
    f32 alphaf;
    f32 f;

    K_ASSERT(model->mode >= 0 && model->mode < 3, 0x2a6);
    switch (model->mode)
    {
    case 1:
        modeOneModel = model;
        lightQuad = model->e0;
        break;
    case 0:
        modeZeroModel = model;
        lightQuad = model->e0;
        break;
    case PSC_MODEL_MODE_QUAD:
        modeTwoModel = model;
        lightQuad = model->e0;
        break;
    }
    matrix = RwMatrixCreate();
    pscBuildModelMatrix(matrix, model);
    if (model->flags & PSC_MODEL_REFRESH_COLORS)
    {
        pscPanelWriteVertexColors(lightQuad, model->color.c);
        switch (model->mode)
        {
        case 0:
            pscPanelWriteVertexColors(modeZeroModel->u.m01.b0, model->color.c);
            pscPanelWriteVertexColors(modeZeroModel->u.m01.b1, model->color.c);
            tint = model->color;
            alpha = model->color.c[3];
            alphaf = (f32)alpha;
            f = (30.0f * alphaf) / 100.0f;
            tint.c[3] = (u8)f;
            pscPanelWriteVertexColors(modeZeroModel->u.m01.b2, tint.c);
            pscPanelWriteVertexColors(modeZeroModel->u.m01.b3, tint.c);
            tint = model->color;
            f = 255.0f * modeZeroModel->u.m01.b8[0].dir.y;
            tint.c[3] = (u8)f;
            pscPanelWriteVertexColors(modeZeroModel->u.m01.b4, tint.c);
            if (modeZeroModel->u.m01.arcanaGroup & PSC_PERSONA_LEVEL_LOCKED)
            {
                tint = model->color;
                tint.c[0] = 0;
                tint.c[1] = 0;
                tint.c[2] = 0;
                pscPanelWriteVertexColors(modeZeroModel->u.m01.b5, tint.c);
            }
            else
            {
                pscPanelWriteVertexColors(modeZeroModel->u.m01.b5, model->color.c);
            }
            if (modeZeroModel->u.m01.arcanaGroup & PSC_PERSONA_LEVEL_LOCKED)
            {
                tint = model->color;
                tint.c[3] = 0;
                pscPanelWriteVertexColors(modeZeroModel->u.m01.b6, tint.c);
            }
            else
            {
                tint = model->color;
                f = 255.0f * modeZeroModel->u.m01.b8[0].dir.x;
                tint.c[3] = (u8)f;
                pscPanelWriteVertexColors(modeZeroModel->u.m01.b6, tint.c);
            }
            break;
        case 1:
            pscPanelWriteVertexColors(modeOneModel->u.m01.b1, model->color.c);
            pscPanelWriteVertexColors(modeOneModel->u.m01.b0, model->color.c);
            tint = model->color;
            tint.c[0] = 0;
            tint.c[1] = 0;
            tint.c[2] = 0;
            alpha = tint.c[3];
            alphaf = (f32)alpha;
            f = modeOneModel->u.m01.b3[0].dir.y * (alphaf * modeOneModel->u.m01.b3[0].dir.x);
            tint.c[3] = (u8)f;
            pscPanelWriteVertexColors(modeOneModel->u.m01.b2, tint.c);
            break;
        case PSC_MODEL_MODE_QUAD:
            pscPanelWriteVertexColors(modeTwoModel->u.w170, model->color.c);
            break;
        }
        model->flags &= ~4;
    }
    switch (model->mode)
    {
    case 0:
        tint = model->color;
        f = ((255.0f * modeZeroModel->u.m01.b8[0].dir.y * (f32)(u32)model->color.c[3]) / 255.0f);
        tint.c[3] = (u8)f;
        pscPanelWriteVertexColors(modeZeroModel->u.m01.b4, tint.c);
        tint = model->color;
        if (modeZeroModel->u.m01.arcanaGroup & PSC_PERSONA_LEVEL_LOCKED)
        {
            tint.c[3] = 0;
        }
        else
        {
            f = ((255.0f * modeZeroModel->u.m01.b8[0].dir.x * (f32)(u32)model->color.c[3]) / 255.0f);
            tint.c[3] = (u8)f;
        }
        pscPanelWriteVertexColors(modeZeroModel->u.m01.b6, tint.c);
        break;
    }
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
    RwRenderStateSet(rwRENDERSTATECULLMODE, 2);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
    switch (model->mode)
    {
    case 1:
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x317F3);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetSuitCardRaster(model->u.m01.arcanaGroup, model->u.m01.card.arcanaIndex));
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        func_004f1ed0(model->u.m01.b0, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        break;
    case 0:
        modeZeroModel = model;
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x317F3);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, 1);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, 1);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(0));
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        func_004f1ed0(modeZeroModel->u.m01.b0, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(4));
        func_004f1ed0(modeZeroModel->u.m01.b4, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetPersonaCardRaster(model->u.m01.card.personaId));
        func_004f1ed0(modeZeroModel->u.m01.b5, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(3));
        func_004f1ed0(modeZeroModel->u.m01.b3, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(2));
        func_004f1ed0(modeZeroModel->u.m01.b2, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetPersonaCardRaster(model->u.m01.card.personaId));
        func_004f1ed0(modeZeroModel->u.m01.b6, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(1));
        func_004f1ed0(modeZeroModel->u.m01.b1, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        if (model->flags & PSC_MODEL_ROTATING_OVERLAY)
        {
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, 3);
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, 3);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(5));
            func_004f1ed0(modeZeroModel->u.m01.b7, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
            func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
            func_004f1f80();
        }
        break;
    case PSC_MODEL_MODE_QUAD:
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x317F3);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetMiscRaster());
        func_004f1ed0(model->u.w170, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        break;
    }
    if ((model->flags & PSC_MODEL_TRANSITION) != 0)
    {
        switch (model->transitionKind)
        {
        case 0:
            switch (model->mode)
            {
            case 1:
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x6A);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(1));
                func_004f1ed0(modeZeroModel->u.m01.b1, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
                func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
                func_004f1f80();
                break;
            }
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x58);
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, 3);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(6));
            func_004f1ed0(model->transitionQuad, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
            func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
            func_004f1f80();
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, 1);
            break;
        }
    }
    switch (model->mode)
    {
    case 1:
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717FB);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetMiscResourceRaster(1));
        func_004f1ed0(model->u.m01.b2, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
        func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
        func_004f1f80();
        break;
    }
    raster = gcResGetCardRaster();
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    func_004f1ed0(lightQuad, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
    func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
    func_004f1f80();
    if (model->flags & PSC_MODEL_TILE_MESH)
    {
        if (~model->tileMesh->flags & 1)
        {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x6A);
            switch (model->mode)
            {
            case 0:
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetCardResourceRaster(1));
                func_004f1ed0(model->u.m01.b1, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
                break;
            case 1:
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gcResGetMiscResourceRaster(0));
                func_004f1ed0(model->u.m01.b1, 4, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
                break;
            case PSC_MODEL_MODE_QUAD:
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
                break;
            }
            func_004f1fd0(rwPRIMTYPETRILIST, sGcModelQuadIndices, 6);
            func_004f1f80();
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x58);
        }
        else
        {
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        }
        pscModelDrawIndexedMesh(model->tileMesh, matrix);
    }
    RwMatrixDestroy(matrix);
}

// FUN_0020c320
void pscModelScreenPos(s32 unused, const f32* source, f32 scale, void* viewport)
{
    RwVideoMode size;
    f32* viewWindow;
    f32 panelScale = scale;
    f32* out = viewport;

    viewWindow = &((GcCameraView*)kwlnGetMainCamera())->windowX;
    func_004ca560(&size, func_004ca5b0());
    out[0] = panelScale * (viewWindow[0] * (1.0f + (-source[0] / (f32)(size.width >> 1))));
    out[1] = panelScale * (viewWindow[1] * (1.0f + (-source[1] / (f32)(size.height >> 1))));
    out[2] = panelScale;
}

// FUN_0020c400
void pscModelScreenPosHalfPixel(void* unused, const f32* source, f32 scale, void* viewport)
{
    RwVideoMode size;
    f32* viewWindow;
    f32 panelScale = scale;
    f32* out = viewport;

    viewWindow = &((GcCameraView*)kwlnGetMainCamera())->windowX;
    func_004ca560(&size, func_004ca5b0());
    out[0] = panelScale * (viewWindow[0] * (1.0f + (-(source[0] - 0.5f) / (f32)(size.width >> 1))));
    out[1] = panelScale * (viewWindow[1] * (1.0f + (-(source[1] - 0.5f) / (f32)(size.height >> 1))));
    out[2] = panelScale;
}

// FUN_0020c500
f32 pscModelPanelScale(const f32* value, f32 scale)
{
    RwVideoMode size;
    f32* viewWindow;
    f32 panelScale = scale;

    viewWindow = &((GcCameraView*)kwlnGetMainCamera())->windowX;
    func_004ca560(&size, func_004ca5b0());
    return (6.0f * value[11] * (f32)(size.width >> 1)) / (panelScale * viewWindow[0]);
}

// FUN_0020c590
void pscModelSetPersonaSpriteId(void* work, s32 value)
{
    SflSprite* sprite;

    sprite = work;
    K_ASSERT(sprite->kind == 0, 0x489);
    sprite->shortValue = (s16)value;
}

// FUN_0020c5f0
void pscModelSetSuitSpriteId(void* work, u32 a, u32 b)
{
    SflSprite* sprite;

    sprite = work;
    K_ASSERT(sprite->kind == 1, 0x492);
    sprite->value = a;
    sprite->valueB = b;
}

// FUN_0020c660
f32 pscCardSlotX(s32 value, s32 mode)
{
    switch (mode) {
    case 2:
        return 220.0f + 200.0f * (f32)value / (f32)(mode - 1);
    case 6:
        return 70.0f + 500.0f * (f32)value / (f32)(mode - 1);
    case 3:
    case 4:
    case 5:
        return (f32)(value + 1) * (640.0f / (f32)(mode + 1));
    default:
        K_ASSERT(0, 0x4ae);
        return 0.0f;
    }
}

// FUN_0020c7a0
void pscModelSetCameraFrame(void *work, RwFrame *frame)
{
    ((SflResource*)work)->cameraFrame = frame;
}


/* Removing this loses FUN_0020d820 (MATCH nd0 -> MISMATCH nd2) - measured W161. */



























































// Reconstructed state interpolation, UV projection, and corner rotation from retail control flow.
// Remaining excess is retained pending MWCCPS2 register-allocation and scheduling convergence.


/* Fills a four-corner card quad (pscModelInitQuadVertices): positions +/-3.0 by +/-3.84 on z = 0 (top right, bottom
 * right, bottom left, top left), white vertex colours, u 0.992 .. 0 and v 0.0078 .. 0.6367 (the card face part of its
 * texture). */
// FUN_0020c7b0
void pscModelInitQuadVertices(SflQuadVertex* quad)
{
    RwV3d topRight;
    RwV3d bottomRight;
    RwV3d bottomLeft;
    RwV3d topLeft;

    topRight.x = 3.0f;
    topRight.y = 3.84f;
    topRight.z = 0.0f;
    quad[0].position = topRight;
    bottomRight.x = 3.0f;
    bottomRight.y = (-3.84f);
    bottomRight.z = 0.0f;
    quad[1].position = bottomRight;
    bottomLeft.x = -3.0f;
    bottomLeft.y = (-3.84f);
    bottomLeft.z = 0.0f;
    quad[2].position = bottomLeft;
    topLeft.x = -3.0f;
    topLeft.y = 3.84f;
    topLeft.z = 0.0f;
    quad[3].position = topLeft;
    quad[0].color[0] = 0xff;
    quad[0].color[1] = 0xff;
    quad[0].color[2] = 0xff;
    quad[0].color[3] = 0xff;
    quad[1].color[0] = 0xff;
    quad[1].color[1] = 0xff;
    quad[1].color[2] = 0xff;
    quad[1].color[3] = 0xff;
    quad[2].color[0] = 0xff;
    quad[2].color[1] = 0xff;
    quad[2].color[2] = 0xff;
    quad[2].color[3] = 0xff;
    quad[3].color[0] = 0xff;
    quad[3].color[1] = 0xff;
    quad[3].color[2] = 0xff;
    quad[3].color[3] = 0xff;
    quad[0].u = 0.9921875f;
    quad[1].u = 0.9921875f;
    quad[2].u = 0.0f;
    quad[3].u = 0.0f;
    quad[0].v = 0.0078125f;
    quad[1].v = 0.63671875f;
    quad[2].v = 0.63671875f;
    quad[3].v = 0.0078125f;
}

/* Builds the shared triangle index list of the card tile mesh once at start-up (alternating 9 / 8-point rows, 68 vertices). */
// FUN_0020c8d0
void gcmBuildTileIndices(void)
{
    u16* indices;
    s32 cursor;
    s32 col;
    s32 row;
    s32 i;
    s32 alternating;
    s32 cursorPlusEight;

    printf(sGcmInitializeFmt);
    cursor = 0;
    indices = (u16*)gSflTileMeshIndices;
    for (row = 0; row < 8; row++)
    {
        col = 0;
        alternating = ~row & 1;
        while (col < 6)
        {
            if (alternating != 0)
            {
                indices[0] = cursor;
                indices[1] = cursor + 1;
                indices[2] = cursor + 8;
                indices[3] = cursor + 1;
                indices[4] = cursor + 9;
                indices[5] = cursor + 8;
                indices += 6;
                cursor++;
            }
            else
            {
                indices[0] = cursor;
                cursorPlusEight = cursor + 8;
                indices[1] = cursorPlusEight;
                indices[2] = cursor + 7;
                indices[3] = cursor;
                cursor++;
                indices[4] = cursor;
                indices[5] = cursorPlusEight;
                indices += 6;
            }
            col++;
        }
        if (alternating != 0)
        {
            indices[0] = cursor;
            indices[1] = cursor + 1;
            indices[2] = cursor + 8;
            indices += 3;
            cursor += 2;
        }
        else
        {
            indices[0] = cursor;
            indices[1] = cursor + 8;
            indices[2] = cursor + 7;
            indices += 3;
            cursor++;
        }
    }
    for (i = 0; i < 0x138; i++)
    {
        K_ASSERT(gSflTileMeshIndices[i] < 0x44, 0x515);
    }
    K_ASSERT(indices - (u16*)gSflTileMeshIndices == 0x138, 0x517);
}

/* Builds the matrix of a panel model from its transform (scale, rotation, translation), relative to the main camera's frame. */
// FUN_0020ca90
void pscBuildModelMatrix(RwMatrix* output, const PscModel* transform)
{
    const RwV3d* cameraScale;
    RwMatrix* rotation;
    RwV3d scale;
    RwVideoMode viewport;
    f32 aspectRatio;
    f32 factor;
    f32 scaledX;
    f32 scaledY;
    f32 scaledZ;
    f32 xx;
    f32 yy;
    f32 zz;
    f32 xy;
    f32 xz;
    f32 yz;
    f32 xw;
    f32 yw;
    f32 zw;
    GcCameraView* camera;
    s32 viewportMode;

    camera = (GcCameraView*)kwlnGetMainCamera();
    cameraScale = (const RwV3d*)&camera->windowX;
    viewportMode = func_004ca5b0();
    func_004ca560(&viewport, viewportMode);

    aspectRatio = (f32)viewport.width * cameraScale->y /
                  ((f32)viewport.height * cameraScale->x);
    scale.x = transform->axisScale.x;
    scale.y = aspectRatio * transform->axisScale.y;
    scale.z = transform->axisScale.z;
    RwMatrixScale(output, &scale, 0);

    rotation = RwMatrixCreate();
    factor = 2.0f /
             (transform->rotation.x * transform->rotation.x +
              transform->rotation.y * transform->rotation.y +
              transform->rotation.z * transform->rotation.z +
              transform->rotationW * transform->rotationW);
    scaledX = transform->rotation.x * factor;
    scaledY = transform->rotation.y * factor;
    scaledZ = transform->rotation.z * factor;
    xw = scaledX * transform->rotationW;
    yw = scaledY * transform->rotationW;
    zw = scaledZ * transform->rotationW;
    xx = transform->rotation.x * scaledX;
    yy = transform->rotation.y * scaledY;
    zz = transform->rotation.z * scaledZ;
    yz = transform->rotation.y * scaledZ;
    xz = transform->rotation.z * scaledX;
    xy = transform->rotation.x * scaledY;

    rotation->right.x = 1.0f - (yy + zz);
    rotation->right.y = xy + zw;
    rotation->right.z = xz - yw;
    rotation->up.x = xy - zw;
    rotation->up.y = 1.0f - (zz + xx);
    rotation->up.z = yz + xw;
    rotation->at.x = xz + yw;
    rotation->at.y = yz - xw;
    rotation->at.z = 1.0f - (xx + yy);
    rotation->pos.x = 0.0f;
    rotation->pos.y = 0.0f;
    rotation->pos.z = 0.0f;
    rotation->flags = 3;

    RwMatrixTransform(output, rotation, rwCOMBINEPOSTCONCAT);
    RwMatrixDestroy(rotation);
    RwMatrixTranslate(output, &transform->position, rwCOMBINEPOSTCONCAT);
    if (transform->frame != NULL)
    {
        RwMatrixTransform(output, RwFrameGetLTM(transform->frame), rwCOMBINEPOSTCONCAT);
    }
}

// FUN_0020cc80
void pscPanelSetColor(void* work, const RwRGBA* color)
{
    struct Panel {
        u32 flags;
        u8 pad[0x3c];
        RwRGBA color;
    };
    struct Panel* panel = (struct Panel*)work;

    panel->color = *color;
    panel->flags |= 4;
}

// FUN_0020ccc0
void pscPanelWriteVertexColors(void* work, const u8* color)
{
    u8* panel = (u8*)work;

    panel[0x0c] = color[0];
    panel[0x0d] = color[1];
    panel[0x0e] = color[2];
    panel[0x0f] = color[3];
    panel[0x30] = color[0];
    panel[0x31] = color[1];
    panel[0x32] = color[2];
    panel[0x33] = color[3];
    panel[0x54] = color[0];
    panel[0x55] = color[1];
    panel[0x56] = color[2];
    panel[0x57] = color[3];
    panel[0x78] = color[0];
    panel[0x79] = color[1];
    panel[0x7a] = color[2];
    panel[0x7b] = color[3];
}

// FUN_0020cd50
void pscModelSetSpriteMesh(void* work, PanelTileMesh* resource)
{
    SflSprite* sprite;

    sprite = work;
    pscModelInitTileMesh(resource);
    sprite->resource = resource;
    sprite->flags |= 8;
}

#pragma push
/* measured: pscModelInitTileMesh nd 32 -> 0: the row step 0.96 and offset 3.84 are float literals (retail loads them from the
 * literal pool at gp-0x7cc8/-0x7ce8), and the row's y is formed once per row before the column loop. */
/* measured: pscModelInitTileMesh MATCH only with opt_loop_invariants on (MISMATCH nd 262 without). */
#pragma opt_loop_invariants on
/* Initialises the vertex grid of a card's tile mesh (9 rows of 8 / 7 points). */
// FUN_0020cda0
void pscModelInitTileMesh(PanelTileMesh* mesh)
{
    PanelTileVertex* vertex;
    RwV3d position;
    s32 column;
    s32 row;
    s32 columns;
    s32 offsetRow;
    f32 x;
    f32 y;

    mesh->flags = 0;
    mesh->specularWeight = 0.5f;
    mesh->diffuseWeight = 0.375f;
    vertex = mesh->vertices;
    for (row = 0; row < 9; row++) {
        offsetRow = ~row & 1;
        if (offsetRow != 0) {
            columns = 8;
        } else {
            columns = 7;
        }
        column = 0;
        y = 0.96f * (f32)row - 3.84f;
        while (column < columns) {
            if (offsetRow != 0) {
                if (column == 0) {
                    x = 0.0f;
                } else if (column == columns - 1) {
                    x = 6.0f;
                } else {
                    x = 0.5f + (f32)(column - 1);
                }
            } else {
                x = (f32)column;
            }
            position.x = x - 3.0f;
            position.y = y;
            position.z = 0.0f;
            vertex->position = position;
            column++;
            vertex++;
        }
    }
    K_ASSERT(vertex - mesh->vertices == 0x44, 0x591);
}
#pragma opt_loop_invariants reset

/* The tile builder traverses 68 vertices (nine alternating 8/7-point rows). Its light source and
 * weights immediately follow that 0x990-byte array. */
/* Only the frame pointer of the main camera is used here. */
typedef struct PanelCameraFrame
{
    u32 objectHeader;
    void* frame; // 0x04
} PanelCameraFrame;



/* Computes the shaded vertices of a card's tile mesh: transforms the 68 positions and normals with the model matrix
 * and lights each from the mesh's light position (specular = pow6 * specularWeight, diffuse = clamped *
 * diffuseWeight). */
// FUN_0020cf20
void pscModelBuildTileVertices(PanelTileMesh* mesh, PscModel* transform)
{
    RwV3d* cameraPosition;
    RwV3d lightAxis;
    RwV3d lightDirection;
    RwV3d eyeDirection;
    RwV3d position;
    RwV3d worldPosition;
    RwV3d lightPosition;
    RwV3d modelNormal;
    RwV3d flipAxis;
    RwV3d worldNormal;
    s32 inner;
    s32 outer;
    s32 limit;
    s32 even;
    PanelTileVertex* dst;
    PanelCameraFrame* view;
    u8* rgba;
    RwMatrix* cam;
    f32 dot;
    f32 fx;
    f32 dot2;
    f32 pow6;
    f32 lightY;
    f32 lightZ;
    f32 dot3;
    f32 clamped;
    f32 combined;
    u8 abyte;
    u8 shade;
    f32 af;
    f32 scaled;

    lightAxis = sGcModelLightAxis;
    view = (PanelCameraFrame*)kwlnGetMainCamera();
    cameraPosition = &RwFrameGetLTM(view->frame)->pos;
    modelNormal = sGcModelModelNormal;
    flipAxis = sGcModelFlipAxis;
    worldNormal = sGcModelWorldNormal;
    cam = RwMatrixCreate();
    pscBuildModelMatrix(cam, transform);
    RwV3dTransformVector(&modelNormal, &modelNormal, cam);
    lightPosition = mesh->lightPosition;
    if (transform->frame != NULL)
    {
        RwV3dTransformPoint(&position, &transform->position,
                            RwFrameGetLTM(transform->frame));
    }
    else
    {
        position = transform->position;
    }
    dot = modelNormal.x * (cameraPosition->x - position.x) + modelNormal.y * (cameraPosition->y - position.y) +
          modelNormal.z * (cameraPosition->z - position.z);
    mesh->flags &= ~1;
    if (dot < 0.0f)
    {
        RwMatrixRotate(cam, &flipAxis, 180.0f, 1);
        mesh->flags |= 1;
    }
    rgba = transform->color.c;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 100.0f;
    RwV3dTransformPoint(&position, &position, cam);
    RwV3dTransformVector(&worldNormal, &lightAxis, cam);
    RwV3dNormalize(&worldNormal, &worldNormal);
    {
        dst = mesh->vertices;
        outer = 0;
        lightY = lightPosition.y;
        lightZ = lightPosition.z;
        for (; outer < 9; outer++)
        {
            even = ~outer & 1;
            if (even != 0)
            {
                limit = 8;
            }
            else
            {
                limit = 7;
            }
            for (inner = 0; inner < limit; inner++, dst++)
            {
                if (even != 0)
                {
                    if (inner == 0)
                    {
                        fx = 0.0f;
                    }
                    else if (inner == limit - 1)
                    {
                        fx = 6.0f;
                    }
                    else
                    {
                        fx = 0.5f + (f32)(inner - 1);
                    }
                }
                else
                {
                    fx = (f32)inner;
                }
                position.x = fx - 3.0f;
                position.y = 7.68f * ((f32)outer / 8.0f - 0.5f);
                position.z = 0.0f;
                RwV3dTransformPoint(&worldPosition, &position, cam);
                eyeDirection.x = worldPosition.x - cameraPosition->x;
                eyeDirection.y = worldPosition.y - cameraPosition->y;
                eyeDirection.z = worldPosition.z - cameraPosition->z;
                RwV3dNormalize(&eyeDirection, &eyeDirection);
                lightDirection.x = worldPosition.x - lightPosition.x;
                lightDirection.y = worldPosition.y - lightY;
                lightDirection.z = worldPosition.z - lightZ;
                RwV3dNormalize(&lightDirection, &lightDirection);
                dot2 = eyeDirection.x * lightAxis.x + eyeDirection.y * lightAxis.y +
                       eyeDirection.z * lightAxis.z;
                {
                    f32 normalX = lightAxis.x * dot2;
                    f32 normalY = lightAxis.y * dot2;
                    f32 normalZ = lightAxis.z * dot2;
                    f32 reflectedZ = normalZ + (normalZ - eyeDirection.z);
                    f32 reflectedX = normalX + (normalX - eyeDirection.x);
                    f32 reflectedY = normalY + (normalY - eyeDirection.y);
                    f32 specularDot = lightDirection.x * reflectedX + lightDirection.y * reflectedY +
                                      lightDirection.z * reflectedZ;
                    if (specularDot <= 0.0f)
                    {
                        pow6 = 0.0f;
                    }
                    else
                    {
                        pow6 = specularDot * specularDot * specularDot * specularDot * specularDot *
                               specularDot;
                    }
                }
                lightDirection.x = lightPosition.x - worldPosition.x;
                lightDirection.y = lightY - worldPosition.y;
                lightDirection.z = lightZ - worldPosition.z;
                RwV3dNormalize(&lightDirection, &lightDirection);
                dot3 = lightDirection.x * worldNormal.x + lightDirection.y * worldNormal.y +
                       lightDirection.z * worldNormal.z;
                if (dot3 <= 0.0f)
                {
                    clamped = 0.0f;
                }
                else
                {
                    clamped = dot3;
                }
                combined = pow6 * mesh->specularWeight + clamped * mesh->diffuseWeight;
                if (!(combined <= 1.0f))
                {
                    combined = 1.0f;
                }
                abyte = rgba[3];
                af = (f32)(u32)abyte;
                scaled = af * combined;
                shade = scaled;
                dst->color[0] = shade;
                dst->color[1] = shade;
                dst->color[2] = shade;
                dst->color[3] = shade;
            }
        }
    }
    RwMatrixDestroy(cam);
}
#pragma pop

/* Draws the 68-vertex tile mesh with the shared index list gSflTileMeshIndices (0x138 indices); when bit 0 of the mesh's flags
 * is set it draws a copy turned 180 degrees about Y. */
// FUN_0020d500
void pscModelDrawIndexedMesh(PanelTileMesh* mesh, RwMatrix* transform)
{
    RwV3d axis;
    RwMatrix* matrix;

    axis = sGcModelSpriteAxis;
    if ((mesh->flags & PANEL_TILE_MESH_TURNED) != 0) {
        matrix = RwMatrixCreate();
        *matrix = *transform;
        RwMatrixRotate(matrix, &axis, 180.0f, 1);
    } else {
        matrix = transform;
    }
    func_004f1ed0(mesh->vertices, 0x44, matrix, (rwIM3D_VERTEXUV | rwIM3D_ALLOPAQUE));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    func_004f1fd0(rwPRIMTYPETRILIST, gSflTileMeshIndices, 0x138);
    func_004f1f80();
    if ((mesh->flags & PANEL_TILE_MESH_TURNED) != 0) {
        RwMatrixDestroy(matrix);
    }
}

// FUN_0020D630
void pscModelSetAxisScale(void* work, const f32* value)
{
    ((SflResource*)work)->axisScale = *(const Vec3*)value;
}

// FUN_0020D650
void pscModelSetSpritePosition(void* work, const f32* value)
{
    ((SflResource*)work)->position = *(const Vec3*)value;
}

// FUN_0020D670
void pscModelGetSpritePosition(const void* work, f32* value)
{
    *(RwV3d*)value = ((const SflSprite*)work)->position;
}

// FUN_0020D690
void pscModelSetSpriteRotation(void* work, const f32* value)
{
    ((SflResource*)work)->rotation = *(const Vec4*)value;
}

// FUN_0020d6c0
void pscModelSetPersonaSpriteLocked(void* work)
{
    SflSprite* sprite;

    sprite = work;
    K_ASSERT(sprite->kind == 0, 0x677);
    sprite->value |= 1;
}

// Provisional name: What the two bits (value |= 2, flags |= 2) change visually on the marked card
// FUN_0020d710
void pscModelSetPersonaSpriteRange(void* work)
{
    SflSprite* sprite;

    sprite = work;
    K_ASSERT(sprite->kind == 0, 0x67e);
    sprite->value |= 2;
    sprite->flags |= 2;
}
/* W389 measured opt_lifetimes on: nd632/1492B -> nd627/1492B (window 1504B). */
// FUN_0020d770
void pscModelSetSuitSpriteScale(void* work, f32 value)
{
    SflSprite* sprite;

    sprite = work;
    K_ASSERT(sprite->kind == 1, 0x686);
    sprite->scale = value;
}
