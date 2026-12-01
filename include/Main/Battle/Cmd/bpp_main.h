#ifndef BPP_MAIN_H
#define BPP_MAIN_H

#include "Utils.h"
#include "Main/Battle/Panel/bpp_panel.h"

// 0x1690 bytes. One party member record of the battle-order panel.
typedef struct BppMainEntry
{
    u32 flags;          // 0x000
    u16 pcId;           // 0x004
    u16 unk_006;        // 0x006
    u8  unk_008[8];     // 0x008
    s32 value10;        // 0x010
    s32 value14;        // 0x014
    s32 value18;        // 0x018
    s32 value1c;        // 0x01c
    BppPanelWork panel; // 0x020. The rest of the record: BppPanelWork is 0x1670 bytes
} BppMainEntry;         // 0x1690
typedef char BppMainEntry_size_must_be_0x1690[sizeof(BppMainEntry) == 0x1690 ? 1 : -1];

// Work area of the battle-order panel (gBppMainWork).
typedef struct BppMainWork
{
    u32 flags;                // 0x0000
    u8  unk_0004[0x0c];       // 0x0004
    BppMainEntry entries[4];  // 0x0010
    s32 entryCount;           // 0x5a50
    u32 selectedId;           // 0x5a54. Selected BtlUnit id
    u16 selectedDatId;        // 0x5a58. Selected DatUnit id
    u16 unk_5a5a;             // 0x5a5a
    s32 transition;           // 0x5a5c
    s32 duration;             // 0x5a60
    u8  unk_5a64[0x0c];       // 0x5a64. Pads the area to 0x5a70, the size BpRootWork reserves
} BppMainWork;
typedef char BppMainWork_size_must_be_0x5a70[sizeof(BppMainWork) == 0x5a70 ? 1 : -1];

void bppMain0020ed50(BppMainWork* work);
void bppMain0020ed70(void);
void bppMain0020edc0(void);
void bppMain0020edf0(void);
void bppMain0020f260(void);
void bppMain0020f3b0(void);
void bppMain0020f570(void);
void bppMain0020f680(void);
BppMainEntry* bppMain0020f720(u16 pcId);
void bppMain0020f7d0(u16 pcId);
void bppMain0020f8b0(u16 pcId);
void bppMain0020f9a0(s16 pcId);
void bppMain0020fa80(u16 pcId);
void bppMain0020fb60(u16 pcId);
void bppMain0020fc40(void);
void bppMain0020fc90(void);
void bppMain0020fce0(void);
void bppMain0020fd30(void);
void bppMain0020fd80(void);
void bppMain0020fdd0(void);

/* bpp_main's work: sfl_res.c's init stores it, bpp_main.c's functions work on it */
extern BppMainWork* gBppMainWork;                // 007ce2f4

#endif
