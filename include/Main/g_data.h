/*This file is horrible*/

#ifndef G_DATA_H
#define G_DATA_H

#include "Main/Battle/Data/datUnit.h"
#include "Main/datAuxData.h"
#include "Main/campDataBridge.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Main/Battle/Data/datPersona.h"
#include "datCalendar.h"
#include "comuSasoiData.h"
#include "Main/datSocialLink.h"
#include "pcId.h"
#include "g_flags.h"
#include "Main/datPairKey.h"
#include "Main/datShopStockResult.h"
#include "rw/std/stddef.h"

#define MAX_CHARACTER_LEVEL 99

#define SOCIAL_STAT_MIN_POINT 0
#define SOCIAL_STAT_MAX_POINT 999

typedef enum
{
    SCENARIO_MODE_JOURNEY,
    SCENARIO_MODE_ANSWER
} ScenarioMode; 

typedef enum
{
    ARCANA_00,
    ARCANA_FOOL,
    ARCANA_MAGICIAN,
    ARCANA_PRIESTESS,
    ARCANA_EMPRESS,
    ARCANA_EMPEROR,
    ARCANA_HIERORPHTANT,
    ARCANA_LOVERS,
    ARCANA_CHARIOT,
    ARCANA_JUSTICE,
    ARCANA_HERMIT,
    ARCANA_FORTUNE,
    ARCANA_STRENGTH,
    ARCANA_HANGED_MAN,
    ARCANA_DEATH,
    ARCANA_TOWER,
    ARCANA_STAR,
    ARCANA_MOON,
    ARCANA_SUN,
    ARCANA_JUDGMENT,
    ARCANA_AEON,
    ARCANA_17,
    ARCANA_18,
    ARCANA_19,
    ARCANA_1A,
    ARCANA_1B,
    ARCANA_1C,
    ARCANA_1D,
    ARCANA_1E,
    ARCANA_1F,
} Arcanas;

typedef enum
{
    SOCIAL_LINK_NONE = -1,
    SOCIAL_LINK_SEES,
    SOCIAL_LINK_KENJI,
    SOCIAL_LINK_HIDETOSHI = 4,
    SOCIAL_LINK_OLD_COUPLE,
    SOCIAL_LINK_YUKARI,
    SOCIAL_LINK_FUUKA,
    SOCIAL_LINK_MITSURU,
    SOCIAL_LINK_AIGIS,
    SOCIAL_LINK_YUKO,
    SOCIAL_LINK_CHIHIRO,
    SOCIAL_LINK_KAZUSHI_TRACK,
    SOCIAL_LINK_KAZUSHI_KENDO,
    SOCIAL_LINK_KAZUSHI_SWIM,
    SOCIAL_LINK_MAYA = 16,
    SOCIAL_LINK_KEISUKE_PHOTO,
    SOCIAL_LINK_KEISUKE_ART,
    SOCIAL_LINK_KEISUKE_MUSIC,
    SOCIAL_LINK_MAIKO = 21,
    SOCIAL_LINK_PHAROS,
    SOCIAL_LINK_BEBE,
    SOCIAL_LINK_TANAKA,
    SOCIAL_LINK_MUTATSU,
    SOCIAL_LINK_MAMORU,
    SOCIAL_LINK_NOZOMI,
    SOCIAL_LINK_AKINARI,
    SOCIAL_LINK_NYX_TEAM,
} PlayerSocialLink;

typedef enum
{
    PHYSICAL_CONDITION_GOOD,
    PHYSICAL_CONDITION_UNK1, // not in final game 
    PHYSICAL_CONDITION_GREAT,
    PHYSICAL_CONDITION_TIRED,
    PHYSICAL_CONDITION_UNK2, // not in final game 
    PHYSICAL_CONDITION_SICK
} CharacterPhysicalCondition;

typedef enum
{
    AI_TACTIC_ACT_FREELY = 1,
    AI_TACTIC_KNOCK_DOWN,
    AI_TACTIC_ATTACK_FALLEN,
    AI_TACTIC_FULL_ASSAULT,
    AI_TACTIC_HEAL_SUPPORT,
    AI_TACTIC_CONSERVE_SP,
    AI_TACTIC_ASSIGN_TARGET,
    AI_TACTIC_SAME_TARGET,
    AI_TACTIC_STAND_BY,
    AI_TACTIC_ORGIA_MODE,
    AI_TACTIC_MAX
} AiTactic;

