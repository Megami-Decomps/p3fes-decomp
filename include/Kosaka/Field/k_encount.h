#ifndef K_ENCOUNT_H
#define K_ENCOUNT_H

#include "Utils.h"
#include "rw/std/stddef.h"
#include "rw/rwplcore.h"

typedef struct FldUnit FldUnit;
typedef struct KwlnTask KwlnTask;

/* The high half of the encounter word K_Encount_PickEnemyEncounter returns (`(kind << 16) | encounter id`) and K_FldUnit_CreateEnemy takes:
 * the rate bucket the pick came from (EncountTable::rates[0..2]; slots 0..19, 20..24, 25..29). K_FldUnit_CreateEnemy maps it to a FldEnemyKind and
 * the symbol model; any other value makes it abort with 'encount(0x%X)'. */
typedef enum FldEncountKind
{
    FLDENCOUNT_KIND_NORMAL = 1,  /* rates[0], slots 0..19 */
    FLDENCOUNT_KIND_CRIMSON = 2, /* rates[1], slots 20..24 -> FLDENEMY_KIND_CRIMSON */
    FLDENCOUNT_KIND_GOLD = 4     /* rates[2], slots 25..29 -> FLDENEMY_KIND_GOLD; forced by floor effect 3 */
} FldEncountKind;

// 84 bytes. Task data for a field encounter.
typedef struct EncounterWork
{
    u32 state;                 // 0x00
    u32 taskSlot;              // 0x04
    u32 paused;                // 0x08
    s32 effectHandle;          // 0x0c. EPL slot index
    s32 pcCount;               // 0x10
    s32 ecCount;               // 0x14
    FldUnit* pc[4];            // 0x18
    FldUnit* ec[4];            // 0x28
    s32 progress;              // 0x38
    s32 duration;              // 0x3c
    u32 reaperFlag;            // 0x40
    s32 totalActive;           // 0x44
    s32 pcTotal;               // 0x48
    s32 ecTotal;               // 0x4c
    s32 selectedFlatIndex;     // 0x50
} EncounterWork;
typedef char EncounterWorkSizeCheck[(sizeof(EncounterWork) == 0x54) ? 1 : -1];

// 16 bytes. Party members selected for a periodic encounter.
typedef struct EncounterRecord
{
    u32 count;                 // 0x00
    u32 ids[3];                // 0x04
} EncounterRecord;
typedef char EncounterRecordLayout[sizeof(EncounterRecord) == 0x10 && offsetof(EncounterRecord, ids) == 4 ? 1 : -1];

// 336 bytes. Task data for periodic field encounters.
typedef struct PeriodicWork
{
    u32 state;                 // 0x00
    u32 disabled;              // 0x04
    u32 initialGate;           // 0x08
    u32 timestamp;             // 0x0c
    KwlnTask* scriptTask[16];  // 0x10
    EncounterRecord records[16]; // 0x50
} PeriodicWork;
typedef char PeriodicWorkSizeCheck[(sizeof(PeriodicWork) == 0x150) ? 1 : -1];

// 10 bytes. Per-area encounter table record.
typedef struct EncounterAreaData
{
    u16 groupId;         // 0x00
    u8 floorEnemyMinCount;           // 0x02
    u8 enemyCount;       // 0x03. Enemies the enemy-pop scheduler spawns on the floor (doubled, capped at 18, by floor effects 1 and 3; 0 for effect 2)
    u8 objectCount;      // 0x04. Floor objects (chests) placed on the floor; floor effect 2 raises it to 10
    u8 unused0005;                        // 0x0005. unused: filled whole by file-record, never read
    u16 objectGroupId;   // 0x06. Index of the object group (gFldEncountGroups) of the area: K_Encount_PickWeightedObjectEntry picks a weighted entry whose only caller (K_FldObject_PlaceFloorObjects) uses it as a FldObjectWork pickup (type/variant); the enemy group is groupId
    u8 unused0008;                        // 0x0008. unused: filled whole by file-record, never read
    u8 unused0009;                        // 0x0009. unused: filled whole by file-record, never read
} EncounterAreaData;
typedef char EncounterAreaDataSizeCheck[(sizeof(EncounterAreaData) == 10) ? 1 : -1];

