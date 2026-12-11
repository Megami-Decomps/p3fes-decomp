#ifndef BP_IFONT_H
#define BP_IFONT_H

#include "Utils.h"

void bpIFontSetNumber(void* glyphs, s32 capacity, u32 value, s32 style);
void bpIFontLayoutNumber(void* glyphs, s32 capacity, s32 value, s32 font, const float* origin);
void bpIFontLayoutNumberRight(void* glyphs, s32 capacity, s32 value, s32 font, const float* origin);
void bpIFontLayoutNumberCentered(void* glyphs, s32 capacity, u32 value, s32 font, const float* origin);
void bpIFontSetDigitQuad(void* glyph, s32 character, s32 style);
void* bpIFontGetTexture(s32 font);

#endif