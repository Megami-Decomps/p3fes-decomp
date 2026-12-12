#ifndef MAIN_BATTLE_PANEL_BP_PERSONA_H
#define MAIN_BATTLE_PANEL_BP_PERSONA_H

#include "Utils.h"

typedef struct KwlnTask KwlnTask;

typedef struct BpPersonaWork
{
    u32 flags;      /* 0x00. 1 window created, 2 window loading */
    KwlnTask* window; /* 0x04. message window task */
    u16 persona;    /* 0x08 */
    u16 pad_0a;
} BpPersonaWork;

typedef char BpPersonaWork_size_must_be_0xc[sizeof(BpPersonaWork) == 0xc ? 1 : -1];

void bpPersonaInit(BpPersonaWork* work);
void bpPersonaShutdown(void);
void bpPersonaDestroy(void);
void bpPersonaLoad(u32 persona);
void bpPersonaSetPersona(u32 persona);
u32 bpPersonaIsLoading(void);

#endif