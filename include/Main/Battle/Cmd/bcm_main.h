#ifndef BCM_MAIN_H
#define BCM_MAIN_H

#include "Utils.h"
#include "fr_font_internal.h"
#include "Main/Battle/Cmd/bp_list.h"
#include "Main/Battle/Panel/bp_panelWork.h"

// 8 bytes. Row of the command list
typedef struct BcmRow
{
    u32 flags;   // 0x00. Bit 0: cannot be used; bit 1 marks a fusion spell in the Skill list.
    u16 id;      // 0x04
    u16 pad_0006;  // 0x06
} BcmRow;

// 8 bytes. Two handles that are destroyed together
// 0x18 bytes. One queued command action of the battle command menu.
typedef struct BcmActionEntry
{
    u32 flags;     // 0x00
    u32 type;      // 0x04
    u32 icon;      // 0x08
    u16 id;        // 0x0c
    u16 pad_000e;    // 0x0e
    s32 value;     // 0x10. The AI tactic id (type 1)
    u32 selection; // 0x14. Selection result of the action (BcmWork.selectionResult, copied by bcmConfirmTacticTarget into the tactics row); passed as the second argument of btlTargetSelectionSetTargetByUnitId with the unit at the end of the input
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
    u16 pad_0002;  // 0x02
    u32 level;   // 0x04
} BcmPersonaRow;

// Work area of the battle command menu (bcm). The panel work area is embedded at 0x430.
typedef struct BcmWork
{
    u32 flags;                     // 0x0000
    u32 pendingDestroy;            // 0x0004. Teardowns waiting for the panel transition to end: bit 1 skill list (bcmDestroySkillList), 2 command resources (bcmDestroyCommandResources), 4 bcmDestroyOperationList; set by bcmFinishPanelTransition / bcmCommitTactics, bcmUpdate acts on each bit and clears it once bcmPanelIsTransitioning() is 0; the input state waits for 0
    u32 tutorialFlags;             // 0x0008. Tutorials pending when the command input begins (bcmBeginCommandInput): 1 a fusion spell message is to be shown (bcmIsFusionSpellMessagePending), 2 tactics (bcmIsTacticsTutorialPending), 4 basic (bcmCanStartBasicTutorial); bcmUpdate reads it again when a tutorial ends
    u32 availableCommands;          // 0x000C. Bit mask of the command buttons the wheel offers this turn, one bit per button (0x20 attack, 1 skill, 2 item, 4 persona, 8, 0x10 escape, 0x40 wait); set while the command's panelFlags bit is clear (bcmCheckAttackCommandUsable, bcmCheckEscapeCommandUsable, bcmCheckWaitCommandUsable and the list builders), read by the button loop in bcmUpdate and by the L1 (needs 4) and Square (needs 0x40) shortcuts
    u32 state;                     // 0x0010
    u32 personaSubState;           // 0x0014. Sub-state of the persona list (menu state 3): 0 the list, 1 the persona's detail page.
    u32 supportSubState;           // 0x0018. Sub-state of the Support list (menu state 6): 0 choosing, 1 waiting for the Analyze target selection, 2 analysis requested, 3..8 message phases, 9 closing (bcmCloseSupportList sets it).
    u32 tacticsSubState;           // 0x001C. Sub-state of the tactics overlay (menu state 5): 0 choosing, 1 waiting for an Assign Target selection, 2 closing.
    u32 supportKind;                // 0x0020. Kind of the support character, bpMiscGetSupportKind(): 0 and 1 are the two support characters (flags 0x141 / 0x140), 2 none (no Support list); 1 adds the Oracle row to the Support list
    s32 commandMessageIndex;                  // 0x0024
    BcmRow rows[8];                // 0x0028
    u8 pad_0068[8];                // 0x0068
    s32 rowShown;                  // 0x0070. Rows of the skill list that are shown, min(rowTotal, 4) (rowList.shown)
    u32 rowTotal;                  // 0x0074. Rows of the skill list in total (bcmCreateSkillList; rowList.total, BcmPanel.listTotal)
    struct FrFontLineLayout* rowHandles[5];             // 0x0078
    struct FrFontLineLayout *listHandles[4]; // 0x008C
    s16 itemIds[0xE0];             // 0x009C
    s32 itemShown;                 // 0x025C. Item rows shown, up to 4 (bcmCreateItemRowTexts sets it to the labels it created; itemList.shown)
    s32 itemTotal;                 // 0x0260. Usable items in total (bcmCreateItemList counts them; itemList.total, BcmPanel.listTotal)
    struct FrFontLineLayout *handle264;     // 0x0264
    BcmPersonaRow personaRows[12]; // 0x0268
    struct FrFontLineLayout* personaHandles[4]; // 0x02C8
    s32 personaShown;              // 0x02D8
    s32 personaCount;              // 0x02DC
    BcmActionEntry operationRows[6];     // 0x02E0 // Provisional name: the rows are the Tactics member list, but 'operation' follows the debug strings and the in-game menu says Tactics
    BcmHandlePair operationLabels[6];  // 0x0370 // Provisional name: the label pair per row is read from one creator and one destroyer
    u8 pad_03a0[8];                // 0x03A0
    s32 operationTotal;               // 0x03A8 // Provisional name: the Total / Shown family and 'operation' are the reading, the list is the Tactics member list
    s32 operationShown;           // 0x03AC // Provisional name: the family name follows operationTotal, the visible-row limit of 7 is read from one function
    u32 tacticIds[10];             // 0x03B0. Tactic ids 1..10 of the Tactics list, one per row (bcmCreateTacticsList); the id minus 1 indexes sBcmTacticNames
    struct FrFontLineLayout* tacticLabels[10]; // 0x03D8 // Provisional name: the old name said item labels but the lines are the tactic names, the replacement is from one refresh function
    s32 tacticsShown;              // 0x0400. Tactics rows shown, min(tacticsTotal, 4) (bcmCreateTacticsList; tacticsList.shown)
    s32 tacticsTotal;              // 0x0404. Tactics in total (bcmCreateTacticsList; tacticsList.total)
    s32 supportTypes[3];            // 0x0408. Row types of the Support list: 0 Analyze, 1 Request Help, 2 Oracle (bcmCreateSupportList)
    struct FrFontLineLayout* supportLabels[3];  // 0x0414 // Provisional name: the old name said action labels but the rows are the Support commands of the navigator
    s32 targetTotal;               // 0x0420. Targets in total (bcmCreateSupportList; supportList.total)
    s32 targetShown;               // 0x0424. Target rows shown, min(targetTotal, 4) (supportList.shown)
    u32 selectionResult;           // 0x0428. Result of the selection (bseGetSelectionResult once bseIsSelectionPending() is 0); bcmConfirmTacticTarget copies it into BcmActionEntry.selection
    u8 pad_042c[4];                // 0x042C
    BcmPanel panel;                // 0x0430
    u8 pad_7648[0xC];              // 0x7648
    u32 analyzeTargetUnitId;       // 0x7654. Unit id the player picked as the Analyze target (bcmUpdate state 6 stores it, basRequestAnalyze and bcmEndCommandInput read it).
    BpListWork rowList;           // 0x7658
    BpListWork itemList;           // 0x768C
    BpListWork personaList;           // 0x76C0
    BpListWork operationList;           // 0x76F4 // Provisional name: 'operation' is the debug-string spelling of the Tactics member list
    BpListWork tacticsList;           // 0x7728
    BpListWork supportList;           // 0x775C // Provisional name: 'support' is the reading of the three row kinds
    s32 commandArchive;                // 0x7790
    s32 tacticsArchive;             // 0x7794. Message archive handle of bpResGetTacticsMessage (itfMesMngInitialize); its only use is the tactic description text in bcmRefreshTacticsRowTexts
    s32 actionArchive;                  // 0x7798
    struct FrFontLineLayout* ownedLayout;                  // 0x779C
    u32 panelFlags;                // 0x77A0. Bits 1-6: one per command panel button
    s32 panelFadeFrame;                  // 0x77A4
    FrFontLineLayout* detailLabel; // 0x77A8. Detail label of the open tactics/target list (frFontCreateTextList layout, copied to panel.overlay.detailLabel); released with frFontListReleaseWhenFaded
    FrFontLineLayout* detailDescription; // 0x77AC. Detail description of the open tactics list (from sBcmTacticNames, copied to panel.overlay.detailDescription); released with frFontListReleaseWhenFaded when set
    u32 requestHelpBlockedReason;                  // 0x77B0
} BcmWork;

