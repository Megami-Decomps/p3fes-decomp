#include "temporary.h"
#include "include_asm.h"
#include "temporary.h"
#include "Kosaka/k_assert.h"
#include "itfMesCmd.h"
#include "fr_font_internal.h"
#include "pcId.h"
#include "datCalendar.h"
#include "frTagTable.h"
#include "g_flags.h"
#include "frFont.h"
#include "Main/datSocialLink.h"
#include "fmGslCont.h"
#include "frFontRaster.h"
#include "Graphics/primitive.h"

/* Message cursor the tag-table readers walk: the message data plus the byte offset
 * of the tag arguments being decoded. */
typedef struct FrTagReader
{
    u8 unk_00[0x10]; // 0x00
    u32 base;        // 0x10. Address of the message data
    struct FrTagState* state; // 0x14. Decoder state the tag readers update
    s32 offset;      // 0x18. Offset of the current tag
} FrTagReader;

/* Decoder state shared by the tag readers. */
typedef struct FrTagState
{
    u8 unk_00[0x30]; // 0x00
    u32 value;       // 0x30. Current tag argument
    u32 unk_34;      // 0x34
    u32 active;      // 0x38. Set when the tag has a live target
    s32 result;      // 0x3c. Decoded tag value, clamped at zero
} FrTagState;



typedef int (*code)(...);


#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

extern char D_007CD524[4]; /* "%d"; sized so it is gp-relative small data, as in retail */
/* The four arguments of the tag being decoded: the decoders below store them, frTagTableGetArgument0..3 read them. */
static u32 sTagArguments[4];
#include "Main/Battle/Data/datCalc.h"
extern s32 datGetAcademicPoint();
extern s32 datGetCharmPoint();
extern s32 datGetCouragePoint();
extern u8 FUN_001738d0(u16 pcId, u16 statId);
extern u16 datGetPhysicalCondition(s16 pcId);
extern s32 FUN_00172c50(s16* outComuId);
extern void FUN_0017c7f0(s32 index, s64 value);
extern s32 DAT_007ce648;
extern u32 frFontRasterLookup(u32 key, int palette);
extern void FUN_003b35e0(int count);
extern u32 frFontFindOrLoadEntry(u32 key, u32 glyphData, u32 palette);
extern int fmGslContDecodeRun(u8* out, int runIndex, void* stream, u8** dir);
extern u32 FUN_003b41a0(u32 unused, s32 columns, s32 rows, s32 width, s32 height, s32 stride);
extern FmGslContPool* FUN_003b45f0(s32 payloadSize, s32 count);
extern const char* PTR_s_Go_home_006a25c0[];

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void MT_Scene_SetResMotionSlot(u32 resId, s16 slot, s16 animId, s16 motion, s16 loop);
s16 datGetActiveSocialLink(void);
void FUN_00171c40(s32 socialLink, s32 enabled);
void func_0016e2b0(s16 socialLink, s32 value);
u32 func_00170c00(s16 pcId, s16 index, s16 delta);

