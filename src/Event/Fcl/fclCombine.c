#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "Scene/mt_scene.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Main/OpEd/op_fade_mid.h"
#include "libc.h"








extern s8 datGetSocialLinkLevel(s16 socialLink);
u32 datGetScenarioMode(void);




/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */



extern void (*PTR_LAB_007bb510[])();
extern const NmNodeDesc sFclCombineRootNodeDesc;
extern u8 PTR_FUN_006a46e0[]; // buffer at 0x6a46e0, addressed absolutely
extern const NmNodeDesc sFclCombineSpreadNodeDesc;
extern const NmNodeDesc sFclCombineHelpNodeDesc;
static char sFclCombineAssertFormat[8] = "[%s:%d]"; // 007cd758. The unit keeps its own copy of the text (the bank manager has 007cd728)
extern f32 cosf(f32);
extern f32 sinf(f32);


extern u32 datPersonaGetNextExp(DatPersonaWork *persona);
extern u32 datPersona00173340(DatPersonaWork *persona);
extern void datPersonaAddExp(DatPersonaWork *persona, s32 exp);
extern u32 datPersonaCanLevelUp(DatPersonaWork *persona);
extern u32 FUN_00417330(KwlnTask *task, u32 scriptId);
extern u32 FUN_00417380(KwlnTask *task);

typedef struct FclLevelUpSceneArgs {
    BrpSeqParam param;
    KwlnTask *personaPanel;
} FclLevelUpSceneArgs;

static char sFclFusionExpFormat[4] = "%d"; // 007CD76C
static char sFclFusionNameFormat[4] = "%s"; // 007CD750
static FclMiscRGBA sFclLevelUpShade = {255, 255, 255, 0}; // 007CD768
extern int printf(const char* fmt, ...);
extern void H_Dbprt_FmtLog(const char* fmt, ...);
u32 FUN_004173e0(KwlnTask *task);
/* FUSION_PROTOS */










void* FUN_003c5470(NmNode* node);
void* FUN_003c5460();

void FUN_003db580();
void FUN_003c6f50(NmContext* ctx);

u32 LAB_003c5170[];

s32 FUN_00195540(void);
s32 mdlStreamRead(s32 param_1);
void mdlDestroy(u32 param_1);

s32 datGetFlag(s32 param_1);
s32 FUN_003c5180(s32 param_1, s32 param_2);
u32 FUN_003c5490(NmContext* ctx);

void FUN_003c77a0(void);
NmNode* FUN_003c5240(NmContext* ctx, u32 id, const NmNodeDesc* desc, u16 argA, u16 argB);
void** FUN_003c5480(NmNode* node);
u32 FUN_003c6c50(NmContext* ctx);
void FUN_003def80(s32 param_1);
NmNode* FUN_003c4e60(NmContext* ctx, NmList* list);
u32 FUN_003c4de0(NmContext* ctx, NmList* list, NmNode* cursor);












void fclCombine003d3760();















/* Removing this loses fclCombine003d03c0 (MATCH nd0 -> MISMATCH nd19) - measured W161. */












                                                  /* size = 0x2E70 */

typedef struct FclBankLoadStep {
    s16 asset;
    s8 fieldMajor;
    s8 fieldMinor;
    const char *path;
} FclBankLoadStep;

typedef struct FclBankLoaderWork {
    u8 reserved00[4];
    s32 phase;            /* 0x04. 0 starts a request, 1 polls it */
    u8 reserved08[4];
    s32 step;             /* 0x0c. Index into sFclBankLoadSteps */
} FclBankLoaderWork;

/* Retail bank-load schedule at 006A4380. */
static const FclBankLoadStep sFclBankLoadSteps[6] = {
    {7, 0, 0, "fcl_combine.pak"},
    {2, 0, 0, NULL},
    {1, 0, 0, NULL},
    {3, 0, 0, "facility/msg/msg_combine.bmd"},
    {5, 0, 0, NULL},
    {6, 0, 0, "battle/result/brp_base.bin"}
};
static char sFclBankLoadPathFormat[4] = "%s";
static const char sFclBankEpisodeMessage[] = "facility/msg/AGS_msg_combine.bmd";
static const char sFclBankEpisodePackage[] = "facility/AGS_%s";
static const char sFclBankPackage[] = "facility/%s";

extern RwMatrix *func_001a1150(void);
extern f32 func_001a1190(void);
extern KwlnTask *FUN_003c9850(KwlnTask *parent, s32 facility, u16 width, u16 height);
extern u32 fclMisc003c9ab0(KwlnTask *task);

static inline void fclApplyLoadedSceneCamera(RwMatrix *transform)
{
    const RwMatrix *fieldMatrix = func_001a1150();
    RwCamera *camera;

    *transform = *fieldMatrix;
    RwFrameTransform(kwlnGetMainCamera()->object.object.parent, transform, rwCOMBINEREPLACE);
    camera = kwlnGetMainCamera();
    K_View_SetFov(camera, func_001a1190());
    func_001a0040(1, 1);
}

