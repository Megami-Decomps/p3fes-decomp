/* The facility menu, shop and fusion code compiles as one retail unit. */
#include "g_flags.h"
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
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "nmSequence.h"
#include "Kosaka/k_assert.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Event/Fcl/fclShopTypes.h"
#include "Event/Fcl/fclMiscTwinTypes.h"
#include "Event/Fcl/fclCombineList.h"
#include "h_cdvd.h"
#include "frTagTable.h"
#include "h_perefect2.h"
#include "h_dbprt.h"
#include "h_maestro.h"
#include "uttmx.h"
#include "h_pad.h"
#include "itfMesRecords.h"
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

extern u8 datGetEquipmentEffect(s16 pcId, s32 slot);
extern u16 datGetEquipmentAttack(s16 pcId, s32 slot);
extern u16 datGetEquipmentAccuracy(s16 pcId, s32 slot);
extern u16 datGetEquipmentDefense(s16 pcId, s32 slot);
extern u16 datGetEquipmentEvasion(s16 pcId, s32 slot);

/* Shared declarations for the retail facility translation unit. */
typedef int (*code)(...);
NmNode* nmListFindNodeById(NmContext* ctx, NmList* list, u32 id);
typedef struct Fcm982Node Fcm982Node;
typedef struct Fcm982Item Fcm982Item;
typedef struct Fcm982Thing Fcm982Thing;
typedef struct Fcm982Chain Fcm982Chain;
typedef struct Fcm982Ctx Fcm982Ctx;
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
typedef short DAT_006af9c0_abs_t;
typedef struct KwlnTask KwlnTask;
typedef struct FclShopStatus
{
    u8 unk_00[0x08];
    u32 flags;       // 0x08
    u8 unk_0c[0x08];
    s16 stats[4];    // 0x14
} FclShopStatus;
typedef struct FclShopMenuData
{
    u8 unk_00[0x1c];
    FclShopStatus* status; // 0x1c
} FclShopMenuData;
typedef struct FclSpriteRecord {
    u32 flags; /* 0x00, bit 1 enables the draw */
    u32 unk_04;
    s16 x; /* 0x08 */
    s16 y; /* 0x0a */
    s16 alphaSource; /* 0x0c */
    s16 unk_0e;
    f32 scale; /* 0x10 */
    u16 unk_14;
    u16 fade; /* 0x16 */
} FclSpriteRecord;
typedef struct FclSpriteObject {
    u8 unk_00[0x0c];
    FclSpriteRecord* record; /* 0x0c */
} FclSpriteObject;
struct Fcm982Thing {
  u8 pad0[0x8]; FclPanelStream *unk8; u8 padc[0x14]; void *unk1c;
  u8 pad20[0x40]; void *unk60;
};
struct Fcm982Node {
  u8 pad0[0x10]; Fcm982Node *unk10; Fcm982Item *unk14;
};
struct Fcm982Item {
  u8 pad0[0x1c]; Fcm982Thing *unk1c;
};
struct Fcm982Chain {
  u8 pad0[0xc]; int unkc; u8 pad10[0x1c]; Fcm982Node *unk2c;
};
struct Fcm982Ctx {
  u8 pad0[4]; Fcm982Node *unk4; u8 pad8[4]; Fcm982Node *unkc;
  u8 pad10[0x14]; Fcm982Chain *unk24;
};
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
u32 fclMiscUpdateMsgAssistTask(void);
u32 fclMiscUpdateRequest(FclAssistManager* work, FclMiscRequest* request);
u8 FUN_003c91b0(NmMesWindow* handle, BmdHeader* resource);
u32 FUN_003c9290(NmMesWindow* handle, u32 position, u32 size);
void FUN_003c9570(s32 window);
u8 func_003c9790(u32 resource);
int psStatusUpdateNop(void);


void psStatusSpriteInit(FclMiscScreenWork* work);
u32 psStatusUpdateTask(KwlnTask *task);
u32 psStatusUpdateDrawLowTask(KwlnTask* task);
u32 psStatusUpdateDrawHighTask(KwlnTask* task);
void psStatusDestroyTask(KwlnTask* task);
u32 psStatusDrawSprite(int x, int y, float depth, u32 color, u32 frame, s16 pivotX, u16 pivotY, float angle, float scaleX, float scaleY, MaestroBlobNode* spriteSet);
void FUN_003ca960(FclMiscScreenWork *work);
void FUN_003cacc0(FclMiscScreenWork *work);
void FUN_003cb050(s32 x, s32 y, f32 depth, u32 unusedColor, s32 align, s32 index, s32 line, s32 lineCount, void *userData);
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
u32 psModelDummyUpdateTask(KwlnTask* task);

