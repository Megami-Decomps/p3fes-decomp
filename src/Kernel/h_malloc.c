#include "Kernel/h_malloc.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_cdvd.h"
#include "rw/rwplcore.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "Main/g_data.h"
#include "sceCalls.h"

extern s32 func_0050d3a0(void);

HHeapAlloc* gHeapAllocs; // 007ce04c
u32 gHeapEnd;            // 007ce048
u32 gHeapAllocCount;     // 007ce044
u32 gHeapCursor;         // 007ce040

// FUN_001919c0. Initialize the retail heap allocation table.
void H_Malloc_Init(void* table, u32 size)
{
    u32 i;
    HHeapAlloc* entries;

    gHeapAllocs = (HHeapAlloc*)table;
    gHeapEnd = (u32)table + size;
    gHeapAllocCount = 500;
    entries = (HHeapAlloc*)table;
    for (i = 0; i < gHeapAllocCount; i++)
    {
        entries[i].memory = NULL;
        entries[i].size = 0;
    }
    gHeapCursor = 0;
}

// FUN_00191a10
void H_Free(void* memory)
{
    HHeapAlloc* allocs;
    u32 i;
    u32 count;
    HHeapAlloc* alloc;
    s32 intr;

    if ((u32)memory < (u32)gHeapAllocs)
    {
        RwFree(memory);
    }
    else if (gHeapEnd < (u32)memory)
    {
        RwFree(memory);
    }
    else
    {
        intr = func_0050d3a0();
        allocs = gHeapAllocs;
        i = 0;
        count = gHeapAllocCount;
        while (i < count)
        {
            alloc = &allocs[i];
            if (memory == alloc->memory)
            {
                alloc->memory = NULL;
                alloc->size = 0;
                break;
            }
            i++;
        }
        if (intr != 0)
        {
            func_0050d3f0();
        }
    }
}

/* Inline overlap search: returns the end of the allocation that overlaps [candidate, end), or the candidate unchanged. */
static inline u32 hHeapFindOverlap(u32 candidate, u32 size)
{
    HHeapAlloc* allocs;
    u32 end;
    u32 i;
    u32 count;
    u32 memory;
    u32 length;
    u32 finish;
    HHeapAlloc* alloc;

    allocs = gHeapAllocs;
    end = candidate + size;
    i = 0;
    count = gHeapAllocCount;
    for (; i < count; i++)
    {
        alloc = &allocs[i];
        length = alloc->size;
        if (length != 0)
        {
            memory = (u32)alloc->memory;
            finish = memory + length;
            if (candidate == memory)
            {
                return finish;
            }
            else if (memory < candidate)
            {
                if (candidate < finish)
                {
                    return finish;
                }
            }
            else if (finish < end)
            {
                return finish;
            }
            else if (memory < end)
            {
                return finish;
            }
        }
    }
    return candidate;
}

/* Retail keeps a second copy of the file name and the error format for the slot claim, apart from the ones the allocation checks print
 * (mwcc pools equal literals, so the claim's pair is spelled as statics). */
static const char sClaimFile[] = "h_malloc.c";
static const char sClaimError[] = "malloc error\n";
/* Inline slot claim: records [address, address + size) in the first free table entry. */
static inline void hHeapClaim(u32 address, u32 size)
{
    u32 i;
    HHeapAlloc* entry;
    u32* length;

    i = 0;
    while (i < gHeapAllocCount)
    {
        entry = &gHeapAllocs[i];
        length = &entry->size;
        if (*length == 0)
        {
            entry->memory = (void*)address;
            *length = size;
            return;
        }
        i++;
    }
    printf(sClaimError);
    K_Assert(sClaimFile, 157);
}

// FUN_00191af0
void* H_Malloc(size_t size)
{
    s32 intr;
    u32 candidate;
    u32 alignedSize;
    u32 finish;

    intr = func_0050d3a0();
    alignedSize = (size + 0xf) & ~0xf;
    candidate = (u32)(gHeapAllocs + gHeapAllocCount);
    for (;;)
    {
        finish = hHeapFindOverlap(candidate, alignedSize);
        if (finish == candidate)
        {
            hHeapClaim(finish, alignedSize);
            if (intr != 0)
            {
                func_0050d3f0();
            }
            if (finish + alignedSize >= gHeapEnd)
            {
                printf("malloc error\n");
                K_Assert("h_malloc.c", 213);
            }
            return (void*)finish;
        }
        candidate = finish;
        if (candidate + alignedSize >= gHeapEnd)
        {
            kwlnTaskPrintTrees();
            printf("malloc error\n");
            K_Assert("h_malloc.c", 227);
        }
    }
}
// FUN_00191d10
void* H_Calloc(u32 count, size_t size)
{
    void* memory;

    memory = H_Malloc(size * count);
    memset(memory, 0, size * count);

    return memory;
}

