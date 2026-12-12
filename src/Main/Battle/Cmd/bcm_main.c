#include "Main/Battle/Cmd/bcm_main.h"
#include "Main/datAuxData.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Panel/bp_root.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/g_data.h"
#include "Battle/btlUnit.h"
#include "Battle/btlEffectTarget.h"
#include "Main/Battle/Panel/bp_misc.h"
#include "Battle/btlSkillData.h"
#include "rw/rprandom.h"
#include "Main/Battle/Panel/bcm_panel.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bse_main.h"
#include "frFont.h"
#include "itfMesRecords.h"
#include "Main/Battle/Panel/bp_persona.h"
#include "nmCmdList.h"
#include "Main/Battle/Data/datCalc.h"
#include "h_snd.h"
#include "Battle/btlEfficacy.h"
#include "Battle/btlEffect.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Battle/btlSupport.h"
#include "Main/Battle/Cmd/bpe_main.h"
#include "Main/Battle/Data/datUnit.h"
#include "pcId.h"
#include "GameIds/skillIds.h"
#include "GameIds/encountIds.h"
#include "g_flags.h"
#include "frFontIds.h"
#include "Main/Battle/Cmd/bcm_ids.h"
#include "GameIds/aiTactic.h"
#include "Battle/btlMessageIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "hsndIds.h"
#include "Main/Battle/Cmd/bp_list.h"
/* Tactic label table below: tactic ID - 1, raw slot-2 text. See docs/modder-joins.md#tactic-label. */
void basRequestAnalyze(u32 unitId);
u32 basIsAnalyzePending(void);
static const char *const sBcmTacticNames[10] = // 00684f00
{
    "Act Freely",
    "Knock Down",
    "Attack Fallen",
    "Full Assault",
    "Heal/Support",
    "Conserve SP",
    "Assign Target",
    "Same Target",
    "Stand By",
    "Orgia Mode",
};
u32 bcmIsSkillUsableInBattle(u32 id);
void bcmDestroyCommandResources(void);
u32 bcmIsItemUsable(u32 id);
void datSetAiTactic(s16 pcId, s16 aiTacticId);
int printf(const char*, ...);
void bcmPanelDestroy(void);
void bcmPanelOpen(u32 selection);
void bcmStoreOwnedResource(FrFontLineLayout* value);
static const char *sBcmLabelRequestHelp = "Request Help"; // 007cc418
static const char *sBcmLabelAllMembers = "All Members"; // 007cc414
static const char *sBcmLabelSupport = "Support"; // 007cc410
const char* datGetItemName(s16 id, s16 rank);
void bpRootShowRoundUpDialog(u32 id);
void bppMainEnable(void);
void bpcAddSelectedUnit(u32 unitId);
void bpResUpdate(void);
u32 bpResIsLoading(void);
void bppMainUpdate(void);
void bpResNoOp(void);
#include "Battle/battle.h"
#include "h_pad.h"
#include "Main/Battle/Cmd/bp_tut.h"
extern void bpTutaStart(void);
extern u32 bpMiscHasPartyMember(u32 id);
extern void bcmPanelCloseList(void);
extern void btlVoicePlayActionVoice(u32 id);
static void bcmPlayPartyVoiceForUnit(u32 unitId);
typedef struct BcmCommandEntry
{
    u32 flags;
    u32 type;
    u32 icon;
    u16 id;
} BcmCommandEntry;





typedef struct PanelSkillRow
{
    u32 flags;
    u32 handle;
    u32 type;
    u32 icon;
} PanelSkillRow;


BcmWork* gBcmWork; // 007ce2e8

void bcmOpenCommandWheel(void);
u32 bcmIsInputLocked(void);
void bcmCheckSkillCommandUsable(void);
void bcmCreateSkillList(void);
void bcmConfirmSkill(void);
void itfMesMngDestroyHandle(s32 mesHandleIdx);
void bcmPanelClose(void);
void bcmRefreshCommandWheel(void);
void bcmCreateSkillRowTexts(void);
void bcmUpdateSkillListPanel(void);
void bcmRefreshSkillRowTexts(void);
void bcmCreateItemRowTexts(void);
void bcmUpdateItemListPanel(void);
void bcmRefreshItemRowTexts(void);
void bcmCreatePersonaRowTexts(void);
void bcmUpdatePersonaListPanel(void);
void bcmRefreshPersonaRowTexts(void);
void bcmCreateOperationRowTexts(void);
void bcmRefreshOperationRowTexts(void);
void bcmReturnToOperationList(void);
void bcmRefreshTacticsRowTexts(void);
void bcmDestroyTacticsList(void);
void bcmCloseSupportList(void);
void bcmDestroySupportList(void);
void bcmUpdateSupportListPanel(void);
void bcmRefreshSupportRowTexts(void);
void bcmStartFusionSpellMessage(void);
u32 bcmGetSkillIconIndex(u32 id);
void bcmDestroySkillList(void);
void bcmCheckItemCommandUsable(void);
void bcmCreateItemList(void);
void bcmConfirmItem(void);
void bcmCheckPersonaCommandUsable(void);
void bcmCreatePersonaList(void);
void bcmDestroyPersonaList(void);
void bcmBuildOperationRows(void);
void bcmCreateOperationList(void);
void bcmCommitTactics(void);
void bcmDestroyOperationList(void);
void bcmUpdateOperationListPanel(void);
u32 bcmIsItemBattleListEligible(s32 id);
void bcmCheckAttackCommandUsable(void);
void bcmCheckEscapeCommandUsable(void);
void bcmCheckWaitCommandUsable(void);
void bcmUpdateTacticsListPanel(void);
void bcmConfirmTactic(void);
void bcmConfirmTacticTarget(void);

// Retail state-3 persona selection also handles input-driven left/right
// navigation and invokes bpPersona00267070 before the transition effect.
// The state-1/2/4 branches use the same input flag register as retail;
// these paths are reconstructed directly even though MWCC lays out the
// resulting switch differently from the retail object.

/* W420 verified: direct work indexing, sBcmTacticNames-relative strings, and corrected flag masks nd619/976B -> nd0/964B, window976B; rate 63.42% -> 0%. */
// W419 negative probe: bcmBeginCommandInput direct gBcmWork flag pointer nd521/988B, window976B (over window), rate52.73%; reverted.
// FUN_001FF890
void bcmBeginCommandInput(void)
{
    BcmWork* work;
    BmdHeader* message;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    if (work->panelFlags & BCM_DISABLE_ATTACK)
        printf("ATTACK : OFF\n");
    else
        printf("ATTACK : ON\n");
    if (work->panelFlags & BCM_DISABLE_SKILL)
        printf("SKILL : OFF\n");
    else
        printf("SKILL : ON\n");
    if (work->panelFlags & BCM_DISABLE_ITEM)
        printf("ITEM : OFF\n");
    else
        printf("ITEM : ON\n");
    if (work->panelFlags & BCM_DISABLE_PERSONA)
        printf("PERSONA : OFF\n");
    else
        printf("PERSONA : ON\n");
    if (work->panelFlags & BCM_DISABLE_ESCAPE)
        printf("ESCAPE : OFF\n");
    else
        printf("ESCAPE : ON\n");
    if (work->panelFlags & BCM_DISABLE_WAIT)
        printf("WAIT : OFF\n");
    else
        printf("WAIT : ON\n");
    if (work->panelFlags & BCM_DISABLE_OPERATION)
        printf("OPERATION : OFF\n");
    else
        printf("OPERATION : ON\n");
    work->flags &= ~BCM_FLAG_COMMAND_DECIDED;
    work->flags &= ~BCM_FLAG_INPUT_LOCKED;
    work->flags &= ~BCM_FLAG_SUSPENDED;
    work->flags &= ~BCM_FLAG_ALL_OUT_REQUESTED;
    work->flags &= ~BCM_FLAG_WAIT_REQUESTED;
    work->flags &= ~BCM_FLAG_NO_SKILL_USABLE;
    work->flags &= ~BCM_FLAG_NO_ITEM_USABLE;
    work->flags &= ~BCM_FLAG_NO_OPERATION_ROWS;
    work->flags &= ~BCM_FLAG_NO_PERSONA_SWITCH;
    work->pendingDestroy = 0;
    work->availableCommands = 0;
    if (datGetFlag(FLG_OPT_BATTLE_COMMAND_MEMORY))
    {
        work->commandMessageIndex = datGetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_COMMAND);
    }
    else
    {
        work->commandMessageIndex = BCM_WHEEL_ATTACK;
    }
    message = bpResGetTacticsMessage();
    work->tacticsArchive = itfMesMngInitialize(message);
    message = bpResGetCommandMessage();
    work->commandArchive = itfMesMngInitialize(message);
    message = bpResGetActionMessage();
    work->actionArchive = itfMesMngInitialize(message);
    work->panelFadeFrame = 0;
    bcmCheckAttackCommandUsable();
    bcmCheckSkillCommandUsable();
    bcmCheckItemCommandUsable();
    bcmBuildOperationRows();
    bcmCheckPersonaCommandUsable();
    bcmCheckEscapeCommandUsable();
    bcmCheckWaitCommandUsable();
    work->tutorialFlags = 0;
    if (bcmIsFusionSpellMessagePending()) work->tutorialFlags |= BCM_TUTORIAL_FUSION_SPELL;
    if (bcmIsTacticsTutorialPending()) work->tutorialFlags |= BCM_TUTORIAL_TACTICS;
    if (bcmCanStartBasicTutorial()) work->tutorialFlags |= BCM_TUTORIAL_BASIC;
    if (work->tutorialFlags & BCM_TUTORIAL_TACTICS)
    {
        bcmStartTacticsTutorial();
    }
    else if (work->tutorialFlags & BCM_TUTORIAL_BASIC)
    {
        bcmStartBasicTutorial();
    }
    else if (work->tutorialFlags & BCM_TUTORIAL_FUSION_SPELL)
    {
        bcmStartFusionSpellMessage();
    }
    else
    {
        bcmOpenCommandWheel();
    }
    bpRushRequestHide();
}

// FUN_001FFC60
void bcmEndCommandInput(void)
{
    BcmWork* work;
    BcmActionEntry* action;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (i = 0; i < work->operationTotal; i++)
    {
        action = &work->operationRows[i];
        if (!(~action->flags & 1))
        {
            /* only AI-tactic entries (type 1) need undoing; the same type field is switched over all its
             * values in bcmCreateOperationRowTexts, bcmUpdateOperationListPanel and bcmRefreshOperationRowTexts */
            switch (action->type)
            {
                case BCM_ROW_MEMBER:
                    datSetAiTactic(action->id, action->value);
                    if (action->value == AI_TACTIC_ASSIGN_TARGET)
                    {
                        BtlUnit* target;
                        target = bpMiscFindUnitById(action->icon);
                        btlTargetSelectionSetTargetByUnitId(target, action->selection);
                    }
                    break;
            }
        }
    }
    if (work->flags & BCM_FLAG_ANALYZE_TIMER_AT_OPEN)
    {
        if (~work->flags & BCM_FLAG_ANALYZE_MESSAGE)
        {
            btlActionDisarmTurnTimer(2);
        }
    }
    else if (work->flags & BCM_FLAG_ANALYZE_MESSAGE)
    {
        btlSetPreloadTarget(work->analyzeTargetUnitId);
        btlActionArmTurnTimer(2);
    }
    if (work->flags & BCM_FLAG_ORACLE_TIMER_AT_OPEN)
    {
        if (~work->flags & 0x8000) btlActionDisarmTurnTimer(1);
    }
    else if (work->flags & BCM_FLAG_ORACLE_REQUESTED) btlActionArmTurnTimer(1);
    if (work->flags & BCM_FLAG_HELP_TIMER_AT_OPEN)
    {
        if (~work->flags & 0x10000) btlActionDisarmTurnTimer(0);
    }
    else if (work->flags & BCM_FLAG_HELP_REQUESTED) btlActionArmTurnTimer(0);
    if (work->flags & BCM_FLAG_OWNED_RESOURCE) bcmDestroyOwnedResourceImpl();
    if (work->flags & BCM_FLAG_SUPPORT_LIST) bcmDestroySupportList();
    if (work->flags & BCM_FLAG_TACTICS_LIST) bcmDestroyTacticsList();
    if (work->flags & BCM_FLAG_SKILL_LIST) bcmDestroySkillList();
    if (work->flags & BCM_FLAG_ITEM_LIST) bcmDestroyCommandResources();
    if (work->flags & BCM_FLAG_PERSONA_LIST) bcmDestroyPersonaList();
    if (work->flags & BCM_FLAG_OPERATION_LIST) bcmDestroyOperationList();
    itfMesMngDestroyHandle(work->commandArchive);
    itfMesMngDestroyHandle(work->tacticsArchive);
    itfMesMngDestroyHandle(work->actionArchive);
    bcmPanelClose();
    bpRushClearHideRequest();
}


void bcmCreateTacticsList(void);
void bcmCreateSupportList(void);
void bcmConfirmSupportCommand(void);
u32 bpTutIsActive(void);
u32 bpTutaIsActive(void);
u32 bpeIsActive(void);
u32 bcmPanelIsTransitioning(void);
u32 bcmPanelIsOverlayAnimating(void);
void bcmPanelMoveCursorDown(u32 sel);
void bcmPanelMoveCursorUp(u32 sel);
void bcmPanelResetCursor(void);
void btlSoundCloseRecord(void);
u32 bseIsSelectionPending(void);
u32 bseWasSelectionCancelled(void);
u32 bseGetSelectionResult(void);

