#ifndef H_MALLOC_H
#define H_MALLOC_H

#include "Utils.h"
#include "h_cdvd.h"
typedef struct HHeapAlloc
{
    void* memory;
    u32 size;
} HHeapAlloc;
extern HHeapAlloc* gHeapAllocs; // 007ce04c
extern u32 gHeapEnd;            // 007ce048
extern u32 gHeapAllocCount;     // 007ce044
extern u32 gHeapCursor;         // 007ce040

typedef void (*HFreeCallback)(void* memory);

// 12 bytes (0x0c). Work data shared by the deferred CDVD load tasks.
typedef struct HmallocLoadWork
{
    u32 state;          // 0x00
    HCdvd* resourceA;   // 0x04. CDVD request of the item table (the Answer's item table in the paired task)
    HCdvd* secondRequest;   // 0x08. Second request for the paired load task // Provisional name: `secondRequest` is a positional word; whether the pair has a better role name (archive / payload) is open
} HmallocLoadWork;

typedef char HmallocLoadWork_size_must_be_0x0c[sizeof(HmallocLoadWork) == 0x0c ? 1 : -1];


/* The two deferred-load tasks (CDVD requests for the setup screens): h_fileSetup's step tables hold their addresses. */
struct KwlnTask* hmallocCreateHonpenItemTblDataReadTask(struct KwlnTask* parent);
struct KwlnTask* hmallocCreateGojitudanItemTblDataReadTask(struct KwlnTask* parent);

void H_Free(void* memory);
void* H_Malloc(size_t size);
void* H_Calloc(u32 count, size_t size);
void H_Malloc_Init(HHeapAlloc* memory, u32 size);

#endif