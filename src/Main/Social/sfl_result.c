#include "Script/scrScriptProcess.h"
#include "Main/Social/sfl_res.h"
#include "include_asm.h"
#include "Main/Social/sfl_result.h"
#include "Main/Battle/Data/datUnit.h"
#include "pcId.h"
#include "Main/Social/sfl_suit.h"
#include "g_flags.h"
#include "Main/Social/sfl_ids.h"
#include "itfMesIds.h"
#include "hsndIds.h"
extern void pscModelSetPersonaSpriteId(void* panel, u16 id);
#include "Main/Battle/Result/br_root.h"
#include "Main/Battle/Result/br_card.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
#include "Main/Social/sfl_psel.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/sfl_rewardTables.h"
#include "Kosaka/Field/k_fldrc.h"
#include "nmCmdList.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Graphics/Model/mdlEffect.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Main/Social/gc_res.h"
#include "Main/Social/gc_model.h"

extern void gcResReleasePersonaCardTexture(u16 personaId);
static const char *const sSflStatNames[6] = // 00684a10
{
    "Strength",
    "Magic",
    "Endurance",
    "Agility",
    "Luck",
    0,
};
extern void mdlEffectCommitAndAdvance(void* effect);
extern void mdlEffectFlushInLayer(void* effect, u32 layer);
#define datCreateEquipmentPlain datCreateEquipmentPlain
#define datSetEquipmentRecord datSetEquipmentRecord
#define FUN_0016da50 datSetEquipmentIdx
#undef datCreateEquipmentPlain
#undef datSetEquipmentRecord
#undef FUN_0016da50
#include "Main/Battle/Result/br_panel.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Social/sfl_script.h"
#include "h_fade.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"
#include "h_snd.h"
#include "Camp/h_camp.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Battle/battle.h"
#include "libc.h"
extern void brPanelDraw(void);
extern void brpParamDraw(void);
extern void brLvpnlDraw(void);
extern void brLvpnlShutdown(void);
extern void brpPersonaShutdown(void);
extern void brpParamShutdown(void);
extern void brLvpnlCreate(void);
extern void sflPselUpdate(void);
extern u32 sflCountIsActive(void);
extern void sflCountFadeOut(void);
extern void sflCardDraw(void);
extern void sflPselDraw(void);
extern void sflPselShutdown(void);
extern void sflScriptClearWork(void);
extern void pscModelDraw(void *model);
extern f32 pscModelPanelScale(void *value, f32 scale);
extern void pscModelSetAxisScale(void *work, const f32 *value);
extern void pscModelSetSpriteRotation(void *work, const f32 *value);
extern void *sflResGetBaseSpriteData(void);
extern void sflPselAddIncomingPersona(u16 personaId);
extern void sflPselOpen(void);
extern void gcResRequestPersonaCardTexture(u16 id);
extern ScrHeader gSflResultScript[];
extern void sflResRequestBaseArchive(void);
extern void *sflResGetBaseDataFile(s32 index);
extern void datSetMoney(u32 money);
extern u32 datCreateEquipmentRolled(s16 itemId, DatEquipment* equipment);
extern void nmMesWindowSetCurrentString(s32 slot, const void* text);
extern void sflResRequestTutorialArchive(void);
extern int printf(const char* format, ...);
void *brRootUpdateShuffleRootTask(KwlnTask *task);




static SflResultWork* sSflResult; // iGpffffb5f0 / puGpffffb5f0

// FUN_001f58f0
void brRewardInit(SflResultWork* work)
{
    K_ASSERT(gBrReward == NULL, 0x92);
    work->flags = 0;
    work->nonPersonaCount = 0;
    work->personaCount = 0;
    work->entryCount = 0;
    gBrReward = work;
}

// FUN_001f5950
void brRewardShutdown(void)
{
    SflResultWork* work;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    brRewardReleaseResources();
    scrReleaseScript(work->script);
    gBrReward = NULL;
}

/* Starts the reward sequence for the picked cards: reward script, textures, mode. */
// FUN_001f59b0
void brRewardStart(void)
{
    SflResultWork *work;
    s32 i;
    SflResultEntry *entry;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    work->flags |= SFL_RESULT_FLAG_ACTIVE;
    work->flags |= SFL_RESULT_FLAG_DEFER_FIRST_UPDATE;
    work->unused10 = 0;
    work->expPercent = 100;
    work->rewardEquipmentCount = 0;
    work->script = scrStartScriptFirstPrcd(gSflResultScript);
    if (work->personaCount + work->nonPersonaCount < 2) {
        work->mode = 0;
    } else {
        work->mode = 1;
    }
    switch (work->mode) {
    case 1:
        for (i = 0; i < work->entryCount; i++) {
            entry = &work->entries[i];
            switch (entry->header.type) {
            case SFL_CARD_PERSONA:
                gcResRequestPersonaCardTexture(entry->header.data.card.id);
                break;
            case SFL_CARD_SUIT:
                gcResRequestSuitCardTexture(entry->header.data.blank.majorId,
                              entry->header.data.blank.minorId);
                break;
            }
        }
        sflCardStartExit();
        work->flags |= SFL_RESULT_FLAG_CARD_TEXTURES_REQUESTED;
        work->state = 0;
        break;
    case 0:
        brRewardPrepareEntries();
        break;
    }
}

