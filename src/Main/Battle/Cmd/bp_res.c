#include "Main/Battle/Cmd/bp_res.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_cdvd.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/bs_root.h"
#include "Main/g_data.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "libc.h"
#include "g_flags.h"
#include "Main/Battle/Panel/bp_rootIds.h"

void bpResNoOp(void);

// FUN_0021B920
void bpResInit(BpResWork* work)
{
    work->requestFlags = 0;
    work->destroyFlags = 0;
    gBpResWork = work;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_0021b940
void bpResRequestPanelArchive(void)
{
    // measured: opt_loop_invariants on nd 2 -> 0.

    BpResWork* work;
    s32 i;
    s32 j;

    K_ASSERT(gBpResWork != NULL, 89);
    work = gBpResWork;

    if (datGetScenarioMode() != 0)
    {
        if (datGetFlag(FLG_USE_AGS_ASSETS))
        {
            work->bpAllCdvd = H_Cdvd_Request("snd_benc/panel/AGS_bp_all.bin", HCDVD_FILEARCHIVE);
        }
        else
        {
            work->bpAllCdvd = H_Cdvd_Request("snd_benc/panel/AGS2_bp_all.bin", HCDVD_FILEARCHIVE);
        }
    }
    else
    {
        work->bpAllCdvd = H_Cdvd_Request("snd_benc/panel/bp_all.bin", HCDVD_FILEARCHIVE);
    }

    work->partyIdx = 0;
    for (i = 0; i < 3; i++)
    {
        if (datGetPartyId(i) != 0)
        {
            work->partyIds[work->partyIdx] = datGetPartyId(i);
            work->partyIdx++;
        }
    }

    for (j = 0; j < work->partyIdx; j++)
    {
        work->unused002c[j] = 0;
    }

    work->requestFlags |= BP_RES_REQUEST_PANEL;
}
#pragma pop

// Provisional name: requestFlags bit 1 = which archive request is pending ('panel archive') is read from the caller only
// FUN_0021bab0
u32 bpResIsLoading(void)
{
    K_ASSERT(gBpResWork != NULL, 0x59);
    return gBpResWork->requestFlags & BP_RES_REQUEST_PANEL;
}

// Provisional name: what the stored word means: the caller (itself provisional) passes the battle intro mode, but no reader of the member exists so the name only says which member is written
// FUN_0021bb00
void bpResSetUnused006c(u32 value)
{
    K_ASSERT(gBpResWork != NULL, 0x59);
    (gBpResWork)->unused006c = value;
}

// Provisional name: what the removed check polled: the body is a constant, so the name states only the result
// FUN_0021bb50
u32 bpResReturn0(void)
{
    return 0;
}

/* Free the panel resources.
 * Frees the 7 textures and 6 buffers when destroyFlags & 1, runs bpResNoOp when 0x80 and bpResFreeTutorialBuffers when
 * 0x100. */
// FUN_0021bb60
void bpResShutdown(void)
{
    BpResWork* work;
    s32 i;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    if ((work->destroyFlags & BP_RES_READY_PANEL) != 0)
    {
        for (i = 0; i < 7; i++)
        {
            void** tex = &work->textures[i];
            bpTexDestroy(*tex);
        }
        for (i = 0; i < 6; i++)
        {
            void** buf = &work->buffers[i];
            RwFree(*buf);
        }
    }
    if ((work->destroyFlags & BP_RES_READY_TMX) != 0)
    {
        bpResNoOp();
    }
    if ((work->destroyFlags & BP_RES_READY_TUTORIAL) != 0)
    {
        bpResFreeTutorialBuffers();
    }
    if ((work->destroyFlags & BP_RES_READY_PARTY_SLOT_0) != 0)
    {
        bpTexDestroy(work->partyTextures[0]);
    }
    if ((work->destroyFlags & BP_RES_READY_PARTY_SLOT_1) != 0)
    {
        bpTexDestroy(work->partyTextures[1]);
    }
    if ((work->destroyFlags & BP_RES_READY_PARTY_SLOT_2) != 0)
    {
        bpTexDestroy(work->partyTextures[2]);
    }
    gBpResWork = NULL;
}

#pragma opt_loop_invariants on
/* measured: opt_propagation off preserves the copy-size snapshot ahead of
 * the two pointer argument moves at all nine copy sites (nd 90 -> 0). */
#pragma push
#pragma opt_propagation off
/* Per-flip resource loader: unpack the panel archive when it has been read.
 * When the archive request is pending and H_Cdvd_IsFileLoaded, unpacks the 13 archive entries (textures through
 * bpTexCreateTmxRaster, message buffers by memcpy) and frees the request. */
// FUN_0021bcb0
void bpResUpdate(void)
{
    BpResWork* work;
    u32 fileSize;
    u32 copySize;
    u32 flags;
    void* data;
    void* memory;
    s32 i;
    s32 index;
    s32 archiveIndex;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    if ((work->requestFlags & BP_RES_REQUEST_PANEL) != 0)
    {
        if ((~work->destroyFlags & 1) != 0 &&
            H_Cdvd_IsFileLoaded(work->bpAllCdvd) != 0)
        {
            for (i = 0; i < 13; i++)
            {
                switch (i)
                {
                case 0:
                    work->textures[0] = bpTexCreateFromSpr(
                        H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize));
                    break;
                case 1:
                    work->textures[3] = bpTexCreateFromSpr(
                        H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize));
                    break;
                case 2:
                    work->textures[4] = bpTexCreateFromSpr(
                        H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize));
                    break;
                case 3:
                    work->textures[5] = bpTexCreateFromSpr(
                        H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize));
                    break;
                case 4:
                    work->textures[1] = bpTexCreateFromSpr(
                        H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize));
                    break;
                case 5:
                    data = H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize);
                    memory = RwMalloc(fileSize, 0x40000);
                    work->buffers[3] = memory;
                    copySize = fileSize;
                    memcpy(memory, data, copySize);
                    break;
                case 6:
                    data = H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize);
                    memory = RwMalloc(fileSize, 0x40000);
                    work->buffers[4] = memory;
                    copySize = fileSize;
                    memcpy(memory, data, copySize);
                    break;
                case 7:
                    data = H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize);
                    memory = RwMalloc(fileSize, 0x40000);
                    work->buffers[1] = memory;
                    copySize = fileSize;
                    memcpy(memory, data, copySize);
                    break;
                case 8:
                    work->textures[6] = bpTexCreateFromSpr(
                        H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize));
                    break;
                case 9:
                    data = H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize);
                    memory = RwMalloc(fileSize, 0x40000);
                    work->buffers[0] = memory;
                    copySize = fileSize;
                    memcpy(memory, data, copySize);
                    break;
                case 10:
                    work->textures[2] = bpTexCreateFromSpr(
                        H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize));
                    break;
                case 11:
                    data = H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize);
                    memory = RwMalloc(fileSize, 0x40000);
                    work->buffers[2] = memory;
                    copySize = fileSize;
                    memcpy(memory, data, copySize);
                    break;
                case 12:
                    data = H_Cdvd_ArchiveGetFile(work->bpAllCdvd, i, &fileSize);
                    memory = RwMalloc(fileSize, 0x40000);
                    work->buffers[5] = memory;
                    copySize = fileSize;
                    memcpy(memory, data, copySize);
                    break;
                default:
                    K_ASSERT(0, 0x120);
                    break;
                }
            }
            for (index = 0; index < work->partyIdx; index++)
            {
                flags = 0x10 << index;
                if ((work->destroyFlags & flags) == 0)
                {
                    archiveIndex = work->partyIds[index];
                    if (archiveIndex < 6)
                    {
                        data = H_Cdvd_ArchiveGetFile(
                            work->bpAllCdvd, archiveIndex + 0xb, &fileSize);
                    }
                    else
                    {
                        data = H_Cdvd_ArchiveGetFile(
                            work->bpAllCdvd, archiveIndex + 10, &fileSize);
                    }
                    work->partyTextures[index] = bpTexCreateFromSpr(data);
                    work->destroyFlags |= flags;
                }
            }
            work->destroyFlags |= BP_RES_READY_PANEL;
            H_Cdvd_Destroy(work->bpAllCdvd);
        }
        flags = work->destroyFlags;
        if ((flags & 1) != 0)
        {
            u32 mask;
            u32 inverseFlags;
            s32 count;
            s32 loadedCount;
            loadedCount = 0;
            count = work->partyIdx;
            inverseFlags = ~flags;
            mask = 0x10;
            for (; loadedCount < count; loadedCount++)
            {
                if ((inverseFlags & (mask << loadedCount)) != 0)
                {
                    break;
                }
            }
            if (loadedCount == count)
            {
                work->requestFlags &= ~1u;
            }
        }
    }
    if ((work->requestFlags & BP_RES_REQUEST_TMX) != 0 &&
        H_Cdvd_IsFileLoaded(work->tmxCdvd) != 0)
    {
        work->requestFlags &= ~2u;
        K_ASSERT((~work->destroyFlags & 0x80) != 0, 0x15b);
        work->tmxRaster = bpTexCreateTmxRaster(work->tmxCdvd->fileMemory);
        work->destroyFlags |= BP_RES_READY_TMX;
        H_Cdvd_Destroy(work->tmxCdvd);
    }
    if ((work->requestFlags & BP_RES_REQUEST_TUTORIAL) != 0 &&
        H_Cdvd_IsFileLoaded(work->subCdvd) != 0)
    {
        work->requestFlags &= ~4u;
        K_ASSERT((~work->destroyFlags & 0x100) != 0, 0x165);
        for (i = 0; i < 3; i++)
        {
            switch (i)
            {
            case 0:
                data = H_Cdvd_ArchiveGetFile(work->subCdvd, i, &fileSize);
                memory = RwMalloc(fileSize, 0x40000);
                work->subBuffers[0] = memory;
                copySize = fileSize;
                memcpy(memory, data, copySize);
                break;
            case 1:
                data = H_Cdvd_ArchiveGetFile(work->subCdvd, i, &fileSize);
                memory = RwMalloc(fileSize, 0x40000);
                work->subBuffers[1] = memory;
                copySize = fileSize;
                memcpy(memory, data, copySize);
                break;
            case 2:
                data = H_Cdvd_ArchiveGetFile(work->subCdvd, i, &fileSize);
                memory = RwMalloc(fileSize, 0x40000);
                work->subBuffers[2] = memory;
                copySize = fileSize;
                memcpy(memory, data, copySize);
                break;
            }
        }
        work->destroyFlags |= BP_RES_READY_TUTORIAL;
        H_Cdvd_Destroy(work->subCdvd);
    }
}

