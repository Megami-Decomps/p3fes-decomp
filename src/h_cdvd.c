#include "h_cdvd.h"
#include "include_asm.h"
#include "h_dbprt.h"
#include "sce/libcdvd.h"
#include "rw/rwplcore.h"
#include "rw/ps2/rtfs_abi.h"
#include "temporary.h"
#include "rw/std/stddef.h"
#include "cri/ps2/sifdev.h"

typedef struct HCdvdFileContext HCdvdFileContext;
/* The 'hdd:' RtFileSystem record (0x5c bytes, vendor rtfsyst.h): the callback slots carry the vendor names. HCdvdStreamContext is the same record seen by the 'pak:' file system. */
struct HCdvdFileContext
{
    u32 unused0000; /* part of a whole-struct copy; no code reads it */
    u32 count;
    u8 unused0008[0x0c]; /* part of a whole-struct copy; no code reads it */
    void* fsGetObject;
    void* fsClose;
    u8 unused001c[0x0c]; /* part of a whole-struct copy; no code reads it */
    void* open;
    void* close;
    void* read;
    void* write;
    void* setPosition;
    u8 unused003c[8]; /* part of a whole-struct copy; no code reads it */
    void* isEOF;
    u8 unused0048[4]; /* part of a whole-struct copy; no code reads it */
    void* fExists;
    u8 unused0050[8]; /* part of a whole-struct copy; no code reads it */
    u8* slots;
};
typedef struct
{
    u8 unused0000[0x38]; /* part of a whole-struct copy; no code reads it */
    u32 closeRequested;    // 0x38. Set to 1 by the close callback (H_Cdvd_HddFileClose)
    u8 unused003c[0x14]; /* part of a whole-struct copy; no code reads it */
    HCdvdFileContext* context;
    u8 unused0054[0x14]; /* part of a whole-struct copy; no code reads it */
    u8* source;
    u32 sourceStride;
    u8 unused0070[0x04]; /* part of a whole-struct copy; no code reads it */
    s32 fd;                 // 0x74. File descriptor of the open file
    u8 unused0078[0x18]; /* part of a whole-struct copy; no code reads it */
} HCdvdFileSlot;
typedef struct
{
    u8 unused0000[0x10]; /* part of a whole-struct copy; no code reads it */
    s64 position;
    u8 unused0018[0x18]; /* part of a whole-struct copy; no code reads it */
    u32 state30;
    u8 unused0034[8]; /* part of a whole-struct copy; no code reads it */
    u32 state3c;
    u8 unused0040[0x34]; /* part of a whole-struct copy; no code reads it */
    s32 fd;
} HCdvdOpenSlot;


typedef struct HCdvdStreamContext HCdvdStreamContext;
typedef struct HCdvdStreamSlot HCdvdStreamSlot;
typedef struct HCdvdStreamPosition HCdvdStreamPosition;

/*
 * The CDVD callbacks are also used by the ADX/CRI streaming backends.  These
 * records are intentionally described by their retail offsets: the backend
 * hands us opaque records, but the callbacks below operate on the fields
 * shown here (rather than relying on untyped address arithmetic).
 * The callback slots are the vendor RtFileSystem ones (same layout as HCdvdFileContext).
 */
struct HCdvdStreamContext
{
    u32 unused0000; /* part of a whole-struct copy; no code reads it */
    u32 count; // 0x04
    u8 unused0008[0x0c]; /* part of a whole-struct copy; no code reads it */
    void* fsGetObject;
    void* fsClose;
    u8 unused001c[0x0c]; /* part of a whole-struct copy; no code reads it */
    void* open;
    void* close;
    void* read;
    void* write;
    void* setPosition;
    u8 unused003c[8]; /* part of a whole-struct copy; no code reads it */
    void* isEOF;
    u8 unused0048[4]; /* part of a whole-struct copy; no code reads it */
    void* fExists;
    u8 unused0050[8]; /* part of a whole-struct copy; no code reads it */
    HCdvdStreamSlot* slots; // 0x58
};

/* Stream callbacks copy this position record as a quadword. */
struct HCdvdStreamPosition
{
    s64 position;
} __attribute__((aligned(16)));

struct HCdvdStreamSlot
{
    u64 length;                  // 0x00. Memory-slot byte count
    u8 unused0008[0x08]; /* part of a whole-struct copy; no code reads it */
    HCdvdStreamPosition position; // 0x10. Stream position record
                                 // 0x18. (spare half of the record)
    u64 unused0020;                   // 0x20
    u8 unused0028[0x08]; /* part of a whole-struct copy; no code reads it */
    u32 unused0030;                   // 0x30
    u32 unused0034;                   // 0x34
    u32 operation;               // 0x38. Written per callback: the cached open stores 2 and a successful HDD read stores 3; the HDD open does not write it and close tests it as 1, so it is not a reliable discriminator of the data view
    u32 active;                  // 0x3c
    u8 unused0040[0x10]; /* part of a whole-struct copy; no code reads it */
    HCdvdStreamContext* context; // 0x50
    u8 unused0054[0x14]; /* part of a whole-struct copy; no code reads it */
    u8* source;                  // 0x68
    u32 sourceStride;            // 0x6c
    union /* tagged: operation */
    {
        HCdvdCache cache;        // 0x70. Cached-file view (operation 2)
        struct
        {
            u8 pad70[0x04];
            s32 descriptor;      // 0x74. HDD file-slot view (operation 3)
        } file;
    } data;
    u8 unused0104[0x0c]; /* part of a whole-struct copy; no code reads it */
};

static const char* const sBtlModelDirNames[26] = {
    "\\", "\\BATTLE\\", "\\BATTLE\\CUTIN\\",
    "\\BATTLE\\CUTIN\\C71_C80_L_L_1\\", "\\BATTLE\\CUTIN\\C82_L_L_1\\", "\\BATTLE\\CUTIN\\C90_L_L_1\\",
    "\\BATTLE\\CUTIN\\C93_L_L_1\\", "\\BATTLE\\CUTIN\\EPL\\", "\\BATTLE\\CUTIN\\MIXRAID\\",
    "\\BATTLE\\EFFECT\\", "\\BATTLE\\PANEL\\", "\\BATTLE\\RESULT\\",
    "\\BATTLE\\SHUFFLE\\", "\\MODEL\\", "\\MODEL\\FACILITYP\\",
    "\\MODEL\\FIELD\\", "\\MODEL\\NPC\\", "\\MODEL\\PACK\\",
    "\\MODEL\\PERSONA\\", "\\MODEL\\SYMBOL\\", "\\MODEL\\WEAPON\\",
    "\\SKILL\\", "\\SND_BENC\\", "\\SND_BENC\\BOSS\\",
    "\\SND_BENC\\PANEL\\", ""
};
extern const char* gBtlModelDirCommands[];
/* Index i corresponds to gGameDirCommands[i] (retail table 0x5ce780): binary directory-list blobs, not
 * names. H_Cdvd_SelectDirectory passes the match to VOL (data.cvm); entry 101 is \FIELD\SCRIPT\. */
