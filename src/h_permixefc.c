#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"
#include "Script/scrTraceCode.h"
#include "uttmx.h"
#include "h_permixefc.h"
#include "fr_font_internal.h"
#include "h_cutin.h"
#include "Main/Battle/Data/datUnit.h"
#include "pcId.h"
#include "frFontIds.h"
#include "Camp/DrawTransition.h"
#include "GameIds/skillIds.h"

/* Names and evidence of the unit-local enums below: the w6-eff enum proposals and their review (docs/notes/recovery-inventory-64.md). */

/* PartyPnlSubWork::drawMode / resumeDrawMode: what h_permixefcDrawPartyPnlSub draws for one party member's entry. */
typedef enum PartyPnlDrawMode
{
    PARTY_PNL_DRAW_NORMAL = 0,      /* h_permixefcDrawPartyPnlNormal */
    PARTY_PNL_DRAW_KNOCKED_OUT = 1, /* Provisional name: draw mode 1 is inline tiles; "knocked out" is inferred from SetPartyPnlSubMode mapping PartyPanelMode 2 to it. the inline knocked-out tiles */
    PARTY_PNL_DRAW_LEVEL_UP = 2,    /* Provisional name: inferred from SetPartyPnlSubMode mapping PartyPanelMode 3 to it (see PARTY_PANEL_LEVEL_UP). h_permixefcDrawPartyPnlLevelUp */
    PARTY_PNL_DRAW_FIGHT_START = 3, /* h_permixefcDrawPartyPnlFightStart (sets FIGHTING when its 18 frames are over) */
    PARTY_PNL_DRAW_FIGHTING = 4     /* h_permixefcDrawPartyPnlFighting */
} PartyPnlDrawMode;

/* The state of the "H_PerEfcMixraidDraw" task's header (GsB270Header::state, h_permixefcUpdatePerEfcMixraidDrawTask; the start and frame helpers test READY and PLAYING): 0 .. 3 load the
 * cut-in, the update task parks in 4 until it is started. Names are provisional where tagged. */
typedef enum PerEfcMixraidState
{
    MIXRAID_PICK_FILE = 0,         /* Provisional name: state 0 builds a file name whose sprintf result is never read (w6rev-eff): "pick file" may be wrong. maps the skill id 0x110 .. 0x121 to the file index and requests battle/cutin/per_mix%02d.bin (the sprintf result is never read, w6rev-eff) */
    MIXRAID_LOADING_FILE = 1,      /* Provisional name: named by what it waits for (the file) and creates (three Maestro tasks). waits for the file and creates the three Maestro tasks */
    MIXRAID_STARTING_MOVIES = 2,   /* Provisional name: named by what it waits for (the three tasks) and requests (four m_*.tmx textures); "movies" is read from the tasks. waits for them and requests the four m_*.tmx textures */
    MIXRAID_LOADING_TEXTURES = 3,  /* Provisional name: named by what it waits for (the textures). waits for the textures */
    MIXRAID_READY = 4,             /* parked */
    MIXRAID_PLAYING = 5            /* plays the cut-in */
} PerEfcMixraidState;

/* The mode of the battle escape message movie (BtlEscEfectWork::mode, h_permixefcUpdateBtlEscEfectDrawTask). */
typedef enum BtlEscEfectMode
{
    BTLESC_PICK_FILE = 0,    /* Provisional name: state 0 builds the c41_4b0N.cpk path whose sprintf result is never read: "pick file" may be wrong. builds the c41_4b0N.cpk path from the character id (the sprintf result is never read) */
    BTLESC_CREATE_MOVIE = 1, /* creates the Maestro movie */
    BTLESC_WAIT_LOADED = 2,  /* waits and pauses it at frame 0x32 */
    BTLESC_READY = 3,        /* parked: h_permixefcIsBtlEscEfectReady */
    BTLESC_GO = 4,           /* set by h_permixefcStartBtlEscEfect */
    BTLESC_PLAYING = 5       /* plays; holds at frame 0x32 until the go state */
} BtlEscEfectMode;

KwlnTask* clndCreateSkipMessageTaskStub(void);
#include "Event/Comu/comuFunction.h"
#include "Main/admini.h"
#include "Main/g_data.h"
#include "h_cursor.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "h_maestro.h"
#include "h_uttmx_types.h"
#include "h_pad.h"
#include "h_sfdply.h"
#include "temporary.h"
typedef struct
{
    f32 x;
    f32 y;
} CalendarPackedPosition;


// Table behind Comu_GetFlagChangeTable: flag changes that apply on a calendar date
typedef struct CalendarFlagRecord
{
    u8 month;      // 0x00
    u8 day;        // 0x01
    u16 setFlag;   // 0x02. Flag set on that date, 0 for none
    u16 clearFlag; // 0x04. Flag cleared on that date, 0 for none
} CalendarFlagRecord;

typedef struct CalendarFlagTable
{
    CalendarFlagRecord* records;
    u32 total;
} CalendarFlagTable;

extern s32 clndGetMonthFromDaysSinceApr5(s32 daysSinceApr5);
extern s32 clndGetDayOfMonthFromDaysSinceApr5(s32 daysSinceApr5);


 

// W295: fell to volatile lhu arg pin + pointer-cast offset addu orientation; not a floor.





/* Removing this loses FUN_0017d830 (MATCH nd0 -> MISMATCH nd93) and 4 more - measured W161. */
 

/* W357 measured opt_loop_invariants on: without nd273/object408, with nd268/object404; window 432; retained. */
/* W416 width audit: retail candidate offsets 0xd4/0xf8/0x120/0x128/0x12c all use 0x10 extension shifts; ours' corresponding pairs also use 0x10 (layout differs), so no shift-width defect was confirmed. A complete explicit s16 cast probe measured nd301/object444 (window432), rejected vs nd268/object404 (rates 0.677928 vs 0.663366). */

// Residual is limited to MWCC register coloring and branch layout; date and holiday logic matches retail.
/* W357 measured opt_lifetimes on: without nd290/object608, with nd288/object608; window 608; retained. */
/* W416 width audit: retail candidate offsets 0x104/0x108/0x188/0x1e8 all use 0x10 extension shifts; ours' corresponding pairs also use 0x10. Complete explicit s16 increment/subtraction casts measured nd392/object624 (window608), rejected vs nd288/object608 (rates 0.628205 vs 0.473684). */
/* Preserve the scoped opt_lifetimes/opt_loop_invariants state below; this probe did not justify changing it. */
/* Reset the outer loop-invariant state restored by the 17DDF0 push/pop: without this, 185B40 is 1304/1296; with it, 1280/1296. */



 



/* W357 measured opt_loop_invariants on: without nd2861/object4668, with nd2662/object4636; window 4688; retained. */
/* W212: first divergence is the prologue (ours 0x50-byte frame, retail 0x60).
 * Delaying the event pointer and retaining startTime across its call reconciled
 * the frame but regressed nd298 -> nd329 (512/560), so the probe was reverted. */
/* W212: first divergence is the prologue (ours 0x60-byte frame, retail 0x40).
 * Recomputing dates in-loop measured nd202 -> nd296 (424/496), and additionally
 * recomputing the record measured nd342 (480/496); both honest probes were reverted. */
/* With the date fields staged, measured nd 1 -> 0 at the same 492 bytes:
 * retail reloads the record base before scaling the index. */

// Residual: retail keeps both calls of the clndIsHolidayOrSundayAt test as separate tails; mwcc merges them.
/* W416 width audit: retail candidate offsets 0x40/0x74/0x78 all use 0x10 extension shifts; ours' corresponding date-value pairs also use 0x10 at different layout offsets. No width edit was justified. */





extern void* campD8LoadSpritePack(const char* path);


/* W357 measured opt_propagation off: without nd554/object820, with nd461/object832; window 896; retained. */



/* W357 measured opt_common_subs off: without nd707/object1052, with nd633/object1068; window 1072; retained. */
/* W363 callback-address probe: direct D_00960090/D_00960094 calls 1068/1072 nd633;
 * cached absolute aliases improve this to 1088/1072 nd608, but exceed the window, so
 * this sibling remains on the GP form.  The same family is fixed in clndDrawDayParts/nowLoadingDrawIcon. */
/* W357 measured opt_propagation off: without nd709/object920, with nd591/object916; window 928; retained. */
/* W414: y57-only hoist reached nd597/object924 but did not grow the frame; y67-only reached nd681. */
/* W357 measured opt_propagation off: without nd462/object892, with nd420/object888; window 896; retained. */
/* W414 negative: pre-call y15 hoist worsened nd420->588; assigning after the second draw reached nd418/object888. */
/* W212: first divergence is the prologue (ours 0xa0-byte frame, retail 0x90);
 * this is an excess live-range/frame defect before the displaced draw tail, not
 * a tail defect.  clndDrawGojituDayParts does not share this draw/phase loop structure. */
/* W357 measured opt_loop_invariants on: without nd947/object1440, with nd945/object1440; window 1488; retained. */

/* W363 callback-address probe: cached D_00960090 setState before each branch
 * changes 1440/1488 nd945 to 1456/1488 nd789; the result remains under the window.
 * The same family covers clndUpdateDayPartsDrawTask, but its absolute-alias probe is 1088/1072 and blocked. */

/* W357 measured opt_common_subs off: without nd472/object808, with nd467/object820; window 912; retained. */
void H_Free(void* memory);



 
#include "h_maestro.h"
#include "h_fade.h"
#include "h_cdvd.h"
#include "Kernel/h_malloc.h"
#include "Main/Game/game_support.h"
#include "h_cdvd.h"
#include "libm.h"
#include "h_sfd_async.h"

/* Retail interfaces whose headers use a different (decompiler-friendly) ABI. */
extern u32 H_Maestro_IsCutInLoaded(KwlnTask* task);
extern s32 H_Maestro_ReleaseCutInHold(KwlnTask* task);
extern void H_Maestro_SetCutInHoldFrame(KwlnTask* task, s16 count);
extern u32 H_Maestro_StartCutIn(KwlnTask* task);
extern void H_Maestro_RequestCutInDrawCancel(KwlnTask* task);
extern void H_Maestro_DrawCutInFrame(KwlnTask* task);

extern s32 sprintf(char* buffer, const char* format, ...);
extern char* strcpy(char* destination, const char* source);

/* Runtime allocator/free-function tables. */

/* Render-state callback table and data resources. */
static void* sMixResources[0x12];
static void* sMixResource;




/* Target work blocks use the retail 32-bit offsets. */

