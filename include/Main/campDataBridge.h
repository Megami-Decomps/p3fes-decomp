#ifndef MAIN_CAMP_DATA_BRIDGE_H
#define MAIN_CAMP_DATA_BRIDGE_H

#include "type.h"

/* Camp data bridge (gCampDataBridge, g_data.c): the table is read by group and record index, both 16-bit. */
void FUN_0016bee0(u16 groupIdx, u16 recordIdx, void* out); /* a record's 16-byte help entry */
void FUN_0016bf80(u16 groupIdx, u16 recordIdx, void* out); /* a record's 0x20 bytes */
/* The camp data bridge table FUN_0016C2F0 builds: two groups (record rows and an auxiliary byte blob each). */
typedef struct CampDataBridgeRecord
{
    s16 axis0;                 /* +0x00 */
    s16 axis1;                 /* +0x02 */
    s16 axis2;                 /* +0x04 */
    s16 axis3;                 /* +0x06 */
    f32 value;                 /* +0x08 */
    u32 reserved0c;            /* +0x0c */
    u16 reserved10;            /* +0x10 */
    s16 helpIndex;             /* +0x12 */
    u32 color0;                /* +0x14 */
    u32 color1;                /* +0x18 */
    u32 reserved1c;            /* +0x1c */
} CampDataBridgeRecord;
typedef struct CampDataBridgeGroup
{
    s32 recordCount;           /* +0x00 */
    s32 auxiliaryCount;        /* +0x04 */
    CampDataBridgeRecord* records; /* +0x08 */
    u8* auxiliaryData;         /* +0x0c */
} CampDataBridgeGroup;
typedef struct CampDataBridgeRoot
{
    CampDataBridgeGroup groups[2];
} CampDataBridgeRoot;

extern CampDataBridgeRoot* gCampDataBridge; // 007cdfb0

#endif
