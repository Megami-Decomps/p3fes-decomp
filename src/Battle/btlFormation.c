#include "Battle/btlFormation.h"
#include "Battle/btlEffect.h"
#include "rw/std/stdlib.h"
#include "Battle/btlTargetGeometry.h"
#include "Battle/btlPacketCreators.h"
#include "include_asm.h"
#include "Battle/btlAction.h"
#include "Battle/btlFade.h"
#include "Battle/btlUnit.h"
#include "Battle/battle.h"
#include "Battle/btlVoice.h"
#include "Battle/btlTarget.h"
#include "Battle/btlBossElizabeth.h"
#include "Main/g_data.h"
#include "Battle/btlBoss.h"
#include "Graphics/Model/mdlManager.h"
#include "Battle/btlFormationTwinTypes.h"
#include "Main/Battle/Data/datCalc.h"
#include "Battle/btlFormationState.h"
#include "Graphics/Model/mdlEffect.h"
#include "effect_vu0_internal.h"
#include "Graphics/Effect/effMisc.h"
#include "Yajima/y_timeLimit.h"
#include "Battle/btlEfficacy.h"
#include "Script/scrScriptProcess.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Battle/btlPacket.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "GameIds/hitIds.h"

/* The genus gatherer and the VU placement transform share this work area. */



extern u32 btlFormation002b8c00(void* work);
extern u32 btlFormation002b8dc0(void* work);


typedef u8 bool;
typedef u16 undefined2;
typedef u64 undefined8;
typedef void undefined;
typedef struct FormationLoadWork {
  BtlFormationState* state;
  HCdvd* request;
  char* source;
  u16 flags;
  u16 padding;
} FormationLoadWork;
/* 40 bytes. Work of packet 0x302: keeps a unit's formation effect alive for a duration */
typedef struct BtlFormationHoldWork {
  BtlFormationState* formation;   // 0x00
  BtlUnit* unit;   // 0x04
  s32 duration;    // 0x08
  u8 pad_0c[4];
  u64 waitUID;     // 0x10
  BtlEffectNode* effect;     // 0x18
  u32 elapsed;     // 0x1c
  u16 flags;       // 0x20
} BtlFormationHoldWork;
typedef struct BtlFormationWork {
  BtlFormationState* state;
  BtlFormationList* list;
  u32 flags;               // 0x08. The `flags` argument of the creator (btlFormationCreateWork): see BtlFormationWorkFlag
  u32 counter;             // 0x0c. Frames the packet has stepped
  s32 packedColor;            // 0x10. Packed colour (-1 opaque white); a zero alpha byte hides the effect
  u8 random;
  u8 padding15[3];
  BtlUnit* source;
  BtlUnit* target;
  RwV3d offset;            // 0x20. Anchor sphere centre
  f32 height;              // 0x2c. Height of the effect's source unit (or of its actor geometry), copied by btlFormationUpdateEntryEffects
  f32 radius;              // 0x30. Sphere radius of the source unit (or of its actor geometry)
  RwV3d position;          // 0x34
  RtQuat rotation;         // 0x40
  f32 scale;               // 0x50
  u16 count;
  u16 padding56;
  struct MdlEffectRoot** items;
} BtlFormationWork;
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
extern const char* datGetItemName(s16 id, s16 rank);
typedef struct FormationUpdateResult {
  u32 flags;
  s32 state;
  u16 value0;
  u16 value1;
  u16 value2;
  u16 value3;
  u32 value4;
} FormationUpdateResult;
extern void mdlDraw(Model* mdl);
extern char* strcpy(char* destination, const char* source);
extern u32 strlen(const char* string);
extern RwMatrix gBtlFormationDrawMatrix;
extern void btlFormationUnloadState(BtlFormationState* state);
extern u32 btlFormationIsLoaded(BtlFormationState* state);
extern u32 btlFormationGetSideLifetime(BtlFormationState* state, u16 side);
u32 btlFormationGetBlockDuration(BtlFormationState* formation, u32 index);
void btlFormationInitNamedPacket(void* workData);
extern u32 btlFormationIsDurationElapsed(void* workData);
void btlFormationInitSelfEffectPacket(void* workData);
extern u32 btlFormationUpdateSelfEffectPacket(void* workData);
void btlFormationDestroySelfEffectPacket(void* workData);
#include "Battle/btlCamera.h"
#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Data/datUnit.h"
#include "Graphics/primitive.h"
#include "libm.h"
#include "h_cdvd.h"
#include "h_pad.h"
#include "temporary.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
typedef struct Local128 { u32 w[4]; } Local128;
typedef struct LocalCameraPacket {
  Local128 flag80;
  Local128 flag20;
  Local128 flag8;
  Local128 flag2;
  Local128 flag1;
  f32 f100;
  f32 f104;
  f32 f108;
  f32 f10c;
  f32 f110;
  f32 f114;
  f32 f118;
  f32 f11c;
  RwV3d center;
} LocalCameraPacket;
extern s16 btlUnitGetCurrentAnimId(BtlUnit* unit);
extern s16 btlUnitGetAnimFrame(BtlUnit* unit);
typedef struct F32Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} F32Vec4;
extern void btlCameraInitStateSkillExecPc(BtlCamera* camera);
typedef struct BtlCameraQuatBlend
{
    RtQuat first;
    RtQuat second;
    f32 scalar;
    s32 flag;
} BtlCameraQuatBlend;
typedef struct BtlCameraTargetingWork
{
    BtlCameraKeyFrame first;
    RwV3d secondPos;
    RtQuat secondRot;
    u8 pad_38[8];
    RwMatrix matrix;
    u8 pad_7c[4];
    u8 pad_80[4];
    struct
    {
        u64 xy;
        f32 y;
        f32 z;
    } targetPos;
    f32 horiz[2];
    RwV3d candidate;
    u8 pad_9c[4];
    RwV3d sidePoint;
    u8 pad_ac[4];
    RwV3d diff;
    u8 pad_bc[4];
    RwV3d direction;
    u8 pad_cc[4];
    RwV3d desired;
    u8 pad_dc[4];
    RwV3d generated;
    u8 pad_ec[4];
    RwV3d sphereCenter;
    f32 radius;
} BtlCameraTargetingWork;
typedef u16 undefined2;
typedef u64 undefined8;
typedef void undefined;
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
void btlFormationInitPlacePersonaPacket(void* workData);
void btlFormationDestroyPlacePersonaPacket(void* packetWork);
extern BtlFormationEntry gBtlFormationEntries[];

/* The formation row of an entry index; the index is unsigned wherever it comes from (the s16 selection is converted at the call). */
static inline const BtlFormationEntry* btlFormationEntryAt(u32 index)
{
    return &gBtlFormationEntries[index];
}

typedef struct BtlCameraPoseLocal {
  RwV3d pos;
  RtQuat rot;
} BtlCameraPoseLocal;
#undef sp40
#undef sp44
#undef sp48
#undef sp4C
#undef sp50
#undef sp54
#undef sp58
#undef sp5C
#undef sp60
#undef sp64
#undef sp68
#undef sp80
#undef spC8
#undef spCC
#undef spD0
#undef spD4
#undef spD8
#undef spE0
#undef spE4
#undef spE8
#undef spF0
#undef spF4
#undef spF8
#undef sp100
#undef sp104
#undef sp108
#undef sp110
#undef sp114
#undef sp118
typedef struct B64CameraScratch {
  RwV3d firstOut;
  RwV3d secondOut;
  u8 pad_18[8];
  RwV3d rotatedFirst;
  RwV3d rotatedSecond;
  u8 pad_38[8];
  RtQuat rotation;
  RwMatrix matrix;
  RwV3d firstPos;
  u8 firstResult[16];
  RwV3d secondPos;
  u8 secondResult[24];
  RwV3d relativeSecond;
  u8 pad_dc[4];
  RwV3d relativeFirst;
  u8 pad_ec[4];
  u64 matrixLow;
  f32 matrixHigh;
  u8 pad_fc[4];
  RwV3d firstVector;
  u8 pad_10c[4];
  RwV3d secondVector;
  u8 pad_11c[4];
  RwV3d sphereBase;
  u8 pad_12c[4];
  RwV3d sphereVector;
  u8 pad_13c[4];
} B64CameraScratch;
#define BTLCAMERA_GHIDRA_PAIR
typedef u8 u8;
typedef u8 byte;
typedef unsigned short ushort;
typedef struct BtlCameraC920Pose
{
    RwV3d pos;
    RtQuat rot;
} BtlCameraC920Pose;
typedef struct BtlCameraC920Pair
{
    f32 first;
    f32 second;
} BtlCameraC920Pair;
typedef struct BtlCameraC920Work
{
    BtlCameraC920Pose cameraPose;
    BtlCameraC920Pose desiredPose;
    RwV3d sourceCenter;
    RwV3d targetCenter;
    RwV3d direction;
    RwV3d firstPoint;
    RwV3d secondPoint;
    RwV3d basePoint;
    BtlCameraC920Pair cameraHorizontal;
    BtlCameraC920Pair projectionFrom;
    BtlCameraC920Pair projectionTo;
    BtlCameraC920Pair projectionOutput;
    f32 f2;
    f32 f7;
    f32 f8;
    f32 f9;
    f32 f11;
    f32 f12;
    f32 f13;
    f32 projectionDistance;
    f32 step;
} BtlCameraC920Work;
typedef struct BtlCameraFramingPoseLocal {
  RwV3d pos;
  RtQuat rot;
} BtlCameraFramingPoseLocal;
typedef struct BtlCameraFramingWork {
  f32 fStack_140;
  f32 fStack_13c;
  f32 fStack_138;
  f32 fStack_134;
  f32 fStack_130;
  f32 fStack_12c;
  f32 fStack_128;
  f32 fStack_124;
  f32 fStack_120;
  int iStack_11c;
  f32 fStack_110;
  f32 fStack_10c;
  f32 fStack_108;
  Local128 auStack_104;
  f32 fStack_f4;
  f32 fStack_f0;
  f32 fStack_ec;
  struct {
    Local128 quat;
    f32 aux0;
    f32 aux1;
  } auStack_e8;
  BtlCameraFramingPoseLocal auStack_d0;
  f32 fStack_b4;
  f32 fStack_b0;
  f32 fStack_ac;
  f32 fStack_a8;
  f32 fStack_a4;
  f32 fStack_a0;
  f32 fStack_9c;
  f32 fStack_90;
  f32 fStack_8c;
  f32 fStack_88;
  f32 fStack_80;
  f32 fStack_7c;
  f32 fStack_78;
  f32 fStack_70;
  f32 fStack_6c;
  f32 fStack_68;
  f32 fStack_64;
  f32 fStack_60;
  f32 fStack_58;
  f32 fStack_54;
  f32 fStack_50;
  f32 fStack_48;
  f32 fStack_44;
  f32 fStack_40;
  f32 fStack_38;
  f32 fStack_34;
  f32 fStack_30;
  f32 fStack_28;
  f32 fStack_24;
  f32 fStack_20;
  f32 fStack_18;
  f32 fStack_14;
  f32 fStack_10;
  f32 auStack_8;
  f32 fStack_4;
} BtlCameraFramingWork;


/* btlFormationCountEnemySizes, btlFormationFindEntryIndex and btlFormationSetSlotOccupancy (0x2b6de0..0x2b7060) are standalone functions of this unit: MWCC inlines only definitions of its
   own translation unit, and retail expands btlFormationSetSlotOccupancy into btlFormationPlaceUnits (twice) and btlFormationPlaceNewUnit, btlFormationFindEntryIndex into btlFormationSelectEnemyEntry, while
   btlUnit.c still calls btlFormationSetSlotOccupancy and btlFormationPlaceUnits calls btlFormationFindEntryIndex (tu_pools shows no boundary between 0x2b6de0 and 0x2b7060). */
// FUN_002B6DE0
void btlFormationCountEnemySizes(u16* counts)
{
    BtlUnit* unit;
    f32 radius;
    f32 height;

    memset(counts, 0, 8);
    for (unit = gBtl->unitLists[UNIT_GENUS_EC].tail; unit != NULL; unit = unit->prev)
    {
        if (datCalcIsDead(unit->datUnit, 0) != 0)
        {
            continue;
        }
        radius = unit->sphereRadius * unit->scale;
        height = unit->height * unit->scale;
        if (height <= 200.0f)
        {
            if (radius <= 75.0f)
            {
                counts[0] = counts[0] + 1;
            }
            else if (radius <= 125.0f)
            {
                counts[1] = counts[1] + 1;
            }
            else if (radius <= 200.0f)
            {
                counts[2] = counts[2] + 1;
            }
        }
        else if (height <= 300.0f)
        {
            if (radius <= 125.0f)
            {
                counts[1] = counts[1] + 1;
            }
            else if (radius <= 200.0f)
            {
                counts[2] = counts[2] + 1;
            }
        }
        else
        {
            counts[2] = counts[2] + 1;
        }
        counts[3] = counts[3] + 1;
    }
}

