#ifndef ITFMESRECORDS_H
#define ITFMESRECORDS_H

#include "type.h"

typedef struct FrFontLineLayout FrFontLineLayout;

typedef struct BmdHeader BmdHeader;
s32 itfMesMngInitialize(BmdHeader* bmdHeader);
u32 itfMesMngGetRecordCount(s32 windowIndex);
FrFontLineLayout* FUN_003a52c0(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, s32 handle, s32 recordIndex);
FrFontLineLayout* itfMesMngBuildRecordText(s32 x, s32 y, f32 scale, u32 color, s32 fontSlot, s32 palette, u32 flags, s32 windowIndex, s32 recordIndex);
FrFontLineLayout* FUN_003a5540(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, s32 handle, s32 recordIndex);
FrFontLineLayout* FUN_003a5570(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 handle, s32 recordIndex);
FrFontLineLayout* FUN_003a56f0(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 handle, s32 recordIndex, s32 secondHandle, s32 secondRecordIndex);

#endif