typedef enum
{
    EQUIPMENT_TYPE_WEAPON,
    EQUIPMENT_TYPE_ARMOR,
    EQUIPMENT_TYPE_BOOTS,
    EQUIPMENT_TYPE_ACCESSORY
} EquimentTypes;

typedef enum
{
    WEAPON_TYPE_1H_SWORD,
    WEAPON_TYPE_2H_SWORD,
    WEAPON_TYPE_AXE,
    WEAPON_TYPE_FIST,
    WEAPON_TYPE_SPEAR,
    WEAPON_TYPE_KNIFE,
    WEAPON_TYPE_BOW,
    WEAPON_TYPE_GUN
} WeaponTypes;

// 6 bytes
typedef struct DatSocial
{
    s16 academicPoint;
    s16 charmPoint;
    s16 couragePoint;
} DatSocial;

// 6 bytes
typedef struct DatPhysical
{
    u16 physicalCondition; // See enum CharacterPhysicalCondition
    u16 fatigueCounter;    // if 0, character will become tired
    u16 oldFatigueCounter; // value before entering tartarus
} DatPhysical;

// 16 bytes
typedef struct DatHeroEquipment
{
    s16 equipmentsIdx[4];     // See enum EquipmentTypes to access each idx
    DatEquipment* equipments; // 00836794 -> 010c15f0
    u16* itemCounts;          // 00836798 -> 010c2d90. Stock of each consumable item id from 4000 (300 entries)
} DatHeroEquipment;

typedef struct DatHeroPersona
{
    s16 equippedPersona;         // 0 to 11
    DatPersonaWork personas[12];
} DatHeroPersona;

// 0x52c bytes. datInitSocialLink clears 0x508 bytes beginning at +0x14.
typedef struct DatHeroStatus
{
    DatSocial socialStats;       // 0x00
    u32 nextExp;                 // 0x08
    DatPhysical physicalState;   // 0x0c
    u8 unk_12[2];
    DatSocialLinkBlock socialLink; // 0x14. 0x508 bytes
    u8 unk_51c[0x10];
} DatHeroStatus;

// 4 bytes. Count of one item kind of a pc id in the 0x100.. range
typedef struct DatPcEquipPair
{
    u16 id;
    u16 value;
} DatPcEquipPair;

// 868 bytes
typedef struct DatPc
{
    s32 unk_00;
    DatUnit unit;
    DatSocial socialStats;
    u8 unkData1[0x06];
    DatPhysical physicalState;
    u8 unk_52[2];               // pad: equipmentsIdx is at DatPc+0x54
    s16 equipmentsIdx[4];       // always 0, 1, 2, 3
    DatEquipment equipments[4]; // 0x5c
    DatPcEquipPair itemSlots[12];    // 0xac. {item id, count} of the consumables the pc carries (ids 4001..0x107f)
    DatPersonaWork persona;
    u32 slotFlags[8];                // 0x110. Bit 0 per equipment slot
    DatEquipment savedEquipments[4]; // 0x130
    DatEquipment altEquipments[4];   // 0x180
    u8 unk_1d0[0x140];
    DatPcEquipPair equipPairs[20];   // 0x310. Item counts of the pc id in the 0x100.. range, searched by id, a zero id is a free slot
    u32 unk_360;
} DatPc;

// 4 bytes. Calendar slot record in DatGlobal (+0x4518)
typedef struct DatCalendarSlot
{
    s16 value;   // 0x00
    s16 counter; // 0x02
} DatCalendarSlot;

DatSocialLinkDate* FUN_0017ae30(s32 index);
s32 FUN_0017d2e0(u16 id);

typedef struct DatCalendarEventName
{
    char text[0x20];
} DatCalendarEventName;

extern const DatCalendarEventName* gDatCalendarEventNames[0x23];

