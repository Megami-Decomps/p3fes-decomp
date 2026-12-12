#ifndef H_CAMP_H
#define H_CAMP_H

#include "Utils.h"

#include "Camp/DrawTransition.h"

/* One 0x44-byte draw slot of the equipment panel's blur/backdrop strip. The buffer is a
 * blob (u8* drawBuffer), so the strip is addressed by declaring this record and indexing it
 * from the strip's base offset (0x7fc into the row). */
typedef struct CampMenuBlurItem
{
    u8 pad_00[0x34];
    CampPair position;   /* 0x34: the slot's top-left corner pair */
    u8 pad_3c[0x08];
} CampMenuBlurItem;

typedef char CampMenuBlurItemSizeCheck[(sizeof(CampMenuBlurItem) == 0x44) ? 1 : -1];

typedef struct KwlnTask KwlnTask;
typedef struct HCdvd HCdvd;

extern KwlnTask* gCampSpriteSetupTask;
/* Set by the Camp system screen when the options were saved; the game-data reset in kwln.c keeps flags 0x183..0x189 across itself while it is set */
extern u32 gCampKeepOptionFlags; // 007cdf78

typedef struct CampSpriteSetupWork
{
    u32 state;                 // 0x00: archive extraction state
    void* maestroResources[14]; // 0x04: nodes built from camp_status.pak entries (8 of the 14 CampResourceSlot slots)
    HCdvd* archive;            // 0x3c
    void* ownedResource;       // 0x40
    void* cleanupOwner;        // 0x44
} CampSpriteSetupWork;

typedef struct CampPersonaTextureControlWork
{
    u32 state;                 // 0x00: asynchronous archive state
    u32 resourceId;            // 0x04: persona texture id
    HCdvd* cdvd;               // 0x08
    struct RwTexture* archive; // 0x0c: texture taken from parsedTexture
    void* parsedTexture;       // 0x10
    char path[256];            // 0x14
} CampPersonaTextureControlWork;

typedef struct CampRootDrawWork
{
    u32 state;                 // 0x00: draw transition state
    s32 frame;                 // 0x04
    u32 menuMode;              // 0x08
    s32 selectedCommand;       // 0x0c
    s32 selectedEntry;         // 0x10
    u32 transitionKind;        // 0x14
    u32 flags;                 // 0x18
    u32 timer;                 // 0x1c
    s32 ribbonY;               // 0x20. Scroll position of the background ribbon (wraps 767 -> 319)
    KwlnTask* menuTask;        // 0x24
    s32 selectionReady;       // 0x28. Selection animation has settled
} CampRootDrawWork;

typedef struct CampTargetItemRecord
{
    u16 itemId;                // 0x00
    u16 pad_02;            // 0x02
    u32 quantity;              // 0x04
    u8 byte08;                 // 0x08
    u8 byte09;                 // 0x09
    u16 value0a;               // 0x0a
    u16 value0c;               // 0x0c
    u16 value0e;               // 0x0e
    u16 value10;               // 0x10
} CampTargetItemRecord;

/* Indices of the lowest set bit of the equipment type mask in the item list
 * (h_campGetEquipmentCategoryIndex). datCalcGetHeldWeaponType maps both bits
 * of each weapon pair to the same weapon class. The item records behind each
 * mask would establish what distinguishes the pairs and categories 16..20. */
typedef enum CampEquipmentCategory
{
    CAMP_EQUIP_CATEGORY_2H_SWORD = 0,
    CAMP_EQUIP_CATEGORY_1H_SWORD = 1,
    CAMP_EQUIP_CATEGORY_BOW = 2,
    CAMP_EQUIP_CATEGORY_SPEAR = 3,
    CAMP_EQUIP_CATEGORY_AXE = 4,
    CAMP_EQUIP_CATEGORY_FIST = 5,
    CAMP_EQUIP_CATEGORY_GUN = 6,
    CAMP_EQUIP_CATEGORY_KNIFE = 7,
    CAMP_EQUIP_CATEGORY_2H_SWORD_ALT = 8, // Provisional name: this is the second bit mapped to 2H sword; the item subtype is unknown.
    CAMP_EQUIP_CATEGORY_1H_SWORD_ALT = 9, // Provisional name: the second 1H sword bit; the item subtype is unknown.
    CAMP_EQUIP_CATEGORY_BOW_ALT = 10, // Provisional name: the second bow bit; the item subtype is unknown.
    CAMP_EQUIP_CATEGORY_SPEAR_ALT = 11, // Provisional name: the second spear bit; the item subtype is unknown.
    CAMP_EQUIP_CATEGORY_AXE_ALT = 12, // Provisional name: the second axe bit; the item subtype is unknown.
    CAMP_EQUIP_CATEGORY_FIST_ALT = 13, // Provisional name: the second fist bit; the item subtype is unknown.
    CAMP_EQUIP_CATEGORY_GUN_ALT = 14, // Provisional name: the second gun bit; the item subtype is unknown.
    CAMP_EQUIP_CATEGORY_KNIFE_ALT = 15, // Provisional name: the second knife bit; the item subtype is unknown.
    CAMP_EQUIP_CATEGORY_16 = 16,
    CAMP_EQUIP_CATEGORY_17 = 17,
    CAMP_EQUIP_CATEGORY_18 = 18,
    CAMP_EQUIP_CATEGORY_19 = 19,
    CAMP_EQUIP_CATEGORY_20 = 20,
    CAMP_EQUIP_CATEGORY_COUNT = 21
} CampEquipmentCategory;

