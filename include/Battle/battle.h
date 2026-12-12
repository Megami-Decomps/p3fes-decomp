#ifndef BATTLE_H
#define BATTLE_H

#include "Battle/btlMain.h"
#include "Battle/btlStartInfo.h"
#include "Battle/btlOrder.h"
#include "Battle/btlPacket.h"
#include "Battle/btlCamera.h"
#include "Battle/btlTarget.h"
#include "Battle/btlFormation.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/encountIds.h"
#include "rw/rwplcore.h"

#define BTL_FLAG_ACTIVE     (1 << 0)  // 0x01. Currently in a battle. Destroy 'battle' task if not set
#define BTL_FLAG_UNK04      (1 << 2)  // 0x04
#define BTL_FLAG_UNK08      (1 << 3)  // 0x08. Part of the default flag word btlCreate stores at battle start and never cleared (btlOrder tests it)
#define BTL_FLAG_APPLY_HP_SP 0x10
#define BTL_FLAG_APPLY_STATUS 0x20
#define BTL_FLAG_ACTION_NAME_BANNERS 0x200
#define BTL_FLAG_SHOW_RESULT 0x400
#define BTL_FLAG_REVIVAL_OFFER 0x800000
#define BTL_FLAG_COMBO_ATTACKS 0x4000000
#define BTL_FLAG_UNK40      (1 << 6)  // 0x40
#define BTL_FLAG_UNK8000    (1 << 15) // 0x8000
#define BTL_FLAG_MULTIENEMY (1 << 16) // 0x10000. More than one enemy in the battle
#define BTL_FLAG_EXIT       (1 << 27) // 0x8000000

// Battle.flags (not flags2); used by the battle state, light and boss-scene updates.
typedef enum
{
    BTL_FLAG_LIGHT_OVERRIDE = 0x2,
    BTL_FLAG_ENDING = 0x80,
    BTL_FLAG_AUTO_BATTLE = 0x2000, // Provisional name: Rush toggles this bit; whether other auto-battle modes use it is unclear.
    BTL_FLAG_ORDER_VIEW = 0x20000, // The turn-order view is open (R1 held in the command / target states: command panels suspended, camera state ORDER)
    BTL_FLAG_EFFECT_FORMATIONS_LOADED = 0x40000, // The 0x3c effect formation slots are allocated (btlEffectUpdateLoadPacket sets it, btlEffectReleaseFormationSlots clears it)
    BTL_FLAG_80000 = 0x80000, // Trace set/clear across btlMain and boss scenes to distinguish a shared pause from scene-specific gating.
    BTL_FLAG_INTRO_EFFECT_PENDING = 0x100000, // The opening effect of the panel has to run (btlMainInitStateUnitCreate sets it, btlMainUpdateStateUnitLoad clears it after the fade)
    BTL_FLAG_BOSS_BATTLE = 0x200000,
    BTL_FLAG_RESET_PENDING = 0x400000, // Battle.pendingResetFlags has to be flushed (btlActionFlushPendingResets queues the resets and clears it)
} BtlFlag;

#define BTL_FLAG2_UNK04 (1 << 2) // 0x04
#define BTL_FLAG2_UNK08 (1 << 3) // 0x08
#define BTL_FLAG2_LIST_MENU_OPEN (1 << 25) // 0x2000000. A list menu (skill / item / persona) is open: btlEffect's menu records draw and take input while it is set
#define BTL_FLAG2_LOOSE_EFFECT_FILES 0x4000000

// Battle.pendingResetFlags: resets btlActionFlushPendingResets turns into one packet each at the start of the next action state.
typedef enum
{
    BTL_RESET_UNIT_IDLE = 0x1,     // btlUnitCreateReturnToIdleAnimPacket for every live unit
    BTL_RESET_FORMATION = 0x2,     // btlFormationCreateResetPacket
    BTL_RESET_CAMERA = 0x4,        // camera state RESET
    BTL_RESET_CROSSFADE = 0x8,     // btlEffectCreateCrossfadePacket
    BTL_RESET_UNIT_FADE_IN = 0x10, // btlMainCreateUnitFadeInPacket
    BTL_RESET_LOOKAT_OFF = 0x20,   // look-at deactivate packets
} BtlResetFlag;