typedef struct DatGlobal
{
    s8 heroName[0x24];              // 00836200. Two 0x12 character names
    DatUnit heroUnit;               // 00836224
    DatHeroStatus heroStatus;       // 00836260
    DatHeroEquipment heroEquip;     // 0083678c
    CalendarWork calendarWork;      // 0083679c. Calendar fields and the 256 social link dates
    DatHeroPersona heroPersona;     // 00836ba8
    DatPersonaWork compendium[256]; // 00836e1c
    u32 flags[FLG_ARR_SIZE];        // 0083a21c. See g_flags.h.
    s32 auxData[128];               // 0083a4dc
    s32 heroMoney;                  // 0083a6dc
    s16 partyIds[4];                // 0083a6e0
    u32 totalBtl;                   // 0083a6e8
    u32 savedFldMajorId;            // 0083a6ec
    u32 savedFldMinorId;            // 0083a6f0
    u32 savedDungeonFloor;          // 0083a6f4
    u32 scenarioIndex;              // 0083a6f8. Index into gCalendarScenarioTable (read by FUN_0017d810, set by func_0017d820; datCalendar.c adds one when a scenario action finishes and the debug pad steps it by one); saved as memory card chunk 0x24 (4 bytes)
    u8 unk_44fc[0x1c];              // 0083a6fc
    DatCalendarSlot calendarSlots[4]; // 0083a718
    u8 unk_4528[8];                 // 0083a728
    u32 pairCounterSeq;             // 0083a730
    DatPairCounter pairCounters[0x20]; // 0083a734
    FclShopStockResult shopStockHistory[18]; // 0083a834. Nine current/previous pairs
    u32 charIdBits[11];             // 0083a8c4. One bit per character id (0..351): FUN_0017b1e0 sets it, FUN_0017b220 clears it
    u32 personaSlotBits[0x6a];      // 0083a8f0. One bit per persona (0x150) and slot (10): index persona * 10 + slot
} DatGlobal;

typedef char DatGlobal_shopStockHistory_at_0x4634[
    offsetof(DatGlobal, shopStockHistory) == 0x4634 ? 1 : -1];
typedef char DatGlobal_charIdBits_at_0x46c4[offsetof(DatGlobal, charIdBits) == 0x46c4 ? 1 : -1];
typedef char DatGlobal_size_must_be_0x4898[sizeof(DatGlobal) == 0x4898 ? 1 : -1];

// 0x28 bytes. Resource table entry for ids 0 to 999
typedef struct DatResource0
{
    u16 rankTable;    // 0x00. Index of the rank weights for the random roll
    u8 unk_02[0x02];  // 0x02
    u32 type;         // 0x04
    u16 firstStat;    // 0x08
    u16 statTable;    // 0x0a. Index of the stat roll range table
    u16 secondStat;   // 0x0c
    u16 secondStatTable; // 0x0e
    u8 unk_10[0x04];  // 0x10
    u16 tableIndex;   // 0x14
    u8 unk_16[0x0a];  // 0x16
    u16 upgradeRating; // 0x20
    u16 value;        // 0x22
    u8 unk_24[4];     // 0x24
} DatResource0;

// 0x20 bytes. Resource table entry for ids 1000 to 1999
typedef struct DatResource1
{
    u16 rankTable;    // 0x00. Index of the rank weights for the random roll
    u8 unk_02[0x02];  // 0x02
    u32 type;         // 0x04
    u16 stat;         // 0x08
    u16 statTable;    // 0x0a. Index of the stat roll range table
    u16 tableIndex;   // 0x0c
    u8 unk_0e[0x08];  // 0x0e
    u16 upgradeRating; // 0x16
    u16 value;        // 0x18
    u8 unk_1a[6];     // 0x1a
} DatResource1;

// 0x20 bytes. Resource table entry for ids 2000 to 2999
typedef struct DatResource2
{
    u16 rankTable;    // 0x00. Index of the rank weights for the random roll
    u8 unk_02[0x02];  // 0x02
    u32 type;         // 0x04
    u16 stat;         // 0x08
    u16 statTable;    // 0x0a. Index of the stat roll range table
    u16 tableIndex;   // 0x0c
    u8 unk_0e[0x08];  // 0x0e
    u16 upgradeRating; // 0x16
    u16 value;        // 0x18
    u8 unk_1a[6];     // 0x1a
} DatResource2;

