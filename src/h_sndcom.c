#include "h_pad.h"
#include "include_asm.h"
#include "h_sfd_async.h"
#include "h_maestro.h"
#include "tmx.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "rw/rt2danim.h"
#include "h_cdvd.h"
#include "rw/rwcore.h"
#include "temporary.h"
#include "sce/eeregs.h"
#include "uttmx.h"
#include "h_sndcom.h"



extern void H_Maestro_00111c50(KwlnTask* hmaestroTask);
extern void* RwStreamClose(RwStream* stream, void* param_2);
extern void FUN_004d5e90(void);

/* Rt2dMaestro, partial: only the animation pointer is read here. */
struct Rt2dMaestro
{
    u8 unk_00[8];
    void* animation;    /* 0x08 */
};

/* One 0x12-byte frame record of a Maestro effect archive; type -1 ends an effect, -2 ends the table. */

/* Runtime resource of a Maestro effect; the low byte of flags is its mode. */





extern MaestroRenderNode* DAT_007cdf3c_sda __attribute__((section(".sdata")));
extern const char* H_Cdvd_ArchiveEntryName(HCdvd* cdvd, s32 entryIndex);
extern void func_00102720(const char* path, const void* archive);
/* 0x2a bytes. Per-effect header at the start of each effect archive file. */
#include "Kernel/Kwln/kwln.h"
#include "Script/scrTraceCode.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "h_sfdply.h"
#include "rw/rwplcore.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
#define HSFD_TABLE(base, index) ((u8*)(base) + ((index) * 0x28))
extern void func_00110650(void* view, s32 from, s32 to);
extern void* func_0050b690(s32 mode, u32 size, s32 address);
extern void func_0050b710(void* address);
extern s32 func_0051dbc0(s32 command, ...);
extern s32 func_0051dc70(s32 kind, s32 id, ...);
extern s32 func_0051ddf0(s32 kind, s32 id, ...);
#define HSFD_ENTRY_COUNT 256
#define HSFD_QUEUE_COUNT 1
#define HSFD_DECODE_SLOTS 6
#define HSFD_STREAM_HINT rwMEMHINTDUR_GLOBAL
typedef struct HSfdQueueSlot HSfdQueueSlot;
typedef struct HSfdAsyncEntry HSfdAsyncEntry;
typedef struct HSfdImage
{
    u32 type;
    u32 width;
    u32 height;
    u32 depth;
    u32 stride;
    u8* pixels;
    u8* palette;
} HSfdImage;
// Three paths per decoder file: input, intermediate and output payloads
typedef struct HSfdFileEntry
{
    const char* path[3];
} HSfdFileEntry;
extern HSfdFileEntry D_005D53A0[];
extern u8 D_00823650[];
typedef struct HSfdDecodeSlot
{
    s16 state;
    s16 padding02;
    HCdvd* request;
    s16 fileIndex;
    s16 index;
    s32 queueHandle;       // 0x0C
    s32 outputHandle;      // 0x10
    s32 decodeHandle;      // 0x14
    s32 status;            // 0x18
    void* input;           // 0x1C
    u32 inputSize;         // 0x20
    void* intermediate;    // 0x24
    u32 intermediateSize;  // 0x28
    void* output;          // 0x2C
    u32 outputSize;        // 0x30
    void* resource;        // 0x34
    void* aux;             // 0x38
    void* sourceData;      // 0x3C
    s32 completion;        // 0x40
} HSfdDecodeSlot;
struct HSfdQueueSlot
{
    s16 state;
    s16 padding02;
    HSfdAsyncEntry* entry;
};
struct HSfdAsyncEntry
{
    HSfdAsyncEntry* next;
    HSfdQueueSlot* queue;
    void* source;
    void* resultC;
    void* resultD;
    void* resultE;
    void* resultF;
    void* resultG;
    u8 reserved20[4];
    char name[128];
    char path[128];
    char cacheName[128];
    s32 state;
    s32 requestFlags;
    s32 kind;
    HCdvd* request;
    void* result0;
    void* result1;
    s32 byteCount;
    void* buffer;
    void* result2;
    void* result3;
    void* result4;
    s16 age;
    u16 padding1D2;
    void* result5;
    u32 padding1D8;
};
typedef struct HSfdQueueEntry
{
    HSfdAsyncEntry* next;
    HSfdQueueSlot* queue;
    u8 reserved08[0x1d0];
} HSfdQueueEntry;
static HSfdDecodeSlot sSfdDecodeSlots[HSFD_DECODE_SLOTS];
typedef struct HSfdCueEntry
{
    s32 active;
    s16 bank;
    s16 reserved6;
    s32 param;
} HSfdCueEntry;
static HSfdCueEntry sSfdCueTable[8];
static const char* const sSfdDecodePaths[] = // 005d53a0
{
    "sound/BSE.hd", "sound/BSE.bd", "sound/BSE.sq",
    "sound/spu/comse.hd", "sound/spu/comse.bd", "sound/spu/comse.sq",
    "sound/spu/bse.hd", "sound/spu/bse.bd", "sound/spu/bse.sq"
};
typedef struct HSfdDmaDescriptor
{
    const void* src;
    void* dst;
    u32 size;
    u32 mode;
} HSfdDmaDescriptor;
static HSfdDmaDescriptor sSfdDmaDescriptor;
extern void func_0051e028(s32 outputHandle, s32 channel, s32 count, s32 value);
extern s32 func_0051df58(s32 outputHandle, s32 channel, s32 count, s32 value, ...);
extern void FUN_0051deb0(u32 channel, void* handle);
extern void FUN_0051dd48(u32 channel, void* handle);
typedef struct EeThreadStatus
{
    s32 status;
    u8 reserved4[0x2C];
} EeThreadStatus;
extern void* RwStreamOpen(s32 source, s32 mode, void* stream);
extern s32 RwStreamRead(void* stream, void* dst, u32 bytes);
extern HSfdImage* func_004cbe00(u32 width, u32 height, u32 bits);
extern void func_004cbf20(HSfdImage* image);
extern void FlushCache(s32 mode);