static const char* const sGameDirNames[124] = {
    "\\", "\\BUSTUP\\", "\\CAMP\\",
    "\\CAMP\\COMMU\\", "\\CAMP\\COMMU\\TIM2_BUSTUP\\", "\\CAMP\\COMMU\\TIM2_LAEGE\\",
    "\\CAMP\\COMU\\", "\\CAMP\\FONT\\", "\\CAMP\\PERSONA\\",
    "\\CAMP\\STATUS\\", "\\CARD\\", "\\CARD\\MISC\\",
    "\\CARD\\PERSONA\\", "\\CARD\\SARCANA\\", "\\CUTIN\\",
    "\\CUTIN\\SHAPE\\", "\\EFFECT\\", "\\EVENT\\",
    "\\EVENT\\E010\\", "\\EVENT\\E040\\", "\\EVENT\\E050\\",
    "\\EVENT\\E060\\", "\\EVENT\\E070\\", "\\EVENT\\E080\\",
    "\\EVENT\\E090\\", "\\EVENT\\E100\\", "\\EVENT\\E110\\",
    "\\EVENT\\E120\\", "\\EVENT\\E130\\", "\\EVENT\\E140\\",
    "\\EVENT\\E150\\", "\\EVENT\\E160\\", "\\EVENT\\E170\\",
    "\\EVENT\\E180\\", "\\EVENT\\E190\\", "\\EVENT\\E200\\",
    "\\EVENT\\E210\\", "\\EVENT\\E220\\", "\\EVENT\\E230\\",
    "\\EVENT\\E240\\", "\\EVENT\\E250\\", "\\EVENT\\E260\\",
    "\\EVENT\\E270\\", "\\EVENT\\E280\\", "\\EVENT\\E290\\",
    "\\EVENT\\E300\\", "\\EVENT\\E310\\", "\\EVENT\\E320\\",
    "\\EVENT\\E330\\", "\\EVENT\\E340\\", "\\EVENT\\E400\\",
    "\\EVENT\\E410\\", "\\EVENT\\E420\\", "\\EVENT\\E430\\",
    "\\EVENT\\E440\\", "\\EVENT\\E460\\", "\\EVENT\\E500\\",
    "\\EVENT\\E510\\", "\\EVENT\\E520\\", "\\EVENT\\E530\\",
    "\\EVENT\\E540\\", "\\EVENT\\E560\\", "\\EVENT\\E570\\",
    "\\EVENT\\E580\\", "\\EVENT\\E590\\", "\\EVENT\\E600\\",
    "\\EVENT\\E610\\", "\\EVENT\\E620\\", "\\EVENT\\E630\\",
    "\\EVENT\\E640\\", "\\EVENT\\E650\\", "\\EVENT\\E660\\",
    "\\EVENT\\E670\\", "\\EVENT\\E680\\", "\\EVENT\\E690\\",
    "\\EVENT\\E700\\", "\\EVENT\\E730\\", "\\EVENT\\E740\\",
    "\\EVENT\\E750\\", "\\EVENT\\E760\\", "\\EVENT\\E770\\",
    "\\EVENT\\E800\\", "\\EVENT\\E810\\", "\\EVENT\\E820\\",
    "\\EVENT\\E830\\", "\\EVENT\\E840\\", "\\EVENT\\E850\\",
    "\\EVENT\\E860\\", "\\EVENT\\E900\\", "\\EVENT\\E910\\",
    "\\EVENT\\E990\\", "\\EVENT\\SYS\\", "\\FACILITY\\",
    "\\FIELD\\", "\\FIELD\\BTL_EFFECT\\", "\\FIELD\\EFFECT\\",
    "\\FIELD\\GRMD\\", "\\FIELD\\ICON\\", "\\FIELD\\MAP\\",
    "\\FIELD\\PACK\\", "\\FIELD\\RMD\\", "\\FIELD\\SCRIPT\\",
    "\\FIELD\\TABLE\\", "\\FONT\\", "\\FONT\\SIZE12\\",
    "\\FTP_IRX\\", "\\HELP\\", "\\ICON\\",
    "\\IRX_NEW\\", "\\LMAP\\", "\\OPED\\",
    "\\SCRIPT\\", "\\SCRIPT\\EVENT\\", "\\SFD\\",
    "\\SMAP\\", "\\SMAP\\SYMBOL\\", "\\SOUND\\",
    "\\SOUND\\SPU\\", "\\SOUND\\VOICE\\", "\\SOUND2\\",
    "\\SOUND2\\BATTLE\\", "\\SOUND2\\EVENT\\", "\\STRATUM\\",
    ""
};
extern const char* gGameDirCommands[];

extern void* func_004bfd50(void* key);
extern s32 func_004bf6e0(void* context, s32 count, void* key, void* callbackData);
extern void* func_0054d390(void);
extern void func_0054b2e8(void* handle, const char* name);
extern void func_0054d0a0(void* handle, const char* name);
extern const char gCvmDirectoryDataAfs[];
/* Called both with (path, mode, flags) and, by the delete callback, with only
 * (path, mode); keep the declaration unprototyped. */
extern s32 func_00508670();
extern s32 func_00508a78(s32 fd, s32 value, s32 origin);
extern void func_00508900(s32 fd);
extern s32 func_00508cb8(s32 fd, const void* dst, u32 size);
extern s32 func_00508f28(s32 fd, void* dst, u32 size);
extern void func_0050a888(const char* path, void* unused);
extern void func_00505e48(const char* message, ...);
extern s32 func_00566b08(void* volumeName, const void* directoryData);
extern void func_00580378(void* handle, const char* name);
extern void func_00584290(void* handle, const char* name);

#define HCDVD_ALLOC(count, size, flags) \
    RwCalloc((count), (size), (flags))
#define HCDVD_FREE(ptr) RwFree((ptr))
extern void H_Cdvd_CacheAddEntry(HCdvdRequest* requestData, void* fileMemory, u32 fileSize,
                          const char* path);

extern void H_Cdvd_SplitPath(const char* path, char* fileNameDst, char* dirDst);
extern void H_Cdvd_SelectDirectory(const char* dir);
extern void H_Cdvd_ParseArchive(HCdvdRequest* request);
extern ADXF func_0053c910(const char* path, s32 mode);
extern void func_0053cdd0(ADXF adxf);
extern u32 func_0053d380(ADXF adxf, u32 sectorCount, void* buffer);
extern u32 func_0053d968(ADXF adxf);
extern u32 func_0053db90(ADXF adxf);

#define HCDVD_CACHE_MAX 256

static HCdvd sCdvdListHead;                    // 007e0380. Dummy head
static HCdvdCache sCdvdCache[HCDVD_CACHE_MAX]; // 007d6f80

static const char* sCdvdVolumePrefix = "VOL:";
static const char* sCdvdVolumePrefixB = "VOL:";   // 007cb1bc: H_Cdvd_BuildVolumePaths has its own copy, next to the one above
static const char* sCdvdBattlePrefix = "BTL:";

static const char* sCdvdBtlDirectories[] = {
    "\\",
    "\\BATTLE\\",
    "\\BATTLE\\CUTIN\\",
    "\\BATTLE\\CUTIN\\C71_C80_L_L_1\\",
    "\\BATTLE\\CUTIN\\C82_L_L_1\\",
    "\\BATTLE\\CUTIN\\C90_L_L_1\\",
    "\\BATTLE\\CUTIN\\C93_L_L_1\\",
    "\\BATTLE\\CUTIN\\EPL\\",
    "\\BATTLE\\CUTIN\\MIXRAID\\",
    "\\BATTLE\\EFFECT\\",
    "\\BATTLE\\PANEL\\",
    "\\BATTLE\\RESULT\\",
    "\\BATTLE\\SHUFFLE\\",
    "\\MODEL\\",
    "\\MODEL\\FACILITYP\\",
    "\\MODEL\\FIELD\\",
    "\\MODEL\\NPC\\",
    "\\MODEL\\PACK\\",
    "\\MODEL\\PERSONA\\",
    "\\MODEL\\SYMBOL\\",
    "\\MODEL\\WEAPON\\",
    "\\SKILL\\",
    "\\SND_BENC\\",
    "\\SND_BENC\\BOSS\\",
    "\\SND_BENC\\PANEL\\",
    ""
};


// FUN_001007f0
void H_Cdvd_Noop()
{
}

// FUN_00100800
void H_Cdvd_Init()
{
    s32 i;
    HCdvdCache* cache;

    sceCdInit(SCECdINIT);
    sceCdMmode(SCECdDVD);
    sceCdDiskReady(0);

    sCdvdListHead.prev = NULL;
    sCdvdListHead.next = NULL;
    sCdvdListHead.request.fileMemory = NULL;
    sCdvdListHead.request.fileSize = 0;
    sCdvdListHead.request.hasExternalMemory = false;

    i = 0;
    cache = sCdvdCache;
    for (; i < HCDVD_CACHE_MAX; i++)
    {
        cache[i].isValid = false;
    }

    sCdvdListHead.request.adxf = NULL;
}

