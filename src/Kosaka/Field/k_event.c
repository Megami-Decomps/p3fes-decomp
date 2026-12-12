#include "rw/rwcore.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/Field/k_fldObject.h"
#include "include_asm.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Kosaka/Field/k_minorIds.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Graphics/Model/mdlManager.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_snd.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_field.h"
#include "h_cdvd.h"
#include "Main/Game/game_support.h"

#include "Kosaka/k_misc.h"
#include "Kosaka/Field/k_encount.h"
#include "h_pad.h"
#include "Main/Battle/Data/datUnit.h"
#include "fr_font_internal.h"
#include "Kosaka/k_battle.h"
#include "Kosaka/k_data.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Script/scrScriptProcess.h"
#include "Battle/btlFade.h"
#include "g_flags.h"
#include "Main/g_data.h"
#include "nmCmdList.h"
#include "Main/Battle/Data/datCalc.h"
#include "Kosaka/k_vpad.h"
#include "Camp/h_camp.h"
#include "Battle/battle.h"
#include "h_fade.h"
#include "Kosaka/k_assert.h"
#include "Kosaka/k_support.h"
#include "temporary.h"
#include "Graphics/Model/mdlFile.h"
#include "Yajima/y_misc.h"
#include "Yajima/y_timeLimit.h"
#include "Yajima/y_stparts.h"
#include "Graphics/Model/mdlEffect.h"
#include "h_permixefc.h"
#include "Event/mt_misc.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
#include "GameIds/encountIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "hsndIds.h"
#include "Battle/btlStartInfo.h"
#include "Graphics/Model/mdlEffectIds.h"
extern u32 K_Scene_IsBossFloor(void);
extern void* K_FldFrame_StartEplSlot(void* eplTask, const RwV3d* pos);
extern void K_FldFrame_SetEplSlotStatus(void* task, void* index, u32 value);
extern KwlnTask* K_FldUnit_CreateBadstatCtlTask(KwlnTask* parent, FldUnit* unit);
typedef struct FldUnitNode
{
    Resrc base;
    RwV3d pos;
} FldUnitNode;




KwlnTask* K_FldEvent_CreateDrawCmdTask(KwlnTask* fldEventTask);

extern f32 acosf(f32 x);

static const s16 sFldEventAverageThresholds[8] = // 006836b0
{
    10, 3, 20, 4, 100, 5, -1, -1,
};
extern s32 K_FldEvent_FindNearestPcIndex(const FldUnit* unit, f32 maxDist);
u32 K_FldEvent_IsPosWithinFov(const RwMatrix* viewerMat,
                               const RwV3d* targetPos,
                               f32 fov);


extern void K_Abort(const char* message, const char* file, s32 line);
extern void K_FldEvent_ReleaseTableData(void);
extern u32 K_FldEvent_AreOrdersAllowed(void);
extern u32 K_FldEvent_WillEnemyEngage(const FldUnit* unit);
extern void* K_FldEvent_FindNearestVisibleEnemyInFov(const FldUnit* unit, f32 maxDist, f32 fov);
extern void K_FldEvent_SetDrawCmdText(KwlnTask* task, const char* text);

// FUN_001c5ee0
u16 K_FldEvent_FindFldHitAt(const RwV3d* heroPos, ResrcFldHit** fldHitDst)
{
    u16 resTypeId;
    ResrcFldHit* hit;
    const RwV3d* tri[3];
    RwV3d normal;
    static const RwV3d sFldHitNormal = {0.0f, 1.0f, 0.0f}; // 006836c0

    resTypeId = -1;
    hit = (ResrcFldHit*)MT_Scene_GetResListHead(RESRC_TYPE_FLDHIT);

    if (K_Scene_IsRandomDungeonFloor() == true)
    {
        return -1;
    }

    while (hit != NULL)
    {
        normal = sFldHitNormal;

        tri[0] = &hit->vertices[0];
        tri[1] = &hit->vertices[1];
        tri[2] = &hit->vertices[2];
        if (K_FldFrame_IsPointInTriangle(heroPos, tri, &normal) == true)
        {
            if ((heroPos->y < tri[0]->y + 100.0f) && (heroPos->y > tri[0]->y - 100.0f))
            {
                resTypeId = hit->base.resTypeId;
                *fldHitDst = hit;
                break;
            }
        }

        tri[0] = &hit->vertices[1];
        tri[1] = &hit->vertices[2];
        tri[2] = &hit->vertices[3];
        if (K_FldFrame_IsPointInTriangle(heroPos, tri, &normal) == true)
        {
            if ((heroPos->y < tri[0]->y + 100.0f) && (heroPos->y > tri[0]->y - 100.0f))
            {
                resTypeId = hit->base.resTypeId;
                *fldHitDst = hit;
                break;
            }
        }

        hit = (ResrcFldHit*)hit->base.next;
    }  

    return resTypeId;
}

/* 0 in majors 4 .. 10, 12, 14, 0x21 (the forest), 0x27 (the Abyss of Time hub) and a few minors, 1 elsewhere; gates
 * the Square press that opens the party order menu. */
// FUN_001c6080
u32 K_FldEvent_AreOrdersAllowed(void)
{
    MtScene* scene;
    s32 major;
    u32 result;

    result = 1;
    scene = gMtScene;
    major = scene->fldMajorId;
    if (major == FLD_MAJOR_ANSWER_DORM || major == FLD_MAJOR_ANSWER_PAULOWNIA_MALL || major == FLD_MAJOR_SCHOOL || major == FLD_MAJOR_DORM || major == FLD_MAJOR_PAULOWNIA_MALL ||
        major == FLD_MAJOR_STRIP_MALL || major == FLD_MAJOR_STATION || major == FLD_MAJOR_SHRINE || major == FLD_MAJOR_GODAIGO ||
        major == FLD_MAJOR_FOREST || major == FLD_MAJOR_ABYSS_OF_TIME ||
        (major == FLD_MAJOR_ADAMAH && scene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
        (major == FLD_MAJOR_ADAMAH && scene->fldMinorId == FLD_MINOR_BLOCK_FIXED_52) ||
        (major == FLD_MAJOR_ADAMAH && scene->fldMinorId == FLD_MINOR_BLOCK_FIXED_53) ||
        (major == FLD_MAJOR_JOURNEY_BLOCK_7 && scene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (major == FLD_MAJOR_DUNGEON && scene->fldMinorId == FLD_MINOR_DUNGEON_ENTRANCE) ||
        (major == FLD_MAJOR_DUNGEON && scene->fldMinorId == FLD_MINOR_DUNGEON_FIRST_FLOOR) ||
        (major == FLD_MAJOR_UNDERGROUND && scene->fldMinorId == 1) ||
        (major == FLD_MAJOR_MOONLIGHT_BRIDGE && scene->fldMinorId == 1))
    {
        result = 0;
    }
    return result;
}

/* Tests whether a target position lies inside a horizontal field of view of the viewer: both yaw angles (from the
 * viewer's at vector and from the vector to the target) are taken as 0..360 degrees and the target must be within fov
 * / 2 of the viewer's, with the wrap around 0 / 360 handled. */
// FUN_001c6200
u32 K_FldEvent_IsPosWithinFov(const RwMatrix* viewerMat, const RwV3d* targetPos, f32 fov)
{
    u32 isWithinFov;
    RwV3d viewDir;
    RwV3d targetDir;
    RwV3d forward = {0.0f, 0.0f, 1.0f};
    f32 viewAngle;
    f32 halfFov;
    f32 targetAngle;

    isWithinFov = false;
    halfFov = fov / 2.0f;

    RwV3dNormalize(&viewDir, &viewerMat->at);

    targetDir.x = targetPos->x - viewerMat->pos.x;
    targetDir.y = targetPos->y - viewerMat->pos.y;
    targetDir.z = targetPos->z - viewerMat->pos.z;
    RwV3dNormalize(&targetDir, &targetDir);

    viewAngle = gRadToDegFactor3 * acosf((viewDir.x * forward.x) +
                                         (viewDir.y * forward.y) +
                                         (viewDir.z * forward.z));
    if (viewDir.x < 0.0f)
    {
        viewAngle *= -1.0f;
    }
    viewAngle += 180.0f;

    targetAngle = gRadToDegFactor3 * acosf((targetDir.x * forward.x) +
                                           (targetDir.y * forward.y) +
                                           (targetDir.z * forward.z));
    if (targetDir.x < 0.0f)
    {
        targetAngle *= -1.0f;
    }
    targetAngle += 180.0f;

    if (!(viewAngle + halfFov <= 360.0f))
    {
        if ((viewAngle - halfFov <= targetAngle) || !((viewAngle + halfFov) - 360.0f < targetAngle))
        {
            isWithinFov = true;
        }
    }
    else
    {
        if (viewAngle - halfFov < 0.0f)
        {
            if (!(viewAngle + halfFov < targetAngle) || ((viewAngle - halfFov) + 360.0f <= targetAngle))
            {
                isWithinFov = true;
            }
        }
        else if (!(viewAngle + halfFov < targetAngle) && (viewAngle - halfFov <= targetAngle))
        {
            isWithinFov = true;
        }
    }

    return isWithinFov;
}

// Reconstructed cell search, nearest-distance filtering, and collision raycast.
// Residual MWCC register/control-flow ordering remains; 744B object vs 768B retail window.
// FUN_001C6450
u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat,
                            const RwV3d* targetPos,
                            f32 fov,
                            f32 maxDist)
{
    RwV3d delta;
    RwLine line;
    RwV3d hitPoint;
    s32 result;
    u32 rayResult;

    result = false;
    if (K_FldEvent_IsPosWithinFov(viewerMat, targetPos, fov) == true)
    {
        delta.x = targetPos->x - viewerMat->pos.x;
        delta.y = targetPos->y - viewerMat->pos.y;
        delta.z = targetPos->z - viewerMat->pos.z;
        if (RwV3dLength(&delta) < maxDist)
        {
            line.start = viewerMat->pos;
            line.end = *targetPos;
            line.start.y += 100.0f;
            line.end.y += 100.0f;
            if (K_FldFrame_Raycast(line, &hitPoint) == true)
            {
                return false;
            }

            hitPoint = line.start;
            line.start = line.end;
            line.end = hitPoint;
            rayResult = K_FldFrame_Raycast(line, &hitPoint);
            result = true;
            if (rayResult == true)
            {
                return false;
            }
        }
    }
    return result;
}

#pragma push
/* Removing this loses K_FldEvent_WillEnemyEngage (MATCH nd0 -> MISMATCH nd169) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma opt_loop_invariants on
/* True when flag 0xc65 is set; otherwise averages the level (aiLevel) of the active party units and returns false
 * when the enemy's level is at least 3 / 4 / 5 under that average (average <= 10 / 20 / 100); the enemy think procs
 * chase on true and avoid on false. */
// FUN_001c65e0 MATCHING
u32 K_FldEvent_WillEnemyEngage(const FldUnit* unit)
{
    s32 i;
    s32 j;
    s32 active;
    s32 sum;
    s32 average;
    u32 result;
    u32 expected;
    u32 valid;
    const FldUnit* target;
    target = unit;
    result = true;
    expected = result;
    if (datGetFlag(FLG_FIELD_ENEMY_ENGAGE_ANY_LEVEL) == expected)
    {
        return expected;
    }
    sum = 0;
    active = 0;
    {
        FldUnit* units;
        i = 0;
        units = gFldUnitsPc;
        for (; i < FLDUNIT_PC_MAX; i++)
        {
            valid = false;
            if (units[i].genusBase != NULL && units[i].resrc != NULL)
            {
                valid = true;
            }
            valid = valid != false;
            if (valid == 1)
            {
                sum += units[i].aiLevel;
                active++;
            }
        }
    }

    average = sum / active;
    for (j = 0; sFldEventAverageThresholds[j * 2] != -1; j++)
    {
        if (average <= sFldEventAverageThresholds[j * 2])
        {
            if ((average - target->aiLevel) >= sFldEventAverageThresholds[j * 2 + 1])
            {
                result = false;
            }
            break;
        }
    }
    return result;
}
#pragma pop
/* gFldEventUnitGrid is a 4x4 grid of 0xc4-byte cells (FldEventCell: 24 unit slots, then 25 collision-table
 * slots). The typed layout takes K_FldEvent_FindNearestVisibleEnemy from nd 46 to 40 and K_FldEvent_FindNearestVisibleEnemyInFov from 39 to 33; reading
 * cell[i] in place (no candidate pointer) is what makes the compiler recompute the slot address after each
 * branch as retail does. */
// FUN_001c6720
FldUnit* K_FldEvent_FindNearestVisibleEnemy(const FldUnit* unit, f32 maxDist)
{
    const RwV3d* viewerPos;
    FldUnit* result;
    s32 rawZ;
    RwV3d delta;
    s32 x;
    RwV3d hitPoint;
    f32 nearest;
    s32 rawX;
    s32 z;
    s32 i;
    f32 distance;
    RwLine line;
    FldUnit** cell;

    result = NULL;
    nearest = gFltMax;
    viewerPos = &mdlGetMatrix(unit->mdl)->pos;
    x = 0;
    if (K_Scene_IsRandomDungeonFloor() != false)
    {
        rawX = (s32)((s32)(viewerPos->x + 400.0f) / 800.0f);
        x = rawX >> 2;
        if (rawX < 0)
        {
            x = (rawX + 3) >> 2;
        }
    }

    viewerPos = &mdlGetMatrix(unit->mdl)->pos;
    z = 0;
    if (K_Scene_IsRandomDungeonFloor() != false)
    {
        rawZ = (s32)((s32)(viewerPos->z + 400.0f) / 800.0f);
        z = rawZ >> 2;
        if (rawZ < 0)
        {
            z = (rawZ + 3) >> 2;
        }
    }

    i = 0;
    cell = gFldEventUnitGrid.cells[z][x].units;
    while (cell[i] != NULL)
    {
        if (cell[i]->genusBase != NULL)
        {
            delta.x = mdlGetMatrix(cell[i]->mdl)->pos.x -
                      mdlGetMatrix(unit->mdl)->pos.x;
            delta.y = mdlGetMatrix(cell[i]->mdl)->pos.y -
                      mdlGetMatrix(unit->mdl)->pos.y;
            delta.z = mdlGetMatrix(cell[i]->mdl)->pos.z -
                      mdlGetMatrix(unit->mdl)->pos.z;
            distance = RwV3dLength(&delta);
            if (distance < maxDist && distance < nearest)
            {
                line.start = mdlGetMatrix(unit->mdl)->pos;
                line.end = mdlGetMatrix(cell[i]->mdl)->pos;
                line.start.y += 100.0f;
                line.end.y += 100.0f;
                if (K_FldFrame_Raycast(line, &hitPoint) == false)
                {
                    result = cell[i];
                    nearest = distance;
                }
            }
        }
        i++;
    }
    return result;
}

/* Of the enemy units in the viewer's event-grid cell returns the nearest one within maxDist and fov whose line to the
 * viewer (raised 100) K_FldFrame_Raycast reports clear; used for the hero's attack swing. */
// FUN_001c6a20
void* K_FldEvent_FindNearestVisibleEnemyInFov(const FldUnit* unit, f32 maxDist, f32 fov)
{
    FldUnit* result;
    FldUnit* candidate;
    RwMatrix* viewerMat;
    RwV3d delta;
    RwLine line;
    RwV3d hitPoint;
    const RwV3d* viewerPos;
    f32 nearest;
    f32 distance;
    s32 rawX;
    s32 x;
    s32 rawZ;
    s32 z;
    s32 i;
    FldUnit** cell;

    result = NULL;
    nearest = gFltMax;
    viewerPos = &mdlGetMatrix(unit->mdl)->pos;
    x = 0;
    if (K_Scene_IsRandomDungeonFloor() != false)
    {
        rawX = (s32)((s32)(viewerPos->x + 400.0f) / 800.0f);
        x = rawX >> 2;
        if (rawX < 0)
        {
            x = (rawX + 3) >> 2;
        }
    }

    viewerPos = &mdlGetMatrix(unit->mdl)->pos;
    z = 0;
    if (K_Scene_IsRandomDungeonFloor() != false)
    {
        rawZ = (s32)((s32)(viewerPos->z + 400.0f) / 800.0f);
        z = rawZ >> 2;
        if (rawZ < 0)
        {
            z = (rawZ + 3) >> 2;
        }
    }

    i = 0;
    cell = gFldEventUnitGrid.cells[z][x].units;
    while ((candidate = cell[i]) != NULL)
    {
        if (candidate->genusBase != NULL)
        {
            viewerMat = mdlGetMatrix(unit->mdl);
            if (K_FldEvent_IsPosWithinFov(viewerMat, &mdlGetMatrix(candidate->mdl)->pos, fov) != false)
            {
                delta.x = mdlGetMatrix(cell[i]->mdl)->pos.x - mdlGetMatrix(unit->mdl)->pos.x;
                delta.y = mdlGetMatrix(cell[i]->mdl)->pos.y - mdlGetMatrix(unit->mdl)->pos.y;
                delta.z = mdlGetMatrix(cell[i]->mdl)->pos.z - mdlGetMatrix(unit->mdl)->pos.z;

                line.start = mdlGetMatrix(unit->mdl)->pos;
                line.end = mdlGetMatrix(cell[i]->mdl)->pos;
                line.start.y += 100.0f;
                line.end.y += 100.0f;
                if (K_FldFrame_Raycast(line, &hitPoint) == false)
                {
                    distance = RwV3dLength(&delta);
                    if (distance < maxDist && distance < nearest)
                    {
                        result = cell[i];
                        nearest = distance;
                    }
                }
            }
        }
        i++;
    }
    return result;
}

// FUN_001c6d70
FldUnit* K_FldEvent_FindNearestPcUnit(const FldUnit* unit, f32 maxDist)
{
    FldUnit* result;
    s32 index;

    result = NULL;
    index = K_FldEvent_FindNearestPcIndex(unit, maxDist);
    if (index > -1)
    {
        result = &gFldUnitsPc[index];
    }
    return result;
}

/* Index into gFldUnitsPc of the nearest party unit within maxDist that is not the caller and not defeated, -1 when
 * none. */
// FUN_001c6dd0
s32 K_FldEvent_FindNearestPcIndex(const FldUnit* unit, f32 maxDist)
{
    RwV3d delta;
    f32 nearest;
    s32 i;
    s32 nearestIndex;

    nearest = gFltMax;
    nearestIndex = -1;
    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        FldUnit* candidate;
        DatUnitGenusBase** genusBase;
        Model** candidateModel;

        candidate = &gFldUnitsPc[i];
        if (unit == candidate)
        {
            continue;
        }
        genusBase = &candidate->genusBase;
        if (*genusBase == NULL)
        {
            continue;
        }
        candidateModel = &candidate->mdl;
        delta.x = mdlGetMatrix(candidate->mdl)->pos.x -
                  mdlGetMatrix(unit->mdl)->pos.x;
        {
            f32 candidateY;

            candidateY = mdlGetMatrix(*candidateModel)->pos.y;
            delta.y = candidateY - mdlGetMatrix(unit->mdl)->pos.y;
        }
        {
            f32 candidateZ;

            candidateZ = mdlGetMatrix(*candidateModel)->pos.z;
            delta.z = candidateZ - mdlGetMatrix(unit->mdl)->pos.z;
        }
        if (datUnitIsGenusDefeated(*genusBase) == true)
        {
            continue;
        }
        {
            f32 distance;

            distance = RwV3dLength(&delta);
            if (distance < maxDist && distance < nearest)
            {
                nearestIndex = i;
                nearest = distance;
            }
        }
    }
    return nearestIndex;
}

