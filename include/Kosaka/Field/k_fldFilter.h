#ifndef K_FLDFILTER_H
#define K_FLDFILTER_H

#include "Utils.h"
#include "rw/rwcore.h"
#include "Kernel/Kwln/kwln.h"

// 20 bytes
typedef struct FldFilterWork
{
    u8 unkData1[0x08];
    s32 unk_08;        // 0x08
    s32 unk_0c;        // 0x0c
    s32 unk_10;        // 0x10
} FldFilterWork;

void K_FldFilter_Init();
void K_FldFilter_Main();
// num of pixels in a single quad
#define FLDFILTER_QUAD_XPIXELS 80
#define FLDFILTER_QUAD_YPIXELS 64
#define FLDFILTER_GRID_WIDTH  (SCREEN_WIDTH / FLDFILTER_QUAD_XPIXELS)  // 8
#define FLDFILTER_GRID_HEIGHT (SCREEN_HEIGHT / FLDFILTER_QUAD_YPIXELS) // 7

// 256 bytes
typedef struct
{
    RwIm2DVertex vert[4]; // 0x00
} FilterQuad;

extern FilterQuad sFilterGrid[FLDFILTER_GRID_HEIGHT][FLDFILTER_GRID_WIDTH]; // 00872240

void fldFilterBeginTransition(s32 index, u32 type, s32 duration);

#endif