#include "Main/Battle/Cmd/bp_rush.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Cmd/bp_dialog.h"
#include "nmCmdList.h"
#include "Main/Battle/Panel/bp_root.h"
#include "include_asm.h"
#include "Battle/battle.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Cmd/bcm_main.h"
#include "Main/Battle/Cmd/bpc_main.h"
#include "Main/Battle/Cmd/bsa_queries.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "Main/Battle/Cmd/bpm_main.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
#include "Main/Battle/Cmd/bpd_main.h"
#include "Main/Battle/Panel/bp_persona.h"
#include "Main/OpEd/bp_select.h"
#include "Main/Battle/Panel/baus_main.h"
#include "Main/Social/gc_res.h"
#include "Main/Battle/Cmd/bse_main.h"
#include "Main/Social/bi_main.h"
#include "Main/Battle/Cmd/bpm_main.h"
#include "Main/Battle/Cmd/bpe_main.h"
#include "Main/Battle/Cmd/bai_main.h"
#include "Main/Battle/Cmd/bp_tut.h"
#include "Main/Battle/Cmd/bp_tuta.h"
#include "Main/Battle/Cmd/bpo_main.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Battle/btlUnit.h"
#include "Main/Battle/Cmd/bcm_ids.h"
#include "Main/Battle/Panel/bp_rootIds.h"
#include "GameIds/btlCommandIds.h"
#include "pcId.h"

void FUN_00215770();
void bpResShutdown();
void bsaMainBeginAnalyze();
void bpmShowMessage();
void basClearAnalyzePending(void); // bas_main.c
void baiMainBegin(s32 mode);
u32 baiMainIsActive(void);
u32 biGetUnitScreenPos();
void bpoStartTurnPopup(s32 mode);
void bppMainUpdate(void);
u32 baiMainIsActive(void);
void bausUpdate(void);
void biMainUpdate(void);
void bausDraw(void);
void bpcDrawEntries(void);
void biSlotSetFirstValue(void* work, u32 value);
void biSlotSetSecondValue(void* work, u32 value);
void func_002453d0(s32 skillId);
u32 bcmIsAllOutAttackRequested(void);
u32 bcmIsWaitRequested(void);
void bpSelectSetPosition();










u32 bcmGetSelectedCommand(void);
u16 bcmGetSelectedSkillId(void);
u16 bcmGetSelectedItemId(void);
u16 bcmGetSelectedPersonaId(void);

void datSetAiTactic(s16 pcId, s16 aiTacticId);
const char* datGetItemName(s16 id, s16 rank);

void bcmBeginCommandInput(void);
void bcmEndCommandInput(void);
u32 bpResIsLoading(void);
void bpResUpdate(void);
void bpResNoOp(void);
void baiMainUpdate(void);
void bpdLoadSlots(void);
void bpTutUpdate(void);
void bpTutaUpdate(void);
u32 bcmIsCommandDecided(void);
void bcmLockCommandInput(void);
void bpoUpdate(void);
void bpeUpdate(void);
u32 bpeIsActive(void);
void bpmUpdateLayout(void);
void bpDialogUpdate(void);
void bpPersonaUpdate(void);
u32 bpmIsActive(void);
void bcmUpdate(void);

static KwlnTask* sBtlPanelTask; // 007ce2e4

void* bpRootUpdateBattlePanelTask(KwlnTask* task);
void* bpRootUpdateBattlePanelDrawTask(KwlnTask* task);
void bcmInit(void* work);
void biMainInit(void* work);
void bpDialogInit(void* work);
void FUN_00266eb0(void* work);
void bpSelectInit(void* work);
void bppMainEnable(void);
void bpRushSetup(void);
void bpRootDestroyTask(KwlnTask* btlPanelTask);
/* Creates the 'battle panel' task (priority 10) and its 'battle panel draw' child (0x106f) around one BpRootWork
 * (0x35030 bytes).
 * Initialises every battle UI module in order: baus, bcm, bpp (party panels), bsa (analysis), bse, bp_res, bi, bpc
 * (target cursor), bpm (action banner), bpe (tutorial message), bas, bai (intro effect), bp_tut, bp_tuta, bpo (turn
 * popup), bpd (down markers), the yes/no dialog, bp_rush and the persona/end screens. */
