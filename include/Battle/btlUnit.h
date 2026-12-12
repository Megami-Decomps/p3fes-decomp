#ifndef BTLUNIT_H
#define BTLUNIT_H

#include "Utils.h"
#include "Battle/btlPacket.h"
#include "Battle/btlTarget.h"
#include "rw/rtquat.h"

/* Follow-up animation IDs for modes 4 through 7. */
#define BTLUNIT_ANIM_MODE4_FOLLOWUP 13
#define BTLUNIT_ANIM_MODE5_FOLLOWUP 15
#define BTLUNIT_ANIM_MODE6_FOLLOWUP 24
#define BTLUNIT_ANIM_MODE7_FOLLOWUP 25

/* Playback mode, not an animation ID. */
#define BTLUNIT_ANIM_MODE_ONCE_NO_IDLE 2

#define BTLUNIT_FLAG_FADE (1 << 0) // 0x01
#define BTLUNIT_FLAG_CAMERA_FADE 0x2
#define BTLUNIT_FLAG_OVERRIDE_FADE 0x4

#define BTLUNIT_FLAG2_UNK01  (1 << 0)  // 0x01
#define BTLUNIT_FLAG2_UPDATE (1 << 1)  // 0x02
#define BTLUNIT_FLAG2_DIRTY  (1 << 2)  // 0x04
#define BTLUNIT_FLAG2_REUSE_MODEL 0x8 // Provisional name: No isolating read; may mark registration or borrowed ownership.

#define BTLUNIT_FLAG3_DEAD   (1 << 0) // 0x01
#define BTLUNIT_FLAG3_UNK02  (1 << 1) // 0x02
#define BTLUNIT_FLAG3_OBSTACLE (1 << 2) // 0x04. The unit's footprint is linked into the path search (btlTargetAddUnitObstacle sets it, btlTargetRemoveUnitObstacle clears it)
#define BTLUNIT_FLAG3_IN_BATTLE (1 << 3) // 0x08. The unit takes part in the battle: set at creation, cleared at exit, tested wherever targets are collected
#define BTLUNIT_FLAG3_ENDURE (1 << 4) // 0x10
#define BTLUNIT_FLAG3_DEAD_POSE 0x20u
#define BTLUNIT_FLAG3_UNK40  (1 << 6) // 0x40
#define BTLUNIT_FLAG3_UNK1000 (1 << 12) // 0x1000
#define BTLUNIT_FLAG3_UNK800 (1 << 11) // 0x800
#define BTLUNIT_FLAG3_NOROT  (1 << 13) // 0x2000
#define BTLUNIT_FLAG3_UNK400 (1 << 10) // 0x400
#define BTLUNIT_FLAG3_SKIP_DEATH_FADE 0x100 // Provisional name: Both already-queued and boss override contexts suppress the sequence.
#define BTLUNIT_FLAG3_USE_REACTION_22 0x80 // Provisional name: May be actor-specific, no generic reaction description established.
#define BTLUNIT_FLAG3_USE_REVIVE_ANIM_19 0x200 // Provisional name: Animation remapping by boss and other tests may broaden scope.

#define BTLUNIT_MOVEMENTFLAGS_MOVE   (1 << 0) // 0x01
#define BTLUNIT_MOVEMENTFLAGS_ROTATE (1 << 1) // 0x02
#define BTLUNIT_MOVEMENTFLAGS_PATH   (1 << 4) // 0x10. Follow the current route

#define BTLUNIT_LOOKAT_FLAG_ALLPLAYER (1 << 0) // 0x01
#define BTLUNIT_LOOKAT_FLAG_ALLENEMY  (1 << 1) // 0x02

#define BTLUNIT_POSROTCOL_FLAG_SETPOS (1 << 0) // 0x01
#define BTLUNIT_POSROTCOL_FLAG_SETROT (1 << 1) // 0x02
#define BTLUNIT_POSROTCOL_FLAG_SETCOL (1 << 2) // 0x04  

typedef struct DatUnit DatUnit;
typedef struct Model Model;
typedef struct BtlPacket BtlPacket;
struct BtlAction;

