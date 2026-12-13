#ifndef K_DUNGEON_H
#define K_DUNGEON_H

#include "Utils.h"

typedef struct KwlnTask KwlnTask;
typedef struct HCdvd HCdvd;
typedef struct Model Model;
typedef struct FldDungeonFloorData FldDungeonFloorData;

/* FldDungeon::floorEffect: the random effect of a Tartarus floor, rolled on entering it by K_FldDungeon_RollFloorEffect (aux data 0x3a..0x3e
 * hold the countdown, the chance and the weights: 35% more Shadows, 20% no Shadows, 10% only gold Shadows, 35% party split, as the
 * 'Randomized Floor Effects' FAQ lists them: https://gamefaqs.gamespot.com/ps2/937269-shin-megami-tensei-persona-3-fes/faqs/82718/randomized-floor-effects).
 * The behaviours below are read from the code that tests each value (w4-kfld, reviewed: high). */
typedef enum FldDungeonFloorEffect
{
    FLDDUNGEON_FLOOR_EFFECT_NONE = 0,         /* nothing happens: every consumer treats 0 as a normal floor */
    FLDDUNGEON_FLOOR_EFFECT_MORE_SHADOWS = 1, /* the enemy pop scheduler doubles the floor's enemy count (cap 18) and shortens the Reaper limit; K_FldDungeon_GetExpMultiplier = 2.0; spawn markers keep 1500 units from the party */
    FLDDUNGEON_FLOOR_EFFECT_NO_SHADOWS = 2,   /* the ordinary enemy target is 0 (the timed Reaper logic is separate: with the shortened limit the Reaper can still appear once the timer and the spawn checks allow it); the floor asks the marker picker for 10 treasure objects instead of the area's count */
    FLDDUNGEON_FLOOR_EFFECT_GOLD_SHADOWS = 3, /* like 1 for the ordinary enemy target (double, cap 18, shortened Reaper limit, exp x2), and K_Encount_PickEnemyEncounter forces the gold bucket for those ordinary spawns; the timed Reaper (encounter 506 = 0x1fa, retail enemy 0xc1 'The Reaper', created with that id directly by K_FldUnit_CreateReaper) is not drawn from that bucket */
    FLDDUNGEON_FLOOR_EFFECT_PARTY_SPLIT = 4   /* only rolled when a party member is present; K_FldUnit_SetupPcUnits splits the followers up (Y_Misc_SetFollowersPausedExcept(0, 1)) */
} FldDungeonFloorEffect;

// 8 bytes. One tile of a room pattern: the door entry of its tile id in the tile table
typedef struct DungeonPatternCell
{
    u8 connections; // 0x00. Door bits: 0x10 up, 0x20 left, 0x40 down, 0x80 right
    u8 pad_0001;
    s16 pad_0002;
    s16 unused0004;                       // 0x0004. unused: filled whole by file-record, never read
    s16 unused0006;                       // 0x0006. unused: filled whole by file-record, never read
} DungeonPatternCell;
typedef char DungeonPatternCellSizeCheck[(sizeof(DungeonPatternCell) == 8) ? 1 : -1];

// 86 bytes. Room pattern: a header and up to three rows of three tiles
typedef struct DungeonPattern
{
    s8 patternId;                   // 0x00
    u8 width;                       // 0x01
    u8 height;                      // 0x02
    u8 elevation;                   // 0x03
    u8 tileIds[3][3];               // 0x04. Index into the tile table
    DungeonPatternCell cells[3][3]; // 0x0e. Filled from the tile table by K_FldDungeon_RotatePattern
} DungeonPattern;
typedef char DungeonPatternSizeCheck[(sizeof(DungeonPattern) == 0x56) ? 1 : -1];

// 44 bytes. Node of a render list of a field model or room entry (an atomic with a fade-in/out alpha)
typedef struct DungeonNode
{
    struct RpAtomic* atomic; // 0x00. RenderWare atomic tested by field-node probes
    u32 pad_0004;         // 0x04
    u32 active;         // 0x08
    u8 pad_000c[0x0c];
    f32 alpha;          // 0x18
    u32 pad_001c;         // 0x1c
    KwlnTask* fadeTask; // 0x20. Alpha fade task, NULL when idle
    s32 fadeTimer;      // 0x24. Frames the node has been waiting to fade back in
    struct DungeonNode* next; // 0x28
} DungeonNode;
typedef char DungeonNodeSizeCheck[(sizeof(DungeonNode) == 0x2c) ? 1 : -1];

// Render data of a model or room entry: heads of its node lists. The last head (0x28) shares its slot with the
// link of the node it points at, so the list at 0x28 is walked through DungeonNode::next.
typedef struct DungeonMdlData
{
    u8 pad_0000[0x08];
    DungeonNode* list08;    // 0x08
    DungeonNode* list0c;    // 0x0c
    DungeonNode* list10;    // 0x10
    DungeonNode* list14;    // 0x14
    DungeonNode* list18;    // 0x18
    DungeonNode* list1c;    // 0x1c
    DungeonNode* list20;    // 0x20
    DungeonNode* list24;    // 0x24
    DungeonNode* list28;    // 0x28
} DungeonMdlData;