// Battle.scriptFlags: boss / voice scene state, set per encounter by btlBossInitEncounter.
typedef enum
{
    BTL_SCRIPT_FLAG_BOSS_START = 0x1,       // A boss intro runs at the start (btlMainInitStateStart: btlFadeStart(3), btlBossStart); the default entry fade and the shadow formation intro are skipped
    BTL_SCRIPT_FLAG_ENEMY_DEAD_SCENE = 0x2, // The last enemy's death plays a scripted scene (BTL_STATE_ENEMYDEAD) instead of the plain win
    BTL_SCRIPT_FLAG_KEEP_OTHER_UNITS = 0x8, // Units that are neither user nor target stay visible during skills (btlMainUpdateOtherUnitsFadeOutPacket returns at once)
    BTL_SCRIPT_FLAG_BOSS_CAMERAS = 0x10,    // btlBossGetCameraStateEntry may override the camera (set together with Battle.bossCameraSet)
    BTL_SCRIPT_FLAG_NO_ONE_MORE_POPUP = 0x20,
} BtlScriptFlag;

// Battle.resultBonusFlags: bonus conditions reached, set per defeated enemy by btlTargetAddEnemyRewards; on a win btlMainInitStateEnd turns the bits into script flags 0x1001..0x1004.
typedef enum
{
    BTL_RESULT_BONUS_KILLED_REAPER = 0x1, // Enemy 0xc1, the Reaper, was defeated
    BTL_RESULT_BONUS_KILLED_0C2 = 0x2,
    BTL_RESULT_BONUS_KILLED_0C3 = 0x4,
    BTL_RESULT_BONUS_KILLED_0C4 = 0x8,
} BtlResultBonus;

// Battle.soundRecordFlags
typedef enum
{
    BTL_SOUNDRECORD_PLAYING = 0x1, // A record of the loaded sound bank is playing
} BtlSoundRecordFlag;

// Battle.endMode: how the battle ended (btlCheckBattleEnd sets it; btlMainUpdateStateAction switches on it)
typedef enum
{
    BTL_END_NONE = 0,
    BTL_END_WON = 1,     // No enemy is alive
    BTL_END_LOST = 2,    // The party is wiped (btlCanReviveOnDefeat decides between the revival offer and the game over)
    BTL_END_ESCAPED = 3, // The party escaped: the battle ends without rewards
} BtlEndMode;

// BtlEncountTable.flags; btlSoundRequestRecord tests the voice suppression bits.
typedef enum
{
    BTLENCOUNT_FLAG_ENEMY_MAY_ESCAPE = 0x1, // The AI condition ESCAPE (btlCond_ESCAPE) lets the enemies flee
    BTLENCOUNT_FLAG_NO_SHUFFLE_TIME = 0x2,  // Skips the Shuffle Time chance roll (btlTargetRollShuffleTime)
    BTLENCOUNT_FLAG_FORCE_SHUFFLE_TIME = 0x4, // Forces it
    BTLENCOUNT_FLAG_NO_OPENING_SIDE = 0x8,  // btlTargetGetOpeningSide returns 0: plain turn order
    BTLENCOUNT_FLAG_ENEMY_FIRST = 0x10,     // btlTargetGetOpeningSide returns 2: the enemies take the first turn
    BTLENCOUNT_FLAG_20 = 0x20, // Trace a BF branch consuming btlScrCmdGetEncounterFlag20 to identify the bit.
    BTLENCOUNT_FLAG_200 = 0x200, // Compare opening-panel behavior for otherwise equivalent encounter rows.
    BTLENCOUNT_FLAG_NO_SUPPORT_VOICE = 0x400,
    BTLENCOUNT_FLAG_PARTY_FIRST = 0x800,    // btlTargetGetOpeningSide returns 1: the party takes the first turn
    BTLENCOUNT_FLAG_1000 = 0x1000, // Identify the record-header field tested by btlSoundRequestRecord to decode this filter.
} BtlEncountFlag;
#define BTLENCOUNT_FLAG_IGNORE_EXP_LEVEL_DIFFERENCE 0x80
#define BTLENCOUNT_FLAG_NO_OPENING_DISTRESS 0x100

