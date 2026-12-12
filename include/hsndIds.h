#ifndef HSNDIDS_H
#define HSNDIDS_H

/* AFS load partitions. Field startup and post-battle restore load V490001 into different partitions. */
#define HSND_AFS_PARTITION_EVENT_FIELD 2
#define HSND_AFS_PARTITION_V450001 3
#define HSND_AFS_PARTITION_V451001 4
#define HSND_AFS_PARTITION_V452001 5
#define HSND_AFS_PARTITION_FIELD_BOOT 6

/* First decimal component of sound/v%03d%03d.afs (450 and 490); the second is supplied separately. */
#define HSND_AFS_MAJOR_BATTLE_VOICE 0x1c2
#define HSND_AFS_MAJOR_FIELD 0x1ea

/* Names and evidence of the next four enums and the file index: the w6-sys enum proposals and their review (docs/notes/recovery-inventory-64.md). */

/* Outer bank slot: HsndSlotWork in h_snd.c, advanced by hsndSlotUpdate. Inner: sSfdDecodeSlots in
 * h_sndcom.c shares NEW and READY (0 and 1), but uses 2..8 for upload steps. Each kwlnUpdate runs
 * H_Cdvd_Read, H_SndCom_UpdateBankSlots (inner), then H_Snd_Update (outer). REQUESTED submits the file or
 * memory request (file index 0x3e7 for memory); LOADING polls it. H_Snd_LoadBankFile does nothing for a
 * READY slot with the same file index. A REQUESTED slot is overwritten. In LOADING, memory or a different
 * file hits K_Assert; the same file is requested again. Inner requests require an idle slot (1);
 * H_SndCom_PlayCue and H_SndCom_StopCue also require installed status. */
typedef enum HsndBankSlotState
{
    HSND_BANK_SLOT_NEW = 0,       /* set by H_Snd_Init / H_SndCom_InitBankSlots; the first update moves it to READY */
    HSND_BANK_SLOT_READY = 1,     /* idle/loaded; H_Snd_LoadBankFile does not require it */
    HSND_BANK_SLOT_REQUESTED = 2, /* set by H_Snd_LoadBankFile / H_Snd_LoadBankFromMemory; hsndSlotUpdate then starts the load */
    HSND_BANK_SLOT_LOADING = 3    /* hsndSlotUpdate waits for H_SndCom_IsBankSlotReady */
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
 * users. Battle voice and model cues reuse these channels; in particular channel 4 is not always field ambience. */
typedef enum HsndChannelIndex
{
    HSND_CHANNEL_BGM = 0,      /* H_Snd_PlayBgm, H_Snd_StopBgm, H_Snd_GetCurrentBgmId and the BGM restart logic all use channel 0 */
    HSND_CHANNEL_VOICE = 2,    /* Provisional name: event voice files play on channel 2 in itfPanel; the other users of channel 2 are not read. itfPanel plays the event voice files on channel 2 and _frFont.c waits on it */
    HSND_CHANNEL_AMBIENCE = 4  /* the field ambience (ENV_001 / 003 / 007 / 008.ADX) plays on channel 4 (K_FldFrame_StartFieldAmbience, k_field.c) */
} HsndChannelIndex;

/* File-backed event streams (EVE_*.ADX and battle ADX packets); channel 3 also has unrelated users. */
#define HSND_CHANNEL_EVENT_ADX 3

/* btlVoiceFadeOutStream targets the channel used by the battle voice request packet. */
#define HSND_CHANNEL_BATTLE_VOICE 4

/* Message voice tags without an explicit AFS bank. This is not the playback channel. */
#define HSND_AFS_BANK_MESSAGE_DEFAULT 2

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
    HSND_BSE_CARD_FADE_OUT = 14,
    HSND_BSE_CARD_REVEAL_MOVE = 15
} HsndBseCardSequence;

/* BSE group 2: battle and field effects. */
typedef enum HsndBseEffectsSequence
{
    HSND_BSE_PERSONA_CHANGE_OR_ARCANA_CARD = 4,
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
    HSND_BSE_ENEMY_ALERT = 4,
    HSND_BSE_ENEMY_SIDESTEP_START = 6
} HsndBseFieldSequence;

/* Battle SE groups (third sdkSndStartStream argument, before the sequence). */
typedef enum HsndBseGroup
{
    HSND_BSE_GROUP_CARDS = 6,
    HSND_BSE_GROUP_RESULTS = 8,
    HSND_BSE_GROUP_FIELD_AND_CAMP = 0x3, // Provisional name: The group name describes observed callers, not a confirmed authoring category.
} HsndBseGroup;

/* BSE group 8: results and Persona birth. */
typedef enum HsndBseResultsSequence
{
    HSND_BSE_SKILL_LEARN = 2,
    HSND_BSE_SKILL_SHIFT = 3,
    HSND_BSE_BIRTH_PROMPT = 4,
    HSND_BSE_BIRTH_PANEL_TURN_START = 5,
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

/* Subcommands for synth bank setup, not sound bank IDs. */
typedef enum HSndBankCommand
{
    HSND_BANK_CMD_REGISTER_HD_BD  = 3,
    HSND_BANK_CMD_LOAD_SYNTH_BANK = 5
} HSndBankCommand;

#define HSND_SE_SEQUENCE_SELECTOR 10

/* Battle SE group 7. */
#define HSND_BSE_BAI_PANEL_ENTRANCE 5

/* Common SE directory groups, named for the triggers here. */
typedef enum HsndComseGroup
{
    HSND_COMSE_GROUP_BATTLE_ENTRY         = 3,
    HSND_COMSE_GROUP_LINK_EXP_AND_PARAMUD = 4
} HsndComseGroup;

/* Common SE group 4. */
#define HSND_COMSE_PARAMUD_GAIN_MESSAGE 3

#endif
