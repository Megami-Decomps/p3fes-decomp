#ifndef MAIN_BATTLE_CMD_BP_TUT_H
#define MAIN_BATTLE_CMD_BP_TUT_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"

/* Choice in BP_TUTORIAL.BIN buffer 2. */
#define BTUTA_1S 3

/* Choices in BP_TUTORIAL.BIN buffer 0. */
typedef enum BpTutorialMessage
{
    BTUT_01S = 3,
    BTUT_10S = 6,
    BTUT_11S = 9,
    BTUT_20S = 12,
    BTUT_21S = 14,
    BTUT_30S = 17,
    BTUT_31S = 19
} BpTutorialMessage;

// 0x14 bytes. Work area of the battle tutorial window (BpRootWork.tutWork)
typedef struct BpTutWork
{
    u32 flags;
    u32 phase;
    s32 type;
    u32 step;
    KwlnTask* task;
} BpTutWork;
typedef char BpTutWork_size_must_be_0x14[sizeof(BpTutWork) == 0x14 ? 1 : -1];

void bpTutInit(BpTutWork* work);
void bpTutShutdown(void);

/* bp_tut's work: gc_pose.c's init stores it, bp_tut.c's functions work on it */
extern BpTutWork* gBpTutWork;                  // 007ce344

void bpTutStart(s32 mode);

#endif