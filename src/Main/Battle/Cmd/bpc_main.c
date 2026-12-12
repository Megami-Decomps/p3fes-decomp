#include "Main/Battle/Data/datCalc.h"
#include "Battle/btlTargetGeometry.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Main/Battle/Panel/bp_misc.h"
#include "Utils.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Battle/battle.h"
#include "Battle/btlUnit.h"
#include "Main/Battle/Data/datCalcAffinity.h"
#include "Battle/btlAction.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "Main/Battle/Cmd/bpc_main.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "frFont.h"
#include "h_snd.h"
#include "libm.h"
#include "Kernel/Kwln/kwln.h"
#include "GameIds/elementIds.h"
#include "GameIds/skillIds.h"
#include "pcId.h"
#include "Main/Battle/Data/datUnit.h"
#include "frFontIds.h"
#include "Event/Fcl/fclRound2Ids.h"


extern const char sBpcMainSourceFile[];

typedef unsigned int uint;
typedef unsigned int ulong;

extern const char* datPersonaGetFullName(s16 id);


extern u32 datIsCharIdBitSet(u16 charId);
extern int printf(const char* format, ...);




/* High-gap entry points; declarations keep cross-calls typed under MWCC. */
void bpcApplySelection(void);
void bpcUpdateAffinitySprites(void);
void bpcPopulateEntries(void);
void bpcClassifyEntries(void);
void bpcDraw(void);
void bpcApplySelection(void);
void bpcUpdateAffinitySprites(void);
void bpcInitEntry(BpcUnitEntry *entry, u32 unitId);
void bpcSetEntryEnter(BpcUnitEntry *entry);
void bpcSetEntryExit(BpcUnitEntry *entry);
void bpcSetEntrySelect(BpcUnitEntry *entry);
void bpcPopulateEntries(void);
BpcUnitEntry *bpcFindEntryByUnitId(u32 unitId);
void bpcClassifyEntries(void);
void bpcDraw(void);




// FUN_00242C40
void bpcInit(BpcWork* work)
{
    work->flags = 0;
    work->selectedCount = 0;
    work->blinkTimer = 0;
    gBpcWork = work;
}

// FUN_00242C60
void bpcShutdown(void)
{
    BpcWork* work;

    K_ASSERT(gBpcWork != NULL, 0x97);
    work = gBpcWork;
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) != 0) {
        frFontListReleaseWhenFaded(work->descriptionLine);
    }
    gBpcWork = NULL;
}



#pragma push
#pragma opt_loop_invariants on
// FUN_00242CC0
void bpcUpdate(void)
{
    // measured: opt_loop_invariants on nd 4 -> 0.

    s32 i;
    s32 matchIdx;
    s32 entryCount;
    BpcWork *work;
    u32 countOrMode;
    u32 invFlags;
    BtlUnit *unit;
    u32 projectedOk;
    u32 flags;
    BpcUnitEntry *entry;
    RwV3d projected;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    bpResGetTexture(2);
    bpResGetTexture(1);
    bpResGetTexture(5);
    bpResGetTexture(3);
    if (((~work->flags & 1) == 0) || ((~work->flags & 0x20) == 0))
    {
        if (work->blinkTimer < 0x3b)
        {
            work->blinkTimer++;
        }
        else
        {
            work->blinkTimer = 0;
        }
        for (i = 0; countOrMode = work->entryCount, i < (s32)countOrMode; i++)
        {
            entry = &work->entries[i];
            countOrMode = work->mode;
            switch (countOrMode)
            {
            case 0:
            case 1:
                matchIdx = 0;
                {
                    u32 selectedCount = work->selectedCount;
                    while (matchIdx < (s32)selectedCount)
                    {
                        if (work->selectedIds[matchIdx] == entry->unitId)
                            break;
                        matchIdx++;
                    }
                    if (((~entry->flags & 0x20) != 0) && (matchIdx == (s32)selectedCount))
                        continue;
                }
                break;
            case 2:
                invFlags = ~entry->flags;
                if ((invFlags & BPC_ENTRY_SINGLE_SELECTED) != 0 &&
                    (invFlags & BPC_ENTRY_EXITING) != 0 &&
                    (invFlags & BPC_ENTRY_UNANALYZED) != 0)
                {
                    continue;
                }
                break;
            }

            flags = entry->flags;
            if ((flags & BPC_ENTRY_ENTERING) != 0)
            {
                if (entry->animTimer < 10)
                    entry->animTimer++;
                else
                    entry->flags = flags & ~0x10u;
            }
            else if ((flags & BPC_ENTRY_EXITING) != 0)
            {
                if (entry->animTimer < 10)
                    entry->animTimer++;
                else
                    entry->flags = flags & ~0x20u;
            }
            else if ((flags & BPC_ENTRY_SELECT_ANIM) != 0)
            {
                if (entry->animTimer < 4)
                    entry->animTimer++;
                else
                    entry->flags = flags & ~0x200u;
            }

            switch (work->mode)
            {
            case BPC_MODE_ANALYZE:
                if ((entry->flags & BPC_ENTRY_UNANALYZED) != 0)
                {
                    u32 iconIdx;
                    for (iconIdx = 0; (s32)iconIdx < 3; iconIdx++)
                    {
                        if (entry->slotKind < 0)
                            K_Assert(sBpcMainSourceFile, 0xff);
                        if (entry->slotKind >= 3)
                            K_Assert(sBpcMainSourceFile, 0x100);
                        if ((s32)iconIdx == entry->slotKind)
                        {
                            s32 *timer = &entry->iconTimers[iconIdx];
                            if (*timer < 10)
                                *timer = *timer + 1;
                        }
                        else
                        {
                            s32 *timer = &entry->iconTimers[iconIdx];
                            if (*timer > 0)
                                *timer = *timer - 1;
                        }
                    }
                }
                break;
            }

            unit = bpMiscFindUnitById(entry->unitId);
            entry->hp = datCalcGetHp(unit->datUnit) & 0xffff;
            entry->maxHp = datCalcGetMaxHp(unit->datUnit) & 0xffff;
            btlUnitGetModelCenterWorld(unit, &projected);
            entry->flags &= ~0x40u;
            projectedOk = btlTargetFindInRange(&projected, &entry->screenPos);
            if (projectedOk == 0)
            {
                entry->flags |= BPC_ENTRY_PROJECTION_FAILED;
            }
            entry->screenPos.y += 20.0f;
        }
        if ((work->flags & BPC_FLAG_EXITING) != 0)
        {
            entryCount = 0;
            while (entryCount < (s32)work->entryCount)
            {
                if ((work->entries[entryCount].flags & BPC_ENTRY_EXITING) != 0)
                    break;
                entryCount++;
            }
            if (entryCount == (s32)work->entryCount)
            {
                work->flags &= ~0x20u;
            }
        }
        if (((~work->flags & 1) == 0) || ((~work->flags & 0x20) == 0))
        {
            bpcDraw();
        }
    }
}
#pragma pop



/* measured: bpcDrawEntries nd 1835 -> 0 with opt_lifetimes on; opt_loop_invariants must stay off (it hoists the
 * modifier loop's triangle hook, which retail reloads each iteration: nd 162 -> 0 without it). */
