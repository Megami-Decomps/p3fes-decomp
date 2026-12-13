#ifndef DATUNIT_H
#define DATUNIT_H

#include "Utils.h"

#define UNIT_FLAG_ACTIVE (1 << 0) // 0x01. Not sure of this one
#define UNIT_FLAG_ENEMY  (1 << 2) // 0x04

#define UNIT_BADSTATUS_CHARM    (1 << 0)  // 0x01
#define UNIT_BADSTATUS_DISTRESS (1 << 1)  // 0x02
#define UNIT_BADSTATUS_PANIC    (1 << 2)  // 0x04
#define UNIT_BADSTATUS_FEAR     (1 << 3)  // 0x08
#define UNIT_BADSTATUS_RAGE     (1 << 4)  // 0x10
#define UNIT_BADSTATUS_FREEZE   (1 << 5)  // 0x20
#define UNIT_BADSTATUS_SHOCK    (1 << 6)  // 0x40
#define UNIT_BADSTATUS_POISON   (1 << 7)  // 0x80
#define UNIT_BADSTATUS_ORGIA    (1 << 8)  // 0x100
#define UNIT_BADSTATUS_OVERHEAT (1 << 9)  // 0x200
#define UNIT_BADSTATUS_ARMED_READY (1 << 10) // 0x400. "Armed&Ready": the badStatusMask of that skill (0x134) in retail's skill table
#define UNIT_BADSTATUS_DEAD     (1 << 19) // 0x80000
#define UNIT_BADSTATUS_DOWN     (1 << 20) // 0x100000

/* Masks of the status word (DatUnit::bad). datCalcSetBadStatus replaces the low 20 bits, so a unit holds one of an ailment, DEAD or the
 * other low statuses at a time (datCalcGetBadStatusNoDown returns exactly them); the top 12 bits are flags it ORs in (DOWN). A skill's
 * badStatusMask (BtlSkillData) carries the low 24 bits. */
#define UNIT_BADSTATUS_STATUS_MASK 0x000fffff
#define UNIT_BADSTATUS_FLAG_MASK   0xfff00000
#define UNIT_BADSTATUS_ALL         0x00ffffff
/* The statuses btlCond_MYABLESKIL (the AI condition "my unit has a usable skill") and its FR/EN siblings refuse: dead, overheated, shocked,
 * frozen, enraged or panicking (read from retail's condition code, not from a table). */
#define UNIT_BADSTATUS_NO_SKILLS   (UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_OVERHEAT | UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_RAGE | UNIT_BADSTATUS_PANIC)

typedef enum
{
    UNIT_GENUS_PC,
    UNIT_GENUS_EC,
    UNIT_GENUS_PS,

    UNIT_GENUS_MAX = 4
} UnitGenus;

/* Masks over the genus index (UnitGenus: bit n = genus n): btlUnitGetGroupBounds, btlTargetCountUnitsWithoutBadStatus and btlActionFindByCharIdAndStatus
 * test `mask & (1 << unit->genus)`. UNIT_GENUS_PS is the INDEX 2; its mask is UNIT_GENUS_MASK_PS. */
#define UNIT_GENUS_MASK_PC (1 << UNIT_GENUS_PC) // 0x01
#define UNIT_GENUS_MASK_EC (1 << UNIT_GENUS_EC) // 0x02
#define UNIT_GENUS_MASK_PS (1 << UNIT_GENUS_PS) // 0x04

/* BtlEnemyData.flags (UNIT.TBL +0x00; the table rows of all 336 enemies were joined with the enemy names). ATTACK_SCALE_75 makes datCalcCalcDamage multiply the physical or magic attack
 * term of an enemy attacker by 0.75f; it is not a weakness hit, not a base-stat edit and not 75% of the final damage.
 * The poison bits select fixed amounts per tick in btlActionGetPoisonDamage instead of maxHp / 333. */
