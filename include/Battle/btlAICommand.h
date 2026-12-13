#ifndef BATTLE_BTLAICOMMAND_H
#define BATTLE_BTLAICOMMAND_H

#include "Utils.h"
#include "Battle/battle.h"

/* Failure return of unit and element searches, passed to scrSetIntReturnVal as a full word. */
#define BTLAI_SEARCH_NOT_FOUND 0xffffffffU
#define BTLAI_RETURN_ACTION_ID_SIGN_BIT 0x80000000

/* The `options` argument of btlAICommandSelectCandidates (a bit mask). The four composites are the whole-word selectors the AI conditions pass. */
typedef enum
{
    BTLAI_SELECT_REQUIRE_DOWN = 0x1,         /* the candidate must be DOWN */
    BTLAI_SELECT_REQUIRE_KNOWN_WEAKNESS = 0x2, /* the element / weakness knowledge gate: non-EC candidates pass, an EC needs either knowledge check (btlAnalyzeIsElementKnown); the affinity itself is tested separately (MYWEAK) */
    BTLAI_SELECT_ALL_CANDIDATES = 0x4,       /* return every candidate instead of one random one */
    BTLAI_SELECT_FAIL_IF_NONE = 0x8,         /* on an empty filtered set return zero, not the rejected predicate value (the prefilter fast path is separate) */
    BTLAI_SELECT_REQUIRE_ATTACK_AGAINST_CANDIDATE = 0x10, /* the actor's own options must include an attack skill against the candidate (weapon skill 0 counts): actor first, candidate second, no runtime-use claim */
    BTLAI_SELECT_OPPOSING_SIDE = 0x20,       /* collect the opposing side */
    BTLAI_SELECT_NOMAL = BTLAI_SELECT_OPPOSING_SIDE | BTLAI_SELECT_FAIL_IF_NONE | BTLAI_SELECT_ALL_CANDIDATES, /* 0x2c */
    BTLAI_SELECT_NOMAL_DOWN = BTLAI_SELECT_NOMAL | BTLAI_SELECT_REQUIRE_DOWN,                                    /* 0x2d */
    BTLAI_SELECT_WEAK = BTLAI_SELECT_NOMAL | BTLAI_SELECT_REQUIRE_KNOWN_WEAKNESS,                               /* 0x2e */
    BTLAI_SELECT_WEAK_DOWN = BTLAI_SELECT_WEAK | BTLAI_SELECT_REQUIRE_DOWN                                      /* 0x2f */
} BtlAiSelectOption;

u32 btlAICommandPickAi(BtlAction* action, u32 selector);
s32 btlAICommandPickAttackSkill(BtlAction* action, BtlAction* target, s32 mode, s32 flag);
s32 btlAICommandPickRecoverySkill(BtlAction* action, BtlAction* target, s32 element, s32 flag);
s32 btlCond_ENWEAK_PAI(BtlAction *action, u32 value);
s32 btlCond_ENWEAK_ST_PAI(BtlAction *action, u32 value);
s32 btlCond_ENWEAK_DW_PAI(BtlAction* action, u32 value);
u32 btlCond_MYNOMAL(BtlAction* action, u32 element);
u32 btlAICommandNomalCheckIgnoreKarn(BtlAction* action, u32 element);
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
u32 btlAICommandPickSkillClosestToKill(BtlAction *self, BtlAction *target, u16 *skills, u16 skillCount, u16 mode);
u32 btlCond_ENOVERLV(BtlAction *action, u32 levelGap);
u32 btlAICommandPickHpMin(BtlAction* action);
u32 btlAICommandPickLvMin(BtlAction* action);
s32 btlAICommandPickMyWeakRequireDown(BtlAction *formation, u32 flags);
s32 btlAICommandPickNotId(BtlAction *formation, u32 flags);
s32 btlAICommandPickHojo(BtlAction *formation, u32 flags);
u32 btlAICommandPickMpMax(void);
u32 btlAICommandPickMine(BtlAction *action);
u32 btlAICommandPickAiRev(BtlAction* action);
u32 btlAICommandPickAppoint(BtlAction* action, u32 selector);
u32 btlAICommandPickMyDown(BtlAction *action);
u32 btlAICommandPickNotMyDown(BtlAction *action);
u32 btlAICommandPickRnd(BtlAction* action);
u32 btlAICommandPickNotHojo(BtlAction *action, u32 selector);
u32 btlAICommandPickItemClosestToKill(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg);
u32 btlAICommandPickSkillClosestToFullHeal(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg);
u32 btlAICommandPickItemClosestToFullHeal(BtlAction* action, BtlAction* target, u16* skills, u16 count, u16 modeArg);
s32 btlAICommandPickRecoveryItem(BtlAction* action, BtlAction* target, s16 category, s32 mode);
s32 btlCond_MYABLESKIL(BtlAction* action, u32 option);
u32 btlCond_MYATTRSKIL(BtlAction* action, u32 option);
u32 btlCond_DOWN(BtlAction* action);
u32 btlCond_SLIP(BtlAction* action);
u32 btlAICommandPickMyAi(BtlAction* action);

#endif