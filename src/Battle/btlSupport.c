#include "Battle/btlSupport.h"
#include "rw/std/stdlib.h"
#include "Battle/btlSkillData.h"
#include "Battle/btlPacketCreators.h"
#include "include_asm.h"
#include "temporary.h"

#include "Kosaka/k_assert.h"
#include "Battle/btlSound.h"
#include "Battle/battle.h"
#include "Battle/btlAction.h"
#include "Battle/btlVoice.h"
#include "Battle/btlUnit.h"
#include "Graphics/Model/mdlManager.h"
#include "Battle/btlPacket.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datCalc.h"
#include "h_snd.h"
#include "h_cdvd.h"
#include "temporary.h"
#include "Graphics/Effect/effMisc.h"
#include "GameIds/elementIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/skillIds.h"
#include "GameIds/charIds.h"
#include "pcId.h"
#include "GameIds/btlCommandIds.h"
#include "GameIds/encountIds.h"
#include "g_flags.h"
#include "GameIds/personaIds.h"
#include "hsndIds.h"
#include "h_cdvdFiles.h"
#include "Graphics/Model/mdlCueTypes.h"
#include "Battle/btlEfficacy.h"




/* Recovered battle-misc support prelude */
typedef int (*code)(...);
u32 btlVoiceSelectEnemiesLeft(BtlAction* action, int unused2, int unused3);
u32 btlVoiceUpdateLoadPacket(void* workData);

/* Unlock flag id per voice line (-1 when always available). */
extern code gBtlVoiceSelectors[];

extern s32 gBtlCharEventFlagIds[];
extern s32 gBtlVoiceFirstAfsLoaded;

typedef struct BtlSoundSlotWork
{
    u16 slot;
    u16 soundId;
    u16 param;
} BtlSoundSlotWork;
/* The payload of the cue packets (0x901): retail reads it as halfwords of both signs (lhu in btlSoundStopChannel 002dd180, lh in
 * btlSoundPlayCue 002dd1b0), so the fields are u16 and the play side casts to s16. */
typedef struct BtlSoundCueWork
{
    u16 channel;
    u16 cue;
    u16 variant;
} BtlSoundCueWork;
typedef struct BtlSoundStreamWork
{
    u16 channel;       /* 0x00 */
    u16 pad;           /* 0x02 */
    const char* name;  /* 0x04. Points at nameBuffer */
    char nameBuffer[1]; /* 0x08. Stream name, allocated with the work */
} BtlSoundStreamWork;
typedef struct BtlSoundUnitCueWork
{
    BtlUnit* unit;     /* 0x00 */
    u16 arg0;          /* 0x04 */
    u16 arg1;          /* 0x06 */
    u16 arg2;          /* 0x08 */
} BtlSoundUnitCueWork;
typedef struct BtlSoundWaitWork
{
    KwlnTask* streamTask; /* 0x00 */
    u32 state;            /* 0x04 */
} BtlSoundWaitWork;
typedef struct BtlSoundThreeCueWork
{
    u16 channel;
    u16 pad;
    void* streamData;
    u32 parameter;
} BtlSoundThreeCueWork;
typedef struct BtlSoundThreeCueWorkView
{
    s16 channel;
    void* streamData;
    s16 parameter;
} BtlSoundThreeCueWorkView;
#include "Battle/btlTarget.h"
#include "rw/rtquat.h"
#include "Script/scrScriptProcess.h"
#include "Script/scr.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Battle/btlVoice.h"
#include "Battle/btlBoss.h"
#include "Main/Battle/Data/datPersona.h"
#include "Kosaka/k_assert.h"
#include "libm.h"
#include "Event/Fcl/fclMiscTypes.h"
extern const char* gBtlSupportVoiceBankFiles[];
typedef s32 (*BtlTargetEffectFn)(BtlAction*, s32, s32, s32);
typedef u8 undefined1;
typedef u8 byte;
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;
typedef u8 bool;
#define false 0
typedef struct BtlTargetCdWork
{
    u8 pad_0000[4];
    u16 resource;
    u16 state;
} BtlTargetCdWork;
#include "Battle/btlFormation.h"
#include "Battle/btlFade.h"
typedef u8 undefined1;
typedef u8 bool;
typedef u16 undefined2;
typedef u32 undefined4;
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
  s32 sentinel;
  u8 random;
  u8 padding15[3];
  u32 argument3;
  u32 argument4;
  u8 padding20[0x34];
  u16 count;
  u16 padding56;
  u32 items;
} BtlFormationWork;
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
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
extern void effMiscEulerToQuatVU(f32 angleX, f32 angleY, f32 angleZ);
typedef u32 (*FormationPredicate)(int unit,u32 selector);
typedef struct FormationLoadWork {
  BtlFormationState* state;
  u32 request;
  u32 source;
  u16 flags;
  u16 padding;
} FormationLoadWork;


/* Candidate formations of the shuffled encounter picker, one row per party member. */
typedef struct BtlEncounterChoice
{
    u16 early[3];   /* 0x00. Picked by 'earlyCount' while a weakness is shown */
    u8 earlyCount;  /* 0x06 */
    u16 earlyFixed; /* 0x08. Used instead of the draw during the 0x1a1 encounter */
    u16 late[3];    /* 0x0a. Picked by 'lateCount' otherwise */
    u8 lateCount;   /* 0x10 */
} BtlEncounterChoice;

typedef struct BtlEncounterChoiceTable
{
    BtlEncounterChoice rows[10]; /* 0x00 */
    u16 fallback[3];             /* 0xb4 */
    u8 fallbackCount;            /* 0xba */
    u16 fallbackFixed;           /* 0xbc */
} BtlEncounterChoiceTable;

// Provisional name: the line ids are in the voice-archive id space and not decoded to text: ids 179 to 202 are the support-request and cancel lines of BSV401, not analysis lines, and btlVoiceSelectAnalyzeLine also returns 0x209 and 0x3d4 (above the 517 BVP records), so the table meaning rests on the selection code whose own name is provisional
extern BtlEncounterChoiceTable gBtlAnalyzeLinesMitsuru;
// Provisional name: ids 246 to 273 decode (as BVP indices) to 'enemies left' lines of BSV402, so they are not BVP record indices, and the quoted example 'Huh!? You want to cancel Oracle?' is record 179, a support-cancel line and not an analysis line
extern BtlEncounterChoiceTable gBtlAnalyzeLinesFuuka;

/* The encounter rows are read in place (table->rows[i]...), so the compiler forms each row address again after
 * every branch as retail does. */
#pragma push
#pragma opt_loop_invariants on /* measured: btlVoiceSelectAnalyzeLine nd 41 -> 0 (the table address stays hoisted out of the two scans) */
/* Pick the analysis line about an enemy: its weaknesses first, then what it nullifies/repels/absorbs. */
// FUN_002dbb00
u32 btlVoiceSelectAnalyzeLine(BtlUnit* unit)
{
    u16 pool;
    s16 i;
    BtlEncounterChoiceTable* table;
    s16 j;
    u16 candidates[10];
    u16 count;
    u16 matched;

    if (datGetScenarioMode() != 0)
    {
        switch (btlGetEncountId())
        {
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            return -1;
        }
    }
    K_ASSERT(unit->charId < 0x150, 0x96f);
    if ((gBtlEnemyDataTable[unit->charId].analyzeFlags & 0x20) != 0)
    {
        return -1;
    }
    if (datGetFlag(FLG_NAVI_MITSURU) != 0)
    {
        table = &gBtlAnalyzeLinesMitsuru;
    }
    else
    {
        table = &gBtlAnalyzeLinesFuuka;
    }
    matched = 0;
    count = 0;
    for (i = 0; i < 10; i++)
    {
        if (table->rows[i].earlyCount != 0 && (datCalcGetUnitAffinity(unit->datUnit, i) & AFFINITY_WEAK) != 0)
        {
            switch (gBtl->startInfo.enmUnits->encountId)
            {
            case BTLENCOUNT_EMPRESS_EMPEROR:
                candidates[count] = table->rows[i].earlyFixed;
                break;
            default:
                candidates[count] = table->rows[i].early[datCalcRand(table->rows[i].earlyCount)];
                break;
            }
            count++;
            matched++;
        }
    }
    if (count > 0)
    {
        if (matched > 1)
        {
            return (datGetFlag(FLG_NAVI_MITSURU) != 0) ? 0x209 : 0x3d4;
        }
        return candidates[datCalcRand(count)];
    }
    pool = 0;
    for (j = 0; j < 10; j++)
    {
        if (table->rows[j].lateCount != 0 && (datCalcGetUnitAffinity(unit->datUnit, j) & (AFFINITY_NULL | AFFINITY_REPEL | AFFINITY_ABSORB)) != 0)
        {
            candidates[pool] = table->rows[j].late[datCalcRand(table->rows[j].lateCount)];
            pool++;
        }
    }
    if (pool > 0)
    {
        return candidates[datCalcRand(pool)];
    }
    switch (gBtl->startInfo.enmUnits->encountId)
    {
    case BTLENCOUNT_EMPRESS_EMPEROR:
        return table->fallbackFixed;
    default:
        return table->fallback[datCalcRand(table->fallbackCount)];
    }
}
#pragma pop

// FUN_002DBEB0
u32 btlSoundUpdateBankLoadPacket(void* work2)
{
    BtlTargetCdWork* work = (BtlTargetCdWork*)work2;
    switch (work->state)
    {
    case 0:
        gBtl->soundBank = (work->resource == 0) ? 4 : 6;
    case 1:
        gBtl->soundBankCdvd = H_Cdvd_Request(gBtlSupportVoiceBankFiles[work->resource], 0);
        work->state = 2;
        break;
    case BTL_TARGET_CD_WAIT_FILE:
        if (H_Cdvd_IsFileLoaded(gBtl->soundBankCdvd) == 0)
            break;
    case BTL_TARGET_CD_MARK_BANK:
        fclMiscOrStateFlags((1u << gBtl->soundBank) | 1);
        work->state = 4;
    case BTL_TARGET_CD_READY:
        gBtl->flags |= BTL_FLAG_SOUND_BANK_READY;
        return 1;
    }
    return 0;
}

// FUN_002dbfe0
BtlPacket* btlSoundCreateBankLoadPacket(u16 resource)
{
    BtlPacket* packet = btlPacketCreate(BTLSOUND_PACKET_BANKLOAD, 8);
    BtlTargetCdWork* work;
    packet->flags &= (u8)~BTLPACKET_FLAG_AUTO_DESTROY;
    packet->updateFunc = btlSoundUpdateBankLoadPacket;
    work = (BtlTargetCdWork*)packet->workData;
    work->resource = (datGetScenarioMode() != 0) ? 2 : resource;
    work->state = 0;
    return packet;
}

// FUN_002dc070
u32 btlActionRollEntersBadState(BtlAction* action)
{
    DatUnit* datUnit = action->unit->datUnit;
    u16 chance;
    // DOWN bypasses the roll. Of the other qualifying statuses, only FEAR halves the chance.
    if (datCalcChkBadStatus(datUnit, UNIT_BADSTATUS_DOWN) != 0)
    {
        return 1;
    }
    if (datCalcChkBadStatus(datUnit,
                            (UNIT_BADSTATUS_CHARM | UNIT_BADSTATUS_DISTRESS | UNIT_BADSTATUS_DIZZY |
                             UNIT_BADSTATUS_FEAR | UNIT_BADSTATUS_RAGE | UNIT_BADSTATUS_FREEZE |
                             UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_ORGIA | UNIT_BADSTATUS_OVERHEAT |
                             UNIT_BADSTATUS_DOWN)) == 0)
    {
        return 0;
    }
    chance = 100;
    switch (datCalcGetBadStatusNoDown(datUnit))
    {
    case UNIT_BADSTATUS_FEAR:
        chance = 50;
        break;
    default:
        break;
    }
    return datCalcRand(DATCALC_RAND_PERCENT) < chance;
}
/* The following packet producers share the battle sound channel table at
 * Battle+0xa90.  Keep the work layouts byte-oriented: these packets are
 * allocated by the retail scheduler and are not C structs elsewhere. */





// FUN_002dc130
u32 btlActionIsPoisoned(BtlAction* action)
{
    DatUnit* datUnit = action->unit->datUnit;
    if ((action->flags & BTLACTION_FLAG_INTERRUPT) != 0)
    {
        return 0;
    }
    return datCalcChkBadStatus(datUnit, UNIT_BADSTATUS_POISON) != 0;
}

#include "Main/Battle/Data/datScript.h"

