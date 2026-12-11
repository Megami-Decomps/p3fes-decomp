#include "rw/rwcore.h"
#include "h_pad.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwln.h"
#include "sce/eekernel.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Script/scrTraceCode.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "h_cdvd.h"
#include "h_sfdply.h"
#include "h_sfd_async.h"
#include "rw/rpworld.h"
#include "rw/rwplcore.h"
#include "temporary.h"
#include "g_flags.h"
#include "Kosaka/k_assert.h"
#include "Main/admini.h"
#include "rwEngineCalls.h"
#include "sceCalls.h"
// The 2D resource list the movie borrows while it plays; the Sofdec P4 twin names it MovieResourceList.
typedef struct HSfdResourceList
{
    u8 pad_0000[0x10];
    void* entries;          // 0x10
    s32 count;              // 0x14
} HSfdResourceList;
extern HSfdResourceList DAT_0077e4e0;
extern u8 sAsyncWorkerStack[]; // 00803640, 0x20000 bytes
extern u32 _mips_gp0_value;
extern int printf(const char* format, ...);
extern void* func_004cc5c0(const char* path);
extern void* func_00490050(RwStream* stream);
extern u8* func_004b7760(void* object, void* value);
extern void* RpClumpStreamRead(RwStream* stream);
extern void* func_004b69b0(const char* path);
extern void* func_00464540(RwStream* stream);
extern void* func_0048d960(const char* path);
extern void* func_004b79d0(u32 size, const void* source);
extern void* RwTexDictionaryStreamRead(RwStream* stream);
extern void PS2RNA_Init(void);

#define HSFD_ENTRY_COUNT 256
#define HSFD_QUEUE_COUNT 1
#define HSFD_DECODE_SLOTS 6
#define HSFD_STREAM_HINT rwMEMHINTDUR_GLOBAL

typedef struct HSfdQueueSlot HSfdQueueSlot;
typedef struct HSfdAsyncEntry HSfdAsyncEntry;

typedef struct HSfdImage
{
    u32 type;
    u32 width;
    u32 height;
    u32 depth;
    u32 stride;
    u8* pixels;
    u8* palette;
} HSfdImage;

typedef struct HSfdTexture
{
    HSfdImage image;
    u8* palette;
    u32 paletteSize;
} HSfdTexture;

typedef struct HSfdDecodeSlot
{
    s16 state;
    s16 padding02;
    HCdvd* request;
    s16 fileIndex;
    s16 index;
    s32 queueHandle;       // 0x0C
    s32 outputHandle;      // 0x10
    s32 decodeHandle;      // 0x14
    s32 status;            // 0x18
    void* hdAddress;       // 0x1C
    u32 inputSize;         // 0x20
    void* bdAddress;       // 0x24
    u32 intermediateSize;  // 0x28
    void* sqAddress;       // 0x2C
    u32 outputSize;        // 0x30
    void* hdSource;        // 0x34
    void* bdSource;        // 0x38
    void* sqSource;        // 0x3C
    void* completion;      // 0x40
} HSfdDecodeSlot;

struct HSfdQueueSlot
{
    s16 state;
    s16 padding02;
    HSfdAsyncEntry* entry;
};

struct HSfdAsyncEntry
{
    HSfdAsyncEntry* next;
    HSfdAsyncEntry** queue; // 0x04. The link that points at this entry
    RwStream* source;
    RpClump* clump;
    void* world; // Provisional name: the vendor reader func_00490050 is not named, so `world` rests on the callers
    void* resultE;
    void* resultF;
    void* resultG;
    void* resultH;                  // 0x20. Written by hsfdAsyncRequest's ninth parameter
    char name[128];
    char path[128];
    char cacheName[128];
    s32 state;
    u32 requestFlags;
    s32 kind;
    HCdvd* request;
    void* texture;
    void* result1;
    u32 byteCount;
    void* buffer;
    void* animation; // Provisional name: the vendor function func_004b79d0 is not named, so `animation` rests on the requesters
    void* result3;
    void* textureDictionary;
    s16 waitFrames; // Provisional name: a counter nothing reads: the unit (frames) is read from the increment
    u16 padding1D2;
    void* result5;
};
typedef struct HSfdPoolEntry
{
    s32 state;
    HSfdAsyncEntry entry;
} HSfdPoolEntry;
typedef struct HSfdQueueEntry
{
    HSfdAsyncEntry* next;
    HSfdAsyncEntry** queue;
    u8 pad_0008[0x1d0];
} HSfdQueueEntry;

typedef struct HSfdRenderFrame
{
    s8 type;
    s8 command;
    u16 colorR;
    u16 colorG;
    u16 colorB;
    u16 colorA;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
} HSfdRenderFrame;

typedef struct HSfdRenderView
{
    s32 type;
    void* commandSource;
    HSfdRenderFrame* frames;
    u8 pad_000c[0x9C];
    void* texture;
    u8 pad_00ac[0x13C];
    s32 frameIndex;
    u8 pad_01ec[0x1EC];
    s32 currentCommand;
    u8 pad_03dc[0x14C];
    float originX;
    float originY;
    u8 pad_0530[0x100];
    s32 elementCount;
    s32 skyMode;
} HSfdRenderView;

// 40 bytes. One row of the movie table: the file, its size and the fades around it.
typedef struct HSfdMovieDef
{
    s16 rasterKind;         // 0x00. 5: full 640x448 frame, 6: 640x368 letterbox
    u8 pad_0002[0x02];
    const char* path;       // 0x04
    u8 unused0008[0x04]; /* 33 in row 0 (the test\tohyam\staff000.sfd debug entry), 0 elsewhere; never read. */
    s32 maxWidth;           // 0x0C
    s32 maxHeight;          // 0x10
    s32 usesLoopPlayer;     // 0x14
    u8 unused0018[0x04]; /* authored column: 20/30/45/60 on the 10 movies P3CT002/003/004/008/010/019_01/021/029/030_02/002_00; no code reads it (H_SfdPlay_UpdateTask only reads rasterKind, path, maxWidth/Height, usesLoopPlayer, fadeEnabled, fadeStartFrame, fadeOutFrames, fadeInFrames). */
    s32 fadeEnabled;        // 0x1C
    s16 fadeStartFrame;     // 0x20. Frame at which the fade-out starts
    s16 fadeOutFrames;      // 0x22
    s16 fadeInFrames;       // 0x24
    s16 pad_0026;
} HSfdMovieDef;

