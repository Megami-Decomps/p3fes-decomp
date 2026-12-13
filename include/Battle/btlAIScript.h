#ifndef BATTLE_BTLAISCRIPT_H
#define BATTLE_BTLAISCRIPT_H

#include "Utils.h"
#include "Battle/battle.h"

/* One record of the AI condition table (0x006971b0): the test of a condition kind (the script's packed condition is kind << 24 | value), the name
 * the AI script knows it by (MYHP, FRHP, ESCAPE, SUMMON, ...) and a flag word. Predicate slots are 12 bytes;
 * slot 0 is empty. The pick selector uses a separate bank of 8-byte slots; slot 0 is AI. See docs/data-tables-ai.md. */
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
s32 btlAICommandPickItemOfElement(BtlAction* action, BtlAction* target, s16 category, s32 mode);
u32 btlAICommandHasProcedure(BtlTarget* object);
s32 btlAICommandScriptQueryEscape(void);
s32 btlAICommandScriptQuerySummon(void);
s32 btlAICommandScriptQuerySensei(void);
s32 btlAICommandScriptQueryMyGroup(void);
s32 btlAICommandScriptQueryFrGroup(void);
s32 btlAICommandScriptQueryEnGroup(void);
BtlAction* btlAICommandPickTargetByInjury(BtlAction *action);
void btlAICommandSetCommandFromWord(BtlAction *action, BtlTarget *target, u16 command);
void btlAICommandSetUnitAction(BtlAction *action, BtlTarget *target);
s32 btlAICommandScriptQueryMyHrec(void);
s32 btlAICommandScriptQueryMore(void);
u32 btlAICommandSideIdQueryMyMp(void);
u32 btlAICommandSideIdQueryMyLvO(void);
u32 btlAICommandSideIdQueryMyBad(void);
u32 btlAICommandSideIdQueryMyHansya(void);
u32 btlAICommandSideIdQueryMyKyusyu(void);
u32 btlAICommandSideIdQueryMyMukou(void);
u32 btlAICommandSideIdQueryMyWeak(void);
u32 btlAICommandSideIdQueryMyUseAttr(void);
u32 btlAICommandSideIdQueryMyUseSkil(void);
s32 btlAICommandSideIdQueryMyGroup(void);
s32 btlAICommandSideIdQueryMyHrec(void);
u32 btlAICommandOppSideIdQueryMyMp(void);
u32 btlAICommandOppSideIdQueryMyLvO(void);
u32 btlAICommandOppSideIdQueryMyBad(void);
u32 btlAICommandOppSideIdQueryMyHansya(void);
u32 btlAICommandOppSideIdQueryMyKyusyu(void);
u32 btlAICommandOppSideIdQueryMyMukou(void);
u32 btlAICommandOppSideIdQueryMyWeak(void);
u32 btlAICommandOppSideIdQueryMyUseAttr(void);
u32 btlAICommandOppSideIdQueryMyUseSkil(void);
s32 btlAICommandOppSideIdQueryMyGroup(void);
s32 btlAICommandOppSideIdQueryMyHrec(void);
s32 btlAICommandScriptUnitIsIdOnSide(void);
s32 btlAICommandScriptQueryAnalyze(void);
s32 btlAICommandScriptQueryDown(void);
s32 btlAICommandScriptQuerySlip(void);
u32 btlAICommandSideIdQueryMyAbleSkil(void);
u32 btlAICommandSideIdQueryMyAttrSkil(void);
s32 btlAICommandScriptRunAi(void);
s32 btlAICommandScriptPickHpMin(void);
s32 btlAICommandScriptPickLvMin(void);
s32 btlAICommandScriptPickMpMax(void);
s32 btlAICommandScriptPickMine(void);
s32 btlAICommandScriptPickMyAi(void);
s32 btlAICommandScriptPickAppoint(void);
s32 btlAICommandScriptPickMyDown(void);
s32 btlAICommandScriptPickNotMyDown(void);
s32 btlAICommandScriptPickRnd(void);
s32 btlScriptGetSameSideUnitValue(void);
s32 btlScriptGetOppositeSideUnitValue(void);
s32 btlAICommandScriptAverageOwnLevel(void);
s32 btlAICommandScriptAverageOppLevel(void);
s32 btlAICommandScriptHasItemOfElement(void);
u32 btlAICommandScriptFindLowestHpPcInRangeActionId(void);
u32 btlAICommandScriptSetDefaultAction(void);
u32 btlAICommandScriptSetActionParam(void);
u32 btlAICommandScriptSetItemAction(void);
u32 btlAICommandScriptSetAction8001(void);
u32 btlAICommandScriptSetAction8002(void);
u32 btlAICommandScriptSetWaitMessage(void);
u32 btlAICommandScriptSetAction8007(void);
u32 btlAICommandScriptQueryMyHp(void);
u32 btlAICommandScriptQueryMyMp(void);
u32 btlAICommandScriptQueryFrHp(void);
u32 btlAICommandScriptQueryEnHp(void);
u32 btlAICommandScriptQueryEnHpO(void);
u32 btlAICommandScriptQueryMyLvO(void);
u32 btlAICommandScriptQueryFrLvO(void);
u32 btlAICommandScriptQueryEnLvO(void);
u32 btlAICommandScriptQueryFrCnt(void);
u32 btlAICommandScriptQueryEnCnt(void);
u32 btlAICommandScriptQueryMyBad(void);
u32 btlAICommandScriptQueryFrBad(void);
u32 btlAICommandScriptQueryEnBad(void);
u32 btlAICommandScriptQueryEnBadAll(void);
u32 btlAICommandScriptQueryFrId(void);
u32 btlAICommandScriptQueryEnId(void);
u32 btlAICommandScriptQueryFrHojo(void);
u32 btlAICommandScriptQueryEnHojo(void);
u32 btlAICommandScriptQueryMyHansya(void);
u32 btlAICommandScriptQueryMyKyusyu(void);
u32 btlAICommandScriptQueryMyMukou(void);
u32 btlAICommandScriptQueryMyWeak(void);
u32 btlAICommandScriptQueryFrHansya(void);
u32 btlAICommandScriptQueryEnHansya(void);
u32 btlAICommandScriptQueryFrKyusyu(void);
u32 btlAICommandScriptQueryEnKyusyu(void);
u32 btlAICommandScriptQueryFrMukou(void);
u32 btlAICommandScriptQueryEnMukou(void);
u32 btlAICommandScriptQueryFrWeak(void);
u32 btlAICommandScriptQueryEnWeak(void);
u32 btlAICommandScriptQueryMyUseAttr(void);
u32 btlAICommandScriptQueryFrUseAttr(void);
u32 btlAICommandScriptQueryEnUseAttr(void);
u32 btlAICommandScriptQueryMyUseSkil(void);
u32 btlAICommandScriptQueryFrUseSkil(void);
u32 btlAICommandScriptQueryEnUseSkil(void);
u32 btlAICommandScriptQueryTurn(void);
u32 btlAICommandScriptQueryTurnO(void);
u32 btlAICommandScriptQueryFrHansyaSt(void);
u32 btlAICommandScriptQueryEnHansyaSt(void);
u32 btlAICommandScriptQueryFrKyusyuSt(void);
u32 btlAICommandScriptQueryEnKyusyuSt(void);
u32 btlAICommandScriptQueryFrMukouSt(void);
u32 btlAICommandScriptQueryEnMukouSt(void);
u32 btlAICommandScriptQueryFrWeakSt(void);
u32 btlAICommandScriptQueryEnWeakSt(void);
u32 btlAICommandOppSideIdQueryMyHojo(void);
u32 btlAICommandScriptQueryFrAllHp(void);
u32 btlAICommandScriptQueryEnAllHp(void);
u32 btlAICommandScriptQueryMyAbleSkil(void);
u32 btlAICommandScriptQueryEnWeakPai(void);
u32 btlAICommandScriptQueryEnWeakStPai(void);
u32 btlAICommandScriptQueryEnWeakDwPai(void);
u32 btlAICommandScriptQueryMyAttrSkil(void);
u32 btlAICommandScriptQueryMyNomal(void);
u32 btlAICommandScriptQueryEnNomal(void);
u32 btlAICommandScriptQueryEnNomalSt(void);
u32 btlAICommandScriptQueryEnNomalDw(void);
u32 btlAICommandScriptQueryEnOverlv(void);
u32 btlAICommandSideSwitchIdQueryMyWeak(void);
u32 btlScriptIsSideUnitWeakOrCriticalHitFlagged(void);
u32 btlScriptIsSideUnitCriticalHitFlagged(void);
u32 btlScriptIsSideUnitWeakHitFlagged(void);
u32 btlScriptIsSideUnitDownFlagged(void);
u32 btlAICommandSideSwitchQueryAnalyze(void);
u32 btlAICommandScriptQueryMyHojo(void);
u32 btlAICommandScriptPickMyBad(void);
u32 btlAICommandScriptPickNotMyBad(void);
u32 btlAICommandScriptPickId(void);
u32 btlAICommandScriptPickMyHansya(void);
u32 btlAICommandScriptPickMyKyusyu(void);
u32 btlAICommandScriptPickMyMukou(void);
u32 btlAICommandScriptPickMyWeak(void);
u32 btlAICommandScriptPickNotMyHansya(void);
u32 btlAICommandScriptPickNotMyKyusyu(void);
u32 btlAICommandScriptPickNotMyMukou(void);
u32 btlAICommandScriptPickNotMyWeak(void);
u32 btlAICommandScriptPickMyHansyaExcludingDown(void);
u32 btlAICommandScriptPickMyKyusyuExcludingDown(void);
u32 btlAICommandScriptPickMyMukouExcludingDown(void);
u32 btlAICommandScriptPickMyWeakExcludingDown(void);
u32 btlAICommandScriptPickNotMyHansyaExcludingDown(void);
u32 btlAICommandScriptPickNotMyKyusyuExcludingDown(void);
u32 btlAICommandScriptPickNotMyMukouExcludingDown(void);
u32 btlAICommandScriptPickNotMyWeakExcludingDown(void);
u32 btlAICommandScriptPickNotId(void);
u32 btlAICommandScriptPickHojo(void);
u32 btlAICommandScriptPickNotHojo(void);
u32 btlAICommandScriptSetItemDropOverride(void);
u32 btlAICommandScriptCountOwnHojo(void);
u32 btlAICommandScriptCountOwnNotHojo(void);
u32 btlAICommandScriptCountOwnBad(void);
u32 btlAICommandScriptCountOppHojo(void);
u32 btlAICommandScriptCountOppNotHojo(void);
u32 btlAICommandScriptCountOwnHp(void);
u32 btlAICommandActorQueryMyHp(void);
u32 btlAICommandScriptHasSkillOfElement(void);
u32 btlAICommandActorQueryMyNomal(void);
u32 btlAICommandSetTarget(void);
u32 btlAICommandPickStandingWeakCandidate(void);
u32 btlAICommandPickDownWeakCandidate(void);
u32 btlAICommandPickNormalCandidate(void);
u32 btlAICommandPickStandingNormalCandidate(void);
u32 btlAICommandPickDownNormalCandidate(void);
u32 btlAICommandScriptFindSkillOfElement(void);
u32 btlAICommandScriptFindItemOfElement(void);
u32 btlAICommandScriptPickAttackSkill(void);
u32 btlAICommandScriptInitPersonaAndSetCommand(void);

u32 btlAICommandTryReleaseProc(BtlTarget* work);

typedef struct ScrHeader ScrHeader;
u32 btlAICommandStartScriptProcedure(BtlAction* action, BtlTarget* target, ScrHeader* script, s32 procedureId);
u32 btlAIScriptSetAttackSkill(void);
u32 btlAICommandScriptSetBossSkillAction(void);
u32 btlAICommandScriptQueryBossFlag(void);

#endif