// FUN_0010CCE0
s32 func_0010cce0(void* dst, const void* src, s32 size)
{
    s32 dmaId;
    s32 status;

    if (size <= 0)
    {
        return 0;
    }

    sSfdDmaDescriptor.src = src;
    sSfdDmaDescriptor.dst = dst;
    sSfdDmaDescriptor.size = size;
    sSfdDmaDescriptor.mode = 0;

    FlushCache(0);
    dmaId = sceSifSetDma(&sSfdDmaDescriptor, 1);
    if (dmaId == 0)
    {
        K_Assert("h_sndcom.c", 0x107);
    }

    do
    {
        status = sceSifDmaStat(dmaId);
    } while (status >= 0);

    do
    {
        status = sceSifDmaStat(dmaId);
    } while (status > 0 || status == 0);

    return size;
}

/* measured: func_0010cdd0 needs opt_propagation off and opt_common_subs off (retail rematerializes the slot base and keeps the signed index and size snapshots; P4 twin sdkSndUpdateDecodeSlots). */
/* measured: func_0010cdd0 needs opt_propagation off and opt_common_subs off (retail rematerializes the slot base and keeps the signed index and size snapshots; P4 twin sdkSndUpdateDecodeSlots). */
#pragma push
/* measured: func_0010cdd0 needs opt_propagation off and opt_common_subs off (retail rematerializes the slot base and keeps the signed index and size snapshots; P4 twin sdkSndUpdateDecodeSlots).
 * Residual: 29 edits at 581/581 instructions. The exact form (0 edits, verify MATCH) also needs two spellings the plausibility gate bans:
 * `slot = (HSfdDecodeSlot*)((u8*)slotBase + slotIndex * sizeof(HSfdDecodeSlot))` for the loop-top slot (`&slotBase[slotIndex]` leaves 5 edits) and
 * an `s32 size` passed as `(u32*)&size` (retail's size is signed: the case-8 rounding is a signed divide, and an `s32` size schedules the
 * `lw $a2, 0xBC($sp)` reloads after the other argument moves; `H_Cdvd_CacheFindFile` takes `u32*`, so a plain `s32` does not compile). */