// FUN_001FFF40
void bcmUpdate(void)
{
    BcmWork* work;
    Battle* battle;
    BcmActionEntry* action;
    BtlUnit* target;
    u32 flags;
    u32 commands;
    u32 tutorialFlags;
    u32 refresh;
    s32 fade;
    s32 command;
    s32 personaCount;
    s32 selected;
    s32 forward;
    s32 backward;
    s32 line;
    u32 targetIndex;
    /* The action-kind switch only defines the ID for cases 0..2. Retail forwards
     * inherited s3 at 00200dec for any other kind. */
    s32 actionId;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    battle = gBtl;
    flags = work->flags;
    if ((flags & BCM_FLAG_PANEL_FADE_OUT_REQUEST) || (flags & BCM_FLAG_PANEL_FADE_OUT_HOLD)) {
        fade = work->panelFadeFrame;
        if (fade > 0) {
            work->panelFadeFrame = fade - 1;
        }
    } else {
        fade = work->panelFadeFrame;
        if (fade < 0x10) {
            work->panelFadeFrame = fade + 1;
        }
    }
    work->panel.weight = (f32)work->panelFadeFrame / 16.0f;
    refresh = 0;
    if ((work->pendingDestroy & BCM_DESTROY_SKILL_LIST) && (bcmPanelIsTransitioning() == 0)) {
        bcmDestroySkillList();
        work->pendingDestroy &= ~1;
    }
    if ((work->pendingDestroy & BCM_DESTROY_COMMAND_RESOURCES) && (bcmPanelIsTransitioning() == 0)) {
        bcmDestroyCommandResources();
        work->pendingDestroy &= ~2;
    }
    if ((work->pendingDestroy & BCM_DESTROY_OPERATION_LIST) && (bcmPanelIsTransitioning() == 0)) {
        bcmDestroyOperationList();
        work->pendingDestroy &= ~4;
    }
    switch (work->state) {
    case BCM_STATE_TACTICS_TUTORIAL:
        if (bpTutIsActive() == 0) {
            bppMainShowForCommand();
            tutorialFlags = work->tutorialFlags;
            if (tutorialFlags & 4) {
                bcmStartBasicTutorial();
            } else if (tutorialFlags & 1) {
                bcmStartFusionSpellMessage();
            } else {
                bcmOpenCommandWheel();
            }
        }
        break;
    case BCM_STATE_BASIC_TUTORIAL:
        if (bpTutaIsActive() == 0) {
            bppMainShowForCommand();
            if (work->tutorialFlags & BCM_TUTORIAL_FUSION_SPELL) {
                bcmStartFusionSpellMessage();
            } else {
                bcmOpenCommandWheel();
            }
        }
        break;
    case BCM_STATE_FUSION_SPELL_MESSAGE:
        if (bpeIsActive() == 0) {
            bcmOpenCommandWheel();
        }
        break;
    case BCM_STATE_WHEEL:
        if (bcmIsInputLocked() == 0) {
            flags = work->flags;
            if (!(flags & BCM_FLAG_REFRESHED) && (work->pendingDestroy == 0)) {
                K_ASSERT((~flags & BCM_FLAG_SKILL_LIST) != 0, 0x2b5);
                if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L1) {
                    if ((work->availableCommands & BCM_AVAILABLE_OPERATION) && (bpMiscGetSupportKind() != 2)) {
                        bseRequestSelection(1);
                        work->state = BCM_STATE_SUPPORT_LIST;
                        work->supportSubState = 1U;
                        work->flags |= BCM_FLAG_SUPPORT_SHORTCUT;
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
                    } else {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                } else if ((btlTargetCanToggleRush() != 0) && (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_TRIANGLE)) {
                    work->flags |= BCM_FLAG_ALL_OUT_REQUESTED;
                    work->flags |= BCM_FLAG_COMMAND_DECIDED;
                } else {
                    commands = work->availableCommands;
                    if ((commands & 0x40) && (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SQUARE)) {
                        work->flags |= BCM_FLAG_WAIT_REQUESTED;
                        work->flags |= BCM_FLAG_COMMAND_DECIDED;
                    } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                        switch (work->commandMessageIndex) {
                        case BCM_WHEEL_ATTACK:
                            if (~commands & 0x20) {
                                btlEffectShowBlockedMessageAttack();
                            } else {
                                bcmDestroyOwnedResourceThunk();
                                printf("");
                                work->flags |= BCM_FLAG_COMMAND_DECIDED;
                            }
                            break;
                        case BCM_WHEEL_SKILL:
                            if (~commands & 1) {
                                if (work->flags & BCM_FLAG_NO_SKILL_USABLE) {
                                    bpRootShowActionNameBannerFromArchive(battle->mesHandleIdx, BTLMSG_NO_SKILLS);
                                } else {
                                    btlEffectShowBlockedMessageSkill();
                                }
                            } else {
                                bcmDestroyOwnedResourceThunk();
                                bcmCreateSkillList();
                                refresh |= (BCM_REFRESH_WHEEL | BCM_REFRESH_SKILL);
                            }
                            break;
                        case BCM_WHEEL_ITEM:
                            if (~commands & 2) {
                                if (work->flags & BCM_FLAG_NO_ITEM_USABLE) {
                                    bpRootShowActionNameBannerFromArchive(battle->mesHandleIdx, BTLMSG_NO_ITEMS);
                                } else {
                                    btlEffectShowBlockedMessageItem();
                                }
                            } else {
                                bcmDestroyOwnedResourceThunk();
                                bcmCreateItemList();
                                refresh |= (BCM_REFRESH_WHEEL | BCM_REFRESH_ITEM);
                            }
                            break;
                        case BCM_WHEEL_OPERATION:
                            if (~commands & 4) {
                                if (work->flags & BCM_FLAG_NO_OPERATION_ROWS) {
                                    if (datGetFlag(FLG_NAVI_DISABLED) != 0) {
                                        line = 0xD4;
                                    } else {
                                        line = 0xD3;
                                    }
                                    bpRootShowActionNameBannerFromArchive(battle->mesHandleIdx, line);
                                }
                            } else {
                                bcmDestroyOwnedResourceThunk();
                                bcmCreateOperationList();
                                refresh |= (BCM_REFRESH_WHEEL | BCM_REFRESH_OPERATION);
                            }
                            break;
                        case BCM_WHEEL_PERSONA:
                            if (~commands & 8) {
                                if (work->flags & BCM_FLAG_NO_PERSONA_SWITCH) {
                                    bpRootShowActionNameBannerFromArchive(battle->mesHandleIdx, BTLMSG_NO_PERSONAS);
                                } else {
                                    btlEffectShowBlockedMessagePersona();
                                }
                            } else {
                                bcmDestroyOwnedResourceThunk();
                                bcmCreatePersonaList();
                                refresh |= (BCM_REFRESH_WHEEL | BCM_REFRESH_PERSONA);
                            }
                            break;
                        case BCM_WHEEL_ESCAPE:
                            if (~commands & 0x10) {
                                btlEffectShowBlockedMessageEscape();
                            } else {
                                bcmDestroyOwnedResourceThunk();
                                printf("");
                                work->flags |= BCM_FLAG_COMMAND_DECIDED;
                            }
                            break;
                        case BCM_WHEEL_WAIT:
                            if (~commands & 0x40) {
                                btlEffectShowBlockedMessageWait();
                            } else {
                                bcmDestroyOwnedResourceThunk();
                                printf("");
                                work->flags |= BCM_FLAG_COMMAND_DECIDED;
                            }
                            break;
                        }
                        datSetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_COMMAND, work->commandMessageIndex);
                    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CIRCLE) && (work->commandMessageIndex != BCM_WHEEL_ATTACK)) {
                        work->commandMessageIndex = BCM_WHEEL_ATTACK;
                        bcmPanelResetCursor();
                        refresh |= BCM_REFRESH_WHEEL;
                    } else {
                        forward = 0;
                        backward = 0;
                        if (datGetFlag(FLG_OPT_BATTLE_WHEEL_RIGHT_FORWARD) == 0) {
                            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT)) {
                                forward = 1;
                            }
                            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT)) {
                                backward = 1;
                            }
                        } else {
                            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT)) {
                                forward = 1;
                            }
                            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT)) {
                                backward = 1;
                            }
                        }
                        if (forward != 0) {
                            command = work->commandMessageIndex;
                            if (command < BCM_WHEEL_WAIT) {
                                work->commandMessageIndex = command + 1;
                            } else {
                                work->commandMessageIndex = BCM_WHEEL_ATTACK;
                            }
                            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                            bcmPanelMoveCursorDown(work->commandMessageIndex);
                            refresh |= BCM_REFRESH_WHEEL;
                        } else if (backward != 0) {
                            command = work->commandMessageIndex;
                            if (command > BCM_WHEEL_ATTACK) {
                                work->commandMessageIndex = command - 1;
                            } else {
                                work->commandMessageIndex = BCM_WHEEL_WAIT;
                            }
                            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                            bcmPanelMoveCursorUp(work->commandMessageIndex);
                            refresh |= BCM_REFRESH_WHEEL;
                        }
                    }
                }
            }
        }
        break;
    case BCM_STATE_SKILL_LIST:
        if ((bcmIsInputLocked() == 0) && !(work->flags & BCM_FLAG_REFRESHED)) {
            if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
                bcmFinishPanelTransition();
                refresh |= BCM_REFRESH_WHEEL;
            } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                if (!(work->rows[work->rowList.selected].flags & BCM_SKILL_ROW_UNUSABLE)) {
                    bcmConfirmSkill();
                }
            } else {
                work->rowList.flags &= ~1u;
                bpListUpdate(&work->rowList);
                if (work->rowList.flags & BPLIST_FLAG_SELECTION_CHANGED) {
                    refresh |= BCM_REFRESH_SKILL;
                }
            }
        }
        break;
    case BCM_STATE_ITEM_LIST:
        if ((bcmIsInputLocked() == 0) && !(work->flags & BCM_FLAG_REFRESHED)) {
            if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
                bcmFinishPanelTransition();
                refresh |= BCM_REFRESH_WHEEL;
            } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                bcmConfirmItem();
            } else {
                work->itemList.flags &= ~1u;
                bpListUpdate(&work->itemList);
                if (work->itemList.flags & BPLIST_FLAG_SELECTION_CHANGED) {
                    refresh |= BCM_REFRESH_ITEM;
                }
            }
        }
        break;
    case BCM_STATE_PERSONA_LIST:
        switch (work->personaSubState) {
        case 0:
            if (!(work->flags & BCM_FLAG_REFRESHED)) {
                if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
                    bcmDestroyPersonaList();
                    bcmFinishPanelTransition();
                    refresh |= BCM_REFRESH_WHEEL;
                } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SQUARE) {
                    bpPersonaLoad(work->personaRows[work->personaList.selected].id);
                    bcmSetPanelFadeOutRequest();
                    bppMainHideForCommand();
                    work->personaSubState = 1;
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                    DatPersonaWork* current = datPersonaGetByPcId(PC_HERO);
                    if (work->personaRows[work->personaList.selected].id != current->id) {
                        bcmClearPanelFadeOutRequest();
                        bppMainShowForCommand();
                        work->flags |= BCM_FLAG_COMMAND_DECIDED;
                    } else {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                } else {
                    work->personaList.flags &= ~1u;
                    bpListUpdate(&work->personaList);
                    if (work->personaList.flags & BPLIST_FLAG_SELECTION_CHANGED) {
                        refresh |= BCM_REFRESH_PERSONA;
                    }
                }
            }
            break;
        case 1:
            if ((bcmIsInputLocked() == 0) && (bpPersonaIsLoading() == 0)) {
                if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
                    bpPersonaDestroy();
                    bcmClearPanelFadeOutRequest();
                    bppMainShowForCommand();
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                    personaCount = work->personaCount;
                    if (personaCount <= 4 || work->personaList.selected <= 1) {
                        work->personaList.scroll = 0;
                    } else if (work->personaList.selected == (personaCount - 1)) {
                        work->personaList.scroll = work->personaList.selected - 3;
                    } else {
                        work->personaList.scroll = work->personaList.selected - 2;
                    }
                    refresh |= BCM_REFRESH_PERSONA;
                    work->personaSubState = 0;
                } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                    DatPersonaWork* current = datPersonaGetByPcId(PC_HERO);
                    if (work->personaRows[work->personaList.selected].id != current->id) {
                        bpPersonaDestroy();
                        bcmClearPanelFadeOutRequest();
                        bppMainShowForCommand();
                        work->flags |= BCM_FLAG_COMMAND_DECIDED;
                    } else {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                } else {
                    personaCount = work->personaCount;
                    if ((personaCount > 1) && (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1)) {
                        selected = work->personaList.selected;
                        if (selected < (personaCount - 1)) {
                            work->personaList.selected = selected + 1;
                        } else {
                            work->personaList.selected = 0;
                        }
                        bpPersonaSetPersona(work->personaRows[work->personaList.selected].id);
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    } else if ((personaCount > 1) && (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1)) {
                        selected = work->personaList.selected;
                        if (selected > 0) {
                            work->personaList.selected = selected - 1;
                        } else {
                            work->personaList.selected = personaCount - 1;
                        }
                        bpPersonaSetPersona(work->personaRows[work->personaList.selected].id);
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    }
                }
            }
            break;
        }
        break;
    case BCM_STATE_OPERATION_LIST:
        if ((bcmIsInputLocked() == 0) && !(work->flags & BCM_FLAG_REFRESHED) && (work->pendingDestroy == 0)) {
            if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                selected = work->operationList.selected;
                action = &work->operationRows[selected];
                if (!(action->flags & BCM_ACTION_ROW_ORGIA_LOCKED)) {
                    switch (action->type) {
                    case BCM_ROW_ALL_MEMBERS:
                    case BCM_ROW_MEMBER:
                        bcmCreateTacticsList();
                        refresh |= BCM_REFRESH_TACTICS;
                        break;
                    case BCM_ROW_SUPPORT:
                        bcmCreateSupportList();
                        refresh |= BCM_REFRESH_SUPPORT;
                        break;
                    }
                    switch (action->type) {
                    case BCM_ROW_ALL_MEMBERS:
                        actionId = 0xC;
                        break;
                    case BCM_ROW_MEMBER:
                        actionId = action->id;
                        break;
                    case BCM_ROW_SUPPORT:
                        actionId = 0xB;
                        break;
                    }
                    datSetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_OPERATION, actionId);
                }
            } else {
                if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
                    bcmCommitTactics();
                    bcmFinishPanelTransition();
                    refresh |= BCM_REFRESH_WHEEL;
                }
                work->operationList.flags &= ~1u;
                bpListUpdate(&work->operationList);
                if (work->operationList.flags & BPLIST_FLAG_SELECTION_CHANGED) {
                    refresh |= BCM_REFRESH_OPERATION;
                }
            }
        }
        break;
    case BCM_STATE_TACTICS_LIST:
        switch (work->tacticsSubState) {
        case 0:
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CIRCLE) {
                bcmReturnToOperationList();
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CROSS) {
                bcmConfirmTactic();
                refresh |= BCM_REFRESH_OPERATION;
            } else {
                work->tacticsList.flags &= ~1u;
                bpListUpdate(&work->tacticsList);
                if (work->tacticsList.flags & BPLIST_FLAG_SELECTION_CHANGED) {
                    refresh |= BCM_REFRESH_TACTICS;
                }
            }
            break;
        case 2:
            if (bcmPanelIsOverlayAnimating() == 0) {
                bcmDestroyTacticsList();
                work->state = BCM_STATE_OPERATION_LIST;
            }
            break;
        case 1:
            if (bseIsSelectionPending() == 0) {
                bcmClearPanelFadeOutRequest();
                if (bseWasSelectionCancelled() != 0) {
                    work->tacticsSubState = 0;
                } else {
                    work->selectionResult = bseGetSelectionResult();
                    bcmConfirmTacticTarget();
                    refresh |= BCM_REFRESH_OPERATION;
                    bcmReturnToOperationList();
                }
            }
            break;
        }
        break;
    case BCM_STATE_SUPPORT_LIST:
        switch (work->supportSubState) {
        case 0:
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CIRCLE) {
                bcmCloseSupportList();
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CROSS) {
                bcmConfirmSupportCommand();
            } else {
                work->supportList.flags &= ~1u;
                bpListUpdate(&work->supportList);
                if (work->supportList.flags & BPLIST_FLAG_SELECTION_CHANGED) {
                    refresh |= BCM_REFRESH_SUPPORT;
                }
            }
            break;
        case BCM_SUPPORT_STATE_WAIT_OVERLAY_CLOSE:
            if (bcmPanelIsOverlayAnimating() == 0) {
                bcmDestroySupportList();
                work->state = BCM_STATE_OPERATION_LIST;
            }
            break;
        case 1:
            if (bseIsSelectionPending() == 0) {
                if (bseWasSelectionCancelled() != 0) {
                    if (!(work->flags & BCM_FLAG_SUPPORT_SHORTCUT)) {
                        work->supportSubState = 0U;
                    } else {
                        work->state = BCM_STATE_WHEEL;
                        work->flags &= ~BCM_FLAG_SUPPORT_SHORTCUT;
                    }
                } else {
                    targetIndex = bseGetSelectionResult();
                    work->analyzeTargetUnitId = targetIndex;
                    target = bpMiscFindUnitById(targetIndex);
                    if (datIsCharIdBitSet(target->datUnit->id) != 0) {
                        printf("enemy   : %d\n", target->datUnit->id);
                        printf("analyze : ON\n");
                        basRequestAnalyze(work->analyzeTargetUnitId);
                        work->flags &= ~BCM_FLAG_ANALYZE_MESSAGE;
                        work->supportSubState = 2U;
                    } else {
                        printf("enemy   : %d\n", target->datUnit->id);
                        printf("analyze : OFF\n");
                        work->flags |= BCM_FLAG_ANALYZE_MESSAGE;
                        work->flags &= ~0x20000u;
                        btlSoundCloseRecord();
                        switch (btlGetEncountId()) {
                        case BTLENCOUNT_EMPRESS_EMPEROR:
                            btlSoundArmRecordRequest(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_ANALYZE_EMPRESS_EMPEROR);
                            break;
                        default:
                            btlSoundArmRecordRequest(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_ANALYZE_START);
                            break;
                        }
                        flags = work->flags;
                        if (!(flags & BCM_FLAG_SUPPORT_SHORTCUT)) {
                            bcmCloseSupportList();
                        } else {
                            work->state = BCM_STATE_WHEEL;
                            work->flags &= ~BCM_FLAG_SUPPORT_SHORTCUT;
                        }
                    }
                }
            }
            break;
        case BCM_SUPPORT_STATE_WAIT_ANALYZE:
            if (basIsAnalyzePending() == 0) {
                flags = work->flags;
                if (!(flags & BCM_FLAG_SUPPORT_SHORTCUT)) {
                    bcmCloseSupportList();
                } else {
                    work->state = BCM_STATE_WHEEL;
                    work->flags &= ~BCM_FLAG_SUPPORT_SHORTCUT;
                }
            }
            break;
        case BCM_SUPPORT_STATE_ANALYZE_CANCEL_CHOICE:
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(0);
                switch (nmMesWindowGetCurrentChoice()) {
                case 0:
                    work->flags &= ~BCM_FLAG_ANALYZE_MESSAGE;
                    switch (bpMiscGetSupportKind()) {
                    case 0:
                        nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_ANALYZE_CANCEL_DONE_KIND0);
                        break;
                    case 1:
                        switch (btlGetEncountId()) {
                        case BTLENCOUNT_EMPRESS_EMPEROR:
                            nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_ANALYZE_CANCEL_DONE_EMPRESS_EMPEROR);
                            break;
                        default:
                            nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_ANALYZE_CANCEL_DONE_KIND1);
                            break;
                        }
                        break;
                    default:
                        K_ASSERT(0, 0x5f1);
                        break;
                    }
                    work->supportSubState = 4U;
                    break;
                case 1:
                    fclDestroyMessage();
                    bcmCloseSupportList();
                    break;
                }
            }
            break;
        case BCM_SUPPORT_STATE_ANALYZE_CANCEL_DONE:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(1);
                fclDestroyMessage();
                bcmCloseSupportList();
            }
            break;
        case BCM_SUPPORT_STATE_HELP_CANCEL_CHOICE:
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(0);
                switch (nmMesWindowGetCurrentChoice()) {
                case 0:
                    work->flags &= ~0x10000u;
                    switch (bpMiscGetSupportKind()) {
                    case 0:
                        nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_HELP_CANCEL_DONE);
                        break;
                    case 1:
                        nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_CALL_CANCEL_DONE);
                        break;
                    default:
                        K_ASSERT(0, 0x62a);
                        break;
                    }
                    work->supportSubState = 6U;
                    break;
                case 1:
                    fclDestroyMessage();
                    bcmCloseSupportList();
                    break;
                }
            }
            break;
        case BCM_SUPPORT_STATE_HELP_CANCEL_DONE:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(1);
                fclDestroyMessage();
                bcmCloseSupportList();
            }
            break;
        case BCM_SUPPORT_STATE_ORACLE_CANCEL_CHOICE:
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(0);
                switch (nmMesWindowGetCurrentChoice()) {
                case 0:
                    work->flags &= ~0x8000u;
                    switch (bpMiscGetSupportKind()) {
                    case 1:
                        nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_ORACLE_CANCEL_DONE);
                        break;
                    default:
                    case 0:
                        K_ASSERT(0, 0x660);
                        break;
                    }
                    work->supportSubState = 8U;
                    break;
                case 1:
                    fclDestroyMessage();
                    bcmCloseSupportList();
                    break;
                }
            }
            break;
        case BCM_SUPPORT_STATE_ORACLE_CANCEL_DONE:
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState() == 0) {
                nmMesWindowCloseCurrent(1);
                fclDestroyMessage();
                bcmCloseSupportList();
            }
            break;
        }
        break;
    }

    if (refresh & BCM_REFRESH_WHEEL) {
        bcmRefreshCommandWheel();
    }
    if (refresh & BCM_REFRESH_SKILL) {
        bcmUpdateSkillListPanel();
    }
    if (refresh & BCM_REFRESH_ITEM) {
        bcmUpdateItemListPanel();
    }
    if (refresh & BCM_REFRESH_PERSONA) {
        bcmUpdatePersonaListPanel();
    }
    if (refresh & BCM_REFRESH_OPERATION) {
        bcmUpdateOperationListPanel();
    }
    if (refresh & BCM_REFRESH_TACTICS) {
        bcmUpdateTacticsListPanel();
    }
    if (refresh & BCM_REFRESH_SUPPORT) {
        bcmUpdateSupportListPanel();
    }
    flags = work->flags;
    if (flags & BCM_FLAG_REFRESHED) {
        work->flags = (s32) (flags & ~BCM_FLAG_REFRESHED);
    }
}
#pragma opt_loop_invariants reset

/* Draws the command panel (bcmPanelDraw and the text pass) unless the menu is in one of the three hidden states. */
// FUN_002016B0
void bcmDraw(void)
{
    u32 state;

    K_ASSERT(gBcmWork != NULL, 0x164);
    state = gBcmWork->state;
    if (state == BCM_STATE_BASIC_TUTORIAL)
    {
        return;
    }
    if (state == BCM_STATE_TACTICS_TUTORIAL)
    {
        return;
    }
    if (state == BCM_STATE_FUSION_SPELL_MESSAGE)
    {
        return;
    }
    bcmPanelDraw();
    bcmPanelDrawTexts();
}