/* measured: the standalone row search needs opt_loop_invariants on (the table base is hoisted: 27 -> 0 differing words). Not auto-inlined: with
   auto_inline on it is expanded in btlFormationPlaceUnits too (57 edit instructions there; retail calls it), and no pragma separates the two callers
   (inline_max_total_size, inline_depth, a statement-scoped dont_inline and inline_max_auto_size all measured flat or all-or-nothing). */
#pragma push
#pragma opt_loop_invariants on
// FUN_002B6F70
u16 btlFormationFindEntryIndex(u16* counts)
{
    u16 index;

    for (index = 0; index < 0x18U; index++)
    {
        const BtlFormationEntry* entry = btlFormationEntryAt(index);

        if (counts[0] > entry->minimums[0]) continue;
        if (counts[1] > entry->minimums[1]) continue;
        if (counts[2] > entry->minimums[2]) continue;
        return index;
    }
    return 0x17;
}
#pragma opt_loop_invariants reset
#pragma pop

/* measured: auto_inline on makes retail's expansion of the occupancy store in btlFormationPlaceUnits (twice) and btlFormationPlaceNewUnit (hand-expanded switches
   before); the standalone body stays for btlUnit.c. */
#pragma push
#pragma auto_inline on
// FUN_002B7000
void btlFormationSetSlotOccupancy(BtlUnit* unit, u16 slot, s32 value)
{
    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
        gBtl->formationOccupancy[slot] = value;
        break;
    case UNIT_GENUS_EC:
    {
        s32* sideB = &gBtl->formationOccupancy[4];
        sideB[slot] = value;
        break;
    }
    }
}
#pragma pop

/* Finds the first formation row whose minimums the party's three counters do not exceed. The early return and the fall-back index merge in one register, as the expanded helper does in retail. */
static inline u16 btlFormationFindEntryIndexInline(const u16* vals)
{
    u16 index;

    for (index = 0; index < 0x18U; index++)
    {
        const BtlFormationEntry* entry = btlFormationEntryAt(index);

        if (vals[0] > entry->minimums[0]) continue;
        if (vals[1] > entry->minimums[1]) continue;
        if (vals[2] > entry->minimums[2]) continue;
        return index;
    }
    return 0x17;
}

/* measured: btlFormationSelectEnemyEntry nd 81 -> 0 with opt_loop_invariants on (the helper's table base and counters are hoisted out of the search loop) */
// FUN_002B7060
#pragma opt_loop_invariants on
s16 btlFormationSelectEnemyEntry(void)
{
    u16 vals[4];
    char buf[264];

    if (btlBossPlaceUnits() == 1) {
        return -1;
    }
    btlFormationCountEnemySizes(vals);
    if (((3 < vals[2]) || ((vals[2] == 3 && ((0 < vals[1] || (0 < vals[0])))))) ||
        ((vals[2] == 2 && ((1 < vals[1] || (2 < vals[0])))))) {
        sprintf(buf,"FORM:%X[L:%d M:%d S:%d]\n",gBtl->startInfo.enmUnits->encountId,vals[2]
                     ,vals[1],vals[0]);
        K_AbortStub(buf,"btlFormation.c",0x16e);
    }
    return btlFormationFindEntryIndexInline(vals);
}

#pragma opt_loop_invariants reset


#pragma push
#pragma opt_loop_invariants on
/* Places all units for the battle: boss encounters use btlBossPlaceUnits, otherwise the enemy sizes are counted
 * (large/medium/small) and a formation entry is chosen (printing a FORM: debug line when the combination is too big)
 * and every unit is put on its slot. */
// FUN_002B71E0
void btlFormationPlaceUnits(void)
{
    u16 chosen;
    const BtlFormationSlot* target;
    RwV3d position;
    RwV3d partyCenter;
    RwV3d cameraCenter;
    BtlUnit* unit;
    BtlUnit* enemy;
    BtlUnit* looker;
    f32 scale;
    u16 nextSlot;
    u16 vals[4];
    f32 radiusX;
    const BtlFormationEntry* entry;
    s16 entryIndex;
    f32 radiusZ;
    s32 taken[5];
    f32 slotX;
    u16 slotId;
    f32 bestX;
    f32 slotZ;
    f32 bestZ;
    u16 slot;
    RtQuat rotation;
    char buf[256];

    position.y = 0.0f;
    gBtl->formSelected = -1;
    if (btlBossPlaceUnits() == 1) {
        entryIndex = -1;
    } else {
        btlFormationCountEnemySizes(vals);
        if (((3 < vals[2]) || ((vals[2] == 3 && ((0 < vals[1] || (0 < vals[0])))))) ||
            ((vals[2] == 2 && ((1 < vals[1] || (2 < vals[0])))))) {
            sprintf(buf, "FORM:%X[L:%d M:%d S:%d]\n", gBtl->startInfo.enmUnits->encountId, vals[2], vals[1], vals[0]);
            K_AbortStub(buf, "btlFormation.c", 0x16e);
        }
        entryIndex = btlFormationFindEntryIndex(vals);
    }
    if (entryIndex == -1) {
        return;
    }
    memset(gBtl->formationOccupancy, 0, sizeof(gBtl->formationOccupancy));
    nextSlot = 1;
    unit = gBtl->unitLists[UNIT_GENUS_PC].head;
    entry = btlFormationEntryAt(entryIndex);
    for (; unit != NULL; unit = unit->next) {
        if (gBtl->actionList.head->unit == unit) {
            slotId = 0;
        } else {
            while (entry->slots[nextSlot].present == 0 && nextSlot < 4) {
                nextSlot++;
            }
            slotId = nextSlot;
            nextSlot++;
        }
        chosen = slotId;
        target = &entry->slots[chosen];
        position.x = target->x;
        position.z = target->z;
        btlTargetPositionToCell(&unit->cellX, &unit->cellZ, &position);
        position.x = unit->cellX * 25 - 0x6d6;
        position.z = unit->cellZ * 25 - 0x6d6;
        btlUnitSetPos(unit, &position);
        btlFormationSetSlotOccupancy(unit, chosen, 1);
        unit->formationSlot = slotId;
    }
    enemy = gBtl->unitLists[UNIT_GENUS_EC].head;
    memset(taken, 0, sizeof(taken));
    for (; enemy != NULL; enemy = enemy->next) {
        if (datCalcIsDead(enemy->datUnit, 0) == 0) {
            chosen = 5;
            bestX = 100000000;
            bestZ = bestX;
            scale = enemy->scale;
            radiusX = enemy->sphereRadius * scale;
            radiusZ = enemy->height * scale;
            for (slot = 0; slot < 5; slot++) {
                if (taken[slot] != 1) {
                    if ((entry->slots + 4)[slot].present != 0) {
                        slotX = (entry->slots + 4)[slot].spaceX - radiusX;
                        slotZ = (entry->slots + 4)[slot].spaceZ - radiusZ;
                        if (slotX < bestX || slotZ < bestZ) {
                            bestX = slotX;
                            bestZ = slotZ;
                            chosen = slot;
                        }
                    }
                }
            }
            taken[chosen] = 1;
            position.x = (entry->slots + 4)[chosen].x;
            position.z = (entry->slots + 4)[chosen].z;
            btlTargetPositionToCell(&enemy->cellX, &enemy->cellZ, &position);
            position.x = enemy->cellX * 25 - 0x6d6;
            position.z = enemy->cellZ * 25 - 0x6d6;
            btlUnitSetPos(enemy, &position);
            btlFormationSetSlotOccupancy(enemy, chosen, 1);
            enemy->formationSlot = chosen;
        }
    }
    btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 1, &cameraCenter, NULL, NULL, 1);
    btlUnitGetSphereWorldCenter(gBtl->actionList.head->unit, &partyCenter);
    for (looker = gBtl->unitLists[UNIT_GENUS_PC].tail; looker != NULL; looker = looker->prev) {
        btlUnitGetSphereWorldCenter(looker, &position);
        btlTargetBlendVectors(&rotation, &position, &cameraCenter);
        btlUnitSetRot(looker, &rotation);
    }
    for (looker = gBtl->unitLists[UNIT_GENUS_EC].tail; looker != NULL; looker = looker->prev) {
        btlUnitGetSphereWorldCenter(looker, &position);
        btlTargetBlendVectors(&rotation, &position, &partyCenter);
        btlUnitSetRot(looker, &rotation);
    }
    gBtl->formSelected = entryIndex;
    gBtl->aliveEnemyCountAtPlacement = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
}
#pragma pop







/* Retail formation reference recovery, retained NONMATCHING until codegen cleanup. */


#ifndef CONCAT44
#endif


/* Target forward declarations. */
// Typed alias for callers that consume the helper's full 16-bit result.
// The caller passes two 32-bit resource identifiers.

/* Measured nd 119 -> 0 in the 540-byte retail window: inlined occupancy test
 * and loop invariants keep the selected entry base across the slot scan. */
#pragma push
#pragma opt_loop_invariants on
static inline s32 btlFormationGetOccupancy(const Battle* battle, u8 genus, u16 slot)
{
    s32 occupied;

    // The caller enters with a supported genus. Both sides share the middle slot.
    switch (genus) {
    case UNIT_GENUS_PC:
        occupied = battle->formationOccupancy[slot];
        break;
    case UNIT_GENUS_EC: {
        const s32* sideB = &battle->formationOccupancy[4];
        occupied = sideB[slot];
        break;
    }
    }
    return occupied;
}

// FUN_002B77C0
void btlFormationPlaceNewUnit(BtlUnit* unit)
{
    if (unit->formationSlot < 0) {
        Battle* battle = gBtl;
        u16 entryIndex = battle->formSelected;
        u8 genus = unit->genus;
        switch (genus) {
        case UNIT_GENUS_PC: {
            RwV3d position;
            RwV3d target;
            RtQuat facing;
            u16 slot = 0;
            const BtlFormationEntry* entry = btlFormationEntryAt(entryIndex);
            while ((entry->slots[slot].present == 0 ||
                    btlFormationGetOccupancy(battle, genus, slot) == 1) && slot < 4) {
                slot++;
            }
            // Retail stores only X and Z (002b78e0/002b78f8); Y is still
            // uninitialized when btlUnitSetPos reads the vector at 002b7918.
            position.x = gBtlFormationEntries[entryIndex].slots[slot].x;
            position.z = gBtlFormationEntries[entryIndex].slots[slot].z;
            btlTargetPositionToCell(&unit->cellX, &unit->cellZ, &position);
            btlUnitSetPos(unit, &position);
            btlFormationSetSlotOccupancy(unit, slot, 1);
            unit->formationSlot = slot;
            btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 1, &target, NULL, NULL, 1);
            btlUnitGetSphereWorldCenter(unit, &position);
            btlTargetBlendVectors(&facing, &position, &target);
            btlUnitSetRot(unit, &facing);
            break;
        }
        case UNIT_GENUS_EC:
            break;
        }
    }
}
#pragma pop




/* Update of the formation move packet: shifts the units along the horizontal direction from the target's geometry-9 point (facing the
 * source) to the source, scaled by the signed reach `distance - center[2] * scale` of the target's geometry 9. Work flag bit 0 moves the
 * source (and its Persona), bit 1 the target; with both set the two shift by the same vector, which keeps their separation. A zero
 * direction ends the packet at once. The shift is not necessarily an approach: its sign follows the reach. */
// FUN_002b79e0
u32 btlFormationUpdateMovePacket(void* workData)
{
    BtlFormationMoveWork* work = workData;
  BtlUnit* source;
  BtlUnit* target;
  const BtlActorGeometry* bounds;
  f32 reach;
  RwV3d diff;
  RwV3d pos;
  RwV3d out;
  source = work->source;
  target = work->target;
  btlUnitGetGeometry9CenterTowardTarget(target,source,&out);
  diff.x = source->pos.x - out.x;
  diff.y = 0.0f;
  diff.z = source->pos.z - out.z;
  RwV3dNormalize(&diff,&diff);
  if ((diff.x == 0.0f) && (diff.z == 0.0f)) {
    return 1;
  }
  {
    bounds = btlUnitGetActorGeometry(target,9);
    reach = work->distance - (f32)bounds->center[2] * target->scale;
    diff.x = diff.x * reach;
    diff.y = diff.y * reach;
    diff.z = diff.z * reach;
    if ((work->flags & 1) != 0) {
      pos.x = source->pos.x + diff.x;
      pos.y = source->pos.y + diff.y;
      pos.z = source->pos.z + diff.z;
      btlUnitSetPos(source,&pos);
      source = source->personaUnit;
      if (source != NULL) {
        pos.x = source->pos.x + diff.x;
        pos.y = source->pos.y + diff.y;
        pos.z = source->pos.z + diff.z;
        btlUnitSetPos(source,&pos);
      }
    }
    if ((work->flags & 2) != 0) {
      pos.x = target->pos.x + diff.x;
      pos.y = target->pos.y + diff.y;
      pos.z = target->pos.z + diff.z;
      btlUnitSetPos(target,&pos);
    }
  }
  return 1;
}

