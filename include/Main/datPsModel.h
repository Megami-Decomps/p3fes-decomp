#ifndef MAIN_DAT_PS_MODEL_H
#define MAIN_DAT_PS_MODEL_H

#include "type.h"

/* Persona model display table (gDatPsModelTable, g_data.c): the file "facility/ps_model.bin" that datPsModelLoadTable loads. It holds one record per
 * (group, persona id): where the persona's model stands, which animation it starts with, its scale, angle, opacity, light colours and view
 * offset. The getters take the group and the persona id, both 16-bit. */
void datPsModelGetLightRotation(u16 group, u16 personaId, void* outQuat); /* a group's 16-byte light rotation quaternion, picked by the record's lightRotationIdx */
void datPsModelGetRecord(u16 group, u16 personaId, void* outRecord); /* a record's 0x20 bytes */
/* The table datPsModelLoadTable builds: two groups (0x20-byte records and 16-byte light rotation quaternions each). */
typedef struct DatPsModelRecord
{
    s16 offsetX;               /* +0x00. Added to the model position */
    s16 offsetY;               /* +0x02 */
    s16 offsetZ;               /* +0x04 */
    s16 startAnimationId;      /* +0x06. Animation the model starts with (mdlAnimSet at frame 0) */
    f32 scale;                 /* +0x08. Uniform model scale */
    f32 angle;                 /* +0x0c. Rotation in degrees (RwMatrixRotate) */
    u16 opacity;               /* +0x10. The colour alpha is scaled by opacity / 255 */
    s16 lightRotationIdx;      /* +0x12. Index of the 16-byte quaternion in the group's lightRotations */
    u32 ambientColor;          /* +0x14. RGBA of the ambient light */
    u32 directionalColor;      /* +0x18. RGBA of the directional light */
    s16 viewOffsetX;           /* +0x1c. Signed camera view offset x: fclMisc normalizes it by 640 for RwCameraSetViewOffset (not a width) */
    s16 viewOffsetY;           /* +0x1e. Signed camera view offset y, normalized by 448 (retail group 1 pairs are mostly (-140, -13); group 0 is all zero) */
} DatPsModelRecord;
typedef struct DatPsModelGroup
{
    s32 recordCount;           /* +0x00 */
    s32 lightRotationCount;    /* +0x04 */
    DatPsModelRecord* records; /* +0x08 */
    u8* lightRotations;        /* +0x0c. lightRotationCount quaternions of 16 bytes */
} DatPsModelGroup;
typedef struct DatPsModelTable
{
    DatPsModelGroup groups[2];
} DatPsModelTable;

extern DatPsModelTable* gDatPsModelTable; // 007cdfb0

#endif