typedef struct GsCdvdWork
{
    u32 pad_0000;
    HCdvd* cdvd;
} GsCdvdWork;
struct PartyPnlSubWork
{
    s32 state;                 // 0x00
    s32 transitionState;       // 0x04
    s32 index;                 // 0x08. 0 for hero, otherwise party slot plus one
    s32 drawMode;              // 0x0c
    s32 resumeDrawMode;        // 0x10. Restored when the burst ends
    s32 pcId;                  // 0x14. Panel character ID (draw reads its low half)
    s32 effectFrame;           // 0x18
    s32 partySize;             // 0x1c
    s32 poisonParticleFrame;            // 0x20. Staggered poison-particle timer (100-frame loop)
    u32 visible;               // 0x24
    void* resources[0x12];     // 0x28. Panel assets, PC atlases start at slot 5
    GsTransition* allocation;  // 0x70
};
typedef char PartyPnlSubWorkSizeCheck[(sizeof(PartyPnlSubWork) == 0x74) ? 1 : -1];
// 0x218 bytes. Work of the "h_area_panel_draw_proc" task (the area-name banner).
typedef struct AreaPanelWork
{
    u32 state;                 // 0x00
    HCdvd* cdvd;               // 0x04
    char currentLabel[0x100];  // 0x08
    char previousLabel[0x100]; // 0x108
    u32 transitionInitialized; // 0x208
    u32 visible;               // 0x20c
    GsTransition* transitions; // 0x210. Three transition records (frame, current name, previous name)
    void* atlas;               // 0x214
} AreaPanelWork;
typedef char AreaPanelWorkSizeCheck[(sizeof(AreaPanelWork) == 0x218) ? 1 : -1];
typedef struct PerEfcMixraidHeader
{
    u32 state;                 // 0x00
    u32 arg;                   // 0x04
    s32 index;                 // 0x08
    u8 unused000c[8]; /* part of a whole-struct copy; no code reads it */
    KwlnTask* tasks[3];        // 0x14
    void* streams[4];          // 0x20
    void* resources[4];        // 0x30
    HCdvd* cdvd;               // 0x40
} PerEfcMixraidHeader;

// The work block is three 0x364-byte entries; the task header sits at the start of the first one.
typedef struct PerEfcMixraidEntry
{
    PerEfcMixraidHeader header;       // 0x00 (meaningful in entries[0] only)
    u8 archive[0x110];         // 0x44. Archive record handed to H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority (entries[0..2])
    void* cache;               // 0x154
    u8 pad_0158[4];
    u32 cacheSize;             // 0x15c
    u8 pad_0160[0x204];
} PerEfcMixraidEntry;

// 0xa74 bytes. Work of the "H_PerEfcMixraidDraw" task (the fusion-spell cut-in): the task header is entries[0].header.
typedef struct PerEfcMixraidWork
{
    PerEfcMixraidEntry entries[3];
    u8 pad_0a2c[0x44];
    s32 timer;                 // 0xa70
} PerEfcMixraidWork;
typedef char PerEfcMixraidWorkSizeCheck[(sizeof(PerEfcMixraidWork) == 0xa74) ? 1 : -1];
// 0x64 bytes. Work of the party panel task (h_permixefcCreatePartyPanelDrawProcTask); its four sub panel tasks (the hero and three party slots) use PartyPnlSubWork.
typedef struct PartyPanelWork
{
    u32 state;
    u32 pad_0004;
    s32 argument;
    KwlnTask* tasks[4];
    void* resources[0x12];
} PartyPanelWork;
typedef char PartyPanelWorkSizeCheck[(sizeof(PartyPanelWork) == 0x64) ? 1 : -1];

typedef struct GsCommandWork
{
    u8 pad_00[0x0c];
    u32 payload;               // 0x0c
} GsCommandWork;
typedef char GsCommandWorkSizeCheck[(sizeof(GsCommandWork) == 0x10) ? 1 : -1];

// 0x3d0 bytes. Work of the "H_BtlEscEfectDraw" task (the escape-message cut-in movie).
typedef struct BtlEscEfectWork
{
    u32 mode;                  // 0x00
    u32 arg;                   // 0x04
    KwlnTask* childTask;       // 0x08
    u8 pad_000c[0x14];
    HCdvd* cdvd;               // 0x20. Only the destroy callback reads it (nothing in this unit sets it)
    u8 pad_0024[0x3c];
    s32 frame;                 // 0x60
    u32 pad_0064;            // 0x64
    u32 release;               // 0x68
    u8 pad_006c[0x364];
} BtlEscEfectWork;
typedef char BtlEscEfectWorkSizeCheck[(sizeof(BtlEscEfectWork) == 0x3d0) ? 1 : -1];











// 0x74 bytes. Calendar drawing task work block.
typedef struct GsDrawWork
{
    u8 pad_0000[0x0c];
    s32 mode;                  // 0x0c
    s32 activeMode;            // 0x10
    s16 pcId;                  // 0x14
    u8 pad_0016[2];
    s32 frame;                 // 0x18
    u32 timer;                 // 0x20
    u8 pad_0020[8];
    void* baseAtlas;           // 0x2c
    void* effectAtlas;         // 0x30
    u8 pad_0030[4];
    void* burstAtlas;          // 0x38
    void* pcAtlases[13];       // 0x3c
    GsTransition* transition;  // 0x70
} GsDrawWork;

// 0x74 bytes. Party selection task work block.

typedef struct GsSprite
{
    u8 pad_0000[0x10];
    f32 x;
    f32 y;
    u8 alpha;
    u8 pad_0019[7];
    f32 angle;
    s16 centerX;
    s16 centerY;
    s16 scaleX;
    s16 scaleY;
    f32 depth;
} GsSprite;







/* Removing this loses h_permixefcUpdatePartyPanelDrawProcTask (MATCH nd0 -> MISMATCH nd24) - measured W161. */































 

extern void* H_Calloc(u32 count, size_t size);
extern f32 sinf(f32 angle);
extern f32 cosf(f32 angle);















/* W414 negative: clnd global-store and union probes stayed nd29/object324; no retained change. */
/* W357 measured opt_dead_assignments off: without nd1505/object2260, with nd1344/object2352; window 2352; retained. */
/* Removing this pragma worsens clndDrawDayChgYearAndMonth (fndiff nd3 -> nd75, object 352B -> 344B) - measured W305. */

/* Removing this worsens clndDrawDayChgStripFrame (nd29 -> nd37) - measured W161. */
/* W357 measured opt_propagation off: without nd24/object172, with nd0/object172; window 176; retained. */

/* W422 MATCH: declaration order `void* unused; s32 tile;` fixed every s0/s1 role row; campD8DrawSprite((u32)unused, resource, tile, x, y, alpha, depth) forced retail coordinate-before-alpha evaluation. fndiff was zero-row at nd9 while verify's owned_relocation_diffs exposed the switch's own jump table. Case map [1,2,3,4,5,6,0,7,8], with case 0/case 7 falling through at tile 0x10 and case 8 at tile 0x12, matched that table; naive [6,0..5,7,8] changed the body (first diffs 196-268, nd16), while the working map did not. Final nd0/object384/window384. */
/* W357 measured opt_dead_assignments off: without nd1107/object1440, with nd1100/object1436; window 1520; retained. */
/* W363 callback-address probe: cached D_00960090 setState once
 * changes 1436/1520 nd1100 to 1452/1520 nd935; the result remains under the window.
 * The same family covers clndUpdateDayPartsDrawTask, but its absolute-alias probe is 1088/1072 and blocked. */
/* W419 global/call probes: D_009600A0 absolute array alias measured
 * 1460/1520 nd945 versus baseline 1452/1520 nd935; D_00960088 absolute
 * array alias measured 1460/1520 nd951; both rejected. Inlining the
 * angle sine/cosine polynomial removed the three EXTRA trig calls but
 * measured 1616/1520 nd1188 and exceeded the window; retained calls.
 * Replacing the stack axis with D_005D6C28 measured 1416/1520 nd893
 * (rate 0.63065) versus baseline 1452/1520 nd935 (rate 0.64394); retained. */
/* W455 retail path uses EE cosine/sine Horner polynomials, a separate
 * transformed-vector copy loop, scale-only loop, and vertex-fill loop;
 * implemented here, with residuals limited to layout and register code. */
#include "Kosaka/Field/k_dungeon.h"




/*
 * These helpers are implemented by the game-support and memory-card modules.
 * Their retail symbols are kept here until those modules are decompiled.
 */

/* Retail small-data globals used by the two game-support state machines. */

/* Runtime allocator/free-function tables. */

/* Task names live in the retail read-only data segment. */



#include "type.h"


/* The two case-3/case-5 additions require retail's offset-first operand order. */
/* Keep this helper static inline so it does not add a call or change the window. */

/* Measured nd 153 -> 0: the state switch needs an explicit case 4 for retail's jump table; loop invariants and lifetimes on; the cache slot is stored in the same statement as the load and the wait loop has its own counter. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Update of the "H_PerEfcMixraidDraw" task: loads battle/cutin/per_mixNN.bin, creates the cut-in player, runs the
 * mixraid effect (fill, textures, gradient) and ends on the cut-in's end. */