// FUN_002b7bd0
BtlPacket* btlFormationCreateMovePacket(BtlUnit* source, BtlUnit* target, f32 distance, u16 flags)
{
    BtlFormationMoveWork* work;
    BtlPacket* packet;

    packet = btlPacketCreate(BTLFORMATION_PACKET_MOVE, 0x10);
    packet->updateFunc = btlFormationUpdateMovePacket;
    work = packet->workData;
    work->source = source;
    work->target = target;
    work->distance = distance;
    work->flags = flags;
    return packet;
}

/* Work of packet 0xb01 (0xc bytes): places the actor and rotates the targets of an action. */
typedef struct BtlFormationStepWork
{
    BtlAction* action;   // 0x00
    u32 adjustSingleTargetActorSpacing;       // 0x04
    u32 rotateTargets;   // 0x08
} BtlFormationStepWork;

extern u16 btlTargetGetGenusMask(BtlTarget* target);

/* measured: btlFormationUpdateStepPacket edit instructions 19 -> 11 with opt_propagation off (the 300.0f minimum distance of the
 * group-side placement stays in a float register across the normalise call, as in retail). */
#pragma push
#pragma opt_propagation off
// FUN_002b7c50
u32 btlFormationUpdateStepPacket(void* workData)
{
    BtlFormationStepWork* work = workData;
    RwV3d unitCenter;
    RwV3d facingCenter;
    RwV3d farthestCenter;
    RwV3d direction;
    RwV3d position;
    RwV3d delta;
    RwV3d targetCenter;
    RwV3d nearestPoint;
    RwV2d segmentStart;
    RwV2d offset;
    RwV2d segmentEnd;
    RwV2d projected;
    RtQuat rotation;
    BtlAction* action;
    BtlAction* targetAction;
    BtlAction** slot;
    BtlUnit* unit;
    BtlUnit* targetUnit;
    BtlUnit* persona;
    BtlUnit* enemyUnit;
    BtlUnit* partyUnit;
    BtlUnit* sideUnit;
    u16 specificId;
    u32 shouldMove;
    f32 distance;
    f32 initialGap;
    f32 actorRadius;
    f32 extraDistance;
    f32 length;
    f32 bestLength;
    f32 radius;
    f32 farthestLength;
    f32 targetRadius;
    f32 minDistance;
    f32 margin;
    f32 personaRadius;
    f32 scale;
    s32 category;
    s32 first;
    s32 moved;
    u32 unitIndex;
    u16 i;

    action = work->action;
    specificId = action->target.specificId;
    switch (action->unit->genus)
    {
        case UNIT_GENUS_PC:
            btlSkillIsPhysical(specificId);
            if (btlActionUsesSingleTargetKind(action) == 1)
            {
                if (action == action->target.targetedActions[0])
                {
                    return 1;
                }
                unit = action->unit;
                targetUnit = action->target.targetedActions[0]->unit;
                persona = unit->personaUnit;
                if (btlBossIsDistinctSameGenusNonEnemyPair(unit, targetUnit) != 0)
                {
                    gBtl->flags |= BTL_FLAG_RESET_PENDING;
                    gBtl->pendingResetFlags |= (BTL_RESET_FORMATION | BTL_RESET_CAMERA | BTL_RESET_CROSSFADE);
                }
                btlUnitGetSphereWorldCenter(unit, &unitCenter);
                btlUnitGetSphereCenterTowardTarget(targetUnit, unit, &facingCenter);
                facingCenter.y = unit->pos.y;
                unitCenter.y = unit->pos.y;
                if (work->rotateTargets == 1 && targetUnit != unit && btlBossFlagPairOk(unit, targetUnit) != 0)
                {
                    if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0)
                    {
                        btlUnitGetSphereWorldCenter(targetUnit, &targetCenter);
                        btlTargetBlendVectors(&rotation, &targetCenter, &unitCenter);
                        position.x = targetUnit->sphereCenter.x * targetUnit->scale;
                        position.y = targetUnit->sphereCenter.y * targetUnit->scale;
                        position.z = targetUnit->sphereCenter.z * targetUnit->scale;
                        RtQuatTransformVectors(&direction, &position, 1, &rotation);
                        position.x = targetCenter.x - direction.x;
                        position.y = targetCenter.y - direction.y;
                        position.z = targetCenter.z - direction.z;
                        targetCenter.y = targetUnit->pos.y;
                        position.y = targetUnit->pos.y;
                        btlUnitSetPos(targetUnit, &position);
                        btlTargetBlendVectors(&rotation, &position, &unit->pos);
                        btlUnitSetRot(targetUnit, &rotation);
                        facingCenter = targetCenter;
                    }
                    else
                    {
                        btlTargetBlendVectors(&rotation, &facingCenter, &unitCenter);
                        btlUnitSetRot(targetUnit, &rotation);
                    }
                    btlUnitStopRotating(targetUnit);
                    btlUnitDisableLookAt(targetUnit);
                }
                if (work->adjustSingleTargetActorSpacing == 1)
                {
                    direction.x = unitCenter.x - facingCenter.x;
                    direction.z = unitCenter.z - facingCenter.z;
                    direction.y = 0.0f;
                    distance = RwV3dNormalize(&direction, &direction);
                    actorRadius = unit->sphereRadius * unit->scale;
                    extraDistance = 0.0f;
                    if (persona != NULL)
                    {
                        // Retail reads shouldMove unassigned (002b8200) when the actor has no persona.
                        shouldMove = btlSkillAllowsPersonaApproach(persona, specificId, 1);
                        category = (s16)btlSkillGetPersonaAnimAndPlacementKind(persona, unit, specificId, 1);
                        initialGap = distance - unit->sphereRadius * unit->scale;
                        if (shouldMove == 0)
                        {
                            switch ((s16)btlSkillGetPersonaAnimAndPlacementKind(persona, unit, specificId, 1))
                            {
                                case 0:
                                case 2:
                                    btlUnitComputePlacement(persona, unit, targetUnit, category, &position, NULL, 0);
                                    break;
                                case 1:
                                case 3:
                                    btlUnitComputePlacement(persona, unit, targetUnit, category, &position, NULL, 1);
                                    break;
                            }
                        }
                        else
                        {
                            btlUnitComputePlacement(persona, unit, targetUnit, category, &position, NULL, 2);
                        }
                        direction.x = position.x - facingCenter.x;
                        direction.z = position.z - facingCenter.z;
                        direction.y = 0.0f;
                        length = RwV3dNormalize(&direction, &direction);
                        scale = persona->scale;
                        personaRadius = persona->sphereRadius * scale;
                        margin = length - personaRadius;
                        if (shouldMove == 0)
                        {
                            if (!(initialGap + unit->sphereRadius * unit->scale >= margin + personaRadius))
                            {
                                distance = initialGap;
                            }
                            else
                            {
                                distance = margin;
                                actorRadius = personaRadius;
                                delta.x = unitCenter.x - position.x;
                                delta.y = unitCenter.y - position.y;
                                delta.z = unitCenter.z - position.z;
                                delta.y = 0.0f;
                                extraDistance = RwV3dNormalize(&delta, &delta);
                            }
                        }
                        else
                        {
                            actorRadius = personaRadius;
                            btlUnitComputePlacement(persona, unit, NULL, -1, &position, NULL, 0);
                            position.x = unitCenter.x;
                            position.y = unitCenter.y;
                            delta.x = unitCenter.x - position.x;
                            delta.y = unitCenter.y - position.y;
                            delta.z = position.z - unitCenter.z;
                            extraDistance = RwV3dLength(&delta);
                            if (extraDistance + (margin + personaRadius) <= initialGap)
                            {
                                distance = initialGap;
                                extraDistance = 0.0f;
                            }
                            else
                            {
                                distance = margin;
                            }
                        }
                    }
                    scale = targetUnit->scale;
                    targetRadius = targetUnit->sphereRadius * scale;
                    distance = distance - targetRadius;
                    if (distance < 300.0f)
                    {
                        distance = 300.0f;
                        shouldMove = 1;
                    }
                    if (shouldMove != 0)
                    {
                        scale = distance + actorRadius;
                        scale = scale + targetRadius;
                        scale = scale + extraDistance;
                        direction.x = direction.x * scale;
                        direction.y = direction.y * scale;
                        direction.z = direction.z * scale;
                        position.x = facingCenter.x + direction.x;
                        position.y = facingCenter.y + direction.y;
                        position.z = facingCenter.z + direction.z;
                        btlUnitSetPos(unit, &position);
                    }
                }
            }
            else if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0)
            {
                unit = action->unit;
                if (work->rotateTargets == 1)
                {
                    for (i = 0; i < action->target.targetedCount; i++)
                    {
                        slot = &action->target.targetedActions[i];
                        targetAction = *slot;
                        if ((targetAction->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 && targetAction != action)
                        {
                            btlTargetBlendVectors(&rotation, &targetAction->unit->pos, &unit->pos);
                            btlUnitSetRot(targetAction->unit, &rotation);
                            btlUnitStopRotating(targetAction->unit);
                            btlUnitDisableLookAt(targetAction->unit);
                        }
                    }
                }
                btlUnitGetSphereWorldCenter(unit, &unitCenter);
                btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 0, &facingCenter, NULL, NULL, 1);
                facingCenter.y = unit->pos.y;
                unitCenter.y = unit->pos.y;
                nearestPoint = facingCenter;
                bestLength = 0.0f;
                first = 1;
                segmentStart.x = unitCenter.x;
                segmentStart.y = unitCenter.z;
                segmentEnd.x = facingCenter.x;
                segmentEnd.y = facingCenter.z;
                for (enemyUnit = gBtl->unitLists[UNIT_GENUS_EC].tail; enemyUnit != NULL; enemyUnit = enemyUnit->prev)
                {
                    if ((enemyUnit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) != 0)
                    {
                        btlUnitGetSphereCenterTowardTarget(enemyUnit, unit, &targetCenter);
                        offset.x = targetCenter.x;
                        offset.y = targetCenter.z;
                        btlTargetPointLineDistance(&segmentStart, &segmentEnd, &offset, &projected);
                        offset.x = segmentStart.x - projected.x;
                        offset.y = segmentStart.y - projected.y;
                        length = RwV2dLength(&offset);
                        if (length < bestLength || first == 1)
                        {
                            nearestPoint.x = projected.x;
                            nearestPoint.y = unitCenter.y;
                            nearestPoint.z = projected.y;
                            bestLength = length;
                            first = 0;
                        }
                    }
                }
                distance = bestLength - unit->sphereRadius * unit->scale;
                minDistance = 300.0f;
                if (distance < minDistance)
                {
                    direction.x = unitCenter.x - nearestPoint.x;
                    direction.y = unitCenter.y - nearestPoint.y;
                    direction.z = unitCenter.z - nearestPoint.z;
                    direction.y = 0.0f;
                    RwV3dNormalize(&direction, &direction);
                    scale = minDistance + unit->sphereRadius * unit->scale;
                    direction.x = direction.x * scale;
                    direction.y = direction.y * scale;
                    direction.z = direction.z * scale;
                    position.x = nearestPoint.x + direction.x;
                    position.y = nearestPoint.y + direction.y;
                    position.z = nearestPoint.z + direction.z;
                    btlUnitSetPos(unit, &position);
                }
            }
            else if ((gBtl->scriptFlags & BTL_SCRIPT_FLAG_OFFSET_PARTY_HOME_Z) != 0)
            {
                for (partyUnit = gBtl->unitLists[UNIT_GENUS_PC].tail; partyUnit != NULL; partyUnit = partyUnit->prev)
                {
                    if ((partyUnit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) != 0)
                    {
                        btlUnitGetHomeAndFocus(partyUnit, &position, NULL, NULL);
                        position.z = position.z + 200.0f;
                        btlUnitSetPos(partyUnit, &position);
                    }
                }
                gBtl->flags |= BTL_FLAG_RESET_PENDING;
                gBtl->pendingResetFlags |= (BTL_RESET_FORMATION | BTL_RESET_CAMERA);
            }
            break;

        case UNIT_GENUS_EC:
            if (action->target.targetedCount != 1 && (gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0)
            {
                unitIndex = btlTargetGetGenusMask(&action->target);
                if (unitIndex == 1)
                {
                    moved = 0;
                    /* The acting unit of genus 1 lives in the enemy-unit local: retail keeps it in $s1, the register of
                     * case 0's enemy-list cursor (0x002B83A4), not in $s2 with the party actor (11 edits with `unit`). */
                    enemyUnit = action->unit;
                    btlUnitGetSphereWorldCenter(enemyUnit, &unitCenter);
                    radius = enemyUnit->sphereRadius * enemyUnit->scale;
                    if (work->rotateTargets == 1)
                    {
                        btlUnitGetGroupBounds(unitIndex, 1, &facingCenter, NULL, NULL, 1);
                        farthestLength = 0.0f;
                        for (i = 0; i < action->target.targetedCount; i++)
                        {
                            slot = &action->target.targetedActions[i];
                        targetAction = *slot;
                            if ((targetAction->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
                            {
                                btlUnitGetGridSphereCenter(targetAction->unit, &targetCenter);
                                direction.x = facingCenter.x - targetCenter.x;
                                direction.y = facingCenter.y - targetCenter.y;
                                direction.z = facingCenter.z - targetCenter.z;
                                length = RwV3dLength(&direction);
                                if (!(length <= farthestLength))
                                {
                                    farthestCenter = targetCenter;
                                    farthestLength = length;
                                }
                            }
                        }
                        btlTargetBlendVectors(&rotation, &unitCenter, &farthestCenter);
                        btlUnitSetRot(enemyUnit, &rotation);
                        btlUnitStopRotating(enemyUnit);
                        btlUnitDisableLookAt(enemyUnit);
                    }
                    for (sideUnit = gBtl->unitLists[UNIT_GENUS_PC].tail; sideUnit != NULL; sideUnit = sideUnit->prev)
                    {
                        if ((sideUnit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) != 0)
                        {
                            btlUnitGetSphereCenterTowardTarget(sideUnit, enemyUnit, &facingCenter);
                            direction.x = facingCenter.x - unitCenter.x;
                            direction.z = facingCenter.z - unitCenter.z;
                            direction.y = 0.0f;
                            length = RwV3dNormalize(&direction, &direction);
                            scale = radius + 0.7f * (length - radius);
                            if (scale < length && scale > 300.0f)
                            {
                                direction.x = direction.x * scale;
                                direction.y = direction.y * scale;
                                direction.z = direction.z * scale;
                                position.x = unitCenter.x + direction.x;
                                position.y = unitCenter.y + direction.y;
                                position.z = unitCenter.z + direction.z;
                                position.y = 0.0f;
                                btlUnitSetPos(sideUnit, &position);
                                moved = 1;
                            }
                        }
                    }
                    if (moved != 0)
                    {
                        gBtl->flags |= BTL_FLAG_RESET_PENDING;
                        gBtl->pendingResetFlags |= (BTL_RESET_FORMATION | BTL_RESET_CAMERA | BTL_RESET_CROSSFADE | BTL_RESET_UNIT_FADE_IN);
                    }
                }
            }
            break;
    }
    return 1;
}
#pragma pop

// FUN_002b8900
BtlPacket* btlFormationCreateStepPacket(BtlAction* action, u32 moveActor, u32 rotateTargets)
{
    BtlFormationStepWork* work;
    BtlPacket* packet;

    packet = btlPacketCreate(BTLFORMATION_PACKET_STEP, 0xc);
    packet->updateFunc = btlFormationUpdateStepPacket;
    work = packet->workData;
    work->action = action;
    work->adjustSingleTargetActorSpacing = moveActor;
    work->rotateTargets = rotateTargets;
    return packet;
}

// FUN_002B8970
void btlFormationInitPlacePersonaPacket(void* workData)
{
    u8 * context = workData;
    ((BtlUnit *)*(u8 **)context)->packetCount = ((BtlUnit *)*(u8 **)context)->packetCount + 1;
}

typedef struct BtlFormationPlacementWork
{
    BtlUnit* actor;           // 0x00
    BtlAction* casterAction;  // 0x04
    BtlAction* firstTargetAction; // 0x08
    u16 skillId;               // 0x0c
} BtlFormationPlacementWork;

/* measured: btlFormationUpdatePlacePersonaPacket MATCH (nd 0) only with opt_propagation off; with it on it is MISMATCH nd 268. */
#pragma opt_propagation off
// Per-step placement callback: places the actor and returns 1 once placed.
// FUN_002b8990
u32 btlFormationUpdatePlacePersonaPacket(void* workData)
{
    BtlFormationPlacementWork* placement = workData;
    BtlFormationPlacementWork* work;
    BtlUnit* actor;
    BtlUnit* unit;
    s32 category;
    s32 kind;
    u16 rawSkillId;
    s32 paired;
    s16 skillId;
    struct
    {
        RtQuat rotation;
        RwV3d position;
    } frame;

    work = placement;
    actor = work->actor;
    unit = work->casterAction->unit;
    rawSkillId = work->skillId;
    paired = work->firstTargetAction != NULL;
    skillId = (s16)rawSkillId;
    category = (s16)btlSkillGetPersonaAnimAndPlacementKind(actor, unit, skillId, paired);
    if (btlSkillAllowsPersonaApproach(actor, skillId, paired) == 0)
    {
        kind = (s16)btlSkillGetPersonaAnimAndPlacementKind(actor, unit, skillId, paired);
        switch (kind)
        {
        case 0:
        case 2:
            btlUnitComputePlacement(actor, unit, NULL, category, &frame.position, &frame.rotation, 0);
            break;
        case 1:
        case 3:
            btlUnitComputePlacement(actor, unit, NULL, category, &frame.position, &frame.rotation, 1);
            break;
        }
        btlUnitSetRot(actor, &frame.rotation);
        btlUnitSetPos(actor, &frame.position);
    }
    else
    {
        btlUnitComputePlacement(actor, unit, work->firstTargetAction->unit, category, &frame.position, &frame.rotation, 2);
        btlUnitSetRot(actor, &frame.rotation);
        btlUnitSetPos(actor, &frame.position);
    }
    return 1;
}
#pragma opt_propagation reset


// FUN_002B8B50
void btlFormationDestroyPlacePersonaPacket(void* packetWork)
{
    ((BtlUnit *)((BtlUnitPacketReference *)packetWork)->unit)->packetCount = ((BtlUnit *)((BtlUnitPacketReference *)packetWork)->unit)->packetCount + -1;
}

// FUN_002b8b70
BtlPacket* btlFormationCreatePlacePersonaPacket(BtlUnit* actor, BtlAction* casterAction, BtlAction* firstTargetAction, u16 skillId)
{
    BtlFormationPlacementWork* work;
    BtlPacket* packet;

    packet = btlPacketCreate(BTLFORMATION_PACKET_PLACE_PERSONA, 0x10);
    packet->initFunc = btlFormationInitPlacePersonaPacket;
    packet->updateFunc = btlFormationUpdatePlacePersonaPacket;
    packet->destroyFunc = btlFormationDestroyPlacePersonaPacket;
    work = packet->workData;
    work->actor = actor;
    work->casterAction = casterAction;
    work->firstTargetAction = firstTargetAction;
    work->skillId = skillId;
    return packet;
}


// FUN_002B8C00
u32 btlFormationUpdateResetPacket(BtlFormationResetWork* work)
{
  u32 genusMask;
  u32 flags;
  u32 skipFlag;
  u32 movePos;
  u32 moveRot;
  BtlUnit* unit;
  u32 genus;
  RwV3d position;
  RtQuat rotation;

  genusMask = work->genusMask;
  flags = work->flags;
  genus = 0;
  skipFlag = flags & BTLFORMATION_RESET_SKIP_MOVING;
  movePos = flags & BTLFORMATION_RESET_POSITION;
  moveRot = flags & BTLFORMATION_RESET_ROTATION;

  for (; genus < 4; genus = genus + 1) {
    if ((genusMask & (1 << genus)) != 0) {
      BtlUnitList* list = &gBtl->unitLists[genus]; /* element address as a value, matching-levers E.5 */
      for (unit = list->head; unit != NULL; unit = unit->next) {
        if (((unit->flags3 & BTLUNIT_FLAG3_OBSTACLE) != 0) &&
           ((skipFlag == 0) || (btlUnitIsMoving(unit) == 0))) {
          btlUnitGetHomeAndFocus(unit,&position,&rotation,0);
          if (movePos != 0) {
            btlUnitSetPos(unit,&position);
            btlUnitStopMoving(unit);
            btlTargetRefreshUnitObstacle(unit);
          }
          if (moveRot != 0) {
            btlUnitSetRot(unit,&rotation);
            btlUnitStopRotating(unit);
            btlUnitDisableLookAt(unit);
          }
        }
      }
    }
  }
  return 1;
}

// FUN_002b8d60
BtlPacket* btlFormationCreateResetPacket(s32 genusMask, u32 flags)
{
    BtlPacket* packet;
    BtlFormationResetWork* work;

    packet = btlPacketCreate(BTLFORMATION_PACKET_RESET, sizeof(BtlFormationResetWork));

    packet->updateFunc = btlFormation002b8c00;

    work = (BtlFormationResetWork*)packet->workData;

    work->genusMask = genusMask;
    work->flags = flags;

    return packet;
}

/* Update of the formation re-placement packet. */
// FUN_002b8dc0
u32 btlFormationUpdateReformPacket(BtlFormationPacketUnk04Work* work)
{
  BtlAction* currentAction;
  BtlUnit* unit;
  float distance;
  RwV3d position;
  RwV3d reference;
  RwV3d direction;

  currentAction = (BtlAction*)btlOrderGetActionPlaying();
  btlFormationPlaceUnits();
  if ((work->flags & 1) != 0) {
    for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next) {
      if (datCalcChkBadStatus(unit->datUnit,
                              (UNIT_BADSTATUS_CHARM | UNIT_BADSTATUS_RAGE | UNIT_BADSTATUS_FREEZE |
                               UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_OVERHEAT | UNIT_BADSTATUS_DEAD |
                               UNIT_BADSTATUS_DOWN)) == 0 &&
          datCalcIsDead(unit->datUnit, 0) == 0) {
        if (currentAction->unit == unit) {
          distance = 250.0f;
        } else {
          distance = 350.0f;
        }
        btlUnitGetHomeAndFocus(unit, &position, NULL, &reference);
        reference.y = position.y;
        direction.x = position.x - reference.x;
        direction.y = position.y - reference.y;
        direction.z = position.z - reference.z;
        RwV3dNormalize(&direction, &direction);
        direction.x *= distance;
        direction.y *= distance;
        direction.z *= distance;
        position.x += direction.x;
        position.y += direction.y;
        position.z += direction.z;
        btlUnitSetPos(unit, &position);
      }
    }
  }
  return 1;
}

