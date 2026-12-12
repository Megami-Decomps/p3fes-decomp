#ifndef MDL_EFFECT_EMITTER_INTERNAL_H
#define MDL_EFFECT_EMITTER_INTERNAL_H

#include "particle_spawn_internal.h"

/* Shared 0x30-byte emitter prefix: primary particles precede their trail
 * records. Kind-specific state has its own stride in each update routine. */
typedef struct MdlEffectEmitter {
    u16 kind;
    u16 pad_0002;
    u32 primaryCount;
    u32 totalCount;
    u32 flags;
    s32 ticks;
    f32 emissionAccumulator;
    u8 *particles;
    union { u8 *bytes; f32 *scalars; void *pointer; } state;
    u8 *parameters;
    u8 *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectEmitter;

/* All controller readers agree on this common 0xC8-byte parameter prefix.
 * Key-block boundaries follow the sample calls, not guessed field meanings. */
typedef struct MdlEffectEmitterParameters {
    u8 position[0x10];
    u8 rotation[0x10];
    s32 emissionDuration;
    s32 emissionRate;
    f32 emissionVariation;
    EffectTintKeys tint; /* +0x2C: the colour keys, then the opacity keys at +0x50 */
    EffectScalarTrack size; /* +0x60 */
    EffectScalarTrack angle; /* +0x8C */
    s32 lifetime;
    /* +0xBC: mdlEffectAllocTrackPath sets flag bit 0 if nonzero (EffWaveUpdate, ParticleDrawBillboards).
     * +0xBD: nonzero selects a preroll batch instead of the regular emission budget at tick 0 in EffWaveUpdate. */
    u8 positionMode;
    u8 preroll;
    u8 padBE[2];
    s32 trailCount;
    s32 trailWidth;
} MdlEffectEmitterParameters;

typedef struct MdlEffectMotionParameters {
    MdlEffectEmitterParameters common;
    f32 spread, spreadVariation, speed, speedVariation;
    f32 acceleration, gravity;
} MdlEffectMotionParameters;
typedef struct MdlEffectConeParameters {
    MdlEffectEmitterParameters common;
    f32 spread, spreadVariation, cone, coneVariation;
    f32 speed, speedVariation, acceleration, gravity;
    s32 angleSpan;
} MdlEffectConeParameters;
typedef struct MdlEffectOrbitParameters {
    MdlEffectEmitterParameters common;
    f32 radius, radiusVariation, endRadius, endRadiusVariation;
    f32 angularSpeed, angularSpeedVariation, angularAcceleration, gravity;
} MdlEffectOrbitParameters;
typedef struct MdlEffectHelixParameters {
    MdlEffectEmitterParameters common;
    f32 heightRange, radius, radiusVariation, endRadius, endRadiusVariation;
    f32 angularSpeed, angularSpeedVariation, speed, speedVariation;
    f32 angularAcceleration, gravity;
} MdlEffectHelixParameters;
typedef struct MdlEffectFloorParameters {
    MdlEffectEmitterParameters common;
    f32 spread, spreadVariation, cone, coneVariation;
    f32 floorHeight, speed, speedVariation, acceleration, gravity;
    f32 bounce, bounceVariation, bounceDecay;
} MdlEffectFloorParameters;
typedef struct MdlEffectBoundParameters {
    MdlEffectEmitterParameters common;
    f32 radius, radiusVariation, endRadius, endRadiusVariation;
    s32 radiusDuration;
    f32 speed, speedVariation, acceleration;
} MdlEffectBoundParameters;
typedef struct MdlEffectBoundState {
    f32 direction[3];
    f32 radius, radiusStep, speed, sizeScale, angleOffset, angleScale;
} MdlEffectBoundState;
/* The bounded emitter's record: the shared 0x30-byte prefix with its particle array, state and parameters typed. */
typedef struct MdlEffectBoundEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectBoundState *state;
    MdlEffectBoundParameters *parameters;
    MdlEffectBoundParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectBoundEmitter;

/* Swirl emitter parameters (mdlEffectUpdateSwirlEmitter 00330C40): the common prefix, then the radius range, the
 * angular speed, its variation and acceleration, gravity, the angle span and the alternate-direction flag. */
typedef struct MdlEffectSwirlParameters {
    MdlEffectEmitterParameters common;
    f32 startRadius, endRadius;
    f32 angularSpeed, angularVariation, angularAcceleration, gravity;
    f32 angleSpan;
    u8 alternateDirection;
    u8 unused00e5[0x13]; /* 3 alignment bytes and the 0x10-byte tail of the 0xF8-byte record; no code touches them */
} MdlEffectSwirlParameters;
typedef struct MdlEffectSwirlState {
    f32 radius, radiusStep, angularSpeed, phase, height, heightStep;
    f32 sizeScale, angleOffset, angleScale;
} MdlEffectSwirlState;

/* Bezier control offsets and percentage blends have different widths from the
 * cone/orbit parameters; do not interpret this suffix as those subtypes. */
typedef struct MdlEffectBezierParameters {
    MdlEffectEmitterParameters common;
    s16 firstBlend;
    u8 padCA[2];
    f32 firstDisplacement, firstVariation;
    s16 secondBlend;
    u8 padD6[2];
    f32 secondDisplacement, secondVariation;
    s16 rotationSpan;
    u8 padE2[2];
    f32 rotationSpeed, rotationVariation, rotationAcceleration;
    f32 travelSpeed, travelVariation, travelAcceleration;
    f32 start[3];
    f32 end[3];
    u8 pad114[8];
    f32 offsetRadius, offsetHeight;
} MdlEffectBezierParameters;

/* Per-particle state of the Bezier emitter (0x4C bytes): the two control points and the spin axis point, the ring
 * offset of the end point, the travel and rotation speeds, the length of the start-to-end offset (stored as the
 * square-root unit's raw bits), the curve progress and the size, spin and angle scales. */
typedef struct MdlEffectBezierState {
    f32 control0[3], control1[3], control2[3];
    f32 offset[3];
    f32 rotationSpeed, travelSpeed, length, progress;
    f32 opacity, spin, scale;
} MdlEffectBezierState;


/* Per-particle state strides follow the controller's state cursor increments. */
typedef struct MdlEffectMotionState {
    f32 direction[3];
    f32 speed, sizeScale, angleOffset, angleScale;
} MdlEffectMotionState;
typedef struct MdlEffectFloorState {
    f32 direction[3];
    f32 speed, bounce, sizeScale, angleOffset, angleScale;
} MdlEffectFloorState;
typedef struct MdlEffectOrbitState {
    f32 origin[3];
    f32 tiltX, tiltY;
    f32 radius, radiusStep, angularSpeed, phase, height;
    f32 sizeScale, angleOffset, angleScale;
} MdlEffectOrbitState;
typedef struct MdlEffectHelixState {
    f32 origin[3];
    f32 orientation[4];
    f32 height, radius, radiusStep, phase, angularSpeed, speed;
    f32 sizeScale, angleOffset, angleScale;
} MdlEffectHelixState;

/* Typed emitter records: the shared 0x30-byte prefix of MdlEffectEmitter with the kind's own particle array, state and
 * parameters, as the update routine of each kind reads them. */
typedef struct MdlEffectTrailEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    void *state;
    MdlEffectEmitterParameters *parameters;
    MdlEffectEmitterParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectTrailEmitter;
typedef struct MdlEffectMotionEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectMotionState *state;
    MdlEffectMotionParameters *parameters;
    MdlEffectMotionParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectMotionEmitter;
typedef struct MdlEffectConeEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectMotionState *state;
    MdlEffectConeParameters *parameters;
    MdlEffectConeParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectConeEmitter;
typedef struct MdlEffectOrbitEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectOrbitState *state;
    MdlEffectOrbitParameters *parameters;
    MdlEffectOrbitParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectOrbitEmitter;
typedef struct MdlEffectHelixEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectHelixState *state;
    MdlEffectHelixParameters *parameters;
    MdlEffectHelixParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectHelixEmitter;
typedef struct MdlEffectFloorEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectFloorState *state;
    MdlEffectFloorParameters *parameters;
    MdlEffectFloorParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectFloorEmitter;
typedef struct MdlEffectSwirlEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectSwirlState *state;
    MdlEffectSwirlParameters *parameters;
    MdlEffectSwirlParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectSwirlEmitter;
typedef struct MdlEffectBezierEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectBezierState *state;
    MdlEffectBezierParameters *parameters;
    MdlEffectBezierParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} MdlEffectBezierEmitter;

#endif
