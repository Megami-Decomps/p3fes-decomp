#ifndef GC_POSE_H
#define GC_POSE_H

#include "Utils.h"
#include "rw/rtquat.h"

/* Shared by the position and general pose controllers. */
#define GC_POSE_DIRTY 0x2
#define GC_POSE_STARTED 0x1

/* Position branch of GcPoseState. */
typedef enum GcPositionMode
{
    GC_POSITION_VECTOR = 2,
    GC_POSITION_TRANSLATION = 3
} GcPositionMode;

/* Rotation branch of GcPoseState. */
typedef enum GcRotationMode
{
    GC_ROTATION_VECTOR = 2,
    GC_ROTATION_MOTION = 3,
    GC_ROTATION_RANDOM = 4
} GcRotationMode;

#define GC_ROTATION_MOTION_RUNNING 0x1

#define GC_TRANSLATION_RUNNING 0x1

/*
 * Layout recovered from the widths, signedness, and offsets used by every
 * observed gcPose controller access in the source tree. Bytes 0x00-0x07 have
 * no observed meaning and remain explicit padding. The controller type and
 * mode select overlapping position/rotation layouts: GcPoseState is selected
 * by the controller type, the position and rotation data unions by the mode.
 * The controller type and mode words are signed (the asserts compare them with
 * <); the other state words are raw 32-bit words.
 */

typedef struct GcPoseController GcPoseController;

typedef struct GcPosePositionRandomData
{
    RwV3d sample;              // 0x24
    RwV3d shiftedSample;       // 0x30
    RwV3d controlPoint;        // 0x3c
    RwV3d anchor;              // 0x48
    f32 randomExtent;          // 0x54
    s32 segmentFrames;         // 0x58
    f32 offsetScale;           // 0x5c
    f32 scale;                 // 0x60
} GcPosePositionRandomData;

typedef struct GcPoseTranslationData
{
    u32 interpolationMode;       // 0x24. Linear (lerp from initialVelocityOrLinearStart to accelerationOrLinearEnd) or accelerated motion (start + (v + a*t/2)*t); inside a separate running gate
    u32 flags;        // 0x28
    s32 duration;     // 0x2c
    RwV3d accelerationOrLinearEnd;        // 0x30. Accelerated mode: acceleration; linear mode: the end position (same slot)
    RwV3d initialVelocityOrLinearStart;           // 0x3c. Accelerated mode: initial velocity (proportional to the duration); linear mode: the start position
    RwV3d start;               // 0x48
    RwV3d target;              // 0x54
    u8 pad_0x60[4];
} GcPoseTranslationData;

typedef struct GcPosePositionVectorData
{
    GcPoseController* values[3];    // 0x24
    u8 pad_0x30[0x34];
} GcPosePositionVectorData;

typedef union GcPosePositionData /* tagged: mode */
{
    GcPosePositionRandomData random;
    GcPoseTranslationData translation;
    GcPosePositionVectorData vector;
} GcPosePositionData;

typedef struct GcPosePositionState
{
    RwV3d value;               // 0x14
    s32 mode;               // 0x20
    GcPosePositionData data;   // 0x24
    u8 pad_0x64[0x0c];
} GcPosePositionState;

typedef struct GcPoseRotationVectorData
{
    GcPoseController* values[3];    // 0x28
    u8 pad_0x34[0x3c];
} GcPoseRotationVectorData;

typedef struct GcPoseRotationKinematics
{
    RwV3d axis;              // 0x34. Rotation axis (second argument of RtQuatRotate); the translation target at +0x54 is the actual destination
    f32 startAngle;            // 0x40
    f32 endAngle;              // 0x44
    f32 velocity;              // 0x48
    f32 acceleration;          // 0x4c
} GcPoseRotationKinematics;

typedef struct GcPoseRotationMotionData
{
    u32 interpolationMode;       // 0x28. Rotation selector between linear and accelerated motion, inside its own running bit
    u32 flags;        // 0x2c
    s32 duration;     // 0x30
    GcPoseRotationKinematics motion;
    u8 pad_0x50[0x20];
} GcPoseRotationMotionData;

typedef struct GcPoseRotationRandomData
{
    RwV3d sample;              // 0x28
    RwV3d shiftedSample;       // 0x34
    RwV3d controlPoint;        // 0x40
    RwV3d anchor;              // 0x4c
    f32 randomExtentX;         // 0x58
    f32 randomExtentY;         // 0x5c
    f32 randomExtentZ;         // 0x60
    s32 segmentFrames;         // 0x64
    f32 offsetScale;           // 0x68
    f32 scale;                 // 0x6c
} GcPoseRotationRandomData;

typedef union GcPoseRotationData /* tagged: mode */
{
    GcPoseRotationVectorData vector;
    GcPoseRotationMotionData motion;
    GcPoseRotationRandomData random;
} GcPoseRotationData;

typedef struct GcPoseRotationState
{
    RtQuat value;              // 0x14
    s32 mode;               // 0x24
    GcPoseRotationData data;   // 0x28
} GcPoseRotationState;

typedef union GcPoseState /* tagged: type */
{
    GcPosePositionState position;
    GcPoseRotationState rotation;
} GcPoseState;

typedef struct GcPosePositionController
{
    GcPoseController* prev;    // 0x00
    GcPoseController* next;    // 0x04
    u32 flags;                 // 0x08
    s32 type;               // 0x0c
    s32 field_0x10;            // 0x10
    RwV3d value;               // 0x14
    s32 mode;               // 0x20
    GcPosePositionData data;   // 0x24
} GcPosePositionController;

