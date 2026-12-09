#ifndef K_EVENT_H
#define K_EVENT_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Battle/btlStartInfo.h"
#include "Kosaka/Field/k_fldCamera.h"

typedef struct KwlnTask KwlnTask;
typedef struct ResrcModelChar ResrcModelChar;
typedef struct ResrcModelNpc ResrcModelNpc;
typedef struct ResrcModelFld ResrcModelFld;
typedef struct FldUnit FldUnit;
typedef struct HCdvd HCdvd;
typedef struct FldObject FldObject;

/* One cell of the 4x4 event grid (0xc4 bytes): the units standing in it, then the collision-table
 * objects registered to it (both lists end at a null entry, at most 24 each: K_FldUnit_RebuildEventGrid asserts it), then
 * the dungeon teleport when its marker lies in the cell. */
typedef struct FldEventCell
{
    FldUnit* units[24];                     // 0x00
    FldObject* entries[24];                 // 0x60
    struct FldDungeonTeleport* teleport;    // 0xc0
} FldEventCell;

typedef struct FldEventUnitGrid
{
    FldEventCell cells[4][4];
} FldEventUnitGrid;
extern FldEventUnitGrid gFldEventUnitGrid;

typedef enum
{
    FLDEVENT_TYPE_INIT = 0,
    FLDEVENT_TYPE_IDLE = 1,
    FLDEVENT_TYPE_OBJ_INTERACT = 2,
    FLDEVENT_TYPE_FLDHIT_INTERACT = 3,
    FLDEVENT_TYPE_NPC_INTERACT = 0x15,
    FLDEVENT_TYPE_DESTROY = 0x20
} FldEventType;

// 4 bytes on the PS2 target (the work is RwCalloc'd with sizeof)
typedef struct FldDrawCmd
{
    const char* text; // 0x00. Text the 'draw command' task draws every update (FUN_003b2cb0); K_FldEvent_SetDrawCmdText stores it, NULL for none
} FldDrawCmd;

// 24 bytes. Per-weapon timing of the hero's field attack swing, indexed by weapon type
typedef struct FldEventWeaponTiming
{
    s16 startFrame;  // 0x00. Frame the swing animation starts at
    s16 endFrame;    // 0x02. Frame the hero is put back on the idle animation
    s16 retreatEnd;  // 0x04. Last frame of the step back
    s16 lungeStart;  // 0x06. First frame of the step forward
    f32 distance;    // 0x08. How far the hero moves back and forward
    u32 hitFrame;    // 0x0c. First frame the swing can hit; the hit window is 5 frames
    f32 hitFov;      // 0x10. Field of view of the hit test
    f32 hitRange;    // 0x14. Range of the hit test
} FldEventWeaponTiming;

// 007ce294. The eight swing timings (one per weapon type) that follow the six YUnitRadius rows in the loaded field/table/enemy.bin:
// K_FldUnit_LoadEnemyTable and K_FldEnemy_InstallTable point it at gUnitRadiusTable[6] once the file is copied
extern FldEventWeaponTiming* gFldWeaponTimings;

// 288 bytes
typedef struct FldEvent
{
    FldEventType eventType;         // 0x00
    u32 inputLocked;                // 0x04
    u32 interactionLocked;          // 0x08
    u16 fldHitId;                   // 0x0c. Field hit the hero is interacting with
    u8 unk_0e[2];
    u32 unk_10;                     // 0x10
    ResrcModelChar* heroRes;        // 0x14
    ResrcModelFld* fldHitModel;     // 0x18. Field model the active field hit animates
    ResrcModelNpc* interactableNpc; // 0x1c. Npc the player can currently interact with (in FOV and nearby)
    u32 npcAnimId;                  // 0x20. Idle animation of the npc being talked to
    FldUnit* target;                // 0x24. Enemy the hero is attacking or colliding with
    BtlStartInfo startInfo;         // 0x28. Handed to btlStart
    KwlnTask* drawCmdTask;          // 0x5c
    KwlnTask* objScrTask;           // 0x60. Script task of the object the player is currently interacting
    KwlnTask* battleTask;           // 0x64
    KwlnTask* campTask;             // 0x68
    HCdvd* sceneCdvd;               // 0x6c. Script file of the next field, loading
    s32 scriptRequest;              // 0x70. Pending field script request: K_VPad_RequestFieldScript(majorId) result, handed to K_VPad_InstallFieldScript and cleared once that returns nonzero (like FldRootWork.scriptRequest)
    u8 unk_74[0x0c];
    FldCameraRuntimeCmr camera;     // 0x80. Saved while a battle runs
    s32 promptShown;                // 0xe0. 1 while an interaction prompt is shown
    s32 bgmId;                      // 0xe4
    s32 unk_e8;                     // 0xe8
    u32 weaponType;                 // 0xec
    s32 equipmentId;                // 0xf0
    u32 cameraType;                 // 0xf4
    s32 unk_f8;                     // 0xf8
    s32 talkCooldown;               // 0xfc. Talk cooldown in ticks: set to 10 when the event state returns to eventType 1, counted down every tick; the 0x40 button press only talks to an interactable NPC when it is 0
    const FldEventWeaponTiming* weaponTiming; // 0x100
    s32 retreatFrames;              // 0x104
    s32 lungeFrames;                // 0x108
    f32 retreatStep;                // 0x10c
    f32 lungeStep;                  // 0x110
    RwV3d swingStartPos;            // 0x114
} FldEvent;
typedef char FldEventSizeCheck[(sizeof(FldEvent) == 0x120) ? 1 : -1];

u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, const RwV3d* targetPos, f32 fov, f32 maxDist);
u32 K_FldEvent_WillEnemyEngage(const FldUnit* unit);
FldUnit* K_FldEvent_FindNearestVisibleEnemy(const FldUnit* unit, f32 maxDist);
FldUnit* K_FldEvent_FindNearestPcUnit(const FldUnit* unit, f32 maxDist);
s32 K_FldEvent_FindNearestPcIndex(const FldUnit* unit, f32 maxDist);
FldObject* K_FldEvent_FindObjectWithinDist(const FldUnit* unit, f32 maxDist);

u32 K_FldEvent_IsPosWithinFov(const RwMatrix* viewerMat, const RwV3d* targetPos, f32 fov);
u32 K_FldEvent_IsUnitWithinDistOfHero(const FldUnit* fldUnit, f32 maxDist);
u32 K_FldEvent_AreUnitsWithinDist(const FldUnit* fldUnitA, const FldUnit* fldUnitB, f32 maxDist);
u32 K_FldEvent_ArePosWithinDist(const RwV3d* posA, const RwV3d* posB, f32 maxDist);
ResrcModelNpc* K_FldEvent_FindInteractableNpc();
u32 K_FldEvent_IsUnitHero(const FldUnit* fldUnit);
u32 K_FldEvent_IsCharNearHeroBeforeBtl(u32 charId);

KwlnTask* K_FldEvent_CreateTasks(KwlnTask* fldRootTask);
void K_FldEvent_SetInputLocked(KwlnTask* fldEventTask, u32 locked);
void K_FldEvent_SetInteractionLocked(KwlnTask* fldEventTask, u32 locked);
extern char s__field_script_reserve_xxx_006837af[];

#endif