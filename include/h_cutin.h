#ifndef H_CUTIN_H
#define H_CUTIN_H

#include "rw/rwcore.h"
#include "h_sfdply.h"
#include "h_maestro.h"

void H_Maestro_DrawWideTexturedBand(f32 depth, u32 color, u32 colorAlpha, f32 x, f32 y,
                   s32 ignoredWidth, s32 height, const RwTexture* texture);
void H_Maestro_DrawFilledRectAdditive(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height);
void H_Maestro_DrawTexturedRectWithRaster(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height, const u32* textureState);
void* H_Maestro_UpdateMarkSprDrawTask(KwlnTask* task);
u32 H_Maestro_IsNotDrawingOrNearEnd(KwlnTask* hmaestroTask);
u32 H_Maestro_FinishedInit(KwlnTask* hmaestroTask);
void campD8DrawLiveSprites(void);
void campD8DrawSpriteNode(MaestroRenderNode* sprite, u32 setStates);
void campD8FreeSpritePack(MaestroBlobNode* node);
void campD8DrawSpriteTintedScaled(MaestroRenderNode* node, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y, u16 scale, u8 alphaCutoff, u8 red, u8 green, u8 blue, f32 depth);

void* H_Maestro_CreatePerEfect0DrawTask(KwlnTask* parent, u32 param, u32 personaId);

u32 H_Maestro_IsPerEfect0Ready(KwlnTask* task);

u32 H_Maestro_GetPerEfect0EndFrame(KwlnTask* task, u32 index);

void* H_Maestro_CreatePerEfect1DrawTask(KwlnTask* parent, u32 param);

u32 H_Maestro_IsPerEfect1Ready(KwlnTask* task);

u32 H_Maestro_GetPerEfect1Frame(KwlnTask* task);

#endif
