#include "rw/std/math.h"
#include "include_asm.h"
#include "rw/rwplcore.h"
#include "Battle/btlUnit.h"
#include "Battle/btlActorRecord.h"
#include "Battle/btlTargetGeometry.h"
#include "Battle/btlPacketCreators.h"
#include "Battle/btlFormation.h"
#include "Battle/btlPacket.h"
#include "Battle/battle.h"
#include "Battle/btlAction.h"
#include "Battle/btlBoss.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Graphics/Model/mdlFile.h"
#include "h_cdvd.h"
#include "Kernel/Kwln/kwln.h"
#include "Battle/btlUnitTwinTypes.h"
#include "Battle/btlUnitColorVu.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Main/g_data.h"
#include "Graphics/Model/mdlEffect.h"
#include "Battle/btlBossElizabeth.h"
#include "Battle/btlEffect.h"
#include "Battle/btlMain.h"
#include "GameIds/personaIds.h"
#include "Battle/btlOrder.h"
#include "Graphics/Effect/effMisc.h"
#include "libc.h"
#include "libm.h"
#include "GameIds/charIds.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "pcId.h"
#include "Graphics/Model/mdlCueTypes.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

typedef struct BtlUnitPacketReturnToIdleAnim
{
    BtlUnit* unit; // 0x00
    u16 blendFrameCount;     // 0x04. Blend frame count handed to btlUnitAnimate as its third argument (not a frame to seek to)
    u8 unkData[0x02];
} BtlUnitPacketReturnToIdleAnim;
extern const u8 gBtlUnitAnimIndexTable[3][26];
extern const u8 gBtlMitsuruAttackHitFrames[];
/* Three s16 entries for ids 4..6: btlUnitAnimCategory returns -1 for every other id and btlUnitGetAttackPartCount returns before the table read in that case,
 * so 0x9830 is the first element that can be read. Small data, which is why retail reaches it with `addiu $v0,$gp,-0x67d8`. */
extern s16 gBtlMitsuruAttackPartCounts[3];
typedef struct BtlUnitPacketResource
{
    BtlUnit* unit;
    u16 type;
    u16 id;
    u16 flags;
    u8 unkData[2];
    u32 state;
} BtlUnitPacketResource;
extern void btlTargetRemoveUnitObstacle(BtlUnit* unit);
extern void mdlClearSpecialTransparency(Model* mdl);
extern void effMiscDrawScreenColor(const RwRGBA* color, u32 saveAndRestoreRenderState);
extern void mdlDraw(Model* mdl);
typedef struct BtlUnitSortEntry
{
    u8 unused0000[0x128]; // the BtlUnit snapshot that the sort helper copies whole; only mdl is read afterwards
    Model* mdl;
} BtlUnitSortEntry;




static u32 sNextId = 1; // 007cc51c

static f32 sBtlUnitLookAtBlendRot = 0.3f; // 007cad7c: the blend factor of the look-at deactivate packet's mdlLookAtSetBlendRotFactor calls (the same 0.3 as below, pooled separately)
static f32 sBtlUnitLookAtBlend = 0.3f;    // 007cb080: the same 0.3 as above, pooled again by the look-at code
static f32 sBtlUnitShakeDecay = 0.825f;   // 007cae10

/* The float epsilon is stored in EE small data. */
static f32 sBtlPathTurnEpsilon = 0.05f;
static const RwV3d sPathUp = {0.0f, 1.0f, 0.0f};
static const RwV3d sPathForward = {0.0f, 0.0f, 1.0f};


BtlPacket* btlUnitCreateSideShakePacket(BtlUnit* unit, f32 value);
BtlPacket* btlUnitCreateArcMovePacket(BtlUnit* unit, s32 duration);
BtlPacket* btlUnitCreateEnmDodgeAnimPacket(BtlUnit* unit, s32 unused);
void MT_Scene_DestroyRes(u16 resTypeId);

typedef struct BtlUnitPacketBackstep
{
    RwV3d origin;          // 0x00
    RwV3d displacement;    // 0x0c
    BtlUnit* unit;         // 0x18
    u16 stepTimeDivisor;   // 0x1c
    u16 counter;           // 0x1e
    f32 phase;             // 0x20
} BtlUnitPacketBackstep;

void btlPacketResetUnit(BtlUnit* unit);
u32 btlBossTryOverrideFocusPositionStub(BtlUnit* unit, RwV3d* target);
s16 btlUnitGetModelAnimFrameCount(BtlUnit* unit, u16 id, f32 scale);
s16 btlUnitGetAnimIndex(BtlUnit* unit, u16 id);
s16 btlUnitGetModelAnimFrameCount(BtlUnit* unit, u16 id, f32 scale);
f32 btlBossGetAnimReachTargetOffset(const BtlUnit* actor, const BtlUnit* target, u16 mode);
u32 btlUnitUpdateBackstepPacket(void* work);
u32 mdlAnimHasEntry(Model* mdl, u16 slotIdx, s16 id);
s16 btlUnitGetCurrentAnimId(BtlUnit* unit);
u32 btlUnitMatchesIdleAnimId(BtlUnit* unit);
u32 btlUnitIsPlayingMoveAnim(BtlUnit* unit);
void btlUnitSetAnimFrame(BtlUnit* unit, s32 frame);

// 12 bytes
typedef struct BtlUnitPacketResNullifiedAnim
{
    BtlUnit* unit; // 0x00
    f32 amplitude;     // 0x04
    u32 counter;   // 0x08
} BtlUnitPacketResNullifiedAnim;

void btlUnitInitSideShakePacket(void* work);
u32 btlUnitUpdateSideShakePacket(void* work);
void btlUnitDestroySideShakePacket(void* work);

// 24 bytes
typedef struct BtlUnitPacketArcMove
{
    RwV3d pos;     // 0x00
    BtlUnit* unit; // 0x0c
    u16 duration;    // 0x10
    u16 counter;    // 0x12
    f32 phase;     // 0x14
} BtlUnitPacketArcMove;

void btlUnitInitArcMovePacket(void* work);
u32 btlUnitUpdateArcMovePacket(void* work);
void btlUnitDestroyArcMovePacket(void* work);

// 16 bytes
typedef struct BtlUnitPacketEnmDodgeAnim
{
    BtlUnit* unit; // 0x00
    s32 counter;     // 0x04
    f32 phase;     // 0x08
    f32 step;      // 0x0c
} BtlUnitPacketEnmDodgeAnim;

void btlUnitInitEnmDodgeAnimPacket(void* work);
u32 btlUnitUpdateEnmDodgeAnimPacket(void* work);
void btlUnitDestroyEnmDodgeAnimPacket(void* work);

// 4 bytes
typedef struct BtlUnitPacketWaitIdleAnim
{
    BtlUnit* unit; // 0x00
} BtlUnitPacketWaitIdleAnim;

void btlUnitInitWaitIdleAnimPacket(void* work);
u32 btlUnitUpdateWaitIdleAnimPacket(void* work);
void btlUnitDestroyWaitIdleAnimPacket(void* work);

// 8 bytes
typedef struct BtlUnitPacketSetAnimFrame
{
    BtlUnit* unit; // 0x00
    s16 frame;     // 0x04. Animation frame to start from
    u8 unkData[0x02];
} BtlUnitPacketSetAnimFrame;

void btlUnitInitSetAnimFramePacket(void* work);
u32 btlUnitUpdateSetAnimFramePacket(void* work);
void btlUnitDestroySetAnimFramePacket(void* work);

// 16 bytes
typedef struct BtlUnitPacketAnimBlend
{
    BtlUnit* unit; // 0x00
    u16 blendFrameCount; // 0x04. Blend frame count handed to btlUnitAnimate (same slot as BtlUnitSpeedWork.blendFrameCount)
    f32 speed;     // 0x08. Playback speed handed to btlUnitAnimate
    u16 mode;      // 0x0c. Animation mode handed to btlUnitAnimate (BtlUnit.animMode)
} BtlUnitPacketAnimBlend;

void btlUnitInitAnimBlendPacket(void* work);
u32 btlUnitUpdateAnimBlendPacket(void* work);
void btlUnitDestroyAnimBlendPacket(void* work);

// 16 bytes
typedef struct BtlUnitPacketModel
{
    BtlUnit* unit; // 0x00
    u16 type;      // 0x04. See enum 'ModelType'
    u16 id;        // 0x06
    u16 flags;     // 0x08
    u8 unkData[0x02];
    HCdvd* cdvd;   // 0x0c
} BtlUnitPacketModel;

void btlUnitInitModelPacket(void* work);
u32 btlUnitUpdateModelPacket(void* work);
void btlUnitDestroyModelPacket(void* work);

// 4 bytes
typedef struct BtlUnitPacketResRelease
{
    BtlUnit* unit; // 0x00
} BtlUnitPacketResRelease;

void btlUnitInitResReleasePacket(void* work);
u32 btlUnitUpdateResReleasePacket(void* work);
void btlUnitDestroyResReleasePacket(void* work);

// 20 bytes
typedef struct BtlUnitPacketColorFade
{
    BtlUnit* unit; // 0x00
    u32 startCol;  // 0x04
    u32 targetCol; // 0x08
    s16 alphaDuration; // 0x0c
    s16 rgbDuration;   // 0x0e
    u8 mode;       // 0x10
    u8 flags;      // 0x11
    s16 counter;   // 0x12
} BtlUnitPacketColorFade;

void btlUnitInitColorFadePacket(void* work);
u32 btlUnitUpdateColorFadePacket(void* work);
void btlUnitDestroyColorFadePacket(void* work);

// 4 bytes
typedef struct BtlUnitPacketUnitPtr
{
    BtlUnit* unit; // 0x00
} BtlUnitPacketUnitPtr;

void btlUnitInitShowPacket(void* work);
u32 btlUnitUpdateShowPacket(void* work);
void btlUnitDestroyShowPacket(void* work);

void btlUnitInitHidePacket(void* work);
u32 btlUnitUpdateHidePacket(void* work);
void btlUnitDestroyHidePacket(void* work);

void btlUnitInitShowWeaponsPacket(void* work);
u32 btlUnitUpdateHideWeaponsPacket(void* work);
void btlUnitInitHideWeaponsPacket(void* work);
void btlUnitDestroyHideWeaponsPacket(void* work);
u32 btlUnitUpdateShowWeaponsPacket(void* work);
void btlUnitDestroyShowWeaponsPacket(void* work);

void btlUnitInitClearEffectFlagsPacket(void* work);
u32 btlUnitUpdateClearEffectFlagsPacket(void* work);
void btlUnitDestroyClearEffectFlagsPacket(void* work);
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

// FUN_0027f650
void btlUnitSetPos(BtlUnit* unit, const RwV3d* pos)
{
    unit->pos = *pos;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
}

// FUN_0027f680
void btlUnitSetRot(BtlUnit* unit, const RtQuat* rot)
{
    if (!(unit->flags3 & BTLUNIT_FLAG3_NOROT))
    {
        unit->rot = *rot;
        unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
    }
}

// FUN_0027f6d0
void btlUnitSetRotFromMat(BtlUnit* unit, const RwMatrix* mat)
{
    RtQuatConvertFromMatrix(&unit->rot, mat);
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
}

// FUN_0027f710
void btlUnitSetScale(BtlUnit* unit, f32 scale)
{
    unit->scale = scale;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
}

// FUN_0027f730
void btlUnitSetColor(BtlUnit* unit, RwRGBA col)
{
    unit->cols[BTLUNIT_COL_MAIN] = col;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
}

// FUN_0027f770
void btlUnitSetFlags(BtlUnit* unit, u16 flags)
{
    unit->flags |= flags;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
}

// FUN_0027f790
void btlUnitClearFlags(BtlUnit* unit, u16 flags)
{
    unit->flags &= ~flags;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
}

/* Get a unit's home cell position, the point it faces/looks at, and the rotation from one to the other. */
// FUN_0027f7c0
void btlUnitGetHomeAndFocus(BtlUnit* unit, RwV3d* outGridPos, RtQuat* outFacing, RwV3d* outTargetPos)
{
    RwV3d base;
    RwV3d target;
    base.x = unit->cellX * 25 - 0x6d6;
    base.y = unit->pos.y;
    base.z = unit->cellZ * 25 - 0x6d6;
    if (outGridPos != NULL)
    {
        *outGridPos = base;
    }
    if (outTargetPos != NULL || outFacing != NULL)
    {
        switch (unit->genus)
        {
        case UNIT_GENUS_PC:
            btlUnitGetGroupBounds(UNIT_GENUS_MASK_EC, 1, &target, 0, 0, 1);
            break;
        case UNIT_GENUS_EC:
            if (btlBossTryOverrideFocusPositionStub(unit, &target) != 1)
            {
                btlUnitGetGridSphereCenter(gBtl->actionList.head->unit, &target);
            }
            break;
        }
        if (outTargetPos != NULL)
        {
            *outTargetPos = target;
        }
        if (outFacing != NULL)
        {
            btlTargetBlendVectors(outFacing, &base, &target);
        }
    }
}

// FUN_0027f930
RwRGBA* btlUnitGetDrawColor(BtlUnit* unit)
{
    return &unit->drawColor;
}

/* Places UNIT relative to SOURCE: modes 0 and 1 offset it by the character record's placement row (scaled, rotated by the source's
 * facing, from its sphere centre on the ground plane); mode 2 stands it in front of TARGET at the reach distance plus 50.
 * Old-style definition: retail narrows tableIndex at its use (andi before btlUnitGetAnimReach) and mode before the compare, while the
 * caller btlFormationUpdatePlacePersonaPacket passes its sign-extended s16 category unnarrowed - the promoted-int calling convention of a K&R
 * definition with u16/u8 parameters (a u16 prototype adds the caller's mask; an s32 one drops the callee's). No float parameters. */
// FUN_0027F940
void btlUnitComputePlacement(unit, source, target, tableIndex, position, rotationOut, mode)
    BtlUnit* unit;
    BtlUnit* source;
    BtlUnit* target;
    s32 tableIndex;
    RwV3d* position;
    RtQuat* rotationOut;
    u8 mode;
{
    u16 charId;
    f32 distance;
    f32 scale;
    f32 offsetX;
    f32 offsetZ;
    RwV3d direction;
    RwV3d point;
    RwV3d scaled;
    RwV3d center;
    RtQuat rotation;

    charId = unit->charId;

    if (mode != 2)
    {
        if (rotationOut != NULL)
        {
            *rotationOut = source->rot;
        }
        if (position != NULL)
        {
            btlUnitGetSphereWorldCenter(source, &center);
            center.y -= source->height * source->scale * 0.5f;
            point.x = (f32)gBtlPersonaActorRecords[charId].placement[mode][0];
            point.y = (f32)gBtlPersonaActorRecords[charId].placement[mode][1];
            point.z = (f32)gBtlPersonaActorRecords[charId].placement[mode][2];
            scaled.x = point.x * unit->scale;
            scaled.y = point.y * unit->scale;
            scaled.z = point.z * unit->scale;
            RtQuatTransformVectors(&point, &scaled, 1, &source->rot);
            position->x = point.x + center.x;
            position->y = point.y + center.y;
            position->z = point.z + center.z;
        }
    }
    else
    {
        btlUnitGetSphereCenterTowardTarget(target, source, &center);
        distance = btlUnitGetAnimReach(unit, target, tableIndex);
        distance += 50.0f;
        btlTargetBlendVectors(&rotation, &source->pos, &center);
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &rotation);
        offsetX = direction.x * distance;
        offsetZ = direction.z * distance;
        scale = (f32)gBtlPersonaActorRecords[charId].placement[0][0];
        scale *= unit->scale;
        RtQuatTransformVectors(&direction, &gBtlAxisX, 1, &rotation);
        direction.x *= scale;
        direction.y *= scale;
        direction.z *= scale;
        offsetX += direction.x;
        offsetZ += direction.z;
        point.x = center.x + offsetX;
        point.z = center.z + offsetZ;
        point.y = 0.0f;
        if (position != NULL)
        {
            *position = point;
        }
        if (rotationOut != NULL)
        {
            btlTargetBlendVectors(rotationOut, &point, &center);
        }
    }
}

/* W389 measured: opt_propagation off (replacing prior loop-invariants scope) nd871->862, object 1176/1232 -> 1168/1232. */
// FUN_0027FC80
#pragma optimization_level 1
#pragma tailcall on
u32 btlUnitGetPersonaAlphaColor(BtlUnit* unit)
{
    BtlUnit* source;
    u32 charId;
    const BtlCharRecord* records;

    source = unit;
    if (unit->genus != UNIT_GENUS_PS)
    {
        return 0xffffffff;
    }
    charId = source->charId;
    if (charId == PERSONA_CERBERUS)
    {
        return 0xffffffff;
    }

    records = gBtlPersonaActorRecords;
    return ((u32)records[charId].personaAlpha << 24) | 0xffffff;
}

#pragma tailcall off
#pragma optimization_level 2

// FUN_0027FCF0
void btlUnitFaceTarget(BtlUnit* unit, const RwV3d* target)
{
    RtQuat rotation;

    btlTargetBlendVectors(&rotation, &unit->pos, target);
    if ((unit->flags3 & BTLUNIT_FLAG3_NOROT) == 0)
    {
        unit->rot = rotation;
        unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
    }
    btlUnitDisableLookAt(unit);
}

// FUN_0027fd70
void btlUnitInitPosRotColPacket(void* work)
{
    BtlUnitPacketPosRotCol* packet;

    packet = (BtlUnitPacketPosRotCol*)work;

    packet->unit->packetCount++;
}

/* Update of the position/rotation/colour packet: copies the packet's position (flag SETPOS), rotation (SETROT, unless
 * the unit is flagged NOROT) and colour (SETCOL) into the unit and marks it dirty. */
// FUN_0027fd90
u32 btlUnitUpdatePosRotColPacket(void* work)
{
    BtlUnitPacketPosRotCol* packet;
    BtlUnit* unit;

    packet = (BtlUnitPacketPosRotCol*)work;

    if (packet->flags & BTLUNIT_POSROTCOL_FLAG_SETPOS)
    {
        unit = packet->unit;

        unit->pos = packet->pos;
        unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
    }

    if (packet->flags & BTLUNIT_POSROTCOL_FLAG_SETROT && 
        !(packet->unit->flags3 & BTLUNIT_FLAG3_NOROT))
    {
        unit = packet->unit;

        unit->rot = packet->rot;
        unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
    }

    if (packet->flags & BTLUNIT_POSROTCOL_FLAG_SETCOL)
    {
        BtlUnit* colUnit;

        colUnit = packet->unit;

        colUnit->cols[BTLUNIT_COL_MAIN] = packet->col;
        colUnit->flags2 |= BTLUNIT_FLAG2_DIRTY;
    }

    return 1;
}
/* W389 measured: opt_dead_assignments off nd246->245, object 528/528 -> 528/528. */
// FUN_0027fe70
void btlUnitDestroyPosRotColPacket(void* work)
{
    BtlUnitPacketPosRotCol* packet;

    packet = (BtlUnitPacketPosRotCol*)work;

    packet->unit->packetCount--;
}

/* Create the packet that sets a unit's position, rotation and colour; each non-NULL argument is stored and flagged. */
// FUN_0027fe90
BtlPacket* btlUnitCreatePosRotColPacket(BtlUnit* unit, const RwV3d* pos, const RtQuat* rot, const RwRGBA* col)
{
    BtlPacket* packet;
    BtlUnitPacketPosRotCol* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_POSROTCOL, sizeof(BtlUnitPacketPosRotCol));

    packet->initFunc = btlUnitInitPosRotColPacket;
    packet->updateFunc = btlUnitUpdatePosRotColPacket;
    packet->destroyFunc = btlUnitDestroyPosRotColPacket;

    work = (BtlUnitPacketPosRotCol*)packet->workData;

    work->unit = unit;
    work->flags = 0;

    if (pos != NULL)
    {
        work->pos = *pos;
        work->flags |= BTLUNIT_POSROTCOL_FLAG_SETPOS;
    }

    if (rot != NULL)
    {
        work->rot = *rot;
        work->flags |= BTLUNIT_POSROTCOL_FLAG_SETROT;
    }

    if (col != NULL)
    {
        work->col = *col;
        work->flags |= BTLUNIT_POSROTCOL_FLAG_SETCOL;
    }

    return packet;
}

// FUN_0027ffb0
void btlUnitGetSphereWorldCenter(BtlUnit* unit, RwV3d* dst)
{
    RwV3d scaledCenter;
    RwV3d rotatedCenter;

    scaledCenter.x = unit->sphereCenter.x * unit->scale;
    scaledCenter.y = unit->sphereCenter.y * unit->scale;
    scaledCenter.z = unit->sphereCenter.z * unit->scale;

    RtQuatTransformVectors(&rotatedCenter, &scaledCenter, 1, &unit->rot);

    dst->x = rotatedCenter.x + unit->pos.x;
    dst->y = rotatedCenter.y + unit->pos.y;
    dst->z = rotatedCenter.z + unit->pos.z;
}

// FUN_00280050
void btlUnitGetGridSphereCenter(BtlUnit* unit, RwV3d* dst)
{
    RwV3d scaledCenter;
    RwV3d rotatedCenter;

    scaledCenter.x = unit->sphereCenter.x * unit->scale;
    scaledCenter.y = unit->sphereCenter.y * unit->scale;
    scaledCenter.z = unit->sphereCenter.z * unit->scale;

    RtQuatTransformVectors(&rotatedCenter, &scaledCenter, 1, &unit->rot);

    dst->x = rotatedCenter.x + (unit->cellX * 25 - 0x6d6);
    dst->y = rotatedCenter.y + unit->pos.y;
    dst->z = rotatedCenter.z + (unit->cellZ * 25 - 0x6d6);
}

