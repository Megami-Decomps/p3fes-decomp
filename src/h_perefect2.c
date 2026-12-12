#include "h_pad.h"
#include "include_asm.h"
#include "datCalendar.h"
#include "h_maestro.h"
#include "tmx.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "rw/rt2danim.h"
#include "h_cdvd.h"
#include "rw/rwcore.h"
#include "rw/rwTextureInternal.h"
#include "temporary.h"
#include "h_perefect2.h"
#include "uttmx.h"
#include "nmCmdList.h"
#include "Main/g_data.h"
#include "h_cutin.h"
#include "Camp/h_camp.h"
#include "h_sfd_async.h"
#include "Main/Game/game_support.h"
#include "Camp/DrawTransition.h"
#include "h_cdvdFiles.h"
#include "pcId.h"



extern f32 sinf(f32 value);
extern f32 cosf(f32 angle);
extern void H_Maestro_Rewind(KwlnTask* hmaestroTask);

/* Rt2dMaestro, partial: only the animation pointer is read here. */
struct Rt2dMaestro
{
    u8 unused0000[8]; /* part of a whole-struct copy; no code reads it */
    void* animation;    /* 0x08 */
};

/* One 0x12-byte frame record of a Maestro effect archive; type -1 ends an effect, -2 ends the table. */
typedef struct MaestroFrameRecord
{
    s8 mode;      /* 0x00 */
    s8 type;        /* 0x01 */
    u8 color[0x10];
} MaestroFrameRecord;






extern const char* H_Cdvd_ArchiveEntryName(HCdvd* cdvd, s32 entryIndex);
extern void H_Cdvd_CacheAddArchiveEntries(const char* pathPrefix, const void* archiveData);
extern const char gCampSystemMessageBmd[];
extern void nmMesWindowUpdateCurrentAndRelease(void);
typedef struct MaestroMarkSpriteWork
{
    s32 state;
    s32 mode;
    s32 frame;
    u32 pad_000c;
    GsTransition animation;
    MaestroBlobNode* blob;
} MaestroMarkSpriteWork;
/* 0x2a bytes. Per-effect header at the start of each effect archive file. */
typedef struct MaestroArchiveHeader
{
    u8 unused0000[8];                    /* 0x00 */
    s16 resourceCount;               /* 0x08 */
    s16 colorOffset[3][4];            /* 0x0a colour offsets [red, green, blue][resource] */
    u8 unused0022[8];                    /* 0x22 */
} MaestroArchiveHeader;
typedef struct MaestroPerEffectWork
{
    s32 state;                       /* +0x000 */
    s32 effectCount;                 /* +0x004 */
    u32 memberCharIds[3];            /* +0x008 charIds (PcId) of the three party members shown by the cut-in */
    KwlnTask* streamTask;            /* +0x014 */
    u32 pad_0018;
    KwlnTask* resourceTasks[3];      /* +0x01c */
    void* streams[6];                 /* +0x028 */
    void* loadedResources[6];         /* +0x040 */
    HCdvd* cdvd[9];                  /* +0x058 */
    void* recordPointers[3];         /* +0x07c */
    MaestroArchiveHeader recordData[3]; /* +0x088 */
    u8 pad_0106[2];
    s32 completionCounts[3];          /* +0x108 */
    s32 frame;                        /* +0x114 */
    u8 pad_0118[0xc];
    HCdvd archive[2];                 /* +0x124 archives handed to the stream tasks */
    MaestroBlobNode* blob;            /* +0x7ec */
    u8 pad_07f0[0x44];             /* +0x7f0, retail sizeof 0x834 */
} MaestroPerEffectWork;
typedef struct MaestroCampSpriteSetupWork
{
    s32 state;                        /* +0x00 */
    void* resources[14];              /* +0x04 */
    HCdvd* archive;                   /* +0x3c */
    u32 initializeMessages;           /* +0x40 */
    struct GsTransition* ownerPool;                  /* +0x44 */
} MaestroCampSpriteSetupWork;
#include "Kernel/Kwln/kwln.h"
#include "Script/scrTraceCode.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "h_sfdply.h"
#include "rw/rwplcore.h"

/* MaestroPerEffectWork::state of the PerEfect2 cut-in (h_perefect2UpdatePerEfect2DrawTask); states 0 .. 2 are the setup and have no proposal. Names and evidence: the w6-eff enum proposals
 * and their review (docs/notes/recovery-inventory-64.md). */