#pragma pop
#pragma opt_loop_invariants off

// FUN_0021c3f0
void* bpResGetTexture(s32 index)
{
    BpResWork* work;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    return work->textures[index];
}

/* Portrait texture of a party member for the party panels.
 * textures[5] for party id 1 (hero) else the texture of the party slot whose partyIds[] entry equals the id. */
// Provisional name: 'portrait' texture reading of textures[5] / partyTextures[i] (frames 0 and 1 are used as frame and portrait by the party panel)
// FUN_0021c450
void* bpResGetPartyTexture(u32 partyId)
{
    BpResWork* work;
    void* result;
    s32* slot;
    s32 i;
    s32 count;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    switch (partyId & 0xffff)
    {
    case 1:
        K_ASSERT((work->destroyFlags & 1) != 0, 0x193);
        result = work->textures[5];
        break;
    default:
        i = 0;
        count = work->partyIdx;
        while (i < count)
        {
            slot = &work->partyIds[i];
            if (*slot != (s32)(partyId & 0xffff))
            {
                i++;
                continue;
            }
            break;
        }
        K_ASSERT(i < (gBpResWork)->partyIdx, 0x19e);
        result = work->partyTextures[i];
        break;
    }
    return result;
}
// Provisional name: message text of buffers[3]/[4] not read: both callers (bpeUpdate, bpeStartFusionSpellMessage) are the fusion-spell message unit, whose windows take actor/target persona names and the result skill name
// FUN_0021c550
void* bpResGetFusionSpellMessage(s32 index)
{
    BpResWork* work;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    K_ASSERT((work->destroyFlags & 1) != 0, 0x1a9);
    return work->buffers[index + 3];
}