// FUN_00280130
void btlUnitGetAnimBoundsWorldCenter(BtlUnit* unit, RwV3d* outPosition)
{
    const BtlActorGeometry* bounds;
    RwV3d scaled;
    RwV3d transformed;
    f32 centerY;
    f32 centerZ;
    f32 centerX;

    bounds = btlUnitGetActorGeometry(unit, 0);
    centerY = bounds->center[1];
    centerZ = bounds->center[2];
    centerX = bounds->center[0];
    scaled.x = centerX * unit->scale;
    scaled.y = centerY * unit->scale;
    scaled.z = centerZ * unit->scale;
    RtQuatTransformVectors(&transformed, &scaled, 1, &unit->rot);
    outPosition->x = transformed.x + unit->pos.x;
    outPosition->y = transformed.y + unit->pos.y;
    outPosition->z = transformed.z + unit->pos.z;
}

// FUN_00280200
void btlUnitModelOffsetToWorld(BtlUnit* unit, const s16* offset, RwV3d* out)
{
    RwV3d scaled;
    RwV3d transformed;
    f32 y;
    f32 z;
    f32 x;
    y = offset[1];
    z = offset[2];
    x = offset[0];
    scaled.x = x * unit->scale;
    scaled.y = y * unit->scale;
    scaled.z = z * unit->scale;
    RtQuatTransformVectors(&transformed, &scaled, 1, &unit->rot);
    out->x = transformed.x + unit->pos.x;
    out->y = transformed.y + unit->pos.y;
    out->z = transformed.z + unit->pos.z;
}

// FUN_002802D0
void btlUnitGetSphereCenterTowardTarget(BtlUnit* unit, BtlUnit* target, RwV3d* outPosition)
{
    RtQuat rotation;
    RwV3d scaled;
    RwV3d transformed;

    btlTargetBlendVectors(&rotation, &unit->pos, &target->pos);
    scaled.x = unit->sphereCenter.x * unit->scale;
    scaled.y = unit->sphereCenter.y * unit->scale;
    scaled.z = unit->sphereCenter.z * unit->scale;
    RtQuatTransformVectors(&transformed, &scaled, 1, &rotation);
    outPosition->x = transformed.x + unit->pos.x;
    outPosition->y = transformed.y + unit->pos.y;
    outPosition->z = transformed.z + unit->pos.z;
}

// FUN_00280390
void btlUnitGetGeometry9CenterTowardTarget(BtlUnit* unit, BtlUnit* target, RwV3d* out)
{
    const BtlActorGeometry* bounds;
    RtQuat rotation;
    RwV3d scaled;
    RwV3d transformed;
    f32 centerY;
    f32 centerZ;
    f32 centerX;
    btlTargetBlendVectors(&rotation, &unit->pos, &target->pos);
    bounds = btlUnitGetActorGeometry(unit, 9);
    centerY = bounds->center[1];
    centerZ = bounds->center[2];
    centerX = bounds->center[0];
    scaled.x = centerX * unit->scale;
    scaled.y = centerY * unit->scale;
    scaled.z = centerZ * unit->scale;
    RtQuatTransformVectors(&transformed, &scaled, 1, &rotation);
    out->x = transformed.x + unit->pos.x;
    out->y = transformed.y + unit->pos.y;
    out->z = transformed.z + unit->pos.z;
}

// FUN_00280480
void btlUnitGetGridSphereCenterTowardTarget(BtlUnit* unit, BtlUnit* target, RwV3d* outPosition)
{
    RtQuat rotation;
    RwV3d scaled;
    RwV3d transformed;

    btlTargetBlendVectors(&rotation, &unit->pos, &target->pos);
    scaled.x = unit->sphereCenter.x * unit->scale;
    scaled.y = unit->sphereCenter.y * unit->scale;
    scaled.z = unit->sphereCenter.z * unit->scale;
    RtQuatTransformVectors(&transformed, &scaled, 1, &rotation);
    outPosition->x = transformed.x + (unit->cellX * 25 - 0x6d6);
    outPosition->y = transformed.y + unit->pos.y;
    outPosition->z = transformed.z + (unit->cellZ * 25 - 0x6d6);
}

/* World position of a unit's centre (model helper 0, else its sphere centre). */
// FUN_00280580
void btlUnitGetModelCenterWorld(BtlUnit* unit, RwV3d* out)
{
    RwV3d inactiveScaled;
    RwV3d inactiveTransformed;
    RwV3d scaled;
    RwV3d transformed;
    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) == 0)
    {
        inactiveScaled.x = unit->sphereCenter.x * unit->scale;
        inactiveScaled.y = unit->sphereCenter.y * unit->scale;
        inactiveScaled.z = unit->sphereCenter.z * unit->scale;
        RtQuatTransformVectors(&inactiveTransformed, &inactiveScaled, 1, &unit->rot);
        out->x = inactiveTransformed.x + unit->pos.x;
        out->y = inactiveTransformed.y + unit->pos.y;
        out->z = inactiveTransformed.z + unit->pos.z;
        return;
    }
    if (mdlGetHelperPosition(unit->mdl, 0, out) != 0)
    {
        return;
    }
    scaled.x = unit->sphereCenter.x * unit->scale;
    scaled.y = unit->sphereCenter.y * unit->scale;
    scaled.z = unit->sphereCenter.z * unit->scale;
    RtQuatTransformVectors(&transformed, &scaled, 1, &unit->rot);
    out->x = transformed.x + unit->pos.x;
    out->y = transformed.y + unit->pos.y;
    out->z = transformed.z + unit->pos.z;
}

// FUN_002806D0
void btlUnitGetHudAnchor(BtlUnit* unit, RwV3d* outPosition)
{
    RwV3d scaled;
    RwV3d transformed;

    scaled.x = unit->sphereCenter.x * unit->scale;
    scaled.y = unit->sphereCenter.y * unit->scale;
    scaled.z = unit->sphereCenter.z * unit->scale;
    RtQuatTransformVectors(&transformed, &scaled, 1, (&unit->rot));
    outPosition->x = transformed.x + unit->pos.x;
    outPosition->y = transformed.y + unit->pos.y;
    outPosition->z = transformed.z + unit->pos.z;
    outPosition->y += unit->height * unit->scale * 0.1f;
}

// FUN_002807A0
void btlUnitGetStatusMarkerPoint(BtlUnit* unit, RwV3d* outPosition)
{
    RwV3d scaled;
    RwV3d transformed;

    scaled.x = unit->sphereCenter.x * unit->scale;
    scaled.y = unit->sphereCenter.y * unit->scale;
    scaled.z = unit->sphereCenter.z * unit->scale;
    RtQuatTransformVectors(&transformed, &scaled, 1, &unit->rot);
    outPosition->x = transformed.x + unit->pos.x;
    outPosition->y = transformed.y + unit->pos.y;
    outPosition->z = transformed.z + unit->pos.z;
    outPosition->y += unit->height * unit->scale * 0.25f;
}
/* Loop-invariant hoisting preserves the group masks and projected center (nd 897 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00280870
f32 btlUnitGetGroupBounds(u32 genusMask, u32 excludedFlags3, RwV3d* outCenter, f32* outTop,
                  f32* outBottom, u32 options)
{
    RwV3d center;
    RwV3d sum;
    RwV3d delta;
    RwV3d firstScaled;
    RwV3d firstRotated;
    RwV3d secondScaled;
    RwV3d secondRotated;
    BtlUnit* unit;
    BtlUnit* singleUnit;
    u32 genus;
    u32 count;
    u16 mask;
    u16 optionFlags;
    u32 useGrid;
    f32 radius;
    f32 top;
    f32 bottom;
    f32 extent;

    top = 0.0f;
    bottom = (f32)100000000;
    singleUnit = NULL;
    count = 0;
    sum = gZeroVector3;
    genus = 0;
    mask = genusMask;
    optionFlags = options;
    useGrid = optionFlags & 1;
    for (; genus < UNIT_GENUS_MAX; genus++) {
        if (mask & (1u << genus)) {
            for (unit = gBtl->unitLists[genus].head; unit != NULL; unit = unit->next) {
                u32 flags = unit->flags3;
                if ((flags & BTLUNIT_FLAG3_IN_BATTLE) && !(flags & excludedFlags3)) {
                    f32 x, y, z;
                    if (!useGrid) {
                        firstScaled.x = unit->sphereCenter.x * unit->scale;
                        firstScaled.y = unit->sphereCenter.y * unit->scale;
                        firstScaled.z = unit->sphereCenter.z * unit->scale;
                        RtQuatTransformVectors(&firstRotated, &firstScaled, 1, &unit->rot);
                        x = firstRotated.x + unit->pos.x;
                        y = firstRotated.y + unit->pos.y;
                        z = firstRotated.z + unit->pos.z;
                    } else {
                        x = (f32)(unit->cellX * 25 - 1750);
                        y = unit->sphereCenter.y * unit->scale + unit->pos.y;
                        z = (f32)(unit->cellZ * 25 - 1750);
                    }
                    sum.x += x;
                    sum.y += y;
                    sum.z += z;
                    extent = 0.5f * (unit->height * unit->scale) + y;
                    if (top < extent) {
                        top = extent;
                    }
                    if (!(bottom <= extent)) {
                        bottom = extent;
                    }
                    singleUnit = unit;
                    count++;
                }
            }
        }
    }
    if (count == 0) {
        return 0.0f;
    }
    if (count == 1) {
        center = sum;
        radius = singleUnit->sphereRadius * singleUnit->scale;
        extent = 0.5f * (singleUnit->height * singleUnit->scale);
        if (!(extent <= radius)) {
            radius = extent;
        }
    } else {
        f32 inverse = 1.0f / (f32)count;
        f32 centerY;
        f32 centerZ;
        u32 secondGenus;
        BtlUnit* candidate;

        center.x = sum.x * inverse;
        centerY = sum.y * inverse;
        center.y = centerY;
        centerZ = sum.z * inverse;
        center.z = centerZ;
        radius = 0.0f;
        for (secondGenus = 0; secondGenus < UNIT_GENUS_MAX; secondGenus++) {
            if (mask & (1u << secondGenus)) {
                for (candidate = gBtl->unitLists[secondGenus].head; candidate != NULL; candidate = candidate->next) {
                    u32 flags = candidate->flags3;
                    if ((flags & BTLUNIT_FLAG3_IN_BATTLE) && !(flags & excludedFlags3)) {
                        f32 x, y, z;
                        f32 horizontalDistance;
                        if (!useGrid) {
                            secondScaled.x = candidate->sphereCenter.x * candidate->scale;
                            secondScaled.y = candidate->sphereCenter.y * candidate->scale;
                            secondScaled.z = candidate->sphereCenter.z * candidate->scale;
                            RtQuatTransformVectors(&secondRotated, &secondScaled, 1, &candidate->rot);
                            x = secondRotated.x + candidate->pos.x;
                            z = secondRotated.z + candidate->pos.z;
                        } else {
                            x = (f32)(candidate->cellX * 25 - 1750);
                            z = (f32)(candidate->cellZ * 25 - 1750);
                        }
                        y = center.y;
                        delta.x = x - center.x;
                        y -= centerY;
                        delta.y = y;
                        delta.z = z - centerZ;
                        horizontalDistance = RwV3dLength(&delta);
                        extent = candidate->sphereRadius * candidate->scale + horizontalDistance;
                        if (!(extent <= radius)) {
                            radius = extent;
                        }
                        /* The radius pass also tallies each accepted unit in retail. */
                        count++;
                    }
                }
            }
        }
    }
    if (outCenter != NULL) {
        *outCenter = center;
    }
    if (outTop != NULL) {
        *outTop = top;
    }
    if (outBottom != NULL) {
        *outBottom = bottom;
    }
    return radius;
}
#pragma pop

/* Preserve the positive yaw wrap operand order (nd 2 -> 0). */
#pragma push
#pragma opt_arithtransformation off
// FUN_00280DA0
u32 btlUnitUpdateMovement(BtlUnit* unit)
{
    RwV3d position;
    RwV3d facing;
    RwV2d offset;
    RwV2d direction;
    RwV2d origin;
    RtQuat rotation;
    f32 turn;
    u16 movement = unit->movementFlags;
    if ((movement & BTLUNIT_MOVEMENTFLAGS_MOVE) && (movement & BTLUNIT_MOVEMENTFLAGS_PATH)) {
        BtlTargetRoute* route = &unit->route;
        s32 index = unit->route.cursor;
        s32 count = unit->route.count;
        f32 segmentLength = 0.0f;
        f32 distance = unit->movementStep;

        origin.x = unit->pos.x;
        origin.y = unit->pos.z;
        for (; index < count - 1; index++) {
            RwV2d* current;
            RwV2d* next;
            distance -= segmentLength;
            current = &route->points[index];
            next = current + 1;
            direction.x = current[1].x - origin.x;
            direction.y = current[1].y - origin.y;
            segmentLength = RwV2dNormalize(&direction, &direction);
            if (!(segmentLength < distance)) {
                break;
            }
            origin = *next;
        }
        if (unit->stateFlags & MOVE_PACKET_TELEPORT) {
            index = count - 1;
        }
        if (index < count - 1) {
            f32 x;
            f32 z;
            f32 left;
            f32 stop;

            offset.x = direction.x * distance;
            offset.y = direction.y * distance;
            x = origin.x + offset.x;
            z = origin.y + offset.y;
            /* Measure the stop distance from the start of this segment. */
            offset.x = origin.x - (route->points + count)[-1].x;
            offset.y = origin.y - (route->points + count)[-1].y;
            left = RwV2dLength(&offset);
            stop = unit->stoppingDistance;
            if (left < stop) {
                f32 travel = (left + distance) - stop;
                offset.x = direction.x * travel;
                offset.y = direction.y * travel;
                x = origin.x + offset.x;
                z = origin.y + offset.y;
                unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_MOVE;
                unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_PATH;
            }
            position.x = x;
            position.y = unit->pos.y;
            position.z = z;
            origin.x = x + direction.x;
            origin.y = z + direction.y;
            facing.x = origin.x;
            facing.y = position.y;
            facing.z = origin.y;
        } else {
            RwV2d* destination = &route->points[index];
            position.x = destination->x;
            position.y = unit->pos.y;
            position.z = destination->y;
            facing = position;
            unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_MOVE;
            unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_PATH;
        }
        unit->pos = position;
        unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
        route->cursor = index;
        unit->turnTargetPos = facing;
        unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_ROTATE;
    }
    if (unit->movementFlags & BTLUNIT_MOVEMENTFLAGS_ROTATE) {
        facing.x = unit->turnTargetPos.x - unit->pos.x;
        facing.z = unit->turnTargetPos.z - unit->pos.z;
        if ((facing.x != 0.0f || facing.z != 0.0f) && !(unit->flags3 & BTLUNIT_FLAG3_NOROT)) {
            f32 targetAngle;
            f32 currentAngle;
            f32 magnitude;

            targetAngle = gRadToDegFactor2 * atan2f(facing.x, facing.z);
            RtQuatTransformVectors(&facing, &sPathForward, 1, &unit->rot);
            currentAngle = gRadToDegFactor2 * atan2f(facing.x, facing.z);
            turn = targetAngle - currentAngle;
            magnitude = fabs(turn);
            if (!(magnitude <= sBtlPathTurnEpsilon) && !(unit->stateFlags & BTLUNIT_ROTATE_FLAG_SNAP)) {
                f32 angleStep;
                if (!(magnitude <= 180.0f)) {
                    if (!(turn <= 0.0f)) {
                        turn -= 360.0f;
                    } else {
                        turn = 360.0f + turn;
                    }
                }
                angleStep = turn / unit->turnDivisor;
                rotation = unit->rot;
                RtQuatRotate(&rotation, &sPathUp, angleStep, rwCOMBINEPOSTCONCAT);
            } else {
                RtQuatRotate(&rotation, &sPathUp, targetAngle, rwCOMBINEREPLACE);
                unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_ROTATE;
            }
            if (!(unit->flags3 & BTLUNIT_FLAG3_NOROT)) {
                unit->rot = rotation;
                unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
            }
        } else {
            unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_ROTATE;
        }
    }
    return 0;
}
#pragma pop
// FUN_00281270
u32 btlUnitIsMoving(BtlUnit* unit)
{
    return (unit->movementFlags & BTLUNIT_MOVEMENTFLAGS_MOVE) != 0;
}


// FUN_00281290
void btlUnitStopMoving(BtlUnit* unit)
{
    unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_MOVE;
}

// FUN_002812b0
void btlUnitStopRotating(BtlUnit* unit)
{
    unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_ROTATE;
}

/* Distance from its target at which the unit performs the animation (how close it must stand). */
// FUN_002812D0
f32 btlUnitGetAnimReach(BtlUnit* unit, BtlUnit* target, u16 id)
{
    const BtlUnitAnimInfo* animInfo;
    s16 animId;
    f32 offset;
    f32 targetOffset;

    animId = btlUnitGetAnimIndex(unit, id);
    if (animId < unit->animCount)
    {
        animInfo = unit->animations;
        offset = unit->scale * animInfo[animId].reachOffset;
        targetOffset = btlBossGetAnimReachTargetOffset(unit, target, id);
        if (targetOffset >= 0.0f)
        {
            offset += targetOffset;
        }
        else
        {
            offset += target->sphereRadius * target->scale;
        }
        offset += unit->sphereCenter.z * unit->scale;
    }
    else
    {
        offset = 0.0f;
    }

    return offset;
}

// FUN_002813d0
void btlUnitInitMovePacket(void* work)
{
    BtlUnitPacketMove* packet;

    packet = (BtlUnitPacketMove*)work;

    packet->unit->packetCount++;
}

u32 btlUnitUpdateMovePacket(void* work);

// FUN_002813F0
u32 btlUnitUpdateMovePacket(void* work)
{
    BtlUnitPacketMove* packet = work;
    BtlUnit* unit = packet->unit;
    u32 flags = packet->flags;
    RwV3d direction;
    RwV3d flatTarget;
    RwV3d position;
    RwV2d start;
    RwV2d end;
    u16 movement;
    u8 active;
    s32 movementBit;
    u16 pointCount;
    u8 routeState;

    if (flags & MOVE_PACKET_DIRECT) {
        switch (packet->state) {
        case 0:
            if (flags & MOVE_PACKET_USE_ANCHOR) {
                btlUnitGetHomeAndFocus(unit, &position, NULL, NULL);
                packet->targetPos = position;
            }
            packet->state++;
            /* fall through */
        case 1:
            btlTargetResetWork(&unit->route);
            unit->stoppingDistance = packet->stoppingDistance;
            unit->stateFlags = packet->flags;
            unit->movementStep = 2.0f * (13.5f * packet->speed);
            if (!(unit->stateFlags & MOVE_PACKET_TELEPORT)) {
                unit->route.points[0].x = unit->pos.x;
                unit->route.points[0].y = unit->pos.z;
                unit->route.points[1].x = packet->targetPos.x;
                unit->route.points[1].y = packet->targetPos.z;
                unit->route.count = 2;
                unit->movementFlags &= ~0x20;
                unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_MOVE;
                unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_PATH;
            } else {
                if (packet->stoppingDistance != 0.0f) {
                    /* Compute the offset, then project it into the ground plane. */
                    direction.x = unit->pos.x - packet->targetPos.x;
                    direction.y = unit->pos.y - packet->targetPos.y;
                    direction.z = unit->pos.z - packet->targetPos.z;
                    direction.y = 0.0f;
                    RwV3dNormalize(&direction, &direction);
                    direction.x *= packet->stoppingDistance;
                    direction.y *= packet->stoppingDistance;
                    direction.z *= packet->stoppingDistance;
                    position.x = packet->targetPos.x + direction.x;
                    position.y = packet->targetPos.y + direction.y;
                    position.z = packet->targetPos.z + direction.z;
                } else {
                    position = packet->targetPos;
                }
                position.y = unit->pos.y;
                unit->pos = position;
                unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
                unit->movementFlags &= ~0x20;
                unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_MOVE;
                unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_PATH;
            }
            unit->moveTargetPos = packet->targetPos;
            packet->state++;
            break;
        case 2:
            movement = unit->movementFlags;
            movementBit = movement & BTLUNIT_MOVEMENTFLAGS_MOVE;
            active = (movementBit != 0);
            if (active == 0) {
                movementBit = movement & BTLUNIT_MOVEMENTFLAGS_ROTATE;
                active = (movementBit != 0);
                if (active == 0) {
                    return 1;
                }
            }
            break;
        }
    } else {
        switch (packet->state) {
        case 0:
            if (flags & MOVE_PACKET_USE_ANCHOR) {
                btlUnitGetHomeAndFocus(unit, &position, NULL, NULL);
                packet->targetPos = position;
            }
            packet->state++;
            /* fall through */
        case 1:
            btlTargetResetWork(&unit->route);
            unit->stoppingDistance = packet->stoppingDistance;
            unit->stateFlags = packet->flags;
            unit->movementStep = 2.0f * (13.5f * packet->speed);
            start.x = unit->pos.x;
            start.y = unit->pos.z;
            end.x = packet->targetPos.x;
            end.y = packet->targetPos.z;
            btlTargetFindRoute(&unit->route, &start, &end, 50.0f);
            pointCount = unit->route.count;
            if (pointCount == 0) {
                unit->moveTargetPos = packet->targetPos;
            } else {
                /* The penultimate waypoint gives the approach direction.
                 * Project both endpoints onto the ground before subtracting. */
                direction.x = unit->route.points[pointCount - 2].x;
                direction.y = 0.0f;
                direction.z = unit->route.points[pointCount - 2].y;
                flatTarget = packet->targetPos;
                flatTarget.y = 0.0f;
                direction.x -= flatTarget.x;
                direction.y -= flatTarget.y;
                direction.z -= flatTarget.z;
                RwV3dNormalize(&direction, &direction);
                direction.x *= packet->stoppingDistance;
                direction.y *= packet->stoppingDistance;
                direction.z *= packet->stoppingDistance;
                flatTarget.x += direction.x;
                flatTarget.y += direction.y;
                flatTarget.z += direction.z;
                unit->moveTargetPos = flatTarget;
            }
            packet->state++;
            /* fall through */
        case 2:
            routeState = unit->route.status;
            if (routeState == 2) {
                unit->movementFlags &= ~0x20;
                unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_MOVE;
                unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_PATH;
                packet->state++;
            } else if (routeState == 3) {
                unit->route.points[0].x = unit->pos.x;
                unit->route.points[0].y = unit->pos.z;
                unit->route.points[1].x = packet->targetPos.x;
                unit->route.points[1].y = packet->targetPos.z;
                unit->route.count = 2;
                unit->movementFlags &= ~0x20;
                unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_MOVE;
                unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_PATH;
                packet->state++;
            }
            break;
        case BTL_MOVE_WAIT_MOTION:
            movement = unit->movementFlags;
            movementBit = movement & BTLUNIT_MOVEMENTFLAGS_MOVE;
            active = (movementBit != 0);
            if (active == 0) {
                movementBit = movement & BTLUNIT_MOVEMENTFLAGS_ROTATE;
                active = (movementBit != 0);
                if (active == 0) {
                    return 1;
                }
            }
            break;
        }
    }
    packet->timer++;
    return 0;
}

