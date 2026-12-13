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
#include "hsndIds.h"
#include "sceCalls.h"



extern void H_Maestro_Rewind(KwlnTask* hmaestroTask);
extern void* RwStreamClose(RwStream* stream, void* data);
extern void FUN_004d5e90(void);

/* Rt2dMaestro, partial: only the animation pointer is read here. */
struct Rt2dMaestro
{
    u8 unused0000[8]; /* part of a whole-struct copy; no code reads it */
    void* animation;    /* 0x08 */
};

/* One 0x12-byte frame record of a Maestro effect archive; type -1 ends an effect, -2 ends the table. */

/* Runtime resource of a Maestro effect; the low byte of flags is its mode. */





extern const char* H_Cdvd_ArchiveEntryName(HCdvd* cdvd, s32 entryIndex);
extern void H_Cdvd_CacheAddArchiveEntries(const char* pathPrefix, const void* archiveData);
/* 0x2a bytes. Per-effect header at the start of each effect archive file. */
#include "Kernel/Kwln/kwln.h"
#include "Script/scrTraceCode.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "h_sfdply.h"
#include "rw/rwplcore.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
#define HSFD_TABLE(base, index) ((u8*)(base) + ((index) * 0x28))
extern void uttmxFitUvToBounds(struct MaestroResourceWork* work, s32 from, s32 to);
extern void* func_0050b690(s32 mode, u32 size, s32 address);
extern void func_0050b710(void* address);
extern s32 func_0051dbc0(s32 command, ...);
extern s32 func_0051dc70(s32 kind, s32 id, ...);
extern s32 func_0051ddf0(s32 kind, s32 id, ...);
#define HSFD_ENTRY_COUNT 256
#define HSFD_QUEUE_COUNT 1
#define HSND_BANK_SLOT_COUNT 6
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
/* One file index selects three loose paths. The destination bank slot is separate. */
typedef struct HSfdFileEntry
{
    const char* path[3];
} HSfdFileEntry;
extern u8 sIopTransferStagingBuffer[];
typedef struct HSfdDecodeSlot
{
    s16 state;
    s16 padding02;
    HCdvd* request;
    s16 fileIndex;
    s16 index;
    s32 hdBdHandle;       // 0x0C: opaque handle of the registered HD + BD images (feeds the synth-bank load)
    s32 synthBankHandle;      // 0x10
    s32 sqHandle;      // 0x14
    s32 status;            // 0x18
    void* hdAddress;       // 0x1C
    u32 hdSize;         // 0x20: size of the HD image
    void* bdAddress;       // 0x24
    u32 bdSize;  // 0x28: original size of the BD file (the chunk loop works on a copy of it)
    void* sqAddress;       // 0x2C
    u32 sqSize;        // 0x30: size of the SQ image
    void* hdSource;        // 0x34
    void* bdSource;        // 0x38
    void* sqSource;        // 0x3C
    s32 synthSqLinkHandle;        // 0x40: opaque handle joining the synth bank with the SQ image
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
    RwStream* source;
    void* clump;
    void* world;
    void* resultE;
    void* resultF;
    void* resultG;
    u8 dictionaryDescriptor[4];
    char name[128];
    char path[128];
    char cacheName[128];
    s32 state;
    s32 requestFlags;
    s32 kind;
    HCdvd* request;
    void* texture;
    void* result1;
    s32 byteCount;
    void* buffer;
    void* uvAnimDictionary;
    void* clumpSetupArg;
    void* textureDictionary;
    s16 workerWaitFrames;
    u16 padding1D2;
    void* result5;
    u32 padding1D8;
};
typedef struct HSfdQueueEntry
{
    HSfdAsyncEntry* next;
    HSfdQueueSlot* queue;
    u8 pad_0008[0x1d0];
} HSfdQueueEntry;
/* Six 0x44-byte slots at 0x00833710 (s32 completion at +0x40), directly after the 16-entry sSndCueTable at
 * 0x00833650. The separate table at 0x008338b0 is allocator work, not cue slots. */
static HSfdDecodeSlot sSndBankSlots[HSND_BANK_SLOT_COUNT];
typedef struct HSfdCueEntry
{
    s32 active;
    s16 bank;
    s16 pad_0006;
    s32 token;
} HSfdCueEntry;
/* 16 cues of 12 bytes at 0x00833650. H_SndCom_StopCue and H_SndCom_PlayCue index by cue slot
 * (H_Snd_PlaySeCue argument 2, which reaches 15). */