// 0x24 bytes. Resource table entry for ids 3000 to 3999
typedef struct DatResource3
{
    u32 type;         // 0x00
    s16 strength;     // 0x04. Stat bonus of the equipment
    s16 endurance;    // 0x06
    s16 magic;        // 0x08
    s16 agility;      // 0x0a
    s16 luck;         // 0x0c
    u8 unk_0e[0x06];  // 0x0e
    u16 upgradeRating; // 0x14
    u16 value;        // 0x16
    u8 unk_18[0x0c];  // 0x18
} DatResource3;

typedef char DatResource0_size_must_be_0x28[sizeof(DatResource0) == 0x28 ? 1 : -1];
typedef char DatResource1_size_must_be_0x20[sizeof(DatResource1) == 0x20 ? 1 : -1];
typedef char DatResource2_size_must_be_0x20[sizeof(DatResource2) == 0x20 ? 1 : -1];
typedef char DatResource3_size_must_be_0x24[sizeof(DatResource3) == 0x24 ? 1 : -1];

// 6 bytes. Record of the social event data (kind 0 or 0xff with all other fields zero means empty)
typedef struct DatSocialEventRecord
{
    u8 kind;   // 0x00
    u8 unk_01; // 0x01
    u16 id;    // 0x02
    u8 flagA;  // 0x04
    u8 flagB;  // 0x05
} DatSocialEventRecord;

// 4 bytes. Base HP and SP of one party member at one level
typedef struct DatPcLevelStat
{
    u16 hp; // 0x00
    u16 sp; // 0x02
} DatPcLevelStat;

// 005dc1e0. One row per level 1..99, one record per pcId
extern const DatPcLevelStat gPcLevelStats[MAX_CHARACTER_LEVEL][PC_MAX];

// 0x10 bytes. Percent weights of the ranks of one roll table (func_00182810 reads weights[1] to weights[4])
typedef struct DatRankWeightRow
{
    u8 weights[0x10];
} DatRankWeightRow;

// 0x20 bytes. Min and max percentage a stat may take at each of the eight ranks
typedef struct DatStatRangeRow
{
    struct
    {
        u16 min;
        u16 max;
    } ranges[8];
} DatStatRangeRow;

// 0x20 bytes. Sixteen {chance, rank} pairs: func_00171550 adds the chances up until the roll is reached and returns that rank
typedef struct DatRankRollRow
{
    struct
    {
        u8 chance;
        u8 rank;
    } entries[16];
} DatRankRollRow;

// 8 bytes. Price multiplier of an equipment effect
typedef struct DatEffectPricingRow
{
    f32 multiplier; // 0x00
    u32 unk_04;     // 0x04
} DatEffectPricingRow;

// 5 rank scale factors of one rank table (the price scale func_00171510 returns for a rank)
typedef f32 DatRankScaleRow[5];

// 007cdfbc. Points into the table blob FUN_0016c2f0 parses: one row per rank table index
extern DatRankScaleRow* gDatRankScaleTable;

// 0083bb30. The item table file as loaded (event/itemtbl.bin; event/AEGIS_itemtbl.bin on the AEGIS path); FUN_0016c2f0 parses it in place.
// A word array, measured: the buffer is 16-byte aligned, FUN_0016c2f0 reads its count with `lw` (0016c2f8) and keeps its address in a
// register; declared `u8[]` the address folds into the field offsets (5 edit words).
extern u32 gItemTblFile[];

// The tables FUN_0016c2f0 points into the loaded table blob (one pointer each; every row is sized as the struct says)
extern DatResource0* gDatResource0Table;      // 007cdfe4. Ids 0 to 999
extern DatResource1* gDatResource1Table;      // 007cdfdc. Ids 1000 to 1999
extern DatResource2* gDatResource2Table;      // 007cdfd8. Ids 2000 to 2999
extern DatResource3* gDatResource3Table;      // 007cdfd4. Ids 3000 to 3999
extern DatRankWeightRow* gDatRankWeightRows;  // 007cdfc4
extern DatStatRangeRow* gDatStatRangeRows;    // 007cdfc0
extern DatEffectPricingRow* gDatEffectPricingRows; // 007cdfc8
extern DatRankRollRow* gDatRankRollRows;      // 007cdfb4

