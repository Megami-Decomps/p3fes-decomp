#ifndef H_SFD_ASYNC_H
#define H_SFD_ASYNC_H

#include "type.h"

struct HSfdAsyncEntry;
typedef struct RwStream RwStream;

/* The `kind` of hsfdAsyncRequest (HSfdAsyncEntry::kind): which reader the worker thread runs on the source (hsfdAsyncWorkerMain, h_sfdply.c).
 * Names and evidence: the w6-sys enum proposals and their review (docs/notes/recovery-inventory-64.md). Kinds 3 .. 6 and 9 are low: no caller of the tree passes them. */
typedef enum HSfdAsyncKind
{
    HSFD_ASYNC_TEXTURE = 0,            /* RwTextureRead(name); 57 of the 68 hsfdAsyncRequest callers */
    HSFD_ASYNC_WORLD = 1,              /* Provisional name: "world" is read from the callers' variable name (k_fldrc.c worldReaders); the reader func_00490050 is unnamed. func_00490050(source), a stream reader; the callers are k_fldrc.c `worldReaders` */
    HSFD_ASYNC_CLUMP = 2,              /* RpClumpStreamRead(source); hsfdAsyncTakeResult updates the clump frame; mdlManager.c clumpRequest, k_fldrc.c clumpReaders */
    HSFD_ASYNC_KIND_3 = 3,             /* Neutral name (low): would be medium with a caller that passes kind 3 (none in the tree): reader func_004b69b0(name). */
    HSFD_ASYNC_KIND_4 = 4,             /* Neutral name (low): would be medium with a caller that passes kind 4 (none): RwStreamRead into a buffer, falls into kind 5. */
    HSFD_ASYNC_KIND_5 = 5,             /* Neutral name (low): would be medium with a caller that passes kind 5 (none): reader func_00464540(source). */
    HSFD_ASYNC_KIND_6 = 6,             /* Neutral name (low): would be medium with a caller that passes kind 6 (none): reader func_0048d960(name). */
    HSFD_ASYNC_ANIMATION = 7,          /* Provisional name: "animation" is inferred from the callers (mdlManager.c blendRequest / trackRequests); the reader func_004b79d0 is unnamed. func_004b79d0(param, source); mdlManager.c blendRequest / trackRequests */
    HSFD_ASYNC_TEXTURE_DICTIONARY = 8, /* RwTexDictionaryStreamRead(source); mdlManager.c textureRequest */
    HSFD_ASYNC_KIND_9 = 9              /* Neutral name (low): would be medium with a caller that passes kind 9 (none): reader func_004b45b0(0, source). */
} HSfdAsyncKind;

/* HSfdAsyncEntry::state (hsfdAsyncRequest .. hsfdAsyncStepQueue .. hsfdAsyncTakeResult). */
typedef enum HSfdAsyncState
{
    HSFD_ASYNC_STATE_NEW = 0,       /* hsfdAsyncRequest stores 0; hsfdAsyncStepQueue starts the cdvd request (when it has a path) or hands a pathless entry to the worker */
    HSFD_ASYNC_STATE_WAIT_FILE = 1, /* set after H_Cdvd_Request; hsfdAsyncStepQueue waits for H_Cdvd_IsFileLoaded */
    HSFD_ASYNC_STATE_WORKER = 2,    /* set when the queue slot is armed and the worker woken; hsfdAsyncStepQueue only ages the entry */
    HSFD_ASYNC_STATE_DONE = 3       /* the worker sets it after the read; hsfdAsyncTakeResult requires it before it returns the result */
} HSfdAsyncState;

/* Queues an async load. Retail callers pass 12 arguments: eight in registers and four in stack slots; the
 * source file name and the line number are the last two (the callee reads neither). */
struct HSfdAsyncEntry* hsfdAsyncRequest(s32 kind, const char* resourceName, const char* path,
                                     s32 requestFlags, RwStream* sourceStream, void* buffer,
                                     s32 byteCount, const char* cacheName,
                                     void* animationParam, void* result3,
                                     const char* file, s32 line);
void* hsfdAsyncTakeResult(struct HSfdAsyncEntry* entry, u32* wasReady, RwStream** sourceStream);

#endif