static HSfdCueEntry sSndCueTable[16];
/* sSndBankFilePaths at 0x005d53a0: three 12-byte {hd, bd, sq} triples by H_Snd_LoadBankFile file index.
 * kwlnRootCreateTask requests only 1 (sound/spu/comse.*, bank slot 0) and 2 (sound/spu/bse.*, slot 1);
 * kwlnRootUpdateTask waits only for slot 0. No caller passes index 0 (sound/BSE.*). This does not open
 * sound/spu/BSE.SE. Edit these rows for a C build; the matching link keeps retail data1 instead
 * (see docs/engine-audio.md). */
static const HSfdFileEntry sSndBankFilePaths[] = // 005d53a0
{
    {{"sound/BSE.hd", "sound/BSE.bd", "sound/BSE.sq"}},
    {{"sound/spu/comse.hd", "sound/spu/comse.bd", "sound/spu/comse.sq"}},
    {{"sound/spu/bse.hd", "sound/spu/bse.bd", "sound/spu/bse.sq"}}
};
typedef struct HSfdDmaDescriptor
{
    const void* src;
    void* dst;
    u32 size;
    u32 mode;
} HSfdDmaDescriptor;
static HSfdDmaDescriptor sSfdDmaDescriptor;
extern void func_0051e028(s32 synthBankHandle, s32 channel, s32 count, s32 value);
extern s32 func_0051df58(s32 synthBankHandle, s32 channel, s32 count, s32 value, ...);
extern void FUN_0051deb0(u32 channel, void* handle);
extern void FUN_0051dd48(u32 channel, void* handle);
typedef struct EeThreadStatus
{
    s32 status;
    u8 unused0004[0x2C]; /* part of a whole-struct copy; no code reads it */
} EeThreadStatus;
extern void* RwStreamOpen(s32 type, s32 mode, void* data);
extern s32 RwStreamRead(void* stream, void* dst, u32 bytes);
extern HSfdImage* func_004cbe00(u32 width, u32 height, u32 bits);
extern void func_004cbf20(HSfdImage* image);
extern void FlushCache(s32 mode);




extern u32 FUN_00512868(void);
extern u32 FUN_0051d5b0(u32 base, u32 count, u32 mode);
extern u64 FUN_0051da48(u32 value);
extern u64 FUN_0051da50(u64 size);
extern u32 FUN_0051d6f8(s32 size);
/* 0x00833698 = sSndCueTable[6].active (0x00833650 + 6 * 12). H_SndCom_Init clears that word. */
extern s32 gSndCue6ActiveAlias[];
/* FUN_0051d5b0 clears count + 1 records. FUN_0051d6f8 splits and links blocks in this table. */
typedef struct HSndAllocBlock
{
    u32 addressAndFlags; // 0x00
    u32 size;            // 0x04
    u32 nextAddress;     // 0x08, EE address
} HSndAllocBlock;
typedef char HSndAllocBlockSizeCheck[(sizeof(HSndAllocBlock) == 0xc) ? 1 : -1];
static HSndAllocBlock sSndAllocatorRecords[33]; // 0x008338b0, 0x18c bytes
/* measured: retail hoists the slot base out of the six-slot loop. */
#pragma opt_loop_invariants on
/* Initialises the sound-bank system: the IOP commands, the cue table and the six bank slots with their upload
 * buffers. */
// FUN_0010CAC0
void H_SndCom_Init(void)
{
    s16 i;
    s16 j;

    FUN_00512868();
    FUN_0051da48(0);
    FUN_0051da50(0x20);
    FUN_0051d5b0((u32)sSndAllocatorRecords, 0x20, 0);
    func_0051db00(0, 0x8F, 0);
    func_0051db00(3, 0x83, 0x105, 0x3C, 0);
    func_0051db00(3, 0x84, 0x3C, 0x3C);
    func_0051db00(3, 0x82, 1);
    FUN_005129c0(1, 0x8010, 0x800, 0xFC0);
    FUN_005129c0(1, 0x8010, 0x801, 0xFCC);
    func_0051db00(3, 0x80, 0x7F, 0x7F);

    for (i = 0; i < HSND_BANK_SLOT_COUNT; i++)
    {
        sSndBankSlots[i].state = 0;
        sSndBankSlots[i].request = NULL;
        sSndBankSlots[i].status = 0;
        sSndBankSlots[i].index = i;
    }
    j = 0;
    gSndCue6ActiveAlias[0] = 0;
    for (; j < 16; j++)
        ;

    sSndBankSlots[0].bdAddress = (u8*)FUN_0051d6f8(0x96000);
    sSndBankSlots[1].bdAddress = (u8*)FUN_0051d6f8(0xAF000);
    sSndBankSlots[2].bdAddress = (u8*)FUN_0051d6f8(0x19000);
    sSndBankSlots[3].bdAddress = (u8*)FUN_0051d6f8(0x19000);
    sSndBankSlots[4].bdAddress = (u8*)FUN_0051d6f8(0x19000);
    sSndBankSlots[5].bdAddress = (u8*)FUN_0051d6f8(0x19000);
}
#pragma opt_loop_invariants reset

