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

#endif