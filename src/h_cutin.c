#include "Kosaka/k_assert.h"
#include "h_cutin.h"
#include "include_asm.h"
#include "Camp/DrawTransition.h"
#include "temporary.h"
#include "h_maestro.h"
#include "rw/rwTextureInternal.h"
#include "h_uttmx_types.h"
#include "tmx.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "rw/rt2danim.h"
#include "h_cdvd.h"
#include "Main/g_data.h"
#include "Graphics/Model/mdlEffect.h"
#include "datCalendar.h"
#include "Main/Game/game_support.h"
#include "rw/rwcore.h"
#include "rwEngineCalls.h"
#include "temporary.h"
#include "h_sfd_async.h"
#include "hsndIds.h"
#include "h_cdvdFiles.h"
#include "pcId.h"



typedef struct Rt2dKeyFrameList Rt2dKeyFrameList;

struct Rt2dAnim
{
    RwSList* keyframes;               // 0x00
    f32 duration;                    // 0x04
    f32 currentTime;                 // 0x08
    u8 unused000c[4]; /* part of a whole-struct copy; no code reads it */
    Rt2dKeyFrameList* previous;       // 0x10
    Rt2dKeyFrameList* next;           // 0x14
    Rt2dKeyFrameList* last;           // 0x18
};

struct Rt2dAnimProps
{
    Rt2dObject* scene;                // 0x00
    u8 unused0004[8]; /* part of a whole-struct copy; no code reads it */
    RwSList* objectUpdates;           // 0x0c
    u8 unused0010[8]; /* part of a whole-struct copy; no code reads it */
};

typedef struct MaestroAnimationRecord
{
    u32 unused0000; /* part of a whole-struct copy; no code reads it */
    Rt2dAnim animation;              // 0x04
    Rt2dAnimProps properties;        // 0x20
} MaestroAnimationRecord;

extern void H_Maestro_Rewind(KwlnTask* hmaestroTask);
extern void* func_004aa410(RwCamera* camera);
extern void func_004a9d80(RwV2d* outXStep, RwV2d* outYStep, RwV2d* outOrigin);
extern void* func_004a9bf0();
extern void* func_004aef60(Rt2dObject* scene);
extern void* func_004ae060(Rt2dObject* scene);
extern void* func_004ae070(Rt2dObject* scene, f32 scaleX, f32 scaleY);
extern void* func_004ae0c0(Rt2dObject* scene, f32 offsetX, f32 offsetY);
extern void* func_004ae110(Rt2dObject* scene, RwRGBAReal* color);
extern void* func_004b45b0(void* maestro, RwStream* stream);
extern void* func_004b4c70(Rt2dMaestro* maestro);
extern void* func_004b3cc0(Rt2dMaestro* maestro);
extern void* func_004b5000(Rt2dMaestro* maestro, f32 time);
extern void* func_004b5330(Rt2dMaestro* maestro);
extern void* func_004b4d60(Rt2dMaestro* maestro);
extern void* func_004c1600(RwStream* stream, u32 type, u32 lengthOut, u32 versionOut);
extern void* RwStreamClose(RwStream* stream, void* data);

/* Rt2dMaestro, partial: only the animation pointer is read here. */

/* One 0x12-byte frame record of a Maestro effect archive; type -1 ends an effect, -2 ends the table. */

/* Runtime resource of a Maestro effect; the low byte of flags is its mode. */


typedef struct MaestroStreamArchiveHeader
{
    u8 unused0000[6]; /* part of a whole-struct copy; no code reads it */
    s16 stopFrame;
    s16 resourceCount;
    s16 colorOffset[3][4];
    u8 tail[8];
} MaestroStreamArchiveHeader;

/* H_Maestro_UpdateCutInPlayerTask streams the archive and then runs a draw child.
 * These states are separate from MaestroCutInState, which belongs to the child. */
typedef enum MaestroStreamState
{
    MAESTRO_STREAM_REQUEST = 0,
    MAESTRO_STREAM_WAIT_ARCHIVE = 1,
    MAESTRO_STREAM_NEXT_RESOURCE = 2,
    MAESTRO_STREAM_UNUSED_3 = 3,
    MAESTRO_STREAM_LOADING = 4,
    MAESTRO_STREAM_LOADED = 5,
    MAESTRO_STREAM_START = 6,
    MAESTRO_STREAM_WAIT_DRAW = 7,
    MAESTRO_STREAM_PLAYING = 8
} MaestroStreamState;

typedef struct MaestroStreamWork
{
    s32 state; // MaestroStreamState
    s32 resourceIndex;
    void* resources[40];
    s16 dimensions[4];
    KwlnTask* resourceTask;
    s32 frameIndex;
    s32 recordCount;
    s32 holdReached;                // set when frameIndex reaches archiveHeader.stopFrame while the hold is not released; the player then waits
    s32 holdReleased;               // nonzero: the hold at stopFrame is released (H_Maestro_ReleaseCutInHold)
    void* stream;
    HCdvd* cdvd;
    MaestroStreamArchiveHeader archiveHeader;
    MaestroFrameRecord* records;
    char path[256];
    char basePath[256];
    RwV2d position;
    u32 renderFlags;
    u32 createCustomPriorityTask;
    u32 resourceTaskPriority;
    u32 useCdvd;
} MaestroStreamWork;


static const RwV3d sRotationAxisZ = {0.0f, 0.0f, 1.0f};
static const char* const sCutinPackNames[225] = {
    "c01_1100.cpk", "c01_1101.cpk", "c01_1201.cpk", "c01_1c00.cpk",
    "c01_3101.cpk", "c02_1101.cpk", "c02_1102.cpk", "c02_1104.cpk",
    "c02_1105.cpk", "c02_1201.cpk", "c02_1204.cpk", "c02_1205.cpk",
    "c02_2101.cpk", "c02_2107.cpk", "c02_2200.cpk", "c02_2201.cpk",
    "c02_2202.cpk", "c02_2207.cpk", "c02_3200.cpk", "c02_3201.cpk",
    "c02_3202.cpk", "c02_3203.cpk", "c02_4c00.cpk", "c02_4c01.cpk",
    "c02_4c02.cpk", "c02_4c03.cpk", "c03_2200.cpk", "c03_2201.cpk",
    "c03_2202.cpk", "c03_4c00.cpk", "c03_4c01.cpk", "c03_4c02.cpk",
    "c03_4c03.cpk", "c04_3101.cpk", "c04_1104.cpk", "c04_1105.cpk",
    "c04_1204.cpk", "c04_1205.cpk", "c04_2101.cpk", "c04_2200.cpk",
    "c04_2201.cpk", "c04_2202.cpk", "c04_2203.cpk", "c04_2204.cpk",
    "c04_2205.cpk", "c04_3200.cpk", "c04_4200.cpk", "c04_4201.cpk",
    "c04_4202.cpk", "c04_4203.cpk", "c05_1101.cpk", "c05_1102.cpk",
    "c05_1104.cpk", "c05_1105.cpk", "c05_1200.cpk", "c05_1201.cpk",
    "c05_1204.cpk", "c05_1205.cpk", "c05_2101.cpk", "c05_2104.cpk",
    "c05_2105.cpk", "c05_2200.cpk", "c05_2201.cpk", "c05_2202.cpk",
    "c05_3200.cpk", "c05_3201.cpk", "c05_3202.cpk", "c05_3203.cpk",
    "c05_4100.cpk", "c05_4101.cpk", "c05_4102.cpk", "c05_4103.cpk",
    "c05_4200.cpk", "c05_4201.cpk", "c06_1101.cpk", "c06_1104.cpk",
    "c06_1105.cpk", "c06_1201.cpk", "c06_1204.cpk", "c06_1205.cpk",
    "c06_2101.cpk", "c06_2200.cpk", "c06_2201.cpk", "c06_2202.cpk",
    "c06_3101.cpk", "c06_3200.cpk", "c06_3201.cpk", "c06_3202.cpk",
    "c06_4200.cpk", "c06_4201.cpk", "c06_4202.cpk", "c06_4203.cpk",
    "c06_4204.cpk", "c06_4205.cpk", "c07_1100.cpk", "c07_1101.cpk",
    "c07_1102.cpk", "c07_1104.cpk", "c07_1105.cpk", "c07_1204.cpk",
    "c07_1205.cpk", "c07_2101.cpk", "c07_2200.cpk", "c07_2201.cpk",
    "c07_2202.cpk", "c07_3200.cpk", "c07_3201.cpk", "c07_3202.cpk",
    "c07_3203.cpk", "c07_3204.cpk", "c07_3205.cpk", "c07_3206.cpk",
    "c07_3207.cpk", "c07_4100.cpk", "c07_4200.cpk", "c07_4201.cpk",
    "c07_4202.cpk", "c07_4203.cpk", "c07_4204.cpk", "c07_4205.cpk",
    "c08_2200.cpk", "c08_2201.cpk", "c08_2202.cpk", "c08_4200.cpk",
    "c08_4201.cpk", "c08_4202.cpk", "c08_4203.cpk", "c09_1104.cpk",
    "c09_1105.cpk", "c09_1204.cpk", "c09_1205.cpk", "c09_2101.cpk",
    "c09_2200.cpk", "c09_2201.cpk", "c09_2202.cpk", "c09_3200.cpk",
    "c09_3201.cpk", "c09_3202.cpk", "c09_4200.cpk", "c09_4201.cpk",
    "c10_2a00.cpk", "c10_2a01.cpk", "c10_4a00.cpk", "c10_4a01.cpk",
    "c11_1a04.cpk", "c11_1a05.cpk", "c11_2a00.cpk", "c11_2a01.cpk",
    "c11_2a02.cpk", "c11_3a00.cpk", "c11_3a01.cpk", "c11_4a00.cpk",
    "c14_2a00.cpk", "c14_2a01.cpk", "c17_1a00.cpk", "c17_2a00.cpk",
    "c17_2a01.cpk", "c17_2a02.cpk", "c17_3a00.cpk", "c17_3a01.cpk",
    "c18_2a00.cpk", "c18_2a01.cpk", "c18_2a02.cpk", "c18_3a00.cpk",
    "c19_2a00.cpk", "c19_2a01.cpk", "c19_2a02.cpk", "c19_2a03.cpk",
    "c19_3a00.cpk", "c19_3a01.cpk", "c19_3a02.cpk", "c19_4a00.cpk",
    "c19_4a01.cpk", "c20_2a00.cpk", "c20_3a00.cpk", "c29_2a00.cpk",
    "c29_2a01.cpk", "c29_2a02.cpk", "c29_2a03.cpk", "c29_2a04.cpk",
    "c29_2a05.cpk", "c29_4a00.cpk", "c29_4a01.cpk", "c29_4a02.cpk",
    "c40_3a00.cpk", "c40_3a01.cpk", "c40_3a02.cpk", "c40_3a03.cpk",
    "c40_3a04.cpk", "c40_3a05.cpk", "c40_3a06.cpk", "c40_3a07.cpk",
    "c40_3a08.cpk", "c40_3a09.cpk", "c40_3b00.cpk", "c40_3b01.cpk",
    "c40_3b02.cpk", "c40_3b03.cpk", "c40_3b04.cpk", "c40_3b05.cpk",
    "c40_3b06.cpk", "c40_3b08.cpk", "c40_3b09.cpk", "c41_3a00.cpk",
    "c41_3a01.cpk", "c41_3a02.cpk", "c41_3a03.cpk", "c41_3a04.cpk",
    "c41_3a05.cpk", "c41_3a06.cpk", "c41_3a07.cpk", "c41_3a08.cpk",
    "c41_3a09.cpk", "c41_3b00.cpk", "c41_3b01.cpk", "c41_3b02.cpk",
    "c41_3b03.cpk", "c41_3b04.cpk", "c41_3b05.cpk", "c41_3b06.cpk",
    "c41_3b08.cpk", "c41_3b09.cpk", "c98_0000.cpk", "c99_0000.cpk",
    ""
};
extern const char D_005D6B50[];
extern void* uttmxUpdateCutInDrawTask(KwlnTask* task);
extern const char* H_Cdvd_ArchiveEntryName(HCdvd* cdvd, s32 entryIndex);
extern void H_Cdvd_CacheAddArchiveEntries(const char* pathPrefix, const void* archiveData);
extern u32 func_004a5540(void* resource);
extern void func_004a6200(void* resource, const f32* uv0, const f32* uv1, const f32* uv2, const f32* uv3);
extern void func_004ac120(void* resource, f32* output);
extern u32 func_004ac390(void* resource);
extern void uttmxDrawCutInFrame(KwlnTask* task);
extern void* gCampFontSpritePacks[];
/* 0x2a bytes. Per-effect header at the start of each effect archive file. */
/* H_Maestro_UpdatePerEfect0DrawTask and H_Maestro_UpdatePerEfect1DrawTask
 * park at READY when their cut-in players are loaded; their start APIs set START. */
typedef enum MaestroSceneState
{
    MAESTRO_SCENE_REQUEST = 0,
    MAESTRO_SCENE_WAIT_FILE = 1,
    MAESTRO_SCENE_WAIT_LOAD = 2,
    MAESTRO_SCENE_READY = 3,
    MAESTRO_SCENE_START = 4,
    MAESTRO_SCENE_PLAY = 5
} MaestroSceneState;

typedef struct MaestroSceneWork
{
    s32 state;                      // 0x00. See MaestroSceneState.
    s32 param;                      // 0x04
    s32 param2;                     // 0x08
    KwlnTask* streams[3];           // 0x0c
    u8 pad_0018[0x0c];
    HCdvd* file;                    // 0x24
    u8 pad_0028[0x40];
    s32 slot[4];                    // 0x68
    s32 requestEnd;                 // 0x78
    s32 ending;                     // 0x7c
    HCdvd archive[3];               // 0x80 embedded archives, fileMemory released with FUN_00102870
    void* tail[2];                  // 0xaac released with mdlEffectDestroy
} MaestroSceneWork;
typedef struct MaestroPartWork
{
    s32 state;                      // 0x00. See MaestroSceneState.
    s32 param;                      // 0x04
    KwlnTask* streamTask;            // 0x08
    u8 pad_000c[4];
    KwlnTask* subTask;              // 0x10
    u8 pad_0014[8];
    void* rasters[2];               // 0x1c released with RwTextureDestroy
    HCdvd* files[3];                 // 0x24 released with H_Cdvd_Destroy
    u8 pad_0030[0x34];
    s32 frame;                      // 0x64
    s32 pad_0068;                     // 0x68
    s32 endRequested;               // 0x6c. 1 once the btlVoice end request arrived (H_Maestro_RequestEndPerEfect1); state 5 then releases the cut-in hold
    HCdvd archive[2];               // 0x70 embedded archives, fileMemory released with H_Cdvd_CacheRemove
    MaestroBlobNode* overlay;                  // 0x738
} MaestroPartWork;
typedef struct MaestroBlobTaskWork
{
    s32 state;                      // 0x00
    s32 frame;                      // 0x04
    u8 pad_0008[4];
    u32 endRequested;               // 0x0c. 1 once the end was requested (H_Maestro_RequestEndMarkSprDraw); state 3 then starts the fade-out
    void* blob;                     // 0x10
    GsTransition transition;        // 0x14
} MaestroBlobTaskWork;
#include "Kernel/Kwln/kwln.h"
#include "Script/scrTraceCode.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "h_sfdply.h"
#include "rw/rwplcore.h"
#include "rwEngineCalls.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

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
extern void uttmxFitUvToBounds(struct MaestroResourceWork* work, s32 from, s32 to);
#define HSFD_ENTRY_COUNT 256
#define HSFD_QUEUE_COUNT 1
#define HSFD_DECODE_SLOTS 6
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

