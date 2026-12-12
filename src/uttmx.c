#include "h_maestro.h"
#include "include_asm.h"
#include "h_sfd_async.h"
#include "h_uttmx_types.h"
#include "tmx.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "rw/rt2danim.h"
#include "h_cdvd.h"
#include "rw/rwcore.h"
#include "rwEngineCalls.h"
#include "rw/rwTextureInternal.h"
#include "temporary.h"
#include "uttmx.h"
#include "Graphics/Model/mdlEffect.h"
#include "h_snd.h"
#include "Camp/_h_camp_persona.h"
#include "Main/Game/game_support.h"



extern void H_Maestro_Rewind(KwlnTask* hmaestroTask);
extern void* func_004aa410(RwCamera* camera);
extern void* func_004a9bf0();
extern void* func_004b45b0(void* maestro, RwStream* stream);
extern void* func_004b4c70(Rt2dMaestro* maestro);
extern void* func_004b3cc0(Rt2dMaestro* maestro);
extern void* func_004b5000(Rt2dMaestro* maestro, f32 time);
extern void* func_004b5330(Rt2dMaestro* maestro);
extern void* func_004b4d60(Rt2dMaestro* maestro);
extern void* func_004c1600(RwStream* stream, u32 type, u32 lengthOut, u32 versionOut);
extern void* RwStreamClose(RwStream* stream, void* data);

/* Rt2dMaestro, partial: only the animation pointer is read here. */
struct Rt2dMaestro
{
    u8 unused0000[8]; /* part of a whole-struct copy; no code reads it */
    void* animation;    /* 0x08 */
};

/* One 0x12-byte frame record of a Maestro effect archive; type -1 ends an effect, -2 ends the table. */
typedef struct MaestroFrameRecord
{
    s8 mode;        /* 0x00: 2 starts a runtime resource */
    s8 type;        /* 0x01: 0 first rect, 1 next rect, 2 quad, -1 ends the effect */
    u16 color[4];   /* 0x02: red, green, blue, alpha; the update clamps each to 0xff */
    s16 x;          /* 0x0A */
    s16 y;          /* 0x0C */
    s16 x2;         /* 0x0E */
    s16 y2;         /* 0x10 */
} MaestroFrameRecord;

/* Runtime resource of a Maestro effect; the low byte of flags is its mode. */





static s8 sMaestroVertexColor[4] = {-1, -1, -1, -1}; // 0x007cb568: opaque white, the four vertex colours of a fresh image
extern void* uttmxUpdateCutInDrawTask(KwlnTask* task);
extern const char* H_Cdvd_ArchiveEntryName(HCdvd* cdvd, s32 entryIndex);
extern void H_Cdvd_CacheAddArchiveEntries(const char* pathPrefix, const void* archiveData);
extern u32 func_004a5540(void* resource);
extern void func_004a6200(void* resource, const f32* uv0, const f32* uv1, const f32* uv2, const f32* uv3);
extern void func_004ac120(void* resource, f32* output);
extern u32 func_004ac390(void* resource);
extern void uttmxDrawCutInFrame(KwlnTask* task);
/* 0x2a bytes. Per-effect header at the start of each effect archive file. */
#include "Kernel/Kwln/kwln.h"
#include "Script/scrTraceCode.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "h_sfdply.h"
#include "rw/rwplcore.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
extern char sMaestroSourceName[8]; /* "uttmx.c", the file name its asserts report */
#define HSFD_TABLE(base, index) ((u8*)(base) + ((index) * 0x28))
extern void func_004aa390(f32 nearPlane);
extern void func_004a9f20(f32 x, f32 y, f32 z, f32 w);
extern void* func_004a5470(void);
extern void func_004a5dd0(void* image, const s8* c0, const s8* c1,
                          const s8* c2, const s8* c3);
extern void* func_004ac570(void);
extern void func_004ac5f0(void* image);
extern void func_004ab1b0(void* image);
extern void func_004a62e0(void* image, void* data);
extern void func_004ab6a0(void* image);
extern void func_004ac710(void* image);
extern void func_004ace70(void* image, void* quad);
extern void func_004a6600(void* image, void* quad);
extern void func_004aaa60(void);
extern void func_004aae00(f32 x, f32 y);
extern void func_004aad50(void);
extern void func_004ab200(void* image, f32 x, f32 y);
extern void func_004ab2c0(void* image, f32 x, f32 y);
extern void func_004ab410(void* image, f32 x0, f32 y0, f32 x1, f32 y1,
                          f32 x2, f32 y2);
#define HSFD_ENTRY_COUNT 256
#define HSFD_QUEUE_COUNT 1
#define HSFD_DECODE_SLOTS 6
typedef struct HSfdQueueSlot HSfdQueueSlot;
typedef struct HSfdAsyncEntry HSfdAsyncEntry;
struct HSfdQueueSlot
{
    s16 state;
    s16 padding02;
    HSfdAsyncEntry* entry;
};
struct HSfdAsyncEntry
{
    HSfdAsyncEntry* next;
    HSfdQueueSlot* queue;
    RwStream* source;
    void* clump;
    void* world; // Provisional name: the vendor reader func_00490050 is not named, so `world` rests on the callers
    void* resultE;
    void* resultF;
    void* resultG;
    u8 resultH[4];
    char name[128];
    char path[128];
    char cacheName[128];
    s32 state;
    s32 requestFlags;
    s32 kind;
    HCdvd* request;
    void* texture;
    void* result1;
    s32 byteCount;
    void* buffer;
    void* animation; // Provisional name: the vendor function func_004b79d0 is not named, so `animation` rests on the requesters
    void* result3;
    void* textureDictionary;
    s16 waitFrames; // Provisional name: a counter nothing reads: the unit (frames) is read from the increment
    u16 padding1D2;
    void* result5;
    u32 padding1D8;
};
static s32 sSfdFrameIndex;
static KwlnTask* sSfdPlayTask;
static HSfdQueueEntry sSfdQueueEntries[HSFD_QUEUE_COUNT];
static s32 sSfdThreadIds[HSFD_QUEUE_COUNT];
static HSfdQueueSlot sSfdQueue[HSFD_QUEUE_COUNT];
static HSfdAsyncEntry sSfdEntries[HSFD_ENTRY_COUNT];
static u8* sSfdScratch;
static u8* sSfdDecodeBuffer;
static u8* sSfdFrameBuffers[4];
static HSfdDmaDescriptor sSfdDmaDescriptor;
static s32 sSfdResumePending;
static s32 sSfdResumeThreadId;
extern void* RwStreamOpen(s32 type, s32 mode, void* data);

