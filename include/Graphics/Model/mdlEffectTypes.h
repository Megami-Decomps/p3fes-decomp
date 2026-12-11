#ifndef MDL_EFFECT_TYPES_H
#define MDL_EFFECT_TYPES_H

#include "type.h"
#include "eff_geometry_block_internal.h"
#include "effect_vu0_internal.h"
#include "mdl_effect_emitter_internal.h"
#include "effect_mesh_internal.h"
#include "effect_instance_internal.h"
#include "polygon_track_internal.h"

/* Layouts recovered from the Persona 4 twins of the mdlEffect functions
 * (identical retail bytes); see the P4 mdl_effect_*_internal.h headers. */

/* Resource loader allocates 0x1C bytes before the copied image. Entries in the
 * image are 0x14 bytes; their payload offsets remain relative to the image. */
typedef struct MdlEffectResourceEntry {
    s32 payloadOffset;
    s32 frameValuesOffset;
    s32 flags;
    u32 count;
    s32 kind;
} MdlEffectResourceEntry;
typedef struct MdlEffectTrackResource {
    u8 *image;
    u8 *entries;
    s32 trackCount;
    u32 streamCount;
    s32 references;
    struct RwTexture **streams;
    u8 *allocation;
} MdlEffectTrackResource;

typedef struct MdlEffectTrackFrame {
    s16 width, height, originX, originY;
    s16 left, top, right, bottom;
    s16 textureIndex, delay;
    f32 value;
} MdlEffectTrackFrame;
typedef struct RwTexture RwTexture;
typedef struct MdlEffectTrackOutput {
    f32 left, top, right, bottom, value;
    RwTexture *texture;
    f32 u0, v0, u1, v1;
    s16 mode;
    u8 pad2A[2];
    s32 frameValue;
    f32 textureWidth, textureHeight;
} MdlEffectTrackOutput;

typedef struct MdlEffectTrack {
    u32 pad_0000;
    u32 frame;
    s32 active; /* Frame-delay countdown in the resource playback path. */
    const MdlEffectResourceEntry *resource;
    union { u8 *payload; const MdlEffectTrackFrame *frames; };
} MdlEffectTrack;
typedef struct MdlEffectTrackInstance {
    MdlEffectTrackResource *resource;
    s32 flags;
    s32 entryIndex;
    s32 trackCount;
    MdlEffectTrack *tracks;
    s16 active;
    u8 pad16[2];
} MdlEffectTrackInstance;

/* RenderWare raster prefix used by effect draws. */
typedef struct MdlEffectRaster {
    u8 pad0[0xC];
    s32 width, height;
} MdlEffectRaster;


/* Initializer 00484B30 writes the 0x80-byte transform/color state; tree roots
 * allocate 0x90 bytes and child nodes allocate 0xC0 bytes. */
typedef struct MdlEffectState {
    EffectVuVector position;
    EffectVuVector rotation;
    u_long128 scaleVector;
    u8 pad30[0x10];
    EffectVuVector offset;
    EffectVuVector orientation;
    f32 scale;
    u32 packedColor;
    u32 flags;
    u32 unused006c; /* part of a whole-struct copy; no code reads it */
    u32 unused0070; /* part of a whole-struct copy; no code reads it */
    f32 multiplier;
    u8 pad78[8];
} MdlEffectState;

/* Common scalar-scale prefix of sprite/model drawable instances. Later
 * members are only used by the model drawable and reference-copy paths. */
typedef struct MdlEffectSpriteInstance {
    f32 position[4];
    f32 rotation[4];
    f32 scale;
    s32 packedColor;
    u32 childCount;
    s32 age;
    EffectTintKeys tint; /* +0x30 */
    MdlEffectScalarKeys size; /* +0x64 */
    u8 pad88[8];
    s32 duration; /* +0x90 */
    f32 animationSpeed; /* +0x94 */
    u8 **children; /* +0x98, one tree root per matrix index */
    s32 drawable;
    Model *model;
    u8 padA4[0x24];
    EffGeometryBlock *geometry;
    struct MdlEffectFrameAnim *tlpRef;
    MdlEffectTrackInstance *tracks;
} MdlEffectSpriteInstance;

/* Object whose delayed entries mdlEffectRandomizeEntryDelays restarts. */
typedef struct MdlEffectDelayedObject {
    u8 pad00[0x30];
    u8 **entries; /* +0x30 */
    u8 *parameters; /* +0x34 */
} MdlEffectDelayedObject;

/* Callback object whose word at offset four is written by FUN_00329490. */
typedef struct MdlCallbackObject {
    u8 pad0[4];
    u32 packedColor;
} MdlCallbackObject;

/* Source resources concatenate the copied 0x1C-byte track record and emitter parameters. */
typedef struct EffTrackSourceRecord {
    EffTrackRecord record;
    EffTrackPathParameters parameters;
} EffTrackSourceRecord;

/* Source-owned record list: the record count is read at +8. */
typedef struct MdlEffectRecordList {
    u8 pad0[8];
    s32 count; /* +0x08 */
} MdlEffectRecordList;

/* 0x68-byte object particle built by ObjectParticleCreateFromSource. */
typedef struct MdlEffectObjectParticle {
    u32 recordCount;   /* +0x00 */
    s32 packedColor;   /* +0x04 */
    f32 scale;         /* +0x08 */
    u16 kind;          /* +0x0C */
    u8 pad0E[2];
    u8 header[0x44];   /* +0x10: copied source header */
    u8 clump[4];
    MdlEffectRecordList *list; /* +0x58 */
    u8 pad5C[0xC];
} MdlEffectObjectParticle;

/* 0x70-byte distortion particle built by DistortParticleCreateFromSource. */
typedef struct MdlEffectDistortParticle {
    u32 recordCount;   /* +0x00 */
    s32 packedColor;   /* +0x04 */
    f32 scale;         /* +0x08 */
    u8 header[0x48];   /* +0x0C: copied source header */
    u32 xScroll;         /* +0x54 */
    u32 yScroll;         /* +0x58 */
    MdlEffectRecordList *list; /* +0x5C */
    u8 pad60[0x10];
} MdlEffectDistortParticle;

/* Distortion source block: counts follow the 0x48-byte header and its record data. */
typedef struct MdlEffectDistortSource {
    u8 header[0x48];
    u8 records[0x68 - 0x48];
    s32 recordCount;       /* +0x68 */
    u32 recordMultiplier;  /* +0x6C */
    u8 pad70[0x100 - 0x70];
    u32 fallbackCount;     /* +0x100 */
} MdlEffectDistortSource;

/* Dark-overlay effect: age at +0x28 and the parameter block at +0x38. */
typedef struct MdlEffectDarkParameters {
    s32 style;     /* +0x00 */
    u8 enabled;    /* +0x04 */
} MdlEffectDarkParameters;
typedef struct MdlEffectDarkEffect {
    u8 pad0[0x28];
    s32 age;       /* +0x28 */
    u8 pad2C[0xC];
    MdlEffectDarkParameters *parameters; /* +0x38 */
} MdlEffectDarkEffect;

#endif