// FUN_00201730
void bcmInit(void* work)
{
    BcmWork* p;

    p = (BcmWork*)work;
    p->flags = 0;
    p->panelFlags = 0;
    p->tutorialFlags = 0;
    p->supportKind = bpMiscGetSupportKind();
    bcmPanelInit(&p->panel);
    gBcmWork = p;
}




/* Tear the command menu down: release the owned description text (flag 0x800000) and every list that is still open
 * (flags 0x2000 support, 0x1000 tactics, 2 skill, 4 item, 8 persona, 0x10 operation), destroy the panel and clear
 * gBcmWork.
 * Each list's own destroy function asserts its flag, so the flag tests decide which ones run. */
// FUN_00201780
void bcmDestroy(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    if (work->flags & BCM_FLAG_OWNED_RESOURCE)
    {
        bcmDestroyOwnedResourceImpl();
    }
    if (work->flags & BCM_FLAG_SUPPORT_LIST)
    {
        bcmDestroySupportList();
    }
    if (work->flags & BCM_FLAG_TACTICS_LIST)
    {
        bcmDestroyTacticsList();
    }
    if (work->flags & BCM_FLAG_SKILL_LIST)
    {
        bcmDestroySkillList();
    }
    if (work->flags & BCM_FLAG_ITEM_LIST)
    {
        bcmDestroyCommandResources();
    }
    if (work->flags & BCM_FLAG_PERSONA_LIST)
    {
        bcmDestroyPersonaList();
    }
    if (work->flags & BCM_FLAG_OPERATION_LIST)
    {
        bcmDestroyOperationList();
    }
    bcmPanelDestroy();
    gBcmWork = NULL;
}

#pragma opt_loop_invariants on
/* Refresh the command wheel: per-entry availability flags from BcmWork.availableCommands and the help text of the
 * selected command.
 * Loops the 7 wheel entries and sets panel.itemFlags[i] bit0 from BcmWork.availableCommands (the per-command
 * available mask), then rebuilds the highlighted command's help text with itfMesMngBuildRecordTextSimple(commandArchive,
 * commandMessageIndex) and stores it with ... */
// FUN_00201880
void bcmRefreshCommandWheel(void)
{
    s32 i;
    FrFontLineLayout* request;
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (i = 0; i < 7; i++)
    {
        u32 loopRequest;
        u32* flags;
        s32 selector;
        loopRequest = 0;
        flags = &work->panel.itemFlags[i];
        *flags &= ~1u;
        selector = i;
        switch (selector)
        {
        case BCM_WHEEL_ATTACK:
            if (work->availableCommands & BCM_AVAILABLE_ATTACK) loopRequest = 1;
            break;
        case BCM_WHEEL_SKILL:
            if (work->availableCommands & BCM_AVAILABLE_SKILL) loopRequest = 1;
            break;
        case BCM_WHEEL_ITEM:
            if (work->availableCommands & BCM_AVAILABLE_ITEM) loopRequest = 1;
            break;
        case BCM_WHEEL_OPERATION:
            if (work->availableCommands & BCM_AVAILABLE_OPERATION) loopRequest = 1;
            break;
        case BCM_WHEEL_PERSONA:
            if (work->availableCommands & BCM_AVAILABLE_PERSONA) loopRequest = 1;
            break;
        case BCM_WHEEL_ESCAPE:
            if (work->availableCommands & BCM_AVAILABLE_ESCAPE) loopRequest = 1;
            break;
        case BCM_WHEEL_WAIT:
            if (work->availableCommands & BCM_AVAILABLE_WAIT) loopRequest = 1;
            break;
        }
        if (loopRequest)
        {
            *flags |= 1;
        }
    }
    if (work->flags & BCM_FLAG_OWNED_RESOURCE)
    {
        bcmDestroyOwnedResource();
    }
    request = itfMesMngBuildRecordTextSimple(100, 100, 0.0f, -0x4e, 2, 6,
                                    work->commandArchive,
                                    work->commandMessageIndex);
    bcmStoreOwnedResource(request);
    work->panel.skillIconVisible = 0;
}

#pragma opt_loop_invariants off

// FUN_00201A50
void bcmOpenCommandWheel(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    bcmRefreshCommandWheel();
    work->flags |= BCM_FLAG_REFRESHED;
    bcmPanelOpen(work->commandMessageIndex);
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0xf, 2, HSND_BSE_COMMAND_WHEEL_OPEN);
    work->state = BCM_STATE_WHEEL;
}


// FUN_00201ad0
void bcmDestroyOwnedResourceThunk(void)
{
    bcmDestroyOwnedResource();
}


// FUN_00201AF0
u32 bcmIsInputLocked(void)
{
    u32 flags;

    K_ASSERT(gBcmWork != NULL, 0x164);
    flags = gBcmWork->flags;
    return ((flags & BCM_FLAG_INPUT_LOCKED) != 0 || (flags & BCM_FLAG_SUSPENDED) != 0);
}


// FUN_00201B50
void bcmLockCommandInput(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->flags |= BCM_FLAG_INPUT_LOCKED;
    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    bcmRefreshCommandWheel();
    if (work->flags & BCM_FLAG_SKILL_LIST) bcmUpdateSkillListPanel();
    if (work->flags & BCM_FLAG_ITEM_LIST) bcmUpdateItemListPanel();
    if (work->flags & BCM_FLAG_PERSONA_LIST) bcmUpdatePersonaListPanel();
    if (work->flags & BCM_FLAG_OPERATION_LIST) bcmUpdateOperationListPanel();
}


/* Lock the command menu for an overlay state (flag 0x20000000) and redraw the open lists.
 * Flags |= 0x20000000 (also read by bcmIsInputLocked) then the same refresh as bcmLockCommandInput. */
// FUN_00201C30
void bcmSuspendCommandInput(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->flags |= BCM_FLAG_SUSPENDED;
    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    bcmRefreshCommandWheel();
    if (work->flags & BCM_FLAG_SKILL_LIST) bcmUpdateSkillListPanel();
    if (work->flags & BCM_FLAG_ITEM_LIST) bcmUpdateItemListPanel();
    if (work->flags & BCM_FLAG_PERSONA_LIST) bcmUpdatePersonaListPanel();
    if (work->flags & BCM_FLAG_OPERATION_LIST) bcmUpdateOperationListPanel();
}



































































































































// FUN_00201D10
void bcmUnlockCommandInput(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->flags &= ~BCM_FLAG_INPUT_LOCKED;
    work->flags |= BCM_FLAG_REFRESHED;
    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    bcmRefreshCommandWheel();
    if (work->flags & BCM_FLAG_SKILL_LIST) bcmUpdateSkillListPanel();
    if (work->flags & BCM_FLAG_ITEM_LIST) bcmUpdateItemListPanel();
    if (work->flags & BCM_FLAG_PERSONA_LIST) bcmUpdatePersonaListPanel();
    if (work->flags & BCM_FLAG_OPERATION_LIST) bcmUpdateOperationListPanel();
}

/* Removing this loses bcmRefreshCommandWheel (MATCH nd0 -> MISMATCH nd307) - measured W161. */
// FUN_00201E00
void bcmResumeCommandInput(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->flags &= ~BCM_FLAG_SUSPENDED;
    work->flags |= BCM_FLAG_REFRESHED;
    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    bcmRefreshCommandWheel();
    if (work->flags & BCM_FLAG_SKILL_LIST) bcmUpdateSkillListPanel();
    if (work->flags & BCM_FLAG_ITEM_LIST) bcmUpdateItemListPanel();
    if (work->flags & BCM_FLAG_PERSONA_LIST) bcmUpdatePersonaListPanel();
    if (work->flags & BCM_FLAG_OPERATION_LIST) bcmUpdateOperationListPanel();
}
/* Decide whether the Skill command is selectable this turn (any usable skill).
 * Counts the hero persona's skills (datPersonaCountValidSkills/datPersonaGetSkills) and looks for one bcmIsSkillUsableInBattle
 * accepts (skill record flags2 & 2) or for a special datCalcGetAvailableFusionSpell entry; none -> flags |= 0x80,
 * else if panelFlags & 2 (Skill disabled) is clear ... */
// FUN_00201EF0
void bcmCheckSkillCommandUsable(void)
{
    DatPersonaWork* persona;
    u16* skills;
    const DatCalcRecipeRow* special;
    s32 count;
    s32 i;
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    persona = datPersonaGetByPcId(PC_HERO);
    count = datPersonaCountValidSkills(persona);
    special = datCalcGetAvailableFusionSpell();
    skills = datPersonaGetSkills(persona);
    for (i = 0; i < count; i++)
    {
        if (bcmIsSkillUsableInBattle(skills[i]))
        {
            break;
        }
    }
    if (special == NULL && i == count)
    {
        work->flags |= BCM_FLAG_NO_SKILL_USABLE;
    }
    else if ((work->panelFlags & BCM_DISABLE_SKILL) == 0)
    {
        work->availableCommands |= BCM_AVAILABLE_SKILL;
    }
}

/* measured: hoist the shared menu and skill-row bases (opt_loop_invariants on, nd 216 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Opens the Skill list: collects the hero's usable skills (and a fusion spell when available) into rows, restores the
 * last chosen skill (aux data 0x31) and starts the panel tab transition. */
// FUN_00202010
void bcmCreateSkillList(void)
{
    BcmWork* p;
    DatPersonaWork* persona;
    u16* skills;
    s32 count;
    s32 i;
    s32 out;
    u32 selectedSkill;
    s32 visible;
    const DatCalcRecipeRow* special;
    BcmPanelRecordA* row;
    BcmPanelRecordA* rowBase;
    BtlUnit* misc;
    BtlUnit* misc2;

    K_ASSERT(gBcmWork != NULL, 0x164);
    p = gBcmWork;
    rowBase = p->panel.records.a;
    misc = bpMiscFindPartyUnitByCharId(1);
    K_ASSERT((~p->flags & BCM_FLAG_SKILL_LIST) != 0, 0x7c0);
    persona = datPersonaGetByPcId(PC_HERO);
    count = datPersonaCountValidSkills(persona);
    skills = datPersonaGetSkills(persona);
    out = 0;
    special = datCalcGetAvailableFusionSpell();
    if (special != NULL)
    {
        p->rows[0].flags = 0;
        p->rows[0].id = special->result;
        p->rows[0].flags |= BCM_SKILL_ROW_FUSION_SPELL;
        if (datCalcGetSkillUsability(misc->datUnit, p->rows[0].id))
        {
            p->rows[0].flags |= BCM_SKILL_ROW_UNUSABLE;
        }
        out++;
    }
    for (i = 0; i < count; i++)
    {
        if (!bcmIsSkillUsableInBattle(skills[i]))
        {
            continue;
        }
        p->rows[out].id = skills[i];
        p->rows[out].flags = 0;
        if (datCalcGetSkillUsability(misc->datUnit,
                          p->rows[out].id))
        {
            p->rows[out].flags |= BCM_SKILL_ROW_UNUSABLE;
        }
        out++;
    }
    K_ASSERT(out != 0, 0x7e3);
    K_ASSERT(out <= 9, 0x7e4);
    p->rowTotal = out;
    p->rowShown = out;
    if (out > 4)
    {
        p->rowShown = 4;
    }
    misc2 = bpMiscFindPartyUnitByCharId(1);
    p->rowList.flags = 0;
    p->rowList.shown = p->rowShown;
    p->rowList.total = p->rowTotal;
    bcmInitCommandPanelEntries(&p->rowList);
    if (datGetFlag(FLG_OPT_BATTLE_COMMAND_MEMORY))
    {
        selectedSkill = datGetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_SKILL);
        if (selectedSkill == 0)
        {
            p->rowList.selected = 0;
            p->rowList.scroll = 0;
        }
        else
        {
            u32 selectedId;
            s32 selectedIndex;
            s32 skillCount;
            selectedId = (u16)selectedSkill;
            selectedIndex = 0;
            skillCount = p->rowTotal;
            for (; selectedIndex < skillCount; selectedIndex++)
            {
                if (p->rows[selectedIndex].id == selectedId)
                {
                    break;
                }
            }
            if (selectedIndex == skillCount)
            {
                p->rowList.selected = 0;
                p->rowList.scroll = 0;
            }
            else if (selectedIndex == skillCount - 1)
            {
                p->rowList.scroll =
                    selectedIndex - (p->rowShown - 1);
                p->rowList.selected = selectedIndex;
            }
            else if (p->rowShown - 2 < selectedIndex)
            {
                p->rowList.scroll =
                    selectedIndex - (p->rowShown - 2);
                p->rowList.selected = selectedIndex;
            }
            else
            {
                p->rowList.scroll = 0;
                p->rowList.selected = selectedIndex;
            }
        }
    }
    else
    {
        p->rowList.selected = 0;
        p->rowList.scroll = 0;
    }
    bcmCreateSkillRowTexts();
    visible = p->rowTotal;
    if (visible > 4)
    {
        visible = 4;
    }
    for (i = 0; i < visible; i++)
    {
        u16* skill;
        row = rowBase + i;
        row->flags = 0;
        if (p->rows[i].flags & BCM_SKILL_ROW_UNUSABLE)
        {
            row->flags |= BCM_SKILL_ROW_UNUSABLE;
        }
        if (p->rows[i].flags & BCM_SKILL_ROW_FUSION_SPELL)
        {
            row->flags |= BCM_SKILL_ROW_FUSION_SPELL;
        }
        row->label = p->rowHandles[i];
        skill = &p->rows[i].id;
        switch (gBtlSkillTable[*skill].costType)
        {
        case BTL_SKILL_COST_HP:
            row->state = 0;
            break;
        case BTL_SKILL_COST_SP:
            row->state = 1;
            break;
        }
        row->costValue =
            datCalcGetSkillCost(misc2->datUnit, *skill);
    }
    p->panel.extraRowCount = 0;
    p->panel.recordCount = visible;
    p->panel.listSelected = p->rowList.selected;
    p->panel.listScroll = p->rowList.scroll;
    p->panel.listTotal = p->rowTotal;
    p->panel.skillIconIndex = 0;
    p->panel.skillIconVisible = 1;
    bcmPanelOpenSkillList();
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
    p->state = BCM_STATE_SKILL_LIST;
}
#pragma pop
#pragma opt_loop_invariants off

/* The legacy skill-name lookup returns the address as a word. */
static inline const char* bcmSkillText(u16 id)
{
    const char* text = (const char*)datCalcGetSkillName(id);
    return text;
}

/* Address of the list row at an index. Returning the element address as a value makes b210 add the
 * base to the scaled index before the member displacement, as retail does where rows are read in a
 * list loop (docs/matching-levers.md E.5, helper boundary). */
