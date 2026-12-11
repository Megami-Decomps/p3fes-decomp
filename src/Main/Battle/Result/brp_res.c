#define LIBC_VIEW_MEMCPY
#include "Main/Social/sfl_res.h"
#include "Main/Battle/Result/brp_res.h"
#include "Main/Battle/Cmd/bai_main.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "h_cdvd.h"
#include "rw/rwplcore.h"

#include "Utils.h"
#include "Main/Social/gc_res.h"

/* This unit's retail view of memcpy: an int size (config/retail_view_allowlist.txt) */
void* memcpy(void* dst, const void* src, int size);
typedef void (*BpEffectSetRenderState)(s32 state, u32 value);
typedef void (*BpEffectRenderQuad)(void* quad, s32 layer, s32 group, s32 pass, s32 blend);





static const char sBrpBirthArchivePath[] = "battle/result/brp_birth.bin";
static const char sBrpCombineMessagePath[] = "facility/msg/msg_combine.bmd";

#define BRP_RES_ALLOC(size, flags) \
    RwMalloc((size), (flags))

// Provisional name: never ran; init pattern (flags = loaded = 0, gBrpResWork = work); 'persona birth' reading of the unit (callers are brp_birth)
// FUN_0024BA30
void brpResInit(BrpResWork* work)
{
    work->flags = 0;
    work->loaded = 0;
    gBrpResWork = work;
}

/* Free the brp resources.
 * Asserts gBrpResWork and frees the four archiveData blocks when loaded & 1. */
// Provisional name: never ran; frees the archive blocks (loaded & 1), the message data (loaded & 2), unk_24
// FUN_0024BA50
void brpResShutdown(void)
{
    BrpResWork* work;
    s32 i;

    K_ASSERT(gBrpResWork != NULL, 0x39);
    work = gBrpResWork;
    if ((work->loaded & 1) != 0)
    {
        for (i = 0; i < 4; i++)
        {
            void** slot;

            slot = &work->archiveData[i];
            RwFree(*slot);
        }
    }
    if ((work->loaded & 2) != 0)
    {
        RwFree(work->messageData);
    }
    if ((work->loaded & 4) != 0)
    {
        RwFree(work->unk_24);
    }
    gBrpResWork = NULL;
}

/* Per-flip loader of the persona birth archive.
 * When the archive request (flags & 1) is loaded (H_Cdvd_IsFileLoaded) unpacks its 6 files into archiveData / ground
 * rasters (sflResLoadGroundRasters) and frees the request. */
// Provisional name: never ran; per-flip loader: unpacks the 6 archive files (ground rasters, sfl, four data blocks) and copies the combine message file when each request finished
// FUN_0024BB30
void brpResUpdate(void)
{
    void* file;
    s32 i;
    u32 fileSize;
    BrpResWork* work;

    K_ASSERT(gBrpResWork != NULL, 0x39);
    work = gBrpResWork;
    if ((work->flags & 1) != 0)
    {
        if (H_Cdvd_IsFileLoaded(work->archive))
        {
            for (i = 0; i < 6; i++)
            {
                switch (i)
                {
                    case 0:
                        sflResLoadGroundRasters(H_Cdvd_ArchiveGetFile(work->archive, i, &fileSize));
                        break;
                    case 1:
                        gcResLoadResourcePack(H_Cdvd_ArchiveGetFile(work->archive, i, &fileSize));
                        break;
                    case 2:
                        file = H_Cdvd_ArchiveGetFile(work->archive, i, &fileSize);
                        work->archiveData[0] = BRP_RES_ALLOC(fileSize, 0x40000);
                        memcpy(work->archiveData[0], file, fileSize);
                        break;
                    case 3:
                        file = H_Cdvd_ArchiveGetFile(work->archive, i, &fileSize);
                        work->archiveData[1] = BRP_RES_ALLOC(fileSize, 0x40000);
                        memcpy(work->archiveData[1], file, fileSize);
                        break;
                    case 4:
                        file = H_Cdvd_ArchiveGetFile(work->archive, i, &fileSize);
                        work->archiveData[2] = BRP_RES_ALLOC(fileSize, 0x40000);
                        memcpy(work->archiveData[2], file, fileSize);
                        break;
                    case 5:
                        file = H_Cdvd_ArchiveGetFile(work->archive, i, &fileSize);
                        work->archiveData[3] = BRP_RES_ALLOC(fileSize, 0x40000);
                        memcpy(work->archiveData[3], file, fileSize);
                        break;
                    default:
                        K_ASSERT(false, 0x8e);
                        break;
                }
            }
            work->loaded |= 1;
            H_Cdvd_Destroy(work->archive);
            work->flags &= ~1;
        }
    }

    if ((work->flags & 2) != 0)
    {
        if (H_Cdvd_IsFileLoaded(work->message))
        {
            work->messageData = BRP_RES_ALLOC(work->message->fileSize, 0x40000);
            memcpy(work->messageData, work->message->fileMemory, work->message->fileSize);
            work->loaded |= 2;
            H_Cdvd_Destroy(work->message);
            work->flags &= ~2;
        }
    }
}

// FUN_0024BE40
void brpResRequestBirthArchive(void)
{
    BrpResWork* work;

    K_ASSERT(gBrpResWork != NULL, 0x39);
    work = gBrpResWork;
    K_ASSERT((~work->loaded & 1) != 0, 0xab);
    work->archive = H_Cdvd_Request(sBrpBirthArchivePath,
                                             HCDVD_FILEARCHIVE);
    work->flags |= 1;
}

// Provisional name: never ran; returns flags & 1, which brpResRequestBirthArchive sets and brpResUpdate clears after the load: it is true while LOADING; brpBirthUpdate waits for it to become 0 before clearing its own loading flag
// FUN_0024bed0
u32 brpResIsBirthArchiveLoading(void)
{
    K_ASSERT(gBrpResWork != NULL, 0x39);
    return gBrpResWork->flags & 1;
}


// Provisional name: never ran; returns archiveData[index] of the birth archive
// FUN_0024bf20
void* brpResGetArchiveData(s32 index)
{
    BrpResWork* work;

    K_ASSERT(gBrpResWork != NULL, 0x39);
    work = gBrpResWork;
    return work->archiveData[index];
}

// FUN_0024BF80
void brpResRequestCombineMessages(void)
{
    BrpResWork* work;

    K_ASSERT(gBrpResWork != NULL, 0x39);
    work = gBrpResWork;
    K_ASSERT((~work->flags & 2) != 0, 0xbf);
    K_ASSERT((~work->loaded & 2) != 0, 0xc0);
    work->message = H_Cdvd_Request(sBrpCombineMessagePath,
                                             HCDVD_FILENORMAL);
    work->flags |= 2;
}

// Provisional name: never ran; returns flags & 2, set by the request and cleared by brpResUpdate when the file is copied: true while LOADING (brpBirthUpdate state 10 opens the window when it is 0)
// FUN_0024c040
u32 brpResIsCombineMessagesLoading(void)
{
    K_ASSERT(gBrpResWork != NULL, 0x39);
    return gBrpResWork->flags & 2;
}

// FUN_0024c090
struct BmdHeader* brpResGetCombineMessages(void)
{
    BrpResWork* work;

    K_ASSERT(gBrpResWork != NULL, 0x39);
    work = gBrpResWork;
    K_ASSERT(work->loaded & 2, 0xce);
    return work->messageData;
}



/* gBaiEffectWork: panel effect work installed by baiMainInit. */



