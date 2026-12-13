#ifndef BPP_MAIN_H
#define BPP_MAIN_H

#include "Utils.h"
#include "Main/Battle/Panel/bpp_panel.h"

// 0x1690 bytes. One party member record of the party status panel.
typedef struct BppMainEntry
{
    u32 flags;          // 0x000
    u16 pcId;           // 0x004
    u16 pad_0006;        // 0x006
    u8  pad_0008[8];     // 0x008
    s32 lastHp;        // 0x010. HP the panel last showed; bppMainUpdate calls bppPanelSetHp when datGetHp differs, -1 forces a refresh
    s32 lastSp;        // 0x014. SP the panel last showed (bppPanelSetSp)
    s32 lastBadStatus;        // 0x018. Bad-status word the panel last showed (bppPanelSetBadStatus)
    s32 lastCondition;        // 0x01c. Physical condition the panel last showed (bppPanelSetCondition)
    BppPanelWork panel; // 0x020. The rest of the record: BppPanelWork is 0x1670 bytes
} BppMainEntry;         // 0x1690
typedef char BppMainEntry_size_must_be_0x1690[sizeof(BppMainEntry) == 0x1690 ? 1 : -1];

// Work area of the party status panels (gBppMainWork).
typedef struct BppMainWork
{
    u32 flags;                // 0x0000
    u8  pad_0004[0x0c];       // 0x0004
    BppMainEntry entries[4];  // 0x0010
    s32 entryCount;           // 0x5a50
    u32 selectedId;           // 0x5a54. Selected BtlUnit id
    u16 selectedDatId;        // 0x5a58. Selected DatUnit id
    u16 pad_5a5a;             // 0x5a5a
    s32 transition;           // 0x5a5c
    s32 duration;             // 0x5a60
    u8  pad_5a64[0x0c];       // 0x5a64. Pads the area to 0x5a70, the size BpRootWork reserves
} BppMainWork;
typedef char BppMainWork_size_must_be_0x5a70[sizeof(BppMainWork) == 0x5a70 ? 1 : -1];

void bppMainInit(BppMainWork* work);
void bppMainEnable(void);
void bppMainShutdown(void);
void bppMainUpdate(void);
void bppMainDraw(void);
void bppMainCreateEntries(void);
void bppMainRebuildEntries(void);
void bppMainDestroyEntries(void);
BppMainEntry* bppMainGetEntry(u16 pcId);
void bppMainRequestStatusRefresh(u16 pcId);
void bppMainCancelStatusRefresh(u16 pcId);
void bppMainStartDamageFlash(s16 pcId);
void bppMainEnableActionOverlay(u16 pcId);
void bppMainDisableActionOverlay(u16 pcId);
void bppMainHideForCommand(void);
void bppMainShowForCommand(void);
void bppMainHideForAnalyze(void);
void bppMainShowForAnalyze(void);
void bppMainHideForAction(void);
void bppMainShowForAction(void);

/* bpp_main's work: bppMainInit (bpp_main.c) stores it when bp_root.c's init calls it, and the other bpp_main.c functions work on it */
extern BppMainWork* gBppMainWork;                // 007ce2f4

#endif
