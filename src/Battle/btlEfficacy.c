#include "Kosaka/k_assert.h"
#include "rw/std/stdlib.h"
#include "Battle/btlSkillData.h"
#include "GameIds/charIds.h"
#include "Battle/btlTarget.h"
#include "Battle/btlTargetGeometry.h"
#include "include_asm.h"
#include "rw/rtquat.h"
#include "Script/scrScriptProcess.h"
#include "Script/scr.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Battle/btlPacket.h"
#include "Battle/btlAction.h"
#include "Battle/battle.h"
#include "Battle/btlUnit.h"
#include "Battle/btlVoice.h"
#include "Battle/btlBoss.h"
#include "Battle/btlCallsCommon.h"
#include "Battle/btlMain.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/g_data.h"
#include "h_cdvd.h"
#include "Kosaka/k_assert.h"
#include "libm.h"
#include "Main/Battle/Panel/bp_root.h"
#include "temporary.h"
#include "Script/scrTraceCode.h"
#include "Battle/btlSupport.h"
#include "GameIds/skillIds.h"
#include "pcId.h"
#include "GameIds/personaIds.h"
#include "GameIds/btlCommandIds.h"
#include "GameIds/encountIds.h"
#include "g_flags.h"
#include "Battle/btlActionHitFlags.h"

void btlSupportResetNewStatusTurnCounters(BtlAction* action, u32 flags);
typedef s32 (*BtlTargetEffectFn)(BtlAction*, s32, s32, s32);
extern BtlTargetEffectFn gBtlSoundEventSelectors[];
extern void fclMiscPruneAssistLists(void);
extern void fclMiscCancelActiveMessage(void);
extern void fclMiscCloseActiveHandle(void);
typedef u8 undefined1;
typedef void (*code)();
typedef u64 undefined8;
typedef u8 bool;
#ifndef false
#define false 0
#define true 1
#endif

/* One 12-byte directory entry of the loaded battle sound bank (a BVP support-voice archive). In the 3 banks bytes 0 and 1 are 0 or 1 and
 * bytes 2-3 are always 0; offset + size stays below the next entry's offset (records are 16-byte aligned). */
typedef struct BtlPreloadEntry
{
    union
    {
        struct
        {
            u8 skipInBossFight; // 0x00. btlSoundRequestRecord drops the record in the BTLENCOUNT_FLAG_1000 (boss) encounters
            u8 skipInDuoFight;  // 0x01. ... and, when datGetScenarioMode() is nonzero, in the three duo-fight encounters (Akihiko + Ken, Junpei + Koromaru, Yukari + Mitsuru)
        };
        u16 flags; // 0x00. retail reads the byte pair as one halfword (lhu, sra 8), so the u16 view stays
    };
    u16 pad_0002;
    u32 offset; // 0x04. From the start of the archive
    u32 size;   // 0x08. Length of the record
} BtlPreloadEntry;
typedef struct BtlTargetActionWork
{
    BtlAction* action; // 0x00
    u16 eventId;       // 0x04. Sound-record event id: btlSoundRequestRecord selects the record index with it
    u16 pad_06;        // 0x06
    s32 argument;      // 0x08. First argument of the action handler
    s32 argument2;     // 0x0c. Second argument of the action handler
    s32 requestFlags;          // 0x10. Handler mode bits; bit 0 also gates the preload result
    s32 requestHandled;        // 0x14. Handler result, 0 until it ran
} BtlTargetActionWork;
typedef struct BtlTargetSimpleWork
{
    u16 eventId;
    u16 pad_02;
    u32 recordIndex;
} BtlTargetSimpleWork;
#include "Battle/btlFormation.h"
#include "Battle/btlFade.h"
typedef u8 undefined1;
typedef u8 bool;
typedef u64 undefined8;
typedef struct BtlFormationState {
  u8 padding[0x630];
  u16 flags;
  u16 counter;
  u32 value;
} BtlFormationState;
typedef struct BtlFormationWork {
  u32 state;
  u32 list;
  u32 argument5;
  u8 padding0c[4];
  s32 packedColor;
  u8 random;
  u8 padding15[3];
  u32 argument3;
  u32 argument4;
  u8 padding20[0x34];
  u16 count;
  u16 padding56;
  u32 items;
} BtlFormationWork;
#ifndef CONCAT44
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern const char* datGetItemName(s16 id, s16 rank);
typedef struct FormationUpdateResult {
  u32 flags;
  s32 state;
  u16 value0;
  u16 value1;
  u16 value2;
  u16 value3;
  u32 value4;
} FormationUpdateResult;
/* Four 16-byte camera keyframe points edited by the script commands (0x00957140 .. 0x0095717f). */
typedef u32 (*FormationPredicate)(int unit,u32 selector);
typedef struct FormationLoadWork {
  BtlFormationState* state;
  u32 request;
  u32 source;
  u16 flags;
  u16 padding;
} FormationLoadWork;
#include "Battle/btlEfficacy.h"
#include "Battle/btlPacketCreators.h"
#include "Main/Battle/Data/datUnit.h"
#include "Battle/btlTargetTwinTypes.h"
#include "h_pad.h"
#include "Battle/btlBossElizabeth.h"
#include "Event/Fcl/fclMiscTypes.h"
#include "Event/Fcl/fclMisc.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
enum
{
    BTL_EFFICACY_ENEMY_GENUS_MASK = 1 << UNIT_GENUS_EC,
    BTL_EFFICACY_NO_RESULT = -1,
    BTL_EFFICACY_ONE_TO_FOUR_ENEMY_COUNT_END = 5,
    BTL_EFFICACY_TWO_TO_FIVE_ENEMY_COUNT_START = 2,
    BTL_EFFICACY_TWO_TO_FIVE_ENEMY_COUNT_END = 6,
    BTL_EFFICACY_ONE_TO_FOUR_RESULT_BASE = 0x6C,
    BTL_EFFICACY_TWO_TO_FIVE_RESULT_BASE = 0x72
};




#define BTLT_D16(ptr, offset) (*(u16*)((u8*)(ptr) + (offset)))
#define BTLT_B32(offset) (*(u32*)(gBtl + (offset)))
#define BTLT_BS16(offset) (*(s16*)(gBtl + (offset)))
typedef struct BtlTargetPacketWork
{
    BtlAction *source;
    BtlAction *action;
    BtlTargetResult result;
    u16 effect;
    u16 targetFlags;
} BtlTargetPacketWork;


typedef struct BtlTargetStatePacketWork
{
    BtlAction* action;
    u8 flags;
} BtlTargetStatePacketWork;

typedef struct BtlTargetActionPacketWork
{
    BtlAction* action;
} BtlTargetActionPacketWork;

/* Removing this loses btlTargetGetGenusMask (MATCH nd0 -> MISMATCH nd28) - measured W161. */
/* Declaration notes: these raw FUN/LAB/DAT symbols are retained where no canonical
 * target-module API has been established.  btlPacketCreate is btlPacketCreate;
 * FUN_00300580/FUN_0030b5a0/FUN_0030b5e0/datCalcHasSkill are datCalc status/dead,
 * low-HP, and skill queries; datCalcGetLevel/datCalcGetHp/datCalcGetMaxHp are the
 * datCalc level/HP/max-HP queries.  FUN_00174800/FUN_00174a90 map to the
 * persona getters, FUN_0016c4f0/FUN_0016c5f0/FUN_0016c970/datGetPhysicalCondition/
 * FUN_0016dd60/FUN_0017b170 map to datGetHp/datGetMaxHp/
 * datGetBadStatusNoDown/datGetPhysicalCondition/datGetPartyId/datGetTotalBtl.
 * gBtl is the battle-work base (gBtl/gBtl alias); gBtlEnemyDataTable
 * is the enemy-data table (gBtlEnemyDataTable alias).  Retail ABI arguments omitted by
 * Ghidra are explicit in btlEfficacyGetResultIndexOnCommandIdle: party slot, persona pc-id, and random-list
 * count.  btlEfficacyGetResultIndexOnBattleStart uses the retail slti/xori inversion (difference >= 4). */
/* Narrow ABI aliases used by btlTargetUpdateCommandCostPacket; the raw declarations above serve
 * other decompiler-style callers in this translation unit. */

#pragma opt_loop_invariants on
#pragma opt_loop_invariants off
/* Interval state advanced by btlTargetSmoothStep (btlCamera and btlFormation keep one per curve). */
/* Measured: propagation sinks the remaining-interval read below the slope and result reads (nd 6). */
#pragma push
#pragma opt_propagation off
#pragma pop

#pragma push
#pragma opt_propagation off
#pragma pop

/* NONMATCHING: typed obstacle->corners[i] accesses swap the commutative addu operand order and retail keeps one more saved
 * register (frame 0xb0 vs 0xa0) for the per-corner pointers. */
/* W419 negative: split/reordered the second-loop index declaration in btlTargetIsCornerLinkBlocked; nd15 -> 22/23 at object 712/720. */
/* W421 classification: baseline verify nd15 at 712/720 (rate 0.021067).
 * The second-loop residual is saved-register role coloring, not argument
 * setup or a commutative swap: +376 ours lw $s5,0x2cc($v0) versus retail
 * lw $s1,0x2cc($v0); +388 move $s1,$zero versus move $s0,$zero;
 * +400 sll $v0,$s1,3 versus sll $v0,$s0,3; +404 and +412 addu
 * $v0,$v0,$s1 versus addu $v0,$v0,$s0; +420 addu $v0,$s5,$v0 versus
 * addu $v0,$s1,$v0; +472 lw $s0,0x18($v0) versus lw $s5,0x18($v0);
 * +476 beqz $s0 versus beqz $s5; +488/+512 move $a1,$s0 versus move
 * $a1,$s5; +568 move $a2,$s0 versus move $a2,$s5; +636 addiu $s1,$s1,1
 * versus addiu $s0,$s0,1; +640 slti uses $s1 versus $s0; +652 lw
 * $s5,0x4cc($s5) versus lw $s1,0x4cc($s1); +656 bnez $s5 versus bnez
 * $s1.  Declaration reorder measured nd22 at 712/720 (rate 0.030899);
 * formal-parameter flip measured nd34 at 712/720 (rate 0.047753). */
/* Navigation neighbor nodes are 0x130 bytes; obstacle groups hold four after an 8-byte header. */
typedef struct BtlTargetNeighborNode {
    u8 pad00[8];
    f32 x;           /* 0x08 */
    f32 z;           /* 0x0c */
    f32 nextCornerWord;
    f32 active;      /* 0x14 */
    f32 clearance;   /* 0x18 */
    u8 pad1c[0x130 - 0x1c];
} BtlTargetNeighborNode;
typedef struct BtlTargetNeighborGroup {
    u8 pad00[8];
    BtlTargetNeighborNode nodes[4];
    u8 pad4c8[4];
    struct BtlTargetNeighborGroup *next;  /* 0x4cc */
} BtlTargetNeighborGroup;
typedef struct BtlTargetNeighborWorld {
    u8 pad00[0x2d0];
    BtlTargetNeighborNode nodes[4];
} BtlTargetNeighborWorld;
/* Route node: position at +8, search costs and list links, neighbor pointers at +0x30 and their
 * planar distances at +0xb0. */
