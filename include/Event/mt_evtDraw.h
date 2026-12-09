#ifndef MT_EVT_DRAW_H
#define MT_EVT_DRAW_H

#include "rw/rwcore.h"

void evtDrawTexturedQuad2D(RwV2d* corners, RwV2d* uv, RwTexture* texture, RwRGBA* color,
                  f32 depth, f32 scale);

void evtDrawRect2D(f32 depth, RwV2d* origin, RwV2d* size, RwRGBA* color);
void evtDrawLine2D(f32 depth, RwV2d* start, RwV2d* end, RwRGBA* color);

void evtDrawTexturedRect2D(f32* position, f32* size, f32* uv0, f32* uv1, u32* texture,
                  RwRGBA* color, f32 depth, f32 angle, u32 blendMode);

#endif
