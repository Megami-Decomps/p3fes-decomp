#ifndef BP_ROOT_H
#define BP_ROOT_H

#include "Utils.h"
#include "rw/std/stddef.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Cmd/bsa_main.h"
#include "Main/Battle/Cmd/bcm_main.h"
#include "Main/Battle/Panel/baus_main.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Main/Battle/Cmd/bp_tut.h"
#include "Main/Battle/Cmd/bp_tuta.h"
#include "Main/Battle/Cmd/bpe_main.h"
#include "Main/Battle/Cmd/bp_rush.h"
#include "Main/Battle/Cmd/bas_main.h"
#include "Main/Battle/Cmd/bai_main.h"
#include "Main/Battle/Cmd/bpc_main.h"
#include "Main/Battle/Cmd/bse_main.h"
#include "Main/Battle/Cmd/bpo_main.h"
#include "Main/Battle/Cmd/bpd_main.h"
#include "Main/Battle/Cmd/bp_dialog.h"
#include "Main/Battle/Panel/bp_persona.h"

// 0x35030 bytes
typedef struct BpRootWork
{
    u32 flags;                  // 0x00000
    u32 unused0004; // 0x00004. written only by bpRootCreateTasks (zeroed once)
    KwlnTask* drawTask;         // 0x00008
    u32 selectionMode;                   // 0x0000c // Provisional name: 'selection mode' is the reading of one request function
    u32 analyzeUnitId;          // 0x00010
    u8 pad_0014[0xc];             // 0x00014
    BcmWork command;           // 0x00020
    u8 pad_77d4[0x77c0 - sizeof(BcmWork)];
    BattlePanelWork autoSupport; // 0x077e0
    u8 pad_a134[0x4760 - sizeof(BattlePanelWork)];
    BppMainWork partyPanels;    // 0x0bf40. The party status panels (bppMainInit initialises them)
    BsaWork analyze;            // 0x119b0
    BseSelectionWork selection; // 0x1c080
    BpResWork resources;  // 0x1c08c. The panel resources: textures and message archives (bpResInit)
    u8 pad_1c114[0xc];          // 0x1c114
    u8 information[0xf500];    // 0x1c120
    BpcWork targetCursor;      // 0x2b620
    BpcPanelWork actionBanner;  // 0x32910. The action name banner (bpmInit stores it in sBpc324)
    BpeWork tutorialMessage;         // 0x32f20
    BasWork basWork;            // 0x32f30. basInit(&basWork) stores it in gBasMainWork
    u8 pad_32f38[8];            // 0x32f38
    BaiEffectWork introEffect; // 0x32f40 // Provisional name: runev2p-bai: baiMainDraw patched to ret leaves all shots identical (intro shots +6 / +20 / +50 flips after the battle starts and all later): the intro effect is not visible there (it plays before them or baiMainDraw does not draw it)
    s32 introMode;              // 0x33310 // Provisional name: 'intro mode' follows the setter's name and the effect's use
    BpTutWork tutWork;          // 0x33314
    BpTutaWork tutaWork;        // 0x33328
    BpoVoiceWork turnPopup; // 0x33340 // Provisional name: runev2p-bto: bpoDraw patched to ret leaves all 9 shots identical (no popup at a unit's turn start appears in the base shots either)
    BpdPanelWork downMarkers;     // 0x33650 // Provisional name: runev2p-btd: bpdDraw patched to ret changes none of 11 shots (9 Skill / attack shots, 2 All-Out prompt shots); but bpdDraw draws only while bpRootEnableDownMarkers is on (the command and target states re-enable it, confirm disables it: btlAction.c:1536 / 1688 / 1605 / 1795) and a unit is DOWN (bpd_main.c:154, bpdUpdate), which none of those shots had; the orange '!!' over the downed foe at the All-Out prompt is therefore not bpdDraw's output (it is drawn elsewhere) and the ablation did not test the name
    BpDialogWork dialog;       // 0x341b0. Work area of the yes/no dialog (bpDialogInit stores it in gBpDialogWork; 0x530 bytes)
    BpRushWork rush;          // 0x346e0. Work area of the rush panel (bpRushInit installs it in gBpRushWork)
    BpPersonaWork persona;      // 0x34f00
    u8 pad_34f0c[4];            // 0x34f0c
    u8 endScreen[0x120];        // 0x34f10
} BpRootWork;

typedef char BpRootWork_size_must_be_0x35030[sizeof(BpRootWork) == 0x35030 ? 1 : -1];
typedef char BpRootSupportOffset[offsetof(BpRootWork, autoSupport) == 0x77e0 ? 1 : -1];
typedef char BpRootPartyOffset[offsetof(BpRootWork, partyPanels) == 0xbf40 ? 1 : -1];
typedef char BpRootWork_persona_at_0x34f00[offsetof(BpRootWork, persona) == 0x34f00 ? 1 : -1];
typedef char BpRootWork_endScreen_at_0x34f10[offsetof(BpRootWork, endScreen) == 0x34f10 ? 1 : -1];

/* The assignment tactic and support Analyze requests pass through bseRequestSelection.
 * These modes select result flags, not the battle command or the command task state. */
