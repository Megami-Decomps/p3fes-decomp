#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "Scene/mt_scene.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Main/OpEd/op_fade_mid.h"
#include "libc.h"
#include "GameIds/arcanaIds.h"
#include "g_flags.h"
#include "Event/Fcl/fclCombineIds.h"
#include "nmCmdListIds.h"
#include "hsndIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Main/Battle/Data/datPersonaTypes.h"








extern s8 datGetSocialLinkLevel(s16 socialLink);
u32 datGetScenarioMode(void);




/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */



/* Executable templates, not new storage. In NmNodeDesc the init, destroy, update and draw
 * callbacks precede workSize (+0x10) and key[16] (+0x14). See docs/data-tables.md#fusion and docs/bindings.md. */
extern const NmNodeDesc sFclCombineRootNodeDesc;
extern u8 sFclCombineRootListNodeDesc[]; // buffer at 0x6a46e0, addressed absolutely
extern const NmNodeDesc sFclCombineSpreadNodeDesc;
extern const NmNodeDesc sFclCombineHelpNodeDesc;
static char sFclCombineAssertFormat[8] = "[%s:%d]"; // 007cd758. The unit keeps its own copy of the text (the bank manager has 007cd728)
extern f32 cosf(f32);
extern f32 sinf(f32);


extern u32 datPersonaGetExp(DatPersonaWork *persona);
extern u32 datPersonaGetExpForNextLevel(DatPersonaWork *persona);
extern void datPersonaAddExp(DatPersonaWork *persona, s32 exp);
extern u32 datPersonaCanLevelUp(DatPersonaWork *persona);
extern u32 fclCmbEffQueueScript(KwlnTask *task, u32 scriptId);
extern u32 fclCmbEffIsBusy(KwlnTask *task);

typedef struct FclLevelUpSceneArgs {
    BrpSeqParam param;
    KwlnTask *personaPanel;
} FclLevelUpSceneArgs;

static char sFclFusionExpFormat[4] = "%d"; // 007CD76C
static char sFclFusionNameFormat[4] = "%s"; // 007CD750
static RwRGBA sFclLevelUpShade = {255, 255, 255, 0}; // 007CD768
extern int printf(const char* fmt, ...);
KwlnTask *fclCmbEffGetModelTask(KwlnTask *task);
/* FUSION_PROTOS */










void* nmSeqNodeGetWork(NmNode* node);
void* nmSeqGetExtra();

void nmCmdListRequestCloseAndFinish(NmContext* ctx);



u32 nmSeqUpdate(NmContext* ctx);

void fclDestroyMessage(void);
NmNode* nmSeqCreateNode(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 delayFrames, u16 lingerFrames);
void** nmSeqNodeGetWorkSlot(NmNode* node);
NmNode* nmCmdListGetConfirmed(NmContext* ctx);
NmNode* nmListCursorToTail(NmContext* ctx, NmList* list);
u32 nmListSetCursor(NmContext* ctx, NmList* list, NmNode* cursor);



























/* Removing this loses fclCombineUpdateTask (MATCH nd0 -> MISMATCH nd19) - measured W161. */












                                                  /* size = 0x2E70 */

typedef struct FclCombineLoadStep {
    s16 asset;
    s8 fieldMajor;
    s8 fieldMinor;
    const char *path;
} FclCombineLoadStep;

/* Retail load schedule of the fusion screen at 006A4380. */
static const FclCombineLoadStep sFclCombineLoadSteps[6] = {
    {FCL_LOAD_PACKAGE, 0, 0, "fcl_combine.pak"},
    {FCL_LOAD_SPRITE_PACK, 0, 0, NULL},
    {FCL_LOAD_PSSTATUS, 0, 0, NULL},
    {FCL_LOAD_MESSAGE_FILE, 0, 0, "facility/msg/msg_combine.bmd"},
    {FCL_LOAD_TITLE_BG, 0, 0, NULL},
    {FCL_LOAD_BRP_BASE, 0, 0, "battle/result/brp_base.bin"}
};
static char sFclCombineLoadPathFormat[4] = "%s";
static const char sFclCombineEpisodeMessage[] = "facility/msg/AGS_msg_combine.bmd";
static const char sFclCombineEpisodePackage[] = "facility/AGS_%s";
static const char sFclCombinePackage[] = "facility/%s";

extern RwMatrix *K_Scene_GetCameraResMatrix(void);
extern f32 K_Scene_GetCameraResFov(void);

static inline void fclApplyLoadedSceneCamera(RwMatrix *transform)
{
    const RwMatrix *fieldMatrix = K_Scene_GetCameraResMatrix();
    RwCamera *camera;

    *transform = *fieldMatrix;
    RwFrameTransform(kwlnGetMainCamera()->object.object.parent, transform, rwCOMBINEREPLACE);
    camera = kwlnGetMainCamera();
    K_View_SetFov(camera, K_Scene_GetCameraResFov());
    K_Scene_SetFieldResVisible(1, 1);
}

/* LOAD node step: runs the six-step load schedule (fusion pak, sprite pack, persona status panel, msg_combine.bmd,
 * title layout, battle-result base file) one request at a time. */
// FUN_003D2740
NmCallback fclCombineLoadNodeUpdate(NmContext *context, NmNode *node)
{
    FclCombineMain *bank = nmSeqGetExtra(context);
    FclCombineLoadWork *loader = nmSeqNodeGetWork(node);
    const FclCombineLoadStep *step;
    u32 fileSize;
    char path[64];
    RwMatrix transform;

    for (;;) {
        s32 loaded = 0;
        step = &sFclCombineLoadSteps[loader->step];
        switch (loader->phase) {
        case 0:
            switch (step->asset) {
            case FCL_LOAD_PSSTATUS:
                bank->personaPanel = psStatusStart(bank->mainTask, PS_STATUS_FACILITY_COMBINE, 5, 5);
                break;
            case FCL_LOAD_SPRITE_PACK: {
                const FclShopSpritePackFile *pack = fclShopGetSpritePackFile(FCL_SHOP_VELVET_ROOM);
                fclSpritePackInit(pack, bank->packageRequest);
                break;
            }
            case FCL_LOAD_MESSAGE_FILE:
                if (bank->messageRequest != NULL) {
                    K_Assert("fclCombine.c", 0x387);
                }
                if (datGetScenarioMode() != 0) {
                    sprintf(path, sFclCombineEpisodeMessage);
                } else {
                    sprintf(path, sFclCombineLoadPathFormat, step->path);
                }
                loaded = 1;
                bank->message = H_Cdvd_CacheFindFile(path, &fileSize);
                if (bank->message == NULL) {
                    K_Assert("fclCombine.c", 0x393);
                }
                break;
            case FCL_LOAD_SCENE:
                MT_Scene_Load(step->fieldMajor, step->fieldMinor);
                break;
            case FCL_LOAD_TITLE_BG:
                fclCombineStartTitleLoad(0);
                break;
            case FCL_LOAD_BRP_BASE:
                if (bank->brpBaseRequest != NULL) {
                    K_Assert("fclCombine.c", 0x39f);
                }
                sprintf(path, sFclCombineLoadPathFormat, step->path);
                loaded = 1;
                bank->brpBaseData = H_Cdvd_CacheFindFile(path, &fileSize);
                if (bank->brpBaseData == NULL) {
                    K_Assert("fclCombine.c", 0x3a5);
                }
                break;
            case FCL_LOAD_PACKAGE:
                if (datGetScenarioMode() != 0) {
                    sprintf(path, sFclCombineEpisodePackage, step->path);
                } else {
                    sprintf(path, sFclCombinePackage, step->path);
                }
                bank->packageRequest = H_Cdvd_Request(path, 1);
                break;
            }
            loader->phase = 1;
            /* fallthrough */
        case 1:
            switch (step->asset) {
            case FCL_LOAD_PSSTATUS:
                if (psStatusIsLoaded(bank->personaPanel) != 0) {
                    loaded = 1;
                }
                break;
            case FCL_LOAD_SPRITE_PACK:
                if (fclSpritePackLoadCurrent() != 0) {
                    loaded = 1;
                }
                break;
            case FCL_LOAD_MESSAGE_FILE:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(bank->messageRequest) != 0) {
                    if (bank->messageRequest != NULL) {
                        bank->message = bank->messageRequest->request.fileMemory;
                    }
                    loaded = 1;
                }
                break;
            case FCL_LOAD_SCENE:
                if (MT_Scene_TryLoadFinish() != 0) {
                    fclApplyLoadedSceneCamera(&transform);
                    loaded = 1;
                }
                break;
            case FCL_LOAD_TITLE_BG:
                if (fclCombineIsTitleLoaded(0) != 0) {
                    loaded = 1;
                }
                break;
            case FCL_LOAD_BRP_BASE:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(bank->brpBaseRequest) != 0) {
                    if (bank->brpBaseRequest != NULL) {
                        bank->brpBaseData = bank->brpBaseRequest->request.fileMemory;
                    }
                    loaded = 1;
                }
                break;
            case FCL_LOAD_PACKAGE:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(bank->packageRequest) != 0) {
                    if (bank->packageRequest != NULL) {
                        bank->package = bank->packageRequest->request.fileMemory;
                    }
                    loaded = 1;
                }
                break;
            }
            if (loaded != 0) {
                if (++loader->step >= 6) {
                    return nmStepDone;
                }
                loader->phase = 0;
            }
            break;
        }
        if (loaded == 0) {
            return NULL;
        }
    }
}

// FUN_003D2C00
u32 fclCombineLoadNodeDraw(void)
{
  return 0;
}

// FUN_003d2c10
NmNode* fclCombineRootNodeStart(FclCombineMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclCombineRootNodeDesc;
    node = nmSeqCreateNode(gFclCombineContext, FCL_NODE_ROOT, &desc, 0, 2);
    if (owner != 0) {
        owner->nodes[FCL_NODE_ROOT - 1] = node;
    }
    fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), FCL_FUSION_PRESET_ROOT, FCL_PANEL_ENTER);
    fclCombinePlayScreenPanel(owner, FCL_FUSION_PRESET_ROOT_PAIR, FCL_PANEL_ENTER);
    return node;
}