typedef struct CampEquipmentEntry
{
    u32 itemId;                 /* +0x00 */
    s32 sourceIndex;            /* +0x04 */
    u32 unused08;              // 0x08. Only the list initialisation loops store 0, nothing reads it
    u32 ownedFlag;              /* +0x0c */
    u32 availableFlag;          /* +0x10 */
    u32 categoryMask;           /* +0x14. Raw type mask in target lists, CampEquipmentCategory index in item lists. */
    u8 effect;                  /* +0x18 */
    u8 slotType;                /* +0x19 */
    u8 equipmentClass;          /* +0x1a */
    u8 pad_1b;              /* +0x1b */
    u16 valueA;                 /* +0x1c */
    u16 valueB;                 /* +0x1e */
    u16 valueC;                 /* +0x20 */
    u16 valueD;                 /* +0x22 */
} CampEquipmentEntry;
typedef char CampEquipmentEntrySize[(sizeof(CampEquipmentEntry) == 0x24) ? 1 : -1];

typedef struct CampEquipmentWork
{
    u8 pad_00[0x0c];
    u32 categoryCounts[CAMP_EQUIP_CATEGORY_COUNT]; /* +0x0c */
    u32 pad_60;             /* +0x60 */
    CampEquipmentEntry entries[320];   /* +0x64, through +0x2d64 */
    s32 entryCount;             /* +0x2d64 */
    s32 selectedEntry;          /* +0x2d68 */
    s32 firstVisibleEntry;      /* +0x2d6c */
} CampEquipmentWork;
typedef char CampEquipmentWorkSize[(sizeof(CampEquipmentWork) == 0x2d70) ? 1 : -1];

void h_campTradeDrawEquipmentRows(CampPair position, f32 depth, CampEquipmentWork* work, s32 alpha);
void h_campTradeDrawEquipmentDetail(CampPair position, f32 depth, CampEquipmentWork* work, s32 fade);
void h_campTradeDrawEquipmentList(s16 sourceId, CampPair position, CampEquipmentWork* work, s32 fade);
void h_campTradeDrawEquipmentSwap(s16 sourceId, CampPair position, CampEquipmentWork* primary, CampEquipmentWork* other, s32 fade);

/* The camp menu pages: CampMenuWork::page (the current page; 0 while the camp is closed) and the `command` argument of
 * h_campRequestRootMenuTransition / h_campRequestPcKaniTransition / h_campRequestPersonaKaniTransition, which the page tasks pass when they open or
 * leave a page. h_campRequestRootMenuTransition keys its transition animation on the (target page, current page) pair, and every
 * pair of exactly these ids names one animation file (camp/status/anm/if_c_sta01.anm, if_c_sta07, if_c_per01 / per02, i_c_com01 /
 * com02, i_c_ite01..08, if_c_skl01 / skl02, if_c_equ01 / equ02, if_c_sys01); w5rev-camp checked the 17 ids against the dispatch table.
 * The names say which page asks for the id: Status 2 / 3 (h_campStatusUpdatePartsTask, h_campStatusUpdatePanelTask), Persona 4 / 5
 * (h_campStatusUpdatePersonaDrawTask), System 6, S.Link 7 / 8 (h_campComuUpdateDrawTask), Items 9 .. 12 (h_campUpdateNewItemTask:
 * the Items tab, its target list, the Equipment tab and the third tab, which lists the key items), Skill 13 / 14, Equip 15 / 16. */