/* Tests whether a file exists on the disc: builds the upper-case volume path, selects its directory, tries to open it
 * and closes it again; prints ' TRUE ' / ' FALSE '. */
// FUN_001008b0
u32 H_Cdvd_FileExists(const char* path)
{
    char unusedUppercasePath[256];
    char fileName[256];
    char dir[256];
    char uppercasePath[256];
    ADXF adxf;

    printf(" Exist %s\n", path);
    H_Cdvd_BuildPathUppercase(path, unusedUppercasePath);
    H_Cdvd_BuildPathUppercase(path, uppercasePath);
    H_Cdvd_SplitPath(uppercasePath, fileName, dir);
    H_Cdvd_SelectDirectory(dir);

    adxf = func_0053c910(fileName, 0);
    if (adxf == NULL)
    {
        printf(" FALSE \n");
        return false;
    }

    func_0053cdd0(adxf);
    printf(" TRUE \n");
    return true;
}

#pragma push
/* Removing this worsens FUN_00100980 (nd95 -> nd143) - measured W161. */
#pragma opt_loop_invariants on
// FUN_00100980
void H_Cdvd_Read(void)
{
    /* CRI handoff: 53c910 opens, 53d968 gives the sector count (0x800 bytes each), 53d380 requests that count,
     * 53db90 polls and 53cdd0 closes. The ADXF size is in bytes. Open failure leaves the request queued and
     * ends the pass.
     * The poll values only match the request states numerically: poll 3 starts finalisation, while poll 4
     * closes and requeues the read just like a sector count mismatch. Request state HCDVD_READ_COMPLETE (4)
     * means done; only then does this pump account for pending releases. */
    HCdvd* cdvd;
    HCdvd* prev;
    HCdvd* next;
    s16 i;
    u32 readResult;

    cdvd = sCdvdListHead.next;
    if (cdvd == NULL)
    {
        return;
    }
    do
    {
        switch (cdvd->request.readState)
        {
        case HCDVD_READ_QUEUED:
            cdvd->request.readPollCount = 0;
            H_Cdvd_SelectDirectory(cdvd->request.dir);
            cdvd->request.adxf = func_0053c910(cdvd->request.fileName, 0);
            if (cdvd->request.adxf == NULL)
        {
            break;
        }

            cdvd->request.readByteSize = cdvd->request.adxf->fileSize;
            cdvd->request.fileSize = cdvd->request.readByteSize;
            cdvd->request.readState = HCDVD_READ_OPENED;
        /* fallthrough */

        case HCDVD_READ_OPENED:
            if (cdvd->request.fileMemory == NULL)
        {
            if (cdvd->request.fileMode == HCDVD_FILENORMAL)
            {
                cdvd->request.unalignedFileMemory =
                    RwMalloc(func_0053d968(cdvd->request.adxf) * 0x800 + 0x40,
                             rwMEMHINTDUR_GLOBAL);
            }
            else
            {
                cdvd->request.unalignedFileMemory =
                    RwMalloc(func_0053d968(cdvd->request.adxf) * 0x800 + 0x140,
                             rwMEMHINTDUR_GLOBAL);
            }

            if (cdvd->request.unalignedFileMemory == NULL)
            {
                return;
            }

            {
                s32 address;
                s32 alignedAddress;

                address = (s32)(uintptr_t)cdvd->request.unalignedFileMemory;
                alignedAddress = (address / 0x40) * 0x40;
                if ((address % 0x40) != 0)
                {
                    alignedAddress += 0x40;
                }
                cdvd->request.fileMemory = (void*)alignedAddress;
            }
        }

            readResult = func_0053d380(cdvd->request.adxf, func_0053d968(cdvd->request.adxf), cdvd->request.fileMemory);
            if (readResult != func_0053d968(cdvd->request.adxf))
        {
            func_0053cdd0(cdvd->request.adxf);
            cdvd->request.adxf = NULL;

            if (cdvd->request.hasExternalMemory == false)
            {
                RwFree(cdvd->request.unalignedFileMemory);
                cdvd->request.fileMemory = NULL;
                cdvd->request.unalignedFileMemory = NULL;
            }

            cdvd->request.readState = HCDVD_READ_QUEUED;
            break;
        }

            cdvd->request.readState = HCDVD_READ_IN_PROGRESS;
        /* fallthrough */

        case HCDVD_READ_IN_PROGRESS:
            cdvd->request.readPollCount++;
            readResult = func_0053db90(cdvd->request.adxf);
            if (readResult == HCDVD_ADXF_POLL_FINISH)
        {
            cdvd->request.readState = HCDVD_READ_FINALIZING;
            if (cdvd->request.fileMode != HCDVD_FILENORMAL)
            {
                memset((u8*)cdvd->request.fileMemory + cdvd->request.readByteSize, 0, 0x100);
            }
        }
            else
        {
            if (readResult != HCDVD_ADXF_POLL_REQUEUE)
            {
                break;
            }
            func_0053cdd0(cdvd->request.adxf);
            cdvd->request.adxf = NULL;
            cdvd->request.readState = HCDVD_READ_QUEUED;

            if (cdvd->request.hasExternalMemory == false)
            {
                RwFree(cdvd->request.unalignedFileMemory);
                cdvd->request.fileMemory = NULL;
                cdvd->request.unalignedFileMemory = NULL;
            }

            return;
        }
        /* fallthrough */

        case HCDVD_READ_FINALIZING:
            H_Cdvd_ParseArchive(&cdvd->request);
            cdvd->request.readState = HCDVD_READ_COMPLETE;
            func_0053cdd0(cdvd->request.adxf);
            cdvd->request.adxf = NULL;
        /* fallthrough */

        case HCDVD_READ_COMPLETE:
            break;
        }
            if (cdvd->request.readState != HCDVD_READ_COMPLETE)
        {
            return;
        }

            next = cdvd->next;
            cdvd->request.refCount -= cdvd->request.pendingDestroyCount;
            cdvd->request.pendingDestroyCount = 0;
            if (cdvd->request.refCount < 1)
        {
            {
                HCdvd* next2;

                prev = cdvd->prev;
                next2 = cdvd->next;
                prev->next = next2;
                if (next2 != NULL)
                {
                    next2->prev = prev;
                }
            }

            if (cdvd->request.fileMemory != NULL && cdvd->request.hasExternalMemory == false)
            {
                RwFree(cdvd->request.unalignedFileMemory);
                cdvd->request.fileMemory = NULL;
                cdvd->request.unalignedFileMemory = NULL;
            }

            for (i = 0; i < HCDVD_CACHE_MAX; i++)
            {
                if (sCdvdCache[i].isValid &&
                    sCdvdCache[i].ownerKey == &cdvd->request)
                {
                    sCdvdCache[i].isValid = false;
                }
            }

            if (cdvd->request.adxf != NULL)
            {
                func_0053cdd0(cdvd->request.adxf);
                cdvd->request.adxf = NULL;
            }

            RwFree(cdvd);
        }

            cdvd = next;
    } while (cdvd != NULL);
}
            #pragma pop

/* Reuse a request by prefixed path alone, raising its reference count. Neither fileMode nor cached members
 * enter the comparison: the first request determines parsing. Otherwise append a new request in state QUEUED. */