// FUN_001fd630
KwlnTask* bpRootCreateTasks(KwlnTask* parent)
{
    KwlnTask* task;
    BpRootWork* workData;
    KwlnTask* drawTask;

    workData = RwMalloc(sizeof(*workData), 0x40000);
    workData->flags = 0;
    workData->unused0004 = 0;
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "battle panel",
                                          bpRootUpdateBattlePanelTask, bpRootDestroyTask,
                                          workData);
    drawTask = kwlnTaskInitEx("battle panel draw", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, 1, 2,
                              bpRootUpdateBattlePanelDrawTask, NULL, workData);
    workData->drawTask = drawTask;
    kwlnTaskAddChild(task, drawTask);
    sBtlPanelTask = task;
    bausInit(workData->autoSupport);
    bcmInit(workData->command);
    bppMainInit(&workData->partyPanels);
    bsaMainInit(&workData->analyze);
    bseInit(&workData->selection);
    bpResInit(&workData->resources);
    biMainInit(workData->information);
    bpcInit(&workData->targetCursor);
    bpmInit(&workData->actionBanner);
    bpeInit(&workData->tutorialMessage);
    basInit(&workData->basWork);
    baiMainInit(&workData->introEffect);
    bpTutInit(&workData->tutWork);
    bpTutaInit(&workData->tutaWork);
    bpoInit(&workData->turnPopup);
    bpdInit(&workData->downMarkers);
    bpDialogInit(&workData->dialog);
    bpRushInit(&workData->rush);
    FUN_00266eb0(workData->persona);
    bpSelectInit(workData->endScreen);
    bppMainEnable();
    bpRushSetup();
    return task;
}

/* Per-flip update of the battle panel: runs the resource loader, intro effect and rush update, waits for the panel
 * archive (flag 0x400), then updates analysis, tutorial, the command menu (bcmUpdate while flags & 4, latching the
 * decision into flag 8) and the other panels.
 * Returns early while the battle script holds the panels hidden (gBtl flags 0x80 without 0x800). */
// FUN_001FD890
void* bpRootUpdateBattlePanelTask(KwlnTask* task)
{
    BpRootWork* work;
    u32 battleFlags;

    work = task->workData;
    bpResUpdate();
    baiMainUpdate();
    bpRushUpdate();
    if (work->flags & BP_ROOT_FLAG_LOADING_RESOURCES) {
        if (bpResIsLoading() == 0) {
            bpdLoadSlots();
            work->flags &= ~0x400;
        } else {
            return NULL;
        }
    }
    battleFlags = gBtl->flags;
    if ((battleFlags & 0x80) && !(battleFlags & 0x800)) {
        return NULL;
    }
    bsaMainUpdate(&work->analyze);
    bpTutUpdate();
    bpTutaUpdate();
    if (work->flags & BP_ROOT_FLAG_COMMAND_INPUT) {
        bcmUpdate();
        if ((bcmIsCommandDecided() != 0) && (~work->flags & BP_ROOT_FLAG_COMMAND_DECIDED)) {
            bcmLockCommandInput();
            work->flags |= BP_ROOT_FLAG_COMMAND_DECIDED;
        }
    }
    bppMainUpdate();
    if ((work->flags & 0x8000) && (baiMainIsActive() == 0)) {
        bpResNoOp();
        work->flags &= ~0x8000;
    }
    bpoUpdate();
    bpeUpdate();
    if ((work->flags & BP_ROOT_FLAG_FUSION_SPELL_MESSAGE) && (bpeIsActive() == 0)) {
        work->flags &= ~0x1000;
    }
    bpmUpdateLayout();
    bpcUpdate();
    bpDialogUpdate();
    bpPersonaUpdate();
    bpSelectUpdate();
    if ((work->flags & BP_ROOT_FLAG_TARGET_SELECTION) && (bpmIsActive() == 0) && (work->flags & BP_ROOT_FLAG_BIT_17)) {
        bpcClearFlag80();
        work->flags &= ~BP_ROOT_FLAG_BIT_17;
    }
    return NULL;
}


/* Draw task of the battle panel: calls the draw function of each module (analysis, down markers, baus rows, intro
 * effect, the command wheel while active and not decided, party panels, target cursor, action banner, turn popup,
 * dialog, rush prompt).
 * Returns early under the same hidden condition as the update task. */
// FUN_001FDAC0
void* bpRootUpdateBattlePanelDrawTask(KwlnTask* task)
{
    BpRootWork* work;
    Battle* misc;
    u32 flags;

    work = (BpRootWork*)task->workData;
    misc = (Battle*)gBtl;
    if ((misc->flags & BTL_FLAG_ENDING) && !(misc->flags & 0x800))
    {
        return NULL;
    }
    bsaMainDraw(&work->analyze);
    bpdUpdate();
    bausUpdate();
    biMainUpdate();
    baiMainDraw();
    bausDraw();
    bpdDraw();
    flags = work->flags;
    if ((flags & BP_ROOT_FLAG_COMMAND_INPUT) && ((~flags & 0x20) != 0))
    {
        bcmDraw();
    }
    bppMainDraw();
    if ((~work->flags & 0x40000) != 0)
    {
        bpcDrawEntries();
    }
    biMainDraw();
    bpmDraw();
    bpoDraw();
    bpDialogDraw();
    bpRushDraw();
    bpSelectDraw();
    return NULL;
}

