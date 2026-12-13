#ifndef MAIN_DATSKILL_H
#define MAIN_DATSKILL_H

#include "type.h"

/* Skill table queries and skill application on the party (g_data_2.c). A skill id is a u16 everywhere: the definitions widen it
 * (andi) only where they compare or index with it and hand it on unmasked to the next u16 parameter, and callers narrow at the
 * call. The Camp unit (h_camp.c and its parts) still declares these itself and can include this header instead. */
s16 datGetSkillUseClass(u16 skillId);
s32 datIsSkillUsableInCamp(u16 skillId);
u16 datGetPcSkillCostType(s16 player, u16 skillId);
u32 datGetPcSkillCost(s16 player, u16 skillId);
s32 datGetPcSkillUsability(s16 player, u16 id);
s32 datApplyPcSkill(s16 userPcId, s16 targetPcId, u16 skillId, u32 extra);
u16 datGetSkillKind(u16 id);
u16 datGetSkillTargetKind(u16 id);
s32 datGetPcSkillNoEffectFlags(s16 userPcId, s16 targetPcId, u16 skillId, u32 extra);
void datPreviewPcSkillEffect(s16 player, s16 sourcePlayer, u16 skillId, int mode, void* outPhys, void* outMagic, void* outSpecial);

#endif