#pragma push
#pragma opt_loop_invariants on /* measured: btlActionRollBadStatusCures nd 2 -> 0 (operand order of the action + index address) */
/* Roll which bad statuses wear off this turn; returns their mask. */
// FUN_002dc180
u32 btlActionRollBadStatusCures(BtlAction* action)
{
    BtlUnit* unit = action->unit;
    u32 badStatus = datCalcGetBadStatus(unit->datUnit);
    u32 result = 0;
    u32 i;

    for (i = 0; i < 0x18; i++)
    {
        u32 bit = 1 << i;
        s32 chance;
        s32 turns;
        s32 graceTurn;
        s32 skillsApply;

        if ((badStatus & bit) == 0)
        {
            continue;
        }
        switch (bit)
        {
        case UNIT_BADSTATUS_CHARM:
            chance = datScriptRunFormula(DATFORMULA_RECOVER_CHARM, unit->datUnit, unit->datUnit, 0, UNIT_BADSTATUS_CHARM);
            turns = 4;
            graceTurn = 1;
            skillsApply = 1;
            break;
        case UNIT_BADSTATUS_DISTRESS:
            chance = datScriptRunFormula(DATFORMULA_RECOVER_DISTRESS, unit->datUnit, unit->datUnit, 0, UNIT_BADSTATUS_DISTRESS);
            turns = 3;
            graceTurn = 1;
            skillsApply = 1;
            break;
        case UNIT_BADSTATUS_DIZZY:
            chance = datScriptRunFormula(DATFORMULA_RECOVER_DIZZY, unit->datUnit, unit->datUnit, 0, UNIT_BADSTATUS_DIZZY);
            turns = 3;
            graceTurn = 1;
            skillsApply = 1;
            break;
        case UNIT_BADSTATUS_FEAR:
            chance = datScriptRunFormula(DATFORMULA_RECOVER_FEAR, unit->datUnit, unit->datUnit, 0, UNIT_BADSTATUS_FEAR);
            turns = 3;
            graceTurn = 1;
            skillsApply = 1;
            break;
        case UNIT_BADSTATUS_RAGE:
            if (action->oneMoreCount == 0 && action->rageTurnsLeft == 0)
            {
                chance = datScriptRunFormula(DATFORMULA_RECOVER_RAGE, unit->datUnit, unit->datUnit, 0, UNIT_BADSTATUS_RAGE);
                turns = 4;
                graceTurn = 1;
                skillsApply = 1;
            }
            else
            {
                chance = 0;
                turns = 0;
                graceTurn = 1;
                skillsApply = 0;
            }
            break;
        case UNIT_BADSTATUS_FREEZE:
            chance = datScriptRunFormula(DATFORMULA_RECOVER_FREEZE, unit->datUnit, unit->datUnit, 0, UNIT_BADSTATUS_FREEZE);
            turns = 2;
            graceTurn = 0;
            skillsApply = 1;
            break;
        case UNIT_BADSTATUS_SHOCK:
            chance = datScriptRunFormula(DATFORMULA_RECOVER_SHOCK, unit->datUnit, unit->datUnit, 0, UNIT_BADSTATUS_SHOCK);
            turns = 2;
            graceTurn = 0;
            skillsApply = 1;
            break;
        case UNIT_BADSTATUS_OVERHEAT:
            chance = 0;
            turns = 3;
            graceTurn = 1;
            skillsApply = 0;
            break;
        case UNIT_BADSTATUS_ORGIA:
            chance = 0;
            turns = (datGetScenarioMode() != 0) ? 5 : 4;
            graceTurn = 1;
            skillsApply = 0;
            break;
        default:
            chance = 0;
            turns = 0;
            graceTurn = 1;
            skillsApply = 0;
            break;
        }
        if (skillsApply == 1 && turns != 0)
        {
            if (datCalcHasSkill(unit->datUnit, SKILL_FAST_HEAL) != 0)
            {
                turns >>= 1;
                if (turns <= 0)
                {
                    turns = 1;
                }
            }
            if (datCalcHasSkill(unit->datUnit, SKILL_INSTA_HEAL) != 0)
            {
                turns = 1;
            }
        }
        if (graceTurn != 1 || action->badStatusTurns[i] > 1)
        {
            if (action->badStatusTurns[i] >= turns && turns != 0)
            {
                result |= bit;
            }
            else if ((s32)datCalcRand(DATCALC_RAND_PERCENT) < chance)
            {
                result |= bit;
            }
        }
    }
    return result;
}
#pragma pop

#pragma opt_loop_invariants on
// FUN_002dc550
void btlSupportClearBadStatusTurns(BtlAction* action, u32 flags)
{
    if (flags != 0)
    {
        u32 badStatus = datCalcGetBadStatus(action->unit->datUnit);
        u32 i;
        u32 bit;
        i = 0;
        bit = 1;
        for (; i < 0x18; i++)
        {
            u32 mask = bit << i;
            if ((flags & mask) != 0 && (badStatus & mask) == 0)
            {
                action->badStatusTurns[i] = 0;
            }
        }
    }
}

#pragma opt_loop_invariants off

/* Removing this loses btlSupportBumpBadStatusTurns (MATCH nd0 -> MISMATCH nd14) - measured W161. */
#pragma opt_loop_invariants on
// FUN_002dc5e0
void btlSupportBumpBadStatusTurns(BtlAction* action)
{
    u32 badStatus = datCalcGetBadStatus(action->unit->datUnit);
    u32 i;
    u32 bit;
    i = 0;
    bit = 1;
    for (; i < 0x18; i++)
    {
        if ((badStatus & (bit << i)) != 0)
        {
            u8* counter = &action->badStatusTurns[i];
            if (*counter < 0xff)
            {
                (*counter)++;
            }
        }
    }
}

#pragma opt_loop_invariants off

/* HP lost to the poison tick of the action's unit (negative). */
// FUN_002dc670
s32 btlActionGetPoisonDamage(BtlAction* action)
{
    DatUnit* datUnit = action->unit->datUnit;
    s32 result = 0;

    switch (datCalcGetBadStatusNoDown(datUnit))
    {
    case UNIT_BADSTATUS_POISON:
        {
            u16 maxHp = datCalcGetMaxHp(datUnit);

            if ((datUnit->flags & UNIT_FLAG_ENEMY) == 0)
            {
                result = (s16)(-((s32)maxHp * 100) / 500);
            }
            else
            {
                u16 tableFlags = gBtlEnemyDataTable[datUnit->id].flags;
                if ((tableFlags & BTLENEMY_FLAG_POISON_50) != 0)
                {
                    result = -0x32;
                }
                else if ((tableFlags & BTLENEMY_FLAG_POISON_100) != 0)
                {
                    result = -100;
                }
                else if ((tableFlags & BTLENEMY_FLAG_POISON_150) != 0)
                {
                    result = -0x96;
                }
                else if ((tableFlags & BTLENEMY_FLAG_POISON_200) != 0)
                {
                    result = -0xc8;
                }
                else
                {
                    result = (s16)(-((s32)maxHp * 100) / 0x14d);
                }

                if ((s16)result > 999)
                {
                    result = 999;
                }
            }
            break;
        }
    }

    if (datCalcIsDead(datUnit, (s16)result) != 0)
    {
        u16 hp = datCalcGetHp(datUnit);
        return (s16)(-((s32)hp - 1));
    }
    return result;

}

/* Cast message shown for the command a bad status forced the unit into. */
// FUN_002dc830
s32 btlActionGetBadStatusCommandMessageId(BtlAction* action)
{
    BtlUnit* unit;
    s32 result;
    u32 status;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
    {
        return -1;
    }

    unit = action->unit;
    result = -1;
    status = datCalcGetBadStatusNoDown(unit->datUnit);

    switch (status)
    {
    case UNIT_BADSTATUS_CHARM:
        switch (action->target.commandId)
        {
        case BTL_COMMAND_ATTACK:
            result = 6;
            break;
        default:
            result = 8;
            break;
        }
        break;
    case UNIT_BADSTATUS_DISTRESS:
        break;
    case UNIT_BADSTATUS_DIZZY:
        break;
    case UNIT_BADSTATUS_FEAR:
        switch (action->target.commandId)
        {
        case BTL_COMMAND_ESCAPE:
        case BTL_COMMAND_ESCAPE_0C:
            result = 0xe;
            break;
        case BTL_COMMAND_WAIT:
        case BTL_COMMAND_WAIT_08:
        case BTL_COMMAND_WAIT_0B:
            result = 0x10;
            break;
        }
        break;
    case UNIT_BADSTATUS_RAGE:
        if (action->oneMoreCount == 0 && action->rageTurnsLeft == 0)
            result = 0x12;
        break;
    case UNIT_BADSTATUS_FREEZE:
        switch (action->target.commandId)
        {
        case BTL_COMMAND_WAIT_0B:
            result = 10;
            break;
        }
        break;
    case UNIT_BADSTATUS_SHOCK:
        switch (action->target.commandId)
        {
        case BTL_COMMAND_WAIT_0B:
            result = 0xc;
            break;
        }
        break;
    case UNIT_BADSTATUS_POISON:
        break;
    case UNIT_BADSTATUS_OVERHEAT:
        switch (action->target.commandId)
        {
        case BTL_COMMAND_WAIT:
        case BTL_COMMAND_WAIT_08:
        case BTL_COMMAND_WAIT_0B:
            result = 0x14;
            break;
        }
        break;
    }

    if (result < 0)
    {
        return -1;
    }
    if (unit->genus == UNIT_GENUS_PC)
    {
        return result;
    }
    result++;
    return result;
}

/* Cast message id shown when the unit's bad status wears off (by status). */
// FUN_002dca60
s32 btlActionGetBadStatusCureMessageId(BtlAction* action)
{
    BtlUnit* unit;
    s32 result;

    if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
    {
        return -1;
    }

    unit = action->unit;
    result = -1;
    switch (datCalcGetBadStatusNoDown(unit->datUnit))
    {
        case UNIT_BADSTATUS_CHARM: result = 0x28; break;
        case UNIT_BADSTATUS_DISTRESS: result = 0x2a; break;
        case UNIT_BADSTATUS_DIZZY: result = 0x2c; break;
        case UNIT_BADSTATUS_FEAR: result = 0x2e; break;
        case UNIT_BADSTATUS_RAGE: result = 0x30; break;
        case UNIT_BADSTATUS_FREEZE: result = 0x32; break;
        case UNIT_BADSTATUS_SHOCK: result = 0x34; break;
        case UNIT_BADSTATUS_ORGIA: result = 0x36; break;
        case UNIT_BADSTATUS_OVERHEAT: result = 0x38; break;
        default: break;
    }

    if (result < 0)
    {
        return -1;
    }
    if (unit->genus == UNIT_GENUS_PC)
    {
        return result;
    }
    result++;
    return result;
}

#pragma opt_loop_invariants on
// FUN_002dcbc0
void btlSoundReset(void)
{
    u16 i;
    s32 empty;
    u8 state;

    gBtl->sound.nextHitCueSlot = 5;
    empty = -1;
    gBtl->sound.age = empty;
    i = 0;
    state = 3;
    for (; i < 0x10; i++)
    {
        gBtl->sound.slot[i].soundId = empty;
        gBtl->sound.slot[i].param = empty;
        gBtl->sound.slot[i].age = state;
    }
}

#pragma opt_loop_invariants off

/* Removing this loses btlSoundUpdate (MATCH nd0 -> MISMATCH nd72) - measured W161. */
#pragma opt_loop_invariants on
#pragma push
/* measured: btlSoundUpdate nd 8 -> 0 with the loop-body copy of gBtl as a local and opt_propagation off (the P4 twin btlSoundAdvanceSlotQueue keeps `battle` too) */
#pragma opt_propagation off
/* Per flip: age the battle sound requests. */
// FUN_002dcc40
void btlSoundUpdate(void)
{
    s8* counter;
    u16 i;
    Battle* battle;

    counter = &gBtl->sound.age;
    if (*counter >= 0)
    {
        (*counter)++;
        if (*counter >= 3)
        {
            gBtl->sound.age = -1;
        }
    }
    for (i = 0; i < 0x10; i++)
    {
        battle = gBtl;
        counter = &battle->sound.slot[i].age;
        if (*counter >= 0)
        {
            (*counter)++;
            if (*counter >= 3)
            {
                gBtl->sound.slot[i].soundId = -1;
                gBtl->sound.slot[i].param = -1;
                gBtl->sound.slot[i].age = -1;
            }
        }
    }
}
#pragma pop
#pragma opt_loop_invariants reset

// Provisional name: What the hook released before it became empty is unknown; name states only position and empty body
// FUN_002dcd20
void btlSupportTeardownNoop(void)
{
}

/* Start the battle BGM for the encounter's music id (full moon, Strega, boss, Nyx ...), a default per scenario
 * otherwise; only when Battle flag 0x40 is set. */
// FUN_002dcd30
void btlSoundPlayBgm(void)
{
    BtlEncountTable* encount;

    if (gBtl->flags & BTL_FLAG_UNK40)
    {
        encount = &gEncountTbl[gBtl->startInfo.enmUnits->encountId];

        switch (encount->bgm)
        {
            case BTLENCOUNT_BGM_FULLMOON:     H_Snd_PlayBgm(HSND_BGM_MASTER_OF_SHADOW, 1);    break;
            case BTLENCOUNT_BGM_STREGA:       H_Snd_PlayBgm(HSND_BGM_UNAVOIDABLE_BATTLE, 1);  break;
            case BTLENCOUNT_BGM_TARTARUSBOSS: H_Snd_PlayBgm(HSND_BGM_MASTER_OF_TARTARUS, 1);  break;
            case BTLENCOUNT_BGM_NYX:          H_Snd_PlayBgm(HSND_BGM_BURN_MY_DREAD_LAST, 1);  break;
            case BTLENCOUNT_BGM_NYXAVATAR:    H_Snd_PlayBgm(HSND_BGM_BATTLE_HYMN_OF_SOUL, 1); break;
            case BTLENCOUNT_BGM_SEES:         H_Snd_PlayBgm(HSND_BGM_HEARTFUL_CRY, 1);        break;
            case BTLENCOUNT_BGM_EREBUS:       H_Snd_PlayBgm(HSND_BGM_DARKNESS, 1);            break;

            default:
                if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
                {
                    H_Snd_PlayBgm(HSND_BGM_MASS_DESTRUCTION, 1);
                }
                else
                {
                    H_Snd_PlayBgm(HSND_BGM_MASS_DESTRUCTION_FES, 1);
                }
        }
    }
}

