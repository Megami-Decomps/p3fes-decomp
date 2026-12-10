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
#include "Event/Fcl/fclRound2Ids.h"
extern f32 sinf(f32 value);
extern f32 cosf(f32 value);
extern u32 FUN_003cdcd0(KwlnTask* task, u32 phase, u32 duration, u32 flags);
extern u8 FUN_003cdd80(KwlnTask* task);
u32 FUN_00418340(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00418880(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419050(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_00419f20(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041a3f0(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041a900(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041aff0(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 FUN_0041add0(FclCmbEffWork *work, FclCmbEffCmdNode *node);
void K_View_SetFov(RwCamera *camera, f32 fov);
f32 K_View_GetFov(RwCamera *camera);
void *FUN_004f1ed0(FclCmbEffVertex *vertices, u32 count, RwMatrix *ltm, u32 flags);
/* Four arguments at this call site (retail sets a0-a3 and leaves a4/a5 untouched); the
   definition (fclShopMisc.c) has six, so this is an unprototyped call. */
void fclDrawPackSprite();
#include "sce/eeregs.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "h_snd.h"
#include "Main/Social/sfl_result.h"
/* FldEvent_HasLineOfSight, K_FldFrame_AddMovePoint and K_FldFrame_AddTurnPoint take a `const RwV3d*` (k_event.h, k_fldFrame.h); every call here passes the address of
 * the position (a by-value view of the position, which this unit once carried, compiles to the same bytes: no block-scope
 * declarations are needed). */

static float sCombinePanelRingTilt; // 007cda68. Fusion ingredient panel ring tilt, in degrees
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
extern void sdkSndStartStream(int, int, int, int);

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
    work->flags |= FCLCMBEFF_WORK_LOADING;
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
    if ((work->flags & FCLCMBEFF_WORK_RUNNING) != 0 || (work->flags & FCLCMBEFF_WORK_LOADING) != 0 || FUN_0041b530(work) != 0) {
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
        work->flags &= ~FCLCMBEFF_WORK_LOADING;
    case 2:
        if (FUN_0041b530(work) == 0) {
            break;
        }
        work->state = 3;
    case 3:
        FUN_0041b550(work);
        work->state = 4;
        work->flags |= FCLCMBEFF_WORK_RUNNING;
        work->flags |= FCLCMBEFF_WORK_PLAYING;
    case 4:
        if (FUN_0041b5c0(work, work->script) != 0) {
            work->state = 2;
            work->flags &= ~FCLCMBEFF_WORK_RUNNING;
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
    if ((work->flags & FCLCMBEFF_WORK_PLAYING) == 0) {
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
    if ((work->flags & FCLCMBEFF_WORK_PLAYING) == 0) {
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
    if ((work->flags & FCLCMBEFF_WORK_PLAYING) == 0) {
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
    if ((work->flags & FCLCMBEFF_WORK_PLAYING) == 0) {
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
        { FCLCMBEFF_ITEM_MODEL, "facility/effect/card_b.RMD" },
        { FCLCMBEFF_ITEM_MESH, "facility/effect/mahoujin.tmx" },
        { (0x300 | FCLCMBEFF_ITEM_SCENE), NULL },
        { FCLCMBEFF_ITEM_CARD_RESOURCE, NULL },
        { (0x100 | FCLCMBEFF_ITEM_PANEL), NULL },
        { FCLCMBEFF_ITEM_EFFECT, "facility/effect/GAT01_01.EPL" },
        { (0x100 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GAT02_01.EPL" },
        { (0x200 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GAT03_01.EPL" },
        { (0x700 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GAT_PER.EPL" },
        { (0x500 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GAT07_01.EPL" },
        { (0x600 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GAT09_01.EPL" },
        { (0x800 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GL02.EPL" },
        { (0x900 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GL03.EPL" },
        { (0xa00 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GL04.EPL" },
        { (0xb00 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GL05.EPL" },
        { (0xc00 | FCLCMBEFF_ITEM_EFFECT), "facility/effect/GL06.EPL" },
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
    FUN_004180e0(work->pool, FCLCMBEFF_ITEM_SCENE);
    return 0;
}

extern void func_00209f00(void *panel);
extern void func_0020c590(void *panel, s32 id);
extern void func_0020cc80(void *panel, const f32 *value);
extern void pscModelSetSpriteScale(void *panel, const RwV3d *scale);
extern void pscModelSetCameraFrame(void *panel, RwFrame *frame);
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
        case FCLCMBEFF_ITEM_EFFECT:
            load->fileData = H_Cdvd_CacheFindFile(request->path, &fileSize);
            finished = 1;
            break;
        case FCLCMBEFF_ITEM_MESH:
            load->fileData = H_Cdvd_CacheFindFile(request->path, &fileSize);
            break;
        case FCLCMBEFF_ITEM_MODEL:
            if (request->path == NULL) {
                K_Assert("fclCombineEffect.c", 0x324);
            }
            load->fileData = H_Cdvd_CacheFindFile(request->path, &fileSize);
            load->fileSize = fileSize;
            break;
        case FCLCMBEFF_ITEM_SCENE:
            if (request->key.sub == 3) {
                psModelSetPersona(work->sceneHandle, work->init.resultPersonaId);
            }
            break;
        case FCLCMBEFF_ITEM_CARD_RESOURCE:
            gcResInit(FUN_004180e0(work->pool, request->key.id)->object);
            load->fileData = H_Cdvd_CacheFindFile("card/gc_basic.bin", &fileSize);
            finished = 1;
            break;
        case FCLCMBEFF_ITEM_PANEL:
            for (i = 0; i < work->init.spread + 2; i++) {
                gcResRequestPersonaCardTexture(work->init.ingredientIds[i]);
            }
            break;
        }
        load->phase = 1;
    case 1:
        switch (request->key.kind) {
        case FCLCMBEFF_ITEM_EFFECT:
            if (finished == 0 && H_Cdvd_IsFileLoaded(load->file) == 0) {
                break;
            }
            if (load->file != NULL) {
                load->fileData = load->file->fileMemory;
            }
            item = FUN_004180e0(work->pool, request->key.id);
            item->object = FUN_0034fcd0(load->fileData);
            item->flags |= FCLCMBEFF_PASS_MAIN;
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
        case FCLCMBEFF_ITEM_MESH:
            if (load->fileData == NULL && finished == 0 && H_Cdvd_IsFileLoaded(load->file) == 0) {
                break;
            }
            if (load->file != NULL) {
                load->fileData = load->file->fileMemory;
            }
            if (load->stream == NULL) {
                load->stream = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, request->path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "fclCombineEffect.c", 0x361);
            }
            {
                RwV3d positions[4] = { { -212.0f, 212.0f, 0.0f }, { 212.0f, 212.0f, 0.0f }, { -212.0f, -212.0f, 0.0f }, { 212.0f, -212.0f, 0.0f } };
                RwV2d texCoords[4] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f } };
                u8 colors[16] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
                RwTexture *texture;

                texture = hsfdAsyncTakeResult(load->stream, &ready, NULL);
                if (ready != 0) {
                    item = FUN_004180e0(work->pool, request->key.id);
                    item->object = FUN_0041bc90(positions, texCoords, colors, 4, texture);
                    ((FclCmbEffMesh *)item->object)->flags |= 1;
                    item->flags |= FCLCMBEFF_PASS_SP;
                    load->stream = NULL;
                    if (load->file != NULL) {
                        H_Cdvd_Destroy(load->file);
                    }
                    load->file = NULL;
                    finished = 1;
                }
            }
            break;
        case FCLCMBEFF_ITEM_MODEL:
            if ((load->model != NULL || (load->model = mdlCreateFromRmdMemory(MODEL_TYPE_PERSONAFCL, 0x101, load->fileData, load->fileSize, 0)) != NULL) &&
                mdlStreamRead(load->model) != 0) {
                item = FUN_004180e0(work->pool, request->key.id);
                item->object = load->model;
                item->flags |= FCLCMBEFF_PASS_3D;
                if (load->file != NULL) {
                    H_Cdvd_Destroy(load->file);
                }
                load->file = NULL;
                finished = 1;
                load->model = NULL;
            }
            break;
        case FCLCMBEFF_ITEM_SCENE:
            if (request->key.sub == 3 && func_003cdc80(work->sceneHandle) != 0) {
                finished = 1;
            }
            break;
        case FCLCMBEFF_ITEM_CARD_RESOURCE:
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
        case FCLCMBEFF_ITEM_PANEL:
            gcResUpdate();
            if (gcResHasPendingRequests() == 0) {
                item = FUN_004180e0(work->pool, FCLCMBEFF_ITEM_PANEL_SET);
                ((FclCmbEffPanelSet *)item->object)->count = work->init.spread + 2;
                for (i = 0; i < work->init.spread + 2; i++) {
                    RwV3d scale = { 13.0f, 13.0f, 13.0f };
                    f32 depth = DAT_007cda6c;
                    FclCmbEffItem *panel;

                    panel = FUN_004180e0(work->pool, (s16)(((i & 0xff) << 8) | FCLCMBEFF_ITEM_PANEL));
                    panel->flags |= FCLCMBEFF_PASS_SP;
                    ((FclCmbEffPanelSet *)item->object)->panel[i] = panel;
                    func_00209f00(panel->object);
                    func_0020c590(panel->object, work->init.ingredientIds[i]);
                    func_0020cc80(panel->object, &depth);
                    pscModelSetSpriteScale(panel->object, &scale);
                    pscModelSetCameraFrame(panel->object, work->cameraFrame);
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
    case FCLCMBEFF_ITEM_PANEL_SET:
        object = RwMalloc(0x20, rwMEMHINTDUR_GLOBAL);
        item->object = object;
        memset(object, 0, 0x20);
        break;
    case FCLCMBEFF_ITEM_CARD_RESOURCE:
        object = RwMalloc(0x2730, rwMEMHINTDUR_GLOBAL);
        item->object = object;
        memset(object, 0, 0x2730);
        break;
    case FCLCMBEFF_ITEM_PANEL:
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
    case FCLCMBEFF_ITEM_EFFECT:
        FUN_0034fcf0(item->object);
        break;
    case FCLCMBEFF_ITEM_MESH:
        texture = FUN_0041be50(item->object);
        if (texture != NULL) {
            RwTextureDestroy(texture);
        }
        break;
    case FCLCMBEFF_ITEM_MODEL:
        mdlDestroy(item->object);
        break;
    case FCLCMBEFF_ITEM_PANEL_SET:
        RwFree(item->object);
        break;
    case FCLCMBEFF_ITEM_CARD_RESOURCE:
        func_0021a1b0();
        RwFree(item->object);
        break;
    case FCLCMBEFF_ITEM_PANEL:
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
    case FCLCMBEFF_ITEM_EFFECT:
        FUN_0034fd10(item->object);
        break;
    case FCLCMBEFF_ITEM_MESH:
        if ((cmd->arg0 & 0x200) != 0) {
            alpha = node->frame * 255 / cmd->duration;
            FUN_0041bf10(item->object, alpha | 0xffffff00);
        }
        break;
    case FCLCMBEFF_ITEM_SCENE:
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
    case FCLCMBEFF_ITEM_EFFECT:
        mdlEffectSetChildPositionVec(item->object, &position.x);
        break;
    case FCLCMBEFF_ITEM_MESH:
        FUN_0041beb0(item->object, &position, modes.mode[command->flags & 3]);
        break;
    case FCLCMBEFF_ITEM_MODEL:
        mdlTranslate(item->object, &position, modes.mode[command->flags & 3]);
        break;
    case FCLCMBEFF_ITEM_PANEL:
        {
            f32 scale;
            screen[0] = (f32)(command->arg0 / 0xffff);
            screen[1] = (f32)(command->arg1 / 0xffff);
            scale = (f32)(command->arg2 / 0xffff);
            scale = pscModelPanelScale(item->object, scale);
            pscModelScreenPos((s32)item->object, screen, scale, &position);
            pscModelSetSpritePosition(item->object, &position.x);
        }
        break;
    case FCLCMBEFF_ITEM_SCENE:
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
    case FCLCMBEFF_ITEM_EFFECT:
        mdlEffectSetEulerRotation(item->object, (f32)(cmd->arg0 / 0xffff), (f32)(cmd->arg1 / 0xffff), (f32)(cmd->arg2 / 0xffff));
        break;
    case FCLCMBEFF_ITEM_MESH:
        FUN_0041bee0(item->object, &matrix, modes[cmd->flags & 3]);
        break;
    case FCLCMBEFF_ITEM_MODEL:
        mdlTransform(item->object, &matrix, modes[cmd->flags & 3]);
        break;
    case FCLCMBEFF_ITEM_PANEL:
        /* retail reloads the panel's object around the call: no cached sprite pointer */
        RtQuatConvertToMatrix(&((FclCmbEffSprite *)item->object)->rotation, &quatMatrix);
        RwMatrixTransform(&quatMatrix, &matrix, modes[cmd->flags & 3]);
        RtQuatConvertFromMatrix(&((FclCmbEffSprite *)item->object)->rotation, &quatMatrix);
        break;
    case FCLCMBEFF_ITEM_SCENE:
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
        case FCLCMBEFF_ITEM_EFFECT:
        case FCLCMBEFF_ITEM_MESH:
        case FCLCMBEFF_ITEM_MODEL:
            break;
        case FCLCMBEFF_ITEM_PANEL:
            pscModelGetSpritePosition(item->object, (f32 *)&node->base);
            break;
        case FCLCMBEFF_ITEM_SCENE:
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
    case FCLCMBEFF_ITEM_EFFECT:
    case FCLCMBEFF_ITEM_MESH:
    case FCLCMBEFF_ITEM_MODEL:
        break;
    case FCLCMBEFF_ITEM_PANEL:
        screen[0] = (f32)(cmd->arg0 / 0xffff);
        screen[1] = (f32)(cmd->arg1 / 0xffff);
        scale = (f32)(cmd->arg2 / 0xffff);
        scale = pscModelPanelScale(item->object, scale);
        pscModelScreenPos((s32)item->object, screen, scale, position);
        pscModelSetSpritePosition(item->object, position);
        break;
    case FCLCMBEFF_ITEM_SCENE:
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
        case FCLCMBEFF_ITEM_EFFECT:
        case FCLCMBEFF_ITEM_MESH:
        case FCLCMBEFF_ITEM_MODEL:
            break;
        case FCLCMBEFF_ITEM_PANEL:
            RtQuatConvertToMatrix(&((FclCmbEffSprite *)item->object)->rotation, &matrix);
            node->matrix = matrix;
            break;
        case FCLCMBEFF_ITEM_SCENE:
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
    nmQuatSlerp(&slerped, &from, &to,
                 (1.0f + sinf(-1.57079633f + (3.14159265f * (f32)node->frame) / (f32)cmd->duration)) / 2.0f);
    memcpy(&blended, &slerped, sizeof(RtQuat));
    switch (cmd->key.kind) {
    case FCLCMBEFF_ITEM_EFFECT:
    case FCLCMBEFF_ITEM_MESH:
    case FCLCMBEFF_ITEM_MODEL:
        break;
    case FCLCMBEFF_ITEM_PANEL:
        ((FclCmbEffSprite *)item->object)->rotation = blended;
        break;
    case FCLCMBEFF_ITEM_SCENE:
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
    case FCLCMBEFF_ITEM_SCENE:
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
    case FCLCMBEFF_ITEM_MODEL:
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
    MT_Scene_SetModelIconById(resTypeId, (u8)cmd->arg2);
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
    mdlTransform(item->object, &matrix, 0);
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
    sdkSndStartStream(HSND_BANK_BATTLE_SE, cmd->arg0Lo, cmd->arg1Lo, cmd->arg2Lo);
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
    work->pool->flags |= FCLCMBEFF_POOL_ABORT;
    return 1;
}

// FUN_00419B20
u32 FUN_00419b20(FclCmbEffWork *work)
{
    work->pool->flags |= FCLCMBEFF_POOL_FINISHED;
    return 1;
}

// FUN_00419B40
u32 FUN_00419b40(FclCmbEffWork *work)
{
    FclCmbEffPool *pool;

    pool = work->pool;
    if ((u32)pool->cmds->list.count < 2) {
        pool->flags |= FCLCMBEFF_POOL_FINISHED;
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
    case FCLCMBEFF_ITEM_SCENE:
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
    case FCLCMBEFF_ITEM_SCENE:
        if (cmd->key.sub == 0) {
            sCombinePanelRingTilt = 35.0f + 20.0f * sinf(gHalfPi * (f32)node->frame / (f32)cmd->duration);
            effect = nmListFindNodeById(work->pool->self, &work->pool->self->list, 4);
            if (effect != NULL) {
                item = effect->data;
                panels = item->object;
                for (i = 0; i < panels->count; i++) {
                    sprite = panels->panel[i]->object;
                    position.x = radius[panels->count - 2] * cosf(angles[panels->count - 2].x + (f32)i * angles[panels->count - 2].y);
                    position.y = -radius[panels->count - 2] * sinf(angles[panels->count - 2].x + (f32)i * angles[panels->count - 2].y);
                    position.z = 0.0f;
                    RwMatrixRotate(&matrix, &spinAxis, sCombinePanelRingTilt, rwCOMBINEREPLACE);
                    RwV3dTransformVector(&position, &position, &matrix);
                    position.x += center.x;
                    position.y += center.y;
                    position.z += center.z;
                    RtQuatRotate(&sprite->rotation, &spinAxis, sCombinePanelRingTilt, rwCOMBINEREPLACE);
                    pscModelSetSpritePosition(sprite, &position.x);
                }
            }
            effect = nmListFindNodeById(work->pool->self, &work->pool->self->list, 2);
            if (effect != NULL) {
                item = effect->data;
                position.x = 0.0f;
                position.y = 23.0f;
                position.z = 550;
                RwMatrixRotate(&matrix, &spinAxis, sCombinePanelRingTilt, rwCOMBINEREPLACE);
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
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 10, 7, 0);
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, 6, 1);
    }
    for (i = 0; i < panels->count; i++) {
        panel = &panels->panel[i];
        sprite = (*panel)->object;
        if (node->frame == i * 2) {
            panels->visibleMask |= 1U << i;
            (*panel)->flags |= FCLCMBEFF_ITEM_VISIBLE;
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
            pscModelSetSpritePosition(sprite, &position.x);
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
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 10, 7, 0);
    }
    for (i = 0; i < panels->count; i++) {
        FclCmbEffItem** panel = &panels->panel[i];
        FclCmbEffSprite* sprite = (*panel)->object;
        s32 startFrame = i * 2;
        u32 mask;

        if (node->frame == startFrame) {
            panels->visibleMask |= 1U << i;
            sdkSndStartStream(HSND_BANK_BATTLE_SE, (s16)i, 6, 3);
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
        RwMatrixRotate(&matrix, &spinAxis, sCombinePanelRingTilt, rwCOMBINEREPLACE);
        RwV3dTransformVector(&position, &position, &matrix);
        position.x += center.x;
        position.y += center.y;
        position.z += center.z;
        pscModelSetSpritePosition(sprite, &position.x);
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
        item->flags |= FCLCMBEFF_ITEM_VISIBLE;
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
        panel->flags &= ~FCLCMBEFF_ITEM_VISIBLE;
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
        H_Snd_PlayFile(3, "SOUND2/EVENT/EVE_177.ADX");
        K_Scene_SetFieldResVisible(1, 1);
        SceneDraw_SetResVisible(0xc00, 1);
        SceneDraw_SetResVisible(0xc01, 1);
        SceneDraw_SetResVisible(0xc02, 1);
        printf(DAT_007bb790, DAT_007bb780, 0x22);
        printf(DAT_007bb760);
        H_Dbprt_FmtLog(DAT_007bb740);
    }
    if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0) && work->pool->frame < 0x15e) {
        func_00109f60(3, 0);
        work->pool->frame = 0x563;
    }
    pool = work->pool;
    if (pool->frame == 0x582) {
        for (node = pool->cmds->list.cursor; node != NULL; node = node->next) {
            cmdNode = node->data;
            if (cmdNode->cmd->handler == FCLCMBEFF_CMD_MOVE || cmdNode->cmd->handler == FCLCMBEFF_CMD_ROTATE) {
                cmdNode->frame += 1000;
            }
        }
        return 1;
    }
    if (pool->frame == 400 || (pool->flags & FCLCMBEFF_POOL_FINISHED) != 0) {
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

    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SQUARE) != 0 ||
        (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_SQUARE) != 0) {
        node->freeCamera ^= 1;
    }
    if (node->freeCamera == 0) {
        return (work->pool->flags & FCLCMBEFF_POOL_FINISHED) != 0;
    }
    work->pool->frame--;
    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_R1) != 0 ||
        (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_R1) != 0) {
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
    if ((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_L1) != 0 ||
        (gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_L1) != 0) {
        move.y -= 10.0f;
        moved = 1;
    } else if ((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_R1) != 0 ||
               (gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_R1) != 0) {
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
    work->pool->flags &= ~FCLCMBEFF_POOL_FINISHED;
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
                FUN_00419b00, FUN_00419b20, FUN_00419b40, FUN_00419b80, FUN_00419c10,
                FUN_00419f20, /* FCLCMBEFF_CMD_TILT_PANEL_RING */
                FUN_0041a2c0,
                FUN_0041a310, FUN_0041a3f0, func_0041a730, FUN_0041a900, FUN_0041add0, FUN_0041abc0, FUN_0041ae20,
                FUN_0041aff0
            };
            s16 key;

            key = cmd->key.id;
            if (cmd->key.kind >= FCLCMBEFF_ITEM_SCENE) {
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
            if ((pool->flags & FCLCMBEFF_POOL_ABORT) != 0) {
                pool->flags &= ~FCLCMBEFF_POOL_ABORT;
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
    if ((pool->flags & FCLCMBEFF_POOL_FINISHED) != 0) {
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
        if ((item->flags & FCLCMBEFF_PASS_MAIN) != 0 && (item->flags & FCLCMBEFF_ITEM_VISIBLE) != 0) {
            switch (item->key.kind) {
            case FCLCMBEFF_ITEM_EFFECT:
                FUN_0034fdb0(item->object, 5);
                if (item->endFrame != 0) {
                    if (mdlEffectGetFrameCount(item->object) < item->endFrame) {
                        continue;
                    }
                    item->flags &= ~FCLCMBEFF_ITEM_VISIBLE;
                }
                break;
            case FCLCMBEFF_ITEM_MESH:
                FUN_0041bf80(item->object);
                break;
            case FCLCMBEFF_ITEM_PANEL:
                func_0020ac90(item->object);
                pscModelDraw(item->object);
                break;
            case FCLCMBEFF_ITEM_MODEL:
                mdlDraw(item->object);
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
        if ((item->flags & FCLCMBEFF_PASS_3D) != 0 && (item->flags & FCLCMBEFF_ITEM_VISIBLE) != 0) {
            switch (item->key.kind) {
            case FCLCMBEFF_ITEM_EFFECT:
                FUN_0034fdb0(item->object, 2);
                if (item->endFrame != 0) {
                    if (!(mdlEffectGetFrameCount(item->object) < item->endFrame)) {
                        item->flags &= ~FCLCMBEFF_ITEM_VISIBLE;
                    }
                }
                break;
            case FCLCMBEFF_ITEM_MODEL:
                mdlDraw(item->object);
                break;
            case FCLCMBEFF_ITEM_MESH:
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
        if ((item->flags & FCLCMBEFF_PASS_2D_LOW) != 0 && (item->flags & FCLCMBEFF_ITEM_VISIBLE) != 0) {
            switch (item->key.kind) {
            case FCLCMBEFF_ITEM_MESH:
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
    kwlnSetFlags(KWLN_FLAG_3DDRAW | KWLN_FLAG_ERR, 0);
    kwlnSetFlags(KWLN_FLAG_3DDRAW, 1);
    for (node = work->pool->self->list.cursor; node != NULL; node = node->next) {
        item = node->data;
        if ((item->flags & FCLCMBEFF_PASS_SP) != 0 && (item->flags & FCLCMBEFF_ITEM_VISIBLE) != 0) {
            switch (item->key.kind) {
            case FCLCMBEFF_ITEM_MODEL:
                mdlDraw(item->object);
                break;
            case FCLCMBEFF_ITEM_PANEL:
                func_0020ac90(item->object);
                pscModelDraw(item->object);
                break;
            case FCLCMBEFF_ITEM_MESH:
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
