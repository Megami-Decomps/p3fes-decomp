#ifndef MAIN_SOCIAL_SFL_GROUND_H
#define MAIN_SOCIAL_SFL_GROUND_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct SflGroundVec2
{
    f32 x;
    f32 y;
} SflGroundVec2;

typedef struct SflGroundColor
{
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} SflGroundColor;
/* The screen vertex (0x40 bytes) is the RenderWare 2D vertex; a sprite is four of them. */
typedef RwIm2DVertex SflGroundVertex;

typedef struct SflGroundQuad
{
    SflGroundVertex vertex[4];
} SflGroundQuad;

typedef struct SflGroundBanner
{
    SflGroundQuad quad[2];
} SflGroundBanner;

typedef struct SflGroundParticle
{
    u32 flags;          /* 0x000 */
    u32 kind;           /* 0x004 */
    u8 pad_008[8];
    SflGroundQuad quad; /* 0x010 */
    s32 age;            /* 0x110 */
    s32 life;           /* 0x114 */
    SflGroundVec2 start;    /* 0x118 */
    SflGroundVec2 end;      /* 0x120 */
    u8 pad_128[8];
} SflGroundParticle;

typedef struct SflGroundRibbon
{
    u8 pad_00[0x10];
    SflGroundQuad quad[4];  /* 0x010 */
    f32 phase;          /* 0x410 */
    u32 counter;        /* 0x414 */
    u32 seed;           /* 0x418 */
    u8 pad_41c[4];
} SflGroundRibbon;

typedef struct BpeIconWork
{
    RwV3d position[0x80]; /* 0x000 */
    struct BpeIconObject* object;  /* 0x600 */
    u32 flags;              /* 0x604 */
    RwV3d center;         /* 0x608 */
    SflGroundColor color;   /* 0x614 */
} BpeIconWork;
typedef char BpeIconWorkSize[(sizeof(BpeIconWork) == 0x618) ? 1 : -1];

/* Both battle result scenes embed the background and its icon effect together. */
typedef struct SflGroundWork
{
    u32 flags;                      /* 0x0000 */
    s32 timer;                      /* 0x0004 */
    s32 stage;                      /* 0x0008 */
    u32 mode;                       /* 0x000c */
    SflGroundQuad background;       /* 0x0010 */
    SflGroundBanner banner[6];      /* 0x0110 */
    SflGroundParticle particle[48]; /* 0x0d10 */
    SflGroundQuad flashA;           /* 0x4610 */
    SflGroundQuad flashB;           /* 0x4710 */
    SflGroundRibbon ribbon[7];      /* 0x4810 */
    SflGroundQuad strip[6];         /* 0x64f0 */
    s32 stripTimer;                 /* 0x6af0 */
    u8 pad_6af4[0x0c];
    SflGroundVertex grid[9 * 11];    /* 0x6b00 */
    u16 cellIndex[80 * 6];           /* 0x83c0 */
    BpeIconWork icon;                 /* 0x8780 */
    u8 pad_8d98[8];
} SflGroundWork;
typedef char SflGroundWorkSize[(sizeof(SflGroundWork) == 0x8da0) ? 1 : -1];

void sflEffIconInit(BpeIconWork* icon);
void sflEffIconBuild(BpeIconWork* icon);
void sflEffIconSetColor(BpeIconWork* icon, const SflGroundColor* color);
void sflEffIconUpdate(BpeIconWork* icon);
void sflEffIconDraw(BpeIconWork* work);
void sflEffIconDestroy(BpeIconWork* icon);

void sflGroundShutdown(void);
void sflGroundStartBanners(void);
void sflGroundStartDoubleUpRibbons(void);
void sflGroundStartLastChanceRibbons(void);
void sflGroundStartFlash(void);
void sflGroundStartBackdrop(void);
void sflGroundInitParticles(void);
void sflGroundInitBackground(void);
void sflGroundUpdate(void);
u32 sflGroundIsBannerPhaseActive(void);
u32 sflGroundIsDoubleUpRibbonsActive(void);
u32 sflGroundIsLastChanceRibbonsActive(void);
u32 sflGroundIsFlashActive(void);
void sflPanelInit(void* work);
void sflGroundInit(SflGroundWork* work);

void sflGroundInitBanner(struct SflGroundBanner* banner);

void sflGroundDrawBanner(struct SflGroundBanner* banner);

#endif