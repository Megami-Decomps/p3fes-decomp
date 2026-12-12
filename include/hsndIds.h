#ifndef HSNDIDS_H
#define HSNDIDS_H

/* Names and evidence of the next four enums and the file index: the w6-sys enum proposals and their review (docs/notes/recovery-inventory-64.md). */

/* HsndSlotWork::state: one deferred bank load request per bank slot (hsndSlotUpdate). The same slot numbers are the bank argument of the SE calls (HsndBank). */
typedef enum HsndBankSlotState
{
    HSND_BANK_SLOT_NEW = 0,       /* set by H_Snd_Init / H_SndCom_InitBankSlots; the first update moves it to READY */
    HSND_BANK_SLOT_READY = 1,     /* the idle / loaded state: H_Snd_IsBankSlotReady and H_SndCom_IsBankSlotReady test it, the request functions only accept a slot in it */
    HSND_BANK_SLOT_REQUESTED = 2, /* set by H_Snd_LoadBankFile / H_Snd_LoadBankFromMemory; hsndSlotUpdate then starts the load */
    HSND_BANK_SLOT_LOADING = 3    /* hsndSlotUpdate waits for H_SndCom_IsBankSlotReady; a new request asserts while it holds */
} HsndBankSlotState;

/* The bank slot index of H_Snd_LoadBankFile / H_Snd_LoadBankFromMemory / H_Snd_IsBankSlotReady / H_Snd_StopSeCue and the first argument of sdkSndStartStream.
 * All three carry a `Provisional name` tag: the file table rows are retail strings, the roles come from the callers. */
typedef enum HsndBank
{
    HSND_BANK_COMMON_SE = 0, /* Provisional name: file 1 is the retail string "sound/spu/comse.*": "com" is read as "common". kwlnRootCreateTask loads file 1 ('sound/spu/comse.hd/.bd/.sq') into slot 0; the menu, cursor and script sounds use it */
    HSND_BANK_BATTLE_SE = 1, /* Provisional name: file 2 is "sound/spu/bse.*": "b" is read as "battle" from the battle callers (btlSupport.c, mt_evtCardEffect.c). kwlnRootCreateTask loads file 2 ('sound/spu/bse.*') into slot 1; the battle SE calls of btlSupport.c / mt_evtCardEffect.c use it */
    HSND_BANK_DYNAMIC = 2    /* Provisional name: "dynamic" describes the in-memory loading of btlSoundUpdateSkillSEPacket, not a retail name. btlSoundUpdateSkillSEPacket loads three in-memory chunks into slot 2 (H_Snd_LoadBankFromMemory) and plays with bank 2 */
} HsndBank;

/* The channel argument of H_Snd_PlayFile / H_Snd_IsChannelPlaying / H_Snd_StopChannelFade / H_Snd_StopChannel; channel 1 has no proposal. The names describe the field and event
 * users: btlSupport.c (the battle voice streams, H_Snd_StartAfsTrack(bank, 4, id), btlVoiceFadeOutStream) and mdlFile.c (the model cues) reuse channels 3 / 4 for other sounds and keep the numbers. */
typedef enum HsndChannelIndex
{
    HSND_CHANNEL_BGM = 0,      /* H_Snd_PlayBgm, H_Snd_StopBgm, H_Snd_GetCurrentBgmId and the BGM restart logic all use channel 0 */
    HSND_CHANNEL_VOICE = 2,    /* Provisional name: event voice files play on channel 2 in itfPanel; the other users of channel 2 are not read. itfPanel plays the event voice files on channel 2 and _frFont.c waits on it */
    HSND_CHANNEL_AMBIENCE = 4  /* the field ambience (ENV_001 / 003 / 007 / 008.ADX) plays on channel 4 (K_FldFrame_StartFieldAmbience, k_field.c) */
} HsndChannelIndex;

/* File-backed event streams (EVE_*.ADX and battle ADX packets); channel 3 also has unrelated users. */
#define HSND_CHANNEL_EVENT_ADX 3

/* HsndStreamTaskWork::state of the 'H_AfsSetProc' task (H_Snd_StreamTaskUpdate). */
typedef enum HsndStreamTaskState
{
    HSND_STREAM_TASK_START = 0, /* formats the file name and starts the AFS load */
    HSND_STREAM_TASK_WAIT = 1,  /* polls the load: status 4 restarts (state 0), 3 prints the elapsed frames and moves to DONE */
    HSND_STREAM_TASK_DONE = 2   /* does nothing; H_Snd_StreamTaskIsFinished tests it and destroys the task */
} HsndStreamTaskState;

/* AFS load result, not a task state: btlVoiceLoadAfs retries the same slot;
 * H_Snd_StreamTaskUpdate returns to HSND_STREAM_TASK_START. */