// FUN_0018A9F0
void* h_permixefcUpdatePerEfcMixraidDrawTask(KwlnTask* task)
{
    PerEfcMixraidWork* work;
    PerEfcMixraidHeader* header;
    char path[256];
    MaestroStreamDimensions dimensions;
    s32 i;
    s32 taskIndex;
    s32 ready;
    u32 done;
    s32 alpha;

    work = (PerEfcMixraidWork*)task->workData;
    header = &work->entries[0].header;
    switch (header->state)
    {
    case MIXRAID_PICK_FILE:
        switch (header->arg)
        {
        case SKILL_JACK_BROTHERS:
            header->index = 0;
            break;
        case SKILL_ARDHANARI:
            header->index = 1;
            break;
        case SKILL_TRICKSTER:
            header->index = 2;
            break;
        case SKILL_INFINITY:
            header->index = 3;
            break;
        case SKILL_VALHALLA:
            header->index = 4;
            break;
        case SKILL_SUMMER_DREAM_115:
            header->index = 5;
            break;
        case SKILL_ARMAGEDDON:
            header->index = 6;
            break;
        case SKILL_CADENZA:
            header->index = 7;
            break;
        case SKILL_SCARLET_HAVOC:
            header->index = 8;
            break;
        case SKILL_FROLIC:
            header->index = 9;
            break;
        case SKILL_DREAMFEST:
            header->index = 10;
            break;
        case SKILL_KING_AND_I:
            header->index = 11;
            break;
        case SKILL_BEST_FRIENDS:
            header->index = 12;
            break;
        case SKILL_SHADOW_HOUND:
            header->index = 13;
            break;
        case SKILL_THUNDER_CALL:
            header->index = 14;
            break;
        case SKILL_LAST_JUDGE:
            header->index = 15;
            break;
        case SKILL_RAKTAPAKSHA:
            header->index = 16;
            break;
        case SKILL_JUSTICE:
            header->index = 17;
            break;
        }
        sprintf(path, "battle/cutin/per_mix%02d.bin", header->index);
        header->cdvd = H_Cdvd_Request(path, HCDVD_FILEARCHIVE);
        header->state = MIXRAID_LOADING_FILE;
        break;
    case MIXRAID_LOADING_FILE:
        if (H_Cdvd_IsFileLoaded(header->cdvd) != 0)
        {
            for (i = 0; i < 3; i++)
            {
                work->entries[i].cache = H_Cdvd_ArchiveGetFile(header->cdvd, i + 4, &work->entries[i].cacheSize);
                H_Cdvd_CacheAddArchiveEntries("battle/cutin/", work->entries[i].cache);
            }
            dimensions.values[0] = 0x29;
            dimensions.values[1] = 1;
            if (header->index < 9)
            {
                dimensions.values[2] = 10;
                dimensions.values[3] = header->index + 1;
            }
            else
            {
                dimensions.values[2] = 11;
                dimensions.values[3] = header->index - 9;
            }
            header->tasks[0] = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW, dimensions, work->entries[1].archive);
            dimensions.values[1] = 2;
            header->tasks[1] = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW, dimensions, work->entries[2].archive);
            dimensions.values[0] = 0x29;
            dimensions.values[1] = 1;
            dimensions.values[2] = 10;
            dimensions.values[3] = 0;
            header->tasks[2] = H_Maestro_CreateBattleCutInPlayerTaskFromArchiveWithPriority(task, KWLN_PRIO_ETC_DRAW, dimensions, work->entries[0].archive);
            header->state = MIXRAID_STARTING_MOVIES;
        }
        break;
    case MIXRAID_STARTING_MOVIES:
        ready = 1;
        for (taskIndex = 0; taskIndex < 3; taskIndex++)
        {
            if (H_Maestro_IsCutInLoaded(header->tasks[taskIndex]) == 0)
            {
                ready = 0;
            }
        }
        if (ready != 0)
        {
            header->streams[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/mixraid/m_flash.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_permixefc.c", 0x426);
            header->streams[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/mixraid/m_glow.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_permixefc.c", 0x427);
            header->streams[2] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/mixraid/m_word01.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_permixefc.c", 0x428);
            header->streams[3] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "battle/cutin/mixraid/m_word02.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, "h_permixefc.c", 0x429);
            header->state = MIXRAID_LOADING_TEXTURES;
        }
        break;
    case MIXRAID_LOADING_TEXTURES:
        ready = 1;
        for (i = 0; i < 4; i++)
        {
            if (header->streams[i] != NULL)
            {
                header->resources[i] = hsfdAsyncTakeResult(header->streams[i], &done, NULL);
                if (done != 0)
                {
                    header->streams[i] = NULL;
                }
                else
                {
                    ready = 0;
                }
            }
        }
        if (ready != 0)
        {
            header->state = MIXRAID_READY;
        }
        break;
    case MIXRAID_PLAYING:
        work->timer++;
        if (work->timer == 0x46)
        {
            for (i = 0; i < 3; i++)
            {
                if (header->tasks[i] != NULL && kwlnTaskGetState(header->tasks[i]) == KWLNTASK_STATE_DESTROY)
                {
                    header->tasks[i] = NULL;
                }
                if (header->tasks[i] != NULL)
                {
                    kwlnTaskDestroyWithHierarchy(header->tasks[i]);
                }
                header->tasks[i] = NULL;
            }
        }
        if (work->timer >= 6 && work->timer < 9)
        {
            H_Maestro_DrawFilledRect(100.0f, 0x0f395603, 0.0f, 0.0f, 0x280, 0x1c0);
        }
        else if (work->timer >= 9 && work->timer < 0x41)
        {
            H_Maestro_DrawFilledRect(100.0f, 0x0f3956ff, 0.0f, 0.0f, 0x280, 0x1c0);
        }
        for (i = 0; i < 2; i++)
        {
            if (header->tasks[i] != NULL && kwlnTaskGetState(header->tasks[i]) == KWLNTASK_STATE_DESTROY)
            {
                header->tasks[i] = NULL;
            }
            if (header->tasks[i] != NULL)
            {
                H_Maestro_RequestCutInDrawCancel(header->tasks[i]);
                H_Maestro_DrawCutInFrame(header->tasks[i]);
            }
        }
        if (work->timer >= 6 && work->timer < 0x46)
        {
            H_Maestro_DrawTexturedRectWithRaster(99.0f, 0xffffffff, 0.0f, 0.0f, 0x280, 0x1c0, header->resources[1]);
        }
        if (header->tasks[2] != NULL && kwlnTaskGetState(header->tasks[2]) == KWLNTASK_STATE_DESTROY)
        {
            header->tasks[2] = NULL;
        }
        if (header->tasks[2] != NULL)
        {
            H_Maestro_RequestCutInDrawCancel(header->tasks[2]);
            H_Maestro_DrawCutInFrame(header->tasks[2]);
        }
        if (work->timer >= 0x32 && work->timer < 0x46)
        {
            alpha = (work->timer - 0x32) * 0xff / 15;
            H_Maestro_DrawTexturedRectWithRaster(98.0f, alpha | 0xffffff00, 0.0f, 0.0f, 0x280, 0x1c0, header->resources[0]);
        }
        if (work->timer >= 0x37 && work->timer < 0x50)
        {
            if (work->timer < 0x41)
            {
                alpha = (work->timer - 0x37) * 0xff / 10;
            }
            else if (work->timer < 0x46)
            {
                alpha = 0xff;
            }
            else
            {
                alpha = 0xff - (work->timer - 0x46) * 0xff / 10;
            }
            H_Maestro_DrawFilledRectAdditive(97.0f, alpha | 0xffffff00, 0.0f, 0.0f, 0x280, 0x1c0);
        }
        if (work->timer >= 0x50)
        {
            return KWLNTASK_STOP;
        }
        break;
    case MIXRAID_READY:
    default:
        break;
    }
    return NULL;
}
#pragma pop

/* measured: retail forms the cache addresses base first in both accesses (nd 4 -> 0, same 240 bytes). */
#pragma push
#pragma opt_loop_invariants on
/* Destroy callback of the "H_PerEfcMixraidDraw" task: removes the archive cache entry and the cdvd request. */
// FUN_0018B270
void h_permixefcDestroyPerEfcMixraidDrawTask(KwlnTask* task)
{
    s32 cacheIndex;
    s32 resourceIndex;
    PerEfcMixraidWork* work = (PerEfcMixraidWork*)task->workData;

    for (cacheIndex = 0; cacheIndex < 3; cacheIndex++)
    {
        if (work->entries[cacheIndex].cache != NULL)
        {
            H_Cdvd_CacheRemove(work->entries[cacheIndex].cache);
        }
        work->entries[cacheIndex].cache = NULL;
    }
    for (resourceIndex = 0; resourceIndex < 4; resourceIndex++)
    {
        if (work->entries[0].header.resources[resourceIndex] != NULL)
        {
            RwTextureDestroy(work->entries[0].header.resources[resourceIndex]);
            work->entries[0].header.resources[resourceIndex] = NULL;
        }
    }
    if (work->entries[0].header.cdvd != NULL)
    {
        H_Cdvd_Destroy(work->entries[0].header.cdvd);
        work->entries[0].header.cdvd = NULL;
    }
    RwFree(work);
}
#pragma pop

// FUN_0018B360
s32 h_permixefcIsPerEfcMixraidReady(KwlnTask* mixraidTask)
{
    return (s32)((PerEfcMixraidWork*)mixraidTask->workData)->entries[0].header.state > 3;
}

/* Starts the fusion-spell cut-in once it is loaded (state 4): unpauses its three Maestro tasks, sets its timer to -2
 * and creates the five 'h_mix_word<N>_draw' tasks (the first three get the m_word01 texture, the last two the m_word02 texture), then moves
 * to state 5. */
// FUN_0018B380
void h_permixefcStartPerEfcMixraid(KwlnTask* mixraidTask)
{
    PerEfcMixraidWork* work = (PerEfcMixraidWork*)mixraidTask->workData;

    if (work->entries[0].header.state == MIXRAID_READY)
    {
        H_Maestro_StartCutIn(work->entries[0].header.tasks[0]);
        H_Maestro_StartCutIn(work->entries[0].header.tasks[1]);
        H_Maestro_StartCutIn(work->entries[0].header.tasks[2]);
        work->timer = -2;
        {
            u32 payload = (u32)work->entries[0].header.resources[2];
            GsCommandWork* allocation;

            allocation = RwCalloc(1, sizeof(*allocation), 0x40000);
            if (allocation != NULL)
            {
                if (kwlnTaskCreate(NULL, "h_mix_word1_draw", KWLN_PRIO_ETC_DRAW_PLUS_1,
                                   h_permixefcUpdateMixWord1DrawTask, h_permixefcDestroyMixWordDrawTask, allocation) != NULL)
                {
                    allocation->payload = payload;
                }
            }
        }
        {
            u32 payload = (u32)work->entries[0].header.resources[2];
            GsCommandWork* allocation;

            allocation = RwCalloc(1, sizeof(*allocation), 0x40000);
            if (allocation != NULL)
            {
                if (kwlnTaskCreate(NULL, "h_mix_word2_draw", KWLN_PRIO_ETC_DRAW_PLUS_1,
                                   h_permixefcUpdateMixWord2DrawTask, h_permixefcDestroyMixWordDrawTask, allocation) != NULL)
                {
                    allocation->payload = payload;
                }
            }
        }
        {
            u32 payload = (u32)work->entries[0].header.resources[2];
            GsCommandWork* allocation;

            allocation = RwCalloc(1, sizeof(*allocation), 0x40000);
            if (allocation != NULL)
            {
                if (kwlnTaskCreate(NULL, "h_mix_word3_draw", KWLN_PRIO_ETC_DRAW_PLUS_1,
                                   h_permixefcUpdateMixWord3DrawTask, h_permixefcDestroyMixWordDrawTask, allocation) != NULL)
                {
                    allocation->payload = payload;
                }
            }
        }
        {
            u32 payload = (u32)work->entries[0].header.resources[3];
            GsCommandWork* allocation;

            allocation = RwCalloc(1, sizeof(*allocation), 0x40000);
            if (allocation != NULL)
            {
                if (kwlnTaskCreate(NULL, "h_mix_word4_draw", KWLN_PRIO_ETC_DRAW_PLUS_1,
                                   h_permixefcUpdateMixWord4DrawTask, h_permixefcDestroyMixWordDrawTask, allocation) != NULL)
                {
                    allocation->payload = payload;
                }
            }
        }
        {
            u32 payload = (u32)work->entries[0].header.resources[3];
            GsCommandWork* allocation;

            allocation = RwCalloc(1, sizeof(*allocation), 0x40000);
            if (allocation != NULL)
            {
                if (kwlnTaskCreate(NULL, "h_mix_word5_draw", KWLN_PRIO_ETC_DRAW_PLUS_1,
                                   h_permixefcUpdateMixWord5DrawTask, h_permixefcDestroyMixWordDrawTask, allocation) != NULL)
                {
                    allocation->payload = payload;
                }
            }
        }
        work->entries[0].header.state = MIXRAID_PLAYING;
    }
}