// FUN_001fdbe0
void bpRootDestroyTask(KwlnTask* btlPanelTask)
{
    bpRootDestroy(btlPanelTask);
}

/* Shuts down every battle UI module in reverse order, frees the resource and analysis works and the BpRootWork and
 * clears sBtlPanelTask.
 * Asserts that the panel archive load (flag 0x400) is not pending. */
// FUN_001fdc00
void bpRootDestroy(KwlnTask* btlPanelTask)
{
    u32* workData;

    workData = (u32*)btlPanelTask->workData;
    K_ASSERT((~*workData & 0x400) != 0, 0x182);
    bpPersonaShutdown();
    bpRushShutdown();
    bpDialogShutdown();
    bpdShutdown();
    bpoShutdown();
    bpmShutdown();
    bpTutShutdown();
    bseShutdown();
    basShutdown();
    bpeShutdown();
    bpcShutdown();
    biMainShutdown();
    bausShutdown();
    bcmDestroy();
    bppMainShutdown();
    FUN_00215770(workData + 0x466c);
    bpResShutdown(workData + 0x7023);
    bpSelectShutdown();
    sBtlPanelTask = NULL;
    RwFree(btlPanelTask->workData);
}


// Provisional name: forwards to bppMainCreateEntries: 'party panel' is the bpp unit's own word, the HP/SP panel reading comes from that callee
// FUN_001fdd20
void bpRootCreatePartyPanels(void)
{
    bppMainCreateEntries();
}


// Provisional name: forwards to bppMain0020f570; the callers (dead / exit / summon / turn timers) show party composition and status changes, 'Rebuild' = destroy + create + restore detail comes from the callee
// FUN_001fdd40
void bpRootRebuildPartyPanels(void)
{
    bppMainRebuildEntries();
}


// FUN_001fdd60
void bpRootBeginCommandInput(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    bcmBeginCommandInput();
    *flags |= BP_ROOT_FLAG_COMMAND_INPUT;
}


// FUN_001FDDA0
void bpRootEndCommandInput(void)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    bcmEndCommandInput();
    work->flags &= ~BP_ROOT_FLAG_COMMAND_INPUT;
    work->flags &= ~BP_ROOT_FLAG_COMMAND_DECIDED;
}


/* True when the command input has a result for bpRootGetCommandResult to hand out.
 * Needs flags & 4 (command input active): returns 1 while a selection request (flag 0x200) or an analyze request
 * (flag 0x2000) is pending, else flags & 8 (the command was decided). */
// FUN_001FDDF0
u32 bpRootHasCommandResult(void)
{
    u32 flags;

    flags = ((BpRootWork*)sBtlPanelTask->workData)->flags;
    if (flags & BP_ROOT_FLAG_COMMAND_INPUT)
    {
        if (flags & BP_ROOT_FLAG_SELECTION_REQUESTED)
        {
            K_ASSERT(~flags & BP_ROOT_FLAG_COMMAND_DECIDED, 0x1c4);
            return 1;
        }
        if (flags & 0x2000)
        {
            K_ASSERT(~flags & BP_ROOT_FLAG_COMMAND_DECIDED, 0x1c9);
            return 1;
        }
        return flags & BP_ROOT_FLAG_COMMAND_DECIDED;
    }
    K_ASSERT(0, 0x1d3);
    return 0;
}


// FUN_001fdec0
void bpRootCancelCommandDecision(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    bcmUnlockCommandInput();
    bcmCancelConfirmedCommand();
    *flags &= ~BP_ROOT_FLAG_COMMAND_DECIDED;
}

/* Fill a BpRootCommandResult with the player's decision (asserts BpRootWork.flags bit 4, command input active): state
 * 10 (BTL_COMMAND_ANALYZE) + analyzeUnitId when flag 0x2000 (analysis requested), state 4 (BTL_COMMAND_TACTICS, a
 * selection request) + the selection mode (0: value1 0, 1: value1 0x144) when flag 0x200, state 13 (BTL_COMMAND_RUSH)
 * for the Triangle all-out request (bcmIsAllOutAttackRequested), state 7 (BTL_COMMAND_WAIT) for the Square wait
 * request (bcmIsWaitRequested), otherwise by the wheel command: 1 attack, 2 skill (value1 = skill id), 3 item (value0
 * = item id), 5 persona changed (value2 = persona id), 6 escape, 7 wait.
 * r2: flags 0x200 set at the Analyze press of the support run (flip 1979); the all-out request at hallout 3196, the
 * wait request at hsquare 1904. */
