#ifndef Y_LMAP_H
#define Y_LMAP_H

#include "Yajima/y_misc_internal.h"

/* The box-fill sprite tasks of y_lmap.c (a colored rectangle task under the map UI). */
KwlnTask* FUN_004229d0(KwlnTask* parent, YajimaVec2 position, s8 type);
void FUN_00422c10(KwlnTask* task, s32 depth);
void FUN_00422c30(KwlnTask* task, YajimaVec2 position, YSpriteRect rect);
void FUN_00422c90(KwlnTask* task, u8 red, u8 green, u8 blue, u8 alpha);
void FUN_00422cd0(KwlnTask* task, u8 shown);

s32 FUN_00421ef0(KwlnTask* task);

#endif
