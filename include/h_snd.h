#ifndef H_SND_H
#define H_SND_H

#include "Utils.h"
#include "h_cdvd.h"
#include "Kernel/Kwln/kwlnTask.h"

#define HSND_BGM_PLAYING     1
#define HSND_BGM_NOT_PLAYING 0

typedef enum
{
    HSND_BGM_TARTARUS_THEBEL = 1,            // 01.ADX (1st block, also used for Monad)
    HSND_BGM_MASS_DESTRUCTION,               // 26.ADX (Id in the code is 2 but ADX id = 26)
    HSND_BGM_SHADOW = 19,                    // 19.ADX
    HSND_BGM_DEEP_BREATH,                    // 20.ADX
    HSND_BGM_BASEMENT,                       // 21.ADX
    HSND_BGM_DEEP_MENTALITY,                 // 22.ADX
    HSND_BGM_DEEP_BREATH_2,                  // 23.ADX (unused)
    HSND_BGM_DEEP_BREATH_3,                  // 24.ADX (unused)
    HSND_BGM_MOON_REACHING_OUT_STARS,        // 25.ADX
    HSND_BGM_MASTER_OF_SHADOW = 27,          // 27.ADX
    HSND_BGM_UNAVOIDABLE_BATTLE,             // 28.ADX (strega battle ost)
    HSND_BGM_BURN_MY_DREAD_LAST,             // 29.ADX
    HSND_BGM_BATTLE_HYMN_OF_SOUL,            // 30.ADX (nyx battle)
    HSND_BGM_MASTER_OF_TARTARUS,             // 31.ADX (tartarus bosses)
    HSND_BGM_KYOTO,                          // 32.ADX
    HSND_BGM_TROUBLED = 35,                  // 35.ADX
    HSND_BGM_ESCAPED_THE_DARKNESS,           // 36.ADX
    HSND_BGM_LIVING_WITH_DETERMINATION,      // 37.ADX
    HSND_BGM_JOY_1,                          // 38.ADX
    HSND_BGM_FEARFUL_EXPERIENCE,             // 39.ADX
    HSND_BGM_CALAMITY,                       // 40.ADX
    HSND_BGM_JOY_2 = 43,                     // 43.ADX
    HSND_BGM_MYSTERIOUS_FEELING,             // 44.ADX
    HSND_BGM_CRISIS,                         // 45.ADX
    HSND_BGM_PATH_IS_OPEN,                   // 46.ADX (social link level 10)
    HSND_BGM_WANT_TO_BE_CLOSE = 50,          // 50.ADX
    HSND_BGM_CHANGING_SEASONS,               // 51.ADX
    HSND_BGM_MEMORIES_OF_SCHOOL_1,           // 52.ADX (school during january)
    HSND_BGM_IWATODAI_DORM,                  // 53.ADX
    HSND_BGM_ARIA_OF_THE_SOUL,               // 54.ADX
    HSND_BGM_TANAKA_AMAZING_COMM,            // 55.ADX
    HSND_BGM_PAULOWNIA_MALL,                 // 56.ADX
    HSND_BGM_AFTER_BATTLE = 60,              // 60.ADX
    HSND_BGM_ADX_61,                         // 61.ADX (unused)
    HSND_BGM_PATH_WAS_CLOSED,                // 62.ADX (game over)
    HSND_BGM_TARTARUS_ARQA = 70,             // 70.ADX (tartarus 2nd block)
    HSND_BGM_VOICE_SOMEONE_CALLS,            // 71.ADX (tartarus 1st floor)
    HSND_BGM_TARTARUS_TZIAH,                 // 72.ADX (tartarus 4th block)
    HSND_BGM_TARTARUS_HARABAH,               // 73.ADX (tartarus 5th block)
    HSND_BGM_TARTARUS_ADAMAH_1,              // 74.ADX (tartarus 6rd block)
    HSND_BGM_TARTARUS_ADAMAH_2,              // 75.ADX (tartarus 6th block again)
    HSND_BGM_DEEP_MENTALITY_2,               // 76.ADX (unused)
    HSND_BGM_LIVING_WITH_DETERMINATION_DORM, // 77.ADX (dorm during january)
    HSND_BGM_AFTER_BATTLE_2,                 // 78.ADX
    HSND_BGM_MISTIC,                         // 79.ADX
    HSND_BGM_MEMORIES_OF_CITY,               // 80.ADX (city during january)
    HSND_BGM_TARTARUS_YABBASHAH,             // 81.ADX (tartarus 3rd block)
    HSND_BGM_ADX_82,                         // 82.ADX
    HSND_BGM_ADX_83,                         // 83.ADX
    HSND_BGM_ADX_84,                         // 84.ADX
    HSND_BGM_TRANQUILITY,                    // 85.ADX
    HSND_BGM_SOCIAL_LINK_UP,                 // 86.ADX
    HSND_BGM_ADVENTURED_ACT,                 // 87.ADX
    HSND_BGM_MEMORIES_OF_SCHOOL_2,           // 88.ADX (march 5th)
    HSND_BGM_DURING_THE_TEST,                // 89.ADX (exam)
    HSND_BGM_ADX_90,                         // 90.ADX
    HSND_BGM_AFTERNOON_BREAK,                // 91.ADX
    HSND_BGM_ADX_92,                         // 92.ADX
    HSND_BGM_VELVET_ROOM_FINAL,              // 93.ADX
    HSND_BGM_ABYSS_MALEBOLGE = 94,           // 94.ADX (the Answer's Abyss floors 2..20: K_FldFrame_StartFieldBgm's floor bands are the retail floor names of gFldAbyssFloorNames)
    HSND_BGM_ABYSS_COCYTUS,                  // 95.ADX (floors 21..40)
    HSND_BGM_ABYSS_CAINA,                    // 96.ADX (floors 41..70)
    HSND_BGM_ABYSS_ANTENORA,                 // 97.ADX (floors 71..100)
    HSND_BGM_ABYSS_PTOLOMEA,                 // 98.ADX (floors 101..130)
    HSND_BGM_ABYSS_JUDECCA,                  // 99.ADX (floors 131..160)
    HSND_BGM_ABYSS_EMPYREAN,                 // 100.ADX (floors 161..190)
    HSND_BGM_ABYSS_DESERT_OF_DOORS,          // 101.ADX (floor 1, the 'Desert of Doors')
    HSND_BGM_MASS_DESTRUCTION_FES = 106,     // 106.ADX
    HSND_BGM_HEARTFUL_CRY = 113,             // 113.ADX
    HSND_BGM_DARKNESS,                       // 114.ADX (the answer final boss)
    HSND_BGM_MAIN_MENU,                      // 115.ADX
    HSND_BGM_NONE = -1,
} BgmId;

