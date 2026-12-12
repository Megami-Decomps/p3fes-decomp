#ifndef BTL_EFFICACY_H
#define BTL_EFFICACY_H

#include "Utils.h"
#include "Battle/battle.h"

/* The file poll can fall through both remaining stages in the same update. */
typedef enum BtlTargetCdState
{
    BTL_TARGET_CD_WAIT_FILE = 2,
    BTL_TARGET_CD_MARK_BANK = 3,
    BTL_TARGET_CD_READY = 4,
} BtlTargetCdState;

/* Command to voice bank mapping in btlEfficacyGetResultIndexForNyxSceneCue. */
typedef enum BtlNyxSceneCue
{
    BTL_NYX_CUE_BANK_2 = 0x1cf,
    BTL_NYX_CUE_BANK_3 = 0x1d0,
    BTL_NYX_CUE_BANK_4 = 0x1d1,
    BTL_NYX_CUE_BANK_5 = 0x1d2,
    BTL_NYX_CUE_BANK_7 = 0x1d3,
    BTL_NYX_CUE_BANK_8 = 0x1d4,
    BTL_NYX_CUE_BANK_9 = 0x1d5,
    BTL_NYX_CUE_BANK_10 = 0x1d6,
    BTL_NYX_CUE_BANK_6 = 0x1d7
} BtlNyxSceneCue;

/* Direct support voice record indices, not BtlSoundEvent selectors. */
typedef enum BtlSoundRecord
{
    BTLSOUND_RECORD_ONE_ENEMY_LEFT_PRAISE = 0x17,
    BTLSOUND_RECORD_CHARIOT_JUSTICE_SPLIT = 0x1f,
    BTLSOUND_RECORD_WHEEL_FIRST = 0x26,
    BTLSOUND_RECORD_WHEEL_171 = 0x28,
    BTLSOUND_RECORD_WHEEL_172 = 0x29,
    BTLSOUND_RECORD_HANGED_MAN_IN_REACH = 0x31,
    BTLSOUND_RECORD_ANALYZE_START = 0x87,
    BTLSOUND_RECORD_ANALYZE_EMPRESS_EMPEROR = 0x88,
    BTLSOUND_RECORD_ORACLE_REQUEST = 0xaf,
    BTLSOUND_RECORD_ORACLE_UNAVAILABLE = 0xb0,
    BTLSOUND_RECORD_REQUEST_HELP = 0xb8,
    BTLSOUND_RECORD_HELP_TOO_FAR = 0xbc,
    BTLSOUND_RECORD_HELP_IN_BATTLE = 0xbd,
    BTLSOUND_RECORD_HELP_UNCONSCIOUS = 0xbe,
    BTLSOUND_RECORD_EREBUS_ATTACK_STOPPED = 0x1de
} BtlSoundRecord;

/* Flags passed with a voice request, separate from its record ID. */
typedef enum BtlSoundRequestFlag
{
    BTLSOUND_REQUEST_WAIT = 0x1,
    BTLSOUND_REQUEST_INTERRUPT = 0x2
} BtlSoundRequestFlag;

// Sound-record selector indices at 0x006978f0, used by btlSoundRequestRecord.
// 8, 9, 16-18, and 31 stay numeric until a battle trace ties each request to its cue or scene.
typedef enum
{
    BTLSOUND_EVENT_BATTLE_START = 0,
    BTLSOUND_EVENT_AUTO = 1,
    BTLSOUND_EVENT_ESCAPE_FAILED = 2, // Provisional name: btlActionUpdateStateEscape requests it on failure; the recorded line is not decoded.
    BTLSOUND_EVENT_ESCAPE = 3,
    BTLSOUND_EVENT_ENEMIES_ONE_TO_FOUR = 4, // Provisional name: The selector counts enemies; the resulting escape line is not confirmed.
    BTLSOUND_EVENT_ENEMIES_TWO_TO_FIVE = 5, // Provisional name: The selector counts enemies; the resulting summon line is not confirmed.
    BTLSOUND_EVENT_REINFORCE = 6,
    BTLSOUND_EVENT_REINFORCE_PICK = 7,
    BTLSOUND_EVENT_ANALYZE = 10,
    BTLSOUND_EVENT_ASSIST = 11,
    BTLSOUND_EVENT_ORACLE_A = 12,
    BTLSOUND_EVENT_ORACLE_B = 13,
    BTLSOUND_EVENT_WIN = 15,
    BTLSOUND_EVENT_LEADER_DOWN = 19,
    BTLSOUND_EVENT_BAD = 20,
    BTLSOUND_EVENT_BAD_LEADER = 21,
    BTLSOUND_EVENT_ENEMIES_LEFT = 22, // Provisional name: The attack/skill paths request it; the cue and its exact trigger are not confirmed.
    BTLSOUND_EVENT_KNOCK_DOWN = 23,
    BTLSOUND_EVENT_MISS = 24,
    BTLSOUND_EVENT_LOW_HP = 26,
    BTLSOUND_EVENT_PARTY_DEATH = 27,
    BTLSOUND_EVENT_OVERHEAT = 28,
    BTLSOUND_EVENT_COMMAND_IDLE = 29, // Provisional name: btlActionInitStateCommand requests it; the recorded line is not decoded.
    BTLSOUND_EVENT_CHARM = 30,
    BTLSOUND_EVENT_DIRECT_RECORD = 0x20, // gBtlSoundEventSelectors has no entry for it (NULL in retail): the caller's own record is played directly
} BtlSoundEvent;

int btlEfficacyGetResultIndexForOneToFourEnemies(void);
int btlEfficacyGetResultIndexForTwoToFiveEnemies(void);
void btlEfficacyReset(void);
void btlSoundUpdateRecords(void);
BtlPacket* btlTargetCreateTargetPacket(BtlAction* action, u16 eventId, u32 argument, u32 extraArgument, u32 flags);
void btlSetPreloadTarget(u32 first);
void btlActionArmTurnTimer(u16 slot);
void btlSoundStopRecord(void);
void btlActionDisarmTurnTimer(u32 slot);
u32 btlActionGetReinforcementRosterState(void);
u32 btlSoundArmRecordRequest(u16 first, u32 second);
u32 btlGetPreloadTarget(void);
s32 btlSoundRequestRecord(BtlAction* action, u16 eventId, s32 eventArgument, s32 eventArgument2, s32 flags);
u32 btlActionIsTurnTimerRunning(u32 slot);
BtlPacket* btlTargetCreateSimplePacket(u16 command, u32 param);
void btlTargetAddEnemyRewards(BtlAction *action);
void btlActionUpdateTurnTimers(u32 advance);

#endif
