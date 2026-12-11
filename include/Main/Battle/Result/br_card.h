#ifndef BR_CARD_H
#define BR_CARD_H

#include "Main/Social/sfl_card.h"
#include "Main/Social/sfl_result.h"
#include "Main/Social/sfl_script.h"
#include "Main/Social/sfl_psel.h"
#include "Main/Social/sfl_res.h"
#include "Main/Social/sfl_count.h"
#include "Main/Social/sfl_persona.h"
#include "Main/Battle/Result/br_root.h"
#include "Utils.h"

typedef struct KwlnTask KwlnTask;

/*
 * Work area of the "battle result card" task (0x2a220 bytes, allocated in
 * brRootCreateShuffleRootTask). Only the parts the card flow reads or writes are named; the
 * sub-systems it embeds are initialized at the offsets noted below.
 */
typedef struct BrCardWork
{
    u32 variant;                     // 0x0000. 0 and 1 are the fixed-card flows, 2 the random one
    u32 flags;                       // 0x0004
    u32 state;                       // 0x0008
    KwlnTask* groundTask;            // 0x000c
    KwlnTask* drawTask;              // 0x0010
    s32 selectionStartDelay;                      // 0x0014 // Provisional name: nothing ever stores a negative value, so the delay is dormant and may not be a delay in retail
    u32 unused0018; // 0x0018. written only by sflRootBuildCardList (zeroed once)
    u8 pad_001c[0x38];                 // 0x001c
    s32 enemyLevel;                  // 0x0054. Enemy level of the battle (sflRootStoreSetupParams stores BrCardSetupParams.enemyLevel): sflRootBuildCardList keeps the card ranges whose min..max contain it
    u32 level;                       // 0x0058
    u8 pad_005c[0x04];                 // 0x005c
    SflResourceManager resources;    // 0x0060
    s32 reservedEntryCount;                      // 0x00e4. Number of reserved (non-random) entries // Provisional name: 'reserved' comes from the header comment and one clamp, the code never says what a reserved entry is
    u8 pad_00e8[0xf0 - 0xe8];           // 0x00e8
    u32 groundMemory[(0x2a50 - 0xf0) / 4]; // 0x00f0. Ground renderer memory (sflGroundInit)
    u32 field2a50;                  // 0x2a50
    u8 pad_2a54[8];
    s32 field2a5c;                  // 0x2a5c
    u8 unk_2a60[0x8e90 - 0x2a60];     // 0x2a60
    u32 groundWork[(0x95c0 - 0x8e90) / 4]; // 0x8e90 (sflPanelInit)
    u8 gcResWork[0xbcf0 - 0x95c0];     // 0x95c0 (gcResInit) // Provisional name: the region size 0x2730 is inferred from the next member's offset and not from gcResInit itself
    u8 cameraWork[0x14];              // 0xbcf0 (sflCameraInit: SflCameraWork)
    u8 poseManager[0x20c];            // 0xbd04 (gcPoseInit: GcPoseManager)
    SflScriptWork scriptWork;         // 0xbf10
    u8 cameraState[0x10c];             // 0xbf28
    u8 cameraFrom[0x64];               // 0xc034
    u8 cameraTo[0x64];                 // 0xc098
    u32 requestCode;                 // 0xc0fc
    SflCardWork card;                // 0xc100
    u32 cursorWork[(0x1fd50 - 0x1ed90) / 4]; // 0x1ed90 (sflCursorInit)
    u32 rewardAction;                // 0x1fd50
    u32 rewardValue;                 // 0x1fd54
    u32 rewardPoints;                // 0x1fd58
    s32 retryCount;                 // 0x1fd5c
    SflResultWork result;            // 0x1fd60
    SflPselWork pselWork;                    // 0x23280 (sflPselInit)
    SflPselOverlayWork overlay;       // 0x29320
    SflCountWork countWork;                 // 0x29bf0 (sflCountInit)
    SflPersonaWork personaWork;              // 0x2a200 (sflPersonaInit)
    u32 groundReady;                  // 0x2a210
    u8 pad_2a214[0x2a220 - 0x2a214]; // 0x2a214
} BrCardWork;

typedef char BrCardWork_size_must_be_0x2a220[
    sizeof(BrCardWork) == 0x2a220 ? 1 : -1];

extern BrCardWork* gBrCard; // 0x007ce2dc
extern u8 gBrCardDoubleDrawChance[7]; // 0x007cc378

#endif /* BR_CARD_H */
