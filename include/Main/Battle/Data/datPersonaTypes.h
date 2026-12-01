#ifndef DATPERSONATYPES_H
#define DATPERSONATYPES_H

#include "Utils.h"

#define PERSONA_FLAG_VALID      (1 << 0) // not sure of this name
#define PERSONA_FLAG_HEART_ITEM (1 << 2)

#define PERSONA_MAX_SKILLS 8

typedef enum
{
    SKILL_SLASH_ATTACK,
    SKILL_AGI,
    SKILL_AGILAO,
    SKILL_AGIDYNE,
    SKILL_MARAGI,
    SKILL_MARAGION,
    SKILL_MARAGIDYNE,
    SKILL_MARALAGIDYNE,
    SKILL_008,
    SKILL_RAGNAROK,
    SKILL_GARU,
    SKILL_GARULA,
    SKILL_GARUDYNE,
    SKILL_MAGARU,
    SKILL_MAGARULA,
    SKILL_MAGARUDYNE,
    SKILL_010,
    SKILL_011,
    SKILL_PANTA_RHEI,
    SKILL_BUFU,
    SKILL_BUFULA,
    SKILL_BUFUDYNE,
    SKILL_MABUFU,
    SKILL_MABUFULA,
    SKILL_MABUFUDYNE,
    SKILL_019,
    SKILL_01A,
    SKILL_NIFLHEIM,
    SKILL_ZIO,
    SKILL_ZIONGA,
    SKILL_ZIODYNE,
    SKILL_MAZIO,
    SKILL_MAZIONGA,
    SKILL_MAZIODYNE,
    SKILL_022,
    SKILL_023,
    SKILL_THUNDER_REIGN,
    SKILL_REGENERATE1 = 547,
    SKILL_REGENERATE2,
    SKILL_REGENERATE3,
    SKILL_INVIGORATE1,
    SKILL_INVIGORATE2,
    SKILL_INVIGORATE3,
    SKILL_SPRINGOFLIFE1 = 607,
    SKILL_SPRINGOFLIFE2,
} Skills;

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
    u16 unk_0a;                        // 0x0a. Row of the skill inheritance rate table (FUN_003d74f0)
    u8 accidentRate;                   // 0x0c. Fusion accident rate
    u8 unk_0d;                         // 0x0d. Index into the fusion result table (fclCombineMisc003d74b0)
} DatPersonaTableEntry;

typedef char DatPersonaTableEntry_size_must_be_0x0e[sizeof(DatPersonaTableEntry) == 0x0e ? 1 : -1];

/* The persona definition table (0x007ce420): one 14-byte row per persona ID. */
extern DatPersonaTableEntry* gPersonaTable;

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
    u8 unk_05;                          // 0x05
    DatPersonaLearnEntry skills[0x10];  // 0x06
} DatPersonaNormalLearnTable;

typedef char DatPersonaNormalLearnTable_size_must_be_0x46[sizeof(DatPersonaNormalLearnTable) == 0x46 ? 1 : -1];

// 007ce428. One record per compendium persona id
extern DatPersonaNormalLearnTable* gDatPersonaLearnTable;

// 0x28 bytes (40 bytes): result buffer filled by func_00175ce0
typedef struct DatPersonaInitBonus
{
    u8 bonusLevel;                          // 0x00
    u8 unk_01[0x21];                        // 0x01
    u8 bonusNaturalStats[PERSONA_STAT_MAX]; // 0x22
    u8 unk_27;                              // 0x27
} DatPersonaInitBonus;

typedef char DatPersonaInitBonus_size_must_be_0x28[sizeof(DatPersonaInitBonus) == 0x28 ? 1 : -1];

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
    u8 unk_05;                         // 0x05
    u32 nextExp;                       // 0x08 For characters other than HERO, their exp is linked to their persona
    u16 skills[PERSONA_MAX_SKILLS];    // 0x0c See enum 'Skills'
    u8 naturalStats[PERSONA_STAT_MAX]; // 0x1c stats gained naturally. See enum PersonaStats
    u8 bonusStats[PERSONA_STAT_MAX];   // 0x21 stats gained through incense cards. See enum PersonaStats
    u8 stats3[PERSONA_STAT_MAX];       // 0x26 temporary stat modifiers. See enum PersonaStats
    u8 unk_2b;                         // 0x2b
    u32 unk_2c;                        // 0x2c
    u32 unk_30;                        // 0x30
} DatPersonaWork;

typedef char DatPersonaWork_size_must_be_0x34[sizeof(DatPersonaWork) == 0x34 ? 1 : -1];

#endif
