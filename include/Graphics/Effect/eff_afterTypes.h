#ifndef EFF_AFTER_TYPES_H
#define EFF_AFTER_TYPES_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Graphics/Effect/effAfpackRenderTypes.h"
#include "Graphics/Model/mdlManager.h"
#include "rw/rpworldTypes.h"

/* The field effect runtime record types that k_vpad.c and eff_after.c (cut out of it) both use: one definition for the two units. */

typedef struct RuntimeWork RuntimeWork;
typedef struct RuntimeSampleObject RuntimeSampleObject;
typedef struct RuntimeListNode RuntimeListNode;
typedef struct RuntimeResetWork RuntimeResetWork;
typedef struct RuntimePathWork RuntimePathWork;
typedef struct RuntimeDistanceWork RuntimeDistanceWork;
typedef struct RuntimeCommandWork RuntimeCommandWork;
struct RuntimeSampleObject
{
    u8 pad_0000[0x2c];
    u8* entries;
};
struct RuntimeWork
{
    u32 flags;
    void* requestFlags;
    u32 completedFlags;
    u32 state;
    void* phase;
    void* selection;
    RuntimeSampleObject* currentObject;
    u32 count;
    void* owner;
    void* resource;
    void* renderData;
    void* childTask;
    RuntimeListNode* previous;
    RuntimeListNode* next;
    RwV3d* positions;
    RwV3d* normals;
    u32 slots[1024];
};
// View of the field interpolation objects (effAfterStartFade and friends)
typedef struct RuntimeInterpolation
{
    RuntimeRibbonConfig* config;   // 0x00
    u32 flags;          // 0x04. Bit 0: interpolation requested, bit 1: colours built
    s32 count;          // 0x08. Samples queued
    s32 writeIndex;     // 0x0c
    RwV3d* vectors[2];  // 0x10. Sampled positions and normals
    RwV3d* offsets[2][2]; // 0x18. Per vector set, the two offset rings
    RuntimePathWork* firstPath;  // 0x28. Sampled path storage (effAfterInitTrail: firstCount - 1 columns, 0x40 rows)
    RuntimePathWork* secondPath; // 0x2c. The second one, same shape
    u8 pad_0030[4];
    RwMatrix* matrix;   // 0x34. Created by effAfterInitTrail (RwMatrixCreate)
    u32 phase;          // 0x38
    f32 time;           // 0x3c
    f32 from;           // 0x40
    f32 to;             // 0x44
    s16 mode;           // 0x48. Ribbon layout
    u8 pad_004a[2];
} RuntimeInterpolation;
typedef struct RuntimeResetWork
{
    u32 flags;
    u32 value;
    u32 completedFlags;
    u32 pad_000c;
    void* work;
} RuntimeResetWork;
typedef struct RuntimePathWork
{
    u32 flags;
    RwV3d* firstVectors;
    RwV3d* secondVectors;
    RwV3d* thirdVectors;
    RwMatrix* matrix;
    u32 rowCount;
    u32 columnCount;
    u32 unused001c; /* effAfterCreatePathWork (eff_after.c:94) stores 0 */
    u8 color[4];
} RuntimePathWork;
/* One entry of the pair table: two frame keys of the owner model. */
typedef struct RuntimeSelectionEntry
{
    u32 first;
    u32 second;
} RuntimeSelectionEntry;
/* Selection list: a 16-bit count at 0x04, a pair table at 0x18 and the
 * owner model the frame matrices are read from at 0x20. */
typedef struct RuntimeSelectionList
{
    u32 pad_0000;
    s16 count;            /* 0x04 */
    u8 pad06[0x12];
    RuntimeSelectionEntry* entries; /* 0x18 */
    u8 pad1c[0x04];
    Model* owner;         /* 0x20 */
} RuntimeSelectionList;
/* Two cached translation vectors per selection entry. */
typedef struct RuntimeSelectedPair
{
    RwV3d first;
    RwV3d second;
} RuntimeSelectedPair;
// Material of a render-object slot: flags and the vertex colour the node applies
typedef struct RuntimeNodeMaterial
{
    u32 flags;     // 0x00
    RwRGBA color;  // 0x04
} RuntimeNodeMaterial;
// One padded slot of the node's render-object array
typedef struct RuntimeNodeSlot
{
    RpAtomic* atomic;              // 0x00. The render object: its frame is the parent
    RuntimeNodeMaterial* material; // 0x04
} RuntimeNodeSlot;
// Field runtime render node: per-entry samples, commands, render objects and world-space vectors
struct RuntimeListNode
{
    u32 flags;                       // 0x00. 0x02/0x08/0x10 select the push mode and the colour override
    RuntimeSelectionList* work;      // 0x04
    RuntimeInterpolation* vertices;  // 0x08. Per-entry sample queues, 0x4c bytes each
    RuntimeNodeSlot* renderObjects;  // 0x0c
    RuntimeCommandWork* entries;     // 0x10. Per-entry command streams, 0x20 bytes each
    RuntimeSelectedPair* pairs;      // 0x14. A position and a normal per entry
    RuntimeListNode* previous;       // 0x18
    RuntimeListNode* next;           // 0x1c
    RwRGBA color;                    // 0x20
};
typedef struct RuntimeDistanceConfig
{
    u8 unused0000[0x2c]; /* part of a whole-struct copy; no code reads it */
    f32 scale;         /* 0x2c. Distance-to-length factor */
} RuntimeDistanceConfig;
typedef struct RuntimeDistanceWork
{
    RuntimeDistanceConfig** config;
    u8 pad_0004[4];
    s32 count;
    u8 pad_000c[4];
    RwV3d* firstVectors;
    RwV3d* secondVectors;
} RuntimeDistanceWork;
typedef struct RuntimeCommandWork
{
    u32 flags;
    u16* cursor;
    u8 pad_0008[8];
    RuntimeWork* target;
    u32 elapsed;
    u16 delay;
    u16 pad_001a;
    u32 duration;
} RuntimeCommandWork;
typedef struct Model Model;

#endif
