#include "Kosaka/Field/k_fldCamera.h"
#include "include_asm.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/k_assert.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/k_view.h"
#include "Graphics/Model/mdlManager.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "h_cdvd.h"
#include "libm.h"
#include "temporary.h"

#include "Kosaka/Field/k_encount.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_event.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datCalc.h"
#include "Script/scrScriptProcess.h"
#include "rw/rprandom.h"
#include "h_permixefc.h"
#include "Kosaka/Field/k_dungeon.h"
#include "hsndIds.h"
#include "Yajima/y_misc_internal.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "g_flags.h"
extern f32 acosf(f32 value);
#include "Kosaka/Field/k_fldFilter.h"
#include "rw/rwcore.h"








/* W421 probe floors for K_FldCamera_CreateFieldCameraControlerTask: declaration-order variants and the
 * scalar field-address helper stayed nd16/object356/window368 (0.044944);
 * parent-local materialization also stayed nd16/356/368. Direct frame-field
 * expressions worsened to nd188/object332/window368 (0.566265). */
/* W423 retained parent/task local merge: nd16/object356/window368
 * (0.044944) -> nd14/356/368 (0.039326); parentTask carries the created
 * task through destruction, cylinder creation, and return. */
/* measured: K_Encount_PickWeightedObjectEntry nd 49 -> 14 with scoped opt_lifetimes (retail frees the loop temporaries early), -> 0 with a separate pointer local per weight loop. */
#pragma push
#pragma opt_lifetimes on
/* Weighted pick of an object entry: selects the 15-entry EncounterGroup of the floor's area (objectGroupId, per the
 * dungeon / boss map ranges), adds up the weights (entries flagged 1 count double while the floor effect is 2),
 * asserts a non-zero total and returns the entry whose cumulative weight passes RpRandom() % total. */
// FUN_001d78c0
EncounterGroupEntry* K_Encount_PickWeightedObjectEntry(u32 mapId, u16 minor, u32 area)
{
    s32 roll;
    EncounterGroupEntry* chosen;
    s32 i;
    s32 sum;
    EncounterAreaData* areas;
    EncounterGroup* group;
    s32 map;
    EncounterGroupEntry* entry;
    EncounterGroupEntry* candidate;
    u32 total;
    s32 multiplier;

    chosen = NULL;
    map = mapId & 0xffff;
    if ((0x14 <= map && map < 0x1d && minor == 0) ||
        (0x28 <= map && map < 0x31 && minor == 0) ||
        (0x33 <= map && map <= 0x3a) ||
        (0x47 <= map && map < 0x4f))
    {
        areas = gFldEncountAreas;
        group = gFldEncountGroups + areas[area & 0xffff].objectGroupId;
    }
    else if (0x1f <= map && map < 0x28)
    {
        group = gFldEncountGroups + gFldEncountMaps[map - 31].areas[(minor & 0xffff) - 1].objectGroupId;
    }
    else
    {
        return NULL;
    }
    multiplier = 1;
    if (K_FldDungeon_GetFloorEffect() == FLDDUNGEON_FLOOR_EFFECT_NO_SHADOWS)
    {
        multiplier = 2;
    }
    i = 0;
    total = 0;
    for (; i < 15; i++)
    {
        entry = &group->entries[i];
        if (entry->id != 0)
        {
            if (entry->flags & 1)
            {
                total += multiplier * entry->weight;
            }
            else
            {
                total += entry->weight;
            }
        }
    }
    K_ASSERT(total != 0, 0x147);
    roll = RpRandom() % total;
    i = 0;
    sum = 0;
    for (; i < 15; i++)
    {
        candidate = &group->entries[i];
        if (candidate->id != 0)
        {
            if (candidate->flags & 1)
            {
                sum += multiplier * candidate->weight;
            }
            else
            {
                sum += candidate->weight;
            }
            if (roll < sum)
            {
                chosen = candidate;
                break;
            }
        }
    }
    return chosen;
}
#pragma pop



/* measured: K_Encount_GetCombatantUnit nd 144 -> 0 with scoped opt_loop_invariants (retail loads each count once) and one counter per loop. */
#pragma push
#pragma opt_loop_invariants on
/* Maps a flat combatant index (party members first, then the living members of every enemy unit) to the DatUnit of
 * that combatant; NULL past the end. */