/* Per-frame update of the reward sequence (fades and the reward state machine). */
// FUN_001f5b20
void brRewardUpdate(void)
{
    SflResultWork* work;
    s32 i;
    SflResultEntry* entry;
    s32 release;
    f32 ratio;
    RwRGBA color;
    RwV3d position;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    if (work->flags & SFL_RESULT_FLAG_DEFER_FIRST_UPDATE) {
        work->flags &= ~2;
        return;
    }
    if (~work->flags & 1) {
        return;
    }
    if (work->flags & SFL_RESULT_FLAG_FADE1_ACTIVE) {
        switch (work->fade1Dir) {
        case 0:
            work->fade1Timer++;
            work->fade1Alpha = 256.0f * ((f32)work->fade1Timer / 30.0f);
            if (work->fade1Timer == 30) {
                work->flags &= ~0x100;
            }
            break;
        case 1:
            work->fade1Timer++;
            ratio = (f32)work->fade1Timer / 30.0f;
            work->fade1Alpha = 256.0f * (1.0f - ratio);
            if (work->fade1Timer == 30) {
                work->flags &= ~0x100;
            }
            break;
        }
    }
    if (work->flags & SFL_RESULT_FLAG_FADE2_ACTIVE) {
        switch (work->fade2Dir) {
        case 0:
            work->fade2Timer++;
            work->fade2Alpha = 256.0f * ((f32)work->fade2Timer / 30.0f);
            if (work->fade2Timer == 30) {
                work->flags &= ~0x200;
            }
            break;
        case 1:
            work->fade2Timer++;
            ratio = (f32)work->fade2Timer / 30.0f;
            work->fade2Alpha = 256.0f * (1.0f - ratio);
            if (work->fade2Timer == 30) {
                work->flags &= ~0x200;
            }
            break;
        }
    }
    switch (work->state) {
    case 0:
        if (gcResHasPendingRequests()) {
            break;
        }
        if (sflCardIsExiting()) {
            break;
        }
        sflCardResetAllNodes();
        sflCardEndRender();
        brRewardPrepareEntries();
        break;
    case SFL_REWARD_STATE_PERSONA_CARDS:
        if (work->flags & SFL_RESULT_FLAG_LAST_ENTRY_REACHED) {
            nmMesWindowUpdateCurrent(1);
            if (nmMesWindowCurrentOpenState()) {
                break;
            }
            nmMesWindowCloseCurrent(1);
        } else {
            nmMesWindowUpdateCurrent(0);
            if (nmMesWindowCurrentOpenState()) {
                break;
            }
            nmMesWindowCloseCurrent(0);
        }
        work->personaCursor++;
        if (work->personaCursor == work->personaCount) {
            brRewardAdvanceState();
        } else {
            brRewardAnimateCurrentEntry();
        }
        break;
    case SFL_REWARD_STATE_WAIT_PERSONA_PACKS:
        if (K_Fldrc_ArePacksLoaded()) {
            K_Fldrc_DestroyArchives();
            brRewardOpenPersonaList();
        }
        break;
    case SFL_REWARD_STATE_PERSONA_SELECTION:
        if (sflPselIsRunning()) {
            break;
        }
        brRewardCollectPersonaListResult();
        brRewardAdvanceState();
        break;
    case SFL_REWARD_STATE_DISMISSED_MESSAGE:
        nmMesWindowUpdateCurrent(0);
        if (nmMesWindowCurrentOpenState()) {
            break;
        }
        nmMesWindowCloseCurrent(0);
        work->dismissedCursor++;
        if (work->dismissedCursor == work->dismissedCount) {
            brRewardAdvanceState();
        } else {
            brRewardShowDismissedPersonaMessage();
        }
        break;
    case SFL_REWARD_STATE_OBTAINED_MESSAGE:
        nmMesWindowUpdateCurrent(0);
        if (nmMesWindowCurrentOpenState()) {
            break;
        }
        nmMesWindowCloseCurrent(0);
        work->obtainedCursor++;
        if (work->obtainedCursor == work->obtainedCount) {
            brRewardAdvanceState();
        } else {
            brRewardShowObtainedPersonaMessage();
        }
        break;
    case SFL_REWARD_STATE_SUIT_CARDS:
        switch (work->subState) {
        case 0:
            if ((work->flags & SFL_RESULT_FLAG_LAST_ENTRY_REACHED) && (work->flags & SFL_RESULT_FLAG_STOCK_OVERFLOW)) {
                release = 1;
            } else {
                release = 0;
            }
            nmMesWindowUpdateCurrent(release);
            if (nmMesWindowCurrentOpenState()) {
                if (work->flags & SFL_RESULT_FLAG_CUP_EFFECT) {
                    brRewardDrawCupCardEffect();
                }
                break;
            }
            nmMesWindowCloseCurrent(release);
            if (work->flags & SFL_RESULT_FLAG_CUP_EFFECT) {
                mdlEffectDestroy(work->activeEffect);
                work->flags &= ~0x800;
            }
            work->nonPersonaCursor++;
            if (work->nonPersonaCursor == work->nonPersonaCount) {
                brRewardAdvanceState();
            } else {
                brRewardApplySuitCard();
            }
            break;
        case 1:
            nmMesWindowUpdateCurrent(release);
            if (nmMesWindowCurrentOpenState()) {
                break;
            }
            nmMesWindowCloseCurrent(release);
            work->statPairCursor++;
            if (work->statPairCursor < work->statPairCount) {
                nmMesWindowSetCurrentString(0, sSflStatNames[work->statPairs[work->statPairCursor].stat]);
                nmMesWindowSetCurrentValue(1, work->statPairs[work->statPairCursor].amount, ITF_MES_VAR_NUMBER);
                nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM51);
            } else {
                work->nonPersonaCursor++;
                if (work->nonPersonaCursor == work->nonPersonaCount) {
                    brRewardAdvanceState();
                } else {
                    brRewardApplySuitCard();
                }
            }
            break;
        case 2:
            if ((work->flags & SFL_RESULT_FLAG_LAST_ENTRY_REACHED) && (work->flags & SFL_RESULT_FLAG_STOCK_OVERFLOW)) {
                release = 1;
            } else {
                release = 0;
            }
            nmMesWindowUpdateCurrent(release);
            if (nmMesWindowCurrentOpenState()) {
                break;
            }
            nmMesWindowCloseCurrent(release);
            work->nonPersonaCursor++;
            if (work->nonPersonaCursor == work->nonPersonaCount) {
                brRewardAdvanceState();
            } else {
                brRewardApplySuitCard();
            }
            break;
        }
        break;
    case SFL_REWARD_STATE_REWARD_SCRIPT:
        switch (scrForceTraceCode(work->script)) {
        case 0:
            K_ASSERT(0, 0x1da);
            break;
        case 1:
            break;
        case 2:
            brRewardAdvanceState();
            break;
        }
        break;
    }
    switch (work->mode) {
    case 1:
        if (~work->flags & 0x400) {
            break;
        }
        for (i = 0; i < work->personaCount; i++) {
            u32* indexPtr = &work->personaIndices[i];

            entry = &work->entries[*indexPtr];
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            color.a = 255.0f * (f32)work->fade1Alpha / 256.0f;
            pscPanelSetColor(&entry->panel, &color);
            gcPoseGetPosition(&entry->pose, &position);
            pscModelSetSpritePosition(&entry->panel, &position.x);
            sflDataUpdatePanelModel(&entry->panel);
        }
        for (i = 0; i < work->nonPersonaCount; i++) {
            u32* indexPtr = &work->nonPersonaIndices[i];

            entry = &work->entries[*indexPtr];
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            color.a = 255.0f * (f32)work->fade2Alpha / 256.0f;
            pscPanelSetColor(&entry->panel, &color);
            gcPoseGetPosition(&entry->pose, &position);
            pscModelSetSpritePosition(&entry->panel, &position.x);
            sflDataUpdatePanelModel(&entry->panel);
        }
        break;
    }
}

static inline SflResultEntry *sflResultEntry(SflResultWork *work, u32 index)
{
    return &work->entries[index];
}

/* Draws the reward cards' panels. */
// FUN_001f64c0
void brRewardDraw(void)
{
    SflResultWork *work;
    s32 flags;
    s32 i;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    flags = ~work->flags;
    if ((flags & 1) == 0) {
        switch (work->mode) {
        case 1:
            if ((flags & 0x400) == 0) {
                for (i = 0; i < work->personaCount; i++) {
                    u32 *slot = &work->personaIndices[i];
                    pscModelDraw(&sflResultEntry(work, *slot)->panel);
                }
                for (i = 0; i < work->nonPersonaCount; i++) {
                    u32 *slot = &work->nonPersonaIndices[i];
                    pscModelDraw(&sflResultEntry(work, *slot)->panel);
                }
            }
            break;
        }
    }
}

// FUN_001f65e0
u32 brRewardIsActive(void)
{
    K_ASSERT(gBrReward != NULL, 0x8c);
    return gBrReward->flags & SFL_RESULT_FLAG_ACTIVE;
}

