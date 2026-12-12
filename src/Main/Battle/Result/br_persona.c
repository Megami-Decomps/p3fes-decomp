#include "Kernel/Kwln/kwlnTask.h"
#include "Event/Fcl/fclStatusIds.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Result/br_persona.h"
#include "Event/Fcl/fclMiscTypes.h"
#include "Main/Battle/Result/br_cardIds.h"


static BrPersonaWork* sBrPersona; // 007ce380

DatPersonaWork* datPersonaGetHeroPersonaById(u32 personaId);

// FUN_00264d80
void brPersonaInit(BrPersonaWork* work)
{
    K_ASSERT(sBrPersona == NULL, 0x2d);
    work->flags = 0;
    sBrPersona = work;
}

// FUN_00264dd0
void brPersonaShutdown(void)
{
    K_ASSERT(sBrPersona != NULL, 0x27);
    if (sBrPersona->flags & BR_PERSONA_FLAG_HAS_STATUS_TASK) {
        brPersonaDestroy();
    }
    sBrPersona = NULL;
}

// FUN_00264e30
void brPersonaLoad(u32 personaId)
{
    BrPersonaWork* work;
    DatPersonaWork* resource;
    KwlnTask* task;

    K_ASSERT(sBrPersona != NULL, 0x27);
    work = sBrPersona;
    work->initialPersonaId = (u16)personaId;
    resource = datPersonaGetHeroPersonaById(personaId);
    task = psStatusStart(0, 0, 0, 0);
    work->task = task;
    psStatusSetPreview(task, resource, NULL);
    psStatusSetPersonaTint(work->task, -1);
    psStatusSetStateON(work->task, PS_STATUS_FADE_IN);
    work->flags |= BR_PERSONA_FLAG_HAS_STATUS_TASK;
}

// FUN_00264ef0
void brPersonaSetPersona(u32 personaId)
{
    BrPersonaWork* work;
    DatPersonaWork* resource;

    K_ASSERT(sBrPersona != NULL, 0x27);
    work = sBrPersona;
    K_ASSERT(work->initialPersonaId != (u16)personaId, 0x59);
    resource = datPersonaGetHeroPersonaById(personaId);
    psStatusSetPreview(work->task, resource, NULL);
}

// FUN_00264f90
void brPersonaDestroy(void)
{
    BrPersonaWork* work;

    K_ASSERT(sBrPersona != NULL, 0x27);
    work = sBrPersona;
    kwlnTaskDestroyWithHierarchy(work->task);
    work->flags &= ~(u32)BR_PERSONA_FLAG_HAS_STATUS_TASK;
}

// FUN_00264ff0
KwlnTask* brPersonaGetStatusTask(void)
{
    K_ASSERT(sBrPersona != NULL, 0x27);
    return sBrPersona->task;
}
