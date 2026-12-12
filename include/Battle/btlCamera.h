#ifndef BTLCAMERA_H
#define BTLCAMERA_H

#include "Utils.h"
#include "Battle/btlPacket.h"
#include "rw/rtquat.h"

#define BTLCAMERA_FLAG_FREEZE (1 << 0) // 0x01
#define BTLCAMERA_FLAG_UNK02  (1 << 1) // 0x02

typedef struct BtlAction BtlAction;
typedef struct BtlUnit BtlUnit;

typedef enum
{
    BTLCAMERA_STATE_NULL,
    BTLCAMERA_STATE_NOP,
    BTLCAMERA_STATE_ENCOUNT,
    BTLCAMERA_STATE_ANALYZE,
    BTLCAMERA_STATE_ASSIST,
    BTLCAMERA_STATE_REINFORCE,
    BTLCAMERA_STATE_ROUNDUP,
    BTLCAMERA_STATE_ESCAPE,
    BTLCAMERA_STATE_ESCAPEMES,
    BTLCAMERA_STATE_OWN,
    BTLCAMERA_STATE_ATTACKSHORT,
    BTLCAMERA_STATE_ATTACKLONG,
    BTLCAMERA_STATE_ATTACKDOWN_P,
    BTLCAMERA_STATE_ATTACKDOWN_E,
    BTLCAMERA_STATE_ATTACKSLIP,
    BTLCAMERA_STATE_ATTACKCOMB,
    BTLCAMERA_STATE_SKILLRECITE_P,
    BTLCAMERA_STATE_SKILLRECITE_E,
    BTLCAMERA_STATE_MOVETARGET,
    BTLCAMERA_STATE_MOVETARET_A,
    BTLCAMERA_STATE_MOVEHOME,
    BTLCAMERA_STATE_SKILLEXEC_PC,
    BTLCAMERA_STATE_SKILLEXEC_EC,
    BTLCAMERA_STATE_SKILLEXEC_ONE,
    BTLCAMERA_STATE_SKILLEXEC_REC,
    BTLCAMERA_STATE_SKILLEXEC_PS,
    BTLCAMERA_STATE_PERSONA,
    BTLCAMERA_STATE_OVERLIMIT,
    BTLCAMERA_STATE_COMMAND,
    BTLCAMERA_STATE_TARGET,
    BTLCAMERA_STATE_FREE,
    BTLCAMERA_STATE_RESET,
    BTLCAMERA_STATE_WIN,
    BTLCAMERA_STATE_CONDITION,
    BTLCAMERA_STATE_ORDER,
    BTLCAMERA_STATE_CHANGEFORM,
    BTLCAMERA_STATE_NYXFEATHER,
    BTLCAMERA_STATE_ALL,
    BTLCAMERA_STATE_ENEMYALL,
    BTLCAMERA_STATE_TARGETONLY,

    BTLCAMERA_STATE_MAX
} BtlCameraState;

// 28 bytes
typedef struct BtlCameraKeyFrame
{
    RwV3d pos;  // 0x00
    RtQuat rot; // 0x0c
} BtlCameraKeyFrame;

/* BtlCameraCurve.flags */
typedef enum
{
    BTLCAMERA_CURVE_FLAG_NO_KEYS = 0x1 /* keys are not forwarded to the spline */
} BtlCameraCurveFlag;

/* Camera key ring: the first 0x9c bytes of BtlCamera. Up to four keys are queued; head is the
 * oldest, time advances between head and head + 1 (a Bezier or spline passes through all four). */
typedef struct BtlCameraCurve
{
    u16 flags;                  // 0x00. See BtlCameraCurveFlag
    u16 pad_0002;                 // 0x02
    BtlCameraKeyFrame key[4];   // 0x04
    u16 head;                   // 0x74. Ring index of the oldest key
    u16 count;                  // 0x76. Keys in the ring
    u16 tail;                   // 0x78. Ring index the next key is written to
    u8 pad_007a[2];               // 0x7a
    f32 time;                   // 0x7c. Position between the first two keys
    f32 progress;               // 0x80
    f32 speed;                  // 0x84. Time divisor for fixed and eased travel.
    u8 pad_0088[0xc];             // 0x88
    f32 easeT;                  // 0x94. Easing progress.
    void* spline;               // 0x98. Position spline fed with every key
} BtlCameraCurve;

typedef char BtlCameraCurveSizeCheck[(sizeof(BtlCameraCurve) == 0x9c) ? 1 : -1];

