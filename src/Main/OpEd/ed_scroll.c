#include "Utils.h"
#include "Kosaka/k_assert.h"
#include "Main/OpEd/op_fade_mid.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/OpEd/ed_scrollTwinTypes.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/g_data.h"
#include "Main/OpEd/ed_scroll.h"
#include "Main/OpEd/ed_res.h"
#include "frFontIds.h"

/* The command bytes of the credits stream (edScrollUpdate reads them, the stream offset helper skips them: one byte each, two for BLANK_LINES). */
typedef enum EdScrollCommand
{
    EDSCROLL_CMD_END         = 0, /* edScrollUpdate: sets flag 2 (stream finished) */
    EDSCROLL_CMD_TEXT        = 1, /* 'regist string': a text line (record + glyph layout, 24 px) */
    EDSCROLL_CMD_CAPTION     = 2, /* 'caption': the next line uses the caption style (centred, style 7) */
    EDSCROLL_CMD_BLANK_LINES = 3, /* 'empty line': skips the next byte (count) x 24 px */
    EDSCROLL_CMD_HALF_LINE   = 4 /* a 12 px gap (prints the 'line 0' debug string) */
} EdScrollCommand;

/* EdScrollListWork::flags. */
#define EDSCROLL_FLAG_RUNNING    0x1      /* edScrollStart sets, the end of the final fade clears; edScrollIsRunning */
#define EDSCROLL_FLAG_STREAM_END 0x2      /* set when command 0 is read */
#define EDSCROLL_FLAG_FINAL_LINE 0x4      /* set when the last text line is registered: starts the deceleration */

/* Work area of the ending scroll list (gEdScrollWork). */
typedef struct EdScrollListWork
{
    u32 flags;                  // 0x0000
    EdScrollRecord records[32]; // 0x0004
    s32 phaseFrame;             // 0x1204
    u32 textIndex;              // 0x1208
    u32 streamOffset;           // 0x120c. Read position in the credits command stream
    u8  pad_1210[0x0c];         // 0x1210
    f32 height;                 // 0x121c
    EdScrollRecord* active;     // 0x1220
    s32 state;                  // 0x1224
    f32 currentHeight;          // 0x1228
    u8  color[4];               // 0x122c
} EdScrollListWork;             // 0x1230

/* GP-owned work records are shared with the adjacent opening/ending TU. */
#define sOpTailG (*(u32 **)(uintptr_t)0x007ce3e8)
#define OP_F80BC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cadac)
#define OP_F80D8 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cadc8)
#define OP_F81F8 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007caee8)
#define OP_F82BC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafac)
#define OP_F82C0 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafb0)
#define OP_F82C4 (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafb4)
// Provisional name: the hold reading comes from phaseEnd in one function and no run played the end of the staff roll to show the pause
extern volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ s32 gEdScrollFinalHoldFrames;
extern u8 sLine0Fmt[1];
#define OP_F82FC (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cafec)
#define OP_F839C (*(volatile /* Removing this file's qualifier batch loses 2 MATCH(es) and worsens 0 other function(s) - measured W170. */ float*)(uintptr_t)0x007cb08c)

extern s32 func_00524388(const char* text);
extern void strncpy(char* dst, const char* src, s32 size);
extern void printf(const void* text, ...);
#include "h_cdvd.h"
#include "frFont.h"
























// FUN_00279bf0
void edScrollShutdown(void)
{
    s32 i;
    u32* work;

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = gEdScrollWork;
    for (i = 0; i < 0x20; i++) {
        u32* record = work + i * 0x24 + 1;
        if ((~record[0] & 1) == 0) {
            edScrollFreeRecord(record);
        }
    }
    gEdScrollWork = NULL;
}

// FUN_00279c90
void edScrollStart(void)
{
    u32* work;

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = gEdScrollWork;
    work[0x484] = 0;
    work[0x485] = 0;
    work[0x486] = 0x43e00000;
    work[0x487] = 0x43e00000;
    work[0x481] = 0;
    work[0x482] = 0;
    work[0x483] = 0;
    edScrollUpdateRecords();
    work[0] |= 1;
    work[0x489] = 0;
}

// FUN_00279d10
u32 edScrollIsRunning(void)
{
    K_ASSERT(gEdScrollWork != NULL, 0x58);
    return gEdScrollWork[0] & 1;
}

