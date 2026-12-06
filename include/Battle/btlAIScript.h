#ifndef BATTLE_BTLAISCRIPT_H
#define BATTLE_BTLAISCRIPT_H

#include "Utils.h"
#include "Battle/battle.h"
u32 btlAICommandPickAi(BtlAction* action, u32 selector);
s32 func_002c5030(BtlAction* action, BtlAction* target, s32 mode, s32 flag);
s32 func_002c5380(BtlAction* action, BtlAction* target, s32 element, s32 flag);
s32 btlCond_ENWEAK_PAI(BtlAction *action, u32 value);
s32 btlCond_ENWEAK_ST_PAI(BtlAction *action, u32 value);
s32 btlCond_ENWEAK_DW_PAI(BtlAction* action, u32 value);
u32 btlCond_MYNOMAL(BtlAction* action, u32 skillId);
u32 btlAICommandNomalCheckNoGate(BtlAction* action, u32 skillId);
s32 btlCond_ENNOMAL(BtlAction *action, u32 value);
s32 btlCond_ENNOMAL_ST(BtlAction *action, u32 value);
s32 btlCond_ENNOMAL_DW(BtlAction* action, u32 value);
s32 btlCond_ANALYZE(BtlAction* action);
s32 btlAICommandPickMyBad(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyBad(BtlAction *formation, u32 flags);
s32 btlAICommandPickId(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyHansya(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyKyusyu(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyMukou(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyWeak(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyHansya(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyKyusyu(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyMukou(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyWeak(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyHansyaExcludingDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyKyusyuExcludingDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyMukouExcludingDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyWeakExcludingDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyHansyaExcludingDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyKyusyuExcludingDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyMukouExcludingDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotMyWeakExcludingDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyHansyaRequireDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyKyusyuRequireDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickMyMukouRequireDown(BtlAction *formation, u32 flags);
u32 func_002c48a0(BtlAction *self, BtlAction *target, u16 *skills, u16 skillCount, u16 mode);
u32 func_002d0a30(void);
u32 func_002d0af0(void);
u32 btlCond_ENOVERLV(BtlAction *action, u32 levelGap);
u32 btlAICommandPickHpMin(BtlAction* action);
u32 btlAICommandPickLvMin(BtlAction* action);
s32 btlAICommandPickMyWeakRequireDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotId(BtlAction *formation, u32 flags);
s32 btlAICommandPickHojo(BtlAction *formation, u32 flags);
u32 btlAICommandPickMpMax(void);
u32 btlEffectSelectSelfTarget(BtlAction *action);
u32 btlAICommandPickAiRev(BtlAction* action);
u32 btlAICommandPickAppoint(BtlAction* action, u32 selector);
u32 btlAICommandPickMyDown(BtlAction *action);
u32 btlAICommandPickNotMyDown(BtlAction *action);
u32 btlAICommandPickRnd(BtlAction* action);
u32 btlAICommandPickNotHojo(BtlAction *action, u32 selector);
u32 func_002d0ac0(void);
u32 func_002c4a90(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg);
u32 func_002c4c80(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg);
u32 func_002c4e50(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg);
s32 func_002c59d0(BtlAction* action, BtlAction* target, s16 category, s32 mode);
s32 btlCond_MYABLESKIL(BtlAction* action, u16 skill);
u32 btlCond_MYATTRSKIL(BtlAction* action, u32 option);
u32 btlCond_DOWN(BtlAction* action);
u32 btlCond_SLIP(BtlAction* action);
u32 btlAICommandPickMyAi(BtlAction* action);

#endif