#pragma push
#pragma opt_lifetimes on
// FUN_00243150
void bpcDrawEntries(void)
{
    BpcWork* work;
    void* orderAtlas;
    void* statusAtlas;
    void* cursorAtlas;
    void* affinityAtlas;
    s32 i;
    BpcUnitEntry* entry;
    void* frame;
    /* The mode-specific and description sprites bind their rasters through their own hook pointers, set after
       the frame lookup (retail re-forms both addresses there instead of reusing the function-level ones). */

    K_ASSERT(gBpcWork != NULL, 0x97);
    work = gBpcWork;
    orderAtlas = bpResGetTexture(2);
    statusAtlas = bpResGetTexture(1);
    cursorAtlas = bpResGetTexture(5);
    affinityAtlas = bpResGetTexture(3);
    if ((~work->flags & 1) == 0 || (~work->flags & 0x20) == 0) {
        if ((~work->flags & 0x100) != 0) {
            bpcDraw();
        }
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
        RwRenderStateSet(rwRENDERSTATECULLMODE, 2);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
        for (i = 0; i < (s32)work->entryCount; i++) {
            entry = &work->entries[i];
            switch (work->mode) {
            case 0:
            case 1: {
                s32 matchIdx = 0;
                u32 selectedCount = work->selectedCount;
                while (matchIdx < (s32)selectedCount) {
                    u32* selectedId = &work->selectedIds[matchIdx];
                    if (*selectedId == entry->unitId) {
                        break;
                    }
                    matchIdx++;
                }
                if ((~entry->flags & 0x20) != 0 && matchIdx == (s32)selectedCount) {
                    continue;
                }
                break;
            }
            case BPC_MODE_ANALYZE:
                if ((~entry->flags & 0x400) != 0 && (~entry->flags & 0x20) != 0 && (~entry->flags & 0x80) != 0) {
                    continue;
                }
                break;
            }
            if ((entry->flags & BPC_ENTRY_PROJECTION_FAILED) != 0) {
                continue;
            }
            if ((entry->flags & BPC_ENTRY_REFLECT_BADGE) != 0) {
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(statusAtlas, 0x2c)));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
                {
                    RwIm2DRenderTriangle(entry->sprites[5].vertices, 4, 0, 1, 2);
                    RwIm2DRenderTriangle(entry->sprites[5].vertices, 4, 0, 2, 3);
                }
            }
            frame = bpTexGetFrame(statusAtlas, 2);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            {
                RwIm2DRenderTriangle(entry->sprites[2].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->sprites[2].vertices, 4, 0, 2, 3);
            }
            switch (work->mode) {
            case 0:
            case 1:
                frame = bpTexGetFrame(statusAtlas, 4);
                break;
            case BPC_MODE_ANALYZE:
                frame = bpTexGetFrame(orderAtlas, 0x37);
                break;
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
            {
                RwIm2DRenderTriangle(entry->sprites[1].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->sprites[1].vertices, 4, 0, 2, 3);
            }
            switch (work->mode) {
            case BPC_MODE_ANALYZE:
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(statusAtlas, 8)));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
                {
                    RwIm2DRenderTriangle(entry->targetSprites[1].vertices, 4, 0, 1, 2);
                    RwIm2DRenderTriangle(entry->targetSprites[1].vertices, 4, 0, 2, 3);
                }
                break;
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(statusAtlas, 3)));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            {
                RwIm2DRenderTriangle(entry->sprites[0].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->sprites[0].vertices, 4, 0, 2, 3);
            }
            if ((entry->flags & BPC_ENTRY_THIRD_EYE_DEFENSE) != 0) {
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(statusAtlas, 0x45)));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                {
                    RwIm2DRenderTriangle(entry->sprites[6].vertices, 4, 0, 1, 2);
                    RwIm2DRenderTriangle(entry->sprites[6].vertices, 4, 0, 2, 3);
                }
            }
            switch (work->mode) {
            case 0:
            case 1:
                frame = bpTexGetFrame(statusAtlas, 1);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RwIm2DRenderTriangle(entry->sprites[4].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->sprites[4].vertices, 4, 0, 2, 3);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(cursorAtlas, 4)));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RwIm2DRenderTriangle(entry->sprites[3].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->sprites[3].vertices, 4, 0, 2, 3);
                break;
            case BPC_MODE_ANALYZE:
                frame = bpTexGetFrame(orderAtlas, 0x3d);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RwIm2DRenderTriangle(entry->targetSprites[0].vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->targetSprites[0].vertices, 4, 0, 2, 3);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(orderAtlas, 0x39)));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                RwIm2DRenderTriangle(entry->selectionSprite.vertices, 4, 0, 1, 2);
                RwIm2DRenderTriangle(entry->selectionSprite.vertices, 4, 0, 2, 3);
                break;
            }
        }
        if ((work->flags & BPC_FLAG_SINGLE_TARGET) != 0 && (~work->flags & 0x80) != 0) {
            frame = bpTexGetFrame(statusAtlas, 0);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(work->descriptionSprites[3].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->descriptionSprites[3].vertices, 4, 0, 2, 3);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(bpTexGetFrame(statusAtlas, 0x43)));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(work->descriptionSprites[0].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->descriptionSprites[0].vertices, 4, 0, 2, 3);
            RwIm2DRenderTriangle(work->descriptionSprites[1].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->descriptionSprites[1].vertices, 4, 0, 2, 3);
            RwIm2DRenderTriangle(work->descriptionSprites[2].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->descriptionSprites[2].vertices, 4, 0, 2, 3);
            frFontDrawListEx(work->descriptionLine, 1, 0);
            frame = bpTexGetFrame(statusAtlas, 0x42);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
            RwIm2DRenderTriangle(work->descriptionSprites[4].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->descriptionSprites[4].vertices, 4, 0, 2, 3);
            RwIm2DRenderTriangle(work->descriptionSprites[5].vertices, 4, 0, 1, 2);
            RwIm2DRenderTriangle(work->descriptionSprites[5].vertices, 4, 0, 2, 3);
            if ((work->flags & BPC_FLAG_SUPPORT_SCAN) != 0) {
                switch (work->affinityStates[0]) {
                case 1:
                case BPC_MODIFIER_DOWN_ICON:
                    frame = bpTexGetFrame(statusAtlas, 0x3b);
                    break;
                case 0:
                    frame = bpTexGetFrame(statusAtlas, 0x3c);
                    break;
                }
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                {
                    RwIm2DRenderTriangle(work->affinitySprites[0].vertices, 4, 0, 1, 2);
                    RwIm2DRenderTriangle(work->affinitySprites[0].vertices, 4, 0, 2, 3);
                }
                switch (work->affinityStates[1]) {
                case 1:
                case BPC_MODIFIER_DOWN_ICON:
                    frame = bpTexGetFrame(statusAtlas, 0x3d);
                    break;
                case 0:
                    frame = bpTexGetFrame(statusAtlas, 0x3e);
                    break;
                }
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                {
                    RwIm2DRenderTriangle(work->affinitySprites[1].vertices, 4, 0, 1, 2);
                    RwIm2DRenderTriangle(work->affinitySprites[1].vertices, 4, 0, 2, 3);
                }
                switch (work->affinityStates[2]) {
                case 1:
                case BPC_MODIFIER_DOWN_ICON:
                    frame = bpTexGetFrame(statusAtlas, 0x3f);
                    break;
                case 0:
                    frame = bpTexGetFrame(statusAtlas, 0x40);
                    break;
                }
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                {
                    RwIm2DRenderTriangle(work->affinitySprites[2].vertices, 4, 0, 1, 2);
                    RwIm2DRenderTriangle(work->affinitySprites[2].vertices, 4, 0, 2, 3);
                }
                for (i = 0; i < 3; i++) {
                    u32* state = &work->affinityStates[i];
                    switch (*state) {
                    case 1:
                        frame = bpTexGetFrame(affinityAtlas, 0x11);
                        break;
                    case 2:
                        frame = bpTexGetFrame(affinityAtlas, 0x12);
                        break;
                    case 0:
                        frame = bpTexGetFrame(statusAtlas, 0x41);
                        break;
                    }
                    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, bpTexGetFrameRaster(frame));
                    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                    {
                        BcmPanelSlot* sprite = &work->modifierSprites[i];
                        RwIm2DRenderTriangle(sprite->vertices, 4, 0, 1, 2);
                        RwIm2DRenderTriangle(sprite->vertices, 4, 0, 2, 3);
                    }
                }
            }
        }
    }
}
#pragma pop



// FUN_00244120
void bpcAddSelectedUnit(u32 unitId)
{
    BpcWork *work;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    if ((s32)work->selectedCount >= 10)
    {
        K_Assert(sBpcMainSourceFile, 0x251);
    }
    work->selectedIds[work->selectedCount] = unitId;
    work->selectedCount++;
}



#pragma push
#pragma opt_loop_invariants on
/* Start the cursor panel for the skill set with bpcSetSkillId (mode 0/1 or 2 for analysis).
 * Asserts selectedCount > 0 and no description line, resets flags 2..0x100, mode = 2 for SKILL_SUPPORT_SCAN /
 * SKILL_ANALYZE else the argument, reads Fuuka's skills (SKILL_SUPPORT_SCAN, SKILL_THIRD_EYE) for flags 4/8, creates
 * the skill description line, ... */
