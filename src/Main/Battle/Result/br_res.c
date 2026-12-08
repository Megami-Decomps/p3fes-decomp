#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Data/datPersona.h"
#include "rw/rwplcore.h"
#include "h_cdvd.h"
#include "frFont.h"
#include "g_flags.h"
#include "Main/g_data.h"
#include "pcId.h"





static BrRes* sBrRes; // puGpffffb61c



#include "Main/Battle/Result/br_panel.h"
#include "libc.h"
#include "rwEngineCalls.h"

extern u8 datGetLevel(s16 pcId);
extern const char* datGetItemName(s16 id, s16 rank);
extern void bpTexSetQuadFrame(void* panel, void* source);
extern void bpTexSetQuadRect(void* panel, const float* rect);
extern void bpTexSetQuadColor(void* panel, const u8* color);
extern int sprintf(char* buffer, const char* format, ...);
extern u32 strlen(const char* string);
extern f32 sqrtf(f32 value);





// FUN_00233970
void brResInit(BrRes* work)
{
    K_ASSERT(sBrRes == NULL, 0x58);
    work->loadMask = 0;
    work->readyMask = 0;
    work->unk_08 = 0;
    sBrRes = work;
}


// FUN_002339d0
void brResRequestBaseArchive(void)
{
    BrRes* res;
    int scenario;

    K_ASSERT(sBrRes != NULL, 0x52);
    res = sBrRes;
    K_ASSERT((~res->loadMask & 1) != 0, 0x65);
    scenario = datGetScenarioMode();
    if (scenario != 0) {
        scenario = datGetFlag(0x2f0);
        if (scenario != 0) {
            res->request[0] = H_Cdvd_Request("battle/result/AGS_br_base.bin", 1);
        } else {
            res->request[0] = H_Cdvd_Request("battle/result/AGS2_br_base.bin", 1);
        }
    } else {
        res->request[0] = H_Cdvd_Request("battle/result/br_base.bin", 1);
    }
    res->loadMask |= 1;
}


// FUN_00233ad0
u32 brResIsBaseArchiveLoading(void)
{
    K_ASSERT(sBrRes != NULL, 0x52);
    return sBrRes->loadMask & 1;
}


// FUN_00233b20
void brResRequestLevelArchive(void)
{
    BrRes* res;

    K_ASSERT(sBrRes != NULL, 0x52);
    res = sBrRes;
    K_ASSERT((~res->loadMask & 2) != 0, 0x7e);
    res->request[1] = H_Cdvd_Request("battle/result/br_level.bin", 1);
    res->loadMask |= 2;
}


// FUN_00233bb0
u32 brResIsLevelArchiveLoading(void)
{
    K_ASSERT(sBrRes != NULL, 0x52);
    return sBrRes->loadMask & 2;
}


/* Start loading the br_lvh.bin archive (the hero panel textures).
 * request[2], loadMask |= 4, asserts the panel set is not ready (readyMask & 0x10 clear). */
// FUN_00233c00
void brResRequestLvhArchive(void)
{
    BrRes* res;
    int scenario;

    K_ASSERT(sBrRes != NULL, 0x52);
    res = sBrRes;
    K_ASSERT((~res->loadMask & 4) != 0, 0x8c);
    K_ASSERT((~res->readyMask & 0x10) != 0, 0x8d);
    scenario = datGetScenarioMode();
    if (scenario != 0) {
        scenario = datGetFlag(0x2f0);
        if (scenario != 0) {
            res->request[2] = H_Cdvd_Request("battle/result/AGS_br_lvh.bin", 1);
        } else {
            res->request[2] = H_Cdvd_Request("battle/result/AGS2_br_lvh.bin", 1);
        }
    } else {
        res->request[2] = H_Cdvd_Request("battle/result/br_lvh.bin", 1);
    }
    res->loadMask |= 4;
}


// FUN_00233d20
u32 brResIsLvhArchiveLoading(void)
{
    K_ASSERT(sBrRes != NULL, 0x52);
    return sBrRes->loadMask & 4;
}


// FUN_00233d70
void* brRes00233d70(s32 index)
{
    BrRes* res;

    K_ASSERT(sBrRes != NULL, 0x52);
    res = sBrRes;
    K_ASSERT(res->readyMask & 0x10, 0xb3);
    return res->panel[index];
}


// FUN_00233df0
RwRaster* brRes00233df0(s32 index)
{
    BrRes* res;

    K_ASSERT(sBrRes != NULL, 0x52);
    res = sBrRes;
    K_ASSERT(res->readyMask & 0x10, 0xba);
    return res->raster[index];
}


/* Free the battle result resources.
 * Frees each loaded texture (func_0021cc20), rasters and buffers by readyMask bit, clears 0x10. */
