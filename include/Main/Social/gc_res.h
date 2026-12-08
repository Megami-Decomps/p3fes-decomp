#ifndef MAIN_SOCIAL_GC_RES_H
#define MAIN_SOCIAL_GC_RES_H

#include "Utils.h"
void bseShutdown(void);
void gcResRequestSuitCardTexture(s32 majorId, s32 minorId);
void gcResInit(void* work);
void func_0021b4a0(void* resourceData);
void gcResUpdate(void);
void func_0021a1b0(void);
void gcResReleaseSuitCardTexture(s32 suit, s32 rank);
void gcResRequestMiscCardTexture(void);
void* func_0021a3a0(void);
void* func_0021a410(void);
void* func_0021a480(s32 majorId, s32 minorId);
void* func_0021b3a0(s32 index);
void* func_0021b420(s32 index);

void* func_0021a590(u16 id);

#endif