// FUN_002819b0
void btlUnitDestroyMovePacket(void* work)
{
    BtlUnitPacketMove* packet;

    packet = (BtlUnitPacketMove*)work;

    packet->unit->packetCount--;
}

/* Creates move packet 0x101 (BTLUNIT_PACKET_MOVE): the unit moves to targetPos at `speed` (flags:
 * BTLUNIT_MOVEMENTFLAGS_*), with init/update/destroy callbacks that count the packet on the unit. */
// FUN_002819d0
BtlPacket* btlUnitCreateMovePacket(BtlUnit* unit, const RwV3d* targetPos, f32 speed, u32 flags)
{
    BtlPacket* packet;
    BtlUnitPacketMove* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_MOVE, sizeof(BtlUnitPacketMove));

    packet->initFunc = btlUnitInitMovePacket;
    packet->updateFunc = btlUnitUpdateMovePacket;
    packet->destroyFunc = btlUnitDestroyMovePacket;

    work = (BtlUnitPacketMove*)packet->workData;

    work->unit = unit;
    work->speed = speed;
    work->flags = flags;

    if (targetPos != NULL)
    {
        work->targetPos = *targetPos;
    }
    else
    {
        work->targetPos = gZeroVector3;
    }

    return packet;
}

// FUN_00281ab0
void btlUnitInitMoveToUnitPacket(void* work)
{
    BtlUnitPacketMoveToUnit* packet;

    packet = (BtlUnitPacketMoveToUnit*)work;

    packet->targetUnit->packetCount++;
}

/* Update of the move-to-unit packet: at its start works out the target position from the other unit's centre (its
 * sphere centre, or actor geometry 0 with flag 0x40) as seen from the mover, then runs the common move update toward
 * it. */
// FUN_00281AD0
u32 btlUnitUpdateMoveToUnitPacket(void* work)
{
    BtlUnitPacketMoveToUnit* packet;
    BtlUnit* targetUnit;
    RwV3d targetPos;
    RwV3d offset;
    packet = (BtlUnitPacketMoveToUnit*)work;
    if (packet->move.timer == 0)
    {
        targetUnit = packet->targetUnit;

        if (!(targetUnit->flags3 & BTLUNIT_FLAG3_NOROT))
        {
            if (!(packet->move.flags & 0x40))
            {
                RtQuat targetRot;
                RwV3d scaledCenter;
                RwV3d rotatedCenter;

                btlTargetBlendVectors(&targetRot, &targetUnit->pos, &packet->move.unit->pos);
                scaledCenter.x = targetUnit->sphereCenter.x * targetUnit->scale;
                scaledCenter.y = targetUnit->sphereCenter.y * targetUnit->scale;
                scaledCenter.z = targetUnit->sphereCenter.z * targetUnit->scale;
                RtQuatTransformVectors(&rotatedCenter, &scaledCenter, 1, &targetRot);
                targetPos.x = rotatedCenter.x + targetUnit->pos.x;
                targetPos.y = rotatedCenter.y + targetUnit->pos.y;
                targetPos.z = rotatedCenter.z + targetUnit->pos.z;
            }
            else
            {
                RtQuat targetRot;
                const BtlActorGeometry* bounds;
                RwV3d center;
                RwV3d scaledCenter;
                RwV3d rotatedCenter;

                btlTargetBlendVectors(&targetRot, &targetUnit->pos, &packet->move.unit->pos);
                bounds = btlUnitGetActorGeometry(targetUnit, 0);
                center.x = bounds->center[0];
                center.y = bounds->center[1];
                center.z = bounds->center[2];
                scaledCenter.x = center.x * targetUnit->scale;
                scaledCenter.y = center.y * targetUnit->scale;
                scaledCenter.z = center.z * targetUnit->scale;
                RtQuatTransformVectors(&rotatedCenter, &scaledCenter, 1, &targetRot);
                targetPos.x = rotatedCenter.x + targetUnit->pos.x;
                targetPos.y = rotatedCenter.y + targetUnit->pos.y;
                targetPos.z = rotatedCenter.z + targetUnit->pos.z;
            }
            packet->move.targetPos = targetPos;
        }
        else
        {
            if (!(packet->move.flags & 0x40))
            {
                RwV3d scaledCenter;
                RwV3d rotatedCenter;

                scaledCenter.x = targetUnit->sphereCenter.x * targetUnit->scale;
                scaledCenter.y = targetUnit->sphereCenter.y * targetUnit->scale;
                scaledCenter.z = targetUnit->sphereCenter.z * targetUnit->scale;
                RtQuatTransformVectors(&rotatedCenter, &scaledCenter, 1, &targetUnit->rot);
                targetPos.x = rotatedCenter.x + targetUnit->pos.x;
                targetPos.y = rotatedCenter.y + targetUnit->pos.y;
                targetPos.z = rotatedCenter.z + targetUnit->pos.z;
            }
            else
            {
                const BtlActorGeometry* bounds;
                RwV3d center;
                RwV3d scaledCenter;
                RwV3d rotatedCenter;

                bounds = btlUnitGetActorGeometry(targetUnit, 0);
                center.x = bounds->center[0];
                center.y = bounds->center[1];
                center.z = bounds->center[2];
                scaledCenter.x = center.x * targetUnit->scale;
                scaledCenter.y = center.y * targetUnit->scale;
                scaledCenter.z = center.z * targetUnit->scale;
                RtQuatTransformVectors(&rotatedCenter, &scaledCenter, 1, &targetUnit->rot);
                targetPos.x = rotatedCenter.x + targetUnit->pos.x;
                targetPos.y = rotatedCenter.y + targetUnit->pos.y;
                targetPos.z = rotatedCenter.z + targetUnit->pos.z;
            }

            RtQuatTransformVectors(&offset, &gBtlAxisZ, 1, &packet->targetUnit->rot);
            offset.x *= packet->move.stoppingDistance;
            offset.y *= packet->move.stoppingDistance;
            offset.z *= packet->move.stoppingDistance;
            targetPos.x += offset.x;
            targetPos.y += offset.y;
            targetPos.z += offset.z;
            packet->move.targetPos = targetPos;
            packet->move.stoppingDistance = 0.0f;
        }
    }

    return btlUnitUpdateMovePacket(&packet->move);
}

// FUN_00281e60
void btlUnitDestroyMoveToUnitPacket(void* work)
{
    BtlUnitPacketMoveToUnit* packet;

    packet = (BtlUnitPacketMoveToUnit*)work;

    packet->targetUnit->packetCount--;
}

// FUN_00281e80
BtlPacket* btlUnitCreateMoveToUnitPacket(BtlUnit* unit, BtlUnit* targetUnit, f32 distance, f32 speed, u32 flags)
{
    BtlPacket* packet;
    BtlUnitPacketMoveToUnit* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_MOVETOUNIT, sizeof(BtlUnitPacketMoveToUnit));
    
    packet->initFunc = btlUnitInitMoveToUnitPacket;
    packet->updateFunc = btlUnitUpdateMoveToUnitPacket;
    packet->destroyFunc = btlUnitDestroyMoveToUnitPacket;

    work = (BtlUnitPacketMoveToUnit*)packet->workData;

    work->move.unit = unit;
    work->move.stoppingDistance = distance;
    work->move.speed = speed;
    work->move.flags = flags;
    work->targetUnit = targetUnit;

    return packet;
}

/* Update of the backstep packet (the unit steps back 400 units, eased). */
// FUN_00281F20
u32 btlUnitUpdateBackstepPacket(void* workData)
{
    BtlUnitPacketBackstep* work;
    BtlUnit* unit;
    RwV3d direction;
    RwV3d displacement;
    RwV3d position;
    f32 phase;
    f32 ease;
    f32 step;
    u32 done;

    work = (BtlUnitPacketBackstep*)workData;
    unit = work->unit;
    if (work->counter == 0)
    {
        work->phase = 0.6f;
        work->origin = unit->pos;
        RtQuatTransformVectors(&direction, &gBtlAxisNegZ, 1, &unit->rot);
        work->displacement.x = 400.0f * direction.x;
        work->displacement.y = 400.0f * direction.y;
        work->displacement.z = 400.0f * direction.z;
    }

    work->phase += 1.0f / (2.0f * (f32)(u32)work->stepTimeDivisor);
    phase = work->phase;
    ease = -1.0f + -2.0f * phase * phase + 4.0f * phase;
    step = 2.0f * (ease - 0.5f);
    if (step < gFloat0p99)
    {
        displacement.x = work->displacement.x * step;
        displacement.y = work->displacement.y * step;
        displacement.z = work->displacement.z * step;
        done = 0;
    }
    else
    {
        displacement = work->displacement;
        done = 1;
    }

    position.x = work->origin.x + displacement.x;
    position.y = work->origin.y + displacement.y;
    position.z = work->origin.z + displacement.z;
    unit->pos = position;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
    work->counter++;
    return done;
}

/* Creates the backstep packet (see btlUnitUpdateBackstepPacket). `stepTimeDivisor` sets the pace of the eased step: the phase advances by
 * 1 / (2 * stepTimeDivisor) per update (btlAction passes 16), so it is a divisor of the step time, not an exact duration and not an
 * animation blend frame count. */
// FUN_00282130
BtlPacket* btlUnitCreateBackstepPacket(BtlUnit* unit, u16 stepTimeDivisor)
{
    BtlPacket* packet;
    BtlUnitPacketBackstep* work;

    packet = btlPacketCreate(BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 12),
                             sizeof(BtlUnitPacketBackstep));
    packet->updateFunc = btlUnitUpdateBackstepPacket;
    work = (BtlUnitPacketBackstep*)packet->workData;
    work->unit = unit;
    work->stepTimeDivisor = (s16)stepTimeDivisor;
    work->counter = 0;
    return packet;
}

// FUN_00282190
void btlUnitInitRotatePacket(void* work)
{
    BtlUnitPacketRotate* packet;

    packet = (BtlUnitPacketRotate*)work;

    packet->unit->packetCount++;
}

// FUN_002821b0
u32 btlUnitUpdateRotatePacket(void* work)
{
    BtlUnitPacketRotate* packet;
    BtlUnit* unit;
    RwV3d baseRot;
    u32 flags;
    u32 ret;

    packet = (BtlUnitPacketRotate*)work;
    unit = packet->unit;

    if (packet->timer == 0)
    {
        if (packet->flags & (1 << 5))
        {
            btlUnitGetHomeAndFocus(unit, NULL, NULL, &baseRot);
            packet->targetPos = baseRot;
        }

        flags = packet->flags;
        
        unit->turnTargetPos = packet->targetPos;
        unit->unused04f8 = 0;
        unit->stoppingDistanceBits = 0;
        unit->stateFlags = flags;
        unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_ROTATE;
    }

    // !(unit->movementFlags & BTLUNIT_MOVEMENTFLAGS_ROTATE)
    if (!(unit->movementFlags & BTLUNIT_MOVEMENTFLAGS_ROTATE ? 1 : 0))
    {
        return 1;
    }

    packet->timer++;

    return 0;
}

// FUN_00282290
void btlUnitDestroyRotatePacket(void* work)
{
    BtlUnitPacketRotate* packet;

    packet = (BtlUnitPacketRotate*)work;

    packet->unit->packetCount--;
}

/* Creates the rotate packet (BTLUNIT_PACKET_ROTATE): the unit turns to face the world position `targetPos` (stored as
 * unit->turnTargetPos; NULL gives the zero vector, and BTLUNIT_ROTATE_FLAG_DEFAULT_FOCUS replaces it with the unit's own focus
 * point when the packet starts). `flags` (BTLUNIT_ROTATE_FLAG_*) are handed on in unit->stateFlags. */
// FUN_002822b0
BtlPacket* btlUnitCreateRotatePacket(BtlUnit* unit, const RwV3d* targetPos, u32 flags)
{
    BtlPacket* packet;
    BtlUnitPacketRotate* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_ROTATE, sizeof(BtlUnitPacketRotate));

    packet->initFunc = btlUnitInitRotatePacket;
    packet->updateFunc = btlUnitUpdateRotatePacket;
    packet->destroyFunc = btlUnitDestroyRotatePacket;

    work = (BtlUnitPacketRotate*)packet->workData;

    work->unit = unit;
    work->flags = flags;

    if (targetPos != NULL)
    {
        work->targetPos = *targetPos;
    }
    else
    {
        work->targetPos = gZeroVector3;
    }

    return packet;
}

// FUN_00282380
void btlUnitInitRotateTowardUnitPacket(void* work)
{
    BtlUnitPacketRotateTowardUnit* packet;

    packet = (BtlUnitPacketRotateTowardUnit*)work;

    packet->unit->packetCount++;
    packet->targetUnit->packetCount++;
}

/* Update of the rotate-toward-unit packet: works out the yaw toward the other unit (its cell centre with flag 0x20),
 * sets the unit's rotation to it unless the unit has the NOROT flag, clears the rotate flag and the look-at. */
// FUN_002823b0
u32 btlUnitUpdateRotateTowardUnitPacket(void* work)
{
    BtlUnitPacketRotateTowardUnit* packet;
    BtlUnit* unit;
    BtlUnit* targetUnit;
    RwV3d scaledCenter;
    RwV3d rotatedCenter;
    RwV3d targetRot;
    RtQuat rot;
    f32 x;
    f32 z;
    f32 angle;

    packet = (BtlUnitPacketRotateTowardUnit*)work;
    unit = packet->unit;

    if (packet->timer == 0)
    {
        if (packet->flags & BTLUNIT_ROTATE_FLAG_SNAP)
        {
            if (packet->flags & 0x20)
            {
                targetUnit = packet->targetUnit;
                scaledCenter.x = targetUnit->sphereCenter.x * targetUnit->scale;
                scaledCenter.y = targetUnit->sphereCenter.y * targetUnit->scale;
                scaledCenter.z = targetUnit->sphereCenter.z * targetUnit->scale;
                RtQuatTransformVectors(&rotatedCenter, &scaledCenter, 1, &targetUnit->rot);
                x = rotatedCenter.x + (targetUnit->cellX * 25 - 0x6d6) - unit->pos.x;
                z = rotatedCenter.z + (targetUnit->cellZ * 25 - 0x6d6) - unit->pos.z;
            }
            else
            {
                x = packet->targetUnit->pos.x - unit->pos.x;
                z = packet->targetUnit->pos.z - unit->pos.z;
            }

            if (x != 0.0f || z != 0.0f)
            {
                angle = atan2f(x, z) * gRadToDegFactor2;
                RtQuatRotate(&rot, &gBtlAxisY, angle, rwCOMBINEREPLACE);
                if (!(unit->flags3 & BTLUNIT_FLAG3_NOROT))
                {
                    unit->rot = rot;
                    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
                }
            }

            unit->movementFlags &= ~BTLUNIT_MOVEMENTFLAGS_ROTATE;
            btlUnitDisableLookAt(unit);
        }
        else
        {
            if (packet->flags & 0x20)
            {
                btlUnitGetHomeAndFocus(packet->targetUnit, &unit->turnTargetPos, NULL, NULL);
            }
            else
            {
                unit->turnTargetPos = packet->targetUnit->pos;
            }

            unit->stateFlags |= packet->flags;
            unit->movementFlags |= BTLUNIT_MOVEMENTFLAGS_ROTATE;
        }
    }

    if (!(unit->movementFlags & BTLUNIT_MOVEMENTFLAGS_ROTATE ? 1 : 0))
    {
        return 1;
    }

    packet->timer++;
    return 0;
}

// FUN_00282620
void btlUnitDestroyRotateTowardUnitPacket(void* work)
{
    BtlUnitPacketRotateTowardUnit* packet;

    packet = (BtlUnitPacketRotateTowardUnit*)work;

    packet->unit->packetCount--;
    packet->targetUnit->packetCount--;
}

// FUN_00282650
BtlPacket* btlUnitCreateRotateTowardUnitPacket(BtlUnit* unit, BtlUnit* targetUnit, u32 flags)
{
    BtlPacket* packet;
    BtlUnitPacketRotateTowardUnit* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_ROTATETOWARDUNIT, sizeof(BtlUnitPacketRotateTowardUnit));

    packet->initFunc = btlUnitInitRotateTowardUnitPacket;
    packet->updateFunc = btlUnitUpdateRotateTowardUnitPacket;
    packet->destroyFunc = btlUnitDestroyRotateTowardUnitPacket;

    work = (BtlUnitPacketRotateTowardUnit*)packet->workData;

    work->unit = unit;
    work->targetUnit = targetUnit;
    work->flags = flags;

    return packet;
}

/* Per flip: update the unit's animation playback, idle/walk switching and chaining. */
// FUN_002826D0
void btlUnitUpdateAnimation(BtlUnit* unit)
{
    Model* model;
    u16 animationFlags;

    if (!(unit->flags2 & BTLUNIT_FLAG2_UPDATE)) {
        return;
    }
    model = unit->mdl;
    animationFlags = unit->animFlags;
    if (animationFlags & 2) {
        mdlAnimSetSpeed(model, 0, 0.0f);
        return;
    }
    if ((animationFlags & 4) &&
        btlUnitGetAnimFrame(unit) >= unit->holdStartFrame && unit->holdFramesLeft > 0) {
        mdlAnimSetSpeed(model, 0, 0.0f);
        unit->holdFramesLeft--;
        return;
    }

    mdlAnimSetSpeed(unit->mdl, 0, unit->animSpeed);

    if (!(unit->animFlags & BTLUNIT_ANIM_FLAG_SKIP_AUTO_MOVE_SWITCH)) {
        u16 movement = unit->movementFlags;
        if ((movement & BTLUNIT_MOVEMENTFLAGS_MOVE) && !(movement & 4)) {
            if (btlUnitIsPlayingMoveAnim(unit) == 0) {
                f32 speed = (unit->stateFlags & MOVE_PACKET_DOUBLE_WALK_ANIM_SPEED) ? 2.0f : 1.0f;
                btlUnitAnimate(unit, 1, 4, speed, 1);
            }
        } else if (btlUnitIsPlayingMoveAnim(unit) != 0 && btlUnitMatchesIdleAnimId(unit) == 0) {
            btlUnitAnimate(unit, unit->idleAnimId, 6, unit->idleAnimSpeed, unit->idleAnimMode);
        }
    }

    switch (unit->animMode) {
    case 0:
        if (model->animSlots[0].anim.isAnimEnd == 1) {
            s16 next = unit->idleAnimId;
            if (next != btlUnitGetCurrentAnimId(unit)) {
                s16 override = btlBossGetIdleBlendOverride(unit, &unit->animFlags);
                u16 blend;
                if (override != -1) {
                    blend = override;
                } else {
                    s16 pendingBlend = unit->pendingBlendFrames;
                    if (pendingBlend > 0) {
                        blend = pendingBlend;
                    } else {
                        s16 id = unit->idleAnimId;
                        switch (id) {
                        case BTLUNIT_ANIM_IDLE_AILMENT:
                        case 13:
                        case BTLUNIT_ANIM_IDLE_LOWHP: {
                            u16 logicalId = id;
                            u16 index = btlUnitGetAnimIndex(unit, logicalId);
                            if (index < unit->animCount) {
                                blend = unit->animations[index].blendFrames;
                            } else {
                                blend = 6;
                            }
                            break;
                        }
                        default:
                            blend = 0;
                            break;
                        }
                    }
                }
                btlUnitAnimate(unit, unit->idleAnimId, blend, unit->idleAnimSpeed, unit->idleAnimMode);
            }
        }
        break;
    case BTLUNIT_ANIM_MODE_ONCE_FREEZE:
        if (!(model->animSlots[0].anim.blendFactor < 1.0f)) {
            s16 animation = btlUnitGetCurrentAnimId(unit);
            s16 frame = btlUnitGetAnimFrame(unit);
            if (frame >= btlUnitGetAnimFrameCount(unit, animation, 1.0f)) {
                mdlAnimSetSpeed(model, 0, 0.0f);
            }
        }
        break;
    case BTLUNIT_ANIM_MODE_ONCE_THEN_13:
        if (model->animSlots[0].anim.isAnimEnd == 1 && btlUnitGetCurrentAnimId(unit) != 13) {
            btlUnitAnimate(unit, 13, 0, 1.0f, 1);
        }
        break;
    case BTLUNIT_ANIM_MODE_ONCE_THEN_15:
        if (model->animSlots[0].anim.isAnimEnd == 1 && btlUnitGetCurrentAnimId(unit) != 15) {
            btlUnitAnimate(unit, 15, 0, 1.0f, 2);
        }
        break;
    case BTLUNIT_ANIM_MODE_ONCE_THEN_24:
        if (model->animSlots[0].anim.isAnimEnd == 1 && btlUnitGetCurrentAnimId(unit) != 24) {
            btlUnitAnimate(unit, 24, 0, 1.0f, 2);
        }
        break;
    case BTLUNIT_ANIM_MODE_ONCE_THEN_25:
        if (model->animSlots[0].anim.isAnimEnd == 1 && btlUnitGetCurrentAnimId(unit) != 25) {
            btlUnitAnimate(unit, 25, 0, 1.0f, 2);
        }
        break;
    }

    unit->animFlags &= ~8;
}