// FUN_001FDF10
void bpRootGetCommandResult(void* out)
{
    BpRootCommandResult* result;
    BpRootWork* work;
    u32 mode;
    u16 value;

    result = (BpRootCommandResult*)out;
    work = (BpRootWork*)sBtlPanelTask->workData;
    K_ASSERT((work->flags & BP_ROOT_FLAG_COMMAND_INPUT) != 0, 0x1e9);
    result->flags = 0;
    if (work->flags & BP_ROOT_FLAG_ANALYZE_REQUESTED)
    {
        result->state = BTL_COMMAND_ANALYZE;
        result->unitId = work->analyzeUnitId;
        return;
    }
    if (work->flags & BP_ROOT_FLAG_SELECTION_REQUESTED)
    {
        result->state = BTL_COMMAND_TACTICS;
        mode = work->selectionMode;
        switch (mode)
        {
        case 0:
            result->flags |= 1;
            result->value1 = 0;
            return;
        case 1:
            result->flags |= 2;
            result->value1 = 0x144;
            return;
        default:
            K_ASSERT(0, 0x200);
            break;
        }
        return;
    }
    if (bcmIsAllOutAttackRequested())
    {
        result->state = BTL_COMMAND_RUSH;
        return;
    }
    if (bcmIsWaitRequested())
    {
        result->state = BTL_COMMAND_WAIT;
        return;
    }
    mode = bcmGetSelectedCommand();
    switch (mode)
    {
    case BCM_WHEEL_ATTACK:
        result->state = BTL_COMMAND_ATTACK;
        break;
    case BCM_WHEEL_SKILL:
        result->state = BTL_COMMAND_SKILL;
        value = bcmGetSelectedSkillId();
        result->value1 = value;
        break;
    case BCM_WHEEL_ITEM:
        result->state = BTL_COMMAND_ITEM;
        value = bcmGetSelectedItemId();
        result->value0 = value;
        break;
    case BCM_WHEEL_PERSONA:
        result->state = BTL_COMMAND_PERSONA_CHANGED;
        value = bcmGetSelectedPersonaId();
        result->value2 = value;
        break;
    case BCM_WHEEL_ESCAPE:
        result->state = BTL_COMMAND_ESCAPE;
        break;
    case BCM_WHEEL_WAIT:
        result->state = BTL_COMMAND_WAIT;
        break;
    default:
        K_ASSERT(0, 0x229);
        break;
    }
}


// FUN_001fe120
void bpRootSuspendCommandPanels(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    if (*flags & BP_ROOT_FLAG_COMMAND_INPUT)
    {
        bcmSuspendCommandInput();
        *flags |= 0x40000;
        bppMainHideForCommand();
        bcmSetPanelFadeOutRequest();
    }
    bausBuildRows();
    *flags |= BP_ROOT_FLAG_BIT_04;
}


// FUN_001fe1a0
void bpRootResumeCommandPanels(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    if (*flags & BP_ROOT_FLAG_COMMAND_INPUT)
    {
        bcmResumeCommandInput();
        *flags &= ~0x40000;
        bppMainShowForCommand();
        bcmClearPanelFadeOutRequest();
    }
    bausHide();
    *flags &= ~BP_ROOT_FLAG_BIT_04;
}


// FUN_001FE220
u32 bpRootIsInputReady(void)
{
    BpRootWork* work;
    u32 result;

    work = (BpRootWork*)sBtlPanelTask->workData;
    result = bcmIsCommandInputReady() != 0;
    if (!result)
    {
        result = (work->flags & BP_ROOT_FLAG_TARGET_SELECTION) != 0;
    }
    return result;
}


// Provisional name: never ran; 'Analyze' vs 'Full Analysis' for mode 0/1 of bsaMainBeginAnalyze comes from bcm's support kinds (Mitsuru 0, Fuuka 1)
// FUN_001fe270
void bpRootBeginAnalyze(u32 unitId)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    bppMainHideForAnalyze();
    bcmSetPanelFadeOutHold();
    bsaMainBeginAnalyze(&work->analyze, 0, unitId);
    work->flags |= BP_ROOT_FLAG_ANALYZE_OPEN;
}


// Provisional name: never ran; mode 1 of bsaMainBeginAnalyze = Full Analysis is read from bcm's support kinds (Fuuka) only
// FUN_001fe2e0
void bpRootBeginFullAnalysis(u32 unitId)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    bppMainHideForAnalyze();
    bcmSetPanelFadeOutHold();
    bsaMainBeginAnalyze(&work->analyze, 1, unitId);
    work->flags |= BP_ROOT_FLAG_ANALYZE_OPEN;
}


