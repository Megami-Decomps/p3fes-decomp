#ifndef DATPERSONATYPES_H
#define DATPERSONATYPES_H

#include "Utils.h"
#include "GameIds/skillIds.h"

#define PERSONA_FLAG_VALID      (1 << 0) // not sure of this name
#define PERSONA_FLAG_HEART_ITEM (1 << 2)
#define PERSONA_FLAG_HEART_ITEM_GIFT 0x8

#define PERSONA_MAX_SKILLS 8
#define PERSONA_SKILL_SLOT_EMPTY 0 /* empty instance slot, not a global skill ID */
#define PERSONA_PARTY_LEARN_SLOTS 32
#define PERSONA_NORMAL_LEARN_SLOTS 16

/* Definition flags that skip registration, not instance flags. */
#define DAT_PERSONA_DEF_SKIP_REGISTER_08 0x08
#define DAT_PERSONA_DEF_SKIP_REGISTER_20 0x20


typedef enum
{
    PERSONA_STAT_STRENGTH,
    PERSONA_STAT_MAGIC,
    PERSONA_STAT_ENDURANCE,
    PERSONA_STAT_AGILITY,
    PERSONA_STAT_LUCK,
    PERSONA_STAT_MAX
} PersonaStats;

// 14 bytes (0x0e): one row of the persona definition table (gPersonaTable), indexed by persona ID
typedef struct DatPersonaTableEntry
{
    u16 flags;                         // 0x00. Bits 3 and 5 exclude the entry from the compendium tally
    u8 arcana;                         // 0x02. Arcana (the fusion list draws its icon variant from it, the shop skill list
                                       //       sorts by it)
    u8 baseLevel;                      // 0x03
    u8 naturalStats[PERSONA_STAT_MAX]; // 0x04
    u8 unk_09;                         // 0x09
    u16 skillInheritanceWeightRow;     // 0x0a. Row (0-17) of the skill inheritance weight table sFclCombineSkillWeights (fclCombineSkillWeight)
    u8 heartItemChance;                // 0x0c. Heart Item chance in percent (x moon scale in fusion)
    u8 arrivalLine;                    // 0x0d. Arrival line 0-37: message record 21 + index of msg_combine.bmd (fclCombineGetArrivalMessage)
} DatPersonaTableEntry;

typedef char DatPersonaTableEntry_size_must_be_0x0e[sizeof(DatPersonaTableEntry) == 0x0e ? 1 : -1];

/* The persona definition table (0x007ce420): one 14-byte row per persona ID. */
extern DatPersonaTableEntry* gPersonaTable;

/* DatPersonaLearnEntry::type (the type of a row of a persona's learn table; the skill walkers of brp_seq.c and the result screen stop at 0). */
typedef enum DatPersonaLearnType
{
    PERSONA_LEARN_END      = 0, /* brpSeq* walkers stop at type 0 (the table has 0x10 entries, the unused tail is 0) */
    PERSONA_LEARN_SKILL    = 1, /* the only type counted / listed as a skill to learn (brpSeqCountSkillsToLearn, brpSeqGetLearnEntry, brpSeqCountUpcomingSkills) */
    PERSONA_LEARN_UNUSED_2 = 2, /* medium: NORMAL (compendium) learn tables have no valid row of this type: K_ASSERT(0, 0x4bc) in brpSeqCollectOwnedAndLearnableSkills, K_Assert at 0x612 / 0x644 / 0x686 in the counters. The PARTY learn table (DatPersonaPartyLearnTable) does use it: brfAddFriendExperience (br_friend.c) walks the rows of the levels gained in table order, type 1 adds the skill (datPersonaSetSkill) and type 2 removes it (datPersonaResetSkill), so a replacement is a type 2 row for the old skill placed before the type 1 row for the new one */
    PERSONA_LEARN_UNUSED_3 = 3, /* medium: K_ASSERT(0, 0x4cc) in the same function */
    PERSONA_LEARN_BIRTH    = 4 /* medium: skipped by the skill walkers; brpSeqHasBirthReward looks for an entry of this type at or below the persona's level: the birth reward (evolve / gift) marker */
} DatPersonaLearnType;

// 4 bytes (0x04): skill learn table entry
typedef struct DatPersonaLearnEntry
{
    u8 level;    // 0x00
    s8 type;     // 0x01
    u16 skillId; // 0x02
} DatPersonaLearnEntry;

