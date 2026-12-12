#ifndef K_UNIT_H
#define K_UNIT_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Data/datUnit.h"

#define FLDUNIT_PC_HERO 0
#define FLDUNIT_PC_MAX  4

#define FLDUNIT_EC_MAX 24

typedef struct HCdvd HCdvd;
typedef struct Model Model;
typedef struct ResrcModelChar ResrcModelChar;
typedef struct BtlEncountTable BtlEncountTable;
typedef struct KwlnTask KwlnTask;
typedef struct FldObject FldObject;
typedef struct ResrcVecParam ResrcVecParam;

// 8 bytes
typedef struct FldUnitMdl
{
    u16 type;   // 0x00
    u16 id;     // 0x02
    Model* mdl; // 0x04
} FldUnitMdl;

/* Unit-control bytes saved by the party/enemy tasks and cleared on unit reset. */
typedef struct FldUnitSavedState
{
    s8 targetPc;                // 0x198 in FldUnit (retail loads it signed). Party slot the enemy was following: Y_StParts_SaveThinkStates saves YUnitCtlWork.targetPc here and Y_StParts_CreateEneThinkProcTask restores it
    u8 packedSpawnParams;       // 0x199. Two four-bit spawn parameters
    s8 mode;                    // 0x19a
    s8 wasPcMode5;              // 0x19b. Set when saving a PC in mode 5
    s8 paused;                  // 0x19c. Paused when saved: YUnitWork.paused (party) or YUnitCtlWork.paused (enemy) was 1 (Y_StParts_SaveThinkStates); restored by Y_Misc_CreateNpcThinkProcTask / Y_StParts_CreateEneThinkProcTask
} FldUnitSavedState;
typedef char FldUnitSavedStateSizeCheck[(sizeof(FldUnitSavedState) == 5) ? 1 : -1];

// 272 bytes. Placement record of a unit: copied from the spawn table entry by the unit creators, FldUnit.placement points at it.
typedef struct FldUnitData
{
    u8 unused0000[0x100];                 // 0x0000. unused: filled whole by file-record, never read
    RwV3d spawnPos; // 0x100
    f32 facing;     // 0x10c. Y rotation handed to K_FldFrame_CtlRotate
} FldUnitData;
typedef char FldUnitDataSizeCheck[(sizeof(FldUnitData) == 0x110) ? 1 : -1];

// 448 bytes
/* FldUnit::enemyKind: the kind of an enemy unit; the row of gUnitRadiusTable (radius, sight fov and distance, speeds) and the model the symbol uses.
 * Written by K_FldUnit_CreateEnemy from the encounter's FldEncountKind (and by K_FldUnit_CreateReaper). The review (w4rev-kfld) named kind 2 from
 * its behaviour (the material animation task tints the symbol purple-pink, 120 +- 100 red / 80 -+ 30 green / 120 +- 40 blue over 30 frames) and the
 * community guide to the game: neoXsaga's Persona 3 FES guide, https://gamefaqs.gamespot.com/ps2/937269-shin-megami-tensei-persona-3-fes/faqs/61235
 * ('Crimson Shadow: glowing purplish-pink, very powerful Shadows'; 'Golden Shadow': flees from you at high speed). */
typedef enum FldEnemyKind
{
    FLDENEMY_KIND_NONE = 0,    /* party units (K_FldUnit_Destroy only counts down gFldUnitsEcCount when it is not 0) */
    FLDENEMY_KIND_NORMAL = 1,  /* K_FldUnit_CreateEnemy encounter kind 1; row 1 of ENEMY.BIN (radius 1000, sight fov 270, sight dist 680) */
    FLDENEMY_KIND_CRIMSON = 2, /* encounter kind 2: the colour-pulse task; Y_StParts ignores the party while the followers are dispersed */
    FLDENEMY_KIND_GOLD = 3,    /* encounter kind 4: level 1000, think state 0xc (always flees, no K_FldEvent_WillEnemyEngage test), forced by floor effect 3 */
    FLDENEMY_KIND_REAPER = 4,  /* K_FldUnit_CreateReaper (BTLENCOUNT_REAPER, model 3, level 1000); ENEMY.BIN row 4: radius 12800, sight fov 360, sight dist 1000 */
    FLDENEMY_KIND_THEBEL_BOSS_FIELD = 5 /* medium: encounter kind 1 in FLD_MAJOR_THEBEL_BOSS minor 1 (the ids 0x1d2 + n of K_FldUnit_SpawnEnemies) */
} FldEnemyKind;