/* Region call-cast macros */

 
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* ---- canonical prototypes for functions the parts define (build/protos.py) ---- */
typedef u32 int3;
typedef u32 undefined3;
void FUN_003afa40(void);
void FUN_003afad0(int slot_id, int font_data, int resource);
void FUN_003afc70(void);
void FUN_003afe30(void);
void FUN_003aff50(void);
FrFontRasterRef* FUN_003b03a0(u32 width, u32 height, void* data, u32 mode);
FrFontRasterRef * FUN_003b0430(FrFontGlyphData *glyph,u32 param_2);
void FUN_003b05c0(FrFontLineLayout *line);
FrFontGlyphData* FUN_003b0620(u16 character,u8 slotId,u8 palette,u8 effect);
int FUN_003b0840(FrFontGlyphData *glyph);
void FUN_003b0bb0(FrFontLineLayout* line, u8 mode);
void FUN_003b0c20(FrFontLineLayout* line, u16 nodeId);
void FUN_003b0c70(FrFontLineLayout *node);
void FUN_003b0ce0(FrFontLineLayout* line, u8 slot);
int FUN_003b0f50(FrFontLineLayout* line, FrFontGlyphData* glyph, u8 step, u8 speed);
s32 FUN_003b1300(FrFontLineLayout* list);
u32 FUN_003b18c0(void);
u32 FUN_003b1a10(u32 glyphIndex);
u32 FUN_003b1a40(u32 glyphIndex);
void FUN_003b1a70(void);
void FUN_003b1a80(s32 pending);
int FUN_003b1a90(FrFontLineLayout *line);
int FUN_003b1b00(int targetRow, FrFontLineLayout *line);
void FUN_003b1bc0(u32 *outPos, int targetRow, FrFontLineLayout *line);
void FUN_003b1c40(int x, int y, FrFontLineLayout *line);
void FUN_003b1c90(int x, int y, FrFontLineLayout *line);
void FUN_003b1d90(u32 glyph, ItfMesCmdCtx* ctx);
void FUN_003b2020(const char* text, ItfMesCmdCtx* ctx);
void FUN_003b22a0(ItfMesCmdCtx* ctx);
void FUN_003b2400(ItfMesCmdCtx* ctx);
FrFontLineLayout* FUN_003b2430(FrFontDrawParams* params);
FrFontLineLayout* FUN_003b2990(u32 x, u32 y, s32 width, u8 slot, u8 unk0d, u8 unk0e, u8 alpha, u32 text, FrFontLineLayout* layout);
s8 FUN_003b2bf0(u32 text, u32 layoutArg, u32 slotId);
FrFontLineLayout * frFontAppendList(FrFontLineLayout *firstList, FrFontLineLayout *secondList,int mode);
s32 frFontDrawListMode(FrFontLineLayout* list, u32 mode);
u32 frFontFadeNodes(FrFontLineLayout* line);
FrFontLineLayout* frFontListRelease(FrFontLineLayout* line);
void frFontLoadSystemSlot(u32 fontDataAddress);
u32 frFontMaskFlags(u32 value);
int frFontNodeWidth(FrFontLineLayout *node);
/* ---- end canonical prototypes ---- */

/* measured: FUN_003ae420 nd 149 -> 0 with opt_common_subs off; the second argument re-reads the command cursor. */
#pragma push
#pragma opt_common_subs off
// FUN_003AE420
u32 FUN_003ae420(u32 arg, ItfMesCmdCtx* ctx)
{
    s32 first;
    s16 second;
    s32 decodedSecond;
    u8 low;
    u8 high;
    s32 highByte;
    const u8* data;

    data = itfMesCmdData(ctx);
    low = data[0] - 1;
    highByte = data[1];
    if (highByte == 0xff) {
        high = 0;
    } else {
        high = highByte - 1;
    }
    first = (high << 8) | (u8)low;
    data = ctx->stream + ctx->pos;
    low = data[2] - 1;
    highByte = data[3];
    if (highByte == 0xff) {
        high = 0;
    } else {
        high = highByte - 1;
    }
    second = (high << 8) | (u8)low;
    K_ASSERT(first >= 0 && first < 8, 0x2d1);
    decodedSecond = (s16)second;
    K_ASSERT(decodedSecond >= 0 && decodedSecond < 4, 0x2d2);
    FUN_0017c7f0(first, (s16)second);
    return 0;
}
#pragma pop
#pragma opt_common_subs reset
// FUN_003AE560
u32 FUN_003ae560(u32 arg, ItfMesCmdCtx* ctx)
{
    s32 place;

    place = func_0016e190((short)itfMesCmdArg(itfMesCmdData(ctx)));
    K_ASSERT(place >= 0 && (u32)place < 7, 0x2eb);
    FUN_003b22a0(ctx);
    FUN_003b2020(PTR_s_Go_home_006a25c0[place], ctx);
    return 0;
}
/* W389 pragma pair: opt_loop_invariants on + opt_lifetimes on; without nd=76/object=256, with nd=0/object=256; window=256. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_003AE650


u32 FUN_003ae650(u32 unused,FrTagReader* reader)
{
  int index;
  u32 base;
  s32 offset;
  u8 *data;
  u32 value;
  u32 mask;
  u32 newline;

  index = 0;
  offset = reader->offset;
  base = reader->base;
  data = (u8 *)(base + offset);
  mask = 0xf0;
  newline = 10;
  while ((value = data[index++]) != newline) {
    if ((value & mask) == mask) {
      index += ((value & 0xf) - 1) * 2 + 1;
    } else if (value >= 0x80) {
      index++;
    }
  }

  memset(gItfMesInlineText,0,0x80);
  base = reader->base;
  offset = reader->offset;
  FUN_00521250(gItfMesInlineText,base + offset,index);
  gItfMesInlineText[index - 1] = 0;
  gFrFontStateFlags = gFrFontStateFlags | 0x10;
  reader->offset = reader->offset + index;
  return 0;
}
#pragma pop
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
/* measured: disable common-subexpression elimination to reload the command cursor,
 * and propagation to keep the decoded-byte widths (nd 57 -> 0 with both). */
