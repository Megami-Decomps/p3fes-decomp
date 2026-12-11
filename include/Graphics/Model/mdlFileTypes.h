#ifndef MDL_FILE_TYPES_H
#define MDL_FILE_TYPES_H

#include "type.h"
#include "Graphics/Model/mdlCueTypes.h"
#include "Graphics/Model/mdlEffectList.h"
#include "rw/rpusrdat.h"
#include "effect_mesh_internal.h"

/* Effect-list, attachment and shared-resource layouts used by the model file loader. */

typedef struct Code47Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Code47Vec4;

typedef struct MdlFileAttachment {
    u32 resource; /* +0x0 */
    u32 handle; /* +0x4 */
} MdlFileAttachment;

typedef struct MdlFileReference {
    u8 pad0[0x8];
    u16 references; /* +0x8 */
} MdlFileReference;

/* Block allocated by mdlCreateSharedWrapper: 0x10 header bytes followed by the copied payload. */
typedef struct MdlFileSharedResource {
    u8 *payload; /* +0x0, points just past the header */
    s32 references; /* +0x4 */
    u8 pad8[0x8];
} MdlFileSharedResource;

/* 8-byte handle that shares a MdlFileSharedResource and carries a device handle. */
typedef struct MdlRefWrapper {
    MdlFileSharedResource *resource; /* +0x0 */
    u32 handle; /* +0x4 */
} MdlRefWrapper;

/* Growable u32 list built by mdlMatAnimCollectorCreate: header, then `capacity` entries. */
typedef struct MdlU32List {
    u32 *entries; /* +0x0, points just past the header */
    u16 count; /* +0x4 */
    u16 capacity; /* +0x6 */
    u16 references; /* +0x8 */
    u8 padA[2];
} MdlU32List;

/* Keyframe track of the model file: `count` keys, `stride` bytes apart (taken from the file), starting at `keys`. */
typedef struct MdlFileTrack {
    s32 count; /* +0x0 */
    u8 pad4[0x4];
    s32 stride; /* +0x8 */
    u8 *keys; /* +0xC */
} MdlFileTrack;

/* Scalar payloads are time/value pairs (8 bytes) after the stride-based search. */
typedef struct MdlFileScalarKey {
    f32 time;
    f32 value;
} MdlFileScalarKey;

/* Result pair a scalar track sample leaves in the gp-relative scratch block. */
typedef struct MdlScalarSample {
    f32 time;
    f32 value;
} MdlScalarSample;

/* Nodes are allocated as 0x58 bytes. Four 0x10-byte tracks precede the
 * material snapshot; the final words hold the retained collector and link. */
/* A retained pointer: the collector table, the channel data or the next node. */
typedef u8 *MdlMatAnimAddress;
typedef struct MdlMatAnimChannel {
    u32 count;
    union { u32 word; f32 value; } duration;
    u32 stride;
    MdlMatAnimAddress data;
} MdlMatAnimChannel;
typedef struct MdlMatAnimNode {
    MdlMatAnimChannel channels[4];
    RwRGBA color;
    RwSurfaceProperties surface;
    MdlMatAnimAddress table;
    MdlMatAnimAddress next;
} MdlMatAnimNode;
typedef struct MdlMatAnimCollector {
    u8 *entries;
    u16 count;
    u16 capacity;
    u16 references;
    u16 pad_000a;
} MdlMatAnimCollector;

typedef struct MdlMatAnimMatchCount {
    u32 name;
    u16 count;
} MdlMatAnimMatchCount;

#endif