typedef enum PerEfect2State
{
    PEREFECT2_READY = 3,   /* parked: the case does nothing, h_perefect2IsPerEfect2Ready tests it */
    PEREFECT2_START = 4,   /* set by h_perefect2StartPerEfect2: starts the resource tasks and the movie, creates the S-mark sprite task and moves to PLAYING */
    PEREFECT2_PLAYING = 5  /* draws the closing burst (frames 10 .. 80) and stops */
} PerEfect2State;
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
#define HSFD_TABLE(base, index) ((u8*)(base) + ((index) * 0x28))
extern void uttmxFitUvToBounds(struct MaestroResourceWork* work, s32 from, s32 to);
#define HSFD_ENTRY_COUNT 256
#define HSFD_QUEUE_COUNT 1
#define HSFD_DECODE_SLOTS 6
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
typedef struct HSfdQueueEntry
{
    HSfdAsyncEntry* next;
    HSfdQueueSlot* queue;
    u8 pad_0008[0x1d0];
} HSfdQueueEntry;
typedef struct HSfdCueEntry
{
    s32 active;
    s16 bank;
    s16 pad_0006;
    s32 param;
} HSfdCueEntry;
typedef struct HSfdDmaDescriptor
{
    const void* src;
    void* dst;
    u32 size;
    u32 mode;
} HSfdDmaDescriptor;
typedef struct EeThreadStatus
{
    s32 status;
    u8 unused0004[0x2C]; /* part of a whole-struct copy; no code reads it */
} EeThreadStatus;




/* W419 scalar-size probe was unchanged at nd1332, object 2032/window2336. */
/* W418 rejected slot-pointer probe: nd214,obj324 -> nd145,obj204; rate 66.05% -> 71.08% (size loophole). */



/* W414: hidden-return scan found no h_maestro candidate; materializing depth in count, then initializing i before the shift, reached nd14 -> 0 (obj 168/176). */

/* Decode a version-2 TMX0 buffer into a newly created image, converting its palette and pixel data.
 * Return NULL if the header or pixel format is unsupported. Indexed TMX palettes have four- or
 * eight-bit image depth. */
/* Removing this worsens H_Maestro_ReleaseCutInHold (nd2 -> nd4); loses H_Maestro_SetCutInPosition (MATCH nd0 -> MISMATCH nd4) - measured W161. */







 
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
/* ------------------------------------------------------------------------- */
/* Pre-Camp sprite/effect task slice (retail 0x117440-0x119F10). */













/* W419 mask-then-shift color extraction probe for both 00113A30/00113D80 worsened nd434,obj808 to nd549,obj816; reverted. */
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */

// Same reconstruction pattern as H_Maestro_DrawTexturedRect below.
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */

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

/* Removing this worsens H_Maestro_DrawWideTexturedBand (nd988 -> nd1385) - measured W161. */
/* W418 rejected color-width probes: s32 nd864,obj1680 -> nd932,obj1624; u32 -> nd948,obj1672; u16/u8 object2320 nd1708/1699; declaration/mask permutations were neutral. */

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

// Retail reconstruction: camera/state setup (0x114e70-0x114fec), vertex/color loop (0x115030-0x115164), UV/orientation staging (0x115168-0x115294), and final draw (0x1152a0-0x115300).

/* Retail 0x115350-0x1158a0 builds a four-vertex strip with inline state setup,
 * point staging, doubled-alpha channel conversion, and a final draw.  The
 * corresponding logic is reconstructed below; remaining differences are
 * compiler frame/register layout across the same retail ranges. */
/* W417 signature-order negative: one float argument leaves no float/int class ordering; alpha permutation is semantically unsafe. */
/* W419 adding explicit final 0xff masks to the extracted channels was neutral: nd877, object1232/window1376. */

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


// Deep reconstruction pass restored per-state HSFD_TABLE lookups to use
// work->id directly (matching retail) instead of a cached movieId local,
// removed several dead/duplicate locals (decoder, rasterTarget, redundant
// config declaration, unused state local), and typed the render-state
// function pointer table access explicitly. object_size grew toward the
// retail window as genuine logic was restored; normalized_diff moved
// slightly worse, which is expected for this class of fix.














/* W420 collateral from twin ABI reorder: nd4399,obj6732/window7296 (rate 0.653446) -> nd4404,obj6736/window7296 (rate 0.653800); retained for the twin improvement. */
#pragma push
/* measured: h_perefect2UpdatePerEfect2DrawTask 684 -> 0 edits: opt_loop_invariants on hoists the 320/224
 * ring-vertex constants; opt_lifetimes on splits the reused i/j counters (as in same-TU sibling
 * H_Maestro_UpdateCutInPlayerTask) so the inner loop counter pushes before the CSE row pointer (v71 -> $s3, task -> $s4). */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Update of the "H_PerEfect2Draw" task: loads the per_efc2 archive and the persona's textures, creates the cut-in,
 * runs the multi-state play (hold, slide, burst, end) and draws the gradient quads. */