// FUN_003D2740
NmCallback FUN_003d2740(NmContext *context, NmNode *node)
{
    FclBankWork *bank = FUN_003c5460(context);
    FclBankLoaderWork *loader = FUN_003c5470(node);
    const FclBankLoadStep *step;
    u32 fileSize;
    char path[64];
    RwMatrix transform;

    for (;;) {
        s32 loaded = 0;
        step = &sFclBankLoadSteps[loader->step];
        switch (loader->phase) {
        case 0:
            switch (step->asset) {
            case 1:
                bank->personaPanel = FUN_003c9850(bank->listTask, 2, 5, 5);
                break;
            case 2: {
                const FclShopSpritePackFile *pack = FUN_003efed0(7);
                FUN_0040e300(pack, bank->packageRequest);
                break;
            }
            case 3:
                if (bank->messageRequest != NULL) {
                    K_Assert("fclCombine.c", 0x387);
                }
                if (datGetScenarioMode() != 0) {
                    sprintf(path, sFclBankEpisodeMessage);
                } else {
                    sprintf(path, sFclBankLoadPathFormat, step->path);
                }
                loaded = 1;
                bank->message = H_Cdvd_CacheFindFile(path, &fileSize);
                if (bank->message == NULL) {
                    K_Assert("fclCombine.c", 0x393);
                }
                break;
            case 4:
                MT_Scene_Load(step->fieldMajor, step->fieldMinor);
                break;
            case 5:
                fclCombine003d5420(0);
                break;
            case 6:
                if (bank->resultRequest != NULL) {
                    K_Assert("fclCombine.c", 0x39f);
                }
                sprintf(path, sFclBankLoadPathFormat, step->path);
                loaded = 1;
                bank->resultData = H_Cdvd_CacheFindFile(path, &fileSize);
                if (bank->resultData == NULL) {
                    K_Assert("fclCombine.c", 0x3a5);
                }
                break;
            case 7:
                if (datGetScenarioMode() != 0) {
                    sprintf(path, sFclBankEpisodePackage, step->path);
                } else {
                    sprintf(path, sFclBankPackage, step->path);
                }
                bank->packageRequest = H_Cdvd_Request(path, 1);
                break;
            }
            loader->phase = 1;
            /* fallthrough */
        case 1:
            switch (step->asset) {
            case 1:
                if (fclMisc003c9ab0(bank->personaPanel) != 0) {
                    loaded = 1;
                }
                break;
            case 2:
                if (FUN_0040e390() != 0) {
                    loaded = 1;
                }
                break;
            case 3:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(bank->messageRequest) != 0) {
                    if (bank->messageRequest != NULL) {
                        bank->message = bank->messageRequest->fileMemory;
                    }
                    loaded = 1;
                }
                break;
            case 4:
                if (MT_Scene_TryLoadFinish() != 0) {
                    fclApplyLoadedSceneCamera(&transform);
                    loaded = 1;
                }
                break;
            case 5:
                if (fclCombine003d54a0(0) != 0) {
                    loaded = 1;
                }
                break;
            case 6:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(bank->resultRequest) != 0) {
                    if (bank->resultRequest != NULL) {
                        bank->resultData = bank->resultRequest->fileMemory;
                    }
                    loaded = 1;
                }
                break;
            case 7:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(bank->packageRequest) != 0) {
                    if (bank->packageRequest != NULL) {
                        bank->package = bank->packageRequest->fileMemory;
                    }
                    loaded = 1;
                }
                break;
            }
            if (loaded != 0) {
                if (++loader->step >= 6) {
                    return FUN_003c5170;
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
u32 FUN_003d2c00(void)
{
  return 0;
}

// FUN_003d2c10
NmNode* FUN_003d2c10(FclBankWork* owner)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclCombineRootNodeDesc;
    node = (NmNode*)FUN_003c5240((NmContext*)gFclBankContext, 1, &desc, 0, 2);
    if (owner != 0) {
        owner->nodes[0] = node;
    }
    FUN_003d06d0(FUN_003c5460(gFclBankContext), 4, 0);
    FUN_003d06d0(owner, 10, 0);
    return node;
}

// FUN_003d2ce0
s32 fclCombine003d2ce0(FclBankWork* owner)
{
    NmNode* task;
    s32* work;

    task = owner->nodes[0];
    if (task == 0 || task->obj == 0) {
        return -1;
    }
    if ((task->obj->flags & 8) != 0) {
        FUN_003d06d0(FUN_003c5460(gFclBankContext), 4, 1);
        work = (s32*)FUN_003c5470(task);
        owner->nodes[0] = 0;
        return *work;
    }
    return -1;
}
typedef struct FclCombineBindWork
{
    u8 reserved00[8]; // 0x00
    void** detailWorkSlot; // 0x08
} FclCombineBindWork;

// FUN_003d2d80
s32 fclCombine003d2d80(NmContext* ctx, NmNode* node)
{
    FclCombineBindWork* work;

    FUN_003c5460(ctx);
    work = FUN_003c5470(node);
    work->detailWorkSlot = FUN_003d2f00();
    return 0;
}


// FUN_003D2DD0
s32 fclCombine003d2dd0(s32 unused, NmNode* trackId, s32 unusedChannel) {
    FUN_003c5470(trackId);
    return 0;
}

// FUN_003d2e00
s32 fclCombine003d2e00(NmContext* ctx, NmNode* node)
{
    FclCombineListWork* work;
    s32 temp;

    work = (FclCombineListWork*)FUN_003c5470(node);
    if (fclCombine003d3010(work->list) != 0) {
        return (s32)LAB_003c5170;
    }
    temp = fclCombine003d3050(work->list);
    if (temp != -1) {
        work->result = temp - 1;
        fclCombine003d3280(work->list);
        FUN_003d06d0(FUN_003c5460(gFclBankContext), 10, 1);
    } else if (fclCombine003d3170(work->list) != 0) {
        work->result = 6;
        FUN_003d06d0(FUN_003c5460(gFclBankContext), 10, 1);
    }
    return 0;
}

// FUN_003d2ef0
s32 fclCombine003d2ef0(void)
{
    return 0;
}

// FUN_003D2F00
void** FUN_003d2f00(void)
{
    typedef unsigned int FusionU128 __attribute__((mode(TI)));
    struct {
        FusionU128 data1[2];
        float f1;
        u8 gap[0xc];
        FusionU128 data2[2];
        float f2;
        u8 tail[0xc];
    } stack;
    FusionU128 *var_4;
    FusionU128 *var_5;
    FusionU128 *var_5_2;
    FusionU128 temp_2;
    FusionU128 temp_2_2;
    s8 *var_3;
    s32 var_2;
    s32 var_3_2;
    s32 var_3_3;
    u32 resource;
    var_3 = (s8 *)stack.data2;
    var_2 = 0x24;
    if (var_3 != (s8 *)0) {
        do {
            *var_3 = 0;
            var_3 += 1;
            var_2 -= 1;
        } while (var_2 != 0);
    }
    var_4 = (FusionU128 *)PTR_FUN_006a46e0;
    var_5 = stack.data1;
    var_3_2 = 2;
    do {
        temp_2 = *var_4;
        var_4 += 1;
        var_3_2 -= 1;
        *var_5 = temp_2;
        var_5 += 1;
    } while (var_3_2 > 0);
    *(float *)var_5 = *(float *)var_4;
    var_4 = stack.data1;
    var_5 = stack.data2;
    var_3_3 = 2;
    do {
        temp_2_2 = *var_4;
        var_4 += 1;
        var_3_3 -= 1;
        *var_5 = temp_2_2;
        var_5 += 1;
    } while (var_3_3 > 0);
    *(float *)var_5 = *(float *)var_4;
    printf(sFclCombineAssertFormat, "fclCombine.c", 0x48b);
    printf("fclCombineRootListStart\n");
    H_Dbprt_FmtLog("fclCombineRootListStart\n");
    resource = (u32)gFclBankContext;
    return FUN_003c5480(FUN_003c5240((NmContext*)resource, 1, (const NmNodeDesc*)stack.data2, 0, 0));
}

// FUN_003d3010
s32 fclCombine003d3010(FclListRef* list)
{
    if (list == 0 || list->item == 0) {
        return 1;
    }
    return (list->item->flags & 1) != 0;
}

// FUN_003d3050
s32 fclCombine003d3050(FclListRef* list)
{
    FclListItem* item;
    NmNode* result;
    s32 value;
    FclBankWork* work;
    FclBankManager* bank;

    if (list == 0 || (item = list->item) == 0) {
        return 0;
    }
    result = (NmNode*)FUN_003c6c50(item->task);
    if (result != 0) {
        if (fclCombineList003df010(item->animation) == 0) {
            return -1;
        }
        FUN_003def80((s32)item->animation);
        if ((result->id - 1) != 6) {
            work = FUN_003c5460(gFclBankContext);
            FUN_003d06d0(work, 0, 0);
        }
        fclCombine003d3760(item, 0, 1);
        value = result->obj->key[2];
        bank = FUN_003c5460(gFclBankContext);
        bank->unk_10 = value;
        sdkSndStartStream(0, 0, 0, 1);
        return result->id;
    }
    return -1;
}

// FUN_003d3170
s32 fclCombine003d3170(FclListRef* list)
{
    NmContext* ctx;
    NmNode* value;
    FclListItem* item;

    if (list == 0 || (item = list->item) == 0) {
        return 0;
    }
    ctx = item->task;
    if (FUN_003c6c80((NmContext*)ctx) != 0) {
        if (fclCombineList003df010(item->animation) == 0) {
            return 0;
        }
        value = ctx->list.cursor;
        FUN_003c4e60(ctx, &ctx->list);
        FUN_003def80((s32)item->animation);
        FUN_003c4de0(ctx, &ctx->list, value);
        fclCombine003d3760(item, 0, 1);
        sdkSndStartStream(0, 0, 0, 2);
        FUN_003c6f50(ctx);
        return 1;
    }
    return 0;
}

// FUN_003D3280
void fclCombine003d3280(FclListRef* list)
{
    FclListItem* item;
    NmContext* task;

    if (list == NULL || (item = list->item) == NULL) {
        return;
    }
    task = item->task;
    FUN_003c6f10(task);
    FUN_003c6f50(task);
}

/* measured: 003D32E0 nd 311 -> 0; stage the choice byte address separately from its load. */
#pragma push
#pragma opt_propagation off
// FUN_003D32E0
u32 FUN_003d32e0(NmContext *unused, NmNode *node)
{
    char labels[7][32] = {"NORMAL", "TRIPLE", "CROSS", "PENTAGON", "HEXAGON", "TALK", "EXIT"};
    char choices[7] = {0, 1, 2, 3, 4, 5, 6};
    s32 spreads[5] = {0, 1, 2, 3, 4};
    FclCombineSlot slots[12];
    FclCombineMainListWork *work;
    NmContext *list;
    u32 unlocked;
    u32 i;
    NmNode *entry;
    s32 arcWidth;
    s32 source;
    s32 direction;
    s32 position;

    work = FUN_003c5470(node);
    work->flags &= ~1;
    list = FUN_003c58f0(0, 0, 10, 32);
    FUN_003c6d60(list, 0x800);
    FUN_003d5cd0(slots);
    unlocked = datGetFlag(0x1209) != 0;
    for (i = 0; i < 7; i++) {
        const char *choiceEntry = &choices[i];
        s32 choice = *choiceEntry;
        s32 payloadSize;

        /* The ordinary menu entries carry one animation node pointer. */
        if (choice == 2 || choice == 3 || choice == (payloadSize = sizeof(FclAnimationNode *))) {
            if (unlocked != 0 && FUN_003d84c0(slots, spreads[i]) != 0) {
                FUN_003c5a40(list, choice + 1, sizeof(FclAnimationNode *), labels[i]);
            }
        } else {
            FUN_003c5a40(list, choice + 1, payloadSize, labels[i]);
        }
    }
    {
        FclBankWork *bank = FUN_003c5460(gFclBankContext);
        FUN_003c4df0(list, &list->list, bank->selectedSpreadEntry - 1);
    }
    FUN_003c6ee0(list);
    FUN_003c6d40(list, 0x40, 0x20);
    work->list = list;
    work->resultStream = FUN_003dfeb0(work);
    work->animation = fclCombineList003decd0(list);
    entry = list->list.head;
    arcWidth = fclCombineList003def10(list->list.count);
    position = 0;
    while (entry != NULL) {
        FclAnimationNode **animation = (FclAnimationNode **)((FclShopListMeta *)entry->obj)->data;
        source = entry->id;
        direction = fclCombineList003def40(arcWidth, list->list.count, position);
        /* The animation record carries the list node address in its value word. */
        *animation = fclCombineList003dee80(work->animation, (s32)entry, 0, source, direction, position * 3);
        entry = entry->next;
        position++;
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset

// FUN_003d35c0
s32 fclCombine003d35c0(NmContext* ctx, NmNode* node)
{
    FclCombineMainListWork* work;

    work = (FclCombineMainListWork*)FUN_003c5470(node);
    fclCombineList003ded40(work->animation);
    FUN_003dff00(work->resultStream);
    FUN_003c5a20(work->list);
    return 0;
}

// FUN_003d3620
s32 fclCombine003d3620(NmContext* ctx, NmNode* node)
{
    FclCombineMainListWork* work;
    NmContext *item;
    s32 state;

    work = (FclCombineMainListWork*)FUN_003c5470(node);
    item = work->list;
    FUN_003e0650(work->resultStream);
    fclCombineList003ded70(work->animation);
    state = FUN_003c6270(item);
    switch (state) {
    case 3:
        if (fclCombineList003df010(work->animation) != 0) {
            return (s32)LAB_003c5170;
        }
        break;
    case 2:
        FUN_003c6f10(item);
        FUN_003c6f50(item);
        break;
    }
    if (FUN_003c6ce0(item) != 0 || FUN_003c6d10(item) != 0) {
        sdkSndStartStream(0, 0, 0, 0);
    }
    if (FUN_003c6ca0(item) != 0 || FUN_003c6cc0(item) != 0) {
        sdkSndStartStream(0, 0, 0, 5);
    }
    return 0;
}
/* The two-record template of the fusion result presets (retail 006A4830): the same default record twice, patched by
   the callers below with the node id and its start delay. */
#define FCL_COMBINE_PRESET_DEFAULTS { \
  {0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 10}, \
  }

// FUN_003D3760
void FUN_003d3760(int ownerHandle, int choiceIndex, int slotIndex)
{
  typedef struct FclBankWorkView
  {
    u8 reserved00[0x14];
    FclResultStream *listTask;
  } FclBankWorkView;
  FclAnimationResultRecord choice0Record;
  FclAnimationResultRecord choice1Record;

  switch (choiceIndex) {
  case 0:
    if (slotIndex == 0) {
      FclResultStream *owner = ((FclBankWorkView*)ownerHandle)->listTask;
      FclAnimationResultRecord table[2] = FCL_COMBINE_PRESET_DEFAULTS;
      FclAnimationNode *listTask;
      s32 extraSize;
      table[0].value = 0; table[0].field18 = 0;
      table[1].value = 0; table[1].field18 = 0;
      memcpy(&choice0Record, &table[0], sizeof(choice0Record));
      extraSize = choice0Record.extraSize;
      listTask = FUN_003dffc0(owner, 0, extraSize);
      fclCombineList003df100(listTask, &choice0Record);
    } else if (slotIndex == 1) {
      FclResultStream *owner = ((FclBankWorkView*)ownerHandle)->listTask;
      FclAnimationResultRecord table[2] = FCL_COMBINE_PRESET_DEFAULTS;
      FclAnimationNode *listTask;
      s32 extraSize;
      table[0].value = 0; table[0].field18 = 0;
      table[1].value = 0; table[1].field18 = 0;
      memcpy(&choice1Record, &table[1], sizeof(choice1Record));
      extraSize = choice1Record.extraSize;
      listTask = FUN_003dffc0(owner, 0, extraSize);
      fclCombineList003df100(listTask, &choice1Record);
    }
    break;
  }
}
#undef FCL_COMBINE_PRESET_DEFAULTS


// FUN_003D38B0
void FUN_003d38b0(u32 unused, FclAnimationNode *node, FclAnimationNode *parent)
{
    s32 x = node->current_x + parent->current_x;
    s32 y = node->current_y + parent->current_y;
    s16 alpha = node->current_w;
    f32 scale;
    s32 rotation;
    s32 *arcana;
    f32 offsetX;
    f32 angle;
    f32 offsetY;
    f32 wave;
    f32 projectedX;
    f32 projectedY;
    s32 spriteAlpha;

    switch (node->source_value) {
    case 0:
        spriteAlpha = alpha;
        scale = 1.48f + 0.5f * (255 - spriteAlpha) / 255.0f;
        rotation = -(parent->current_z - 90);
        arcana = &parent->source_value;
        if (*arcana == 6) {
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
        FUN_0040e3f0((s32)((f32)x + projectedX), (s32)((f32)y + projectedY), 0.0f,
                     spriteAlpha, 4, (s16)((*arcana - 1) * 2), 0, 0, (f32)rotation, scale, scale);
        break;
    }
}

// FUN_003d3b00
s32 fclCombine003d3b00(NmContext* ctx, NmNode* node)
{
    FclCombineMainListWork *work;
    FclAnimationNode *selected;

    work = FUN_003c5470(node);
    fclCombineList003deda0(work->animation);
    selected = FUN_003dfac0(work->animation);
    FUN_003e0680(work->resultStream, (FclResultCallback)FUN_003d38b0, selected);
    return 0;
}

// FUN_003d3b70
NmNode* FUN_003d3b70(FclBankWork* owner, s32 spread)
{
    NmNodeDesc desc;
    NmNode* node;
    FclCombineWork* work;

    desc = sFclCombineSpreadNodeDesc;
    node = (NmNode*)FUN_003c5240((NmContext*)gFclBankContext, 2, &desc, 0, 2);
    work = (FclCombineWork*)FUN_003c5470(node);
    if (owner != 0) {
        owner->nodes[1] = node;
    }
    work->unk_08 = spread;
    return node;
}

// FUN_003d3c20
s32 fclCombine003d3c20(FclBankWork* owner)
{
    NmNode* task;
    s32* work;

    task = owner->nodes[1];
    if (task == 0 || task->obj == 0) {
        return -1;
    }
    if ((task->obj->flags & 8) != 0) {
        work = (s32*)FUN_003c5470(task);
        owner->nodes[1] = 0;
        return *work;
    }
    return -1;
}

// FUN_003d3ca0
s32 fclCombine003d3ca0(NmContext* ctx, NmNode* node)
{
    FclCombineWork* work;

    work = (FclCombineWork*)FUN_003c5470(node);
    work->flags = 1;
    return 0;
}

// FUN_003d3cd0
s32 fclCombine003d3cd0(NmContext* ctx, NmNode* node)
{

    FUN_003c5470(node);
    FUN_003d06d0(FUN_003c5460(gFclBankContext), 0, 1);
    return 0;
}

// HARVESTED 3D-42FF







static inline void fclCombineSetFieldVisible(u32 visible)
{
    func_001a0040(visible, 1);
    SceneDraw_SetResVisible(0xc00, visible);
    SceneDraw_SetResVisible(0xc01, visible);
    SceneDraw_SetResVisible(0xc02, visible);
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

// FUN_003D3D20
NmCallback FUN_003d3d20(NmContext *context, NmNode *node)
{
    FclMiscRGBA shade;
    FclLevelUpSceneArgs levelUp;
    FclCombineSlot slots[12];
    char text[32];
    FclCombineResult preview;
    FclBankWork *bank;
    FclCombineBigWork *work;

    bank = FUN_003c5460(context);
    work = FUN_003c5470(node);
    switch (work->state) {
    /* Hide the field and build the material-selection deck. */
    case 1:
        fclCombineSetFieldVisible(0);
        printf(sFclFieldHiddenFormat, sFclFieldHiddenFile, 0x2A);
        printf(sFclFieldHiddenText);
        H_Dbprt_FmtLog(sFclFieldHiddenLog);
        switch (work->spread) {
        case 0:
        case 1:
            work->state = 3;
            FUN_003d5cd0(slots);
            work->deck = fclCombineList003da0c0(slots, work->spread, 0);
            work->deck->ui = bank->personaPanel;
            break;
        case 2:
        case 3:
        case 4:
            work->state = 5;
            FUN_003d5cd0(slots);
            work->deck = fclCombineList003de290(slots, work->spread, 0);
            work->deck->ui = bank->personaPanel;
            break;
        }
        break;
    case 2:
        if (work->effectTask != NULL) {
            kwlnTaskDestroyWithHierarchy(work->effectTask);
            work->effectTask = NULL;
        }
        fclCombineSetFieldVisible(1);
        printf(sFclFieldVisibleFormat, sFclFieldVisibleFile, 0x22);
        printf(sFclFieldVisibleText);
        H_Dbprt_FmtLog(sFclFieldVisibleLog);
        return FUN_003c5170;
    case 3:
        work->state = 4U;
        /* fall through */
    case 4:
        switch (fclCombineList003da700(work->deck)) {
        case 1:
            work->state = 7U;
            if (work->deck->flags & 0x40) {
                work->flags |= 2;
            }
            memcpy(&work->persona, &work->deck->fusion.persona, sizeof(work->persona));
            fclCombine003d4cd0(work, &work->summary);
            FUN_003d8080(&work->deck->fusion, work->deck->values, work->deck->capacity);
            fclCombineList003da3a0(work->deck);
            work->deck = NULL;
            break;
        case 2:
            work->state = 2U;
            fclCombineList003da3a0(work->deck);
            work->deck = NULL;
            break;
        }
        break;
    case 5:
        work->state = 6U;
        /* fall through */
    case 6:
        switch (fclCombineList003de470(work->deck)) {
        case 1:
            work->state = 7U;
            if (work->deck->flags & 0x40) {
                work->flags |= 2;
                if (work->deck->flags & 0x80) {
                    work->flags |= 4;
                }
            }
            memcpy(&work->persona, &work->deck->fusion.persona, sizeof(work->persona));
            fclCombine003d4cd0(work, &work->summary);
            FUN_003d8080(&work->deck->fusion, work->deck->values, work->deck->capacity);
            fclCombineList003da3a0(work->deck);
            work->deck = NULL;
            break;
        case 2:
            work->state = 2U;
            fclCombineList003da3a0(work->deck);
            work->deck = NULL;
            break;
        }
        break;
    /* Start the effect and walk its result dialogue. */
    case 7:
        work->state = 8U;
        work->effectTask = FUN_00417160(&work->summary);
        H_Fade_FadeOut();
        H_Fade_SetType(5);
        H_Fade_SetDuration(0xA);
        FUN_003d06d0(FUN_003c5460(gFclBankContext), 0, 1);
        FUN_00417330(work->effectTask, 0);
        if (work->flags & 2) {
            FUN_00417330(work->effectTask, 2);
        }
        FUN_00417330(work->effectTask, 1);
        /* fall through */
    case 8:
        if (FUN_00417380(work->effectTask) == 0) {
            if (work->flags & 2) {
                work->state = 9U;
            } else {
                work->state = 0xBU;
            }
        }
        break;
    case 9:
        work->state = 0xAU;
        if (work->flags & 4) {
            FUN_003c7430(0xF);
        } else {
            FUN_003c7430(0xE);
        }
        /* fall through */
    case 10:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 0xBU;
        }
        break;
    case 11:
        if (work->persona.flags & 4) {
            work->state = 0xCU;
        } else {
            work->state = 0x10U;
        }
        break;
    case 12:
        work->state = 0xDU;
        if (work->persona.flags & 8) {
            FUN_003c7430(6);
        } else {
            FUN_003c7430(5);
        }
        /* fall through */
    case 13:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            if (datGetFlag(0x120E) == 0) {
                work->state = 0xEU;
            } else {
                work->state = 0x10U;
            }
        }
        break;
    case 14:
        work->state = 0xFU;
        FUN_003c7430(0x10);
        /* fall through */
    case 15:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 0x10U;
            datSetFlag(0x120E, 1);
        }
        break;
    /* Prepare the new Persona and social-link bonus message. */
    case 16:
        work->state = 0x11U;
        nmMesWindowSetCurrentString(0, fclCombineMisc003d58a0(func_0016deb0(gPersonaTable[work->persona.id].arcana)));
        nmMesWindowSetCurrentString(1, gDatPersonaNames[work->persona.id].text);
        FUN_003c7430(fclCombineMisc003d74b0(work->persona.id));
        /* fall through */
    case 17:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 0x12U;
        }
        break;
    case 18: {
        s32 link = func_0016deb0(gPersonaTable[work->persona.id].arcana);
        if (FUN_0016dba0(link) != 0) {
            work->bonusExp = FUN_003d58c0(link, work->persona.level);
            work->state = 0x13U;
        } else {
            work->state = 0x19U;
        }
        break;
    }
    case 19:
        nmMesWindowSetCurrentString(0, fclCombineMisc003d58a0(func_0016deb0(gPersonaTable[work->persona.id].arcana)));
        nmMesWindowSetCurrentString(1, gDatPersonaNames[work->persona.id].text);
        sprintf(text, sFclFusionExpFormat, work->bonusExp);
        nmMesWindowSetCurrentString(2, text);
        FUN_003c7430(7);
        work->state = 0x14U;
        /* fall through */
    case 20:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 0x15U;
        }
        break;
    case 21:
        work->state = 0x16U;
        FUN_00417330(work->effectTask, 3);
        /* fall through */
    case 22:
        if (FUN_00417380(work->effectTask) == 0) {
            work->state = 0x1BU;
        }
        break;
    case 23:
        nmMesWindowSetCurrentString(0, fclCombineMisc003d58a0(func_0016deb0(gPersonaTable[work->persona.id].arcana)));
        nmMesWindowSetCurrentString(1, gDatPersonaNames[work->persona.id].text);
        sprintf(text, sFclFusionExpFormat, work->bonusExp);
        nmMesWindowSetCurrentString(2, text);
        FUN_003c7430(8);
        work->state = 0x18U;
        /* fall through */
    case 24: {
        u32 newExp;
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            newExp = work->bonusExp + datPersonaGetNextExp(&work->persona);
            if (newExp >= datPersona00173340(&work->persona)) {
                work->state = 0x1BU;
            } else {
                work->state = 0x20U;
            }
        }
        break;
    }
    case 25:
        nmMesWindowSetCurrentString(0, gDatArcanaNames[gPersonaTable[work->persona.id].arcana].text);
        nmMesWindowSetCurrentString(1, gDatPersonaNames[work->persona.id].text);
        FUN_003c7430(0xA);
        work->state = 0x1AU;
        /* fall through */
    case 26:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 0x20U;
        }
        break;
    case 27:
        nmMesWindowSetCurrentString(0, gDatPersonaNames[work->persona.id].text);
        FUN_003c7430(9);
        work->state = 0x1CU;
        /* fall through */
    /* Play the level-up scene and apply its experience gain. */
    case 28:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            FUN_003c77a0();
            work->state = 0x1DU;
            work->resultRequest = bank->resultRequest;
            work->resultData = bank->resultData;
            func_00275440();
            func_002757e0(work->resultData);
            func_002758e0(bank->personaPanel, work->persona.id);
            shade = sFclLevelUpShade;
            FUN_003cdf40((KwlnTask *)FUN_004173e0(work->effectTask), &shade, 5);
            work->initialBonusExp = work->bonusExp;
            FUN_003c9d00(bank->personaPanel, 8);
            FUN_003c9e00(bank->personaPanel, 0);
        }
        break;
    case 29: {
        DatPersonaWork *persona;
        s32 previousExp;
        u32 nextLevelExp;
        s32 targetExp;
        s32 expStep;
        work->state = 0x1EU;
        persona = FUN_001749a0(work->persona.id);
        previousExp = datPersonaGetNextExp(persona);
        nextLevelExp = datPersona00173340(persona);
        work->initialExp = previousExp;
        targetExp = previousExp + work->bonusExp;
        if ((s32)nextLevelExp < targetExp) {
            work->targetExp = nextLevelExp;
        } else {
            work->targetExp = targetExp;
        }
        expStep = (work->targetExp - work->initialExp) / 45;
        work->expStep = expStep;
        if (expStep < 0x2D) {
            work->expStep = 0x2D;
        }
        work->expFrame = 0;
        sdkSndStartStream(0, 0, 0, 0xA);
        /* fall through */
    }
    case 30: {
        DatPersonaWork *persona;
        s32 gain, step;
        s32 remaining;
        work->expFrame++;
        if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) ||
            (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_CROSS)) {
            work->expFrame = 0x2D;
        }
        bank->flags |= 1;
        persona = FUN_001749a0(work->persona.id);
        remaining = work->targetExp - datPersonaGetNextExp(persona);
        step = work->expStep;
        if (step >= remaining || work->expFrame == 45) {
            gain = remaining;
        } else {
            gain = step;
        }
        datPersonaAddExp(persona, gain);
        work->bonusExp -= gain;
        memset(&preview, 0, sizeof(preview));
        memcpy(&preview.persona, persona, sizeof(preview.persona));
        preview.bonusExperience = 0;
        fclMisc003c9b00(bank->personaPanel, persona, &preview);
        if (datPersonaCanLevelUp(persona) != 0) {
            H_Snd_FUN_0010a0e0(0, 0);
            levelUp.param.unitId = 1;
            levelUp.param.personaId = work->persona.id;
            levelUp.personaPanel = bank->personaPanel;
            FUN_003c9d00(levelUp.personaPanel, 8);
            FUN_003c9e00(bank->personaPanel, 0);
            FUN_003c9f10(bank->personaPanel, 0);
            FUN_003c9f60(bank->personaPanel, 0);
            func_002755d0(&levelUp.param);
            work->state = 0x1FU;
        } else if (work->bonusExp == 0) {
            H_Snd_FUN_0010a0e0(0, 0);
            FUN_003c9f10(bank->personaPanel, 5);
            FUN_003c9f60(bank->personaPanel, 5);
            func_00275520();
            work->resultRequest = NULL;
            work->state = 0x20U;
            nmMesWindowOpenCurrent(bank->message);
            FUN_003c9d00(bank->personaPanel, 0x10);
            bank->flags &= ~1U;
        }
        break;
    }
    case 31:
        if (func_00275670() == 0) {
            work->state = 0x1DU;
        }
        break;
    /* Restore the result scene and dismiss the effect. */
    case 32:
        work->state = 0x21U;
        H_Fade_FadeOut();
        H_Fade_SetCustomColor(0xFF, 0xFF, 0xFF);
        H_Fade_SetType(8);
        H_Fade_SetDuration(0xA);
        /* fall through */
    case 33:
        if (H_Fade_IsFadeOutDone() != 0) {
            H_Fade_FadeIn();
            H_Fade_SetCustomColor(0xFF, 0xFF, 0xFF);
            H_Fade_SetType(8);
            H_Fade_SetDuration(0x1E);
            work->state = 0x22U;
        }
        break;
    case 34:
        work->state = 0x23U;
        FUN_00417330(work->effectTask, 4);
        /* fall through */
    case 35:
        if (FUN_00417380(work->effectTask) == 0) {
            work->state = 0x24U;
        }
        break;
    case 36:
        work->state = 0x25U;
        sprintf(text, sFclFusionNameFormat, gDatPersonaNames[work->persona.id].text);
        nmMesWindowSetCurrentString(0, text);
        FUN_003c7430(0xB);
        /* fall through */
    case 37:
        if (nmMesWindowCurrentOpenState() == 0) {
            work->state = 0x26U;
        }
        break;
    case 38:
        work->state = 0x27U;
        FUN_00417330(work->effectTask, 5);
        /* fall through */
    case 39:
        if (FUN_00417380(work->effectTask) == 0) {
            work->state = 2U;
            {
                FclBankWork *owner = FUN_003c5460(gFclBankContext);
                owner->selectedSpreadEntry = 0;
            }
        }
        break;
    }
    return NULL;
}