#pragma push
#pragma opt_loop_invariants on
/* measured: brRewardPrepareEntries nd 29 -> 0 with loop invariants on (the first loop keeps 0x670 and its counter in temporaries). */
/* Prepares the reward entries: cursors, the stock-full flag and the layout of the persona cards. */
// FUN_001f6630
void brRewardPrepareEntries(void)
{
    SflResultWork* work;
    s32 i;
    SflResultEntry* entry;
    s32 owned;
    s32 capacity;
    f32 position[2];
    f32 output[3];
    f32 scale[3];
    RtQuat rotation;
    RwV3d axis;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    work->personaCursor = 0;
    work->nonPersonaCursor = 0;
    work->dismissedCursor = 0;
    work->obtainedCursor = 0;
    work->obtainedCount = 0;
    work->dismissedCount = 0;
    if (work->personaCount != 0) {
        work->flags |= SFL_RESULT_FLAG_HAS_PERSONAS;
        owned = datPersonaCountHeroPersonas() & 0xffff;
        capacity = datPersonaGetHeroStockCapacity() & 0xffff;
        if (capacity < owned + work->personaCount) {
            work->flags |= SFL_RESULT_FLAG_STOCK_OVERFLOW;
        } else {
            s32 slot;

            K_ASSERT(work->personaCount <= 8, 0x272);
            for (slot = 0; slot < work->personaCount; slot++) {
                work->obtainedIds[slot] = work->entries[work->personaIndices[slot]].header.data.card.id;
            }
            work->obtainedCount = work->personaCount;
        }
    }
    if (work->nonPersonaCount != 0) {
        work->flags |= SFL_RESULT_FLAG_HAS_NON_PERSONAS;
    }
    switch (work->mode) {
    case 1:
        for (i = 0; i < work->entryCount; i++) {
            entry = &work->entries[i];
            switch (entry->header.type) {
            case SFL_CARD_PERSONA:
                sflDataSetupLayoutPanel(&entry->panel);
                pscModelSetPersonaSpriteId(&entry->panel, entry->header.data.card.id);
                break;
            case SFL_CARD_SUIT:
                sflDataSetupFramePanel(&entry->panel);
                pscModelSetSuitSpriteId(&entry->panel, entry->header.data.blank.majorId, entry->header.data.blank.minorId);
                break;
            }
            scale[0] = 10.0f;
            scale[1] = 10.0f;
            scale[2] = 10.0f;
            pscModelSetAxisScale(&entry->panel, scale);
            axis.x = 0.0f;
            axis.y = 1.0f;
            axis.z = 0.0f;
            RtQuatRotate(&rotation, &axis, 180.0f, rwCOMBINEREPLACE);
            pscModelSetSpriteRotation(&entry->panel, &rotation.imag.x);
            gcPoseSetTranslationPositionMode(&entry->pose);
            gcPoseRegister(&entry->pose);
            gcPoseStart(&entry->pose);
        }
        for (i = 0; i < work->personaCount; i++) {
            entry = &work->entries[work->personaIndices[i]];
            position[0] = 320.0f + (f32)i * 220.0f;
            position[1] = 184.0f;
            pscModelScreenPosHalfPixel(&entry->panel, position, pscModelPanelScale(&entry->panel, 200.0f), output);
            output[1] += 100.0f;
            gcPoseSetPosition(&entry->pose, output);
        }
        for (i = 0; i < work->nonPersonaCount; i++) {
            entry = &work->entries[work->nonPersonaIndices[i]];
            position[0] = 320.0f + (f32)i * 220.0f;
            position[1] = 184.0f;
            pscModelScreenPosHalfPixel(&entry->panel, position, pscModelPanelScale(&entry->panel, 200.0f), output);
            output[1] += 100.0f;
            gcPoseSetPosition(&entry->pose, output);
        }
        work->fade1Alpha = 0;
        work->fade2Alpha = 0;
        break;
    case 0:
        break;
    }
    work->flags |= SFL_RESULT_FLAG_ENTRIES_PREPARED;
    work->state = 1;
    brRewardAdvanceState();
}
#pragma pop

/* Falls through the reward states until one needs time: persona entries (flag 8) start their animation
 * (brRewardStartPersonaEntries), a full stock (flag 0x10) moves to state 3, the dismissed / obtained persona messages
 * (brRewardShowDismissedPersonaMessage / brRewardShowObtainedPersonaMessage) and the suit entry layout (brRewardPlaceSuitEntries) follow, and the base message window
 * is reopened at the end. */
// FUN_001f6a60
void brRewardAdvanceState(void)
{
    SflResultWork* work;
    s32 i;
    u32 state;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    state = work->state;
    for (;;) {
        switch (state) {
        case 1:
            if ((work->flags & SFL_RESULT_FLAG_HAS_PERSONAS) != 0) {
                brRewardStartPersonaEntries();
                return;
            }
            state = 2;
            continue;
        case SFL_REWARD_STATE_PERSONA_CARDS:
            if ((work->flags & SFL_RESULT_FLAG_STOCK_OVERFLOW) != 0) {
                work->state = 3;
                return;
            }
            state = 4;
            continue;
        case SFL_REWARD_STATE_PERSONA_SELECTION:
            if ((work->flags & SFL_RESULT_FLAG_STOCK_OVERFLOW) != 0 && work->dismissedCount != 0) {
                brRewardShowDismissedPersonaMessage();
                return;
            }
            state = 5;
            continue;
        case SFL_REWARD_STATE_DISMISSED_MESSAGE:
            if ((work->flags & SFL_RESULT_FLAG_STOCK_OVERFLOW) != 0 && work->obtainedCount != 0) {
                brRewardShowObtainedPersonaMessage();
                return;
            }
            state = 6;
            continue;
        case SFL_REWARD_STATE_OBTAINED_MESSAGE:
            if ((work->flags & SFL_RESULT_FLAG_HAS_NON_PERSONAS) != 0) {
                brRewardPlaceSuitEntries();
                return;
            }
            state = 7;
            continue;
        case SFL_REWARD_STATE_SUIT_CARDS:
            fclDestroyMessage();
            for (i = 0; i < work->rewardEquipmentCount; i++) {
                datSetEquipmentRecord(-1, i, &work->rewardEquipment[i]);
            }
            switch (scrForceTraceCode(work->script)) {
            case 0:
                K_ASSERT(0, 0x32d);
                break;
            case 1:
                work->state = 8;
                return;
            case 2:
                state = 8;
                continue;
            }
            K_ASSERT(0, 0x337);
            break;
        case SFL_REWARD_STATE_REWARD_SCRIPT:
            nmMesWindowOpenCurrent(sflResGetBaseSpriteData());
            K_ASSERT(gBrReward != NULL, 0x8c);
            work = gBrReward;
            work->flags &= ~1;
            work->state = 9;
            return;
        default:
            break;
        }
        K_ASSERT(0, 0x341);
    }
}

/* Stores a picked card (persona or suit) as the next reward entry (at most 8) and appends its index to personaIndices
 * or nonPersonaIndices. */
// FUN_001f6d20
void brRewardRegisterEntry(const SflResultEntryHeader *header)
{
    SflResultWork *work;
    SflResultEntryHeader value;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    K_ASSERT(work->entryCount >= 0 &&
             work->entryCount < 8,
             0x34d);
    value = *header;
    /* Lever E.5: materialize entry address as pointer first for base-first addu. */
    {
        SflResultEntry *dst = &work->entries[work->entryCount];
        dst->header = value;
    }

    switch (header->type) {
    case SFL_CARD_PERSONA:
        K_ASSERT(work->personaCount < 8, 0x355);
        work->personaIndices[work->personaCount] = work->entryCount;
        work->personaCount++;
        break;
    case SFL_CARD_SUIT:
        K_ASSERT(work->nonPersonaCount < 8, 0x35a);
        work->nonPersonaIndices[work->nonPersonaCount] = work->entryCount;
        work->nonPersonaCount++;
        break;
    }
    work->entryCount++;
}

/* Moves every persona reward entry to its place relative to the current persona cursor (220 px apart at y 184) with a
 * 20-frame ease-out translation. */
// FUN_001f6e80
void brRewardAnimateCurrentEntry(void)
{
    SflResultWork* work;
    s32 i;
    u32 idx;
    f32 position[2];
    RwV3d output;
    f32 scale;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    if (work->personaCursor != 0) {
        for (i = 0; i < work->personaCount; i++) {
            u32* indexPtr = &work->personaIndices[i];
            SflResultEntry* item = &work->entries[*indexPtr];

            idx = *indexPtr;
            position[0] = (f32)(i - work->personaCursor) * 220.0f + 320.0f;
            position[1] = 184.0f;
            scale = pscModelPanelScale(&item->panel, 200.0f);
            pscModelScreenPosHalfPixel(&item->panel, position, scale, &output.x);
            output.y += 100.0f;
            gcPoseStartEaseOutTranslation(&item->pose, &output, 0x14);
        }
    }
    idx = work->personaIndices[work->personaCursor];
    nmMesWindowSetCurrentString(0, datPersonaGetRow(work->entries[idx].header.data.card.id));
    nmMesWindowRequestCurrentMessage(SFL_MSG_GETCARDPERSONA);
    if (work->personaCursor == work->personaCount - 1) {
        work->flags |= SFL_RESULT_FLAG_LAST_ENTRY_REACHED;
    }
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_PERSONA_CARD_REWARD);
}

// FUN_001f7030
void brRewardShowDismissedPersonaMessage(void)
{
    SflResultWork* work;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
    nmMesWindowSetCurrentString(1, datPersonaGetRow(work->dismissedIds[work->dismissedCursor]));
    nmMesWindowRequestCurrentMessage(SFL_MSG_RMPERSONA);
    work->state = 5;
}


/* W389 measured brfAddFriendExperience opt_propagation off: nd 318 -> 317; object 572/576 -> 572/576. */


/* W389 measured brfEvolvePartyPersonaCommand opt_common_subs off: nd 325 -> 303; object 652/656 -> 656/656. */