#define BTL_UIDMAX  0x3FFFFFFFFFFFFFFF

#define BTL_MAXACTIONS 12

typedef struct KwlnTask KwlnTask;
typedef struct HCdvd HCdvd;
typedef struct BtlAction BtlAction;
typedef struct BtlUnit BtlUnit;
typedef struct BtlPacket BtlPacket;

// 8 bytes
typedef struct BtlActionList
{
    BtlAction* head; // 0x00
    BtlAction* tail; // 0x04
} BtlActionList;

// 8 bytes
typedef struct BtlUnitList
{
    BtlUnit* head; // 0x00
    BtlUnit* tail; // 0x04
} BtlUnitList;

// 8 bytes
typedef struct BtlPacketList
{
    BtlPacket* tail; // 0x00
    BtlPacket* head; // 0x04
} BtlPacketList;

// 48 bytes
typedef struct BtlLightSet
{
    RwRGBAReal ambient;     // 0x00
    RwRGBAReal directional; // 0x10
    RtQuat direction;       // 0x20
} BtlLightSet;

// 8 bytes
typedef struct BtlResultReward
{
    u16 personaId; // 0x00
    u8 unkData[0x02];
    u32 count;     // 0x04
} BtlResultReward;

// 68 bytes
typedef struct BtlResult
{
    u32 flags;                  // 0x00
    BtlResultReward rewards[3]; // 0x04
    u32 rewardCount;            // 0x1c
    u32 baseExperience;         // 0x20. Base experience of the enemies defeated so far (btlTargetAddEnemyRewards adds the enemy's experience times the experience scale); br_root copies it into BrRootWork.baseExperience
    u16 aliveIds[4];            // 0x24
    u32 aliveCount;             // 0x2c
    u32 unitCount;              // 0x30
    u32 maxLevel;               // 0x34. Highest defeated enemy level
    u32 levelSum;               // 0x38. Divided by the kill count at the end
    u32 encountId;              // 0x3c. Encounter id of the battle (btlMainUpdateStateAction stores btlGetEncountId()); the result screen uses it as reward category and card request code
    u32 killCount;              // 0x40
} BtlResult;

// 4 bytes. Per-encounter boss state: a formation object for some encounters, a counter, flag or unit for others (which one is
// selected by the encounter id, startInfo.enmUnits->encountId)
typedef union BtlBossSlot /* tagged: startInfo */
{
    void* object;
    u32 value;
    s32 state;
    u16 count;
    s16 shortValue;
    BtlUnit* unit; // Slot 1 in the boss voice scenes: the unit they follow
    struct BtlFormationState* formation; // Slots 0-2 of the Elizabeth/Margaret encounters: the boss formations (btlBossGetSkillFormationSlots copies all three out)
} BtlBossSlot;

// 8 bytes. Slots 0 and 1 of Battle.preloadSlots hold a sound-bank record request (the names fit those two; slot 2 is reused, see there)
typedef struct BtlPreloadSlot
{
    u32 id;     // 0x00. Record index in the sound bank's entry table (btlSoundUpdateRecordRequest)
    s16 slot;   // 0x04. Effect id the record was requested for (btlSoundRequestRecord compares it with its effectId)
    s16 delayFrames; // 0x06. Delay frames, used by preloadSlots[2] only: btlSoundRequestRecord sets 2 or 0, btlSoundUpdateRecordRequest counts it down
} BtlPreloadSlot;

// 4 bytes. Elapsed/limit pair of one of the three timer slots
typedef struct BtlTimerSlot
{
    u16 elapsed;   // 0x00
    u16 threshold; // 0x02
} BtlTimerSlot;

// 6 bytes. One queued battle sound request; both ids are -1 when the slot is free.
typedef struct BtlSoundSlot
{
    s16 soundId; // 0x00
    s16 param;   // 0x02
    s8 age;      // 0x04. Frames since the request was queued, -1 when idle
    u8 pad_0005;   // 0x05
} BtlSoundSlot;

// 100 bytes
typedef struct BtlSoundState
{
    u16 nextHitCueSlot;             // 0x00. Next bank-2 cue slot for an ordinary hit (5..8). Resets to 5 and wraps at 9.
    s8 age;               // 0x02. Frames since the last request, -1 when idle
    u8 pad_0003;            // 0x03
    BtlSoundSlot slot[16]; // 0x04
} BtlSoundState;