// FUN_002441B0
void bpcStartSelection(u32 mode)
{
    BpcWork* work;
    void* statusAtlas;
    void* frame;
    DatPersonaWork* persona;
    u16* skills;
    BtlUnit* unit;
    const char* name;
    s32 skillCount;
    s32 count;
    s32 i;
    s32 skillIndex;
    s32 j;

    K_ASSERT(gBpcWork != NULL, 0x97);
    work = gBpcWork;
    bpResGetTexture(2);
    statusAtlas = bpResGetTexture(1);
    bpResGetTexture(5);
    K_ASSERT((~work->flags & 2) != 0, 0x269);
    K_ASSERT((s32)work->selectedCount > 0, 0x26a);
    printf("%d\n", mode);
    work->flags &= ~4u;
    work->flags &= ~8u;
    work->flags &= ~0x10u;
    work->flags &= ~0x20u;
    work->flags &= ~2u;
    work->flags &= ~0x100u;
    if (work->selectedCount == 1)
        work->flags |= BPC_FLAG_SINGLE_TARGET;
    if (work->skillId == SKILL_SUPPORT_SCAN || work->skillId == SKILL_ANALYZE)
        work->mode = 2;
    else
        work->mode = mode;
    switch (bpMiscGetSupportKind())
    {
    case 1:
        persona = datPersonaGetByPcId(PC_FUUKA);
        skills = datPersonaGetSkills(persona);
        skillCount = datPersonaCountValidSkills(persona);
        for (skillIndex = 0; skillIndex < skillCount; skillIndex++)
        {
            if (skills[skillIndex] == SKILL_SUPPORT_SCAN)
                break;
        }
        if (skillIndex < skillCount)
            work->flags |= BPC_FLAG_SUPPORT_SCAN;
        for (skillIndex = 0; skillIndex < skillCount; skillIndex++)
        {
            if (skills[skillIndex] == SKILL_THIRD_EYE)
                break;
        }
        if (skillIndex < skillCount)
            work->flags |= BPC_FLAG_THIRD_EYE;
        break;
    }
    if (work->flags & BPC_FLAG_SINGLE_TARGET)
    {
        unit = bpMiscFindUnitById(work->selectedIds[0]);
        if (work->flags & BPC_FLAG_SUPPORT_SCAN)
            bpcUpdateAffinitySprites();
        switch (unit->genus)
        {
        case UNIT_GENUS_PC:
            name = datPersonaGetFullName(unit->datUnit->id);
            break;
        case UNIT_GENUS_EC:
            name = gDatCharNames[unit->datUnit->id].text;
            break;
        }
        frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
        frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
        work->descriptionLine = frFontCreateTextList(name, 2, 6, 0, NULL);
        frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
        frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
        frame = bpTexGetFrame(statusAtlas, 0x43);
        bpTexSetQuadFrame(work->descriptionSprites[0].vertices, frame);
        bpTexSetQuadFrameMode(work->descriptionSprites[1].vertices, frame, 1);
        bpTexSetQuadFrame(work->descriptionSprites[2].vertices, bpTexGetFrame(statusAtlas, 0x44));
        bpTexSetQuadFrame(work->descriptionSprites[3].vertices, bpTexGetFrame(statusAtlas, 0));
        frame = bpTexGetFrame(statusAtlas, 0x42);
        bpTexSetQuadFrame(work->descriptionSprites[4].vertices, frame);
        bpTexSetQuadFrame(work->descriptionSprites[5].vertices, frame);
    }
    for (i = 0; i < (s32)work->selectedCount; i++)
    {
        unit = bpMiscFindUnitById(work->selectedIds[i]);
        switch (unit->genus)
        {
        case UNIT_GENUS_PC:
            bppMainRequestStatusRefresh(unit->datUnit->id);
            break;
        }
    }
    if (work->flags & BPC_FLAG_SINGLE_TARGET)
    {
        unit = bpMiscFindUnitById(work->selectedIds[0]);
        switch (unit->genus)
        {
        case UNIT_GENUS_PC:
            count = bpMiscCountPartyUnits();
            for (j = 0; j < count; j++)
            {
                u16 charId = (u16)bpMiscGetPartyUnitCharId(j);

                if (charId != unit->datUnit->id)
                    bppMainEnableActionOverlay(charId);
            }
            break;
        }
    }
    bpcPopulateEntries();
    switch (work->mode)
    {
    case 0:
    case 1:
        for (i = 0; i < (s32)work->selectedCount; i++)
            bpcSetEntryEnter(bpcFindEntryByUnitId(work->selectedIds[i]));
        break;
    case BPC_MODE_ANALYZE:
        for (i = 0; i < (s32)work->entryCount; i++)
        {
            BpcUnitEntry* entry = &work->entries[i];

            if (entry->unitId == work->selectedIds[0] || (entry->flags & BPC_ENTRY_UNANALYZED))
                bpcSetEntryEnter(entry);
        }
        break;
    }
    work->flags |= BPC_FLAG_ACTIVE;
}
#pragma pop



/* measured: default nd 117 -> nd 0 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
/* Leave the target selection: release the description text (flag 2), cancel the status refresh of every selected
 * party unit, switch off the action overlay of the other party members when a single party unit was selected, start
 * the exit animation of the selected entries (mode 0/1: the selected ids, mode 2: every entry) and clear flags 1 and
 * 2 and the selection count, flag 0x20 set. */
// FUN_00244770
void bpcApplySelection(void)
{
    u32 mode;
    BpcWork *work;
    u16 charId;
    s32 i;
    BtlUnit *unit;
    s32 count;
    s32 j;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) != 0)
    {
        frFontListReleaseWhenFaded(work->descriptionLine);
    }
    for (i = 0; i < (s32)work->selectedCount; i++)
    {
        unit = bpMiscFindUnitById(work->selectedIds[i]);
        switch (unit->genus)
        {
        case UNIT_GENUS_PC:
            bppMainCancelStatusRefresh(unit->datUnit->id);
            break;
        }
    }
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) != 0)
    {
        unit = bpMiscFindUnitById(work->selectedIds[0]);
        switch (unit->genus)
        {
        case UNIT_GENUS_PC:
            count = bpMiscCountPartyUnits();
            for (j = 0; j < count; j++)
            {
                charId = (u16)bpMiscGetPartyUnitCharId(j);
                if (charId != unit->datUnit->id)
                {
                    bppMainDisableActionOverlay(charId);
                }
            }
            break;
        }
    }
    mode = work->mode;
    switch (mode)
    {
    case 0:
    case 1:
        for (i = 0; i < (s32)work->selectedCount; i++)
        {
            bpcSetEntryExit(bpcFindEntryByUnitId(work->selectedIds[i]));
        }
        break;
    case 2:
        for (i = 0; i < (s32)work->entryCount; i++)
        {
            bpcSetEntryExit(&work->entries[i]);
            if ((work->entries[i].flags & (BPC_ENTRY_UNANALYZED | BPC_ENTRY_SINGLE_SELECTED)) == 0)
            {
                work->entries[i].flags &= ~0x20u;
            }
        }
        break;
    }
    work->flags &= ~1u;
    work->flags &= ~2u;
    work->selectedCount = 0;
    work->flags |= BPC_FLAG_EXITING;
}
#pragma pop
#pragma opt_loop_invariants reset



// FUN_002449D0
void bpcConfirmSelection(void)
{
    printf("");
    bpcApplySelection();
}



// FUN_00244A00
void bpcCancelSelection(void)

{
  sdkSndStartStream(HSND_BANK_COMMON_SE,0,0,NMUI_SOUND_CANCEL);
  bpcApplySelection();
  return;
}



/* Move the target cursor to another unit (single-target selection, flag 2): swap the party panels' action overlay and
 * status refresh from the old unit to the new one, re-enter/select the entry sprites for the selection mode (0/1
 * enter, 2 classify first), refresh the affinity sprites when flag 4 is set, rebuild the unit-name description line
 * (party full name or gDatCharNames text) and play sound 0. */
// FUN_00244A40
void bpcSelectUnit(u32 unitId)
{
    u16 charId;
    BpcWork *work;
    BtlUnit *unit;
    BpcUnitEntry *entry;
    u32 mode;
    BpcUnitEntry *prevEntry;
    u32 projectedOk;
    const char* resource;
    RwV3d projected;
    RwV2d screen;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) == 0)
    {
        K_Assert(sBpcMainSourceFile, 0x371);
    }
    unit = bpMiscFindUnitById(work->selectedIds[0]);
    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
        bppMainCancelStatusRefresh(unit->datUnit->id);
        bppMainEnableActionOverlay(unit->datUnit->id);
        unit = bpMiscFindUnitById(unitId);
        if (unit->genus != UNIT_GENUS_PC)
        {
            K_Assert(sBpcMainSourceFile, 0x37b);
        }
        bppMainDisableActionOverlay(unit->datUnit->id);
        bppMainRequestStatusRefresh(unit->datUnit->id);
        break;
    case UNIT_GENUS_EC:
        break;
    }
    mode = work->mode;
    switch (mode)
    {
    case 0:
    case 1:
        prevEntry = bpcFindEntryByUnitId(work->selectedIds[0]);
        bpcSetEntryExit(prevEntry);
        break;
    case 2:
        prevEntry = bpcFindEntryByUnitId(work->selectedIds[0]);
        if ((~prevEntry->flags & 0x80) != 0)
        {
            bpcSetEntryExit(prevEntry);
        }
        break;
    }
    unit = bpMiscFindUnitById(work->selectedIds[0]);
    btlUnitGetModelCenterWorld(unit, &projected);
    projectedOk = btlTargetFindInRange(&projected, &screen);
    if (projectedOk != 0)
    {
        work->cursorScreenPos = screen;
        work->flags |= BPC_FLAG_CURSOR_MOVED;
    }
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) != 0)
    {
        entry = bpcFindEntryByUnitId(work->selectedIds[0]);
        entry->flags &= ~0x400u;
    }
    work->selectedIds[0] = unitId;
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) != 0)
    {
        entry = bpcFindEntryByUnitId(work->selectedIds[0]);
        entry->flags |= BPC_ENTRY_SINGLE_SELECTED;
    }
    mode = work->mode;
    switch (mode)
    {
    case 0:
    case 1:
        prevEntry = bpcFindEntryByUnitId(work->selectedIds[0]);
        bpcSetEntryEnter(prevEntry);
        break;
    case 2:
        bpcClassifyEntries();
        prevEntry = bpcFindEntryByUnitId(work->selectedIds[0]);
        if ((prevEntry->flags & BPC_ENTRY_UNANALYZED) != 0)
        {
            bpcSetEntrySelect(prevEntry);
        }
        else
        {
            bpcSetEntryEnter(prevEntry);
        }
        break;
    }
    if ((work->flags & BPC_FLAG_SUPPORT_SCAN) != 0)
    {
        bpcUpdateAffinitySprites();
    }
    frFontListReleaseWhenFaded(work->descriptionLine);
    unit = bpMiscFindUnitById(work->selectedIds[0]);
    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
        resource = datPersonaGetFullName((s16)unit->datUnit->id);
        break;
    case UNIT_GENUS_EC:
        charId = unit->datUnit->id;
        resource = gDatCharNames[charId].text;
        break;
    }
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    work->descriptionLine = frFontCreateTextList(resource, 2, 6, 0, NULL);
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
}