extern void H_Maestro_RequestEndMarkSprDraw(KwlnTask* task);



#pragma opt_loop_invariants on
/* W419 scalar-size probe was unchanged at nd1332, object 2032/window2336. */
#pragma opt_loop_invariants off
/* W418 rejected slot-pointer probe: nd214,obj324 -> nd145,obj204; rate 66.05% -> 71.08% (size loophole). */
/* Scoped loop-invariant pragma measured W330: without nd113, with nd106 (obj 184/192). */
#pragma push
#pragma opt_propagation off
#pragma pop



/* W414: hidden-return scan found no h_maestro candidate; materializing depth in count, then initializing i before the shift, reached nd14 -> 0 (obj 168/176). */

/* Decode a version-2 TMX0 buffer. The only return is the raster, not a validation result. K_Assert is a no-op
 * (retail 0x19d3f0); the magic check calls it only if the TMX prefix is wrong AND byte 3 is not '0'. An unknown
 * pixel format reaches RwRasterCreate with depth 0.
 * For PSMT8 / PSMT8H (0x13 / 0x1b) the call is RwRasterCreate(width, height, 8, 0x2000 | 0x504); PSMT4 uses
 * depth 4 and flags 0x4000 | 0x504. Indexed files store the 0x40-byte header, then all palettes (256 entries
 * each at 8-bit depth, sized by paletteFormat), then pixels. Upload pixels first (004ce200(raster, 0, 1), copy,
 * 004cde00), then the optional first palette (004cdf30(raster, 1), copy 256 * 4 bytes at 8-bit depth,
 * 004cde40).
 * tmxCopyViaScratchpad calls FUN_004d5e90 first, then copies only size >> 4 whole quadwords, omitting any 1..15
 * byte tail. */
/* Removing this worsens H_Maestro_ReleaseCutInHold (nd2 -> nd4); loses H_Maestro_SetCutInPosition (MATCH nd0 -> MISMATCH nd4) - measured W161. */
// FUN_0010E880
void* uttmxCreateRasterFromTmx(const TmxHeader* tmx)
{
    const u8* source;
    void* pixels;
    const u8* pixelSource;
    void* raster;
    void* palette;
    s32 bits;
    s32 paletteFormat = 0;
    s32 flags = 0;
    s32 pixelsPerPalette;

    if (tmx == NULL)
    {
        K_Assert(sMaestroSourceName, 0x454);
    }
    if (tmx->version != 2)
    {
        K_Assert(sMaestroSourceName, 0x458);
    }
    if (tmx->mustBeZero != 0)
    {
        K_Assert(sMaestroSourceName, 0x459);
    }
    if (((tmx->magic[0] != 'T') || (tmx->magic[1] != 'M') || (tmx->magic[2] != 'X')) &&
        (tmx->magic[3] != '0'))
    {
        K_Assert(sMaestroSourceName, 0x45A);
    }

    switch (tmx->pixelFormat)
    {
        case TMX_PSMCT32:
            bits = 0x20;
            break;
        case TMX_PSMCT24:
            bits = 0x18;
            break;
        case TMX_PSMCT16S:
        case TMX_PSMCT16:
            bits = 0x10;
            break;
        case TMX_PSMT8H:
        case TMX_PSMT8:
            bits = 8;
            flags = 0x2000;
            break;
        case TMX_PSMT4HL:
        case TMX_PSMT4HH:
        case TMX_PSMT4:
            bits = 4;
            flags = 0x4000;
            break;
        default:
            bits = 0;
            break;
    }

    if (tmx->paletteCount != 0)
    {
        switch (tmx->paletteFormat)
        {
            case TMX_PSMCT32:
                paletteFormat = 0x20;
                break;
            case TMX_PSMCT16:
            case TMX_PSMCT16S:
                paletteFormat = 0x10;
                break;
            default:
                paletteFormat = 0;
                break;
        }
    }

    source = (const u8*)(tmx + 1);
    pixelsPerPalette = 1 << bits;
    pixelSource = source +
                  ((paletteFormat * (tmx->paletteCount * pixelsPerPalette)) >> 3);
    raster = RwRasterCreate(tmx->width, tmx->height, bits, flags | 0x504);
    if (raster == NULL)
    {
        K_Assert(sMaestroSourceName, 0x48E);
    }

    pixels = func_004ce200(raster, 0, 1);
    if (pixels == NULL)
    {
        K_Assert(sMaestroSourceName, 0x490);
    }

    switch (bits)
    {
        case 0x20:
        case 0x18:
            tmxCopyViaScratchpad(pixels, pixelSource, tmx->width * tmx->height * 4);
            break;
        case 0x10:
            tmxCopyViaScratchpad(pixels, pixelSource, tmx->width * tmx->height * 2);
            break;
        case 8:
            tmxCopyViaScratchpad(pixels, pixelSource, tmx->width * tmx->height);
            break;
        case 4:
            tmxCopyViaScratchpad(pixels, pixelSource, ((s32)tmx->width >> 1) * tmx->height);
            break;
    }

    func_004cde00(raster);
    if (tmx->paletteCount != 0)
    {
        palette = func_004cdf30(raster, 1);
        if (palette == NULL)
        {
            K_Assert(sMaestroSourceName, 0x4BB);
        }
        tmxCopyViaScratchpad(palette, source, pixelsPerPalette * 4);
        func_004cde40(raster);
    }
    return raster;
}

