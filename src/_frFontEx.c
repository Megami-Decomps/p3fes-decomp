#include "Kosaka/k_assert.h"
#include "frFont.h"
#include "temporary.h"
#include "include_asm.h"
#include "fr_font_internal.h"
#include "frFontIds.h"



#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))


#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */








/* Region call-cast macros */

#undef frFontSetListDepth
// FUN_003B2C60


void frFontSetListDepth(FrFontLineLayout* line,f32 depth)
{
    if (line == NULL) {
        K_Assert("frFontEx.c",0x13);
    }
    line->depth = depth;
}

#undef frFontDrawText
/* measured: default nd 7 -> nd 0 with opt_lifetimes on. */
#pragma push
#pragma opt_lifetimes on
/* Draw a string at a position: create the text list, fade and draw it, release it. */
// FUN_003B2CB0
int frFontDrawText(s32 x,s32 y,f32 depth,u32 color,u32 palette,u32 fontSlot,const char* text,u32 alignFlags,u32 unused)
{
  FrFontLineLayout* line;
  FrFontLineLayout* lineNode;
  FrFontGlyphData* glyph;
  s32 width;
  s32 height;
  s8 faded;

  width = 0;
  if ((char)palette == '\n') {
    palette = 5;
    color = color & 0xffffff00 | (int)(0.85f * (float)(color & 0xff));
  }

  gFrFontGlyphFlags = (s64)(s16)(gFrFontGlyphFlags | FRFONT_GLYPH_PROPORTIONAL) & ~FRFONT_GLYPH_FIXED_PITCH;
  line = frFontCreateTextList(text,fontSlot,palette,0,0);
  gFrFontGlyphFlags = (s64)(s16)((s16)gFrFontGlyphFlags & ~FRFONT_GLYPH_PROPORTIONAL) | FRFONT_GLYPH_FIXED_PITCH;

  if ((alignFlags & 0xb) != 0) {
    width = 0;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      width = width + glyph->advance;
      width = width + (int)line->spacing;
    }
  }

  if ((alignFlags & FRFONT_ALIGN_CENTER_X) != 0) {
    x = x - (width >> 1);
  }
  else {
    if ((alignFlags & FRFONT_ALIGN_RIGHT) != 0) {
      x = x - width;
    }
  }

  if ((alignFlags & FRFONT_ALIGN_BOTTOM) != 0) {
    height = frFontGetHeight(fontSlot);
    y = y - height;
  }
  else {
    if ((alignFlags & FRFONT_ALIGN_UP_30_PERCENT_HEIGHT) != 0) {
      y = (int)(((float)y + 0.0f) - 0.3f * (float)frFontGetHeight(fontSlot));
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
  line->depth = depth;
  for (lineNode = line; lineNode != NULL; lineNode = lineNode->prev) {
    for (glyph = lineNode->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->color = color;
    }
  }

  frFontDrawListEx(line,1,0);
  faded = frFontFadeNodes(line);
  if (faded == 0) {
    frFontListRelease(line);
  }
  return width;
}
#pragma pop
#pragma opt_lifetimes reset

#undef frFontDrawTextSpaced
// FUN_003B2F90
int frFontDrawTextSpaced(s32 x, s32 y, f32 depth, u32 color, u32 palette, u32 fontSlot, u8* text, u32 alignFlags, s32 spacing)
{
  FrFontLineLayout* line;
  FrFontLineLayout* lineNode;
  FrFontGlyphData* glyph;
  s32 width;
  s32 height;
  s8 faded;

  width = 0;
  if ((char)palette == '\n') {
    palette = 5;
    color = color & 0xffffff00 | (int)(0.85f * (float)(color & 0xff));
  }

  gFrFontGlyphFlags = (s64)(s16)(gFrFontGlyphFlags | FRFONT_GLYPH_PROPORTIONAL) & ~FRFONT_GLYPH_FIXED_PITCH;
  /* The raster path passes encoded glyph bytes. */
  line = frFontCreateTextList((const char*)text, fontSlot, palette, 0, 0);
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

  gFrFontGlyphFlags = (s64)(s16)((s16)gFrFontGlyphFlags & ~FRFONT_GLYPH_PROPORTIONAL) | FRFONT_GLYPH_FIXED_PITCH;

  if ((alignFlags & 0xb) != 0) {
    width = 0;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      width = width + glyph->advance;
      width = width + (int)line->spacing;
    }
  }

  if ((alignFlags & FRFONT_ALIGN_CENTER_X) != 0) {
    x = x - (width >> 1);
  }
  else {
    if ((alignFlags & FRFONT_ALIGN_RIGHT) != 0) {
      x = x - width;
    }
  }

  if ((alignFlags & FRFONT_ALIGN_BOTTOM) != 0) {
    height = frFontGetHeight(fontSlot);
    y = y - height;
  }
  else {
    if ((alignFlags & FRFONT_ALIGN_UP_30_PERCENT_HEIGHT) != 0) {
      y = (int)(((float)y + 0.0f) - 0.3f * (float)frFontGetHeight(fontSlot));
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
  line->depth = depth;

  for (lineNode = line; lineNode != NULL; lineNode = lineNode->prev) {
    FrFontGlyphData* glyph;
    for (glyph = lineNode->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->color = color;
    }
  }

  frFontDrawListEx(line, 1, 0);
  faded = frFontFadeNodes(line);
  if (faded == 0) {
    frFontListRelease(line);
  }
  return width;
}

#undef frFontDrawTextWidthScaled
/* measured: default nd 7 -> nd 0 with opt_lifetimes on. */
#pragma push
#pragma opt_lifetimes on
/* Draw a string scaled to a target width: create the text list, fade and draw it, release it. */
// FUN_003B32D0
int frFontDrawTextWidthScaled(s32 x,s32 y,f32 depth,u32 color,u32 palette,u32 fontSlot,const char* text,u32 alignFlags,u32 widthScale)
{
  FrFontLineLayout* line;
  FrFontLineLayout* lineNode;
  FrFontGlyphData* glyph;
  s32 width;
  s32 height;
  s8 faded;

  width = 0;
  if ((char)palette == '\n') {
    palette = 5;
    color = color & 0xffffff00 | (int)(0.85f * (float)(color & 0xff));
  }

  gFrFontGlyphFlags = (s64)(s16)(gFrFontGlyphFlags | FRFONT_GLYPH_PROPORTIONAL) & ~FRFONT_GLYPH_FIXED_PITCH;
  gFrFontWidthScale = widthScale;
  line = frFontCreateTextList(text,fontSlot,palette,0,0);
  gFrFontWidthScale = 0;
  gFrFontGlyphFlags = (s64)(s16)((s16)gFrFontGlyphFlags & ~FRFONT_GLYPH_PROPORTIONAL) | FRFONT_GLYPH_FIXED_PITCH;

  if ((alignFlags & 0xb) != 0) {
    width = 0;
    for (glyph = line->glyphs; glyph != NULL; glyph = glyph->next) {
      width = width + glyph->advance;
      width = width + (int)line->spacing;
    }
  }

  if ((alignFlags & FRFONT_ALIGN_CENTER_X) != 0) {
    x = x - (width >> 1);
  }
  else {
    if ((alignFlags & FRFONT_ALIGN_RIGHT) != 0) {
      x = x - width;
    }
  }

  if ((alignFlags & FRFONT_ALIGN_BOTTOM) != 0) {
    height = frFontGetHeight(fontSlot);
    y = y - height;
  }
  else {
    if ((alignFlags & FRFONT_ALIGN_UP_30_PERCENT_HEIGHT) != 0) {
      y = (int)(((float)y + 0.0f) - 0.3f * (float)frFontGetHeight(fontSlot));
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
  line->depth = depth;

  for (lineNode = line; lineNode != NULL; lineNode = lineNode->prev) {
    for (glyph = lineNode->glyphs; glyph != NULL; glyph = glyph->next) {
      glyph->color = color;
    }
  }

  frFontDrawListEx(line,1,0);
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