/* Per-frame staff roll: reads the credits stream (text / caption / blank lines / half line), registers new lines
 * below the screen, scrolls all records up by the frame's drift, frees those that left, and decelerates and fades
 * the final line when it is registered. */
// FUN_00279d60
void edScrollUpdate(void)
{
    EdScrollListWork* work;
    EdScrollRecord* entry;
    EdScrollRecord* record;
    u32 text;
    const u32* stream;
    u32 frame;
    s32 i;
    s32 segmentFrames;
    s32 phaseEnd;
    s32 parse;
    s32 align;
    u32 type;
    f32 step;
    f32 drift;
    f32 height;
    f32 fade;

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = (EdScrollListWork*)gEdScrollWork;
    if ((~work->flags & EDSCROLL_FLAG_RUNNING) == 0) {
        if ((work->flags & EDSCROLL_FLAG_FINAL_LINE) != 0) {
            work->currentHeight = work->active->y;
            work->phaseFrame = 0;
            work->state = 1;
            work->flags &= ~EDSCROLL_FLAG_FINAL_LINE;
            kwlnSetClearColor(0, 0, 0, 0xff);
        }
        if (datGetScenarioMode() == 0) {
            gEdScrollFinalHoldFrames = 0x1e;
        } else {
            gEdScrollFinalHoldFrames = 0x3c;
        }
        switch (work->state) {
        case 0:
            if (datGetScenarioMode() == 0) {
                drift = 2.1f;
            } else {
                drift = 1.9864641f;
            }
            break;
        case 1:
            if (datGetScenarioMode() == 0) {
                step = 4.4099994f / ((work->currentHeight - 208.0f) * 2.0f);
                segmentFrames = (s32)(2.1f / step);
            } else {
                step = 3.9460397f / ((work->currentHeight - 208.0f) * 2.0f);
                segmentFrames = (s32)(1.9864641f / step);
            }
            frame = work->phaseFrame;
            if ((s32)frame < segmentFrames) {
                work->phaseFrame = frame + 1;
                if (datGetScenarioMode() == 0) {
                    f32 elapsed = (f32)work->phaseFrame;
                    drift = 2.1f - step * elapsed;
                    work->active->y = work->currentHeight -
                        (2.1f * elapsed - (step * 0.5f) * elapsed * elapsed);
                } else {
                    f32 elapsed = (f32)work->phaseFrame;
                    drift = 1.9864641f - step * elapsed;
                    work->active->y = work->currentHeight -
                        (1.9864641f * elapsed - (step * 0.5f) * elapsed * elapsed);
                }
            } else {
                phaseEnd = segmentFrames + gEdScrollFinalHoldFrames;
                if ((s32)frame < phaseEnd) {
                    work->phaseFrame = frame + 1;
                    drift = 0.0f;
                    work->active->y = 208.0f;
                } else if ((s32)frame < phaseEnd + 0x2d) {
                    work->phaseFrame = frame + 1;
                    fade = ((f32)(segmentFrames + gEdScrollFinalHoldFrames + 0x2d -
                                  (s32)(frame + 1)) *
                            255.0f) /
                           45.0f;
                    work->color[3] = (u8)fade;
                    drift = 0.0f;
                    work->active->y = 208.0f;
                } else {
                    drift = 0.0f;
                    work->active->y = 208.0f;
                    work->flags &= ~EDSCROLL_FLAG_RUNNING;
                }
            }
            break;
        default:
            break;
        }
        stream = edResGetStream();
        if ((~work->flags & EDSCROLL_FLAG_STREAM_END) != 0) {
            height = work->height - drift;
            parse = 1;
            align = 0;
            while ((!(height < 448.0f)) == 0 && parse != 0) {
                type = edScrollPeekCommand();
                switch (type) {
                case EDSCROLL_CMD_END:
                    work->flags |= EDSCROLL_FLAG_STREAM_END;
                    parse = 0;
                    work->height += drift;
                    break;
                case EDSCROLL_CMD_TEXT:
                {
                    entry = (EdScrollRecord*)edScrollAllocRecord();
                    align = align != 0;
                    text = brpParamGetEntry(stream, work->textIndex);
                    edScrollBuildRecord((u32*)entry, (char*)(uintptr_t)text, align);
                    frame = work->textIndex;
                    work->textIndex = frame + 1;
                    if (frame + 1 == brpParamReadWord1(stream)) {
                        work->active = entry;
                        work->flags |= EDSCROLL_FLAG_FINAL_LINE;
                    }
                    entry->y = work->height;
                    work->height += 24.0f;
                    align = 0;
                    printf("regist string\n");
                    break;
                }
                case EDSCROLL_CMD_CAPTION:
                    align = 1;
                    printf("caption\n");
                    break;
                case EDSCROLL_CMD_BLANK_LINES:
                    work->height =
                        (f32)edScrollPeekCommandArg() * 24.0f +
                        work->height + 0.0f;
                    printf("empty line\n");
                    break;
                case EDSCROLL_CMD_HALF_LINE:
                    work->height += 12.0f;
                    printf(sLine0Fmt);
                    break;
                default:
                    break;
                }
                edScrollAdvanceStream();
                height = work->height - drift;
            }
        }
        for (i = 0; i < 0x20; i++) {
            record = &work->records[i];
            if ((~record->flags & 1) == 0) {
                if ((record->y - drift) + 24.0f < 0.0f) {
                    edScrollFreeRecord((u32*)record);
                }
                record->y -= drift;
            }
        }
        work->height -= drift;
        edScrollUpdateRecords();
    }
}

