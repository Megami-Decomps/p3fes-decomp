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
u32 gHeapAllocSlotCount;     // 007ce044
u32 gHeapInitZero;         // 007ce040

// FUN_001919c0. Initialize the retail heap allocation table.
void H_Malloc_Init(HHeapAlloc* memory, u32 size)
{
    u32 i;

    gHeapAllocs = memory;
    gHeapEnd = (u32)memory + size;
    gHeapAllocSlotCount = 500;
    for (i = 0; i < gHeapAllocSlotCount; i++)
    {
        memory[i].memory = NULL;
        memory[i].size = 0;
    }
    gHeapInitZero = 0;
}

/* Frees a pointer: addresses outside the heap's table-to-end range go to RwFree; inside it, the matching entry of the
 * allocation table is cleared (memory NULL, size 0) with interrupts disabled around the search. */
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
        count = gHeapAllocSlotCount;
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
    count = gHeapAllocSlotCount;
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
    while (i < gHeapAllocSlotCount)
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

/* First-fit heap allocation: rounds the size up to 16 bytes and, with interrupts disabled, scans the allocation table
 * from the end of the table for the first gap that overlaps no entry, records it and returns it; prints 'malloc
 * error' and asserts when the heap end or the table is exhausted. */
// FUN_00191af0
void* H_Malloc(size_t size)
{
    s32 intr;
    u32 candidate;
    u32 alignedSize;
    u32 finish;

    intr = func_0050d3a0();
    alignedSize = (size + 0xf) & ~0xf;
    candidate = (u32)(gHeapAllocs + gHeapAllocSlotCount);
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

extern u8 gMovieUploadDmaChain[];
#define HMALLOC_ENGINE_ALLOC(count, size, flags) \
    RwCalloc((count), (size), (flags))
#define HMALLOC_ENGINE_FREE(memory) \
    RwFree((memory))
#define HMALLOC_STEP_TABLE ((HmallocStepCallback*)0x005e4d00)
#define HMALLOC_GLOBAL_FLOAT_VALUES ((const f32*)0x007cc0d8)
#define HMALLOC_GLOBAL_IMAGE_VALUES ((const f32*)0x007cc0e0)

extern void RpSkyTexGetTex0(RwRaster* raster, void* bytes, u16* header);
extern void func_004d5000(void* packet, u32 size);

extern s32 strcmp(const char* path, const char* name);

static void gsBuildTextureUploadFixedStride(u32 texture, void* packet, void* source, s32 destinationX,
                                  s32 destinationY, s32 textureWidth, s32 textureHeight, s32 sourceColumn, s32 sourceRow,
                                  s32 skipRows);
/* The A+D register addresses the image upload chain writes (the address half of each packed register word). Names and evidence: the w6-sys enum proposals. */
typedef enum GsRegisterAddress
{
    GS_REG_BITBLTBUF = 0x50, /* gsPackBitbltBuf: destination base / width / format at bits 32 / 48 / 56, as in the GS BITBLTBUF layout */
    GS_REG_TRXPOS = 0x51,    /* gsPackTrxPos: destination x at bit 32, y at bit 48, direction at bit 59 */
    GS_REG_TRXREG = 0x52,    /* gsPackTrxReg: width and height */
    GS_REG_TRXDIR = 0x53     /* gsPackTrxDir: 0 = host to local */
} GsRegisterAddress;

/* The `id` of gsPackDmaTag (the DMAtag ID field): the chain heads and the per-column register blocks are CNT (the data follows the tag), the pixel data is REF, the chain ends with END. */
typedef enum DmaTagId
{
    DMATAG_ID_CNT = 1,
    DMATAG_ID_REF = 3,
    DMATAG_ID_END = 7
} DmaTagId;

static void gsBuildTextureUploadPacket(u32 destBase, u8* chain, void* pixels, s32 sourceStride,
                                s32 destinationX, s32 destinationY, s32 textureWidth,
                                s32 textureHeight, s32 sourceColumn, s32 sourceRow, s32 skipRows);
static void gsPackDmaTag(u64* out, u32 spr, s32 address, u32 irq, u32 id,
                              u32 pce, u32 qwc);
static void gsPackGifTag(u32* out, u64 regs, s32 nreg, s32 flg,
                                  s32 prim, s32 pre, s32 eop, u32 nloop);
static void gsPackBitbltBuf(u32* out, u32 destBase, u32 destWidth, u32 destFormat);
static void gsPackTrxPos(u32* out, u32 direction, u32 destX, u32 destY);
static void gsPackTrxReg(u32* out, u32 width, u32 height);
static void gsPackTrxDir(u32* out, u32 direction);

/* Uploads the decoded movie frame to the render target's GS texture: reads the raster's TEX0 base, builds the DMA
 * chain for columns x rows blocks of 16 pixels (at most 448 lines) in gMovieUploadDmaChain and sends it. */
// FUN_00191D70
void gsUploadRasterTiles(RwRaster* raster, void* pixels, s32 columns, s32 rows)
{
    u8 headerBytes[4];
    u16 header[2];
    u32 textureBase;
    u32 tileBytes;

    RpSkyTexGetTex0(raster, headerBytes, header);
    textureBase = header[0] & 0x3fff;
    tileBytes = rows * 0x10;
    if (tileBytes < 0x1c1)
    {
        gsBuildTextureUploadFixedStride(textureBase, &gMovieUploadDmaChain, pixels, 0, 0,
                                columns << 4, tileBytes, 0, 0, 0);
    }
    else
    {
        gsBuildTextureUploadFixedStride(textureBase, &gMovieUploadDmaChain, pixels, 0, 0,
                                columns << 4, 0x1c0, 0, 0,
                                tileBytes - 0x1c0);
    }
    if (&gMovieUploadDmaChain != NULL)
    {
        func_004d5000(&gMovieUploadDmaChain, 0x102);
    }
}

// FUN_00191E60
static void gsBuildTextureUploadFixedStride(u32 texture, void* packet, void* source, s32 destinationX,
                                  s32 destinationY, s32 textureWidth, s32 textureHeight, s32 sourceColumn, s32 sourceRow,
                                  s32 skipRows)
{
    gsBuildTextureUploadPacket(texture, packet, source, 0x400, destinationX, destinationY, textureWidth, textureHeight,
                        sourceColumn, sourceRow, skipRows);
}

/* Writes the DMA chain of a GS host-to-local image transfer: a head with the destination buffer and transfer size,
 * then one block per 16-pixel column (position, direction, IMAGE tag and a reference to the pixel data), and an end
 * tag. */
// FUN_00191EC0
static void gsBuildTextureUploadPacket(u32 destBase, u8* chain, void* pixels, s32 sourceStride,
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
    gsPackDmaTag((u64*)chain, 0, 0, 0, DMATAG_ID_CNT, 0, 3);
    gsPackGifTag((u32*)(chain + 0x10), 0xe, 1, 0, 0, 0, 0, 2);
    width = ((textureWidth + 63) / 64) * 64;
    gsPackBitbltBuf((u32*)(chain + 0x20), destBase, width / 64, 0);
    gsPackTrxReg((u32*)(chain + 0x30), 16, rows * 16);
    packet = chain + 0x40;
    source = (u32)pixels + (sourceColumn >> 4) * (sourceStride * (rows + (skipRows >> 4)));
    source += sourceStride * (sourceRow >> 4);
    i = 0;
    count = (rows * 1024) / 16;
    stride = sourceStride * rows;
    gapStride = sourceStride * (skipRows >> 4);
    while (i < columns)
    {
        last = (i == columns - 1) ? 1 : 0;
        gsPackDmaTag((u64*)packet, 0, 0, 0, DMATAG_ID_CNT, 0, 4);
        gsPackGifTag((u32*)(packet + 0x10), 0xe, 1, 0, 0, 0, 0, 2);
        gsPackTrxPos((u32*)(packet + 0x20), 0, destinationX + i * 16, savedY);
        gsPackTrxDir((u32*)(packet + 0x30), 0);
        gsPackGifTag((u32*)(packet + 0x40), 0, 0, 2, 0, 0, last, count);
        gsPackDmaTag((u64*)(packet + 0x50), 0, source & 0x0fffffff, 0, DMATAG_ID_REF, 0, count);
        packet += 0x60;
        source += stride;
        source += gapStride;
        i++;
    }
    gsPackDmaTag((u64*)packet, 0, 0, 0, DMATAG_ID_END, 0, 0);
}

// FUN_00192160
static void gsPackDmaTag(u64* out, u32 spr, s32 address, u32 irq, u32 id,
                              u32 pce, u32 qwc)
{
    u64 packet;

    packet = ((u64)spr << 0x3f) |
             ((u64)(u32)(address & ~0xf) << 0x20) |
             ((u64)irq << 0x1f) |
             ((u64)id << 0x1c) |
             ((u64)pce << 0x1a) |
             (u64)qwc;
    *out = packet;
}

// FUN_001921D0
static void gsPackGifTag(u32* out, u64 regs, s32 nreg, s32 flg,
                                   s32 prim, s32 pre, s32 eop, u32 nloop)
{
    out[0] = ((u32)eop << 0xf) | nloop;
    out[1] = ((u32)pre << 0xe) | ((u32)prim << 0xf) |
             ((u32)flg << 0x1a) | ((u32)nreg << 0x1c);
    out[2] = (u32)(regs & 0xffffffffULL);
    out[3] = (u32)(regs >> 0x20);
}

// FUN_00192230
static void gsPackBitbltBuf(u32* out, u32 destBase, u32 destWidth, u32 destFormat)
{
    u64 value;

    value = ((u64)destFormat << 0x38) | ((u64)destWidth << 0x30) |
            ((u64)destBase << 0x20);
    out[0] = (u32)(value & 0xffffffffULL);
    out[1] = (u32)(value >> 0x20);
    out[2] = GS_REG_BITBLTBUF;
    out[3] = 0;
}

// FUN_001922A0
static void gsPackTrxPos(u32* out, u32 direction, u32 destX, u32 destY)
{
    u64 value;

    value = ((u64)direction << 0x3b) | ((u64)destY << 0x30) |
            ((u64)destX << 0x20);
    out[0] = (u32)(value & 0xffffffffULL);
    out[1] = (u32)(value >> 0x20);
    out[2] = GS_REG_TRXPOS;
    out[3] = 0;
}

// FUN_00192310
static void gsPackTrxReg(u32* out, u32 width, u32 height)
{
    u64 value;
    value = ((u64)height << 0x20) | width;
    out[0] = (u32)(value & 0xffffffffULL);
    out[1] = (u32)(value >> 0x20);
    out[2] = GS_REG_TRXREG;
    out[3] = 0;
}

// FUN_00192370
static void gsPackTrxDir(u32* out, u32 direction)
{
    u64 packet;
    packet = direction;
    out[0] = (u32)(packet & 0xffffffffULL);
    out[1] = 0;
    out[2] = GS_REG_TRXDIR;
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
                u32 fileSize = resource->request.fileSize;
                memcpy(gItemTblFile, resource->request.fileMemory, fileSize);
                H_Cdvd_Destroy(work->resourceA);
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
        H_Cdvd_Destroy(work->resourceA);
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
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "HonpenItemTblDataRead", hmallocUpdateHonpenItemTblDataReadTask, hmallocDestroyHonpenItemTblDataReadTask, work);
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
    // This variant loads both event/AEGIS_itemtbl.bin and event/AEGIS_seq.bin (the sequence is copied to gCalendarScenarioTable); the task name
    // (GojitudanItemTblDataRead) does not claim exclusivity.
    HmallocLoadWork* work;
    HCdvd* resource;
    u32 fileSize;
    void* destination;

    work = (HmallocLoadWork*)task->workData;
    switch (work->state)
    {
        case 0:
            work->resourceA = H_Cdvd_Request((void*)"event/AEGIS_itemtbl.bin", 0);
            work->scenarioSeqRequest = H_Cdvd_Request((void*)"event/AEGIS_seq.bin", 0);
            work->state += 1;
            break;
        case 1:
            if (H_Cdvd_IsFileLoaded(work->resourceA) == 1 &&
                H_Cdvd_IsFileLoaded(work->scenarioSeqRequest) == 1)
            {
                resource = work->resourceA;
                fileSize = resource->request.fileSize;
                destination = gItemTblFile;
                memcpy(destination, resource->request.fileMemory, fileSize);
                resource = work->scenarioSeqRequest;
                fileSize = resource->request.fileSize;
                destination = &gCalendarScenarioTable;
                memcpy(destination, resource->request.fileMemory, fileSize);
                H_Cdvd_Destroy(work->resourceA);
                work->resourceA = NULL;
                H_Cdvd_Destroy(work->scenarioSeqRequest);
                work->scenarioSeqRequest = NULL;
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
        H_Cdvd_Destroy(work->resourceA);
        work->resourceA = NULL;
    }
    if (work->scenarioSeqRequest != NULL)
    {
        H_Cdvd_Destroy(work->scenarioSeqRequest);
        work->scenarioSeqRequest = NULL;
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
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "GojitudanItemTblDataRead", hmallocUpdateGojitudanItemTblDataReadTask, hmallocDestroyGojitudanItemTblDataReadTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    return task;
}


















