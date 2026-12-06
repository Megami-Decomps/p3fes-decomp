#ifndef BCM_MAIN_H
#define BCM_MAIN_H

#include "Utils.h"
#include "fr_font_internal.h"
#include "Main/Battle/Cmd/bp_list.h"
#include "Main/Battle/Panel/bp_panelWork.h"

// 8 bytes. Row of the command list
typedef struct BcmRow
{
    u32 flags;   // 0x00. Bit 0: cannot be used, bit 1: not available
    u16 id;      // 0x04
    u16 unk_06;  // 0x06
} BcmRow;

// 8 bytes. Two handles that are destroyed together
// 0x18 bytes. One queued command action of the battle command menu.
typedef struct BcmActionEntry
{
    u32 flags;     // 0x00
    u32 type;      // 0x04
    u32 icon;      // 0x08
    u16 id;        // 0x0c
    u16 unk_0e;    // 0x0e
    s32 value;     // 0x10. The AI tactic id (type 1)
    u32 selection; // 0x14. Selection result of the action (BcmWork.selectionResult, copied by FUN_002065A0 into the tactics row); passed as the second argument of func_002c0a50 with the unit at the end of the input
} BcmActionEntry;

typedef struct BcmHandlePair
{
    struct FrFontLineLayout *first;  // 0x00
    struct FrFontLineLayout *second; // 0x04
} BcmHandlePair;

// 8 bytes. Persona entry of the persona list
typedef struct BcmPersonaRow
{
    u16 id;      // 0x00
    u16 unk_02;  // 0x02
    u32 level;   // 0x04
} BcmPersonaRow;