#pragma push
#pragma opt_propagation off
/* Removing this loses FUN_003AE750 (MATCH nd0 -> MISMATCH nd90) - measured. */
#pragma opt_common_subs off
// FUN_003AE750
u32 FUN_003ae750(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u32 rawHigh;
    u8 high;
    u32 equipmentIndex;
    u32 delta;

    data = itfMesCmdData(ctx);
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    equipmentIndex = high << 8 | low;

    data = ctx->stream + ctx->pos + 2;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    delta = high << 8 | low;

    func_00170c00(PC_HERO, (s16)equipmentIndex, (s16)delta);
    return 0;
}
#pragma pop

// FUN_003AE820
u32 FUN_003ae820(u32 arg, ItfMesCmdCtx* ctx)
{
    gFrFontStateFlags = gFrFontStateFlags | 3;
    return 1;
}
// FUN_003AE840
s32 FUN_003ae840(u8 *unusedTask)
{
    return 0;
}
// FUN_003AE850
s32 FUN_003ae850(u8 *unusedTask)
{
    return 0;
}
// FUN_003AE860
s32 FUN_003ae860(u8 *unusedTask)
{
    return 0;
}

// FUN_003AE870
u32 FUN_003ae870(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 value;
    char text[8];

    value = clndGetCurrentMonth();
    sprintf(text, D_007CD524, value);
    FUN_003b22a0(ctx);
    FUN_003b2020(text, ctx);
    return 0;
}

// FUN_003AE8D0
u32 FUN_003ae8d0(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 value;
    char text[8];

    value = clndGetCurrentDay();
    sprintf(text, D_007CD524, value);
    FUN_003b22a0(ctx);
    FUN_003b2020(text, ctx);
    return 0;
}

// FUN_003AE930
u32 FUN_003ae930(void)
{
    s16 id;

    id = FUN_0016dd40();
    FUN_00171c40(id, 1);
    return 0;
}

// FUN_003AE970
u32 FUN_003ae970(void)
{
    s16 id;

    id = FUN_0016dd40();
    FUN_00171c40(id, 0);
    return 0;
}

