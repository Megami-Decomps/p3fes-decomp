#ifndef MC_H
#define MC_H

#include "Kernel/Kwln/kwlnTask.h"

/* The memory-card window tasks of mc.c that other units create and query. */
s32 func_004204f0(KwlnTask* task);
KwlnTask* func_004214e0(KwlnTask* parent, s32 mode);
void func_004215b0(KwlnTask* task, s32 slot);
void func_00421650(KwlnTask* task);
s32 func_00421700(KwlnTask* task);

#endif
