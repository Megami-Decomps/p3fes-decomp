#ifndef ITFMESMANAGER_H
#define ITFMESMANAGER_H

#include "Utils.h"
#include "itfMesFrame.h"
#include "itfMesCmd.h"
#include "itfMesRecords.h"
#include "h_maestro.h"
#include "fmGslCont.h"

typedef struct FrFontLineLayout FrFontLineLayout;

#define BMD_HEADER_MAGIC0 0x3047534d // in little endian: "MSG0"
#define BMD_HEADER_MAGIC1 0x3147534d // in little endian: "MSG1"
#define BMD_ENTRIES_OFFSET 0x20 // offset of BmdHeader.entries

/* One entry of the record table that follows the BMD header. */
typedef struct ItfMesRecordEntry
{
    s32 kind;          // 0x00 0 = text, 1 = choice
    u32 data;          // 0x04 address of the text or choice record
} ItfMesRecordEntry;

// Message record. The relocation table is applied in place by itfMesApplyRelocs.
struct BmdHeader
{
    u8 unkData1[0x04];
    u32 size;          // 0x04 size in bytes
    u32 magic;         // 0x08 See 'BMD_HEADER_MAGIC0' and 'BMD_HEADER_MAGIC1'
    u8 unused0c[0x04];
    s32 relocationOffset; // 0x10
    s32 relocationSize;   // 0x14
    s32 entryCount;       // 0x18
    u8 relocated;         // 0x1c
    u8 pad_1d[0x03];
    ItfMesRecordEntry entries[1]; // 0x20
};

// 0x34 bytes. One slot of the message-handle table; each holds the live object.
typedef struct ItfMesHandleSlot
{
    u32* object;         // 0x00. Object state words
    u8 pad_04[0x30]; // 0x04
} ItfMesHandleSlot;

typedef char ItfMesHandleSlot_size_must_be_0x34[sizeof(ItfMesHandleSlot) == 0x34 ? 1 : -1];

// 0x08 bytes. Head of the text list attached to a message label.
typedef struct ItfMesTextList
{
    u32 pad_00; // 0x00
    s32 width;    // 0x04. Measured text width
} ItfMesTextList;

typedef char ItfMesTextList_size_must_be_0x08[sizeof(ItfMesTextList) == 0x08 ? 1 : -1];

/* Text records start their string table at 0x1c, choice records at 0x20. */
typedef struct ItfMesTextRecord
{
    u8 pad_00[0x18];
    s16 count;         // 0x18
    u16 labelIndex;    // 0x1a
    u8* texts[1];      // 0x1c
} ItfMesTextRecord;

typedef struct ItfMesChoiceRecord
{
    u8 pad_00[0x1a];
    s16 count;         // 0x1a
    u8 pad_1c[0x04];
    u8* texts[1];      // 0x20
} ItfMesChoiceRecord;

/* Title label of a window. */
typedef struct ItfMesLabel
{
    s32 x;             // 0x00
    s32 y;             // 0x04
    FrFontLineLayout* list; // 0x08 font list
    u16 index;         // 0x0c 0xffff = none
    u8 pad_0e[0x02];
} ItfMesLabel;

/* Text row of a window; the state byte drives the script open/close commands. */
typedef struct ItfMesRow
{
    s32 x;             // 0x00
    s32 y;             // 0x04
    BmdHeader* record; // 0x08
    FrFontLineLayout* list; // 0x0c font list
    s8 state;          // 0x10
    u8 endBits;          // 0x11
    u8 fontSlot;          // 0x12 // Provisional name: the argument is called style by the callee and the value is a glyph slot so the name follows the value and not the parameter | runev1 run, still open: other slots
    u8 palette;        // 0x13
    u8 effect;         // 0x14
    u8 revealSpeed;      // 0x15 // Provisional name: the carried value is half the speed because of the shift so it is a speed code and not the speed itself | runev1 run, still open: other values (tags 0x07 / 0x3f)
    s16 lineCount;     // 0x16
    s16 pageIndex;     // 0x18 index of the page (text of the record) being shown: ++ on a confirmed page, the message ends at pageCount
    u16 pageCount;     // 0x1a number of texts (pages) of the record
} ItfMesRow;

/* Button binding of a choice list (script command 40): pressing `button` picks row `choiceRow`. */
typedef struct ItfMesChoiceEntry
{
    s16 button;        // 0x00 pad button number (below 0x10)
    s16 choiceRow;     // 0x02 row of the choice list the button picks
} ItfMesChoiceEntry;