/* measured: uttmxDrawCutInFrame opt_loop_invariants on forms the per-effect base once per iteration; nd 315 -> 0 with it (the record fields are read as work->resources[i][recordIndex] at each use, which is what makes the recordIndex * 0x12 temporaries local to each branch). */
#pragma push
#pragma opt_loop_invariants on
/* Draw one frame of a cut-in: for each frame record set up the render state, place and colour the rectangle or
 * textured quad, handle the resource state modes and the UV fit of masked resources. */
// FUN_0010EC50
void uttmxDrawCutInFrame(KwlnTask* resourceTask)
{
    s32 found;
    s16 red;
    MaestroResourceWork* work;
    s32 i;
    s32 tail;
    s32 k;
    s16 lastX;
    f32 uv[4][2];
    s8 color[4];
    s32 state;
    s16 lastY;
    s32 runtimeSet;
    s32 recordIndex;
    s16 green;
    s16 blue;
    s32 colorSet;
    s32 drawn;
    s32 anyDrawn;
    s16 alpha;

    work = (MaestroResourceWork*)resourceTask->workData;
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, false);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, false);
    func_004aa390(0.5f);
    func_004aa3d0(1.01f * kwlnGetMainCamera()->nearPlane);
    func_004a9f20(0.0f, 0.0f, 640.0f, 448.0f);
    func_004aa410(kwlnGetMainCamera());
    if (work->renderFlags != 0)
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    }
    else
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    }

    if (work->state == MAESTRO_CUTIN_PLAYING)
    {
        func_004aaa60();
        func_004a9bf0();
        func_004aaa60();
        tail = 0;
        for (i = 0; i < (s32)work->resourceCount; i++)
        {
            runtimeSet = 0;
            drawn = 0;
            anyDrawn = 0;
            colorSet = 0;
            recordIndex = work->recordIndices[i];
            func_004ac5f0(work->parsedResources[i]);
            func_004ab1b0(work->parsedResources[i]);
            for (;;)
            {
                if (colorSet == 0)
                {
                    if (work->resources[i][recordIndex].type != -1)
                    {
                        if (work->resources[i][recordIndex].color[0] > 0xff)
                        {
                            red = 0xff;
                        }
                        else
                        {
                            red = work->resources[i][recordIndex].color[0] & 0xff;
                        }
                        if (work->resources[i][recordIndex].color[1] > 0xff)
                        {
                            green = 0xff;
                        }
                        else
                        {
                            green = work->resources[i][recordIndex].color[1] & 0xff;
                        }
                        if (work->resources[i][recordIndex].color[2] > 0xff)
                        {
                            blue = 0xff;
                        }
                        else
                        {
                            blue = work->resources[i][recordIndex].color[2] & 0xff;
                        }
                        alpha = (work->resources[i][recordIndex].color[3] > 0xff) ? 0xff : (work->resources[i][recordIndex].color[3] & 0xff);
                        red += work->colorOffsetRed[i];
                        green += work->colorOffsetGreen[i];
                        blue += work->colorOffsetBlue[i];
                        if (red < 0)
                        {
                            red = 0;
                        }
                        if (red > 0xff)
                        {
                            red = 0xff;
                        }
                        if (green < 0)
                        {
                            green = 0;
                        }
                        if (green > 0xff)
                        {
                            green = 0xff;
                        }
                        if (blue < 0)
                        {
                            blue = 0;
                        }
                        if (blue > 0xff)
                        {
                            blue = 0xff;
                        }
                        color[0] = red;
                        color[1] = green;
                        color[2] = blue;
                        color[3] = alpha;
                        colorSet = 1;
                    }
                }
                if (work->resources[i][recordIndex].type == -1)
                {
                    if (anyDrawn != 0)
                    {
                        if (drawn >= 3)
                        {
                            func_004ab6a0(work->parsedResources[i]);
                        }
                        func_004ac710(work->parsedResources[i]);
                        func_004aaa60();
                        func_004aae00(0.0f, 0.0f);
                        state = work->renderStates[i];
                        if (state == 1)
                        {
                            if (drawn < 3)
                            {
                                func_004ace70(work->parsedResources[i], work->effectResources[i]);
                            }
                            else
                            {
                                func_004a6600(work->parsedResources[i], work->effectResources[i]);
                            }
                        }
                        else if (state == 2)
                        {
                            found = 0;
                            for (k = i - 1; k >= 0; k--)
                            {
                                if (work->renderStates[k] == 0)
                                {
                                    uttmxFitUvToBounds(work, k, i);
                                    func_004a6600(work->parsedResources[k], work->effectResources[i]);
                                    found = 1;
                                    break;
                                }
                            }
                            if (found == 0 && drawn >= 3)
                            {
                                func_004a6600(work->parsedResources[i], work->effectResources[i]);
                            }
                        }
                        func_004aad50();
                    }
                    else
                    {
                        func_004ac710(work->parsedResources[i]);
                    }
                    break;
                }
                if (work->resources[i][recordIndex].type != -1 && work->resources[i][recordIndex].mode == 2 && runtimeSet == 0)
                {
                    runtimeSet = 1;
                    func_004a62e0(work->effectResources[i], work->runtimeResources[tail]);
                    uv[0][0] = 0.0f;
                    uv[0][1] = 1.001953125f;
                    uv[1][0] = 1.001953125f;
                    uv[1][1] = 1.001953125f;
                    uv[2][0] = 1.001953125f;
                    uv[2][1] = 0.0f;
                    uv[3][0] = 0.0f;
                    uv[3][1] = 0.0f;
                    func_004a6200(work->effectResources[i], uv[0], uv[1], uv[2], uv[3]);
                }
                if (work->resources[i][recordIndex].type == 0)
                {
                    if (drawn != 0)
                    {
                        if (drawn >= 3)
                        {
                            func_004ab6a0(work->parsedResources[i]);
                        }
                        func_004ac710(work->parsedResources[i]);
                        func_004aaa60();
                        func_004aae00(0.0f, 0.0f);
                        if (drawn < 3)
                        {
                            func_004ace70(work->parsedResources[i], work->effectResources[i]);
                        }
                        else
                        {
                            func_004a6600(work->parsedResources[i], work->effectResources[i]);
                        }
                        func_004aad50();
                        func_004ac5f0(work->parsedResources[i]);
                        func_004ab1b0(work->parsedResources[i]);
                        drawn = 0;
                    }
                    work->renderStates[i] = work->resources[i][recordIndex].mode;
                    func_004ab200(work->parsedResources[i], (f32)((s32)work->position.x + work->resources[i][recordIndex].x), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y)));
                    lastX = (s32)work->position.x + work->resources[i][recordIndex].x;
                    lastY = (f32)(448.0f - (f32)((s32)work->position.y + work->resources[i][recordIndex].y));
                    func_004a5dd0(work->effectResources[i], color, color, color, color);
                    drawn++;
                    anyDrawn = 1;
                }
                else if (work->resources[i][recordIndex].type == 1)
                {
                    work->renderStates[i] = work->resources[i][recordIndex].mode;
                    if (drawn == 0)
                    {
                        func_004ab200(work->parsedResources[i], (f32)((s32)work->position.x + work->resources[i][recordIndex].x), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y)));
                    }
                    else
                    {
                        func_004ab2c0(work->parsedResources[i], (f32)((s32)work->position.x + work->resources[i][recordIndex].x), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y)));
                    }
                    lastX = (s32)work->position.x + work->resources[i][recordIndex].x;
                    lastY = (f32)(448.0f - (f32)((s32)work->position.y + work->resources[i][recordIndex].y));
                    func_004a5dd0(work->effectResources[i], color, color, color, color);
                    anyDrawn = 1;
                    drawn++;
                }
                else if (work->resources[i][recordIndex].type == MAESTRO_FRAME_THREE_POINTS)
                {
                    work->renderStates[i] = work->resources[i][recordIndex].mode;
                    func_004ab410(work->parsedResources[i], (f32)lastX, (f32)lastY, (f32)((s32)work->position.x + work->resources[i][recordIndex].x), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y)), (f32)((s32)work->position.x + work->resources[i][recordIndex].x2), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y2)));
                    lastX = (s32)work->position.x + work->resources[i][recordIndex].x2;
                    lastY = (f32)(448.0f - (f32)((s32)work->position.y + work->resources[i][recordIndex].y2));
                    func_004a5dd0(work->effectResources[i], color, color, color, color);
                    drawn++;
                    anyDrawn = 1;
                }
                recordIndex++;
            }
            if (runtimeSet != 0 && tail != 1)
            {
                tail++;
            }
        }
        func_004aad50();
        func_004aad50();
    }
}
#pragma pop
/* measured: uttmxUpdateCutInDrawTask opt_loop_invariants on 807 -> 774 instructions (the per-effect base and the record-colour base are formed once per effect), opt_lifetimes on 173 -> 116 edits; with the record fields read as work->resources[i][recordIndex] at each use, nd 0. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Update of the "H_CutInDraw" task: the same per-frame draw as uttmxDrawCutInFrame run from the task, with the
 * loading state, the frame counter and the cancel request. */
