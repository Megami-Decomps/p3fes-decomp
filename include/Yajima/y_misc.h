#ifndef Y_MISC_H
#define Y_MISC_H

#include "Utils.h"
#include "h_cursor.h"
#include "Yajima/y_misc_internal.h"
#include "Kosaka/Field/k_unit.h"

u32 Y_Misc_GetT0Count();
void FUN_00434f70(void);
void FUN_004350e0(char exclude, s32 value);
void FUN_00435370(s8 value);
u32 FUN_0043a230(char slot);
void Y_Misc_LoadSmapTextures(void);
void FUN_00434d30(void);
void FUN_00434e60(void);
u32 FUN_004352e0(void);
void* Y_Misc_UpdateStaireDispProcTask(KwlnTask *task);
void Y_Misc_DestroyStaireDispProcTask(KwlnTask *task);
KwlnTask* Y_Misc_CreateStaireDispProcTask(KwlnTask *parent);
void FUN_00430220(KwlnTask *task, YajimaVec2 position);
void FUN_00430270(RwV4d *output, KwlnTask *task);
void FUN_004302a0(KwlnTask *task);
void FUN_00430630(KwlnTask *task);
void FUN_00430a40(char slot);
void* Y_Misc_UpdateSmapMaskDrawTask(KwlnTask* task);
void Y_Misc_DestroySmapMaskDrawTask(KwlnTask *task);
KwlnTask* Y_Misc_CreateSmapMaskDrawTask(KwlnTask *parent, YajimaVec2 position, s8 arg, u8 flag);
void Y_Misc_DestroyNpcThinkProcTask(KwlnTask *task);
u32 FUN_00431880(KwlnTask *task);
u32 FUN_00431aa0(KwlnTask *task);
u32 FUN_00432050(KwlnTask *task);
u32 FUN_00432600(KwlnTask *task);
u32 FUN_00432bb0(KwlnTask *task);
u32 FUN_00433160(KwlnTask *task);
void FUN_004332f0(KwlnTask *task);
void FUN_004333d0(KwlnTask *task);
void FUN_004334d0(KwlnTask *task);
s32 FUN_004339d0(KwlnTask *task);
s32 FUN_00433de0(KwlnTask *task);
void FUN_004343d0(KwlnTask *task);
u32 FUN_00434770(KwlnTask* task, f32 reach, f32 threshold, const YVec3f* target);
u32 FUN_00434920(KwlnTask *task, const YVec3f *target, f32 limit, f32 reach);
void FUN_00434c90(char slot);
s8 FUN_004353f0(FldUnit *row);
char FUN_00435440(char slot);
short FUN_00435660(char slot);
char FUN_00435810(void);
s32 FUN_004359f0(KwlnTask *task, s32 startX, s32 startY, YVec3f *position, s8 goalX, s8 goalY);
void FUN_00435c00(KwlnTask *task);
void FUN_00437e00(char slot, s32 mode);
u32 FUN_00437e20(char slot);
void FUN_00437e80(YVec3f *output, char slot);
void FUN_00439400(char slot);
void FUN_0043a960(KwlnTask *task);
short FUN_0043b980(char slotA, char slotB);
char FUN_0043bc20(char slot);
short FUN_0043c180(char slotIndex);
short FUN_0043c340(char slotIndex);
void* Y_Misc_UpdateTreasureFreeProcTask(KwlnTask* task);
void Y_Misc_DestroyTreasureFreeProcTask(KwlnTask *task);
void FUN_0043c7a0(char slot, u8 value);
char FUN_0043c7f0(char slot);
KwlnTask* Y_Misc_CreateSmapDrawProcTask(KwlnTask *parent, RwV2d scroll);
void FUN_00429e80(KwlnTask *task, u8 value);
s32 FUN_0042ba30(void);
void Y_Misc_SeqCallMap(s32 isRestored, void* seqData);
s32 Y_Misc_SeqExitMap(void);
s32 Y_Misc_SeqCheckMap(void);
void FUN_00429e90(KwlnTask *task, u8 value);
u32 FUN_00433810(s8 x, s8 y);
void FUN_00435060(s8 value);
void FUN_0043a1a0(char slot, char value);
void FUN_00438010(KwlnTask *task);
void FUN_00439520(KwlnTask *task);
u32 FUN_00439f60(void *unused, char slot);
u32 FUN_0043a0b0(void *unused, char slot);
void FUN_0043a2f0(KwlnTask *task);
s16 FUN_0043a9d0(char user, char target, char mode);
void FUN_0043bf50(KwlnTask *task);
KwlnTask* Y_Misc_CreateTreasureFreeProcTask(void *arg);

void func_00434f60(u8 value);

#endif