extern HSfdMovieDef gSfdMovieTable[44];

static s16 sSfdLastMovieId;
static void* sSfdFrameImage;
extern s32 gSfdUnusedWord[]; /* write-only: func_0010cac0 stores 0 in element 0 (sw 0x10cc08), nothing reads it */
static KwlnTask* sSfdPlayTask;
static s16 sSfdPendingMovieId;
static s32 sSfdFrameRows;
static s32 sSfdFrameColumns;
static HSfdQueueEntry sSfdQueueEntries[HSFD_QUEUE_COUNT];
static s32 sSfdThreadIds[HSFD_QUEUE_COUNT];
static HSfdQueueSlot sSfdQueue[HSFD_QUEUE_COUNT];
static HSfdPoolEntry sSfdEntries[HSFD_ENTRY_COUNT];
static HSfdDecodeSlot sSfdDecodeSlots[HSFD_DECODE_SLOTS];

typedef struct HSfdCueEntry
{
    s32 active;
    s16 bank;
    s16 pad_0006;
    s32 param;
} HSfdCueEntry;

static HSfdCueEntry sSfdCueTable[8];

typedef struct HSfdDmaDescriptor
{
    const void* src;
    void* dst;
    u32 size;
    u32 mode;
} HSfdDmaDescriptor;

extern u32 FUN_00512868(void);
extern u32 FUN_0051d5b0(u32 base, u32 stride, u32 count);
extern u64 FUN_0051da48(u32 value);
extern u64 FUN_0051da50(u64 size);
extern u32 FUN_0051d6f8(s32 size);
extern s32 func_0050d3f0(void);
extern s32 func_00502f60(void* threadParam);
extern s32 func_005042a0(s32 threadId, void* arg);
extern s32 FUN_0050d3a0(void);
extern void func_005030f0(s32 threadId);

static s32 sSfdResumePending;
static s32 sSfdResumeThreadId;
extern void func_004b6350(void);
extern void FUN_004b7630(void* param1);

typedef struct EeThreadStatus
{
    s32 status;
    u8 unused0004[0x2C]; /* part of a whole-struct copy; no code reads it */
} EeThreadStatus;

extern void func_00503060(s32 threadId, EeThreadStatus* status);
extern void func_005030d0(s32 threadId);

extern s32 func_0057c680(HSfdPlayerParam* params);
extern void* func_0057d5d8(HSfdPlayerParam* params);
extern void func_0057e378(void* decoder, s32 mode);
extern s32 func_0057e530(void* player, HSfdFrame* frame);
extern void func_0057ee50(void* player);
extern s32 func_00581840(void* player);
extern void func_00584338(void* decoder);
extern void func_0057db58(void* decoder);
extern void func_004b6500(void);
extern void func_004aa5c0(void);
extern s32 func_004c2120(void* value);
extern void func_004b7690(void* value);
extern void K_FldUnit_ResetPcModelSlots(void);
extern void func_003b5ab0(void);
extern void gsUploadRasterTiles(RwRaster* raster, void* pixels, s32 columns, s32 rows);
extern void* func_004fa8f0(s32 channel);
extern void func_004faec0(void* channel, s32 mode, s32 timeout);
extern s32 RwStreamRead(void* stream, void* dst, u32 bytes);
extern void hsfdAsyncWorkerMain(HSfdQueueSlot* queueSlot);

// Release the player and buffers and put the movie task back to idle; inlined at each exit of the update.
static inline void H_SfdPlay_Release(HSfd* work)
{
    if (work->decoder != NULL)
    {
        if (work->usesLoopPlayer != 0)
        {
            func_00584338(work->decoder);
        }
        func_0057db58(work->decoder);
        work->decoder = NULL;
    }

    if (work->decoderWork != NULL)
    {
        RwFree(work->decoderWork);
        work->decoderWork = NULL;
    }

    if (work->displayBuffer != NULL)
    {
        RwFree(work->displayBuffer);
        work->displayBuffer = NULL;
        sSfdFrameImage = NULL;
    }

    if (work->renderTarget != NULL)
    {
        func_004cde90(work->renderTarget);
        work->renderTarget = NULL;
    }

    datSetFlag(FLG_HIDE_DATE_HUD, 0);
    work->stateTimer = 0;
    work->state = HSFD_STATE_IDLE;
}