// FUN_002b8f40
BtlPacket* btlFormationCreateReformPacket(s32 flags)
{
    BtlPacket* packet;
    BtlFormationPacketUnk04Work* work;

    packet = btlPacketCreate(BTLFORMATION_PACKET_UNK04, sizeof(BtlFormationPacketUnk04Work));

    packet->updateFunc = btlFormation002b8dc0;

    work = (BtlFormationPacketUnk04Work*)packet->workData;

    work->flags = flags;

    return packet;
}

// FUN_002b8f90
BtlFormationState* btlFormationAllocState(u16 kind)
{
  BtlFormationState *state;

  state = (BtlFormationState *)RwMalloc(0x638,0x40000);
  switch (kind) {
  case 0:
    state->flags = 0;
    break;
  case 1:
    state->flags = 0;
    break;
  case 2:
    state->flags = 8;
    break;
  }
  state->counter = 1;
  state->value = 0;
  return state;
}

// FUN_002b9030
void btlFormationReleaseState(BtlFormationState* state)
{
  state->counter--;
  if (((state->flags & BTLFORMATION_STATE_FLAG_CACHED) != 0) && (state->counter == 1)) {
    btlFormationUnloadState(state);
  }
  if (state->counter == 0) {
    if ((state->flags & BTLFORMATION_STATE_FLAG_LOADED) != 0) {
      btlFormationUnloadState(state);
    }
    RwFree(state);
  }
}

