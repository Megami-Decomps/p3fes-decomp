#ifndef MAIN_BATTLE_RESULT_BR_HERO_H
#define MAIN_BATTLE_RESULT_BR_HERO_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "fr_font_internal.h"

typedef struct BrHeroQuad {
    RwIm2DVertex vertices[4];
} BrHeroQuad;

typedef struct BrHeroWork {
    u32 flags;                   /* 0x0000 */
    u8 pad_0004[0xc];
    BrHeroQuad socialIcons[6];   /* 0x0010 */
    BrHeroQuad backdrop[3];     /* 0x0610 */
    BrHeroQuad rankBars[3];      /* 0x0910 */
    BrHeroQuad rankProgress[3];  /* 0x0c10 */
    BrHeroQuad rankBadges[3];    /* 0x0f10 */
    s32 rank[3];                 /* 0x1210 */
    u32 pad_121c;
    BrHeroQuad detailBackdrop;   /* 0x1220 */
    BrHeroQuad scrollPanels[2];  /* 0x1320 */
    BrHeroQuad statistics;       /* 0x1520 */
    u32 level;                   /* 0x1620 */
    s32 hp;                      /* 0x1624 */
    s32 maxHp;                   /* 0x1628 */
    s32 sp;                      /* 0x162c */
    s32 maxSp;                   /* 0x1630 */
    s32 condition;               /* 0x1634 */
    u8 pad_1638[0xc];
    u32 displayExpToNextLevel;              /* 0x1644. Experience still needed for the next level (next threshold minus current, 0 at the maximum), capped at 99999 and drawn as five digits; not total XP or the current award */
    u8 pad_1648[8];
    BrHeroQuad levelDigits[2];   /* 0x1650 */
    BrHeroQuad hpDigits[3];      /* 0x1850 */
    BrHeroQuad maxHpDigits[3];   /* 0x1b50 */
    BrHeroQuad hpBar;            /* 0x1e50 */
    BrHeroQuad spDigits[3];      /* 0x1f50 */
    BrHeroQuad maxSpDigits[3];   /* 0x2250 */
    BrHeroQuad spBar;            /* 0x2550 */
    u8 unk_2650[0x300];
    BrHeroQuad portraitBackdrop; /* 0x2950 */
    BrHeroQuad portrait;         /* 0x2a50 */
    FrFontLineLayout* name;     /* 0x2b50 */
    u8 pad_2b54[0xc];
    BrHeroQuad statusIcons[6];   /* 0x2b60 */
    BrHeroQuad expLabel;         /* 0x3160 */
    BrHeroQuad expBar;           /* 0x3260 */
    BrHeroQuad expIcon;          /* 0x3360 */
    BrHeroQuad expDigits[5];     /* 0x3460 */
    s32 scrollFrame;             /* 0x3960 */
} BrHeroWork;
typedef char BrHeroWork_size_must_be_0x3970[sizeof(BrHeroWork) == 0x3970 ? 1 : -1];

void brHeroInit(BrHeroWork* work);
void brHeroCreate(void);
void brHeroShutdown(void);
void brHeroRelease(void);
void brHeroUpdate(void);
void brHeroDraw(void);

#endif