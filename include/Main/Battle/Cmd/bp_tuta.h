#ifndef MAIN_BATTLE_CMD_BP_TUTA_H
#define MAIN_BATTLE_CMD_BP_TUTA_H

#include "Utils.h"

// 0x18 bytes. Work area of the battle tutorial advance prompt (BpRootWork.tutaWork)
typedef struct BpTutaWork
{
    u32 flags;       // 0x00
    u32 phase;       // 0x04
    u32 step;        // 0x08
    u8 pad_000c[0xc];  // 0x0c
} BpTutaWork;
typedef char BpTutaWork_size_must_be_0x18[sizeof(BpTutaWork) == 0x18 ? 1 : -1];

/* The advance prompt: bpTutaInit (bp_tut.c) installs it, bp_tuta.c works on it */
extern BpTutaWork* gBpTutaWork; // 007ce348
void bpTutaInit(BpTutaWork* work);
void bpoShutdown(void);

#endif