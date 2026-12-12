#include "rw/rwcore.h"
#include "mc.h"
#include "Event/Fcl/fclCombineIds.h"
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
#include "hsndIds.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/resrcManager.h"
extern f32 sinf(f32 value);
extern f32 cosf(f32 value);
extern u32 psModelStartAnim(KwlnTask* task, u32 animId, u32 blendFrames, u32 flags);
extern u8 psModelIsAnimEnded(KwlnTask* task);
u32 fclCmbEffCmdSetItemFlags(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdSetRotation(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdRotate(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdTiltPanelRing(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdRevealPanels(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdGatherPanels(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdDebugFreeCamera(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdHidePanels(FclCmbEffWork *work, FclCmbEffCmdNode *node);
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
NmlistNode *fclCmbEffAddLoadRequest(FclCmbEffWork *work, s16 id, const char *path);
u32 fclCmbEffInitLoad(FclCmbEffWork *work);
u32 fclCmbEffUpdateLoad(FclCmbEffWork *work);
FclCmbEffPool *fclCmbEffPoolCreate(void);
void fclCmbEffPoolDestroy(FclCmbEffPool *pool);
FclCmbEffItem *fclCmbEffPoolAddItem(FclCmbEffPool *pool, s16 id);
s32 fclCmbEffItemCreateCallback(NmlistManager *manager, NmlistNode *node);
s32 fclCmbEffItemDestroyCallback(NmlistManager *manager, NmlistNode *node);
u32 fclCmbEffCmdStartItem(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdSetFov(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdMove(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdPlayAnimation(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdSetModelIcon(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdPlaceResultModel(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdPlaySound(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdFade(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdAbort(FclCmbEffWork *work);
u32 fclCmbEffCmdFinish(FclCmbEffWork *work);
u32 fclCmbEffCmdFinishWhenIdle(FclCmbEffWork *work);
u32 fclCmbEffCmdLoadSceneCamera(FclCmbEffWork *work);
u32 fclCmbEffCmdFadePsModel(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdPlayAnimBySpread(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdTiltPanels(FclCmbEffWork *work, FclCmbEffCmdNode *node);
u32 fclCmbEffCmdMusicAndSkip(FclCmbEffWork *work);
u32 fclCmbEffHasQueuedScript(FclCmbEffWork *work);
void fclCmbEffStartNextScript(FclCmbEffWork *work);
u32 fclCmbEffRunScript(FclCmbEffWork *work,const FclCmbEffScript *script);
u32 fclCmbEffDrawItems(FclCmbEffWork *work);
u32 fclCmbEffDrawItems3D(FclCmbEffWork *work);
u32 fclCmbEffDrawItems2DLow(FclCmbEffWork *work);
u32 fclCmbEffDrawItemsSP(FclCmbEffWork *work);
FclCmbEffMesh *fclCmbEffMeshCreate(const RwV3d *positions, const RwV2d *texCoords, const u8 *colors, s32 count, RwTexture *texture);
RwTexture *fclCmbEffMeshDestroy(FclCmbEffMesh *mesh);
void fclCmbEffMeshTranslate(FclCmbEffMesh *mesh, const RwV3d *translation, RwOpCombineType combineOp);
void fclCmbEffMeshTransform(FclCmbEffMesh *mesh, const RwMatrix *transform, RwOpCombineType combineOp);
void fclCmbEffMeshSetColor(FclCmbEffMesh *mesh, u32 rgba);
void fclCmbEffMeshDraw(FclCmbEffMesh *mesh);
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
RwRGBA sFclCmbEffPanelColor; // 007cda6c: retail word 0xffffffff, opaque white
extern FclCmbEffScript sFclCmbEffScripts[];
extern void sdkSndStartStream(int bank, int cueSlot, int setNumber, int sequenceNumber);

// FUN_00417160
KwlnTask *fclCmbEffCreate(const FclCombineSummary *init)
{
    KwlnTask *task;
    FclCmbEffWork *work;

    work = RwMalloc(sizeof(FclCmbEffWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        K_Assert("fclCombineEffect.c", 0x215);
    }
    memset(work, 0, sizeof(FclCmbEffWork));
    memcpy(&work->init, init, sizeof(FclCombineSummary));
    work->pool = fclCmbEffPoolCreate();
    work->cameraFrame = (RwFrame *)kwlnGetMainCamera()->object.object.parent;
    work->queue = nmListAllocContext(0, NULL, NULL, NULL);
    task = kwlnTaskCreate(NULL, "fclCmbEffCalc", KWLN_PRIO_GAME_ROOT_BASE, Y_Misc_UpdateFclCmbEffCalcTask, Y_Misc_DestroyFclCmbEffCalcTask, work);
    work->drawTask = kwlnTaskCreate(task, "fclCmbEffDraw", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_10, Y_Misc_UpdateFclCmbEffDrawTask, NULL, work);
    work->draw3DTask = kwlnTaskCreate(task, "fclCmbEffDraw3D", KWLN_PRIO_3D_DRAW_BEGIN_PLUS_11, Y_Misc_UpdateFclCmbEffDraw3DTask, NULL, work);
    work->draw2DLowTask = kwlnTaskCreate(task, "fclCmbEffDraw2DLow", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, Y_Misc_UpdateFclCmbEffDraw2DLowTask, NULL, work);
    work->drawSPTask = kwlnTaskCreate(task, "fclCmbEffDrawSP", KWLN_PRIO_FCL_COMBINE_DRAW_SP, Y_Misc_UpdateFclCmbEffDrawSpTask, NULL, work);
    work->sceneHandle = psModelCreateTask(task, 0);
    work->flags |= FCLCMBEFF_WORK_LOADING;
    return task;
}

// FUN_00417330
u32 fclCmbEffQueueScript(KwlnTask *task, u32 scriptId)
{
    FclCmbEffWork *work;
    NmlistNode *node;

    work = kwlnTaskGetWorkData(task);
    node = nmListAppendNewNode(work->queue, work->queue->list.count + 1, 4);
    *(u32 *)node->data = scriptId;
    return 1;
}

// FUN_00417380
u32 fclCmbEffIsBusy(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & FCLCMBEFF_WORK_RUNNING) != 0 || (work->flags & FCLCMBEFF_WORK_LOADING) != 0 || fclCmbEffHasQueuedScript(work) != 0) {
        return 1;
    }
    return 0;
}

// FUN_004173E0
u32 fclCmbEffGetModelTask(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    return work->sceneHandle;
}

/* Calc task of the fusion effect player ('fclCmbEffCalc'): load, wait for a queued script, play it.
 * States: 0 queue the load requests (fclCmbEffInitLoad), 1 step the loader until done, 2 wait for a queued script, 3
 * start it (fclCmbEffStartNextScript, sets the playing bits), 4 run it each frame until it finishes
 * (fclCmbEffRunScript) and go back to 2. */
// FUN_00417410
void *Y_Misc_UpdateFclCmbEffCalcTask(KwlnTask *task)
{
    FclCmbEffWork *work;

    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->state = 1;
        fclCmbEffInitLoad(work);
    case 1:
        if (fclCmbEffUpdateLoad(work) == 0) {
            break;
        }
        work->state = 2;
        work->flags &= ~FCLCMBEFF_WORK_LOADING;
    case FCLCMBEFF_STATE_WAIT_SCRIPT:
        if (fclCmbEffHasQueuedScript(work) == 0) {
            break;
        }
        work->state = 3;
    case FCLCMBEFF_STATE_START_SCRIPT:
        fclCmbEffStartNextScript(work);
        work->state = 4;
        work->flags |= FCLCMBEFF_WORK_RUNNING;
        work->flags |= FCLCMBEFF_WORK_PLAYING;
    case FCLCMBEFF_STATE_RUN_SCRIPT:
        if (fclCmbEffRunScript(work, work->script) != 0) {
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
    fclCmbEffDrawItems(work);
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
    fclCmbEffDrawItems3D(work);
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
    fclCmbEffDrawItems2DLow(work);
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
    fclCmbEffDrawItemsSP(work);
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
    fclCmbEffPoolDestroy(work->pool);
    nmListDestroyContext(work->queue);
    RwFree(work);
}

/* Adds one file / resource load request (item id, path) to the effect player's loader.
 * Appends a load request (item id key, optional path copied inline) to the loader's request list, asserting the loader
 * exists (line 0x2cd) */
// FUN_004176F0
NmlistNode *fclCmbEffAddLoadRequest(FclCmbEffWork *work, s16 id, const char *path)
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
u32 fclCmbEffInitLoad(FclCmbEffWork *work)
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
        fclCmbEffAddLoadRequest(work, file->id, file->path);
    }
    fclCmbEffPoolAddItem(work->pool, FCLCMBEFF_ITEM_SCENE);
    return 0;
}

extern void func_00209f00(void *panel);
extern void pscModelSetPersonaSpriteId(void *panel, s32 id);
extern void func_0020cc80(void *panel, const RwRGBA *color);
extern void pscModelSetAxisScale(void *panel, const RwV3d *scale);
extern void pscModelSetCameraFrame(void *panel, RwFrame *frame);
extern u32 gcResHasPendingRequests(void);
extern void gcResRequestPersonaCardTexture(u16 id);
extern void psModelSetPersona(u32 object, u32 value);
extern u32 psModelIsReady(u32 task);
/* measured: fclCmbEffUpdateLoad nd ~2 -> 0 with opt_loop_invariants on (the index-first addu of the panel id loops flips to base-first). */
#pragma push
#pragma opt_loop_invariants on
/* Advances the fusion effect player's loader by one step: loads the next requested file / resource and builds its item.
 * Phase machine over the request at the head of the list: by request kind caches the file (H_Cdvd_CacheFindFile for
 * effects, meshes and models), builds the mesh / model / panel items, initialises the persona card resource (gcResInit
 * + 'card/gc_basic.bin'), requests the ingredient card textures (gcResRequestPersonaCardTexture), waits for the file /
 * texture requests to finish and removes the finished request from the list. */
// FUN_004178C0
u32 fclCmbEffUpdateLoad(FclCmbEffWork *work)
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
            gcResInit(fclCmbEffPoolAddItem(work->pool, request->key.id)->object);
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
            item = fclCmbEffPoolAddItem(work->pool, request->key.id);
            item->object = mdlEffectCreateFromResource(load->fileData);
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
                    item = fclCmbEffPoolAddItem(work->pool, request->key.id);
                    item->object = fclCmbEffMeshCreate(positions, texCoords, colors, 4, texture);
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
                item = fclCmbEffPoolAddItem(work->pool, request->key.id);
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
            if (request->key.sub == 3 && psModelIsReady(work->sceneHandle) != 0) {
                finished = 1;
            }
            break;
        case FCLCMBEFF_ITEM_CARD_RESOURCE:
            gcResUpdate();
            if (finished != 0 || H_Cdvd_IsFileLoaded(load->file) != 0) {
                if (load->file != NULL) {
                    load->fileData = load->file->fileMemory;
                }
                gcResLoadResourcePack(load->fileData);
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
                item = fclCmbEffPoolAddItem(work->pool, FCLCMBEFF_ITEM_PANEL_SET);
                ((FclCmbEffPanelSet *)item->object)->count = work->init.spread + 2;
                for (i = 0; i < work->init.spread + 2; i++) {
                    RwV3d scale = { 13.0f, 13.0f, 13.0f };
                    RwRGBA color = sFclCmbEffPanelColor;
                    FclCmbEffItem *panel;

                    panel = fclCmbEffPoolAddItem(work->pool, (s16)(((i & 0xff) << 8) | FCLCMBEFF_ITEM_PANEL));
                    panel->flags |= FCLCMBEFF_PASS_SP;
                    ((FclCmbEffPanelSet *)item->object)->panel[i] = panel;
                    func_00209f00(panel->object);
                    pscModelSetPersonaSpriteId(panel->object, work->init.ingredientIds[i]);
                    func_0020cc80(panel->object, &color);
                    pscModelSetAxisScale(panel->object, &scale);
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
FclCmbEffPool *fclCmbEffPoolCreate(void)
{
    NmlistManager *manager;
    FclCmbEffPool *pool;

    manager = nmListAllocContext(sizeof(FclCmbEffPool), fclCmbEffItemCreateCallback, fclCmbEffItemDestroyCallback, NULL);
    pool = manager->data;
    pool->self = manager;
    pool->cmds = nmListAllocContext(0, NULL, NULL, NULL);
    return pool;
}

// FUN_004180A0
void fclCmbEffPoolDestroy(FclCmbEffPool *pool)
{
    nmListDestroyContext(pool->self);
    nmListDestroyContext(pool->cmds);
}

// FUN_004180E0
FclCmbEffItem *fclCmbEffPoolAddItem(FclCmbEffPool *pool, s16 id)
{
    NmlistNode *node;
    FclCmbEffItem *item;

    node = nmListAppendNewNode(pool->self, id, sizeof(FclCmbEffItem));
    item = node->data;
    item->key.id = id;
    return item;
}

/* Pool callback that allocates the payload of a new effect item by its kind.
 * Node-create callback of the pool manager: allocates and clears the item payload by node kind (4: 0x20 bytes, the
 * panel set; 5: 0x2730; 6: 0xfa8); installed by fclCmbEffPoolCreate (nmListAllocContext) */
// FUN_00418130
s32 fclCmbEffItemCreateCallback(NmlistManager *manager, NmlistNode *node)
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

/* Pool callback that releases the payload of an effect item by its kind.
 * Node-free callback: releases the payload by kind (1 effect via mdlEffectDestroy, 2 mesh texture + mesh, 3 model, 4 free,
 * 5 persona card resource, 6 panel data); installed by fclCmbEffPoolCreate */
// FUN_00418230
s32 fclCmbEffItemDestroyCallback(NmlistManager *manager, NmlistNode *node)
{
    FclCmbEffItem *item;
    void *texture;

    item = node->data;
    switch (node->kind) {
    case FCLCMBEFF_ITEM_EFFECT:
        mdlEffectDestroy(item->object);
        break;
    case FCLCMBEFF_ITEM_MESH:
        texture = fclCmbEffMeshDestroy(item->object);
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
        gcResShutdown();
        RwFree(item->object);
        break;
    case FCLCMBEFF_ITEM_PANEL:
        sflDataNoOp(item->object);
        RwFree(item->object);
        break;
    case 7:
    case 8:
        break;
    }
    return 0;
}

// FUN_00418340
u32 fclCmbEffCmdSetItemFlags(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item;
    FclCmbEffCmd *cmd;

    item = node->item;
    cmd = node->cmd;
    item->flags |= (s16)cmd->arg0;
    item->flags &= (s16)~cmd->arg1;
    return 1;
}

/* Script command 2: shows / starts an item over a duration (effect start, mesh fade-in, psModel visibility).
 * Per item kind starts the effect (kind 1), ramps the mesh colour alpha over the duration (kind 2 with arg0 & 0x200)
 * or sets the psModel visible flag (kind 0x40 sub 3), applies the same flag set/clear as command 1 and runs for
 * `duration` frames */
// Provisional name: the verb Start covers three per-kind jobs (effect start, mesh colour fade-in, psModel visibility) plus the shared flag set / clear
// FUN_00418390
u32 fclCmbEffCmdStartItem(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffItem *item;
    FclCmbEffCmd *cmd;
    s32 alpha;
    s32 frame;

    item = node->item;
    cmd = node->cmd;
    switch (cmd->key.kind) {
    case FCLCMBEFF_ITEM_EFFECT:
        mdlEffectStart(item->object);
        break;
    case FCLCMBEFF_ITEM_MESH:
        if ((cmd->arg0 & 0x200) != 0) {
            alpha = node->frame * 255 / cmd->duration;
            fclCmbEffMeshSetColor(item->object, alpha | 0xffffff00);
        }
        break;
    case FCLCMBEFF_ITEM_SCENE:
        if (cmd->key.sub == FCLCMBEFF_SCENE_PERSONA_MODEL) {
            if ((cmd->arg0 & 1) != 0) {
                psModelAddFlags(work->sceneHandle, 1);
            } else if ((cmd->arg1 & 1) != 0) {
                psModelClearFlags(work->sceneHandle, 1);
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

/* Script command 3: places an item at a position (world, or screen position projected into the scene).
 * Position = (arg0, arg1, arg2) / 0xffff (screen-to-world through the camera when flags & 4) applied per item kind
 * (effect child position, mesh translate, model, panel sprite position, camera frame) */
// FUN_00418510
u32 fclCmbEffCmdSetPosition(FclCmbEffWork* work, FclCmbEffCmdNode* node)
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
    if (command->flags & FCLCMBEFF_TRANSFORM_SCREEN_POSITION) {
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
        fclCmbEffMeshTranslate(item->object, &position, modes.mode[command->flags & FCLCMBEFF_TRANSFORM_COMBINE_MASK]);
        break;
    case FCLCMBEFF_ITEM_MODEL:
        mdlTranslate(item->object, &position, modes.mode[command->flags & FCLCMBEFF_TRANSFORM_COMBINE_MASK]);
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
            RwFrameTranslate(frame, &position, modes.mode[command->flags & FCLCMBEFF_TRANSFORM_COMBINE_MASK]);
            break;
        case FCLCMBEFF_SCENE_NPC_MODEL:
            break;
        }
        break;
    }
    time = ++node->frame;
    return time >= command->duration;
}

// FUN_00418880
u32 fclCmbEffCmdSetRotation(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
        fclCmbEffMeshTransform(item->object, &matrix, modes[cmd->flags & FCLCMBEFF_TRANSFORM_COMBINE_MASK]);
        break;
    case FCLCMBEFF_ITEM_MODEL:
        mdlTransform(item->object, &matrix, modes[cmd->flags & FCLCMBEFF_TRANSFORM_COMBINE_MASK]);
        break;
    case FCLCMBEFF_ITEM_PANEL:
        /* retail reloads the panel's object around the call: no cached sprite pointer */
        RtQuatConvertToMatrix(&((FclCmbEffSprite *)item->object)->rotation, &quatMatrix);
        RwMatrixTransform(&quatMatrix, &matrix, modes[cmd->flags & FCLCMBEFF_TRANSFORM_COMBINE_MASK]);
        RtQuatConvertFromMatrix(&((FclCmbEffSprite *)item->object)->rotation, &quatMatrix);
        break;
    case FCLCMBEFF_ITEM_SCENE:
        switch (cmd->key.sub) {
        case 1:
            RwFrameTransform(frame, &matrix, modes[cmd->flags & FCLCMBEFF_TRANSFORM_COMBINE_MASK]);
            break;
        case FCLCMBEFF_SCENE_NPC_MODEL:
            break;
        }
        break;
    }
    return 1;
}

// FUN_00418C10
u32 fclCmbEffCmdSetFov(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    K_View_SetFov(kwlnGetMainCamera(), (f32)(node->cmd->arg0 / 0xffff));
    return 1;
}

/* Script command 6: moves an item (panel or camera) by an offset over a duration with an ease.
 * Eases the item's position from its start value (captured at frame 0) by (arg0, arg1, arg2) / 0xffff over `duration`
 * with a sine curve (panel sprite or camera frame) */
// FUN_00418C70
u32 fclCmbEffCmdMove(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
            case FCLCMBEFF_SCENE_NPC_MODEL:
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
        case FCLCMBEFF_SCENE_NPC_MODEL:
            break;
        }
        break;
    }
    return cmd->duration <= ++node->frame;
}

// FUN_00419050
u32 fclCmbEffCmdRotate(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
            case FCLCMBEFF_SCENE_NPC_MODEL:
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
    RwMatrixTransform(&start, &matrix, modes[cmd->flags & FCLCMBEFF_TRANSFORM_COMBINE_MASK]);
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
        case FCLCMBEFF_SCENE_NPC_MODEL:
            break;
        }
        break;
    }
    node->frame++;
    return node->frame >= cmd->duration;
}

/* Script command 8: starts an animation on a model item, a scene model or the fusion persona model.
 * MdlAnimSet on the item's model (kind 3), on a scene NPC model by id (kind 0x40 sub 2) or the psModel task's
 * animation (sub 3: psModelStartAnim) */
// FUN_004195F0
u32 fclCmbEffCmdPlayAnimation(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
        case FCLCMBEFF_SCENE_NPC_MODEL:
            res = (ResrcModelChar *)MT_Scene_GetRes(RESRC_MAKE_TYPEID(cmd->arg0, RESRC_TYPE_MODELNPC));
            if (res != NULL) {
                mdlAnimSet(res->mdl, 0, (s16)(cmd->arg0 >> 16), cmd->arg1 & 0xffff, cmd->arg1 >> 16 & 0xffff);
            }
            break;
        case FCLCMBEFF_SCENE_PERSONA_MODEL: {
            s16 phase = cmd->arg0 >> 16;
            u16 duration = (u16)cmd->arg1;
            u16 flags = (u16)(cmd->arg1 >> 16);
            psModelStartAnim((KwlnTask*)work->sceneHandle, phase, duration, flags);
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

// Provisional name: never ran: only the accident script (script 2) queues handler 9, and no route had an accident fusion | runev1 run, still open: what it does when reached
// FUN_00419730
u32 fclCmbEffCmdSetModelIcon(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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

/* Script command 10: places and scales the fusion result persona model in front of the camera.
 * Places the fused persona's model in front of the camera at (0,0,500) plus its datPsModel offsets, rotated 180
 * degrees and scaled by its datPsModel scale */
// Provisional name: no retail script uses handler 10 (own decode of the six scripts), so the role is read from the code only | runev1 run, still open: what it does when reached
// FUN_00419790
u32 fclCmbEffCmdPlaceResultModel(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
    RwMatrixTranslate(&matrix, &position, rwCOMBINEPOSTCONCAT);
    RwMatrixMultiply(&matrix, &matrix, cameraMatrix);
    mdlTransform(item->object, &matrix, 0);
    mdlScale(item->object, &scale, 1);
    return 1;
}

// measured: fclCmbEffCmdPlayResultAnim nd 11 -> 0 with loop invariants enabled.
#pragma push
#pragma opt_loop_invariants on
// FUN_004198F0
u32 fclCmbEffCmdPlayResultAnim(FclCmbEffWork* work, FclCmbEffCmdNode* node)
{
    u32 fusionId = work->init.resultPersonaId;

    if (node->frame == 0) {
        f32 start = datPsModelGetStartAnimation(0, fusionId);
        psModelStartAnim((KwlnTask*)work->sceneHandle, (s16)(s32)start, 0, 0);
    }

    if (psModelIsAnimEnded((KwlnTask*)work->sceneHandle)) {
        u16 skipReset[] = {1, 11, 21, 45, 52, 57, 97, 107, 113, 141, 143, 163, 169};
        u32 i;
        for (i = 0; i < 13; i++) {
            if ((u16)fusionId == skipReset[i]) {
                return 1;
            }
        }
        psModelStartAnim((KwlnTask*)work->sceneHandle, 0, 30, 1);
        return 1;
    }
    node->frame++;
    return 0;
}
#pragma pop

// FUN_00419A30
u32 fclCmbEffCmdPlaySound(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    FclCmbEffCmd *cmd;

    cmd = node->cmd;
    sdkSndStartStream(HSND_BANK_BATTLE_SE, cmd->arg0Lo, cmd->arg1Lo, cmd->arg2Lo);
    return 1;
}

// FUN_00419A70
u32 fclCmbEffCmdFade(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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

// Provisional name: pool flag bit 2 is called abort from this setter only; no retail script uses handler 14 (own decode of the six scripts: handlers 1-9, 11-13, 15-27 only), so it is a dead handler | runev1 run, still open: what it does when reached
// FUN_00419B00
u32 fclCmbEffCmdAbort(FclCmbEffWork *work)
{
    work->pool->flags |= FCLCMBEFF_POOL_ABORT;
    return 1;
}

// FUN_00419B20
u32 fclCmbEffCmdFinish(FclCmbEffWork *work)
{
    work->pool->flags |= FCLCMBEFF_POOL_FINISHED;
    return 1;
}

// FUN_00419B40
u32 fclCmbEffCmdFinishWhenIdle(FclCmbEffWork *work)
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
u32 fclCmbEffCmdLoadSceneCamera(FclCmbEffWork *work)
{
    FclCmbEffCameraRes *res;

    if (work->cameraFrame == NULL) {
        return 1;
    }
    res = (FclCmbEffCameraRes *)MT_Scene_GetResListHead(RESRC_TYPE_20);
    if (res != NULL) {
        RwFrameTransform(work->cameraFrame, res->matrix, 0);
        K_View_SetFov(kwlnGetMainCamera(), res->fov);
    }
    return 1;
}

/* Script command 18: fades the fusion persona model's colour or lighting to an RGBA value.
 * For the psModel (kind 0x40 sub 3) fades its colour (mode 0), ambient light (1) or directional light (2, over arg2
 * frames) to the RGBA in arg0 */
// FUN_00419C10
u32 fclCmbEffCmdFadePsModel(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
        case FCLCMBEFF_SCENE_PERSONA_MODEL:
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
/* measured: fclCmbEffCmdTiltPanelRing nd 642 -> 0 with loop invariants on (centre y/z stay in $f20/$f21 across the calls); RtQuat rotate takes (quat, axis, angle, op), retail loads the pooled angle after the pointers */
// Provisional name: run (fz-fuse2 / fz-fuse3, no Cross press so script 0 plays): 60 logged calls from flip 1971 = script frame 200 on, one per flip with (work, node ...); what it does on screen was not pictured (the 35 -> 55 degree tilt reading is only the body)
// FUN_00419F20
u32 fclCmbEffCmdTiltPanelRing(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
            effect = nmListFindNodeById(work->pool->self, &work->pool->self->list, FCLCMBEFF_ITEM_PANEL_SET);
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
            effect = nmListFindNodeById(work->pool->self, &work->pool->self->list, FCLCMBEFF_ITEM_MESH);
            if (effect != NULL) {
                item = effect->data;
                position.x = 0.0f;
                position.y = 23.0f;
                position.z = 550;
                RwMatrixRotate(&matrix, &spinAxis, sCombinePanelRingTilt, rwCOMBINEREPLACE);
                fclCmbEffMeshTransform(item->object, &matrix, rwCOMBINEREPLACE);
                fclCmbEffMeshTranslate(item->object, &position, rwCOMBINEPOSTCONCAT);
            }
        }
        break;
    }
    node->frame = work->pool->frame - cmd->startFrame;
    return node->frame >= cmd->duration;
}
#pragma pop

// Provisional name: run (fz-fuse2 / fz-fuse3): one call at flip 1881 = script frame 110 (flip - 1771) with (work, node); the route plays script 0 without Cross; the model animation started by spread was not pictured
// FUN_0041A2C0
u32 fclCmbEffCmdPlayAnimBySpread(FclCmbEffWork *work, FclCmbEffCmdNode *node)
{
    mdlAnimSet(node->item->object, 0, work->init.spread, node->cmd->arg1, node->cmd->arg1 >> 16);
    return 1;
}

// FUN_0041A310
u32 fclCmbEffCmdTiltPanels(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
/* measured: fclCmbEffCmdRevealPanels nd 578 -> 0 with loop invariants on (the two centre offsets stay in $f20/$f21 across the calls) */
// Provisional name: run (fz-fuse2 / fz-fuse3): 7 calls in flips 1891-1897 (frame 120, parameter 0x1c, then one per flip); the one-by-one reveal was not pictured
// FUN_0041A3F0
u32 fclCmbEffCmdRevealPanels(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, 1);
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

/* Script command 23: spins the ingredient panels out one after another.
 * Each panel starts at frame 2*i with a sound (1,i,6,3), turns -30 degrees per frame for six frames then hides; ends
 * after 6 + 2*count frames */
// Provisional name: run (fz-fuse2 / fz-fuse3): 11 calls in flips 1921-1931 (frame 150, parameter 0x50, then one per flip); the spin-out was not pictured
// FUN_0041A730
u32 fclCmbEffCmdSpinOutPanels(FclCmbEffWork* work, FclCmbEffCmdNode* node)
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
            sdkSndStartStream(HSND_BANK_BATTLE_SE, (s16)i, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_MOVE_MEDIUM);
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
/* measured: fclCmbEffCmdGatherPanels nd 481 -> 0 with loop invariants on (centre y/z stay in $f20/$f21, the swing in $f23/$f22) */
// Provisional name: run (fz-fuse2 / fz-fuse3): 6 calls in flips 2153-2158 (frame 382, parameter 0x1c, then one per flip); the gathering toward the centre was not pictured
// FUN_0041A900
u32 fclCmbEffCmdGatherPanels(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
/* measured: fclCmbEffCmdPlaySpreadEffect 12 edit instructions (nd 8) -> 0 with opt_rebuildconditionals off.  With it on b210 turns the
   if/else that sets `item` into a conditional value whose join temporary is numbered after `cmd`'s initialiser, so the
   effect item takes $s0 and the node command $s1; retail has them the other way round (0x0041abe0, 0x0041ac54).
   Declaration order, scopes, the other opt_ knobs and ternary / preset / switch forms all leave 6 to 12. */
#pragma opt_rebuildconditionals off
/* Script command 26: plays the fusion-spread specific effect (GL02..GL06) at the screen centre.
 * Looks up the effect item 0x801 / 0x901 / 0xa01 / 0xb01 / 0xc01 (the GL02..GL06 files) by the fusion spread,
 * positions it at screen (320,214) depth 200 and starts it for `duration` frames */
// Provisional name: what script / spread starts handler 26; the Triangle / Pentagon spreads and the accident script were not run
// FUN_0041ABC0
u32 fclCmbEffCmdPlaySpreadEffect(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
        mdlEffectStart(item->object);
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
u32 fclCmbEffCmdHidePanels(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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

extern const char gFclFieldVisibleFormat[];
extern char gFclFieldVisibleLog[];

extern const char gFclFieldVisibleText[];

extern char gFclFieldVisibleFile[];

#pragma opt_loop_invariants on
/* Script command 27: runs the fusion music (EVE_177) and handles the skip button.
 * At frame 0 plays SOUND2/EVENT/EVE_177.ADX on channel 3 and shows the field resources; Cross skips (stops the channel
 * and jumps the frame to 0x563); at frame 0x582 pushes the running move / rotate commands (handlers 6 and 7) forward
 * by 1000 frames; stops the sound at frame 400 or when the finished bit is set */
// FUN_0041AE20
u32 fclCmbEffCmdMusicAndSkip(FclCmbEffWork *work)
{
    FclCmbEffPool *pool;
    FclCmbEffCmdNode *cmdNode;
    NmlistNode *node;

    if (work->pool->frame == 0) {
        H_Snd_PlayFile(HSND_CHANNEL_EVENT_ADX, "SOUND2/EVENT/EVE_177.ADX");
        K_Scene_SetFieldResVisible(1, 1);
        SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELNPC), 1);
        SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(1, RESRC_TYPE_MODELNPC), 1);
        SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(2, RESRC_TYPE_MODELNPC), 1);
        printf(gFclFieldVisibleFormat, gFclFieldVisibleFile, 0x22);
        printf(gFclFieldVisibleText);
        H_Dbprt_FmtLog(gFclFieldVisibleLog);
    }
    if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0) && work->pool->frame < 0x15e) {
        H_Snd_StopChannelNow(HSND_CHANNEL_EVENT_ADX, 0);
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
        H_Snd_StopChannelNow(HSND_CHANNEL_EVENT_ADX, 0);
        return 1;
    }
    return 0;
}
#pragma opt_loop_invariants off
#pragma pop

/* Script command 28 (debug): free camera for the fusion effect, driven by the pad.
 * Square toggles a free camera, then both sticks turn and move the camera frame, R1 jumps the frame counter to 0x1f3;
 * no retail script uses command 28 */
// FUN_0041AFF0
u32 fclCmbEffCmdDebugFreeCamera(FclCmbEffWork *work, FclCmbEffCmdNode *node)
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
u32 fclCmbEffHasQueuedScript(FclCmbEffWork *work)
{
    return work->queue->list.head != NULL;
}

// FUN_0041B550
void fclCmbEffStartNextScript(FclCmbEffWork *work)
{
    NmlistNode *node;

    node = work->queue->list.head;
    work->script = &sFclCmbEffScripts[*(u32 *)node->data];
    work->pool->frame = 0;
    work->pool->flags &= ~FCLCMBEFF_POOL_FINISHED;
    nmListRemoveAndFreeNode(work->queue, &work->queue->list, node);
}

/* One frame of the effect script: starts the commands that are due and steps the running ones.
 * For every command of the script whose startFrame equals the pool frame creates a running command node with its
 * updater from the 29-entry table (index = cmd->handler), then steps the running nodes and frees the finished ones */
// FUN_0041B5C0
u32 fclCmbEffRunScript(FclCmbEffWork *work, const FclCmbEffScript *script)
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
                NULL, fclCmbEffCmdSetItemFlags, fclCmbEffCmdStartItem, fclCmbEffCmdSetPosition, fclCmbEffCmdSetRotation, fclCmbEffCmdSetFov, fclCmbEffCmdMove,
                fclCmbEffCmdRotate, fclCmbEffCmdPlayAnimation, fclCmbEffCmdSetModelIcon, fclCmbEffCmdPlaceResultModel, fclCmbEffCmdPlayResultAnim, fclCmbEffCmdPlaySound, fclCmbEffCmdFade,
                fclCmbEffCmdAbort, fclCmbEffCmdFinish, fclCmbEffCmdFinishWhenIdle, fclCmbEffCmdLoadSceneCamera, fclCmbEffCmdFadePsModel,
                fclCmbEffCmdTiltPanelRing, /* FCLCMBEFF_CMD_TILT_PANEL_RING */
                fclCmbEffCmdPlayAnimBySpread,
                fclCmbEffCmdTiltPanels, fclCmbEffCmdRevealPanels, fclCmbEffCmdSpinOutPanels, fclCmbEffCmdGatherPanels, fclCmbEffCmdHidePanels, fclCmbEffCmdPlaySpreadEffect, fclCmbEffCmdMusicAndSkip,
                fclCmbEffCmdDebugFreeCamera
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

/* Draw callback of the main pass of the effect player (items with draw bit 2).
 * Draws every visible item whose pass bit 2 is set (effect layer 5 with its end frame, mesh, panel via pscModelDraw,
 * model via mdlDraw); sole CALLER Y_Misc_UpdateFclCmbEffDrawTask ('fclCmbEffDraw') */
// FUN_0041B810
u32 fclCmbEffDrawItems(FclCmbEffWork *work)
{
    NmlistNode *node;
    FclCmbEffItem *item;

    for (node = work->pool->self->list.cursor; node != NULL; node = node->next) {
        item = node->data;
        if ((item->flags & FCLCMBEFF_PASS_MAIN) != 0 && (item->flags & FCLCMBEFF_ITEM_VISIBLE) != 0) {
            switch (item->key.kind) {
            case FCLCMBEFF_ITEM_EFFECT:
                mdlEffectAdvanceAndFlushInLayer(item->object, 5);
                if (item->endFrame != 0) {
                    if (mdlEffectGetFrameCount(item->object) < item->endFrame) {
                        continue;
                    }
                    item->flags &= ~FCLCMBEFF_ITEM_VISIBLE;
                }
                break;
            case FCLCMBEFF_ITEM_MESH:
                fclCmbEffMeshDraw(item->object);
                break;
            case FCLCMBEFF_ITEM_PANEL:
                sflDataUpdatePanelModel(item->object);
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

/* Draw callback of the 3D pass of the effect player (items with draw bit 4).
 * Draws every visible item whose pass bit 4 is set (effect layer 2, model, mesh); sole CALLER
 * Y_Misc_UpdateFclCmbEffDraw3DTask ('fclCmbEffDraw3D') */
// FUN_0041B950
u32 fclCmbEffDrawItems3D(FclCmbEffWork *work)
{
    NmlistNode *node;
    FclCmbEffItem *item;

    for (node = work->pool->self->list.cursor; node != NULL; node = node->next) {
        item = node->data;
        if ((item->flags & FCLCMBEFF_PASS_3D) != 0 && (item->flags & FCLCMBEFF_ITEM_VISIBLE) != 0) {
            switch (item->key.kind) {
            case FCLCMBEFF_ITEM_EFFECT:
                mdlEffectAdvanceAndFlushInLayer(item->object, 2);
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
                fclCmbEffMeshDraw(item->object);
                break;
            }
        }
    }
    return 0;
}

// FUN_0041BA60
u32 fclCmbEffDrawItems2DLow(FclCmbEffWork *work)
{
    NmlistNode *node;
    FclCmbEffItem *item;

    for (node = work->pool->self->list.cursor; node != NULL; node = node->next) {
        item = node->data;
        if ((item->flags & FCLCMBEFF_PASS_2D_LOW) != 0 && (item->flags & FCLCMBEFF_ITEM_VISIBLE) != 0) {
            switch (item->key.kind) {
            case FCLCMBEFF_ITEM_MESH:
                fclCmbEffMeshDraw(item->object);
                break;
            default:
                break;
            }
        }
    }
    return 0;
}

/* Draw callback of the special pass of the effect player (items with draw bit 0x10, fixed fov 30).
 * Sets the main camera fov to 30, begins a camera update, draws every visible item whose pass bit 0x10 is set (model,
 * panel, mesh), restores the fov; sole CALLER Y_Misc_UpdateFclCmbEffDrawSpTask ('fclCmbEffDrawSP') */
// FUN_0041BAF0
u32 fclCmbEffDrawItemsSP(FclCmbEffWork *work)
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
                sflDataUpdatePanelModel(item->object);
                pscModelDraw(item->object);
                break;
            case FCLCMBEFF_ITEM_MESH:
                fclCmbEffMeshDraw(item->object);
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
/* Creates a textured vertex mesh (the magic circle) for the effect player.
 * Allocates a mesh with `count` vertices (positions, uv, rgba) bound to a texture plus an RwMatrix, asserting its
 * inputs (line 0x8e7) */
// FUN_0041BC90
FclCmbEffMesh *fclCmbEffMeshCreate(const RwV3d *positions, const RwV2d *texCoords, const u8 *colors, s32 count, RwTexture *texture)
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
RwTexture *fclCmbEffMeshDestroy(FclCmbEffMesh *mesh)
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

// Provisional name: run (fz-fuse2): 60 logged calls from flip 1971 = frame 200, one per flip with (mesh 0x125f700, vector, 2, 0) next to MeshTransform / MeshSetColor / MeshDraw (the magic-circle mesh); the translation values and the picture were not read
// FUN_0041BEB0
void fclCmbEffMeshTranslate(FclCmbEffMesh *mesh, const RwV3d *translation, RwOpCombineType combineOp)
{
    RwMatrixTranslate(mesh->matrix, translation, combineOp);
}

// Provisional name: run (fz-fuse2): 60 logged calls from flip 1971 = frame 200, one per flip with (mesh 0x125f700, matrix buffer, 0, 0) beside the other mesh calls; the matrix contents were not read
// FUN_0041BEE0
void fclCmbEffMeshTransform(FclCmbEffMesh *mesh, const RwMatrix *transform, RwOpCombineType combineOp)
{
    RwMatrixTransform(mesh->matrix, transform, combineOp);
}

// FUN_0041BF10
void fclCmbEffMeshSetColor(FclCmbEffMesh *mesh, u32 rgba)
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
// Provisional name: run (fz-fuse2): 60 logged calls from flip 1971 = frame 200, one per flip with (mesh 0x125f700, 1, 421fffcc, 421fffcc) next to the other mesh calls; the additive texturing and the picture were not checked
// FUN_0041BF80
void fclCmbEffMeshDraw(FclCmbEffMesh *mesh)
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
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void *)0x48);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)0x71801);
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

// Provisional name: The unit boundary (fclCombineEffect.c placement vs the mc.c consumers) is unproven and the cast hides the retail argument mapping; atlas frames 0x1c/0x1d not seen
// FUN_0041C140
void mcDrawSlotNumberGlyph(u32 x, u32 y, u8 alpha, s32 index)
{
    /* Two ints, not floats: 0x007CDAE0 holds 0x1c and 0x1d.  b210 copies a two-word local initialiser with lwc1/swc1
     * (0x0041c148) and the selected one goes to the callee as a plain word. */
    s32 ids[2] = { 0x1c, 0x1d };

    fclDrawPackSprite(x, y, alpha, ids[index]);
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
    s16 pad_02;                 /* 0x02 */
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
// Provisional name: The unit boundary: the definition sits in fclCombineEffect.c with a YFusionPanelWork parameter while all 26 callers (mc.c:807-997) pass the McWindowWork
// FUN_0041C180
void mcPlayWindowPanelMotion(YFusionPanelWork *work, s32 kind, s32 side)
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
    case MC_MOTION_LIST_GROUP:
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
    case MC_MOTION_SAVE_LOAD_LABEL:
        if (side == 0) {
            Y_FCL_PANEL_APPLY(4, 0, motion4Start);
            return;
        } else if (side == 1) {
            Y_FCL_PANEL_APPLY(4, 1, motion4End);
            return;
        }
        break;
    case MC_MOTION_ROTATED_DATA_LABEL:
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