// TODO
// The paired modes of btlUnitApplyModelMode and btlUnitRestoreModelMode.
typedef enum
{
    BTLUNIT_MODEL_FULL_SHADOW = 1,
    BTLUNIT_MODEL_SPECIAL_TRANSPARENCY = 2,
    BTLUNIT_MODEL_LOOK_AT = 3,
    BTLUNIT_MODEL_CUE_HOLD = 4,
    BTLUNIT_MODEL_HIDE = 5,
} BtlUnitModelMode;

typedef enum
{
    BTLUNIT_COL_MAIN,

    BTLUNIT_COL_MAX = 5
} BtlUnitColor;

typedef enum
{
    BTLUNIT_LOOKAT_MODE_NONE,
    BTLUNIT_LOOKAT_MODE_TARGETPOS,
    BTLUNIT_LOOKAT_MODE_TARGETUNIT
} BtlUnitLookAtMode;

typedef struct BtlUnit BtlUnit;

// 20 bytes. Gauge animation state; a negative pending value means no change is queued
typedef struct BtlUnitGauge
{
    f32 pending;  // 0x00. Target ratio, -1.0 when none
    f32 current;  // 0x04. Displayed ratio
    f32 from;     // 0x08. Ratio the running animation started from
    f32 to;       // 0x0c. Ratio it moves to
    s16 frame;    // 0x10. -1 when idle
    u8 unkData2[0x02];
} BtlUnitGauge;

// 10 bytes. One animation entry in a per-actor model table.
typedef struct BtlUnitAnimInfo
{
    s16 frameCount; // 0x00. Animation length in frames: btlUnitGetAnimFrameCount divides it by scale * speedPercent / 100; the hold-at-end animations (animFlags 4) copy it to holdStartFrame
    s16 speedPercent;
    s16 holdFrames;
    s16 reachOffset; // Provisional name: one reader (btlUnitGetAnimReach) carries the reading and the unit of the value is inferred
    s16 blendFrames;
} BtlUnitAnimInfo;
typedef char BtlUnitAnimInfoSizeCheck[(sizeof(BtlUnitAnimInfo) == 0x0a) ? 1 : -1];


