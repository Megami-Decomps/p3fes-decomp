#include "rw/rwcore.h"
#include "Main/datAuxData.h"
#include "h_pad.h"
#include "include_asm.h"
#include "Yajima/y_misc.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/k_support.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/Field/k_fldObject.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datPersona.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "temporary.h"
#include "Graphics/Model/mdlEffect.h"
#include "Graphics/Model/mdlManager.h"
#include "Yajima/y_misc_internal.h"
#include "Yajima/y_misc_callees.h"
#include "nmQuat.h"
#include "Scene/mt_scene.h"
#include "Script/scrScriptProcess.h"
#include "h_fade.h"
#include "Kosaka/Field/k_field.h"
#include "rw/rprandom.h"
#include "Script/scrTraceCode.h"
#include "Main/g_data.h"
#include "Main/datSkill.h"
#include "uttmx.h"
#include "h_dbprt.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_battle.h"
#include "Main/Game/game_support.h"
#include "h_cdvd.h"
#include "Yajima/y_lmap.h"
#include "h_sfd_async.h"

#include "Kosaka/k_vpad.h"
#include "h_cutin.h"
#include "Yajima/y_timeLimit.h"
#include "Yajima/y_stparts.h"
#include "Main/Social/gc_res.h"
#include "Main/Social/gc_model.h"
#include "h_permixefc.h"
#include "Main/Battle/Panel/sfl_data.h"
#include "Main/admini.h"
#include "GameIds/skillIds.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
typedef struct YajimaPackedRow {
    u8 pad[0x8c0];
    YajimaVec2 value;
} __attribute__((packed)) YajimaPackedRow;
typedef struct YajimaPackedEntry {
    u8 pad[0x8d8];
    s8 counter;
    u8 pad_8d9[0xe];
    s8 delay;
} __attribute__((packed)) YajimaPackedEntry;
typedef struct YPositionWork {
    u8 pad_000[4];
    u32 resource;
    u8 pad_008[0xe6];
    s16 counter0;
    u8 pad_0f0[4];
    s16 counter1;
} YPositionWork;
char cGpffffb9ec;
u8 uGpffffb9ec;
extern f32 sinf(f32 value);
extern f32 cosf(f32 value);

/* FUSION_EXACT_PROTOS */
KwlnTask *Y_Misc_CreateLmapProcTask(s8, s8, s8, s8, s8);
void *Y_Misc_UpdateLmapModelProcTask(KwlnTask *task);
void Y_Misc_DestroyLmapModelProcTask(KwlnTask *task);
void *Y_Misc_UpdateLmapModelMoveTask(KwlnTask *task);
void Y_Misc_DestroyLmapModelMoveTask(KwlnTask *task);
KwlnTask *FUN_004264d0(KwlnTask *parent, s8 target);
void* FUN_00426590(KwlnTask* task);
void FUN_00427640(KwlnTask *task);
void Y_Misc_DestroySmapDrawProcTask(KwlnTask *task);
f32 FUN_00429ef0(f32 size, s8 slot);
f32 FUN_00429fe0(f32 size, s8 slot);
f32 FUN_0042a0d0(f32 size, const RwV3d *position);
f32 FUN_0042a180(f32 size, const RwV3d *position);
f32 FUN_0042a230(f32 size, s8 slot);
f32 FUN_0042a310(f32 size, s8 slot);
f32 FUN_0042a3f0(f32 size, const RwV3d *position);
f32 FUN_0042a4a0(f32 size, const RwV3d *position);
void FUN_0042ac60(KwlnTask *task, s32 id, s32 minorId);
void FUN_0042bc10(KwlnTask *task);
void FUN_0042cd80(KwlnTask *task);
void FUN_0042bfd0(KwlnTask *task);

/* FUSION_GLOBALS */
/* Retail pulse rates, float words 0x3da0d97c and 0x3e20d97c. */
static const f32 sPartyPulseScaleRate = 0.07853981852531433f;
static const f32 sPartyPulseShadeRate = 0.15707963705062866f;
YScrCmdState *gYScrCmdState;
u32 gSmapTask;
s8 gYLmapQuitRequest;
/* The lmap model the minimap is showing: indexes gLmapModelsB, set from the model index of the lmap work. */
static s8 sLmapModelIdx;
KwlnTask *gLmapMoveTask;
extern s8 DAT_007ce6cc;
extern s8 DAT_007ce6d0;
extern s8 DAT_007ce6d4;
MaestroBlobNode* gSmapMiniMapSprites;
extern u32 func_001ddd30(void);
extern void* Y_Misc_UpdateSmapDrawProcTask(KwlnTask* task);
extern RwTexture *gSmapTexture[9];
extern u32 FUN_003cdcd0(KwlnTask* task, u32 phase, u32 duration, u32 flags);
extern u8 FUN_003cdd80(KwlnTask* task);

extern s8 DAT_007ce6e8[3];
extern s8 DAT_007ce6c0;
extern u8 DAT_007ce6f0;
extern s16 DAT_007ce6f4;
KwlnTask* gYTimerTask;
extern Model* gLmapModelsA[];
extern Model* gLmapModelsB[];
/* Path buffers of the floor map sections: the texture file Y_Misc_RequestSmapFloorFiles requests (0x0095bee0) and the texture name
   FUN_0042ac60 reads (0x0095bfe0). */
