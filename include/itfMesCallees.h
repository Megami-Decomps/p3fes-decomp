#ifndef ITFMESCALLEES_H
#define ITFMESCALLEES_H

#include "Utils.h"
#include "frFont.h"

/* True prototypes of the engine routines itfMesManager.c calls. */

/* Handle index of the message window the running script command addresses, or a
 * negative value when no window is selected. */

/* Script-side helpers of the choice and cursor commands. */
void fclMiscApplyMessageLayout(s32 handle);
void fclDrawFilledRect(int x, int y, int width, int height, u32 color);
void fclMiscDrawSlotSprite(int x, int y, f32 depth, u8 alpha, int slot, u32 frame, f32 scaleX, f32 scaleY);
void fclBankManagerCloseAllAndFlush(void);

/* Font list setters used on the lists built for window text. */
void frFontSetListRevealSpeed(FrFontLineLayout* list, u8 revealSpeed);
void frFontSetListRevealThreshold(FrFontLineLayout* list, s16 nodeId);
void frFontSetListSlot(FrFontLineLayout* list, s32 slot);
s32 frFontPollFinishedGlyphCount(FrFontLineLayout* list);
void frFontSetListPalette(FrFontLineLayout* line, u8 palette);
const char* datGetItemName(s16 id, s16 rank);

/* Font list builders and drawers. Floats travel in FPRs, the integers in a0..t3. */


FrFontLineLayout* frFontAppendList(FrFontLineLayout* tail, FrFontLineLayout* list, s32 moveAfter);

/* Font list metrics. */
s32 frFontListRowWidth(s32 row, FrFontLineLayout* list);
void frFontListRowPosition(u32* out, s32 row, FrFontLineLayout* list);

typedef struct ItfMesVec2
{
    f32 x;
    f32 y;
} ItfMesVec2;

#endif