/* Copy a formation record (0x630 bytes) into a formation state and resolve its resource references. */
// FUN_002b90d0
void btlFormationCopyRecord(BtlFormationState* destination, u8* source)
{
  u16 outer;
  u16 index;
  s32 count;
  BtlFormationResourceBlock* block;
  BtlFormationResourceEntry* entry;
  BtlFormationResourceEntry* referencedEntry;
  u32 packed;
  struct MdlEffectRoot* resource;

  memcpy(destination, source, 0x630);
  for (outer = 0; outer < 2; outer++) {
    block = &destination->blocks[outer];
    count = block->entryCount;
    entry = block->entries;
    for (index = 0; index < count; index++) {
      if (entry->kind != BTLFORMATION_ENTRY_ABSENT) {
        if (entry->kind == BTLFORMATION_ENTRY_REFERENCE) {
          packed = entry->resource.reference;
          referencedEntry = &destination->blocks[packed >> 5].entries[packed & 0x1f];
          resource = mdlEffectCloneWithNodes(referencedEntry->resource.effect);
          entry->kind = referencedEntry->kind;
        } else {
          resource = mdlEffectBuildFromResource(source + entry->resource.offset);
        }
        entry->resource.effect = resource;
      }
      entry++;
    }
  }
  destination->flags |= BTLFORMATION_STATE_FLAG_LOADED;
}

// FUN_002b9220
void btlFormationUnloadState(BtlFormationState* state)
{
  u16 outer;
  u16 index;
  s32 count;
  BtlFormationResourceBlock* block;
  BtlFormationResourceEntry* entry;

  for (outer = 0; outer < 2; outer++) {
    block = &state->blocks[outer];
    count = block->entryCount;
    entry = block->entries;
    index = 0;
    while (index < count) {
      if (entry->kind != BTLFORMATION_ENTRY_ABSENT && entry->kind != BTLFORMATION_ENTRY_NONOWNING) {
        mdlEffectDestroyWithNodes(entry->resource.effect);
      }
      entry++;
      index++;
    }
  }
  state->flags &= (u16)~BTLFORMATION_STATE_FLAG_LOADED;
}

// FUN_002B9300
void btlFormationRetainState(BtlFormationState* state)
{
    state->counter++;
    if (((state->flags & BTLFORMATION_STATE_FLAG_CACHED) != 0) && (state->counter == 2)) {
        btlFormationCopyRecord(state, state->value);
    }
}

// FUN_002b9350
u32 btlFormationIsLoaded(BtlFormationState* state)
{
  return (state->flags & BTLFORMATION_STATE_FLAG_LOADED) != 0;
}

/* Side 0 reads list 0 +0, side 1 reads list 1 +0xc (blocks[1].unk14); other sides return 0. For an unfrozen
 * node with nonzero alpha, btlFormationUpdatePacket adds 2 to elapsed until it reaches 2 * lifetime - 13, then
 * sets FADE_OUT. Unless flag 0x4000 is set, btlFormationUpdateSelfEffectPacket uses twice the side-0 lifetime
 * as a timeout (0 disables it). */
// FUN_002b9370
u32 btlFormationGetSideLifetime(BtlFormationState* state, u16 side)
{
  u32 result;

  switch (side) {
  case 0:
    result = state->blocks[0].unk08;
    break;
  case 1:
    result = state->blocks[1].unk14;
    break;
  default:
    result = 0;
    break;
  }
  return result;
}

/* List +4, with index masked to 16 bits but not bounds-checked. After load, btlFormationIsDurationElapsed tests
 * elapsed >= 2 * duration (threshold 2 if the product is below 1). With flag 0x1000,
 * btlFormationUpdateEntryEffects also compares the work counter to the undoubled side-1 duration. */
// FUN_002B93C0
u32 btlFormationGetBlockDuration(BtlFormationState* formation, u32 index)
{
    return formation->blocks[index & 0xFFFF].duration;
}
// FUN_002b93e0
u32 btlFormationCreateWork(BtlFormationState* state,u16 listIndex,BtlUnit* source,BtlUnit* target,u32 flags)
{
  BtlFormationWork *work;
  u32 size;
  u8 random;

  size = state->lists[listIndex].count * 4 + 0x5c;
  work = (BtlFormationWork *)RwMalloc(size,0x40000);
  memset(work,0,size);
  work->state = state;
  work->list = &state->lists[listIndex];
  work->count = work->list->count;
  work->items = (struct MdlEffectRoot**)(work + 1);
  work->packedColor = -1;
  work->source = source;
  work->target = target;
  work->flags = flags;
  if (listIndex == 1) {
    random = datCalcRand(DATCALC_RAND_PERCENT);
    work->random = random;
  }
  return (u32)work;
}


/* W322 probe: btlFormationGetEntryRotation with opt_common_subs off improved normalized_diff 389 -> 372 (object 680/688). */
// FUN_002b94f0

void btlFormationDestroyWork(BtlFormationWork *work)
{
  s32 count;
  u16 index;
  struct MdlEffectRoot **items;

  count = work->count;
  items = work->items;
  index = 0;
  while (index < count) {
    if (*items != 0) {
      mdlEffectDestroyWithNodes(*items);
    }
    items++;
    index++;
  }
  RwFree(work);
}

// FUN_002B9590
f32 btlFormationGetScale(BtlUnit* unit)
{
    f32 scale = 0;

    scale = 0.0125f * ((unit->sphereRadius * unit->scale +
            unit->height * unit->scale * 0.5f) * 0.5f);
    if (scale > 2.5f) {
        scale = 2.5f;
    }
    else if (scale < 0.8f) {
        scale = 0.8f;
    }
    return scale;
}

// FUN_002b9600
void btlFormationSetDrawMatrix(RwMatrix* matrix)
{
  gBtlFormationDrawMatrix = *matrix;
}

/* Pack the flags of a formation descriptor into the work flag bits. */
// FUN_002B9640
u32 btlFormationGetFlags(BtlFormationDescriptor* record)
{
    u16 flags = 0;
    u32 result = 0;

    if (record->lethalResult != 0)
    {
        result |= BTLFORMATION_WORK_TARGET_SURVIVED;
    }
    if (record->repelled != 0)
    {
        result |= BTLFORMATION_WORK_REPELLED;
    }
    flags = record->flags;
    if ((flags & BTL_HIT_OUTCOME_ABSORB) != 0)
    {
        result |= BTLFORMATION_WORK_ABSORB;
    }
    if ((flags & BTL_HIT_OUTCOME_NULL) != 0)
    {
        result |= BTLFORMATION_WORK_NULL;
    }
    if ((flags & BTL_HIT_OUTCOME_MISS) != 0)
    {
        result |= BTLFORMATION_WORK_MISS;
    }
    if ((flags & 2) != 0)
    {
        result |= 8;
    }
    if ((record->options & 2) != 0)
    {
        result |= BTLFORMATION_WORK_CRITICAL;
    }
    if ((record->options & 4) != 0)
    {
        result |= BTLFORMATION_WORK_WEAK;
    }
    return result;
}


// FUN_002B96E0
void btlFormationSetSourceResource(BtlFormationState* formation, void* resource)
{
    formation->value = resource;
}

/* Retail tables at 00696440 and 00696460. The final four yaw entries
 * are zero; modes 8..10 use the non-rotating/camera-relative paths. */
static const f32 sBtlAttachmentHeightScales[4] = {-1.0f, 0.0f, 1.0f, 1.5f};
static const f32 sBtlAttachmentYawAngles[12] = {
    0.0f, 45.0f, 90.0f, 135.0f, 180.0f, -135.0f, -90.0f, -45.0f,
    0.0f, 0.0f, 0.0f, 0.0f,
};

/* Transform an effect anchor (distance, height, centre, rotation, anchor modes) into a world position with the vector
 * unit. */
// FUN_002b96f0
void btlFormationVuTransform(f32 distance, f32 height, const RwV3d* center,
                            const RtQuat* rotation, const BtlFormationAnchor* anchor,
                            RwV4d* position)
{
    RwV3d offset;
    RtQuat orientation;
    EffectVuVector work;
    EffectVuVector origin;
    f32 y;
    f32 towardCamera;
    s32 mode;
    u8 heightMode;
    u8 positionMode;

    heightMode = anchor->heightMode;
    positionMode = anchor->positionMode;
    if (heightMode == 4) {
        mode = positionMode;
        if (mode == BTLFORMATION_POSITION_CENTER) {
            y = anchor->value == 0 ? 2.0f : distance;
        } else {
            y = 2.0f;
        }
    } else {
        y = center->y + height * sBtlAttachmentHeightScales[heightMode];
        mode = positionMode;
        if (mode == BTLFORMATION_POSITION_CENTER && anchor->value != 0) {
            y += distance;
        }
    }
    switch (mode) {
    case BTLFORMATION_POSITION_CENTER:
        position->x = center->x;
        position->y = y;
        position->z = center->z;
        break;
    case BTLFORMATION_POSITION_CAMERA:
    case BTLFORMATION_POSITION_CAMERA_XZ:
        mdlEffectCopyCameraPosition(&origin);
        effectVuLoadAddress10(&origin);
        height = distance < height ? height : distance;
        towardCamera = -height;
        if (mode == BTLFORMATION_POSITION_CAMERA) {
            origin.lane[0] = center->x;
            origin.lane[1] = center->y;
            origin.lane[2] = center->z;
        } else {
            origin.lane[0] = center->x;
            origin.lane[1] = y;
            origin.lane[2] = center->z;
        }
        __asm__ volatile(
            "lqc2 $vf11, 0(%0)\n"
            "vsub.xyzw $vf11, $vf11, $vf10\n"
            : : "r"(&origin), "m"(origin) : "$vf11");
        if (mode == BTLFORMATION_POSITION_CAMERA_XZ) {
            effectVuStore11(&work);
            work.lane[1] = 0.0f;
            __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r"(&work), "m"(work) : "$vf11");
        }
        __asm__ volatile(
            "vmul.xyz $vf2, $vf11, $vf11\n"
            "vmulax.w $ACC, $vf0, $vf2x\n"
            "vmadday.w $ACC, $vf0, $vf2y\n"
            "vmaddz.w $vf2, $vf0, $vf2z\n"
            "vrsqrt $Q, $vf0w, $vf2w\n"
            "vwaitq\n"
            "vmulq.xyz $vf11, $vf11, $Q\n"
            : : : "$vf2", "$vf11", "ACC", "Q");
        effectVuScaleFloat11(towardCamera);
        __asm__ volatile(
            "lqc2 $vf10, 0(%1)\n"
            "vadd.xyzw $vf10, $vf10, $vf11\n"
            "sqc2 $vf10, 0(%2)\n"
            : "=m"(*position) : "r"(&origin), "r"(position), "m"(origin) : "$vf10", "memory");
        break;
    default:
        orientation = *rotation;
        RtQuatRotate(&orientation, &gBtlAxisY, sBtlAttachmentYawAngles[positionMode], rwCOMBINEPOSTCONCAT);
        RtQuatTransformVectors(&offset, &gBtlAxisZ, 1, &orientation);
        offset.x *= distance;
        offset.y *= distance;
        offset.z *= distance;
        position->x = center->x + offset.x;
        position->y = y + offset.y;
        position->z = center->z + offset.z;
        break;
    }
    position->w = 0.0f;
}

/* Placement type 0: position around the unit (radius and half height). */
// FUN_002b99d0
void btlFormationPlaceAroundUnit(BtlFormationPlacement* placement,BtlUnit* unit,BtlFormationAnchor* anchor,RwV4d* out)
{
  s32 value;
  f32 radius;
  f32 halfExtent;
  RwV3d output;
  RwV3d scaled;
  RwV3d transformed;

  value = anchor->value;
  if (value == 0) {
    radius = placement->radius * unit->scale;
  }
  else {
    radius = (f32)value;
  }
  halfExtent = placement->height * unit->scale * 0.5f;
  scaled.x = placement->offset.x * placement->scale;
  scaled.y = placement->offset.y * placement->scale;
  scaled.z = placement->offset.z * placement->scale;
  RtQuatTransformVectors(&transformed,&scaled,1,&placement->rotation);
  output.x = transformed.x + placement->position.x;
  output.y = transformed.y + placement->position.y;
  output.z = transformed.z + placement->position.z;
  btlFormationVuTransform(radius,halfExtent,&output, &placement->rotation, anchor, out);
  return;
}

/* Placement types 1 and 7: position of a model helper bone of the unit. */
// FUN_002b9b00
void btlFormationPlaceAtHelper(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out)
{
  s32 result;
  u16 index;
  RwV3d position;
  RwV3d scaled;
  RwV3d transformed;

  if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) == 0) {
    btlUnitGetSphereWorldCenter(unit, &position);
  }
  else {
    index = anchor->value;
    result = mdlGetHelperPosition(unit->mdl, index, &position);
    if (result == 0) {
      scaled.x = placement->offset.x * placement->scale;
      scaled.y = placement->offset.y * placement->scale;
      scaled.z = placement->offset.z * placement->scale;
      RtQuatTransformVectors(&transformed, &scaled, 1, &placement->rotation);
      position.x = transformed.x + placement->position.x;
      position.y = transformed.y + placement->position.y;
      position.z = transformed.z + placement->position.z;
    }
  }
  out->x = position.x;
  out->y = position.y;
  out->z = position.z;
}