// 0x2c8 bytes at 00833bb0, right before gEquipmentStock: the copies of the two hero names with the full name built from them,
// and the 0x258-byte block that save chunk 0x1001 stores
typedef struct DatNameWork
{
    char firstName[0x20];  // 0x000. Copy of heroName[0x00..0x11]
    char secondName[0x20]; // 0x020. Copy of heroName[0x12..0x23]
    char fullName[0x30];   // 0x040. "%s %s" of secondName and firstName
    u8 saveBlock[0x258];   // 0x070. Save chunk 0x1001
} DatNameWork;

typedef char DatNameWork_size_must_be_0x2c8[sizeof(DatNameWork) == 0x2c8 ? 1 : -1];

extern DatNameWork gDatNameWork; // 00833bb0

extern DatGlobal gGlobalWork;
extern DatPc gPcs[PC_MAX];
extern DatPc gPartyPcs[10]; // 00834010. The ten party records (pcId 2..11); gPcs is this array biased by two entries
// pcId -1: the shared equipment bag, 20 slots (the 400 byte save chunk). Sits in the unused PC slot 1.
#define DAT_EQUIPMENT_STOCK_SIZE 20
extern DatEquipment gEquipmentStock[DAT_EQUIPMENT_STOCK_SIZE];

s32 dat0017d790(u32 personaId);
void datSetScenarioMode(u32 scenario);
u32 datGetScenarioMode(void);
/* Builds the memory-card save image of the game (header, persistent block, party records, checksum chunk); *outSize receives the used size. */
void* FUN_00177db0(u32 saveType, s32* outSize);
/* Applies a loaded save image to the game state / checks its chunks and checksum. */
void FUN_00179030(u32 saveType, void* stream, s32 streamSize);
s32 FUN_001791d0(u32 saveType, const void* stream, s32 streamSize);
u32 FUN_0017c0e0(u32 id);

u16 func_0016c670(s16 pcId);
u16 func_00170760(s16 pcId, s16 index);
void func_00170860(s16 pcId, s16 index, u16 value);
void* func_00170e90(s16 id);
void* func_00170ed0(s16 id, s32* category);
/* Facility text forwarded without changing its seven integer arguments. */
void dat0017c6c0(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot);
void dat0017c6e0(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot);
const char* func_00171110(s16 id, s16 field);
void func_0016f320(void);
void dat0016f450(void);
s32 func_0016f490(s16 pcId);