// W389 residual nd2: the sole differing instruction is commutative mul.s operand order (retail f0*f1 vs. ours f1*f0); this is a documented compiler floor.
/* W389 measured brDataAdjustPersonaExperience opt_dead_assignments off: nd 260 -> 219; object 580/592 -> 584/592. */







/*
 * Battle-result tasks deliberately use byte offsets.  The retail work areas
 * are private to the result system and are shared by several child tasks;
 * keeping the offsets here avoids inventing public layouts for those areas.
 */



/* Result-resource and data helpers not yet described by public headers. */
 





























/* Retail 0x1f13f0-0x1f1a64: level-up propagation, hero/party EXP, and
 * newly learned-skill collection. */










#pragma opt_propagation reset












/* Retail 0x1f3270-0x1f4648: reconstructed result-card selection and reward dispatch. */

















// FUN_001f70d0
void brRewardShowObtainedPersonaMessage(void)
{
    SflResultWork* work;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
    nmMesWindowSetCurrentString(1, datPersonaGetRow(work->obtainedIds[work->obtainedCursor]));
    nmMesWindowRequestCurrentMessage(SFL_MSG_GETPERSONA);
    work->state = 6;
}

// FUN_001f7170
void brRewardOpenPersonaList(void)
{
    SflResultWork* work;
    s32 i;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    for (i = 0; i < work->personaCount; i++) {
        u32* indexPtr = &work->personaIndices[i];
        /* Retail forms the entry address base first (E.5). */
        u16* id = &work->entries[*indexPtr].header.data.card.id;

        sflPselAddIncomingPersona(*id);
    }
    sflPselOpen();
    work->state = 4;
}