// 16 bytes
typedef struct BtlCameraFocus
{
    RwV3d position; // 0x00
    f32 radius;     // 0x0c
} BtlCameraFocus;

// 16 bytes
typedef struct BtlCameraOrbit
{
    u32 pad_0000;     // 0x00
    u32 firstSide;  // 0x04. 1 when the camera starts on the positive side of the actor/target axis
    u32 secondSide; // 0x08. Same test against the adjusted axis
    f32 pad_000c;     // 0x0c
} BtlCameraOrbit;

// 60 bytes. One step of a camera sequence
/* Work of the camera script player stored in BtlCamera at 0xec. */
typedef struct B64CameraWork B64CameraWork;
typedef struct B64CameraScript B64CameraScript;

void btlCameraB64InitWork(B64CameraWork* seq, BtlAction* owner, BtlAction* target, B64CameraScript* script, u16 mask);

/* B64CameraWork.flags */
typedef enum
{
    BTLCAMERA_B64_FLAG_RUNNING = 0x1 /* the script player is running */
} B64CameraFlag;

struct B64CameraWork {
  BtlAction *firstAction;  // 0x00
  BtlAction *secondAction; // 0x04
  u16 elapsedFrames;       // 0x08. Frames since the script player started (btlCameraB64InitWork clears it, +1 per update)
  s16 index;               // 0x0a. Current record, -1 before the first
  u16 frame;               // 0x0c. Frames spent on the current record
  u16 flags;               // 0x0e. See B64CameraFlag
  B64CameraScript *script; // 0x10. Sequence the player walks
};

/* One sequence record. */
typedef struct B64CameraEntry {
  s16 duration;   /* 0x00. Frames the record runs */
  u16 mode;
  RwV3d start[2];   /* 0x04. Offsets of the camera's start and end position, in the frame of the two units */
  u16 targetMode;   /* 0x1c. 1: offsets from the first unit, 2: aimed at the second unit */
  u16 pad_1e;
  RwV3d target[2];  /* 0x20. The same for the look-at points */
  f32 angle;      /* 0x38 */
} B64CameraEntry;

typedef char B64CameraEntrySizeCheck[(sizeof(B64CameraEntry) == 0x3c) ? 1 : -1];

/* Sequence block the player walks: a record count, two bytes of padding, then the
 * records themselves. */
struct B64CameraScript {
  u16 count;               // 0x00
  u8 pad_02[2];
  B64CameraEntry entries[]; // 0x04
};

typedef char B64CameraWorkSizeCheck[(sizeof(B64CameraWork) == 0x14) ? 1 : -1];

/* Camera preset banks store four slots at a fixed 0xf4 stride. */
typedef struct BtlCameraSeqTable
{
    u16 count;                    // 0x00
    u8 pad_02[2];                  // 0x02
    B64CameraEntry entries[4];    // 0x04
} BtlCameraSeqTable;

typedef char BtlCameraSeqTableSizeCheck[(sizeof(BtlCameraSeqTable) == 0xf4) ? 1 : -1];

// 8 bytes
typedef struct BtlCameraTrack
{
    BtlAction* action; // 0x00
    u16 mode;          // 0x04
    u16 flag;          // 0x06
} BtlCameraTrack;

// 296 bytes
typedef struct BtlCamera
{
    BtlCameraCurve curve;           // 0x00
    BtlCameraKeyFrame pose;         // 0x9c. The current position (pos) and rotation (rot)
    f32 fovRad;                     // 0xb8
    u8 unkData2[0x14];
    u16 state;                      // 0xd0. See enum 'BtlCameraState'
    u32 flags;                      // 0xd4
    s32 updateCounter;              // 0xd8
    s32 framesUntilUpdate;          // 0xdc
    BtlAction* action;              // 0xe0
    u16 stateHistory[3];            // 0xe4. Previous camera states, newest first
    u16 sameStateCount;             // 0xea. Consecutive requests for the same state
    B64CameraWork seqWork;         // 0xec. Camera script player
    union /* tagged: state */
    {
        BtlCameraFocus focus;       // 0x100
        BtlCameraOrbit orbit;       // 0x100. Reuses the focus storage while the orbit camera is active
        BtlCameraTrack track;       // 0x100. Reuses the focus storage while the camera follows an action
        struct
        {
            BtlAction* phaseTarget; // 0x100
            u8 unkData7[0x04];      // 0x104
            u32 unk_108;            // 0x108. Nonzero selects the faster preset step
            u16 phaseTimer;         // 0x10c
            u16 phaseFrames;        // 0x10e
        };
        struct
        {
            BtlAction* splitAction; // 0x100. The framed target's action
            RwV3d splitCenter;      // 0x104. Its sphere center
        };
    };
    /* The state handlers store the whole word, so the padding is part of the write. */
    union
    {
        u32 subStateWord;           // 0x110
        struct
        {
            u16 subState;           // 0x110. Per-state step of the current camera state
            u16 unkData4;           // 0x112
        };
    };
    s32 stationaryCast;             // 0x114
    BtlAction* attackShortTarget;   // 0x118. Target action btlCameraInitStateAttackShort framed (targetedActions[0]); the update state only re-frames while it is still the single target
    BtlAction* attackCombTarget;    // 0x11c. Target action btlCameraInitStateAttackComb framed (targetedActions[0]); the update state only re-frames while it is still the first target
    BtlUnit* animUnit;              // 0x120. Unit whose animation the camera waits on
    u16 animId;                     // 0x124
    u8 unkData6[0x02];
} BtlCamera;