DatUnit* datGetUnit(s16 pcId);
void datInitUnit(s16 pcId);
u8 datGetLevel(s16 pcId);
u16 datGetHp(s16 pcId);
u16 datGetMaxHp(s16 pcId);
u16 datGetSp(s16 pcId);
s32 datGetEquippedPersona();
u32 datGetPersonaId(s16 pcId);
u32 datGetBadStatusNoDown(s16 pcId);
void datSetBadStatus(s16 pcId, u32 flags);
void datSetOldFatigueCounter(s16 pcId, u16 oldFatigueCounter);
void datClearBadStatus(s16 pcId, u32 flags);
u32 datGetExpUntilNextLevel(s16 pcId);
u8 datDidCharacterLevelUp(s16 pcId, u32 expGain);
void datSetAiTactic(s16 pcId, s16 aiTacticId);
s32 datGetMoney(void);
void datSetMoney(u32 money);
u32 datAddMoney(s32 amount);
s16 datGetPartyId(s32 idx);
void datSetPartyId(s32 idx, s16 pcId);
s32 datGetAiTactic(s16 pcId);
void datSetPhysicalCondition(s16 pcId, u16 physicalCondition);
void datSetFatigueCounter(s16 pcId, u16 fatigueCounter);
void FUN_0016ca90(s16 pcId, s16 fatigueChange);
void datSetHp(s16 pcId, s16 hp);
void datSetSp(s16 pcId, s16 sp);
void datSetLevel(s16 pcId, u8 level);
void datSetNextExp(s16 pcId, u32 nextExp);
u16 datGetFatigueCounter(s16 pcId);
u16 datGetOldFatigueCounter(s16 pcId);
s16 datGetDaysSinceApr5(void);
u8 datGetTime(void);
s16 datGetDaysSkipTarget();
u8 datGetTimeSkipTarget();
u32 datGetSkipToTarget();
DatLinkPicks* FUN_00172e40(void);
void FUN_00171f50(s32 socialLink, s32 enabled);
void datSetAcademicPoint(s16 pcId, s16 academicPoint);
void datSetCharmPoint(s16 pcId, s16 charmPoint);
void datSetCouragePoint(s16 pcId, s16 couragePoint);
s16 datGetAcademicPoint(s16 pcId);
s16 datGetCharmPoint(s16 pcId);
s16 datGetCouragePoint(s16 pcId);
s16 datGetAcademicLevel(s16 academicPoint);
s16 datGetCharmLevel(s16 charmPoint);
s16 datGetCourageLevel(s16 couragePoint);
u32 datGetNextExp(s16 pcId);
void func_0017c7f0(s32 index, u8 value);
u16 datGetPhysicalCondition(s16 pcId);
s16 datGetEquipmentIdx(s16 pcId, s16 equipmentType);
void datSetEquipmentIdx(s16 pcId, s16 equipmentType, s16 equipmentIdx);
void datSetDaysSinceApr5(s16 daysSinceApr5);
void datSetTime(u8 time);
void datSetDaysSkipTarget(s16 days);
void datSetTimeSkipTarget(u8 time);
void datSetSkipToTarget(u32 val);
void datClearFlagAll();
u16 datGetEquipmentId(s16 pcId, s32 equipmentIdx);
void* func_00170d60(s16 itemId);
void* func_00170da0(s16 itemId);
void* func_00170df0(s16 itemId);
void* func_00170e40(s16 itemId);
s16 func_00171060(s16 itemId);
u32 func_00171250(s16 itemId);
void func_00177b90(u32 pcId, s32 dstSlot, s32 srcSlot);
void func_00177c10(s32 pcId, s32 slot);
void func_00177c50(s32 pcId, s32 slot);
u32 func_00177ca0(s32 pcId, s32 slot);
void dat00177ce0(s32 pcId, u32 level);
u32 dat00177d10(s32 pcId);
u32 func_0016f720(s16 pcId, s32 equipmentIdx);
u8 func_0016f810(s16 pcId, s32 equipmentIdx);
u8 datGetEquipmentEffect(s16 pcId, s32 equipmentIdx);
u16 func_0016f9f0(s16 pcId, s32 equipmentIdx);
u16 func_0016fae0(s16 pcId, s32 equipmentIdx);
u16 func_0016fbd0(s16 pcId, s32 equipmentIdx);
u16 func_0016fcc0(s16 pcId, s32 equipmentIdx);
DatEquipment* func_0016fdb0(s16 pcId, s32 equipmentIdx);
void func_0016fea0(s16 pcId, s32 equipmentIdx, u16 id);
void func_0016ff90(s16 pcId, s32 equipmentIdx, u32 type);
void func_00170080(s16 pcId, s32 equipmentIdx, u8 value);
void func_00170170(s16 pcId, s32 equipmentIdx, u8 effect);
void func_00170260(s16 pcId, s32 equipmentIdx, u16 value);
void func_00170350(s16 pcId, s32 equipmentIdx, u16 value);
void func_00170440(s16 pcId, s32 equipmentIdx, u16 value);
void func_00170530(s16 pcId, s32 equipmentIdx, u16 value);
void datInitPersona(s16 pcId);
void datCompendiumInit();
void datInitSocialLink();
s32 datGetTotalBtl(void);
DatPersonaWork* datGetPersonaByCompendium(s32 idx);