/* Copies a buffer from EE to IOP memory with a SIF DMA and waits until it has completed; asserts when no DMA could be
 * queued. */
// FUN_0010CCE0
s32 H_SndCom_TransferToIop(void* iopAddress, const void* eeAddress, s32 size)
{
    s32 dmaId;
    s32 status;

    if (size <= 0)
    {
        return 0;
    }

    sSfdDmaDescriptor.src = eeAddress;
    sSfdDmaDescriptor.dst = iopAddress;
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

/* measured: H_SndCom_UpdateBankSlots needs opt_loop_invariants on (274 edits without it, 0 edits MATCH with it: plain sSndBankSlots[i] accesses match retail under -O2 without opt_propagation off or opt_common_subs off). */
#pragma push
#pragma opt_loop_invariants on
/* Per slot, states 2..7 request and wait for the HD, BD and SQ files in sSndBankFilePaths[fileIndex].
 * State 8 instead copies the caller's memory buffers, read only during this pass. HD and SQ get fresh IOP
 * allocations. BD streams to the permanent bdAddress in 0x1000-byte chunks from file or 0x10000 from
 * memory; the memory path rounds the last chunk up to 128 bytes. func_0051dc70 registers the HD and BD
 * images (HSND_BANK_CMD_REGISTER_HD_BD, hdBdHandle) and then loads the synth bank from that handle
 * (HSND_BANK_CMD_LOAD_SYNTH_BANK, synthBankHandle); func_0051ddf0 registers the SQ image (kind 0,
 * sqHandle) and joins it with the synth bank (kind 5, synthSqLinkHandle). The handles are opaque. Only
 * the file path checks the first three handles with K_Assert. H_SndCom_ReleaseBankSlot releases the SQ
 * link, the SQ handle, the synth bank and the HD/BD handle, and frees the HD and SQ images, keeping BD. */
// FUN_0010CDD0
void H_SndCom_UpdateBankSlots(void)
{
    /* Reviewer-approved retail view: retail's size local is signed (case 8 signed divide by 128 and argument-load order at func_0050b690/memcpy/H_SndCom_TransferToIop). */
    extern void* H_Cdvd_CacheFindFile(const char* path, s32* fileSize);
    s32 size;
    s16 i;

    for (i = 0; i < HSND_BANK_SLOT_COUNT; i++)
    {
        switch (sSndBankSlots[i].state)
        {
        case 0:
            sSndBankSlots[i].state = 1;
            break;
        case HSND_BANK_REQUEST_HD:
            sSndBankSlots[i].request = H_Cdvd_Request(sSndBankFilePaths[sSndBankSlots[i].fileIndex].path[0], 0);
            sSndBankSlots[i].state = 3;
            break;
        case HSND_BANK_WAIT_HD:
            if (H_Cdvd_IsFileLoaded(sSndBankSlots[i].request))
            {
                u8* source;
                void* address;

                source = H_Cdvd_CacheFindFile(sSndBankFilePaths[sSndBankSlots[i].fileIndex].path[0], &size);
                address = func_0050b690(0, size, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x144);
                }
                memcpy(sIopTransferStagingBuffer, source, size);
                H_SndCom_TransferToIop(address, sIopTransferStagingBuffer, size);
                H_Cdvd_Destroy(sSndBankSlots[i].request);
                sSndBankSlots[i].hdAddress = address;
                sSndBankSlots[i].hdSize = size;
                sSndBankSlots[i].request = NULL;
                sSndBankSlots[i].state = 4;
            }
            break;
        case HSND_BANK_REQUEST_BD:
            sSndBankSlots[i].request = H_Cdvd_Request(sSndBankFilePaths[sSndBankSlots[i].fileIndex].path[1], 0);
            sSndBankSlots[i].state = 5;
            break;
        case HSND_BANK_WAIT_BD:
            if (H_Cdvd_IsFileLoaded(sSndBankSlots[i].request))
            {
                u8* destination;
                s32 remaining;
                void* address;
                u8* source;

                source = H_Cdvd_CacheFindFile(sSndBankFilePaths[sSndBankSlots[i].fileIndex].path[1], &size);
                address = func_0050b690(0, 0x1000, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x177);
                }
                destination = sSndBankSlots[i].bdAddress;
                remaining = size;
                sSndBankSlots[i].bdSize = remaining;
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
                    H_SndCom_TransferToIop(address, source, size);
                    func_0051dbc0(1, address, destination, size);
                    source += size;
                    destination += size;
                } while (remaining);
                H_Cdvd_Destroy(sSndBankSlots[i].request);
                sSndBankSlots[i].request = NULL;
                func_0050b710(address);
                sSndBankSlots[i].state = 6;
            }
            break;
        case HSND_BANK_REQUEST_SQ:
            sSndBankSlots[i].request = H_Cdvd_Request(sSndBankFilePaths[sSndBankSlots[i].fileIndex].path[2], 0);
            sSndBankSlots[i].state = 7;
            break;
        case HSND_BANK_WAIT_SQ:
            if (H_Cdvd_IsFileLoaded(sSndBankSlots[i].request))
            {
                u8* source;
                void* address;

                source = H_Cdvd_CacheFindFile(sSndBankFilePaths[sSndBankSlots[i].fileIndex].path[2], &size);
                address = func_0050b690(0, size, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x1a2);
                }
                H_SndCom_TransferToIop(address, source, size);
                H_Cdvd_Destroy(sSndBankSlots[i].request);
                sSndBankSlots[i].sqAddress = address;
                sSndBankSlots[i].sqSize = size;
                sSndBankSlots[i].request = NULL;
                if ((sSndBankSlots[i].hdBdHandle = func_0051dc70(HSND_BANK_CMD_REGISTER_HD_BD, -1, sSndBankSlots[i].hdAddress, sSndBankSlots[i].hdSize, sSndBankSlots[i].bdAddress, sSndBankSlots[i].bdSize)) < 0)
                {
                    K_Assert("h_sndcom.c", 0x1ae);
                }
                if ((sSndBankSlots[i].synthBankHandle = func_0051dc70(HSND_BANK_CMD_LOAD_SYNTH_BANK, -1, sSndBankSlots[i].hdBdHandle, 0)) < 0)
                {
                    K_Assert("h_sndcom.c", 0x1b3);
                }
                if ((sSndBankSlots[i].sqHandle = func_0051ddf0(0, -1, sSndBankSlots[i].sqAddress, sSndBankSlots[i].sqSize)) < 0)
                {
                    K_Assert("h_sndcom.c", 0x1b7);
                }
                sSndBankSlots[i].synthSqLinkHandle = func_0051ddf0(5, sSndBankSlots[i].synthBankHandle, sSndBankSlots[i].sqHandle);
                sSndBankSlots[i].state = sSndBankSlots[i].status = 1;
            }
            break;
        case HSND_BANK_UPLOAD_MEMORY:
        {
            {
                u8* source;
                void* address;

                source = sSndBankSlots[i].hdSource;
                size = sSndBankSlots[i].hdSize;
                address = func_0050b690(0, size, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x1c8);
                }
                H_SndCom_TransferToIop(address, source, size);
                sSndBankSlots[i].hdAddress = address;
                sSndBankSlots[i].hdSize = size;
            }
            {
                s32 remaining;
                void* address;
                u8* source;
                u8* destination;

                source = sSndBankSlots[i].bdSource;
                size = sSndBankSlots[i].bdSize;
                address = func_0050b690(0, 0x10000, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x1df);
                }
                destination = sSndBankSlots[i].bdAddress;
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
                        size = ((size + 127) / 128) * 128;
                        remaining = 0;
                    }
                    H_SndCom_TransferToIop(address, source, size);
                    func_0051dbc0(1, address, destination, size);
                    source += size;
                    destination += size;
                } while (remaining);
                func_0050b710(address);
            }
            {
                u8* source;
                void* address;

                source = sSndBankSlots[i].sqSource;
                size = sSndBankSlots[i].sqSize;
                address = func_0050b690(0, size, 0);
                if (address == NULL)
                {
                    K_Assert("h_sndcom.c", 0x1fb);
                }
                H_SndCom_TransferToIop(address, source, size);
                sSndBankSlots[i].sqAddress = address;
            }
            sSndBankSlots[i].hdBdHandle = func_0051dc70(HSND_BANK_CMD_REGISTER_HD_BD, -1, sSndBankSlots[i].hdAddress, sSndBankSlots[i].hdSize, sSndBankSlots[i].bdAddress, sSndBankSlots[i].bdSize);
            sSndBankSlots[i].synthBankHandle = func_0051dc70(HSND_BANK_CMD_LOAD_SYNTH_BANK, -1, sSndBankSlots[i].hdBdHandle, 0);
            sSndBankSlots[i].sqHandle = func_0051ddf0(0, -1, sSndBankSlots[i].sqAddress, sSndBankSlots[i].sqSize);
            sSndBankSlots[i].synthSqLinkHandle = func_0051ddf0(5, sSndBankSlots[i].synthBankHandle, sSndBankSlots[i].sqHandle);
            sSndBankSlots[i].state = sSndBankSlots[i].status = 1;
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
void H_SndCom_RequestBankFile(s16 bankSlot, s16 fileIndex)
{
    if (sSndBankSlots[bankSlot].state == HSND_BANK_SLOT_READY)
    {
        if (sSndBankSlots[bankSlot].status != 0)
        {
            H_SndCom_ReleaseBankSlot(bankSlot);
        }
        sSndBankSlots[bankSlot].fileIndex = fileIndex;
        sSndBankSlots[bankSlot].state = 2;
    }
}

