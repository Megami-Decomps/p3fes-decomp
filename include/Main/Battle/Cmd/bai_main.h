#ifndef MAIN_BATTLE_CMD_BAI_MAIN_H
#define MAIN_BATTLE_CMD_BAI_MAIN_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Panel/bp_panelWork.h"

// 0x3d0 bytes. Work area of the battle-result effect panel (gBaiEffectWork)
typedef struct BaiEffectWork
{
    u32 mode;            // 0x000
    u32 flags;           // 0x004
    u32 unused0008; // 0x008. written only by baiMainBeginIntroEffect (zeroed once)
    s32 timer;           // 0x00c
    BcmPanelSlot slot0;   // 0x010
    BcmPanelSlot slot1;   // 0x110
    BcmPanelSlot slot2;   // 0x210
    RwIm2DVertex slot3[3]; // 0x310. The corners of the fade triangle
} BaiEffectWork;
typedef char BaiEffectWork_size_must_be_0x3d0[sizeof(BaiEffectWork) == 0x3d0 ? 1 : -1];
void baiMainInit(BaiEffectWork* work);
void baiMainDraw(void);

/* The battle-result effect panel: brp_res.c's baiMainInit installs it, bai_main.c works on it */
extern BaiEffectWork* gBaiEffectWork; // 007ce348

#endif