// 20 bytes. Task data of the fade task of a DungeonNode.
typedef struct DungeonNodeFadeWork
{
    s32 state;          // 0x00
    DungeonNode* node;  // 0x04
    s32 frames;         // 0x08
    f32 goal;           // 0x0c. Target alpha
    u32 pad_0010;       // 0x10. Allocation is 0x14 bytes
} DungeonNodeFadeWork;
typedef char DungeonNodeFadeWorkSizeCheck[(sizeof(DungeonNodeFadeWork) == 0x14) ? 1 : -1];

typedef enum
{
    FLDDUNGEON_STATE_INITIALIZE,
    FLDDUNGEON_STATE_WAIT_EFFECT,
    FLDDUNGEON_STATE_CREATE_FIELD,
    FLDDUNGEON_STATE_IDLE,              // Player is exploring a floor
    FLDDUNGEON_STATE_UNK_04,
    FLDDUNGEON_STATE_UNK_05,
    FLDDUNGEON_STATE_UNK_06,
    FLDDUNGEON_STATE_RELOAD_FIELD,
    FLDDUNGEON_STATE_WAIT_TRANSITION,
    FLDDUNGEON_STATE_STOP,              // Destroy dungeon task
} FldDungeonState;

// 64 bytes
typedef struct FldDungeon
{
    FldDungeonState state;              // 0x00
    u32 currFloor;                      // 0x04
    s32 entryId;                        // 0x08. Entry marker the party arrives at (the creator's third argument, handed to the field root at both floor loads; BeginNextFloor clears it)
    u32 shouldShutdown;                 // 0x0c. Transitions to FLDDUNGEON_STATE_STOP when 1
    s32 pad_0010;                         // 0x10
    HCdvd* scrCdvd;                     // 0x14
    KwlnTask* fldRootTask;              // 0x18
    KwlnTask* transitionTask;           // 0x1c
    FldDungeonFloorData* floorsData;    // 0x20. Ptr to gFldDngFloorsData
    u32 fieldFlags;                     // 0x24. Passed to the field root task
    s32 floorEffect;                    // 0x28. Random effect of the current floor (rolled per floor by K_FldDungeon_RollFloorEffect): a FldDungeonFloorEffect
    KwlnTask* effectEplTask;            // 0x2c
    s32 effectEplSlot;                  // 0x30
    void* scrMemory;                    // 0x34. dungeonat.bf or dungeonat_aegis.bf contents
    u32 scrSize;                        // 0x38. Size of scrMemory in bytes
    s32 pad_003c;                         // 0x3c
} FldDungeon;

extern KwlnTask* gDungeonTask;
extern Model* gDungeonTpMdl;

void K_FldDungeon_RotatePattern(DungeonPattern* pattern, s32 rotationMask);
void K_FldDungeon_PlacePattern(const DungeonPattern* pattern, u16 x, u16 y, s16 direction);
u32 K_FldDungeon_FindPatternPlacement(const DungeonPattern* pattern, s32* x, s32* y);
void K_FldDungeon_PlaceRoomsFrom(u32 patternId, u32 x, u32 y, u32 fromX, u32 fromY);
void K_FldDungeon_GenerateLayout(u32 patternId, u32 mode); /* mode is ignored */
KwlnTask* K_FldDungeon_CreateTask(KwlnTask* parentTask, u32 floor, u32 entryId);
void K_FldDungeon_RequestShutdown(void);
u32 K_FldDungeon_GetCurrentFloor();
s32 K_FldDungeon_IsInPortalItemFloorRange(void);
FldDungeonFloorData* K_FldDungeon_GetCurrentFloorData(void);
void* K_FldDungeon_GetScrMemory(void);
u32 K_FldDungeon_GetScrSize(void);
HCdvd* K_FldDungeon_RequestNumberedScript(u32 scriptId);
u32 K_FldDungeon_GetFloorEffect(void);
u32 K_FldDungeon_IsRequestLoaded(HCdvd* cdvd);
u32 K_FldDungeon_CreateBattleEffectTasks(void);
u32 K_FldDungeon_AreBattleEffectTasksLoaded(void);
void K_FldDungeon_InitCells(void);
void K_FldDungeon_UpdateCellVisibility(void);
void K_FldDungeon_RequestBattleEffectArchive(void);

void K_FldDungeon_BeginNextFloor(void);

/* Rows of the Journey and Answer pattern tables. Slots 2 and 4 carry pattern IDs 1 and 3 respectively. */
enum DungeonPatternSlot {
    DUNGEON_PATTERN_SLOT_THREE_WAY = 2,
    DUNGEON_PATTERN_SLOT_FOUR_WAY = 4,
};

/* Direction indices into the high nibble of the cell connections byte. */
enum DungeonDoorIndex {
    DUNGEON_DOOR_INDEX_DOWN = 2,
    DUNGEON_DOOR_INDEX_RIGHT = 3,
};

#endif