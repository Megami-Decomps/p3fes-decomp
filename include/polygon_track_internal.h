#ifndef POLYGON_TRACK_INTERNAL_H
#define POLYGON_TRACK_INTERNAL_H

#include "effect_instance_internal.h"
#include "effect_mesh_internal.h"
#include "effect_vu0_internal.h"

/* TrackLoadRecord copies exactly 0x1C bytes to instance +0x0C. */
typedef struct EffTrackRecord {
    u16 segments;
    u8 pad2[2];
    u32 drawStart;
    u8 pad8[0x10];
    f32 width;
} EffTrackRecord;

/* The ribbon set of a track: the camera origin, the ribbon strips and their head caps (two multipart
 * geometry blocks with one part per slot), and the per-slot live row counts. TrackCreateRibbons allocates
 * this 0x1C-byte header followed by one s16 per slot (sizeof is 0x20: the origin is 16-byte aligned). */
struct EffMultipartBlock;
typedef struct EffTrackRibbons {
    EffectVuVector origin; /* +0x00 */
    struct EffMultipartBlock *ribbon; /* +0x10 */
    struct EffMultipartBlock *cap; /* +0x14 */
    s16 *slots; /* +0x18: live row count of each slot, -1 when the slot is free */
    s16 slotTable[]; /* +0x1C: the storage `slots` points at */
} EffTrackRibbons;

/* TrackAllocInstance reserves and clears 0x38 bytes. */
typedef struct EffTrackInstance {
    u32 count;
    u32 packedColor;
    f32 scale;
    EffTrackRecord record;
    EffTrackRibbons *ribbons;
    void *particle;
    u8 *path;
    u16 active;
    u8 pad36[2];
} EffTrackInstance;

/* Common emitter parameter prefix; unlike SwayParticleParameters this is used
 * across all track emitter kinds. Reads at +0x20/+0x24/+0xB8 select the count;
 * mdlEffectAllocTrackPath also uses +0xC0/+0xC4 when sizing its sample allocation. */
typedef struct EffTrackPathParameters {
    f32 position[4];
    f32 orientation[4];
    s32 emissionDuration;
    s32 emissionRate;
    u8 pad28[0x2C];
    u16 resourceId;
    u8 pad56[0x62];
    s32 lifetime;
    u8 positionMode;
    u8 padBD[3];
    u32 trailCount;
    s32 trailWidth;
} EffTrackPathParameters;

typedef struct EffTrackSample {
    f32 position[3];
    u8 padC[4];
    s32 mode;
    s32 packedColor;
    f32 width;
    u8 pad1C[4];
} EffTrackSample;

/* mdlEffectAllocTrackPath allocates this 0x30-byte header followed by 0x20-byte samples,
 * parameter copies and kind-specific work. +0x28 remembers the allocation. */
typedef struct EffTrackPath {
    u16 kind;
    u8 pad2[2];
    u32 primaryCount;
    u32 totalCount;
    u32 flags;
    s32 ticks;
    f32 emissionAccumulator;
    EffTrackSample *samples;
    u8 *state;
    u8 *parameters;
    u8 *originalParameters;
    void *allocation;
    u32 pad_002c;
} EffTrackPath;

#endif
