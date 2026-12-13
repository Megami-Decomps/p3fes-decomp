/*This file is horrible*/

#ifndef G_DATA_H
#define G_DATA_H

#include "Main/Battle/Data/datUnit.h"
#include "Main/datAuxData.h"
#include "Main/datPsModel.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Main/Battle/Data/datPersona.h"
#include "datCalendar.h"
#include "comuSasoiData.h"
#include "Main/datSocialLink.h"
#include "Main/datScenario.h"
#include "pcId.h"
#include "GameIds/arcanaIds.h"
#include "GameIds/socialLinkIds.h"
#include "GameIds/aiTactic.h"
#include "GameIds/equipTypes.h"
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



// Party member condition (datGetPhysicalCondition / datSetPhysicalCondition). Retail editor labels of the COND rows (mt_evtMenu.c):
// TUUJOU normal 0, KOUTYOU good 1, ZEKKOUTYOU great 2, HIROU tired 3, KAZEGIMI a touch of a cold 4, KAZE sick 5.
typedef enum
{
    PHYSICAL_CONDITION_NORMAL,
    PHYSICAL_CONDITION_GOOD,
    PHYSICAL_CONDITION_GREAT,
    PHYSICAL_CONDITION_TIRED,
    PHYSICAL_CONDITION_SLIGHTLY_SICK,
    PHYSICAL_CONDITION_SICK
} CharacterPhysicalCondition;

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
    u32 exp;                 // 0x08
    DatPhysical physicalState;   // 0x0c
    u8 pad_12[2];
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
    u8 pad_52[2];               // pad: equipmentsIdx is at DatPc+0x54
    s16 equipmentsIdx[4];       // always 0, 1, 2, 3
    DatEquipment equipments[4]; // 0x5c
    DatPcEquipPair itemSlots[12];    // 0xac. {item id, count} of the consumables the pc carries (ids 4001..0x107f)
    DatPersonaWork persona;
    u32 slotFlags[8];                // 0x110. Bit 0 per equipment slot
    DatEquipment savedEquipments[4]; // 0x130
    DatEquipment altEquipments[20];  // 0x180. Collected equipment: 20 slots cleared and saved; datCountEquipments checks only the first four
    DatPcEquipPair equipPairs[20];   // 0x310. Item counts of the pc id in the 0x100.. range, searched by id, a zero id is a free slot
    u32 equipPresetLevel;            // 0x360. Level at which the member's preset equipment was last applied (set at game init, raised by the friend equipment update)
} DatPc;

// 4 bytes. An accepted Elizabeth request in DatGlobal.requestSlots (+0x4518)
typedef struct DatRequestSlot
{
    s16 requestId; // 0x00. -1 = empty
    s16 progress;  // 0x02. Defeats counted for the request: +1 per matching kill, capped at 0x7d00 (datRequestCountEnemyDefeat)
} DatRequestSlot;

DatSocialLinkDate* datGetSocialLinkDate(s32 index);
s32 datGetSkillIconIndex(u16 skillId);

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
    s16 partyIds[4];                // 0083a6e0. Companions only, in slots 0..2 (the hero is never stored here; 0 = empty). Keep slot 3 empty: it has no consumer. btlScrCmd_CALL_BATTLE scans all four ids into startInfo.partyUnits[i + 1], so a nonzero partyIds[3] would write partyUnits[4], one past the array (the slot of enmUnits), and the field spawn (K_FldUnit) and the battle panels read only three
    u32 totalBtl;                   // 0083a6e8
    u32 savedFldMajorId;            // 0083a6ec
    u32 savedFldMinorId;            // 0083a6f0
    u32 savedDungeonFloor;          // 0083a6f4
    u32 scenarioIndex;              // 0083a6f8. Index into gCalendarScenarioTable (read by datGetScenarioIndex, set by datSetScenarioIndex; datCalendar.c adds one when a scenario action finishes and the debug pad steps it by one); saved as memory card chunk 0x24 (4 bytes)
    u8 shopDelivery[0x1c];          // 0083a6fc. The antique delivery waiting for pick-up (FclShopDelivery)
    DatRequestSlot requestSlots[4]; // 0083a718. The accepted Elizabeth requests
    u8 farewellVariants[8];         // 0083a728. Farewell phrase variant (0..3) of each greeting id (0..7); datSetFarewellVariant / datGetFarewellVariant, saved as chunk 0x1c
    u32 pairCounterSeq;             // 0083a730
    DatPairCounter pairCounters[0x20]; // 0083a734
    FclShopStockResult shopStockHistory[18]; // 0083a834. Nine current/previous pairs
    u32 charIdBits[11];             // 0083a8c4. One bit per character id (0..351): datSetCharIdBit sets it, datClearCharIdBit clears it
    u32 knownAffinityBits[0x6a];      // 0083a8f0. One bit per (character id 0..0x14f, element 0..9) pair: index charId * 10 + element (3360 of the 3392 bits are addressed)
} DatGlobal;