/* W418 rejected slot-pointer probe: nd214,obj324 -> nd145,obj204; rate 66.05% -> 71.08% (size loophole). */
// FUN_0010D7B0
void H_SndCom_RequestBankMemory(s16 bankSlot, s16 fileIndex, void* hdData, u32 data0Size,
                   void* bdData, u32 data1Size, void* sqData, u32 data2Size)
{
    HSfdDecodeSlot* slot;

    slot = &sSndBankSlots[bankSlot];
    if (slot->state != HSND_BANK_SLOT_READY)
    {
        return;
    }
    if (sSndBankSlots[bankSlot].status != 0)
    {
        H_SndCom_ReleaseBankSlot(bankSlot);
    }

    sSndBankSlots[bankSlot].fileIndex = fileIndex;
    sSndBankSlots[bankSlot].state = 8;
    sSndBankSlots[bankSlot].hdSource = hdData;
    sSndBankSlots[bankSlot].bdSource = bdData;
    sSndBankSlots[bankSlot].sqSource = sqData;
    sSndBankSlots[bankSlot].hdSize = data0Size;
    sSndBankSlots[bankSlot].bdSize = data1Size;
    sSndBankSlots[bankSlot].sqSize = data2Size;
}

/* Scoped loop-invariant pragma measured W330: without nd113, with nd106 (obj 184/192). */
// FUN_0010D910
u32 H_SndCom_IsBankSlotReady(s16 bankSlot)
{
    return sSndBankSlots[bankSlot].state == HSND_BANK_SLOT_READY;
}
// FUN_0010D950
void H_SndCom_ReleaseBankSlot(s16 bankSlot)
{
    if (sSndBankSlots[bankSlot].state != HSND_BANK_SLOT_READY)
    {
        return;
    }
    if (sSndBankSlots[bankSlot].status != 0)
    {
        FUN_0051deb0(5, (void*)sSndBankSlots[bankSlot].synthSqLinkHandle);
        FUN_0051deb0(0, (void*)sSndBankSlots[bankSlot].sqHandle);
        FUN_0051dd48(5, (void*)sSndBankSlots[bankSlot].synthBankHandle);
        FUN_0051dd48(3, (void*)sSndBankSlots[bankSlot].hdBdHandle);
        sSndBankSlots[bankSlot].status = 0;
        func_0050b710(sSndBankSlots[bankSlot].hdAddress);
        func_0050b710(sSndBankSlots[bankSlot].sqAddress);
    }
    sSndBankSlots[bankSlot].status = 0;
}

