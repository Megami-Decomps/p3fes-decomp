#include "rw/rwplcore.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Panel/bpp_panel.h"
#include "Main/Battle/Panel/bp_misc.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "Battle/btlAction.h"
#include "Battle/btlUnit.h"
#include "Battle/btlOrder.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/g_data.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/bp_rootIds.h"



void bppMainDestroyEntries(void);

extern s32 bpMiscCountPartyUnits(void);
extern u16 datGetPhysicalCondition(s16 pcId);


static inline BppMainEntry* bppMainLookupEntry(u16 pcId)
{
    BppMainWork* work;
    BppMainEntry* entry;
    s32 i;
    u32 id;
    s32 entryCount;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    i = 0;
    id = pcId;
    entryCount = work->entryCount;
    for (; i < entryCount; i++) {
        entry = &work->entries[i];
        if (entry->pcId == id) {
            return entry;
        }
    }
    K_ASSERT(0, 0x19c);
    return NULL;
}

// FUN_0020ed50
void bppMainInit(BppMainWork* work)
{
    work->flags = 0;
    work->entryCount = 0;
    work->transition = 0;
    work->duration = 0;
    gBppMainWork = work;
}

// FUN_0020ed70
void bppMainEnable(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags |= 0x80;
}

// FUN_0020edc0
void bppMainShutdown(void)
{
    bppMainDestroyEntries();
    gBppMainWork = NULL;
}

/* Per-flip update of the party panels.
 * Slides the panels in/out (transition vs duration, hidden by flags 0x10/0x20/0x40), follows the playing action's
 * unit (btlOrderGetActionPlaying) to open/close the detail panel and refreshes HP/SP/status/condition per entry
 * (datGetHp, datGetSp, ... */
// FUN_0020edf0
void bppMainUpdate(void)
{
    s32 i;
    BtlAction* action;
    BppMainWork* work;
    BppMainEntry* entry;
    u32 value;
    u32 badStatus;
    s32 masked;
    u32 initialFlags;
    s32 transition;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    initialFlags = work->flags;
    if ((~initialFlags & 0x80) != 0) {
        return;
    }

    if ((initialFlags & BPP_MAIN_FLAG_HIDE_FOR_COMMAND) != 0 || (initialFlags & BPP_MAIN_FLAG_HIDE_FOR_ANALYZE) != 0 ||
        (initialFlags & BPP_MAIN_FLAG_HIDE_FOR_ACTION) != 0) {
        s32 decrement;

        decrement = work->transition;
        if (decrement > 0) {
            work->transition = decrement - 1;
        }
    } else {
        transition = work->transition;
        if (transition < work->duration) {
            work->transition = transition + 1;
        }
    }

    if ((work->flags & 2) != 0) {
        action = btlOrderGetActionPlaying();
        if (action != NULL && (work->flags & 1) != 0 &&
            action->unit->id == work->selectedId &&
            btlOrderIsRegularTurn(action) == 0) {
            BtlUnit* unit = bpMiscFindUnitById(work->selectedId);
            switch (unit->genus) {
            case UNIT_GENUS_PC:
                K_ASSERT((work->flags & 4) != 0, 0x93);
                bppPanelDeactivateDetail(&bppMainGetEntry(unit->datUnit->id)->panel);
                break;
            }
            work->flags &= ~4u;
            work->flags &= ~1u;
        } else if (action != NULL && (work->flags & 1) != 0 &&
                   action->unit->id != work->selectedId) {
            if ((work->flags & 4) != 0) {
                BtlUnit* unit = bpMiscFindUnitById(work->selectedId);

                switch (unit->genus) {
                case UNIT_GENUS_PC:
                    K_ASSERT((work->flags & 4) != 0, 0xad);
                    bppPanelDeactivateDetail(&bppMainGetEntry(unit->datUnit->id)->panel);
                    break;
                }
                work->flags &= ~4u;
            }
            work->flags &= ~1u;
            if (btlOrderIsRegularTurn(action) != 0) {
                BtlUnit* actionUnit;

                actionUnit = action->unit;
                switch (actionUnit->genus) {
                case UNIT_GENUS_PC:
                    bppPanelActivateDetail(&bppMainGetEntry(actionUnit->datUnit->id)->panel);
                    work->selectedDatId = action->unit->datUnit->id;
                    work->flags |= 4;
                    break;
                }
                work->selectedId = action->unit->id;
                work->flags |= 1;
            }
        } else if (action != NULL && (~work->flags & 1) != 0 &&
                   btlOrderIsRegularTurn(action) != 0) {
            BtlUnit* actionUnit;

            actionUnit = action->unit;
            switch (actionUnit->genus) {
            case UNIT_GENUS_PC:
                bppPanelActivateDetail(&bppMainGetEntry(actionUnit->datUnit->id)->panel);
                work->selectedDatId = action->unit->datUnit->id;
                work->flags |= 4;
                break;
            }
            work->selectedId = action->unit->id;
            work->flags |= 1;
        }
    }

    for (i = 0; i < work->entryCount; i++) {
        entry = &work->entries[i];
        value = datGetHp(entry->pcId);
        if (entry->lastHp != value) {
            entry->lastHp = value;
            bppPanelSetHp(&entry->panel, value);
        }
        value = datGetSp(entry->pcId);
        if (entry->lastSp != value) {
            entry->lastSp = value;
            bppPanelSetSp(&entry->panel, value);
        }
        badStatus = datGetBadStatusNoDown(entry->pcId);
        masked = badStatus & UNIT_BADSTATUS_STATUS_MASK;
        if (entry->lastBadStatus != (u32)masked) {
            entry->lastBadStatus = masked;
            bppPanelSetBadStatus(&entry->panel, badStatus);
        }
        value = datGetPhysicalCondition(entry->pcId);
        if (entry->lastCondition != value) {
            entry->lastCondition = value;
            bppPanelSetCondition(&entry->panel, value);
        }
    }
}