/* Battle command work area shared by the command and panel callbacks. */
extern BcmWork* gBcmWork;

u32 bcmIsItemUsable(u32 id);
void bcmInitCommandPanelEntries(BpListWork* panel);
void bcmFinishPanelTransition(void);
void bcmDisableSkillCommand(void);
void bcmEnableAttackCommand(void);
void bcmDestroyOwnedResourceThunk(void);
void bcmDestroyCommandResources(void);
void bcmStartTacticsTutorial(void);
void bcmStartBasicTutorial(void);
void bcmDestroyOwnedResourceImpl(void);
void bcmPlayRandomPartyVoice(void);
void bcmDestroy(void);
void bcmSuspendCommandInput(void);
void bcmUnlockCommandInput(void);
void bcmResumeCommandInput(void);
void bcmCancelConfirmedCommand(void);
void bcmDisableAttackCommand(void);
void bcmDisableItemCommand(void);
void bcmDisablePersonaCommand(void);
void bcmDisableEscapeCommand(void);
void bcmDisableWaitCommand(void);
void bcmDisableOperationCommand(void);
void bcmEnableSkillCommand(void);
void bcmEnableItemCommand(void);
void bcmEnablePersonaCommand(void);
void bcmEnableEscapeCommand(void);
void bcmEnableWaitCommand(void);
void bcmEnableOperationCommand(void);
u32 bcmIsFusionSpellMessagePending(void);
u32 bcmIsTacticsTutorialPending(void);
u32 bcmCanStartBasicTutorial(void);
void bcmDestroyOwnedResource(void);
void bcmSetPanelFadeOutRequest(void);
void bcmClearPanelFadeOutRequest(void);
void bcmSetPanelFadeOutHold(void);
void bcmClearPanelFadeOutHold(void);
u32 bcmIsCommandInputReady(void);
void bcmDraw(void);

#endif