#pragma opt_propagation off
/* Removing this loses FUN_0010CDD0 (NONMATCHING nd105 -> NONMATCHING nd1355) - measured. */
#pragma opt_common_subs off
// FUN_0010CDD0 NONMATCHING
void func_0010cdd0(void)
{
    u32 size;
    s16 fileIndex;
    HSfdFileEntry* fileEntry;
    s16 i;
    s32 slotIndex;
    HSfdDecodeSlot* slot;

    for (i = 0; (slotIndex = i) < HSFD_DECODE_SLOTS; i++)
    {
        HSfdDecodeSlot* slotBase = sSfdDecodeSlots;

        slot = &slotBase[slotIndex];
        switch (slot->state)
        {
        case 0:
            slot->state = 1;
            break;
        case 2:
            slot = &slotBase[i];
            fileIndex = slot->fileIndex;
            fileEntry = &D_005D53A0[fileIndex];
            slot->request = H_Cdvd_Request(fileEntry->path[0], 0);
            slot->state = 3;
            break;
        case 3:
            if (H_Cdvd_IsFileLoaded(slot->request))
            {
                u8* source;
                void* address;
                HCdvd** request;

                fileIndex = slot->fileIndex;
                fileEntry = &D_005D53A0[fileIndex];
                source = H_Cdvd_CacheFindFile(fileEntry->path[0], &size);
                address = func_0050b690(0, size, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x144);
                }
                memcpy(D_00823650, source, size);
                func_0010cce0(address, D_00823650, size);
                slot = &sSfdDecodeSlots[i];
                request = &slot->request;
                H_Cdvd_Destroy(*request);
                slot->input = address;
                slot->inputSize = size;
                *request = NULL;
                slot->state = 4;
            }
            break;
        case 4:
            slot = &slotBase[i];
            fileIndex = slot->fileIndex;
            fileEntry = &D_005D53A0[fileIndex];
            slot->request = H_Cdvd_Request(fileEntry->path[1], 0);
            slot->state = 5;
            break;
        case 5:
            if (H_Cdvd_IsFileLoaded(slot->request))
            {
                u8* destination;
                s32 remaining;
                void* address;
                u8* source;
                s32 transferred;
                HCdvd** request;

                fileIndex = slot->fileIndex;
                fileEntry = &D_005D53A0[fileIndex];
                source = H_Cdvd_CacheFindFile(fileEntry->path[1], &size);
                address = func_0050b690(0, 0x1000, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x177);
                }
                slot = &sSfdDecodeSlots[i];
                destination = slot->intermediate;
                remaining = size;
                slot->intermediateSize = remaining;
                do
                {
                    if (remaining > 0x1000)
                    {
                        size = 0x1000;
                        remaining -= 0x1000;
                    }
                    else
                    {
                        size = remaining;
                        remaining = 0;
                    }
                    func_0010cce0(address, source, size);
                    func_0051dbc0(1, address, destination, size);
                    transferred = size;
                    source += transferred;
                    destination += transferred;
                } while (remaining);
                slot = &sSfdDecodeSlots[i];
                request = &slot->request;
                H_Cdvd_Destroy(*request);
                *request = NULL;
                func_0050b710(address);
                slot->state = 6;
            }
            break;
        case 6:
            slot = &slotBase[i];
            fileIndex = slot->fileIndex;
            fileEntry = &D_005D53A0[fileIndex];
            slot->request = H_Cdvd_Request(fileEntry->path[2], 0);
            slot->state = 7;
            break;
        case 7:
            if (H_Cdvd_IsFileLoaded(slot->request))
            {
                u8* source;
                void* address;
                HCdvd** request;
                void** output;
                u32* outputSize;
                s32* queue;
                s32* handle;
                s32* decode;

                fileIndex = slot->fileIndex;
                fileEntry = &D_005D53A0[fileIndex];
                source = H_Cdvd_CacheFindFile(fileEntry->path[2], &size);
                address = func_0050b690(0, size, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x1a2);
                }
                func_0010cce0(address, source, size);
                slot = &sSfdDecodeSlots[i];
                request = &slot->request;
                H_Cdvd_Destroy(*request);
                output = &slot->output;
                *output = address;
                outputSize = &slot->outputSize;
                *outputSize = size;
                *request = NULL;
                queue = &slot->queueHandle;
                if ((*queue = func_0051dc70(3, -1, slot->input, slot->inputSize, slot->intermediate, slot->intermediateSize)) < 0)
                {
                    K_Assert("h_sndcom.c", 0x1ae);
                }
                slot = &sSfdDecodeSlots[i];
                handle = &slot->outputHandle;
                if ((*handle = func_0051dc70(5, -1, *queue, 0)) < 0)
                {
                    K_Assert("h_sndcom.c", 0x1b3);
                }
                slot = &sSfdDecodeSlots[i];
                decode = &slot->decodeHandle;
                if ((*decode = func_0051ddf0(0, -1, *output, *outputSize)) < 0)
                {
                    K_Assert("h_sndcom.c", 0x1b7);
                }
                slot = &sSfdDecodeSlots[i];
                slot->completion = func_0051ddf0(5, *handle, *decode);
                slot->state = slot->status = 1;
            }
            break;
        case 8:
        {
            HSfdDecodeSlot* initial = slot;
            void** input;
            u32* inputSize;
            void** intermediate;
            u32* intermediateSize;
            void** output;
            u32* outputSize;
            s32* queue;
            s32* handle;
            s32* decode;

            {
                u8* source;
                void* address;

                slot = &slotBase[i];
                source = slot->resource;
                inputSize = &slot->inputSize;
                size = *inputSize;
                address = func_0050b690(0, size, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x1c8);
                }
                func_0010cce0(address, source, size);
                slot = &sSfdDecodeSlots[i];
                input = &slot->input;
                *input = address;
                *inputSize = size;
            }
            {
                s32 remaining;
                void* address;
                u8* source;
                u8* destination;
                s32 transferred;

                source = slot->aux;
                intermediateSize = &slot->intermediateSize;
                size = *intermediateSize;
                address = func_0050b690(0, 0x10000, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x1df);
                }
                intermediate = &initial->intermediate;
                destination = *intermediate;
                remaining = size;
                do
                {
                    if (remaining > 0x10000)
                    {
                        size = 0x10000;
                        remaining -= 0x10000;
                    }
                    else
                    {
                        size = remaining;
                        size = ((remaining + 127) / 128) * 128;
                        remaining = 0;
                    }
                    func_0010cce0(address, source, size);
                    func_0051dbc0(1, address, destination, size);
                    transferred = size;
                    source += transferred;
                    destination += transferred;
                } while (remaining);
                func_0050b710(address);
            }
            {
                u8* source;
                void* address;

                slot = &sSfdDecodeSlots[i];
                source = slot->sourceData;
                outputSize = &slot->outputSize;
                size = *outputSize;
                address = func_0050b690(0, size, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x1fb);
                }
                func_0010cce0(address, source, size);
                slot = &sSfdDecodeSlots[i];
                output = &slot->output;
                *output = address;
            }
            queue = &slot->queueHandle;
            *queue = func_0051dc70(3, -1, *input, *inputSize, *intermediate, *intermediateSize);
            handle = &slot->outputHandle;
            *handle = func_0051dc70(5, -1, *queue, 0);
            decode = &slot->decodeHandle;
            *decode = func_0051ddf0(0, -1, *output, *outputSize);
            slot->completion = func_0051ddf0(5, *handle, *decode);
            slot->state = slot->status = 1;
        }
        break;
        default:
            break;
        }
    }
}
#pragma pop

#pragma opt_loop_invariants off
// FUN_0010D6F0
void func_0010d6f0(s16 index, s16 fileIndex)
{
    if (sSfdDecodeSlots[index].state == 1)
    {
        if (sSfdDecodeSlots[index].status != 0)
        {
            func_0010d950(index);
        }
        sSfdDecodeSlots[index].fileIndex = fileIndex;
        sSfdDecodeSlots[index].state = 2;
    }
}

/* W418 rejected slot-pointer probe: nd214,obj324 -> nd145,obj204; rate 66.05% -> 71.08% (size loophole). */
// FUN_0010D7B0
void func_0010d7b0(s16 index, s16 fileIndex, void* data0, u32 data0Size,
                   void* data1, u32 data1Size, void* data2, u32 data2Size)
{
    HSfdDecodeSlot* slot;

    slot = &sSfdDecodeSlots[index];
    if (slot->state != 1)
    {
        return;
    }
    if (sSfdDecodeSlots[index].status != 0)
    {
        func_0010d950(index);
    }

    sSfdDecodeSlots[index].fileIndex = fileIndex;
    sSfdDecodeSlots[index].state = 8;
    sSfdDecodeSlots[index].resource = data0;
    sSfdDecodeSlots[index].aux = data1;
    sSfdDecodeSlots[index].sourceData = data2;
    sSfdDecodeSlots[index].inputSize = data0Size;
    sSfdDecodeSlots[index].intermediateSize = data1Size;
    sSfdDecodeSlots[index].outputSize = data2Size;
}

