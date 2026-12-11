#ifndef MAIN_SOCIAL_SFL_GROUND_H
#define MAIN_SOCIAL_SFL_GROUND_H

#include "Utils.h"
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
void sflGroundInit(void* memory);

void sflGroundInitBanner(struct SflGroundBanner* banner);

void sflGroundDrawBanner(struct SflGroundBanner* banner);

#endif