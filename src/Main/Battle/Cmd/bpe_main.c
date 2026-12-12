#include "Kernel/Kwln/kwlnTask.h"
#include "nmMesWindowRecord.h"
#include "Main/Battle/Cmd/bpc_main.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Utils.h"
#include "rw/rwplugin.h"
#include "g_flags.h"
#include "rw/rwcore.h"
#include "rw/rpworld.h"
#include "rw/rwTextureInternal.h"
#include "Graphics/Model/mdlEffect.h"
#include "rw/rprandom.h"
#include "rw/rpptank.h"
#include "Main/Battle/Cmd/bpe_main.h"
#include "Main/Battle/Data/datPersona.h"
#include "libm.h"
#include "Main/Battle/Data/datCalc.h"
#include "pcId.h"
#include "itfMesIds.h"
#include "Main/Battle/Panel/bp_rootIds.h"
#include "Graphics/Model/mdlEffectIds.h"

extern void func_00474640(void* resource, void** lock, s32 type, u32 flags);
extern void func_00492d10(void* atomic, void* frame);
extern void func_004747f0(void* resource);
extern u32 DAT_007ce770;
#define BPE_ICON_NODE(icon) (*RWPLUGINOFFSET(BpeIconNode*, (icon)->object, DAT_007ce770))
typedef RwV3d BpeVec3;

/* Icon block embedded at +0x600 of the owning work area. */
typedef struct BpeIconChain
{
    u8 pad_00[0x20];
    RpMaterial **materials; /* 0x20 */
} BpeIconChain;

typedef struct BpeIconObject
{
    RwObject object;        /* 0x00. The head of an RpAtomic: parent (+4) is the RwFrame the effect moves */
    u8 pad_08[0x10];
    BpeIconChain* chain;    /* 0x18 */
    u8 pad_1c[0x2c];
    void (*render)(struct BpeIconObject* object); /* 0x48 */
} BpeIconObject;

/* Plugin data of the icon object (reached through DAT_007ce770). */
typedef struct BpeIconNode
{
    void* maxCount;     /* 0x00 */
    u32 activeCount;        /* 0x04 */
    u8 pad_08[0x38];
    u32 flags;              /* 0x40 */
    u8 pad_44[0x68];
    u32 srcBlend;             /* 0xac */
    u32 dstBlend;             /* 0xb0 */
    u32 vertexAlphaBlend;             /* 0xb4 */
    u8 pad_b8[8];
    f32 dimensions[2];      /* 0xc0 */
    u8 pad_c8[8];
    u8 white[0x10];         /* 0xd0 */
    f32 uv[4];              /* 0xe0 */
} BpeIconNode;

typedef struct BpeCamera
{
    RwObject object;        /* 0x00. The head of the main RwCamera: parent (+4) is its RwFrame */
} BpeCamera;

typedef struct SflGroundColor
{
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} SflGroundColor;
/* Vertex stream of the icon atomic: base pointer and byte stride (RpPTank lock result). */
typedef struct BpeStream
{
    u8* data;
    s32 stride;
} BpeStream;

typedef struct BpeIconWork
{
    BpeVec3 position[0x80]; /* 0x000 */
    BpeIconObject* object;  /* 0x600 */
    u32 flags;              /* 0x604 */
    BpeVec3 center;         /* 0x608 */
    SflGroundColor color;   /* 0x614 */
} BpeIconWork;

extern void* bpResGetFusionSpellMessage(s32 index);
extern void nmMesWindowOpenCurrent(void* resource);
extern void nmMesWindowCloseCurrent(s32 mode);
extern void nmMesWindowUpdateCurrent(s32 release);
extern void nmMesWindowSetCurrentValue(s32 slot, u32 value, s32 format);
/* The window's numbered text slots: 0 and 1 hold the actor and target persona names, 2 the result value (format 5). */
#define BPE_VALUE_SLOT_RESULT 2
extern void fclDestroyMessage(void);
/* Old-style on purpose: retail narrows the persona id (andi 0xffff) before each call, as a u16 parameter does; the canonical
 * datPersonaGetRow(s32) would drop the narrowing. */
