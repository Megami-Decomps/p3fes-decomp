#ifndef PARTICLE_SPAWN_INTERNAL_H
#define PARTICLE_SPAWN_INTERNAL_H
#include "type.h"
#include "effect_vu0_internal.h"

/* Recovered from the controller loads and the dispatch allocation sizes.
 * Names describe behavior; these are not recovered original symbols. */
/* The packed colour word of a particle: three colour bytes and the alpha byte on top. */
typedef struct EffTrailColor {
    u32 rgb : 24;
    u32 alpha : 8;
} EffTrailColor;

typedef struct SpawnParticle {
    EffectVuVector position;
    s32 age;
    u32 color;
    f32 size, angle;
} SpawnParticle;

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
    } drawSlotWord; /* +0x04: the geometry resource the colour callbacks bind; the sampler never reads it */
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

typedef struct WaveSpawnState {
    f32 direction[3];
    f32 waveDirection[3];
    f32 phase, previousSine, amplitude, amplitudeStep, phaseStep, speed;
    f32 sizeScale, angleOffset, angleScale;
} WaveSpawnState;

typedef struct WaveSpawnParameters {
    EffectVuVector position, rotation;
    s32 emissionDuration;
    u32 emissionRate;
    f32 emissionVariation;
    EffectTintKeys tint; /* +0x2C: the colour keys, then the opacity keys at +0x50: alpha = the divisor of the distort particle draw, resourceId = geometry resource and output-node slot selector */
    EffectScalarTrack size; /* +0x60 */
    EffectScalarTrack angle; /* +0x8C */
    s32 lifetime;
    /* +0xBC: mdlEffectAllocTrackPath sets flag bit 0 if nonzero (EffWaveUpdate, ParticleDrawBillboards).
     * +0xBD: nonzero selects a preroll batch instead of the regular emission budget at tick 0 in EffWaveUpdate. */
    u8 positionMode, preroll, pad_00be[2];
    s32 trailCount, trailWidth;
    f32 spread, speed, speedVariation, gravity;
    f32 initialAmplitude, initialAmplitudeVariation;
    f32 finalAmplitude, finalAmplitudeVariation;
    f32 phaseStep, phaseStepVariation;
} WaveSpawnParameters;

typedef struct WaveSpawnEmitter {
    u16 kind, pad_0002;
    u32 primaryCount;
    u32 totalCount;
    u32 flags;
    s32 ticks;
    f32 emissionAccumulator;
    SpawnParticle *particles;
    WaveSpawnState *state;
    WaveSpawnParameters *parameters;
    WaveSpawnParameters *originalParameters;
    void *allocation;
    u32 pad_002c;
} WaveSpawnEmitter;

/* VF28..30 contain the basis established by effMiscBuildRotationVU. The W lane is
 * transformed too; normalization below intentionally changes XYZ only. */
static inline void spawnVuTransform10(void)
{
    __asm__ volatile(
        "vmulax.xyzw $ACC, $vf28, $vf10x\n"
        "vmadday.xyzw $ACC, $vf29, $vf10y\n"
        "vmaddz.xyzw $vf10, $vf30, $vf10z\n"
        : : : "$vf10", "ACC");
}
/* The four-row form of the transform: vf10 = vf28 * x + vf29 * y + vf30 * z + vf31 (the basis translation row). */
static inline void spawnVuTransformW10(void)
{
    __asm__ volatile(
        "vmulax.xyzw $ACC, $vf28, $vf10x\n"
        "vmadday.xyzw $ACC, $vf29, $vf10y\n"
        "vmaddaz.xyzw $ACC, $vf30, $vf10z\n"
        "vmaddw.xyzw $vf10, $vf31, $vf0w\n"
        : : : "$vf10", "ACC");
}
static inline void spawnVuNormalize10(void)
{
    __asm__ volatile(
        "vmul.xyz $vf2, $vf10, $vf10\n"
        "vmulax.w $ACC, $vf0, $vf2x\n"
        "vmadday.w $ACC, $vf0, $vf2y\n"
        "vmaddz.w $vf2, $vf0, $vf2z\n"
        "vrsqrt $Q, $vf0w, $vf2w\n"
        "vwaitq\n"
        "vmulq.xyz $vf10, $vf10, $Q\n"
        : : : "$vf2", "$vf10", "ACC", "Q");
}
static inline void spawnVuMultiply10(void)
{
    __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
}
static inline void spawnVuAdd10(void)
{
    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
}
#endif