extern char sSmapFloorFilePath[0x100];
extern char sSmapFloorTexturePath[0x100];
u32 LAB_00425aec[];
u32 FUN_00418340(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00418880(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419050(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419f20(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041a3f0(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041a900(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041aff0(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041add0(FclCmbEffWork *work, FclCmbEffCmdNode *node);
/* Prototypes for the callees of the script bindings and the combine-effect player. */
KwlnTask **FUN_00421760(void);
HCdvd *Y_Misc_GetLmapProcDataRequest(KwlnTask *task);
RwV3d FUN_004311f0(u32 x, u32 y);
void K_View_SetFov(RwCamera *camera, f32 fov);
f32 K_View_GetFov(RwCamera *camera);
void *FUN_004f1ed0(FclCmbEffVertex *vertices, u32 count, RwMatrix *ltm, u32 flags);
/* Four arguments at this call site (retail sets a0-a3 and leaves a4/a5 untouched); the
   definition (fclShopMisc.c) has six, so this is an unprototyped call. */
void fclDrawPackSprite();
void FUN_00456410();
s8 Y_Misc_RequestSmapFloorFiles(KwlnTask *task, s32 major, s32 minor);
void FUN_0042b050(KwlnTask *task);
void FUN_0042b540(KwlnTask *task);
void FUN_0042ba50(KwlnTask *task);
void FUN_0042bd80(KwlnTask *task);
void FUN_0042c0a0(KwlnTask *task, s8 slot, s16 column, s16 row, s32 x, s32 y);
void FUN_0042cfc0(KwlnTask *task, s16 column, s16 row, s32 x, s32 y);
void FUN_0042dd90(KwlnTask *task, s16 column, s16 row, s32 x, s32 y);
void FUN_0042ea60(KwlnTask *task, s16 column, s16 row, s32 x, s32 y);
void FUN_0042f440(KwlnTask *task, s16 column, s16 row, s32 x, s32 y);
s32 FUN_00530da0(f32 value);
/* FUSION_PROTOS */
#include "sce/eeregs.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "h_snd.h"
#include "Main/Social/sfl_result.h"

/* FldEvent_HasLineOfSight, K_FldFrame_AddMovePoint and func_001b0020 take a `const RwV3d*` (k_event.h, k_fldFrame.h); every call here passes the address of
 * the position (a by-value view of the position, which this unit once carried, compiles to the same bytes: no block-scope
 * declarations are needed). */


static float sCombineSpinAngle; // 007cda68. Spin of the panel sprites of the fusion effect (kind 0x40), in degrees
extern f32 pscModelPanelScale(const f32 *value,f32 scale);

void *Y_Misc_UpdateFclCmbEffCalcTask(KwlnTask *task);
void *Y_Misc_UpdateFclCmbEffDrawTask(KwlnTask *task);
void *Y_Misc_UpdateFclCmbEffDraw3DTask(KwlnTask *task);
void *Y_Misc_UpdateFclCmbEffDraw2DLowTask(KwlnTask *task);
void *Y_Misc_UpdateFclCmbEffDrawSpTask(KwlnTask *task);
void Y_Misc_DestroyFclCmbEffCalcTask(KwlnTask *task);
NmlistNode *FUN_004176f0(FclCmbEffWork *work, s16 id, const char *path);
u32 FUN_004177e0(FclCmbEffWork *work);
u32 FUN_004178c0(FclCmbEffWork *work);
FclCmbEffPool *FUN_00418030(void);
void FUN_004180a0(FclCmbEffPool *pool);
FclCmbEffItem *FUN_004180e0(FclCmbEffPool *pool, s16 id);
s32 FUN_00418130(NmlistManager *manager, NmlistNode *node);
s32 FUN_00418230(NmlistManager *manager, NmlistNode *node);
u32 FUN_00418390(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00418c10(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00418c70(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_004195f0(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419730(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419790(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419a30(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419a70(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419b00(FclCmbEffWork *work);
u32 FUN_00419b20(FclCmbEffWork *work);
u32 FUN_00419b40(FclCmbEffWork *work);
u32 FUN_00419b80(FclCmbEffWork *work);
u32 FUN_00419c10(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041a2c0(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041a310(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041ae20(FclCmbEffWork *work);
u32 FUN_0041b530(FclCmbEffWork *work);
void FUN_0041b550(FclCmbEffWork *work);
u32 FUN_0041b5c0(FclCmbEffWork *work,const FclCmbEffScript *script);
u32 FUN_0041b810(FclCmbEffWork *work);
u32 FUN_0041b950(FclCmbEffWork *work);
u32 FUN_0041ba60(FclCmbEffWork *work);
u32 FUN_0041baf0(FclCmbEffWork *work);
FclCmbEffMesh *FUN_0041bc90(const RwV3d *positions, const RwV2d *texCoords, const u8 *colors, s32 count, RwTexture *texture);
RwTexture *FUN_0041be50(FclCmbEffMesh *mesh);
void FUN_0041beb0(FclCmbEffMesh *mesh, const RwV3d *translation, RwOpCombineType combineOp);
void FUN_0041bee0(FclCmbEffMesh *mesh, const RwMatrix *transform, RwOpCombineType combineOp);
void FUN_0041bf10(FclCmbEffMesh *mesh, u32 rgba);
void FUN_0041bf80(FclCmbEffMesh *mesh);
typedef struct YCombineModes {
    RwOpCombineType mode[3];
} YCombineModes;

/* Retail table at 0x006b2e38: three little-endian words, 0, 1, 2. */
static const YCombineModes sFusionPositionCombineModes __attribute__((aligned(4))) = {
    { rwCOMBINEREPLACE, rwCOMBINEPRECONCAT, rwCOMBINEPOSTCONCAT }
};
static const RwV3d sFusionModelPosition = {0.0f, 0.0f, 500.0f};
static const RwV3d sFusionModelAxis = {0.0f, 1.0f, 0.0f};
static const RwV3d sFusionPanelTiltAxis = {1.0f, 0.0f, 0.0f};
static const RwV3d sFusionPanelYawAxis = {0.0f, 1.0f, 0.0f};
extern const RwV3d sFusionPanelSpinAxis;
f32 DAT_007cda6c;
extern FclCmbEffScript DAT_006b2aa0[];
u32 LAB_00417fb0[];
u32 LAB_0041b798[];

/* declarations hoisted from between function bodies */
extern f32 sqrtf(f32 value);
extern char DAT_006b45e0[];
extern char DAT_006b44f0[];
extern void sdkSndStartStream(int, int, int, int);

extern u8 FUN_0016c470(s16 id);

extern void K_FldDungeon_GetCellMarkerPos(void *, u16, u16);









extern u8 FUN_0016c470(s16 id);

void FUN_00456410();
void FUN_00456410();
// FUN_00417160
KwlnTask *FUN_00417160(const FclCombineSummary *init)
{
    KwlnTask *task;
    FclCmbEffWork *work;

    work = RwMalloc(sizeof(FclCmbEffWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        K_Assert("fclCombineEffect.c", 0x215);
    }
    memset(work, 0, sizeof(FclCmbEffWork));
    memcpy(&work->init, init, sizeof(FclCombineSummary));
    work->pool = FUN_00418030();
    work->cameraFrame = (RwFrame *)kwlnGetMainCamera()->object.object.parent;
    work->queue = nmListAllocContext(0, NULL, NULL, NULL);
    task = kwlnTaskCreate(NULL, "fclCmbEffCalc", 10, Y_Misc_UpdateFclCmbEffCalcTask, Y_Misc_DestroyFclCmbEffCalcTask, work);
    work->drawTask = kwlnTaskCreate(task, "fclCmbEffDraw", 0x18a6, Y_Misc_UpdateFclCmbEffDrawTask, NULL, work);
    work->draw3DTask = kwlnTaskCreate(task, "fclCmbEffDraw3D", 0x83d, Y_Misc_UpdateFclCmbEffDraw3DTask, NULL, work);
    work->draw2DLowTask = kwlnTaskCreate(task, "fclCmbEffDraw2DLow", 0x106f, Y_Misc_UpdateFclCmbEffDraw2DLowTask, NULL, work);
    work->drawSPTask = kwlnTaskCreate(task, "fclCmbEffDrawSP", 0x147a, Y_Misc_UpdateFclCmbEffDrawSpTask, NULL, work);
    work->sceneHandle = psModelCreateTask(task, 0);
    work->flags |= 2;
    return task;
}

// FUN_00417330
u32 FUN_00417330(KwlnTask *task, u32 scriptId)
{
    FclCmbEffWork *work;
    NmlistNode *node;

    work = kwlnTaskGetWorkData(task);
    node = nmListAppendNewNode(work->queue, work->queue->list.count + 1, 4);
    *(u32 *)node->data = scriptId;
    return 1;
}

// FUN_00417380
u32 FUN_00417380(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & 4) != 0 || (work->flags & 2) != 0 || FUN_0041b530(work) != 0) {
        return 1;
    }
    return 0;
}

// FUN_004173E0
u32 FUN_004173e0(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    return work->sceneHandle;
}

// FUN_00417410
void *Y_Misc_UpdateFclCmbEffCalcTask(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->state = 1;
        FUN_004177e0(work);
    case 1:
        if (FUN_004178c0(work) == 0) {
            break;
        }
        work->state = 2;
        work->flags &= ~2;
    case 2:
        if (FUN_0041b530(work) == 0) {
            break;
        }
        work->state = 3;
    case 3:
        FUN_0041b550(work);
        work->state = 4;
        work->flags |= 4;
        work->flags |= 1;
    case 4:
        if (FUN_0041b5c0(work, work->script) != 0) {
            work->state = 2;
            work->flags &= ~4;
        }
        break;
    default:
        break;
    }
    return NULL;
}

// FUN_00417540
void *Y_Misc_UpdateFclCmbEffDrawTask(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & 1) == 0) {
        return NULL;
    }
    FUN_0041b810(work);
    return NULL;
}

// FUN_00417590
void *Y_Misc_UpdateFclCmbEffDraw3DTask(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & 1) == 0) {
        return NULL;
    }
    FUN_0041b950(work);
    return NULL;
}

// FUN_004175E0
void *Y_Misc_UpdateFclCmbEffDraw2DLowTask(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & 1) == 0) {
        return NULL;
    }
    FUN_0041ba60(work);
    return NULL;
}

// FUN_00417630
void *Y_Misc_UpdateFclCmbEffDrawSpTask(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & 1) == 0) {
        return NULL;
    }
    FUN_0041baf0(work);
    return NULL;
}

// FUN_00417680
void Y_Misc_DestroyFclCmbEffCalcTask(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    if (work->load != NULL) {
        nmListDestroyContext(work->load->requests);
    }
    FUN_004180a0(work->pool);
    nmListDestroyContext(work->queue);
    RwFree(work);
}

// FUN_004176F0
NmlistNode *FUN_004176f0(FclCmbEffWork *work, s16 id, const char *path)
{
    NmlistManager *requests;
    NmlistNode *node;
    FclCmbEffRequest *request;
    u32 len;

    len = 0;
    if (path != NULL) {
        len = strlen(path);
    }
    if (work == NULL || work->load == NULL || work->load->requests == NULL) {
        K_Assert("fclCombineEffect.c", 0x2cd);
    }
    requests = work->load->requests;
    node = nmListAppendNewNode(requests, requests->list.count + 1, len + 9);
    request = node->data;
    request->key.id = id;
    if (len != 0) {
        request->path = request->pathBuf;
        memcpy(request->pathBuf, path, len & 0xffff);
    } else {
        request->path = NULL;
    }
    return node;
}

// FUN_004177E0
u32 FUN_004177e0(FclCmbEffWork *work)
{
    /* The files of the fusion effect, by effect id.  A local initialiser: retail copies the sixteen entries from
     * 0x006B2CF0 with a two-word loop (0x00417804); a struct-typed extern copied by assignment uses lq/sq. */
    FclCmbEffLoadEntry files[16] = {
        { 3, "facility/effect/card_b.RMD" },
        { 2, "facility/effect/mahoujin.tmx" },
        { 0x340, NULL },
        { 5, NULL },
        { 0x106, NULL },
        { 1, "facility/effect/GAT01_01.EPL" },
        { 0x101, "facility/effect/GAT02_01.EPL" },
        { 0x201, "facility/effect/GAT03_01.EPL" },
        { 0x701, "facility/effect/GAT_PER.EPL" },
        { 0x501, "facility/effect/GAT07_01.EPL" },
        { 0x601, "facility/effect/GAT09_01.EPL" },
        { 0x801, "facility/effect/GL02.EPL" },
        { 0x901, "facility/effect/GL03.EPL" },
        { 0xa01, "facility/effect/GL04.EPL" },
        { 0xb01, "facility/effect/GL05.EPL" },
        { 0xc01, "facility/effect/GL06.EPL" },
    };
    FclCmbEffLoadEntry *file;
    NmlistManager *requests;
    FclCmbEffLoad *load;
    u32 i;

    requests = nmListAllocContext(sizeof(FclCmbEffLoad), NULL, NULL, NULL);
    load = requests->data;
    load->phase = 0;
    load->requests = requests;
    work->load = load;
    for (i = 0; i < 16; i++) {
        file = &files[i];
        FUN_004176f0(work, file->id, file->path);
    }
    FUN_004180e0(work->pool, 0x40);
    return 0;
}

extern void func_00209f00(void *panel);
extern void func_0020c590(void *panel, s32 id);
extern void func_0020cc80(void *panel, const f32 *value);
extern void func_0020d630(void *panel, const RwV3d *scale);
extern void sflResSetCameraFrame(void *panel, RwFrame *frame);
extern u32 gcResHasPendingRequests(void);
extern void gcResRequestPersonaCardTexture(u16 id);
extern void psModelSetPersona(u32 object, u32 value);
extern u32 func_003cdc80(u32 object);
/* measured: FUN_004178C0 nd ~2 -> 0 with opt_loop_invariants on (the index-first addu of the panel id loops flips to base-first). */
#pragma push
#pragma opt_loop_invariants on
// FUN_004178C0
u32 FUN_004178c0(FclCmbEffWork *work)
{
    FclCmbEffLoad *load;
    FclCmbEffRequest *request;
    FclCmbEffItem *item;
    NmlistNode *node;
    s32 finished;
    s32 i;
    u32 fileSize;
    u32 ready;

    load = work->load;
    finished = 0;
    node = load->requests->list.cursor;
    request = node->data;
    switch (load->phase) {
    case 0:
        switch (request->key.kind) {
        case 1:
            load->fileData = H_Cdvd_CacheFindFile(request->path, &fileSize);
            finished = 1;
            break;
        case 2:
            load->fileData = H_Cdvd_CacheFindFile(request->path, &fileSize);
            break;
        case 3:
            if (request->path == NULL) {
                K_Assert("fclCombineEffect.c", 0x324);
            }
            load->fileData = H_Cdvd_CacheFindFile(request->path, &fileSize);
            load->fileSize = fileSize;
            break;
        case 0x40:
            if (request->key.sub == 3) {
                psModelSetPersona(work->sceneHandle, work->init.resultPersonaId);
            }
            break;
        case 5:
            gcResInit(FUN_004180e0(work->pool, request->key.id)->object);
            load->fileData = H_Cdvd_CacheFindFile("card/gc_basic.bin", &fileSize);
            finished = 1;
            break;
        case 6:
            for (i = 0; i < work->init.spread + 2; i++) {
                gcResRequestPersonaCardTexture(work->init.ingredientIds[i]);
            }
            break;
        }
        load->phase = 1;
    case 1:
        switch (request->key.kind) {
        case 1:
            if (finished == 0 && H_Cdvd_IsFileLoaded(load->file) == 0) {
                break;
            }
            if (load->file != NULL) {
                load->fileData = load->file->fileMemory;
            }
            item = FUN_004180e0(work->pool, request->key.id);
            item->object = FUN_0034fcd0(load->fileData);
            item->flags |= 2;
            if (load->file != NULL) {
                H_Cdvd_Destroy(load->file);
            }
            load->file = NULL;
            finished = 1;
            {
                s32 endFrames[13] = { 40, 0, 68, 0, 100, 70, 190, 0, 60, 60, 60, 60, 60 };

                item->endFrame = endFrames[request->key.sub];
            }
            break;
        case 2:
            if (load->fileData == NULL && finished == 0 && H_Cdvd_IsFileLoaded(load->file) == 0) {
                break;
            }
            if (load->file != NULL) {
                load->fileData = load->file->fileMemory;
            }
            if (load->stream == NULL) {
                load->stream = func_0010c1a0(0, request->path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "fclCombineEffect.c", 0x361);
            }
            {
                RwV3d positions[4] = { { -212.0f, 212.0f, 0.0f }, { 212.0f, 212.0f, 0.0f }, { -212.0f, -212.0f, 0.0f }, { 212.0f, -212.0f, 0.0f } };
                RwV2d texCoords[4] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f } };
                u8 colors[16] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
                RwTexture *texture;

                texture = func_0010c3a0(load->stream, &ready, NULL);
                if (ready != 0) {
                    item = FUN_004180e0(work->pool, request->key.id);
                    item->object = FUN_0041bc90(positions, texCoords, colors, 4, texture);
                    ((FclCmbEffMesh *)item->object)->flags |= 1;
                    item->flags |= 0x10;
                    load->stream = NULL;
                    if (load->file != NULL) {
                        H_Cdvd_Destroy(load->file);
                    }
                    load->file = NULL;
                    finished = 1;
                }
            }
            break;
        case 3:
            if ((load->model != NULL || (load->model = mdlCreateFromRmdMemory(0xb, 0x101, load->fileData, load->fileSize, 0)) != NULL) &&
                mdlStreamRead(load->model) != 0) {
                item = FUN_004180e0(work->pool, request->key.id);
                item->object = load->model;
                item->flags |= 4;
                if (load->file != NULL) {
                    H_Cdvd_Destroy(load->file);
                }
                load->file = NULL;
                finished = 1;
                load->model = NULL;
            }
            break;
        case 0x40:
            if (request->key.sub == 3 && func_003cdc80(work->sceneHandle) != 0) {
                finished = 1;
            }
            break;
        case 5:
            gcResUpdate();
            if (finished != 0 || H_Cdvd_IsFileLoaded(load->file) != 0) {
                if (load->file != NULL) {
                    load->fileData = load->file->fileMemory;
                }
                func_0021b4a0(load->fileData);
                if (load->file != NULL) {
                    H_Cdvd_Destroy(load->file);
                }
                load->file = NULL;
                finished = 1;
            }
            break;
        case 6:
            gcResUpdate();
            if (gcResHasPendingRequests() == 0) {
                item = FUN_004180e0(work->pool, 4);
                ((FclCmbEffPanelSet *)item->object)->count = work->init.spread + 2;
                for (i = 0; i < work->init.spread + 2; i++) {
                    RwV3d scale = { 13.0f, 13.0f, 13.0f };
                    f32 depth = DAT_007cda6c;
                    FclCmbEffItem *panel;

                    panel = FUN_004180e0(work->pool, (s16)(((i & 0xff) << 8) | 6));
                    panel->flags |= 0x10;
                    ((FclCmbEffPanelSet *)item->object)->panel[i] = panel;
                    func_00209f00(panel->object);
                    func_0020c590(panel->object, work->init.ingredientIds[i]);
                    func_0020cc80(panel->object, &depth);
                    func_0020d630(panel->object, &scale);
                    sflResSetCameraFrame(panel->object, work->cameraFrame);
                }
                finished = 1;
            }
            break;
        }
        if (finished != 0) {
            if (nmListRemoveAndFreeNode(load->requests, &load->requests->list, node) != NULL) {
                load->phase = 0;
            } else {
                nmListDestroyContext(load->requests);
                work->load = NULL;
                return 1;
            }
        }
        break;
    default:
        break;
    }
    return 0;
}
#pragma pop

// FUN_00418030
FclCmbEffPool *FUN_00418030(void)
{
    NmlistManager *manager;
    FclCmbEffPool *pool;

    manager = nmListAllocContext(sizeof(FclCmbEffPool), FUN_00418130, FUN_00418230, NULL);
    pool = manager->data;
    pool->self = manager;
    pool->cmds = nmListAllocContext(0, NULL, NULL, NULL);
    return pool;
}

// FUN_004180A0
void FUN_004180a0(FclCmbEffPool *pool)
{
    nmListDestroyContext(pool->self);
    nmListDestroyContext(pool->cmds);
}

// FUN_004180E0
FclCmbEffItem *FUN_004180e0(FclCmbEffPool *pool, s16 id)
{
    NmlistNode *node;
    FclCmbEffItem *item;

    node = nmListAppendNewNode(pool->self, id, sizeof(FclCmbEffItem));
    item = node->data;
    item->key.id = id;
    return item;
}

// FUN_00418130
s32 FUN_00418130(NmlistManager *manager, NmlistNode *node)
{
    FclCmbEffItem *item;
    void *object;

    item = node->data;
    switch (node->kind) {
    case 4:
        object = RwMalloc(0x20, rwMEMHINTDUR_GLOBAL);
        item->object = object;
        memset(object, 0, 0x20);
        break;
    case 5:
        object = RwMalloc(0x2730, rwMEMHINTDUR_GLOBAL);
        item->object = object;
        memset(object, 0, 0x2730);
        break;
    case 6:
        object = RwMalloc(0xfa8, rwMEMHINTDUR_GLOBAL);
        item->object = object;
        memset(object, 0, 0xfa8);
        break;
    }
    return 0;
}

// FUN_00418230
s32 FUN_00418230(NmlistManager *manager, NmlistNode *node)
{
    FclCmbEffItem *item;
    void *texture;

    item = node->data;
    switch (node->kind) {
    case 1:
        FUN_0034fcf0(item->object);
        break;
    case 2:
        texture = FUN_0041be50(item->object);
        if (texture != NULL) {
            RwTextureDestroy(texture);
        }
        break;
    case 3:
        mdlDestroy(item->object);
        break;
    case 4:
        RwFree(item->object);
        break;
    case 5:
        func_0021a1b0();
        RwFree(item->object);
        break;
    case 6:
        func_0020ac80(item->object);
        RwFree(item->object);
        break;
    case 7:
    case 8:
        break;
    }
    return 0;
}

// FUN_00418340
u32 FUN_00418340(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item;
    FclCmbEffCmd *cmd;

    item = node->item;
    cmd = node->cmd;
    item->flags |= (s16)cmd->arg0;
    item->flags &= (s16)~cmd->arg1;
    return 1;
}

// FUN_00418390
u32 FUN_00418390(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item;
    FclCmbEffCmd *cmd;
    s32 alpha;
    s32 frame;

    item = node->item;
    cmd = node->cmd;
    switch (cmd->key.kind) {
    case 1:
        FUN_0034fd10(item->object);
        break;
    case 2:
        if ((cmd->arg0 & 0x200) != 0) {
            alpha = node->frame * 255 / cmd->duration;
            FUN_0041bf10(item->object, alpha | 0xffffff00);
        }
        break;
    case 0x40:
        if (cmd->key.sub == 3) {
            if ((cmd->arg0 & 1) != 0) {
                FUN_003cde00(work->sceneHandle, 1);
            } else if ((cmd->arg1 & 1) != 0) {
                FUN_003cde70(work->sceneHandle, 1);
            }
        }
        break;
    }
    item->flags |= (s16)cmd->arg0;
    item->flags &= (s16)~cmd->arg1;
    frame = work->pool->frame - cmd->startFrame;
    node->frame = frame;
    return cmd->duration <= frame;
}

// FUN_00418510
u32 func_00418510(FclCmbEffWork* work, FclCmbEffCmdNode* node)
{
    FclCmbEffItem* item;
    FclCmbEffCmd* command;
    RwFrame* frame;
    RwV3d position;
    RwV3d direction;
    YCombineModes modes;
    f32 screen[2];
    RwMatrix inverse;
    s32 time;

    item = node->item;
    command = node->cmd;
    frame = work->cameraFrame;
    modes = sFusionPositionCombineModes;
    position.x = (f32)(command->arg0 / 0xffff);
    position.y = (f32)(command->arg1 / 0xffff);
    position.z = (f32)(command->arg2 / 0xffff);
    if (command->flags & 4) {
        RwCamera* camera = kwlnGetMainCamera();
        const RwMatrix* cameraMatrix;
        f32 depth;
        direction.x = -(position.x - 320.0f) * camera->viewWindow.x / 320.0f;
        direction.y = -(position.y - 224.0f) * camera->viewWindow.y / 224.0f;
        direction.z = 1.0f;
        RwV3dNormalize(&direction, &direction);
        cameraMatrix = &work->cameraFrame->modelling;
        RwMatrixInvert(&inverse, cameraMatrix);
        RwV3dTransformVector(&direction, &direction, &inverse);
        depth = position.z;
        direction.x *= depth;
        direction.y *= depth;
        direction.z *= depth;
        position.x = cameraMatrix->pos.x + direction.x;
        position.y = cameraMatrix->pos.y + direction.y;
        position.z = cameraMatrix->pos.z + direction.z;
    }
    switch (command->key.kind) {
    case 1:
        mdlEffectSetChildPositionVec(item->object, &position.x);
        break;
    case 2:
        FUN_0041beb0(item->object, &position, modes.mode[command->flags & 3]);
        break;
    case 3:
        mdlTranslate(item->object, &position, modes.mode[command->flags & 3]);
        break;
    case 6:
        {
            f32 scale;
            screen[0] = (f32)(command->arg0 / 0xffff);
            screen[1] = (f32)(command->arg1 / 0xffff);
            scale = (f32)(command->arg2 / 0xffff);
            scale = pscModelPanelScale(item->object, scale);
            pscModelScreenPos((s32)item->object, screen, scale, &position);
            sflResSetSpritePosition(item->object, &position.x);
        }
        break;
    case 0x40:
        switch (command->key.sub) {
        case 1:
            RwFrameTranslate(frame, &position, modes.mode[command->flags & 3]);
            break;
        case 2:
            break;
        }
        break;
    }
    time = ++node->frame;
    return time >= command->duration;
}

// FUN_00418880
u32 FUN_00418880(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item = node->item;
    FclCmbEffCmd *cmd = node->cmd;
    RwFrame *frame = work->cameraFrame;
    RwV3d axis;
    RwOpCombineType modes[3] = { rwCOMBINEREPLACE, rwCOMBINEPRECONCAT, rwCOMBINEPOSTCONCAT };
    RwMatrix matrix;
    RwMatrix quatMatrix;

    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    RwMatrixRotate(&matrix, &axis, (f32)(cmd->arg0 / 0xffff), rwCOMBINEREPLACE);
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    RwMatrixRotate(&matrix, &axis, (f32)(cmd->arg1 / 0xffff), rwCOMBINEPOSTCONCAT);
    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    RwMatrixRotate(&matrix, &axis, (f32)(cmd->arg2 / 0xffff), rwCOMBINEPOSTCONCAT);
    switch (cmd->key.kind) {
    case 1:
        mdlEffectSetEulerRotation(item->object, (f32)(cmd->arg0 / 0xffff), (f32)(cmd->arg1 / 0xffff), (f32)(cmd->arg2 / 0xffff));
        break;
    case 2:
        FUN_0041bee0(item->object, &matrix, modes[cmd->flags & 3]);
        break;
    case 3:
        mdl00318a70(item->object, &matrix, modes[cmd->flags & 3]);
        break;
    case 6:
        /* retail reloads the panel's object around the call: no cached sprite pointer */
        RtQuatConvertToMatrix(&((FclCmbEffSprite *)item->object)->rotation, &quatMatrix);
        RwMatrixTransform(&quatMatrix, &matrix, modes[cmd->flags & 3]);
        RtQuatConvertFromMatrix(&((FclCmbEffSprite *)item->object)->rotation, &quatMatrix);
        break;
    case 0x40:
        switch (cmd->key.sub) {
        case 1:
            RwFrameTransform(frame, &matrix, modes[cmd->flags & 3]);
            break;
        case 2:
            break;
        }
        break;
    }
    return 1;
}

// FUN_00418C10
u32 FUN_00418c10(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    K_View_SetFov(kwlnGetMainCamera(), (f32)(node->cmd->arg0 / 0xffff));
    return 1;
}

// FUN_00418C70
u32 FUN_00418c70(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffCmd *cmd;
    FclCmbEffItem *item;
    RwFrame *frame;
    RwMatrix matrix;
    f32 position[3];
    f32 screen[2];
    f32 base;
    f32 wave;
    f32 scale;
    f32 delta;

    item = node->item;
    cmd = node->cmd;
    frame = work->cameraFrame;
    if (node->frame == 0) {
        switch (cmd->key.kind) {
        case 1:
        case 2:
        case 3:
            break;
        case 6:
            sflResGetSpritePosition(item->object, (f32 *)&node->base);
            break;
        case 0x40:
            switch (cmd->key.sub) {
            case 1:
                node->base = frame->modelling.pos;
                break;
            case 2:
                break;
            }
            break;
        }
    }
    base = node->base.x;
    wave = 1.0f + sinf(-1.5707964f + (gPI2 * (f32)node->frame) / (f32)cmd->duration);
    delta = (base + (f32)(cmd->arg0 / 0xffff)) - base;
    position[0] = base + (delta * wave) / 2.0f;
    base = node->base.y;
    wave = 1.0f + sinf(-1.5707964f + (gPI2 * (f32)node->frame) / (f32)cmd->duration);
    delta = (base + (f32)(cmd->arg1 / 0xffff)) - base;
    position[1] = base + (delta * wave) / 2.0f;
    base = node->base.z;
    wave = 1.0f + sinf(-1.5707964f + (gPI2 * (f32)node->frame) / (f32)cmd->duration);
    delta = (base + (f32)(cmd->arg2 / 0xffff)) - base;
    position[2] = base + (delta * wave) / 2.0f;
    switch (cmd->key.kind) {
    case 1:
    case 2:
    case 3:
        break;
    case 6:
        screen[0] = (f32)(cmd->arg0 / 0xffff);
        screen[1] = (f32)(cmd->arg1 / 0xffff);
        scale = (f32)(cmd->arg2 / 0xffff);
        scale = pscModelPanelScale(item->object, scale);
        pscModelScreenPos((s32)item->object, screen, scale, position);
        sflResSetSpritePosition(item->object, position);
        break;
    case 0x40:
        switch (cmd->key.sub) {
        case 1:
            matrix = frame->modelling;
            matrix.pos = *(RwV3d *)position;
            RwFrameTransform(frame, &matrix, 0);
            break;
        case 2:
            break;
        }
        break;
    }
    return cmd->duration <= ++node->frame;
}

// FUN_00419050
u32 FUN_00419050(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item = node->item;
    FclCmbEffCmd *cmd = node->cmd;
    RwFrame *frame = work->cameraFrame;
    RwV3d axis;
    RwOpCombineType modes[3] = { rwCOMBINEREPLACE, rwCOMBINEPRECONCAT, rwCOMBINEPOSTCONCAT };
    RwMatrix matrix;
    RwMatrix start;
    RtQuat startQuat;
    RtQuat targetQuat;
    RtQuat blended;
    RtQuat from;
    RtQuat to;
    RtQuat slerped;

    if (node->frame == 0) {
        switch (cmd->key.kind) {
        case 1:
        case 2:
        case 3:
            break;
        case 6:
            RtQuatConvertToMatrix(&((FclCmbEffSprite *)item->object)->rotation, &matrix);
            node->matrix = matrix;
            break;
        case 0x40:
            switch (cmd->key.sub) {
            case 1:
                node->matrix = frame->modelling;
                break;
            case 2:
                break;
            }
            break;
        }
    }
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    RwMatrixRotate(&matrix, &axis, (f32)(cmd->arg0 / 0xffff), rwCOMBINEREPLACE);
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    RwMatrixRotate(&matrix, &axis, (f32)(cmd->arg1 / 0xffff), rwCOMBINEPOSTCONCAT);
    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    RwMatrixRotate(&matrix, &axis, (f32)(cmd->arg2 / 0xffff), rwCOMBINEPOSTCONCAT);
    start = node->matrix;
    RwMatrixTransform(&start, &matrix, modes[cmd->flags & 3]);
    RtQuatConvertFromMatrix(&targetQuat, &start);
    RtQuatConvertFromMatrix(&startQuat, &node->matrix);
    /* retail snapshots both quaternions into scratch slots (memcpy calls) around the slerp */
    memcpy(&from, &startQuat, sizeof(RtQuat));
    memcpy(&to, &targetQuat, sizeof(RtQuat));
    FUN_003c7070(&slerped, &from, &to,
                 (1.0f + sinf(-1.57079633f + (3.14159265f * (f32)node->frame) / (f32)cmd->duration)) / 2.0f);
    memcpy(&blended, &slerped, sizeof(RtQuat));
    switch (cmd->key.kind) {
    case 1:
    case 2:
    case 3:
        break;
    case 6:
        ((FclCmbEffSprite *)item->object)->rotation = blended;
        break;
    case 0x40:
        switch (cmd->key.sub) {
        case 1:
            RtQuatConvertToMatrix(&blended, &matrix);
            RwMatrixTranslate(&matrix, &frame->modelling.pos, rwCOMBINEPOSTCONCAT);
            RwFrameTransform(frame, &matrix, rwCOMBINEREPLACE);
            break;
        case 2:
            break;
        }
        break;
    }
    node->frame++;
    return node->frame >= cmd->duration;
}

// FUN_004195F0
u32 FUN_004195f0(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item;
    FclCmbEffCmd *cmd;
    ResrcModelChar *res;

    item = node->item;
    cmd = node->cmd;
    switch (cmd->key.kind) {
    case 0x40:
        switch (cmd->key.sub) {
        case 1:
            break;
        case 2:
            res = (ResrcModelChar *)MT_Scene_GetRes(RESRC_MAKE_TYPEID(cmd->arg0, RESRC_TYPE_MODELNPC));
            if (res != NULL) {
                mdlAnimSet(res->mdl, 0, (s16)(cmd->arg0 >> 16), cmd->arg1 & 0xffff, cmd->arg1 >> 16 & 0xffff);
            }
            break;
        case 3: {
            s16 phase = cmd->arg0 >> 16;
            u16 duration = (u16)cmd->arg1;
            u16 flags = (u16)(cmd->arg1 >> 16);
            FUN_003cdcd0((KwlnTask*)work->sceneHandle, phase, duration, flags);
            break;
        }
        }
        break;
    case 3:
        mdlAnimSet(item->object, 0, (s16)(cmd->arg0 >> 16), cmd->arg1 & 0xffff, cmd->arg1 >> 16 & 0xffff);
        break;
    }
    return 1;
}

// FUN_00419730
u32 FUN_00419730(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffCmd *cmd;
    u16 resTypeId;

    cmd = node->cmd;
    if ((cmd->arg0 & 0xffff) != 0xffff) {
        resTypeId = RESRC_MAKE_TYPEID(cmd->arg0, RESRC_TYPE_MODELNPC);
    } else {
        resTypeId = RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR);
    }
    func_003bb010(resTypeId, (u8)cmd->arg2);
    return 1;
}

// FUN_00419790
u32 FUN_00419790(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item;
    u32 fusionId;
    RwMatrix *cameraMatrix;
    RwMatrix matrix;
    RwV3d position;
    RwV3d axis;
    RwV3d scale;

    item = node->item;
    fusionId = work->init.resultPersonaId;
    position = sFusionModelPosition;
    axis = sFusionModelAxis;
    cameraMatrix = &((RwFrame *)kwlnGetMainCamera()->object.object.parent)->modelling;
    scale.x = scale.y = scale.z = datPsModelGetScale(0, fusionId);
    position.x += datPsModelGetOffsetX(0, fusionId);
    position.y += datPsModelGetOffsetY(0, fusionId);
    position.z += datPsModelGetOffsetZ(0, fusionId);
    RwMatrixRotate(&matrix, &axis, 180.0f, 0);
    RwMatrixTranslate(&matrix, &position, 2);
    RwMatrixMultiply(&matrix, &matrix, cameraMatrix);
    mdl00318a70(item->object, &matrix, 0);
    mdlScale(item->object, &scale, 1);
    return 1;
}

// measured: FUN_004198f0 nd 11 -> 0 with loop invariants enabled.
#pragma push
#pragma opt_loop_invariants on
// FUN_004198F0
u32 FUN_004198f0(FclCmbEffWork* work, FclCmbEffCmdNode* node)
{
    u32 fusionId = work->init.resultPersonaId;

    if (node->frame == 0) {
        f32 start = datPsModelGetStartAnimation(0, fusionId);
        FUN_003cdcd0((KwlnTask*)work->sceneHandle, (s16)(s32)start, 0, 0);
    }

    if (FUN_003cdd80((KwlnTask*)work->sceneHandle)) {
        u16 skipReset[] = {1, 11, 21, 45, 52, 57, 97, 107, 113, 141, 143, 163, 169};
        u32 i;
        for (i = 0; i < 13; i++) {
            if ((u16)fusionId == skipReset[i]) {
                return 1;
            }
        }
        FUN_003cdcd0((KwlnTask*)work->sceneHandle, 0, 30, 1);
        return 1;
    }
    node->frame++;
    return 0;
}
#pragma pop

// FUN_00419A30
u32 FUN_00419a30(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffCmd *cmd;

    cmd = node->cmd;
    sdkSndStartStream(1, cmd->arg0Lo, cmd->arg1Lo, cmd->arg2Lo);
    return 1;
}

// FUN_00419A70
u32 FUN_00419a70(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffCmd *cmd;
    u32 color;

    cmd = node->cmd;
    if (cmd->arg0 != 0) {
        H_Fade_FadeOut();
    } else {
        H_Fade_FadeIn();
    }
    color = cmd->flags;
    H_Fade_SetCustomColor(color >> 24, color >> 16, color >> 8);
    H_Fade_SetType(cmd->arg1Lo);
    H_Fade_SetDuration(cmd->arg2Lo);
    return 1;
}

// FUN_00419B00
u32 FUN_00419b00(FclCmbEffWork *work)
{
    work->pool->flags |= 2;
    return 1;
}

// FUN_00419B20
u32 FUN_00419b20(FclCmbEffWork *work)
{
    work->pool->flags |= 1;
    return 1;
}

// FUN_00419B40
u32 FUN_00419b40(FclCmbEffWork *work)
{
    FclCmbEffPool *pool;

    pool = work->pool;
    if ((u32)pool->cmds->list.count < 2) {
        pool->flags |= 1;
        return 1;
    }
    return 0;
}

// FUN_00419B80
u32 FUN_00419b80(FclCmbEffWork *work)
{
    FclCmbEffCameraRes *res;

    if (work->cameraFrame == NULL) {
        return 1;
    }
    res = (FclCmbEffCameraRes *)MT_Scene_GetResListHead(0x14);
    if (res != NULL) {
        RwFrameTransform(work->cameraFrame, res->matrix, 0);
        K_View_SetFov(kwlnGetMainCamera(), res->fov);
    }
    return 1;
}

// FUN_00419C10
u32 FUN_00419c10(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffCmd *cmd;
    u32 rgba;
    u32 duration;
    s32 mode;
    f32 color[4];
    u8 colorBytes[4];

    cmd = node->cmd;
    rgba = cmd->arg0;
    duration = cmd->arg2;
    mode = cmd->arg1;
    color[0] = (f32)((rgba >> 24) & 0xff);
    color[1] = (f32)((rgba >> 16) & 0xff);
    color[2] = (f32)((rgba >> 8) & 0xff);
    color[3] = (f32)(rgba & 0xff);
    switch (cmd->key.kind) {
    case 0x40:
        switch (cmd->key.sub) {
        case 3:
            switch (mode) {
            case 0:
                colorBytes[0] = (u8)color[0];
                colorBytes[1] = (u8)color[1];
                colorBytes[2] = (u8)color[2];
                colorBytes[3] = (u8)color[3];
                psModelFadeColor(work->sceneHandle, colorBytes);
                break;
            case 1:
                psModelFadeAmbientLight(work->sceneHandle, color);
                break;
            case 2:
                psModelFadeDirectionalLight(work->sceneHandle, color, duration);
                break;
            }
            break;
        }
        break;
    }
    return 1;
}

#pragma push
#pragma opt_loop_invariants on
/* measured: FUN_00419f20 nd 642 -> 0 with loop invariants on (centre y/z stay in $f20/$f21 across the calls); RtQuat rotate takes (quat, axis, angle, op), retail loads the pooled angle after the pointers */
// FUN_00419F20
u32 FUN_00419f20(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    RwV2d angles[5] = { { 0.0f, 3.14159265f }, { -1.57079633f, 2.09439510f }, { 0.0f, 1.57079633f },
                        { -1.57079633f, 1.25663706f }, { 1.57079633f, 1.04719755f } };
    RwV3d center = { 0.0f, 23.0f, 550.0f };
    FclCmbEffCmd *cmd = node->cmd;
    RwV3d spinAxis = { 1.0f, 0.0f, 0.0f };
    RwV3d position;
    RwMatrix matrix;
    f32 radius[5] = { 100.0f, 130.0f, 130.0f, 130.0f, 130.0f };
    FclCmbEffPanelSet *panels;
    FclCmbEffSprite *sprite;
    NmlistNode *effect;
    FclCmbEffItem *item;
    s32 i;

    switch (cmd->key.kind) {
    case 0x40:
        if (cmd->key.sub == 0) {
            sCombineSpinAngle = 35.0f + 20.0f * sinf(gHalfPi * (f32)node->frame / (f32)cmd->duration);
            effect = nmListFindNodeById(work->pool->self, &work->pool->self->list, 4);
            if (effect != NULL) {
                item = effect->data;
                panels = item->object;
                for (i = 0; i < panels->count; i++) {
                    sprite = panels->panel[i]->object;
                    position.x = radius[panels->count - 2] * cosf(angles[panels->count - 2].x + (f32)i * angles[panels->count - 2].y);
                    position.y = -radius[panels->count - 2] * sinf(angles[panels->count - 2].x + (f32)i * angles[panels->count - 2].y);
                    position.z = 0.0f;
                    RwMatrixRotate(&matrix, &spinAxis, sCombineSpinAngle, rwCOMBINEREPLACE);
                    RwV3dTransformVector(&position, &position, &matrix);
                    position.x += center.x;
                    position.y += center.y;
                    position.z += center.z;
                    RtQuatRotate(&sprite->rotation, &spinAxis, sCombineSpinAngle, rwCOMBINEREPLACE);
                    sflResSetSpritePosition(sprite, &position.x);
                }
            }
            effect = nmListFindNodeById(work->pool->self, &work->pool->self->list, 2);
            if (effect != NULL) {
                item = effect->data;
                position.x = 0.0f;
                position.y = 23.0f;
                position.z = 550;
                RwMatrixRotate(&matrix, &spinAxis, sCombineSpinAngle, rwCOMBINEREPLACE);
                FUN_0041bee0(item->object, &matrix, rwCOMBINEREPLACE);
                FUN_0041beb0(item->object, &position, rwCOMBINEPOSTCONCAT);
            }
        }
        break;
    }
    node->frame = work->pool->frame - cmd->startFrame;
    return node->frame >= cmd->duration;
}
#pragma pop

// FUN_0041A2C0
u32 FUN_0041a2c0(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    mdlAnimSet(node->item->object, 0, work->init.spread, node->cmd->arg1, node->cmd->arg1 >> 16);
    return 1;
}

// FUN_0041A310
u32 FUN_0041a310(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffPanelSet *panels;
    FclCmbEffItem **panel;
    FclCmbEffSprite *sprite;
    RwV3d tiltAxis;
    RwV3d spinAxis;
    s32 i;

    panels = node->item->object;
    tiltAxis = sFusionPanelTiltAxis;
    spinAxis = sFusionPanelYawAxis;
    for (i = 0; i < panels->count; i++) {
        panel = &panels->panel[i];
        sprite = (*panel)->object;
        RtQuatRotate(&sprite->rotation, &tiltAxis, 35.0f, rwCOMBINEREPLACE);
        RtQuatRotate(&sprite->rotation, &spinAxis, 180.0f, rwCOMBINEPRECONCAT);
    }
    return 1;
}

#pragma push
#pragma opt_loop_invariants on
/* measured: FUN_0041a3f0 nd 578 -> 0 with loop invariants on (the two centre offsets stay in $f20/$f21 across the calls) */
// FUN_0041A3F0
u32 FUN_0041a3f0(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffPanelSet *panels = node->item->object;
    FclCmbEffSprite *sprite;
    FclCmbEffItem **panel;
    RwV2d angles[5] = { { 0.0f, 3.14159265f }, { -1.57079633f, 2.09439510f }, { 0.0f, 1.57079633f },
                        { -1.57079633f, 1.25663706f }, { 1.57079633f, 1.04719755f } };
    RwV3d spinAxis = { 1.0f, 0.0f, 0.0f };
    RwV3d tiltAxis = { 0.0f, 1.0f, 0.0f };
    RwV3d center = { 0.0f, 23.0f, 550.0f };
    RwV3d position;
    RwMatrix matrix;
    f32 radius[5] = { 100.0f, 130.0f, 130.0f, 130.0f, 130.0f };
    u32 mask;
    s32 i;

    if (node->frame == 0) {
        sdkSndStartStream(1, 10, 7, 0);
        sdkSndStartStream(1, 0, 6, 1);
    }
    for (i = 0; i < panels->count; i++) {
        panel = &panels->panel[i];
        sprite = (*panel)->object;
        if (node->frame == i * 2) {
            panels->visibleMask |= 1U << i;
            (*panel)->flags |= 1;
        }
        mask = 1U << i;
        if ((panels->visibleMask & mask) != 0) {
            position.x = radius[panels->count - 2] * cosf(angles[panels->count - 2].x + (f32)i * angles[panels->count - 2].y);
            position.y = -radius[panels->count - 2] * sinf(angles[panels->count - 2].x + (f32)i * angles[panels->count - 2].y);
            position.z = 0.0f;
            RwMatrixRotate(&matrix, &spinAxis, 35.0f, rwCOMBINEREPLACE);
            RwV3dTransformVector(&position, &position, &matrix);
            position.x += center.x;
            position.y += center.y;
            position.z += center.z;
            RtQuatRotate(&sprite->rotation, &spinAxis, -35.0f, rwCOMBINEREPLACE);
            RtQuatRotate(&sprite->rotation, &tiltAxis, 180.0f, rwCOMBINEPOSTCONCAT);
            sflResSetSpritePosition(sprite, &position.x);
            panels->visibleMask &= ~mask;
        }
    }
    node->frame++;
    return panels->count * 2 + 2 < node->frame;
}
#pragma pop

// FUN_0041A730
u32 func_0041a730(FclCmbEffWork* work, FclCmbEffCmdNode* node)
{
    FclCmbEffPanelSet* panels;
    RwV3d axis;
    s32 i;

    panels = node->item->object;
    axis = sFusionPanelSpinAxis;
    if (node->frame == 0) {
        sdkSndStartStream(1, 10, 7, 0);
    }
    for (i = 0; i < panels->count; i++) {
        FclCmbEffItem** panel = &panels->panel[i];
        FclCmbEffSprite* sprite = (*panel)->object;
        s32 startFrame = i * 2;
        u32 mask;

        if (node->frame == startFrame) {
            panels->visibleMask |= 1U << i;
            sdkSndStartStream(1, (s16)i, 6, 3);
        }
        mask = 1U << i;
        if ((panels->visibleMask & mask) != 0) {
            RtQuatRotate(&sprite->rotation, &axis, -30.0f, rwCOMBINEPRECONCAT);
            if ((f32)node->frame == 6.0f + (f32)startFrame - 1.0f) {
                panels->visibleMask &= ~mask;
            }
        }
    }
    node->frame++;
    return (f32)node->frame > 6.0f + (f32)(panels->count * 2);
}

#pragma push
#pragma opt_loop_invariants on
/* measured: FUN_0041a900 nd 481 -> 0 with loop invariants on (centre y/z stay in $f20/$f21, the swing in $f23/$f22) */
// FUN_0041A900
u32 FUN_0041a900(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffPanelSet *panels = node->item->object;
    FclCmbEffSprite *sprite;
    RwV2d angles[5] = { { 0.0f, 3.14159265f }, { -1.57079633f, 2.09439510f }, { 0.0f, 1.57079633f },
                        { -1.57079633f, 1.25663706f }, { 1.57079633f, 1.04719755f } };
    RwV3d spinAxis = { 1.0f, 0.0f, 0.0f };
    RwV3d center = { 0.0f, 23.0f, 550.0f };
    RwV3d position;
    RwMatrix matrix;
    f32 radius[5] = { 100.0f, 130.0f, 130.0f, 130.0f, 130.0f };
    f32 reach;
    s32 i;

    reach = radius[panels->count - 2] * (1.0f + sinf(-1.57079633f + (3.14159265f * (5.0f - (f32)node->frame)) / 5.0f)) / 2.0f;
    for (i = 0; i < panels->count; i++) {
        sprite = panels->panel[i]->object;
        position.x = reach * cosf(angles[panels->count - 2].x + (f32)i * angles[panels->count - 2].y);
        position.y = -reach * sinf(angles[panels->count - 2].x + (f32)i * angles[panels->count - 2].y);
        position.z = 0.0f;
        RwMatrixRotate(&matrix, &spinAxis, sCombineSpinAngle, rwCOMBINEREPLACE);
        RwV3dTransformVector(&position, &position, &matrix);
        position.x += center.x;
        position.y += center.y;
        position.z += center.z;
        sflResSetSpritePosition(sprite, &position.x);
    }
    node->frame++;
    return (f32)node->frame > 5.0f;
}
#pragma pop

#pragma push
/* measured: FUN_0041abc0 12 edit instructions (nd 8) -> 0 with opt_rebuildconditionals off.  With it on b210 turns the
   if/else that sets `item` into a conditional value whose join temporary is numbered after `cmd`'s initialiser, so the
   effect item takes $s0 and the node command $s1; retail has them the other way round (0x0041abe0, 0x0041ac54).
   Declaration order, scopes, the other opt_ knobs and ternary / preset / switch forms all leave 6 to 12. */
#pragma opt_rebuildconditionals off
// FUN_0041ABC0
u32 FUN_0041abc0(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item;
    FclCmbEffCmd *cmd = node->cmd;
    NmlistManager *manager;
    NmlistNode *effect;
    RwCamera *camera;
    const RwMatrix *cameraMatrix;
    RwV3d direction;
    RwV3d position = { 320.0f, 214.0f, 200.0f };
    s32 effectIds[5] = { 0x801, 0x901, 0xa01, 0xb01, 0xc01 };
    RwMatrix inverse;
    f32 depth;
    s32 frame;

    manager = work->pool->self;
    effect = nmListFindNodeById(manager, &manager->list, (s16)effectIds[work->init.spread]);
    if (effect != NULL) {
        item = effect->data;
    } else {
        item = NULL;
    }
    camera = kwlnGetMainCamera();
    direction.x = -(position.x - 320.0f) * camera->viewWindow.x / 320.0f;
    direction.y = -(position.y - 224.0f) * camera->viewWindow.y / 224.0f;
    direction.z = 1.0f;
    RwV3dNormalize(&direction, &direction);
    cameraMatrix = &work->cameraFrame->modelling;
    RwMatrixInvert(&inverse, cameraMatrix);
    RwV3dTransformVector(&direction, &direction, &inverse);
    depth = position.z;
    direction.x *= depth;
    direction.y *= depth;
    direction.z *= depth;
    position.x = cameraMatrix->pos.x + direction.x;
    position.y = cameraMatrix->pos.y + direction.y;
    position.z = cameraMatrix->pos.z + direction.z;
    mdlEffectSetChildPositionVec(item->object, &position.x);
    if (node->frame == 0) {
        FUN_0034fd10(item->object);
        item->flags |= 1;
    }
    frame = ++node->frame;
    if (frame >= cmd->duration) {
        return 1;
    }
    return 0;
}
#pragma opt_rebuildconditionals reset
#pragma pop

#pragma push
/* measured opt_loop_invariants: off MISMATCH nd24/obj80, on MATCH nd0/obj80; retained */

#pragma opt_loop_invariants on
// FUN_0041ADD0
u32 FUN_0041add0(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffPanelSet *panels;
    FclCmbEffItem *panel;
    s32 i;

    panels = node->item->object;
    for (i = 0; i < panels->count; i++) {
        panel = panels->panel[i];
        panel->flags &= ~1;
    }
    return 1;
}
#pragma opt_loop_invariants off
#pragma pop


#pragma push
/* measured opt_loop_invariants: off MISMATCH nd33/obj452, on MATCH nd0/obj452; retained */

extern const char DAT_007bb790[];
extern char DAT_007bb740[];

extern const char DAT_007bb760[];

extern char DAT_007bb780[];


#pragma opt_loop_invariants on
// FUN_0041AE20
u32 FUN_0041ae20(FclCmbEffWork *work)
{
    FclCmbEffPool *pool;
    FclCmbEffCmdNode *cmdNode;
    NmlistNode *node;

    if (work->pool->frame == 0) {
        func_0010a370(3, "SOUND2/EVENT/EVE_177.ADX");
        K_Scene_SetFieldResVisible(1, 1);
        SceneDraw_SetResVisible(0xc00, 1);
        SceneDraw_SetResVisible(0xc01, 1);
        SceneDraw_SetResVisible(0xc02, 1);
        printf(DAT_007bb790, DAT_007bb780, 0x22);
        printf(DAT_007bb760);
        H_Dbprt_FmtLog(DAT_007bb740);
    }
    if (((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0 || (gPads[HPAD_PORT_1].btn[1].released & 0x40) != 0) && work->pool->frame < 0x15e) {
        func_00109f60(3, 0);
        work->pool->frame = 0x563;
    }
    pool = work->pool;
    if (pool->frame == 0x582) {
        for (node = pool->cmds->list.cursor; node != NULL; node = node->next) {
            cmdNode = node->data;
            if (cmdNode->cmd->handler == 6 || cmdNode->cmd->handler == 7) {
                cmdNode->frame += 1000;
            }
        }
        return 1;
    }
    if (pool->frame == 400 || (pool->flags & 1) != 0) {
        func_00109f60(3, 0);
        return 1;
    }
    return 0;
}
#pragma opt_loop_invariants off
#pragma pop

// FUN_0041AFF0
u32 FUN_0041aff0(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    RwFrame *frame = work->cameraFrame;
    f32 angle = 0.0f;
    RwV3d axis = { 0.0f, 1.0f, 0.0f };
    RwV3d position;
    RwV3d offset;
    s32 moved = 0;
    RwV3d move = { 0.0f, 0.0f, 0.0f };
    f32 turnX;
    f32 turnY;
    f32 moveZ;
    f32 moveX;

    if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_SQUARE) != 0 ||
        (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_SQUARE) != 0) {
        node->freeCamera ^= 1;
    }
    if (node->freeCamera == 0) {
        return (work->pool->flags & 1) != 0;
    }
    work->pool->frame--;
    if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_R1) != 0 ||
        (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_R1) != 0) {
        work->pool->frame = 0x1f3;
    }
    turnX = (f32)gPads[HPAD_PORT_1].lstickX - 128.0f;
    if (turnX < -48.0f || turnX > 48.0f) {
        angle -= 0.025f * turnX;
        moved = 1;
    }
    turnY = (f32)gPads[HPAD_PORT_1].lstickY - 128.0f;
    if (turnY < -48.0f || turnY > 48.0f) {
        axis = frame->modelling.right;
        angle -= 0.025f * turnY;
        moved = 1;
    }
    moveZ = (f32)gPads[HPAD_PORT_1].rstickY - 128.0f;
    if (moveZ < -48.0f || moveZ > 48.0f) {
        move = frame->modelling.at;
        RwV3dNormalize(&move, &move);
        move.x *= -0.025f * moveZ;
        move.y *= -0.025f * moveZ;
        move.z *= -0.025f * moveZ;
        moved = 1;
    }
    moveX = (f32)gPads[HPAD_PORT_1].rstickX - 128.0f;
    if (moveX < -48.0f || moveX > 48.0f) {
        move = frame->modelling.right;
        RwV3dNormalize(&move, &move);
        move.x *= -0.025f * moveX;
        move.y *= -0.025f * moveX;
        move.z *= -0.025f * moveX;
        moved = 1;
    }
    if ((gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_L1) != 0 ||
        (gPads[HPAD_PORT_1].btn[1].justPressed & HPAD_BTN_L1) != 0) {
        move.y -= 10.0f;
        moved = 1;
    } else if ((gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_R1) != 0 ||
               (gPads[HPAD_PORT_1].btn[1].justPressed & HPAD_BTN_R1) != 0) {
        move.y += 10.0f;
        moved = 1;
    }
    if (moved != 0) {
        position = frame->modelling.pos;
        offset.x = -1.0f * position.x;
        offset.y = -1.0f * position.y;
        offset.z = -1.0f * position.z;
        RwFrameTranslate(frame, &offset, rwCOMBINEPOSTCONCAT);
        RwFrameRotate(frame, &axis, angle, rwCOMBINEPOSTCONCAT);
        RwFrameTranslate(frame, &move, rwCOMBINEPOSTCONCAT);
        RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
    }
    return 0;
}

// FUN_0041B530
u32 FUN_0041b530(FclCmbEffWork *work)
{
    return work->queue->list.head != NULL;
}

// FUN_0041B550
void FUN_0041b550(FclCmbEffWork *work)
{
    NmlistNode *node;

    node = work->queue->list.head;
    work->script = &DAT_006b2aa0[*(u32 *)node->data];
    work->pool->frame = 0;
    work->pool->flags &= ~1;
    nmListRemoveAndFreeNode(work->queue, &work->queue->list, node);
}

// FUN_0041B5C0
u32 FUN_0041b5c0(FclCmbEffWork *work, const FclCmbEffScript *script)
{
    FclCmbEffPool *pool;
    const FclCmbEffCmd *cmd;
    FclCmbEffCmdNode *cmdNode;
    FclCmbEffItem *item;
    NmlistManager *cmds;
    NmlistNode *effect;
    NmlistNode *node;
    NmlistNode *entry;
    NmlistNode *created;
    s32 i;

    pool = work->pool;
    cmd = script->cmds;
    for (i = 0; i < script->cmdCount; i++) {
        if (cmd->startFrame == pool->frame) {
            u32 (*updaters[29])() = {
                NULL, FUN_00418340, FUN_00418390, func_00418510, FUN_00418880, FUN_00418c10, FUN_00418c70,
                FUN_00419050, FUN_004195f0, FUN_00419730, FUN_00419790, FUN_004198f0, FUN_00419a30, FUN_00419a70,
                FUN_00419b00, FUN_00419b20, FUN_00419b40, FUN_00419b80, FUN_00419c10, FUN_00419f20, FUN_0041a2c0,
                FUN_0041a310, FUN_0041a3f0, func_0041a730, FUN_0041a900, FUN_0041add0, FUN_0041abc0, FUN_0041ae20,
                FUN_0041aff0
            };
            s16 key;

            key = cmd->key.id;
            if (cmd->key.kind >= 0x40) {
                key = (u8)cmd->key.kind;
            }
            effect = nmListFindNodeById(pool->self, &pool->self->list, key);
            if (effect != NULL) {
                item = effect->data;
                created = nmListAppendNewNode(pool->cmds, pool->cmds->list.count + 1, sizeof(FclCmbEffCmdNode) + sizeof(FclCmbEffCmd));
                cmdNode = created->data;
                cmdNode->cmd = (FclCmbEffCmd *)(cmdNode + 1);
                memcpy(cmdNode->cmd, cmd, sizeof(FclCmbEffCmd));
                cmdNode->item = item;
                cmdNode->update = updaters[cmd->handler];
            }
            pool->cmdSpawned++;
        }
        cmd++;
    }
    cmds = pool->cmds;
    node = cmds->list.cursor;
    while (node != NULL) {
        cmdNode = node->data;
        entry = node;
        node = node->next;
        if (cmdNode->update == NULL) {
            K_Assert("fclCombineEffect.c", 0x833);
        }
        if (cmdNode->update(work, cmdNode) != 0) {
            if ((pool->flags & 2) != 0) {
                pool->flags &= ~2;
                nmListClear(cmds, &cmds->list);
                break;
            }
            nmListRemoveAndFreeNode(cmds, &cmds->list, entry);
        }
    }
    pool->frame++;
    if (pool->frame >= 0x1fffffff) {
        pool->frame = 0x1fffffff;
    }
    if ((pool->flags & 1) != 0) {
        work->script = NULL;
        return 1;
    }
    return 0;
}

// FUN_0041B810
u32 FUN_0041b810(FclCmbEffWork *work)
{
    NmlistNode *node;
    FclCmbEffItem *item;

    for (node = work->pool->self->list.cursor; node != NULL; node = node->next) {
        item = node->data;
        if ((item->flags & 2) != 0 && (item->flags & 1) != 0) {
            switch (item->key.kind) {
            case 1:
                FUN_0034fdb0(item->object, 5);
                if (item->endFrame != 0) {
                    if (mdlEffectGetWord84(item->object) < item->endFrame) {
                        continue;
                    }
                    item->flags &= -2;
                }
                break;
            case 2:
                FUN_0041bf80(item->object);
                break;
            case 6:
                func_0020ac90(item->object);
                pscModelDraw(item->object);
                break;
            case 3:
                FUN_00317a20(item->object);
                break;
            default:
                break;
            }
        }
    }
    return 0;
}

// FUN_0041B950
u32 FUN_0041b950(FclCmbEffWork *work)
{
    NmlistNode *node;
    FclCmbEffItem *item;

    for (node = work->pool->self->list.cursor; node != NULL; node = node->next) {
        item = node->data;
        if ((item->flags & 4) != 0 && (item->flags & 1) != 0) {
            switch (item->key.kind) {
            case 1:
                FUN_0034fdb0(item->object, 2);
                if (item->endFrame != 0) {
                    if (!(mdlEffectGetWord84(item->object) < item->endFrame)) {
                        item->flags &= ~1;
                    }
                }
                break;
            case 3:
                FUN_00317a20(item->object);
                break;
            case 2:
                FUN_0041bf80(item->object);
                break;
            }
        }
    }
    return 0;
}

// FUN_0041BA60
u32 FUN_0041ba60(FclCmbEffWork *work)
{
    NmlistNode *node;
    FclCmbEffItem *item;

    for (node = work->pool->self->list.cursor; node != NULL; node = node->next) {
        item = node->data;
        if ((item->flags & 8) != 0 && (item->flags & 1) != 0) {
            switch (item->key.kind) {
            case 2:
                FUN_0041bf80(item->object);
                break;
            default:
                break;
            }
        }
    }
    return 0;
}

// FUN_0041BAF0
u32 FUN_0041baf0(FclCmbEffWork *work)
{
    NmlistNode *node;
    FclCmbEffItem *item;
    RwCamera *camera;
    f32 fov;

    camera = kwlnGetMainCamera();
    fov = K_View_GetFov(camera);
    camera = kwlnGetMainCamera();
    K_View_SetFov(camera, 30.0f);
    camera = kwlnGetMainCamera();
    if (RwCameraBeginUpdate(camera) == NULL) {
        return 0;
    }
    kwlnSetFlags(0x40000002, 0);
    kwlnSetFlags(2, 1);
    for (node = work->pool->self->list.cursor; node != NULL; node = node->next) {
        item = node->data;
        if ((item->flags & 0x10) != 0 && (item->flags & 1) != 0) {
            switch (item->key.kind) {
            case 3:
                FUN_00317a20(item->object);
                break;
            case 6:
                func_0020ac90(item->object);
                pscModelDraw(item->object);
                break;
            case 2:
                FUN_0041bf80(item->object);
                break;
            default:
                break;
            }
        }
    }
    camera = kwlnGetMainCamera();
    K_View_SetFov(camera, fov);
    camera = kwlnGetMainCamera();
    RwCameraEndUpdate(camera);
    return 0;
}

/* Measured: loop-invariant optimization reproduces the two UV store address additions (nd 2 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0041BC90
FclCmbEffMesh *FUN_0041bc90(const RwV3d *positions, const RwV2d *texCoords, const u8 *colors, s32 count, RwTexture *texture)
{
    FclCmbEffMesh *mesh;
    FclCmbEffVertex *vertex;
    RwV3d position;
    s32 size;
    s32 i;

    const RwRGBA *vertexColors = (const RwRGBA *)colors;

    if (positions == NULL || count < 1 || texture == NULL) {
        K_Assert("fclCombineEffect.c", 0x8e7);
    }
    size = count * sizeof(FclCmbEffVertex) + sizeof(FclCmbEffMesh);
    mesh = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    memset(mesh, 0, size);
    mesh->texture = texture;
    mesh->vertexCount = count;
    mesh->vertices = (FclCmbEffVertex *)(mesh + 1);
    for (i = 0; i < count; i++) {
        position.x = positions[i].x;
        position.y = positions[i].y;
        position.z = positions[i].z;
        mesh->vertices[i].pos = position;
        mesh->vertices[i].u = texCoords[i].x;
        mesh->vertices[i].v = texCoords[i].y;
        vertex = &mesh->vertices[i];
        vertex->color[0] = vertexColors[i].r;
        vertex->color[1] = vertexColors[i].g;
        vertex->color[2] = vertexColors[i].b;
        vertex->color[3] = vertexColors[i].a;
    }
    mesh->matrix = RwMatrixCreate();
    return mesh;
}
#pragma pop

// FUN_0041BE50
RwTexture *FUN_0041be50(FclCmbEffMesh *mesh)
{
    RwTexture *texture;

    texture = NULL;
    if (mesh != NULL) {
        texture = mesh->texture;
        RwMatrixDestroy(mesh->matrix);
        RwFree(mesh);
    }
    return texture;
}

// FUN_0041BEB0
void FUN_0041beb0(FclCmbEffMesh *mesh, const RwV3d *translation, RwOpCombineType combineOp)
{
    RwMatrixTranslate(mesh->matrix, translation, combineOp);
}

// FUN_0041BEE0
void FUN_0041bee0(FclCmbEffMesh *mesh, const RwMatrix *transform, RwOpCombineType combineOp)
{
    RwMatrixTransform(mesh->matrix, transform, combineOp);
}

// FUN_0041BF10
void FUN_0041bf10(FclCmbEffMesh *mesh, u32 rgba)
{
    s32 i = 0;
    u8 r = rgba >> 24;
    u8 g = rgba >> 16;
    u8 b = rgba >> 8;
    u8 a = rgba;
    FclCmbEffVertex *vertex;

    while (i < mesh->vertexCount) {
        vertex = &mesh->vertices[i];
        vertex->color[0] = r;
        vertex->color[1] = g;
        vertex->color[2] = b;
        vertex->color[3] = a;
        i++;
    }
}

/* W420 negative: post-match declaration/callback-order probes stayed nd7/object448/window448/rate0.015625; pointer declaration nd11/object448/window448/rate0.024554; third local placement nd8/object448/window448/rate0.017857; while spelling grew nd86/object456/window448/rate0.188596; reverted. */
// FUN_0041BF80
void FUN_0041bf80(FclCmbEffMesh *mesh)
{
    RwMatrix matrix;
    RwMatrix *cameraMatrix;

    RwRenderStateSet(9, 2);
    RwRenderStateSet(0x14, 2);
    RwRenderStateSet(8, 0);
    RwRenderStateSet(6, 0);
    RwRenderStateSet(0xe, 0);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(10, 5);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(1, mesh->texture->raster);
    RpSkyRenderStateSet(2, (void *)0x48);
    RpSkyRenderStateSet(3, (void *)0x71801);
    if ((mesh->flags & 1) != 0) {
        cameraMatrix = &((RwFrame *)kwlnGetMainCamera()->object.object.parent)->modelling;
        RwMatrixMultiply(&matrix, mesh->matrix, cameraMatrix);
    } else {
        matrix = *mesh->matrix;
    }
    if (FUN_004f1ed0(mesh->vertices, (u16)mesh->vertexCount, &matrix, 1) != 0) {
        func_004f2150(4);
        func_004f1f80();
    }
}

// FUN_0041C140
void FUN_0041c140(u32 arg0, u32 arg1, u8 arg2, s32 index)
{
    /* Two ints, not floats: 0x007CDAE0 holds 0x1c and 0x1d.  b210 copies a two-word local initialiser with lwc1/swc1
     * (0x0041c148) and the selected one goes to the callee as a plain word. */
    s32 ids[2] = { 0x1c, 0x1d };

    fclDrawPackSprite(arg0, arg1, arg2, ids[index]);
}

/* 006B3F60: entry/exit poses of the six result panels; the initializer supplies the node ID and start delay of each command. */
#define Y_FCL_PANEL_TABLE \
    { \
        {{value, 0, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10}}, \
        {{value, 0, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10}}, \
        {{value, 0, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10}}, \
        {{value, 8, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, -32768, 0, delay, 10}}, \
        {{value, 8, 0, -250, 0, 0, 0, 0, 0, 255, delay, 4}, \
         {value, 0, 0, 0, 0, 100, 0, 0, -32768, 0, delay, 7}}, \
        {{value, 8, 0, -100, 0, 0, 0, 0, 0, 255, delay, 8}, \
         {value, 0, 0, 0, 0, 150, 0, 0, -32768, 0, delay, 7}}, \
    }

#define Y_FCL_PANEL_APPLY(ID, SIDE, MOTION) \
    do { \
        FclPanelStream *stream = work->list; \
        s16 delay = 0; \
        s32 value = (ID); \
        FclPanelMotion presets[6][2] = Y_FCL_PANEL_TABLE; \
        memcpy(&(MOTION), &presets[(ID)][(SIDE)], sizeof(MOTION)); \
        fclPanelStreamApplyRecord(fclPanelStreamStartPanel(stream, (ID), (MOTION).extraSize), &(MOTION)); \
    } while (0)

/* Payload of a result-panel pose node (FclPanelNode.value_storage): two halfword counters.  The reset below clears
   the first with `sh` (0x0041cb58, 0x0041cc4c); the pose updaters at 0x0041eca0 / 0x0041ff50 step them with lh/sh at
   +0 and +2. */
typedef struct YFusionPosePayload {
    s16 frame;                  /* 0x00 */
    s16 unk_02;                 /* 0x02 */
} YFusionPosePayload;

#define Y_FCL_PANEL_APPLY_RESET(ID, SIDE, MOTION) \
    do { \
        FclPanelStream *stream = work->list; \
        s16 delay = 0; \
        s32 value = (ID); \
        FclPanelMotion presets[6][2] = Y_FCL_PANEL_TABLE; \
        FclPanelNode *node; \
        memcpy(&(MOTION), &presets[(ID)][(SIDE)], sizeof(MOTION)); \
        node = fclPanelStreamStartPanel(stream, (ID), (MOTION).extraSize); \
        fclPanelStreamApplyRecord(node, &(MOTION)); \
        ((YFusionPosePayload *)node->value_storage)->frame = 0; \
    } while (0)

/* The six-pair table at 006B3F60 is the template of the paired result-panel poses; the node ID and the start delay are the initializer's runtime values, as in fclCombinePlayScreenPanel. */
// FUN_0041C180
void FUN_0041c180(YFusionPanelWork *work, s32 kind, s32 side)
{
    FclPanelMotion motion0Start;
    FclPanelMotion motion0End;
    FclPanelMotion motion1Start;
    FclPanelMotion motion2Start;
    FclPanelMotion motion3Start;
    FclPanelMotion motion1End;
    FclPanelMotion motion2End;
    FclPanelMotion motion3End;
    FclPanelMotion motion4Start;
    FclPanelMotion motion4End;
    FclPanelMotion motion5Start;
    FclPanelMotion motion5End;

    switch (kind) {
    case 0:
        if (side == 0) {
            Y_FCL_PANEL_APPLY(0, 0, motion0Start);
            return;
        } else if (side == 1) {
            Y_FCL_PANEL_APPLY(0, 1, motion0End);
            return;
        }
        break;
    case 6:
        if (side == 0) {
            Y_FCL_PANEL_APPLY(1, 0, motion1Start);
            Y_FCL_PANEL_APPLY(2, 0, motion2Start);
            Y_FCL_PANEL_APPLY(3, 0, motion3Start);
            return;
        } else if (side == 1) {
            Y_FCL_PANEL_APPLY(1, 1, motion1End);
            Y_FCL_PANEL_APPLY(2, 1, motion2End);
            Y_FCL_PANEL_APPLY(3, 1, motion3End);
            return;
        }
        break;
    case 4:
        if (side == 0) {
            Y_FCL_PANEL_APPLY(4, 0, motion4Start);
            return;
        } else if (side == 1) {
            Y_FCL_PANEL_APPLY(4, 1, motion4End);
            return;
        }
        break;
    case 5:
        if (side == 0) {
            Y_FCL_PANEL_APPLY_RESET(5, 0, motion5Start);
            return;
        } else if (side == 1) {
            Y_FCL_PANEL_APPLY_RESET(5, 1, motion5End);
            break;
        }
        break;
    }
}






























































// FUN_004241d0
u32 Y_Misc_GetT0Count()
{
    return DGET_T0_COUNT();
}


// FUN_004241E0
void Y_Misc_SeqCallMap(s32 isRestored, void* seqData)
{
    s8* args;

    // HARVESTED 3D-42FF
    args = (s8*)seqData;
    *FUN_00421760() = Y_Misc_CreateLmapProcTask(args[0], args[1], args[2], args[3], args[4]);
}

// FUN_00424230
s32 Y_Misc_SeqExitMap(void)
{
    if (*FUN_00421760() != 0) {
        if (FUN_00421ef0(*FUN_00421760()) == 1) {
            kwlnTaskDestroyWithHierarchy(*FUN_00421760());
            *FUN_00421760() = 0;
            return 0;
        }
    }
    return -1;
}

// FUN_004242B0
s32 Y_Misc_SeqCheckMap(void)
{
    if (kwlnTaskExists(*FUN_00421760()) == 1) {
        return 0;
    }
    *FUN_00421760() = 0;
    return 1;
}

// FUN_00424310
u32 FUN_00424310(void)
{
    u8 seqData[8];

    seqData[0] = scrGetIntPara(0);
    func_00109f60(4, 0);
    adminiChangeSeq(4, seqData, 5, 0);
    return 1;
}

// FUN_00424370
u32 FUN_00424370(void)
{
    gYScrCmdState->unk_06 = scrGetIntPara(0);
    *FUN_00426090() = FUN_004264d0(0, gYScrCmdState->unk_06);
    return 1;
}

// FUN_004243D0
u32 FUN_004243d0(void)
{
    gYScrCmdState->param[0] = scrGetIntPara(0);
    gYScrCmdState->param[1] = scrGetIntPara(1);
    gYScrCmdState->param[2] = scrGetIntPara(2);
    gYScrCmdState->param[3] = scrGetIntPara(3);
    gYScrCmdState->param[4] = scrGetIntPara(4);
    gYScrCmdState->param[5] = scrGetIntPara(5);
    gYLmapQuitRequest = 0;
    return 1;
}

// FUN_00424470
u32 FUN_00424470(void)
{
    gYLmapQuitRequest = 1;
    return 1;
}

// FUN_00424480
u32 FUN_00424480(void)
{
    return gYScrCmdState->phase == 1;
}

// FUN_004244A0
u32 FUN_004244a0(void)
{
    gYScrCmdState->unk_0a = scrGetIntPara(0);
    gYScrCmdState->flag_09 = 1;
    return 1;
}

// FUN_004244E0
u32 FUN_004244e0(void)
{
    s32 i;
    s32 pcId;
    s32 count;

    pcId = scrGetIntPara(0);
    if (0 < pcId && pcId < 0xc) {
        count = datCountEquipments(pcId + 0x100);
        for (i = 0; i < 0x14; i++) {
            if (0 < datGetEquipPairValue(pcId, i)) {
                count++;
            }
        }
        scrSetIntReturnVal(count);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

// FUN_004245C0
u32 FUN_004245c0(void)
{
    s32 pcId;
    s32 index;
    s32 count;
    s32 i;
    u32 result;

    result = -1;
    pcId = scrGetIntPara(0);
    index = scrGetIntPara(1);
    if (0 < pcId && pcId < 0xc) {
        count = datCountEquipments(pcId + 0x100);
        if (index < count && 0 < count) {
            scrSetIntReturnVal(datGetEquipmentId(pcId + 0x100, index));
            return 1;
        } else {
            for (i = 0; i < 0x14; i++) {
                if (0 < datGetEquipPairValue(pcId, i)) {
                    if (index == count) {
                        result = func_00170a40(pcId, i);
                    }
                    count++;
                }
            }
            scrSetIntReturnVal(result);
        }
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

// FUN_00424730


u32 FUN_00424730(void)
{
  s32 result = -1;
  s32 type = scrGetIntPara(0);
  s32 index = scrGetIntPara(1);
  s32 count;
  s32 i;

  if ((type > 0) && (type < 12)) {
    count = datCountEquipments((s16)(type + 0x100));
    if ((index < count) && (count > 0)) {
      scrSetIntReturnVal(1);
      return 1;
    } else {
      for (i = 0; i < 20; i++) {
        if (datGetEquipPairValue((s16)type, (s16)i) > 0) {
          if (index == count) {
            result = datGetEquipPairValue((s16)type, (s16)i);
          }
          count++;
        }
      }
      scrSetIntReturnVal(result);
    }
  } else {
    scrSetIntReturnVal(0);
  }
  return 1;
}

/* Keep the lookup index and the fallback loop index in separate lifetimes (nd 10 -> 0). */
#pragma push
#pragma opt_lifetimes on
// FUN_00424880
u32 FUN_00424880(void)
{
    s32 result = 0;
    s32 type = scrGetIntPara(0);
    s32 index = scrGetIntPara(1);
    s32 count;
    s32 slot;

    if (type > 0 && type < 12) {
        count = datCountEquipments((s16)(type + 0x100));
        if (index < count && count > 0) {
            result = datGetEquipmentRank((s16)(type + 0x100), index);
            scrSetIntReturnVal((u8)result);
            return 1;
        }
        for (slot = 0; slot < 20; slot++) {
            if (datGetEquipPairValue((s16)type, (s16)slot) > 0) {
                result = 0;
            }
        }
        scrSetIntReturnVal(result);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}
#pragma pop

// FUN_004249B0
u32 FUN_004249b0(void)
{
    s32 pcId;
    s32 i;
    s8 cleared;
    u32 active;

    cleared = 0;
    pcId = scrGetIntPara(0);
    if (0 < pcId && pcId < 0xc) {
        for (i = 0; i < 0x14; i++) {
            datSetEquipPairId(pcId, i, 0);
            datSetEquipPairValue(pcId, i, 0);
            datSetEquipmentId((s16)(pcId + 0x100), i, 0);
        }
        active = (0 != gFldUnitsPc[1].genusBase);
        if (active) {
            active = (0 != gFldUnitsPc[1].resrc);
        }
        if (active && gFldUnitsPc[1].charId == pcId) {
            DAT_007ce6cc = 0;
            cleared = 1;
        }
        active = (0 != gFldUnitsPc[2].genusBase);
        if (active) {
            active = (0 != gFldUnitsPc[2].resrc);
        }
        if (active && gFldUnitsPc[2].charId == pcId) {
            DAT_007ce6d0 = 0;
            cleared = 1;
        }
        active = (0 != gFldUnitsPc[3].genusBase);
        if (active) {
            active = (0 != gFldUnitsPc[3].resrc);
        }
        if (active && gFldUnitsPc[3].charId == pcId) {
            DAT_007ce6d4 = 0;
            cleared = 1;
        }
    }
    if (cleared == 0) {
        DAT_007ce6cc = 0;
        DAT_007ce6d0 = 0;
        DAT_007ce6d4 = 0;
    }
    return 1;
}

/* measured: FUN_00424b60 opt_loop_invariants on 155 -> 90 diff instructions; the row test through Y_UnitRow_IsActive on the array element (unfolded compare)
 * with the row pointer assigned right before the distance call, and the block-scoped `point = K_FldFrame_CtlGetPos(...)` (call temporary, then copy) take it
 * from 33 edit instructions to 0. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00424B60
s32 FUN_00424b60(void)
{
    s16 reply;
    s16 speaker;
    s8 near[4];
    s32 k;
    s32 m;
    s32 i;
    s16 charId;
    s16 result;
    s8 found;
    s32 count;
    s32 j;
    FldUnit *row;

    result = 2;
    found = 0;
    count = 0;
    datSetAuxData(0, 0);
    charId = scrGetIntPara(0);
    for (i = 0; i < 4; i++) {
        near[i] = 0;
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && charId == gFldUnitsPc[i].charId) {
            speaker = i;
        }
    }
    for (j = 0; j < 4; j++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[j]) == 1) {
            row = &gFldUnitsPc[j];
            if (K_FldEvent_AreUnitsWithinDist(&gFldUnitsPc[speaker], row, 500.0f) == 1) {
                reply = FUN_0043a9d0((s8)speaker, (s8)j, 0);
                if (reply != 2) {
                    result = reply;
                }
                if (reply == 0 || reply == 1) {
                    found = 1;
                    near[j] = 1;
                } else if (reply == 5) {
                    for (k = 0; k < 4; k++) {
                        if (Y_UnitRow_IsActive(&gFldUnitsPc[k]) == 1) {
                            row = &gFldUnitsPc[k];
                            if (K_FldEvent_AreUnitsWithinDist(&gFldUnitsPc[speaker], row, 500.0f) == 1) {
                                near[k] = 1;
                                found = 1;
                            }
                        }
                    }
                }
            }
        }
    }
    for (m = 0; m < 4; m++) {
        if (near[m] == 1) {
            count++;
            {
                RwV3d point = K_FldFrame_CtlGetPos(gFldUnitsPc[m].resrc->collisCtlTask);

                func_001a9760(K_Field_Get()->effectSoundTask, 6, &point, 3, 1);
            }
            datSetAuxData(0, count);
        }
    }
    if (found == 1 && result == 4) {
        result = 0;
    }
    if (result == 5) {
        result = 1;
    }
    scrSetIntReturnVal(result);
    return 1;
}
#pragma pop

// FUN_00424F10
u32 FUN_00424f10(void)
{
    YScrUnk *state;
    s16 result;

    state = scrGetUnkF0();
    if (state->unk_1aa == 0xfb5) {
        result = 0;
    } else if ((state->unk_1ac & 1) != 0) {
        result = 1;
    } else {
        result = 2;
    }
    scrSetIntReturnVal(result);
    return 1;
}

// FUN_00424F80
void FUN_00424f80(void)
{
    FldUnit *row;
    u32 active;
    s32 slot;

    for (slot = 1; slot < 4; slot++) {
        active = 0;
        row = &gFldUnitsPc[slot];
        if (row->genusBase != NULL && row->resrc != NULL) {
            active = 1;
        }
        active = active > 0;
        if (active == 1) {
            K_FldFrame_ClearMovePoints(((YUnitWork *)row->thinkTask->workData)->body->moverTask);
        }
    }
}

// FUN_00425020
u32 FUN_00425020(void)
{
    if (gSmapTask != 0) {
        gSmapTask = 0;
    }
    gSmapTask = (u32)Y_StParts_CreateStratumPartsProcTask(0, 1, 0);
    return 1;
}

// FUN_00425070
u32 FUN_00425070(void)
{
    if (gSmapTask != 0) {
        return 0;
    }
    FUN_00449fa0();
    return 1;
}

// FUN_004250B0
u32 FUN_004250b0(void)
{
    gYSmapCfg->slotCount = scrGetIntPara(0);
    return 1;
}

// FUN_004250E0
u32 FUN_004250e0(void)
{
    s8 slot;
    s8 flag;
    u16 value;

    slot = scrGetIntPara(0);
    flag = scrGetIntPara(1);
    value = scrGetIntPara(2);
    slot--;
    gYSmapCfg->slot[slot].value = value;
    gYSmapCfg->slot[slot].frame = 0;
    gYSmapCfg->slot[slot].unk_04 = 0;
    gYSmapCfg->slotFlag[slot] = flag;
    return 1;
}

// FUN_00425190
u32 FUN_00425190(void)
{
    if (scrGetIntPara(0) != 0) {
        gYSmapCfg->entry[gYSmapCfg->entryCount].id = scrGetIntPara(0);
        gYSmapCfg->entry[gYSmapCfg->entryCount].value = scrGetIntPara(1);
        gYSmapCfg->entryCount++;
    }
    return 1;
}

// FUN_00425220
u32 FUN_00425220(void)
{
    gYSmapCfg->unk_a4 = scrGetIntPara(0);
    gYSmapCfg->unk_a2 = scrGetIntPara(1);
    return 1;
}

// FUN_00425270
u32 FUN_00425270(void)
{
    gYSmapCfg->unk_ae = scrGetIntPara(0);
    return 1;
}

// FUN_004252A0
u32 FUN_004252a0(void)
{
    gYSmapCfg->unk_af = scrGetIntPara(0);
    return 1;
}

// FUN_004252D0
u32 FUN_004252d0(void)
{
    if (gSmapTask != 0) {
        gSmapTask = 0;
    }
    gSmapTask = (u32)Y_StParts_CreateStratumPartsProcTask(0, 0, 0);
    return 1;
}

// FUN_00425320
u32 FUN_00425320(void)
{
    if (gSmapTask != 0) {
        return 0;
    }
    FUN_00449fa0();
    return 1;
}

// FUN_00425360
u32 FUN_00425360(void)
{
    FldUnit *row;
    s32 i;

    for (i = 0; i < 4; i++) {
        row = &gFldUnitRows86e6a0[i];
        FUN_00458850(row->thinkTask);
    }
    return 1;
}

// FUN_004253D0
u32 FUN_004253d0(void)
{
    s16 slot;

    slot = scrGetIntPara(0);
    gSmapMarkers[slot].active = scrGetIntPara(1);
    gSmapMarkers[slot].position.x = scrGetIntPara(2);
    gSmapMarkers[slot].position.z = scrGetIntPara(3);
    return 1;
}

// FUN_00425480
u32 FUN_00425480(void)
{
    u32 time;

    time = scrGetIntPara(0);
    Y_StParts_CreateTimeLimitDrawTask(0, time);
    return 1;
}

// FUN_004254C0
u32 FUN_004254c0(void)
{
    u32 result;

    result = 0;
    if (gYTimerTask == NULL) {
        scrSetIntReturnVal(-1);
    }
    if (FUN_0045a3b0() == 1) {
        result = 1;
    }
    scrSetIntReturnVal(result);
    return 1;
}

// FUN_00425530
u32 FUN_00425530(void)
{
    if (gYTimerTask == NULL) {
        scrSetIntReturnVal(-1);
    }
    Y_StParts_RequestTimerStop();
    scrSetIntReturnVal(0);
    return 1;
}

// FUN_00425580


u32 FUN_00425580(void)



{

  if (gYTimerTask == NULL) {

    scrSetIntReturnVal(-1);

  }

  Y_TimeLimit_Stop();

  scrSetIntReturnVal(0);

  return 1;

}

// FUN_004255D0
u32 FUN_004255d0(void)
{
    s32 value;

    value = scrGetIntPara(0);
    if (gYTimerTask == NULL) {
        scrSetIntReturnVal(-1);
    }
    FUN_0045a430((s8)value);
    scrSetIntReturnVal(0);
    return 1;
}

// FUN_00425640
u32 FUN_00425640(void)
{
    u32 result;

    if (gYTimerTask == NULL) {
        scrSetIntReturnVal(-1);
    }
    result = FUN_0045af40();
    scrSetIntReturnVal(result);
    return 1;
}

/* measured: Y_Misc_UpdateLmapModelProcTask nd 1 -> 0 with opt_loop_invariants on (the archive-index displacement stays in the store). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00425690
void *Y_Misc_UpdateLmapModelProcTask(KwlnTask *task)
{
    YLmapModelWork *work;
    ResrcLightChar *lighting;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;
    HCdvd *archive;
    u32 fileSize;
    s32 i;

    work = task->workData;
    lighting = (ResrcLightChar *)MT_Scene_GetResListHead(4);
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame *)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), func_00198580());
    RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
    RpLightSetColor(kwlnGetDirectionalLight(), &lighting->directionalColor);
    RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &lighting->directionalMat,
                     rwCOMBINEREPLACE);
    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL) {
        switch (work->state) {
        case 0:
            archive = Y_Misc_GetLmapProcDataRequest(*FUN_00421760());
            for (i = 1; i < 7; i++) {
                gLmapModelsA[i - 1] = mdlCreateFromRmdMemory(0, 0, H_Cdvd_ArchiveGetFile(archive, i - 1, &fileSize), fileSize, 0);
            }
            for (i = 0; i < 6; i++) {
                gLmapModelsB[i] = mdlCreateFromRmdMemory(0, 0, H_Cdvd_ArchiveGetFile(archive, i + 6, &fileSize), fileSize, 0);
            }
            work->state = 1;
        case 1:
            if (mdlStreamRead(gLmapModelsB[0]) != 0 && mdlStreamRead(gLmapModelsB[1]) != 0 &&
                mdlStreamRead(gLmapModelsB[2]) != 0 && mdlStreamRead(gLmapModelsB[3]) != 0 &&
                mdlStreamRead(gLmapModelsB[4]) != 0 && mdlStreamRead(gLmapModelsB[5]) != 0 &&
                mdlStreamRead(gLmapModelsA[0]) != 0 && mdlStreamRead(gLmapModelsA[1]) != 0 &&
                mdlStreamRead(gLmapModelsA[2]) != 0 && mdlStreamRead(gLmapModelsA[3]) != 0 &&
                mdlStreamRead(gLmapModelsA[4]) != 0 && mdlStreamRead(gLmapModelsA[5]) != 0) {
                mdlAnimSet(gLmapModelsB[work->modelIdx], 0, 0, 0, 1);
                work->state = 2;
        case 2:
                FUN_00317a20(gLmapModelsB[work->modelIdx]);
                FUN_00317a20(gLmapModelsA[work->unk_03]);
            }
            break;
        case 3:
            FUN_00317a20(gLmapModelsA[work->unk_03]);
            break;
        case 4:
            FUN_00317a20(gLmapModelsB[work->unk_02]);
            break;
        }
    }
    RwCameraEndUpdate(kwlnGetMainCamera());
    RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), func_00198580());
    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &directionalMatrix, rwCOMBINEREPLACE);
    return NULL;
}
#pragma pop

// FUN_00425BA0
void Y_Misc_DestroyLmapModelProcTask(KwlnTask *task)
{
    {
        s32 i;

        for (i = 0; i < 6; i++) {
            if (gLmapModelsB[i] != 0) {
                mdlDestroy(gLmapModelsB[i]);
            }
        }
    }
    {
        s32 i;

        for (i = 0; i < 6; i++) {
            if (gLmapModelsA[i] != 0) {
                mdlDestroy(gLmapModelsA[i]);
            }
        }
    }
    RwFree(task->workData);
}

// FUN_00425C60
KwlnTask *Y_Misc_CreateLmapModelProcTask(KwlnTask *parent, s8 modelIdx)
{
    YLmapModelWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YLmapModelWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreate(parent, "y_lmap_model proc", 0x831, Y_Misc_UpdateLmapModelProcTask, Y_Misc_DestroyLmapModelProcTask, work);
        work->state = 0;
        work->modelIdx = modelIdx;
        work->unk_02 = 0;
    }
    return task;
}

// FUN_00425D10
void FUN_00425d10(KwlnTask *task, s8 modelIdx)
{
    YLmapModelWork *work;

    work = task->workData;
    work->modelIdx = modelIdx;
    work->state = 1;
}

// FUN_00425D30
void FUN_00425d30(KwlnTask *task, s8 modelIdx, s8 unk)
{
    YLmapModelWork *work;

    work = task->workData;
    work->modelIdx = modelIdx;
    work->unk_02 = unk;
    sLmapModelIdx = modelIdx;
}

// FUN_00425D50
u32 FUN_00425d50(s8 current, s8 next)
{
    u32 animation = 0;

    /* In each model, animation 0 is its idle pose. The other five
       animations switch to the remaining models in index order. */
    switch (current) {
    case 0:
        switch (next) {
        case 0:
            animation = 0;
            break;
        case 1:
            animation = 1;
            break;
        case 2:
            animation = 2;
            break;
        case 3:
            animation = 3;
            break;
        case 4:
            animation = 4;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 1:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 0;
            break;
        case 2:
            animation = 2;
            break;
        case 3:
            animation = 3;
            break;
        case 4:
            animation = 4;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 2:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 2;
            break;
        case 2:
            animation = 0;
            break;
        case 3:
            animation = 3;
            break;
        case 4:
            animation = 4;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 3:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 2;
            break;
        case 2:
            animation = 3;
            break;
        case 3:
            animation = 0;
            break;
        case 4:
            animation = 4;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 4:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 2;
            break;
        case 2:
            animation = 3;
            break;
        case 3:
            animation = 4;
            break;
        case 4:
            animation = 0;
            break;
        case 5:
            animation = 5;
            break;
        }
        break;
    case 5:
        switch (next) {
        case 0:
            animation = 1;
            break;
        case 1:
            animation = 2;
            break;
        case 2:
            animation = 3;
            break;
        case 3:
            animation = 4;
            break;
        case 4:
            animation = 5;
            break;
        case 5:
            animation = 0;
            break;
        }
        break;
    }
    return animation;
}

// FUN_00426040
void FUN_00426040(KwlnTask *task, s8 value)
{
    ((YLmapModelWork *)task->workData)->unk_03 = value;
}

// FUN_00426050
void FUN_00426050(KwlnTask *task)
{
    ((YLmapModelWork *)task->workData)->state = 3;
}

// FUN_00426070
s8 FUN_00426070(KwlnTask *task)
{
    return ((YLmapModelWork *)task->workData)->state != 2;
}

// FUN_00426090


KwlnTask ** FUN_00426090(void)



{

  return &gLmapMoveTask;

}

// FUN_004260A0
void *Y_Misc_UpdateLmapModelMoveTask(KwlnTask *task)
{
    YLmapModelWork *work;
    ResrcLightChar *lighting;
    RwRGBAReal ambientColor;
    RwRGBAReal directionalColor;
    RwMatrix directionalMatrix;

    lighting = (ResrcLightChar *)MT_Scene_GetResListHead(4);
    work = task->workData;
    ambientColor = kwlnGetAmbientLight()->color;
    directionalColor = kwlnGetDirectionalLight()->color;
    directionalMatrix = ((RwFrame *)kwlnGetDirectionalLight()->object.object.parent)->modelling;
    RpWorldRemoveLight(kwlnGetWorld(gCurrWorldIdx), func_00198580());
    RpLightSetColor(kwlnGetAmbientLight(), K_Scene_GetFldAmbLightColor());
    RpLightSetColor(kwlnGetDirectionalLight(), &lighting->directionalColor);
    RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &lighting->directionalMat,
                     rwCOMBINEREPLACE);
    if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL) {
        switch (work->state) {
        case 0:
            mdlAnimSet(gLmapModelsB[sLmapModelIdx], 0, (s8)FUN_00425d50(sLmapModelIdx, work->modelIdx), 0, 0);
            work->state = 1;
            if ((s8)FUN_00425d50(sLmapModelIdx, work->modelIdx) == 0) {
                sLmapModelIdx = work->modelIdx;
                mdlAnimSet(gLmapModelsB[sLmapModelIdx], 0, 0, 0, 0);
                work->state = 2;
            }
            break;
        case 1:
            FUN_00317a20(gLmapModelsB[sLmapModelIdx]);
            if (gPads[HPAD_PORT_1].btn[0].pressed & 0x20) {
                mdlAnimSetSpeed(gLmapModelsB[sLmapModelIdx], 0, 2.0f);
            } else {
                mdlAnimSetSpeed(gLmapModelsB[sLmapModelIdx], 0, 1.0f);
            }
            if (gLmapModelsB[sLmapModelIdx]->animSlots[0].anim.isAnimEnd == 1) {
                work->state = 2;
                sLmapModelIdx = work->modelIdx;
                mdlAnimSet(gLmapModelsB[sLmapModelIdx], 0, 0, 0, 0);
            }
            break;
        case 2:
            FUN_00317a20(gLmapModelsB[sLmapModelIdx]);
            gYScrCmdState->phase = 1;
            break;
        }
    }
    RwCameraEndUpdate(kwlnGetMainCamera());
    RpWorldAddLight(kwlnGetWorld(gCurrWorldIdx), func_00198580());
    RpLightSetColor(kwlnGetAmbientLight(), &ambientColor);
    RpLightSetColor(kwlnGetDirectionalLight(), &directionalColor);
    RwFrameTransform((RwFrame *)kwlnGetDirectionalLight()->object.object.parent, &directionalMatrix, rwCOMBINEREPLACE);
    return NULL;
}

// FUN_004264A0
void Y_Misc_DestroyLmapModelMoveTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_004264D0
KwlnTask *FUN_004264d0(KwlnTask *parent, s8 target)
{
    YLmapMoveWork *work;
    KwlnTask *task;

    memset(&gLmapMoveTask, 0, 4);
    work = RwCalloc(1, sizeof(YLmapMoveWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreate(parent, "lmap_model_move", 0x831, Y_Misc_UpdateLmapModelMoveTask, Y_Misc_DestroyLmapModelMoveTask, work);
        work->state = 0;
        work->target = target;
        gLmapMoveTask = task;
        gYScrCmdState->phase = 0;
    }
    return task;
}

/* measured: nd 449 -> 0 with opt_loop_invariants on, per-branch `setRenderState` pointers and per-case loop counters; the near plane is read with
 * the engine-global accessor `RwIm2DGetNearScreenZ() - work->depth` (RWSRCGLOBAL, include/rw/rwplcore.h), which loads the near-Z slot before the depth as retail does. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00426590
void* FUN_00426590(KwlnTask* task)
{
    YSpriteWork *work;
    f32 reciprocalZ;

    work = task->workData;
    if (work->unk_18c == 0) {
        RwRenderStateSet(6, 1);
        RwRenderStateSet(7, 2);
        RwRenderStateSet(8, 1);
        RwRenderStateSet(0xa, 5);
        RwRenderStateSet(0xb, 6);
        RwRenderStateSet(9, 1);
        RwRenderStateSet(0xc, 1);
        RwRenderStateSet(1, work->texture->raster);
        RwRenderStateSet(2, 3);
        RpSkyRenderStateSet(2, (void *)0x44);
        RpSkyRenderStateSet(3, (void *)0x717fb);
    } else if (work->unk_18c == 1) {
        RwRenderStateSet(6, 1);
        RwRenderStateSet(7, 2);
        RwRenderStateSet(8, 1);
        RwRenderStateSet(0xa, 5);
        RwRenderStateSet(0xb, 6);
        RwRenderStateSet(9, 2);
        RwRenderStateSet(0xc, 1);
        RwRenderStateSet(1, work->texture->raster);
        RwRenderStateSet(2, 3);
        RpSkyRenderStateSet(2, (void *)0x44);
        RpSkyRenderStateSet(3, (void *)0x717fb);
    } else if (work->unk_18c == 2) {
        RwRenderStateSet(6, 1);
        RwRenderStateSet(7, 2);
        RwRenderStateSet(8, 1);
        RwRenderStateSet(0xa, 5);
        RwRenderStateSet(0xb, 6);
        RwRenderStateSet(9, 2);
        RwRenderStateSet(0xc, 1);
        RwRenderStateSet(1, work->texture->raster);
        RwRenderStateSet(2, 3);
        RpSkyRenderStateSet(2, (void *)0x48);
        RpSkyRenderStateSet(3, (void *)0x71801);
    }
    if (work->unk_150 == 1) {
        return KWLNTASK_CONTINUE;
    }
    switch (work->state) {
    case 0:
    case 1:
        reciprocalZ = 1.0f / kwlnGetMainCamera()->nearPlane;
        switch (work->blend) {
        case 0: {
            s32 i;

            if (work->unk_150 == 0) {
                for (i = 0; i < 4; i++) {
                    work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                    work->vertex[i].lane[6] = reciprocalZ;
                    work->vertex[i].lane[8] = (f32)work->color[i].r;
                    work->vertex[i].lane[9] = (f32)work->color[i].g;
                    work->vertex[i].lane[10] = (f32)work->color[i].b;
                    work->vertex[i].lane[11] = (f32)work->color[i].a;
                }
            } else if (work->unk_150 == 1) {
                return KWLNTASK_CONTINUE;
            }
            work->vertex[0].lane[4] = work->u0;
            work->vertex[0].lane[5] = work->v0;
            work->vertex[1].lane[4] = work->u1;
            work->vertex[1].lane[5] = work->v0;
            work->vertex[2].lane[4] = work->u0;
            work->vertex[2].lane[5] = work->v1;
            work->vertex[3].lane[4] = work->u1;
            work->vertex[3].lane[5] = work->v1;
            switch (work->unk_140) {
            case 0:
                work->vertex[0].lane[0] = work->position.x;
                work->vertex[0].lane[1] = work->position.y;
                work->vertex[1].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[1].lane[1] = work->position.y;
                work->vertex[2].lane[0] = work->position.x;
                work->vertex[2].lane[1] = work->position.y + (f32)work->rect.height;
                work->vertex[3].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[3].lane[1] = work->position.y + (f32)work->rect.height;
                break;
            case 1:
                work->vertex[1].lane[0] = work->position.x;
                work->vertex[1].lane[1] = work->position.y;
                work->vertex[3].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[3].lane[1] = work->position.y;
                work->vertex[0].lane[0] = work->position.x;
                work->vertex[0].lane[1] = work->position.y + (f32)work->rect.height;
                work->vertex[2].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[2].lane[1] = work->position.y + (f32)work->rect.height;
                break;
            case 2:
                work->vertex[3].lane[0] = work->position.x;
                work->vertex[3].lane[1] = work->position.y;
                work->vertex[2].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[2].lane[1] = work->position.y;
                work->vertex[1].lane[0] = work->position.x;
                work->vertex[1].lane[1] = work->position.y + (f32)work->rect.height;
                work->vertex[0].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[0].lane[1] = work->position.y + (f32)work->rect.height;
                break;
            case 3:
                work->vertex[2].lane[0] = work->position.x;
                work->vertex[2].lane[1] = work->position.y;
                work->vertex[0].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[0].lane[1] = work->position.y;
                work->vertex[3].lane[0] = work->position.x;
                work->vertex[3].lane[1] = work->position.y + (f32)work->rect.height;
                work->vertex[1].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[1].lane[1] = work->position.y + (f32)work->rect.height;
                break;
            }
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            break;
        }
        case 1: {
            s32 i;

            for (i = 0; i < 4; i++) {
                work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].lane[6] = reciprocalZ;
                work->vertex[i].lane[8] = (f32)work->color[i].r;
                work->vertex[i].lane[9] = (f32)work->color[i].g;
                work->vertex[i].lane[10] = (f32)work->color[i].b;
                work->vertex[i].lane[11] = (f32)work->color[i].a;
            }
            work->vertex[0].lane[4] = 0.0f;
            work->vertex[0].lane[5] = 0.0f;
            work->vertex[0].lane[0] = work->position.x - ((f32)work->rect.width * work->unk_14c) / 2.0f;
            work->vertex[0].lane[1] = work->position.y - ((f32)work->rect.height * work->unk_14c) / 2.0f;
            work->vertex[1].lane[4] = 1.0f;
            work->vertex[1].lane[5] = 0.0f;
            work->vertex[1].lane[0] = work->position.x + ((f32)work->rect.width * work->unk_14c) / 2.0f;
            work->vertex[1].lane[1] = work->position.y - ((f32)work->rect.height * work->unk_14c) / 2.0f;
            work->vertex[2].lane[4] = 0.0f;
            work->vertex[2].lane[5] = 1.0f;
            work->vertex[2].lane[0] = work->position.x - ((f32)work->rect.width * work->unk_14c) / 2.0f;
            work->vertex[2].lane[1] = work->position.y + ((f32)work->rect.height * work->unk_14c) / 2.0f;
            work->vertex[3].lane[4] = 1.0f;
            work->vertex[3].lane[5] = 1.0f;
            work->vertex[3].lane[0] = work->position.x + ((f32)work->rect.width * work->unk_14c) / 2.0f;
            work->vertex[3].lane[1] = work->position.y + ((f32)work->rect.height * work->unk_14c) / 2.0f;
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            break;
        }
        case 2: {
            s32 i;

            for (i = 0; i < 4; i++) {
                work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].lane[6] = reciprocalZ;
                work->vertex[i].lane[8] = (f32)work->color[i].r;
                work->vertex[i].lane[9] = (f32)work->color[i].g;
                work->vertex[i].lane[10] = (f32)work->color[i].b;
                work->vertex[i].lane[11] = (f32)work->color[i].a;
            }
            work->vertex[0].lane[4] = 0.0f;
            work->vertex[0].lane[5] = 0.0f;
            work->vertex[0].lane[0] = work->position.x;
            work->vertex[0].lane[1] = work->position.y;
            work->vertex[1].lane[4] = 1.0f;
            work->vertex[1].lane[5] = 0.0f;
            work->vertex[1].lane[0] = work->position.x + (f32)work->rect.width;
            work->vertex[1].lane[1] = work->position.y;
            work->vertex[2].lane[4] = 0.0f;
            work->vertex[2].lane[5] = 1.0f;
            work->vertex[2].lane[0] = work->position.x;
            work->vertex[2].lane[1] = work->position.y + (f32)work->rect.height;
            work->vertex[3].lane[4] = 1.0f;
            work->vertex[3].lane[5] = 1.0f;
            work->vertex[3].lane[0] = work->position.x + (f32)work->rect.width;
            work->vertex[3].lane[1] = work->position.y + (f32)work->rect.height;
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            break;
        }
        case 3: {
            s32 i;

            for (i = 0; i < 4; i++) {
                work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].lane[6] = reciprocalZ;
                work->vertex[i].lane[8] = (f32)work->color[i].r;
                work->vertex[i].lane[9] = (f32)work->color[i].g;
                work->vertex[i].lane[10] = (f32)work->color[i].b;
                work->vertex[i].lane[11] = (f32)work->color[i].a;
            }
            work->vertex[0].lane[4] = 0.0f;
            work->vertex[0].lane[5] = 0.0f;
            work->vertex[0].lane[0] = work->position.x;
            work->vertex[0].lane[1] = work->position.y;
            work->vertex[1].lane[4] = work->u1;
            work->vertex[1].lane[5] = 0.0f;
            work->vertex[1].lane[0] = work->position.x + work->width;
            work->vertex[1].lane[1] = work->position.y;
            work->vertex[2].lane[4] = 0.0f;
            work->vertex[2].lane[5] = work->v1;
            work->vertex[2].lane[0] = work->position.x;
            work->vertex[2].lane[1] = work->position.y + work->height;
            work->vertex[3].lane[4] = work->u1;
            work->vertex[3].lane[5] = work->v1;
            work->vertex[3].lane[0] = work->position.x + work->width;
            work->vertex[3].lane[1] = work->position.y + work->height;
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            break;
        }
        case 4: {
            s32 i;
            s32 line;

            for (i = 0; i < 4; i++) {
                work->vertex[i].lane[2] = RwIm2DGetNearScreenZ() - work->depth;
                work->vertex[i].lane[6] = reciprocalZ;
                work->vertex[i].lane[8] = (f32)work->color[i].r;
                work->vertex[i].lane[9] = (f32)work->color[i].g;
                work->vertex[i].lane[10] = (f32)work->color[i].b;
                work->vertex[i].lane[11] = (f32)work->color[i].a;
            }
            for (line = 0; line < work->rect.height; line++) {
                work->vertex[0].lane[4] = 0.0f;
                work->vertex[0].lane[5] = (1.0f / (f32)work->rect.height) * (f32)line;
                work->vertex[1].lane[4] = 1.0f;
                work->vertex[1].lane[5] = (1.0f / (f32)work->rect.height) * (f32)line;
                work->vertex[2].lane[4] = 0.0f;
                work->vertex[2].lane[5] = (1.0f / (f32)work->rect.height) * (f32)(line + 1);
                work->vertex[3].lane[4] = 1.0f;
                work->vertex[3].lane[5] = (1.0f / (f32)work->rect.height) * (f32)(line + 1);
                work->vertex[0].lane[0] = work->position.x;
                work->vertex[0].lane[1] = work->position.y + (f32)line;
                work->vertex[1].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[1].lane[1] = work->position.y + (f32)line;
                work->vertex[2].lane[0] = work->position.x;
                work->vertex[2].lane[1] = work->position.y + (f32)(line + 1);
                work->vertex[3].lane[0] = work->position.x + (f32)work->rect.width;
                work->vertex[3].lane[1] = work->position.y + (f32)(line + 1);
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)work->vertex, 4);
            }
            break;
        }
        }
        work->state = 1;
        break;
    case 2:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_00427640
void FUN_00427640(KwlnTask *task)
{
    RwFree(task->workData);
}

#pragma push
#pragma opt_loop_invariants on
// FUN_00427670
KwlnTask *Y_Misc_CreateTmxDispProcTask(KwlnTask *parent, RwTexture *texture, s8 variant, s8 flag, f32 u, f32 v)
{
    YSpriteWork *work;
    KwlnTask *task;
    s32 i;

    work = RwCalloc(1, sizeof(YSpriteWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "y_tmx_disp_proc", 0x18a7, FUN_00426590, FUN_00427640, work);
    work->state = 0;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];
        YajimaVec2 *offset;

        vertexColor->g = 0xff;
        vertexColor->b = 0xff;
        vertexColor->r = 0xff;
        vertexColor->a = 0xff;
        offset = &work->vertexOffset[i];
        offset->y = 0;
        offset->x = 0;
    }
    work->position.x = 100.0f;
    work->position.y = 100.0f;
    if (variant >= 5) {
        work->u0 = 0.015625f;
        work->v0 = 0.015625f;
        work->v1 = 0.578125f;
        work->u1 = 0.578125f;
        work->rect.height = 0x25;
        work->rect.width = 0x25;
    } else {
        work->u0 = 0.03125f;
        work->v0 = 0.03125f;
        work->v1 = 0.59375f;
        work->u1 = 0.59375f;
        work->rect.height = 0x13;
        work->rect.width = 0x13;
    }
    work->depth = 5.0f;
    work->unk_14c = 1.0f;
    work->u1 = u;
    work->v1 = v;
    work->texture = (RwTexture *)texture;
    work->unk_140 = flag;
    work->blend = 0;
    work->unk_150 = 1;
    work->unk_18c = 0;
    return task;
}
#pragma pop

// FUN_00427830
KwlnTask *FUN_00427830(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth,
                       YSpriteRect *size, YSpriteRect *rect, s32 blend)
{
    YSpriteWork *work;
    KwlnTask *task;
    YSpriteRect sizeCopy;
    YSpriteRect rectCopy;
    s32 i;

    sizeCopy = *size;
    rectCopy = *rect;
    work = RwCalloc(1, sizeof(YSpriteWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, 0x106f, "y_tmx_disp_ex_proc", FUN_00426590,
                                          FUN_00427640, work);
    work->state = 0;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];
        YajimaVec2 *offset;

        *vertexColor = color;
        offset = &work->vertexOffset[i];
        offset->y = 0;
        offset->x = 0;
    }
    work->position = position;
    work->rect = rectCopy;
    work->depth = depth;
    work->texture = (RwTexture *)texture;
    work->blend = blend;
    work->unk_14c = 1.0f;
    work->unk_144 = (1.0f / (f32)sizeCopy.width) * (f32)rectCopy.width;
    work->unk_148 = (1.0f / (f32)sizeCopy.height) * (f32)rectCopy.height;
    work->unk_150 = 0;
    work->unk_18c = 0;
    return task;
}

// FUN_00427a10
KwlnTask *FUN_00427a10(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth,
                       YSpriteRect *size, YSpriteRect *rect, s32 blend)
{
    YSpriteWork *work;
    KwlnTask *task;
    YSpriteRect sizeCopy;
    YSpriteRect rectCopy;
    s32 i;

    sizeCopy = *size;
    rectCopy = *rect;
    work = RwCalloc(1, sizeof(YSpriteWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "y_tmx_disp_ex_proc", 0x18a6, FUN_00426590,
                          FUN_00427640, work);
    work->state = 0;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];
        YajimaVec2 *offset;

        *vertexColor = color;
        offset = &work->vertexOffset[i];
        offset->y = 0;
        offset->x = 0;
    }
    work->position = position;
    work->rect = rectCopy;
    work->depth = depth;
    work->texture = (RwTexture *)texture;
    work->blend = blend;
    work->unk_14c = 1.0f;
    work->unk_144 = (1.0f / (f32)sizeCopy.width) * (f32)rectCopy.width;
    work->unk_148 = (1.0f / (f32)sizeCopy.height) * (f32)rectCopy.height;
    work->unk_150 = 0;
    work->unk_18c = 0;
    return task;
}

// FUN_00427BF0
KwlnTask *FUN_00427bf0(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth, f32 width,
                       f32 height, f32 u1, f32 v1, YSpriteRect *rect)
{
    YSpriteWork *work;
    KwlnTask *task;
    YSpriteRect rectCopy;
    s32 i;

    rectCopy = *rect;
    work = RwCalloc(1, sizeof(YSpriteWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "y_tmx_disp_ex_proc", 0x18a7, FUN_00426590,
                          FUN_00427640, work);
    work->state = 0;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];
        YajimaVec2 *offset;

        *vertexColor = color;
        offset = &work->vertexOffset[i];
        offset->y = 0;
        offset->x = 0;
    }
    work->position = position;
    work->rect = rectCopy;
    work->depth = depth;
    work->texture = (RwTexture *)texture;
    work->blend = 3;
    work->unk_14c = 1.0f;
    work->unk_150 = 1;
    work->u1 = u1;
    work->v1 = v1;
    work->width = width;
    work->height = height;
    work->unk_18c = 0;
    return task;
}

// FUN_00427DB0
void FUN_00427db0(KwlnTask *task, YajimaVec2 position)
{
    YSpriteWork *work;

    work = task->workData;
    work->position = position;
}

// FUN_00427DE0
void FUN_00427de0(KwlnTask *task, u8 r, u8 g, u8 b, u8 a)
{
    YSpriteWork *work;
    s32 i;

    work = task->workData;
    for (i = 0; i < 4; i++) {
        YajimaColor *vertexColor = &work->color[i];

        vertexColor->r = r;
        vertexColor->b = b;
        vertexColor->g = g;
        vertexColor->a = a;
    }
}

// FUN_00427E20
void FUN_00427e20(f32 width, f32 height, KwlnTask *task)
{
    YSpriteWork *work;

    work = task->workData;
    work->rect.width = (s32)width;
    work->rect.height = (s32)height;
}

// FUN_00427E50
void FUN_00427e50(KwlnTask *task, u8 value)
{
    ((YSpriteWork *)task->workData)->unk_150 = value;
}

// FUN_00427E60
void FUN_00427e60(KwlnTask *task, u8 value)
{
    ((YSpriteWork *)task->workData)->unk_18c = value;
}

/* W327 measured: opt_loop_invariants on reduces normalized_diff 574 -> 566 (object 896/896 -> 872/896). */
#pragma opt_loop_invariants on
static s8 sSmapMarkedCells[256]; // 0095c110

// FUN_00427E70


void FUN_00427e70(float depth, u32 color, float x, float y, int width, int height,
                  RwTexture *texture)
{
  YajimaVec16 vertices[4];
  float positions[4][2];
  RwCamera *camera;
  int i;
  u32 red;
  u8 green;
  u8 blue;
  u8 alpha;
  float reciprocalZ;

  camera = kwlnGetMainCamera();
  reciprocalZ = 1.0f / camera->nearPlane;
  alpha = ((color & 0xff000000) >> 24) & 0xff;
  blue = ((color & 0xff0000) >> 16) & 0xff;
  green = ((color & 0xff00) >> 8) & 0xff;
  red = color & 0xff;

  RwRenderStateSet(6, 1);
  RwRenderStateSet(7, 2);
  RwRenderStateSet(8, 1);
  RwRenderStateSet(9, 2);
  RwRenderStateSet(0xc, 1);
  RwRenderStateSet(0xb, 6);
  RwRenderStateSet(10, 5);
  RwRenderStateSet(2, 4);
  RpSkyRenderStateSet(2, (void *)0x48);
  RpSkyRenderStateSet(3, (void *)0x71801);

  positions[0][0] = x;
  positions[0][1] = y;
  positions[3][0] = x + (float)width;
  positions[3][1] = y + (float)height;
  positions[1][0] = x + (float)width;
  positions[1][1] = y;
  positions[2][0] = x;
  positions[2][1] = y + (float)height;

  for (i = 0; i < 4; i++) {
    vertices[i].lane[2] = RwIm2DGetNearScreenZ() - depth;
    vertices[i].lane[6] = reciprocalZ;
    vertices[i].lane[8] = (float)alpha;
    vertices[i].lane[9] = (float)blue;
    vertices[i].lane[10] = (float)green;
    vertices[i].lane[11] = (float)red;
    vertices[i].lane[0] = positions[i][0];
    vertices[i].lane[1] = positions[i][1];
  }

  vertices[0].lane[4] = 0.0f;
  vertices[0].lane[5] = 0.0f;
  vertices[1].lane[4] = 1.0f;
  vertices[1].lane[5] = 0.0f;
  vertices[2].lane[4] = 0.0f;
  vertices[2].lane[5] = 1.0f;
  vertices[3].lane[4] = 1.0f;
  vertices[3].lane[5] = 1.0f;
  RwRenderStateSet(1, texture->raster);
  RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, (RwIm2DVertex *)vertices, 4);
}

#pragma opt_loop_invariants reset

/* measured: opt_loop_invariants on + opt_lifetimes on take it from 894 to 323 edits before the typing pass; sweeps over
 * common_subs / dead_assignments / strength_reduction add nothing. Dropping the `scale` local (use work->scale throughout) took 103 -> 82;
 * a sprite local per colour branch 82 -> 58; tile[row][column] 58 -> 50; Y_StParts_SetIconPosition as (task, x, y) 50 -> 48 (the callee's real
 * parameter order); the start position as a block-scoped `there = FUN_0042fd80(task)` (call temporary, then lwc1 copy, as retail) and a
 * random local-order search 48 -> 36.
 * The frame layout (36 -> 17) follows the declaration order of the *blocks*: block locals are allocated in order of appearance and the
 * call/argument temporaries after all of them, so retail's slots (probe lowest, then mark, tilePos, offset, `there` highest) mean offset/tilePos/mark are
 * declared in the case 14 block, `there` in the case 13 block and `probe` in the final debug block, not at function scope. The tile index is the
 * flat (row * 16 + column) * 8 and sSmapMarkedCells a second `rowOffset = row * 0x10U` (17 -> 12): an unsigned product is not value-numbered with the signed
 * one, so row * 16 is formed again after kwlnTaskExists as in retail (the signed flat form keeps it in $s6 across the call: 52 edits).
 * Y_Misc_CreateSmapMaskDrawTask's char parameter is `s8` (12 -> 6): with `char` the lb of the marker slot is scheduled ahead of the struct argument's ldr/ldl at three
 * sites, with `s8` it follows them as in retail (E.6: the callee's parameter type decides the materialisation order).
 * Last 6 -> 0: opt_propagation off + opt_pulloutconstants off keep `rowOffset` where it is assigned (before the unk_150 store, as retail forms `row * 16`),
 * and the index is spelled `column + rowOffset` so the column is added to the table base first, as retail does. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
#pragma opt_propagation off
#pragma opt_pulloutconstants off
// FUN_004281F0
void* Y_Misc_UpdateSmapDrawProcTask(KwlnTask *task)
{
    YSmapDrawWork *work;
    YSpriteRect rect;
    YSpriteRect rect2;
    s32 active;
    RwV4d tint;
    s32 j;
    s32 i;

    work = task->workData;
    work->unk_938[0] = 0;
    work->unk_938[1] = 0;
    work->unk_938[2] = 0;
    if (work->unk_864 == 0) {
        if (work->state == 0xE || work->state == 0x12) {
            for (i = 0; i < 0x10; i++) {
                for (j = 0; j < 0x10; j++) {
                    if (work->tile[i][j].task != NULL) {
                        ((YSpriteWork *)work->tile[i][j].task->workData)->unk_150 = 1;
                    }
                }
            }
            active = gFldUnitsPc[0].genusBase != NULL;
            if (active) {
                active = gFldUnitsPc[0].resrc != NULL;
            }
            if (active) {
                if (work->cursorTask != 0) {
                    FUN_00456400(work->cursorTask, 0);
                }
            }
            for (i = 0; i < 4; i++) {
                if (work->handle[i] != NULL) {
                    work->handle[i]->alphaCutoff = 0xFF;
                }
            }
            if (work->markTask != 0) {
                FUN_004302a0(work->markTask);
            }
            return NULL;
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (work->handle[i] != NULL) {
                work->handle[i]->alphaCutoff = 0;
            }
        }
    }
    switch (work->state) {
    case 0:
        work->state = 0x13;
        if (func_001a01c0() == 1) {
            if (K_Scene_001a0250() == 1) {
                work->state = 1;
            } else if (func_001a02c0() == 1) {
                work->state = 1;
            } else {
                work->state = 0xF;
            }
        }
        break;
    case 1:
        work->state = 2;
    case 2:
        work->markerTask = Y_Misc_CreateSmapMaskDrawTask(task, work->scroll, work->unk_b28, 0);
        work->state = 0xD;
        break;
    case 3: {
        u32 ready;

        work->texture[0] = func_0010c3a0(work->fileData[0], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[0]);
            work->state = 4;
        }
        break;
    }
    case 4: {
        u32 ready;

        work->texture[1] = func_0010c3a0(work->fileData[1], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[1]);
            work->state = 5;
        }
        break;
    }
    case 5: {
        u32 ready;

        work->texture[2] = func_0010c3a0(work->fileData[2], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[2]);
            work->state = 6;
        }
        break;
    }
    case 6: {
        u32 ready;

        work->texture[3] = func_0010c3a0(work->fileData[3], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[3]);
            work->state = 7;
        }
        break;
    }
    case 7: {
        u32 ready;

        work->texture[4] = func_0010c3a0(work->fileData[4], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[4]);
            work->state = 8;
        }
        break;
    }
    case 8: {
        u32 ready;

        work->texture[5] = func_0010c3a0(work->fileData[5], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[5]);
            work->state = 9;
        }
        break;
    }
    case 9: {
        u32 ready;

        work->texture[6] = func_0010c3a0(work->fileData[6], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[6]);
            work->state = 10;
        }
        break;
    }
    case 10: {
        u32 ready;

        work->texture[7] = func_0010c3a0(work->fileData[7], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[7]);
            work->state = 11;
        }
        break;
    }
    case 11: {
        u32 ready;

        work->texture[8] = func_0010c3a0(work->fileData[8], &ready, 0);
        if (ready != 0) {
            H_Cdvd_Destroy(work->cdvd[8]);
            work->state = 12;
        }
        break;
    }
    case 12: {
        KwlnTask* sprite;

        rect.width = 0x7E;
        rect.height = 0x7E;
        if (work->fillTask != NULL) {
            work->fillTask = NULL;
        }
        sprite = Y_Misc_CreateBoxfillProcTask(task, work->scroll, 2);
        work->fillTask = sprite;
        Y_Misc_SetBoxfillRect(sprite, work->scroll, rect);
        Y_Misc_SetBoxfillDepth(work->fillTask, 0xA);
        Y_Misc_SetBoxfillShown(work->fillTask, 1);
        work->markerTask = Y_Misc_CreateSmapMaskDrawTask(task, work->scroll, work->unk_b28, 0);
        work->state = 0xD;
        break;
    }
    case 13: {
        s8 scale;

        FUN_0042bd80(task);
        if (work->markTask != 0) {
            work->markTask = 0;
        }
        work->markTask = Y_Misc_CreateStaireDispProcTask(task);
        FUN_0042bfd0(task);
        for (i = 0; i < 3; i++) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i + 1]) == 1) {
                work->partyPos[i].x = 2.0f + ((f32)(work->scale / 4) + (work->scroll.x + FUN_00429ef0((f32)work->scale, 0) - FUN_00429ef0((f32)work->scale, i + 1)));
                work->partyPos[i].y = 2.0f + ((f32)(work->scale / 4) + (work->scroll.y + FUN_00429fe0((f32)work->scale, 0) - FUN_00429fe0((f32)work->scale, i + 1)));
                FUN_00430a40(i + 1);
            }
        }
        for (i = 0; i < 0x18; i++) {
            if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1) {
                work->enemyPos[i].x = (2.0f + ((f32)(work->scale / 4) + (work->scroll.x + FUN_00429ef0((f32)work->scale, 0) - FUN_0042a230((f32)work->scale, i)))) - (f32)(work->scale * 2);
                work->enemyPos[i].y = (2.0f + ((f32)(work->scale / 4) + (work->scroll.y + FUN_00429fe0((f32)work->scale, 0) - FUN_0042a310((f32)work->scale, i)))) - (f32)(work->scale * 2);
            }
            gUnitCtlState[i] = 0;
        }
        for (i = 0; i < 0x20; i++) {
            if (gFldObjects[i].active != 0) {
                work->objectPos[i].x = (2.0f + ((f32)(work->scale / 4) + (work->scroll.x + FUN_00429ef0((f32)work->scale, 0) - FUN_0042a3f0((f32)work->scale, &gFldObjects[i].spawn.vec100)))) - (f32)(work->scale * 2);
                work->objectPos[i].y = (2.0f + ((f32)(work->scale / 4) + (work->scroll.y + FUN_00429fe0((f32)work->scale, 0) - FUN_0042a4a0((f32)work->scale, &gFldObjects[i].spawn.vec100)))) - (f32)(work->scale * 2);
            }
        }
        if (gFldDungeonTeleport.state == 1) {
            work->markerPos.x = (2.0f + ((f32)(work->scale / 4) + (work->scroll.x + FUN_00429ef0((f32)work->scale, 0) - FUN_0042a3f0((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)))) - (f32)(work->scale * 2);
            work->markerPos.y = (2.0f + ((f32)(work->scale / 4) + (work->scroll.y + FUN_00429fe0((f32)work->scale, 0) - FUN_0042a4a0((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)))) - (f32)(work->scale * 2);
            work->unk_b08 = smapWorldToColumn(gFldDungeonTeleport.spawn.vec100);
            work->unk_b09 = smapWorldToRow(gFldDungeonTeleport.spawn.vec100);
        }
        {
            RwV3d there = FUN_0042fd80(task);

            work->unk_b0b = smapWorldToColumn(there);
            work->unk_b0c = smapWorldToRow(there);
        }
        FUN_00430630(task);
        work->state = 0xE;
        DAT_007ce6dc = 1;
        break;
    }
    case 14: {
        s32 y;
        s32 x;
        s32 column;
        s32 row;
        YSmapTile *tile;
        YajimaVec2 offset;
        YajimaVec2 tilePos;
        YajimaVec2 mark;

        for (i = 0; i < 0x10; i++) {
            for (j = 0; j < 0x10; j++) {
                YSmapTile *slot = &work->tile[i][j];

                if (kwlnTaskExists(slot->task) == 1) {
                    ((YSpriteWork *)slot->task->workData)->unk_150 = 1;
                }
            }
        }
        active = K_FldUnit_HasResources(&gFldUnitsPc[0]);
        if (active) {
            offset = func_00423fe0(0, 0x7E, 0x7E, 4, 4);
            work->cursorPos.x = work->scroll.x + offset.x;
            work->cursorPos.y = work->scroll.y + offset.y;
            Y_StParts_SetIconPosition(work->cursorTask, work->cursorPos.x, work->cursorPos.y);
            FUN_00456400(work->cursorTask, 1);
            FUN_0042a550(task, 0, K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask));
            if (DAT_007ce6c4 == 0) {
                if (work->unk_b0b == K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) && work->unk_b0c == K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask)) {
                    DAT_007ce6c4 = 1;
                    DAT_007ce6d8 = 1;
                } else if (K_Field_Get()->dungeonCells[K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask)][K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask)].patternId == 8) {
                    DAT_007ce6c4 = 1;
                    DAT_007ce6d8 = 1;
                }
            }
            if (DAT_007ce6c8 == 0) {
                if (work->unk_b08 == K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask)) {
                    if (work->unk_b09 == K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask)) {
                        DAT_007ce6c8 = 1;
                    }
                }
            }
        }
        active = K_FldUnit_HasResources(&gFldUnitsPc[1]);
        if (active) {
            FUN_0042a550(task, 1, K_FldFrame_CtlGetXGrid(gFldUnitsPc[1].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[1].resrc->collisCtlTask));
        }
        active = K_FldUnit_HasResources(&gFldUnitsPc[2]);
        if (active) {
            FUN_0042a550(task, 2, K_FldFrame_CtlGetXGrid(gFldUnitsPc[2].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[2].resrc->collisCtlTask));
        }
        active = K_FldUnit_HasResources(&gFldUnitsPc[3]);
        if (active) {
            FUN_0042a550(task, 3, K_FldFrame_CtlGetXGrid(gFldUnitsPc[3].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[3].resrc->collisCtlTask));
        }
        for (y = 0; y < work->unk_b28 + 4; y++) {
            for (x = 0; x < work->unk_b28 + 4; x++) {
                column = x + (K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) - work->unk_b28 / 2) - 2;
                row = y + (K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask) - work->unk_b28 / 2) - 2;
                if (column >= 0 && row >= 0 && column < 0x10 && row < 0x10) {
                    if (K_Field_Get()->dungeonCells[row][column].occupied == 1 && K_Field_Get()->dungeonCells[row][column].placed == 1) {
                        tile = &work->tile[0][row * 0x10 + column];
                        if (kwlnTaskExists(tile->task) == 1) {
                            u32 rowOffset = row * 0x10U;

                            ((YSpriteWork *)tile->task->workData)->unk_150 = 0;
                            if (sSmapMarkedCells[column + rowOffset] == 1) {
                                YSpriteWork *sprite = tile->task->workData;

                                for (i = 0; i < 4; i++) {
                                    sprite->color[i].r = 0xFF;
                                    sprite->color[i].b = 0xFF;
                                    sprite->color[i].g = 0xFF;
                                    sprite->color[i].a = 0xFF;
                                }
                            } else {
                                YSpriteWork *sprite = tile->task->workData;

                                for (i = 0; i < 4; i++) {
                                    sprite->color[i].r = 0xFF;
                                    sprite->color[i].b = 0xFF;
                                    sprite->color[i].g = 0xFF;
                                    sprite->color[i].a = 0;
                                }
                            }
                            if (work->useFixedPosition == 0) {
                                tilePos.x = (work->scroll.x + (f32)(work->scale * x) + FUN_00429ef0((f32)work->scale, 0)) - (f32)(work->scale * 2);
                                tilePos.y = (work->scroll.y + (f32)(work->scale * y) + FUN_00429fe0((f32)work->scale, 0)) - (f32)(work->scale * 2);
                            } else {
                                tilePos.x = (work->scroll.x + (f32)(work->scale * x) + FUN_0042a0d0((f32)work->scale, &work->position)) - (f32)(work->scale * 2);
                                tilePos.y = (work->scroll.y + (f32)(work->scale * y) + FUN_0042a180((f32)work->scale, &work->position)) - (f32)(work->scale * 2);
                            }
                            ((YSpriteWork *)tile->task->workData)->position = tilePos;
                        }
                    }
                    FUN_0042c0a0(task, 1, column, row, x, y);
                    FUN_0042c0a0(task, 2, column, row, x, y);
                    FUN_0042c0a0(task, 3, column, row, x, y);
                    FUN_0042cfc0(task, column, row, x, y);
                    FUN_0042dd90(task, column, row, x, y);
                    FUN_0042ea60(task, column, row, x, y);
                    FUN_0042f440(task, column, row, x, y);
                    if (DAT_007ce6c4 == 1 && K_Field_Get()->dungeonCells[row][column].patternId == 8 && K_Field_Get()->dungeonCells[row][column].placed == 1) {
                        FUN_00430270(&tint, work->markTask);
                        if (work->useFixedPosition == 0) {
                            mark.x = (work->scroll.x + (f32)(work->scale * x) + FUN_00429ef0((f32)work->scale, 0) - FUN_0042a3f0((f32)work->scale, &work->startPos) - (f32)(work->scale * 2)) + (f32)(work->scale / 2) - 6.0f;
                            mark.y = (work->scroll.y + (f32)(work->scale * y) + FUN_00429fe0((f32)work->scale, 0) - FUN_0042a4a0((f32)work->scale, &work->startPos) - (f32)(work->scale * 2)) + (f32)(work->scale / 2) - 6.0f;
                        } else {
                            mark.x = (work->scroll.x + (f32)(work->scale * x) + FUN_0042a0d0((f32)work->scale, &work->position) - FUN_0042a3f0((f32)work->scale, &work->startPos) - (f32)(work->scale * 2)) + (f32)(work->scale / 2) - 6.0f;
                            mark.y = (work->scroll.y + (f32)(work->scale * y) + FUN_0042a180((f32)work->scale, &work->position) - FUN_0042a4a0((f32)work->scale, &work->startPos) - (f32)(work->scale * 2)) + (f32)(work->scale / 2) - 6.0f;
                        }
                        FUN_00430220(work->markTask, mark);
                    }
                }
            }
        }
        FUN_0042cd80(task);
        break;
    }
    case 15:
        work->count = Y_Misc_RequestSmapFloorFiles(task, gMtScene->fldMajorId, gMtScene->fldMinorId);
        work->state = 0x10;
        break;
    case 16: {
        s32 loaded;

        i = 0;
        loaded = 0;
        for (; i < work->count; i++) {
            if (H_Cdvd_IsFileLoaded(work->cdvd[i]) == 1) {
                loaded++;
            }
        }
        if (loaded == work->count) {
            KwlnTask* sprite;

            FUN_0042ac60(task, gMtScene->fldMajorId, gMtScene->fldMinorId);
            rect2.width = 0x7E;
            rect2.height = 0x7E;
            if (work->fillTask != NULL) {
                work->fillTask = NULL;
            }
            sprite = Y_Misc_CreateBoxfillProcTask(task, work->scroll, 2);
            work->fillTask = sprite;
            Y_Misc_SetBoxfillRect(sprite, work->scroll, rect2);
            Y_Misc_SetBoxfillDepth(work->fillTask, 0xA);
            Y_Misc_SetBoxfillShown(work->fillTask, 1);
            for (i = 0; i < work->count; i++) {
                HCdvd **request = &work->cdvd[i];

                if (*request != NULL) {
                    H_Cdvd_Destroy(*request);
                    *request = NULL;
                }
            }
            work->state = 0x11;
        }
        break;
    }
    case 17:
        FUN_0042ba50(task);
        work->markerTask = Y_Misc_CreateSmapMaskDrawTask(task, work->scroll, work->unk_b28, 1);
        FUN_0042bc10(task);
        DAT_007ce6dc = 1;
        FUN_00430630(task);
        work->state = 0x12;
        break;
    case 18:
        Y_Misc_SetBoxfillShown(work->fillTask, 1);
        active = K_FldUnit_HasResources(&gFldUnitsPc[0]);
        if (active) {
            FUN_00456400(work->cursorTask, 1);
        }
        for (i = 0; i < work->count; i++) {
            ((YSpriteWork *)work->tile[0][i].task->workData)->unk_150 = 0;
        }
        FUN_0042adb0(task);
        FUN_0042b050(task);
        FUN_0042b540(task);
        break;
    case 19:
        return KWLNTASK_STOP;
    }
    if (gPads[HPAD_PORT_2].btn[0].justReleased & 0x10) {
        RwV3d probe;

        probe.x = 0.0f;
        probe.y = 0.0f;
        probe.z = 0.0f;
        printf("len = %f\n", FUN_00530da0(RwV3dLength(&probe)));
    }
    return NULL;
}

#pragma pop
// FUN_00429C60
void Y_Misc_DestroySmapDrawProcTask(KwlnTask *task)
{
    YSmapDrawWork *work;
    RwTexture **texture;
    MaestroRenderNode **handle;
    s32 i;

    work = task->workData;
    for (i = 0; i < 9; i++) {
        texture = &work->texture[i];
        if (*texture != NULL) {
            RwTextureDestroy(*texture);
            *texture = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        handle = &work->handle[i];
        if (*handle != NULL) {
            campD8SubmitSprite(*handle);
            *handle = NULL;
        }
    }
    RwFree(task->workData);
}

// FUN_00429D40
KwlnTask* Y_Misc_CreateSmapDrawProcTask(KwlnTask* parent, RwV2d scroll)
{
    YSmapDrawWork* work;
    KwlnTask* task;
    s16 slot;

    if (func_001ddd30() == 0) {
        return NULL;
    }
    work = RwCalloc(1, sizeof(*work), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, 0x106f, "y_smap draw proc", Y_Misc_UpdateSmapDrawProcTask, Y_Misc_DestroySmapDrawProcTask, work);
    work->scroll = scroll;
    work->state = 0;
    work->unk_9fe = 0;
    work->unk_9ff = 0;
    work->unk_b28 = 7;
    work->scale = 126 / work->unk_b28; /* The minimap image is 126 pixels across. */
    work->selected = -1;
    work->unk_b0a = 1;
    work->unk_9fc = 0;
    for (slot = 0; slot < 3; slot++) {
        s16* timer = &work->slotTimer[slot];
        *timer = 0;
    }
    work->useFixedPosition = 0;
    work->unk_864 = 0;
    uGpffffb9ec = 0;
    return task;
}

// FUN_00429E80
void FUN_00429e80(KwlnTask *task, u8 value)
{
    ((YSmapDrawWork *)task->workData)->unk_864 = value;
}

// FUN_00429E90
void FUN_00429e90(KwlnTask *task, u8 value)
{
    YSmapDrawWork *work;
    RwV3d pos;

    work = task->workData;
    work->useFixedPosition = value;
    pos = K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask);
    work->position = pos;
}

/* The eight cell-to-screen projections below share this tail: retail expands it inside each of them, and where it expands those
 * projections in turn (the five map-symbol drawers) the constant 2.0f is loaded after `delta` is formed, not before. */
static inline f32 Y_SmapProject(f32 size, f32 delta)
{
    f32 ratio;
    f32 half;

    ratio = size / 800.0f;
    half = size / 2.0f;
    return half + 0.0f - delta * ratio;
}

/* Retail expands these projections into the five tile-symbol drawers below (FUN_0042c0a0, FUN_0042cfc0, FUN_0042dd90, FUN_0042ea60, FUN_0042f440)
 * and keeps the standalone copies for the task update above, which sits before them in the unit and so still calls them. */
#pragma push
#pragma auto_inline on
// FUN_00429EF0
f32 FUN_00429ef0(f32 size, s8 slot)
{
    RwV3d pos = K_FldFrame_CtlGetPos(gFldUnitsPc[slot].resrc->collisCtlTask);
    f32 base;
    f32 delta;

    base = (f32)K_FldFrame_CtlGetXGrid(gFldUnitsPc[slot].resrc->collisCtlTask) * 800.0f - 400.0f;
    delta = pos.x - base;
    return (f32)(s32)Y_SmapProject(size, delta);
}

// FUN_00429FE0
f32 FUN_00429fe0(f32 size, s8 slot)
{
    RwV3d pos = K_FldFrame_CtlGetPos(gFldUnitsPc[slot].resrc->collisCtlTask);
    f32 base;
    f32 delta;

    base = (f32)K_FldFrame_CtlGetZGrid(gFldUnitsPc[slot].resrc->collisCtlTask) * 800.0f - 400.0f;
    delta = pos.z - base;
    return (f32)(s32)Y_SmapProject(size, delta);
}

// FUN_0042A0D0
f32 FUN_0042a0d0(f32 size, const RwV3d *position)
{
    RwV3d pos;
    f32 base;
    f32 delta;

    pos = *position;
    base = (f32)smapWorldToColumn(pos) * 800.0f - 400.0f;
    delta = pos.x - base;
    return (f32)(s32)Y_SmapProject(size, delta);
}

// FUN_0042A180
f32 FUN_0042a180(f32 size, const RwV3d *position)
{
    RwV3d pos;
    f32 base;
    f32 delta;

    pos = *position;
    base = (f32)smapWorldToRow(pos) * 800.0f - 400.0f;
    delta = pos.z - base;
    return (f32)(s32)Y_SmapProject(size, delta);
}

// FUN_0042A230
f32 FUN_0042a230(f32 size, s8 slot)
{
    RwV3d pos = K_FldFrame_CtlGetPos(gFldUnitsEc[slot].resrc->collisCtlTask);
    f32 base;
    f32 delta;

    base = (f32)K_FldFrame_CtlGetXGrid(gFldUnitsEc[slot].resrc->collisCtlTask) * 800.0f - 400.0f;
    delta = pos.x - base;
    return Y_SmapProject(size, delta);
}

// FUN_0042A310
f32 FUN_0042a310(f32 size, s8 slot)
{
    RwV3d pos = K_FldFrame_CtlGetPos(gFldUnitsEc[slot].resrc->collisCtlTask);
    f32 base;
    f32 delta;

    base = (f32)K_FldFrame_CtlGetZGrid(gFldUnitsEc[slot].resrc->collisCtlTask) * 800.0f - 400.0f;
    delta = pos.z - base;
    return Y_SmapProject(size, delta);
}

// FUN_0042A3F0
f32 FUN_0042a3f0(f32 size, const RwV3d *position)
{
    RwV3d pos;
    f32 base;
    f32 delta;

    pos = *position;
    base = (f32)smapWorldToColumn(pos) * 800.0f - 400.0f;
    delta = pos.x - base;
    return Y_SmapProject(size, delta);
}

// FUN_0042A4A0
f32 FUN_0042a4a0(f32 size, const RwV3d *position)
{
    RwV3d pos;
    f32 base;
    f32 delta;

    pos = *position;
    base = (f32)smapWorldToRow(pos) * 800.0f - 400.0f;
    delta = pos.z - base;
    return Y_SmapProject(size, delta);
}
#pragma pop

// FUN_0042A550
void FUN_0042a550(KwlnTask *task, s32 slot, s8 column, s8 row)
{
    YSmapDrawWork *work;
    s32 index;

    work = task->workData;
    index = FUN_00433810(column, row) & 0xff;
    if (index == 0) {
        index = 1;
        sSmapMarkedCells[row * 0x10 + column] = 1;
    } else {
        sSmapMarkedCells[index] = 1;
    }
    if (K_Field_Get()->dungeonCells[row][column].connections & 8) {
        index = FUN_00433810(column + 1, row) & 0xff;
        if (index == 0) {
            sSmapMarkedCells[row * 0x10 + column + 1] = 1;
        } else {
            sSmapMarkedCells[index] = 1;
        }
    }
    if (K_Field_Get()->dungeonCells[row][column].connections & 2) {
        index = FUN_00433810(column - 1, row) & 0xff;
        if (index == 0) {
            sSmapMarkedCells[row * 0x10 + column - 1] = 1;
        } else {
            sSmapMarkedCells[index] = 1;
        }
    }
    if (K_Field_Get()->dungeonCells[row][column].connections & 1) {
        index = FUN_00433810(column, row - 1) & 0xff;
        if (index == 0) {
            sSmapMarkedCells[(row - 1) * 0x10 + column] = 1;
        } else {
            sSmapMarkedCells[index] = 1;
        }
    }
    if (K_Field_Get()->dungeonCells[row][column].connections & 4) {
        index = FUN_00433810(column, row + 1) & 0xff;
        if (index == 0) {
            sSmapMarkedCells[(row + 1) * 0x10 + column] = 1;
        } else {
            sSmapMarkedCells[index] = 1;
        }
    }
    if ((s8)slot != 0) {
        if ((s8)FUN_00435260(slot) == 0) {
            if (FUN_004353f0(&gFldUnitsPc[(s8)slot]) != 1 && DAT_007ce6c8 == 0 &&
                sSmapMarkedCells[work->unk_b09 * 0x10 + work->unk_b08] == 1) {
                FUN_00456490(slot);
                DAT_007ce6c8 = 1;
            }
            if (DAT_007ce6c4 == 0) {
                if (work->unk_b0b == K_FldFrame_CtlGetXGrid(gFldUnitsPc[(s8)slot].resrc->collisCtlTask) &&
                    work->unk_b0c == K_FldFrame_CtlGetZGrid(gFldUnitsPc[(s8)slot].resrc->collisCtlTask)) {
                    if (FUN_0043c730(slot) == 1) {
                        if (FUN_004353f0(&gFldUnitsPc[(s8)slot]) != 1) {
                            FUN_00456450(slot);
                        }
                        DAT_007ce6c4 = 1;
                    }
                } else if (K_Field_Get()->dungeonCells[K_FldFrame_CtlGetZGrid(gFldUnitsPc[(s8)slot].resrc->collisCtlTask)]
                                                      [K_FldFrame_CtlGetXGrid(gFldUnitsPc[(s8)slot].resrc->collisCtlTask)].patternId == 8) {
                    DAT_007ce6c4 = 1;
                }
            }
        }
    } else if (FUN_004352e0() == 0 && DAT_007ce6c8 == 0 &&
               sSmapMarkedCells[work->unk_b09 * 0x10 + work->unk_b08] == 1) {
        DAT_007ce6c8 = 1;
    }
}

/* Y_Misc_RequestSmapFloorFiles picks the map section of a floor (major id 31.., minor id) and requests the texture of every
   section of the same category; returns how many were requested. */
#pragma push
/* measured: Y_Misc_RequestSmapFloorFiles 39 edit instructions -> 0.  opt_loop_invariants on with the plain `sSmapFloors[mapIndex]`
   at every use (122 edit instructions without it: the scaled index is formed once in the first loop's preheader, after
   `j = 0`, 0x0042aaac, and added index first); opt_lifetimes on with one counter for both section loops (24 without
   it: the second loop's counter is coloured ahead of the hoisted index, $s1/$s2). */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0042AA40
s8 Y_Misc_RequestSmapFloorFiles(KwlnTask* task, s32 id, s32 minorId)
{
    YSmapDrawWork* work;
    s8 mapIndex;
    s32 i;
    s32 j;
    s32 count;
    s8 category;

    work = task->workData;
    mapIndex = id - 0x1f;
    for (i = 0; i < 10; i++) {
        work->slot[i] = -1;
    }
    work->selected = -1;
    for (j = 0; j < sSmapFloors[mapIndex].count; j++) {
        if (id == sSmapFloors[mapIndex].entry[j].primary &&
            minorId == sSmapFloors[mapIndex].entry[j].secondary) {
            work->selected = j;
        }
    }
    if (work->selected != -1) {
        category = sSmapFloors[mapIndex].entry[work->selected].category;
    } else {
        return 0;
    }
    for (j = 0, count = 0; j < sSmapFloors[mapIndex].count; j++) {
        if (category == sSmapFloors[mapIndex].entry[j].category) {
            for (i = 0; i < 0xff; i++) {
                sSmapFloorFilePath[i] = 0;
            }
            work->slot[count] = j;
            sprintf(sSmapFloorFilePath, "smap/s%03d_%03d.tmx", id, sSmapFloors[mapIndex].entry[j].secondary);
            work->cdvd[count] = H_Cdvd_Request(sSmapFloorFilePath, 0);
            count++;
        }
    }
    return count;
}
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma pop
/* FUN_0042ac60 reads the textures Y_Misc_RequestSmapFloorFiles requested: the sections of the selected one's category, in order. */
#pragma push
/* measured: FUN_0042ac60 31 edit instructions without opt_loop_invariants, 0 with (the scaled floor index is formed in
   the loop's preheader).  Written like Y_Misc_RequestSmapFloorFiles, with the plain `sSmapFloors[mapIndex]` at every use; the earlier
   body reached the same bytes through three integer pointer sums. */
#pragma opt_loop_invariants on
// FUN_0042AC60
void FUN_0042ac60(KwlnTask* task, s32 id, s32 minorId)
{
    YSmapDrawWork* work;
    s8 mapIndex;
    s32 i;
    s32 j;
    s32 count;
    s8 category;

    work = task->workData;
    mapIndex = id - 0x1f;
    category = sSmapFloors[mapIndex].entry[work->selected].category;
    for (j = 0, count = 0; j < sSmapFloors[mapIndex].count; j++) {
        if (category == sSmapFloors[mapIndex].entry[j].category) {
            for (i = 0; i < 0xff; i++) {
                sSmapFloorTexturePath[i] = 0;
            }
            sprintf(sSmapFloorTexturePath, "smap/s%03d_%03d", id, sSmapFloors[mapIndex].entry[j].secondary);
            work->texture[count] = RwTextureRead(sSmapFloorTexturePath, 0);
            count++;
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

static const RwV3d sSmapRotationAxis = { 0.0f, 1.0f, 0.0f };
/* The party and enemy arrow drawers rotate about their own copy of the same axis (retail 006B44D0 / 006B44E0, one per drawer). */
static const RwV3d sSmapPartyArrowAxis = { 0.0f, 1.0f, 0.0f };
static const RwV3d sSmapEnemyArrowAxis = { 0.0f, 1.0f, 0.0f };

#pragma push
/* measured: FUN_0042adb0 edit instructions 1 -> 0 with opt_loop_invariants on (hoists the projection out of the tile loop). The centre is initialised
 * from the call (call temporary, then copy), which keeps the snapshot without the propagation / constant-pull pragmas an earlier form needed. */
#pragma opt_loop_invariants on
// FUN_0042ADB0
void FUN_0042adb0(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    YajimaVec2 projected;
    RwV3d center = K_FldFrame_CtlGetPos(gFldUnitsPc[FLDUNIT_PC_HERO].resrc->collisCtlTask);
    RwV3d axis;
    RwV3d delta;
    RwV3d transformed;
    RwMatrix *matrix;
    s32 i;
    s16 selected;
    f32 x;
    f32 y;

    axis = sSmapRotationAxis;
    if (work->useFixedPosition == 1) {
        center = work->position;
    }
    matrix = RwMatrixCreate();
    RwMatrixSetIdentity(matrix);
    RwMatrixRotate(matrix, &axis,
                   sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].cursorRotation,
                   rwCOMBINEPOSTCONCAT);
    delta.x = work->unk_ba4.x - center.x;
    delta.y = work->unk_ba4.y - center.y;
    delta.z = work->unk_ba4.z - center.z;
    RwV3dTransformPoint(&transformed, &delta, matrix);
    selected = work->selected;
    x = (63.0f - (2.25f * ((work->unk_ba4.x - transformed.x) -
                             sSmapFloors[gMtScene->fldMajorId - 31].entry[selected].originX)) / 100.0f) -
        sSmapFloors[gMtScene->fldMajorId - 31].entry[selected].textureX;
    y = (63.0f - (2.25f * ((work->unk_ba4.z - transformed.z) -
                             sSmapFloors[gMtScene->fldMajorId - 31].entry[selected].originZ)) / 100.0f) -
        sSmapFloors[gMtScene->fldMajorId - 31].entry[selected].textureY;
    for (i = 0; i < work->count; i++) {
        YSpriteWork *sprite;

        projected.x = work->tileOffset[i].x + x;
        projected.y = work->tileOffset[i].y + y;
        sprite = work->tile[0][i].task->workData;
        sprite->position = projected;
    }
    RwMatrixDestroy(matrix);
}
#pragma pop

#pragma push
/* measured: FUN_0042b050 edit instructions 106 -> 0 with opt_loop_invariants on (the centre z is held across the party loop). */
#pragma opt_loop_invariants on
// FUN_0042B050
void FUN_0042b050(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    RwV3d center = K_FldFrame_CtlGetPos(gFldUnitsPc[FLDUNIT_PC_HERO].resrc->collisCtlTask);
    RwV3d position;
    RwV3d axis;
    RwV3d delta;
    YajimaVec2 offset;
    s32 i;
    RwMatrix *matrix;
    MaestroRenderNode *sprite;
    f32 baseX;
    f32 baseY;

    axis = sSmapPartyArrowAxis;
    if (work->useFixedPosition == 1) {
        center = work->position;
    }
    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            matrix = RwMatrixCreate();
            RwMatrixSetIdentity(matrix);
            position = K_FldFrame_CtlGetPos(gFldUnitsPc[i].resrc->collisCtlTask);
            RwMatrixRotate(matrix, &axis, sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].cursorRotation,
                           rwCOMBINEPOSTCONCAT);
            offset.x = work->unk_ba4.x - (sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].originX - position.x);
            offset.y = work->unk_ba4.z - (sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].originZ - position.z);
            offset.x = (2.25f * offset.x) / 100.0f;
            offset.y = (2.25f * offset.y) / 100.0f;
            baseX = 63.0f - (2.25f * offset.x) / 100.0f;
            baseY = 63.0f - (2.25f * offset.y) / 100.0f;
            delta.x = position.x - center.x;
            delta.z = position.z - center.z;
            delta.x = (2.25f * delta.x) / 100.0f;
            delta.z = (2.25f * delta.z) / 100.0f;
            delta.y = 0.0f;
            RwV3dTransformPoint(&delta, &delta, matrix);
            sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 7);
            sprite->depth = 2.0f;
            sprite->x = (delta.x + (work->scroll.x + baseX)) - func_001126b0(sprite) / 2.0f;
            sprite->y = (delta.z + (work->scroll.y + baseY)) - func_00112740(sprite) / 2.0f;
            sprite->alphaCutoff = 0xff;
            if (work->scroll.x < 8.0f + ((delta.x + (work->scroll.x + baseX)) - func_001126b0(sprite) / 2.0f)) {
                if (work->scroll.y < 8.0f + ((delta.z + (work->scroll.y + baseY)) - func_00112740(sprite) / 2.0f)) {
                    if (!(126.0f + work->scroll.x <= 12.0f + ((delta.x + (work->scroll.x + baseX)) - func_001126b0(sprite) / 2.0f))) {
                        if (!(126.0f + work->scroll.y <= 12.0f + ((delta.z + (work->scroll.y + baseY)) - func_00112740(sprite) / 2.0f))) {
                            sprite->alphaCutoff = 0;
                        }
                    }
                }
            }
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
            RwMatrixDestroy(matrix);
        }
    }
}
#pragma pop