// FUN_002dce90
void btlSoundStopBgmIfEnabled(void)
{
    if ((gBtl->flags & BTL_FLAG_UNK40) != 0)
    {
        H_Snd_StopBgm();
    }
}

// FUN_002dced0
void btlSoundStopBgmFade(u16 fadeDuration)
{
    if ((gBtl->flags & BTL_FLAG_UNK40) != 0)
    {
        H_Snd_StopBgmFade(fadeDuration);
    }
}

// FUN_002dcf10
void btlSoundStopBattleBgm(void)
{
    if ((gBtl->flags & BTL_FLAG_UNK40) != 0)
    {
        H_Snd_StopChannelNow(HSND_CHANNEL_VOICE, 0);
        H_Snd_StopChannelNow(3, 0);
        H_Snd_StopChannelNow(4, 0);
        H_Snd_StopBgm();
    }
}

// FUN_002dcf80
void btlSoundFadeOutChannel(s16 channel, s32 fadeFrames)
{
    H_Snd_StopChannelFade(channel, 0, (u16)fadeFrames);
}

// FUN_002dcfb0
void btlSoundInitChannelCuePacket(void* workData)
{
    BtlSoundSlotWork* work = workData;
    if (gBtl->sound.slot[work->slot].soundId != work->soundId ||
        gBtl->sound.slot[work->slot].param != work->param)
    {
        H_Snd_StopSeCue(HSND_BANK_BATTLE_SE, (s16)work->slot);
    }
}

// FUN_002dd020
u32 btlSoundUpdateChannelCuePacket(void* workData)
{
    BtlSoundSlotWork* work = workData;
    u16 channel;
    u16 expectedCue;

    expectedCue = work->soundId;
    channel = work->slot;
    if (gBtl->sound.slot[channel].soundId != expectedCue ||
        gBtl->sound.slot[channel].param != work->param)
    {
        sdkSndStartStream(HSND_BANK_BATTLE_SE, (s16)channel, (s16)expectedCue, (s16)work->param);
        gBtl->sound.slot[work->slot].soundId = work->soundId;
        gBtl->sound.slot[work->slot].param = work->param;
        gBtl->sound.slot[work->slot].age = 0;
    }
    return 1;
}

/* Bank 1 cues (bank, slot, set, sequence): btlAction.c requests (1, 12, 2, 7) for absorb and (1, 13, 2, 6)
 * for repel. Init stops the slot only if the recorded (soundId, param) pair differs. Update starts it only
 * on a difference, then records the pair with age 0 (expires after three updates). */
// FUN_002dd100
BtlPacket* btlSoundCreateChannelCuePacket(u16 channel, u16 cue, u16 variant)
{
    BtlPacket* packet = btlPacketCreate(BTLSOUND_PACKET_CHANNELCUE, 6);
    BtlSoundSlotWork* work;

    packet->initFunc = btlSoundInitChannelCuePacket;
    packet->updateFunc = btlSoundUpdateChannelCuePacket;
    work = (BtlSoundSlotWork*)packet->workData;
    work->slot = channel;
    work->soundId = cue;
    work->param = variant;
    return packet;
}

// FUN_002dd180
void btlSoundStopChannel(void* workData)
{
    BtlSoundCueWork* work = workData;
    H_Snd_StopSeCue(HSND_BANK_COMMON_SE, (s16)work->channel);
}
// FUN_002dd1b0
u32 btlSoundPlayCue(void* workData)
{
    BtlSoundCueWork* work = workData;
    sdkSndStartStream(HSND_BANK_COMMON_SE, (s16)work->channel, (s16)work->cue, (s16)work->variant);
    return 1;
}

// FUN_002dd1f0
BtlPacket* btlSoundCreateCuePacket(u16 channel, u16 cue, u16 variant)
{
    BtlPacket* packet = btlPacketCreate(BTLSOUND_PACKET_CUE, 6);
    BtlSoundCueWork* work;

    packet->initFunc = btlSoundStopChannel;
    packet->updateFunc = btlSoundPlayCue;
    work = (BtlSoundCueWork*)packet->workData;
    work->channel = channel;
    work->cue = cue;
    work->variant = variant;
    return packet;
}

// FUN_002dd270
void btlSoundInitSkillSEPacket(void* work)
{
    BtlSoundPacketSkillSE* packet;
    char buffer[128];

    packet = (BtlSoundPacketSkillSE*)work;

    if (!(packet->flags & BTLSOUND_SKILLSE_DEFER_REQUEST))
    {
        sprintf(buffer, "%s%03X.se", "skill/", packet->skillId);
        packet->cdvd = H_Cdvd_Request(buffer, HCDVD_FILENORMAL);
    }
    else
    {
        packet->cdvd = NULL;
    }

    packet->state = 1;
    packet->timer = 0;
}

/* Update of the skill sound-effect packet: loads skill/<id>.se, then registers its sound files on the effect channels. */
// FUN_002dd2f0
u32 btlSoundUpdateSkillSEPacket(void* work)
{
    BtlSoundPacketSkillSE* packet = (BtlSoundPacketSkillSE*)work;
    char buffer[128];
    void* hdData;
    void* bdData;
    void* sqData;
    u32 hdSize;
    u32 bdSize;
    u32 sqSize;
    s32 i;

    if (packet->cdvd == NULL)
    {
        sprintf(buffer, "%s%03X.se", "skill/", packet->skillId);
        packet->cdvd = H_Cdvd_Request(buffer, HCDVD_FILENORMAL);
    }

    switch (packet->state)
    {
    /* Stop bank 2 cue slots 4..9. H_Snd_LoadBankFromMemory borrows the HD/BD/SQ entries of skill/NNN.se,
     * so keep the archive request alive until slot 2 is ready. Only the pass starting the bank load
     * increments the timer; the early returns skip it. */
    case 1:
        if (!H_Cdvd_IsFileLoaded(packet->cdvd))
        {
            return 0;
        }

        H_Snd_StopSeCue(HSND_BANK_DYNAMIC, 4);
        for (i = 5; i <= 9; i++)
        {
            H_Snd_StopSeCue(HSND_BANK_DYNAMIC, (s16)i);
        }

        hdData = H_Cdvd_ArchiveGetFile(packet->cdvd, HSND_BANK_FILE_HD, &hdSize);
        bdData = H_Cdvd_ArchiveGetFile(packet->cdvd, HSND_BANK_FILE_BD, &bdSize);
        sqData = H_Cdvd_ArchiveGetFile(packet->cdvd, HSND_BANK_FILE_SQ, &sqSize);
        H_Snd_LoadBankFromMemory(HSND_BANK_DYNAMIC, hdData, hdSize, bdData, bdSize, sqData, sqSize);
        packet->state = 2;
        break;
    case 2:
        if (!H_Snd_IsBankSlotReady(HSND_BANK_DYNAMIC))
        {
            return 0;
        }

        H_Cdvd_Destroy(packet->cdvd);
        return 1;
    }

    packet->timer++;
    return 0;
}

// FUN_002dd4a0
BtlPacket* btlSoundCreateSkillSEPacket(u16 skillId, u16 flags)
{
    BtlPacket* packet;
    BtlSoundPacketSkillSE* work;

    packet = btlPacketCreate(BTLSOUND_PACKET_SKILLSE, sizeof(BtlSoundPacketSkillSE));
    packet->flags &= ~(1 << 0);
    packet->initFunc = btlSoundInitSkillSEPacket;
    packet->updateFunc = btlSoundUpdateSkillSEPacket;
    work = (BtlSoundPacketSkillSE*)packet->workData;
    work->skillId = skillId;
    work->flags = flags;
    return packet;
}

/* Recovered battle-misc harvest: 0x002DD8E0-0x002E2A60 */
/* sdkSndStartStream(bank, cueSlot, setNumber, sequenceNumber). State 0 (cast): (2, 4, 0, 0), not throttled
 * here. State 1 (ordinary hit): (2, nextHitCueSlot, 0, 1) only if sound.age == -1, then set age to 0 and
 * advance the slot. Otherwise drop the request. btlSoundUpdate expires sound.age and each slot age after
 * three updates. */
// FUN_002dd510
u32 btlSoundUpdateCueQueuePacket(void* workData)
{
    u16* work = workData;
    u16 state = *work;

    switch (state)
    {
    case 0:
        sdkSndStartStream(HSND_BANK_DYNAMIC, 4, 0, (s16)state);
        break;
    case 1:
        if (gBtl->sound.age == -1)
        {
            u16 nextState;
            sdkSndStartStream(HSND_BANK_DYNAMIC, (s16)gBtl->sound.nextHitCueSlot, 0, (s16)state);
            gBtl->sound.age = 0;
            nextState = ++(gBtl->sound.nextHitCueSlot);
            if (nextState >= 9)
            {
                gBtl->sound.nextHitCueSlot = 5;
            }
        }
        break;
    default:
        break;
    }
    return 1;
}

// FUN_002dd5e0
BtlPacket* btlSoundCreateCueQueuePacket(u16 state)
{
    BtlPacket* packet = btlPacketCreate(BTLSOUND_PACKET_CUEQUEUE, 2);
    packet->updateFunc = btlSoundUpdateCueQueuePacket;
    *(u16*)packet->workData = state;
    return packet;
}

// FUN_002dd630
u32 btlSoundLoadStream(void* workData)
{
    BtlSoundStreamWork* work = workData;
    char path[512];

    sprintf(path, "%s%s", "SOUND2\\BATTLE\\", work->name);
    H_Snd_PlayFile((s16)work->channel, path);
    return 1;
}

// FUN_002dd690
BtlPacket* btlSoundCreateStreamPacket(u16 channel, const char* streamName)
{
    u32 length = strlen(streamName);
    BtlPacket* packet = btlPacketCreate(BTLSOUND_PACKET_STREAM, length + 8);
    BtlSoundStreamWork* work;

    packet->updateFunc = btlSoundLoadStream;
    work = (BtlSoundStreamWork*)packet->workData;
    work->channel = channel;
    work->name = work->nameBuffer;
    strcpy(work->nameBuffer, streamName);
    return packet;
}

// Provisional name: runev2 forced boss runs (FORCED reachability only): ran in 1 encounter (0x1a6: 3 calls, flips 2430 / 2817) returning 1 (done); the cue kind / stream data meanings were not decoded (only floats / pointers captured)
// FUN_002dd720
u32 btlSoundUpdateStreamCuePacket(void* workData)
{
    BtlSoundThreeCueWorkView* work = workData;
    s32 parameter = work->parameter;

    H_Snd_StartMemoryStream(work->channel, work->streamData, parameter);
    return 1;
}

// Provisional name: run (forced 0x1a6): 6 calls with (3, 0x1546240 = btlBossGetFirstPakFile(), 0 / 1 / 2), each returns a packet pointer; the callers in btlVoice.c pass channel 3, boss pak file 0 and a parameter 0, 1, 2 or 4 (a stream id or cue step), so the meaning of the parameter is unnamed and only boss scenes create it
// FUN_002dd760
BtlPacket* btlSoundCreateStreamCuePacket(u16 channel, void* streamData, u32 parameter)
{
    BtlPacket* packet = btlPacketCreate(BTLSOUND_PACKET_STREAMCUE, 0xc);
    BtlSoundThreeCueWork* work;

    packet->updateFunc = btlSoundUpdateStreamCuePacket;
    work = (BtlSoundThreeCueWork*)packet->workData;
    work->channel = channel;
    work->streamData = streamData;
    work->parameter = parameter;
    return packet;
}

// Provisional name: runev2 forced boss runs (FORCED reachability only): ran in 2 encounters (0x1a4 flip 3334, 0x1a6 flips 1634 / 1702) returning 1; the model cue stream started was not decoded
// FUN_002dd7d0
u32 btlSoundUpdateUnitCuePacket(void* workData)
{
    BtlSoundUnitCueWork* work = workData;
    BtlUnit* unit = work->unit;
    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) == 0)
    {
        return 1;
    }
    mdlCueOwnerStartStream(&unit->mdl->runtimeData.cueState.owner,
                 work->arg0, work->arg1, work->arg2);
    return 1;
}