// FUN_0018B5F0
s32 h_permixefcGetPerEfcMixraidFrame(KwlnTask* mixraidTask)
{
    PerEfcMixraidWork* work = (PerEfcMixraidWork*)mixraidTask->workData;
    return work->entries[0].header.state == MIXRAID_PLAYING ? work->timer : 0;
}

// The caller supplies the source Persona pair; this task uses only the fusion skill ID.
// FUN_0018B620
KwlnTask* h_permixefcCreatePerEfcMixraidDrawTask(KwlnTask* parent, s32 mode, const u32 personaIds[2])
{
    PerEfcMixraidWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(*work), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_PerEfcMixraidDraw", KWLN_PRIO_ETC_DRAW,
                          h_permixefcUpdatePerEfcMixraidDrawTask, h_permixefcDestroyPerEfcMixraidDrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->entries[0].header.arg = mode;
    return task;
}

// FUN_0018B6D0
void* h_permixefcAllocTransitions(s32 recordCount)
{
    return RwCalloc((u32)recordCount, 0x44, 0x40000);
}

/* Step a transition record one frame: advance elapsed, then for draw mode NONE / SPRITE evaluate the position and
 * alpha. Returns non-zero when the record is enabled, past its start frame and not fully faded out (alpha != 0xff),
 * i.e. when the caller should redraw it. */
// FUN_0018B700
u32 h_permixefcStepTransition(void* transition)
{
    GsTransition* work = (GsTransition*)transition;

    if (work->enabled == 0)
    {
        return 0;
    }
    if (work->elapsed < work->end)
    {
        work->elapsed = work->elapsed + 1;
    }
    if (work->start > work->elapsed)
    {
        return 0;
    }

    switch (work->drawMode)
    {
    case GS_TRANSITION_DRAW_NONE:
        return h_permixefcUpdateTransition(transition);
    case GS_TRANSITION_DRAW_SPRITE:
        return h_permixefcUpdateTransitionAndDraw(transition);
    }
    return 0;
}

/* Computes the current (x, y) of a sprite transition record from its position mode: 0 = end point, 1 = linear from
 * start to end, 2 = sine ease, 3 = cosine ease; the end point once elapsed == total. */
// FUN_0018B7B0
void h_permixefcEvalTransitionPosition(GsTransition* transition, f32* outPosition)
{
    s32 total;
    s32 elapsed;
    s32 mode;
    f32 phase;

    total = transition->end - transition->start;
    elapsed = transition->elapsed - transition->start;
    mode = transition->positionMode;
    switch (mode)
    {
    case GS_TRANSITION_POS_HOLD:
        outPosition[0] = transition->endPos.x;
        outPosition[1] = transition->endPos.y;
        break;
    case GS_TRANSITION_POS_LINEAR:
        if (elapsed == total)
        {
            outPosition[0] = transition->endPos.x;
            outPosition[1] = transition->endPos.y;
        }
        else
        {
            phase = transition->endPos.x - transition->startPos.x;
            outPosition[0] = transition->startPos.x +
                          (phase * (f32)elapsed) / (f32)total;
            phase = transition->endPos.y - transition->startPos.y;
            outPosition[1] = transition->startPos.y +
                          (phase * (f32)elapsed) / (f32)total;
        }
        break;
    case GS_TRANSITION_POS_EASE_OUT:
        phase = total != 0 ? (f32)((elapsed * 0x5a) / total) : 90.0f;
        phase = sinf((3.1415927f * phase) / 180.0f);
        if (elapsed == total)
        {
            outPosition[0] = transition->endPos.x;
            outPosition[1] = transition->endPos.y;
        }
        else
        {
            outPosition[0] = (transition->endPos.x - transition->startPos.x) * phase +
                          transition->startPos.x;
            outPosition[1] = (transition->endPos.y - transition->startPos.y) * phase +
                          transition->startPos.y;
        }
        break;
    case GS_TRANSITION_POS_EASE_COSINE:
        phase = total != 0 ? (f32)((elapsed * 0x5a) / total) : 90.0f;
        phase = cosf((3.1415927f * phase) / 180.0f);
        if (elapsed == total)
        {
            outPosition[0] = transition->startPos.x;
            outPosition[1] = transition->startPos.y;
        }
        else
        {
            outPosition[0] = transition->endPos.x -
                          (transition->startPos.x - transition->endPos.x) * phase;
            outPosition[1] = transition->endPos.y -
                          (transition->startPos.y - transition->endPos.y) * phase;
        }
        break;
    }
}

// FUN_0018BA60
void h_permixefcEvalTransitionAlpha(GsTransition* transition, u8* outFade)
{
    s32 total = transition->end - transition->start;
    s32 elapsed = transition->elapsed - transition->start;
    s32 value;

    switch (transition->alphaMode)
    {
    case GS_TRANSITION_FADE_NONE:
        *outFade = 0;
        break;
    case GS_TRANSITION_FADE_IN:
        value = total == 0 ? 0xff : (elapsed * 0xff) / total;
        *outFade = (u8)(0xff - value);
        break;
    case GS_TRANSITION_FADE_OUT:
        value = total == 0 ? 0xff : (elapsed * 0xff) / total;
        *outFade = (u8)value;
        break;
    }
}

// FUN_0018BB20
u32 h_permixefcUpdateTransition(void* transition)
{
    GsTransition* work = (GsTransition*)transition;
    GsPosition position;
    u8 alpha;

    h_permixefcEvalTransitionPosition(work, position.valueF);
    h_permixefcEvalTransitionAlpha(work, &alpha);
    work->position = position;
    work->fade = alpha;
    return alpha != 0xff;
}

// FUN_0018BB80
u32 h_permixefcUpdateTransitionAndDraw(void* transition)
{
    GsTransition* work = (GsTransition*)transition;
    GsPosition position;
    u8 alpha;

    h_permixefcEvalTransitionPosition(work, position.valueF);
    h_permixefcEvalTransitionAlpha(work, &alpha);
    work->position = position;
    work->fade = alpha;
    {
        void* unused;
        campD8DrawSpriteFaded(unused, work->sprite, work->tile,
                      position.valueF[0], position.valueF[1], 0xff, alpha,
                      work->depth);
    }
    return work->fade != 0xff;
}

// The three 0018e5c0 calls evaluate depth after the eighth integer-register argument; positions 8-10 are equivalent.
// FUN_0018BC10
void h_permixefcStartTransition(void* transition, s32 drawMode, s32 positionMode,
                   s32 alphaMode, CampPair startPos, CampPair endPos, s32 sprite,
                   s32 tile, f32 depth, s32 startFrame, s32 endFrame)
{
    GsTransition* work = transition;
    work->enabled = 1;
    work->drawMode = drawMode;
    work->positionMode = positionMode;
    work->alphaMode = alphaMode;
    work->startPos = startPos;
    work->endPos = endPos;
    work->sprite = (void*)sprite;
    work->tile = tile;
    work->depth = depth;
    work->start = startFrame;
    work->end = endFrame;
    work->elapsed = 0;
}

/* Loads camp/ptypnl.pak (the party panel sprite sheets, 0x12 archive entries) through the Maestro loader and spins
 * until every sheet has finished loading. */
// FUN_0018BC80
void h_permixefcLoadPartyPanelResources(void)
{
    HCdvd* cdvd;
    void* archiveEntry;
    u32 size;
    u32 ready;
    u32 allReady;
    s32 i;

    cdvd = H_Cdvd_Request("camp/ptypnl.pak", HCDVD_FILEARCHIVE);
    H_Cdvd_ReadSync(cdvd);
    for (i = 0; i < 0x12; i++)
    {
        archiveEntry = H_Cdvd_ArchiveGetFile(cdvd, i, &size);
        sMixResources[i] = campD8LoadSpritePackFromMemory(archiveEntry);
    }
    do
    {
        campD8UpdateSpritePacks();
        allReady = 1;
        for (i = 0; i < 0x12; i++)
        {
            ready = campD8IsSpritePackLoaded(sMixResources[i]);
            if (ready == 0)
            {
                allReady = 0;
            }
        }
        ready = !(allReady != 0);
    } while (ready != 0);
    H_Cdvd_Destroy(cdvd);
}

/* Removing this loses h_permixefcUpdatePartyPanelDrawProcTask (MATCH nd0 -> MISMATCH nd24) - measured W161. */

#pragma opt_loop_invariants on
/* After one setup tick, copy 18 resource pointers and try to create four panel children once. On every update copy
 * the visibility argument to each non-NULL child and return KWLNTASK_CONTINUE. */
// FUN_0018BD90
void* h_permixefcUpdatePartyPanelDrawProcTask(KwlnTask* task)
{
    PartyPanelWork* work = (PartyPanelWork*)task->workData;
    s32 copyIndex;
    s32 taskIndex;

    switch (work->state)
    {
    case 0:
        work->state = 1;
        break;
    case 1:
        for (copyIndex = 0; copyIndex < 0x12; copyIndex++)
        {
            work->resources[copyIndex] = sMixResources[copyIndex];
        }
        work->tasks[0] = h_permixefcCreatePartyPnlSubDrawTask(task, 0, work->resources);
        work->tasks[1] = h_permixefcCreatePartyPnlSubDrawTask(task, 1, work->resources);
        work->tasks[2] = h_permixefcCreatePartyPnlSubDrawTask(task, 2, work->resources);
        work->tasks[3] = h_permixefcCreatePartyPnlSubDrawTask(task, 3, work->resources);
        work->state = 2;
        break;
    case PARTY_PANEL_READY:
        break;
    }

    for (taskIndex = 0; taskIndex < 4; taskIndex++)
    {
        if (work->tasks[taskIndex] != NULL)
        {
            h_permixefcSetPartyPnlSubVisible(work->tasks[taskIndex], work->argument);
        }
    }
    return KWLNTASK_CONTINUE;
}

