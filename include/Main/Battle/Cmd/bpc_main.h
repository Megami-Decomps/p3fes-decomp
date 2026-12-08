#ifndef BPC_MAIN_H
#define BPC_MAIN_H

#include "Utils.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "rw/rwplcore.h"

typedef struct BpcUnitEntry
{
    u32 flags;                  // 0x000
    u32 pad_0x004;              // 0x004
    u32 unitId;                 // 0x008
    u32 reserved;
    BcmPanelSlot sprites[7];    // 0x010
    s32 animTimer;              // 0x710
    u32 reserved2[3];
    BcmPanelSlot selectionSprite; // 0x720
    BcmPanelSlot targetSprites[2]; // 0x820
    s32 slotKind;               // 0xa20
    s32 iconTimers[3];          // 0xa24
    u32 hp;                     // 0xa30
    u32 maxHp;                  // 0xa34
    RwV2d screenPos;            // 0xa38
} BpcUnitEntry;

typedef char BpcUnitEntry_size_must_be_0xa40[
    sizeof(BpcUnitEntry) == 0xa40 ? 1 : -1];

typedef struct BpcWork
{
    u32 flags;                          // 0x0000
    u32 mode;                           // 0x0004
    u32 selectedCount;                  // 0x0008
    u32 entryCount;                     // 0x000c
    u32 selectedIds[10];                // 0x0010
    u32 pad_0x0038[2];                  // 0x0038
    BpcUnitEntry entries[10];           // 0x0040
    BcmPanelSlot descriptionSprites[6]; // 0x66c0, six four-vertex quads
    struct FrFontLineLayout* descriptionLine; // 0x6cc0
    u32 affinityStates[3];              // 0x6cc4
    BcmPanelSlot affinitySprites[3];    // 0x6cd0
    BcmPanelSlot modifierSprites[3];    // 0x6fd0
    u16 skillId;                        // 0x72d0
    u16 pad_0x72d2;                     // 0x72d2
    s32 blinkTimer;                     // 0x72d4
    u32 pad_0x72d8;                     // 0x72d8
    RwV2d cursorScreenPos;              // 0x72dc
    u8 unk_72e4[0xc];                   // 0x72e4. Pads the area to 0x72f0, the size BpRootWork reserves
} BpcWork;

typedef char BpcWork_size_must_be_0x72f0[
    sizeof(BpcWork) == 0x72f0 ? 1 : -1];

typedef struct BpcPanelWork
{
    u32 flags;                       // 0x000
    struct FrFontLineLayout* font;    // 0x004
    s32 state;                       // 0x008
    u8 reserved_00c[4];
    BcmPanelSlot glyphs[6];          // 0x010
} BpcPanelWork;

typedef char BpcPanelWork_size_must_be_0x610[
    sizeof(BpcPanelWork) == 0x610 ? 1 : -1];

extern BpcPanelWork* sBpc324; // 007ce324
/* The battle command target panel: bi_main.c's FUN_00242c40 stores it, bpcShutdown clears it, bpc_main.c works on it */
extern BpcWork* gBpcWork; // 007ce320
void FUN_00242c40(BpcWork* work);

void bpcSelectUnit(u32 unitId);
u32 bpcGetSelectedUnitId(void);
void bpcShutdown(void);
void bpcUpdate(void);
void bpcConfirmSelection(void);
void FUN_00244a00(void);
void FUN_00245e00(void);
void bpcClearFlag80(void);

void func_002441b0(u32 mode);

#endif /* BPC_MAIN_H */