// Provisional name: run (forced 0x1a6, flip 1203): 4 calls (unit 0x116f330, 0xa, 0, 6) and (unit, 0xc, 0, 7), each returns a packet; callers in btlVoice.c also pass (units[0], 0xe, 0, 3) and (other, 10, 0, 7): the three u16 words are unnamed (cue id, ?, slot) and the update function was not decoded
// FUN_002dd830
BtlPacket* btlSoundCreateUnitCuePacket(BtlUnit* unit, u16 a, u16 b, u16 c)
{
    BtlPacket* packet = btlPacketCreate(BTLSOUND_PACKET_UNITCUE, 0xc);
    BtlSoundUnitCueWork* work;

    packet->updateFunc = btlSoundUpdateUnitCuePacket;
    work = (BtlSoundUnitCueWork*)packet->workData;
    work->unit = unit;
    work->arg0 = a;
    work->arg1 = b;
    work->arg2 = c;
    return packet;
}

// Provisional name: runev2 forced boss runs (FORCED reachability only): the packet update ran in 8 encounters (0x1a0, 0x1a4, 0x1a7, 0x1a9, 0x1aa, 0x1ab, 0x1ad, 0x1ae), once each, returning 1; the meaning of bit 0x20 of the cue-owner flags is not decoded and the flags were not logged
// FUN_002DD8B0 (retail callback; no standalone inventory marker)
u32 btlSoundUpdateSetCueFlag20Packet(void* workData)
{
    BtlUnit** work = workData;
    BtlUnit* unit = *work;
    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
    {
        unit->mdl->runtimeData.cueState.owner.flags |= MDL_CUE_OWNER_ENABLE_START_IDS;
    }
    return 1;
}

// FUN_002DD8E0
BtlPacket* btlSoundCreateSetCueFlag20Packet(BtlUnit* unit)
{
  BtlPacket* packet;

  packet = btlPacketCreate(BTLSOUND_PACKET_SETCUEFLAG20, 4);
  packet->updateFunc = btlSoundUpdateSetCueFlag20Packet;
  *(BtlUnit**)packet->workData = unit;
  return packet;
}



// Provisional name: runev2 forced boss runs (FORCED reachability only): ran in 5 encounters (0x1a7, 0x1a9, 0x1aa, 0x1ab, 0x1ae) once each returning 1, e.g. 0x1a7 flip 2175, 35 flips before the SetCueFlag20 packet of the same fight; the meaning of bit 0x20 is open
// FUN_002DD930
u32 btlSoundUpdateClearCueFlag20Packet(void* workData)
{
    BtlUnit** work = workData;
    BtlUnit* unit;
    Model* model;

    unit = *work;
    if ((unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
    {
        model = unit->mdl;
        model->runtimeData.cueState.owner.flags &= (u16)~MDL_CUE_OWNER_ENABLE_START_IDS;
    }

    return 1;
}

// FUN_002DD960
BtlPacket* btlSoundCreateClearCueFlag20Packet(BtlUnit* unit)
{
  BtlPacket* packet;

  packet = btlPacketCreate(BTLSOUND_PACKET_CLEARCUEFLAG20, 4);
  packet->updateFunc = btlSoundUpdateClearCueFlag20Packet;
  *(BtlUnit**)packet->workData = unit;
  return packet;
}

/* Load the three battle voice AFS archives (v450001, v451001, v452001) at start-up and set gBtlVoiceAfsLoaded. */
// FUN_002DD9B0
void btlVoiceLoadAfs(void)
{
    char path[256];
    s32 state;
    void* memory;
    void* thirdMemory;
    memory = RwMalloc(0xacc, 0x40000);
    sprintf(path, "sound/v%03d%03d.afs", 0x1c2, 1);
    H_Cdvd_StartAfsLoad(HSND_AFS_PARTITION_V450001, path, 0, memory);
    while ((state = func_0053c268(BTLVOICE_AFS_SLOT_V450)) != 3)
    {
        if (state == HSND_AFS_STATUS_RETRY)
        {
            H_Cdvd_StartAfsLoad(HSND_AFS_PARTITION_V450001, path, 0, memory);
        }
    }
    gBtlVoiceFirstAfsLoaded = 1;
    memory = RwMalloc(0x540, 0x40000);
    sprintf(path, "sound/v%03d%03d.afs", 0x1c3, 1);
    H_Cdvd_StartAfsLoad(HSND_AFS_PARTITION_V451001, path, 0, memory);
    while ((state = func_0053c268(BTLVOICE_AFS_SLOT_V451)) != 3)
    {
        if (state == HSND_AFS_STATUS_RETRY)
        {
            H_Cdvd_StartAfsLoad(HSND_AFS_PARTITION_V451001, path, 0, memory);
        }
    }
    thirdMemory = RwMalloc(0xa0c, 0x40000);
    sprintf(path, "sound/v%03d%03d.afs", 0x1c4, 1);
    H_Cdvd_StartAfsLoad(HSND_AFS_PARTITION_V452001, path, 0, thirdMemory);
    while ((state = func_0053c268(BTLVOICE_AFS_SLOT_V452)) != 3)
    {
        if (state == HSND_AFS_STATUS_RETRY)
        {
            H_Cdvd_StartAfsLoad(HSND_AFS_PARTITION_V452001, path, 0, thirdMemory);
        }
    }
    gBtlVoiceAfsLoaded = 1;
}

// Provisional name: runev2 tactics route: btlVoicePlayActionVoice(0x1a1) is called inside bcmPlayPartyVoiceForUnit(5,0,5,2) (a tactic confirmation) and returns 0xf01; 'action voice' for voicePlayback.bank is only the struct comment's word and the other 18 callers' ids were not seen
// FUN_002ddba0
void btlVoicePlayActionVoice(u32 id)
{
    H_Snd_StartAfsTrack(gBtl->voicePlayback.bank, 4, (u16)id);
}

// FUN_002ddbe0
void btlVoiceFadeOutStream(void)
{
    H_Snd_StopChannelFade(HSND_CHANNEL_BATTLE_VOICE, 0, 8);
}

// FUN_002ddc10
u32 btlSupportIsCharEventFlagSet(u32 unitId)
{
    u16 id;
    s32 flag;

    id = unitId;
    if (id < 2)
    {
        return 0;
    }
    flag = gBtlCharEventFlagIds[id];
    if (flag == -1)
    {
        return 0;
    }
    return datGetFlag(flag);
}

/* True while the character's first persona-summon voice line has not been played yet (FLG_BTL_FIRST_VOICE_<CHAR>
 * clear; btlVoiceSelectPersonaSummon sets the flag); 0 for the hero and for characters without such a flag. Not the
 * gBtlCharEventFlagIds flags that btlSupportIsCharEventFlagSet reads. */
// FUN_002ddc80
u32 btlVoiceIsFirstPersonaSummonVoicePending(u16 charId)
{
    u32 result;

    switch (charId)
    {
    case PC_HERO:
        result = 0;
        break;
    case PC_YUKARI:
        result = datGetFlag(FLG_BTL_FIRST_VOICE_YUKARI) == 0;
        break;
    case PC_AIGIS:
        result = datGetFlag(FLG_BTL_FIRST_VOICE_AIGIS) == 0;
        break;
    case PC_MITSURU:
        result = datGetFlag(FLG_BTL_FIRST_VOICE_MITSURU) == 0;
        break;
    case PC_JUNPEI:
        result = datGetFlag(FLG_BTL_FIRST_VOICE_JUNPEI) == 0;
        break;
    case PC_AKIHIKO:
        result = datGetFlag(FLG_BTL_FIRST_VOICE_AKIHIKO) == 0;
        break;
    case PC_KEN:
        result = datGetFlag(FLG_BTL_FIRST_VOICE_KEN) == 0;
        break;
    case PC_SHINJIRO_OR_METIS:
        result = datGetFlag(FLG_BTL_FIRST_VOICE_SHINJIRO_OR_METIS) == 0;
        break;
    case PC_KOROMARU:
        result = datGetFlag(FLG_BTL_FIRST_VOICE_KOROMARU) == 0;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

/* Return the acting PC's escape prompt cue, or -1 if voices are off or the speaker has no entry. Aigis uses her
 * event flag; the shared Shinjiro/Metis slot uses the scenario. */
// FUN_002DDDC0
u32 btlVoiceSelectEscapePrompt(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    flagSet = datGetFlag(FLG_OPT_VOICE);
    if (flagSet == 0) {
        return 0xffffffff;
    }

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0x92;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0xdc : 0xdb;
        break;
    case PC_MITSURU:
        soundId = 0x148;
        break;
    case PC_JUNPEI:
        soundId = 0x191;
        break;
    case PC_AKIHIKO:
        soundId = 0x1da;
        break;
    case PC_KEN:
        soundId = 0x223;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x45d : 0x26c;
        break;
    case PC_KOROMARU:
        soundId = 0x2ad;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}

/* Return the escaping PC's cue or -1 for no entry. Aigis uses her event flag and the Shinjiro/Metis slot uses the
 * scenario; unlike the prompt, this selector does not test the voice option. */
// FUN_002DDF10
u32 btlVoiceSelectEscape(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0x93;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0xde : 0xdd;
        break;
    case PC_MITSURU:
        soundId = 0x149;
        break;
    case PC_JUNPEI:
        soundId = 0x192;
        break;
    case PC_AKIHIKO:
        soundId = 0x1db;
        break;
    case PC_KEN:
        soundId = 0x224;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x45e : 0x26d;
        break;
    case PC_KOROMARU:
        soundId = 0x2ae;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}

/* Choose the actor's cancellation cue, using the lower Aigis variant when her event flag is absent or clear.
 * Non-PCs and unlisted speakers return -1. */
// FUN_002DE030
u32 btlVoiceSelectEscapeCancel(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0x94;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0xe0 : 0xdf;
        break;
    case PC_MITSURU:
        soundId = 0x14a;
        break;
    case PC_JUNPEI:
        soundId = 0x193;
        break;
    case PC_AKIHIKO:
        soundId = 0x1dc;
        break;
    case PC_KEN:
        soundId = 0x225;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x45f : 0x26e;
        break;
    case PC_KOROMARU:
        soundId = 0x2af;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}

/* Choose the all-out attack prompt for the proposing PC. Return -1 for disabled voices or an unsupported speaker;
 * Aigis has two event-flag variants. */
// FUN_002DE150
u32 btlVoiceSelectRoundUpPrompt(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    flagSet = datGetFlag(FLG_OPT_VOICE);
    if (flagSet == 0) {
        return 0xffffffff;
    }

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0xae;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0x100 : 0xff;
        break;
    case PC_MITSURU:
        soundId = 0x164;
        break;
    case PC_JUNPEI:
        soundId = 0x1ad;
        break;
    case PC_AKIHIKO:
        soundId = 0x1f6;
        break;
    case PC_KEN:
        soundId = 0x23f;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x471 : 0x280;
        break;
    case PC_KOROMARU:
        soundId = 0x2c8;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}

/* Use the action passed as roundUpTarget, not the prompt's lead, to choose the all-out attack cue. Return -1 for
 * Koromaru or any unsupported speaker. */
// Provisional name: runev2 (bt1-attack 2942, bt1-fnight): the selector runs once per all-out attack, in the flip the all-out formation packet ends, and returned cue 0xb0 for the first member; 'Go' (what the line says) is a guess: the cue was not decoded and the selector was not run for a second member
// FUN_002DE2A0
u32 btlVoiceSelectRoundUpGo(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0xb0;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0x104 : 0x103;
        break;
    case PC_MITSURU:
        soundId = 0x166;
        break;
    case PC_JUNPEI:
        soundId = 0x1af;
        break;
    case PC_AKIHIKO:
        soundId = 0x20b;
        break;
    case PC_KEN:
        soundId = 0x233;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x473 : 0x282;
        break;
    case PC_KOROMARU:
        soundId = 0xffffffff;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}

/* Return the proposing PC's cue when the all-out attack is declined. Koromaru has a cue here; non-PCs and unlisted
 * IDs return -1. */
// FUN_002DE3C0
u32 btlVoiceSelectRoundUpCancel(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0xaf;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0x102 : 0x101;
        break;
    case PC_MITSURU:
        soundId = 0x165;
        break;
    case PC_JUNPEI:
        soundId = 0x1ae;
        break;
    case PC_AKIHIKO:
        soundId = 0x1f7;
        break;
    case PC_KEN:
        soundId = 0x240;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x472 : 0x281;
        break;
    case PC_KOROMARU:
        soundId = 0x2c9;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}

/* Voice line of the winning unit on victory. */
// FUN_002DE4E0
u32 btlVoiceSelectWin(BtlAction* action)
{
    DatUnit* datUnit;
    u16 hp;
    u16 maxHp;
    s32 hpPercent;
    s32 flagSet;

    if (action->unit->genus != UNIT_GENUS_PC)
    {
        return 0xffffffff;
    }
    if (gBtl->actionList.head == action)
    {
        return 0xffffffff;
    }

    datUnit = action->unit->datUnit;
    hp = datCalcGetHp(datUnit);
    maxHp = datCalcGetMaxHp(datUnit);
    hpPercent = hp * 100 / maxHp;
    if (hpPercent > 0x46 && (s32)action->turnCount < 3)
    {
        switch (action->unit->charId)
        {
        case PC_YUKARI:
            if (gBtlCharEventFlagIds[PC_YUKARI] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_YUKARI]);
            }
            return (flagSet != 0) ? 0x9f : 0x9c;
        case PC_AIGIS:
            if (gBtlCharEventFlagIds[PC_AIGIS] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
            }
            return (flagSet != 0) ? 0xf0 : 0xed;
        case PC_MITSURU:
            if (gBtlCharEventFlagIds[PC_MITSURU] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_MITSURU]);
            }
            return (flagSet != 0) ? 0x155 : 0x152;
        case PC_JUNPEI:
            if (gBtlCharEventFlagIds[PC_JUNPEI] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_JUNPEI]);
            }
            return (flagSet != 0) ? 0x19e : 0x19b;
        case PC_AKIHIKO:
            if (gBtlCharEventFlagIds[PC_AKIHIKO] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AKIHIKO]);
            }
            return (flagSet != 0) ? 0x1e7 : 0x1e4;
        case PC_KEN:
            if (gBtlCharEventFlagIds[PC_KEN] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KEN]);
            }
            return (flagSet != 0) ? 0x230 : 0x22d;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
                {
                    datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
                }
                return 0x276;
            }
            if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
            {
                datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
            }
            return 0x467;
        case PC_KOROMARU:
            if (gBtlCharEventFlagIds[PC_KOROMARU] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KOROMARU]);
            }
            return (flagSet != 0) ? 0x2ba : 0x2b7;
        }
    }
    else if (hpPercent > 0x1e)
    {
        switch (action->unit->charId)
        {
        case PC_YUKARI:
            if (gBtlCharEventFlagIds[PC_YUKARI] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_YUKARI]);
            }
            return (flagSet != 0) ? 0xa0 : 0x9d;
        case PC_AIGIS:
            if (gBtlCharEventFlagIds[PC_AIGIS] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
            }
            return (flagSet != 0) ? 0xf1 : 0xee;
        case PC_MITSURU:
            if (gBtlCharEventFlagIds[PC_MITSURU] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_MITSURU]);
            }
            return (flagSet != 0) ? 0x156 : 0x153;
        case PC_JUNPEI:
            if (gBtlCharEventFlagIds[PC_JUNPEI] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_JUNPEI]);
            }
            return (flagSet != 0) ? 0x19f : 0x19c;
        case PC_AKIHIKO:
            if (gBtlCharEventFlagIds[PC_AKIHIKO] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AKIHIKO]);
            }
            return (flagSet != 0) ? 0x1e8 : 0x1e5;
        case PC_KEN:
            if (gBtlCharEventFlagIds[PC_KEN] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KEN]);
            }
            return (flagSet != 0) ? 0x231 : 0x22e;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
                {
                    datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
                }
                return 0x277;
            }
            if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
            {
                datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
            }
            return 0x468;
        case PC_KOROMARU:
            if (gBtlCharEventFlagIds[PC_KOROMARU] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KOROMARU]);
            }
            return (flagSet != 0) ? 0x2bb : 0x2b8;
        }
    }
    else
    {
        switch (action->unit->charId)
        {
        case PC_YUKARI:
            if (gBtlCharEventFlagIds[PC_YUKARI] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_YUKARI]);
            }
            return (flagSet != 0) ? 0xa1 : 0x9e;
        case PC_AIGIS:
            if (gBtlCharEventFlagIds[PC_AIGIS] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
            }
            return (flagSet != 0) ? 0xf2 : 0xef;
        case PC_MITSURU:
            if (gBtlCharEventFlagIds[PC_MITSURU] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_MITSURU]);
            }
            return (flagSet != 0) ? 0x157 : 0x154;
        case PC_JUNPEI:
            if (gBtlCharEventFlagIds[PC_JUNPEI] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_JUNPEI]);
            }
            return (flagSet != 0) ? 0x1a0 : 0x19d;
        case PC_AKIHIKO:
            if (gBtlCharEventFlagIds[PC_AKIHIKO] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AKIHIKO]);
            }
            return (flagSet != 0) ? 0x1e9 : 0x1e6;
        case PC_KEN:
            if (gBtlCharEventFlagIds[PC_KEN] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KEN]);
            }
            return (flagSet != 0) ? 0x232 : 0x22f;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
                {
                    datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
                }
                return 0x278;
            }
            if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
            {
                datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
            }
            return 0x469;
        case PC_KOROMARU:
            if (gBtlCharEventFlagIds[PC_KOROMARU] == -1)
            {
                flagSet = 0;
            }
            else
            {
                flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KOROMARU]);
            }
            return (flagSet != 0) ? 0x2bc : 0x2b9;
        }
    }

    return 0xffffffff;
}

