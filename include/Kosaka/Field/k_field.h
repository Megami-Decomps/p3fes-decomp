#ifndef K_FIELD_H
#define K_FIELD_H

#include "Utils.h"

typedef struct KwlnTask KwlnTask;
typedef struct HCdvd HCdvd;
typedef struct FldrcRes FldrcRes;
typedef struct Model Model;
typedef struct FldModelDescriptor FldModelDescriptor;
typedef struct FldPackHeader FldPackHeader;
typedef struct FldPackRecord FldPackRecord;

#define FIELD_RC_QUEUE_MAX 24
#define FIELD_RC_RES_MAX   9

/* Script phase of the field root (sFieldScriptPhase, read by script command 215 through K_Field_GetScriptPhase): the fNNN_NNN_init procedures
 * of the field scripts ask for it to know how far the field is set up. Values are the writes of K_Field_UpdateRootTask (state 3 -> 0, state 5 -> 3,
 * states 8 and 15 -> 1, state 11 -> 2). Medium: the names are what the root task has done at each write (w4-kfld; w4-kos called the same word
 * FldLoadStage: the two lanes agreed on these four values and kfld's names are used). The init procedures f006_001_init and
 * f006_003_init (procedures 0 and 2 of f006.bf, the first member of each F006_NNN.PAC, not the global FIELD.BF loaded by
 * K_Data_LoadFldMainScript) test 1, 2 and 3 only: 1 puts the camera focus on the hero, 2 starts the scene scripts once the scene is visible, 3 sets the
 * calendar decorations by date. */
typedef enum FldScriptPhase
{
    FLD_SCRIPT_PHASE_BEFORE_SCENE = 0, /* state 3: the field script is installed, the scene is not loaded yet */
    FLD_SCRIPT_PHASE_PARTY_READY = 1,  /* states 8 and 15: after K_FldUnit_SetupPcUnits and the camera set-up (the camera is on the hero) */
    FLD_SCRIPT_PHASE_STARTING = 2,     /* state 11: after the fade-in (H_Fade_IsFadeOutDone), before the pad and event tasks are created */
    FLD_SCRIPT_PHASE_SCENE_LOADED = 3  /* state 5: right after MT_Scene_TryLoadFinish */
} FldScriptPhase;

/* Index of Field::battleEffectTasks[10]: the 'DNG_BTL1 .. 10' effect tasks K_FldDungeon_CreateBattleEffectTasks creates from
 * field/btl_effect/btl_eff.pac. Each enumerator is the effect file's own name (the EPL strings of the pac); the uses are read from the code.
 * K_FldFrame_QueueEplSound takes the same index as its `value` argument. */
typedef enum FldBattleEffect
{
    FLDBATTLEEFFECT_ENCONT_N = 0, /* 'ENCONT_N.EPL' (30 frames): the strike effect on the hero / target in the ambush and swing states (K_FldEvent_UpdateFldEventTask), its frame counter times the battle fade */
    FLDBATTLEEFFECT_F_MOUDOK = 1, /* 'F_MOUDOK.EPL' (looping): K_FldUnit_UpdateBadstatCtlTask starts it on a party unit with status 0x80 (poison) and follows it (the file name: moudoku, deadly poison) */
    FLDBATTLEEFFECT_F_SAISEI = 2, /* medium: 'F_SAISEI.EPL' (60 frames): queued at the revived member's chest by Y_StParts_FollowerReviveMember (the file name: saisei, revival) */
    FLDBATTLEEFFECT_F_DAMEJI = 3, /* 'F_DAMEJI.EPL' (looping): started between the two fighters of a skirmish by K_Encount_UpdateBattleTask and stopped when it ends */
    FLDBATTLEEFFECT_F_SIBOU = 4,  /* 'F_SIBOU.EPL' (40 frames): the kill effect at a defeated enemy (K_Encount_UpdateBattleTask, the hero's direct kill) */
    FLDBATTLEEFFECT_F_HAKEN = 5,  /* medium: 'F_HAKEN.EPL' (30 frames): started 100 units above an enemy when its pursuit begins (case 0 of Y_StParts_UpdateEnePursuitMode and ...OpenField), with a sound: the cue that an enemy noticed the party (the file name: hakken, discovery) */
    FLDBATTLEEFFECT_F_KAIFKU = 6, /* 'F_KAIFKU.EPL' (40 frames): the heal effect on a party unit (K_Encount_UpdateBattleTask; Y_StParts_FollowerCureSelf / CureMember queue it) */
    FLDBATTLEEFFECT_AEGIS_MAZ = 7, /* 'AEGIS_MAZ.EPL' (8 frames): the Answer's weapon-hit effect at the weapon matrix */
    FLDBATTLEEFFECT_AEGIS_R = 8,  /* 'AEGIS_R.EPL' (20 frames): the Answer's strike effect at the enemy (rotated by 180 degrees), timed by K_FldFrame_GetEplSlotFrame >= 4 */
    FLDBATTLEEFFECT_IMPACT_F = 9  /* medium: 'IMPACT_F.EPL' (50 frames): no direct user in the recovered units */
} FldBattleEffect;

