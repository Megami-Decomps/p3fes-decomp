#ifndef ITF_MES_CMD_H
#define ITF_MES_CMD_H

#include "Utils.h"

struct FrFontLineLayout;

/* State the text interpreter hands to each command handler. */
typedef struct ItfMesCmdCtx
{
    s32 text_x;       // 0x00 the font layout's running text column
    s32 text_position; // 0x04 the font layout's running text row
    u8 pad_08[4];
    u8 slot[4];        // 0x0c per-command byte registers
    s32 pos;           // 0x10 offset of the running command inside the stream
    struct FrFontLineLayout* target; // 0x14
    u8* stream;        // 0x18 command stream
    s8 layout_dirty;   // 0x1c the font layout needs rebuilding
    s8 position_dirty; // 0x1d the font position needs rebuilding
    u16 extra;         // 0x1e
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
    return (u8*)(ctx->pos + (s32)ctx->stream); /* addu order: typed pos + stream and stream + pos swap retail addu; nd 1 in 21 helper callers plus three direct handlers. */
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
void FUN_003b22a0(ItfMesCmdCtx* ctx);
void FUN_003b2020(const char* text, ItfMesCmdCtx* ctx);
void FUN_003b2400(ItfMesCmdCtx* ctx);
void FUN_003b1d90(u32 glyph, ItfMesCmdCtx* ctx);

/* Inline text of a message command (FUN_003ae650 fills it, the itfMesManager line layout hands it on when the font flag 0x10 is set) */
extern u8 gItfMesInlineText[0x80]; // 0095abf0

#endif
