#ifndef ITF_MES_CMD_H
#define ITF_MES_CMD_H

#include "Utils.h"

struct FrFontLineLayout;

/* State the text interpreter hands to each command handler. The same object as FrFontDrawParams (include/fr_font_internal.h)
 * and the tag readers' view of it in frTagTable.c: the three share one vocabulary. */
typedef struct ItfMesCmdCtx
{
    s32 x;       // 0x00 the font layout's running text column // Provisional name: the handlers never read it directly so the column role comes only from the layout builders
    s32 y; // 0x04 the font layout's running text row // Provisional name: the unit is eighth pixels so y is the coordinate but the old name hid that and the unit is read from one function only
    u8 pad_08[4];
    u8 fontSlot;       // 0x0c font slot of the following glyphs (tag 0x06)
    u8 palette;        // 0x0d palette of the following glyphs (tag 0x02)
    u8 effect;         // 0x0e glyph effect of the following glyphs (tag 0x09)
    u8 revealSpeed;    // 0x0f reveal speed of the line (tags 0x07 and 0x3f)
    s32 text;          // 0x10 the message text (an address). The roles are text + cursor, but the declared types are the swapped pair
                       // (s32 here, u8* below): MWCC loads the pointer-typed operand of the sum first, and retail loads 0x18 first
                       // (measured: u8* text / s32 cursor mismatches 37 handlers on the addu operand order; see itfMesCmdData)
    struct FrFontLineLayout* layout; // 0x14 line list built so far // Provisional name: the three type names FrFontDrawParams ItfMesCmdCtx and FrTagState view one object so the role claim depends on that unification
    u8* cursor;        // 0x18 read position in the text: the byte offset of the running tag (typed as a pointer, see text)
    s8 newLinePending;   // 0x1c the next glyph starts a new font line (set by every tag that ran and by a line feed)
    s8 newPositionPending; // 0x1d the next new line takes its position from text_x / text_position
    u16 revealStep;         // 0x1e // Provisional name: step names a threshold the previous glyph alpha must reach more than a step size and the view calls it extra
} ItfMesCmdCtx;

/* Command arguments are two bytes biased by one; 0xff in the high byte means zero. */
#define ITF_MES_CMD_ARG(ctx, n) \
    ((u8)(((ctx)->stream + (ctx)->pos)[(n) * 2 + 1] == 0xff ? 0 : ((ctx)->stream + (ctx)->pos)[(n) * 2 + 1] - 1) << 8 | \
     (u8)(((ctx)->stream + (ctx)->pos)[(n) * 2] - 1))

/* The command handlers are entries of the font engine's tag table (gFrFontTagHandlers in _frFont.c, slot type
 * FrFontTagHandler: s32 (*)(u32 tag, void* context)); a handler that takes the slot's untyped context converts it here. */
#define ITF_MES_CMD_CTX(context) ((ItfMesCmdCtx*)(context))

/* Address of the running command's arguments. */
static inline u8* itfMesCmdData(ItfMesCmdCtx* ctx)
{
    return (u8*)(ctx->text + (s32)ctx->cursor); /* addu order: the declared types of text and cursor decide it (see ItfMesCmdCtx); text + cursor with the roles' types swaps retail's addu: nd 1 in 21 helper callers plus three direct handlers. */
}

/* A command argument is two bytes biased by one; 0xff in the high byte means zero. */
static inline u32 itfMesCmdArg(const u8* data)
{
    u8 low;
    u8 high;

    low = data[0] - 1;
    high = data[1];
    if (high == 0xff) {
        high = 0;
    } else {
        high = high - 1;
    }
    return high << 8 | low;
}

/* Font engine entry points the command handlers drive. */
void frFontFlushPendingLayout(ItfMesCmdCtx* ctx);
void frFontLayoutText(const char* text, ItfMesCmdCtx* ctx);
void frFontContextNewLine(ItfMesCmdCtx* ctx);
void frFontLayoutSlotText(u32 slotIndex, ItfMesCmdCtx* ctx);

/* Inline text of a message command (itfMesCmdSetLabelText fills it, the itfMesManager line layout hands it on when the font flag 0x10 is set) */
extern u8 gItfMesInlineText[0x80]; // 0095abf0

#endif
