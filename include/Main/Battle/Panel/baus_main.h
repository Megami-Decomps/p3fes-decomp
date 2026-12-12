#ifndef MAIN_BATTLE_PANEL_BAUS_MAIN_H
#define MAIN_BATTLE_PANEL_BAUS_MAIN_H

#include "Utils.h"
#include "Main/Battle/Panel/bp_panelWork.h"

/* 0x420 bytes. One battle-panel row: a header, two cells and two quads. */
typedef struct BausPanelRow
{
    u32 flags;             // 0x000
    u32 unitId;           // 0x004
    s32 hp;               // 0x008
    s32 maxHp;            // 0x00c
    BcmPanelSlot cells[2]; // 0x010
    s32 values[2];         // 0x210
    s32 count;             // 0x218
    u8  pad_021c[4];        // 0x21c
    BcmPanelSlot quadA;    // 0x220
    BcmPanelSlot quadB;    // 0x320
} BausPanelRow;            // 0x420

typedef struct BattlePanelWork
{
    u32 flags;             // 0x0000
    u8  pad_0004[0x0c];    // 0x0004
    BausPanelRow rows[10]; // 0x0010
    s32 rowCount;          // 0x2950
} BattlePanelWork;

void bausShutdown(void);
void bausBuildRows(void);
void bausHide(void);

void bausInit(BattlePanelWork* work);

#endif