static inline BcmRow* bcmListRow(BcmWork* work, s32 index)
{
    return &work->rows[index];
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_002024B0
void bcmCreateSkillRowTexts(void)
{
    BcmWork* p;
    s32 i;
    FrFontLineLayout* handle;
    FrFontLineLayout** slot;

    K_ASSERT(gBcmWork != NULL, 0x164);
    p = gBcmWork;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (i = 0; i < p->rowShown; i++)
    {
        handle = frFontCreateTextList(
            bcmSkillText(bcmListRow(p, i)->id),
            2, (s8)(i == 0 ? 6 : 0), 0, NULL);
        frFontSetListDepth(handle, 0.0f);
        frFontSetListColor(handle, 0xffffffffu);
        slot = &p->rowHandles[i];
        *slot = handle;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    p->flags |= BCM_FLAG_SKILL_LIST;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_002025E0
void bcmUpdateSkillListPanel(void)
{
    BcmWork* work;
    BcmPanelRecordA* rowBase;
    BtlUnit* unit;
    BcmPanelRecordA* row;
    s32 i;
    FrFontLineLayout** handle;
    BtlSkillData* record;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    rowBase = work->panel.records.a;
    K_ASSERT((work->flags & BCM_FLAG_SKILL_LIST) != 0, 0x87c);
    unit = (BtlUnit*)bpMiscFindPartyUnitByCharId(1);
    bcmRefreshSkillRowTexts();
    for (i = 0; i < work->rowShown; i++)
    {
        row = rowBase + i;
        row->flags = 0;
        handle = &work->rowHandles[i];
        row->label = *handle;
        if (bcmListRow(work, i + work->rowList.scroll)->flags & BCM_SKILL_ROW_UNUSABLE)
        {
            row->flags |= BCM_SKILL_ROW_UNUSABLE;
        }
        if (bcmListRow(work, i + work->rowList.scroll)->flags & BCM_SKILL_ROW_FUSION_SPELL)
        {
            row->flags |= BCM_SKILL_ROW_FUSION_SPELL;
        }
        record = &gBtlSkillTable[(u16)bcmListRow(work, i + work->rowList.scroll)->id];
        switch (record->costType)
        {
        case BTL_SKILL_COST_HP:
            row->state = 0;
            break;
        case BTL_SKILL_COST_SP:
            row->state = 1;
            break;
        }
        row->costValue = datCalcGetSkillCost(
            unit->datUnit,
            bcmListRow(work, i + work->rowList.scroll)->id);
    }
    work->panel.extraRowCount = 0;
    work->panel.recordCount = work->rowShown;
    work->panel.listSelected = work->rowList.selected;
    work->panel.listScroll = work->rowList.scroll;
    work->panel.listTotal = work->rowTotal;
    work->panel.skillIconVisible = 0;
    if (bcmIsItemUsable(work->rows[work->rowList.selected].id))
    {
        work->panel.skillIconVisible = 1;
        work->panel.skillIconIndex = bcmGetSkillIconIndex(work->rows[work->rowList.selected].id);
    }
    bcmPanelRefreshSkillRows();
}

/* Latches the chosen skill: sets flag 0x20, builds the confirmed-skill panel text and stores its id in aux data 0x31. */
// FUN_00202830
void bcmConfirmSkill(void)
{
    BcmWork* work;
    BcmPanelRecordA* output;
    FrFontLineLayout* handle;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->flags |= BCM_FLAG_COMMAND_DECIDED;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    handle = frFontCreateTextList(
        bcmSkillText(work->rows[work->rowList.selected].id),
        2, 6, 0, NULL);
    work->rowHandles[4] = handle;
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    output = &work->panel.single.a;
    output->flags = 0;
    output->label = work->rowHandles[4];
    if (work->rows[work->rowList.selected].flags & BCM_SKILL_ROW_UNUSABLE)
        output->flags |= BCM_SKILL_ROW_UNUSABLE;
    if (work->rows[work->rowList.selected].flags & BCM_SKILL_ROW_FUSION_SPELL)
        output->flags |= BCM_SKILL_ROW_FUSION_SPELL;
    switch (gBtlSkillTable[(u16)work->rows[work->rowList.selected].id].costType)
    {
    case 1:
        output->state = 0;
        break;
    case 2:
        output->state = 1;
        break;
    }
    output->costValue = datCalcGetSkillCost(
        bpMiscFindPartyUnitByCharId(1)->datUnit,
        work->rows[work->rowList.selected].id);
    bcmPanelShowConfirmedSkill();
    printf("");
    datSetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_SKILL, work->rows[work->rowList.selected].id);
}


// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00202A10
void bcmRefreshSkillRowTexts(void)
{
    s32 destroyIndex;
    s32 rowIndex;
    BcmWork* work;
    FrFontLineLayout* handle;
    FrFontLineLayout* description;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (destroyIndex = 0; destroyIndex < work->rowShown;
         destroyIndex++)
    {
        FrFontLineLayout** slot = &work->rowHandles[destroyIndex];

        frFontListReleaseWhenFaded(*slot);
    }
    if (work->flags & BCM_FLAG_OWNED_RESOURCE)
    {
        bcmDestroyOwnedResource();
    }
    description = itfMesMngBuildRecordTextSimple(
        100, 100, 0.0f, -1, 2, 6, (s32)nmMesWindowGetHandle(7),
        work->rows[work->rowList.selected].id);
    bcmStoreOwnedResource(description);
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (rowIndex = 0; rowIndex < work->rowShown; rowIndex++)
    {
        BcmRow* entry;
        FrFontLineLayout** slot;
        entry = &work->rows[rowIndex + work->rowList.scroll];
        handle = frFontCreateTextList(
            bcmSkillText(entry->id), 2,
            (s8)(rowIndex == work->rowList.selected -
                                work->rowList.scroll ? 6 : 0),
            0, NULL);
        slot = &work->rowHandles[rowIndex];
        *slot = handle;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
}



// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00202BC0
void bcmDestroySkillList(void)
{
    s32 i;
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((work->flags & BCM_FLAG_SKILL_LIST) != 0, 0x910);
    for (i = 0; i < work->rowShown; i++)
    {
        FrFontLineLayout** handle = &work->rowHandles[i];

        frFontListReleaseWhenFaded(*handle);
    }
    if (work->flags & BCM_FLAG_COMMAND_DECIDED)
    {
        frFontListReleaseWhenFaded(work->rowHandles[4]);
    }
    work->flags &= ~BCM_FLAG_SKILL_LIST;
}


/* Decide whether the Item command is selectable this turn.
 * Scans item ids 4000..4222 (0xfa0+i): bcmIsItemBattleListEligible (item record state 0/1) and datGetItemCount(PC_HERO, id) (owned
 * count) for one usable; none -> flags |= 0x100 else if panelFlags & 4 (Item disabled) is clear availableCommands |=
 * 2: the Item twin of ... */
// FUN_00202C90
void bcmCheckItemCommandUsable(void)
{
    BcmWork* p;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    p = gBcmWork;
    for (i = 0; i < 0xdf; i++)
    {
        if (bcmIsItemBattleListEligible((u16)(0xfa0 + i)) &&
            datGetItemCount(PC_HERO, (s16)(0xfa0 + i)))
        {
            break;
        }
    }
    if (i == 0xdf)
    {
        p->flags |= BCM_FLAG_NO_ITEM_USABLE;
    }
    else if ((p->panelFlags & BCM_DISABLE_ITEM) == 0)
    {
        p->availableCommands |= BCM_AVAILABLE_ITEM;
    }
}

// W419 negative probe: bcmCreateItemList s32 loop index nd407/672B, window704B, rate60.57%; reverted.
/* measured: bcmCreateItemList nd 33 -> 0 (retail hoists the invariant item count out of the selection search) */
#pragma push
#pragma opt_loop_invariants on
/* Open the Item list: gather usable items, restore the last selection and build the panel.
 * Collects the owned usable items 0xfa0+i into itemIds (bcmIsItemBattleListEligible + datGetItemCount(PC_HERO,id)), builds the row
 * texts (bcmCreateItemRowTexts), initialises itemList (shown/total, bcmInitCommandPanelEntries), restores the last chosen item
 * with datGetAuxData(0x32) when ... */
// FUN_00202D70
void bcmCreateItemList(void)
{
    BcmWork* work;
    BcmPanelRecordB* rows;
    BcmPanelRecordB* row;
    s16* item;
    s32 id;
    s32 scan;
    s32 out;
    s32 i;
    s32 selected;
    s32 visible;
    u32 selectedValue;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    rows = work->panel.records.b;
    out = 0;
    for (scan = 0; scan < 0xdf; scan++)
    {
        if (bcmIsItemBattleListEligible((u16)(scan + 0xfa0)) &&
            datGetItemCount(PC_HERO, (s16)(scan + 0xfa0)) != 0)
        {
            work->itemIds[out] = scan + 0xfa0;
            out++;
        }
    }
    work->itemTotal = out;
    bcmCreateItemRowTexts();
    work->itemList.flags = 0;
    work->itemList.shown = work->itemShown;
    work->itemList.total = work->itemTotal;
    bcmInitCommandPanelEntries(&work->itemList);

    if (datGetFlag(FLG_OPT_BATTLE_COMMAND_MEMORY))
    {
        selectedValue = datGetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_ITEM);
        if (selectedValue == 0)
        {
            work->itemList.selected = 0;
            work->itemList.scroll = 0;
        }
        else
        {
            for (selected = 0; selected < work->itemTotal; selected++)
            {
                if ((u16)work->itemIds[selected] == selectedValue)
                    break;
            }
            if (selected == work->itemTotal)
            {
                work->itemList.selected = 0;
                work->itemList.scroll = 0;
            }
            else if (selected == work->itemTotal - 1)
            {
                work->itemList.scroll = selected - (work->itemShown - 1);
                work->itemList.selected = selected;
            }
            else if (work->itemShown - 2 < selected)
            {
                work->itemList.scroll = selected - (work->itemShown - 2);
                work->itemList.selected = selected;
            }
            else
            {
                work->itemList.scroll = 0;
                work->itemList.selected = selected;
            }
        }
    }
    else
    {
        work->itemList.selected = 0;
        work->itemList.scroll = 0;
    }

    visible = work->itemTotal;
    if (visible > 4)
        visible = 4;
    for (i = 0; i < visible; i++)
    {
        row = &rows[i];
        row->label = work->listHandles[i];
        item = &work->itemIds[work->itemList.scroll + i];
        id = *item;
        row->itemCount = datGetItemCount(PC_HERO, id);
    }
    work->panel.extraRowCount = 0;
    work->panel.recordCount = visible;
    work->panel.listSelected = work->itemList.selected;
    work->panel.listScroll = work->itemList.scroll;
    work->panel.listTotal = work->itemTotal;
    work->panel.skillIconVisible = 0;
    bcmPanelOpenItemList();
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
    work->state = BCM_STATE_ITEM_LIST;
}
#pragma pop

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00203030
void bcmCreateItemRowTexts(void)
{
    BcmWork* work;
    s32 i;
    FrFontLineLayout *handle;
    FrFontLineLayout **slot;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (i = 0; i < 4; i++)
    {
        if (i >= work->itemTotal)
            break;
        if (i == 0)
        {
            s16* itemId = &work->itemIds[i];

            handle = frFontCreateTextList(
                datGetItemName(*itemId, 0),
                2, 6, 0, NULL);
        }
        else
        {
            s16* itemId = &work->itemIds[i];

            handle = frFontCreateTextList(
                datGetItemName(*itemId, 0),
                2, 0, 0, NULL);
        }
        frFontSetLinePosition(handle, 0x730, (i * 9 * 2 + 0x118) * 8);
        frFontSetListDepth(handle, 0.0f);
        frFontSetListColor(handle, -1);
        slot = &work->listHandles[i];
        *slot = handle;
    }
    work->itemShown = i;
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->flags |= BCM_FLAG_ITEM_LIST;
}

/* Refresh the on-screen Item list panel from the item rows.
 * Asserts flags & 4, bcmRefreshItemRowTexts (rebuild texts), copies label + owned count (datGetItemCount(PC_HERO,id)) of up to 4
 * rows into panel.records.b and listSelected/listScroll/listTotal, then bcmPanelRefreshItemRows (panel refresh): the
 * twin of bcmUpdateSkillListPanel for items. */
// FUN_002031C0
void bcmUpdateItemListPanel(void)
{
    BcmWork* work;
    BcmPanelRecordB* rows;
    s32 i;
    s32 visible;
    BcmPanelRecordB* row;
    s16* item;
    s32 id;
    FrFontLineLayout **handle;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    rows = work->panel.records.b;
    K_ASSERT((work->flags & BCM_FLAG_ITEM_LIST) != 0, 0x9e0);
    bcmRefreshItemRowTexts();
    visible = work->itemTotal;
    if (visible > 4)
    {
        visible = 4;
    }
    for (i = 0; i < visible; i++)
    {
        row = &rows[i];
        handle = &work->listHandles[i];
        row->label = *handle;
        item = &work->itemIds[work->itemList.scroll + i];
        id = *item;
        row->itemCount = datGetItemCount(PC_HERO, id);
    }
    work->panel.extraRowCount = 0;
    work->panel.recordCount = visible;
    work->panel.listSelected = work->itemList.selected;
    work->panel.listScroll = work->itemList.scroll;
    work->panel.listTotal = work->itemTotal;
    work->panel.skillIconVisible = 0;
    if (bcmIsItemUsable(datCalcGetSkillCardSkillId(work->itemIds[work->itemList.selected])))
    {
        work->panel.skillIconVisible = 1;
        work->panel.skillIconIndex = bcmGetSkillIconIndex(
            datCalcGetSkillCardSkillId(work->itemIds[work->itemList.selected]));
    }
    bcmPanelRefreshItemRows();
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00203360
void bcmDestroyCommandResources(void)
{
    BcmWork* work;
    int i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (i = 0; i < work->itemShown; i++) {
        FrFontLineLayout **handle = &work->listHandles[i];

        frFontListReleaseWhenFaded(*handle);
    }
    if ((work->flags & BCM_FLAG_COMMAND_DECIDED) != 0) {
        frFontListReleaseWhenFaded(work->handle264);
    }
    work->flags &= ~BCM_FLAG_ITEM_LIST;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00203410
void bcmRefreshItemRowTexts(void)
{
    BcmWork* work;
    s32 destroyIndex;
    s32 rowIndex;
    s32 targetIndex;
    FrFontLineLayout *handle;
    FrFontLineLayout* descriptionHandle;
    FrFontLineLayout **slot;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (destroyIndex = 0; destroyIndex < work->itemShown;
         destroyIndex++)
    {
        slot = &work->listHandles[destroyIndex];
        frFontListReleaseWhenFaded(*slot);
    }
    if (work->flags & BCM_FLAG_OWNED_RESOURCE)
    {
        bcmDestroyOwnedResource();
    }
    descriptionHandle = itfMesMngBuildRecordTextSimple(
        100, 100, 0.0f, -1, 2, 6, (s32)nmMesWindowGetHandle(5),
        (u16)work->itemIds[work->itemList.selected] - 0xfa0);
    bcmStoreOwnedResource(descriptionHandle);
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (rowIndex = 0; rowIndex < work->itemShown; rowIndex++)
    {
        targetIndex = rowIndex + work->itemList.scroll;
        if (work->itemList.selected == targetIndex)
        {
            s16* itemId = &work->itemIds[targetIndex];

            handle = frFontCreateTextList(
                datGetItemName(*itemId, 0),
                2, 6, 0, NULL);
        }
        else
        {
            s16* itemId = &work->itemIds[targetIndex];

            handle = frFontCreateTextList(
                datGetItemName(*itemId, 0),
                2, 0, 0, NULL);
        }
        frFontSetLinePosition(handle, 0x730,
                      (rowIndex * 9 * 2 + 0x118) * 8);
        frFontSetListDepth(handle, 0.0f);
        frFontSetListColor(handle, -1);
        slot = &work->listHandles[rowIndex];
        *slot = handle;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
}
/* Item twin of bcmConfirmSkill: builds the confirmed-item panel and stores the item id in aux data 0x32. */
// FUN_00203630
void bcmConfirmItem(void)
{
    BcmWork* work;
    BcmPanelRecordB* output;
    s32 selectedId;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->flags |= BCM_FLAG_COMMAND_DECIDED;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->handle264 = frFontCreateTextList(
        datGetItemName(work->itemIds[work->itemList.selected], 0),
        2, 6, 0, NULL);
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    output = &work->panel.single.b;
    output->label = work->handle264;
    selectedId = work->itemIds[work->itemList.selected];
    output->itemCount = datGetItemCount(PC_HERO, selectedId);
    bcmPanelShowConfirmedItem();
    printf("");
    datSetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_ITEM, (u16)work->itemIds[work->itemList.selected]);
}
/* Decide whether the Persona command is selectable this turn (another persona owned).
 * Compares every hero persona (datPersonaGetHeroPersona(i), count datPersonaCountHeroPersonas) with the equipped one
 * (datPersonaGetByPcId(PC_HERO)->id); all equal -> flags |= 0x400 else if panelFlags & 8 (Persona disabled) is clear
 * availableCommands |= 8. */
// FUN_00203760
void bcmCheckPersonaCommandUsable(void)
{
    BcmWork* work;
    s32 count;
    u32 heroId;
    s32 i;
    DatPersonaWork* persona;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    count = (u16)datPersonaCountHeroPersonas();
    heroId = datPersonaGetByPcId(PC_HERO)->id;
    for (i = 0; i < count; i++)
    {
        persona = datPersonaGetHeroPersona((s16)i);
        if (persona->id != heroId)
            break;
    }
    if (i == count)
    {
        work->flags |= BCM_FLAG_NO_PERSONA_SWITCH;
        return;
    }
    if ((work->panelFlags & BCM_DISABLE_PERSONA) == 0)
        work->availableCommands |= BCM_AVAILABLE_PERSONA;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00203850
void bcmCreatePersonaList(void)
{
    BcmWork* work;
    BcmPanelRecordD* itemBase;
    s32 i;
    s32 count;
    BcmPanelRecordD* row;
    FrFontLineLayout** handle;
    BcmPersonaRow* persona;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    itemBase = work->panel.records.d;
    bcmCreatePersonaRowTexts();
    work->personaList.flags = 0;
    work->personaList.scroll = 0;
    work->personaList.selected = 0;
    work->personaList.shown = work->personaShown;
    work->personaList.total = work->personaCount;
    bcmInitCommandPanelEntries(&work->personaList);
    count = work->personaCount;
    if (count > 4)
        count = 4;
    for (i = 0; i < count; i++)
    {
        row = itemBase + i;
        handle = &work->personaHandles[i];
        row->label = *handle;
        persona = &work->personaRows[i + work->personaList.scroll];
        row->level = persona->level;
    }
    work->panel.extraRowCount = 0;
    work->panel.recordCount = count;
    work->panel.listSelected = work->personaList.selected;
    work->panel.listScroll = work->personaList.scroll;
    work->panel.listTotal = work->personaCount;
    bcmPanelOpenPersonaList();
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
    work->personaSubState = 0;
    work->state = BCM_STATE_PERSONA_LIST;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00203990
void bcmCreatePersonaRowTexts(void)
{
    BcmWork* work;
    s32 personaCount;
    s32 scanIndex;
    s32 count;
    u32 heroId;
    FrFontLineLayout* handle;
    s32 rowIndex;
    DatPersonaWork* persona;
    BcmPersonaRow* row;
    FrFontLineLayout** slot;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    personaCount = (u16)datPersonaCountHeroPersonas();
    count = 0;
    persona = datPersonaGetByPcId(PC_HERO);
    heroId = persona->id;
    work->personaRows[0].id = heroId;
    work->personaRows[0].level = persona->level;
    count++;
    for (scanIndex = 0; scanIndex < personaCount; scanIndex++)
    {
        persona = datPersonaGetHeroPersona((s16)scanIndex);
        if (persona->id != heroId)
        {
            row = &work->personaRows[count];
            row->id = persona->id;
            row->level = persona->level;
            count++;
        }
    }
    work->personaCount = count;
    work->personaShown = count;
    if (count > 4)
        work->personaShown = 4;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (rowIndex = 0; rowIndex < work->personaShown; rowIndex++)
    {
        row = &work->personaRows[rowIndex];
        handle = frFontCreateTextList(
            datPersonaGetRow(row->id),
            2, 6, 0, NULL);
        frFontSetLinePosition(handle, 0x730, (rowIndex * 9 * 2 + 0x118) * 8);
        frFontSetListDepth(handle, 0.0f);
        frFontSetListColor(handle, -1);
        slot = &work->personaHandles[rowIndex];
        *slot = handle;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->flags |= BCM_FLAG_PERSONA_LIST;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00203B70
void bcmDestroyPersonaList(void)
{
    BcmWork* p;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    p = gBcmWork;
    K_ASSERT((p->flags & BCM_FLAG_PERSONA_LIST) != 0, 0xaf6);
    for (i = 0; i < p->personaShown; i++)
    {
        FrFontLineLayout** handle = &p->personaHandles[i];

        frFontListReleaseWhenFaded(*handle);
    }
    p->flags &= ~BCM_FLAG_PERSONA_LIST;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00203C30
void bcmUpdatePersonaListPanel(void)
{
    BcmWork* work;
    BcmPanelRecordD* rows;
    BcmPanelRecordD* row;
    BcmPersonaRow* persona;
    FrFontLineLayout** handle;
    s32 i;
    s32 j;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    rows = work->panel.records.d;
    K_ASSERT((work->flags & BCM_FLAG_PERSONA_LIST) != 0, 0xb07);
    bcmRefreshPersonaRowTexts();
    for (i = 0; i < work->personaShown; i++)
    {
        if (i == work->personaList.selected -
                 work->personaList.scroll)
        {
            K_ASSERT(gBcmWork != NULL, 0x164);
        }
    }
    for (i = 0; i < work->personaShown; i++)
    {
        handle = &work->personaHandles[i];
        frFontSetLinePosition(*handle,
                      0x730, (i * 18 + 0x118) * 8);
    }
    for (j = 0; j < work->personaShown; j++)
    {
        row = rows + j;
        handle = &work->personaHandles[j];
        row->label = *handle;
        persona = &work->personaRows[j + work->personaList.scroll];
        row->level = persona->level;
    }
    work->panel.extraRowCount = 0;
    work->panel.recordCount = work->personaShown;
    work->panel.listSelected = work->personaList.selected;
    work->panel.listScroll = work->personaList.scroll;
    work->panel.listTotal = work->personaCount;
    bcmPanelRefreshPersonaRows();
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00203DE0
void bcmRefreshPersonaRowTexts(void)
{
    BcmWork* work;
    u32 heroId;
    s32 mode;
    u16 id;
    FrFontLineLayout* handle;
    FrFontLineLayout** slot;
    BcmPersonaRow* row;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    heroId = datPersonaGetByPcId(PC_HERO)->id;
    for (i = 0; i < work->personaShown; i++)
    {
        slot = &work->personaHandles[i];
        frFontListReleaseWhenFaded(*slot);
    }
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    i = 0;
    heroId = (u16)heroId;
    while (i < work->personaShown)
    {
        if (i == work->personaList.selected - work->personaList.scroll)
            mode = 6;
        else
            mode = 0;
        row = &work->personaRows[i + work->personaList.scroll];
        id = row->id;
        if (id == heroId)
            mode = 6;
        handle = frFontCreateTextList(
            datPersonaGetRow(id), 2, (s8)mode, 0, NULL);
        frFontSetLinePosition(handle, 0x730, (i * 9 * 2 + 0x118) * 8);
        frFontSetListDepth(handle, 0.0f);
        row = &work->personaRows[i + work->personaList.scroll];
        id = row->id;
        if (id == heroId)
        {
            if (i == work->personaList.selected -
                     work->personaList.scroll)
                frFontSetListColor(handle, 0xffe678ff);
            else
                frFontSetListColor(handle, 0x785a28ff);
        }
        else
        {
            frFontSetListColor(handle, -1);
        }
        slot = &work->personaHandles[i];
        *slot = handle;
        i++;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
}

#pragma push
#pragma opt_loop_invariants on
/* Build the rows of the Operation (Tactics) command: All Members, one per party member with its tactic, and the
 * Support row.
 * Lists the living party members except the hero (unit->datUnit->id != 1) with datGetAiTactic into actions[]: a
 * type-0 'All Members' row first when 2 or more, one type-1 row per member (icon = unit id, id = party id, value =
 * tactic id), a type-2 'Support' ... */
// FUN_00204000
void bcmBuildOperationRows(void)
{
    BcmWork* work;
    Battle* battle;
    BtlUnit* unit;
    BcmActionEntry* row;
    u32 unitIds[3];
    u16 partyIds[3];
    u16 tactics[3];
    s32 i;
    s32 partyCount;
    s32 count;
    s32 rowCount;
    s32 j;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    battle = gBtl;
    K_ASSERT((~work->flags & BCM_FLAG_OPERATION_LIST) != 0, 0xb85);
    partyCount = 0;
    for (unit = battle->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next)
    {
        if ((~unit->flags3 & 8) == 0)
        {
            if (unit->datUnit->id != 1)
            {
                unitIds[partyCount] = unit->id;
                partyIds[partyCount] = unit->datUnit->id;
                tactics[partyCount] = datGetAiTactic(unit->datUnit->id);
                partyCount++;
            }
        }
    }
    count = 0;
    for (i = 0; i < partyCount; i++)
    {
        switch (partyIds[i])
        {
        case PC_YUKARI:
        case PC_MITSURU:
        case PC_JUNPEI:
        case PC_FUUKA:
        case PC_AKIHIKO:
        case PC_KEN:
        case PC_SHINJIRO_OR_METIS:
        case PC_KOROMARU:
            if (datGetScenarioMode() != 0 && partyIds[i] == PC_SHINJIRO_OR_METIS && tactics[i] == AI_TACTIC_ORGIA_MODE)
                continue;
            break;
        case 1:
            K_ASSERT(0, 0xbaf);
            break;
        case PC_AIGIS:
            if (tactics[i] == AI_TACTIC_ORGIA_MODE)
                continue;
            break;
        }
        count++;
    }
    rowCount = 0;
    if (count >= 2)
    {
        work->operationRows[0].flags = 0;
        work->operationRows[0].type = BCM_ROW_ALL_MEMBERS;
        rowCount++;
    }
    for (j = 0; j < partyCount; j++)
    {
        row = &work->operationRows[rowCount];
        row->flags = 0;
        row->type = BCM_ROW_MEMBER;
        row->icon = unitIds[j];
        row->id = partyIds[j];
        row->value = tactics[j];
        if (tactics[j] == AI_TACTIC_ORGIA_MODE)
            row->flags |= BCM_ACTION_ROW_ORGIA_LOCKED;
        rowCount++;
    }
    work->flags &= ~BCM_FLAG_ANALYZE_MESSAGE;
    work->flags &= ~0x8000;
    work->flags &= ~0x10000;
    work->flags &= ~0x20000;
    work->flags &= ~0x40000;
    work->flags &= ~0x80000;
    switch (work->supportKind)
    {
    case 0:
    case 1:
        if (btlActionIsTurnTimerRunning(2) != 0)
        {
            work->flags |= BCM_FLAG_ANALYZE_MESSAGE;
            work->flags |= BCM_FLAG_ANALYZE_TIMER_AT_OPEN;
        }
        if (btlActionIsTurnTimerRunning(1) != 0)
        {
            work->flags |= BCM_FLAG_ORACLE_REQUESTED;
            work->flags |= BCM_FLAG_ORACLE_TIMER_AT_OPEN;
        }
        if (btlActionIsTurnTimerRunning(0) != 0)
        {
            work->flags |= BCM_FLAG_HELP_REQUESTED;
            work->flags |= BCM_FLAG_HELP_TIMER_AT_OPEN;
        }
        work->flags &= ~0x100000;
        if (datGetFlag(FLG_ORACLE_USED) != 0)
            work->flags |= BCM_FLAG_ORACLE_USED;
        work->flags &= ~0x200000;
        if (btlActionGetReinforcementRosterState() != 0)
            work->flags |= BCM_FLAG_HELP_BLOCKED;
        work->requestHelpBlockedReason = (u16)btlActionGetReinforcementRosterState();
        work->operationRows[rowCount].flags = 0;
        work->operationRows[rowCount].type = BCM_ROW_SUPPORT;
        rowCount++;
        break;
    case BCM_SUPPORT_KIND_NONE:
        break;
    }
    work->operationTotal = rowCount;
    work->operationShown = rowCount;
    if (rowCount > 7)
        work->operationShown = 7;
    if (!(work->panelFlags & BCM_DISABLE_OPERATION))
    {
        if (rowCount != 0)
            work->availableCommands |= BCM_AVAILABLE_OPERATION;
        else
            work->flags |= BCM_FLAG_NO_OPERATION_ROWS;
    }
}
#pragma pop

#pragma opt_loop_invariants on
/* Open the Operation (Tactics) member list.
 * Initialises actionList (shown = operationShown, total = actionCount), restores the last row with
 * datGetAuxData(0x33) when datGetFlag(0x186), bcmCreateOperationRowTexts builds the row texts, bcmPanelOpenOperationList and sound: the
 * Operation twin of ... */
// FUN_00204480
void bcmCreateOperationList(void)
{
    BcmWork* work;
    BcmPanelRecordC* rows;
    BcmActionEntry* action;
    BcmPanelRecordC* row;
    s32 i;
    s32 j;
    s32 count;
    s32 found;
    s32 selected;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    rows = work->panel.records.c;
    work->operationList.flags = 0;
    work->operationList.shown = work->operationShown;
    work->operationList.total = work->operationTotal;
    bcmInitCommandPanelEntries(&work->operationList);
    if (datGetFlag(FLG_OPT_BATTLE_COMMAND_MEMORY) != 0)
    {
        selected = datGetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_OPERATION);
        if (selected == 0)
        {
            work->operationList.selected = 0;
            work->operationList.scroll = 0;
        }
        else
        {
            found = 0;
            i = 0;
            count = work->operationTotal;
            for (; i < count; i++)
            {
                action = &work->operationRows[i];
                switch (action->type)
                {
                    case BCM_ROW_MEMBER:
                        if (selected == (u16)action->id)
                            found = 1;
                        break;
                    case BCM_ROW_ALL_MEMBERS:
                        if (selected == 0xc)
                            found = 1;
                        break;
                    case BCM_ROW_SUPPORT:
                        if (selected == 0xb)
                            found = 1;
                        break;
                    default:
                        break;
                }
                if (found != 0)
                    break;
            }
            if (i == count)
            {
                work->operationList.selected = 0;
                work->operationList.scroll = 0;
            }
            else
            {
                work->operationList.selected = i;
                work->operationList.scroll = 0;
            }
        }
    }
    else
    {
        work->operationList.selected = 0;
        work->operationList.scroll = 0;
    }
    bcmCreateOperationRowTexts();
    for (j = 0; j < work->operationShown; j++)
    {
        action = &work->operationRows[j];
        row = &rows[j];
        row->selected = 0;
        switch (action->type)
        {
            case BCM_ROW_MEMBER:
                row->type = 0;
                row->label = work->operationLabels[j].first;
                row->description = work->operationLabels[j].second;
                break;
            case BCM_ROW_ALL_MEMBERS:
                row->type = 1;
                row->label = work->operationLabels[j].first;
                break;
            case BCM_ROW_SUPPORT:
                row->type = 2;
                row->label = work->operationLabels[j].first;
                row->description = work->operationLabels[j].second;
                break;
            default:
                break;
        }
        if ((action->flags & BCM_ACTION_ROW_ORGIA_LOCKED) != 0)
            row->selected = 1;
    }
    count = work->operationShown;
    if (count < 5)
        work->panel.extraRowCount = 0;
    else
        work->panel.extraRowCount = count - 4;
    work->panel.recordCount = work->operationShown;
    work->panel.listSelected = work->operationList.selected;
    work->panel.listScroll = work->operationList.scroll;
    work->panel.listTotal = work->operationTotal;
    bcmPanelOpenOperationList();
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
    work->state = BCM_STATE_OPERATION_LIST;
}

#pragma opt_loop_invariants off

// W418 negative probe: bcmCreateOperationRowTexts i s16 nd390/876B -> 532/900B (reverted).
/* measured: opt_loop_invariants on keeps the shared base of the two handle stores.
 * opt_dead_assignments off takes nd 21 -> 0: every assignment is live;
 * preserve scheduling of the palette narrowing and description load. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
// FUN_00204760
void bcmCreateOperationRowTexts(void)
{
    BcmWork* work;
    BcmActionEntry* action;
    s32 palette;
    s32 i;
    s8 fontPalette;
    const char* const* descriptionSlot;
    const char* name;
    FrFontLineLayout *handle;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((~work->flags & BCM_FLAG_OPERATION_LIST) != 0, 0xca2);
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (i = 0; i < work->operationShown; i++)
    {
        action = &work->operationRows[i];
        if (work->operationList.selected == i + work->operationList.scroll)
        {
            palette = 6;
        }
        else
        {
            palette = 0;
        }
        switch (action->type)
        {
        case BCM_ROW_ALL_MEMBERS:
            fontPalette = palette;
            handle = frFontCreateTextList(sBcmLabelAllMembers, 2, fontPalette, 0, NULL);
            {
                u32 labelColor = 0xffffffffu;
                frFontSetListDepth(handle, 0.0f);
                frFontSetListColor(handle, labelColor);
            }
            work->operationLabels[i].first = handle;
            work->operationLabels[i].second = NULL;
            break;
        case BCM_ROW_MEMBER:
            name = datPersonaGetGivenName(action->id);
            fontPalette = palette;
            handle = frFontCreateTextList(name, 2, fontPalette, 0, NULL);
            {
                u32 labelColor = 0xffffffffu;
                frFontSetListDepth(handle, 0.0f);
                frFontSetListColor(handle, labelColor);
            }
            work->operationLabels[i].first = handle;
            /* The action ID is one-based; retail loads -4(cursor) at 00204924. */
            descriptionSlot = sBcmTacticNames + action->value;
            fontPalette = palette;
            handle = frFontCreateTextList(descriptionSlot[-1], 2, fontPalette, 0, NULL);
            {
                u32 labelColor = 0xffffffffu;
                frFontSetListDepth(handle, 0.0f);
                frFontSetListColor(handle, labelColor);
            }
            work->operationLabels[i].second = handle;
            break;
        case BCM_ROW_SUPPORT:
            if (work->supportKind == BCM_SUPPORT_KIND_NONE)
                K_ASSERT(0, 0xcd6);
            switch (work->supportKind)
            {
                case 0:
                    name = datPersonaGetGivenName(PC_MITSURU);
                    fontPalette = palette;
                    handle = frFontCreateTextList(name, 2, fontPalette, 0, NULL);
                    break;
                case 1:
                    name = datPersonaGetGivenName(PC_FUUKA);
                    fontPalette = palette;
                    handle = frFontCreateTextList(name, 2, fontPalette, 0, NULL);
                    break;
            }
            {
                u32 labelColor = 0xffffffffu;
                frFontSetListDepth(handle, 0.0f);
                frFontSetListColor(handle, labelColor);
            }
            work->operationLabels[i].first = handle;
            fontPalette = palette;
            handle = frFontCreateTextList(sBcmLabelSupport, 2, fontPalette, 0, NULL);
            {
                u32 labelColor = 0xffffffffu;
                frFontSetListDepth(handle, 0.0f);
                frFontSetListColor(handle, labelColor);
            }
            work->operationLabels[i].second = handle;
            break;
        }
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->flags |= BCM_FLAG_OPERATION_LIST;
}
#pragma pop

/* Write the tactics chosen in the Operation list back to the party members' AI tactic.
 * For every type-1 action row calls datSetAiTactic(id, value) (and btlTargetSelectionSetTargetByUnitId(unit, selection) when the tactic is
 * 7, 'Assign Target'), then pendingDestroy |= 4 so bcmUpdate runs bcmDestroyOperationList once the panel transition ends. */
// FUN_00204AF0
void bcmCommitTactics(void)
{
    BcmWork* work;
    BcmActionEntry* entry;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (i = 0; i < work->operationTotal; i++)
    {
        entry = &work->operationRows[i];
        switch (entry->type)
        {
        case BCM_ROW_MEMBER:
            datSetAiTactic(entry->id, entry->value);
            if (entry->value == AI_TACTIC_ASSIGN_TARGET)
            {
                btlTargetSelectionSetTargetByUnitId(
                    bpMiscFindUnitById(entry->icon),
                    entry->selection);
            }
            break;
        default:
            break;
        }
    }
    work->pendingDestroy |= BCM_DESTROY_OPERATION_LIST;
}

/* measured: opt_loop_invariants on shares the indexed pair base across the calls
 * without materializing the field displacement (nd 75 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00204BE0
void bcmDestroyOperationList(void)
{
    BcmWork* work;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((work->flags & BCM_FLAG_OPERATION_LIST) != 0, 0xd30);
    for (i = 0; i < work->operationShown; i++)
    {
        if (work->operationLabels[i].first != NULL)
            frFontListReleaseWhenFaded(work->operationLabels[i].first);
        if (work->operationLabels[i].second != NULL)
            frFontListReleaseWhenFaded(work->operationLabels[i].second);
    }
    work->flags &= ~BCM_FLAG_OPERATION_LIST;
}
#pragma pop
/* measured: bcmUpdateOperationListPanel nd 12 with opt_loop_invariants on (case constants 1/2 held in $a2/$a3), -> 0 with opt_lifetimes on as well */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Refresh the on-screen Operation list panel.
 * Asserts flag 0x10, bcmRefreshOperationRowTexts (rebuild texts), positions the labels (second label at x 0xf50) and colours the
 * selected row by bcmIsInputLocked, then fills panel.records.c rows (type 1 All Members / member rows). */
// FUN_00204CC0
void bcmUpdateOperationListPanel(void)
{
    BcmWork* work;
    BcmPanelRecordC* row;
    s32 j;
    s32 color;
    s32 i;
    BcmPanelRecordC* rows;
    BcmActionEntry* action;
    FrFontLineLayout *handle;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    rows = work->panel.records.c;
    K_ASSERT((work->flags & BCM_FLAG_OPERATION_LIST) != 0, 0xd47);
    bcmRefreshOperationRowTexts();
    for (i = 0; i < work->operationShown; i++)
    {
        action = &work->operationRows[i + work->operationList.scroll];
        if (i == work->operationList.selected)
        {
            if (bcmIsInputLocked())
                color = 0xffff;
            else
                color = (s32)0x8080ffff;
        }
        else
        {
            color = -1;
        }
        switch (action->type)
        {
            case BCM_ROW_ALL_MEMBERS:
                handle = work->operationLabels[i].first;
                frFontSetLinePosition(handle, 0x730, (i * 0x12 + 0x118) * 8);
                frFontSetListColor(handle, color);
                break;
            case BCM_ROW_MEMBER:
            case BCM_ROW_SUPPORT:
                handle = work->operationLabels[i].first;
                frFontSetLinePosition(handle, 0x730, (i * 0x12 + 0x118) * 8);
                frFontSetListColor(handle, color);
                handle = work->operationLabels[i].second;
                frFontSetLinePosition(handle, 0xf50, (i * 0x12 + 0x118) * 8);
                frFontSetListColor(handle, color);
                break;
        }
    }
    for (j = 0; j < work->operationShown; j++)
    {
        row = &rows[j];
        action = &work->operationRows[j + work->operationList.scroll];
        row->selected = 0;
        switch (action->type)
        {
            case BCM_ROW_ALL_MEMBERS:
                row->type = 1;
                row->label = work->operationLabels[j].first;
                break;
            case BCM_ROW_MEMBER:
                row->type = 0;
                row->label = work->operationLabels[j].first;
                row->description = work->operationLabels[j].second;
                break;
            case BCM_ROW_SUPPORT:
                row->type = 2;
                row->label = work->operationLabels[j].first;
                row->description = work->operationLabels[j].second;
                break;
        }
        if ((action->flags & BCM_ACTION_ROW_ORGIA_LOCKED) != 0)
            row->selected = 1;
    }
    work->panel.recordCount = work->operationShown;
    work->panel.listSelected = work->operationList.selected;
    work->panel.listScroll = work->operationList.scroll;
    work->panel.listTotal = work->operationTotal;
    bcmPanelRefreshOperationRows();
}
#pragma pop


/* Removing this loses bcmCreateOperationList (MATCH nd0 -> MISMATCH nd341) - measured W308. */
/* measured: opt_loop_invariants on keeps the shared base of the two handle stores.
 * opt_dead_assignments off takes nd 21 -> 0: every assignment is live;
 * preserve scheduling of the palette narrowing and description load. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
// FUN_00205000
void bcmRefreshOperationRowTexts(void)
{
    BcmWork* work;
    BcmActionEntry* action;
    s32 i;
    s8 fontPalette;
    const char* const* descriptionSlot;
    const char* name;
    s32 palette;
    FrFontLineLayout *handle;
    s32 j;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (i = 0; i < work->operationShown; i++)
    {
        if (work->operationLabels[i].first != NULL)
        {
            frFontListReleaseWhenFaded(work->operationLabels[i].first);
            work->operationLabels[i].first = NULL;
        }
        if (work->operationLabels[i].second != NULL)
        {
            frFontListReleaseWhenFaded(work->operationLabels[i].second);
            work->operationLabels[i].second = NULL;
        }
    }
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (j = 0; j < work->operationShown; j++)
    {
        action = &work->operationRows[j + work->operationList.scroll];
        if (work->operationList.selected == j + work->operationList.scroll)
        {
            palette = 6;
        }
        else
        {
            palette = 0;
        }
        switch (action->type)
        {
            case BCM_ROW_ALL_MEMBERS:
                fontPalette = palette;
                handle = frFontCreateTextList(sBcmLabelAllMembers, 2, fontPalette, 0, NULL);
                {
                    u32 labelColor = 0xffffffffu;
                    frFontSetListDepth(handle, 0.0f);
                    frFontSetListColor(handle, labelColor);
                }
                work->operationLabels[j].first = handle;
                break;
            case BCM_ROW_MEMBER:
                name = datPersonaGetGivenName(action->id);
                fontPalette = palette;
                handle = frFontCreateTextList(name, 2, fontPalette, 0, NULL);
                {
                    u32 labelColor = 0xffffffffu;
                    frFontSetListDepth(handle, 0.0f);
                    frFontSetListColor(handle, labelColor);
                }
                work->operationLabels[j].first = handle;
                /* The action ID is one-based; retail loads -4(cursor) at 00205200. */
                descriptionSlot = sBcmTacticNames + action->value;
                fontPalette = palette;
                handle = frFontCreateTextList(descriptionSlot[-1], 2, fontPalette, 0, NULL);
                {
                    u32 labelColor = 0xffffffffu;
                    frFontSetListDepth(handle, 0.0f);
                    frFontSetListColor(handle, labelColor);
                }
                work->operationLabels[j].second = handle;
                break;
            case BCM_ROW_SUPPORT:
                if (work->supportKind == BCM_SUPPORT_KIND_NONE)
                    K_ASSERT(0, 0xde2);
                switch (work->supportKind)
                {
                    case 0:
                        name = datPersonaGetGivenName(PC_MITSURU);
                        fontPalette = palette;
                        handle = frFontCreateTextList(name, 2, fontPalette, 0, NULL);
                        break;
                    case 1:
                        name = datPersonaGetGivenName(PC_FUUKA);
                        fontPalette = palette;
                        handle = frFontCreateTextList(name, 2, fontPalette, 0, NULL);
                        break;
                }
                {
                    u32 labelColor = 0xffffffffu;
                    frFontSetListDepth(handle, 0.0f);
                    frFontSetListColor(handle, labelColor);
                }
                work->operationLabels[j].first = handle;
                fontPalette = palette;
                handle = frFontCreateTextList(sBcmLabelSupport, 2, fontPalette, 0, NULL);
                {
                    u32 labelColor = 0xffffffffu;
                    frFontSetListDepth(handle, 0.0f);
                    frFontSetListColor(handle, labelColor);
                }
                work->operationLabels[j].second = handle;
                break;
        }
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
}
#pragma pop
// FUN_002053C0
u32 bcmIsCommandDecided(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    return gBcmWork->flags & BCM_FLAG_COMMAND_DECIDED;
}

// FUN_00205410
void bcmCancelConfirmedCommand(void)
{
    BcmWork* work;
    u32 state;
    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    state = work->state;
    switch (state)
    {
    case BCM_STATE_SKILL_LIST:
        frFontListReleaseWhenFaded(work->rowHandles[4]);
        bcmPanelHideConfirmedSkill();
        break;
    case BCM_STATE_ITEM_LIST:
        frFontListReleaseWhenFaded(work->handle264);
        bcmPanelHideConfirmedItem();
        break;
    default:
        break;
    }
    work->flags &= ~BCM_FLAG_COMMAND_DECIDED;
}

// FUN_002054C0
u32 bcmGetSelectedCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    return gBcmWork->commandMessageIndex;
}

// FUN_00205500
u16 bcmGetSelectedSkillId(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    return work->rows[work->rowList.selected].id;
}

// FUN_00205550
u16 bcmGetSelectedItemId(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    return work->itemIds[work->itemList.selected];
}

// FUN_002055A0
u16 bcmGetSelectedPersonaId(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    return work->personaRows[work->personaList.selected].id;
}
// Provisional name: skill flags2 bit 2 may mean 'selectable from the list' or 'AI-eligible' rather than 'usable in battle' (btlEffect 0x002bde10 reads the same bit for a unit's skill list; BtlSkillData.flags bit 3 already says usable in battle)
// FUN_002055F0
u32 bcmIsSkillUsableInBattle(u32 id)
{
    BtlSkillData* record;

    if ((u16)id >= SKILL_ACTIVE_COUNT)
    {
        return 0;
    }
    record = gBtlSkillTable;
    return !(~record[(u16)id].flags2 & 2);
}

/* Head of a skill/action record (datGetSkillCardRecord result). */
typedef struct BcmSkillRecord
{
    u32 pad_0000; // 0x00
    u32 state;  // 0x04
} BcmSkillRecord;

// FUN_00205650
u32 bcmIsItemBattleListEligible(s32 id)
{
    BcmSkillRecord* record;
    u32 state;

    record = (BcmSkillRecord*)datGetSkillCardRecord((s16)id);
    state = record->state;
    if (state != 0 && state != 1)
    {
        return 0;
    }
    return 1;
}

// FUN_002056A0
void bcmCheckAttackCommandUsable(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    if ((gBcmWork->panelFlags & BCM_DISABLE_ATTACK) == 0)
        gBcmWork->availableCommands |= BCM_AVAILABLE_ATTACK;
}

// FUN_00205700
void bcmCheckEscapeCommandUsable(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    if ((gBcmWork->panelFlags & BCM_DISABLE_ESCAPE) == 0)
        gBcmWork->availableCommands |= BCM_AVAILABLE_ESCAPE;
}

// FUN_00205760
void bcmCheckWaitCommandUsable(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    if ((gBcmWork->panelFlags & BCM_DISABLE_WAIT) == 0)
        gBcmWork->availableCommands |= BCM_AVAILABLE_WAIT;
}

#pragma push
#pragma opt_loop_invariants on
/* Open the list of tactics (Act Freely ... Orgia Mode) for the selected Operation row.
 * Lists tactic ids 1..10 into tacticIds[] gated by unlock flags (6:0x121a, 2:0x121b, 3:0x121c, 4:0x121d, 8:0x121e;
 * tactic 10 'Orgia Mode' only when the selected row is party id 3 (PC_AIGIS) or id 9 in The Answer), sets
 * tacticsTotal/tacticsShown (max 4), builds ... */
// FUN_002057C0
void bcmCreateTacticsList(void)
{
    BcmWork* work;
    BcmActionEntry* action;
    FrFontLineLayout* label;
    s32 id;
    s32 count;
    s32 i;
    s32 j;
    s32 k;
    u32 tactic;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((~work->flags & BCM_FLAG_TACTICS_LIST) != 0, 0xe89);
    count = 0;
    for (id = AI_TACTIC_ACT_FREELY; id < AI_TACTIC_MAX; id++)
    {
        switch (id)
        {
        case AI_TACTIC_ACT_FREELY:
        case AI_TACTIC_HEAL_SUPPORT:
        case AI_TACTIC_ASSIGN_TARGET:
        case AI_TACTIC_STAND_BY:
            break;
        case AI_TACTIC_CONSERVE_SP:
            if (datGetFlag(FLG_TACTIC_CONSERVE_SP) == 0)
                continue;
            break;
        case AI_TACTIC_KNOCK_DOWN:
            if (datGetFlag(FLG_TACTIC_KNOCK_DOWN) == 0)
                continue;
            break;
        case AI_TACTIC_ATTACK_FALLEN:
            if (datGetFlag(FLG_TACTIC_ATTACK_FALLEN) == 0)
                continue;
            break;
        case AI_TACTIC_FULL_ASSAULT:
            if (datGetFlag(FLG_TACTIC_FULL_ASSAULT) == 0)
                continue;
            break;
        case AI_TACTIC_SAME_TARGET:
            if (datGetFlag(FLG_TACTIC_SAME_TARGET) == 0)
                continue;
            break;
        case AI_TACTIC_ORGIA_MODE:
            action = &work->operationRows[work->operationList.selected];
            switch (action->type)
            {
            case BCM_ROW_ALL_MEMBERS:
                continue;
            case BCM_ROW_MEMBER:
                if ((u16)action->id == 3 || (datGetScenarioMode() != 0 && (u16)action->id == 9))
                    break;
                continue;
            case BCM_ROW_SUPPORT:
                K_ASSERT(0, 0xec8);
                break;
            }
            break;
        }
        work->tacticIds[count] = id;
        count++;
    }
    work->tacticsTotal = count;
    work->tacticsShown = count;
    if (count > 4)
        work->tacticsShown = 4;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (i = 0; i < work->tacticsShown; i++)
    {
        label = frFontCreateTextList(sBcmTacticNames[work->tacticIds[i] - 1], 2, 0, 0, NULL);
        frFontSetLinePosition(label, 0x1450, (i * 0x12 + 0x118) * 8);
        frFontSetListDepth(label, 0.0f);
        frFontSetListColor(label, -1);
        work->tacticLabels[i] = label;
    }
    work->detailDescription = 0;
    switch (work->operationRows[work->operationList.selected].type)
    {
    case BCM_ROW_MEMBER:
        work->detailLabel = frFontCreateTextList(datPersonaGetFullName(work->operationRows[work->operationList.selected].id), 2, 6, 0, NULL);
        work->detailDescription = frFontCreateTextList(sBcmTacticNames[work->operationRows[work->operationList.selected].value - 1], 2, 6, 0, NULL);
        break;
    case BCM_ROW_ALL_MEMBERS:
        work->detailLabel = frFontCreateTextList(sBcmLabelAllMembers, 2, 6, 0, NULL);
        break;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->tacticsList.flags = 0;
    work->tacticsList.selected = 0;
    work->tacticsList.scroll = 0;
    work->tacticsList.shown = work->tacticsShown;
    work->tacticsList.total = work->tacticsTotal;
    bcmInitCommandPanelEntries(&work->tacticsList);
    switch (work->operationRows[work->operationList.selected].type)
    {
    case BCM_ROW_MEMBER:
        tactic = work->operationRows[work->operationList.selected].value;
        for (j = 0; j < work->tacticsTotal; j++)
        {
            if (work->tacticIds[j] == tactic)
                break;
        }
        K_ASSERT(j < work->tacticsTotal, 0xf21);
        work->tacticsList.selected = j;
        break;
    case BCM_ROW_ALL_MEMBERS:
        work->tacticsList.selected = 0;
        break;
    default:
        K_ASSERT(0, 0xf2a);
        break;
    }
    if (work->tacticsList.selected == work->tacticsTotal - 1)
        work->tacticsList.scroll = work->tacticsTotal - work->tacticsShown;
    else if (work->tacticsShown - 2 < work->tacticsList.selected)
        work->tacticsList.scroll = work->tacticsList.selected - (work->tacticsShown - 2);
    for (k = 0; k < work->tacticsShown; k++)
    {
        BcmPanelOverlayEntry* entry = &work->panel.overlay.entries[k];
        FrFontLineLayout** slot = &work->tacticLabels[k];

        entry->kind = 0;
        entry->label = *slot;
    }
    work->panel.overlay.progress = work->tacticsTotal;
    work->panel.overlay.selected = work->tacticsList.selected;
    work->panel.overlay.offset = work->tacticsList.scroll;
    work->panel.overlay.count = work->tacticsShown;
    work->panel.overlay.detailLabel = work->detailLabel;
    work->panel.overlay.detailDescription = work->detailDescription;
    work->panel.skillIconVisible = 0;
    bcmPanelOpenOverlay();
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
    printf("start command operation ----------+\n");
    work->flags |= BCM_FLAG_TACTICS_LIST;
    work->tacticsSubState = 0;
    work->state = BCM_STATE_TACTICS_LIST;
}
#pragma pop

// W418 negative probe: narrowing i to s16 regressed nd545/812B -> nd604/868B (over the 848B window); reverted.
/* measured: bcmReturnToOperationList nd 354 -> 16 with opt_loop_invariants on, -> 0 with opt_lifetimes on as well (retail keeps the row index and the colour in separate saved registers) */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Show the Operation member list again after a tactic was picked.
 * Like bcmUpdateOperationListPanel without the text rebuild: repositions/colours the operationLabels labels and fills panel.records.c,
 * then bcmPanelCloseOverlay + sound. */
// FUN_00205D60
void bcmReturnToOperationList(void)
{
    BcmWork* work;
    BcmPanelRecords* records;
    BcmPanelRecordC* row;
    BcmActionEntry* action;
    s32 color;
    s32 i;
    s32 j;
    FrFontLineLayout *handle;
    s32 index;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    records = &work->panel.records;
    for (i = 0; i < work->operationShown; i++)
    {
        action = &work->operationRows[i + work->operationList.scroll];
        if (work->operationList.selected == i + work->operationList.scroll)
        {
            if (bcmIsInputLocked())
                color = 0xffff;
            else
                color = (s32)0x8080ffff;
        }
        else
        {
            color = -1;
        }
        switch (action->type)
        {
            case BCM_ROW_ALL_MEMBERS:
                handle = work->operationLabels[i].first;
                frFontSetLinePosition(handle, 0x730, (i * 0x12 + 0x118) * 8);
                frFontSetListColor(handle, color);
                break;
            case BCM_ROW_MEMBER:
            case BCM_ROW_SUPPORT:
                handle = work->operationLabels[i].first;
                frFontSetLinePosition(handle, 0x730, (i * 0x12 + 0x118) * 8);
                frFontSetListColor(handle, color);
                handle = work->operationLabels[i].second;
                frFontSetLinePosition(handle, 0xf50, (i * 0x12 + 0x118) * 8);
                frFontSetListColor(handle, color);
                break;
        }
    }
    for (j = 0; j < work->operationShown; j++)
    {
        row = &records->c[j];
        index = j + work->operationList.scroll;
        action = &work->operationRows[index];
        row->selected = 0;
        switch (action->type)
        {
            case BCM_ROW_ALL_MEMBERS:
                row->type = 1;
                row->label = work->operationLabels[j].first;
                break;
            case BCM_ROW_MEMBER:
                row->type = 0;
                row->label = work->operationLabels[j].first;
                row->description = work->operationLabels[j].second;
                if (index == 0)
                    records->tail.description = work->operationLabels[j].second;
                break;
            case BCM_ROW_SUPPORT:
                row->type = 2;
                row->label = work->operationLabels[j].first;
                row->description = work->operationLabels[j].second;
                break;
        }
        if ((action->flags & BCM_ACTION_ROW_ORGIA_LOCKED) != 0)
            row->selected = 1;
    }
    work->panel.recordCount = work->operationShown;
    work->panel.listSelected = work->operationList.selected;
    work->panel.listScroll = work->operationList.scroll;
    work->panel.listTotal = work->operationTotal;
    bcmPanelRefreshOperationRows();
    bcmPanelCloseOverlay();
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CLOSE);
    work->tacticsSubState = 2;
}
#pragma pop

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_002060B0
void bcmUpdateTacticsListPanel(void)
{
    BcmWork* work;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    bcmRefreshTacticsRowTexts();
    for (i = 0; i < work->tacticsShown; i++)
    {
        BcmPanelOverlayEntry* entry = &work->panel.overlay.entries[i];
        FrFontLineLayout** label = &work->tacticLabels[i];

        entry->kind = 0;
        entry->label = *label;
    }
    work->panel.overlay.progress = work->tacticsTotal;
    work->panel.overlay.selected = work->tacticsList.selected;
    work->panel.overlay.offset = work->tacticsList.scroll;
    work->panel.overlay.count = work->tacticsShown;
    work->panel.skillIconVisible = 0;
    bcmPanelRefreshOverlay();
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00206170
void bcmRefreshTacticsRowTexts(void)
{
    BcmWork* work;
    s32 destroyIndex;
    s32 rowIndex;
    s32 targetIndex;
    FrFontLineLayout* label;
    FrFontLineLayout** slot;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (destroyIndex = 0; destroyIndex < work->tacticsShown;
         destroyIndex++)
    {
        slot = &work->tacticLabels[destroyIndex];
        frFontListReleaseWhenFaded(*slot);
    }
    if (work->flags & BCM_FLAG_OWNED_RESOURCE)
    {
        bcmDestroyOwnedResource();
    }
    label = itfMesMngBuildRecordTextSimple(
        100, 100, 0.0f, -1, 2, 6, work->tacticsArchive,
        work->tacticIds[work->tacticsList.selected] - 1);
    bcmStoreOwnedResource(label);
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (rowIndex = 0; rowIndex < work->tacticsShown; rowIndex++)
    {
        const char *const *resourceEntry;
        u32* idEntry;
        targetIndex = rowIndex + work->tacticsList.scroll;
        idEntry = &work->tacticIds[targetIndex];
        resourceEntry = &sBcmTacticNames[*idEntry];
        label = frFontCreateTextList(
            resourceEntry[-1], 2,
            (s8)(targetIndex == work->tacticsList.selected ? 6 : 0),
            0, 0);
        slot = &work->tacticLabels[rowIndex];
        *slot = label;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00206310
void bcmDestroyTacticsList(void)
{
    BcmWork* work;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((work->flags & BCM_FLAG_TACTICS_LIST) != 0, 0x1000);
    frFontListReleaseWhenFaded(work->detailLabel);
    if (work->detailDescription != 0)
        frFontListReleaseWhenFaded(work->detailDescription);
    for (i = 0; i < work->tacticsShown; i++)
    {
        FrFontLineLayout** label = &work->tacticLabels[i];

        frFontListReleaseWhenFaded(*label);
    }
    work->flags &= ~BCM_FLAG_TACTICS_LIST;
}
#pragma opt_loop_invariants on
/* Apply the tactic highlighted in the tactics list (asks for a target first for 'Assign Target').
 * Reads the tactic id tacticIds[tacticsList.selected]; id 7 ('Assign Target') -> bseRequestSelection(0) and tacticsSubState
 * = 1; otherwise stores it as the row's value (type 1) or in every non-locked type-1 row (type 0 = All Members),
 * plays a party voice ... */
// FUN_002063F0
void bcmConfirmTactic(void)
{
    BcmWork* work;
    BcmActionEntry* dispatchRow;
    BcmActionEntry* row;
    s32 i;
    u32 id;
    u32 type;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    id = work->tacticIds[work->tacticsList.selected];
    switch (id)
    {
    case AI_TACTIC_ASSIGN_TARGET:
        printf("");
        bseRequestSelection(0);
        bcmSetPanelFadeOutRequest();
        work->tacticsSubState = 1;
        break;
    default:
        dispatchRow = &work->operationRows[work->operationList.selected];
        type = dispatchRow->type;
        switch (type)
        {
        case BCM_ROW_ALL_MEMBERS:
            for (i = 0; i < work->operationTotal; i++)
            {
                row = &work->operationRows[i];
                if ((row->flags & BCM_ACTION_ROW_ORGIA_LOCKED) == 0)
                {
                    switch (row->type)
                    {
                    case BCM_ROW_MEMBER:
                        id = work->tacticIds[work->tacticsList.selected];
                        row->value = id;
                        row->flags |= BCM_ACTION_ROW_TACTIC_ASSIGNED;
                        break;
                    }
                }
            }
            bcmPlayRandomPartyVoice();
            break;
        case BCM_ROW_MEMBER:
            dispatchRow->value = id;
            dispatchRow->flags |= BCM_ACTION_ROW_TACTIC_ASSIGNED;
            bcmPlayPartyVoiceForUnit(dispatchRow->id);
            break;
        case BCM_ROW_SUPPORT:
            K_ASSERT(0, 0x104e);
            break;
        default:
            break;
        }
        bcmReturnToOperationList();
        break;
    }
}

#pragma opt_loop_invariants off

/* Removing this loses bcmConfirmTacticTarget (MATCH nd0 -> MISMATCH nd159) - measured W308. */
#pragma opt_loop_invariants on
/* Finish 'Assign Target': store the tactic and the selected target in the tactic row(s).
 * Asserts the selected tactic id is 7 and stores it with selection = selectionResult (the target chosen through bse)
 * in the row (or all non-locked rows) then bcmReturnToOperationList. */
// FUN_002065A0
void bcmConfirmTacticTarget(void)
{
    BcmWork* work;
    BcmActionEntry* dispatchRow;
    BcmActionEntry* row;
    s32 i;
    u32 type;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT(work->tacticIds[work->tacticsList.selected] == AI_TACTIC_ASSIGN_TARGET,
             0x105f);
    dispatchRow = &work->operationRows[work->operationList.selected];
    type = dispatchRow->type;
    switch (type)
    {
    case BCM_ROW_ALL_MEMBERS:
        for (i = 0; i < work->operationTotal; i++)
        {
            row = &work->operationRows[i];
            if ((row->flags & BCM_ACTION_ROW_ORGIA_LOCKED) == 0)
            {
                switch (row->type)
                {
                case BCM_ROW_MEMBER:
                    row->value = work->tacticIds[work->tacticsList.selected];
                    row->selection = work->selectionResult;
                    row->flags |= BCM_ACTION_ROW_TACTIC_ASSIGNED;
                    break;
                }
            }
        }
        bcmPlayRandomPartyVoice();
        break;
    case BCM_ROW_MEMBER:
        dispatchRow->value = work->tacticIds[work->tacticsList.selected];
        dispatchRow->selection = work->selectionResult;
        dispatchRow->flags |= BCM_ACTION_ROW_TACTIC_ASSIGNED;
        bcmPlayPartyVoiceForUnit(dispatchRow->id);
        break;
    case BCM_ROW_SUPPORT:
        K_ASSERT(0, 0x108b);
        break;
    default:
        break;
    }
    bcmReturnToOperationList();
}
#pragma opt_loop_invariants reset

#pragma push
#pragma opt_loop_invariants on
/* Open the Support list (Analyze / Request Help / Oracle) of the support character (Mitsuru or Fuuka).
 * Builds supportTypes[] = {0 Analyze/Full Analysis, 1 Request Help, 2 Oracle (only when supportKind == 1)}; texts
 * bcmSkillText(SKILL_ANALYZE) / (SKILL_FULL_ANALYSIS) / sBcmLabelRequestHelp / bcmSkillText(SKILL_ORACLE), header =
 * the support character's name ... */
// FUN_00206740
void bcmCreateSupportList(void)
{
    BcmWork* work;
    DatPersonaWork* persona;
    u16* skills;
    s32* typeEntry;
    s32 mode;
    s32 count;
    FrFontLineLayout* label;
    s32 skillCount;
    s32 skillIndex;
    s32 auxIndex;
    s32 labelIndex;
    s32 entryIndex;
    s32 aux;
    s32 alpha;
    s32 targetIndex;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((~work->flags & BCM_FLAG_SUPPORT_LIST) != 0, 0x109f);
    K_ASSERT(work->supportKind != 2, 0x10a0);
    count = 0;
    for (mode = 0; mode < 3; mode++)
    {
        typeEntry = &work->supportTypes[count];
        switch (mode)
        {
        case BCM_SUPPORT_ANALYZE:
            *typeEntry = BCM_SUPPORT_ANALYZE;
            count++;
            break;
        case BCM_SUPPORT_REQUEST_HELP:
            *typeEntry = BCM_SUPPORT_REQUEST_HELP;
            count++;
            break;
        case BCM_SUPPORT_ROW_2:
            switch (work->supportKind)
            {
            case 0:
                break;
            case 1:
                persona = datPersonaGetByPcId(PC_FUUKA);
                skills = datPersonaGetSkills(persona);
                skillCount = datPersonaCountValidSkills(persona);
                for (skillIndex = 0; skillIndex < skillCount; skillIndex++)
                {
                    if (skills[skillIndex] == SKILL_ORACLE)
                        break;
                }
                if (skillIndex != skillCount)
                {
                    *typeEntry = BCM_SUPPORT_ROW_2;
                    count++;
                }
                break;
            }
            break;
        }
    }
    work->targetTotal = count;
    work->targetShown = count;
    if (count > 4)
        work->targetShown = 4;
    work->supportList.flags = 0;
    work->supportList.total = work->targetTotal;
    work->supportList.shown = work->targetShown;
    bcmInitCommandPanelEntries(&work->supportList);
    if (datGetFlag(FLG_OPT_BATTLE_COMMAND_MEMORY) != 0)
    {
        aux = datGetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_SUPPORT);
        if (aux == 0)
        {
            work->supportList.selected = 0;
            work->supportList.scroll = 0;
        }
        else
        {
            for (auxIndex = 0; auxIndex < work->targetTotal; auxIndex++)
            {
                if (aux == work->supportTypes[auxIndex])
                    break;
            }
            if (auxIndex == work->targetTotal)
            {
                work->supportList.selected = 0;
                work->supportList.scroll = 0;
            }
            else
            {
                work->supportList.selected = auxIndex;
                work->supportList.scroll = 0;
            }
        }
    }
    else
    {
        work->supportList.selected = 0;
        work->supportList.scroll = 0;
    }
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (labelIndex = 0; labelIndex < work->targetShown; labelIndex++)
    {
        targetIndex = labelIndex + work->supportList.scroll;
        typeEntry = work->supportTypes + targetIndex;
        alpha = labelIndex == work->supportList.selected - work->supportList.scroll ? 6 : 0;
        switch (*typeEntry)
        {
        case BCM_SUPPORT_ANALYZE:
            switch (work->supportKind)
            {
            case 0:
                label = frFontCreateTextList(bcmSkillText(SKILL_ANALYZE), 2, (s8)alpha, 0, NULL);
                break;
            case 1:
                label = frFontCreateTextList(bcmSkillText(SKILL_FULL_ANALYSIS), 2, (s8)alpha, 0, NULL);
                break;
            }
            break;
        case BCM_SUPPORT_REQUEST_HELP:
            label = frFontCreateTextList(sBcmLabelRequestHelp, 2, (s8)alpha, 0, NULL);
            break;
        case BCM_SUPPORT_ROW_2:
            K_ASSERT(work->supportKind == 1, 0x1124);
            label = frFontCreateTextList(bcmSkillText(SKILL_ORACLE), 2, (s8)alpha, 0, NULL);
            break;
        }
        work->supportLabels[labelIndex] = label;
    }
    switch (work->supportKind)
    {
    case 0:
        label = frFontCreateTextList(datPersonaGetFullName(PC_MITSURU), 2, 6, 0, NULL);
        break;
    case 1:
        label = frFontCreateTextList(datPersonaGetFullName(PC_FUUKA), 2, 6, 0, NULL);
        break;
    default:
        K_ASSERT(0, 0x113d);
        break;
    }
    work->detailLabel = label;
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->flags |= BCM_FLAG_SUPPORT_LIST;
    work->panel.overlay.progress = work->targetTotal;
    work->panel.overlay.count = work->targetShown;
    for (entryIndex = 0; entryIndex < work->panel.overlay.count; entryIndex++)
    {
        switch (work->supportTypes[entryIndex])
        {
        case BCM_SUPPORT_ANALYZE:
            if (work->flags & BCM_FLAG_ANALYZE_MESSAGE)
                work->panel.overlay.entries[entryIndex].kind = 2;
            else
                work->panel.overlay.entries[entryIndex].kind = 0;
            break;
        case BCM_SUPPORT_REQUEST_HELP:
            if (work->flags & BCM_FLAG_HELP_BLOCKED)
                work->panel.overlay.entries[entryIndex].kind = 1;
            else if (work->flags & BCM_FLAG_HELP_REQUESTED)
                work->panel.overlay.entries[entryIndex].kind = 2;
            else
                work->panel.overlay.entries[entryIndex].kind = 0;
            break;
        case BCM_SUPPORT_ROW_2:
            if (work->flags & BCM_FLAG_ORACLE_USED)
                work->panel.overlay.entries[entryIndex].kind = 1;
            else if (work->flags & BCM_FLAG_ORACLE_REQUESTED)
                work->panel.overlay.entries[entryIndex].kind = 2;
            else
                work->panel.overlay.entries[entryIndex].kind = 0;
            break;
        }
        work->panel.overlay.entries[entryIndex].label = work->supportLabels[entryIndex];
    }
    work->panel.overlay.selected = work->supportList.selected;
    work->panel.overlay.offset = work->supportList.scroll;
    work->panel.overlay.detailLabel = work->detailLabel;
    work->panel.overlay.detailDescription = NULL;
    bcmPanelOpenOverlay();
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
    work->supportSubState = 0;
    work->state = BCM_STATE_SUPPORT_LIST;
}
#pragma pop

// FUN_00206E40
void bcmCloseSupportList(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    bcmPanelCloseOverlay();
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CLOSE);
    work->supportSubState = 9;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00206EB0
void bcmDestroySupportList(void)
{
    s32 i;
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((work->flags & BCM_FLAG_SUPPORT_LIST) != 0, 0x1192);
    frFontListReleaseWhenFaded(work->detailLabel);
    for (i = 0; i < work->targetShown; i++)
    {
        FrFontLineLayout** label = &work->supportLabels[i];

        frFontListReleaseWhenFaded(*label);
    }
    work->flags &= ~BCM_FLAG_SUPPORT_LIST;
}

/* Removing this loses bcmConfirmTactic (MATCH nd0 -> MISMATCH nd128) - measured W308. */
// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00206F70
void bcmUpdateSupportListPanel(void)
{
    BcmWork* p;
    s32 i;

    K_ASSERT(gBcmWork != NULL, 0x164);
    p = gBcmWork;
    bcmRefreshSupportRowTexts();
    for (i = 0; i < p->panel.overlay.count; i++)
    {
        FrFontLineLayout** label = &p->supportLabels[i];
        BcmPanelOverlayEntry* entry = &p->panel.overlay.entries[i];

        entry->label = *label;
    }
    p->panel.overlay.selected = p->supportList.selected;
    p->panel.overlay.offset = 0;
    bcmPanelRefreshOverlay();
}
// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_00207010
void bcmRefreshSupportRowTexts(void)
{
    s32 alpha;
    BcmWork* work;
    FrFontLineLayout* label;
    s32 rowIndex;
    s32 targetIndex;
    s32* typeEntry;
    FrFontLineLayout** slot;
    u32 type;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    for (rowIndex = 0; rowIndex < work->targetShown; rowIndex++)
    {
        slot = &work->supportLabels[rowIndex];
        frFontListReleaseWhenFaded(*slot);
    }
    if (work->flags & BCM_FLAG_OWNED_RESOURCE)
    {
        bcmDestroyOwnedResource();
    }
    typeEntry = &work->supportTypes[(s32)work->supportList.selected + (s32)work->supportList.scroll];
    type = *typeEntry;
    switch (type)
    {
    case BCM_SUPPORT_ANALYZE:
        switch (work->supportKind)
        {
        case 0:
            alpha = 0;
            break;
        case 1:
            alpha = 1;
            break;
        }
        break;
    case BCM_SUPPORT_REQUEST_HELP:
        alpha = 2;
        break;
    case BCM_SUPPORT_ROW_2:
        alpha = 3;
        break;
    }
    label = itfMesMngBuildRecordTextSimple(100, 100, 0.0f, -1, 2, 6,
                                    work->actionArchive, alpha);
    bcmStoreOwnedResource(label);
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    for (rowIndex = 0; rowIndex < work->targetShown; rowIndex++)
    {
        targetIndex = rowIndex + work->supportList.scroll;
        typeEntry = work->supportTypes + targetIndex;
        alpha = rowIndex == (s32)work->supportList.selected -
                              (s32)work->supportList.scroll ? 6 : 0;
        switch (*typeEntry)
        {
        case BCM_SUPPORT_ANALYZE:
            switch (work->supportKind)
            {
            case 0:
                label = frFontCreateTextList(bcmSkillText(SKILL_ANALYZE),
                                        2, (s8)alpha, 0, NULL);
                break;
            case 1:
                label = frFontCreateTextList(bcmSkillText(SKILL_FULL_ANALYSIS),
                                        2, (s8)alpha, 0, NULL);
                break;
            }
            break;
        case BCM_SUPPORT_REQUEST_HELP:
            label = frFontCreateTextList(sBcmLabelRequestHelp,
                                    2, (s8)alpha, 0, NULL);
            break;
        case BCM_SUPPORT_ROW_2:
            K_ASSERT(work->supportKind == 1, 0x1209);
            label = frFontCreateTextList(bcmSkillText(SKILL_ORACLE),
                                    2, (s8)alpha, 0, NULL);
            break;
        }
        slot = &work->supportLabels[rowIndex];
        *slot = label;
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
}
/* Execute the highlighted entry of the Support list.
 * Switch on supportTypes[supportList.selected]: Analyze -> bseRequestSelection(1) (or a message window when flag
 * 0x4000), Request Help -> btlSoundArmRecordRequest messages (0xbc/0xbd...), Oracle -> messages; stores the choice with
 * datSetAuxData. */
// FUN_00207340
void bcmConfirmSupportCommand(void)
{
    BcmWork* work;
    s32* typeEntry;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    typeEntry = &work->supportTypes[work->supportList.selected];
    switch (*typeEntry)
    {
    case BCM_SUPPORT_ANALYZE:
        if (work->flags & BCM_FLAG_ANALYZE_MESSAGE)
        {
            btlSoundStopRecord();
            nmMesWindowOpenCurrent(bpResGetSupportMessage());
            switch (bpMiscGetSupportKind())
            {
            case 0:
                nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_ANALYZE_CANCEL_ASK_KIND0);
                nmMesWindowQueueCurrentChoice(1);
                break;
            case 1:
                switch (btlGetEncountId())
                {
                case BTLENCOUNT_EMPRESS_EMPEROR:
                    nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_ANALYZE_CANCEL_ASK_EMPRESS_EMPEROR);
                    nmMesWindowQueueCurrentChoice(BCM_SUPPORT_MSG_ANALYZE_CANCEL_YES_NO_EMPRESS_EMPEROR);
                    break;
                default:
                    nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_ANALYZE_CANCEL_ASK_KIND1);
                    nmMesWindowQueueCurrentChoice(BCM_SUPPORT_MSG_ANALYZE_CANCEL_YES_NO_KIND1);
                    break;
                }
                break;
            default:
                K_ASSERT(0, 0x1246);
                break;
            }
            work->supportSubState = 3;
        }
        else
        {
            bseRequestSelection(1);
            work->supportSubState = 1;
        }
        break;
    case BCM_SUPPORT_REQUEST_HELP:
        if (work->flags & BCM_FLAG_HELP_BLOCKED)
        {
            switch (work->requestHelpBlockedReason)
            {
            case 1:
                btlSoundStopRecord();
                btlSoundArmRecordRequest(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_HELP_TOO_FAR);
                break;
            case 2:
                btlSoundStopRecord();
                btlSoundArmRecordRequest(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_HELP_IN_BATTLE);
                break;
            case 3:
                btlSoundStopRecord();
                btlSoundArmRecordRequest(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_HELP_UNCONSCIOUS);
                break;
            default:
                K_ASSERT(0, 0x126e);
                break;
            }
            bcmCloseSupportList();
        }
        else if (work->flags & BCM_FLAG_HELP_REQUESTED)
        {
            btlSoundStopRecord();
            nmMesWindowOpenCurrent(bpResGetSupportMessage());
            switch (bpMiscGetSupportKind())
            {
            case 0:
                nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_HELP_CANCEL_ASK);
                nmMesWindowQueueCurrentChoice(BCM_SUPPORT_MSG_HELP_CANCEL_YES_NO);
                break;
            case 1:
                nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_CALL_CANCEL_ASK);
                nmMesWindowQueueCurrentChoice(BCM_SUPPORT_MSG_CALL_CANCEL_YES_NO);
                break;
            default:
                K_ASSERT(0, 0x1288);
                break;
            }
            work->supportSubState = 5;
        }
        else
        {
            btlSoundStopRecord();
            btlSoundArmRecordRequest(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_REQUEST_HELP);
            work->flags |= BCM_FLAG_HELP_REQUESTED;
            bcmCloseSupportList();
        }
        break;
    case BCM_SUPPORT_ROW_2:
        if (work->flags & BCM_FLAG_ORACLE_USED)
        {
            btlSoundStopRecord();
            btlSoundArmRecordRequest(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_ORACLE_UNAVAILABLE);
            bcmCloseSupportList();
        }
        else if (work->flags & BCM_FLAG_ORACLE_REQUESTED)
        {
            btlSoundStopRecord();
            nmMesWindowOpenCurrent(bpResGetSupportMessage());
            switch (bpMiscGetSupportKind())
            {
            case 1:
                nmMesWindowRequestCurrentMessage(BCM_SUPPORT_MSG_ORACLE_CANCEL_ASK);
                nmMesWindowQueueCurrentChoice(BCM_SUPPORT_MSG_ORACLE_CANCEL_YES_NO);
                break;
            default:
            case 0:
                K_ASSERT(0, 0x12b3);
                break;
            }
            work->supportSubState = 7;
        }
        else
        {
            btlSoundStopRecord();
            btlSoundArmRecordRequest(BTLSOUND_EVENT_DIRECT_RECORD, BTLSOUND_RECORD_ORACLE_REQUEST);
            work->flags |= BCM_FLAG_ORACLE_REQUESTED;
            bcmCloseSupportList();
        }
        break;
    }
    datSetAuxData(DATAUX_BATTLE_COMMAND_MEMORY_SUPPORT, *typeEntry);
}

// FUN_002078A0
void bcmStartFusionSpellMessage(void)
{
    const DatCalcRecipeRow* recipe;
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    recipe = datCalcGetAvailableFusionSpell();
    K_ASSERT(recipe != NULL, 0x12d0);
    bpeStartFusionSpellMessage(recipe->result, recipe->first, recipe->second);
    work->state = BCM_STATE_FUSION_SPELL_MESSAGE;
}

// FUN_00207930
u32 bcmIsItemUsable(u32 id)
{
    return datGetSkillIconIndex((u32)id) != 0xc;
}

#pragma push
/* measured: the canonical u32 input lets CSE share one mask (nd 12).
 * Retail masks each argument separately at 00207970 and 002079A0 (nd 0 with CSE off). */
#pragma opt_common_subs off
// FUN_00207960
u32 bcmGetSkillIconIndex(u32 id)
{
    u32 status;
    u32 valid;

    status = datGetSkillIconIndex(id);
    valid = (status ^ 0xc) != 0;
    K_ASSERT(valid, 0x12f2);
    return datGetSkillIconIndex(id);
}
#pragma pop



// FUN_002079C0
void bcmDisableAttackCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->panelFlags |= BCM_DISABLE_ATTACK;
}

// FUN_00207a10
void bcmDisableSkillCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->panelFlags |= BCM_DISABLE_SKILL;
}

// FUN_00207A60
void bcmDisableItemCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->panelFlags |= BCM_DISABLE_ITEM;
}

