#ifndef FRTAGTABLE_H
#define FRTAGTABLE_H

#include "Utils.h"
int frFontDrawTextEffect(s32 x, s32 y, f32 scale, u32 color, u32 character, u32 fontId, const char* text, u32 flags, u32 effect);
void FUN_003af7a0(s32 width, s32 poolCount);

/* The four arguments of the tag being decoded (frTagTable.c). */
u32 frTagTableGetArgument0(void);
u32 frTagTableGetArgument1(void);
u32 frTagTableGetArgument2(void);
u32 frTagTableGetArgument3(void);

#endif