/* Scoped loop-invariant pragma measured W330: without nd113, with nd106 (obj 184/192). */
// FUN_0010D910
u32 func_0010d910(s16 index)
{
    return sSfdDecodeSlots[index].state == 1;
}
// FUN_0010D950
void func_0010d950(s16 index)
{
    if (sSfdDecodeSlots[index].state != 1)
    {
        return;
    }
    if (sSfdDecodeSlots[index].status != 0)
    {
        FUN_0051deb0(5, (void*)sSfdDecodeSlots[index].completion);
        FUN_0051deb0(0, (void*)sSfdDecodeSlots[index].decodeHandle);
        FUN_0051dd48(5, (void*)sSfdDecodeSlots[index].outputHandle);
        FUN_0051dd48(3, (void*)sSfdDecodeSlots[index].queueHandle);
        sSfdDecodeSlots[index].status = 0;
        func_0050b710(sSfdDecodeSlots[index].input);
        func_0050b710(sSfdDecodeSlots[index].output);
    }
    sSfdDecodeSlots[index].status = 0;
}

// FUN_0010DA70
void func_0010da70(s16 bank, s16 cue)
{
    if ((sSfdDecodeSlots[bank].state == 1) && (sSfdDecodeSlots[bank].status != 0))
    {
        if (sSfdCueTable[cue].active != 0)
        {
            func_0051e028(sSfdDecodeSlots[bank].outputHandle, 1, 10, sSfdCueTable[cue].param);
            func_0051df58(sSfdDecodeSlots[bank].outputHandle, 2, 10, sSfdCueTable[cue].param);
            sSfdCueTable[cue].active = 0;
        }
    }
}

#pragma push
#pragma opt_propagation off
// FUN_0010DB60
void func_0010db60(s16 bank, s16 cue, s16 param3, s16 param4)
{
    // measured: opt_propagation off nd 15 -> 0.
    s32 outputHandle;


    if ((sSfdDecodeSlots[bank].state == 1) && (sSfdDecodeSlots[bank].status != 0))
    {
        if (sSfdCueTable[cue].active != 0)
        {
            if ((sSfdDecodeSlots[bank].state == 1) && (sSfdDecodeSlots[bank].status != 0))
            {
                if (sSfdCueTable[cue].active != 0)
                {
                    func_0051e028(sSfdDecodeSlots[bank].outputHandle, 1, 10, sSfdCueTable[cue].param);
                    func_0051df58(sSfdDecodeSlots[bank].outputHandle, 2, 10, sSfdCueTable[cue].param);
                    sSfdCueTable[cue].active = 0;
                }
            }
        }

        sSfdCueTable[cue].bank = bank;
        sSfdCueTable[cue].active = 1;
        outputHandle = sSfdDecodeSlots[bank].outputHandle;
        sSfdCueTable[cue].param = func_0051df58(outputHandle, 0, 10, param3, param4);
    }
}
#pragma pop

#pragma opt_loop_invariants on
// FUN_0010DD10
static void tmxConvertRgba32(HSfdImage* image, const u8* source)
{
    u8* dst;
    s32 height;
    s32 width;
    s32 x;
    s32 y;
    u32 alpha;
    u32 opaque;
    dst = image->pixels;
    width = image->width;
    height = image->height;
    opaque = 0xFF;
    y = 0;
    while (y < height)
    {
        x = 0;
        while (x < width)
        {
            u8* pixel = dst + (x * 4);

            pixel[0] = source[0];
            pixel[1] = source[1];
            pixel[2] = source[2];
            alpha = source[3];
            if ((s32)alpha >= 0x7F)
            {
                pixel[3] = opaque;
            }
            else
            {
                pixel[3] = (u8)((u32)(u16)((alpha * 0x100) - alpha) >> 7);
            }
            source += 4;
            x++;
        }
        dst += image->stride;
        y++;
    }
}

// FUN_0010DDC0
static void tmxConvertRgb24(HSfdImage* image, const u8* source)
{
    u8* dst;
    s32 x;
    s32 y;
    s32 width;
    s32 height;

    dst = image->pixels;
    width = image->width;
    height = image->height;
    y = 0;
    while (y < height)
    {
        x = 0;
        while (x < width)
        {
            u8* pixel = dst + (x * 4);
            pixel[0] = source[0];
            pixel[1] = source[1];
            pixel[2] = source[2];
            pixel[3] = 0xFF;
            source += 3;
            x++;
        }
        dst += image->stride;
        y++;
    }
}

// FUN_0010DE40
static void tmxConvertRgb555(HSfdImage* image, const u8* source)
{
    u8* dst;
    s32 width;
    s32 height;
    const u16* pixels;
    s32 y;
    s32 x;
    u32 opaque;
    dst = image->pixels;
    width = image->width;
    height = image->height;
    pixels = (const u16*)source;
    opaque = 0xFF;
    y = 0;
    while (y < height)
    {
        x = 0;
        while (x < width)
        {
            u8* pixel = dst + (x * 4);

            pixel[0] = (u8)((pixels[0] & 0x1F) << 3);
            pixel[1] = (u8)(((pixels[0] >> 5) & 0x1F) << 3);
            pixel[2] = (u8)(((pixels[0] >> 10) & 0x1F) << 3);
            pixel[3] = opaque;
            pixels++;
            x++;
        }
        dst += image->stride;
        y++;
    }
}

