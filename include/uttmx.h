#ifndef UTTMX_H
#define UTTMX_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "h_maestro.h"
void tmxCopyViaScratchpad(void* destination, const void* source, u32 size);
u32 campD8IsSpritePackLoaded(s16* state);
void campD8UpdateSpritePacks(void);
void* campD8LoadSpritePackFromMemory(void* source);
f32 campD8GetSpriteWidth(MaestroRenderNode* sprite);
f32 campD8GetSpriteHeight(MaestroRenderNode* sprite);
void H_Maestro_DrawFilledRect(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height);
void H_Maestro_DrawAlphaGradientQuad(f32 depth, u32 color, RwV2d point0, RwV2d point1, RwV2d point2, RwV2d point3, s32 alpha0, s32 alpha1, s32 alpha2, s32 alpha3);

#endif