// FUN_00100d80
HCdvd* H_Cdvd_Request(const char* path, u32 fileMode)
{
    HCdvd* previous;
    HCdvd* next;
    HCdvd* cdvd;
    char uppercasePath[256];

    H_Dbprt_FmtLog("REQ CDVD %s", path);
    previous = &sCdvdListHead;
    H_Cdvd_BuildPathUppercase(path, uppercasePath);

    if (sCdvdListHead.next != NULL)
    {
        while (true)
        {
            if (strcmp(uppercasePath, previous->request.path) == 0)
            {
                previous->request.refCount++;
                return previous;
            }

            next = previous->next;
            if (next == NULL)
            {
                break;
            }

            previous = next;
        }
    }

    cdvd = RwCalloc(
        1, sizeof(HCdvd), rwMEMHINTDUR_GLOBAL);
    H_Cdvd_BuildPathUppercase(path, cdvd->request.path);
    H_Cdvd_BuildVolumePaths(cdvd->request.path, cdvd->request.fileName, cdvd->request.dir);

    cdvd->request.readState = HCDVD_READ_QUEUED;
    previous->next = cdvd;
    cdvd->prev = previous;
    cdvd->next = NULL;
    cdvd->request.fileMemory = NULL;
    cdvd->request.hasExternalMemory = false;
    cdvd->request.fileMode = fileMode;
    cdvd->request.refCount = 1;
    cdvd->request.adxf = NULL;
    return cdvd;
}


#pragma push
/* Removing this loses H_Cdvd_Destroy (MATCH nd0 -> MISMATCH nd121) - measured W161. */
#pragma opt_loop_invariants on
/* Only a QUEUED request drops its reference immediately. Every other state, even COMPLETE, queues a release for
 * H_Cdvd_Read. On the last release the owner is unlinked and its cache entries invalidated. */
// FUN_00100ec0
u32 H_Cdvd_Destroy(HCdvd* cdvd)
{
    HCdvd* prev;
    HCdvd* next;
    s32 i;

    if (cdvd->request.readState != HCDVD_READ_QUEUED)
    {
        cdvd->request.pendingDestroyCount++;
        return true;
    }

    cdvd->request.refCount--;
    if (cdvd->request.refCount > 0)
    {
        return true;
    }

    prev = cdvd->prev;
    next = cdvd->next;
    prev->next = next;
    if (next != NULL)
    {
        next->prev = prev;
    }

    if (cdvd->request.fileMemory != NULL && cdvd->request.hasExternalMemory == false)
    {
        RwFree(cdvd->request.unalignedFileMemory);
        cdvd->request.fileMemory = NULL;
        cdvd->request.unalignedFileMemory = NULL;
    }

    for (i = 0; i < HCDVD_CACHE_MAX; i++)
    {
        if (sCdvdCache[i].isValid &&
            sCdvdCache[i].ownerKey == &cdvd->request)
        {
            sCdvdCache[i].isValid = false;
        }
    }

    if (cdvd->request.adxf != NULL)
    {
        func_0053cdd0(cdvd->request.adxf);
        cdvd->request.adxf = NULL;
    }

    RwFree(cdvd);
    return true;
}


/* Builds the volume path 'VOL:\' + path with letters upper-cased and '/' turned into '\' (at most 255 characters). */
// FUN_00101010
void H_Cdvd_BuildPathUppercase(const char* src, char* dst)
{
    char currChar;
    char* pathBase;
    size_t basePathLen;
    u32 i;
    char* dstPtr;
    s32 slash;
    s32 backslash;

    pathBase = "VOL:\\";
    strcpy(dst, pathBase);
    basePathLen = strlen(pathBase);
    i = 0;
    dstPtr = dst + basePathLen;
    slash = 0x2f;
    backslash = 0x5c;

    while (i < 0xff)
    {
        currChar = src[i];
        if (currChar == '\0')
        {
            dst[i + basePathLen] = '\0';
            return;
        }

        if (currChar == slash)
        {
            dstPtr[i] = backslash;
        }
        else if (currChar >= 'a' && currChar <= 'z')
        {
            dstPtr[i] = currChar - 0x20;
        }
        else
        {
            dstPtr[i] = currChar;
        }

        i++;
    }
}

/* Splits a path into the directory (up to the last '\') and the file name prefixed with the volume prefix. */
// FUN_00101100
void H_Cdvd_SplitPath(const char* path, char* fileNameDst, char* dirDst)
{
    char reversedName[256];
    u32 pathLength;
    u32 nameLength;
    u32 reverseIndex;
    u32 outputIndex;
    char current;

    strcpy(fileNameDst, sCdvdVolumePrefix);
    strcpy(dirDst, path);
    pathLength = strlen(dirDst);
    for (reverseIndex = 1; reverseIndex < pathLength; reverseIndex++)
    {
        current = dirDst[pathLength - reverseIndex];
        if (current == '\\')
        {
            dirDst[pathLength - (reverseIndex - 1)] = '\0';
            reversedName[reverseIndex - 1] = '\0';
            break;
        }
        reversedName[reverseIndex - 1] = current;
    }

    nameLength = strlen(reversedName);
    for (outputIndex = 0; outputIndex < nameLength; outputIndex++)
    {
        fileNameDst[strlen(sCdvdVolumePrefix) + nameLength - outputIndex - 1] =
            reversedName[outputIndex];
    }
    fileNameDst[strlen(sCdvdVolumePrefix) + nameLength] = '\0';
}

/* Request paths arrive uppercased with backslashes and a VOL: prefix. Match the normalised directory at +4
 * against up to 200 sCdvdBtlDirectories entries to choose BTL: rather than VOL: for the basename.
 * H_Cdvd_FileExists instead probes with a VOL: basename. */
// FUN_00101240
s32 H_Cdvd_BuildVolumePaths(const char* path, char* fileNameDst, char* dirDst)
{
    char reverseFileName[256];
    char normalizedDir[256];
    u32 pathLength;
    u32 fileNameLength;
    u32 reverseIndex;
    u32 directoryIndex;
    u32 outputIndex;
    char current;

    strcpy(dirDst, path);
    pathLength = strlen(dirDst);
    for (reverseIndex = 1; reverseIndex < pathLength; reverseIndex++)
    {
        current = dirDst[pathLength - reverseIndex];
        if (current == '\\')
        {
            dirDst[pathLength - (reverseIndex - 1)] = '\0';
            reverseFileName[reverseIndex - 1] = '\0';
            break;
        }
        reverseFileName[reverseIndex - 1] = current;
    }

    H_Cdvd_NormalizePath(dirDst, normalizedDir);
    strcpy(fileNameDst, sCdvdVolumePrefixB);
    for (directoryIndex = 0; directoryIndex < 0xc8; directoryIndex++)
    {
        if (sCdvdBtlDirectories[directoryIndex][0] == '\0')
        {
            break;
        }
        if (strcmp(sCdvdBtlDirectories[directoryIndex], &normalizedDir[4]) == 0)
        {
            strcpy(fileNameDst, sCdvdBattlePrefix);
        }
    }

    fileNameLength = strlen(reverseFileName);
    for (outputIndex = 0; outputIndex < fileNameLength; outputIndex++)
    {
        fileNameDst[strlen(sCdvdVolumePrefixB) + fileNameLength - outputIndex - 1] =
            reverseFileName[outputIndex];
    }
    fileNameDst[strlen(sCdvdVolumePrefixB) + fileNameLength] = '\0';
    return 0;
}

/* Copies a path removing the './' and '../' components (a '../' drops the previous directory). */
// FUN_001013F0
void H_Cdvd_NormalizePath(const char* src, char* dst)
{
    s32 scanIndex;
    s32 readIndex;
    s32 writeIndex;
    const char* sourcePtr;
    s32 currChar;

    writeIndex = 0;
    readIndex = 0;
    for (; readIndex < 0xfd; readIndex++)
    {
        sourcePtr = src + readIndex;
        currChar = sourcePtr[0];
        if (currChar == '\0')
        {
            dst[writeIndex] = '\0';
            return;
        }

        if ((currChar == '.' && sourcePtr[1] == '.' && sourcePtr[2] == '\\') ||
            (currChar == '.' && sourcePtr[1] == '.' && sourcePtr[2] == '/'))
        {
            readIndex += 2;
            if (writeIndex > 2)
            {
                for (scanIndex = writeIndex - 2; scanIndex >= 0; scanIndex--)
                {
                    if (dst[scanIndex] == '\\' || dst[scanIndex] == '/')
                    {
                        writeIndex = scanIndex + 1;
                        break;
                    }
                }
            }
        }
        else if ((currChar == '.' && sourcePtr[1] == '\\') ||
                 (currChar == '.' && sourcePtr[1] == '/'))
        {
            readIndex++;
        }
        else
        {
            dst[writeIndex] = currChar;
            writeIndex++;
        }
    }
}
#pragma pop

