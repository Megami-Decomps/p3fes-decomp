#ifndef BTL_START_INFO_H
#define BTL_START_INFO_H

#include "Utils.h"
#include "Main/Battle/Data/datUnit.h"

// 8 bytes. Extra enemy group of the start info
typedef struct BtlStartInfoExtraUnit
{
    DatUnitGenusBase* genus; // 0x00
    f32 distance;            // 0x04. Distance to PC 0 measured by the field scan (k_event): party members out of range become extra units and lose their participation. A party member, not an enemy group; consumers cast to DatUnitPc
} BtlStartInfoExtraUnit;

// 52 bytes
typedef struct BtlStartInfo
{
    u16 openingFlags;        // 0x00. Opening initiative conditions
    u16 pad_0002;
    DatUnitPc* partyUnits[4]; // 0x04
    DatUnitEc* enmUnits;      // 0x14
    u16 fldMajorId;           // 0x18
    u16 fldMinorId;           // 0x1a
    BtlStartInfoExtraUnit extraUnits[3]; // 0x1c
} BtlStartInfo;
typedef char BtlStartInfoSizeCheck[(sizeof(BtlStartInfo) == 0x34) ? 1 : -1];

/* BtlStartInfo.openingFlags at the field-to-battle handoff. The first two bits can coexist; neither alone guarantees initiative. */
#define BTL_OPENING_ENEMY_INITIATED            0x1
#define BTL_OPENING_ENEMY_ENGAGING_OR_PURSUING 0x2
#define BTL_OPENING_EXISTING_SKIRMISH          0x4
#define BTL_OPENING_ENEMY_WILL_NOT_ENGAGE      0x8

#endif