// FUN_003AE9B0
u32 FUN_003ae9b0(u32 arg, ItfMesCmdCtx* ctx)
{
    char names[7][8] = {"\203\344", "\203\343", "\205\345", "\213\267", "\205\346", "\205\335", "\207\370"};
    s32 weekday;

    weekday = clndGetCurrentWeekDay();
    FUN_003b22a0(ctx);
    FUN_003b2020(names[weekday], ctx);
    return 0;
}
/* W416 triage: retail offsets 0x178-0x18C have 0x10 pairs already emitted nearby in ours; value locals are already s16/u16, so no width edit retained. */
/* Typed five-argument motion-slot decoder: opt_common_subs off preserves the
 * retail cursor reload for each argument; nd 288 asm-only -> 26, object 452/window 464.
 * Residual: the fifth decoded halfword's two temporaries are register-coloured
 * in the opposite order, which also moves one mask across the call setup. */
#pragma push
#pragma opt_dead_assignments off
/* Removing this loses FUN_003AEA50 (NONMATCHING nd26 -> NONMATCHING nd260) - measured. */
#pragma opt_common_subs off
// FUN_003AEA50 NONMATCHING
u32 FUN_003aea50(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;
    u32 rawHigh;
    u32 first;
    u32 second;
    u32 third;
    u32 fourth;
    u32 fifth;
    u8 fifthLow;
    u8 fifthHigh;
    u32 fifthRawHigh;

    data = itfMesCmdData(ctx);
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    first = high << 8 | low;

    data = ctx->stream + ctx->pos + 2;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    second = high << 8 | low;

    data = ctx->stream + ctx->pos + 4;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    third = high << 8 | low;

    data = ctx->stream + ctx->pos + 6;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    fourth = high << 8 | low;

    data = ctx->stream + ctx->pos + 8;
    fifthLow = data[0] - 1;
    fifthRawHigh = data[1];
    if (fifthRawHigh == 0xff) {
        fifthHigh = 0;
    } else {
        fifthHigh = fifthRawHigh - 1;
    }
    fifth = fifthHigh << 8 | fifthLow;

    MT_Scene_SetResMotionSlot((u16)first, (s16)second, (s16)third,
                              (s16)fourth, (s16)fifth);
    return 0;
}
#pragma pop
#pragma opt_dead_assignments reset
#pragma opt_common_subs reset

// FUN_003AEC20
u32 FUN_003aec20(u32 unused, ItfMesCmdCtx* ctx)
{
    const u8* command;
    u8 low;
    u8 high;
    s32 glyph;
    char tag[3];

    command = itfMesCmdData(ctx);
    low = command[0] - 1;
    if (command[1] == 0xff) {
        high = 0;
    } else {
        high = command[1] - 1;
    }
    glyph = FUN_003082f0(NULL, high << 8 | low);
    {
        char table[19] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10};

        tag[0] = 0x8d;
        tag[1] = table[glyph] - 0x5a;
        tag[2] = 0;
    }
    FUN_003b22a0(ctx);
    FUN_003b2020((const char*)tag, ctx);
    return 0;
}
// FUN_003AED10
u32 FUN_003aed10(u32 arg, ItfMesCmdCtx* ctx)
{
    s32 key;
    s16 id;
    u32 name;

    key = itfMesCmdArg(itfMesCmdData(ctx));
    if (key == 0) {
        id = FUN_0016dd40();
        K_ASSERT(id != 0, 0x38c);
        name = FUN_003c3f80(id);
    } else {
        name = FUN_003c3f80(key);
    }
    FUN_003b22a0(ctx);
    FUN_003b2020((const char*)name, ctx);
    return 0;
}
// FUN_003AEE00
u32 FUN_003aee00(u32 arg, ItfMesCmdCtx* ctx)
{
    ctx->slot[3] = 0x14;
    ctx->extra = 0x20;
    return 0;
}

/* Condition tag: compares a status value, a flag or a link state with the second argument and raises bit 0x20 of the
 * tag state. The second argument re-reads the command cursor through the handler's untyped context: retail reloads both
 * stream fields there (0x003AEE7C) with common subexpressions on (it copies the compare constant into `passed` at
 * 0x003AF080, which opt_common_subs off rebuilds: 1 edit), and a read through the converted context is not merged with the
 * typed one (matching-levers E.3a). */
