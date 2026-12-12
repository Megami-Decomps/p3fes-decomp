#ifndef Y_LMAP_H
#define Y_LMAP_H

#include "Yajima/y_misc_internal.h"

/* The box-fill sprite tasks of y_lmap.c (a colored rectangle task under the map UI). */
KwlnTask* Y_Misc_CreateBoxfillProcTask(KwlnTask* parent, YajimaVec2 position, s8 type);
void Y_Misc_SetBoxfillDepth(KwlnTask* task, s32 depth);
void Y_Misc_SetBoxfillRect(KwlnTask* task, YajimaVec2 position, YSpriteRect rect);
void Y_Misc_SetBoxfillColor(KwlnTask* task, u8 red, u8 green, u8 blue, u8 alpha);
void Y_Misc_SetBoxfillShown(KwlnTask* task, u8 shown);

s32 Y_Misc_IsLmapProcDone(KwlnTask* task);

/* The small-map fill and the four rectangles that mask its edges. */
enum YBoxFillType {
    Y_BOXFILL_SMAP_FILL = 2,
    Y_BOXFILL_SMAP_MASK = 3,
};

/* Quarter cosine: zero slope at the start. Y_Misc_EaseVec2 applies the same curve to each coordinate. */
enum YEaseMode {
    Y_EASE_COSINE_IN = 2,
};

#endif