/* Movie task update. States: 0 idle; 2 wait for the fade-out, then run the start-up ticks (the player, buffers, raster and
 * the four screen quads are created on tick 10); 3 fade the movie in, 4 play, 5 fade it out; 6 release everything; 7-10
 * count 30 frames down and release; 11 report that the decoder memory could not be allocated.
 * measured: opt_loop_invariants on hoists the quad loop invariants (near-Z base, table base, 255.0f) and the unsigned alpha
 * conversions out of the three vertex loops, as retail does (246 -> 204 edit instructions at the first typed draft); the P4 twin
 * movieNativeTaskUpdate (k_fldrc_inferred_00468d10.c) carries the same pragma. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0010A860
void* H_SfdPlay_UpdateTask(KwlnTask* sfdPlayTask)
{
    HSfd* work = (HSfd*)sfdPlayTask->workData;
    HSfdFrame frame;
    HSfdPlayerParam* params;
    f32 recipNear;
    f32 screenWidth;
    f32 screenHeight;
    f32 recipZ;
    f32 uMax;
    f32 vMax;
    s32 textureWidth;
    s32 textureHeight;
    s32 maxWidth;
    s32 maxHeight;
    s32 status;
    s32 savedFog;
    u8 fadeInAlpha;
    u32 fadeOutAlpha;
    s16 i;
    s16 j;
    s16 k;
    RwV2d position;
    void* player;
    void* decoderWork;

    switch (work->state)
    {
    case HSFD_STATE_IDLE:
        if (work->ownsCamera != 0)
        {
            work->ownsCamera = 0;
            func_004aa550(kwlnGetMainCamera());
            func_004b6350();
            FUN_004b7630(&DAT_0077e4e0);
        }
        if (work->isStart != 0)
        {
            work->fadeOutFrame = 0;
            work->fadeInFrame = 0;
            work->state = HSFD_STATE_WAIT_FOR_FADE;
        }
        break;
    case HSFD_STATE_WAIT_FOR_FADE:
        recipNear = 1.0f / kwlnGetMainCamera()->nearPlane;
        sSfdPendingMovieId = -1;
        if (H_Fade_IsFadeOutDone() == 0)
        {
            return KWLNTASK_CONTINUE;
        }
        work->stateTimer++;
        if (work->stateTimer == 1)
        {
            func_004b6500();
            func_004aa5c0();
            work->ownsCamera = 1;
            K_FldUnit_ResetPcModelSlots();
            adminiForcePassedCheck();
        }
        if (work->stateTimer == 3)
        {
            func_003b5ab0();
        }
        if (work->stateTimer == 6)
        {
            if (func_004c2120(DAT_0077e4e0.entries) != 0)
            {
                K_Assert("h_sfdply.c", 0x180);
            }
            func_004b7690(&DAT_0077e4e0);
        }
        if (work->stateTimer == 10)
        {
            printf("##### MOVIE START #####\n");
            H_Pad_IgnoreRumbleCallback(0, -1, 0, -1);
            datSetFlag(FLG_HIDE_DATE_HUD, 1);
            work->usesLoopPlayer = gSfdMovieTable[work->id].usesLoopPlayer;
            params = &work->params;
            memset(params, 0, sizeof(*params));
            params->component = 0x11;
            params->mode = 1;
            params->maxBitRate = 0x4C4B40;
            params->maxWidth = gSfdMovieTable[work->id].maxWidth;
            params->maxHeight = gSfdMovieTable[work->id].maxHeight;
            params->maxSkip = 2;
            params->bufferSeconds = 1;
            params->bufferFormat = 2;
            params->workSize = func_0057c680(params);
            datSetFlag(FLG_SFD_ALLOC_MAY_FAIL, 1);
            work->decoderWork = RwMalloc(params->workSize + 0x40, HSFD_STREAM_HINT);
            work->displayBuffer = RwCalloc(1, 0x118000, HSFD_STREAM_HINT);
            datSetFlag(FLG_SFD_ALLOC_MAY_FAIL, 0);
            decoderWork = work->decoderWork;
            if (decoderWork == NULL || work->displayBuffer == NULL)
            {
                if (work->isStart != 0)
                {
                    return KWLNTASK_STOP;
                }
                H_SfdPlay_Release(work);
                return KWLNTASK_CONTINUE;
            }
            params->work = decoderWork;
            work->streamDescriptor = decoderWork;
            player = func_0057d5d8(params);
            if (player == NULL)
            {
                RwFree(work->decoderWork);
                work->decoderWork = NULL;
                if (work->displayBuffer != NULL)
                {
                    RwFree(work->displayBuffer);
                    work->displayBuffer = NULL;
                    sSfdFrameImage = NULL;
                }
            }
            func_0057e378(player, 0);
            work->decoder = player;
            if (work->usesLoopPlayer != 0)
            {
                H_Cdvd_StartPlayback(player, gSfdMovieTable[work->id].path, 1);
            }
            else
            {
                H_Cdvd_StartPlayback(player, gSfdMovieTable[work->id].path, 0);
            }
            datSetFlag(FLG_SFD_ALLOC_MAY_FAIL, 1);
            switch (gSfdMovieTable[work->id].rasterKind)
            {
            case 5:
                work->renderTarget = RwRasterCreate(640, 448, 0x20, 0x584);
                break;
            case 6:
                work->renderTarget = RwRasterCreate(640, 368, 0x20, 0x584);
                break;
            }
            datSetFlag(FLG_SFD_ALLOC_MAY_FAIL, 0);
            if (work->renderTarget == NULL)
            {
                if (work->isStart != 0)
                {
                    return KWLNTASK_STOP;
                }
                H_SfdPlay_Release(work);
                return KWLNTASK_CONTINUE;
            }
            for (i = 0; i < 4; i++)
            {
                work->quads[i].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
                work->quads[i].u.els.recipZ = recipNear;
                if (gSfdMovieTable[work->id].fadeEnabled != 0)
                {
                    work->quads[i].u.els.color.r = 255.0f;
                    work->quads[i].u.els.color.g = 255.0f;
                    work->quads[i].u.els.color.b = 255.0f;
                    work->quads[i].u.els.color.a = 0.0f;
                    work->fadeOutFrames = gSfdMovieTable[work->id].fadeOutFrames;
                    work->unused01e8 = 0;
                    work->state = HSFD_STATE_FADE_IN;
                }
                else
                {
                    work->quads[i].u.els.color.r = 255.0f;
                    work->quads[i].u.els.color.g = 255.0f;
                    work->quads[i].u.els.color.b = 255.0f;
                    work->quads[i].u.els.color.a = 255.0f;
                    work->state = HSFD_STATE_FADE_IN;
                }
            }
            screenWidth = (f32)kwlnGetMainCamera()->frameBuffer->width;
            screenHeight = (f32)kwlnGetMainCamera()->frameBuffer->height;
            recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
            if (gSfdMovieTable[work->id].rasterKind == 5)
            {
                work->quads[0].u.els.scrVertex.x = 0.0f;
                work->quads[1].u.els.scrVertex.x = 0.0f;
                work->quads[2].u.els.scrVertex.x = screenWidth;
                work->quads[3].u.els.scrVertex.x = screenWidth;
                work->quads[0].u.els.scrVertex.y = 0.0f;
                work->quads[1].u.els.scrVertex.y = screenHeight;
                work->quads[2].u.els.scrVertex.y = 0.0f;
                work->quads[3].u.els.scrVertex.y = screenHeight;
            }
            else
            {
                work->quads[0].u.els.scrVertex.x = 0.0f;
                work->quads[1].u.els.scrVertex.x = 0.0f;
                work->quads[2].u.els.scrVertex.x = screenWidth;
                work->quads[3].u.els.scrVertex.x = screenWidth;
                work->quads[0].u.els.scrVertex.y = 40.0f;
                work->quads[1].u.els.scrVertex.y = screenHeight - 40.0f;
                work->quads[2].u.els.scrVertex.y = 40.0f;
                work->quads[3].u.els.scrVertex.y = screenHeight - 40.0f;
            }
            work->quads[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
            work->quads[1].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
            work->quads[2].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
            work->quads[3].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
            textureWidth = 16;
            textureHeight = 16;
            maxWidth = gSfdMovieTable[work->id].maxWidth + 1;
            maxHeight = gSfdMovieTable[work->id].maxHeight + 1;
            while (maxWidth > textureWidth)
            {
                textureWidth *= 2;
            }
            while (maxHeight > textureHeight)
            {
                textureHeight *= 2;
            }
            work->quads[0].u.els.u = 0.0f;
            work->quads[1].u.els.u = 0.0f;
            uMax = (f32)maxWidth / (f32)textureWidth;
            work->quads[2].u.els.u = uMax;
            work->quads[3].u.els.u = uMax;
            work->quads[0].u.els.v = 0.0f;
            vMax = (f32)maxHeight / (f32)textureHeight;
            work->quads[1].u.els.v = vMax;
            work->quads[2].u.els.v = 0.0f;
            work->quads[3].u.els.v = vMax;
            work->quads[0].u.els.recipZ = recipZ;
            work->quads[1].u.els.recipZ = recipZ;
            work->quads[2].u.els.recipZ = recipZ;
            work->quads[3].u.els.recipZ = recipZ;
        }
        break;
    case HSFD_STATE_FADE_IN:
    case HSFD_STATE_PLAYING:
    case HSFD_STATE_FADE_OUT:
        if (work->id == 1 || work->id == 35)
        {
            if (gPads[HPAD_PORT_1].btn.justPressed & 0x9FF)
            {
                work->state = HSFD_STATE_CLEANUP;
            }
        }
        else if (work->id != 32 && work->id != 33 && work->id != 42)
        {
            if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_START)
            {
                work->state = HSFD_STATE_CLEANUP;
            }
        }
        func_0057e530(work->decoder, &frame);
        if (frame.buffer != NULL)
        {
            if (work->state == HSFD_STATE_PLAYING)
            {
                if (gSfdMovieTable[work->id].fadeEnabled != 0 &&
                    frame.frameNumber >= gSfdMovieTable[work->id].fadeStartFrame)
                {
                    if (work->id == 24 || work->id == 28 || work->id == 41)
                    {
                        H_Fade_SetType(8);
                        H_Fade_SetCustomColor(255, 255, 255);
                    }
                    else if (work->id == 23 || work->id == 10 || work->id == 15)
                    {
                        H_Fade_SetType(8);
                        H_Fade_SetCustomColor(15, 31, 40);
                    }
                    work->fadeOutFrame = 0;
                    work->state = HSFD_STATE_FADE_OUT;
                    if (sSfdPendingMovieId != -1)
                    {
                        sSfdLastMovieId = sSfdPendingMovieId;
                        sSfdPendingMovieId = -1;
                    }
                }
            }
            work->frameWidth = frame.width;
            work->frameHeight = frame.height;
            sSfdFrameColumns = frame.macroblockWidth;
            sSfdFrameRows = frame.macroblockHeight;
            func_004faec0(func_004fa8f0(2), 0, 0);
            memcpy(work->displayBuffer, frame.buffer, work->frameWidth * work->frameHeight * 4);
            sSfdFrameImage = work->displayBuffer;
            work->frame = frame;
            if (work->state == HSFD_STATE_FADE_IN)
            {
                if (gSfdMovieTable[work->id].fadeInFrames == 0)
                {
                    fadeInAlpha = 0xFF;
                }
                else
                {
                    work->fadeInFrame++;
                    if (work->fadeInFrame == gSfdMovieTable[work->id].fadeInFrames)
                    {
                        work->state = HSFD_STATE_PLAYING;
                    }
                    fadeInAlpha = ((work->fadeInFrame * 0xFF) / gSfdMovieTable[work->id].fadeInFrames) & 0xFF;
                }
                for (j = 0; j < 4; j++)
                {
                    work->quads[j].u.els.color.r = 255.0f;
                    work->quads[j].u.els.color.g = 255.0f;
                    work->quads[j].u.els.color.b = 255.0f;
                    work->quads[j].u.els.color.a = (f32)fadeInAlpha;
                }
            }
            if (work->state == HSFD_STATE_FADE_OUT)
            {
                work->fadeOutFrame++;
                fadeOutAlpha = (0xFF - (((work->fadeOutFrame * 0xFF) / gSfdMovieTable[work->id].fadeOutFrames) & 0xFF)) & 0xFF;
                if (work->fadeOutFrame >= gSfdMovieTable[work->id].fadeOutFrames)
                {
                    work->state = HSFD_STATE_CLEANUP;
                }
                for (k = 0; k < 4; k++)
                {
                    work->quads[k].u.els.color.r = 255.0f;
                    work->quads[k].u.els.color.g = 255.0f;
                    work->quads[k].u.els.color.b = 255.0f;
                    work->quads[k].u.els.color.a = (f32)fadeOutAlpha;
                }
            }
        }
        func_0057ee50(work->decoder);
        status = func_00581840(work->decoder);
        if ((u32)(status - 3) < 2)
        {
            work->state = HSFD_STATE_CLEANUP;
        }
        else if (RwCameraBeginUpdate(kwlnGetMainCamera()) != NULL)
        {
            RwRenderStateGet(rwRENDERSTATEFOGENABLE, &savedFog);
            RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
            FUN_004f1780(work->renderTarget, 1);
            if (sSfdFrameImage != NULL)
            {
                gsUploadRasterTiles(work->renderTarget, sSfdFrameImage, sSfdFrameColumns, sSfdFrameRows);
                RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
                work->playerStatus = status;
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
                RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
                RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
                RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDDESTCOLOR);
                RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
                RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
                RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, 3);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, work->renderTarget);
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work->quads, 4);
            }
            FUN_004f1780(work->renderTarget, 0);
            RwRenderStateSet(rwRENDERSTATEFOGENABLE, savedFog);
            RwCameraEndUpdate(kwlnGetMainCamera());
        }
        break;
    case HSFD_STATE_CLEANUP:
        if (sSfdPendingMovieId != -1)
        {
            sSfdLastMovieId = sSfdPendingMovieId;
            sSfdPendingMovieId = -1;
        }
        if (work->id == 24 || work->id == 28)
        {
            H_Fade_SetType(8);
            H_Fade_SetCustomColor(255, 255, 255);
        }
        if (work->isStart != 0)
        {
            return KWLNTASK_STOP;
        }
        H_SfdPlay_Release(work);
        break;
    case HSFD_STATE_COUNTDOWN:
        work->stateTimer = 30;
        work->state = HSFD_STATE_COUNTDOWN_8;
        /* fall through */
    case HSFD_STATE_COUNTDOWN_8:
        work->state = HSFD_STATE_COUNTDOWN_9;
        /* fall through */
    case HSFD_STATE_COUNTDOWN_9:
        work->state = HSFD_STATE_COUNTDOWN_WAIT;
        /* fall through */
    case HSFD_STATE_COUNTDOWN_WAIT:
        work->stateTimer--;
        if (work->stateTimer == 0)
        {
            if (work->isStart != 0)
            {
                return KWLNTASK_STOP;
            }
            H_SfdPlay_Release(work);
        }
        break;
    case HSFD_STATE_NO_MEMORY:
        position.x = 2.0f;
        position.y = 10.0f;
        H_Dbprt_FmtAt(position, "MOVIE:NOT ENOUGH MEMORY");
        position.x = 2.0f;
        position.y = 11.0f;
        H_Dbprt_FmtAt(position, "PUSH UP");
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_TRIANGLE)
        {
            if (work->isStart != 0)
            {
                return KWLNTASK_STOP;
            }
            H_SfdPlay_Release(work);
            return KWLNTASK_CONTINUE;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

/* Destroy of the movie task: releases the decoder (and loop player), its work and display buffers and the render
 * target, clears the date-HUD hide flag and, when the task owned the camera, restores the camera state. */
// FUN_0010BB00
void H_SfdPlay_DestroyTask(KwlnTask* sfdPlayTask)
{
    HSfd* work;

    work = (HSfd*)sfdPlayTask->workData;

    if (work->decoder != NULL)
    {
        if (work->usesLoopPlayer != 0)
        {
            func_00584338(work->decoder);
        }
        func_0057db58(work->decoder);
        work->decoder = NULL;
    }

    if (work->decoderWork != NULL)
    {
        RwFree(work->decoderWork);
        work->decoderWork = NULL;
    }

    if (work->displayBuffer != NULL)
    {
        RwFree(work->displayBuffer);
        work->displayBuffer = NULL;
        sSfdFrameImage = NULL;
    }

    if (work->renderTarget != NULL)
    {
        func_004cde90(work->renderTarget);
        work->renderTarget = NULL;
    }

    datSetFlag(FLG_HIDE_DATE_HUD, 0);

    if (work->isStart == 0)
    {
        sSfdPlayTask = NULL;
    }

    if (work->ownsCamera != 0)
    {
        work->ownsCamera = 0;
        func_004aa550(kwlnGetMainCamera());
        func_004b6350();
        FUN_004b7630(&DAT_0077e4e0);
    }

    RwFree(work);
}

// FUN_0010BC20
KwlnTask* H_SfdPlay_CreateTask(KwlnTask* parent, s16 movieId)
{
    HSfd* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(HSfd), HSFD_STREAM_HINT);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent, "H_SfdPlay", 7383, H_SfdPlay_UpdateTask,
                          H_SfdPlay_DestroyTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    work->isStart = true;
    work->id = movieId;
    return task;
}