#pragma push
/* measured: FUN_0042b540 edit instructions 106 -> 0 with opt_loop_invariants on (as FUN_0042b050). */
#pragma opt_loop_invariants on
// FUN_0042B540
void FUN_0042b540(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    RwV3d center = K_FldFrame_CtlGetPos(gFldUnitsPc[FLDUNIT_PC_HERO].resrc->collisCtlTask);
    RwV3d position;
    RwV3d axis;
    RwV3d delta;
    YajimaVec2 offset;
    s32 i;
    RwMatrix *matrix;
    MaestroRenderNode *sprite;
    f32 baseX;
    f32 baseY;

    axis = sSmapEnemyArrowAxis;
    if (work->useFixedPosition == 1) {
        center = work->position;
    }
    for (i = 0; i < FLDUNIT_EC_MAX; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1) {
            matrix = RwMatrixCreate();
            RwMatrixSetIdentity(matrix);
            position = K_FldFrame_CtlGetPos(gFldUnitsEc[i].resrc->collisCtlTask);
            RwMatrixRotate(matrix, &axis, sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].cursorRotation,
                           rwCOMBINEPOSTCONCAT);
            offset.x = work->unk_ba4.x - (sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].originX - position.x);
            offset.y = work->unk_ba4.z - (sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].originZ - position.z);
            offset.x = (2.25f * offset.x) / 100.0f;
            offset.y = (2.25f * offset.y) / 100.0f;
            baseX = 63.0f - (2.25f * offset.x) / 100.0f;
            baseY = 63.0f - (2.25f * offset.y) / 100.0f;
            delta.x = position.x - center.x;
            delta.z = position.z - center.z;
            delta.x = (2.25f * delta.x) / 100.0f;
            delta.z = (2.25f * delta.z) / 100.0f;
            delta.y = 0.0f;
            RwV3dTransformPoint(&delta, &delta, matrix);
            sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xb);
            sprite->depth = 2.0f;
            sprite->x = (delta.x + (work->scroll.x + baseX)) - func_001126b0(sprite) / 2.0f;
            sprite->y = (delta.z + (work->scroll.y + baseY)) - func_00112740(sprite) / 2.0f;
            sprite->alphaCutoff = 0xff;
            if (work->scroll.x < 8.0f + ((delta.x + (work->scroll.x + baseX)) - func_001126b0(sprite) / 2.0f)) {
                if (work->scroll.y < 8.0f + ((delta.z + (work->scroll.y + baseY)) - func_00112740(sprite) / 2.0f)) {
                    if (!(126.0f + work->scroll.x <= 12.0f + ((delta.x + (work->scroll.x + baseX)) - func_001126b0(sprite) / 2.0f))) {
                        if (!(126.0f + work->scroll.y <= 12.0f + ((delta.z + (work->scroll.y + baseY)) - func_00112740(sprite) / 2.0f))) {
                            sprite->alphaCutoff = 0;
                        }
                    }
                }
            }
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
            RwMatrixDestroy(matrix);
        }
    }
}
#pragma pop