// FUN_00207AB0
void bcmDisablePersonaCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->panelFlags |= BCM_DISABLE_PERSONA;
}

// FUN_00207B00
void bcmDisableEscapeCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->panelFlags |= BCM_DISABLE_ESCAPE;
}

// FUN_00207B50
void bcmDisableWaitCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->panelFlags |= BCM_DISABLE_WAIT;
}

// FUN_00207BA0
void bcmDisableOperationCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->panelFlags |= BCM_DISABLE_OPERATION;
}

/* Enable the Attack command of the wheel (panelFlags bit 0x1 cleared).
 * BcmWork.panelFlags &= ~0x1. */
// FUN_00207bf0
void bcmEnableAttackCommand(void)
{
    K_ASSERT(gBcmWork != NULL, 0x164);
    gBcmWork->panelFlags &= ~1;
}










 







/* Shared command work is owned by bcm_main.c. */




// FUN_00207C40
void bcmEnableSkillCommand(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->panelFlags &= ~2u;
}

// FUN_00207C90
void bcmEnableItemCommand(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->panelFlags &= ~4u;
}

// FUN_00207CE0
void bcmEnablePersonaCommand(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->panelFlags &= ~8u;
}

// FUN_00207D30
void bcmEnableEscapeCommand(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->panelFlags &= ~0x10u;
}