// Provisional name: role read from the body and callers (Creates the movie player task for the staff roll (starts movie `id` ...)
// FUN_0010BCE0
KwlnTask* H_SfdPlay_CreateTaskForStaffRoll(KwlnTask* parent, s32 id)
{
    HSfd* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(HSfd), HSFD_STREAM_HINT);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent, "H_SfdPlay", 7383, H_SfdPlay_UpdateTask,
                          H_SfdPlay_DestroyTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    work->isStart = true;
    work->id = id;
    work->ownsCamera = false;
    return task;
}

// FUN_0010BDA0
KwlnTask* H_SfdPlay_CreateTaskIdle(KwlnTask* parent)
{
    HSfd* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(HSfd), HSFD_STREAM_HINT);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent, "H_SfdPlay", 7383, H_SfdPlay_UpdateTask,
                          H_SfdPlay_DestroyTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    work->id = HSFD_ORPHEUSAWAKENING;
    work->isStart = false;
    work->ownsCamera = false;
    sSfdPlayTask = task;
    return task;
}

/* Script command CALL_MOVIE: creates the idle movie task when none exists, then sets the movie id from the script
 * parameter and puts the task in the state that waits for the fade. */
// FUN_0010BE60
u32 H_SfdPlayCmd_CALL_MOVIE(void)
{
    HSfd* work;
    HSfd* newWork;
    KwlnTask* task;
    s32 id;

    id = scrGetIntPara(0);
    if (sSfdPlayTask == NULL)
    {
        newWork = RwCalloc(1, sizeof(HSfd), HSFD_STREAM_HINT);
        if (newWork != NULL)
        {
            task = kwlnTaskCreate(NULL, "H_SfdPlay", 7383, H_SfdPlay_UpdateTask,
                                  H_SfdPlay_DestroyTask, newWork);
            if (task != NULL)
            {
                newWork->id = HSFD_ORPHEUSAWAKENING;
                newWork->isStart = false;
                newWork->ownsCamera = false;
                sSfdPlayTask = task;
            }
        }
    }

    work = (HSfd*)sSfdPlayTask->workData;
    work->id = id;
    work->stateTimer = 0;
    work->fadeOutFrame = 0;
    work->fadeInFrame = 0;
    work->state = HSFD_STATE_WAIT_FOR_FADE;
    work->streamFlags = 0;
    return true;
}

