#ifndef H_SFD_ASYNC_H
#define H_SFD_ASYNC_H

#include "type.h"

struct HSfdAsyncEntry;
typedef struct RwStream RwStream;

/* Queues an async load. Retail callers pass 12 arguments: eight in registers and four in stack slots; the
 * source file name and the line number are the last two (the callee reads neither). */
struct HSfdAsyncEntry* hsfdAsyncRequest(s32 kind, const char* resourceName, const char* path,
                                     s32 requestFlags, RwStream* sourceStream, void* buffer,
                                     s32 byteCount, const char* cacheName,
                                     void* animationParam, void* result3,
                                     const char* file, s32 line);
void* hsfdAsyncTakeResult(struct HSfdAsyncEntry* entry, u32* wasReady, RwStream** sourceStream);

#endif