typedef struct FldUnit
{
    RwMatrix matBeforeBtl;       // 0x00. Saved matrix before entering a battle
    u8 unkData1[0x04];
    s32 ownsModel;                   // 0x44 // Provisional name: one consumer only (Destroy): 1 reads as 'no longer held by the PC model cache', so ownsModel is the effect of the flag, not a name seen in the code
    DatUnitGenusBase* genusBase; // 0x48. Either 'DatUnitPc' or 'DatUnitEc'
    BtlEncountTable* encount;    // 0x4c
    Model* mdl;                  // 0x50
    ResrcModelChar* resrc;       // 0x54
    FldUnitData data;            // 0x58
    void* placement;             // 0x168. Placement record: the unit's own 'data' (enemies, reapers), the scene spawn marker (party units) or a scene resource (Kyoto NPCs). Readers cast it to FldUnitData* (spawnPos, facing; k_unit.c) or YUnitData* (y_stparts.c), two views of one 0x110 record
    KwlnTask* thinkTask;          // 0x16c. Think-proc task of the unit: Y_Misc_CreateNpcThinkProcTask (party), Y_StParts_CreateEneThinkProcTask (enemy), Y_StParts_CreateKyotoNpcThinkProcTask (Kyoto NPC); destroyed with the unit. Its workData is a YUnitWork/YNpcThinkWork, a YUnitCtlWork or a YUnitFxWork, by creator
    KwlnTask* moverTask;          // 0x170. Collision mover task (K_FldFrame_CreateCollisMoverTask on resrc); the task argument of K_FldFrame_ClearMovePoints / AddMovePoint / SetMoverUpdateMode
    KwlnTask* iconTask;           // 0x174. Field icon draw task (K_Support_CreateFieldIconDrawTask), attached to the model and shown/positioned by K_Support_SetFieldIconModel / K_Support_SetFieldIconVisible / K_Support_ProjectFieldIcon
    KwlnTask* materialAnimTask;   // 0x178. Enemy material animation task (K_FldUnit_CreateEnemyMaterialAnimTask, enemy kind 2 only)
    struct KwlnTask* markerTask;    // 0x17c. Sprite/effect task marker // Provisional name: nothing in the recovered code stores a task there, so markerTask names the intent of the poll (the function rows are named ...MarkerTasksDone); the earlier proposal fadeTask was dropped for that reason
    KwlnTask* badstatTask;        // 0x180. Bad status control task of a party unit (K_FldUnit_CreateBadstatCtlTask); its workData is a FldUnitStatusWork
    s32 aiLevel;                  // 0x184. Level the field AI compares: a party unit's Persona level (datPersonaGetLevelByPcId, raised when it levels up), an enemy unit's mean member level (1000 for enemyKind 3 and the Reaper); K_FldEvent_WillEnemyEngage compares them
    s32 lastLevel;                  // 0x188
    s32 enemyKind;                // 0x18c. A FldEnemyKind: 0 for party units, 1/2/3/5 written by the enemy creator from the encounter mode, 4 by K_FldUnit_CreateReaper; the row of gUnitRadiusTable that the enemy think code reads
    u32 scaleIdx;                // 0x190. Index for an array of different scale (RwV3d)
    s16 xGrid;                   // 0x194
    s16 zGrid;                   // 0x196
    FldUnitSavedState savedState; // 0x198
    u8 pad_019d;                  // 0x19d. Not cleared with savedState
    u16 wpnAnimId[5];            // 0x19e. Animation id of each attached weapon model
    u16 charId;                  // 0x1a8
    u16 heldItemId;              // 0x1aa. Item the unit picked up last
    u16 heldItemAmount;          // 0x1ac
    u8 unkData5[0x02];
    HCdvd* scrCdvd;              // 0x1b0
    void* scrMemory;             // 0x1b4. Copy of the unit's script file (RwCalloc(fileSize) + memcpy of scrCdvd's file memory, freed with the unit); the script memory handed to scrCreateTaskFromScriptMemory / scrCreateTaskFromHeader
    u32 scrSize;                 // 0x1b8
    u32 pad_01bc;                 // 0x1bc
} FldUnit;
typedef char FldUnitSizeCheck[(sizeof(FldUnit) == 0x1c0) ? 1 : -1];

