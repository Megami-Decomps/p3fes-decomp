#ifndef BR_FRIEND_H
#define BR_FRIEND_H

#include "Utils.h"

void brfAddFriendExperience(s32 pcId, s32 exp);
void func_001fb130(s32 pcId, s32 personaId);
void brfUpdateFriendEquip(void);
void func_001fa0d0(void);
void func_001fa4f0(u32 pcId);
u32 brfEvolvePartyPersonaCommand(void);

s32 func_001fb1b0(u32 source, u32 amount);

#endif
