#ifndef MAIN_BATTLE_CMD_BPE_MAIN_H
#define MAIN_BATTLE_CMD_BPE_MAIN_H

#include "Utils.h"

// 0x10 bytes. Work area of the battle command effect panel (BpRootWork.tutorialMessage)
typedef struct BpeWork
{
    u32 flags;       // 0x00
    s32 mode;        // 0x04
    u16 result;      // 0x08
    u16 firstPersonaId;       // 0x0a. First Persona of the fusion recipe (shown by name; neither is a battle target)
    u16 secondPersonaId;      // 0x0c. Second Persona of the recipe
    u8 pad_000e[2];    // 0x0e
} BpeWork;
typedef char BpeWorkSizeCheck[(sizeof(BpeWork) == 0x10) ? 1 : -1];

/* The effect panel: bpeInit (bpm_main.c) installs it, bpe_main.c works on it */
extern BpeWork* gBpeWork; // 007ce328
void bpeInit(BpeWork* work);
void bpeShutdown(void);

void bpeStartFusionSpellMessage(u16 result, u16 firstPersonaId, u16 secondPersonaId);

u32 bpeIsFusionSpellMessagePending(u32 flag);

#endif