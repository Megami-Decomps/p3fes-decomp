#ifndef BATTLE_BTLAICOMMAND_H
#define BATTLE_BTLAICOMMAND_H

#include "Utils.h"
#include "Battle/battle.h"

/* One record of the AI condition table (0x006971b0): the test of a condition kind (the script's packed condition is kind << 24 | value), the name
 * the AI script knows it by (MYHP, FRHP, ESCAPE, SUMMON, ...) and a flag word. Record 0 is empty. */
typedef s32 (*BtlAiConditionTest)(BtlAction* action, u32 conditionValue);
typedef struct BtlAiConditionEntry
{
    BtlAiConditionTest test; // 0x00
    const char* name;        // 0x04
    u32 flag;                // 0x08. 1 for the status and skill-use conditions
} BtlAiConditionEntry;
extern BtlAiConditionEntry gBtlAiConditionTable[72];
/* The AI script files (ScrHeader*) of the party and the enemy characters: retail only ever loads them; btlAICommand and btlTarget start procedures from
 * them and btlVoice / btlBossElizabeth look the boss AI_EVENT_xxx procedures up in the enemy one. */
extern struct ScrHeader* gBtlPcAiScript; // 007ce4cc
extern struct ScrHeader* gBtlEcAiScript; // 007ce4d0
u32 btlAICommandSideIdQueryMyHp(void);
u32 btlAICommandOppSideIdQueryMyHp(void);
s32 func_002c6300(BtlAction* action, BtlAction* target, s16 category, s32 mode);
u32 func_002c7250(void* object);
s32 btlAICommandScriptQueryEscape(void);
s32 func_002c8360(void);
s32 func_002c83b0(void);
s32 func_002c9060(void);
s32 func_002c90b0(void);
s32 func_002c9100(void);
BtlAction* func_002c65d0(BtlAction *action);
void func_002c6a00(BtlAction *action, BtlTarget *target, u16 command);
void btlAICommandSetUnitAction(BtlAction *action, BtlTarget *target);
s32 func_002c92b0(void);
s32 func_002c9300(void);
u32 func_002c99c0(void);
u32 btlAICommandSideIdQueryMyLvO(void);
u32 btlAICommandSideIdQueryMyBad(void);
u32 func_002c9da0(void);
u32 func_002c9e90(void);
u32 func_002c9f80(void);
u32 func_002ca070(void);
u32 func_002ca160(void);
u32 btlAICommandSideIdQueryMyUseSkil(void);
s32 btlAICommandSideIdQueryMyGroup(void);
s32 func_002ca3e0(void);
u32 func_002ca590(void);
u32 func_002ca6a0(void);
u32 btlAICommandOppSideIdQueryMyBad(void);
u32 func_002ca9d0(void);
u32 func_002caae0(void);
u32 func_002cabf0(void);
u32 func_002cad00(void);
u32 func_002cae10(void);
u32 func_002caf20(void);
s32 btlAICommandOppSideIdQueryMyGroup(void);
s32 func_002cb0e0(void);
s32 btlAICommandScriptUnitIsIdOnSide(void);
s32 func_002cba00(void);
s32 func_002cba50(void);
s32 func_002cbaa0(void);
u32 func_002cc0a0(void);
u32 btlAICommandSideIdQueryMyAttrSkil(void);
s32 btlAICommandScriptRunAi(void);
s32 btlAICommandAiUnlessHpMin(void);
s32 func_002cc4c0(void);
s32 func_002cc530(void);
s32 func_002cc7b0(void);
s32 func_002cc820(void);
s32 func_002cce10(void);
s32 func_002cce80(void);
s32 func_002ccef0(void);
s32 func_002cd620(void);
s32 btlScriptGetSameSideUnitValue(void);
s32 btlScriptGetOppositeSideUnitValue(void);
s32 btlAICommandScriptAverageOwnLevel(void);
s32 btlAICommandScriptAverageOppLevel(void);
s32 btlAICommandScriptHasCommandOfType(void);
u32 func_002d03e0(void);
u32 btlAICommandScriptSetDefaultAction(void);
u32 btlAICommandScriptSetActionParam(void);
u32 btlAICommandScriptSetSkillAction(void);
u32 btlAICommandScriptSetAction8001(void);
u32 btlAICommandScriptSetAction8002(void);
u32 func_002c74e0(void);
u32 btlAICommandScriptSetAction8007(void);
u32 btlAICommandScriptQueryMyHp(void);
u32 btlAICommandScriptQueryMyMp(void);
u32 func_002c7810(void);
u32 func_002c78c0(void);
u32 func_002c7970(void);
u32 func_002c7a20(void);
u32 btlAICommandScriptQueryFrLvO(void);
u32 func_002c7b80(void);
u32 btlAICommandScriptQueryFrCnt(void);
u32 btlAICommandScriptQueryEnCnt(void);
u32 func_002c7d90(void);
u32 func_002c7e40(void);
u32 btlAICommandScriptQueryEnBad(void);
u32 func_002c7fa0(void);
u32 btlAICommandScriptQueryFrId(void);
u32 func_002c8100(void);
u32 btlAICommandScriptQueryFrHojo(void);
u32 func_002c8260(void);
u32 func_002c8400(void);
u32 func_002c84b0(void);
u32 func_002c8560(void);
u32 func_002c8610(void);
u32 func_002c86c0(void);
u32 btlAICommandScriptQueryEnHansya(void);
u32 func_002c8820(void);
u32 func_002c88d0(void);
u32 func_002c8980(void);
u32 func_002c8a30(void);
u32 func_002c8ae0(void);
u32 func_002c8b90(void);
u32 func_002c8c40(void);
u32 func_002c8cf0(void);
u32 func_002c8da0(void);
u32 btlAICommandScriptQueryMyUseSkil(void);
u32 func_002c8f00(void);
u32 func_002c8fb0(void);
u32 func_002c9150(void);
u32 func_002c9200(void);
u32 func_002c9350(void);
u32 func_002c9400(void);
u32 func_002c94b0(void);
u32 func_002c9560(void);
u32 func_002c9610(void);
u32 func_002c96c0(void);
u32 func_002c9770(void);
u32 func_002c9820(void);
u32 func_002ca900(void);
u32 func_002cb270(void);
u32 func_002cb320(void);
u32 btlAICommandScriptQueryMyAbleSkil(void);
u32 btlAICommandScriptQueryEnWeakPai(void);
u32 func_002cb530(void);
u32 func_002cb5e0(void);
u32 btlAICommandScriptQueryMyAttrSkil(void);
u32 func_002cb740(void);
u32 func_002cb7f0(void);
u32 func_002cb8a0(void);
u32 func_002cb950(void);
u32 btlAICommandScriptQueryEnOverlv(void);
u32 btlAICommandSideSwitchIdQueryMyWeak(void);
u32 btlScriptIsSideUnitHitFlagged(void);
u32 btlScriptIsSideUnitLandedFlagged(void);
u32 btlScriptIsSideUnitCriticalFlagged(void);
u32 btlScriptIsSideUnitDownFlagged(void);
u32 btlAICommandSideSwitchQueryAnalyze(void);
u32 btlAICommandScriptQueryMyHojo(void);
u32 func_002cc5a0(void);
u32 func_002cc650(void);
u32 func_002cc700(void);
u32 func_002cc890(void);
u32 func_002cc940(void);
u32 func_002cc9f0(void);
u32 func_002ccaa0(void);
u32 func_002ccb50(void);
u32 func_002ccc00(void);
u32 func_002cccb0(void);
u32 func_002ccd60(void);
u32 func_002ccf60(void);
u32 func_002cd010(void);
u32 func_002cd0c0(void);
u32 func_002cd170(void);
u32 func_002cd220(void);
u32 func_002cd2d0(void);
u32 func_002cd380(void);
u32 func_002cd430(void);
u32 func_002cd570(void);
u32 func_002cd690(void);
u32 func_002cd740(void);
u32 btlAICommandScriptSetCommandOverride(void);
u32 btlAICommandScriptCountOwnHojo(void);
u32 btlAICommandScriptCountOwnNotHojo(void);
u32 func_002cdc50(void);
u32 btlAICommandScriptCountOppHojo(void);
u32 btlAICommandScriptCountOppNotHojo(void);
u32 btlAICommandScriptCountOwnHp(void);
u32 btlAICommandActorQueryMyHp(void);
u32 func_002ce170(void);
u32 btlAICommandActorQueryMyNomal(void);
u32 btlAICommandSetTarget(void);
u32 btlAICommandPickWeakCandidateGated(void);
u32 btlAICommandPickWeakCandidate(void);
u32 btlAICommandPickNormalCandidate(void);
u32 btlAICommandPickNormalCandidateGated(void);
u32 btlAICommandPickNormalCandidateAlt(void);
u32 func_002cf7e0(void);
u32 func_002cf890(void);
u32 btlAICommandScriptCollectSkills(void);
u32 btlAICommandScriptSpawnChild(void);

u32 btlAICommandTryReleaseProc(BtlTarget* work);

typedef struct ScrHeader ScrHeader;
u32 func_002c6f50(BtlAction* action, BtlTarget* target, ScrHeader* script, u32 procedureId);

#endif