// FUN_003d2ce0
s32 fclCombineRootNodeTakeResult(FclCombineMain* owner)
{
    NmNode* task;
    s32* work;

    task = owner->nodes[FCL_NODE_ROOT - 1];
    if (task == 0 || task->obj == 0) {
        return -1;
    }
    if ((nmNodeObject(task)->flags & NM_OBJECT_FINISHED) != 0) {
        fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), FCL_FUSION_PRESET_ROOT, FCL_PANEL_EXIT);
        work = (s32*)nmSeqNodeGetWork(task);
        owner->nodes[FCL_NODE_ROOT - 1] = 0;
        return *work;
    }
    return -1;
}
typedef struct FclCombineBindWork
{
    u8 pad_00[8]; // 0x00
    void** detailWorkSlot; // 0x08
} FclCombineBindWork;

// FUN_003d2d80
s32 fclCombineRootNodeInit(NmContext* ctx, NmNode* node)
{
    FclCombineBindWork* work;

    nmSeqGetExtra(ctx);
    work = nmSeqNodeGetWork(node);
    work->detailWorkSlot = fclCombineRootListStart();
    return 0;
}


// FUN_003D2DD0
s32 fclCombineRootNodeDestroy(s32 context, NmNode* node, s32 unused) {
    nmSeqNodeGetWork(node);
    return 0;
}

// FUN_003d2e00
NmCallback fclCombineRootNodeUpdate(NmContext* ctx, NmNode* node)
{
    FclCombineRootWork* work;
    s32 temp;

    work = (FclCombineRootWork*)nmSeqNodeGetWork(node);
    if (fclCombineRootListIsDone(work->list) != 0) {
        return nmStepDone;
    }
    temp = fclCombineRootListPollConfirm(work->list);
    if (temp != -1) {
        work->result = temp - 1;
        fclCombineRootListClose(work->list);
        fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), FCL_FUSION_PRESET_ROOT_PAIR, FCL_PANEL_EXIT);
    } else if (fclCombineRootListPollCancel(work->list) != 0) {
        work->result = 6;
        fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), FCL_FUSION_PRESET_ROOT_PAIR, FCL_PANEL_EXIT);
    }
    return 0;
}

// FUN_003d2ef0
s32 fclCombineRootNodeDraw(void)
{
    return 0;
}

/* Creates the 'RootList' node (the radial fusion-type menu); returns the address of its work pointer.
 * The RootList descriptor at 0x6a46e0 is 0x24 bytes. Each copy transfers two 16-byte chunks and the last word:
 * the float transfer copies the tail of the key, not a float parameter.
 * The node descriptor reaches nmSeqCreateNode through two stack copies, as in retail (zero-filled, copied from the template,
 * copied again). Measured: a plain struct copy `NmNodeDesc desc = sFclCombineRootListNodeDesc;` nd 91 (a zeroed descriptor
 * assigned from a temporary copy nd 63): the 128-bit block copy stays. */
// FUN_003D2F00
void** fclCombineRootListStart(void)
{
    typedef unsigned int FusionU128 __attribute__((mode(TI)));
    struct {
        FusionU128 data1[2];
        float f1;
        u8 pad_24[0xc];
        FusionU128 data2[2];
        float f2;
        u8 tail[0xc];
    } stack;
    FusionU128 *src;
    FusionU128 *dst;
    FusionU128 block;
    FusionU128 block2;
    s8 *clearCursor;
    s32 clearCount;
    s32 blocksLeft;
    s32 blocksLeft2;
    NmContext *resource;
    clearCursor = (s8 *)stack.data2;
    clearCount = 0x24;
    if (clearCursor != (s8 *)0) {
        do {
            *clearCursor = 0;
            clearCursor += 1;
            clearCount -= 1;
        } while (clearCount != 0);
    }
    src = (FusionU128 *)sFclCombineRootListNodeDesc;
    dst = stack.data1;
    blocksLeft = 2;
    do {
        block = *src;
        src += 1;
        blocksLeft -= 1;
        *dst = block;
        dst += 1;
    } while (blocksLeft > 0);
    *(float *)dst = *(float *)src;
    src = stack.data1;
    dst = stack.data2;
    blocksLeft2 = 2;
    do {
        block2 = *src;
        src += 1;
        blocksLeft2 -= 1;
        *dst = block2;
        dst += 1;
    } while (blocksLeft2 > 0);
    *(float *)dst = *(float *)src;
    printf(sFclCombineAssertFormat, "fclCombine.c", 0x48b);
    printf("fclCombineRootListStart\n");
    H_Dbprt_FmtLog("fclCombineRootListStart\n");
    resource = gFclCombineContext;
    return nmSeqNodeGetWorkSlot(nmSeqCreateNode(resource, 1, (const NmNodeDesc*)stack.data2, 0, 0));
}

// Provisional name: the writer of bit 0 of the item flags is unseen (probably the nm sequence finished state) | runev1 run, still open: the finished value
// FUN_003d3010
s32 fclCombineRootListIsDone(FclListRef* list)
{
    if (list == 0 || list->item == 0) {
        return 1;
    }
    return (list->item->flags & 1) != 0;
}

/* Polls the radial fusion menu for a confirmed entry; returns its id (1-7), or -1 while nothing is confirmed or the arc
 * is still moving. */
// FUN_003d3050
s32 fclCombineRootListPollConfirm(FclListRef* list)
{
    FclCombineRootListWork* item;
    NmNode* result;
    s32 value;
    FclCombineMain* work;
    FclCombineMain* bank;

    if (list == 0 || (item = list->item) == 0) {
        return 0;
    }
    result = nmCmdListGetConfirmed(item->list);
    if (result != 0) {
        if (fclCombineArcIsSettled(item->arc) == 0) {
            return -1;
        }
        fclCombineArcSwingToSelected(item->arc);
        if ((result->id - 1) != 6) {
            work = nmSeqGetExtra(gFclCombineContext);
            fclCombinePlayScreenPanel(work, 0, FCL_PANEL_ENTER);
        }
        fclCombineRootListFadeOutCard(item, 0, 1);
        value = nmNodeObject(result)->key[2];
        bank = nmSeqGetExtra(gFclCombineContext);
        bank->selectedSpreadEntry = value;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
        return result->id;
    }
    return -1;
}

/* Polls the radial fusion menu for a cancel press; on cancel the arc swings to EXIT and the list closes. */
// FUN_003d3170
s32 fclCombineRootListPollCancel(FclListRef* list)
{
    NmContext* ctx;
    NmNode* value;
    FclCombineRootListWork* item;

    if (list == 0 || (item = list->item) == 0) {
        return 0;
    }
    ctx = item->list;
    if (nmCmdListIsCancelled(ctx) != 0) {
        if (fclCombineArcIsSettled(item->arc) == 0) {
            return 0;
        }
        value = ctx->list.cursor;
        nmListCursorToTail(ctx, &ctx->list);
        fclCombineArcSwingToSelected(item->arc);
        nmListSetCursor(ctx, &ctx->list, value);
        fclCombineRootListFadeOutCard(item, 0, 1);
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
        nmCmdListRequestCloseAndFinish(ctx);
        return 1;
    }
    return 0;
}

// FUN_003D3280
void fclCombineRootListClose(FclListRef* list)
{
    FclCombineRootListWork* item;
    NmContext* task;

    if (list == NULL || (item = list->item) == NULL) {
        return;
    }
    task = item->list;
    nmCmdListRequestClose(task);
    nmCmdListRequestCloseAndFinish(task);
}

/* measured: 003D32E0 nd 311 -> 0; stage the choice byte address separately from its load. */
#pragma push
#pragma opt_propagation off
/* RootList node start: builds the fusion-type menu (NORMAL, TRIPLE, CROSS, PENTAGON, HEXAGON, TALK, EXIT; the
 * multi-persona ones only when unlocked) as a command list with a radial arc of animated items. */
