#ifndef POLYGON_TRACK_INTERNAL_H
#define POLYGON_TRACK_INTERNAL_H

#include "effect_instance_internal.h"
#include "effect_mesh_internal.h"
#include "effect_vu0_internal.h"

/* TrackLoadRecord copies exactly 0x1C bytes to instance +0x0C. */
typedef struct EffTrackRecord {
    u16 segments;
    u8 pad2[2];
    u32 particleUpdateStartTick;
    s32 colors[4]; /* +0x08: ribbon colour inputs */
    f32 particleScaleTenths;
} EffTrackRecord;

/* The ribbon set of a track: the camera look-at point (cameraAt, refreshed by mdlEffectCopyCameraAtAndLockGeometry),
 * the ribbon strips and their head caps (two multipart geometry blocks with one part per slot), and the per-slot
 * live row counts. TrackCreateRibbons allocates this 0x1C-byte header followed by one s16 per slot (sizeof is
 * 0x20: the vector is 16-byte aligned). */
struct EffMultipartBlock;
typedef struct EffTrackRibbons {
    EffectVuVector cameraAt; /* +0x00 */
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
    EffParticleInstance *particle; /* +0x2C: optional child; borrows path */
    MdlEffectEmitter *path; /* +0x30 */
    u16 active;
    u8 pad36[2];
} EffTrackInstance;
typedef char EffTrackInstanceSize[sizeof(EffTrackInstance) == 0x38 ? 1 : -1];

#endif