typedef char DatGlobal_shopStockHistory_at_0x4634[
    offsetof(DatGlobal, shopStockHistory) == 0x4634 ? 1 : -1];
typedef char DatGlobal_charIdBits_at_0x46c4[offsetof(DatGlobal, charIdBits) == 0x46c4 ? 1 : -1];
typedef char DatGlobal_size_must_be_0x4898[sizeof(DatGlobal) == 0x4898 ? 1 : -1];

// 0x28 bytes. Weapon row of the item table (id band 0 to 999; the US table has 255 rows). attack/accuracy are the base stats a rolled DatEquipment scales by its rank band
typedef struct DatWeaponRecord
{
    u16 rankTable;    // 0x00. Index of the rank weights for the random roll
    u8 pad_02[0x02];  // 0x02
    u32 type;         // 0x04
    u16 attack;       // 0x08
    u16 statTable;    // 0x0a. Index of the stat roll range table
    u16 accuracy;     // 0x0c
    u16 secondStatTable; // 0x0e
    u8 unused10[0x04];  // 0x10
    u16 tableIndex;   // 0x14
    u8 pad_16[0x02];  // 0x16. Alignment gap before price (0 in all 255 rows)
    u32 price;        // 0x18. Price before the effect multiplier and the rank scale are applied (the shop reads it as FclShopWeaponPricing.price)
    s16 rankScaleTable; // 0x1c. Row of gDatRankScaleTable that scales the price (the shop passes it to datGetRankScale)
    u16 attr;         // 0x1e. Same word as DatCalcWeapon.attr
    u16 upgradeRating; // 0x20
    u16 equipMask;    // 0x22. Party members that can equip it: bit 0x20 << (pcId - 1) (0x20 hero, 0x40 Yukari, 0x80 Aigis, 0x100 Mitsuru, 0x200 Junpei, 0x400 Fuuka, 0x800 Akihiko, 0x1000 Ken, 0x2000 Shinjiro / Metis, 0x4000 Koromaru); bit 0x2 is set on 12 weapon rows. Bits 0x4, 0x8 and 0x10 are what fclShopGetItemMessageTier tests (FclShop*Def.tierFlags): none of them is set in any shipped row.
    s32 tradeValue;   // 0x24. Value the trade-in shops read (fclShopTradePrice)
} DatWeaponRecord;

// 0x20 bytes. Armor row of the item table (id band 1000 to 1999; the US table has 128 rows)
typedef struct DatArmorRecord
{
    u16 rankTable;    // 0x00. Index of the rank weights for the random roll
    u8 pad_02[0x02];  // 0x02
    u32 type;         // 0x04
    u16 defense;      // 0x08
    u16 statTable;    // 0x0a. Index of the stat roll range table
    u16 tableIndex;   // 0x0c
    u8 pad_0e[0x02];  // 0x0e. Alignment gap before price (0 in all 128 rows)
    u32 price;        // 0x10. Price before the effect multiplier and the rank scale (the shop reads it as FclShopArmorPricing.price)
    s16 rankScaleTable; // 0x14. Row of gDatRankScaleTable that scales the price (the shop passes it to datGetRankScale)
    u16 upgradeRating; // 0x16
    u16 equipMask;    // 0x18. Party members that can equip it (same bits as DatWeaponRecord.equipMask): ids 1..7 one member each, 0x3a20 the five male members, 0x540 the three human girls, 0x3f60 everybody who fights with armor. Bits 0x4, 0x8 and 0x10 are what fclShopGetItemMessageTier tests (FclShop*Def.tierFlags): none of them is set in any shipped row.
    u8 pad_1a[2];     // 0x1a. Alignment gap before tradeValue
    s32 tradeValue;   // 0x1c. Value the trade-in shops read (fclShopTradePrice)
} DatArmorRecord;

