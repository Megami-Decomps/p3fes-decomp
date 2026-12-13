#ifndef BSA_MAIN_H
#define BSA_MAIN_H

#include "rw/rwplcore.h"
#include "Main/Battle/Cmd/bsa_queries.h"

struct FrFontLineLayout;

typedef struct BsaQuad
{
    RwIm2DVertex vertices[4];
} BsaQuad;

/* Analyze panel state. flags are BSA_FLAG_* (bsa_main.c); resource and entries are the enemy and skill text lists, whose font release can be deferred (bsaMainReleaseAnalyzeText); it is not voice playback. */
typedef struct BsaAnalyzeState
{
    s32 state;                      /* 0x00 */
    u32 flags;                      /* 0x04 */
    u32 unitId;                     /* 0x08 */
    u16 enemyId;                    /* 0x0c */
    u16 pad_000e;                     /* 0x0e */
    struct FrFontLineLayout* resource;   /* 0x10 */
    struct FrFontLineLayout* entries[8]; /* 0x14 */
    s32 count;                      /* 0x34 */
} BsaAnalyzeState;

typedef struct BsaSpritePair
{
    BsaQuad top;
    BsaQuad bottom;
} BsaSpritePair;

typedef struct BsaLockedLabel
{
    BsaQuad start;
    BsaQuad text;
    BsaQuad fill;
    BsaQuad end;
} BsaLockedLabel;

typedef struct BsaReadout2
{
    s32 value;
    u8 pad_0004[12];
    BsaQuad digits[2];
} BsaReadout2;

typedef struct BsaReadout4
{
    s32 value;
    u8 pad_0004[12];
    BsaQuad digits[4];
} BsaReadout4;

typedef struct BsaWork
{
    BsaAnalyzeState analyze;
    u8 pad_0038[8];
    BsaQuad pane[11];               /* 0x0040 */
    BsaQuad affinityCells[9];       /* 0x0b40 */
    BsaQuad header[4];              /* 0x1440 */
    BsaQuad attackIcons[9];         /* 0x1840 */
    BsaSpritePair skillLeft[8];     /* 0x2140 */
    BsaSpritePair skillRight[8];    /* 0x3140 */
    BsaQuad skillIcons[8];          /* 0x4140 */
    BsaQuad enemyBadges[3];         /* 0x4940 */
    BsaReadout2 level;              /* 0x4c40 */
    BsaReadout4 hp;                 /* 0x4e50 */
    BsaReadout4 sp;                 /* 0x5260 */
    s32 affinities[9];              /* 0x5670 */
    u8 pad_5694[0xc];
    BsaQuad affinityMarkers[9];     /* 0x56a0 */
    s32 attackElement;                    /* 0x5fa0. Element of the enemy's attack skill 0 (datCalcGetSkillAttribute); not a status effect */
    u8 pad_5fa4[0xc];
    BsaQuad attackElementIcon;            /* 0x5fb0. Element icon: frame 0x16 + element, or 0x3c for the Elizabeth/Almighty exception */
    BsaLockedLabel levelHidden;     /* 0x60b0 */
    BsaLockedLabel hpHidden;        /* 0x64b0 */
    BsaLockedLabel spHidden;        /* 0x68b0 */
    BsaLockedLabel affinityHidden;  /* 0x6cb0 */
    BsaLockedLabel skillsHidden[8]; /* 0x70b0 */
    BsaQuad banners[6];             /* 0x90b0 */
    BsaSpritePair darkSkillRows[8]; /* 0x96b0 */
    s32 transitionFrame;           /* 0xa6b0 */
    s32 transitionMode;            /* 0xa6b4 */
    s16 skillFrame[8];             /* 0xa6b8 */
} BsaWork;

typedef char BsaWorkSizeCheck[(sizeof(BsaWork) == 0xa6d0) ? 1 : -1];

void bsaMainInit(BsaWork* work);
void bsaMainBeginClose(BsaWork* work);
void bsaMainUpdate(BsaWork* work);
void bsaMainDraw(BsaWork* work);
void bsaMainReleaseAnalyzeText(BsaWork* work);

#endif
