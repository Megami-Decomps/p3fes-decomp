#include "Main/Social/sfl_res.h"
#include "Main/Social/sfl_ids.h"
#include "include_asm.h"
#include "h_cdvd.h"
#include "Main/g_data.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"

#include "Main/Battle/Panel/bpp_panel.h"
#include "Main/Battle/Cmd/bpp_main.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Social/gc_res.h"
#include "libc.h"
#include "rwEngineCalls.h"
void bppMainDestroyEntries(void);
extern u16 datGetPhysicalCondition(s16 pcId);
#define BPP_MAIN_ENTRY_STRIDE 0x1690
#define BPP_MAIN_ENTRY_BASE 0x10






static SflResourceManager* sSflRes; // DAT_007ce2f0

void sflResLoadGroundRasters(struct SflGroundRasterResource* resource);
void sflResDestroyTutorialFiles(void);
void sflResDestroyPersonaChangeSprite(void);




















/* Removing this worsens bppMainUpdate (nd135 -> nd794) - measured W161. */




/* W161 measured that a pragma here kept bppMainGetEntry/0020f7d0/0020f8b0/0020f9a0/0020fa80/0020fb60 at MATCH
 * (nd 23..28 with the pragma dropped). Those six are NONMATCHING since bppMainLookupEntry was written typed
 * (docs/matching-levers.md G.1: retail keeps the 0x1690 element size live across the lookup loop), so this note
 * records history, not a live constraint. */

// FUN_0020d7d0
void sflResInit(SflResourceManager* work)
{
    K_ASSERT(sSflRes == NULL, 0x6c);
    work->requestFlags = 0;
    work->loadedFlags = 0;
    sSflRes = work;
}

/* measured: sflResUpdate nd 1138 without lifetimes, 2 without loop invariants,
 * and 51 without dead-assignment suppression -> 0 with all three. The copy
 * length is read after allocation and prepared before the two pointers. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
/* Per-frame loader of the Shuffle Time resources: when a CD request finishes it builds the base rasters
 * (gcResLoadResourcePack), the ground and effect rasters, the tutorial files and the persona change sprite, then destroys the
 * request. */
