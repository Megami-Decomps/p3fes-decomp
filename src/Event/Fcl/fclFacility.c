/* The facility menu, shop and fusion code compiles as one retail unit. */
#include "g_flags.h"
#include "Event/Fcl/fclCombineIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Event/Fcl/fclShopBgIds.h"
#include "Event/Fcl/fclShopIds.h"
#include "Event/Fcl/fclStatusIds.h"
#include "GameIds/equipTypes.h"
#include "nmCmdListIds.h"
#include "Event/Fcl/fclShopPacks.h"
#include "Event/Fcl/fclNmPredicates.h"
#include "Event/Fcl/fclRetailCalls.h"
/* Retail view (config/retail_view_allowlist.txt): 003F9C38 calls 0016F630 and 003F9C40 tests its full v0 without andi, though the callee
 * returns lhu (0016F65C, 0016F68C, 0016F6D4, 0016F710): the unit saw an int result. Main/g_data.h carries the true u16 type. */
s32 datGetEquipmentId();
#include "Event/Fcl/fclPublic.h"
#include "temporary.h"
#include "include_asm.h"
#include "Event/Fcl/fclMiscTypes.h"
#include "Event/Fcl/fclMisc.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "Scene/resrcManager.h"
#include "nmSequence.h"
#include "Kosaka/k_assert.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Event/Fcl/fclShopTypes.h"
#include "Event/Fcl/fclMiscTwinTypes.h"
#include "Event/Fcl/fclCombineList.h"
#include "h_cdvd.h"
#include "h_cdvdFiles.h"
#include "frTagTable.h"
#include "h_perefect2.h"
#include "h_dbprt.h"
#include "h_maestro.h"
#include "uttmx.h"
#include "h_pad.h"
#include "itfMesRecords.h"
#include "itfMesHandle.h"
#include "itfMesIds.h"
#include "frFontIds.h"
#include "rw/rwcore.h"
#include "rw/rtquat.h"
#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Event/Fcl/fclShopDraw.h"
#include "Event/Fcl/fclShop.h"
#include "libm.h"
#include "Event/Fcl/fclShopFlowTypes.h"
#include "Event/Fcl/fclShopStock.h"
#include "pcId.h"
#include "datCalendar.h"
#include "Main/datScenario.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "sce/eetypes.h"
#include "sce/eestruct.h"
#include "Event/Fcl/fclDrawSpriteTypes.h"
#include "Event/Fcl/fclShopBgTypes.h"
#include "Main/Battle/Data/datPersona.h"
#include "h_fade.h"
#include "h_snd.h"
#include "h_cutin.h"
#include "Main/admini.h"
#include "Script/scrTraceCode.h"
#include "rw/rwplcore.h"

extern u8 datGetEquipmentEffect(s16 pcId, s32 equipmentIdx);
extern u16 datGetEquipmentAttack(s16 pcId, s32 slot);
extern u16 datGetEquipmentAccuracy(s16 pcId, s32 slot);
extern u16 datGetEquipmentDefense(s16 pcId, s32 equipmentIdx);
extern u16 datGetEquipmentEvasion(s16 pcId, s32 slot);

/* Shared declarations for the retail facility translation unit. */
typedef int (*code)(...);
NmNode* nmListFindNodeById(NmContext* ctx, NmList* list, u32 id);
typedef unsigned char byte;
typedef struct FclSelectionSnapshot FclSelectionSnapshot;
typedef struct FclAnimationRecord FclAnimationRecord;
typedef struct FclResourceNode FclResourceNode;
typedef struct FclResourceMeta FclResourceMeta;
typedef struct FclResourceData FclResourceData;
typedef struct FclDrawCallbackData FclDrawCallbackData;
typedef struct FclAnimationState FclAnimationState;
typedef struct FclTextRecord FclTextRecord;
typedef struct FclTextFallbackData FclTextFallbackData;
typedef struct FclTextResourceData FclTextResourceData;
typedef struct FclTextResourceMeta FclTextResourceMeta;
typedef struct FclSoundLookup FclSoundLookup;
typedef struct FclParticle {
    u32 source;                         /* 0x00 */
    s16 x;                              /* 0x04 */
    s16 y;                              /* 0x06 */
    u8 alpha;                           /* 0x08 */
    s8 direction;                       /* 0x09 */
    u16 timer;                          /* 0x0a. Frames until the particle is reused */
    s8 spin;                            /* 0x0c */
    u8 delay;                           /* 0x0d. Frames before the particle starts moving */
    s16 angle;                          /* 0x0e */
} FclParticle;
typedef struct FclDb650TextData FclDb650TextData;
typedef struct FclDb650Result FclDb650Result;
typedef struct FclDrawResult FclDrawResult;
typedef struct FclDrawCallbackRecord FclDrawCallbackRecord;
struct FclDrawCallbackRecord {
    s32 x;                                 /* 0x000 */
    s32 y;                                 /* 0x004 */
    s16 alpha;                             /* 0x008 */
    s16 flags;                             /* 0x00a */
    FclList* work;                         /* 0x00c */
    FclNodeData* candidate_data;           /* 0x010 */
    NmContext* owner;                       /* 0x014 */
    FclTaskLink* candidate;                /* 0x018 */
};
typedef struct {
    u8 auStack_f0[32];
    u8 auStack_d0[32];
    u32 *apuStack_b0[18];
    u32 _pad_table[2];
    u32 auStack_60[6];
    float uStack_48;
    float uStack_44;
    float uStack_40;
    u32 _pad_38;
    float uStack_38;
    float uStack_34;
    float uStack_30;
    float uStack_2c;
    float uStack_28;
    u32 _pad_20;
    float uStack_20;
    float uStack_1c;
    float uStack_18;
    u32 _pad_10;
    float uStack_10;
    float uStack_c;
    float uStack_8;
    u32 _pad_end;
} FclShopStack;
typedef struct {
    s16 *entries;
    u32 count;
} FclShopDrawGroup;

