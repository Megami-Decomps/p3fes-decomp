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
#include "Main/g_data.h"
#include "frFont.h"
#include "Main/datSocialLink.h"
#include "fmGslCont.h"
#include "frFontRaster.h"
#include "Graphics/primitive.h"
#include "frFontIds.h"
#include "itfMesIds.h"






#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

extern char sDecimalFormat[4]; /* "%d"; sized so it is gp-relative small data, as in retail */
/* The four arguments of the tag being decoded: the decoders below store them, frTagTableGetArgument0..3 read them. */
static u32 sTagArguments[4];
#include "Main/Battle/Data/datCalc.h"
#include "comuSasoi.h"
extern u8 datPersonaGetStatWithEquipmentByPcId(u16 pcId, u16 statId);
extern s32 gFrFontUnusedColumnWidth;
extern u32 frFontRasterLookup(u32 key, int palette);
extern void frFontRasterCreateCache(int entryCount);
extern u32 frFontFindOrLoadEntry(u32 key, u32 glyphData, u32 palette);
extern u32 fmGslContCacheInit(u32 unused, s32 columns, s32 rows, s32 cellWidth, s32 cellHeight, s32 storageStride);
extern const char* sItfMesClubNames[];

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void MT_Scene_SetResMotionSlot(u32 resId, s16 slot, s16 animId, s16 motion, s16 loop);
s16 datGetActiveSocialLink(void);
void datSetSocialLinkReversedFlag(s32 socialLink, s32 enabled);
void datAddSocialLinkExp(s16 socialLink, s32 value);
u32 datAddItemCount(s16 pcId, s16 itemId, s16 delta);

/* Region call-cast macros */

 
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* ---- canonical prototypes for functions the parts define (build/protos.py) ---- */
typedef u32 int3;
typedef u32 undefined3;
void frFontSlotLoad(int slotId, int fontData, int resource);
void frFontLoadDefaultFont(void);
void frFontReleaseSlots(void);
void frFontLoadClutStub(void);
FrFontRasterRef* frFontAllocRasterRef(u32 width, u32 height, void* data, u32 mode);
FrFontRasterRef * frFontGetGlyphRaster(FrFontGlyphData *glyph,u32 glyphIndex);
void frFontInitLine(FrFontLineLayout *line);
FrFontGlyphData* frFontCreateGlyphNode(u16 character,u8 fontSlot,u8 palette,u8 effect);
int frFontKerningOffset(FrFontGlyphData *glyph);
void frFontSetListMode(FrFontLineLayout* line, u8 revealSpeed);
void frFontSetListRevealStep(FrFontLineLayout* line, u16 nodeId);
void frFontEnableList(FrFontLineLayout *node);
void frFontSetListSlot(FrFontLineLayout* line, u8 slot);
int frFontStepNodeIntensity(FrFontLineLayout* line, FrFontGlyphData* glyph, u8 step, u8 speed);
s32 frFontDrawList(FrFontLineLayout* list);
u32 frFontGetFileGlyphWidth(u32 glyphIndex);
u32 frFontGetFileGlyphHeight(u32 glyphIndex);
void frFontResetLineSpacing(void);
void frFontSetLineSpacing(s32 pending);
int frFontCountRuns(FrFontLineLayout *line);
int frFontListRowWidth(int row, FrFontLineLayout *line);
void frFontListRowPosition(u32 *outPosition, int row, FrFontLineLayout *line);
void frFontMoveListTo(int x, int y, FrFontLineLayout *line);
void frFontListCenterRows(int x, int y, FrFontLineLayout *line);
void frFontLayoutSlotText(u32 slotIndex, ItfMesCmdCtx* ctx);
void frFontLayoutText(const char* text, ItfMesCmdCtx* ctx);
void frFontFlushPendingLayout(ItfMesCmdCtx* ctx);
void frFontContextNewLine(ItfMesCmdCtx* ctx);
FrFontLineLayout* frFontBuildText(FrFontDrawParams* params);
FrFontLineLayout* frFontBuildTextEx(u32 x, u32 y, s32 width, u8 fontSlot, u8 palette, u8 effect, u8 revealSpeed, u8* text, FrFontLineLayout* layout);
s8 frFontRunTagInText(u8* text, FrFontLineLayout* unusedLayout, u32 tag);
FrFontLineLayout * frFontAppendList(FrFontLineLayout *firstList, FrFontLineLayout *secondList,int moveAfter);
s32 frFontDrawListMode(FrFontLineLayout* list, u32 mode);
u32 frFontFadeNodes(FrFontLineLayout* line);
FrFontLineLayout* frFontListRelease(FrFontLineLayout* line);
void frFontLoadSystemSlot(u32 fontDataAddress);
u32 frFontMaskFlags(u32 mask);
int frFontNodeWidth(FrFontLineLayout *node);
/* ---- end canonical prototypes ---- */