// FUN_0010F6C0
void* uttmxUpdateCutInDrawTask(KwlnTask* task)
{
    MaestroResourceWork* work;
    s32 recordIndex;
    s32 k;
    s16 lastX;
    s16 lastY;
    s32 cursor;
    s32 state;
    f32 uv[4][2];
    s16 alpha;
    s32 i;
    s32 runtimeSet;
    s32 found;
    s32 drawn;
    s16 red;
    s32 j;
    s16 green;
    MaestroFrameRecord* records;
    s8 color[4];
    s16 blue;
    s32 tail;
    s32 colorSet;
    s32 anyDrawn;

    work = (MaestroResourceWork*)task->workData;
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, false);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, false);
    func_004aa390(0.5f);
    func_004aa3d0(1.01f * kwlnGetMainCamera()->nearPlane);
    func_004a9f20(0.0f, 0.0f, 640.0f, 448.0f);
    func_004aa410(kwlnGetMainCamera());
    if (work->renderFlags != 0)
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    }
    else
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    }

    switch (work->state)
    {
    case MAESTRO_CUTIN_INIT:
        for (i = 0; i < (s32)work->resourceCount; i++)
        {
            work->effectResources[i] = func_004a5470();
            func_004a5dd0(work->effectResources[i], sMaestroVertexColor, sMaestroVertexColor, sMaestroVertexColor, sMaestroVertexColor);
            work->renderStates[i] = -1;
        }
        for (i = 0; i < (s32)work->resourceCount; i++)
        {
            work->parsedResources[i] = func_004ac570();
            func_004ac5f0(work->parsedResources[i]);
            func_004ab1b0(work->parsedResources[i]);
            func_004ac5f0(work->parsedResources[i]);
            work->recordIndices[i] = 0;
        }
        records = work->frameRecords;
        work->resources[0] = records;
        cursor = 0;
        for (j = 1; j < (s32)work->resourceCount; j++)
        {
            for (;;)
            {
                if (records[cursor].type == MAESTRO_FRAME_END_RESOURCE)
                {
                    cursor++;
                    work->resources[j] = &records[cursor];
                    break;
                }
                cursor++;
            }
        }
        work->state = MAESTRO_CUTIN_PARSED;
        break;
    case MAESTRO_CUTIN_PARSED:
        work->state = MAESTRO_CUTIN_LOADED;
        break;
    case MAESTRO_CUTIN_LOADED:
        break;
    case MAESTRO_CUTIN_PLAYING:
        if (work->cancelRequested != 0)
        {
            return NULL;
        }
        func_004aaa60();
        func_004a9bf0();
        func_004aaa60();
        tail = 0;
        for (i = 0; i < (s32)work->resourceCount; i++)
        {
            runtimeSet = 0;
            drawn = 0;
            anyDrawn = 0;
            colorSet = 0;
            recordIndex = work->recordIndices[i];
            func_004ac5f0(work->parsedResources[i]);
            func_004ab1b0(work->parsedResources[i]);
            for (;;)
            {
                if (colorSet == 0)
                {
                    if (work->resources[i][recordIndex].type != -1)
                    {
                        if (work->resources[i][recordIndex].color[0] > 0xff)
                        {
                            red = 0xff;
                        }
                        else
                        {
                            red = work->resources[i][recordIndex].color[0] & 0xff;
                        }
                        if (work->resources[i][recordIndex].color[1] > 0xff)
                        {
                            green = 0xff;
                        }
                        else
                        {
                            green = work->resources[i][recordIndex].color[1] & 0xff;
                        }
                        if (work->resources[i][recordIndex].color[2] > 0xff)
                        {
                            blue = 0xff;
                        }
                        else
                        {
                            blue = work->resources[i][recordIndex].color[2] & 0xff;
                        }
                        alpha = (work->resources[i][recordIndex].color[3] > 0xff) ? 0xff : (work->resources[i][recordIndex].color[3] & 0xff);
                        red += work->colorOffsetRed[i];
                        green += work->colorOffsetGreen[i];
                        blue += work->colorOffsetBlue[i];
                        if (red < 0)
                        {
                            red = 0;
                        }
                        if (red > 0xff)
                        {
                            red = 0xff;
                        }
                        if (green < 0)
                        {
                            green = 0;
                        }
                        if (green > 0xff)
                        {
                            green = 0xff;
                        }
                        if (blue < 0)
                        {
                            blue = 0;
                        }
                        if (blue > 0xff)
                        {
                            blue = 0xff;
                        }
                        color[0] = red;
                        color[1] = green;
                        color[2] = blue;
                        color[3] = alpha;
                        colorSet = 1;
                    }
                }
                if (work->resources[i][recordIndex].type == -1)
                {
                    if (anyDrawn != 0)
                    {
                        if (drawn >= 3)
                        {
                            func_004ab6a0(work->parsedResources[i]);
                        }
                        func_004ac710(work->parsedResources[i]);
                        func_004aaa60();
                        func_004aae00(0.0f, 0.0f);
                        state = work->renderStates[i];
                        if (state == 1)
                        {
                            if (drawn < 3)
                            {
                                func_004ace70(work->parsedResources[i], work->effectResources[i]);
                            }
                            else
                            {
                                func_004a6600(work->parsedResources[i], work->effectResources[i]);
                            }
                        }
                        else if (state == 2)
                        {
                            found = 0;
                            for (k = i - 1; k >= 0; k--)
                            {
                                if (work->renderStates[k] == 0)
                                {
                                    uttmxFitUvToBounds(work, k, i);
                                    if (drawn >= 3)
                                    {
                                        func_004a6600(work->parsedResources[k], work->effectResources[i]);
                                    }
                                    found = 1;
                                    break;
                                }
                            }
                            if (found == 0 && drawn >= 3)
                            {
                                func_004a6600(work->parsedResources[i], work->effectResources[i]);
                            }
                        }
                        func_004aad50();
                    }
                    else
                    {
                        func_004ac710(work->parsedResources[i]);
                    }
                    break;
                }
                if (work->resources[i][recordIndex].type != -1 && work->resources[i][recordIndex].mode == 2 && runtimeSet == 0)
                {
                    runtimeSet = 1;
                    func_004a62e0(work->effectResources[i], work->runtimeResources[tail]);
                    uv[0][0] = 0.0f;
                    uv[0][1] = 1.001953125f;
                    uv[1][0] = 1.001953125f;
                    uv[1][1] = 1.001953125f;
                    uv[2][0] = 1.001953125f;
                    uv[2][1] = 0.0f;
                    uv[3][0] = 0.0f;
                    uv[3][1] = 0.0f;
                    func_004a6200(work->effectResources[i], uv[0], uv[1], uv[2], uv[3]);
                }
                if (work->resources[i][recordIndex].type == 0)
                {
                    if (drawn != 0)
                    {
                        if (drawn >= 3)
                        {
                            func_004ab6a0(work->parsedResources[i]);
                        }
                        func_004ac710(work->parsedResources[i]);
                        func_004aaa60();
                        func_004aae00(0.0f, 0.0f);
                        if (drawn < 3)
                        {
                            func_004ace70(work->parsedResources[i], work->effectResources[i]);
                        }
                        else
                        {
                            func_004a6600(work->parsedResources[i], work->effectResources[i]);
                        }
                        func_004aad50();
                        func_004ac5f0(work->parsedResources[i]);
                        func_004ab1b0(work->parsedResources[i]);
                        drawn = 0;
                    }
                    work->renderStates[i] = work->resources[i][recordIndex].mode;
                    func_004ab200(work->parsedResources[i], (f32)((s32)work->position.x + work->resources[i][recordIndex].x), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y)));
                    lastX = (s32)work->position.x + work->resources[i][recordIndex].x;
                    lastY = (f32)(448.0f - (f32)((s32)work->position.y + work->resources[i][recordIndex].y));
                    func_004a5dd0(work->effectResources[i], color, color, color, color);
                    drawn++;
                    anyDrawn = 1;
                }
                else if (work->resources[i][recordIndex].type == 1)
                {
                    work->renderStates[i] = work->resources[i][recordIndex].mode;
                    if (drawn == 0)
                    {
                        func_004ab200(work->parsedResources[i], (f32)((s32)work->position.x + work->resources[i][recordIndex].x), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y)));
                    }
                    else
                    {
                        func_004ab2c0(work->parsedResources[i], (f32)((s32)work->position.x + work->resources[i][recordIndex].x), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y)));
                    }
                    lastX = (s32)work->position.x + work->resources[i][recordIndex].x;
                    lastY = (f32)(448.0f - (f32)((s32)work->position.y + work->resources[i][recordIndex].y));
                    func_004a5dd0(work->effectResources[i], color, color, color, color);
                    anyDrawn = 1;
                    drawn++;
                }
                else if (work->resources[i][recordIndex].type == MAESTRO_FRAME_THREE_POINTS)
                {
                    work->renderStates[i] = work->resources[i][recordIndex].mode;
                    func_004ab410(work->parsedResources[i], (f32)lastX, (f32)lastY, (f32)((s32)work->position.x + work->resources[i][recordIndex].x), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y)), (f32)((s32)work->position.x + work->resources[i][recordIndex].x2), (f32)(0x1c0 - ((s32)work->position.y + work->resources[i][recordIndex].y2)));
                    lastX = (s32)work->position.x + work->resources[i][recordIndex].x2;
                    lastY = (f32)(448.0f - (f32)((s32)work->position.y + work->resources[i][recordIndex].y2));
                    func_004a5dd0(work->effectResources[i], color, color, color, color);
                    drawn++;
                    anyDrawn = 1;
                }
                recordIndex++;
            }
            if (runtimeSet != 0 && tail != 1)
            {
                tail++;
            }
        }
        func_004aad50();
        func_004aad50();
        break;
    }
    return NULL;
}
#pragma pop