// FUN_0010DA70
void H_SndCom_StopCue(s16 bankSlot, s16 cueSlot)
{
    if ((sSndBankSlots[bankSlot].state == 1) && (sSndBankSlots[bankSlot].status != 0))
    {
        if (sSndCueTable[cueSlot].active != 0)
        {
            func_0051e028(sSndBankSlots[bankSlot].synthBankHandle, 1, 10, sSndCueTable[cueSlot].token);
            func_0051df58(sSndBankSlots[bankSlot].synthBankHandle, 2, HSND_SE_SEQUENCE_SELECTOR, sSndCueTable[cueSlot].token);
            sSndCueTable[cueSlot].active = 0;
        }
    }
}

#pragma push
#pragma opt_propagation off
// FUN_0010DB60
void H_SndCom_PlayCue(s16 bankSlot, s16 cueSlot, s16 setNumber, s16 sequenceNumber)
{
    // measured: opt_propagation off nd 15 -> 0.
    s32 synthBankHandle;


    if ((sSndBankSlots[bankSlot].state == 1) && (sSndBankSlots[bankSlot].status != 0))
    {
        if (sSndCueTable[cueSlot].active != 0)
        {
            if ((sSndBankSlots[bankSlot].state == 1) && (sSndBankSlots[bankSlot].status != 0))
            {
                if (sSndCueTable[cueSlot].active != 0)
                {
                    func_0051e028(sSndBankSlots[bankSlot].synthBankHandle, 1, 10, sSndCueTable[cueSlot].token);
                    func_0051df58(sSndBankSlots[bankSlot].synthBankHandle, 2, HSND_SE_SEQUENCE_SELECTOR, sSndCueTable[cueSlot].token);
                    sSndCueTable[cueSlot].active = 0;
                }
            }
        }

        sSndCueTable[cueSlot].bank = bankSlot;
        sSndCueTable[cueSlot].active = 1;
        synthBankHandle = sSndBankSlots[bankSlot].synthBankHandle;
        sSndCueTable[cueSlot].token = func_0051df58(synthBankHandle, 0, HSND_SE_SEQUENCE_SELECTOR, setNumber, sequenceNumber);
    }
}
#pragma pop

