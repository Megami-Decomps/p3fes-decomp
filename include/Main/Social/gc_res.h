#ifndef MAIN_SOCIAL_GC_RES_H
#define MAIN_SOCIAL_GC_RES_H

#include "Utils.h"
void bseShutdown(void);
void gcResRequestSuitCardTexture(s32 majorId, s32 minorId);
void gcResInit(void* work);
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