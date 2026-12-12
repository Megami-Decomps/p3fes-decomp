#include "Kosaka/Field/k_encount.h"
#include "include_asm.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_event.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datPersona.h"
#include "Scene/resrcManager.h"
#include "Kosaka/k_assert.h"
#include "Script/scrScriptProcess.h"
#include "Scene/mt_scene.h"
#include "rw/rprandom.h"
#include "libm.h"
#include "h_permixefc.h"
#include "Kosaka/k_battle.h"
#include "Yajima/y_misc.h"
#include "libc.h"
#include "GameIds/encountIds.h"








extern f32 acosf(f32 value);
static const RwV3d sKBattleAxis = { 0.0f, 1.0f, 0.0f }; // 00683b78
static const RwV3d sKBattleForward = { 0.0f, 0.0f, 1.0f }; // 00683b88





extern void* K_Encount_UpdateBattleTask(KwlnTask* task);
extern void K_Encount_DestroyBattleTask(KwlnTask* task);
extern u16 datUnitUpdatePcFatigue(DatUnitGenusBase* genusBase);






/* Retail's successful search skips the -1 return, then the caller asserts on a negative slot. */
static inline s32 findFreeEncounterSlot(void)
{
    KwlnTask** tasks;
    s32 i;

    i = 0;
    tasks = gFldEncounterTasks;
    for (; i < 3; ++i)
    {
        if (tasks[i] == NULL)
        {
            return i;
        }
    }
    return -1;
}

/* Creates the field-side skirmish task "battle(kosaka)" (callbacks K_Encount_UpdateBattleTask /
 * K_Encount_DestroyBattleTask) for one party unit and one enemy unit: allocates its work, files it in the first free
 * gFldEncounterTasks slot (assert when none), sets a 0x78-frame duration and the reaper flag for the Reaper
 * encounter. */
// FUN_001d8b00
KwlnTask* K_Battle_CreateBattleTask(KwlnTask* parent, FldUnit* pc, FldUnit* ec)
{
    KwlnTask* task;
    EncounterWork* work;
    s32 i;
    s32 combatantsPerSide = 1;

    work = RwCalloc(1, sizeof(*work), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "battle(kosaka)",
                                          K_Encount_UpdateBattleTask, K_Encount_DestroyBattleTask, work);
    work->pc[0] = pc;
    work->pcCount = combatantsPerSide;
    work->ec[0] = ec;
    work->ecCount = combatantsPerSide;
    i = findFreeEncounterSlot();
    if (i < 0)
    {
        K_ASSERT(false, 0x29c);
    }
    work->taskSlot = i;
    gFldEncounterTasks[i] = task;
    work->duration = 0x78;
    if (((DatUnitEc*)ec->genusBase)->encountId == BTLENCOUNT_REAPER)
    {
        work->reaperFlag = 1;
    }
    return task;
}

// FUN_001d8c60
void K_Encount_SetPaused(u32 paused)
{
    s32 i = 0;
    KwlnTask** tasks = gFldEncounterTasks;

    for (; i < 3; ++i)
    {
        if (tasks[i] != NULL)
        {
            ((EncounterWork*)tasks[i]->workData)->paused = paused;
        }
    }
}

// FUN_001d8cb0
void K_Encount_ClearTasksAndFollowerState(void)
{
    memset(gFldEncounterTasks, 0, sizeof(KwlnTask*) * 3);
    Y_Misc_ResetFollowerAndSmapState();
}

// FUN_001d8cf0
void K_Encount_DestroyTasks(void)
{
    s32 i;
    for (i = 0; i < 3; ++i)
    {
        if (gFldEncounterTasks[i] != NULL)
        {
            kwlnTaskDestroyWithHierarchy(gFldEncounterTasks[i]);
        }
    }
}

// FUN_001d8d50
u32 K_Encount_GetPartyCount(KwlnTask* task)
{
    return ((EncounterWork*)task->workData)->pcCount;
}

// FUN_001d8d60
FldUnit* K_Encount_GetPartyUnit(KwlnTask* task, s32 index)
{
    EncounterWork* work;

    work = (EncounterWork*)task->workData;
    return work->pc[index];
}

/* Returns the skirmish task whose party or enemy list contains the field unit, or NULL (also for a NULL unit); used
 * as 'is this unit in a skirmish' by the follower/enemy think code. */
// FUN_001d8d80
KwlnTask* K_Encount_FindTaskOfUnit(FldUnit* unit)
{
    KwlnTask** tasks;
    s32 i;
    s32 j;

    if (unit == NULL)
    {
        return NULL;
    }
    i = 0;
    tasks = gFldEncounterTasks;
    while (i < 3)
    {
        KwlnTask* task;
        EncounterWork* work;
        s32 count;

        task = tasks[i];
        if (task != NULL)
        {
            work = (EncounterWork*)task->workData;
            j = 0;
            count = work->pcCount;
            while (j < count)
            {
                FldUnit** slot = &work->pc[j];

                if (*slot == unit)
                {
                    return task;
                }
                ++j;
            }
            j = 0;
            count = work->ecCount;
            while (j < count)
            {
                FldUnit** slot = &work->ec[j];

                if (*slot == unit)
                {
                    return task;
                }
                ++j;
            }
        }
        ++i;
    }
    return NULL;
}

