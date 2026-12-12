#ifndef MAIN_BATTLE_PANEL_BCM_PANEL_H
#define MAIN_BATTLE_PANEL_BCM_PANEL_H

#include "Utils.h"
void bcmPanelRefreshSkillRows(void);
void bcmPanelRefreshItemRows(void);
void bcmPanelRefreshOperationRows(void);
void bcmPanelRefreshPersonaRows(void);
void bcmPanelDrawPersonaTexts(void);
void bcmPanelRefreshOverlay(void);
void bcmPanelDrawOverlayTexts(void);
void bcmPanelDrawListFrameQuads(void);
void bcmPanelInitOverlayFrameQuads(void);
void bcmPanelDrawOverlayFrameQuads(void);
void bcmPanelDrawHintsAndDescription(void);
void bcmPanelInitConfirmedQuads(void);
void bcmPanelDrawConfirmedPanel(void);
void bcmPanelOpenSkillList(void);
void bcmPanelOpenPersonaList(void);
void bcmPanelCloseOverlay(void);
void bcmPanelShowConfirmedSkill(void);
void bcmPanelHideConfirmedSkill(void);
void bcmPanelShowConfirmedItem(void);
void bcmPanelHideConfirmedItem(void);
void bcmPanelDrawConfirmedPanelLayout(void);
void bcmPanelOpenItemList(void);
void bcmPanelDrawOperationList(void);
void bcmPanelDrawOperationTexts(void);
void bcmPanelDrawPersonaList(void);
void bcmPanelOpenOverlay(void);
void bcmPanelDrawOverlayList(void);
void bcmPanelInitListFrameQuads(void);
void bcmPanelDrawSkillList(void);
void bcmPanelDrawSkillTexts(void);
void bcmPanelDrawItemList(void);
void bcmPanelDrawItemTexts(void);
void bcmPanelInitFooterQuads(void);
void bcmPanelLayoutFooter(void);

void bcmPanelOpenOperationList(void);

#endif