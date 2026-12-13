/* Shared by the two source files of this unit (uttmx.c and its h_cutin.c part). */
#ifndef _H_UTTMX_SHARED_TYPES_H
#define _H_UTTMX_SHARED_TYPES_H

#include "Utils.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "rw/rwplcore.h"

typedef struct HSfdQueueSlot HSfdQueueSlot;
typedef struct HSfdAsyncEntry HSfdAsyncEntry;

/* Partial 2D brush: only the texture is read here. */
typedef struct MaestroBrush
{
    u8 pad_0000[0x68];
    struct RwTexture* texture;  /* 0x68 */
} MaestroBrush;
typedef struct MaestroBounds
{
    f32 x;
    f32 y;
    f32 width;
    f32 height;
} MaestroBounds;
typedef struct MaestroResourceWork
{
    s32 state;
    struct MaestroFrameRecord* frameRecords;
    struct MaestroFrameRecord* resources[40];
    void* parsedResources[40];
    MaestroBrush* effectResources[40];
    s32 recordIndices[40];
    s32 renderStates[40];
    struct RwTexture* runtimeResources[40];
    u8 pad_03c8[0x10];
    RwV2d position;
    u8 pad_03e0[8];
    s32 frameEndMarkersPassed; /* 0x3e8: counts the -1 frame-end markers passed across all the resource streams (not elapsed frames, and not every record) */
    u8 pad_03ec[4];
    s16 colorOffsetRed[40];
    s16 colorOffsetGreen[40];
    s16 colorOffsetBlue[40];
    u32 resourceCount;
    u32 renderFlags;
    u32 cancelRequested;
} MaestroResourceWork;
typedef struct HSfdImage
{
    u32 type;
    u32 width;
    u32 height;
    u32 depth;
    u32 stride;
    u8* pixels;
    u8* palette;
} HSfdImage;
typedef struct HSfdDecodeSlot
{
    s16 state;
    s16 padding02;
    HCdvd* request;
    s16 fileIndex;
    s16 index;
    s32 hdBdHandle;       // 0x0C: opaque handle of the registered HD + BD images (feeds the synth-bank load)
    s32 synthBankHandle;      // 0x10
    s32 sqHandle;      // 0x14
    s32 status;            // 0x18
    void* hdAddress;       // 0x1C
    u32 hdSize;         // 0x20: size of the HD image
    void* bdAddress;       // 0x24
    u32 bdSize;  // 0x28: original size of the BD file
    void* sqAddress;       // 0x2C
    u32 sqSize;        // 0x30: size of the SQ image
    void* hdSource;        // 0x34
    void* bdSource;        // 0x38
    void* sqSource;        // 0x3C
    void* synthSqLinkHandle;      // 0x40: opaque handle joining the synth bank with the SQ image
} HSfdDecodeSlot;
typedef struct HSfdQueueEntry
{
    HSfdAsyncEntry* next;
    HSfdQueueSlot* queue;
    u8 pad_0008[0x1d0];
} HSfdQueueEntry;
typedef struct HSfdCueEntry
{
    s32 active;
    s16 bank;
    s16 pad_0006;
    s32 param;
} HSfdCueEntry;
typedef struct HSfdDmaDescriptor
{
    const void* src;
    void* dst;
    u32 size;
    u32 mode;
} HSfdDmaDescriptor;
typedef struct EeThreadStatus
{
    s32 status;
    u8 unused0004[0x2C]; /* part of a whole-struct copy; no code reads it */
} EeThreadStatus;

#endif