// FUN_001d7b70
static DatUnit* K_Encount_GetCombatantUnit(KwlnTask* task, s32 index)
{
    EncounterWork* work;
    s32 pcIndex;
    s32 unitIndex;
    s32 counted;
    s32 ecIndex;

    work = (EncounterWork*)task->workData;
    counted = 0;
    for (pcIndex = 0; pcIndex < work->pcCount; pcIndex++) {
        if (index == counted) {
            return work->pc[pcIndex]->genusBase->unit;
        }
        counted++;
    }
    for (ecIndex = 0; ecIndex < work->ecCount; ecIndex++) {
        for (unitIndex = 0; unitIndex < 6; unitIndex++) {
            if (fldGetMember(work->ec[ecIndex], unitIndex)->id != 0) {
                if (index == counted) {
                    return fldGetMember(work->ec[ecIndex], unitIndex);
                }
                counted++;
            }
        }
    }
    return NULL;
}
#pragma pop


/* measured: opt_loop_invariants hoists the encounter index base in the typed walk (nd 98 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* The same flat walk as K_Encount_GetCombatantUnit but returns the FldUnit that owns the combatant. */
// FUN_001D7C60
static FldUnit* K_Encount_GetCombatantFldUnit(KwlnTask* task, s32 flatIndex)
{
    s32 unitIndex;
    s32 flatUnitIndex;
    s32 pcIndex;
    s32 pcCount;
    s32 ecIndex;
    s32 ecCount;
    EncounterWork* work;

    work = (EncounterWork*)task->workData;
    flatUnitIndex = 0;
    pcIndex = 0;
    pcCount = work->pcCount;
    while (pcIndex < pcCount)
    {
        if (flatIndex == flatUnitIndex)
        {
            return work->pc[pcIndex];
        }
        flatUnitIndex++;
        pcIndex++;
    }

    ecIndex = 0;
    ecCount = work->ecCount;
    while (ecIndex < ecCount)
    {
        unitIndex = 0;
        while (unitIndex < 6)
        {
            if (fldGetMember(work->ec[ecIndex], unitIndex)->id != 0)
            {
                if (flatIndex == flatUnitIndex)
                {
                    return work->ec[ecIndex];
                }
                flatUnitIndex++;
            }
            unitIndex++;
        }
        ecIndex++;
    }
    return NULL;
}

