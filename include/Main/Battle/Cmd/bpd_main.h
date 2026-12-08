#ifndef MAIN_BATTLE_CMD_BPD_MAIN_H
#define MAIN_BATTLE_CMD_BPD_MAIN_H

#include "Utils.h"
#include "Main/Battle/Panel/bp_panelWork.h"

/* One entry of the battle-result action panel. */
typedef struct BpdPanelEntry
{
    u32 unk_00;        // 0x000
    u32 id;            // 0x004
    u32 unk_08;        // 0x008
    u32 unk_0c;        // 0x00c
    BcmPanelSlot slot; // 0x010
    f32 x;             // 0x110
    f32 y;             // 0x114
    f32 alpha;         // 0x118
    u32 unk_11c;       // 0x11c
} BpdPanelEntry;       // 0x120

/* Work area of the action panel (gBpdMainWork). */
typedef struct BpdPanelWork
{
    u32 flags;                 // 0x0000
    u32 unk_0004;              // 0x0004
    s32 mode;                  // 0x0008
    u32 unk_000c;              // 0x000c
    BpdPanelEntry entries[10]; // 0x0010
    s32 count;                 // 0x0b50
    s32 frame;                 // 0x0b54
    u8 unk_0b58[8];            // 0x0b58. Pads the area to 0xb60, the size BpRootWork reserves
} BpdPanelWork;
typedef char BpdPanelWork_size_must_be_0xb60[sizeof(BpdPanelWork) == 0xb60 ? 1 : -1];
void FUN_002534d0(void* memory);
void bpdInit(BpdPanelWork* work);
void bpdEnable(void);
void bpdDisable(void);
void bpdUpdate(void);
void bpdDraw(void);

/* bpd_main's work: bpo_main.c's init stores it, bpd_main.c's functions work on it */
extern BpdPanelWork* gBpdMainWork;                // 007ce350

#endif