// FUN_003D32E0
u32 fclCombineRootListNodeInit(NmContext *unused, NmNode *node)
{
    char labels[7][32] = {"NORMAL", "TRIPLE", "CROSS", "PENTAGON", "HEXAGON", "TALK", "EXIT"};
    char choices[7] = {FCL_MENU_NORMAL, FCL_MENU_TRIPLE, FCL_MENU_CROSS, FCL_MENU_PENTAGON, FCL_MENU_HEXAGON, FCL_MENU_TALK, FCL_MENU_EXIT};
    s32 spreads[5] = {FCL_SPREAD_NORMAL, FCL_SPREAD_TRIANGLE, FCL_SPREAD_CROSS, FCL_SPREAD_PENTAGON, FCL_SPREAD_HEXAGON};
    FclCombineSlot slots[12];
    FclCombineRootListWork *work;
    NmContext *list;
    u32 unlocked;
    u32 i;
    NmNode *entry;
    s32 arcWidth;
    s32 source;
    s32 direction;
    s32 position;

    work = nmSeqNodeGetWork(node);
    work->flags &= ~1;
    list = nmCmdListCreate(0, 0, 10, 32);
    nmCmdListAddFlags(list, NMCMD_FLAG_HORIZONTAL);
    fclCombineFillStockSlots(slots);
    unlocked = datGetFlag(FLG_FUSION_MULTI_UNLOCKED) != 0;
    for (i = 0; i < 7; i++) {
        const char *choiceEntry = &choices[i];
        s32 choice = *choiceEntry;
        s32 payloadSize;

        /* On EE the animation pointer payload size is 4, also FCL_MENU_HEXAGON. The last comparison assigns
         * the size used by ordinary entries. Node IDs are choice + 1. */
        if (choice == FCL_MENU_CROSS || choice == FCL_MENU_PENTAGON || choice == (payloadSize = sizeof(FclPanelNode *))) {
            if (unlocked != 0 && fclCombineHasUnlockedRecipe(slots, spreads[i]) != 0) {
                nmCmdListAddItem(list, choice + 1, sizeof(FclPanelNode *), labels[i]);
            }
        } else {
            nmCmdListAddItem(list, choice + 1, payloadSize, labels[i]);
        }
    }
    {
        FclCombineMain *bank = nmSeqGetExtra(gFclCombineContext);
        nmListSelectNodeByIndex(list, &list->list, bank->selectedSpreadEntry - 1);
    }
    nmCmdListRequestOpen(list);
    nmCmdListSetPosition(list, 0x40, 0x20);
    work->list = list;
    work->resultStream = fclPanelStreamCreate(work);
    work->arc = fclCombineArcCreate(list);
    entry = list->list.head;
    arcWidth = fclCombineArcGetSpan(list->list.count);
    position = 0;
    while (entry != NULL) {
        FclPanelNode **animation = (FclPanelNode **)((FclShopListMeta *)entry->obj)->data;
        source = entry->id;
        direction = fclCombineArcGetItemAngle(arcWidth, list->list.count, position);
        /* The animation record carries the list node address in its value word. */
        *animation = fclCombineArcAddItem(work->arc, (s32)entry, 0, source, direction, position * 3);
        entry = entry->next;
        position++;
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset

// FUN_003d35c0
s32 fclCombineRootListNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclCombineRootListWork* work;

    work = (FclCombineRootListWork*)nmSeqNodeGetWork(node);
    fclCombineArcDestroy(work->arc);
    fclPanelStreamDestroy(work->resultStream);
    nmCmdListDestroy(work->list);
    return 0;
}

/* RootList node step: updates the arc animation and ends the node after the menu has closed. */
// FUN_003d3620
NmCallback fclCombineRootListNodeUpdate(NmContext* ctx, NmNode* node)
{
    FclCombineRootListWork* work;
    NmContext *item;
    s32 state;

    work = (FclCombineRootListWork*)nmSeqNodeGetWork(node);
    item = work->list;
    fclPanelStreamUpdate(work->resultStream);
    fclCombineArcUpdate(work->arc);
    state = nmCmdListUpdate(item);
    switch (state) {
    case NMCMD_UPDATE_CLOSED_FINISHED:
        if (fclCombineArcIsSettled(work->arc) != 0) {
            return nmStepDone;
        }
        break;
    case NMCMD_UPDATE_CLOSED:
        nmCmdListRequestClose(item);
        nmCmdListRequestCloseAndFinish(item);
        break;
    }
    if (nmCmdListGetMovedDown(item) != 0 || nmCmdListGetMovedUp(item) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(item) != 0 || nmCmdListWasPagedUp(item) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    return 0;
}
/* The two-record template of the fusion result presets (retail 006A4830): the same default record twice, patched by
   the callers below with the node id and its start delay. */
#define FCL_COMBINE_PRESET_DEFAULTS { \
  {0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 10}, \
  }

/* Starts the 10-frame fade-out of the large card of the highlighted menu entry (panel 0 of the RootList's panel
 * stream). */
// FUN_003D3760
void fclCombineRootListFadeOutCard(FclCombineRootListWork* item, s32 choiceIndex, s32 slotIndex)
{
  FclPanelMotion choice0Record;
  FclPanelMotion choice1Record;

  switch (choiceIndex) {
  case 0:
    if (slotIndex == 0) {
      FclPanelStream *owner = item->resultStream;
      FclPanelMotion table[2] = FCL_COMBINE_PRESET_DEFAULTS;
      FclPanelNode *listTask;
      s32 extraSize;
      table[0].panelId = 0; table[0].delay = 0;
      table[1].panelId = 0; table[1].delay = 0;
      memcpy(&choice0Record, &table[0], sizeof(choice0Record));
      extraSize = choice0Record.extraSize;
      listTask = fclPanelStreamStartPanel(owner, 0, extraSize);
      fclPanelStreamApplyRecord(listTask, &choice0Record);
    } else if (slotIndex == 1) {
      FclPanelStream *owner = item->resultStream;
      FclPanelMotion table[2] = FCL_COMBINE_PRESET_DEFAULTS;
      FclPanelNode *listTask;
      s32 extraSize;
      table[0].panelId = 0; table[0].delay = 0;
      table[1].panelId = 0; table[1].delay = 0;
      memcpy(&choice1Record, &table[1], sizeof(choice1Record));
      extraSize = choice1Record.extraSize;
      listTask = fclPanelStreamStartPanel(owner, 0, extraSize);
      fclPanelStreamApplyRecord(listTask, &choice1Record);
    }
    break;
  }
}
#undef FCL_COMBINE_PRESET_DEFAULTS


/* Draws the large card sprite of the highlighted menu entry next to its arc position. */
// FUN_003D38B0
void fclCombineRootListDrawCard(FclPanelStream* unused, void* payload, void* context)
{
    FclPanelNode * node = payload;
    FclPanelNode * parent = context;
    s32 x = node->current_x + parent->current_x;
    s32 y = node->current_y + parent->current_y;
    s16 alpha = node->alpha;
    f32 scale;
    s32 rotation;
    s32 *itemId;
    f32 offsetX;
    f32 angle;
    f32 offsetY;
    f32 wave;
    f32 projectedX;
    f32 projectedY;
    s32 spriteAlpha;

    switch (node->panelId) {
    case 0:
        spriteAlpha = alpha;
        scale = 1.48f + 0.5f * (255 - spriteAlpha) / 255.0f;
        rotation = -(parent->angle - 90);
        itemId = &parent->panelId;
        if (*itemId == 6 /* TALK entry */) {
            offsetX = 36.0f - 68.0f * scale;
            offsetY = -2.0f - scale;
        } else {
            offsetX = -34.0f * scale;
            offsetY = 42.0f - 41.0f * scale;
        }
        angle = gDegToRad * -rotation;
        wave = cosf(angle);
        projectedX = offsetX * wave + offsetY * sinf(angle);
        wave = sinf(angle);
        projectedY = -offsetX * wave + offsetY * cosf(angle);
        fclDrawPackSpriteEx((s32)((f32)x + projectedX), (s32)((f32)y + projectedY), 0.0f,
                     spriteAlpha, 4, (s16)((*itemId - 1) * 2), 0, 0, (f32)rotation, scale, scale);
        break;
    }
}

// FUN_003d3b00
s32 fclCombineRootListNodeDraw(NmContext* ctx, NmNode* node)
{
    FclCombineRootListWork *work;
    FclPanelNode *selected;

    work = nmSeqNodeGetWork(node);
    fclCombineArcDraw(work->arc);
    selected = fclCombineArcGetSelected(work->arc);
    fclPanelStreamForEach(work->resultStream, fclCombineRootListDrawCard, selected);
    return 0;
}

/* Creation runs Init before Start stores the spread. TakeResult returns -1 for a missing or unfinished node,
 * otherwise clears the owner slot and returns session flags, not a success predicate. */
// FUN_003d3b70
NmNode* fclCombineSpreadNodeStart(FclCombineMain* owner, s32 spread)
{
    NmNodeDesc desc;
    NmNode* node;
    FclCombineSpreadWork* work;

    desc = sFclCombineSpreadNodeDesc;
    node = nmSeqCreateNode(gFclCombineContext, FCL_NODE_SPREAD, &desc, 0, 2);
    work = (FclCombineSpreadWork*)nmSeqNodeGetWork(node);
    if (owner != 0) {
        owner->nodes[FCL_NODE_SPREAD - 1] = node;
    }
    work->spread = spread;
    return node;
}

// FUN_003d3c20
s32 fclCombineSpreadNodeTakeResult(FclCombineMain* owner)
{
    NmNode* task;
    FclCombineSpreadWork* work;

    task = owner->nodes[FCL_NODE_SPREAD - 1];
    if (task == 0 || task->obj == 0) {
        return -1;
    }
    if ((nmNodeObject(task)->flags & NM_OBJECT_FINISHED) != 0) {
        work = (FclCombineSpreadWork*)nmSeqNodeGetWork(task);
        owner->nodes[FCL_NODE_SPREAD - 1] = 0;
        return (s32)work->flags;
    }
    return -1;
}

// FUN_003d3ca0
s32 fclCombineSpreadNodeInit(NmContext* ctx, NmNode* node)
{
    FclCombineSpreadWork* work;

    work = (FclCombineSpreadWork*)nmSeqNodeGetWork(node);
    work->state = FCL_SPREAD_STATE_HIDE_FIELD;
    return 0;
}

// FUN_003d3cd0
s32 fclCombineSpreadNodeDestroy(NmContext* ctx, NmNode* node)
{

    nmSeqNodeGetWork(node);
    fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), 0, FCL_PANEL_EXIT);
    return 0;
}

// HARVESTED 3D-42FF







static inline void fclCombineSetFieldVisible(u32 visible)
{
    K_Scene_SetFieldResVisible(visible, 1);
    SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELNPC), visible);
    SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(1, RESRC_TYPE_MODELNPC), visible);
    SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(2, RESRC_TYPE_MODELNPC), visible);
}

/* These diagnostics use separate text and log objects in retail. */
static const char sFclFieldVisibleFormat[] = "[%s:%d]";
static const char sFclFieldVisibleFile[] = "fclCombine.h";
static const char sFclFieldVisibleText[] = "fclCombine_FIELD_VISIBLE\n";
static const char sFclFieldVisibleLog[] = "fclCombine_FIELD_VISIBLE\n";
static const char sFclFieldHiddenFormat[] = "[%s:%d]";
static const char sFclFieldHiddenFile[] = "fclCombine.h";
static const char sFclFieldHiddenText[] = "fclCombine_FIELD_INVISIBLE\n";
static const char sFclFieldHiddenLog[] = "fclCombine_FIELD_INVISIBLE\n";

/* One fusion session (SPREAD node): hide the field and run the ingredient or recipe picker, play the fusion effect,
 * then the result dialogue: accident / Wild Card and Heart Item notices, the arrival line, the Social Link EXP bonus
 * with the level-up pages; finally restore the field. */