typedef char DatPersonaLearnEntry_size_must_be_0x04[sizeof(DatPersonaLearnEntry) == 0x04 ? 1 : -1];

// 0x46 bytes (70 bytes): gDatPersonaLearnTable entry (compendium persona)
typedef struct DatPersonaNormalLearnTable
{
    u8 statWeight[PERSONA_STAT_MAX];    // 0x00. Chance weights of the stats at a level-up
    u8 pad_05;                          // 0x05
    DatPersonaLearnEntry skills[0x10];  // 0x06
} DatPersonaNormalLearnTable;

typedef char DatPersonaNormalLearnTable_size_must_be_0x46[sizeof(DatPersonaNormalLearnTable) == 0x46 ? 1 : -1];

// 007ce428. One record per compendium persona id
extern DatPersonaNormalLearnTable* gDatPersonaLearnTable;

// 0x28 bytes (40 bytes): what a persona's stored experience would give it: filled by datPersonaRollLevelUps (the roll), applied to the persona by datPersonaApplyLevelUps
typedef struct DatPersonaLevelUpResult
{
    u8 levelsGained;                        // 0x00. Levels the experience reaches above the persona's level
    u8 unused01[0x21];                        // 0x01
    u8 statGains[PERSONA_STAT_MAX];         // 0x22. Natural stat points gained over those levels
    u8 pad_27;                              // 0x27
} DatPersonaLevelUpResult;

typedef char DatPersonaLevelUpResult_size_must_be_0x28[sizeof(DatPersonaLevelUpResult) == 0x28 ? 1 : -1];

// 0x15 bytes. The name of one arcana
typedef struct DatArcanaName
{
    char text[0x15];
} DatArcanaName;

// 0x13 bytes. The name of one character (enemy units: indexed by charId)
typedef struct DatCharName
{
    char text[0x13];
} DatCharName;

// 0x11 bytes. The name of one persona
typedef struct DatPersonaName
{
    char text[0x11];
} DatPersonaName;

extern const DatCharName* gDatCharNames;       // 007ce4e8. Indexed by charId
extern const DatArcanaName* gDatArcanaNames;   // 007ce4f0. Indexed by arcana
extern const DatPersonaName* gDatPersonaNames; // 007ce4e4. Indexed by persona id

// 52 bytes
typedef struct DatPersonaWork
{
    u16 flags;                         // 0x00
    u16 id;                            // 0x02
    u8 level;                          // 0x04
    u8 unused0005;                         // 0x05
    u32 exp;                       // 0x08 For characters other than HERO, their exp is linked to their persona
    u16 skills[PERSONA_MAX_SKILLS];    // 0x0c See enum 'SkillId'
    u8 naturalStats[PERSONA_STAT_MAX]; // 0x1c stats gained naturally. See enum PersonaStats
    u8 bonusStats[PERSONA_STAT_MAX];   // 0x21 stats gained through incense cards. See enum PersonaStats
    u8 stats3[PERSONA_STAT_MAX];       // 0x26. Third stat layer: cleared on initialization, receives fusion stat carry and is copied on accident.
                                       //       Evolution can copy the old bonusStats here. Lifetime outside these paths unresolved.
    u8 pad_2b;                         // 0x2b
    u32 unused002c;                        // 0x2c
    u32 unused0030;                        // 0x30
} DatPersonaWork;

typedef char DatPersonaWork_size_must_be_0x34[sizeof(DatPersonaWork) == 0x34 ? 1 : -1];

/* Special transparency paths selected by datGetPersonaModelKind. DIRECT_ATOMICS also changes the alpha test.
 * ENVMAP_PASS requests the battle material pass; the facility handler ignores that case. */
typedef enum PersonaModelFlag
{
    PERSONA_MODEL_FLAG_DIRECT_ATOMICS             = 0x2,
    PERSONA_MODEL_FLAG_CLEAR_SPECIAL_TRANSPARENCY = 0x4,
    PERSONA_MODEL_FLAG_ENVMAP_PASS                = 0x8
} PersonaModelFlag;

/* Persona roster predicates in the arcana list. */
typedef enum PersonaTableFlag
{
    PERSONA_TABLE_FLAG_PARTY             = 0x10,
    PERSONA_TABLE_FLAG_REQUIRES_MAX_LINK = 0x40
} PersonaTableFlag;

#endif