// FUN_003AEE20
u32 FUN_003aee20(u32 arg, void* context)
{
    ItfMesCmdCtx* ctx = context;
    u8* data;
    u8 low;
    u8 high;
    u32 rawHigh;
    u32 operation;
    s32 value;
    u32 passed;

    data = itfMesCmdData(ctx);
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    operation = high << 8 | low;

    data = ITF_MES_CMD_CTX(context)->stream + ITF_MES_CMD_CTX(context)->pos + 2;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    value = high << 8 | low;

    passed = 0;
    switch (operation) {
    case 0:
        if ((s16)datGetAcademicPoint(1) < value) {
            passed = 1;
        }
        break;
    case 1:
        if ((s16)datGetCharmPoint(1) < value) {
            passed = 1;
        }
        break;
    case 2:
        if ((s16)datGetCouragePoint(1) < value) {
            passed = 1;
        }
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        if (FUN_001738d0(1, operation - 3) < value) {
            passed = 1;
        }
        break;
    case 8:
        if (value == datGetPhysicalCondition(1)) {
            passed = 1;
        }
        break;
    case 9:
        if (value != datGetPhysicalCondition(1)) {
            passed = 1;
        }
        break;
    case 10: {
        s16 outId;

        if (FUN_00172c50(&outId) == 0) {
            passed = 1;
        }
        break;
    }
    case 11: {
        s16 outId;

        if (FUN_00172c50(&outId) != 0) {
            passed = 1;
        }
        break;
    }
    case 12:
    case 13:
    case 14:
    case 15:
    case 16: {
        u32 flagIds[5] = {0, 0x400, 0xc00, 0x1000, 0x1400};

        if (datGetFlag(value + flagIds[operation - 12]) == 1) {
            passed = 1;
        }
        break;
    }
    case 17:
    case 18:
    case 19:
    case 20:
    case 21: {
        u32 flagIds[5] = {0, 0x400, 0xc00, 0x1000, 0x1400};

        if (datGetFlag(value + flagIds[operation - 17]) == 0) {
            passed = 1;
        }
        break;
    }
    case 22:
    case 23:
    case 24:
    case 25:
        break;
    }
    if (passed != 0) {
        gFrFontStateFlags |= 0x20;
    }
    return 0;
}
/* Typed flag/link dispatcher: opt_common_subs off preserves the retail cursor
 * reload for each argument; nd 370 asm-only -> 0, object 580/window 592. */
#pragma push
/* Removing this loses FUN_003AF110 (MATCH nd0 -> MISMATCH nd321) - measured. */
#pragma opt_common_subs off
// FUN_003AF110
u32 FUN_003af110(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;
    u32 rawHigh;
    u32 operation;
    u32 index;
    u32 value;
    u32 link;

    if ((gFrFontGlyphFlags & 0x80) == 0) {
        return 0;
    }

    data = itfMesCmdData(ctx);
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    operation = high << 8 | low;

    data = ctx->stream + ctx->pos + 2;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    index = high << 8 | low;

    data = ctx->stream + ctx->pos + 4;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    value = high << 8 | low;

    data = ctx->stream + ctx->pos + 6;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    link = high << 8 | low;

    switch (operation) {
    case 0: {
        u32 flagIds[5] = {0, 0x400, 0xc00, 0x1000, 0x1400};

        datSetFlag(flagIds[index] + value, link);
        break;
    }
    case 1:
        FUN_00171c40(datGetActiveSocialLink(), link);
        break;
    case 2:
    case 3:
        clndGetCurrentWeekDay();
        func_0016e2b0(datGetActiveSocialLink(), link);
        break;
    case 6:
        break;
    }
    return 0;
}

#pragma pop
#pragma opt_common_subs reset
// FUN_003AF360


u32 frTagTableGetArgument0(void)



{

  return sTagArguments[0];
}
// FUN_003AF370