// 52 bytes. Camera move between two look-at poses, played in frames at 30 fps.
typedef struct BtlBossCameraKey
{
    s16 duration;     // 0x00
    u8 pad_0002[2];
    RwV3d startPos;   // 0x04
    RwV3d startAt;    // 0x10
    RwV3d endPos;     // 0x1c
    RwV3d endAt;      // 0x28
} BtlBossCameraKey;

// 24 bytes. Position and look-at vectors the boss voice overlay curves between.
typedef struct BtlBossVoicePose
{
    RwV3d position; // 0x00
    RwV3d lookAt;   // 0x0c
} BtlBossVoicePose;

// Boss voice script data. Only the camera tables are mapped.
typedef struct BtlBossScript
{
    u8 unk_00[0x04];
    BtlBossCameraKey cameraKeysParty[4][2]; // 0x04. Per party member (BtlUnit::unk_9f0), two variants
    BtlBossCameraKey cameraKeysA[2]; // 0x1a4
    BtlBossCameraKey cameraKeysB[2]; // 0x20c
    BtlBossVoicePose voicePosesUnmarked[2]; // 0x274. Look-at poses when no unit carries the marked status
    BtlBossVoicePose voicePosesMarked[2]; // 0x2a4. The same when one does
    BtlBossVoicePose voicePosesUnit2[2]; // 0x2d4. Look-at poses picked by the voice variant
    BtlBossVoicePose voicePosesUnit1[2]; // 0x304
    BtlBossVoicePose voicePosesOther[2]; // 0x334. Every other unit
    BtlBossVoicePose voicePosesExtra[3]; // 0x364
    BtlBossCameraKey cameraKeyFixed; // 0x3ac
    u8 unused03e0[0x34]; // 0x3e0. Tail of the 0x414-byte boss voice script record after cameraKeyFixed, loaded with the whole record and never read
} BtlBossScript;
typedef char BtlBossScript_size_must_be_0x414[sizeof(BtlBossScript) == 0x414 ? 1 : -1];

// 4 bytes. Which unit currently owns a voice slot: unit genus and DatUnit id.
typedef struct BtlVoiceCharSlot
{
    s8 genus;   // 0x00. -1 when free
    u8 pad_0001;
    u16 id;     // 0x02
} BtlVoiceCharSlot;

// BtlVoicePlayback.flags
typedef enum
{
    BTLVOICE_PLAYBACK_PLAYING = 0x1, // The action voice is playing
} BtlVoicePlaybackFlag;

// BtlVoicePlayback.idFlags
typedef enum
{
    BTLVOICE_PLAYBACK_ID_LOADED = 0x1, // The ID voice finished loading
} BtlVoicePlaybackIdFlag;

// 20 bytes. Playback state of the action voice and of the ID-selected voice packet.
typedef struct BtlVoicePlayback
{
    u16 pad_0000;     // 0x00
    u16 flags;      // 0x02. Bit 0: action voice is playing
    u16 bank;       // 0x04. Initially 3
    u8 pad_0006[2];   // 0x06
    void* buffer;   // 0x08. Heap block of the action voice buffer
    u16 idFlags;    // 0x0c. Bit 0: the ID voice finished loading
    u16 idBank;     // 0x0e. 4 or 5 depending on the voice ID
    void* idBuffer; // 0x10. Heap block of the ID voice buffer
} BtlVoicePlayback;