typedef void* (*HmallocAllocator)(u32, u32, u32);
typedef void (*HmallocReleaser)(void*);
typedef s32 (*HmallocStepCallback)(void);

extern u8 D_00846F00[];
#define HMALLOC_ENGINE_ALLOC(count, size, flags) \
    RwCalloc((count), (size), (flags))
#define HMALLOC_ENGINE_FREE(memory) \
    RwFree((memory))
#define HMALLOC_STEP_TABLE ((HmallocStepCallback*)0x005e4d00)
#define HMALLOC_GLOBAL_FLOAT_VALUES ((const f32*)0x007cc0d8)
#define HMALLOC_GLOBAL_IMAGE_VALUES ((const f32*)0x007cc0e0)

extern void RpSkyTexGetTex0(u32 source, void* bytes, u16* header);
extern void func_004d5000(void* packet, u32 size);

extern s32 strcmp(const char* path, const char* name);

static void hmallocInitTilePacket(u32 texture, void* packet, u32 source, s32 a3,
                                  s32 a4, s32 a5, s32 a6, s32 a7, s32 a8,
                                  s32 a9);
static void hmallocEmitCommands(u32 texture, u8* packetOut, u32 sourceBase, s32 sourceStride,
                                s32 destinationX, s32 destinationY, s32 textureWidth,
                                s32 textureHeight, s32 sourceColumn, s32 sourceRow, s32 skipRows);
static void hmallocPackHeader(u64* out, u32 a1, s32 a2, u32 a3, u32 a4,
                              u32 a5, u32 a6);
static void hmallocPackDescriptor(u32* out, u64 address, s32 a2, s32 a3,
                                  s32 a4, s32 a5, s32 a6, u32 a7);
static void hmallocWriteImage(u32* out, u32 image, u32 a2, u32 a3);
static void hmallocWriteTile(u32* out, u32 a1, u32 image, u32 a3);
static void hmallocWriteScale(u32* out, u32 x, u32 y);
static void hmallocWriteSolid(u32* out, u32 value);

// FUN_00191D70
void hmallocPrepareTilePacket(u32 source, u32 owner, s32 tileIndex, s32 tileCount)
{
    u8 headerBytes[4];
    u16 header[2];
    u32 texture;
    u32 tileBytes;

    RpSkyTexGetTex0(source, headerBytes, header);
    texture = header[0] & 0x3fff;
    tileBytes = tileCount * 0x10;
    if (tileBytes < 0x1c1)
    {
        hmallocInitTilePacket(texture, &D_00846F00, owner, 0, 0,
                                tileIndex << 4, tileBytes, 0, 0, 0);
    }
    else
    {
        hmallocInitTilePacket(texture, &D_00846F00, owner, 0, 0,
                                tileIndex << 4, 0x1c0, 0, 0,
                                tileBytes - 0x1c0);
    }
    if (&D_00846F00 != NULL)
    {
        func_004d5000(&D_00846F00, 0x102);
    }
}

// FUN_00191E60
static void hmallocInitTilePacket(u32 texture, void* packet, u32 source, s32 a3,
                                  s32 a4, s32 a5, s32 a6, s32 a7, s32 a8,
                                  s32 a9)
{
    hmallocEmitCommands(texture, packet, source, 0x400, a3, a4, a5, a6,
                        a7, a8, a9);
}