#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

#pragma push
#pragma opt_propagation off
#pragma pop

/* W414: hidden-return scan found no h_maestro candidate; materializing depth in count, then initializing i before the shift, reached nd14 -> 0 (obj 168/176). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

#pragma opt_loop_invariants on
/* Decode a version-2 TMX0 buffer into a newly created image, converting its palette and pixel data.
 * Return NULL if the header or pixel format is unsupported. Indexed TMX palettes have four- or
 * eight-bit image depth. */
/* Removing this worsens H_Maestro_ReleaseCutInHold (nd2 -> nd4); loses H_Maestro_SetCutInPosition (MATCH nd0 -> MISMATCH nd4) - measured W161. */
#pragma opt_loop_invariants off
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off
#pragma opt_loop_invariants reset

#pragma opt_loop_invariants off
#pragma opt_loop_invariants reset

#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

void* uttmxCreateRasterFromTmx(const TmxHeader* tmx);

typedef struct MaestroStreamCue
{
    s8 dimensions[4];
    s8 bank;
    s8 cue;
} MaestroStreamCue;

/* Retail cue table at 005D53E0; the zero dimension terminates it. */
static const MaestroStreamCue sMaestroStreamCues[] = {
    {{ 2,  1,  2, 4}, 6, 2},
    {{ 2,  1,  2, 5}, 6, 2},
    {{ 2,  2,  1, 0}, 6, 2},
    {{ 2,  2,  2, 1}, 6, 1},
    {{ 2,  2,  2, 0}, 6, 2},
    {{ 2,  2,  2, 1}, 6, 2},
    {{ 2,  2,  2, 2}, 6, 1},
    {{ 2,  2,  3, 0}, 6, 2},
    {{ 2,  2,  3, 1}, 6, 1},
    {{ 2,  2,  4, 0}, 6, 2},
    {{ 2,  2,  4, 1}, 6, 1},
    {{ 2,  2,  6, 0}, 6, 2},
    {{ 2,  2,  6, 1}, 6, 1},
    {{ 2,  2, 12, 0}, 6, 2},
    {{ 2,  2, 12, 1}, 6, 1},
    {{ 2,  3,  2, 0}, 6, 1},
    {{ 2,  3,  2, 1}, 6, 2},
    {{ 2,  3,  2, 2}, 6, 2},
    {{ 2,  3,  2, 3}, 6, 1},
    {{ 2,  3,  3, 0}, 6, 1},
    {{ 2,  3,  4, 0}, 6, 1},
    {{ 2,  3,  6, 0}, 6, 1},
    {{ 2,  3, 12, 0}, 6, 1},
    {{ 2,  4, 12, 0}, 6, 0},
    {{ 2,  4, 12, 1}, 6, 0},
    {{ 2,  4, 12, 2}, 6, 0},
    {{ 2,  4, 12, 3}, 6, 0},
    {{ 3,  2,  1, 0}, 6, 2},
    {{ 3,  2,  1, 1}, 6, 1},
    {{ 3,  2,  2, 0}, 6, 2},
    {{ 3,  2,  2, 1}, 6, 2},
    {{ 3,  2,  2, 2}, 6, 1},
    {{ 3,  2, 12, 0}, 6, 2},
    {{ 3,  2, 12, 1}, 6, 1},
    {{ 3,  3,  1, 0}, 6, 1},
    {{ 3,  3,  1, 1}, 6, 2},
    {{ 3,  3,  1, 2}, 6, 2},
    {{ 3,  3,  2, 0}, 6, 1},
    {{ 3,  3,  2, 1}, 6, 2},
    {{ 3,  3,  2, 2}, 6, 2},
    {{ 3,  3, 12, 0}, 6, 1},
    {{ 3,  4, 12, 0}, 6, 0},
    {{ 3,  4, 12, 1}, 6, 0},
    {{ 3,  4, 12, 2}, 6, 0},
    {{ 3,  4, 12, 3}, 6, 0},
    {{ 4,  2,  1, 0}, 6, 2},
    {{ 4,  2,  1, 1}, 6, 1},
    {{ 4,  2,  2, 0}, 6, 2},
    {{ 4,  2,  2, 1}, 6, 2},
    {{ 4,  2,  2, 2}, 6, 1},
    {{ 4,  2,  2, 3}, 6, 2},
    {{ 4,  2,  2, 4}, 6, 2},
    {{ 4,  2,  2, 5}, 6, 1},
    {{ 4,  3,  1, 0}, 6, 1},
    {{ 4,  3,  2, 0}, 6, 1},
    {{ 4,  3,  2, 1}, 6, 2},
    {{ 4,  3,  2, 2}, 6, 2},
    {{ 4,  4,  2, 0}, 6, 0},
    {{ 4,  4,  2, 1}, 6, 0},
    {{ 4,  4,  2, 2}, 6, 0},
    {{ 4,  4,  2, 3}, 6, 0},
    {{ 5,  1,  2, 0}, 6, 1},
    {{ 5,  1,  2, 1}, 6, 2},
    {{ 5,  2,  1, 0}, 6, 2},
    {{ 5,  2,  1, 1}, 6, 1},
    {{ 5,  2,  2, 0}, 6, 2},
    {{ 5,  2,  2, 1}, 6, 2},
    {{ 5,  2,  2, 2}, 6, 1},
    {{ 5,  3,  1, 0}, 6, 1},
    {{ 5,  3,  2, 0}, 6, 1},
    {{ 5,  3,  2, 1}, 6, 2},
    {{ 5,  3,  2, 2}, 6, 2},
    {{ 5,  3,  2, 3}, 6, 2},
    {{ 5,  4,  1, 0}, 6, 0},
    {{ 5,  4,  1, 1}, 6, 0},
    {{ 5,  4,  1, 2}, 6, 0},
    {{ 5,  4,  1, 3}, 6, 0},
    {{ 5,  4,  2, 0}, 6, 1},
    {{ 5,  4,  2, 1}, 6, 2},
    {{ 6,  2,  1, 0}, 6, 2},
    {{ 6,  2,  1, 0}, 6, 2},
    {{ 6,  2,  2, 0}, 6, 2},
    {{ 6,  2,  2, 1}, 6, 2},
    {{ 6,  2,  2, 2}, 6, 1},
    {{ 6,  3,  1, 0}, 6, 1},
    {{ 6,  3,  2, 0}, 6, 1},
    {{ 6,  3,  2, 1}, 6, 2},
    {{ 6,  3,  2, 2}, 6, 2},
    {{ 6,  4,  1, 0}, 6, 0},
    {{ 6,  4,  1, 1}, 6, 0},
    {{ 6,  4,  1, 2}, 6, 0},
    {{ 6,  4,  1, 3}, 6, 0},
    {{ 6,  4,  2, 0}, 6, 0},
    {{ 6,  4,  2, 1}, 6, 0},
    {{ 6,  4,  2, 2}, 6, 0},
    {{ 6,  4,  2, 3}, 6, 0},
    {{ 6,  4,  2, 4}, 6, 0},
    {{ 6,  4,  2, 5}, 6, 0},
    {{ 7,  1,  1, 0}, 6, 1},
    {{ 7,  1,  1, 1}, 6, 2},
    {{ 7,  1,  1, 2}, 6, 2},
    {{ 7,  2,  1, 0}, 6, 2},
    {{ 7,  2,  1, 0}, 6, 1},
    {{ 7,  2,  2, 0}, 6, 2},
    {{ 7,  2,  2, 1}, 6, 2},
    {{ 7,  2,  2, 2}, 6, 1},
    {{ 7,  3,  1, 0}, 6, 1},
    {{ 7,  3,  2, 0}, 6, 1},
    {{ 7,  3,  2, 1}, 6, 2},
    {{ 7,  3,  2, 2}, 6, 2},
    {{ 7,  3,  2, 3}, 6, 2},
    {{ 7,  3,  2, 4}, 6, 2},
    {{ 7,  3,  2, 5}, 6, 2},
    {{ 7,  3,  2, 6}, 6, 1},
    {{ 7,  3,  2, 7}, 6, 2},
    {{ 7,  4,  1, 0}, 6, 2},
    {{ 7,  4,  2, 0}, 6, 0},
    {{ 7,  4,  2, 1}, 6, 0},
    {{ 7,  4,  2, 2}, 6, 0},
    {{ 7,  4,  2, 3}, 6, 0},
    {{ 7,  4,  2, 4}, 6, 0},
    {{ 7,  4,  2, 5}, 6, 0},
    {{ 8,  2,  1, 0}, 6, 2},
    {{ 8,  2,  1, 1}, 6, 1},
    {{ 8,  2,  2, 0}, 6, 2},
    {{ 8,  2,  2, 1}, 6, 2},
    {{ 8,  2,  2, 2}, 6, 1},
    {{ 8,  3,  1, 0}, 6, 1},
    {{ 8,  3,  2, 0}, 6, 1},
    {{ 8,  3,  2, 1}, 6, 2},
    {{ 8,  3,  2, 2}, 6, 2},
    {{ 8,  4,  2, 0}, 6, 0},
    {{ 8,  4,  2, 1}, 6, 0},
    {{ 8,  4,  2, 2}, 6, 0},
    {{ 8,  4,  2, 3}, 6, 0},
    {{ 9,  2,  1, 0}, 6, 2},
    {{ 9,  2,  1, 1}, 6, 1},
    {{ 9,  2,  2, 0}, 6, 2},
    {{ 9,  2,  2, 1}, 6, 2},
    {{ 9,  2,  2, 2}, 6, 1},
    {{ 9,  3,  1, 0}, 6, 1},
    {{ 9,  3,  2, 0}, 6, 1},
    {{ 9,  3,  2, 1}, 6, 2},
    {{ 9,  3,  2, 2}, 6, 2},
    {{ 9,  4,  2, 0}, 6, 0},
    {{ 9,  4,  2, 1}, 6, 0},
    {{10,  2, 10, 0}, 6, 2},
    {{10,  2, 10, 1}, 6, 1},
    {{10,  2, 11, 0}, 6, 2},
    {{10,  2, 11, 1}, 6, 1},
    {{10,  3, 10, 0}, 6, 1},
    {{10,  3, 11, 0}, 6, 1},
    {{10,  4, 10, 0}, 6, 0},
    {{10,  4, 10, 1}, 6, 0},
    {{11,  2, 10, 0}, 6, 2},
    {{11,  2, 10, 1}, 6, 2},
    {{11,  2, 10, 2}, 6, 1},
    {{11,  3, 10, 0}, 6, 1},
    {{11,  3, 10, 1}, 6, 2},
    {{11,  3, 10, 2}, 6, 2},
    {{11,  4, 10, 0}, 6, 0},
    {{14,  2, 10, 0}, 6, 1},
    {{14,  2, 10, 1}, 6, 2},
    {{15,  4, 10, 0}, 6, 2},
    {{17,  1, 10, 0}, 6, 2},
    {{17,  2, 10, 0}, 6, 2},
    {{17,  2, 10, 1}, 6, 2},
    {{17,  2, 10, 2}, 6, 1},
    {{17,  3, 10, 0}, 6, 2},
    {{17,  3, 10, 1}, 6, 2},
    {{18,  2, 10, 0}, 6, 2},
    {{18,  2, 10, 1}, 6, 2},
    {{18,  2, 10, 2}, 6, 1},
    {{18,  3, 10, 0}, 6, 1},
    {{19,  2, 10, 0}, 6, 2},
    {{19,  2, 10, 1}, 6, 2},
    {{19,  2, 10, 2}, 6, 1},
    {{19,  2, 10, 3}, 6, 1},
    {{19,  3, 10, 0}, 6, 1},
    {{19,  3, 10, 1}, 6, 2},
    {{19,  3, 10, 2}, 6, 2},
    {{19,  4, 10, 0}, 6, 0},
    {{19,  4, 10, 1}, 6, 0},
    {{20,  2, 10, 0}, 6, 1},
    {{20,  3, 10, 0}, 6, 1},
    {{29,  2, 10, 0}, 6, 2},
    {{29,  2, 10, 1}, 6, 2},
    {{29,  2, 10, 2}, 6, 1},
    {{29,  2, 10, 3}, 6, 1},
    {{29,  2, 10, 4}, 6, 2},
    {{29,  2, 10, 5}, 6, 2},
    {{29,  4, 10, 0}, 6, 0},
    {{29,  4, 10, 1}, 6, 0},
    {{29,  4, 10, 2}, 6, 0},
    {{ 0,  0,  0, 0}, 0, 0},
};
static const char sMaestroStreamSource[] = "h_cutin.c";
static const char sMaestroStreamDebug[] __attribute__((section(".sdata"))) = "%s\n";

#pragma push
/* measured: invariants nd 540 -> 0 hoist the record signs and channel constants;
 * lifetimes nd 61 -> 0 reuses the loop counter across slot and coordinate setup. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Update of the "H_CutInPlayer" task: state machine that requests the cut-in archive, loads each resource through
 * hsfdAsyncRequest, creates the draw child, starts it, plays the sound cues of the pack and advances one frame per
 * call until the records end. */