/* Voice line when a bad status hits the unit's turn. */
// FUN_002DED60
u32 btlVoiceSelectBadStatus(BtlAction* action)
{
    u32 result;
    s32 flagSet;
    BtlUnit* unit;

    unit = action->unit;
    if (unit->genus != UNIT_GENUS_PC)
    {
        return 0xffffffff;
    }

    switch (unit->charId)
    {
    case PC_YUKARI:
        if (gBtlCharEventFlagIds[PC_YUKARI] == -1)
        {
            flagSet = 0;
        }
        else
        {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_YUKARI]);
        }
        result = (flagSet != 0) ? 0xa5 : 0xa4;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1)
        {
            flagSet = 0;
        }
        else
        {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        result = (flagSet != 0) ? 0xf6 : 0xf5;
        break;
    case PC_MITSURU:
        if (gBtlCharEventFlagIds[PC_MITSURU] == -1)
        {
            flagSet = 0;
        }
        else
        {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_MITSURU]);
        }
        result = (flagSet != 0) ? 0x15b : 0x15a;
        break;
    case PC_JUNPEI:
        if (gBtlCharEventFlagIds[PC_JUNPEI] == -1)
        {
            flagSet = 0;
        }
        else
        {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_JUNPEI]);
        }
        result = (flagSet != 0) ? 0x1a4 : 0x1a3;
        break;
    case PC_AKIHIKO:
        if (gBtlCharEventFlagIds[PC_AKIHIKO] == -1)
        {
            flagSet = 0;
        }
        else
        {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AKIHIKO]);
        }
        result = (flagSet != 0) ? 0x1ed : 0x1ec;
        break;
    case PC_KEN:
        if (gBtlCharEventFlagIds[PC_KEN] == -1)
        {
            flagSet = 0;
        }
        else
        {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KEN]);
        }
        result = (flagSet != 0) ? 0x236 : 0x235;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        if (flagSet == 0)
        {
            if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
            {
                datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
            }
            result = 0x27a;
        }
        else
        {
            if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
            {
                datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
            }
            result = 0x46a;
        }
        break;
    case PC_KOROMARU:
        result = 0xffffffff;
        break;
    default:
        result = 0xffffffff;
        break;
    }

    return result;
}

/* Voice line when a unit starts an extra action (One More), by situation. */
// FUN_002DEFE0
u32 btlVoiceSelectOneMore(BtlAction* action)
{
    BtlUnit* candidates[12];
    BtlUnit* unit;
    BtlUnit* partner;
    u16 count;

    if (H_Snd_IsChannelPlaying(4) == 1)
    {
        return 0xffffffff;
    }
    if (action->unit->genus != UNIT_GENUS_PC)
    {
        return 0xffffffff;
    }
    if (datCalcChkBadStatus(action->unit->datUnit, UNIT_BADSTATUS_CHARM) != 0)
    {
        return 0xffffffff;
    }

    count = 0;
    for (unit = gBtl->unitLists[UNIT_GENUS_PC].head; unit != NULL; unit = unit->next)
    {
        if (datCalcIsDead(unit->datUnit, 0) == 0 &&
            datCalcChkBadStatus(unit->datUnit,
                                (UNIT_BADSTATUS_CHARM | UNIT_BADSTATUS_DIZZY | UNIT_BADSTATUS_RAGE |
                                 UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_ORGIA |
                                 UNIT_BADSTATUS_OVERHEAT | UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN)) == 0 &&
            unit->charId != PC_HERO)
        {
            candidates[count] = unit;
            count++;
        }
    }
    if (count == 0)
    {
        return 0xffffffff;
    }

    partner = candidates[datCalcRand(count)];
    if (partner == NULL)
    {
        return 0xffffffff;
    }
    switch (action->unit->charId)
    {
    case PC_HERO:
        switch (partner->charId)
        {
        case PC_YUKARI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xb1 : 0xb2;
        case PC_AIGIS:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x10f : 0x110;
        case PC_MITSURU:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x167 : 0x168;
        case PC_JUNPEI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1b0 : 0x1b1;
        case PC_AKIHIKO:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1f9 : 0x1fa;
        case PC_KEN:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x242 : 0x243;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x283 : 0x284;
            }
            else
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x47e : 0x47f;
            }
        case PC_KOROMARU:
            return 0xffffffff;
        }
        break;
    case PC_YUKARI:
        switch (partner->charId)
        {
        case PC_YUKARI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xb3 : 0xb4;
        case PC_AIGIS:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x111 : 0x112;
        case PC_MITSURU:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x169 : 0x16a;
        case PC_JUNPEI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1b2 : 0x1b3;
        case PC_AKIHIKO:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1fb : 0x1fc;
        case PC_KEN:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x244 : 0x245;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x285 : 0x286;
            }
            else
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x480 : 0x481;
            }
        case PC_KOROMARU:
            return 0xffffffff;
        }
        break;
    case PC_AIGIS:
        switch (partner->charId)
        {
        case PC_YUKARI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xb5 : 0xb6;
        case PC_AIGIS:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x113 : 0x114;
        case PC_MITSURU:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x16b : 0x16c;
        case PC_JUNPEI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1b4 : 0x1b5;
        case PC_AKIHIKO:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1fd : 0x1fe;
        case PC_KEN:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x246 : 0x247;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x287 : 0x288;
            }
            else
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x482 : 0x483;
            }
        case PC_KOROMARU:
            return 0xffffffff;
        }
        break;
    case PC_MITSURU:
        switch (partner->charId)
        {
        case PC_YUKARI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xb7 : 0xb8;
        case PC_AIGIS:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x115 : 0x116;
        case PC_MITSURU:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x16d : 0x16e;
        case PC_JUNPEI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1b6 : 0x1b7;
        case PC_AKIHIKO:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1ff : 0x200;
        case PC_KEN:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x248 : 0x249;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x289 : 0x28a;
            }
            else
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x484 : 0x485;
            }
        case PC_KOROMARU:
            return 0xffffffff;
        }
        break;
    case PC_JUNPEI:
        switch (partner->charId)
        {
        case PC_YUKARI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xb9 : 0xba;
        case PC_AIGIS:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x117 : 0x118;
        case PC_MITSURU:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x16f : 0x170;
        case PC_JUNPEI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1b8 : 0x1b9;
        case PC_AKIHIKO:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x201 : 0x202;
        case PC_KEN:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x24a : 0x24b;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x28b : 0x28c;
            }
            else
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x486 : 0x487;
            }
        case PC_KOROMARU:
            return 0xffffffff;
        }
        break;
    case PC_AKIHIKO:
        switch (partner->charId)
        {
        case PC_YUKARI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xbb : 0xbc;
        case PC_AIGIS:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x119 : 0x11a;
        case PC_MITSURU:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x171 : 0x172;
        case PC_JUNPEI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1ba : 0x1bb;
        case PC_AKIHIKO:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x203 : 0x204;
        case PC_KEN:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x24c : 0x24d;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x28d : 0x28e;
            }
            else
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x488 : 0x489;
            }
        case PC_KOROMARU:
            return 0xffffffff;
        }
        break;
    case PC_KEN:
        switch (partner->charId)
        {
        case PC_YUKARI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xbd : 0xbe;
        case PC_AIGIS:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x11b : 0x11c;
        case PC_MITSURU:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x173 : 0x174;
        case PC_JUNPEI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1bc : 0x1bd;
        case PC_AKIHIKO:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x205 : 0x206;
        case PC_KEN:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x24e : 0x24f;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x28f : 0x290;
            }
            else
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x488 : 0x489;
            }
        case PC_KOROMARU:
            return 0xffffffff;
        }
        break;
    case PC_SHINJIRO_OR_METIS:
        if (datGetScenarioMode() == 0)
        {
            switch (partner->charId)
            {
            case PC_YUKARI:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xbf : 0xc0;
            case PC_AIGIS:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x11d : 0x11e;
            case PC_MITSURU:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x175 : 0x176;
            case PC_JUNPEI:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1be : 0x1bf;
            case PC_AKIHIKO:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x207 : 0x208;
            case PC_KEN:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x250 : 0x251;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() == 0)
                {
                    return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x291 : 0x292;
                }
                else
                {
                    return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x48a : 0x48b;
                }
            case PC_KOROMARU:
                return 0xffffffff;
            }
        }
        else
        {
            switch (partner->charId)
            {
            case PC_YUKARI:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xc3 : 0xc4;
            case PC_AIGIS:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x121 : 0x122;
            case PC_MITSURU:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x179 : 0x17a;
            case PC_JUNPEI:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1c2 : 0x1c3;
            case PC_AKIHIKO:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x20b : 0x20c;
            case PC_KEN:
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x254 : 0x255;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() == 0)
                {
                    return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x295 : 0x296;
                }
                else
                {
                    return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x480 : 0x481;
                }
            case PC_KOROMARU:
                return 0xffffffff;
            }
        }
        break;
    case PC_KOROMARU:
        switch (partner->charId)
        {
        case PC_YUKARI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xc1 : 0xc2;
        case PC_AIGIS:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x11f : 0x120;
        case PC_MITSURU:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x177 : 0x178;
        case PC_JUNPEI:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1c0 : 0x1c1;
        case PC_AKIHIKO:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x209 : 0x20a;
        case PC_KEN:
            return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x252 : 0x253;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x293 : 0x294;
            }
            else
            {
                return datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x48c : 0x48d;
            }
        case PC_KOROMARU:
            return 0xffffffff;
        }
        break;
    }

    return 0xffffffff;
}

