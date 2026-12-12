#include "Kosaka/k_assert.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "Utils.h"
#include "Main/Battle/Cmd/bse_main.h"
#include "h_snd.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Main/Battle/Panel/bp_rootIds.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */






extern int printf(const char* format, ...);



// FUN_0021b650
void bseInit(BseSelectionWork* work)
{
    work->flags = 0;
    gBseMainWork = work;
}
// FUN_0021b660
void bseShutdown(void)
{
    gBseMainWork = NULL;
}

// FUN_0021b670
void bseRequestSelection(u32 request)
{
    BseSelectionWork* work;
    K_ASSERT(gBseMainWork != NULL, 0x1e);
    work = gBseMainWork;
    work->request = request;
    bpRootRequestSelection(request);
    work->flags |= BSE_FLAG_SELECTION_PENDING;
    work->flags &= ~2u;
}

// FUN_0021b6f0
u32 bseIsSelectionPending(void)
{
    K_ASSERT(gBseMainWork != NULL, 0x1e);
    return gBseMainWork->flags & BSE_FLAG_SELECTION_PENDING;
}

// FUN_0021b740
u32 bseWasSelectionCancelled(void)
{
    BseSelectionWork* work;

    K_ASSERT(gBseMainWork != NULL, 0x1e);
    work = gBseMainWork;
    K_ASSERT(~work->flags & 1, 0x47);
    return work->flags & BSE_FLAG_CANCELLED;
}

// FUN_0021b7c0
u32 bseGetSelectionResult(void)
{
    BseSelectionWork* work;

    K_ASSERT(gBseMainWork != NULL, 0x1e);
    work = gBseMainWork;
    K_ASSERT(~work->flags & 1, 0x4f);
    return work->result;
}

// FUN_0021b830
void bseCancelSelection(void)
{
    BseSelectionWork* work;

    K_ASSERT(gBseMainWork != NULL, 0x1e);
    work = gBseMainWork;
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
    work->flags |= BSE_FLAG_CANCELLED;
    work->flags &= ~1u;
}

// FUN_0021b8b0
void bseCompleteSelection(u32 result)
{
    BseSelectionWork* work;
    K_ASSERT(gBseMainWork != NULL, 0x1e);
    work = gBseMainWork;
    printf("");
    work->result = result;
    work->flags &= ~1u;
}


#include "Kernel/Kwln/kwlnTask.h"
#include "h_cdvd.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Panel/bs_root.h"
#include "Main/g_data.h"
#include "rw/rwplcore.h"
#include "libc.h"

void bpResNoOp(void);










/* Removing this loses bpResUpdate (MATCH nd0 -> MISMATCH nd17) - measured W161. */