// FUN_0027a3b0
void edScrollDraw(void)
{
    s32 i;
    s32 j;
    EdScrollListWork* work;

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = (EdScrollListWork*)gEdScrollWork;
    if ((~work->flags & EDSCROLL_FLAG_RUNNING) != 0) {
        return;
    }
    for (i = 0; i < 0x20; i++) {
        EdScrollRecord* record = &work->records[i];
        if ((~record->flags & 1) == 0) {
            for (j = 0; j < (s32)record->count; j++) {
                EdScrollGlyph* glyph = &record->glyphs[j];
                frFontDrawListEx(glyph->handle, 1, 0);
            }
        }
    }
}

// FUN_0027a4a0
u32* edScrollAllocRecord(void)
{
    s32 i;
    u32* work;
    u32* record;

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = gEdScrollWork;
    for (i = 0; i < 0x20; i++) {
        record = work + i * 0x24 + 1;
        if ((record[0] & 1) == 0) {
            break;
        }
    }
    K_ASSERT(i < 0x20, 0x197);
    record[0] |= 1;
    return record;
}

// FUN_0027a560
void edScrollFreeRecord(u32* record)
{
    EdScrollRecord* entry = (EdScrollRecord*)record;
    s32 i;

    for (i = 0; i < (s32)entry->count; i++) {
        EdScrollGlyph* glyph = &entry->glyphs[i];
        frFontListReleaseWhenFaded(glyph->handle);
    }
    entry->flags &= ~1u;
}

// FUN_0027a5d0
void edScrollUpdateRecords(void)
{
    EdScrollListWork* work;
    EdScrollRecord* record;
    s32 i;
    f32 pos[2];

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = (EdScrollListWork*)gEdScrollWork;
    for (i = 0; i < 0x20; i++) {
        record = &work->records[i];
        if ((~record->flags & 1) == 0) {
            pos[0] = 57.0f;
            pos[1] = record->y;
            edScrollMoveRecord((u32*)record, pos);
            edScrollSetRecordColor((u32*)record, work->color);
        }
    }
}
/* Builds a credits record from a text line: splits it into words (space = 10 px, tab = 40 px) and creates one font
 * line handle per word (style 6 normal, 7 caption) with its x offset. */