/* Choice list of a window. */
typedef struct ItfMesSelection
{
    s32 x;             // 0x00
    s32 y;             // 0x04
    s32 recordIndex;   // 0x08
    FrFontLineLayout* list; // 0x0c font list
    u32 hiddenMask;    // 0x10
    s16 state;         // 0x14
    s16 cursor;        // 0x16
    s16 selected;      // 0x18 -1 = none
    s16 count;         // 0x1a
    u32 unused1c; // 0x1c. Only itfMesChoiceReset zeroes it and itfMesMeasureCenteredChoiceRows stores the x of the widest row here, nothing reads it
    u32 widestRowWidth;        // 0x20 // Provisional name: only the type 3 cursor path uses it and that path never ran so the role is read from the code alone | runev1 run, still open: the type 3 path
    s16 confirmFade;        // 0x24 // Provisional name: whether it is an alpha (fade level) or only a countdown (no draw reads it)
    s16 bindingCount;  // 0x26
    ItfMesChoiceEntry bindings[15]; // 0x28
    u8 pad_64[0x04];
} ItfMesSelection;

/* Backdrop frames of a window: three task handles and the box geometry. */
typedef struct ItfMesBox
{
    ItfMesFrameTask* frame[3]; // 0x00 0 label frame (kind 7), 1 main window frame (kind by window type), 2 choice frame; itfMesDrawFrames draws [1] and [2] only
    s32 x0;            // 0x0c
    s32 y0;            // 0x10
    s32 x1;            // 0x14
    s32 y1;            // 0x18
    s32 red;           // 0x1c
    s32 green;         // 0x20
    s32 blue;          // 0x24
    s32 alpha;         // 0x28
} ItfMesBox;

typedef struct ItfMesPlacement
{
    u8 drawMask;        // 0x00 // Provisional name: it is a set of two draw flags and not a bool but only two bits are seen so a mask name may claim more than exists | runev1 run, still open: whether both bits are ever set together
    u8 pad_01;
    s16 slideState;    // 0x02
    s16 slideFrame;    // 0x04
    s16 slideOffset;   // 0x06
    u32 pageWaitFrames; // 0x08 frames spent in row phase 4: the held Triangle button advances the page once it is above 4; cleared at every page start
    s16 x;             // 0x0c
    s16 y;             // 0x0e
} ItfMesPlacement;

// 488 bytes. Window object of the message manager.
// Lives at offset 0xd4 within the message-manager record. Both arrays are
// indexed by the same 0..31 slot id: `objects` holds the live object pointer
// for a slot and `allocations` the backing block returned by the allocator.
#define ITF_MES_SLOT_COUNT 32

typedef struct ItfMesAllocationSlots
{
    void* objects[ITF_MES_SLOT_COUNT];
    void* allocations[ITF_MES_SLOT_COUNT];
} ItfMesAllocationSlots;

typedef struct ItfMes
{
    u32 flags;         // 0x000 phase groups: 0x7 row, 0x38 choice, 0x300/0xc00 boxes
    BmdHeader* bmd;    // 0x004
    struct FrFontFileHeader* fontData; // 0x008 font data of the MSG1 record's tail (itfMesObjectSetRecord); the page and choice builders load it into font slot 8
    u32 value;         // 0x00c
    u8 pad_10[0x02];
    s16 type;          // 0x012 window style
    ItfMesLabel label;         // 0x014
    ItfMesRow row;             // 0x024
    ItfMesSelection selection; // 0x040
    ItfMesBox box;             // 0x0a8
    ItfMesAllocationSlots slots; // 0x0d4
    ItfMesPlacement placement; // 0x1d4
    void (*callback)(void);    // 0x1e4
} ItfMes;

/* Slot of a manager entry: a loaded message and the copy shown through it. */
typedef struct ItfMesSlot
{
    ItfMes* mes;       // 0x00
    ItfMes* shown;     // 0x04
} ItfMesSlot;

/* Entry of the manager pool (0x40 entries of 0x34 bytes at 0x959ee0). */
typedef struct ItfMesEntry
{
    FmGslContNode links;      // 0x00. The pool index at 0x08 is the message handle
    ItfMes* object;           // 0x0c
    ItfMes* active;           // 0x10
    ItfMesSlot slot[4];       // 0x14
} ItfMesEntry;