// 3440 bytes
typedef struct Battle
{
    u8 unkData1[0x0c];
    u32 flags;                                     // 0x0c. See BtlFlag and BTL_FLAG_*
    u32 scriptFlags;                               // 0x10. Voice/boss script state bits: see BtlScriptFlag
    u32 flags2;                                    // 0x14. See BTL_FLAG2_*
    u16 pendingResetFlags;                         // 0x18. Resets still to be queued at the start of the next action state, see BtlResetFlag (btlActionFlushPendingResets turns each bit into one packet, then clears the word): 1 unit idle pose, 2 formation, 4 camera reset, 8 and 0x10 screen colour, 0x20 look-at off
    u16 openingSide;                               // 0x1a. Side that takes the first turn (btlMainInitStateUnitCreate, from btlTargetGetOpeningSide): 0 plain order, 1 party, 2 enemies
    u16 endMode;                                   // 0x1c. See enum 'BtlEndMode'
    u8 unkData2b[0x02];
    BtlCamera camera;                              // 0x20
    BtlActionList actionList;                      // 0x148
    BtlUnitList unitLists[UNIT_GENUS_MAX];         // 0x150
    BtlPacketList packetLists[BTLPACKET_TYPE_MAX]; // 0x170
    BtlEffectNode* effectList;                     // 0x190. Head of the live effect node list
    BtlLightSet lightSets[3];                      // 0x194. Field lights, character lights, and the copy of the character lights
    RwRGBAReal tints[2];                           // 0x224. Field tint, character tint
    u16 fldMajorId;                                // 0x244
    u16 fldMinorId;                                // 0x246
    BtlOrder order;                                // 0x248
    BtlStateWork stateWork;                        // 0x2b4
    BtlTargetObstacle* obstacleList;               // 0x2cc
    BtlTargetNode partyNodes[4];                   // 0x2d0
    BtlTargetNode routeStart;                      // 0x790
    BtlTargetNode routeGoal;                       // 0x8c0
    BtlTargetNode* openList;                       // 0x9f0. Search list, linked through openNext
    BtlTargetNode* closedList;                     // 0x9f4. Linked through closedNext
    BtlTimerSlot turnTimers[3];                    // 0x9f8. Elapsed/threshold counters of the three battle timers (btlActionUpdateTurnTimers, in finished unit turns): slot 0 queues the reinforce action, slot 1 the assist action, slot 2 the analyze action
    u16 turnTimerMask;                             // 0xa04. Bit per timer slot that is running (bit 0 reinforce, 1 assist, 2 analyze)
    u16 reinforceQueued;                           // 0xa06. Only bit 0 is used: a reinforce action queued by timer slot 0 has not started yet (set when btlActionUpdateTurnTimers queues it, cleared by btlActionInitStateReinforce)
    u32 preloadTarget;                             // 0xa08
    u16 preloadCharId;                             // 0xa0c
    u16 pad_0a0e;                                   // 0xa0e
    DatUnitPc* reinforceUnit;                      // 0xa10. Extra unit the reinforce timer (slot 0) picked from startInfo.extraUnits, NULL when none
    u16 soundBank;                                 // 0xa14. Sound bank slot of the loaded battle resource; 6 when idle
    u16 soundRecordFlags;                              // 0xa16. Bit 0: a record of the loaded sound bank is playing (btlSoundUpdateRecordRequest sets it when it starts one and clears it once fclMiscGetRecordCount() is 0). Not a preload: see preloadSlots
    u16 soundRecordState;                             // 0xa18. Request state of btlSoundUpdateRecordRequest: 0 idle, 1 counting preloadSlots[2].delayFrames down, 2 start the record in preloadSlots[1] now
    u8 unkData5c[0x02];
    HCdvd* soundBankCdvd;                          // 0xa1c
    BtlPreloadSlot preloadSlots[3];                // 0xa20. Slots 0 and 1: {record index in the sound bank, effect id} of the playing and the pending record. Slot 2 is reused by btlEfficacy: .slot = last enemy-count selector, .id = last voice picked by the analyze voice picker, .unk_06 = delay counter of btlSoundUpdateRecordRequest, so one array name cannot describe all three
    s16 formSelected;                              // 0xa38
    s16 formResult;                                // 0xa3a
    s32 formationOccupancy[9];                     // 0xa3c. Side windows start at 0 and 4.
    BtlVoiceCharSlot enemySlots[12];               // 0xa60 // Provisional name: the table tracks the enemy types present for the party's affinity knowledge and no voice is played from it, but 'enemy slot' versus 'analysis slot' is a wording choice
    BtlSoundState sound;                           // 0xa90
    BtlVoicePlayback voicePlayback;                // 0xaf4
    void (*voiceInitFunc)(BtlAction* action);      // 0xb08. Pending voice scene, set by btlVoiceQueueScene: called once by btlVoiceStartActionEndEvent
    u32 (*voiceUpdateFunc)(BtlAction* action);     // 0xb0c. Called every frame by btlVoiceUpdateActionEndEvent until it returns 0
    BtlAction* voiceAction;                        // 0xb10. The action both are called with
    HCdvd* bossPakCdvd;                            // 0xb14
    union
    {
        u8* bossScript;                            // 0xb18. Boss voice script data selected by the boss id
        BtlBossScript* bossScriptData;
    };
    u32 bossEventProcedure[3];                     // 0xb1c. Script procedure index of AI_EVENT_%03X_BTLSTART / ACTSTART / ACTEND (scrFindPrcdIdxByName, filled by btlBossInitEncounter; -1 when the script has none)
    KwlnTask* bossEventTask;                       // 0xb28. The AI_EVENT script task started by btlBossStartScriptProcedure (btlBossIsEventTaskRunning polls it); NULL when none runs
    u32 bossVoiceActionId[3];                      // 0xb2c. Id of the action last spoken per boss voice kind
    u32 bossVoiceActionTarget[3];                  // 0xb38. Its unk_20, which together with the id identifies the request
    BtlBossSlot bossSlots[4];                      // 0xb44. The fourth slot's state is the voice fade-in flag: nonzero fades the voice overlay in, zero fades it out
    union
    {
        u32 bossFlag;                              // 0xb54. Boss script flag word
        struct
        {
            u16 voiceFadeDelay;                    // 0xb54. Frames to wait before the fade starts
            u16 voiceFadeDuration;                 // 0xb56
        };
    };
    union /* tagged: startInfo */
    {
        struct
        {
            union
            {
                u16 voiceFadeElapsed;              // 0xb58
                u32 boss1B0PersonaId; // 0xb58. Persona id selected for the current 0x1b0 form (AI command 492).
            };
            union /* tagged: voiceUpdateFunc */
            {
                struct
                {
                    f32 voiceTimer;                // 0xb5c
                    s16 bossScenePendingSkillId;                   // 0xb60
                    s16 bossSceneCastMessageId;                   // 0xb62
                    f32 bossSceneCueProgress;                   // 0xb64 // Provisional name: what cue queue 0 of the 0x1a6 scene (btlSoundCreateCueQueuePacket(0)) is has not been decoded and 'progress' may not be the retail word; the run only shows a 0..1 accumulator reset at >=1.0 (202 distinct values in 0x1a6)
                    u32 bossSceneNaviLineFirstPlayed;                   // 0xb68
                    u32 bossSceneNaviLine171Played;                   // 0xb6c
                    u32 bossSceneNaviLine172Played;                   // 0xb70
                };
                struct
                {
                    u16 unk_b5c;                   // 0xb5c
                    u16 unk_b5e; // 0xb5e. voiceUses[PC_HERO] (PC_HERO = charId 1): btlBossOnActionCreate1B0 stores it through voiceUses
                    u16 unk_b60u;                  // 0xb60
                    u16 unk_b62u;                  // 0xb62
                    u32 unk_b64w;                  // 0xb64
                };
                struct
                {
                    s32 encounter;                 // 0xb5c
                    s32 boss1A8NaviLinePlayed;                  // 0xb60
                };
                u16 voiceUses[11];                 // 0xb5c. 0x1b0 form picks by charId, not speech counts. btlBossOnActionCreate1B0 starts PC_HERO at 1; the picker increments the chosen PC.
                u32 unk_b5cw; // 0xb5c. Word view of voiceTimer / encounter (two stores: voiceTimer = 0.0f in the 0x1a6 scene, encounter = -1 in btlBossCameraTryReciteFramesErebus)
            };
        };
        u32 bossFadeIn[2];                         // 0xb58. Encounter 0x1a8, one word per boss unit (charId 0x119, then 0x127): btlBossOnUnitLoad1A8 clears them, btlBossUpdateUnit1A8 sets one while the unit has bad status 0x400 and the unit fades in; the voice code of other encounters uses these words as scalars
    };
    BtlAction* targetedAction;                     // 0xb74
    u16 bossCameraFallback;                                   // 0xb78 // Provisional name: 'fallback' is a reading of 'the boss ATTACK_SHORT camera handed over to the regular btlCameraInitStateAttackShort'; observed: 0->1 on the first flip of cam=10 ATTACK_SHORT (forced 0x1a0 plus w1 logs), so the correlation is settled, the word is not
    u8 unkData6c[0x02];
    u32 bossCameraOwnActionId;                                   // 0xb7c
    u32 bossCameraOwnGeometryApplied;                                   // 0xb80
    s16 bossCameraSet;                             // 0xb84. Row of gBtlBossCameraStateEntries in use (btlBossGetCameraStateEntry): 0 by default, 1 for encounter 0x1c8, 2 for encounter 0x1ad
    u8 unkData6d[0x02];
    BtlAction* roundUpActions[4];                  // 0xb88. Party actions that can join the all-out attack, filled by btlActionCanRoundUp
    u16 roundUpCount;                              // 0xb98. Entries used in roundUpActions
    u16 killCount;                                 // 0xb9a. Enemies defeated
    u16 weaknessKillCount;                         // 0xb9c. Enemies defeated through a weakness
    u16 escapeAttempts;                            // 0xb9e. Escape attempts of the party leader, counted before the escape is decided (btlActionUpdateStateEscape); damage-formula term 34
    s32 mesHandleIdx;                              // 0xba0
    u8 partyCount;                                 // 0xba4. Party units created by btlMainInitStateUnitCreate (counted up to the first empty startInfo.partyUnits slot)
    u8 hasNoStartInfo;                             // 0xba5
    BtlStartInfo startInfo;                        // 0xba8
    BtlResult result;                              // 0xbdc
    u32 resultBonusFlags;                          // 0xc20. Bit per bonus condition reached: see BtlResultBonus
    struct BtlFormationState* effectFormations[0x3c];                    // 0xc24. Formation handles of the effect banks
    HCdvd* effectResource;                 // 0xd14. Loaded effect bank resource
    KwlnTask* btlTask;                             // 0xd18
    KwlnTask* menuTask;                            // 0xd1c. Battle command menu task
    KwlnTask* voiceMovie;                          // 0xd20. Task of the voice movie/cut-in playing
    KwlnTask* voiceMovie2;                         // 0xd24
    void* resultHandle;                            // 0xd28
    KwlnTask* btlPanelTask;                        // 0xd2c
    u32 scriptVars[16];                            // 0xd30. Battle script variables
} Battle;

