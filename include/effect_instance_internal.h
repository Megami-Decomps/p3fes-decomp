#ifndef EFFECT_INSTANCE_INTERNAL_H
#define EFFECT_INSTANCE_INTERNAL_H

#include "type.h"
#include "rw/std/stddef.h"
#include "eff_geometry_block_internal.h"
#include "mdl_effect_emitter_internal.h"

/* Primitive table entries receive a source descriptor or an existing instance
 * and return the allocated instance, or NULL for an unsupported primitive. */
typedef void *(*EffectInstanceConstructor)(void *source);

/* One 0x18-byte record of the object particle table: the rotation axis and angle, the angular velocity, and the
 * palette mode (negative when the record has no palette). */
typedef struct ObjectParticleRecord {
    f32 axis[3]; /* +0x00 */
    f32 angle; /* +0x0C */
    f32 angularVelocity; /* +0x10 */
    s8 paletteStartIndex; /* +0x14 */
    u8 pad15[3];
} ObjectParticleRecord;

/* ObjectParticleCreateFromSource copies these 0x44 bytes to instance+0x10.
 * The direction seed, palette sampler and draw pass read different fields of this block. */
typedef struct ObjectParticleSettings {
    u8 randomDirection; /* +0x00 */
    u8 pad01[3];
    f32 direction[3]; /* +0x04 */
    u8 pad10[4];
    f32 speed; /* +0x14 */
    f32 speedSpread; /* +0x18 */
    f32 ageFactor; /* +0x1C */
    u16 field_0x30; /* +0x20, instance+0x30 */
    u8 drawFlags; /* +0x22 */
    u8 pad23;
    u32 paletteSelectionMode; /* +0x24 */
    s32 duration; /* +0x28 */
    s32 colors[6]; /* +0x2C */
} ObjectParticleSettings;
typedef char ObjectParticleSettingsSize[sizeof(ObjectParticleSettings) == 0x44 ? 1 : -1];

/* Both the source constructor and the parent copy reserve 0x68 bytes. The final word is the singly linked
 * pool entry, not a link pair. */
typedef struct ObjectParticleInstance {
    u32 primaryCount;         /* +0x00: record count written at create (source count times multiplier, capped at 100) */
    u32 packedColour;        /* +0x04: packed colour word read by the draw path; create stores -1 */
    f32 scale;          /* create stores the bit pattern 0x3F800000 (1.0f) */
    u16 kind;                /* +0x0C: record kind compared by the update and draw switches */
    u8 pad0E[2];
    ObjectParticleSettings settings; /* +0x10 */
    struct RpClump *clump; /* +0x54 */
    MdlEffectEmitter *list; /* +0x58 */
    ObjectParticleRecord *entries; /* +0x5C */
    ObjectParticleRecord *recordTable; /* +0x60: owned allocation */
    struct ObjectParticleInstance *next; /* +0x64 */
} ObjectParticleInstance;
typedef char ObjectParticleLayout[sizeof(ObjectParticleInstance) == 0x68 &&
    offsetof(ObjectParticleInstance, next) == 0x64 ? 1 : -1];

/* Source block resolved from a source descriptor by mdlEffectResolveRelPtrA. Its first 0x44
 * bytes are the object particle header copied into the instance at +0x10. */
typedef struct EffSourceBlock {
    u8 header[0x44];
    MdlEffectEmitterParameters parameters; /* +0x44 */
} EffSourceBlock;

/* Source descriptor received by ObjectParticleCreateFromSource. Only the fields read by the
 * create path are named. */
typedef struct EffSourceDescriptor {
    u8 field_0x00[0x0C];
    u16 id;                  /* +0x0C: source id, masked to 16 bits when the records are rebuilt */
    u8 field_0x0E[0x1C - 0x0E];
    u16 kind;                /* +0x1C: 3 loads the clump through the resource walk */
    u8 field_0x1E[0x24 - 0x1E];
    u32 clumpBytes;          /* +0x24: passed through as the second input of the resource walk */
} EffSourceDescriptor;

/* Effect particle: the allocator reserves 0x60 bytes. Handle words are also
 * consumed as pointers by subtype-specific paths; retain both representations. */