// 0x20 bytes. Footwear (boots) row of the item table (id band 2000 to 2999; the US table has 97 rows)
typedef struct DatFootwearRecord
{
    u16 rankTable;    // 0x00. Index of the rank weights for the random roll
    u8 pad_02[0x02];  // 0x02
    u32 type;         // 0x04
    u16 evasion;      // 0x08
    u16 statTable;    // 0x0a. Index of the stat roll range table
    u16 tableIndex;   // 0x0c
    u8 pad_0e[0x02];  // 0x0e. Alignment gap before price (0 in all 97 rows)
    u32 price;        // 0x10. Price before the effect multiplier and the rank scale (the shop builds footwear through FclShopArmorPricing: price at +0x10)
    s16 rankScaleTable; // 0x14. Row of gDatRankScaleTable that scales the price (the shop passes it to datGetRankScale)
    u16 upgradeRating; // 0x16
    u16 equipMask;    // 0x18. Party members that can wear it (see DatWeaponRecord.equipMask). Bits 0x4, 0x8 and 0x10 are what fclShopGetItemMessageTier tests (FclShop*Def.tierFlags): none of them is set in any shipped row.
    u8 pad_1a[2];     // 0x1a. Alignment gap before tradeValue
    s32 tradeValue;   // 0x1c. Value the trade-in shops read (fclShopTradePrice)
} DatFootwearRecord;

// 0x24 bytes. Accessory row of the item table (id band 3000 to 3999; the US table has 150 rows)
typedef struct DatAccessoryRecord
{
    u32 type;         // 0x00
    s16 strength;     // 0x04. Stat bonus of the equipment
    s16 endurance;    // 0x06
    s16 magic;        // 0x08
    s16 agility;      // 0x0a
    s16 luck;         // 0x0c
    u8 pad_0e[0x02];  // 0x0e. Alignment gap before price (0 in all 150 rows)
    u32 price;        // 0x10. Price (the shop builds accessories through FclShopAccessoryPricing: price at +0x10)
    u16 upgradeRating; // 0x14
    u16 equipMask;    // 0x16. Party members that can wear it (see DatWeaponRecord.equipMask); bit 0x2 is set on every row, unexplained. Bits 0x4, 0x8 and 0x10 are what fclShopGetItemMessageTier tests (FclShop*Def.tierFlags): none of them is set in any shipped row.
    u8 pad_18[4];     // 0x18. Alignment gap before skillId (0 in all 150 rows)
    u32 skillId;      // 0x1c
    s32 tradeValue;   // 0x20. Value the trade-in shops read (0 in all 150 rows)
} DatAccessoryRecord;

typedef char DatWeaponRecord_size_must_be_0x28[sizeof(DatWeaponRecord) == 0x28 ? 1 : -1];
typedef char DatArmorRecord_size_must_be_0x20[sizeof(DatArmorRecord) == 0x20 ? 1 : -1];
typedef char DatFootwearRecord_size_must_be_0x20[sizeof(DatFootwearRecord) == 0x20 ? 1 : -1];
typedef char DatAccessoryRecord_size_must_be_0x24[sizeof(DatAccessoryRecord) == 0x24 ? 1 : -1];

