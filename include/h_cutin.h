#ifndef H_CUTIN_H
#define H_CUTIN_H

#include "rw/rwcore.h"
#include "h_sfdply.h"
#include "h_maestro.h"

void func_00114450(f32 depth, u32 color, u32 colorAlpha, f32 x, f32 y,
                   s32 ignoredWidth, s32 height, const RwTexture* texture);
void func_00113d80(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height);
void func_00114af0(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height, const u32* textureState);
void* func_00116f80(KwlnTask* task);
u32 H_Maestro_00111cb0(KwlnTask* hmaestroTask);
u32 H_Maestro_FinishedInit(KwlnTask* hmaestroTask);
void func_001125d0(void);
void campD8SetSprite(MaestroRenderNode* sprite, u32 setStates);
void func_001124b0(void* node);
void func_00115de0(MaestroRenderNode* node, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y, u16 scale, u8 alphaCutoff, u8 red, u8 green, u8 blue, f32 depth);

void* func_001166a0(KwlnTask* parent, u32 param, u32 param2);

u32 func_00116760(KwlnTask* task);

u32 func_001167c0(KwlnTask* task, u32 index);

void* func_00116e20(KwlnTask* parent, u32 param);

u32 func_00116ed0(KwlnTask* task);

u32 H_Maestro_GetPerEfect1Frame(KwlnTask* task);

#endif