// FUN_0027a6a0
void edScrollBuildRecord(u32* recordWork, char* text, s32 isCaption)
{
    EdScrollRecord* record;
    EdScrollGlyph* glyph;
    char* cursor;
    s32 length;
    char* start;
    s32 count;
    s32 tokenLength;
    f32 width;
    s32 i;
    s32 inToken;
    char style;
    s32 mode;
    char token[256];

    record = (EdScrollRecord*)recordWork;
    cursor = text;
    start = text;
    length = func_00524388(text);
    count = 0;
    frFontSetFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontClearFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    inToken = 0;
    width = 0.0f;
    for (i = 0; i < length + 1; i++, cursor++) {
        char c = *cursor;
        switch (c) {
        case ' ':
        case '\0':
        case '\t':
            if (inToken != 0) {
                tokenLength = (s32)(cursor - start);
                strncpy(token, start, tokenLength);
                token[tokenLength] = 0;
                switch (isCaption) {
                case 0:
                    style = 6;
                    mode = 0;
                    break;
                case 1:
                    style = 7;
                    mode = 1;
                    break;
                default:
                    break;
                }
                {
                    FrFontLineLayout* handle = frFontCreateTextList(token, style, (s8)mode, 0, 0);
                    frFontSetListDepth(handle, 0.0f);
                    frFontSetListColor(handle, 0xffffffff);
                    glyph = &record->glyphs[count];
                    glyph->handle = handle;
                    glyph->x = width;
                    count++;
                    start += tokenLength;
                    width += (f32)frFontNodeWidth(handle);
                    inToken = 0;
                }
            }
            break;
        default:
            inToken = 1;
            break;
        }
        c = *cursor;
        switch (c) {
        case '\0':
            break;
        case ' ':
            width += 10.0f;
            break;
        case '\t':
            width += 40.0f;
            break;
        default:
            break;
        }
        switch (c) {
        case '\0':
            break;
        case ' ':
            start++;
            break;
        case '\t':
            start++;
            break;
        default:
            break;
        }
    }
    frFontClearFlagBits(FRFONT_GLYPH_PROPORTIONAL);
    frFontSetFlagBits(FRFONT_GLYPH_FIXED_PITCH);
    record->count = count;
}

// FUN_0027a930
void edScrollMoveRecord(u32* work, const f32* pos)
{
    EdScrollRecord* record = (EdScrollRecord*)work;
    s32 i;

    for (i = 0; i < (s32)record->count; i++) {
        EdScrollGlyph* glyph = &record->glyphs[i];
        frFontSetLinePosition(glyph->handle, (s32)((pos[0] + glyph->x) * 16.0f),
                      (s32)(pos[1] * 8.0f));
        frFontSetListDepth(glyph->handle, 0.0f);
    }
}

// FUN_0027AA00
void edScrollSetRecordColor(u32* work, const u8* color)
{
    s32 i;
    u32 packed;

    packed = (u32)color[0] << 24 | (u32)color[1] << 16 |
             (u32)color[2] << 8 | (u32)color[3];
    for (i = 0; i < (s32)((EdScrollRecord *)work)->count; i++) {
        frFontSetListColor(((EdScrollRecord *)work)->glyphs[i].handle, packed);
    }
}

// FUN_0027aaa0
u32 edScrollPeekCommand(void)
{
    EdScrollListWork* work;
    const u32* stream;
    u32 base;

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = (EdScrollListWork*)gEdScrollWork;
    stream = edResGetStream();
    base = brpParamReadWord4(stream);
    return *(u8*)(uintptr_t)(base + work->streamOffset);
}

// FUN_0027ab10
s32 edScrollPeekCommandArg(void)
{
    EdScrollListWork* work;
    const u32* stream;
    u32 base;

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = (EdScrollListWork*)gEdScrollWork;
    stream = edResGetStream();
    base = brpParamReadWord4(stream);
    return *(u8*)(uintptr_t)(work->streamOffset + base + 1);
}

/* Advances the credits stream offset past the current command (1 byte, 2 for the blank-lines command). */
// FUN_0027ab80
void edScrollAdvanceStream(void)
{
    EdScrollListWork* work;
    const u32* stream;
    u32 base;
    s32 offset;
    u8 command;

    K_ASSERT(gEdScrollWork != NULL, 0x58);
    work = (EdScrollListWork*)gEdScrollWork;
    stream = edResGetStream();
    base = brpParamReadWord4(stream);
    offset = work->streamOffset;
    command = *(u8*)(uintptr_t)(base + offset);
    switch (command) {
    case 0:
        break;
    case 1:
        work->streamOffset = offset + 1;
        break;
    case EDSCROLL_CMD_CAPTION:
        work->streamOffset = offset + 1;
        break;
    case EDSCROLL_CMD_BLANK_LINES:
        work->streamOffset = offset + 2;
        break;
    case EDSCROLL_CMD_HALF_LINE:
        work->streamOffset = offset + 1;
        break;
    }
}




