/* NONMATCHING (nd 20, 4 edits): the typed corners[index] / partyNodes[index] subscripts emit index + base where retail emits
 * base + index (commutative addu). */
// Retail VA range: 0x002d9aa0-0x002d9b1f (128 bytes)
// Retail VA range: 0x002d9b20-0x002d9bdf (192 bytes)
// Retail VA range: 0x002d9be0-0x002d9c9f (192 bytes)
// Retail VA range: 0x002d9ca0-0x002d9d5f (192 bytes)
// Retail VA range: 0x002d9d60-0x002d9d6f (16 bytes)
/* Test whether the route node is linked into the open search list. */
/* Test whether the route node is linked into the closed search list. */
/* Edge arrays are read with a byte-stride index. */
/* NONMATCHING (nd 14, 4 edits): node->neighbors[index] subscripts emit index + base where retail emits base + index
 * (commutative addu); the Battle global reloads match once a local battle pointer is reloaded at the retail sites. */
/* measured: default nd 14 -> nd 0 with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma opt_loop_invariants reset

/* Caveats:
 * - gBtl, (-0.7f), and gBtlObstacleCornerDirs are raw retail globals; no stable named API was established.
 * - FUN_002d2470, btlTargetIsLinkBlocked, and FUN_004C6B20 are raw helper declarations; FUN_004C6B20 is the retail 2-D normalize helper.
 */
/* View of the BtlAction fields from resultCount (0xC8) that the resolution clear touches. */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Removing this loses btlActionAnyTargetResultHasDownStatus (MATCH nd0 -> MISMATCH nd66) - measured W161. */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Removing this loses btlActionAnyTargetRepelled (MATCH nd0 -> MISMATCH nd1) - measured W161. */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Removing this loses btlActionHealsOtherSameSide (MATCH nd0 -> MISMATCH nd156) - measured W161. */
#pragma opt_loop_invariants on
/* Residual: retail addresses both result fields from the record base (target plus the scaled index) and folds the 0xe0 array offset into each displacement; the typed element address folds it into the base first (nd 77). */
#pragma opt_loop_invariants off

/* Removing this loses btlActionAnyTargetRevived (MATCH nd0 -> MISMATCH nd66) - measured W161. */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Removing this loses btlActionDamagesUnblocked (MATCH nd0 -> MISMATCH nd159) - measured W161. */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Removing this loses btlActionAnyTargetResultHasStumble (MATCH nd0 -> MISMATCH nd1) - measured W161. */
u16 btlTargetGetGenusMask(BtlTarget* target);

/* measured: btlTargetAddEnemyRewards nd 308 -> 0 with opt_loop_invariants on (gBtl is hoisted out of the reward-slot loops). */
#pragma push
#pragma opt_loop_invariants on
/* Add a defeated enemy's experience and reward persona to the battle result. */
// FUN_002D7560
void btlTargetAddEnemyRewards(BtlAction *action)
{
    extern f32 K_FldDungeon_GetExpMultiplier(void);
    BtlUnit *unit;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
    {
        unit = action->unit;
        if (unit->genus == UNIT_GENUS_EC)
        {
            s32 outFlag;
            K_ASSERT(unit->charId < 0x150, 0x37e);
            if ((action->activeFlags & BTLACTION_ACTIVE_REWARDED) == 0)
            {
                u32 rawValue;
                f32 expMultiplier;
                f32 value;
                u32 amount;
                u16 dropItemId;
                int found;
                action->activeFlags |= BTLACTION_ACTIVE_REWARDED;
                rawValue = datCalcGetEnemyExperience(unit->datUnit);
                expMultiplier = K_FldDungeon_GetExpMultiplier();
                value = (f32)rawValue;
                amount = (u32)(value * expMultiplier);
                gBtl->result.baseExperience += amount;

                dropItemId = datCalcRollEnemySpoils(unit->datUnit, &outFlag);
                if ((outFlag != 1) && (action->target.dropOverrideItemId != 0))
                {
                    u8 roll = datCalcRand(DATCALC_RAND_PERCENT);

                    if (roll < action->target.dropOverrideChance)
                        dropItemId = action->target.dropOverrideItemId;
                }
                if (dropItemId != 0)
                {
                    u16 i;
                    found = 0;
                    for (i = 0; i < 3; i++)
                    {
                        if (gBtl->result.rewards[i].dropItemId != dropItemId)
                            continue;
                        gBtl->result.rewards[i].count++;
                        found = 1;
                        break;
                    }
                    if (found == 0)
                    {
                        for (i = 0; i < 3; i++)
                        {
                            if (gBtl->result.rewards[i].dropItemId == 0)
                            {
                                gBtl->result.rewards[i].dropItemId = dropItemId;
                                gBtl->result.rewards[i].count = 1;
                                gBtl->result.rewardCount = i + 1;
                                break;
                            }
                        }
                    }
                }
                if ((gBtlEnemyDataTable[unit->charId].flags & BTLENEMY_FLAG_TREASURE) != 0)
                    gBtl->result.flags |= 2;
                switch (unit->datUnit->id)
                {
                case CHAR_THE_REAPER: gBtl->resultBonusFlags |= BTL_RESULT_BONUS_KILLED_REAPER; break;
                case 0xc2: gBtl->resultBonusFlags |= BTL_RESULT_BONUS_KILLED_0C2; break;
                case 0xc3: gBtl->resultBonusFlags |= BTL_RESULT_BONUS_KILLED_0C3; break;
                case 0xc4: gBtl->resultBonusFlags |= BTL_RESULT_BONUS_KILLED_0C4; break;
                default: break;
                }
            }
        }
    }
}
#pragma pop
/* Applies a death to the acting unit's action: registers the boss death scene (btlBossRegisterVoiceScene); with mode
 * 1 the unit endures at 1 HP (not for SKILL_HOMUNCULUS) with DEAD cleared and flags3 0x10 set, otherwise HP is set to
 * 0 and the unit is marked dead. */
// FUN_002d7890
void btlTargetKillOrEndureUnit(BtlAction* action, u32 mode)
{
    BtlUnit* unit = action->unit;
    u32 flags;

    btlBossRegisterVoiceScene(action, mode);
    if (mode == 1)
    {
        if (action->endureSkillId != SKILL_HOMUNCULUS)
        {
            datCalcSetHp(unit->datUnit, 1);
        }
        datCalcClearBadStatus(unit->datUnit, UNIT_BADSTATUS_DEAD);
        unit->flags3 |= BTLUNIT_FLAG3_ENDURE;
    }
    else
    {
        datCalcSetHp(unit->datUnit, 0);
        datCalcClearBadStatus(unit->datUnit, UNIT_BADSTATUS_ALL);
        datCalcSetBadStatus(unit->datUnit, UNIT_BADSTATUS_DEAD);
        flags = unit->flags3 | BTLUNIT_FLAG3_DEAD;
        unit->flags3 = flags;
        unit->flags3 = flags & 0xffffffef;
    }
}
// FUN_002d7970
void btlTargetPacketAddPending(void* arg)
{
    BtlTargetPacketWork* work = (BtlTargetPacketWork*)arg;
    work->source->unit->packetCount++;
    work->action->unit->packetCount++;
}

/* After HAS_UNIT, Battle mask 0x10 gates HP/SP and the damage flash for a PC that lost either.
 * Mask 0x20 gates bad-status turns, set and clear. A nonzero result.buffMask applies buffs
 * outside both gates. */
// FUN_002D79A0
u32 btlTargetUpdateResultPacket(void *packetWork)
{
    BtlTargetPacketWork *work = (BtlTargetPacketWork *)packetWork;
    BtlAction *action = work->action;
    BtlUnit *unit;
    u32 oldDead;
    u32 oldLowHp;
    u32 oldDown;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
        return 1;
    unit = action->unit;
    oldDead = datCalcIsDead(unit->datUnit, 0);
    oldLowHp = datCalcIsLowHp(unit->datUnit);
    oldDown = datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_OVERHEAT);

    if ((work->targetFlags & 2) != 0)
        action->flags |= BTL_ACTION_FLAG_HIT_CRITICAL;
    if ((work->targetFlags & 4) != 0)
        action->flags |= BTL_ACTION_FLAG_HIT_WEAK;
    if ((work->result.statusFlags & UNIT_BADSTATUS_DOWN) != 0)
        action->flags |= BTL_ACTION_FLAG_DOWN;

    if ((gBtl->flags & BTL_FLAG_APPLY_HP_SP) != 0)
    {
        datCalcAddHp(unit->datUnit, work->result.hpDelta);
        datCalcAddSp(unit->datUnit, work->result.spDelta);
        /* A party member lost hp or sp: the panel flashes red and shakes (bpRootStartPanelDamageFlash). */
        if (((work->result.hpDelta < 0) || (work->result.spDelta < 0)) && (unit->genus == UNIT_GENUS_PC))
            FUN_001feea0(unit->charId); /* bpRootStartPanelDamageFlash, called without its prototype: the u16 goes as loaded */
    }
    if ((gBtl->flags & BTL_FLAG_APPLY_STATUS) != 0)
    {
        btlSupportResetNewStatusTurnCounters(action, work->result.statusFlags);
        datCalcSetBadStatus(unit->datUnit, work->result.statusFlags);
        datCalcClearBadStatus(unit->datUnit, work->result.clearStatusFlags);
    }
    if (work->result.buffMask != 0)
        datCalcAddBuffLevelsByMask(unit->datUnit, work->result.buffMask, 1);

    {
        u32 currentDead = datCalcIsDead(unit->datUnit, 0);
        if ((currentDead != 0) && (oldDead == 0))
        {
            if (unit->genus == UNIT_GENUS_EC)
            {
                gBtl->killCount++;
                if ((work->result.flags & BTL_RESULT_FLAG_ALL_OUT) != 0)
                    gBtl->allOutKillCount++;
                {
                    u32 level = datCalcGetLevel(unit->datUnit);
                    gBtl->result.levelSum += level;
                    if ((s32)gBtl->result.maxLevel < (s32)level)
                        gBtl->result.maxLevel = level;
                }
            }
            btlTargetKillOrEndureUnit(action, (work->result.flags & BTL_RESULT_FLAG_ENDURE) != 0);
            if ((u32)datCalcIsDead(unit->datUnit, 0) != 0)
            {
                if (gBtl->actionList.head == action)
                {
                    H_Pad_StartRumblePattern(0x19, 0x96, 0x19, 0);
                    btlSoundRequestRecord(action, BTLSOUND_EVENT_LEADER_DEATH, ((work->result.statusFlags & UNIT_BADSTATUS_DEAD) != 0), 0, 2);
                }
                else
                    btlSoundRequestRecord(action, BTLSOUND_EVENT_PARTY_DEATH, 0, 0, 0);
            }
        }
        else
        {
            u32 currentLowHp = datCalcIsLowHp(unit->datUnit);
            if ((currentLowHp != 0) && (oldLowHp == 0))
                btlSoundRequestRecord(action, BTLSOUND_EVENT_LOW_HP, 0, 0, 0);
            else
            {
                u32 currentDown = datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_OVERHEAT);
                if ((currentDown != 0) && (oldDown == 0))
                    btlSoundRequestRecord(action, BTLSOUND_EVENT_OVERHEAT, 0, 0, 0);
            }
        }
    }
    btlBossOnHitResult(work->source, action, &work->result);
    btlUnitUpdateIdleAnimFromStatus(unit, 6);
    return 1;
}