u32 datScrCmd_SAVE_PARTY();
u32 datScrCmd_RESTORE_PARTY(void);
u32 datScrCmd_CLEAR_PARTY_ID();
u32 datScrCmd_GET_PARTY_ID();
u32 datScrCmd_GET_MONEY();
u32 datScrCmd_ADD_MONEY();
u32 datScrCmd_REMOVE_MONEY();
u16 func_00170a40(s16 pcId, s16 index);
s16 datGetEquipPairValue(s16 pcId, s16 index);
void datSetEquipPairId(s16 pcId, s16 index, u16 value);
void datSetEquipPairValue(s16 pcId, s16 index, s16 value);
void FUN_00172b20(void);
void FUN_0016c010(void);
u16 func_0016ccb0(s16 pcId);
u8 FUN_00172a10(void);
void FUN_00172a20(u32 value);
void datResetTotalBtl();
u32 datIsCharIdBitSet(u16 charId);
void FUN_0017c750(s16 value);
u32 FUN_0017d810(void);
void FUN_0016c2f0(void);
s16 datGetItemSlotValue(s16 pcId, s16 index);
u16 datGetItemSlotId(s16 pcId, s16 index);
DatPcEquipPair* func_00170620(s16 pcId, s16 index); /* &gPcs[pcId].itemSlots[index], with the table rebased at pc id 2 */
void datSetItemSlotValue(s16 pcId, s16 index, s16 value); /* both callers sign-extend the count (0x001FCDE4, 0x002D82D4) */
void func_00171390(u32 flag);
u16 func_0016cc00(s16 pcId);
u32 dat00171360(u16 id);
s8 func_0016dd20(s16 socialLink);
u8* datGetRankWeightRow(s32 index);
DatStatRangeRow* datGetStatRangeRow(s32 index);
f32 FUN_0016ba00(u32 groupIdx, u32 recordIdx);
f32 FUN_0016ba80(u32 groupIdx, u32 recordIdx);
f32 FUN_0016bb00(u32 groupIdx, u32 recordIdx);
f32 FUN_0016bb80(u32 groupIdx, u32 recordIdx);
f32 FUN_0016bc00(u32 groupIdx, u32 recordIdx);
u8 func_0016de50(s32 index);
void datLoadHelpAndItemTables(void);
void func_0016ddd0(s32 index);
s16 func_0016deb0(s16 arcana);
void func_0016e5f0(s16 socialLink, s8 progress);
void func_0016e670(s16 socialLink);
void func_0016e7a0(s16 socialLink, s16 day);
s32 func_0016ea40(s32 amount);
u32 func_0016ea80(void);
u32 func_0016ecd0(void);
DatEffectPricingRow* func_001714f0(s32 index);
f32 func_00171510(s16 row, s16 column);
u32 func_001715f0(s16 id);
void FUN_00172890(void);
void FUN_001723a0(s32 socialLink, s32 rank, s32 enabled);
void FUN_00172e10(void);
void* FUN_0017cd30(void* record);
void FUN_0017ad90(void);
const char* FUN_0017b100(u16 id);
u32 dat0017bf70(u16 id);
u8 FUN_0017bfa0(s32 id, s32 field);
void FUN_0017d700(s32 index, s32 slot, void* date);
void FUN_0017b220(u32 id);

/* Arcana id (1..22) of each of the 30 social links. */
extern const s8 gDatSocialLinkArcana[30];

u8 datLevelFromExp(s32 exp);

void func_00171b50(s32 socialLink);

u8 func_00171550(u8 unused1, u32 unused2, u16 index);

void FUN_00172820(s32 pcId);

void* func_00177a90(u16 pcId, s32 index);

void FUN_0017b070(u16 id);

u32 datAddBattleCount(s32 amount);

void FUN_0017b2e0(u16 personaId, u16 slot, s32 enabled);

int FUN_0017b3d0(u16 personaId, u16 slot);

u32 FUN_0017c070(u16 id);

void func_0017d7c0(u32 value);

void FUN_00172200(s32 socialLink, s32 enabled);

void func_0017d820(u32 value);

void FUN_0017c590(s16 value);

s32 FUN_0017c700(void);

void FUN_0017c960(const DatPersonaWork* record);

s32 FUN_0017ca10(DatPersonaWork* persona);

u32 datGetPairCounterSeq(void);

#endif // G_DATA_H