// FUN_00233e70
void brResShutdown(void)
{
    s32 i;
    BrRes* res;
    void** slot;
    RwRaster** rasterSlot;
    void** bufferSlot;

    K_ASSERT(sBrRes != NULL, 0x52);
    res = sBrRes;
    if (res->readyMask & 1) {
        func_0021cc20(res->texture[0]);
    }
    if (res->readyMask & 2) {
        func_0021cc20(res->texture[1]);
    }
    if (res->readyMask & 4) {
        for (i = 0; i < 2; i++) {
            bufferSlot = &res->buffer[i];
            RwFree(*bufferSlot);
        }
    }
    if (res->readyMask & 0x40) {
        for (i = 0; i < 2; i++) {
            slot = &res->icon[i];
            func_0021cc20(*slot);
        }
    }
    if (res->readyMask & 0x20) {
        RwFree(res->data);
    }
    if (res->readyMask & 0x10) {
        K_ASSERT(sBrRes != NULL, 0x52);
        res = sBrRes;
        K_ASSERT(res->readyMask & 0x10, 0xa5);
        for (i = 0; i < 4; i++) {
            slot = &res->panel[i];
            func_0021cc20(*slot);
        }
        for (i = 0; i < 2; i++) {
            rasterSlot = &res->raster[i];
            func_004cde90(*rasterSlot);
        }
        res->readyMask &= ~0x10;
    }
    sBrRes = NULL;
}


/* Per-flip loader of the result archives.
 * When loadMask bits are set and H_Cdvd_IsFileLoaded, unpacks the archives (bpTex0021c9f0 textures, TMX rasters,
 * buffers) into BrRes, sets readyMask and clears loadMask. */
// FUN_00234070
void brResUpdate(void)
{
    BrRes* work;
    void* data;
    s32 i;
    u32 flags;
    u32 size;

    K_ASSERT(sBrRes != NULL, 0x52);
    work = sBrRes;
    if (work->loadMask & 1) {
        flags = work->readyMask;
        if (~flags & 1) {
            K_ASSERT((~flags & 2) != 0, 0xea);
            if (H_Cdvd_IsFileLoaded(work->request[0])) {
                for (i = 0; i < 2; i++) {
                    switch (i) {
                    case 0:
                        work->texture[0] = bpTex0021c9f0(H_Cdvd_ArchiveGetFile(work->request[0], i, &size));
                        work->readyMask |= 1;
                        break;
                    case 1:
                        work->texture[1] = bpTex0021c9f0(H_Cdvd_ArchiveGetFile(work->request[0], i, &size));
                        work->readyMask |= 2;
                        break;
                    default:
                        K_ASSERT(0, 0xfe);
                    }
                }
                H_Cdvd_Destroy(work->request[0]);
            }
        } else {
            K_ASSERT((flags & 1) && (flags & 2), 0x109);
        }
        if ((work->readyMask & 1) && (work->readyMask & 2)) {
            work->loadMask &= ~1;
        }
    }
    if ((work->loadMask & 2) && H_Cdvd_IsFileLoaded(work->request[1])) {
        for (i = 0; i < 5; i++) {
            switch (i) {
            case 0:
            {
                void* copy;
                s32 fileSize;
                data = H_Cdvd_ArchiveGetFile(work->request[1], i, &size);
                copy = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
                work->buffer[0] = copy;
                fileSize = size;
                memcpy(copy, data, fileSize);
                break;
            }
            case 1:
            {
                void* copy;
                s32 fileSize;
                data = H_Cdvd_ArchiveGetFile(work->request[1], i, &size);
                copy = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
                work->buffer[1] = copy;
                fileSize = size;
                memcpy(copy, data, fileSize);
                break;
            }
            case 2:
            {
                void* file;
                s32 entrySize;
                file = H_Cdvd_ArchiveGetFile(work->request[1], i, &size);
                entrySize = size;
                brRes00234710(file, entrySize);
                break;
            }
            case 3:
                brRes00234690(0, H_Cdvd_ArchiveGetFile(work->request[1], i, &size));
                break;
            case 4:
                brRes00234690(1, H_Cdvd_ArchiveGetFile(work->request[1], i, &size));
                break;
            default:
                K_ASSERT(0, 0x132);
            }
        }
        work->readyMask |= 4;
        H_Cdvd_Destroy(work->request[1]);
        work->loadMask &= ~2;
    }
    if ((work->loadMask & 4) && H_Cdvd_IsFileLoaded(work->request[2])) {
        for (i = 0; i < 6; i++) {
            void* archiveData;
            archiveData = H_Cdvd_ArchiveGetFile(work->request[2], i, &size);
            switch (i) {
            case 0:
                work->panel[0] = bpTex0021c9f0(archiveData);
                break;
            case 1:
                work->raster[0] = bpTexCreateTmxRaster(archiveData);
                break;
            case 2:
                work->raster[1] = bpTexCreateTmxRaster(archiveData);
                break;
            case 4:
                work->panel[1] = bpTex0021c9f0(archiveData);
                break;
            case 5:
                work->panel[2] = bpTex0021c9f0(archiveData);
                break;
            case 3:
                work->panel[3] = bpTex0021c9f0(archiveData);
                break;
            default:
                K_ASSERT(0, 0x159);
            }
        }
        H_Cdvd_Destroy(work->request[2]);
        work->readyMask |= 0x10;
        work->loadMask &= ~4;
    }
}