/* measured: itfMesCmdSetFarewellVariant nd 149 -> 0 with opt_common_subs off; the second argument re-reads the command cursor. */
#pragma push
#pragma opt_common_subs off
// Provisional name: tag 0x2d is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AE420
u32 itfMesCmdSetFarewellVariant(u32 arg, ItfMesCmdCtx* ctx)
{
    s32 first;
    s16 second;
    s32 decodedSecond;
    u8 low;
    u8 high;
    s32 highByte;
    const u8* data;
    /* Retail's view in this function (config/retail_view_allowlist.txt): the halfword goes to datSetFarewellVariant sign-extended, where the u8 parameter would be masked. */
    extern void datSetFarewellVariant(s32 index, s32 value);

    data = itfMesCmdData(ctx);
    low = data[0] - 1;
    highByte = data[1];
    if (highByte == 0xff) {
        high = 0;
    } else {
        high = highByte - 1;
    }
    first = (high << 8) | (u8)low;
    data = ctx->cursor + ctx->text;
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
    datSetFarewellVariant(first, (s16)second);
    return 0;
}
#pragma pop
#pragma opt_common_subs reset
// FUN_003AE560
u32 itfMesCmdInsertClubName(u32 arg, ItfMesCmdCtx* ctx)
{
    s32 place;

    place = datGetJoinedClubIndex((short)itfMesCmdArg(itfMesCmdData(ctx)));
    K_ASSERT(place >= 0 && (u32)place < CLUB_COUNT, 0x2eb);
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(sItfMesClubNames[place], ctx);
    return 0;
}
/* W389 pragma pair: opt_loop_invariants on + opt_lifetimes on; without nd=76/object=256, with nd=0/object=256; window=256. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Copy label bytes through the next newline, skipping over encoded tags and two-byte glyphs when scanning. The
 * span must fit 128 bytes. Replace the newline with NUL, advance the cursor, flag the label and return 0. */
// FUN_003AE650
u32 itfMesCmdSetLabelText(u32 unused,ItfMesCmdCtx* ctx)
{
  int index;
  u32 base;
  s32 offset;
  u8 *data;
  u32 value;
  u32 mask;
  u32 newline;

  index = 0;
  offset = (s32)ctx->cursor;
  base = (u32)ctx->text;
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
  base = (u32)ctx->text;
  offset = (s32)ctx->cursor;
  FUN_00521250(gItfMesInlineText,base + offset,index);
  gItfMesInlineText[index - 1] = 0;
  gFrFontStateFlags = gFrFontStateFlags | FRFONT_STATE_INLINE_LABEL;
  ctx->cursor = ctx->cursor + index;
  return 0;
}
#pragma pop
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
/* measured: disable common-subexpression elimination to reload the command cursor,
 * and propagation to keep the decoded-byte widths (nd 57 -> 0 with both). */
#pragma push
#pragma opt_propagation off
/* Removing this loses itfMesCmdAddItem (MATCH nd0 -> MISMATCH nd90) - measured. */
#pragma opt_common_subs off
/* Message tag 0x30: gives the hero N of an item. */
// Provisional name: tag 0x30 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AE750
u32 itfMesCmdAddItem(u32 arg, ItfMesCmdCtx* ctx)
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

    data = ctx->cursor + ctx->text + 2;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == 0xff) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    delta = high << 8 | low;

    datAddItemCount(PC_HERO, (s16)equipmentIndex, (s16)delta);
    return 0;
}
#pragma pop