extern u32 sVolumeNameBtl;

extern u32 sVolumeNameVol;

/* Before opening the basename, match the normalised directory at +4 against the battle list, then the game list
 * (each ends at a sentinel or 300 entries). Pass the matching binary directory command to func_00566b08. This
 * lookup is separate from the prefix choice in H_Cdvd_BuildVolumePaths. */
// FUN_00101520
void H_Cdvd_SelectDirectory(const char* dir)
{
    char normalized[256];
    s16 i;
    const char* source;
    const char** command;

    H_Cdvd_NormalizePath(dir, normalized);
    i = 0;
    while (i < 300)
    {
        source = sBtlModelDirNames[i];
        if (source[0] == '\0')
        {
            break;
        }
        if (strcmp(source, normalized + 4) == 0)
        {
            command = &gBtlModelDirCommands[i];
            do
            {
            } while (func_00566b08(&sVolumeNameBtl, *command) != 0);
            return;
        }
        i++;
    }

    i = 0;
    while (i < 300)
    {
        source = sGameDirNames[i];
        if (source[0] == '\0')
        {
            printf(" SetDir Error [ %s ] \n", normalized + 4);
            return;
        }
        if (strcmp(source, normalized + 4) == 0)
        {
            command = &gGameDirCommands[i];
            while (true)
            {
                s32 result = func_00566b08(&sVolumeNameVol, *command);
                if (result == 0)
                {
                    return;
                }
                printf("rofs err %d\n", result);
            }
        }
        i++;
    }
}

// FUN_001016b0
u32 H_Cdvd_IsFileLoaded(HCdvd* cdvd)
{
    return cdvd->request.readState == 4;
}

/* Stream-open callback of the 'pak:' file system: finds the normalised path in the file cache and copies that entry
 * into the stream slot (operation 2); returns 1 on a hit, 2 otherwise. */
// FUN_001016d0
s32 H_Cdvd_StreamAttachCacheEntry(void* unused, void* slotData, uintptr_t pathOrMode)
{
    char uppercasePath[256];
    char normalizedPath[256];
    char cachePath[256];
    s32 i;
    HCdvdStreamSlot* slot = (HCdvdStreamSlot*)slotData;

    (void)unused;
    if (pathOrMode == 1)
    {
        return 2;
    }

    H_Cdvd_BuildPathUppercase((const char*)pathOrMode, uppercasePath);
    H_Cdvd_NormalizePath(uppercasePath, normalizedPath);
    for (i = 0; i < HCDVD_CACHE_MAX; i++)
    {
        if (!sCdvdCache[i].isValid)
        {
            continue;
        }
        H_Cdvd_NormalizePath(sCdvdCache[i].path, cachePath);
        if (strcmp(cachePath, normalizedPath) == 0)
        {
            memcpy(&slot->data.cache, &sCdvdCache[i], sizeof(HCdvdCache));
            slot->data.cache.fileOffset = 0;
            slot->length = (s32)slot->data.cache.fileSize;
            slot->unused0020 = 0;
            slot->position.position = 0;
            slot->unused0030 = 0;
            slot->operation = 2;
            slot->active = 1;
            return 1;
        }
    }
    return 2;
}

// FUN_00101800
static void H_Cdvd_StreamNoop(void)
{
}

// FUN_00101810
u32 H_Cdvd_StreamReadChunk(void* slotData, void* dst, u32 size)
{
    HCdvdCache* data = &((HCdvdStreamSlot*)slotData)->data.cache;
    u32 available;
    u32 amount;

    if ((s32)data->fileSize <= (s32)data->fileOffset)
    {
        return 0;
    }

    available = data->fileSize - data->fileOffset;
    amount = size;
    if (available < amount)
    {
        amount = available;
    }
    memcpy(dst, (u8*)data->fileMemory + data->fileOffset, amount);
    data->fileOffset += amount;
    return amount;
}

// FUN_001018a0
static u32 H_Cdvd_StreamComplete(HCdvdStreamSlot* slot)
{
    HCdvdCache* data = &slot->data.cache;

    return -((s32)data->fileSize <= (s32)data->fileOffset);
}


/* Seek callback (RtFile setPosition) of the 'pak:' file system for the modes 1 / 2 / 3 (RTFILE_POS_BEGIN / CURRENT /
 * END): moves the cached file's offset (mode 1: offset + amount, limited to the file size; mode 2: offset + min(amount, file size), with no clamp
 * of the sum, so the offset can pass the end; mode 3: file size + amount, or size - 1 past the end) and returns the new position; other
 * modes report 1. */
// FUN_001018C0
void H_Cdvd_StreamSeek(void* resultData, void* slotData, u32 amount, s32 mode)
{
    HCdvdCache* data = &((HCdvdStreamSlot*)slotData)->data.cache;
    HCdvdStreamPosition result;
    u32 value;

    if (mode == 1)
    {
        value = data->fileOffset + amount;
        if (value > data->fileSize)
        {
            value = data->fileSize;
        }
        data->fileOffset = value;
        result.position = (s32)data->fileOffset;
        *(HCdvdStreamPosition*)resultData = result;
    }
    else if (mode == 2)
    {
        if (amount > data->fileSize)
        {
            amount = data->fileSize;
        }
        value = data->fileOffset + amount;
        data->fileOffset = value;
        result.position = (s32)data->fileOffset;
        *(HCdvdStreamPosition*)resultData = result;
    }
    else if (mode == 3)
    {
        value = data->fileSize + amount;
        if (value > data->fileSize)
        {
            value = data->fileSize - 1;
        }
        data->fileOffset = value;
        result.position = (s32)data->fileOffset;
        *(HCdvdStreamPosition*)resultData = result;
    }
    else
    {
        result.position = 1;
        *(HCdvdStreamPosition*)resultData = result;
    }
}
// FUN_001019A0
static HCdvdStreamSlot* H_Cdvd_StreamGetSlot(HCdvdStreamContext* context, u32 index)
{
    HCdvdStreamSlot* result;

    if (index < context->count)
    {
        result = &context->slots[index];
    }
    else
    {
        result = NULL;
    }
    return result;
}

// FUN_001019e0
void H_Cdvd_StreamContextFree(void* contextData)
{
    HCdvdStreamContext* context = (HCdvdStreamContext*)contextData;
    HCDVD_FREE(context->slots);
}

// FUN_00101a10
s32 H_Cdvd_IsCached(void* unused, const char* path)
{
    char uppercasePath[256];
    char normalizedPath[256];
    char cachePath[256];
    s32 i;

    (void)unused;
    H_Cdvd_BuildPathUppercase(path, uppercasePath);
    H_Cdvd_NormalizePath(uppercasePath, normalizedPath);
    for (i = 0; i < HCDVD_CACHE_MAX; i++)
    {
        if (sCdvdCache[i].isValid)
        {
            H_Cdvd_NormalizePath(sCdvdCache[i].path, cachePath);
            if (strcmp(cachePath, normalizedPath) == 0)
            {
                return 1;
            }
        }
    }
    return 0;
}

/* Builds and registers the 'pak:' RenderWare file system: a context with the cache-based stream callbacks and an
 * array of slots. */