// FUN_00191EC0
static void hmallocEmitCommands(u32 texture, u8* packetOut, u32 sourceBase, s32 sourceStride,
                                s32 destinationX, s32 destinationY, s32 textureWidth,
                                s32 textureHeight, s32 sourceColumn, s32 sourceRow, s32 skipRows)
{
    s32 columns = textureWidth >> 4;
    s32 rows = textureHeight >> 4;
    s32 width;
    u8* packet;
    s32 i;
    s32 count;
    u32 source;
    s32 savedY;
    s32 last;
    s32 stride;
    s32 gapStride;
    savedY = destinationY;
    hmallocPackHeader((u64*)packetOut, 0, 0, 0, 1, 0, 3);
    hmallocPackDescriptor((u32*)(packetOut + 0x10), 0xe, 1, 0, 0, 0, 0, 2);
    width = ((textureWidth + 63) / 64) * 64;
    hmallocWriteImage((u32*)(packetOut + 0x20), texture, width / 64, 0);
    hmallocWriteScale((u32*)(packetOut + 0x30), 16, rows * 16);
    packet = packetOut + 0x40;
    source = sourceBase + (sourceColumn >> 4) * (sourceStride * (rows + (skipRows >> 4)));
    source += sourceStride * (sourceRow >> 4);
    i = 0;
    count = (rows * 1024) / 16;
    stride = sourceStride * rows;
    gapStride = sourceStride * (skipRows >> 4);
    while (i < columns)
    {
        last = (i == columns - 1) ? 1 : 0;
        hmallocPackHeader((u64*)packet, 0, 0, 0, 1, 0, 4);
        hmallocPackDescriptor((u32*)(packet + 0x10), 0xe, 1, 0, 0, 0, 0, 2);
        hmallocWriteTile((u32*)(packet + 0x20), 0, destinationX + i * 16, savedY);
        hmallocWriteSolid((u32*)(packet + 0x30), 0);
        hmallocPackDescriptor((u32*)(packet + 0x40), 0, 0, 2, 0, 0, last, count);
        hmallocPackHeader((u64*)(packet + 0x50), 0, source & 0x0fffffff, 0, 3, 0, count);
        packet += 0x60;
        source += stride;
        source += gapStride;
        i++;
    }
    hmallocPackHeader((u64*)packet, 0, 0, 0, 7, 0, 0);
}

// FUN_00192160
static void hmallocPackHeader(u64* out, u32 a1, s32 a2, u32 a3, u32 a4,
                              u32 a5, u32 a6)
{
    u64 packet;

    packet = ((u64)a1 << 0x3f) |
             ((u64)(u32)(a2 & ~0xf) << 0x20) |
             ((u64)a3 << 0x1f) |
             ((u64)a4 << 0x1c) |
             ((u64)a5 << 0x1a) |
             (u64)a6;
    *out = packet;
}

// FUN_001921D0
static void hmallocPackDescriptor(u32* out, u64 address, s32 a2, s32 a3,
                                   s32 a4, s32 a5, s32 a6, u32 a7)
{
    out[0] = ((u32)a6 << 0xf) | a7;
    out[1] = ((u32)a5 << 0xe) | ((u32)a4 << 0xf) |
             ((u32)a3 << 0x1a) | ((u32)a2 << 0x1c);
    out[2] = (u32)(address & 0xffffffffULL);
    out[3] = (u32)(address >> 0x20);
}

// FUN_00192230
static void hmallocWriteImage(u32* out, u32 image, u32 a2, u32 a3)
{
    u64 value;

    value = ((u64)a3 << 0x38) | ((u64)a2 << 0x30) |
            ((u64)image << 0x20);
    out[0] = (u32)(value & 0xffffffffULL);
    out[1] = (u32)(value >> 0x20);
    out[2] = 0x50;
    out[3] = 0;
}

// FUN_001922A0
static void hmallocWriteTile(u32* out, u32 a1, u32 image, u32 a3)
{
    u64 value;

    value = ((u64)a1 << 0x3b) | ((u64)a3 << 0x30) |
            ((u64)image << 0x20);
    out[0] = (u32)(value & 0xffffffffULL);
    out[1] = (u32)(value >> 0x20);
    out[2] = 0x51;
    out[3] = 0;
}

// FUN_00192310
static void hmallocWriteScale(u32* out, u32 x, u32 y)
{
    u64 value;
    value = ((u64)y << 0x20) | x;
    out[0] = (u32)(value & 0xffffffffULL);
    out[1] = (u32)(value >> 0x20);
    out[2] = 0x52;
    out[3] = 0;
}

// FUN_00192370
static void hmallocWriteSolid(u32* out, u32 value)
{
    u64 packet;
    packet = value;
    out[0] = (u32)(packet & 0xffffffffULL);
    out[1] = 0;
    out[2] = 0x53;
    out[3] = 0;
}