#pragma opt_loop_invariants off

#pragma push
#pragma opt_propagation off
// FUN_0010DEE0
static void tmxUnpackNibbles(HSfdImage* image, const u8* source)
{
    // measured: opt_propagation off nd 10 -> 0.
    u8* dst;
    s32 height;
    s32 width;
    s32 x;
    s32 y;
    s32 count;


    dst = image->pixels;
    width = image->width;
    height = image->height;
    y = 0;
    count = width >> 1;
    while (y < height)
    {
        x = 0;
        while (x < count)
        {
            u8* pixel = dst + (x * 2);

            pixel[0] = source[0] & 0x0F;
            pixel[1] = (source[0] >> 4) & 0x0F;
            source++;
            x++;
        }
        dst += image->stride;
        y++;
    }
}
#pragma pop

/* W414: hidden-return scan found no h_maestro candidate; materializing depth in count, then initializing i before the shift, reached nd14 -> 0 (obj 168/176). */
#pragma opt_loop_invariants on
// FUN_0010DF60
static void tmxConvertPalette(HSfdImage* image, const u8* source)
{
    u8* dst;
    s32 i;
    s32 count;
    s32 alpha;
    s32 opaque;

    dst = image->palette;
    count = image->depth;
    i = 0;
    count = 1 << count;
    opaque = 0xff;
    for (; i < count; i++)
    {
        dst[i * 4] = source[i * 4];
        dst[i * 4 + 1] = source[i * 4 + 1];
        dst[i * 4 + 2] = source[i * 4 + 2];
        dst[i * 4 + 3] = source[i * 4 + 3];
        alpha = dst[i * 4 + 3];
        if (alpha >= 0x7f)
        {
            dst[i * 4 + 3] = opaque;
        }
        else
        {
            dst[i * 4 + 3] = (u16)((alpha * 0x100 - alpha) / 0x80);
        }
    }
}

#pragma opt_loop_invariants off

// FUN_0010E010
static void tmxSwizzlePalette8(HSfdImage* image, s32 bitDepth)
{
    u8* pixels = image->palette;
    s32 count;
    s32 i;

    if (bitDepth != 8)
    {
        return;
    }

    i = 0;
    count = 1 << bitDepth;
    while (i < count)
    {
        if (((i % 0x20) >= 8) && ((i % 0x20) < 16))
        {
            u8* pixel = pixels + (i * 4);
            u8 r = pixel[0];
            u8 g = pixel[1];
            u8 b = pixel[2];
            u8 a = pixel[3];

            pixel[0] = pixel[0x20];
            pixel[1] = pixel[0x21];
            pixel[2] = pixel[0x22];
            pixel[3] = pixel[0x23];
            pixel[0x20] = r;
            pixel[0x21] = g;
            pixel[0x22] = b;
            pixel[0x23] = a;
        }
        i++;
    }
}

#pragma opt_loop_invariants on
/* Decode a version-2 TMX0 buffer into a newly created image, converting its palette and pixel data.
 * Return NULL if the header or pixel format is unsupported. Indexed TMX palettes have four- or
 * eight-bit image depth. */
// FUN_0010E0D0
HSfdImage* tmxDecodeStream(u8* stream)
{
    HSfdImage* image;
    s32 depth;
    const u8* source;
    s32 paletteBytes;
    s32 paletteBits;
    s32 paletteCount;
    s32 paletteFormat;

    source = stream + 0x40;
    if (stream[0] != 2 || stream[1] != 0 ||
        stream[8] != 'T' || stream[9] != 'M' ||
        stream[10] != 'X' || stream[11] != '0')
    {
        return 0;
    }
    switch (stream[0x16])
    {
    case 0:
        depth = 32;
        break;
    case 1:
        depth = 24;
        break;
    case 2:
    case 10:
        depth = 16;
        break;
    case 0x13:
    case 0x1B:
        depth = 8;
        break;
    case 0x14:
    case 0x24:
    case 0x2C:
        depth = 4;
        break;
    default:
        depth = 0;
        break;
    }
    if (depth == 0)
    {
        return 0;
    }
    if (depth >= 16)
    {
        depth = 32;
    }
    image = func_004cbe00(((TmxHeader*)stream)->width, ((TmxHeader*)stream)->height, depth);
    func_004cbf20(image);
    paletteCount = stream[0x10];
    if (paletteCount != 0)
    {
        paletteFormat = stream[0x11];
        switch (paletteFormat)
        {
        case 0:
            paletteBits = 32;
            break;
        case 2:
        case 10:
            paletteBits = 16;
            break;
        default:
            paletteBits = 0;
            break;
        }
        paletteBytes = (paletteBits * (paletteCount * (1 << depth))) >> 3;
        switch (paletteFormat)
        {
        case 0:
            tmxConvertPalette(image, source);
            break;
        case 2:
        case 10:
        {
            u8* palette;
            s32 count;
            s32 i;
            s32 opaque;

            palette = image->palette;
            count = image->depth;
            i = 0;
            count = 1 << count;
            opaque = 255;
            for (; i < count; i++)
            {
                const u16* input = (const u16*)(source + i * 2);
                u8* output = palette + i * 4;
                u8 alpha;

                output[0] = (*input & 31) * 8;
                output[1] = ((*input >> 5) & 31) * 8;
                output[2] = ((*input >> 10) & 31) * 8;
                alpha = i == 0 ? 0 : opaque;
                output[3] = alpha;
            }
            break;
        }
        }
        tmxSwizzlePalette8(image, depth);
        source += paletteBytes;
    }
    switch (stream[0x16])
    {
    case 0:
        tmxConvertRgba32(image, source);
        break;
    case 1:
        tmxConvertRgb24(image, source);
        break;
    case 2:
    case 10:
        tmxConvertRgb555(image, source);
        break;
    case 0x13:
    case 0x1B:
    {
        u8* output;
        s32 width;
        s32 height;
        s32 x;
        s32 y;

        output = image->pixels;
        width = image->width;
        height = image->height;
        for (y = 0; y < height; y++)
        {
            for (x = 0; x < width; x++)
            {
                output[x] = *source;
                source++;
            }
            output += image->stride;
        }
        break;
    }
    case 0x14:
    case 0x24:
    case 0x2C:
        tmxUnpackNibbles(image, source);
        break;
    }
    return image;
}
/* Removing this worsens func_00111500 (nd2 -> nd4); loses func_00111580 (MATCH nd0 -> MISMATCH nd4) - measured W161. */
#pragma opt_loop_invariants off
// FUN_0010E500
HSfdImage* func_0010e500(void* stream)
{
    TmxHeader header;
    void* handle;
    HSfdImage* image;
    u8* buffer;

    image = NULL;
    handle = RwStreamOpen(2, 1, stream);
    if (handle != NULL)
    {
        RwStreamRead(handle, &header, sizeof(header));
        buffer = RwMalloc(header.fileSize, HSFD_STREAM_HINT);
        RwStreamRead(handle, buffer + sizeof(header),
                      header.fileSize - sizeof(header));
        memcpy(buffer, &header, sizeof(header));
        image = tmxDecodeStream(buffer);
        RwFree(buffer);
        RwStreamClose(handle, NULL);
    }
    return image;
}