/* FieldDungeonCell::connections: the open sides of a generated floor cell (Y_Misc_PickFollowerDirection*, Y_Misc_ExpandFollowerPathSearch,
 * Y_StParts_ExpandEnePathSearch, the open-passage test of y_stparts.c, Y_Misc_RevealSmapCells: 1 -> row - 1, 2 -> column - 1, 4 -> row + 1, 8 -> column + 1).
 * The door bits of the same byte (the high nibble, copied from DungeonPatternCell::connections) follow as DUNGEON_CELL_DOOR_*. */
#define DUNGEON_CELL_OPEN_UP    0x01
#define DUNGEON_CELL_OPEN_LEFT  0x02
#define DUNGEON_CELL_OPEN_DOWN  0x04
#define DUNGEON_CELL_OPEN_RIGHT 0x08
/* The door bits: the high nibble of the connections byte of a dungeon pattern cell (DungeonPatternCell::connections; K_FldDungeon copies the byte into the
 * generated floor's FieldDungeonCell::connections). K_FldDungeon_FindPatternPlacement tests a pattern cell's edge side against the facing bit of the neighbour
 * (0x10 up row - 1, 0x20 left column - 1, 0x40 down row + 1, 0x80 right column + 1: the retail andi 0x40 / 0x10 / 0x80 / 0x20 of the edge tests, in the
 * same up / left / down / right order as the open bits above). */
#define DUNGEON_CELL_DOOR_UP    0x10
#define DUNGEON_CELL_DOOR_LEFT  0x20
#define DUNGEON_CELL_DOOR_DOWN  0x40
#define DUNGEON_CELL_DOOR_RIGHT 0x80

/* FieldDungeonCell::patternId of the two cells the field AI treats specially. Stairs block (medium): the cell the floor's stairs sit in
 * (the follower and enemy path code of y_misc.c / y_stparts.c tests for it; Y_Misc_UpdateSmapDrawProcTask draws the stairs marker for it).
 * Exit (medium, name provisional): the follower path code refuses such a neighbour (Y_NpcCellBlocked) and K_FldDungeon's layout counts cells
 * of this pattern as `exits` and fails with fewer than 2: a floor exit of some kind, to be settled by the dungeon lane. */
#define DUNGEON_CELL_PATTERN_EXIT          4
#define DUNGEON_CELL_PATTERN_STAIRS_BLOCK  8

typedef struct FieldDungeonCell
{
    u8 occupied;       // 0x00
    u8 placed;         // 0x01
    u8 patternId;      // 0x02
    u8 pad_0003;         // 0x03
    u16 resourceId;    // 0x04
    u8 direction;      // 0x06
    u8 width;          // 0x07
    u8 height;         // 0x08
    u8 roomId;         // 0x09
    s8 elevation;      // 0x0a
    u8 connections;    // 0x0b
    u32 markerId;      // 0x0c. Id of the type-18 marker resource of this corner cell (-1: none); K_FldDungeon_GetCellMarkerPos looks it up
} FieldDungeonCell;

// 4 bytes. Map (major/minor id) waiting to be loaded by k_fldrc
typedef struct FieldRcQueueEntry
{
    u16 majorId; // 0x00
    u16 minorId; // 0x02
} FieldRcQueueEntry;

// 32 bytes. Header of a "field/pack" file; the records follow
struct FldPackHeader
{
    u32 recordCount; // 0x00
    u8 pad_0004[0x1c];
};

// 32 bytes
struct FldPackRecord
{
    u16 month;     // 0x00. Month of the record's date; 0xffff for an empty record
    u16 day;       // 0x02. Day of the month
    u16 timeOfDay; // 0x04. Time-of-day limit on that date (compared with datGetTime() & 0xff)
    u8 pad_0006[2];
    s32 flagId;  // 0x08. -1: none
    u32 talkIndex; // 0x0c. Group of NPC talk records (K_Data_GetNpcTalkGroup) that goes with this record
    u8 pad_0010[0x10];
};