/* Voice line when an attack starts. */
// FUN_002E0350
u32 btlVoiceSelectAttackStart(BtlAction* action)
{
    u32 result;
    BtlUnit* unit;

    unit = action->unit;
    if (unit->genus != UNIT_GENUS_PC)
    {
        result = 0xffffffff;
    }
    else
    {
        switch (unit->charId)
        {
        case PC_YUKARI:
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0xd7 : 0xd8;
            break;
        case PC_AIGIS:
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x135 : 0x136;
            break;
        case PC_MITSURU:
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x18d : 0x18e;
            break;
        case PC_JUNPEI:
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x1d6 : 0x1d7;
            break;
        case PC_AKIHIKO:
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x21f : 0x220;
            break;
        case PC_KEN:
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x268 : 0x269;
            break;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0)
            {
                result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x2a9 : 0x2aa;
            }
            else
            {
                datCalcRand(DATCALC_RAND_PERCENT);
                result = 0x4a3;
            }
            break;
        case PC_KOROMARU:
            result = 0xffffffff;
            break;
        default:
            result = 0xffffffff;
        }
    }
    return result;
}

/* Return the PC's cue for reverting to free tactics after losing an assigned target. The caller changes tactics;
 * this lookup returns -1 for Koromaru and other unsupported speakers. */
// Provisional name: 'TacticLost': read from its caller btlActionInitStateAI; never ran
// FUN_002E0540
u32 btlVoiceSelectTacticLost(BtlAction* action)
{
  u32 result;
  BtlUnit* unit;

  unit = action->unit;
  if (unit->genus != UNIT_GENUS_PC) {
    result = 0xffffffff;
  } else {
    switch (unit->charId) {
    case PC_YUKARI:
      result = 0xd9;
      break;
    case PC_AIGIS:
      result = 0x146;
      break;
    case PC_MITSURU:
      result = 399;
      break;
    case PC_JUNPEI:
      result = 0x1d8;
      break;
    case PC_AKIHIKO:
      result = 0x221;
      break;
    case PC_KEN:
      result = 0x26a;
      break;
    case PC_SHINJIRO_OR_METIS:
      result = datGetScenarioMode() != 0 ? 0x4b2 : 0x2ab;
      break;
    case PC_KOROMARU:
      result = 0xffffffff;
      break;
    default:
      result = 0xffffffff;
    }
  }
  return result;
}

 
/* Voice line after the persona summon cut-in, by persona. */
// FUN_002E0620
s32 btlVoiceSelectPersonaSummon(BtlAction* action, s32 skillId)
{
    s32 flagSet;

    if (action->unit->personaUnit == NULL)
    {
        return -1;
    }
    if (action->unit->genus == UNIT_GENUS_EC)
    {
        switch (action->unit->charId)
        {
        case CHAR_TAKAYA:
            return 0x2f7;
        case CHAR_JIN:
            return 0x30b;
        case CHAR_TAKAYA_110:
            return 0x2f8;
        case CHAR_JIN_10F:
            return 0x30c;
        case CHAR_CHIDORI:
            return 0x321;
        case CHAR_METIS:
            return 0x46e;
        case CHAR_0EA:
            switch (skillId)
            {
            case SKILL_DIA:
                return 0x377;
            case SKILL_DIARAMA:
                return 0x378;
            case SKILL_DIARAHAN:
                return 0x379;
            case SKILL_MEDIA:
                return 0x37a;
            case SKILL_MEDIARAMA:
                return 0x37b;
            case SKILL_MEDIARAHAN:
                return 0x37c;
            case SKILL_SALVATION:
                return 0x37d;
            case SKILL_PATRA:
                return 0x37e;
            case SKILL_ME_PATRA:
                return 0x37f;
            case SKILL_RE_PATRA:
                return 0x380;
            case SKILL_POSUMUDI:
                return 0x381;
            case SKILL_AMRITA:
                return 0x382;
            case SKILL_RECARM:
                return 0x383;
            case SKILL_SAMARECARM:
                return 0x384;
            case SKILL_TARUNDA:
                return 0x385;
            case SKILL_MATARUNDA:
                return 0x386;
            case SKILL_MARAKUNDA:
                return 0x387;
            }
            break;
        case CHAR_AKIHIKO:
            return 0x1f2;
        case CHAR_KEN:
            return 0x23b;
        case CHAR_JUNPEI:
            return 0x1a9;
        case CHAR_KOROMARU:
            return 0x2c4;
        case CHAR_YUKARI:
            return 0xaa;
        case CHAR_MITSURU:
            return 0x160;
        }
        return -1;
    }
    else
    {
        if (gBtl->actionList.head == action)
        {
            if (datGetScenarioMode() == 0)
            {
                if (skillId == SKILL_FEAR_LOW)
                {
                    return 1;
                }
                if (skillId < 0x92)
                {
                    return skillId;
                }
                return skillId + 0x2ce;
            }
            if (skillId == SKILL_FEAR_LOW)
            {
                return 0x388;
            }
            return skillId + 0x387;
        }
        switch (action->unit->charId)
        {
        case PC_YUKARI:
            if (datGetFlag(FLG_BTL_FIRST_VOICE_YUKARI) == 0)
            {
                datSetFlag(FLG_BTL_FIRST_VOICE_YUKARI, 1);
                return 0xa8;
            }
            if (datCalcRand(DATCALC_RAND_PERCENT) >= 0x32)
            {
                if (gBtlCharEventFlagIds[PC_YUKARI] == -1)
                {
                    flagSet = 0;
                }
                else
                {
                    flagSet = datGetFlag(gBtlCharEventFlagIds[PC_YUKARI]);
                }
                return (flagSet != 0) ? 0xa7 : 0xa6;
            }
            if (action->unit->personaUnit->charId == CHAR_CHAOS_CYCLOPS)
            {
                return 0xa9;
            }
            return 0xaa;
        case PC_AIGIS:
            if (datGetFlag(FLG_BTL_FIRST_VOICE_AIGIS) == 0)
            {
                datSetFlag(FLG_BTL_FIRST_VOICE_AIGIS, 1);
                return 0xf9;
            }
            if (datCalcRand(DATCALC_RAND_PERCENT) >= 0x32)
            {
                if (gBtlCharEventFlagIds[PC_AIGIS] == -1)
                {
                    flagSet = 0;
                }
                else
                {
                    flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
                }
                return (flagSet != 0) ? 0xf8 : 0xf7;
            }
            if (action->unit->personaUnit->charId == PERSONA_PALLADION)
            {
                return 0xfa;
            }
            return 0xfb;
        case PC_MITSURU:
            if (datGetFlag(FLG_BTL_FIRST_VOICE_MITSURU) == 0)
            {
                datSetFlag(FLG_BTL_FIRST_VOICE_MITSURU, 1);
                return 0x15e;
            }
            if (datCalcRand(DATCALC_RAND_PERCENT) >= 0x32)
            {
                if (gBtlCharEventFlagIds[PC_MITSURU] == -1)
                {
                    flagSet = 0;
                }
                else
                {
                    flagSet = datGetFlag(gBtlCharEventFlagIds[PC_MITSURU]);
                }
                return (flagSet != 0) ? 0x15d : 0x15c;
            }
            if (action->unit->personaUnit->charId == PERSONA_PENTHESILEA)
            {
                return 0x15f;
            }
            return 0x160;
        case PC_JUNPEI:
            if (datGetFlag(FLG_BTL_FIRST_VOICE_JUNPEI) == 0)
            {
                datSetFlag(FLG_BTL_FIRST_VOICE_JUNPEI, 1);
                return 0x1a7;
            }
            if (datCalcRand(DATCALC_RAND_PERCENT) >= 0x32)
            {
                if (gBtlCharEventFlagIds[PC_JUNPEI] == -1)
                {
                    flagSet = 0;
                }
                else
                {
                    flagSet = datGetFlag(gBtlCharEventFlagIds[PC_JUNPEI]);
                }
                return (flagSet != 0) ? 0x1a6 : 0x1a5;
            }
            if (action->unit->personaUnit->charId == CHAR_TREASURE_HAND)
            {
                return 0x1a8;
            }
            return 0x1a9;
        case PC_AKIHIKO:
            if (datGetFlag(FLG_BTL_FIRST_VOICE_AKIHIKO) == 0)
            {
                datSetFlag(FLG_BTL_FIRST_VOICE_AKIHIKO, 1);
                return 0x1f0;
            }
            if (datCalcRand(DATCALC_RAND_PERCENT) >= 0x32)
            {
                if (gBtlCharEventFlagIds[PC_AKIHIKO] == -1)
                {
                    flagSet = 0;
                }
                else
                {
                    flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AKIHIKO]);
                }
                return (flagSet != 0) ? 0x1ef : 0x1ee;
            }
            if (action->unit->personaUnit->charId == CHAR_GLORIOUS_HAND)
            {
                return 0x1f1;
            }
            return 0x1f2;
        case PC_KEN:
            if (datGetFlag(FLG_BTL_FIRST_VOICE_KEN) == 0)
            {
                datSetFlag(FLG_BTL_FIRST_VOICE_KEN, 1);
                return 0x239;
            }
            if (datCalcRand(DATCALC_RAND_PERCENT) >= 0x32)
            {
                if (gBtlCharEventFlagIds[PC_KEN] == -1)
                {
                    flagSet = 0;
                }
                else
                {
                    flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KEN]);
                }
                return (flagSet != 0) ? 0x238 : 0x237;
            }
            if (action->unit->personaUnit->charId == CHAR_INDOLENT_MAYA_0CC)
            {
                return 0x23a;
            }
            return 0x23b;
        case PC_SHINJIRO_OR_METIS:
            if (datGetFlag(FLG_BTL_FIRST_VOICE_SHINJIRO_OR_METIS) == 0)
            {
                datSetFlag(FLG_BTL_FIRST_VOICE_SHINJIRO_OR_METIS, 1);
                if (datGetScenarioMode() != 0)
                {
                    return 0x46d;
                }
                return 0x27c;
            }
            if (datCalcRand(DATCALC_RAND_PERCENT) >= 0x32)
            {
                if (datGetScenarioMode() == 0)
                {
                    if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
                    {
                        datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
                    }
                    return 0x27b;
                }
                if (gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS] != -1)
                {
                    datGetFlag(gBtlCharEventFlagIds[PC_SHINJIRO_OR_METIS]);
                }
                return 0x46c;
            }
            if (datGetScenarioMode() != 0)
            {
                return 0x46e;
            }
            return 0x27d;
        case PC_KOROMARU:
            if (datGetFlag(FLG_BTL_FIRST_VOICE_KOROMARU) == 0)
            {
                datSetFlag(FLG_BTL_FIRST_VOICE_KOROMARU, 1);
                return 0x2c3;
            }
            if (datCalcRand(DATCALC_RAND_PERCENT) >= 0x32)
            {
                if (gBtlCharEventFlagIds[PC_KOROMARU] == -1)
                {
                    flagSet = 0;
                }
                else
                {
                    flagSet = datGetFlag(gBtlCharEventFlagIds[PC_KOROMARU]);
                }
                return (flagSet != 0) ? 0x2c2 : 0x2c1;
            }
            return 0x2c4;
        default:
            return -1;
        }
    }
}

/* Voice selector 13 (retail voice selector table 0x00697c10, index = selector id). */
/* Ignore the packet counts. For a PC other than the action-list head, count EC actions with activeFlags bits 0 and
 * 3 set and no DEAD status. Return the speaker's cue for 1-4 enemies, or -1 if no cue applies. */