#define BTLCAMERA_B64_FLAG_MIRROR_LOCAL_X 0x2
#define BTLCAMERA_B64_FLAG_SPHERE_AXIS 0x10
#define BTLCAMERA_B64_FLAG_CAP_Y_150 0x4 // Provisional name: Height is clamped only in a particular target calculation; script data validates layout, not option coverage.
#define BTLCAMERA_B64_FLAG_CAP_Y_250 0x8 // Provisional name: Height is clamped only in a particular target calculation; script data validates layout, not option coverage.

/* Initialization mask, not the running camera flags. */
#define BTLCAMERA_B64_INIT_RANDOM_MIRROR_LOCAL_X 0x1
#define BTLCAMERA_B64_INIT_SPHERE_AXIS 0x8
#define BTLCAMERA_B64_INIT_CAP_Y_150 0x2 // Provisional name: Height is clamped only in a particular target calculation; script data validates layout, not option coverage.
#define BTLCAMERA_B64_INIT_CAP_Y_250 0x4 // Provisional name: Height is clamped only in a particular target calculation; script data validates layout, not option coverage.

#define BTLCAMERA_CURVE_FLAG_SMOOTHSTEP 0x2
#define BTLCAMERA_CURVE_FLAG_EASE 0x4

/* Visibility bits in btlCameraSetupActionGeometry. */
typedef enum BtlCameraGeometryMode
{
    BTLCAMERA_GEOMETRY_REVEAL_ACTOR = 0x1,
    BTLCAMERA_GEOMETRY_REVEAL_TARGETS = 0x2,
    BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS = 0x8,
    BTLCAMERA_GEOMETRY_REVEAL_ALL = 0x40
} BtlCameraGeometryMode;

/* Additional BtlCameraGeometryMode bits. */
#define BTLCAMERA_GEOMETRY_REVEAL_LIST_HEAD      4
#define BTLCAMERA_GEOMETRY_KEEP_REVEALED_ALPHA   16
#define BTLCAMERA_GEOMETRY_KEEP_HIDDEN_ALPHA     32
#define BTLCAMERA_GEOMETRY_CLEAR_HIDDEN_OVERRIDE 128

#define BTLCAMERA_SKILL_TARGETING 6
#define BTLCAMERA_SKILL_FOCUS 0x2 // Provisional name: FOCUS vs GROUP provisional: residual group path need not imply multiple targets; 2 may also be physical.
#define BTLCAMERA_SKILL_FOCUS_PHYSICAL 0x4 // Provisional name: FOCUS vs GROUP provisional: residual group path need not imply multiple targets; 2 may also be physical.
#define BTLCAMERA_SKILL_GROUP 0x3 // Provisional name: FOCUS vs GROUP provisional: residual group path need not imply multiple targets; 2 may also be physical.
#define BTLCAMERA_SKILL_GROUP_PHYSICAL 0x5 // Provisional name: FOCUS vs GROUP provisional: residual group path need not imply multiple targets; 2 may also be physical.

/* Samples the camera key ring at its current time into a position and a rotation (btlMain.c). */
u32 btlCameraSampleKeyframes(BtlCameraCurve* curve, RwV3d* position, RtQuat* rotation);