u32 psModelSetPersona(KwlnTask* task, u16 personaId);
void FUN_003cde00(KwlnTask* task, s32 flags);
void FUN_003cde70(KwlnTask* task, s32 flags);

s32 psModelUpdateTask(KwlnTask *task);
s32 psModelRender(FclMiscEffectWork *work);
s16 fclBankManagerAllocBank(NmNode *node);
NmNode* fclBankManagerRequest(s32 id, s32 mask);
void fclBankManagerUpdateSlots(void);

void fclCombineDrawScreenPanel(FclPanelStream* stream, void* payload, void* context);
u32 fclCombineUpdateSequence(void* contextArg);

extern int nmStepDone(void);

void** fclCombineRootListStart(void);
void FUN_003d38b0(FclPanelStream* stream, void* payload, void* context);


u32 fclCombineMatchRecipe(FclCombineMatch *match, FclCombineRecipe *recipe, s32 required, FclCombineSlot *slots);
s32 fclCombineMatchRecipeByIndex(FclCombineMatch* match, s32 spread, s32 index, FclCombineSlot* slots);

u32 fclCombineMatchMaterials(FclCombineRecipe *recipe, s16 requiredMaterials, u16 *materials, s32 materialCount, s16 *matchedCount);
u32 fclCombineIsResultAllowed(u32 personaId);

s32 fclCombineGetSocialLinkPromptMessage(u32 personaId);
u8 fclCombineGetTriangleArcana(DatPersonaWork *first, DatPersonaWork *second, DatPersonaWork *third);
u8 fclCombineFuseSpecial(DatPersonaWork *result, s32 spread, u16 *ids, s32 count);
u32 fclCombineFuseNormal(DatPersonaWork *result, u16 firstId, u16 secondId);
u32 fclCombineFuseTriangle(DatPersonaWork *persona, DatPersonaWork *first, DatPersonaWork *second, DatPersonaWork *third);
DatPersonaWork* datPersonaGetHeroPersona(s16 heroPersonaIdx);
u8 fclCombineFuse(DatPersonaWork* persona, s32 kind, FclCombineEntry** inputs);
u8 fclCombineBuildResult(FclCombineResult* result, s32 kind, FclCombineEntry** inputs);
u32 fclCombineRollAccident(s32 spread);
s32 FUN_003d6e60(FclCombineResult* result, FclCombineResult* source);

u32 fclCombineRollHeartItem(DatPersonaWork *persona);
void fclCombineInheritSkills(DatPersonaWork *persona, DatPersonaWork **inputs, s32 count);
u16 fclCombinePickResultAbove(u8 arcana, u8 level, u16 *party);
u16 fclCombinePickResultBelow(u8 arcana, u8 level, u16 *party);

u32 fclCombineGetNormalPartnerMask(FclCombineSlot* slots, s32 index);

u32 fclPanelStreamStepNode(void* context, void* nodeArg);
FclPanelNode *FUN_003dfac0(FclCombineArc *context);
void fclCombineArcDrawItem(FclCombineArc *context, FclPanelNode *node);

void fclCombineListGetPanelPreset(FclPanelMotion* out, s32 row, s32 column, s32 flags);

