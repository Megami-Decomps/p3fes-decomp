#ifndef MDL_EFFECT_EMITTER_INTERNAL_H
#define MDL_EFFECT_EMITTER_INTERNAL_H

#include "particle_spawn_internal.h"

/* Shared 0x30-byte emitter prefix: primary particles precede their trail
 * records. Kind-specific state has its own stride in each update routine. */
typedef struct MdlEffectEmitter {
    u16 kind;
    u16 unk2;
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
    u32 unk2C;
} MdlEffectEmitter;

typedef struct EffectPackedColorKeys {
    u8 mode;
    u8 pad01[3];
    u32 startColor;
    u32 endColor;
    u32 firstMiddleColor;
    f32 firstFraction;
    u32 secondMiddleColor;
    f32 secondFraction;
} EffectPackedColorKeys;
typedef struct EffectPackedOpacityKeys {
    u32 alpha;
    union {
        s32 signedValue;
        u16 half[2];
    } resourceId; /* +0x04: the geometry resource the colour callbacks bind; the sampler never reads it */
    f32 fadeInFraction;
    f32 fadeOutFraction;
} EffectPackedOpacityKeys;

/* Head of the colour-keyed effect parameter blocks (flash, ring, blur): the colour keys, then the
 * opacity keys at +0x24; the last frame follows at +0x34. */
typedef struct EffectTintKeys {
    EffectPackedColorKeys color;
    u8 pad1C[8];
    EffectPackedOpacityKeys opacity;
} EffectTintKeys;

typedef struct MdlEffectScalarKeys {
    u8 mode;
    u8 pad1[3];
    f32 start, end;
    f32 variation; /* +0x0C: the emitter size and angle keys keep their random variation here */
    u8 option; /* +0x10: the sprite size keys restart instead of ending; the emitter angle keys' mode */
    u8 pad11[3];
    f32 firstMiddle, firstFraction, secondMiddle, secondFraction;
} MdlEffectScalarKeys;
/* A scalar key track of a colour-keyed effect's parameters: the keys are followed by eight bytes the
 * samplers never read. */
typedef struct EffectScalarTrack {
    MdlEffectScalarKeys keys;
    u8 pad24[8];
} EffectScalarTrack;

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
    u8 unkBC;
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
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectBoundState *state;
    MdlEffectBoundParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectBoundEmitter;

/* Swirl emitter parameters (mdlEffectUpdateSwirlEmitter 00330C40): the common prefix, then the radius range, the
 * angular speed, its variation and acceleration, gravity, the angle span and the alternate-direction flag. */
typedef struct MdlEffectSwirlParameters {
    MdlEffectEmitterParameters common;
    f32 startRadius, endRadius;
    f32 angularSpeed, angularVariation, angularAcceleration, gravity;
    f32 angleSpan;
    u8 alternateDirection;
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
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    void *state;
    MdlEffectEmitterParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectTrailEmitter;
typedef struct MdlEffectMotionEmitter {
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectMotionState *state;
    MdlEffectMotionParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectMotionEmitter;
typedef struct MdlEffectConeEmitter {
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectMotionState *state;
    MdlEffectConeParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectConeEmitter;
typedef struct MdlEffectOrbitEmitter {
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectOrbitState *state;
    MdlEffectOrbitParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectOrbitEmitter;
typedef struct MdlEffectHelixEmitter {
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectHelixState *state;
    MdlEffectHelixParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectHelixEmitter;
typedef struct MdlEffectFloorEmitter {
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectFloorState *state;
    MdlEffectFloorParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectFloorEmitter;
typedef struct MdlEffectSwirlEmitter {
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectSwirlState *state;
    MdlEffectSwirlParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectSwirlEmitter;
typedef struct MdlEffectBezierEmitter {
    u16 kind, unk2;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    MdlEffectBezierState *state;
    MdlEffectBezierParameters *parameters;
    void *originalParameters, *allocation;
    u32 unk2C;
} MdlEffectBezierEmitter;

#endif
