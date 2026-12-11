#ifndef MAIN_SOCIAL_SFL_PERSONA_H
#define MAIN_SOCIAL_SFL_PERSONA_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"

typedef struct SflPersonaWork
{
    u32 flags;      // 0x00
    KwlnTask* resource; // 0x04
    u16 personaId;  // 0x08
    u16 pad_0a;   // 0x0a
    u32 timer;      // 0x0c
} SflPersonaWork;
typedef char SflPersonaWork_size_must_be_0x10[sizeof(SflPersonaWork) == 0x10 ? 1 : -1];

void sflPersonaDestroy(void);
void sflPersonaInit(SflPersonaWork* work);
void sflPersonaUpdate(void);
void sflPersonaLoad(u32 id);
void sflPersonaSetPersona(u32 id);
u32 sflPersonaIsLoading(void);
void sflPersonaStartExitTransition(void);
u32 sflPersonaIsTransitioning(void);

#endif