/* Expanded in 001cf940, 001d7b70 and 001d7c60 to address an indexed encounter member.
 * In 001cf940 the member walk reloads genusBase at 001cfbbc, independently of the count read. */
static inline DatUnit* fldGetMember(const FldUnit* unit, u32 index)
{
    return &unit->genusBase->unit[index];
}

// 24 bytes. Task data of the Reaper countdown task (K_FldUnit_CreateEnemyPopSchedulerTask)
typedef struct FldReaperWork
{
    s32 state;     // 0x00
    s32 paused;    // 0x04. Countdown paused (1): written only by K_FldUnit_SetEnemyPopPaused, K_FldUnit_UpdateEnemyPopSchedulerTask returns early while it is 1
    s32 halted;    // 0x08. The scripted-sequence twin of `paused`, written only by K_FldUnit_SetEnemyPopHalted // Provisional name: r2-field logged odd whole-word values (0x15, 0x2e, 0x20015) in Tartarus runs: either its object window followed a freed work block (r4-field read it as misaligned) or a second writer exists outside the setter; `halted` vs `paused` differ only in their callers
    s32 limit;     // 0x0c. Time limit in seconds (0: no limit)
    u32 elapsed;   // 0x10. Frames elapsed
    s32 spawned;   // 0x14
} FldReaperWork;

// 12 bytes. Task data of the enemy material animation task (K_FldUnit_CreateEnemyMaterialAnimTask)
typedef struct FldEnemyMaterialAnimWork
{
    s32 pad_0000;    // 0x00
    Model* model;  // 0x04. The enemy model whose colour is pulsed
    s32 frame;     // 0x08. 0..0x1e, the phase of the pulse
} FldEnemyMaterialAnimWork;

// 20 bytes. Task data of the status effect task of a party member (K_FldUnit_CreateBadstatCtlTask)
typedef struct FldUnitStatusWork
{
    s32 pad_0000;       // 0x00
    FldUnit* unit;    // 0x04
    s32 effectShown;  // 0x08
    void* effect;     // 0x0c. Handle in the Field effect task list
    u32 lastDamage;   // 0x10. Collision controller distance at the last damage tick
} FldUnitStatusWork;


extern FldUnitMdl gFldUnitsPcMdl[FLDUNIT_PC_MAX];
extern FldUnit gFldUnitsPc[FLDUNIT_PC_MAX];

extern FldUnit gFldUnitsEc[FLDUNIT_EC_MAX];
/* The alternate party slots start four records before gFldUnitsEc. */
extern FldUnit gFldUnitRows86e6a0[];

/* The number of live enemy field units (k_unit counts creation and destruction, k_event clears it on a field reset). */
extern u32 gFldUnitsEcCount;                // 007ce28c

/* Model scale of a unit by FldUnit.scaleIdx: 1.0, 0.6, 0.9 and 1.2 on every axis. */
extern const RwV3d gFldUnitScales[4];        // 00683780

/* A loaded actor needs both the character data and its scene resource.
 * The field scaling and map cursor routines share this short-circuit check. */
static inline s32 K_FldUnit_HasResources(const FldUnit* unit)
{
    s32 ready = unit->genusBase != NULL;
    if (ready)
    {
        ready = unit->resrc != NULL;
    }
    return ready;
}