// FUN_003d4c80
s32 fclCombine003d4c80(NmContext* ctx, NmNode* node)
{
    FclCombineBigWork* work;

    FUN_003c5460(ctx);
    work = (FclCombineBigWork*)FUN_003c5470(node);
    FUN_003db580(work->deck);
    return 0;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_003d4cd0
void fclCombine003d4cd0(FclCombineBigWork* work, FclCombineSummary* out)
{
    s32 i;
    u16* slot;

    K_ASSERT(out != 0, 0x82f);
    memset(out, 0, 0x18);
    if ((work->flags & 2) != 0) {
        out->flags |= 1;
    }
    out->spread = (s16)work->spread;
    out->fusionId = work->deck->fusion.persona.id;
    for (i = 0; i < work->deck->capacity; i++) {
        K_ASSERT(work->deck->values[i] != 0, 0x836);
        slot = &out->ids[i];
        *slot = work->deck->values[i]->id;
    }
}

// FUN_003d4de0
NmNode* FUN_003d4de0(FclBankWork* owner)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclCombineHelpNodeDesc;
    node = (NmNode*)FUN_003c5240((NmContext*)gFclBankContext, 4, &desc, 0, 2);
    if (owner != 0) {
        owner->nodes[3] = node;
    }
    FUN_003d06d0(FUN_003c5460(gFclBankContext), 7, 0);
    return node;
}