// FUN_0010BF40
u32 H_SfdPlayCmd_MOVIE_SYNC(void)
{
    if (sSfdPlayTask == NULL)
    {
        return true;
    }

    return ((HSfd*)sSfdPlayTask->workData)->state == HSFD_STATE_IDLE;
}

// FUN_0010BF70
void hsfdAsyncSuspendWorker(void)
{
    s32 wasEnabled;
    EeThreadStatus threadStatus;

    wasEnabled = func_0050d3f0();
    if (sSfdResumePending != 0)
    {
        func_00503060(sSfdResumeThreadId, &threadStatus);
        if ((threadStatus.status != 0xc) && (threadStatus.status != 8))
        {
            func_005030d0(sSfdResumeThreadId);
        }
    }
    if (wasEnabled == 0)
    {
        FUN_0050d3a0();
    }
}

// FUN_0010BFF0
void hsfdAsyncResumeWorker(void)
{
    s32 wasEnabled;

    wasEnabled = func_0050d3f0();
    if (sSfdResumePending != 0)
    {
        func_005030f0(sSfdResumeThreadId);
    }
    if (wasEnabled == 0)
    {
        FUN_0050d3a0();
    }
}

// Provisional name: the name states the writer's meaning; no reader confirms that the word is a ready flag
extern s32 sHsfdAsyncInitialized;

