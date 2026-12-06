#ifndef BTLSKILLDATA_H
#define BTLSKILLDATA_H

#include "Utils.h"

// One row of the 0x2c-byte skill/item data table (gBtlSkillTable, indexed by skill id).
typedef struct BtlSkillData
{
    u8 flags;       // 0x00 bit 1: physical (the user swings its weapon and moves to the target), bit 3: usable in battle, bit 5: ...
    u8 flags2;      // 0x01
    u8 unk_02;      // 0x02. 1: a movement command (btlCommandIsMovement)
    u8 costType;    // 0x03. 1 = costs HP, 2 = costs SP
    u16 costRate;   // 0x04 percent of max HP/SP, or the flat cost when bit 4 of flags is clear
    u16 costBase;   // 0x06 flat amount added to the percentage
    u8 kind;        // 0x08
    u8 targetKind;  // 0x09
    u8 targetRange; // 0x0a
    u8 unk_0b;
    u16 effectId;   // 0x0c
    u8 hitRate;     // 0x0e. Percent: 0 never hits, 100 or more always hits (FUN_00309490), damage term 17 for non-physical skills
    u8 minHits;     // 0x0f. Fewest hits of the skill (FUN_0030b9a0: a random count from minHits to maxHits)
    u8 maxHits;     // 0x10. Most hits of the skill
    u8 effectKind;  // 0x11. HP effect kind of FUN_00303130 (5 heal, 9 heal % of current, 0xb heal % of max, 4/8/10/13 fixed damage kinds, 1/12/14 formula damage)
    s16 power;      // 0x12. HP power of FUN_00303130
    u8 spEffectKind; // 0x14. SP effect kind of FUN_00303130
    u8 unk_15;
    s16 spPower;    // 0x16. SP power of FUN_00303130
    u8 type;        // 0x18
    u8 statusRate;  // 0x19. Base chance in percent of the bad status the skill inflicts: 100 or more always lands, otherwise FUN_0030fc40's formula decides (FUN_00305970; damage-formula term 18)
    u8 unk_1a[2];
    u32 badStatusMask; // 0x1c. Bad-status set as UNIT_BADSTATUS_* bits (low 24 bits): inflicted by type 1 skills (type 3 picks one bit at random), cured by type 2 skills; a type 1 skill with the DEAD bit is an instant-death skill (func_002d6620, FUN_0030af00)
    u32 conditions; // 0x20 bitmask checked against each target's resist flags
    u8 unk_24;      // 0x24
    u8 critRate;    // 0x25. Percent chance of a critical: 0 never rolls one, 100 always (FUN_0030a740), damage term 20
    u8 unk_26[2];   // 0x26. Damage term 21 reads the first byte
    u16 damageFloor; // 0x28. Lower bound of the damage work value in FUN_00303130
    u8 unk_2a[2];
} BtlSkillData;

/* The skill/item table (0x007ce3f8, a gp global). */
extern BtlSkillData* gBtlSkillTable;

/* The per-weapon table (0x007ce484, a gp global pointer): the hit-rate percent per held-weapon type and hit class (func_002d6620 divides the
 * entry by 100), then the hit animation id per weapon type and hit (btlAction). Both halves are eight rows of three u8 columns. */
typedef struct BtlWeaponTable
{
    u8 hitRates[8][3];  // 0x00
    u8 animation[8][3]; // 0x18
} BtlWeaponTable;
extern BtlWeaponTable* gBtlWeaponTable;

#endif