// 44 bytes. One record of the field's hit table ("field/table/hXXX_YYY.bin"); the field hit resources index it
typedef struct FldHitRecord
{
    s32 requiredFlags[3];   // 0x00. Every flag listed must be set for the hit to be active (-1: unused)
    u8 mode;                // 0x0c. 1: only reacts when the point picked by 'areaPoint' is in view
    u8 showPrompt;          // 0x0d
    u16 bgmId;              // 0x0e
    u16 scriptIndex;        // 0x10. Script procedure to run; 0xffff: play the npc animation instead
    u16 destMajorId;        // 0x12
    u16 destMinorId;        // 0x14
    u16 destEntry;          // 0x16
    u16 npcResId;           // 0x18. Npc resource whose animation the hit plays
    u16 npcAnimId;          // 0x1a
    s32 soundId;            // 0x1c. -1: none
    s32 areaPoint;          // 0x20. 0: center, 1: vertices 0-1, 2: vertices 0-2, 3: vertices 2-3, 4: vertices 1-3
    u8 unused0024[0x08];                  // 0x0024. unused: filled whole by file-record, never read
} FldHitRecord;
typedef char FldHitRecordSizeCheck[(sizeof(FldHitRecord) == 0x2c) ? 1 : -1];

/* FldHitRecord::areaPoint: the point the area name popup is anchored to, the hit volume's center or the mean of two of its vertices (the quad's vertex
 * order is not known, so the names say only which two vertices). */
typedef enum FldHitAreaPoint
{
    FLDHIT_AREA_POINT_CENTER = 0,
    FLDHIT_AREA_POINT_VERTICES_01 = 1,
    FLDHIT_AREA_POINT_VERTICES_02 = 2,
    FLDHIT_AREA_POINT_VERTICES_23 = 3,
    FLDHIT_AREA_POINT_VERTICES_13 = 4
} FldHitAreaPoint;

// 4636 bytes
typedef struct Field
{
    KwlnTask* rootTask;      // 0x00
    KwlnTask* cameraCtlTask; // 0x04
    KwlnTask* eventTask;     // 0x08
    KwlnTask* playerPadTask; // 0x0c
    KwlnTask* effectSoundTask; // 0x10. Queues field effect sounds
    u32 mapObjectsEnabled; // 0x14. Passed as the enable argument for mapTask
    KwlnTask* mapTask;     // 0x18. Task whose work data is read by the smap/lmap code
    KwlnTask* transWallTask; // 0x1c. Dungeon transparent-wall control task (K_FldDungeon_CreateTransWallCtlTask); the task argument of K_FldDungeon_SetTransWallCollisionTask
    KwlnTask* supporterTask; // 0x20. Supporter process task (K_Support_CreateSupporterProcTask); the task argument of K_Support_SetPeriodicDisabled
    KwlnTask* reaperTask;   // 0x24. Task of the Reaper countdown (K_FldUnit_CreateEnemyPopSchedulerTask)
    KwlnTask* partyPanelTask; // 0x28. Party panel draw process task (h_permixefcCreatePartyPanelDrawProcTask); shown/hidden per character by h_permixefcSetPartyPanelVisible / h_permixefcSetPartyPanelMode, destroyed in K_FldEvent_UpdateFldEventTask
    KwlnTask* areaPanelTask; // 0x2c. Area (location label) panel draw task (h_permixefcCreateAreaPanelDrawProcTask, created by the field root); shown / hidden with h_permixefcSetAreaPanelVisible, its label set with h_permixefcSetAreaPanelLabel
    u8 pad_0030[0x04];
    s32 fldHidden;             // 0x34
    u32 flags38;            // 0x38
    u8 dungeonStartX;       // 0x3c
    u8 dungeonStartY;       // 0x3d
    u8 dungeonTargetX;      // 0x3e
    u8 dungeonTargetY;      // 0x3f
    u8 dungeonStartDirection;  // 0x40
    u8 dungeonTargetDirection; // 0x41
    u8 dungeonMinRooms;     // 0x42
    u8 dungeonMaxRooms;     // 0x43
    u16 teleportChance;     // 0x44. Percent chance of a teleport marker on a dungeon floor (100 when K_Scene_IsBossFloor is 1)
    u8 pad_0046[2];
    FieldDungeonCell dungeonCells[16][16]; // 0x48
    void* fieldBuffer;                          // 0x1048. Copy of the field BF, not the PAC
    s32 fieldBufferSize;                        // 0x104c
    u8 pad_1050[0x04];
    KwlnTask* voiceAfsLoadTask;                    // 0x1054
    u32 rcLoadState;                            // 0x1058
    s32 rcQueueCount;                           // 0x105c
    FieldRcQueueEntry rcQueue[FIELD_RC_QUEUE_MAX]; // 0x1060
    u32 modelCount;                             // 0x10c0. Field models being loaded
    Model** models;                             // 0x10c4
    FldModelDescriptor* modelMeta;              // 0x10c8
    HCdvd* dungeonDataRequest;                 // 0x10cc. .MAP, reused for .HBN
    u8 pad_10d0[4];
    KwlnTask* unitTasksPc[4];                      // 0x10d4 // Provisional name: no writer anywhere in the tree and never non-zero in the 159 field-trace runs the proposer logged, so which task kind is stored per unit is unknown; the PC / EC split is inferred from the array sizes 4 / 24
    KwlnTask* unitTasksEc[0x18];                   // 0x10e4 // Provisional name: as unitTasksPc: the task kind and the per-enemy indexing are inferred from the array sizes only
    s32 tableCount;                             // 0x1144. Number of 0x2c-byte records in 'tableData'
    FldHitRecord* tableData;                    // 0x1148. "field/table/hXXX_YYY.bin"
    void* nsScript;                             // 0x114c. "field/script/nsXXX_YYY.bf"
    s32 nsScriptSize;                           // 0x1150
    void* nmScript;                             // 0x1154. "field/script/nmXXX_YYY.bmd"
    FldPackHeader* packData;                    // 0x1158. Loaded "field/pack" file
    u32 packCount;                              // 0x115c. Number of records in the pack
    FldPackRecord* packRecords;                 // 0x1160. First record (after the 0x20-byte header)
    FldPackRecord* packEnd;                     // 0x1164. One past the last record
    s32 rcResCount;                             // 0x1168
    FldrcRes* rcRes[FIELD_RC_RES_MAX];          // 0x116c
    u8 pad_1190[0x5c];
    Model* dungeonModels[2];                    // 0x11ec. Dungeon model variants
    KwlnTask* battleEffectTasks[10]; // 0x11f4. DNG_BTL1 through DNG_BTL10
} Field;
typedef char FieldSizeCheck[(sizeof(Field) == 0x121c) ? 1 : -1];