// FUN_00282BC0
void btlUnitSetRandomAnimFrame(BtlUnit* unit)
{
    s16 animation;

    animation = (s16)btlUnitGetModelAnimFrameCount(
        unit, (u16)(s32)btlUnitGetCurrentAnimId(unit), 1.0f);
    animation = (s16)datCalcRand(animation);
    btlUnitSetAnimFrame(unit, animation);
}

// FUN_00282c30
s16 btlUnitGetCurrentAnimId(BtlUnit* unit)
{
    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
    {
        return unit->currentAnimId;
    }

    return 0;
}

/* measured: retail inlines this check into btlUnitUpdateIdleAnimFromStatus while keeping the standalone copy. */
#pragma push
#pragma auto_inline on
// FUN_00282c60
u32 btlUnitMatchesIdleAnimId(BtlUnit* unit)
{
    s16 val;

    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
    case UNIT_GENUS_EC:
        if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
        {
            val = unit->currentAnimId;
        }
        else
        {
            val = 0;
        }
        return unit->idleAnimId == val;
    }

    return 0;
}
#pragma pop

// FUN_00282cd0
u32 btlUnitIsPlayingMoveAnim(BtlUnit* unit)
{
    s16 val;

    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
    case UNIT_GENUS_EC:
        if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
        {
            val = unit->currentAnimId;
        }
        else
        {
            val = 0;
        }
        return val == 1;
    }

    return 0;
}

/* Starts the unit's animation `id` (logical id mapped through btlUnitGetAnimIndex): sets the model animation with
 * blend frames, speed (scaled by the table entry's speedPercent) and mode, updates the sphere centre / height /
 * radius from the actor geometry of that animation and arms the hold-at-end state for animations 7 and 15. */
// FUN_00282d40
void btlUnitAnimate(BtlUnit* unit, s16 id, u16 blendFrameCount, f32 speed, u16 mode)
{
    u16 logicalId;
    s32 animationId;
    u16 loop;
    u16 playbackFlags;
    const BtlActorGeometry* bounds;
    const BtlUnitAnimInfo* info;

    unit->animMode = mode;
    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) == 0) {
        return;
    }
    logicalId = id;
    unit->currentAnimId = id;
    animationId = (u16)btlUnitGetAnimIndex(unit, logicalId);
    if (animationId < unit->animCount) {
        info = unit->animations;
        unit->animSpeed = speed * (info[animationId].speedPercent / 100.0f);
    } else {
        unit->animSpeed = 1.0f;
    }
    switch (mode) {
    case 0:
    case 2:
    case BTLUNIT_ANIM_MODE_ONCE_FREEZE:
    case BTLUNIT_ANIM_MODE_ONCE_THEN_13:
    case BTLUNIT_ANIM_MODE_ONCE_THEN_15:
    case BTLUNIT_ANIM_MODE_ONCE_THEN_24:
    case BTLUNIT_ANIM_MODE_ONCE_THEN_25:
        loop = 0;
        break;
    default:
        loop = 1;
        break;
    }
    playbackFlags = loop;
    if (speed != 1.0f) {
        switch (id) {
        case BTLUNIT_ANIM_ATTACK_1:
        case BTLUNIT_ANIM_ATTACK_2:
        case BTLUNIT_ANIM_ATTACK_3:
        case 11:
            playbackFlags |= 0x60;
            break;
        }
    }
    mdlAnimSet(unit->mdl, 0, animationId, blendFrameCount, playbackFlags);
    mdlAnimSetSpeed(unit->mdl, 0, unit->animSpeed);
    bounds = btlUnitGetActorGeometry(unit, logicalId);
    unit->sphereCenter.x = bounds->center[0];
    unit->sphereCenter.y = bounds->center[1];
    unit->sphereCenter.z = bounds->center[2];
    unit->height = bounds->height;
    unit->sphereRadius = bounds->radius;
    {
        switch (id) {
        case 7:
        case 15: {
            if (animationId < unit->animCount) {
                u16 index = animationId;
                info = &unit->animations[index];
                if (info->frameCount >= 0 && info->holdFrames > 0) {
                    unit->animFlags |= BTLUNIT_ANIM_FLAG_HOLD_END;
                    unit->holdStartFrame = unit->animations[index].frameCount;
                    unit->holdFramesLeft = unit->animations[index].holdFrames;
                }
            }
            break;
        }
        default:
            unit->animFlags &= ~BTLUNIT_ANIM_FLAG_HOLD_END;
            break;
        }
        if (mode == 0) {
            switch (id) {
            case 2:
            case 7:
            case 11:
            case 8:
            case BTLUNIT_ANIM_GET_UP:
            case 21:
            case 22:
            case BTLUNIT_ANIM_REVIVE:
                unit->pendingBlendFrames = 0;
                return;
            case BTLUNIT_ANIM_ATTACK_1:
            case BTLUNIT_ANIM_ATTACK_2:
            case BTLUNIT_ANIM_ATTACK_3:
                if (unit->genus == UNIT_GENUS_PC) {
                    DatUnit* data = unit->datUnit;
                    if (data != NULL) {
                        u8 weaponType = datCalcGetHeldWeaponType(data);
                        if (weaponType == WEAPON_TYPE_BOW) {
                            unit->pendingBlendFrames = 0;
                            return;
                        }
                    }
                }
                unit->pendingBlendFrames = unit->genus == UNIT_GENUS_PC ? 5 : 0;
                return;
            default:
                if (animationId < unit->animCount) {
                    const BtlUnitAnimInfo* table = unit->animations;
                    u16 index = animationId;
                    unit->pendingBlendFrames = table[index].blendFrames;
                    return;
                }
                unit->pendingBlendFrames = 0;
                break;
            }
        }
    }
}

/* Whether the unit's animation `id` is still waiting to start; retail inlines this into btlUnitUpdateIdleAnimFromStatus for both low-HP and dead. */
static inline s32 btlUnitHasUsableAnimEntry(BtlUnit* unit, s32 id)
{
    s16 animation;

    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
    {
        animation = (s16)(u16)btlUnitGetAnimIndex(unit, id);
        if (mdlAnimHasEntry(unit->mdl, 0, animation) == 0)
        {
            return 0;
        }
        if (mdlAnimEntryIsPlaceholder(unit->mdl, 0, animation) == 1)
        {
            return 0;
        }
        return 1;
    }
    return 0;
}

/* Selects the unit's idle animation from its status and stores it (idleAnimId, speed and mode are saved regardless): 0x11 for low HP, 3 for a status of
 * UNIT_BADSTATUS_STATUS_MASK but ORGIA, 9 for DOWN, 0x12 for DEAD with BTLUNIT_FLAG3_DEAD_POSE (the low-HP and dead ones need a usable animation entry),
 * a later test overriding an earlier one. The new idle is started at once (btlUnitAnimate with `blendFrameCount`) only when the unit is playing its previous
 * idle (btlUnitMatchesIdleAnimId) and the id changed; otherwise only the stored idle changes, which the unit returns to after a one-shot animation. */
// FUN_002831C0
void btlUnitUpdateIdleAnimFromStatus(BtlUnit* unit, u16 blendFrameCount)
{
    s16 nextAnimation;
    u16 mode;
    f32 speed;
    u16 blend;

    nextAnimation = 0;
    if (datCalcIsLowHp(unit->datUnit) != 0 && btlUnitHasUsableAnimEntry(unit, 0x11))
    {
        nextAnimation = 0x11;
    }
    if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_STATUS_MASK & ~UNIT_BADSTATUS_ORGIA) != 0)
    {
        nextAnimation = 3;
    }
    if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) != 0)
    {
        nextAnimation = 9;
    }
    if (datCalcIsDead(unit->datUnit, 0) != 0 &&
        (unit->flags3 & BTLUNIT_FLAG3_DEAD_POSE) != 0 &&
        btlUnitHasUsableAnimEntry(unit, 0x12))
    {
        nextAnimation = 0x12;
    }

    if (nextAnimation != 0x12)
    {
        mode = 1;
        blend = (u16)unit->pendingBlendFrames;
    }
    else
    {
        mode = 2;
        blend = 0;
    }

    switch (datCalcGetBadStatusNoDown(unit->datUnit))
    {
    case UNIT_BADSTATUS_FREEZE:
        speed = 0.5f;
        break;
    case UNIT_BADSTATUS_ORGIA:
        speed = datGetScenarioMode() != 0 ? 2.0f : 3.0f;
        break;
    default:
        speed = 1.0f;
        break;
    }

    if (btlUnitMatchesIdleAnimId(unit) && unit->idleAnimId != nextAnimation)
    {
        btlUnitAnimate(unit, nextAnimation, blendFrameCount, speed, mode);
    }
    unit->idleAnimId = nextAnimation;
    unit->pendingBlendFrames = blend;
    unit->idleAnimSpeed = speed;
    unit->idleAnimMode = (s8)mode;
}

/* measured: the four animation helpers below inline this resolver while its standalone copy stays. The id is a u16 all
 * the way down (helpers, resolver, btlBossGetUnitAnimation): retail hands the incoming register on unextended (jal at 0028362c
 * with a1 untouched) and masks it where it indexes (andi at 00283674). */
#pragma auto_inline on
// FUN_00283510
s16 btlUnitGetAnimIndex(BtlUnit* unit, u16 id)
{
    s16 result;
    switch (unit->genus)
    {
    case UNIT_GENUS_EC:
        result = btlBossGetUnitAnimation(unit, id);
        if (result != -1)
        {
            return result;
        }
    case UNIT_GENUS_PC:
    case UNIT_GENUS_PS:
        result = gBtlUnitAnimIndexTable[unit->genus][id];
        break;
    default:
        return 0;
    }
    return result;
}

// FUN_002835E0
s16 btlUnitGetAnimFrameCount(BtlUnit* unit, u16 id, f32 scale)
{
    s16 animId;
    animId = btlUnitGetAnimIndex(unit, id);
    if (animId < unit->animCount)
    {
        return (s16)((f32)unit->animations[animId].frameCount /
                     (scale * ((f32)unit->animations[animId].speedPercent / 100.0f)));
    }
    return 0;
}

// FUN_00283750
s16 btlUnitGetAnimHoldFrames(BtlUnit* unit, u16 animationId, f32 scale)
{
    s16 animId;
    s16 frames;
    animId = btlUnitGetAnimIndex(unit, animationId);
    if (animId < unit->animCount)
    {
        frames = unit->animations[animId].holdFrames;
        if (frames < 0)
        {
            return 0;
        }
        return (s16)((f32)frames /
                     (scale * ((f32)unit->animations[animId].speedPercent / 100.0f)));
    }
    return 0;
}

// FUN_002838D0
s16 btlUnitGetModelAnimFrameCount(BtlUnit* unit, u16 id, f32 scale)
{
    s16 animId;
    f32 duration;
    if (!(unit->flags2 & BTLUNIT_FLAG2_UPDATE))
    {
        return 0;
    }
    animId = btlUnitGetAnimIndex(unit, id);
    duration = mdlAnimGetDurationInFrameById(unit->mdl, 0, animId);
    if (animId < unit->animCount)
    {
        duration /= scale * ((f32)unit->animations[animId].speedPercent / 100.0f);
        return (s16)duration;
    }
    return (s16)duration;
}

// FUN_00283A70
s16 btlUnitGetAnimBlendFrames(BtlUnit* unit, u16 id)
{
    s16 animId;
    if (!(unit->flags2 & BTLUNIT_FLAG2_UPDATE))
    {
        return 6;
    }
    animId = btlUnitGetAnimIndex(unit, id);
    if (animId < unit->animCount)
    {
        return unit->animations[animId].blendFrames;
    }
    return 6;
}
#pragma auto_inline off

// FUN_00283ba0
s16 btlUnitGetAnimFrame(BtlUnit* unit)
{
    if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
    {
        return (s32)mdlAnimGetCurrentFrame(unit->mdl, 0);
    }

    return 0;
}

// 8 bytes

// FUN_00283c00
void btlUnitSetAnimFrame(BtlUnit* unit, s32 frame)
{
    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
    {
        mdlAnimSetFrame(unit->mdl, 0, (f32)frame);
    }
}

// FUN_00283C50
void btlUnitSetAnimSpeed(f32 speed, BtlUnit* unit)
{
    if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
    {
        unit->animSpeed = speed;
    }
}

/* Retail inlines this category lookup into both btlUnitGetAttackPartCount and btlUnitGetAttackPartInterval. */
static inline s16 btlUnitAnimCategory(u8 genus, u16 id)
{
    if (genus == UNIT_GENUS_EC)
    {
        switch (id)
        {
        case BTLUNIT_ANIM_ATTACK_1:
        case BTLUNIT_ANIM_ATTACK_2:
        case BTLUNIT_ANIM_ATTACK_3:
            return 0;
        }
    }
    else
    {
        switch (id)
        {
        case BTLUNIT_ANIM_ATTACK_1:
            return 0;
        case BTLUNIT_ANIM_ATTACK_2:
            return 1;
        case BTLUNIT_ANIM_ATTACK_3:
            return 2;
        }
    }

    return -1;
}

/* Number of strike parts of an attack animation (anim pair .first). */
// FUN_00283C70
s16 btlUnitGetAttackPartCount(BtlUnit* unit, u16 id)
{
    s16 category;
    u16 charId;
    u8 genus = unit->genus;

    category = btlUnitAnimCategory(genus, id);
    if (category == -1)
    {
        return 1;
    }

    if (genus == UNIT_GENUS_EC)
    {
        return gBtlEnemyActorRecordTable[unit->charId].anim[category].first;
    }

    charId = unit->charId;
    switch (charId)
    {
    case 1:
    {
        u8 weaponType = datCalcGetHeldWeaponType(unit->datUnit);

        return gBtlPlayerActorRecords[weaponType].anim[category].first;
    }
    case 4:
        return gBtlMitsuruAttackPartCounts[id - 4];
    default:
        return gBtlPartyActorRecords[charId].anim[category].first;
    }
}

/* Frames between two strike parts of an attack animation (BtlUnitAnimPair.second of the same record lookup as
 * btlUnitGetAttackPartCount); 0 for animations outside 4..6. */
// FUN_00283E40
s16 btlUnitGetAttackPartInterval(BtlUnit* unit, u16 id)
{
    s16 category;
    u16 charId;
    u8 genus = unit->genus;

    category = btlUnitAnimCategory(genus, id);
    if (category == -1)
    {
        return 0;
    }

    if (genus == UNIT_GENUS_EC)
    {
        return gBtlEnemyActorRecordTable[unit->charId].anim[category].second;
    }

    charId = unit->charId;
    if (charId == 1)
    {
        u8 weaponType = datCalcGetHeldWeaponType(unit->datUnit);

        return gBtlPlayerActorRecords[weaponType].anim[category].second;
    }

    return gBtlPartyActorRecords[charId].anim[category].second;
}

// FUN_00283FE0
const void* btlUnitGetMitsuruAttackHitFrames(BtlUnit* unit, u32 id)
{
    if (unit->genus == UNIT_GENUS_EC)
    {
        return NULL;
    }

    switch (unit->charId)
    {
        case PC_MITSURU:
            return gBtlMitsuruAttackHitFrames + ((id & 0xffff) - 4) * 8;

        default:
            return NULL;
    }
}

/* Classifies a skill for the Persona actor, 0..3: 1 for no skill, an id of 0x1d0 or more, or a non-physical skill whose attribute is
 * 0x10/0x11; for a physical skill 0 when its record has BTL_COMMAND_FLAG_PHYSICAL_PLACEMENT_0 (0x200), 2 when `paired` and the record
 * has BTL_COMMAND_FLAG_PAIRED_PLACEMENT_2, else 1; 3 for every other non-physical skill. The result is the Persona animation slot
 * (retail's table at 0x693290 maps 0..3 directly) and btlFormation also groups it 0/2 against 1/3 to choose the placement mode, so
 * it is not a general command placement category. `skillId` is an s16 parameter: retail sign-extends it once for its own tests
 * (00284064) and passes the incoming register on to btlSkillIsPhysical (00284090). */
// FUN_00284040
u32 btlSkillGetPersonaAnimAndPlacementKind(BtlUnit* persona, BtlUnit* unit, s16 skillId, s32 paired)
{
    s16 type;

    if (skillId == -1 || skillId >= 0x1d0)
    {
        return 1;
    }
    if (btlSkillIsPhysical(skillId) != 0)
    {
        if (!(gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_PHYSICAL_PLACEMENT_0))
        {
            if (paired == 0 || (gBtlCommandRecords[skillId].flags & BTL_COMMAND_FLAG_PAIRED_PLACEMENT_2) == 0)
            {
                return 1;
            }
            return 2;
        }
        return 0;
    }
    type = datCalcGetSkillAttribute(unit->datUnit, skillId);
    switch (type)
    {
        case 0x10:
        case 0x11:
            return 1;
        default:
            return 3;
    }
}

// FUN_00284170
void btlUnitInitAnimPacket(void* work)
{
    BtlUnitPacketAnim* packet;

    packet = (BtlUnitPacketAnim*)work;

    packet->unit->packetCount++;
}

// FUN_00284190
u32 btlUnitUpdateAnimPacket(void* work)
{
    BtlUnitPacketAnim* packet;

    packet = (BtlUnitPacketAnim*)work;

    if (packet->id >= 0 && packet->id < BTLUNIT_ANIM_MAX)
    {
        btlUnitAnimate(packet->unit,
                       packet->id,
                       packet->blendFrameCount,
                       packet->speed,
                       packet->mode);
    }

    return 1;
}

// FUN_002841e0
void btlUnitDestroyAnimPacket(void* work)
{
    BtlUnitPacketAnim* packet;

    packet = (BtlUnitPacketAnim*)work;

    packet->unit->packetCount--;
}

/* Create a unit animation packet; ids -4, -3 and -2 build the enemy dodge, the side-step (arc move) and the resistance-nullified
 * packets, other ids the normal one. */
// FUN_00284200
BtlPacket* btlUnitCreateAnimPacket(BtlUnit* unit, s16 id, u16 blendFrameCount, f32 speed, u16 mode)
{
    BtlPacket* packet;
    BtlUnitPacketAnim* work;
    s16 _id;

    _id = id;
    switch (_id)
    {
        case BTLUNIT_ANIM_SIDE_SHAKE: return btlUnitCreateSideShakePacket(unit, 32.0f);
        case -3:                        return btlUnitCreateArcMovePacket(unit, 6);
        case BTLUNIT_ANIM_ENMDODGE:     return btlUnitCreateEnmDodgeAnimPacket(unit, 6);
    }

    packet = btlPacketCreate(BTLUNIT_PACKET_ANIM, sizeof(BtlUnitPacketAnim));

    packet->initFunc = btlUnitInitAnimPacket;
    packet->updateFunc = btlUnitUpdateAnimPacket;
    packet->destroyFunc = btlUnitDestroyAnimPacket;

    work = (BtlUnitPacketAnim*)packet->workData;

    work->unit = unit;

    switch (_id)
    {
        case -5:
            _id = -1;
    }

    work->id = _id;
    work->blendFrameCount = blendFrameCount;
    work->speed = speed;
    work->mode = mode;

    return packet;
}

// FUN_00284330
void btlUnitInitReturnToIdleAnimPacket(void* work)
{
    BtlUnitPacketReturnToIdleAnim* packet;

    packet = (BtlUnitPacketReturnToIdleAnim*)work;

    packet->unit->packetCount++;
}

/* W414: packet->unk_4 is an unsigned halfword (retail lhu at +0x04), and
 * loading it only at the call keeps packet in v1 while unit stays in a0;
 * this yields nd0 at 108/112.  The BtlUnit field at 0x9e8 is already s8,
 * matching retail's signed lb; changing it was unnecessary. */
// FUN_00284350
u32 btlUnitUpdateReturnToIdleAnimPacket(void* work)
{
    BtlUnitPacketReturnToIdleAnim* packet;
    u16 blendFrameCount;
    BtlUnit* unit;
    s16 activeAnimation;

    packet = (BtlUnitPacketReturnToIdleAnim*)work;
    unit = packet->unit;

    if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
    {
        activeAnimation = unit->currentAnimId;
    }
    else
    {
        activeAnimation = 0;
    }

    if (unit->idleAnimId != activeAnimation)
    {
        blendFrameCount = packet->blendFrameCount;
        btlUnitAnimate(unit, unit->idleAnimId, blendFrameCount,
                       unit->idleAnimSpeed, unit->idleAnimMode);
    }

    return 1;
}

// FUN_002843c0
void btlUnitDestroyReturnToIdleAnimPacket(void* work)
{
    BtlUnitPacketReturnToIdleAnim* packet;

    packet = (BtlUnitPacketReturnToIdleAnim*)work;

    packet->unit->packetCount--;
}

// FUN_002843e0
BtlPacket* btlUnitCreateReturnToIdleAnimPacket(BtlUnit* unit, u16 blendFrameCount)
{
    BtlPacket* packet;
    BtlUnitPacketReturnToIdleAnim* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_RETURNTOIDLEANIM, sizeof(BtlUnitPacketReturnToIdleAnim));

    packet->initFunc = btlUnitInitReturnToIdleAnimPacket;
    packet->updateFunc = btlUnitUpdateReturnToIdleAnimPacket;
    packet->destroyFunc = btlUnitDestroyReturnToIdleAnimPacket;

    work = (BtlUnitPacketReturnToIdleAnim*)packet->workData;

    work->unit = unit;
    work->blendFrameCount = blendFrameCount;

    return packet;
}