// FUN_0021c5d0
void* bpResGetTacticsMessage(void)
{
    BpResWork* work;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    K_ASSERT((work->destroyFlags & 1) != 0, 0x1b1);
    return work->buffers[1];
}

// Provisional name: rests on one use (the wheel help text, BcmWork.commandArchive)
// FUN_0021c640
void* bpResGetCommandMessage(void)
{
    BpResWork* work;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    K_ASSERT((work->destroyFlags & 1) != 0, 0x1b9);
    return work->buffers[0];
}

// Provisional name: rests on one use (BcmWork.actionArchive: support row descriptions)
// FUN_0021c6b0
void* bpResGetActionMessage(void)
{
    BpResWork* work;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    K_ASSERT((work->destroyFlags & 1) != 0, 0x1c1);
    return work->buffers[2];
}

// Provisional name: buffers[5] is only witnessed as the Analyze-row message window (flag 0x4000 branch); Request Help / Oracle messages also open it
// FUN_0021c720
void* bpResGetSupportMessage(void)
{
    BpResWork* work;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    K_ASSERT((work->destroyFlags & 1) != 0, 0x1c9);
    return work->buffers[5];
}

// Provisional name: whether it draws (the effect may only appear in other battle starts - ambush / first-strike - or inside the unit-load fade that the shots miss)
// FUN_0021c790
RwRaster* bpResGetIntroRaster(u32 id)
{
    K_ASSERT(gBpResWork != NULL, 0x59);
    return bsRootGetRaster(id);
}