// FUN_002d7df0
void btlTargetPacketReleasePending(void* arg)
{
    BtlTargetPacketWork* work = (BtlTargetPacketWork*)arg;
    work->source->unit->packetCount--;
    work->action->unit->packetCount--;
}

/* Copy one 0x1c-byte result now, not a borrowed pointer. The skill target path passes hitOutcome as
 * effectKind and hitKind as targetFlags. The buff update is outside both Battle mask gates for HP/SP and
 * status. */
// FUN_002d7e20
BtlPacket *btlTargetCreateResultPacket(BtlAction *source, BtlAction *action, const void *result, u16 effectKind, u16 targetFlags)
{
    BtlPacket *packet = btlPacketCreate(BTLTARGET_PACKET_RESULT, 0x28);
    BtlTargetPacketWork *work;
    packet->initFunc = btlTargetPacketAddPending;
    packet->updateFunc = btlTargetUpdateResultPacket;
    packet->destroyFunc = btlTargetPacketReleasePending;
    work = (BtlTargetPacketWork *)packet->workData;
    work->source = source;
    work->action = action;
    memcpy(&work->result, result, sizeof(BtlTargetResult));
    work->effect = effectKind;
    work->targetFlags = targetFlags;
    return packet;
}

// FUN_002d7ef0
void btlTargetOneMoreCountPacketAddUnitRef(void* arg)
{
    BtlTargetStatePacketWork* work = (BtlTargetStatePacketWork*)arg;
    work->action->unit->packetCount++;
}
/* Update of the one-more-count packet: flag 2 clears the action's oneMoreCount, otherwise flag 1 increments it (2 wins when both are
 * set); with neither flag any positive count is cleared to 0 (it never steps down by one). Completes in one update. */
// FUN_002d7f10
u32 btlTargetUpdateOneMoreCountPacket(void* arg)
{
    BtlTargetStatePacketWork* work = (BtlTargetStatePacketWork*)arg;
    u8 value;

    if ((work->flags & 2) != 0)
    {
        work->action->oneMoreCount = 0;
    }
    else if ((work->flags & 1) != 0)
    {
        work->action->oneMoreCount++;
    }
    else
    {
        value = work->action->oneMoreCount;
        if (value > 0)
        {
            if (value > 1)
            {
                value = 1;
            }
            work->action->oneMoreCount = value - 1;
        }
    }
    return 1;
}

/* Retail initializes the target-loop result state before dispatch.
 * Keep these aggregate values live across each target's slot loop.
 * The original reconstruction left successfulTargets/finalFlags indeterminate.
 * Retail also selects the nonnegative HP path before the negative callback.
 * This source follows that state transition order intentionally.
 */
// FUN_002d7f90
void btlTargetOneMoreCountPacketReleaseUnitRef(void* arg)
{
    BtlTargetStatePacketWork* work = (BtlTargetStatePacketWork*)arg;
    work->action->unit->packetCount--;
}

// FUN_002d7fb0
BtlPacket* btlTargetCreateOneMoreCountPacket(BtlAction* action, u8 flags)
{
    BtlPacket* packet = btlPacketCreate(BTLTARGET_PACKET_ONE_MORE_COUNT, sizeof(BtlTargetStatePacketWork));
    BtlTargetStatePacketWork* work;

    packet->initFunc = btlTargetOneMoreCountPacketAddUnitRef;
    packet->updateFunc = btlTargetUpdateOneMoreCountPacket;
    packet->destroyFunc = btlTargetOneMoreCountPacketReleaseUnitRef;
    work = (BtlTargetStatePacketWork*)packet->workData;
    work->action = action;
    work->flags = flags;
    return packet;
}

// FUN_002d8020
void btlTargetBuffClearPacketAddUnitRef(void* arg)
{
    BtlTargetActionPacketWork* work = (BtlTargetActionPacketWork*)arg;
    work->action->unit->packetCount++;
}

// FUN_002d8040
u32 btlTargetUpdateBuffClearPacket(void* arg)
{
    BtlTargetActionPacketWork* work = (BtlTargetActionPacketWork*)arg;
    datCalcApplyBuffClearQueue(work->action->unit->datUnit);
    return 1;
}

// FUN_002d8070
void btlTargetBuffClearPacketReleaseUnitRef(void* arg)
{
    BtlTargetActionPacketWork* work = (BtlTargetActionPacketWork*)arg;
    work->action->unit->packetCount--;
}

/* Required existing declarations/notes:
 * - gBtl is the battle-global base; gBtlSkillTable is the 0x2c-byte
 *   attack/effect table, gBtlEnemyDataTable is the 0x3e-byte character table, and
 *   gBtlWeaponTable is the weapon-type x three-column scale table.
 * - btlTargetGetHitReactionAnimId is the preceding target-slot helper.  All other raw FUN_/DAT_
 *   names above remain unnamed because no canonical public API was established.
 */

// FUN_002d8090
BtlPacket* btlTargetCreateBuffClearPacket(BtlAction* action)
{
    BtlPacket* packet = btlPacketCreate(BTLTARGET_PACKET_BUFF_CLEAR, sizeof(BtlTargetActionPacketWork));
    BtlTargetActionPacketWork* work;

    packet->initFunc = btlTargetBuffClearPacketAddUnitRef;
    packet->updateFunc = btlTargetUpdateBuffClearPacket;
    packet->destroyFunc = btlTargetBuffClearPacketReleaseUnitRef;
    work = (BtlTargetActionPacketWork*)packet->workData;
    work->action = action;
    return packet;
}

// FUN_002d80f0
void btlTargetCommandCostPacketAddUnitRef(void* arg)
{
    BtlTargetActionPacketWork* work = (BtlTargetActionPacketWork*)arg;
    work->action->unit->packetCount++;
}

/* Update of the 0x702 packet: pays the cost of the action's command (skill cost as HP or SP by cost type; the item is
 * taken from the inventory). */
// FUN_002d8110
u32 btlTargetUpdateCommandCostPacket(void* workData)
{
    BtlAction ** first = workData;
    BtlAction *action;
    BtlUnit *unit;
    u32 command;
    action = *first;
    unit = action->unit;
    command = action->target.commandId;
    switch (command)
    {
    case BTL_COMMAND_SKILL:
    {
        u16 skillId = action->target.specificId;
        u32 amount = datCalcGetSkillCost(unit->datUnit, skillId);
        if (amount != 0)
        {
            u8 effect = gBtlSkillTable[skillId].costType;
            switch (effect)
            {
            case 1:
                datCalcAddHp(unit->datUnit, -(s32)amount);
                break;
            case 2:
                datCalcAddSp(unit->datUnit, -(s32)amount);
                break;
            default:
                break;
            }
        }
        break;
    }
    case BTL_COMMAND_ITEM:
        if (unit->genus == UNIT_GENUS_PC)
        {
            u16 state = action->target.itemId;
            if (unit->datUnit->id == 1)
            {
                u16 value = datGetItemCount((s16)unit->datUnit->id,
                                             (s16)state);
                datSetItemCount((s16)unit->datUnit->id, (s16)state,
                                  (u16)(value - 1));
            }
            else
            {
                u16 i;
                u32 stateMasked;
                u16 value;
                i = 0;
                stateMasked = (u32)state & 0xffff;
                for (; i < 0xc; i++)
                {
                    value = datGetItemSlotId((s16)unit->datUnit->id,
                                             (s16)i);
                    if (stateMasked == value)
                        break;
                }
                value = datGetItemSlotValue((s16)unit->datUnit->id, (s16)i);
                datSetItemSlotValue((s16)unit->datUnit->id, (s16)i,
                                  (s32)value - 1);
        }
        }
        break;
    case BTL_COMMAND_SUMMON:
    case BTL_COMMAND_ATTACK:
        break;
    default:
        break;
    }
    return 1;
}

// FUN_002d8310
void btlTargetCommandCostPacketReleaseUnitRef(void* arg)
{
    BtlTargetActionPacketWork* work = (BtlTargetActionPacketWork*)arg;
    work->action->unit->packetCount--;
}

// FUN_002d8330

BtlPacket* btlTargetCreateCommandCostPacket(BtlAction* action)
{
    BtlPacket* packet = btlPacketCreate(BTLTARGET_PACKET_COMMANDCOST, sizeof(BtlTargetActionPacketWork));
    BtlTargetActionPacketWork* work;

    packet->initFunc = btlTargetCommandCostPacketAddUnitRef;
    packet->updateFunc = btlTargetUpdateCommandCostPacket;
    packet->destroyFunc = btlTargetCommandCostPacketReleaseUnitRef;
    work = (BtlTargetActionPacketWork*)packet->workData;
    work->action = action;
    return packet;
}

/* measured: default nd 17 -> nd 0 with opt_propagation off. */
#pragma push
#pragma opt_propagation off
/* Record to request when the battle opens (by enemy count and level difference). */
// FUN_002d8390
int btlEfficacyGetResultIndexOnBattleStart(void)
{
  u16 selector;
  u32 comparison;
  u32 level;
  BtlUnit* unit;
  u16 enemyFlags;
  BtlEnemyData* enemyTable;
  u16 state;
  int difference;
  int hasStatus;
  int hasFlag40;
  int hasFlag80;

  selector = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
  if (selector > 5) {
    return -1;
  }
  comparison = btlTargetGetAverageLevel(2, UNIT_BADSTATUS_DEAD);
  level = datCalcGetLevel(gBtl->actionList.head->unit->datUnit);
  difference = (s32)(comparison - (level & 0xff)) >= 4;
  hasStatus = 0;
  hasFlag40 = 0;
  hasFlag80 = 0;
  for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next) {
    if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DISTRESS) != 0) {
      hasStatus = 1;
    }
    enemyTable = gBtlEnemyDataTable;
    enemyFlags = enemyTable[unit->charId].flags;
    if ((enemyFlags & 0x40) != 0) {
      hasFlag40 = 1;
    }
    if ((enemyFlags & 0x80) != 0) {
      hasFlag80 = 1;
    }
  }
  state = gBtl->openingSide;
  switch (state) {
  case 0:
    if (hasFlag80) {
      return 10;
    }
    if (hasFlag40) {
      return 0xb;
    }
    if (difference) {
      return selector + 4;
    }
    return selector - 1;
  case 1:
    if (hasFlag80) {
      return 0x50;
    }
    if (hasFlag40) {
      return 0x51;
    }
    if (difference) {
      return selector + 0x45 + (hasStatus ? 5 : 0);
    }
    return selector + 0x3b + (hasStatus ? 5 : 0);
  case 2:
    if (hasFlag80) {
      return 0x5c;
    }
    if (hasFlag40) {
      return 0x5d;
    }
    if (difference) {
      return selector + 0x56;
    }
    return selector + 0x51;
  default:
    return -1;
  }
}
#pragma pop
#pragma opt_propagation reset