/* Placement types 8 and 10: helper bone of the second attached weapon. */
// FUN_002b9c00
void btlFormationPlaceAtWeaponHelper1(BtlFormationPlacement* placement,BtlUnit* unit,BtlFormationAnchor* anchor,RwV4d* out)
{
  s32 result;
  u16 index;
  Model* model;
  Model* variant;
  RwV3d position;
  RwV3d scaled;
  RwV3d transformed;
  if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) == 0) {
    btlUnitGetSphereWorldCenter(unit, &position);
  }
  else {
    model = unit->mdl;
    variant = model->attachedWpns[1].wpnMdl;
    if (variant == NULL) {
      variant = model;
    }
    mdlUpdateModelMatrix(variant);
    mdlUpdatePoseMatrices(variant);
    index = anchor->value;
    result = mdlGetHelperPosition(variant, index, &position);
    if (result == 0) {
      scaled.x = placement->offset.x * placement->scale;
      scaled.y = placement->offset.y * placement->scale;
      scaled.z = placement->offset.z * placement->scale;
      RtQuatTransformVectors(&transformed, &scaled, 1, &placement->rotation);
      position.x = transformed.x + placement->position.x;
      position.y = transformed.y + placement->position.y;
      position.z = transformed.z + placement->position.z;
    }
  }
  out->x = position.x;
  out->y = position.y;
  out->z = position.z;
}

/* Placement types 9 and 11: helper bone of the first attached weapon. */
// FUN_002b9d40
void btlFormationPlaceAtWeaponHelper0(BtlFormationPlacement* placement,BtlUnit* unit,BtlFormationAnchor* anchor,RwV4d* out)
{
  s32 result;
  u16 index;
  Model* model;
  Model* variant;
  RwV3d position;
  RwV3d scaled;
  RwV3d transformed;
  if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) == 0) {
    btlUnitGetSphereWorldCenter(unit, &position);
  }
  else {
    model = unit->mdl;
    variant = model->attachedWpns[0].wpnMdl;
    if (variant == NULL) {
      variant = model;
    }
    mdlUpdateModelMatrix(variant);
    mdlUpdatePoseMatrices(variant);
    index = anchor->value;
    result = mdlGetHelperPosition(variant, index, &position);
    if (result == 0) {
      scaled.x = placement->offset.x * placement->scale;
      scaled.y = placement->offset.y * placement->scale;
      scaled.z = placement->offset.z * placement->scale;
      RtQuatTransformVectors(&transformed, &scaled, 1, &placement->rotation);
      position.x = transformed.x + placement->position.x;
      position.y = transformed.y + placement->position.y;
      position.z = transformed.z + placement->position.z;
    }
  }
  out->x = position.x;
  out->y = position.y;
  out->z = position.z;
}

// FUN_002b9e80

void btlFormationPlaceAroundAllUnits(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out)

{
  s32 extent;
  BtlFormationVuWork work;
  f32 scale;

  scale = btlUnitGetGroupBounds(UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC,0,&work.center,&work.radius,0,0);
  extent = anchor->value;
  scale = extent == 0 ? scale : (f32)extent;
  work.rotation.real = 1.0f;
  work.rotation.imag.x = 0.0f;
  work.rotation.imag.y = 0.0f;
  work.rotation.imag.z = 0.0f;
  btlFormationVuTransform(scale,work.radius * 0.5f,&work.center,
                          &work.rotation, anchor, out);
  return;
}



/* Placement type 2 needs an in-battle PC for a PC source, an in-battle enemy otherwise. Pass the group center,
 * half its top Y and identity rotation to the anchor transform. Nonzero anchor->value overrides the group radius. */
// FUN_002b9f30
void btlFormationPlaceAroundOwnSide(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out)

{
  s32 extent;
  BtlFormationVuWork work;
  u16 genus;
  f32 scale;

  if (unit->genus == UNIT_GENUS_PC) {
    genus = 1;
  }
  else {
    genus = 2;
  }
  scale = btlUnitGetGroupBounds(genus,0,&work.center,&work.radius,0,0);
  extent = anchor->value;
  scale = extent == 0 ? scale : (f32)extent;
  work.rotation.real = 1.0f;
  work.rotation.imag.x = 0.0f;
  work.rotation.imag.y = 0.0f;
  work.rotation.imag.z = 0.0f;
  btlFormationVuTransform(scale,work.radius * 0.5f,&work.center,
                          &work.rotation, anchor, out);
  return;
}


/* Placement type 3 needs an in-battle enemy for a PC source, an in-battle PC otherwise. Pass the group center,
 * half its top Y and identity rotation to the anchor transform. Nonzero anchor->value overrides the group radius. */
// FUN_002ba000
void btlFormationPlaceAroundOpposingSide(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out)

{
  s32 extent;
  BtlFormationVuWork work;
  u16 genus;
  f32 scale;

  if (unit->genus == UNIT_GENUS_PC) {
    genus = 2;
  }
  else {
    genus = 1;
  }
  scale = btlUnitGetGroupBounds(genus,0,&work.center,&work.radius,0,0);
  extent = anchor->value;
  scale = extent == 0 ? scale : (f32)extent;
  work.rotation.real = 1.0f;
  work.rotation.imag.x = 0.0f;
  work.rotation.imag.y = 0.0f;
  work.rotation.imag.z = 0.0f;
  btlFormationVuTransform(scale,work.radius * 0.5f,&work.center,
                          &work.rotation, anchor, out);
  return;
}


// FUN_002ba0d0
void btlFormationClearAttachVector(BtlFormationPlacement* placement, BtlUnit* unit,
                                   BtlFormationAnchor* anchor, RwV4d* vector)
{
  vector->x = 0.0f;
  vector->y = 0.0f;
  vector->z = 0.0f;
  vector->w = 0.0f;
}

/* Computes the rotation quaternion of one effect entry by its placement type (helper matrix of the unit or weapon via
 * effMiscMatrixToQuatVU, or a yaw from the work's rotation via effMiscEulerToQuatVU) into an EffectVuVector; the
 * caller hands it to the effect's child-rotation setter. */
// FUN_002BA0F0
void btlFormationGetEntryRotation(BtlFormationWork* work, BtlUnit* unit, const BtlFormationEffectParams* params, EffectVuVector* out)
{
    RwV3d forward;
    EffectVuVector rows[4];
    RwMatrix matrix;
    switch (params->type) {
    case BTLFORMATION_PLACE_AROUND_UNIT:
        RtQuatTransformVectors(&forward, &gBtlAxisZ, 1, &work->rotation);
        if (forward.x != 0.0f || forward.z != 0.0f) {
            effMiscEulerToQuatVU(0.0f, atan2f(forward.x, forward.z), 0.0f);
            effectVuStore10(out);
        } else {
            effectVuStore0(out);
        }
        break;
    case BTLFORMATION_PLACE_AROUND_OWN_SIDE:
    case BTLFORMATION_PLACE_AROUND_OPPOSING_SIDE:
    case BTLFORMATION_PLACE_AROUND_ALL_UNITS:
    case BTLFORMATION_PLACE_CLEAR_VECTOR:
        effectVuStore0(out);
        break;
    case BTLFORMATION_PLACE_HELPER_SLOT_1:
        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE) {
            if (mdlGetHelperMatrix(unit->mdl, params->helperIdOrRadius, &matrix) != 0) {
                rows[0].lane[0] = matrix.right.x;
                rows[0].lane[1] = matrix.right.y;
                rows[0].lane[2] = matrix.right.z;
                rows[0].lane[3] = 0.0f;
                rows[1].lane[0] = matrix.up.x;
                rows[1].lane[1] = matrix.up.y;
                rows[1].lane[2] = matrix.up.z;
                rows[1].lane[3] = 0.0f;
                rows[2].lane[0] = matrix.at.x;
                rows[2].lane[1] = matrix.at.y;
                rows[2].lane[2] = matrix.at.z;
                rows[2].lane[3] = 0.0f;
                rows[3].lane[0] = matrix.pos.x;
                rows[3].lane[1] = matrix.pos.y;
                rows[3].lane[2] = matrix.pos.z;
                rows[3].lane[3] = 0.0f;
                effMiscMatrixToQuatVU(rows);
                effectVuStore10(out);
            } else {
                effectVuStore0(out);
            }
        } else {
            effectVuStore0(out);
        }
        break;
    case BTLFORMATION_PLACE_WEAPON_HELPER_1_SLOT_8:
    case BTLFORMATION_PLACE_WEAPON_HELPER_0_SLOT_9:
        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE) {
            if (unit->mdl->attachedWpns[params->type == BTLFORMATION_PLACE_WEAPON_HELPER_1_SLOT_8].wpnMdl != NULL) {
                if (mdlGetHelperMatrix(unit->mdl->attachedWpns[params->type == BTLFORMATION_PLACE_WEAPON_HELPER_1_SLOT_8].wpnMdl,
                                  params->helperIdOrRadius, &matrix) != 0) {
                    rows[0].lane[0] = matrix.right.x;
                    rows[0].lane[1] = matrix.right.y;
                    rows[0].lane[2] = matrix.right.z;
                    rows[0].lane[3] = 0.0f;
                    rows[1].lane[0] = matrix.up.x;
                    rows[1].lane[1] = matrix.up.y;
                    rows[1].lane[2] = matrix.up.z;
                    rows[1].lane[3] = 0.0f;
                    rows[2].lane[0] = matrix.at.x;
                    rows[2].lane[1] = matrix.at.y;
                    rows[2].lane[2] = matrix.at.z;
                    rows[2].lane[3] = 0.0f;
                    rows[3].lane[0] = matrix.pos.x;
                    rows[3].lane[1] = matrix.pos.y;
                    rows[3].lane[2] = matrix.pos.z;
                    rows[3].lane[3] = 0.0f;
                    effMiscMatrixToQuatVU(rows);
                    effectVuStore10(out);
                } else {
                    effectVuStore0(out);
                }
            }
        } else {
            effectVuStore0(out);
        }
        break;
    case BTLFORMATION_PLACE_HELPER_SLOT_7:
    case BTLFORMATION_PLACE_WEAPON_HELPER_1_SLOT_10:
    case BTLFORMATION_PLACE_WEAPON_HELPER_0_SLOT_11:
        effectVuStore0(out);
        break;
    }
}





























































/* Removing this loses btlEffectListMenuCollectSkills (MATCH nd0 -> MISMATCH nd119) - measured W161. */

/* W322 probe: btlEffectListMenuHandleInput with opt_loop_invariants on improved normalized_diff 431 -> 373 (object 796/816). */










































/* W322 probe: btlTargetSelectionCollectUnits with opt_loop_invariants on improved normalized_diff 479 -> 446 (object 688/688). */

/* W322 probe: btlTargetSelectionStepWithDpad with opt_loop_invariants on improved normalized_diff 1574 -> 1570 (object 1988/2064). */





/* Removing this loses btlTargetSelectionSelectByUid (MATCH nd0 -> MISMATCH nd12) - measured W161. */
/* Removing this loses FUN_002c09f0 (MATCH nd0 -> MISMATCH nd50) - measured W161. */










/* Removing this loses FUN_002c1490 (MATCH nd0 -> MISMATCH nd44) - measured W161. */
/* Removing this loses btlCond_ENHP_O (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses FUN_002c15e0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */


/* Removing this loses FUN_002c16a0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */



/* Removing this loses FUN_002c17b0 (MATCH nd0 -> MISMATCH nd86) - measured W161. */
/* Removing this loses btlCond_ENBAD_ALL (MATCH nd0 -> MISMATCH nd153) - measured W161. */

/* Removing this loses btlCond_ENID (MATCH nd0 -> MISMATCH nd124) - measured W161. */

/* Removing this loses btlCond_ENHOJO (MATCH nd0 -> MISMATCH nd135) - measured W161. */








/* Removing this loses btlCond_ENHANSYA (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENKYUSYU (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENMUKOU (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENWEAK (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENUSEATTR (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENUSESKIL (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENGROUP (MATCH nd0 -> MISMATCH nd44) - measured W161. */





/* Removing this loses btlCond_ENHANSYA_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENKYUSYU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENMUKOU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENWEAK_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENALLHP (MATCH nd0 -> MISMATCH nd175) - measured W161. */