typedef enum
{
    BTLENEMY_FLAG_FREE_SP_COST = 0x2,
    BTLENEMY_FLAG_BOSS_CAMERA = 0x4,
    BTLENEMY_FLAG_NO_KNOCKDOWN = 0x8,
    BTLENEMY_FLAG_NO_STUMBLE = 0x10,
    BTLENEMY_FLAG_ATTACK_SCALE_75 = 0x20, // attack term * 0.75f (UNIT.TBL rows 0xe0 and 0xee, UNIT_F.TBL row 0xe0)
    BTLENEMY_FLAG_TREASURE = 0x40,
    BTLENEMY_FLAG_ALWAYS_HIT = 0x100,
    BTLENEMY_FLAG_NO_CRITICAL = 0x200,
    BTLENEMY_FLAG_POISON_50 = 0x400,   // 50 HP per tick (El Dorado Beast)
    BTLENEMY_FLAG_POISON_100 = 0x800,  // 100 HP per tick (Hell Knight, Stasis Giant)
    BTLENEMY_FLAG_POISON_150 = 0x1000, // 150 HP per tick
    BTLENEMY_FLAG_POISON_200 = 0x2000  // 200 HP per tick
} BtlEnemyFlag;

// 60 bytes
typedef struct DatUnit
{
    u16 flags;         // 0x00. See 'UNIT_FLAG_'
    u16 id;            // 0x02
    u16 id2;           // 0x04
    u8 level;          // 0x06
    u16 hp;            // 0x08
    u16 sp;            // 0x0a
    u32 bad;           // 0x0c. See 'UNIT_BADSTATUS_*'
    s8 aiTactic;       // 0x10. See enum 'AiTactic'
    u8 pad_11[3];                // 0x11
    u32 buffFlags;               // 0x14. Bit per buff index that is active
    u32 buffClearFlags;          // 0x18. Buffs queued to be cleared (see datCalcApplyBuffClearQueue)
    u8 buffLevels[0xd];          // 0x1c. Signed 4-bit levels (-7..7), two per byte, low nibble first
    u8 buffTurns[0xf];        // 0x29. Turn counter of each buff, unsigned 4-bit values two per byte, low nibble first, indexed by buff index (datCalcAdvanceBuffTurns adds 1 per finished action up to 15, datCalcFindExpiredBuff reads them, datCalcClearBuff zeroes them)
    u16 passiveTrigger;          // 0x38. 0x1000 | skill id of the passive that fired last (0x121f for the rage bonus of datCalcCalcDamage)
    u8 pad_3a[2];                // 0x3a
} DatUnit;

typedef char DatUnitSizeCheck[(sizeof(DatUnit) == 0x3c) ? 1 : -1];

// One weighted entry of an enemy's spoils table (BtlEnemyData::entries)
typedef struct DatCalcSlotEntry
{
    u16 id;     // 0x00
    u8 weight;  // 0x02
    u8 pad_03;  // 0x03
} DatCalcSlotEntry;

// 0x3e bytes. One record of the enemy data table at 0x007ce410: the initial stats of an enemy unit, its analyze flags, spoils and
// attack skill. datUnitInit copies only level, HP and SP (and the flag bits) into the DatUnit, which has no stat fields: stats[5], skills[8] and
// the rest stay in this table and datCalc.c reads them by unit id (datCalcGetNaturalStat reads stats[], datCalcGetUnitSkills the skills). One type for every user of the table.
typedef struct BtlEnemyData
{
    u16 flags;         // 0x00. See BtlEnemyFlag
    u8 arcana;         // 0x02. See enum 'ArcanaId': the enemy's arcana (observed values 1..14 and 0x17 in both UNIT.TBL banks, not an enum bound; bsaMainGetArcanaIconFrame maps 1 to frame 0xa and 23 to 0x3b). The analyze panel draws its icon (bsaMainGetArcanaIconFrame) and the Strong / Effective / Deadly vs <arcana> equipment effects test it (datCalcCalcDamage)
    u8 level;          // 0x03
    u16 hp;            // 0x04
    u16 sp;            // 0x06
    u8 stats[5];       // 0x08. Base stats, indexed like the persona stat ids (0-4)
    u8 pad_0d;         // 0x0d
    u16 skills[8];     // 0x0e
    u16 analyzeFlags;  // 0x1e
    u16 exp;           // 0x20
    DatCalcSlotEntry entries[4]; // 0x22. Spoils: item id (an ordinary item, or a key item from 5000 up), weight (datCalcRollEnemySpoils picks one by weight). Item drops, not Persona or Shuffle Time card rolls: btlTargetAddEnemyRewards stores the winner as result.rewards[].dropItemId and brRootAddRewardItems hands it to the item inventory (key items through datAddKeyItem). The Coin payments are a separate table (sflRewardGetCoinRows)
    u16 specialSpoilFlag; // 0x32. Flag the special spoil needs: datCalcRollEnemySpoils only rolls it when this flag is set (datGetFlag)
    u16 specialSpoilId; // 0x34. The special spoil: an item id (datCalcRollEnemySpoils returns it, btlTargetAddEnemyRewards stores it as result.rewards[].dropItemId), 0 for none
    u8 specialSpoilChance; // 0x36. Percent chance of the special spoil (datCalcRand(100) < this)
    u8 unused37;         // 0x37
    u8 attackHitRate;  // 0x38. Hit rate percent of the enemy's physical attack: datCalcGetPhysicalAttackStat(unit, 1) returns it, damage term 17 uses it instead of the skill's hitRate
    u8 pad_39;         // 0x39
    u16 attackPower;   // 0x3a. Power of the enemy's physical attack: datCalcGetPhysicalAttackStat(unit, 0) returns it, damage term 19 uses it instead of the skill's power
    u16 skillId;       // 0x3c. Skill/weapon record the enemy attacks with
} BtlEnemyData;

