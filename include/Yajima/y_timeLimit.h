#ifndef Y_TIMELIMIT_H
#define Y_TIMELIMIT_H

#include "Utils.h"
#include "h_sfdply.h"
#include "Yajima/y_timeLimitTwinTypes.h"

void Y_TimeLimit_Stop(void);
u32 Y_TimeLimit_GetSeconds(void);
void Y_TimeLimit_DrawClock(void);
void yTimeLimitDrawScaledSprite(u32 frame, f32 x, f32 y, f32 scaleX, f32 scaleY, u8 alpha, s32 centered);
s32 yTimeNameRevealBackground(KwlnTask *task);
s32 yTimeNameRevealOrigin(KwlnTask *task);
s32 yTimeNameRevealRows(KwlnTask *task);
void yTimeLimitReset(void);
u32 Y_TimeLimit_CreateMNameEntryTask(void);
u32 Y_TimeLimit_IsMNameEntryDone(void);
u8 yTimeTrackClear(NameTweenState* track);
u32 yTimeTrackAppendKey(NameTweenState* track, s32 startX, s32 startY, s32 endX, s32 endY, f32 rate, u8 delay, u8 hold, s16 durationFrames);
u32 yTimeTrackAdvance(NameTweenState* track);
u32 yTimeTrackCurrentKey(NameTweenState* track, f32 *output);
s32 yTimeTrackIsNotDone(NameTweenState* track);
s32 yTimeTrackIsIdle(NameTweenState* track);
f32 yTimeTrackProgress(NameTweenState* track);
void Y_TimeLimit_SetFrozen(char frozen);
void yTimeLimitStartRowTransition(KwlnTask* task, s32 mode);
void yTimeLimitInsertGlyph(KwlnTask *task, u16 *glyph);
void yTimeLimitUpdateInput(KwlnTask* task);
void yTimeLimitDrawIdlePulse(KwlnTask *task);
void yTimeNameDrawSelections(KwlnTask *task, s32 mode);
u32 yTimeNameConfirm(KwlnTask *task);
void* Y_TimeLimit_UpdateMNameKeyProcTask(KwlnTask* task);
void Y_TimeLimit_DestroyMNameKeyProcTask(KwlnTask *task);
void* Y_TimeLimit_UpdateMNameEntryTask(KwlnTask *task);
void Y_TimeLimit_SetPaused(u8 value);

#endif