// FUN_002E0F70
u32 btlVoiceSelectEnemiesLeft(BtlAction* action, int unused2, int unused3)
{
    u32 category;

    if (action->unit->genus != UNIT_GENUS_PC)
        return 0xffffffff;
    if (gBtl->actionList.head == action)
        return 0xffffffff;

    category = btlTargetCountUnitsWithoutBadStatus(UNIT_GENUS_MASK_EC, UNIT_BADSTATUS_DEAD) & 0xffff;
    switch (category)
    {
    case 4:
        switch (action->unit->charId)
        {
        case PC_YUKARI: return 0xc5;
        case PC_AIGIS: return 0x123;
        case PC_MITSURU: return 0x17b;
        case PC_JUNPEI: return 0x1c4;
        case PC_AKIHIKO: return 0x20d;
        case PC_KEN: return 0x256;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() != 0) return 0x490;
            return 0x297;
        case PC_KOROMARU: return 0xffffffff;
        }
        break;
    case 3:
        switch (action->unit->charId)
        {
        case PC_YUKARI: return 0xc6;
        case PC_AIGIS: return 0x124;
        case PC_MITSURU: return 0x17c;
        case PC_JUNPEI: return 0x1c5;
        case PC_AKIHIKO: return 0x20e;
        case PC_KEN: return 0x257;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() != 0) return 0x491;
            return 0x298;
        case PC_KOROMARU: return 0xffffffff;
        }
        break;
    case 2:
        switch (action->unit->charId)
        {
        case PC_YUKARI: return 0xc7;
        case PC_AIGIS: return 0x125;
        case PC_MITSURU: return 0x17d;
        case PC_JUNPEI: return 0x1c6;
        case PC_AKIHIKO: return 0x20f;
        case PC_KEN: return 0x258;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() != 0) return 0x492;
            return 0x299;
        case PC_KOROMARU: return 0xffffffff;
        }
        break;
    case 1:
        switch (action->unit->charId)
        {
        case PC_YUKARI: return 0xc8;
        case PC_AIGIS: return 0x126;
        case PC_MITSURU: return 0x17e;
        case PC_JUNPEI: return 0x1c7;
        case PC_AKIHIKO: return 0x210;
        case PC_KEN: return 0x259;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() != 0) return 0x493;
            return 0x29a;
        case PC_KOROMARU: return 0xffffffff;
        }
        break;
    }
    return 0xffffffff;
}

/* Voice line when a hit lands. */
// FUN_002E12D0
u32 btlVoiceSelectHitLanded(BtlAction* action)
{
  u32 soundId;
  u32 flagSet;
  u32 roll;

  if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0) {
    return 0xffffffff;
  }

  if (action->unit->genus != '\0') {
    return 0xffffffff;
  }

  switch (action->unit->charId) {
  case PC_YUKARI:
    roll = datCalcRand(DATCALC_RAND_PERCENT);
    soundId = roll >= 0x32 ? 0xd5 : 0xd6;
    break;
  case PC_AIGIS:
    roll = datCalcRand(DATCALC_RAND_PERCENT);
    soundId = roll >= 0x32 ? 0x133 : 0x134;
    break;
  case PC_MITSURU:
    roll = datCalcRand(DATCALC_RAND_PERCENT);
    soundId = roll >= 0x32 ? 0x18b : 0x18c;
    break;
  case PC_JUNPEI:
    roll = datCalcRand(DATCALC_RAND_PERCENT);
    soundId = roll >= 0x32 ? 0x1d4 : 0x1d5;
    break;
  case PC_AKIHIKO:
    roll = datCalcRand(DATCALC_RAND_PERCENT);
    soundId = roll >= 0x32 ? 0x21d : 0x21e;
    break;
  case PC_KEN:
    roll = datCalcRand(DATCALC_RAND_PERCENT);
    soundId = roll >= 0x32 ? 0x266 : 0x267;
    break;
  case PC_SHINJIRO_OR_METIS:
    flagSet = datGetScenarioMode();
    if (flagSet == 0) {
      roll = datCalcRand(DATCALC_RAND_PERCENT);
      soundId = roll >= 0x32 ? 0x2a7 : 0x2a8;
    } else {
      roll = datCalcRand(DATCALC_RAND_PERCENT);
      soundId = roll >= 0x32 ? 0x4a0 : 0x4a1;
    }
    break;
  case PC_KOROMARU:
    soundId = 0xffffffff;
    break;
  default:
    soundId = 0xffffffff;
  }

  return soundId;
}

/* Voice selector 15. */
/* Use the attacker's PC ID and the skill element to select a blocked-hit cue. Return -1 for an unmapped pair; the
 * callers exclude reflected hits. */
// FUN_002E1500
u32 btlVoiceSelectHitBlocked(BtlAction* action, u32 value)
{
    BtlUnit* unit = action->unit;

    if (unit->genus != UNIT_GENUS_PC)
    {
        return 0xffffffff;
    }

    switch (value)
    {
        case ELEMENT_SLASH:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xcb;
            case PC_AIGIS:
                return 0x129;
            case PC_MITSURU:
                return 0x181;
            case PC_JUNPEI:
                return 0x1ca;
            case PC_AKIHIKO:
                return 0x213;
            case PC_KEN:
                return 0x25c;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x496;
                }
                return 0x29d;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_STRIKE:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xcc;
            case PC_AIGIS:
                return 0x12a;
            case PC_MITSURU:
                return 0x182;
            case PC_JUNPEI:
                return 0x1cb;
            case PC_AKIHIKO:
                return 0x214;
            case PC_KEN:
                return 0x25d;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x497;
                }
                return 0x29e;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_PIERCE:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xcd;
            case PC_AIGIS:
                return 0x12b;
            case PC_MITSURU:
                return 0x183;
            case PC_JUNPEI:
                return 0x1cc;
            case PC_AKIHIKO:
                return 0x215;
            case PC_KEN:
                return 0x25e;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x498;
                }
                return 0x29f;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_FIRE:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xce;
            case PC_AIGIS:
                return 0x12c;
            case PC_MITSURU:
                return 0x184;
            case PC_JUNPEI:
                return 0x1cd;
            case PC_AKIHIKO:
                return 0x216;
            case PC_KEN:
                return 0x25f;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x499;
                }
                return 0x2a0;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_ICE:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xcf;
            case PC_AIGIS:
                return 0x12d;
            case PC_MITSURU:
                return 0x185;
            case PC_JUNPEI:
                return 0x1ce;
            case PC_AKIHIKO:
                return 0x217;
            case PC_KEN:
                return 0x260;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x49a;
                }
                return 0x2a1;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_ELEC:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xd1;
            case PC_AIGIS:
                return 0x12f;
            case PC_MITSURU:
                return 0x187;
            case PC_JUNPEI:
                return 0x1d0;
            case PC_AKIHIKO:
                return 0x219;
            case PC_KEN:
                return 0x262;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x49c;
                }
                return 0x2a3;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_WIND:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xd0;
            case PC_AIGIS:
                return 0x12e;
            case PC_MITSURU:
                return 0x186;
            case PC_JUNPEI:
                return 0x1cf;
            case PC_AKIHIKO:
                return 0x218;
            case PC_KEN:
                return 0x261;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x49b;
                }
                return 0x2a2;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_ALMIGHTY:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xd4;
            case PC_AIGIS:
                return 0x132;
            case PC_MITSURU:
                return 0x18a;
            case PC_JUNPEI:
                return 0x1d3;
            case PC_AKIHIKO:
                return 0x21c;
            case PC_KEN:
                return 0x265;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x49f;
                }
                return 0x2a6;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_LIGHT:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xd2;
            case PC_AIGIS:
                return 0x130;
            case PC_MITSURU:
                return 0x188;
            case PC_JUNPEI:
                return 0x1d1;
            case PC_AKIHIKO:
                return 0x21a;
            case PC_KEN:
                return 0x263;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x49d;
                }
                return 0x2a4;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        case ELEMENT_DARK:
            switch (unit->charId)
            {
            case PC_YUKARI:
                return 0xd3;
            case PC_AIGIS:
                return 0x131;
            case PC_MITSURU:
                return 0x189;
            case PC_JUNPEI:
                return 0x1d2;
            case PC_AKIHIKO:
                return 0x21b;
            case PC_KEN:
                return 0x264;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != SCENARIO_MODE_JOURNEY)
                {
                    return 0x49e;
                }
                return 0x2a5;
            case PC_KOROMARU:
                return 0xffffffff;
            }
            break;
        }

    return 0xffffffff;
}















/* Removing this loses btlTargetGetGenusMask (MATCH nd0 -> MISMATCH nd28) - measured W161. */


















#ifndef false
#endif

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



































// Retail VA range: 0x002d9aa0-0x002d9b1f (128 bytes)

// Retail VA range: 0x002d9b20-0x002d9bdf (192 bytes)

// Retail VA range: 0x002d9be0-0x002d9c9f (192 bytes)

// Retail VA range: 0x002d9ca0-0x002d9d5f (192 bytes)

// Retail VA range: 0x002d9d60-0x002d9d6f (16 bytes)









/* Caveats:
 * - gBtl, (-0.7f), and gBtlObstacleCornerDirs are raw retail globals; no stable named API was established.
 * - FUN_002d2470, btlTargetIsLinkBlocked, and FUN_004C6B20 are raw helper declarations; FUN_004C6B20 is the retail 2-D normalize helper.
 */


















/* Removing this loses btlActionAnyTargetResultHasStumble (MATCH nd0 -> MISMATCH nd1) - measured W161. */





/* Retail initializes the target-loop result state before dispatch.
 * Keep these aggregate values live across each target's slot loop.
 * The original reconstruction left successfulTargets/finalFlags indeterminate.
 * Retail also selects the nonnegative HP path before the negative callback.
 * This source follows that state transition order intentionally.
 */





/* Required existing declarations/notes:
 * - gBtl is the battle-global base; gBtlSkillTable is the 0x2c-byte
 *   attack/effect table, gBtlEnemyDataTable is the 0x3e-byte character table, and
 *   gBtlWeaponTable is the weapon-type x three-column scale table.
 * - btlTargetGetHitReactionAnimId is the preceding target-slot helper.  All other raw FUN_/DAT_
 *   names above remain unnamed because no canonical public API was established.
 */



























/* Voice selector 16. */
/* Select the healer's cue, not the recipient's. The scenario distinguishes Shinjiro from Metis; return -1 for
 * non-PCs and unmapped IDs. */
// FUN_002E1BF0
u32 btlVoiceSelectHealOther(BtlAction* action)
{
  u32 result;
  BtlUnit* unit;

  unit = action->unit;
  if (unit->genus != UNIT_GENUS_PC) {
    result = 0xffffffff;
  } else {
    switch (unit->charId) {
    case PC_YUKARI:
      result = 0x9a;
      break;
    case PC_AIGIS:
      result = 0xea;
      break;
    case PC_MITSURU:
      result = 0x150;
      break;
    case PC_JUNPEI:
      result = 0x199;
      break;
    case PC_AKIHIKO:
      result = 0x1e2;
      break;
    case PC_KEN:
      result = 0x22b;
      break;
    case PC_SHINJIRO_OR_METIS:
      result = datGetScenarioMode() != 0 ? 0x465 : 0x274;
      break;
    case PC_KOROMARU:
      result = 0x2b5;
      break;
    default:
      result = 0xffffffff;
    }
  }
  return result;
}

/* For the hero's heal response the caller passes the first target, not necessarily the one that gained HP. Return
 * that PC's cue or -1 if unmapped; Aigis varies by event flag. */
// FUN_002E1CD0
u32 btlVoiceSelectHealed(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0x9b;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0xec : 0xeb;
        break;
    case PC_MITSURU:
        soundId = 0x151;
        break;
    case PC_JUNPEI:
        soundId = 0x19a;
        break;
    case PC_AKIHIKO:
        soundId = 0x1e3;
        break;
    case PC_KEN:
        soundId = 0x22c;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x466 : 0x275;
        break;
    case PC_KOROMARU:
        soundId = 0x2b6;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}

/* Both slightly sick and sick transitions request this same PC cue. Aigis varies by event flag, Shinjiro/Metis by
 * scenario; unsupported speakers return -1. */
// Provisional name: 'ConditionSick': post-battle condition check; the requesting caller is not constant
// FUN_002E1DF0
u32 btlVoiceSelectConditionSick(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0x96;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0xe3 : 0xe2;
        break;
    case PC_MITSURU:
        soundId = 0x14c;
        break;
    case PC_JUNPEI:
        soundId = 0x195;
        break;
    case PC_AKIHIKO:
        soundId = 0x1de;
        break;
    case PC_KEN:
        soundId = 0x227;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x461 : 0x270;
        break;
    case PC_KOROMARU:
        soundId = 0x2b1;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}
/* Return the newly tired PC's cue without retesting condition. Aigis uses her event flag and Shinjiro/Metis the
 * scenario; return -1 for an unsupported speaker. */
// Provisional name: 'ConditionTired': post-battle condition check; ran 3 flips at bact=31:END
// FUN_002E1F10
u32 btlVoiceSelectConditionTired(BtlAction* action)
{
    u32 soundId;
    s32 flagSet;

    if (action->unit->genus != UNIT_GENUS_PC) {
        return 0xffffffff;
    }

    switch (action->unit->charId) {
    case PC_YUKARI:
        soundId = 0x98;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1) {
            flagSet = 0;
        } else {
            flagSet = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        }
        soundId = (flagSet != 0) ? 0xe7 : 0xe6;
        break;
    case PC_MITSURU:
        soundId = 0x14e;
        break;
    case PC_JUNPEI:
        soundId = 0x197;
        break;
    case PC_AKIHIKO:
        soundId = 0x1e0;
        break;
    case PC_KEN:
        soundId = 0x229;
        break;
    case PC_SHINJIRO_OR_METIS:
        flagSet = datGetScenarioMode();
        soundId = (flagSet != 0) ? 0x463 : 0x272;
        break;
    case PC_KOROMARU:
        soundId = 0x2b3;
        break;
    default:
        soundId = 0xffffffff;
    }

    return soundId;
}