extern const char* func_00173220(u16 value);
extern void fclMiscCreatePopupWindow(void* resource);
extern void fclMiscShowMessage(s32 recordIndex);
#include "Main/Social/sfl_res.h"
#include "Kernel/Kwln/kwln.h"
#include "libc.h"
#include "Graphics/Model/mdlEffectCallees.h"
#include "rw/rwplcore.h"
#include "rwEngineCalls.h"
typedef struct SflGroundVec2
{
    f32 x;
    f32 y;
} SflGroundVec2;
typedef struct SflGroundTile
{
    u8 pad0[8];
    f32 color;
    u8 pad0c[12];
    f32 scale;
    u32 white0;
    u32 white1;
    u32 white2;
    u32 white3;
} SflGroundTile;
typedef void (*SflGroundTickCallback)(void* owner);
#define GROUND_TILE(work, offset) ((SflGroundTile*)GROUND_PTR((work), (offset)))
#define GROUND_PTR(work, offset) ((void*)((u8*)(work) + (offset)))
#define GROUND_U32(work, offset) (*(u32*)GROUND_PTR((work), (offset)))
#define GROUND_F32(work, offset) (*(f32*)GROUND_PTR((work), (offset)))
enum
{
    SFL_GROUND_WORK_SIZE = 0x8780,
    SFL_GROUND_PANEL_OFFSET = 0x110,
    SFL_GROUND_PANEL_STRIDE = 0x200,
    SFL_GROUND_PARTICLE_OFFSET = 0xD10,
    SFL_GROUND_PARTICLE_STRIDE = 0x130,
    SFL_GROUND_TILE_OFFSET = 0x6B00,
    SFL_GROUND_TILE_STRIDE = 0x40
};





 

 
void fclDestroyMessage();


// FUN_00249240
void bpeInit(BpeWork* work)
{
    work->flags = 0;
    gBpeWork = work;
}

// FUN_00249250
void bpeShutdown(void)
{
    K_ASSERT(gBpeWork != NULL, 0x37);
    if (gBpeWork->flags & BPE_FLAG_ACTIVE)
    {
        fclDestroyMessage();
    }
    gBpeWork = NULL;
}

/* Per-flip update of the tutorial message window.
 * While flags & 1 steps the message window (nmMesWindowOpenCurrent/CurrentOpenState/CloseCurrent, strings from the
 * persona rows of work->actor / work->target and nmMesWindowSetCurrentValue(2, work->result)) through mode 0/1. */
// FUN_002492B0
void bpeUpdate(void)
{
    BpeWork* work;
    void* cursor;
    s32 mode;

    K_ASSERT(gBpeWork != NULL, 0x37);
    work = gBpeWork;
    if (!(~work->flags & 1u)) {
        cursor = bpResGetFusionSpellMessage(1);
        mode = work->mode;
        switch (mode) {
        case 0:
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(0);
                fclDestroyMessage();
                nmMesWindowOpenCurrent(cursor);
                nmMesWindowSetCurrentString(0, func_00173220(work->actor));
                nmMesWindowSetCurrentString(1, func_00173220(work->target));
                nmMesWindowSetCurrentValue(BPE_VALUE_SLOT_RESULT, work->result, ITF_MES_VAR_SKILL_NAME);
                nmMesWindowRequestCurrentMessage(0);
                work->mode = 1;
                return;
            }
            break;
        case 1:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(1);
                fclDestroyMessage();
                work->flags &= ~1u;
            }
            break;
        }
    }
}



/* Open the tutorial message for the unit (result, actor, target ids) and set its seen flag.
 * Opens the first message (hero's name) the first time (datGetFlag(0x1301) clear) else the second with the
 * actor/target/result texts, and sets the 'seen' flags datSetFlag(recipe->result + 0x12c0) and 0x1301; flags |= 1. */
// FUN_00249420
void bpeStartFusionSpellMessage(u16 result, u16 actor, u16 target)
{
    BpeWork* work;
    void* first;
    void* second;
    const DatCalcRecipeRow* recipe;
    s32 firstMessage;

    K_ASSERT(gBpeWork != NULL, 0x37);
    work = gBpeWork;
    first = bpResGetFusionSpellMessage(0);
    second = bpResGetFusionSpellMessage(1);
    firstMessage = !(datGetFlag(FLG_BTL_FUSION_SPELL_MESSAGE_SEEN) != 0);
    recipe = datCalcGetAvailableFusionSpell();
    K_ASSERT(recipe != NULL, 0x8c);
    datSetFlag(recipe->result + 0x12c0, 1);
    datSetFlag(FLG_BTL_FUSION_SPELL_MESSAGE_SEEN, 1);
    if (firstMessage) {
        fclMiscCreatePopupWindow(first);
        nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
        fclMiscShowMessage(0);
        work->mode = 0;
    } else {
        nmMesWindowOpenCurrent(second);
        nmMesWindowSetCurrentString(0, func_00173220(actor));
        nmMesWindowSetCurrentString(1, func_00173220(target));
        nmMesWindowSetCurrentValue(BPE_VALUE_SLOT_RESULT, (u16)result, ITF_MES_VAR_SKILL_NAME);
        nmMesWindowRequestCurrentMessage(0);
        work->mode = 1;
    }
    work->result = result;
    work->actor = actor;
    work->target = target;
    work->flags |= BPE_FLAG_ACTIVE;
}

