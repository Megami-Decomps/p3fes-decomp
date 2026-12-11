#ifndef MAIN_BATTLE_CMD_BPO_MAIN_H
#define MAIN_BATTLE_CMD_BPO_MAIN_H

#include "Utils.h"
#include "rw/rwplcore.h"

/* Work area of the battle-order voice prompt (gBpoMainWork). */
typedef struct BpoVoiceWork
{
    u32 flags;              // 0x000
    s32 timer;              // 0x004
    s32 mode;               // 0x008
    u32 pad_000c;            // 0x00c
    RwIm2DVertex quads[3][4];  // 0x010
} BpoVoiceWork;
typedef char BpoVoiceWork_size_must_be_0x310[sizeof(BpoVoiceWork) == 0x310 ? 1 : -1];

void bpoInit(BpoVoiceWork* work);
void bpoDraw(void);
void bpdShutdown(void);

/* bpo_main's work: bp_tuta.c's init/destroy stores and clears it, bpo_main.c's functions work on it */
extern BpoVoiceWork* gBpoMainWork;                // 007ce34c

#endif