// FUN_0020D820
void sflResUpdate(void)
{
    SflResourceManager* work;
    void* file;
    void* copy;
    u32 fileSize;
    s32 i;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    if ((work->requestFlags & SFL_REQUEST_BASE) != 0) {
        if ((~work->loadedFlags & 2) != 0) {
            if (H_Cdvd_IsFileLoaded(work->baseRequest) != 0) {
                for (i = 0; i < 0xf; i++) {
                    switch (i) {
                    case 0:
                        work->baseRasters[0] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize));
                        break;
                    case 1:
                        work->baseRasters[1] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize));
                        break;
                    case SFL_BASE_FILE_TIME15:
                        work->baseRasters[2] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize));
                        break;
                    case SFL_BASE_FILE_SYSMSG: {
                        u32 copySize;
                        file = H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize);
                        copy = RwMalloc(fileSize, rwMEMHINTDUR_GLOBAL);
                        work->baseSpriteData = copy;
                        copySize = fileSize;
                        memcpy(copy, file, copySize);
                        break;
                    }
                    case SFL_BASE_FILE_TIME07:
                        work->baseRasters[3] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize));
                        break;
                    case SFL_BASE_FILE_NO_1:
                    case SFL_BASE_FILE_NO_2:
                    case SFL_BASE_FILE_NO_3:
                    case SFL_BASE_FILE_NO_4:
                    case SFL_BASE_FILE_NO_5:
                    case SFL_BASE_FILE_NO_6:
                        file = H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize);
                        K_ASSERT(i - 5 >= 0, 0xa2);
                        K_ASSERT(i - 5 < 6, 0xa3);
                        work->baseSecondaryRasters[i - 5] = bpTexCreateTmxRaster(file);
                        break;
                    case SFL_BASE_FILE_GC_BASIC:
                        gcResLoadResourcePack(H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize));
                        break;
                    case SFL_BASE_FILE_TIME06:
                        work->baseRasters[4] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize));
                        break;
                    case SFL_BASE_FILE_CURSE01: {
                        u32 copySize;
                        file = H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize);
                        copy = RwMalloc(fileSize, rwMEMHINTDUR_GLOBAL);
                        copySize = fileSize;
                        memcpy(copy, file, copySize);
                        work->baseDataFiles[0] = copy;
                        break;
                    }
                    case SFL_BASE_FILE_JYU02_01: {
                        u32 copySize;
                        file = H_Cdvd_ArchiveGetFile(work->baseRequest, i, &fileSize);
                        copy = RwMalloc(fileSize, rwMEMHINTDUR_GLOBAL);
                        copySize = fileSize;
                        memcpy(copy, file, copySize);
                        work->baseDataFiles[1] = copy;
                        break;
                    }
                    default:
                        K_ASSERT(0, 0xbb);
                        break;
                    }
                }
                H_Cdvd_Destroy(work->baseRequest);
                work->loadedFlags |= SFL_LOADED_BASE;
            }
        } else {
            K_ASSERT((work->loadedFlags & 2) != 0, 0xc6);
        }
        if ((work->loadedFlags & SFL_LOADED_BASE) != 0) {
            work->requestFlags &= ~1u;
        }
    }
    if ((work->requestFlags & SFL_REQUEST_GROUND) != 0) {
        if (H_Cdvd_IsFileLoaded(work->groundRequest) != 0) {
            K_ASSERT(((~work->loadedFlags) & 1) != 0, 0xd2);
            sflResLoadGroundRasters(work->groundRequest->request.fileMemory);
            H_Cdvd_Destroy(work->groundRequest);
            work->loadedFlags |= SFL_LOADED_GROUND;
            work->requestFlags &= ~2u;
        }
    }
    if ((work->requestFlags & SFL_REQUEST_EFFECT) != 0) {
        s32 j;
        if ((~work->loadedFlags & 4) != 0) {
            if (H_Cdvd_IsFileLoaded(work->effectRequest) != 0) {
                for (j = 0; j < 6; j++) {
                    switch (j) {
                    case 0:
                        work->effectRasters[0] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->effectRequest, j, &fileSize));
                        break;
                    case 1:
                        work->effectRasters[1] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->effectRequest, j, &fileSize));
                        break;
                    case SFL_EFFECT_FILE_TIME09:
                        work->effectRasters[2] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->effectRequest, j, &fileSize));
                        break;
                    case SFL_EFFECT_FILE_TIME11:
                        work->effectRasters[3] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->effectRequest, j, &fileSize));
                        break;
                    case SFL_EFFECT_FILE_TIME12:
                        work->effectRasters[4] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->effectRequest, j, &fileSize));
                        break;
                    case SFL_EFFECT_FILE_TIME13:
                        work->effectRasters[5] = bpTexCreateTmxRaster(
                            H_Cdvd_ArchiveGetFile(work->effectRequest, j, &fileSize));
                        break;
                    default:
                        K_ASSERT(0, 0xfe);
                        break;
                    }
                }
                H_Cdvd_Destroy(work->effectRequest);
                work->loadedFlags |= SFL_LOADED_EFFECT;
            }
        } else {
            K_ASSERT((work->loadedFlags & 4) != 0, 0x109);
        }
        if ((work->loadedFlags & SFL_LOADED_EFFECT) != 0) {
            work->requestFlags &= ~4u;
        }
    }
    if ((work->requestFlags & SFL_REQUEST_TUTORIAL) != 0 &&
        H_Cdvd_IsFileLoaded(work->tutorialRequest) != 0) {
        s32 k;
        for (k = 0; k < 2; k++) {
            switch (k) {
            case 0: {
                u32 copySize;
                file = H_Cdvd_ArchiveGetFile(work->tutorialRequest, k, &fileSize);
                copy = RwMalloc(fileSize, rwMEMHINTDUR_GLOBAL);
                work->tutorialFiles[0] = copy;
                copySize = fileSize;
                memcpy(copy, file, copySize);
                break;
            }
            case 1: {
                u32 copySize;
                file = H_Cdvd_ArchiveGetFile(work->tutorialRequest, k, &fileSize);
                copy = RwMalloc(fileSize, rwMEMHINTDUR_GLOBAL);
                work->tutorialFiles[1] = copy;
                copySize = fileSize;
                memcpy(copy, file, copySize);
                break;
            }
            }
            /* Retail acknowledges the archive inside the per-entry loop. */
            H_Cdvd_Destroy(work->tutorialRequest);
            work->loadedFlags |= SFL_LOADED_TUTORIAL;
            work->requestFlags &= ~8u;
        }
    }
    if ((work->requestFlags & SFL_REQUEST_PERSONA_CHANGE) != 0 &&
        H_Cdvd_IsFileLoaded(work->personaChangeRequest) != 0) {
        work->personaChangeSprite = bpTexCreateFromSpr(
            work->personaChangeRequest->request.fileMemory);
        H_Cdvd_Destroy(work->personaChangeRequest);
        work->loadedFlags |= SFL_LOADED_PERSONA_CHANGE;
        work->requestFlags &= ~0x10u;
    }
}
#pragma pop

