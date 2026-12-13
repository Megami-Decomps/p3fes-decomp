#ifndef FR_FONT_H
#define FR_FONT_H

#include "Utils.h"
#include "fr_font_internal.h"
FrFontLineLayout* frFontListReleaseWhenFadedAlt(FrFontLineLayout* list);
int frFontNodeWidth(FrFontLineLayout* node);
int frFontCountRuns(FrFontLineLayout* line);
void frFontMoveListTo(int x, int y, FrFontLineLayout* line);
void frFontListCenterRows(int x, int y, FrFontLineLayout* line);
FrFontLineLayout* frFontListReleaseWhenFaded(FrFontLineLayout* list);
void frFontSetListColor(FrFontLineLayout *line, u32 color);
u16 frFontSetFlagBits(s16 bits);
void frFontSetLinePosition(FrFontLineLayout* line, s32 x, s32 y);
FrFontLineLayout* frFontBuildTextDefault(u32 x, u32 y, u8* text, FrFontLineLayout* layout);
u16 frFontClearFlagBits(u16 bits);
int frFontDrawListEx(FrFontLineLayout* line, u32 mode, u32 unused);
s32 frFontDrawList(FrFontLineLayout* list);
s32 frFontDrawListMode(FrFontLineLayout* list, u32 mode);
FrFontLineLayout* frFontCreateTextList(const char* text, int slot, int palette, int effect, FrFontLineLayout* line);
void frFontSetListDepth(FrFontLineLayout* line, f32 depth);
void frFontSlotFree(u32 slot);
void frFontFastForwardList(FrFontLineLayout *node); /* bypasses the run wait checks on this line only (skipWaits = 1) and sets reveal speed 255 on it and every earlier line; drawing is not made unconditional */
s8 frFontRunTagInText(u8* text, FrFontLineLayout* unusedLayout, u32 tag);

/* The font system's state shared by the text decoder, the tag table and the message manager. */
extern u32 gFrFontStateFlags;               // 007cd4e8. Text run state bits (frFontMaskFlags reads them)
extern s16 gFrFontGlyphFlags;               // 007cd500. Default flags of a glyph (frFontSetFlagBits / frFontClearFlagBits edit them)
extern s32 gFrFontWidthScale;               // 007ce638. Glyph width and advance scale out of 128 while positive
extern s32 gFrFontHeightScale;              // 007ce63c. Glyph height scale out of 128 while positive

/* Completion delay counter (007ce634): the tag 0x18 handler itfMesCmdPause20Frames sets it to 0x14 only when its argument is zero; each qualifying non-null list draw in frFontDrawListEx counts it down, which delays the reported completion of the text, not its drawing */
extern s32 gFrFontCompletionDelayDraws;

/* Extra spacing a new font line is given (007cd4ec, read as a byte; nothing writes it) and the message line pitch in units of 8 (007cd4f0, 0x19 after frFontResetLineSpacing) */
extern s8 gFrFontDefaultSpacing;
extern s32 gFrFontLineSpacing;

#endif