/* Choose the arriving PC's cue before the reinforcement event. Use the scenario for the shared Shinjiro/Metis ID
 * and return -1 for non-PCs or unlisted IDs. */
// FUN_002E2030
u32 btlVoiceSelectReinforce(BtlAction* action)
{
  u32 result;
  BtlUnit* unit;

  unit = action->unit;
  if (unit->genus != UNIT_GENUS_PC) {
    result = 0xffffffff;
  } else {
    switch (unit->charId) {
    case PC_YUKARI:
      result = 0x95;
      break;
    case PC_AIGIS:
      result = 0xe1;
      break;
    case PC_MITSURU:
      result = 0x14b;
      break;
    case PC_JUNPEI:
      result = 0x194;
      break;
    case PC_AKIHIKO:
      result = 0x1dd;
      break;
    case PC_KEN:
      result = 0x226;
      break;
    case PC_SHINJIRO_OR_METIS:
      result = datGetScenarioMode() != 0 ? 0x460 : 0x26f;
      break;
    case PC_KOROMARU:
      result = 0x2b0;
      break;
    default:
      result = 0xffffffff;
    }
  }
  return result;
}

/* Voice selector 21. */
/* For a PC's cast message, draw one random cue from nine in scenario 0 or eight otherwise, regardless of character
 * ID. Non-PCs return -1 without rolling. */
// Provisional name: 'StartCast': cast-message-time cue; never ran
// FUN_002E2110
u32 btlVoiceSelectStartCast(BtlAction* action)
{
    BtlUnit* unit = action->unit;

    if (unit->genus != UNIT_GENUS_PC)
    {
        return 0xffffffff;
    }

    if (datGetScenarioMode() == 0)
    {
        switch (effMiscRand(0) % 9)
        {
        case 0: return 0x137;
        case 1: return 0x138;
        case 2: return 0x139;
        case 3: return 0x13a;
        case 4: return 0x13b;
        case 5: return 0x13c;
        case 6: return 0x13d;
        case 7: return 0x13e;
        case 8: return 0x13f;
        }
    }
    else
    {
        switch (effMiscRand(0) & 7)
        {
        case 0: return 0x4a4;
        case 1: return 0x4a5;
        case 2: return 0x4a6;
        case 3: return 0x4a7;
        case 4: return 0x4a8;
        case 5: return 0x4a9;
        case 6: return 0x4aa;
        case 7: return 0x4ab;
        }
    }

    return 0xffffffff;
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
 *   datCalcIsDiaOrMediaSkill, btlSoundArmRecordRequest, btlSoundStopRecord, btlGetPreloadTarget, btlSetPreloadTarget,
 *   datUnitIsGenusDefeated, btlGetEncountId, itfMesRecordCount, fclMiscSetBmdSource,
 *   fclMiscQueueRequest, fclMiscGetRecordCount, btlOrderContainsAction2, btlOrderAppendAction2,
 *   btlActionCreateWithUnit, bpRootRebuildPartyPanels, and the recursive btlSoundRequestRecord/btlActionArmTurnTimer.
 * - btlActionArmTurnTimer intentionally leaves threshold unchanged when both 0x140
 *   and 0x141 are clear, matching retail's uninitialized saved-register path;
 *   normal retail call paths select one of those flags.
 */

/* Removing this loses btlSupportClearBadStatusTurns (MATCH nd0 -> MISMATCH nd52) - measured W161. */
/* Voice selector 22. */
/* On the overheat request, return -1 for a non-PC. Otherwise roll once among five cues starting at 0x140 in
 * scenario 0 or 0x4ac in the other scenario. */
// Provisional name: 'BadOverheat': cue on overheat; never ran
// FUN_002E22A0
u32 btlVoiceSelectBadOverheat(BtlAction* action)
{
  u32 roll;
  u32 flagSet;

  if (action->unit->genus != '\0') {
    return 0xffffffff;
  }

  flagSet = datGetScenarioMode();
  if (flagSet == 0) {
    roll = effMiscRand(0);
    switch (roll % 5) {
    case 0:
      return 0x140;
    case 1:
      return 0x141;
    case 2:
      return 0x142;
    case 3:
      return 0x143;
    case 4:
      return 0x144;
    default:
      break;
    }
  } else {
    roll = effMiscRand(0);
    switch (roll % 5) {
    case 0:
      return 0x4ac;
    case 1:
      return 0x4ad;
    case 2:
      return 0x4ae;
    case 3:
      return 0x4af;
    case 4:
      return 0x4b0;
    default:
      break;
    }
  }
  return 0xffffffff;
}
/* Voice line at a formation change. */
// FUN_002E2410
u32 btlVoiceSelectChangeFormation(BtlAction* action)
{
  BtlAction* it;
  BtlUnit* unit;
  u32 count;
  u32 busy;
  BtlAction* candidates[12];

  if (action->unit->genus != UNIT_GENUS_PC) {
    return 0xffffffff;
  }
  count = 0;
  for (it = gBtl->actionList.tail; it != 0; it = it->prev) {
    if ((it->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
      continue;
    }
    unit = it->unit;
    if (unit->genus != UNIT_GENUS_PC) {
      continue;
    }
    if (gBtl->actionList.head == it) {
      continue;
    }
    if (action == it) {
      continue;
    }
    busy = datCalcIsDead(unit->datUnit, 0);
    if (busy != 0) {
      continue;
    }
    busy = datCalcChkBadStatus(unit->datUnit,
                               (UNIT_BADSTATUS_CHARM | UNIT_BADSTATUS_DIZZY | UNIT_BADSTATUS_RAGE |
                                UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_ORGIA |
                                UNIT_BADSTATUS_OVERHEAT | UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN));
    if (busy != 0) {
      continue;
    }
    if (unit->charId == PC_KOROMARU) {
      continue;
    }
    candidates[count & 0xffff] = it;
    count = count + 1 & 0xffff;
  }
  if ((u16)count == 0) {
    return 0xffffffff;
  }
  it = candidates[datCalcRand((u16)count)];
  return btlVoiceSelectEnemiesLeft(it, 0, 0);
}
/* Voice selector 24. */
/* Return -1 if H_Snd_IsChannelPlaying(4) returns 1 or the speaker is not Yukari or Aigis on the PC side. Yukari
 * gets 0xd7 for a roll of 50 or more, 0xd8 otherwise; Aigis always gets 0x136. */
// FUN_002E2560
u32 btlVoiceSelectAttackMiss(BtlAction* action)
{
  u32 result;
  BtlUnit* unit;

  if (H_Snd_IsChannelPlaying(4) == 1) {
    result = 0xffffffff;
  } else {
    unit = action->unit;
    if (unit->genus != UNIT_GENUS_PC) {
      result = 0xffffffff;
    } else {
      switch (unit->charId) {
      case PC_YUKARI:
        result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 50 ? 0xd7 : 0xd8;
        break;
      case PC_AIGIS:
        result = 0x136;
        break;
      default:
        result = 0xffffffff;
        break;
      }
    }
  }
  return result;
}
// Residual: retail jumps from the genus test straight into the switch default (one shared default store); no structured form emits that shared exit, so matching needs a jump into the switch (banned).
// FUN_002E2630
u32 btlVoiceSelectPersonaChange(BtlAction* action)
{
  BtlUnit* unit;
  unit = action->unit;
  if (unit->genus == UNIT_GENUS_EC) {
    switch (unit->charId) {
    case CHAR_ELIZABETH:
      return 0x33c;
    }
  }
  return 0xffffffff;
}

/* Voice selector 26: for a party unit whose tactic is not STAND_BY, per character the sound id of the wait line
 * (Yukari picks randomly between two). */
// FUN_002E2680
u32 btlVoiceSelectWait(BtlAction* action)
{
    u32 result;
    s32 flagResult;
    BtlUnit* unit;
    DatUnit* record;
    unit = action->unit;
    if (unit->genus != UNIT_GENUS_PC)
    {
        return 0xffffffff;
    }
    record = unit->datUnit;
    if (record == 0)
    {
        return 0xffffffff;
    }
    if (record->aiTactic == AI_TACTIC_STAND_BY)
    {
        return 0xffffffff;
    }
    switch (unit->charId)
    {
    case PC_YUKARI:
        result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x443 : 0x444;
        break;
    case PC_AIGIS:
        if (gBtlCharEventFlagIds[PC_AIGIS] == -1)
            flagResult = 0;
        else
            flagResult = datGetFlag(gBtlCharEventFlagIds[PC_AIGIS]);
        if (flagResult != 0)
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x449 : 0x44a;
        else
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x447 : 0x448;
        break;
    case PC_MITSURU:
        result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x44d : 0x44e;
        break;
    case PC_JUNPEI:
        result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x451 : 0x452;
        break;
    case PC_AKIHIKO:
        result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x453 : 0x454;
        break;
    case PC_KEN:
        result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x459 : 0x45a;
        break;
    case PC_SHINJIRO_OR_METIS:
        if (datGetScenarioMode() == 0)
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x45b : 0x45c;
        else
            result = (u32)datCalcRand(DATCALC_RAND_PERCENT) >= 0x32 ? 0x4b3 : 0x4b4;
        break;
    case PC_KOROMARU:
        result = 0xffffffff;
        break;
    default:
        result = 0xffffffff;
        break;
    }
    return result;
}

/* Removing this loses btlSoundReset (MATCH nd0 -> MISMATCH nd64) - measured W161. */
// FUN_002E2920
u32 btlVoiceUpdateLoadPacket(void* workData)
{
    BtlSoundWaitWork* work = workData;
    void* buffer;
    KwlnTask* handle;

    if (work->state == 0)
    {
        if (gBtlVoiceFirstAfsLoaded == 0)
        {
            buffer = RwMalloc(0xacc, rwMEMHINTDUR_GLOBAL);
            gBtl->voicePlayback.buffer = buffer;
            handle = H_Snd_CreateStreamTask(
                gBtl->btlTask,
                gBtl->voicePlayback.bank,
                gBtl->voicePlayback.buffer,
                4, HSND_AFS_MAJOR_BATTLE_VOICE, 1);
            work->streamTask = handle;
        }
        else
        {
            work->streamTask = NULL;
        }
        work->state = 1;
    }
    if (work->streamTask != NULL) {
        if (H_Snd_StreamTaskIsFinished(work->streamTask) != 0) {
            gBtl->voicePlayback.flags |= BTLVOICE_PLAYBACK_PLAYING;
            return 1;
        }
    } else {
        gBtl->voicePlayback.flags |= BTLVOICE_PLAYBACK_PLAYING;
        return 1;
    }
    return 0;
}
// FUN_002E2A10
BtlPacket* btlVoiceCreateLoadPacket(void)
{
    BtlPacket* packet;
    BtlSoundWaitWork* work;

    packet = btlPacketCreate(BTLVOICE_PACKET_LOAD, 8);
    packet->flags &= ~BTLPACKET_FLAG_AUTO_DESTROY;
    packet->updateFunc = btlVoiceUpdateLoadPacket;
    work = (BtlSoundWaitWork*)packet->workData;
    work->streamTask = NULL;
    work->state = 0;
    return packet;
}

/* Update of the voice request packet: waits for the voice playback to be free and the action to be active, calls the
 * selector gBtlVoiceSelectors[index](action, arg0, arg1) and starts the voice id it returns (-1 = none) on the
 * playback bank. */
// FUN_002E2A60
u32 btlVoiceUpdateRequestPacket(void* workData)
{
  BtlVoiceRequest* request = workData;
  BtlAction* action;
  u32 voice;
  s32 status;
  if ((gBtl->voicePlayback.flags & BTLVOICE_PLAYBACK_PLAYING) == 0) {
    return 1;
  }
  action = request->action;
  if (request->state == 0) {
    if ((action != 0) && ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)) {
      return 1;
    }
    voice = gBtlVoiceSelectors[request->index]
             (action,request->arg0,request->arg1);
    if (voice == 0xffffffff) {
      return 1;
    }
    H_Snd_StartAfsTrack(gBtl->voicePlayback.bank,4,(u16)voice);
    request->state = 1;
  }
  else {
    status = H_Snd_IsChannelPlaying(4);
    if (status != 1) {
      if ((action != 0) && ((action->unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)) {
        action->unit->mdl->runtimeData.cueState.owner.flags |= MDL_CUE_OWNER_ENABLE_START_IDS;
      }
      return 1;
    }
  }
  if (((request->state == 1) && (action != 0)) && ((action->unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0))
  {
    action->unit->mdl->runtimeData.cueState.owner.flags &= (u16)~MDL_CUE_OWNER_ENABLE_START_IDS;
  }
  return 0;
}



















/* Retail formation reference recovery, retained NONMATCHING until codegen cleanup. */


#ifndef CONCAT44
#endif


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


















/* Removing this loses btlAICommandScriptFindHighestLevelOppUnitId (MATCH nd0 -> MISMATCH nd263) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma opt_rebuildconditionals reset




















/* W322 probe: btlAICommandScriptFindLowestHpPcInRangeUnitId with opt_loop_invariants on improved normalized_diff 190 -> 188 (object 472/480). */
