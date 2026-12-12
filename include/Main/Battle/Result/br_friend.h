#ifndef BR_FRIEND_H
#define BR_FRIEND_H

#include "Utils.h"

void brfAddFriendExperience(s32 pcId, s32 exp);
void brfEvolvePartyPersona(s32 pcId, s32 personaId);
void brfUpdateFriendEquip(void);
void brfInitPartyMemberEquipment(void);
void brfApplyEquipmentPresets(u32 pcId);
u32 brfEvolvePartyPersonaCommand(void);

s32 brfGetPersonaLearnedSkillOrder(u32 source, u16 skillId);

#endif
