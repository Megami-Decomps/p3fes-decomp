#include "h_dbprt.h"
#include "include_asm.h"
#include "h_sfd_async.h"
#include "h_cdvd.h"
#include "Kernel/Kwln/kwln.h"
#include "temporary.h"
#include "Camp/_h_camp_persona.h"
#include "g_flags.h"
#include "h_chrdsp.h"
#include "Main/g_data.h"
extern s32 printf(const char* format, ...);
extern s32 strcmp(const char* lhs, const char* rhs);
#include "h_pad.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/h_malloc.h"
#include "Kosaka/k_assert.h"
#include "sceCalls.h"
extern s32 func_0050d3a0(void);
extern void func_00520748(void* memory);
extern void* func_00520728(size_t size);
static u32 sRwAllocationCount;
static u32 sRwCallocCount;
static u32 sRwReallocCount __attribute__((section(".sdata")));
static u32 sRwAllocationHint;
static RwMemoryFunctions sRwMemoryFunctions;

/* Frees a RenderWare allocation: reads its size from the header before the block, lowers the live byte count, clears
 * the memory when the allocation hint is set and releases it with interrupts disabled. */
// FUN_00103D00
void H_ChkMem_RwFreeRaw(void* memory)
{
    HPadRwAllocation* allocation;
    u32 size;
    u32 hint;
    s32 intrState;

    if (memory == NULL)
    {
        return;
    }

    allocation = (HPadRwAllocation*)memory - 1;
    size = allocation->size;
    hint = allocation->hint;
    gRwAllocatedBytes -= size;
    intrState = func_0050d3a0();
    if (hint != 0)
    {
        memset(allocation, 0, size);
    }
    func_00520748(allocation);
    if (intrState != 0)
    {
        func_0050d3f0();
    }
}


/* W389 residual: callee-saved register-coloring cycle (retail keeps intrState in $s1/copySize in $s0; candidate swaps them). Baseline nd=6/object=228/window=240; propagation off worsened nd=13, the other singles and all pairs were neutral; declaration and type swaps were neutral. */


// Previous body omitted retail's debug-name checks (two kwlnTaskGetUpdating
// + strcmp guards bracketing the allocation) and the interrupt-disable
// pair around H_ChkMem_RwAllocateRaw. That callee was also missing its real
// second parameter (hint) - added as an unused param (its body never
// reads it) since the caller passes it in $a1 per retail. obj 88B->312B/
// 320B; residual is a small OR-condition register-choice floor.

/* Allocates a RenderWare block with a 16-byte header (size, serial, hint): counts the bytes, allocates with
 * interrupts disabled and prints a banner and asserts when it fails (returns NULL instead when FLG_SFD_ALLOC_MAY_FAIL
 * is set). */
// FUN_00103DA0
void* H_ChkMem_RwAllocateRaw(size_t size, RwUInt32 hint)
{
    HPadRwAllocation* allocation;
    s32 intrState;

    if (size == 0xAC)
    {
        printf("hit\n");
    }

    gRwAllocatedBytes += size;
    intrState = func_0050d3a0();
    allocation = (HPadRwAllocation*)func_00520728(size + sizeof(HPadRwAllocation));
    if (intrState != 0)
    {
        func_0050d3f0();
    }

    if ((u32)allocation == 0x014CCBC8)
    {
        printf("CHECK !!\n");
    }
    if (allocation == NULL)
    {
        printf("**** **** **** **** **** ****\n");
        printf("**** **** **** **** **** ****\n");
        printf("**** **** **** **** **** ****\n");
        printf("**** **** **** **** **** ****\n");
        printf("**** malloc ERROR %X[%X] ***\n", size, gRwAllocatedBytes);
        printf("**** **** **** **** **** ****\n");
        printf("**** **** **** **** **** ****\n");
        printf("**** **** **** **** **** ****\n");
        printf("**** **** **** **** **** ****\n");
        if (datGetFlag(FLG_SFD_ALLOC_MAY_FAIL) != 0)
        {
            return NULL;
        }

        K_Assert("h_chkmem.c", 671);
        return NULL;
    }

    allocation->size = size;
    sRwAllocationCount++;
    allocation->serial = sRwAllocationCount;
    allocation->hint = sRwAllocationHint;
    return allocation + 1;
}