// FUN_0042BA30


s32 FUN_0042ba30(void)



{

  return cGpffffb9ec == '\x01';

}

/* FUN_0042ba50 creates the sprites of the floor overlay: one per texture, placed at the map scroll plus the floor
   entry's texture offset. */
#pragma push
/* measured: FUN_0042ba50 67 edit instructions without opt_loop_invariants, 0 with (`work + i * 8` is formed once per
   pass, base first, and serves the tile offset and the tile, 0x0042ba88).  The four colour bytes are one assignment:
   retail stores a, g, b, r in that order inside the loop (0x0042bb44); four statements are hoisted out of it behind a
   count test (96 edit instructions), as y_stparts.c's colour fills are written. */
#pragma opt_loop_invariants on
// FUN_0042BA50
void FUN_0042ba50(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    YSpriteRect rect;
    RwRGBA color;
    s32 i;

    for (i = 0; i < work->count; i++) {
        work->tileOffset[i].x = work->scroll.x + sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].textureX;
        work->tileOffset[i].y = work->scroll.y + sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].textureY;
        rect.height = work->texture[i]->raster->height;
        rect.width = work->texture[i]->raster->width;
        color.r = color.b = color.g = color.a = 0xff;
        work->tile[0][i].task = FUN_00427bf0(task, work->texture[i], work->tileOffset[i], color, 5.0f,
                                             sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].width,
                                             sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].height,
                                             sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].width / (f32)rect.width,
                                             sSmapFloors[gMtScene->fldMajorId - 31].entry[work->slot[i]].height / (f32)rect.height,
                                             &rect);
    }
}
#pragma opt_loop_invariants reset
#pragma pop