// FUN_00284450
void btlUnitInitSideShakePacket(void* work)
{
    BtlUnitPacketResNullifiedAnim* packet;

    packet = (BtlUnitPacketResNullifiedAnim*)work;

    packet->unit->packetCount++;
}

/* Update of the resistance-nullified animation packet: jitters the unit along its local X (random magnitude,
 * alternating sign, decaying each flip) and ends when the magnitude falls below 0.5. */
// FUN_00284470
u32 btlUnitUpdateSideShakePacket(void* work)
{
    BtlUnitPacketResNullifiedAnim* packet;
    BtlUnit* unit;
    RwV3d direction;
    f32 magnitude;

    packet = (BtlUnitPacketResNullifiedAnim*)work;
    unit = packet->unit;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;

    if (packet->amplitude > 0.5f)
    {
        RtQuatTransformVectors(&direction, &gBtlAxisX, 1, &unit->rot);

        if (packet->counter & 1)
        {
            magnitude = packet->amplitude * (0.5f + 0.5f * effMiscRandFloat(0));
        }
        else
        {
            magnitude = -packet->amplitude * (0.5f + 0.5f * effMiscRandFloat(0));
        }

        unit->posOffset.x = direction.x * magnitude;
        unit->posOffset.y = direction.y * magnitude;
        unit->posOffset.z = direction.z * magnitude;
        packet->amplitude *= sBtlUnitShakeDecay;
        unit->animFlags |= BTLUNIT_ANIM_FLAG_SIDE_SHAKE;
    }
    else
    {
        unit->posOffset.x = 0.0f;
        unit->posOffset.y = 0.0f;
        unit->posOffset.z = 0.0f;
        unit->animFlags &= ~BTLUNIT_ANIM_FLAG_SIDE_SHAKE;
        return 1;
    }

    packet->counter++;
    return 0;
}

// FUN_002845e0
void btlUnitDestroySideShakePacket(void* work)
{
    BtlUnitPacketResNullifiedAnim* packet;

    packet = (BtlUnitPacketResNullifiedAnim*)work;

    packet->unit->packetCount--;
}

// FUN_00284600
BtlPacket* btlUnitCreateSideShakePacket(BtlUnit* unit, f32 value)
{
    BtlPacket* packet;
    BtlUnitPacketResNullifiedAnim* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_SIDE_SHAKE, sizeof(BtlUnitPacketResNullifiedAnim));
    packet->initFunc = btlUnitInitSideShakePacket;
    packet->updateFunc = btlUnitUpdateSideShakePacket;
    packet->destroyFunc = btlUnitDestroySideShakePacket;
    work = (BtlUnitPacketResNullifiedAnim*)packet->workData;
    work->unit = unit;
    work->amplitude = value;

    return packet;
}

// FUN_00284670
void btlUnitInitArcMovePacket(void* work)
{
    BtlUnitPacketArcMove* packet;

    packet = (BtlUnitPacketArcMove*)work;

    packet->unit->packetCount++;
}

/* Update of the arc side-step packet. */
// FUN_00284690
u32 btlUnitUpdateArcMovePacket(void* work)
{
    BtlUnitPacketArcMove* packet;
    BtlUnit* unit;
    RwV3d position;
    RwV3d direction;
    f32 phase;
    f32 magnitude;
    f32 arcScale;
    u32 result;

    packet = (BtlUnitPacketArcMove*)work;
    unit = packet->unit;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;

    if (packet->counter == 0)
    {
        packet->phase = 0.5f;
        packet->pos = unit->pos;
    }

    phase = packet->phase + 1.0f / (2.0f * (f32)packet->duration);
    packet->phase = phase;
    arcScale = 2.0f * (((-1.0f + (-2.0f * phase * phase)) + (4.0f * phase)) - 0.5f);

    RtQuatTransformVectors(&direction, &gBtlAxisX, 1, &unit->rot);
    magnitude = unit->sphereRadius * unit->scale * 1.25f;
    if (magnitude < 75.0f)
    {
        magnitude = 75.0f;
    }

    if (arcScale < gFloat0p99)
    {
        magnitude *= arcScale;
        direction.x *= magnitude;
        direction.y *= magnitude;
        direction.z *= magnitude;
        result = 0;
    }
    else
    {
        direction.x *= magnitude;
        direction.y *= magnitude;
        direction.z *= magnitude;
        result = 1;
    }

    if (!(unit->flags3 & BTLUNIT_FLAG3_UNK400))
    {
        position.x = packet->pos.x + direction.x;
        position.y = packet->pos.y + direction.y;
        position.z = packet->pos.z + direction.z;
        unit->pos = position;
        unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
    }

    packet->counter++;
    return result;
}

// FUN_002848e0
void btlUnitDestroyArcMovePacket(void* work)
{
    BtlUnitPacketArcMove* packet;

    packet = (BtlUnitPacketArcMove*)work;

    packet->unit->packetCount--;
}

// FUN_00284900
BtlPacket* btlUnitCreateArcMovePacket(BtlUnit* unit, s32 duration)
{
    BtlPacket* packet;
    BtlUnitMotionWork* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_ARCMOVE, sizeof(BtlUnitMotionWork));
    packet->initFunc = btlUnitInitArcMovePacket;
    packet->updateFunc = btlUnitUpdateArcMovePacket;
    packet->destroyFunc = btlUnitDestroyArcMovePacket;
    work = (BtlUnitMotionWork*)packet->workData;
    work->unit = unit;
    work->value = duration;
    work->counter = 0;

    return packet;
}

// FUN_00284980
void btlUnitInitEnmDodgeAnimPacket(void* work)
{
    BtlUnitPacketEnmDodgeAnim* packet;

    packet = (BtlUnitPacketEnmDodgeAnim*)work;

    packet->unit->packetCount++;
}

/* Update of the enemy dodge animation packet: slides the unit along its local X (up to 0.8 radius, at most 100) out and
 * back with an accelerating then decaying phase, then clears the offset. */
// FUN_002849A0
u32 btlUnitUpdateEnmDodgeAnimPacket(void* work)
{
    static const f32 phaseLimit = 0.99f;
    static const f32 baseScale = 0.8f;
    static const f32 advanceStep = 0.02f;
    static const f32 retreatStep = 0.01f;
    static const f32 reverseStep = -0.18f;
    BtlUnitPacketEnmDodgeAnim* packet;
    BtlUnit* unit;
    RwV3d direction;
    f32 phase;
    f32 baseMagnitude;
    f32 magnitude;
    f32 positiveDelta;
    f32 negativeDelta;
    packet = (BtlUnitPacketEnmDodgeAnim*)work;
    unit = packet->unit;

    baseMagnitude = unit->sphereRadius * unit->scale * baseScale;
    if (baseMagnitude > 100.0f)
    {
        baseMagnitude = 100.0f;
    }

    if (packet->counter == 0)
    {
        packet->phase = 0.0f;
        packet->step = 0.3f;
    }

    if (packet->step >= 0.0f)
    {
        phase = packet->phase;
        positiveDelta = (1.0f - phase) * packet->step;
        packet->step += advanceStep;
        magnitude = baseMagnitude * packet->phase;
        phase = packet->phase + positiveDelta;
        packet->phase = phase;
        if (phase >= phaseLimit)
        {
            packet->step = reverseStep;
        }
    }
    else
    {
        f32 negativeStepDelta;
        negativeDelta = -packet->step;
        phase = packet->phase;
        negativeDelta = phase * (f32)negativeDelta;
        negativeStepDelta = retreatStep;
        packet->step -= negativeStepDelta;
        magnitude = baseMagnitude * packet->phase;
        phase = packet->phase - negativeDelta;
        packet->phase = phase;
        if (phase <= negativeStepDelta)
        {
            if (!(unit->flags3 & BTLUNIT_FLAG3_UNK400))
            {
                unit->posOffset.x = 0.0f;
                unit->posOffset.y = 0.0f;
                unit->posOffset.z = 0.0f;
            }
            return 1;
        }
    }

    if (!(unit->flags3 & BTLUNIT_FLAG3_UNK400))
    {
        RtQuatTransformVectors(&direction, &gBtlAxisX, 1, &unit->rot);
        unit->posOffset.x = direction.x * magnitude;
        unit->posOffset.y = direction.y * magnitude;
        unit->posOffset.z = direction.z * magnitude;
    }

    packet->counter++;
    return 0;
}

// FUN_00284b50
void btlUnitDestroyEnmDodgeAnimPacket(void* work)
{
    BtlUnitPacketEnmDodgeAnim* packet;

    packet = (BtlUnitPacketEnmDodgeAnim*)work;

    packet->unit->packetCount--;
}

// FUN_00284b70
BtlPacket* btlUnitCreateEnmDodgeAnimPacket(BtlUnit* unit, s32 unused)
{
    BtlPacket* packet;
    BtlUnitPacketEnmDodgeAnim* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_ENMDODGEANIM, sizeof(BtlUnitPacketEnmDodgeAnim));

    packet->initFunc = btlUnitInitEnmDodgeAnimPacket;
    packet->updateFunc = btlUnitUpdateEnmDodgeAnimPacket;
    packet->destroyFunc = btlUnitDestroyEnmDodgeAnimPacket;

    work = (BtlUnitPacketEnmDodgeAnim*)packet->workData;

    work->unit = unit;
    work->counter = 0;

    return packet;
}

// FUN_00284be0
void btlUnitInitWaitIdleAnimPacket(void* work)
{
    BtlUnitPacketWaitIdleAnim* packet;

    packet = (BtlUnitPacketWaitIdleAnim*)work;

    packet->unit->packetCount++;
}

/* Update of the wait-for-idle packet: ends (returns 1) when a party or enemy unit's current animation is its idle
 * animation. */
// FUN_00284c00
u32 btlUnitUpdateWaitIdleAnimPacket(void* work)
{
    BtlUnitPacketWaitIdleAnim* packet;
    BtlUnit* unit;
    s16 current;

    packet = (BtlUnitPacketWaitIdleAnim*)work;

    unit = packet->unit;

    switch (unit->genus)
    {
        case UNIT_GENUS_PC:
        case UNIT_GENUS_EC:
            if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
            {
                current = unit->currentAnimId;
            }
            else
            {
                current = 0;
            }

            return unit->idleAnimId == current;
    }

    return 0;
}

// FUN_00284c70
void btlUnitDestroyWaitIdleAnimPacket(void* work)
{
    BtlUnitPacketWaitIdleAnim* packet;

    packet = (BtlUnitPacketWaitIdleAnim*)work;

    packet->unit->packetCount--;
}

// FUN_00284c90
BtlPacket* btlUnitCreateWaitIdleAnimPacket(BtlUnit* unit)
{
    BtlPacket* packet;
    BtlUnitPacketWaitIdleAnim* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_WAITIDLEANIM, sizeof(BtlUnitPacketWaitIdleAnim));

    packet->initFunc = btlUnitInitWaitIdleAnimPacket;
    packet->updateFunc = btlUnitUpdateWaitIdleAnimPacket;
    packet->destroyFunc = btlUnitDestroyWaitIdleAnimPacket;

    work = (BtlUnitPacketWaitIdleAnim*)packet->workData;

    work->unit = unit;

    return packet;
}

// FUN_00284cf0
void btlUnitInitSetAnimFramePacket(void* work)
{
    BtlUnitPacketSetAnimFrame* packet;

    packet = (BtlUnitPacketSetAnimFrame*)work;

    packet->unit->packetCount++;
}

// FUN_00284d10
u32 btlUnitUpdateSetAnimFramePacket(void* work)
{
    BtlUnitPacketSetAnimFrame* packet;
    s16 frame;
    BtlUnit* unit;

    packet = (BtlUnitPacketSetAnimFrame*)work;

    frame = packet->frame;
    unit = packet->unit;

    if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
    {
        mdlAnimSetFrame(unit->mdl, 0, frame);
    }

    return 1;
}

// FUN_00284d60
void btlUnitDestroySetAnimFramePacket(void* work)
{
    BtlUnitPacketSetAnimFrame* packet;

    packet = (BtlUnitPacketSetAnimFrame*)work;

    packet->unit->packetCount--;
}

// FUN_00284d80
BtlPacket* btlUnitCreateSetAnimFramePacket(BtlUnit* unit, s16 frame)
{
    BtlPacket* packet;
    BtlUnitPacketSetAnimFrame* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_SETANIMFRAME, sizeof(BtlUnitPacketSetAnimFrame));

    packet->initFunc = btlUnitInitSetAnimFramePacket;
    packet->updateFunc = btlUnitUpdateSetAnimFramePacket;
    packet->destroyFunc = btlUnitDestroySetAnimFramePacket;

    work = (BtlUnitPacketSetAnimFrame*)packet->workData;

    work->unit = unit;
    work->frame = frame;

    return packet;
}

// FUN_00284df0
void btlUnitInitAnimBlendPacket(void* work)
{
    BtlUnitPacketAnimBlend* packet;

    packet = (BtlUnitPacketAnimBlend*)work;

    packet->unit->packetCount++;
}

/* Update of the change-animation-speed packet. */
// FUN_00284e10
u32 btlUnitUpdateAnimBlendPacket(void* work)
{
    BtlUnitPacketAnimBlend* packet;
    BtlUnit* unit;
    f32 speed;
    u16 blendFrameCount;
    u16 mode;
    s16 frame;

    packet = (BtlUnitPacketAnimBlend*)work;

    mode = packet->mode;
    speed = packet->speed;
    blendFrameCount = packet->blendFrameCount;
    unit = packet->unit;

    if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
    {
        btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_ENABLE_ANIM_CUES);

        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
        {
            frame = (s32)mdlAnimGetCurrentFrame(unit->mdl, 0);
        }
        else
        {
            frame = 0;
        }

        btlUnitAnimate(unit, unit->currentAnimId, blendFrameCount, speed, mode);

        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
        {
            mdlAnimSetFrame(unit->mdl, 0, frame);
        }
        btlUnitApplyModelMode(unit, BTLUNIT_MODEL_ENABLE_ANIM_CUES);

    }

    return 1;
}


// FUN_00284f30
void btlUnitDestroyAnimBlendPacket(void* work)
{
    BtlUnitPacketAnimBlend* packet;

    packet = (BtlUnitPacketAnimBlend*)work;

    packet->unit->packetCount--;
}

// FUN_00284F50
BtlPacket* btlUnitCreateAnimBlendPacket(BtlUnit* unit, u16 blendFrameCount, f32 speed, u16 mode)
{
    BtlPacket* packet;
    BtlUnitSpeedWork* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_ANIMBLEND, (s32)(sizeof(BtlUnitSpeedWork)));
    packet->initFunc = btlUnitInitAnimBlendPacket;
    packet->updateFunc = btlUnitUpdateAnimBlendPacket;
    packet->destroyFunc = btlUnitDestroyAnimBlendPacket;
    work = (BtlUnitSpeedWork*)packet->workData;
    work->unit = unit;
    work->blendFrameCount = blendFrameCount;
    work->speed = speed;
    work->mode = mode;

    return packet;
}

/* Init of the model packet: counts the packet on the unit and, unless the unit already has a model of the packet's
 * type and id, destroys its model and searches/loads the requested one (path built into a local buffer). */
// FUN_00284fe0
void btlUnitInitModelPacket(void* work)
{
    BtlUnitPacketModel* packet;
    BtlUnit* unit;
    Model* mdl;
    u32 flags;
    char path[128];

    packet = (BtlUnitPacketModel*)work;

    unit = packet->unit;

    unit->packetCount++;

    if (unit->mdl != NULL)
    {
        if (packet->type == unit->mdl->type && packet->id == unit->mdl->id)
        {
            return;
        }

        mdlDestroy(unit->mdl);
        unit->mdl = NULL;
    }

    mdl = mdlSearch(packet->type, packet->id, 0);

    if (mdl != NULL)
    {
        unit->mdl = mdlClone(mdl);

        flags = unit->flags2 | BTLUNIT_FLAG2_UPDATE;
        unit->flags2 = flags;
        unit->flags2 = flags | BTLUNIT_FLAG2_UNK01;
    }
    else
    {
        if (!(packet->flags & (1 << 4)))
        {
            mdlFileResolvePackPath(packet->type, packet->id, path);
            packet->cdvd = H_Cdvd_Request(path, 0);
            unit->flags2 |= BTLUNIT_FLAG2_UNK01;
        }

        unit->flags2 &= ~BTLUNIT_FLAG2_UPDATE;
    }
}

/* Retail keeps the animation table resolver out of line at 00285534. */
#pragma push
#pragma dont_inline on
// FUN_002850F0
u32 btlUnitUpdateModelPacket(void* work)
{
    BtlUnitPacketModel* packet = work;
    BtlUnit* unit = packet->unit;
    Model* model;



    if (!(unit->flags2 & BTLUNIT_FLAG2_UNK01)) {
        const Model* source = mdlSearch(packet->type, packet->id, 0);
        if (source != NULL) {
            unit->mdl = mdlClone(source);
        } else {
            char path[128];

            mdlFileResolvePackPath(packet->type, packet->id, path);
            packet->cdvd = H_Cdvd_Request(path, 0);
            unit->flags2 |= BTLUNIT_FLAG2_UNK01;
        }
    }

    model = unit->mdl;
    if (model == NULL) {
        if (H_Cdvd_IsFileLoaded(packet->cdvd)) {
            unit->mdl = mdlCreateFromArchive(packet->type, packet->id, packet->cdvd, 0);
            if (packet->type == MODEL_TYPE_BTLCHAR) {
                mdlFileAttachBtlCharWeapons(unit->mdl);
            }
        }
    } else if (mdlStreamRead(model)) {

        if (packet->flags & BTLUNIT_MODEL_LOAD_REGISTER_SCENE) {
            switch (unit->genus) {
            case UNIT_GENUS_PC:
                unit->resTypeId = MT_Scene_CreateResModelCharDefault(unit->charId, unit->mdl);
                SceneDraw_SetDirectionalOnly(unit->resTypeId, 1);
                if (btlTargetIsHighCutArmorWearer(unit)) {
                    unit->mdl->flags |= MDL_FLAG_UNK400;
                }
                mdlSetEffectLayer(unit->mdl, MDL_EFFECT_LAYER_ATTACH);
                break;
            case UNIT_GENUS_EC: {
                u16 setup;
                unit->resTypeId = MT_Scene_CreateResModelCharDefault(btlFindFreeCharResId(), unit->mdl);
                SceneDraw_SetDirectionalOnly(unit->resTypeId, 1);
                mdlSetEffectLayer(unit->mdl, MDL_EFFECT_LAYER_ATTACH);
                setup = gBtlEnemyActorRecordTable[unit->charId].modelFlags;
                if (setup & 2) {
                    unit->mdl->flags |= MDL_FLAG_UNK200;
                }
                if (setup & 8) {
                    unit->mdl->flags |= MDL_FLAG_UNK400;
                }
                if (setup & BTL_ENEMY_MODEL_FLAG_SECOND_PASS_VISIBLE_ATOMICS) {
                    unit->mdl->flags |= MDL_FLAG_SPECIAL_TRANS_SECOND_PASS_VISIBLE_ATOMICS;
                }
                break;
            }
            case UNIT_GENUS_PS: {
                u16 setup;
                unit->mdl->flags &= ~MDL_FLAG_FOG;
                setup = datGetPersonaModelKind(unit->charId);
                if (setup & 2) {
                    unit->mdl->flags |= MDL_FLAG_UNK200;
                } else if (setup & BTL_PERSONA_MODEL_CLEAR_SPECIAL_TRANSPARENCY) {
                    btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_SPECIAL_TRANSPARENCY);
                    packet->flags &= ~1;
                }
                if (setup & 8) {
                    unit->mdl->flags |= MDL_FLAG_UNK400;
                }
                unit->resTypeId = MT_Scene_CreateResModelUnk(unit->charId, unit->mdl);
                mdlSetEffectLayer(unit->mdl, MDL_EFFECT_LAYER_IMMEDIATE);
                break;
            }
            }
        }


        {
            u32 flags = unit->flags2 & ~BTLUNIT_FLAG2_UNK01;
            unit->flags2 = flags;
            unit->flags2 = flags | BTLUNIT_FLAG2_UPDATE;
        }
        btlUnitApplyModelMode(unit, BTLUNIT_MODEL_ENABLE_ANIM_CUES);
        if (packet->flags & BTLUNIT_MODEL_LOAD_START_INVISIBLE) {
            unit->cols[0].a = 0;
        }
        if (packet->flags & BTLUNIT_MODEL_LOAD_SPECIAL_TRANSPARENCY) {
            btlUnitApplyModelMode(unit, BTLUNIT_MODEL_SPECIAL_TRANSPARENCY);
        }
        if (packet->flags & BTLUNIT_MODEL_LOAD_FULL_SHADOW) {
            btlUnitApplyModelMode(unit, BTLUNIT_MODEL_FULL_SHADOW);
        }
        if (packet->flags & BTLUNIT_MODEL_LOAD_ZERO_SHADOW_ALPHA) {
            unit->mdl->shadowAlpha = 0;
            unit->mdl->shadowAlphaTarget = 0;
            unit->mdl->shadowAlphaStep = 0;
        }
        if (packet->flags & BTLUNIT_MODEL_LOAD_ADD_OBSTACLE) {
            btlTargetAddUnitObstacle(unit, NULL);
        }
        if (packet->flags & BTLUNIT_MODEL_LOAD_RANDOM_IDLE_FRAME) {
            u32 updating;
            u16 logicalId;
            s16 duration;
            s16 frame;

            btlUnitUpdateIdleAnimFromStatus(unit, 0);
            btlUnitAnimate(unit, unit->idleAnimId, 0, unit->idleAnimSpeed, unit->idleAnimMode);
            updating = unit->flags2 & BTLUNIT_FLAG2_UPDATE;
            /* Interpret the current ID as signed, then pass its halfword as a word index. */
            logicalId = (u16)(updating ? (s16)unit->currentAnimId : 0);
            if (!updating) {
                duration = 0;
            } else {
                f32 speed = 1.0f;
                s16 slot = btlUnitGetAnimIndex(unit, logicalId);
                f32 currentDuration = mdlAnimGetDurationInFrameById(unit->mdl, 0, slot);
                if (slot < unit->animCount) {
                    const BtlUnitAnimInfo* records = unit->animations;
                    duration = (s32)(currentDuration / (speed * ((f32)records[slot].speedPercent / 100.0f)));
                } else {
                    duration = (s32)currentDuration;
                }
            }
            frame = datCalcRand(duration);
            if (unit->flags2 & BTLUNIT_FLAG2_UPDATE) {
                mdlAnimSetFrame(unit->mdl, 0, (f32)frame);
            }
        }

        if (packet->cdvd != NULL) {
            H_Cdvd_Destroy(packet->cdvd);
        }
        return 1;
    }
    return 0;
}
#pragma pop

