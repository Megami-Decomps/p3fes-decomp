#ifndef MAIN_SOCIAL_GC_MODEL_H
#define MAIN_SOCIAL_GC_MODEL_H

#include "Utils.h"
#include "rw/rwplcore.h"

f32 func_0020c660(s32 value, s32 mode);
void pscModelScreenPos(s32 unused, const f32* source, f32 scale, void* viewport);
void pscPanelWriteVertexColors(void* work, const u8* color);
void func_0020cd50(void* work, void* resource);
void sflResSetSpritePosition(void* work, const f32* value);
void sflResGetSpritePosition(const void* work, f32* value);

void func_0020c400(void* unused, const f32* source, f32 scale, void* viewport);
void pscPanelSetColor(void* work, const RwRGBA* color);

#endif