typedef char BtlSizeCheck[(sizeof(Battle) == 0xd70) ? 1 : -1];

/* Battle.flags: combat interval, input and resource gates. */
#define BTL_FLAG_COMBAT_ACTIVE 0x800 // From turn order start until the fade-out state begins.
#define BTL_FLAG_RUSH_TOGGLE_ENABLED 0x4000 // Permission to toggle, not the current Rush state.
#define BTL_FLAG_SOUND_BANK_READY 0x1000000
#define BTL_FLAG_LIGHT_COLOR_PACKETS_ENABLED 0x2000000 // Light and color updates also require BTL_FLAG_LIGHT_OVERRIDE.

typedef enum
{
    BTLBATTLE_PACKET_SETFLAGS = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_BATTLE, 2),
    BTLBATTLE_PACKET_REMOVEFLAGS = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_BATTLE, 3)
} BtlBattlePacket;

// 4 bytes
typedef struct BtlBattleFlagPacket
{
    u32 flags; // 0x00
} BtlBattleFlagPacket;


/* Encounter bgm is a selector, not a BgmId. With BTL_FLAG_UNK40 set, btlSoundPlayBgm maps 2..8 to BgmId
 * 27, 28, 29, 30, 31, 113, 114 respectively. Other values select the scenario default (Journey 2, Answer
 * 106). */
