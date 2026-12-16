#include "h_snd.h"
#include "sceCalls.h"
#include "include_asm.h"
#include "h_cdvd.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/g_data.h"
#include "rw/rwplcore.h"
#include "temporary.h"
#include "h_sndcom.h"
#include "hsndIds.h"

#define HSND_CHANNEL_COUNT 6
#define HSND_SLOT_COUNT    6



static HsndChannel sChannels[16];
static HsndBackendControl sBackendControls[HSND_CHANNEL_COUNT];
static u32 sChannelData1[HSND_CHANNEL_COUNT];
static void* sChannelData0[HSND_CHANNEL_COUNT];
static HsndSlotWork sSlotWork[HSND_SLOT_COUNT];
/* Retail 0x005d4585, 48 bytes: the six 8-byte rows; sChannels[sChannelMap[mappedIndex][0]] is the channel
 * H_Snd_StopChannelNow clears (6 for every mapped index 0..5). */
static u8 sChannelMap[HSND_CHANNEL_COUNT][8] = // 005d4585
{
    {6, 0, 0, 1, 0, 0, 0, 0},
    {6, 1, 0, 1, 0, 0, 0, 0},
    {6, 2, 0, 1, 0, 0, 0, 0},
    {6, 3, 0, 1, 0, 0, 0, 0},
    {6, 4, 0, 1, 0, 0, 0, 0},
    {6, 5, 0, 1, 0, 0, 0, 1},
};

/* Retail 0x5d4014: H_Snd_PlayBgm and H_Snd_StartChannel use the first pointer at 12 * id unchecked.
 * Use IDs 0..115 except null rows 3, 7, 9, 11, 13, 15, 17. HSND_BGM_NONE (-1) is not an index.
 * IDs 0 and 1 share 01.ADX; thirteen IDs including 2 share 26.ADX. See docs/engine-audio.md. */