/* 1 when the party slot holds a loaded unit (character data and scene resource), else 0. Retail has an expanded copy
 * in each party scan (0x001d9350, 0x001d9510, 0x001d96e0, 0x001d9a50, 0x001dd91c): it clears the flag before it forms
 * the unit address, sets it after the two tests and then tests it as a value (`daddu $a1,$zero,$zero` ...
 * `addiu $a1,$zero,1; sltu $v0,$zero,$a1`). */
static inline s32 K_FldUnit_IsPcActive(s32 slot)
{
    return (gFldUnitsPc[slot].genusBase != NULL && gFldUnitsPc[slot].resrc != NULL) ? 1 : 0;
}

/* The same test on an encounter slot (0x001d1b60, 0x001d1c20). */
static inline s32 K_FldUnit_IsEcActive(s32 slot)
{
    return (gFldUnitsEc[slot].genusBase != NULL && gFldUnitsEc[slot].resrc != NULL) ? 1 : 0;
}

void K_FldUnit_DestroyPcMdl(s32 unitId);
FldUnit* K_FldUnit_FindFreePc();
void* K_FldUnit_LoadPcModel(s32 charId);
KwlnTask* Y_Misc_CreateNpcThinkProcTask(KwlnTask* parent, s8 slot, FldUnit* fieldUnit);
FldUnit* K_FldUnit_CreateReaper(u32 unused, const RwV3d* spawnPos);
void K_FldUnit_Destroy(FldUnit* unit);
void K_FldUnit_DestroyAllPc(void);
void K_FldUnit_DestroyAllEc(void);

void K_FldUnit_SuspendThinkTasks(void);
void K_FldUnit_CreatePcUnits(u16 entryId);
s32 K_FldUnit_SpawnEnemies(s32 targetCount);
FldUnitData* K_FldUnit_PickEnemySpawnMarker(s32 ordinal, s32 targetCount);
void K_FldUnit_PickPartySpawnMarkers(ResrcVecParam* output, u32 count);
s32 K_FldUnit_GetEnemyCount(void);
void K_FldUnit_RestorePcUnits(s32 isDungeon);
void K_FldUnit_CreateEcModels(void);
u32 K_FldUnit_AreAllEcModelsStreamed(void);
void K_FldUnit_RestoreEcUnits(void);
void K_FldUnit_ReleaseSceneRes(FldUnit* unit, s32 destroyModel);
void K_FldUnit_ReleasePcSceneRes(s32 includeHero);
void K_FldUnit_ReleaseEcSceneRes(s32 destroyModel);
void K_FldUnit_SetPcShadowsPaused(u32 value);
void K_FldUnit_HidePcModels(void);
void K_FldUnit_ShowPcModels(void);
u32 K_FldUnit_ArePcMarkerTasksDone(void);
void K_FldUnit_HideEcModels(void);
void K_FldUnit_ShowEcModels(void);
u32 K_FldUnit_AreEcMarkerTasksDone(void);
void K_FldObject_CreateModel(FldObject* object, const ResrcVecParam* source, u32 resourceId);
void K_FldObject_PlaceFloorObjects(void);
void K_FldObject_RecreateModels(void);
void K_FldObject_Destroy(FldObject* object);
ResrcVecParam* K_FldObject_PickSpawnMarker(s32 ordinal, s32 maxCount);
void K_FldDungeon_PlaceTeleportPad(void);
void K_FldUnit_RebuildEventGrid(void);
void* K_FldUnit_UpdateEnemyPopSchedulerTask(KwlnTask* task);
void K_FldUnit_DestroyEnemyPopSchedulerTask(KwlnTask* task);
KwlnTask* K_FldUnit_CreateEnemyPopSchedulerTask(KwlnTask* parent);
u32 K_FldUnit_IsEnemyPopReady(KwlnTask* task);
void K_FldUnit_SetEnemyPopPaused(KwlnTask* task, u32 value);
void K_FldUnit_SetEnemyPopHalted(KwlnTask* task, u32 value);
s32 K_FldUnit_GetReaperCountdownStage(KwlnTask* task);
s32 K_FldUnit_GetReaperSecondsRemaining(KwlnTask* task);
void K_FldUnit_ShortenReaperLimit(KwlnTask* task, s32 multiplier);
void K_FldUnit_SummonReaperNow(KwlnTask* task);
void* K_FldUnit_UpdateEnemyMaterialAnimTask(KwlnTask* task);
void K_FldUnit_DestroyEnemyMaterialAnimTask(KwlnTask* task);
KwlnTask* K_FldUnit_CreateEnemyMaterialAnimTask(KwlnTask* parent, Model* model);
void* K_FldUnit_UpdateBadstatCtlTask(KwlnTask* task);
void K_FldUnit_DestroyBadstatCtlTask(KwlnTask* task);
KwlnTask* K_FldUnit_CreateBadstatCtlTask(KwlnTask* parent, FldUnit* unit);
void K_FldUnit_DestroyPcBadstatTasks(void);
void K_FldUnit_LoadEnemyTable(void);