/* measured: K_FldEvent_FindNearestPcInFov edits 24 -> 0 only with opt_propagation off and opt_common_subs off together
 * (one alone leaves 15 and 18); the sibling K_FldEvent_FindNearestPcIndex is written the same way. */
#pragma push
#pragma opt_propagation off
/* Removing this loses K_FldEvent_FindNearestPcInFov (MATCH nd0 -> MISMATCH nd160) - measured. */
#pragma opt_common_subs off
/* The nearest living party unit (not the caller) within maxDist and inside fov of the viewer, NULL when none. */
// FUN_001c6f50
FldUnit* K_FldEvent_FindNearestPcInFov(const FldUnit* unit, f32 fov, f32 maxDist)
{
    RwV3d delta;
    f32 nearest;
    s32 i;
    FldUnit* result;

    nearest = gFltMax;
    result = NULL;
    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        FldUnit* candidate;
        DatUnitGenusBase* genusBase;
        Model** candidateModel;

        candidate = &gFldUnitsPc[i];
        if (unit == candidate)
        {
            continue;
        }
        genusBase = candidate->genusBase;
        if (genusBase == NULL)
        {
            continue;
        }
        if (datUnitIsGenusDefeated(genusBase) == true)
        {
            continue;
        }
        candidateModel = &candidate->mdl;
        if (K_FldEvent_IsPosWithinFov(mdlGetMatrix(unit->mdl), &mdlGetMatrix(*candidateModel)->pos, fov) != true)
        {
            continue;
        }
        {
            FldUnit* current;
            Model** currentModel;
            f32 candidateX;
            f32 candidateY;
            f32 candidateZ;
            f32 distance;

            current = &gFldUnitsPc[i];
            currentModel = &current->mdl;
            candidateX = mdlGetMatrix(current->mdl)->pos.x;
            delta.x = candidateX - mdlGetMatrix(unit->mdl)->pos.x;
            candidateY = mdlGetMatrix(*currentModel)->pos.y;
            delta.y = candidateY - mdlGetMatrix(unit->mdl)->pos.y;
            candidateZ = mdlGetMatrix(*currentModel)->pos.z;
            delta.z = candidateZ - mdlGetMatrix(unit->mdl)->pos.z;
            distance = RwV3dLength(&delta);
            if (distance < maxDist && distance < nearest)
            {
                result = candidate;
                nearest = distance;
            }
        }
    }
    return result;
}
#pragma pop

// FUN_001c7130
u32 K_FldEvent_IsUnitWithinDistOfHero(const FldUnit* fldUnit, f32 maxDist)
{
    return K_FldEvent_AreUnitsWithinDist(fldUnit, &gFldUnitsPc[FLDUNIT_PC_HERO], maxDist);
}
// FUN_001c7160
u32 K_FldEvent_AreUnitsWithinDist(const FldUnit* fldUnitA, const FldUnit* fldUnitB, f32 maxDist)
{
    u32 withinDist;

    withinDist = false;
    if (fldUnitA->genusBase != NULL && fldUnitB->genusBase != NULL)
    {
        withinDist = K_FldEvent_ArePosWithinDist(&mdlGetMatrix(fldUnitA->mdl)->pos,
                                                 &mdlGetMatrix(fldUnitB->mdl)->pos,
                                                 maxDist);
    }

    return withinDist;
}

// FUN_001c71f0
u32 K_FldEvent_ArePosWithinDist(const RwV3d* posA, const RwV3d* posB, f32 maxDist)
{
    RwV3d diff;
    u32 withinDist;

    withinDist = false;

    diff.x = posA->x - posB->x;
    diff.y = posA->y - posB->y;
    diff.z = posA->z - posB->z;

    if (RwV3dLength(&diff) < maxDist)
    {
        withinDist = true;
    }

    return withinDist;
}

/* measured: K_FldEvent_FindObjectWithinDist edits 145 -> 0 with opt_loop_invariants on; the cell terms (z * 784, x * 196) are
 * hoisted out of the search loop and the final return reuses them.
 * measured: auto_inline on with inline_max_auto_size(30) lets K_FldEvent_UpdateFldEventTask expand this search (retail
 * does: the hero, 200 units, the found entry and the loop-exit NULL merged in one register) and keeps this out-of-line
 * copy for y_misc.c; K_FldEvent_UpdateFldEventTask edits 938 -> 472, inline_max_auto_size(20) keeps the jal. */
#pragma push
#pragma opt_loop_invariants on
#pragma auto_inline on
#pragma inline_max_auto_size(30)
/* The first active treasure object listed in the viewer's event-grid cell whose spawn position is closer than maxDist
 * (not the nearest one), NULL when none. */
// FUN_001c7270
FldObject* K_FldEvent_FindObjectWithinDist(const FldUnit* unit, f32 maxDist)
{
    const RwV3d* viewerPos;
    RwV3d delta;
    s32 rawX;
    s32 x;
    s32 rawZ;
    s32 z;
    s32 i;

    viewerPos = &mdlGetMatrix(unit->mdl)->pos;
    x = 0;
    if (K_Scene_IsRandomDungeonFloor() != false)
    {
        rawX = (s32)((s32)(viewerPos->x + 400.0f) / 800.0f);
        x = rawX >> 2;
        if (rawX < 0)
        {
            x = (rawX + 3) >> 2;
        }
    }

    viewerPos = &mdlGetMatrix(unit->mdl)->pos;
    z = 0;
    if (K_Scene_IsRandomDungeonFloor() != false)
    {
        rawZ = (s32)((s32)(viewerPos->z + 400.0f) / 800.0f);
        z = rawZ >> 2;
        if (rawZ < 0)
        {
            z = (rawZ + 3) >> 2;
        }
    }

    i = 0;
    while (gFldEventUnitGrid.cells[z][x].entries[i] != NULL)
    {
        if (gFldEventUnitGrid.cells[z][x].entries[i]->active != 0)
        {
            delta.x = gFldEventUnitGrid.cells[z][x].entries[i]->spawn.vec100.x - mdlGetMatrix(unit->mdl)->pos.x;
            delta.y = gFldEventUnitGrid.cells[z][x].entries[i]->spawn.vec100.y - mdlGetMatrix(unit->mdl)->pos.y;
            delta.z = gFldEventUnitGrid.cells[z][x].entries[i]->spawn.vec100.z - mdlGetMatrix(unit->mdl)->pos.z;
            if (RwV3dLength(&delta) < maxDist)
            {
                return gFldEventUnitGrid.cells[z][x].entries[i];
            }
        }
        i++;
    }
    return NULL;
}
#pragma pop

/* For every npc resource: when it lies within 120 degrees in front of the hero and closer than 200 units its model
 * looks at the hero (head look-at) and the first such npc is returned as the one the player can talk to; otherwise
 * the look-at is disabled. In the dorm the npcs with animation >= 4 switch between the idle pair (even <-> odd)
 * accordingly. */
// FUN_001c74c0
ResrcModelNpc* K_FldEvent_FindInteractableNpc()
{
    ResrcModelNpc* npc;
    ResrcModelNpc* interactableNpc;
    RwV3d lookAtPos;
    RwV3d distDiff;
    u32 isWithinFov;
    s32 currAnimId;

    npc = (ResrcModelNpc*)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    interactableNpc = NULL;
    while (npc != NULL)
    {
        isWithinFov = K_FldEvent_IsPosWithinFov(mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl),
                                                &mdlGetMatrix(npc->mdl)->pos,
                                                120.0f);
        if (isWithinFov == true)
        {
            distDiff.x = mdlGetMatrix(npc->mdl)->pos.x - mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.x;
            distDiff.y = mdlGetMatrix(npc->mdl)->pos.y - mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.y;
            distDiff.z = mdlGetMatrix(npc->mdl)->pos.z - mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.z;

            if (RwV3dLength(&distDiff) < 200.0f)
            {
                lookAtPos = mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos;
                lookAtPos.y += 140.0f;

                mdlLookAtSetTargetPosXYZ(npc->mdl, &lookAtPos);
                mdlLookAtSetFlags(npc->mdl, mdlLookAtGetFlags(npc->mdl) | MDLLOOKAT_FLAG_UNK1000);

                if (interactableNpc == NULL)
                {
                    interactableNpc = npc;
                }

                if (gMtScene->fldMajorId == FLD_MAJOR_DORM)
                {
                    currAnimId = mdlAnimGetId(npc->mdl, 0);
                    if (currAnimId >= 4)
                    {
                        if (currAnimId % 2 == 0)
                        {
                            mdlAnimSet(npc->mdl, 0, currAnimId + 1, 7, MDLANIM_FLAG_LOOP);
                        }
                    }
                }
            }
            else
            {
                mdlLookAtDisableTarget(npc->mdl);

                if (gMtScene->fldMajorId == FLD_MAJOR_DORM)
                {
                    currAnimId = mdlAnimGetId(npc->mdl, 0);
                    if (currAnimId >= 4)
                    {
                        if (currAnimId % 2 == 1)
                        {
                            mdlAnimSet(npc->mdl, 0, currAnimId - 1, 7, MDLANIM_FLAG_LOOP);
                        }
                    }
                }
            }
        }
        else
        {
            mdlLookAtDisableTarget(npc->mdl);

            if (gMtScene->fldMajorId == FLD_MAJOR_DORM)
            {
                currAnimId = mdlAnimGetId(npc->mdl, 0);
                if (currAnimId >= 4)
                {
                    if (currAnimId % 2 == 1)
                    {
                        mdlAnimSet(npc->mdl, 0, currAnimId - 1, 7, MDLANIM_FLAG_LOOP);
                    }
                }
            }
        }

        npc = (ResrcModelNpc*)npc->base.next;
    }

    return interactableNpc;
}

extern KwlnTask* K_Encount_FindTaskOfUnit(FldUnit* unit);
extern u32 K_Encount_GetPartyCount(KwlnTask* task);
extern FldUnit* K_Encount_GetPartyUnit(KwlnTask* task, s32 index);

#pragma push
#pragma opt_loop_invariants on /* measured: K_FldEvent_FillBtlStartInfo nd 21 -> 0 */
// FUN_001c7830
/* Fills the battle start info from the field: the hero, the party members within range, the unit the hero is
 * fighting and, beyond range, the remaining members with their distance. */
void K_FldEvent_FillBtlStartInfo(BtlStartInfo* info, FldUnit* leader)
{
    s32 i;
    u32 j;
    s32 inRange;
    s32 outOfRange;
    KwlnTask* encounter;
    s32 inEncounter;
    FldUnit* candidate;

    encounter = K_Encount_FindTaskOfUnit(leader);
    memset(info, 0, sizeof(BtlStartInfo));
    info->partyUnits[0] = (DatUnitPc*)gFldUnitsPc[0].genusBase;
    info->enmUnits = (DatUnitEc*)leader->genusBase;
    inRange = 1;
    outOfRange = 0;
    for (i = 1; i < FLDUNIT_PC_MAX; i++)
    {
        candidate = &gFldUnitsPc[i];
        if (candidate->genusBase == NULL)
        {
            continue;
        }
        inEncounter = 0;
        if (encounter != NULL)
        {
            for (j = 0; j < K_Encount_GetPartyCount(encounter); j++)
            {
                if (K_Encount_GetPartyUnit(encounter, j) == candidate)
                {
                    inEncounter = 1;
                    break;
                }
            }
        }
        if (Y_Misc_IsFollowerInSoloBattle(i) != 1 || inEncounter != 0)
        {
            RwV3d delta;
            f32 distance;
            Model** currentModel;
            f32 candidateX;
            f32 candidateY;
            f32 candidateZ;

            currentModel = &gFldUnitsPc[i].mdl;
            candidateX = mdlGetMatrix(gFldUnitsPc[i].mdl)->pos.x;
            delta.x = candidateX - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.x;
            candidateY = mdlGetMatrix(*currentModel)->pos.y;
            delta.y = candidateY - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.y;
            candidateZ = mdlGetMatrix(*currentModel)->pos.z;
            delta.z = candidateZ - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.z;
            distance = RwV3dLength(&delta);
            if (gMtScene->fldMajorId == FLD_MAJOR_THEBEL_BOSS && gMtScene->fldMinorId == 1)
            {
                distance = 0.0f;
            }
            if (distance < 2000.0f)
            {
                ((DatUnitPc*)gFldUnitsPc[i].genusBase)->battleParticipationFlags |= DATUNITPC_PARTICIPATING;
                info->partyUnits[inRange] = (DatUnitPc*)gFldUnitsPc[i].genusBase;
                inRange++;
            }
            else
            {
                ((DatUnitPc*)gFldUnitsPc[i].genusBase)->battleParticipationFlags &= ~1;
                info->extraUnits[outOfRange].genus = gFldUnitsPc[i].genusBase;
                info->extraUnits[outOfRange].distance = distance;
                outOfRange++;
            }
        }
    }
}
#pragma pop

// FUN_001c7b10
u32 K_FldEvent_IsUnitHero(const FldUnit* fldUnit)
{
    return fldUnit == &gFldUnitsPc[FLDUNIT_PC_HERO];
}

/* True when the unit stands inside one of the FLDHIT quads of the loaded scene (K_FldFrame_IsPointInTriangle on both triangles, |dy| < 100;
 * no distance radius). The test only runs on random-dungeon floors: everywhere else it is false. The caller shows the interact prompt with it. */