// FUN_0010E5F0
void* tmxImageWriteCallback(void* stream, void* output)
{
    RwStreamOpen(2, 1, output);
    return stream;
}

#define HSND_DMAC_START 0x100
#define HSND_DMAC_DIR_TO_SPR 1
#define HSND_DMAC_SPR_TO 0x200
#define HSND_DMAC_SPR_FROM 0x100
#define HSND_DMAC_SCRATCHPAD 0x70000000
#define HSND_SCRATCHPAD_QUADWORDS 0x400
#define HSND_SCRATCHPAD_BYTES 0x4000

/* Poll the DMAC condition in COP0. The retail sequence at 0010e6b8 has
 * sync, sync.p and five nops before each bc0f; MWCC emits the delay-slot nop. */
#define HSND_DMA_WAIT_SIGNAL() \
    __asm__ volatile( \
        "sync\n" \
        "sync.p\n" \
        "1:\n" \
        "nop\n" \
        "nop\n" \
        "nop\n" \
        "nop\n" \
        "nop\n" \
        "bc0f 1b\n" \
        : : : "memory")

/* The channel-9 status read and mask are followed by three settling cycles
 * before the busy branch (0010e6e4 and 0010e7e4). */
#define HSND_DMA_SETTLE_POLL(status) \
    __asm__ volatile("nop\nnop\nnop" : : "r"(status) : "memory")

/* Copy complete quadwords through the EE scratchpad, DMA9 then DMA8. */
/* measured: func_0010e630 nd 413 -> 0; hoist the full-chunk register values. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0010E630
void func_0010e630(void* destination, const void* source, u32 size)
{
    u8* dst = destination;
    const u8* src = source;
    u32 quadwords = size >> 4;

    FUN_004d5e90();
    while (quadwords > HSND_SCRATCHPAD_QUADWORDS) {
        *D_PCR = 0xfffffc00u;
        *D_STAT = HSND_DMAC_SPR_TO;
        *D9_MADR = (uintptr_t)src;
        *D9_QWC = HSND_SCRATCHPAD_QUADWORDS;
        *D9_SADR = HSND_DMAC_SCRATCHPAD;
        *D_PCR |= HSND_DMAC_SPR_TO;
        *D9_CHCR = HSND_DMAC_START | HSND_DMAC_DIR_TO_SPR;
        src += HSND_SCRATCHPAD_BYTES;
        if (*D9_CHCR & HSND_DMAC_START) {
            u32 busy;

            *D_PCR = HSND_DMAC_SPR_TO;
            HSND_DMA_WAIT_SIGNAL();
            do {
                busy = *D9_CHCR & HSND_DMAC_START;
                HSND_DMA_SETTLE_POLL(busy);
            } while (busy);
        }

        *D_PCR = 0xfffffc00u;
        *D_STAT = HSND_DMAC_SPR_FROM;
        *D8_MADR = (uintptr_t)dst;
        *D8_QWC = HSND_SCRATCHPAD_QUADWORDS;
        *D8_SADR = HSND_DMAC_SCRATCHPAD;
        *D_PCR |= HSND_DMAC_SPR_FROM;
        *D8_CHCR = HSND_DMAC_START;
        dst += HSND_SCRATCHPAD_BYTES;
        quadwords -= HSND_SCRATCHPAD_QUADWORDS;
        if (*D8_CHCR & HSND_DMAC_START) {
            *D_PCR = HSND_DMAC_SPR_FROM;
            HSND_DMA_WAIT_SIGNAL();
        }
    }

    *D_PCR = 0xfffffc00u;
    *D_STAT = HSND_DMAC_SPR_TO;
    *D9_MADR = (uintptr_t)src;
    *D9_QWC = quadwords;
    *D9_SADR = HSND_DMAC_SCRATCHPAD;
    *D_PCR |= HSND_DMAC_SPR_TO;
    *D9_CHCR = HSND_DMAC_START | HSND_DMAC_DIR_TO_SPR;
    if (*D9_CHCR & HSND_DMAC_START) {
        u32 busy;

        *D_PCR = HSND_DMAC_SPR_TO;
        HSND_DMA_WAIT_SIGNAL();
        do {
            busy = *D9_CHCR & HSND_DMAC_START;
            HSND_DMA_SETTLE_POLL(busy);
        } while (busy);
    }

    *D_PCR = 0xfffffc00u;
    *D_STAT = HSND_DMAC_SPR_FROM;
    *D8_MADR = (uintptr_t)dst;
    *D8_QWC = quadwords;
    *D8_SADR = HSND_DMAC_SCRATCHPAD;
    *D_PCR |= HSND_DMAC_SPR_FROM;
    *D8_CHCR = HSND_DMAC_START;
    if (*D8_CHCR & HSND_DMAC_START) {
        *D_PCR = HSND_DMAC_SPR_FROM;
        HSND_DMA_WAIT_SIGNAL();
    }
}
#pragma pop

#pragma opt_loop_invariants off
#pragma opt_loop_invariants reset

#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Scope spans FUN_001105D0..FUN_001107D0. Closing it any earlier costs
 * func_001107D0 nd1162 -> 1171, object 1548 -> 1560 (measured W404), so the
 * knob is live across all four functions, not just the one it precedes. */