// FUN_00244E10
u32 bpcGetSelectedUnitId(void)
{
    BpcWork *work;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) == 0)
    {
        K_Assert(sBpcMainSourceFile, 0x3e1);
    }
    return work->selectedIds[0];
}

/* For the single selected unit read its affinity classes (FUN_00301ca0 with the element masks 5, 10, 0x40 ...) and
 * store the per-element sprite state (0 none, 1 and 2 = the two marker kinds) in affinityStates[]; asserts flag 2 and
 * a selection count of 1. */
// FUN_00244E80
void bpcUpdateAffinitySprites(void)
{
    u32 state;
    BpcWork *work;
    BtlUnit *unit;
    void*tex1;
    void*tex3;
    s32 match;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    tex1 = bpResGetTexture(1);
    tex3 = bpResGetTexture(3);
    unit = bpMiscFindUnitById(work->selectedIds[0]);
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) == 0)
    {
        K_Assert(sBpcMainSourceFile, 0x3f0);
    }
    if (work->selectedCount != 1)
    {
        K_Assert(sBpcMainSourceFile, 0x3f1);
    }
    match = datCalcHasBuffStates(unit->datUnit, 5);
    if (match != 0)
    {
        if (datCalcHasBuffStates(unit->datUnit, 10) != 0)
        {
            K_Assert(sBpcMainSourceFile, 0x3f6);
        }
        work->affinityStates[0] = 1;
    }
    else if (datCalcHasBuffStates(unit->datUnit, 10) != 0)
    {
        work->affinityStates[0] = 2;
    }
    else
    {
        work->affinityStates[0] = 0;
    }

    match = datCalcHasBuffStates(unit->datUnit, 0x40);
    if (match != 0)
    {
        if (datCalcHasBuffStates(unit->datUnit, 0x80) != 0)
        {
            K_Assert(sBpcMainSourceFile, 0x405);
        }
        work->affinityStates[1] = 1;
    }
    else if (datCalcHasBuffStates(unit->datUnit, 0x80) != 0)
    {
        work->affinityStates[1] = 2;
    }
    else
    {
        work->affinityStates[1] = 0;
    }

    match = datCalcHasBuffStates(unit->datUnit, 0x210);
    if (match != 0)
    {
        if (datCalcHasBuffStates(unit->datUnit, 0x120) != 0)
        {
            K_Assert(sBpcMainSourceFile, 0x414);
        }
        work->affinityStates[2] = 1;
    }
    else if (datCalcHasBuffStates(unit->datUnit, 0x120) != 0)
    {
        work->affinityStates[2] = 2;
    }
    else
    {
        work->affinityStates[2] = 0;
    }

    state = work->affinityStates[0];
    switch (state)
    {
    case 1:
        bpTexSetQuadFrame(work->affinitySprites[0].vertices, bpTexGetFrame(tex1, 0x3b));
        bpTexSetQuadFrame(work->modifierSprites[0].vertices, bpTexGetFrame(tex3, 0x11));
        break;
    case BPC_MODIFIER_DOWN_ICON:
        bpTexSetQuadFrame(work->affinitySprites[0].vertices, bpTexGetFrame(tex1, 0x3b));
        bpTexSetQuadFrame(work->modifierSprites[0].vertices, bpTexGetFrame(tex3, 0x12));
        break;
    case 0:
        bpTexSetQuadFrame(work->affinitySprites[0].vertices, bpTexGetFrame(tex1, 0x3c));
        bpTexSetQuadFrame(work->modifierSprites[0].vertices, bpTexGetFrame(tex1, 0x41));
        break;
    }

    state = work->affinityStates[1];
    switch (state)
    {
    case 1:
        bpTexSetQuadFrame(work->affinitySprites[1].vertices, bpTexGetFrame(tex1, 0x3d));
        bpTexSetQuadFrame(work->modifierSprites[1].vertices, bpTexGetFrame(tex3, 0x11));
        break;
    case BPC_MODIFIER_DOWN_ICON:
        bpTexSetQuadFrame(work->affinitySprites[1].vertices, bpTexGetFrame(tex1, 0x3d));
        bpTexSetQuadFrame(work->modifierSprites[1].vertices, bpTexGetFrame(tex3, 0x12));
        break;
    case 0:
        bpTexSetQuadFrame(work->affinitySprites[1].vertices, bpTexGetFrame(tex1, 0x3e));
        bpTexSetQuadFrame(work->modifierSprites[1].vertices, bpTexGetFrame(tex1, 0x41));
        break;
    }

    state = work->affinityStates[2];
    switch (state)
    {
    case 1:
        bpTexSetQuadFrame(work->affinitySprites[2].vertices, bpTexGetFrame(tex1, 0x3f));
        bpTexSetQuadFrame(work->modifierSprites[2].vertices, bpTexGetFrame(tex3, 0x11));
        break;
    case BPC_MODIFIER_DOWN_ICON:
        bpTexSetQuadFrame(work->affinitySprites[2].vertices, bpTexGetFrame(tex1, 0x3f));
        bpTexSetQuadFrame(work->modifierSprites[2].vertices, bpTexGetFrame(tex3, 0x12));
        break;
    case 0:
        bpTexSetQuadFrame(work->affinitySprites[2].vertices, bpTexGetFrame(tex1, 0x40));
        bpTexSetQuadFrame(work->modifierSprites[2].vertices, bpTexGetFrame(tex1, 0x41));
        break;
    }
}

// FUN_002453D0
void bpcSetSkillId(u16 skillId)
{
    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    gBpcWork->skillId = skillId;
}

/* The original assignment and argument evaluation order requires both settings:
 * with the typed body, disabling propagation preserves the staged attacker argument. */
#pragma push
#pragma opt_dead_assignments off
#pragma opt_propagation off
/* Fill one BpcUnitEntry for a unit: hp/maxHp, the unit's screen position (btlTargetFindInRange; flag 0x40 when it is
 * off screen, +20 y), flag 0x400 for the first selected unit, and per selection mode: mode 0 flags for a unit the
 * skill applies to (FUN_00300e90) and an affinity hint from the unit's affinity to the skill's element
 * (null/repel/absorb); mode 2 the selectable flag 0x80 and the slot kind/timers; then the status, order and cursor
 * atlas frames of the entry's sprites. */
// FUN_00245420
void bpcInitEntry(BpcUnitEntry* entry, u32 unitId)
{
    BpcWork* work;
    BtlUnit* selected;
    DatUnit* datUnit;
    void*texOrder;
    void*texStatus;
    BtlUnit* unit;
    void*texCursor;
    s16 element;
    u32 affinities;
    s32 i;
    RwV3d position;

    if (gBpcWork == NULL) {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    texOrder = bpResGetTexture(2);
    texStatus = bpResGetTexture(1);
    texCursor = bpResGetTexture(5);
    entry->flags = 0;
    entry->pad_0x004 = 0;
    entry->unitId = unitId;
    unit = bpMiscFindUnitById(unitId);
    entry->hp = (u16)datCalcGetHp(unit->datUnit);
    entry->maxHp = (u16)datCalcGetMaxHp(unit->datUnit);
    btlUnitGetModelCenterWorld(unit, &position);
    if (btlTargetFindInRange(&position, &entry->screenPos) == 0) {
        entry->flags |= BPC_ENTRY_PROJECTION_FAILED;
    }
    entry->screenPos.y += 20.0f;
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) && entry->unitId == work->selectedIds[0]) {
        entry->flags |= BPC_ENTRY_SINGLE_SELECTED;
    }
    switch (work->mode) {
    case 0:
        datUnit = unit->datUnit;
        if (datCalcHasBarrierAgainstSkill(datUnit, work->skillId) != 0) {
            entry->flags |= BPC_ENTRY_REFLECT_BADGE;
        }
        if ((work->flags & BPC_FLAG_THIRD_EYE) && (!(unit->datUnit->flags & UNIT_FLAG_ENEMY) ||
            !(gBtlEnemyDataTable[unit->datUnit->id].analyzeFlags & 0x20))) {
            DatUnit* attacker = NULL;
            element = datCalcGetSkillAttribute(attacker, work->skillId);
            affinities = datCalcGetUnitAffinity(unit->datUnit, element);
            if (datIsCharIdBitSet(unit->datUnit->id) != 0 &&
                ((affinities & AFFINITY_NULL) || (affinities & AFFINITY_REPEL) || (affinities & AFFINITY_ABSORB))) {
                entry->flags |= BPC_ENTRY_THIRD_EYE_DEFENSE;
            }
        }
        break;
    case 1:
        break;
    case BPC_MODE_ANALYZE:
        if (datIsCharIdBitSet(unit->datUnit->id) == 0) {
            entry->flags |= BPC_ENTRY_UNANALYZED;
        }
        for (i = 0; i < 3; i++) {
            s32* timer = &entry->iconTimers[i];
            *timer = 0;
        }
        if (entry->flags & BPC_ENTRY_UNANALYZED) {
            selected = bpMiscFindUnitById(work->selectedIds[0]);
            if (unitId == selected->id) {
                entry->slotKind = 0;
            } else if (unit->datUnit->id == selected->datUnit->id) {
                entry->slotKind = 1;
            } else {
                entry->slotKind = 2;
            }
            entry->iconTimers[entry->slotKind] = 10;
        }
        break;
    }
    bpTexSetQuadFrame(entry->sprites[0].vertices, bpTexGetFrame(texStatus, 3));
    bpTexSetQuadFrame(entry->sprites[2].vertices, bpTexGetFrame(texStatus, 2));
    bpTexSetQuadFrame(entry->sprites[5].vertices, bpTexGetFrame(texStatus, 0x2c));
    bpTexSetQuadFrame(entry->sprites[6].vertices, bpTexGetFrame(texStatus, 0x45));
    bpTexSetQuadFrame(entry->sprites[4].vertices, bpTexGetFrame(texStatus, 1));
    bpTexSetQuadFrame(entry->sprites[3].vertices, bpTexGetFrame(texCursor, 4));
    switch (work->mode) {
    case 0:
    case 1:
        bpTexSetQuadFrame(entry->sprites[1].vertices, bpTexGetFrame(texStatus, 4));
        break;
    case BPC_MODE_ANALYZE:
        bpTexSetQuadFrame(entry->sprites[1].vertices, bpTexGetFrame(texOrder, 0x37));
        if (entry->flags & BPC_ENTRY_UNANALYZED) {
            bpTexSetQuadFrame(entry->selectionSprite.vertices, bpTexGetFrame(texOrder, 0x39));
        }
        bpTexSetQuadFrame(entry->targetSprites[1].vertices, bpTexGetFrame(texStatus, 8));
        bpTexSetQuadFrame(entry->targetSprites[0].vertices, bpTexGetFrame(texOrder, 0x3d));
        break;
    }
}
#pragma pop
#pragma opt_dead_assignments reset