// FUN_00285670
void btlUnitDestroyModelPacket(void* work)
{
    BtlUnitPacketModel* packet;

    packet = (BtlUnitPacketModel*)work;

    packet->unit->packetCount--;
}

// FUN_00285690
BtlPacket* btlUnitCreateModelPacket(BtlUnit* unit, u16 id, u16 flags)
{
    BtlPacket* packet;
    BtlUnitPacketModel* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_MODEL, sizeof(BtlUnitPacketModel));

    packet->flags &= ~(1 << 0);

    packet->initFunc = btlUnitInitModelPacket;
    packet->updateFunc = btlUnitUpdateModelPacket;
    packet->destroyFunc = btlUnitDestroyModelPacket;

    work = (BtlUnitPacketModel*)packet->workData;

    work->unit = unit;
    work->flags = flags;
    work->type = unit->genus + 1;
    work->id = id;

    return packet;
}

// FUN_00285730
void btlUnitInitResReleasePacket(void* work)
{
    BtlUnitPacketResRelease* packet;

    packet = (BtlUnitPacketResRelease*)work;

    packet->unit->packetCount++;
}

/* Update of the resource-release packet: destroys the unit's scene resource (MT_Scene_DestroyRes) or its model,
 * clears the model and flags2 update bit, hides the model and ends. */
// FUN_00285750
u32 btlUnitUpdateResReleasePacket(void* work)
{
    BtlUnitPacketResRelease* packet;
    BtlUnit* unit;

    packet = (BtlUnitPacketResRelease*)work;

    unit = packet->unit;

    if (unit->resTypeId != 0)
    {
        MT_Scene_DestroyRes(unit->resTypeId);
        unit->resTypeId = 0;
    }
    else
    {
        mdlDestroy(unit->mdl);
    }

    unit->mdl = NULL;

    unit->flags2 &= ~BTLUNIT_FLAG2_UPDATE;

    btlUnitHideModel(unit);

    return 1;
}

// FUN_002857d0
void btlUnitDestroyResReleasePacket(void* work)
{
    BtlUnitPacketResRelease* packet;

    packet = (BtlUnitPacketResRelease*)work;

    packet->unit->packetCount--;
}

// FUN_002857f0
BtlPacket* btlUnitCreateResReleasePacket(BtlUnit* unit)
{
    BtlPacket* packet;
    BtlUnitPacketResRelease* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_RESRELEASE, sizeof(BtlUnitPacketResRelease));

    packet->flags &= ~(1 << 0);

    packet->initFunc = btlUnitInitResReleasePacket;
    packet->updateFunc = btlUnitUpdateResReleasePacket;
    packet->destroyFunc = btlUnitDestroyResReleasePacket;

    work = (BtlUnitPacketResRelease*)packet->workData;

    work->unit = unit;

    return packet;
}

// FUN_00285860
void btlUnitInitColorFadePacket(void* work)
{
    BtlUnitPacketColorFade* packet;

    packet = (BtlUnitPacketColorFade*)work;

    packet->unit->packetCount++;
}

/* Retain the order of the mode-specific timeline loads and clears
 * (measured: nd 13 -> 0 with dead-assignment elimination off). */
#pragma push
#pragma opt_dead_assignments off
// FUN_00285880
u32 btlUnitUpdateColorFadePacket(void* work)
{
    BtlUnitColorWork* packet = work;
    BtlUnit* unit;
    s32 end;
    s32 alphaStart;
    s32 rgbStart;
    s32 frame;
    s32 alphaDuration;
    s32 rgbDuration;
    u32 color;
    RwRGBA rgba;
    f32 fraction;

    unit = packet->unit;
    frame = packet->counter;
    /* Modes 1..4 set the two timelines; 002858E8 leaves the timing
       registers unchanged for other mode values. */
    switch (packet->mode) {
    case 1:
        alphaDuration = packet->alphaDuration;
        alphaStart = 0;
        rgbDuration = packet->rgbDuration;
        rgbStart = alphaDuration + 1;
        end = rgbDuration + alphaDuration;
        break;
    case BTLUNIT_COLORFADE_RGB_THEN_ALPHA:
        rgbDuration = packet->rgbDuration;
        rgbStart = 0;
        alphaDuration = packet->alphaDuration;
        alphaStart = rgbDuration + 1;
        end = rgbDuration + alphaDuration;
        break;
    case BTLUNIT_COLORFADE_PARALLEL_3:
    case BTLUNIT_COLORFADE_PARALLEL_4:
        alphaDuration = packet->alphaDuration;
        alphaStart = 0;
        rgbDuration = packet->rgbDuration;
        rgbStart = 0;
        if (rgbDuration < alphaDuration) {
            end = alphaDuration;
        } else {
            end = rgbDuration;
        }
        break;
    }

    if (frame == 0) {
        color = unit->cols[BTLUNIT_COL_MAIN].r |
            ((u32)unit->cols[BTLUNIT_COL_MAIN].g << 8 |
             ((u32)unit->cols[BTLUNIT_COL_MAIN].a << 24 |
              (u32)unit->cols[BTLUNIT_COL_MAIN].b << 16));
        packet->startColor = color;
        if (packet->flags & BTLUNIT_COLORFADE_START_ALPHA_ZERO) {
            packet->startColor &= 0xffffff;
        }
        if (packet->flags & BTLUNIT_COLORFADE_START_OPAQUE) {
            packet->startColor = (packet->startColor & 0xffffff) | 0xff000000;
        }
        if (packet->flags & BTLUNIT_COLORFADE_START_TRANSPARENT_BLACK) {
            packet->startColor = 0;
        }
        if (packet->flags & BTLUNIT_COLORFADE_START_OPAQUE_WHITE) {
            packet->startColor = 0xffffffff;
        }
        btlUnitShowModel(unit);
    }
    color = packet->startColor;
    if (frame >= rgbStart) {
        if (rgbDuration > 0 && frame < rgbStart + rgbDuration) {
            fraction = (f32)(frame - rgbStart) / (f32)rgbDuration;
        } else {
            fraction = 1.0f;
        }
        color = (color & 0xff000000) | (btlUnitBlendPacketColor(&packet->startColor, &packet->targetColor, fraction) & 0xffffff);
    }
    if (frame >= alphaStart) {
        if (alphaDuration > 0 && frame < alphaStart + alphaDuration) {
            fraction = (f32)(frame - alphaStart) / (f32)alphaDuration;
        } else {
            fraction = 1.0f;
        }
        color = (color & 0xffffff) | (btlUnitBlendPacketColor(&packet->startColor, &packet->targetColor, fraction) & 0xff000000);
    }
    rgba.r = color;
    rgba.g = color >> 8;
    rgba.b = color >> 16;
    rgba.a = color >> 24;
    unit->cols[BTLUNIT_COL_MAIN] = rgba;
    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
    if (end < frame) {
        return 1;
    }
    packet->counter++;
    return 0;
}
#pragma pop

// FUN_00285d10
void btlUnitDestroyColorFadePacket(void* work)
{
    BtlUnitPacketColorFade* packet;

    packet = (BtlUnitPacketColorFade*)work;

    packet->unit->packetCount--;
}

// FUN_00285D30
BtlPacket* btlUnitCreateColorFadePacket(BtlUnit* unit, u32 targetColor, s16 alphaDuration, s16 rgbDuration, u8 mode, u8 flags)
{
    BtlPacket* packet;
    BtlUnitColorWork* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_COLORFADE, sizeof(BtlUnitColorWork));
    packet->initFunc = btlUnitInitColorFadePacket;
    packet->updateFunc = btlUnitUpdateColorFadePacket;
    packet->destroyFunc = btlUnitDestroyColorFadePacket;
    work = (BtlUnitColorWork*)packet->workData;
    work->unit = unit;
    work->targetColor = targetColor;
    work->alphaDuration = alphaDuration;
    work->rgbDuration = rgbDuration;
    work->mode = mode;
    work->flags = flags;

    return packet;
}

// FUN_00285de0
void btlUnitInitShowPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    packet->unit->packetCount++;
}

// FUN_00285e00
u32 btlUnitUpdateShowPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    btlUnitShowModel(packet->unit);

    return 1;
}

// FUN_00285e30
void btlUnitDestroyShowPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    packet->unit->packetCount--;
}

// FUN_00285e50
BtlPacket* btlUnitCreateShowPacket(BtlUnit* unit)
{
    BtlPacket* packet;
    BtlUnitPacketUnitPtr* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_SHOW, sizeof(BtlUnitPacketUnitPtr));

    packet->initFunc = btlUnitInitShowPacket;
    packet->updateFunc = btlUnitUpdateShowPacket;
    packet->destroyFunc = btlUnitDestroyShowPacket;

    work = (BtlUnitPacketUnitPtr*)packet->workData;

    work->unit = unit;

    return packet;
}

// FUN_00285eb0
void btlUnitInitHidePacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    packet->unit->packetCount++;
}

// FUN_00285ed0
u32 btlUnitUpdateHidePacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    btlUnitHideModel(packet->unit);

    return 1;
}

// FUN_00285f00
void btlUnitDestroyHidePacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    packet->unit->packetCount--;
}

// FUN_00285f20
BtlPacket* btlUnitCreateHidePacket(BtlUnit* unit)
{
    BtlPacket* packet;
    BtlUnitPacketUnitPtr* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_HIDE, sizeof(BtlUnitPacketUnitPtr));

    packet->initFunc = btlUnitInitHidePacket;
    packet->updateFunc = btlUnitUpdateHidePacket;
    packet->destroyFunc = btlUnitDestroyHidePacket;

    work = (BtlUnitPacketUnitPtr*)packet->workData;

    work->unit = unit;

    return packet;
}

// FUN_00285f80
void btlUnitInitShowWeaponsPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    packet->unit->packetCount++;
}

/* Update of the show-weapons packet. */
// FUN_00285fa0
u32 btlUnitUpdateShowWeaponsPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;
    u16 i;
    BtlUnit* unit;
    Model* mdl;
    Model* m;

    packet = (BtlUnitPacketUnitPtr*)work;

    unit = packet->unit;

    if (!(unit->flags2 & BTLUNIT_FLAG2_UPDATE))
    {
        return 1;
    }

    if (unit->mdl == NULL)
    {
        return 1;
    }

    for (i = 0; i < 5; i++)
    {
        mdl = unit->mdl;

        if ((m = mdl)->attachedWpns[i].flags & (1 << 0) &&
            m->attachedWpns[i].wpnMdl != NULL)
        {
            if (mdlPollAttachedWpnReady(unit->mdl, i))
            {
                (m = unit->mdl)->attachedWpns[i].wpnMdl->flags &= ~(1 << 1);
            }
        }
    }

    return 1;
}

// FUN_00286090
void btlUnitDestroyShowWeaponsPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    packet->unit->packetCount--;
}

// FUN_002860b0
BtlPacket* btlUnitCreateShowWeaponsPacket(BtlUnit* unit)
{
    BtlPacket* packet;
    BtlUnitPacketUnitPtr* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_SHOWWEAPONS, sizeof(BtlUnitPacketUnitPtr));

    packet->initFunc = btlUnitInitShowWeaponsPacket;
    packet->updateFunc = btlUnitUpdateShowWeaponsPacket;
    packet->destroyFunc = btlUnitDestroyShowWeaponsPacket;

    work = (BtlUnitPacketUnitPtr*)packet->workData;

    work->unit = unit;

    return packet;
}

// FUN_00286110
void btlUnitInitHideWeaponsPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    packet->unit->packetCount++;
}

/* Update of the hide-weapons packet. */
// FUN_00286130
u32 btlUnitUpdateHideWeaponsPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;
    u16 i;
    BtlUnit* unit;
    Model* mdl;
    Model* m;

    packet = (BtlUnitPacketUnitPtr*)work;

    unit = packet->unit;

    if (!(unit->flags2 & BTLUNIT_FLAG2_UPDATE))
    {
        return 1;
    }

    if (unit->mdl == NULL)
    {
        return 1;
    }

    for (i = 0; i < 5; i++)
    {
        mdl = unit->mdl;

        if ((m = mdl)->attachedWpns[i].flags & (1 << 0) &&
            m->attachedWpns[i].wpnMdl != NULL)
        {
            if (mdlPollAttachedWpnReady(unit->mdl, i))
            {
                (m = unit->mdl)->attachedWpns[i].wpnMdl->flags |= (1 << 1);
            }
        }
    }

    return 1;
}

// FUN_00286220
void btlUnitDestroyHideWeaponsPacket(void* work)
{
    BtlUnitPacketUnitPtr* packet;

    packet = (BtlUnitPacketUnitPtr*)work;

    packet->unit->packetCount--;
}

// FUN_00286240
BtlPacket* btlUnitCreateHideWeaponsPacket(BtlUnit* unit)
{
    BtlPacket* packet;
    BtlUnitPacketUnitPtr* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_HIDEWEAPONS, sizeof(BtlUnitPacketUnitPtr));

    packet->initFunc = btlUnitInitHideWeaponsPacket;
    packet->updateFunc = btlUnitUpdateHideWeaponsPacket;
    packet->destroyFunc = btlUnitDestroyHideWeaponsPacket;

    work = (BtlUnitPacketUnitPtr*)packet->workData;

    work->unit = unit;

    return packet;
}

// FUN_002862a0
void btlUnitInitClearEffectFlagsPacket(void* work)
{
    BtlUnit* unit;

    unit = *(BtlUnit**)work;

    unit->packetCount++;
}

// FUN_002862c0
u32 btlUnitUpdateClearEffectFlagsPacket(void* work)
{
    BtlUnit* unit;

    unit = *(BtlUnit**)work;

    if (unit->effectPool != NULL)
    {
        btlEffectPoolClearFlag200(unit->effectPool);
    }

    return 1;
}

// FUN_00286300
void btlUnitDestroyClearEffectFlagsPacket(void* work)
{
    BtlUnit* unit;

    unit = *(BtlUnit**)work;

    unit->packetCount--;
}

// FUN_00286320
BtlPacket* btlUnitCreateClearEffectFlagsPacket(BtlUnit* unit)
{
    BtlPacket* packet;
    BtlUnit** work;

    packet = btlPacketCreate(BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0x1a), sizeof(BtlUnit*));

    packet->initFunc = btlUnitInitClearEffectFlagsPacket;
    packet->updateFunc = btlUnitUpdateClearEffectFlagsPacket;
    packet->destroyFunc = btlUnitDestroyClearEffectFlagsPacket;

    work = (BtlUnit**)packet->workData;
    *work = unit;

    return packet;
}

// FUN_00286380
void btlUnitInitCueLoadPacket(void* work)
{
    BtlUnitPacketResource* packet;
    BtlUnit* unit;

    packet = (BtlUnitPacketResource*)work;
    unit = packet->unit;
    unit->packetCount++;
    if (!(packet->flags & 0x10))
    {
        if (unit->mdl->runtimeData.cueAndEffectState.owner.cue == NULL)
        {
            mdlFileRequestModelCue(unit->mdl);
        }
        packet->state = 1;
    }
}

// FUN_002863F0
u32 btlUnitUpdateCueLoadPacket(void* work)
{
    BtlUnitPacketResource* packet;
    BtlUnit* unit;

    packet = (BtlUnitPacketResource*)work;
    unit = packet->unit;
    if (packet->state == 0)
    {
        if (unit->mdl->runtimeData.cueAndEffectState.owner.cue == NULL)
        {
            mdlFileRequestModelCue(unit->mdl);
        }
        packet->state = 1;
    }
    else if (mdlCueOwnerPoll(&unit->mdl->runtimeData.cueAndEffectState.owner))
    {
        return 1;
    }
    return 0;
}

// FUN_00286480
void btlUnitDestroyCueLoadPacket(void* work)
{
    BtlUnitPacketResource* packet;

    packet = (BtlUnitPacketResource*)work;
    packet->unit->packetCount--;
}

/* Create the packet that loads the unit's model cue/resource (type = genus + 1, given id and flags). */
// FUN_002864A0
BtlPacket* btlUnitCreateCueLoadPacket(BtlUnit* unit, u16 id, u16 flags)
{
    BtlPacket* packet;
    BtlUnitPacketResource* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_CUELOAD, sizeof(BtlUnitPacketResource));
    packet->flags &= ~(1 << 0);
    packet->initFunc = btlUnitInitCueLoadPacket;
    packet->updateFunc = btlUnitUpdateCueLoadPacket;
    packet->destroyFunc = btlUnitDestroyCueLoadPacket;

    work = (BtlUnitPacketResource*)packet->workData;
    work->unit = unit;
    work->flags = flags;
    work->type = unit->genus + 1;
    work->id = id;
    work->state = 0;
    return packet;
}

u32 btlUnitIsModelShowRequested(BtlUnit* unit);
static inline void btlUnitMultiplyColor(RwRGBA* color, const RwRGBA* factor)
{
    f32 r;
    f32 g;
    f32 b;
    f32 a;

    g = 0.003921569f * (f32)color->g * (0.003921569f * (f32)factor->g);
    b = 0.003921569f * (f32)color->b * (0.003921569f * (f32)factor->b);
    a = 0.003921569f * (f32)color->a * (0.003921569f * (f32)factor->a);
    r = 0.003921569f * (f32)color->r * (0.003921569f * (f32)factor->r);
    color->r = (u8)(s32)(r * 255.0f + 0.5f);
    color->g = (u8)(s32)(g * 255.0f + 0.5f);
    color->b = (u8)(s32)(b * 255.0f + 0.5f);
    color->a = (u8)(s32)(a * 255.0f + 0.5f);
}

// FUN_00286540
void btlUnitUpdateAll(void)
{
    RwMatrix matrix;
    RwV3d vector;
    RwRGBA color;
    BtlUnit* unit;
    BtlUnitList* list;
    Model* mdl;
    Model* wpn;
    f32 step;
    u32 genus;
    u32 i;
    s32 mask;
    s16 slot;
    u32 gsTest;

    for (genus = 0; genus < UNIT_GENUS_MAX; genus++)
    {
        list = &gBtl->unitLists[genus];
        for (unit = list->tail; unit != NULL; unit = unit->prev)
        {
            btlUnitUpdateMovement(unit);
            btlUnitUpdateAnimation(unit);
            switch (genus)
            {
            case UNIT_GENUS_EC:
                btlBossUpdateUnit(unit);
                break;
            case UNIT_GENUS_PS:
                if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
                {
                    if (unit->resTypeId != 0)
                    {
                        SceneDraw_SetResPersona(unit->resTypeId, unit->personaDrawFlag == 1);
                    }
                }
                break;
            }
            if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
            {
                btlMainUpdateUnitLight(unit);
                if ((unit->flags & 3) && !(unit->flags & 4))
                {
                    if (unit->cols[1].a > 0x1c)
                    {
                        unit->cols[1].a -= 0x1c;
                    }
                    else
                    {
                        unit->cols[1].a = 0;
                    }
                    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
                }
                else if (unit->cols[1].a < 0xff)
                {
                    if (unit->cols[1].a < 0xe3)
                    {
                        unit->cols[1].a += 0x1c;
                    }
                    else
                    {
                        unit->cols[1].a = 0xff;
                    }
                    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
                }
                if (unit->fadeFrames > 0)
                {
                    step = (f32)unit->fadeFrames / 8.0f;
                    unit->cols[4].r = unit->statusFadeTo.r + (u32)(step * (f32)(unit->statusFadeFrom.r - unit->statusFadeTo.r));
                    unit->cols[4].g = unit->statusFadeTo.g + (u32)(step * (f32)(unit->statusFadeFrom.g - unit->statusFadeTo.g));
                    unit->cols[4].b = unit->statusFadeTo.b + (u32)(step * (f32)(unit->statusFadeFrom.b - unit->statusFadeTo.b));
                    unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
                    unit->fadeFrames--;
                }
                if (unit->flags2 & BTLUNIT_FLAG2_DIRTY)
                {
                    RtQuatUnitConvertToMatrix(&unit->rot, &matrix);
                    mdlTransform(unit->mdl, &matrix, rwCOMBINEREPLACE);
                    vector.x = vector.y = vector.z = unit->scale;
                    mdlScale(unit->mdl, &vector, rwCOMBINEPOSTCONCAT);
                    vector.x = unit->pos.x + unit->posOffset.x;
                    vector.y = unit->pos.y + unit->posOffset.y;
                    vector.z = unit->pos.z + unit->posOffset.z;
                    mdlTranslate(unit->mdl, &vector, rwCOMBINEPOSTCONCAT);
                    color = unit->cols[0];
                    btlUnitMultiplyColor(&color, &unit->cols[1]);
                    btlUnitMultiplyColor(&color, &unit->cols[3]);
                    btlUnitMultiplyColor(&color, &unit->cols[4]);
                    if (color.a >= 0xfe)
                    {
                        color.a = 0xff;
                        gsTest = 0x737fb;
                        btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_SPECIAL_TRANSPARENCY);
                        btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_HIDE);
                    }
                    else if (genus != UNIT_GENUS_PS)
                    {
                        gsTest = 0x737fb;
                        btlUnitApplyModelMode(unit, BTLUNIT_MODEL_SPECIAL_TRANSPARENCY);
                        btlUnitApplyModelMode(unit, BTLUNIT_MODEL_HIDE);
                    }
                    if (unit->mdl->gsTest1Reg != gsTest)
                    {
                        unit->mdl->gsTest1Reg = gsTest;
                        for (i = 0; i < 5; i++)
                        {
                            /* E.5: element address as a value with the reused `mdl` local gives retail's
                             * load-first base-first `addu $v0,$v1,$v0` (matching-levers.md E.5). */
                            MdlAttachedWpn* entry;

                            mdl = unit->mdl;
                            entry = &mdl->attachedWpns[i];
                            wpn = entry->wpnMdl;
                            if (wpn != NULL)
                            {
                                wpn->gsTest1Reg = gsTest;
                            }
                        }
                    }
                    unit->drawColor = color;
                    mdlSetColor(unit->mdl, &color);
                    btlTargetRefreshUnitObstacle(unit);
                    unit->flags2 &= ~BTLUNIT_FLAG2_DIRTY;
                }
                mdl = unit->mdl;
                if (mdl->flags & MDL_FLAG_ATTACHED)
                {
                    mdlUpdate(mdl);
                }
                if (unit->effectHandle != NULL && btlUnitIsModelShowRequested(unit) != 0)
                {
                    if (unit->datUnit != NULL)
                    {
                        mask = unit->datUnit->bad & UNIT_BADSTATUS_STATUS_MASK;
                        slot = btlEffectGetSlotIdFromMask(mask);
                        if (slot != btlEffectHandleGetFormationId(unit->effectHandle))
                        {
                            btlEffectBadStatusToColor(mask, &unit->statusFadeTo);
                            unit->statusFadeFrom = unit->cols[4];
                            unit->fadeFrames = 8;
                            btlEffectHandleSetFormationId(unit->effectHandle, slot);
                        }
                    }
                    btlEffectHandleSetAlphaColor(unit->effectHandle, unit->drawColor);
                    btlEffectHandleRefresh(unit->effectHandle);
                }
            }
        }
    }
}

