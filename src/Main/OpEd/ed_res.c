#define LIBC_VIEW_MEMCPY
#include "rw/rwcore.h"
#include "Utils.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/op_fade_mid.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/g_data.h"
#include "frFont.h"
#include "Main/OpEd/ed_res.h"

/* GP-owned work records are shared with the adjacent opening/ending TU. */

/* Work area of the ending scroll tail (gEdSrWork). */

/* The resource record at gEdResWork: state flags, the oped/ed_sr archive request and the stream built from its first entry. */
#include "h_cdvd.h"

/* This unit's retail view of memcpy: an int size (config/retail_view_allowlist.txt) */
void* memcpy(void* dst, const void* src, int size);
typedef struct EdResWork {
    u32 flags;       /* 0x00. Bit 0: the archive is requested */
    u32 state;       /* 0x04. Bit 0: the archive is loaded */
    HCdvd* cdvd;     /* 0x08 */
    const u32* stream; /* 0x0c */
} EdResWork;

#include "Main/Battle/Result/brp_param.h"
#include "libc.h"
struct FrFontFileHeader;
extern void frFontSlotLoadResource(s32 slotId, struct FrFontFileHeader* resource);





































// FUN_0027AC60
void edResInit(u32* work)
{
    work[0] = 0;
    work[1] = 0;
    gEdResWork = work;
}

// FUN_0027ac80
void edResShutdown(void)
{
    K_ASSERT(gEdResWork != NULL, 0x31);
    if ((((EdResWork*)gEdResWork)->state & 1) != 0) {
        edResDestroy();
    }
    gEdResWork = NULL;
}

/* Polls the staff roll archive request; when loaded builds the credits stream from file 0, installs files 1 and 2
 * as the font data slots 6 and 7 and releases the request. */
// FUN_0027ace0
void edResUpdate(void)
{
    EdResWork* work;
    u32 size;
    s32 i;
    void* data;
    struct FrFontFileHeader* copy;

    if (gEdResWork == NULL) {
        K_Assert("ed_res.c", 0x31);
    }
    work = (EdResWork*)gEdResWork;
    if ((work->flags & ED_RES_REQUEST_PENDING) != 0 && H_Cdvd_IsFileLoaded(work->cdvd) != 0) {
        for (i = 0; i < 3; i++) {
            data = H_Cdvd_ArchiveGetFile(work->cdvd, i, &size);
            switch (i) {
            case 0:
                work->stream = (const u32*)edCreditsBuildData((const EdCreditsHeader*)data);
                break;
            case 1:
                copy = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
                memcpy(copy, data, size);
                frFontSlotLoadResource(6, copy);
                break;
            case 2:
                copy = RwMalloc(size, rwMEMHINTDUR_GLOBAL);
                memcpy(copy, data, size);
                frFontSlotLoadResource(7, copy);
                break;
            }
        }
        work->state |= 1;
        H_Cdvd_Destroy(work->cdvd);
        work->flags &= ~1u;
    }
}

// FUN_0027ae90
void edResRequest(void)
{
    EdResWork* work;

    if (gEdResWork == NULL) {
        K_Assert("ed_res.c", 0x31);
    }
    work = (EdResWork*)gEdResWork;
    if ((~work->flags & 1) == 0) {
        K_Assert("ed_res.c", 0x76);
    }
    if ((~work->state & 1) == 0) {
        K_Assert("ed_res.c", 0x77);
    }
    if (datGetScenarioMode() == 0) {
        work->cdvd = H_Cdvd_Request("oped/ed_sr.bin", 1);
    } else {
        work->cdvd = H_Cdvd_Request("oped/ed_sr_f.bin", 1);
    }
    work->flags |= ED_RES_REQUEST_PENDING;
}

// FUN_0027af80
u32 edResCheckRequest(void)
{
    K_ASSERT(gEdResWork != NULL, 0x31);
    return ((EdResWork*)gEdResWork)->flags & ED_RES_REQUEST_PENDING;
}

// FUN_0027afd0
void edResDestroy(void)
{
    EdResWork* work;

    K_ASSERT(gEdResWork != NULL, 0x31);
    work = (EdResWork*)gEdResWork;
    K_ASSERT((work->state & 1) != 0, 0x8e);
    edCreditsFreeData((void*)work->stream);
    frFontSlotFree(6);
    frFontSlotFree(7);
    work->state &= ~1u;
}

// FUN_0027b070
const u32* edResGetStream(void)
{
    K_ASSERT(gEdResWork != NULL, 0x31);
    return ((EdResWork*)gEdResWork)->stream;
}