/* Select the copy bound as one value; this keeps the retail saved-register lifetimes (nd 6 -> 0). */
// FUN_00103F50
void* H_ChkMem_RwRealloc(void* memory, RwUInt32 newSize, RwUInt32 hint)
{
    void* reallocated;
    size_t copySize;
    const HPadRwAlignedPrefix* prefix;
    s32 intrState;
    RwUInt32 mallocHint;
    mallocHint = hint;
    intrState = func_0050d3a0();
    if (memory == NULL)
    {
        reallocated = H_ChkMem_RwMalloc(newSize, mallocHint);
    }
    else
    {
        prefix = (const HPadRwAlignedPrefix*)memory - 1;
        /* Retail bounds the copy using the saved allocation address, not the raw header size. */
        copySize = (size_t)(uintptr_t)prefix->allocation;
        copySize = newSize < copySize ? newSize : copySize;
        reallocated = H_ChkMem_RwMalloc(newSize, mallocHint);
        memcpy(reallocated, memory, copySize);
        H_ChkMem_RwFree(memory);
        sRwReallocCount++;
    }

    if (intrState != 0)
    {
        func_0050d3f0();
    }
    return reallocated;
}

#pragma optimization_level 2
// FUN_00104040 MATCHING
void* H_ChkMem_RwCalloc(RwUInt32 elementCount, RwUInt32 elementSize, RwUInt32 hint)
{
    void* memory;
    RwUInt32 size;
    s32 intrState;

    intrState = func_0050d3a0();
    size = elementSize * elementCount;
    if ((memory = H_ChkMem_RwMalloc(size, hint)) != NULL)
    {
        memset(memory, 0, size);
        sRwCallocCount++;
    }
    if (intrState != 0)
    {
        func_0050d3f0();
    }
    return memory;
}



/* W389 pragma: opt_propagation off; without nd=1000/object=1500, with nd=966/object=1468; window=1536. */
// FUN_001040F0
RwMemoryFunctions* H_ChkMem_GetRwMemoryFunctions(void)
{
    sRwMemoryFunctions.RwMalloc = H_ChkMem_RwMalloc;
    sRwMemoryFunctions.RwFree = H_ChkMem_RwFree;
    sRwMemoryFunctions.RwRealloc = H_ChkMem_RwRealloc;
    sRwMemoryFunctions.RwCalloc = H_ChkMem_RwCalloc;
    return &sRwMemoryFunctions;
}

/* W389 residual: stack-address scheduling (candidate materializes sp+0x60 then adds character; retail adds character to sp then applies +0x60). Baseline nd=7/object=416 at the window; loop-invariants/common-subs exceeded the window (nd=314/424 and 261/428), other singles and all pairs were neutral. Volatile-cast and integer-address spellings stayed nd=7; array indexing regressed to nd=125/object=412 and was reverted. */
// FUN_00104140
void* H_ChkMem_RwMalloc(RwUInt32 size, RwUInt32 hint)
{
    HPadRwAllocation* allocation;
    u8* alignmentBase;
    u8* alignedMemory;
    s32 intrState;

    if (kwlnTaskGetUpdating() != NULL) {
        if (strcmp("H_CutInDraw", (const char*)kwlnTaskGetUpdating()) == 0) {
            /* The third size test repeats the first one; retail keeps it as a
             * dead copy (dds-decomp "dead code that retail still shows"). */
            if (size == 0x27d8 || size == 0x1fe0 || size == 0x27d8) {
                printf("hit\n");
            }
        }
    }

    intrState = func_0050d3a0();
    allocation = (HPadRwAllocation*)H_ChkMem_RwAllocateRaw(size + 0x14, hint);
    if (allocation == NULL) {
        if (intrState != 0) {
            func_0050d3f0();
        }
        return NULL;
    }

    allocation[-1].alignment = 16;
    alignmentBase = (u8*)&allocation->alignment;
    alignedMemory = alignmentBase + (16 - ((uintptr_t)alignmentBase & 0xF));
    *(void**)(alignedMemory - sizeof(void*)) = allocation;

    if (intrState != 0) {
        func_0050d3f0();
    }

    if (kwlnTaskGetUpdating() != NULL) {
        if (size == 0x50) {
            strcmp("psModel", (const char*)kwlnTaskGetUpdating());
        }
    }

    return alignedMemory;
}


// FUN_00104280
void H_ChkMem_RwFree(void* memory)
{
    s32 intrState;
    HPadRwAlignedPrefix* prefix;

    if (memory != NULL)
    {
        intrState = func_0050d3a0();
        prefix = (HPadRwAlignedPrefix*)memory - 1;
        H_ChkMem_RwFreeRaw(prefix->allocation);
        if (intrState != 0)
        {
            func_0050d3f0();
        }
    }
}