/* Draw the party panels.
 * Staggers the alpha of each entry by its index and the transition, then
 * bppPanelSetPrimaryAnimation/SecondaryAnimation + the two draw calls per entry. */
// FUN_0020f260
void bppMainDraw(void)
{
    BppMainWork* work;
    BppMainEntry* entry;
    f32 alpha;
    u32 transition;
    s32 i;
    s32 reverse;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    if ((~work->flags & 0x80) != 0) {
        return;
    }
    for (i = 0; i < work->entryCount; i++) {
        entry = &work->entries[i];
        reverse = (work->entryCount - 1 - i) * 2;
        transition = work->transition;
        if ((s32)transition < reverse) {
            alpha = 0.0f;
        } else if ((s32)transition < reverse + 6) {
            alpha = (f32)((s32)transition - reverse) / 6.0f;
        } else {
            alpha = 1.0f;
        }
        bppPanelSetPrimaryAnimation(alpha, &entry->panel);
        bppPanelSetSecondaryAnimation(1.0f, &entry->panel);
        bppPanelUpdateLayout(&entry->panel);
        bppPanelRenderQuads(&entry->panel);
    }
}

// FUN_0020f3b0
void bppMainCreateEntries(void)
{
    BppMainWork* work;
    BppMainEntry* entry;
    s32 count;
    s32 oldDuration;
    s32 transition;
    s32 i;
    /* Retail's view in this function (config/retail_view_allowlist.txt): a void* panel and a u16 id, which schedules the panel address before the id load. */
    extern void bppPanelInit(void* panel, u16 pcId);

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    count = bpMiscCountPartyUnits();
    for (i = 0; i < count; i++) {
        entry = &work->entries[i];
        entry->flags = 0;
        entry->pcId = bpMiscGetPartyUnitCharId(i);
        entry->lastHp = 0xffffffff;
        entry->lastSp = 0xffffffff;
        entry->lastBadStatus = 0xffffffff;
        entry->lastCondition = 0xffffffff;
    }
    oldDuration = work->duration;
    transition = work->transition;
    work->duration = (count - 1) * 2 + 6;
    if (oldDuration != 0) {
        work->transition =
            (transition * (s32)work->duration) / oldDuration;
    } else {
        work->transition = 0;
    }
    work->entryCount = count;
    for (i = 0; i < work->entryCount; i++) {
        entry = &work->entries[i];
        bppPanelInit(&entry->panel, (u16)entry->pcId);
        entry->panel.originX = 476.0f;
        entry->panel.originY = (f32)i * 100.0f + 4.0f;
        entry->panel.maxHp =
            datGetMaxHp(entry->pcId) & 0xffff;
        entry->panel.maxSp =
            datGetMaxSp(entry->pcId) & 0xffff;
    }
    work->flags |= 2;
}

