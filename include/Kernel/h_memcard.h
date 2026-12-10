#ifndef H_MEMCARD_H
#define H_MEMCARD_H

#include "Utils.h"

/* Set to 1 by the memory-card process (mcProc) once a save file it read passes its check and is applied; cleared before a new mcProc. */
extern u32 gMcSaveLoaded;                   // 007cdffc
/* While set, the memory-card paths name the other game's save folder (BASLUS-21569) and g_data_2 extracts through FUN_0017a430. */
extern s32 gMcOtherGameSaveMode;            // 007ce00c

/* The slot scan has already run (h_memcard's scan sets it; op_root sets it after its save step) and is skipped afterwards. */
extern s32 gMcSlotScanDone;                 // 007ce018

void H_Memcard_Init();
/* The save/load transaction calls the memory-card window drives (h_memcard.c). */
void H_Memcard_BeginSave(s32 slot, void* image, s32 size);
void H_Memcard_BeginSlotScan(u32* slotTable);
s32 H_Memcard_StepSlotScan(void);
void H_Memcard_SetAbort(void);
s32 H_Memcard_CheckCard(void);
void H_Memcard_SetSlot(s32 slot);
void H_Memcard_BeginLoad(s32 slot, void* image, s32* sizeOut);
s32 H_Memcard_StepLoad(void);
s32 H_Memcard_StepSlotAreaCheck(void);
void func_0018f2a0(void);
void func_0018f2b0(void);
s32 H_Memcard_StepSave(void);

#endif