#ifndef BR_CARD_H
#define BR_CARD_H

#include "Main/Social/sfl_card.h"
#include "Main/Social/sfl_result.h"
#include "Main/Social/sfl_script.h"
#include "Main/Social/sfl_psel.h"
#include "Main/Social/sfl_res.h"
#include "Main/Social/sfl_ground.h"
#include "Main/Social/gc_res.h"
#include "Main/Social/sfl_count.h"
#include "Main/Social/sfl_cursor.h"
#include "Main/Social/sfl_panel.h"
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
    s32 selectionStartCounter;                      // 0x0014
    u32 unused0018; // 0x0018. written only by sflRootBuildCardList (zeroed once)
    u8 pad_001c[0x38];                 // 0x001c
    s32 enemyLevel;                  // 0x0054. Average enemy level for the 0x2000 test (levelSum / killCount for positive killCount).
    u32 level;                       // 0x0058. Maximum killed enemy level for the ordinary Persona window.
    u8 pad_005c[0x04];                 // 0x005c
    SflResourceManager resources;    // 0x0060
    s32 reshuffleCount;                      // 0x00e4. Number of reserved (non-random) entries
    u8 pad_00e8[0xf0 - 0xe8];           // 0x00e8
    SflGroundWork groundMemory;    // 0x00f0..0x8e8f; +0x2a50 and +0x2a5c in BrCardWork lie in particle[23].quad
    SflPanelWork panelWork;        // 0x8e90 (sflPanelInit): the work installed for the panel; the ground memory is a separate member
    u8 pad_95a0[0x730 - sizeof(SflPanelWork)];
    GcResWork gcResWork;             // 0x95c0 (gcResInit)
    u8 pad_bccc[0x2730 - sizeof(GcResWork)];
    u8 cameraWork[0x14];              // 0xbcf0 (sflCameraInit: SflCameraWork)
    GcPoseManager poseManager;            // 0xbd04 (gcPoseInit: GcPoseManager)
    SflScriptWork scriptWork;         // 0xbf10
    u8 cameraState[0x10c];             // 0xbf28
    GcPosePositionController cameraFrom; // 0xc034
    GcPosePositionController cameraTo;   // 0xc098
    u32 encountId;                 // 0xc0fc
    SflCardWork card;                // 0xc100
    SflCursorWork cursorWork;       // 0x1ed90 (sflCursorInit)
    u8 pad_1fd40[0xfc0 - sizeof(SflCursorWork)];
    u32 shuffleProfileIndex;                // 0x1fd50. Selected shuffle profile row (SflShuffleProfile), chosen from the card rank's 1-based profile column
    u32 shuffleRateIndex;                 // 0x1fd54. Rolled index into the profile's rateChoices (the command rate)
    u32 shuffleSpeedIndex;                // 0x1fd58. Rolled index into the profile's speedChoices (the shuffle speed)
    s32 shuffleSkipTimer;                 // 0x1fd5c. Saturating count of updates since the shuffle commands were queued (0..15); skip input is checked only at 15; not a countdown or a retry count
    SflResultWork result;            // 0x1fd60
    SflPselWork pselWork;                    // 0x23280 (sflPselInit)
    SflPselOverlayWork overlay;       // 0x29320
    SflCountWork countWork;                 // 0x29bf0 (sflCountInit)
    SflPersonaWork personaWork;              // 0x2a200 (sflPersonaInit)
    u32 shuffleCameraInitialized;                  // 0x2a210. Latch set after the shuffle camera activation (cleared before the ground init); not ground data availability
    u8 pad_2a214[0x2a220 - 0x2a214]; // 0x2a214
} BrCardWork;

typedef char BrCardWork_size_must_be_0x2a220[
    sizeof(BrCardWork) == 0x2a220 ? 1 : -1];

extern BrCardWork* gBrCard; // 0x007ce2dc
extern u8 gBrCardDoubleDrawChance[7]; // 0x007cc378

#endif /* BR_CARD_H */
