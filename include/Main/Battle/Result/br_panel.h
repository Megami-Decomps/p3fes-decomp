#ifndef BR_PANEL_H
#define BR_PANEL_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "fr_font_internal.h"


// 0x100 bytes. One 2D render record handed to the panel helpers.
typedef struct BrPanelSlot
{
    RwIm2DVertex vertices[4];
} BrPanelSlot;

// 0x14 bytes. Frame info of an atlas entry (bpTexGetFrame result).
typedef struct BrPanelFrame
{
    u32 unk_00; // 0x00
    u32 unk_04; // 0x04
    u32 unk_08; // 0x08
    s32 width;  // 0x0c
    s32 height; // 0x10
} BrPanelFrame;

// 0x510 bytes. One result-row record: a header and five render records.
typedef struct BrPanelResultEntry
{
    s32 type;             // 0x000
    u32 id;               // 0x004. Character id in the low half
    s32 value;            // 0x008
    FrFontLineLayout* fontHandle; // 0x00c
    BrPanelSlot slots[5]; // 0x010
} BrPanelResultEntry;

// 0x2670 bytes. Work area of the battle result panel.
typedef struct BrPanelResultWork
{
    u32 flags;                     // 0x0000
    u8  unk_0004[0x0c];            // 0x0004
    BrPanelSlot slots[3];          // 0x0010
    FrFontLineLayout* panelHandle; // 0x0310
    u8  unk_0314[0x0c];            // 0x0314
    BrPanelSlot levelGlyphs[2];    // 0x0320
    BrPanelSlot valueGlyphs[7];    // 0x0520
    BrPanelSlot labelSlot;         // 0x0c20
    BrPanelSlot iconSlot;          // 0x0d20
    BrPanelResultEntry entries[3]; // 0x0e20
    s32 entryCount;                // 0x1d50
    u8  unk_1d54[0x0c];            // 0x1d54
    BrPanelSlot counterSlot;       // 0x1d60
    BrPanelSlot slot1e60;          // 0x1e60
    BrPanelSlot slot1f60;          // 0x1f60
    BrPanelSlot slot2060;          // 0x2060
    BrPanelSlot slot2160;          // 0x2160
    BrPanelSlot wipeSlots[4];      // 0x2260. Quad slots of the diagonal wipe
    s32 level;                     // 0x2660
    s32 value;                     // 0x2664
    s32 slideFrame;                // 0x2668. Frames since the panel started sliding in or out
    u32 slideMode;                 // 0x266c. 1 slides the panel in, 2 slides it out
} BrPanelResultWork;                     // 0x2670

void brPanelInit(BrPanelResultWork* work);
void brPanelShutdown(void);
void brPanelSetRewards(u32* params);
void brPanelUpdate(void);
void brPanelDraw(void);
void brPanelSetNumber(BrPanelSlot* glyphs, s32 capacity, s32 value, s32 style);
void brPanelLayoutNumber(BrPanelSlot* glyphs, s32 capacity, s32 value, s32 style, const float* origin);
void brPanelStartSlideIn(void);
void brPanelStartSlideOut(void);
u32 brPanelIsSliding(void);
void brPanelUpdateLayout(void);

/* br_panel's work: br_res.c's init stores it, br_panel.c's functions work on it */
extern BrPanelResultWork* gBrPanelWork;                // 007ce310

#endif