typedef struct {
  float x;
  float y;
  float z;
} FclDrawSpriteVec3;
typedef struct KwlnTask KwlnTask;
typedef struct FclShopStatus
{
    u8 pad_00[0x08];
    u32 flags;       // 0x08
    u8 pad_0c[0x08];
    s16 stats[4];    // 0x14
} FclShopStatus;
typedef struct FclShopMenuData
{
    u8 pad_00[0x1c];
    FclShopStatus* status; // 0x1c
} FclShopMenuData;
typedef struct FclSpriteRecord {
    u32 flags; /* 0x00, bit 1 enables the draw */
    u32 pad_04;
    s16 x; /* 0x08 */
    s16 y; /* 0x0a */
    s16 alphaSource; /* 0x0c */
    s16 pad_0e;
    f32 scale; /* 0x10 */
    u16 pad_14;
    u16 fade; /* 0x16 */
} FclSpriteRecord;
typedef struct FclSpriteObject {
    u8 pad_00[0x0c];
    FclSpriteRecord* record; /* 0x0c */
} FclSpriteObject;
struct FclSelectionSnapshot {
    byte values[8];
};
struct FclAnimationRecord {
    byte enabled;                       /* 0x000 */
    byte pad01[0x1b];                   /* 0x001 */
};
struct FclAnimationState {
    u32 flags;                          /* 0x000 */
    byte pad04[0x10];                   /* 0x004 */
    NmContext* task;                     /* 0x014 */
    byte pad18[0x58];                   /* 0x018 */
    void* ui;                           /* 0x070 */
};
struct FclTextRecord {
    byte pad00[2];                        /* 0x000 */
    s16 text_id;                          /* 0x002 */
    byte format_value;                    /* 0x004 */
};
struct FclTextFallbackData {
    byte pad00[8];                        /* 0x000 */
    s16 fallback_text_ids[1];             /* 0x008 */
};
struct FclTextResourceData {
    byte pad00[4];                        /* 0x000 */
    u32 partnerMask;                   /* 0x004 */
    FclTextRecord* active_record;         /* 0x008 */
    byte pad0c[0x5c];                     /* 0x00c */
    FclTextFallbackData* fallback;        /* 0x068 */
    FclTextRecord* item_records[1];       /* 0x06c */
};
struct FclTextResourceMeta {
    byte pad00[0x1c];                     /* 0x000 */
    FclTextResourceData* data;            /* 0x01c */
};
struct FclSoundLookup {
    byte pad00[2];                        /* 0x000 */
    s16 text_id;                          /* 0x002 */
    byte text_style;                      /* 0x004 */
    byte pad05[0x2f];                     /* 0x005 */
};
struct FclResourceNode {
    byte pad00[0x14];                   /* 0x000 */
    FclResourceMeta* meta;              /* 0x014 */
};
struct FclResourceMeta {
    byte pad00[0x1c];                   /* 0x000 */
    FclResourceData* data;              /* 0x01c */
};
struct FclResourceData {
    byte pad00[0x0c];                   /* 0x000 */
    byte input[0x54];                   /* 0x00c */
    FclPanelStream* callback_target;   /* 0x060 */
    u32 mode_flags;                     /* 0x064 */
    byte pad68[4];                      /* 0x068 */
    DatPersonaWork* selection_values[1]; /* 0x06c */
};
struct FclCombineArc {
    NmContext *owner;                      /* 0x000 */
    NmContext* list;                  /* 0x004 */
};
/* 0x10 */
typedef struct FclParticleSet {
    u32 flags;                          /* 0x000. 2 mirrors the spawn direction */
    s8 spawnDirection;                  /* 0x004 */
    u8 alpha;                           /* 0x005 */
    s16 frame;                          /* 0x006 */
    s16 interval;                       /* 0x008 */
    byte pad0a[2];                      /* 0x00a */
    FclParticle particle[64];           /* 0x00c */
    u32 count;                          /* 0x40c */
} FclParticleSet;
typedef struct FclParticleDraw {
    byte pad00[0x10];
    s32 mode;
    s16 x;
    s16 y;
    byte pad18[0xe];                   /* 0x000 */
    s16 alpha;                          /* 0x026 */
    byte pad28[0x0c];                   /* 0x028 */
    FclParticleSet* set;                /* 0x034 */
} FclParticleDraw;
struct FclDrawCallbackData {
    s32 callback_arg0;                  /* 0x000 */
    s32 callback_arg1;                  /* 0x004 */
    s16 callback_arg2;                  /* 0x008 */
    s16 flags;                          /* 0x00a */
    FclList* work;                      /* 0x00c */
    FclResourceData* resource_data;     /* 0x010 */
    NmContext* owner;                    /* 0x014 */
    FclResourceNode* node;              /* 0x018 */
};
struct FclDb650TextData {
    byte pad00[2];                         /* 0x000 */
    u16 glyph_index;                       /* 0x002 */
    byte decimal_value;                    /* 0x004 */
};
struct FclDb650Result {
    byte pad00[0x10];                      /* 0x000 */
    s32 mode;                              /* 0x010 */
    s16 x;                                 /* 0x014 */
    s16 y;                                 /* 0x016 */
    byte pad18[0x0e];                      /* 0x018 */
    s16 alpha;                             /* 0x026 */
    byte pad28[0x0c];                      /* 0x028 */
    FclDb650TextData* text_data;           /* 0x034 */
};
struct FclDrawResult {
    byte pad00[0x10];                      /* 0x000 */
    s32 mode;                              /* 0x010 */
    s16 x_offset;                          /* 0x014 */
    s16 y_offset;                          /* 0x016 */
    byte pad18[0x0e];                      /* 0x018 */
    s16 alpha_scale;                       /* 0x026 */
};
u32 fclMiscRequestSlotLoad(FclAssistManager* work, s32 slotIndex);
u32 fclMiscUpdateSlotLoads(FclAssistManager* work);
u32 fclMiscMarkSlotForRelease(FclAssistManager* work, s32 slotIndex);
void* fclMiscUpdateMsgAssistTask(KwlnTask* task);
u32 fclMiscUpdateRequest(FclAssistManager* work, FclMiscRequest* request);
u8 fclMiscCreateAssistWindow(NmMesWindow* handle, BmdHeader* resource);
u32 fclMiscOpenAssistRequestMessage(NmMesWindow* handle, u32 assistSlot, u32 messageIndex);
void fclMiscApplyMessageLayout(s32 window);
u8 fclMiscShowMessage(u32 recordIndex);
int psStatusUpdateNop(void);