#pragma push
/* Keep common dimensions and hoist the visible flag (nd 9 -> 0). */
#pragma opt_common_subs on
#pragma opt_loop_invariants on
// FUN_0042BC10
void FUN_0042bc10(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    YajimaVec2 offset;
    s32 i;

    if (gFldUnitsPc[FLDUNIT_PC_HERO].genusBase != NULL) {
        if (work->cursorTask != NULL) {
            work->cursorTask = NULL;
        }
        offset = func_00423fe0(0, 0x7e, 0x7e, 0x20, 0x20);
        work->cursorPos.x = work->scroll.x + offset.x;
        work->cursorPos.y = work->scroll.y + offset.y;
        work->cursorTask = Y_StParts_CreateSmapSymbolDirpTask(task, work->cursorPos.x, work->cursorPos.y, 0x20, 0x20, 1.0f);
        FUN_004563c0(work->cursorTask, work->selected);
        FUN_004563d0(work->cursorTask, work->scroll);
        Y_StParts_SetIconRotation(work->cursorTask, sSmapFloors[gMtScene->fldMajorId - 31].entry[work->selected].cursorRotation);
        work->unk_ba4.x = 0.0f;
        work->unk_ba4.z = 0.0f;
        FUN_0042adb0(task);
        for (i = 0; i < work->count; i++) {
            YSmapTile *tile = &work->tile[0][i];
            ((YSpriteWork *)tile->task->workData)->unk_150 = 1;
        }
    }
}
#pragma pop

/* FUN_0042bd80 creates the tile sprite of every placed dungeon cell of the 16x16 mini map. */
#pragma push
/* measured: FUN_0042bd80 42 edit instructions -> 15 with opt_loop_invariants on, no `tile` pointer local (the tile is
   spelled `work->tile[row][column]` at each use) and `column` declared before `row`; 15 -> 0 with opt_dead_assignments off
   and the cell address the original takes without using it (below).  Without that pragma the assignment is removed
   before the index temporaries are placed (15 edits), and a bare `K_Field_Get();` statement measures 15 either way. */
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
// FUN_0042BD80
void FUN_0042bd80(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    s32 column;
    s32 row;
    FieldDungeonCell *cell;

    for (row = 0; row < 0x10; row++) {
        for (column = 0; column < 0x10; column++) {
            if (K_Field_Get()->dungeonCells[row][column].occupied == 1) {
                if (K_Field_Get()->dungeonCells[row][column].placed == 1) {
                    if (work->tile[row][column].task != NULL) {
                        work->tile[row][column].task = NULL;
                    }
                    /* Unused in the original; retail keeps the call and its index: the K_Field_Get() call whose result
                       is dropped at 0x0042be44, and `column << 4` formed for it in a new register just before
                       (0x0042be40), which the pattern test and both arms then share. */
                    cell = &K_Field_Get()->dungeonCells[row][column];
                    if (K_Field_Get()->dungeonCells[row][column].patternId < 5) {
                        work->tile[row][column].task = Y_Misc_CreateTmxDispProcTask(task, gSmapTexture[K_Field_Get()->dungeonCells[row][column].patternId],
                                                  K_Field_Get()->dungeonCells[row][column].patternId,
                                                  K_Field_Get()->dungeonCells[row][column].direction, 0.625f, 0.625f);
                    } else {
                        work->tile[row][column].task = Y_Misc_CreateTmxDispProcTask(task, gSmapTexture[K_Field_Get()->dungeonCells[row][column].patternId],
                                                  K_Field_Get()->dungeonCells[row][column].patternId,
                                                  K_Field_Get()->dungeonCells[row][column].direction, 0.59375f, 0.59375f);
                    }
                    ((YSpriteWork *)work->tile[row][column].task->workData)->unk_150 = 1;
                    work->tile[row][column].unk_04 = 0;
                }
            }
        }
    }
}
#pragma opt_loop_invariants reset
#pragma opt_dead_assignments reset
#pragma pop

// FUN_0042BFD0
void FUN_0042bfd0(KwlnTask *task)
{
    YSmapDrawWork *work;
    YajimaVec2 offset;
    s32 ready;

    work = task->workData;
    ready = K_FldUnit_HasResources(&gFldUnitsPc[FLDUNIT_PC_HERO]);
    if (ready) {
        if (work->cursorTask != NULL) {
            work->cursorTask = NULL;
        }
        offset = func_00423fe0(0, 0x7e, 0x7e, 0x20, 0x20);
        work->cursorPos.x = work->scroll.x + offset.x;
        work->cursorPos.y = work->scroll.y + offset.y;
        work->cursorTask = Y_StParts_CreateSmapSymbolDirpTask(task, work->cursorPos.x, work->cursorPos.y, 0x20, 0x20, 1.0f);
    }
}

#pragma push
/* measured: FUN_0042c0a0 edit instructions 18 -> 0 with opt_lifetimes on (the sprite and position pointers take the retail registers). */
#pragma opt_lifetimes on
// FUN_0042C0A0
void FUN_0042c0a0(KwlnTask *task, s8 slot, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    MaestroRenderNode *sprite;
    f32 pulse;

    if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1 && column == K_FldFrame_CtlGetXGrid(gFldUnitsPc[slot].resrc->collisCtlTask) &&
        row == K_FldFrame_CtlGetZGrid(gFldUnitsPc[slot].resrc->collisCtlTask)) {
        if (work->useFixedPosition == 0) {
            work->partyPos[slot - 1].x = (f32)(work->scale / 2) +
                       (((work->scroll.x + (f32)(work->scale * x) - FUN_00429ef0((f32)work->scale, slot) + FUN_00429ef0((f32)work->scale, 0))) -
                        (f32)(work->scale * 2)) - 8.0f;
            work->partyPos[slot - 1].y = (f32)(work->scale / 2) +
                       (((work->scroll.y + (f32)(work->scale * y) - FUN_00429fe0((f32)work->scale, slot) + FUN_00429fe0((f32)work->scale, 0))) -
                        (f32)(work->scale * 2)) - 8.0f;
        } else {
            work->partyPos[slot - 1].x = (f32)(work->scale / 2) +
                       (((work->scroll.x + (f32)(work->scale * x) - FUN_00429ef0((f32)work->scale, slot) + FUN_0042a0d0((f32)work->scale, &work->position))) -
                        (f32)(work->scale * 2)) - 8.0f;
            work->partyPos[slot - 1].y = (f32)(work->scale / 2) +
                       (((work->scroll.y + (f32)(work->scale * y) - FUN_00429fe0((f32)work->scale, slot) + FUN_0042a180((f32)work->scale, &work->position))) -
                        (f32)(work->scale * 2)) - 8.0f;
        }
        if (work->scroll.x < 8.0f + work->partyPos[slot - 1].x) {
            if (work->scroll.y < 8.0f + work->partyPos[slot - 1].y) {
                if (!(126.0f + work->scroll.x <= 12.0f + work->partyPos[slot - 1].x) &&
                    !(126.0f + work->scroll.y <= 12.0f + work->partyPos[slot - 1].y)) {
                    work->unk_938[slot - 1] = 1;
                    if (datGetBadStatusNoDown(gFldUnitsPc[slot].charId) & UNIT_BADSTATUS_POISON) {
                        pulse = sinf(sPartyPulseScaleRate * (f32)work->slotTimer[slot - 1]) * -128.0f + 128.0f;
                        work->slotTimer[slot - 1]++;
                        if (work->slotTimer[slot - 1] > 0x28) {
                            work->slotTimer[slot - 1] = 0;
                        }
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xa);
                        sprite->depth = 3.0f;
                        sprite->x = 3.0f + work->partyPos[slot - 1].x;
                        sprite->y = 3.0f + work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = (u8)pulse;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 8);
                        sprite->depth = 2.0f;
                        sprite->x = work->partyPos[slot - 1].x;
                        sprite->y = work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = 0;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    } else if (datGetBadStatusNoDown(gFldUnitsPc[slot].charId) & UNIT_BADSTATUS_DEAD) {
                        pulse = sinf(sPartyPulseScaleRate * (f32)work->slotTimer[slot - 1]) * -128.0f + 128.0f;
                        work->slotTimer[slot - 1]++;
                        if (work->slotTimer[slot - 1] > 0x28) {
                            work->slotTimer[slot - 1] = 0;
                        }
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xa);
                        sprite->depth = 3.0f;
                        sprite->x = 3.0f + work->partyPos[slot - 1].x;
                        sprite->y = 3.0f + work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = (u8)pulse;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 9);
                        sprite->depth = 2.0f;
                        sprite->x = work->partyPos[slot - 1].x;
                        sprite->y = work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = 0;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    } else {
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 7);
                        sprite->depth = 2.0f;
                        sprite->x = work->partyPos[slot - 1].x;
                        sprite->y = work->partyPos[slot - 1].y;
                        sprite->alphaCutoff = 0;
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    }
                }
            }
        }
    }
}
#pragma pop


void func_00430780(f32 unusedNominalSize, YajimaVec2 position, s32 x, s32 y, s32 frame);

#pragma push
/* Keep the party position and strip bound outside the pulse loop. */
#pragma opt_loop_invariants on
// FUN_0042CD80
void FUN_0042cd80(KwlnTask *task)
{
    YSmapDrawWork *work = task->workData;
    s32 slot;
    s32 strip;

    for (slot = 0; slot < 3; slot++) {
        if (work->unk_938[slot] == 1 && FUN_0043a230(slot + 1) == 1) {
            for (strip = slot * 5; strip < (slot + 1) * 5; strip++) {
                s8 *frame = &work->counter[strip];
                s16 *y = &work->offsetY[strip];
                s16 *x = &work->offsetX[strip];
                s8 *delay;

                func_00430780(8.0f, work->partyPos[slot], (s8)*x, (s8)*y, *frame);
                delay = &work->delay[strip];
                if (*delay <= 0) {
                    work->counter[strip]++;
                    if (work->counter[strip] > 20) {
                        *x = 8.0f - (f32)(RpRandom() & 0xf);
                        *y = 8.0f - (f32)(RpRandom() & 0xf);
                        *frame = 0;
                        *delay = 4;
                    }
                } else {
                    (*delay)--;
                }
            }
        }
    }
}
#pragma pop

/* measured: FUN_0042cfc0 edit instructions 262 -> 0 with opt_loop_invariants on (the unit pointer, resource pointer and entry base stay in registers). */
#pragma opt_loop_invariants on
// FUN_0042CFC0
void FUN_0042cfc0(KwlnTask *task, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    s32 i;
    FldUnit *unit;
    MaestroRenderNode *sprite;
    f32 pulse;

    for (i = 0; i < FLDUNIT_EC_MAX; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1 && column == K_FldFrame_CtlGetXGrid(gFldUnitsEc[i].resrc->collisCtlTask) &&
            row == K_FldFrame_CtlGetZGrid(gFldUnitsEc[i].resrc->collisCtlTask)) {
            if (work->useFixedPosition == 0) {
                work->enemyPos[i].x = (f32)(work->scale / 2) +
                           (((work->scroll.x + (f32)(work->scale * x) - FUN_0042a230((f32)work->scale, i) + FUN_00429ef0((f32)work->scale, 0))) -
                            (f32)(work->scale * 2)) - 8.0f;
                work->enemyPos[i].y = (f32)(work->scale / 2) +
                           (((work->scroll.y + (f32)(work->scale * y) - FUN_0042a310((f32)work->scale, i) + FUN_00429fe0((f32)work->scale, 0))) -
                            (f32)(work->scale * 2)) - 8.0f;
            } else {
                work->enemyPos[i].x = (f32)(work->scale / 2) +
                           (((work->scroll.x + (f32)(work->scale * x) - FUN_0042a230((f32)work->scale, i) + FUN_0042a0d0((f32)work->scale, &work->position))) -
                            (f32)(work->scale * 2)) - 8.0f;
                work->enemyPos[i].y = (f32)(work->scale / 2) +
                           (((work->scroll.y + (f32)(work->scale * y) - FUN_0042a310((f32)work->scale, i) + FUN_0042a180((f32)work->scale, &work->position))) -
                            (f32)(work->scale * 2)) - 8.0f;
            }
            unit = &gFldUnitsEc[i];
            if (K_FldEvent_AreUnitsWithinDist(unit, &gFldUnitsPc[0], 2000.0f) == 1) {
                if (unit->enemyKind == 4) {
                    pulse = sinf(sPartyPulseShadeRate * (f32)work->unk_9fc) * -100.0f + 100.0f;
                    work->unk_9fc++;
                    if (work->unk_9fc > 0x14) {
                        work->unk_9fc = 0;
                    }
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xb);
                    sprite->depth = 2.0f;
                    sprite->x = work->enemyPos[i].x;
                    sprite->y = work->enemyPos[i].y;
                    sprite->alphaCutoff = (u8)pulse;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                } else {
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xb);
                    sprite->depth = 2.0f;
                    sprite->x = work->enemyPos[i].x;
                    sprite->y = work->enemyPos[i].y;
                    sprite->alphaCutoff = 0;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                }
            } else if (gFldUnitsEc[i].resrc != NULL) {
                work->enemyPos[i].x = (2.0f + ((f32)(work->scale / 4) + (work->scroll.x + FUN_00429ef0((f32)work->scale, 0) - FUN_0042a230((f32)work->scale, i)))) - (f32)(work->scale * 2);
                work->enemyPos[i].y = (2.0f + ((f32)(work->scale / 4) + (work->scroll.y + FUN_00429fe0((f32)work->scale, 0) - FUN_0042a310((f32)work->scale, i)))) - (f32)(work->scale * 2);
                gUnitCtlState[i] = 0;
            }
        }
    }
}
#pragma opt_loop_invariants reset

#pragma push
/* measured: FUN_0042dd90 edit instructions 263 -> 0 with opt_loop_invariants on (the cell pointer and the sign-extended column/row are hoisted);
 * the screen position stays one YajimaVec2 so both floats take the retail registers. */
#pragma opt_loop_invariants on
// FUN_0042DD90
void FUN_0042dd90(KwlnTask *task, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    s32 i;
    MaestroRenderNode *sprite;
    YajimaVec2 screen;
    RwV3d delta;

    for (i = 0; i < 8; i++) {
        if (gSmapMarkers[i].active != 0) {
            if (column == smapWorldToColumn(gSmapMarkers[i].position) && row == smapWorldToRow(gSmapMarkers[i].position)) {
                if (work->useFixedPosition == 0) {
                    screen.x = (f32)(work->scale / 2) +
                              (((work->scroll.x + (f32)(work->scale * x) - FUN_0042a3f0((f32)work->scale, &gSmapMarkers[i].position) + FUN_00429ef0((f32)work->scale, 0))) -
                               (f32)(work->scale * 2)) - 8.0f;
                    screen.y = (f32)(work->scale / 2) +
                              (((work->scroll.y + (f32)(work->scale * y) - FUN_0042a4a0((f32)work->scale, &gSmapMarkers[i].position) + FUN_00429fe0((f32)work->scale, 0))) -
                               (f32)(work->scale * 2)) - 8.0f;
                } else {
                    screen.x = (f32)(work->scale / 2) +
                              (((work->scroll.x + (f32)(work->scale * x) - FUN_0042a3f0((f32)work->scale, &gSmapMarkers[i].position) + FUN_0042a0d0((f32)work->scale, &work->position))) -
                               (f32)(work->scale * 2)) - 8.0f;
                    screen.y = (f32)(work->scale / 2) +
                              (((work->scroll.y + (f32)(work->scale * y) - FUN_0042a4a0((f32)work->scale, &gSmapMarkers[i].position) + FUN_0042a180((f32)work->scale, &work->position))) -
                               (f32)(work->scale * 2)) - 8.0f;
                }
                switch (gSmapMarkers[i].active) {
                case 1:
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 7);
                    sprite->depth = 2.0f;
                    sprite->x = screen.x;
                    sprite->y = screen.y;
                    sprite->alphaCutoff = 0xff;
                    if (work->scroll.x < 8.0f + screen.x) {
                        if (work->scroll.y < 8.0f + screen.y) {
                            if (!(126.0f + work->scroll.x <= 12.0f + screen.x) && !(126.0f + work->scroll.y <= 12.0f + screen.y)) {
                                sprite->alphaCutoff = 0;
                            }
                        }
                    }
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    break;
                case 2:
                    delta.x = gSmapMarkers[i].position.x - K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask).x;
                    delta.y = gSmapMarkers[i].position.y - K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask).y;
                    delta.z = gSmapMarkers[i].position.z - K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask).z;
                    if (RwV3dLength(&delta) < 2000.0f) {
                        sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xb);
                        sprite->depth = 2.0f;
                        sprite->x = screen.x;
                        sprite->y = screen.y;
                        sprite->alphaCutoff = 0xff;
                        if (work->scroll.x < 8.0f + screen.x) {
                            if (work->scroll.y < 8.0f + screen.y) {
                                if (!(126.0f + work->scroll.x <= 12.0f + screen.x) && !(126.0f + work->scroll.y <= 12.0f + screen.y)) {
                                    sprite->alphaCutoff = 0;
                                }
                            }
                        }
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    }
                    break;
                case 3:
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xc);
                    sprite->depth = 3.0f;
                    sprite->x = screen.x;
                    sprite->y = screen.y;
                    sprite->alphaCutoff = 0xff;
                    if (work->scroll.x < 8.0f + screen.x) {
                        if (work->scroll.y < 8.0f + screen.y) {
                            if (!(126.0f + work->scroll.x <= 12.0f + screen.x) && !(126.0f + work->scroll.y <= 12.0f + screen.y)) {
                                if ((FUN_00433810(column, row) & 0xff) == 0) {
                                    if (sSmapMarkedCells[row * 0x10 + column] == 1) {
                                        sprite->alphaCutoff = 0;
                                    }
                                } else if (sSmapMarkedCells[FUN_00433810(column, row) & 0xff] == 1) {
                                    sprite->alphaCutoff = 0;
                                }
                            }
                        }
                    }
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    break;
                case 4:
                    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 5);
                    sprite->depth = 3.0f;
                    sprite->x = screen.x;
                    sprite->y = screen.y;
                    sprite->alphaCutoff = 0xff;
                    if (work->scroll.x < 8.0f + screen.x) {
                        if (work->scroll.y < 8.0f + screen.y) {
                            if (!(126.0f + work->scroll.x <= 12.0f + screen.x) && !(126.0f + work->scroll.y <= 12.0f + screen.y)) {
                                if ((FUN_00433810(column, row) & 0xff) == 0) {
                                    if (sSmapMarkedCells[row * 0x10 + column] == 1) {
                                        sprite->alphaCutoff = 0;
                                    }
                                } else if (sSmapMarkedCells[FUN_00433810(column, row) & 0xff] == 1) {
                                    sprite->alphaCutoff = 0;
                                }
                            }
                        }
                    }
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    break;
                }
            }
        }
    }
}
#pragma pop

/* measured: FUN_0042ea60 edit instructions 246 -> 0 with opt_loop_invariants on (the cell pointer and the sign-extended column/row are hoisted). */
#pragma opt_loop_invariants on
// FUN_0042EA60
void FUN_0042ea60(KwlnTask *task, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    s32 i;
    MaestroRenderNode *sprite;

    for (i = 0; i < 0x20; i++) {
        if (gFldObjects[i].active != 0) {
            if (column == smapWorldToColumn(gFldObjects[i].spawn.vec100) && row == smapWorldToRow(gFldObjects[i].spawn.vec100)) {
                sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0xc);
                if (work->useFixedPosition == 0) {
                    work->objectPos[i].x = (f32)(work->scale / 2) +
                               (((work->scroll.x + (f32)(work->scale * x) + FUN_00429ef0((f32)work->scale, 0)) -
                                 FUN_0042a3f0((f32)work->scale, &gFldObjects[i].spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               func_001126b0(sprite) / 2.0f;
                    work->objectPos[i].y = (f32)(work->scale / 2) +
                               (((work->scroll.y + (f32)(work->scale * y) + FUN_00429fe0((f32)work->scale, 0)) -
                                 FUN_0042a4a0((f32)work->scale, &gFldObjects[i].spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               func_00112740(sprite) / 2.0f;
                } else {
                    work->objectPos[i].x = (f32)(work->scale / 2) +
                               (((work->scroll.x + (f32)(work->scale * x) + FUN_0042a0d0((f32)work->scale, &work->position)) -
                                 FUN_0042a3f0((f32)work->scale, &gFldObjects[i].spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               func_001126b0(sprite) / 2.0f;
                    work->objectPos[i].y = (f32)(work->scale / 2) +
                               (((work->scroll.y + (f32)(work->scale * y) + FUN_0042a180((f32)work->scale, &work->position)) -
                                 FUN_0042a4a0((f32)work->scale, &gFldObjects[i].spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               func_00112740(sprite) / 2.0f;
                }
                sprite->depth = 3.0f;
                sprite->x = work->objectPos[i].x;
                sprite->y = work->objectPos[i].y;
                sprite->alphaCutoff = 0xff;
                if (work->scroll.x < 8.0f + work->objectPos[i].x) {
                    if (work->scroll.y < 8.0f + work->objectPos[i].y) {
                        if (!(126.0f + work->scroll.x <= 12.0f + work->objectPos[i].x) &&
                            !(126.0f + work->scroll.y <= 12.0f + work->objectPos[i].y)) {
                            if ((FUN_00433810(column, row) & 0xff) == 0) {
                                if (sSmapMarkedCells[row * 0x10 + column] == 1) {
                                    sprite->alphaCutoff = 0;
                                }
                            } else if (sSmapMarkedCells[FUN_00433810(column, row) & 0xff] == 1) {
                                sprite->alphaCutoff = 0;
                            }
                        }
                    }
                }
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
        }
    }
}
#pragma opt_loop_invariants reset

// FUN_0042F440
void FUN_0042f440(KwlnTask *task, s16 column, s16 row, s32 x, s32 y)
{
    YSmapDrawWork *work = task->workData;
    MaestroRenderNode *sprite;

    if (gFldDungeonTeleport.state == 1) {
        if (column == smapWorldToColumn(gFldDungeonTeleport.spawn.vec100) && row == smapWorldToRow(gFldDungeonTeleport.spawn.vec100)) {
            {
                sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 5);
                if (work->useFixedPosition == 0) {
                    work->markerPos.x = (f32)(work->scale / 2) +
                               (((work->scroll.x + (f32)(work->scale * x) + FUN_00429ef0((f32)work->scale, 0)) -
                                 FUN_0042a3f0((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               func_001126b0(sprite) / 2.0f;
                    work->markerPos.y = (f32)(work->scale / 2) +
                               (((work->scroll.y + (f32)(work->scale * y) + FUN_00429fe0((f32)work->scale, 0)) -
                                 FUN_0042a4a0((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               func_00112740(sprite) / 2.0f;
                } else {
                    work->markerPos.x = (f32)(work->scale / 2) +
                               (((work->scroll.x + (f32)(work->scale * x) + FUN_0042a0d0((f32)work->scale, &work->position)) -
                                 FUN_0042a3f0((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               func_001126b0(sprite) / 2.0f;
                    work->markerPos.y = (f32)(work->scale / 2) +
                               (((work->scroll.y + (f32)(work->scale * y) + FUN_0042a180((f32)work->scale, &work->position)) -
                                 FUN_0042a4a0((f32)work->scale, &gFldDungeonTeleport.spawn.vec100)) -
                                (f32)(work->scale * 2)) -
                               func_00112740(sprite) / 2.0f;
                }
                sprite->depth = 3.0f;
                sprite->x = work->markerPos.x;
                sprite->y = work->markerPos.y;
                sprite->alphaCutoff = 0xff;
                if (work->scroll.x < 8.0f + work->markerPos.x) {
                    if (work->scroll.y < 8.0f + work->markerPos.y) {
                        if (!(126.0f + work->scroll.x <= 12.0f + work->markerPos.x) &&
                            !(126.0f + work->scroll.y <= 12.0f + work->markerPos.y)) {
                            if ((FUN_00433810(column, row) & 0xff) == 0) {
                                if (sSmapMarkedCells[row * 0x10 + column] == 1) {
                                    sprite->alphaCutoff = 0;
                                }
                            } else if (sSmapMarkedCells[FUN_00433810(column, row) & 0xff] == 1) {
                                sprite->alphaCutoff = 0;
                            }
                        }
                    }
                }
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
        }
    }
}

/* measured: FUN_0042fd80 nd 40 -> 0 with opt_loop_invariants on (the row/column offsets move out of the cell walks). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0042FD80
RwV3d FUN_0042fd80(KwlnTask *task)
{
    YSmapDrawWork *work;
    s32 column;
    s32 row;
    s32 startColumn;
    s32 startRow;
    s32 x;
    s32 y;
    YajimaVec3 position;

    /* Retail never initialises startColumn/startRow (no dungeon cell is guaranteed to be the start) or the vector
     * it copies out when no corridor leaves the start block: both are read as left in registers / stack. */
    work = task->workData;
    for (row = 0; row < 0x10; row++) {
        for (column = 0; column < 0x10; column++) {
            if (K_Field_Get()->dungeonCells[row][column].patternId == 8) {
                if (K_Field_Get()->dungeonCells[row][column].placed == 1) {
                    startColumn = column;
                    startRow = row;
                }
            }
        }
    }
    work->startColumn = startColumn;
    work->startRow = startRow;
    work->startPos.x = (f32)startColumn * 800.0f;
    work->startPos.y = (f32)startRow * 800.0f;
    for (x = startColumn; x < startColumn + 2; x++) {
        for (y = startRow; y < startRow + 2; y++) {
            if ((K_Field_Get()->dungeonCells[y][x].connections & 1) != 0 &&
                K_Field_Get()->dungeonCells[y - 1][x].patternId != 8) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x, y - 1);
            }
            if ((K_Field_Get()->dungeonCells[y][x].connections & 2) != 0 &&
                K_Field_Get()->dungeonCells[y][x - 1].patternId != 8) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x - 1, y);
            }
            if ((K_Field_Get()->dungeonCells[y][x].connections & 4) != 0 &&
                K_Field_Get()->dungeonCells[y + 1][x].patternId != 8) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x, y + 1);
            }
            if ((K_Field_Get()->dungeonCells[y][x].connections & 8) != 0 &&
                K_Field_Get()->dungeonCells[y][x + 1].patternId != 8) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x + 1, y);
            }
        }
    }
    return position;
}
#pragma pop




#ifndef SQRT
#define SQRT(x) sqrtf(x)
#endif













// FUN_00430060
void *Y_Misc_UpdateStaireDispProcTask(KwlnTask *task)
{
    YMarkWork *work;
    MaestroRenderNode *sprite;

    work = task->workData;
    if (work->flag18 == 0) {
        return KWLNTASK_CONTINUE;
    }
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 4);
    work->width = (s32)func_001126b0(sprite);
    work->height = (s32)func_00112740(sprite);
    sprite->depth = 4.0f;
    sprite->x = (f32)work->x;
    sprite->y = (f32)work->y;
    sprite->alphaCutoff = 0;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    return KWLNTASK_CONTINUE;
}

// FUN_00430150
void Y_Misc_DestroyStaireDispProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_00430180
KwlnTask *Y_Misc_CreateStaireDispProcTask(KwlnTask *parent)
{
    YMarkWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YMarkWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, DAT_006b44f0, 0x18a7, Y_Misc_UpdateStaireDispProcTask, Y_Misc_DestroyStaireDispProcTask, work);
    work->y = 0;
    work->x = 0;
    work->scale = 1.0f;
    work->flag18 = 0;
    return task;
}

// FUN_00430220
void FUN_00430220(KwlnTask *task, YajimaVec2 position)
{
    YMarkWork *work;

    work = task->workData;
    work->x = (s16)(s32)position.x;
    work->y = (s16)(s32)position.y;
    work->flag18 = 1;
}

// FUN_00430270
void FUN_00430270(RwV4d *output, KwlnTask *task)
{
    *output = ((YMarkWork *)task->workData)->box;
}

// FUN_004302A0
void FUN_004302a0(KwlnTask *task)
{
    ((YMarkWork *)task->workData)->flag18 = 0;
}

// FUN_004302B0
void Y_Misc_LoadSmapTextures(void)
{
    HCdvd* file;

    file = H_Cdvd_Request("smap/i_mini_map01.spr", 0);
    H_Cdvd_ReadSync(file);
    gSmapMiniMapSprites = func_00112370("smap/i_mini_map01.spr");
    do {
        func_001120c0();
    } while ((H_Maestro_00111f30((void *)gSmapMiniMapSprites) != 0) ^ 1);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap0.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[0] = RwTextureRead("smap/smap0.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap1.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[1] = RwTextureRead("smap/smap1.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap2.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[2] = RwTextureRead("smap/smap2.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap3.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[3] = RwTextureRead("smap/smap3.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap4.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[4] = RwTextureRead("smap/smap4.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap5.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[5] = RwTextureRead("smap/smap5.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap6.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[6] = RwTextureRead("smap/smap6.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap7.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[7] = RwTextureRead("smap/smap7.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/smap8.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapTexture[8] = RwTextureRead("smap/smap8.tmx", 0);
    H_Cdvd_Destroy(file);
    file = H_Cdvd_Request("smap/symbol/smap_p.tmx", 0);
    H_Cdvd_ReadSync(file);
    gSmapBackdropTexture = RwTextureRead("smap/symbol/smap_p.tmx", 0);
    H_Cdvd_Destroy(file);
}

// FUN_00430630
void FUN_00430630(KwlnTask *task)
{
    YMarkerWork *work;
    MaestroRenderNode *sprite;

    work = task->workData;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 0);
    work->sprite[0] = sprite;
    sprite->alphaCutoff = 0xff;
    work->sprite[0]->x = 7.0f;
    work->sprite[0]->y = 227.0f;
    work->sprite[0]->depth = 50.0f;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 1);
    work->sprite[1] = sprite;
    sprite->alphaCutoff = 0xff;
    work->sprite[1]->x = 95.0f;
    work->sprite[1]->y = 227.0f;
    work->sprite[1]->depth = 50.0f;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 2);
    work->sprite[2] = sprite;
    sprite->alphaCutoff = 0xff;
    work->sprite[2]->x = 7.0f;
    work->sprite[2]->y = 313.0f;
    work->sprite[2]->depth = 50.0f;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 3);
    work->sprite[3] = sprite;
    sprite->alphaCutoff = 0xff;
    work->sprite[3]->x = 95.0f;
    work->sprite[3]->y = 313.0f;
    work->sprite[3]->depth = 50.0f;
}

#pragma push
/* The sole retail caller supplies 8.0f in f12; this routine uses the sprite's own dimensions. */
// FUN_00430780
void func_00430780(f32 unusedNominalSize, YajimaVec2 position, s32 x, s32 y, s32 frame)
{
    f32 scale;
    f32 intensity;
    f32 center;
    f32 extent;
    f32 fixedScale;
    MaestroRenderNode* sprite;
    const YajimaVec2* origin;

    scale = sinf(sPartyPulseScaleRate * (f32)frame) * 0.5f + 0.5f;
    intensity = sinf(sPartyPulseShadeRate * (f32)frame) * -255.0f + 255.0f;
    sprite = campD8MakeSprite(NULL, gSmapMiniMapSprites, 13);
    sprite->depth = 1.0f;
    origin = &position;
    extent = func_001126b0(sprite) / 2.0f;
    center = (0.0f + origin->x) - scale * extent;
    center += func_001126b0(sprite) / 4.0f;
    sprite->x = (f32)x + center;
    extent = func_00112740(sprite) / 2.0f;
    center = (0.0f + origin->y) - scale * extent;
    center += func_00112740(sprite) / 4.0f;
    sprite->y = (f32)y + center;
    sprite->alphaCutoff = (u8)intensity;
    fixedScale = 4096.0f * scale;
    sprite->xScale = (u16)fixedScale;
    sprite->yScale = (u16)fixedScale;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}

#pragma opt_loop_invariants on
// FUN_00430A40
void FUN_00430a40(char slot)
{
    Field *field;
    YSmapDrawWork *work;
    s16 *offsetX;
    s16 *offsetY;
    s32 i;

    field = K_Field_Get();
    work = field->mapTask->workData;
    for (i = 0; i < 5; i++) {
        work->delay[(slot - 1) * 5 + i] = i << 2;
        work->counter[(slot - 1) * 5 + i] = 0;
        offsetX = &work->offsetX[(slot - 1) * 5 + i];
        *offsetX = (s16)(8.0f - (f32)(RpRandom() & 0xf));
        offsetY = &work->offsetY[(slot - 1) * 5 + i];
        *offsetY = (s16)(8.0f - (f32)(RpRandom() & 0xf));
    }
}

#pragma opt_loop_invariants off
// FUN_00430BB0
void* Y_Misc_UpdateSmapMaskDrawTask(KwlnTask* task)
{
    YMapFrameWork *work;

    work = task->workData;
    switch (work->state) {
    case 0:
        if (work->wide == 0) {
            work->sprite[0] = Y_Misc_CreateBoxfillProcTask(task, work->origin, 3);
            work->position[0].x = work->origin.x;
            work->position[0].y = work->origin.y - 76.0f;
            work->rect[0].width = 0xd3;
            work->rect[0].height = 0x4c;
            Y_Misc_SetBoxfillRect(work->sprite[0], work->position[0], work->rect[0]);
            Y_Misc_SetBoxfillColor(work->sprite[0], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[0], 1);
            work->sprite[1] = Y_Misc_CreateBoxfillProcTask(task, work->origin, 3);
            work->position[1].x = work->origin.x - 76.0f;
            work->position[1].y = work->origin.y - 76.0f;
            work->rect[1].width = 0x4c;
            work->rect[1].height = 0xca;
            Y_Misc_SetBoxfillRect(work->sprite[1], work->position[1], work->rect[1]);
            Y_Misc_SetBoxfillColor(work->sprite[1], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[1], 1);
            work->sprite[2] = Y_Misc_CreateBoxfillProcTask(task, work->origin, 3);
            work->position[2].x = work->origin.x - 76.0f;
            work->position[2].y = work->origin.y + 126.0f;
            work->rect[2].width = 0xca;
            work->rect[2].height = 0x4c;
            Y_Misc_SetBoxfillRect(work->sprite[2], work->position[2], work->rect[2]);
            Y_Misc_SetBoxfillColor(work->sprite[2], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[2], 1);
            work->sprite[3] = Y_Misc_CreateBoxfillProcTask(task, work->origin, 3);
            work->position[3].x = work->origin.x + 126.0f;
            work->position[3].y = work->origin.y;
            work->rect[3].width = 0x55;
            work->rect[3].height = 0xca;
            Y_Misc_SetBoxfillRect(work->sprite[3], work->position[3], work->rect[3]);
            Y_Misc_SetBoxfillColor(work->sprite[3], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[3], 1);
        } else {
            work->sprite[0] = Y_Misc_CreateBoxfillProcTask(task, work->origin, 3);
            work->position[0].x = work->origin.x;
            work->position[0].y = 0.0f;
            work->rect[0].width = 0x140;
            work->rect[0].height = (s32)work->origin.y;
            Y_Misc_SetBoxfillRect(work->sprite[0], work->position[0], work->rect[0]);
            Y_Misc_SetBoxfillColor(work->sprite[0], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[0], 1);
            work->sprite[1] = Y_Misc_CreateBoxfillProcTask(task, work->origin, 3);
            work->position[1].x = work->origin.x - 76.0f;
            work->position[1].y = 0.0f;
            work->rect[1].width = 0x4c;
            work->rect[1].height = (s32)(work->origin.y + 126.0f);
            Y_Misc_SetBoxfillRect(work->sprite[1], work->position[1], work->rect[1]);
            Y_Misc_SetBoxfillColor(work->sprite[1], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[1], 1);
            work->sprite[2] = Y_Misc_CreateBoxfillProcTask(task, work->origin, 3);
            work->position[2].x = work->origin.x - 76.0f;
            work->position[2].y = work->origin.y + 126.0f;
            work->rect[2].width = 0xca;
            work->rect[2].height = 0x4c;
            Y_Misc_SetBoxfillRect(work->sprite[2], work->position[2], work->rect[2]);
            Y_Misc_SetBoxfillColor(work->sprite[2], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[2], 1);
            work->sprite[3] = Y_Misc_CreateBoxfillProcTask(task, work->origin, 3);
            work->position[3].x = work->origin.x + 126.0f;
            work->position[3].y = work->origin.y;
            work->rect[3].width = 0x140;
            work->rect[3].height = 0xca;
            Y_Misc_SetBoxfillRect(work->sprite[3], work->position[3], work->rect[3]);
            Y_Misc_SetBoxfillColor(work->sprite[3], 0, 0, 0, 0);
            Y_Misc_SetBoxfillDepth(work->sprite[3], 1);
        }
        work->state = 1;
        break;
    case 1:
    case 2:
    default:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_004310E0
void Y_Misc_DestroySmapMaskDrawTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_00431110
KwlnTask *Y_Misc_CreateSmapMaskDrawTask(KwlnTask *parent, YajimaVec2 position, s8 arg, u8 flag)
{
    YMarkerWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YMarkerWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreate(parent, DAT_006b45e0, 0x18a6, Y_Misc_UpdateSmapMaskDrawTask, Y_Misc_DestroySmapMaskDrawTask, work);
        work->state = 0;
        *(YajimaVec2 *)work->position = position;
        work->unk_7c = arg / 2;
        work->unk_7d = flag;
    }
    return task;
}

// FUN_004311F0

void smapCellToWorld(YVec3f *output, u32 column, u32 row)
{
    YVec3f vector;

    vector.y = 0.0f;
    vector.x = 800.0f * (f32)column;
    vector.z = 800.0f * (f32)row;
    *output = vector;
}

#pragma pop
void* Y_Misc_UpdateNpcThinkProcTask(KwlnTask* task);
// FUN_004312B0
void* Y_Misc_UpdateNpcThinkProcTask(KwlnTask* task)
{
    YUnitWork* work;
    RwV3d position;

    work = task->workData;
    if (Y_UnitRow_IsActive(&gFldUnitsPc[work->unitIndex]) == 0) {
        return 0;
    }
    if (work->paused == 1) {
        return 0;
    }
    if ((u16)FUN_0043c910((char)work->unitIndex) <= 0) {
        work->unk_01 = 6;
        return 0;
    }
    if (work->scriptRequested == 1) {
        FUN_0043a2f0(task);
        return 0;
    }
    if (work->unk_1238 == 1) {
        FUN_0043a960(task);
        return 0;
    }
    if (work->unk_1254 == 1) {
        FUN_0043bf50(task);
        return 0;
    }
    switch (work->unk_01) {
    case 0:
        position = FUN_004311f0(K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) & 0xff,
                                K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask) & 0xff);
        work->position = position;
        work->mapX = smapWorldToColumn(work->position);
        work->mapY = smapWorldToRow(work->position);
        work->savedX = work->mapX;
        work->savedY = work->mapY;
        if (gYFollowerDash == 0) {
            FUN_0043c7a0(work->unk_04, 1);
            work->dash = 0;
        } else if (gYFollowerDash == 1) {
            FUN_0043c7a0(work->unk_04, 2);
            work->dash = 1;
        } else if (gYFollowerDash == 2) {
            FUN_0043c7a0(work->unk_04, 1);
            work->dash = 0;
        }
        if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
            FUN_0043c7a0(work->unk_04, 6);
        }
        break;
    case 1:
        FUN_00435c00(task);
        work->dash = 0;
        break;
    case 2:
        FUN_00438010(task);
        work->dash = 1;
        break;
    case 5:
        FUN_00439520(task);
        break;
    case 6:
        if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 0) {
            if (gYFollowerDash == 0) {
                FUN_0043c7a0(work->unk_04, 1);
            } else {
                FUN_0043c7a0(work->unk_04, 2);
            }
        }
        break;
    }
    return 0;
}

// FUN_00431630
void Y_Misc_DestroyNpcThinkProcTask(KwlnTask *task)
{
    gUnitSlotFlag[((YUnitWork *)task->workData)->unitIndex] = 0;
    RwFree(task->workData);
}

// FUN_00431670
KwlnTask* Y_Misc_CreateNpcThinkProcTask(KwlnTask* parent, s8 slot, FldUnit* fieldUnit)
{
    KwlnTask* task;
    YNpcThinkWork* work;
    s8 initialMode;
    u16 resId;

    work = RwCalloc(1, sizeof(*work), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, 10, "npc think proc", Y_Misc_UpdateNpcThinkProcTask, Y_Misc_DestroyNpcThinkProcTask, work);
    work->heroModel = (ResrcModelChar*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
    resId = RESRC_MAKE_TYPEID(slot, RESRC_TYPE_MODELCHAR);
    work->mainModel = (ResrcModelChar*)MT_Scene_GetRes(resId);
    work->state = 0;
    work->unk_1223 = 0;
    work->unk_1220 = 0;
    work->unk_01 = 0;
    work->unitIndex = slot;
    work->body = fieldUnit;
    switch (slot) {
    case 1:
        work->phase = 0;
        break;
    case 2:
        work->phase = 1;
        break;
    case 3:
        work->phase = 2;
        break;
    }
    work->direction = 1;
    work->unk_107 = 0;
    work->unk_108 = 0;
    work->dash = 0;
    gUnitSlotFlag[work->unitIndex] = 0;
    work->paused = 0;
    work->unk_1216 = DAT_007cdb10;
    work->scriptRequested = 0;
    work->unk_1238 = 0;
    work->unk_123b = 0;
    initialMode = gFldUnitsPc[slot].savedState.mode;
    if (initialMode != 0) {
        work->unk_01 = initialMode;
        if (gYFollowerDash == 0) {
            work->dash = 0;
        } else if (gYFollowerDash == 1) {
            work->dash = 1;
        } else if (gYFollowerDash == 2) {
            work->dash = 0;
        }
    }
    if (gFldUnitsPc[slot].savedState.paused == 1) {
        work->paused = 1;
    }
    return task;
}

// FUN_00431880
u32 FUN_00431880(KwlnTask *task)
{
    YUnitWork *work;
    s32 y;
    s32 x;
    u8 count;
    u8 *visit;

    work = task->workData;
    work->mapX = smapWorldToColumn(work->position);
    work->mapY = smapWorldToRow(work->position);
    work->savedX = work->mapX;
    work->savedY = work->mapY;
    work->visit[work->mapY * 0x10 + work->mapX]++;
    if (work->unitIndex != 2) {
        y = work->mapY;
        x = work->mapX;
        count = work->visit[work->mapY * 0x10 + work->mapX];
        if (count % 5 == 0) {
            if (K_Field_Get()->dungeonCells[y][x].patternId == 3) {
                return 1;
            }
        }
        if (work->visit[y * 0x10 + x] % 9 == 0) {
            if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].patternId == 1) {
                return 1;
            }
        }
    } else {
        y = work->mapY;
        x = work->mapX;
        count = work->visit[work->mapY * 0x10 + work->mapX];
        if (count % 3 == 0) {
            if (K_Field_Get()->dungeonCells[y][x].patternId == 3) {
                return 1;
            }
        }
        if (work->visit[y * 0x10 + x] % 4 == 0) {
            if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].patternId == 1) {
                return 1;
            }
        }
    }
    return 0;
}

// FUN_00431AA0
u32 FUN_00431aa0(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->direction) {
    case 1:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004332f0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004332f0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004332f0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004332f0(task);
            return 3;
        }
        break;
    case 2:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004332f0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004332f0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004332f0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004332f0(task);
            return 4;
        }
        break;
    case 3:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004332f0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004332f0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004332f0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004332f0(task);
            return 1;
        }
        break;
    case 4:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004332f0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004332f0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004332f0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004332f0(task);
            return 2;
        }
        break;
    }
    return 0;
}

// FUN_00432050
u32 FUN_00432050(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->direction) {
    case 1:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004332f0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004332f0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004332f0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004332f0(task);
            return 3;
        }
        break;
    case 2:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004332f0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004332f0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004332f0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004332f0(task);
            return 4;
        }
        break;
    case 3:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004332f0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004332f0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004332f0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004332f0(task);
            return 1;
        }
        break;
    case 4:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004332f0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004332f0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004332f0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004332f0(task);
            return 2;
        }
        break;
    }
    return 0;
}

