#ifndef MAIN_BATTLE_RESULT_SFL_ROOT_H
#define MAIN_BATTLE_RESULT_SFL_ROOT_H

#include "Utils.h"
#include "datCalendar.h"
#include "Main/Battle/Result/br_card.h"
void sflRootRequestGroundArchive(KwlnTask *task);
u32 sflRootIsGroundArchivePending(KwlnTask *task);
void sflRootStartGroundBanners(KwlnTask *task);
u32 sflRootAreGroundBannersPending(KwlnTask *task);
void sflRootShowReaperLimitCardMessage(void);
u32 sflRootAreCardLoadsIdle(KwlnTask* task);
void sflRootStoreSetupParams(KwlnTask *task, const BrCardSetupParams *params);
void sflRootShowPickedCardMessage(KwlnTask *task);
void sflRootBuildCardList(KwlnTask *task);
void sflRootCreateShuffleCommand(void);
u32 sflRootIsTutorialPending(void);
void sflRootBeginReward(void);
void sflRootEndShuffle(void);
void sflRootStartCardSelection(void);
void sflRootBeginReshuffle(void);
void sflRootAdvancePickCounter(void);
u32 sflRootHasHeroPersona(u16 personaId);

#endif