// Provisional name: never ran; mirror of the Begin pair
// FUN_001fe350
void bpRootEndAnalyze(void)
{
    BpRootWork* work;

    work = sBtlPanelTask->workData;
    bppMainShowForAnalyze();
    bcmClearPanelFadeOutHold();
    bsaMainBeginClose(&work->analyze);
    work->flags &= ~0x100;
}


// FUN_001fe3b0
void bpRootCompleteSelection(u32 arg)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    K_ASSERT(work->flags & BP_ROOT_FLAG_SELECTION_REQUESTED, 0x28c);
    work->flags &= ~BP_ROOT_FLAG_SELECTION_REQUESTED;
    bseCompleteSelection(arg);
}


// Provisional name: never ran; mirror of the HIGH Request/CompleteSelection (asserts flag 0x200, bseCancelSelection)
// FUN_001fe430
void bpRootCancelSelection(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    K_ASSERT(*flags & BP_ROOT_FLAG_SELECTION_REQUESTED, 0x29a);
    *flags &= ~BP_ROOT_FLAG_SELECTION_REQUESTED;
    bseCancelSelection();
}


// FUN_001fe4a0. Battle command menu's analyze request (bas_main.c) was serviced
void bpRootCompleteAnalyze(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    K_ASSERT(*flags & 0x2000, 0x2a8);
    *flags &= ~0x2000;
    basClearAnalyzePending();
}

// FUN_001fe510
void bpRootRequestSelection(u32 mode)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    K_ASSERT(work->flags & BP_ROOT_FLAG_COMMAND_INPUT, 0x2b1);
    work->flags |= BP_ROOT_FLAG_SELECTION_REQUESTED;
    work->selectionMode = mode;
}

// FUN_001fe580. Request the enemy analyze page (from bas_main.c)
void bpRootRequestAnalyze(u32 unitId)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    K_ASSERT(*flags & BP_ROOT_FLAG_COMMAND_INPUT, 0x2ba);
    *flags |= 0x2000;
    flags[4] = unitId;
}


// FUN_001fe5f0
void bpRootRequestResources(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    bpResRequestPanelArchive();
    *flags |= 0x400;
}


// FUN_001fe630
u32 bpRootIsLoadingResources(void)
{
    return ((BpRootWork*)sBtlPanelTask->workData)->flags & BP_ROOT_FLAG_LOADING_RESOURCES;
}


/* Create a popup for a unit from a BpRootEffectDesc (kind, values, level).
 * For the unit of the descriptor (asserts btlUnitFindFromId) creates a popup resource (biMainAllocSlot) with the kind
 * from desc->flags 1/2/4/8, the unit id, up to two values (flags 0x10/0x20), a count/level and finishes it
 * (biSlotFinishInit): the bi_main ... */
// FUN_001FE650
void bpRootCreateUnitHitPopup(BpRootEffectDesc* descriptor)
{
    BpRootEffectDesc* desc;
    void* resource;
    s32 level;

    desc = descriptor;
    K_ASSERT(btlUnitFindFromId(desc->unitId) != NULL, 0x2d5);
    if (biMainHasFreeSlot() == 0)
    {
        return;
    }
    resource = biMainAllocSlot();
    if (desc->flags & BP_EFFECT_CRITICAL) biSlotSetMode(resource, 0);
    else if (desc->flags & BP_EFFECT_WEAK) biSlotSetMode(resource, 1);
    else if (desc->flags & 4) biSlotSetMode(resource, 3);
    else if (desc->flags & 8) biSlotSetMode(resource, 2);
    biSlotSetUnit(resource, desc->unitId);
    if (desc->flags & BP_EFFECT_HP_DELTA) biSlotSetFirstValue(resource, desc->value0);
    if (desc->flags & BP_EFFECT_SP_DELTA) biSlotSetSecondValue(resource, desc->value1);
    if (desc->flags & BP_EFFECT_DOWN_GLYPH) biSlotEnableGlyphOverlay(resource);
    level = desc->level;
    if (level > 1)
    {
        biSlotSetMultiHitTiming(resource, desc->countArg, level);
    }
    biSlotFinishInit(resource);
}


// FUN_001fe7f0
void bpRootAddSelectedUnit(u32 unitId)
{
    bpcAddSelectedUnit(unitId);
}


/* Start the target display for a skill id (-1 for the normal attack).
 * bpcSetSkillId(id) (id -1 -> 0), bpcStartSelection(mode 1 for -1 / 0 otherwise), flags |= 0x10000 (target selection
 * active), and the panel fade hold for skills 0x14f/0x144. */