typedef enum CampMenuPage
{
    CAMP_PAGE_CLOSE = 0,           /* leave the camp (root command 0 -> state 13); the page tasks pass 0 to the kani controls when they close */
    CAMP_PAGE_ROOT = 1,            /* the root list; every page asks for it to go back (root command 1 -> state 11); h_campUpdateTask passes 1 */
    CAMP_PAGE_STATUS = 2,          /* Status (h_campStatusUpdatePartsTask, member status screen 0) */
    CAMP_PAGE_STATUS_PERSONA = 3,  /* Status, the persona panel (h_campStatusUpdatePanelTask) */
    CAMP_PAGE_PERSONA_LIST = 4,    /* Persona list */
    CAMP_PAGE_PERSONA_DETAIL = 5,  /* Persona detail */
    CAMP_PAGE_SYSTEM = 6,          /* System (h_campSystemUpdateMenuDrawTask) */
    CAMP_PAGE_SOCIAL_LIST = 7,     /* S.Link list (h_campComuUpdateDrawTask) */
    CAMP_PAGE_SOCIAL_DETAIL = 8,   /* S.Link detail */
    CAMP_PAGE_ITEMS = 9,           /* Items tab */
    CAMP_PAGE_ITEM_TARGETS = 10,   /* the target list of an item */
    CAMP_PAGE_ITEM_EQUIPMENT = 11, /* Equipment tab (the tab switch animations are chosen by the (target, current) pair) */
    CAMP_PAGE_ITEM_KEY_ITEMS = 12, /* third tab: the key items (ids 5001..5127 with flag id - 0x1188) */
    CAMP_PAGE_SKILL_LIST = 13,     /* Skill list (h_campSkillUpdateSkillDrawTask) */
    CAMP_PAGE_SKILL_TARGETS = 14,  /* Skill target list */
    CAMP_PAGE_EQUIP_CATEGORIES = 15, /* Equip: the categories (h_campStatusUpdateSoubi1DrawTask) */
    CAMP_PAGE_EQUIP_ITEMS = 16     /* Equip: the items of a category */
} CampMenuPage;

typedef struct CampMenuWork
{
    u32 state;                 // 0x00: menu dispatcher state
    u32 animationState;        // 0x04: animation callback substate
    u32 page;                  // 0x08: the current menu page (a CampMenuPage: 0 closed, 1 root, 2-16 the pages and sub-pages h_campRequestRootMenuTransition switches on)
    u32 timer;                 // 0x0c
    u32 transitionComplete;    // 0x10
    KwlnTask* childTasks[10];  // 0x14
    KwlnTask* activeAnimation; // 0x3c
    KwlnTask* retainedAnimation; // 0x40
    u8 pad_44[0x20];       // 0x44
    HCdvd* cdvdTasks[2];       // 0x64
} CampMenuWork;

typedef struct CampPanelTransitionWork
{
    u32 state;                 // 0x00
    u32 frame;                 // 0x04
    s32 timer;                 // 0x08. Signed elapsed frame for fades/slides
    u32 page; // Provisional name: CampMenuWork reads the same word as timer through its own view so the page role may be a command code the transition reuses
    u32 visible;               // 0x10
    s16 drawId;                // 0x14
} CampPanelTransitionWork;

const char* h_campGetAcademicLevelString(s16 idx);
const char* h_campGetCharmLevelString(s16 idx);
const char* h_campGetCourageLevelString(s16 idx);

void* h_campUpdateTask(KwlnTask* task);
void h_campDestroyTask(KwlnTask* task);
KwlnTask* h_campCreateTask(KwlnTask* parent);
void* h_campUpdateSpriteSetupTask(KwlnTask* task);
void h_campDestroySpriteSetupTask(KwlnTask* task);
u32 h_campUpdatePagedCursor(u32 entryCount, u32 pageSize, s32* firstEntry, s32* selectedEntry);
void* h_campUpdatePersonaTextureControlTask(KwlnTask* task);
void h_campDestroyPersonaTextureControlTask(KwlnTask* task);
KwlnTask* h_campCreatePersonaTextureControlTask(KwlnTask* parent, u32 resourceId);
void h_campReplacePersonaTextureControlResource(u32 resourceId);