#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* measured: nd 0 with both options, 13 without lifetimes and 30 without loop invariants. */
/* Applies the reward of the picked Minor Arcana card (equipment, healing, money, experience). */
// FUN_001f7210
void brRewardApplySuitCard(void)
{
    SflResultWork* work;
    const SflResultBlankData* card;
    DatEquipment equipment;
    s32 selectedKind;
    DatPersonaWork* persona;
    u16 members[6];
    s32 memberCount;
    u16 selectedItem;
    s32 amount;
    s32 equipmentRank;
    s32 equipmentEffect;
    s32 itemCount;
    s32 hpMember;
    s32 money;
    u32 changedLevel;
    s32 sickMember;
    s32 poorMember;
    s32 weakMember;
    s32 poisonMember;
    s32 spMember;
    s32 i;

    K_ASSERT(gBrReward != NULL, 0x8c);
    work = gBrReward;
    changedLevel = 0;
    card = &work->entries[work->nonPersonaIndices[work->nonPersonaCursor]].header.data.blank;
    selectedKind = 0;
    /* Select an award from the table for this card rank. */
    switch (card->majorId) {
    case SFL_SUIT_SWORD: {
        const SflRewardEquipmentRow* table;
        const SflRewardEquipmentOption* options;
        const SflRewardEquipmentOption* selected;
        s32 optionCount;
        s32 total;
        s32 draw;
        s32 accumulated;
        s32 option;

        printf("sword\n");
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_REWARD_SWORD);
        table = sflRewardGetEquipmentRows();
        printf("rank %d\n", card->minorId);
        options = table[card->minorId].options;
        for (optionCount = 0; optionCount < 32; optionCount++) {
            if (options[optionCount].id == -1)
                break;
        }
        total = 0;
        for (option = 0; option < optionCount; option++)
            total += options[option].weight;
        draw = RpRandom() % (u32)total;
        accumulated = 0;
        for (option = 0; option < optionCount; option++) {
            accumulated += options[option].weight;
            if (draw < accumulated)
                break;
        }
        selected = &options[option];
        printf("rnd %d/%d\n", option, optionCount);
        selectedItem = (u16)selected->id;
        equipmentRank = selected->rank;
        equipmentEffect = selected->effect;
        printf("item id %d\n", selectedItem);
        selectedKind = 1;
        break;
    }
    case SFL_SUIT_COIN: {
        const SflRewardPaymentRow* table;
        const SflRewardPaymentOption* options;
        const SflRewardPaymentOption* selected;
        s32 optionCount;
        u32 draw;

        printf("coin\n");
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_REWARD_COIN);
        table = sflRewardGetPaymentRows();
        printf("rank %d\n", card->minorId);
        options = table[card->minorId].options;
        for (optionCount = 0; optionCount < 16; optionCount++) {
            if (sflDataDecodeCoinOptionKind(&options[optionCount].kind) == 2)
                break;
        }
        draw = RpRandom() % (u32)optionCount;
        printf("rnd %d/%d\n", draw, optionCount);
        selected = &options[draw];
        switch (sflDataDecodeCoinOptionKind(&selected->kind)) {
        case 0:
            printf("type : get money\n");
            money = selected->data.money;
            if (datGetFlag(FLG_SHUFFLE_MONEY_DOUBLE) == 1)
                money = (s32)(2.0f * (f32)money);
            printf("money : %d\n", money);
            selectedKind = 3;
            break;
        case 1:
            printf("type : get item\n");
            selectedItem = selected->data.item.id;
            printf("item id : 0x%03x\n", selectedItem);
            itemCount = selected->data.item.count;
            printf("item num : %d\n", itemCount);
            selectedKind = 2;
            break;
        default:
            K_ASSERT(0, 0x450);
            break;
        }
        break;
    }
    case SFL_SUIT_WAND: {
        const SflRewardStatRow* table;
        const SflRewardStatOption* options;
        s32 accumulated;
        s32 option;
        s32 draw;

        printf("wand\n");
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_REWARD_WAND);
        table = sflRewardGetStatRows();
        printf("rank %d\n", card->minorId);
        options = table[card->minorId].options;
        draw = (s32)RpRandom() % 100;
        accumulated = 0;
        for (option = 0; option < 6; option++) {
            accumulated += options[option].weight;
            if (draw < accumulated)
                break;
        }
        K_ASSERT(option < 6, 0x469);
        switch (option) {
        case 0: {
            s32 stat = (s32)RpRandom() % 5;
            amount = options[option].amount;
            switch (stat) {
            case 0:
                selectedKind = 4;
                break;
            case PERSONA_STAT_ENDURANCE:
                selectedKind = 6;
                break;
            case 1:
                selectedKind = 7;
                break;
            case PERSONA_STAT_AGILITY:
                selectedKind = 5;
                break;
            case PERSONA_STAT_LUCK:
                selectedKind = 8;
                break;
            }
            break;
        }
        case 1:
            amount = options[option].amount;
            selectedKind = 9;
            break;
        case SFL_WAND_OPTION_CHARM:
            amount = options[option].amount;
            selectedKind = 11;
            break;
        case SFL_WAND_OPTION_COURAGE:
            amount = options[option].amount;
            selectedKind = 12;
            break;
        case SFL_WAND_OPTION_ACADEMICS:
            amount = options[option].amount;
            selectedKind = 10;
            break;
        case SFL_WAND_OPTION_EXP:
            amount = options[option].amount;
            selectedKind = 13;
            break;
        }
        break;
    }
    case SFL_SUIT_CUP: {
        const SflRewardConditionRow* table;
        const SflRewardConditionOption* options;
        s32 weights[13];
        s32 total;
        s32 option;

        printf("cup\n");
        table = sflRewardGetConditionRows();
        printf("rank %d\n", card->minorId);
        options = table[card->minorId].options;
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, HSND_BSE_REWARD_CUP);
        work->activeEffect = mdlEffectCreateFromResource(sflResGetBaseDataFile(1));
        work->flags |= SFL_RESULT_FLAG_CUP_EFFECT;
        total = 0;
        for (option = 0; option < 13; option++) {
            s32* weight = &weights[option];
            *weight = 0;
            switch (option) {
            case 0: {
                if (datGetHp(PC_HERO) < datGetMaxHp(PC_HERO)) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case 1: {
                brRootGetPartyIds(members, &memberCount);
                for (hpMember = 0; hpMember < memberCount; hpMember++) {
                    if (datGetHp(members[hpMember]) < datGetMaxHp(members[hpMember]))
                        break;
                }
                if (hpMember < memberCount) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_HERO_SP: {
                if (datGetSp(PC_HERO) < datGetMaxSp(PC_HERO)) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_PARTY_SP: {
                brRootGetPartyIds(members, &memberCount);
                for (spMember = 0; spMember < memberCount; spMember++) {
                    if (datGetSp(members[spMember]) < datGetMaxSp(members[spMember]))
                        break;
                }
                if (spMember < memberCount) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_CURE_HERO_POISON: {
                if ((datGetBadStatusNoDown(PC_HERO) & UNIT_BADSTATUS_POISON) != 0) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_CURE_PARTY_POISON: {
                brRootGetPartyIds(members, &memberCount);
                for (poisonMember = 0; poisonMember < memberCount; poisonMember++) {
                    if ((datGetBadStatusNoDown(members[poisonMember]) & UNIT_BADSTATUS_POISON) != 0)
                        break;
                }
                if (poisonMember < memberCount) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_HERO_NORMAL: {
                if ((u32)(datGetPhysicalCondition(PC_HERO) - 3) < 3u) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_PARTY_NORMAL: {
                brRootGetPartyIds(members, &memberCount);
                for (weakMember = 0; weakMember < memberCount; weakMember++) {
                    u16 condition = datGetPhysicalCondition(members[weakMember]);
                    if (condition == PHYSICAL_CONDITION_TIRED || condition == PHYSICAL_CONDITION_SLIGHTLY_SICK || condition == PHYSICAL_CONDITION_SICK)
                        break;
                }
                if (weakMember < memberCount) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_HERO_GOOD: {
                u16 condition = datGetPhysicalCondition(PC_HERO);
                if (condition != PHYSICAL_CONDITION_GOOD && condition != PHYSICAL_CONDITION_GREAT) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_PARTY_GOOD: {
                brRootGetPartyIds(members, &memberCount);
                for (poorMember = 0; poorMember < memberCount; poorMember++) {
                    u16 condition = datGetPhysicalCondition(members[poorMember]);
                    if (condition != PHYSICAL_CONDITION_GOOD && condition != PHYSICAL_CONDITION_GREAT)
                        break;
                }
                if (poorMember < memberCount) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_HERO_GREAT: {
                if (datGetPhysicalCondition(PC_HERO) != PHYSICAL_CONDITION_GREAT) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            case SFL_CUP_PARTY_GREAT: {
                brRootGetPartyIds(members, &memberCount);
                for (sickMember = 0; sickMember < memberCount; sickMember++) {
                    if (datGetPhysicalCondition(members[sickMember]) != PHYSICAL_CONDITION_GREAT)
                        break;
                }
                if (sickMember < memberCount) {
                    *weight = options[option].weight;
                    total += *weight;
                }
                break;
            }
            }
        }
        if (total == 0) {
            selectedKind = 27;
        } else {
            s32 winningOption;
            s32 cumulativeWeight;
            s32 draw;
            draw = (s32)RpRandom() % total;
            cumulativeWeight = 0;
            winningOption = 0;
            for (; winningOption < 13; winningOption++) {
                const s32* weight = weights + winningOption;
                if (draw < cumulativeWeight + *weight)
                    break;
                cumulativeWeight += *weight;
            }
            switch (winningOption) {
            case 0:
                amount = options[winningOption].amount;
                selectedKind = 14;
                break;
            case 1:
                amount = options[winningOption].amount;
                selectedKind = 15;
                break;
            case SFL_CUP_HERO_SP:
                amount = options[winningOption].amount;
                selectedKind = 16;
                break;
            case SFL_CUP_PARTY_SP:
                amount = options[winningOption].amount;
                selectedKind = 17;
                break;
            case SFL_CUP_CURE_HERO_POISON:
                selectedKind = 18;
                break;
            case SFL_CUP_CURE_PARTY_POISON:
                selectedKind = 19;
                break;
            case SFL_CUP_CUREBREAK_MESSAGE:
                selectedKind = 20;
                break;
            case SFL_CUP_HERO_NORMAL:
                selectedKind = 21;
                break;
            case SFL_CUP_PARTY_NORMAL:
                selectedKind = 22;
                break;
            case SFL_CUP_HERO_GOOD:
                selectedKind = 23;
                break;
            case SFL_CUP_PARTY_GOOD:
                selectedKind = 24;
                break;
            case SFL_CUP_HERO_GREAT:
                selectedKind = 25;
                break;
            case SFL_CUP_PARTY_GREAT:
                selectedKind = 26;
                break;
            default:
                K_ASSERT(0, 0x59d);
                break;
            }
        }
        break;
    }
    }
    /* Apply the chosen award. */
    switch (selectedKind) {
    case 1:
        printf("[work : get item 0]\n");
        printf("item id : 0x%03x\n", selectedItem);
        if (equipmentRank == -1) {
            datCreateEquipmentRolled((s16)selectedItem, &equipment);
            equipmentRank = equipment.rank;
        } else {
            datCreateEquipmentWithRank((s16)selectedItem, equipmentRank, equipmentEffect, &equipment);
        }
        K_ASSERT(work->rewardEquipmentCount < 8, 0x5b9);
        memcpy(&work->rewardEquipment[work->rewardEquipmentCount], &equipment, sizeof(equipment));
        work->rewardEquipmentCount++;
        break;
    case SFL_REWARD_ITEM_STACK: {
        s32 quantity;
        printf("[work : get item 1]\n");
        printf("item id : 0x%03x\n", selectedItem);
        printf("add num : %d\n", itemCount);
        quantity = datGetItemCount(PC_HERO, (s16)selectedItem);
        printf("item num : %d -> ", quantity);
        quantity += itemCount;
        if (quantity > 99)
            quantity = 99;
        printf("%d\n", quantity);
        datSetItemCount(PC_HERO, (s16)selectedItem, quantity);
        break;
    }
    case SFL_REWARD_MONEY: {
        s32 balance;
        printf("[work : get money]\n");
        printf("add : %d\n", money);
        balance = datGetMoney();
        printf("money : %d -> ", balance);
        balance += money;
        if (balance > 9999999)
            balance = 9999999;
        printf("%d\n", balance);
        datSetMoney(balance);
        break;
    }
    case SFL_REWARD_STRENGTH:
        persona = datPersonaGetByPcId(PC_HERO);
        datPersonaAddToNaturalStat(persona, 0, amount);
        break;
    case SFL_REWARD_AGILITY:
        persona = datPersonaGetByPcId(PC_HERO);
        datPersonaAddToNaturalStat(persona, 3, amount);
        break;
    case SFL_REWARD_ENDURANCE:
        persona = datPersonaGetByPcId(PC_HERO);
        datPersonaAddToNaturalStat(persona, 2, amount);
        break;
    case SFL_REWARD_MAGIC:
        persona = datPersonaGetByPcId(PC_HERO);
        datPersonaAddToNaturalStat(persona, 1, amount);
        break;
    case SFL_REWARD_LUCK:
        persona = datPersonaGetByPcId(PC_HERO);
        datPersonaAddToNaturalStat(persona, 4, amount);
        break;
    case SFL_REWARD_RANDOM_STATS: {
        s32 stats[5];
        s32 stat;
        s32 pairCount;
        s32 slot;
        for (slot = 0; slot < 5; slot++)
            stats[slot] = 0;
        for (i = 0; i < amount; i++) {
            s32 statIndex = (s32)RpRandom() % 5;
            persona = datPersonaGetByPcId(PC_HERO);
            datPersonaAddToNaturalStat(persona, statIndex, 1);
            stats[statIndex]++;
        }
        pairCount = 0;
        stat = 0;
        for (; stat < 5; stat++) {
            const s32* statCount = &stats[stat];
            if (*statCount != 0) {
                work->statPairs[pairCount].stat = stat;
                work->statPairs[pairCount].amount = *statCount;
                pairCount++;
            }
        }
        work->statPairCount = pairCount;
        work->statPairCursor = 0;
        break;
    }
    case SFL_REWARD_ACADEMICS: {
        s32 points = datGetAcademicPoint(PC_HERO);
        s32 initialLevel = datGetAcademicLevel(points);
        s32 updated = points + amount;
        if (updated > 999)
            updated = 999;
        datSetAcademicPoint(PC_HERO, updated);
        if (initialLevel != datGetAcademicLevel(updated))
            changedLevel |= 1;
        break;
    }
    case SFL_REWARD_CHARM: {
        s32 points = datGetCharmPoint(PC_HERO);
        s32 initialLevel = datGetCharmLevel(points);
        s32 updated = points + amount;
        if (updated > 999)
            updated = 999;
        datSetCharmPoint(PC_HERO, updated);
        if (initialLevel != datGetCharmLevel(updated))
            changedLevel |= 1;
        break;
    }
    case SFL_REWARD_COURAGE: {
        s32 points = datGetCouragePoint(PC_HERO);
        s32 initialLevel = datGetCourageLevel(points);
        s32 updated = points + amount;
        if (updated > 999)
            updated = 999;
        datSetCouragePoint(PC_HERO, updated);
        if (initialLevel != datGetCourageLevel(updated))
            changedLevel |= 1;
        break;
    }
    case SFL_REWARD_EXP_PERCENT:
        work->expPercent = (s32)(work->expPercent * amount) / 100;
        break;
    case SFL_REWARD_HERO_HP: {
        s32 current = datGetHp(PC_HERO);
        s32 maximum = datGetMaxHp(PC_HERO);
        s32 restored = current + maximum * amount / 100;
        if (restored > maximum)
            restored = maximum;
        datSetHp(PC_HERO, restored);
        break;
    }
    case SFL_REWARD_PARTY_HP: {
        s32 member;
        for (member = 0; member < memberCount; member++) {
            s32 current = datGetHp(members[member]);
            s32 maximum = datGetMaxHp(members[member]);
            s32 restored = current + maximum * amount / 100;
            if (restored > maximum)
                restored = maximum;
            datSetHp(members[member], restored);
        }
        break;
    }
    case SFL_REWARD_HERO_SP: {
        s32 current = datGetSp(PC_HERO);
        s32 maximum = datGetMaxSp(PC_HERO);
        s32 restored = current + maximum * amount / 100;
        if (restored > maximum)
            restored = maximum;
        datSetSp(PC_HERO, restored);
        break;
    }
    case SFL_REWARD_PARTY_SP: {
        s32 member;
        for (member = 0; member < memberCount; member++) {
            s32 current = datGetSp(members[member]);
            s32 maximum = datGetMaxSp(members[member]);
            s32 restored = current + maximum * amount / 100;
            if (restored > maximum)
                restored = maximum;
            datSetSp(members[member], restored);
        }
        break;
    }
    case SFL_REWARD_CURE_HERO_POISON:
        datSetBadStatus(PC_HERO, datGetBadStatusNoDown(PC_HERO) & ~0x80u);
        break;
    case SFL_REWARD_CURE_PARTY_POISON:
        for (i = 0; i < memberCount; i++) {
            u32 flags = datGetBadStatusNoDown(members[i]);
            s16 pc = members[i];
            datSetBadStatus(pc, flags & ~0x80u);
        }
        break;
    case SFL_REWARD_HERO_NORMAL: {
        datGetPhysicalCondition(PC_HERO);
        datSetPhysicalCondition(PC_HERO, PHYSICAL_CONDITION_NORMAL);
        break;
    }
    case SFL_REWARD_PARTY_NORMAL: {
        s32 member;
        for (member = 0; member < memberCount; member++) {
            datGetPhysicalCondition(members[member]);
            datSetPhysicalCondition(members[member], PHYSICAL_CONDITION_NORMAL);
        }
        break;
    }
    case SFL_REWARD_HERO_GOOD: {
        datGetPhysicalCondition(PC_HERO);
        datSetPhysicalCondition(PC_HERO, PHYSICAL_CONDITION_GOOD);
        break;
    }
    case SFL_REWARD_PARTY_GOOD: {
        s32 member;
        for (member = 0; member < memberCount; member++) {
            datGetPhysicalCondition(members[member]);
            datSetPhysicalCondition(members[member], PHYSICAL_CONDITION_GOOD);
        }
        break;
    }
    case SFL_REWARD_HERO_GREAT: {
        datGetPhysicalCondition(PC_HERO);
        datSetPhysicalCondition(PC_HERO, PHYSICAL_CONDITION_GREAT);
        break;
    }
    case SFL_REWARD_PARTY_GREAT: {
        s32 member;
        for (member = 0; member < memberCount; member++) {
            datGetPhysicalCondition(members[member]);
            datSetPhysicalCondition(members[member], PHYSICAL_CONDITION_GREAT);
        }
        break;
    }
    case 0:
    case SFL_REWARD_CUREBREAK_MESSAGE:
    case SFL_REWARD_NO_EFFECT:
        break;
    default:
        K_ASSERT(0, 0x6b1);
        break;
    }
    /* Open the reward message before advancing the card display. */
    printf("work:%d\n", selectedKind);
    switch (selectedKind) {
    case 1:
        nmMesWindowSetCurrentString(0, datGetItemName((s16)selectedItem, (s16)equipmentRank));
        nmMesWindowRequestCurrentMessage(SFL_MSG_GETCARD_ARCANA_GET_ITEM);
        break;
    case SFL_REWARD_ITEM_STACK:
        nmMesWindowSetCurrentString(0, datGetItemName((s16)selectedItem, 0));
        nmMesWindowSetCurrentValue(1, itemCount, ITF_MES_VAR_NUMBER);
        nmMesWindowRequestCurrentMessage(SFL_MSG_GETCARD_ARCANA_GET_ITEMS);
        break;
    case SFL_REWARD_MONEY:
        nmMesWindowSetCurrentValue(0, money, ITF_MES_VAR_NUMBER);
        nmMesWindowRequestCurrentMessage(SFL_MSG_GETCARD_ARCANA_GET_MONEY);
        break;
    case SFL_REWARD_STRENGTH:
        nmMesWindowSetCurrentString(0, datPersonaGetRow(persona->id));
        nmMesWindowSetCurrentValue(1, amount, ITF_MES_VAR_NUMBER);
        nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM0);
        break;
    case SFL_REWARD_AGILITY:
        nmMesWindowSetCurrentString(0, datPersonaGetRow(persona->id));
        nmMesWindowSetCurrentValue(1, amount, ITF_MES_VAR_NUMBER);
        nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM3);
        break;
    case SFL_REWARD_ENDURANCE:
        nmMesWindowSetCurrentString(0, datPersonaGetRow(persona->id));
        nmMesWindowSetCurrentValue(1, amount, ITF_MES_VAR_NUMBER);
        nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM1);
        break;
    case SFL_REWARD_MAGIC:
        nmMesWindowSetCurrentString(0, datPersonaGetRow(persona->id));
        nmMesWindowSetCurrentValue(1, amount, ITF_MES_VAR_NUMBER);
        nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM2);
        break;
    case SFL_REWARD_LUCK:
        nmMesWindowSetCurrentString(0, datPersonaGetRow(persona->id));
        nmMesWindowSetCurrentValue(1, amount, ITF_MES_VAR_NUMBER);
        nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM4);
        break;
    case SFL_REWARD_RANDOM_STATS:
        nmMesWindowSetCurrentString(0, datPersonaGetRow(persona->id));
        nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM50);
        break;
    case SFL_REWARD_ACADEMICS:
        if (~changedLevel & 1) {
            nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
            nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM8_ACADEMICS);
        } else {
            nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
            nmMesWindowSetCurrentString(1, h_campGetAcademicLevelString(datGetAcademicLevel(datGetAcademicPoint(PC_HERO))));
            nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM81_ACADEMICS_LEVEL);
        }
        break;
    case SFL_REWARD_CHARM:
        if (~changedLevel & 1) {
            nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
            nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM7_CHARM);
        } else {
            nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
            nmMesWindowSetCurrentString(1, h_campGetCharmLevelString(datGetCharmLevel(datGetCharmPoint(PC_HERO))));
            nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM71_CHARM_LEVEL);
        }
        break;
    case SFL_REWARD_COURAGE:
        if (~changedLevel & 1) {
            nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
            nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM6_COURAGE);
        } else {
            nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
            nmMesWindowSetCurrentString(1, h_campGetCourageLevelString(datGetCourageLevel(datGetCouragePoint(PC_HERO))));
            nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM61_COURAGE_LEVEL);
        }
        break;
    case SFL_REWARD_EXP_PERCENT:
        nmMesWindowRequestCurrentMessage(SFL_MSG_UPPARAM9);
        break;
    case SFL_REWARD_HERO_HP:
        nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREHP);
        break;
    case SFL_REWARD_PARTY_HP:
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREHPALL);
        break;
    case SFL_REWARD_HERO_SP:
        nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREMP);
        break;
    case SFL_REWARD_PARTY_SP:
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREMPALL);
        break;
    case SFL_REWARD_CURE_HERO_POISON:
        nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREBAT);
        break;
    case SFL_REWARD_CURE_PARTY_POISON:
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREBATALL);
        break;
    case SFL_REWARD_CUREBREAK_MESSAGE:
        nmMesWindowSetCurrentString(0, datPersonaGetRow(persona->id));
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREBREAK);
        break;
    case SFL_REWARD_HERO_NORMAL:
        nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREBATC);
        break;
    case SFL_REWARD_PARTY_NORMAL:
        nmMesWindowRequestCurrentMessage(SFL_MSG_CUREBATCALL);
        break;
    case SFL_REWARD_HERO_GOOD:
        nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
        nmMesWindowRequestCurrentMessage(SFL_MSG_ADDSTAT_FINE);
        break;
    case SFL_REWARD_PARTY_GOOD:
        nmMesWindowRequestCurrentMessage(SFL_MSG_ADDSTATALL_FINE);
        break;
    case SFL_REWARD_HERO_GREAT:
        nmMesWindowSetCurrentString(0, datPersonaGetFullName(PC_HERO));
        nmMesWindowRequestCurrentMessage(SFL_MSG_ADDSTAT_GROOVE);
        break;
    case SFL_REWARD_PARTY_GREAT:
        nmMesWindowRequestCurrentMessage(SFL_MSG_ADDSTATALL_GROOVE);
        break;
    case SFL_REWARD_NO_EFFECT:
        nmMesWindowRequestCurrentMessage(SFL_MSG_NOEFFECT);
        break;
    }
    if (work->nonPersonaCursor != 0) {
        for (i = 0; i < work->nonPersonaCount; i++) {
            SflResultEntry* entry = &work->entries[work->nonPersonaIndices[i]];
            f32 position[2];
            RwV3d output;
            f32 scale;
            position[0] = 320.0f + (f32)(i - work->nonPersonaCursor) * 220.0f;
            position[1] = 184.0f;
            scale = pscModelPanelScale(&entry->panel, 200.0f);
            pscModelScreenPosHalfPixel(&entry->panel, position, scale, &output.x);
            output.y += 100.0f;
            gcPoseStartEaseOutTranslation(&entry->pose, &output, 0x14);
        }
    }
    if (work->nonPersonaCursor == work->nonPersonaCount - 1)
        work->flags |= SFL_RESULT_FLAG_LAST_ENTRY_REACHED;
    if (work->flags & SFL_RESULT_FLAG_CUP_EFFECT)
        brRewardDrawCupCardEffect();
    switch (selectedKind) {
    case SFL_REWARD_RANDOM_STATS:
        K_ASSERT((~work->flags & 0x800) != 0, 0x770);
        work->subState = 1;
        break;
    default:
        work->subState = 0;
        break;
    }
}
#pragma pop