// FUN_00207D80
void bcmEnableWaitCommand(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->panelFlags &= ~0x20u;
}

// FUN_00207DD0
void bcmEnableOperationCommand(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->panelFlags &= ~0x40u;
}

/* Start the Tactics tutorial of the current Tartarus tutorial fight: the encounter id
 * (BTLENCOUNT_TARTARUS_TUTORIAL_1..4) selects tutorial mode 0..3 for bpTutStart, the party panels are slid out
 * (bppMainHideForCommand) and the menu state becomes 10 (tutorial running: bcmUpdate waits for bpTutIsActive). */
// FUN_00207e20
void bcmStartTacticsTutorial(void)
{
    BcmWork* work;
    s32 mode;
    u32 state;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    state = btlGetEncountId();
    switch (state) {
    case BTLENCOUNT_TARTARUS_TUTORIAL_1:
        mode = 0;
        break;
    case BTLENCOUNT_TARTARUS_TUTORIAL_2:
        mode = 1;
        break;
    case BTLENCOUNT_TARTARUS_TUTORIAL_3:
        mode = 2;
        break;
    case BTLENCOUNT_TARTARUS_TUTORIAL_4:
        mode = 3;
        break;
    default:
        K_ASSERT(0, 0x1365);
        break;
    }
    bpTutStart(mode);
    bppMainHideForCommand();
    work->state = BCM_STATE_TACTICS_TUTORIAL;
}