// 2616 bytes
struct BtlUnit
{
    u16 flags;                    // 0x00. See 'BTLUNIT_FLAG_*'
    RwV3d pos;                    // 0x04
    RwV3d posOffset;              // 0x10
    RtQuat rot;                   // 0x1c
    f32 scale;                    // 0x2c
    RwRGBA cols[BTLUNIT_COL_MAX]; // 0x30
    RwRGBA fadeTarget;            // 0x44. Colour the fade in progress moves to
    RwRGBA fadeStart;             // 0x48. Colour it started from
    u16 fadeFrames;               // 0x4c. Frames left, counted down from 8
    RwRGBA drawColor;             // 0x4e. Colour the unit was last drawn with
    u8 pad52[0x02];
    RwV3d lightPos;               // 0x54. Position of the battle effect light on this unit: btlEplStepUnitFadeInOut stores the helper-bone or effect position, btlPacketResetUnit clears it, btlMainUpdateUnitLight aims the light from it
    RwRGBAReal startLightColor;   // 0x60. Light colour a battle effect fade started from
    union
    {
        RtQuat lightColorQuat;           // 0x70
        RwRGBAReal lightColor;   // 0x70. Light color used by the battle lighting packets
    };
    RwV3d sphereCenter;           // 0x80
    f32 height;                   // 0x8c. Height of the unit in model units, before 'scale' (150 by default, else the actor record's geometry height): sphereCenter.y starts at half of it, and the camera, ground and target offsets are fractions of it above the centre
    f32 sphereRadius;             // 0x90
    s16 cellX;                    // 0x94. Grid cell x of the unit (out parameter of btlTargetPositionToCell); world x = cellX * 25 - 1750
    s16 cellZ;                    // 0x96. Grid cell z of the unit; world z = cellZ * 25 - 1750
    u32 flags2;                   // 0x98. Temp name. See 'BTLUNIT_FLAG2_*'
    u32 flags3;                   // 0x9c. Temp name. See 'BTLUNIT_FLAG3_*'
    u16 packetCount;              // 0xa0
    u8 genus;                     // 0xa2. See enum 'UnitGenus'
    u16 charId;                   // 0xa4
    u32 id;                       // 0xa8
    union
    {
        s32 unk_ac;               // 0xac
        u8 personaDrawFlag;       // 0xac. Genus 2 only: the unit keeps one byte here
    };
    u16 lookAtMode;               // 0xb0. See enum 'BtlUnitLookAtMode'
    u32 lookAtTargetId;           // 0xb4
    RwV3d lookAtTargetPos;        // 0xb8
    u32 stateFlags;                   // 0xc4. Move or rotate packet options; see BtlMovePacketFlags and BtlUnitRotateFlag
    u16 movementFlags;            // 0xc8. See 'BTLUNIT_MOVEMENTFLAGS_*'
    u8 unkData2[0x02];
    f32 movementStep;             // 0xcc. Distance to traverse per update
    RwV3d targetRot;              // 0xd0
    RwV3d moveTargetPos;          // 0xdc. Where the current move packet ends the unit: the target, or the target pulled back by stoppingDistance along the last route segment (btlUnitUpdateMovePacket); the battle camera frames the actor from it
    union
    {
        s32 stoppingDistanceBits;               // 0xe8
        f32 stoppingDistance;     // 0xe8. Move-packet separation
    };
    BtlTargetRoute route;         // 0xec. Route status is at 0x4f0.
    f32 turnDivisor;              // 0x4f4. Fractional rotation step divisor
    s32 unused04f8; // 0x4f8. written only by btlUnitUpdateRotatePacket (zeroed when a rotation starts, beside stoppingDistanceBits); nothing reads it
    BtlTargetObstacle obstacle;   // 0x4fc. Footprint used by the party path search
    u16 animFlags;                // 0x9cc. Animation flags (BtlUnitAnimFlag): 1 set while the resistance-nullified animation packet runs, 2 freeze (speed 0), 4 hold at the end frame btlUnitAnimate sets up for animations 7 and 15 (holdStartFrame / holdFramesLeft), 8 skip the automatic move animation this frame
    u16 currentAnimId;            // 0x9ce. Logical animation ID, before model-slot mapping
    u16 animMode;                 // 0x9d0. Mode of the last btlUnitAnimate call; btlUnitUpdateAnimation switches on it: 0 back to idleAnimId when the animation ends, 3 hold the last frame, 4 to 7 chain to animation 13, 15, 24 or 25
    f32 animSpeed;                // 0x9d4. Playback speed of the current animation (btlUnitAnimate: speed * the table entry's speedPercent / 100)
    u16 animCount;                // 0x9d8. Entries of the animations table, the bound of every animations[] access (0x1a party leader, 0x17 party, 0x13 enemy, 6 persona; btlUnitInitFromCharId)
    s16 holdStartFrame;           // 0x9da
    s16 holdFramesLeft;           // 0x9dc
    u8 unkData6b[0x02];
    s16 idleAnimId;               // 0x9e0. Animation the unit returns to when a one-shot animation ends; btlUnitUpdateIdleAnimFromStatus picks it from the unit's state (0 normal, 3 bad status, 9 down, 0x11 low HP, 0x12 dead)
    s16 pendingBlendFrames;                  // 0x9e2 // Provisional name: three readers use it and whether the value is a frame count or a countdown is read, not traced
    f32 idleAnimSpeed;            // 0x9e4. Speed idleAnimId is replayed at (the speed argument of btlUnitAnimate)
    s8 idleAnimMode;              // 0x9e8. Mode idleAnimId is replayed with (the mode argument of btlUnitAnimate)
    u8 unkData6c[0x03];
    const BtlUnitAnimInfo* animations; // 0x9ec
    s8 formationSlot;             // 0x9f0. Slot of the unit in gBtl->formationOccupancy, -1 when it has none (btlFormationSetSlotOccupancy); the boss camera scenes index cameraKeysParty with it
    u8 pad_09f1;
    u16 resTypeId;                // 0x9f2
    Model* mdl;                   // 0x9f4
    struct BtlEffectHandle* effectHandle; // 0x9f8
    struct BtlEffectPool* effectPool; // 0x9fc. Pool of 0x30 battle effect nodes owned by the unit (btlEffectAllocPool in btlUnitCreate, freed with the unit)
    BtlUnit* personaUnit;         // 0xa00
    union
    {
        u8 unkData8[0x28];
        struct
        {
            BtlUnitGauge hpGauge;     // 0xa04
            BtlUnitGauge spGauge;     // 0xa18
        };
    };
    DatUnit* datUnit;             // 0xa2c
    BtlUnit* prev;                // 0xa30
    BtlUnit* next;                // 0xa34
};