/* Existing callers use the auto-generated uppercase spellings. */
#define K_FldUnit_SuspendThinkTasks K_FldUnit_SuspendThinkTasks
#define K_FldUnit_SpawnEnemies K_FldUnit_SpawnEnemies
#define K_FldUnit_PickEnemySpawnMarker K_FldUnit_PickEnemySpawnMarker
#define K_FldUnit_PickPartySpawnMarkers K_FldUnit_PickPartySpawnMarkers
#define K_FldUnit_GetEnemyCount K_FldUnit_GetEnemyCount
#define K_FldUnit_SetPcShadowsPaused K_FldUnit_SetPcShadowsPaused
#define K_FldUnit_HidePcModels K_FldUnit_HidePcModels
#define K_FldUnit_ShowPcModels K_FldUnit_ShowPcModels
#define K_FldUnit_ArePcMarkerTasksDone K_FldUnit_ArePcMarkerTasksDone
#define K_FldUnit_HideEcModels K_FldUnit_HideEcModels
#define K_FldUnit_ShowEcModels K_FldUnit_ShowEcModels
#define K_FldUnit_AreEcMarkerTasksDone K_FldUnit_AreEcMarkerTasksDone
#define K_FldObject_CreateModel K_FldObject_CreateModel
#define K_FldObject_PlaceFloorObjects K_FldObject_PlaceFloorObjects
#define K_FldObject_RecreateModels K_FldObject_RecreateModels
#define K_FldObject_Destroy K_FldObject_Destroy
#define K_FldObject_PickSpawnMarker K_FldObject_PickSpawnMarker
#define K_FldDungeon_PlaceTeleportPad K_FldDungeon_PlaceTeleportPad
#define K_FldUnit_RebuildEventGrid K_FldUnit_RebuildEventGrid
#define func_001d32a0 func_001d32a0
#define func_001d36c0 func_001d36c0
#define func_001d36f0 func_001d36f0
#define K_FldUnit_IsEnemyPopReady K_FldUnit_IsEnemyPopReady
#define K_FldUnit_SetEnemyPopHalted K_FldUnit_SetEnemyPopHalted
#define K_FldUnit_GetReaperSecondsRemaining K_FldUnit_GetReaperSecondsRemaining
#define K_FldUnit_ShortenReaperLimit K_FldUnit_ShortenReaperLimit
#define K_FldUnit_SummonReaperNow K_FldUnit_SummonReaperNow
#define func_001d3a30 func_001d3a30
#define func_001d3c10 func_001d3c10
#define func_001d3c40 func_001d3c40
#define func_001d3ce0 func_001d3ce0
#define func_001d40b0 func_001d40b0
#define func_001d40e0 func_001d40e0
#define K_FldEnemy_InstallTable K_FldEnemy_InstallTable
void K_FldUnit_ResetPcModelSlots(void);

/* Collision mover animation exclusions during idle restoration. These are not universal clip IDs. */
enum FldActorAnimation {
    FLD_ANIM_ENEMY_STRIKE = 3,
    FLD_ANIM_PC_ATTACK = 4,
    FLD_ANIM_PC_KNOCKED_OUT = 21,
};

/* Field model FC_13; this is not another player character ID. */
enum FldCharacterModelId {
    FLD_CHAR_RYOJI_MODEL = 13,
};

#endif
