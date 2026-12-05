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
    u8 unk_0c[0x04];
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
    u8 reserved04[0x30]; // 0x04
} ItfMesHandleSlot;

typedef char ItfMesHandleSlot_size_must_be_0x34[sizeof(ItfMesHandleSlot) == 0x34 ? 1 : -1];

// 0x08 bytes. Head of the text list attached to a message label.
typedef struct ItfMesTextList
{
    u32 reserved; // 0x00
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
    u8 flags;          // 0x11
    u8 style;          // 0x12
    u8 palette;        // 0x13
    u8 effect;         // 0x14
    u8 intensity;      // 0x15
    s16 lineCount;     // 0x16
    s16 index;         // 0x18 text index inside the record
    u16 count;         // 0x1a
} ItfMesRow;

typedef struct ItfMesChoiceEntry
{
    s16 type;
    s16 value;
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
    u32 unk_1c;        // 0x1c
    u32 unk_20;        // 0x20
    s16 unk_24;        // 0x24
    s16 bindingCount;  // 0x26
    ItfMesChoiceEntry bindings[15]; // 0x28
    u8 pad_64[0x04];
} ItfMesSelection;

/* Backdrop frames of a window: three task handles and the box geometry. */
typedef struct ItfMesBox
{
    ItfMesFrameTask* frame[3]; // 0x00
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
    u8 enabled;        // 0x00
    u8 pad_01;
    s16 slideState;    // 0x02
    s16 slideFrame;    // 0x04
    s16 slideOffset;   // 0x06
    u32 unk_08;        // 0x08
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
    u32 font;          // 0x008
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
    struct ItfMesEntry* prev; // 0x00
    struct ItfMesEntry* next; // 0x04
    s32 handle;               // 0x08
    ItfMes* object;           // 0x0c
    ItfMes* active;           // 0x10
    ItfMesSlot slot[4];       // 0x14
} ItfMesEntry;

