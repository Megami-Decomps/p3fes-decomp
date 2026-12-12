#ifndef K_DATA_H
#define K_DATA_H

#include "Utils.h"
#include "Kosaka/Field/k_field.h"

/* Procedure indices of the field scripts started with scrCreateTaskFromHeader / scrCreateTaskFromScriptMemory: each enumerator is the label of the
 * retail BF script's procedure table. */

// FUKA.BF (the support, Fuuka's script: K_Support_UpdateSupporterProcTask starts each procedure on its condition)
typedef enum FldSupportScriptProc
{
    FLDSUPPORT_PROC_DEAD = 0,         // support_dead
    FLDSUPPORT_PROC_DEATH_SIGN = 1,   // support_death_sign
    FLDSUPPORT_PROC_DEATH_COMING = 2, // support_death_coming
    FLDSUPPORT_PROC_SKILL_OFF = 3,    // support_skill_off
    FLDSUPPORT_PROC_HP_UNDER_30 = 4,  // support_hp_under30
    FLDSUPPORT_PROC_BADSTATE = 5,     // support_badstate
    FLDSUPPORT_PROC_HP_UNDER_60 = 6   // support_hp_under60
} FldSupportScriptProc;

// FIELD.BF (gFldScrMemory)
typedef enum FldFieldScriptProc
{
    FLDSCR_TBOX_GET = 0,           // field_tbox_get
    FLDSCR_DIED_IN_TARTAROS = 1,   // died_in_tartaros
    FLDSCR_ORDER_PARTY = 2,        // field_order_party (the party order menu: started on the Square press)
    FLDSCR_RETURN_TO_ENTRANCE = 3  // return_to_entrance (started after the camp portal item)
} FldFieldScriptProc;

// DUNGEONAT.BF (K_FldDungeon_GetScrMemory: dungeonat.bf / dungeonat_aegis.bf)
typedef enum FldDungeonScriptProc
{
    FLDDNG_PROC_UPSTAIR = 0,    // dng_upstair
    FLDDNG_PROC_ESCAPE = 1,     // dng_escape
    FLDDNG_PROC_FLOOR_INIT = 2  // dng_floor_init (started when a generated floor loads)
} FldDungeonScriptProc;

typedef struct Model Model;
typedef struct HCdvd HCdvd;
typedef struct ResrcNpcTalkA ResrcNpcTalkA;
typedef struct ResrcNpcTalkB ResrcNpcTalkB;

// 16 bytes
typedef struct FldDungeonFloorData
{
    u16 majorId;        // 0x00
    u16 minorId;        // 0x02
    s16 teleportChance; // 0x04. Percent chance of a teleport marker on the floor: K_FldDungeon_UpdateTask passes it as K_Field_CreateRootTask's teleportChance argument, stored as Field.teleportChance
    u8 minRooms;        // 0x06. Minimum room count the generated floor must have (K_Field_CreateRootTask's minRooms argument, stored as Field.dungeonMinRooms; the generator retries outside the range)
    u8 maxRooms;        // 0x07. Maximum room count of the generated floor (K_Field_CreateRootTask's maxRooms argument, stored as Field.dungeonMaxRooms)
    u32 fieldFlags;     // 0x08
    u8 blockId;         // 0x0c. Tartarus block id: K_Field_UpdateRootTask passes it to K_FldDungeon_RequestBlockScript, which loads field/script/dungeonat%02d.bf
    u8 effectId;        // 0x0d
    u8 pad_000e;          // 0x0e
    u8 pad_000f;          // 0x0f
} FldDungeonFloorData;

// 12 bytes. Spawn condition of a field NPC
typedef struct FldNpcCondition
{
    u32 type;  // 0x00. 1: always, 2: flag 'param' is set, 3: social link rank == 'param'
    u32 value; // 0x04. Result when the condition holds
    u32 param; // 0x08
} FldNpcCondition;

// Field NPC definition (partial)
typedef struct FldNpcDef
{
    u8 unused0000[0x6c];                  // 0x0000. unused: filled whole by file-record, never read
    s16 comuId; // 0x6c. Social link id
    u8 pad_006e[2];
    s32 unused0070;                       // 0x0070. unused: filled whole by file-record, never read
} FldNpcDef;

// 36 bytes. Model descriptor created while loading the field models
typedef struct FldModelDescriptor
{
    s32 sourceType;  // 0x00. 0: the record's own model, 1: an NPC talk record, 2: an NPC community record
    union {
        struct ResrcNpcTalkA* talkA;
        struct ResrcNpcTalkB* talkB;
    } source;        // 0x04. Selected by sourceType
    s32 recordIndex; // 0x08. Record of the .FBN file the model is placed by
    u8 pad_000c[0x04];
    u32 sourceIndex; // 0x10. Group of the community table (sourceType 2)
    void* unk_14;    // 0x14. Freed with the descriptor
    u8 pad_0018[0x04];
    void* unk_1c;    // 0x1c. Freed with the descriptor
    u8 pad_0020[0x04];
} FldModelDescriptor;

extern void* gFldScrMemory;
extern s32 gFldScrSize;
extern Model* gFldBaseMdl;
extern u32 gTraceCode;
extern struct ScrHeader* gFldFukaScript;      // 007ce220. field/script/fuka.bf, started by k_support for the party members

extern FldDungeonFloorData gFldDngFloorsData[500];

void K_Data_LoadFldMainScript();
void K_Data_LoadDngFloorsData(u32 scenarioMode);
void K_Data_CreateFldBaseMdl();
u32 K_Data_ChkFldBaseMdlStream(void);

/* Field resource loads: each requests one archive (K_Data_RequestPackData/8680/88d0) and polls or consumes it (K_Data_InstallPackData/8710/8960). */
HCdvd* K_Data_RequestPackData(void);
u32 K_Data_InstallPackData(HCdvd* request);
HCdvd* K_Data_RequestNmScript(void);
u32 K_Data_InstallNmScript(HCdvd* request);
HCdvd* K_Data_RequestNsScript(void);
u32 K_Data_InstallNsScript(HCdvd* request);
FldPackRecord* K_Data_FindCurrentPackRecord(void);
/* The first NPC talk record (ResrcNpcTalkA) of a group; those records follow the pack records. */
ResrcNpcTalkA* K_Data_GetNpcTalkGroup(u32 index);
void K_Data_ReleaseNmScript(void);
void K_Data_ReleaseNsScript(void);
void K_Data_LoadComuTable(void);
void K_Data_LoadNpcComuScript(void);
void K_Data_ReleasePackData(void);
/* Releases what a model descriptor owns. */
void K_Data_ReleaseModelDescriptor(FldModelDescriptor* descriptor);
/* The first record of a group of the NPC community table, and the record of a group that applies today. */
ResrcNpcTalkB* K_Data_GetEmptyComuRecord(u32 index);
ResrcNpcTalkB* K_Data_FindActiveComuRecord(ResrcNpcTalkB* group);
extern u32 sComuTableEmptyRecords;
/* The two startup-data load tasks (scenario mode 0 and 1); h_fileSetup's step tables start them. */
KwlnTask* K_Data_CreateReadStartupDataTask(KwlnTask* parent);
KwlnTask* K_Data_CreateReadStartupDataAnswerTask(KwlnTask* parent);

#endif