// FUN_003d4e90
s32 fclCombine003d4e90(FclBankWork* owner)
{
    NmNode* task;
    s32* work;

    task = owner->nodes[3];
    if (task == 0 || task->obj == 0) {
        return -1;
    }
    if ((task->obj->flags & 8) != 0) {
        work = (s32*)FUN_003c5470(task);
        owner->nodes[3] = 0;
        FUN_003d06d0(FUN_003c5460(gFclBankContext), 7, 1);
        return *work;
    }
    return -1;
}

// FUN_003d4f30
s32 fclCombine003d4f30(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    FUN_003c5460(ctx);
    work = (FclResultNodeWork*)FUN_003c5470(node);
    work->task = FUN_0040c6f0(0);
    work->flags = 1;
    return 0;
}

// FUN_003d4f90
s32 fclCombine003d4f90(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    work = (FclResultNodeWork*)FUN_003c5470(node);
    FUN_0040c9a0(work->task);
    FUN_003d06d0(FUN_003c5460(gFclBankContext), 0, 1);
    return 0;
}

// FUN_003D4FF0
u8 *FUN_003d4ff0(NmContext *context, NmNode *node)
{
    FclBankWork *bank = FUN_003c5460(context);
    FclResultNodeWork *work = FUN_003c5470(node);
    FclShopResultTask *task = work->task;
    NmContext *owner = task->task;

    if (FUN_0040ca00(task) == 3) {
        return (u8 *)&LAB_003c5170;
    }
    if (FUN_003c6ce0(owner) != 0 || FUN_003c6d10(owner) != 0) {
        sdkSndStartStream(0, 0, 0, 0);
    }
    if (FUN_003c6ca0(owner) != 0 || FUN_003c6cc0(owner) != 0) {
        sdkSndStartStream(0, 0, 0, 5);
    }
    switch (work->flags) {
    case 0:
        break;
    case 2:
        fclCombineSetFieldVisible(1);
        printf(sFclFieldVisibleFormat, sFclFieldVisibleFile, 0x22);
        printf(sFclFieldVisibleText);
        H_Dbprt_FmtLog(sFclFieldVisibleLog);
        work->flags = 0;
        FUN_003d06d0(bank, 1, 1);
        break;
    case 1:
        work->flags = 3;
        fclCombineSetFieldVisible(0);
        printf(sFclFieldHiddenFormat, sFclFieldHiddenFile, 0x2a);
        printf(sFclFieldHiddenText);
        H_Dbprt_FmtLog(sFclFieldHiddenLog);
        /* fall through */
    case 3:
        if (FUN_003dff30(work->task->result) == 0) {
            break;
        }
        FUN_003d06d0(bank, 1, 0);
        work->flags = 4;
        FUN_003c6ec0(owner);
        /* fall through */
    case 4:
        if (FUN_003c6c50(owner) != 0) {
            sdkSndStartStream(0, 0, 0, 1);
            FUN_003c6ea0(owner);
            work->flags = 5;
            FUN_003d06d0(bank, 1, 1);
            FUN_003d06d0(FUN_003c5460(gFclBankContext), 7, 1);
            FUN_0040c650(work->task);
        } else if (FUN_003c6c80(owner) != 0) {
            sdkSndStartStream(0, 0, 0, 2);
            FUN_003c6f50(owner);
            work->flags = 2;
            FUN_0040c5b0(work->task);
        }
        break;
    case 5: {
        FclShopGatedNode *selected;
        if (FUN_003dff30(work->task->result) == 0) {
            break;
        }
        work->flags = 6;
        selected = ((FclShopListMeta *)owner->list.cursor->obj)->data;
        FUN_003c7430(selected->row->messageId);
        /* fall through */
    }
    case 6:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->flags = 3;
            FUN_003d06d0(FUN_003c5460(gFclBankContext), 7, 0);
            FUN_0040c6a0(work->task);
        }
        break;
    }
    return NULL;
}