// FUN_001c7b30
u32 K_FldEvent_IsUnitInsideFldHit(const FldUnit* unit)
{
    u32 isInside;
    ResrcFldHit* hit;
    RwV3d unitPos;
    const RwV3d* tri[3];
    RwV3d normal;
    static const RwV3d sFldHitNormal = {0.0f, 1.0f, 0.0f}; // 006836e0

    isInside = false;
    hit = (ResrcFldHit*)MT_Scene_GetResListHead(RESRC_TYPE_FLDHIT);

    if (!K_Scene_IsRandomDungeonFloor())
    {
        return false;
    }

    unitPos = mdlGetMatrix(unit->mdl)->pos;
    while (hit != NULL)
    {
        normal = sFldHitNormal;

        tri[0] = &hit->vertices[0];
        tri[1] = &hit->vertices[1];
        tri[2] = &hit->vertices[2];
        if (K_FldFrame_IsPointInTriangle(&unitPos, tri, &normal) == true)
        {
            if ((unitPos.y < tri[0]->y + 100.0f) && (unitPos.y > tri[0]->y - 100.0f))
            {
                isInside = true;
                break;
            }
        }

        tri[0] = &hit->vertices[1];
        tri[1] = &hit->vertices[2];
        tri[2] = &hit->vertices[3];
        if (K_FldFrame_IsPointInTriangle(&unitPos, tri, &normal) == true)
        {
            if ((unitPos.y < tri[0]->y + 100.0f) && (unitPos.y > tri[0]->y - 100.0f))
            {
                isInside = true;
                break;
            }
        }

        hit = (ResrcFldHit*)hit->base.next;
    }  

    return isInside;
}

/* True when the party member with `charId` stood within 1600 units of the hero in the matrices saved before the
 * battle, and unconditionally in Adamah minors 0x33..0x35 and the Tartarus first floor. */
// FUN_001c7ce0. Temp name maybe
u32 K_FldEvent_IsCharNearHeroBeforeBtl(u32 charId)
{
    u32 ret;
    s32 i;
    FldUnit* currUnit;
    RwV3d distDiff;
    u32 isNear;
    u32 fldMajor;

    ret = false;
    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        currUnit = &gFldUnitsPc[i];

        if (currUnit->genusBase != NULL &&
           (charId == currUnit->charId))
        {
            isNear = false;

            distDiff.x = gFldUnitsPc[FLDUNIT_PC_HERO].matBeforeBtl.pos.x - currUnit->matBeforeBtl.pos.x;
            distDiff.y = gFldUnitsPc[FLDUNIT_PC_HERO].matBeforeBtl.pos.y - currUnit->matBeforeBtl.pos.y;
            distDiff.z = gFldUnitsPc[FLDUNIT_PC_HERO].matBeforeBtl.pos.z - currUnit->matBeforeBtl.pos.z;

            if (RwV3dLength(&distDiff) < 1600.0f)
            {
                isNear = true;
            }

            if (isNear == true)
            {
                ret = true;
                break;
            }
        }
    }

    fldMajor = gMtScene->fldMajorId;
    if (fldMajor == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51  ||
       (fldMajor == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_52) ||
       (fldMajor == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_53) ||
       (fldMajor == FLD_MAJOR_DUNGEON && gMtScene->fldMinorId == FLD_MINOR_DUNGEON_FIRST_FLOOR))
    {
        ret = true;
    }

    return ret;
}

// FUN_001c7e70
u32 K_FldEvent_RequestTableData(u16 resourceId, u16 minorId)
{
    char path[128];
    void* loaded;

    if ((s32)resourceId == -1)
    {
        return false;
    }
    if (K_Fldrc_GetFldPacCdvd() == false)
    {
        sprintf(path, "field/table/h%03d_%03d.bin", resourceId, minorId);
        if (H_Cdvd_FileExists(path) == 0)
        {
            return false;
        }
        loaded = H_Cdvd_Request(path, 0);
        return (u32)loaded;
    }
    return true;
}

/* Installs the field's hit table (record size 0x2c): from the loaded request, or from the pack cache
 * ('field/pack/hNNN_NNN.bin') when a field pack is in use, copies it into a new Field.tableData buffer and sets
 * tableCount; returns 1 when there is nothing to wait for, 0 while the request loads. */
// FUN_001C7F20
u32 K_FldEvent_InstallTableData(void* resource)
{
    char path[76];
    void* source;
    u32 size;
    s32 fileSize;
    Field* field;
    HCdvd* cdvd = (HCdvd*)resource;

    if (cdvd == NULL)
    {
        return true;
    }
    if (K_Fldrc_GetFldPacCdvd() == NULL)
    {
        if (H_Cdvd_IsFileLoaded(cdvd) != false)
        {
            K_FldEvent_ReleaseTableData();
            K_Field_Get()->tableCount = cdvd->fileSize / 0x2c;
            fileSize = cdvd->fileSize;
            K_Field_Get()->tableData = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            field = K_Field_Get();
            fileSize = cdvd->fileSize;
            memcpy(field->tableData, cdvd->fileMemory, fileSize);
            H_Cdvd_Destroy(cdvd);
            return true;
        }
    }
    else
    {
        sprintf(path, "field/pack/h%03d_%03d.bin", gMtScene->fldMajorId, gMtScene->fldMinorId);
        source = H_Cdvd_CacheFindFile(path, &size);
        if (source != NULL)
        {
            K_FldEvent_ReleaseTableData();
            K_Field_Get()->tableCount = size / 0x2c;
            fileSize = size;
            K_Field_Get()->tableData = RwCalloc(1, fileSize, rwMEMHINTDUR_GLOBAL);
            field = K_Field_Get();
            fileSize = size;
            memcpy(field->tableData, source, fileSize);
        }
        return true;
    }
    return false;
}

// FUN_001c80c0
void K_FldEvent_ReleaseTableData(void)
{
    if (K_Field_Get()->tableData != NULL)
    {
        K_Field_Get()->tableCount = 0;
        RwFree(K_Field_Get()->tableData);
        K_Field_Get()->tableData = NULL;
    }
}

/* Index of the 800-unit field cell around a world coordinate (the 400 offset centres it). */
static inline s32 K_Event_WorldToCell(f32 value)
{
    return (400.0f + value) / 800.0f;
}

/* measured: K_FldEvent_PlaceExtraPartyInHeroCell nd 753 -> 0 needs opt_loop_invariants on (retail hoists the unit table base and the spot address out of the scans). */
#pragma push
#pragma opt_loop_invariants on
/* On random floors, update matBeforeBtl.pos for matching extra PCs with battleParticipationFlags bit 0 set. Try
 * the hero's cell center then four diagonals (+/-250 on X and Z). A spot must be at least 70 units from other
 * units, active objects and the state-1 teleporter; there is no safe fallback if all five fail. */
// FUN_001c8120
void K_FldEvent_PlaceExtraPartyInHeroCell(BtlStartInfo* startInfo)
{
    RwV3d partyDelta;
    RwV3d enemyDelta;
    RwV3d objectDelta;
    RwV3d teleportDelta;
    RwV3d spots[5];
    s32 i;
    s32 k;
    s32 spot;
    s32 j;
    FldUnit* unit;
    FldUnit* other;
    FldObject* object;
    s32 cellX;
    s32 cellZ;

    if (K_Scene_IsRandomDungeonFloor() != 0)
    {
        cellX = K_Event_WorldToCell(gFldUnitsPc[0].matBeforeBtl.pos.x);
        cellZ = K_Event_WorldToCell(gFldUnitsPc[0].matBeforeBtl.pos.z);
        spots[0].x = 800.0f * (f32)cellX;
        spots[0].y = gFldUnitsPc[0].matBeforeBtl.pos.y;
        spots[0].z = 800.0f * (f32)cellZ;
        spots[1].x = 250.0f + spots[0].x;
        spots[1].y = gFldUnitsPc[0].matBeforeBtl.pos.y;
        spots[1].z = 250.0f + spots[0].z;
        spots[2].x = spots[0].x - 250.0f;
        spots[2].y = gFldUnitsPc[0].matBeforeBtl.pos.y;
        spots[2].z = spots[0].z - 250.0f;
        spots[3].x = spots[1].x;
        spots[3].y = gFldUnitsPc[0].matBeforeBtl.pos.y;
        spots[3].z = spots[2].z;
        spots[4].x = spots[2].x;
        spots[4].y = gFldUnitsPc[0].matBeforeBtl.pos.y;
        spots[4].z = spots[1].z;
        for (i = 0; i < 3; i++)
        {
            if (startInfo->extraUnits[i].genus != NULL && (((DatUnitPc*)startInfo->extraUnits[i].genus)->battleParticipationFlags & DATUNITPC_PARTICIPATING))
            {
                for (k = 1; k < FLDUNIT_PC_MAX; k++)
                {
                    unit = &gFldUnitsPc[k];
                    if (unit->genusBase != NULL && startInfo->extraUnits[i].genus->unit->id == unit->charId)
                    {
                        for (spot = 0; spot < 5; spot++)
                        {
                            for (j = 0; j < FLDUNIT_PC_MAX; j++)
                            {
                                other = &gFldUnitsPc[j];
                                if (other->genusBase != NULL && k != j)
                                {
                                    s32 hit = 0;
                                    partyDelta.x = spots[spot].x - other->matBeforeBtl.pos.x;
                                    partyDelta.y = spots[spot].y - other->matBeforeBtl.pos.y;
                                    partyDelta.z = spots[spot].z - other->matBeforeBtl.pos.z;
                                    if (RwV3dLength(&partyDelta) < 70.0f)
                                    {
                                        hit = 1;
                                    }
                                    if (hit == 1)
                                    {
                                        break;
                                    }
                                }
                            }
                            if (j >= FLDUNIT_PC_MAX)
                            {
                                for (j = 0; j < FLDUNIT_EC_MAX; j++)
                                {
                                    other = &gFldUnitsEc[j];
                                    if (other->genusBase != NULL)
                                    {
                                        s32 hit = 0;
                                        enemyDelta.x = spots[spot].x - other->matBeforeBtl.pos.x;
                                        enemyDelta.y = spots[spot].y - other->matBeforeBtl.pos.y;
                                        enemyDelta.z = spots[spot].z - other->matBeforeBtl.pos.z;
                                        if (RwV3dLength(&enemyDelta) < 70.0f)
                                        {
                                            hit = 1;
                                        }
                                        if (hit == 1)
                                        {
                                            break;
                                        }
                                    }
                                }
                                if (j >= FLDUNIT_EC_MAX)
                                {
                                    for (j = 0; j < 32; j++)
                                    {
                                        object = &gFldObjects[j];
                                        if (object->active != 0)
                                        {
                                            s32 hit = 0;
                                            objectDelta.x = spots[spot].x - object->spawn.vec100.x;
                                            objectDelta.y = spots[spot].y - object->spawn.vec100.y;
                                            objectDelta.z = spots[spot].z - object->spawn.vec100.z;
                                            if (RwV3dLength(&objectDelta) < 70.0f)
                                            {
                                                hit = 1;
                                            }
                                            if (hit == 1)
                                            {
                                                break;
                                            }
                                        }
                                    }
                                    if (j >= 32)
                                    {
                                        if (gFldDungeonTeleport.state == 1)
                                        {
                                            s32 teleportHit = 0;
                                            teleportDelta.x = spots[spot].x - gFldDungeonTeleport.spawn.vec100.x;
                                            teleportDelta.y = spots[spot].y - gFldDungeonTeleport.spawn.vec100.y;
                                            teleportDelta.z = spots[spot].z - gFldDungeonTeleport.spawn.vec100.z;
                                            if (RwV3dLength(&teleportDelta) < 70.0f)
                                            {
                                                teleportHit = 1;
                                            }
                                            if (teleportHit == 1)
                                            {
                                                continue;
                                            }
                                        }
                                        break;
                                    }
                                }
                            }
                        }
                        K_ASSERT(spot < 5, 0x502);
                        unit->matBeforeBtl.pos = spots[spot];
                        break;
                    }
                }
            }
        }
    }
}
#pragma pop

extern u32 gFldEventInputLocked;
// Provisional name: the debug purpose is inferred from the unreachable branch (nothing sets it); extern in k_event.c only, so a static (sFld...) is possible
extern s32 gFldDebugInstantKill;
extern void* gFldObjScrMemory;
extern s32 gFldObjScrSize;
static s32 sFldEventGameOverTimer; // 007ce27c. Frames since the battle was lost: cleared when FLG_HERO_DIED is set, counted to 90 (Y_TimeLimit_Stop every tick) before the died-in-Tartarus script
static const RwV3d sFldEventSwingAxis = { 0.0f, 1.0f, 0.0f }; // 00683740
extern void mtMiscEndKoma(s32 arg);
extern void fclMiscCancelActiveMessage(void);
extern void func_003c8f20(void);
extern void K_Field_RequestTransition(KwlnTask* rootTask, u16 majorId, u16 minorId, u16 entryId);
extern HCdvd* K_VPad_RequestFieldScript(u16 majorId);
extern s32 K_VPad_InstallFieldScript(HCdvd* request, u16 majorId);
extern u32 K_FldDungeon_CreateBattleEffectTasks(void);
extern u32 K_FldDungeon_AreBattleEffectTasksLoaded(void);
extern void K_FldDungeon_StopEffectEpl(void);
extern void K_FldDungeon_StartEffectEpl(void);
extern void K_FldDungeon_DestroyBattleEffectTasks(void);
extern KwlnTask* K_FldDungeon_CreateTransWallCtlTask(KwlnTask* parentTask, KwlnTask* collisCtlTask);
extern void K_FldDungeon_SetTransWallCollisionTask(KwlnTask* task, KwlnTask* collisCtlTask);
extern KwlnTask* K_FldCamera_CreateFieldCameraControlerTask(KwlnTask* rootTask);
extern void K_Encount_DestroyTasks(void);
extern void K_FldUnit_ApplyPcWeaponAnims(void);
extern s32 K_FldUnit_SetupPcUnits(void);
extern u32 K_FldUnit_SetupAllEcUnits(void);
extern void K_FldFrame_SetEplSlotMatrix(KwlnTask* task, void* handle, const RwMatrix* matrix);
extern u32 K_Fldrc_IsFpcLoaded(void);
extern s32 K_Data_SelectNpcTalkMessage(void* record, void* conditions, s32 byteSize);
extern void func_003c72d0(void* script);
extern void func_003c7700(void);
extern s32 func_003c7850(void);
extern void nmMesWindowUpdateCurrentAndRelease(void);
/* kept old-style: Y_Misc_IsSmapDrawReady returns u8 (y_misc.h), but retail does not narrow the result here; the u8 prototype adds an andi at both calls
   and moves K_FldEvent_UpdateFldEventTask nd 7752 -> 7897 */
extern void func_004c43b0(void);
extern void Y_TimeLimit_Stop(void);
extern s32 btlFadeAllowsBattleTransition(void);
extern void K_VPad_SetControlMode(KwlnTask* task, s32 controlMode);
extern u32 K_FldCamera_GetType(KwlnTask* cameraTask);
extern void K_FldCamera_SetPlayerResrcByTypeid(KwlnTask* cameraTask, u16 resTypeId);
extern void K_Encount_SetPaused(u32 paused);
extern void K_FldCamera_SetType(KwlnTask* cameraTask, u32 type);
extern void K_FldEvent_PlaceExtraPartyInHeroCell(BtlStartInfo* startInfo);
extern void K_Support_ProjectFieldIcon(KwlnTask* task, const RwV3d* worldPos);
/* Whether the hero stands within 200 units of the field model of scene resource 0x2bff. Retail allocates its delta vector
 * like an inline function's local (after the caller's block locals, before the expanded K_FldEvent_FindObjectWithinDist's), and keeps one result
 * variable per arm. */
static inline u32 K_FldEvent_IsPcNearSceneModel(void)
{
    u32 near;

    near = 0;
    if (K_Scene_IsRandomDungeonFloor() == 0) {
        near = 0; /* arm kept: retail branches to its own `b` stub at 001C8F5C (one beqz without a body) */
    } else if (gFldUnitsPc[0].genusBase != NULL) {
        ResrcModelFld* res = (ResrcModelFld*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(1023, RESRC_TYPE_MODELFLD));
        RwV3d delta;

        if (res == NULL) {
            near = 0; /* arm kept: retail's own `b` stub at 001C8F8C */
        } else {
            delta.x = mdlGetMatrix(res->mdl)->pos.x - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.x;
            delta.y = mdlGetMatrix(res->mdl)->pos.y - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.y;
            delta.z = mdlGetMatrix(res->mdl)->pos.z - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.z;
            if (RwV3dLength(&delta) < 200.0f) {
                near = 1;
            }
        }
    }
    return near;
}

