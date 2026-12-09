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

typedef struct FieldDungeonCell
{
    u8 occupied;       // 0x00
    u8 placed;         // 0x01
    u8 patternId;      // 0x02
    u8 unk_03;         // 0x03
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
    u8 unk_04[0x1c];
};

// 32 bytes
struct FldPackRecord
{
    u16 month;     // 0x00. Month of the record's date; 0xffff for an empty record
    u16 day;       // 0x02. Day of the month
    u16 timeOfDay; // 0x04. Time-of-day limit on that date (compared with datGetTime() & 0xff)
    u8 unk_06[2];
    s32 flagId;  // 0x08. -1: none
    u32 talkIndex; // 0x0c. Group of NPC talk records (K_Data_GetNpcTalkGroup) that goes with this record
    u8 unk_10[0x10];
};

// 44 bytes. One record of the field's hit table ("field/table/nXXX_YYY.bin"); the field hit resources index it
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
    u8 unk_24[0x08];
} FldHitRecord;
typedef char FldHitRecordSizeCheck[(sizeof(FldHitRecord) == 0x2c) ? 1 : -1];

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
    KwlnTask* partyPanelTask; // 0x28. Party panel draw process task (h_permixefcCreatePartyPanelDrawProcTask); shown/hidden per character by func_0018c0c0 / func_0018bee0, destroyed in K_FldEvent_UpdateFldEventTask
    KwlnTask* areaPanelTask; // 0x2c. Area (location label) panel draw task (h_permixefcCreateAreaPanelDrawProcTask, created by the field root); shown / hidden with func_0018eb30, its label set with func_0018e5c0
    u8 unk_30[0x04];
    s32 unk_34;             // 0x34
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
    u8 unk_46[2];
    FieldDungeonCell dungeonCells[16][16]; // 0x48
    void* fieldBuffer;                          // 0x1048. Loaded field archive
    s32 fieldBufferSize;                        // 0x104c
    u8 unk_1050[0x04];
    KwlnTask* bgmStreamTask;                    // 0x1054
    u32 rcLoadState;                            // 0x1058
    s32 rcQueueCount;                           // 0x105c
    FieldRcQueueEntry rcQueue[FIELD_RC_QUEUE_MAX]; // 0x1060
    u32 modelCount;                             // 0x10c0. Field models being loaded
    Model** models;                             // 0x10c4
    FldModelDescriptor* modelMeta;              // 0x10c8
    HCdvd* dungeonDataRequest;                 // 0x10cc. .MAP, reused for .HBN
    u8 unk_10d0[4];
    KwlnTask* unk_10d4[4];                      // 0x10d4
    KwlnTask* unk_10e4[0x18];                   // 0x10e4
    s32 tableCount;                             // 0x1144. Number of 0x2c-byte records in 'tableData'
    FldHitRecord* tableData;                    // 0x1148. "field/table/nXXX_YYY.bin"
    void* nsScript;                             // 0x114c. "field/script/nsXXX_YYY.bf"
    s32 nsScriptSize;                           // 0x1150
    void* nmScript;                             // 0x1154. "field/script/nmXXX_YYY.bmd"
    FldPackHeader* packData;                    // 0x1158. Loaded "field/pack" file
    u32 packCount;                              // 0x115c. Number of records in the pack
    FldPackRecord* packRecords;                 // 0x1160. First record (after the 0x20-byte header)
    FldPackRecord* packEnd;                     // 0x1164. One past the last record
    s32 rcResCount;                             // 0x1168
    FldrcRes* rcRes[FIELD_RC_RES_MAX];          // 0x116c
    u8 unk_1190[0x5c];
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
    u8 reserved16[2];
    s16 unk_18;                   // 0x18
    s16 altMinorId;               // 0x1a. Alternate minor id of the field (MINORID, or MINORID + 100..700 for time of day and season): the event reader's out value, K_Field_CreateRootTask's last field parameter or K_Fldrc_GetAltMinorId; handed to MT_Scene_SetAltMinorId (MtScene.altMinorId), returned by K_Field_GetAltMinorId
    u8 unk_1c[8];
    u32 tableRequest;             // 0x24. "field/table/hXXX_XXX.bin" request (K_FldEvent_RequestTableData), 1 when it is not needed
    void* scriptRequest;          // 0x28. "field/script/fXXX.bf" request (K_VPad_RequestFieldScript), 1 when it is not needed
    HCdvd* blockScriptRequest;    // 0x2c. Dungeon block script (K_FldDungeon_RequestBlockScript)
    u8 unk_30[8];
    KwlnTask* sceneResource;      // 0x38. Event reader task (evtPMFileReaderCreateTask); 0 for a plain field
    KwlnTask* transitionTask;     // 0x3c
    KwlnTask* loadRequest;        // 0x40. Script task of the field scripts being loaded
    KwlnTask* nowLoadingTask;     // 0x44. The NOW LOADING icon task (nowLoadingCreateTask)
    KwlnTask* spawnTask;          // 0x48
    u16 transitionMajorId;        // 0x4c
    u16 transitionMinorId;        // 0x4e
    u16 transitionEntryId;        // 0x50. Entry marker of the transition: K_Field_RequestTransition's last argument, handed on as the entry of the next field
    u16 unk_52;                   // 0x52
    u16 unk_54;                   // 0x54
    u8 unk_56[0x12];
} FldRootWork;
typedef char FldRootWorkSizeCheck[(sizeof(FldRootWork) == 0x68) ? 1 : -1];

void K_Field_Init();
Field* K_Field_Get(void);

void K_Field_SetShouldShutdown(KwlnTask* fldRootTask, u32 shouldShutdown);
u16 K_Field_GetMajorId(KwlnTask* fldRootTask);
u16 K_Field_GetMinorId(KwlnTask* fldRootTask);

u16 func_001bab40(KwlnTask* task);
u16 K_Field_GetAltMinorId(KwlnTask* task);

u32 K_Field_GetScriptPhase(void);

#endif