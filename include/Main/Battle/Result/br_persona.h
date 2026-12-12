#ifndef MAIN_BATTLE_RESULT_BR_PERSONA_H
#define MAIN_BATTLE_RESULT_BR_PERSONA_H

#include "Utils.h"

typedef struct KwlnTask KwlnTask;

/* Battle-result persona portrait work (sBrPersona). */
typedef struct BrPersonaWork
{
    u32 flags;     // 0x00: bit 0 = portrait loaded
    KwlnTask* task; // 0x04: portrait message-window task
    u16 initialPersonaId; // 0x08: persona whose portrait is loaded
    u16 pad_000a;    // 0x0a
} BrPersonaWork;   // 0x0c

void brPersonaInit(BrPersonaWork* work);
void brPersonaDestroy(void);
void brPersonaShutdown(void);
void brPersonaLoad(u32 personaId);
void brPersonaSetPersona(u32 personaId);
KwlnTask* brPersonaGetStatusTask(void);

#endif