typedef enum
{
    BTLENCOUNT_BGM_FULLMOON = 2,
    BTLENCOUNT_BGM_STREGA,
    BTLENCOUNT_BGM_NYX,
    BTLENCOUNT_BGM_NYXAVATAR,
    BTLENCOUNT_BGM_TARTARUSBOSS,
    BTLENCOUNT_BGM_SEES,
    BTLENCOUNT_BGM_EREBUS
} BtlEncountBgm;

// 28 bytes
typedef struct BtlEncountTable
{
    u32 flags;         // 0x00. See BtlEncountFlag. Bit 0: see btlCond_ESCAPE. 2 skips the reward chance roll, 4 forces it
    u16 rewardId;      // 0x04. Fixed first reward of the encounter (0029bd7c), 0 when none
    u16 rewardCount;   // 0x06
    u16 enmIds[5];     // 0x08
    u16 fldMajorId;    // 0x12
    u16 fldMinorId;    // 0x14
    u16 bgm;           // 0x16. See enum 'BtlEncountBgm'
    u32 rewardRank;    // 0x18. Row of the result card rank table (sflDataGetCardRankRows), 0 is invalid
} BtlEncountTable;

extern BtlEncountTable* gEncountTbl;
extern Battle* gBtl;

u64 btlGetUID();
u16 btlFindFreeCharResId(void);

