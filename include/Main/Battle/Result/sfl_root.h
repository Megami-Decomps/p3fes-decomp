#ifndef MAIN_BATTLE_RESULT_SFL_ROOT_H
#define MAIN_BATTLE_RESULT_SFL_ROOT_H

#include "Utils.h"
#include "datCalendar.h"
#include "Main/Battle/Result/br_card.h"
void sflRootRequestGroundArchive(KwlnTask *task);
u32 func_001f4910(KwlnTask *task);
void func_001f4930(KwlnTask *task);
u32 func_001f4970(KwlnTask *task);
void func_001f54a0(void);
u32 func_001f5810(KwlnTask* task);
void func_001f4650(KwlnTask *task, const BrCardSetupParams *params);
void func_001f4750(KwlnTask *task);
void func_001f3270(KwlnTask *task);
void sflRootCreateShuffleCommand(void);
u32 func_001f4990(void);
void func_001f53a0(void);
void func_001f5510(void);
void func_001f55e0(void);
void func_001f5650(void);
void func_001f56b0(void);
u32 func_001f5760(u16 personaId);

#endif