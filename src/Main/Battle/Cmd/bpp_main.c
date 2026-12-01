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



void bppMain0020f680(void);
u8* bppMain0020f720(u16 pcId);

extern s32 bpMisc001ff5b0(void);
extern u16 datGetPhysicalCondition(s16 pcId);
extern void func_0022c720(void* panel, u16 pcId);
extern void func_0022c850(void* panel);
extern void func_0022c8a0(void* panel);
extern void func_0022df10(void* panel);
extern void func_0022e780(void* panel);
extern void func_0022e900(void* panel, u32 value);
extern void func_0022e9a0(void* panel, u32 value);
extern void func_0022f1c0(void* panel, u32 value);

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

// FUN_0020ed70
void bppMain0020ed70(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags |= 0x80;
}

// FUN_0020edc0
void bppMain0020edc0(void)
{
    bppMain0020f680();
    gBppMainWork = NULL;
}

/* Removing this worsens bppMain0020edf0 (nd135 -> nd794) - measured W161. */
#pragma optimization_level 1
// FUN_0020edf0 NONMATCHING
void bppMain0020edf0(void)
{
    // Residual: nd 2 of 281, the order of two loads in the selected-id test (retail loads work->selectedId
    // into actionId before the action->unit->id chain, ours schedules the chain first). Both fields are u32
    // words (lw/lw), so no conversion node can reorder them. Measured: assignment inside the comparison in
    // either operand order (2), a (u32) cast (2), a nested if (1, wrong branch layout), direct work->selectedId
    // (9), `|| 1` split (1). A single-use inline getter for selectedId gives 0 but is a one-off steering helper
    // (rejected); the old matched form used a comma operator.
    s32 i;
    BtlAction* action;
    BppMainWork* work;
    BppMainEntry* entry;
    u32 value;
    u32 badStatus;
    s32 masked;
    u32 actionId;
    u32 flags;
    u32 initialFlags;
    s32 transition;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    initialFlags = work->flags;
    if ((~initialFlags & 0x80) != 0) {
        return;
    }

    if ((initialFlags & 0x10) != 0 || (initialFlags & 0x20) != 0 ||
        (initialFlags & 0x40) != 0) {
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
            func_0029b0c0(action) == 0) {
            BtlUnit* unit = func_001ff430(work->selectedId);
            switch (unit->genus) {
            case 0:
                K_ASSERT((work->flags & 4) != 0, 0x93);
                bppPanelDeactivateDetail((BppPanelWork*)(
                    bppMain0020f720(unit->datUnit->id) + 0x20));
                break;
            }
            work->flags &= ~4u;
            work->flags &= ~1u;
        } else if (action != NULL && ((flags = work->flags) & 1) != 0 &&
                   ((actionId = work->selectedId) != action->unit->id)) {
            if ((flags & 4) != 0) {
                BtlUnit* unit = func_001ff430(actionId);

                switch (unit->genus) {
                case 0:
                    K_ASSERT((work->flags & 4) != 0, 0xad);
                    bppPanelDeactivateDetail((BppPanelWork*)(
                        bppMain0020f720(unit->datUnit->id) + 0x20));
                    break;
                }
                work->flags &= ~4u;
            }
            work->flags &= ~1u;
            if (func_0029b0c0(action) != 0) {
                BtlUnit* actionUnit;

                actionUnit = action->unit;
                switch (actionUnit->genus) {
                case 0:
                    bppPanelActivateDetail((BppPanelWork*)(
                        bppMain0020f720(actionUnit->datUnit->id) + 0x20));
                    work->selectedDatId = action->unit->datUnit->id;
                    work->flags |= 4;
                    break;
                }
                work->selectedId = action->unit->id;
                work->flags |= 1;
            }
        } else if (action != NULL && (~work->flags & 1) != 0 &&
                   func_0029b0c0(action) != 0) {
            BtlUnit* actionUnit;

            actionUnit = action->unit;
            switch (actionUnit->genus) {
            case 0:
                bppPanelActivateDetail((BppPanelWork*)(
                    bppMain0020f720(actionUnit->datUnit->id) + 0x20));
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
        if (entry->value10 != value) {
            entry->value10 = value;
            func_0022e900(&entry->panel[0], value);
        }
        value = datGetSp(entry->pcId);
        if (entry->value14 != value) {
            entry->value14 = value;
            func_0022e9a0(&entry->panel[0], value);
        }
        badStatus = datGetBadStatusNoDown(entry->pcId);
        masked = badStatus & 0xfffff;
        if (entry->value18 != (u32)masked) {
            entry->value18 = masked;
            func_0022f1c0(&entry->panel[0], badStatus);
        }
        value = datGetPhysicalCondition(entry->pcId);
        if (entry->value1c != value) {
            entry->value1c = value;
            func_0022e780(&entry->panel[0]);
        }
    }
}
#pragma optimization_level 2

// FUN_0020f260
void bppMain0020f260(void)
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
        bppPanelSetPrimaryAnimation(alpha, (BppPanelWork*)entry->panel);
        bppPanelSetSecondaryAnimation(1.0f, (BppPanelWork*)entry->panel);
        func_0022c8a0(entry->panel);
        func_0022df10(entry->panel);
    }
}