// FUN_001f9100
void brRewardCollectPersonaListResult(void)
{
    u8* p;

    K_ASSERT(sSflResult != NULL, 0x8c);
    p = (u8*)sSflResult;
    sflPselGetKeptNewPersonas((u16*)(p + 0x33f0), (s32*)(p + 0x3404));
    sflPselGetDismissedPersonas((u16*)(p + 0x33e0), (s32*)(p + 0x3400));
    sflPselClose();
}

/* W418 rate choice: direct-return rewrites for cases 8+12 improved 465/1212B (0.3837) to 400/1188B (0.3367); case 10 was reverted because its 444/1200B (0.3700) combination was worse. Cases 1/3 direct-return probes regressed to nd632/1168B and nd495/1168B. */
#pragma push
#pragma opt_lifetimes on
/* Tells whether a Cup (recovery) card of a given rank would be useful now (someone is hurt, sick or low on SP). */
// FUN_001f9170
u32 brRewardCupCardIsUseful(u32 rank)
{
    s32 j;
    const SflRewardConditionOption* options;
    s32 i;
    s16 members[6];
    s32 memberCount;
    options = sflRewardGetConditionRows()[rank].options;
    i = 0;
    for (; i < 0xd; i++) {
        if (options[i].weight == 0) {
            continue;
        }
        switch (i) {
        case 0:
            if (datGetHp(PC_HERO) < datGetMaxHp(PC_HERO)) {
                return 1;
            }
            break;
        case 1:
            brRootGetPartyIds((u16*)members, &memberCount);
            for (j = 0; j < memberCount; j++) {
                if (datGetHp(members[j]) < datGetMaxHp(members[j])) {
                    break;
                }
            }
            if (j < memberCount) {
                return 1;
            }
            break;
        case SFL_CUP_HERO_SP:
            if (datGetSp(PC_HERO) < datGetMaxSp(PC_HERO)) {
                return 1;
            }
            break;
        case SFL_CUP_PARTY_SP:
            brRootGetPartyIds((u16*)members, &memberCount);
            for (j = 0; j < memberCount; j++) {
                if (datGetSp(members[j]) < datGetMaxSp(members[j])) {
                    break;
                }
            }
            if (j < memberCount) {
                return 1;
            }
            break;
        case SFL_CUP_CURE_HERO_POISON:
            if ((datGetBadStatusNoDown(PC_HERO) & UNIT_BADSTATUS_POISON) != 0) {
                return 1;
            }
            break;
        case SFL_CUP_CURE_PARTY_POISON:
            brRootGetPartyIds((u16*)members, &memberCount);
            for (j = 0; j < memberCount; j++) {
                if ((datGetBadStatusNoDown(members[j]) & UNIT_BADSTATUS_POISON) != 0) {
                    break;
                }
            }
            if (j < memberCount) {
                return 1;
            }
            break;
        case SFL_CUP_CUREBREAK_MESSAGE:
            break;
        case SFL_CUP_HERO_NORMAL: {
            u16 condition = datGetPhysicalCondition(PC_HERO);
            if ((u32)(condition - 3) < 3) {
                return 1;
            }
            break;
        }
        case SFL_CUP_PARTY_NORMAL:
            brRootGetPartyIds((u16*)members, &memberCount);
            for (j = 0; j < memberCount; j++) {
                u16 condition = datGetPhysicalCondition(members[j]);
                if (condition == PHYSICAL_CONDITION_TIRED || condition == PHYSICAL_CONDITION_SLIGHTLY_SICK || condition == PHYSICAL_CONDITION_SICK) {
                    break;
                }
            }
            if (j < memberCount) {
                return 1;
            }
            break;
        case SFL_CUP_HERO_GOOD: {
            u16 condition = datGetPhysicalCondition(PC_HERO);
            if (condition != PHYSICAL_CONDITION_GOOD && condition != PHYSICAL_CONDITION_GREAT) {
                return 1;
            }
            break;
        }
        case SFL_CUP_PARTY_GOOD:
            brRootGetPartyIds((u16*)members, &memberCount);
            for (j = 0; j < memberCount; j++) {
                u16 condition = datGetPhysicalCondition(members[j]);
                if (condition != PHYSICAL_CONDITION_GOOD && condition != PHYSICAL_CONDITION_GREAT) {
                    break;
                }
            }
            if (j < memberCount) {
                return 1;
            }
            break;
        case SFL_CUP_HERO_GREAT:
            if (datGetPhysicalCondition(PC_HERO) != PHYSICAL_CONDITION_GREAT) {
                return 1;
            }
            break;
        case SFL_CUP_PARTY_GREAT:
            brRootGetPartyIds((u16*)members, &memberCount);
            for (j = 0; j < memberCount; j++) {
                if (datGetPhysicalCondition(members[j]) != PHYSICAL_CONDITION_GREAT) {
                    break;
                }
            }
            if (j < memberCount) {
                return 1;
            }
            break;
        }
    }
    return 0;
}
#pragma opt_lifetimes reset
#pragma pop
// Provisional name: what 'pending' stands for: it empties the persona / non-persona entry index lists, not verified as a queue
// FUN_001f9630
void brRewardDiscardPending(void)
{
    SflResultWork* result;

    K_ASSERT(sSflResult != NULL, 0x8c);
    result = sSflResult;
    result->personaCount = 0;
    result->nonPersonaCount = 0;
}