// FUN_003d53e0
s32 fclCombine003d53e0(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    work = (FclResultNodeWork*)FUN_003c5470(node);
    FUN_0040cad0(work->task);
    return 0;
}


/* The title menu timelines of the shops, in retail's order: per shop the row definitions, the event list of each track and the
 * track table; sFclShopTitleLayouts (indexed by the shop's mode) ties them together. Modes 5 to 8 use the accessory timeline. */
static FclShopTitleDef sFclShopTitleDefsAccessory[13] = // 006afc90
{
    { FUN_0040fb90, FUN_004101b0, 28, 0, 0, 0, 0 },
    { FUN_0040fb90, FUN_004101b0, 28, 0, 0, 0, 0 },
    { FUN_0040fb90, FUN_004101b0, 28, 0, 0, 0, 0 },
    { FUN_004105e0, FUN_00410a10, 20, 0, 0, 2, 0 },
    { FUN_004105e0, FUN_00410a10, 20, 0, 0, 2, 0 },
    { FUN_0040f5d0, FUN_0040fab0, 64, 0, 0, 3, 0 },
    { FUN_004110f0, 0, 0, 0, 0, 3, 0 },
    { FUN_00411190, 0, 0, 0, 0, 3, 0 },
    { FUN_0040f030, FUN_0040f430, 48, 0, 0, 3, 0 },
    { FUN_00411340, 0, 0, 0, 0, 3, 0 },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/accessory/anm/if_s_acc01.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/accessory/anm/if_s_acc02.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/accessory/anm/if_s_acc03.anm" },
};
static FclShopTitleEvent sFclShopTitleEventsAccessoryTrack0[7] = // 006afe00
{
    { 0, 10, 1 },
    { 7, 3, 1 },
    { 8, 0, 5 },
    { 0, 5, 1 },
    { 0, 6, 3 },
    { 0, 7, 5 },
    { 1, 9, 5 },
};
static FclShopTitleEvent sFclShopTitleEventsAccessoryTrack1[6] = // 006afe40
{
    { 0, 10, 4 },
    { 0, 3, 4 },
    { 0, 0, 4 },
    { 0, 5, 4 },
    { 0, 6, 4 },
    { 0, 7, 10 },
};
static FclShopTitleEvent sFclShopTitleEventsAccessoryTrack2[12] = // 006afe70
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
static FclShopTitleEvent sFclShopTitleEventsAccessoryTrack4[12] = // 006afed0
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
static FclShopTitleEvent sFclShopTitleEventsAccessoryTrack3[11] = // 006aff30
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
static FclShopTitleEvent sFclShopTitleEventsAccessoryTrack5[11] = // 006aff90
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
static FclShopTitleTrack sFclShopTitleTracksAccessory[6] = // 006afff0
{
    { sFclShopTitleEventsAccessoryTrack0, 7 },
    { sFclShopTitleEventsAccessoryTrack1, 6 },
    { sFclShopTitleEventsAccessoryTrack2, 12 },
    { sFclShopTitleEventsAccessoryTrack3, 11 },
    { sFclShopTitleEventsAccessoryTrack4, 12 },
    { sFclShopTitleEventsAccessoryTrack5, 11 },
};
static FclShopTitleDef sFclShopTitleDefsWeapon[10] = // 006b0130
{
    { FUN_004113f0, FUN_00411710, 84, 0, 0, 3, 0 },
    { FUN_00411790, FUN_00411ee0, 104, 0, 0, 2, 0 },
    { FUN_004110f0, 0, 0, 0, 0, 3, 0 },
    { FUN_00411190, 0, 0, 0, 0, 3, 0 },
    { FUN_0040f030, FUN_0040f430, 48, 0, 0, 2, 0 },
    { FUN_00411340, 0, 0, 0, 0, 3, 0 },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/weapon/anm/if_s_pol_01.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/weapon/anm/if_s_pol_02.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/weapon/anm/if_s_pol_03.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/weapon/anm/if_s_pol_04.anm" },
};
static FclShopTitleEvent sFclShopTitleEventsWeaponTrack0[7] = // 006b0250
{
    { 5, 0, 1 },
    { 5, 1, 5 },
    { 0, 6, 1 },
    { 0, 7, 1 },
    { 0, 2, 3 },
    { 0, 3, 5 },
    { 1, 5, 5 },
};
static FclShopTitleEvent sFclShopTitleEventsWeaponTrack1[6] = // 006b0290
{
    { 0, 0, 4 },
    { 0, 1, 10 },
    { 0, 6, 4 },
    { 0, 7, 4 },
    { 0, 2, 4 },
    { 0, 3, 10 },
};
static FclShopTitleEvent sFclShopTitleEventsWeaponTrack2[11] = // 006b02c0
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
static FclShopTitleEvent sFclShopTitleEventsWeaponTrack4[11] = // 006b0320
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
static FclShopTitleEvent sFclShopTitleEventsWeaponTrack3[10] = // 006b0380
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
static FclShopTitleEvent sFclShopTitleEventsWeaponTrack5[10] = // 006b03d0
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
static FclShopTitleTrack sFclShopTitleTracksWeapon[6] = // 006b0420
{
    { sFclShopTitleEventsWeaponTrack0, 7 },
    { sFclShopTitleEventsWeaponTrack1, 6 },
    { sFclShopTitleEventsWeaponTrack2, 11 },
    { sFclShopTitleEventsWeaponTrack3, 10 },
    { sFclShopTitleEventsWeaponTrack4, 11 },
    { sFclShopTitleEventsWeaponTrack5, 10 },
};
static FclShopTitleDef sFclShopTitleDefsDrugstore[13] = // 006b06d0
{
    { FUN_004120a0, FUN_00412580, 64, 0, 0, 3, 0 },
    { FUN_004110f0, 0, 0, 0, 0, 3, 0 },
    { FUN_00411190, 0, 0, 0, 0, 3, 0 },
    { FUN_0040f030, FUN_0040f430, 48, 0, 0, 3, 0 },
    { FUN_00411340, 0, 0, 0, 0, 3, 0 },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 3, FUN_00410d30, 1, "facility/drugstore/anm/i_s_drk06.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 9, FUN_00410d30, 1, "facility/drugstore/anm/i_s_drk01.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 3, FUN_00410d30, 1, "facility/drugstore/anm/i_s_drk07.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 9, FUN_00410d30, 1, "facility/drugstore/anm/i_s_drk03.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/drugstore/anm/i_s_drk02.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 3, FUN_00410d30, 1, "facility/drugstore/anm/i_s_drk08.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 9, FUN_00410d30, 1, "facility/drugstore/anm/i_s_drk05.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/drugstore/anm/i_s_drk04.anm" },
};
static FclShopTitleEvent sFclShopTitleEventsDrugstoreTrack0[6] = // 006b0840
{
    { 0, 0, 1 },
    { 0, 6, 1 },
    { 19, 5, 1 },
    { 0, 1, 3 },
    { 0, 2, 5 },
    { 1, 4, 5 },
};
static FclShopTitleEvent sFclShopTitleEventsDrugstoreTrack1[4] = // 006b0870
{
    { 0, 0, 4 },
    { 0, 5, 4 },
    { 0, 1, 4 },
    { 0, 2, 10 },
};
static FclShopTitleEvent sFclShopTitleEventsDrugstoreTrack2[10] = // 006b0890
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
static FclShopTitleEvent sFclShopTitleEventsDrugstoreTrack4[10] = // 006b08e0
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
static FclShopTitleEvent sFclShopTitleEventsDrugstoreTrack3[9] = // 006b0930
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
static FclShopTitleEvent sFclShopTitleEventsDrugstoreTrack5[9] = // 006b0980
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
static FclShopTitleTrack sFclShopTitleTracksDrugstore[6] = // 006b09d0
{
    { sFclShopTitleEventsDrugstoreTrack0, 6 },
    { sFclShopTitleEventsDrugstoreTrack1, 4 },
    { sFclShopTitleEventsDrugstoreTrack2, 10 },
    { sFclShopTitleEventsDrugstoreTrack3, 9 },
    { sFclShopTitleEventsDrugstoreTrack4, 10 },
    { sFclShopTitleEventsDrugstoreTrack5, 9 },
};
static FclShopTitleDef sFclShopTitleDefsCompany[8] = // 006b0ed0
{
    { FUN_00412bc0, FUN_00413010, 128, 0, 0, 3, 0 },
    { FUN_00412bc0, FUN_00413010, 128, 0, 0, 3, 0 },
    { FUN_00412610, FUN_00412af0, 52, 0, 0, 3, 0 },
    { FUN_004110f0, 0, 0, 0, 0, 3, 0 },
    { FUN_00411190, 0, 0, 0, 0, 3, 0 },
    { FUN_00411340, 0, 0, 0, 0, 3, 0 },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/company/anm/if_s_kou01.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/company/anm/if_s_kou02.anm" },
};
static FclShopTitleEvent sFclShopTitleEventsCompanyTrack0[6] = // 006b0fb0
{
    { 0, 2, 1 },
    { 0, 6, 1 },
    { 0, 0, 1 },
    { 0, 3, 3 },
    { 0, 4, 5 },
    { 1, 5, 5 },
};
static FclShopTitleEvent sFclShopTitleEventsCompanyTrack1[5] = // 006b0fe0
{
    { 0, 2, 4 },
    { 0, 6, 4 },
    { 0, 0, 4 },
    { 0, 3, 4 },
    { 0, 4, 10 },
};
static FclShopTitleEvent sFclShopTitleEventsCompanyTrack2[9] = // 006b1010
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
static FclShopTitleEvent sFclShopTitleEventsCompanyTrack4[9] = // 006b1060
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
static FclShopTitleTrack sFclShopTitleTracksCompany[5] = // 006b10b0
{
    { sFclShopTitleEventsCompanyTrack0, 6 },
    { sFclShopTitleEventsCompanyTrack1, 5 },
    { sFclShopTitleEventsCompanyTrack2, 9 },
    { 0, 0 },
    { sFclShopTitleEventsCompanyTrack4, 9 },
};
static FclShopTitleDef sFclShopTitleDefsAntique[13] = // 006b18b0
{
    { FUN_00414fe0, FUN_00415c30, 156, 0, 0, 0, 0 },
    { FUN_00414fe0, FUN_00415c30, 156, 0, 0, 0, 0 },
    { FUN_00414fe0, FUN_00415c30, 156, 0, 0, 0, 0 },
    { FUN_00413b70, FUN_00414e10, 156, 0, 0, 3, 0 },
    { FUN_00413b70, FUN_00414e10, 156, 0, 0, 3, 0 },
    { FUN_004110f0, 0, 0, 0, 0, 3, 0 },
    { FUN_00411190, 0, 0, 0, 0, 3, 0 },
    { FUN_00411340, 0, 0, 0, 0, 3, 0 },
    { FUN_004138e0, FUN_00413b10, 12, 0, 0, 4, 0 },
    { FUN_004131a0, FUN_00413680, 40, 0, 0, 3, 0 },
    { FUN_00415dc0, FUN_00417030, 216, 0, 0, 2, 0 },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/antique/anm/if_s_kot_01.anm" },
    { FUN_00410e70, fclShopTitleNoDraw, 16, 0, FUN_00410d30, 1, "facility/antique/anm/if_s_kot_02.anm" },
};
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack0[6] = // 006b1a20
{
    { 0, 9, 1 },
    { 5, 11, 1 },
    { 9, 0, 5 },
    { 5, 5, 3 },
    { 5, 6, 5 },
    { 5, 7, 5 },
};
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack1[6] = // 006b1a50
{
    { 0, 9, 4 },
    { 0, 11, 36 },
    { 0, 12, 1 },
    { 0, 0, 10 },
    { 0, 5, 4 },
    { 0, 6, 10 },
};
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack2[11] = // 006b1a80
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack4[10] = // 006b1ae0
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack6[10] = // 006b1b30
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack7[10] = // 006b1b80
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack8[9] = // 006b1bd0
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack9[9] = // 006b1c20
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack10[11] = // 006b1c70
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack11[6] = // 006b1cd0
{
    { 0, 8, 10 },
    { 8, 8, 5 },
    { 0, 3, 24 },
    { 5, 4, 25 },
    { 0, 6, 20 },
    { 10, 6, 21 },
};
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack12[8] = // 006b1d00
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack13[10] = // 006b1d40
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack14[6] = // 006b1d90
{
    { 0, 8, 10 },
    { 8, 8, 5 },
    { 5, 3, 23 },
    { 0, 4, 26 },
    { 0, 6, 22 },
    { 10, 6, 19 },
};
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack15[8] = // 006b1dc0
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack16[10] = // 006b1e00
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
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack17[4] = // 006b1e50
{
    { 0, 8, 10 },
    { 0, 1, 11 },
    { 0, 4, 26 },
    { 0, 6, 22 },
};
static FclShopTitleEvent sFclShopTitleEventsAntiqueTrack18[4] = // 006b1e70
{
    { 10, 8, 5 },
    { 0, 1, 6 },
    { 0, 4, 25 },
    { 8, 6, 21 },
};
static FclShopTitleTrack sFclShopTitleTracksAntique[19] = // 006b1e90
{
    { sFclShopTitleEventsAntiqueTrack0, 6 },
    { sFclShopTitleEventsAntiqueTrack1, 6 },
    { sFclShopTitleEventsAntiqueTrack2, 11 },
    { 0, 0 },
    { sFclShopTitleEventsAntiqueTrack4, 10 },
    { 0, 0 },
    { sFclShopTitleEventsAntiqueTrack6, 10 },
    { sFclShopTitleEventsAntiqueTrack7, 10 },
    { sFclShopTitleEventsAntiqueTrack8, 9 },
    { sFclShopTitleEventsAntiqueTrack9, 9 },
    { sFclShopTitleEventsAntiqueTrack10, 11 },
    { sFclShopTitleEventsAntiqueTrack11, 6 },
    { sFclShopTitleEventsAntiqueTrack12, 8 },
    { sFclShopTitleEventsAntiqueTrack13, 10 },
    { sFclShopTitleEventsAntiqueTrack14, 6 },
    { sFclShopTitleEventsAntiqueTrack15, 8 },
    { sFclShopTitleEventsAntiqueTrack16, 10 },
    { sFclShopTitleEventsAntiqueTrack17, 4 },
    { sFclShopTitleEventsAntiqueTrack18, 4 },
};
static FclShopTitleLayout sFclShopTitleLayouts[9] = // 006b1f30
{
    { sFclShopTitleTracksWeapon, 6, sFclShopTitleDefsWeapon, 10 },
    { sFclShopTitleTracksAccessory, 6, sFclShopTitleDefsAccessory, 13 },
    { sFclShopTitleTracksDrugstore, 6, sFclShopTitleDefsDrugstore, 13 },
    { sFclShopTitleTracksCompany, 5, sFclShopTitleDefsCompany, 8 },
    { sFclShopTitleTracksAntique, 19, sFclShopTitleDefsAntique, 13 },
    { sFclShopTitleTracksAccessory, 6, sFclShopTitleDefsAccessory, 13 },
    { sFclShopTitleTracksAccessory, 6, sFclShopTitleDefsAccessory, 13 },
    { sFclShopTitleTracksAccessory, 6, sFclShopTitleDefsAccessory, 13 },
    { sFclShopTitleTracksAccessory, 6, sFclShopTitleDefsAccessory, 13 },
};

// FUN_003d5420
s32 fclCombine003d5420(int unused)
{
    FclBankWork* owner;
    NmNode* task;
    FclTitleNodeWork* work;

    task = 0;
    owner = (FclBankWork*)FUN_003c5460(gFclBankContext);
    if (owner != 0) {
        task = owner->nodes[4];
    }
    if (task == 0) {
        return 0;
    }
    work = (FclTitleNodeWork*)FUN_003c5470(task);
    FUN_00401420(work->title, &sFclShopTitleLayouts[7]);
    return 0;
}

// FUN_003d54a0
s32 fclCombine003d54a0(int unused)
{
    FclBankWork* owner;
    NmNode* task;
    FclTitleNodeWork* work;

    task = 0;
    owner = (FclBankWork*)FUN_003c5460(gFclBankContext);
    if (owner != 0) {
        task = owner->nodes[4];
    }
    if (task == 0) {
        return 1;
    }
    work = (FclTitleNodeWork*)FUN_003c5470(task);
    return FUN_004014e0(work->title) != 0;
}