/* Destroys a Maestro cut-in task: destroys each parsed resource and each brush (printing ' destroy error ' on
 * failure) and frees the work block. */
// FUN_001102E0
void uttmxDestroyCutInDrawTask(KwlnTask* task)
{
    MaestroResourceWork* work;
    s32 i;
    void** resourceSlot;
    MaestroBrush** brushSlot;

    work = (MaestroResourceWork*)task->workData;

    for (i = 0; i < (s32)work->resourceCount; i++)
    {
        resourceSlot = &work->parsedResources[i];
        if (*resourceSlot != NULL)
        {
            if (func_004ac390(*resourceSlot) == 0)
            {
                printf(" destroy error \n");
            }
            *resourceSlot = NULL;
        }
    }

    for (i = 0; i < (s32)work->resourceCount; i++)
    {
        brushSlot = &work->effectResources[i];
        if (*brushSlot != NULL)
        {
            if (func_004a5540(*brushSlot) == 0)
            {
                printf(" destroy error \n");
            }
            *brushSlot = NULL;
        }
    }

    RwFree(work);
}

#pragma push
/* Retail expands this call inside H_Maestro_UpdateCutInPlayerTask (no inlining there: nd 988). */
#pragma auto_inline on
// FUN_001103E0
KwlnTask* uttmxCreateCutInDrawTask(KwlnTask* parent, u32 priority, MaestroFrameRecord* records, u32 resourceCount)
{
    MaestroResourceWork* work;
    KwlnTask* task;

    work = (MaestroResourceWork*)RwCalloc(1, sizeof(MaestroResourceWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent, "H_CutInDraw", priority, uttmxUpdateCutInDrawTask, uttmxDestroyCutInDrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    work->frameRecords = records;
    work->resourceCount = resourceCount;
    return task;
}
#pragma pop

// FUN_001104B0
u32 uttmxIsCutInLoaded(KwlnTask* resourceTask)
{
    return ((MaestroResourceWork*)resourceTask->workData)->state >= MAESTRO_CUTIN_LOADED;
}

// FUN_001104D0
u32 uttmxStartCutIn(KwlnTask* resourceTask)
{
    MaestroResourceWork* work;

    work = (MaestroResourceWork*)resourceTask->workData;
    if (work->state == MAESTRO_CUTIN_LOADED)
    {
        work->state = MAESTRO_CUTIN_PLAYING;
        return true;
    }

    return false;
}

#pragma opt_loop_invariants on
/* Advances every resource of a Maestro cut-in task by one animation frame: for each resource skips its records up to
 * the next type -1 (end of frame) record and returns 0 when the table's type -2 end marker is reached. */
// FUN_00110510
u32 uttmxAdvanceCutInFrame(KwlnTask* resourceTask)
{
    s32 i;
    MaestroResourceWork* work;
    MaestroFrameRecord* records;
    s8 recordType;

    work = (MaestroResourceWork*)resourceTask->workData;
    if (work->state == MAESTRO_CUTIN_PLAYING)
    {
        for (i = 0; i < (s32)work->resourceCount; i++)
        {
            while (true)
            {
                MaestroFrameRecord* resource = (MaestroFrameRecord*)work->resources[i];
                records = resource;
                recordType = records[work->recordIndices[i]].type;
                if (recordType == -1)
                {
                    work->recordIndices[i]++;
                    work->completedRecords++;
                    break;
                }
                if (recordType == -2)
                {
                    return false;
                }
                work->recordIndices[i]++;
            }
        }
    }

    return true;
}

#pragma opt_loop_invariants off

#pragma push
/* Retail expands this call inside H_Maestro_UpdateCutInPlayerTask (no inlining there: nd 988). */
#pragma auto_inline on
// FUN_001105D0
void uttmxSetCutInRuntimeResource(KwlnTask* task, s32 index, RwTexture* resource)
{
    MaestroResourceWork* work;

    work = (MaestroResourceWork*)task->workData;
    if (index < 40)
    {
        work->runtimeResources[index] = resource;
        if (resource != NULL)
        {
            work->runtimeResources[index]->filterAddressing = (work->runtimeResources[index]->filterAddressing & 0xFFFFFF00) | 2;
        }
    }
}
#pragma pop

#pragma push
/* Retail expands this call inside H_Maestro_UpdateCutInPlayerTask (no inlining there: nd 988). */
#pragma auto_inline on
// FUN_00110620
void uttmxSetCutInColorOffset(KwlnTask* resourceTask, s16 slot, s16 redOffset, s16 greenOffset, s16 blueOffset)
{
    MaestroResourceWork* work;

    work = (MaestroResourceWork*)resourceTask->workData;
    work->colorOffsetRed[slot] = redOffset;
    work->colorOffsetGreen[slot] = greenOffset;
    work->colorOffsetBlue[slot] = blueOffset;
}
#pragma pop

/* measured: uttmxFitUvToBounds edits 46 -> 0 with opt_propagation off plus opt_pulloutconstants off (either alone: 7 and 46) and the
   right/bottom numerators held in their own variables before they are scaled */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Maps the UV rectangle of one cut-in resource onto the texture of another (texture projection between two
 * resources). */
// Provisional name: role read from the body and the packet callers (Maps the UV rectangle of one cut-in resource onto the texture of ...)
// FUN_00110650
void uttmxFitUvToBounds(MaestroResourceWork* work, s32 from, s32 to)
{
    f32 uv[4][2];
    MaestroBounds src;
    MaestroBounds dst;
    f32 width;
    f32 height;
    f32 srcBottom;
    f32 dstBottom;
    f32 left;
    f32 top;
    f32 right;
    f32 bottom;
    f32 dx;
    f32 dy;

    func_004ac120(work->parsedResources[from], &src.x);
    func_004ac120(work->parsedResources[to], &dst.x);
    if (work->effectResources[to]->texture != NULL)
    {
        width = work->effectResources[to]->texture->raster->width;
        height = work->effectResources[to]->texture->raster->height;
    }
    else
    {
        return;
    }
    dx = src.x - dst.x;
    dstBottom = 448.0f - (dst.y + dst.height);
    srcBottom = 448.0f - (src.y + src.height);
    dy = srcBottom - dstBottom;
    left = dx * width / dst.width;
    top = dy * height / dst.height;
    right = src.x + src.width - dst.x;
    bottom = src.height + srcBottom - dstBottom;
    right = right * width / dst.width;
    bottom = bottom * height / dst.height;
    right += 1.0f;
    bottom += 1.0f;
    uv[0][0] = left / width;
    uv[0][1] = bottom / height;
    uv[1][0] = right / width;
    uv[1][1] = uv[0][1];
    uv[2][0] = uv[1][0];
    uv[2][1] = top / height;
    uv[3][0] = uv[0][0];
    uv[3][1] = uv[2][1];
    func_004a6200(work->effectResources[to], uv[0], uv[1], uv[2], uv[3]);
}
#pragma pop

/* Scope spans uttmxSetCutInRuntimeResource..H_Maestro_UpdateCutInPlayerTask. Closing it any earlier costs
 * H_Maestro_UpdateCutInPlayerTask nd1162 -> 1171, object 1548 -> 1560 (measured W404), so the
 * knob is live across all four functions, not just the one it precedes. */
#pragma opt_loop_invariants reset

#pragma optimization_level 1


#pragma optimization_level 2

 
/* Retail's rotation path at 0x0508-0x0660 evaluates the sine/cosine
 * polynomials inline before the matrix calls.  Its repeated output-record
 * loads in UV, position, and color setup (0x0110-0x04d0) remain un-hoisted.
 * The extension dispatch at 0x0c54-0x1224 keeps each record direction as a
 * distinct render path: top, bottom, left, right, then node extraHeight and
 * extraWidth, each rebuilding the immediate-mode strip before returning.
 * The explicit branches below preserve those state transitions and duplicated
 * draw calls instead of folding them into one common tail.  Current output is
 * 4276/4704 bytes (90.9%); the remaining deficit is in the color path at
 * 0x07ac-0x0c54 and extension store/call layout at 0x0c54-0x1224. */
/* The following helpers are the pre-Camp Maestro immediate-mode renderer.  The
 * retail module keeps these entry points in this translation unit (the same
 * allocator/list globals are shared with the stream code above). */




// Same reconstruction pattern as H_Maestro_DrawTexturedRect below: retail inlines the
// state-set calls and per-vertex doubled-alpha color loop rather than
// delegating to Maestro_SetPrimitiveStates/DrawQuad/NearReciprocal.
/* Scoped loop-invariant pragma measured W330: without nd438, with nd434 (obj 808/848). */
#pragma opt_loop_invariants off
/* ------------------------------------------------------------------------- */
/* Pre-Camp sprite/effect task slice (retail 0x117440-0x119F10). */












#pragma opt_loop_invariants reset

/* Scoped loop-invariant pragma measured W330: without nd1178, with nd1112 (obj 1708/1728). */
#pragma opt_loop_invariants on
/* W419 mask-then-shift color extraction probe for both 00113A30/00113D80 worsened nd434,obj808 to nd549,obj816; reverted. */
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */
#pragma opt_loop_invariants off

// Same reconstruction pattern as H_Maestro_DrawTexturedRect below.
/* Scoped loop-invariant pragma measured W330: without nd438, with nd434 (obj 808/848). */
#pragma opt_loop_invariants on
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */
#pragma opt_loop_invariants off

/*
 * W414 signature contract: the true EE declaration order for both helpers is
 * (f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height, texture).
 * Corrected declarations/call sites across all touched files:
 *   src/h_maestro.c: H_Maestro_DrawTexturedRect and H_Maestro_DrawTexturedRectWithRaster definitions.
 *   src/datCalendar.c: H_Maestro_DrawTexturedRect extern plus six calls each in
 *       h_permixefcUpdateMixWord1DrawTask, h_permixefcUpdateMixWord2DrawTask, h_permixefcUpdateMixWord3DrawTask,
 *       h_permixefcUpdateMixWord4DrawTask, and h_permixefcUpdateMixWord5DrawTask; H_Maestro_DrawTexturedRectWithRaster extern plus two calls
 *       in h_permixefcUpdatePerEfcMixraidDrawTask.
 *   src/h_fade.c: H_Maestro_DrawTexturedRect extern plus the H_Fade_Day call.
 *   src/Camp/h_camp.c: hCampMainDrawQuad7/6 alias declarations, one
 *       hCampMainDrawQuad7 call in h_campComuDrawLinkRowPortrait, and four hCampMainDrawQuad6
 *       calls in h_campComuDrawDetailEntrance.
 *   src/Main/Game/game_support_late.c: H_Maestro_DrawTexturedRectWithRaster extern (no call site).
 */
/* Scoped loop-invariant pragma measured W330: without nd342, with nd22 (obj 884/896). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Removing this worsens H_Maestro_DrawWideTexturedBand (nd988 -> nd1385) - measured W161. */
#pragma opt_loop_invariants on
/* W418 rejected color-width probes: s32 nd864,obj1680 -> nd932,obj1624; u32 -> nd948,obj1672; u16/u8 object2320 nd1708/1699; declaration/mask permutations were neutral. */
#pragma opt_loop_invariants off

/*
 * W414 signature contract: H_Maestro_DrawTexturedRectWithRaster uses the true EE declaration
 * order (f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height,
 * texture), matching H_Maestro_DrawTexturedRect above.
 * Corrected declarations/call sites across all touched files:
 *   src/h_maestro.c: H_Maestro_DrawTexturedRect and H_Maestro_DrawTexturedRectWithRaster definitions.
 *   src/datCalendar.c: H_Maestro_DrawTexturedRect extern plus six calls each in
 *       h_permixefcUpdateMixWord1DrawTask, h_permixefcUpdateMixWord2DrawTask, h_permixefcUpdateMixWord3DrawTask,
 *       h_permixefcUpdateMixWord4DrawTask, and h_permixefcUpdateMixWord5DrawTask; H_Maestro_DrawTexturedRectWithRaster extern plus two calls
 *       in h_permixefcUpdatePerEfcMixraidDrawTask.
 *   src/h_fade.c: H_Maestro_DrawTexturedRect extern plus the H_Fade_Day call.
 *   src/Camp/h_camp.c: hCampMainDrawQuad7/6 alias declarations, one
 *       hCampMainDrawQuad7 call in h_campComuDrawLinkRowPortrait, and four hCampMainDrawQuad6
 *       calls in h_campComuDrawDetailEntrance.
 *   src/Main/Game/game_support_late.c: H_Maestro_DrawTexturedRectWithRaster extern (no call site).
 */
/* W414: interleaving the integer color parameter between the float parameters, plus i = 0 before the absolute z load, reproduces the retail prologue and loop; nd22 -> 0 (obj 884/896). */
/* Scoped loop-invariant pragma measured W330: without nd342, with nd22 (obj 884/896). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

// Retail reconstruction: camera/state setup (0x114e70-0x114fec), vertex/color loop (0x115030-0x115164), UV/orientation staging (0x115168-0x115294), and final draw (0x1152a0-0x115300).
/* Scoped loop-invariant pragma measured W330: without nd741, with nd736 (obj 1196/1248). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* Retail 0x115350-0x1158a0 builds a four-vertex strip with inline state setup,
 * point staging, doubled-alpha channel conversion, and a final draw.  The
 * corresponding logic is reconstructed below; remaining differences are
 * compiler frame/register layout across the same retail ranges. */
/* Scoped loop-invariant pragma measured W330: without nd944, with nd911 (obj 1212/1376). */
#pragma opt_loop_invariants on
/* W417 signature-order negative: one float argument leaves no float/int class ordering; alpha permutation is semantically unsafe. */
/* W419 adding explicit final 0xff masks to the extracted channels was neutral: nd877, object1232/window1376. */
#pragma opt_loop_invariants reset

/* W419 probes: direct pointer-return use, pointer-return alias, and matching sibling local order all stayed nd16,obj280/window288. */
/* W421 row classification: verify nd16, object280/window288, rate0.057143.
 * Offsets 0x34/0x38/0x3c/0x40 are move $s4,$a3 / move $s3,$a3;
 * move $s3,$t0 / move $s2,$t0; move $s2,$t1 / move $s1,$t1; and
 * move $s1,$t2 / move $s0,$t2. Offset 0x58 is move $s0,$v0 / move $s4,$v0.
 * Offsets 0x68/0x6c/0x70 are sb $s3,0x18($v0) / sb $s2,0x18($v0);
 * sb $s2,0x30($v0) / sb $s1,0x30($v0); and sb $s1,0x31($v0) / sb $s0,0x31($v0).
 * Offsets 0x78/0x7c are sh $s4,0x28($v0) / sh $s3,0x28($v0) and
 * sh $s4,0x2a($v0) / sh $s3,0x2a($v0); 0x80 is move $a0,$s0 / move $a0,$s4.
 * Offsets 0x90/0x9c/0xb8/0xc0 are lw $v1,4($s0) / lw $v1,4($s4) and
 * lw $v0,($s0) / lw $v0,($s4) at each offset; 0xd0 is move $a0,$s0 / move $a0,$s4
 * (candidate / retail): saved-register colouring from the extra u16 argument. */

#pragma opt_loop_invariants on
#pragma opt_loop_invariants reset

#pragma opt_loop_invariants off
/* Scoped loop-invariant pragma measured W330: without nd4402, with nd4399 (obj 6732/7296). */
// Deep reconstruction pass restored per-state HSFD_TABLE lookups to use
// work->id directly (matching retail) instead of a cached movieId local,
// removed several dead/duplicate locals (decoder, rasterTarget, redundant
// config declaration, unused state local), and typed the render-state
// function pointer table access explicitly. object_size grew toward the
// retail window as genuine logic was restored; normalized_diff moved
// slightly worse, which is expected for this class of fix.










/* W318 measured: opt_loop_invariants on changes c1a0 nd25->0. */


/* W318 measured: opt_common_subs off changes c7d0 nd406->385; object676/window752. */

#pragma opt_common_subs reset

/* W318 measured: opt_loop_invariants on changes cdd0 nd1487->1332; object2032/window2336. */
#pragma opt_loop_invariants on
/* W420 collateral from twin ABI reorder: nd4399,obj6732/window7296 (rate 0.653446) -> nd4404,obj6736/window7296 (rate 0.653800); retained for the twin improvement. */
/* W318 measured: opt_loop_invariants on changes dd10 nd67->0; ddc0 nd48->0; de40 nd79->0. */
/* W318 measured: opt_loop_invariants on changes df60 nd69->14; object stays 168/176. */
/* W318 measured: opt_loop_invariants on changes e0d0 nd689->672; object1064/window1072. */
/* W318 measured: opt_loop_invariants on changes e630 nd411->330; object524/window592. */
#pragma opt_loop_invariants off

// Retail unrolls the state-0 resource-load loop (14 literal calls, not a
// runtime loop) and dispatches via switch, not if/else-if. Rewritten from
// disasm; nd 261->10. Residual: 1 addu operand-order floor + 1 hoisted
// gCampResources pointer register-bank floor in the state-3-promote loop.
#pragma push
/* Removing this loses h_perefect2UpdateCampSprSetupFileTask (MATCH nd0 -> MISMATCH nd30) - measured W161. */
#pragma opt_loop_invariants on
#pragma pop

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

/* h_cutin.c is the second source file of this unit (shared literal 0x1103e0..0x1107d0). */
#include "../src/h_cutin.c"
#pragma opt_loop_invariants on