// TODO
typedef enum
{
    BTLUNIT_PACKET_ANIM = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0),
    BTLUNIT_PACKET_SETANIMFRAME = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 2),
    BTLUNIT_PACKET_ANIMBLEND = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 3),
    BTLUNIT_PACKET_RETURNTOIDLEANIM = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 4),
    BTLUNIT_PACKET_WAITIDLEANIM = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 5),
    BTLUNIT_PACKET_RESNULLIFIEDANIM = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 7),
    BTLUNIT_PACKET_ARCMOVE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 8),
    BTLUNIT_PACKET_ENMDODGEANIM = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 9),
    BTLUNIT_PACKET_MOVE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 10),
    BTLUNIT_PACKET_MOVETOUNIT = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 11),
    BTLUNIT_PACKET_ROTATE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 13),
    BTLUNIT_PACKET_ROTATETOWARDUNIT = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 14),
    BTLUNIT_PACKET_MODEL = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0xf),
    BTLUNIT_PACKET_RESRELEASE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0x10),
    BTLUNIT_PACKET_CUELOAD = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0x11),
    BTLUNIT_PACKET_COLORFADE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0x12),
    BTLUNIT_PACKET_SHOW = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0x13),
    BTLUNIT_PACKET_HIDE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0x14),
    BTLUNIT_PACKET_SHOWWEAPONS = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0x15),
    BTLUNIT_PACKET_HIDEWEAPONS = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 0x16),
    BTLUNIT_PACKET_LOOKAT = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 23),
    BTLUNIT_PACKET_LOOKATUNIT = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 24),
    BTLUNIT_PACKET_LOOKATDEACTIVATE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 25),
    BTLUNIT_PACKET_POSROTCOL = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_UNIT, 27)
} BtlUnitPacket;

#define BTL_MOVE_WAIT_MOTION 3

/* Initial colors for the unit fade packet. */
typedef enum BtlUnitColorFadeFlag
{
    BTLUNIT_COLORFADE_START_ALPHA_ZERO = 0x1,
    BTLUNIT_COLORFADE_START_OPAQUE = 0x2,
    BTLUNIT_COLORFADE_START_TRANSPARENT_BLACK = 0x4,
    BTLUNIT_COLORFADE_START_OPAQUE_WHITE = 0x8
} BtlUnitColorFadeFlag;

#define BTLUNIT_COLORFADE_RGB_THEN_ALPHA 2
#define BTLUNIT_COLORFADE_PARALLEL_3 0x3 // Provisional name: Both use parallel interpolation; no independent evidence that mode 4 holds the result.
#define BTLUNIT_COLORFADE_PARALLEL_4 0x4 // Provisional name: Both use parallel interpolation; no independent evidence that mode 4 holds the result.

/* datGetPersonaModelKind, not the model load packet flags. */
#define BTL_PERSONA_MODEL_CLEAR_SPECIAL_TRANSPARENCY 0x4

typedef enum BtlUnitCueLoadFlag
{
    BTLUNIT_CUE_LOAD_DEFER_REQUEST = 0x10, // Provisional name: Whether the work starts with state 0 is assumed, not traced.
} BtlUnitCueLoadFlag;