// FUN_00432600
u32 FUN_00432600(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->direction) {
    case 1:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004333d0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004333d0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004333d0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004333d0(task);
            return 3;
        }
        break;
    case 2:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004333d0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004333d0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004333d0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004333d0(task);
            return 4;
        }
        break;
    case 3:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004333d0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004333d0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004333d0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004333d0(task);
            return 1;
        }
        break;
    case 4:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004333d0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004333d0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004333d0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004333d0(task);
            return 2;
        }
        break;
    }
    return 0;
}

// FUN_00432BB0
u32 FUN_00432bb0(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->direction) {
    case 1:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004333d0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004333d0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004333d0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004333d0(task);
            return 3;
        }
        break;
    case 2:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004333d0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004333d0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004333d0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004333d0(task);
            return 4;
        }
        break;
    case 3:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004333d0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004333d0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004333d0(task);
            return 2;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004333d0(task);
            return 1;
        }
        break;
    case 4:
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
            work->savedX += 1;
            FUN_004333d0(task);
            return 4;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
            work->savedY -= 1;
            FUN_004333d0(task);
            return 1;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
            work->savedY += 1;
            FUN_004333d0(task);
            return 3;
        }
        if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
            work->savedX -= 1;
            FUN_004333d0(task);
            return 2;
        }
        break;
    }
    return 0;
}

#pragma push
/* Removing this loses FUN_00433160 (MATCH nd0 -> MISMATCH nd123) - measured. */
#pragma opt_common_subs off
// FUN_00433160
u32 FUN_00433160(KwlnTask *task)
{
    YUnitWork *work;
    u32 result;
    s32 row;
    s32 column;

    work = task->workData;
    result = 0;
    row = work->mapY;
    column = work->mapX;
    /* Check the neighboring cells in order, stopping at the first open passage. */
    do {
        if (work->visit[column + row * 0x10 + 1] == 0 &&
            (K_Field_Get()->dungeonCells[row][column].connections & 8) != 0) {
            result = 4;
        } else {
            if (work->visit[column + row * 0x10 - 1] == 0) {
                row = work->mapY;
                column = work->mapX;
                if ((K_Field_Get()->dungeonCells[row][column].connections & 2) != 0) {
                    result = 2;
                    break;
                }
            }
            if (work->visit[column + row * 0x10 - 0x10] == 0) {
                row = work->mapY;
                column = work->mapX;
                if ((K_Field_Get()->dungeonCells[row][column].connections & 1) != 0) {
                    result = 1;
                    break;
                }
            }
            if (work->visit[column + row * 0x10 + 0x10] == 0 &&
                (K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
                result = 3;
            }
        }
    } while (0);
    return result;
}

#pragma pop

// FUN_00433810
u32 FUN_00433810(s8 x, s8 y)
{
    u32 anchor;

    anchor = 0;
    if (K_Field_Get()->dungeonCells[y][x].width == 2) {
        if (K_Field_Get()->dungeonCells[y][x].placed == 1) {
            anchor = (x + y * 0x10) & 0xff;
        } else if (K_Field_Get()->dungeonCells[y - 1][x].placed == 1 &&
                   K_Field_Get()->dungeonCells[y - 1][x].width == 2) {
            anchor = (x + (y - 1) * 0x10) & 0xff;
        } else if (K_Field_Get()->dungeonCells[y][x - 1].placed == 1 &&
                   K_Field_Get()->dungeonCells[y][x - 1].width == 2) {
            anchor = (x - 1 + y * 0x10) & 0xff;
        } else if (K_Field_Get()->dungeonCells[y - 1][x - 1].placed == 1 &&
                   K_Field_Get()->dungeonCells[y - 1][x - 1].width == 2) {
            anchor = (x - 1 + (y - 1) * 0x10) & 0xff;
        }
    }
    return anchor;
}

// FUN_004332F0
void FUN_004332f0(KwlnTask *task)
{
    YUnitWork *work;
    s32 pattern;

    work = task->workData;
    if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].width == 2) {
        pattern = K_Field_Get()->dungeonCells[work->mapY][work->mapX].patternId;
        if (pattern == K_Field_Get()->dungeonCells[work->savedY][work->savedX].patternId) {
            work->stepCount++;
            if (work->stepCount > 8) {
                work->phase ^= 1;
                work->stepCount = 0;
            }
        } else {
            work->stepCount = 0;
        }
    }
}

// FUN_004333D0
void FUN_004333d0(KwlnTask *task)
{
    YUnitWork *work;
    s32 pattern;

    work = task->workData;
    if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].width == 2) {
        pattern = K_Field_Get()->dungeonCells[work->mapY][work->mapX].patternId;
        if (pattern == K_Field_Get()->dungeonCells[work->savedY][work->savedX].patternId) {
            work->stepCount++;
            if (work->stepCount > 8) {
                if (work->phase == 2) {
                    work->phase = 3;
                } else {
                    work->phase = 2;
                }
                work->stepCount = 0;
            }
        } else {
            work->stepCount = 0;
        }
    }
}

// FUN_004334D0
void FUN_004334d0(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].width == 2) {
        if (K_Field_Get()->dungeonCells[work->mapY][work->mapX].placed == 1) {
            work->visit[work->savedY * 0x10 + work->savedX + 0x1]++;
            work->visit[work->savedY * 0x10 + work->savedX + 0x10]++;
            work->visit[work->savedY * 0x10 + work->savedX + 0x11]++;
        } else {
            if (K_Field_Get()->dungeonCells[work->mapY - 1][work->mapX].placed == 1 &&
                K_Field_Get()->dungeonCells[work->mapY - 1][work->mapX].width == 2) {
                work->visit[work->savedY * 0x10 + work->savedX + 0x1]++;
                work->visit[work->savedY * 0x10 + work->savedX - 0x10]++;
                work->visit[work->savedY * 0x10 + work->savedX - 0xf]++;
            } else {
                if (K_Field_Get()->dungeonCells[work->mapY][work->mapX - 1].placed == 1 &&
                    K_Field_Get()->dungeonCells[work->mapY][work->mapX - 1].width == 2) {
                    work->visit[work->savedY * 0x10 + work->savedX - 0x1]++;
                    work->visit[work->savedY * 0x10 + work->savedX + 0x10]++;
                    work->visit[work->savedY * 0x10 + work->savedX + 0xf]++;
                } else {
                    if (K_Field_Get()->dungeonCells[work->mapY - 1][work->mapX - 1].placed == 1 &&
                        K_Field_Get()->dungeonCells[work->mapY - 1][work->mapX - 1].width == 2) {
                        work->visit[work->savedY * 0x10 + work->savedX - 0x1]++;
                        work->visit[work->savedY * 0x10 + work->savedX - 0x10]++;
                        work->visit[work->savedY * 0x10 + work->savedX - 0x11]++;
                    }
                }
            }
        }
    }
}


/* Retail inlines a four-times-used cell test that keeps its compare of patternId == 4 although both arms yield 0: a plain if/else, a ternary or a
 * local assignment is folded away (edit instructions 127), only a switch survives (measured). */
#pragma push
#pragma auto_inline on
/* The cell test of the four probes below.  Both results are 0 in retail, and the compare survives (`bne` over the first
   `daddu $v0,$zero,$zero` at 0x00433aa8): an early `return 0` for the stairs pattern and an int result that is still 0 at
   the end.  With two literal returns, a ternary or an s8 result b210 folds the test away (173 instead of 260 instructions);
   a switch keeps it with the branch sense reversed (4 edit instructions). */
static s8 Y_NpcCellBlocked(u8 column, u8 row)
{
    s32 result = 0;

    if (K_Field_Get()->dungeonCells[row][column].patternId == 4) {
        return 0;
    }
    return result;
}

// FUN_004339D0
s32 FUN_004339d0(KwlnTask *task)
{
    YUnitWork *work;
    s16 best;
    s32 result;

    work = task->workData;
    best = work->visit[work->mapY * 0x10 + work->mapX];
    result = 0;
    if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 1) != 0) {
        if (best >= work->visit[work->mapX + work->mapY * 0x10 - 0x10]) {
            work->savedY--;
            if (Y_NpcCellBlocked(((YUnitWork *)task->workData)->savedX, ((YUnitWork *)task->workData)->savedY) == 0) {
                best = work->visit[work->mapX + work->mapY * 0x10 - 0x10];
                result = 1;
                work->direction = 1;
            }
            work->savedY++;
        }
    }
    if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 2) != 0) {
        if (best >= work->visit[work->mapX + work->mapY * 0x10 - 1]) {
            work->savedX--;
            if (Y_NpcCellBlocked(((YUnitWork *)task->workData)->savedX, ((YUnitWork *)task->workData)->savedY) == 0) {
                best = work->visit[work->mapX + work->mapY * 0x10 - 1];
                result = 2;
                work->direction = 2;
            }
            work->savedX++;
        }
    }
    if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 8) != 0) {
        if (best >= work->visit[work->mapX + work->mapY * 0x10 + 1]) {
            work->savedX++;
            if (Y_NpcCellBlocked(((YUnitWork *)task->workData)->savedX, ((YUnitWork *)task->workData)->savedY) == 0) {
                best = work->visit[work->mapX + work->mapY * 0x10 + 1];
                result = 4;
                work->direction = 4;
            }
            work->savedX--;
        }
    }
    if ((K_Field_Get()->dungeonCells[work->mapY][work->mapX].connections & 4) != 0) {
        if (best >= work->visit[work->mapX + work->mapY * 0x10 + 0x10]) {
            work->savedY++;
            if (Y_NpcCellBlocked(((YUnitWork *)task->workData)->savedX, ((YUnitWork *)task->workData)->savedY) == 0) {
                result = 3;
                work->direction = 3;
            }
            work->savedY--;
        }
    }
    return result;
}
#pragma pop



// FUN_00433DE0
s32 FUN_00433de0(KwlnTask *task)
{
    YUnitWork *work;
    u8 goalIndex;
    u8 index;

    work = task->workData;
    goalIndex = work->goalX + work->goalY * 0x10;
    if (work->savedX == 0 && work->savedY == 0) {
        work->state = 0x20;
        return 1;
    }
    if (K_Field_Get()->dungeonCells[work->savedY][work->savedX].connections & 1) {
        index = work->savedX + (work->savedY - 1) * 0x10;
        if (work->path[index].prevX == 0 && work->path[index].prevY == 0) {
            work->path[index].prevX = work->savedX;
            work->path[index].prevY = work->savedY - 1;
            work->path[index].nextX = work->savedX;
            work->path[index].nextY = work->savedY;
            work->queue[work->stepCount] = index;
            work->stepCount++;
            if (work->path[index].prevX == work->goalX && work->path[index].prevY == work->goalY) {
                work->path[goalIndex].prevX = work->goalX;
                work->path[goalIndex].prevY = work->goalY;
                work->path[goalIndex].nextX = work->goalX;
                work->path[goalIndex].nextY = work->goalY + 1;
                return 2;
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->savedY][work->savedX].connections & 2) {
        if (work->path[work->savedX - 1 + work->savedY * 0x10].prevX == 0 &&
            work->path[work->savedX - 1 + work->savedY * 0x10].prevY == 0) {
            work->path[work->savedX - 1 + work->savedY * 0x10].prevX = work->savedX - 1;
            work->path[work->savedX - 1 + work->savedY * 0x10].prevY = work->savedY;
            work->path[work->savedX - 1 + work->savedY * 0x10].nextX = work->savedX;
            work->path[work->savedX - 1 + work->savedY * 0x10].nextY = work->savedY;
            work->queue[work->stepCount] = work->savedX - 1 + work->savedY * 0x10;
            work->stepCount++;
            if (work->path[work->savedX - 1 + work->savedY * 0x10].prevX == work->goalX &&
                work->path[work->savedX - 1 + work->savedY * 0x10].prevY == work->goalY) {
                work->path[goalIndex].prevX = work->goalX;
                work->path[goalIndex].prevY = work->goalY;
                work->path[goalIndex].nextX = work->goalX + 1;
                work->path[goalIndex].nextY = work->goalY;
                return 2;
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->savedY][work->savedX].connections & 8) {
        if (work->path[work->savedX + 1 + work->savedY * 0x10].prevX == 0 &&
            work->path[work->savedX + 1 + work->savedY * 0x10].prevY == 0) {
            work->path[work->savedX + 1 + work->savedY * 0x10].prevX = work->savedX + 1;
            work->path[work->savedX + 1 + work->savedY * 0x10].prevY = work->savedY;
            work->path[work->savedX + 1 + work->savedY * 0x10].nextX = work->savedX;
            work->path[work->savedX + 1 + work->savedY * 0x10].nextY = work->savedY;
            work->queue[work->stepCount] = work->savedX + 1 + work->savedY * 0x10;
            work->stepCount++;
            if (work->path[work->savedX + 1 + work->savedY * 0x10].prevX == work->goalX &&
                work->path[work->savedX + 1 + work->savedY * 0x10].prevY == work->goalY) {
                work->path[goalIndex].prevX = work->goalX;
                work->path[goalIndex].prevY = work->goalY;
                work->path[goalIndex].nextX = work->goalX - 1;
                work->path[goalIndex].nextY = work->goalY;
                return 2;
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->savedY][work->savedX].connections & 4) {
        if (work->path[work->savedX + (work->savedY + 1) * 0x10].prevX == 0 &&
            work->path[work->savedX + (work->savedY + 1) * 0x10].prevY == 0) {
            work->path[work->savedX + (work->savedY + 1) * 0x10].prevX = work->savedX;
            work->path[work->savedX + (work->savedY + 1) * 0x10].prevY = work->savedY + 1;
            work->path[work->savedX + (work->savedY + 1) * 0x10].nextX = work->savedX;
            work->path[work->savedX + (work->savedY + 1) * 0x10].nextY = work->savedY;
            work->queue[work->stepCount] = work->savedX + (work->savedY + 1) * 0x10;
            work->stepCount++;
            if (work->path[work->savedX + (work->savedY + 1) * 0x10].prevX == work->goalX &&
                work->path[work->savedX + (work->savedY + 1) * 0x10].prevY == work->goalY) {
                work->path[goalIndex].prevX = work->goalX;
                work->path[goalIndex].prevY = work->goalY;
                work->path[goalIndex].nextX = work->goalX;
                work->path[goalIndex].nextY = work->goalY - 1;
                return 2;
            }
        }
    }
    return 0;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_004343D0
void FUN_004343d0(KwlnTask *task)
{
    YUnitWork *work;
    YPathPoint *point;
    YPathNode *node;
    YPathNode *next;
    s32 nextX;
    s32 nextY;
    s32 rowOffset;
    s32 found;
    s32 steps;
    s32 i;

    work = task->workData;
    found = 0;
    steps = 0;
    work->stepCount = 0;
    for (i = 0; i < 0x100; i++) {
        point = &work->route[i];
        point->x = 0;
        point->y = 0;
    }
    nextX = work->goalX;
    nextY = work->goalY;
    work->route[work->stepCount].x = nextX;
    work->route[work->stepCount].y = nextY;
    do {
        point = &work->route[work->stepCount];
        rowOffset = point->y * 0x10;
        node = &work->path[point->x + rowOffset];
        nextX = node->nextX;
        nextY = node->nextY;
        work->stepCount++;
        if (nextX == work->destX && nextY == work->destY) {
            found = 1;
        } else {
            next = &work->path[nextX + nextY * 0x10];
            work->route[work->stepCount].x = next->prevX;
            work->route[work->stepCount].y = next->prevY;
        }
        steps++;
        if (steps >= 100) {
            found = 1;
        }
    } while (found == 0);
}

#pragma pop
/* The sole retail caller (0x434824) prepares a0-a3 before f12. */
// FUN_004344F0
void FUN_004344f0(YVec3f* output, KwlnTask* task, YVec3f* from, YVec3f* to, f32 distance)
{
    char mode;
    YUnitWork *work;
    f32 gap;
    YVec3f start;
    YVec3f end;
    YVec3f delta;
    YVec3f radial;
    YVec3f point;

    start = *from;
    end = *to;
    work = task->workData;
    {
        YVec3f axis = {0.0f, 1.0f, 0.0f};

        delta.x = start.x - end.x;
        delta.y = start.y - end.y;
        delta.z = start.z - end.z;
        gap = RwV3dNormalize(&delta, &delta) - distance;
        point.x = delta.x * gap;
        point.y = delta.y * gap;
        point.z = delta.z * gap;
        point.x = start.x - point.x;
        point.z = start.z - point.z;
        radial.x = start.x - point.x;
        radial.y = start.y - point.y;
        radial.z = start.z - point.z;
        RwV3dNormalize(&radial, &radial);
        delta.x = radial.y * axis.z - radial.z * axis.y;
        delta.y = radial.z * axis.x - radial.x * axis.z;
        delta.z = radial.x * axis.y - radial.y * axis.x;
        mode = gUnitSlotFlag[work->unitIndex];
        switch (mode) {
        case 1:
            radial.x = delta.x * 20.0f;
            radial.y = delta.y * 20.0f;
            radial.z = delta.z * 20.0f;
            break;
        case 2:
            radial.x = delta.x * -40.0f;
            radial.y = delta.y * -40.0f;
            radial.z = delta.z * -40.0f;
            break;
        case 3:
            radial.x = delta.x * 60.0f;
            radial.y = delta.y * 60.0f;
            radial.z = delta.z * 60.0f;
            break;
        default:
            break;
        }
        point.x = point.x + radial.x;
        point.y = point.y + radial.y;
        point.z = point.z + radial.z;
        *output = point;
    }
}

/* measured: FUN_00434770 nd 8 -> 0 with common-subexpression optimization. */
#pragma push
#pragma opt_common_subs on
// FUN_00434770
u32 FUN_00434770(KwlnTask* task, f32 reach, f32 threshold, const YVec3f* target)
{
    YVec3f position;
    YVec3f delta;
    YVec3f result;
    YUnitWork* work;
    u32 reached;
    f32 length;
    f32 duration;

    position = *target;
    work = task->workData;
    reached = 0;
    position.y = 0.0f;
    work->goal.y = 0.0f;
    delta.x = position.x - work->goal.x;
    delta.y = position.y - work->goal.y;
    delta.z = position.z - work->goal.z;
    length = RwV3dNormalize(&delta, &delta);
    delta.y = 0.0f;
    if (!(length < threshold)) {
        FUN_004344f0(&result, task, &work->goal, &position, reach);
        duration = K_VPad_GetMoveSpeed();
        K_FldFrame_AddMovePoint(work->body->moverTask, &result, duration);
        work->goal = result;
    } else {
        delta.x = position.x - mdlGetMatrix(work->mainModel->mdl)->pos.x;
        delta.y = position.y - mdlGetMatrix(work->mainModel->mdl)->pos.y;
        delta.z = position.z - mdlGetMatrix(work->mainModel->mdl)->pos.z;
        length = RwV3dNormalize(&delta, &delta);
        delta.y = 0.0f; /* Retail clears the projected Y at 0x4348dc. */
        if (length < reach) {
            reached = 1;
        }
    }
    return reached;
}
#pragma pop
#pragma opt_common_subs reset
// FUN_00434920
u32 FUN_00434920(KwlnTask *task, const YVec3f *target, f32 limit, f32 reach)
{
    YVec3f position;
    YVec3f delta;
    YVec3f result;
    YVec3f radial;
    YUnitWork *work;
    u32 reached;
    f32 length;
    f32 duration;

    position = *target;
    work = task->workData;
    reached = 0;
    mdlGetMatrix(work->mainModel->mdl);
    {
        YVec3f axis = {0.0f, 1.0f, 0.0f};

        delta.x = work->goal.x - position.x;
        delta.y = work->goal.y - position.y;
        delta.z = work->goal.z - position.z;
        length = RwV3dNormalize(&delta, &delta);
        if (!(length < reach)) {
            switch (gUnitSlotFlag[work->unitIndex]) {
            case 1:
                radial.x = 150.0f * delta.x;
                radial.y = 150.0f * delta.y;
                radial.z = 150.0f * delta.z;
                result.x = position.x + radial.x;
                result.y = position.y + radial.y;
                result.z = position.z + radial.z;
                delta.x = position.x - result.x;
                delta.y = position.y - result.y;
                delta.z = position.z - result.z;
                RwV3dNormalize(&delta, &delta);
                radial.x = delta.y * axis.z - delta.z * axis.y;
                radial.y = delta.z * axis.x - delta.x * axis.z;
                radial.z = delta.x * axis.y - delta.y * axis.x;
                radial.x = radial.x * -80.0f;
                radial.y = radial.y * -80.0f;
                radial.z = radial.z * -80.0f;
                result.x = result.x + radial.x;
                result.y = result.y + radial.y;
                result.z = result.z + radial.z;
                break;
            case 2:
                radial.x = 150.0f * delta.x;
                radial.y = 150.0f * delta.y;
                radial.z = 150.0f * delta.z;
                result.x = position.x + radial.x;
                result.y = position.y + radial.y;
                result.z = position.z + radial.z;
                delta.x = position.x - result.x;
                delta.y = position.y - result.y;
                delta.z = position.z - result.z;
                RwV3dNormalize(&delta, &delta);
                radial.x = delta.y * axis.z - delta.z * axis.y;
                radial.y = delta.z * axis.x - delta.x * axis.z;
                radial.z = delta.x * axis.y - delta.y * axis.x;
                radial.x = radial.x * 80.0f;
                radial.y = radial.y * 80.0f;
                radial.z = radial.z * 80.0f;
                result.x = result.x + radial.x;
                result.y = result.y + radial.y;
                result.z = result.z + radial.z;
                break;
            case 3:
                radial.x = delta.x * limit;
                radial.y = delta.y * limit;
                radial.z = delta.z * limit;
                result.x = position.x + radial.x;
                result.y = position.y + radial.y;
                result.z = position.z + radial.z;
                break;
            }
            duration = K_VPad_GetMoveSpeed();
            K_FldFrame_AddMovePoint(work->body->moverTask, &result, duration);
            work->goal = result;
        } else if (length < limit) {
            reached = 1;
        }
    }
    return reached;
}

#pragma push
#pragma opt_loop_invariants on
/* True when both runtime resources of a unit row exist (retail returns 1/0 and callers compare with 1). */

/* First other party row near the unit of `slot` (within 500 units) that is in state 6; 0 when there is none. */
static inline s8 Y_FindNearbyFoe(s8 slot)
{
    s32 i;
    FldUnit *self;
    FldUnit *row;

    i = 1;
    self = &gFldUnitsPc[slot];
    for (; i < 4; i++) {
        if (i != slot) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
                row = &gFldUnitsPc[i];
                if (FUN_004353f0(row) == 6 && K_FldEvent_AreUnitsWithinDist(self, row, 500.0f) == 1) {
                    return i;
                }
            }
        }
    }
    return 0;
}

// FUN_00434C90
void FUN_00434c90(char slot)
{
    s32 member;
    s32 i;
    s32 id;
    char used;

    for (id = 1; id < 4; id++) {
        used = 0;
        for (i = 0; i < 3; i++) {
            member = DAT_007ce6e8[i];
            if (member == id) {
                used = 1;
            }
        }
        if (used == 0) {
            DAT_007ce6e8[(char)(slot - 1)] = (u8)id;
            return;
        }
    }
}

#pragma pop
// FUN_00434D30
void FUN_00434d30(void)
{
    char state;
    s32 slot;
    s32 i;
    FldUnit *row;
    KwlnTask **unit;
    s8 *slots;

    for (slot = 1; slot < 4; slot++) {
        row = &gFldUnitsPc[slot];
        unit = &row->thinkTask;
        if (*unit != NULL) {
            state = FUN_0043c7f0(slot);
            if (state != 6) {
                state = FUN_0043c7f0(slot);
                if (state == 5) {
                    ((YUnitWork *)(*unit)->workData)->dash = 1;
                } else if (((YUnitWork *)(*unit)->workData)->unk_1222 == 0) {
                    FUN_0043c7a0(slot, 2);
                }
            }
        }
    }
    gYFollowerDash = 1;
    i = 0;
    slots = DAT_007ce6e8;
    for (; i < 3; i++) {
        slots[i] = 0;
    }
}
// FUN_00434E60
void FUN_00434e60(void)
{
    char state;
    s32 slot;
    FldUnit *row;
    KwlnTask **unit;

    for (slot = 1; slot < 4; slot++) {
        row = &gFldUnitsPc[slot];
        unit = &row->thinkTask;
        if (*unit != NULL) {
            state = FUN_0043c7f0(slot);
            if (state != 6) {
                state = FUN_0043c7f0(slot);
                if (state == 5) {
                    ((YUnitWork *)(*unit)->workData)->dash = 0;
                } else if (((YUnitWork *)(*unit)->workData)->unk_1222 == 0) {
                    FUN_0043c7a0(slot, 1);
                }
            }
        }
    }
    gYFollowerDash = 0;
}

// FUN_00434F60
void func_00434f60(u8 value)
{
    DAT_007ce6c0 = value;
}

// FUN_00434F70
void FUN_00434f70(void)
{
    s32 i;
    s32 flag;
    s8 *slots;
    s8 *table;
    YSmapMarker *markers;

    gYFollowerDash = 0;
    DAT_007ce6c0 = 0;
    i = 0;
    slots = DAT_007ce6e8;
    for (; i < 3; i++) {
        slots[i] = 0;
    }
    flag = datGetFlag(0x1414);
    if (flag == 0) {
        i = 0;
        table = sSmapMarkedCells;
        for (; i < 0x100; i++) {
            table[i] = 0;
        }
    }
    DAT_007ce6f4 = -1;
    DAT_007ce6f0 = 0;
    DAT_007ce6c4 = 0;
    DAT_007ce6c8 = 0;
    DAT_007cdb10 = 1;
    i = 0;
    markers = gSmapMarkers;
    for (; i < 8; i++) {
        markers[i].active = 0;
    }
    FUN_00455cf0();
}

#pragma push
#pragma opt_loop_invariants on
// FUN_00435060
void FUN_00435060(s8 value)
{
    s32 i;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            ((YUnitWork *)gFldUnitsPc[i].thinkTask->workData)->paused = value;
        }
    }
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
// FUN_004350E0
void FUN_004350e0(char exclude, s32 value)
{
    s32 i;
    YUnitWork *work;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && exclude != i) {
            work = gFldUnitsPc[i].thinkTask->workData;
            work->paused = value;
            if ((s8)value == 1) {
                K_FldFrame_SetMoverUpdateMode(work->body->moverTask, 1);
                if ((s16)mdlAnimGetId(work->mainModel->mdl, 0) == func_001ded40(gFldUnitsPc[i].charId)) {
                    mdlAnimSet(work->mainModel->mdl, 0, (s16)func_001dde00(gFldUnitsPc[i].charId), 8, 1);
                }
            } else {
                K_FldFrame_SetMoverUpdateMode(work->body->moverTask, 0);
            }
        }
    }
}
#pragma pop

#pragma opt_loop_invariants reset
// FUN_00435260
u32 FUN_00435260(slot)
char slot;
{
    s32 active;
    u32 result;

    active = Y_UnitRow_IsActive(&gFldUnitsPc[slot]);
    result = 1;
    if (active == 1) {
        result = ((YUnitWork *)gFldUnitsPc[slot].thinkTask->workData)->paused;
    }
    return result;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_004352E0
u32 FUN_004352e0(void)
{
    s32 i;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 &&
            ((YUnitWork *)gFldUnitsPc[i].thinkTask->workData)->paused == 1) {
            return 1;
        }
    }
    return 0;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on
// FUN_00435370
void FUN_00435370(s8 value)
{
    s32 i;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            ((YUnitWork *)gFldUnitsPc[i].thinkTask->workData)->unk_1216 = value;
        }
    }
    DAT_007cdb10 = value;
}
#pragma pop
/* The party unit's state byte: unk_01 for genus 0, unk_02 for genus 1, else 0. Retail has it as a standalone function (FUN_004353f0) and expanded into FUN_00435660 and FUN_00435810. */
static inline s8 Y_UnitRowMode(FldUnit *row)
{
    s8 result;

    result = 0;
    if (row->genusBase->genus == UNIT_GENUS_PC) {
        result = ((YUnitWork *)row->thinkTask->workData)->unk_01;
    } else if (row->genusBase->genus == UNIT_GENUS_EC) {
        result = ((YUnitWork *)row->thinkTask->workData)->unk_02;
    }
    return result;
}