// Retail offsets 0x00-0x4a8 reconstruct unit registration, facing rotation,
// field updates, and active-count aggregation; 1196 of 1200 bytes are implemented.
// Provisional name: run (fnsit over 8 logs, 86 calls): it did run and only at the first flip of a field skirmish task battle(kosaka) (gE2 2264, 3319, 4514 ...), i.e. units are appended while the task is set up; a unit joining an already running skirmish was not seen
// FUN_001d8e60
u32 K_Encount_JoinBattleTask(KwlnTask* owner, FldUnit* pc, FldUnit* ec)
{
    EncounterWork* work;
    RwV3d delta;
    RwV3d axis;
    RwV3d forward;
    u32 changed;
    RwMatrix* matrix;
    f32 angle;
    s32 i;

    work = (EncounterWork*)owner->workData;
    changed = 0;
    axis = sKBattleAxis;
    forward = sKBattleForward;
    matrix = RwMatrixCreate();
    if (pc != NULL)
    {
        work->pc[work->pcCount] = pc;
        work->pcCount += 1;
        mdlAnimSet(pc->mdl, 0, FLD_ANIM_PC_ATTACK, 0, 1);
        K_FldFrame_ClearMovePoints(pc->moverTask);

        delta.x = mdlGetMatrix(work->ec[0]->mdl)->pos.x -
                  mdlGetMatrix(pc->mdl)->pos.x;
        delta.y = mdlGetMatrix(work->ec[0]->mdl)->pos.y -
                  mdlGetMatrix(pc->mdl)->pos.y;
        delta.z = mdlGetMatrix(work->ec[0]->mdl)->pos.z -
                  mdlGetMatrix(pc->mdl)->pos.z;
        RwV3dNormalize(&delta, &delta);
        angle = 57.295776f *
                acosf(delta.x * forward.x +
                      delta.y * forward.y +
                      delta.z * forward.z);
        if (delta.x < 0.0f)
        {
            angle *= -1.0f;
        }

        matrix->at.z = 1.0f;
        matrix->up.y = 1.0f;
        matrix->right.x = 1.0f;
        matrix->up.x = 0.0f;
        matrix->right.z = 0.0f;
        matrix->right.y = 0.0f;
        matrix->at.y = 0.0f;
        matrix->at.x = 0.0f;
        matrix->up.z = 0.0f;
        matrix->pos.z = 0.0f;
        matrix->pos.y = 0.0f;
        matrix->pos.x = 0.0f;
        matrix->flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
        RwMatrixRotate(matrix, &axis, angle, rwCOMBINEPRECONCAT);
        K_FldFrame_CtlUpdateMdlMat(pc->resrc->collisCtlTask, matrix);
        if (K_Field_Get()->partyPanelTask != NULL)
        {
            h_permixefcSetPartyPanelMode(
                K_Field_Get()->partyPanelTask, pc->charId, PARTY_PANEL_FIGHT_START);
        }
        changed = 1;
    }
    if (ec != NULL)
    {
        work->ec[work->ecCount] = ec;
        work->ecCount += 1;
        mdlAnimSet(ec->mdl, 0, FLD_ANIM_ENEMY_STRIKE, 0, 1);
        K_FldFrame_ClearMovePoints(ec->moverTask);

        delta.x = mdlGetMatrix(work->pc[0]->mdl)->pos.x -
                  mdlGetMatrix(ec->mdl)->pos.x;
        delta.y = mdlGetMatrix(work->pc[0]->mdl)->pos.y -
                  mdlGetMatrix(ec->mdl)->pos.y;
        delta.z = mdlGetMatrix(work->pc[0]->mdl)->pos.z -
                  mdlGetMatrix(ec->mdl)->pos.z;
        RwV3dNormalize(&delta, &delta);
        angle = 57.295776f *
                acosf(delta.x * forward.x +
                      delta.y * forward.y +
                      delta.z * forward.z);
        if (delta.x < 0.0f)
        {
            angle *= -1.0f;
        }

        matrix->at.z = 1.0f;
        matrix->up.y = 1.0f;
        matrix->right.x = 1.0f;
        matrix->up.x = 0.0f;
        matrix->right.z = 0.0f;
        matrix->right.y = 0.0f;
        matrix->at.y = 0.0f;
        matrix->at.x = 0.0f;
        matrix->up.z = 0.0f;
        matrix->pos.z = 0.0f;
        matrix->pos.y = 0.0f;
        matrix->pos.x = 0.0f;
        matrix->flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
        RwMatrixRotate(matrix, &axis, angle, rwCOMBINEPRECONCAT);
        K_FldFrame_CtlUpdateMdlMat(ec->resrc->collisCtlTask, matrix);
        changed = 1;
    }
    if (changed == 1)
    {
        EncounterWork* activeWork;

        activeWork = (EncounterWork*)owner->workData;
        activeWork->pcTotal = activeWork->pcCount;
        activeWork->ecTotal = 0;
        i = 0;
        while (i < (s32)activeWork->ecCount)
        {
            FldUnit** slot = &activeWork->ec[i];

            activeWork->ecTotal +=
                (*slot)->genusBase->count;
            i += 1;
        }
        activeWork->totalActive = activeWork->pcTotal + activeWork->ecTotal;
    }
    RwMatrixDestroy(matrix);
    return changed;
}