// FUN_00101ad0
void* H_Cdvd_CreateArchiveFileSystem(s32 count, void* slotSource, s32 slotStride,
                                   void* prefix, void* name)
{
    s32 i;
    HCdvdStreamSlot* slot;
    HCdvdStreamSlot* slots;
    HCdvdStreamContext* context;

    if (func_004bfd50(name) != NULL)
    {
        return NULL;
    }

    context = (HCdvdStreamContext*)RwCalloc(1, 0x5c, 0x40000);
    context->fsGetObject = (void*)H_Cdvd_StreamGetSlot;
    context->fsClose = (void*)H_Cdvd_StreamContextFree;
    context->open = (void*)H_Cdvd_StreamAttachCacheEntry;
    context->close = (void*)H_Cdvd_StreamNoop;
    context->read = (void*)H_Cdvd_StreamReadChunk;
    context->isEOF = (void*)H_Cdvd_StreamComplete;
    context->setPosition = (void*)H_Cdvd_StreamSeek;
    context->fExists = (void*)H_Cdvd_IsCached;
    slots = (HCdvdStreamSlot*)RwCalloc(count, 0x110, 0x40000);
    context->slots = slots;
    for (i = 0; i < count; i++)
    {
        slot = &slots[i];
        slot->context = context;
        slot->source = (u8*)slotSource + i * slotStride;
        slot->sourceStride = slotStride;
    }
    if (func_004bf6e0(context, count, name, prefix) != 1)
    {
        printf("#### rtFSInitError = %d\n", i);
    }
    return context;
}

enum { fileSystemSlots = 5, fileSystemBufferSize = 0x800 };
extern u8 sHostFileBuffers[fileSystemSlots][fileSystemBufferSize]; // Host file buffers
extern u8 sArchiveFileBuffers[fileSystemSlots][fileSystemBufferSize]; // Archive file buffers
extern u8 sHddFileBuffers[fileSystemSlots][fileSystemBufferSize]; // HDD file buffers

/* Registers the host ('hst:'), archive ('pak:') and hard-disk ('hdd:') file systems with RenderWare. */
// FUN_00101C70
void H_Cdvd_InitFileSystems(void)
{
    static char prefix[8];
    static char name[8];
    typedef char* (*PathCopy)(char* dest, const char* source);
    PathCopy* copy;
    PathCopy* copyHdd;
    RtFileSystem* host;
    RtFileSystem* archive;
    RtFileSystem* hardDrive;

    FUN_004bfbb0(-1);
    copy = &rwGlobals.stringCopy;
    (*copy)(prefix, "hst:");
    (*copy)(name, "hst");
    if ((host = FUN_004c0fd0(fileSystemSlots, sHostFileBuffers[0], fileSystemBufferSize, prefix, name)) != NULL) {
        if (!FUN_004bfc80(host)) {
            printf(" (host) error file system\n");
            return;
        }
    } else {
        return;
    }

    (*copy)(prefix, "pak:");
    (*copy)(name, "pak");
    archive = H_Cdvd_CreateArchiveFileSystem(fileSystemSlots, sArchiveFileBuffers, fileSystemBufferSize, prefix, name);
    if (!FUN_004bfc80(archive)) {
        printf(" (pak)error file system\n");
    } else {
        FUN_004c0230(archive);
    }

    gHCdvdArchiveFsSetupFlag = 1;
    copyHdd = &rwGlobals.stringCopy;
    (*copyHdd)(prefix, "hdd:");
    (*copyHdd)(name, "hdd");
    hardDrive = H_Cdvd_CreateHddFileSystem(fileSystemSlots, sHddFileBuffers, fileSystemBufferSize, prefix, name);
    if (!FUN_004bfc80(hardDrive)) {
        printf(" (hdd)file system\n");
    }
}



/* measured: H_Cdvd_ParseArchive nd 125 -> 10 with loop invariants,
 * -> 4 with lifetimes, then -> 0 with the captured byte count preserved. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
#pragma opt_dead_assignments off
/* The request starts at HCdvd.request (+8), not the request base. NORMAL registers the whole buffer.
 * For archives register directory + member name, uppercased with backslashes, until an empty name (H_Cdvd_Read
 * zeroes a 0x100-byte tail). The cache borrows the data, copies 128 path bytes per slot and silently skips
 * insertion if all 256 slots are full. */
// FUN_00101E30
void H_Cdvd_ParseArchive(HCdvdRequest* request)
{
    enum { nameSize = sizeof(((ArchiveEntryHeader*)0)->fileName),
           sizeOffset = offsetof(ArchiveEntryHeader, fileSize) };
    char c;
    struct
    {
        char entryPath[256];
        char fileName[256];
        char directory[256];
    } work;
    u32 fileSize;
    s32 offset;
    s32 backslash;
    s32 slash;
    s32 i;
    s32 scan;
    char* cursor;
    u8* data;

    if (request->fileMode == HCDVD_FILENORMAL)
    {
        u32 readByteSize = request->readByteSize;
        H_Cdvd_CacheAddEntry(request, request->fileMemory, readByteSize, request->path);
        request->cacheCandidateCount = 1;
        return;
    }

    /* Copy the fixed-size request path, cutting it back to its directory
     * at each terminator encountered in the source buffer. */
    backslash = '\\';
    for (i = 0; i < (s32)sizeof(request->path); i++)
    {
        c = request->path[i];
        if (c != '\0')
        {
            work.directory[i] = c;
        }
        else
        {
            scan = i - 1;
            while (true)
            {
                cursor = &work.directory[scan];
                if (cursor[-1] == backslash)
                {
                    *cursor = '\0';
                    break;
                }
                scan--;
            }
        }
    }
    request->cacheCandidateCount = 0;
    offset = 0;
    while (true)
    {
        memcpy(work.entryPath, work.directory, nameSize);
        data = request->fileMemory;
        memcpy(work.fileName, data + offset, nameSize);
        if (work.fileName[0] == '\0')
        {
            return;
        }
        request->cacheCandidateCount++;
        {
            u32 fieldOffset = offset + sizeOffset;
            data = request->fileMemory;
            memcpy(&fileSize, data + fieldOffset, sizeof(fileSize));
        }
        offset += (s32)sizeof(ArchiveEntryHeader);
        strcat(work.entryPath, work.fileName);
        i = 0;
        backslash = '\\';
        slash = '/';
        while (i < 0xff)
        {
            char* normalized = &work.entryPath[i];
            c = *normalized;
            if (c >= 'a' && c <= 'z')
            {
                *normalized = c - 0x20;
            }
            c = *normalized;
            if (c == '\0')
            {
                break;
            }
            if (c == slash)
            {
                *normalized = backslash;
            }
            i++;
        }
        data = request->fileMemory;
        H_Cdvd_CacheAddEntry(request, data + offset, fileSize, work.entryPath);
        fileSize = ((s32)(fileSize + 0x3f) / 0x40) * 0x40;
        offset += fileSize;
    }
}
#pragma pop

#pragma push
/* Removing this loses H_Cdvd_CacheAddEntry (MATCH nd0 -> MISMATCH nd32) - measured W161. */
#pragma opt_loop_invariants on
// FUN_00102030
void H_Cdvd_CacheAddEntry(HCdvdRequest* requestData, void* fileMemory, u32 fileSize,
                   const char* path)
{
    s32 i;

    for (i = 0; i < HCDVD_CACHE_MAX; i++)
    {
        if (!sCdvdCache[i].isValid)
        {
            sCdvdCache[i].isValid = true;
            sCdvdCache[i].ownerKey = requestData;
            sCdvdCache[i].fileMemory = fileMemory;
            sCdvdCache[i].fileSize = fileSize;
            sCdvdCache[i].fileOffset = 0;
            memcpy(sCdvdCache[i].path, path, 128);
            return;
        }
    }
}
#pragma pop

/* Return the payload pointer for fileIdx and store the unpadded length in *fileSize. From fileMemory, skip each
 * preceding 0x100-byte header plus the size at +0xfc rounded up to 0x40 bytes. The caller must supply a valid
 * index in a loaded archive: there is no end, mode or load check. */