#pragma opt_loop_invariants reset

#pragma optimization_level 1


#pragma optimization_level 2

 
/* Retail's rotation path at 0x0508-0x0660 evaluates the sine/cosine
 * polynomials inline before the matrix calls.  Its repeated output-record
 * loads in UV, position, and color setup (0x0110-0x04d0) remain un-hoisted.
 * The extension dispatch at 0x0c54-0x1224 keeps each record direction as a
 * distinct render path: top, bottom, left, right, then node extraHeight and
 * extraWidth, each rebuilding the immediate-mode strip before returning.
 * The explicit branches below preserve those state transitions and duplicated
 * draw calls instead of folding them into one common tail.  Current output is
 * 4276/4704 bytes (90.9%); the remaining deficit is in the color path at
 * 0x07ac-0x0c54 and extension store/call layout at 0x0c54-0x1224. */
/* The following helpers are the pre-Camp Maestro immediate-mode renderer.  The
 * retail module keeps these entry points in this translation unit (the same
 * allocator/list globals are shared with the stream code above). */




// Same reconstruction pattern as func_001140d0 below: retail inlines the
// state-set calls and per-vertex doubled-alpha color loop rather than
// delegating to Maestro_SetPrimitiveStates/DrawQuad/NearReciprocal.
/* Scoped loop-invariant pragma measured W330: without nd438, with nd434 (obj 808/848). */
#pragma opt_loop_invariants off
/* ------------------------------------------------------------------------- */
/* Pre-Camp sprite/effect task slice (retail 0x117440-0x119F10). */












#pragma opt_loop_invariants reset

/* Scoped loop-invariant pragma measured W330: without nd1178, with nd1112 (obj 1708/1728). */
#pragma opt_loop_invariants on
/* W419 mask-then-shift color extraction probe for both 00113A30/00113D80 worsened nd434,obj808 to nd549,obj816; reverted. */
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */
#pragma opt_loop_invariants off

// Same reconstruction pattern as func_001140d0 below.
/* Scoped loop-invariant pragma measured W330: without nd438, with nd434 (obj 808/848). */
#pragma opt_loop_invariants on
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */
#pragma opt_loop_invariants off

/*
 * W414 signature contract: the true EE declaration order for both helpers is
 * (f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height, texture).
 * Corrected declarations/call sites across all touched files:
 *   src/h_maestro.c: func_001140d0 and func_00114af0 definitions.
 *   src/datCalendar.c: func_001140d0 extern plus six calls each in
 *       func_00188c30, func_00189230, func_00189810, func_00189df0, and
 *       func_0018a3f0; func_00114af0 extern plus two calls in h_permixefcUpdatePerEfcMixraidDrawTask.
 *   src/h_fade.c: func_001140d0 extern plus the H_Fade_Day call.
 *   src/Camp/h_camp.c: hCampMainDrawQuad7/6 alias declarations, one
 *       hCampMainDrawQuad7 call in FUN_00137300, and four hCampMainDrawQuad6
 *       calls in FUN_00139FC0.
 *   src/Main/Game/game_support_late.c: func_00114af0 extern (no call site).
 */
/* Scoped loop-invariant pragma measured W330: without nd342, with nd22 (obj 884/896). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Removing this worsens FUN_00114450 (nd988 -> nd1385) - measured W161. */
#pragma opt_loop_invariants on
/* W418 rejected color-width probes: s32 nd864,obj1680 -> nd932,obj1624; u32 -> nd948,obj1672; u16/u8 object2320 nd1708/1699; declaration/mask permutations were neutral. */
#pragma opt_loop_invariants off

/*
 * W414 signature contract: func_00114af0 uses the true EE declaration
 * order (f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height,
 * texture), matching func_001140d0 above.
 * Corrected declarations/call sites across all touched files:
 *   src/h_maestro.c: func_001140d0 and func_00114af0 definitions.
 *   src/datCalendar.c: func_001140d0 extern plus six calls each in
 *       func_00188c30, func_00189230, func_00189810, func_00189df0, and
 *       func_0018a3f0; func_00114af0 extern plus two calls in h_permixefcUpdatePerEfcMixraidDrawTask.
 *   src/h_fade.c: func_001140d0 extern plus the H_Fade_Day call.
 *   src/Camp/h_camp.c: hCampMainDrawQuad7/6 alias declarations, one
 *       hCampMainDrawQuad7 call in FUN_00137300, and four hCampMainDrawQuad6
 *       calls in FUN_00139FC0.
 *   src/Main/Game/game_support_late.c: func_00114af0 extern (no call site).
 */
