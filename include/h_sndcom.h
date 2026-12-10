#ifndef H_SNDCOM_H
#define H_SNDCOM_H

#include "Utils.h"
void H_SndCom_ReleaseBankSlot(s16 bankSlot);
void H_SndCom_RequestBankFile(s16 bankSlot, s16 fileIndex);
void H_SndCom_RequestBankMemory(s16 bankSlot, s16 fileIndex, void* hdData, u32 data0Size, void* bdData, u32 data1Size, void* sqData, u32 data2Size);
u32 H_SndCom_IsBankSlotReady(s16 bankSlot);
void H_SndCom_StopCue(s16 bankSlot, s16 cueSlot);

typedef struct HSfdImage HSfdImage;
HSfdImage* tmxImageReadCallback(void* stream);

void* tmxImageWriteCallback(void* stream, void* output);

#endif