// FUN_004353F0
s8 FUN_004353f0(FldUnit *row)
{
    return Y_UnitRowMode(row);
}

#pragma push
#pragma opt_loop_invariants on
// FUN_00435440
char FUN_00435440(char slot)
{
    s32 i;
    char count;
    s16 limit;
    s32 wounded;
    FldUnit *self;
    FldUnit *row;

    count = 0;
    i = 0;
    self = &gFldUnitsPc[slot];
    for (; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            row = &gFldUnitsPc[i];
            if (i == 0) {
                limit = datGetMaxHp(PC_HERO) * 100 / 100;
                wounded = datGetHp(PC_HERO) < limit;
                if (wounded == 1 && K_FldEvent_AreUnitsWithinDist(self, row, 500.0f) == 1) {
                    count++;
                }
            } else {
                limit = datGetMaxHp(gFldUnitsPc[(char)i].charId) * 100 / 100;
                wounded = (u16)FUN_0043c910((char)i) < limit;
                if (wounded == 1 && K_FldEvent_AreUnitsWithinDist(self, row, 500.0f) == 1) {
                    count++;
                }
            }
        }
    }
    return count;
}

#pragma pop
#pragma push
#pragma opt_loop_invariants on
// FUN_00435660
short FUN_00435660(char slot)
{
    s32 i;
    s8 state;
    FldUnit *self;
    FldUnit *row;

    i = 0;
    self = &gFldUnitsPc[slot];
    for (; i < 4; i++) {
        if (i != slot) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
                row = &gFldUnitsPc[i];
                if (i == 0) {
                    if ((datGetBadStatusNoDown(PC_HERO) & UNIT_BADSTATUS_POISON) != 0 && K_FldEvent_AreUnitsWithinDist(self, row, 500.0f) == 1) {
                        return i;
                    }
                } else {
                    state = Y_UnitRowMode(&gFldUnitsPc[i]);
                    if (state == 1 && (datGetBadStatusNoDown(row->charId) & UNIT_BADSTATUS_POISON) != 0 &&
                        K_FldEvent_AreUnitsWithinDist(self, row, 500.0f) == 1) {
                        return i;
                    }
                }
            }
        }
    }
    return -1;
}

#pragma pop
/* measured: FUN_00435810 nd 42 -> 0 with the unit row spelled `gFldUnitsPc[slot]` at every use (a `row` pointer local folds the active test or recomputes the address) and the standalone FUN_004353f0 expanded by auto_inline; opt_loop_invariants on is needed for the skill walk. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00435810
char FUN_00435810(void)
{
    s32 slot;
    s32 i;
    s32 skillId;
    u16 *skills;
    s32 bestScore;
    char best;
    s32 score;

    bestScore = 0;
    best = -1;
    for (slot = 1; slot < 4; slot++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1) {
            skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slot].charId);
            if (Y_UnitRowMode(&gFldUnitsPc[slot]) == 1) {
                for (i = 0; i < 8; i++) {
                    skillId = skills[i];
                    if (skillId != 0) {
                        if (skillId == SKILL_POSUMUDI) {
                            score = datGetSp((s16)gFldUnitsPc[slot].charId);
                            if (bestScore < score) {
                                best = slot;
                                bestScore = score;
                            }
                        } else if (skillId == SKILL_AMRITA) {
                            score = datGetSp((s16)gFldUnitsPc[slot].charId);
                            if (bestScore < score) {
                                best = slot;
                                bestScore = score;
                            }
                        }
                    }
                }
            }
        }
    }
    return best;
}
#pragma pop

// FUN_004359F0
s32 FUN_004359f0(KwlnTask *task, s32 startX, s32 startY, YVec3f *position, s8 goalX, s8 goalY)
{
    char failed;
    char result;
    s32 next;
    u32 *slot;
    s32 head;
    s32 j;
    s32 i;
    YVec3f pos;
    YPathNode *node;
    YUnitWork *work;

    pos = *position;
    work = task->workData;
    work->mapX = startX;
    work->savedX = startX;
    work->mapY = startY;
    work->savedY = startY;
    work->position.x = pos.x;
    work->position.z = pos.z;
    K_FldFrame_ClearMovePoints(work->body->moverTask);
    K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
    for (i = 0; i < 0x100; i++) {
        node = &work->path[i];
        node->prevX = 0;
        node->prevY = 0;
        node->nextX = 0;
        node->nextY = 0;
        slot = &work->queue[i];
        *slot = 0;
    }
    work->stepCount = 0;
    work->destX = startX;
    work->destY = startY;
    work->goalX = goalX;
    work->goalY = goalY;
    work->goal = pos;
    failed = 0;
    do {
        result = FUN_00433de0(task);
        work = task->workData;
        head = work->queue[0];
        work->stepCount = 0;
        for (j = 0; j < 0xff; j++) {
            slot = &work->queue[j];
            next = slot[1];
            *slot = next;
            if (next != 0) {
                work->stepCount++;
            }
        }
        node = &work->path[head];
        work->savedX = node->prevX;
        work->savedY = node->prevY;
        if (result == 1) {
            result = 2;
            failed = 1;
        }
    } while (result != 2);
    if (failed == 0) {
        FUN_004343d0(task);
        return 1;
    }
    return 0;
}

/* measured: FUN_00435C00 nd 210 -> 0 with opt_loop_invariants on */
#pragma push
#pragma opt_loop_invariants on
// FUN_00435C00
void FUN_00435c00(KwlnTask *task)
{
    YNpcThinkWork *work;
    YUnitRadius *radius;
    s32 unit;
    s8 foe;
    s8 slot;
    f32 limit;
    f32 reach;
    f32 length;
    f32 nearest;
    s32 distant;
    s32 withinHero;
    FldUnit *body;
    YVec3f goalPos;
    YVec3f cell;
    YVec3f cellRow;
    RwV3d delta13;
    RwV3d delta14;
    RwV3d best;
    RwV3d cell3;

    work = task->workData;
    radius = gUnitRadiusTable;
    if (datGetBadStatusNoDown(gFldUnitsPc[work->unitIndex].charId) != 0) {
        unit = work->unitIndex;
        if (unit == FUN_00435810()) {
            FUN_00456670(task, (s8)unit);
        }
    }
    if (FUN_00435660(work->unitIndex) != -1) {
        unit = work->unitIndex;
        if (unit == FUN_00435810()) {
            work->unk_1226 = FUN_00435660((s8)unit);
            FUN_00456a90(task, work->unitIndex, (s8)work->unk_1226);
        }
    }
    if (Y_FindNearbyFoe(work->unitIndex) != 0) {
        if (!(FUN_0043c910(Y_FindNearbyFoe(work->unitIndex)) & 0xFFFF)) {
            if (FUN_0043c180(Y_FindNearbyFoe(work->unitIndex)) == 0) {
                foe = Y_FindNearbyFoe(work->unitIndex);
                unit = work->unitIndex;
                if (unit == FUN_0043c340(foe)) {
                    slot = unit;
                    work->unk_1226 = Y_FindNearbyFoe(slot);
                    work->unk_1254 = 1;
                    work->unk_1255 = 0;
                }
            } else {
                foe = Y_FindNearbyFoe(work->unitIndex);
                unit = work->unitIndex;
                if (unit == FUN_0043c180(foe)) {
                    slot = unit;
                    work->unk_1226 = Y_FindNearbyFoe(slot);
                    work->unk_1254 = 1;
                    work->unk_1255 = 0;
                }
            }
        }
    }
    switch (work->unk_1223) {
    case 0:
        K_FldFrame_SetMovePathMode(work->body->moverTask, 1);
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 800.0f) == 0) {
            if (K_Scene_001a0250() == 1 || func_001a02c0() == 1) {
                work->unk_1223 = 1;
            } else {
                work->unk_1223 = 0xD;
            }
        } else {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl), &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, radius->sightFov, radius->sightDist) == 1) {
                switch (DAT_007ce6c0) {
                case 0:
                    if (work->unk_1223 != 7) {
                        work->unk_1223 = 7;
                        switch (work->unitIndex) {
                        case 1:
                            if (DAT_007ce6cc == 1) {
                                FUN_00437e00(work->unitIndex, 1);
                            }
                            break;
                        case 2:
                            if (DAT_007ce6d0 == 1) {
                                FUN_00437e00(work->unitIndex, 1);
                            }
                            break;
                        case 3:
                            if (DAT_007ce6d4 == 1) {
                                FUN_00437e00(work->unitIndex, 1);
                            }
                            break;
                        }
                    }
                    break;
                case 1:
                    if (work->unk_1223 < 0xA || work->unk_1223 > 0xC) {
                        work->unk_1223 = 0xA;
                    }
                    break;
                }
            } else if (K_Scene_001a0250() == 1 || func_001a02c0() == 1) {
                work->unk_1223 = 1;
            } else {
                work->unk_1223 = 0xD;
            }
        }
        if (work->unk_1222 == 1) {
            work->unk_1222 = 0;
            break;
        }
        break;
    case 7: {
        RwV3d delta;
        RwV3d heroPos;
        RwV3d otherPos;

        gUnitSlotFlag[work->unitIndex] = 0;
        body = work->body;
        heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
        otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
        delta.x = heroPos.x - otherPos.x;
        delta.y = heroPos.y - otherPos.y;
        delta.z = heroPos.z - otherPos.z;
        RwV3dNormalize(&delta, &delta);
        withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 800.0f) != 0;
        if (withinHero == 1) {
            K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
            gUnitSlotFlag[work->unitIndex] = work->unitIndex;
            K_FldFrame_ClearMovePoints(work->body->moverTask);
            work->goal = mdlGetMatrix(work->mainModel->mdl)->pos;
            work->unk_1223 = 8;
            break;
        }
        work->unk_1223 = 1;
        break;
    }
    case 8: {
        RwV3d delta;
        RwV3d heroPos;
        RwV3d otherPos;

        if (gYFollowerDash == 1) {
            FUN_00434d30();
            break;
        }
        if (FUN_0043a0b0(task, work->unitIndex) == 1) {
            FUN_0043c7a0(work->unitIndex, 5);
            break;
        }
        if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 800.0f) == 0) {
            work->unk_1223 = 1;
            break;
        }
        body = work->body;
        heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
        otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
        delta.x = heroPos.x - otherPos.x;
        delta.y = heroPos.y - otherPos.y;
        delta.z = heroPos.z - otherPos.z;
        RwV3dNormalize(&delta, &delta);
        withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 150.0f) != 0;
        if (withinHero == 0) {
            work->unk_1223 = 9;
            break;
        }
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        break;
    }
    case 9:
        if (gYFollowerDash == 1) {
            FUN_00434d30();
            break;
        }
        if (FUN_0043a0b0(task, work->unitIndex) == 1) {
            FUN_0043c7a0(work->unitIndex, 5);
            break;
        }
        switch (work->unitIndex) {
        case 1:
            limit = 200.0f;
            reach = 250.0f;
            break;
        case 2:
            limit = 200.0f;
            reach = 250.0f;
            break;
        case 3:
            limit = 300.0f;
            reach = 400.0f;
            break;
        }
        if (FUN_00434920(task, &mdlGetMatrix(work->heroModel->mdl)->pos, limit, reach) != 0) {
            work->unk_1223 = 8;
            break;
        }
        break;
    case 10: {
        RwV3d delta;
        RwV3d heroPos;
        RwV3d otherPos;

        gUnitSlotFlag[work->unitIndex] = 0;
        body = work->body;
        heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
        otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
        delta.x = heroPos.x - otherPos.x;
        delta.y = heroPos.y - otherPos.y;
        delta.z = heroPos.z - otherPos.z;
        RwV3dNormalize(&delta, &delta);
        withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 800.0f) != 0;
        if (withinHero == 1) {
            FUN_00434c90(work->unitIndex);
            K_FldFrame_ClearMovePoints(work->body->moverTask);
            work->unk_1223 = 0xB;
        } else if (K_Scene_001a0250() == 1 || func_001a02c0() == 1) {
            work->unk_1223 = 1;
        } else {
            work->unk_1223 = 0xD;
        }
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        break;
    }
    case 11:
        switch (gUnitSlotFlag[work->unitIndex]) {
        case 1: {
            RwV3d delta;
            RwV3d heroPos;
            RwV3d otherPos;

            body = work->body;
            heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
            otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            RwV3dNormalize(&delta, &delta);
            withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 150.0f) != 0;
        if (withinHero == 0) {
                work->goal = mdlGetMatrix(work->mainModel->mdl)->pos;
                work->unk_1223 = 0xC;
                break;
            }
            K_FldFrame_ClearMovePoints(work->body->moverTask);
            break;
        }
        case 2: {
            RwV3d delta;
            RwV3d heroPos;
            RwV3d otherPos;

            body = work->body;
            heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
            otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            RwV3dNormalize(&delta, &delta);
            withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 150.0f) != 0;
        if (withinHero == 0) {
                work->goal = mdlGetMatrix(work->mainModel->mdl)->pos;
                work->unk_1223 = 0xC;
                break;
            }
            break;
        }
        case 3: {
            RwV3d delta;
            RwV3d heroPos;
            RwV3d otherPos;

            body = work->body;
            heroPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
            otherPos = mdlGetMatrix(gFldUnitsPc[1].mdl)->pos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            RwV3dNormalize(&delta, &delta);
            withinHero = K_FldEvent_IsUnitWithinDistOfHero(body, 150.0f) != 0;
        if (withinHero == 0) {
                work->goal = mdlGetMatrix(work->mainModel->mdl)->pos;
                work->unk_1223 = 0xC;
                break;
            }
            break;
        }
        }
        break;
    case 12:
        switch (gUnitSlotFlag[work->unitIndex]) {
        case 1: {
            RwV3d *selfPos;
            RwV3d heroPos;
            RwV3d otherPos;
            RwV3d delta;

            if (FUN_00434770(task, 125.0f, 200.0f, &mdlGetMatrix(work->heroModel->mdl)->pos) != 0) {
                work->unk_1223 = 0xB;
            }
            selfPos = &mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos;
            heroPos = mdlGetMatrix(work->heroModel->mdl)->pos;
            otherPos = *selfPos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            length = RwV3dNormalize(&delta, &delta);
            delta.y = 0.0f;
            distant = length >= 800.0f;
            if ((distant ^ 1) == 0) {
                if (K_Scene_001a0250() == 1 || func_001a02c0() == 1) {
                    work->unk_1223 = 1;
                    break;
                }
                work->unk_1223 = 0xD;
                break;
            }
            break;
        }
        case 2: {
            RwV3d *selfPos;
            RwV3d heroPos;
            RwV3d otherPos;
            RwV3d delta;
            s8 follower;
            s32 j;
            s32 k;
            s8 leader;

            leader = 0;
            for (k = 0; k < 3; k++) {
                if (DAT_007ce6e8[k] == 1) {
                    leader = k;
                }
            }
            if (FUN_00434770(task, 125.0f, 200.0f, &mdlGetMatrix(gFldUnitsPc[(s8)(leader + 1)].mdl)->pos) != 0) {
                work->unk_1223 = 0xB;
            }
            follower = 0;
            for (j = 0; j < 3; j++) {
                if (DAT_007ce6e8[j] == 1) {
                    follower = j;
                }
            }
            selfPos = &mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos;
            heroPos = mdlGetMatrix(gFldUnitsPc[(s8)(follower + 1)].mdl)->pos;
            otherPos = *selfPos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            length = RwV3dNormalize(&delta, &delta);
            delta.y = 0.0f;
            distant = length >= 800.0f;
            if ((distant ^ 1) == 0) {
                if (K_Scene_001a0250() == 1 || func_001a02c0() == 1) {
                    work->unk_1223 = 1;
                    break;
                }
                work->unk_1223 = 0xD;
                break;
            }
            break;
        }
        case 3: {
            RwV3d *selfPos;
            RwV3d heroPos;
            RwV3d otherPos;
            RwV3d delta;
            s8 follower;
            s32 j;
            s32 k;
            s8 leader;

            leader = 0;
            for (k = 0; k < 3; k++) {
                if (DAT_007ce6e8[k] == 2) {
                    leader = k;
                }
            }
            if (FUN_00434770(task, 125.0f, 200.0f, &mdlGetMatrix(gFldUnitsPc[(s8)(leader + 1)].mdl)->pos) != 0) {
                work->unk_1223 = 0xB;
            }
            follower = 0;
            for (j = 0; j < 3; j++) {
                if (DAT_007ce6e8[j] == 2) {
                    follower = j;
                }
            }
            selfPos = &mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos;
            heroPos = mdlGetMatrix(gFldUnitsPc[(s8)(follower + 1)].mdl)->pos;
            otherPos = *selfPos;
            delta.x = heroPos.x - otherPos.x;
            delta.y = heroPos.y - otherPos.y;
            delta.z = heroPos.z - otherPos.z;
            length = RwV3dNormalize(&delta, &delta);
            delta.y = 0.0f;
            distant = length >= 800.0f;
            if ((distant ^ 1) == 0) {
                if (K_Scene_001a0250() == 1 || func_001a02c0() == 1) {
                    work->unk_1223 = 1;
                    break;
                }
                work->unk_1223 = 0xD;
                break;
            }
            break;
        }
        }
        break;
    case 1: {
        s32 startX;
        s32 startZ;
        s8 goalX;
        s32 nextX;
        s32 nextZ;

        goalPos.x = 800.0f * work->mapX;
        goalPos.z = 800.0f * work->mapY;
        work->unk_1235 = 0;
        startX = (s8)K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask);
        startZ = (s8)K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask);
        goalX = K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask);
        if (FUN_004359f0(task, startX, startZ, &goalPos, goalX, (s8)K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask)) == 1) {
            work->unk_1223 = 3;
            break;
        }
        FUN_00437e80(&cell, 0);
        if (K_Field_Get()->dungeonCells[K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask)][K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask)].connections == 0) {
            FUN_00437e80(&cellRow, work->unitIndex);
            nextX = (s8)smapWorldToColumn(cellRow);
            nextZ = (s8)smapWorldToRow(cellRow);
        } else {
            nextX = (s8)K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask);
            nextZ = (s8)K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask);
        }
        if (FUN_004359f0(task, nextX, nextZ, &goalPos, (s8)smapWorldToColumn(cell), (s8)smapWorldToRow(cell)) == 1) {
            work->unk_1223 = 3;
            work->unk_1235 = 1;
            break;
        }
        work->unk_1223 = 5;
        break;
    }
    case 3: {
        if (work->stepCount != 0) {
            work->stepCount = work->stepCount - 1;
            work->target.x = 800.0f * work->route[work->stepCount].x;
            work->target.z = 800.0f * work->route[work->stepCount].y;
            K_FldDungeon_GetCellMarkerPos(&cell3, (u16)smapWorldToColumn(work->target), (u16)smapWorldToRow(work->target));
            work->target = cell3;
            work->unk_1223 = 4;
            break;
        }
        work->unk_1223 = 5;
        break;
    }
    case 4:
        if (K_FldFrame_AddMovePoint(work->body->moverTask, &work->target, 25.6f) == 0) {
            if (K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) == K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask)) {
                if (K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask) == K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask)) {
                    work->unk_1223 = 0;
                    break;
                }
            }
        } else {
            work->goal = work->target;
            work->position = work->target;
            work->unk_1223 = 3;
            work->unk_00fc = 0;
            break;
        }
        break;
    case 5:
        if (K_FldFrame_CtlGetXGrid(gFldUnitsPc[0].resrc->collisCtlTask) == K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask) &&
            K_FldFrame_CtlGetZGrid(gFldUnitsPc[0].resrc->collisCtlTask) == K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask)) {
            work->unk_1223 = 0;
        } else if (work->goalY == K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask) &&
                   work->goalX == K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask)) {
            if (work->unk_1235 == 0) {
                work->unk_1223 = 1;
            } else {
                K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
                if (K_FldFrame_AddMovePoint(work->body->moverTask, &mdlGetMatrix(work->heroModel->mdl)->pos, 25.6f) != 0) {
                    work->unk_1223 = 6;
                }
                break;
            }
        }
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            work->unk_1223 = 1;
        }
        break;
    case 6:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            work->unk_1223 = 1;
            break;
        }
        break;
    case 13: {
        ResrcVecParam *res;

        K_FldFrame_ClearMovePoints(work->body->moverTask);
        res = (ResrcVecParam *)MT_Scene_GetResListHead(0x12);
        nearest = 8000.0f;
        for (; res != NULL; res = (ResrcVecParam *)res->base.next) {
            delta13.x = res->vec100.x - mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos.x;
            delta13.y = res->vec100.y - mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos.y;
            delta13.z = res->vec100.z - mdlGetMatrix(gFldUnitsPc[work->unitIndex].mdl)->pos.z;
            length = RwV3dNormalize(&delta13, &delta13);
            if (length < nearest) {
                nearest = length;
                work->unk_1228 = res->vec100;
            }
        }
        if (K_FldFrame_AddMovePoint(work->body->moverTask, &work->unk_1228, 25.6f) != 0) {
            work->unk_1223 = 0xE;
            break;
        }
        break;
    }
    case 14: {
        ResrcVecParam *res;
        f32 total;
        f32 distance;
        s8 order;
        s8 improved;

        res = (ResrcVecParam *)MT_Scene_GetResListHead(0x12);
        total = 8000.0f;
        order = 0;
        improved = 0;
        delta14.x = work->unk_1228.x - mdlGetMatrix(work->heroModel->mdl)->pos.x;
        delta14.y = work->unk_1228.y - mdlGetMatrix(work->heroModel->mdl)->pos.y;
        delta14.z = work->unk_1228.z - mdlGetMatrix(work->heroModel->mdl)->pos.z;
        distance = RwV3dNormalize(&delta14, &delta14);
        while (res != NULL) {
            if (res->vec100.x != work->unk_1228.x && res->vec100.z != work->unk_1228.z) {
                f32 sideLength;
                f32 heroLength;

                delta14.x = res->vec100.x - work->unk_1228.x;
                delta14.y = res->vec100.y - work->unk_1228.y;
                delta14.z = res->vec100.z - work->unk_1228.z;
                sideLength = RwV3dNormalize(&delta14, &delta14);
                delta14.x = res->vec100.x - mdlGetMatrix(work->heroModel->mdl)->pos.x;
                delta14.y = res->vec100.y - mdlGetMatrix(work->heroModel->mdl)->pos.y;
                delta14.z = res->vec100.z - mdlGetMatrix(work->heroModel->mdl)->pos.z;
                heroLength = RwV3dNormalize(&delta14, &delta14);
                if (heroLength < distance) {
                    if (sideLength + heroLength < total) {
                        best = res->vec100;
                        total = sideLength + heroLength;
                        work->unk_1228 = res->vec100;
                        work->unk_1234 = order;
                        improved = 1;
                    }
                }
            }
            res = (ResrcVecParam *)res->base.next;
            order++;
        }
        if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 500.0f) == 1) {
            work->unk_1223 = 0xA;
            break;
        }
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            if (K_FldFrame_AddMovePoint(work->body->moverTask, &mdlGetMatrix(work->heroModel->mdl)->pos, 25.6f) != 0) {
                work->unk_1223 = 0xF;
                break;
            }
        } else if (improved != 0) {
            K_FldFrame_AddMovePoint(work->body->moverTask, &best, 25.6f);
            break;
        }
        break;
    }
    case 15:
        if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 500.0f) == 1) {
            work->unk_1223 = 0xA;
            break;
        }
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            work->unk_1223 = 0xE;
        }
        break;
    }
}
#pragma pop
// FUN_00437E00
void FUN_00437e00(char slot, s32 mode)
{
    /* Retail calls FUN_00456410 without loading its slot argument, so the callee is K&R here. */
    FUN_00456410();
}

// FUN_00437E20
u32 FUN_00437e20(char slot)
{
    char phase;

    phase = ((YUnitWork *)gFldUnitsPc[slot].thinkTask->workData)->unk_1223;
    if (phase >= 7 && phase < 13) {
        return 0;
    }
    return 1;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_00437E80
void FUN_00437e80(YVec3f *output, char slot)
{
    f32 nearest;
    f32 distance;
    s32 x;
    s32 y;
    FldUnit *row;
    YVec3f position;
    YVec3f delta;
    YVec3f best;

    nearest = 8000.0f;
    best.z = 0.0f;
    best.y = 0.0f;
    best.x = 0.0f;
    x = 0;
    row = &gFldUnitsPc[slot];
    for (; x < 0x10; x++) {
        for (y = 0; y < 0x10; y++) {
            if (K_Field_Get()->dungeonCells[y][x].patternId == 8) {
                K_FldDungeon_GetCellMarkerPos(&position.x, x, y);
                delta.x = position.x - mdlGetMatrix(row->mdl)->pos.x;
                delta.y = position.y - mdlGetMatrix(row->mdl)->pos.y;
                delta.z = position.z - mdlGetMatrix(row->mdl)->pos.z;
                distance = RwV3dNormalize(&delta, &delta);
                if (distance < nearest) {
                    nearest = distance;
                    best = position;
                }
            }
        }
    }
    *output = best;
}

#pragma pop
/* measured: FUN_00438010 nd 152 -> 0 with opt_loop_invariants on (with the case 1 loop); adding opt_dead_assignments off is nd 12 */
#pragma push
#pragma opt_loop_invariants on
// FUN_00438010
void FUN_00438010(KwlnTask *task)
{
    YUnitWork *work;
    YUnitRadius *radius;
    s32 unit;
    s8 foe;
    s8 slot;
    s8 action;
    s32 i;
    s32 j;
    u16 itemId;
    s8 found;
    s32 amount;
    FldUnit *body;
    RwV3d here;
    RwV3d there;
    RwV3d delta;
    RwV3d aim;
    YVec3f spot;
    RwV3d cell;
    RwV3d cell2;

    work = task->workData;
    radius = gUnitRadiusTable;
    if (FUN_00439f60(task, work->unitIndex) == 1) {
        FUN_0043c7a0(work->unitIndex, 5);
        return;
    }
    FUN_00439400(work->unitIndex);
    if (datGetBadStatusNoDown(gFldUnitsPc[work->unitIndex].charId) != 0) {
        FUN_00456670(task, work->unitIndex);
    }
    if (Y_FindNearbyFoe(work->unitIndex) != 0) {
        if (!(FUN_0043c910(Y_FindNearbyFoe(work->unitIndex)) & 0xFFFF)) {
            if (FUN_0043c180(Y_FindNearbyFoe(work->unitIndex)) == 0) {
                foe = Y_FindNearbyFoe(work->unitIndex);
                unit = work->unitIndex;
                if (unit == FUN_0043c340(foe)) {
                    slot = unit;
                    work->unk_1226 = Y_FindNearbyFoe(slot);
                    work->unk_1254 = 1;
                    work->unk_1255 = 0;
                }
            } else {
                foe = Y_FindNearbyFoe(work->unitIndex);
                unit = work->unitIndex;
                if (unit == FUN_0043c180(foe)) {
                    slot = unit;
                    work->unk_1226 = Y_FindNearbyFoe(slot);
                    work->unk_1254 = 1;
                    work->unk_1255 = 0;
                }
            }
        }
    }
    switch (work->unk_1220) {
    case 0:
        K_FldFrame_SetMovePathMode(work->body->moverTask, 1);
        work->mapX = K_FldFrame_CtlGetXGrid(work->body->resrc->collisCtlTask);
        work->savedX = work->mapX;
        work->mapY = K_FldFrame_CtlGetZGrid(work->body->resrc->collisCtlTask);
        work->savedY = work->mapY;
        work->position.x = work->mapX * 800.0f;
        work->position.z = work->mapY * 800.0f;
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        switch (work->unitIndex) {
        case 1:
            work->phase = 0;
            break;
        case 2:
            work->phase = 1;
            break;
        case 3:
            work->phase = 2;
            break;
        }
        work->direction = 1;
        work->unk_1220 = 1;
    case 1:
        /* Retail has this loop: `beqz $v0, .-87` at 0x00438a18 goes back to 0x004388bc, the head of this body, testing
         * unk_100.  It never repeats: the only way to reach the test with unk_100 still 0 is through the block below,
         * which breaks or leaves for the case 5 tail.  Without the loop the function is one word short (7 edit
         * instructions, the missing back edge); earlier lanes recorded that as the floor. */
        do {
            if (work->phase == 0) {
                action = FUN_00431aa0(task);
                work->unk_100 = action;
                work->direction = action;
            } else if (work->phase == 1) {
                action = FUN_00432050(task);
                work->unk_100 = action;
                work->direction = action;
            } else if (work->phase == 2) {
                action = FUN_00432600(task);
                work->unk_100 = action;
                work->direction = action;
            } else if (work->phase == 3) {
                action = FUN_00432bb0(task);
                work->unk_100 = action;
                work->direction = action;
            }
            if ((s8)((YUnitWork *)task->workData)->visit[((YUnitWork *)task->workData)->savedY * 0x10 + ((YUnitWork *)task->workData)->savedX] > 0) {
                found = FUN_00433160(task);
                if (found != 0) {
                    work->unk_100 = found;
                    work->direction = found;
                    work->phase ^= 1;
                }
            }
            if (work->unk_100 == 0) {
                K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
                K_FldFrame_ClearMovePoints(work->body->moverTask);
                FUN_00437e80(&spot, work->unitIndex);
                if (K_FldFrame_AddMovePoint(work->body->moverTask, &spot, 25.6f) != 0) {
                    work->unk_1220 = 5;
                    goto waitDone; /* shared exit: case 5 tail, measured nd 16 when duplicated inline */
                }
                break;
            }
        } while (work->unk_100 == 0);
        work->unk_1220 = 2;
    case 2:
        K_FldDungeon_GetCellMarkerPos(&cell, smapWorldToColumn(work->position), smapWorldToRow(work->position));
        work->goal = cell;
        switch (work->unk_100) {
        case 1:
            work->target.x = work->position.x;
            work->target.z = work->position.z - 800.0f;
            break;
        case 2:
            work->target.x = work->position.x - 800.0f;
            work->target.z = work->position.z;
            break;
        case 3:
            work->target.x = work->position.x;
            work->target.z = 800.0f + work->position.z;
            break;
        case 4:
            work->target.x = 800.0f + work->position.x;
            work->target.z = work->position.z;
            break;
        }
        K_FldDungeon_GetCellMarkerPos(&cell2, smapWorldToColumn(work->target), smapWorldToRow(work->target));
        work->target = cell2;
        work->unk_1220 = 3;
        return;
    case 3:
        if (K_FldFrame_AddMovePoint(work->body->moverTask, &work->target, 25.6f) != 0 &&
            ((s16)(RpRandom() % 100) >= 10 || func_001aff70(work->body->moverTask, 0x3C) != 0)) {
            work->position = work->target;
            work->unk_1220 = 1;
            if ((s8)FUN_00431880(task) == 1) {
                work->unk_1220 = 4;
            }
            FUN_004334d0(task);
            work->unk_00fc = 0;
            return;
        }
        break;
    case 4:
        work->unk_100 = FUN_004339d0(task);
        work->unk_1220 = 2;
        return;
    case 5:
waitDone:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            work->unk_1220 = 0;
        }
        break;
    case 6:
        work->collision = func_001c7270(work->body, radius->sightDist);
        if (work->collision == NULL) {
            if (gYFollowerDash == 0) {
                FUN_0043c7a0(work->unitIndex, 1);
                work->dash = 0;
            } else if (gYFollowerDash == 1) {
                FUN_0043c7a0(work->unitIndex, 2);
                work->dash = 1;
            }
            work->unk_1222 = 0;
            return;
        }
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        here = mdlGetMatrix(work->body->mdl)->pos;
        there = work->collision->spawn.vec100;
        delta.x = here.x - there.x;
        delta.y = here.y - there.y;
        delta.z = here.z - there.z;
        RwV3dNormalize(&delta, &delta);
        aim.x = 200.0f * delta.x;
        aim.y = 200.0f * delta.y;
        aim.z = 200.0f * delta.z;
        aim.x = aim.x + there.x;
        aim.y = aim.y + there.y;
        aim.z = aim.z + there.z;
        K_FldFrame_AddMovePoint(work->body->moverTask, &aim, 25.6f);
        work->unk_1220 = 7;
    case 7:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            if (work->collision == NULL) {
                if (gYFollowerDash == 0) {
                    FUN_0043c7a0(work->unitIndex, 1);
                    work->dash = 0;
                } else if (gYFollowerDash == 1) {
                    FUN_0043c7a0(work->unitIndex, 2);
                    work->dash = 1;
                }
                work->unk_1222 = 0;
                return;
            }
            if (work->collision->active == 0) {
                if (gYFollowerDash == 0) {
                    FUN_0043c7a0(work->unitIndex, 1);
                    work->dash = 0;
                } else if (gYFollowerDash == 1) {
                    FUN_0043c7a0(work->unitIndex, 2);
                    work->dash = 1;
                }
                work->unk_1222 = 0;
                return;
            }
            if (work->collision->triggered == 1) {
                if (gYFollowerDash == 0) {
                    FUN_0043c7a0(work->unitIndex, 1);
                    work->dash = 0;
                } else if (gYFollowerDash == 1) {
                    FUN_0043c7a0(work->unitIndex, 2);
                    work->dash = 1;
                }
                work->unk_1222 = 0;
                return;
            }
            FUN_00456620(work->unitIndex);
            if (work->treasureFreeTask != NULL) {
                work->treasureFreeTask = NULL;
            }
            work->treasureFreeTask = Y_Misc_CreateTreasureFreeProcTask(work->collision);
            itemId = work->collision->work->type;
            if (itemId != ITEM_TREASURE_BOX_CASH) {
                if (itemId < ITEM_FIRST) {
                    if (work->unitIndex == 1) {
                        DAT_007ce6cc = 1;
                    } else if (work->unitIndex == 2) {
                        DAT_007ce6d0 = 1;
                    } else if (work->unitIndex == 3) {
                        DAT_007ce6d4 = 1;
                    }
                    datSetEquipmentRecord(gFldUnitsPc[work->unitIndex].charId + 0x100, datCountEquipments(gFldUnitsPc[work->unitIndex].charId + 0x100), &work->collision->equipment);
                } else {
                    if (work->unitIndex == 1) {
                        DAT_007ce6cc = 1;
                    } else if (work->unitIndex == 2) {
                        DAT_007ce6d0 = 1;
                    } else if (work->unitIndex == 3) {
                        DAT_007ce6d4 = 1;
                    }
                    found = 0;
                    i = 0;
                    while (i < 0x14) {
                        itemId = work->collision->work->type;
                        if (itemId == func_00170a40(gFldUnitsPc[work->unitIndex].charId, i)) {
                            datSetEquipPairId(gFldUnitsPc[work->unitIndex].charId, i, itemId);
                            amount = datGetEquipPairValue(gFldUnitsPc[work->unitIndex].charId, i);
                            amount += work->collision->work->count;
                            if (amount > 0x63) {
                                amount = 0x63;
                            }
                            datSetEquipPairValue(gFldUnitsPc[work->unitIndex].charId, i, amount);
                            found = 1;
                            break;
                        }
                        i++;
                    }
                    if (found == 0) {
                        j = 0;
                        while (j < 0x14) {
                            if (datGetEquipPairValue(gFldUnitsPc[work->unitIndex].charId, j) <= 0) {
                                datSetEquipPairId(gFldUnitsPc[work->unitIndex].charId, j, work->collision->work->type);
                                datSetEquipPairValue(gFldUnitsPc[work->unitIndex].charId, j, work->collision->work->count);
                                break;
                            }
                            j++;
                        }
                    }
                }
            }
            gFldUnitsPc[work->unitIndex].heldItemId = work->collision->work->type;
            gFldUnitsPc[work->unitIndex].heldItemAmount = work->collision->work->flags;
            work->collision->triggered = 1;
            work->unk_1220 = 8;
            work->unk_1222 = 0;
            return;
        }
        break;
    case 8:
        if (kwlnTaskExists(work->treasureFreeTask) == 0) {
            if (gYFollowerDash == 0) {
                FUN_0043c7a0(work->unitIndex, 1);
                work->dash = 0;
            } else if (gYFollowerDash == 1) {
                FUN_0043c7a0(work->unitIndex, 2);
                work->dash = 1;
            }
            work->treasureFreeTask = NULL;
        }
        break;
    }
}
#pragma pop
// FUN_00439400
void FUN_00439400(char slot)
{
    YUnitWork *work;
    YUnitRadius *radius;
    FldObject *entry;
    s32 active;

    work = gFldUnitsPc[slot].thinkTask->workData;
    radius = gUnitRadiusTable;
    if (work->unk_1222 != 1 &&
        ((entry = func_001c7270(work->body, radius->sightDist)) != NULL) &&
        entry->triggered != 1) {
        active = gFldUnitsPc[slot].genusBase != 0;
        if (active) {
            active = gFldUnitsPc[slot].resrc != 0;
        }
        if (active) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(work->body->mdl), &entry->spawn.vec100, radius->sightFov,
                             radius->sightDist) == 1) {
                work->unk_1222 = 1;
                work->unk_1220 = 6;
            }
        }
    }
}

