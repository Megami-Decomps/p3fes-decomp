#ifndef FR_FONT_H
#define FR_FONT_H

#include "Utils.h"
#include "fr_font_internal.h"
FrFontLineLayout* frFontListReleaseWhenFadedAlt(FrFontLineLayout* list);
int frFontNodeWidth(FrFontLineLayout* node);
int FUN_003b1a90(FrFontLineLayout* line);
void FUN_003b1c40(int x, int y, FrFontLineLayout* line);
void FUN_003b1c90(int x, int y, FrFontLineLayout* line);
FrFontLineLayout* frFontListReleaseWhenFaded(FrFontLineLayout* list);
void thunk_FUN_003b0e54(FrFontLineLayout *line, u32 color);
u16 frFontSetFlagBits(s16 bits);
void frFontSetLinePosition(FrFontLineLayout* line, s32 x, s32 y);
FrFontLineLayout* FUN_003b2900(u32 x, u32 y, u8* text, FrFontLineLayout* layout);
u16 frFontClearFlagBits(u16 bits);
int FUN_003b1360(FrFontLineLayout* line, u32 mode, u32 unusedColor);
s32 frFontDrawList(FrFontLineLayout* list);
s32 frFontDrawListMode(FrFontLineLayout* list, u32 mode);
FrFontLineLayout* FUN_003b0970(const char* text, int slot, int palette, int style, FrFontLineLayout* line);
void frFontSetTextScale(FrFontLineLayout* line, f32 scale);
void frFontSlotFree(u32 slot);
void frFontEnableList(FrFontLineLayout *node);
s8 FUN_003b2bf0(u8* text, FrFontLineLayout* layout, u32 slotId);

/* The font system's state shared by the text decoder, the tag table and the message manager. */
extern u32 gFrFontStateFlags;               // 007cd4e8. Text run state bits (frFontMaskFlags reads them)
extern s16 gFrFontGlyphFlags;               // 007cd500. Default flags of a glyph (frFontSetFlagBits / frFontClearFlagBits edit them)
extern s32 gFrFontWidthScale;               // 007ce638. Glyph width and advance scale out of 128 while positive
extern s32 gFrFontHeightScale;              // 007ce63c. Glyph height scale out of 128 while positive

/* Message pause timer (007ce634): the itf message command FUN_003ad380 sets it to 0x14, the glyph counter decrements it and counts no glyphs while it is above 0 */
extern s32 gFrFontPauseFrames;

/* Extra spacing a new font line is given (007cd4ec, read as a byte; nothing writes it) and the message line pitch in units of 8 (007cd4f0, 0x19 after frFontResetLineSpacing) */
extern s8 gFrFontDefaultSpacing;
extern s32 gFrFontLineSpacing;

#endif
