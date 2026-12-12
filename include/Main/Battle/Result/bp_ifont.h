#ifndef BP_IFONT_H
#define BP_IFONT_H

#include "Utils.h"

#include "rw/rwplcore.h"

/* One 0x100-byte digit. The renderer and panel helpers use the same four vertices. */
typedef RwIm2DVertex BpFontQuad[4];

void bpIFontSetNumber(BpFontQuad* quads, s32 capacity, u32 value, s32 style);
void bpIFontLayoutNumber(BpFontQuad* quads, s32 capacity, s32 value, s32 font, const float* origin);
void bpIFontLayoutNumberRight(BpFontQuad* quads, s32 capacity, s32 value, s32 font, const float* origin);
void bpIFontLayoutNumberCentered(BpFontQuad* quads, s32 capacity, u32 value, s32 font, const float* origin);
void bpIFontSetDigitQuad(RwIm2DVertex* quad, s32 character, s32 style);
void* bpIFontGetAtlasRaster(s32 font);

#endif