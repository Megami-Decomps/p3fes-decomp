#ifndef MAIN_OPED_ED_SCROLL_H
#define MAIN_OPED_ED_SCROLL_H

#include "Utils.h"
void edScrollDraw(void);
u32* edScrollAllocRecord(void);
void edScrollFreeRecord(u32* record);
void edScrollUpdateRecords(void);
void edScrollBuildRecord(u32* recordWork, char* text, s32 isCaption);
void edScrollMoveRecord(u32* work, const f32* pos);
void edScrollSetRecordColor(u32* work, const u8* color);
u32 edScrollPeekCommand(void);
s32 edScrollPeekCommandArg(void);
void edScrollAdvanceStream(void);
void edResInit(u32* work);
void edScrollShutdown(void);
void edScrollStart(void);
u32 edScrollIsRunning(void);
void edScrollUpdate(void);

#endif