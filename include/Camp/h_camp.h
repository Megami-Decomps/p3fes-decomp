#ifndef H_CAMP_H
#define H_CAMP_H

#include "Utils.h"

#include "Camp/DrawTransition.h"

/* One 0x44-byte draw slot of the equipment panel's blur/backdrop strip. The buffer is a
 * blob (u8* drawBuffer), so the strip is addressed by declaring this record and indexing it
 * from the strip's base offset (0x7fc into the row). */
typedef struct CampMenuBlurItem
{
    u8 reserved00[0x34];
    CampPair position;   /* 0x34: the slot's top-left corner pair */
    u8 reserved3c[0x08];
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
    void* maestroResources[14]; // 0x04: nodes built from camp_all.pak entries
    HCdvd* archive;            // 0x3c
    void* ownedResource;       // 0x40
    void* cleanupOwner;        // 0x44
} CampSpriteSetupWork;

typedef struct CampPersonaTextureControlWork
{
    u32 state;                 // 0x00: asynchronous archive state
    u32 resourceId;            // 0x04: persona texture id
    HCdvd* cdvd;               // 0x08
    void* archive;             // 0x0c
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
    u16 reserved02;            // 0x02
    u32 quantity;              // 0x04
    u8 byte08;                 // 0x08
    u8 byte09;                 // 0x09
    u16 value0a;               // 0x0a
    u16 value0c;               // 0x0c
    u16 value0e;               // 0x0e
    u16 value10;               // 0x10
} CampTargetItemRecord;

typedef struct CampEquipmentEntry
{
    u32 itemId;                 /* +0x00 */
    s32 sourceIndex;            /* +0x04 */
    u32 unknown08;              /* +0x08; zeroed when the item panel is opened */
    u32 ownedFlag;              /* +0x0c */
    u32 availableFlag;          /* +0x10 */
    u32 categoryMask;           /* +0x14 */
    u8 effect;                  /* +0x18 */
    u8 slotType;                /* +0x19 */
    u8 equipmentClass;          /* +0x1a */
    u8 reserved1b;              /* +0x1b */
    u16 valueA;                 /* +0x1c */
    u16 valueB;                 /* +0x1e */
    u16 valueC;                 /* +0x20 */
    u16 valueD;                 /* +0x22 */
} CampEquipmentEntry;
typedef char CampEquipmentEntrySize[(sizeof(CampEquipmentEntry) == 0x24) ? 1 : -1];

typedef struct CampEquipmentWork
{
    u8 reserved00[0x0c];
    u32 categoryCounts[0x15];   /* +0x0c */
    u32 reserved60;             /* +0x60 */
    CampEquipmentEntry entries[320];   /* +0x64, through +0x2d64 */
    s32 entryCount;             /* +0x2d64 */
    s32 selectedEntry;          /* +0x2d68 */
    s32 firstVisibleEntry;      /* +0x2d6c */
} CampEquipmentWork;
typedef char CampEquipmentWorkSize[(sizeof(CampEquipmentWork) == 0x2d70) ? 1 : -1];

void FUN_0013d1a0(CampPair position, f32 depth, CampEquipmentWork* work, s32 fade);
void FUN_0013fca0(CampPair position, f32 depth, CampEquipmentWork* work, s32 fade);
void FUN_00169110(s16 sourceId, CampPair position, CampEquipmentWork* work, s32 fade);
void FUN_001691F0(s16 sourceId, CampPair position, CampEquipmentWork* primary, CampEquipmentWork* other, s32 fade);

typedef struct CampMenuWork
{
    u32 state;                 // 0x00: menu dispatcher state
    u32 animationState;        // 0x04: animation callback substate
    u32 page;                  // 0x08: the current menu page (0 closed, 1 root, 2-16 the pages and sub-pages h_campRequestRootMenuTransition switches on)
    u32 timer;                 // 0x0c
    u32 transitionComplete;    // 0x10
    KwlnTask* childTasks[10];  // 0x14
    KwlnTask* activeAnimation; // 0x3c
    KwlnTask* retainedAnimation; // 0x40
    u8 reserved44[0x20];       // 0x44
    HCdvd* cdvdTasks[2];       // 0x64
} CampMenuWork;

typedef struct CampPanelTransitionWork
{
    u32 state;                 // 0x00
    u32 frame;                 // 0x04
    s32 timer;                 // 0x08. Signed elapsed frame for fades/slides
    u32 unused_0c;
    u32 visible;               // 0x10
    s16 drawId;                // 0x14
} CampPanelTransitionWork;

const char* h_camp_getAcademicLevelString(s16 idx);
const char* h_camp_getCharmLevelString(s16 idx);
const char* h_camp_getCourageLevelString(s16 idx);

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

void h_campDrawRootMenuEntries(CampRootDrawWork* work, f32 alpha);
void h_campUpdateRootMenuEntryEffect(CampRootDrawWork* work, f32 alpha);
void h_campDrawRootMenuEntriesAlternate(CampRootDrawWork* work, f32 alpha);
void h_campUpdateRootMenuEntryTransition(CampRootDrawWork* work, f32 alpha);
void h_campDrawRootMenuEntriesClosing(CampRootDrawWork* work, f32 alpha);
void h_campUpdateRootMenuEntryFadeOut(CampRootDrawWork* work, f32 alpha);
void h_campDrawRootMenuEntriesFadeOut(CampRootDrawWork* work, f32 alpha);
void h_campUpdateRootMenuEntryFinish(CampRootDrawWork* work, f32 alpha);
void h_campUpdateRootMenuSelectionEffect(CampRootDrawWork* work, f32 alpha);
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
u32 h_campRequestMenuTransition(KwlnTask* task, u32 command);
void* h_campUpdatePanelTransition(KwlnTask* task);
void h_campSystemDestroyFrStatusRootTask(KwlnTask* task);

#endif
