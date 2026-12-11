#ifndef BP_RUSH_H
#define BP_RUSH_H

#include "Utils.h"
#include "Main/Battle/Panel/bp_panelWork.h"

/*
 * Layout recovered from every observed BpRush work-buffer access in the source
 * tree. The render-quad payloads are opaque to this module, so their storage is
 * retained explicitly. The three counters at 0x810-0x818 are signed: the update
 * compares them as ints and the draw converts them to float.
 */

typedef struct BpRushWork
{
    u32 flags;                         // 0x000
    u8 pad_0x004[0x0c];
    BcmPanelSlot mainQuad;             // 0x010
    BcmPanelSlot spinnerQuads[7];      // 0x110
    s32 mainVisibility;                // 0x810
    s32 spinnerVisibility;             // 0x814
    s32 spinFrame;                     // 0x818
    u8 pad_081c[4];                     // 0x81c. Pads the area to the 0x820 BpRootWork reserves
} BpRushWork;

typedef char BpRushWork_size_must_be_0x820[
    sizeof(BpRushWork) == 0x820 ? 1 : -1];

/* The rush indicator: bpRushInit (bp_dialog.c) installs it, bp_rush.c works on it */
extern BpRushWork* gBpRushWork; // 007ce36c
void bpRushInit(BpRushWork* work);
void bpRushShutdown(void);

void bpRushRequestHide(void);
void bpRushClearHideRequest(void);
void bpRushRequestSecondaryHide(void);
void bpRushClearSecondaryHideRequest(void);
void bpRushShowSpinner(void);
void bpRushHideSpinner(void);
void bpRushUpdate(void);
void bpRushDraw(void);
void bpRushUpdateGeometry(void);

#endif