/* W389 measured: opt_propagation off nd742->707, object 988/992 -> 984/992. */
// FUN_00287400
void btlUnitDrawAll(void)
{
    u32 genus;
    BtlUnit* unit;
    BtlUnitList* list;
    for (genus = 0; genus < UNIT_GENUS_MAX; genus++)
    {
        list = &gBtl->unitLists[genus];
        unit = list->tail;
        while (unit != NULL)
        {
            if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
            {
                btlUnitUpdateLookAt(unit);
            }
            unit = unit->prev;
        }
    }
}

// FUN_00287490
void btlUnitShowModel(BtlUnit* unit)
{
    unit->flags3 &= ~BTLUNIT_FLAG3_UNK1000;
    btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_HIDE);
    if (unit->resTypeId != 0)
    {
        SceneDraw_SetResVisibleChecked(unit->resTypeId, 1);
        unit->flags3 &= ~BTLUNIT_FLAG3_UNK02;
    }
    else
    {
        unit->flags3 |= BTLUNIT_FLAG3_UNK02;
    }
}

// FUN_00287510
void btlUnitHideModel(BtlUnit* unit)
{
    unit->flags3 |= BTLUNIT_FLAG3_UNK1000;
    btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_HIDE);
    if (unit->resTypeId != 0)
    {
        SceneDraw_SetResVisibleChecked(unit->resTypeId, 0);
    }
    unit->flags3 &= ~BTLUNIT_FLAG3_UNK02;
}
/* Data tables used by the retail animation and character helpers. */



// FUN_00287580
u32 btlUnitIsModelShowRequested(BtlUnit* unit)
{
    return !(unit->flags3 & BTLUNIT_FLAG3_UNK1000);
}
/* Allocate and initialise a BtlUnit of a genus: zero it, reset its packets, create its effect handle and effect pool
 * and link it into the unit list. */
// FUN_002875a0
BtlUnit* btlUnitCreate(u8 genus)
{
    BtlUnit* unit;
    u32 id;
    f32 moveScale;

    unit = RwMalloc(sizeof(BtlUnit), rwMEMHINTDUR_GLOBAL);
    memset(unit, 0, sizeof(BtlUnit));

    unit->genus = genus;

    if (sNextId >= 0x0fffffff)
    {
        sNextId = 1;
    }
    id = sNextId;
    sNextId = id + 1;
    unit->id = id;

    btlPacketResetUnit(unit);

    unit->height = 150.0f;
    unit->sphereRadius = 50.0f;
    unit->sphereCenter.x = 0.0f;
    unit->sphereCenter.y = unit->height * 0.5f;
    unit->sphereCenter.z = 0.0f;
    unit->movementFlags = 0;
    unit->movementStep = 27.0f;
    if (unit->genus == UNIT_GENUS_PC)
    {
        moveScale = 8.0f;
    }
    else
    {
        moveScale = 14.0f;
    }
    unit->turnDivisor = 0.5f * moveScale;
    unit->animSpeed = 1.0f;
    unit->formationSlot = -1;
    unit->effectHandle = btlEffectCreateHandle(unit);
    unit->effectPool = btlEffectAllocPool();

    unit->prev = NULL;
    if (gBtl->unitLists[genus].head != NULL)
    {
        gBtl->unitLists[genus].head->prev = unit;
        unit->next = gBtl->unitLists[genus].head;
    }
    else
    {
        gBtl->unitLists[genus].tail = unit;
        unit->next = NULL;
    }
    gBtl->unitLists[genus].head = unit;

    return unit;
}

/* Release the unit's model and resource. */
// FUN_00287740
void btlUnitReleaseModel(BtlUnit* unit)
{
    s32 category;

    if (unit->resTypeId != 0)
    {
        category = (unit->resTypeId & 0xffc00) >> 10;
        MT_Scene_DestroyRes(unit->resTypeId);
        if (unit->mdl != NULL)
        {
            btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_ENABLE_ANIM_CUES);
            btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_FULL_SHADOW);
            btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_SPECIAL_TRANSPARENCY);
            btlUnitRestoreModelMode(unit, BTLUNIT_MODEL_LOOK_AT);
            mdlSetColor(unit->mdl, &gBtlWhite);
            mdlAnimSetSpeed(unit->mdl, 0, 1.0f);
            if (category == 1 && !(unit->flags2 & (1 << 3)))
            {
                mdlDestroy(unit->mdl);
            }
        }
        unit->resTypeId = 0;
    }
    else
    {
        if (unit->mdl != NULL)
        {
            mdlDestroy(unit->mdl);
        }
    }
    unit->mdl = NULL;
    unit->flags2 &= ~BTLUNIT_FLAG2_UPDATE;
}

// FUN_00287860
void btlUnitReleaseResources(BtlUnit* unit)
{
    btlUnitReleaseModel(unit);
    if (unit->personaUnit != NULL)
    {
        btlUnitRelease(unit->personaUnit);
    }
    if (unit->effectHandle != NULL)
    {
        btlEffectDestroyHandle(unit->effectHandle);
        unit->effectHandle = NULL;
    }
    if (unit->effectPool != NULL)
    {
        btlEffectFreePool(unit->effectPool);
        unit->effectPool = NULL;
    }
}

/* Release a battle unit completely: resources, obstacle, formation slot, list link and memory. */
// FUN_002878D0
void btlUnitRelease(BtlUnit* unit)
{
    u8 genus;

    genus = unit->genus;
    btlUnitReleaseModel(unit);
    if (unit->personaUnit != NULL)
    {
        btlUnitRelease(unit->personaUnit);
    }
    if (unit->effectHandle != NULL)
    {
        btlEffectDestroyHandle(unit->effectHandle);
        unit->effectHandle = NULL;
    }
    if (unit->effectPool != NULL)
    {
        btlEffectFreePool(unit->effectPool);
        unit->effectPool = NULL;
    }
    btlTargetRemoveUnitObstacle(unit);
    if (unit->formationSlot >= 0)
    {
        btlFormationSetSlotOccupancy(unit, unit->formationSlot, 0);
    }
    if (unit->next != NULL)
    {
        unit->next->prev = unit->prev;
    }
    else
    {
        gBtl->unitLists[genus].tail = unit->prev;
    }
    if (unit->prev != NULL)
    {
        unit->prev->next = unit->next;
    }
    else
    {
        gBtl->unitLists[genus].head = unit->next;
    }
    RwFree(unit);
}

// FUN_002879F0
void btlUnitReleaseAll(void)
{
    BtlUnit* unit;
    BtlUnit* next;
    u32 genus;
    u8 unitGenus;
    BtlUnitList* list;
    for (genus = 0; genus < UNIT_GENUS_MAX; genus++)
    {
        list = &gBtl->unitLists[genus];
        unit = list->head;
        while (unit != NULL)
        {
            next = unit->next;
            unitGenus = unit->genus;
            btlUnitReleaseResources(unit);
            btlTargetRemoveUnitObstacle(unit);
            if (unit->formationSlot >= 0)
            {
                btlFormationSetSlotOccupancy(unit, unit->formationSlot, 0);
            }
            if (unit->next != NULL)
            {
                unit->next->prev = unit->prev;
            }
            else
            {
                {
                    BtlUnitList* slot = &gBtl->unitLists[unitGenus]; /* element address as a value, matching-levers E.5 */
                    slot->tail = unit->prev;
                }
            }
            if (unit->prev != NULL)
            {
                unit->prev->next = unit->next;
            }
            else
            {
                {
                    BtlUnitList* slot = &gBtl->unitLists[unitGenus];
                    slot->head = unit->next;
                }
            }
            RwFree(unit);
            unit = next;
        }
    }
}


/* Switch one presentation mode of the unit's model on (hide, shadow, look-at, cue flag). */
// FUN_00287B20
void btlUnitApplyModelMode(BtlUnit* unit, u16 event)
{
    u16 lookAtFlags;
    u32 flagsWide;
    s16 state;
    u32 updating;
    updating = unit->flags2 & BTLUNIT_FLAG2_UPDATE;
    if (updating != 0)
    {
        switch (event)
        {
            case BTLUNIT_MODEL_HIDE:
                if ((unit->flags3 & BTLUNIT_FLAG3_UNK800) == 0 &&
                    unit->resTypeId != 0 &&
                    (unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) != 0)
                {
                    if (updating != 0)
                        state = unit->currentAnimId;
                    else
                        state = 0;
                    if (state != 0x12)
                    {
                        SceneDraw_SetResVisibleChecked(unit->resTypeId, 0);
                        unit->flags3 |= BTLUNIT_FLAG3_UNK800;
                    }
                }
                break;
            case BTLUNIT_MODEL_FULL_SHADOW:
                mdlEnableFullShadow(unit->mdl);
                unit->mdl->shadowMinDirY = gFloat0p4;
                unit->mdl->shadowMinDirYTarget = unit->mdl->shadowMinDirY;
                unit->mdl->shadowMinDirYBlend = 1.0f;
                break;
            case BTLUNIT_MODEL_SPECIAL_TRANSPARENCY:
                mdlSetSpecialTransparency(unit->mdl);
                break;
            case BTLUNIT_MODEL_LOOK_AT:
                lookAtFlags = mdlLookAtGetFlags(unit->mdl);
                mdlLookAtSetFlags(unit->mdl, (u16)(lookAtFlags | 0x1000));
                lookAtFlags = mdlLookAtGetFlags(unit->mdl);
                mdlLookAtSetFlags(unit->mdl, (u16)(lookAtFlags | 0x2000));
                flagsWide = (u16)mdlLookAtGetFlags(unit->mdl);
                flagsWide &= -0x801;
                mdlLookAtSetFlags(unit->mdl, (u16)flagsWide);
                break;
            case BTLUNIT_MODEL_ENABLE_ANIM_CUES:
                unit->mdl->runtimeData.cueAndEffectState.owner.flags |= MDL_CUE_OWNER_ENABLE_ANIM_CUES;
                break;
        }
    }
}

/* Only undo overrides with BTLUNIT_FLAG2_UPDATE set. For a temporary hide with a resource ID, set visibility from
 * the inverse of flags3 mask 0x1000. Look-at resets limits and disables targeting; shadow, transparency and cue
 * hold are separate modes. */
// FUN_00287CF0
void btlUnitRestoreModelMode(BtlUnit* unit, u16 mode)
{
    u16 flags;

    if (!(unit->flags2 & BTLUNIT_FLAG2_UPDATE))
    {
        return;
    }

    switch (mode)
    {
        case BTLUNIT_MODEL_HIDE:
            if ((unit->flags3 & BTLUNIT_FLAG3_UNK800) && unit->resTypeId != 0)
            {
                SceneDraw_SetResVisibleChecked(unit->resTypeId, !(unit->flags3 & BTLUNIT_FLAG3_UNK1000));
                unit->flags3 &= ~BTLUNIT_FLAG3_UNK800;
            }
            break;

        case BTLUNIT_MODEL_FULL_SHADOW:
            mdlDisableFullShadow(unit->mdl);
            unit->mdl->shadowFlags &= (u8)~(MDL_SHADOW_FLAG_PRIMARY_LIGHT | MDL_SHADOW_FLAG_STRAIGHT_DOWN | MDL_SHADOW_FLAG_OVERRIDE_MATERIAL_ALPHA | MDL_SHADOW_FLAG_SKIP_FADE_IN_SETUP);
            break;

        case BTLUNIT_MODEL_SPECIAL_TRANSPARENCY:
            mdlClearSpecialTransparency(unit->mdl);
            break;

        case BTLUNIT_MODEL_LOOK_AT:
            mdlLookAtSetBlendRotFactor(unit->mdl, 0.2f);
            mdlLookAtSetMaxAngles(unit->mdl, 70.0f, 80.0f);
            mdlLookAtRequestSnap(unit->mdl);
            mdlLookAtRequestReturnToPose(unit->mdl);
            flags = mdlLookAtGetFlags(unit->mdl);
            mdlLookAtSetFlags(unit->mdl, flags & ~0x2000);
            flags = mdlLookAtGetFlags(unit->mdl);
            mdlLookAtSetFlags(unit->mdl, flags & ~0x1000);
            unit->lookAtMode = 0;
            break;

        case BTLUNIT_MODEL_ENABLE_ANIM_CUES:
            unit->mdl->runtimeData.cueAndEffectState.owner.flags &= ~0x10;
            break;
    }
}


/* Per flip: drive the unit model's look-at target from its lookAtMode. */
// FUN_00287EA0
void btlUnitUpdateLookAt(BtlUnit* unit)
{
    BtlUnit* target;
    RwV3d targetPos;
    RwV3d scaledCenter;
    RwV3d transformedCenter;
    u32 updateFlag;
    s16 state;
    updateFlag = unit->flags2 & BTLUNIT_FLAG2_UPDATE;
    if (updateFlag == 0)
    {
        return;
    }
    if (updateFlag != 0)
    {
        state = unit->currentAnimId;
    }
    else
    {
        state = 0;
    }
    switch (state)
    {
        case 0:
            break;
        case 16:
            if (mdlLookAtIsActive(unit->mdl)) {
                mdlLookAtRequestReturnToPose(unit->mdl);
            }
            return;
        default:
            if (mdlLookAtIsActive(unit->mdl)) {
                mdlLookAtRequestSnap(unit->mdl);
                mdlLookAtRequestReturnToPose(unit->mdl);
            }
            return;
    }
    if (unit->lookAtMode != 0 &&
        unit->mdl->animSlots[0].anim.blendFactor >= 1.0f &&
        !(mdlLookAtGetFlags(unit->mdl) & MDLLOOKAT_FLAG_SNAP_TO_ANIMATED_POSE))
    {
        switch (unit->lookAtMode)
        {
            case 1:
                mdlLookAtSetTargetPosXYZ(unit->mdl, &unit->lookAtTargetPos);
                break;
            case 2:
                if (unit->lookAtTargetId != 0)
                {
                    target = btlUnitFindFromId((u16)unit->lookAtTargetId);
                    if (target != NULL && target != unit)
                    {
                        scaledCenter.x = target->sphereCenter.x * target->scale;
                        scaledCenter.y = target->sphereCenter.y * target->scale;
                        scaledCenter.z = target->sphereCenter.z * target->scale;
                        RtQuatTransformVectors(&transformedCenter, &scaledCenter, 1, &target->rot);
                        targetPos.x = transformedCenter.x + target->pos.x;
                        targetPos.y = transformedCenter.y + target->pos.y;
                        targetPos.z = transformedCenter.z + target->pos.z;
                        targetPos.y = 0.1f * (target->height * target->scale) +
                                      targetPos.y + 0.0f;
                        mdlLookAtSetTargetPosXYZ(unit->mdl, &targetPos);
                    }
                    else
                    {
                        mdlLookAtRequestReturnToPose(unit->mdl);
                        unit->lookAtTargetId = 0;
                    }
                }
                break;
        }
    }
}

// FUN_002880e0
void btlUnitSetPersonaDrawFlag(BtlUnit* unit, u16 value)
{
    if (unit != NULL && unit->genus == UNIT_GENUS_PS)
    {
        unit->personaDrawFlag = value;
    }
}


// FUN_00288110


void btlUnitDisableLookAt(BtlUnit* unit)
{
    s32 result;

    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0 &&
        (result = mdlLookAtIsActive(unit->mdl)) != 0)
    {
        mdlLookAtRequestSnap(unit->mdl);
        mdlLookAtRequestReturnToPose(unit->mdl);
    }
}

// FUN_00288170
void btlUnitInitLookAtPacket(void* work)
{
    BtlUnitPacketLookAt* packet;

    packet = (BtlUnitPacketLookAt*)work;

    if (packet->unit != NULL)
    {
        packet->unit->packetCount++;
    }
}

/* Update of the look-at packet: sets the look-at target position (limits 70 pitch, 75 yaw, blend factor) on one unit,
 * or on every party unit with flag ALLPLAYER (enemies with ALLENEMY), and applies model mode 3. */
// FUN_00288190
u32 btlUnitUpdateLookAtPacket(void* work)
{
    BtlUnitPacketLookAt* packet;
    Battle* btl;
    BtlUnit* curr;
    BtlUnit* unit;
    f32 maxPitchAngle1;
    f32 maxYawAngle1;
    f32 maxPitchAngle2;
    f32 maxYawAngle2;
    f32 maxPitchArg1;
    f32 maxYawArg1;
    f32 maxPitchArg2;
    f32 maxYawArg2;

    packet = (BtlUnitPacketLookAt*)work;

    if (packet->flags & BTLUNIT_LOOKAT_FLAG_ALLPLAYER)
    {
        btl = gBtl;
        curr = btl->unitLists[UNIT_GENUS_PC].tail;
        while (curr != NULL)
        {
            if (curr->flags3 & BTLUNIT_FLAG3_IN_BATTLE)
            {
                if (&maxPitchAngle1 != NULL)
                {
                    maxPitchAngle1 = 70.0f;
                }

                if (&maxYawAngle1 != NULL)
                {
                    maxYawAngle1 = 75.0f;
                }

                maxYawArg1 = maxYawAngle1;
                maxPitchArg1 = maxPitchAngle1;

                if (curr->flags2 & BTLUNIT_FLAG2_UPDATE)
                {
                    mdlLookAtSetMaxAngles(curr->mdl, maxPitchArg1, maxYawArg1);
                }

                if (curr->flags2 & BTLUNIT_FLAG2_UPDATE)
                {
                    mdlLookAtSetBlendRotFactor(curr->mdl, sBtlUnitLookAtBlend);
                }

                curr->lookAtMode = BTLUNIT_LOOKAT_MODE_TARGETPOS;
                curr->lookAtTargetPos = packet->targetPos;
                btlUnitApplyModelMode(curr, BTLUNIT_MODEL_LOOK_AT);
            }

            curr = curr->prev;
        }
    }
    else
    {
        unit = packet->unit;

        if (&maxPitchAngle2 != NULL)
        {
            maxPitchAngle2 = 70.0f;
        }

        if (&maxYawAngle2 != NULL)
        {
            maxYawAngle2 = 75.0f;
        }

        maxYawArg2 = maxYawAngle2;
        maxPitchArg2 = maxPitchAngle2;

        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
        {
            mdlLookAtSetMaxAngles(unit->mdl, maxPitchArg2, maxYawArg2);
        }

        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
        {
            mdlLookAtSetBlendRotFactor(unit->mdl, sBtlUnitLookAtBlend);
        }

        unit->lookAtMode = BTLUNIT_LOOKAT_MODE_TARGETPOS;
        unit->lookAtTargetPos = packet->targetPos;
        btlUnitApplyModelMode(unit, BTLUNIT_MODEL_LOOK_AT);
    }

    return 1;
}

// FUN_00288340
void btlUnitDestroyLookAtPacket(void* work)
{
    BtlUnitPacketLookAt* packet;

    packet = (BtlUnitPacketLookAt*)work;

    if (packet->unit != NULL)
    {
        packet->unit->packetCount--;
    }
}