/* Model setup packet flags, not the enclosing BtlPacket flags. */
typedef enum BtlUnitModelLoadFlag
{
    BTLUNIT_MODEL_LOAD_SPECIAL_TRANSPARENCY = 0x1,
    BTLUNIT_MODEL_LOAD_FULL_SHADOW = 0x2,
    BTLUNIT_MODEL_LOAD_REGISTER_SCENE = 0x4,
    BTLUNIT_MODEL_LOAD_START_INVISIBLE = 0x8,
    BTLUNIT_MODEL_LOAD_RANDOM_IDLE_FRAME = 0x20,
    BTLUNIT_MODEL_LOAD_ADD_OBSTACLE = 0x40,
    BTLUNIT_MODEL_LOAD_ZERO_SHADOW_ALPHA = 0x100,
    BTLUNIT_MODEL_LOAD_DEFER_REQUEST = 0x10, // Provisional name: The deferred request path has not been observed with both cold and preloaded models.
} BtlUnitModelLoadFlag;

/* SNAP applies to both turns. Only ordinary Rotate uses bit 0x20 for the opposing formation focus. */
typedef enum BtlUnitRotateFlag
{
    BTLUNIT_ROTATE_FLAG_SNAP = 0x2,
    BTLUNIT_ROTATE_FLAG_DEFAULT_FOCUS = 0x20
} BtlUnitRotateFlag;

/* RotateTowardUnit uses bit 0x20 for the target home position instead. */
#define BTLUNIT_ROTATE_TOWARD_FLAG_TARGET_HOME 0x20

/* BtlUnit.animFlags */
typedef enum
{
    BTLUNIT_ANIM_FLAG_RESNULLIFIED = 0x1, /* set while the resistance-nullified animation packet runs */
    BTLUNIT_ANIM_FLAG_SKIP_AUTO_MOVE_SWITCH = 0x8, // Provisional name: The bit skips automatic movement animation switching, but other consumers may impose additional conditions.
    BTLUNIT_ANIM_FLAG_HOLD_END = 0x4      /* hold the last frame for holdFramesLeft frames (btlUnitAnimate arms it for the modes that chain animations 7 and 15) */
} BtlUnitAnimFlag;

/* BtlUnit.stateFlags during movement (btlUnitCreateMovePacket's `flags`). */
typedef enum
{
    MOVE_PACKET_TELEPORT = 1,
    MOVE_PACKET_DOUBLE_WALK_ANIM_SPEED = 0x4,
    MOVE_PACKET_DIRECT = 8,
    MOVE_PACKET_USE_ANCHOR = 0x10
} BtlMovePacketFlags;

// TODO
typedef enum
{
    BTLUNIT_ANIM_ENMDODGE = -4,
    BTLUNIT_ANIM_RESNULLIFIED = -2, /* R5-U review (partly, medium): the packet is a sideways shake on status / buff changes and the poison tick, not a nullified hit; rename pending, see docs/notes/recovery-inventory-81.md */
    BTLUNIT_ANIM_IDLE_AILMENT = 3,  /* the idle pose of a unit with a bad status (btlUnitUpdateIdleAnimFromStatus) */
    BTLUNIT_ANIM_ATTACK_1 = 4,
    BTLUNIT_ANIM_ATTACK_2 = 5,
    BTLUNIT_ANIM_ATTACK_3 = 6,
    BTLUNIT_ANIM_IDLE_DOWN = 9,
    BTLUNIT_ANIM_CAST_START = 12,
    BTLUNIT_ANIM_IDLEWEAPON = 16,
    BTLUNIT_ANIM_IDLE_LOWHP = 17,   /* the idle pose of a unit with low HP */
    BTLUNIT_ANIM_DEAD = 18,         /* the dead pose */

    BTLUNIT_ANIM_REVIVE = 19,
    BTLUNIT_ANIM_WIN = 20,
    BTLUNIT_ANIM_GET_UP = 0xa, // Provisional name: Other users such as btlAction.c:2200 may recover from a different pose.
    BTLUNIT_ANIM_MAX = 26
} BtlUnitAnim;