#pragma opt_loop_invariants on
/* Converts RGBA32 TMX pixels into the image: copies the colour bytes and rescales the PS2 alpha (0..0x80) to 0..255. */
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

/* Converts RGB24 TMX pixels into 32-bit pixels with alpha 255. */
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

/* Converts RGB555 TMX pixels into 32-bit pixels (each 5-bit channel shifted up, alpha 255). */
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
/* Copies the TMX palette (2^depth colours) into the image, rescaling the PS2 alpha to 0..255. */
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

/* For an 8-bit palette swaps the middle two 8-colour groups of every 32 entries (the PS2 CLUT swizzle); other depths
 * are left unchanged. */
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
    if (stream[0] != TMX_VERSION_2 || stream[1] != 0 ||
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
    case TMX_PSMCT16:
    case TMX_PSMCT16S:
        depth = 16;
        break;
    case TMX_PSMT8:
    case TMX_PSMT8H:
        depth = 8;
        break;
    case TMX_PSMT4:
    case TMX_PSMT4HL:
    case TMX_PSMT4HH:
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
        case TMX_PSMCT16:
        case TMX_PSMCT16S:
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
        case TMX_PSMCT16:
        case TMX_PSMCT16S:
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
    case TMX_PSMCT16:
    case TMX_PSMCT16S:
        tmxConvertRgb555(image, source);
        break;
    case TMX_PSMT8:
    case TMX_PSMT8H:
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
    case TMX_PSMT4:
    case TMX_PSMT4HL:
    case TMX_PSMT4HH:
        tmxUnpackNibbles(image, source);
        break;
    }
    return image;
}
/* Removing this worsens H_Maestro_ReleaseCutInHold (nd2 -> nd4); loses H_Maestro_SetCutInPosition (MATCH nd0 -> MISMATCH nd4) - measured W161. */
#pragma opt_loop_invariants off
// FUN_0010E500
HSfdImage* tmxImageReadCallback(void* stream)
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

/* Write callback of the TMX image format (a stub): opens the stream with the same mode as the reader (2, 1, as a side effect on the output argument) and returns the saved first
 * argument; nothing is written. */
// FUN_0010E5F0
void* tmxImageWriteCallbackStub(void* stream, void* output)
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