/* Rebuild the party panels and restore the open detail panel.
 * bppMainDestroyEntries (destroy), bppMainCreateEntries (create), then re-shows the detail of the selected party member if
 * still present. */
// FUN_0020f570
void bppMainRebuildEntries(void)
{
    BppMainWork* work;
    s32 count;
    s32 i;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    bppMainDestroyEntries();
    bppMainCreateEntries();
    if ((work->flags & 4) != 0) {
        count = bpMiscCountPartyUnits();
        for (i = 0; i < count; i++) {
            if (work->selectedDatId == (u16)bpMiscGetPartyUnitCharId(i)) {
                break;
            }
        }
        if (i == count) {
            work->flags &= ~4u;
            work->flags &= ~1u;
        } else {
            bppPanelShow(&bppMainGetEntry(work->selectedDatId)->panel);
        }
    }
}

// FUN_0020f680
void bppMainDestroyEntries(void)
{
    BppMainWork* work;
    s32 i;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    for (i = 0; i < work->entryCount; i++) {
        bppPanelDestroy(&work->entries[i].panel);
    }
    work->entryCount = 0;
    work->flags &= ~2u;
}

/* measured: bppMainGetEntry nd 55 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020f720
BppMainEntry* bppMainGetEntry(u16 pcId)
{
    return bppMainLookupEntry(pcId);
}
#pragma pop

/* measured: bppMainRequestStatusRefresh nd 59 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020f7d0
void bppMainRequestStatusRefresh(u16 pcId)
{
    BppMainEntry* entry;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    entry = bppMainLookupEntry(pcId);
    entry->flags |= 1;
    bppPanelRequestStatusRefresh(&entry->panel);
}
#pragma pop

/* measured: bppMainCancelStatusRefresh nd 59 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020f8b0
void bppMainCancelStatusRefresh(u16 pcId)
{
    BppMainEntry* entry;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    entry = bppMainLookupEntry(pcId);
    entry->flags &= ~1u;
    bppPanelCancelStatusRefresh(&entry->panel);
}
#pragma pop

/* measured: bppMainStartDamageFlash nd 55 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
/* Starts the damage flash (red tint and shake) of party member pcId's panel: bppPanelStartDamageFlash. */
// FUN_0020f9a0
void bppMainStartDamageFlash(s16 pcId)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    bppPanelStartDamageFlash(&bppMainLookupEntry(pcId)->panel);
}
#pragma pop

/* measured: bppMainEnableActionOverlay nd 55 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020fa80
void bppMainEnableActionOverlay(u16 pcId)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    bppPanelEnableActionOverlay(&bppMainLookupEntry(pcId)->panel);
}
#pragma pop

/* measured: bppMainDisableActionOverlay nd 55 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020fb60
void bppMainDisableActionOverlay(u16 pcId)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    bppPanelDisableActionOverlay(&bppMainLookupEntry(pcId)->panel);
}
#pragma pop


// Provisional name: bit 0x10 of BppMainWork.flags slides the panels out; 'ForCommand' covers three different callers (R1 order view, the two command tutorials, bcmUpdate) and no field trace caught the bit change
// FUN_0020fc40
void bppMainHideForCommand(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags |= BPP_MAIN_FLAG_HIDE_FOR_COMMAND;
}

// Provisional name: 'ForCommand' = flag 0x10 reading: three different callers (R1 order view, the two command tutorials, bcmUpdate) and no field trace caught the bit change
// FUN_0020fc90
void bppMainShowForCommand(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags &= ~BPP_MAIN_FLAG_HIDE_FOR_COMMAND;
}
// Provisional name: never ran; 'Analyze' reading of flag 0x20 comes from its callers bpRootBeginAnalyze/BeginFullAnalysis
// FUN_0020fce0
void bppMainHideForAnalyze(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags |= BPP_MAIN_FLAG_HIDE_FOR_ANALYZE;
}

// Provisional name: never ran; mirror
// FUN_0020fd30
void bppMainShowForAnalyze(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags &= ~BPP_MAIN_FLAG_HIDE_FOR_ANALYZE;
}

// FUN_0020fd80
void bppMainHideForAction(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags |= BPP_MAIN_FLAG_HIDE_FOR_ACTION;
}

// FUN_0020fdd0
void bppMainShowForAction(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags &= ~BPP_MAIN_FLAG_HIDE_FOR_ACTION;
}


#include "Main/Battle/Cmd/bsa_main.h"