// FUN_001FE810
void bpRootBeginTargetSelection(s32 id)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    if (id == -1)
    {
        func_002453d0(0);
        bpcStartSelection(1);
        work->flags |= BP_ROOT_FLAG_TARGET_SELECTION;
    }
    else
    {
        func_002453d0((u16)id);
        bpcStartSelection(0);
        work->flags |= BP_ROOT_FLAG_TARGET_SELECTION;
    }
    if (id == 0x14f || id == 0x144)
    {
        bcmSetPanelFadeOutHold();
    }
}


// FUN_001fe8d0
void bpRootConfirmTargetSelection(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    bpcConfirmSelection();
    bcmClearPanelFadeOutHold();
    *flags &= ~BP_ROOT_FLAG_TARGET_SELECTION;
}


// FUN_001fe920
void bpRootCancelTargetSelection(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    bpcCancelSelection();
    bcmClearPanelFadeOutHold();
    *flags &= ~BP_ROOT_FLAG_TARGET_SELECTION;
}


// FUN_001fe970
void bpRootSelectTargetUnit(u32 unitId)
{
    bpcSelectUnit(unitId);
}


// FUN_001fe990
u32 bpRootGetSelectedTargetUnitId(void)
{
    return bpcGetSelectedUnitId();
}


// FUN_001fe9b0
void bpRootShowActionNameBanner(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    bpmShowMessage();
    if (*flags & BP_ROOT_FLAG_TARGET_SELECTION)
    {
        bpcSetFlag80();
        *flags |= BP_ROOT_FLAG_BIT_17;
    }
}


// FUN_001fea10
void bpRootShowActionNameBannerFromArchive(s32 handle, s32 recordIndex)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    bpmShowArchiveMessage(handle, recordIndex);
    if (*flags & BP_ROOT_FLAG_TARGET_SELECTION)
    {
        bpcSetFlag80();
        *flags |= BP_ROOT_FLAG_BIT_17;
    }
}


// Provisional name: forwards to bpmHide (renamed from bpmHide in the same apply): the hide reading rests on that body and on the runtime timing
// FUN_001fea70
void bpRootHideActionNameBanner(void)
{
    bpmHide();
}


// FUN_001fea90
u32 bpRootIsFusionSpellMessagePending(void)
{
    return bcmIsFusionSpellMessagePending();
}


// Provisional name: never ran; same body as bcmStartFusionSpellMessage (a fusion-spell recipe row passed to the bpe message) plus flag 0x1000; the packet 0x002bdcd0 around it is not traced
// FUN_001FEAB0
void bpRootStartFusionSpellMessage(void)
{
    const DatCalcRecipeRow* recipe;
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    recipe = datCalcGetAvailableFusionSpell();
    K_ASSERT(recipe != NULL, 0x371);
    bpeStartFusionSpellMessage(recipe->result, recipe->first, recipe->second);
    work->flags |= BP_ROOT_FLAG_FUSION_SPELL_MESSAGE;
}


// Provisional name: never ran; the flag 0x1000 is cleared when the message window closes (read from its writer) and polled by the packet 0x002bdcd0
// FUN_001feb30
u32 bpRootIsFusionSpellMessageActive(void)
{
    return ((BpRootWork*)sBtlPanelTask->workData)->flags & BP_ROOT_FLAG_FUSION_SPELL_MESSAGE;
}


// FUN_001feb50
s32 bpRootHasUnitHitPopup(u32 unitId)
{
    return biMainHasSlotForUnit(unitId);
}


// Provisional name: never ran; body is bsaMainIsActive(&analyze) (the callee name is the bsa unit's own)
// FUN_001feb70
u32 bpRootIsAnalyzeActive(void)
{
    BpRootWork* work = sBtlPanelTask->workData;
    return bsaMainIsActive(&work->analyze);
}


// Provisional name: never ran; bsaMainIsTransitioning(&analyze) is the callee's own word
// FUN_001febb0
u32 bpRootIsAnalyzeTransitioning(void)
{
    BpRootWork* work = sBtlPanelTask->workData;
    return bsaMainIsTransitioning(&work->analyze);
}


// Provisional name: whether it draws (the effect may only appear in other battle starts - ambush / first-strike - or inside the unit-load fade that the shots miss)
// FUN_001febf0
void bpRootSetIntroMode(s32 mode)
{
    BpRootWork* work;

    work = (BpRootWork*)sBtlPanelTask->workData;
    work->introMode = mode;
    work->flags |= 0x4000;
    bpResSetUnused006c(mode);
}


// Provisional name: what the original function waited for: the callee is a constant 0, so the name states only the returned value
// FUN_001fec30
u32 bpRootReturn0(void)
{
    return bpResReturn0();
}


// Provisional name: whether it draws (the effect may only appear in other battle starts - ambush / first-strike - or inside the unit-load fade that the shots miss)
// FUN_001fec50
void bpRootStartIntroEffect(void)
{
    u32* flags;

    flags = sBtlPanelTask->workData;
    K_ASSERT(*flags & 0x4000, 0x3ac);
    baiMainBegin(flags[0xccc4]);
    *flags |= 0x8000;
}