// FUN_00245910
void bpcSetEntryEnter(BpcUnitEntry *entry)
{
    if ((entry->flags & BPC_ENTRY_EXITING) != 0)
    {
        entry->animTimer = 10 - entry->animTimer;
        entry->flags &= ~0x20u;
        entry->flags &= ~0x200u;
    }
    else
    {
        entry->animTimer = 0;
    }
    entry->flags |= BPC_ENTRY_ENTERING;
}

// FUN_00245970
void bpcSetEntryExit(BpcUnitEntry *entry)
{
    if ((entry->flags & BPC_ENTRY_ENTERING) != 0)
    {
        entry->animTimer = 10 - entry->animTimer;
        entry->flags &= ~0x10u;
        entry->flags &= ~0x200u;
    }
    else
    {
        entry->animTimer = 0;
    }
    entry->flags |= BPC_ENTRY_EXITING;
}

// FUN_002459D0
void bpcSetEntrySelect(BpcUnitEntry *entry)
{
    entry->animTimer = 0;
    entry->flags &= ~0x10u;
    entry->flags &= ~0x20u;
    entry->flags |= BPC_ENTRY_SELECT_ANIM;
}

/* Build the entry list: modes 0 and 1 take every party unit and then every enemy whose flags3 bit 8 is set, mode 2
 * only the enemies whose current action has bit 8 in unk_1a; entryCount is the result. */
// FUN_00245A00
void bpcPopulateEntries(void)
{
    BpcWork *work;
    Battle *battle;
    BtlUnit *unit;
    BtlUnit *unit2;
    BtlAction *found;
    s32 count;
    s32 mode;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    battle = gBtl;
    if (battle == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x519);
    }
    count = 0;
    mode = (s32)work->mode;
    switch (mode)
    {
    case 0:
    case 1:
        for (unit = battle->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next)
        {
            if ((~unit->flags3 & 8) == 0)
            {
                bpcInitEntry(&work->entries[count], unit->id);
                count++;
            }
        }
        for (unit2 = battle->unitLists[UNIT_GENUS_EC].head; unit2 != NULL; unit2 = unit2->next)
        {
            if ((~unit2->flags3 & 8) == 0)
            {
                bpcInitEntry(&work->entries[count], unit2->id);
                count++;
            }
        }
        break;
    case 2:
        for (unit2 = battle->unitLists[UNIT_GENUS_EC].head; unit2 != NULL; unit2 = unit2->next)
        {
            if (((~unit2->flags3 & 8) == 0) &&
                ((found = btlActionFindByUnit(unit2)) != NULL) &&
                ((found->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0))
            {
                bpcInitEntry(&work->entries[count], unit2->id);
                count++;
            }
        }
        break;
    }
    work->entryCount = count;
}

/* Return the entry of a unit id in the entry list (asserts when absent). */
// FUN_00245BF0
BpcUnitEntry *bpcFindEntryByUnitId(u32 unitId)
{
    BpcWork *work;
    s32 i;
    s32 count;
    s32 entryUnitId;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    i = 0;
    count = (s32)work->entryCount;
    for (; i < count; i++)
    {
        BpcUnitEntry *entry = &work->entries[i];
        entryUnitId = (s32)entry->unitId;
        if (entryUnitId == (s32)unitId)
        {
            break;
        }
    }
    if (i >= (s32)work->entryCount)
    {
        K_Assert(sBpcMainSourceFile, 0x55f);
    }
    return &work->entries[i];
}

/* Mark the selectable entries (flag 0x80) relative to the selected unit: slotKind 0 the selected unit itself, 1
 * another unit with the same character id, 2 any other unit. */
// FUN_00245CD0
void bpcClassifyEntries(void)
{
    u32 charId;
    BpcWork *work;
    BtlUnit *selectedUnit;
    BtlUnit *unit;
    s32 i;
    BpcUnitEntry *entry;

    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    work = gBpcWork;
    bpResGetTexture(2);
    bpResGetTexture(1);
    selectedUnit = bpMiscFindUnitById(work->selectedIds[0]);
    charId = selectedUnit->datUnit->id;
    for (i = 0; i < (s32)work->entryCount; i++)
    {
        entry = &work->entries[i];
        if ((~entry->flags & 0x80) == 0)
        {
            unit = bpMiscFindUnitById(entry->unitId);
            if (unit->id == work->selectedIds[0])
            {
                entry->slotKind = 0;
            }
            else if (unit->datUnit->id == charId)
            {
                entry->slotKind = 1;
            }
            else
            {
                entry->slotKind = 2;
            }
        }
    }
}

// Provisional name: never ran; flag 0x80 of BpcWork is unnamed (set while the action banner shows during a target display); the setter mirrors the existing bpcClearFlag80
// FUN_00245E00
void bpcSetFlag80(void)

{
  if (gBpcWork == NULL) {
    K_Assert(sBpcMainSourceFile, 0x97);
  }
  gBpcWork->flags = gBpcWork->flags | BPC_FLAG_HIDE_DESCRIPTION;
  return;
}

// FUN_00245E50
void bpcClearFlag80(void)
{
    if (gBpcWork == NULL)
    {
        K_Assert(sBpcMainSourceFile, 0x97);
    }
    gBpcWork->flags &= ~0x80u;
}

/* Lead-sprite fade of a unit entry in the order list: the icon timer scales the transition fade. */
static inline f32 bpcEntryIconFade(BpcUnitEntry* entry, f32* fade, s32 fadeKnown)
{
    u32 flags = entry->flags;

    if ((flags & BPC_ENTRY_UNANALYZED) != 0) {
        f32 icon = (f32)(s32)entry->iconTimers[0] / 10.0f;
        if ((flags & BPC_ENTRY_ENTERING) != 0) {
            *fade = (f32)(s32)entry->animTimer / 10.0f;
            return *fade * icon;
        }
        if ((flags & BPC_ENTRY_EXITING) != 0) {
            if (fadeKnown == 0) {
                *fade = (f32)(s32)entry->animTimer / 10.0f;
            }
            return (1.0f - *fade) * icon;
        }
        return icon;
    }
    if ((flags & BPC_ENTRY_ENTERING) != 0) {
        *fade = (f32)(s32)entry->animTimer / 10.0f;
        return *fade;
    }
    if ((flags & BPC_ENTRY_EXITING) != 0) {
        *fade = (f32)(s32)entry->animTimer / 10.0f;
        return 1.0f - *fade;
    }
    return 1.0f;
}

/* Fade of one icon of an order-list entry: its timer (or its complement) scales the entry's transition fade, 0 when the icon is not shown. */
static inline f32 bpcEntryTimerFade(BpcUnitEntry* entry, s32 slot, s32 mirrored, f32* fade)
{
    u32 flags = entry->flags;

    if ((flags & BPC_ENTRY_UNANALYZED) != 0) {
        f32 icon;
        if (mirrored != 0) {
            icon = (f32)(s32)(10 - entry->iconTimers[slot]) / 10.0f;
        } else {
            icon = (f32)(s32)entry->iconTimers[slot] / 10.0f;
        }
        if ((flags & BPC_ENTRY_ENTERING) != 0) {
            *fade = (f32)(s32)entry->animTimer / 10.0f;
            return *fade * icon;
        }
        if ((flags & BPC_ENTRY_EXITING) != 0) {
            *fade = (f32)(s32)entry->animTimer / 10.0f;
            return (1.0f - *fade) * icon;
        }
        return icon;
    }
    return 0.0f;
}
/* Transition fade of an order-list entry: its timer fades it in (0x10) or out (0x20). */
static inline f32 bpcEntryFade(BpcUnitEntry* entry, f32* fade)
{
    u32 flags = entry->flags;

    if ((flags & 0x10) != 0) {
        *fade = (f32)(s32)entry->animTimer / 10.0f;
        return *fade;
    }
    if ((flags & 0x20) != 0) {
        *fade = (f32)(s32)entry->animTimer / 10.0f;
        return 1.0f - *fade;
    }
    return 1.0f;
}
/* Opacity of an entry's status frame while the entry slides in (0x10) or out (0x20); `settled` skips the slide-in ramp.
 * Inlined: retail's early returns branch to a shared exit `b` (002466e4) that then leaves the switch. */
