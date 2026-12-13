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
struct RuntimeSampleObject
{
    u8 pad_0000[0x2c];
    u8* entries;
};
/* A render node overlays this record (eff_afpack.c links it as a RuntimeListNode): +0x08/+0x0c/+0x10 are its entries, objects and resets arrays and +0x18/+0x1c the previous/next
 * links. The names completedFlags, state, phase, currentObject and count are not established for the other uses of the type (k_vpad.c also casts the pack itself to it
 * for the +0x20 owner and allocates a 0x18-byte editor record with it). */
struct RuntimeWork
{
    u32 flags;
    void* packInput;
    u32 completedFlags;
    u32 state;
    void* phase;
    struct RuntimeSelectedPair* selection; /* 0x14: cached endpoints */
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

#endif