// 20 bytes
typedef struct BtlCameraStateEntry
{
    void (*init)(BtlCamera* camera);   // 0x00
    void (*update)(BtlCamera* camera); // 0x04
    u32 reenter;                       // 0x08. Nonzero: asking for this state while it is already current enters it again (btlCameraSetState); 0 in the NULL, COMMAND, TARGET, FREE, RESET, CHANGE FORM and NYX FEATHER rows
    u32 checksUnitFade;                // 0x0c. Nonzero: btlCameraSetState sets BTLCAMERA_FLAG_UNK02, so btlCameraUpdate runs btlCameraCheckUnitFade; 0 in the NULL, NOP, SKILL_EXEC_ONE, SKILL_EXEC_REC, WIN, CONDITION, ALL, ENEMY_ALL and TARGET_ONLY rows
    const char* name;                  // 0x10
} BtlCameraStateEntry;

typedef enum
{
    BTLCAMERA_PACKET_SETSTATE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_CAMERA, 0),
    BTLCAMERA_PACKET_MOVETO = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_CAMERA, 1),
} BtlCameraPacket;

// 8 bytes
typedef struct BtlCameraPacketSetState
{
    BtlAction* action; // 0x00
    u16 state;         // 0x04
} BtlCameraPacketSetState;

// 60 bytes
typedef struct BtlCameraPacketMoveTo
{
    BtlAction* action;     // 0x00
    RwV3d startPos;        // 0x04
    RwV3d startTarget;     // 0x10
    RwV3d endPos;          // 0x1c
    RwV3d endTarget;       // 0x28
    f32 duration;          // 0x34
    u32 currPosAsStart; // 0x38
} BtlCameraPacketMoveTo;

void btlCameraMain();
void btlCameraDebugDraw();
void btlCameraFreeze(void);
void btlCameraSetState(u16 state, BtlAction* action, u32 resetPose);
void btlCameraFrameAction(BtlCamera* camera, u32 closeView, s32 nearScale, s32 farScale);
void btlCameraRoundupUpdateFrame(BtlCamera* camera, f32 scaleFactor);
void btlCameraSetupActionGeometry(BtlAction* action, const RwV3d* first, const RwV3d* second, f32 radius, u16 mode);
u32 btlCameraSelectMode(BtlCamera* camera);
void btlCameraInitStateSkillExecPc(BtlCamera* camera);
void btlCameraInitStateAll(BtlCamera* camera);

BtlPacket* btlCameraCreateSetStatePacket(BtlAction* action, u16 state);
/* One point on a camera curve: a world position and the orientation that looks
 * along the curve. The slerp frame builder fills the position, the look-at in
 * front of it, or both, depending on the caller. */
typedef struct BtlCameraCurveFrame
{
    RwV3d position;   // 0x00
    RtQuat rotation;  // 0x0c
} BtlCameraCurveFrame;

typedef char BtlCameraCurveFrameSizeCheck[(sizeof(BtlCameraCurveFrame) == 0x1c) ? 1 : -1];

BtlPacket* btlCameraCreateMoveToPacket(BtlAction* action, const RwV3d* startPos, const RwV3d* startTarget, const RwV3d* endPos, const RwV3d* endTarget, f32 duration);
void btlCameraInit(void);

void btlCameraClearActionRefs(BtlAction* action);
u16 btlCameraGetState(void);
void btlCameraFreeCurveSpline(void);
void btlCameraLookAtQuat(RtQuat* out, const void* position, const RwV3d* focus, const RwV3d* up);
void btlCameraKeyFrameCopy(BtlCameraKeyFrame *destination, const BtlCameraKeyFrame *source);
void btlCameraKeyFrameCopy2(BtlCameraKeyFrame *destination, const BtlCameraKeyFrame *source);
void btlCameraKeyFrameCopy3(BtlCameraKeyFrame *destination, const BtlCameraKeyFrame *source);
void btlCameraInitStateAttackShort(BtlCamera* camera);
void btlCameraSetCurveDuration(BtlCamera* camera, f32 duration);
void btlCameraSetCurveDurationLinear(BtlCamera* camera, f32 duration);
void btlCameraUpdateStateAttackShort(int cameraAddress);
void btlCameraInitStateAttackDownP(BtlCamera* camera);
void btlCameraAttackLongBuildFrames(BtlCamera* camera, float angleLimit, s32 reverse, s32 preserveSide);
void btlCameraInitStateAttackDownE(BtlCamera *camera);
void btlCameraUpdateStateAttackDownE(BtlCamera* camera);
void btlCameraInitStateRoundup(int cameraAddress);
void btlCameraInitStateTargetOnly(BtlCamera* camera);
u8* btlCameraB64GetCurrentEntry(B64CameraWork* work);

#endif