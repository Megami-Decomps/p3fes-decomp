#ifndef FRTAGTABLE_H
#define FRTAGTABLE_H

#include "Utils.h"
int frFontDrawTextWidthScaled(s32 x, s32 y, f32 depth, u32 color, u32 palette, u32 fontSlot, const char* text, u32 alignFlags, u32 widthScale);
void frFontInitManager(s32 cacheWidth, s32 poolCount);

/* The four arguments of the tag being decoded (frTagTable.c). */
u32 frTagTableGetArgument0(void);
u32 frTagTableGetArgument1(void);
u32 frTagTableGetArgument2(void);
u32 frTagTableGetArgument3(void);

#endif