// FUN_003D3D20
NmCallback fclCombineSpreadNodeUpdate(NmContext *context, NmNode *node)
{
    RwRGBA levelUpShade;
    FclLevelUpSceneArgs levelUpScene;
    FclCombineSlot slots[12];
    char text[32];
    FclCombineResult preview;
    FclCombineMain *bank;
    FclCombineSpreadWork *work;

    bank = nmSeqGetExtra(context);
    work = nmSeqNodeGetWork(node);
    switch (work->state) {
    /* Hide the field and build the material-selection deck. */
    case FCL_SPREAD_STATE_HIDE_FIELD:
        fclCombineSetFieldVisible(0);
        printf(sFclFieldHiddenFormat, sFclFieldHiddenFile, 0x2A);
        printf(sFclFieldHiddenText);
        H_Dbprt_FmtLog(sFclFieldHiddenLog);
        switch (work->spread) {
        case FCL_SPREAD_NORMAL:
        case FCL_SPREAD_TRIANGLE:
            work->state = FCL_SPREAD_STATE_INGREDIENT_PICK_START;
            fclCombineFillStockSlots(slots);
            work->deck = fclCombineListCreateIngredientList(slots, work->spread, 0);
            work->deck->statusPanel = bank->personaPanel;
            break;
        case FCL_SPREAD_CROSS:
        case FCL_SPREAD_PENTAGON:
        case FCL_SPREAD_HEXAGON:
            work->state = FCL_SPREAD_STATE_RECIPE_PICK_START;
            fclCombineFillStockSlots(slots);
            work->deck = fclCombineListCreateRecipeList(slots, work->spread, 0);
            work->deck->statusPanel = bank->personaPanel;
            break;
        }
        break;
    case FCL_SPREAD_STATE_END:
        if (work->effectTask != NULL) {
            kwlnTaskDestroyWithHierarchy(work->effectTask);
            work->effectTask = NULL;
        }
        fclCombineSetFieldVisible(1);
        printf(sFclFieldVisibleFormat, sFclFieldVisibleFile, 0x22);
        printf(sFclFieldVisibleText);
        H_Dbprt_FmtLog(sFclFieldVisibleLog);
        return nmStepDone;
    /* Result messages read session flags. Ingredient success forwards only ACCIDENT even if the list also
     * marked WILD_CARD. Recipe success checks WILD_CARD inside ACCIDENT, but the recipe roll uses mode 2
     * and does not itself set WILD_CARD. */
    case FCL_SPREAD_STATE_INGREDIENT_PICK_START:
        work->state = FCL_SPREAD_STATE_INGREDIENT_PICK;
        /* fall through */
    case FCL_SPREAD_STATE_INGREDIENT_PICK:
        switch (fclCombineListUpdateIngredientList(work->deck)) {
        case 1:
            work->state = FCL_SPREAD_STATE_EFFECT_START;
            if (work->deck->flags & FCL_LIST_ACCIDENT) {
                work->flags |= FCL_SESSION_ACCIDENT;
            }
            memcpy(&work->resultPersona, &work->deck->fusion.persona, sizeof(work->resultPersona));
            fclCombineBuildEffectSummary(work, &work->summary);
            /* Ignore commit failure and proceed with the copied result. There is no rollback or guarantee of
             * a later stock lookup. */
            fclCombineCommitResult(&work->deck->fusion, work->deck->picked, work->deck->ingredientCount);
            fclCombineListDestroy(work->deck);
            work->deck = NULL;
            break;
        case 2:
            work->state = FCL_SPREAD_STATE_END;
            fclCombineListDestroy(work->deck);
            work->deck = NULL;
            break;
        }
        break;
    case FCL_SPREAD_STATE_RECIPE_PICK_START:
        work->state = FCL_SPREAD_STATE_RECIPE_PICK;
        /* fall through */
    case FCL_SPREAD_STATE_RECIPE_PICK:
        switch (fclCombineListUpdateRecipeList(work->deck)) {
        case 1:
            work->state = FCL_SPREAD_STATE_EFFECT_START;
            if (work->deck->flags & FCL_LIST_ACCIDENT) {
                work->flags |= FCL_SESSION_ACCIDENT;
                if (work->deck->flags & FCL_LIST_WILD_CARD) {
                    work->flags |= FCL_SESSION_WILD_CARD;
                }
            }
            memcpy(&work->resultPersona, &work->deck->fusion.persona, sizeof(work->resultPersona));
            fclCombineBuildEffectSummary(work, &work->summary);
            /* Ignore commit failure and proceed with the copied result. There is no rollback or guarantee of
             * a later stock lookup. */
            fclCombineCommitResult(&work->deck->fusion, work->deck->picked, work->deck->ingredientCount);
            fclCombineListDestroy(work->deck);
            work->deck = NULL;
            break;
        case 2:
            work->state = FCL_SPREAD_STATE_END;
            fclCombineListDestroy(work->deck);
            work->deck = NULL;
            break;
        }
        break;
    /* Start the effect and walk its result dialogue. */
    case FCL_SPREAD_STATE_EFFECT_START:
        work->state = FCL_SPREAD_STATE_EFFECT_WAIT;
        work->effectTask = fclCmbEffCreate(&work->summary);
        H_Fade_FadeOut();
        H_Fade_SetType(HFADE_TRANSITION2);
        H_Fade_SetDuration(0xA);
        fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), 0, FCL_PANEL_EXIT);
        /* Queue script 0, optionally accident 2, then result 1. */
        fclCmbEffQueueScript(work->effectTask, 0);
        if (work->flags & FCL_SESSION_ACCIDENT) {
            fclCmbEffQueueScript(work->effectTask, 2);
        }
        fclCmbEffQueueScript(work->effectTask, 1);
        /* fall through */
    case FCL_SPREAD_STATE_EFFECT_WAIT:
        if (fclCmbEffIsBusy(work->effectTask) == 0) {
            if (work->flags & FCL_SESSION_ACCIDENT) {
                work->state = FCL_SPREAD_STATE_ACCIDENT_MESSAGE;
            } else {
                work->state = FCL_SPREAD_STATE_HEART_ITEM_CHECK;
            }
        }
        break;
    case FCL_SPREAD_STATE_ACCIDENT_MESSAGE:
        work->state = FCL_SPREAD_STATE_ACCIDENT_MESSAGE_WAIT;
        if (work->flags & FCL_SESSION_WILD_CARD) {
            nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_WILD_CARD);
        } else {
            nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_ACCIDENT);
        }
        /* fall through */
    case FCL_SPREAD_STATE_ACCIDENT_MESSAGE_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = FCL_SPREAD_STATE_HEART_ITEM_CHECK;
        }
        break;
    case FCL_SPREAD_STATE_HEART_ITEM_CHECK:
        if (work->resultPersona.flags & PERSONA_FLAG_HEART_ITEM) {
            work->state = FCL_SPREAD_STATE_HEART_ITEM_MESSAGE;
        } else {
            work->state = FCL_SPREAD_STATE_ARRIVAL_MESSAGE;
        }
        break;
    case FCL_SPREAD_STATE_HEART_ITEM_MESSAGE:
        work->state = FCL_SPREAD_STATE_HEART_ITEM_MESSAGE_WAIT;
        if (work->resultPersona.flags & PERSONA_FLAG_HEART_ITEM_ROLLED) {
            nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_HEART_ITEM);
        } else {
            nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_HEART_ITEM_ALT);
        }
        /* fall through */
    case FCL_SPREAD_STATE_HEART_ITEM_MESSAGE_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            if (datGetFlag(FLG_FUSION_HEART_ITEM_EXPLAINED) == 0) {
                work->state = FCL_SPREAD_STATE_HEART_ITEM_FIRST_MESSAGE;
            } else {
                work->state = FCL_SPREAD_STATE_ARRIVAL_MESSAGE;
            }
        }
        break;
    case FCL_SPREAD_STATE_HEART_ITEM_FIRST_MESSAGE:
        work->state = FCL_SPREAD_STATE_HEART_ITEM_FIRST_MESSAGE_WAIT;
        nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_HEART_ITEM_FIRST);
        /* fall through */
    case FCL_SPREAD_STATE_HEART_ITEM_FIRST_MESSAGE_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = FCL_SPREAD_STATE_ARRIVAL_MESSAGE;
            datSetFlag(FLG_FUSION_HEART_ITEM_EXPLAINED, 1);
        }
        break;
    /* Prepare the new Persona and social-link bonus message. */
    case FCL_SPREAD_STATE_ARRIVAL_MESSAGE:
        work->state = FCL_SPREAD_STATE_ARRIVAL_MESSAGE_WAIT;
        nmMesWindowSetCurrentString(0, fclCombineGetSocialLinkName(datFindSocialLinkByArcana(gPersonaTable[work->resultPersona.id].arcana)));
        nmMesWindowSetCurrentString(1, gDatPersonaNames[work->resultPersona.id].text);
        nmMesWindowRequestCurrentMessage(fclCombineGetArrivalMessage(work->resultPersona.id));
        /* fall through */
    case FCL_SPREAD_STATE_ARRIVAL_MESSAGE_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = FCL_SPREAD_STATE_LINK_CHECK;
        }
        break;
    case FCL_SPREAD_STATE_LINK_CHECK: {
        s32 link = datFindSocialLinkByArcana(gPersonaTable[work->resultPersona.id].arcana);
        if (datGetSocialLinkLevel(link) != 0) {
            work->bonusExp = fclCombineCalcSocialLinkBonusExp(link, work->resultPersona.level);
            work->state = FCL_SPREAD_STATE_LINK_INFUSES_MESSAGE;
        } else {
            work->state = FCL_SPREAD_STATE_LINK_MISSING_MESSAGE;
        }
        break;
    }
    case FCL_SPREAD_STATE_LINK_INFUSES_MESSAGE:
        nmMesWindowSetCurrentString(0, fclCombineGetSocialLinkName(datFindSocialLinkByArcana(gPersonaTable[work->resultPersona.id].arcana)));
        nmMesWindowSetCurrentString(1, gDatPersonaNames[work->resultPersona.id].text);
        sprintf(text, sFclFusionExpFormat, work->bonusExp);
        nmMesWindowSetCurrentString(2, text);
        nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_LINK_INFUSES);
        work->state = FCL_SPREAD_STATE_LINK_INFUSES_MESSAGE_WAIT;
        /* fall through */
    case FCL_SPREAD_STATE_LINK_INFUSES_MESSAGE_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = FCL_SPREAD_STATE_EFFECT_LINK_START;
        }
        break;
    case FCL_SPREAD_STATE_EFFECT_LINK_START:
        work->state = FCL_SPREAD_STATE_EFFECT_LINK_WAIT;
        fclCmbEffQueueScript(work->effectTask, 3);
        /* fall through */
    case FCL_SPREAD_STATE_EFFECT_LINK_WAIT:
        /* Once the link effect finishes, state 22 goes directly to 27, not 23. With no link, closing the
         * missing-link message leads to fade-out instead. */
        if (fclCmbEffIsBusy(work->effectTask) == 0) {
            work->state = FCL_SPREAD_STATE_LEVEL_UP_MESSAGE;
        }
        break;
    case FCL_SPREAD_STATE_EXP_RECEIVED_MESSAGE:
        nmMesWindowSetCurrentString(0, fclCombineGetSocialLinkName(datFindSocialLinkByArcana(gPersonaTable[work->resultPersona.id].arcana)));
        nmMesWindowSetCurrentString(1, gDatPersonaNames[work->resultPersona.id].text);
        sprintf(text, sFclFusionExpFormat, work->bonusExp);
        nmMesWindowSetCurrentString(2, text);
        nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_EXP_RECEIVED);
        work->state = FCL_SPREAD_STATE_EXP_RECEIVED_MESSAGE_WAIT;
        /* fall through */
    case FCL_SPREAD_STATE_EXP_RECEIVED_MESSAGE_WAIT: {
        u32 newExp;
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            newExp = work->bonusExp + datPersonaGetExp(&work->resultPersona);
            if (newExp >= datPersonaGetExpForNextLevel(&work->resultPersona)) {
                work->state = FCL_SPREAD_STATE_LEVEL_UP_MESSAGE;
            } else {
                work->state = FCL_SPREAD_STATE_FADE_OUT;
            }
        }
        break;
    }
    case FCL_SPREAD_STATE_LINK_MISSING_MESSAGE:
        nmMesWindowSetCurrentString(0, gDatArcanaNames[gPersonaTable[work->resultPersona.id].arcana].text);
        nmMesWindowSetCurrentString(1, gDatPersonaNames[work->resultPersona.id].text);
        nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_LINK_NOT_ESTABLISHED);
        work->state = FCL_SPREAD_STATE_LINK_MISSING_MESSAGE_WAIT;
        /* fall through */
    case FCL_SPREAD_STATE_LINK_MISSING_MESSAGE_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = FCL_SPREAD_STATE_FADE_OUT;
        }
        break;
    case FCL_SPREAD_STATE_LEVEL_UP_MESSAGE:
        nmMesWindowSetCurrentString(0, gDatPersonaNames[work->resultPersona.id].text);
        nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_ABOUT_TO_LEVEL_UP);
        work->state = FCL_SPREAD_STATE_LEVEL_UP_MESSAGE_WAIT;
        /* fall through */
    /* Play the level-up scene and apply its experience gain. */
    case FCL_SPREAD_STATE_LEVEL_UP_MESSAGE_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            fclDestroyMessage();
            work->state = FCL_SPREAD_STATE_EXP_ANIM_START;
            work->brpBaseRequest = bank->brpBaseRequest;
            work->brpBaseData = bank->brpBaseData;
            brpCreatePersonaGrowTasks();
            brpRootLoadResources(work->brpBaseData);
            brpRootSetupPersonaDisplay(bank->personaPanel, work->resultPersona.id);
            levelUpShade = sFclLevelUpShade;
            psModelFadeColor(fclCmbEffGetModelTask(work->effectTask), &levelUpShade, 5);
            work->initialBonusExp = work->bonusExp;
            psStatusSetStateON(bank->personaPanel, PS_STATUS_FADE_IN);
            psStatusSetLabelMode(bank->personaPanel, 0);
        }
        break;
    case FCL_SPREAD_STATE_EXP_ANIM_START: {
        DatPersonaWork *persona;
        s32 previousExp;
        u32 nextLevelExp;
        s32 targetExp;
        s32 expStep;
        /* EXP processing looks up stock again by result ID. This does not prove the earlier commit succeeded. */
        work->state = FCL_SPREAD_STATE_EXP_ANIM;
        persona = datPersonaGetHeroPersonaById(work->resultPersona.id);
        previousExp = datPersonaGetExp(persona);
        nextLevelExp = datPersonaGetExpForNextLevel(persona);
        work->initialExp = previousExp;
        targetExp = previousExp + work->bonusExp;
        if ((s32)nextLevelExp < targetExp) {
            work->targetExp = nextLevelExp;
        } else {
            work->targetExp = targetExp;
        }
        /* Each segment ends at most at the next level. Apply the remainder when it fits or on the last tick;
         * physical or virtual Cross forces that tick. */
        expStep = (work->targetExp - work->initialExp) / FCL_EXP_SEGMENT_TICKS;
        work->expStep = expStep;
        if (expStep < FCL_EXP_MIN_STEP) {
            work->expStep = FCL_EXP_MIN_STEP;
        }
        work->expFrame = 0;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_FUSION_EXP_START);
        /* fall through */
    }
    case FCL_SPREAD_STATE_EXP_ANIM: {
        DatPersonaWork *persona;
        s32 gain, step;
        s32 remaining;
        work->expFrame++;
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) ||
            (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS)) {
            work->expFrame = FCL_EXP_SEGMENT_TICKS;
        }
        bank->flags |= FCL_COMBINE_MAIN_LEVELUP_ACTIVE;
        persona = datPersonaGetHeroPersonaById(work->resultPersona.id);
        remaining = work->targetExp - datPersonaGetExp(persona);
        step = work->expStep;
        if (step >= remaining || work->expFrame == FCL_EXP_SEGMENT_TICKS) {
            gain = remaining;
        } else {
            gain = step;
        }
        datPersonaAddExp(persona, gain);
        work->bonusExp -= gain;
        memset(&preview, 0, sizeof(preview));
        memcpy(&preview.persona, persona, sizeof(preview.persona));
        preview.bonusExperience = 0;
        psStatusSetPreview(bank->personaPanel, persona, &preview);
        if (datPersonaCanLevelUp(persona) != 0) {
            H_Snd_StopSeCue(HSND_BANK_COMMON_SE, 0);
            levelUpScene.param.unitId = 1;
            levelUpScene.param.personaId = work->resultPersona.id;
            levelUpScene.personaPanel = bank->personaPanel;
            psStatusSetStateON(levelUpScene.personaPanel, PS_STATUS_FADE_IN);
            psStatusSetLabelMode(bank->personaPanel, 0);
            psStatusSetFadeInFrames(bank->personaPanel, 0);
            psStatusSetFadeOutFrames(bank->personaPanel, 0);
            brpRootStart(&levelUpScene.param);
            work->state = FCL_SPREAD_STATE_LEVEL_UP_SCENE;
        } else if (work->bonusExp == 0) {
            H_Snd_StopSeCue(HSND_BANK_COMMON_SE, 0);
            psStatusSetFadeInFrames(bank->personaPanel, 5);
            psStatusSetFadeOutFrames(bank->personaPanel, 5);
            brpRootDestroy();
            work->brpBaseRequest = NULL;
            work->state = FCL_SPREAD_STATE_FADE_OUT;
            nmMesWindowOpenCurrent(bank->message);
            psStatusSetStateON(bank->personaPanel, PS_STATUS_FADE_OUT);
            bank->flags &= ~FCL_COMBINE_MAIN_LEVELUP_ACTIVE;
        }
        break;
    }
    case FCL_SPREAD_STATE_LEVEL_UP_SCENE:
        if (brpRootIsGrowSequenceRunning() == 0) {
            work->state = FCL_SPREAD_STATE_EXP_ANIM_START;
        }
        break;
    /* Restore the result scene and dismiss the effect. */
    case FCL_SPREAD_STATE_FADE_OUT:
        work->state = FCL_SPREAD_STATE_FADE_IN;
        H_Fade_FadeOut();
        H_Fade_SetCustomColor(0xFF, 0xFF, 0xFF);
        H_Fade_SetType(HFADE_CUSTOM);
        H_Fade_SetDuration(0xA);
        /* fall through */
    case FCL_SPREAD_STATE_FADE_IN:
        if (H_Fade_IsFadeOutDone() != 0) {
            H_Fade_FadeIn();
            H_Fade_SetCustomColor(0xFF, 0xFF, 0xFF);
            H_Fade_SetType(HFADE_CUSTOM);
            H_Fade_SetDuration(0x1E);
            work->state = FCL_SPREAD_STATE_EFFECT_REVEAL_START;
        }
        break;
    case FCL_SPREAD_STATE_EFFECT_REVEAL_START:
        work->state = FCL_SPREAD_STATE_EFFECT_REVEAL_WAIT;
        fclCmbEffQueueScript(work->effectTask, 4);
        /* fall through */
    case FCL_SPREAD_STATE_EFFECT_REVEAL_WAIT:
        if (fclCmbEffIsBusy(work->effectTask) == 0) {
            work->state = FCL_SPREAD_STATE_EMERGED_MESSAGE;
        }
        break;
    case FCL_SPREAD_STATE_EMERGED_MESSAGE:
        work->state = FCL_SPREAD_STATE_EMERGED_MESSAGE_WAIT;
        sprintf(text, sFclFusionNameFormat, gDatPersonaNames[work->resultPersona.id].text);
        nmMesWindowSetCurrentString(0, text);
        nmMesWindowRequestCurrentMessage(FCL_COMBINE_MSG_PERSONA_EMERGED);
        /* fall through */
    case FCL_SPREAD_STATE_EMERGED_MESSAGE_WAIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            work->state = FCL_SPREAD_STATE_EFFECT_END_START;
        }
        break;
    case FCL_SPREAD_STATE_EFFECT_END_START:
        work->state = FCL_SPREAD_STATE_EFFECT_END_WAIT;
        fclCmbEffQueueScript(work->effectTask, 5);
        /* fall through */
    case FCL_SPREAD_STATE_EFFECT_END_WAIT:
        if (fclCmbEffIsBusy(work->effectTask) == 0) {
            work->state = FCL_SPREAD_STATE_END;
            {
                FclCombineMain *owner = nmSeqGetExtra(gFclCombineContext);
                owner->selectedSpreadEntry = 0;
            }
        }
        break;
    }
    return NULL;
}