#pragma push
#pragma opt_propagation off
// FUN_001923B0
static void* hmallocUpdateHonpenItemTblDataReadTask(KwlnTask* task)
{
    // Measured: keep the file-size load before the copy arguments (nd 10 -> 0).
    HmallocLoadWork* work;
    work = (HmallocLoadWork*)task->workData;
    switch (work->state)
    {
        case 0:
            work->resourceA = H_Cdvd_Request((void*)"event/itemtbl.bin", 0);
            work->state += 1;
            break;
        case 1:
            if (H_Cdvd_IsFileLoaded(work->resourceA) == 1)
            {
                HCdvd* resource = work->resourceA;
                u32 fileSize = resource->fileSize;
                memcpy(gItemTblFile, resource->fileMemory, fileSize);
                H_Cdvd_Destroy((HCdvd*)work->resourceA);
                work->resourceA = NULL;
                datParseItemTblFile();
                return KWLNTASK_STOP;
            }
            break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_00192480
static void hmallocDestroyHonpenItemTblDataReadTask(KwlnTask* task)
{
    HmallocLoadWork* work;

    work = (HmallocLoadWork*)task->workData;
    if (work->resourceA != NULL)
    {
        H_Cdvd_Destroy((HCdvd*)work->resourceA);
        work->resourceA = NULL;
    }
    HMALLOC_ENGINE_FREE(work);
}

// FUN_001924D0
KwlnTask* hmallocCreateHonpenItemTblDataReadTask(KwlnTask* parent)
{
    void* work;
    KwlnTask* task;

    work = HMALLOC_ENGINE_ALLOC(1, 0xc, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, 0x106f, "HonpenItemTblDataRead", hmallocUpdateHonpenItemTblDataReadTask, hmallocDestroyHonpenItemTblDataReadTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    return task;
}

#pragma push
#pragma opt_propagation off
// FUN_00192570
static void* hmallocUpdateGojitudanItemTblDataReadTask(KwlnTask* task)
{
    // measured: opt_propagation off nd 4 -> 0.
    HmallocLoadWork* work;
    HCdvd* resource;
    u32 fileSize;
    void* destination;

    work = (HmallocLoadWork*)task->workData;
    switch (work->state)
    {
        case 0:
            work->resourceA = H_Cdvd_Request((void*)"event/AEGIS_itemtbl.bin", 0);
            work->resourceB = H_Cdvd_Request((void*)"event/AEGIS_seq.bin", 0);
            work->state += 1;
            break;
        case 1:
            if (H_Cdvd_IsFileLoaded(work->resourceA) == 1 &&
                H_Cdvd_IsFileLoaded(work->resourceB) == 1)
            {
                resource = (HCdvd*)work->resourceA;
                fileSize = resource->fileSize;
                destination = gItemTblFile;
                memcpy(destination, resource->fileMemory, fileSize);
                resource = (HCdvd*)work->resourceB;
                fileSize = resource->fileSize;
                destination = &gCalendarScenarioTable;
                memcpy(destination, resource->fileMemory, fileSize);
                H_Cdvd_Destroy((HCdvd*)work->resourceA);
                work->resourceA = NULL;
                H_Cdvd_Destroy((HCdvd*)work->resourceB);
                work->resourceB = NULL;
                datParseItemTblFile();
                return KWLNTASK_STOP;
            }
            break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_001926A0
static void hmallocDestroyGojitudanItemTblDataReadTask(KwlnTask* task)
{
    HmallocLoadWork* work;

    work = (HmallocLoadWork*)task->workData;
    if (work->resourceA != NULL)
    {
        H_Cdvd_Destroy((HCdvd*)work->resourceA);
        work->resourceA = NULL;
    }
    if (work->resourceB != NULL)
    {
        H_Cdvd_Destroy((HCdvd*)work->resourceB);
        work->resourceB = NULL;
    }
    HMALLOC_ENGINE_FREE(work);
}

// FUN_00192710
KwlnTask* hmallocCreateGojitudanItemTblDataReadTask(KwlnTask* parent)
{
    void* work;
    KwlnTask* task;

    work = HMALLOC_ENGINE_ALLOC(1, 0xc, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, 0x106f, "GojitudanItemTblDataRead", hmallocUpdateGojitudanItemTblDataReadTask, hmallocDestroyGojitudanItemTblDataReadTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    return task;
}


















