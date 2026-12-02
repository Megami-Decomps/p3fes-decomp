#include "Kosaka/k_assert.h"
#include "frFont.h"
#include "temporary.h"
#include "include_asm.h"
#include "fr_font_internal.h"



#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))


#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */








/* Region call-cast macros */

#undef frFontSetTextScale
// FUN_003B2C60


void frFontSetTextScale(FrFontLineLayout* line,f32 scale)
{
    if (line == NULL) {
        K_Assert("frFontEx.c",0x13);
    }
    line->scale = scale;
}

#undef FUN_003b2cb0
/* measured: default nd 7 -> nd 0 with opt_lifetimes on. */
#pragma push
#pragma opt_lifetimes on
// FUN_003B2CB0
int FUN_003b2cb0(s32 x,s32 y,f32 scale,u32 color,u32 character,u32 fontId,const char* text,u32 flags,u32 unused)
{
  FrFontLineLayout* line;
  FrFontLineLayout* lineNode;
  FrFontGlyphData* glyph;
  s32 width;
  s32 height;
  s8 faded;

  width = 0;
  if ((char)character == '\n') {
    character = 5;
    color = color & 0xffffff00 | (int)(0.85f * (float)(color & 0xff));
  }

  gFrFontGlyphFlags = (s64)(s16)(gFrFontGlyphFlags | 1) & -3;
  line = FUN_003b0970(text,fontId,character,0,0);
  gFrFontGlyphFlags = (s64)(s16)((s16)gFrFontGlyphFlags & -2) | 2;

  if ((flags & 0xb) != 0) {
    width = 0;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      width = width + glyph->advance;
      width = width + (int)line->spacing;
    }
  }

  if ((flags & 8) != 0) {
    x = x - (width >> 1);
  }
  else {
    if ((flags & 2) != 0) {
      x = x - width;
    }
  }

  if ((flags & 4) != 0) {
    height = frFontGetHeight(fontId);
    y = y - height;
  }
  else {
    if ((flags & 0x10) != 0) {
      y = (int)(((float)y + 0.0f) - 0.3f * (float)frFontGetHeight(fontId));
    }
  }

  if (line == NULL) {
    K_Assert("frFont.c",0x88c);
  }

  line->x = x << 4;
  line->y = y << 3;

  if (line == NULL) {
    K_Assert("frFontEx.c",0x13);
  }
  line->scale = scale;
  for (lineNode = line; lineNode != NULL; lineNode = lineNode->prev) {
    for (glyph = lineNode->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->color = color;
    }
  }

  FUN_003b1360(line,1,0);
  faded = frFontFadeNodes(line);
  if (faded == 0) {
    frFontListRelease(line);
  }
  return width;
}
#pragma pop
#pragma opt_lifetimes reset

#undef FUN_003b2f90
// FUN_003B2F90
int FUN_003b2f90(s32 x, s32 y, f32 scale, u32 color, u32 character, u32 fontId, u8* text, u32 flags, s32 spacing)
{
  FrFontLineLayout* line;
  FrFontLineLayout* lineNode;
  FrFontGlyphData* glyph;
  s32 width;
  s32 height;
  s8 faded;

  width = 0;
  if ((char)character == '\n') {
    character = 5;
    color = color & 0xffffff00 | (int)(0.85f * (float)(color & 0xff));
  }

  gFrFontGlyphFlags = (s64)(s16)(gFrFontGlyphFlags | 1) & -3;
  /* The raster path passes encoded glyph bytes. */
  line = FUN_003b0970((const char*)text, fontId, character, 0, 0);
  if (line == NULL) {
    K_Assert("frFont.c", 0x848);
  }

  line->spacing = spacing;
  {
    s32 layoutWidth = 0;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      layoutWidth += glyph->advance;
      layoutWidth += line->spacing;
    }
    line->width = layoutWidth;
  }

  gFrFontGlyphFlags = (s64)(s16)((s16)gFrFontGlyphFlags & -2) | 2;

  if ((flags & 0xb) != 0) {
    width = 0;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      width = width + glyph->advance;
      width = width + (int)line->spacing;
    }
  }

  if ((flags & 8) != 0) {
    x = x - (width >> 1);
  }
  else {
    if ((flags & 2) != 0) {
      x = x - width;
    }
  }

  if ((flags & 4) != 0) {
    height = frFontGetHeight(fontId);
    y = y - height;
  }
  else {
    if ((flags & 0x10) != 0) {
      y = (int)(((float)y + 0.0f) - 0.3f * (float)frFontGetHeight(fontId));
    }
  }

  if (line == NULL) {
    K_Assert("frFont.c", 0x88c);
  }

  line->x = x << 4;
  line->y = y << 3;

  if (line == NULL) {
    K_Assert("frFontEx.c", 0x13);
  }
  line->scale = scale;

  for (lineNode = line; lineNode != NULL; lineNode = lineNode->prev) {
    FrFontGlyphData* glyph;
    for (glyph = lineNode->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->color = color;
    }
  }

  FUN_003b1360(line, 1, 0);
  faded = frFontFadeNodes(line);
  if (faded == 0) {
    frFontListRelease(line);
  }
  return width;
}

#undef FUN_003b32d0
/* measured: default nd 7 -> nd 0 with opt_lifetimes on. */
#pragma push
#pragma opt_lifetimes on
// FUN_003B32D0
int frFontDrawTextEffect(s32 x,s32 y,f32 scale,u32 color,u32 character,u32 fontId,const char* text,u32 flags,u32 effect)
{
  FrFontLineLayout* line;
  FrFontLineLayout* lineNode;
  FrFontGlyphData* glyph;
  s32 width;
  s32 height;
  s8 faded;

  width = 0;
  if ((char)character == '\n') {
    character = 5;
    color = color & 0xffffff00 | (int)(0.85f * (float)(color & 0xff));
  }

  gFrFontGlyphFlags = (s64)(s16)(gFrFontGlyphFlags | 1) & -3;
  gFrFontWidthScale = effect;
  line = FUN_003b0970(text,fontId,character,0,0);
  gFrFontWidthScale = 0;
  gFrFontGlyphFlags = (s64)(s16)((s16)gFrFontGlyphFlags & -2) | 2;

  if ((flags & 0xb) != 0) {
    width = 0;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      width = width + glyph->advance;
      width = width + (int)line->spacing;
    }
  }

  if ((flags & 8) != 0) {
    x = x - (width >> 1);
  }
  else {
    if ((flags & 2) != 0) {
      x = x - width;
    }
  }

  if ((flags & 4) != 0) {
    height = frFontGetHeight(fontId);
    y = y - height;
  }
  else {
    if ((flags & 0x10) != 0) {
      y = (int)(((float)y + 0.0f) - 0.3f * (float)frFontGetHeight(fontId));
    }
  }

  if (line == NULL) {
    K_Assert("frFont.c",0x88c);
  }

  line->x = x << 4;
  line->y = y << 3;

  if (line == NULL) {
    K_Assert("frFontEx.c",0x13);
  }
  line->scale = scale;

  for (lineNode = line; lineNode != NULL; lineNode = lineNode->prev) {
    for (glyph = lineNode->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->color = color;
    }
  }

  FUN_003b1360(line,1,0);
  faded = frFontFadeNodes(line);
  if (faded == 0) {
    frFontListRelease(line);
  }
  return width;
}
#pragma pop
#pragma opt_lifetimes reset
// FUN_003B35C0
s32 frFontGetHeight(u32 index)
{
    return gFrFontSlotHeights[(s8)index];
}