// FUN_00102100. Get file memory of a specific file in an archive (.PAC, .PAK or .BIN)
void* H_Cdvd_ArchiveGetFile(HCdvd* cdvd, s32 fileIdx, u32* fileSize)
{
    ArchiveEntryHeader entryHeader;
    u8* fileMemoryAddr;
    s32 alignedSize;
    s32 i;

    fileMemoryAddr = cdvd->request.fileMemory;
    for (i = 0; i < fileIdx; i++)
    {
        memcpy(&entryHeader, fileMemoryAddr, sizeof(ArchiveEntryHeader));

        fileMemoryAddr += sizeof(ArchiveEntryHeader);

        alignedSize = entryHeader.fileSize + 0x3f;
        alignedSize /= 0x40;
        
        fileMemoryAddr += (alignedSize * 0x40);
    }

    memcpy(&entryHeader, fileMemoryAddr, sizeof(ArchiveEntryHeader));
    *fileSize = entryHeader.fileSize;

    return fileMemoryAddr + sizeof(ArchiveEntryHeader);
}


/* Return the memory and size from the lowest-numbered matching cache slot, or NULL on a miss. Compare
 * normalised paths, not archive handles or member ordinals. */
// FUN_001021c0
void* H_Cdvd_CacheFindFile(const char* path, u32* fileSize)
{
    char uppercasePath[256];
    char normalizedPath[256];
    char cacheNormalizedPath[256];
    s32 i;

    if (path == (char*)1)
    {
        return NULL;
    }

    H_Cdvd_BuildPathUppercase(path, uppercasePath);
    H_Cdvd_NormalizePath(uppercasePath, normalizedPath);

    for (i = 0; i < HCDVD_CACHE_MAX; i++)
    {
        if (sCdvdCache[i].isValid)
        {
            H_Cdvd_NormalizePath(sCdvdCache[i].path, cacheNormalizedPath);

            if (strcmp(cacheNormalizedPath, normalizedPath) == 0)
            {
                *fileSize = sCdvdCache[i].fileSize;
                return sCdvdCache[i].fileMemory;
            }
        }
    }

    return NULL;
}

// FUN_001022e0
const char* H_Cdvd_ArchiveEntryName(HCdvd* cdvd, s32 entryIndex)
{
    s32 i;
    u8* entry;
    ArchiveEntryHeader header;

    entry = (u8*)cdvd->request.fileMemory;
    for (i = 0; i < entryIndex; i++)
    {
        memcpy(&header, entry, sizeof(header));
        if (header.fileName[0] == '\0')
        {
            return NULL;
        }
        entry += sizeof(header);
        entry += ((((s32)header.fileSize + 0x3f) / 0x40) * 0x40);
    }
    if (*(char*)entry == '\0')
    {
        return NULL;
    }
    return (const char*)entry;
}


/* opt_loop_invariants required: normalized_diff 121 without pragma, 0 with pragma (W310). */
// FUN_001023a0. Synchronous read
void H_Cdvd_ReadSync(HCdvd* cdvd)
{
    while (true)
    {
        if (!H_Cdvd_IsFileLoaded(cdvd))
        {
            H_Cdvd_Read();
        }
        else
        {
            break;
        }
    }
}

// FUN_001023f0
void H_Cdvd_StartPlayback(void* handle, const char* path, s32 synchronous)
{
    static char uppercasePath[256];
    static char fileName[256];
    static char directory[256];

    H_Cdvd_BuildPathUppercase(path, uppercasePath);
    H_Cdvd_SplitPath(uppercasePath, fileName, directory);
    H_Cdvd_SelectDirectory(directory);
    if (synchronous)
    {
        func_00584290(handle, fileName);
    }
    else
    {
        func_00580378(handle, fileName);
    }
}

// FUN_001024a0
void H_Cdvd_StartAfsLoad(s32 partitionId, const char* path, s32 flags, void* partitionInfo)
{
    static char uppercasePath[256];
    static char fileName[256];
    static char directory[256];

    H_Cdvd_BuildPathUppercase(path, uppercasePath);
    H_Cdvd_SplitPath(uppercasePath, fileName, directory);
    func_0053b868(partitionId, fileName, gCvmDirectoryDataAfs, partitionInfo);
    (void)flags;
}

// FUN_00102530
void H_Cdvd_StreamOpenByPath(void* handle, const char* path)
{
    static char uppercasePath[256];
    static char fileName[256];
    static char directory[256];
    void* stream;

    stream = func_0054d390();
    H_Cdvd_BuildPathUppercase(path, uppercasePath);
    H_Cdvd_SplitPath(uppercasePath, fileName, directory);
    H_Cdvd_SelectDirectory(directory);
    func_0054b2e8(stream, fileName);
    (void)handle;
}

// FUN_001025c0
void H_Cdvd_StreamOpenHandle(void* handle, const char* path)
{
    static char uppercasePath[256];
    static char fileName[256];
    static char directory[256];

    func_0054d390();
    H_Cdvd_BuildPathUppercase(path, uppercasePath);
    H_Cdvd_SplitPath(uppercasePath, fileName, directory);
    H_Cdvd_SelectDirectory(directory);
    func_0054d0a0(handle, fileName);
}

#pragma push
/* Removing this loses FUN_00102650 (MATCH nd0 -> MISMATCH nd32) - measured W161. */
#pragma opt_loop_invariants on
// FUN_00102650
void H_Cdvd_CacheAdd(void* requestData, void* fileMemory, u32 fileSize, const char* path)
{
    s32 i;

    for (i = 0; i < HCDVD_CACHE_MAX; i++)
    {
        if (!sCdvdCache[i].isValid)
        {
            sCdvdCache[i].isValid = true;
            sCdvdCache[i].ownerKey = requestData;
            sCdvdCache[i].fileMemory = fileMemory;
            sCdvdCache[i].fileSize = fileSize;
            sCdvdCache[i].fileOffset = 0;
            memcpy(sCdvdCache[i].path, path, 128);
            return;
        }
    }
}
#pragma pop

#pragma push
/* Removing this loses H_Cdvd_CacheAddArchiveEntries (MATCH nd0 -> MISMATCH nd67) - measured W161. */
#pragma opt_loop_invariants on
/* Adds every entry of a loaded archive to the file cache under 'path + entry name' until an entry with an empty name. */
// FUN_00102720
void H_Cdvd_CacheAddArchiveEntries(const char* pathPrefix, const void* archiveData)
{
    char c;
    char uppercasePath[256];
    char fileName[256];
    char entryPath[256];
    u32 fileSize;
    s32 offset;
    u32 alignedSize;
    s32 backslash;
    s32 slash;
    s32 i;

    H_Cdvd_BuildPathUppercase(pathPrefix, uppercasePath);
    offset = 0;
    while (true)
    {
        memcpy(entryPath, uppercasePath, 0xfc);
        memcpy(fileName, (const u8*)archiveData + offset, 0xfc);
        if (fileName[0] == '\0')
        {
            return;
        }
        memcpy(&fileSize, (const u8*)archiveData + (offset + 0xfc), 4);
        offset += 0x100;
        strcat(entryPath, fileName);
        i = 0;
        backslash = '\\';
        slash = '/';
        while (i < 0xff)
        {
            c = entryPath[i];
            if (c >= 'a' && c <= 'z')
            {
                entryPath[i] = c - 0x20;
            }
            c = entryPath[i];
            if (c == '\0')
            {
                break;
            }
            if (c == slash)
            {
                entryPath[i] = backslash;
            }
            i++;
        }
        H_Cdvd_CacheAdd((void*)archiveData, (u8*)archiveData + offset, fileSize,
                        entryPath);
        alignedSize = ((s32)(fileSize + 0x3f) / 0x40) * 0x40;
        fileSize = alignedSize;
        offset += alignedSize;
    }
}
#pragma pop