// FUN_00207f10
void bcmStartBasicTutorial(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    bpTutaStart();
    bppMainHideForCommand();
    work->state = BCM_STATE_BASIC_TUTORIAL;
}

// FUN_00207F70
u32 bcmIsAllOutAttackRequested(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    return work->flags & BCM_FLAG_ALL_OUT_REQUESTED;
}

// FUN_00207FC0
u32 bcmIsWaitRequested(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    return work->flags & BCM_FLAG_WAIT_REQUESTED;
}

// FUN_00208010
u32 bcmIsFusionSpellMessagePending(void)
{
    const DatCalcRecipeRow* recipe;

    recipe = datCalcGetAvailableFusionSpell();
    if (recipe != NULL) {
        return bpeIsFusionSpellMessagePending(recipe->result);
    }
    return 0;
}

/* True when the current encounter is one of the four Tartarus tutorial fights and its 'seen' flag
 * (FLG_BATTLE_TUTORIAL_1..4_SEEN) is still clear.
 * bcmBeginCommandInput stores the result as bit 2 of tutorialFlags. */
// FUN_00208050
u32 bcmIsTacticsTutorialPending(void)
{
    u32 mode;

    mode = btlGetEncountId();
    switch (mode) {
    case BTLENCOUNT_TARTARUS_TUTORIAL_1:
        if (datGetFlag(FLG_BATTLE_TUTORIAL_1_SEEN) == 0) {
            return 1;
        }
        break;
    case BTLENCOUNT_TARTARUS_TUTORIAL_2:
        if (datGetFlag(FLG_BATTLE_TUTORIAL_2_SEEN) == 0) {
            return 1;
        }
        break;
    case BTLENCOUNT_TARTARUS_TUTORIAL_3:
        if (datGetFlag(FLG_BATTLE_TUTORIAL_3_SEEN) == 0) {
            return 1;
        }
        break;
    case BTLENCOUNT_TARTARUS_TUTORIAL_4:
        if (datGetFlag(FLG_BATTLE_TUTORIAL_4_SEEN) == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* True when the basic battle tutorial may open: party member 3 (9 in The Answer) is in the party
 * (bpMiscHasPartyMember), flag 0xdf is clear (The Journey), FLG_BATTLE_TUTORIAL_BASIC_SEEN is clear, the battle is
 * not flagged 0x200000 and Aigis (Shinjiro/Metis in The Answer) has none of the listed ailments.
 * bcmBeginCommandInput stores the result as bit 4 of tutorialFlags. */
// FUN_00208130
u32 bcmCanStartBasicTutorial(void)
{
    u64 status;

    if (datGetScenarioMode() == 0) {
        if (bpMiscHasPartyMember(3) == 0) {
            return 0;
        }
    } else {
        if (bpMiscHasPartyMember(9) == 0) {
            return 0;
        }
    }
    if (datGetScenarioMode() == 0 && datGetFlag(0xdf) != 0) {
        return 0;
    }
    if (datGetFlag(FLG_BATTLE_TUTORIAL_BASIC_SEEN) != 0) {
        return 0;
    }
    if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0) {
        return 0;
    }
    if (datGetScenarioMode() != 0) {
        status = (u64)(datGetBadStatusNoDown(PC_SHINJIRO_OR_METIS) & UNIT_BADSTATUS_STATUS_MASK);
    } else {
        status = (u64)(datGetBadStatusNoDown(PC_AIGIS) & UNIT_BADSTATUS_STATUS_MASK);
    }
    if (status == 1 || status == UNIT_BADSTATUS_DISTRESS || status == UNIT_BADSTATUS_DIZZY || status == UNIT_BADSTATUS_FEAR ||
        status == UNIT_BADSTATUS_RAGE || status == UNIT_BADSTATUS_FREEZE || status == UNIT_BADSTATUS_SHOCK ||
        status == UNIT_BADSTATUS_DEAD || status == UNIT_BADSTATUS_DOWN) {
        return 0;
    }
    return 1;
}

// FUN_002082c0
void bcmStoreOwnedResource(FrFontLineLayout* value)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((~work->flags & BCM_FLAG_OWNED_RESOURCE) != 0, 0x13e6);
    work->ownedLayout = value;
    work->panel.ownedLayout = value;
    work->flags |= BCM_FLAG_OWNED_RESOURCE;
}

// FUN_00208360
void bcmDestroyOwnedResource(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((work->flags & BCM_FLAG_OWNED_RESOURCE) != 0, 0x13f1);
    bcmDestroyOwnedResourceImpl();
}

// FUN_002083d0
void bcmDestroyOwnedResourceImpl(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    K_ASSERT((work->flags & BCM_FLAG_OWNED_RESOURCE) != 0, 0x13f9);
    frFontListReleaseWhenFaded(work->ownedLayout);
    work->flags &= ~BCM_FLAG_OWNED_RESOURCE;
}

/* Close the open list when its panel transition ends: states 1 and 2 (skill, item list) also queue the list's
 * teardown in pendingDestroy (bit 1 / 2), states 3 and 4 (persona, operation list) only close the panel; sound 4 and
 * state 0 (the wheel).
 * Any other state asserts. */
// FUN_00208460
void bcmFinishPanelTransition(void)
{
    BcmWork* work;
    s32 state;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    state = work->state;
    switch (state) {
    case BCM_STATE_SKILL_LIST:
        work->pendingDestroy |= BCM_DESTROY_SKILL_LIST;
        bcmPanelCloseList();
        break;
    case BCM_STATE_ITEM_LIST:
        work->pendingDestroy |= BCM_DESTROY_COMMAND_RESOURCES;
        bcmPanelCloseList();
        break;
    case BCM_STATE_PERSONA_LIST:
        bcmPanelCloseList();
        break;
    case BCM_STATE_OPERATION_LIST:
        bcmPanelCloseList();
        break;
    default:
        K_ASSERT(0, 0x1414);
        break;
    }
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CLOSE);
    work->state = BCM_STATE_WHEEL;
}