// TODO
typedef enum
{
    BTLUNIT_ANIM_MODE_ONCE,
    BTLUNIT_ANIM_MODE_LOOP,
    BTLUNIT_ANIM_MODE_ONCE_FREEZE = 3,
    BTLUNIT_ANIM_MODE_ONCE_THEN_13 = 4,
    BTLUNIT_ANIM_MODE_ONCE_THEN_15 = 5,
    BTLUNIT_ANIM_MODE_ONCE_THEN_24 = 6,
    BTLUNIT_ANIM_MODE_ONCE_THEN_25 = 7,
} BtlUnitAnimMode;

// 16 bytes
typedef struct BtlUnitPacketAnim
{
    BtlUnit* unit;       // 0x00
    s16 id;              // 0x04. See enum 'BtlUnitAnim'
    u16 blendFrameCount; // 0x06
    f32 speed;           // 0x08
    u16 mode;            // 0x0c. See enum 'BtlUnitAnimMode'
} BtlUnitPacketAnim;

// 36 bytes
typedef struct BtlUnitPacketMove
{
    BtlUnit* unit;    // 0x00
    RwV3d targetPos;  // 0x04 
    u32 flags;        // 0x10
    u16 state;        // 0x14
    u8 unkData[0x02];
    u32 timer;        // 0x18
    f32 stoppingDistance; // 0x1c. Distance to stop short of the target: copied to BtlUnit.stoppingDistance and used as the approach offset
    f32 speed;        // 0x20
} BtlUnitPacketMove;

// 40 bytes
typedef struct BtlUnitPacketMoveToUnit
{
    BtlUnitPacketMove move; // 0x00
    BtlUnit* targetUnit;    // 0x24
} BtlUnitPacketMoveToUnit;

// 24 bytes
typedef struct BtlUnitPacketRotate
{
    BtlUnit* unit; // 0x00
    RwV3d rot;     // 0x04
    u32 flags;     // 0x10. BtlUnitRotateFlag
    u32 timer;     // 0x14
} BtlUnitPacketRotate;

// 16 bytes
typedef struct BtlUnitPacketRotateTowardUnit
{
    BtlUnit* unit;       // 0x00
    BtlUnit* targetUnit; // 0x04
    u32 flags;           // 0x08. SNAP and BTLUNIT_ROTATE_TOWARD_FLAG_TARGET_HOME
    u32 timer;           // 0x0c
} BtlUnitPacketRotateTowardUnit;

// 20 bytes
typedef struct BtlUnitPacketLookAt
{
    BtlUnit* unit;   // 0x00
    RwV3d targetPos; // 0x04
    u16 flags;       // 0x10. See 'BTLUNIT_LOOKAT_FLAG_*'
} BtlUnitPacketLookAt;

// 12 bytes
typedef struct BtlUnitPacketLookAtUnit
{
    BtlUnit* unit;       // 0x00
    BtlUnit* targetUnit; // 0x04
    u16 flags;           // 0x08. See 'BTLUNIT_LOOKAT_FLAG_*'
} BtlUnitPacketLookAtUnit;

// 8 bytes
typedef struct BtlUnitPacketLookAtDeactivate
{
    BtlUnit* unit; // 0x00
    u16 flags;     // 0x04. See 'BTLUNIT_LOOKAT_FLAG_*'
} BtlUnitPacketLookAtDeactivate;

// 40 bytes
typedef struct BtlUnitPacketPosRotCol
{
    BtlUnit* unit; // 0x00
    RwV3d pos;     // 0x04
    RtQuat rot;    // 0x10
    RwRGBA col;    // 0x20
    u16 flags;     // 0x24. See 'BTLUNIT_POSROTCOL_FLAG_*'
} BtlUnitPacketPosRotCol;

// 10 bytes. Bounding sphere that opens every per-actor battle record (centre in model units, then height and sphere radius)
typedef struct BtlActorGeometry
{
    s16 center[3]; // 0x00
    u16 height;    // 0x06. Height of the actor (copied to BtlUnit.height)
    u16 radius;    // 0x08. Radius of the bounding sphere (copied to BtlUnit.sphereRadius)
} BtlActorGeometry;