// FUN_001107D0
void* H_Maestro_UpdateCutInPlayerTask(KwlnTask* task)
{
    MaestroStreamWork* work = task->workData;

    switch (work->state) {
    case MAESTRO_STREAM_REQUEST:
        if (work->useCdvd != 0) {
            work->cdvd = H_Cdvd_Request(work->path, 1);
        }
        work->state = MAESTRO_STREAM_WAIT_ARCHIVE;
        break;
    case MAESTRO_STREAM_WAIT_ARCHIVE:
        if (work->useCdvd != 0) {
            if (H_Cdvd_IsFileLoaded(work->cdvd)) {
                work->resourceIndex = 0;
                work->state = MAESTRO_STREAM_NEXT_RESOURCE;
            }
        } else {
            work->resourceIndex = 0;
            work->state = MAESTRO_STREAM_NEXT_RESOURCE;
        }
        break;
    case MAESTRO_STREAM_NEXT_RESOURCE: {
        char path[256];
        const char* entry = H_Cdvd_ArchiveEntryName(work->cdvd, work->resourceIndex + 1);
        if (entry != NULL) {
            strcpy(path, work->basePath);
            strcat(path, entry);
            printf(sMaestroStreamDebug, path);
            work->stream = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, NULL, 0, NULL, NULL, 0, NULL,
                                         NULL, NULL, sMaestroStreamSource, 0x506);
            work->state = MAESTRO_STREAM_LOADING;
        } else {
            u32 size;
            MaestroStreamArchiveHeader* header;
            MaestroFrameRecord* records;
            s32 i;
            header = H_Cdvd_ArchiveGetFile(work->cdvd, 0, &size);
            memcpy(&work->archiveHeader, header, sizeof(*header));
            records = (MaestroFrameRecord*)(header + 1);
            work->records = records;
            work->recordCount = 0;
            for (i = 0; i < 1000; i++) {
                s8 type = records[i].type;
                if (type == -2) {
                    work->recordCount--;
                    break;
                } else if (type == -1) {
                    work->recordCount++;
                }
            }
            work->state = MAESTRO_STREAM_LOADED;
        }
        break;
    }
    case MAESTRO_STREAM_LOADING: {
        u32 finished;
        work->resources[work->resourceIndex] = hsfdAsyncTakeResult(work->stream, &finished, 0);
        if (finished) {
            MaestroRuntimeResource* resource;
            work->stream = NULL;
            resource = work->resources[work->resourceIndex];
            resource->flags = (resource->flags & ~0xff00) | 0x3300;
            work->resourceIndex++;
            work->state = MAESTRO_STREAM_NEXT_RESOURCE;
        }
        break;
    }
    case MAESTRO_STREAM_START: {
        MaestroResourceWork* child;
        s32 i;
        work->frameIndex = 0;
        if (work->createCustomPriorityTask != 0) {
            work->resourceTask = uttmxCreateCutInDrawTask(task, work->resourceTaskPriority,
                                               work->records, work->archiveHeader.resourceCount);
        } else {
            work->resourceTask = uttmxCreateCutInDrawTask(task, 0x14a6,
                                               work->records, work->archiveHeader.resourceCount);
        }
        ((MaestroResourceWork*)work->resourceTask->workData)->renderFlags = work->renderFlags;
        child = work->resourceTask->workData;
        child->position = work->position;
        for (i = 0; i < 2; i++) {
            uttmxSetCutInRuntimeResource(work->resourceTask, i, work->resources[i]);
        }
        for (i = 0; i < 3; i++) {
            s16 slot;
            if (i == 2) {
                slot = 1;
            } else if (i == 0) {
                slot = 3;
            } else {
                slot = 4;
            }
            uttmxSetCutInColorOffset(work->resourceTask, slot, work->archiveHeader.colorOffset[0][i],
                                          work->archiveHeader.colorOffset[1][i], work->archiveHeader.colorOffset[2][i]);
        }
        work->state = MAESTRO_STREAM_WAIT_DRAW;
        break;
    }
    case MAESTRO_STREAM_WAIT_DRAW: {
        MaestroResourceWork* child = work->resourceTask->workData;
        s32 i;
        if (child->state >= MAESTRO_CUTIN_LOADED) {
            for (i = 0; i < 256; i++) {
                const MaestroStreamCue* cue = &sMaestroStreamCues[i];
                if (cue->dimensions[0] == 0) {
                    break;
                }
                if (work->dimensions[0] == cue->dimensions[0] &&
                    work->dimensions[1] == cue->dimensions[1] &&
                    work->dimensions[2] == cue->dimensions[2] &&
                    work->dimensions[3] == cue->dimensions[3]) {
                    const s32 bank = cue->bank;
                    const s32 cueNumber = cue->cue;
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 1, bank, cueNumber);
                }
            }
            child = work->resourceTask->workData;
            if (child->state == MAESTRO_CUTIN_LOADED) {
                child->state = MAESTRO_CUTIN_PLAYING;
            }
            child = work->resourceTask->workData;
            child->position = work->position;
            work->state = MAESTRO_STREAM_PLAYING;
        }
        break;
    }
    case MAESTRO_STREAM_PLAYING: {
        MaestroResourceWork* child = work->resourceTask->workData;
        child->position = work->position;
        if (work->holdReleased == 0 && work->archiveHeader.stopFrame != 0 &&
            work->frameIndex == work->archiveHeader.stopFrame) {
            work->holdReached = 1;
        } else {
            work->frameIndex++;
            uttmxAdvanceCutInFrame(work->resourceTask);
            if (work->frameIndex >= work->recordCount) {
                return KWLNTASK_STOP;
            }
        }
        break;
    }
    case MAESTRO_STREAM_UNUSED_3:
    case MAESTRO_STREAM_LOADED:
        break;
    }
    return NULL;
}
#pragma pop
#pragma opt_loop_invariants off

/* Destroy callback of the H_CutInPlayer task: releases the loading stream / archive request, the 40 resource textures
 * and the work. */
// FUN_00110E70 MATCHING
void H_Maestro_DestroyCutInPlayerTask(KwlnTask* task)
{
    MaestroStreamWork* work;
    s32 i;
    void** slot;
    work = (MaestroStreamWork*)task->workData;
    if (work->stream != NULL)
    {
        if (work->useCdvd != 0)
        {
            h_campPersonaCreateDispCtlFreeTask(work->stream, work->cdvd);
        }
        else
        {
            h_campPersonaCreateDispCtlFreeTask(work->stream, NULL);
        }
        work->cdvd = NULL;
    }
    else if (work->useCdvd != 0 && work->cdvd != NULL)
    {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }

    for (i = 0; i < 40; i++)
    {
        slot = &work->resources[i];
        if (*slot != NULL)
        {
            RwTextureDestroy(*slot);
            *slot = NULL;
        }
    }

    printf("*** CUTIN RELEASE %s\n", work->path);
    RwFree(work);
}

/* Create a cut-in player for the field cut-in pack cutin/shape/cNN_AXBB.cpk named by the four dimension halves; falls
 * back to c01_1100.cpk when the pack is not in the table. */