/* Retail reconstruction spans 0x001f6630-0x001f6a5c: reward reset, card setup, and two indexed animation passes. */
#pragma opt_loop_invariants on
/* Return 1 for a matching reward of the same type: equal Persona ID for type 0, or either equal suit or equal rank
 * for type 1. Other types never match. */
// FUN_001f9680
u32 brRewardHasEntry(const SflResultEntryHeader* request)
{
    SflResultWork* work;
    SflResultEntry* entry;
    const SflResultEntryHeader* req;
    s32 i;
    s32 count;
    u32 result;

    K_ASSERT(sSflResult != NULL, 0x8c);
    work = (SflResultWork*)sSflResult;
    req = request;
    i = 0;
    count = work->entryCount;
    result = 1;
    while (i < count)
    {
        entry = &work->entries[i];
        if (entry->header.type == req->type)
        {
            switch (req->type)
            {
            case 0:
                if (entry->header.data.card.id == req->data.card.id)
                    return result;
                break;
            case 1:
                if (entry->header.data.blank.majorId == req->data.blank.majorId ||
                    entry->header.data.blank.minorId == req->data.blank.minorId)
                    return result;
                break;
            }
        }
        i++;
    }
    return 0;
}
#pragma opt_loop_invariants reset

// FUN_001f9770
void brRewardGetDismissedPersonas(u16* ids, s32* count)
{
    s32 i;
    SflResultWork* work;

    K_ASSERT(sSflResult != NULL, 0x8c);
    work = (SflResultWork*)sSflResult;
    for (i = 0; i < work->dismissedCount; i++) {
        /* Lever E.5: materialize element pointer first for base-first addu. */
        u16* src = &work->dismissedIds[i];
        ids[i] = *src;
    }
    *count = work->dismissedCount;
}