// FUN_002D8610
u32 btlEfficacyGetResultIndexOnAuto(void)
{
  u16 count;
  u32 result;
  if (gBtl->supportRecordSlots[0].id == 0x5e) {
    result = 0xffffffff;
  }
  else {
    count = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_PC,UNIT_BADSTATUS_DEAD);
    if (count < 2) {
      result = 0xffffffff;
    }
    else {
      result = 0x5e;
    }
  }
  return result;
}

/* Residual: retail places the second==1 result block between the case 0 block and the default block; structured control flow puts it after the switch (nd 2, branch targets only). */
// FUN_002D8680
int btlEfficacyGetResultIndexOnEscapeFailed(u32 first, int second)
{
    int result;

    switch (second)
    {
    case 0:
        result = 0x5f;
        break;
    case 1:
        result = -1;
        break;
    default:
        result = -1;
        break;
    }
    return result;
}

// FUN_002D86C0
int btlEfficacyGetResultIndexOnEscape(BtlAction* action)
{
    BtlUnit* unit = action->unit;
    if (unit->genus != UNIT_GENUS_PC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case PC_YUKARI: return 0x60;
        case PC_AIGIS: return 0x61;
        case PC_MITSURU: return 0x62;
        case PC_JUNPEI: return 0x63;
        case PC_AKIHIKO: return 0x64;
        case PC_KEN: return 0x65;
        case PC_SHINJIRO_OR_METIS: return 0x66;
        case PC_KOROMARU: return 0x67;
        default: return -1;
    }
}

// FUN_002d8780
int btlEfficacyGetResultIndexForOneToFourEnemies(void)
{
    int activeEnemyCount;

    activeEnemyCount = btlTargetCountUnitsWithoutBadStatus(BTL_EFFICACY_ENEMY_GENUS_MASK, UNIT_BADSTATUS_DEAD) & 0xffff;
    if (activeEnemyCount >= BTL_EFFICACY_ONE_TO_FOUR_ENEMY_COUNT_END)
    {
        return BTL_EFFICACY_NO_RESULT;
    }
    if (activeEnemyCount == 0)
    {
        return BTL_EFFICACY_NO_RESULT;
    }
    return BTL_EFFICACY_ONE_TO_FOUR_RESULT_BASE - activeEnemyCount;
}

// FUN_002d87e0
int btlEfficacyGetResultIndexForTwoToFiveEnemies(void)
{
    int activeEnemyCount;

    activeEnemyCount = btlTargetCountUnitsWithoutBadStatus(BTL_EFFICACY_ENEMY_GENUS_MASK, UNIT_BADSTATUS_DEAD) & 0xffff;
    // Keep the retail comparison forms: this callback accepts enemy counts [2, 5].
    if (activeEnemyCount > 5)
    {
        return BTL_EFFICACY_NO_RESULT;
    }
    if (activeEnemyCount < 2)
    {
        return BTL_EFFICACY_NO_RESULT;
    }
    return BTL_EFFICACY_TWO_TO_FIVE_RESULT_BASE - activeEnemyCount;
}

/* Record to request when the reinforcement unit arrives (per character). */
// FUN_002d8850
s32 btlEfficacyGetResultIndexOnReinforce(BtlAction* action)
{
    bool noRandom;
    if (action->unit->genus != UNIT_GENUS_PC) {
        return -1;
    }
    noRandom = (u16)btlActionGetReinforcementRosterState() == 0;
    switch (action->unit->charId) {
    case PC_YUKARI:
        if (noRandom) return 0x72;
        return 0x71;
    case PC_AIGIS:
        if (noRandom) return 0x74;
        return 0x73;
    case PC_MITSURU:
        if (noRandom) return 0x76;
        return 0x75;
    case PC_JUNPEI:
        if (noRandom) return 0x78;
        return 0x77;
    case PC_AKIHIKO:
        if (noRandom) return 0x7a;
        return 0x79;
    case PC_KEN:
        if (noRandom) return 0x7c;
        return 0x7b;
    case PC_SHINJIRO_OR_METIS:
        if (noRandom) return 0x7e;
        return 0x7d;
    case PC_KOROMARU:
        if (noRandom) return 0x80;
        return 0x7f;
    default:
        return -1;
    }
}

/* Record to request when the reinforce timer picks an extra unit (by its unit id). */
// FUN_002d89e0 MATCHING
s32 btlEfficacyGetResultIndexOnReinforcePick(u32 first, s32 second)
{
    (void)first;
    switch (second)
    {
    case PC_YUKARI:
        return 0xbf;
    case PC_AIGIS:
        return 0xc0;
    case PC_MITSURU:
        return 0xc1;
    case PC_JUNPEI:
        return 0xc2;
    case PC_AKIHIKO:
        return 0xc3;
    case PC_KEN:
        return 0xc4;
    case PC_SHINJIRO_OR_METIS:
        return 0xc5;
    case PC_KOROMARU:
        return 0xc6;
    default:
        return -1;
    }
}

// FUN_002d8a80
s32 btlEfficacyGetResultIndexForEvent8(void)
{
    s32 result;
    switch (gBtl->startInfo.enmUnits->encountId)
    {
    case BTLENCOUNT_EMPRESS_EMPEROR:
        result = 0x88;
        break;
    default:
        result = 0x87;
        break;
    }
    return result;
}

// FUN_002d8ac0
s32 btlEfficacyGetResultIndexForEvent9(void)
{
    s32 result;
    switch (gBtl->startInfo.enmUnits->encountId)
    {
    case BTLENCOUNT_EMPRESS_EMPEROR:
        result = 0x84;
        break;
    default:
        result = 0x83;
        break;
    }
    return result;
}

// FUN_002d8b00 MATCHING
s32 btlEfficacyGetResultIndexOnAnalyze(void)
{
    return 0x8f;
}

// FUN_002d8b10 MATCHING
s32 btlEfficacyGetResultIndexOnAssist(void)
{
    return 0xb6;
}

// FUN_002d8b20 MATCHING
s32 btlEfficacyGetResultIndexOnOracleA(void)
{
    return 0xb1;
}

// FUN_002d8b30 MATCHING
s32 btlEfficacyGetResultIndexOnOracleB(void)
{
    return 0xb2;
}

/* Record to request for the victory line of the winner. */
// FUN_002D8B40
s32 btlEfficacyGetResultIndexOnWin(BtlAction* action)
{
    DatUnit* datUnit;
    u16 hp;
    u16 maxHp;
    s32 hpPercent;
    if (gBtl->actionList.head != action)
    {
        return -1;
    }
    if (datGetFlag(FLG_MONORAIL_WIN_OVERRIDE) != 0)
    {
        if (datGetFlag(FLG_MONORAIL_WIN_EVE151) != 0)
        {
            return 0x1ba;
        }
        if (datGetFlag(FLG_MONORAIL_WIN_EVE149) != 0)
        {
            return 0x1bc;
        }
    }
    if (gBtl->killCount == 0)
    {
        return 0x6c;
    }
    datUnit = action->unit->datUnit;
    hp = (u16)datCalcGetHp(datUnit);
    maxHp = (u16)datCalcGetMaxHp(datUnit);
    hpPercent = hp * 100 / maxHp;
    if (hpPercent > 0x46)
    {
        if ((s32)gBtl->actionList.head->turnCount < 3)
        {
            if (btlSupportIsCharEventFlagSet(PC_FUUKA) == 0)
            {
                return 0xce;
            }
            return 0xd1;
        }
    }
    if (hpPercent > 0x1e)
    {
        if (btlSupportIsCharEventFlagSet(PC_FUUKA) == 0)
        {
            return 0xcf;
        }
        return 0xd2;
    }
    if (btlSupportIsCharEventFlagSet(PC_FUUKA) == 0)
    {
        return 0xd0;
    }
    return 0xd3;
}

/* Per-character record, event 16. */
// FUN_002d8cf0
s32 btlEfficacyGetResultIndexForConditionSick(BtlAction* action)
{
    BtlUnit* unit;
    unit = action->unit;
    if (unit->genus != UNIT_GENUS_PC)
    {
        return -1;
    }
    switch (unit->charId)
    {
    case PC_HERO:
        return 0xd4;
    case PC_YUKARI:
        return 0xd5;
    case PC_AIGIS:
        return 0xd6;
    case PC_MITSURU:
        return 0xd7;
    case PC_JUNPEI:
        return 0xd8;
    case PC_AKIHIKO:
        return 0xd9;
    case PC_KEN:
        return 0xda;
    case PC_SHINJIRO_OR_METIS:
        return 0xdb;
    case PC_KOROMARU:
        return 0xdc;
    default:
        return -1;
    }
}

// FUN_002d8db0 MATCHING
s32 btlEfficacyGetResultIndexForEvent17None(void)
{
    return -1;
}

/* Per-character record, event 18. */
// FUN_002d8dc0
s32 btlEfficacyGetResultIndexForConditionTired(BtlAction* action)
{
    BtlUnit* unit;
    unit = action->unit;
    if (unit->genus != UNIT_GENUS_PC)
    {
        return -1;
    }
    switch (unit->charId)
    {
    case PC_HERO:
        return 0xdd;
    case PC_YUKARI:
        return 0xde;
    case PC_AIGIS:
        return 0xdf;
    case PC_MITSURU:
        return 0xe0;
    case PC_JUNPEI:
        return 0xe1;
    case PC_AKIHIKO:
        return 0xe2;
    case PC_KEN:
        return 0xe3;
    case PC_SHINJIRO_OR_METIS:
        return 0xe4;
    case PC_KOROMARU:
        return 0xe5;
    default:
        return -1;
    }
}

/* Leader-down sound selector (event 19, table 0x006978f0): return 0xe8 for nonzero mode (UNIT_BADSTATUS_DEAD in
 * the result), else 0xe9 for either action flag in 0x1800, else 0xe7 if Fuuka's event flag is set or 0xe6 if
 * clear. */
// FUN_002d8e80
s32 btlEfficacyGetResultIndexOnLeaderDeath(BtlAction* action, s32 mode)
{
    s32 result;

    if (mode != 0)
    {
        result = 0xe8;
    }
    else if ((action->flags & (BTL_ACTION_FLAG_HIT_WEAK | BTL_ACTION_FLAG_HIT_CRITICAL)) != 0)
    {
        result = 0xe9;
    }
    else
    {
        if (btlSupportIsCharEventFlagSet(PC_FUUKA) == 0)
        {
            result = 0xe6;
        }
        else
        {
            result = 0xe7;
        }
    }
    return result;
}