// FUN_00110F80
KwlnTask* H_Maestro_CreateCutInPlayerTask(KwlnTask* parent, MaestroStreamDimensions dimensions)
{
    s32 i;
    KwlnTask* task;
    MaestroStreamWork* work;
    char name[256];

    work = (MaestroStreamWork*)RwCalloc(1, sizeof(MaestroStreamWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "H_CutInPlayer", H_Maestro_UpdateCutInPlayerTask, H_Maestro_DestroyCutInPlayerTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    *(MaestroStreamDimensions*)work->dimensions = dimensions;
    sprintf(name, "c%02d_%d%x%02d.cpk", work->dimensions[0], work->dimensions[1], work->dimensions[2], work->dimensions[3]);
    printf("*** REQ CUTIN %s\n", name);
    strcpy(work->basePath, "cutin/shape/");
    work->useCdvd = true;

    for (i = 0; i < 10000; i++)
    {
        if (sCutinPackNames[i][0] == '\0')
        {
            break;
        }
        if (strcmp(name, sCutinPackNames[i]) == 0)
        {
            sprintf(work->path, "cutin/shape/c%02d_%d%x%02d.cpk", work->dimensions[0], work->dimensions[1], work->dimensions[2], work->dimensions[3]);
            return task;
        }
    }

    printf("No hit cutin data\n");
    sprintf(work->path, "cutin/shape/c01_1100.cpk");
    return task;
}

// FUN_00111150
KwlnTask* H_Maestro_CreateBattleCutInPlayerTask(KwlnTask* parent, MaestroStreamDimensions dimensions)
{
    KwlnTask* task;
    MaestroStreamWork* work;

    work = (MaestroStreamWork*)RwCalloc(1, sizeof(MaestroStreamWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "H_CutInPlayer", H_Maestro_UpdateCutInPlayerTask, H_Maestro_DestroyCutInPlayerTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    *(MaestroStreamDimensions*)work->dimensions = dimensions;
    sprintf(work->path, "battle/cutin/c%02d_%d%x%02d.cpk", work->dimensions[0], work->dimensions[1], work->dimensions[2], work->dimensions[3]);
    strcpy(work->basePath, D_005D6B50);
    work->useCdvd = true;
    return task;
}

// FUN_00111260
KwlnTask* H_Maestro_CreateBattleCutInPlayerTaskFromArchive(KwlnTask* parent, MaestroStreamDimensions dimensions, HCdvd* archive)
{
    KwlnTask* task;
    MaestroStreamWork* work;

    work = (MaestroStreamWork*)RwCalloc(1, sizeof(MaestroStreamWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "H_CutInPlayer", H_Maestro_UpdateCutInPlayerTask, H_Maestro_DestroyCutInPlayerTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    *(MaestroStreamDimensions*)work->dimensions = dimensions;
    sprintf(work->path, "battle/cutin/c%02d_%d%x%02d.cpk", work->dimensions[0], work->dimensions[1], work->dimensions[2], work->dimensions[3]);
    strcpy(work->basePath, D_005D6B50);
    work->cdvd = archive;
    work->useCdvd = false;
    return task;
}

/* Create a battle cut-in player over an opened archive with an explicit task priority (also used for its draw child). */
// FUN_00111380
KwlnTask* H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(KwlnTask* parent, u32 priority, MaestroStreamDimensions dimensions, void* archive)
{
    KwlnTask* task;
    MaestroStreamWork* work;

    work = (MaestroStreamWork*)RwCalloc(1, sizeof(MaestroStreamWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent, "H_CutInPlayer", priority, H_Maestro_UpdateCutInPlayerTask, H_Maestro_DestroyCutInPlayerTask, work);
    if (task == NULL)
    {
        return NULL;
    }

    *(MaestroStreamDimensions*)work->dimensions = dimensions;
    sprintf(work->path, "battle/cutin/c%02d_%d%x%02d.cpk", work->dimensions[0], work->dimensions[1], work->dimensions[2], work->dimensions[3]);
    strcpy(work->basePath, D_005D6B50);
    work->createCustomPriorityTask = true;
    work->resourceTaskPriority = priority;
    work->useCdvd = false;
    work->cdvd = (HCdvd*)archive;
    work->useCdvd = false;
    return task;
}


// FUN_001114B0
u32 H_Maestro_IsCutInLoaded(KwlnTask* task)
{
    MaestroStreamWork* work;

    work = (MaestroStreamWork*)task->workData;
    if (work->state == MAESTRO_STREAM_LOADED)
    {
        printf("*** CUTIN READ END %s\n", work->path);
        return true;
    }

    return false;
}

// FUN_00111500
/* Returns the value it stores: retail materializes the 1 in $v0, the return
 * register, rather than reusing the dead argument register $a0. Every void
 * form colours it $a0 (nd2 floor); the result is discarded at the call site. */
s32 H_Maestro_ReleaseCutInHold(KwlnTask* task)
{
    MaestroStreamWork* work;
    s32 value;
    work = (MaestroStreamWork*)task->workData;
    value = 1;
    work->holdReleased = value;
    work->holdReached = 0;
    return value;
}
// FUN_00111520
void H_Maestro_SetCutInHoldFrame(KwlnTask* task, s16 count)
{
    ((MaestroStreamWork*)task->workData)->archiveHeader.stopFrame = count;
}

// FUN_00111530
u32 H_Maestro_StartCutIn(KwlnTask* task)
{
    MaestroStreamWork* work;

    work = (MaestroStreamWork*)task->workData;
    if (work->state == MAESTRO_STREAM_LOADED)
    {
        work->state = MAESTRO_STREAM_START;
        return true;
    }

    return false;
}

// FUN_00111570
void H_Maestro_SetCutInRenderFlags(KwlnTask* task, u32 value)
{
    ((MaestroStreamWork*)task->workData)->renderFlags = value;
}

// FUN_00111580
void H_Maestro_SetCutInPosition(KwlnTask* task, RwV2d position)
{
    MaestroStreamWork* work;

    work = (MaestroStreamWork*)task->workData;
    work->position = position;
}

// FUN_001115B0
void H_Maestro_RequestCutInDrawCancel(KwlnTask* task)
{
    MaestroStreamWork* work;

    work = (MaestroStreamWork*)task->workData;
    if (work->resourceTask != NULL)
    {
        ((MaestroResourceWork*)work->resourceTask->workData)->cancelRequested = true;
    }
}

// FUN_001115E0
void H_Maestro_DrawCutInFrame(KwlnTask* task)
{
    MaestroStreamWork* work;

    work = (MaestroStreamWork*)task->workData;
    if (work->resourceTask != NULL)
    {
        uttmxDrawCutInFrame(work->resourceTask);
    }
}

static f32 sMaestroFarClipScale = 1.01f;

/* Update of the "H_DrawMaestro" task: state machine over the file request, RW stream open, Maestro creation and scene
 * setup; in the draw state steps the animation and draws it with the 2D camera at near plane 50; stops, holds or
 * rewinds at the end. */
// FUN_00111610
void* H_Maestro_UpdateTask(KwlnTask* hmaestroTask)
{
    HMaestro* work;
    RwCamera* camera;

    RwRGBAReal color;
    f32 savedNearPlane;
    RwV2d outputA, outputB, outputC;
    f32 animEnd;
    f32 animCurrent;
    MaestroAnimationRecord* anim;
    u32 finished;

    work = (HMaestro*)hmaestroTask->workData;
    camera = kwlnGetMainCamera();
    savedNearPlane = camera->nearPlane;
    RwCameraEndUpdate(camera);
    RwCameraSetNearClipPlane(camera, 50.0f);
    RwCameraBeginUpdate(camera);
    func_004aa390(0.5f);
    camera = kwlnGetMainCamera();
    func_004aa3d0(sMaestroFarClipScale * camera->nearPlane);
    func_004a9f20(0.0f, 0.0f, 640.0f, 448.0f);
    func_004aa410(kwlnGetMainCamera());

    switch (work->state)
    {
    case HMAESTRO_STATE_INITCDVD:
        if (work->useCdvd != 0)
        {
            work->cdvd = H_Cdvd_Request(work->path, HCDVD_FILENORMAL);
        }
        work->state = HMAESTRO_STATE_INITSTREAM;
        work->deltaTime = 0.0f;
    case HMAESTRO_STATE_INITSTREAM:
        if (work->useCdvd != 0 && H_Cdvd_IsFileLoaded(work->cdvd) == 0)
        {
            break;
        }

        work->rws = RwStreamOpen(2, 1, work->path);
        if (work->rws == NULL)
        {
            printf("STREAM OPEN ERROR MAESTRO \n");
            RwCameraEndUpdate(kwlnGetMainCamera());
            RwCameraSetNearClipPlane(kwlnGetMainCamera(), savedNearPlane);
            RwCameraBeginUpdate(kwlnGetMainCamera());
            return KWLNTASK_STOP;
        }
        if (func_004c1600(work->rws, 0x1B1, 0, 0) == 0)
        {
            printf("FIND CHUMK ERROR MAESTRO \n");
            RwCameraEndUpdate(kwlnGetMainCamera());
            RwCameraSetNearClipPlane(kwlnGetMainCamera(), savedNearPlane);
            RwCameraBeginUpdate(kwlnGetMainCamera());
            return KWLNTASK_STOP;
        }
        work->maestro = func_004b45b0(NULL, work->rws);
        work->state = HMAESTRO_STATE_INITSCENE;
        break;

    case HMAESTRO_STATE_INITSCENE:
        RwStreamClose(work->rws, NULL);
        work->rws = NULL;
        func_004a9d80(&outputA, &outputB, &outputC);
        work->scene = func_004b4d60(work->maestro);
        func_004ae070(work->scene, 1.0f, 1.0f);
        func_004ae0c0(work->scene, 0.0f, 448.0f);
        func_004aef60(work->scene);
        func_004a9bf0();
        work->state = HMAESTRO_STATE_IDLE;
        break;

    case HMAESTRO_STATE_IDLE:
        break;
    case HMAESTRO_STATE_DRAW:
    {
        camera = kwlnGetMainCamera();
        func_004aa3d0(sMaestroFarClipScale * camera->nearPlane);
        func_004aa410(kwlnGetMainCamera());
        anim = _rwSListGetArray(work->maestro->animation);
        animEnd = Rt2dAnimGetFinalKeyFrameListTime(&anim->animation);
        animCurrent = Rt2dAnimGetCurrentTime(&anim->animation);
        finished = false;

        if (work->noDeltaTime != 0)
        {
            func_004b5000(work->maestro, 0.0f);
        }
        else if (work->shouldLoop != 0)
        {
            work->deltaTime += 1.0f;
            func_004b5000(work->maestro, 0.033333335f);
        }
        else
        {
            f32 delta = 0.033333335f;
            if (!(animEnd <= delta + animCurrent)) {
                work->deltaTime += 1.0f;
                func_004b5000(work->maestro, delta);
            } else {
                func_004b5000(work->maestro, 0.0f);
                if (work->holdAtEnd == 0) {
                    finished = true;
                }
            }
        }

        func_004b4c70(work->maestro);
        func_004b3cc0(work->maestro);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, false);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, false);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);
        color.r = 1.0f;
        color.g = 1.0f;
        color.b = 1.0f;
        color.a = work->alphaMult;
        func_004ae110(work->scene, &color);
        func_004aaa60();
        func_004a9bf0();
        func_004aaa60();
        func_004ae060(work->scene);
        func_004b5330(work->maestro);
        func_004aad50();
        func_004aad50();

        if (finished != 0)
        {
            if (work->rewindAtEnd != 0)
            {
                H_Maestro_Rewind(hmaestroTask);
            } else {
                RwCameraEndUpdate(kwlnGetMainCamera());
                RwCameraSetNearClipPlane(kwlnGetMainCamera(), savedNearPlane);
                RwCameraBeginUpdate(kwlnGetMainCamera());
                return KWLNTASK_STOP;
            }
        }
        break;
    }
    }

    RwCameraEndUpdate(kwlnGetMainCamera());
    RwCameraSetNearClipPlane(kwlnGetMainCamera(), savedNearPlane);
    RwCameraBeginUpdate(kwlnGetMainCamera());
    return KWLNTASK_CONTINUE;
}

// FUN_00111c50
void H_Maestro_Rewind(KwlnTask* hmaestroTask)
{
    HMaestro* work;
    MaestroAnimationRecord* anim;

    work = (HMaestro*)hmaestroTask->workData;
    anim = _rwSListGetArray(work->maestro->animation);
    Rt2dAnimGotoKeyFrameListByIndex(&anim->animation, &anim->properties, 0);
    work->state = HMAESTRO_STATE_IDLE;
}
 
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
// FUN_00111CA0
void H_Maestro_SetRewindAtEnd(KwlnTask* task, u32 value)
{
    ((HMaestro*)task->workData)->rewindAtEnd = value;
}

/* The following helpers are the pre-Camp Maestro immediate-mode renderer.  The
 * retail module keeps these entry points in this translation unit (the same
 * allocator/list globals are shared with the stream code above). */




// Same reconstruction pattern as H_Maestro_DrawTexturedRect below: retail inlines the
// state-set calls and per-vertex doubled-alpha color loop rather than
// delegating to Maestro_SetPrimitiveStates/DrawQuad/NearReciprocal.
/* Scoped loop-invariant pragma measured W330: without nd438, with nd434 (obj 808/848). */
// FUN_00111cb0
u32 H_Maestro_IsAnimationFinished(KwlnTask* hmaestroTask)
{
    HMaestro* work;
    MaestroAnimationRecord* anim;
    f32 animEnd;
    f32 animCurrent;

    work = (HMaestro*)hmaestroTask->workData;
    if (work->state == HMAESTRO_STATE_DRAW)
    {
        anim = _rwSListGetArray(work->maestro->animation);
        animEnd = Rt2dAnimGetFinalKeyFrameListTime(&anim->animation);
        animCurrent = Rt2dAnimGetCurrentTime(&anim->animation);

        return !(animEnd > 0.033333335f + animCurrent);
    }

    return true;
}
// FUN_00111d50
void H_Maestro_SetAlphaMult(KwlnTask* hmaestroTask, f32 alphaMult)
{
    ((HMaestro*)hmaestroTask->workData)->alphaMult = alphaMult;
}
// FUN_00111d60
void H_Maestro_DestroyTask(KwlnTask* hmaestroTask)
{
    HMaestro* work;

    work = (HMaestro*)hmaestroTask->workData;

    if (work->cdvd != NULL)
    {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }

    if (work->maestro != NULL)
    {
        Rt2dMaestroDestroy(work->maestro);
        work->maestro = NULL;
    }

    RwFree(work);
}
/* Create a "H_DrawMaestro" task playing the Maestro animation file `path` at the given priority. */
// FUN_00111dd0
KwlnTask* H_Maestro_CreateTask(KwlnTask* parent, u32 priority, const char* path)
{
    KwlnTask* task;
    HMaestro* work;

    work = RwCalloc(1, sizeof(HMaestro), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }

    task = kwlnTaskCreate(parent,
                          "H_DrawMaestro",
                          priority,
                          H_Maestro_UpdateTask,
                          H_Maestro_DestroyTask,
                          work);
    if (task == NULL)
    {
        return NULL;
    }

    strcpy(work->path, path);
    work->noDeltaTime = false;
    work->shouldLoop = false;
    work->alphaMult = 1.0f;
    work->useCdvd = false;

    return task;
}
// FUN_00111ec0
u32 H_Maestro_FinishedInit(KwlnTask* hmaestroTask)
{
    return ((HMaestro*)hmaestroTask->workData)->state > HMAESTRO_STATE_INITSCENE;
}
// FUN_00111ee0
void H_Maestro_RequestDraw(KwlnTask* hmaestroTask)
{
    ((HMaestro*)hmaestroTask->workData)->state = HMAESTRO_STATE_DRAW;
}
// FUN_00111f00
void H_Maestro_SetShouldLoop(KwlnTask* hmaestroTask, u32 shouldLoop)
{
    ((HMaestro*)hmaestroTask->workData)->shouldLoop = shouldLoop;
}
#pragma opt_loop_invariants off
/* ------------------------------------------------------------------------- */
/* Pre-Camp sprite/effect task slice (retail 0x117440-0x119F10). */












// FUN_00111F10
void H_Maestro_SetNoDeltaTime(KwlnTask* task, u32 noDeltaTime)
{
    ((HMaestro*)task->workData)->noDeltaTime = noDeltaTime;
}
#pragma opt_loop_invariants reset
// FUN_00111f20
void H_Maestro_SetHoldAtEnd(KwlnTask* hmaestroTask, u32 value)
{
    ((HMaestro*)hmaestroTask->workData)->holdAtEnd = value;
}
// FUN_00111F30
u32 campD8IsSpritePackLoaded(s16* state)
{
    return *state == CAMPD8_PACK_LOADED;
}
/* Boot: request camp/font/i_font01a.spr, i_font02a.spr and i_font02b.spr, load them as sprite packs and spin until
 * all three are loaded. */
// FUN_00111F50
void H_Maestro_LoadCampFontSprites(void)
{
    HCdvd* requests[3];

    requests[0] = H_Cdvd_Request("camp/font/i_font01a.spr", HCDVD_FILENORMAL);
    requests[1] = H_Cdvd_Request("camp/font/i_font02a.spr", HCDVD_FILENORMAL);
    requests[2] = H_Cdvd_Request("camp/font/i_font02b.spr", HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(requests[0]);
    H_Cdvd_ReadSync(requests[1]);
    H_Cdvd_ReadSync(requests[2]);

    gCampFontSpritePacks[0] = campD8LoadSpritePack("camp/font/i_font01a.spr");
    gCampFontSpritePacks[1] = campD8LoadSpritePack("camp/font/i_font02a.spr");
    gCampFontSpritePacks[2] = campD8LoadSpritePack("camp/font/i_font02b.spr");
    for (;;)
    {
        campD8UpdateSpritePacks();
        if (((MaestroBlobNode*)gCampFontSpritePacks[0])->state == CAMPD8_PACK_LOADED &&
            ((MaestroBlobNode*)gCampFontSpritePacks[1])->state == CAMPD8_PACK_LOADED &&
            ((MaestroBlobNode*)gCampFontSpritePacks[2])->state == CAMPD8_PACK_LOADED)
        {
            break;
        }
    }

    H_Cdvd_Destroy(requests[0]);
    H_Cdvd_Destroy(requests[1]);
    H_Cdvd_Destroy(requests[2]);
}
// FUN_001120a0
void* H_Maestro_GetCampFontSpritePack(s32 font)
{
    return gCampFontSpritePacks[font];
}
extern MaestroBlobNode* gCampD8SpritePackList;

// FUN_001120C0
void campD8UpdateSpritePacks(void)
{
    MaestroBlobNode* node;

    node = gCampD8SpritePackList;
    for (;;)
    {
        if (node == NULL)
        {
            break;
        }
        campD8UpdateSpritePack(node);
        node = node->next;
    }
}
// FUN_00112110
void campD8UpdateSpritePack(MaestroBlobNode* node)
{
    RwRaster** slot;
    RwRaster* raster;

    switch (node->state)
    {
        case CAMPD8_PACK_REQUEST:
            node->cdvd = H_Cdvd_Request(node->path, HCDVD_FILENORMAL);
            node->state = CAMPD8_PACK_READ_HEADER;
            break;

        case CAMPD8_PACK_READ_HEADER:
            if (node->cdvd != NULL)
            {
                if (H_Cdvd_IsFileLoaded(node->cdvd) != 1)
                {
                    break;
                }
                node->source = (u8*)node->cdvd->fileMemory;
            }
            memcpy(&node->header, node->source, sizeof(node->header));
            node->sourceOffset += sizeof(node->header);
            node->state = CAMPD8_PACK_CREATE_RASTER;
            node->resourceIndex = 0;
            if (node->header.resourceCount == 0)
            {
                node->state = CAMPD8_PACK_LOAD_OUTPUTS;
                break;
            }

        case CAMPD8_PACK_CREATE_RASTER:
        {
            do
            {
                MaestroBlobEntry entry;

                memcpy(&entry, node->source + node->sourceOffset, sizeof(entry));
                node->sourceOffset += sizeof(entry);
                raster = uttmxCreateRasterFromTmx((const TmxHeader*)(node->source + entry.offset));
                /* The slot address is formed as a value here, which gives retail's base-first
                 * addu (docs/matching-levers.md E.5). */
                slot = &node->resources[node->resourceIndex];
                *slot = raster;
                node->resourceIndex++;
            } while (node->header.resourceCount != node->resourceIndex);
            node->state = CAMPD8_PACK_LOAD_OUTPUTS;
            goto loadOutputs; /* shared exit: case 2 fallthrough reorders case 3 (nd 214). */
        }

        case CAMPD8_PACK_NEXT_RASTER:
            node->resourceIndex++;
            if (node->header.resourceCount == node->resourceIndex)
            {
                node->state = CAMPD8_PACK_LOAD_OUTPUTS;
            }
            else
            {
                node->state = CAMPD8_PACK_CREATE_RASTER;
            }
            break;

        case CAMPD8_PACK_LOAD_OUTPUTS:
        loadOutputs:
        {
            s32 i;

            node->output = RwCalloc(node->header.outputCount, sizeof(MaestroOutputRecord), 0x40000);
            for (i = 0; i < (s32)node->header.outputCount; i++)
            {
                MaestroBlobEntry entry;

                memcpy(&entry, node->source + node->sourceOffset, sizeof(entry));
                node->sourceOffset += sizeof(entry);
                memcpy(&node->output[i], node->source + entry.offset,
                       sizeof(MaestroOutputRecord));
            }
            if (node->cdvd != NULL)
            {
                H_Cdvd_Destroy(node->cdvd);
            }
            node->cdvd = NULL;
            node->outputCount = (s16)node->header.outputCount;
            node->state = CAMPD8_PACK_LOADED;
            break;
        }

        case CAMPD8_PACK_LOADED:
            break;
    }
}

/* Queue a sprite pack (.spr file) for loading and return its node. */
// FUN_00112370
void* campD8LoadSpritePack(const char* path)
{
    MaestroBlobNode* node;
    MaestroBlobNode* tail;
    MaestroBlobNode* next;

    node = (MaestroBlobNode*)RwCalloc(1, sizeof(MaestroBlobNode), 0x40000);
    node->state = CAMPD8_PACK_REQUEST;
    strcpy(node->path, path);
    tail = gCampD8SpritePackList;
    if (tail == NULL)
    {
        gCampD8SpritePackList = node;
    }
    else
    {
        for (;;)
        {
            next = tail->next;
            if (next == NULL)
            {
                tail->next = node;
                node->prev = tail;
                break;
            }
            tail = next;
        }
    }
    return node;
}
/* Queue a sprite pack that is already in memory and return its node. */
// FUN_00112420
void* campD8LoadSpritePackFromMemory(void* source)
{
    MaestroBlobNode* node;
    MaestroBlobNode* tail;
    MaestroBlobNode* next;

    node = (MaestroBlobNode*)RwCalloc(1, sizeof(MaestroBlobNode), 0x40000);
    node->state = CAMPD8_PACK_READ_HEADER;
    node->source = (u8*)source;
    tail = gCampD8SpritePackList;
    if (tail == NULL)
    {
        gCampD8SpritePackList = node;
    }
    else
    {
        for (;;)
        {
            next = tail->next;
            if (next == NULL)
            {
                tail->next = node;
                node->prev = tail;
                break;
            }
            tail = next;
        }
    }
    return node;
}
/* Free a sprite pack: unlink it, destroy its rasters, file request and output records. */
// FUN_001124B0
void campD8FreeSpritePack(void* node)
{
    MaestroBlobNode* spritePack = (MaestroBlobNode*)node;
    s32 i;

    if (spritePack->prev == NULL)
    {
        if (spritePack->next == NULL)
        {
            gCampD8SpritePackList = NULL;
        }
        else
        {
            gCampD8SpritePackList = spritePack->next;
            gCampD8SpritePackList->prev = NULL;
            spritePack->next->prev = NULL;
        }
    }
    else
    {
        spritePack->prev->next = spritePack->next;
        if (spritePack->next != NULL)
        {
            spritePack->next->prev = spritePack->prev;
        }
    }
    i = 0;
    while (i < 32)
    {
        if (((MaestroBlobNode*)node)->resources[i] != NULL)
        {
            func_004cde90(((MaestroBlobNode*)node)->resources[i]);
            ((MaestroBlobNode*)node)->resources[i] = NULL;
        }
        i++;
    }
    if (spritePack->cdvd != NULL)
    {
        H_Cdvd_Destroy(spritePack->cdvd);
        spritePack->cdvd = NULL;
    }
    if (spritePack->output != NULL)
    {
        RwFree(spritePack->output);
        spritePack->output = NULL;
    }
    RwFree(node);
}
// FUN_001125D0
void campD8DrawLiveSprites(void)
{
    MaestroRenderNode* node;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 1);
    RwRenderStateSet(12, 1);
    RwRenderStateSet(11, 6);
    RwRenderStateSet(10, 5);

    node = gMaestroRenderList;
    for (;;)
    {
        if (node == NULL)
        {
            break;
        }
        campD8SetSprite(node, true);
        node = node->next;
    }
}
// FUN_001126B0
f32 campD8GetSpriteWidth(MaestroRenderNode* sprite)
{
    u32 value;

    value = sprite->blob->output[sprite->outputIndex].right - sprite->blob->output[sprite->outputIndex].left;
    if (sprite->blob->output[sprite->outputIndex].overrideX != 0)
    {
        value = sprite->blob->output[sprite->outputIndex].overrideX;
    }
    if (sprite->xScale != 0)
    {
        value = (value * sprite->xScale) >> 12;
    }
    return (f32)value;
}

// FUN_00112740
f32 campD8GetSpriteHeight(MaestroRenderNode* sprite)
{
    u32 value;

    value = sprite->blob->output[sprite->outputIndex].bottom - sprite->blob->output[sprite->outputIndex].top;
    if (sprite->blob->output[sprite->outputIndex].overrideY != 0)
    {
        value = sprite->blob->output[sprite->outputIndex].overrideY;
    }
    if (sprite->yScale != 0)
    {
        value = (value * sprite->yScale) >> 12;
    }
    return (f32)value;
}

/* measured: campD8SetSprite needs opt_loop_invariants on (the vertex-fill and polynomial constants are formed once ahead of their loops, as retail) and opt_lifetimes on (the three index loops get their own registers as retail); 0 edits MATCH with both on. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Draw (or set up for drawing) one sprite node: apply the render states when asked, build the quad from the pack's
 * output record (size, pivot, scale, rotation by angle), set UVs, colour and alpha loss / cutoff, flips, extra width
 * / height and submit it with RwIm2D. */
// FUN_001127D0
void campD8SetSprite(MaestroRenderNode* node, u32 setStates)
{
    RwIm2DVertex vertices[4];
    RwV3d source[4];
    RwV3d transformed[4];
    RwV2d uv[4];
    RwV2d points[4];
    RwV2d swap0;
    RwV2d swap1;
    RwV2d swap2;
    RwV2d swap3;
    f32 recipZ;
    f32 angle;
    f32 x;
    f32 x2;
    f32 polynomial;
    f32 quadraticProduct;
    f32 correction;
    f32 oneMinusCosine;
    f32 sine;
    f32 cubic;
    f32 extent;
    s32 width;
    s32 height;
    s32 index;
    s32 resourceIndex;
    s32 wrapped;
    u32 value;
    u32 packed;
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
    RwMatrix* matrix;
    RwMatrix* rotation;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    if (setStates != 0)
    {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, 2);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 2);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, 6);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, 5);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, 4);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
    }
    resourceIndex = node->blob->output[node->outputIndex].resourceIndex;
    if (node->blob->resources[resourceIndex] != NULL)
    {
        width = node->blob->resources[resourceIndex]->width;
        height = node->blob->resources[resourceIndex]->height;
        uv[0].x = (f32)node->blob->output[node->outputIndex].left;
        uv[0].x /= (f32)width;
        uv[0].y = (f32)node->blob->output[node->outputIndex].top;
        uv[0].y /= (f32)height;
        uv[3].x = (f32)(node->blob->output[node->outputIndex].right - 1);
        uv[3].x /= (f32)width;
        uv[3].y = (f32)(node->blob->output[node->outputIndex].bottom - 1);
        uv[3].y /= (f32)height;
        uv[1].x = uv[3].x;
        uv[2].x = uv[0].x;
        uv[1].y = uv[0].y;
        uv[2].y = uv[3].y;
    }
    if (setStates != 0)
    {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_NORMAL);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_GEQUAL_DEPTH_GREATER);
                if (node->blob->output[node->outputIndex].renderStateFlags & 1)
        {
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_ADD);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_NEVER_FB_ONLY);
        }
                if (node->blob->output[node->outputIndex].renderStateFlags & 2)
        {
            RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x42);
            RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_NEVER_FB_ONLY);
        }
    }
        if (node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_FLIP_V)
    {
        swap0 = uv[0];
        uv[0] = uv[2];
        uv[2] = swap0;
        swap2 = uv[1];
        uv[1] = uv[3];
        uv[3] = swap2;
    }
    if (node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_FLIP_U)
    {
        swap1 = uv[0];
        uv[0] = uv[1];
        uv[1] = swap1;
        swap3 = uv[2];
        uv[2] = uv[3];
        uv[3] = swap3;
    }
    source[0].x = (f32)-node->pivotX;
    source[0].y = (f32)-node->pivotY;
        value = node->blob->output[node->outputIndex].right - node->blob->output[node->outputIndex].left;
    if (node->blob->output[node->outputIndex].overrideX != 0)
    {
        value = node->blob->output[node->outputIndex].overrideX;
    }
    if (node->xScale != 0)
    {
        value = (value * node->xScale) >> 12;
    }
    extent = (f32)value;
    source[3].x = extent - (f32)node->pivotX;
        value = node->blob->output[node->outputIndex].bottom - node->blob->output[node->outputIndex].top;
    if (node->blob->output[node->outputIndex].overrideY != 0)
    {
        value = node->blob->output[node->outputIndex].overrideY;
    }
    if (node->yScale != 0)
    {
        value = (value * node->yScale) >> 12;
    }
    extent = (f32)value;
    source[3].y = extent - (f32)node->pivotY;
    source[1].x = source[3].x;
    source[1].y = source[0].y;
    source[2].x = source[0].x;
    source[2].y = source[3].y;
    angle = node->angle;
    if (angle != 0.0f)
    {
        do
        {
            wrapped = 0;
            if (!kwlnDegreesWithinHalfTurn(angle))
            {
                angle -= 360.0f;
                wrapped = 1;
            }
            else if (angle < -180.0f)
            {
                angle += 360.0f;
                wrapped = 1;
            }
        } while (wrapped != 0);
        x = (3.1415927f * angle) / 180.0f;
        x2 = x * x;
        matrix = RwMatrixCreate();
        polynomial = (-1.1359648e-11f) * x2 + 2.0875723e-09f;
        polynomial = x2 * polynomial + (-2.7557314e-07f);
        polynomial = x2 * polynomial + 2.4801588e-05f;
        polynomial = x2 * polynomial + (-0.0013888889f);
        polynomial = x2 * polynomial + 0.041666668f;
        quadraticProduct = x2 * polynomial;
        correction = 0.5f * x2 - x2 * quadraticProduct;
        oneMinusCosine = 1.0f - (1.0f - correction);
        polynomial = 1.589691e-10f * x2 + (-2.505076e-08f);
        polynomial = x2 * polynomial + 2.7557314e-06f;
        polynomial = x2 * polynomial + (-0.0001984127f);
        polynomial = x2 * polynomial + 0.008333334f;
        polynomial = x2 * polynomial + (-0.16666667f);
        cubic = x2 * x;
        sine = x + cubic * polynomial;
        rotation = RwMatrixRotateOneMinusCosineSine(matrix, &sRotationAxisZ, oneMinusCosine, sine, rwCOMBINEREPLACE);
        RwV3dTransformPoints(transformed, source, 4, rotation);
        RwMatrixDestroy(rotation);
        for (index = 0; index < 4; index++)
        {
            source[index] = transformed[index];
        }
    }
    for (index = 0; index < 4; index++)
    {
                points[index].x = node->x + ((f32)node->pivotX + source[index].x) + (f32)node->blob->output[node->outputIndex].x;
        points[index].y = node->y + ((f32)node->pivotY + source[index].y) + (f32)node->blob->output[node->outputIndex].y;
    }
    for (index = 0; index < 4; index++)
    {
        vertices[index].u.els.scrVertex.z = RwIm2DGetNearScreenZ() - node->depth;
        vertices[index].u.els.recipZ = recipZ;
        vertices[index].u.els.u = uv[index].x;
        vertices[index].u.els.v = uv[index].y;
        if (index == 2)
        {
                        packed = node->blob->output[node->outputIndex].colors[3];
            red = (packed & 0xff000000) >> 24;
            green = (packed & 0xff0000) >> 16;
            blue = (packed & 0xff00) >> 8;
            alpha = packed & 0xff;
        }
        else if (index == 3)
        {
                        packed = node->blob->output[node->outputIndex].colors[2];
            red = (packed & 0xff000000) >> 24;
            green = (packed & 0xff0000) >> 16;
            blue = (packed & 0xff00) >> 8;
            alpha = packed & 0xff;
        }
        else
        {
                        packed = node->blob->output[node->outputIndex].colors[index];
            red = (packed & 0xff000000) >> 24;
            green = (packed & 0xff0000) >> 16;
            blue = (packed & 0xff00) >> 8;
            alpha = packed & 0xff;
        }
        red = red * node->red / 255;
        green = green * node->green / 255;
        blue = blue * node->blue / 255;
        if (!(node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_UNTEXTURED))
        {
            if (red > 128)
            {
                red = 255;
            }
            else
            {
                red = red * 255 / 128;
            }
            if (green > 128)
            {
                green = 255;
            }
            else
            {
                green = green * 255 / 128;
            }
            if (blue > 128)
            {
                blue = 255;
            }
            else
            {
                blue = blue * 255 / 128;
            }
            if (alpha > 128)
            {
                alpha = 255;
            }
            else
            {
                alpha = alpha * 255 / 128;
            }
        }
        {
            s32 fadedAlpha = alpha;
            fadedAlpha *= 255 - node->alphaLoss;
            alpha = fadedAlpha / 255;
        }
        if (node->alphaCutoff < alpha)
        {
            alpha -= node->alphaCutoff;
        }
        else
        {
            alpha = 0;
        }
        vertices[index].u.els.color.r = (f32)red;
        vertices[index].u.els.color.g = (f32)green;
        vertices[index].u.els.color.b = (f32)blue;
        vertices[index].u.els.color.a = (f32)alpha;
        vertices[index].u.els.scrVertex.x = points[index].x;
        vertices[index].u.els.scrVertex.y = points[index].y;
    }
        if (!(node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_UNTEXTURED))
    {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, node->blob->resources[resourceIndex]);
    }
    else
    {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
        if (node->blob->output[node->outputIndex].topExtension != 0)
    {
        vertices[0].u.els.scrVertex.x = points[0].x;
        vertices[0].u.els.scrVertex.y = points[0].y - (f32)node->blob->output[node->outputIndex].topExtension;
        vertices[1].u.els.scrVertex.x = points[1].x;
        vertices[1].u.els.scrVertex.y = points[1].y - (f32)node->blob->output[node->outputIndex].topExtension;
        vertices[2].u.els.scrVertex.x = points[0].x;
        vertices[2].u.els.scrVertex.y = points[0].y;
        vertices[3].u.els.scrVertex.x = points[1].x;
        vertices[3].u.els.scrVertex.y = points[1].y;
        vertices[0].u.els.u = uv[0].x;
        vertices[0].u.els.v = uv[0].y;
        vertices[1].u.els.u = uv[1].x;
        vertices[1].u.els.v = uv[1].y;
        vertices[2].u.els.u = uv[0].x;
        vertices[2].u.els.v = uv[0].y;
        vertices[3].u.els.u = uv[1].x;
        vertices[3].u.els.v = uv[1].y;
        if (!(node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_UNTEXTURED))
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, node->blob->resources[resourceIndex]);
        }
        else
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
        return;
    }
    if (node->blob->output[node->outputIndex].bottomExtension != 0)
    {
        vertices[0].u.els.scrVertex.x = points[2].x;
        vertices[0].u.els.scrVertex.y = points[2].y;
        vertices[1].u.els.scrVertex.x = points[3].x;
        vertices[1].u.els.scrVertex.y = points[3].y;
        vertices[2].u.els.scrVertex.x = points[2].x;
        vertices[2].u.els.scrVertex.y = points[2].y + (f32)node->blob->output[node->outputIndex].bottomExtension;
        vertices[3].u.els.scrVertex.x = points[3].x;
        vertices[3].u.els.scrVertex.y = points[3].y + (f32)node->blob->output[node->outputIndex].bottomExtension;
        vertices[0].u.els.u = uv[2].x;
        vertices[0].u.els.v = uv[2].y;
        vertices[1].u.els.u = uv[3].x;
        vertices[1].u.els.v = uv[3].y;
        vertices[2].u.els.u = uv[2].x;
        vertices[2].u.els.v = uv[2].y;
        vertices[3].u.els.u = uv[3].x;
        vertices[3].u.els.v = uv[3].y;
        if (!(node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_UNTEXTURED))
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, node->blob->resources[resourceIndex]);
        }
        else
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
        return;
    }
    if (node->blob->output[node->outputIndex].leftExtension != 0)
    {
        vertices[0].u.els.scrVertex.x = (f32)((s32)points[0].x - node->blob->output[node->outputIndex].leftExtension);
        vertices[0].u.els.scrVertex.y = points[0].y;
        vertices[1].u.els.scrVertex.x = points[0].x;
        vertices[1].u.els.scrVertex.y = points[0].y;
        vertices[2].u.els.scrVertex.x = (f32)((s32)points[2].x - node->blob->output[node->outputIndex].leftExtension);
        vertices[2].u.els.scrVertex.y = points[2].y;
        vertices[3].u.els.scrVertex.x = points[2].x;
        vertices[3].u.els.scrVertex.y = points[2].y;
        vertices[0].u.els.u = uv[0].x;
        vertices[0].u.els.v = uv[0].y;
        vertices[1].u.els.u = uv[0].x;
        vertices[1].u.els.v = uv[0].y;
        vertices[2].u.els.u = uv[2].x;
        vertices[2].u.els.v = uv[2].y;
        vertices[3].u.els.u = uv[2].x;
        vertices[3].u.els.v = uv[2].y;
        if (!(node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_UNTEXTURED))
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, node->blob->resources[resourceIndex]);
        }
        else
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
        return;
    }
    if (node->blob->output[node->outputIndex].rightExtension != 0)
    {
        vertices[0].u.els.scrVertex.x = points[1].x;
        vertices[0].u.els.scrVertex.y = points[1].y;
        vertices[1].u.els.scrVertex.x = (f32)((s32)points[1].x + node->blob->output[node->outputIndex].rightExtension);
        vertices[1].u.els.scrVertex.y = points[1].y;
        vertices[2].u.els.scrVertex.x = points[3].x;
        vertices[2].u.els.scrVertex.y = points[3].y;
        vertices[3].u.els.scrVertex.x = (f32)((s32)points[3].x + node->blob->output[node->outputIndex].rightExtension);
        vertices[3].u.els.scrVertex.y = points[3].y;
        vertices[0].u.els.u = uv[1].x;
        vertices[0].u.els.v = uv[1].y;
        vertices[1].u.els.u = uv[1].x;
        vertices[1].u.els.v = uv[1].y;
        vertices[2].u.els.u = uv[3].x;
        vertices[2].u.els.v = uv[3].y;
        vertices[3].u.els.u = uv[3].x;
        vertices[3].u.els.v = uv[3].y;
        if (!(node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_UNTEXTURED))
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, node->blob->resources[resourceIndex]);
        }
        else
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
        return;
    }
    if (node->extraHeight != 0)
    {
        vertices[0].u.els.scrVertex.x = points[2].x;
        vertices[0].u.els.scrVertex.y = points[2].y;
        vertices[1].u.els.scrVertex.x = points[3].x;
        vertices[1].u.els.scrVertex.y = points[3].y;
        vertices[2].u.els.scrVertex.x = points[2].x;
        vertices[2].u.els.scrVertex.y = points[2].y + (f32)node->extraHeight;
        vertices[3].u.els.scrVertex.x = points[3].x;
        vertices[3].u.els.scrVertex.y = points[3].y + (f32)node->extraHeight;
        vertices[0].u.els.u = uv[2].x;
        vertices[0].u.els.v = uv[2].y;
        vertices[1].u.els.u = uv[3].x;
        vertices[1].u.els.v = uv[3].y;
        vertices[2].u.els.u = uv[2].x;
        vertices[2].u.els.v = uv[2].y;
        vertices[3].u.els.u = uv[3].x;
        vertices[3].u.els.v = uv[3].y;
        if (!(node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_UNTEXTURED))
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, node->blob->resources[resourceIndex]);
        }
        else
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
        return;
    }
    if (node->extraWidth != 0)
    {
        vertices[0].u.els.scrVertex.x = points[1].x;
        vertices[0].u.els.scrVertex.y = points[1].y;
        vertices[1].u.els.scrVertex.x = (f32)((s32)points[1].x + node->extraWidth);
        vertices[1].u.els.scrVertex.y = points[1].y;
        vertices[2].u.els.scrVertex.x = points[3].x;
        vertices[2].u.els.scrVertex.y = points[3].y;
        vertices[3].u.els.scrVertex.x = (f32)((s32)points[3].x + node->extraWidth);
        vertices[3].u.els.scrVertex.y = points[3].y;
        vertices[0].u.els.u = uv[1].x;
        vertices[0].u.els.v = uv[1].y;
        vertices[1].u.els.u = uv[1].x;
        vertices[1].u.els.v = uv[1].y;
        vertices[2].u.els.u = uv[3].x;
        vertices[2].u.els.v = uv[3].y;
        vertices[3].u.els.u = uv[3].x;
        vertices[3].u.els.v = uv[3].y;
        if (!(node->blob->output[node->outputIndex].flags & MAESTRO_OUTPUT_UNTEXTURED))
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, node->blob->resources[resourceIndex]);
        }
        else
        {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
    }
}
#pragma pop
#pragma opt_loop_invariants on
/* W419 mask-then-shift color extraction probe for both 00113A30/00113D80 worsened nd434,obj808 to nd549,obj816; reverted. */
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */

