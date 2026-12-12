#ifndef MDL_EFFECT_EFF_TYPES_H
#define MDL_EFFECT_EFF_TYPES_H

#include "type.h"
#include "member_access.h"
#include "PackedRgba.h"

/* Layouts recovered from the Persona 4 twins of the mdlEffect.c effect
 * functions (identical retail bytes); see the P4 mdl_effect_*_internal.h,
 * effect_mesh_internal.h and eff_geometry_block_internal.h headers. */

#include "effect_mesh_internal.h"
#include "eff_geometry_block_internal.h"
#include "effect_vu0_internal.h"
#include "particle_spawn_internal.h"
#include "Graphics/Model/mdlEffectTypes.h"

/* Ring, flash-quad and wind setters share this vector-scale instance prefix.
 * Their dispatch records use the same +0x34 age and +0x38 kind fields. */
#include "effect_vu0_internal.h"

typedef struct MdlEffectVectorInstance {
    EffectVuVector position;
    EffectVuVector rotation;
    EffectVuVector scale;
    s32 packedColor;
    s32 age;
    s32 kind;
    u8 *child;
    u8 *parameters;
} MdlEffectVectorInstance;
typedef char MdlEffectVectorInstanceSizeCheck[sizeof(MdlEffectVectorInstance) == 0x50 ? 1 : -1];

/* Kind-specific record dispatch uses 0x1C-byte entries; DAT_0069c85c is an
 * interior alias for the record constructor column of the gEffFlashQuadKinds table. */
typedef struct MdlEffectRecordConstructor {
    s32 (*constructor)(u8 *source);
    u8 pad4[0x18];
} MdlEffectRecordConstructor;

/* Parameter prefix of the ring colour callbacks: the shared resource id and
 * last frame, then the geometry flag byte at +0x3C. */
typedef struct MdlEffectRingParameters {
    EffectTintKeys tint;
    u32 lastFrame; /* +0x34 */
    u8 pad38[4];
    u8 geometryFlag; /* +0x3C */
} MdlEffectRingParameters;

/* Parameters and output entry of the direction initialiser (`mdlEffectInitDirectionEntry`). */
typedef struct MdlEffectDirectionParameters {
    u8 pad0[0x10];
    u8 randomDirection; /* +0x10 */
    u8 pad11[3];
    f32 direction[3]; /* +0x14 */
    u8 pad20[4];
    f32 speed; /* +0x24 */
    f32 speedSpread; /* +0x28 */
    u8 pad2C[8];
    u32 faceMode; /* +0x34 */
    u8 pad38[0x24];
    u8 *entries; /* +0x5C */
} MdlEffectDirectionParameters;

typedef struct MdlEffectDirectionEntry {
    f32 direction[3];
    f32 angle; /* +0x0C */
    f32 speed; /* +0x10 */
    s8 face; /* +0x14 */
} MdlEffectDirectionEntry;

/* Six-colour palette of the palette-blend callback (`mdlEffectMultiplyPaletteColorVU`): the cycle length is split into six
 * segments and the live colour is the blend of two neighbouring entries. */
typedef struct MdlEffectPaletteParameters {
    u8 pad0[0x38];
    s32 duration; /* +0x38 */
    s32 colors[6]; /* +0x3C */
} MdlEffectPaletteParameters;

typedef struct MdlEffectWindWork {
    u8 * entries; /* +0x0 */
    EffGeometryBlock * geometry; /* +0x4 */
} MdlEffectWindWork;

typedef struct MdlEffectWindParameters {
    EffectTintKeys tint; /* +0x00 */
    u32 lastFrame; /* +0x34 */
    u32 meshCount; /* +0x38 */
    EffectTintKeys particleTint; /* +0x3C */
    u8 pad70[8];
    f32 fadeIn; /* +0x78 */
    f32 fadeOut; /* +0x7C */
    u32 lifetime; /* +0x80 */
    u8 pad84[8];
    s32 duration; /* +0x8C */
    f32 width; /* +0x90 */
    u8 pad94[0x25];
    u8 drawFlag; /* +0xB9 */
} MdlEffectWindParameters;

/* Funnel wind parameters (FunnelWindUpdateStrip 00342A90): the prefix shared with MdlEffectWindParameters, then the
 * ring, rise and spin ranges each particle draws from at spawn (a base value and its random variation). */
