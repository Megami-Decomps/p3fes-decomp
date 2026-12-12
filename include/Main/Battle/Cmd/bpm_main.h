#ifndef MAIN_BATTLE_CMD_BPM_MAIN_H
#define MAIN_BATTLE_CMD_BPM_MAIN_H

#include "Utils.h"
#include "Main/Battle/Cmd/bpc_main.h"
void bpmInit(BpcPanelWork* work);
void bpmShutdown(void);
void bpmDraw(void);
void bpmHide(void);

void bpmShowMessage(const char* text);
void bpmShowArchiveMessage(s32 handle, s32 recordIndex);

#endif