typedef char GcPosePositionController_size_must_be_0x64[
    sizeof(GcPosePositionController) == 0x64 ? 1 : -1];

// Head and tail of the doubly linked list the controllers of a scene are kept in
typedef struct GcPoseList
{
    GcPoseController* head; // 0x00
    GcPoseController* tail; // 0x04
} GcPoseList;

typedef struct GcPoseManager
{
    GcPoseController* head;         // 0x00
    GcPoseController* tail;         // 0x04
    GcPoseController* queue[0x80];  // 0x08
    s32 queueCount;                 // 0x208
} GcPoseManager;

typedef char GcPoseManager_size_must_be_0x20c[
    sizeof(GcPoseManager) == 0x20c ? 1 : -1];

struct GcPoseController
{
    GcPoseController* prev;    // 0x00
    GcPoseController* next;    // 0x04
    u32 flags;                 // 0x08
    s32 type;               // 0x0c
    s32 field_0x10;            // 0x10
    GcPoseState state;         // 0x14
};

typedef char GcPoseController_size_must_be_0x70[
    sizeof(GcPoseController) == 0x70 ? 1 : -1];

/* A fixed-vector controller (type 1, mode 0: sflCardInit's global position pose) only uses the list header, the vector and the mode word: the 0x2c
 * bytes SflCardWork keeps for it. */
typedef struct GcPoseVectorController
{
    GcPoseController* prev;    // 0x00
    GcPoseController* next;    // 0x04
    u32 flags;                 // 0x08
    s32 type;                  // 0x0c
    s32 field_0x10;            // 0x10
    RwV3d value;               // 0x14
    s32 mode;                  // 0x20
    u8 pad_0x24[8];
} GcPoseVectorController;

typedef char GcPoseVectorController_size_must_be_0x2c[
    sizeof(GcPoseVectorController) == 0x2c ? 1 : -1];
/* Callers hold the vectors as float[3], RwV3d or raw bytes, and pass the position or the rotation controller alike. */
void gcPoseGetPosition(void* pose, RwV3d* output);
void gcPoseStart(void* node);
void gcPose0024fd10(GcPosePositionController* pose);
void gcPoseSetPosition(GcPosePositionController* pose, const RwV3d* position);
void gcPoseRegister(void* node);
RwV3d* gcPoseGetVectorPtr(void* pose);
void gcPoseGetRotation(GcPoseController *pose, RtQuat *rotation);
void gcPoseAdvanceAllOneFrame(void);
void gcPoseEvaluateAll(void);
void gcPoseShutdown(void);
void gcPoseSetMotionRotationMode(GcPoseController* pose);
void gcPoseSetRandomRotationScale(GcPoseController *pose, float scale);
void gcPoseProjectToScreen(float* output, const RwV3d* input);
void gcPoseSetVector(GcPoseVectorController* pose, const RwV3d* position);
/* Mode setters of the controllers a card scene builds: the position ones take the 0x64-byte position controller the callers keep
 * (SflCardNode, SflCameraNode), the rotation ones the full controller. */
void gcPoseSetRandomPositionParams(GcPosePositionController* pose, f32 first, s32 value, f32 fourth);
void gcPoseSetRandomPositionScale(GcPosePositionController* pose, f32 value);
void gcPoseSetRandomPositionMode(GcPosePositionController* pose);
void gcPoseSetSumPositionMode(GcPosePositionController* pose);
void gcPoseSetTranslationPositionMode(GcPosePositionController* pose);
void gcPoseSetCompositeRotationMode(GcPoseController* pose);
void gcPoseSetRandomRotationMode(GcPoseController* pose);
void gcPoseSetCompositeRotationSource(GcPoseController* pose, s32 element, GcPoseController* value);
void gcPoseSampleRandomRotationEndpoints(GcPoseController* pose);
void gcPoseSetRotation(GcPoseController* pose, RtQuat* rotation);
void gcPoseSetFixedVectorMode(GcPoseVectorController* pose);
/* The three translation starters take a position controller (the asserts want type 0 and mode 3) and the frame count unsigned: callers pass
 * the u32 duration of a card action, which retail loads after the position argument without a conversion. */
void gcPoseStartDirectedTranslation(GcPosePositionController *work, const RwV3d *target, u32 frames, const RwV3d *direction);
void gcPoseStartEaseOutTranslation(GcPosePositionController* work, RwV3d* target, u32 frames);
void gcPoseStartEaseInTranslation(GcPosePositionController* work, RwV3d* target, u32 frames);
void gcPoseStartRotation(GcPoseController* work, RwV3d* target, f32 startAngle, f32 endAngle, s32 frames);

/* The pose manager: sfl_camera.c's init stores it, gc_pose.c's functions work on it */
extern GcPoseManager* gGcPoseManager;    // 007ce340

/* The controllers are polymorphic: a position controller is 0x64 bytes (SflCardNode keeps three in a row), a rotation controller is a full
 * GcPoseController (0x70), and the list/queue routines below serve both, so their parameter is the untyped controller pointer. The
 * position-only starters take the GcPosePositionController. */
void gcPoseUnregister(void* node);
void gcPoseMarkDirty(void* node);
void gcPoseUpdate(void* camera);
void gcPoseStopTranslation(GcPosePositionController* pose);
void gcPoseStartLinearTranslation(GcPosePositionController* pose, RwV3d* target, int frames);
u32 gcPoseIsTranslating(GcPosePositionController* pose);

void gcPoseStopRotationMotion(GcPoseController *pose);

u32 gcPoseIsRotating(GcPoseController *pose);

#endif
