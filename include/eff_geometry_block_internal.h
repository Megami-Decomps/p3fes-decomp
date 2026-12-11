#ifndef EFF_GEOMETRY_BLOCK_INTERNAL_H
#define EFF_GEOMETRY_BLOCK_INTERNAL_H

#include "type.h"

struct RpAtomic;
struct RpMaterial;
struct RwFrame;

/* Bits in the shared geometry prefix. GeometryCreatePTankBlock sets 1 | 2;
 * GeometryCreateMultiPart sets 1 | 4. Bit 4 gates setting lockedSinceLastInst.
 * EFF_GEOMETRY_KIND_FROM_SOURCE is the PTank overlay of +0x08/+0x0A: the vertexCount half = 0 and the capacity. */
#define EFF_GEOMETRY_KIND_VISIBLE     1 // Provisional name: writers set it from visibility, but its precise draw-side effect is not established.
#define EFF_GEOMETRY_KIND_FROM_SOURCE 2 // Provisional name: distinguishes the +0x0A capacity overlay and the PTank clone path; the original flag name is unknown.
#define EFF_GEOMETRY_KIND_DYNAMIC     4 // Provisional name: controls geometry re-instancing; the precise scope of the dynamic update flag is unconfirmed.

/* GeometryBlockCreate allocates 0x48 bytes; multipart blocks extend this prefix
 * to 0x58. Effect consumers use the low halfwords and pointer forms, while the
 * geometry constructors also write packed counts and signed address words.
 * The instance owner at +0x28 is distinct from the draw-node owner at +0x34. */
typedef struct EffGeometryBlock {
    u16 kind; /* +0x00: EFF_GEOMETRY_KIND_* bits (see the +0x08 overlay) */
    u16 pad_0002;
    s32 flags; /* +0x04 */
    union { /* tagged: kind */
        struct { s16 vertexCount; s16 triangleCount; }; /* +0x08: blocks built from counts */
        struct { u16 unused0008; u16 capacity; } source;     /* +0x08: EFF_GEOMETRY_KIND_FROM_SOURCE blocks keep the PTank capacity at +0x0A (GeometryCreatePTankBlock stores it, the clone path passes it back) */
    };
    struct RwFrame *frame; /* +0x0C */
    struct RpAtomic *atomic; /* +0x10 */
    struct RpMaterial *material; /* +0x14 */
    u32 previous; /* +0x18 */
    u32 next; /* +0x1C */
    u8 pad20[8];
    u8 *owner; /* +0x28: LineNovaDrawCallback's instance */
    u8 pad2C[4];
    s16 tag; /* +0x30 */
    u8 pad32[2];
    u8 *drawOwner; /* +0x34 */
    u8 pad38[0x10];
} EffGeometryBlock;

typedef char EffGeometryBlockSizeCheck[sizeof(EffGeometryBlock) == 0x48 ? 1 : -1];
typedef char EffGeometryBlockAtomicOffsetCheck[(u32)&((EffGeometryBlock *)0)->atomic == 0x10 ? 1 : -1];
typedef char EffGeometryBlockOwnerOffsetCheck[(u32)&((EffGeometryBlock *)0)->owner == 0x28 ? 1 : -1];
typedef char EffGeometryBlockDrawOwnerOffsetCheck[(u32)&((EffGeometryBlock *)0)->drawOwner == 0x34 ? 1 : -1];

#endif