// FUN_001f9800
void brRewardGetObtainedPersonas(u16* ids, s32* count)
{
    s32 i;
    SflResultWork* work;

    K_ASSERT(sSflResult != NULL, 0x8c);
    work = (SflResultWork*)sSflResult;
    for (i = 0; i < work->obtainedCount; i++) {
        /* Lever E.5: materialize element pointer first for base-first addu. */
        u16* src = &work->obtainedIds[i];
        ids[i] = *src;
    }
    *count = work->obtainedCount;
}

// FUN_001f9890
u32 brRewardGetExpPercent(void)
{
    K_ASSERT(sSflResult != NULL, 0x8c);
    return ((SflResultWork*)sSflResult)->expPercent;
}

/* Releases the card textures the reward entries hold. */
// FUN_001f98d0
void brRewardReleaseResources(void)
{
    SflResultWork* work;
    s32 i;
    K_ASSERT(sSflResult != NULL, 0x8c);
    work = (SflResultWork*)sSflResult;
    if ((work->flags & SFL_RESULT_FLAG_CARD_TEXTURES_REQUESTED) != 0) {
        switch (work->mode) {
        case 1:
            for (i = 0; i < work->entryCount; i++) {
                SflResultEntry* entry = &work->entries[i];
                switch (entry->header.type) {
                case SFL_CARD_PERSONA:
                    gcResReleasePersonaCardTexture(entry->header.data.card.id);
                    break;
                case SFL_CARD_SUIT:
                    gcResReleaseSuitCardTexture(entry->header.data.blank.majorId,
                                  entry->header.data.blank.minorId);
                    break;
                }
            }
            work->flags |= SFL_RESULT_FLAG_CARD_TEXTURES_REQUESTED;
            work->state = 0;
            break;
        case 0:
            brRewardPrepareEntries();
            break;
        }
        work->flags &= ~0x80;
    }
}

// Provisional name: either it does not draw (state / bookkeeping) or the shots missed it
// FUN_001f99f0
void brRewardStartPersonaEntries(void)
{
    SflResultWork* work;

    K_ASSERT(sSflResult != NULL, 0x8c);
    work = (SflResultWork*)sSflResult;
    work->personaCursor = 0;
    switch (work->mode) {
    case 1:
        work->fade1Alpha = 0;
        work->fade1Timer = 0;
        work->fade1Dir = 0;
        work->flags |= SFL_RESULT_FLAG_FADE1_ACTIVE;
        break;
    }
    brRewardAnimateCurrentEntry();
    work->state = 2;
}

/* Lays out the suit card entries of the reward (spacing 220 px, turned over). */
// FUN_001f9a80
void brRewardPlaceSuitEntries(void)
{
    SflResultWork* work;
    s32 i;
    SflResultEntry* entry;
    f32 position[2];
    f32 output[3];
    f32 scale[3];
    RtQuat rotation;
    RwV3d axis;

    K_ASSERT(sSflResult != NULL, 0x8c);
    work = (SflResultWork*)sSflResult;
    work->nonPersonaCursor = 0;
    switch (work->mode) {
    case 1:
        for (i = 0; i < work->nonPersonaCount; i++) {
            u32* indexPtr = &work->nonPersonaIndices[i];

            entry = &work->entries[*indexPtr];
            scale[0] = 10.0f;
            scale[1] = 10.0f;
            scale[2] = 10.0f;
            pscModelSetAxisScale(&entry->panel, scale);
            position[0] = 320.0f + (f32)i * 220.0f;
            position[1] = 184.0f;
            pscModelScreenPosHalfPixel(&entry->panel, position, pscModelPanelScale(&entry->panel, 200.0f), output);
            output[1] += 100.0f;
            pscModelSetSpritePosition(&entry->panel, output);
            axis.x = 0.0f;
            axis.y = 1.0f;
            axis.z = 0.0f;
            RtQuatRotate(&rotation, &axis, 180.0f, rwCOMBINEREPLACE);
            pscModelSetSpriteRotation(&entry->panel, &rotation.imag.x);
        }
        work->fade2Alpha = 0;
        work->fade2Timer = 0;
        work->fade2Dir = 0;
        work->flags |= SFL_RESULT_FLAG_FADE2_ACTIVE;
        if (work->personaCount != 0) {
            work->fade1Timer = 0;
            work->fade1Dir = 1;
            work->flags |= SFL_RESULT_FLAG_FADE1_ACTIVE;
        }
        break;
    }
    brRewardApplySuitCard();
    work->state = 7;
}

/* Starts the effect on the revealed suit card (white, 1.2 scale, near the camera). */
// FUN_001f9c60
void brRewardDrawCupCardEffect(void)
{
    SflResultWork* work;
    RwRGBA color;
    RwV3d position;
    u32 index;
    SflResultEntry* entry;
    K_ASSERT(sSflResult != NULL, 0x8c);
    work = (SflResultWork*)sSflResult;
    index = work->nonPersonaIndices[work->nonPersonaCursor];
    entry = &work->entries[index];
    position = entry->panel.position;
    position.x = 0.0f;
    position.y = 120.0f;
    position.z = 200.0f;
    color.r = 0xff;
    color.g = 0xff;
    color.b = 0xff;
    color.a = 0xff;
    mdlEffectSetPackedColor(work->activeEffect, &color);
    mdlEffectSetUniformScale(work->activeEffect, 1.2f);
    mdlEffectSetChildPositionVec(work->activeEffect, &position.x);
    mdlEffectSetEulerRotation(work->activeEffect, 0.0f, 0.0f, 0.0f);
    mdlEffectCommitAndAdvance(work->activeEffect);
    mdlEffectFlushInLayer(work->activeEffect, 7);
}