u32 frTagTableGetArgument1(void)



{

  return sTagArguments[1];
}
// FUN_003AF380


u32 frTagTableGetArgument2(void)



{

  return sTagArguments[2];
}
// FUN_003AF390


u32 frTagTableGetArgument3(void)



{

  return sTagArguments[3];
}
// FUN_003AF3A0
u32 frTagTableReadArguments01(u32 unused, FrTagReader* reader)
{
  u8* data;
  u8 low;
  u8 high;
  u32 base;
  s32 offset;

  offset = reader->offset;
  base = reader->base;
  data = (u8*)(base + offset);
  low = data[0] - 1;
  if (data[1] == 0xff)
  {
    high = 0;
  }
  else
  {
    high = data[1] - 1;
  }
  sTagArguments[0] = (u32)high << 8 | low;

  offset = reader->offset;
  base = reader->base;
  data = (u8*)(offset + base);
  low = data[2] - 1;
  if (data[3] == 0xff)
  {
    high = 0;
  }
  else
  {
    high = data[3] - 1;
  }
  sTagArguments[1] = (u32)high << 8 | low;
  return 0;
}
// FUN_003AF460
u32 frTagTableReadArguments23(u32 unused, FrTagReader* reader)
{
  u8* data;
  u8 low;
  u8 high;
  u32 base;
  s32 offset;

  offset = reader->offset;
  base = reader->base;
  data = (u8*)(base + offset);
  low = data[0] - 1;
  if (data[1] == 0xff)
  {
    high = 0;
  }
  else
  {
    high = data[1] - 1;
  }
  sTagArguments[2] = (u32)high << 8 | low;

  offset = reader->offset;
  base = reader->base;
  data = (u8*)(offset + base);
  low = data[2] - 1;
  if (data[3] == 0xff)
  {
    high = 0;
  }
  else
  {
    high = data[3] - 1;
  }
  sTagArguments[3] = (u32)high << 8 | low;
  return 0;
}


// FUN_003AF520
u32 FUN_003af520(void)
{
    s16 id;

    id = FUN_0016dd40();
    FUN_00172200(id, 1);
    return 0;
}

// FUN_003AF560
u32 FUN_003af560(void)
{
    s16 id;

    id = FUN_0016dd40();
    FUN_00172200(id, 0);
    return 0;
}
// FUN_003AF5A0
u32 FUN_003af5a0(u32 tagValue,FrTagReader* reader)
{
  u8 lowByte;
  u8 highByte;
  short tagValue16;
  u8 *data;
  u32 base;
  s32 offset;
  u32 spare;

  offset = reader->offset;
  base = reader->base;
  data = (u8 *)(base + offset);
  lowByte = *data - 1;
  highByte = data[1];
  if (highByte == 0xff) {
    highByte = 0;
  }
  else {
    highByte = (highByte - 1) & 0xff;
  }
  tagValue16 = (short)(((u16)highByte << 8) | (lowByte & 0xff));
  if (reader->state->unk_34 != 0) {
    reader->state->active = 1;
  }
  reader->state->value = tagValue;
  reader->state->result = tagValue16;
  if (reader->state->result < 0) {
    reader->state->result = 0;
  }
  gFrFontStateFlags = gFrFontStateFlags | 0x80;
  return 0;
}
// W295: addu orientation fell to pointer-arith in-place form:
// offset = (u32)((u8 *)base + offset); - not a floor.
// FUN_003AF660