// FUN_00117540
void* h_perefect2UpdatePerEfect2DrawTask(KwlnTask* task)
{
    MaestroPerEffectWork* work;
    char path[256];
    u32 size;
    u32 effectSize;
    u32 wasReady;
    MaestroStreamDimensions dimensions;
    MaestroArchiveHeader* header;
    MaestroFrameRecord* record;
    RwTexture* resource;
    RwV2d points[4];
    f32 angle0;
    f32 angle1;
    s32 ready;
    s32 i;
    s32 j;
    s32 radius;
    s32 alpha;
    s32 age;

    work = (MaestroPerEffectWork*)task->workData;
    kwlnGetMainCamera();
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);

    switch (work->state) {
    case 0: {
        s32 effect;
        work->effectCount = 0;
        for (effect = 0; effect < 3; effect++) {
            if (work->memberCharIds[effect] != 0) {
                work->effectCount++;
            }
        }
        if (work->effectCount != 0) {
            work->effectCount--;
        }
        if (datGetScenarioMode() != 0) {
            switch (work->effectCount) {
            case 0:
                if (work->memberCharIds[0] == PC_SHINJIRO_OR_METIS) {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[0]);
                } else {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                }
                work->cdvd[1] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                work->cdvd[0] = H_Cdvd_Request("battle/cutin/AGS_per_efc2_1.bin", HCDVD_FILEARCHIVE);
                break;
            case 1:
                if (work->memberCharIds[0] == PC_SHINJIRO_OR_METIS) {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[0]);
                } else {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                }
                work->cdvd[1] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                if (work->memberCharIds[1] == PC_SHINJIRO_OR_METIS) {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[1]);
                } else {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[1]);
                }
                work->cdvd[2] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                work->cdvd[0] = H_Cdvd_Request("battle/cutin/AGS_per_efc2_2.bin", HCDVD_FILEARCHIVE);
                break;
            case 2:
                if (work->memberCharIds[0] == PC_SHINJIRO_OR_METIS) {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[0]);
                } else {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                }
                work->cdvd[1] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                if (work->memberCharIds[1] == PC_SHINJIRO_OR_METIS) {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[1]);
                } else {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[1]);
                }
                work->cdvd[2] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                if (work->memberCharIds[2] == PC_SHINJIRO_OR_METIS) {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[2]);
                } else {
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[2]);
                }
                work->cdvd[3] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                work->cdvd[0] = H_Cdvd_Request("battle/cutin/AGS_per_efc2_3.bin", HCDVD_FILEARCHIVE);
                break;
            }
        } else {
            switch (work->effectCount) {
            case 0:
                sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                work->cdvd[1] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                work->cdvd[0] = H_Cdvd_Request("battle/cutin/per_efc2_1.bin", HCDVD_FILEARCHIVE);
                break;
            case 1:
                sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                work->cdvd[1] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[1]);
                work->cdvd[2] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                work->cdvd[0] = H_Cdvd_Request("battle/cutin/per_efc2_2.bin", HCDVD_FILEARCHIVE);
                break;
            case 2:
                sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                work->cdvd[1] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[1]);
                work->cdvd[2] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[2]);
                work->cdvd[3] = H_Cdvd_Request(path, HCDVD_FILENORMAL);
                work->cdvd[0] = H_Cdvd_Request("battle/cutin/per_efc2_3.bin", HCDVD_FILEARCHIVE);
                break;
            }
        }
        work->state = 1;
        break;
    }
    case 1:
        ready = 1;
        for (i = 0; i < 9; i++) {
            if (work->cdvd[i] != NULL && H_Cdvd_IsFileLoaded(work->cdvd[i]) == 0) {
                ready = 0;
            }
        }
        if (ready != 0) {
            for (i = 0; i < work->effectCount + 1; i++) {
                memcpy(&work->recordData[i], H_Cdvd_ArchiveGetFile(work->cdvd[0], i + 1, &size), sizeof(MaestroArchiveHeader));
                header = H_Cdvd_ArchiveGetFile(work->cdvd[0], i + 1, &size);
                work->recordPointers[i] = (MaestroFrameRecord*)(header + 1);
                record = work->recordPointers[i];
                work->completionCounts[i] = 0;
                for (j = 0; j < 1000; j++) {
                    s8 type = record[j].type;
                    if (type == -2) {
                        work->completionCounts[i]--;
                        break;
                    } else if (type == -1) {
                        work->completionCounts[i]++;
                    }
                }
                work->resourceTasks[i] = uttmxCreateCutInDrawTask(task, 0x18c0, work->recordPointers[i], work->recordData[i].resourceCount);
                for (j = 0; j < 3; j++) {
                    s16 index;
                    if (j == 2) {
                        index = 1;
                    } else if (j == 0) {
                        index = 3;
                    } else {
                        index = 4;
                    }
                    uttmxSetCutInColorOffset(work->resourceTasks[i], index, work->recordData[i].colorOffset[0][j],
                                  work->recordData[i].colorOffset[1][j], work->recordData[i].colorOffset[2][j]);
                }
            }
            work->blob = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd[0], 0, &effectSize));
            if (datGetScenarioMode() != 0) {
                switch (work->effectCount) {
                case 0:
                    if (work->memberCharIds[0] == PC_SHINJIRO_OR_METIS) {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[0]);
                    } else {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                    }
                    work->streams[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0xf6);
                    work->streams[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0xf7);
                    for (i = 0; i <= 0; i++) {
                        work->archive[i].request.fileMemory = H_Cdvd_ArchiveGetFile(work->cdvd[0], i + 3, &work->archive[i].request.fileSize);
                        H_Cdvd_CacheAddArchiveEntries("battle/cutin/", work->archive[i].request.fileMemory);
                    }
                    dimensions.values[0] = 0x28;
                    dimensions.values[1] = 1;
                    dimensions.values[2] = 0xa;
                    dimensions.values[3] = 5;
                    work->streamTask = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW_PLUS_1, dimensions, &work->archive[0]);
                    break;
                case 1:
                    if (work->memberCharIds[0] == PC_SHINJIRO_OR_METIS) {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[0]);
                    } else {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                    }
                    work->streams[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x10c);
                    work->streams[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x10d);
                    if (work->memberCharIds[1] == PC_SHINJIRO_OR_METIS) {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[1]);
                    } else {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[1]);
                    }
                    work->streams[2] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x113);
                    work->streams[3] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x115);
                    for (i = 0; i <= 0; i++) {
                        work->archive[i].request.fileMemory = H_Cdvd_ArchiveGetFile(work->cdvd[0], i + 4, &work->archive[i].request.fileSize);
                        H_Cdvd_CacheAddArchiveEntries("battle/cutin/", work->archive[i].request.fileMemory);
                    }
                    dimensions.values[0] = 0x28;
                    dimensions.values[1] = 1;
                    dimensions.values[2] = 0xb;
                    dimensions.values[3] = 5;
                    work->streamTask = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW_PLUS_1, dimensions, &work->archive[0]);
                    break;
                case 2:
                    if (work->memberCharIds[0] == PC_SHINJIRO_OR_METIS) {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[0]);
                    } else {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                    }
                    work->streams[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x12b);
                    work->streams[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x12c);
                    if (work->memberCharIds[1] == PC_SHINJIRO_OR_METIS) {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[1]);
                    } else {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[1]);
                    }
                    work->streams[2] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x132);
                    work->streams[3] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x133);
                    if (work->memberCharIds[2] == PC_SHINJIRO_OR_METIS) {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/AGS_a_%03X.tmx", work->memberCharIds[2]);
                    } else {
                        sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[2]);
                    }
                    work->streams[4] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x139);
                    work->streams[5] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x13a);
                    for (i = 0; i <= 0; i++) {
                        work->archive[i].request.fileMemory = H_Cdvd_ArchiveGetFile(work->cdvd[0], i + 5, &work->archive[i].request.fileSize);
                        H_Cdvd_CacheAddArchiveEntries("battle/cutin/", work->archive[i].request.fileMemory);
                    }
                    dimensions.values[0] = 0x28;
                    dimensions.values[1] = 2;
                    dimensions.values[2] = 0xa;
                    dimensions.values[3] = 5;
                    work->streamTask = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW_PLUS_1, dimensions, &work->archive[0]);
                    break;
                }
            } else {
                switch (work->effectCount) {
                case 0:
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                    work->streams[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x14d);
                    work->streams[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x14e);
                    for (i = 0; i <= 0; i++) {
                        work->archive[i].request.fileMemory = H_Cdvd_ArchiveGetFile(work->cdvd[0], i + 3, &work->archive[i].request.fileSize);
                        H_Cdvd_CacheAddArchiveEntries("battle/cutin/", work->archive[i].request.fileMemory);
                    }
                    dimensions.values[0] = 0x28;
                    dimensions.values[1] = 1;
                    dimensions.values[2] = 0xa;
                    dimensions.values[3] = 0;
                    work->streamTask = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW_PLUS_1, dimensions, &work->archive[0]);
                    break;
                case 1:
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                    work->streams[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x15e);
                    work->streams[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x15f);
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[1]);
                    work->streams[2] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x161);
                    work->streams[3] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x162);
                    for (i = 0; i <= 0; i++) {
                        work->archive[i].request.fileMemory = H_Cdvd_ArchiveGetFile(work->cdvd[0], i + 4, &work->archive[i].request.fileSize);
                        H_Cdvd_CacheAddArchiveEntries("battle/cutin/", work->archive[i].request.fileMemory);
                    }
                    dimensions.values[0] = 0x28;
                    dimensions.values[1] = 1;
                    dimensions.values[2] = 0xb;
                    dimensions.values[3] = 0;
                    work->streamTask = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW_PLUS_1, dimensions, &work->archive[0]);
                    break;
                case 2:
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[0]);
                    work->streams[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x172);
                    work->streams[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x174);
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[1]);
                    work->streams[2] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x176);
                    work->streams[3] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x178);
                    sprintf(path, "battle/cutin/c71_c80_L_L_1/a_%03X.tmx", work->memberCharIds[2]);
                    work->streams[4] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x17a);
                    work->streams[5] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/c71_c80_L_L_1/back00.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_perefect2.c", 0x17c);
                    for (i = 0; i <= 0; i++) {
                        work->archive[i].request.fileMemory = H_Cdvd_ArchiveGetFile(work->cdvd[0], i + 5, &work->archive[i].request.fileSize);
                        H_Cdvd_CacheAddArchiveEntries("battle/cutin/", work->archive[i].request.fileMemory);
                    }
                    dimensions.values[0] = 0x28;
                    dimensions.values[1] = 2;
                    dimensions.values[2] = 0xa;
                    dimensions.values[3] = 0;
                    work->streamTask = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW_PLUS_1, dimensions, &work->archive[0]);
                    break;
                }
            }
            work->state = 2;
        }
        break;
    case 2:
        ready = 1;
        if (campD8IsSpritePackLoaded(&work->blob->state) == 0) {
            ready = 0;
        }
        for (i = 0; i < 6; i++) {
            if (work->loadedResources[i] == NULL) {
                if (work->streams[i] != NULL) {
                    work->loadedResources[i] = hsfdAsyncTakeResult(work->streams[i], &wasReady, NULL);
                    if (wasReady == 0) {
                        ready = 0;
                    } else {
                        work->streams[i] = NULL;
                    }
                }
            }
        }
        for (i = 0; i < 3; i++) {
            if (work->resourceTasks[i] != NULL && uttmxIsCutInLoaded(work->resourceTasks[i]) == 0) {
                ready = 0;
            }
        }
        if (ready != 0 && H_Maestro_IsCutInLoaded(work->streamTask) != 0) {
            switch (work->effectCount) {
            case 0:
                resource = work->loadedResources[0];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                resource = work->loadedResources[1];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                uttmxSetCutInRuntimeResource(work->resourceTasks[0], 0, work->loadedResources[1]);
                uttmxSetCutInRuntimeResource(work->resourceTasks[0], 1, work->loadedResources[0]);
                break;
            case 1:
                resource = work->loadedResources[0];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                resource = work->loadedResources[1];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                uttmxSetCutInRuntimeResource(work->resourceTasks[0], 0, work->loadedResources[1]);
                uttmxSetCutInRuntimeResource(work->resourceTasks[0], 1, work->loadedResources[0]);
                resource = work->loadedResources[2];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                resource = work->loadedResources[3];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                uttmxSetCutInRuntimeResource(work->resourceTasks[1], 0, work->loadedResources[3]);
                uttmxSetCutInRuntimeResource(work->resourceTasks[1], 1, work->loadedResources[2]);
                break;
            case 2:
                resource = work->loadedResources[0];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                resource = work->loadedResources[1];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                uttmxSetCutInRuntimeResource(work->resourceTasks[0], 0, work->loadedResources[1]);
                uttmxSetCutInRuntimeResource(work->resourceTasks[0], 1, work->loadedResources[0]);
                resource = work->loadedResources[2];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                resource = work->loadedResources[3];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                uttmxSetCutInRuntimeResource(work->resourceTasks[1], 0, work->loadedResources[3]);
                uttmxSetCutInRuntimeResource(work->resourceTasks[1], 1, work->loadedResources[2]);
                resource = work->loadedResources[4];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                resource = work->loadedResources[5];
                resource->filterAddressing = (resource->filterAddressing & ~0xff00) | 0x3300;
                uttmxSetCutInRuntimeResource(work->resourceTasks[2], 0, work->loadedResources[5]);
                uttmxSetCutInRuntimeResource(work->resourceTasks[2], 1, work->loadedResources[4]);
                break;
            }
            work->state = PEREFECT2_READY;
        }
        break;
    case PEREFECT2_READY:
        break;
    case PEREFECT2_START:
        switch (work->effectCount) {
        case 0:
            uttmxStartCutIn(work->resourceTasks[0]);
            break;
        case 1:
            uttmxStartCutIn(work->resourceTasks[0]);
            uttmxStartCutIn(work->resourceTasks[1]);
            break;
        case 2:
            uttmxStartCutIn(work->resourceTasks[0]);
            uttmxStartCutIn(work->resourceTasks[1]);
            uttmxStartCutIn(work->resourceTasks[2]);
            break;
        }
        H_Maestro_StartCutIn(work->streamTask);
        h_perefect2CreateSMark2SprDrawTask(task, work->effectCount, work->blob);
        work->state = PEREFECT2_PLAYING;
        break;
    case PEREFECT2_PLAYING:
        if (work->frame >= 10) {
            age = work->frame - 10;
            if (age < 30) {
                if (age < 5) {
                    alpha = age * 255 / 5;
                } else {
                    alpha = 255;
                }
                H_Maestro_DrawFilledRect(100.0f, alpha | 0x0f395600, 0.0f, 0.0f, 0x280, 0x1c0);
            } else {
                age -= 30;
                if (age > 40) {
                    return KWLNTASK_STOP;
                }
                radius = age * 360 / 10;
                for (i = 0; i < 24; i++) {
                    angle0 = (f32)(i * 400 / 24);
                    angle1 = (f32)((i + 1) * 400 / 24);
                    angle0 = (3.1415927f * angle0) / 180.0f;
                    angle1 = (3.1415927f * angle1) / 180.0f;
                    points[0].x = 1000.0f * cosf(angle0);
                    points[0].y = 1000.0f * sinf(angle0);
                    points[1].x = 1000.0f * cosf(angle1);
                    points[1].y = 1000.0f * sinf(angle1);
                    points[2].x = (f32)radius * cosf(angle0);
                    points[2].y = (f32)radius * sinf(angle0);
                    points[3].x = (f32)radius * cosf(angle1);
                    points[3].y = (f32)radius * sinf(angle1);
                    for (j = 0; j < 4; j++) {
                        points[j].x += 320.0f;
                        points[j].y += 224.0f;
                    }
                    H_Maestro_DrawGradientQuad(100.0f, 0x0f3956ff, points[0], points[1], points[2], points[3], 0xff, 0xff, 0xff, 0xff);
                }
            }
        }
        work->frame++;
        for (i = 0; i < 3; i++) {
            if (work->resourceTasks[i] != NULL) {
                uttmxAdvanceCutInFrame(work->resourceTasks[i]);
            }
        }
        if (work->frame >= work->completionCounts[0]) {
            for (i = 0; i < 3; i++) {
                if (work->resourceTasks[i] != NULL) {
                    kwlnTaskDestroyWithHierarchy(work->resourceTasks[i]);
                    work->resourceTasks[i] = NULL;
                }
            }
        }
        break;
    default:
        break;
    }
    return NULL;
}
#pragma pop