/* Removing this loses FUN_002c2be0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses btlCond_ENWEAK_ST_PAI (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses FUN_002c2ca0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */


/* W322 probe: btlAICommandNomalCheck with opt_loop_invariants on improved normalized_diff 178 -> 158 (object 540/544). */


/* Removing this loses FUN_002c3150 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses btlCond_ENNOMAL_ST (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses FUN_002c3210 (MATCH nd0 -> MISMATCH nd43) - measured W161. */



/* Removing this loses btlCond_ENOVERLV (MATCH nd0 -> MISMATCH nd148) - measured W161. */



/* W322 probe: btlAICommandPickAi with opt_loop_invariants on improved normalized_diff 817 -> 808 (object 1056/1136). */





































/* W322 probe: btlAICommandPickSkillClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 48 (object 484/496). */

/* W322 probe: btlAICommandPickItemClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 56 (object 492/496). */

/* W322 probe: btlAICommandPickSkillClosestToFullHeal with opt_loop_invariants on improved normalized_diff 239 -> 19 (object 460/464). */

/* W322 probe: btlAICommandPickItemClosestToFullHeal with opt_common_subs off improved normalized_diff 288 -> 210 (object 472/480). */

/* W322 probe: btlAICommandPickAttackSkill with opt_loop_invariants on improved normalized_diff 534 -> 533 (object 840/848). */




/* W322 probe: btlAICommandPickItemOfElement with opt_common_subs off improved normalized_diff 457 -> 456 (object 664/720). */

/* W322 rerun probe: btlAICommandPickTargetByInjury with opt_loop_invariants on improved normalized_diff 191 -> 125 (object 1068/1072). */



















































































/* Removing this loses FUN_002ca480 (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyMp (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyLvO (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses FUN_002ca7b0 (MATCH nd0 -> MISMATCH nd202) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHojo (MATCH nd0 -> MISMATCH nd113) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHansya (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyKyusyu (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyMukou (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyWeak (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyUseAttr (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyUseSkil (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses FUN_002cb030 (MATCH nd0 -> MISMATCH nd89) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHrec (MATCH nd0 -> MISMATCH nd89) - measured W161. */

































































/* Removing this loses FUN_002cdad0 (MATCH nd0 -> MISMATCH nd74) - measured W161. */







/* Removing this loses FUN_002cde60 (MATCH nd0 -> MISMATCH nd42) - measured W161. */


















/* Removing this loses btlAICommandScriptFindHighestLevelOppActionId (MATCH nd0 -> MISMATCH nd263) - measured W161. */




















/* W322 probe: btlAICommandScriptFindLowestHpPcInRangeActionId with opt_loop_invariants on improved normalized_diff 190 -> 188 (object 472/480). */







































/* Recovered battle-misc support prelude */
/* Target-local ABI aliases for btlCameraInitStateWin. */
/* b6070 exact call signatures */















/* This no-argument declaration is caller-specific; the state-table callback uses a camera pointer. */






/* Retail camera callbacks for the 0x2A4C70-0x2A95D0 window.  The original
 * routines share the same unit framing and look-at path; the callbacks keep
 * that state typed while remaining NONMATCHING until instruction scheduling
 * is tuned against the retail object. */

























// The near-window candidate still differs in saved-register layout and long-lived
// temporary coloring; declaration and access-order probes were codegen-neutral.
// Keep this marker NONMATCHING until those register lifetimes are reconstructed.
/* W367 measured: opt_dead_assignments off + opt_lifetimes on nd2376 -> 2221, object 3276/3296; baseline object 3288/3296. */



/* Retail camera recovery for the 0x2b02xx-0x2b8cxx slice.  The bodies below
 * retain the complete branch/data flow recovered from the executable; all
 * entries remain NONMATCHING until instruction scheduling is cleaned up. */

#ifndef CONCAT44
#endif
/* Broad K&R declarations preserve this function's retail call ABI; typed callers below narrow them locally. */


/* W367 measured: opt_propagation off nd2626 -> 2579, object 3264/3488; baseline object 3364/3488. */













/* W383 floor, measured.  The whole nd12 residual is three adjacent lwc1 pairs at
 * +284/+300/+316: retail loads the SUBTRAHEND (scratch.targetCenter, sp+0xF0) before
 * the minuend (scratch.sourceCenter, sp+0xE0) in each component; we emit them the
 * other way round.  Registers and every other word are identical, so this is the
 * classic reordered-adjacent-loads case.  The volatile-cast technique needs a staging
 * temporary to express the order, and that temporary costs 12 bytes: both variants
 * (subtrahend-only volatile, and both-operands volatile) measured 1384/1376 nd653 --
 * OVER the 1376-byte window.  Plain non-volatile temporaries are byte-neutral (the
 * load sinks back to its use), a whole-vector temp gives 1408/1376 nd782, and all of
 * scheduling on/off, optimize_for_size and the six opt_* knobs are neutral or worse
 * (common_subs off 1616/nd1145, propagation off and dead_assignments off both nd796).
 * Window-blocked: there is no room to buy the ordering.  Keep 1372/1376 nd12. */















































/* Removing this loses btlFormationSelectEnemyEntry (MATCH nd0 -> MISMATCH nd81) - measured W161. */
typedef void (*BtlFormationPlaceFunc)(BtlFormationWork* work, BtlUnit* unit, const BtlFormationEffectParams* params, EffectVuVector* out);
/* 13 pointers at 0x696490 by params->type: 0 around unit, 1/7 at helper, 2 own side, 3 opposing side,
 * 4 all units, 5/6 null, 8/10 weapon helper 1, 9/11 weapon helper 0, 12 clear attach vector. Params also
 * serves as BtlFormationAnchor: +1 height mode, +2 position mode, +4 helper id or radius override. Type 0 scales the
 * unit bounds by unit->scale. */
extern BtlFormationPlaceFunc gBtlFormationPlaceFuncs[];
void mdlEffectSetSelectedUnitsPair(BtlUnit* source, BtlUnit* target);
void btlFormationGetEntryRotation(BtlFormationWork* work, BtlUnit* unit, const BtlFormationEffectParams* params, EffectVuVector* out);

/* Scale for an effect placed on a unit when its list has a unit scale mode (BtlFormationList.unitScaleMode): the unit's reach,
 * clamped to 0.8 .. 2.5. It scales the effect's children; no alpha is involved. */
static inline f32 btlFormationEffectScale(const BtlUnit* unit)
{
  f32 scale;

  scale = 0.0125f * (0.5f * (unit->sphereRadius * unit->scale + 0.5f * (unit->height * unit->scale)));
  if (scale > 2.5f) {
    scale = 2.5f;
  } else if (scale < 0.8f) {
    scale = 0.8f;
  }
  return scale;
}

/* The P4 twin (btlFormationUpdateAttachments, P4 0x001D53E0) reads the counter into `frame` for the refresh test and gives the
 * entry loop its own `now = (u32)frame`; here the counter is signed and `now` is the unsigned frame the start frames are
 * compared with. Measured: u32 counter with `now` 8 edits, s32 counter without `now` 8, both 0. */
/* Create or update the effect entries of a formation work. */
// FUN_002BA3A0
void btlFormationUpdateEntryEffects(BtlFormationWork* work)
{
    s32 counter;
    u32 now;
    u16 i;
    struct MdlEffectRoot** effect;
    u32 color;
    RwV3d sourceCenter;
    u32 flags;
    BtlFormationResourceEntry* entry;
    RwV3d targetCenter;
    s32 count;
    BtlActorGeometry* geometry;
    BtlUnit* source;
    u8 unitScaleMode;
    EffectVuVector placement;
    u32 created;
    f32 unitScale;
    EffectVuVector direction;

    source = work->source;
    color = work->packedColor;
    flags = work->flags;
    if (!(flags & BTLFORMATION_WORK_SKIP_UPDATE) && (color & 0xff000000)) {
        counter = work->counter;
        if (counter == 0 || ((flags & BTLFORMATION_WORK_REFRESH_AT_DURATION) && counter == work->state->blocks[1].duration) || (flags & BTLFORMATION_WORK_FOLLOW_SOURCE)) {
            geometry = btlBossGetAnimRecordBounds(source);
            if (geometry != NULL) {
                work->offset.x = geometry->center[0];
                work->offset.y = geometry->center[1];
                work->offset.z = geometry->center[2];
                work->height = geometry->height;
                work->radius = geometry->radius;
            } else {
                work->offset = source->sphereCenter;
                work->height = source->height;
                work->radius = source->sphereRadius;
            }
            work->position = source->pos;
            if (source == work->target) {
                work->rotation = source->rot;
            } else if (source->genus == work->target->genus && source->genus == UNIT_GENUS_EC) {
                work->rotation = source->rot;
            } else {
                btlUnitGetSphereWorldCenter(source, &sourceCenter);
                btlUnitGetSphereWorldCenter(work->target, &targetCenter);
                btlTargetBlendVectors(&work->rotation, &sourceCenter, &targetCenter);
            }
            work->scale = source->scale;
        }
        mdlEffectSetSelectedUnitsPair(work->source, work->target);
        now = counter;
        effect = work->items;
        count = work->count;
        entry = work->list->entries;
        for (i = 0; i < count; i++, entry++, effect++) {
            if (entry->params.startFrame >= now) {
                continue;
            }
            if (entry->kind == BTLFORMATION_ENTRY_ABSENT) {
                continue;
            }
            if (*effect == 0) {
                if ((work->state->flags & BTLFORMATION_STATE_FLAG_TAKE_EFFECT) && entry->kind != BTLFORMATION_ENTRY_NONOWNING) {
                    *effect = entry->resource.effect;
                    created = 0;
                    entry->kind = 0xfd;
                } else {
                    *effect = mdlEffectCloneWithNodes(entry->resource.effect);
                    created = 1;
                }
                unitScaleMode = work->list->unitScaleMode;
                if (unitScaleMode != 0 && source != NULL) {
                    switch (entry->params.type) {
                    case BTLFORMATION_PLACE_AROUND_UNIT:
                    case BTLFORMATION_PLACE_HELPER_SLOT_1:
                    case 6:
                    case BTLFORMATION_PLACE_HELPER_SLOT_7:
                        switch (unitScaleMode) {
                        case 1:
                            unitScale = btlFormationEffectScale(source);
                            break;
                        default:
                            unitScale = btlFormationEffectScale(work->target);
                            break;
                        }
                        mdlEffectSetChildScales(*effect, unitScale);
                        break;
                    }
                }
                if (created != 0) {
                    continue;
                }
            }
            if (entry->params.gatePlacementOnRoll == 0 || (!(work->flags & 0x1e) && work->random >= 0x32)) {
                gBtlFormationPlaceFuncs[entry->params.type](work, source, &entry->params, &placement);
                mdlEffectSetChildPositions(*effect, placement.lane);
                btlFormationGetEntryRotation(work, source, &entry->params, &direction);
                mdlEffectSetChildRotations(*effect, &direction);
                mdlEffectApplyPackedColor(*effect, color);
                mdlEffectCommitTreeFrame(*effect);
            }
        }
        work->counter++;
    }
}
/* Draw the effect entries of a formation work. */
// FUN_002ba900
void btlFormationDrawEntries(BtlFormationWork* work)
{
  u16 count;
  u16 savedState;
  struct MdlEffectRoot **entries;
  s32 limit;
  if ((work->flags & BTLFORMATION_WORK_SKIP_DRAW) == 0) {
    entries = work->items;
    count = work->count;
    if ((work->flags & BTLFORMATION_WORK_CUSTOM_LAYER) == 0) {
      u16 index;
      index = 0;
      limit = count;
      while (index < limit) {
        if (*entries != 0) mdlEffectFlushTreeFrame(*entries);
        index++;
        entries++;
      }
    } else {
      u16 index;
      savedState = kwlnGetDrawLayer();
      mdlEffectRequestCustomLayerMatrix(&gBtlFormationDrawMatrix);
      kwlnSetDrawLayer(MDL_EFFECT_LAYER_CUSTOM);
      index = 0;
      limit = count;
      while (index < limit) {
        if (*entries != 0) mdlEffectFlushTreeFrame(*entries);
        index++;
        entries++;
      }
      kwlnSetDrawLayer(savedState);
    }
  }
}

