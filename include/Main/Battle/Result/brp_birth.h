#ifndef MAIN_BATTLE_RESULT_BRP_BIRTH_H
#define MAIN_BATTLE_RESULT_BRP_BIRTH_H

#include "Utils.h"
#include "rw/rwcore.h"
#include "rw/rtquat.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Social/sfl_res.h"
#include "Main/Social/sfl_ground.h"
#include "Main/Battle/Result/brp_res.h"
#include "Main/Social/gc_model.h"

typedef RwV3d BrpBirthVec;

/* 0x600 bytes. Transform block of the frame panel at the head of the work area (the same block as SflResultPanel: flags, type, rotation, position, scale, ...). */
typedef struct BrpBirthFrame
{
    u32 flags;             // 0x000
    s32 mode;              // 0x004
    u8  pad_0008[8];       // 0x008
    RtQuat rotation;       // 0x010
    BrpBirthVec position;  // 0x020
    BrpBirthVec axisScale; // 0x02c
    u8  unk_038[0x5c8];    // 0x038
} BrpBirthFrame;           // 0x600

/* Work area of the battle-result birth scene: bas_main.c allocates and initialises it (0xc570 bytes), brp_birth.c drives it. */
typedef struct BrpBirthWork
{
    s32 mode;             // 0x0000
    u32 flags;            // 0x0004
    s32 state;            // 0x0008
    u16 date;             // 0x000c
    u16 pad_000e;           // 0x000e
    s32 timer;           // 0x0010
    s32 orbitClock;           // 0x0014
    u32 pad_0018;           // 0x0018
    BrpBirthFrame frame;  // 0x001c
    PanelTileMesh tileMesh; // 0x061c. pscModelSetSpriteMesh's mesh; lightPosition orbits the panel (brpBirthUpdate)
    void* objects[4];     // 0x0fc4
    u8  cameraWork[0x2730];          // 0x0fd4: gcResInit work
    BrpResWork resourceWork;         // 0x3704
    u8  resourceReserved[4];         // 0x372c
    SflResourceManager sflResources; // 0x3730
    u8  pad_37b4[0xc];               // 0x37b4
    SflGroundWork renderWork;        // 0x37c0
    KwlnTask* message;               // 0xc560
    u8  tail[0xc];                   // 0xc564
} BrpBirthWork;                      // 0xc570

/* The birth scene's work: bas_main.c's brpBirthCreate allocates and stores it, brp_birth.c's functions work on it. */
extern BrpBirthWork* gBrpBirthWork;         // 007ce330

void brpBirthBeginExit(void);
void brpBirthStartPersona(s32 date);
void brpBirthStartSuitCard(void);
u32 brpBirthIsLoading(void);
void brpBirthUpdate(void);
u32 brpBirthIsTransitioning(void);

#endif