void psStatusSpriteInit(FclMiscScreenWork* work);
void* psStatusUpdateTask(KwlnTask *task);
void* psStatusUpdateDrawLowTask(KwlnTask* task);
void* psStatusUpdateDrawHighTask(KwlnTask* task);
void psStatusDestroyTask(KwlnTask* task);
u32 psStatusDrawSprite(int x, int y, float depth, u32 color, u32 frame, s16 pivotX, u16 pivotY, float angle, float scaleX, float scaleY, MaestroBlobNode* spriteSet);
void psStatusDrawComparePreview(FclMiscScreenWork *work);
void psStatusDrawTabStrip(FclMiscScreenWork *work);
void psStatusDrawNumberGlyph(s32 x, s32 y, f32 depth, u32 unusedColor, s32 align, s32 index, s32 line, s32 lineCount, void *userData);
void psStatusDrawLowCombine(FclMiscScreenWork* work);
void psStatusDrawHighCombine(FclMiscScreenWork *work);
void psStatusDrawLowBook(FclMiscScreenWork* work);
void psStatusDrawHighBook(FclMiscScreenWork *work);
void psStatusDrawLowAntique(void);
void psStatusDrawHighAntique(FclMiscScreenWork *work);
void psStatusDrawLowBattle(void);
void psStatusDrawHighBattle(FclMiscScreenWork *work);
void psStatusDrawLowShuffle(void);
void psStatusDrawHighShuffle(FclMiscScreenWork *work);
void* psModelDummyUpdateTask(KwlnTask* task);

u32 psModelSetPersona(KwlnTask* task, u16 personaId);
void psModelAddFlags(KwlnTask* task, s32 flags);
void psModelClearFlags(KwlnTask* task, s32 flags);

void* psModelUpdateTask(KwlnTask *task);
s32 psModelRender(FclMiscEffectWork *work);
s16 fclBankManagerAllocBank(NmNode *node);
NmNode* fclBankManagerRequest(s32 id, s32 mask);
void fclBankManagerUpdateSlots(void);

void fclCombineDrawScreenPanel(FclPanelStream* stream, void* payload, void* context);
u32 fclCombineUpdateSequence(void* contextArg);

extern int nmStepDone(void);

void** fclCombineRootListStart(void);
void fclCombineRootListDrawCard(FclPanelStream* stream, void* payload, void* context);


u32 fclCombineMatchRecipe(FclCombineMatch *match, FclCombineRecipe *recipe, s32 required, FclCombineSlot *slots);
s32 fclCombineMatchRecipeByIndex(FclCombineMatch* match, s32 spread, s32 index, FclCombineSlot* slots);

u32 fclCombineMatchMaterials(FclCombineRecipe *recipe, s16 requiredMaterials, u16 *materials, s32 materialCount, s16 *matchedCount);
u32 fclCombineIsResultAllowed(u32 personaId);

s32 fclCombineGetSocialLinkPromptMessage(u32 personaId);
u8 fclCombineGetTriangleArcana(DatPersonaWork *first, DatPersonaWork *second, DatPersonaWork *third);
u8 fclCombineFuseSpecial(DatPersonaWork *result, s32 spread, u16 *ids, s32 materialCount);
u32 fclCombineFuseNormal(DatPersonaWork *result, u16 firstId, u16 secondId);
u32 fclCombineFuseTriangle(DatPersonaWork *persona, DatPersonaWork *first, DatPersonaWork *second, DatPersonaWork *third);
u8 fclCombineFuse(DatPersonaWork* persona, s32 kind, FclCombineEntry** inputs);
u8 fclCombineBuildResult(FclCombineResult* result, s32 kind, FclCombineEntry** inputs);
u32 fclCombineRollAccident(s32 accidentMode);
s32 fclCombineCarryInheritedSkills(FclCombineResult* result, FclCombineResult* source);

u32 fclCombineRollHeartItem(DatPersonaWork *persona);
void fclCombineInheritSkills(DatPersonaWork *persona, DatPersonaWork **inputs, s32 count);
u16 fclCombinePickAtOrAboveWithTopFallback(u8 arcana, u8 level, u16 *ingredientIds);
u16 fclCombinePickAtOrBelowWithTopFallback(u8 arcana, u8 level, u16 *ingredientIds);

u32 fclCombineGetNormalPartnerMask(FclCombineSlot* slots, s32 index);

u32 fclPanelStreamStepNode(void* context, void* nodeArg);
FclPanelNode *fclCombineArcGetSelected(FclCombineArc *context);
void fclCombineArcDrawItem(FclCombineArc *context, FclPanelNode *node);

void fclCombineListGetPanelPreset(FclPanelMotion* out, s32 row, s32 column, s32 delay);