typedef char ItfMesEntrySize[sizeof(ItfMesEntry) == 0x34 ? 1 : -1];

/* Tail of a record: label names, then the font data used by MSG1 records. */
typedef struct ItfMesRecordTail
{
    u32 names;         // 0x00
    s32 unused04;        // 0x04
    struct FrFontFileHeader* font; // 0x08 after itfMesRecordFixup
} ItfMesRecordTail;

/* Manager globals at 0x959ec0; the pool of entries follows the 0x20 byte header. */
typedef struct ItfMesManager
{
    s32 windowCount;   // 0x00
    u32 frameBase;     // 0x04
    u32 flushCount;    // 0x08
    u16 flags;         // 0x0c bit 1: draw pending
    u8 pad_0e[0x02];
    FmGslContPool pool; // 0x10 the entries below are its records
    ItfMesEntry entries[0x40]; // 0x20
} ItfMesManager;

extern ItfMesManager gItfMesManager;
extern MaestroBlobNode* gItfMesWindowSprites; /* the message window sprite pack, loaded by fmGslCont.c */

extern BmdHeader* gBtlMessageBmd;
void itfMesMngChangeWindowType(s32 mesHandleIdx, s32 type, u32 alpha);

u32 itfMesCmdWindowShowMessage(void);
u32 itfMesCmdWindowShowPopup(void);
u32 itfMesCmdWindowShowFramelessMessage(void);
s8 itfMesMngGetRowState(s32 windowIndex);
void itfMesMngSetRowState(s32 windowIndex, u8 state);
u32 itfMesCmdWindowChoose(void);
s16 itfMesMngGetChoiceState(s32 windowIndex);
void itfMesMngSetChoiceState(s32 windowIndex, u16 state);
s16 itfMesMngGetChoiceCursor(s32 windowIndex);
u32 itfMesCmdWindowSetHiddenMask(void);
u32 itfMesCmdWindowOpen(void);
u32 itfMesCmdWindowClose(void);
void itfMesMngCloseWindow(s32 windowIndex);
void itfMesBoxSetType(ItfMesBox* box, s32 type, s32 alpha);
void itfMesLabelReset(ItfMesLabel* label, s32 resetPosition);
void itfMesRowReset(ItfMesRow* row, s32 resetPosition);
void itfMesBoxInit(ItfMesBox* box);
ItfMesSlot* itfMesMngActivateSlot(ItfMesEntry* entry, s32 slotIndex);
ItfMes* itfMesObjectCreate(BmdHeader* bmd);
u32 itfMesRecordCount(BmdHeader* bmd);
void itfMesMngDestroyHandle(s32 mesHandleIdx);
void itfMesCreateChoiceFrameType3(ItfMes* object);
void itfMesCreateChoiceFrameType4(ItfMes* object);
void itfMesMngClearChoice(s32 windowIndex);
void itfMesClearChoice(ItfMes* object);
void itfMesMngSetChoiceHiddenMask(s32 windowIndex, u32 hiddenMask);
void itfMesMngSetChoiceCursor(s32 windowIndex, s32 entryIndex);
void itfMesMngSetRowPosition(s32 windowIndex, s32 x, s32 y);
void itfMesMngSetFlagBits(s32 windowIndex, u32 flags);
void itfMesMngClearFlagBits(s32 windowIndex, u32 flags);
s16 itfMesMngGetChoiceCursorAlt(s32 windowIndex);
u8* itfMesMngGetVariableText(s32 windowIndex, s32 slot);
void itfMesMngSetVariableText(s32 windowIndex, s32 slot, const void* text);
void itfMesMngSetVariableValue(s32 windowIndex, s32 slot, u32 value);
BmdHeader* itfMesObjectSetRecord(ItfMes* mes, BmdHeader* bmd);
void itfMesObjectSetNumber(ItfMes* object, s32 slot, u32 value);
void itfMesChoiceReset(ItfMesSelection* selection);
void itfMesPlacementReset(ItfMesPlacement* placement, s32 keepEnabled);
void itfMesObjectSetString(ItfMes* object, s32 slot, const void* text, s32 length);
void itfMesMngReleaseRowText(s32 windowIndex, s32 releaseLabel);
void itfMesReleaseRowText(ItfMes* object, s32 releaseLabel);
void itfMesMngSetup(void);
void itfMesMngFreeHandle(s32 windowIndex);
void itfMesObjectFree(ItfMes* object);
void itfMesReleaseFrames(ItfMes* object);
void itfMesFreeSlots(ItfMesAllocationSlots* slots);
void itfMesSetInlineLabel(ItfMes* object, const void* text);
void itfMesMngSetVariable(s32 windowIndex, s32 slot, s32 value, u32 format);
u32 itfMesMngBindChoiceButton(s32 windowIndex, s32 button, s32 choiceRow);
u32 itfMesMngMeasureText(s32 windowIndex, s32 recordIndex, s32 textIndex);
u32 itfMesMngGetRecordKind(s32 windowIndex, s32 recordIndex);
void itfMesMngStyleRowText(s32 index, s32 slot, u8 effect, u8 flags, s32 nodeId);
void itfMesMngSetMarkerPosition(s32 windowIndex, u16 x, u16 y);
u16* itfMesFormatDigits(s32 value, u16* out);
s32 itfPnlDialogReset(ItfMesFrameTask* frame);
s32 itfPnlDialogOpenStep(ItfMesFrameTask* frame);
s32 itfPnlDialogCloseStep(ItfMesFrameTask* frame);
s32 itfPnlDialogChoiceReset(ItfMesFrameTask* frame);
s32 itfPnlDialogChoiceOpenStep(ItfMesFrameTask* frame);
s32 itfPnlDialogChoiceCloseStep(ItfMesFrameTask* frame);
s32 itfPnlAssistOpenStep(ItfMesFrameTask* frame);
s32 itfPnlAssistCloseStep(ItfMesFrameTask* frame);
s32 itfPnlPopupReset(ItfMesFrameTask* frame);
s32 itfPnlPopupOpenStep(ItfMesFrameTask* frame);
s32 itfPnlPopupCloseStep(ItfMesFrameTask* frame);
s32 itfPnlRunResetStep(ItfMesFrameTask* frame);
s32 itfPnlRunOpenStep(ItfMesFrameTask* frame);
s32 itfPnlRunCloseStep(ItfMesFrameTask* frame);
s32 itfPnlRunIdleStep(ItfMesFrameTask* frame);
void itfPnlRelease(ItfMesFrameTask* frame);
void itfPnlSetPosition(ItfMesFrameTask* frame, s32 x0, s32 y0, s32 x1, s32 y1, u32 color);
void itfPnlSetPositionOffset(ItfMesFrameTask* frame, s32 dx0, s32 dy0, s32 dx1, s32 dy1, s32 dColor);
void itfPnlSetColor(ItfMesFrameTask* frame, s32 r, s32 g, s32 b, s32 a);
void itfPnlDraw(ItfMesFrameTask* frame, s32 unused);
void itfPnlDispatchDraw(ItfMesFrameTask* frame, s32 mode);
ItfMesFrameTask* itfPnlRegist2(s32 kind, u32 param);
void itfPnlSetAssistSlot(ItfMesFrameTask* frame, s32 assistSlot);
void itfMesMngSetAssistSlot(s32 windowIndex, s32 assistSlot);
void itfMesMngSetFramePosition(s32 windowIndex, s32 x0, s32 y0, u32 color, s32 x1, s32 y1);
void itfMesCreateWindowFrame(ItfMes* object);
void itfPnlSetGeomStrips(ItfMesStrip* strip, s32 x0, s32 y0, s32 x1, s32 y1);
void itfPnlSetGeomQuad(ItfMesFrameQuad* quad, s32 x0, s32 y0, s32 x1, s32 y1);
void itfPnlSetGeomBand(ItfMesFrameBand* band, s32 x0, s32 y0, s32 x1, s32 y1);
void itfPnlSetGeomTextured(ItfMesFrameTextured* body, s32 x0, s32 y0, s32 x1, s32 y1);
void itfPnlSetColorStrips(ItfMesFrameStrips* body, s32 r, s32 g, s32 b, s32 a);
void itfPnlSetColorGradient1(ItfMesFrameGradient1* body, s32 r, s32 g, s32 b, s32 a);
void itfPnlSetColorGradient2(ItfMesFrameGradient2* body, s32 r, s32 g, s32 b, s32 a);
void itfPnlSetColorQuadEdges(ItfMesFrameQuadEdges* body, s32 r, s32 g, s32 b, s32 a);
void itfPnlSetColorQuad(ItfMesFrameQuad* body, s32 r, s32 g, s32 b, s32 a);
void itfPnlSetColorBand(ItfMesFrameBand* body, s32 r, s32 g, s32 b, s32 a);
void itfPnlSetColorTextured(ItfMesFrameTextured* body);
void itfPnlDrawStrips(ItfMesFrameTask* frame, s32 mode);
void itfPnlDrawGradient1(ItfMesFrameTask* frame, s32 mode);
void itfPnlDrawGradient2(ItfMesFrameTask* frame, s32 mode);
void itfPnlDrawQuadEdges(ItfMesFrameTask* frame, s32 mode);
void itfPnlDrawQuad(ItfMesFrameTask* frame, s32 mode);
void itfPnlDrawBand(ItfMesFrameTask* frame, u32 mode);
s32 itfMesCmdSetPalette(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdSetFontSlot(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdSetRevealSpeed(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdSetGlyphEffect(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdInsertVariable(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdEndMessage(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdNoop05(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdNoop08(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdInsertHeroFamilyName(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdInsertHeroGivenName(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdInsertHeroFullName(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdNoop0d(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdNoop0e(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdNewLine(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdHideLabel(u32 arg, ItfMesCmdCtx* ctx);
u32 itfMesCmdEndOrNewLine(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdSetRevealSpeedAndStep(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdPlayVoice(u32 arg, ItfMesCmdCtx* ctx);
u32 itfMesCmdPlayVoiceUnconditional(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdWaitFrames(u32 value, ItfMesCmdCtx* ctx);
u32 itfMesCmdWaitVoiceEnd(u32 value, ItfMesCmdCtx* ctx);
s32 itfMesCmdStoreTwoArguments(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdMarkPendingCommand(u32 pending, ItfMesCmdCtx* ctx);
s32 itfMesCmdPauseFrames(u32 arg, ItfMesCmdCtx* ctx);
u32 itfMesCmdInsertVariableWithIcon(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdInsertVariableHighlighted(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdInsertItemByCategory(u32 value, ItfMesCmdCtx* ctx);
s32 itfMesCmdNoop23(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdNoop2a(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdNoop2b(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdInsertVariableHighlightedAlt(u32 arg, ItfMesCmdCtx* ctx);
s32 itfMesCmdAddSocialLinkExp(u32 arg, ItfMesCmdCtx* ctx);
void itfMesBuildFrameCorners(ItfMesFrameTask* frame);
void itfMesDrawChoiceCursor(ItfMes* object);
void itfMesMeasureCenteredChoiceRows(ItfMes* object);
u32 itfMesDrawWindowSprite(int x, int y, float depth, u8 alpha, int spriteFrame);
s32 itfMesListLineCount(FrFontLineLayout* first, FrFontLineLayout* last);
void itfMesListSetDepthBits(FrFontLineLayout* line, u32 color);
void itfMesListSetAlpha(FrFontLineLayout* line, u32 alpha);
s32 itfMesListWidth(FrFontLineLayout* line);
void itfMesListEnableVisible(FrFontLineLayout* line);
void itfMesClearSlots(ItfMesAllocationSlots* slots);
void itfMesUpdateChoice(ItfMes* object);
void itfMesScrollWindow(ItfMes* object, s32 dy);
u32 itfMesUpdateChoiceInput(ItfMes* object);
FrFontLineLayout* itfMesBuildChoiceList(u8** texts, s32 count, u32 hiddenMask, s32 x, s32 y, u32 color, s32 rowStep, u32 fontSlot);
void itfMesRecordFixup(BmdHeader* bmd);
ItfMesRecordEntry* itfMesRecordEntry(ItfMes* object, s32 index);
ItfMesRecordTail* itfMesRecordTail(BmdHeader* bmd);
u8* itfMesRecordTextAt(ItfMesTextRecord* record, s32 index);
void itfMesApplySlotTable(ItfMesAllocationSlots* slots);
s32 itfMesCountClearBits(s32 count, u32 mask);
u32 itfMesMngRequestMessage(s32 handleIndex, s32 recordIndex, u16 textIndex);

void itfMesMngOpenChoice(s32 windowIndex, u32 recordIndex);

u32 itfMesMngGetFlags(s32 windowIndex);

u32 itfMesMngApplyWindowPreset(u32 windowIndex, int type);

void itfMesListMove(FrFontLineLayout* line, s32 dx, s32 dy);

#endif