// FUN_00249600
u32 bpeIsActive(void)
{
    K_ASSERT(gBpeWork != NULL, 0x37);
    return gBpeWork->flags & BPE_FLAG_ACTIVE;
}

// FUN_00249650
u32 bpeIsFusionSpellMessagePending(u32 flag)
{
    return !datGetFlag((s32)(flag & 0xffffu) + 0x12c0);
}

/* Removing this worsens sflEffIconBuild (nd110 -> nd136) - measured W161. */
// Provisional name: runev2p-bab (FORCED reachability only): patched to ret all 29 shots are identical (called at 2507); the particles are not on screen in these frames
// FUN_00249680
void sflEffIconInit(void* work)
{
    ((BpeIconWork*)work)->flags = 0;
}
/* Free the icon effect object.
 * When flags & 1 frees the icon object (FUN_004caf80/func_00474630). */
// Provisional name: 'Icon' is the tree's type word (BpeIconWork) for the 128-particle sprite cloud; the module word sfl_eff is a retail debug string; frees the object when flag 1 is set
// FUN_00249690
void sflEffIconDestroy(void* work)
{
    BpeIconWork* icon;

    icon = work;
    if (icon->flags & 1) {
        FUN_004caf80(icon->object->object.parent);
        func_00474630(icon->object);
    }
}



/* BPC panel subtask state at sBpc324 / GP -0x49CC. */
/* BPC command subtask state at DAT_007CE328 / GP -0x49C8. */













/* r2 attack run: runs once at flip 3257, with the card scene's setup. */
#pragma opt_loop_invariants on
/* Create a 128-particle tank using effect texture 1. Seed white 20-by-20 particles at random offsets of -150 to
 * 150 per axis and save the world position of camera-local (0, 0, 100) as the center. */