/* W414: interleaving the integer color parameter between the float parameters, plus i = 0 before the absolute z load, reproduces the retail prologue and loop; nd22 -> 0 (obj 884/896). */
/* Scoped loop-invariant pragma measured W330: without nd342, with nd22 (obj 884/896). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

// Retail reconstruction: camera/state setup (0x114e70-0x114fec), vertex/color loop (0x115030-0x115164), UV/orientation staging (0x115168-0x115294), and final draw (0x1152a0-0x115300).
/* Scoped loop-invariant pragma measured W330: without nd741, with nd736 (obj 1196/1248). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Retail 0x115350-0x1158a0 builds a four-vertex strip with inline state setup,
 * point staging, doubled-alpha channel conversion, and a final draw.  The
 * corresponding logic is reconstructed below; remaining differences are
 * compiler frame/register layout across the same retail ranges. */
/* Scoped loop-invariant pragma measured W330: without nd944, with nd911 (obj 1212/1376). */
#pragma opt_loop_invariants on
/* W417 signature-order negative: one float argument leaves no float/int class ordering; alpha permutation is semantically unsafe. */
/* W419 adding explicit final 0xff masks to the extracted channels was neutral: nd877, object1232/window1376. */
#pragma opt_loop_invariants reset

/* W419 probes: direct pointer-return use, pointer-return alias, and matching sibling local order all stayed nd16,obj280/window288. */
/* W421 row classification: verify nd16, object280/window288, rate0.057143.
 * Offsets 0x34/0x38/0x3c/0x40 are move $s4,$a3 / move $s3,$a3;
 * move $s3,$t0 / move $s2,$t0; move $s2,$t1 / move $s1,$t1; and
 * move $s1,$t2 / move $s0,$t2. Offset 0x58 is move $s0,$v0 / move $s4,$v0.
 * Offsets 0x68/0x6c/0x70 are sb $s3,0x18($v0) / sb $s2,0x18($v0);
 * sb $s2,0x30($v0) / sb $s1,0x30($v0); and sb $s1,0x31($v0) / sb $s0,0x31($v0).
 * Offsets 0x78/0x7c are sh $s4,0x28($v0) / sh $s3,0x28($v0) and
 * sh $s4,0x2a($v0) / sh $s3,0x2a($v0); 0x80 is move $a0,$s0 / move $a0,$s4.
 * Offsets 0x90/0x9c/0xb8/0xc0 are lw $v1,4($s0) / lw $v1,4($s4) and
 * lw $v0,($s0) / lw $v0,($s4) at each offset; 0xd0 is move $a0,$s0 / move $a0,$s4
 * (candidate / retail): saved-register colouring from the extra u16 argument. */

#pragma opt_loop_invariants on
#pragma opt_loop_invariants reset

#pragma opt_loop_invariants off
/* Scoped loop-invariant pragma measured W330: without nd4402, with nd4399 (obj 6732/7296). */
// Deep reconstruction pass restored per-state HSFD_TABLE lookups to use
// work->id directly (matching retail) instead of a cached movieId local,
// removed several dead/duplicate locals (decoder, rasterTarget, redundant
// config declaration, unused state local), and typed the render-state
// function pointer table access explicitly. object_size grew toward the
// retail window as genuine logic was restored; normalized_diff moved
// slightly worse, which is expected for this class of fix.










/* W318 measured: opt_loop_invariants on changes c1a0 nd25->0. */


/* W318 measured: opt_common_subs off changes c7d0 nd406->385; object676/window752. */

#pragma opt_common_subs reset

/* W318 measured: opt_loop_invariants on changes cdd0 nd1487->1332; object2032/window2336. */
#pragma opt_loop_invariants on
/* W420 collateral from twin ABI reorder: nd4399,obj6732/window7296 (rate 0.653446) -> nd4404,obj6736/window7296 (rate 0.653800); retained for the twin improvement. */
/* W318 measured: opt_loop_invariants on changes dd10 nd67->0; ddc0 nd48->0; de40 nd79->0. */
/* W318 measured: opt_loop_invariants on changes df60 nd69->14; object stays 168/176. */
/* W318 measured: opt_loop_invariants on changes e0d0 nd689->672; object1064/window1072. */
/* W318 measured: opt_loop_invariants on changes e630 nd411->330; object524/window592. */
#pragma opt_loop_invariants off

// Retail unrolls the state-0 resource-load loop (14 literal calls, not a
// runtime loop) and dispatches via switch, not if/else-if. Rewritten from
// disasm; nd 261->10. Residual: 1 addu operand-order floor + 1 hoisted
// gCampResources pointer register-bank floor in the state-3-promote loop.
#pragma push
/* Removing this loses h_perefect2UpdateCampSprSetupFileTask (MATCH nd0 -> MISMATCH nd30) - measured W161. */
#pragma opt_loop_invariants on
#pragma pop

// Reconstructed from the retail window. The opening is the same render-state
// prologue the sibling uttmxUpdateCutInDrawTask already carries: two indirect calls
// through the D_00960090 render-state hook, near/far plane setup, a full
// 640x448 viewport, camera bind, then the 0x4e4 flag selecting between two
// RpSkyRenderStateSet pairs. Retail then gates the whole body on work[0] == 3
// (bne $a0, 3 branches to the tail); that body is fully reconstructed here
// as an element-loop over frame commands with color processing.
// Retail 0x10fbe4-0x110250 re-fetches command pointers and carries the prior
// endpoint into command-2 rectangles; preserve those conversions and spill slots.
/* W375 measured opt_loop_invariants off for uttmxUpdateCutInDrawTask: default nd2034/object3060; off nd2031/object3060; retained. */
#pragma opt_loop_invariants on