/* Destroys the PerEfect2 cut-in: removes the cached effect archive, frees the blob and the nine file requests,
 * destroys the six loaded textures and the work block. */
// FUN_001191C0
void h_perefect2DestroyPerEfect2DrawTask(KwlnTask* task)
{
    MaestroPerEffectWork* work;
    void** entry;

    work = (MaestroPerEffectWork*)task->workData;
    if (work->archive[0].request.fileMemory != NULL)
    {
        H_Cdvd_CacheRemove(work->archive[0].request.fileMemory);
    }
    campD8FreeSpritePack(work->blob);
    {
        s32 i;

        for (i = 0; i < 9; i++)
        {
            entry = (void**)&work->cdvd[i];
            if (work->cdvd[i] != NULL)
            {
                H_Cdvd_Destroy(work->cdvd[i]);
                *entry = NULL;
            }
        }
    }
    {
        s32 i;

        for (i = 0; i < 6; i++)
        {
            entry = &work->loadedResources[i];
            if (work->loadedResources[i] != NULL)
            {
                RwTextureDestroy(work->loadedResources[i]);
                *entry = NULL;
            }
        }
    }
    RwFree(work);
}
/* W318 measured: opt_loop_invariants on changes dd10 nd67->0; ddc0 nd48->0; de40 nd79->0. */
// FUN_001192B0
KwlnTask* h_perefect2CreatePerEfect2DrawTask(KwlnTask* parent, const u32* config)
{
    MaestroPerEffectWork* work;
    KwlnTask* task;

    work = (MaestroPerEffectWork*)RwCalloc(1, sizeof(MaestroPerEffectWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_PerEfect2Draw", KWLN_PRIO_ETC_DRAW,
                          h_perefect2UpdatePerEfect2DrawTask, h_perefect2DestroyPerEfect2DrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->memberCharIds[0] = config[0];
    work->memberCharIds[1] = config[1];
    work->memberCharIds[2] = config[2];
    return task;
}
// FUN_00119380
u32 h_perefect2IsPerEfect2Ready(KwlnTask* perEfect2Task)
{
    return ((MaestroPerEffectWork*)perEfect2Task->workData)->state == PEREFECT2_READY;
}
/* Start the PerEfect2 cut-in: sets the task's state to 4, which h_perefect2UpdatePerEfect2DrawTask turns into the
 * start of the Maestro resource tasks, the stream and the S-mark sprite (state 5). Called once by
 * btlVoiceUpdatePerEfect2EndPacket, the battle packet btlVoice names 'End': it requests the start here, then waits
 * for the cut-in's end frame. */
// FUN_001193A0
void h_perefect2StartPerEfect2(KwlnTask* perEfect2Task)
{
    ((MaestroPerEffectWork*)perEfect2Task->workData)->state = PEREFECT2_START;
}
// Provisional name: role read from the body and the packet callers (Number of frames (40) the PerEfect2 battle packet counts after the ...)
// FUN_001193C0
u32 h_perefect2GetPerEfect2WaitFrames(KwlnTask* task)
{
    return 0x28;
}


/* Update task of the S-mark sprite of the PerEfect2 cut-in: a sprite that slides in (a 2 / 4 frame tween chosen by
 * the effect type) while shrinking and turning, wobbles for a few frames, then fades out and stops after 18 frames. */
// FUN_001193D0
void* h_perefect2UpdateSMark2SprDrawTask(KwlnTask* task)
{
    MaestroMarkSpriteWork* work;
    CampPair start;
    CampPair end;


    work = (MaestroMarkSpriteWork*)task->workData;
    switch (work->state)
    {
    case 0:
        switch (work->mode)
        {
        case 0:
            start.x = 168.0f;
            start.y = -76.0f;
            end.x = 264.0f;
            end.y = 141.0f;
            h_permixefcStartTransition(&work->animation, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, end, 0, 0, 100.0f, 4, 8);
            break;
        case 1:
            start.x = 84.0f;
            start.y = -158.0f;
            end.x = 227.0f;
            end.y = 76.0f;
            h_permixefcStartTransition(&work->animation, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, end, 0, 0, 100.0f, 8, 10);
            break;
        case 2:
            start.x = 168.0f;
            start.y = -76.0f;
            end.x = 264.0f;
            end.y = 141.0f;
            h_permixefcStartTransition(&work->animation, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, end, 0, 0, 100.0f, 13, 15);
            break;
        }
        work->state = 1;
        break;

    case 1:
        if (h_permixefcStepTransition(&work->animation) != 0)
        {
            GsTransition* anim = &work->animation;
            MaestroRenderNode* node = campD8MakeSprite(NULL, work->blob, 0);
            s32 elapsed;
            s32 scale;

            node->depth = anim->depth;
            node->x = anim->position.x;
            node->y = anim->position.y;
            elapsed = anim->elapsed - anim->start;
            scale = 0x34cc - (0x24cc * elapsed) / (anim->end - anim->start);
            node->xScale = scale;
            node->yScale = scale;
            node->pivotX = (scale * 0x10) / 4096;
            node->pivotY = (scale * 0x60) / 4096;
            node->angle = (f32)(elapsed * 30 / (anim->end - anim->start) - 50);
            node->alphaCutoff = 0;
            campD8SetSprite(node, true);
            campD8SubmitSprite(node);
            if (anim->end == anim->elapsed)
            {
                work->frame = 0;
                work->state = 2;
            }
        }
        break;

    case MAESTRO_MARK_SWING_UP:
        {
            GsTransition* anim;
            MaestroRenderNode* node;
            s32 frame = ++work->frame;
            anim = &work->animation;
            node = campD8MakeSprite(NULL, work->blob, 0);
            node->depth = anim->depth;
            node->x = anim->position.x;
            node->y = anim->position.y;
            node->pivotX = 0x10;
            node->pivotY = 0x60;
            node->angle = (f32)((frame * 0x1e) / 3 - 0x14);
            node->alphaCutoff = 0;
            campD8SetSprite(node, true);
            campD8SubmitSprite(node);
        }
        if (work->frame == 3)
        {
            work->frame = 0;
            work->state = 3;
        }
        break;

    case MAESTRO_MARK_SWING_BACK:
        {
            GsTransition* anim;
            MaestroRenderNode* node;
            s32 frame = ++work->frame;
            anim = &work->animation;
            node = campD8MakeSprite(NULL, work->blob, 0);
            node->depth = anim->depth;
            node->x = anim->position.x;
            node->y = anim->position.y;
            node->pivotX = 0x10;
            node->pivotY = 0x60;
            node->angle = (f32)(10 - (frame * 10) / 3);
            node->alphaCutoff = 0;
            campD8SetSprite(node, true);
            campD8SubmitSprite(node);
        }
        if (work->frame == 2)
        {
            work->frame = 0;
            work->state = 4;
        }
        break;

    case MAESTRO_MARK_HOLD_AND_FADE:
        {
            GsTransition* anim;
            MaestroRenderNode* node;
            work->frame++;
            anim = &work->animation;
            node = campD8MakeSprite(NULL, work->blob, 0);
            node->depth = anim->depth;
            node->x = anim->position.x;
            node->y = anim->position.y;
            node->pivotX = 0x10;
            node->pivotY = 0x60;
            if (work->frame < 15) {
                node->alphaCutoff = 0;
            } else {
                node->alphaCutoff = ((work->frame - 15) * 255) / 3;
            }
            campD8SetSprite(node, true);
            campD8SubmitSprite(node);
        }
        if (work->frame == 0x12)
        {
            return KWLNTASK_STOP;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00119930
void h_perefect2DestroySMark2SprDrawTask(KwlnTask* task)
{
    RwFree(task->workData);
}

/* W318 measured: opt_loop_invariants on changes e0d0 nd689->672; object1064/window1072. */
// FUN_00119960
KwlnTask* h_perefect2CreateSMark2SprDrawTask(KwlnTask* parent, s32 effectType, MaestroBlobNode* blob)
{
    MaestroMarkSpriteWork* work;
    KwlnTask* task;

    work = (MaestroMarkSpriteWork*)RwCalloc(1, 0x58, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_sMark2SprDraw", KWLN_PRIO_ETC_DRAW_PLUS_2,
                          h_perefect2UpdateSMark2SprDrawTask, h_perefect2DestroySMark2SprDrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->blob = blob;
    work->mode = effectType;
    return task;
}

// FUN_00119A20
void h_perefect2ClearCampResources(void)
{
    s32 i = 0;
    MaestroBlobNode** table = gCampResources;

    for (; i < 14; i++)
    {
        table[i] = NULL;
    }
}

// FUN_00119A60
void* h_perefect2GetCampResource(s32 resourceIndex)
{
    return gCampResources[resourceIndex];
}

/* W318 measured: opt_loop_invariants on changes e630 nd411->330; object524/window592. */
// FUN_00119A80
void h_perefect2SetCampResource(s32 resourceIndex, MaestroBlobNode* resource)
{
    gCampResources[resourceIndex] = resource;
}


// Retail unrolls the state-0 resource-load loop (14 literal calls, not a
// runtime loop) and dispatches via switch, not if/else-if. Rewritten from
// disasm; nd 261->10. Residual: 1 addu operand-order floor + 1 hoisted
// gCampResources pointer register-bank floor in the state-3-promote loop.
#pragma push
/* Removing this loses h_perefect2UpdateCampSprSetupFileTask (MATCH nd0 -> MISMATCH nd30) - measured W161. */
#pragma opt_loop_invariants on
/* Update of the camp sprite setup file task of PerEfect2: waits for the archive, creates the sprite packs from its
 * entries and publishes them to the camp resource table. */
// FUN_00119AA0
void* h_perefect2UpdateCampSprSetupFileTask(KwlnTask* task)
{
    MaestroCampSpriteSetupWork* work;
    u32 size;
    s32 i;
    u32 ready;

    work = (MaestroCampSpriteSetupWork*)task->workData;
    switch (work->state)
    {
    case 0:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0)
        {
            work->resources[0] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_ICON01, &size));
            work->resources[1] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_HELP01, &size));
            work->resources[2] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_CHARA, &size));
            work->resources[3] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_PERSONA_GRD, &size));
            work->resources[4] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_MAIN01, &size));
            work->resources[5] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_MAIN02, &size));
            work->resources[6] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_MAIN03, &size));
            work->resources[7] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_MAIN04, &size));
            work->resources[8] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_MAIN05, &size));
            work->resources[9] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_STATUS01, &size));
            work->resources[10] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_STATUS02, &size));
            work->resources[11] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_STATUS04, &size));
            work->resources[12] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_HELP06, &size));
            work->resources[13] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, CAMP_RES_HELP07, &size));
            work->ownerPool = h_permixefcAllocTransitions(0xc8);
            gCampTransitions = work->ownerPool;
            work->state = 1;
        }
        break;
    case 1:
        ready = true;
        for (i = 0; i < 14; i++)
        {
            if (work->resources[i] != NULL &&
                campD8IsSpritePackLoaded(work->resources[i]) == 0)
            {
                ready = false;
            }
        }
        if (ready != 0)
        {
            {
                s32 j = 0;

                for (; j < 14; j++)
                {
                    gCampResources[j] = work->resources[j];
                }
            }
            work->state = 3;
        }
        break;
    case 2:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0)
        {
            work->state = 3;
        }
        break;
    case 3:
        break;
    }
    nmMesWindowUpdateCurrentAndRelease();
    return KWLNTASK_CONTINUE;
}
#pragma pop

