#ifndef EFFECT_INSTANCE_INTERNAL_H
#define EFFECT_INSTANCE_INTERNAL_H

#include "type.h"
#include "rw/std/stddef.h"
#include "eff_geometry_block_internal.h"

/* Primitive table entries receive a source descriptor or an existing instance
 * and return the allocated instance, or NULL for an unsupported primitive. */
typedef void *(*EffectInstanceConstructor)(void *source);

/* One 0x18-byte record of the object particle table: the rotation axis and angle, the angular velocity, and the
 * palette mode (negative when the record has no palette). */
typedef struct ObjectParticleRecord {
    f32 axis[3]; /* +0x00 */
    f32 angle; /* +0x0C */
    f32 angularVelocity; /* +0x10 */
    s8 rotationMode; /* +0x14 */
    u8 pad15[3];
} ObjectParticleRecord;

/* Both the source constructor and the parent copy reserve 0x68 bytes. The final word is the singly linked
 * pool entry (MdlPoolKind3), not a link pair. */
typedef struct ObjectParticleInstance {
    u32 recordCount;         /* +0x00: record count written at create (source count times multiplier, capped at 100) */
    u32 packedColour;        /* +0x04: packed colour word read by the draw path; create stores -1 */
    f32 field_0x08;          /* create stores the bit pattern 0x3F800000 (1.0f) */
    u16 kind;                /* +0x0C: record kind compared by the update and draw switches */
    u8 field_0x0E[0x2C - 0x0E];
    f32 ageFactor;           /* +0x2C: multiplies the age in the draw path's trail step */
    u16 field_0x30;
    u8 field_0x32[0x54 - 0x32];
    u8 *clump;               /* +0x54 */
    u8 *list;                /* +0x58: record list; count at +0x8, entries at +0x18 */
    u8 *entries;             /* +0x5C: per-entry table walked by the update and draw paths */
    u8 *recordTable;         /* +0x60: owned allocation with 0x18 bytes per record; ObjectParticleFree releases it */
    struct ObjectParticleInstance *next; /* +0x64 */
} ObjectParticleInstance;
typedef char ObjectParticleLayout[sizeof(ObjectParticleInstance) == 0x68 &&
    offsetof(ObjectParticleInstance, next) == 0x64 ? 1 : -1];

/* Source block resolved from a source descriptor by mdlEffectResolveRelPtrA. Its first 0x44
 * bytes are the object particle header copied into the instance at +0x10. */
typedef struct EffSourceBlock {
    u8 header[0x44];
    u8 field_0x44[0x64 - 0x44];  /* +0x44: record sub-block passed to ObjectParticleRebuildRecords */
    s32 recordCount;             /* +0x64: zero selects fallbackCount */
    u32 recordMultiplier;        /* +0x68: record count is recordCount (or fallbackCount) times this */
    u8 field_0x6C[0xFC - 0x6C];
    u32 fallbackCount;           /* +0xFC */
} EffSourceBlock;

/* Source descriptor received by ObjectParticleCreateFromSource. Only the fields read by the
 * create path are named. */
typedef struct EffSourceDescriptor {
    u8 field_0x00[0x0C];
    u16 id;                  /* +0x0C: source id, masked to 16 bits when the records are rebuilt */
    u8 field_0x0E[0x1C - 0x0E];
    u16 kind;                /* +0x1C: 3 loads the clump through the resource walk */
    u8 field_0x1E[0x24 - 0x1E];
    u32 clumpInput;          /* +0x24: passed through as the second input of the resource walk */
} EffSourceDescriptor;

/* Effect particle: the allocator reserves 0x60 bytes. Handle words are also
 * consumed as pointers by subtype-specific paths; retain both representations. */
typedef struct EffParticleInstance {
    u32 recordCount;         /* +0x00 */
    u32 packedColor;         /* +0x04 */
    f32 scale;               /* +0x08 */
    u16 kind;                /* +0x0C: subtype dispatch */
    u8 flags;                /* +0x0E: bit zero owns the emitter */
    u8 padF;
    u8 pad10[0x24];
    struct MdlEffectRecordBlock **children;           /* +0x34 */
    void *childAllocation;   /* +0x38 */
    u8 **models;             /* +0x3C */
    void *modelAllocation;   /* +0x40 */
    struct MdlEffectTrackInstance *animation; /* +0x44: animation handle object */
    struct MdlEffectFrameAnim *tlpRef; /* +0x48: TLP handle, reference-counted by ParticleCopyModeFromSource */
    void *emitter;           /* +0x4C: emitter record owned by the particle (a wave or track emitter, by kind) */
    EffGeometryBlock *geometry; /* +0x50 */
    f32 texScaleX;           /* +0x54: texture scale, the texture's +0xC word divided by 32 */
    f32 texScaleY;           /* +0x58: texture scale, the texture's +0x10 word divided by 32 */
    struct EffParticleInstance *next; /* +0x5C: draw-queue link, the pool kind 2 chain (mdlEffectQueueParticle queues the particle by it) */
} EffParticleInstance;

/* Header of a distort particle instance: copied settings occupy +0x0C..+0x53 and the two running
 * scroll values end at +0x5C. */
typedef struct DistortParticleHeader {
    u32 recordCount; /* +0x00 */
    s32 color; /* +0x04 */
    u32 scale; /* +0x08 */
    f32 sizeVariation; /* +0x0C */
    f32 xAmplitude; /* +0x10 */
    f32 yAmplitude; /* +0x14 */
    f32 phaseStep; /* +0x18 */
    f32 xScrollStep; /* +0x1C */
    f32 yScrollStep; /* +0x20 */
    f32 fadeVariation; /* +0x24 */
    f32 xSize; /* +0x28 */
    f32 ySize; /* +0x2C */
    u8 pad30[0x24];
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
    struct WaveSpawnEmitter *list; /* +0x5C: released by DistortParticleFree and DistortParticleResetEmitterTicks */
    struct RwTexture *texture; /* +0x60: reference-counted RenderWare texture */
    u8 *field_0x64;
    u8 *table;               /* +0x68: 0x1c-byte records, unlike the 0x18-byte object records */
    struct DistortParticleInstance *next; /* +0x6c: MdlPoolKind1 draw-list link */
} DistortParticleInstance;
typedef char DistortParticleLayout[sizeof(DistortParticleInstance) == 0x70 &&
    offsetof(DistortParticleInstance, next) == 0x6c ? 1 : -1];

/* P3: the P4 header continues with typed prototypes for the effect creation and RNG helpers. They are
 * omitted here because mdlEffect.c still declares those functions with their untyped Ghidra
 * signatures; only the type definitions are shared. */

#endif
