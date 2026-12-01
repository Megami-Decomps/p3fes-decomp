#ifndef MT_EVT_DRAW_H
#define MT_EVT_DRAW_H

#include "rw/rwcore.h"

void FUN_003877c0(RwV2d* positions, RwV2d* uv, RwTexture* texture, RwRGBA* color,
                  f32 depth, f32 scale);

void FUN_00386f70(f32 depth, RwV2d* origin, RwV2d* size, RwRGBA* color);
void FUN_00388a40(f32 depth, RwV2d* start, RwV2d* end, RwRGBA* color);

void FUN_00388000(f32* position, f32* size, f32* uv0, f32* uv1, u32* texture,
                  RwRGBA* color, f32 depth, f32 angle, u32 mode);

#endif
