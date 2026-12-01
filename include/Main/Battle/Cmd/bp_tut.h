#ifndef MAIN_BATTLE_CMD_BP_TUT_H
#define MAIN_BATTLE_CMD_BP_TUT_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"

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

void bpTut00251050(BpTutWork* work);
void FUN_00251060(void);

/* bp_tut's work: gc_pose.c's init stores it, bp_tut.c's functions work on it */
extern BpTutWork* gBpTutWork;                  // 007ce344

void func_002518b0(s32 mode);

#endif