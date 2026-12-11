#ifndef MAIN_SOCIAL_PB_MAIN_H
#define MAIN_SOCIAL_PB_MAIN_H

#include "Utils.h"
typedef struct DatUnit DatUnit;
u32 pbTryAutoHeal(u8* event);
int pbAddFriendExpFromEnemy(u8* event, DatUnit* target);
void pbCollectHealSkillCards(u8* event, u32* result, s32* count);
void pbUseSkillCard(u8* src, u8* dst, u32 skillId);
void pbUseBestHealSkillCard(u8* persona, u32* skills, s32 count);

#endif