// 88 bytes. Per-character battle table entry
typedef struct BtlCharRecord
{
    u16 flags;               // 0x00. Bit 0 set: the character is not an ordinary unit
    BtlActorGeometry geometry; // 0x02
    s16 placement[2][3];     // 0x0c. Placement offsets (x, y, z) for the two approach modes
    u16 scale;               // 0x18
    BtlUnitAnimInfo table[6]; // 0x1a
    u8 personaAlpha;          // 0x56
    u8 pad_0057;
} BtlCharRecord;
/* Per-character battle records (0x58 bytes each), indexed by BtlUnit.charId. */
extern BtlCharRecord* gBtlCharRecords;

extern RwV3d gZeroVector3; // 00957180, zero-initialized BSS

void btlUnitSetPos(BtlUnit* unit, const RwV3d* pos);
void btlUnitSetAnimSpeed(f32 speed, BtlUnit* unit);
void btlUnitSetRot(BtlUnit* unit, const RtQuat* rot);
void btlUnitSetRotFromMat(BtlUnit* unit, const RwMatrix* mat);
void btlUnitSetScale(BtlUnit* unit, f32 scale);
void btlUnitSetColor(BtlUnit* unit, RwRGBA col);
void btlUnitSetFlags(BtlUnit* unit, u16 flags);
void btlUnitClearFlags(BtlUnit* unit, u16 flags);
void btlUnitGetHomeAndFocus(BtlUnit* unit, RwV3d* outGridPos, RtQuat* outFacing, RwV3d* outTargetPos);
void btlUnitGetSphereWorldCenter(BtlUnit* unit, RwV3d* dst);
void btlUnitFaceTarget(BtlUnit* unit, const RwV3d* target);
void btlUnitSetPersonaDrawFlag(BtlUnit* unit, u16 value);
void btlUnitGetGridSphereCenter(BtlUnit* unit, RwV3d* dst);
s16 btlUnitGetCurrentAnimId(BtlUnit* unit);
f32 btlUnitGetGroupBounds(u32 genusMask, u32 excludedFlags3, RwV3d* outCenter, f32* outTop, f32* outBottom, u32 options);
void btlUnitComputePlacement(BtlUnit* unit, BtlUnit* source, BtlUnit* target, s32 tableIndex, RwV3d* position, RtQuat* rotationOut, s32 mode);
u32 btlUnitIsMoving(BtlUnit* unit);
void btlUnitStopMoving(BtlUnit* unit);
void btlUnitStopRotating(BtlUnit* unit);
BtlUnit* btlUnitCreate(u8 genus);
u32 btlUnitIsPlayingIdleAnim(BtlUnit* unit);
void btlUnitAnimate(BtlUnit* unit, s16 id, u16 blendFrameCount, f32 speed, u16 mode);
void btlUnitUpdateIdleAnimFromStatus(BtlUnit* unit, u16 blendFrameCount);
void btlUnitSetRandomAnimFrame(BtlUnit* unit);
void btlUnitShowModel(BtlUnit* unit);
void btlUnitRelease(BtlUnit* unit);
void btlUnitApplyModelMode(BtlUnit* unit, u16 event);
struct BtlAction* btlActionCreateWithUnit(u16 kind, u16 charId, struct DatUnit* datUnit);
s16 btlUnitGetAnimFrame(BtlUnit* unit);
s16 btlBossGetUnitAnimation(BtlUnit* unit, u16 id);
s16 btlUnitGetAnimFrameCount(BtlUnit* unit, u16 id, f32 scale);
u32 btlUnitGetPersonaAlphaColor(BtlUnit* unit);
s16 btlUnitGetAnimBlendFrames(BtlUnit* unit, u16 id);
s16 btlUnitGetAnimHoldFrames(BtlUnit* unit, u16 animationId, f32 scale);
s16 btlUnitGetModelAnimFrameCount(BtlUnit* unit, u16 id, f32 scale);
BtlPacket* btlUnitCreateSetAnimFramePacket(BtlUnit* unit, s16 frame);
void btlUnitInitFromCharId(BtlUnit* unit, u32 id);
void btlUnitInitPersona(BtlUnit* unit, u32 personaId);
BtlUnit* btlUnitFindByGenusAndCharId(u16 genus, u16 charId);
BtlUnit* btlUnitFindFromId(u16 id);