/* Required symbol/type notes:
 * - The canonical TU must provide gBtl (Battle work base), gEncountTbl
 *   (the 0x1c-byte effect-flag table base), and gBtlSoundEventSelectors, an array of
 *   four-argument effect callbacks returning signed 64-bit values.
 * - Existing headers provide BtlAction/BtlTarget/BtlUnit, datCalcRand,
 *   datCalcChkBadStatus, datCalcIsDead, datGetFlag, datGetScenarioMode, and
 *   btlUnitFindFromId. If the TU keeps raw retail aliases instead, map these
 *   to FUN_002FFBC0, FUN_00300580, FUN_0030B5A0, FUN_0016F190,
 *   FUN_0017D800, and FUN_00289030 respectively.
 * - Unresolved retail helpers required by these bodies are btlTargetGetGenusMask,
 *   datCalcIsDiaOrMediaSkill, btlSoundArmRecordRequest, btlSoundStopRecord, btlGetAnalyzeTargetUnitId, btlSetAnalyzeTargetUnitId,
 *   datUnitIsGenusDefeated, btlGetEncountId, itfMesRecordCount, fclMiscSetBmdSource,
 *   fclMiscQueueRequest, fclMiscGetRecordCount, btlOrderContainsAction2, btlOrderAppendAction2,
 *   btlActionCreateWithUnit, bpRootRebuildPartyPanels, and the recursive btlSoundRequestRecord/btlActionArmTurnTimer.
 * - btlActionArmTurnTimer intentionally leaves threshold unchanged when both 0x140
 *   and 0x141 are clear, matching retail's uninitialized saved-register path;
 *   normal retail call paths select one of those flags.
 */

/* Removing this loses btlSupportResetNewStatusTurnCounters (MATCH nd0 -> MISMATCH nd52) - measured W161. */


/* Removing this loses btlSoundReset (MATCH nd0 -> MISMATCH nd64) - measured W161. */


// FUN_002d8ef0
s32 btlEfficacyGetResultIndexOnBad(BtlAction* action)
{
    s32 result;

    if (gBtl->actionList.head == action)
    {
        result = 0xea;
    }
    else if (action->unit->genus == UNIT_GENUS_EC)
    {
        result = 0xeb;
    }
    else
    {
        result = -1;
    }
    return result;
}


// FUN_002d8f40
s32 btlEfficacyGetResultIndexOnBadLeader(BtlAction* action)
{
    s32 result;

    if (gBtl->actionList.head == action)
    {
        result = 0x18e;
    }
    else
    {
        result = -1;
    }
    return result;
}


/* Record to request on a counter hit (per character). */
// FUN_002D8F70
s32 btlEfficacyGetResultIndexOnEnemiesLeft(BtlAction* action)
{
    s32 count;
    s32 wasSet;
    u8 level;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return -1;
    }
    count = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD) & 0xffff;
    wasSet = (action->activeFlags & BTLACTION_ACTIVE_ENEMIES_LEFT_QUERIED) != 0;
    action->activeFlags |= BTLACTION_ACTIVE_ENEMIES_LEFT_QUERIED;
    switch (action->unit->charId) {
    case PC_HERO:
        level = action->oneMoreCount;
        if (level <= 1 || !wasSet) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0xF0 - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0xF3 - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0xF5 - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0xF6 - count;
        }
        return -1;
    case PC_YUKARI:
        level = action->oneMoreCount;
        if (level < 2) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0xFB - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0xFE - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0x100 - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0x101 - count;
        }
        if (level == 5) {
            if (count > 0) {
                return -1;
            }
            return 0x101 - count;
        }
        return -1;
    case PC_AIGIS:
        level = action->oneMoreCount;
        if (level < 2) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0x106 - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0x109 - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0x10B - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0x10C - count;
        }
        if (level == 5) {
            if (count > 0) {
                return -1;
            }
            return 0x10C - count;
        }
        return -1;
    case PC_MITSURU:
        level = action->oneMoreCount;
        if (level < 2) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0x111 - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0x114 - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0x116 - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0x117 - count;
        }
        if (level == 5) {
            if (count > 0) {
                return -1;
            }
            return 0x117 - count;
        }
        return -1;
    case PC_JUNPEI:
        level = action->oneMoreCount;
        if (level < 2) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0x11C - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0x11F - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0x121 - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0x122 - count;
        }
        if (level == 5) {
            if (count > 0) {
                return -1;
            }
            return 0x122 - count;
        }
        return -1;
    case PC_AKIHIKO:
        level = action->oneMoreCount;
        if (level < 2) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0x127 - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0x12A - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0x12C - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0x12D - count;
        }
        if (level == 5) {
            if (count > 0) {
                return -1;
            }
            return 0x12D - count;
        }
        return -1;
    case PC_KEN:
        level = action->oneMoreCount;
        if (level < 2) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0x132 - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0x135 - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0x137 - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0x138 - count;
        }
        if (level == 5) {
            if (count > 0) {
                return -1;
            }
            return 0x138 - count;
        }
        return -1;
    case PC_SHINJIRO_OR_METIS:
        level = action->oneMoreCount;
        if (level < 2) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0x13D - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0x140 - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0x142 - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0x143 - count;
        }
        if (level == 5) {
            if (count > 0) {
                return -1;
            }
            return 0x143 - count;
        }
        return -1;
    case PC_KOROMARU:
        level = action->oneMoreCount;
        if (level < 2) {
            if (count >= 5 || count == 0) {
                return -1;
            }
            return 0x148 - count;
        }
        if (level == 2) {
            if (count >= 4 || count == 0) {
                return -1;
            }
            return 0x14B - count;
        }
        if (level == 3) {
            if (count >= 3 || count == 0) {
                return -1;
            }
            return 0x14D - count;
        }
        if (level == 4) {
            if (count >= 2 || count == 0) {
                return -1;
            }
            return 0x14E - count;
        }
        if (level == 5) {
            if (count > 0) {
                return -1;
            }
            return 0x14E - count;
        }
        return -1;
    default:
        return -1;
    }
}


// FUN_002d9aa0
s32 btlEfficacyGetResultIndexOnKnockDown(BtlAction* action, u32 flags)
{
    if (action->unit->genus != UNIT_GENUS_PC)
    {
        return -1;
    }
    if (gBtl->actionList.head != action)
    {
        return -1;
    }
    if ((flags & 2) != 0)
    {
        return 0x150;
    }
    if ((flags & 4) != 0)
    {
        return 0x14f;
    }
    return -1;
}















/* Retail formation reference recovery, retained NONMATCHING until codegen cleanup. */




/* Target forward declarations. */
// Typed alias for callers that consume the helper's full 16-bit result.
// The caller passes two 32-bit resource identifiers.



























/* W322 probe: btlFormationGetEntryRotation with opt_common_subs off improved normalized_diff 389 -> 372 (object 680/688). */












































































/* Removing this loses btlEffectListMenuCollectSkills (MATCH nd0 -> MISMATCH nd119) - measured W161. */

/* W322 probe: btlEffectListMenuHandleInput with opt_loop_invariants on improved normalized_diff 431 -> 373 (object 796/816). */










































/* W322 probe: btlTargetSelectionCollectUnits with opt_loop_invariants on improved normalized_diff 479 -> 446 (object 688/688). */

/* W322 probe: btlTargetSelectionStepWithDpad with opt_loop_invariants on improved normalized_diff 1574 -> 1570 (object 1988/2064). */





/* Removing this loses btlTargetSelectionSelectByUid (MATCH nd0 -> MISMATCH nd12) - measured W161. */
/* Removing this loses FUN_002c09f0 (MATCH nd0 -> MISMATCH nd50) - measured W161. */










/* Removing this loses FUN_002c1490 (MATCH nd0 -> MISMATCH nd44) - measured W161. */
/* Removing this loses btlCond_ENHP_O (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses FUN_002c15e0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */


/* Removing this loses FUN_002c16a0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */



/* Removing this loses FUN_002c17b0 (MATCH nd0 -> MISMATCH nd86) - measured W161. */
/* Removing this loses btlCond_ENBAD_ALL (MATCH nd0 -> MISMATCH nd153) - measured W161. */

/* Removing this loses btlCond_ENID (MATCH nd0 -> MISMATCH nd124) - measured W161. */

/* Removing this loses btlCond_ENHOJO (MATCH nd0 -> MISMATCH nd135) - measured W161. */








/* Removing this loses btlCond_ENHANSYA (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENKYUSYU (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENMUKOU (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENWEAK (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENUSEATTR (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENUSESKIL (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENGROUP (MATCH nd0 -> MISMATCH nd44) - measured W161. */





/* Removing this loses btlCond_ENHANSYA_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENKYUSYU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENMUKOU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */

/* Removing this loses btlCond_ENWEAK_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */


/* Removing this loses btlCond_ENALLHP (MATCH nd0 -> MISMATCH nd175) - measured W161. */

/* Removing this loses FUN_002c2be0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses btlCond_ENWEAK_ST_PAI (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses FUN_002c2ca0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */


/* W322 probe: btlAICommandNomalCheck with opt_loop_invariants on improved normalized_diff 178 -> 158 (object 540/544). */


/* Removing this loses FUN_002c3150 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses btlCond_ENNOMAL_ST (MATCH nd0 -> MISMATCH nd43) - measured W161. */
/* Removing this loses FUN_002c3210 (MATCH nd0 -> MISMATCH nd43) - measured W161. */



/* Removing this loses btlCond_ENOVERLV (MATCH nd0 -> MISMATCH nd148) - measured W161. */



/* W322 probe: btlAICommandPickAi with opt_loop_invariants on improved normalized_diff 817 -> 808 (object 1056/1136). */





































/* W322 probe: btlAICommandPickSkillClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 48 (object 484/496). */

/* W322 probe: btlAICommandPickItemClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 56 (object 492/496). */

/* W322 probe: btlAICommandPickSkillClosestToFullHeal with opt_loop_invariants on improved normalized_diff 239 -> 19 (object 460/464). */

/* W322 probe: btlAICommandPickItemClosestToFullHeal with opt_common_subs off improved normalized_diff 288 -> 210 (object 472/480). */

/* W322 probe: btlAICommandPickAttackSkill with opt_loop_invariants on improved normalized_diff 534 -> 533 (object 840/848). */




/* W322 probe: btlAICommandPickItemOfElement with opt_common_subs off improved normalized_diff 457 -> 456 (object 664/720). */

/* W322 rerun probe: btlAICommandPickTargetByInjury with opt_loop_invariants on improved normalized_diff 191 -> 125 (object 1068/1072). */



















































































/* Removing this loses FUN_002ca480 (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyMp (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyLvO (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses FUN_002ca7b0 (MATCH nd0 -> MISMATCH nd202) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHojo (MATCH nd0 -> MISMATCH nd113) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHansya (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyKyusyu (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyMukou (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyWeak (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyUseAttr (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyUseSkil (MATCH nd0 -> MISMATCH nd158) - measured W161. */
/* Removing this loses FUN_002cb030 (MATCH nd0 -> MISMATCH nd89) - measured W161. */
/* Removing this loses btlAICommandOppSideIdQueryMyHrec (MATCH nd0 -> MISMATCH nd89) - measured W161. */

































































/* Removing this loses FUN_002cdad0 (MATCH nd0 -> MISMATCH nd74) - measured W161. */







/* Removing this loses FUN_002cde60 (MATCH nd0 -> MISMATCH nd42) - measured W161. */


















/* Removing this loses btlAICommandScriptFindHighestLevelOppActionId (MATCH nd0 -> MISMATCH nd263) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma opt_rebuildconditionals reset




















/* W322 probe: btlAICommandScriptFindLowestHpPcInRangeActionId with opt_loop_invariants on improved normalized_diff 190 -> 188 (object 472/480). */










