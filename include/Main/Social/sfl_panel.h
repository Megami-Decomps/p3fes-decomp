#ifndef MAIN_SOCIAL_SFL_PANEL_H
#define MAIN_SOCIAL_SFL_PANEL_H

#include "Utils.h"
#include "rw/rwcore.h"

/* A quad is four Im2D vertices drawn as two triangles; the panel owns seven of them after its header words. */
typedef struct SflPanelQuad
{
    RwIm2DVertex vertices[4];
} SflPanelQuad;
typedef char SflPanelQuadSizeCheck[(sizeof(SflPanelQuad) == 0x100) ? 1 : -1];

typedef struct SflPanelWork
{
    u32 flags;           // 0x00
    s32 mode;            // 0x04
    s32 frame;           // 0x08
    s32 slot;            // 0x0c. Secondary raster index plus one
    SflPanelQuad secondary; // 0x10. Drawn with the secondary raster
    SflPanelQuad base;      // 0x110. Drawn with the base raster
    SflPanelQuad effect[2]; // 0x210
    SflPanelQuad glow[3];   // 0x410
} SflPanelWork;

void sflPanel0023f430(void);
void sflPanelShutdown(void);
void sflPanel0023d870(void);
void sflPanelDraw(void);
void sflPanel0023f3e0(void);
void func_0023d7f0(void);
void sflPanelUpdate(void);
void func_0023ee50(void);
void func_0023f010(void);
void func_0023f1d0(void);
u32 sflPanelIsAnimating(void);

/* sfl_panel's work: sfl_ground.c's init stores it, sfl_panel.c's functions work on it */
extern SflPanelWork* gSflPanelWork;      // 007ce318

#endif