#pragma pop
#pragma opt_loop_invariants reset
extern void sdkSndStartStream(s32 bank, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
extern u32 pbTryAutoHeal(DatUnit* unit);
extern u32 brDataApplyFieldAutoAttack(DatUnit* unit, DatUnit* target);
extern void* K_FldFrame_StartEplSlot(KwlnTask* eplTask, const RwV3d* position);
extern void K_FldFrame_SetEplSlotStatus(KwlnTask* task, void* index, u32 value);
extern void K_FldFrame_StopEplSlot(KwlnTask* task, void* handle);

/* The address of an enemy slot as a value (retail forms it base first at every use, and again after the calls of the removal loop). */
static inline FldUnit** encounterEnemySlot(EncounterWork* work, u32 index)
{
    return &work->ec[index];
}

/* Update of the 'battle(kosaka)' task: the automatic field fight between a party unit and an enemy unit. State 0
 * centres the effect between them, turns both to face each other, counts the combatants and picks a random living
 * attacker; state 1 waits `duration` frames, lets the selected combatant attack a random living opponent (a Reaper
 * fight skips the party's attack), updates the party panel, destroys defeated enemy units and the effect when one
 * side is down; state 2 stops the task. */
// FUN_001d7d40
void* K_Encount_UpdateBattleTask(KwlnTask* task)
{
    RwV3d center;
    RwV3d direction;
    RwV3d axis;
    RwV3d forward;
    RwV3d position;
    RwV3d ecPosition;
    RwMatrix* matrix;
    f32 angle;
    FldUnit* unit;
    DatUnit* victim;
    s32 pcIndex;
    s32 ecIndexB;
    s32 ecIndex;
    s32 pcIndexD;
    s32 compactIndex;
    FldUnit** pcSlot;
    FldUnit** selectedSlot;
    FldUnit** compactSlot;
    FldUnit** slotB;
    FldUnit** sumSlot;
    FldUnit** ecSlot;
    FldUnit** pcSlotD;
    s32 dead;
    u32 level;
    EncounterWork* work;
    EncounterWork* encounter;

    work = (EncounterWork*)task->workData;
    if (work->paused == 1)
    {
        return KWLNTASK_CONTINUE;
    }
    switch (work->state)
    {
        case 0:
            axis = sEncountAxis;
            forward = sEncountForward;
            center.x = mdlGetMatrix(work->pc[0]->mdl)->pos.x + mdlGetMatrix(work->ec[0]->mdl)->pos.x;
            center.y = mdlGetMatrix(work->pc[0]->mdl)->pos.y + mdlGetMatrix(work->ec[0]->mdl)->pos.y;
            center.z = mdlGetMatrix(work->pc[0]->mdl)->pos.z + mdlGetMatrix(work->ec[0]->mdl)->pos.z;
            center.x = center.x / 2.0f;
            center.y = center.y / 2.0f;
            center.y = center.y + 3.0f;
            center.z = center.z / 2.0f;
            work->effectHandle = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI], &center);
            K_FldFrame_SetEplSlotStatus(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI], work->effectHandle, MDL_EFFECT_LAYER_FRONT);
            matrix = RwMatrixCreate();
            direction.x = mdlGetMatrix(work->ec[0]->mdl)->pos.x - mdlGetMatrix(work->pc[0]->mdl)->pos.x;
            direction.y = mdlGetMatrix(work->ec[0]->mdl)->pos.y - mdlGetMatrix(work->pc[0]->mdl)->pos.y;
            direction.z = mdlGetMatrix(work->ec[0]->mdl)->pos.z - mdlGetMatrix(work->pc[0]->mdl)->pos.z;
            RwV3dNormalize(&direction, &direction);
            angle = 57.295776f *
                    acosf(direction.x * forward.x + direction.y * forward.y + direction.z * forward.z);
            if (direction.x < 0.0f)
            {
                angle = angle * -1.0f;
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
            RwMatrixRotate(matrix, &axis, angle, 1);
            K_FldFrame_CtlUpdateMdlMat(work->pc[0]->resrc->collisCtlTask, matrix);
            direction.x = -direction.x;
            direction.y = -direction.y;
            direction.z = -direction.z;
            angle = 57.295776f *
                    acosf(direction.x * forward.x + direction.y * forward.y + direction.z * forward.z);
            if (direction.x < 0.0f)
            {
                angle = angle * -1.0f;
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
            RwMatrixRotate(matrix, &axis, angle, 1);
            K_FldFrame_CtlUpdateMdlMat(work->ec[0]->resrc->collisCtlTask, matrix);
            RwMatrixDestroy(matrix);
            mdlAnimSet(work->pc[0]->mdl, 0, FLD_ANIM_PC_ATTACK, 0, 1);
            mdlAnimSetSpeed(work->pc[0]->mdl, 0, 1.0f);
            mdlAnimSet(work->ec[0]->mdl, 0, FLD_ANIM_ENEMY_STRIKE, 0, 1);
            mdlAnimSetSpeed(work->ec[0]->mdl, 0, 1.0f);
            K_FldFrame_ClearMovePoints(work->pc[0]->moverTask);
            K_FldFrame_ClearMovePoints(work->ec[0]->moverTask);
            encounter = (EncounterWork*)task->workData;
            encounter->pcTotal = encounter->pcCount;
            encounter->ecTotal = 0;
            {
                s32 k;

                for (k = 0; k < encounter->ecCount; k++)
                {
                    sumSlot = encounterEnemySlot(encounter, k);
                    encounter->ecTotal += (*sumSlot)->genusBase->count;
                }
            }
            encounter->totalActive = encounter->pcTotal + encounter->ecTotal;
            work->selectedFlatIndex = RpRandom() % work->totalActive;
            while (datCalcIsDead(K_Encount_GetCombatantUnit(task, work->selectedFlatIndex), 0) != 0)
            {
                work->selectedFlatIndex++;
                if (work->selectedFlatIndex >= work->totalActive)
                {
                    work->selectedFlatIndex = 0;
                }
            }
            if (K_Field_Get()->partyPanelTask != NULL)
            {
                h_permixefcSetPartyPanelMode(K_Field_Get()->partyPanelTask, work->pc[0]->charId, PARTY_PANEL_FIGHT_START);
            }
            work->state++;
            break;

        case 1:
            if (work->progress > work->duration)
            {
                if (work->selectedFlatIndex < work->pcTotal)
                {
                    if (work->reaperFlag == 0)
                    {
                        if (pbTryAutoHeal(K_Encount_GetCombatantUnit(task, work->selectedFlatIndex)) != 0)
                        {
                            position = mdlGetMatrix(work->pc[work->selectedFlatIndex]->mdl)->pos;
                            K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_KAIFKU], &position);
                            if (K_FldEvent_IsUnitWithinDistOfHero(work->pc[work->selectedFlatIndex], 2400.0f) == 1)
                            {
                                sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, 1);
                            }
                        }
                        else
                        {
                            if (K_FldEvent_IsUnitWithinDistOfHero(work->pc[work->selectedFlatIndex], 2400.0f) == 1)
                            {
                                sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, 0);
                            }
                            encounter = (EncounterWork*)task->workData;
                            do
                            {
                                victim = K_Encount_GetCombatantUnit(task, RpRandom() % encounter->ecTotal + encounter->pcTotal);
                            } while (victim->hp <= 0);
                            brDataApplyFieldAutoAttack(K_Encount_GetCombatantUnit(task, work->selectedFlatIndex), victim);
                            unit = K_Encount_GetCombatantFldUnit(task, work->selectedFlatIndex);
                            level = datPersonaGetLevelByPcId(unit->charId);
                            if ((u32)unit->aiLevel < level)
                            {
                                unit->aiLevel = level;
                                if (K_Field_Get()->partyPanelTask != NULL)
                                {
                                    h_permixefcSetPartyPanelMode(K_Field_Get()->partyPanelTask, unit->charId, PARTY_PANEL_LEVEL_UP);
                                    scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, unit->scrMemory, unit->scrSize, Y_REPORT_PROC_LV_UP);
                                }
                            }
                        }
                    }
                }
                else
                {
                    if (K_FldEvent_IsUnitWithinDistOfHero(work->ec[0], 2400.0f) == 1)
                    {
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, 0);
                    }
                    encounter = (EncounterWork*)task->workData;
                    do
                    {
                        victim = K_Encount_GetCombatantUnit(task, RpRandom() % encounter->pcTotal);
                    } while (victim->hp <= 0);
                    brDataApplyFieldAutoAttack(K_Encount_GetCombatantUnit(task, work->selectedFlatIndex), victim);
                }
                dead = 0;
                for (pcIndex = 0; pcIndex < work->pcCount; pcIndex++)
                {
                    pcSlot = &work->pc[pcIndex];
                    if (datUnitIsGenusDefeated((*pcSlot)->genusBase) == 0)
                    {
                        dead++;
                    }
                    else
                    {
                        if (K_Field_Get()->partyPanelTask != NULL)
                        {
                            h_permixefcSetPartyPanelMode(K_Field_Get()->partyPanelTask, (*pcSlot)->charId, PARTY_PANEL_KNOCKED_OUT);
                        }
                        if (mdlAnimGetId((*pcSlot)->mdl, 0) != 0x15)
                        {
                            mdlAnimSet((*pcSlot)->mdl, 0, FLD_ANIM_PC_KNOCKED_OUT, 2, 0);
                        }
                    }
                }
                if (dead == 0)
                {
                    for (ecIndexB = 0; ecIndexB < work->ecCount; ecIndexB++)
                    {
                        slotB = encounterEnemySlot(work, ecIndexB);
                        if (*slotB != NULL && (*slotB)->genusBase != NULL)
                        {
                            mdlAnimSet((*slotB)->mdl, 0, 0, 2, 1);
                        }
                    }
                    K_FldFrame_StopEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI], work->effectHandle);
                    work->state = 2;
                }
                else
                {
                    dead = 0;
                    for (ecIndex = 0; ecIndex < work->ecCount; ecIndex++)
                    {
                        ecSlot = encounterEnemySlot(work, ecIndex);
                        if (*ecSlot != NULL)
                        {
                            if (datUnitIsGenusDefeated((*ecSlot)->genusBase) == 0)
                            {
                                dead++;
                            }
                            else
                            {
                                ecPosition = mdlGetMatrix((*ecSlot)->mdl)->pos;
                                ecPosition.y = ecPosition.y + 100.0f;
                                selectedSlot = &work->pc[work->selectedFlatIndex];
                                if (K_FldEvent_IsUnitWithinDistOfHero(*selectedSlot, 2400.0f) == 1)
                                {
                                    sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 2, HSND_BSE_FIELD_ENEMY_DEFEAT);
                                }
                                K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_SIBOU], &ecPosition);
                                K_FldUnit_Destroy(*encounterEnemySlot(work, ecIndex));
                                K_FldUnit_RebuildEventGrid();
                                *encounterEnemySlot(work, ecIndex) = NULL;
                                work->ecCount--;
                                for (compactIndex = 0; compactIndex < work->ecCount; compactIndex++)
                                {
                                    compactSlot = encounterEnemySlot(work, compactIndex);
                                    if (work->ec[compactIndex] == NULL)
                                    {
                                        *compactSlot = work->ec[compactIndex + 1];
                                    }
                                }
                            }
                        }
                    }
                    if (dead == 0)
                    {
                        for (pcIndexD = 0; pcIndexD < work->pcCount; pcIndexD++)
                        {
                            pcSlotD = &work->pc[pcIndexD];
                            if (*pcSlotD != NULL && (*pcSlotD)->genusBase != NULL &&
                                datUnitIsGenusDefeated((*pcSlotD)->genusBase) != 1)
                            {
                                mdlAnimSet((*pcSlotD)->mdl, 0, 0, 2, 1);
                            }
                        }
                        K_FldFrame_StopEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI], work->effectHandle);
                        work->state = 2;
                    }
                    else
                    {
                        do
                        {
                            work->selectedFlatIndex++;
                            if (work->selectedFlatIndex >= work->totalActive)
                            {
                                work->selectedFlatIndex = 0;
                            }
                        } while (datCalcIsDead(K_Encount_GetCombatantUnit(task, work->selectedFlatIndex), 0) != 0);
                        if (work->duration > 0x16)
                        {
                            work->duration = 0x16;
                        }
                        work->progress = 0;
                    }
                }
            }
            else
            {
                work->progress = work->progress + 1;
            }
            break;

        case 2:
            return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// Retail offsets 0x00-0x4a8 reconstruct unit registration, facing rotation,