/* Initialises the async resource loader: clears the 256 request entries and creates and starts the worker thread of
 * the queue. */
// FUN_0010C050
void hsfdAsyncInit(void)
{
    typedef struct HSfdThreadParam
    {
        s32 status;
        void (*function)(HSfdQueueSlot*);
        void* stack;
        s32 stackSize;
        void* gpReg;
        s32 initialPriority;
        s32 currentPriority;
        u32 attributes;
        u32 option;
    } HSfdThreadParam;
    HSfdPoolEntry* entries;
    HSfdQueueEntry* queueEntry;
    s16 entryIndex;
    s16 queueIndex;
    s32* threadIdSlot;
    HSfdThreadParam thread;

    entryIndex = 0;
    entries = sSfdEntries;
    while (entryIndex < HSFD_ENTRY_COUNT)
    {
        entries[entryIndex].state = HSFD_ASYNC_STATE_NEW;
        entryIndex++;
    }

    for (queueIndex = 0; queueIndex < HSFD_QUEUE_COUNT; queueIndex++)
    {
        queueEntry = &sSfdQueueEntries[queueIndex];
        queueEntry->next = NULL;
        queueEntry->queue = NULL;
        sSfdQueue[queueIndex].state = 0;
        thread.function = hsfdAsyncWorkerMain;
        thread.stack = sAsyncWorkerStack;
        thread.stackSize = 0x20000;
        thread.gpReg = &_mips_gp0_value;
        thread.initialPriority = 0x1C;
        threadIdSlot = &sSfdThreadIds[queueIndex];
        *threadIdSlot = func_00502f60(&thread);
        func_005042a0(*threadIdSlot, &sSfdQueue[queueIndex]);
    }
    sHsfdAsyncInitialized = 1;
}

/* Takes a free slot of the async-entry pool, or NULL when every slot is in use. */
static inline HSfdAsyncEntry* hsfdAllocEntry(void)
{
    s16 index;

    for (index = 0; index < HSFD_ENTRY_COUNT; index++)
    {
        if (sSfdEntries[index].state == HSFD_ASYNC_STATE_NEW)
        {
            sSfdEntries[index].state = HSFD_ASYNC_STATE_WAIT_FILE;
            memset(&sSfdEntries[index].entry, 0, sizeof(HSfdAsyncEntry));
            return &sSfdEntries[index].entry;
        }
    }

    return NULL;
}

/* measured: hsfdAsyncRequest nd 25 -> 0 with opt_loop_invariants on (the queue-tail walk keeps its link in a register). */
#pragma push
#pragma opt_loop_invariants on
/* Queues an async load (kind, resource name, path, flags, source stream, buffer, cache name, extra results) at the
 * tail of the request list and returns the entry. */
// FUN_0010C1A0
HSfdAsyncEntry* hsfdAsyncRequest(s32 kind, const char* resourceName, const char* path,
                               s32 requestFlags, RwStream* sourceStream, void* buffer,
                               s32 byteCount, const char* cacheName,
                               void* animationParam, void* result3, const char* file, s32 line)
{
    HSfdAsyncEntry** link;
    HSfdAsyncEntry* entry;
    s32 enabled;

    link = &sSfdQueueEntries[0].next;
    enabled = FUN_0050d3a0();
    for (;;)
    {
        if (*link == NULL)
        {
            entry = hsfdAllocEntry();
            entry->next = NULL;
            entry->name[0] = '\0';
            if (resourceName != NULL)
            {
                strcpy(entry->name, resourceName);
            }
            entry->path[0] = '\0';
            if (path != NULL)
            {
                strcpy(entry->path, path);
            }
            entry->source = sourceStream;
            entry->state = HSFD_ASYNC_STATE_NEW;
            entry->requestFlags = requestFlags;
            entry->kind = kind;
            entry->buffer = buffer;
            entry->byteCount = byteCount;
            entry->cacheName[0] = '\0';
            entry->resultH = animationParam;
            entry->result3 = result3;
            entry->waitFrames = 0;
            if (cacheName != NULL)
            {
                strcpy(entry->cacheName, cacheName);
            }
            entry->queue = link;
            *link = entry;
            if (enabled != 0)
            {
                func_0050d3f0();
            }
            return entry;
        }
        link = &(*link)->next;
    }
}
#pragma pop

/* measured: hsfdAsyncTakeResult nd 104 -> 0 with opt_loop_invariants on (the pool base is hoisted out of the release loop). */
#pragma push
#pragma opt_loop_invariants on
/* Returns the result of a finished async request (by its kind), unlinks and releases the entry and sets *wasReady;
 * returns NULL with wasReady 0 while it is not finished. */