// Reconstructed from the retail window. The opening is the same render-state
// prologue the sibling uttmxUpdateCutInDrawTask already carries: two indirect calls
// through the D_00960090 render-state hook, near/far plane setup, a full
// 640x448 viewport, camera bind, then the 0x4e4 flag selecting between two
// RpSkyRenderStateSet pairs. Retail then gates the whole body on work[0] == 3
// (bne $a0, 3 branches to the tail); that body is fully reconstructed here
// as an element-loop over frame commands with color processing.
// FUN_00119E00
void h_perefect2DestroyCampSprSetupFileTask(KwlnTask* task)
{
    MaestroCampSpriteSetupWork* work;
    s32 i;
    void** slot;

    work = (MaestroCampSpriteSetupWork*)task->workData;
    for (i = 0; i < 14; i++)
    {
        slot = &work->resources[i];
        if (*slot != NULL)
        {
            campD8FreeSpritePack(*slot);
        }
        *slot = NULL;
    }
    if (work->archive != NULL)
    {
        H_Cdvd_Destroy(work->archive);
    }
    if (work->ownerPool != NULL)
    {
        RwFree(work->ownerPool);
        gCampTransitions = NULL;
    }
    {
        s32 j = 0;
        MaestroBlobNode** table = gCampResources;

        for (; j < 14; j++)
        {
            table[j] = NULL;
        }
    }
    RwFree(work);
    if (work->initializeMessages != 0)
    {
        fclDestroyMessage();
    }
    gCampSpriteSetupTask = NULL;
}

