#ifndef BTL_EFFICACY_H
#define BTL_EFFICACY_H

#include "Utils.h"
#include "Battle/battle.h"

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