/* Draw a solid RGBA rectangle with immediate-mode 2D. */
// Provisional name: the verb / noun is the lane's reading of the body and the task callers (Draw a solid RGBA rectangle with immediate-mode 2D)
// FUN_00113A30
void H_Maestro_DrawFilledRect(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height)
{
    RwIm2DVertex vertices[4];
    f32 corners[4][2];
    f32 farX;
    f32 farY;
    f32 recipZ;
    f32 z;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 i;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;

    r = ((color & 0xff000000) >> 24) & 0xff;
    g = ((color & 0x00ff0000) >> 16) & 0xff;
    b = ((color & 0x0000ff00) >> 8) & 0xff;
    a = color & 0xff;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 1);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(2, 4);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_NORMAL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_GEQUAL_DEPTH_GREATER);

    corners[0][0] = x;
    corners[0][1] = y;
    farX = x + (f32)width;
    corners[3][0] = farX;
    farY = y + (f32)height;
    corners[3][1] = farY;
    corners[1][0] = farX;
    corners[1][1] = y;
    corners[2][0] = x;
    corners[2][1] = farY;
    i = 0;
    z = RwIm2DGetNearScreenZ() - depth;

    for (; i < 4; i++)
    {
        RwIm2DVertex* v = &vertices[i];
        v->u.els.scrVertex.z = z;
        v->u.els.recipZ = recipZ;
        v->u.els.color.r = (f32)r;
        v->u.els.color.g = (f32)g;
        v->u.els.color.b = (f32)b;
        v->u.els.color.a = (f32)a;
        v->u.els.scrVertex.x = corners[i][0];
        v->u.els.scrVertex.y = corners[i][1];
    }

    RwRenderStateSet(1, 0);

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}