// FUN_003AE820
u32 itfMesCmdEndMessageHideLabel(u32 arg, ItfMesCmdCtx* ctx)
{
    gFrFontStateFlags = gFrFontStateFlags | (FRFONT_STATE_END | FRFONT_STATE_NO_LABEL);
    return 1;
}
// FUN_003AE840
s32 itfMesCmdNoop34(u8 *unusedTask)
{
    return 0;
}
// FUN_003AE850
s32 itfMesCmdNoop35(u8 *unusedTask)
{
    return 0;
}
// FUN_003AE860
s32 itfMesCmdNoop36(u8 *unusedTask)
{
    return 0;
}

// FUN_003AE870
u32 itfMesCmdInsertCurrentMonth(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 value;
    char text[8];

    value = clndGetCurrentMonth();
    sprintf(text, sDecimalFormat, value);
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(text, ctx);
    return 0;
}

// FUN_003AE8D0
u32 itfMesCmdInsertCurrentDay(u32 arg, ItfMesCmdCtx* ctx)
{
    u32 value;
    char text[8];

    value = clndGetCurrentDay();
    sprintf(text, sDecimalFormat, value);
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(text, ctx);
    return 0;
}

// Provisional name: tag 0x39 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AE930
u32 itfMesCmdSetLinkReversed(void)
{
    s16 id;

    id = FUN_0016dd40();
    datSetSocialLinkReversedFlag(id, 1);
    return 0;
}

// Provisional name: tag 0x3a is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), the in-game effect (clears the reversed state of the active social link) is read from the body, not seen
// FUN_003AE970
u32 itfMesCmdClearLinkReversed(void)
{
    s16 id;

    id = FUN_0016dd40();
    datSetSocialLinkReversedFlag(id, 0);
    return 0;
}

// FUN_003AE9B0
u32 itfMesCmdInsertWeekday(u32 arg, ItfMesCmdCtx* ctx)
{
    char names[7][8] = {"\203\344", "\203\343", "\205\345", "\213\267", "\205\346", "\205\335", "\207\370"};
    s32 weekday;

    weekday = clndGetCurrentWeekDay();
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(names[weekday], ctx);
    return 0;
}
/* measured: opt_lifetimes on gives each decoded high byte its own live range (12 edits without). */
#pragma push
#pragma opt_lifetimes on
/* measured: opt_common_subs off reloads the cursor per argument (92 edits without). */
#pragma opt_common_subs off
/* Message tag handler: start the motion slot of the scene resource named by the tag (MT_Scene_SetResMotionSlot). */
// FUN_003AEA50
u32 itfMesCmdSetResourceMotion(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;
    u32 first;
    u32 second;
    u32 third;
    u32 fourth;
    u32 fifth;

    data = itfMesCmdData(ctx);
    low = data[0] - 1;
    high = data[1];
    if (high == ITF_ARG_ZERO_HIGH_BYTE) {
        high = 0;
    } else {
        high--;
    }
    first = high << 8 | low;

    data = ctx->cursor + ctx->text + 2;
    low = data[0] - 1;
    high = data[1];
    if (high == ITF_ARG_ZERO_HIGH_BYTE) {
        high = 0;
    } else {
        high--;
    }
    second = high << 8 | low;

    data = ctx->cursor + ctx->text + 4;
    low = data[0] - 1;
    high = data[1];
    if (high == ITF_ARG_ZERO_HIGH_BYTE) {
        high = 0;
    } else {
        high--;
    }
    third = high << 8 | low;

    data = ctx->cursor + ctx->text + 6;
    low = data[0] - 1;
    high = data[1];
    if (high == ITF_ARG_ZERO_HIGH_BYTE) {
        high = 0;
    } else {
        high--;
    }
    fourth = high << 8 | low;

    data = ctx->cursor + ctx->text + 8;
    low = data[0] - 1;
    high = data[1];
    if (high == ITF_ARG_ZERO_HIGH_BYTE) {
        high = 0;
    } else {
        high--;
    }
    fifth = high << 8 | low;

    MT_Scene_SetResMotionSlot((u16)first, (s16)second, (s16)third,
                              (s16)fourth, (s16)fifth);
    return 0;
}
#pragma pop