KwlnTask* btlStart(BtlStartInfo* startInfo);
void btlStop();
u32 btlScrCmd_CALL_BATTLE();
u32 btlScrCmd_CHK_HERO_DIED_TARTAROS();
u32 btlScrCmd_ENCOUNT_FADE();
KwlnTask* btlGetTask();
void btlSetOwnsStartInfoUnits();
BtlPacket* btlCreateSetFlagsPacket(u32 flags);
BtlPacket* btlCreateRemoveFlagsPacket(u32 flags);

/* Unit axis vectors the battle camera, unit and action code rotate by quaternions (retail 0x00697870..0x006978a0). */
extern RwV3d gBtlAxisX;
/* 76 bytes. The record of an ENEMY character (indexed by the enemy charId; every reader is guarded by genus == EC): the guard/knock-back flag in
 * btlAction and the camera point pairs of btlCameraInitStateAnalyze: the state pair is chosen from the unit's motion state, the default pair is
 * the fallback. */
typedef struct BtlPartyRecord
{
    u8 flags;      // 0x00. Bit 0: guard
    u8 pad_0001[3];  // 0x01
    RwV3d analyzeDefaultFirst;  // 0x04. Fallback pair // Provisional name: which of the pair is the eye and which is the look-at point is not traced, the argument order of btlCameraLookAtQuat is read but never run
    RwV3d analyzeDefaultSecond;  // 0x10 // Provisional name: which of the pair is the eye and which is the look-at point is not traced, the argument order of btlCameraLookAtQuat is read but never run
    RwV3d analyzeIdleAnim3First;  // 0x1c. Pair used for motion states 3 and 0x11 // Provisional name: which of the pair is the eye and which is the look-at point is not traced, the argument order of btlCameraLookAtQuat is read but never run
    RwV3d analyzeIdleAnim3Second;  // 0x28 // Provisional name: which of the pair is the eye and which is the look-at point is not traced, the argument order of btlCameraLookAtQuat is read but never run
    RwV3d analyzeIdleAnim9First;  // 0x34. Pair used for motion state 9 // Provisional name: which of the pair is the eye and which is the look-at point is not traced, the argument order of btlCameraLookAtQuat is read but never run
    RwV3d analyzeIdleAnim9Second;  // 0x40 // Provisional name: which of the pair is the eye and which is the look-at point is not traced, the argument order of btlCameraLookAtQuat is read but never run
} BtlPartyRecord;

typedef char BtlPartyRecordSizeCheck[(sizeof(BtlPartyRecord) == 0x4c) ? 1 : -1];

/* The party records: btlAction and btlCamera read them by character id. */
extern BtlPartyRecord* gBtlPartyRecords;     // 007ce404

extern RwV3d gBtlAxisY;
extern RwV3d gBtlAxisZ;
extern RwV3d gBtlAxisNegZ;
u32 btlCheckBattleEnd(void);
/* The two battle-table reload tasks (scenario mode 0 and 1); h_fileSetup's step tables start them. */
KwlnTask* btlCreateTableReloadTask(KwlnTask* parent);
KwlnTask* btlCreateAnswerTableReloadTask(KwlnTask* parent);
BtlPacket* btlPacketFindWaitingByUid(u64 uid, u64 mask);
void btlClearDatFlagBlock(void);

extern RwRGBA gBtlWhite;

#endif