void fclShopStart(s32 mode);
void fclShopCreateTasks(u32 mode);
void* fclShopUpdateTask(KwlnTask *task);
void* fclShopUpdateDrawTask(KwlnTask *task);
void* fclShopUpdateDraw2Task(KwlnTask *task);
u32 FUN_003e0920(void);
NmContext *fclShopGetContext(void);
void fclShopCreateContext(s32 mode);
void fclShopReleaseResources(NmContext* ctx);
void fclShopDestroy(void);
u32 fclShopIsActive(void);
u32 fclShopUpdateContext(void);
void fclShopPlayScreenPanel(FclShopMain *shop, u32 slot, u32 phase);
void FUN_003e5b00(FclParticleSet* set, u32 source, char direction, int count, int magnitude);
void FUN_003e5e20(FclParticleSet* set, FclParticle* particle);
void FUN_003e6130(FclParticleDraw* draw);
void fclShopDrawScreenPanel(FclPanelStream* unused, void* payload, void* context);
u32 fclShopDrawContext(void);
u32 FUN_003e6d70(void);
u32 fclShopGetMode(void);
u32 FUN_003e6e20(u32 mask);
u32 fclShopUpdateSequence(void* contextArg);
void fclShopLoadNodeStart(FclShopMain* shop);
u32 fclShopLoadNodeTakeResult(FclShopMain* shop);
NmNode* fclShopRootNodeStart(FclShopMain* shop);
u32 fclShopRootNodeTakeResult(FclShopMain* owner);
u32 FUN_003e9200(NmContext* ctx, NmNode* node);
void FUN_003e9790(s32 enabled);
NmNode* fclShopBuyNodeStart(FclShopMain* owner);
u32 fclShopBuyNodeTakeResult(FclShopMain* owner);
u32 FUN_003ea560(int command);
NmNode* fclShopSellNodeStart(FclShopMain* owner);
u32 fclShopSellNodeTakeResult(FclShopMain* owner);
void FUN_003eacb0(s32 enabled);
NmNode* fclShopArmsCombineNodeStart(FclShopMain* owner);
u32 fclShopArmsCombineNodeTakeResult(FclShopMain* owner);
void FUN_003eb9b0(s32 enabled);
NmNode* fclShopTradeNodeStart(FclShopMain* owner);
u32 fclShopTradeNodeTakeResult(FclShopMain* owner);
void FUN_003ec030(s32 enabled);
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
void fclShopMoneyNodeFade(int fadeType);
void fclShopMoneyNodeSetPrice(u32 price);
u32 FUN_003eed50(void);
void fclShopSubtitleNodeStart(FclShopMain* shop);
u32 FUN_003ef970(u32 type);
void fclShopBgNodeStart(FclShopMain* shop);
u32 FUN_003efce0(s32 unused);
s32 FUN_003efd70(s32 unused);
void FUN_003efde0(u32 unused, s32 value);
/* Both 003E7BB0 and 003EB540 pass zero in a0. */
u32 FUN_003efe60(s32 reserved);


s32 fclShopGetFirstVisitMessageId(s32 shopMode);
s32 fclShopGetFirstVisitFlagId(s32 shopMode);
FclShopStockRow * FUN_003f00d0(FclShopStockList *list, s32 mode, s32 *cursor);

u32 FUN_003f0240(s32 shopIndex);

u32 fclShopCheckAvailability(FclShopAvailability *rule, s32 mode);
FclShopLineRow * fclShopPickLine(FclShopLineList *list, u32 mode);
s32 FUN_003f0830(s32 shopIndex);

s32 FUN_003f0d60(int type, u32 id);
/* Fcl passes the full ID at 003F0D60, 003F1720, 003F1830, 003F1910 and 003F1BA0; 00170ED0 narrows it. */
void *datGetItemRecord();
void *datGetWeaponRecord(s16 itemId);
u32 datGetItemCategory(s16 itemId);
u32 FUN_003f0ec0(s32 itemId);
s32 FUN_003f10b0(s32 shopIndex, s16 itemId);
s32 FUN_003f12a0(s32 shopIndex, s32 index);
u32 FUN_003f1470(s32 shopIndex);
void FUN_003f1520(s32 shopIndex);
s32 fclShopAddMoney(s32 unitAmount, s32 quantity);
s32 FUN_003f1690(void *record);
/* 003E9F20 and 003EA10C pass the full quantity word; the callee narrows per use. */
u32 fclShopAddItem(u32 itemId, s32 amount);

u32 fclShopCountOwned(s32 itemId);
u32 FUN_003f1a10(u32 mask);
void fclShopMakeItemFromId(FclShopItem *item,u32 itemId);
u32 fclShopMakeItemFromEquipSlot(s32 pcId, FclShopItem *item, s32 slot);
s32 FUN_003f2240(FclShopItem *item, s32 itemId);
u32 FUN_003f2320(NmContext *owner, const FclShopStockRow *stock);
u32 FUN_003f2510(void);
u32 fclShopAddStockRowItems(NmContext *owner, const FclShopStockRow *row, u32 listFlags);
u32 fclShopAddEntryListItems(NmContext *owner, const FclShopListEntry *entries, s32 count, u32 flags);