// FUN_003d4c80
s32 fclCombineSpreadNodeDraw(NmContext* ctx, NmNode* node)
{
    FclCombineSpreadWork* work;

    nmSeqGetExtra(ctx);
    work = (FclCombineSpreadWork*)nmSeqNodeGetWork(node);
    fclCombineListDraw(work->deck);
    return 0;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_003d4cd0
void fclCombineBuildEffectSummary(FclCombineSpreadWork* work, FclCombineSummary* out)
{
    s32 i;
    u16* slot;

    K_ASSERT(out != 0, 0x82f);
    memset(out, 0, 0x18);
    if ((work->flags & FCL_SESSION_ACCIDENT) != 0) {
        out->flags |= 1;
    }
    out->spread = (s16)work->spread;
    out->resultPersonaId = work->deck->fusion.persona.id;
    for (i = 0; i < work->deck->ingredientCount; i++) {
        K_ASSERT(work->deck->picked[i] != 0, 0x836);
        slot = &out->ingredientIds[i];
        *slot = work->deck->picked[i]->id;
    }
}

// FUN_003d4de0
NmNode* fclCombineHelpNodeStart(FclCombineMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclCombineHelpNodeDesc;
    node = nmSeqCreateNode(gFclCombineContext, FCL_NODE_HELP, &desc, 0, 2);
    if (owner != 0) {
        owner->nodes[FCL_NODE_HELP - 1] = node;
    }
    fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), FCL_FUSION_PRESET_HELP, FCL_PANEL_ENTER);
    return node;
}