// field updates, and active-count aggregation; 1196 of 1200 bytes are implemented.











// num of pixels in a single quad

// 256 bytes

/* The filter controller keeps the first six words in the small-BSS block. */

/* This word belongs to the neighbouring field-resource work block. */


/* Work data for the field camera controller (the public header intentionally
 * keeps the post-camera fields opaque). */






/* Return the closest camera point to the controlled character. */


/* Destroy of the 'battle(kosaka)' task: for each party unit may roll datUnitUpdatePcFatigue (50%, flag 0xC22 clear, scenario
 * 0) and restores its party panel entry when it survived, frees the task's slot in gFldEncounterTasks and the work. */
// FUN_001d89b0
void K_Encount_DestroyBattleTask(KwlnTask* task)
{
    EncounterWork* work;
    u32 i;

    work = (EncounterWork*)task->workData;
    for (i = 0; i < work->pcCount; ++i)
    {
        FldUnit** slot = &work->pc[i];
        if ((*slot)->genusBase != NULL)
        {
            if (datGetFlag(FLG_SKIP_FIELD_BATTLE_FATIGUE_ROLL) == 0 &&
                datGetScenarioMode() == 0 &&
                RpRandom() % 100 < 50)
            {
                datUnitUpdatePcFatigue((*slot)->genusBase);
            }
            if (datUnitIsGenusDefeated((*slot)->genusBase) == 0)
            {
                if (K_Field_Get()->partyPanelTask != NULL)
                {
                    h_permixefcSetPartyPanelMode(K_Field_Get()->partyPanelTask, (*slot)->charId, PARTY_PANEL_NORMAL);
                }
            }
        }
    }
    gFldEncounterTasks[work->taskSlot] = NULL;
    RwFree(task->workData);
}
