#ifndef BTL_START_INFO_H
#define BTL_START_INFO_H

#include "Utils.h"
#include "Main/Battle/Data/datUnit.h"

// 8 bytes. Extra enemy group of the start info
typedef struct BtlStartInfoExtraUnit
{
    DatUnitGenusBase* genus; // 0x00
    f32 distance;            // 0x04. Distance from the hero when the group was scanned (field party scan)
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

#endif
