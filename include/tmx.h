#ifndef TMX_H
#define TMX_H

#include "Utils.h"

/* TmxHeader::pixelFormat / paletteFormat: the PS2 GS pixel storage mode numbers (PSMCT32 0, PSMCT24 1, PSMCT16 2, PSMCT16S 0x0a, PSMT8 0x13, PSMT4 0x14, PSMT8H 0x1b, PSMT4HL 0x24,
 * PSMT4HH 0x2c); uttmxCreateRasterFromTmx switches on them (the palette format is 0 = PSMCT32, 2 / 0xa = 16 bit). Names and evidence: the w6-eff enum proposals and their review
 * (docs/notes/recovery-inventory-64.md; w6rev-eff checked the numbers against the switch). */
typedef enum TmxPixelFormat
{
    TMX_PSMCT32 = 0x00,  /* 32 bit */
    TMX_PSMCT24 = 0x01,  /* 24 bit: the raster transfer is requested as width * height * 4 bytes (uttmx.c), while the RGB decoder tmxConvertRgb24 (h_sndcom.c) reads 3 source bytes per pixel and writes alpha 255 */
    TMX_PSMCT16 = 0x02,  /* 16 bit */
    TMX_PSMCT16S = 0x0a, /* 16 bit */
    TMX_PSMT8 = 0x13,    /* 8 bit indexed (raster flag 0x2000) */
    TMX_PSMT4 = 0x14,    /* 4 bit indexed (flag 0x4000) */
    TMX_PSMT8H = 0x1b,   /* 8 bit indexed (flag 0x2000) */
    TMX_PSMT4HL = 0x24,  /* 4 bit (flag 0x4000) */
    TMX_PSMT4HH = 0x2c   /* 4 bit (flag 0x4000) */
} TmxPixelFormat;

#define TMX_VERSION_2 2

/* On-disk TMX0 header, followed by palettes and pixel data at +0x40. */
typedef struct TmxHeader
{
    u8 version;
    u8 mustBeZero;
    u8 pad02[2];
    s32 fileSize;
    u8 magic[4];
    u8 pad0C[4];
    u8 paletteCount;
    u8 paletteFormat;
    u16 width;
    u16 height;
    u8 pixelFormat;
    u8 pad17[0x29];
} TmxHeader;

#endif