u32 fclShopRefreshRowState(FclShopListOwner *owner, FclShopListLink *link);
u32 FUN_003f2f70(NmContext *owner, s32 shopIndex, u32 options);
s32 fclShopCompareListRows(const void *leftEntry, const void *rightEntry);

NmContext *FUN_003f3970(s32 title, u32 flags);

void fclShopListDrawPanelWeapon(s32 x, s32 y, u32 alpha, void* context);
void fclShopListDrawPanelAccessory(s32 x, s32 y, u32 alpha, void* context);
void fclShopListDrawPanelDrugstore(s32 x, s32 y, u32 alpha, void* context);
u32 nmCmdListGetDisplayState(NmContext *ctx);
void fclShopListDrawPanelCompany(s32 x, s32 y, u32 alpha, void* context);
s32 FUN_003f4a90(s32 x, s32 y, s32 alpha, s32 style, NmContext *unused, const FclShopPanelPose *pose);
void fclShopListDrawPanelAntique(s32 x, s32 y, u32 alpha, void* context);
void fclShopDrawListRow(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, u32 mode);
void FUN_003f5830(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, u32 mode);
void FUN_003f5ab0(u32 x, u32 y, u32 alpha, NmContext *unused, NmNode *node);
void FUN_003f5d10(s32 x, s32 y, u32 alpha, NmContext *unused, NmNode *node);
void FUN_003f5f50(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node);
void FUN_003f61d0(s32 x, s32 y, s32 alpha, NmContext *unused, NmNode *selected);
void FUN_003f67e0(s32 x, s32 y, s32 alpha, s32 style, NmContext *owner, NmNode *selected);
void FUN_003f6f20(s32 x, s32 y, s32 alpha, NmContext *unused, NmNode *node);
void FUN_003f7390(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *selected);
void FUN_003f7730(int x,int y,u32 alpha,FclShopListOwner *owner,FclShopListLink *link);
void FUN_003f7890(s32 x, s32 y, u32 alpha, s32 mode, NmContext *owner, NmNode *node);
u32 func_001715f0(s16 id);
void FUN_003f7a80(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node);
void FUN_003f7c60(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node);
void FUN_003f7d50(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void FUN_003f7fe0(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void FUN_003f8180(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void FUN_003f85a0(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopListDrawRowWeapon(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopListDrawRowAccessory(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopListDrawRowDrugstore(s32 x, s32 y, u32 alpha, void* context, void* node);
void fclShopListDrawRowCompany(s32 x, s32 y, u32 alpha, void* context, void* node);
typedef void (*FclShopStockDraw)(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, u32 mode);
void fclShopListDrawRowAntique(s32 x, s32 y, u32 alpha, void* context, void* node);
u32 FUN_003f98f0(u16 itemId);
u32 fclShopAddOwnedEquipRows(FclShopListOwner *owner,u32 mask);

s32 FUN_003f9cb0(const void *leftEntry, const void *rightEntry);

u32 FUN_003fa1e0(NmContext *task);
void fclShopListUpdateWeapon(void* context);
void fclShopListUpdateAccessory(void* context);
void fclShopListUpdateDrugstore(void* context);
void fclShopListUpdateCompany(void* context);
void fclShopListUpdateAntique(void* context);

int fclShopQuantityReadBuyInput(FclShopQuantity *quantity);
int fclShopQuantityReadSellInput(FclShopQuantity *quantity);

u32 fclShopComparisonDrawWeapon(FclShopComparison *comparison);
u32 FUN_003fc540(FclShopComparison *comparison);

void FUN_003fca00(s32 unusedX, s32 unusedY, s32 alpha, s32 unusedFlags, void *unusedState);
void FUN_003fcad0(s32 unusedX, s32 unusedY, u32 alpha, void* context);
void FUN_003fcbe0(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void FUN_003fcdc0(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void FUN_003fd010(s32 x, s32 y, u32 alpha, void* context, void* node);
void FUN_003fd030(s32 unusedX, s32 unusedY, u32 alpha, void* context);
void FUN_003fd140(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link);
void FUN_003fd320(s32 x, s32 y, u32 alpha, void* context, void* node);
s32 FUN_003fd570(s32 mode, FclShopPartyList *party);

u32 FUN_003fd7e0(void* unused0, void* node);

void FUN_003fdcc0(FclPanelStream* stream, void* payload, void* context);

NmContext *fclShopCreateEquipList(s32 mode, s32 pcId);
u32 FUN_003fe1f0(FclShopListOwner *task);
u32 FUN_003fe2b0(void);

u32 FUN_003fe5d0(FclShopListOwner *task);
u32 FUN_003fe690(NmContext* task, FclShopItem *item, s32 unused);
u32 FUN_003fe7d0(NmContext* task, FclShopListLink *link);

u32 FUN_003fe950(FclShopListOwner *task);
u32 fclShopAddOfferRows(FclShopListOwner *owner,FclShopOfferList *list,int unused);
u32 fclShopRefreshOfferRow(FclShopListOwner *owner, FclShopListLink *selected);

NmContext *FUN_003ff150(s32 title, s32 alt);
void FUN_003ff460(NmContext *menu,NmContext *filter);

void FUN_003ff630(s32 x, s32 y, s32 depth, s32 alpha, f32 scale, s16 sprite, s16 row, u32 flags);
s32 FUN_003ffa20(s32 x, s32 y, FclShopFadeRow* row);
void FUN_003ffbb0(FclShopListOwner *owner, FclShopListLink *firstLink);

void fclShopMenuDrawPanelDefault(s32 x, s32 y, u32 alpha, void* context);
void fclShopMenuDrawPanelDrugstore(s32 x, s32 y, u32 alpha, void* context);
void fclShopMenuDrawPanelAntique(s32 x, s32 y, u32 alpha, void* context);
void FUN_00400a90(s32 x, s32 y, s32 alpha, FclShopListOwner* owner, FclShopListLink* link);
void fclShopMenuDrawRow(s32 x, s32 y, u32 alpha, void* context, void* node);

void* fclShopMiscUpdateDrawBgLowTask(KwlnTask* task);
void* fclShopMiscUpdateDrawBgHighLowTask(KwlnTask* task);
void* fclShopMiscUpdateDrawBgHighTopTask(KwlnTask* task);

u32 FUN_004016d0(void *persona);
int FUN_00401800(u16 id);
NmNode *nmCmdListCursorUp(NmContext *ctx);
NmNode *nmCmdListCursorDown(NmContext *ctx);
u8 datPersonaAddHeroPersonaCopy(DatPersonaWork *source);
/* 003E7A90 loads an unsigned halfword and 003EB748 loads a signed one. */
u32 FUN_00401890(s32 id);
u32 FUN_00401950(u16 id);
u32 FUN_00401a00(s16 itemId, DatPersonaWork *persona, s16 *outSkill);
FclShopRange * FUN_00401c90(FclShopRangeTable *table, DatPersonaWork *persona);
FclShopStageRow * FUN_00401cf0(DatPersonaWork *persona);
FclShopSlotRow * FUN_00401d90(DatPersonaWork *persona);

void fclShopMakeItemFromSource(FclShopItemSource *source, FclShopItem *item);
void datSetShopDelivery(const void *source);
s32 datPersonaRemoveHeroPersonaById(u16 personaId);

u32 FUN_00402510(s32 packedItem, s32 equipType, u32 flags, s32 slot);
u32 FUN_004026b0(int item,int quantity,u32 mode);
void FUN_00402800(s16 slot);
void FUN_00402c80(s16 slot);
s16 FUN_004030b0(u16 slot);
s16 FUN_004030f0(u16 slot);


u32 fclShopHasExpiredRequest(void);
s32 fclShopRemoveExpiredRequests(void);
s16 FUN_00403760(s16 slot);
s16 FUN_00403780(s16 slot);
s16 FUN_004037a0(s16 slot);
s16 FUN_004037c0(s16 slot);
FclShopAvailability * fclShopGetRequestAvailability(s16 requestId);
FclShopRequirement * fclShopGetRequestRequirement(s16 requestId);
u32 fclShopGetRequestRewardMoney(s16 requestId);
u32 FUN_004038e0(s16 slot);

u32 FUN_00403e40(s16 *ids, s32 count);
u32 fclShopRequestGiveReward(s16 requestId, s32 claim);
DatPersonaWork *FUN_00174e70(u16 personaId);
u32 datIsKeyItemId(u16 itemId);
void datAddKeyItem(u32 itemId);
s32 func_0016ea40(s32 amount);
u32 fclShopRequestConsumeRequirement(s16 requestId, s32 consume);
void FUN_00404470(s16 slot, u32 enabled);
void fclShopCompleteRequest(s32 requestId);
void fclShopFillRequestRows(FclShopListOwner *owner);
void FUN_00404750(NmContext *task, u32 mode, u32 side);

s32 FUN_00405a90(u32 unused0, FclShopListLink *link);

s32 FUN_00405db0(const void *leftEntry, const void *rightEntry);
void FUN_00405e00(FclShopListOwner *owner);

void FUN_00405f70(s32 x, s32 y, s32 alpha, FclPanelNode *node, FclShopListOwner *owner, FclShopListLink *link, s32 selected);
void FUN_004064e0(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, NmManager *manager, s32 selected);
void FUN_00406aa0(int x,int y,u32 alpha);
void FUN_00406ca0(FclPanelStream *stream, FclPanelNode *node, void *userData);
void FUN_00407180(s32 x, s32 y, u32 alpha, void* context);
void FUN_00407210(s32 x, s32 y, u32 alpha, void* context, void* node);
void FUN_004072d0(NmContext *owner, s32 row, s32 side);
u32 fclShopFillBookRows(NmContext* list);
NmNode* nmCmdListAddItem(NmContext* ctx, u32 id, u32 workSize, const char* label);
u32 FUN_00409e90(void);
s32 FUN_00409f20(u32 unused0, FclShopListLink *link);

void FUN_0040a260(FclShopListOwner *owner);

s32 FUN_0040a5b0(const void *leftEntry, const void *rightEntry);
s32 FUN_0040a640(const void *leftEntry, const void *rightEntry);

s32 datGetCompendiumCompletionPercent(void);
void FUN_0040a7c0(s32 x, s32 y, f32 depth, u32 color, s32 palette,
                  s32 glyph, s32 index, s32 length, void *userData);
void FUN_0040a7f0(FclPanelStream* unused, void* payload, void* context);
void FUN_0040b3a0(FclPanelStream* unused, void* payload, void* context);
void FUN_0040b630(s32 x, s32 y, u32 alpha, void* context);
void FUN_0040b780(s32 x, s32 y, u32 alpha, void* context, void* node);

void FUN_0040c150(FclShopListOwner *owner);
u32 FUN_0040c170(void);
void FUN_0040c1e0(FclRowMenu *work,FclShopGatedList *list,s32 *slots);

void FUN_0040c460(u32 unused0, FclShopListLink *link);

void FUN_0040cc30(FclPanelStream* stream, void* payload, void* context);
void FUN_0040d330(void* context);
void FUN_0040d3b0(s32 x, s32 y, u32 alpha, void* context);
void FUN_0040d400(s32 x, s32 y, u32 alpha, void* context, void* node);
void FUN_0040d610(int x,int y,float depth,int width,int height,u32 color,s32 texture);
void FUN_0040d640(int x, int y, float depth, int width, int height, u32 color, s32 mode, s32 texture);

void FUN_0040e420(s32 x, s32 y, f32 depth, s32 alpha, s32 spriteId, s32 flags, s32 originX, s32 originY, f32 rotation, f32 scaleX, f32 scaleY);
FclShopSpritePack * fclSpritePackCreate(const FclShopSpritePackFile *file);

u32 fclSpritePackDrawSprite(int x, int y, float depth, u8 alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack);
u32 fclSpritePackDrawSpriteEx(int x, int y, float depth, u8 alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack, int unk24, int unk26, float unk20, float scaleX, float scaleY);
u32 FUN_0040e930(int x, int y, float depth, int alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack, int unk24, int unk26, float unk20, float scaleX, float scaleY);


void* H_Maestro_001120a0(s32 font);
void fclDrawSpriteDrawNumberGlyph(s32 x, s32 y, f32 depth, u32 color, s32 paletteIndex, s32 spriteId,
                  s32 glyphIndex, s32 glyphCount, void *userData);
u32 FUN_0040f030(FclShopBgManager *work, FclShopBgLayer *row, const FclShopBgEvent *event);
u32 FUN_0040f430(FclShopBgManager* work, FclShopBgLayer* row);
u32 FUN_0040f5d0(FclShopBgManager* unused, FclShopBgLayer* row, const FclShopBgEvent* event);
u32 FUN_0040fab0(FclShopBgManager* unused, FclShopBgLayer* row);
u32 FUN_0040fb90(FclShopBgManager* unused, FclShopBgLayer* row, const FclShopBgEvent* event);
u32 FUN_004101b0(u32 unused, FclSpriteObject* object);
u32 FUN_004105e0(FclShopBgManager *work, FclShopBgLayer *row, const FclShopBgEvent *event);
u32 FUN_00410a10(u32 unused, FclShopBgObject *object);
u32 fclShopBgSetupMaestroRow(FclShopBgManager* work, FclShopBgLayer* row);
u32 fclShopBgDrawNone(FclShopBgManager* work, FclShopBgLayer* row);
u32 fclShopBgAdvanceMaestroRow(FclShopBgManager* work, FclShopBgLayer* row, const FclShopBgEvent* event);
u32 fclShopBgAdvanceMoneySync(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message);
u32 fclShopBgAdvanceSubtitleSync(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message);
u32 FUN_00411340(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message);
u32 FUN_004113f0(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 FUN_00411710(u32 unused0, FclShopBgObject *object);
u32 FUN_00411790(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 FUN_00411ee0(u32 unused, FclShopBgObject *object);
u32 FUN_004120a0(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 FUN_00412580(u32 unused0, FclShopBgObject *object);
u32 FUN_00412610(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 FUN_00412af0(u32 unused0, FclShopBgObject *object);
u32 FUN_00412bc0(FclShopBgManager *unused, FclShopBgLayer *row, const FclShopBgEvent *event);
u32 FUN_00413010(u32 unused0, FclShopBgObject *object);
u32 FUN_004131a0(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 FUN_00413680(u32 unused, FclShopBgObject *object);
u32 FUN_004138e0(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message);
u32 FUN_00413b10(u32 unused0, FclShopBgObject *object);
u32 FUN_00413b70(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event);
void FUN_00414100(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004141e0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414280(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414320(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414500(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004145f0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004146b0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414770(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004148b0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414950(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004149f0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414ad0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414bd0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414c70(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00414d70(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
u32 FUN_00414e10(FclShopBgManager *title, FclShopBgLayer *row);
u32 FUN_00414fe0(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event);
void FUN_004154e0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00415650(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004157c0(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00415880(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00415a70(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00415b30(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00415b70(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
u32 FUN_00415c30(FclShopBgManager *title, FclShopBgLayer *row);
u32 FUN_00415dc0(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event);
void FUN_00416240(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004163f0(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004166d0(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_004167d0(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
void FUN_00416b90(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
s32 clndGetWeekDay(s32 daysSinceApr5);
void FUN_00416d20(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);
u32 FUN_00417030(FclShopBgManager* title, FclShopBgLayer* row);
static inline s32 FclBankSlotSharesOwner(FclBankSlot* slot);
static inline void FclMiscHandleReset(NmMesWindow* h);
static inline void FclMiscMarkSlotForRelease(FclAssistManager* work, s32 index);
static inline u32 FclMiscSlotLoaded(FclAssistManager* work, s32 index);
static inline s32 FclShopSlotState(s16 slot);
static inline void FclShopSpawnMarker(FclShopMenu* handles, FclShopListLink* selected, u16 mode, u16 flag);
s16 fclBankManager003cf8f0(s32 id);
void fclCombineStart(void);
void fclCombineCreateTasks(void);
s32 fclCombineUpdateTask(void);
s32 fclCombineUpdateDrawTask(void);
s32 fclCombineUpdateDraw2Task(void);
s32 fclCombine003d04b0(void);
FclCombineMain* fclCombineCreateContext(void);
void fclCombineDestroy(void);
s32 fclCombineIsActive(void);
s32 fclCombineUpdateContext(void);
s32 fclCombineDrawContext(void);


s32 fclCombine003d3010(FclListRef* list);
s32 fclCombineRootListPollConfirm(FclListRef* list);
s32 fclCombineRootListPollCancel(FclListRef* list);
void fclCombine003d3280(FclListRef* list);

void fclCombineBuildEffectSummary(FclCombineSpreadWork* work, FclCombineSummary* out);

s32 fclCombine003d5420(int unused);
s32 fclCombine003d54a0(int unused);

void fclCombineListSetPartnerMasks(FclList* work);
void fclCombineListDestroy(FclList* work);
DatPersonaWork *fclCombineListGetPicked(FclList *work, s32 index);
DatPersonaWork *fclCombineListFindPicked(FclList *work, DatPersonaWork *value);
void fclCombineListPreviewResults(FclList *work, const FclNodeData *unused);
s32 fclCombineListUpdateIngredientList(FclList *work);
void fclCombineListUpdateCallback(void* context);
void fclCombineListDrawPanel(FclPanelStream* stream, void* payload, void* context);
void fclCombineListDrawCallback(s32 unused0, s32 unused1, u32 unused2, void* context);
void fclCombineListDrawStockRow(s32 base_x, s32 base_y, s32 alpha, NmContext* owner, FclTaskLink* source_link, s32 selected_style, s32 alternate_layout);
void fclCombineListDrawRecipeRow(s32 base_x, s32 base_y, s32 alpha, NmContext* owner, FclTaskLink* source_link, s32 selected_style, s32 unused_alternate);
void fclCombineListDrawSlotMask(s32 base_x, s32 base_y, s32 alpha, NmContext* owner, FclTaskLink* source_link, s32 selected_style);
void fclCombineListDrawResult(s32 x, s32 y, s32 alpha, NmContext* owner, FclTaskLink* source_link, s32 selected);
void fclCombineList003dcfb0(FclPanelStream* callback_target, FclDrawResult* result, FclDrawCallbackRecord* record, s32 selected);
void fclCombineListDrawRowPanel(FclPanelStream* callback_target, void* payload, void* context);
void fclCombineListItemCallback(s32 x, s32 y, u32 alpha, void* context, void* node);
s32 fclCombineListShowDetail(FclList* list);
s32 fclCombineListPollDetailClose(FclList* work);
s32 fclCombineListRefreshDetail(FclList* list);
void fclCombineConfirmInit(FclList* list, FclSelection* selection);
s32 fclCombineConfirmUpdate(FclSelection* selection);
s32 fclCombineConfirmRefresh(FclSelection* selection);

s32 fclCombineListUpdateRecipeList(FclList* work);
void fclCombineListCopyRecipeIngredients(FclList* work);
void fclCombineListRecipeDrawCallback(s32 unused0, s32 unused1, u32 unused2, void* context);
void fclCombineListRecipeItemCallback(s32 arg0, s32 arg1, u32 arg2, void* context, void* nodeArg);

void fclCombineArcDraw(FclCombineArc* context);

s32 fclCombineList003def10(u32 value);
s32 fclCombineList003def40(s32 width, s32 count, s32 index);
s32 fclCombineList003df010(FclCombineArc* context);
FclPanelNode* fclCombineList003df090(FclCombineArc* context, s32 extraSize);

void fclCombineArcStartItemMotion(FclPanelNode* node, s32 value, s32 preset, s32 source_value, s32 direction, s32 duration);
static inline s32 fclCombineListGetValue(FclList* work, s32 index);

u32 fclCombineRollWildCard(s32 accidentMode);
/* 003D8238 (lhu) and 003D7250/68 pass promoted unsigned IDs.
 * 001749B8/BC narrows the argument to a signed halfword. */
DatPersonaWork *datPersonaGetHeroPersonaById();
s32 fclCombineGetArrivalMessage(u32 personaId);
s32 fclCombineMisc003d7a30(FclCombineEntry* persona, FclCombineEntry** record, s32 mode);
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
static inline s32 fclShopFindSkillFlag(u32 id);
static inline FclShopEntry * fclShopGetEntry(s32 shopIndex);
static inline FclShopTier * fclShopGetTier(FclShopData *data, s32 socialLink);
static inline int fclShopHasCompendiumPersona(void);
static inline u16 fclShopLandmarkId(u32 index);

static inline s32 fclShopRandomIndex(void);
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