// Provisional name: which effect it reports (the bai intro effect is not visible in the shots); the effect of forcing 1 is only a timing shift
// FUN_001fecc0
u32 bpRootIsIntroEffectActive(void)
{
    return baiMainIsActive();
}


// FUN_001fece0
void bpRootDisableAttackCommand(void)
{
    bcmDisableAttackCommand();
}


// FUN_001fed00
void bpRootEnableAttackCommand(void)
{
    bcmEnableAttackCommand();
}

// FUN_001fed20
void bpRootDisableSkillCommand(void)
{
    bcmDisableSkillCommand();
}


// FUN_001fed40
void bpRootEnableSkillCommand(void)
{
    bcmEnableSkillCommand();
}


// FUN_001fed60
void bpRootDisableItemCommand(void)
{
    bcmDisableItemCommand();
}


// FUN_001fed80
void bpRootEnableItemCommand(void)
{
    bcmEnableItemCommand();
}


// FUN_001feda0
void bpRootDisablePersonaCommand(void)
{
    bcmDisablePersonaCommand();
}


// FUN_001fedc0
void bpRootEnablePersonaCommand(void)
{
    bcmEnablePersonaCommand();
}


// FUN_001fede0
void bpRootDisableEscapeCommand(void)
{
    bcmDisableEscapeCommand();
}


// FUN_001fee00
void bpRootEnableEscapeCommand(void)
{
    bcmEnableEscapeCommand();
}


// FUN_001fee20
void bpRootDisableWaitCommand(void)
{
    bcmDisableWaitCommand();
}


// FUN_001fee40
void bpRootEnableWaitCommand(void)
{
    bcmEnableWaitCommand();
}

// FUN_001fee60
void bpRootDisableOperationCommand(void)
{
    bcmDisableOperationCommand();
}

// FUN_001fee80
void bpRootEnableOperationCommand(void)
{
    bcmEnableOperationCommand();
}


/* A party member lost hp or sp: flashes that member's panel (bppMainStartDamageFlash). */
// FUN_001feea0
void bpRootStartPanelDamageFlash(s16 pcId)
{
    bppMainStartDamageFlash(pcId);
}


// FUN_001FEEC0
u32 bpRootIsAnyTutorialPending(void)
{
    u32 result;

    result = bcmIsFusionSpellMessagePending() != 0;
    if (!result)
    {
        result = bcmIsTacticsTutorialPending() != 0;
    }
    if (!result)
    {
        result = bcmCanStartBasicTutorial() != 0;
    }
    return result;
}


// FUN_001fef10
u32 bpRootGetUnitHudScreenPosition(u32 unitId, RwV2d* screenPosition)
{
    return biGetUnitScreenPos(unitId, screenPosition);
}


// FUN_001fef30
void bpRootStartTurnPopup(s32 mode)
{
    bpoStartTurnPopup(mode);
}

/* Show the down-status markers during command and target selection.
 * Forwards to bpdEnable (sets the enable flag 1 of the down-marker panel; bpdUpdate draws markers over units with
 * UNIT_BADSTATUS_DOWN). */
// FUN_001fef50
void bpRootEnableDownMarkers(void)
{
    bpdEnable();
}





/* Removing this loses bcmRefreshCommandWheel (MATCH nd0 -> MISMATCH nd307) - measured W161. */





























/* Removing this loses bcmCreateOperationList (MATCH nd0 -> MISMATCH nd341) - measured W308. */



















/* Removing this loses bcmConfirmTactic (MATCH nd0 -> MISMATCH nd128) - measured W308. */

















// FUN_001fef70
void bpRootDisableDownMarkers(void)
{
    bpdDisable();
}

/* Open the yes/no dialog of the round-up message with the lines of the given party member.
 * Switch on the party id (2 Yukari, 3 Aigis (flag 0xdf variant), 4 Mitsuru, 5 Junpei, 7 Akihiko, 8 Ken, 9 Shinjiro or
 * Metis (scenario-mode variant), 10 Koromaru; pcId.h) picking three message ids (title, yes, no) for bpDialogOpen =
 * bpDialogOpen. */