void fclShopStart(s32 mode);
void fclShopCreateTasks(u32 mode);
void* fclShopUpdateTask(KwlnTask *task);
void* fclShopUpdateDrawTask(KwlnTask *task);
void* fclShopUpdateDraw2Task(KwlnTask *task);
u32 fclShopScriptWaitCheck(void);
NmContext *fclShopGetContext(void);
void fclShopCreateContext(s32 mode);
void fclShopReleaseResources(NmContext* ctx);
void fclShopDestroy(void);
u32 fclShopIsActive(void);
u32 fclShopUpdateContext(void);
void fclShopPlayScreenPanel(FclShopMain *shop, u32 slot, u32 phase);
void fclShopSpawnParticles(FclParticleSet* set, u32 source, char direction, int count, int magnitude);
void fclShopUpdateParticle(FclParticleSet* set, FclParticle* particle);
void fclShopDrawParticles(FclParticleDraw* draw);
void fclShopDrawScreenPanel(FclPanelStream* unused, void* payload, void* context);
u32 fclShopDrawContext(void);
u32 fclShopHasStockOfferFlag(void);
u32 fclShopGetMode(void);
u32 fclShopTestAnyFlags(u32 mask);
u32 fclShopUpdateSequence(void* contextArg);
void fclShopLoadNodeStart(FclShopMain* shop);
u32 fclShopLoadNodeTakeResult(FclShopMain* shop);
NmNode* fclShopRootNodeStart(FclShopMain* shop);
u32 fclShopRootNodeTakeResult(FclShopMain* owner);
u32 fclShopRootNodeUpdateRequestMenu(NmContext* ctx, NmNode* node);
void fclShopRootNodeResume(s32 enabled);
NmNode* fclShopBuyNodeStart(FclShopMain* owner);
u32 fclShopBuyNodeTakeResult(FclShopMain* owner);
u32 fclShopBuyNodeResume(int command);
NmNode* fclShopSellNodeStart(FclShopMain* owner);
u32 fclShopSellNodeTakeResult(FclShopMain* owner);
void fclShopSellNodeResume(s32 enabled);
NmNode* fclShopArmsCombineNodeStart(FclShopMain* owner);
u32 fclShopArmsCombineNodeTakeResult(FclShopMain* owner);
void fclShopArmsCombineNodeResume(s32 enabled);
NmNode* fclShopTradeNodeStart(FclShopMain* owner);
u32 fclShopTradeNodeTakeResult(FclShopMain* owner);
void fclShopTradeNodeResume(s32 enabled);
NmNode* fclShopQuestNodeStart(FclShopMain* owner);
u32 fclShopQuestNodeTakeResult(FclShopMain* owner);
NmNode* fclShopQuestCancelNodeStart(FclShopMain* owner);
u32 fclShopQuestCancelNodeTakeResult(FclShopMain* owner);
NmNode* fclShopBookNodeStart(FclShopMain* owner);
u32 fclShopBookNodeTakeResult(FclShopMain* owner);
NmNode* fclShopBookRegistNodeStart(FclShopMain* shop);
u32 fclShopBookRegistNodeTakeResult(FclShopMain* owner);
NmNode* fclShopHelpNodeStart(FclShopMain* owner);
u32 fclShopHelpNodeTakeResult(FclShopMain* owner);
NmNode* fclShopTalkNodeStart(FclShopMain* owner);
u32 fclShopTalkNodeTakeResult(FclShopMain* owner);
void fclShopMoneyNodeStart(FclShopMain* shop);
void fclShopMoneyNodeRequestSlide(int fadeType);
void fclShopMoneyNodeSetPrice(u32 price);
u32 fclShopMoneyNodeGetDisplayed(void);
void fclShopSubtitleNodeStart(FclShopMain* shop);
u32 fclShopSubtitleNodeRequestTransition(u32 type);
void fclShopBgNodeStart(FclShopMain* shop);
u32 fclShopBgNodeStartLayout(s32 unused);
s32 fclShopBgNodeIsLayoutReady(s32 unused);
void fclShopBgNodeSetTarget(u32 unused, s32 value);
/* Both 003E7BB0 and 003EB540 pass zero in a0. */
u32 fclShopBgNodeIsDispatchingEvents(s32 reserved);


s32 fclShopGetFirstVisitMessageId(s32 shopMode);
s32 fclShopGetFirstVisitFlagId(s32 shopMode);
FclShopStockRow * fclShopFindStockRow(FclShopStockList *list, s32 mode, s32 *cursor);

u32 fclShopHasDiscountRow(s32 shopIndex);

u32 fclShopCheckAvailability(FclShopAvailability *rule, s32 mode);
FclShopLineRow * fclShopPickLine(FclShopLineList *list, u32 mode);
s32 fclShopPickGreetingMessage(s32 shopIndex);

s32 fclShopAddSocialLinkPoints(int type, u32 id);
/* Fcl passes the full ID at 003F0D60, 003F1720, 003F1830, 003F1910 and 003F1BA0; 00170ED0 narrows it. */
void *datGetItemRecord();
void *datGetWeaponRecord(s16 itemId);
u32 datGetItemCategory(s16 itemId);
u32 fclShopGetItemMessageTier(s32 itemId);
s32 fclShopGetAfterPurchaseMessageId(s32 shopIndex, s16 itemId);
s32 fclShopGetLinkRankMessageId(s32 shopIndex, s32 index);
u32 fclShopHasPendingLinkRankUp(s32 shopIndex);
void fclShopStartOrRankUpSocialLink(s32 shopIndex);
s32 fclShopAddMoney(s32 unitAmount, s32 quantity);
s32 fclShopAddEquipmentRecord(void *record);
/* 003E9F20 and 003EA10C pass the full quantity word; the callee narrows per use. */
u32 fclShopAddItem(u32 itemId, s32 amount);

u32 fclShopCountOwned(s32 itemId);
u32 fclShopPackItemAttrs(u32 mask);
void fclShopMakeItemFromId(FclShopItem *item,u32 itemId);
u32 fclShopMakeItemFromEquipSlot(s32 pcId, FclShopItem *item, s32 slot);
s32 fclShopMakeItemFromConsumable(FclShopItem *item, s32 itemId);
u32 fclShopApplyStockDiscount(NmContext *owner, const FclShopStockRow *stock);
u32 fclShopReadOfferFlags(void);
u32 fclShopAddStockRowItems(NmContext *owner, const FclShopStockRow *stock, u32 listFlags);
u32 fclShopAddEntryListItems(NmContext *owner, const FclShopListEntry *stockEntries, s32 count, u32 flags);

u32 fclShopRefreshRowState(FclShopListOwner *owner, FclShopListLink *link);
u32 fclShopHasBuyableItems(NmContext *owner, s32 shopIndex, u32 options);
s32 fclShopCompareListRows(const void *leftEntry, const void *rightEntry);

NmContext *fclShopCreatePreviousStockList(s32 title, u32 flags);