/* W389 measured: opt_propagation off nd2216->2197, object 3760/3776 -> 3672/3776. */
// FUN_00288360
BtlPacket* btlUnitCreateLookAtPacket(BtlUnit* unit, const RwV3d* targetPos, u16 flags)
{
    BtlPacket* packet;
    BtlUnitPacketLookAt* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_LOOKAT, sizeof(BtlUnitPacketLookAt));
    
    packet->initFunc = btlUnitInitLookAtPacket;
    packet->updateFunc = btlUnitUpdateLookAtPacket;
    packet->destroyFunc = btlUnitDestroyLookAtPacket;

    work = (BtlUnitPacketLookAt*)packet->workData;

    work->unit = unit;
    work->flags = flags;
    work->targetPos = *targetPos;

    return packet;
}


// FUN_00288400
void btlUnitInitLookAtUnitPacket(void* work)
{
    BtlUnitPacketLookAtUnit* packet;

    packet = (BtlUnitPacketLookAtUnit*)work;

    if (packet->unit != NULL)
    {
        packet->unit->packetCount++;
    }

    packet->targetUnit->packetCount++;
}

/* Update of the look-at-unit packet: like the look-at packet, but the target is another unit (lookAtTargetId) for one
 * unit or a whole side. */
// FUN_00288430
u32 btlUnitUpdateLookAtUnitPacket(void* work)
{
    BtlUnitPacketLookAtUnit* packet;
    f32 maxPitchAngle1;
    f32 maxYawAngle1;
    f32 maxPitchAngle2;
    f32 maxYawAngle2;
    f32 maxPitchAngle3;
    f32 maxYawAngle3;
    f32 maxPitchArg1;
    f32 maxYawArg1;
    f32 maxPitchArg2;
    f32 maxYawArg2;
    f32 maxPitchArg3;
    f32 maxYawArg3;



    packet = (BtlUnitPacketLookAtUnit*)work;

    if ((packet->flags & (BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY)) != 0)
    {
        if (packet->flags & BTLUNIT_LOOKAT_FLAG_ALLPLAYER)
        {
            Battle* btl;
            BtlUnit* curr;
            BtlUnit* targetUnit;
            btl = gBtl;
            curr = btl->unitLists[UNIT_GENUS_PC].tail;
            while (curr != NULL)
            {
                if (curr->flags3 & BTLUNIT_FLAG3_IN_BATTLE)
                {
                    targetUnit = packet->targetUnit;
                    if (&maxPitchAngle1 != NULL)
                    {
                        maxPitchAngle1 = 70.0f;
                    }

                    if (&maxYawAngle1 != NULL)
                    {
                        maxYawAngle1 = 75.0f;
                    }

                    maxYawArg1 = maxYawAngle1;
                    maxPitchArg1 = maxPitchAngle1;

                    if (curr->flags2 & BTLUNIT_FLAG2_UPDATE)
                    {
                        mdlLookAtSetMaxAngles(curr->mdl, maxPitchArg1, maxYawArg1);
                    }

                    if (curr->flags2 & BTLUNIT_FLAG2_UPDATE)
                    {
                        mdlLookAtSetBlendRotFactor(curr->mdl, sBtlUnitLookAtBlend);
                    }

                    curr->lookAtMode = BTLUNIT_LOOKAT_MODE_TARGETUNIT;
                    curr->lookAtTargetId = targetUnit->id;
                    btlUnitApplyModelMode(curr, BTLUNIT_MODEL_LOOK_AT);
                }

                curr = curr->prev;
            }
        }

        if (packet->flags & BTLUNIT_LOOKAT_FLAG_ALLENEMY)
        {
            Battle* btl;
            BtlUnit* curr;
            BtlUnit* targetUnit;
            btl = gBtl;
            curr = btl->unitLists[UNIT_GENUS_EC].tail;
            while (curr != NULL)
            {
                if (curr->flags3 & BTLUNIT_FLAG3_IN_BATTLE)
                {
                    targetUnit = packet->targetUnit;
                    if (&maxPitchAngle2 != NULL)
                    {
                        maxPitchAngle2 = 70.0f;
                    }

                    if (&maxYawAngle2 != NULL)
                    {
                        maxYawAngle2 = 75.0f;
                    }

                    maxYawArg2 = maxYawAngle2;
                    maxPitchArg2 = maxPitchAngle2;

                    if (curr->flags2 & BTLUNIT_FLAG2_UPDATE)
                    {
                        mdlLookAtSetMaxAngles(curr->mdl, maxPitchArg2, maxYawArg2);
                    }

                    if (curr->flags2 & BTLUNIT_FLAG2_UPDATE)
                    {
                        mdlLookAtSetBlendRotFactor(curr->mdl, sBtlUnitLookAtBlend);
                    }

                    curr->lookAtMode = BTLUNIT_LOOKAT_MODE_TARGETUNIT;
                    curr->lookAtTargetId = targetUnit->id;
                    btlUnitApplyModelMode(curr, BTLUNIT_MODEL_LOOK_AT);
                }

                curr = curr->prev;
            }
        }
    }
    else
    {
        BtlUnit* targetUnit;
        BtlUnit* unit;
        targetUnit = packet->targetUnit;
        unit = packet->unit;
        if (&maxPitchAngle3 != NULL)
        {
            maxPitchAngle3 = 70.0f;
        }

        if (&maxYawAngle3 != NULL)
        {
            maxYawAngle3 = 75.0f;
        }

        maxYawArg3 = maxYawAngle3;
        maxPitchArg3 = maxPitchAngle3;

        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
        {
            mdlLookAtSetMaxAngles(unit->mdl, maxPitchArg3, maxYawArg3);
        }

        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
        {
            mdlLookAtSetBlendRotFactor(unit->mdl, sBtlUnitLookAtBlend);
        }

        unit->lookAtMode = BTLUNIT_LOOKAT_MODE_TARGETUNIT;
        unit->lookAtTargetId = targetUnit->id;
        btlUnitApplyModelMode(unit, BTLUNIT_MODEL_LOOK_AT);
    }

    return 1;
}

// FUN_002886b0
void btlUnitDestroyLookAtUnitPacket(void* work)
{
    BtlUnitPacketLookAtUnit* packet;

    packet = (BtlUnitPacketLookAtUnit*)work;

    if (packet->unit != NULL)
    {
        packet->unit->packetCount--;
    }

    packet->targetUnit->packetCount--;
}


// FUN_002886e0
BtlPacket* btlUnitCreateLookAtUnitPacket(BtlUnit* unit, BtlUnit* targetUnit, u16 flags)
{
    BtlPacket* packet;
    BtlUnitPacketLookAtUnit* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_LOOKATUNIT, sizeof(BtlUnitPacketLookAtUnit));

    packet->initFunc = btlUnitInitLookAtUnitPacket;
    packet->updateFunc = btlUnitUpdateLookAtUnitPacket;
    packet->destroyFunc = btlUnitDestroyLookAtUnitPacket;

    work = (BtlUnitPacketLookAtUnit*)packet->workData;

    work->unit = unit;
    work->targetUnit = targetUnit;
    work->flags = flags;

    return packet;
}

// FUN_00288760
void btlUnitInitLookAtDeactivatePacket(void* work)
{
    BtlUnitPacketLookAtDeactivate* packet;

    packet = (BtlUnitPacketLookAtDeactivate*)work;

    if (packet->unit != NULL)
    {
        packet->unit->packetCount++;
    }
}

/* Update of the look-at deactivate packet: switches the look-at target of the unit (or of a whole side) off with a
 * blend. */
// FUN_00288780
u32 btlUnitUpdateLookAtDeactivatePacket(void* work)
{
    BtlUnitPacketLookAtDeactivate* packet;
    Battle* btl;
    BtlUnit* curr;
    BtlUnit* unit;

    packet = (BtlUnitPacketLookAtDeactivate*)work;

    if (packet->flags & (BTLUNIT_LOOKAT_FLAG_ALLPLAYER | BTLUNIT_LOOKAT_FLAG_ALLENEMY))
    {
        if (packet->flags & BTLUNIT_LOOKAT_FLAG_ALLPLAYER)
        {
            btl = gBtl;
            curr = btl->unitLists[UNIT_GENUS_PC].tail;
            while (curr != NULL)
            {
                if (curr->flags3 & BTLUNIT_FLAG3_IN_BATTLE && 
                    curr->flags2 & BTLUNIT_FLAG2_UPDATE)
                {
                    mdlLookAtSetBlendRotFactor(curr->mdl, sBtlUnitLookAtBlendRot);
                    mdlLookAtSetMaxAngles(curr->mdl, 70.0f, 75.0f);
                    mdlLookAtRequestReturnToPose(curr->mdl);

                    curr->lookAtMode = BTLUNIT_LOOKAT_MODE_NONE;
                }

                curr = curr->prev;
            }
        }

        if (packet->flags & BTLUNIT_LOOKAT_FLAG_ALLENEMY)
        {
            btl = gBtl;
            curr = btl->unitLists[UNIT_GENUS_EC].tail;
            while (curr != NULL)
            {
                if (curr->flags3 & BTLUNIT_FLAG3_IN_BATTLE && 
                    curr->flags2 & BTLUNIT_FLAG2_UPDATE)
                {
                    mdlLookAtSetBlendRotFactor(curr->mdl, sBtlUnitLookAtBlendRot);
                    mdlLookAtSetMaxAngles(curr->mdl, 70.0f, 75.0f);
                    mdlLookAtRequestReturnToPose(curr->mdl);

                    curr->lookAtMode = BTLUNIT_LOOKAT_MODE_NONE;
                }

                curr = curr->prev;
            }
        }
    }
    else
    {
        unit = packet->unit;
        if (unit->flags2 & BTLUNIT_FLAG2_UPDATE)
        {
            mdlLookAtSetBlendRotFactor(unit->mdl, sBtlUnitLookAtBlendRot);
            mdlLookAtSetMaxAngles(unit->mdl, 70.0f, 75.0f);
            mdlLookAtRequestReturnToPose(unit->mdl);

            unit->lookAtMode = BTLUNIT_LOOKAT_MODE_NONE;
        }
    }

    return 1;
}

// FUN_00288930
void btlUnitDestroyLookAtDeactivatePacket(void* work)
{
    BtlUnitPacketLookAtDeactivate* packet;

    packet = (BtlUnitPacketLookAtDeactivate*)work;

    if (packet->unit != NULL)
    {
        packet->unit->packetCount--;
    }
}
/* Recovered battle-misc harvest: 0x00287EA0-0x00289650 */
// FUN_00288950
BtlPacket* btlUnitCreateLookAtDeactivatePacket(BtlUnit* unit, u16 flags)
{
    BtlPacket* packet;
    BtlUnitPacketLookAtDeactivate* work;

    packet = btlPacketCreate(BTLUNIT_PACKET_LOOKATDEACTIVATE, sizeof(BtlUnitPacketLookAtDeactivate));

    packet->initFunc = btlUnitInitLookAtDeactivatePacket;
    packet->updateFunc = btlUnitUpdateLookAtDeactivatePacket;
    packet->destroyFunc = btlUnitDestroyLookAtDeactivatePacket;

    work = (BtlUnitPacketLookAtDeactivate*)packet->workData;

    work->unit = unit;
    work->flags = flags;

    return packet;
}

// FUN_002889C0
void btlUnitInitFromCharId(BtlUnit* unit, u32 id)
{
    const BtlActorGeometry* geometry;
    u8 weaponType;

    unit->charId = id;
    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
        unit->datUnit->id = id;
        datUnitInit(unit->datUnit, UNIT_GENUS_PC, id);
        if (unit->charId == 1)
        {
            const BtlPlayerActorRecord* record;

            weaponType = datCalcGetHeldWeaponType(unit->datUnit);
            unit->scale = (f32)gBtlPlayerActorRecords[weaponType].scale / 100.0f;
            unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
            record = &gBtlPlayerActorRecords[weaponType];
            unit->animations = record->table;
            unit->animCount = 0x1a;
            geometry = &record->geometry;
        }
        else
        {
            const BtlPartyActorRecord* record;

            unit->scale = (f32)gBtlPartyActorRecords[id].scale / 100.0f;
            unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
            record = &gBtlPartyActorRecords[id];
            unit->animations = record->table;
            unit->animCount = 0x17;
            geometry = &record->geometry;
        }
        break;

    case UNIT_GENUS_EC:
    {
        const BtlEnemyActorRecord* record;

        unit->datUnit->id = id;
        unit->scale = (f32)gBtlEnemyActorRecordTable[id].scale / 100.0f;
        unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
        record = &gBtlEnemyActorRecordTable[id];
        unit->animations = record->table;
        unit->animCount = 0x13;
        geometry = &record->geometry;
        break;
    }

    case UNIT_GENUS_PS:
    {
        const BtlCharRecord* record;

        unit->scale = (f32)gBtlPersonaActorRecords[id].scale / 100.0f;
        unit->flags2 |= BTLUNIT_FLAG2_DIRTY;
        record = &gBtlPersonaActorRecords[id];
        geometry = &record->geometry;
        unit->animations = record->table;
        unit->animCount = 6;
        break;
    }

    case 3: // no record table for this genus; retail's compare chain still tests it
        break;
    }

    unit->sphereCenter.x = geometry->center[0];
    unit->sphereCenter.y = geometry->center[1];
    unit->sphereCenter.z = geometry->center[2];
    unit->height = geometry->height;
    unit->sphereRadius = geometry->radius;
    btlEffectInitUnitGauges(unit, &unit->hpGauge);
}

// FUN_00288DA0
const BtlActorGeometry* btlUnitGetActorGeometry(BtlUnit* unit, u16 mode)
{
    const BtlActorGeometry* result;
    const BtlActorGeometry* special;
    u32 modeNine;
    u32 charId;
    u8 unitId;

    charId = unit->charId;
    switch (mode)
    {
    case 9:
        modeNine = 1;
        break;
    default:
        modeNine = 0;
        break;
    }

    switch (unit->genus)
    {
    case UNIT_GENUS_PC:
        if (charId == 1)
        {
            unitId = datCalcGetHeldWeaponType(unit->datUnit);
            result = modeNine
                ? &gBtlPlayerActorRecords[unitId].geometry9
                : &gBtlPlayerActorRecords[unitId].geometry;
        }
        else
        {
            result = modeNine
                ? &gBtlPartyActorRecords[charId].geometry9
                : &gBtlPartyActorRecords[charId].geometry;
        }
        break;

    case UNIT_GENUS_EC:
        /* The enemy's own geometry when it has one. The lookup has its own variable and each arm assigns the result:
         * retail keeps the arm of the copy as a `b` stub (beqz; b at 0x00288ED8 / 0x00288EE0), which a single
         * `if (result == NULL)` on one variable folds into one bnez (nd 43). */
        special = btlBossGetUnitGeometryOverride(unit);
        if (special != NULL)
        {
            result = special;
        }
        else
        {
            result = modeNine
                ? &gBtlEnemyActorRecordTable[charId].geometry9
                : &gBtlEnemyActorRecordTable[charId].geometry;
        }
        break;

    case UNIT_GENUS_PS:
        result = &gBtlPersonaActorRecords[charId].geometry;
        break;

    default:
        result = NULL;
        break;
    }

    return result;
}

// FUN_00288f80
void btlUnitInitPersona(BtlUnit* unit, u32 personaId)
{
    if (unit->personaUnit == NULL)
    {
        unit->personaUnit = btlUnitCreate(UNIT_GENUS_PS);
    }

    btlUnitInitFromCharId(unit->personaUnit, personaId);
}


// FUN_00288FE0


BtlUnit* btlUnitFindByGenusAndCharId(u16 genus, u16 charId)
{
    BtlUnit* unit;
    u32 targetCharId;

    unit = gBtl->unitLists[genus].tail;
    targetCharId = charId;
    while (unit != NULL)
    {
        if (unit->charId == targetCharId)
        {
            return unit;
        }
        unit = unit->prev;
    }

    return NULL;
}

/* W389 measured: opt_lifetimes on + opt_propagation off nd503->498, object 1136/1136 -> 1116/1136. */
// FUN_00289030
BtlUnit* btlUnitFindFromId(u16 id)
{
    u32 i;
    Battle* btl;
    u32 _id;
    BtlUnitList* list;
    BtlUnit* curr;

    i = 0;
    btl = gBtl;
    _id = id;
    for (; i < UNIT_GENUS_MAX; i++)
    {
        list = &btl->unitLists[i];
        curr = list->tail;
        while (curr != NULL)
        {
            if (curr->id == _id)
            {
                return curr;
            }

            curr = curr->prev;
        }
    }

    return NULL;
}

// FUN_002890A0
int btlUnitCompareCameraDistance(const void* entryA, const void* entryB)
{
    RwV3d firstDelta;
    RwV3d secondDelta;
    RwV3d cameraPos;
    RwMatrix* matrix;
    BtlUnitSortEntry* first;
    BtlUnitSortEntry* second;
    f32 firstDistance;
    matrix = RwFrameGetLTM((RwFrame*)kwlnGetMainCamera()->object.object.parent);
    cameraPos = matrix->pos;
    first = *(BtlUnitSortEntry* const*)entryA;
    second = *(BtlUnitSortEntry* const*)entryB;
    firstDelta.x = mdlGetMatrix(first->mdl)->pos.x - cameraPos.x;
    firstDelta.y = mdlGetMatrix(first->mdl)->pos.y - cameraPos.y;
    firstDelta.z = mdlGetMatrix(first->mdl)->pos.z - cameraPos.z;
    secondDelta.x = mdlGetMatrix(second->mdl)->pos.x - cameraPos.x;
    secondDelta.y = mdlGetMatrix(second->mdl)->pos.y - cameraPos.y;
    secondDelta.z = mdlGetMatrix(second->mdl)->pos.z - cameraPos.z;
    firstDistance = RwV3dLength(&firstDelta);
    return (int)(firstDistance - RwV3dLength(&secondDelta));
}

/* Draws the lit unit models (battle unit resources with a light colour) in camera-distance order, lighting each with its own colours
 * and restoring the scene lights afterwards. */
// FUN_002891E0
void btlUnitDrawFrontModels(void)
{
    ResrcModelChar* resources[15];
    RwRGBAReal savedAmbientColor;
    RwRGBAReal savedDirectionalColor;
    RwRGBAReal savedExtraColor;
    RwMatrix savedDirectionalMat;
    RwMatrix savedExtraMat;
    RwRGBA clearColor;
    ResrcLightChar* lightRes;
    BtlUnit* unit;
    s32 count;
    s32 list;
    s32 i;
    u32 first;
    u16 wpnIdx;

    count = 0;
    for (list = 0; list < 2; list++)
    {
        BtlUnitList* unitList = &gBtl->unitLists[list];

        for (unit = unitList->tail; unit != NULL; unit = unit->prev)
        {
            if ((unit->flags3 & BTLUNIT_FLAG3_UNK800) != 0 && unit->resTypeId != 0)
            {
                ResrcModelChar* resource = (ResrcModelChar*)resrcMngGetRes(gMtScene->resManager, unit->resTypeId);

                if ((resource->base.flags & RESRC_FLAG_VISIBLE) == 0)
                {
                    resources[count] = resource;
                    count++;
                }
            }
        }
    }

    if (count != 0)
    {
        first = 1;
        savedAmbientColor = kwlnGetAmbientLight()->color;
        savedDirectionalColor = kwlnGetDirectionalLight()->color;
        savedDirectionalMat = ((RwFrame*)kwlnGetDirectionalLight()->object.object.parent)->modelling;
        savedExtraColor = kwlnGetSecondaryLight()->color;
        savedExtraMat = ((RwFrame*)kwlnGetSecondaryLight()->object.object.parent)->modelling;

        qsort(resources, count, 4, btlUnitCompareCameraDistance);
        lightRes = (ResrcLightChar*)MT_Scene_GetResListHead(RESRC_TYPE_LIGHTCHAR);
        RpLightSetColor(kwlnGetAmbientLight(), &lightRes->ambientColor);
        RpLightSetColor(kwlnGetSecondaryLight(), &lightRes->directionalColor);
        RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent, &lightRes->directionalMat, rwCOMBINEREPLACE);
        for (i = count - 1; i >= 0; i--)
        {
            ResrcModelChar* resource = resources[i];

            RpLightSetColor(kwlnGetDirectionalLight(), &resource->lightColor);
            RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent, &resource->directionalMat, rwCOMBINEREPLACE);
            if (RwCameraBeginUpdate(kwlnGetMainCamera()))
            {
                if (first)
                {
                    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
                    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
                    RwRenderStateSet(7, 2);
                    RwRenderStateSet(0xe, 0);
                    RwRenderStateSet(6, 0);
                    RwRenderStateSet(8, 0);
                    RwRenderStateSet(9, 2);
                    RwRenderStateSet(0xc, 1);
                    RwRenderStateSet(1, 0);
                    mdlFileEmitMaskedFrame1Packet();
                    clearColor.r = 0;
                    clearColor.g = 0;
                    clearColor.b = 0;
                    clearColor.a = 0xff;
                    effMiscDrawScreenColor(&clearColor, 0);
                    mdlFileRestoreFrame1Packet();
                    first = 0;
                }
                wpnIdx = resource->mdl->runtimeData.cueAndEffectState.effectLayer;
                mdlSetEffectLayer(resource->mdl, MDL_EFFECT_LAYER_FRONT);
                mdlDraw(resource->mdl);
                mdlSetEffectLayer(resource->mdl, wpnIdx);
                RwCameraEndUpdate(kwlnGetMainCamera());
            }
        }
        RpLightSetColor(kwlnGetAmbientLight(), &savedAmbientColor);
        RpLightSetColor(kwlnGetSecondaryLight(), &savedExtraColor);
        RpLightSetColor(kwlnGetDirectionalLight(), &savedDirectionalColor);
        RwFrameTransform((RwFrame*)kwlnGetSecondaryLight()->object.object.parent, &savedExtraMat, rwCOMBINEREPLACE);
        RwFrameTransform((RwFrame*)kwlnGetDirectionalLight()->object.object.parent, &savedDirectionalMat, rwCOMBINEREPLACE);
    }
}