// FUN_0020dfe0
u32 sflResIsBaseArchivePending(void)
{
    K_ASSERT(sSflRes != NULL, 0x65);;
    return (sSflRes)->requestFlags & SFL_REQUEST_BASE;
}

/* Releases the Shuffle Time resources (tutorial files, base / ground / effect rasters, persona change sprite) and
 * clears the work. */
// FUN_0020E030
void sflResShutdown(void)
{
    SflResourceManager* work;
    s32 i18_1;
    s32 i18_2;
    s32 i18_3;
    s32 i16_1;
    s32 i16_2;
    RwRaster** slot;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    if ((work->loadedFlags & SFL_LOADED_TUTORIAL) != 0) {
        sflResDestroyTutorialFiles();
    }
    if ((work->loadedFlags & SFL_LOADED_BASE) != 0) {
        RwFree(work->baseSpriteData);
        for (i18_1 = 0; i18_1 < 5; i18_1++) {
            slot = &work->baseRasters[i18_1];
            func_004cde90(*slot);
        }
        for (i18_2 = 0; i18_2 < 6; i18_2++) {
            slot = &work->baseSecondaryRasters[i18_2];
            func_004cde90(*slot);
        }
        for (i18_3 = 0; i18_3 < 2; i18_3++) {
            void** file = &work->baseDataFiles[i18_3];
            RwFree(*file);
        }
    }
    if ((work->loadedFlags & SFL_LOADED_GROUND) != 0) {
        for (i16_1 = 0; i16_1 < 3; i16_1++) {
            slot = &work->groundRasters[i16_1];
            func_004cde90(*slot);
        }
    }
    if ((work->loadedFlags & SFL_LOADED_EFFECT) != 0) {
        for (i16_2 = 0; i16_2 < 6; i16_2++) {
            slot = &work->effectRasters[i16_2];
            func_004cde90(*slot);
        }
    }
    if ((work->loadedFlags & SFL_LOADED_PERSONA_CHANGE) != 0) {
        sflResDestroyPersonaChangeSprite();
    }
    sSflRes = NULL;
}

// FUN_0020e200
void sflResRequestBaseArchive(void)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);;
    work = sSflRes;
    K_ASSERT((~work->loadedFlags & 2) != 0, 0x180);
    K_ASSERT((~work->requestFlags & 1) != 0, 0x181);
    work->baseRequest = H_Cdvd_Request("battle/shuffle/sfl_base.bin", 1);
    work->requestFlags |= SFL_REQUEST_BASE;
}

// FUN_0020e2c0
void sflResRequestGroundArchive(void)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);;
    work = sSflRes;
    K_ASSERT((~work->loadedFlags & 1) != 0, 0x18a);
    K_ASSERT((~work->requestFlags & 2) != 0, 0x18b);
    work->groundRequest = H_Cdvd_Request("battle/shuffle/sfl_ground.bin", 0);
    work->requestFlags |= SFL_REQUEST_GROUND;
}

// FUN_0020e380
u32 sflResIsGroundArchivePending(void)
{
    K_ASSERT(sSflRes != NULL, 0x65);;
    return (sSflRes)->requestFlags & SFL_REQUEST_GROUND;
}

// FUN_0020e3d0
void sflResRequestEffectArchive(void)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);;
    work = sSflRes;
    K_ASSERT((~work->loadedFlags & 4) != 0, 0x19b);
    K_ASSERT((~work->requestFlags & 4) != 0, 0x19c);
    if (datGetScenarioMode() != 0) {
        work->effectRequest =
            H_Cdvd_Request("battle/shuffle/AGS_sfl_effect.bin", 1);
    } else {
        work->effectRequest = H_Cdvd_Request("battle/shuffle/sfl_effect.bin", 1);
    }
    work->requestFlags |= SFL_REQUEST_EFFECT;
}

// FUN_0020e4c0
u32 sflResIsEffectArchivePending(void)
{
    K_ASSERT(sSflRes != NULL, 0x65);;
    return (sSflRes)->requestFlags & SFL_REQUEST_EFFECT;
}