// FUN_001FEF90
void bpRootShowRoundUpDialog(u32 id)
{
    u32 first;
    u32 second;
    u32 third;

    switch ((u16)id)
    {
    case PC_YUKARI:
        first = 0xe3; second = 0xe4; third = 0xe5;
        break;
    case PC_AIGIS:
        if (datGetFlag(0xdf) == 0)
        {
            first = 0xe6;
        }
        else
        {
            first = 0xe7;
        }
        second = 0xe8; third = 0xe9;
        break;
    case PC_MITSURU:
        first = 0xea; second = 0xeb; third = 0xec;
        break;
    case PC_JUNPEI:
        first = 0xed; second = 0xee; third = 0xef;
        break;
    case PC_AKIHIKO:
        first = 0xf0; second = 0xf1; third = 0xf2;
        break;
    case PC_KEN:
        first = 0xf3; second = 0xf4; third = 0xf5;
        break;
    case PC_SHINJIRO_OR_METIS:
        if (datGetScenarioMode() == 0)
        {
            first = 0xf6; second = 0xf7; third = 0xf8;
        }
        else
        {
            first = 0xfc; second = 0xfd; third = 0xfe;
        }
        break;
    case PC_KOROMARU:
        first = 0xf9; second = 0xfa; third = 0xfb;
        break;
    default:
        K_ASSERT(0, 0x468);
        break;
    }
    bpDialogOpen(first, second, third);
}

// FUN_001ff100
u32 bpRootIsRoundUpDialogAnswered(void)
{
    return bpDialogIsAnswered();
}

// FUN_001ff120
u32 bpRootGetRoundUpDialogSelection(void)
{
    return bpDialogGetSelection();
}

// FUN_001ff140
void bpRootCloseRoundUpDialog(void)
{
    bpDialogClose();
}

/* Open the yes/no dialog of the escape message with the lines of the given party member.
 * Same switch as bpRootShowRoundUpDialog with the message ids 0xff..0x119 for bpDialogOpen. */
// FUN_001FF160
void bpRootShowEscapeDialog(u32 id)
{
    u32 first;
    u32 second;
    u32 third;

    switch ((u16)id)
    {
    case PC_YUKARI:
        first = 0xff; second = 0x100; third = 0x101;
        break;
    case PC_AIGIS:
        first = 0x102; second = 0x103; third = 0x104;
        break;
    case PC_MITSURU:
        first = 0x105; second = 0x106; third = 0x107;
        break;
    case PC_JUNPEI:
        first = 0x108; second = 0x109; third = 0x10a;
        break;
    case PC_AKIHIKO:
        first = 0x10b; second = 0x10c; third = 0x10d;
        break;
    case PC_KEN:
        first = 0x10e; second = 0x10f; third = 0x110;
        break;
    case PC_SHINJIRO_OR_METIS:
        if (datGetScenarioMode() == 0)
        {
            first = 0x111; second = 0x112; third = 0x113;
        }
        else
        {
            first = 0x117; second = 0x118; third = 0x119;
        }
        break;
    case PC_KOROMARU:
        first = 0x114; second = 0x115; third = 0x116;
        break;
    default:
        K_ASSERT(0, 0x4be);
        break;
    }
    bpDialogOpen(first, second, third);
}

 
// FUN_001ff2b0
u32 bpRootIsEscapeDialogAnswered(void)
{
    return bpDialogIsAnswered();
}

// FUN_001ff2d0
u32 bpRootGetEscapeDialogSelection(void)
{
    return bpDialogGetSelection();
}

// FUN_001ff2f0
void bpRootCloseEscapeDialog(void)
{
    bpDialogClose();
}


// FUN_001ff310
void bpRootShowRushSpinner()
{
    bpRushShowSpinner();
}

// Provisional name: never ran; mirror of the HIGH ShowRushSpinner (bpRushHideSpinner)
// FUN_001ff330
void bpRootHideRushSpinner()
{
    bpRushHideSpinner();
}

// FUN_001ff350
void bpRootRequestRushSecondaryHide(void)
{
    bpRushRequestSecondaryHide();
}

// FUN_001FF370
void bpRootClearRushSecondaryHideRequest(void)
{
    bpRushClearSecondaryHideRequest();
}

// FUN_001FF390
void bpRootHidePartyPanelsForAction(void)
{
    bppMainHideForAction();
}

// FUN_001FF3B0
void bpRootShowPartyPanelsAfterAction(void)
{
    bppMainShowForAction();
}

// Provisional name: never ran; forwards to bpSelectShow (a quad of atlas 2 frame 0x3a); 'cursor' is the existing bpSelect module word and the purpose (a prompt at 405,347 in a late boss voice scene) is not read
// FUN_001FF3D0
void bpRootShowSelectCursor(void)
{
    bpSelectShow();
}

// Provisional name: never ran; forwards to bpSelectHide
// FUN_001FF3F0
void bpRootHideSelectCursor(void)
{
    bpSelectHide();
}

// Provisional name: never ran; forwards to bpSelectSetPosition
// FUN_001FF410
void bpRootSetSelectCursorPosition(void)
{
    bpSelectSetPosition();
}