// Provisional name: whether the background cards are built here at all (bpTexSetQuadRotated removal hides them)
// FUN_002496E0
void sflEffIconBuild(void* work)
{
    struct Buffer {
        u8* data;
        s32 stride;
    };
    struct Vec2 {
        f32 x;
        f32 y;
    };
    struct Local {
        f32 uv[4];
        BpeVec3 world;
        u8 pad0[4];
        BpeVec3 origin;
        u8 pad1[4];
        struct Vec2 dimensions;
        struct Buffer positions;
        struct Buffer colors;
        u8 pad2[4];
        u8 white[4];
    };
    BpeIconWork* icon;
    BpeIconNode* node;
    BpeCamera* camera;
    RwTexture *texture;
    RwRaster *raster;
    void* matrix;
    BpeVec3* position;
    u8* color;
    u8* positionData;
    s32 j;
    s32 i;
    struct Local local;

    icon = (BpeIconWork*)work;
    camera = (BpeCamera*)kwlnGetMainCamera();
    icon->object = (BpeIconObject*)RpPTankAtomicCreate(0x80, 0x20080003, 0);
    func_00492d10(icon->object, func_004caf10());

    texture = mdlEffectGetTexture(1);
    raster = texture->raster;
    local.uv[0] = 1.0f / (f32)raster->width;
    local.uv[1] = 1.0f / (f32)raster->height;
    local.uv[2] = ((f32)raster->width - 1.0f) /
                  (f32)raster->width;
    local.uv[3] = ((f32)raster->height - 1.0f) /
                  (f32)raster->height;

    node = BPE_ICON_NODE(icon);
    memcpy(node->uv, local.uv, sizeof(local.uv));
    node = BPE_ICON_NODE(icon);
    node->flags |= EFF_PTANK_UPDATE_CONSTANT_UV;
    local.dimensions.x = 20.0f;
    local.dimensions.y = 20.0f;
    node = BPE_ICON_NODE(icon);
    *(struct Vec2 *)node->dimensions = local.dimensions;
    node = BPE_ICON_NODE(icon);
    node->flags |= 0x4000;
    RpMaterialSetTexture(*icon->object->chain->materials, texture);

    local.white[0] = 0xff;
    local.white[1] = 0xff;
    local.white[2] = 0xff;
    local.white[3] = 0xff;
    node = BPE_ICON_NODE(icon);
    memcpy(node->white, local.white, 0x10);
    node = BPE_ICON_NODE(icon);
    node->flags |= 0x40000;
    node = BPE_ICON_NODE(icon);
    printf("sfl_eff: max %d\n", node->maxCount);
    node = BPE_ICON_NODE(icon);
    node->flags |= 0x800000;
    BPE_ICON_NODE(icon)->activeCount = 0x80;
    BPE_ICON_NODE(icon)->vertexAlphaBlend = 1;
    BPE_ICON_NODE(icon)->srcBlend = 3;
    BPE_ICON_NODE(icon)->dstBlend = 9;
    node = BPE_ICON_NODE(icon);
    node->flags |= 0x10000000;
    func_00474640(icon->object, (void**)&local.colors.data, EFF_PTANK_DATA_COLOR, EFF_PTANK_LOCK_WRITE);
    func_00474640(icon->object, (void**)&local.positions.data, 1, EFF_PTANK_LOCK_WRITE);
    color = local.colors.data;
    for (j = 0; j < 0x80; j++) {
        color[0] = 0xff;
        color[1] = 0xff;
        color[2] = 0xff;
        color[3] = 0x80;
        color += local.colors.stride;
    }

    positionData = local.positions.data;
    for (i = 0; i < 0x80; i++) {
        u32 random;
        f32 ratio;
        f32 value;
        BpeVec3* saved;

        position = (BpeVec3*)positionData;
        random = RpRandom() & 0xfff;
        ratio = (f32)random / (f32)0xfff;
        value = ratio;
        value *= 300.0f;
        value -= 150.0f;
        saved = &icon->position[i];
        saved->x = value;
        position->x = value;
        random = RpRandom() & 0xfff;
        ratio = (f32)random / (f32)0xfff;
        value = ratio;
        value *= 300.0f;
        value -= 150.0f;
        saved->y = value;
        position->y = value;
        random = RpRandom() & 0xfff;
        ratio = (f32)random / (f32)0xfff;
        value = ratio;
        value *= 300.0f;
        value -= 150.0f;
        saved->z = value;
        position->z = value;
        positionData += local.positions.stride;
    }

    func_004747f0(icon->object);
    matrix = RwFrameGetLTM(camera->object.parent);
    local.origin.z = 100.0f;
    local.origin.x = 0.0f;
    local.origin.y = 0.0f;
    RwV3dTransformPoint(&local.world, &local.origin, matrix);
    icon->center = local.world;
    icon->flags |= 1;
}
/* measured: sflEffIconUpdate 9 -> 0 edits with opt_loop_invariants on (the file-scope `on` above applies; a preceding `off` had been turned on for it by mistake). */
// Provisional name: either it does not draw (state / bookkeeping) or the shots missed it
// FUN_00249C10
void sflEffIconUpdate(void* work)
{
    BpeVec3* position;
    u8* positionData;
    f32 deltaX;
    f32 deltaY;
    u8* color;
    f32 alpha;
    BpeIconWork* icon;
    BpeVec3 point;
    RwMatrix* cameraMatrix;
    RwFrame* frame;
    f32 deltaZ;
    BpeVec3 origin;
    BpeVec3 transformed;
    f32 distance;
    f32 py;
    f32 dz;
    BpeStream colors;
    BpeCamera* camera;
    BpeStream positions;
    s32 i;
    RwMatrix* matrix;

    icon = (BpeIconWork*)work;
    camera = (BpeCamera*)kwlnGetMainCamera();
    if ((~icon->flags & 1) != 0) {
        return;
    }
    cameraMatrix = RwFrameGetLTM(camera->object.parent);
    frame = icon->object->object.parent;
    matrix = RwMatrixCreate();
    RwMatrixInvert(matrix, cameraMatrix);

    origin.z = 100.0f;
    origin.x = 0.0f;
    origin.y = 0.0f;
    RwV3dTransformPoint(&transformed, &origin, cameraMatrix);

    deltaX = transformed.x - icon->center.x;
    deltaY = transformed.y - icon->center.y;
    deltaZ = transformed.z - icon->center.z;
    RwFrameTranslate(frame, &transformed, 0);
    func_00474640(icon->object, (void**)&colors.data, EFF_PTANK_DATA_COLOR, EFF_PTANK_LOCK_WRITE);
    func_00474640(icon->object, (void**)&positions.data, 1, EFF_PTANK_LOCK_WRITE);

    /* The strides are the RpPTank lock results of func_00474640 (BpeStream.stride, a runtime value that depends on the atomic's vertex format), so the streams are stepped as byte cursors. */
    positionData = positions.data;
    color = colors.data;
    for (i = 0; i < 0x80; i++) {
        icon->position[i].x -= deltaX;
        icon->position[i].y -= deltaY;
        icon->position[i].z -= deltaZ;
        if (icon->position[i].x < -150.0f) {
            icon->position[i].x += 300.0f;
        } else if (icon->position[i].x > 150.0f) {
            icon->position[i].x -= 300.0f;
        }
        if (icon->position[i].y < -150.0f) {
            icon->position[i].y += 300.0f;
        } else if (icon->position[i].y > 150.0f) {
            icon->position[i].y -= 300.0f;
        }
        if (icon->position[i].z < -150.0f) {
            icon->position[i].z += 300.0f;
        } else if (icon->position[i].z > 150.0f) {
            icon->position[i].z -= 300.0f;
        }
        position = (BpeVec3*)positionData;
        position->x = transformed.x + icon->position[i].x;
        position->y = transformed.y + icon->position[i].y;
        position->z = transformed.z + icon->position[i].z;
        RwV3dTransformPoint(&point, position, matrix);

        if (point.z < 100.0f) {
            if (point.z < 40.0f) {
                alpha = 0.0f;
            } else if (point.z < 100.0f) {
                alpha = (point.z - 40.0f) / 60.0f;
            } else if (point.z < 170.0f) {
                alpha = 1.0f;
            } else if (point.z < 230.0f) {
                alpha = 1.0f - (point.z - 170.0f) / 60.0f;
            } else {
                alpha = 0.0f;
            }
        } else {
            py = point.y;
            dz = point.z - 100.0f;
            distance = point.x * point.x + py * py + dz * dz;
            alpha = 0.0f;
            distance = sqrtf(distance);
            if (distance < 100.0f) {
                alpha = 1.0f;
            } else if (distance < 150.0f) {
                alpha = 1.0f - (distance - 100.0f) / 50.0f;
            }
        }

        color[0] = icon->color.r;
        color[1] = icon->color.g;
        color[2] = icon->color.b;
        color[3] = (u8)((f32)icon->color.a * alpha);
        positionData += positions.stride;
        color += colors.stride;
    }

    icon->center = transformed;
    func_004747f0(icon->object);
    RwMatrixDestroy(matrix);
}
#pragma opt_loop_invariants off