// Provisional name: only that the body is empty
// FUN_0021c7e0
void bpResNoOp(void)
{
}

// FUN_0021c7f0
void bpResRequestTutorialArchive(void)
{
    BpResWork* work;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    work->subCdvd = H_Cdvd_Request(
        "battle/panel/bp_tutorial.bin", HCDVD_FILENORMAL);
    work->requestFlags |= BP_RES_REQUEST_TUTORIAL;
}

// Provisional name: never ran; requestFlags bit 4 is set by the tutorial-archive request (bp_tutorial.bin)
// FUN_0021c860
u32 bpResIsTutorialArchiveLoading(void)
{
    K_ASSERT(gBpResWork != NULL, 0x59);
    return gBpResWork->requestFlags & BP_RES_REQUEST_TUTORIAL;
}

// Provisional name: never ran; returns subBuffers[index] of the bp_tutorial.bin load
// FUN_0021c8b0
void* bpResGetTutorialBuffer(s32 index)
{
    BpResWork* work;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    K_ASSERT((work->destroyFlags & 0x100) != 0, 0x1ec);
    return work->subBuffers[index];
}

// Provisional name: never ran; frees the three sub buffers of the tutorial archive
// FUN_0021c930
void bpResFreeTutorialBuffers(void)
{
    BpResWork* work;
    s32 i;

    K_ASSERT(gBpResWork != NULL, 0x59);
    work = gBpResWork;
    K_ASSERT(work->destroyFlags & 0x100, 0x1f6);
    for (i = 0; i < 3; i++)
    {
        void** buf = &work->subBuffers[i];
        RwFree(*buf);
    }
    work->destroyFlags &= ~0x100u;
}