// FUN_0010C3A0
void* hsfdAsyncTakeResult(HSfdAsyncEntry* entry, u32* wasReady, RwStream** sourceStream)
{
    HSfdAsyncEntry** queue;
    void* result;
    s32 wasEnabled;
    s16 i;

    if (entry == NULL)
    {
        return NULL;
    }

    wasEnabled = FUN_0050d3a0();
    if ((entry->state == HSFD_ASYNC_STATE_DONE) && (entry->queue != NULL))
    {
        queue = entry->queue;
        *queue = entry->next;
        if (entry->next != NULL)
            entry->next->queue = queue;

        switch (entry->kind)
        {
            case HSFD_ASYNC_TEXTURE:
                result = entry->texture;
                break;
            case HSFD_ASYNC_WORLD:
                result = entry->world;
                *sourceStream = entry->source;
                break;
            case HSFD_ASYNC_CLUMP:
                RwFrameUpdateObjects(entry->clump->object.parent);
                result = entry->clump;
                if (sourceStream != NULL)
                    *sourceStream = entry->source;
                break;
            case HSFD_ASYNC_KIND_3:
                result = entry->resultE;
                break;
            case HSFD_ASYNC_KIND_4:
                result = entry->result1;
                if (sourceStream != NULL)
                    *sourceStream = entry->source;
                break;
            case HSFD_ASYNC_KIND_5:
                result = entry->resultF;
                if (sourceStream != NULL)
                    *sourceStream = entry->source;
                break;
            case HSFD_ASYNC_KIND_6:
                result = entry->resultG;
                break;
            case HSFD_ASYNC_ANIMATION:
                result = entry->animation;
                if (sourceStream != NULL)
                    *sourceStream = entry->source;
                break;
            case HSFD_ASYNC_TEXTURE_DICTIONARY:
                result = entry->textureDictionary;
                if (sourceStream != NULL)
                    *sourceStream = entry->source;
                break;
            case HSFD_ASYNC_KIND_9:
                result = entry->result5;
                break;
        }

        for (i = 0; i < HSFD_ENTRY_COUNT; i++)
        {
            if (sSfdEntries[i].state != HSFD_ASYNC_STATE_NEW &&
                entry == &sSfdEntries[i].entry)
            {
                sSfdEntries[i].state = HSFD_ASYNC_STATE_NEW;
                break;
            }
        }
        *wasReady = true;
        if (wasEnabled != 0)
            func_0050d3f0();
        return result;
    }

    *wasReady = false;
    if (wasEnabled != 0)
        func_0050d3f0();
    return NULL;
}
#pragma pop

/* measured: hsfdAsyncStepQueue edit instructions 26 -> 15 with opt_loop_invariants on (retail hoists the constant 3 of the state switch out of the entry walk). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0010C5F0 NONMATCHING
// Residual: 1 edit instruction. The guard plus a do-while whose bottom test is only reached by the `continue` (13 -> 1: the `for (;;)` form folds the second
// test into `bnez`, and `while (entry != NULL)` adds the rotated entry jump) leaves retail's state 3 tail `beqz $s1, +4; nop; b top` where ours has `bnez $s1, top`.
// HSfdAsyncEntry.requestFlags is u32, H_Cdvd_Request's parameter type: that moved the flags load behind the path address (15 -> 13). The shared dispatch block is entered
// from case 0 by one forward goto, as in retail.
void hsfdAsyncStepQueue(void)
{
    s16 queueIndex;
    HSfdAsyncEntry* entry;
    s32 enabled;

    for (queueIndex = 0; queueIndex < HSFD_QUEUE_COUNT; queueIndex++)
    {
        entry = sSfdQueueEntries[queueIndex].next;
        if (entry != NULL)
        {
            do
            {
                switch (entry->state)
                {
                    case HSFD_ASYNC_STATE_NEW:
                        if (entry->path[0] != '\0')
                        {
                            enabled = FUN_0050d3a0();
                            entry->request = H_Cdvd_Request(entry->path, entry->requestFlags);
                            if (enabled != 0)
                            {
                                func_0050d3f0();
                            }
                            entry->state = HSFD_ASYNC_STATE_WAIT_FILE;
                        }
                        else
                        {
                            entry->request = NULL;
                            enabled = 0;
                            goto dispatch;
                        }
                        break;
                    case HSFD_ASYNC_STATE_WAIT_FILE:
                        enabled = FUN_0050d3a0();
                        if (H_Cdvd_IsFileLoaded(entry->request) != 0)
                        {
                            if (enabled != 0)
                            {
                                func_0050d3f0();
                            }
                            enabled = 0;
    dispatch:
                            sSfdQueue[queueIndex].state = 1;
                            sSfdQueue[queueIndex].entry = entry;
                            entry->state = HSFD_ASYNC_STATE_WORKER;
                            WakeupThread(sSfdThreadIds[queueIndex]);
                        }
                        if (enabled != 0)
                        {
                            func_0050d3f0();
                        }
                        break;
                    case HSFD_ASYNC_STATE_WORKER:
                        entry->waitFrames++;
                        break;
                    case HSFD_ASYNC_STATE_DONE:
                        entry = entry->next;
                        if (entry == NULL)
                        {
                            return;
                        }
                        if (entry != NULL)
                        {
                            continue;
                        }
                        break;
                }
                break;
            } while (entry != NULL);
        }
    }
}
#pragma pop

// FUN_0010C7D0
void hsfdAsyncWorkerMain(HSfdQueueSlot* queueSlot)
{
    HSfdAsyncEntry* next;
    s32 enabled;

    for (;;)
    {
        PS2RNA_Init();
        switch (queueSlot->state)
        {
            case 0:
                break;
            case 1:
                for (;;)
                {
                switch (queueSlot->entry->kind)
                {
                    case HSFD_ASYNC_TEXTURE:
                        if (queueSlot->entry->cacheName[0] != '\0')
                            func_004cc5c0(queueSlot->entry->cacheName);
                        queueSlot->entry->texture = RwTextureRead(queueSlot->entry->name, 0);
                        func_004cc5c0("");
                        break;
                    case HSFD_ASYNC_WORLD:
                        if (queueSlot->entry->cacheName[0] != '\0')
                            func_004cc5c0(queueSlot->entry->cacheName);
                        queueSlot->entry->world = func_00490050(queueSlot->entry->source);
                        func_004cc5c0("");
                        break;
                    case HSFD_ASYNC_CLUMP:
                        if (queueSlot->entry->cacheName[0] != '\0')
                            func_004cc5c0(queueSlot->entry->cacheName);
                        if (queueSlot->entry->result3 != NULL)
                            func_004b7760(&DAT_0077e4e0, queueSlot->entry->result3);
                        queueSlot->entry->clump = RpClumpStreamRead(queueSlot->entry->source);
                        func_004cc5c0("");
                        break;
                    case HSFD_ASYNC_KIND_3:
                        queueSlot->entry->resultE = func_004b69b0(queueSlot->entry->name);
                        break;
                    case HSFD_ASYNC_KIND_4:
                        queueSlot->entry->result1 = (void*)RwStreamRead(queueSlot->entry->source,
                                                             queueSlot->entry->buffer,
                                                             queueSlot->entry->byteCount);
                        /* retail falls through into case 5 */
                    case HSFD_ASYNC_KIND_5:
                        queueSlot->entry->resultF = func_00464540(queueSlot->entry->source);
                        break;
                    case HSFD_ASYNC_KIND_6:
                        queueSlot->entry->resultG = func_0048d960(queueSlot->entry->name);
                        break;
                    case HSFD_ASYNC_ANIMATION:
                        queueSlot->entry->animation = func_004b79d0((u32)queueSlot->entry->resultH,
                                                       queueSlot->entry->source);
                        break;
                    case HSFD_ASYNC_TEXTURE_DICTIONARY:
                        queueSlot->entry->textureDictionary = RwTexDictionaryStreamRead(queueSlot->entry->source);
                        break;
                    case HSFD_ASYNC_KIND_9:
                        queueSlot->entry->result5 = func_004b45b0(0, queueSlot->entry->source);
                        break;
                }

                if (queueSlot->entry->request != NULL)
                {
                    enabled = FUN_0050d3a0();
                    H_Cdvd_Destroy(queueSlot->entry->request);
                    queueSlot->entry->request = NULL;
                    if (enabled != 0)
                        func_0050d3f0();
                }

                    enabled = FUN_0050d3a0();
                    queueSlot->entry->state = HSFD_ASYNC_STATE_DONE;
                    next = queueSlot->entry->next;
                    if ((next != NULL) && (next->state == HSFD_ASYNC_STATE_NEW) && (next->path[0] == '\0'))
                    {
                        next->state = HSFD_ASYNC_STATE_WORKER;
                        queueSlot->entry = next;
                        if (enabled != 0)
                            func_0050d3f0();
                        continue;
                    }
                    queueSlot->state = 0;
                    if (enabled != 0)
                        func_0050d3f0();
                    break;
                }
                break;
        }
    }
}