/* The swing's hit line: from the hero matrix position along the facing, scaled by the weapon reach. Retail allocates the
 * swing position after the expanded K_FldEvent_FindObjectWithinDist's locals, i.e. as this inline function's local. */
static inline void K_FldEvent_SwingHitLine(FldEvent* work, const RwMatrix* swingMatrix, RwV3d* hitPos, RwV3d* forward, RwLine* line)
{
    RwV3d swingPos = swingMatrix->pos;
    f32 range;

    *hitPos = swingPos;
    *forward = swingMatrix->at;
    RwV3dNormalize(forward, forward);
    range = work->weaponTiming->hitRange - 50.0f;
    forward->x *= range;
    forward->y *= range;
    forward->z *= range;
    hitPos->x += forward->x;
    hitPos->y += forward->y;
    hitPos->z += forward->z;
    line->start = swingPos;
    line->end = *hitPos;
    line->start.y += 300.0f;
    line->end.y += 300.0f;
}

/* Field event task: the state machine behind walking around a field (idle checks, field hits, object/npc scripts, the
 * attack swing, the battle start and the return to the field, the camp menu and the time limit). 'work->eventType' is the
 * state; every state ends by falling out of the switch to the prompt marker update. Retail expands K_FldEvent_FindObjectWithinDist (the
 * nearest collision object around the hero) in place, see the pragmas on that function. */
/* measured: K_FldEvent_UpdateFldEventTask edits 899 -> 472 with opt_loop_invariants on (retail hoists the grid-cell terms
 * of the expanded object search and the table offsets out of the loops); opt_lifetimes on 86 -> 56 together with one counter for
 * both required-flag loops (retail colours the second loop's live range after the hoisted table offset). */
/* The direct jumps of case 1 (a reviewed exception to the one-label rule, config/goto_allowlist.txt). b210 chains a
 * branch to an unconditional branch and never threads a jump through a test: a constant assigned in an arm and tested
 * at the join stays a store plus a test, an inline's `return 1` is materialised and tested at the call, and a break
 * followed by a re-test lands on a recomputed compare (tools/jump_thread_lab.py, matching-levers D.12; retail's own
 * K_FldEvent_IsPcNearSceneModel arms branch to the `near == 1` test, 0x001C8F64 -> 0x001C9048). So a branch that
 * retail takes from inside one region straight into another is a jump of the source, and this function has two such
 * targets:
 *  - the attack test at 0x001C8DB4, `andi; beqz L; lw target; bnez 0x001CA5A8; addiu s7,1; L:`: one pad test, the
 *    store after the target test, and no test where the event checks begin. A press with a target in reach goes
 *    straight into the swing (label `swing`);
 *  - the required-flag loop at 0x001C9DC4: its body leaves through `beqz` 0x001C9DD8 -> 0x001CA404, and after the back
 *    edge (0x001C9DE8) retail tests the loop condition a second time with a `bnez` that is never taken (0x001C9DF0 ->
 *    0x001CA404); the area test leaves the same way (0x001CA0A4). 0x001CA404 is the nearby-unit check (label
 *    `noFldHit`, the shared exit of the three guards).
 * No structured form produces either: no backward branch encloses the sites (the six back edges of case 1 are its inner
 * loops), the state switch's table has no entry at the swing, and an inline with early returns cannot own either region,
 * because the handled exits inside both are literal branches to the end of the switch (0x001CD48C; an inline would need
 * a result test retail does not have) and fldHit/flagIds/areaCenter are the caller's first frame slots
 * (0x35C/0x350/0x340). The measured alternatives are on each jump's line. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_001c8620
void* K_FldEvent_UpdateFldEventTask(KwlnTask* fldEventTask)
{
    s32 modelReady;
    void* hitHandle;
    void* effectHandle;
    s32 blend;
    s32 flagIds[3];
    FldObject* object;
    s32 i;
    RwV3d areaCenter;
    u32 hitIndex;
    FldUnit* unit;
    FldUnit* partyUnit;
    u32 frame;
    RwV3d hitEffectPos;
    HCdvd* cdvd;
    RwV3d battleEffectPos;
    ResrcFldHit* fldHit;
    RwV3d swingAxis;
    s32 majorId;
    s32 talkKind;
    RwV3d swingAt;
    u32 flagCount;
    RwV3d retreat;
    u16 hitId;
    s8 kind;
    u32 npcAnim;
    u32 k;
    u32 weaponType;
    RwV3d hitPos;
    Model* npcMdl;
    ResrcNpcTalkB* talkB;
    ResrcNpcTalkA* talkA;
    s32 attackPending;
    s32 talkAnim;
    s32 battleResult;
    RwV3d forward;
    s32 mapMajor;
    RwV3d hitGround;
    u32 flagIndex;
    s32* requiredFlags;
    RwV3d killEffectPos;
    RwMatrix* heroMatrix;
    BtlEncountTable* encount;
    DatUnitGenusBase* genus;
    s32 equipmentId;
    u16 minorId;
    s32 scriptIndex;
    RwMatrix effectMatrix;
    s32 anim;
    FldEvent* work;
    RwMatrix weaponMatrix;
    RwMatrix swingMatrix;
    RwLine hitLine;
    FldCameraRuntimeCmr cameraState;
    ResrcModelNpc* npc;
    char path[0x80];

    work = (FldEvent*)fldEventTask->workData;
    attackPending = 0;
    K_FldEvent_SetInputLocked(K_Field_Get()->eventTask, gFldEventInputLocked);
    if (work->eventType > 0 && work->battleTask == NULL && Y_TimeLimit_GetSeconds() == 0 && work->heroDeathHandled == 0) {
        H_Snd_StopChannelNow(HSND_CHANNEL_EVENT_ADX, 0);
        mtMiscPlayEventAdx(0, 0x87, HSND_CHANNEL_EVENT_ADX);
        H_Fade_FadeOut();
        H_Fade_SetDuration(0x5a);
        H_Fade_SetType(HFADE_WHITE);
        H_Snd_StopBgmFade(0x5a);
        mtMiscEndKoma(0);
        fclMiscCancelActiveMessage();
        func_003c8f20();
        if (work->objScrTask != NULL) {
            kwlnTaskDestroyWithHierarchy(work->objScrTask);
        }
        datSetFlag(FLG_HERO_DIED, 1);
        work->eventType = FLDEVENT_TYPE_HERO_DIED_FADE;
        work->heroDeathHandled = 1;
    }
    if (work->resumeTimer == 0) {
        Y_StParts_SetEnemiesDetectDisabled(0);
        work->resumeTimer = -1;
    } else if (work->resumeTimer > 0) {
        work->resumeTimer = work->resumeTimer - 1;
    }
    if (work->talkCooldown > 0) {
        work->talkCooldown = work->talkCooldown - 1;
    }
    switch (work->eventType) {
    case FLDEVENT_TYPE_INIT:
        work->heroRes = (ResrcModelChar*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
        work->eventType = work->eventType + 1;
        break;
    case FLDEVENT_TYPE_IDLE:
        if (work->inputLocked != 1 && work->interactionLocked != 1) {
            K_FldEvent_SetDrawCmdText(work->drawCmdTask, NULL);
            work->promptShown = 0;
            if (Y_StParts_GetEngagingEnemyRow() > -1) {
                work->target = &gFldUnitsEc[Y_StParts_GetEngagingEnemyRow()];
                if (datUnitIsGenusDefeated(work->target->genusBase) != 1) {
                    K_FldEvent_FillBtlStartInfo(&work->startInfo, work->target);
                    work->startInfo.openingFlags |= BTL_OPENING_ENEMY_INITIATED;
                    work->startInfo.openingFlags |= BTL_OPENING_ENEMY_ENGAGING_OR_PURSUING;
                    encount = work->target->encount;
                    if (encount->fldMajorId != 0 || encount->fldMinorId != 0) {
                        work->startInfo.fldMajorId = encount->fldMajorId;
                        work->startInfo.fldMinorId = encount->fldMinorId;
                    } else {
                        work->startInfo.fldMajorId = gMtScene->fldMajorId + FLD_MAJOR_BATTLE_FIELD_BASE;
                        work->startInfo.fldMinorId = 1;
                    }
                    K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                    K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                    Y_StParts_SetEnemiesPaused(1);
                    Y_Misc_SetFollowersPausedExcept(0, 1);
                    K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                    mdlAnimSet(work->target->mdl, 0, 3, 0, 0);
                    work->eventType = FLDEVENT_TYPE_ENEMY_STRIKE;
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SQUARE) && K_FldEvent_AreOrdersAllowed() == 1) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                work->objScrTask = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, gFldScrMemory, FLDSCR_ORDER_PARTY);
                scrSetUserData(work->objScrTask, 0);
                K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                K_Encount_SetPaused(1);
                K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                Y_StParts_SetEnemiesPaused(1);
                Y_Misc_SetFollowersPausedExcept(0, 1);
                if (K_Field_Get()->mapTask != NULL) {
                    Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                }
                if (K_Field_Get()->partyPanelTask != NULL) {
                    h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                }
                if (K_Field_Get()->areaPanelTask != NULL) {
                    h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                }
                work->eventType = FLDEVENT_TYPE_OBJ_INTERACT;
            } else if (datGetFlag(FLG_CAMP_MENU_DISABLED) == 0 && (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_TRIANGLE)) {
                if (K_Field_Get()->playerPadTask != NULL) {
                    kwlnTaskDestroyWithHierarchy(K_Field_Get()->playerPadTask);
                    K_Field_Get()->playerPadTask = NULL;
                }
                if (K_Field_Get()->mapTask != NULL) {
                    kwlnTaskDestroyWithHierarchy(K_Field_Get()->mapTask);
                    K_Field_Get()->mapTask = NULL;
                }
                if (K_Field_Get()->partyPanelTask != NULL) {
                    kwlnTaskDestroyWithHierarchy(K_Field_Get()->partyPanelTask);
                    K_Field_Get()->partyPanelTask = NULL;
                }
                if (K_Field_Get()->areaPanelTask != NULL) {
                    h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                }
                K_FldUnit_SetPcShadowsPaused(1);
                K_FldUnit_HidePcModels();
                K_FldUnit_HideEcModels();
                K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                Y_StParts_SetEnemiesPaused(1);
                Y_Misc_SetFollowersPausedExcept(0, 1);
                K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                Y_TimeLimit_SetFrozen(1);
                Y_TimeLimit_SetPaused(1);
                K_FldUnit_DestroyPcBadstatTasks();
                if (K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI] != NULL) {
                    K_FldFrame_StopAllEplSlots(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_DAMEJI]);
                }
                fclMiscCancelActiveMessage();
                func_003c8f20();
                if (K_Field_Get()->unitTasksPc[0] != NULL) {
                    s32 taskIndex;
                    s32 subIndex;

                    for (taskIndex = 0; taskIndex < 4; taskIndex++) {
                        kwlnTaskDestroyWithHierarchy(K_Field_Get()->unitTasksPc[taskIndex]);
                        K_Field_Get()->unitTasksPc[taskIndex] = NULL;
                    }
                    for (subIndex = 0; subIndex < 0x18; subIndex++) {
                        if (K_Field_Get()->unitTasksEc[subIndex] != NULL) {
                            kwlnTaskDestroyWithHierarchy(K_Field_Get()->unitTasksEc[subIndex]);
                            K_Field_Get()->unitTasksEc[subIndex] = NULL;
                        }
                    }
                }
                work->eventType = FLDEVENT_TYPE_CAMP_OPEN;
            } else {
                work->weaponType = datCalcGetHeldWeaponType(gFldUnitsPc[0].genusBase->unit) & 0xff;
                work->weaponTiming = &gFldWeaponTimings[work->weaponType];
                work->target = K_FldEvent_FindNearestVisibleEnemyInFov(&gFldUnitsPc[0], work->weaponTiming->hitRange, 180.0f);
                if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                    if (work->target != NULL) {
                        goto swing; /* direct jump: retail 0x001C8DCC -> 0x001CA5A8 (into the swing); b210 does not thread (tools/jump_thread_lab.py); structured forms measured: the || block with a second pad test 17 edits, a state value 648, a flag set per arm 22, an inline predicate 20 */
                    }
                    attackPending = 1;
                }
                if (K_FldEvent_IsUnitInsideFldHit(&gFldUnitsPc[0]) == 1) {
                    if (work->target == NULL) {
                        work->promptShown = 1;
                    }
                    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                        work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, K_FldDungeon_GetScrMemory(), K_FldDungeon_GetScrSize(), FLDDNG_PROC_UPSTAIR);
                        K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                        K_Encount_SetPaused(1);
                        K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                        K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                        Y_StParts_SetEnemiesPaused(1);
                        Y_Misc_SetFollowersPausedExcept(0, 1);
                        if (K_Field_Get()->mapTask != NULL) {
                            Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                        }
                        if (K_Field_Get()->partyPanelTask != NULL) {
                            h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                        }
                        if (K_Field_Get()->areaPanelTask != NULL) {
                            h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                        }
                        work->promptShown = 0;
                        work->eventType = FLDEVENT_TYPE_OBJ_INTERACT;
                    }
                    break;
                }
                if (K_FldEvent_IsPcNearSceneModel() == 1) {
                    if (work->target == NULL) {
                        work->promptShown = 1;
                    }
                    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                        work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, K_FldDungeon_GetScrMemory(), K_FldDungeon_GetScrSize(), FLDDNG_PROC_ESCAPE);
                        K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                        K_Encount_SetPaused(1);
                        K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                        K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                        Y_StParts_SetEnemiesPaused(1);
                        Y_Misc_SetFollowersPausedExcept(0, 1);
                        if (K_Field_Get()->mapTask != NULL) {
                            Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                        }
                        if (K_Field_Get()->partyPanelTask != NULL) {
                            h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                        }
                        if (K_Field_Get()->areaPanelTask != NULL) {
                            h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                        }
                        work->promptShown = 0;
                        work->eventType = FLDEVENT_TYPE_OBJ_INTERACT;
                    }
                    break;
                }
                object = K_FldEvent_FindObjectWithinDist(&gFldUnitsPc[0], 200.0f);
                gFldScriptObject = object;
                if (object != NULL) {
                    if (object->triggered == 0) {
                        if (work->target == NULL) {
                            work->promptShown = 1;
                        }
                        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                            object->triggered = 1;
                            work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, gFldScrMemory, gFldScrSize, FLDSCR_TBOX_GET);
                            K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                            K_Encount_SetPaused(1);
                            K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                            K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                            Y_StParts_SetEnemiesPaused(1);
                            Y_Misc_SetFollowersPausedExcept(0, 1);
                            if (K_Field_Get()->mapTask != NULL) {
                                Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                            }
                            if (K_Field_Get()->partyPanelTask != NULL) {
                                h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                            }
                            if (K_Field_Get()->areaPanelTask != NULL) {
                                h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                            }
                            work->promptShown = 0;
                            work->eventType = FLDEVENT_TYPE_OBJ_INTERACT;
                        }
                    }
                    break;
                }
                npc = K_FldEvent_FindInteractableNpc();
                work->interactableNpc = npc;
                if (npc != NULL && npc->talkKind != 0) {
                    work->promptShown = 1;
                    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) && work->talkCooldown == 0) {
                        work->promptShown = 0;
                        talkKind = work->interactableNpc->talkKind;
                        if (talkKind == 1) {
                            talkA = work->interactableNpc->talkA;
                            if (talkA->msgId != -1) {
                                func_003c72d0(K_Field_Get()->nmScript);
                                nmMesWindowRequestCurrentMessage(work->interactableNpc->talkA->msgId);
                                K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                                K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                                work->npcAnimId = mdlAnimGetId(work->interactableNpc->mdl, 0);
                                mapMajor = gMtScene->fldMajorId;
                                if ((mapMajor != FLD_MAJOR_DORM && mapMajor != FLD_MAJOR_ANSWER_DORM) || (mapMajor == FLD_MAJOR_DORM && work->npcAnimId < 4) ||
                                    (mapMajor == FLD_MAJOR_ANSWER_DORM && work->npcAnimId < 4)) {
                                    npcAnim = work->npcAnimId;
                                    if (mapMajor == FLD_MAJOR_DORM || mapMajor == FLD_MAJOR_ANSWER_DORM) {
                                        talkAnim = npcAnim + 1;
                                    } else if (npcAnim == 0) {
                                        talkAnim = 3;
                                    } else {
                                        talkAnim = npcAnim + 1;
                                    }
                                    mdlAnimSet(work->interactableNpc->mdl, 0, talkAnim, 7, 0);
                                } else {
                                    mdlLookAtSetFlags(work->interactableNpc->mdl, mdlLookAtGetFlags(work->interactableNpc->mdl) & ~0x800);
                                }
                                if (K_Field_Get()->mapTask != NULL) {
                                    Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                                }
                                if (K_Field_Get()->partyPanelTask != NULL) {
                                    h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                                }
                                if (K_Field_Get()->areaPanelTask != NULL) {
                                    h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                                }
                                work->eventType = FLDEVENT_TYPE_NPC_INTERACT;
                            } else {
                                scriptIndex = talkA->scriptIndex;
                                if (scriptIndex != -1) {
                                    work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, K_Field_Get()->nsScript, K_Field_Get()->nsScriptSize, scriptIndex);
                                    K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                                    K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                                    work->npcAnimId = mdlAnimGetId(work->interactableNpc->mdl, 0);
                                    mapMajor = gMtScene->fldMajorId;
                                    if ((mapMajor != FLD_MAJOR_DORM && mapMajor != FLD_MAJOR_ANSWER_DORM) || (mapMajor == FLD_MAJOR_DORM && work->npcAnimId < 4) ||
                                        (mapMajor == FLD_MAJOR_ANSWER_DORM && work->npcAnimId < 4)) {
                                        npcAnim = work->npcAnimId;
                                        if (mapMajor == FLD_MAJOR_DORM || mapMajor == FLD_MAJOR_ANSWER_DORM) {
                                            talkAnim = npcAnim + 1;
                                        } else if (npcAnim == 0) {
                                            talkAnim = 3;
                                        } else {
                                            talkAnim = npcAnim + 1;
                                        }
                                        mdlAnimSet(work->interactableNpc->mdl, 0, talkAnim, 7, 0);
                                    } else {
                                        mdlLookAtSetFlags(work->interactableNpc->mdl, mdlLookAtGetFlags(work->interactableNpc->mdl) & ~0x800);
                                    }
                                    if (K_Field_Get()->mapTask != NULL) {
                                        Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                                    }
                                    if (K_Field_Get()->partyPanelTask != NULL) {
                                        h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                                    }
                                    if (K_Field_Get()->areaPanelTask != NULL) {
                                        h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                                    }
                                    work->eventType = 0x16;
                                }
                            }
                        } else if (talkKind == 2) {
                            talkB = work->interactableNpc->talkB;
                            if (talkB->msgId != -1) {
                                func_003c72d0(work->interactableNpc->heap208);
                                npc = work->interactableNpc;
                                nmMesWindowRequestCurrentMessage(K_Data_SelectNpcTalkMessage(npc->talkB, npc->heap200, npc->heap200Size));
                                K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                                K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                                anim = mdlAnimGetId(work->interactableNpc->mdl, 0);
                                work->npcAnimId = anim;
                                mapMajor = gMtScene->fldMajorId;
                                if (mapMajor == FLD_MAJOR_DORM || mapMajor == FLD_MAJOR_ANSWER_DORM) {
                                    talkAnim = anim + 1;
                                } else if (anim == 0) {
                                    talkAnim = 3;
                                } else {
                                    talkAnim = anim + 1;
                                }
                                mdlAnimSet(work->interactableNpc->mdl, 0, talkAnim, 7, 0);
                                if (work->interactableNpc->unkTask != NULL) {
                                    K_Support_SetFieldIconVisible(work->interactableNpc->unkTask, 0);
                                }
                                if (K_Field_Get()->mapTask != NULL) {
                                    Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                                }
                                if (K_Field_Get()->partyPanelTask != NULL) {
                                    h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                                }
                                if (K_Field_Get()->areaPanelTask != NULL) {
                                    h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                                }
                                work->eventType = FLDEVENT_TYPE_NPC_INTERACT;
                            } else {
                                scriptIndex = talkB->scriptIndex;
                                if (scriptIndex != -1) {
                                    /* Retail Talk B reads the NPCComu bank loaded by K_Data_LoadNpcComuScript
                                     * (GP -0x4ab4, -0x4ab8), unlike Talk A. See docs/bindings.md for
                                     * procedure offsets. */
                                    work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, gFldObjScrMemory, gFldObjScrSize, scriptIndex);
                                    K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                                    K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                                    anim = mdlAnimGetId(work->interactableNpc->mdl, 0);
                                    work->npcAnimId = anim;
                                    mapMajor = gMtScene->fldMajorId;
                                    if (mapMajor == FLD_MAJOR_DORM || mapMajor == FLD_MAJOR_ANSWER_DORM) {
                                        talkAnim = anim + 1;
                                    } else if (anim == 0) {
                                        talkAnim = 3;
                                    } else {
                                        talkAnim = anim + 1;
                                    }
                                    mdlAnimSet(work->interactableNpc->mdl, 0, talkAnim, 7, 0);
                                    if (work->interactableNpc->unkTask != NULL) {
                                        K_Support_SetFieldIconVisible(work->interactableNpc->unkTask, 0);
                                    }
                                    if (K_Field_Get()->mapTask != NULL) {
                                        Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                                    }
                                    if (K_Field_Get()->partyPanelTask != NULL) {
                                        h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                                    }
                                    if (K_Field_Get()->areaPanelTask != NULL) {
                                        h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                                    }
                                    work->eventType = 0x16;
                                }
                            }
                        }
                        break;
                    }
                }
                hitId = K_FldEvent_FindFldHitAt(&mdlGetMatrix(work->heroRes->mdl)->pos, &fldHit);
                if (hitId != 0xffff) {
                    hitIndex = hitId & 0x3ff;
                    if (hitIndex >= (u32)K_Field_Get()->tableCount) {
                        K_Assert("k_event.c", 0x756);
                    }
                    requiredFlags = K_Field_Get()->tableData[hitIndex].requiredFlags;
                    for (flagIndex = 0, flagCount = 0; flagIndex < 3; flagIndex++, requiredFlags++) {
                        if (*requiredFlags != -1) {
                            flagIds[flagCount] = *requiredFlags;
                            flagCount++;
                        }
                    }
                    for (flagIndex = 0; flagIndex < flagCount; flagIndex++) {
                        if (datGetFlag(flagIds[flagIndex]) == 0) {
                            goto noFldHit; /* shared exit: the nearby-unit check; direct jump: retail 0x001C9DD8 -> 0x001CA404; b210 does not thread (tools/jump_thread_lab.py); structured forms measured: a break 27 edits (it lands on a recomputed sltu) */
                        }
                    }
                    if (flagIndex < flagCount) {
                        goto noFldHit; /* shared exit: the nearby-unit check; direct jump: retail 0x001C9DF0 -> 0x001CA404, a second bnez on the loop test that is never taken; measured: without this re-test 28 edits (two instructions short), with != 1 (bne) */
                    }
                    /* Here bgmId indexes gFldAreaNames for K_Support_ShowAreaName, not music. work->bgmId
                     * remembers the last index so the name is not shown again. K_FldFrame_StartFieldBgm
                     * and K_FldFrame_StartFieldAmbience choose the music and ambience. */
                    if (K_Field_Get()->tableData[hitIndex].bgmId != 0) {
                        if (work->bgmId != K_Field_Get()->tableData[hitIndex].bgmId) {
                            work->bgmId = K_Field_Get()->tableData[hitIndex].bgmId;
                            K_Support_ShowAreaName(work->bgmId);
                        }
                    }
                    if (K_Field_Get()->tableData[hitIndex].mode == 1) {
                        switch (K_Field_Get()->tableData[hitIndex].areaPoint) {
                        case FLDHIT_AREA_POINT_CENTER:
                            areaCenter = fldHit->center;
                            break;
                        case FLDHIT_AREA_POINT_VERTICES_01:
                            areaCenter.x = fldHit->vertices[0].x + fldHit->vertices[1].x;
                            areaCenter.y = fldHit->vertices[0].y + fldHit->vertices[1].y;
                            areaCenter.z = fldHit->vertices[0].z + fldHit->vertices[1].z;
                            areaCenter.x = areaCenter.x / 2.0f;
                            areaCenter.y = areaCenter.y / 2.0f;
                            areaCenter.z = areaCenter.z / 2.0f;
                            break;
                        case FLDHIT_AREA_POINT_VERTICES_02:
                            areaCenter.x = fldHit->vertices[0].x + fldHit->vertices[2].x;
                            areaCenter.y = fldHit->vertices[0].y + fldHit->vertices[2].y;
                            areaCenter.z = fldHit->vertices[0].z + fldHit->vertices[2].z;
                            areaCenter.x = areaCenter.x / 2.0f;
                            areaCenter.y = areaCenter.y / 2.0f;
                            areaCenter.z = areaCenter.z / 2.0f;
                            break;
                        case FLDHIT_AREA_POINT_VERTICES_23:
                            areaCenter.x = fldHit->vertices[2].x + fldHit->vertices[3].x;
                            areaCenter.y = fldHit->vertices[2].y + fldHit->vertices[3].y;
                            areaCenter.z = fldHit->vertices[2].z + fldHit->vertices[3].z;
                            areaCenter.x = areaCenter.x / 2.0f;
                            areaCenter.y = areaCenter.y / 2.0f;
                            areaCenter.z = areaCenter.z / 2.0f;
                            break;
                        case FLDHIT_AREA_POINT_VERTICES_13:
                            areaCenter.x = fldHit->vertices[1].x + fldHit->vertices[3].x;
                            areaCenter.y = fldHit->vertices[1].y + fldHit->vertices[3].y;
                            areaCenter.z = fldHit->vertices[1].z + fldHit->vertices[3].z;
                            areaCenter.x = areaCenter.x / 2.0f;
                            areaCenter.y = areaCenter.y / 2.0f;
                            areaCenter.z = areaCenter.z / 2.0f;
                            break;
                        }
                        if (K_FldEvent_IsPosWithinFov(mdlGetMatrix(gFldUnitsPc[0].mdl), &areaCenter, 120.0f) == 0) {
                            goto noFldHit; /* shared exit: the nearby-unit check; direct jump: retail 0x001CA0A4 -> 0x001CA404; b210 does not thread (tools/jump_thread_lab.py); structured forms measured: a visibility flag tested after the block 34 edits */
                        }
                    }
                    if (K_Field_Get()->tableData[hitIndex].showPrompt != 0) {
                        work->promptShown = 1;
                    }
                    if (K_Field_Get()->tableData[hitIndex].scriptIndex == 0xffff) {
                        if (K_Field_Get()->tableData[hitIndex].showPrompt == 0 || (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)) {
                            work->fldHitModel = NULL;
                            if (K_Field_Get()->tableData[hitIndex].npcResId != 0) {
                                work->fldHitModel = (ResrcModelFld*)MT_Scene_GetResListHead(RESRC_TYPE_MODELFLD);
                                while (work->fldHitModel != NULL) {
                                    if (work->fldHitModel->base.resTypeId == K_Field_Get()->tableData[hitIndex].npcResId) {
                                        break;
                                    }
                                    work->fldHitModel = (ResrcModelFld*)work->fldHitModel->base.next;
                                }
                                if (work->fldHitModel != NULL) {
                                    mdlAnimSetSpeed(work->fldHitModel->mdl, 0, 1.0f);
                                    mdlAnimSet(work->fldHitModel->mdl, 0, K_Field_Get()->tableData[hitIndex].npcAnimId, 0, 0);
                                }
                            } else {
                                work->fldHitModel = NULL;
                            }
                            if (K_Field_Get()->tableData[hitIndex].soundId != -1) {
                                sdkSndStartStream(HSND_BANK_COMMON_SE, 6, 2, (s16)K_Field_Get()->tableData[hitIndex].soundId);
                            }
                            work->promptShown = 0;
                            work->fldHitId = hitId;
                            work->eventType = FLDEVENT_TYPE_FLDHIT_INTERACT;
                            K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                        }
                    } else if (K_Field_Get()->tableData[hitIndex].showPrompt == 0 || (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)) {
                        work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, K_Field_Get()->fieldBuffer, K_Field_Get()->fieldBufferSize, K_Field_Get()->tableData[hitIndex].scriptIndex);
                        K_Encount_SetPaused(1);
                        K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                        K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                        K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                        Y_StParts_SetEnemiesPaused(1);
                        Y_Misc_SetFollowersPausedExcept(0, 1);
                        if (K_Field_Get()->mapTask != NULL) {
                            Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                        }
                        if (K_Field_Get()->partyPanelTask != NULL) {
                            h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                        }
                        if (K_Field_Get()->areaPanelTask != NULL) {
                            h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                        }
                        Y_StParts_PauseKyotoNpcs();
                        work->promptShown = 0;
                        work->eventType = FLDEVENT_TYPE_OBJ_INTERACT;
                    }
                    break;
                } else if (work->bgmId != 0) {
                    work->bgmId = 0;
                    K_Support_ShowAreaName(-1);
                }