// 104 bytes. Task data for "field root" task
typedef struct FldRootWork
{
    u32 state;                    // 0x00
    u32 fadeInHold;               // 0x04. 1 holds the field root before it removes NOW LOADING / fades in (states 7 and 10): K_Field_SetFadeInHold sets it, the dungeon task holds it for the block title card
    u32 shouldShutdown;           // 0x08
    s32 eventId;                  // 0x0c. Event id handed to the event reader evtPMFileReaderCreateTask(eventId, variantId, subVariantId, useAllocatedTables) by K_Field_CreateRootTask (its param11); stored only, never read back
    u16 majorId;                  // 0x10
    u16 minorId;                  // 0x12
    u16 entryId;                  // 0x14. Entry marker the party arrives at: K_FldUnit_CreatePcUnits looks for the RESRC_TYPE_14 marker whose id matches
    u8 pad_0016[2];
    s16 fieldVariant;                   // 0x18
    s16 altMinorId;               // 0x1a. Alternate minor id of the field (MINORID, or MINORID + 100..700 for time of day and season): the event reader's out value, K_Field_CreateRootTask's last field parameter or K_Fldrc_GetAltMinorId; handed to MT_Scene_SetAltMinorId (MtScene.altMinorId), returned by K_Field_GetAltMinorId
    u8 pad_001c[8];
    u32 tableRequest;             // 0x24. "field/table/hXXX_XXX.bin" request (K_FldEvent_RequestTableData), 1 when it is not needed
    HCdvd* scriptRequest;         // 0x28. Loose BF request, NULL if absent, HCDVD_REQUEST_ARCHIVE for a field PAC
    HCdvd* blockScriptRequest;    // 0x2c. Dungeon block script (K_FldDungeon_RequestBlockScript)
    u8 pad_0030[8];
    KwlnTask* sceneResource;      // 0x38. Event reader task (evtPMFileReaderCreateTask); 0 for a plain field
    KwlnTask* transitionTask;     // 0x3c
    KwlnTask* loadRequest;        // 0x40. Script task of the field scripts being loaded
    KwlnTask* nowLoadingTask;     // 0x44. The NOW LOADING icon task (nowLoadingCreateTask)
    KwlnTask* spawnTask;          // 0x48
    u16 transitionMajorId;        // 0x4c
    u16 transitionMinorId;        // 0x4e
    u16 transitionEntryId;        // 0x50. Entry marker of the transition: K_Field_RequestTransition's last argument, handed on as the entry of the next field
    u16 transitionFieldVariant;                   // 0x52
    u16 transitionAltMinorId;                   // 0x54
    u8 pad_0056[0x12];
} FldRootWork;
typedef char FldRootWorkSizeCheck[(sizeof(FldRootWork) == 0x68) ? 1 : -1];