typedef enum HsndChannelState
{
    HSND_CHANNEL_INACTIVE,
    HSND_CHANNEL_NO_UPDATE_ACTION, /* 1: no state-switch action pending for the update (stored after a stop or start, and before a no-start return); not steady playback */
    HSND_CHANNEL_STOP_ON_UPDATE,
    HSND_CHANNEL_START_ON_UPDATE,
} HsndChannelState;

typedef enum HsndStartMode
{
    HSND_START_FILE,
    HSND_START_FILE_ALT,           /* 1: routed by file name like HSND_START_FILE (h_cdvd file path) */
    HSND_START_MEM_VOICE_COUNT_1,  /* 2: memory start with one configured voice (channels >= 2) */
    HSND_START_MEM_INDEX,          /* 3: memory start selected by index */
    HSND_START_MEM_VOICE_COUNT_2,  /* 4: memory start with two configured voices (channels >= 2); the configured count, not proof of the actual polyphony */
    HSND_START_AFS_TRACK,          /* 5: AFS track selected by bank (modeArg) and id */
    HSND_START_NAMED_STREAM,       /* 6: stream opened by its BGM:<name> path (H_Snd_PlayBgmVolumeFile) */
} HsndStartMode;

/* The bank / channel / slot / stream ids of the sound code live in hsndIds.h (included by units that declare the H_Snd_* functions themselves). */
#include "hsndIds.h"

/* Retail D_007E42E0: ACSSND backend control, one 0x28-byte record per channel. */
typedef struct HsndBackendControl
{
    u32 flags;               /* 0x00 */
    u32 voiceCount;          /* 0x04 */
    u32 bufferSizingRate;             /* 0x08. Rate used to size the stream buffers (48000 or 24000 in the callers), not a measured media sample rate */
    u32 padC;                /* 0x0C */
    u32 fileBufferMultiplier;              /* 0x10. Buffer-size multiplier: 1 for file / AFS streams, 0 for memory; not a pending transaction */
    u8 class;                /* 0x14 */
    u8 pad15[3];
    u32 data18;              /* 0x18 */
    u32 data1C;              /* 0x1C */
    u32 data20;              /* 0x20 */
    u32 data24;              /* 0x24 */
} HsndBackendControl;

/* Retail D_007E4430: sixteen initialized 0x134-byte sound records. The six backend controls are separate. */
typedef struct HsndChannel
{
    u32 active;              /* 0x00 */
    u32 gate;                /* 0x04 */
    s16 id;                  /* 0x08 */
    s16 initZero0A;          /* 0x0A */
    s16 state;               /* 0x0C */
    s16 startMode;           /* 0x0E */
    void* handle;            /* 0x10: ACSSND handle */
    s16 requestType;         /* 0x14 */
    char name[0x102];        /* 0x16 */
    void* modeData;          /* 0x118 */
    s32 modeArg;             /* 0x11C. Written only by H_Snd_StartMemoryStream (the parameter of a HSND_START_MEM_INDEX request, handed to the memory start with modeData) and H_Snd_StartAfsTrack (the AFS bank of a HSND_START_AFS_TRACK request, handed with id to the AFS start); no other request type reads it */
    void* modeData2;         /* 0x120 */
    u8 pad124[0xC];          /* 0x124 */
    s16 priorRawBgmId;             /* 0x130 */
    s16 pauseCountdown;    /* 0x132. Frames until the BGM channel is restarted */
} HsndChannel;