// 200 bytes. Per-map encounter table record: twenty area records, the rows K_Encount_PickWeightedObjectEntry and K_FldCamera index with the flag.
typedef struct EncounterMapData
{
    EncounterAreaData areas[20];
} EncounterMapData;
typedef char EncounterMapDataSizeCheck[(sizeof(EncounterMapData) == 0xc8) ? 1 : -1];

// 12 bytes. One weighted entry of an encounter group.
typedef struct EncounterGroupEntry
{
    u16 weight;          // 0x00
    u16 id;              // 0x02. Zero marks an unused entry
    u8 objectParamBytes[3];    // +4 unknown; +5 equipment effect override (0 rolls one), +6 count via FldObjectWork in K_FldObject_PlaceFloorObjects.
    u8 flags;            // +7 bit 0: double weight on NO_SHADOWS; select dungeon model 1 instead of 0.
    u8 cashParamBytes[4];    // +8 raw cash parameter (FldObjectWork.param) for type 4021 (COMM 416), not proven to be the final payout; see docs/modder-joins.md#chest-entry.
} EncounterGroupEntry;
typedef char EncounterGroupEntrySizeCheck[(sizeof(EncounterGroupEntry) == 12) ? 1 : -1];

// 180 bytes. Fifteen weighted entries, selected by the group index of an area record.
typedef struct EncounterGroup
{
    EncounterGroupEntry entries[15];
} EncounterGroup;

typedef struct EncountTableSlot
{
    u16 id;
    u16 weight;
} EncountTableSlot;

// One encounter table record (0x7c bytes): three rate buckets, then 30 id/weight slots.
typedef struct EncountTable
{
    u8 rates[3];
    u8 pad_0003;
    EncountTableSlot slots[30];
} EncountTable;
typedef char EncountTableSizeCheck[(sizeof(EncountTable) == 0x7c) ? 1 : -1];

// The three slots of the running encounter tasks (k_battle.c creates them, k_encount.c clears its own on destroy).
extern KwlnTask* gFldEncounterTasks[3];     // 00875a40

// The four tables the encounter data blob provides after the battle encounter table gEncountTbl (#0): btlLoadResourceDesc (battle.c) loads descriptor 4 of gBtlResDescs (BATTLE/ENCOUNT.TBL, ENCOUNT_F.TBL in the Answer; docs/data-tables-battle.md) and copies each blob into the battle resource pool, storing its address in these pointers (#1 areas, #2 maps, #3 group tables, #4 groups).
extern EncountTable* gFldEncountGroupTables;    // 007ce4ac. Indexed by an area record's groupId
extern EncounterAreaData* gFldEncountAreas;     // 007ce4b0. Indexed by area id
extern EncounterMapData* gFldEncountMaps;       // 007ce4b4. 0xc8 bytes per map
extern EncounterGroup* gFldEncountGroups;       // 007ce4b8. Indexed by an area record's objectGroupId

u32 K_Encount_GetFloorEnemyCount(u16 mapId, u16 flag, u16 areaId);
u32 K_Encount_GetFloorEnemyMinCount(u16 mapId, u16 flag, u16 areaId);
u8 K_Encount_GetFloorObjectCount(u32 mapId, u16 minor, u32 areaId);
u32 K_Encount_PickEnemyEncounter(u32 mapId, u16 flag, u32 areaId);
EncounterGroupEntry* K_Encount_PickWeightedObjectEntry(u32 mapId, u16 minor, u32 area);
extern RwV3d sEncountAxis; // 00683b38
extern RwV3d sEncountForward; // 00683b48

#endif