// Retail 0x10fbe4-0x110250 re-fetches command pointers and carries the prior
// endpoint into command-2 rectangles; preserve those conversions and spill slots.
/* W375 measured opt_loop_invariants off for uttmxUpdateCutInDrawTask: default nd2034/object3060; off nd2031/object3060; retained. */
// FUN_00119F10
KwlnTask* h_perefect2CreateCampSprSetupFileTask(KwlnTask* parent, u32 initializeMessages)
{
    MaestroCampSpriteSetupWork* work;
    KwlnTask* task;

    if (gCampSpriteSetupTask != NULL)
    {
        return NULL;
    }
    work = (MaestroCampSpriteSetupWork*)RwCalloc(1, 0x48, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampSprSetupFile", KWLN_PRIO_ETC_DRAW,
                          h_perefect2UpdateCampSprSetupFileTask, h_perefect2DestroyCampSprSetupFileTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    gCampSpriteSetupTask = task;
    if (datGetScenarioMode() != 0)
    {
        work->archive = H_Cdvd_Request("camp/camp_all2.pak", 1);
    }
    else
    {
        work->archive = H_Cdvd_Request("camp/camp_all.pak", 1);
    }
    work->initializeMessages = initializeMessages;
    if (initializeMessages != 0)
    {
        nmMesWindowOpenCurrent((struct BmdHeader*)gCampSystemMessageBmd);
    }
    return task;
}