/* Retail D_007E5770: deferred sound-bank load request of one bank slot, consumed by hsndSlotUpdate: the bank file by index (fromMemory 0)
 * or the three in-memory chunks of the Sony bank triple, .hd / .bd / .sq (fromMemory 1). */
typedef struct HsndSlotWork
{
    s16 state;               /* 0x00 */
    s16 fileIndex;           /* 0x02 */
    s16 bankSlot;            /* 0x04 */
    s16 pad6;                /* 0x06 */
    u32 completed;           /* 0x08 */
    s16 fromMemory;          /* 0x0C */
    s16 padE;                /* 0x0E */
    void* hdData;            /* 0x10 */
    void* bdData;            /* 0x14 */
    void* sqData;            /* 0x18 */
    u32 hdSize;              /* 0x1C */
    u32 bdSize;              /* 0x20 */
    u32 sqSize;              /* 0x24 */
} HsndSlotWork;

/* Work data for the AFS load task created by H_Snd_CreateAfsLoadTask (0x0010A770): it loads an AFS archive into a partition slot; it is not an audio stream playback or completion state. */
typedef struct HsndStreamTaskWork
{
    u32 state;               /* 0x00 */
    s32 partitionId;         /* 0x04 */
    u32 arg0;                /* 0x08 */
    s32 namePart0;           /* 0x0C */
    s32 namePart1;           /* 0x10 */
    u32 frameCount;          /* 0x14 */
    u32 loadWaitTicks;     /* 0x18. WAIT ticks of the current load attempt (reset per attempt, incremented before each status poll and printed as the AFS TIME); not decoded frames */
    void* partitionInfo;     /* 0x1C */
    HCdvd* cdvd;             /* 0x20 */
} HsndStreamTaskWork;

void H_Snd_Init(void);
void H_Snd_Update(void);
void hsndSlotUpdate(HsndSlotWork* slot);
int H_Snd_GetCurrentBgmId(void);
void H_Snd_StopBgm(void);
void H_Snd_StopBgmFade(s16 fadeDuration);
u8 H_Snd_RequestBgm(s16 id, s16 unused);
u8 H_Snd_StopChannel(s32 channel);
u8 H_SndFieldTeardownReturnFalse(void);
u8 H_Snd_StartChannel(s32 channel);
s16 H_Snd_GetCurrentBgm(void);
u8 H_Snd_PlayBgm(s16 id, s32 unused);
u8 H_Snd_LoadBankFromMemory(s32 bankSlot, void* hdData, u32 data0Size, void* bdData, u32 data1Size, void* sqData, u32 data2Size);
u8 H_Snd_LoadBankFile(s32 bankSlot, s16 fileIndex);
u32 H_Snd_IsBankSlotReady(s32 bankSlot);
void H_Snd_StopChannelFade10(s16 channelIndex);
u8 H_Snd_StopChannelNow(s16 channelIndex, s16 mappedChannelIndex);
void H_Snd_StopSeCue(s16 bankSlot, s16 cueSlot);
void H_Snd_StopChannelFade(s16 channel, s32 unused, s32 fadeFrames);
u8 H_Snd_StartMemoryStream(s16 channelIndex, void* streamData, s16 parameter);
u8 H_Snd_StartAfsTrack(u32 bank, u32 channelIndex, u32 id);
u8 H_Snd_PlayFile(s16 channel, const char* name);
u8 H_Snd_PlayBgmVolumeFile(s16 channelIndex, const char* name);
/* Starts a cue in an SPU sound-effect bank, not ADX playback. The event editor's SPU_SE type selects the
 * bank (0 BSE -> bank 1, 1 COMSE -> bank 0); child bytes +0x11..+0x13 supply CHNO, SET NUMBER and SEQ
 * NUMBER. */
void H_Snd_PlaySeCue(s32 bank, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
s32 H_Snd_IsAuxStreamActive(s16 channel);
void* H_Snd_AfsLoadTaskUpdate(KwlnTask* task);
void H_Snd_AfsLoadTaskDestroy(KwlnTask* task);
u32 H_Snd_PollAndDestroyCompletedAfsLoad(KwlnTask* task);
KwlnTask* H_Snd_CreateAfsLoadTask(KwlnTask* parent, s32 partitionId, void* partitionInfo,
                                 u32 arg0, s32 namePart0, s32 namePart1);

/* 1 while battle voice playback is set up: attenuates BGM channel 0 by -0x32 instead of -0x1E (set and cleared by btlVoice, cleared by the channel reset) */
extern u32 gSndBgmVoiceDuck; // 007cdf0c

#endif