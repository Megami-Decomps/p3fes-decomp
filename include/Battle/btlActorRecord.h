#ifndef BTLACTORRECORD_H
#define BTLACTORRECORD_H

#include "Battle/btlUnit.h"

#define BTL_ENEMY_MODEL_FLAG_SECOND_PASS_VISIBLE_ATOMICS 0x10

/* Per-actor battle parameter tables, indexed by held-weapon type (player), charId (party member) and enemy id.
 * Each record carries the model scale, the three animation-category pairs and the table that btlUnitInitFromCharId
 * hands to the unit. */
typedef struct BtlUnitAnimPair
{
    s16 first;
    s16 second;
} BtlUnitAnimPair;

// 0x10a bytes. Party member record, indexed by character id (gp-relative table pointer gBtlPartyActorRecords).
typedef struct BtlPartyActorRecord
{
    BtlActorGeometry geometry; // 0x00
    BtlActorGeometry geometry9; // 0x0a. Sphere for animation 9
    u16 scale;                // 0x14
    s16 unk_16;               // 0x16
    BtlUnitAnimPair anim[3];  // 0x18
    BtlUnitAnimInfo table[23]; // 0x24
} BtlPartyActorRecord;
typedef char BtlPartyActorRecordSizeCheck[(sizeof(BtlPartyActorRecord) == 0x10a) ? 1 : -1];

// 0xe8 bytes. Enemy record, indexed by character id (gp-relative table pointer gBtlEnemyActorRecordTable).
typedef struct BtlEnemyActorRecord
{
    BtlActorGeometry geometry; // 0x00
    BtlActorGeometry geometry9; // 0x0a. Sphere for animation 9
    u16 scale;                // 0x14. Model scale in percent
    u16 unused0016; // 0x16. MODEL.TBL block 2 column (8 on 280 of the 336 enemy rows, 4, 5, 7, 9, 10, 11 or 14 on the rest): table data nothing reads
    s16 modelFlags;           // 0x18. Model setup bits used by the load packet (btlAction tests bit 0 through a signed load)
    BtlUnitAnimPair anim[4];  // 0x1a. Only pair 0 is mapped by the EC attack categories 4/5/6 (btlUnit reads its count and interval); btlAction checks pairs 2/3 .first (== 1) and pair 2/3 .second (the move speed index of slot 0/1) for movement. No use is assigned to pair 1; the category mapping does not generalize to non-EC units
    BtlUnitAnimInfo table[19]; // 0x2a
} BtlEnemyActorRecord;
typedef char BtlEnemyActorRecordSizeCheck[(sizeof(BtlEnemyActorRecord) == 0xe8) ? 1 : -1];

// 0x128 bytes. Player record, indexed by held-weapon type (gp-relative table pointer gBtlPlayerActorRecords); scenario mode fills slot 7
// (0x818 = 7 * 0x128) from party record 3 (btlInitAnswerPlayerRecord).
typedef struct BtlPlayerActorRecord
{
    BtlActorGeometry geometry; // 0x00
    BtlActorGeometry geometry9; // 0x0a. Sphere for animation 9
    u16 scale;                // 0x14
    u16 unused0016; // 0x16. Written only by the record copy of btlInitAnswerPlayerRecord (from the party record column); MODEL.TBL block 0 holds 9 in all 8 rows
    BtlUnitAnimPair anim[3];  // 0x18
    BtlUnitAnimInfo table[26]; // 0x24
} BtlPlayerActorRecord;
typedef char BtlPlayerActorRecordSizeCheck[(sizeof(BtlPlayerActorRecord) == 0x128) ? 1 : -1];

extern const BtlEnemyActorRecord* gBtlEnemyActorRecordTable;
extern BtlPlayerActorRecord* gBtlPlayerActorRecords; // 007ce408
extern BtlPartyActorRecord* gBtlPartyActorRecords;

#endif