typedef struct MdlEffectFunnelParameters {
    EffectTintKeys tint; /* +0x00 */
    u32 lastFrame; /* +0x34 */
    u32 particleCount; /* +0x38 */
    EffectTintKeys particleTint; /* +0x3C */
    u8 pad70[8];
    f32 fadeIn; /* +0x78 */
    f32 fadeOut; /* +0x7C */
    u32 lifetime; /* +0x80 */
    u32 spawnCount; /* +0x84 */
    u8 respawn; /* +0x88 */
    u8 pad89[3];
    u32 segments; /* +0x8C: ring samples minus one */
    f32 width; /* +0x90 */
    u8 pad94[4];
    f32 vSpan; /* +0x98: texture v range along the strip */
    f32 vSpanVariation; /* +0x9C */
    u8 padA0[4];
    f32 vStep; /* +0xA4: v scroll per frame */
    f32 angleStep; /* +0xA8: angle between ring samples */
    f32 angleStepVariation; /* +0xAC */
    f32 stripWidth; /* +0xB0 */
    f32 stripWidthVariation; /* +0xB4 */
    u8 spawnAll; /* +0xB8 */
    u8 drawFlag; /* +0xB9 */
    u8 padBA[2];
    f32 radiusStart; /* +0xBC */
    f32 radiusStartVariation; /* +0xC0 */
    f32 radiusEnd; /* +0xC4 */
    f32 radiusEndVariation; /* +0xC8 */
    f32 riseStart; /* +0xCC */
    f32 riseStartVariation; /* +0xD0 */
    f32 riseEnd; /* +0xD4 */
    f32 riseEndVariation; /* +0xD8 */
    f32 unused00dc; /* +0xDC */
    f32 swellVariation; /* +0xE0 */
    f32 centre; /* +0xE4: ring sample where the swell is zero */
    f32 swell; /* +0xE8 */
    f32 spinSpeed; /* +0xEC */
    f32 spinSpeedVariation; /* +0xF0 */
    f32 spinAcceleration; /* +0xF4 */
} MdlEffectFunnelParameters;

/* One 0x30-byte funnel wind particle; age is -1 while it waits to spawn and -2 once it is spent. */
typedef struct MdlEffectFunnelParticle {
    u32 age; /* +0x00 */
    u8 pad04[4];
    f32 radius; /* +0x08 */
    f32 radiusStep; /* +0x0C */
    f32 rise; /* +0x10 */
    f32 riseStep; /* +0x14 */
    f32 spinSpeed; /* +0x18 */
    f32 angle; /* +0x1C */
    f32 width; /* +0x20 */
    f32 angleStep; /* +0x24 */
    f32 swell; /* +0x28 */
    f32 vOffset; /* +0x2C */
} MdlEffectFunnelParticle;

/* Falling funnel wind parameters (FallingFunnelWindUpdateStrip 00343D60): the funnel prefix up to the ring radius
 * range, then the fall (rise speed and gravity) and swell ranges. */
typedef struct MdlEffectFallingFunnelParameters {
    EffectTintKeys tint; /* +0x00 */
    u32 lastFrame; /* +0x34 */
    u32 particleCount; /* +0x38 */
    EffectTintKeys particleTint; /* +0x3C */
    u8 pad70[8];
    f32 fadeIn; /* +0x78 */
    f32 fadeOut; /* +0x7C */
    u32 lifetime; /* +0x80 */
    u32 spawnCount; /* +0x84 */
    u8 respawn; /* +0x88 */
    u8 pad89[3];
    u32 segments; /* +0x8C: ring samples minus one */
    f32 width; /* +0x90 */
    u8 pad94[4];
    f32 vSpan; /* +0x98: texture v range along the strip */
    f32 vSpanVariation; /* +0x9C */
    u8 padA0[4];
    f32 vStep; /* +0xA4: v scroll per frame */
    f32 stepLength; /* +0xA8: length of the strip step, scaled by ten */
    f32 stepLengthVariation; /* +0xAC */
    f32 stripWidth; /* +0xB0 */
    f32 stripWidthVariation; /* +0xB4 */
    u8 spawnAll; /* +0xB8 */
    u8 drawFlag; /* +0xB9 */
    u8 padBA[2];
    f32 radiusStart; /* +0xBC */
    f32 radiusStartVariation; /* +0xC0 */
    f32 radiusEnd; /* +0xC4 */
    f32 radiusEndVariation; /* +0xC8 */
    f32 heightRange; /* +0xCC: starting height drawn from zero up to this */
    f32 spinSpeed; /* +0xD0 */
    f32 spinSpeedVariation; /* +0xD4 */
    f32 spinAcceleration; /* +0xD8 */
    f32 riseSpeed; /* +0xDC */
    f32 riseSpeedVariation; /* +0xE0 */
    f32 gravity; /* +0xE4 */
    f32 swellVariation; /* +0xE8 */
    f32 centre; /* +0xEC: ring sample where the swell is zero */
    f32 swell; /* +0xF0 */
} MdlEffectFallingFunnelParameters;

/* One 0x30-byte falling funnel wind particle; age is -1 while it waits to spawn and -2 once it is spent. */
typedef struct MdlEffectFallingFunnelParticle {
    s32 age; /* +0x00 */
    u8 pad04[4];
    f32 radius; /* +0x08 */
    f32 radiusStep; /* +0x0C */
    f32 riseSpeed; /* +0x10 */
    f32 height; /* +0x14 */
    f32 spinSpeed; /* +0x18 */
    f32 angle; /* +0x1C */
    f32 width; /* +0x20 */
    f32 stepLength; /* +0x24 */
    f32 swell; /* +0x28 */
    f32 vOffset; /* +0x2C */
} MdlEffectFallingFunnelParticle;