BtlPacket* btlUnitCreateAnimPacket(BtlUnit* unit, s16 id, u16 blendFrameCount, f32 speed, u16 mode);
BtlPacket* btlUnitCreateWaitIdleAnimPacket(BtlUnit* unit);
BtlPacket* btlUnitCreateCueLoadPacket(BtlUnit* unit, u16 id, u16 flags);
BtlPacket* btlUnitCreateShowPacket(BtlUnit* unit);
BtlPacket* btlUnitCreateHidePacket(BtlUnit* unit);
BtlPacket* btlUnitCreateMovePacket(BtlUnit* unit, const RwV3d* targetPos, f32 speed, u32 flags);
BtlPacket* btlUnitCreateRotatePacket(BtlUnit* unit, const RwV3d* rot, u32 flags);
BtlPacket* btlUnitCreateMoveToUnitPacket(BtlUnit* unit, BtlUnit* targetUnit, f32 distance, f32 speed, u32 flags);
BtlPacket* btlUnitCreateRotateTowardUnitPacket(BtlUnit* unit, BtlUnit* targetUnit, u32 flags);
BtlPacket* btlUnitCreateClearEffectFlagsPacket(BtlUnit* unit);
BtlPacket* btlUnitCreateLookAtPacket(BtlUnit* unit, const RwV3d* targetPos, u16 flags);
BtlPacket* btlUnitCreateModelPacket(BtlUnit* unit, u16 id, u16 flags);
BtlPacket* btlUnitCreateLookAtUnitPacket(BtlUnit* unit, BtlUnit* targetUnit, u16 flags);
BtlPacket* btlUnitCreateLookAtDeactivatePacket(BtlUnit* unit, u16 flags);
BtlPacket* btlUnitCreatePosRotColPacket(BtlUnit* unit, const RwV3d* pos, const RtQuat* rot, const RwRGBA* col);
void btlUnitDrawAll(void);
void btlUnitUpdateAll(void);
void btlUnitDrawFrontModels(void);
void btlUnitHideModel(BtlUnit* unit);
void btlUnitUpdateLookAt(BtlUnit* unit);
void btlUnitDisableLookAt(BtlUnit* unit);
void btlUnitGetModelCenterWorld(BtlUnit* unit, RwV3d* out);
void btlUnitGetStatusMarkerPoint(BtlUnit* unit, RwV3d* outPosition);
RwRGBA* btlUnitGetDrawColor(BtlUnit* unit);
void btlUnitGetSphereCenterTowardTarget(BtlUnit* unit, BtlUnit* target, RwV3d* outPosition);
void btlUnitGetGridSphereCenterTowardTarget(BtlUnit* unit, BtlUnit* target, RwV3d* outPosition);
f32 btlUnitGetAnimReach(BtlUnit* unit, BtlUnit* target, u16 id);
void btlUnitModelOffsetToWorld(BtlUnit* unit, const s16* offset, RwV3d* out);
BtlPacket* btlUnitCreateBackstepPacket(BtlUnit* unit, u16 blendFrameCount);
void btlUnitRestoreModelMode(BtlUnit* unit, u16 mode);
const BtlActorGeometry* btlUnitGetActorGeometry(BtlUnit* unit, u16 mode);
u32 btlUnitIsModelShown(BtlUnit* unit);
void btlUnitGetGeometry9CenterTowardTarget(BtlUnit* unit, BtlUnit* target, RwV3d* out);
void btlUnitGetAnimBoundsWorldCenter(BtlUnit* unit, RwV3d* outPosition);

BtlPacket* btlUnitCreateReturnToIdleAnimPacket(BtlUnit* unit, u16 frame);

#endif