noFldHit:
                partyUnit = K_FldEvent_FindNearestPcInFov(&gFldUnitsPc[0], 90.0f, 200.0f);
                if (partyUnit != NULL && Y_Misc_GetUnitThinkMode(partyUnit) == 1) {
                    if (work->target == NULL) {
                        work->promptShown = 1;
                    }
                    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
                        work->objScrTask = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, partyUnit->scrMemory, 9);
                        K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                        K_Encount_SetPaused(1);
                        K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                        K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                        Y_StParts_SetEnemiesPaused(1);
                        Y_Misc_SetFollowersPausedExcept(0, 1);
                        if (K_Field_Get()->mapTask != NULL) {
                            Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 0);
                        }
                        if (K_Field_Get()->partyPanelTask != NULL) {
                            h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 0);
                        }
                        if (K_Field_Get()->areaPanelTask != NULL) {
                            h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
                        }
                        Y_StParts_PauseKyotoNpcs();
                        work->promptShown = 0;
                        work->eventType = FLDEVENT_TYPE_OBJ_INTERACT;
                        break;
                    }
                }
                if (attackPending != 1) {
                    break;
                }
swing:
                if (K_Scene_IsDarkHourField() != 0 &&
                    (gMtScene->fldMajorId != FLD_MAJOR_DUNGEON || gMtScene->fldMinorId != FLD_MINOR_DUNGEON_FIRST_FLOOR) &&
                    (gMtScene->fldMajorId != FLD_MAJOR_UNDERGROUND || gMtScene->fldMinorId != 1) &&
                    (gMtScene->fldMajorId != FLD_MAJOR_MOONLIGHT_BRIDGE || gMtScene->fldMinorId != 1) &&
                    gMtScene->fldMajorId != FLD_MAJOR_FOREST) {
                    K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                    if (datGetScenarioMode() == 1) {
                        mdlAnimSetSpeed(gFldUnitsPc[0].mdl, 0, 2.0f);
                        work->swingEffectStarted = 0;
                    }
                    mdlAnimSet(gFldUnitsPc[0].mdl, 0, 4, 0, 0x20);
                    work->weaponType = datCalcGetHeldWeaponType(gFldUnitsPc[0].genusBase->unit) & 0xff;
                    work->weaponTiming = &gFldWeaponTimings[work->weaponType];
                    mdlAnimSetFrame(gFldUnitsPc[0].mdl, 0, work->weaponTiming->startFrame);
                    switch (work->weaponType) {
                    case WEAPON_TYPE_1H_SWORD:
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 1, HSND_BSE_FIELD_SWING_1H_SWORD);
                        break;
                    case WEAPON_TYPE_2H_SWORD:
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 1, HSND_BSE_FIELD_SWING_2H_SWORD);
                        break;
                    case WEAPON_TYPE_AXE:
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 1, HSND_BSE_FIELD_SWING_AXE);
                        break;
                    case WEAPON_TYPE_FIST:
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 1, HSND_BSE_FIELD_SWING_FIST);
                        break;
                    case WEAPON_TYPE_SPEAR:
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 1, HSND_BSE_FIELD_SWING_SPEAR);
                        break;
                    case WEAPON_TYPE_KNIFE:
                    case WEAPON_TYPE_BOW:
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 1, HSND_BSE_FIELD_SWING_KNIFE_OR_BOW);
                        break;
                    case WEAPON_TYPE_GUN:
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 4, HSND_BSE_FIELD_SWING_GUN);
                        break;
                    }
                    work->retreatFrames = work->weaponTiming->retreatEnd - work->weaponTiming->startFrame;
                    if (work->retreatFrames != 0) {
                        work->retreatStep = work->weaponTiming->distance / (f32)work->retreatFrames;
                    } else {
                        work->retreatStep = 0.0f;
                    }
                    work->lungeFrames = work->weaponTiming->endFrame - work->weaponTiming->lungeStart;
                    if (work->lungeFrames != 0) {
                        work->lungeStep = work->weaponTiming->distance / (f32)work->lungeFrames;
                    } else {
                        work->lungeStep = 0.0f;
                    }
                    heroMatrix = mdlGetMatrix(gFldUnitsPc[0].mdl);
                    work->swingStartPos = heroMatrix->pos;
                    K_Encount_SetPaused(1);
                    work->cameraType = K_FldCamera_GetType(K_Field_Get()->cameraCtlTask);
                    K_FldCamera_SetType(K_Field_Get()->cameraCtlTask, 1);
                    if (K_Field_Get()->mapTask != NULL) {
                        Y_Misc_SetSmapDrawFixedPosition(K_Field_Get()->mapTask, 1);
                    }
                    work->eventType = FLDEVENT_TYPE_HERO_SWING;
                }
            }
        }
        break;
    case FLDEVENT_TYPE_OBJ_INTERACT:
        if (kwlnTaskExists(work->objScrTask) != 1) {
            K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 0);
            K_Encount_SetPaused(0);
            K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 0);
            K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 0);
            Y_StParts_SetEnemiesPaused(0);
            Y_Misc_SetFollowersPausedExcept(0, 0);
            if (K_Field_Get()->mapTask != NULL) {
                Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 1);
            }
            if (K_Field_Get()->partyPanelTask != NULL) {
                h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 1);
            }
            if (K_Field_Get()->areaPanelTask != NULL) {
                h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 1);
            }
            Y_StParts_ResumeKyotoNpcs();
            work->objScrTask = NULL;
            work->eventType = FLDEVENT_TYPE_IDLE;
        }
        break;
    case FLDEVENT_TYPE_FLDHIT_INTERACT:
        K_Field_RequestTransition(K_Field_Get()->rootTask, K_Field_Get()->tableData[work->fldHitId & 0x3ff].destMajorId,
                      K_Field_Get()->tableData[work->fldHitId & 0x3ff].destMinorId,
                      K_Field_Get()->tableData[work->fldHitId & 0x3ff].destEntry);
        work->eventType = FLDEVENT_TYPE_DESTROY;
        break;
    case FLDEVENT_TYPE_ENEMY_STRIKE:
        if (mdlAnimGetCurrentFrame(work->target->mdl, 0) >= 13.0f) {
            hitEffectPos = mdlGetMatrix(gFldUnitsPc[Y_StParts_GetEngagingTargetPc()].mdl)->pos;
            hitEffectPos.y += 100.0f;
            effectHandle = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N], &hitEffectPos);
            K_FldFrame_SetEplSlotStatus(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N], effectHandle, MDL_EFFECT_LAYER_FRONT);
            H_Pad_StartRumblePattern(3, 0xff, 3, 0);
            sdkSndStartStream(HSND_BANK_COMMON_SE, 7, HSND_COMSE_GROUP_BATTLE_ENTRY, 0);
            mdlAnimSet(gFldUnitsPc[Y_StParts_GetEngagingTargetPc()].mdl, 0, 2, 0, 0);
            Y_TimeLimit_SetFrozen(1);
            fclMiscCancelActiveMessage();
            func_003c8f20();
            work->eventType = FLDEVENT_TYPE_ENEMY_STRIKE_EFFECT;
        }
        break;
    case FLDEVENT_TYPE_ENEMY_STRIKE_EFFECT:
        if (K_FldFrame_GetEplSlotFrame(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N], -1) >= 5) {
            btlFadeCreateTask(0);
            work->eventType = FLDEVENT_TYPE_BATTLE_TEARDOWN;
        }
        break;
    case FLDEVENT_TYPE_HERO_STRIKE_HIT:
        K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
        K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
        Y_StParts_SetEnemiesPaused(1);
        Y_Misc_SetFollowersPausedExcept(0, 1);
        K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
        mdlAnimSetSpeed(gFldUnitsPc[0].mdl, 0, 0.0f);
        battleEffectPos = mdlGetMatrix(work->target->mdl)->pos;
        battleEffectPos.y += 50.0f;
        if (datGetScenarioMode() == 1) {
            swingAxis = sFldEventSwingAxis;
            effectHandle = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_R], &battleEffectPos);
            effectMatrix = *mdlGetMatrix(gFldUnitsPc[0].mdl);
            effectMatrix.pos.z = 0.0f;
            effectMatrix.pos.y = 0.0f;
            effectMatrix.pos.x = 0.0f;
            RwMatrixRotate(&effectMatrix, &swingAxis, 180.0f, rwCOMBINEPOSTCONCAT);
            effectMatrix.pos = battleEffectPos;
            K_FldFrame_SetEplSlotMatrix(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_R], effectHandle, &effectMatrix);
            K_FldFrame_SetEplSlotStatus(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_R], effectHandle, MDL_EFFECT_LAYER_FRONT);
        } else {
            effectHandle = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N], &battleEffectPos);
            K_FldFrame_SetEplSlotStatus(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N], effectHandle, MDL_EFFECT_LAYER_FRONT);
        }
        sdkSndStartStream(HSND_BANK_COMMON_SE, 7, HSND_COMSE_GROUP_BATTLE_ENTRY, 0);
        mdlAnimSet(work->target->mdl, 0, 2, 0, 0);
        Y_TimeLimit_SetFrozen(1);
        fclMiscCancelActiveMessage();
        func_003c8f20();
        work->eventType = FLDEVENT_TYPE_HERO_STRIKE_EFFECT;
        break;
    case FLDEVENT_TYPE_HERO_STRIKE_EFFECT:
        if (datGetScenarioMode() == 1) {
            if (K_FldFrame_GetEplSlotFrame(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_R], -1) < 4) {
                break;
            }
        } else if (K_FldFrame_GetEplSlotFrame(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_ENCONT_N], -1) < 5) {
            break;
        }
        mdlAnimSetSpeed(gFldUnitsPc[0].mdl, 0, 1.0f);
        btlFadeCreateTask(0);
        work->eventType = FLDEVENT_TYPE_BATTLE_TEARDOWN;
        break;
    case FLDEVENT_TYPE_HERO_SWING:
        frame = (u32)mdlAnimGetCurrentFrame(gFldUnitsPc[0].mdl, 0);
        heroMatrix = mdlGetMatrix(gFldUnitsPc[0].mdl);
        swingAt = heroMatrix->at;
        blend = 4;
        if (frame < (u32)work->weaponTiming->retreatEnd) {
            retreat.x = -swingAt.x;
            retreat.y = -swingAt.y;
            retreat.z = -swingAt.z;
            RwV3dNormalize(&retreat, &retreat);
            retreat.x *= work->retreatStep;
            retreat.y *= work->retreatStep;
            retreat.z *= work->retreatStep;
            mdlTranslate(gFldUnitsPc[0].mdl, &retreat, rwCOMBINEPOSTCONCAT);
        }
        if ((u32)work->weaponTiming->lungeStart < frame) {
            RwV3dNormalize(&swingAt, &swingAt);
            swingAt.x *= work->lungeStep;
            swingAt.y *= work->lungeStep;
            swingAt.z *= work->lungeStep;
            mdlTranslate(gFldUnitsPc[0].mdl, &swingAt, rwCOMBINEPOSTCONCAT);
        }
        if (datGetScenarioMode() == 1 && work->swingEffectStarted == 0) {
            if ((f32)frame > 20.0f) {
                sdkSndStartStream(HSND_BANK_BATTLE_SE, 9, 2, HSND_BSE_AEGIS_SWING_EFFECT);
                work->swingEffectStarted = 1;
                if (mdlGetHelperMatrix(gFldUnitsPc[0].mdl->attachedWpns[0].wpnMdl, 0x12c, &weaponMatrix) != 0) {
                    hitHandle = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_MAZ], &weaponMatrix.pos);
                    K_FldFrame_SetEplSlotMatrix(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_AEGIS_MAZ], hitHandle, &weaponMatrix);
                }
            }
        }
        if (datGetScenarioMode() == 1 && frame == work->weaponTiming->hitFrame + 5) {
            swingMatrix = *mdlGetMatrix(gFldUnitsPc[0].mdl);
            K_FldEvent_SwingHitLine(work, &swingMatrix, &hitPos, &forward, &hitLine);
            if (K_FldFrame_Raycast(hitLine, &hitGround) == 0) {
                hitLine.end = hitPos;
                hitLine.start = hitLine.end;
                hitLine.start.y += 1000.0f;
                hitLine.end.y -= 1000.0f;
                if (K_FldFrame_Raycast(hitLine, &hitGround) == 1) {
                    hitPos.y = hitGround.y;
                }
                hitHandle = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_IMPACT_F], &hitPos);
                K_FldFrame_SetEplSlotStatus(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_IMPACT_F], hitHandle, MDL_EFFECT_LAYER_FRONT);
            }
        }
        if (frame >= work->weaponTiming->hitFrame && frame < work->weaponTiming->hitFrame + 5 && Y_Misc_IsAnyFollowerPaused() == 0) {
            unit = K_FldEvent_FindNearestVisibleEnemyInFov(&gFldUnitsPc[0], work->weaponTiming->hitRange, work->weaponTiming->hitFov);
            if (unit != NULL && datUnitIsGenusDefeated(unit->genusBase) == 1) {
                unit = NULL;
            }
            work->target = unit;
            if (unit != NULL) {
                if (gFldDebugInstantKill == 0) {
                    K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                    Y_StParts_SetEnemiesPaused(1);
                    Y_Misc_SetFollowersPausedExcept(0, 1);
                    K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                    K_FldEvent_FillBtlStartInfo(&work->startInfo, work->target);
                    kind = Y_Misc_GetUnitThinkMode(work->target);
                    if (kind == 3 || kind == 5) {
                        work->startInfo.openingFlags |= BTL_OPENING_ENEMY_ENGAGING_OR_PURSUING;
                    }
                    if (K_Encount_FindTaskOfUnit(work->target) != NULL) {
                        work->startInfo.openingFlags |= BTL_OPENING_EXISTING_SKIRMISH;
                    }
                    if (K_FldEvent_WillEnemyEngage(work->target) == 0) {
                        work->startInfo.openingFlags |= BTL_OPENING_ENEMY_WILL_NOT_ENGAGE;
                    }
                    encount = work->target->encount;
                    if (encount->fldMajorId != 0 || encount->fldMinorId != 0) {
                        work->startInfo.fldMajorId = encount->fldMajorId;
                        work->startInfo.fldMinorId = encount->fldMinorId;
                    } else {
                        work->startInfo.fldMajorId = gMtScene->fldMajorId + FLD_MAJOR_BATTLE_FIELD_BASE;
                        work->startInfo.fldMinorId = 1;
                    }
                    K_FldCamera_SetType(K_Field_Get()->cameraCtlTask, work->cameraType);
                    if (datGetScenarioMode() == 1) {
                        mdlAnimSetSpeed(gFldUnitsPc[0].mdl, 0, 1.0f);
                    }
                    work->eventType = FLDEVENT_TYPE_HERO_STRIKE_HIT;
                } else {
                    killEffectPos = mdlGetMatrix(unit->mdl)->pos;
                    killEffectPos.y += 50.0f;
                    sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, 2, HSND_BSE_FIELD_ENEMY_DEFEAT);
                    K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_SIBOU], &killEffectPos);
                    K_FldUnit_Destroy(work->target);
                    if (work->weaponType == WEAPON_TYPE_BOW) {
                        blend = 0;
                    }
                    if (datGetScenarioMode() == 1) {
                        mdlAnimSetSpeed(gFldUnitsPc[0].mdl, 0, 1.0f);
                    }
                    mdlAnimSet(gFldUnitsPc[0].mdl, 0, K_Support_GetIdleAnimId(1), blend, 1);
                    K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 0);
                    K_Encount_SetPaused(0);
                    K_FldCamera_SetType(K_Field_Get()->cameraCtlTask, work->cameraType);
                    if (K_Field_Get()->mapTask != NULL) {
                        Y_Misc_SetSmapDrawFixedPosition(K_Field_Get()->mapTask, 0);
                    }
                    work->eventType = FLDEVENT_TYPE_IDLE;
                }
                break;
            }
        }
        if (Y_StParts_GetEngagingEnemyRow() > -1) {
            work->target = &gFldUnitsEc[Y_StParts_GetEngagingEnemyRow()];
            if (datUnitIsGenusDefeated(work->target->genusBase) != 1) {
                K_FldEvent_FillBtlStartInfo(&work->startInfo, work->target);
                work->startInfo.openingFlags |= BTL_OPENING_ENEMY_INITIATED;
                work->startInfo.openingFlags |= BTL_OPENING_ENEMY_ENGAGING_OR_PURSUING;
                encount = work->target->encount;
                if (encount->fldMajorId != 0 || encount->fldMinorId != 0) {
                    work->startInfo.fldMajorId = encount->fldMajorId;
                    work->startInfo.fldMinorId = encount->fldMinorId;
                } else {
                    work->startInfo.fldMajorId = gMtScene->fldMajorId + FLD_MAJOR_BATTLE_FIELD_BASE;
                    work->startInfo.fldMinorId = 1;
                }
                K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 1);
                K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 1);
                Y_StParts_SetEnemiesPaused(1);
                Y_Misc_SetFollowersPausedExcept(0, 1);
                K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 1);
                mdlAnimSet(work->target->mdl, 0, 3, 0, 0);
                K_FldCamera_SetType(K_Field_Get()->cameraCtlTask, work->cameraType);
                if (datGetScenarioMode() == 1) {
                    mdlAnimSetSpeed(gFldUnitsPc[0].mdl, 0, 1.0f);
                }
                work->eventType = FLDEVENT_TYPE_ENEMY_STRIKE;
            }
        } else if (frame >= (u32)work->weaponTiming->endFrame) {
            if (work->weaponType == WEAPON_TYPE_BOW) {
                blend = 0;
            }
            if (datGetScenarioMode() == 1) {
                mdlAnimSetSpeed(gFldUnitsPc[0].mdl, 0, 1.0f);
            }
            heroMatrix->pos = work->swingStartPos;
            mdlAnimSet(gFldUnitsPc[0].mdl, 0, K_Support_GetIdleAnimId(1), blend, 1);
            K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 0);
            K_Encount_SetPaused(0);
            K_FldCamera_SetType(K_Field_Get()->cameraCtlTask, work->cameraType);
            if (K_Field_Get()->mapTask != NULL) {
                Y_Misc_SetSmapDrawFixedPosition(K_Field_Get()->mapTask, 0);
            }
            work->eventType = FLDEVENT_TYPE_IDLE;
        }
        break;
    case FLDEVENT_TYPE_BATTLE_TEARDOWN:
        if (btlFadeAllowsBattleTransition() != 0 && K_FldUnit_SetupAllEcUnits() != 0) {
            K_FldDungeon_StopEffectEpl();
            K_FldEvent_SetDrawCmdText(work->drawCmdTask, NULL);
            if (K_Field_Get()->transWallTask != NULL) {
                kwlnTaskDestroyWithHierarchy(K_Field_Get()->transWallTask);
                K_Field_Get()->transWallTask = NULL;
            }
            if (K_Field_Get()->mapTask != NULL) {
                kwlnTaskDestroyWithHierarchy(K_Field_Get()->mapTask);
                K_Field_Get()->mapTask = NULL;
            }
            if (K_Field_Get()->partyPanelTask != NULL) {
                kwlnTaskDestroyWithHierarchy(K_Field_Get()->partyPanelTask);
                K_Field_Get()->partyPanelTask = NULL;
            }
            if (K_Field_Get()->playerPadTask != NULL) {
                kwlnTaskDestroyWithHierarchy(K_Field_Get()->playerPadTask);
                K_Field_Get()->playerPadTask = NULL;
            }
            if (K_Field_Get()->cameraCtlTask != NULL) {
                K_FldCamera_SaveCmr(&cameraState, K_Field_Get()->cameraCtlTask);
                work->camera = cameraState;
                kwlnTaskDestroyWithHierarchy(K_Field_Get()->cameraCtlTask);
                K_Field_Get()->cameraCtlTask = NULL;
            }
            K_VPad_ReleaseFieldBuffer();
            if (K_Field_Get()->areaPanelTask != NULL) {
                h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 0);
            }
            K_FldUnit_DestroyPcBadstatTasks();
            Y_StParts_SaveThinkStates();
            K_FldUnit_ApplyPcWeaponAnims();
            K_FldUnit_ReleasePcSceneRes(1);
            K_FldUnit_ReleaseEcSceneRes(1);
            K_Encount_DestroyTasks();
            K_FldDungeon_DestroyBattleEffectTasks();
            if (K_Scene_IsRandomDungeonFloor() == 1 || K_Scene_IsBossFloor() == 1) {
                u32 resIndex;

                for (resIndex = 0; resIndex < 9; resIndex++) {
                    if (gFldDungeonRcRes[resIndex] != NULL) {
                        FldRc_Destroy(gFldDungeonRcRes[resIndex]);
                        gFldDungeonRcRes[resIndex] = NULL;
                    }
                }
            }
            MT_Scene_Destroy();
            mdlEffectClearLayer(2);
            work->eventType = work->eventType + 1;
        }
        break;
    case FLDEVENT_TYPE_BATTLE_DELAY_0:
    case FLDEVENT_TYPE_BATTLE_DELAY_1:
    case FLDEVENT_TYPE_BATTLE_DELAY_2:
    case FLDEVENT_TYPE_BATTLE_DELAY_3:
        work->eventType = work->eventType + 1;
        break;
    case FLDEVENT_TYPE_BATTLE_START:
        switch (work->startInfo.enmUnits->encountId) {
        case BTLENCOUNT_TARTARUS_TUTORIAL_1:
            datSetFlag(FLG_TARTARUS_TUTORIAL_SHADOW_1, 0);
            break;
        case BTLENCOUNT_TARTARUS_TUTORIAL_2:
            datSetFlag(FLG_TARTARUS_TUTORIAL_SHADOW_2, 0);
            break;
        case BTLENCOUNT_TARTARUS_TUTORIAL_3:
            datSetFlag(FLG_TARTARUS_TUTORIAL_SHADOW_3, 0);
            break;
        case BTLENCOUNT_TARTARUS_TUTORIAL_4:
            datSetFlag(FLG_TARTARUS_TUTORIAL_SHADOW_4, 0);
            break;
        }
        if (K_Field_Get()->unitTasksPc[0] != NULL) {
            s32 taskIndex;
            s32 subIndex;

            for (taskIndex = 0; taskIndex < 4; taskIndex++) {
                kwlnTaskDestroyWithHierarchy(K_Field_Get()->unitTasksPc[taskIndex]);
                K_Field_Get()->unitTasksPc[taskIndex] = NULL;
            }
            for (subIndex = 0; subIndex < 0x18; subIndex++) {
                if (K_Field_Get()->unitTasksEc[subIndex] != NULL) {
                    kwlnTaskDestroyWithHierarchy(K_Field_Get()->unitTasksEc[subIndex]);
                    K_Field_Get()->unitTasksEc[subIndex] = NULL;
                }
            }
        }
        work->battleTask = btlStart(&work->startInfo);
        work->eventType = FLDEVENT_TYPE_BATTLE_RUNNING;
        break;
    case FLDEVENT_TYPE_BATTLE_RUNNING:
        if (kwlnTaskExists(work->battleTask) != 1 && K_Fldrc_IsFldPacLoaded() != 0 && K_Fldrc_IsFpcLoaded() != 0) {
            K_Fldrc_RequestFldPac(K_Field_GetMajorId(K_Field_Get()->rootTask), K_Field_GetMinorId(K_Field_Get()->rootTask));
            battleResult = Y_TimeLimit_GetSeconds();
            if (battleResult == 0) {
                K_Fldrc_DestroyFldPac();
                K_Fldrc_DestroyFldFpc();
                H_Snd_StopChannelNow(HSND_CHANNEL_EVENT_ADX, 0);
                mtMiscPlayEventAdx(0, 0x87, HSND_CHANNEL_EVENT_ADX);
                sFldEventGameOverTimer = 0;
                if (work->objScrTask != NULL) {
                    kwlnTaskDestroyWithHierarchy(work->objScrTask);
                }
                datSetFlag(FLG_HERO_DIED, 1);
                work->eventType = FLDEVENT_TYPE_HERO_DIED_WAIT;
            } else {
                if (battleResult > 0) {
                    Y_TimeLimit_SetFrozen(0);
                    Y_TimeLimit_SetPaused(0);
                }
                if (work->startInfo.enmUnits->encountId != BTLENCOUNT_REAPER) {
                    K_FldUnit_Destroy(work->target);
                    work->target = NULL;
                }
                if (datUnitIsGenusDefeated(gFldUnitsPc[0].genusBase) == 1) {
                    Y_TimeLimit_Stop();
                    K_Fldrc_DestroyFldPac();
                    K_Fldrc_DestroyFldFpc();
                    work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, gFldScrMemory, gFldScrSize, FLDSCR_DIED_IN_TARTAROS);
                    datSetFlag(FLG_HERO_DIED, 1);
                    work->eventType = FLDEVENT_TYPE_HERO_DIED_SCRIPT;
                } else {
                    for (k = 1; k < 4; k++) {
                        genus = gFldUnitsPc[k].genusBase;
                        if (genus != NULL && datUnitIsGenusDefeated(genus) == 1 && datGetFlag(FLG_FIELD_REVIVE_DEAD_PC) == 1) {
                            datSetHp(gFldUnitsPc[k].charId, 1);
                            datClearBadStatus(gFldUnitsPc[k].charId, UNIT_BADSTATUS_DEAD);
                        }
                    }
                    K_FldDungeon_RequestBattleEffectArchive();
                    K_FldUnit_CreateEcModels();
                    work->battleTask = NULL;
                    work->eventType = FLDEVENT_TYPE_BATTLE_RELOAD_FIELD;
                }
            }
        }
        break;
    case FLDEVENT_TYPE_BATTLE_RELOAD_FIELD:
        if (K_Fldrc_IsFldPacLoaded() != 0) {
            minorId = K_Field_GetMinorId(K_Field_Get()->rootTask);
            majorId = K_Field_GetMajorId(K_Field_Get()->rootTask);
            if (majorId == -1) {
                cdvd = NULL;
            } else if (K_Fldrc_GetFldPacCdvd() == NULL) {
                sprintf(path, "field/table/h%03d_%03d.bin", majorId, minorId);
                if (H_Cdvd_FileExists(path) == 0) {
                    cdvd = NULL;
                } else {
                    cdvd = H_Cdvd_Request(path, 0);
                }
            } else {
                cdvd = (HCdvd*)1;
            }
            work->sceneCdvd = cdvd;
            work->scriptRequest = K_VPad_RequestFieldScript(K_Field_GetMajorId(K_Field_Get()->rootTask));
            K_Field_Get()->flags38 |= FIELD_FLAG_QUEUE_FPC;
            MT_Scene_Load(K_Field_GetMajorId(K_Field_Get()->rootTask), K_Field_GetMinorId(K_Field_Get()->rootTask));
            MT_Scene_SetFieldVariant(K_Field_GetFieldVariant(K_Field_Get()->rootTask));
            MT_Scene_SetAltMinorId(K_Field_GetAltMinorId(K_Field_Get()->rootTask));
            work->eventType = FLDEVENT_TYPE_BATTLE_RELOAD_WAIT;
        }
        break;
    case FLDEVENT_TYPE_BATTLE_RELOAD_WAIT:
        if (K_FldEvent_InstallTableData(work->sceneCdvd) != 0) {
            work->sceneCdvd = NULL;
            if (K_VPad_InstallFieldScript(work->scriptRequest, K_Field_GetMajorId(K_Field_Get()->rootTask)) != 0) {
                work->scriptRequest = 0;
                if (K_FldDungeon_CreateBattleEffectTasks() != 0 && K_FldDungeon_AreBattleEffectTasksLoaded() != 0 && K_FldUnit_AreAllEcModelsStreamed() != 0 && MT_Scene_TryLoadFinish() != 0) {
                    if (K_Support_FieldHasPartyPanel() == 1) {
                        K_Field_Get()->partyPanelTask = h_permixefcCreatePartyPanelDrawProcTask(fldEventTask);
                    }
                    work->eventType = FLDEVENT_TYPE_BATTLE_RESTORE;
                }
            }
        }
        break;
    case FLDEVENT_TYPE_BATTLE_RESTORE:
        if (K_Support_FieldHasPartyPanel() != 1 || h_permixefcIsPartyPanelReady(K_Field_Get()->partyPanelTask) != 0) {
            Y_StParts_SetEngagingEnemyRow(-1);
            K_FldEvent_PlaceExtraPartyInHeroCell(&work->startInfo);
            K_FldUnit_RestorePcUnits(1);
            if (K_Support_FieldHasPartyPanel() == 1) {
                K_Support_RefreshPartyPanel();
            }
            K_FldUnit_RestoreEcUnits();
            if (datGetFlag(FLG_FIELD_SHORTEN_REAPER_LIMIT) == 1) {
                K_FldUnit_ShortenReaperLimit(K_Field_Get()->reaperTask, 2);
                datSetFlag(FLG_FIELD_SHORTEN_REAPER_LIMIT, 0);
            }
            if (work->target != NULL) {
                if (datUnitIsGenusDefeated(&work->startInfo.enmUnits->base) == 0) {
                    K_FldUnit_SummonReaperNow(K_Field_Get()->reaperTask);
                }
                K_FldUnit_Destroy(work->target);
            }
            K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 0);
            Y_StParts_SetEnemiesPaused(0);
            Y_Misc_SetFollowersPausedExcept(0, 0);
            K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 0);
            K_FldDungeon_PlaceTeleportPad();
            K_FldObject_RecreateModels();
            K_FldUnit_RebuildEventGrid();
            if (K_Field_Get()->areaPanelTask != NULL) {
                h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 1);
            }
            K_Field_Get()->cameraCtlTask = K_FldCamera_CreateFieldCameraControlerTask(K_Field_Get()->rootTask);
            K_FldCamera_RestoreCmr(K_Field_Get()->cameraCtlTask, &work->camera);
            K_FldCamera_SetPlayerResrcByTypeid(K_Field_Get()->cameraCtlTask, gFldUnitsPc[0].resrc->base.resTypeId);
            if (K_Scene_IsDarkHourField() == 1) {
                RwV2d mapPos = {32.0f, 251.0f};

                K_Field_Get()->mapTask = Y_Misc_CreateSmapDrawProcTask(fldEventTask, mapPos);
            }
            /* On return from battle, wait for the map and the sound/v490001.afs load (AFS partition 2,
             * default buffer). The finished check destroys the task. K_FldFrame_StartFieldBgm chooses the
             * music separately. Boot loads the same file into partition 6 with its own work buffer. */
            K_Field_Get()->voiceAfsLoadTask = H_Snd_CreateStreamTask(fldEventTask, HSND_AFS_PARTITION_EVENT_FIELD, NULL, 2, HSND_AFS_MAJOR_FIELD, 1);
            work->eventType = FLDEVENT_TYPE_BATTLE_RESTORE_2;
        }
        break;
    case FLDEVENT_TYPE_BATTLE_RESTORE_2:
        if (K_Field_Get()->mapTask == NULL || Y_Misc_IsSmapDrawReady() != 0) {
            if (K_Field_Get()->voiceAfsLoadTask != NULL) {
                if (H_Snd_StreamTaskIsFinished(K_Field_Get()->voiceAfsLoadTask) == 0) {
                    break;
                }
                K_Field_Get()->voiceAfsLoadTask = NULL;
            }
            K_FldCamera_SetPlayerResrcByTypeid(K_Field_Get()->cameraCtlTask, gFldUnitsPc[0].resrc->base.resTypeId);
            if (K_Scene_IsDarkHourField() == 1 && K_Field_Get()->mapObjectsEnabled == 0) {
                Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 1);
            }
            K_Field_Get()->playerPadTask = K_VPad_CreateTask(K_Field_Get()->rootTask, gFldUnitsPc[0].resrc->collisCtlTask, gFldUnitsPc[0].mdl);
            K_Field_Get()->transWallTask = K_FldDungeon_CreateTransWallCtlTask(K_Field_Get()->rootTask, gFldUnitsPc[0].resrc->collisCtlTask);
            work->heroRes = (ResrcModelChar*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
            K_FldFrame_StartFieldBgm();
            if (gMtScene->fldMajorId == FLD_MAJOR_MONORAIL) {
                if (datGetFlag(FLG_MONORAIL_EVE147_CUE) != 0) {
                    mtMiscPlayEventAdx(0, 0x2cf, HSND_CHANNEL_EVENT_ADX);
                } else {
                    mtMiscPlayEventAdx(0, 0x2d0, HSND_CHANNEL_EVENT_ADX);
                }
            }
            K_FldDungeon_StartEffectEpl();
            Y_StParts_SetEnemiesDetectDisabled(1);
            H_Fade_FadeIn();
            work->eventType = FLDEVENT_TYPE_BATTLE_FADE_IN;
        }
        break;
    case FLDEVENT_TYPE_BATTLE_FADE_IN:
        if (H_Fade_IsFadeOutDone() != 0) {
            work->resumeTimer = 0x96;
            work->eventType = FLDEVENT_TYPE_IDLE;
        }
        break;
    case FLDEVENT_TYPE_NPC_INTERACT:
        nmMesWindowUpdateCurrentAndRelease();
        if ((gMtScene->fldMajorId != FLD_MAJOR_DORM && gMtScene->fldMajorId != FLD_MAJOR_ANSWER_DORM) ||
            (gMtScene->fldMajorId == FLD_MAJOR_DORM && work->npcAnimId < 4) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM && work->npcAnimId < 4)) {
            npcMdl = work->interactableNpc->mdl;
            if (npcMdl->animSlots[0].anim.isAnimEnd == 1) {
                if (work->npcAnimId != mdlAnimGetId(npcMdl, 0)) {
                    mdlAnimSet(work->interactableNpc->mdl, 0, work->npcAnimId, 7, 1);
                    printf("---->%d\n", mdlAnimGetId(work->interactableNpc->mdl, 0));
                }
            }
        }
        if (func_003c7850() == 0) {
            func_003c7700();
            fclDestroyMessage();
            if ((gMtScene->fldMajorId != FLD_MAJOR_DORM && gMtScene->fldMajorId != FLD_MAJOR_ANSWER_DORM) ||
                (gMtScene->fldMajorId == FLD_MAJOR_DORM && work->npcAnimId < 4) ||
                (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM && work->npcAnimId < 4)) {
                if (work->npcAnimId != mdlAnimGetId(work->interactableNpc->mdl, 0)) {
                    mdlAnimSet(work->interactableNpc->mdl, 0, work->npcAnimId, 0x10, 1);
                }
            }
            if (work->interactableNpc->unkTask != NULL) {
                K_Support_SetFieldIconVisible(work->interactableNpc->unkTask, 1);
            }
            K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 0);
            K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 0);
            if (K_Field_Get()->mapTask != NULL) {
                Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 1);
            }
            if (K_Field_Get()->partyPanelTask != NULL) {
                h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 1);
            }
            if (K_Field_Get()->areaPanelTask != NULL) {
                h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 1);
            }
            work->talkCooldown = 0xa;
            work->eventType = FLDEVENT_TYPE_IDLE;
        }
        break;
    case 22:
        if ((gMtScene->fldMajorId != FLD_MAJOR_DORM && gMtScene->fldMajorId != FLD_MAJOR_ANSWER_DORM) ||
            (gMtScene->fldMajorId == FLD_MAJOR_DORM && work->npcAnimId < 4) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM && work->npcAnimId < 4)) {
            npcMdl = work->interactableNpc->mdl;
            if (npcMdl->animSlots[0].anim.isAnimEnd == 1) {
                if (work->npcAnimId != mdlAnimGetId(npcMdl, 0)) {
                    mdlAnimSet(work->interactableNpc->mdl, 0, work->npcAnimId, 7, 1);
                }
            }
        }
        if (kwlnTaskExists(work->objScrTask) != 1) {
            if ((gMtScene->fldMajorId != FLD_MAJOR_DORM && gMtScene->fldMajorId != FLD_MAJOR_ANSWER_DORM) ||
                (gMtScene->fldMajorId == FLD_MAJOR_DORM && work->npcAnimId < 4) ||
                (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM && work->npcAnimId < 4)) {
                if (work->npcAnimId != mdlAnimGetId(work->interactableNpc->mdl, 0)) {
                    mdlAnimSet(work->interactableNpc->mdl, 0, work->npcAnimId, 0x10, 1);
                }
            }
            if (work->interactableNpc->unkTask != NULL) {
                K_Support_SetFieldIconVisible(work->interactableNpc->unkTask, 1);
            }
            K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 0);
            K_VPad_SetControlMode(K_Field_Get()->playerPadTask, 0);
            work->objScrTask = NULL;
            if (K_Field_Get()->mapTask != NULL) {
                Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 1);
            }
            if (K_Field_Get()->partyPanelTask != NULL) {
                h_permixefcSetPartyPanelVisible(K_Field_Get()->partyPanelTask, 1);
            }
            if (K_Field_Get()->areaPanelTask != NULL) {
                h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 1);
            }
            work->talkCooldown = 0xa;
            work->eventType = FLDEVENT_TYPE_IDLE;
        }
        break;
    case FLDEVENT_TYPE_CAMP_OPEN:
        if (K_FldUnit_ArePcMarkerTasksDone() != 0 && K_FldUnit_AreEcMarkerTasksDone() != 0 && K_FldUnit_SetupAllEcUnits() != 0) {
            kwlnTaskEnableFlags(K_Field_Get()->transWallTask, KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_HIERARCHY);
            kwlnTaskEnableFlags(K_Field_Get()->cameraCtlTask, KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_HIERARCHY);
            Y_StParts_SaveThinkStates();
            K_FldUnit_ReleasePcSceneRes(1);
            K_FldUnit_ReleaseEcSceneRes(0);
            work->weaponType = datCalcGetHeldWeaponType(gFldUnitsPc[0].genusBase->unit) & 0xff;
            work->equipmentId = datGetEquipmentId(PC_HERO, datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ARMOR)) & 0xffff;
            work->campTask = h_campCreateTask(fldEventTask);
            work->eventType = FLDEVENT_TYPE_CAMP_RUNNING;
        }
        break;
    case FLDEVENT_TYPE_CAMP_RUNNING:
        if (kwlnTaskExists(work->campTask) != 1) {
            if (datGetFlag(FLG_CAMP_PORTAL_ITEM_USED) == 1) {
                datSetFlag(FLG_CAMP_PORTAL_ITEM_USED, 0);
                work->objScrTask = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, gFldScrMemory, FLDSCR_RETURN_TO_ENTRANCE);
                work->eventType = FLDEVENT_TYPE_CAMP_PORTAL_SCRIPT;
            } else {
                weaponType = datCalcGetHeldWeaponType(gFldUnitsPc[0].genusBase->unit) & 0xff;
                equipmentId = datGetEquipmentId(PC_HERO, datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ARMOR)) & 0xffff;
                if (work->weaponType != weaponType ||
                    (equipmentId == ARMOR_BLUE_SHORTS && work->equipmentId != ARMOR_BLUE_SHORTS) || (equipmentId != ARMOR_BLUE_SHORTS && work->equipmentId == ARMOR_BLUE_SHORTS) ||
                    (equipmentId == ARMOR_S_OUTFIT_MAIN && work->equipmentId != ARMOR_S_OUTFIT_MAIN) || (equipmentId != ARMOR_S_OUTFIT_MAIN && work->equipmentId == ARMOR_S_OUTFIT_MAIN) ||
                    (equipmentId == ARMOR_W_OUTFIT_MAIN && work->equipmentId != ARMOR_W_OUTFIT_MAIN) || (equipmentId != ARMOR_W_OUTFIT_MAIN && work->equipmentId == ARMOR_W_OUTFIT_MAIN) ||
                    (equipmentId == ARMOR_SHIRT_OF_CHIVALRY && work->equipmentId != ARMOR_SHIRT_OF_CHIVALRY) || (equipmentId != ARMOR_SHIRT_OF_CHIVALRY && work->equipmentId == ARMOR_SHIRT_OF_CHIVALRY) ||
                    (equipmentId == ARMOR_MAID_OUTFIT_A && work->equipmentId != ARMOR_MAID_OUTFIT_A) || (equipmentId != ARMOR_MAID_OUTFIT_A && work->equipmentId == ARMOR_MAID_OUTFIT_A) ||
                    (equipmentId == ARMOR_SKY_SUNDRESS && work->equipmentId != ARMOR_SKY_SUNDRESS) || (equipmentId != ARMOR_SKY_SUNDRESS && work->equipmentId == ARMOR_SKY_SUNDRESS) ||
                    (equipmentId == ARMOR_W_UNIFORM_AIGIS && work->equipmentId != ARMOR_W_UNIFORM_AIGIS) || (equipmentId != ARMOR_W_UNIFORM_AIGIS && work->equipmentId == ARMOR_W_UNIFORM_AIGIS)) {
                    K_FldUnit_DestroyPcMdl(0);
                    func_004c43b0();
                    gFldUnitsPc[0].mdl = K_FldUnit_LoadPcModel(1);
                } else {
                    for (k = 0; k < 5; k++) {
                        mdlDestroyAttachedWpn(gFldUnitsPc[0].mdl, k);
                    }
                    func_004c43b0();
                    mdlFileAttachBtlCharWeapons(gFldUnitsPc[0].mdl);
                }
                work->eventType = FLDEVENT_TYPE_CAMP_RELOAD_HERO;
            }
        }
        break;
    case FLDEVENT_TYPE_CAMP_RELOAD_HERO:
        modelReady = 1;
        if (mdlStreamRead(gFldUnitsPc[0].mdl) != 0) {
            for (k = 0; k < 5; k++) {
                if (mdlAttachedWpnIsLoaded(gFldUnitsPc[0].mdl, k) == 0) {
                    modelReady = 0;
                    break;
                }
            }
            if (modelReady != 0) {
                if (K_Support_FieldHasPartyPanel() == 1) {
                    K_Field_Get()->partyPanelTask = h_permixefcCreatePartyPanelDrawProcTask(fldEventTask);
                }
                if (K_Field_Get()->areaPanelTask != NULL) {
                    h_permixefcSetAreaPanelVisible(K_Field_Get()->areaPanelTask, 1);
                }
                if ((gMtScene->fldMajorId == FLD_MAJOR_DUNGEON && gMtScene->fldMinorId == FLD_MINOR_DUNGEON_FIRST_FLOOR) ||
                    (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01) ||
                    (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03)) {
                    datCalcInitializeCharacters();
                }
                work->eventType = FLDEVENT_TYPE_CAMP_RESTORE_UNITS;
            }
        }
        break;
    case FLDEVENT_TYPE_CAMP_RESTORE_UNITS:
        if (K_Support_FieldHasPartyPanel() != 1 || h_permixefcIsPartyPanelReady(K_Field_Get()->partyPanelTask) != 0) {
            K_FldUnit_RestorePcUnits(1);
            K_FldUnit_ShowPcModels();
            if (K_Support_FieldHasPartyPanel() == 1) {
                K_Support_RefreshPartyPanel();
            }
            K_FldUnit_RestoreEcUnits();
            K_FldUnit_ShowEcModels();
            K_FldUnit_SetEnemyPopPaused(K_Field_Get()->reaperTask, 0);
            if (K_Scene_IsDarkHourField() == 1) {
                RwV2d mapPos = {32.0f, 251.0f};

                K_Field_Get()->mapTask = Y_Misc_CreateSmapDrawProcTask(fldEventTask, mapPos);
            }
            work->eventType = FLDEVENT_TYPE_CAMP_RESUME;
        }
        break;
    case FLDEVENT_TYPE_CAMP_RESUME:
        if (K_FldUnit_SetupPcUnits() != 0 && K_FldUnit_SetupAllEcUnits() != 0 && K_FldUnit_ArePcMarkerTasksDone() != 0 && K_FldUnit_AreEcMarkerTasksDone() != 0 &&
            (K_Field_Get()->mapTask == NULL || Y_Misc_IsSmapDrawReady() != 0)) {
            work->heroRes = (ResrcModelChar*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
            K_FldDungeon_SetTransWallCollisionTask(K_Field_Get()->transWallTask, gFldUnitsPc[0].resrc->collisCtlTask);
            kwlnTaskDisableFlags(K_Field_Get()->transWallTask, KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_HIERARCHY);
            K_FldCamera_SetPlayerResrcByTypeid(K_Field_Get()->cameraCtlTask, gFldUnitsPc[0].resrc->base.resTypeId);
            kwlnTaskDisableFlags(K_Field_Get()->cameraCtlTask, KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_HIERARCHY);
            K_FldUnit_SetPcShadowsPaused(0);
            if (K_Field_Get()->mapTask != NULL && K_Field_Get()->mapObjectsEnabled == 0) {
                Y_Misc_SetSmapDrawVisible(K_Field_Get()->mapTask, 1);
            }
            Y_TimeLimit_SetFrozen(0);
            Y_TimeLimit_SetPaused(0);
            K_Field_Get()->playerPadTask = K_VPad_CreateTask(K_Field_Get()->rootTask, gFldUnitsPc[0].resrc->collisCtlTask, gFldUnitsPc[0].mdl);
            K_FldEvent_SetInputLocked(K_Field_Get()->eventTask, 0);
            Y_StParts_SetEnemiesPaused(0);
            Y_Misc_SetFollowersPausedExcept(0, 0);
            K_Support_SetPeriodicDisabled(K_Field_Get()->supporterTask, 0);
            work->eventType = FLDEVENT_TYPE_IDLE;
        }
        break;
    case FLDEVENT_TYPE_CAMP_PORTAL_SCRIPT:
        kwlnTaskExists(work->objScrTask);
        break;
    case FLDEVENT_TYPE_HERO_DIED_FADE:
        if (H_Fade_IsFadeOutDone() != 0) {
            Y_TimeLimit_Stop();
            work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, gFldScrMemory, gFldScrSize, FLDSCR_DIED_IN_TARTAROS);
            work->eventType = FLDEVENT_TYPE_HERO_DIED_SCRIPT;
        }
        break;
    case FLDEVENT_TYPE_HERO_DIED_WAIT:
        if (sFldEventGameOverTimer < 0x5a) {
            Y_TimeLimit_Stop();
            sFldEventGameOverTimer = sFldEventGameOverTimer + 1;
        } else {
            work->objScrTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, gFldScrMemory, gFldScrSize, FLDSCR_DIED_IN_TARTAROS);
            work->eventType = FLDEVENT_TYPE_HERO_DIED_SCRIPT;
        }
        break;
    case FLDEVENT_TYPE_DESTROY:
        return KWLNTASK_STOP;
    }
    if (work->promptShown == 1) {
        RwV3d promptPos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
        promptPos.y += 200.0f;
        if (gFldUnitsPc[0].iconTask != NULL) {
            K_Support_ProjectFieldIcon(gFldUnitsPc[0].iconTask, &promptPos);
            K_Support_SetFieldIconVisible(gFldUnitsPc[0].iconTask, 1);
        }
    } else if (gFldUnitsPc[0].iconTask != NULL) {
        K_Support_SetFieldIconVisible(gFldUnitsPc[0].iconTask, 0);
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_001cd570
void K_FldEvent_DestroyFldEventTask(KwlnTask* fldEventTask)
{
    RwFree(fldEventTask->workData);
}

// FUN_001cd5a0. Create 'field event' and 'draw command' tasks
KwlnTask* K_FldEvent_CreateTasks(KwlnTask* fldRootTask)
{
    KwlnTask* fldEventTask;
    FldEvent* fldEvent;

    fldEvent = (FldEvent*)RwCalloc(1, sizeof(FldEvent), rwMEMHINTDUR_GLOBAL);
    if (fldEvent == NULL)
    {
        return NULL;
    }

    fldEventTask = kwlnTaskCreateWithAutoPriority(fldRootTask, KWLN_PRIO_GAME_ROOT_BASE, "field event", K_FldEvent_UpdateFldEventTask, K_FldEvent_DestroyFldEventTask, fldEvent);
    
    fldEvent->drawCmdTask = K_FldEvent_CreateDrawCmdTask(fldEventTask);

    return fldEventTask;
}

// FUN_001cd650
void K_FldEvent_SetInputLocked(KwlnTask* fldEventTask, u32 locked)
{
    if (fldEventTask != NULL)
    {
        ((FldEvent*)fldEventTask->workData)->inputLocked = locked;
    }
}

// FUN_001cd670
void K_FldEvent_SetInteractionLocked(KwlnTask* fldEventTask, u32 locked)
{
    if (fldEventTask != NULL)
    {
        ((FldEvent*)fldEventTask->workData)->interactionLocked = locked;
    }
}

// FUN_001cd690
void* K_FldEvent_UpdateDrawCmdTask(KwlnTask* drawCmdTask)
{
    frFontDrawText(0x140, 0xe0, 0.0f, -1, 0, 0, ((FldDrawCmd*)drawCmdTask->workData)->text, 0, 0);

    return KWLNTASK_CONTINUE;
}

// FUN_001cd6e0
void K_FldEvent_DestroyDrawCmdTask(KwlnTask* drawCmdTask)
{
    RwFree(drawCmdTask->workData);
}

// FUN_001cd710
KwlnTask* K_FldEvent_CreateDrawCmdTask(KwlnTask* fldEventTask)
{
    FldDrawCmd* drawCmd;

    drawCmd = (FldDrawCmd*)RwCalloc(1, sizeof(FldDrawCmd), rwMEMHINTDUR_GLOBAL);
    if (drawCmd == NULL)
    {
        return NULL;
    }

    return kwlnTaskCreateWithAutoPriority(fldEventTask, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "draw command", K_FldEvent_UpdateDrawCmdTask, K_FldEvent_DestroyDrawCmdTask, drawCmd);
}


// FUN_001cd790
void K_FldEvent_SetDrawCmdText(KwlnTask* task, const char* text)
{
    ((FldDrawCmd*)task->workData)->text = text;
}

 
 





/* Model resource list node: the successor link sits at 0x1f0 in this list. */
typedef struct FldModelNode
{
    u16 resTypeId;      /* 0x000 */
    u8 pad_002[0x1ee];
    struct FldModelNode* next;  /* 0x1f0 */
} FldModelNode;

// FUN_001CD7A0
void K_FldEvent_ClearFieldGlobals(void)
{
    memset(gFldUnitsPcMdl, 0, sizeof(gFldUnitsPcMdl));
    memset(gFldUnitsPc, 0, sizeof(gFldUnitsPc));
    memset(gFldUnitsEc, 0, sizeof(gFldUnitsEc));
    gFldUnitsEcCount = 0;
    memset(&gFldDungeonTeleport, 0, sizeof(gFldDungeonTeleport));
    memset(gFldObjects, 0, 0x2700);
    gFldObjectCount = 0;
    gFldScriptObject = NULL;
    memset(gFldDungeonRcRes, 0, 0x40);
    gDungeonTpMdl = 0;
    memset(&gFldEventUnitGrid, 0, sizeof(gFldEventUnitGrid));
}

/* Removing this loses K_FldUnit_ResetPcModelSlots (MATCH nd0 -> MISMATCH nd82) - measured W161. */


// Retail offsets 0x21c-0x464 expand the scenario dispatch; offsets 0x684-0xedc re-fetch each PC model cache field per case.
// The remaining register coloring/layout differences are intentionally NONMATCHING.
// Measured opt_loop_invariants on: nd2603 -> 2599, object 3784/3808; retained (under window).
// Measured opt_propagation off: nd2599 -> 2592, object 3800/3808; stacked opt_loop_invariants on + opt_propagation off: nd2599 -> 2592, object 3800/3808; retained (under window).
#pragma opt_propagation on
#pragma opt_loop_invariants off




/* Removing this worsens K_FldUnit_SetupPcUnits (nd2894 -> nd3129) - measured W161. */










// Measured opt_common_subs off: nd506 -> 418, object 812/816; retained (under window).
#pragma opt_common_subs reset




/* Removing this worsens K_FldUnit_PickEnemySpawnMarker (nd485 -> nd512) - measured W161. */


// Measured opt_loop_invariants on: nd491 -> 418, object 804/864; retained (under window).


/* Removing this worsens K_FldUnit_RestoreEcUnits (nd448 -> nd516) - measured W161. */













/* Removing this worsens K_FldObject_PickSpawnMarker (nd502 -> nd511) - measured W161. */

// Measured opt_dead_assignments off: nd1517 -> 1499, object 2116/2192; retained (under window).

// Measured opt_lifetimes on: nd425 -> 424, object 1024/1056; stacked opt_loop_invariants on + opt_lifetimes on: nd425 -> 424, object 1024/1056; retained (under window).
/* Removing this worsens func_001d32a0 (nd588 -> nd637) - measured W161. */
















// Address-expression probe floor: retained nd7 form; typed byte/base-local and postTask shapes measured worse (nd23, nd62-64, nd171). Residuals are offsets 164/168 (task load/branch register) and 196/200 (clear-address addu/reload versus retail base addu/addiu).
#pragma opt_propagation reset
#pragma opt_loop_invariants reset