// FUN_0020e510
void* sflResGetBaseRaster(s32 index)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((work->loadedFlags & 2) != 0, 0x1b7);
    return work->baseRasters[index];
}

// FUN_0020e590
void* sflResGetGroundRaster(s32 index)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((work->loadedFlags & 1) != 0, 0x1be);
    return work->groundRasters[index];
}

// FUN_0020e610
void* sflResGetBaseSecondaryRaster(s32 index)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((work->loadedFlags & 2) != 0, 0x1c5);
    return work->baseSecondaryRasters[index];
}

// FUN_0020e690
void* sflResGetEffectRaster(s32 index)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((work->loadedFlags & 4) != 0, 0x1cc);
    return work->effectRasters[index];
}

// FUN_0020e710
void* sflResGetBaseDataFile(s32 index)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((work->loadedFlags & 2) != 0, 0x1d3);
    return work->baseDataFiles[index];
}

// FUN_0020e790
void* sflResGetBaseSpriteData(void)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((work->loadedFlags & 2) != 0, 0x1da);
    return work->baseSpriteData;
}

typedef struct SflGroundRasterResource
{
    u8 unused00[4];
    u16 count;
    u16 pad_06;
    s32 offsets[6];
} SflGroundRasterResource;

// FUN_0020e800
void sflResLoadGroundRasters(struct SflGroundRasterResource* resource)
{
    SflResourceManager* work;
    s32* data;
    u8* bytes = (u8*)resource;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((~work->loadedFlags & 1) != 0, 0x1e3);
    K_ASSERT(resource->count == 3, 0x1e7);
    data = resource->offsets;
    work->groundRasters[0] = bpTexCreateTmxRaster(
        bytes + data[0]);
    work->groundRasters[1] = bpTexCreateTmxRaster(
        bytes + data[2]);
    work->groundRasters[2] = bpTexCreateTmxRaster(
        bytes + data[4]);
    work->loadedFlags |= SFL_LOADED_GROUND;
}

// FUN_0020e8f0
void sflResRequestTutorialArchive(void)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((~work->loadedFlags & 8) != 0, 0x1f2);
    K_ASSERT((~work->requestFlags & 8) != 0, 0x1f3);
    work->tutorialRequest =
        H_Cdvd_Request("battle/shuffle/sfl_tutorial.bin", 1);
    work->requestFlags |= SFL_REQUEST_TUTORIAL;
}

// FUN_0020e9b0
u32 sflResIsTutorialArchivePending(void)
{
    K_ASSERT(sSflRes != NULL, 0x65);
    return (sSflRes)->requestFlags & SFL_REQUEST_TUTORIAL;
}

// FUN_0020ea00
void* sflResGetTutorialFile(s32 index)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((work->loadedFlags & 8) != 0, 0x203);
    return work->tutorialFiles[index];
}

// FUN_0020ea80
void sflResDestroyTutorialFiles(void)
{
    SflResourceManager* work;
    int i;
    void** slot;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT(work->loadedFlags & 8, 0x20c);
    for (i = 0; i < 2; i++) {
        slot = &work->tutorialFiles[i];
        RwFree(*slot);
    }
    work->loadedFlags &= ~(u32)SFL_LOADED_TUTORIAL;
}


// FUN_0020eb40
void sflResRequestPersonaChangeSprite(void)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT((~work->requestFlags & 0x10) != 0, 0x218);
    K_ASSERT((~work->loadedFlags & 0x10) != 0, 0x219);
    work->personaChangeRequest =
        H_Cdvd_Request("battle/shuffle/i_change_per01.spr", 0);
    work->requestFlags |= SFL_REQUEST_PERSONA_CHANGE;
}

// FUN_0020ec00
u32 sflResIsPersonaChangeSpritePending(void)
{
    K_ASSERT(sSflRes != NULL, 0x65);
    return (sSflRes)->requestFlags & SFL_REQUEST_PERSONA_CHANGE;
}

// FUN_0020ec50
void* sflResGetPersonaChangeSprite(void)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT(work->loadedFlags & 0x10, 0x22a);
    return work->personaChangeSprite;
}

// FUN_0020ecc0
void sflResDestroyPersonaChangeSprite(void)
{
    SflResourceManager* work;

    K_ASSERT(sSflRes != NULL, 0x65);
    work = sSflRes;
    K_ASSERT(work->loadedFlags & 0x10, 0x232);
    bpTexDestroy(work->personaChangeSprite);
    work->loadedFlags &= ~(u32)SFL_LOADED_PERSONA_CHANGE;
}