// Enable cursor sounds, clear the eight navigation cues and set pan 5 on sounds 2, 3, 6 and 7.
// FUN_00208570
void bcmInitCommandPanelEntries(BpListWork* panel)
{
    s32 i;
    BpListSound* entry;

    panel->flags |= BPLIST_FLAG_SOUND;
    for (i = 0; i < 8; i++) {
        entry = &panel->sounds[i];
        entry->bank = 0;
        entry->cue = 0;
        entry->variant = 0;
    }
    panel->sounds[0].pan = 0;
    panel->sounds[1].pan = 0;
    panel->sounds[2].pan = 5;
    panel->sounds[3].pan = 5;
    panel->sounds[5].pan = 0;
    panel->sounds[4].pan = 0;
    panel->sounds[7].pan = 5;
    panel->sounds[6].pan = 5;
}

// Provisional name: 'Request' vs 'Hold' is wording only: bcmUpdate ORs bits 0x08000000 and 0x10000000 identically (panelFadeFrame counts down while either is set); they differ only in who sets them (this one: order-view suspend and the Assign Target selection)
// FUN_002085E0
void bcmSetPanelFadeOutRequest(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->flags |= BCM_FLAG_PANEL_FADE_OUT_REQUEST;
}

// Provisional name: same as bcmSetPanelFadeOutRequest: 'Request' vs 'Hold' split of the two fade-out bits is wording
// FUN_00208630
void bcmClearPanelFadeOutRequest(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->flags &= ~BCM_FLAG_PANEL_FADE_OUT_REQUEST;
}

// Provisional name: 'Hold' vs 'Request': bcmUpdate counts both bits the same; this bit is set by the battle target selection and the Analyze flows
// FUN_00208680
void bcmSetPanelFadeOutHold(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->flags |= BCM_FLAG_PANEL_FADE_OUT_HOLD;
}

// Provisional name: same as bcmSetPanelFadeOutHold
// FUN_002086D0
void bcmClearPanelFadeOutHold(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    work->flags &= ~BCM_FLAG_PANEL_FADE_OUT_HOLD;
}

// FUN_00208720
u32 bcmIsCommandInputReady(void)
{
    BcmWork* work;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    if (work->state == BCM_STATE_WHEEL && (~work->flags & BCM_FLAG_COMMAND_DECIDED) != 0) {
        return 1;
    }
    return 0;
}

/* Removing the schedule pragma below loses FUN_00208790 (MATCH nd0 -> MISMATCH nd117) - measured W161. */
#pragma push
#pragma optimization_level 3
#pragma schedule off
/* For an All Members tactic, pick a random member row and request that unit's voice. Include locked rows in the
 * draw. The list must contain one to four members. */
// FUN_00208790
void bcmPlayRandomPartyVoice(void)
{
    u32 ids[4];
    s32 count;
    s32 i;
    s32 total;
    BcmWork* work;
    BcmActionEntry* entry;

    K_ASSERT(gBcmWork != NULL, 0x164);
    work = gBcmWork;
    count = 0;
    i = 0;
    total = work->operationTotal;
    while (i < total) {
        entry = &work->operationRows[i];
        switch (entry->type) {
        case BCM_ROW_MEMBER:
            ids[count++] = (u16)entry->id;
            break;
        }
        i++;
    }
    bcmPlayPartyVoiceForUnit((u16)ids[RpRandom() % count]);
}
#pragma pop

/* Play the confirmation voice line of a party member.
 * Returns when the unit has a status of mask 0x80371 (datGetBadStatusNoDown), else per party id plays voice
 * btlVoicePlayActionVoice(id) choosing between two voice ids by btlSupportIsCharEventFlagSet. */
// Provisional name: runev2 tactics route (sup-tactics-wn1n): inside a tactic confirmation bcmPlayPartyVoiceForUnit(5,0,5,2) calls btlVoicePlayActionVoice(0x1a1) and returns 0xf01, so the call site is witnessed; what voice line 0x1a1 says (a confirmation line) and the 18 other ids were not decoded
// FUN_00208860
void bcmPlayPartyVoiceForUnit(u32 unitId)
{
    u32 status;
    u32 id;

    status = datGetBadStatusNoDown((s16)unitId);
    if ((status & 0x80371) != 0) {
        return;
    }
    id = unitId & 0xffff;
    switch (id) {
    case 0:
    case 1:
        break;
    case PC_YUKARI:
        if (btlSupportIsCharEventFlagSet(unitId) == 0) {
            btlVoicePlayActionVoice(0xa2);
        } else {
            btlVoicePlayActionVoice(0xa3);
        }
        break;
    case PC_AIGIS:
        if (btlSupportIsCharEventFlagSet(unitId) == 0) {
            btlVoicePlayActionVoice(0xf3);
        } else {
            btlVoicePlayActionVoice(0xf4);
        }
        break;
    case PC_MITSURU:
        if (btlSupportIsCharEventFlagSet(unitId) == 0) {
            btlVoicePlayActionVoice(0x158);
        } else {
            btlVoicePlayActionVoice(0x159);
        }
        break;
    case PC_JUNPEI:
        if (btlSupportIsCharEventFlagSet(unitId) == 0) {
            btlVoicePlayActionVoice(0x1a1);
        } else {
            btlVoicePlayActionVoice(0x1a2);
        }
        break;
    case PC_FUUKA:
        K_ASSERT(0, 0x149a);
        break;
    case PC_AKIHIKO:
        if (btlSupportIsCharEventFlagSet(unitId) == 0) {
            btlVoicePlayActionVoice(0x1ea);
        } else {
            btlVoicePlayActionVoice(0x1eb);
        }
        break;
    case PC_KEN:
        if (btlSupportIsCharEventFlagSet(unitId) == 0) {
            btlVoicePlayActionVoice(0x233);
        } else {
            btlVoicePlayActionVoice(0x234);
        }
        break;
    case PC_SHINJIRO_OR_METIS:
        if (datGetScenarioMode() == 0) {
            btlVoicePlayActionVoice(0x279);
        } else {
            btlVoicePlayActionVoice(0x46b);
        }
        break;
    case PC_KOROMARU:
        if (btlSupportIsCharEventFlagSet(unitId) == 0) {
            btlVoicePlayActionVoice(0x2bd);
        } else {
            btlVoicePlayActionVoice(0x2be);
        }
        break;
    default:
        break;
    }
}