void fclShopListDrawPanelWeapon(s32 x, s32 y, u32 alpha, void* context);
void fclShopListDrawPanelAccessory(s32 x, s32 y, u32 alpha, void* context);
void fclShopListDrawPanelDrugstore(s32 x, s32 y, u32 alpha, void* context);
u32 nmCmdListGetDisplayState(NmContext *ctx);
void fclShopListDrawPanelCompany(s32 x, s32 y, u32 alpha, void* context);
s32 fclShopDrawAntiquePanelFrame(s32 x, s32 y, s32 alpha, s32 style, NmContext *unused, const FclShopPanelPose *pose);
void fclShopListDrawPanelAntique(s32 x, s32 y, u32 alpha, void* context);
void fclShopDrawListRow(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, u32 mode);
void fclShopDrawFusionPersonaRow(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, u32 mode);
void fclShopDrawWeaponStats(u32 x, u32 y, u32 alpha, NmContext *unused, NmNode *node);
void fclShopDrawAccessoryStats(s32 x, s32 y, u32 alpha, NmContext *unused, NmNode *node);
void fclShopDrawDrugstoreEffects(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node);
void fclShopDrawEquipCompare(s32 x, s32 y, s32 alpha, NmContext *unused, NmNode *selected);
void fclShopDrawEquipCompareAntique(s32 x, s32 y, s32 alpha, s32 style, NmContext *owner, NmNode *selected);
void fclShopDrawAntiqueItemStats(s32 x, s32 y, s32 alpha, NmContext *unused, NmNode *node);
void fclShopDrawMaterialRows(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *selected);
void fclShopDrawOwnedCount(int x,int y,u32 alpha,FclShopListOwner *owner,FclShopListLink *link);
void fclShopDrawOwnedCountAntique(s32 x, s32 y, u32 alpha, s32 mode, NmContext *owner, NmNode *node);
u32 datGetFixedEffect(s16 id);
void fclShopDrawItemDescription(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node);
void fclShopDrawItemDescriptionAntique(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node);
void fclShopListDrawRowFadeIn(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void fclShopListDrawRowFadeOut(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void fclShopListDrawRowShown(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void fclShopListDrawRowDefault(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopListDrawRowWeapon(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopListDrawRowAccessory(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopListDrawRowDrugstore(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopListDrawRowCompany(s32 x, s32 y, u32 alpha, void* context, void* node);
typedef void (*FclShopStockDraw)(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, u32 mode);
void fclShopListDrawRowAntique(s32 x, s32 y, u32 alpha, void* context, void* node);
u32 fclShopPassesSellIdFilter(u16 itemId);
u32 fclShopAddOwnedEquipRows(FclShopListOwner *owner,u32 mask);

s32 fclShopCompareSellRows(const void *leftEntry, const void *rightEntry);

u32 fclShopListUpdateIsClosed(NmContext *task);
void fclShopListUpdateWeapon(void* context);
void fclShopListUpdateAccessory(void* context);
void fclShopListUpdateDrugstore(void* context);
void fclShopListUpdateCompany(void* context);
void fclShopListUpdateAntique(void* context);

int fclShopQuantityReadBuyInput(FclShopQuantity *quantity);
int fclShopQuantityReadSellInput(FclShopQuantity *quantity);

u32 fclShopComparisonDrawWeapon(FclShopComparison *comparison);
u32 fclShopComparisonDrawAccessory(FclShopComparison *comparison);

void fclShopComparisonDrawBackdrop(s32 unusedX, s32 unusedY, s32 alpha, s32 unusedFlags, void *unusedState);
void fclShopEquipListDrawPanelWeapon(s32 unusedX, s32 unusedY, u32 alpha, void* context);
void fclShopEquipListDrawRowFrameWeapon(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void fclShopEquipListDrawRowStatsWeapon(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void fclShopEquipListDrawRowWeapon(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopEquipListDrawPanelAccessory(s32 unusedX, s32 unusedY, u32 alpha, void* context);
void fclShopEquipListDrawRowFrameAccessory(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void fclShopEquipListDrawRowAccessory(s32 x, s32 y, u32 alpha, void* context, void* node);
s32 fclShopFillEquipmentMemberList(s32 mode, FclShopPartyList *party);

u32 fclShopDestroyEquipmentMemberRow(void* unused0, void* node);

void fclShopPartyListDrawPanel(FclPanelStream* stream, void* payload, void* context);

NmContext *fclShopCreateEquipList(s32 mode, s32 pcId);
u32 fclShopPartyMemberListStep(FclShopListOwner *task);
u32 fclShopHasFusionMaterials(void);

u32 fclShopArmsCombineBaseListStep(FclShopListOwner *task);
u32 fclShopFillWeaponFusionPersonaRows(NmContext* task, FclShopItem *item, s32 unused);
u32 fclShopMarkFusionPersonaRow(NmContext* task, FclShopListLink *link);

u32 fclShopArmsCombinePersonaListStep(FclShopListOwner *task);
u32 fclShopAddOfferRows(FclShopListOwner *owner,FclShopOfferList *list,int unused);
u32 fclShopRefreshOfferRow(FclShopListOwner *owner, FclShopListLink *selected);

NmContext *fclShopCreatePreviousTradeOfferList(s32 title, s32 alt);
void fclShopMarkChangedOfferRows(NmContext *menu,NmContext *filter);

void fclShopMenuDrawEntry(s32 x, s32 y, s32 depth, s32 alpha, f32 scale, s16 sprite, s16 row, u32 flags);
s32 fclShopMenuDrawFlash(s32 x, s32 y, FclShopFadeRow* row);
void fclShopMenuUpdateRowAvailability(FclShopListOwner *owner, FclShopListLink *firstLink);

void fclShopMenuDrawPanelDefault(s32 x, s32 y, u32 alpha, void* context);
void fclShopMenuDrawPanelDrugstore(s32 x, s32 y, u32 alpha, void* context);
void fclShopMenuDrawPanelAntique(s32 x, s32 y, u32 alpha, void* context);
void fclShopMenuDrawRowSelected(s32 x, s32 y, s32 alpha, FclShopListOwner* owner, FclShopListLink* link);
void fclShopMenuDrawRow(s32 x, s32 y, u32 alpha, void* context, void* node);

void* fclShopMiscUpdateDrawBgLowTask(KwlnTask* task);
void* fclShopMiscUpdateDrawBgHighLowTask(KwlnTask* task);
void* fclShopMiscUpdateDrawBgHighTopTask(KwlnTask* task);

u32 fclShopGetPersonaStatMask(void *persona);
int fclShopGetFusionEquipmentUnlockFlag(u16 id);
NmNode *nmCmdListCursorUp(NmContext *ctx);
NmNode *nmCmdListCursorDown(NmContext *ctx);
u8 datPersonaAddHeroPersonaCopy(DatPersonaWork *source);
/* 003E7A90 loads an unsigned halfword and 003EB748 loads a signed one. */
u32 fclShopIsFusionUnlockFlagUnset(s32 id);
u32 fclShopUnlockFusionEquipment(u16 id);
u32 fclShopFindWeaponFusionResultId(s16 itemId, DatPersonaWork *persona, s16 *outSkill);
FclShopRange * fclShopFindLevelRange(FclShopRangeTable *table, DatPersonaWork *persona);
FclShopStageRow * fclShopFindStageRow(DatPersonaWork *persona);
FclShopSlotRow * fclShopFindPersonaOverrideRow(DatPersonaWork *persona);

void fclShopMakeItemFromSource(FclShopItemSource *source, FclShopItem *item);
void datSetShopDelivery(const void *source);
s32 datPersonaRemoveHeroPersonaById(u16 personaId);

u32 fclShopEquipSlotMatches(s32 packedItem, s32 equipType, u32 flags, s32 slot);
u32 fclShopGiveEquipmentReward(int item,int quantity,u32 mode);
void fclShopSetRequestMessageVariables(s16 slot);
void fclShopSetRequestCurrentMessageVariables(s16 slot);
s16 fclShopPrepareRequestRewardMessage(u16 slot);
s16 fclShopPrepareRequestFeedbackMessage(u16 slot);


u32 fclShopHasExpiredRequest(void);
s32 fclShopRemoveExpiredRequests(void);
s16 fclShopGetRequestTitleMessageId(s16 slot);
s16 fclShopGetRequestDescriptionMessageId(s16 slot);
s16 fclShopGetRequestRewardMessageId(s16 slot);
s16 fclShopGetRequestFeedbackMessageId(s16 slot);
FclShopAvailability * fclShopGetRequestAvailability(s16 requestId);
FclShopRequirement * fclShopGetRequestRequirement(s16 requestId);
u32 fclShopGetRequestRewardMoney(s16 requestId);
u32 fclShopGetRequestFeeBase(s16 slot);

u32 fclShopHasReportableRequest(s16 *ids, s32 count);
u32 fclShopRequestProcessReward(s16 requestId, s32 claim);
DatPersonaWork *datPersonaTryAddHeroPersona(u16 personaId);
u32 datIsKeyItemId(u16 itemId);
void datAddKeyItem(u32 itemId);
s32 datCheckMoneyAfterAdd(s32 amount);
u32 fclShopRequestTestOrConsumeRequirement(s16 requestId, s32 consume);
void fclShopSetRequestActiveFlag(s16 slot, u32 enabled);
void fclShopCompleteRequest(s32 requestId);
void fclShopFillRequestRows(FclShopListOwner *owner);
void fclShopRequestListStartPanels(NmContext *task, u32 mode, u32 side);

s32 fclShopRequestListNodeExit(u32 unused0, FclShopListLink *link);

s32 fclShopCompareRequestRows(const void *leftEntry, const void *rightEntry);
void fclShopSortRequestList(FclShopListOwner *owner);

void fclShopDrawRequestRow(s32 x, s32 y, s32 alpha, FclPanelNode *node, FclShopListOwner *owner, FclShopListLink *link, s32 selected);
void fclShopDrawRequestDetail(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, NmManager *manager, s32 selected);
void fclShopDrawCalendarHeader(int x,int y,u32 alpha);
void fclShopDrawRequestPanel(FclPanelStream *stream, FclPanelNode *node, void *userData);
void fclShopRequestListDrawPanel(s32 x, s32 y, u32 alpha, void* context);
void fclShopRequestListDrawItem(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopBookListStartPanels(NmContext *owner, s32 row, s32 side);
u32 fclShopFillBookRows(NmContext* list);
NmNode* nmCmdListAddItem(NmContext* ctx, u32 id, u32 workSize, const char* label);
u32 fclShopHasChangedRegisteredPersona(void);
s32 fclShopBookListNodeExit(u32 unused0, FclShopListLink *link);

void fclShopBookRegistListCommit(FclShopListOwner *owner);

s32 fclShopCompareBookRowsByLevel(const void *leftEntry, const void *rightEntry);
s32 fclShopCompareBookRowsByArcana(const void *leftEntry, const void *rightEntry);

s32 datGetCompendiumCompletionPercent(void);
void fclShopDrawBookGlyph(s32 x, s32 y, f32 depth, u32 color, s32 palette,
                  s32 glyph, s32 index, s32 length, void *userData);
void fclShopDrawBookListNode(FclPanelStream* unused, void* payload, void* context);
void fclShopBookDrawPersonaInfoPanel(FclPanelStream* unused, void* payload, void* context);
void fclShopBookListDrawPanel(s32 x, s32 y, u32 alpha, void* context);
void fclShopBookListDrawItem(s32 x, s32 y, u32 alpha, void* context, void* node);

void fclShopBookListDrawNop(FclShopListOwner *owner);
u32 fclShopGetDeadlineReminderMessageId(void);
void fclRowMenuAddRows(FclRowMenu *work,FclShopGatedList *list,s32 *slots);

void fclRowMenuNodeExit(u32 unused0, FclShopListLink *link);

void fclRowMenuDrawRows(FclPanelStream* stream, void* payload, void* context);
void fclRowMenuUpdateCallback(void* context);
void fclRowMenuDrawPanelCallback(s32 x, s32 y, u32 alpha, void* context);
void fclRowMenuDrawItemNoop(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclDrawTexturedRect(int x,int y,float depth,int width,int height,u32 color,s32 texture);
void fclDrawQuad(int x, int y, float depth, int width, int height, u32 color, s32 mode, s32 texture);

void fclDrawPackSpriteExKeepStates(s32 x, s32 y, f32 depth, s32 alpha, s32 spriteId, s32 flags, s32 originX, s32 originY, f32 rotation, f32 scaleX, f32 scaleY);
FclShopSpritePack * fclSpritePackCreate(const FclShopSpritePackFile *file);

u32 fclSpritePackDrawSprite(int x, int y, float depth, u8 alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack);
u32 fclSpritePackDrawSpriteEx(int x, int y, float depth, u8 alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack, int pivotX, int pivotY, float angle, float scaleX, float scaleY);
u32 fclSpritePackDrawSpriteExSkipStateSetup(int x, int y, float depth, int alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack, int pivotX, int pivotY, float angle, float scaleX, float scaleY);


void* H_Maestro_GetCampFontSpritePack(s32 font);
void fclDrawSpriteDrawNumberGlyph(s32 x, s32 y, f32 depth, u32 color, s32 paletteIndex, s32 spriteId,
                  s32 glyphIndex, s32 glyphCount, void *userData);
u32 fclShopBgAdvanceScrollStrip(FclShopBgManager *work, FclShopBgLayer *row, const FclShopBgEvent *event);
u32 fclShopBgDrawScrollStrip(FclShopBgManager* work, FclShopBgLayer* row);
u32 fclShopBgAdvanceAccessoryLogo(FclShopBgManager* unused, FclShopBgLayer* row, const FclShopBgEvent* event);
u32 fclShopBgDrawAccessoryLogo(FclShopBgManager* unused, FclShopBgLayer* row);
u32 fclShopBgAdvanceAccessoryDiscQuadrants(FclShopBgManager* unused, FclShopBgLayer* row, const FclShopBgEvent* event);
u32 fclShopBgDrawAccessoryDiscQuadrants(u32 unused, FclSpriteObject* object);
u32 fclShopBgAdvanceAccessoryBeadedRing(FclShopBgManager *work, FclShopBgLayer *row, const FclShopBgEvent *event);
u32 fclShopBgDrawAccessoryBeadedRing(u32 unused, FclShopBgObject *object);
u32 fclShopBgSetupMaestroRow(FclShopBgManager* work, FclShopBgLayer* row);
u32 fclShopBgDrawNone(FclShopBgManager* work, FclShopBgLayer* row);
u32 fclShopBgAdvanceMaestroRow(FclShopBgManager* work, FclShopBgLayer* row, const FclShopBgEvent* event);
u32 fclShopBgAdvanceMoneySync(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message);
u32 fclShopBgAdvanceSubtitleSync(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message);
u32 fclShopBgResumeNodeByMessage(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message);
u32 fclShopBgAdvanceWeaponNameTiles(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 fclShopBgDrawWeaponNameTiles(u32 unused0, FclShopBgObject *object);
u32 fclShopBgAdvanceWeaponBadges(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 fclShopBgDrawWeaponBadges(u32 unused, FclShopBgObject *object);
u32 fclShopBgAdvanceDrugstoreLayer(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 fclShopBgDrawDrugstoreLayer(u32 unused0, FclShopBgObject *object);
u32 fclShopBgAdvanceSchoolStoreKanji(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 fclShopBgDrawSchoolStoreKanji(u32 unused0, FclShopBgObject *object);
u32 fclShopBgAdvanceSchoolStoreSpinTiles(FclShopBgManager *unused, FclShopBgLayer *row, const FclShopBgEvent *event);
u32 fclShopBgDrawSchoolStoreSpinTiles(u32 unused0, FclShopBgObject *object);
u32 fclShopBgAdvanceAntiqueTitleGlyphs(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 fclShopBgDrawAntiqueTitleGlyphs(u32 unused, FclShopBgObject *object);
u32 fclShopBgAdvanceAntiqueSpin(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 fclShopBgDrawAntiqueSpin(u32 unused0, FclShopBgObject *object);
u32 fclShopBgAdvanceAntiqueSubmenuDecorations(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event);
void fclShopBgDrawAntiqueFusionBaseItemHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionBaseSpiralPair(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionBaseLowerFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionCandidateColumns(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionResultHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionPersonaHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionMaterialHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionItemName(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionCandidateTrim(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionConfirmLowerFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueLayout3ItemHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueItemTradeHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueItemTradeLowerFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueCardTradeHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueCardTradeLowerFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
u32 fclShopBgDrawAntiqueSubmenuDecorations(FclShopBgManager *title, FclShopBgLayer *row);
u32 fclShopBgAdvanceAntiqueBackdropGroups(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event);
void fclShopBgDrawAntiqueMenuShadedPanels(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionShadedPanels(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionSpiralBackdrop(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueTradeShadedPanels(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueTradeSpiralBackdrop(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueTradeSideScrollwork(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawAntiqueFusionConfirmScrollwork(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
u32 fclShopBgDrawAntiqueBackdropGroups(FclShopBgManager *title, FclShopBgLayer *row);
u32 fclShopBgAdvanceAntiqueComparison(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event);
void fclShopBgDrawComparisonBoughtItem(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawComparisonPersona(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawComparisonEquippedItem(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawComparisonStats(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void fclShopBgDrawComparisonDescription(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
s32 clndGetWeekDay(s32 daysSinceApr5);
void fclShopBgDrawComparisonDate(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
u32 fclShopBgDrawAntiqueComparison(FclShopBgManager* title, FclShopBgLayer* row);
static inline s32 FclBankSlotSharesOwner(FclBankSlot* slot);
static inline void FclMiscHandleReset(NmMesWindow* h);
static inline void FclMiscMarkSlotForRelease(FclAssistManager* work, s32 index);
static inline u32 FclMiscSlotLoaded(FclAssistManager* work, s32 index);
static inline s32 FclShopSlotState(s16 slot);
static inline void FclShopSpawnMarker(FclShopMenu* handles, FclShopListLink* selected, u16 mode, u16 flag);
s16 fclBankManagerFindBank(s32 id);
void fclCombineStart(void);
void fclCombineCreateTasks(void);
void* fclCombineUpdateTask();
void* fclCombineUpdateDrawTask(KwlnTask* task);
void* fclCombineUpdateDraw2Task(KwlnTask* task);
s32 fclCombineScriptWaitCheck(void);
FclCombineMain* fclCombineCreateContext(void);
void fclCombineDestroy(void);
s32 fclCombineIsActive(void);
s32 fclCombineUpdateContext(void);
s32 fclCombineDrawContext(void);


s32 fclCombineRootListIsDone(FclListRef* list);
s32 fclCombineRootListPollConfirm(FclListRef* list);
s32 fclCombineRootListPollCancel(FclListRef* list);
void fclCombineRootListClose(FclListRef* list);

void fclCombineBuildEffectSummary(FclCombineSpreadWork* work, FclCombineSummary* out);

s32 fclCombineSetTitleBgLayout(int unused);
s32 fclCombineIsTitleLoaded(int unused);

void fclCombineListSetPartnerMasks(FclList* work);
void fclCombineListDestroy(FclList* work);
DatPersonaWork *fclCombineListGetPicked(FclList *work, s32 index);
DatPersonaWork *fclCombineListFindPicked(FclList *work, DatPersonaWork *value);
void fclCombineListPreviewResults(FclList *work, const FclNodeData *unused);
s32 fclCombineListUpdateIngredientList(FclList *work);
void fclCombineListUpdateCallback(void* context);
void fclCombineListDrawPanel(FclPanelStream* stream, void* payload, void* context);
void fclCombineListDrawCallback(s32 unused0, s32 unused1, u32 alpha, void* context);
void fclCombineListDrawStockRow(s32 base_x, s32 base_y, s32 alpha, NmContext* owner, FclTaskLink* source_link, s32 selected_style, s32 unavailable);
void fclCombineListDrawRecipeRow(s32 base_x, s32 base_y, s32 alpha, NmContext* owner, FclTaskLink* link, s32 selected_style, s32 unused);
void fclCombineListDrawSlotMask(s32 base_x, s32 base_y, s32 alpha, NmContext* owner, FclTaskLink* source_link, s32 selected_style);
void fclCombineListDrawResult(s32 x, s32 y, s32 alpha, NmContext* owner, FclTaskLink* source_link, s32 selected);
void fclCombineListDrawRowPanelSprites(FclPanelStream* stream, FclDrawResult* result, FclDrawCallbackRecord* record, s32 selected);
void fclCombineListDrawRowPanel(FclPanelStream* stream, void* payload, void* context);
void fclCombineListItemCallback(s32 x, s32 y, u32 alpha, void* context, void* node);
s32 fclCombineListShowDetail(FclList* list);
s32 fclCombineListPollDetailClose(FclList* work);
s32 fclCombineListRefreshDetail(FclList* list);
void fclCombineConfirmInit(FclList* list, FclSelection* selection);
s32 fclCombineConfirmUpdate(FclSelection* selection);
s32 fclCombineConfirmRefresh(FclSelection* selection);

s32 fclCombineListUpdateRecipeList(FclList* work);
void fclCombineListCopyRecipeIngredients(FclList* work);
void fclCombineListRecipeDrawCallback(s32 unused0, s32 y, u32 unused2, void* context);
void fclCombineListRecipeItemCallback(s32 x, s32 y, u32 alpha, void* context, void* nodeArg);

void fclCombineArcDraw(FclCombineArc* context);

s32 fclCombineArcGetSpan(u32 value);
s32 fclCombineArcGetItemAngle(s32 width, s32 count, s32 index);
s32 fclCombineArcIsSettled(FclCombineArc* context);
FclPanelNode* fclCombineArcAllocItem(FclCombineArc* context, s32 extraSize);

void fclCombineArcStartItemMotion(FclPanelNode* node, s32 value, s32 preset, s32 source_value, s32 direction, s32 delay);
static inline s32 fclCombineListGetValue(FclList* work, s32 index);

u32 fclCombineRollWildCard(s32 accidentMode);
/* 003D8238 (lhu) and 003D7250/68 pass promoted unsigned IDs.
 * 001749B8/BC narrows the argument to a signed halfword. */
DatPersonaWork *datPersonaGetHeroPersonaById();
s32 fclCombineGetArrivalMessage(u32 personaId);
s32 fclCombineApplySkillInheritance(FclCombineEntry* persona, FclCombineEntry** record, s32 mode);
u32 fclCombineIsResultOwned(FclCombineResult *result, DatPersonaWork **choices, s32 resultIndex);
s32 fclCombineGetRecipeCount(s32 spread);
s32 fclCombineListItemExit(s32 unused, NmNode* node);


void fclMiscCloseActiveHandle(void);
u32 fclMiscCloseHandle(NmMesWindow *window);
s32 fclMiscHandleState(NmMesWindow *window);
s32 fclMiscPendingIsEmpty(void);
u32 fclMiscPruneLists(FclAssistManager* manager);
void fclMiscReleaseHandle(NmMesWindow *window);
void fclMiscSetStateFlags(u32 flags);
void fclMiscUpdateHandle(NmMesWindow* handle);
static inline s32 fclShopFindFusionWeaponReceiptFlag(u32 id);
static inline FclShopEntry * fclShopGetEntry(s32 shopIndex);
static inline FclShopTier * fclShopGetTier(FclShopData *data, s32 socialLink);
static inline int fclShopHasStockPersonaDifferingFromCompendium(void);
static inline u16 fclShopNihilBaseId(u32 index);

static inline s32 fclShopAdvanceRngReturnZero(void);
void fclSpritePackFree(FclShopSpritePack *pack);
/* Facility parts, in retail address order. */

#include "../src/Event/Fcl/fclMisc.c"
#include "../src/Event/Fcl/fclBankManager.c"
#include "../src/Event/Fcl/fclCombine.c"
#include "../src/Event/Fcl/fclCombineMisc.c"
#include "../src/Event/Fcl/fclCombineList.c"
#include "../src/Event/Fcl/fclShop.c"
#include "../src/Event/Fcl/fclShopMisc.c"
#include "../src/Event/Fcl/fclDrawSprite.c"
#include "../src/Event/Fcl/fclShopBGManager.c"