// Work area of the battle command menu (bcm). The panel work area is embedded at 0x430.
typedef struct BcmWork
{
    u32 flags;                     // 0x0000
    u32 pendingDestroy;            // 0x0004. Teardowns waiting for the panel transition to end: bit 1 skill list (bcmDestroySkillList), 2 command resources (bcmDestroyCommandResources), 4 FUN_00204BE0; set by bcmFinishPanelTransition / FUN_00204AF0, bcmUpdate acts on each bit and clears it once bcmPanel0022b4e0() is 0; the input state waits for 0
    u32 tutorialFlags;             // 0x0008. Tutorials pending when the command input begins (bcmBeginCommandInput): 1 current unit (bcmIsCurrentUnitTutorialPending), 2 tactics (bcmIsTacticsTutorialPending), 4 basic (bcmCanStartBasicTutorial); bcmUpdate reads it again when a tutorial ends
    u32 unk_000C;                  // 0x000C
    u32 state;                     // 0x0010
    u32 unk_0014;                  // 0x0014
    u32 unk_0018;                  // 0x0018
    u32 unk_001C;                  // 0x001C
    u32 unk_0020;                  // 0x0020
    s32 commandMessageIndex;                  // 0x0024
    BcmRow rows[8];                // 0x0028
    u8 unk_0068[8];                // 0x0068
    s32 rowShown;                  // 0x0070. Rows of the skill list that are shown, min(rowTotal, 4) (rowList.shown)
    u32 rowTotal;                  // 0x0074. Rows of the skill list in total (bcmCreateSkillList; rowList.total, BcmPanel.listTotal)
    struct FrFontLineLayout* rowHandles[5];             // 0x0078
    struct FrFontLineLayout *listHandles[4]; // 0x008C
    s16 itemIds[0xE0];             // 0x009C
    s32 itemShown;                 // 0x025C. Item rows shown, up to 4 (FUN_00203030 sets it to the labels it created; itemList.shown)
    s32 itemTotal;                 // 0x0260. Usable items in total (FUN_00202D70 counts them; itemList.total, BcmPanel.listTotal)
    struct FrFontLineLayout *handle264;     // 0x0264
    BcmPersonaRow personaRows[12]; // 0x0268
    struct FrFontLineLayout* personaHandles[4]; // 0x02C8
    s32 personaShown;              // 0x02D8
    s32 personaCount;              // 0x02DC
    BcmActionEntry actions[6];     // 0x02E0
    BcmHandlePair handlePairs[6];  // 0x0370
    u8 unk_03A0[8];                // 0x03A0
    s32 actionCount;               // 0x03A8
    s32 handlePairCount;           // 0x03AC
    u32 ids3b0[10];                // 0x03B0
    struct FrFontLineLayout* overlayItemLabels[10]; // 0x03D8
    s32 tacticsShown;              // 0x0400. Tactics rows shown, min(tacticsTotal, 4) (FUN_002057C0; tacticsList.shown)
    s32 tacticsTotal;              // 0x0404. Tactics in total (FUN_002057C0; tacticsList.total)
    s32 types408[3];               // 0x0408
    struct FrFontLineLayout* overlayActionLabels[3];  // 0x0414
    s32 targetTotal;               // 0x0420. Targets in total (FUN_00206740; targetList.total)
    s32 targetShown;               // 0x0424. Target rows shown, min(targetTotal, 4) (targetList.shown)
    u32 selectionResult;           // 0x0428. Result of the selection (bseGetSelectionResult once bseIsSelectionPending() is 0); FUN_002065A0 copies it into BcmActionEntry.selection
    u8 unk_042C[4];                // 0x042C
    BcmPanel panel;                // 0x0430
    u8 unk_7648[0xC];              // 0x7648
    u32 unk_7654;                  // 0x7654
    BpListWork rowList;           // 0x7658
    BpListWork itemList;           // 0x768C
    BpListWork personaList;           // 0x76C0
    BpListWork actionList;           // 0x76F4
    BpListWork tacticsList;           // 0x7728
    BpListWork targetList;           // 0x775C
    s32 commandArchive;                // 0x7790
    s32 itemArchive;                // 0x7794
    s32 actionArchive;                  // 0x7798
    struct FrFontLineLayout* ownedLayout;                  // 0x779C
    u32 panelFlags;                // 0x77A0. Bits 1-6: one per command panel button
    s32 panelFadeFrame;                  // 0x77A4
    FrFontLineLayout* detailLabel; // 0x77A8. Detail label of the open tactics/target list (FUN_003b0970 layout, copied to panel.overlay.detailLabel); released with frFontListReleaseWhenFaded
    FrFontLineLayout* detailDescription; // 0x77AC. Detail description of the open tactics list (from sBcmTacticNames, copied to panel.overlay.detailDescription); released with frFontListReleaseWhenFaded when set
    u32 unk_77B0;                  // 0x77B0
} BcmWork;

/* Battle command work area shared by the command and panel callbacks. */
extern BcmWork* gBcmWork;

u32 bcmIsItemUsable(u32 id);
void bcmFinishPanelTransition(void);
void bcm00207a10(void);
void bcm00207bf0(void);
void bcmDestroyOwnedResourceCallback(void);
void bcmDestroyCommandResources(void);
void bcmStartTacticsTutorial(void);
void bcmStartBasicTutorial(void);
void bcmDestroyOwnedResourceImpl(void);
void bcmPlayRandomPartyVoice(void);
void bcmDestroy(void);
void FUN_00201C30(void);
void FUN_00201D10(void);
void FUN_00201E00(void);
void FUN_00205410(void);
void FUN_002079C0(void);
void FUN_00207A60(void);
void FUN_00207AB0(void);
void FUN_00207B00(void);
void FUN_00207B50(void);
void FUN_00207BA0(void);
void func_00207c40(void);
void func_00207c90(void);
void func_00207ce0(void);
void func_00207d30(void);
void func_00207d80(void);
void func_00207dd0(void);
u32 bcmIsCurrentUnitTutorialPending(void);
u32 bcmIsTacticsTutorialPending(void);
u32 bcmCanStartBasicTutorial(void);
void bcmDestroyOwnedResource(void);
void func_002085e0(void);
void func_00208630(void);
void func_00208680(void);
void func_002086d0(void);
u32 bcmIsCommandInputReady(void);
void bcmDraw(void);

#endif