// FUN_0020f3b0
void bppMain0020f3b0(void)
{
    BppMainWork* work;
    BppMainEntry* entry;
    s32 count;
    s32 oldDuration;
    s32 transition;
    s32 i;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    count = bpMisc001ff5b0();
    for (i = 0; i < count; i++) {
        entry = &work->entries[i];
        entry->flags = 0;
        entry->pcId = FUN_001FF630(i);
        entry->value10 = 0xffffffff;
        entry->value14 = 0xffffffff;
        entry->value18 = 0xffffffff;
        entry->value1c = 0xffffffff;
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
        func_0022c720(&entry->panel[0], (u16)entry->pcId);
        entry->unk_530 = 0x43ee0000;
        entry->unk_534 = (f32)i * 100.0f + 4.0f;
        entry->maxHp =
            datGetMaxHp(entry->pcId) & 0xffff;
        entry->sp =
            func_0016c670(entry->pcId) & 0xffff;
    }
    work->flags |= 2;
}

// FUN_0020f570
void bppMain0020f570(void)
{
    BppMainWork* work;
    s32 count;
    s32 i;
    u8* bppMain0020f720();

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    bppMain0020f680();
    bppMain0020f3b0();
    if ((work->flags & 4) != 0) {
        count = bpMisc001ff5b0();
        for (i = 0; i < count; i++) {
            if (work->selectedDatId == (u16)FUN_001FF630(i)) {
                break;
            }
        }
        if (i == count) {
            work->flags &= ~4u;
            work->flags &= ~1u;
        } else {
            bppPanelShow((BppPanelWork*)(
                bppMain0020f720(work->selectedDatId) + 0x20));
        }
    }
}

// FUN_0020f680
void bppMain0020f680(void)
{
    BppMainWork* work;
    s32 i;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    work = gBppMainWork;
    for (i = 0; i < work->entryCount; i++) {
        func_0022c850(&work->entries[i].panel[0]);
    }
    work->entryCount = 0;
    work->flags &= ~2u;
}

/* measured: bppMain0020f720 nd 55 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020f720
u8* bppMain0020f720(u16 pcId)
{
    return (u8*)bppMainLookupEntry(pcId);
}
#pragma pop

/* measured: bppMain0020f7d0 nd 59 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020f7d0
void bppMain0020f7d0(u16 pcId)
{
    BppMainEntry* entry;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    entry = bppMainLookupEntry(pcId);
    entry->flags |= 1;
    bppPanelRequestStatusRefresh((BppPanelWork*)entry->panel);
}
#pragma pop

/* measured: bppMain0020f8b0 nd 59 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020f8b0
void bppMain0020f8b0(u16 pcId)
{
    BppMainEntry* entry;

    K_ASSERT(gBppMainWork != NULL, 0x43);
    entry = bppMainLookupEntry(pcId);
    entry->flags &= ~1u;
    bppPanelCancelStatusRefresh((BppPanelWork*)entry->panel);
}
#pragma pop

/* measured: bppMain0020f9a0 nd 55 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020f9a0
void bppMain0020f9a0(s16 pcId)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    bppPanelRequestHide((BppPanelWork*)bppMainLookupEntry(pcId)->panel);
}
#pragma pop

/* measured: bppMain0020fa80 nd 55 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020fa80
void bppMain0020fa80(u16 pcId)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    bppPanelEnableActionOverlay((BppPanelWork*)bppMainLookupEntry(pcId)->panel);
}
#pragma pop

/* measured: bppMain0020fb60 nd 55 -> 0; hoist typed lookup invariants at level 2. */
#pragma push
#pragma optimization_level 2
#pragma opt_loop_invariants on
// FUN_0020fb60
void bppMain0020fb60(u16 pcId)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    bppPanelDisableActionOverlay((BppPanelWork*)bppMainLookupEntry(pcId)->panel);
}
#pragma pop


// FUN_0020fc40
void bppMain0020fc40(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags |= 0x10;
}

// FUN_0020fc90
void bppMain0020fc90(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags &= 0xffffffef;
}
// FUN_0020fce0
void bppMain0020fce0(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags |= 0x20;
}

// FUN_0020fd30
void bppMain0020fd30(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags &= 0xffffffdf;
}

// FUN_0020fd80
void bppMain0020fd80(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags |= 0x40;
}

// FUN_0020fdd0
void bppMain0020fdd0(void)
{
    K_ASSERT(gBppMainWork != NULL, 0x43);
    gBppMainWork->flags &= 0xffffffbf;
}


#include "Main/Battle/Cmd/bsa_main.h"

// FUN_0020FE20
void bsaMain0020fe20(BsaWork* work)
{
    work->voice.flags = 0;
}