#pragma opt_loop_invariants off

// Same reconstruction pattern as H_Maestro_DrawTexturedRect below.
/* Scoped loop-invariant pragma measured W330: without nd438, with nd434 (obj 808/848). */
#pragma opt_loop_invariants on
/* W420 mixed int/float parameter order: nd434,obj808/window848 (rate 0.537129) -> nd424,obj808/window848 (rate 0.524752); retained. */
// FUN_00113D80
void H_Maestro_DrawFilledRectAdditive(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height)
{
    RwIm2DVertex vertices[4];
    f32 corners[4][2];
    f32 farX;
    f32 farY;
    f32 recipZ;
    f32 z;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 i;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;

    r = ((color & 0xff000000) >> 24) & 0xff;
    g = ((color & 0x00ff0000) >> 16) & 0xff;
    b = ((color & 0x0000ff00) >> 8) & 0xff;
    a = color & 0xff;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 1);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(2, 4);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_ADD);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_NEVER_FB_ONLY);

    corners[0][0] = x;
    corners[0][1] = y;
    farX = x + (f32)width;
    corners[3][0] = farX;
    farY = y + (f32)height;
    corners[3][1] = farY;
    corners[1][0] = farX;
    corners[1][1] = y;
    corners[2][0] = x;
    corners[2][1] = farY;
    i = 0;
    z = RwIm2DGetNearScreenZ() - depth;

    for (; i < 4; i++)
    {
        RwIm2DVertex* v = &vertices[i];
        v->u.els.scrVertex.z = z;
        v->u.els.recipZ = recipZ;
        v->u.els.color.r = (f32)r;
        v->u.els.color.g = (f32)g;
        v->u.els.color.b = (f32)b;
        v->u.els.color.a = (f32)a;
        v->u.els.scrVertex.x = corners[i][0];
        v->u.els.scrVertex.y = corners[i][1];
    }

    RwRenderStateSet(1, 0);

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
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
/* Draw a texture on a rectangle, modulated by an RGBA colour. */
// Provisional name: the verb / noun is the lane's reading of the body and the task callers (Draw a texture on a rectangle, modulated by an RGBA colour)
// FUN_001140D0
void H_Maestro_DrawTexturedRect(f32 depth,
                   u32 color,
                   f32 x,
                   f32 y,
                   s32 width,
                   s32 height,
                   const RwTexture* texture)
{
    RwIm2DVertex vertices[4];
    f32 corners[4][2];
    f32 farX;
    f32 farY;
    f32 recipZ;
    f32 z;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 i;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;

    r = ((color & 0xff000000) >> 24) & 0xff;
    g = ((color & 0x00ff0000) >> 16) & 0xff;
    b = ((color & 0x0000ff00) >> 8) & 0xff;
    a = color & 0xff;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(2, 4);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_NORMAL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_GEQUAL_DEPTH_GREATER);

    corners[0][0] = x;
    corners[0][1] = y;
    farX = x + (f32)width;
    corners[3][0] = farX;
    farY = y + (f32)height;
    corners[3][1] = farY;
    corners[1][0] = farX;
    corners[1][1] = y;
    corners[2][0] = x;
    corners[2][1] = farY;
    i = 0;
    z = RwIm2DGetNearScreenZ() - depth;

    for (; i < 4; i++)
    {
        RwIm2DVertex* v = &vertices[i];
        v->u.els.scrVertex.z = z;
        v->u.els.recipZ = recipZ;
        v->u.els.color.r = (f32)r;
        v->u.els.color.g = (f32)g;
        v->u.els.color.b = (f32)b;
        v->u.els.color.a = (f32)a;
        v->u.els.scrVertex.x = corners[i][0];
        v->u.els.scrVertex.y = corners[i][1];
    }

    vertices[0].u.els.u = 0.0f;
    vertices[0].u.els.v = 0.0f;
    vertices[1].u.els.u = 1.0f;
    vertices[1].u.els.v = 0.0f;
    vertices[2].u.els.u = 0.0f;
    vertices[2].u.els.v = 1.0f;
    vertices[3].u.els.u = 1.0f;
    vertices[3].u.els.v = 1.0f;

    RwRenderStateSet(1, texture->raster);

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
#pragma opt_loop_invariants off

/* measured: H_Maestro_DrawWideTexturedBand edit instructions 9 -> 0 with opt_propagation off and opt_pulloutconstants off on top of opt_loop_invariants on
   (the near plane is read through its own pointer, the 1.0f for the reciprocal depth stays after the camera call). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Draw a texture as a 640-pixel-wide band split in two halves, with a second alpha at the left edge. */
// Provisional name: the verb / noun is the lane's reading of the body and the task callers (Draw a texture as a 640-pixel-wide band split in two halves, with a ...)
// FUN_00114450
void H_Maestro_DrawWideTexturedBand(f32 depth,
                   u32 color,
                   u32 colorAlpha,
                   f32 x,
                   f32 y,
                   s32 ignoredWidth,
                   s32 height,
                   const RwTexture* texture)
{
    RwIm2DVertex vertices[8];
    RwV2d corners[8];
    f32 farX;
    f32 farY;
    f32 recipZ;
    f32 z;
    f32 farRightX;
    f32* nearZ;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    u8 a2;
    s32 i;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;

    r = ((color & 0xff000000) >> 24) & 0xff;
    g = ((color & 0x00ff0000) >> 16) & 0xff;
    b = ((color & 0x0000ff00) >> 8) & 0xff;
    a = color & 0xff;
    a2 = colorAlpha & 0xff;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(2, 4);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_NORMAL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_GEQUAL_DEPTH_GREATER);

    corners[0].x = x;
    corners[0].y = y;
    farX = x + 320.0f;
    corners[3].x = farX;
    farY = y + (f32)height;
    corners[3].y = farY;
    corners[1].x = farX;
    corners[1].y = y;
    corners[2].x = x;
    corners[2].y = farY;
    corners[4].x = farX;
    corners[4].y = y;
    farRightX = farX + 320.0f;
    corners[7].x = farRightX;
    corners[7].y = farY;
    corners[5].x = farRightX;
    corners[5].y = y;
    corners[6].x = farX;
    corners[6].y = farY;

    i = 0;
    nearZ = &rwGlobals.device.zBufferNear;
    z = *nearZ - depth;
    for (; i < 4; i++) {
        RwIm2DVertex* vertex = &vertices[i];
        const RwV2d* corner;
        vertex->u.els.scrVertex.z = z;
        vertex->u.els.recipZ = recipZ;
        vertex->u.els.color.r = (f32)r;
        vertex->u.els.color.g = (f32)g;
        vertex->u.els.color.b = (f32)b;
        vertex->u.els.color.a = (f32)a;
        corner = &corners[i];
        vertex->u.els.scrVertex.x = corner->x;
        vertex->u.els.scrVertex.y = corner->y;

        vertex[4].u.els.scrVertex.z = z;
        vertex[4].u.els.recipZ = recipZ;
        vertex[4].u.els.color.r = (f32)r;
        vertex[4].u.els.color.g = (f32)g;
        vertex[4].u.els.color.b = (f32)b;
        vertex[4].u.els.color.a = (f32)a;
        vertex[4].u.els.scrVertex.x = corner[4].x;
        vertex[4].u.els.scrVertex.y = corner[4].y;
    }

    vertices[0].u.els.color.r = (f32)r;
    vertices[0].u.els.color.g = (f32)g;
    vertices[0].u.els.color.b = (f32)b;
    vertices[0].u.els.color.a = (f32)a2;
    vertices[2].u.els.color.r = (f32)r;
    vertices[2].u.els.color.g = (f32)g;
    vertices[2].u.els.color.b = (f32)b;
    vertices[2].u.els.color.a = (f32)a2;

    vertices[0].u.els.u = 0.0f;
    vertices[0].u.els.v = 0.0f;
    vertices[1].u.els.u = 0.5f;
    vertices[1].u.els.v = 0.0f;
    vertices[2].u.els.u = 0.0f;
    vertices[2].u.els.v = 1.0f;
    vertices[3].u.els.u = 0.5f;
    vertices[3].u.els.v = 1.0f;
    vertices[4].u.els.u = 0.5f;
    vertices[4].u.els.v = 0.0f;
    vertices[5].u.els.u = 1.0f;
    vertices[5].u.els.v = 0.0f;
    vertices[6].u.els.u = 0.5f;
    vertices[6].u.els.v = 1.0f;
    vertices[7].u.els.u = 1.0f;
    vertices[7].u.els.v = 1.0f;

    RwRenderStateSet(1, texture->raster);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, &vertices[4], 4);
}
#pragma pop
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
/* Draw a textured rectangle whose texture raster is read through a pointer. */
// Provisional name: the verb / noun is the lane's reading of the body and the task callers (Draw a textured rectangle whose texture raster is read through a ...)
// FUN_00114AF0
void H_Maestro_DrawTexturedRectWithRaster(f32 depth,
                   u32 color,
                   f32 x,
                   f32 y,
                   s32 width,
                   s32 height,
                   const u32* textureState)
{
    RwIm2DVertex vertices[4];
    f32 corners[4][2];
    f32 farX;
    f32 farY;
    f32 recipZ;
    f32 z;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 i;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;

    r = ((color & 0xff000000) >> 24) & 0xff;
    g = ((color & 0x00ff0000) >> 16) & 0xff;
    b = ((color & 0x0000ff00) >> 8) & 0xff;
    a = color & 0xff;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(2, 4);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_ADD);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_NEVER_FB_ONLY);

    corners[0][0] = x;
    corners[0][1] = y;
    farX = x + (f32)width;
    corners[3][0] = farX;
    farY = y + (f32)height;
    corners[3][1] = farY;
    corners[1][0] = farX;
    corners[1][1] = y;
    corners[2][0] = x;
    corners[2][1] = farY;
    i = 0;
    z = RwIm2DGetNearScreenZ() - depth;

    for (; i < 4; i++)
    {
        RwIm2DVertex* v = &vertices[i];
        v->u.els.scrVertex.z = z;
        v->u.els.recipZ = recipZ;
        v->u.els.color.r = (f32)r;
        v->u.els.color.g = (f32)g;
        v->u.els.color.b = (f32)b;
        v->u.els.color.a = (f32)a;
        v->u.els.scrVertex.x = corners[i][0];
        v->u.els.scrVertex.y = corners[i][1];
    }

    vertices[0].u.els.u = 0.0f;
    vertices[0].u.els.v = 0.0f;
    vertices[1].u.els.u = 1.0f;
    vertices[1].u.els.v = 0.0f;
    vertices[2].u.els.u = 0.0f;
    vertices[2].u.els.v = 1.0f;
    vertices[3].u.els.u = 1.0f;
    vertices[3].u.els.v = 1.0f;

    RwRenderStateSet(1, *textureState);

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
#pragma opt_loop_invariants off

#pragma push
/* measured: H_Maestro_DrawTexturedRectOriented nd 589 -> 0; keep vertex loop invariants outside the color loop. */
#pragma opt_loop_invariants on
/* Draw a rectangle of a texture with one of four UV orientations (the arcana card and link portrait draws). */
// Provisional name: the verb / noun is the lane's reading of the body and the task callers (Draw a rectangle of a texture with one of four UV orientations (the ...)
// FUN_00114E70
void H_Maestro_DrawTexturedRectOriented(s32 orientation,
                   f32 depth,
                   u32 color,
                   f32 x,
                   f32 y,
                   f32 textureX,
                   f32 textureY,
                   s32 width,
                   s32 height,
                   const RwTexture* texture)
{
    RwIm2DVertex vertices[4];
    RwV2d corners[4];
    RwV2d uv[4];
    RwV2d leftTopVertical;
    RwV2d leftTopHorizontal;
    RwV2d rightTop;
    RwV2d leftBottom;
    f32 farX;
    f32 farY;
    f32 recipZ;
    f32 z;
    RwCamera* camera;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 i;
    s32 uvIndex;
    RwRaster* raster;
    s32 rasterWidth;
    s32 rasterHeight;
    f32 uMin, uMax, vMin, vMax;

    camera = kwlnGetMainCamera();
    recipZ = 1.0f / camera->nearPlane;

    r = ((color & 0xff000000) >> 24) & 0xff;
    g = ((color & 0x00ff0000) >> 16) & 0xff;
    b = ((color & 0x0000ff00) >> 8) & 0xff;
    a = color & 0xff;

    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(2, 4);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_NORMAL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_GEQUAL_DEPTH_GREATER);

    corners[0].x = x;
    corners[0].y = y;
    farX = x + (f32)width;
    corners[3].x = farX;
    farY = y + (f32)height;
    corners[3].y = farY;
    corners[1].x = farX;
    corners[1].y = y;
    corners[2].x = x;
    corners[2].y = farY;
    i = 0;
    z = RwIm2DGetNearScreenZ() - depth;

    for (; i < 4; i++)
    {
        RwIm2DVertex* v = &vertices[i];
        v->u.els.scrVertex.z = z;
        v->u.els.recipZ = recipZ;
        v->u.els.color.r = (f32)r;
        v->u.els.color.g = (f32)g;
        v->u.els.color.b = (f32)b;
        v->u.els.color.a = (f32)a;
        v->u.els.scrVertex.x = corners[i].x;
        v->u.els.scrVertex.y = corners[i].y;
    }

    raster = texture->raster;
    rasterWidth = raster->width;
    rasterHeight = raster->height;
    uMin = textureX / (f32)rasterWidth;
    uv[0].x = uMin;
    vMin = textureY / (f32)rasterHeight;
    uv[0].y = vMin;
    uMax = (textureX + (f32)width) / (f32)rasterWidth;
    uv[3].x = uMax;
    vMax = (textureY + (f32)height) / (f32)rasterHeight;
    uv[3].y = vMax;
    uv[1].x = uMax;
    uv[2].x = uMin;
    uv[1].y = vMin;
    uv[2].y = vMax;

    if (orientation == 2) {
        leftTopVertical = uv[0];
        uv[0] = uv[2];
        uv[2] = leftTopVertical;
        rightTop = uv[1];
        uv[1] = uv[3];
        uv[3] = rightTop;
    }
    if (orientation == 1) {
        leftTopHorizontal = uv[0];
        uv[0] = uv[1];
        uv[1] = leftTopHorizontal;
        leftBottom = uv[2];
        uv[2] = uv[3];
        uv[3] = leftBottom;
    }

    for (uvIndex = 0; uvIndex < 4; uvIndex++) {
        const RwV2d* uvCorner = &uv[uvIndex];
        RwIm2DVertex* vertex = &vertices[uvIndex];
        vertex->u.els.u = uvCorner->x;
        vertex->u.els.v = uvCorner->y;
    }

    RwRenderStateSet(1, raster);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
