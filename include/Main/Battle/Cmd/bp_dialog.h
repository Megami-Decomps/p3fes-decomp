#ifndef BP_DIALOG_H
#define BP_DIALOG_H

#include "Utils.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "fr_font_internal.h"

// 0x530 bytes
typedef struct BpDialogWork
{
    u32 flags;                    // 0x000
    FrFontLineLayout* titleNode;  // 0x004
    FrFontLineLayout* yesNode;    // 0x008
    FrFontLineLayout* noNode;     // 0x00c
    u32 selection;                // 0x010
    s32 fadeInTimer;              // 0x014
    s32 fadeOutTimer;             // 0x018
    u32 pad_001c;                   // 0x01c
    BcmPanelSlot bgSlots[3];      // 0x020
    s32 bgLeftFrameId;            // 0x320
    s32 bgRightFrameId;           // 0x324
    s32 layoutMode;               // 0x328
    u32 pad_032c;                  // 0x32c
    BcmPanelSlot btnSlots[2];     // 0x330
} BpDialogWork;

typedef char BpDialogWork_size_must_be_0x530[sizeof(BpDialogWork) == 0x530 ? 1 : -1];

/* The battle panel dialog's work: bpDialogInit (sfl_count.c) stores it, bp_dialog.c's functions work on it. */
extern BpDialogWork* gBpDialogWork;         // 007ce368

void bpDialogShutdown(void);
void bpDialogOpen(u32 titleId, u32 yesId, u32 noId);
void bpDialogClose(void);
u32 bpDialogIsAnswered(void);
u32 bpDialogGetSelection(void);
void bpDialogUpdate(void);
void bpDialogDraw(void);
void bpDialogReleaseTexts(void);
void bpDialogSetLinePosition(FrFontLineLayout* node, f32 x, f32 y);
void bpDialogSetLineCenter(f32 x, f32 y, FrFontLineLayout* node);
s32 bpDialogCountTitleRows(FrFontLineLayout* node);

#endif