// FUN_00102870
void H_Cdvd_CacheRemove(void* requestData)
{
    s32 i;
    HCdvdCache* cache;
    HCdvdCache* curr;

    i = 0;
    cache = sCdvdCache;
    for (; i < HCDVD_CACHE_MAX; i++)
    {
        curr = &cache[i];

        if (curr->isValid && curr->ownerKey == requestData)
        {
            curr->isValid = false;
        }
    }
}
// FUN_001028d0
void H_Cdvd_HddFileIsEofStub(void)
{
    func_00505e48(" HDD EOF \n");
}





/* Open callback of the 'hdd:' file system: maps the open flags to PS2 flags, opens 'pfs0:' + the path and stores the
 * descriptor and file size; returns 1, 2 (no path) or 3 (open failed). The path is logged and `path + 4` appended to 'pfs0:' before the
 * NULL check, so a NULL path is not handled safely. */
// FUN_00102900
s32 H_Cdvd_HddFileOpen(void* unused, void* slot, const char* path, u32 flags)
{
    char uppercasePath[256];
    u32 openFlags = 0;
    HCdvdOpenSlot* openSlot = (HCdvdOpenSlot*)slot;

    (void)unused;
    func_00505e48(" hdd fopen = %s\n", path);
    strcpy(uppercasePath, "pfs0:");
    strcat(uppercasePath, path + 4);
    if (path == NULL)
    {
        return 2;
    }
    if ((flags & RTFS_OPEN_READ) != 0 && (flags & RTFS_OPEN_WRITE) != 0)
    {
        openFlags |= SCE_RDWR;
    }
    else
    {
        if ((flags & RTFS_OPEN_READ) != 0)
        {
            openFlags |= SCE_RDONLY;
        }
        if ((flags & RTFS_OPEN_WRITE) != 0)
        {
            openFlags |= SCE_WRONLY;
        }
    }
    if ((flags & RTFS_OPEN_CREATE) != 0)
    {
        openFlags |= SCE_CREAT;
    }
    if ((flags & RTFS_OPEN_WRITE) != 0 && (flags & RTFS_OPEN_NO_TRUNCATE) == 0)
    {
        openFlags |= SCE_TRUNC;
    }

    openSlot->state30 = 0;
    openSlot->position = 0;
    {
        s32 fd = func_00508670(uppercasePath, openFlags, 0x1ff);
        openSlot->fd = fd;
        if (fd < 0)
        {
            return 3;
        }
        *(s64*)openSlot = func_00508a78(fd, 0, 2);
    }
    func_00508a78(openSlot->fd, 0, 0);
    openSlot->state3c = 1;
    return 1;
}

// FUN_00102a70
void H_Cdvd_HddFileClose(void* slot)
{
    void* unused;

    func_00505e48("HDD FClose\n");
    ((HCdvdFileSlot*)slot)->closeRequested = 1;
    func_00508900(((HCdvdFileSlot*)slot)->fd);
    func_0050a888("pfs0:", unused);
}

// FUN_00102ad0
s32 H_Cdvd_SlotRead(void* slot, void* dst, u32 size)
{
    HCdvdStreamSlot* fileSlot = (HCdvdStreamSlot*)slot;
    s32 amount;

    func_00505e48("HDD FRead\n");
    amount = func_00508cb8(fileSlot->data.file.descriptor, dst, size);
    if (amount < 0)
    {
        return 0;
    }
    fileSlot->operation = 3;
    fileSlot->position.position += amount;
    return amount;
}

// FUN_00102b60
s32 H_Cdvd_SlotWrite(void* slot, void* dst, u32 size)
{
    HCdvdStreamSlot* fileSlot = (HCdvdStreamSlot*)slot;
    s32 amount;

    func_00505e48("HDD FWrite\n");
    amount = func_00508f28(fileSlot->data.file.descriptor, dst, size);
    if (amount < 0)
    {
        return 0;
    }
    fileSlot->position.position += amount;
    return amount;
}

/* Seek callback of the 'hdd:' file system: sets, advances or rewinds the slot position by mode (1, 2, 3), clamps it
 * at 0, seeks the file and returns the position. */
// FUN_00102bf0
void H_Cdvd_SlotSeek(void* resultData, void* slot, s32 amount, s32 mode)
{
    HCdvdStreamSlot* fileSlot = (HCdvdStreamSlot*)slot;

    func_00505e48("HDD Seek\n");
    switch (mode)
    {
    case 1:
        fileSlot->position.position = amount;
        break;
    case 2:
        fileSlot->position.position += amount;
        break;
    case 3:
        fileSlot->position.position -= amount;
        break;
    default:
        fileSlot->position.position = -1;
        *(long128*)resultData = *(long128*)&fileSlot->position;
        return;
    }

    if (fileSlot->position.position < 0)
    {
        fileSlot->position.position = 0;
    }
    func_00508a78(fileSlot->data.file.descriptor,
                  (s32)fileSlot->position.position, 0);
    *(long128*)resultData = *(long128*)&fileSlot->position;
}

// FUN_00102d10
s32 H_Cdvd_HddFileExists(void* unused, const char* path)
{
    char uppercasePath[256];
    s32 fd;

    (void)unused;
    strcpy(uppercasePath, "pfs0:");
    strcat(uppercasePath, path + 4);
    fd = func_00508670(uppercasePath, 1);
    if (fd >= 0)
    {
        func_00508900(fd);
        return 1;
    }
    return 0;
}

// FUN_00102d90
void* H_Cdvd_FileContextSlot(void* contextData, u32 index)
{
    s32 i = index;
    HCdvdFileContext* context = (HCdvdFileContext*)contextData;

    func_00505e48("### hdd fs get file object\t\n");
    if (i < context->count)
    {
        return context->slots + i * 0x90;
    }
    return NULL;
}

// FUN_00102e00
void H_Cdvd_FileContextFree(void* contextData)
{
    HCdvdFileContext* context = (HCdvdFileContext*)contextData;
    func_00505e48("HDD FSClose\n");
    HCDVD_FREE(context->slots);
}

/* Retail keeps a second copy of the rtFSInitError format (0x5ceac0) for this function, apart from the
 * one the stream variant prints: mwcc pools equal literals unless told not to. */
#pragma dont_reuse_strings on
/* Create the HDD file system object for the given buffer block: fill its RtFileSystem callback table (open, close,
 * read, write, seek, exists) and register it ("rtFSInitError" is printed on failure). */
// FUN_00102e50
void* H_Cdvd_CreateHddFileSystem(s32 count, void* slotSource, s32 slotStride,
                                 void* prefix, void* name)
{
    s32 i;
    HCdvdFileSlot* slot;
    HCdvdFileSlot* slots;
    HCdvdFileContext* context;

    if (func_004bfd50(name) != NULL)
    {
        return NULL;
    }
    context = (HCdvdFileContext*)RwCalloc(1, 0x5c, 0x40000);
    context->fsGetObject = (void*)H_Cdvd_FileContextSlot;
    context->fsClose = (void*)H_Cdvd_FileContextFree;
    context->open = (void*)H_Cdvd_HddFileOpen;
    context->close = (void*)H_Cdvd_HddFileClose;
    context->read = (void*)H_Cdvd_SlotRead;
    context->write = (void*)H_Cdvd_SlotWrite;
    context->isEOF = (void*)H_Cdvd_HddFileIsEofStub;
    context->setPosition = (void*)H_Cdvd_SlotSeek;
    context->fExists = (void*)H_Cdvd_HddFileExists;
    slots = (HCdvdFileSlot*)RwCalloc(count, 0x90, 0x40000);
    context->slots = (u8*)slots;
    for (i = 0; i < count; i++)
    {
        slot = &slots[i];
        slot->context = context;
        slot->source = (u8*)slotSource + i * slotStride;
        slot->sourceStride = slotStride;
    }
    if (func_004bf6e0(context, count, name, prefix) != 1)
    {
        printf("#### rtFSInitError = %d\n", i);
    }
    return context;
}
#pragma dont_reuse_strings off