/* Selector for event 24: per party character (not Fuuka) records 0x151..0x159; the caller passes the target's action,
 * so it is the dodging party member's line. */
// FUN_002d9b20
s32 btlEfficacyGetResultIndexOnMiss(BtlAction* action)
{
    if (action->unit->genus != UNIT_GENUS_PC)
    {
        return -1;
    }
    switch (action->unit->charId)
    {
    case PC_HERO:
        return 0x151;
    case PC_YUKARI:
        return 0x152;
    case PC_AIGIS:
        return 0x153;
    case PC_MITSURU:
        return 0x154;
    case PC_JUNPEI:
        return 0x155;
    case PC_AKIHIKO:
        return 0x156;
    case PC_KEN:
        return 0x157;
    case PC_SHINJIRO_OR_METIS:
        return 0x158;
    case PC_KOROMARU:
        return 0x159;
    case 0:
    case PC_FUUKA:
    default:
        return -1;
    }
}

/* Record to request when a party unit drops to low HP. */
// FUN_002d9be0
s32 btlEfficacyGetResultIndexOnLowHp(BtlAction* action)
{
    if (action->unit->genus != UNIT_GENUS_PC)
    {
        return -1;
    }
    switch (action->unit->charId)
    {
    case PC_HERO:
        return 0x15a;
    case PC_YUKARI:
        return 0x15b;
    case PC_AIGIS:
        return 0x15c;
    case PC_MITSURU:
        return 0x15d;
    case PC_JUNPEI:
        return 0x15e;
    case PC_AKIHIKO:
        return 0x15f;
    case PC_KEN:
        return 0x160;
    case PC_SHINJIRO_OR_METIS:
        return 0x161;
    case PC_KOROMARU:
        return 0x162;
    case 0:
    case PC_FUUKA:
    default:
        return -1;
    }
}

/* Record to request when a party member other than the leader dies. */
// FUN_002d9ca0
s32 btlEfficacyGetResultIndexOnPartyDeath(BtlAction* action)
{
    if (action->unit->genus != UNIT_GENUS_PC)
    {
        return -1;
    }
    switch (action->unit->charId)
    {
    case PC_HERO:
        return -1;
    case PC_YUKARI:
        return 0x163;
    case PC_AIGIS:
        return 0x165;
    case PC_MITSURU:
        return 0x167;
    case PC_JUNPEI:
        return 0x169;
    case PC_AKIHIKO:
        return 0x16b;
    case PC_KEN:
        return 0x16d;
    case PC_SHINJIRO_OR_METIS:
        return 0x16f;
    case PC_KOROMARU:
        return 0x171;
    case 0:
    case PC_FUUKA:
    default:
        return -1;
    }
}

// FUN_002d9d60
s32 btlEfficacyGetResultIndexOnOverheat(BtlAction* action)
{
    return -1;
}

/* One idle-voice candidate: the voice id and the party member (DatUnit id, -1 for the whole party) it is spoken for. */
typedef struct BtlVoiceCandidate {
    s16 voiceId;
    s16 charId;
} BtlVoiceCandidate;

/* Idle party voice picker: collects the candidate lines (low HP, bad statuses, absent party members, boss flags, skill
 * flags) and picks one at random. measured: btlEfficacyGetResultIndexOnCommandIdle nd 1845 -> 0 with opt_loop_invariants on (the gBtl load is
 * hoisted ahead of the party and enemy scans); the id is read through the picked entry and the char id by re-indexing
 * the list (nd 10 with the entry pointer for both). */
#pragma push
#pragma opt_loop_invariants on
/* Pick a random idle party remark when the command menu opens. */
// FUN_002D9D70
s32 btlEfficacyGetResultIndexOnCommandIdle(BtlAction* action)
{
    BtlVoiceCandidate list[64];
    BtlVoiceCandidate* entry;
    BtlUnit* unit;
    BtlAction* unitAction;
    DatPersonaWork* persona;
    u16 count;
    u16 lowHpCount;
    u16 i;
    u16 pcId;
    u16 slot;
    u16 extra;
    u16 hp;
    u16 pick;
    u16 selector;
    u32 badStatus;
    s32 hasFlag;
    BtlUnit* enemy;
    s16 voice;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return -1;
    }
    count = 0;
    lowHpCount = 0;
    for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next) {
        if (datCalcIsDead(unit->datUnit, 0) == 0) {
            unitAction = btlActionFindByUnit(unit);
            if (unitAction == NULL || (unitAction->flags & BTLACTION_FLAG_ESCAPED) == 0) {
                if (datCalcIsLowHp(unit->datUnit) != 0) {
                    list[count].voiceId = 0x174;
                    list[count].charId = unit->charId;
                    count++;
                    lowHpCount++;
                }
                if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_CHARM) != 0) {
                    list[count].voiceId = 0x18f;
                    list[count].charId = unit->charId;
                    count++;
                } else if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_PANIC) != 0) {
                    list[count].voiceId = 0x19a;
                    list[count].charId = unit->charId;
                    count++;
                } else if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_FEAR) != 0) {
                    list[count].voiceId = 0x1a3;
                    list[count].charId = unit->charId;
                    count++;
                } else if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_RAGE) != 0) {
                    list[count].voiceId = 0x1ac;
                    list[count].charId = unit->charId;
                    count++;
                } else if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_FREEZE) != 0) {
                    list[count].voiceId = 0x1bd;
                    list[count].charId = unit->charId;
                    count++;
                } else if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_SHOCK) != 0) {
                    list[count].voiceId = 0x1c6;
                    list[count].charId = unit->charId;
                    count++;
                }
                if (unit->charId != PC_HERO && unit->charId < PC_MAX) {
                    datPersonaIsPartyPersona(datPersonaGetByPcId(unit->charId));
                }
                if (unit->charId == PC_HERO && datGetTotalBtl() < 2) {
                    entry = &list[count];
                    entry->voiceId = -1;
                    switch (datGetPhysicalCondition(unit->charId)) {
                    case PHYSICAL_CONDITION_GREAT:
                        entry->voiceId = 0x186;
                        break;
                    case PHYSICAL_CONDITION_GOOD:
                        entry->voiceId = -1;
                        break;
                    case PHYSICAL_CONDITION_TIRED:
                        entry->voiceId = 0x187;
                        break;
                    case PHYSICAL_CONDITION_SLIGHTLY_SICK:
                        entry->voiceId = -1;
                        break;
                    case PHYSICAL_CONDITION_SICK:
                        entry->voiceId = 0x188;
                        break;
                    }
                    if (entry->voiceId >= 0) {
                        entry->charId = -1;
                        count++;
                    }
                } else if (unit->charId == PC_AIGIS && datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_OVERHEAT) != 0) {
                    list[count].voiceId = 0x1b5;
                    list[count].charId = -1;
                    count++;
                }
            }
        }
    }
    if (lowHpCount >= 3) {
        list[count].voiceId = 0x17d;
        list[count].charId = -1;
        count++;
    }
    for (i = 0; i < 4; i++) {
        pcId = datGetPartyId(i);
        if (pcId > 0 && pcId < PC_MAX && btlUnitFindByGenusAndCharId(UNIT_GENUS_PC, pcId) == 0) {
            for (slot = 0; slot < 4U; slot++) {
                DatUnitPc* member = gBtl->startInfo.partyUnits[slot];

                if (member != NULL && member->base.unit != NULL && member->base.unit->id == pcId) {
                    break;
                }
            }
            if (slot == 4) {
                for (extra = 0; extra < 3U; extra++) {
                    DatUnitGenusBase* genus = gBtl->startInfo.extraUnits[extra].genus;

                    if (genus != NULL && genus->unit != NULL && genus->unit->id == pcId) {
                        break;
                    }
                }
                if (extra == 3) {
                    hp = datGetHp(pcId);
                    badStatus = datGetBadStatusNoDown(pcId);
                    if (hp != 0 && (badStatus & UNIT_BADSTATUS_DEAD) == 0 && (hp * 100) / datGetMaxHp(pcId) < 0x1f) {
                        switch (pcId) {
                        case PC_YUKARI:
                            list[count].voiceId = 0x17e;
                            break;
                        case PC_AIGIS:
                            list[count].voiceId = 0x17f;
                            break;
                        case PC_MITSURU:
                            list[count].voiceId = 0x180;
                            break;
                        case PC_JUNPEI:
                            list[count].voiceId = 0x181;
                            break;
                        case PC_AKIHIKO:
                            list[count].voiceId = 0x182;
                            break;
                        case PC_KEN:
                            list[count].voiceId = 0x183;
                            break;
                        case PC_SHINJIRO_OR_METIS:
                            list[count].voiceId = 0x184;
                            break;
                        case PC_KOROMARU:
                            list[count].voiceId = 0x185;
                            break;
                        }
                        list[count].charId = -1;
                        count++;
                    }
                }
            }
        }
    }
    hasFlag = 0;
    for (enemy = gBtl->unitLists[UNIT_GENUS_EC].head; enemy != NULL; enemy = enemy->next) {
        if ((gBtlEnemyDataTable[enemy->charId].flags & BTLENEMY_FLAG_TREASURE) != 0) {
            hasFlag = 1;
        }
    }
    if (hasFlag != 0) {
        list[count].voiceId = 0x18d;
        list[count].charId = -1;
        count++;
    }
    selector = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD);
    if (gBtl->supportRecordSlots[2].eventIdOrEnemyCount == selector) {
        if (selector < 5 && selector > 0) {
            list[count].voiceId = selector + 0x188;
            list[count].charId = -1;
            count++;
        }
    } else {
        gBtl->supportRecordSlots[2].eventIdOrEnemyCount = selector;
    }
    if (datCalcHasBuffStates(gBtl->actionList.head->unit->datUnit, 0xa) != 0) {
        list[count].voiceId = 0x1b6;
        list[count].charId = -1;
        count++;
    }
    if (datCalcHasBuffStates(gBtl->actionList.head->unit->datUnit, 0x80) != 0) {
        list[count].voiceId = 0x1b7;
        list[count].charId = -1;
        count++;
    }
    if (datCalcHasBuffStates(gBtl->actionList.head->unit->datUnit, 0x220) != 0) {
        list[count].voiceId = 0x1b8;
        list[count].charId = -1;
        count++;
    }
    persona = datPersonaGetHeroPersona(datPersonaGetEquippedHeroPersonaSlot());
    if (btlGetEncountId() == BTLENCOUNT_NYX ||
        (persona->id != PERSONA_UNIVERSE && datCalcHasSkill(gBtl->actionList.head->unit->datUnit, SKILL_FOR_DEBUG) == 0)) {
        datPersonaIsPartyPersona(persona);
    }
    if (count <= 0) {
        return -1;
    }
    pick = datCalcRand(count);
    entry = &list[pick];
    voice = entry->voiceId;
    if (gBtl->supportRecordSlots[2].id == voice) {
        return -1;
    }
    gBtl->supportRecordSlots[2].id = voice;
    if (list[pick].charId >= 0) {
        if (voice == 0x18f) {
            if (list[pick].charId != PC_HERO) {
                voice += 2;
            } else {
                voice = -1;
            }
        }
        switch (list[pick].charId) {
        case PC_YUKARI:
            voice += 1;
            break;
        case PC_AIGIS:
            voice += 2;
            break;
        case PC_MITSURU:
            voice += 3;
            break;
        case PC_JUNPEI:
            voice += 4;
            break;
        case PC_AKIHIKO:
            voice += 5;
            break;
        case PC_KEN:
            voice += 6;
            break;
        case PC_SHINJIRO_OR_METIS:
            voice += 7;
            break;
        case PC_KOROMARU:
            voice += 8;
            break;
        }
    }
    return voice;
}
#pragma pop