#define HSND_AFS_STATUS_RETRY 4

/* H_Snd_LoadBankFromMemory stores 999 as the slot's file index, outside the 3-row file table. */
#define HSND_BANK_FROM_MEMORY_FILE_INDEX 0x3e7 // Provisional name: 0x3e7 is stored as the file index outside the 3-row table: the sentinel's purpose is inferred.

/* Status read by H_Snd_Update when deciding whether to restart playback. */
typedef enum HSndPlaybackStatus
{
    HSND_PLAYBACK_INACTIVE = 3,
    HSND_PLAYBACK_RESTART_REQUIRED = 4
} HSndPlaybackStatus;

/* BSE group 1. Sequence names describe game triggers, not audio contents. */
typedef enum HsndBseActionSequence
{
    HSND_BSE_FIELD_SWING_1H_SWORD = 68,
    HSND_BSE_FIELD_SWING_2H_SWORD = 69,
    HSND_BSE_FIELD_SWING_AXE = 70,
    HSND_BSE_FIELD_SWING_FIST = 71,
    HSND_BSE_FIELD_SWING_SPEAR = 72,
    HSND_BSE_FIELD_SWING_KNIFE_OR_BOW = 73
} HsndBseActionSequence;

/* BSE group 6: shuffle and card rewards. */
typedef enum HsndBseCardSequence
{
    HSND_BSE_CARD_MOVE_LONG = 2,
    HSND_BSE_CARD_MOVE_MEDIUM = 3,
    HSND_BSE_CARD_MOVE_SHORT = 4,
    HSND_BSE_CARD_COUNT_START = 5,
    HSND_BSE_REWARD_SWORD = 6,
    HSND_BSE_REWARD_COIN = 7,
    HSND_BSE_REWARD_WAND = 8,
    HSND_BSE_REWARD_CUP = 9,
    HSND_BSE_PERSONA_CARD_REWARD = 10,
    HSND_BSE_CARD_LOCKED_OR_BLANK = 11,
    HSND_BSE_CARD_CURSE = 12,
    HSND_BSE_LAST_CHANCE_OR_DOUBLE_UP = 13,
    HSND_BSE_CARD_FADE_OUT = 14
} HsndBseCardSequence;

/* BSE group 2: battle and field effects. */
typedef enum HsndBseEffectsSequence
{
    HSND_BSE_FIELD_ENEMY_DEFEAT = 8,
    HSND_BSE_AEGIS_SWING_EFFECT = 12,
    HSND_BSE_TURN_POPUP = 15,
    HSND_BSE_COMMAND_WHEEL_OPEN = 17,
    HSND_BSE_ANALYZE_PANEL = 21
} HsndBseEffectsSequence;

/* BSE group 3. */
typedef enum HsndBseFieldSequence
{
    HSND_BSE_FOLLOWER_REVIVE = 2,
    HSND_BSE_ENEMY_ALERT = 4
} HsndBseFieldSequence;

/* Battle SE groups (third sdkSndStartStream argument, before the sequence). */
typedef enum HsndBseGroup
{
    HSND_BSE_GROUP_CARDS = 6,
    HSND_BSE_GROUP_RESULTS = 8
} HsndBseGroup;

/* BSE group 8: results and Persona birth. */
typedef enum HsndBseResultsSequence
{
    HSND_BSE_SKILL_LEARN = 2,
    HSND_BSE_SKILL_SHIFT = 3,
    HSND_BSE_BIRTH_PROMPT = 4,
    HSND_BSE_BIRTH_EFFECT_START = 6
} HsndBseResultsSequence;

/* BSE group 4. */
typedef enum HsndBseSpecialSequence
{
    HSND_BSE_FIELD_SWING_GUN = 10
} HsndBseSpecialSequence;

/* COMSE group 1. */
typedef enum HsndComseActionSequence
{
    HSND_COMSE_REAPER_FAR = 32,
    HSND_COMSE_REAPER_NEAR = 33,
    HSND_COMSE_REAPER_RUNNING = 34
} HsndComseActionSequence;

/* HSfdDecodeSlot.state: read the bank files in HD, BD, SQ order, then upload. */
typedef enum HSfdDecodeState
{
    HSFD_DECODE_REQUEST_HD = 2,
    HSFD_DECODE_WAIT_HD = 3,
    HSFD_DECODE_REQUEST_BD = 4,
    HSFD_DECODE_WAIT_BD = 5,
    HSFD_DECODE_REQUEST_SQ = 6,
    HSFD_DECODE_WAIT_SQ = 7,
    HSFD_DECODE_UPLOAD_MEMORY_BANK = 8
} HSfdDecodeState;

#endif
