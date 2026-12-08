#ifndef MAIN_BATTLE_CMD_BPM_MAIN_H
#define MAIN_BATTLE_CMD_BPM_MAIN_H

#include "Utils.h"
#include "Main/Battle/Cmd/bpc_main.h"
void bpmInit(BpcPanelWork* work);
void bpmShutdown(void);
void bpmDraw(void);
void bpmUpdate(void);

void func_00248580(s32 handle, s32 recordIndex);

#endif