/* Record to request for a charmed unit's action. */
// FUN_002da810
s32 btlEfficacyGetResultIndexOnCharm(BtlAction* action)
{
    if (gBtl->actionList.head != action)
    {
        return -1;
    }
    if (datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_CHARM) == 0)
    {
        return -1;
    }

    switch (action->target.commandId)
    {
        case BTL_COMMAND_ATTACK:
            if (btlTargetGetGenusMask(&action->target) == 1)
            {
                return 0x18f;
            }
            break;
        case BTL_COMMAND_SKILL:
            if (btlTargetGetGenusMask(&action->target) == 2 &&
                datCalcIsDiaOrMediaSkill(action->target.specificId) != 0)
            {
                return 0x190;
            }
            break;
        case BTL_COMMAND_WAIT_0B:
            if (datGetScenarioMode() == 0)
            {
                return 0x191;
            }
            break;
        default:
            break;
    }

    return -1;
}

/* Selector for event 31 (0x1f): sets gBtl->supportMessageSlotIndex (the support message window slot, 2..10; 6 is also the reset
 * default) for the nine command ids 0x1cf-0x1d7 and returns the command id itself as the record index. */
// FUN_002da930
u32 btlEfficacyGetResultIndexForNyxSceneCue(u32 first, u32 command, u32 third, u32 fourth)
{
    switch (command)
    {
        case BTL_NYX_CUE_BANK_2:
            gBtl->supportMessageSlotIndex = 2;
            break;
        case BTL_NYX_CUE_BANK_3:
            gBtl->supportMessageSlotIndex = 3;
            break;
        case BTL_NYX_CUE_BANK_4:
            gBtl->supportMessageSlotIndex = 4;
            break;
        case BTL_NYX_CUE_BANK_5:
            gBtl->supportMessageSlotIndex = 5;
            break;
        case BTL_NYX_CUE_BANK_7:
            gBtl->supportMessageSlotIndex = 7;
            break;
        case BTL_NYX_CUE_BANK_8:
            gBtl->supportMessageSlotIndex = 8;
            break;
        case BTL_NYX_CUE_BANK_9:
            gBtl->supportMessageSlotIndex = 9;
            break;
        case BTL_NYX_CUE_BANK_10:
            gBtl->supportMessageSlotIndex = 10;
            break;
        case BTL_NYX_CUE_BANK_6:
            gBtl->supportMessageSlotIndex = 6;
            break;
        default:
            break;
    }
    return command;
}

// FUN_002DAA20
s32 btlSoundRequestRecord(BtlAction* action, u16 eventId, s32 eventArgument, s32 eventArgument2, s32 flags)
{
    BtlEncountTable* effectInfo;
    BtlTargetEffectFn effect;
    s32 result;

    if ((gBtl->flags & BTL_FLAG_SOUND_BANK_READY) == 0)
    {
        return 1;
    }
    if (gBtl->soundRecordState != 0)
    {
        return 0;
    }
    if (datGetFlag(FLG_NAVI_DISABLED) != 0)
    {
        return 1;
    }
    if ((flags & 6) == 0 && (gBtl->soundRecordFlags & BTL_SOUNDRECORD_PLAYING) != 0)
    {
        return 1;
    }

    effectInfo = &gEncountTbl[gBtl->startInfo.enmUnits->encountId];
    if (eventId != 0x1f && (effectInfo->flags & BTLENCOUNT_FLAG_NO_SUPPORT_VOICE) != 0)
    {
        return 1;
    }
    if ((gBtl->soundRecordFlags & BTL_SOUNDRECORD_PLAYING) != 0)
    {
        if ((s32)gBtl->supportRecordSlots[0].eventIdOrEnemyCount == (s32)eventId)
        {
            return 1;
        }
        if ((s32)gBtl->supportRecordSlots[1].eventIdOrEnemyCount == (s32)eventId)
        {
            return 1;
        }
    }

    effect = gBtlSoundEventSelectors[eventId];
    if (effect == NULL)
    {
        return 1;
    }
    result = effect(action, eventArgument, eventArgument2, 0);
    if (result < 0)
    {
        return 1;
    }

    if ((effectInfo->flags & BTLENCOUNT_FLAG_1000) != 0 &&
        ((BtlPreloadEntry*)gBtl->soundBankCdvd->request.fileMemory)[(u16)result].skipInBossFight != 0)
    {
        return 1;
    }

    if (datGetScenarioMode() != 0)
    {
        switch (btlGetEncountId())
        {
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            {
                /* retail reads the pair as one halfword (lhu, sra 8, andi 0xffff) */
                u16 mode = ((BtlPreloadEntry*)gBtl->soundBankCdvd->request.fileMemory)[(u16)result].flags >> 8;

                if (mode != 0)
                {
                    return 1;
                }
            }
            break;
        default:
            break;
        }
    }

    if ((flags & 2) != 0)
    {
        btlSoundStopRecord();
        gBtl->supportRecordSlots[2].delayFrames = 2;
    }
    else
    {
        gBtl->supportRecordSlots[2].delayFrames = 0;
    }

    return btlSoundArmRecordRequest(eventId, result);
}

// FUN_002DAD00
void btlSoundUpdateRecordRequest(void)
{
    u8* stream;
    BtlPreloadEntry* entries;
    BmdHeader* record;
    s32 offset;
    u32 randomValue;
    u16 mode;
    mode = gBtl->soundRecordState;
    switch (mode) {
    case 0:
        break;
    case 1:
        if (gBtl->supportRecordSlots[2].delayFrames > 0) {
            gBtl->supportRecordSlots[2].delayFrames = gBtl->supportRecordSlots[2].delayFrames - 1;
            break;
        }
        gBtl->soundRecordState = 2;
    case 2:
        /* The loaded sound bank is a byte stream.  Its entry table sits at the
         * start and names each record's byte offset. */
        stream = gBtl->soundBankCdvd->request.fileMemory;
        entries = (BtlPreloadEntry*)stream;
        offset = entries[(u16)gBtl->supportRecordSlots[1].id].offset;
        record = (BmdHeader*)(stream + offset);
        fclMiscSetBmdSource(record);
        randomValue = datCalcRand((u32)itfMesRecordCount(record));
        fclMiscQueueRequest(gBtl->supportMessageSlotIndex, randomValue, 0, 0);
        gBtl->supportRecordSlots[0].id = gBtl->supportRecordSlots[1].id;
        gBtl->supportRecordSlots[0].eventIdOrEnemyCount = gBtl->supportRecordSlots[1].eventIdOrEnemyCount;
        gBtl->soundRecordFlags |= BTL_SOUNDRECORD_PLAYING;
        gBtl->soundRecordState = 0;
        break;
    default:
        break;
    }
    if (fclMiscGetRecordCount() == 0)
        gBtl->soundRecordFlags &= (u16)~1;
}

/* measured: btlActionUpdateTurnTimers nd 22 -> 0; keep the battle base staged before
 * indexing the extra-unit and expired-timer records. */
#pragma push
#pragma opt_propagation off
// FUN_002DAE30
void btlActionUpdateTurnTimers(u32 advance)
{
    BtlUnit* replacementUnit;
    u16 slotIndex;
    u16 extraIndex;
    u16 candidateCount;
    s32 queuedAction;

    queuedAction = 0;
    for (slotIndex = 0; slotIndex < 3 && queuedAction == 0; slotIndex++)
    {
        u16 timerMask = 1 << slotIndex;
        if ((gBtl->turnTimerMask & timerMask) != 0)
        {
            if (advance != 0)
            {
                BtlTimerSlot* timer = &gBtl->turnTimers[slotIndex];
                timer->elapsed++;
            }

            switch (timerMask)
            {
            case 1:
                /* Select an unused extra unit for the assist. */
                if (gBtl->reinforceUnit == NULL &&
                    btlOrderContainsAction2(gBtl->actionList.head) == 0)
                {
                    DatUnitPc* candidates[3];
                    candidateCount = 0;
                    for (extraIndex = 0; extraIndex < 3u; extraIndex++)
                    {
                        Battle* battle = gBtl;
                        BtlStartInfoExtraUnit* extra = &battle->startInfo.extraUnits[extraIndex];
                        DatUnitPc* candidate = (DatUnitPc*)extra->genus;
                        if (candidate != NULL && (candidate->battleParticipationFlags & DATUNITPC_PARTICIPATING) == 0 &&
                            datUnitIsGenusDefeated(&candidate->base) == 0)
                        {
                            extra = &gBtl->startInfo.extraUnits[extraIndex];
                            candidates[candidateCount] = (DatUnitPc*)extra->genus;
                            candidateCount++;
                        }
                    }
                    if (candidateCount == 0)
                    {
                        gBtl->turnTimerMask &= (u16)~1;
                    }
                    else
                    {
                        u16 id;
                        gBtl->reinforceUnit = candidates[datCalcRand(candidateCount)];
                        id = gBtl->reinforceUnit->base.unit->id;
                        btlSoundRequestRecord(NULL, BTLSOUND_EVENT_REINFORCE_PICK, id, 0, 4);
                    }
                }
                break;
            case 4:
            {
                u16 currentId = btlGetAnalyzeTargetUnitId();
                BtlUnit* currentUnit = btlUnitFindFromId(currentId);
                if (currentUnit == NULL ||
                    datCalcIsDead(currentUnit->datUnit, 0) != 0)
                {
                    /* The Analyze target is gone or dead: keep analysing the same enemy type (analyzeTargetCharId) if another live unit of it exists. */
                    replacementUnit = gBtl->unitLists[UNIT_GENUS_EC].head;
                    while (replacementUnit != NULL)
                    {
                        if ((replacementUnit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) != 0 &&
                            datCalcIsDead(replacementUnit->datUnit, 0) == 0 &&
                            replacementUnit->charId == gBtl->analyzeTargetCharId)
                        {
                            break;
                        }
                        replacementUnit = replacementUnit->next;
                    }
                    if (replacementUnit != NULL)
                    {
                        btlSetAnalyzeTargetUnitId(replacementUnit->id);
                    }
                    else
                    {
                        Battle* battle = gBtl;
                        BtlTimerSlot* timer = &battle->turnTimers[slotIndex];
                        timer->elapsed = timer->threshold;
                    }
                }
                break;
            }
            }

            {
                Battle* battle = gBtl;
                BtlTimerSlot* timer = &battle->turnTimers[slotIndex];
                if (timer->elapsed >= timer->threshold)
                {
                    switch (timerMask)
                    {
                    case 1:
                        if ((gBtl->reinforceQueued & 1) == 0 &&
                            btlOrderContainsAction2(gBtl->actionList.head) == 0)
                        {
                            DatUnitPc* selected;
                            if ((u16)btlActionGetReinforcementRosterState() != 0 || (selected = gBtl->reinforceUnit) == NULL)
                            {
                                gBtl->turnTimerMask &= (u16)~1;
                            }
                            else
                            {
                                DatUnit* data = selected->base.unit;
                                BtlAction* action = btlActionCreateWithUnit(0, data->id, data);
                                selected->battleParticipationFlags |= DATUNITPC_PARTICIPATING;
                                bpRootRebuildPartyPanels();
                                action->queuedState = BTLACTION_STATE_REINFORCE;
                                btlOrderAppendAction2(action);
                                gBtl->reinforceQueued |= 1;
                                queuedAction = 1;
                                btlActionArmTurnTimer(0);
                            }
                        }
                        break;
                    case 2:
                        if (btlOrderContainsAction2(gBtl->actionList.head) == 0)
                        {
                            gBtl->actionList.head->queuedState = BTLACTION_STATE_ASSIST;
                            btlOrderAppendAction2(gBtl->actionList.head);
                            queuedAction = 1;
                            gBtl->turnTimerMask &= (u16)~2;
                        }
                        break;
                    case 4:
                        if (btlOrderContainsAction2(gBtl->actionList.head) == 0)
                        {
                            gBtl->actionList.head->queuedState = BTLACTION_STATE_ANALYZE;
                            btlOrderAppendAction2(gBtl->actionList.head);
                            queuedAction = 1;
                            gBtl->turnTimerMask &= (u16)~4;
                        }
                        break;
                    default:
                        break;
                    }
                }
            }
        }
    }
}
#pragma pop