#pragma opt_dead_assignments reset
// FUN_00439520
void FUN_00439520(KwlnTask *task)
{
    YUnitWork *work;
    YUnitRadius *radius;
    FldUnit *near;
    FldUnit *target;
    KwlnTask *battle;
    s32 unit;
    RwV3d resultA;
    RwV3d resultB;

    work = task->workData;
    radius = gUnitRadiusTable;
    switch (work->unk_1218) {
    case 0:
        if (func_001c6720(work->body, radius->unk_04) != NULL) {
            work->unk_1218 = 2;
            return;
        }
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        if (gYFollowerDash == 0) {
            target = func_001c6720(&gFldUnitsPc[0], radius->sightDist);
            if (K_FldEvent_IsUnitWithinDistOfHero(work->body, 800.0f) == 0) {
                target = func_001c6720(work->body, radius->sightDist);
            }
        } else {
            target = func_001c6720(work->body, radius->sightDist);
        }
        if (target != NULL) {
            RwV3d *targetMat;
            RwV3d selfPos;
            RwV3d targetPos;
            RwV3d direction;
            RwV3d point;

            targetMat = &mdlGetMatrix(target->mdl)->pos;
            selfPos = mdlGetMatrix(work->body->mdl)->pos;
            targetPos = *targetMat;
            direction.x = selfPos.x - targetPos.x;
            direction.y = selfPos.y - targetPos.y;
            direction.z = selfPos.z - targetPos.z;
            RwV3dNormalize(&direction, &direction);
            point.x = 200.0f * direction.x;
            point.y = 200.0f * direction.y;
            point.z = 200.0f * direction.z;
            point.x = point.x + targetPos.x;
            point.y = point.y + targetPos.y;
            point.z = point.z + targetPos.z;
            resultA = point;
            K_FldFrame_AddMovePoint(work->body->moverTask, &resultA, 25.6f);
            work->unk_1218 = 1;
            return;
        }
        switch (work->dash) {
        case 0:
            FUN_0043c7a0(work->unk_04, 1);
            return;
        case 1:
            FUN_0043c7a0(work->unk_04, 2);
            return;
        }
        break;
    case 1:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) == 0) {
            if (work->battleTask != 0) {
                work->battleTask = 0;
            }
            work->unk_1218 = 2;
            return;
        }
        break;
    case 2:
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        near = func_001c6720(work->body, radius->sightDist);
        if (near == NULL) {
            work->unk_1218 = 4;
            return;
        }
        if (func_001c6720(work->body, radius->unk_04) == NULL) {
            RwV3d *targetMat;
            RwV3d selfPos;
            RwV3d targetPos;
            RwV3d direction;
            RwV3d point;

            targetMat = &mdlGetMatrix(func_001c6720(work->body, radius->sightDist)->mdl)->pos;
            selfPos = mdlGetMatrix(work->body->mdl)->pos;
            targetPos = *targetMat;
            direction.x = selfPos.x - targetPos.x;
            direction.y = selfPos.y - targetPos.y;
            direction.z = selfPos.z - targetPos.z;
            RwV3dNormalize(&direction, &direction);
            point.x = 200.0f * direction.x;
            point.y = 200.0f * direction.y;
            point.z = 200.0f * direction.z;
            point.x = point.x + targetPos.x;
            point.y = point.y + targetPos.y;
            point.z = point.z + targetPos.z;
            resultB = point;
            K_FldFrame_AddMovePoint(work->body->moverTask, &resultB, 25.6f);
            work->unk_1218 = 1;
            return;
        }
        if (func_001d8d80(near) == 0) {
            work->battleTask = func_001d8b00(task, work->body, near);
            work->unk_1218 = 3;
            FUN_00453490(near->thinkTask);
            if (near->enemyKind == 4) {
                unit = work->unitIndex;
                if (gFldUnitsPc[unit].savedState.wasPcMode5 == 0) {
                    FUN_00456530((s8)unit);
                }
            } else {
                unit = work->unitIndex;
                if (gFldUnitsPc[unit].savedState.wasPcMode5 == 0) {
                    FUN_00456580((s8)unit);
                }
            }
            FUN_0044e530(near, (s8)work->unitIndex);
            work->unk_121a = datGetLevel(gFldUnitsPc[work->unitIndex].charId);
            return;
        }
        func_001d8e60(func_001d8d80(near), work->body, 0);
        work->battleTask = func_001d8d80(near);
        FUN_00453490(near->thinkTask);
        work->unk_1218 = 3;
        work->unk_121a = datGetLevel(gFldUnitsPc[work->unitIndex].charId);
        return;
    case 3:
        if (kwlnTaskExists(work->battleTask) == 0) {
            gFldUnitsPc[work->unitIndex].savedState.wasPcMode5 = 0;
            work->unk_1218 = 4;
            work->paused = 0;
            if (work->unk_1222 == 1) {
                work->unk_1222 = 0;
            }
            if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
                work->unk_1218 = 4;
                work->unk_01 = 6;
                work->unk_1223 = 0;
                work->unk_1220 = 0;
                work->unk_1218 = 0;
            }
        }
        if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
            gFldUnitsPc[work->unitIndex].savedState.wasPcMode5 = 0;
            work->unk_1218 = 4;
            work->unk_01 = 6;
            work->unk_1223 = 0;
            work->unk_1220 = 0;
            work->unk_1218 = 0;
            if (work->unk_1222 == 1) {
                work->unk_1222 = 0;
                return;
            }
        }
        break;
    case 4:
        if ((datGetPhysicalCondition(gFldUnitsPc[work->unitIndex].charId) & 0xffff) == 3) {
            FUN_004564e0(work->unk_04);
        }
        if ((datGetPhysicalCondition(gFldUnitsPc[work->unitIndex].charId) & 0xffff) == 4) {
            FUN_004565d0(work->unk_04);
        } else if ((datGetPhysicalCondition(gFldUnitsPc[work->unitIndex].charId) & 0xffff) == 5) {
            FUN_004565d0(work->unk_04);
        }
        switch (work->dash) {
        case 0:
            FUN_0043c7a0(work->unk_04, 1);
            return;
        case 1:
            FUN_0043c7a0(work->unk_04, 2);
            return;
        }
        break;
    case 5:
        battle = func_001d8d80(&gFldUnitsEc[work->unk_1219]);
        work->battleTask = battle;
        if (battle != 0) {
            work->unk_1218 = 6;
            if (gFldUnitsEc[work->unk_1219].enemyKind == 4) {
                unit = work->unitIndex;
                if (gFldUnitsPc[unit].savedState.wasPcMode5 == 0) {
                    FUN_00456530((s8)unit);
                    return;
                }
            } else {
                unit = work->unitIndex;
                if (gFldUnitsPc[unit].savedState.wasPcMode5 == 0) {
                    FUN_00456580((s8)unit);
                    return;
                }
            }
        } else {
            work->unk_1218 = 4;
            return;
        }
        break;
    case 6:
        if (kwlnTaskExists(work->battleTask) == 0) {
            work->unk_1218 = 4;
            work->paused = 0;
            gFldUnitsPc[work->unitIndex].savedState.wasPcMode5 = 0;
            if (work->unk_1222 == 1) {
                work->unk_1222 = 0;
            }
            if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
                work->unk_1218 = 4;
                work->unk_01 = 6;
                work->unk_1223 = 0;
                work->unk_1220 = 0;
                work->unk_1218 = 0;
            }
        }
        if (datUnitIsGenusDefeated(gFldUnitsPc[work->unitIndex].genusBase) == 1) {
            gFldUnitsPc[work->unitIndex].savedState.wasPcMode5 = 0;
            work->unk_1218 = 4;
            work->unk_01 = 6;
            work->unk_1223 = 0;
            work->unk_1220 = 0;
            work->unk_1218 = 0;
            if (work->unk_1222 == 1) {
                work->unk_1222 = 0;
            }
        }
        break;
    }
}

// FUN_00439F60
u32 FUN_00439f60(void *unused, char slot)
{
    YUnitWork *work;
    YUnitRadius *radius;
    FldUnit* other;

    work = gFldUnitsPc[slot].thinkTask->workData;
    radius = gUnitRadiusTable;
    other = func_001c6720(work->body, radius->sightDist);
    if (work->unk_1216 == 0) {
        if (other != NULL) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(work->body->mdl),
                             &mdlGetMatrix(other->mdl)->pos, radius->sightFov,
                             radius->sightDist) == 1) {
                return 1;
            }
        }
    } else {
        if (other != NULL) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(work->body->mdl),
                             &mdlGetMatrix(other->mdl)->pos, radius->sightFov,
                             radius->sightDist) == 1) {
                if (func_001d8d80(other) != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// FUN_0043A0B0
u32 FUN_0043a0b0(void *unused, char slot)
{
    YUnitWork *work;
    YUnitRadius *radius;
    FldUnit* other;

    work = gFldUnitsPc[slot].thinkTask->workData;
    radius = gUnitRadiusTable;
    other = func_001c6720(gFldUnitsPc, radius->sightDist);
    if (work->unk_1216 == 0 && other != NULL) {
        if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsPc[slot].mdl),
                         &mdlGetMatrix(other->mdl)->pos, radius->sightFov,
                         radius->sightDist) == 1) {
            return 1;
        }
    }
    return 0;
}

// FUN_0043A1A0
void FUN_0043a1a0(char slot, char value)
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    if (slot != 0) {
        work->unk_01 = 5;
        work->unk_1218 = 5;
        work->unk_1219 = value;
        work->unk_121a = FUN_0016c470(gFldUnitsPc[work->unitIndex].charId);
    }
}

// FUN_0043A230
u32 FUN_0043a230(char slot)
{
    YUnitWork *work;
    char phase;

    if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1) {
        work = gFldUnitsPc[slot].thinkTask->workData;
        if ((s8)work->unk_01 == 5) {
            phase = work->unk_1218;
            if (phase == 3 || phase == 6) {
                return 1;
            }
        }
    }
    return 0;
}

#pragma push
/* W380 measured FUN_0043A2F0: pre-closure 1524/967; loop_invariants on 1524/967 (window 1648). Restores a setting lost when a leaked file-scope pragma was closed. */
#pragma opt_loop_invariants on
// FUN_0043A2F0
void FUN_0043a2f0(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->unk_1236) {
    case 0: {
        YUnitWork *other;
        s32 i;
        s8 skip;
        KwlnTask *script;

            if (work->scriptProcIndex == 0 || work->scriptProcIndex == 1 || work->scriptProcIndex == 2) {
                if (K_Field_Get()->playerPadTask != 0 && K_Field_Get()->reaperTask != 0 && K_Field_Get()->eventTask != 0) {
                    if (work->scriptTask != 0) {
                        work->scriptTask = 0;
                    }
                    work->scriptTask = scrCreateTaskFromHeader(0xA, gFldUnitsPc[work->unitIndex].scrMemory, work->scriptProcIndex);
                    func_0035c1a0(work->scriptTask, &gFldUnitsPc[work->unitIndex]);
                    K_FldFrame_SetMoverUpdateMode(work->body->moverTask, 1);
                    if ((s16)mdlAnimGetId(work->mainModel->mdl, 0) == func_001ded40(gFldUnitsPc[work->unitIndex].charId)) {
                        mdlAnimSet(work->mainModel->mdl, 0, (s16)func_001dde00(gFldUnitsPc[work->unitIndex].charId), 8, 1);
                    }
                    skip = work->unitIndex;
                    for (i = 1; i < 4; i++) {
                        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && skip != i) {
                            other = gFldUnitsPc[i].thinkTask->workData;
                            other->paused = 1;
                            K_FldFrame_SetMoverUpdateMode(other->body->moverTask, 1);
                            if ((s16)mdlAnimGetId(other->mainModel->mdl, 0) == func_001ded40(gFldUnitsPc[i].charId)) {
                                mdlAnimSet(other->mainModel->mdl, 0, (s16)func_001dde00(gFldUnitsPc[i].charId), 8, 1);
                            }
                        }
                    }
                    FUN_004532d0(1);
                    func_001e1360(K_Field_Get()->playerPadTask, 1);
                    func_001d3810(K_Field_Get()->reaperTask, 1);
                    K_FldEvent_001cd670(K_Field_Get()->eventTask, 1);
                    K_Encount_SetPaused(1);
                    if (K_Field_Get()->mapTask != 0) {
                        FUN_00429e80(K_Field_Get()->mapTask, 0);
                    }
                    if (K_Field_Get()->partyPanelTask != 0) {
                        func_0018c0c0(K_Field_Get()->partyPanelTask, 0);
                    }
                    if (K_Field_Get()->footstepOwner != 0) {
                        func_0018eb30(K_Field_Get()->footstepOwner, 0);
                    }
                } else {
                    break;
                }
            } else {
                script = scrCreateTaskFromScriptMemory(0xA, gFldUnitsPc[work->unitIndex].scrMemory, gFldUnitsPc[work->unitIndex].scrSize, work->scriptProcIndex);
                func_0035c1a0(script, &gFldUnitsPc[work->unitIndex]);
                work->scriptRequested = 0;
                return;
            }
            work->unk_1236 = 1;
    }
    case 1: {
        YUnitWork *other;
        s32 i;
        s8 skip;

            if (kwlnTaskExists(work->scriptTask) == 0) {
                if (work->scriptProcIndex == 0) {
                    switch (work->unitIndex) {
                    case 1:
                        DAT_007ce6cc = 0;
                        break;
                    case 2:
                        DAT_007ce6d0 = 0;
                        break;
                    case 3:
                        DAT_007ce6d4 = 0;
                        break;
                    }
                }
                if (work->scriptProcIndex == 0 || work->scriptProcIndex == 1 || work->scriptProcIndex == 2) {
                    skip = work->unitIndex;
                    for (i = 1; i < 4; i++) {
                        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && skip != i) {
                            other = gFldUnitsPc[i].thinkTask->workData;
                            other->paused = 0;
                            K_FldFrame_SetMoverUpdateMode(other->body->moverTask, 0);
                        }
                    }
                    K_FldFrame_SetMoverUpdateMode(work->body->moverTask, 0);
                    FUN_004532d0(0);
                    func_001e1360(K_Field_Get()->playerPadTask, 0);
                    func_001d3810(K_Field_Get()->reaperTask, 0);
                    K_FldEvent_001cd670(K_Field_Get()->eventTask, 0);
                    K_Encount_SetPaused(0);
                    if (K_Field_Get()->mapTask != 0) {
                        FUN_00429e80(K_Field_Get()->mapTask, 1);
                    }
                    if (K_Field_Get()->partyPanelTask != 0) {
                        func_0018c0c0(K_Field_Get()->partyPanelTask, 1);
                    }
                    if (K_Field_Get()->footstepOwner != 0) {
                        func_0018eb30(K_Field_Get()->footstepOwner, 1);
                    }
                }
                work->scriptRequested = 0;
            }
            break;
    }
    case 2:
        break;
    }
}

#pragma pop
#pragma opt_loop_invariants reset

// FUN_0043A960
void FUN_0043a960(KwlnTask *task)
{
    YUnitWork *work;

    work = task->workData;
    switch (work->unk_1237) {
    case 0:
        work->unk_1237 = work->unk_1237 + 1;
        break;
    case 1:
        work->unk_1237 = work->unk_1237 + 1;
        break;
    case 2:
        work->unk_1238 = 0;
        work->unk_1239 = -1;
        work->unk_1226 = -1;
        break;
    }
}


#define Y_HEAL_CASE(INDEX, HEAL, DIVISOR) \
    do { \
        if (datGetPcSkillUsability((s16)unit->charId, id) == 0) { \
            f32 bonus; \
            f32 amount; \
            f32 ratio; \
            f32 score; \
            FUN_0017be10(1, 1, skills[i], 0, &out0, &out1, &out2); \
            heal[INDEX] = (f32)(HEAL); \
            amount = (f32)(datGetPcSkillCost(1, skills[i]) DIVISOR); \
            ratio = (f32)need / heal[INDEX]; \
            bonus = 0.0f; \
            if (ratio < 1.0f) { \
                bonus = (f32)(s16)(10.0f * (1.0f - ratio)) / 10.0f; \
            } \
            score = amount * ratio + bonus * amount; \
            if (bestIndex == -1) { \
                bestScore = score; \
                bestIndex = (INDEX); \
                bestSkill = *entry; \
            } else if (!(bestScore <= score)) { \
                bestScore = score; \
                bestIndex = (INDEX); \
                bestSkill = *entry; \
            } \
        } \
    } while (0)

/* measured: FUN_0043A9D0 edit instructions 107 -> 0 with opt_loop_invariants on + opt_lifetimes on; the six skill cases keep their own `skills[i]` address (a shared `skills + i` pointer merges with `entry`)
 * and `limit > hp` is the loop test (`hp < limit` takes a different compare register). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* The party member's target check, an ordinary small predicate with early returns that retail inlines: the `datUnitIsGenusDefeated == 1` exit is its own copy (`move v1,zero; b` at 0x43ab74), every
 * other failing condition (active test 0x43aba4, wounded and within-distance tests of the two slot arms 0x43ac10 / 0x43ac38 and 0x43acac / 0x43acd8) branches to one shared tail (`move v1,zero` at 0x43ace8) and the
 * successes fall into the join at 0x43acec. Measured alternatives (if/else assignments, a ternary, an `&&` chain) all cost 14 more words; only returns in an inlined function give 0 edits. */
static inline s32 Y_CanHealTarget(FldUnit *unit, s16 slot, char target)
{
    s16 limit;
    s32 wounded;
    s32 active;

    if (datUnitIsGenusDefeated(gFldUnitsPc[slot].genusBase) == 1) {
        return 0;
    }
    active = gFldUnitsPc[slot].genusBase != NULL;
    if (active != 0) {
        active = gFldUnitsPc[slot].resrc != NULL;
    }
    if (active != 0) {
        if (slot == 0) {
            limit = datGetMaxHp(PC_HERO) * 100 / 100;
            wounded = datGetHp(PC_HERO) < limit;
            if (wounded == 1 && K_FldEvent_AreUnitsWithinDist(unit, &gFldUnitsPc[0], 500.0f) == 1) {
                return 1;
            }
        } else {
            limit = datGetMaxHp(gFldUnitsPc[slot].charId) * 100 / 100;
            wounded = (u16)FUN_0043c910(target) < limit;
            if (wounded == 1 && K_FldEvent_AreUnitsWithinDist(unit, &gFldUnitsPc[slot], 500.0f) == 1) {
                return 1;
            }
        }
    }
    return 0;
}

// FUN_0043A9D0
s16 FUN_0043a9d0(char user, char target, char mode)
{
    u16 *entry;
    s16 result;
    u16 *skills;
    s16 missing;
    s16 slot;
    s16 limit;
    f32 bestScore;
    s16 bestIndex;
    u16 skillId;
    s16 pcId;
    s8 groupCount;
    s32 out0;
    f32 heal[6];
    s16 bestSkill;
    s32 valid;
    s16 hp;
    u16 kind;
    u16 id;
    s32 out1;
    s32 j;
    s32 out2;
    FldUnit *row;
    FldUnit *unit;
    s32 i;
    s8 found;
    s8 usedGroup;
    s32 need;
    s8 usable;

    result = -1;
    found = 0;
    groupCount = 1;
    usable = 0;
    usedGroup = 0;
    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[user].charId);
    i = 0;
    unit = &gFldUnitsPc[user];
    for (; i < 8; i++) {
        entry = skills + i;
        id = *entry;
        if (id != 0) {
            switch (id) {
            case 0xc0:
            case 0xc1:
            case 0xc2:
            case 0xc3:
            case 0xc4:
            case 0xc5:
                if (datGetPcSkillUsability((s16)unit->charId, id) == 0) {
                    usable = 1;
                }
                found = 1;
                break;
            }
        }
    }
    if (found == 0) {
        return 3;
    }
    if (usable == 0) {
        return 4;
    }
    if (FUN_00435440(user) == 0) {
        return 2;
    }
    slot = target;
    valid = Y_CanHealTarget(unit, slot, target);
    if (valid == 0) {
        return 2;
    }
    if (mode == 1) {
        groupCount = FUN_00435440(user);
    }
    if (slot == 0) {
        missing = datGetMaxHp(PC_HERO) - datGetHp(PC_HERO);
        hp = datGetHp(PC_HERO);
        limit = datGetMaxHp(PC_HERO) * 100 / 100;
        pcId = 1;
    } else {
        missing = datGetMaxHp(gFldUnitsPc[target].charId) - (u16)FUN_0043c910(target);
        hp = datGetHp(gFldUnitsPc[target].charId);
        limit = datGetMaxHp(gFldUnitsPc[target].charId) * 100 / 100;
        pcId = gFldUnitsPc[target].charId;
    }
    do {
        need = (s16)(limit - hp);
        bestIndex = -1;
        i = 0;
        need = need - hp;
        for (; i < 8; i++) {
            entry = skills + i;
            id = *entry;
            if (id != 0) {
                switch (id) {
                case 0xc0:
                    Y_HEAL_CASE(0, out0, );
                    break;
                case 0xc1:
                    Y_HEAL_CASE(1, out0, );
                    break;
                case 0xc2:
                    Y_HEAL_CASE(2, missing, );
                    break;
                case 0xc3:
                    Y_HEAL_CASE(3, out0, / (u32)groupCount);
                    break;
                case 0xc4:
                    Y_HEAL_CASE(4, out0, / (u32)groupCount);
                    break;
                case 0xc5:
                    Y_HEAL_CASE(5, missing, / (u32)groupCount);
                    break;
                }
            }
        }
        if (bestIndex == -1) {
            break;
        }
        hp = (f32)hp + heal[bestIndex];
        skillId = bestSkill;
        datApplyPcSkill((s16)unit->charId, pcId, skillId, 0);
        kind = datGetPcSkillCostType((s16)unit->charId, skillId);
        if (kind == 1) {
            datSetHp((s16)unit->charId, datGetHp((s16)unit->charId) - datGetPcSkillCost((s16)unit->charId, skillId));
        } else if (kind == 2) {
            datSetSp((s16)unit->charId, datGetSp((s16)unit->charId) - datGetPcSkillCost((s16)unit->charId, skillId));
        }
        switch (bestIndex) {
        case 3:
        case 4:
        case 5:
            for (j = 0; j < 4; j++) {
                if (j != slot) {
                    if (Y_UnitRow_IsActive(&gFldUnitsPc[j]) == 1) {
                        row = &gFldUnitsPc[j];
                        if (K_FldEvent_AreUnitsWithinDist(unit, row, 500.0f) == 1) {
                            datApplyPcSkill((s16)unit->charId, (s16)row->charId, bestSkill, 0);
                        }
                    }
                }
            }
            usedGroup = 1;
            break;
        }
        result = 1;
    } while (limit > hp);
    if (bestIndex == -1) {
        result = 0;
    }
    if (result == 1 && usedGroup == 1) {
        result = 5;
    }
    return result;
}
#pragma pop

#pragma push
/* measured: FUN_0043b980 edit instructions 66 -> 0 with opt_loop_invariants on, FUN_0017be10 taking the two unit ids as s16 and the 0xCA arm re-reading skills[i]. */
#pragma opt_loop_invariants on
// FUN_0043B980
short FUN_0043b980(char slotA, char slotB)
{
    s32 i;
    short best;
    u16 *skills;
    u16 *entry;
    u16 id;
    FldUnit *rowA;
    s16 pcIdB;
    s32 out0;
    s32 out1;
    s32 out2;

    best = -1;
    pcIdB = slotB == 0 ? 1 : (s16)gFldUnitsPc[slotB].charId;
    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slotA].charId);
    i = 0;
    rowA = &gFldUnitsPc[slotA];
    for (; i < 8; i++) {
        entry = skills + i;
        id = *entry;
        if (id == 0) {
            continue;
        }
        if (id == 0xca) {
            if (datGetBadStatusNoDown(pcIdB) == 0x80 && datGetPcSkillUsability((s16)rowA->charId, *entry) == 0) {
                FUN_0017be10((s16)gFldUnitsPc[slotA].charId, pcIdB, skills[i], 0, &out0, &out1, &out2);
                return skills[i];
            }
            if (FUN_0043bc20(slotB) > 0 && (datGetBadStatusNoDown(pcIdB) & UNIT_BADSTATUS_POISON) != 0 &&
                datGetPcSkillUsability((s16)rowA->charId, *entry) == 0) {
                FUN_0017be10((s16)rowA->charId, pcIdB, skills[i], 0, &out0, &out1, &out2);
                best = skills[i];
            }
        } else if (id == 0xcb) {
            if (datGetBadStatusNoDown(pcIdB) != 0 && datGetPcSkillUsability((s16)rowA->charId, *entry) == 0) {
                FUN_0017be10((s16)rowA->charId, pcIdB, *entry, 0, &out0, &out1, &out2);
                if (FUN_0043bc20(slotB) > 1) {
                    return *entry;
                }
                best = *entry;
            }
        }
    }
    return best;
}

#pragma pop
// FUN_0043BC20
char FUN_0043bc20(char slot)
{
    char count;
    s16 pcId;

    count = 0;
    pcId = slot == 0 ? 1 : (s16)gFldUnitsPc[slot].charId;
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_CHARM) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_DISTRESS) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_DIZZY) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_FEAR) != 0) {
        count++;
    }
    datGetBadStatusNoDown(pcId); /* bit 0x10 is queried but never counted */
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_FREEZE) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_SHOCK) != 0) {
        count++;
    }
    if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_POISON) != 0) {
        count++;
    }
    return count;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_0043BDA0
short FUN_0043bda0(char slotA, char slotB)
{
    s32 i;
    short best;
    u16 *skills;
    u16 *entry;
    u16 id;
    FldUnit *rowA;
    FldUnit *rowB;
    s32 out0;
    s32 out1;
    s32 out2;

    best = -1;
    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slotA].charId);
    i = 0;
    rowA = &gFldUnitsPc[slotA];
    rowB = &gFldUnitsPc[slotB];
    for (; i < 8; i++) {
        entry = skills + i;
        id = *entry;
        if (id == 0) {
            continue;
        }
        if (id == 0xcc) {
            if (datGetPcSkillUsability((s16)rowA->charId, id) == 0) {
                FUN_0017be10((s16)rowA->charId, (s16)rowB->charId, *entry, 0, &out0, &out1, &out2);
                if (best != 0xcd) {
                    best = *entry;
                }
            }
        } else if (id == 0xcd) {
            if (datGetPcSkillUsability((s16)rowA->charId, id) == 0) {
                FUN_0017be10((s16)gFldUnitsPc[slotA].charId, (s16)gFldUnitsPc[slotB].charId, skills[i], 0, &out0, &out1, &out2);
                return skills[i];
            }
        }
    }
    return best;
}

#pragma pop
// FUN_0043BF50
void FUN_0043bf50(KwlnTask *task)
{
    YUnitWork *work = task->workData;

    switch (work->unk_1255) {
    case 0:
        K_FldFrame_ClearMovePoints(work->body->moverTask);
        K_FldFrame_SetMovePathMode(work->body->moverTask, 0);
        {
            RwV3d from = mdlGetMatrix(work->body->mdl)->pos;
            RwV3d hero = K_FldFrame_CtlGetPos(gFldUnitsPc[work->unk_1226].resrc->collisCtlTask);
            RwV3d delta;
            RwV3d aim;

            delta.x = from.x - hero.x;
            delta.y = from.y - hero.y;
            delta.z = from.z - hero.z;
            RwV3dNormalize(&delta, &delta);
            aim.x = 200.0f * delta.x;
            aim.y = 200.0f * delta.y;
            aim.z = 200.0f * delta.z;
            aim.x = aim.x + hero.x;
            aim.y = aim.y + hero.y;
            aim.z = aim.z + hero.z;
            K_FldFrame_AddMovePoint(work->body->moverTask, &aim, 25.6f);
        }
        work->unk_1255 = 1;
    case 1:
        if (K_FldFrame_GetMovePointCount(work->body->moverTask) != 0) {
            return;
        }
        FUN_00456ea0(task, work->unitIndex, (s8)work->unk_1226);
        work->unk_1255 = 2;
        if (gYFollowerDash == 1) {
            FUN_0043c7a0(work->unitIndex, 2);
            return;
        } else if (gYFollowerDash == 0) {
            FUN_0043c7a0(work->unitIndex, 1);
            return;
        }
        break;
    case 2:
        work->unk_1254 = 0;
        break;
    }
}
#pragma push
#pragma opt_loop_invariants on
/* measured: FUN_0043c180 edit instructions 75 -> 0 (opt_common_subs off made the active test fold to two sltu; the row pointer is assigned just before the distance
 * call so the test and the argument share one address; the skill owner is read through gFldUnitsPc[slot] so the hoisted address is rebuilt after the call). */
// FUN_0043C180
short FUN_0043c180(char slotIndex)
{
    FldUnit *self;
    FldUnit *other;
    u16 skillId;
    s32 slot;
    s32 i;
    short best;
    u16 bestScore;
    u16 *skills;
    u16 score;

    best = 0;
    bestScore = 0;
    slot = 1;
    self = &gFldUnitsPc[slotIndex];
    for (; slot < 4; slot++) {
        if (slotIndex != slot) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1) {
                other = &gFldUnitsPc[slot];
                if (K_FldEvent_AreUnitsWithinDist(self, other, 500.0f) == 1) {
                    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slot].charId);
                    for (i = 0; i < 8; i++) {
                        skillId = skills[i];
                        if (skillId != 0 && skillId == SKILL_SAMARECARM && datGetPcSkillUsability((s16)gFldUnitsPc[slot].charId, skillId) == 0) {
                            score = datGetSp((s16)gFldUnitsPc[slot].charId);
                            if (bestScore < score) {
                                best = slot;
                                bestScore = score;
                            }
                        }
                    }
                }
            }
        }
    }
    return best;
}

#pragma pop
#pragma push
#pragma opt_loop_invariants on
// FUN_0043C340
short FUN_0043c340(char slotIndex)
{
    FldUnit *self;
    FldUnit *other;
    u16 skillId;
    s32 slot;
    s32 i;
    short best;
    u16 bestScore;
    u16 *skills;
    u16 score;

    best = 0;
    bestScore = 0;
    slot = 1;
    self = &gFldUnitsPc[slotIndex];
    for (; slot < 4; slot++) {
        if (slotIndex != slot) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 1) {
                other = &gFldUnitsPc[slot];
                if (K_FldEvent_AreUnitsWithinDist(self, other, 500.0f) == 1) {
                    skills = datPersonaGetSkillsByPcId(gFldUnitsPc[slot].charId);
                    for (i = 0; i < 8; i++) {
                        skillId = skills[i];
                        if (skillId != 0 && skillId == SKILL_RECARM && datGetPcSkillUsability((s16)gFldUnitsPc[slot].charId, skillId) == 0) {
                            score = datGetSp((s16)gFldUnitsPc[slot].charId);
                            if (bestScore < score) {
                                best = slot;
                                bestScore = score;
                            }
                        }
                    }
                }
            }
        }
    }
    return best;
}

#pragma pop
// FUN_0043C500
void* Y_Misc_UpdateTreasureFreeProcTask(KwlnTask* task)
{
    YArgTaskWork *work;
    ResrcModelChar *resource;
    Model *object;

    work = ((KwlnTask *)task)->workData;
    switch (work->state) {
    case 0:
        resource = (ResrcModelChar *)MT_Scene_GetRes(((YUnitActorData *)work->arg)->resourceId);
        work->resource = (u32)resource;
        if (resource == NULL) {
            work->state = 2;
            break;
        }
        object = resource->effects[1];
        if (object == NULL) {
            work->state = 2;
            break;
        }
        mdlAnimSet(object, 0, 1, 0, 0);
        work->state = 1;
    case 1:
        object = ((ResrcModelChar *)work->resource)->effects[1];
        if (object == NULL) {
            work->state = 2;
            func_001d22a0((FldObject*)work->arg);
        } else if ((((ResrcModelChar *)work->resource)->base.flags & 2) != 0) {
            if (object->animSlots[0].anim.isAnimEnd == 1) {
                func_001d22a0((FldObject*)work->arg);
                work->state = 2;
            }
        } else {
            func_001d22a0((FldObject*)work->arg);
            work->state = 2;
        }
        break;
    case 2:
        return KWLNTASK_STOP;
    case 3:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0043C660
void Y_Misc_DestroyTreasureFreeProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_0043C690
KwlnTask *Y_Misc_CreateTreasureFreeProcTask(void *arg)
{
    YArgTaskWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YArgTaskWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreateWithAutoPriority(NULL, 10, "treasure free proc", Y_Misc_UpdateTreasureFreeProcTask,
                                              Y_Misc_DestroyTreasureFreeProcTask, work);
        work->state = 0;
        work->arg = arg;
    }
    return task;
}

// FUN_0043C730
s32 FUN_0043c730(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    if (work->scriptRequested == 1) {
        return 0;
    }
    if (work->unk_1238 == 1) {
        return 0;
    }
    return work->unk_1254 != 1;
}

// FUN_0043C7A0
void FUN_0043c7a0(char slot, u8 value)
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->unk_01 = value;
    work->unk_1223 = 0;
    work->unk_1224 = 0;
    work->unk_1220 = 0;
    work->unk_1221 = 0;
    work->unk_1218 = 0;
}

// FUN_0043C7F0
char FUN_0043c7f0(char slot)
{
    char result;

    if (slot == 0) {
        result = 0;
    } else if (slot < 4) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[slot]) == 0) {
            result = 6;
        } else {
            result = ((YUnitWork *)gFldUnitsPc[slot].thinkTask->workData)->unk_01;
        }
    } else {
        if (Y_UnitRow_IsActive(&gFldUnitRows86e6a0[slot]) == 0) {
            result = 6;
        } else {
            result = ((YUnitWork *)gFldUnitRows86e6a0[slot].thinkTask->workData)->unk_02;
        }
    }
    return result;
}

// FUN_0043C910
u32 FUN_0043c910(char slot)
{
    /* retail view (config/retail_view_allowlist.txt): this unit returns the call's word unnarrowed. */
    extern u32 datGetMaxHp(s16 pcId);
    u32 result;
    s32 index = slot;

    if (slot == 0) {
        result = datGetMaxHp(PC_HERO);
    } else if (slot < 4) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[index]) == 0) {
            result = 0;
        } else {
            result = gFldUnitsPc[index].genusBase->unit->hp;
        }
    } else {
        if (Y_UnitRow_IsActive(&gFldUnitRows86e6a0[index]) == 0) {
            result = 0;
        } else {
            result = gFldUnitRows86e6a0[index].genusBase->unit->hp;
        }
    }
    return result;
}

#pragma push
#pragma opt_loop_invariants on
/* W373/W419 measured propagation off: nd34998/object43300; on: nd35860/object44904; on matches retail frame -0x1f0 vs off -0x240. */
#pragma opt_propagation on
/* W419 negative: sinking the case29 float local after FUN_004222d0 regressed nd35564/object44892 to nd35841/object44900; reverted. */
/* W419 negative: sinking the case23 float local after FUN_00448060 regressed nd35547/object44884 to nd35927/object44900; reverted. */
/* W419 negative: reordering the case27 post-call float assignments regressed nd35547/object44884 to nd35800/object44872; reverted. */
/* W419 negative: whole float-census sink candidate (case27/case29 survivors after calls; case23 helper int) regressed nd35545/object44884 (rate .791930) to nd35785/object44864 (rate .797633); reverted. */
#pragma pop
#pragma opt_propagation reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma opt_common_subs reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
/* W373 singles base 2419/3208; loop 2428/3208; common 2617/3520; life 2419/3208; propagation 2363/3164; strength 2419/3208; dead 2424/3208. */
#pragma opt_propagation off
#pragma pop
#pragma opt_propagation reset
#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 3031/3984; loop 3031/3984; common 3342/4200; life 3032/3984; propagation 3102/3900; strength 3031/3984; dead 2995/3984. */
#pragma opt_dead_assignments off
#pragma pop

#pragma opt_dead_assignments reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma pop
/* W409 measured: baseline NONMATCHING 2080/2160 nd1425; local DAT_0086edf4 uses 2104/2160 nd1405. */
/* W409 measured: baseline NONMATCHING 1696/1760 nd1190; local DAT_0086edf4 + DAT_0086ef10 uses 1752/1760 nd1125. */
#pragma push
/* W373 singles base 4381/5952; loop 4381/5952; common 4521/6152; life 4379/5952; propagation 4377/5944; strength 4381/5952; dead 4377/5944; pair life+prop 4376/5944; life+dead 4376/5944; prop+dead 4377/5944. */
#pragma opt_lifetimes on
#pragma opt_propagation off
/* W414 YMisc negative: FUN_00452a70 is present after the 0x15, 0x14, and outer FUN_004523c0 paths in retail; direct-call source variants measured object 6028/5968 (over window), with no under-window shape found. */
#pragma pop
#pragma opt_lifetimes reset
#pragma opt_propagation reset
/* Measured: propagation moves the zero initialization ahead of the work-data load (nd 8). */
#pragma push
#pragma opt_propagation off
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
/* W373 singles base 330/488; loop 330/488; common 327/500; life 330/488; propagation 330/488; strength 330/488; dead 330/488. */
#pragma pop
#pragma opt_common_subs reset
#pragma push
/* W373 singles base 398/600; loop 398/600; common 417/620; life 398/600; propagation 394/608; strength 398/600; dead 394/596; pair propagation+dead 394/608. */
#pragma opt_propagation off
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_propagation reset
#pragma opt_dead_assignments reset
#pragma push
#pragma opt_loop_invariants on
/* W212: first divergence is the prologue (ours 0x100-byte frame, retail 0x150);
 * the missing 0x50 bytes are live search-state/aggregate structure, not a transfer
 * from the scalar FUN_00431aa0 template. */
/* W373 singles base 683/912; loop 683/912; common 783/1016; life 683/912; propagation 674/908; strength 683/912; dead 674/908; pair propagation+dead 674/908. */
#pragma opt_propagation off
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_propagation reset
#pragma opt_dead_assignments reset
/* measured opt_loop_invariants on: 880/864 nd650; off: 864/864 nd109; + opt_lifetimes on: 864/864 nd77; retained */
#pragma opt_loop_invariants off
#pragma opt_lifetimes on
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop

/* W212: first divergence is offset 40 (global-base setup and saved work pointer);
 * the 260-byte object deficit confirms a full four-direction path reconstruction,
 * not the matched FUN_00431aa0 dispatch idiom. */
#pragma push
/* W373 singles base 1697/2260; loop 1697/2260; common 1909/2600; life 1697/2260; propagation 1625/2208; strength 1697/2260; dead 1713/2252. */
#pragma opt_propagation off
#pragma push
#pragma opt_loop_invariants on
#pragma pop

#pragma pop
#pragma opt_propagation reset
#undef fStack_20
#undef fStack_1c
#undef fStack_18
#undef fStack_10
#undef fStack_c
#undef fStack_8
#undef fStack_90
#undef fStack_8c
#undef fStack_88

#pragma push
/* W373 singles base 432/616; loop 432/616; common 405/620; life 432/616; propagation 426/604; strength 432/616; dead 432/616; pair common+prop 405/620. */
#pragma opt_propagation off
#pragma pop
#pragma opt_common_subs reset
#pragma opt_propagation reset
#pragma push
/* W373 singles base 338/592; loop 338/592; common 500/736; life 338/592; propagation 399/596; strength 338/592; dead 113/588. */
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_dead_assignments reset
#pragma push
/* W373 singles base 2278/2876; loop 2278/2876; common 2434/3048; life 2287/2860; propagation 2261/2868; strength 2278/2876; dead 2285/2880. */
#pragma opt_propagation off
/* W212: hoisting the first-loop invariants and preserving its distinct one/five
 * values improved nd287 -> nd283 (340 -> 332 bytes).  The remaining offset-0
 * divergence is the combined retail preheader; no window growth was introduced. */
#pragma pop
#pragma opt_propagation reset
#pragma push
/* W380 measured FUN_00455B50: pre-closure 336/243; loop_invariants on 336/243 (window 416). Restores a setting lost when a leaked file-scope pragma was closed. */
#pragma opt_loop_invariants on
#pragma pop
#pragma opt_loop_invariants reset

#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 172/248; loop 172/248; common 190/284; life 152/248; propagation 168/240; strength 172/248; dead 172/248; pair life+prop 145/240. */
#pragma opt_lifetimes on
#pragma opt_propagation off

#pragma pop
#pragma opt_lifetimes reset
#pragma opt_propagation reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 776/1060; loop 776/1060; common 803/1112; life 776/1060; propagation 768/1052; strength 776/1060; dead 754/1056; pair propagation+dead 768/1052. */
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_dead_assignments reset
#pragma push
#pragma opt_lifetimes on
#pragma pop

#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 1965/2932; loop 1965/2932; common 2111/3096; life 1965/2932; propagation 1965/2932; strength 1965/2932; dead 1964/2932. */
#pragma opt_dead_assignments off
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma pop

#pragma opt_dead_assignments reset

#pragma opt_loop_invariants on
#pragma opt_loop_invariants off
#pragma opt_loop_invariants reset

// Native `(u8)` conversion of the float local costs +4 bytes (624/608 versus 620/608); retail keeps the expanded conversion.
#pragma opt_propagation reset
#pragma push
/* W380 measured: without 632/608 nd408 (OVER window); opt_loop_invariants off 608/608 nd284.
   Restores the setting this function previously received from a leaked file-scope pragma. */

#pragma pop
#pragma opt_loop_invariants reset









// MWCC b210 floor: the sole residual is commutative addu $v0,$a0,$v0 versus retail's
// addu $v0,$v0,$a0.






#pragma opt_lifetimes reset



#pragma opt_lifetimes reset
#pragma opt_propagation reset

#pragma opt_lifetimes reset





#pragma opt_common_subs reset

#pragma opt_lifetimes reset