/* Message tag 0x3d: inserts the two-byte element icon glyph of a skill, chosen from the skill's attribute through
 * a 19-entry table. */
// Provisional name: tag 0x3d is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AEC20
u32 itfMesCmdInsertSkillElementIcon(u32 unused, ItfMesCmdCtx* ctx)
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
    glyph = datCalcGetSkillAttribute(NULL, high << 8 | low);
    {
        char table[19] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10};

        tag[0] = 0x8d;
        tag[1] = table[glyph] - 0x5a;
        tag[2] = 0;
    }
    frFontFlushPendingLayout(ctx);
    frFontLayoutText(tag, ctx);
    return 0;
}
// FUN_003AED10
u32 itfMesCmdInsertLinkTitle(u32 arg, ItfMesCmdCtx* ctx)
{
    s32 key;
    s16 id;
    u32 name;

    key = itfMesCmdArg(itfMesCmdData(ctx));
    if (key == 0) {
        id = FUN_0016dd40();
        K_ASSERT(id != 0, 0x38c);
        name = comuGetLinkTitle(id);
    } else {
        name = comuGetLinkTitle(key);
    }
    frFontFlushPendingLayout(ctx);
    frFontLayoutText((const char*)name, ctx);
    return 0;
}
// FUN_003AEE00
u32 itfMesCmdSetDefaultRevealSpeed(u32 arg, ItfMesCmdCtx* ctx)
{
    ctx->revealSpeed = 0x14;
    ctx->revealStep = 0x20;
    return 0;
}

/* Condition tag: compares a status value, a flag or a link state with the second argument and raises bit 0x20 of the
 * tag state. The second argument re-reads the command cursor through the handler's untyped context: retail reloads both
 * stream fields there (0x003AEE7C) with common subexpressions on (it copies the compare constant into `passed` at
 * 0x003AF080, which opt_common_subs off rebuilds: 1 edit), and a read through the converted context is not merged with the
 * typed one (matching-levers E.3a). */
// FUN_003AEE20
u32 itfMesCmdHideChoiceIf(u32 arg, ItfMesCmdCtx* context)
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

    data = ITF_MES_CMD_CTX(context)->cursor + ITF_MES_CMD_CTX(context)->text + 2;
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
    case ITF_MES_COND_ACADEMICS_BELOW:
        if (datGetAcademicPoint(PC_HERO) < value) {
            passed = 1;
        }
        break;
    case ITF_MES_COND_CHARM_BELOW:
        if (datGetCharmPoint(PC_HERO) < value) {
            passed = 1;
        }
        break;
    case ITF_MES_COND_COURAGE_BELOW:
        if (datGetCouragePoint(PC_HERO) < value) {
            passed = 1;
        }
        break;
    case ITF_MES_COND_PERSONA_STRENGTH_BELOW:
    case ITF_MES_COND_PERSONA_MAGIC_BELOW:
    case ITF_MES_COND_PERSONA_ENDURANCE_BELOW:
    case ITF_MES_COND_PERSONA_AGILITY_BELOW:
    case ITF_MES_COND_PERSONA_LUCK_BELOW:
        if (datPersonaGetStatWithEquipmentByPcId(PC_HERO, operation - ITF_MES_COND_PERSONA_STRENGTH_BELOW) < value) {
            passed = 1;
        }
        break;
    case ITF_MES_COND_PHYSICAL_CONDITION_IS:
        if (value == datGetPhysicalCondition(PC_HERO)) {
            passed = 1;
        }
        break;
    case ITF_MES_COND_PHYSICAL_CONDITION_IS_NOT:
        if (value != datGetPhysicalCondition(PC_HERO)) {
            passed = 1;
        }
        break;
    case ITF_MES_COND_SECOND_COMU_EVENT_ABSENT: {
        s16 outId;

        if (datGetSecondComuEvent(&outId) == 0) {
            passed = 1;
        }
        break;
    }
    case ITF_MES_COND_SECOND_COMU_EVENT_PRESENT: {
        s16 outId;

        if (datGetSecondComuEvent(&outId) != 0) {
            passed = 1;
        }
        break;
    }
    case ITF_MES_COND_FLAG_SET_0:
    case ITF_MES_COND_FLAG_SET_1:
    case ITF_MES_COND_FLAG_SET_2:
    case ITF_MES_COND_FLAG_SET_3:
    case ITF_MES_COND_FLAG_SET_4: {
        u32 flagIds[5] = {0, 0x400, 0xc00, 0x1000, 0x1400};

        if (datGetFlag(value + flagIds[operation - ITF_MES_COND_FLAG_SET_0]) == 1) {
            passed = 1;
        }
        break;
    }
    case ITF_MES_COND_FLAG_CLEAR_0:
    case ITF_MES_COND_FLAG_CLEAR_1:
    case ITF_MES_COND_FLAG_CLEAR_2:
    case ITF_MES_COND_FLAG_CLEAR_3:
    case ITF_MES_COND_FLAG_CLEAR_4: {
        u32 flagIds[5] = {0, 0x400, 0xc00, 0x1000, 0x1400};

        if (datGetFlag(value + flagIds[operation - ITF_MES_COND_FLAG_CLEAR_0]) == 0) {
            passed = 1;
        }
        break;
    }
    case ITF_MES_COND_NOOP_22:
    case ITF_MES_COND_NOOP_23:
    case ITF_MES_COND_NOOP_24:
    case ITF_MES_COND_NOOP_25:
        break;
    }
    if (passed != 0) {
        gFrFontStateFlags |= FRFONT_STATE_HIDE_CHOICE;
    }
    return 0;
}
/* Typed flag/link dispatcher: opt_common_subs off preserves the retail cursor
 * reload for each argument; nd 370 asm-only -> 0, object 580/window 592. */