/* The Ground task owns this 0x8780-byte Social work area. */
/* 0x0023D7A0 onward is Panel: it switches to gSflPanelWork and sfl_panel.c asserts. */











// Provisional name: sets the render states and calls the object's render when flag 1 is set; 'Icon' wording | runev1 run, still open: where the effect icon appears (not in these shots)
// FUN_0024A180
void sflEffIconDraw(BpeIconWork* work)
{
    BpeIconObject* owner;

    if ((~work->flags & 1) != 0) {
        return;
    }

    {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
        owner = work->object;
        owner->render(owner);
    }
}
/* Set the colour of the icon effect.
 * icon->color = *color. */
// Provisional name: stores an RGBA colour in the effect work; 'Icon' wording
// FUN_0024A230
void sflEffIconSetColor(void* work, const SflGroundColor* color)
{
    BpeIconWork* icon = (BpeIconWork*)work;

    icon->color = *color;
}












/* Removing this loses sflGroundInitBanner (MATCH nd0 -> MISMATCH nd34) - measured W161. */


/* Removing this loses sflGroundDrawBanner (MATCH nd0 -> MISMATCH nd228), newly over-window 336/336 -> 352/336 - measured W161. */








/* Removing this loses sflGroundInitBackground (MATCH nd0 -> MISMATCH nd60) - measured W161. */