// FUN_002baa20
void btlFormationInitNamedPacket(void* workData)
{
    FormationLoadWork* work = workData;
  BtlFormationState *state;
  state = work->state;
  state->counter++;
  if (((state->flags & BTLFORMATION_STATE_FLAG_CACHED) != 0) && (state->counter == 2)) {
    btlFormationCopyRecord(state,state->value);
  }
  if ((work->flags & 1) == 0) {
    work->request = H_Cdvd_Request(work->source, 0);
  } else {
    work->request = 0;
  }
  state->flags |= BTLFORMATION_STATE_FLAG_LOADING;
  return;
}

/* Start a deferred formation file request if needed and return 0 while loading. Skill callers supply
 * skill/%03X.BED (battle/BTL_TEST.BED for resourceFlags bit 0), a whole NORMAL file. On completion assume
 * a cache hit, copy and resolve the BED without checking offsets against the returned size, destroy the
 * request, clear the loading flag, release the packet's state reference and return 1. */
// FUN_002baad0 MATCHING
u32 btlFormationUpdateNamedPacket(void* workData)
{
    int* data = workData;
  FormationLoadWork* work;
  BtlFormationState* state;
  u32 result;
  void* cachedFile;
  u32 output[1];

  work = (FormationLoadWork*)data;
  state = work->state;
  if (work->request == 0) {
    work->request = H_Cdvd_Request(work->source, 0);
  }
  if (H_Cdvd_IsFileLoaded(work->request) != 0) {
    cachedFile = H_Cdvd_CacheFindFile(work->source, output);
    btlFormationCopyRecord(state, cachedFile);
    H_Cdvd_Destroy(work->request);
    state->flags &= (u16)~BTLFORMATION_STATE_FLAG_LOADING;
    state->flags |= BTLFORMATION_STATE_FLAG_LOADED;
    state->counter--;
    if ((state->flags & BTLFORMATION_STATE_FLAG_CACHED) != 0 && state->counter == 1) {
      btlFormationUnloadState(state);
    }
    if (state->counter == 0) {
      if ((state->flags & BTLFORMATION_STATE_FLAG_LOADED) != 0) {
        btlFormationUnloadState(state);
      }
      RwFree(state);
    }
    result = 1;
  } else {
    result = 0;
  }
  return result;
}

/* The requested size is sizeof(FormationLoadWork) + strlen(path), but strcpy also copies the terminating NUL.
 * There is no explicit space for it here; independent writers need strlen(path) + 1 for the string. */
// FUN_002bac00
BtlPacket* btlFormationCreateNamedPacket(BtlFormationState* formation, const char* path, u16 mode)
{
  BtlPacket *packet;
  FormationLoadWork *work;

  packet = btlPacketCreate(BTLEFFECT_PACKET_NAMED, strlen(path) + sizeof(FormationLoadWork));
  packet->flags &= ~BTLPACKET_FLAG_EXIT_CANCEL_ELIGIBLE;
  packet->initFunc = btlFormationInitNamedPacket;
  packet->updateFunc = btlFormationUpdateNamedPacket;
  work = packet->workData;
  work->state = formation;
  work->source = (char*)(work + 1);
  work->flags = mode;
  strcpy(work->source, path);
  return packet;
}

// FUN_002bacb0
void btlFormationInitPacket(void* workData)
{
    BtlFormationEffectWork* work = workData;
  work->elapsed = 0;
  btlFormationRetainState(work->formation);
  work->source->packetCount = work->source->packetCount + 1;
  work->target->packetCount = work->target->packetCount + 1;
  switch ((s16)work->side) {
  case 0:
    work->resource = work->source->effectPool;
    break;
  case 1:
    work->resource = work->target->effectPool;
    break;
  }
  work->effect = btlEffectAllocEntry(work->resource);
  return;
}

/* measured: propagation off keeps retail's order of loading the index argument before the
 * value argument. */
#pragma opt_propagation off
/* Update predicate of formation packet 0x301: waits until the formation is loaded, ends at once when the effect
 * node's alpha is 0, and otherwise lets the node run until the formation's duration (or flag) passes. */
// FUN_002bad60
u32 btlFormationUpdatePacket(void* workData)
{
    BtlFormationEffectWork * work = workData;
  BtlEffectNode *effect;
  short side;
  int duration;
  u16 functionIndex;
  BtlUnit* sourceUnit;
  BtlUnit* targetUnit;

  if (btlFormationIsLoaded(work->formation) == 0)
    return 0;
  effect = work->effect;
  if ((effect->color & 0xff000000) == 0) {
    return 1;
  }
  functionIndex = work->side;
  duration = btlFormationGetSideLifetime(work->formation, functionIndex);
  if ((effect->flags & BTLEFFECT_NODE_FLAG_FROZEN) == 0) {
    if ((int)work->elapsed >= duration * 2 - 0xd) {
      effect->flags = effect->flags | BTLEFFECT_NODE_FLAG_FADE_OUT;
      return 0;
    }
    if (work->elapsed == 0) {
      u32 flags = work->flags;
      if ((flags & 0xc00) != 0xc00) {
        side = work->side;
        switch (side) {
        case 0:
          sourceUnit = work->source;
          targetUnit = work->target;
          break;
        case 1:
          sourceUnit = work->target;
          targetUnit = work->source;
          break;
        }
        effect->formation = (u8*)btlFormationCreateWork(work->formation, side, sourceUnit, targetUnit, flags);
        effect->flags = effect->flags | (BTLEFFECT_NODE_FLAG_DRAW | BTLEFFECT_NODE_FLAG_UPDATE);
      }
    }
    work->elapsed = work->elapsed + 2;
  }
  return 0;
}
#pragma opt_propagation reset

#pragma opt_lifetimes reset
/* W367 measured: opt_propagation off nd2117 -> 2094, object 3236/3248; baseline object 3248/3248. */
// FUN_002baec0
u32 btlFormationIsDurationElapsed(void* workData)
{
    BtlFormationEffectWork* work = workData;
  s32 duration;

  if (!btlFormationIsLoaded(work->formation)) {
    return false;
  }
  duration = btlFormationGetBlockDuration(work->formation, work->side);
  duration <<= 1;
  if (duration < 1) {
    duration = 2;
  }
  return duration <= (int)work->elapsed;
}

// FUN_002baf30
void btlFormationRelease(void* workData)
{
  BtlFormationEffectWork* work = workData;
  btlEffectFreeEntry(work->resource, work->effect);
  btlFormationReleaseState(work->formation);
  work->source->packetCount = work->source->packetCount + -1;
  work->target->packetCount = work->target->packetCount + -1;
}

// FUN_002baf90
BtlPacket* btlFormationCreatePacket(BtlFormationState* formation, BtlUnit* sourceUnit, BtlUnit* targetUnit, u16 side, u32 flags)
{
  BtlFormationEffectWork* work;
  BtlPacket* packet;

  packet = btlPacketCreate(BTLEFFECT_PACKET_FORMATION, 0x20);
  packet->flags = packet->flags & 0xef;
  packet->initFunc = btlFormationInitPacket;
  packet->updateFunc = btlFormationUpdatePacket;
  packet->conditionFunc = btlFormationIsDurationElapsed;
  packet->destroyFunc = btlFormationRelease;
  work = packet->workData;
  work->formation = formation;
  work->source = sourceUnit;
  work->target = targetUnit;
  work->side = side;
  work->flags = flags;
  return packet;
}

#pragma opt_propagation reset
// FUN_002bb050
void btlFormationInitSelfEffectPacket(void* workData)
{
    BtlFormationHoldWork* work = workData;
  work->elapsed = 0;
  btlFormationRetainState(work->formation);
  work->unit->packetCount = work->unit->packetCount + 1;
  work->effect = btlEffectAllocEntry(work->unit->effectPool);
  return;
}

/* Update of the formation hold packet. */
// FUN_002bb0b0
u32 btlFormationUpdateSelfEffectPacket(void* workData)
{
    BtlFormationHoldWork* work = workData;
  BtlEffectNode* node;
  s32 timeout;
  BtlPacket* waitResult;

  if (btlFormationIsLoaded(work->formation) == 0) {
    return 0;
  }
  node = work->effect;
  if ((node->color & 0xff000000) == 0) {
    return 1;
  }
  if ((node->flags & BTLEFFECT_NODE_FLAG_FROZEN) == 0) {
    if ((work->flags & 0x4000) == 0) {
      timeout = btlFormationGetSideLifetime(work->formation, 0);
      timeout = timeout << 1;
    }
    else {
      timeout = work->elapsed + 1;
    }
    if (((work->duration != 0 && (s32)work->elapsed >= work->duration * 2 - 13) ||
         (work->waitUID != 0 &&
          ((waitResult = btlPacketFindWaitTargetByUid(work->waitUID, 0x3fffffffffffffff)) == 0))) ||
        (timeout != 0 && (s32)work->elapsed >= timeout)) {
      if ((work->flags & 0x2000) != 0) {
        work->effect->fadeStep = 4;
      }
      work->effect->flags = work->effect->flags | BTLEFFECT_NODE_FLAG_FADE_OUT;
      return 0;
    }
    if (work->elapsed == 0) {
      node->formation = (u8*)btlFormationCreateWork(work->formation, 0, work->unit, work->unit, work->flags);
    }
    else if (work->elapsed == 2) {
      node->flags = node->flags | (BTLEFFECT_NODE_FLAG_DRAW | BTLEFFECT_NODE_FLAG_UPDATE | BTLEFFECT_NODE_FLAG_FADE_IN);
      node->color = node->color & 0xffffff;
    }
    work->elapsed = work->elapsed + 2;
  }
  return 0;
}

// FUN_002bb290
void btlFormationDestroySelfEffectPacket(void* workData)
{
    BtlFormationHoldWork* work = workData;
  btlEffectFreeEntry(work->unit->effectPool, work->effect);
  btlFormationReleaseState(work->formation);
  work->unit->packetCount = work->unit->packetCount + -1;
  return;
}

// FUN_002bb2f0
BtlPacket* btlFormationCreateSelfEffectPacket(BtlFormationState* formation, BtlUnit* unit, u32 duration, u64 waitUID, u16 flags)
{
  BtlFormationHoldWork *work;
  BtlPacket* packet;
  packet = btlPacketCreate(BTLEFFECT_PACKET_SELFEFFECT,0x28);
  packet->flags = packet->flags & 0xef;
  packet->initFunc = btlFormationInitSelfEffectPacket;
  packet->updateFunc = btlFormationUpdateSelfEffectPacket;
  packet->destroyFunc = btlFormationDestroySelfEffectPacket;
  work = (BtlFormationHoldWork*)packet->workData;
  work->formation = formation;
  work->unit = unit;
  work->duration = duration;
  work->waitUID = waitUID;
  work->flags = flags;
  return packet;
}

/* Camera-state work records use the retail 64-bit pair layout. */
#ifndef BTLCAMERA_GHIDRA_PAIR
#endif


// Restored five retail camera-frame quaternion calls omitted by the raw decompilation.
// These calls update the frame orientation in each camera-state path before final setup.
// The surrounding scalar temporaries remain structurally incomplete and are retained.
// The resulting object is intentionally still NONMATCHING while this reconstruction continues.
//


/* W367 measured: opt_lifetimes on + opt_propagation off nd3478 -> 3394, object 4308/4624; baseline object 4464/4624. */



/* Retail 0x2AC920 recovery: frame slots 0x20-0x158 hold the camera/target
 * poses, six world vectors, four 2-D helper pairs, and scalar intermediates.
 * Restored retail calls are at 0x4d8, 0x514, 0x52c, 0x604, 0x61c, and 0x62c. */




#pragma opt_propagation reset
#pragma opt_lifetimes reset
/* W367 measured: opt_propagation off nd1247 -> 1240, object 1632/1648; baseline object 1648/1648. */

/* W331: removing the immediately overwritten local store and disabling dead-assignment folding measured 1780B/nd889 baseline; 1772B/nd965 without the pragma; 1768B/nd551 with it (window 1776B). */
#pragma opt_dead_assignments off
#pragma opt_dead_assignments reset
#pragma opt_propagation reset











/* W367 measured: opt_propagation off nd797 -> 635, object 1044/1088; baseline object 1068/1088. */







/* W367 measured: opt_lifetimes on nd849 -> 848, object 2108/2112; baseline object 2108/2112. */

/* Retail 0x2AEF80-0x2AF7E0: retain the measured framing frame slots as real aggregates. */

#pragma opt_lifetimes reset
/* W367 measured: opt_lifetimes on + opt_propagation off nd1499 -> 1485, object 2060/2160; baseline object 2100/2160. */





#pragma opt_propagation reset

/* Recovered battle-misc harvest: 0x002A3A80-0x002A4C20 */






/* Recovered battle-misc harvest: 0x002A32F0-0x002A4690 */












/* W367 measured: opt_loop_invariants on nd279 -> 211, object 1052/1056; baseline object 1052/1056. */