static inline f32 bpcEntryStatusFade(BpcUnitEntry* entry, u32 settled)
{
    u32 flags = entry->flags;

    if ((flags & BPC_ENTRY_ENTERING) != 0) {
        if (settled != 0) {
            return 1.0f;
        }
        if ((s32)entry->animTimer < 4) {
            return (f32)(s32)entry->animTimer / 4.0f;
        }
        return 1.0f;
    }
    if ((flags & BPC_ENTRY_EXITING) != 0) {
        if ((flags & BPC_ENTRY_SINGLE_SELECTED) != 0) {
            return (f32)(s32)(10 - entry->animTimer) / 10.0f;
        }
        return 0.0f;
    }
    return 1.0f;
}

/* The same fade for the acting unit's own entry: it always ramps in and always fades out (inlined: shared exit `b` at 0024687c). */
static inline f32 bpcLeadStatusFade(BpcUnitEntry* entry)
{
    u32 flags = entry->flags;

    if ((flags & 0x10) != 0) {
        if ((s32)entry->animTimer < 4) {
            return (f32)(s32)entry->animTimer / 4.0f;
        }
        return 1.0f;
    }
    if ((flags & 0x20) != 0) {
        return (f32)(s32)(10 - entry->animTimer) / 10.0f;
    }
    return 1.0f;
}
/* Ease-out curve 2t - kt^2; retail keeps the k = 1.0 multiply, so k is a parameter, not a literal. */
static inline f32 bpcEaseCurve(f32 t, f32 k)
{
    return 2.0f * t - t * (k * t);
}