// FUN_003d4e90
s32 fclCombineHelpNodeTakeResult(FclCombineMain* owner)
{
    NmNode* task;
    s32* work;

    task = owner->nodes[FCL_NODE_HELP - 1];
    if (task == 0 || task->obj == 0) {
        return -1;
    }
    if ((nmNodeObject(task)->flags & NM_OBJECT_FINISHED) != 0) {
        work = (s32*)nmSeqNodeGetWork(task);
        owner->nodes[FCL_NODE_HELP - 1] = 0;
        fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), FCL_FUSION_PRESET_HELP, FCL_PANEL_EXIT);
        return *work;
    }
    return -1;
}

// FUN_003d4f30
s32 fclCombineHelpNodeInit(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    nmSeqGetExtra(ctx);
    work = (FclResultNodeWork*)nmSeqNodeGetWork(node);
    work->task = fclRowMenuCreate(FCL_ROW_MENU_VELVET_TOPICS);
    work->flags = 1;
    return 0;
}

// FUN_003d4f90
s32 fclCombineHelpNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    work = (FclResultNodeWork*)nmSeqNodeGetWork(node);
    fclRowMenuDestroy(work->task);
    fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), 0, FCL_PANEL_EXIT);
    return 0;
}

/* HELP node step (Igor's TALK menu): hides the field, shows the topic list, plays the chosen topic's message pages and
 * returns to the list; cancel ends the node. */
// FUN_003D4FF0
NmCallback fclCombineHelpNodeUpdate(NmContext *context, NmNode *node)
{
    FclCombineMain *bank = nmSeqGetExtra(context);
    FclResultNodeWork *work = nmSeqNodeGetWork(node);
    FclRowMenu *task = work->task;
    NmContext *owner = task->task;

    if (fclRowMenuUpdate(task) == 3) {
        return nmStepDone;
    }
    if (nmCmdListGetMovedDown(owner) != 0 || nmCmdListGetMovedUp(owner) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(owner) != 0 || nmCmdListWasPagedUp(owner) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    switch (work->flags) {
    case 0:
        break;
    case FCL_HELP_ENTER:
        fclCombineSetFieldVisible(1);
        printf(sFclFieldVisibleFormat, sFclFieldVisibleFile, 0x22);
        printf(sFclFieldVisibleText);
        H_Dbprt_FmtLog(sFclFieldVisibleLog);
        work->flags = 0;
        fclCombinePlayScreenPanel(bank, 1, FCL_PANEL_EXIT);
        break;
    case 1:
        work->flags = 3;
        fclCombineSetFieldVisible(0);
        printf(sFclFieldHiddenFormat, sFclFieldHiddenFile, 0x2a);
        printf(sFclFieldHiddenText);
        H_Dbprt_FmtLog(sFclFieldHiddenLog);
        /* fall through */
    case FCL_HELP_WAIT_MENU:
        if (fclPanelStreamIsSettled(work->task->result) == 0) {
            break;
        }
        fclCombinePlayScreenPanel(bank, 1, FCL_PANEL_ENTER);
        work->flags = 4;
        nmCmdListUnlockInput(owner);
        /* fall through */
    case FCL_HELP_SELECT:
        if (nmCmdListGetConfirmed(owner) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            nmCmdListLockInput(owner);
            work->flags = 5;
            fclCombinePlayScreenPanel(bank, 1, FCL_PANEL_EXIT);
            fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), FCL_FUSION_PRESET_HELP, FCL_PANEL_EXIT);
            fclRowMenuPlayTopicSelectedPanels(work->task);
        } else if (nmCmdListIsCancelled(owner) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(owner);
            work->flags = 2;
            fclRowMenuPlayHelpLeavePanels(work->task);
        }
        break;
    case FCL_HELP_WAIT_TOPIC: {
        FclShopGatedNode *selected;
        if (fclPanelStreamIsSettled(work->task->result) == 0) {
            break;
        }
        work->flags = 6;
        selected = ((FclShopListMeta *)owner->list.cursor->obj)->data;
        nmMesWindowRequestCurrentMessage(selected->row->messageId);
        /* fall through */
    }
    case FCL_HELP_WAIT_MESSAGE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->flags = 3;
            fclCombinePlayScreenPanel(nmSeqGetExtra(gFclCombineContext), FCL_FUSION_PRESET_HELP, FCL_PANEL_ENTER);
            fclRowMenuPlayTopicDonePanels(work->task);
        }
        break;
    }
    return NULL;
}

// FUN_003d53e0
s32 fclCombineHelpNodeDraw(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    work = (FclResultNodeWork*)nmSeqNodeGetWork(node);
    fclRowMenuDraw(work->task);
    return 0;
}


/* The title menu timelines of the shops, in retail's order: per shop the row definitions, the event list of each track and the
 * track table; sFclShopBgLayouts (indexed by the shop's mode) ties them together. Modes 5 to 8 use the accessory timeline. */