void* h_campUpdateRootDrawTask(KwlnTask* task);
u32 h_campGetRootCommand(KwlnTask* task);
void h_campBeginRootScreenExit(KwlnTask* task);
void h_campBeginRootItemExit(KwlnTask* task);
void h_campBeginRootClose(KwlnTask* task);
void h_campDestroyRootDrawTask(KwlnTask* task);
KwlnTask* h_campCreateRootDrawTask(KwlnTask* parent, KwlnTask* menuTask, u32 menuMode);
/* Empty, so its callers fix the parameter order: floats first (00125fa8 loads y and depth before the cutoff, 00125e50 copies y before a0). */
void h_campNoopRootDrawCallback(f32 x, f32 y, f32 depth, s16 cutoff, s32 scale);
void h_campDrawRootUi(CampRootDrawWork* work, f32 alpha);

void h_campStartRootMenuEntryTransitions(CampRootDrawWork* work, f32 depth);
void h_campUpdateRootMenuEntryEffect(CampRootDrawWork* work, f32 depth);
void h_campStartRootMenuEntryFadeIn(CampRootDrawWork* work, f32 depth);
void h_campUpdateRootMenuEntryTransition(CampRootDrawWork* work, f32 depth);
void h_campStartRootMenuEntryFadeOut(CampRootDrawWork* work, f32 depth);
void h_campUpdateRootMenuEntryFadeOut(CampRootDrawWork* work, f32 depth);
void h_campStartRootMenuEntryFadeOutTwin(CampRootDrawWork* work, f32 depth);
void h_campUpdateRootMenuEntryFinish(CampRootDrawWork* work, f32 alpha);
void h_campUpdateRootMenuSelectionEffect(CampRootDrawWork* work, f32 depth);
u32 h_campGetRootMenuTransitionComplete(KwlnTask* task);
u32 h_campRequestRootMenuTransition(KwlnTask* task, u32 command);

struct CampMenuDrawItem;
struct MaestroBlobNode;
u32 h_campSystemUpdateCalendarRecords(struct CampMenuDrawItem* entries, struct MaestroBlobNode** resources,
                 s32 month, s32 day);
KwlnTask* h_campSystemCreateConfigMenuDrawTask(KwlnTask* parent);
void* h_campUpdateMenuTask(KwlnTask* task);
void h_campDestroyMenuTask(KwlnTask* task);
KwlnTask* h_campCreateMenuTask(KwlnTask* parent);
void h_campUpdateMainMenuAnimation(KwlnTask* task);
void h_campUpdateStatusMainAnimation(KwlnTask* task);
void h_campUpdateStatusDetailAnimation(KwlnTask* task);
void h_campUpdateStatusPersonaAnimation(KwlnTask* task);
void h_campUpdateStatusExitTransition(KwlnTask* task);
void h_campUpdateStatusFadeTransition(KwlnTask* task);
void h_campUpdateItemMainAnimation(KwlnTask* task);
void h_campUpdateItemDetailAnimation(KwlnTask* task);
void h_campUpdateItemAnimationBlend(KwlnTask* task);
void h_campUpdateItemsToEquipmentAnimation(KwlnTask* task);
void h_campUpdateEquipmentToItemsAnimation(KwlnTask* task);
void h_campUpdateItemsToKeyItemsAnimation(KwlnTask* task);
void h_campUpdateKeyItemsToItemsAnimation(KwlnTask* task);
void h_campUpdateEquipmentToKeyItemsAnimation(KwlnTask* task);
void h_campUpdateKeyItemsToEquipmentAnimation(KwlnTask* task);
void h_campUpdateSocialMainAnimation(KwlnTask* task);
void h_campUpdateSocialDetailAnimation(KwlnTask* task);
void h_campUpdateSocialTransition(KwlnTask* task);
void h_campUpdateSkillMainAnimation(KwlnTask* task);
void h_campUpdateEquipMainAnimation(KwlnTask* task);
void h_campUpdateSkillDetailAnimation(KwlnTask* task);
void h_campUpdateEquipDetailAnimation(KwlnTask* task);
void h_campUpdateSkillEquipBlend(KwlnTask* task);
void h_campUpdateSkillEquipExitBlend(KwlnTask* task);
void h_campUpdatePersonaMainAnimation(KwlnTask* task);
void h_campUpdatePersonaDetailAnimation(KwlnTask* task);
void h_campUpdatePersonaBlend(KwlnTask* task);
void h_campUpdateSystemMainAnimation(KwlnTask* task);
u32 h_campRequestPcKaniTransition(KwlnTask* task, u32 command);
void* h_campUpdatePanelTransition(KwlnTask* task);
void h_campSystemDestroyFrStatusRootTask(KwlnTask* task);

#endif