/* measured: bpcDraw nd 218 -> 0 with opt_lifetimes on (172 aligned edits without it). */
#pragma push
#pragma opt_lifetimes on
// FUN_00245EA0
void bpcDraw(void)
{
    void* cursorAtlas;
    void* affinityAtlas;
    void* orderAtlas;
    s32 cornerIndex;
    void* statusAtlas;
    BpTexFrameData* statusFrame;
    BpTexFrameData* frame;
    BpTexFrameData* iconFrame;
    s32 entryIndex;
    BpcWork* work;
    BpcUnitEntry* entry;
    u32 flags;
    u32 modeOrFlags;
    f32 effect;
    f32 opacity;
    f32 transitionFade;
    f32 entryX;
    f32 entryY;
    f32 screenX;
    f32 screenY;
    RwV2d corners[4];
    RwV2d bounds[4];
    RwRGBA color;


    K_ASSERT(gBpcWork != NULL, 0x97);
    work = gBpcWork;
    orderAtlas = bpResGetTexture(2);
    statusAtlas = bpResGetTexture(1);
    cursorAtlas = bpResGetTexture(5);
    affinityAtlas = bpResGetTexture(3);
    if ((~work->flags & 0x100) != 0) {
        work->flags |= BPC_FLAG_DRAW_STARTED;
    }
    entryIndex = 0;
    for (; entryIndex < (s32)work->entryCount; entryIndex++) {
        entry = &work->entries[entryIndex];
        entryX = entry->screenPos.x;
        entryY = entry->screenPos.y;
        modeOrFlags = work->mode;
        switch (modeOrFlags) {
        case 0:
        case 1: {
            s32 n = 0;
            s32 selectedCount = work->selectedCount;
            while (n < selectedCount) {
                u32* selectedId = &work->selectedIds[n];
                if (*selectedId == entry->unitId) {
                    break;
                }
                n++;
            }
            if ((~entry->flags & 0x20) != 0 && n == selectedCount) {
                continue;
            }
            break;
        }
        case 2:
            flags = ~entry->flags;
            if ((flags & BPC_ENTRY_SINGLE_SELECTED) != 0 && (flags & BPC_ENTRY_EXITING) != 0 && (flags & BPC_ENTRY_UNANALYZED) != 0) {
                continue;
            }
            break;
        }
        {
            /* Rotate the opening frame around the entry center. */
            statusFrame = bpTexGetFrame(statusAtlas, 3);
            {
                f32 left = entryX - (f32)(statusFrame->width / 2);
                f32 top = entryY - (f32)(statusFrame->height / 2);
                corners[0].x = left;
                corners[0].y = top;
                corners[1].x = left + (f32)statusFrame->width;
                corners[1].y = top;
                corners[2].x = corners[1].x;
                corners[2].y = top + (f32)statusFrame->height;
                corners[3].x = left;
                corners[3].y = corners[2].y;
            }
            for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
                RwV2d* corner = &corners[cornerIndex];
                corner->x -= entryX;
                corner->y -= entryY;
            }
            effect = 0.0f;
            opacity = 0.0f;
            modeOrFlags = work->mode;
            switch (modeOrFlags) {
            case 0:
            case 1:
                opacity = bpcEntryFade(entry, &transitionFade);
                effect = 3.1415927f * (2.0f * (0.5f * bpcEaseCurve(opacity, 1.0f)));
                break;
            case 2:
                opacity = bpcEntryIconFade(entry, &transitionFade, 0);
                effect = 3.1415927f * (2.0f * (0.5f * bpcEaseCurve(opacity, 1.0f)));
                break;
            }
            for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
                f32* cornerX = &corners[cornerIndex].x;
                f32* cornerY = &corners[cornerIndex].y;
                f32 rotatedX = *cornerX * cosf(effect) - *cornerY * sinf(effect);
                f32 rotatedY = *cornerX * sinf(effect) + *cornerY * cosf(effect);
                *cornerX = rotatedX;
                *cornerY = rotatedY;
            }
            for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
                RwV2d* corner = &corners[cornerIndex];
                corner->x += entryX;
                corner->y += entryY;
            }
            bpTexSetQuadCorners(entry->sprites[0].vertices, &corners[0].x);
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            effect = opacity * 255.0f;
            color.a = (u8)effect;
            bpTexSetQuadColor(entry->sprites[0].vertices, &color.r);
            modeOrFlags = work->mode;
            switch (modeOrFlags) {
            case 0:
            case 1:
                modeOrFlags = work->flags & BPC_FLAG_CURSOR_MOVED;
                if (modeOrFlags != 0) {
                    f32 blend;
                    if ((entry->flags & BPC_ENTRY_ENTERING) != 0) {
                        if ((work->flags & BPC_FLAG_EXITING) != 0) {
                            blend = 1.0f;
                        }
                        else if ((s32)entry->animTimer < 4) {
                            blend = (f32)(s32)entry->animTimer / 4.0f;
                        }
                        else {
                            blend = 1.0f;
                        }
                    }
                    else {
                        blend = 1.0f;
                    }
                    blend = bpcEaseCurve(blend, 1.0f);
                    screenX = blend * (entryX - (f32)work->cursorScreenPos.x) + (f32)work->cursorScreenPos.x + 0.0f;
                    screenY = blend * (entryY - (f32)work->cursorScreenPos.y) + (f32)work->cursorScreenPos.y + 0.0f;
                }
                else {
                    screenX = entryX;
                    screenY = entryY;
                }
                opacity = bpcEntryStatusFade(entry, modeOrFlags);
                break;
            case 2:
                modeOrFlags = entry->flags;
                if ((modeOrFlags & BPC_ENTRY_UNANALYZED) != 0) {
                    switch (entry->slotKind) {
                    case 0:
                        if ((work->flags & BPC_FLAG_CURSOR_MOVED) != 0) {
                            f32 blend;
                            if ((modeOrFlags & BPC_ENTRY_SELECT_ANIM) != 0) {
                                blend = (f32)(s32)entry->animTimer / 4.0f;
                            }
                            else {
                                blend = 1.0f;
                            }
                            blend = bpcEaseCurve(blend, 1.0f);
                            screenX = blend * (entryX - (f32)work->cursorScreenPos.x) + (f32)work->cursorScreenPos.x + 0.0f;
                            screenY = blend * (entryY - (f32)work->cursorScreenPos.y) + (f32)work->cursorScreenPos.y + 0.0f;
                        }
                        else {
                            screenX = entryX;
                            screenY = entryY;
                        }
                        opacity = bpcLeadStatusFade(entry);
                        break;
                    case 1:
                    case 2:
                        screenX = entryX;
                        screenY = entryY;
                        opacity = 0.0f;
                        break;
                    default:
                        K_ASSERT(0, 0x6d8);
                        break;
                    }
                }
                else {
                    flags = work->flags & BPC_FLAG_CURSOR_MOVED;
                    if (flags != 0) {
                        f32 blend;
                        if ((modeOrFlags & BPC_ENTRY_ENTERING) != 0) {
                            if ((work->flags & BPC_FLAG_EXITING) != 0) {
                                blend = 1.0f;
                            }
                            else if ((s32)entry->animTimer < 4) {
                                blend = (f32)(s32)entry->animTimer / 4.0f;
                            }
                            else {
                                blend = 1.0f;
                            }
                        }
                        else {
                            blend = 1.0f;
                        }
                        blend = bpcEaseCurve(blend, 1.0f);
                        screenX = blend * (entryX - (f32)work->cursorScreenPos.x) + (f32)work->cursorScreenPos.x + 0.0f;
                        screenY = blend * (entryY - (f32)work->cursorScreenPos.y) + (f32)work->cursorScreenPos.y + 0.0f;
                    }
                    else {
                        screenX = entryX;
                        screenY = entryY;
                    }
                    opacity = bpcEntryStatusFade(entry, flags);
                }
                break;
            }
            modeOrFlags = work->mode;
            switch (modeOrFlags) {
            case 0:
            case 1:
                statusFrame = bpTexGetFrame(statusAtlas, 4);
                break;
            case 2:
                statusFrame = bpTexGetFrame(orderAtlas, 0x37);
                break;
            }
            corners[0].x = screenX - (f32)(statusFrame->width / 2);
            corners[0].y = screenY - (f32)(statusFrame->height / 2);
            corners[1].x = (f32)statusFrame->width;
            corners[1].y = (f32)statusFrame->height;
            bpTexSetQuadRect(entry->sprites[1].vertices, &corners[0].x);
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            effect = opacity * 255.0f;
            color.a = (u8)effect;
            bpTexSetQuadColor(entry->sprites[1].vertices, &color.r);
            statusFrame = bpTexGetFrame(statusAtlas, 2);
            corners[0].x = entryX - (f32)(statusFrame->width / 2);
            corners[0].y = entryY - (f32)(statusFrame->height / 2);
            corners[1].x = (f32)statusFrame->width;
            corners[1].y = (f32)statusFrame->height;
            bpTexSetQuadRect(entry->sprites[2].vertices, &corners[0].x);
            modeOrFlags = work->mode;
            switch (modeOrFlags) {
            case 0:
            case 1:
                opacity = bpcEntryFade(entry, &transitionFade);
                break;
            case 2:
                opacity = bpcEntryIconFade(entry, &transitionFade, 1);
                break;
            }
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            effect = opacity * 255.0f;
            color.a = (u8)effect;
            bpTexSetQuadColor(entry->sprites[2].vertices, &color.r);
            /* Rotate the selection marker around its own offset center. */
            iconFrame = bpTexGetFrame(statusAtlas, 0x2c);
            {
                f32 pivotX;
                f32 pivotY;
                f32 left = entryX - 45.0f;
                f32 top = entryY - 44.0f;
                corners[0].x = left;
                corners[0].y = top;
                corners[1].x = left + (f32)iconFrame->width;
                corners[1].y = top;
                corners[2].x = corners[1].x;
                corners[2].y = top + (f32)iconFrame->height;
                corners[3].x = left;
                corners[3].y = corners[2].y;
                cornerIndex = 0;
                pivotX = 44.0f + left;
                pivotY = 44.0f + top;
                for (; cornerIndex < 4; cornerIndex++) {
                    RwV2d* corner = &corners[cornerIndex];
                    corner->x -= pivotX;
                    corner->y -= pivotY;
                }
                {
                    f32 rotation = (3.1415927f * (f32)(s32)(work->blinkTimer << 1)) / 60.0f;
                    for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
                        f32* x = &corners[cornerIndex].x;
                        f32* y = &corners[cornerIndex].y;
                        f32 rotatedX = *x * cosf(rotation) - *y * sinf(rotation);
                        f32 rotatedY = *x * sinf(rotation) + *y * cosf(rotation);
                        *x = rotatedX;
                        *y = rotatedY;
                    }
                }
                for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
                    RwV2d* corner = &corners[cornerIndex];
                    corner->x += pivotX;
                    corner->y += pivotY;
                }
            }
            bpTexSetQuadCorners(entry->sprites[5].vertices, &corners[0].x);
            modeOrFlags = work->mode;
            switch (modeOrFlags) {
            case 0:
            case 1:
                opacity = bpcEntryFade(entry, &transitionFade);
                break;
            case 2:
                opacity = 0.0f;
                break;
            }
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            effect = opacity * 255.0f;
            color.a = (u8)effect;
            bpTexSetQuadColor(entry->sprites[5].vertices, &color.r);
            modeOrFlags = work->mode;
            switch (modeOrFlags) {
            case 0:
            case 1:
                opacity = bpcEntryFade(entry, &transitionFade);
                break;
            case 2:
                opacity = 0.0f;
                break;
            }
            statusFrame = bpTexGetFrame(statusAtlas, 0x45);
            corners[0].x = entryX - (f32)(statusFrame->width / 2);
            corners[0].y = entryY - (f32)(statusFrame->height / 2);
            corners[1].x = (f32)statusFrame->width;
            corners[1].y = (f32)statusFrame->height;
            bpTexSetQuadRect(entry->sprites[6].vertices, &corners[0].x);
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            effect = opacity * 255.0f;
            color.a = (u8)effect;
            bpTexSetQuadColor(entry->sprites[6].vertices, &color.r);
            /* Slide the HP gauge out while the entry disappears. */
            switch (work->mode) {
            case 0:
            case 1:
                if ((entry->flags & BPC_ENTRY_ENTERING) != 0) {
                    if ((s32)entry->animTimer < 4) {
                        opacity = -30.0f;
                        effect = 0.0f;
                    }
                    else {
                        effect = (f32)(s32)(entry->animTimer - 4) / 6.0f;
                        opacity = (effect * 60.0f - effect * (30.0f * effect)) - 30.0f;
                    }
                }
                else if ((entry->flags & BPC_ENTRY_EXITING) != 0) {
                    if ((s32)entry->animTimer < 6) {
                        effect = 1.0f - (f32)(s32)entry->animTimer / 6.0f;
                        opacity = (effect * 60.0f - effect * (30.0f * effect)) - 30.0f;
                    }
                    else {
                        opacity = -30.0f;
                        effect = 0.0f;
                    }
                }
                else {
                    opacity = 0.0f;
                    effect = 1.0f;
                }
                iconFrame = bpTexGetFrame(statusAtlas, 1);
                corners[0].x = entryX + opacity;
                corners[0].y = entryY;
                corners[1].x = (f32)iconFrame->width;
                corners[1].y = (f32)iconFrame->height;
                bpTexSetQuadRect(entry->sprites[4].vertices, &corners[0].x);
                color.r = 0xff;
                color.g = 0xff;
                color.b = 0xff;
                color.a = (u8)(effect * 255.0f);
                bpTexSetQuadColor(entry->sprites[4].vertices, &color.r);
                frame = bpTexGetFrame(cursorAtlas, 4);
                bpTexGetFrameUv(frame, &bounds[0].x);
                {
                f32 hpRatio = (f32)(s32)entry->hp / (f32)(s32)entry->maxHp;
                f32 fillWidth = bounds[1].x - bounds[0].x;
                fillWidth *= hpRatio;
                corners[0].x = bounds[0].x;
                corners[0].y = bounds[0].y;
                corners[1].x = fillWidth;
                corners[1].y = bounds[1].y - bounds[0].y;
                bpTexSetQuadUvRect(entry->sprites[3].vertices, &corners[0].x);
                corners[0].x = entryX + 8.0f + opacity;
                corners[0].y = entryY + 4.0f;
                corners[1].x = (f32)frame->width * hpRatio;
                corners[1].y = (f32)frame->height;
                bpTexSetQuadRect(entry->sprites[3].vertices, &corners[0].x);
                }
                color.r = 0xff;
                color.g = 0xff;
                color.b = 0xff;
                color.a = (u8)(effect * 255.0f);
                bpTexSetQuadColor(entry->sprites[3].vertices, &color.r);
                break;
            }
            switch (work->mode) {
            case BPC_MODE_ANALYZE:
                opacity = bpcEntryTimerFade(entry, 2, 1, &transitionFade);
                statusFrame = bpTexGetFrame(orderAtlas, 0x39);
                corners[0].x = entryX - (f32)(statusFrame->width / 2);
                corners[0].y = entryY - (f32)(statusFrame->height / 2);
                corners[1].x = (f32)statusFrame->width;
                corners[1].y = (f32)statusFrame->height;
                bpTexSetQuadRect(entry->selectionSprite.vertices, &corners[0].x);
                color.r = 0xff;
                color.g = 0xff;
                color.b = 0xff;
                effect = opacity * 255.0f;
                color.a = (u8)effect;
                bpTexSetQuadColor(entry->selectionSprite.vertices, &color.r);
                opacity = bpcEntryTimerFade(entry, 2, 0, &transitionFade);
                statusFrame = bpTexGetFrame(orderAtlas, 0x3d);
                corners[0].x = entryX - (f32)(statusFrame->width / 2);
                corners[0].y = entryY - (f32)(statusFrame->height / 2);
                corners[1].x = (f32)statusFrame->width;
                corners[1].y = (f32)statusFrame->height;
                bpTexSetQuadRect(entry->targetSprites[0].vertices, &corners[0].x);
                color.r = 0xff;
                color.g = 0xff;
                color.b = 0xff;
                effect = opacity * 255.0f;
                color.a = (u8)effect;
                bpTexSetQuadColor(entry->targetSprites[0].vertices, &color.r);
                opacity = bpcEntryTimerFade(entry, 1, 0, &transitionFade);
                statusFrame = bpTexGetFrame(statusAtlas, 8);
                corners[0].x = entryX - (f32)(statusFrame->width / 2);
                corners[0].y = entryY - (f32)(statusFrame->height / 2);
                corners[1].x = (f32)statusFrame->width;
                corners[1].y = (f32)statusFrame->height;
                bpTexSetQuadRect(entry->targetSprites[1].vertices, &corners[0].x);
                color.r = 0xff;
                color.g = 0xff;
                color.b = 0xff;
                effect = opacity * 255.0f;
                color.a = (u8)effect;
                bpTexSetQuadColor(entry->targetSprites[1].vertices, &color.r);
                break;
            }
        }
    }
    /* Lay out the description frame and optional affinity icons. */
    if ((work->flags & BPC_FLAG_SINGLE_TARGET) != 0) {
        f32 centerX;
        f32 textWidth;
        f32 panelLeft;
        f32 panelWidth;
        f32 panelX;
        f32 textY;

        if ((work->flags & BPC_FLAG_SUPPORT_SCAN) != 0) {
            centerX = 0x113;
        } else {
            centerX = 0x135;
        }
        entryIndex = frFontNodeWidth(work->descriptionLine);
        textWidth = (f32)entryIndex;
        if ((work->flags & BPC_FLAG_SUPPORT_SCAN) != 0) {
            panelX = 145.0f;
        } else {
            panelX = (centerX - textWidth / 2.0f) - 57.0f;
        }
        iconFrame = bpTexGetFrame(statusAtlas, 0x43);
        corners[0].x = panelX;
        corners[0].y = 100.0f;
        corners[1].x = (f32)iconFrame->width;
        corners[1].y = (f32)iconFrame->height;
        bpTexSetQuadRect(work->descriptionSprites[0].vertices, &corners[0].x);
        color.r = 0xff;
        color.g = 0xff;
        color.b = 0xff;
        color.a = 0xff;
        bpTexSetQuadColor(work->descriptionSprites[0].vertices, &color.r);
        if ((work->flags & BPC_FLAG_SUPPORT_SCAN) != 0) {
            panelLeft = (f32)iconFrame->width + 145.0f;
            panelWidth = 286.0f;
        } else {
            panelLeft = (f32)iconFrame->width + ((centerX - textWidth / 2.0f) - 57.0f);
            panelWidth = ((centerX + textWidth / 2.0f + 57.0f) - 16.0f) - panelLeft;
        }
        corners[0].x = panelLeft;
        corners[0].y = 100.0f;
        corners[1].x = panelWidth;
        corners[1].y = (f32)iconFrame->height;
        bpTexSetQuadRect(work->descriptionSprites[1].vertices, &corners[0].x);
        color.r = 0xff;
        color.g = 0xff;
        color.b = 0xff;
        color.a = 0xff;
        bpTexSetQuadColor(work->descriptionSprites[1].vertices, &color.r);
        if ((work->flags & BPC_FLAG_SUPPORT_SCAN) != 0) {
            panelX = 451.0f;
        } else {
            panelX = (centerX + textWidth / 2.0f + 57.0f) - 16.0f;
        }
        iconFrame = bpTexGetFrame(statusAtlas, 0x44);
        corners[0].x = panelX;
        corners[0].y = 100.0f;
        corners[1].x = (f32)iconFrame->width;
        corners[1].y = (f32)iconFrame->height;
        bpTexSetQuadRect(work->descriptionSprites[2].vertices, &corners[0].x);
        color.r = 0xff;
        color.g = 0xff;
        color.b = 0xff;
        color.a = 0xff;
        bpTexSetQuadColor(work->descriptionSprites[2].vertices, &color.r);
        iconFrame = bpTexGetFrame(statusAtlas, 0);
        if ((work->flags & BPC_FLAG_SUPPORT_SCAN) != 0) {
            panelLeft = 116.0f;
            panelWidth = (f32)((iconFrame->width * 0x4f6) / 100);
        } else {
            panelLeft = (centerX - textWidth / 2.0f) - 86.0f;
            panelWidth = (centerX + textWidth / 2.0f + 86.0f) - panelLeft;
        }
        corners[0].x = panelLeft;
        corners[0].y = 54.0f;
        corners[1].x = panelWidth;
        corners[1].y = (f32)((iconFrame->height * 0x186) / 100);
        bpTexSetQuadRect(work->descriptionSprites[3].vertices, &corners[0].x);
        color.r = 0xff;
        color.g = 0xff;
        color.b = 0xff;
        color.a = 0xff;
        bpTexSetQuadColor(work->descriptionSprites[3].vertices, &color.r);
        panelX = centerX - textWidth / 2.0f;
        /* The text row is a float that retail converts at run time (lui 0x4426, cvt.w.s): not a folded literal. */
        textY = 41.5f;
        frFontSetLinePosition(work->descriptionLine, (s32)(16.0f * panelX), (s32)(16.0f * textY));
        frFontSetListColor(work->descriptionLine, 0xffffffffu);
        iconFrame = bpTexGetFrame(statusAtlas, 0x42);
        corners[0].x = panelX - 28.0f;
        corners[0].y = 91.0f;
        corners[1].x = (f32)iconFrame->width;
        corners[1].y = (f32)iconFrame->height;
        bpTexSetQuadRect(work->descriptionSprites[4].vertices, &corners[0].x);
        color.r = 0xff;
        color.g = 0xff;
        color.b = 0xff;
        color.a = 0xff;
        bpTexSetQuadColor(work->descriptionSprites[4].vertices, &color.r);
        corners[0].x = (centerX + textWidth / 2.0f + 28.0f) - 16.0f;
        corners[0].y = 91.0f;
        corners[1].x = (f32)iconFrame->width;
        corners[1].y = (f32)iconFrame->height;
        bpTexSetQuadRect(work->descriptionSprites[5].vertices, &corners[0].x);
        color.r = 0xff;
        color.g = 0xff;
        color.b = 0xff;
        color.a = 0xff;
        bpTexSetQuadColor(work->descriptionSprites[5].vertices, &color.r);
        if ((work->flags & BPC_FLAG_SUPPORT_SCAN) != 0) {
            modeOrFlags = work->affinityStates[0];
            switch (modeOrFlags) {
            case 1:
            case 2:
                iconFrame = bpTexGetFrame(statusAtlas, 0x3b);
                break;
            case 0:
                iconFrame = bpTexGetFrame(statusAtlas, 0x3c);
                break;
            }
            corners[0].x = 278.0f;
            corners[0].y = 113.0f;
            corners[1].x = (f32)iconFrame->width;
            corners[1].y = (f32)iconFrame->height;
            bpTexSetQuadRect(work->affinitySprites[0].vertices, &corners[0].x);
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            color.a = 0xff;
            bpTexSetQuadColor(work->affinitySprites[0].vertices, &color.r);
            modeOrFlags = work->affinityStates[1];
            switch (modeOrFlags) {
            case 1:
            case 2:
                iconFrame = bpTexGetFrame(statusAtlas, 0x3d);
                break;
            case 0:
                iconFrame = bpTexGetFrame(statusAtlas, 0x3e);
                break;
            }
            corners[0].x = 337.0f;
            corners[0].y = 113.0f;
            corners[1].x = (f32)iconFrame->width;
            corners[1].y = (f32)iconFrame->height;
            bpTexSetQuadRect(work->affinitySprites[1].vertices, &corners[0].x);
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            color.a = 0xff;
            bpTexSetQuadColor(work->affinitySprites[1].vertices, &color.r);
            modeOrFlags = work->affinityStates[2];
            switch (modeOrFlags) {
            case 1:
            case 2:
                iconFrame = bpTexGetFrame(statusAtlas, 0x3f);
                break;
            case 0:
                iconFrame = bpTexGetFrame(statusAtlas, 0x40);
                break;
            }
            corners[0].x = 396.0f;
            corners[0].y = 113.0f;
            corners[1].x = (f32)iconFrame->width;
            corners[1].y = (f32)iconFrame->height;
            bpTexSetQuadRect(work->affinitySprites[2].vertices, &corners[0].x);
            color.r = 0xff;
            color.g = 0xff;
            color.b = 0xff;
            color.a = 0xff;
            bpTexSetQuadColor(work->affinitySprites[2].vertices, &color.r);
            for (cornerIndex = 0; cornerIndex < 3; cornerIndex++) {
                u32* state = &work->affinityStates[cornerIndex];
                switch (*state) {
                case 1:
                    iconFrame = bpTexGetFrame(affinityAtlas, 0x11);
                    break;
                case 2:
                    iconFrame = bpTexGetFrame(affinityAtlas, 0x12);
                    break;
                case 0:
                    iconFrame = bpTexGetFrame(statusAtlas, 0x41);
                    break;
                }
                corners[0].x = (f32)cornerIndex * 59.0f + 304.0f;
                corners[0].y = 113.0f;
                corners[1].x = (f32)iconFrame->width;
                corners[1].y = (f32)iconFrame->height;
                bpTexSetQuadRect(work->modifierSprites[cornerIndex].vertices, &corners[0].x);
                color.r = 0xff;
                color.g = 0xff;
                color.b = 0xff;
                color.a = 0xff;
                bpTexSetQuadColor(work->modifierSprites[cornerIndex].vertices, &color.r);
            }
        }
    }
}
#pragma pop

#include "Kernel/Kwln/kwlnTask.h"