typedef enum BpSelectionMode {
    BP_SELECT_ASSIGN_TARGET = 0,
    BP_SELECT_ANALYZE_TARGET = 1
} BpSelectionMode;

typedef enum BpCommandResultFlag {
    BP_RESULT_ASSIGN_TARGET = 1,
    BP_RESULT_ANALYZE_TARGET = 2
} BpCommandResultFlag;

// 20 bytes
typedef struct BpRootCommandResult
{
    u32 flags;      // 0x00
    s32 state;      // 0x04. Command; only the payload slots for that command need be filled
    u16 value0;     // 0x08. Item ID
    u16 skillId;    // 0x0a. Skill or tactics payload (zero for assignment)
    u16 value2;     // 0x0c. Persona ID
    u16 value3;     // 0x0e
    u32 unitId;     // 0x10
} BpRootCommandResult;

typedef char BpRootCommandResult_size_must_be_0x14[sizeof(BpRootCommandResult) == 0x14 ? 1 : -1];

// 28 bytes
typedef struct BpRootEffectDesc
{
    u32 value0;     // 0x00
    u32 value1;     // 0x04
    u32 flags;      // 0x08
    u32 unused000c; // 0x0c. written only by btlFormationUpdate050aPacket (the attacker unit id); the effect consumer never reads it
    u32 unitId;     // 0x10
    s32 level;      // 0x14
    u32 countArg;   // 0x18
} BpRootEffectDesc;

typedef char BpRootEffectDesc_size_must_be_0x1c[sizeof(BpRootEffectDesc) == 0x1c ? 1 : -1];

KwlnTask* bpRootCreateTasks(KwlnTask* parent);
void bpRootDestroy(KwlnTask* btlPanelTask);
void bpRootRebuildPartyPanels(void);
void bpRootCreateUnitHitPopup(BpRootEffectDesc* descriptor);
s32 bpRootHasUnitHitPopup(u32 unitId);
u32 bpRootIsAnalyzeActive(void);
u32 bpRootIsAnalyzeTransitioning(void);
void bpRootSetIntroMode(s32 mode);
void bpRootBeginAnalyze(u32 unitId);
void bpRootBeginFullAnalysis(u32 unitId);
void bpRootEndAnalyze(void);
void bpRootAddSelectedUnit(u32 unitId);
void bpRootConfirmTargetSelection(void);
void bpRootCancelTargetSelection(void);
void bpRootSelectTargetUnit(u32 unitId);
void bpRootShowActionNameBannerFromArchive(s32 handle, s32 recordIndex);
u32 bpRootGetSelectedTargetUnitId(void);
void bpcAddSelectedUnit(u32 unitId);
void bpRootRequestRushSecondaryHide(void);
u32 bpRootIsAnyTutorialPending(void);
u32 bpRootGetUnitHudScreenPosition(u32 unitId, RwV2d* screenPosition);
void bpRootStartTurnPopup(s32 mode); // forwards its mode to bpoStartTurnPopup

void bpRootShowRoundUpDialog(u32 charId);
u32 bpRootIsRoundUpDialogAnswered(void);
u32 bpRootGetRoundUpDialogSelection(void);
void bpRootCloseRoundUpDialog(void);
u32 bpRootIsEscapeDialogAnswered(void);
u32 bpRootGetEscapeDialogSelection(void);
void bpRootShowEscapeDialog(u32 id);
void bpRootCompleteSelection(u32 arg);
u32 bpRootIsLoadingResources(void);
u32 bpRootIsFusionSpellMessagePending(void);
u32 bpRootIsFusionSpellMessageActive(void);

u32 bpRootIsIntroEffectActive(void);

void bpRootCloseEscapeDialog(void);

void bpRootDisableWaitCommand(void);

void bpRootDisableOperationCommand(void);

void bpRootStartPanelDamageFlash(s16 pcId);

#endif
void bpRootShowRushSpinner();
void bpRootHideRushSpinner();
void bpRootCancelCommandDecision(void);
void bpRootCancelSelection(void);
void bpRootRequestResources(void);
void bpRootDisableAttackCommand(void);
void bpRootDisableItemCommand(void);
void bpRootDisablePersonaCommand(void);
void bpRootDisableEscapeCommand(void);
void bpRootBeginCommandInput(void);
void bpRootEnableAttackCommand(void);
void bpRootDisableSkillCommand(void);
void bpRootEnableSkillCommand(void);
void bpRootEnableItemCommand(void);
void bpRootEnablePersonaCommand(void);
void bpRootEnableEscapeCommand(void);
void bpRootEnableWaitCommand(void);
void bpRootEnableOperationCommand(void);
void bpRootGetCommandResult(BpRootCommandResult* result);
void bpRootClearRushSecondaryHideRequest(void);
u32 bpRootReturn0(void);
void bpRootHidePartyPanelsForAction(void);
void bpRootShowPartyPanelsAfterAction(void);
u32 bpRootIsInputReady(void);
void bpRootRequestSelection(u32 mode);
void bpRootRequestAnalyze(u32 unitId);
void bpRootBeginTargetSelection(s32 id);
void bpRootShowSelectCursor(void);
void bpRootHideSelectCursor(void);
void bpRootEndCommandInput(void);
u32 bpRootHasCommandResult(void);
void bpRootStartFusionSpellMessage(void);