/* Spiral wind parameters (SpiralWindUpdateStrip 003450D0): the funnel prefix up to the ring radius range, then the
 * spin range. */
typedef struct MdlEffectSpiralParameters {
    EffectTintKeys tint; /* +0x00 */
    u32 lastFrame; /* +0x34 */
    u32 particleCount; /* +0x38 */
    EffectTintKeys particleTint; /* +0x3C */
    u8 pad70[8];
    f32 fadeIn; /* +0x78 */
    f32 fadeOut; /* +0x7C */
    u32 lifetime; /* +0x80 */
    u32 spawnCount; /* +0x84 */
    u8 respawn; /* +0x88 */
    u8 pad89[3];
    u32 segments; /* +0x8C: ring samples minus one */
    f32 width; /* +0x90 */
    u8 pad94[4];
    f32 vSpan; /* +0x98: texture v range along the strip */
    f32 vSpanVariation; /* +0x9C */
    u8 padA0[4];
    f32 vStep; /* +0xA4: v scroll per frame */
    f32 angleStep; /* +0xA8: angle between ring samples */
    f32 angleStepVariation; /* +0xAC */
    f32 stripWidth; /* +0xB0 */
    f32 stripWidthVariation; /* +0xB4 */
    u8 spawnAll; /* +0xB8 */
    u8 drawFlag; /* +0xB9 */
    u8 padBA[2];
    f32 radiusStart; /* +0xBC */
    f32 radiusStartVariation; /* +0xC0 */
    f32 radiusEnd; /* +0xC4 */
    f32 radiusEndVariation; /* +0xC8 */
    f32 spinSpeed; /* +0xCC */
    f32 spinSpeedVariation; /* +0xD0 */
    f32 spinAcceleration; /* +0xD4 */
} MdlEffectSpiralParameters;

/* One 0x2C-byte spiral wind particle; age is -1 while it waits to spawn and -2 once it is spent. */
typedef struct MdlEffectSpiralParticle {
    u32 age; /* +0x00 */
    u8 pad04[4];
    f32 tiltX; /* +0x08: rotation of the ring plane about x */
    f32 tiltY; /* +0x0C: and about y */
    f32 radius; /* +0x10 */
    f32 radiusStep; /* +0x14 */
    f32 spinSpeed; /* +0x18 */
    f32 angle; /* +0x1C */
    f32 width; /* +0x20 */
    f32 angleStep; /* +0x24 */
    f32 vOffset; /* +0x28 */
} MdlEffectSpiralParticle;

/* Native Im2D vertex stride is 0x40. */
typedef struct MdlEffectScreenVertex {
    f32 x, y, z;
    u32 camVertex_z;
    f32 u, v;
    f32 reciprocalDepth;
    u32 pad_001c;
    f32 red, green, blue, alpha;
    u8 pad30[0x10];
} MdlEffectScreenVertex;

typedef struct MdlEffectBillboardParameters {
    PackedRgba color; /* +0x0 */
    s32 unused0004; /* +0x4: the resource id copy the blur slots store here; no reader */
    f32 angle; /* +0x8 */
    f32 scale; /* +0xC */
    f32 centerX; /* +0x10 */
    f32 centerY; /* +0x14 */
    f32 left; /* +0x18 */
    f32 top; /* +0x1C */
    f32 right; /* +0x20 */
    f32 bottom; /* +0x24 */
} MdlEffectBillboardParameters;

/* Kind 11 dispatch: 64-byte work, 272-byte parameters. */
typedef struct SwayParticleState {
    f32 riseDirection[3], swayDirection[3];
    f32 phase, previousSine, amplitude, amplitudeStep, phaseStep;
    f32 speed, bounceScale, sizeScale, angleOffset, angleScale;
} SwayParticleState;
typedef struct SwayParticleParameters {
    f32 position[4], rotation[4];
    s32 emissionDuration;
    u32 emissionRate;
    f32 emissionVariation;
    EffectTintKeys tint; /* +0x2C */
    EffectScalarTrack size; /* +0x60 */
    EffectScalarTrack angle; /* +0x8C */
    s32 lifetime;
    /* +0xBC: mdlEffectAllocTrackPath sets flag bit 0 if nonzero (EffWaveUpdate, ParticleDrawBillboards).
     * +0xBD: nonzero selects a preroll batch instead of the regular emission budget at tick 0 in EffWaveUpdate. */
    u8 positionMode, preroll, pad_00be[2];
    s32 trailCount, trailWidth;
    f32 spread, speed, speedVariation, deceleration;
    f32 initialAmplitude, initialAmplitudeVariation;
    f32 finalAmplitude, finalAmplitudeVariation;
    f32 phaseStep, phaseVariation, floorHeight;
    f32 bounce, bounceVariation, bounceDecay;
    u32 unused0100[4]; /* part of a whole-struct copy; no code reads it */
} SwayParticleParameters;
typedef struct SwayParticleEmitter {
    u16 kind, pad_0002;
    u32 primaryCount, totalCount, flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    SwayParticleState *state;
    SwayParticleParameters *parameters;
    SwayParticleParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} SwayParticleEmitter;

#endif