typedef struct EffParticleInstance {
    u32 primaryCount;         /* +0x00 */
    u32 packedColor;         /* +0x04 */
    f32 scale;               /* +0x08 */
    u16 kind;                /* +0x0C: subtype dispatch */
    u8 flags;                /* +0x0E: bit zero owns the emitter */
    u8 padF;
    u8 pad10[0x24];
    struct MdlEffectRecordBlock **children;           /* +0x34 */
    void *childAllocation;   /* +0x38 */
    struct MdlEffectRoot **childTrees;             /* +0x3C */
    void *childTreeAllocation;   /* +0x40 */
    struct MdlEffectTrackInstance *animation; /* +0x44: animation handle object */
    struct MdlEffectFrameAnim *tlpRef; /* +0x48: TLP handle, reference-counted by ParticleCopyModeFromSource */
    MdlEffectEmitter *emitter; /* +0x4C: track header, borrowed unless flags bit 0 is set */
    EffGeometryBlock *geometry; /* +0x50 */
    f32 texScaleX;           /* +0x54: texture scale, the raster's +0xC word divided by 32 (offset relative to the raster obtained from the texture, not a raw RwTexture offset) */
    f32 texScaleY;           /* +0x58: texture scale, the raster's +0x10 word divided by 32 (same raster-relative offset) */
    struct EffParticleInstance *next; /* +0x5C: draw-queue link, the pool kind 2 chain (mdlEffectQueueParticle queues the particle by it) */
} EffParticleInstance;
typedef char EffParticleInstanceSize[sizeof(EffParticleInstance) == 0x60 ? 1 : -1];

/* Header of a distort particle instance: copied settings occupy +0x0C..+0x53 and the two running
 * scroll values end at +0x5C. */
typedef struct DistortParticleSettings { /* offsets from the instance base */
    f32 sizeVariation; /* +0x0C */
    f32 xAmplitude; /* +0x10 */
    f32 yAmplitude; /* +0x14 */
    f32 phaseStep; /* +0x18 */
    f32 xScrollStep; /* +0x1C */
    f32 yScrollStep; /* +0x20 */
    f32 pass1SizeVariation; /* +0x24 */
    f32 xSize; /* +0x28 */
    f32 ySize; /* +0x2C */
    u8 drawFlags; /* +0x30 */
    u8 pad31[0x23];
} DistortParticleSettings;
typedef char DistortParticleSettingsSize[sizeof(DistortParticleSettings) == 0x48 ? 1 : -1];

typedef struct DistortParticleHeader {
    u32 primaryCount; /* +0x00 */
    s32 color; /* +0x04 */
    f32 scale; /* +0x08 */
    DistortParticleSettings settings; /* +0x0C */
    union {
        f32 scalar;
        s32 signedValue;
    } xScroll; /* +0x54 */
    union {
        f32 scalar;
        s32 signedValue;
    } yScroll; /* +0x58 */
} DistortParticleHeader;

/* Distortion particle instance (effDistortParticle.c). Its layout differs from ObjectParticleInstance: the header
 * holds the copied settings, +0x5C is the emitter record list, +0x60 the texture object and +0x68 the record table. */
typedef struct DistortParticleInstance {
    DistortParticleHeader header; /* +0x00 */
    MdlEffectEmitter *list; /* +0x5C: released by DistortParticleFree; DistortParticleResetEmitterTicks only clears the emitter's ticks and does not release it */
    struct RwTexture *texture; /* +0x60: reference-counted RenderWare texture */
    struct DistortParticleRecord *records; /* +0x64 */
    struct DistortParticleRecord *table;               /* +0x68: 0x1c-byte records, unlike the 0x18-byte object records */
    struct DistortParticleInstance *next; /* +0x6c: draw-list link */
} DistortParticleInstance;
typedef char DistortParticleLayout[sizeof(DistortParticleInstance) == 0x70 &&
    offsetof(DistortParticleInstance, next) == 0x6c ? 1 : -1];

/* P3: the P4 header continues with typed prototypes for the effect creation and RNG helpers. They are
 * omitted here because mdlEffect.c still declares those functions with their untyped Ghidra
 * signatures; only the type definitions are shared. */

#endif