/* Tail of a record: label names, then the font data used by MSG1 records. */
typedef struct ItfMesRecordTail
{
    u32 names;         // 0x00
    s32 unk_04;        // 0x04
    u32 font;          // 0x08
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
void itfMesMngChangeWindowType(s32 mesHandleIdx, s32 type, u32 param_3);

u32 FUN_003a2150(void);
u32 FUN_003a2260(void);
u32 FUN_003a2440(void);
s8 FUN_003a2580(s32 index);
void FUN_003a25f0(s32 index, u8 state);
u32 FUN_003a2660(void);
s16 FUN_003a2750(s32 index);
void FUN_003a27c0(s32 index, u16 state);
s16 FUN_003a2830(s32 index);
u32 itfMesCmdWindowSetHandle(void);
u32 FUN_003a2900(void);
u32 FUN_003a2970(void);
void FUN_003a2a30(s32 index);
void FUN_003a6ca0(ItfMesBox* box, s32 type, s32 alpha);
void FUN_003a6900(ItfMesLabel* label, s32 resetPosition);
void FUN_003a6930(ItfMesRow* row, s32 resetPosition);
void FUN_003a69d0(ItfMesBox* box);
ItfMesSlot* FUN_003a2c90(ItfMesEntry* entry, s32 slotIndex);
ItfMes* FUN_003a2ef0(BmdHeader* bmd);
u32 FUN_003a3010(BmdHeader* bmd);
void itfMesMngDestroyHandle(s32 mesHandleIdx);
void FUN_003a3530(ItfMes* object);
void FUN_003a3680(ItfMes* object);
void FUN_003a3ab0(s32 index);
void FUN_003a3b00(ItfMes* object);
void itfMesMng003a3ba0(s32 mesHandleIdx, u32 hiddenMask);
void FUN_003a3c10(s32 index, s32 entryIndex);
void FUN_003a3ce0(s32 index, s32 x, s32 y);
void itfMesMng003a3e10(s32 mesHandleIdx, u32 flags);
void itfMesMng003a3e90(s32 mesHandleIdx, u32 flags);
s16 itfMesMng003a3f20(s32 mesHandleIdx);
u8* FUN_003a3f90(s32 index, s32 slot);
void FUN_003a4220(s32 index, s32 slot, const void* text);
void FUN_003a4270(s32 index, s32 slot, u32 value);
BmdHeader* FUN_003a42c0(ItfMes* mes, BmdHeader* bmd);
void FUN_003a5ea0(ItfMes* object, s32 slot, u32 value);
void FUN_003a6980(ItfMesSelection* selection);
void FUN_003a6a40(ItfMesPlacement* placement, s32 keepEnabled);
void FUN_003a5ca0(ItfMes* object, s32 slot, const void* text, s32 length);
void FUN_003a3420(s32 index, s32 clearLabel);
void FUN_003a3470(ItfMes* object, s32 clearLabel);
void FUN_003a4ce0(void);
void FUN_003a4dd0(s32 handleIndex);
void FUN_003a4ef0(ItfMes* object);
void FUN_003a6b00(ItfMes* object);
void FUN_003a6b90(ItfMesAllocationSlots* slots);
void FUN_003a6060(ItfMes* object, const void* text);
void FUN_003a4010(s32 index, s32 slot, s32 value, u32 format);
u32 FUN_003a4a70(s32 index, s32 button, s32 entryIndex);
u32 FUN_003a4b90(s32 index, s32 recordIndex, s32 textIndex);
u32 FUN_003a5120(s32 index, s32 recordIndex);
void FUN_003a5210(s32 index, s32 slot, u8 effect, u8 flags, s32 nodeId);
void FUN_003a6a80(s32 index, u16 x, u16 y);
u16* FUN_003a6c10(s32 value, u16* out);
s32 FUN_003a9140(ItfMesFrameTask* frame);
s32 FUN_003a9170(ItfMesFrameTask* frame);
s32 FUN_003a9230(ItfMesFrameTask* frame);
s32 FUN_003a92a0(ItfMesFrameTask* frame);
s32 FUN_003a92d0(ItfMesFrameTask* frame);
s32 FUN_003a93a0(ItfMesFrameTask* frame);
s32 FUN_003a9400(ItfMesFrameTask* frame);
s32 FUN_003a9470(ItfMesFrameTask* frame);
s32 FUN_003a94e0(ItfMesFrameTask* frame);
s32 FUN_003a9510(ItfMesFrameTask* frame);
s32 FUN_003a9580(ItfMesFrameTask* frame);
s32 FUN_003a95f0(ItfMesFrameTask* frame);
s32 FUN_003a9630(ItfMesFrameTask* frame);
s32 FUN_003a9670(ItfMesFrameTask* frame);
s32 FUN_003a96b0(ItfMesFrameTask* frame);
void itfPnlRelease(ItfMesFrameTask* frame);
void itfPnlSetPosition(ItfMesFrameTask* frame, s32 x0, s32 y0, s32 x1, s32 y1, u32 color);
void itfPnlSetPositionOffset(ItfMesFrameTask* frame, s32 dx0, s32 dy0, s32 dx1, s32 dy1, s32 dColor);
void itfPnlSetColor(ItfMesFrameTask* frame, s32 x0, s32 y0, s32 x1, s32 y1);
void FUN_003a9080(ItfMesFrameTask* frame, s32 unused);
void FUN_003a90c0(ItfMesFrameTask* frame, s32 arg);
ItfMesFrameTask* itfPnlRegist2(s32 kind, u32 param);
void FUN_003ab2a0(ItfMesFrameTask* frame, s32 slide);
void FUN_003a8600(s32 index, s32 slide);
void FUN_003a8650(s32 index, s32 x0, s32 y0, u32 color, s32 x1, s32 y1);
void FUN_003a6520(ItfMes* object);
void FUN_003a96f0(ItfMesStrip* strip, s32 x0, s32 y0, s32 x1, s32 y1);
void FUN_003a9ac0(ItfMesFrameQuad* quad, s32 x0, s32 y0, s32 x1, s32 y1);
void FUN_003a9af0(ItfMesFrameBand* band, s32 x0, s32 y0, s32 x1, s32 y1);
void FUN_003a9b80(ItfMesFrameTextured* body, s32 x0, s32 y0, s32 x1, s32 y1);
void FUN_003a9c00(ItfMesFrameStrips* body, s32 r, s32 g, s32 b, s32 a);
void FUN_003a9c30(ItfMesFrameGradient1* body, s32 r, s32 g, s32 b, s32 a);
void FUN_003a9c90(ItfMesFrameGradient2* body, s32 r, s32 g, s32 b, s32 a);
void FUN_003a9cf0(ItfMesFrameQuadEdges* body, s32 r, s32 g, s32 b, s32 a);
void FUN_003a9d90(ItfMesFrameQuad* body, s32 r, s32 g, s32 b, s32 a);
void FUN_003a9db0(ItfMesFrameBand* body, s32 r, s32 g, s32 b, s32 a);
void FUN_003a9de0(ItfMesFrameTextured* body);
void FUN_003a9e20(ItfMesFrameTask* frame, s32 mode);
void FUN_003a9ed0(ItfMesFrameTask* frame, s32 mode);
void FUN_003aa000(ItfMesFrameTask* frame, s32 mode);
void FUN_003aa130(ItfMesFrameTask* frame, s32 mode);
void FUN_003aa280(ItfMesFrameTask* frame, s32 mode);
void FUN_003aa2d0(ItfMesFrameTask* frame, u32 mode);
s32 FUN_003ac5a0(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac6f0(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac750(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac7c0(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac600(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac6c0(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac6e0(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac7b0(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac820(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac890(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ac900(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003aca30(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003aca40(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003aca50(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003aca90(u32 arg, ItfMesCmdCtx* ctx);
u32 FUN_003acab0(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003acb10(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003acda0(u32 arg, ItfMesCmdCtx* ctx);
u32 FUN_003acf80(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ad130(u32 value, ItfMesCmdCtx* ctx);
u32 FUN_003ad1b0(u32 value, ItfMesCmdCtx* ctx);
s32 FUN_003ad2a0(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ad360(u32 pending, ItfMesCmdCtx* ctx);
s32 FUN_003ad380(u32 arg, ItfMesCmdCtx* ctx);
u32 FUN_003ad640(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ad860(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003adb00(u32 value, ItfMesCmdCtx* ctx);
s32 FUN_003ade60(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ae140(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ae150(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003ad930(u32 arg, ItfMesCmdCtx* ctx);
s32 FUN_003adf70(u32 arg, ItfMesCmdCtx* ctx);
void FUN_003a8590(ItfMesFrameTask* frame);
void FUN_003a8170(ItfMes* object);
void FUN_003a8260(ItfMes* object);
u32 FUN_003a8710(int x, int y, float depth, u8 alpha, int frame);
s32 FUN_003a62e0(FrFontLineLayout* first, FrFontLineLayout* last);
void thunk_FUN_003a6360(FrFontLineLayout* line, u32 color);
void itfMesListSetAlpha(FrFontLineLayout* line, u32 alpha);
s32 itfMesListWidth(FrFontLineLayout* line);
void itfMesListEnableVisible(FrFontLineLayout* line);
void itfMesClearSlots(ItfMesAllocationSlots* slots);
void FUN_003a7490(ItfMes* object);
void FUN_003a7940(ItfMes* object, s32 dy);
u32 FUN_003a7a40(ItfMes* object);
FrFontLineLayout* FUN_003a6140(u8** texts, s32 count, u32 skipMask, s32 x, s32 y, u32 color, s32 step, u32 style);
void FUN_003a5030(BmdHeader* bmd);
ItfMesRecordEntry* itfMesRecordEntry(ItfMes* object, s32 index);
ItfMesRecordTail* itfMesRecordTail(BmdHeader* bmd);
u8* itfMesRecordTextAt(ItfMesTextRecord* record, s32 index);
void itfMesApplySlotTable(ItfMesAllocationSlots* slots);
s32 itfMesCountClearBits(s32 count, u32 mask);
u32 itfMesMngRequestMessage(s32 handleIndex, s32 recordIndex, u16 textIndex);

void FUN_003a37c0(s32 handle, u32 choiceIndex);

u32 itfMesMng003a3da0(s32 mesHandleIdx);

u32 FUN_003a4360(u32 index, int type);

void thunk_FUN_003a6334(FrFontLineLayout* line, s32 dx, s32 dy);

#endif