#pragma opt_common_subs reset
/* measured: retail hoists the slot base out of the six-slot loop. */
#pragma opt_loop_invariants on
/* Initialises the sound-bank system: the IOP commands, the cue table and the six bank slots with their upload
 * buffers. */
// FUN_0010CAC0
void func_0010cac0(void)
{
    s16 i;
    s16 j;

    FUN_00512868();
    FUN_0051da48(0);
    FUN_0051da50(0x20);
    FUN_0051d5b0((u32)sSfdCueTable, 0x20, 0);
    func_0051db00(0, 0x8F, 0);
    func_0051db00(3, 0x83, 0x105, 0x3C, 0);
    func_0051db00(3, 0x84, 0x3C, 0x3C);
    func_0051db00(3, 0x82, 1);
    FUN_005129c0(1, 0x8010, 0x800, 0xFC0);
    FUN_005129c0(1, 0x8010, 0x801, 0xFCC);
    func_0051db00(3, 0x80, 0x7F, 0x7F);

    for (i = 0; i < HSFD_DECODE_SLOTS; i++)
    {
        sSfdDecodeSlots[i].state = 0;
        sSfdDecodeSlots[i].request = NULL;
        sSfdDecodeSlots[i].status = 0;
        sSfdDecodeSlots[i].index = i;
    }
    j = 0;
    gSfdUnusedWord[0] = 0;
    for (; j < 16; j++)
        ;

    sSfdDecodeSlots[0].bdAddress = (u8*)FUN_0051d6f8(0x96000);
    sSfdDecodeSlots[1].bdAddress = (u8*)FUN_0051d6f8(0xAF000);
    sSfdDecodeSlots[2].bdAddress = (u8*)FUN_0051d6f8(0x19000);
    sSfdDecodeSlots[3].bdAddress = (u8*)FUN_0051d6f8(0x19000);
    sSfdDecodeSlots[4].bdAddress = (u8*)FUN_0051d6f8(0x19000);
    sSfdDecodeSlots[5].bdAddress = (u8*)FUN_0051d6f8(0x19000);
}
#pragma opt_loop_invariants reset


/* W318 measured: opt_loop_invariants on changes cdd0 nd1487->1332; object2032/window2336. */






/* W318 measured: opt_loop_invariants on changes dd10 nd67->0; ddc0 nd48->0; de40 nd79->0. */


/* W318 measured: opt_loop_invariants on changes df60 nd69->14; object stays 168/176. */

/* W318 measured: opt_loop_invariants on changes e0d0 nd689->672; object1064/window1072. */



/* W318 measured: opt_loop_invariants on changes e630 nd411->330; object524/window592. */


// Reconstructed from the retail window. The opening is the same render-state
// prologue the sibling uttmxUpdateCutInDrawTask already carries: two indirect calls
// through the D_00960090 render-state hook, near/far plane setup, a full
// 640x448 viewport, camera bind, then the 0x4e4 flag selecting between two
// RpSkyRenderStateSet pairs. Retail then gates the whole body on work[0] == 3
// (bne $a0, 3 branches to the tail); that body is fully reconstructed here
// as an element-loop over frame commands with color processing.

// Retail 0x10fbe4-0x110250 re-fetches command pointers and carries the prior
// endpoint into command-2 rectangles; preserve those conversions and spill slots.
/* W375 measured opt_loop_invariants off for uttmxUpdateCutInDrawTask: default nd2034/object3060; off nd2031/object3060; retained. */