/* Party hit points as this unit sees them. Retail converts both results to float as unsigned 32-bit values with no
 * mask (`bltz $v0` / `srl, andi, or, cvt.s.w, add.s` at 0x001d93d0 and 0x001d9414), so the unit declared the getters
 * itself with a 32-bit result, old style; Main/g_data.h (u16 results) is not included here. The ids are passed as
 * s16 (`lh $a0`). */

extern u32 datGetHp();
extern u32 datGetMaxHp();
/* Same result type as Main/g_data.h; declared here because this unit cannot include that header (it would bring the
 * u16 hit-point prototypes back). */
extern u32 datGetBadStatusNoDown();

#pragma push
#pragma opt_loop_invariants on /* measured: K_Encount_ListPartyBelow30PercentHp 0 edits with opt_loop_invariants on, 18 without (the element address is formed first and the member offset added to it) */
// FUN_001d9310
/* Lists the active party members that are not down (datUnitIsGenusDefeated) and below 30% of their hit points. */
s32 K_Encount_ListPartyBelow30PercentHp(EncounterRecord* record)
{
    s32 i;
    s32 found;
    f32 maxHp;
    f32 hp;

    found = 0;
    memset(record, 0, sizeof(EncounterRecord));
    for (i = 1; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i) && datUnitIsGenusDefeated(gFldUnitsPc[i].genusBase) != 1)
        {
            maxHp = datGetMaxHp((s16)gFldUnitsPc[i].charId);
            hp = datGetHp((s16)gFldUnitsPc[i].charId);
            if (hp / maxHp < 0.3f)
            {
                record->ids[record->count] = gFldUnitsPc[i].charId;
                record->count++;
                found = 1;
            }
        }
    }
    return found;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on /* measured: K_Encount_ListPoisonedPartyAbove30PercentHp 0 edits with opt_loop_invariants on, 25 without (the element address is formed first and the member offset added to it) */
// FUN_001d94d0
/* Lists the active party members with status bit 0x80 set that still have at least 30% of their hit points. */
s32 K_Encount_ListPoisonedPartyAbove30PercentHp(EncounterRecord* record)
{
    s32 i;
    s32 found;
    f32 maxHp;
    f32 hp;

    found = 0;
    memset(record, 0, sizeof(EncounterRecord));
    for (i = 1; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i) && (datGetBadStatusNoDown((s16)gFldUnitsPc[i].charId) & UNIT_BADSTATUS_POISON) != 0)
        {
            maxHp = datGetMaxHp((s16)gFldUnitsPc[i].charId);
            hp = datGetHp((s16)gFldUnitsPc[i].charId);
            if (hp / maxHp >= 0.3f)
            {
                record->ids[record->count] = gFldUnitsPc[i].charId;
                record->count++;
                found = 1;
            }
        }
    }
    return found;
}
#pragma pop

#pragma push
#pragma opt_loop_invariants on /* measured: K_Encount_ListPartyBetween30And60PercentHp 0 edits with opt_loop_invariants on, 20 without (the element address is formed first and the member offset added to it) */
// FUN_001d96a0
/* Lists the active party members between 30% and 60% of their hit points. */
s32 K_Encount_ListPartyBetween30And60PercentHp(EncounterRecord* record)
{
    s32 i;
    s32 found;
    f32 maxHp;
    f32 hp;
    f32 ratio;

    found = 0;
    memset(record, 0, sizeof(EncounterRecord));
    for (i = 1; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i))
        {
            maxHp = datGetMaxHp((s16)gFldUnitsPc[i].charId);
            hp = datGetHp((s16)gFldUnitsPc[i].charId);
            ratio = hp / maxHp;
            if (ratio >= 0.3f && ratio < 0.6f)
            {
                record->ids[record->count] = gFldUnitsPc[i].charId;
                record->count++;
                found = 1;
            }
        }
    }
    return found;
}
#pragma pop