#pragma pop
#pragma opt_loop_invariants off

#pragma push
/* measured: H_Maestro_DrawGradientQuad nd 782 -> 0; lift the depth and color preparation out of the quad loop. */
#pragma opt_loop_invariants on
/* Draw a solid-colour quad from four corner points with a per-corner alpha. */
// Provisional name: the verb / noun is the lane's reading of the body and the task callers (Draw a solid-colour quad from four corner points with a per-corner ...)
// FUN_00115350
void H_Maestro_DrawGradientQuad(f32 depth,
                   u32 color,
                   RwV2d point0,
                   RwV2d point1,
                   RwV2d point2,
                   RwV2d point3,
                   s32 alpha0,
                   s32 alpha1,
                   s32 alpha2,
                   s32 alpha3)
{
    RwIm2DVertex vertices[4];
    RwV2d points[4];
    f32 recipZ;
    u8 r;
    u8 g;
    u8 b;
    s32 i;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    r = ((color & 0xff000000) >> 24) & 0xff;
    g = ((color & 0x00ff0000) >> 16) & 0xff;
    b = ((color & 0x0000ff00) >> 8) & 0xff;
    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 1);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(0xa, 5);
    RwRenderStateSet(2, 4);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)GS_ALPHA_BLEND_NORMAL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)GS_TEST_ALPHA_GEQUAL_DEPTH_GREATER);

    points[0].x = point0.x;
    points[0].y = point0.y;
    points[1].x = point1.x;
    points[1].y = point1.y;
    points[2].x = point2.x;
    points[2].y = point2.y;
    points[3].x = point3.x;
    points[3].y = point3.y;

    i = 0;
    for (; i < 4; i++) {
        RwIm2DVertex* vertex = &vertices[i];
        vertex->u.els.scrVertex.z = RwIm2DGetNearScreenZ() - depth;
        vertex->u.els.recipZ = recipZ;
        switch (i) {
        case 0:
            vertex->u.els.color.r = (f32)r;
            vertex->u.els.color.g = (f32)g;
            vertex->u.els.color.b = (f32)b;
            vertex->u.els.color.a = (f32)alpha0;
            break;
        case 1:
            vertex->u.els.color.r = (f32)r;
            vertex->u.els.color.g = (f32)g;
            vertex->u.els.color.b = (f32)b;
            vertex->u.els.color.a = (f32)alpha1;
            break;
        case 2:
            vertex->u.els.color.r = (f32)r;
            vertex->u.els.color.g = (f32)g;
            vertex->u.els.color.b = (f32)b;
            vertex->u.els.color.a = (f32)alpha2;
            break;
        case 3:
            vertex->u.els.color.r = (f32)r;
            vertex->u.els.color.g = (f32)g;
            vertex->u.els.color.b = (f32)b;
            vertex->u.els.color.a = (f32)alpha3;
            break;
        }
        vertices[i].u.els.scrVertex.x = points[i].x;
        vertices[i].u.els.scrVertex.y = points[i].y;
    }
    RwRenderStateSet(1, NULL);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}
#pragma pop
#pragma opt_loop_invariants reset
/* Allocate a sprite node for output record `outputIndex` of a sprite pack and append it to the render list (or after
 * `prev`). */
// FUN_001158B0
MaestroRenderNode* campD8MakeSprite(MaestroRenderNode* prev, MaestroBlobNode* blob, s32 outputIndex)
{
    MaestroRenderNode* node;
    MaestroRenderNode* tail;

    node = RwCalloc(1, sizeof(MaestroRenderNode), 0x40000);
    node->red = 0xff;
    node->green = 0xff;
    node->blue = 0xff;
    node->blob = blob;
    node->outputIndex = outputIndex;
    if (prev == NULL) {
        if (gMaestroRenderList == NULL) {
            gMaestroRenderList = node;
            node->unused4 = NULL;
        } else {
            tail = gMaestroRenderList;
            while (1) {
                if (tail->next == NULL) {
                    tail->next = node;
                    node->unused4 = tail;
                    break;
                }
                tail = tail->next;
            }
        }
    } else {
        prev->next = node;
        node->unused4 = prev;
    }
    return node;
}
static inline void maestroSpriteFree(MaestroRenderNode* node)
{
    MaestroRenderNode* prev;

    prev = node->unused4;
    if (prev == NULL) {
        gMaestroRenderList = node->next;
        if (gMaestroRenderList != NULL) {
            gMaestroRenderList->unused4 = NULL;
        }
    } else {
        prev->next = node->next;
        if (node->next != NULL) {
            node->next->unused4 = prev;
        }
    }
    RwFree(node);
}

// FUN_00115980
void campD8SubmitSprite(MaestroRenderNode* node)
{
    maestroSpriteFree(node);
}
// FUN_001159F0
void campD8DrawSprite(void* unused, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y, u8 alphaCutoff, f32 depth)
{
    MaestroRenderNode* node;

    node = campD8MakeSprite(NULL, blob, outputIndex);
    node->depth = depth;
    node->x = x;
    node->y = y;
    node->alphaCutoff = alphaCutoff;
    campD8SetSprite(node, 1);
    maestroSpriteFree(node);
}
// FUN_00115AD0
void campD8DrawSpriteFaded(void* unused, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y,
                   u8 alphaCutoff, u8 alphaLoss, f32 depth)
{
    MaestroRenderNode* node;

    node = campD8MakeSprite(NULL, blob, outputIndex);
    node->depth = depth;
    node->x = x;
    node->y = y;
    node->alphaCutoff = alphaCutoff;
    node->alphaLoss = alphaLoss;
    campD8SetSprite(node, 1);
    maestroSpriteFree(node);
}

// FUN_00115BC0
void campD8DrawSpriteTinted(void* unused, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y,
                   u8 alphaCutoff, u8 red, u8 green, u8 blue, f32 depth)
{
    MaestroRenderNode* node;

    node = campD8MakeSprite(NULL, blob, outputIndex);
    node->depth = depth;
    node->x = x;
    node->y = y;
    node->alphaCutoff = alphaCutoff;
    node->red = red;
    node->green = green;
    node->blue = blue;
    campD8SetSprite(node, 1);
    maestroSpriteFree(node);
}

// FUN_00115CD0
void campD8DrawSpriteTintedKeepStates(u32 unused, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y,
                   u8 alphaCutoff, u8 red, u8 green, u8 blue, f32 depth)
{
    MaestroRenderNode* node;

    node = campD8MakeSprite(NULL, blob, outputIndex);
    node->depth = depth;
    node->x = x;
    node->y = y;
    node->alphaCutoff = alphaCutoff;
    node->red = red;
    node->green = green;
    node->blue = blue;
    campD8SetSprite(node, 0);
    maestroSpriteFree(node);
}

/* The first argument is overwritten with the new sprite node, as retail does: the parameter copy then has the
 * lowest virtual register, so $s0..$s5 hold green, red, alpha, scale, node and blue (measured: nd 16 -> 0). */
// FUN_00115DE0
void campD8DrawSpriteTintedScaled(MaestroRenderNode* node, MaestroBlobNode* blob, s32 outputIndex, f32 x, f32 y,
                   u16 scale, u8 alphaCutoff, u8 red, u8 green, u8 blue, f32 depth)
{
    node = campD8MakeSprite(NULL, blob, outputIndex);
    node->depth = depth;
    node->x = x;
    node->y = y;
    node->alphaCutoff = alphaCutoff;
    node->red = red;
    node->green = green;
    node->blue = blue;
    node->xScale = scale;
    node->yScale = scale;
    campD8SetSprite(node, 1);
    maestroSpriteFree(node);
}

enum {
    MAESTRO_SCENE_END_DELAY = 1,
    MAESTRO_SCENE_PLAY_FRAMES,
    MAESTRO_SCENE_END_FRAMES
};

/* Retail stores a separate prefix for this scene loader at 0x005d6cb8. */
static const char sMaestroScenePathPrefix[] = "battle/cutin/";

#pragma push
/* measured: H_Maestro_UpdatePerEfect0DrawTask nd 989 -> 0; preserve the file-memory destination across archive extraction. */
#pragma opt_propagation off
// FUN_00115F00
void* H_Maestro_UpdatePerEfect0DrawTask(KwlnTask* task)
{
    MaestroSceneWork* work;
    char path[256];
    u32 effectSize;
    MaestroStreamDimensions dimensions;
    s32 i;
    void* data;
    void** file;

    work = task->workData;
    kwlnGetMainCamera();
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);

    switch (work->state) {
    case MAESTRO_SCENE_REQUEST:
        if (datGetScenarioMode() != 0 && work->param == PC_SHINJIRO_OR_METIS) {
            sprintf(path, "battle/cutin/AGS_per_efc0_%02X_00.bin", work->param);
        } else if (datGetScenarioMode() != 0 && work->param == 1) {
            sprintf(path, "battle/cutin/per_efc0_03_00.bin");
        } else {
            sprintf(path, "battle/cutin/per_efc0_%02X_00.bin", work->param);
        }
        work->file = H_Cdvd_Request(path, 1);
        work->state = MAESTRO_SCENE_WAIT_FILE;
        break;
    case MAESTRO_SCENE_WAIT_FILE:
        if (H_Cdvd_IsFileLoaded(work->file) != 0) {
            for (i = 0; i < 3; i++) {
                file = &work->archive[i].fileMemory;
                data = H_Cdvd_ArchiveGetFile(work->file, i, &work->archive[i].fileSize);
                *file = data;
                H_Cdvd_CacheAddArchiveEntries(sMaestroScenePathPrefix, data);
            }
            dimensions.values[0] = 0x28;
            dimensions.values[1] = 3;
            /* The unsupported-ID path in retail reaches 00116384 without
             * writing the last two halves of the stack record. */
            switch (work->param) {
            case 1:
                if (datGetScenarioMode() != 0) {
                    dimensions.values[2] = 10;
                    dimensions.values[3] = 2;
                } else {
                    dimensions.values[2] = 10;
                    dimensions.values[3] = 0;
                }
                break;
            case PC_YUKARI:
                dimensions.values[2] = 10;
                dimensions.values[3] = 1;
                break;
            case PC_AIGIS:
                dimensions.values[2] = 10;
                dimensions.values[3] = 2;
                break;
            case PC_MITSURU:
                dimensions.values[2] = 10;
                dimensions.values[3] = 3;
                break;
            case PC_JUNPEI:
                dimensions.values[2] = 10;
                dimensions.values[3] = 4;
                break;
            case PC_FUUKA:
                dimensions.values[2] = 10;
                dimensions.values[3] = 9;
                break;
            case PC_AKIHIKO:
                dimensions.values[2] = 10;
                dimensions.values[3] = 5;
                break;
            case PC_KEN:
                dimensions.values[2] = 10;
                dimensions.values[3] = 6;
                break;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != 0) {
                    dimensions.values[2] = 11;
                    dimensions.values[3] = 4;
                } else {
                    dimensions.values[2] = 10;
                    dimensions.values[3] = 7;
                }
                break;
            case PC_KOROMARU:
                dimensions.values[2] = 10;
                dimensions.values[3] = 8;
                break;
            case MAESTRO_SCENE_VOICE_TAKAYA:
                dimensions.values[2] = 11;
                dimensions.values[3] = 0;
                break;
            case MAESTRO_SCENE_VOICE_JIN:
                dimensions.values[2] = 11;
                dimensions.values[3] = 1;
                break;
            case MAESTRO_SCENE_VOICE_CHIDORI:
                dimensions.values[2] = 11;
                dimensions.values[3] = 2;
                break;
            case MAESTRO_SCENE_VOICE_ELIZABETH:
                dimensions.values[2] = 11;
                dimensions.values[3] = 3;
                break;
            case MAESTRO_SCENE_VOICE_METIS:
                dimensions.values[2] = 11;
                dimensions.values[3] = 5;
                break;
            case MAESTRO_SCENE_VOICE_BOSS_1B0:
                dimensions.values[2] = 11;
                dimensions.values[3] = 6;
                break;
            }
            work->streams[2] = H_Maestro_CreateBattleCutInPlayerTaskFromArchive(task, dimensions, &work->archive[2]);
            dimensions.values[0] = 0x28;
            dimensions.values[1] = 3;
            dimensions.values[2] = 11;
            dimensions.values[3] = 9;
            work->streams[1] = H_Maestro_CreateBattleCutInPlayerTaskFromArchive(task, dimensions, &work->archive[1]);
            H_Maestro_SetCutInRenderFlags(work->streams[1], 1);
            dimensions.values[0] = 0x28;
            dimensions.values[1] = 3;
            dimensions.values[2] = 11;
            dimensions.values[3] = 8;
            work->streams[0] = H_Maestro_CreateBattleCutInPlayerTaskFromArchive(task, dimensions, &work->archive[0]);
            H_Maestro_SetCutInRenderFlags(work->streams[0], 1);
            work->tail[0] = mdlEffectCreateFromResource(H_Cdvd_ArchiveGetFile(work->file, MAESTRO_SCENE_FILE_EPL_1, &effectSize));
            work->tail[1] = mdlEffectCreateFromResource(H_Cdvd_ArchiveGetFile(work->file, MAESTRO_SCENE_FILE_EPL_2, &effectSize));
            work->state = MAESTRO_SCENE_WAIT_LOAD;
        }
        break;
    case MAESTRO_SCENE_WAIT_LOAD:
        if (H_Maestro_IsCutInLoaded(work->streams[0]) != 0 &&
            H_Maestro_IsCutInLoaded(work->streams[1]) != 0 &&
            H_Maestro_IsCutInLoaded(work->streams[2]) != 0) {
            work->state = MAESTRO_SCENE_READY;
        }
        break;
    case MAESTRO_SCENE_READY:
        break;
    case MAESTRO_SCENE_START:
        H_Maestro_StartCutIn(work->streams[0]);
        H_Maestro_StartCutIn(work->streams[1]);
        H_Maestro_StartCutIn(work->streams[2]);
        work->state = MAESTRO_SCENE_PLAY;
        break;
    case MAESTRO_SCENE_PLAY:
        if (work->streams[2] != NULL) {
            work->slot[MAESTRO_SCENE_PLAY_FRAMES]++;
            if (kwlnTaskGetState(work->streams[2]) == KWLNTASK_STATE_DESTROY) {
                work->streams[2] = NULL;
            }
        }
        if (work->ending != 0) {
            s32 frame = ++work->slot[MAESTRO_SCENE_END_FRAMES];
            if (frame != 15 && frame > 15 && frame >= work->slot[MAESTRO_SCENE_END_DELAY] + 15) {
                return KWLNTASK_STOP;
            }
        }
        if (work->requestEnd != 0) {
            work->requestEnd = 0;
            work->ending = 1;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}

