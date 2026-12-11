#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Result/brp_birth.h"
#include "Main/Battle/Cmd/bas_main.h"
#include "Kosaka/k_assert.h"
#include "Graphics/Model/mdlEffect.h"
#include "Main/Social/gc_res.h"
#include "Main/Battle/Panel/bp_root.h"





 // bp_root.c



// FUN_0024a6c0
void basInit(BasWork* work)
{
    work->flags = 0;
    gBasMainWork = work;
}
// FUN_0024a6d0
void basShutdown(void)
{
    gBasMainWork = NULL;
}

// FUN_0024a6e0
void basRequestAnalyze(u32 unitId)
{
    BasWork* work;

    K_ASSERT(gBasMainWork != NULL, 0x1d);
    work = gBasMainWork;
    bpRootRequestAnalyze(unitId);
    work->unitId = unitId;
    work->flags |= BAS_PENDING;
}

// FUN_0024a750
u32 basIsAnalyzePending(void)
{
    K_ASSERT(gBasMainWork != NULL, 0x1d);
    return gBasMainWork->flags & BAS_PENDING;
}

// FUN_0024a7a0
void basClearAnalyzePending(void)
{
    K_ASSERT(gBasMainWork != NULL, 0x1d);
    gBasMainWork->flags &= ~BAS_PENDING;
}


#include "Main/Social/sfl_res.h"
#include "Main/Battle/Result/brp_res.h"
#include "rw/rwplcore.h"
#include "Main/Social/sfl_ground.h"




#define BRP_BIRTH_ALLOC(size, flags) \
    RwMalloc((size), (flags))

// Provisional name: never ran; whether the scene is the persona-birth scene (BrpBirthWork) and whether 'Create' is the unit's verb
// FUN_0024A7F0
void brpBirthCreate(void)
{
    BrpBirthWork* work;

    work = (BrpBirthWork*)BRP_BIRTH_ALLOC(0xC570, 0x40000);
    gcResInit(work->cameraWork);
    sflResInit(&work->sflResources);
    brpResInit(&work->resourceWork);
    sflGroundInit(work->renderWork);
    work->flags = 0;
    work->state = 0;
    gBrpBirthWork = work;
}