typedef char BtlEnemyDataSizeCheck[(sizeof(BtlEnemyData) == 0x3e) ? 1 : -1];

// The enemy data table: one BtlEnemyData per enemy id (0x150 records)
extern BtlEnemyData* gBtlEnemyDataTable;

// 8 bytes
typedef struct DatUnitGenusBase
{
    u16 genus;     // 0x00. See enum 'UnitGenus'
    u16 count;     // 0x02
    DatUnit* unit; // 0x04
} DatUnitGenusBase;

/* DatUnitPc.battleParticipationFlags */
typedef enum
{
    DATUNITPC_PARTICIPATING = 0x1 // The unit takes part in this battle
} DatUnitPcFlag;

// 12 bytes
typedef struct DatUnitPc
{
    DatUnitGenusBase base; // 0x00
    u16 pad_08;            // 0x08
    u16 battleParticipationFlags; // 0x0a. Bit 0: the unit takes part in this battle (set for in-range party units at battle start and when a reinforcement joins, cleared for the extras left out and when a member escapes)
} DatUnitPc;

// 372 bytes
typedef struct DatUnitEc
{
    DatUnitGenusBase base; // 0x00
    u16 encountId;         // 0x08
    s16 pad_0a;            // 0x0a
    DatUnit units[6];      // 0x0c
} DatUnitEc;

DatUnitPc* datUnitCreatePc(u16 pcId);
DatUnitEc* datUnitCreateEc(u16 encountId);
DatUnit* datUnitEcAddEnemy(DatUnitEc* ec, u16 id);
void datUnitEcRemoveEnemy(DatUnitEc* ec, DatUnit* unit);
void datUnitDestroyGenus(DatUnitGenusBase* genusBase);
u32 datUnitIsGenusDefeated(DatUnitGenusBase* genusBase);
u16 datUnitUpdatePcFatigue(DatUnitGenusBase* genusBase);

u32 datUnitInit(DatUnit* unit, u8 genus, u16 id);

/* DatUnit.flags bits (UNIT_FLAG_ACTIVE and UNIT_FLAG_ENEMY are above). */
#define UNIT_FLAG_ENDURE_USED 0x8
#define UNIT_FLAG_NO_KNOCKDOWN 0x10
#define UNIT_FLAG_NO_STUMBLE 0x20
#define UNIT_FLAG_FORCE_ENDURE_RESULT 0x40 /* The guard returns zero, which still sets ENDURE. */
#define UNIT_FLAG_ALWAYS_HIT 0x80
#define UNIT_FLAG_NO_CRITICAL 0x100
#define UNIT_FLAG_HAS_COUNTER 0x200
#define UNIT_FLAG_ENDURING_SOUL_USED 0x400

#endif