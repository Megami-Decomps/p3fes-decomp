#ifndef MAIN_SOCIAL_GC_RES_H
#define MAIN_SOCIAL_GC_RES_H

#include "Utils.h"
typedef struct GcResPair
{
    u32 flags;
    s32 majorId;
    s32 minorId;
    void* raster;
    u32 refs;
} GcResPair;
typedef struct GcResPersona
{
    u32 flags;
    s16 id;
    u16 pad06;
    void* raster;
    u32 refs;
} GcResPersona;
typedef struct GcResRequest
{
    u32 flags;
    u32 state;
    struct HCdvd* cdvd;
    u8 pad_0c[0x104];
    u32 type;
    u32 slot;
    u8 pad_118[0xc];
} GcResRequest;
typedef struct GcResWork
{
    u32 flags;
    void* cardRaster;
    void* miscRaster;
    u32 loadedFlags;
    u32 unused10; // 0x10. Only gcResInit stores 0, nothing reads it
    u32 unused14; // 0x14. Only gcResInit stores 0, nothing reads it
    u32 unused18; // 0x18. Only gcResInit stores 0, nothing reads it
    u8 pad_1c[4];
    void* cardResources[7];        // 0x20
    void* miscResources[2];        // 0x3c
    u32 unused44; // 0x44. Only gcResInit stores 0, nothing reads it
    u32 miscRasterRequestCounter;  // 0x48. A counter, not a count of requests: gcResInit stores 0, a flag-4 reentry of the misc request increments it, and slot-1 raster completion sets it to 1 while the pending bits clear (the pending requests themselves are the 32 separate flags polled elsewhere)
    GcResPair pairs[0x10];         // 0x4c
    GcResPersona personas[0x10];   // 0x18c
    GcResRequest requests[0x20];   // 0x28c
} GcResWork;
typedef char GcResWorkSize[sizeof(GcResWork) == 0x270c ? 1 : -1];

void bseShutdown(void);
void gcResRequestSuitCardTexture(s32 majorId, s32 minorId);
void gcResInit(GcResWork* work);
void gcResLoadResourcePack(void* resourceData);
void gcResUpdate(void);
void gcResShutdown(void);
void gcResReleaseSuitCardTexture(s32 suit, s32 rank);
void gcResRequestMiscCardTexture(void);
void* gcResGetCardRaster(void);
void* gcResGetMiscRaster(void);
void* gcResGetSuitCardRaster(s32 majorId, s32 minorId);
void* gcResGetCardResourceRaster(s32 index);
void* gcResGetMiscResourceRaster(s32 index);

void* gcResGetPersonaCardRaster(u16 id);

typedef enum GcRequestFlags
{
    GC_REQUEST_PENDING = 0x1
} GcRequestFlags;

typedef enum GcResLoadedFlags
{
    GC_RES_LOADED_CARD_RASTER    = 0x1,
    GC_RES_LOADED_MISC_RASTER    = 0x2,
    GC_RES_LOADED_CARD_RESOURCES = 0x4,
    GC_RES_LOADED_MISC_RESOURCES = 0x8
} GcResLoadedFlags;

typedef enum GcSuitRank
{
    GC_SUIT_RANK_SUFFIX_P = 11,
    GC_SUIT_RANK_SUFFIX_N = 12,
    GC_SUIT_RANK_SUFFIX_Q = 13,
    GC_SUIT_RANK_SUFFIX_K = 14
} GcSuitRank;

#endif