// 6 bytes. Record of the social event data (kind 0 or 0xff with all other fields zero means empty)
typedef struct DatSocialEventRecord
{
    u8 kind;   // 0x00
    u8 unused01; // 0x01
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

// 0x10 bytes. Percent weights of the ranks of one roll table (datRollEquipmentRank reads weights[1] to weights[4])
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

// 0x20 bytes. Sixteen {chance, effect} pairs: datRollEquipmentEffect adds the chances up until the roll is reached and returns that effect (stored in DatEquipment.effect)
typedef struct DatEffectRollRow
{
    struct
    {
        u8 chance;
        u8 effect;
    } entries[16];
} DatEffectRollRow;

// 8 bytes. Price multiplier of an equipment effect
typedef struct DatEffectPricingRow
{
    f32 multiplier; // 0x00
    u32 unused04;     // 0x04
} DatEffectPricingRow;

// 5 rank scale factors of one rank table (the price scale datGetRankScale returns for a rank)
typedef f32 DatRankScaleRow[5];

// 007cdfbc. Points into the table blob datParseItemTblFile parses: one row per rank table index
extern DatRankScaleRow* gDatRankScaleTable;

// 0083bb30. The item table file as loaded (event/itemtbl.bin; event/AEGIS_itemtbl.bin on the AEGIS path); datParseItemTblFile parses it in place.
// A word array, measured: the buffer is 16-byte aligned, datParseItemTblFile reads its count with `lw` (0016c2f8) and keeps its address in a
// register; declared `u8[]` the address folds into the field offsets (5 edit words).
extern u32 gItemTblFile[];

// The tables datParseItemTblFile points into the loaded table blob (one pointer each; every row is sized as the struct says). The id ranges are the
// thousand-wide dispatch bands of the item id (datGetResource0..3_impl subtract the band base), NOT table capacities or name counts: the US ITEMTBL.BIN and
// AEGIS_ITEMTBL.BIN both hold 255 / 128 / 97 / 150 rows, and a row inside a band is not necessarily a usable item.
extern DatWeaponRecord* gDatWeaponRecords;      // 007cdfe4. Band ids 0 to 999 (255 rows)
extern DatArmorRecord* gDatArmorRecords;      // 007cdfdc. Band ids 1000 to 1999 (128 rows)
extern DatFootwearRecord* gDatFootwearRecords;      // 007cdfd8. Band ids 2000 to 2999 (97 rows)
extern DatAccessoryRecord* gDatAccessoryRecords;      // 007cdfd4. Band ids 3000 to 3999 (150 rows)
extern DatRankWeightRow* gDatRankWeightRows;  // 007cdfc4
extern DatStatRangeRow* gDatStatRangeRows;    // 007cdfc0
extern DatEffectPricingRow* gDatEffectPricingRows; // 007cdfc8
extern DatEffectRollRow* gDatEffectRollRows;      // 007cdfb4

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
/* Retail gPcs[2] and gPartyPcs[0] both start at 0x834010, not two rosters.
 * Yukari's HP/SP are at 0x83401c/0x83401e. */
typedef char DatPc_size_364[sizeof(DatPc) == 0x364 ? 1 : -1];
typedef char DatPc_unit_at_4[offsetof(DatPc, unit) == 4 ? 1 : -1];
/* The unit span includes the six opaque bytes and padding before equipmentsIdx.
 * The alternate equipment chunk covers all 20 records up to (but not including) equipPairs. */
#define DAT_SAVE_PC_UNIT_SPAN 0x50
#define DAT_SAVE_PC_ALT_SPAN  0x190
typedef char DatPc_unit_span[offsetof(DatPc, equipmentsIdx) - offsetof(DatPc, unit) == DAT_SAVE_PC_UNIT_SPAN ? 1 : -1];
typedef char DatPc_alt_span[offsetof(DatPc, equipPairs) - offsetof(DatPc, altEquipments) == DAT_SAVE_PC_ALT_SPAN ? 1 : -1];
typedef char DatPc_equipment_size_14[sizeof(DatEquipment) == 0x14 ? 1 : -1];
typedef char DatPc_alt_at_180[offsetof(DatPc, altEquipments) == 0x180 ? 1 : -1];
typedef char DatPc_pairs_at_310[offsetof(DatPc, equipPairs) == 0x310 ? 1 : -1];
typedef char DatPc_preset_at_360[offsetof(DatPc, equipPresetLevel) == 0x360 ? 1 : -1];
typedef char DatUnit_hp_at_8[offsetof(DatUnit, hp) == 8 ? 1 : -1];
typedef char DatUnit_sp_at_a[offsetof(DatUnit, sp) == 0xa ? 1 : -1];
extern DatPc gPcs[PC_MAX];
extern DatPc gPartyPcs[10]; // 00834010. The ten party records (pcId 2..11); gPcs is this array biased by two entries
typedef char DatPc_alt_size[sizeof(gPartyPcs[0].altEquipments) == DAT_SAVE_PC_ALT_SPAN ? 1 : -1];
// pcId -1: the shared equipment bag, 20 slots (the 400 byte save chunk). Sits in the unused PC slot 1.
#define DAT_EQUIPMENT_STOCK_SIZE 20
extern DatEquipment gEquipmentStock[DAT_EQUIPMENT_STOCK_SIZE];

s32 datGetPersonaArrivalMessage(u32 personaId);
void datSetScenarioMode(u32 scenario);
/* Builds the memory-card save image of the game (header, persistent block, party records, checksum chunk); *outSize receives the used size. */
void* datBuildSaveImage(u32 saveType, s32* outSize);
/* Applies a loaded save image to the game state / checks its chunks and checksum. */
void datApplySaveImage(u32 saveType, void* stream, s32 streamSize);
/* Accepts a save image for mc.c: not a bounds or schema check. Types below 3 only need the minimum size (0x1000); from type 3 it walks the
 * chunk headers and compares the low byte of the body byte sum with the stored checksum byte. */
s32 datVerifySaveImage(u32 saveType, const void* stream, s32 streamSize);
u32 datGetPersonaModelKind(u32 id);

u16 datGetMaxSp(s16 pcId);
u16 datGetItemCount(s16 pcId, s16 itemId);
void datSetItemCount(s16 pcId, s16 itemId, u16 count);
void* datGetConsumableRecord(s16 itemId);
void* datGetItemRecord(s16 itemId, s32* category);
/* Facility text forwarded without changing its seven integer arguments. */
void datDrawRequestTitle(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot);
void datDrawRequestDescription(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot);
const char* datGetItemName(s16 id, s16 rank);
void datInitDefaultOptions(void);
void datClearAuxData(void);
s32 datCountEquipments(s16 pcId);

DatUnit* datGetUnit(s16 pcId);
void datInitUnit(s16 pcId);
u8 datGetLevel(s16 pcId);
u16 datGetHp(s16 pcId);
u16 datGetMaxHp(s16 pcId);
u16 datGetSp(s16 pcId);
s32 datGetEquippedHeroPersonaSlot();
u32 datGetPersonaId(s16 pcId);
u32 datGetBadStatusNoDown(s16 pcId);
void datSetBadStatus(s16 pcId, u32 flags);
void datSetOldFatigueCounter(s16 pcId, u16 oldFatigueCounter);
void datClearBadStatus(s16 pcId, u32 flags);
u32 datGetExpUntilNextLevel(s16 pcId);
u8 datAddHeroExpAndCheckLevelChange(s16 pcId, u32 expGain);
void datSetAiTactic(s16 pcId, s16 aiTacticId);
s32 datGetMoney(void);
void datSetMoney(u32 money);
u32 datAddMoney(s32 amount);
s16 datGetPartyId(s32 idx);
void datSetPartyId(s32 idx, s16 pcId);
s32 datGetAiTactic(s16 pcId);
void datSetPhysicalCondition(s16 pcId, u16 physicalCondition);
void datSetFatigueCounter(s16 pcId, u16 fatigueCounter);
void datAddFatigueCounter(s16 pcId, s16 delta);
void datSetHp(s16 pcId, s16 hp);
void datSetSp(s16 pcId, s16 sp);
void datSetHeroLevel(s16 pcId, u8 level);
void datSetHeroExp(s16 pcId, u32 exp);
u16 datGetFatigueCounter(s16 pcId);
u16 datGetOldFatigueCounter(s16 pcId);
s16 datGetDaysSinceApr5(void);
u8 datGetTime(void);
s16 datGetDaysSkipTarget();
u8 datGetTimeSkipTarget();
u32 datGetSkipToTarget();
DatLinkPicks* datGetLinkPicks(void);
void datSetSocialLinkPendingFlag(s32 socialLink, s32 enabled);
void datSetAcademicPoint(s16 pcId, s16 academicPoint);
void datSetCharmPoint(s16 pcId, s16 charmPoint);
void datSetCouragePoint(s16 pcId, s16 couragePoint);
s16 datGetAcademicPoint(s16 pcId);
s16 datGetCharmPoint(s16 pcId);
s16 datGetCouragePoint(s16 pcId);
s16 datGetAcademicLevel(s16 academicPoint);
s16 datGetCharmLevel(s16 charmPoint);
s16 datGetCourageLevel(s16 couragePoint);
u32 datGetExp(s16 pcId);
void datSetFarewellVariant(s32 index, u8 value);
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
void* datGetWeaponRecord(s16 itemId);
void* datGetArmorRecord(s16 itemId);
void* datGetFootwearRecord(s16 bootsId);
void* datGetAccessoryRecord(s16 itemId);
s16 datGetItemIndexInCategory(s16 itemId);
u32 datGetItemCategory(s16 itemId);
void datSaveWornEquipment(u32 pcId, s32 dstSlot, s32 srcIndex);
void datMarkPartyEquipmentPlayerSupplied(s32 pcId, s32 slot);
void datClearPartyEquipmentPlayerSupplied(s32 pcId, s32 slot);
u32 datIsPartyEquipmentPlayerSupplied(s32 pcId, s32 slot);
void datSetEquipPresetLevel(s32 pcId, u32 level);
u32 datGetEquipPresetLevel(s32 pcId);
u32 datGetEquipmentType(s16 pcId, s32 equipmentIdx);
u8 datGetEquipmentRank(s16 pcId, s32 equipmentIdx);
u8 datGetEquipmentEffect(s16 pcId, s32 equipmentIdx);
u16 datGetEquipmentAttack(s16 pcId, s32 equipmentIdx);
u16 datGetEquipmentAccuracy(s16 pcId, s32 equipmentIdx);
u16 datGetEquipmentDefense(s16 pcId, s32 equipmentIdx);
u16 datGetEquipmentEvasion(s16 pcId, s32 equipmentIdx);
DatEquipment* datGetEquipmentPtr(s16 pcId, s32 equipmentIdx);
void datSetEquipmentId(s16 pcId, s32 equipmentIdx, u16 id);
void datSetEquipmentType(s16 pcId, s32 equipmentIdx, u32 type);
void datSetEquipmentRank(s16 pcId, s32 equipmentIdx, u8 rank);
void datSetEquipmentEffect(s16 pcId, s32 equipmentIdx, u8 effect);
void datSetEquipmentAttack(s16 pcId, s32 equipmentIdx, u16 attack);
void datSetEquipmentAccuracy(s16 pcId, s32 equipmentIdx, u16 accuracy);
void datSetEquipmentDefense(s16 pcId, s32 equipmentIdx, u16 defense);
void datSetEquipmentEvasion(s16 pcId, s32 equipmentIdx, u16 evasion);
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
u16 datGetEquipPairId(s16 pcId, s16 index);
s16 datGetEquipPairValue(s16 pcId, s16 index);
void datSetEquipPairId(s16 pcId, s16 index, u16 value);
void datSetEquipPairValue(s16 pcId, s16 index, s16 value);
void datCancelSecondComuEvent(void);
void datPsModelLoadTable(void);
u16 datGetBaseMaxSp(s16 pcId);
u8 datGetPendingComuEventStep(void);
void datSetPendingComuEventMode(u32 value);
void datResetTotalBtl();
u32 datIsCharIdBitSet(u16 charId);
void datRequestCountEnemyDefeat(s16 charId);
u32 datGetScenarioIndex(void);
void datParseItemTblFile(void);
s16 datGetItemSlotValue(s16 pcId, s16 index);
u16 datGetItemSlotId(s16 pcId, s16 index);
DatPcEquipPair* datGetItemSlotPtr(s16 pcId, s16 index); /* &gPcs[pcId].itemSlots[index], with the table rebased at pc id 2 */
void datSetItemSlotValue(s16 pcId, s16 index, s16 value); /* both callers sign-extend the count (0x001FCDE4, 0x002D82D4) */
void datAddKeyItem(u32 itemId);
u16 datGetBaseMaxHp(s16 pcId);
u32 datIsKeyItemId(u16 itemId);
s8 datGetSocialLinkProgress(s16 socialLink);
u8* datGetRankWeightRow(s32 index);
DatStatRangeRow* datGetStatRangeRow(s32 index);
f32 datPsModelGetScale(u32 group, u32 personaId);
f32 datPsModelGetOffsetX(u32 group, u32 personaId);
f32 datPsModelGetOffsetY(u32 group, u32 personaId);
f32 datPsModelGetOffsetZ(u32 group, u32 personaId);
f32 datPsModelGetStartAnimation(u32 group, u32 personaId);
u8 datGetEventCounter(s32 index);
void datLoadHelpAndItemTables(void);
void datIncrementEventCounter(s32 index);
s16 datFindSocialLinkByArcana(s16 arcana);
void datSetSocialLinkProgress(s16 socialLink, s8 progress);
void datAddSocialLinkProgress(s16 socialLink);
void datSetSocialLinkLastMetDay(s16 socialLink, s16 day);
s32 datCheckMoneyAfterAdd(s32 amount);
u32 datScrCmdAddPartyMember(void);
u32 datScrCmdRemovePartyMember(void);
DatEffectPricingRow* datGetEffectPricingRow(s32 index);
f32 datGetRankScale(s16 row, s16 column);
u32 datGetFixedEffect(s16 id);
void datClearPendingComuEvent(void);
void datSetSocialLinkRankReadyFlag(s32 socialLink, s32 rank, s32 enabled);
void datClearLinkPicks(void);
DatPersonaWork* datRegisterInCompendium(DatPersonaWork* record);
void datRemoveLastSocialLinkDate(void);
const char* datGetBagItemName(u16 id);
u32 datIsStatBoostSkill(u16 id);
u8 datGetStatBoostAmount(s32 id, s32 field);
void datGetShopStockResult(s32 index, s32 slot, FclShopStockResult* date);
void datClearCharIdBit(u32 charId);

/* Arcana id (1..22) of each of the 30 social links. */
extern const s8 gDatSocialLinkArcana[30];

u8 datLevelFromExp(s32 exp);

void datResetSocialLinkDaysToReverse(s32 socialLink);

u8 datRollEquipmentEffect(u8 unused1, u32 unused2, u16 rollTableIndex);

void datSetHeroConditionAndFlag(s32 pcId);

void* datGetSavedEquipmentPtr(u16 pcId, s32 index);

void datTakeItem(u16 id);

u32 datAddBattleCount(s32 amount);

void datSetAffinityKnown(u16 charId, u16 element, s32 known);

int datIsAffinityKnown(u16 charId, u16 element);

u32 datIsMaxPercentFullHealSkill(u16 id);

void datSetNewGameCycle(u32 value);

void datSetSocialLinkBrokenFlag(s32 socialLink, s32 enabled);

void datSetScenarioIndex(u32 value);

void datRemoveRequest(s16 requestId);

s32 datCountRequests(void);

void datSetCompendiumPersona(const DatPersonaWork* record);

s32 datComparePersonaToCompendium(DatPersonaWork* persona);

u32 datGetPairCounterSeq(void);

#endif // G_DATA_H