/* measured: tmxCopyViaScratchpad nd 413 -> 0; hoist the full-chunk register values. */
#pragma push
#pragma opt_loop_invariants on
/* Program DMA 9 into the EE scratchpad and DMA 8 out, in batches of up to 16 KiB. The count is size in bytes
 * divided by 16, discarding any remainder. Even a count of zero programs the final transfers. */
// FUN_0010E630
void tmxCopyViaScratchpad(void* destination, const void* source, u32 size)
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

/* Scope spans uttmxSetCutInRuntimeResource..H_Maestro_UpdateCutInPlayerTask. Closing it any earlier costs
 * H_Maestro_UpdateCutInPlayerTask nd1162 -> 1171, object 1548 -> 1560 (measured W404), so the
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




// Same reconstruction pattern as H_Maestro_DrawTexturedRect below: retail inlines the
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

// Same reconstruction pattern as H_Maestro_DrawTexturedRect below.
/* Scoped loop-invariant pragma measured W330: without nd438, with nd434 (obj 808/848). */
#pragma opt_loop_invariants on
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */
#pragma opt_loop_invariants off

/*
 * W414 signature contract: the true EE declaration order for both helpers is
 * (f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height, texture).
 * Corrected declarations/call sites across all touched files:
 *   src/h_maestro.c: H_Maestro_DrawTexturedRect and H_Maestro_DrawTexturedRectWithRaster definitions.
 *   src/datCalendar.c: H_Maestro_DrawTexturedRect extern plus six calls each in
 *       h_permixefcUpdateMixWord1DrawTask, h_permixefcUpdateMixWord2DrawTask, h_permixefcUpdateMixWord3DrawTask,
 *       h_permixefcUpdateMixWord4DrawTask, and h_permixefcUpdateMixWord5DrawTask; H_Maestro_DrawTexturedRectWithRaster extern plus two calls
 *       in h_permixefcUpdatePerEfcMixraidDrawTask.
 *   src/h_fade.c: H_Maestro_DrawTexturedRect extern plus the H_Fade_Day call.
 *   src/Camp/h_camp.c: hCampMainDrawQuad7/6 alias declarations, one
 *       hCampMainDrawQuad7 call in h_campComuDrawLinkRowPortrait, and four hCampMainDrawQuad6
 *       calls in h_campComuDrawDetailEntrance.
 *   src/Main/Game/game_support_late.c: H_Maestro_DrawTexturedRectWithRaster extern (no call site).
 */
/* Scoped loop-invariant pragma measured W330: without nd342, with nd22 (obj 884/896). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Removing this worsens H_Maestro_DrawWideTexturedBand (nd988 -> nd1385) - measured W161. */
#pragma opt_loop_invariants on
/* W418 rejected color-width probes: s32 nd864,obj1680 -> nd932,obj1624; u32 -> nd948,obj1672; u16/u8 object2320 nd1708/1699; declaration/mask permutations were neutral. */
#pragma opt_loop_invariants off

/*
 * W414 signature contract: H_Maestro_DrawTexturedRectWithRaster uses the true EE declaration
 * order (f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height,
 * texture), matching H_Maestro_DrawTexturedRect above.
 * Corrected declarations/call sites across all touched files:
 *   src/h_maestro.c: H_Maestro_DrawTexturedRect and H_Maestro_DrawTexturedRectWithRaster definitions.
 *   src/datCalendar.c: H_Maestro_DrawTexturedRect extern plus six calls each in
 *       h_permixefcUpdateMixWord1DrawTask, h_permixefcUpdateMixWord2DrawTask, h_permixefcUpdateMixWord3DrawTask,
 *       h_permixefcUpdateMixWord4DrawTask, and h_permixefcUpdateMixWord5DrawTask; H_Maestro_DrawTexturedRectWithRaster extern plus two calls
 *       in h_permixefcUpdatePerEfcMixraidDrawTask.
 *   src/h_fade.c: H_Maestro_DrawTexturedRect extern plus the H_Fade_Day call.
 *   src/Camp/h_camp.c: hCampMainDrawQuad7/6 alias declarations, one
 *       hCampMainDrawQuad7 call in h_campComuDrawLinkRowPortrait, and four hCampMainDrawQuad6
 *       calls in h_campComuDrawDetailEntrance.
 *   src/Main/Game/game_support_late.c: H_Maestro_DrawTexturedRectWithRaster extern (no call site).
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