/* W375 measured opt_loop_invariants off: without nd0/object192, with nd0/object192; window 192; retained. */
#pragma opt_loop_invariants off
// FUN_0018BEE0
void h_permixefcSetPartyPanelMode(KwlnTask* partyPanelTask, s32 pcId, s32 mode)
{
    PartyPanelWork* work = (PartyPanelWork*)partyPanelTask->workData;
    s16 partyId;
    s32 i;

    if (pcId == PC_HERO)
    {
        h_permixefcSetPartyPnlSubMode(work->tasks[0], mode);
    }
    else
    {
        for (i = 0; i < 3; i++)
        {
            partyId = datGetPartyId(i);
            if (pcId == partyId)
            {
                h_permixefcSetPartyPnlSubMode(work->tasks[i + 1], mode);
                return;
            }
        }
    }
}

// FUN_0018BFA0
void h_permixefcDestroyPartyPanelDrawProcTask(KwlnTask* task)
{
    GsCdvdWork* work = (GsCdvdWork*)task->workData;

    if (work->cdvd != NULL)
    {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    RwFree(work);
}

// FUN_0018BFF0
KwlnTask* h_permixefcCreatePartyPanelDrawProcTask(KwlnTask* parent)
{
    PartyPanelWork* work;
    KwlnTask* task;

    work = RwCalloc(1, 0x64, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "h_party_panel_draw_proc", KWLN_PRIO_ETC_DRAW_BEGIN,
                          h_permixefcUpdatePartyPanelDrawProcTask, h_permixefcDestroyPartyPanelDrawProcTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->argument = 1;
    return task;
}

// FUN_0018C0A0
u32 h_permixefcIsPartyPanelReady(KwlnTask* task)
{
    return ((PartyPanelWork*)task->workData)->state == PARTY_PANEL_READY;
}

// FUN_0018C0C0
void h_permixefcSetPartyPanelVisible(KwlnTask* partyPanelTask, s32 visible)
{
    PartyPanelWork* work = (PartyPanelWork*)partyPanelTask->workData;

    work->argument = visible;
    if (((PartyPanelWork*)partyPanelTask->workData)->state == PARTY_PANEL_READY)
    {
        h_permixefcSetPartyPnlSubVisible(work->tasks[0], visible);
        h_permixefcSetPartyPnlSubVisible(work->tasks[1], visible);
        h_permixefcSetPartyPnlSubVisible(work->tasks[2], visible);
        h_permixefcSetPartyPnlSubVisible(work->tasks[3], visible);
    }
}

/* Measured nd 20 -> 0 with lifetimes on: reuse the particle local across the sprite draws. */
#pragma push
#pragma opt_lifetimes on
// FUN_0018C150
void h_permixefcDrawPartyPnlNormal(PartyPnlSubWork* subPanel)
{
    GsTransition* transition;
    GsTransition* gauge;
    MaestroRenderNode* sprite; /* 0018c238/0018c294/0018c2e0/0018c324 inherit s1; assigned at 0018c4e0. */
    void* inheritedGauge; /* 0018c648/0018c734 pass inherited s5 to the ignored context. */
    void** atlas;
    void** pcAtlases;
    s16 pcId;
    s16 displayPcId;
    s32 filled;

    transition = subPanel->allocation;
    pcId = subPanel->pcId;
    displayPcId = subPanel->pcId;
    if (datGetScenarioMode() != 0) {
        if (displayPcId == PC_HERO) {
            displayPcId = 11;
        }
        if (displayPcId == PC_SHINJIRO_OR_METIS) {
            displayPcId = 12;
        }
        if (displayPcId == PC_AIGIS) {
            displayPcId = 11;
        }
    }
    pcAtlases = &subPanel->resources[5];
    atlas = pcAtlases + displayPcId;
    campD8DrawSprite(sprite, *atlas, 1,
                 20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    if (!(datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_POISON)) {
        campD8DrawSprite(sprite, *atlas, 0,
                     20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                     transition->fade, transition->depth);
    } else {
        campD8DrawSprite(sprite, *atlas, 2,
                     20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                     transition->fade, transition->depth);
    }
    campD8DrawSprite(sprite, subPanel->resources[1], 0,
                 44.0f + transition->position.valueF[0], 39.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    if (datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_POISON) {
        const s32 riseFrames = 50;
        const s32 risePixels = 50;
        s32 i;
        if (++subPanel->poisonParticleFrame >= 100) {
            subPanel->poisonParticleFrame = 0;
        }
        for (i = 0; i < 12; i++) {
            s32 time = (subPanel->poisonParticleFrame + i * 15) % 100;
            if (time > riseFrames) {
                s32 elapsed;
                s32 direction;
                f32 angle;
                f32 sine;
                f32 cosine;
                f32 travel;
                s32 flyX;
                s32 flyY;
                s32 fade;

                direction = (i / 3) * 40 / 4;
                angle = 3.1415927f * (40.0f + (f32)direction) / 180.0f;
                sine = sinf(angle);
                cosine = cosf(angle);
                elapsed = time - riseFrames;
                travel = (f32)(elapsed * risePixels / riseFrames);
                flyX = (s32)(travel * cosine);
                flyY = (s32)(travel * sine);
                if (elapsed < 10) {
                    fade = 255 - elapsed * 255 / 10;
                } else if (elapsed < 40) {
                    fade = 0;
                } else {
                    fade = (time - 90) * 255 / 10;
                }
                sprite = campD8MakeSprite(NULL, subPanel->resources[2], i % 3 + 1);
                sprite->depth = transition->depth;
                sprite->x = 44.0f + transition->position.valueF[0] + (f32)flyX;
                sprite->y = (34.0f + transition->position.valueF[1]) - (f32)flyY;
                sprite->alphaCutoff = fade;
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
        }
    }
    gauge = subPanel->allocation;
    pcId = subPanel->pcId;
    filled = datGetHp(pcId) * 32 / datGetMaxHp(pcId);
    if (filled != 32) {
        H_Maestro_DrawFilledRect(gauge->depth - 1.0f, 0xffffff00,
                      50.0f + (gauge->position.valueF[0] + (f32)filled),
                      46.0f + gauge->position.valueF[1], 32 - filled, 20);
    }
    campD8DrawSprite(inheritedGauge, subPanel->resources[1], 1,
                 50.0f + gauge->position.valueF[0], 46.0f + gauge->position.valueF[1],
                 gauge->fade, gauge->depth);
    filled = datGetSp(pcId) * 32 / datGetMaxSp(pcId);
    if (filled != 32) {
        H_Maestro_DrawFilledRect(gauge->depth - 3.0f, 0xffffff00,
                      50.0f + (gauge->position.valueF[0] + (f32)filled),
                      51.0f + gauge->position.valueF[1], 32 - filled, 20);
    }
    campD8DrawSprite(inheritedGauge, subPanel->resources[1], 2,
                 50.0f + gauge->position.valueF[0], 51.0f + gauge->position.valueF[1],
                 gauge->fade, gauge->depth - 2.0f);
}
#pragma pop

/* Measured nd 107 -> 0: lifetimes on; scale and fade are computed before the sprite is created (retail keeps them in saved registers). */
#pragma push
#pragma opt_lifetimes on
// FUN_0018C780
void h_permixefcDrawPartyPnlFightStart(PartyPnlSubWork* subPanel)
{
    MaestroRenderNode* sprite; /* the first three draws inherit s1; assigned at the effect sprite. */
    s16 pcId;
    GsTransition* transition;
    GsTransition* gauge;
    void* inheritedGauge; /* the gauge draws pass the inherited s5 to the ignored context. */
    void** atlas;
    void** pcAtlases;
    s32 filled;
    s32 frame;
    s32 sparkFrame;
    s32 scale;
    s32 fade;

    transition = subPanel->allocation;
    pcId = subPanel->pcId;
    if (datGetScenarioMode() != 0) {
        if (pcId == PC_HERO) {
            pcId = 11;
        }
        if (pcId == PC_SHINJIRO_OR_METIS) {
            pcId = 12;
        }
        if (pcId == PC_AIGIS) {
            pcId = 11;
        }
    }
    pcAtlases = &subPanel->resources[5];
    atlas = pcAtlases + pcId;
    campD8DrawSprite(sprite, *atlas, 8,
                 20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    campD8DrawSprite(sprite, *atlas, 7,
                 20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    campD8DrawSprite(sprite, subPanel->resources[1], 6,
                 44.0f + transition->position.valueF[0], 39.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    gauge = subPanel->allocation;
    pcId = subPanel->pcId;
    filled = datGetHp(pcId) * 32 / datGetMaxHp(pcId);
    if (filled != 32) {
        H_Maestro_DrawFilledRect(gauge->depth - 1.0f, 0xffffff00,
                      50.0f + (gauge->position.valueF[0] + (f32)filled),
                      46.0f + gauge->position.valueF[1], 32 - filled, 20);
    }
    campD8DrawSprite(inheritedGauge, subPanel->resources[1], 1,
                 50.0f + gauge->position.valueF[0], 46.0f + gauge->position.valueF[1],
                 gauge->fade, gauge->depth);
    filled = datGetSp(pcId) * 32 / datGetMaxSp(pcId);
    if (filled != 32) {
        H_Maestro_DrawFilledRect(gauge->depth - 3.0f, 0xffffff00,
                      50.0f + (gauge->position.valueF[0] + (f32)filled),
                      51.0f + gauge->position.valueF[1], 32 - filled, 20);
    }
    campD8DrawSprite(inheritedGauge, subPanel->resources[1], 2,
                 50.0f + gauge->position.valueF[0], 51.0f + gauge->position.valueF[1],
                 gauge->fade, gauge->depth - 2.0f);

    frame = subPanel->effectFrame;
    if (frame > 5) {
        frame = 5;
    }
    scale = frame * 4096 / 5;
    fade = 255 - frame * 255 / 5;
    sprite = campD8MakeSprite(NULL, subPanel->resources[5], 1);
    sprite->depth = transition->depth - 4.0f;
    sprite->xScale = scale + 1;
    sprite->yScale = scale + 1;
    sprite->pivotX = (s16)(s32)(campD8GetSpriteWidth(sprite) / 2.0f);
    sprite->pivotY = (s16)(s32)(campD8GetSpriteHeight(sprite) / 2.0f);
    sprite->angle = 90.0f;
    sprite->x = 10.0f + (32.0f + ((6.0f + transition->position.valueF[0]) - campD8GetSpriteWidth(sprite) / 2.0f));
    sprite->y = 5.0f + (16.0f + ((22.0f + transition->position.valueF[1]) - campD8GetSpriteHeight(sprite) / 2.0f));
    sprite->alphaCutoff = fade;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    sparkFrame = subPanel->effectFrame - 5;
    if (sparkFrame >= 0 && sparkFrame < 8) {
        scale = sparkFrame * 4096 / 8;
        fade = 255 - sparkFrame * 255 / 8;
        sprite = campD8MakeSprite(NULL, subPanel->resources[5], 0);
        sprite->depth = transition->depth - 4.0f;
        sprite->xScale = scale + 1;
        sprite->yScale = scale + 1;
        sprite->pivotX = (s16)(s32)(campD8GetSpriteWidth(sprite) / 2.0f);
        sprite->pivotY = (s16)(s32)(campD8GetSpriteHeight(sprite) / 2.0f);
        sprite->x = 43.0f + ((6.0f + transition->position.valueF[0]) - campD8GetSpriteWidth(sprite) / 2.0f);
        sprite->y = 25.0f + ((18.0f + transition->position.valueF[1]) - campD8GetSpriteHeight(sprite) / 2.0f);
        sprite->alphaCutoff = fade;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
    }
    subPanel->effectFrame++;
    if (subPanel->effectFrame >= 18) {
        subPanel->effectFrame = 0;
        subPanel->drawMode = PARTY_PNL_DRAW_FIGHTING;
    }
}
#pragma pop

/* Measured nd 62 -> 0 with lifetimes on: the initial context and later sprite share a register. */
#pragma push
#pragma opt_lifetimes on
// FUN_0018CE50
void h_permixefcDrawPartyPnlFighting(PartyPnlSubWork* subPanel)
{
    s16 pcId;
    GsTransition* transition;
    GsTransition* gauge;
    void* inheritedGauge; /* 0018d090/0018d17c pass inherited s5 to the ignored context. */
    void** atlas;
    void** pcAtlases;
    s32 filled;
    MaestroRenderNode* sprite; /* 0018cf24/0018cf68/0018cfac inherit s2; assigned at 0018d198. */

    transition = subPanel->allocation;
    pcId = subPanel->pcId;
    if (datGetScenarioMode() != 0) {
        if (pcId == PC_HERO) {
            pcId = 11;
        }
        if (pcId == PC_SHINJIRO_OR_METIS) {
            pcId = 12;
        }
        if (pcId == PC_AIGIS) {
            pcId = 11;
        }
    }
    pcAtlases = &subPanel->resources[5];
    atlas = pcAtlases + pcId;
    campD8DrawSprite(sprite, *atlas, 8,
                 20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    campD8DrawSprite(sprite, *atlas, 7,
                 20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    campD8DrawSprite(sprite, subPanel->resources[1], 6,
                 44.0f + transition->position.valueF[0], 39.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    gauge = subPanel->allocation;
    pcId = subPanel->pcId;
    filled = datGetHp(pcId) * 32 / datGetMaxHp(pcId);
    if (filled != 32) {
        H_Maestro_DrawFilledRect(gauge->depth - 1.0f, 0xffffff00,
                      50.0f + (gauge->position.valueF[0] + (f32)filled),
                      46.0f + gauge->position.valueF[1], 32 - filled, 20);
    }
    campD8DrawSprite(inheritedGauge, subPanel->resources[1], 1,
                 50.0f + gauge->position.valueF[0], 46.0f + gauge->position.valueF[1],
                 gauge->fade, gauge->depth);
    filled = datGetSp(pcId) * 32 / datGetMaxSp(pcId);
    if (filled != 32) {
        H_Maestro_DrawFilledRect(gauge->depth - 3.0f, 0xffffff00,
                      50.0f + (gauge->position.valueF[0] + (f32)filled),
                      51.0f + gauge->position.valueF[1], 32 - filled, 20);
    }
    campD8DrawSprite(inheritedGauge, subPanel->resources[1], 2,
                 50.0f + gauge->position.valueF[0], 51.0f + gauge->position.valueF[1],
                 gauge->fade, gauge->depth - 2.0f);

    sprite = campD8MakeSprite(NULL, subPanel->resources[5], 1);
    sprite->depth = transition->depth - 4.0f;
    sprite->xScale = 4096;
    sprite->yScale = 4096;
    sprite->pivotX = (s16)(s32)(campD8GetSpriteWidth(sprite) / 2.0f);
    sprite->pivotY = (s16)(s32)(campD8GetSpriteHeight(sprite) / 2.0f);
    sprite->angle = 90.0f;
    sprite->x = 10.0f + (32.0f + ((6.0f + transition->position.valueF[0]) - campD8GetSpriteWidth(sprite) / 2.0f));
    sprite->y = 5.0f + (16.0f + ((22.0f + transition->position.valueF[1]) - campD8GetSpriteHeight(sprite) / 2.0f));
    sprite->alphaCutoff = 40;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}
#pragma pop

/* Measured nd 79 -> 0 with lifetimes on: preserve the sprite and gauge local reuse. */
#pragma push
#pragma opt_lifetimes on
// Provisional name: role read from the body and the packet callers (Draws the party panel's sparkle effect (a follower levelled up), then ...)
// FUN_0018D320
void h_permixefcDrawPartyPnlLevelUp(PartyPnlSubWork* work)
{
    MaestroRenderNode* sprite; /* 0018d3f4/0018d438/0018d47c inherit s1; assigned at 0018d6a4. */
    s16 pcId;
    GsTransition* transition;
    GsTransition* gauge;
    void* inheritedGauge; /* 0018d560/0018d64c pass inherited s5 to the ignored context. */
    void** atlas;
    void** pcAtlases;
    s32 filled;
    s32 frame;
    s32 sparkFrame;
    s32 scale;
    s32 fade;

    transition = work->allocation;
    pcId = work->pcId;
    if (datGetScenarioMode() != 0) {
        if (pcId == PC_HERO) {
            pcId = 11;
        }
        if (pcId == PC_SHINJIRO_OR_METIS) {
            pcId = 12;
        }
        if (pcId == PC_AIGIS) {
            pcId = 11;
        }
    }
    pcAtlases = &work->resources[5];
    atlas = pcAtlases + pcId;
    campD8DrawSprite(sprite, *atlas, 6,
                 20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    campD8DrawSprite(sprite, *atlas, 4,
                 20.0f + transition->position.valueF[0], 18.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    campD8DrawSprite(sprite, work->resources[1], 5,
                 44.0f + transition->position.valueF[0], 39.0f + transition->position.valueF[1],
                 transition->fade, transition->depth);
    gauge = work->allocation;
    pcId = work->pcId;
    filled = datGetHp(pcId) * 32 / datGetMaxHp(pcId);
    if (filled != 32) {
        H_Maestro_DrawFilledRect(gauge->depth - 1.0f, 0xffffff00,
                      50.0f + (gauge->position.valueF[0] + (f32)filled),
                      46.0f + gauge->position.valueF[1], 32 - filled, 20);
    }
    campD8DrawSprite(inheritedGauge, work->resources[1], 1,
                 50.0f + gauge->position.valueF[0], 46.0f + gauge->position.valueF[1],
                 gauge->fade, gauge->depth);
    filled = datGetSp(pcId) * 32 / datGetMaxSp(pcId);
    if (filled != 32) {
        H_Maestro_DrawFilledRect(gauge->depth - 3.0f, 0xffffff00,
                      50.0f + (gauge->position.valueF[0] + (f32)filled),
                      51.0f + gauge->position.valueF[1], 32 - filled, 20);
    }
    campD8DrawSprite(inheritedGauge, work->resources[1], 2,
                 50.0f + gauge->position.valueF[0], 51.0f + gauge->position.valueF[1],
                 gauge->fade, gauge->depth - 2.0f);

    frame = work->effectFrame;
    if (frame > 5) {
        frame = 5;
    }
    scale = frame * 4096 / 5;
    fade = 255 - frame * 255 / 5;
    sprite = campD8MakeSprite(NULL, work->resources[4], 0);
    sprite->depth = transition->depth - 4.0f;
    sprite->xScale = scale;
    sprite->yScale = scale;
    sprite->pivotX = (s16)(s32)(campD8GetSpriteWidth(sprite) / 2.0f);
    sprite->pivotY = (s16)(s32)(campD8GetSpriteHeight(sprite) / 2.0f);
    sprite->x = 42.0f + ((22.0f + transition->position.valueF[0]) - campD8GetSpriteWidth(sprite) / 2.0f);
    sprite->y = 27.0f + ((33.0f + transition->position.valueF[1]) - campD8GetSpriteHeight(sprite) / 2.0f);
    sprite->alphaCutoff = fade;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    sparkFrame = work->effectFrame - 5;
    if (sparkFrame >= 0) {
        if (sparkFrame < 5) {
            fade = sparkFrame / 5;
        } else {
            fade = RpRandom() % 153;
        }
    }
    campD8DrawSprite(sprite, work->resources[4], 1,
                 28.0f + transition->position.valueF[0], 22.0f + transition->position.valueF[1],
                 fade, transition->depth - 4.0f);
    sparkFrame = work->effectFrame - 5;
    if (sparkFrame >= 0) {
        if (sparkFrame < 5) {
            fade = sparkFrame / 5;
        } else {
            fade = RpRandom() % 153;
        }
    }
    campD8DrawSprite(sprite, work->resources[4], 2,
                 59.0f + transition->position.valueF[0], 23.0f + transition->position.valueF[1],
                 fade, transition->depth - 4.0f);
    sparkFrame = work->effectFrame - 5;
    if (sparkFrame >= 0) {
        if (sparkFrame < 5) {
            fade = sparkFrame / 5;
        } else {
            fade = RpRandom() % 153;
        }
        campD8DrawSprite(sprite, work->resources[4], 3,
                     21.0f + transition->position.valueF[0], 47.0f + transition->position.valueF[1],
                     fade, transition->depth - 4.0f);
    }
    sparkFrame = work->effectFrame - 5;
    if (sparkFrame >= 0) {
        if (sparkFrame < 5) {
            fade = sparkFrame / 5;
        } else {
            fade = RpRandom() % 153;
        }
    }
    campD8DrawSprite(sprite, work->resources[4], 4,
                 49.0f + transition->position.valueF[0], 43.0f + transition->position.valueF[1],
                 fade, transition->depth - 4.0f);
    sparkFrame = work->effectFrame - 5;
    if (sparkFrame >= 0) {
        if (sparkFrame < 5) {
            fade = sparkFrame / 5;
        } else {
            fade = RpRandom() % 153;
        }
    }
    campD8DrawSprite(sprite, work->resources[4], 5,
                 67.0f + transition->position.valueF[0], 62.0f + transition->position.valueF[1],
                 fade, transition->depth - 4.0f);
    if (++work->effectFrame > 30) {
        work->drawMode = work->resumeDrawMode;
        work->effectFrame = 0;
    }
}
#pragma pop

/* W419 operand-order probes at atlas = pcId*4 + object + 0x3c: pointer,
 * integer-cast, and opt_common_subs-off variants stayed 696/704 nd2; an
 * add-helper variant was 704/704 nd351; retained direct expression. */
/* W419 offset-first integer inline: nd2/object696 -> nd0/object696; window 704. */
/* W389 pragma: opt_dead_assignments off preserves retail alpha load placement across draws in h_permixefcDrawPartyPnlSub (nd 187 -> 0 MATCH). */
#pragma push
#pragma opt_dead_assignments off
/* Draw the party sub panel in its current mode (normal / fight start / fighting / level-up) through the matching
 * h_permixefcDrawPartyPnl* function. */
// FUN_0018DB20
void h_permixefcDrawPartyPnlSub(PartyPnlSubWork* subPanel)
{
    if (h_permixefcStepTransition(subPanel->allocation) != 0 && subPanel->visible != 0)
    {
        switch (subPanel->drawMode)
        {
        case PARTY_PNL_DRAW_NORMAL:
            h_permixefcDrawPartyPnlNormal(subPanel);
            break;
        case PARTY_PNL_DRAW_KNOCKED_OUT:
        {
            void* unused;
            void** atlasBase;
            void** atlas;
            GsTransition* transition;
            s16 pcId;

            transition = subPanel->allocation;
            pcId = subPanel->pcId;

            if (datGetScenarioMode() != 0)
            {
                if (pcId == PC_HERO)
                {
                    pcId = 11;
                }
                if (pcId == PC_SHINJIRO_OR_METIS)
                {
                    pcId = 12;
                }
                if (pcId == PC_AIGIS)
                {
                    pcId = 11;
                }
            }
            atlasBase = &subPanel->resources[5];
            atlas = atlasBase + pcId;
            {
                f32 x;
                f32 y;
                u32 alpha;

                x = transition->position.valueF[0] + 20.0f;
                y = transition->position.valueF[1] + 18.0f;
                alpha = (u8)transition->fade;
                campD8DrawSprite(unused, *atlas, 3, x, y, alpha, transition->depth);
            }
            {
                f32 x;
                f32 y;
                u32 alpha;

                x = transition->position.valueF[0] + 20.0f;
                y = transition->position.valueF[1] + 18.0f;
                alpha = (u8)transition->fade;
                campD8DrawSprite(unused, *atlas, 1, x, y, alpha, transition->depth);
            }
            {
                f32 x;
                f32 y;
                u32 alpha;

                x = transition->position.valueF[0] + 44.0f;
                y = transition->position.valueF[1] + 39.0f;
                alpha = (u8)transition->fade;
                campD8DrawSprite(unused, subPanel->resources[1], 0, x, y, alpha, transition->depth);
            }
            {
                f32 x;
                f32 y;
                u32 alpha;

                x = transition->position.valueF[0] + 50.0f;
                y = transition->position.valueF[1] + 51.0f;
                alpha = (u8)transition->fade;
                campD8DrawSprite(unused, subPanel->resources[1], 3, x, y, alpha, transition->depth);
            }
            {
                f32 x;
                f32 y;
                u32 alpha;

                x = transition->position.valueF[0] + 27.0f;
                y = transition->position.valueF[1] + 22.0f;
                alpha = (u8)transition->fade;
                campD8DrawSprite(unused, subPanel->resources[3], 0, x, y, alpha, transition->depth);
            }
            break;
        }
        case PARTY_PNL_DRAW_LEVEL_UP:
            h_permixefcDrawPartyPnlLevelUp(subPanel);
            break;
        case PARTY_PNL_DRAW_FIGHT_START:
            h_permixefcDrawPartyPnlFightStart(subPanel);
            break;
        case PARTY_PNL_DRAW_FIGHTING:
            h_permixefcDrawPartyPnlFighting(subPanel);
            break;
        default:
            break;
        }
    }
}
#pragma pop

// FUN_0018DDE0
void h_permixefcSetPartyPnlSubMode(KwlnTask* subPanelTask, s32 mode)
{
    PartyPnlSubWork* work = subPanelTask->workData;

    switch (mode)
    {
    case PARTY_PANEL_NORMAL:
        work->drawMode = PARTY_PNL_DRAW_NORMAL;
        break;
    case PARTY_PANEL_FIGHT_START:
        work->drawMode = PARTY_PNL_DRAW_FIGHT_START;
        break;
    case PARTY_PANEL_KNOCKED_OUT:
        work->drawMode = PARTY_PNL_DRAW_KNOCKED_OUT;
        break;
    case PARTY_PANEL_LEVEL_UP:
        work->resumeDrawMode = work->drawMode;
        work->drawMode = PARTY_PNL_DRAW_LEVEL_UP;
        break;
    }
    work->effectFrame = 0;
}

extern s32 printf(const char* format, ...);
static const char sPartyPanelPositionFormat[] = " ## %02d : YPOS = %f ##\n";

/* Measured nd 7 -> 0: load both coordinates before storing the position snapshot. */
#pragma push
#pragma opt_dead_assignments off
/* Update of the party sub panel draw task: set up the transitions for the party members and draw the panel each
 * frame. */
// FUN_0018DE60
void* h_permixefcUpdatePartyPnlSubDrawTask(KwlnTask* task)
{
    PartyPnlSubWork* work = task->workData;
    s32 i;
    s32 partySize;
    s32 index;
    CampPair slide;
    CampPair end;
    CampPair start;

    switch (work->state) {
    case 0:
        work->allocation = h_permixefcAllocTransitions(1);
        work->transitionState = 0;
        work->drawMode = PARTY_PNL_DRAW_NORMAL;
        work->state = 1;
        break;
    case 1:
        partySize = 1;
        for (i = 0; i < 3; i++) {
            if (datGetPartyId(i) != 0) {
                partySize++;
            }
        }
        if (work->index != 0 && datGetPartyId(work->index - 1) == 0) {
            work->transitionState = 0;
            work->allocation->enabled = 0;
        }
        if (work->index == 0) {
            work->pcId = 1;
        } else {
            if (work->pcId != datGetPartyId(work->index - 1)) {
                work->transitionState = 0;
                work->pcId = datGetPartyId(work->index - 1);
            }
        }
        switch (work->transitionState) {
        case 0:
            work->partySize = partySize;
            if (work->pcId != 0) {
                index = work->index;
                end.x = (f32)534;
                switch (partySize) {
                case 1:
                    end.y = 324.0f;
                    break;
                case 2:
                    end.y = 294.0f + (f32)(index * 60);
                    break;
                case 3:
                    end.y = 234.0f + (f32)(index * 60);
                    break;
                case 4:
                    end.y = 195.0f + (f32)(index * 53);
                    break;
                }
                printf(sPartyPanelPositionFormat, index, end.y);
                work->transitionState = 1;
                slide = end;
                slide.x += 300.0f;
                h_permixefcStartTransition(work->allocation, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, slide, end, 0, 0, 110.0f, 0, 10);
            }
            break;
        case 1:
            if (work->allocation->elapsed == work->allocation->end) {
                work->transitionState = 3;
            }
            break;
        case 2:
            work->transitionState = 0;
            break;
        case 3:
            if (partySize != work->partySize) {
                work->partySize = partySize;
                {
                    f32 x = work->allocation->position.valueF[0];
                    f32 y = work->allocation->position.valueF[1];
                    start.x = x;
                    start.y = y;
                }
                index = work->index;
                end.x = (f32)534;
                switch (partySize) {
                case 1:
                    end.y = 324.0f;
                    break;
                case 2:
                    end.y = 294.0f + (f32)(index * 60);
                    break;
                case 3:
                    end.y = 234.0f + (f32)(index * 60);
                    break;
                case 4:
                    end.y = 195.0f + (f32)(index * 53);
                    break;
                }
                printf(sPartyPanelPositionFormat, index, end.y);
                h_permixefcStartTransition(work->allocation, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, end, 0, 0, 110.0f, 0, 10);
            }
            break;
        }
        if (work->transitionState == 1 || work->transitionState == 3) {
            h_permixefcDrawPartyPnlSub(work);
        }
        break;
    }
    return NULL;
}
#pragma pop

// FUN_0018E330
void h_permixefcDestroyPartyPnlSubDrawTask(KwlnTask* task)
{
    PartyPnlSubWork* work = (PartyPnlSubWork*)task->workData;

    if (work->allocation != NULL)
    {
        RwFree(work->allocation);
    }
    work->allocation = NULL;
    RwFree(work);
}

/* Creates one 'h_party_pnl_sub_draw' task for party slot `index`: copies the 0x12 shared sprite sheets into its work
 * block and sets it visible. */
// FUN_0018E390
KwlnTask* h_permixefcCreatePartyPnlSubDrawTask(KwlnTask* parent, s32 index, void* resources)
{
    PartyPnlSubWork* work;
    KwlnTask* task;
    s32 i;

    work = RwCalloc(1, 0x74, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "h_party_pnl_sub_draw", KWLN_PRIO_ETC_DRAW_MINUS_11,
                          h_permixefcUpdatePartyPnlSubDrawTask, h_permixefcDestroyPartyPnlSubDrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    for (i = 0; i < 0x12; i++)
    {
        void** slot = &work->resources[i];
        *slot = ((void**)resources)[i];
    }
    work->visible = 1;
    work->index = index;
    return task;
}

// FUN_0018E490
void h_permixefcSetPartyPnlSubVisible(KwlnTask* subPanelTask, s32 visible)
{
    ((PartyPnlSubWork*)subPanelTask->workData)->visible = visible;
}

// FUN_0018E4A0
void h_permixefcLoadAreaPanelResource(void)
{
    HCdvd* cdvd;
    void* entry;
    u32 size;

    cdvd = H_Cdvd_Request("camp/areapnl.pak", HCDVD_FILEARCHIVE);
    H_Cdvd_ReadSync(cdvd);
    entry = H_Cdvd_ArchiveGetFile(cdvd, 0, &size);
    sMixResource = campD8LoadSpritePackFromMemory(entry);
    do
    {
        campD8UpdateSpritePacks();
    } while (campD8IsSpritePackLoaded(sMixResource) ? 0 : 1);
    H_Cdvd_Destroy(cdvd);
}

// FUN_0018E540
void* h_permixefcUpdateAreaPanelDrawProcTask(KwlnTask* task)
{
    AreaPanelWork* work = (AreaPanelWork*)task->workData;

    switch (work->state)
    {
    case 0:
        work->state = 1;
        break;
    case 1:
        work->atlas = sMixResource;
        work->state = 2;
        break;
    case 2:
        h_permixefcDrawAreaPanel(work);
        break;
    }
    return KWLNTASK_CONTINUE;
}

/* Changes the area-name banner text: slides the previous name out to the right (and fades it), slides the new name in
 * from the left and copies the text into the label buffers; the first call also slides the frame in. */
// FUN_0018E5C0
void h_permixefcSetAreaPanelLabel(KwlnTask* areaPanelTask, const char* areaName)
{
    AreaPanelWork* work = areaPanelTask->workData;
    CampPair departingStart;
    CampPair end;
    CampPair arrivingStart;
    CampPair titleStart;
    f32 travel;
    f32 depth;

    if (work->transitionInitialized != 0) {
        strcpy(work->previousLabel, work->currentLabel);
        end.x = 40.0f;
        end.y = 407.0f;
        departingStart = end;
        travel = 200.0f;
        end.x += travel;
        depth = 100.0f;
        h_permixefcStartTransition(&work->transitions[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, departingStart, end,
                      0, 0, depth, 0, 10);
    } else {
        end.x = 194.0f;
        end.y = 399.0f;
        titleStart = end;
        travel = 200.0f;
        titleStart.x -= travel;
        depth = 100.0f;
        h_permixefcStartTransition(work->transitions, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, titleStart, end,
                      0, 0, depth, 0, 10);
        work->transitionInitialized = 1;
    }
    strcpy(work->currentLabel, areaName);
    end.x = 40.0f;
    end.y = 407.0f;
    arrivingStart = end;
    arrivingStart.x -= travel;
    h_permixefcStartTransition(&work->transitions[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, arrivingStart, end,
                  0, 0, depth, 0, 10);
}

// FUN_0018E7A0
void h_permixefcDestroyAreaPanelDrawProcTask(KwlnTask* task)
{
    AreaPanelWork* work = (AreaPanelWork*)task->workData;

    if (work->cdvd != NULL)
    {
        work->cdvd = NULL;
        H_Cdvd_Destroy(NULL);
    }
    if (work->transitions != NULL)
    {
        RwFree(work->transitions);
    }
    work->transitions = NULL;
    RwFree(work);
}

// FUN_0018E820
KwlnTask* h_permixefcCreateAreaPanelDrawProcTask(KwlnTask* parent)
{
    KwlnTask* task;
    AreaPanelWork* work;

    work = RwCalloc(1, sizeof(*work), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "h_area_panel_draw_proc", KWLN_PRIO_ETC_DRAW_MINUS_11,
                          h_permixefcUpdateAreaPanelDrawProcTask, h_permixefcDestroyAreaPanelDrawProcTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->transitions = h_permixefcAllocTransitions(10);
    work->visible = 1;
    return task;
}

/* Draws the area-name banner: steps its three transition records and draws the frame sprite (record 0) and the
 * current / previous names with frFontDrawText (records 1 and 2) while the banner is visible. */
// FUN_0018E8E0
void h_permixefcDrawAreaPanel(AreaPanelWork* work)
{
    s32 i;
    void* unused;
    GsTransition* transition;

    for (i = 0; i < 3; i++)
    {
        if (h_permixefcStepTransition(&work->transitions[i]) != 0)
        {
            transition = &work->transitions[i];
            if (work->visible != 0)
            {
                switch (i)
                {
                case 0:
                {
                    f32 x;
                    f32 y;

                    campD8DrawSprite(unused, work->atlas, 0, transition->position.valueF[0], transition->position.valueF[1], (u8)transition->fade, transition->depth);
                    x = 21.0f + transition->position.valueF[0] - 174.0f - 27.0f;
                    y = 3.0f + (412.0f + transition->position.valueF[1] - 399.0f);
                    campD8DrawSprite(unused, work->atlas, 2, x, y, (u8)transition->fade, transition->depth);
                    break;
                }
                case 1:
                {
                    u32 alpha;

                    alpha = transition->fade;
                    alpha = 0xff - alpha;
                    frFontDrawText(
                        (s32)((f32)(s32)transition->position.valueF[0] - 10.0f),
                        (s32)transition->position.valueF[1] + 5,
                        transition->depth,
                        alpha | 0xffffff00, 5, 1, work->currentLabel, FRFONT_ALIGN_MIDDLE, 0);
                    break;
                }
                case 2:
                {
                    u32 alpha;

                    alpha = transition->fade;
                    alpha = 0xff - alpha;
                    frFontDrawText(
                        (s32)((f32)(s32)transition->position.valueF[0] - 10.0f),
                        (s32)transition->position.valueF[1] + 5,
                        transition->depth,
                        alpha | 0xffffff00, 5, 1, work->previousLabel, FRFONT_ALIGN_MIDDLE, 0);
                    break;
                }
                }
            }
        }
    }
}

// FUN_0018EB30
void h_permixefcSetAreaPanelVisible(KwlnTask* areaPanelTask, u32 visible)
{
    ((AreaPanelWork*)areaPanelTask->workData)->visible = visible;
}

/* Update task of the escape-message cut-in movie: state 0 formats a battle/cutin/c41_4b0N.cpk path for argument 2-4
 * (the string is not used afterwards), 1 maps the character id (argument) to a movie index 0-8 and creates the
 * Maestro movie task, 2 waits for it and pauses it at frame 0x32, 3 waits for the start request, 4 unpauses it, 5
 * plays it (holding at frame 0x32 until released) and stops when the movie task ends. */
// FUN_0018EB40
void* h_permixefcUpdateBtlEscEfectDrawTask(KwlnTask* task)
{
    BtlEscEfectWork* work = (BtlEscEfectWork*)task->workData;
    char path[264];
    MaestroStreamDimensions dimensions;
    u32 mode;

    kwlnGetMainCamera();
    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 1);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(10, 5);
    mode = work->mode;
    switch (mode)
    {
    case BTLESC_PICK_FILE:
        switch (work->arg)
        {
        case PC_YUKARI:
            sprintf(path, (const char*)"battle/cutin/c41_4b00.cpk");
            break;
        case PC_AIGIS:
            sprintf(path, (const char*)"battle/cutin/c41_4b01.cpk");
            break;
        case PC_MITSURU:
            sprintf(path, (const char*)"battle/cutin/c41_4b02.cpk");
            break;
        case PC_JUNPEI:
            sprintf(path, (const char*)"battle/cutin/c41_4b03.cpk");
            break;
        case PC_AKIHIKO:
            sprintf(path, (const char*)"battle/cutin/c41_4b04.cpk");
            break;
        case PC_KEN:
            sprintf(path, (const char*)"battle/cutin/c41_4b05.cpk");
            break;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() != 0)
            {
                sprintf(path, (const char*)"battle/cutin/c41_4b08.cpk");
            }
            else
            {
                sprintf(path, (const char*)"battle/cutin/c41_4b06.cpk");
            }
            break;
        case PC_KOROMARU:
            sprintf(path, (const char*)"battle/cutin/c41_4b07.cpk");
            break;
        case 0:
        case PC_HERO:
        case PC_FUUKA:
        default:
            sprintf(path, (const char*)"battle/cutin/c41_4b00.cpk");
            break;
        }
        work->mode = BTLESC_CREATE_MOVIE;
        break;
    case BTLESC_CREATE_MOVIE:
        dimensions.values[0] = 0x29;
        dimensions.values[1] = 4;
        dimensions.values[2] = 0xb;
        switch (work->arg)
        {
        case PC_YUKARI:
            dimensions.values[3] = 0;
            break;
        case PC_AIGIS:
            dimensions.values[3] = 1;
            break;
        case PC_MITSURU:
            dimensions.values[3] = 2;
            break;
        case PC_JUNPEI:
            dimensions.values[3] = 3;
            break;
        case PC_AKIHIKO:
            dimensions.values[3] = 4;
            break;
        case PC_KEN:
            dimensions.values[3] = 5;
            break;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() != 0)
            {
                dimensions.values[3] = 8;
            }
            else
            {
                dimensions.values[3] = 6;
            }
            break;
        case PC_KOROMARU:
            dimensions.values[3] = 7;
            break;
        case 0:
        case PC_HERO:
        case PC_FUUKA:
        default:
            dimensions.values[3] = 0;
            break;
        }
        work->childTask = H_Maestro_CreateBattleCutInPlayerTask(task, dimensions);
        work->mode = BTLESC_WAIT_LOADED;
        break;
    case BTLESC_WAIT_LOADED:
        if (H_Maestro_IsCutInLoaded(work->childTask) != 0)
        {
            H_Maestro_SetCutInHoldFrame(work->childTask, 0x32);
            work->mode = BTLESC_READY;
        }
        break;
    case BTLESC_READY:
        break;
    case BTLESC_GO:
        H_Maestro_StartCutIn(work->childTask);
        work->mode = BTLESC_PLAYING;
        break;
    case BTLESC_PLAYING:
        if (work->frame >= 0x32)
        {
            if (work->release != 0)
            {
                work->frame = work->frame + 1;
                H_Maestro_ReleaseCutInHold(work->childTask);
            }
        }
        else
        {
            work->frame = work->frame + 1;
        }
        if (kwlnTaskGetState(work->childTask) == KWLNTASK_STATE_DESTROY)
        {
            return KWLNTASK_STOP;
        }
        break;
    default:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0018EF60
void h_permixefcDestroyBtlEscEfectDrawTask(KwlnTask* task)
{
    BtlEscEfectWork* work = (BtlEscEfectWork*)task->workData;

    if (work->cdvd != NULL)
    {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    RwFree(work);
}

// FUN_0018EFB0
KwlnTask* h_permixefcCreateBtlEscEfectDrawTask(KwlnTask* parent, s32 mode)
{
    BtlEscEfectWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(*work), 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "H_BtlEscEfectDraw",
                                          h_permixefcUpdateBtlEscEfectDrawTask,
                                          h_permixefcDestroyBtlEscEfectDrawTask, work);
    if (task == NULL)
    {
        return NULL;
    }
    work->arg = mode;
    return task;
}

// FUN_0018F060
u32 h_permixefcIsBtlEscEfectReady(KwlnTask* voiceMovie)
{
    return ((BtlEscEfectWork*)voiceMovie->workData)->mode == BTLESC_READY;
}

// FUN_0018F080
void h_permixefcStartBtlEscEfect(KwlnTask* voiceMovie)
{
    ((BtlEscEfectWork*)voiceMovie->workData)->mode = BTLESC_GO;
}

// Provisional name: role read from the body and the packet callers (Frame count (63) at which the escape-message movie's wait packet ends)
// FUN_0018F0A0
u32 h_permixefcGetBtlEscEfectEndFrame(KwlnTask* voiceMovie)
{
    return 0x3f;
}

// FUN_0018F0B0
u32 h_permixefcGetBtlEscEfectFrame(KwlnTask* voiceMovie)
{
    return ((BtlEscEfectWork*)voiceMovie->workData)->frame;
}

// FUN_0018F0C0
u32 h_permixefcIsBtlEscEfectHeld(KwlnTask* voiceMovie)
{
    return ((BtlEscEfectWork*)voiceMovie->workData)->frame > 0x31;
}

// FUN_0018F0E0
void h_permixefcReleaseBtlEscEfect(KwlnTask* voiceMovie)
{
    ((BtlEscEfectWork*)voiceMovie->workData)->release = 1;
}