// FUN_00234570
void* brResGetTexture(s32 index)
{
    K_ASSERT(sBrRes != NULL, 0x52);
    return sBrRes->texture[index];
}

// FUN_002345d0
void* brRes002345d0(s32 index)
{
    K_ASSERT(sBrRes != NULL, 0x52);
    return sBrRes->buffer[index];
}

// FUN_00234630
void* brResGetIcon(s32 index)
{
    K_ASSERT(sBrRes != NULL, 0x52);
    return sBrRes->icon[index];
}

// FUN_00234690
void brRes00234690(s32 index, void* data)
{
    BrRes* work;
    void* texture;

    K_ASSERT(sBrRes != NULL, 0x52);
    work = sBrRes;
    texture = bpTex0021c9f0(data);
    work->icon[index] = texture;
    work->readyMask |= 0x40;
}

// FUN_00234710
void brRes00234710(void* data, u32 size)
{
    BrRes* work;
    void* copy;

    K_ASSERT(sBrRes != NULL, 0x52);
    work = sBrRes;
    K_ASSERT((~work->readyMask & 0x20) != 0, 0x182);
    copy = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
    memcpy(copy, data, size);
    work->data = copy;
    work->readyMask |= 0x20;
}

// FUN_002347e0
u32 brRes002347e0(void)
{
    K_ASSERT(sBrRes != NULL, 0x52);
    return (u32)sBrRes->data;
}
/* Initialise the reward panel work (gBrPanelWork).
 * BrPanelResultWork.flags = 0, entryCount = 0, creates the hero-name text handle (datPersonaGetGivenName(PC_HERO)),
 * initialises the panel quads and sets gBrPanelWork. */
// FUN_00234820
void brPanelInit(BrPanelResultWork* work)
{
    float rect[4];
    u8 color[4];

    work->flags = 0;
    work->entryCount = 0;
    frFontSetFlagBits(1);
    frFontClearFlagBits(2);
    work->panelHandle = FUN_003b0970(datPersonaGetGivenName(PC_HERO), 1, 6, 0, NULL);
    frFontClearFlagBits(1);
    frFontSetFlagBits(2);
    thunk_FUN_003b0e54(work->panelHandle, 0xffffff);
    frFontSetTextScale(work->panelHandle, RwIm2DGetNearScreenZ() - func_0021ea00(0x28));
    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = 640.0f;
    rect[3] = 448.0f;
    bpTexSetQuadRect(&work->wipeSlots[3], rect);
    bpTexSetQuadDepth(&work->wipeSlots[3], func_0021ea00(10));
    color[0] = 0xff;
    color[1] = 0xff;
    color[2] = 0xff;
    color[3] = 0;
    bpTexSetQuadColor(&work->wipeSlots[3], color);
    work->level = datGetLevel(PC_HERO) & 0xff;
    gBrPanelWork = work;
}




#pragma opt_loop_invariants off
#pragma optimization_level 2







#pragma optimization_level 3
#define brResGetTexture(x) ((x) == 0 ? texture : digitTexture)
#define BR_PANEL_SET_RECT(dst, x, y, w, h) \
    do { \
        rect[0] = (x); \
        rect[1] = (y); \
        rect[2] = (w); \
        rect[3] = (h); \
        bpTexSetQuadRect((dst), rect); \
    } while (0)
#define BR_PANEL_SET_VERTICES(dst) \
    do { bpTexSetQuadCorners((dst), rect); } while (0)
#define BR_PANEL_ANIMATE(dst, duration) \
    do { anim = func_0021ea00((duration)); \
         bpTexSetQuadDepth((dst), anim); } while (0)
#define BR_PANEL_SET_COLOR(dst, alpha) \
    do { \
        color[0] = 0xff; \
        color[1] = 0xff; \
        color[2] = 0xff; \
        color[3] = (u8)(u32)(255.0f * (alpha)); \
        bpTexSetQuadColor((dst), color); \
    } while (0)
#undef brResGetTexture
#undef BR_PANEL_SET_RECT
#undef BR_PANEL_SET_VERTICES
#undef BR_PANEL_ANIMATE
#undef BR_PANEL_SET_COLOR
#pragma optimization_level 2
#pragma opt_loop_invariants on