static const char* const sBgmAdxStrings[116][3] =
{
    {"01.ADX", NULL, NULL},
    {"01.ADX", NULL, NULL},
    {"26.ADX", NULL, NULL},
    {NULL, NULL, NULL},
    {"26.ADX", NULL, NULL},
    {"26.ADX", NULL, NULL},
    {"26.ADX", NULL, NULL},
    {NULL, NULL, NULL},
    {"26.ADX", NULL, NULL},
    {NULL, NULL, NULL},
    {"26.ADX", NULL, NULL},
    {NULL, NULL, NULL},
    {"26.ADX", NULL, NULL},
    {NULL, NULL, NULL},
    {"26.ADX", NULL, NULL},
    {NULL, NULL, NULL},
    {"26.ADX", NULL, NULL},
    {NULL, NULL, NULL},
    {"26.ADX", NULL, NULL},
    {"19.ADX", NULL, NULL},
    {"20.ADX", NULL, NULL},
    {"21.ADX", NULL, NULL},
    {"22.ADX", NULL, NULL},
    {"23.ADX", NULL, NULL},
    {"24.ADX", NULL, NULL},
    {"25.ADX", NULL, NULL},
    {"26.ADX", NULL, NULL},
    {"27.ADX", NULL, NULL},
    {"28.ADX", NULL, NULL},
    {"29.ADX", NULL, NULL},
    {"30.ADX", NULL, NULL},
    {"31.ADX", NULL, NULL},
    {"32.ADX", NULL, NULL},
    {"26.ADX", NULL, NULL},
    {"26.ADX", NULL, NULL},
    {"35.ADX", NULL, NULL},
    {"36.ADX", NULL, NULL},
    {"37.ADX", NULL, NULL},
    {"38.ADX", NULL, NULL},
    {"39.ADX", NULL, NULL},
    {"40.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"43.ADX", NULL, NULL},
    {"44.ADX", NULL, NULL},
    {"45.ADX", NULL, NULL},
    {"46.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"50.ADX", NULL, NULL},
    {"51.ADX", NULL, NULL},
    {"52.ADX", NULL, NULL},
    {"53.ADX", NULL, NULL},
    {"54.ADX", NULL, NULL},
    {"55.ADX", NULL, NULL},
    {"56.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"60.ADX", NULL, NULL},
    {"61.ADX", NULL, NULL},
    {"62.ADX", NULL, NULL},
    {"63.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"THEME.ADX", NULL, NULL},
    {"70.ADX", NULL, NULL},
    {"71.ADX", NULL, NULL},
    {"72.ADX", NULL, NULL},
    {"73.ADX", NULL, NULL},
    {"74.ADX", NULL, NULL},
    {"75.ADX", NULL, NULL},
    {"76.ADX", NULL, NULL},
    {"77.ADX", NULL, NULL},
    {"78.ADX", NULL, NULL},
    {"79.ADX", NULL, NULL},
    {"80.ADX", NULL, NULL},
    {"81.ADX", NULL, NULL},
    {"82.ADX", NULL, NULL},
    {"83.ADX", NULL, NULL},
    {"84.ADX", NULL, NULL},
    {"85.ADX", NULL, NULL},
    {"86.ADX", NULL, NULL},
    {"87.ADX", NULL, NULL},
    {"88.ADX", NULL, NULL},
    {"89.ADX", NULL, NULL},
    {"90.ADX", NULL, NULL},
    {"91.ADX", NULL, NULL},
    {"92.ADX", NULL, NULL},
    {"93.ADX", NULL, NULL},
    {"94.ADX", NULL, NULL},
    {"95.ADX", NULL, NULL},
    {"96.ADX", NULL, NULL},
    {"97.ADX", NULL, NULL},
    {"98.ADX", NULL, NULL},
    {"99.ADX", NULL, NULL},
    {"100.ADX", NULL, NULL},
    {"101.ADX", NULL, NULL},
    {"102.ADX", NULL, NULL},
    {"103.ADX", NULL, NULL},
    {"104.ADX", NULL, NULL},
    {"105.ADX", NULL, NULL},
    {"106.ADX", NULL, NULL},
    {"107.ADX", NULL, NULL},
    {"108.ADX", NULL, NULL},
    {"109.ADX", NULL, NULL},
    {"110.ADX", NULL, NULL},
    {"111.ADX", NULL, NULL},
    {"112.ADX", NULL, NULL},
    {"113.ADX", NULL, NULL},
    {"114.ADX", NULL, NULL},
    {"115.ADX", NULL, (const char*)1}, // retail's last record has 1 in its third word
};

/* ACSSND entry points used by the retail sound state machine. */
/* The CRI Sofdec init record handed to mwPlyInitSfdFx (MWSFD_INIT_PRM, 0x20 bytes, src/cri/re4/mwsfd.h; kwln.c's KwlnVideoMode is the other view).
 * H_Snd_Init fills the first four words; the callee reads all eight, and the retail object is the full 0x20 bytes (the words after 0x10 are bss zero). */
typedef struct HsndInitParams
{
    f32 vfreq;        // 0x00. MWSFD_INIT_PRM.vfreq: 29.97f
    u32 x04; // Provisional name: value 1 alone cannot identify field or prove Boolean semantics
    u32 nfrm_pool;
    u32 x0c; // Provisional name: copied word does not identify a sound or decoder option
    u8 pad10[0x10];   // 0x10. x10..x1c of the record, zero (bss) in retail
} HsndInitParams;

static HsndInitParams sSndInitParams;

extern void func_0057f768(void* params);
extern void func_0054cfe8(void);
extern void func_0054d468(void);
extern void func_005497b0(s32 frames);
extern u32 func_0054d080(void* control);
extern void func_0054d250(void* handle, s32 value);
extern void func_0054d2e0(void* handle, s32 value);
extern void func_0054d4b8(s32 value);
extern void func_0054d4f0(s32 value);
extern void func_0054d528(s32 value);
extern void func_0054d220(void* handle, s32 frames);

#define HSND_BACKEND_ALLOC(context, flags) \
    RwMalloc((context), (flags))

// opt_loop_invariants on: H_Snd_Init normalized_diff 472 -> 451, object 1080/1152; off restores 472.

extern void func_00540ec0(void);
extern void func_0054d060(void* handle);
extern void* func_0054d030(const HsndBackendControl* control, void* buffer, u32 size);
extern void func_0054d0a0(void* handle, const char* name);
extern void func_0054d0b8(void* handle, s32 bank, s32 id);
extern void func_0054d0d0(void* handle, void* data0, void* data1);
extern void func_0054d0e8(void* handle, void* data, s32 parameter);
extern void func_0054d100(void* handle);
extern void func_0054d118(void* handle, s32 value);
extern s32 func_0054d130(void* handle);
extern void func_0054d1a8(void* handle, s32 value);
extern void func_0054d238(void* handle, s32 value);
extern void func_0054d2b0(void* handle, s32 parameter);
extern void func_0054d328(void* handle);
extern s32 func_0054d148(void* handle);
extern void func_0054d208(void* handle, s32 enabled);
extern void func_0054d220(void* handle, s32 frames);
extern void func_0054d3a8(void* handle, s32 value);
extern void H_Cdvd_StreamOpenByPath(void* handle, const char* name);
extern void H_Cdvd_StreamOpenHandle(void* handle, const char* name);
extern void H_SndCom_PlayCue(s32 bankSlot, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
extern char gSndAfsDefaultPartitionWork[];
#define HSND_ALLOC(count, size, flags) RwCalloc(count, size, flags)





/* measured: H_Snd_Init MATCH only with opt_loop_invariants on (MISMATCH nd 186 without). */
#pragma opt_loop_invariants on
/* Initialises the sound module: the CRI init record, the backend controls and handle of the BGM channel, the work
 * buffers of channels 2-4, the six bank slots and the channel records. */
// FUN_00108740
void H_Snd_Init(void)
{
    u32 context;
    void* backendData;
    s16 i;
    s16 j;
    HsndSlotWork* slotWork;

    sSndInitParams.vfreq = 29.97f;
    sSndInitParams.x04 = true;
    sSndInitParams.nfrm_pool = true;
    sSndInitParams.x0c = 0;
    func_0057f768(&sSndInitParams);
    func_0054cfe8();
    func_0054d468();
    func_005497b0(30);

    memset(&sBackendControls[0], 0, sizeof(HsndBackendControl));
    sBackendControls[0].class = 1;
    sBackendControls[0].data18 = 0;
    sBackendControls[0].data20 = 0;
    sBackendControls[0].data1C = 0;
    sBackendControls[0].flags = 3;
    sBackendControls[0].voiceCount = 2;
    sBackendControls[0].bufferSizingRate = 0xBB80;
    sBackendControls[0].fileBufferMultiplier = 1;
    context = func_0054d080(&sBackendControls[0]);
    backendData = RwMalloc(context, 0x40000);
    sChannelData0[0] = backendData;
    sChannelData1[0] = context;
    sChannels[0].handle = func_0054d030(&sBackendControls[0], backendData, context);
    func_0054d238(sChannels[0].handle, true);
    func_0054d220(sChannels[0].handle, 30);
    func_0054d2b0(sChannels[0].handle, 0x23);
    func_0054d250(sChannels[0].handle, 0xF);
    func_0054d528(0x3C);
    func_0054d4b8(0xF);
    func_0054d4f0(0xB4);
    func_0054d2e0(sChannels[0].handle, 10);

    memset(&sBackendControls[2], 0, sizeof(HsndBackendControl));
    sBackendControls[2].class = 2;
    sBackendControls[2].data18 = 0;
    sBackendControls[2].data20 = 0;
    sBackendControls[2].data1C = 0;
    sBackendControls[2].flags = 3;
    sBackendControls[2].voiceCount = 1;
    sBackendControls[2].bufferSizingRate = 0x5DC0;
    sBackendControls[2].fileBufferMultiplier = 1;
    context = func_0054d080(&sBackendControls[2]);
    sChannelData0[2] = RwMalloc(context, 0x40000);
    sChannelData1[2] = context;
    sChannels[2].handle = NULL;

    memset(&sBackendControls[3], 0, sizeof(HsndBackendControl));
    sBackendControls[3].class = 3;
    sBackendControls[3].data18 = 0;
    sBackendControls[3].data20 = 0;
    sBackendControls[3].data1C = 0;
    sBackendControls[3].flags = 2;
    sBackendControls[3].voiceCount = 2;
    sBackendControls[3].bufferSizingRate = 0x5DC0;
    sBackendControls[3].fileBufferMultiplier = 1;
    context = func_0054d080(&sBackendControls[3]);
    sChannelData0[3] = RwMalloc(context, 0x40000);
    sChannelData1[3] = context;

    sChannels[3].handle = NULL;
    memset(&sBackendControls[4], 0, sizeof(HsndBackendControl));
    sBackendControls[4].class = 3;
    sBackendControls[4].data18 = 0;
    sBackendControls[4].data20 = 0;
    sBackendControls[4].data1C = 0;
    sBackendControls[4].flags = 2;
    sBackendControls[4].voiceCount = 2;
    sBackendControls[4].bufferSizingRate = 0x5DC0;
    sBackendControls[4].fileBufferMultiplier = 1;
    context = func_0054d080(&sBackendControls[4]);
    sChannelData0[4] = RwMalloc(context, 0x40000);
    sChannelData1[4] = context;

    sChannels[4].handle = NULL;
    for (i = 0; i < HSND_SLOT_COUNT; i++)
    {
        sSlotWork[i].state = HSND_BANK_SLOT_NEW;
        sSlotWork[i].completed = false;
    }
    for (j = 0; j < 16; j++)
    {
        sChannels[j].active = false;
        sChannels[j].initZero0A = 0;
        sChannels[j].state = HSND_CHANNEL_INACTIVE;
        sChannels[j].priorRawBgmId = HSND_BGM_NONE;
    }
    gSndBgmVoiceDuck = 0;
}
#pragma opt_loop_invariants reset

extern void func_00540ec0(void);
extern void func_0054d060(void* handle);
extern void* func_0054d030(const HsndBackendControl* control, void* buffer, u32 size);
extern void func_0054d0a0(void* handle, const char* name);
extern void func_0054d0b8(void* handle, s32 bank, s32 id);
extern void func_0054d0d0(void* handle, void* data0, void* data1);
extern void func_0054d0e8(void* handle, void* data, s32 parameter);
extern void func_0054d100(void* handle);
extern void func_0054d118(void* handle, s32 value);
extern s32 func_0054d130(void* handle);
extern s32 func_0054d148(void* handle);
extern void func_0054d1a8(void* handle, s32 value);
extern void func_0054d208(void* handle, s32 enabled);
extern void func_0054d220(void* handle, s32 frames);
extern void func_0054d238(void* handle, s32 value);
extern void func_0054d2b0(void* handle, s32 parameter);
extern void func_0054d328(void* handle);
extern void func_0054d3a8(void* handle, s32 value);
extern void H_Cdvd_StreamOpenByPath(void* handle, const char* name);
extern void H_Cdvd_StreamOpenHandle(void* handle, const char* name);
extern void H_SndCom_PlayCue(s32 bankSlot, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
#define HSND_ALLOC(count, size, flags) RwCalloc(count, size, flags)

// FUN_00108BC0
void H_Snd_Update(void)
{
    /* Residual: scalar countdown access changes the rendered fade-state registers. */
    func_00540ec0();
    func_0051db00(3, 0x80, 0x7F, 0x7F);

    {
        s16 i;

        for (i = 0; i < HSND_SLOT_COUNT; i++)
        {
            hsndSlotUpdate(&sSlotWork[i]);
        }
    }

    /* BGM poll: status 3 clears active. Status 4 (not observed) stops channel 0 while still active,
     * setting id to -1, then calls H_Snd_StartChannel(0). That indexes sBgmAdxStrings[-1] (retail reads
     * 0x58 at 0x5d4008), not a valid retry. The separate countdown calls func_0054d118(handle, true), not
     * H_Snd_StartChannel. */
    if (sChannels[0].active != false)
    {
        if (sChannels[0].gate != false && sChannels[0].pauseCountdown != 0)
        {
            sChannels[0].pauseCountdown--;
            if (sChannels[0].pauseCountdown == 0)
            {
                func_0054d118(sChannels[0].handle, true);
            }
        }

        func_0054d3a8(sChannels[0].handle, false);
        {
            s32 status = func_0054d148(sChannels[0].handle);
            if (status == HSND_PLAYBACK_INACTIVE)
            {
                sChannels[0].active = false;
            }
            else if (status == HSND_PLAYBACK_RESTART_REQUIRED)
            {
                H_Snd_StopChannel(HSND_CHANNEL_BGM);
                H_Snd_StartChannel(0);
                func_0054d208(sChannels[0].handle, true);
            }
        }
    }

    {
        s32 i;
        s16 compareIndex;
        HsndChannel* channel;
        void** handle;
        s32 status;
        s16* state;

        compareIndex = 2;
        for (i = compareIndex; compareIndex < HSND_SLOT_COUNT; )
        {
            channel = &sChannels[compareIndex];
            if (channel->active != false)
            {
                handle = &channel->handle;
                status = func_0054d148(*handle);
                if (status == HSND_PLAYBACK_INACTIVE)
                {
                    channel->active = false;
                }
                else if (status == HSND_PLAYBACK_RESTART_REQUIRED)
                {
                    H_Snd_StopChannel((s16)i);
                    H_Snd_StartChannel((s16)i);
                    func_0054d208(*handle, true);
                }
                else
                {
                    state = &channel->state;
                    switch (*state)
                    {
                        case HSND_CHANNEL_STOP_ON_UPDATE:
                            func_0054d100(*handle);
                            *state = HSND_CHANNEL_NO_UPDATE_ACTION;
                            break;

                        case HSND_CHANNEL_START_ON_UPDATE:
                            H_Snd_StartChannel((s16)i);
                            *state = HSND_CHANNEL_NO_UPDATE_ACTION;
                            break;
                    }
                }
            }
            {
                s16 next = (s16)(i + 1);
                i = next;
                compareIndex = (s16)i;
            }
        }
    }
}

// FUN_00108E50
int H_Snd_GetCurrentBgmId(void)
{
    if (sChannels[0].active == false)
    {
        return HSND_BGM_NONE;
    }

    return sChannels[0].id;
}

/* Per-frame step of one bank slot request: state 0 becomes idle (1); state 2 starts the file load or the memory load
 * of the bank; state 3 marks the request completed once the bank is ready. */
// FUN_00108E80
void hsndSlotUpdate(HsndSlotWork* slot)
{
    switch (slot->state)
    {
        case HSND_BANK_SLOT_NEW:
            slot->state = HSND_BANK_SLOT_READY;
            break;

        case HSND_BANK_SLOT_READY:
            break;

        case HSND_BANK_SLOT_REQUESTED:
            if (slot->fromMemory == 0)
            {
                H_SndCom_RequestBankFile(slot->bankSlot, slot->fileIndex);
            }
            else
            {
                H_SndCom_RequestBankMemory(slot->bankSlot, slot->fileIndex, slot->hdData, slot->hdSize,
                               slot->bdData, slot->bdSize, slot->sqData, slot->sqSize);
            }
            slot->state = HSND_BANK_SLOT_LOADING;
            break;

        case HSND_BANK_SLOT_LOADING:
            if (H_SndCom_IsBankSlotReady(slot->bankSlot) != 0)
            {
                slot->completed = true;
                slot->state = HSND_BANK_SLOT_READY;
            }
            break;

        default:
            break;
    }
}

// FUN_00108F70
void H_Snd_StopBgm(void)
{
    if (sChannels[0].active != false)
    {
        func_0054d100(sChannels[0].handle);
        sChannels[0].active = false;
        sChannels[0].state = HSND_CHANNEL_INACTIVE;
        sChannels[0].id = HSND_BGM_NONE;
    }
}

// FUN_00108FD0
void H_Snd_StopBgmFade(s16 fadeDuration)
{
    func_0054d220(sChannels[0].handle, fadeDuration);
    if (sChannels[0].active != false)
    {
        func_0054d100(sChannels[0].handle);
        sChannels[0].active = false;
        sChannels[0].state = HSND_CHANNEL_INACTIVE;
        sChannels[0].id = HSND_BGM_NONE;
    }
}

/* Calls H_Snd_PlayBgm immediately (nothing is queued). Playback can be skipped; the second argument is unused. */
// FUN_00109040
u8 H_Snd_RequestBgm(s16 id, s16 unused)
{
    H_Snd_PlayBgm(id, true);
    return true;
}

/* Stops the stream of a channel and marks it inactive. */
// FUN_00109070
u8 H_Snd_StopChannel(s32 channel)
{
    if (channel < 2)
    {
        if (sChannels[channel].active != false)
        {
            func_0054d100(sChannels[channel].handle);
            sChannels[channel].state = HSND_CHANNEL_INACTIVE;
            sChannels[channel].active = false;
            sChannels[channel].id = HSND_BGM_NONE;
        }
    }
    else
    {
        if (sChannels[channel].active != false)
        {
            func_0054d100(sChannels[channel].handle);
            sChannels[channel].state = HSND_CHANNEL_INACTIVE;
            sChannels[channel].active = false;
            sChannels[channel].id = HSND_BGM_NONE;
        }
    }

    return true;
}

// FUN_00109170
u8 H_SndFieldTeardownReturnFalse(void)
{
    /* The retail hook intentionally reports that no optional backend exists. */
    return false;
}

/* Starts the pending BGM or sound stream. Channel 0 reuses its handle (func_0054d080 sizes the work
 * buffer; func_0054d030 creates the handle). func_0054d1a8 takes -50 when ducking, else -30. ID 61 selects
 * (1, 10) instead of (30, 55) at func_0054d220 and func_0054d2b0. func_0054d0a0 receives the handle and
 * BGM:filename directly, not a bank or cue. */
// FUN_00109180
u8 H_Snd_StartChannel(s32 channel)
{
    char name[256];

    if (channel == 0)
    {
        if (gSndBgmVoiceDuck == 1)
        {
            func_0054d1a8(sChannels[0].handle, -0x32);
        }
        else
        {
            func_0054d1a8(sChannels[0].handle, -0x1E);
        }
        sprintf(name, "BGM:%s", sBgmAdxStrings[sChannels[channel].id][0]);
        if (func_0054d130(sChannels[0].handle) != 0)
        {
            func_0054d118(sChannels[0].handle, 0);
        }
        if (sChannels[0].id == 0x3D)
        {
            func_0054d238(sChannels[0].handle, 1);
            func_0054d220(sChannels[0].handle, 1);
            func_0054d2b0(sChannels[0].handle, 10);
        }
        else
        {
            func_0054d238(sChannels[0].handle, 1);
            func_0054d220(sChannels[0].handle, 0x1E);
            func_0054d2b0(sChannels[0].handle, 0x37);
        }
        func_0054d0a0(sChannels[0].handle, name);
        func_0054d208(sChannels[0].handle, 1);
        sChannels[channel].active = 1;
        sChannels[channel].state = HSND_CHANNEL_NO_UPDATE_ACTION;
        return true;
    }

    if (sChannels[channel].handle != NULL)
    {
        func_0054d060(sChannels[channel].handle);
        sChannels[channel].handle = NULL;
    }
    if (channel == HSND_CHANNEL_VOICE)
    {
        sBackendControls[channel].class = 2;
    }
    else
    {
        sBackendControls[channel].class = 3;
    }
    sBackendControls[channel].data18 = 0;
    sBackendControls[channel].data20 = 0;
    sBackendControls[channel].data1C = 0;
    sBackendControls[channel].flags = 2;
    sBackendControls[channel].voiceCount = 2;
    sBackendControls[channel].bufferSizingRate = 0x5DC0;
    if (channel == HSND_CHANNEL_VOICE)
    {
        sBackendControls[channel].flags = 3;
        sBackendControls[channel].voiceCount = 1;
    }

    switch (sChannels[channel].requestType)
    {
        case HSND_START_NAMED_STREAM:
            sBackendControls[channel].data20 = 0;
            sBackendControls[channel].fileBufferMultiplier = 1;
            sChannels[channel].handle = func_0054d030(&sBackendControls[channel], sChannelData0[channel], sChannelData1[channel]);
            func_0054d238(sChannels[channel].handle, 0);
            if (channel == 4)
            {
                func_0054d220(sChannels[channel].handle, 0x5A);
            }
            else
            {
                func_0054d220(sChannels[channel].handle, 0);
            }
            func_0054d0a0(sChannels[channel].handle, sChannels[channel].name);
            func_0054d208(sChannels[channel].handle, 1);
            break;

        case HSND_START_FILE:
        case HSND_START_FILE_ALT:
        case HSND_START_AFS_TRACK:
            if (channel >= 2)
            {
                if (sChannels[channel].requestType == HSND_START_FILE || sChannels[channel].requestType == HSND_START_AFS_TRACK)
                {
                    sBackendControls[channel].data20 = 0;
                }
                sBackendControls[channel].fileBufferMultiplier = 1;
                sChannels[channel].handle = func_0054d030(&sBackendControls[channel], sChannelData0[channel], sChannelData1[channel]);
                if (sBackendControls[channel].data20 != 0)
                {
                    func_0054d328(sChannels[channel].handle);
                }
                func_0054d238(sChannels[channel].handle, 0);
                if (channel == 4)
                {
                    func_0054d220(sChannels[channel].handle, 0x5A);
                }
                else
                {
                    func_0054d220(sChannels[channel].handle, 0);
                }
            }
            if (sChannels[channel].requestType == HSND_START_AFS_TRACK)
            {
                func_0054d0b8(sChannels[channel].handle, sChannels[channel].modeArg, sChannels[channel].id);
            }
            else if (channel != 0)
            {
                H_Cdvd_StreamOpenHandle(sChannels[channel].handle, sChannels[channel].name);
            }
            else
            {
                H_Cdvd_StreamOpenByPath(sChannels[channel].handle, sChannels[channel].name);
            }
            func_0054d208(sChannels[channel].handle, 1);
            break;

        case HSND_START_MEM_VOICE_COUNT_1:
        case HSND_START_MEM_VOICE_COUNT_2:
            if (channel >= 2)
            {
                if (channel == 2)
                {
                    sBackendControls[channel].class = 2;
                }
                else
                {
                    sBackendControls[channel].class = 3;
                }
                sBackendControls[channel].voiceCount = 1;
                if (sChannels[channel].requestType == HSND_START_MEM_VOICE_COUNT_2)
                {
                    sBackendControls[channel].data20 = 0;
                    sBackendControls[channel].voiceCount = 2;
                }
                sBackendControls[channel].fileBufferMultiplier = 0;
                sChannels[channel].handle = func_0054d030(&sBackendControls[channel], sChannelData0[channel], sChannelData1[channel]);
                if (sBackendControls[channel].data20 != 0)
                {
                    func_0054d328(sChannels[channel].handle);
                }
                func_0054d238(sChannels[channel].handle, 0);
                if (channel == 4)
                {
                    func_0054d220(sChannels[channel].handle, 0x5A);
                }
                else
                {
                    func_0054d220(sChannels[channel].handle, 0);
                }
            }
            func_0054d0d0(sChannels[channel].handle, sChannels[channel].modeData, sChannels[channel].modeData2);
            break;

        case HSND_START_MEM_INDEX:
            if (channel >= 2)
            {
                sBackendControls[channel].class = 3;
                sBackendControls[channel].voiceCount = 2;
                sBackendControls[channel].fileBufferMultiplier = 0;
                sChannels[channel].handle = func_0054d030(&sBackendControls[channel], sChannelData0[channel], sChannelData1[channel]);
                if (sBackendControls[channel].data20 != 0)
                {
                    func_0054d328(sChannels[channel].handle);
                }
                func_0054d238(sChannels[channel].handle, 0);
                if (channel == 4)
                {
                    func_0054d220(sChannels[channel].handle, 0x5A);
                }
                else
                {
                    func_0054d220(sChannels[channel].handle, 0);
                }
            }
            func_0054d0e8(sChannels[channel].handle, sChannels[channel].modeData, sChannels[channel].modeArg);
            break;
    }

    sChannels[channel].active = 1;
    sChannels[channel].state = HSND_CHANNEL_NO_UPDATE_ACTION;
    return true;
}

// FUN_001099A0
s16 H_Snd_GetCurrentBgm(void)
{
    if (sChannels[0].active == false)
    {
        return HSND_BGM_NONE;
    }

    return sChannels[0].id;
}

/* Requests BGM on channel 0 unless id is already active (an inactive channel counts as HSND_BGM_NONE). On
 * a change, marks the channel active with state HSND_CHANNEL_NO_UPDATE_ACTION (1: no update action pending, not a pending
 * start), saves the raw previous id in priorRawBgmId, then stores the
 * new id and name. If flag 0x141E is set, returns true without starting the file; otherwise calls
 * H_Snd_StartChannel(0). H_Snd_RequestBgm calls this immediately. Both functions ignore their second
 * argument. Clearing the flag does not retry: stop BGM, wait for poll status 3 or change ID before
 * requesting that ID again. See docs/engine-audio.md for the flag search and script commands. */
// FUN_001099D0
u8 H_Snd_PlayBgm(s16 id, s32 unused)
{
    s32 current;

    (void)unused;
    if (sChannels[0].active == false)
    {
        current = HSND_BGM_NONE;
    }
    else
    {
        current = sChannels[0].id;
    }

    if (id != current)
    {
        func_0054d208(sChannels[0].handle, true);
        sChannels[0].gate = false;
        sChannels[0].active = true;
        sChannels[0].state = HSND_CHANNEL_NO_UPDATE_ACTION;
        sChannels[0].priorRawBgmId = sChannels[0].id;
        sChannels[0].id = id;
        sChannels[0].requestType = HSND_START_FILE;
        sprintf(sChannels[0].name, "%s", sBgmAdxStrings[id][0]);

        if (datGetFlag(FLG_SKIP_BGM_CHANNEL_START) != 0)
        {
            return true;
        }
        H_Snd_StartChannel(0);
    }

done:
    return true;
}

/* Requests loading a sound bank into a bank slot from three in-memory chunks; asserts if the slot is still loading. */
// FUN_00109AE0
u8 H_Snd_LoadBankFromMemory(s32 bankSlot, void* hdData, u32 data0Size, void* bdData,
                      u32 data1Size, void* sqData, u32 data2Size)
{
    u8 callbackMode;

    if (H_Snd_IsBankSlotReady(bankSlot) != 0)
    {
        sSlotWork[(s16)bankSlot].fileIndex = HSND_BANK_FROM_MEMORY_FILE_INDEX;
    }
    else
    {
        if (sSlotWork[(s16)bankSlot].state == HSND_BANK_SLOT_LOADING)
        {
            K_Assert(__FILE__, 0x32C);
        }
    }

    callbackMode = true;
    sSlotWork[(s16)bankSlot].fromMemory = callbackMode;
    sSlotWork[(s16)bankSlot].completed = false;
    sSlotWork[(s16)bankSlot].bankSlot = bankSlot;
    sSlotWork[(s16)bankSlot].fileIndex = HSND_BANK_FROM_MEMORY_FILE_INDEX;
    sSlotWork[(s16)bankSlot].state = HSND_BANK_SLOT_REQUESTED;
    sSlotWork[(s16)bankSlot].hdData = hdData;
    sSlotWork[(s16)bankSlot].bdData = bdData;
    sSlotWork[(s16)bankSlot].sqData = sqData;
    sSlotWork[(s16)bankSlot].hdSize = data0Size;
    sSlotWork[(s16)bankSlot].bdSize = data1Size;
    sSlotWork[(s16)bankSlot].sqSize = data2Size;
    return callbackMode;
}
// FUN_00109CA0
u8 H_Snd_LoadBankFile(s32 bankSlot, s16 fileIndex)
{
    if (H_Snd_IsBankSlotReady(bankSlot) != 0)
    {
        if (fileIndex == sSlotWork[(s16)bankSlot].fileIndex)
        {
            return true;
        }
    }
    else
    {
        if (sSlotWork[(s16)bankSlot].state == HSND_BANK_SLOT_LOADING && fileIndex != sSlotWork[(s16)bankSlot].fileIndex)
        {
            K_Assert(__FILE__, 0x34B);
        }
    }

    sSlotWork[(s16)bankSlot].fromMemory = false;
    sSlotWork[(s16)bankSlot].completed = false;
    sSlotWork[(s16)bankSlot].bankSlot = bankSlot;
    sSlotWork[(s16)bankSlot].fileIndex = fileIndex;
    sSlotWork[(s16)bankSlot].state = HSND_BANK_SLOT_REQUESTED;
    return true;
}

// FUN_00109DF0
u32 H_Snd_IsBankSlotReady(s32 bankSlot)
{
    s16 index;

    index = bankSlot;
    return sSlotWork[index].state == HSND_BANK_SLOT_READY;
}

/* Stops an active channel with a 10-frame fade-out. */
// FUN_00109E30
void H_Snd_StopChannelFade10(s16 channelIndex)
{
    s16 original;
    s16 normalized;

    original = channelIndex;
    normalized = channelIndex;
    if (sChannels[original].active != false)
    {
        func_0054d220(sChannels[original].handle, 10);
        if (normalized < 2)
        {
            if (sChannels[original].active != false)
            {
                func_0054d100(sChannels[original].handle);
                sChannels[original].state = HSND_CHANNEL_INACTIVE;
                sChannels[original].active = false;
                sChannels[original].id = HSND_BGM_NONE;
            }
        }
        else
        {
            if (sChannels[original].active != false)
            {
                func_0054d100(sChannels[original].handle);
                sChannels[original].state = HSND_CHANNEL_INACTIVE;
                sChannels[original].active = false;
                sChannels[original].id = HSND_BGM_NONE;
            }
        }
    }
}

/* Stops an active channel and then clears the active flag and state of the channel its map entry names. */
// FUN_00109F60
u8 H_Snd_StopChannelNow(s16 channelIndex, s16 mappedChannelIndex)
{
    s32 index;
    s16 mappedIndex;
    
    mappedIndex = mappedChannelIndex;
    index = channelIndex;
    if (index < HSND_CHANNEL_COUNT)
    {
        if (index < 2)
        {
            if (sChannels[index].active != false)
            {
                func_0054d100(sChannels[index].handle);
                sChannels[index].state = HSND_CHANNEL_INACTIVE;
                sChannels[index].active = false;
                sChannels[index].id = HSND_BGM_NONE;
            }
        }
        else
        {
            if (sChannels[index].active != false)
            {
                func_0054d100(sChannels[index].handle);
                sChannels[index].state = HSND_CHANNEL_INACTIVE;
                sChannels[index].active = false;
                sChannels[index].id = HSND_BGM_NONE;
            }
        }
    }
    else
    {
        return true;
    }

    /* Even if inactive. Retail uses byte 0x5d4585 + 8 * mappedIndex. Index zero clears record 6 here, not BGM
     * as the zero C view suggests. */
    sChannels[sChannelMap[mappedIndex][0]].active = false;
    sChannels[sChannelMap[mappedIndex][0]].state = HSND_CHANNEL_INACTIVE;
    return true;
}

// FUN_0010A0E0
void H_Snd_StopSeCue(s16 bankSlot, s16 cueSlot)
{
    H_SndCom_StopCue(bankSlot, cueSlot);
}

/* Stops an active channel with the given fade-out length. */
// FUN_0010A100
void H_Snd_StopChannelFade(s16 channel, s32 unused, s32 fadeFrames)
{
    (void)unused;
    if (channel < HSND_CHANNEL_COUNT)
    {
        if (sChannels[channel].active != false)
        {
            func_0054d220(sChannels[channel].handle, fadeFrames);

            if (channel < 2)
            {
                if (sChannels[channel].active != false)
                {
                    func_0054d100(sChannels[channel].handle);
                    sChannels[channel].state = HSND_CHANNEL_INACTIVE;
                    sChannels[channel].active = false;
                    sChannels[channel].id = HSND_BGM_NONE;
                }
            }
            else
            {
                if (sChannels[channel].active != false)
                {
                    func_0054d100(sChannels[channel].handle);
                    sChannels[channel].state = HSND_CHANNEL_INACTIVE;
                    sChannels[channel].active = false;
                    sChannels[channel].id = HSND_BGM_NONE;
                }
            }
        }
    }
}

// FUN_0010A240
u8 H_Snd_StartMemoryStream(s16 channelIndex, void* streamData, s16 parameter)
{
    if (channelIndex < HSND_CHANNEL_COUNT)
    {
        sChannels[channelIndex].active = true;
        sChannels[channelIndex].modeArg = parameter;
        sChannels[channelIndex].state = HSND_CHANNEL_INACTIVE;
        sChannels[channelIndex].requestType = HSND_START_MEM_INDEX;
        sChannels[channelIndex].modeData = streamData;
        H_Snd_StartChannel(channelIndex);
    }

    return true;
}

// FUN_0010A2E0
u8 H_Snd_StartAfsTrack(u32 bank, u32 channelIndex, u32 id)
{
    sChannels[channelIndex].active = true;
    sChannels[channelIndex].id = id;
    sChannels[channelIndex].modeArg = bank;
    sChannels[channelIndex].state = HSND_CHANNEL_INACTIVE;
    sChannels[channelIndex].requestType = HSND_START_AFS_TRACK;
    H_Snd_StartChannel(channelIndex);

    return true;
}

// FUN_0010A370
u8 H_Snd_PlayFile(s16 channel, const char* name)
{
    if (channel < HSND_CHANNEL_COUNT)
    {
        sChannels[channel].active = true;
        sChannels[channel].id = 0;
        sChannels[channel].state = HSND_CHANNEL_INACTIVE;
        sChannels[channel].requestType = HSND_START_FILE;
        strcpy(sChannels[channel].name, name);
        H_Snd_StartChannel(channel);
    }

    return true;
}

// FUN_0010A410
u8 H_Snd_PlayBgmVolumeFile(s16 channelIndex, const char* name)
{
    char path[256];

    if (channelIndex < HSND_CHANNEL_COUNT)
    {
        sprintf(path, "BGM:%s", name);
        sChannels[channelIndex].active = true;
        sChannels[channelIndex].id = 0;
        sChannels[channelIndex].state = HSND_CHANNEL_INACTIVE;
        sChannels[channelIndex].requestType = HSND_START_NAMED_STREAM;
        strcpy(sChannels[channelIndex].name, path);
        H_Snd_StartChannel(channelIndex);
    }

    return true;
}

/* Game-side wrapper that forwards to H_SndCom_PlayCue (a sound-effect cue of a loaded bank slot); not an SDK call and not a stream start. */
// FUN_0010A4E0
void H_Snd_PlaySeCue(s32 bank, s32 cueSlot, s32 setNumber, s32 sequenceNumber)
{
    H_SndCom_PlayCue(bank, cueSlot, setNumber, sequenceNumber);
}

/* True while an active channel in 2..4 has a backend status other than 3 (finished); status 4 (the state the AFS load task
 * restarts from) therefore counts as active. Channels 0, 1 and 5 return false; indices above 5 are not range-checked, the caller
 * supplies a valid channel. */
// FUN_0010A500
s32 H_Snd_IsAuxStreamActive(s16 channel)
{
    s16 index;
    s32 result;

    index = channel;
    if (index == 5)
    {
        return false;
    }

    if (index >= 2)
    {
        if (sChannels[index].active != false)
        {
            result = func_0054d148(sChannels[index].handle) != 3;
            return result;
        }
        else
        {
            return false;
        }
    }
    else
    {
        return false;
    }
}

/* Update of the 'H_AfsSetProc' task: formats 'sound/vNNNMMM.afs', starts the AFS load into the task's slot and polls
 * it until finished (restarting while the status is 4), printing the elapsed frames. */
// FUN_0010A5A0
void* H_Snd_AfsLoadTaskUpdate(KwlnTask* task)
{
    HsndStreamTaskWork* work;
    char filename[256];
    s32 status;

    work = task->workData;
    switch (work->state)
    {
        case HSND_AFS_LOAD_TASK_START:
            work->loadWaitTicks = 0;
            sprintf(filename, "sound/v%03d%03d.afs", work->namePart0, work->namePart1);
            if (work->partitionInfo == NULL)
            {
                H_Cdvd_StartAfsLoad(work->partitionId, filename, false, gSndAfsDefaultPartitionWork);
            }
            else
            {
                H_Cdvd_StartAfsLoad(work->partitionId, filename, false, work->partitionInfo);
            }
            work->state = HSND_AFS_LOAD_TASK_WAIT;
            break;

        case HSND_AFS_LOAD_TASK_WAIT:
            work->loadWaitTicks++;
            status = func_0053c268(work->partitionId);
            if (status == 4)
            {
                work->state = HSND_AFS_LOAD_TASK_START;
            }
            else if (status == 3)
            {
                printf("##### AFS =[%03d:%03d]  : TIME[%d] \n", work->namePart0,
                       work->namePart1, work->loadWaitTicks);
                work->state = HSND_AFS_LOAD_TASK_DONE;
            }
            break;

        case HSND_AFS_LOAD_TASK_DONE:
            break;

        default:
            break;
    }

    return KWLNTASK_CONTINUE;
}

// FUN_0010A6D0
void H_Snd_AfsLoadTaskDestroy(KwlnTask* task)
{
    HsndStreamTaskWork* work;

    work = task->workData;
    if (work->cdvd != NULL)
    {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }

    RwFree(work);
}

// FUN_0010A720
u32 H_Snd_PollAndDestroyCompletedAfsLoad(KwlnTask* task)
{
    HsndStreamTaskWork* work;

    work = task->workData;
    if (work->state == HSND_AFS_LOAD_TASK_DONE)
    {
        kwlnTaskDestroyWithHierarchy(task);
        return true;
    }

    return false;
}

/* Creates the 'H_AfsSetProc' task that loads the voice AFS file named by the two numbers into a slot. */
// FUN_0010A770
KwlnTask* H_Snd_CreateAfsLoadTask(KwlnTask* parent, s32 partitionId, void* partitionInfo,
                                 u32 arg0, s32 namePart0, s32 namePart1)
{
    HsndStreamTaskWork* work;
    KwlnTask* task;

    work = HSND_ALLOC(1, 0x24, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent, "H_AfsSetProc", KWLN_PRIO_ETC_DRAW, H_Snd_AfsLoadTaskUpdate,
                          H_Snd_AfsLoadTaskDestroy, work);
    if (task == NULL)
    {
        return NULL;
    }

    work->arg0 = arg0;
    work->namePart0 = namePart0;
    work->namePart1 = namePart1;
    work->partitionId = partitionId;
    work->partitionInfo = partitionInfo;
    return task;
}