// FUN_002DB2A0
void btlActionArmTurnTimer(u16 slot)
{
    u16 threshold;

    u16 slotMask = 1u << slot;

    gBtl->turnTimerMask |= slotMask;
    switch (slot) {
    case 0:
        threshold = 2;
        threshold += (u16)datCalcRand(2);
        gBtl->turnTimers[slot].elapsed = 0;
        gBtl->turnTimers[slot].threshold = threshold;
        gBtl->reinforceUnit = NULL;
        break;
    case 1:
        threshold = 2;
        threshold += (u16)datCalcRand(1);
        gBtl->turnTimers[slot].elapsed = 0;
        gBtl->turnTimers[slot].threshold = threshold;
        break;
    case 2:
        if (datGetFlag(FLG_NAVI_FUUKA) != 0) {
            threshold = 2;
            threshold += (u16)datCalcRand(2);
        } else if (datGetFlag(FLG_NAVI_MITSURU) != 0) {
            threshold = 3;
            threshold += (u16)datCalcRand(2);
        }
        gBtl->turnTimers[slot].elapsed = 0;
        /* If neither flag is set, retail branches from 002db3c0 to 002db3e4 and
         * stores the uninitialized threshold from $s0 at 002db400. */
        gBtl->turnTimers[slot].threshold = threshold;
        break;
    }
}

// FUN_002db420
void btlActionDisarmTurnTimer(u32 slot)
{
    gBtl->turnTimerMask &= (u16)~(1u << (slot & 0xffff));
}

// FUN_002db450
u32 btlActionIsTurnTimerRunning(u32 slot)
{
    return ((u32)gBtl->turnTimerMask &
            (1u << (slot & 0xffff))) != 0;
}

/* measured: btlActionGetReinforcementRosterState nd 16 -> 0; scope the two scans and their reused slot index. */
#pragma push
#pragma opt_lifetimes on
// FUN_002DB480
u32 btlActionGetReinforcementRosterState(void)
{
    u16 slotIndex;
    u16 disabledCount;
    u16 activeCount;
    u16 missingCount;

    activeCount = 0;
    disabledCount = 0;
    missingCount = 0;

    for (slotIndex = 0; slotIndex < 3U; slotIndex++)
    {
        Battle* battle = gBtl;

        /* Retail forms the slot address base first, then reloads the battle after the call. */
        BtlStartInfoExtraUnit* extra = &battle->startInfo.extraUnits[slotIndex];

        if (extra->genus != NULL &&
            datUnitIsGenusDefeated(battle->startInfo.extraUnits[slotIndex].genus) == 0)
        {
            activeCount++;
            extra = &gBtl->startInfo.extraUnits[slotIndex];
            if ((((DatUnitPc*)extra->genus)->battleParticipationFlags & DATUNITPC_PARTICIPATING) != 0)
            {
                disabledCount++;
            }
            else
            {
                return 0;
            }
        }
    }
    if (activeCount != 0 && activeCount == disabledCount)
    {
        return 2;
    }

    for (slotIndex = 0; slotIndex < 4; slotIndex++)
    {
        s16 pcId = datGetPartyId(slotIndex);
        if (pcId != 0)
        {
            BtlUnit* unit = gBtl->unitLists[UNIT_GENUS_PC].head;
            while (unit != NULL)
            {
                if (unit->charId == pcId)
                {
                    break;
                }
                unit = unit->next;
            }
            if (unit == NULL)
            {
                DatUnit* datUnit = datGetUnit(pcId);
                missingCount++;
                if (datCalcIsDead(datUnit, 0) == 0)
                {
                    break;
                }
            }
        }
    }
    if (missingCount > 0 && slotIndex == 4)
    {
        return 3;
    }
    return 1;
}
#pragma pop

// FUN_002db650
void btlSetAnalyzeTargetUnitId(u32 first)
{
    BtlUnit* unit;
    gBtl->analyzeTargetUnitId = first;
    unit = btlUnitFindFromId((u16)first);
    gBtl->analyzeTargetCharId = unit->charId;
}

// FUN_002db690
u32 btlGetAnalyzeTargetUnitId(void)
{
    return gBtl->analyzeTargetUnitId;
}

// FUN_002db6a0
u32 btlSoundUpdateRecordRequestPacket(void* workData)
{
    BtlTargetActionWork* work = (BtlTargetActionWork*)workData;
    s32 result;
    if (work->requestHandled == 0)
    {
        work->requestHandled = btlSoundRequestRecord(work->action, work->eventId,
                                    work->argument, work->argument2,
                                    work->requestFlags);
    }
    result = work->requestHandled;
    if (result == 1 && (work->requestFlags & 1) != 0 &&
        ((gBtl->soundRecordFlags & BTL_SOUNDRECORD_PLAYING) != 0 ||
         gBtl->soundRecordState != 0))
    {
        result = 0;
    }
    return result;
}

// FUN_002DB740
BtlPacket* btlSoundCreateRecordRequestPacket(BtlAction* action, u16 eventId, u32 argument,
                        u32 extraArgument, u32 flags)
{
    BtlPacket* packet;
    BtlTargetActionWork* work;

    packet = btlPacketCreate(BTLSOUND_PACKET_REQUEST_RECORD, (s32)0x18);
    packet->updateFunc = btlSoundUpdateRecordRequestPacket;
    work = (BtlTargetActionWork*)packet->workData;
    work->action = action;
    work->eventId = eventId;
    work->argument = argument;
    work->argument2 = extraArgument;
    work->requestFlags = flags;
    work->requestHandled = 0;
    return packet;
}

// FUN_002DB7D0
u32 btlSoundUpdateDirectRecordPacket(void* data)
{
    BtlTargetSimpleWork* work = (BtlTargetSimpleWork*)data;
    btlSoundArmRecordRequest(work->eventId, work->recordIndex);
    return 1;
}

// FUN_002db800
BtlPacket* btlSoundCreateDirectRecordPacket(u16 command, u32 param)
{
    BtlPacket* packet = btlPacketCreate(BTLSOUND_PACKET_DIRECT_RECORD, 8);
    BtlTargetSimpleWork* work;

    packet->updateFunc = btlSoundUpdateDirectRecordPacket;
    work = (BtlTargetSimpleWork*)packet->workData;
    work->eventId = command;
    work->recordIndex = param;
    return packet;
}

// FUN_002DB860
u32 btlTargetUpdateStopSoundRecordPacket(void* work)
{
    btlSoundStopRecord();
    return 1;
}

// FUN_002db890
BtlPacket* btlTargetCreateEmptyPacket(void)
{
    BtlPacket* packet = btlPacketCreate(BTLTARGET_PACKET_EMPTY, 0);
    packet->updateFunc = btlTargetUpdateStopSoundRecordPacket;
    return packet;
}

// FUN_002db8d0
void btlEfficacyReset(void)
{
    s32 empty;

    memset(&gBtl->turnTimers, 0, 0x40);
    gBtl->soundBankCdvd = 0;
    empty = -1;
    gBtl->supportRecordSlots[0].id = empty;
    gBtl->supportRecordSlots[0].eventIdOrEnemyCount = empty;
    gBtl->supportRecordSlots[1].id = empty;
    gBtl->supportRecordSlots[1].eventIdOrEnemyCount = empty;
    gBtl->supportRecordSlots[2].id = empty;
    gBtl->supportRecordSlots[2].eventIdOrEnemyCount = empty;
    gBtl->soundRecordState = 0;
    gBtl->soundRecordFlags = 0;
    gBtl->supportMessageSlotIndex = 6;
    gBtl->supportRecordSlots[2].delayFrames = 0;
}

// FUN_002db960
void btlSoundUpdateRecords(void)
{
    btlSoundUpdateRecordRequest();
}

// FUN_002db980
void btlReleaseSoundBank(void)
{
    HCdvd* cdvd = gBtl->soundBankCdvd;
    if (cdvd != NULL)
    {
        H_Cdvd_Destroy(cdvd);
        gBtl->soundBankCdvd = NULL;
        gBtl->flags &= ~(u32)BTL_FLAG_SOUND_BANK_READY;
    }
    gBtl->soundRecordFlags &= (u16)~1;
    fclMiscSetDoneFlag();
}

// FUN_002DB9F0
u32 btlSoundArmRecordRequest(u16 first, u32 second)
{
    u32 result;
    Battle* btl = gBtl;
    if ((btl->soundRecordFlags & BTL_SOUNDRECORD_PLAYING) != 0)
    {
        if (btl->supportRecordSlots[0].id == second)
        {
            return 1;
        }
        if (btl->supportRecordSlots[1].id == second)
        {
            return 1;
        }
    }
    btl->supportRecordSlots[1].eventIdOrEnemyCount = first;
    btl = gBtl;
    btl->supportRecordSlots[1].id = second;
    result = 1;
    gBtl->soundRecordState = (u16)result;
    return result;
}

// FUN_002dba60
u32 btlSoundIsRecordPlaying(void)
{
    return (gBtl->soundRecordFlags & BTL_SOUNDRECORD_PLAYING) != 0;
}





// FUN_002dba80
void btlSoundStopRecord(void)
{
    fclMiscPruneAssistLists();
    fclMiscCancelActiveMessage();
    gBtl->soundRecordState = 0;
    gBtl->soundRecordFlags &= (u16)~1;
}

// FUN_002dbac0
void btlSoundCloseRecord(void)
{
    fclMiscPruneAssistLists();
    fclMiscCloseActiveHandle();
    gBtl->soundRecordState = 0;
    gBtl->soundRecordFlags &= (u16)~1;
}
#pragma opt_loop_invariants reset
