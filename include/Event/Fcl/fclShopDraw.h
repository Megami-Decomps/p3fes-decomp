#ifndef EVENT_FCL_FCLSHOPDRAW_H
#define EVENT_FCL_FCLSHOPDRAW_H

#include "type.h"
#include "fr_font_internal.h"
#include "nmMesWindow.h"
#include "Event/Fcl/fclShopPacks.h"

/* Two 16-bit components in the format read by the message renderer. */
#define FCL_SHOP_PACK_WORD(lo, hi) (((u32)(lo) & 0xffffU) | (((u32)(hi) << 16) & 0xffff0000U))
#include "frTagTable.h"

/* UI draw helpers shared by the shop and Velvet Room list code.
 * Positions are screen pixels. Floats travel in FPRs and integers in GPRs, so the
 * argument order below is the order the callers evaluate them in. */

/* Draw one sprite of the shop sprite sheet at (x, y). */
void fclDrawPackSprite(s32 x, s32 y, f32 depth, u8 alpha, s32 entryIndex, s32 frameOffset);

/* Draw one sprite with an origin, rotation and independent scale. */
void fclDrawPackSpriteEx(s32 x, s32 y, f32 depth, u8 alpha, s32 entryIndex, s32 frameOffset,
                  s32 originX, s32 originY, f32 rotation, f32 scaleX, f32 scaleY);

/* Fill a rectangle with a colour. */
void fclDrawRect(s32 x, s32 y, f32 depth, s32 width, s32 height, u32 color);

/* Draw a triangle of three radii around (x, y), turned by angleDegrees. */
void fclDrawTriangle(s32 x, s32 y, f32 depth, s32 firstRadius, s32 secondRadius, s32 thirdRadius, u32 color, s32 angleDegrees, s32 preserveState);

/* Draw a string field through a glyph callback (the shop and memory-card lists). */
s32 fclDrawNumberWithGlyphCallback(s32 x, s32 y, f32 depth, u32 color, s32 palette, const char* text, u32 flags, s32 spacing, FclShopFontCallback callback);

/* Draw a number or string field at a fixed width. */
s32 fclDrawNumber(s32 x, s32 y, f32 depth, u8 color, s32 font, const void *text, s32 flags);
s32 fclDrawNumberColor(s32 x, s32 y, f32 depth, s32 color, s32 font, const void *text, s32 width);

#endif