u32 FUN_003af660(u32 tagValue,FrTagReader* reader)
{
  u8 lowByte;
  u8 highByte;
  short tagValue16;
  u8 *data;
  u32 base;
  s32 offset;
  s32 resource;

  offset = reader->offset;
  base = reader->base;
  data = (u8 *)(base + offset);
  lowByte = *data - 1;
  highByte = data[1];
  if (highByte == 0xff) {
    highByte = 0;
  }
  else {
    highByte = (highByte - 1) & 0xff;
  }
  tagValue16 = (short)(((u16)highByte << 8) | (lowByte & 0xff));

  resource = datGetFlag(0x185);
  if (resource == 0) {
    return 0;
  }
  if (reader->state->unk_34 != 0) {
    reader->state->active = 1;
  }
  reader->state->value = tagValue;
  reader->state->result = tagValue16;
  if (reader->state->result < 0) {
    reader->state->result = 0;
  }
  gFrFontStateFlags |= 0x40;
  return 0;
}
// FUN_003AF770


void func_003af770(int first, int second)



{

  FUN_003afad0(first,0,second);

  return;

}
/* Index of the highest set bit of a value; zero maps to zero. The font setup derives its cache
 * shifts from it three times. */
static inline u8 frFontLog2(u32 value)
{
    s32 bits;

    bits = 0;
    if (value == 0) {
        return 0;
    }
    while (value != 0) {
        value >>= 1;
        bits++;
    }
    return bits - 1;
}

/* measured: FUN_003af7a0 26 edits -> 0 with opt_loop_invariants on (retail hoists the manager base out of the clear loops). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003AF7A0
void FUN_003af7a0(s32 width, s32 poolCount)
{
    s32 columns;
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    gFrFontManager.rasterCount = 0;
    gFrFontManager.glyphCount = 0;
    gFrFontManager.lineCount = 0;
    for (i = 0; i < 9; i++) {
        gFrFontManager.slots[i].object = NULL;
    }
    columns = width / 16;
    gFrFontManager.cacheSize = 0x200;
    gFrFontManager.cacheShift = frFontLog2(gFrFontManager.cacheSize);
    gFrFontManager.cacheStride = 1 << (frFontLog2(columns << 5) + 1);
    gFrFontManager.cacheStrideShift = frFontLog2(gFrFontManager.cacheStride);
    for (j = 0; j < 6; j++) {
    }
    gFrFontManager.cacheRows = gFrFontManager.cacheSize >> 6;
    for (k = 0; k < 2; k++) {
        gFrFontManager.lineHeads[k] = NULL;
    }
    FUN_003b41a0(gFrFontManager.cacheBlock, 0x10, columns, 0x20, 0x20, 0x10);
    gFrFontManager.glyphPool = FUN_003b45f0(0x2c, poolCount * 4);
    gFrFontManager.linePool = FUN_003b45f0(0x44, poolCount);
    FUN_003afc70();
    FUN_003aff50();
    for (l = 0; l < 0x20; l++) {
        gFrFontTextSlots[l] = NULL;
    }
    printf("clear texarea  :%s\n", "frFont.c");
    DAT_007ce648 = columns * 16;
    FUN_003b35e0(poolCount);
}
#pragma pop


typedef int (*code)(...);


#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
typedef struct FrFontState {
  u8 unknown_00[4];
  int text_position;
  u8 unknown_08[0x14];
  u8 layout_dirty;
  u8 position_dirty;
} FrFontState;

extern u8 gFrFontCurrentSlot;
extern u32 uGpffffb940;

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void FUN_003afa40(void);











































/* Region call-cast macros */

// FUN_003AFA40 MATCHING


void FUN_003afa40(void)
{
  FUN_003afe30();
  frFontListRelease(gFrFontManager.lineHeads[0]);
  frFontListRelease(gFrFontManager.lineHeads[1]);
  fmGslContFreeNode((u32)gFrFontManager.glyphPool);
  fmGslContFreeNode((u32)gFrFontManager.linePool);
  FUN_003b44a0();
  FUN_0035ac80(gFrFontManager.workMemory[0]);
  FUN_0035ac80(gFrFontManager.workMemory[1]);
  FUN_003b3740();
}

/* ---- unity-build parts (docs/tu_split.md) ---- */
#include "../src/_frFont.c"
#include "../src/_frFontEx.c"