#pragma push
/* Removing this loses itfMesCmdChoiceAction (MATCH nd0 -> MISMATCH nd321) - measured. */
#pragma opt_common_subs off
/* Message tag handler run when a choice is confirmed: apply its social link exp / flags (datAddSocialLinkExp,
 * datSetFlag, reversed flag) from the tag data. */
// FUN_003AF110
u32 itfMesCmdChoiceAction(u32 arg, ItfMesCmdCtx* ctx)
{
    u8* data;
    u8 low;
    u8 high;
    u32 rawHigh;
    u32 operation;
    u32 index;
    u32 value;
    u32 link;

    if ((gFrFontGlyphFlags & FRFONT_GLYPH_CHOICE_ACTION) == 0) {
        return 0;
    }

    data = itfMesCmdData(ctx);
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == ITF_ARG_ZERO_HIGH_BYTE) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    operation = high << 8 | low;

    data = ctx->cursor + ctx->text + 2;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == ITF_ARG_ZERO_HIGH_BYTE) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    index = high << 8 | low;

    data = ctx->cursor + ctx->text + 4;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == ITF_ARG_ZERO_HIGH_BYTE) {
        high = 0;
    } else {
        high = rawHigh - 1;
    }
    value = high << 8 | low;

    data = ctx->cursor + ctx->text + 6;
    low = data[0] - 1;
    rawHigh = data[1];
    if (rawHigh == ITF_ARG_ZERO_HIGH_BYTE) {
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
        datSetSocialLinkReversedFlag(datGetActiveSocialLink(), link);
        break;
    case 2:
    case 3:
        clndGetCurrentWeekDay();
        datAddSocialLinkExp(datGetActiveSocialLink(), link);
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
/* Message tag 0x42: reads layout arguments 0 and 1 of the tag into sTagArguments[0..1]. */
// FUN_003AF3A0
u32 frTagTableReadArguments01(u32 unused, ItfMesCmdCtx* ctx)
{
  u8* data;
  u8 low;
  u8 high;
  u32 base;
  s32 offset;

  offset = (s32)ctx->cursor;
  base = (u32)ctx->text;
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

  offset = (s32)ctx->cursor;
  base = (u32)ctx->text;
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
/* Message tag 0x43: reads layout arguments 2 and 3 of the tag into sTagArguments[2..3]. */
// FUN_003AF460
u32 frTagTableReadArguments23(u32 unused, ItfMesCmdCtx* ctx)
{
  u8* data;
  u8 low;
  u8 high;
  u32 base;
  s32 offset;

  offset = (s32)ctx->cursor;
  base = (u32)ctx->text;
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

  offset = (s32)ctx->cursor;
  base = (u32)ctx->text;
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


// Provisional name: tag 0x44 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AF520
u32 itfMesCmdSetLinkBroken(void)
{
    s16 id;

    id = FUN_0016dd40();
    datSetSocialLinkBrokenFlag(id, 1);
    return 0;
}

// Provisional name: tag 0x45 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), no message of the disc carries it (the lane's scan found 0 rows), so the in-game effect is not witnessed
// FUN_003AF560
u32 itfMesCmdClearLinkBroken(void)
{
    s16 id;

    id = FUN_0016dd40();
    datSetSocialLinkBrokenFlag(id, 0);
    return 0;
}
/* Message tag 0x46: records a timed wait (line command 0xf246, frames from the argument, clamped to >= 0) and sets
 * text state bit 0x80, which makes the page ignore buttons and advance by itself. */
// Provisional name: tag 0x46 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), the in-game effect (the page advances by itself after N frames (buttons ignored)) is read from the body, not seen
// FUN_003AF5A0
u32 itfMesCmdAutoAdvanceFrames(u32 tagValue,ItfMesCmdCtx* ctx)
{
  u8 lowByte;
  u8 highByte;
  short tagValue16;
  u8 *data;
  u32 spare;

  data = itfMesCmdData(ctx);
  lowByte = *data - 1;
  highByte = data[1];
  if (highByte == 0xff) {
    highByte = 0;
  }
  else {
    highByte = (highByte - 1) & 0xff;
  }
  tagValue16 = (short)(((u16)highByte << 8) | (lowByte & 0xff));
  if (ctx->layout->commandPending != 0) {
    ctx->layout->commandChanged = 1;
  }
  ctx->layout->waitTag = tagValue;
  ctx->layout->waitFrames = tagValue16;
  if (ctx->layout->waitFrames < 0) {
    ctx->layout->waitFrames = 0;
  }
  gFrFontStateFlags = gFrFontStateFlags | FRFONT_STATE_AUTO_ADVANCE_TIMED;
  return 0;
}
/* Message tag 0x47. */
/* With flag 0x185 set, mark a pending command changed, store the wait tag and decoded frame delay (negative
 * becomes zero), and set FRFONT_STATE_AUTO_ADVANCE_VOICE. Otherwise leave the layout and flags alone. Return 0 in
 * both cases. */
// Provisional name: tag 0x47 is named from its handler body and its slot in gFrFontTagHandlers (0x6a2370, read again by me), the in-game effect (with the auto-advance option on, the page advances when the ...) is read from the body, not seen
// FUN_003AF660
u32 itfMesCmdAutoAdvanceAfterVoice(u32 tagValue,ItfMesCmdCtx* ctx)
{
  u8 lowByte;
  u8 highByte;
  short tagValue16;
  u8 *data;
  s32 resource;

  data = itfMesCmdData(ctx);
  lowByte = *data - 1;
  highByte = data[1];
  if (highByte == 0xff) {
    highByte = 0;
  }
  else {
    highByte = (highByte - 1) & 0xff;
  }
  tagValue16 = (short)(((u16)highByte << 8) | (lowByte & 0xff));

  resource = datGetFlag(FLG_OPT_VOICE_AUTO_ADVANCE);
  if (resource == 0) {
    return 0;
  }
  if (ctx->layout->commandPending != 0) {
    ctx->layout->commandChanged = 1;
  }
  ctx->layout->waitTag = tagValue;
  ctx->layout->waitFrames = tagValue16;
  if (ctx->layout->waitFrames < 0) {
    ctx->layout->waitFrames = 0;
  }
  gFrFontStateFlags |= FRFONT_STATE_AUTO_ADVANCE_VOICE;
  return 0;
}





#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
typedef struct FrFontState {
  u8 pad_00[4];
  int text_position;
  u8 pad_08[0x14];
  u8 newLinePending;
  u8 newPositionPending;
} FrFontState;

extern u8 gFrFontCurrentSlot;
extern u32 gFrFontDrawListUnusedArg;

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */











































/* Region call-cast macros */

/* ---- unity-build parts (docs/tu_split.md) ---- */
#include "../src/_frFont.c"
#include "../src/_frFontEx.c"