static FclShopBgLayerDef sFclShopBgDefsAccessory[13] = // 006afc90
{
    { fclShopBgAdvanceAccessoryDiscQuadrants, fclShopBgDrawAccessoryDiscQuadrants, 28, 0, 0, 0, 0 },
    { fclShopBgAdvanceAccessoryDiscQuadrants, fclShopBgDrawAccessoryDiscQuadrants, 28, 0, 0, 0, 0 },
    { fclShopBgAdvanceAccessoryDiscQuadrants, fclShopBgDrawAccessoryDiscQuadrants, 28, 0, 0, 0, 0 },
    { fclShopBgAdvanceAccessoryBeadedRing, fclShopBgDrawAccessoryBeadedRing, 20, 0, 0, 2, 0 },
    { fclShopBgAdvanceAccessoryBeadedRing, fclShopBgDrawAccessoryBeadedRing, 20, 0, 0, 2, 0 },
    { fclShopBgAdvanceAccessoryLogo, fclShopBgDrawAccessoryLogo, 64, 0, 0, 3, 0 },
    { fclShopBgAdvanceMoneySync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceSubtitleSync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceScrollStrip, fclShopBgDrawScrollStrip, 48, 0, 0, 3, 0 },
    { fclShopBgAdvanceNodeRelease, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/accessory/anm/if_s_acc01.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/accessory/anm/if_s_acc02.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/accessory/anm/if_s_acc03.anm" },
};
static FclShopBgEvent sFclShopBgEventsAccessoryTrack0[7] = // 006afe00
{
    { 0, 10, 1 },
    { 7, 3, 1 },
    { 8, 0, 5 },
    { 0, 5, 1 },
    { 0, 6, 3 },
    { 0, 7, 5 },
    { 1, 9, 5 },
};
static FclShopBgEvent sFclShopBgEventsAccessoryTrack1[6] = // 006afe40
{
    { 0, 10, 4 },
    { 0, 3, 4 },
    { 0, 0, 4 },
    { 0, 5, 4 },
    { 0, 6, 4 },
    { 0, 7, 10 },
};
static FclShopBgEvent sFclShopBgEventsAccessoryTrack2[12] = // 006afe70
{
    { 0, 10, 36 },
    { 0, 11, 1 },
    { 0, 3, 2 },
    { 0, 4, 5 },
    { 0, 0, 4 },
    { 6, 1, 6 },
    { 0, 5, 4 },
    { 0, 6, 5 },
    { 0, 7, 10 },
    { 6, 7, 6 },
    { 0, 9, 6 },
    { 0, 8, 1 },
};
static FclShopBgEvent sFclShopBgEventsAccessoryTrack4[12] = // 006afed0
{
    { 0, 10, 3 },
    { 0, 11, 4 },
    { 0, 3, 1 },
    { 0, 4, 2 },
    { 8, 0, 5 },
    { 0, 1, 4 },
    { 0, 5, 1 },
    { 0, 6, 6 },
    { 0, 7, 11 },
    { 8, 7, 5 },
    { 0, 9, 5 },
    { 0, 8, 4 },
};
static FclShopBgEvent sFclShopBgEventsAccessoryTrack3[11] = // 006aff30
{
    { 0, 10, 36 },
    { 0, 12, 1 },
    { 0, 3, 2 },
    { 0, 4, 6 },
    { 0, 0, 4 },
    { 8, 2, 7 },
    { 0, 5, 4 },
    { 0, 6, 5 },
    { 0, 7, 10 },
    { 8, 7, 7 },
    { 0, 9, 7 },
};
static FclShopBgEvent sFclShopBgEventsAccessoryTrack5[11] = // 006aff90
{
    { 0, 10, 3 },
    { 0, 12, 4 },
    { 0, 3, 1 },
    { 0, 4, 2 },
    { 8, 0, 5 },
    { 0, 2, 4 },
    { 0, 5, 1 },
    { 0, 6, 6 },
    { 0, 7, 12 },
    { 8, 7, 5 },
    { 0, 9, 5 },
};
static FclShopBgTrack sFclShopBgTracksAccessory[6] = // 006afff0
{
    { sFclShopBgEventsAccessoryTrack0, 7 },
    { sFclShopBgEventsAccessoryTrack1, 6 },
    { sFclShopBgEventsAccessoryTrack2, 12 },
    { sFclShopBgEventsAccessoryTrack3, 11 },
    { sFclShopBgEventsAccessoryTrack4, 12 },
    { sFclShopBgEventsAccessoryTrack5, 11 },
};
static FclShopBgLayerDef sFclShopBgDefsWeapon[10] = // 006b0130
{
    { fclShopBgAdvanceWeaponNameTiles, fclShopBgDrawWeaponNameTiles, 84, 0, 0, 3, 0 },
    { fclShopBgAdvanceWeaponBadges, fclShopBgDrawWeaponBadges, 104, 0, 0, 2, 0 },
    { fclShopBgAdvanceMoneySync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceSubtitleSync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceScrollStrip, fclShopBgDrawScrollStrip, 48, 0, 0, 2, 0 },
    { fclShopBgAdvanceNodeRelease, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/weapon/anm/if_s_pol_01.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/weapon/anm/if_s_pol_02.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/weapon/anm/if_s_pol_03.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/weapon/anm/if_s_pol_04.anm" },
};
static FclShopBgEvent sFclShopBgEventsWeaponTrack0[7] = // 006b0250
{
    { 5, 0, 1 },
    { 5, 1, 5 },
    { 0, 6, 1 },
    { 0, 7, 1 },
    { 0, 2, 3 },
    { 0, 3, 5 },
    { 1, 5, 5 },
};
static FclShopBgEvent sFclShopBgEventsWeaponTrack1[6] = // 006b0290
{
    { 0, 0, 4 },
    { 0, 1, 10 },
    { 0, 6, 4 },
    { 0, 7, 4 },
    { 0, 2, 4 },
    { 0, 3, 10 },
};
static FclShopBgEvent sFclShopBgEventsWeaponTrack2[11] = // 006b02c0
{
    { 0, 0, 4 },
    { 0, 1, 10 },
    { 5, 1, 6 },
    { 0, 6, 4 },
    { 0, 7, 36 },
    { 0, 8, 1 },
    { 0, 2, 5 },
    { 0, 3, 10 },
    { 6, 3, 6 },
    { 0, 5, 6 },
    { 0, 4, 1 },
};
static FclShopBgEvent sFclShopBgEventsWeaponTrack4[11] = // 006b0320
{
    { 5, 0, 1 },
    { 5, 1, 5 },
    { 0, 1, 11 },
    { 0, 6, 1 },
    { 0, 7, 3 },
    { 0, 8, 4 },
    { 0, 2, 6 },
    { 0, 3, 11 },
    { 8, 3, 5 },
    { 0, 5, 5 },
    { 0, 4, 4 },
};
static FclShopBgEvent sFclShopBgEventsWeaponTrack3[10] = // 006b0380
{
    { 0, 0, 4 },
    { 0, 1, 10 },
    { 5, 1, 7 },
    { 0, 6, 4 },
    { 0, 7, 36 },
    { 0, 9, 1 },
    { 0, 2, 5 },
    { 0, 3, 10 },
    { 8, 3, 7 },
    { 0, 5, 7 },
};
static FclShopBgEvent sFclShopBgEventsWeaponTrack5[10] = // 006b03d0
{
    { 5, 0, 1 },
    { 5, 1, 5 },
    { 0, 1, 12 },
    { 0, 6, 1 },
    { 0, 7, 3 },
    { 0, 9, 4 },
    { 0, 2, 6 },
    { 0, 3, 12 },
    { 8, 3, 5 },
    { 0, 5, 5 },
};
static FclShopBgTrack sFclShopBgTracksWeapon[6] = // 006b0420
{
    { sFclShopBgEventsWeaponTrack0, 7 },
    { sFclShopBgEventsWeaponTrack1, 6 },
    { sFclShopBgEventsWeaponTrack2, 11 },
    { sFclShopBgEventsWeaponTrack3, 10 },
    { sFclShopBgEventsWeaponTrack4, 11 },
    { sFclShopBgEventsWeaponTrack5, 10 },
};
static FclShopBgLayerDef sFclShopBgDefsDrugstore[13] = // 006b06d0
{
    { fclShopBgAdvanceDrugstoreLayer, fclShopBgDrawDrugstoreLayer, 64, 0, 0, 3, 0 },
    { fclShopBgAdvanceMoneySync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceSubtitleSync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceScrollStrip, fclShopBgDrawScrollStrip, 48, 0, 0, 3, 0 },
    { fclShopBgAdvanceNodeRelease, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 3, fclShopBgSetupMaestroRow, 1, "facility/drugstore/anm/i_s_drk06.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 9, fclShopBgSetupMaestroRow, 1, "facility/drugstore/anm/i_s_drk01.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 3, fclShopBgSetupMaestroRow, 1, "facility/drugstore/anm/i_s_drk07.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 9, fclShopBgSetupMaestroRow, 1, "facility/drugstore/anm/i_s_drk03.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/drugstore/anm/i_s_drk02.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 3, fclShopBgSetupMaestroRow, 1, "facility/drugstore/anm/i_s_drk08.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 9, fclShopBgSetupMaestroRow, 1, "facility/drugstore/anm/i_s_drk05.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/drugstore/anm/i_s_drk04.anm" },
};
static FclShopBgEvent sFclShopBgEventsDrugstoreTrack0[6] = // 006b0840
{
    { 0, 0, 1 },
    { 0, 6, 1 },
    { 19, 5, 1 },
    { 0, 1, 3 },
    { 0, 2, 5 },
    { 1, 4, 5 },
};
static FclShopBgEvent sFclShopBgEventsDrugstoreTrack1[4] = // 006b0870
{
    { 0, 0, 4 },
    { 0, 5, 4 },
    { 0, 1, 4 },
    { 0, 2, 10 },
};
/* BG event = {frame, row, operation}. The manager passes the event as the layer message, so operation (+6)
 * is the same s16 as FclShopBgMessage.type. Row 4 is BG list node 5, the node-release layer: operation 6
 * calls fclShopBuyNodeResume(0), clearing mask 2 in BUY work flags to enable update and draw. Track 0's
 * {1, 4, 5} does the same for ROOT. Layer flags are separate: on a NULL tick, return 0 means still
 * animating, 1 clears mask 2 and 2 clears mask 1 (inactive). */
static FclShopBgEvent sFclShopBgEventsDrugstoreTrack2[10] = // 006b0890
{
    { 0, 0, 4 },
    { 2, 5, 4 },
    { 0, 9, 1 },
    { 2, 8, 1 },
    { 20, 7, 1 },
    { 0, 1, 5 },
    { 0, 2, 10 },
    { 6, 2, 6 },
    { 0, 4, 6 },
    { 0, 3, 1 },
};
static FclShopBgEvent sFclShopBgEventsDrugstoreTrack4[10] = // 006b08e0
{
    { 0, 0, 1 },
    { 0, 6, 1 },
    { 19, 5, 1 },
    { 0, 9, 4 },
    { 0, 7, 4 },
    { 0, 1, 6 },
    { 0, 2, 11 },
    { 8, 2, 5 },
    { 0, 4, 5 },
    { 0, 3, 4 },
};
static FclShopBgEvent sFclShopBgEventsDrugstoreTrack3[9] = // 006b0930
{
    { 0, 0, 4 },
    { 0, 5, 4 },
    { 0, 12, 1 },
    { 2, 11, 1 },
    { 17, 10, 1 },
    { 0, 1, 5 },
    { 0, 2, 10 },
    { 8, 2, 7 },
    { 0, 4, 7 },
};
static FclShopBgEvent sFclShopBgEventsDrugstoreTrack5[9] = // 006b0980
{
    { 0, 0, 1 },
    { 0, 6, 1 },
    { 19, 5, 1 },
    { 0, 12, 4 },
    { 0, 10, 4 },
    { 0, 1, 6 },
    { 0, 2, 12 },
    { 8, 2, 5 },
    { 0, 4, 5 },
};
static FclShopBgTrack sFclShopBgTracksDrugstore[6] = // 006b09d0
{
    { sFclShopBgEventsDrugstoreTrack0, 6 },
    { sFclShopBgEventsDrugstoreTrack1, 4 },
    { sFclShopBgEventsDrugstoreTrack2, 10 },
    { sFclShopBgEventsDrugstoreTrack3, 9 },
    { sFclShopBgEventsDrugstoreTrack4, 10 },
    { sFclShopBgEventsDrugstoreTrack5, 9 },
};
static FclShopBgLayerDef sFclShopBgDefsCompany[8] = // 006b0ed0
{
    { fclShopBgAdvanceSchoolStoreSpinTiles, fclShopBgDrawSchoolStoreSpinTiles, 128, 0, 0, 3, 0 },
    { fclShopBgAdvanceSchoolStoreSpinTiles, fclShopBgDrawSchoolStoreSpinTiles, 128, 0, 0, 3, 0 },
    { fclShopBgAdvanceSchoolStoreKanji, fclShopBgDrawSchoolStoreKanji, 52, 0, 0, 3, 0 },
    { fclShopBgAdvanceMoneySync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceSubtitleSync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceNodeRelease, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/company/anm/if_s_kou01.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/company/anm/if_s_kou02.anm" },
};
static FclShopBgEvent sFclShopBgEventsCompanyTrack0[6] = // 006b0fb0
{
    { 0, 2, 1 },
    { 0, 6, 1 },
    { 0, 0, 1 },
    { 0, 3, 3 },
    { 0, 4, 5 },
    { 1, 5, 5 },
};
static FclShopBgEvent sFclShopBgEventsCompanyTrack1[5] = // 006b0fe0
{
    { 0, 2, 4 },
    { 0, 6, 4 },
    { 0, 0, 4 },
    { 0, 3, 4 },
    { 0, 4, 10 },
};
static FclShopBgEvent sFclShopBgEventsCompanyTrack2[9] = // 006b1010
{
    { 0, 2, 4 },
    { 0, 6, 36 },
    { 0, 7, 1 },
    { 0, 0, 4 },
    { 0, 1, 5 },
    { 0, 3, 5 },
    { 0, 4, 10 },
    { 6, 4, 6 },
    { 0, 5, 6 },
};
static FclShopBgEvent sFclShopBgEventsCompanyTrack4[9] = // 006b1060
{
    { 0, 2, 1 },
    { 0, 6, 1 },
    { 0, 7, 4 },
    { 0, 0, 1 },
    { 0, 1, 10 },
    { 0, 3, 6 },
    { 0, 4, 11 },
    { 8, 4, 5 },
    { 0, 5, 5 },
};
static FclShopBgTrack sFclShopBgTracksCompany[5] = // 006b10b0
{
    { sFclShopBgEventsCompanyTrack0, 6 },
    { sFclShopBgEventsCompanyTrack1, 5 },
    { sFclShopBgEventsCompanyTrack2, 9 },
    { 0, 0 },
    { sFclShopBgEventsCompanyTrack4, 9 },
};
static FclShopBgLayerDef sFclShopBgDefsAntique[13] = // 006b18b0
{
    { fclShopBgAdvanceAntiqueBackdropGroups, fclShopBgDrawAntiqueBackdropGroups, 156, 0, 0, 0, 0 },
    { fclShopBgAdvanceAntiqueBackdropGroups, fclShopBgDrawAntiqueBackdropGroups, 156, 0, 0, 0, 0 },
    { fclShopBgAdvanceAntiqueBackdropGroups, fclShopBgDrawAntiqueBackdropGroups, 156, 0, 0, 0, 0 },
    { fclShopBgAdvanceAntiqueSubmenuDecorations, fclShopBgDrawAntiqueSubmenuDecorations, 156, 0, 0, 3, 0 },
    { fclShopBgAdvanceAntiqueSubmenuDecorations, fclShopBgDrawAntiqueSubmenuDecorations, 156, 0, 0, 3, 0 },
    { fclShopBgAdvanceMoneySync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceSubtitleSync, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceNodeRelease, 0, 0, 0, 0, 3, 0 },
    { fclShopBgAdvanceAntiqueSpin, fclShopBgDrawAntiqueSpin, 12, 0, 0, 4, 0 },
    { fclShopBgAdvanceAntiqueTitleGlyphs, fclShopBgDrawAntiqueTitleGlyphs, 40, 0, 0, 3, 0 },
    { fclShopBgAdvanceAntiqueComparison, fclShopBgDrawAntiqueComparison, 216, 0, 0, 2, 0 },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/antique/anm/if_s_kot_01.anm" },
    { fclShopBgAdvanceMaestroRow, fclShopBgDrawNone, 16, 0, fclShopBgSetupMaestroRow, 1, "facility/antique/anm/if_s_kot_02.anm" },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack0[6] = // 006b1a20
{
    { 0, 9, 1 },
    { 5, 11, 1 },
    { 9, 0, 5 },
    { 5, 5, 3 },
    { 5, 6, 5 },
    { 5, 7, 5 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack1[6] = // 006b1a50
{
    { 0, 9, 4 },
    { 0, 11, 36 },
    { 0, 12, 1 },
    { 0, 0, 10 },
    { 0, 5, 4 },
    { 0, 6, 10 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack2[11] = // 006b1a80
{
    { 7, 8, 5 },
    { 0, 9, 4 },
    { 0, 11, 36 },
    { 0, 12, 1 },
    { 8, 3, 29 },
    { 0, 0, 10 },
    { 9, 1, 9 },
    { 0, 5, 5 },
    { 0, 6, 10 },
    { 10, 6, 6 },
    { 5, 7, 6 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack4[10] = // 006b1ae0
{
    { 0, 8, 10 },
    { 0, 9, 1 },
    { 5, 11, 1 },
    { 0, 3, 30 },
    { 9, 0, 5 },
    { 0, 1, 14 },
    { 0, 5, 6 },
    { 0, 6, 11 },
    { 5, 6, 5 },
    { 5, 7, 5 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack6[10] = // 006b1b30
{
    { 7, 8, 5 },
    { 0, 9, 4 },
    { 0, 11, 36 },
    { 0, 12, 1 },
    { 8, 3, 31 },
    { 0, 0, 10 },
    { 9, 1, 7 },
    { 0, 6, 10 },
    { 10, 6, 15 },
    { 5, 7, 9 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack7[10] = // 006b1b80
{
    { 7, 8, 5 },
    { 0, 9, 4 },
    { 0, 11, 36 },
    { 0, 12, 1 },
    { 8, 3, 33 },
    { 0, 0, 10 },
    { 9, 1, 7 },
    { 0, 6, 10 },
    { 10, 6, 17 },
    { 5, 7, 9 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack8[9] = // 006b1bd0
{
    { 0, 8, 10 },
    { 0, 9, 1 },
    { 5, 11, 1 },
    { 0, 3, 32 },
    { 9, 0, 5 },
    { 0, 1, 12 },
    { 0, 6, 16 },
    { 5, 6, 5 },
    { 5, 7, 5 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack9[9] = // 006b1c20
{
    { 0, 8, 10 },
    { 0, 9, 1 },
    { 5, 11, 1 },
    { 0, 3, 34 },
    { 9, 0, 5 },
    { 0, 1, 12 },
    { 0, 6, 18 },
    { 5, 6, 5 },
    { 5, 7, 5 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack10[11] = // 006b1c70
{
    { 7, 8, 5 },
    { 0, 9, 4 },
    { 0, 11, 36 },
    { 0, 12, 1 },
    { 8, 3, 23 },
    { 0, 0, 10 },
    { 9, 1, 6 },
    { 0, 5, 4 },
    { 0, 6, 10 },
    { 5, 6, 19 },
    { 5, 7, 8 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack11[6] = // 006b1cd0
{
    { 0, 8, 10 },
    { 8, 8, 5 },
    { 0, 3, 24 },
    { 5, 4, 25 },
    { 0, 6, 20 },
    { 10, 6, 21 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack12[8] = // 006b1d00
{
    { 0, 8, 10 },
    { 15, 8, 5 },
    { 0, 4, 26 },
    { 10, 3, 27 },
    { 10, 2, 8 },
    { 0, 1, 11 },
    { 10, 10, 1 },
    { 0, 6, 22 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack13[10] = // 006b1d40
{
    { 0, 8, 10 },
    { 0, 9, 1 },
    { 5, 11, 1 },
    { 0, 3, 24 },
    { 9, 0, 5 },
    { 0, 1, 11 },
    { 0, 6, 20 },
    { 5, 5, 3 },
    { 5, 6, 5 },
    { 5, 7, 5 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack14[6] = // 006b1d90
{
    { 0, 8, 10 },
    { 8, 8, 5 },
    { 5, 3, 23 },
    { 0, 4, 26 },
    { 0, 6, 22 },
    { 10, 6, 19 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack15[8] = // 006b1dc0
{
    { 0, 8, 10 },
    { 8, 8, 5 },
    { 0, 3, 28 },
    { 5, 4, 25 },
    { 0, 2, 13 },
    { 0, 1, 6 },
    { 0, 10, 4 },
    { 10, 6, 21 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack16[10] = // 006b1e00
{
    { 0, 9, 1 },
    { 5, 11, 1 },
    { 0, 8, 10 },
    { 0, 3, 28 },
    { 9, 0, 5 },
    { 0, 2, 13 },
    { 0, 10, 4 },
    { 5, 5, 3 },
    { 5, 6, 5 },
    { 5, 7, 5 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack17[4] = // 006b1e50
{
    { 0, 8, 10 },
    { 0, 1, 11 },
    { 0, 4, 26 },
    { 0, 6, 22 },
};
static FclShopBgEvent sFclShopBgEventsAntiqueTrack18[4] = // 006b1e70
{
    { 10, 8, 5 },
    { 0, 1, 6 },
    { 0, 4, 25 },
    { 8, 6, 21 },
};
static FclShopBgTrack sFclShopBgTracksAntique[19] = // 006b1e90
{
    { sFclShopBgEventsAntiqueTrack0, 6 },
    { sFclShopBgEventsAntiqueTrack1, 6 },
    { sFclShopBgEventsAntiqueTrack2, 11 },
    { 0, 0 },
    { sFclShopBgEventsAntiqueTrack4, 10 },
    { 0, 0 },
    { sFclShopBgEventsAntiqueTrack6, 10 },
    { sFclShopBgEventsAntiqueTrack7, 10 },
    { sFclShopBgEventsAntiqueTrack8, 9 },
    { sFclShopBgEventsAntiqueTrack9, 9 },
    { sFclShopBgEventsAntiqueTrack10, 11 },
    { sFclShopBgEventsAntiqueTrack11, 6 },
    { sFclShopBgEventsAntiqueTrack12, 8 },
    { sFclShopBgEventsAntiqueTrack13, 10 },
    { sFclShopBgEventsAntiqueTrack14, 6 },
    { sFclShopBgEventsAntiqueTrack15, 8 },
    { sFclShopBgEventsAntiqueTrack16, 10 },
    { sFclShopBgEventsAntiqueTrack17, 4 },
    { sFclShopBgEventsAntiqueTrack18, 4 },
};
static FclShopBgLayout sFclShopBgLayouts[9] = // 006b1f30
{
    { sFclShopBgTracksWeapon, 6, sFclShopBgDefsWeapon, 10 },
    { sFclShopBgTracksAccessory, 6, sFclShopBgDefsAccessory, 13 },
    { sFclShopBgTracksDrugstore, 6, sFclShopBgDefsDrugstore, 13 },
    { sFclShopBgTracksCompany, 5, sFclShopBgDefsCompany, 8 },
    { sFclShopBgTracksAntique, 19, sFclShopBgDefsAntique, 13 },
    { sFclShopBgTracksAccessory, 6, sFclShopBgDefsAccessory, 13 },
    { sFclShopBgTracksAccessory, 6, sFclShopBgDefsAccessory, 13 },
    { sFclShopBgTracksAccessory, 6, sFclShopBgDefsAccessory, 13 },
    { sFclShopBgTracksAccessory, 6, sFclShopBgDefsAccessory, 13 },
};

// Provisional name: run (fz-fuse2 / fz-fuse3): one call per fusion screen (flips 1114, 4920), 8 flips after the fclCombine task starts, before any page; the node pointer nodes[4] was not read, so the registry claim that the title node (kind 5) never exists (the call always takes the no-node path) is still a reading
// FUN_003d5420
s32 fclCombineStartTitleLoad(int unused)
{
    FclCombineMain* owner;
    NmNode* task;
    FclTitleNodeWork* work;

    task = 0;
    owner = (FclCombineMain*)nmSeqGetExtra(gFclCombineContext);
    if (owner != 0) {
        task = owner->nodes[FCL_NODE_TITLE - 1];
    }
    if (task == 0) {
        return 0;
    }
    work = (FclTitleNodeWork*)nmSeqNodeGetWork(task);
    fclShopMiscBgManagerSetLayout(work->title, &sFclShopBgLayouts[7]);
    return 0;
}

// FUN_003d54a0
s32 fclCombineIsTitleLoaded(int unused)
{
    FclCombineMain* owner;
    NmNode* task;
    FclTitleNodeWork* work;

    task = 0;
    owner = (FclCombineMain*)nmSeqGetExtra(gFclCombineContext);
    if (owner != 0) {
        task = owner->nodes[FCL_NODE_TITLE - 1];
    }
    if (task == 0) {
        return 1;
    }
    work = (FclTitleNodeWork*)nmSeqNodeGetWork(task);
    return fclShopMiscBgManagerRunSetup(work->title) != 0;
}
