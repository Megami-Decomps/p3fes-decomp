#ifndef K_FLDFILTER_H
#define K_FLDFILTER_H

#include "Utils.h"
#include "rw/rwcore.h"
#include "Kernel/Kwln/kwln.h"

// 20 bytes. Task data of the 'field filter' task (K_Fldrc_CreateFilterTask)
typedef struct FldFilterWork
{
    u32 pad_0000;      // 0x00
    s32 filterIndex; // 0x04. fldFilterBeginTransition's index
    u32 filterType;  // 0x08. Its type (1 when the task is created)
    u32 alpha;       // 0x0c. The value K_Fldrc_SetFilterAlpha hands to K_FldFilter_SetAlpha (200 when the task is created)
    s32 duration;    // 0x10. Its duration in frames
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