void K_Field_Init();
Field* K_Field_Get(void);

void K_Field_SetShouldShutdown(KwlnTask* fldRootTask, u32 shouldShutdown);
u16 K_Field_GetMajorId(KwlnTask* fldRootTask);
u16 K_Field_GetMinorId(KwlnTask* fldRootTask);

u16 K_Field_GetFieldVariant(KwlnTask* task);
u16 K_Field_GetAltMinorId(KwlnTask* task);

u32 K_Field_GetScriptPhase(void);

/* The small-map scale changes at the first two-by-two pattern ID. */
enum DungeonCellPatternBound {
    DUNGEON_CELL_PATTERN_FIRST_2X2 = 5,
};

/* FieldDungeonCell.patternId, distinct from the placement table slot and the tile ID. */
enum DungeonCellPattern {
    DUNGEON_CELL_PATTERN_FOUR_WAY = 3,
};

/* Field.flags38: include the FPC pack in the field resource queue. */
#define FIELD_FLAG_QUEUE_FPC 0x80000000u
#define FIELD_FLAG_SKIP_ROOM_MARGIN 0x1 // Provisional name: Single arrangement gate; writer meaning unresolved.

/* Field.rcLoadState. */
enum FldrcLoadState {
    FLDRC_LOAD_POLL_PAYLOADS = 2,
    FLDRC_LOAD_FINISH_MODELS = 3,
    FLDRC_LOAD_REQUEST_PACK_AND_SCRIPTS = 4,
    FLDRC_LOAD_INSTALL_SCRIPTS_REQUEST_FBN = 5,
    FLDRC_LOAD_START_NPC_MODELS = 6,
    FLDRC_LOAD_PLACE_NPCS_REQUEST_HBN = 7,
    FLDRC_LOAD_READ_HBN = 8,
    FLDRC_LOAD_APPLY_ENV_REQUEST_CAMERA = 9,
    FLDRC_LOAD_READ_CAMERA = 10,
    FLDRC_LOAD_RELOAD_REQUEST_FBN = 30,
    FLDRC_LOAD_RELOAD_START_NPCS = 31,
    FLDRC_LOAD_RELOAD_PLACE_NPCS = 32,
    FLDRC_LOAD_RELOAD_REQUEST_ENV = 40,
    FLDRC_LOAD_RELOAD_APPLY_ENV = 41,
    FLDRC_LOAD_FINISH = 999,
};

/* FldRootWork.state. */
enum FldRootState {
    FLDROOT_STATE_READ_EVENT_FIELD = 0, // Provisional name: This names the first operation, not a confirmed label for the entire step.
    FLDROOT_STATE_WAIT_SOUND_AND_EFFECTS = 1, // Provisional name: The name summarizes several waits in a fall-through chain.
    FLDROOT_STATE_WAIT_FIELD_PACK = 2,
    FLDROOT_STATE_INSTALL_FIELD_SCRIPT = 3,
    FLDROOT_STATE_LOAD_SCENE = 4,
    FLDROOT_STATE_WAIT_SCENE_LOADED = 5,
    FLDROOT_STATE_CREATE_CAMERA_AND_PC_UNITS = 6,
    FLDROOT_STATE_SETUP_PC_UNITS = 7,
    FLDROOT_STATE_START_PARTY_READY_SCRIPT = 8,
    FLDROOT_STATE_CREATE_FIELD_TASKS = 9,
    FLDROOT_STATE_WAIT_READY_FADE_IN = 10,
    FLDROOT_STATE_START_FIELD_SCRIPT = 11,
    FLDROOT_STATE_START_CONTROL = 12,
    FLDROOT_STATE_RUNNING = 13, // Provisional name: State 13 polls shutdown but ordinary sustained player control in this state has not been shown.
    FLDROOT_STATE_WAIT_EVENT_SCENE = 14,
    FLDROOT_STATE_SETUP_PC_AFTER_EVENT = 15,
    FLDROOT_STATE_WAIT_SCRIPT_AFTER_EVENT = 16,
    FLDROOT_STATE_FADE_OUT_CHANGE_SEQ = 17,
    FLDROOT_STATE_STOP = 18,
};

#endif