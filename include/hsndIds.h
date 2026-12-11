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
    /* channel 3 (proposed HSND_CHANNEL_EVENT_ADX, low: datCalendar.c / fclCombineEffect.c / the result screens play 'SOUND2/EVENT/EVE_*.ADX' on it, mdlFile.c tests channels 3 and 4; it becomes medium
     * once the battle / cue users of channel 3 are mapped) has no name: its sites keep the number */
    HSND_CHANNEL_AMBIENCE = 4  /* the field ambience (ENV_001 / 003 / 007 / 008.ADX) plays on channel 4 (K_FldFrame_StartFieldAmbience, k_field.c) */
} HsndChannelIndex;

/* HsndStreamTaskWork::state of the 'H_AfsSetProc' task (H_Snd_StreamTaskUpdate). */
typedef enum HsndStreamTaskState
{
    HSND_STREAM_TASK_START = 0, /* formats the file name and starts the AFS load */
    HSND_STREAM_TASK_WAIT = 1,  /* polls the load: status 4 restarts (state 0), 3 prints the elapsed frames and moves to DONE */
    HSND_STREAM_TASK_DONE = 2   /* does nothing; H_Snd_StreamTaskIsFinished tests it and destroys the task */
} HsndStreamTaskState;

/* H_Snd_LoadBankFromMemory stores 999 as the slot's file index, outside the 3-row file table. */
#define HSND_BANK_FROM_MEMORY_FILE_INDEX 0x3e7 // Provisional name: 0x3e7 is stored as the file index outside the 3-row table: the sentinel's purpose is inferred.

#endif