#pragma pop
#pragma opt_loop_invariants off
/* Destroy callback of the H_PerEfect0Draw task: remove the archive cache entries, destroy the request and the two
 * effect handles, free the work. */
// FUN_001165C0
void H_Maestro_DestroyPerEfect0DrawTask(KwlnTask* task)
{
    MaestroSceneWork* work;
    s32 i;
    void** slot;

    work = (MaestroSceneWork*)task->workData;
    if (work->archive[0].fileMemory != NULL)
    {
        H_Cdvd_CacheRemove(work->archive[0].fileMemory);
    }
    if (work->archive[1].fileMemory != NULL)
    {
        H_Cdvd_CacheRemove(work->archive[1].fileMemory);
    }
    if (work->archive[2].fileMemory != NULL)
    {
        H_Cdvd_CacheRemove(work->archive[2].fileMemory);
    }
    if (work->file != NULL)
    {
        H_Cdvd_Destroy(work->file);
        work->file = NULL;
    }
    for (i = 0; i < 2; i++)
    {
        slot = &work->tail[i];
        if (*slot != NULL)
        {
            mdlEffectDestroy(*slot);
            *slot = NULL;
        }
    }
    RwFree(work);
}

// FUN_001166A0
void* H_Maestro_CreatePerEfect0DrawTask(KwlnTask* parent, u32 param, u32 personaId)
{
    MaestroSceneWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(MaestroSceneWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = (KwlnTask*)kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "H_PerEfect0Draw",
                                   H_Maestro_UpdatePerEfect0DrawTask, H_Maestro_DestroyPerEfect0DrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->param = param;
    work->param2 = personaId;
    return task;
}

// FUN_00116760
u32 H_Maestro_IsPerEfect0Ready(KwlnTask* task)
{
    return ((MaestroSceneWork*)task->workData)->state == MAESTRO_SCENE_READY;
}

// FUN_00116780
void H_Maestro_StartPerEfect0(KwlnTask* task)
{
    ((MaestroSceneWork*)task->workData)->state = MAESTRO_SCENE_START;
}

// FUN_001167A0
void H_Maestro_RequestEndPerEfect0(KwlnTask* task)
{
    ((MaestroSceneWork*)task->workData)->requestEnd = 1;
}

// Provisional name: the verb / noun is the lane's reading of the body and the task callers (Frame number (0x33 for stage 0, otherwise the stored slot) the ...)
// FUN_001167C0
u32 H_Maestro_GetPerEfect0EndFrame(KwlnTask* task, u32 index)
{
    MaestroSceneWork* work;

    work = task->workData;
    if (index == 0)
    {
        return 0x33;
    }
    return work->slot[index];
}

KwlnTask* H_Maestro_CreateMarkSprDrawTask(KwlnTask* parent, void* blob);

#pragma push
/* measured: H_Maestro_UpdatePerEfect1DrawTask nd 466 -> 0; retain the archive entry address across the file lookup. */
#pragma opt_propagation off
/* Update of the H_PerEfect1Draw task: load per_efc1_NN.bin, start a cut-in player and the overlay sprite pack, hold
 * at frame 50, play out when the end is requested. */
// FUN_001167F0
void* H_Maestro_UpdatePerEfect1DrawTask(KwlnTask* task)
{
    MaestroPartWork* work;
    char path[256];
    u32 blobSize;
    MaestroStreamDimensions dimensions;
    s32 i;
    void* data;
    void** file;

    work = task->workData;
    kwlnGetMainCamera();
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);

    switch (work->state)
    {
    case MAESTRO_SCENE_REQUEST:
        switch (work->param)
        {
        case PC_YUKARI: sprintf(path, "battle/cutin/per_efc1_00.bin"); break;
        case PC_AIGIS: sprintf(path, "battle/cutin/per_efc1_01.bin"); break;
        case PC_MITSURU: sprintf(path, "battle/cutin/per_efc1_02.bin"); break;
        case PC_JUNPEI: sprintf(path, "battle/cutin/per_efc1_03.bin"); break;
        case PC_AKIHIKO: sprintf(path, "battle/cutin/per_efc1_04.bin"); break;
        case PC_KEN: sprintf(path, "battle/cutin/per_efc1_05.bin"); break;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() != 0) {
                sprintf(path, "battle/cutin/per_efc1_08.bin");
            } else {
                sprintf(path, "battle/cutin/per_efc1_06.bin");
            }
            break;
        case PC_KOROMARU: sprintf(path, "battle/cutin/per_efc1_07.bin"); break;
        default: sprintf(path, "battle/cutin/per_efc1_00.bin"); break;
        }
        work->files[0] = H_Cdvd_Request(path, 1);
        work->state = MAESTRO_SCENE_WAIT_FILE;
        break;
    case MAESTRO_SCENE_WAIT_FILE:
        if (H_Cdvd_IsFileLoaded(work->files[0]) != 0) {
            for (i = 0; i < 2; i++) {
                file = &work->archive[i].fileMemory;
                data = H_Cdvd_ArchiveGetFile(work->files[0], i, &work->archive[i].fileSize);
                *file = data;
                H_Cdvd_CacheAddArchiveEntries("battle/cutin/", data);
            }
            dimensions.values[0] = 0x29;
            dimensions.values[1] = 4;
            dimensions.values[2] = 10;
            switch (work->param) {
            case PC_YUKARI: dimensions.values[3] = 0; break;
            case PC_AIGIS: dimensions.values[3] = 1; break;
            case PC_MITSURU: dimensions.values[3] = 2; break;
            case PC_JUNPEI: dimensions.values[3] = 3; break;
            case PC_AKIHIKO: dimensions.values[3] = 4; break;
            case PC_KEN: dimensions.values[3] = 5; break;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != 0) {
                    dimensions.values[3] = 8;
                } else {
                    dimensions.values[3] = 6;
                }
                break;
            case PC_KOROMARU: dimensions.values[3] = 7; break;
            default: dimensions.values[3] = 0; break;
            }
            work->streamTask = H_Maestro_CreateBattleCutInPlayerTaskFromArchive(task, dimensions, work->archive);
            work->overlay = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->files[0], 1, &blobSize));
            work->state = MAESTRO_SCENE_WAIT_LOAD;
        }
        break;
    case MAESTRO_SCENE_WAIT_LOAD:
        if (H_Maestro_IsCutInLoaded(work->streamTask) != 0 && campD8IsSpritePackLoaded(&work->overlay->state) != 0) {
            H_Maestro_SetCutInHoldFrame(work->streamTask, 50);
            work->state = MAESTRO_SCENE_READY;
        }
        break;
    case MAESTRO_SCENE_READY:
        break;
    case MAESTRO_SCENE_START:
        H_Maestro_StartCutIn(work->streamTask);
        work->subTask = H_Maestro_CreateMarkSprDrawTask(task, work->overlay);
        work->state = MAESTRO_SCENE_PLAY;
        break;
    case MAESTRO_SCENE_PLAY:
        if (work->frame >= 50) {
            if (work->endRequested != 0) {
                work->frame++;
                H_Maestro_ReleaseCutInHold(work->streamTask);
            }
        } else {
            work->frame++;
        }
        if (kwlnTaskGetState(work->streamTask) == KWLNTASK_STATE_DESTROY) {
            return KWLNTASK_STOP;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

/* Destroy callback of the H_PerEfect1Draw task: free the overlay pack, the archive cache entries, the requests and
 * the textures. */
// FUN_00116CF0
void H_Maestro_DestroyPerEfect1DrawTask(KwlnTask* task)
{
    MaestroPartWork* work;
    void** slot;
    HCdvd** request;

    work = (MaestroPartWork*)task->workData;
    campD8FreeSpritePack(work->overlay);
    {
        s32 i;

        for (i = 0; i < 2; i++)
        {
            slot = &work->archive[i].fileMemory;
            if (*slot != NULL)
            {
                H_Cdvd_CacheRemove(*slot);
                *slot = NULL;
            }
        }
    }
    {
        s32 i;

        for (i = 0; i < 3; i++)
        {
            request = &work->files[i];
            if (*request != NULL)
            {
                H_Cdvd_Destroy(*request);
                *request = NULL;
            }
        }
    }
    {
        s32 i;

        for (i = 0; i < 2; i++)
        {
            slot = &work->rasters[i];
            if (*slot != NULL)
            {
                RwTextureDestroy(*slot);
                *slot = NULL;
            }
        }
    }
    RwFree(work);
}

// FUN_00116E20
void* H_Maestro_CreatePerEfect1DrawTask(KwlnTask* parent, u32 param)
{
    MaestroPartWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(MaestroPartWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = (KwlnTask*)kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "H_PerEfect1Draw",
                                   H_Maestro_UpdatePerEfect1DrawTask, H_Maestro_DestroyPerEfect1DrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->param = param;
    return task;
}

// FUN_00116ED0
u32 H_Maestro_IsPerEfect1Ready(KwlnTask* task)
{
    return ((MaestroPartWork*)task->workData)->state == MAESTRO_SCENE_READY;
}





/* Scoped loop-invariant pragma measured W330: without nd4402, with nd4399 (obj 6732/7296). */
// FUN_00116EF0
void H_Maestro_StartPerEfect1(KwlnTask* task)
{
    ((MaestroPartWork*)task->workData)->state = MAESTRO_SCENE_START;
}
// Provisional name: the verb / noun is the lane's reading of the body and the task callers (Constant frame number (0x3f) the PerEfect1 end packet waits for)
// FUN_00116F10


u32 H_Maestro_GetPerEfect1EndFrame(void)



{

  return 0x3f;

}

// FUN_00116F20
u32 H_Maestro_GetPerEfect1Frame(KwlnTask* task)
{
    return ((MaestroPartWork*)task->workData)->frame;
}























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

// Provisional name: the verb / noun is the lane's reading of the body and the task callers (True once the PerEfect1 frame counter is past 0x31)
// FUN_00116F30
u32 H_Maestro_IsPerEfect1PlayDone(KwlnTask* task)
{
    return 0x31 < ((MaestroPartWork*)task->workData)->frame;
}

/* W318 measured: opt_loop_invariants on changes cdd0 nd1487->1332; object2032/window2336. */
// FUN_00116F50
void H_Maestro_RequestEndPerEfect1(KwlnTask* task)
{
    MaestroPartWork* work;

    work = task->workData;
    work->endRequested = 1;
    H_Maestro_RequestEndMarkSprDraw(work->subTask);
}

/* Update of the H_sMarkSprDraw task: slide the mark sprite in from the right, swing it, hold, fade it out when the
 * end is requested. */
// FUN_00116F80
void* H_Maestro_UpdateMarkSprDrawTask(KwlnTask* task)
{
    MaestroBlobTaskWork* work;
    CampPair start;
    CampPair end;
    CampPair hold;
    s32 angle;

    work = task->workData;
    switch (work->state) {
    case 0:
        start.x = 666.0f;
        start.y = 120.0f;
        end.x = 187.0f;
        end.y = 120.0f;
        h_permixefcStartTransition(&work->transition, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, end, 0, 0, 100.0f, 4, 8);
        work->state = 1;
        break;
    case 1:
        if (h_permixefcStepTransition(&work->transition) != 0) {
            MaestroRenderNode* node;
            GsTransition* transition = &work->transition;
            printf(" endPos.x = %f : nowPos.x = %f \n", transition->endPos.x, transition->position.valueF[0]);
            if (transition->end == transition->elapsed) {
                work->frame = 0;
                work->state = 2;
            }
            node = campD8MakeSprite(NULL, work->blob, 0);
            node->depth = 100.0f;
            node->x = transition->position.valueF[0];
            node->y = transition->position.valueF[1];
            node->pivotX = 16;
            node->pivotY = 96;
            node->angle = (f32)(((4 - (transition->end - transition->elapsed)) * 25) / 4 - 5);
            node->alphaCutoff = 0;
            campD8SetSprite(node, 1);
            campD8SubmitSprite(node);
        }
        break;
    case MAESTRO_BLOB_SETTLE_ANGLE:
        if (h_permixefcStepTransition(&work->transition) != 0) {
            MaestroRenderNode* node;
            GsTransition* transition = &work->transition;
            node = campD8MakeSprite(NULL, work->blob, 0);
            work->frame++;
            if (work->frame < 3) {
                s32 swingAngle = 30 - (work->frame * 30) / 2;
                angle = swingAngle - 10;
            } else if (work->frame < 6) {
                angle = ((work->frame - 3) * 10) / 2 - 10;
            } else {
                angle = 0;
                work->state = 3;
                work->frame = 0;
            }
            node->angle = (f32)angle;
            node->depth = 100.0f;
            node->x = transition->position.valueF[0];
            node->y = transition->position.valueF[1];
            node->pivotX = 16;
            node->pivotY = 96;
            node->alphaCutoff = 0;
            campD8SetSprite(node, 1);
            campD8SubmitSprite(node);
        }
        break;
    case MAESTRO_BLOB_HOLD:
        if (h_permixefcStepTransition(&work->transition) != 0) {
            MaestroRenderNode* node;
            GsTransition* transition = &work->transition;
            node = campD8MakeSprite(NULL, work->blob, 0);
            node->depth = 100.0f;
            node->x = transition->position.valueF[0];
            node->y = transition->position.valueF[1];
            node->pivotX = 16;
            node->pivotY = 96;
            node->alphaCutoff = 0;
            campD8SetSprite(node, 1);
            campD8SubmitSprite(node);
        }
        if (work->endRequested != 0) {
            hold.x = 187.0f;
            hold.y = 120.0f;
            h_permixefcStartTransition(&work->transition, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, hold, hold, 0, 0, 100.0f, 0, 10);
            work->state = 4;
        }
        break;
    case MAESTRO_BLOB_FADE_OUT:
        if (h_permixefcStepTransition(&work->transition) != 0) {
            MaestroRenderNode* node;
            GsTransition* transition = &work->transition;
            if (work->transition.end == work->transition.elapsed) {
                work->frame = 0;
                return KWLNTASK_STOP;
            }
            node = campD8MakeSprite(NULL, work->blob, 0);
            node->depth = 100.0f;
            node->x = transition->position.valueF[0];
            node->y = transition->position.valueF[1];
            node->pivotX = 16;
            node->pivotY = 96;
            node->alphaCutoff = transition->fade;
            campD8SetSprite(node, 1);
            campD8SubmitSprite(node);
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00117440
void H_Maestro_DestroyMarkSprDrawTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_00117470
void H_Maestro_RequestEndMarkSprDraw(KwlnTask* task)
{
    ((MaestroBlobTaskWork*)task->workData)->endRequested = 1;
}

// FUN_00117490
KwlnTask* H_Maestro_CreateMarkSprDrawTask(KwlnTask* parent, void* blob)
{
    MaestroBlobTaskWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(MaestroBlobTaskWork), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_sMarkSprDraw", KWLN_PRIO_ETC_DRAW_MINUS_10,
                          H_Maestro_UpdateMarkSprDrawTask, H_Maestro_DestroyMarkSprDrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->blob = blob;
    return task;
}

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
