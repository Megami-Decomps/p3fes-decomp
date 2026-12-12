#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "Main/Battle/Panel/op_title.h"
#include "h_pad.h"
#include "include_asm.h"
#include "libm.h"
#include "Yajima/y_misc.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/k_support.h"
#include "Kosaka/k_draw.h"
#include "Graphics/Model/mdlFile.h"
#include "Graphics/Model/mdlFldCharIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "temporary.h"
#include "Yajima/y_misc_internal.h"
#include "Yajima/y_misc_callees.h"
#include "Scene/mt_scene.h"
#include "Script/scrScriptProcess.h"
#include "h_fade.h"
#include "Kosaka/Field/k_field.h"
#include "rw/rprandom.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "uttmx.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "g_flags.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/g_data.h"
#include "Main/datSkill.h"
#include "Yajima/y_stparts.h"
#include "h_permixefc.h"
#include "h_cdvd.h"
#include "Yajima/y_lmap.h"
#include "h_sfd_async.h"
#include "h_snd.h"
#include "h_cutin.h"
#include "Yajima/y_timeLimit.h"
#include "Main/Social/gc_model.h"
#include "GameIds/skillIds.h"
#include "pcId.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "h_cdvdFiles.h"
#include "hsndIds.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "Scene/resrcManager.h"
/* Sprite cell table of the member screen: frame, then screen position (0x38 rows of 6 bytes). */
typedef struct YMapSpriteCell {
    s8 frame;
    s16 x;
    s16 y;
} YMapSpriteCell;
static YMapSpriteCell sMapSpriteCells[0x38] = {
    {0, 0, 0}, {1, 31, 85}, {2, 84, 85}, {3, 182, 313},
    {-1, 0, 0}, {5, 272, 146}, {6, 188, 130}, {7, 19, 134},
    {8, 272, 146}, {9, 79, 153}, {-1, 0, 0}, {11, 296, 146},
    {12, 296, 293}, {13, 296, 147}, {13, 296, 257}, {15, 0, 0},
    {16, 0, 0}, {17, 0, 0}, {18, 0, 0}, {19, 0, 0},
    {20, 0, 0}, {21, 0, 0}, {22, 0, 0}, {23, 0, 0},
    {24, 0, 0}, {25, 264, 134}, {26, 264, 134}, {-1, 0, 0},
    {28, 320, 355}, {29, 320, 355}, {30, 321, 371}, {31, 320, 355},
    {32, 336, 355}, {33, 340, 376}, {34, 336, 415}, {35, 336, 359},
    {-1, 0, 0}, {37, 272, 146}, {38, 19, 134}, {-1, 0, 0},
    {40, 0, 0}, {41, 0, 0}, {42, 0, 0}, {43, 0, 0},
    {44, 0, 0}, {45, 0, 0}, {46, 0, 0}, {47, 0, 0},
    {48, 0, 0}, {49, 0, 0}, {50, 264, 134}, {-1, 0, 0},
    {52, 39, 146}, {53, 39, 146}, {54, 216, 153}, {55, 39, 146},
};
static const RwV3d sUnitUpAxis = {0.0f, 1.0f, 0.0f};
static const s32 sProbeRadiusByType[4] = {3, 3, 3, 0};
static const s32 sSlotListYOffset[6] = {161, 129, 97, 65, 33, 1};
typedef struct YajimaPackedRow {
    u8 pad[0x8c0];
    YajimaVec2 value;
} __attribute__((packed)) YajimaPackedRow;
typedef struct YajimaPackedEntry {
    u8 pad[0x8d8];
    s8 counter;
    u8 pad_8d9[0xe];
    s8 delay;
} __attribute__((packed)) YajimaPackedEntry;
typedef struct YPositionWork {
    u8 pad_000[4];
    MaestroBlobNode* resource;
    u8 pad_008[0xe6];
    s16 counter0;
    u8 pad_0f0[4];
    s16 counter1;
} YPositionWork;
typedef int (*code)(...);

/* FUSION_EXACT_PROTOS */
u16 datGetEquipmentId(s16 pcId, s32 equipmentIdx);
s32 Y_Misc_SeqExitMap(void);
s32 Y_Misc_SeqCheckMap(void);
void Y_Misc_SetSmapDrawFixedPosition(KwlnTask *task, u8 value);

/* FUSION_GLOBALS */
extern KwlnTask *gSmapTask;
YStratumCfg* gYStratumCfg;
u32 gFldObjects;
/* Prototypes for the callees of the script bindings and the combine-effect player. */
void Y_Misc_SeqCallMap(s32 isRestored, void* seqData);
void Y_Misc_SetSmapDrawVisible(KwlnTask *task, u8 value);
void Y_Misc_SetFollowerMode(char slot, u8 value);
/* FUSION_PROTOS */
#include "sce/eeregs.h"
#include "Kosaka/k_assert.h"

/* Retail views of FldEvent_HasLineOfSight, K_FldFrame_AddMovePoint and K_FldFrame_AddTurnPoint (config/retail_view_allowlist.txt): this unit passes the position by value (a
 * by-value RwV3d is passed by address on this ABI); the functions are defined over a `const RwV3d*` (k_event.h, k_fldFrame.h). Block-scope declarations
 * below, because one unit cannot carry both under one name. */


extern f32 datPsModelGetStartAnimation(u32 group,u32 personaId);
extern void pscModelScreenPos(s32 unused,const f32 *source,f32 scale,void *viewport);
f32 datPsModelGetScale(u32 group, u32 personaId);
f32 datPsModelGetOffsetX(u32 group, u32 personaId);
f32 datPsModelGetOffsetY(u32 group, u32 personaId);
f32 datPsModelGetOffsetZ(u32 group, u32 personaId);

/* declarations hoisted from between function bodies */
extern f32 sqrtf(f32 value);
static const YStratumCfgEntry sStratumCfgEntryTable[30] = {
    {1, 0, 1}, {1, 0, 5}, {1, 0, 10}, {1, 0, 14}, {2, 0, 25},
    {2, 0, 36}, {2, 0, 47}, {2, 0, 59}, {3, 0, 72}, {3, 0, 85},
    {3, 0, 98}, {3, 0, 110}, {4, 0, 122}, {4, 0, 135}, {4, 0, 146},
    {4, 0, 160}, {5, 0, 171}, {5, 0, 180}, {5, 0, 190}, {5, 0, 201},
    {5, 0, 211}, {6, 0, 220}, {6, 0, 228}, {6, 0, 236}, {6, 0, 244},
    {6, 0, 252}, {6, 0, 258}, {6, 0, 262}, {0, 0, 0}, {0, 0, 0},
};
static const YUnitFxConfig sUnitFxConfigs[4] = {
    {300.0f, 300.0f, 30.0f, 164.0f, 30, 60, 60, 60, 20, 0},
    {450.0f, 750.0f, 40.0f, 164.0f, 30, 60, 60, 60, 20, 0},
    {300.0f, 300.0f, 30.0f, 164.0f, 30, 60, 60, 60, 20, 0},
    {600.0f, 750.0f, 40.0f, 164.0f, 30, 60, 60, 60, 20, 0},
};
static const s32 sAcceptedValueLists[4][10] = {
    {15, 31, -1, 0, 0, 0, 0, 0, 0, 0},
    {0, -1, 0, 0, 0, 0, 0, 0, 0, 0},
    {4, 5, 6, 7, 12, 13, 14, 15, 29, -1},
    {0, -1, 0, 0, 0, 0, 0, 0, 0, 0},
};


extern f32 Y_Misc_EaseValue(s8 type, s16 from, s16 to, s16 time, s16 duration);
extern void K_FldFrame_ClearMovePoints(KwlnTask* task);
extern s32 K_FldFrame_GetMovePointCount(KwlnTask* task);
extern void K_FldFrame_SetMovePathMode(KwlnTask* task, s32 mode);
extern void K_FldFrame_SetMoveTurnMode(KwlnTask* task, s32 turnFrames);
extern void K_FldFrame_SetMoverUpdateMode(KwlnTask* task, s32 mode);
extern RwV3d K_FldDungeon_GetCellMarkerPos(u16 x, u16 y);









extern void Y_Misc_SetSmapDrawVisible(KwlnTask *task, u8 value);
extern void Y_Misc_SetSmapDrawVisible(KwlnTask *task, u8 value);

char Y_Misc_CountMemberBadStatuses(char slot);
void* Y_Misc_UpdateTreasureFreeProcTask(KwlnTask* task);
u32 Y_StParts_PlanEneRoute(char slot, char goalX, char goalY, YVec3f goalPos, char startX, char startY);
u32 Y_TimeLimit_CreateMNameEntryTask(void);
u32 Y_TimeLimit_IsMNameEntryDone(void);
void Y_Misc_CheckFollowerChestSight(char slot);
void Y_Misc_SetFollowerMode(char slot, u8 value);
void Y_StParts_UpdateIconVertices(KwlnTask *task, float angle);
void Y_TimeLimit_DrawClock(void);
void Y_TimeLimit_UpdateCountdown(void);
void yTimeLimitDrawScaledSprite(u32 frame,float x,float y,float scaleX,float scaleY,u8 alpha,int centered);
void yTimeLimitReset(void);
char Y_Misc_CountMemberBadStatuses(char slot);
void* Y_Misc_UpdateTreasureFreeProcTask(KwlnTask* task);
u32 Y_TimeLimit_CreateMNameEntryTask(void);
u32 Y_TimeLimit_IsMNameEntryDone(void);
void Y_Misc_CheckFollowerChestSight(char slot);
void Y_Misc_SetFollowerMode(char slot, u8 value);
void Y_StParts_UpdateIconVertices(KwlnTask *task, float angle);
void Y_TimeLimit_DrawClock(void);
void Y_TimeLimit_UpdateCountdown(void);
void yTimeLimitDrawScaledSprite(u32 frame,float x,float y,float scaleX,float scaleY,u8 alpha,int centered);
void yTimeLimitReset(void);
#pragma push
#pragma opt_loop_invariants on
/* measured opt_loop_invariants: off nd11/obj308, on nd10/obj308; retained */
/* W420 negative: fVar declaration/parameter-alias probes stayed nd10/object308/window320/rate0.032468; u16 probe nd15/object308/window320/rate0.048701 versus baseline nd10/object308/window320/rate0.032468; reverted. */

#pragma opt_loop_invariants off
#pragma pop

#pragma push
#pragma opt_loop_invariants on
/* measured opt_loop_invariants: off nd51/obj452, on nd49/obj452; retained */
/* W420 negative: typed FUN_004bdde0_fcl probe nd174/object460/window464/rate0.378261; 3-argument alias probe nd161/object456/window464/rate0.353070 versus baseline nd49/object452/window464/rate0.108407; reverted. */

#pragma opt_loop_invariants off
#pragma pop

#pragma push
/* measured opt_loop_invariants: off MISMATCH nd24/obj80, on MATCH nd0/obj80; retained */

#pragma opt_loop_invariants on
#pragma opt_loop_invariants off
#pragma pop


#pragma push
/* measured opt_loop_invariants: off MISMATCH nd33/obj452, on MATCH nd0/obj452; retained */





#pragma opt_loop_invariants on
#pragma opt_loop_invariants off
#pragma pop

/* Measured: loop-invariant optimization reproduces the two UV store address additions (nd 2 -> 0). */
#pragma push
#pragma opt_loop_invariants on
#pragma pop

/* W420 negative: post-match declaration/callback-order probes stayed nd7/object448/window448/rate0.015625; pointer declaration nd11/object448/window448/rate0.024554; third local placement nd8/object448/window448/rate0.017857; while spelling grew nd86/object456/window448/rate0.188596; reverted. */


#pragma push
#pragma opt_loop_invariants on
#pragma pop

/* W327 measured: opt_loop_invariants on reduces normalized_diff 574 -> 566 (object 896/896 -> 872/896). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants reset

/* measured typed globals: 6780/6768; opt_dead_assignments off: 6764/6768 nd5016; + opt_lifetimes on: 6764/6768 nd5012; retained */
#pragma opt_dead_assignments off
#pragma opt_lifetimes on
#pragma opt_lifetimes reset
#pragma opt_dead_assignments reset
/* W327 measured: opt_common_subs off reduces normalized_diff 240 -> 218 (object 360/368 -> 364/368). */
/* W409 measured: baseline NONMATCHING 364/368 nd218; missing helper call plus int loop cleanup 352/368 nd214. */
#pragma opt_common_subs off
#pragma opt_common_subs reset

/* W212: first divergence is the prologue_y2 (ours 0xc0-byte frame, retail 0xb0),
 * followed by different nested-loop induction lifetimes.  Y_Misc_FindSmapStairsEntrance has a
 * grid scan but no per-cell allocation/update body, so its template is not transferable. */
/* W327 measured: opt_loop_invariants on reduces normalized_diff 2541 -> 2533 (object 3304/3536 -> 3328/3536). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants reset

/*
 * The retail routine keeps collision positions as contiguous three-float
 * temporaries before deriving grid coordinates and distance checks.
 * Reconstruct those aggregate copies here so all vector components remain
 * live across helper calls instead of being eliminated as unrelated scalars.
 */
/* W327 measured: opt_loop_invariants on reduces normalized_diff 1890 -> 1837 (object 2468/2528 -> 2468/2528). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants reset

typedef int (*code)(...);
typedef u8 bool;

#ifndef SQRT
#define SQRT(x) sqrtf(x)
#endif













/* W212: first divergence is offset 216 after an exact prefix; the residual begins with
 * retail retaining the divided float in $f2 while this build puts it in $f0.  The
 * yTimeLimitDrawScaledSprite template shares calls but not this straight-line float lifetime shape. */
#pragma push
/* W373 singles base 345/684; loop 345/684; common 496/744; life 345/684; propagation 441/656; strength 345/684; dead 324/680. */
#pragma opt_dead_assignments off
#pragma opt_dead_assignments reset

#pragma opt_loop_invariants on
#pragma opt_loop_invariants off
#pragma pop

typedef struct {
  s16 x;
  s16 y;
  s16 previousX;
  s16 previousY;
} YRuntimePathNode;

typedef struct {
  u8 state;
  u8 pad_001[0xf7];
  u8 x;
  u8 y;
  u8 pad_0fa[9];
  u8 targetX;
  u8 targetY;
  u8 pad_105[0x107];
  s32 openCount;
  YRuntimePathNode nodes[256];
  u32 openNodes[256];
} YRuntimePathWork;

#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
/* W373 singles base 223/416; loop 223/416; common 217/416; life 223/416; propagation 223/416; strength 223/416; dead 223/416. */
#pragma pop
#pragma opt_common_subs reset
#pragma push
#pragma opt_loop_invariants on
/* Y_UnitRow_IsActive's test on a controller's own unit.  It takes the work so that the unit index is read inside the test: retail clears
   the flag before it loads `work->unitIndex` and shares the scaled index with the statement after the test (0x0044c654 in
   Y_StParts_UpdateEnePursuitMode; also Y_StParts_UpdateEneThinkProcTask and Y_StParts_UpdateEneEngageMode).  A slot or row argument is evaluated before the flag is cleared. */
static inline s32 Y_UnitCtl_IsUnitActive(YUnitCtlWork *work)
{
    return (gFldUnitsEc[work->unitIndex].genusBase != NULL && gFldUnitsEc[work->unitIndex].resrc != NULL) ? 1 : 0;
}

#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma pop

#pragma opt_loop_invariants reset
#pragma push
#pragma opt_loop_invariants on
#pragma pop

#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#undef fStack_220
#undef fStack_210
#undef fStack_200
#undef fStack_1f0
#undef fStack_1e0
#undef fStack_1d0
#undef fStack_1c0
#undef fStack_1b0
#undef fStack_1a0
#undef fStack_190
#undef fStack_180
#undef fStack_170
#undef fStack_160
#undef fStack_150
#undef fStack_140
#undef fStack_130
#undef fStack_120
#undef fStack_110
#undef fStack_100
#undef fStack_f0
#undef fStack_e0
#undef fStack_d0
#undef fStack_c0
#undef fStack_b0
#undef fStack_a0
#undef fStack_90
#undef fStack_80
#undef uStack_70
#undef uStack_60
#undef fStack_50
#undef fStack_40
#undef auStack_30
#undef auStack_20
#undef afStack_10

#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
/* W373 singles base 3602/4976; loop 3602/4976; common 3660/5136; life 3607/4976; propagation 3576/4976; strength 3602/4976; dead 3491/4972; pair propagation+dead 3576/4976. */
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_dead_assignments reset
#pragma push
/* W380 measured Y_Misc_UpdateFollowerReport: pre-closure 1524/967; loop_invariants on 1524/967 (window 1648). Restores a setting lost when a leaked file-scope pragma was closed. */
#pragma opt_loop_invariants on
#pragma pop
#pragma opt_loop_invariants reset

#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma push
/* W373 singles base 348/536; loop 348/536; common 410/592; life 348/536; propagation 259/552; strength 348/536; dead 259/552; pair propagation+dead 259/552. */
#pragma opt_propagation off
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_propagation reset
#pragma opt_dead_assignments reset
#pragma push
#pragma opt_loop_invariants on
/* W420 negative: declaration permutations stayed nd17/object436/window448/rate0.038991; player-character probe nd279/object444/window448/rate0.628378 versus baseline nd17/object436/window448/rate0.038991; reverted. */
#pragma pop
#pragma push
#pragma opt_loop_invariants on
#pragma pop
/* Y_StParts_UpdateStratumPartsProcTask is the 49-state member-screen task (45,216 bytes).  What its byte-exact form needed beyond typing every state:
   - `opt_lifetimes on`: retail keeps `sprite`, `done` and the loop counters in a different register per use (sprite and done share $s2
     in case 39), and the per-case declaration orders follow from that;
   - the 1-based `selected` id kept as the s8 it is read as, with `selected - 1` written at each use (cases 35 and 44);
   - one assignment for the three equal colour channels of case 26, the file size passed as an int in case 2, the centring term spelled
     `* 0x20` in case 44's column call as in cases 31 to 34, and case 44's row cells assigned inside the loop as case 35 does. */
#pragma push
/* measured: Y_StParts_UpdateStratumPartsProcTask with either one off (tools/fnalign.py edit instructions): opt_loop_invariants 2,318 (17 words long),
   opt_lifetimes 424; with both, 0.  opt_propagation is on by default in this build (`reset` measures 0; `off` 3,240 and a 0x240
   frame against retail's 0x1F0), so the explicit `on` an earlier revision carried is gone. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0043CA30
void* Y_StParts_UpdateStratumPartsProcTask(KwlnTask* task)
{
    YMapMemberWork* work;
    u32 fileSize;
    s32 i;
    s32 k;
    s32 j;
    u32 alpha;
    s16 stepStart;
    s16 stepEnd;
    s8 count;
    s8 done;
    YMapSpriteCell *cell;
    MaestroRenderNode* sprite;
    RwRaster* raster;
    YajimaVec2 position;
    s8 last;

    work = task->workData;
    switch (work->state)
    {
    case 0:
        work->archive = H_Cdvd_Request("stratum/stratum_dat", 1);
        work->state = 1;
        /* fallthrough */
    case 1:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0)
        {
            if (work->reuseCfg == 0)
            {
                Y_StParts_InitStratumCfg();
                work->file = H_Cdvd_Request("field/script/village.bf", 0);
                gYStratumCfg->screenMode = work->mode;
                work->state = 2;
                K_Scene_SetFieldResVisible(0, 0);
            }
            else
            {
                work->state = 4;
                if (work->mode == 0)
                {
                    work->state = 6;
                }
            }
        }
    default:
        break;
    case Y_STRATUM_START_CONFIG_SCRIPT:
        if (H_Cdvd_IsFileLoaded(work->file) != 0)
        {
            /* The size goes in as an int at both calls: retail loads it ahead of the plain arguments (0x0043cb60,
             * 0x0043cb90), as the script loads of k_unit.c and k_dungeon.c do. */
            work->scriptMemory = RwCalloc(1, (s32)work->file->fileSize, rwMEMHINTDUR_GLOBAL);
            work->scriptSize = work->file->fileSize;
            memcpy(work->scriptMemory, work->file->fileMemory, (s32)work->file->fileSize);
            work->scriptTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, work->scriptMemory, work->scriptSize, 0);
            if (work->file != NULL)
            {
                H_Cdvd_Destroy(work->file);
                work->file = NULL;
            }
            work->state = 3;
        }
        break;
    case Y_STRATUM_WAIT_CONFIG_SCRIPT:
        if (kwlnTaskExists(work->scriptTask) == 0)
        {
            work->state = 4;
            if (work->mode == 0)
            {
                work->state = 6;
            }
        }
        break;
    case Y_STRATUM_LOAD_TERMINAL:
        work->spriteSet = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, YSTRATUM_DAT_TERMINAL, &fileSize));
        work->state = 5;
        break;
    case Y_STRATUM_CREATE_TERMINAL_SPRITES:
    {
        s32 n;
            if (campD8IsSpritePackLoaded((void*)work->spriteSet) == 1)
            {
                for (i = 0; i < 0x38; i++)
                {
                    if (sMapSpriteCells[i].frame != -1)
                    {
                        work->sprite[i] = campD8MakeSprite(NULL, work->spriteSet, sMapSpriteCells[i].frame);
                        work->sprite[i]->alphaCutoff = 0xff;
                        work->sprite[i]->x = (f32)sMapSpriteCells[i].x;
                        work->sprite[i]->y = (f32)sMapSpriteCells[i].y;
                        work->sprite[i]->depth = 3.0f;
                    }
                }
                for (n = 0; n < 6; n++)
                {
                    work->extra[n] = campD8MakeSprite(NULL, work->spriteSet, 0x1c);
                    work->extra[n]->alphaCutoff = 0xff;
                    work->pair[n].b = 0;
                    work->pair[n].a = 0x14;
                    work->delay[n] = gYStratumCfg->tabDelayStep * n;
                }
                work->state = 8;
            }
            break;
    }
    case Y_STRATUM_LOAD_FONT:
        work->spriteSet2 = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, YSTRATUM_DAT_FONT, &fileSize));
        work->state = 9;
        break;
    case Y_STRATUM_WAIT_FONT:
        if (campD8IsSpritePackLoaded((void*)work->spriteSet2) == 1)
        {
            work->state = 0xa;
        }
        break;
    case Y_STRATUM_LOAD_BLOCK:
    {
            work->spriteSet = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, YSTRATUM_DAT_BLOCK, &fileSize));
            work->state = 7;
            break;
    }
    case Y_STRATUM_WAIT_BLOCK:
    {
            if (campD8IsSpritePackLoaded((void*)work->spriteSet) == 1)
            {
                work->state = 0xa;
            }
            break;
    }
    case Y_STRATUM_ADVANCE_TO_TEXTURE_REQUESTS:
    {
            work->state = 0xb;
            break;
    }
    case Y_STRATUM_REQUEST_TEXTURES:
    {
            work->request[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile1.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1cd);
            work->request[1] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile2.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1ce);
            work->request[2] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile3.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1cf);
            work->request[3] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile4.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1d0);
            work->request[4] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile5.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1d1);
            work->request[5] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile6.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1d2);
            work->request[6] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile1u.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1d4);
            work->request[7] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile2u.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1d5);
            work->request[8] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile3u.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1d6);
            work->request[9] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile4u.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1d7);
            work->request[10] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/tile5u.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1d8);
            work->request[11] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/bg1.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1da);
            work->request[12] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "stratum/f_tar1.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL, __FILE__, 0x1db);
            work->state = 0xc;
            /* fallthrough */
    }
    case Y_STRATUM_TAKE_TILE1:
    {
        u32 ready;
        work->textureA[0] = hsfdAsyncTakeResult(work->request[0], &ready, 0);
        if (ready != 0)
        {
            work->state = 0xd;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE2:
    {
        u32 ready;
        work->textureA[1] = hsfdAsyncTakeResult(work->request[1], &ready, 0);
        if (ready != 0)
        {
            work->state = 0xe;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE3:
    {
        u32 ready;
        work->textureA[2] = hsfdAsyncTakeResult(work->request[2], &ready, 0);
        if (ready != 0)
        {
            work->state = 0xf;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE4:
    {
        u32 ready;
        work->textureA[3] = hsfdAsyncTakeResult(work->request[3], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x10;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE5:
    {
        u32 ready;
        work->textureA[4] = hsfdAsyncTakeResult(work->request[4], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x11;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE6:
    {
        u32 ready;
        work->textureA[5] = hsfdAsyncTakeResult(work->request[5], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x12;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE1U:
    {
        u32 ready;
        work->textureB[0] = hsfdAsyncTakeResult(work->request[6], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x13;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE2U:
    {
        u32 ready;
        work->textureB[1] = hsfdAsyncTakeResult(work->request[7], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x14;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE3U:
    {
        u32 ready;
        work->textureB[2] = hsfdAsyncTakeResult(work->request[8], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x15;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE4U:
    {
        u32 ready;
        work->textureB[3] = hsfdAsyncTakeResult(work->request[9], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x16;
        }
        break;
    }
    case Y_STRATUM_TAKE_TILE5U:
    {
        u32 ready;
        work->textureB[4] = hsfdAsyncTakeResult(work->request[10], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x17;
        }
        break;
    }
    case Y_STRATUM_TAKE_BG1:
    {
        u32 ready;
        work->textureC[0] = hsfdAsyncTakeResult(work->request[11], &ready, 0);
        if (ready != 0)
        {
            work->state = 0x18;
        }
        break;
    }
    case Y_STRATUM_TAKE_F_TAR1:
    {
        u32 ready;
        work->textureC[1] = hsfdAsyncTakeResult(work->request[12], &ready, 0);
        if (ready != 0)
        {
            H_Cdvd_Destroy(work->archive);
            work->state = 0x1a;
        }
        break;
    }
    case Y_STRATUM_CREATE_TMX_TASKS:
    {
        s8 last;
        s32 m;
        s32 i;
        s32 n;
        RwRaster* raster;
            for (i = 0; i < 6; i++)
            {
                raster = work->textureA[i]->raster;
                /* one load, two stores (retail loads raster->height/width once and stores size, then rect) */
                work->rect.height = work->size.height = raster->height;
                work->rect.width = work->size.width = raster->width;
                work->pos[i] = Y_Misc_GetCenteredOffset(1, 0x280, 0x280, work->size.width, work->size.height);
            }
            for (k = 0; k < 5; k++)
            {
                raster = work->textureB[k]->raster;
                work->rect2.height = raster->height;
                work->rect2.width = raster->width;
            }
            work->pos3[0].y = 0.0f;
            work->pos3[0].x = 0.0f;
            work->pos3[1].x = 350.0f - (f32)((1 - work->mode) << 6);
            work->pos3[1].y = 0.0f;
            work->color3[0].a = 0;
            work->color3[1].a = 0xff;
            for (m = 0; m < 2; m++)
            {
                raster = work->textureC[m]->raster;
                /* One value into three channels: retail forms the colour's address before any of the three stores and
                 * stores b, g, r (the innermost assignment first); three statements store first and form it later. */
                work->color3[m].r = work->color3[m].g = work->color3[m].b = 0xff;
                work->cursorRect[m].height = raster->height;
                work->cursorRect[m].width = raster->width;
                work->handle3[m] = Y_Misc_CreateTmxDispExProcTaskAutoPriority(task, work->textureC[m], work->pos3[m], work->color3[m], 15.0f,
                                                &work->cursorRect[m], &work->cursorRect[m], 2);
                Y_Misc_SetTmxDispHidden(work->handle3[m], 1);
                Y_Misc_SetTmxDispRenderMode(work->handle3[m], 1);
            }
            if (gYStratumCfg->slotCount < 6)
            {
                Y_Misc_SetTmxDispHidden(work->handle3[1], 1);
            }
            Y_Misc_SetTmxDispSize(640.0f, 448.0f, work->handle3[0]);
            Y_Misc_SetTmxDispSize(256.0f, 448.0f, work->handle3[1]);
            for (m = 0; m < 6; m++)
            {
                /* as above: address first (`addiu $v1,$a1,0x2B4`), then g, b, r */
                work->color[m].r = work->color[m].b = work->color[m].g = 0xff;
                work->color[m].a = 0;
                work->handle[m] = Y_Misc_CreateTmxDispExProcTask(task, work->textureA[m], work->pos[m], work->color[m], (f32)(8 - m),
                                               &work->size, &work->rect, 1);
                Y_Misc_SetTmxDispHidden(work->handle[m], 1);
            }
            last = (s8)(gYStratumCfg->slotCount - 1);
            for (n = 0; n < gYStratumCfg->slotCount; n++)
            {
                work->pos[n].x = (f32)(work->rect.width / 2 + 0x15e);
                work->pos[n].y = (f32)(work->rect.height / 2 + sSlotListYOffset[last] + ((last - n) << 6));
                Y_Misc_SetTmxDispPosition(work->handle[n], work->pos[n]);
                Y_Misc_SetTmxDispColor(work->handle[n], 0xff, 0xff, 0xff, 0xff);
                Y_Misc_SetTmxDispHidden(work->handle[n], 1);
            }
            for (j = 0; j < 5; j++)
            {
                /* as above: the three channel addresses ($s2, $s6, $s1) are formed before the stores g, b, r */
                work->color2[j].r = work->color2[j].b = work->color2[j].g = 0xff;
                work->color2[j].a = 0;
                work->handle2[j] = Y_Misc_CreateTmxDispExProcTaskAutoPriority(task, work->textureB[j], work->pos[j], work->color2[j], 1.0f,
                                                &work->rect2, &work->rect2, 2);
                Y_Misc_SetTmxDispColor(work->handle2[j], work->color2[j].r, work->color2[j].g, work->color2[j].b, work->color2[j].a);
                Y_Misc_SetTmxDispHidden(work->handle2[j], 1);
            }
            work->state = 0x1c;
            Y_StParts_DrawWaveBackground(work, work->textureC[0]);
            if (work->reuseCfg == 0)
            {
                H_Fade_FadeIn();
            }
            break;
    }
    case Y_STRATUM_WAIT_FADE:
    {
            Y_StParts_DrawWaveBackground(work, work->textureC[0]);
            if (work->reuseCfg != 0 || H_Fade_IsFadeOutDone() != 0)
            {
                if (work->reuseCfg == 0)
                {
                    work->state = 0x1b;
                }
                else if (work->reuseCfg == 1 && gYStratumCfg->unk_a5 == 1)
                {
                    work->state = 0x1b;
                }
            }
            break;
    }
    case Y_STRATUM_LAYOUT_BLOCK_TEXTURES:
    {
        s32 m;
        s32 n;
        s32 i;
            Y_StParts_DrawWaveBackground(work, work->textureC[0]);
            last = 0;
            work->blockCount = 0;
            for (m = 0; m < gYStratumCfg->slotCount; m++)
            {
                if (gYStratumCfg->slotFlag[m] == 0)
                {
                    last++;
                    work->visibleSlotCount++;
                }
            }
            last--;
            if (gYStratumCfg->slotCount == 6)
            {
                last = (s8)(gYStratumCfg->slotCount - 1);
            }
            for (n = 0; n < 6; n++)
            {
                Y_Misc_SetTmxDispHidden(work->handle[n], 1);
            }
            for (n = 0; n < 5; n++)
            {
                Y_Misc_SetTmxDispHidden(work->handle2[n], 1);
            }
            for (m = 0; m < gYStratumCfg->slotCount; m++)
            {
                work->pos[m].x = (f32)(work->rect.width / 2 + 0x15e - ((1 - gYStratumCfg->screenMode) << 6));
                work->pos[m].y = (f32)(work->rect.height / 2 + sSlotListYOffset[last] + ((last - m) << 6));
                Y_Misc_SetTmxDispPosition(work->handle[m], work->pos[m]);
                Y_Misc_SetTmxDispColor(work->handle[m], work->color[m].r, work->color[m].g, work->color[m].b, work->color[m].a);
                if (gYStratumCfg->slotFlag[m] == 0)
                {
                    Y_Misc_SetTmxDispHidden(work->handle[m], 0);
                    Y_Misc_SetTmxDispColor(work->handle[m], work->color[m].r, work->color[m].g, work->color[m].b, 0);
                    work->blockCount = (s8)(work->blockCount + 1);
                }
            }
            if (gYStratumCfg->slotCount == 6)
            {
                work->blockCount = gYStratumCfg->slotCount;
            }
            for (i = 0; i < 6; i++)
            {
                if (gYStratumCfg->slotFlag[i] == 1)
                {
                    work->pos2.x = (f32)(0x15e - ((1 - gYStratumCfg->screenMode) << 6));
                    work->pos2.y = (f32)(sSlotListYOffset[last] + ((last - i) << 6) + 0x40);
                    if (i != 0)
                    {
                        Y_Misc_SetTmxDispPosition(work->handle2[i - 1], work->pos2);
                        Y_Misc_SetTmxDispColor(work->handle2[i - 1], 0xff, 0xff, 0xff, 0);
                        Y_Misc_SetTmxDispHidden(work->handle2[i - 1], 0);
                    }
                }
            }
            work->state = 0x1d;
            break;
    }
    case Y_STRATUM_SETUP_SCREEN:
    {
        s32 lp2;
        s32 j;
        s32 k;
        s32 n;
        s32 m;
        s32 i;
        s32 rowY;
            Y_StParts_DrawWaveBackground(work, work->textureC[0]);
            if (gYStratumCfg->screenMode == 0) {
                for (m = 0; m < 6; m++) {
                    gYStratumCfg->slot[m].frame = m * 5;
                    gYStratumCfg->slot[m].value = 0;
                }
                for (lp2 = 0; lp2 < 3; lp2++) {
                    work->trio[lp2].a = 0;
                    work->trio[lp2].b = 0;
                    work->trio[lp2].fade = 0;
                    work->trioDelay[lp2] = lp2 * 3 + 1;
                }
                work->panelPos.x = 256.0f;
                work->panelPos.y = (f32)0x1af;
                work->panelRect.width = 0x10;
                work->panelRect.height = 0;
                work->panelSprite = Y_Misc_CreateBoxfillProcTask(task, work->panelPos, 1);
                Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
                Y_Misc_SetBoxfillColor(work->panelSprite, 0, 0x6a, 0xc3, 0xff);
                Y_Misc_SetBoxfillDepth(work->panelSprite, 5);
                work->state = 0x1f;
                if (gYStratumCfg->newBlockFlag == 1) {
                    work->stateFrame = 0;
                    work->state = 0x20;
                    if (gYStratumCfg->previousBlock == 1) {
                        work->state = 0x21;
                    }
                }
                mtMiscPlayEventAdx(0, 0x2c5, HSND_CHANNEL_EVENT_ADX);
            } else if (gYStratumCfg->screenMode == 1) {
                work->listCount = gYStratumCfg->entryCount;
                if (work->listCount >= 6) {
                    work->iconCount = 6;
                } else {
                    work->iconCount = work->listCount;
                }
                if (gYStratumCfg->entryCount < 7) {
                    for (n = 0; n < gYStratumCfg->entryCount; n++) {
                        if (gYStratumCfg->entry[n].block == gYStratumCfg->selectedBlock &&
                            gYStratumCfg->entry[n].floor == gYStratumCfg->selectedFloor) {
                            work->cursor = n;
                        }
                    }
                }
                for (i = 0; i < work->iconCount; i++) {
                    work->listPos[i].x = -200.0f;
                    /* two steps: retail finishes the first sum in its own register (0x0043dfd4) before the centring term */
                    rowY = (work->iconCount - i) * 0x1c + 0x76;
                    rowY += (6 - work->iconCount) * 0xe;
                    work->listPos[i].y = (f32)rowY;
                    work->unused0918 = 0xf5;
                    work->unused091c = 0x20;
                    work->listPair[i].a = 0xf;
                    work->listPair[i].b = 0;
                    work->listPair[i].c = 0;
                    work->listDelay[i] = i * 2;
                }
                for (n = 0; n < 6; n++) {
                    work->icon[2][n] = campD8MakeSprite(NULL, work->spriteSet, 5);
                    work->icon[2][n]->alphaCutoff = 0xff;
                    work->icon[3][n] = campD8MakeSprite(NULL, work->spriteSet, 0x34);
                    work->icon[3][n]->alphaCutoff = 0xff;
                }
                cell = &sMapSpriteCells[37];
                work->spriteA = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                work->spriteA->alphaCutoff = 0xff;
                cell = &sMapSpriteCells[55];
                work->spriteB = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                work->spriteB->alphaCutoff = 0xff;
                for (i = 0; i < 6; i++) {
                    work->icon[0][i] = campD8MakeSprite(NULL, work->spriteSet, 8);
                    work->icon[0][i]->alphaCutoff = 0xff;
                    work->icon[1][i] = campD8MakeSprite(NULL, work->spriteSet, 0x35);
                    work->icon[1][i]->alphaCutoff = 0xff;
                    for (j = 0; j < 3; j++) {
                        for (k = 0; k < 10; k++) {
                            work->grid[i][j][k] = campD8MakeSprite(NULL, work->spriteSet2, k + 0xb);
                            work->grid[i][j][k]->alphaCutoff = 0xff;
                        }
                        work->grid[i][j][10] = campD8MakeSprite(NULL, work->spriteSet, 0x19);
                        work->grid[i][j][10]->alphaCutoff = 0xff;
                        work->grid[i][j][11] = campD8MakeSprite(NULL, work->spriteSet, 0x1a);
                        work->grid[i][j][11]->alphaCutoff = 0xff;
                    }
                    work->grow[i].a = 1;
                }
                Y_StParts_ClearSpriteCounters(task);
                if (work->listCount > 6) {
                    work->scrollBarStep = (f32)(0x70 / (gYStratumCfg->entryCount - 6));
                }
                for (n = 0; n < 6; n++) {
                    work->delay[n] = n * 2;
                }
                gYStratumCfg->leftBarDelay = 0xf;
                gYStratumCfg->rightBarDelay = 0xf;
                gYStratumCfg->listRowsDelay = 5;
                gYStratumCfg->scrollBarDelay = 0x14;
                gYStratumCfg->blockTabsDelay = 5;
                for (m = 0; m < 6; m++) {
                    gYStratumCfg->slot[m].value = m * 2 + 0xa;
                    gYStratumCfg->slot[m].frame = 0;
                }
                Y_StParts_MoveCursorToSelectedFloor(task);
                work->state = 0x22;
            }
            break;
    }
    case Y_STRATUM_PANEL_ENTER:
    {
        s32 lp6;
        s16 stepStart;
        MaestroRenderNode* sprite;
        s16 stepEnd;
        u32 alpha;
        s8 count;
        s8 done;
        s32 j;
        YajimaVec2 baseV;
        f32 rise;
        YajimaVec2 trailV;
        f32 rowY;
        done = 0;
        count = work->visibleSlotCount;
        stepEnd = (count - 1) * 5 + 0xf;
        stepStart = count * 0x40 + 0x10;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        if (gYStratumCfg->leftBarDelay < 1) {
            if (Y_StParts_SlideSprite0(task, 17.0f, 17.0f, 500.0f, (f32)((6 - work->blockCount) * 0x20 + 0x20), 0xf) == 1) {
                done = 1;
            }
        } else {
            gYStratumCfg->leftBarDelay--;
            done = 1;
        }
        if (gYStratumCfg->rightBarDelay < 1) {
            rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
            if (Y_StParts_SlideSprite1(task, -100.0f, 452.0f, rowY, rowY, 10) == 1) {
                done = 1;
            }
        } else {
            gYStratumCfg->rightBarDelay--;
            done = 1;
        }
        for (i = 0; i < work->visibleSlotCount; i++) {
            Y_Misc_EaseVec2(&baseV, 0, 700, 0x110, 0x19f, 0x19f, gYStratumCfg->slot[i].value, 0xf);
            Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - i * 0x40 - (6 - work->blockCount) * 0x20), 0.0f, 5.0f);
            if (i == work->visibleSlotCount - 1) {
                Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - (i + 1) * 0x40 - (6 - work->blockCount) * 0x20), 0.0f, 5.0f);
            }
            for (j = 0; j < 7; j++) {
                Y_StParts_DrawSprite(task, 0x1e, baseV.x, (f32)(j * 8 + 0x167 - (6 - work->blockCount) * 0x20 - i * 0x40), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, i + 5, baseV.x + 308.0f, (f32)(0x172 - (6 - work->blockCount) * 0x20 - i * 0x40), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0xb, baseV.x + 250.0f, (f32)(0x181 - (6 - work->blockCount) * 0x20 - i * 0x40), 0.0f, 3.0f);
            if (i == gYStratumCfg->selectedBlock - 1) {
                Y_StParts_DrawSprite(task, 0x1c, baseV.x, (f32)(0x163 - (6 - work->blockCount) * 0x20 - i * 0x40), 0.0f, 5.0f);
                if (gYStratumCfg->slot[i].frame < 0) {
                    for (j = 0; j < 2; j++) {
                        if (work->trioDelay[j] < 0) {
                            Y_Misc_EaseVec2(&trailV, 0, 700, 0x110, 0x19f, 0x19f, work->trio[j].a, 0xf);
                            sprite = campD8MakeSprite(NULL, work->spriteSet, 0x20);
                            sprite->depth = 3.0f;
                            sprite->alphaCutoff = 0;
                            sprite->x = trailV.x - 17.0f;
                            sprite->y = (f32)(0x162 - (6 - work->blockCount) * 0x20 - i * 0x40);
                            campD8SetSprite(sprite, 1);
                            campD8SubmitSprite(sprite);
                            if (work->trio[j].a < 0xf) {
                                work->trio[j].a++;
                                done = 1;
                            }
                        } else {
                            work->trioDelay[j]--;
                            done = 1;
                        }
                    }
                }
                Y_StParts_DrawSprite(task, 0x1a, baseV.x - 17.0f, (f32)(0x162 - (6 - work->blockCount) * 0x20 - i * 0x40), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x1b, baseV.x - 15.0f, (f32)(0x174 - (6 - work->blockCount) * 0x20 - i * 0x40), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, i + 0xf, baseV.x + 308.0f, (f32)(0x172 - (6 - work->blockCount) * 0x20 - i * 0x40), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x15, baseV.x + 250.0f, (f32)(0x181 - (6 - work->blockCount) * 0x20 - i * 0x40), 0.0f, 3.0f);
            }
        }
        if (gYStratumCfg->slotCount == 6) {
            alpha = Y_Misc_EaseValue(0, 0, 0xff, gYStratumCfg->slot[0].value, 0xf);
            H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (j = 0; j < gYStratumCfg->slotCount; j++) {
            if (gYStratumCfg->slot[j].frame < 0) {
                if (Y_StParts_DrawBlockTabFadeIn(task, j, 0xf) == 1) {
                    done = 1;
                }
            } else {
                gYStratumCfg->slot[j].frame--;
                done = 1;
            }
        }
        rise = fclEaseInterpolate(0, 0.0f, (f32)stepStart, (f32)work->grow[0].a, (f32)stepEnd);
        work->panelRect.height = rise;
        work->panelPos.y = (f32)0x1b1 - rise - (f32)((6 - work->blockCount) * 0x20);
        Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
        if (work->grow[0].a < stepEnd) {
            work->grow[0].a++;
            done = 1;
        }
        work->stateFrame++;
        if (done == 0 && work->stateFrame >= work->visibleSlotCount * 5 + 0x1e) {
            for (lp6 = 0; lp6 < 3; lp6++) {
                work->trio[lp6].a = 0;
                work->trio[lp6].b = 0;
                work->trio[lp6].fade = 0;
                work->trioDelay[lp6] = lp6 * 3 + 1;
            }
            work->stateFrame = 0;
            work->state = 0x24;
        }
        break;
    }
    case Y_STRATUM_NEW_BLOCK_ENTER:
    {
        s16 stepEnd;
        s8 done;
        MaestroRenderNode* sprite;
        u32 alpha;
        s32 n;
        s16 stepStart;
        s32 lp7;
        YajimaVec2 baseV;
        f32 rowY;
        YajimaVec2 trailV;
        f32 rise;
        s8 count;
        s32 m;
        done = 0;
        count = gYStratumCfg->selectedBlock;
        stepEnd = (count - 1) * 5 + 0xf;
        stepStart = count * 0x40 + 0x10;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        if (gYStratumCfg->leftBarDelay < 1) {
            if (Y_StParts_SlideSprite0(task, 17.0f, 17.0f, 500.0f, (f32)((6 - work->blockCount) * 0x20 + 0x20), 0xf) == 1) {
                done = 1;
            }
        } else {
            gYStratumCfg->leftBarDelay--;
            done = 1;
        }
        if (gYStratumCfg->rightBarDelay < 1) {
            rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
            if (Y_StParts_SlideSprite1(task, -100.0f, 452.0f, rowY, rowY, 10) == 1) {
                done = 1;
            }
        } else {
            gYStratumCfg->rightBarDelay--;
            done = 1;
        }
        for (k = 0; k < gYStratumCfg->selectedBlock; k++) {
            Y_Misc_EaseVec2(&baseV, 0, 700, 0x110, 0x19f, 0x19f, gYStratumCfg->slot[k].value, 0xf);
            Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - k * 0x40 - (6 - work->blockCount) * 0x20), 0.0f, 5.0f);
            if (k == gYStratumCfg->selectedBlock - 1) {
                Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - (k + 1) * 0x40 - (6 - work->blockCount) * 0x20), 0.0f, 5.0f);
            }
            for (m = 0; m < 7; m++) {
                Y_StParts_DrawSprite(task, 0x1e, baseV.x, (f32)(m * 8 + 0x167 - (6 - work->blockCount) * 0x20 - k * 0x40), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, k + 5, baseV.x + 308.0f, (f32)(0x172 - (6 - work->blockCount) * 0x20 - k * 0x40), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0xb, baseV.x + 250.0f, (f32)(0x181 - (6 - work->blockCount) * 0x20 - k * 0x40), 0.0f, 3.0f);
            if (k == gYStratumCfg->selectedBlock - 1) {
                Y_StParts_DrawSprite(task, 0x1c, baseV.x, (f32)(0x163 - (6 - work->blockCount) * 0x20 - k * 0x40), 0.0f, 5.0f);
                if (gYStratumCfg->slot[k].frame < 0) {
                    for (j = 0; j < 2; j++) {
                        if (work->trioDelay[j] < 0) {
                            Y_Misc_EaseVec2(&trailV, 0, 700, 0x110, 0x19f, 0x19f, work->trio[j].a, 0xf);
                            sprite = campD8MakeSprite(NULL, work->spriteSet, 0x20);
                            sprite->depth = 3.0f;
                            sprite->alphaCutoff = 0;
                            sprite->x = trailV.x - 17.0f;
                            sprite->y = (f32)(0x163 - (6 - work->blockCount) * 0x20 - k * 0x40);
                            campD8SetSprite(sprite, 1);
                            campD8SubmitSprite(sprite);
                            if (work->trio[j].a < 0xf) {
                                work->trio[j].a++;
                                done = 1;
                            }
                        } else {
                            work->trioDelay[j]--;
                            done = 1;
                        }
                    }
                }
                Y_StParts_DrawSprite(task, 0x1a, baseV.x - 17.0f, (f32)(0x163 - (6 - work->blockCount) * 0x20 - k * 0x40), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x1b, baseV.x - 15.0f, (f32)(0x174 - (6 - work->blockCount) * 0x20 - k * 0x40), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, k + 0xf, baseV.x + 308.0f, (f32)(0x172 - (6 - work->blockCount) * 0x20 - k * 0x40), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x15, baseV.x + 250.0f, (f32)(0x181 - (6 - work->blockCount) * 0x20 - k * 0x40), 0.0f, 3.0f);
            }
        }
        if (gYStratumCfg->slotCount == 6) {
            alpha = Y_Misc_EaseValue(0, 0, 0xff, gYStratumCfg->slot[0].value, 0xf);
            H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (n = 0; n < gYStratumCfg->selectedBlock; n++) {
            if (gYStratumCfg->slot[n].frame < 0) {
                if (Y_StParts_DrawBlockTabFadeIn(task, n, 0xf) == 1) {
                    done = 1;
                }
            } else {
                gYStratumCfg->slot[n].frame--;
                done = 1;
            }
        }
        rise = fclEaseInterpolate(0, 0.0f, (f32)stepStart, (f32)work->grow[0].a, (f32)stepEnd);
        work->panelRect.height = rise;
        work->panelPos.y = (f32)0x1b1 - rise - (f32)((6 - work->blockCount) * 0x20);
        Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
        if (work->grow[0].a < stepEnd) {
            work->grow[0].a++;
            done = 1;
        }
        work->stateFrame++;
        if (done == 0 && work->stateFrame >= work->visibleSlotCount * 5 + 0x2d) {
            for (lp7 = 0; lp7 < 3; lp7++) {
                work->trio[lp7].a = 0;
                work->trio[lp7].b = 0;
                work->trio[lp7].fade = 0;
                work->trioDelay[lp7] = lp7 * 3 + 1;
            }
            work->grow[0].a = 0;
            work->grow[1].a = 0;
            work->stateFrame = 0;
            work->state = 0x27;
        }
        break;
    }
    case Y_STRATUM_NEW_FIRST_BLOCK_ENTER:
    {
        f32 rise;
        s32 lp8;
        s8 done;
        s32 i;
        YajimaVec2 baseV;
        f32 rowY;
        s32 j;
        s32 m;
        done = 0;
        count = gYStratumCfg->selectedBlock;
        stepEnd = (count - 1) * 5 + 0xf;
        stepStart = count * 0x40 + 0x10;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        if (gYStratumCfg->leftBarDelay < 1) {
            if (Y_StParts_SlideSprite0(task, 17.0f, 17.0f, 500.0f, (f32)((6 - work->blockCount) * 0x20 + 0x20), 0xf) == 1) {
                done = 1;
            }
        } else {
            gYStratumCfg->leftBarDelay--;
            done = 1;
        }
        if (gYStratumCfg->rightBarDelay < 1) {
            rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
            if (Y_StParts_SlideSprite1(task, -100.0f, 452.0f, rowY, rowY, 10) == 1) {
                done = 1;
            }
        } else {
            gYStratumCfg->rightBarDelay--;
            done = 1;
        }
        for (m = 0; m < gYStratumCfg->selectedBlock; m++) {
            Y_Misc_EaseVec2(&baseV, 0, 700, 0x110, 0x19f, 0x19f, gYStratumCfg->slot[m].value, 0xf);
            Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - m * 0x40 - (6 - work->blockCount) * 0x20), 0.0f, 5.0f);
            Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - (m + 1) * 0x40 - (6 - work->blockCount) * 0x20), 0.0f, 5.0f);
            for (j = 0; j < 7; j++) {
                Y_StParts_DrawSprite(task, 0x1e, baseV.x, (f32)(j * 8 + 0x167 - (6 - work->blockCount) * 0x20 - m * 0x40), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, 0x1c, baseV.x, (f32)(0x163 - (6 - work->blockCount) * 0x20 - m * 0x40), 0.0f, 5.0f);
            Y_StParts_DrawSprite(task, m + 5, baseV.x + 308.0f, (f32)(0x172 - (6 - work->blockCount) * 0x20 - m * 0x40), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0xb, baseV.x + 250.0f, (f32)(0x181 - (6 - work->blockCount) * 0x20 - m * 0x40), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0x1a, baseV.x - 17.0f, (f32)(0x163 - (6 - work->blockCount) * 0x20 - m * 0x40), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0x1b, baseV.x - 15.0f, (f32)(0x174 - (6 - work->blockCount) * 0x20 - m * 0x40), 0.0f, 3.0f);
        }
        for (i = 0; i < gYStratumCfg->selectedBlock; i++) {
            if (gYStratumCfg->slot[i].frame < 0) {
                if (Y_StParts_DrawBlockTabFadeIn(task, i, 0xf) == 1) {
                    done = 1;
                }
            } else {
                gYStratumCfg->slot[i].frame--;
                done = 1;
            }
        }
        rise = fclEaseInterpolate(0, 0.0f, (f32)stepStart, (f32)work->grow[0].a, (f32)stepEnd);
        work->panelRect.height = rise;
        work->panelPos.y = (f32)0x1b1 - rise - (f32)((6 - work->visibleSlotCount) * 0x20);
        Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
        if (work->grow[0].a < stepEnd) {
            work->grow[0].a++;
            done = 1;
        }
        work->stateFrame++;
        if (done == 0 && work->stateFrame >= work->visibleSlotCount * 5 + 0x2d) {
            for (lp8 = 0; lp8 < 3; lp8++) {
                work->trio[lp8].a = 0;
                work->trio[lp8].b = 0;
                work->trio[lp8].fade = 0;
                work->trioDelay[lp8] = lp8 * 3 + 1;
            }
            work->grow[0].a = 0;
            work->grow[1].a = 0;
            work->stateFrame = 0;
            work->state = 0x29;
        }
        break;
    }
    case Y_STRATUM_SHOW_FLOOR_LIST:
    {
        s8 done;
        YMapSpriteCell *cell;
        s32 i;
        s32 j;
        s32 n;
        YajimaVec2 point;
        YajimaVec2 label;
        u32 alpha;
        RwV2d cursor;
        f32 fadeF;
        s32 m;
        MaestroRenderNode* sprite;
        done = 0;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        if (gYStratumCfg->slotCount == 6) {
            H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (i = 0; i < gYStratumCfg->slotCount; i++) {
            if (gYStratumCfg->slotFlag[i] == 0) {
                alpha = Y_Misc_EaseValue(0, 0, 0xff, gYStratumCfg->slot[i].frame, gYStratumCfg->slot[i].value);
                H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[i].x - 128.0f, work->pos[i].y - 64.0f, 0x100, 0x80, work->textureA[i]);
                if (gYStratumCfg->slot[i].frame < gYStratumCfg->slot[i].value) {
                    gYStratumCfg->slot[i].frame++;
                    done = 1;
                }
            } else if (gYStratumCfg->slotFlag[i] == 1 && i != 0) {
                fadeF = Y_Misc_EaseValue(0, 0, 0xff, gYStratumCfg->slot[i].frame, gYStratumCfg->slot[i].value);
                if (gYStratumCfg->slot[i].frame < gYStratumCfg->slot[i].value) {
                    gYStratumCfg->slot[i].frame++;
                    done = 1;
                }
                alpha = fadeF;
                H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[i].x - 128.0f, work->pos[i - 1].y - 64.0f, 0x100, 0x80, work->textureB[i - 1]);
            }
        }
        cell = &sMapSpriteCells[0];
        Y_Misc_EaseVec2(&point, 0, -100, cell->x, cell->y, cell->y,
                     work->counter[cell->frame].b, 0x14);
        if (work->counter[cell->frame].b < 0x14) {
            work->counter[cell->frame].b++;
            done = 1;
        }
        sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
        sprite->alphaCutoff = 0;
        sprite->x = point.x;
        sprite->y = point.y;
        sprite->depth = 3.0f;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        if (gYStratumCfg->leftBarDelay < 1) {
            MaestroRenderNode* sprite;
            cell = &sMapSpriteCells[1];
            Y_Misc_EaseVec2(&point, 0, cell->x, cell->x, -150,
                         cell->y + (6 - work->iconCount) * 0x12, work->counter[cell->frame].b, 0xa);
            if (work->counter[cell->frame].b < 0xa) {
                work->counter[cell->frame].b++;
                done = 1;
            }
            sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
            sprite->alphaCutoff = 0;
            sprite->x = point.x;
            sprite->y = point.y;
            sprite->depth = 3.0f;
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
            cell = &sMapSpriteCells[2];
            sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
            sprite->alphaCutoff = 0;
            sprite->x = (f32)cell->x;
            sprite->y = point.y;
            sprite->depth = 3.0f;
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
        } else {
            gYStratumCfg->leftBarDelay--;
            done = 1;
        }
        if (gYStratumCfg->rightBarDelay < 1) {
            MaestroRenderNode* sprite;
            cell = &sMapSpriteCells[3];
            Y_Misc_EaseVec2(&point, 0, cell->x, cell->x, 500,
                         cell->y - (6 - work->iconCount) * 0x12, work->counter[cell->frame].b, 0xa);
            if (work->counter[cell->frame].b < 0xa) {
                work->counter[cell->frame].b++;
                done = 1;
            }
            sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
            sprite->alphaCutoff = 0;
            sprite->x = point.x;
            sprite->y = point.y;
            sprite->depth = 3.0f;
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
        } else {
            gYStratumCfg->rightBarDelay--;
            done = 1;
        }
        if (gYStratumCfg->listRowsDelay < 1) {
            for (m = 0; m < work->iconCount; m++) {
                cell = &sMapSpriteCells[5];
                if (work->listDelay[m] < 1) {
                    Y_Misc_EaseVec2(&point, Y_EASE_COSINE_IN, work->listPos[m].x, cell->x, work->listPos[m].y,
                                 work->listPos[m].y, work->listPair[m].b, 0xa);
                    if (work->listPair[m].b < 0xa) {
                        label.x = point.x - 240.0f - 20.0f;
                        label.y = point.y - 3.0f;
                    } else {
                        label.x = point.x - 240.0f;
                        label.y = point.y - 3.0f;
                    }
                    Y_StParts_DrawFloorListRow(task, m, label, gYStratumCfg->entry[m + work->scroll].block,
                                 gYStratumCfg->entry[m + work->scroll].floor, 0);
                    work->icon[3][m]->alphaCutoff = 0;
                    work->icon[3][m]->x = point.x - 233.0f;
                    work->icon[3][m]->y = point.y;
                    work->icon[3][m]->depth = 5.0f;
                    work->icon[2][m]->depth = 5.0f;
                    work->icon[2][m]->alphaCutoff = 0;
                    work->icon[2][m]->x = point.x;
                    work->icon[2][m]->y = point.y;
                    if (work->listPair[m].b < 0xa) {
                        work->listPair[m].b++;
                        done = 1;
                    }
                } else {
                    work->listDelay[m]--;
                }
            }
        } else {
            done = 1;
            gYStratumCfg->listRowsDelay--;
        }
        if (work->listCount > 6) {
                    YMapSpriteCell *cell;
            if (gYStratumCfg->scrollBarDelay < 1) {
                YMapSpriteCell *cell;
                cell = &sMapSpriteCells[11];
                sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                work->counter[cell->frame].c =
                    Y_Misc_EaseValue(0, 0xff, 0, work->counter[cell->frame].b, 5);
                sprite->depth = 4.0f;
                sprite->alphaCutoff = work->counter[cell->frame].c;
                sprite->x = (f32)cell->x;
                sprite->y = (f32)cell->y;
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
                if (work->counter[cell->frame].b < 5) {
                    work->counter[cell->frame].b++;
                    done = 1;
                }
                cell = &sMapSpriteCells[12];
                sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                work->counter[cell->frame].c =
                    Y_Misc_EaseValue(0, 0xff, 0, work->counter[cell->frame].b, 5);
                sprite->depth = 4.0f;
                sprite->alphaCutoff = work->counter[cell->frame].c;
                sprite->x = (f32)cell->x;
                sprite->y = (f32)cell->y;
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
                if (work->counter[cell->frame].b < 5) {
                    work->counter[cell->frame].b++;
                    done = 1;
                }
                cell = &sMapSpriteCells[13];
                sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                work->counter[cell->frame].c =
                    Y_Misc_EaseValue(0, 0xff, 0, work->counter[cell->frame].b, 5);
                sprite->depth = 3.0f;
                sprite->alphaCutoff = work->counter[cell->frame].c;
                sprite->x = (f32)cell->x;
                sprite->y = (f32)0x101;
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
                if (work->counter[cell->frame].b < 5) {
                    work->counter[cell->frame].b++;
                    done = 1;
                }
            } else {
                done = 1;
                gYStratumCfg->scrollBarDelay--;
            }
        }
        if (gYStratumCfg->blockTabsDelay < 1) {
            for (j = 0; j < work->visibleSlotCount; j++) {
                cell = &sMapSpriteCells[31];
                if (work->delay[j] < 1) {
                    Y_Misc_EaseVec2(&point, Y_EASE_COSINE_IN, 700, cell->x, cell->y - j * 0x40 - (6 - work->blockCount) * 0x20,
                                 cell->y - j * 0x40 - (6 - work->blockCount) * 0x20, work->pair[j].b, 0xa);
                    if (work->pair[j].b < 0xa) {
                        work->pair[j].b++;
                        done = 1;
                    }
                } else {
                    work->delay[j]--;
                    done = 1;
                }
                work->extra[j]->depth = 5.0f;
                work->extra[j]->alphaCutoff = 0;
                work->extra[j]->x = point.x;
                work->extra[j]->y = point.y;
            }
            for (n = 0; n < work->visibleSlotCount; n++) {
                MaestroRenderNode* sprite;
                cell = &sMapSpriteCells[34];
                sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                sprite->depth = 5.0f;
                sprite->x = (f32)cell->x;
                sprite->y = (f32)(cell->y - n * 0x40 - (6 - work->blockCount) * 0x20);
                if (work->pair[n].b >= 0xa) {
                    sprite->alphaCutoff = 0;
                } else {
                    sprite->alphaCutoff = 0xff;
                }
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
            for (i = 0; i < work->visibleSlotCount; i++) {
                if (work->pair[i].b >= 0xa) {
                    YMapSpriteCell *cell;
                    for (j = 0; j < 7; j++) {
                        cell = &sMapSpriteCells[35];
                        sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                        sprite->depth = 5.0f;
                        sprite->alphaCutoff = 0;
                        sprite->x = (f32)cell->x;
                        sprite->y = (f32)(cell->y + j * 8 - (6 - work->blockCount) * 0x20 - i * 0x40);
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                    }
                }
            }
            if (work->pair[work->visibleSlotCount - 1].b >= 0xa) {
                MaestroRenderNode* sprite;
                YMapSpriteCell *cell;
                cell = &sMapSpriteCells[34];
                sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                sprite->depth = 5.0f;
                sprite->alphaCutoff = 0;
                sprite->x = (f32)cell->x;
                sprite->y = (f32)(cell->y - work->blockCount * 0x40 - (6 - work->visibleSlotCount) * 0x20);
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
        } else {
            gYStratumCfg->blockTabsDelay--;
            done = 1;
        }
        if (done == 0) {
            work->cursorPos = Y_StParts_GetEntryCursorPos(task, work->cursor + work->scroll);
            work->state = 0x23;
        }
        break;
    }
    case Y_STRATUM_FLOOR_SELECTION:
    {
        s16 nextId;
        s16 fade;
        s16 prevId;
        s32 i;
        f32 labelX;
        f32 labelY;
        YajimaVec2 label;
        RwV2d cursor;
        s32 n;
        s32 j;
        s8 selected;
        f32 spriteY;
        f32 spriteX;
        s32 m;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        cell = &sMapSpriteCells[1];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 3.0f);
        cell = &sMapSpriteCells[2];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 3.0f);
        cell = &sMapSpriteCells[0];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 3.0f);
        cell = &sMapSpriteCells[3];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)(cell->y - (6 - work->iconCount) * 0xe), 0.0f, 3.0f);
        work->spriteA->alphaCutoff = 0xff;
        work->spriteB->alphaCutoff = 0xff;
        for (n = 0; n < work->iconCount; n++) {
            cell = &sMapSpriteCells[5];
            labelX = (f32)cell->x;
            labelY = work->listPos[n].y;
            label.x = labelX - 240.0f;
            label.y = labelY - 3.0f;
            Y_StParts_DrawFloorListRow(task, n, label, gYStratumCfg->entry[n + work->scroll].block,
                         gYStratumCfg->entry[n + work->scroll].floor, 1);
            if (work->listPair[n].a < 0xf) {
                fade = Y_Misc_EaseValue(1, 0, 0xff, work->listPair[n].a, 0xf);
                work->icon[0][n]->depth = 3.0f;
                work->icon[0][n]->x = labelX;
                work->icon[0][n]->y = labelY;
                work->icon[0][n]->alphaCutoff = fade;
                work->icon[1][n]->depth = 3.0f;
                work->icon[1][n]->x = labelX - 233.0f;
                work->icon[1][n]->y = labelY;
                work->icon[1][n]->alphaCutoff = fade;
                work->listPair[n].a++;
            }
            if (n != work->cursor) {
                if (gYStratumCfg->selectedBlock == gYStratumCfg->entry[n + work->scroll].block &&
                    gYStratumCfg->selectedFloor == gYStratumCfg->entry[n + work->scroll].floor) {
                    work->spriteA->depth = 4.0f;
                    work->spriteA->alphaCutoff = 0;
                    work->spriteA->x = labelX;
                    work->spriteA->y = labelY;
                    work->spriteB->depth = 4.0f;
                    work->spriteB->alphaCutoff = 0;
                    work->spriteB->x = labelX - 233.0f;
                    work->spriteB->y = labelY;
                } else {
                    work->icon[3][n]->alphaCutoff = 0;
                    work->icon[3][n]->x = labelX - 233.0f;
                    work->icon[3][n]->y = labelY;
                    work->icon[3][n]->depth = 5.0f;
                    work->icon[2][n]->depth = 5.0f;
                    work->icon[2][n]->alphaCutoff = 0;
                    work->icon[2][n]->x = labelX;
                    work->icon[2][n]->y = labelY;
                }
            } else {
                work->icon[3][n]->alphaCutoff = 0xff;
                work->icon[2][n]->alphaCutoff = 0xff;
                work->listPair[n].a = 0;
                work->icon[1][n]->alphaCutoff = 0;
                work->icon[1][n]->x = labelX - 233.0f;
                work->icon[1][n]->y = labelY;
                work->icon[1][n]->depth = 5.0f;
                work->icon[0][n]->depth = 5.0f;
                work->icon[0][n]->alphaCutoff = 0;
                work->icon[0][n]->x = labelX;
                work->icon[0][n]->y = labelY;
            }
        }
        /* The 1-based id, typed as the field: retail keeps the load and subtracts 1 at the first use (0x00440fb0). */
        selected = gYStratumCfg->entry[work->cursor + work->scroll].block;
        cell = &sMapSpriteCells[33];
        work->sprite[cell->frame]->depth = 3.0f;
        work->sprite[cell->frame]->alphaCutoff = 0;
        work->sprite[cell->frame]->x = (f32)cell->x;
        work->sprite[cell->frame]->y = (f32)(cell->y - ((selected - 1) << 6) - ((6 - gYStratumCfg->slotCount) << 5));
        for (k = 0; k < work->visibleSlotCount; k++) {
            if (k == selected - 1) {
                work->pair[k].a = 0;
                work->extra[k]->alphaCutoff = 0xff;
                cell = &sMapSpriteCells[31];
                work->sprite[cell->frame]->depth = 4.0f;
                work->sprite[cell->frame]->alphaCutoff = 0;
                work->sprite[cell->frame]->x = (f32)cell->x;
                work->sprite[cell->frame]->y =
                    (f32)(cell->y - (k << 6) - ((6 - work->blockCount) << 5));
            } else {
                cell = &sMapSpriteCells[28];
                work->extra[k]->depth = 5.0f;
                work->extra[k]->alphaCutoff = 0;
                work->extra[k]->x = (f32)cell->x;
                work->extra[k]->y = (f32)(cell->y - (k << 6) - ((6 - work->blockCount) << 5));
            }
            if (work->pair[k].a < 0x14) {
                YMapSpriteCell *cell;
                fade = Y_Misc_EaseValue(1, 0, 0xff, work->pair[k].a, 0x14);
                cell = &sMapSpriteCells[31];
                sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                sprite->depth = 4.0f;
                sprite->alphaCutoff = fade;
                sprite->x = (f32)cell->x;
                sprite->y = (f32)(cell->y - (k << 6) - ((6 - work->blockCount) << 5));
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
                work->pair[k].a++;
            }
        }
        cell = &sMapSpriteCells[32];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)(cell->y - ((selected - 1) << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
        for (m = 0; m < work->visibleSlotCount; m++) {
            for (j = 0; j < 7; j++) {
                cell = &sMapSpriteCells[35];
                Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)(cell->y + j * 8 - ((6 - work->blockCount) << 5) - (m << 6)), 0.0f, 5.0f);
            }
        }
        cell = &sMapSpriteCells[33];
        work->sprite[cell->frame]->depth = 3.0f;
        work->sprite[cell->frame]->alphaCutoff = 0;
        work->sprite[cell->frame]->x = (f32)cell->x;
        work->sprite[cell->frame]->y =
            (f32)(cell->y - ((gYStratumCfg->selectedBlock - 1) << 6) - ((6 - work->blockCount) << 5));
        cell = &sMapSpriteCells[30];
        work->sprite[cell->frame]->depth = 3.0f;
        work->sprite[cell->frame]->alphaCutoff = 0;
        work->sprite[cell->frame]->x = (f32)cell->x;
        work->sprite[cell->frame]->y =
            (f32)(cell->y - ((gYStratumCfg->selectedBlock - 1) << 6) - ((6 - work->blockCount) << 5));
        cell = &sMapSpriteCells[29];
        work->sprite[cell->frame]->depth = 4.0f;
        work->sprite[cell->frame]->alphaCutoff = 0;
        work->sprite[cell->frame]->x = (f32)cell->x;
        work->sprite[cell->frame]->y =
            (f32)(cell->y - ((gYStratumCfg->selectedBlock - 1) << 6) - ((6 - work->blockCount) << 5));
        for (m = 0; m < work->visibleSlotCount + 1; m++) {
            cell = &sMapSpriteCells[34];
            Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)(cell->y - (m << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
        }
        if (work->listCount > 6) {
            cell = &sMapSpriteCells[11];
            Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 4.0f);
            cell = &sMapSpriteCells[12];
            Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 4.0f);
            cell = &sMapSpriteCells[13];
            Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)0x101 - work->scrollBarStep * (f32)work->scroll, 0.0f, 3.0f);
        }
        if (gYStratumCfg->slotCount == 6) {
            H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (i = 0; i < gYStratumCfg->slotCount; i++) {
            if (gYStratumCfg->slotFlag[i] == 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[i].x - 128.0f, work->pos[i].y - 64.0f, 0x100, 0x80, work->textureA[i]);
            } else if (gYStratumCfg->slotFlag[i] == 1 && i != 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[i].x - 128.0f, work->pos[i - 1].y - 64.0f, 0x100, 0x80, work->textureB[i - 1]);
            }
        }
        cell = &sMapSpriteCells[33];
        work->sprite[cell->frame]->x = work->cursorPos.x;
        work->sprite[cell->frame]->y = work->cursorPos.y;
        work->sprite[cell->frame]->alphaCutoff = 0xff;
        for (m = 0; m < work->visibleSlotCount; m++) {
            if (work->grow[m].delay == 0) {
                        YMapSpriteCell *cell;
                if (work->grow[m].a <= 0) {
                    cell = &sMapSpriteCells[33];
                    if (gYStratumCfg->entry[work->cursor + work->scroll].block - 1 == m) {
                        fade = Y_Misc_EaseValue(1, 0xff, 0, work->grow[m].a, 1);
                    } else {
                        fade = Y_Misc_EaseValue(1, 0, 0xff, work->grow[m].a, 1);
                    }
                    spriteY = (f32)(cell->y - (m << 6) - ((6 - work->blockCount) << 5) + 0x20) - 32.0f;
                    spriteX = (f32)cell->x;
                    sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                    sprite->depth = 4.0f;
                    sprite->x = spriteX;
                    sprite->y = spriteY;
                    sprite->alphaCutoff = fade;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    work->grow[m].a++;
                } else if (gYStratumCfg->entry[work->cursor + work->scroll].block - 1 == m) {
                    YMapSpriteCell *cell;
                    cell = &sMapSpriteCells[33];
                    spriteY = (f32)(cell->y - (m << 6) - ((6 - work->blockCount) << 5) + 0x20) - 32.0f;
                    spriteX = (f32)cell->x;
                    sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                    sprite->depth = 4.0f;
                    sprite->x = spriteX;
                    sprite->y = spriteY;
                    sprite->alphaCutoff = 0;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                }
            } else {
                work->grow[m].delay--;
            }
        }
        /* The list is driven by the auto-repeat words (the member at +6 of each button set): retail reads 0x007E0952 and
         * 0x007E095A once, at 0x00441af4, for all six tests below. */
        if (work->choiceMade == 1) {
            if (H_Fade_IsFadeOutDone(1) != 0) {
                Y_StParts_HideAllSprites(task);
                H_Fade_FadeIn();
                work->state = 0x2f;
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0 ||
                   (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0) {
            prevId = gYStratumCfg->entry[work->cursor + work->scroll].block - 1;
            if (work->listCount < 7) {
                if (work->cursor < work->iconCount - 1) {
                    work->cursor++;
                } else {
                    work->cursor = 0;
                }
            } else {
                if (work->cursor < work->iconCount - 2) {
                    work->cursor++;
                } else if (work->scroll < work->listCount - work->iconCount) {
                    work->scroll++;
                } else if (work->cursor < work->iconCount - 1) {
                    work->cursor++;
                } else {
                    work->cursor = 0;
                    work->scroll = 0;
                }
            }
            work->cursorPos = Y_StParts_GetEntryCursorPos(task, work->cursor + work->scroll);
            nextId = gYStratumCfg->entry[work->cursor + work->scroll].block - 1;
            if (nextId != prevId) {
                work->grow[prevId].a = 0;
                work->grow[nextId].a = 0;
                work->grow[prevId].delay = 0;
                work->grow[nextId].delay = 0;
            }
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
        } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0 ||
                   (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0) {
            prevId = gYStratumCfg->entry[work->cursor + work->scroll].block - 1;
            if (work->listCount < 7) {
                if (work->cursor > 0) {
                    work->cursor--;
                } else {
                    work->cursor = work->iconCount - 1;
                }
            } else if (work->cursor > 1) {
                work->cursor--;
            } else if (work->scroll > 0) {
                work->scroll--;
            } else if (work->cursor > 0) {
                work->cursor--;
            } else {
                work->cursor = 5;
                work->scroll = work->listCount - work->iconCount;
            }
            work->cursorPos = Y_StParts_GetEntryCursorPos(task, work->cursor + work->scroll);
            nextId = gYStratumCfg->entry[work->cursor + work->scroll].block - 1;
            if (nextId != prevId) {
                work->grow[prevId].a = 0;
                work->grow[nextId].a = 0;
                work->grow[prevId].delay = 0;
                work->grow[nextId].delay = 0;
            }
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
        } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CROSS) != 0) {
            work->previousBlock = gYStratumCfg->selectedBlock;
            work->previousFloor = gYStratumCfg->selectedFloor;
            work->markerFromBlock = gYStratumCfg->selectedBlock;
            work->markerToBlock = gYStratumCfg->entry[work->cursor + work->scroll].block;
            gYStratumCfg->selectedBlock = gYStratumCfg->entry[work->cursor + work->scroll].block;
            gYStratumCfg->selectedFloor = gYStratumCfg->entry[work->cursor + work->scroll].floor;
            work->state = 0x2b;
            if (work->reuseCfg == 0) {
                K_Scene_SetFieldResVisible(1, 0);
            }
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
        } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CIRCLE) != 0) {
            H_Fade_FadeOut(1);
            H_Fade_SetType(HFADE_TRANSITION2);
            work->choiceMade = 1;
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            if (work->reuseCfg == 0) {
                K_Scene_SetFieldResVisible(1, 0);
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) != 0) {
            s8 oldScroll;
            oldScroll = work->scroll;
            prevId = gYStratumCfg->entry[work->cursor + oldScroll].block - 1;
            if (work->scroll == work->listCount - work->iconCount) {
                work->cursor = work->listCount - oldScroll - 1;
            } else {
                work->scroll = work->scroll + 6;
                if (work->scroll >= work->listCount - work->iconCount) {
                    work->scroll = work->listCount - work->iconCount;
                }
            }
            nextId = gYStratumCfg->entry[work->cursor + work->scroll].block - 1;
            if (nextId != prevId) {
                work->grow[prevId].a = 0;
                work->grow[nextId].a = 0;
                work->grow[prevId].delay = 0;
                work->grow[nextId].delay = 0;
            }
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
        } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) != 0) {
            s8 oldScroll;
            oldScroll = work->scroll;
            prevId = gYStratumCfg->entry[work->cursor + oldScroll].block - 1;
            if (oldScroll == 0) {
                work->cursor = 0;
            } else if (oldScroll >= 6) {
                work->scroll = oldScroll - 6;
            } else {
                work->scroll = 0;
            }
            nextId = gYStratumCfg->entry[work->cursor + work->scroll].block - 1;
            if (nextId != prevId) {
                work->grow[prevId].a = 0;
                work->grow[nextId].a = 0;
                work->grow[prevId].delay = 0;
                work->grow[nextId].delay = 0;
            }
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
        }
        break;
    }
    case Y_STRATUM_RESET_PANEL_TRIO:
    {
        s32 i;
            for (i = 0; i < 3; i++) {
                work->trio[i].a = 0;
                work->trio[i].b = 0;
                work->trio[i].fade = 0;
                work->trioDelay[i] = i * 2;
            }
            work->state = 0x25;
    }
    case Y_STRATUM_PANEL_BLOCK_TRANSITION:
    {
        s32 m;
        s8 done;
        f32 rowY;
        s32 i;
        MaestroRenderNode* sprite;
        YajimaVec2 point;
        s32 j;
        done = 0;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        rowY = (f32)((6 - work->blockCount) * 0x20 + 0x20);
        Y_StParts_SlideSprite0(task, 17.0f, 17.0f, rowY, rowY, 0);
        rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
        Y_StParts_SlideSprite1(task, 452.0f, 452.0f, rowY, rowY, 0);
        for (j = 0; j < work->visibleSlotCount; j++) {
            Y_StParts_DrawSprite(task, 0x1d, 272.0f, (f32)(0x19f - (j << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            if (j == work->visibleSlotCount - 1) {
                Y_StParts_DrawSprite(task, 0x1d, 272.0f, (f32)(0x19f - ((j + 1) << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            }
            for (i = 0; i < 7; i++) {
                Y_StParts_DrawSprite(task, 0x1e, 272.0f, (f32)(i * 8 + 0x167 - ((6 - work->blockCount) << 5) - (j << 6)), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, j + 5, 580.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (j << 6)), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0xb, (f32)0x20a, (f32)(0x181 - ((6 - work->blockCount) << 5) - (j << 6)), 0.0f, 3.0f);
            if (gYStratumCfg->previousBlock != gYStratumCfg->selectedBlock) {
                if (j == gYStratumCfg->selectedBlock - 1) {
                    sprite = campD8MakeSprite(NULL, work->spriteSet, 0x1c);
                    sprite->depth = 5.0f;
                    work->trio[0].fade = fclEaseInterpolate(0, 0.0f, 255.0f, (f32)work->trio[0].b, 10.0f);
                    sprite->alphaCutoff = work->trio[0].fade;
                    sprite->x = 272.0f;
                    sprite->y = (f32)(0x163 - ((6 - work->blockCount) << 5) - (j << 6));
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    for (k = 1; k < 3; k++) {
                        if (work->trioDelay[k] < 0) {
                            Y_Misc_EaseVec2(&point, Y_EASE_COSINE_IN, 0x110, 0x110, (0x163 - ((6 - work->blockCount) << 5) - (j << 6)),
                                         ((gYStratumCfg->selectedBlock - 1) << 6) +
                                             ((0x163 - ((6 - work->blockCount) << 5) - (j << 6)) - ((gYStratumCfg->previousBlock - 1) << 6)),
                                         work->trio[k].b, 0xa);
                            if (work->trio[k].b < 0xa) {
                                work->trio[k].b++;
                                done = 1;
                            }
                            sprite = campD8MakeSprite(NULL, work->spriteSet, 0x20);
                            sprite->depth = 3.0f;
                            sprite->alphaCutoff = 0;
                            sprite->x = 255.0f;
                            sprite->y = 2.0f + point.y;
                            campD8SetSprite(sprite, 1);
                            campD8SubmitSprite(sprite);
                        } else {
                            work->trioDelay[k]--;
                            done = 1;
                        }
                    }
                                        Y_Misc_EaseVec2(&point, Y_EASE_COSINE_IN, 0x110, 0x110, (0x163 - ((6 - work->blockCount) << 5) - (j << 6)),
                                 ((gYStratumCfg->selectedBlock - 1) << 6) + ((0x163 - ((6 - work->blockCount) << 5) - (j << 6)) - ((gYStratumCfg->previousBlock - 1) << 6)),
                                 work->trio[0].b, 0xa);
                    if (work->trio[0].b < 0xa) {
                        work->trio[0].b++;
                        done = 1;
                    }
                    Y_StParts_DrawSprite(task, 0x1a, 255.0f, point.y - 1.0f, 0.0f, 3.0f);
                    Y_StParts_DrawSprite(task, 0x1b, (f32)0x101, 17.0f + point.y, 0.0f, 3.0f);
                    work->trio[0].fade = fclEaseInterpolate(0, 0.0f, 255.0f, (f32)work->trio[0].b, 10.0f);
                    Y_StParts_DrawSprite(task, j + 0xf, 580.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (j << 6)), (f32)work->trio[0].fade, 3.0f);
                    work->trio[0].fade = fclEaseInterpolate(0, 0.0f, 255.0f, (f32)work->trio[0].b, 10.0f);
                    Y_StParts_DrawSprite(task, 0x15, (f32)0x20a, (f32)(0x181 - ((6 - work->blockCount) << 5) - (j << 6)), (f32)work->trio[0].fade, 3.0f);
                }
            } else {
                if (j == gYStratumCfg->selectedBlock - 1) {
                                        Y_Misc_EaseVec2(&point, Y_EASE_COSINE_IN, 0x110, 0x110, (0x163 - ((6 - work->blockCount) << 5) - (j << 6)),
                                 ((gYStratumCfg->selectedBlock - 1) << 6) + ((0x163 - ((6 - work->blockCount) << 5) - (j << 6)) - ((gYStratumCfg->previousBlock - 1) << 6)),
                                 work->trio[0].b, 0xa);
                    if (work->trio[0].b < 0xa) {
                        work->trio[0].b++;
                        done = 1;
                    }
                    Y_StParts_DrawSprite(task, 0x1c, 272.0f, (f32)(0x163 - ((6 - work->blockCount) << 5) - (j << 6)), 0.0f, 5.0f);
                    Y_StParts_DrawSprite(task, 0x1a, 255.0f, point.y - 1.0f, 0.0f, 3.0f);
                    Y_StParts_DrawSprite(task, 0x1b, (f32)0x101, 17.0f + point.y, 0.0f, 3.0f);
                    Y_StParts_DrawSprite(task, j + 0xf, 580.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (j << 6)), 0.0f, 3.0f);
                    Y_StParts_DrawSprite(task, 0x15, (f32)0x20a, (f32)(0x181 - ((6 - work->blockCount) << 5) - (j << 6)), 0.0f, 3.0f);
                }
            }
        }
        if (gYStratumCfg->previousBlock != gYStratumCfg->selectedBlock) {
            work->trio[0].fade = fclEaseInterpolate(0, 255.0f, 0.0f, (f32)work->trio[0].b, 10.0f);
            Y_StParts_DrawSprite(task, gYStratumCfg->previousBlock + 0xe, 580.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), (f32)work->trio[0].fade, 3.0f);
            Y_StParts_DrawSprite(task, 0x15, (f32)0x20a, (f32)(0x181 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), (f32)work->trio[0].fade, 3.0f);
            Y_StParts_DrawSprite(task, 0x1c, 272.0f, (f32)(0x163 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), (f32)work->trio[0].fade, 5.0f);
        }
        if (gYStratumCfg->slotCount == 6) {
            H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (m = 0; m < gYStratumCfg->slotCount; m++) {
            if (gYStratumCfg->slotFlag[m] == 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[m].x - 128.0f, work->pos[m].y - 64.0f, 0x100, 0x80, work->textureA[m]);
            } else if (gYStratumCfg->slotFlag[m] == 1 && m != 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[m].x - 128.0f, work->pos[m - 1].y - 64.0f, 0x100, 0x80, work->textureB[m - 1]);
            }
        }
        work->stateFrame++;
        if (done == 0 && work->stateFrame >= 0x23) {
            work->state = 0x26;
            work->counter[0].b = 0;
            work->counter[1].b = 0;
            work->grow[0].a = 0;
            for (j = 0; j < 6; j++) {
                gYStratumCfg->slot[j].frame = 0;
            }
            work->stateFrame = 0;
        }
        break;
    }
    case Y_STRATUM_PANEL_EXIT:
    {
        s32 m;
        s8 done;
        u32 alpha;
        s32 j;
        s32 i;
        YajimaVec2 baseV;
        f32 rowY;
        done = 0;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        if (Y_StParts_SlideSprite0(task, 17.0f, 17.0f, (f32)((6 - work->blockCount) * 0x20 + 0x20), -40.0f, 0xa) == 1) {
            done = 1;
        }
        rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
        if (Y_StParts_SlideSprite1(task, 452.0f, (f32)0x2e6, rowY, rowY, 0xa) == 1) {
            done = 1;
        }
        for (i = 0; i < work->visibleSlotCount; i++) {
            Y_Misc_EaseVec2(&baseV, 0, 0x110, 700, 0x19f, 0x19f, gYStratumCfg->slot[i].frame, 0xa);
            Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - (i << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            if (i == gYStratumCfg->previousBlock - 1) {
                Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - ((i + 1) << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            }
            for (j = 0; j < 7; j++) {
                Y_StParts_DrawSprite(task, 0x1e, baseV.x, (f32)(j * 8 + 0x167 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, 0x1a, baseV.x - 17.0f, (f32)(0x162 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0x1b, baseV.x - 15.0f, (f32)(0x174 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            if (i == gYStratumCfg->previousBlock - 1) {
                Y_StParts_DrawSprite(task, i + 0xf, baseV.x + 308.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x15, baseV.x + 250.0f, (f32)(0x181 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
            } else {
                Y_StParts_DrawSprite(task, i + 5, baseV.x + 308.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0xb, baseV.x + 250.0f, (f32)(0x181 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
            }
            if (gYStratumCfg->slot[i].frame < 0xa) {
                gYStratumCfg->slot[i].frame++;
                done = 1;
            }
        }
        if (gYStratumCfg->slotCount == 6) {
            alpha = Y_Misc_EaseValue(0, 0xff, 0, gYStratumCfg->slot[0].frame, 0xa);
            H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (m = 0; m < gYStratumCfg->slotCount; m++) {
            alpha = Y_Misc_EaseValue(0, 0xff, 0, gYStratumCfg->slot[m].frame, 0xa);
            if (gYStratumCfg->slotFlag[m] == 0) {
                H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[m].x - 128.0f, work->pos[m].y - 64.0f, 0x100, 0x80, work->textureA[m]);
            } else if (gYStratumCfg->slotFlag[m] == 1 && m != 0) {
                if (gYStratumCfg->slot[m].frame < 0xa) {
                    gYStratumCfg->slot[m].frame++;
                    done = 1;
                }
                H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[m].x - 128.0f, work->pos[m - 1].y - 64.0f, 0x100, 0x80, work->textureB[m - 1]);
            }
        }
        Y_Misc_EaseVec2(&baseV, 0, 0x110, 700, 0x19f, 0x19f, gYStratumCfg->slot[0].frame, 0xa);
        work->panelPos.x = baseV.x - 16.0f;
        Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
        if (work->choiceMade == 1) {
            if (H_Fade_IsFadeOutDone() != 0) {
                H_Fade_FadeIn();
                work->state = 0x2f;
            }
        } else if (done == 0 && work->reuseCfg != 1) {
            H_Fade_FadeOut();
            H_Fade_SetType(HFADE_TRANSITION2);
            work->choiceMade = 1;
        }
        break;
    }
    case Y_STRATUM_NEW_BLOCK_REVEAL:
    {
        s8 done;
        s32 n;
        u32 alpha;
        s32 top;
        f32 fadeIn;
        s32 m;
        YajimaVec2 point2;
        YajimaVec2 point;
        s32 offset;
        f32 rowY;
        f32 zoom;
        done = 0;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        rowY = (f32)((6 - work->blockCount) * 0x20 + 0x20);
        Y_StParts_SlideSprite0(task, 17.0f, 17.0f, rowY, rowY, 0);
        rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
        Y_StParts_SlideSprite1(task, 452.0f, 452.0f, rowY, rowY, 0);
        for (i = 0; i < gYStratumCfg->selectedBlock; i++) {
            Y_StParts_DrawSprite(task, 0x1d, 272.0f, (f32)(0x19f - (i << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            if (i == gYStratumCfg->selectedBlock - 1) {
                Y_StParts_DrawSprite(task, 0x1d, 272.0f, (f32)(0x19f - ((i + 1) << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            }
            for (m = 0; m < 7; m++) {
                Y_StParts_DrawSprite(task, 0x1e, 272.0f, (f32)(m * 8 + 0x167 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, i + 5, 580.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0xb, (f32)0x20a, (f32)(0x181 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
            if (i == gYStratumCfg->selectedBlock - 1) {
                if (work->grow[0].a < 7) {
                    work->trio[0].fade = fclEaseInterpolate(0, 0.0f, 255.0f, (f32)work->grow[0].a, 7.0f);
                    Y_StParts_DrawSprite(task, 0x1c, 272.0f, (f32)(0x163 - ((6 - work->blockCount) << 5) - (i << 6)), (f32)work->trio[0].fade, 5.0f);
                }
                for (j = 0; j < 2; j++) {
                    if (work->trioDelay[j] < 0) {
                        Y_Misc_EaseVec2(&point, 0, 0x110, 0x110, 0x163 - ((6 - work->blockCount) << 5) - (i << 6),
                                     0x163 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6), work->trio[j].a, 0xf);
                        if (work->trio[j].a < 0xf) {
                            MaestroRenderNode* sprite;
                            sprite = campD8MakeSprite(NULL, work->spriteSet, 0x20);
                            sprite->depth = 3.0f;
                            sprite->alphaCutoff = 0;
                            sprite->x = point.x - 17.0f;
                            sprite->y = point.y - 1.0f;
                            campD8SetSprite(sprite, 1);
                            campD8SubmitSprite(sprite);
                            work->trio[j].a++;
                            done = 1;
                        }
                    } else {
                        sprite = campD8MakeSprite(NULL, work->spriteSet, 0x20);
                        sprite->depth = 3.0f;
                        sprite->alphaCutoff = 0;
                        sprite->x = 255.0f;
                        sprite->y = (f32)(0x162 - ((6 - work->blockCount) << 5) - (i << 6));
                        campD8SetSprite(sprite, 1);
                        campD8SubmitSprite(sprite);
                        work->trioDelay[j]--;
                        done = 1;
                    }
                }
                top = 0x163 - ((6 - work->blockCount) << 5);
                Y_Misc_EaseVec2(&point2, 1, 0x110, 0x110, top - (i << 6), top - ((gYStratumCfg->previousBlock - 1) << 6),
                             work->grow[0].a, 0xf);
                Y_StParts_DrawSprite(task, 0x1a, point2.x - 17.0f, point2.y - 1.0f, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x1b, point2.x - 15.0f, 17.0f + point2.y, 0.0f, 3.0f);
                work->trio[0].fade = fclEaseInterpolate(0, 0.0f, 255.0f, (f32)work->grow[0].a, 15.0f);
                Y_StParts_DrawSprite(task, 0x1b, 580.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (i << 6)), (f32)work->trio[0].fade, 3.0f);
                Y_StParts_DrawSprite(task, 0x15, (f32)0x20a, (f32)(0x181 - ((6 - work->blockCount) << 5) - (i << 6)), (f32)work->trio[0].fade, 3.0f);
            }
            work->trio[0].fade = fclEaseInterpolate(0, 255.0f, 0.0f, (f32)work->grow[0].a, 15.0f);
            Y_StParts_DrawSprite(task, 0x1c, 272.0f, (f32)(0x163 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), (f32)work->trio[0].fade, 5.0f);
            Y_Misc_EaseVec2(&point2, 0, 0x2bc, 0x110, 0x19f, 0x19f, work->grow[0].a, 0xf);
            Y_StParts_DrawSprite(task, 0x1d, point2.x, (f32)(0x19f - (gYStratumCfg->previousBlock << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            for (m = 0; m < 7; m++) {
                Y_StParts_DrawSprite(task, 0x1e, point2.x, (f32)(m * 8 + 0x167 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, 0x15, 250.0f + point2.x, (f32)(0x181 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            if (work->grow[0].a >= 0xf) {
                if (work->grow[1].a < 0xf) {
                    sprite = campD8MakeSprite(NULL, work->spriteSet, gYStratumCfg->previousBlock + 0xe);
                    sprite->depth = 3.0f;
                    fadeIn = Y_Misc_EaseValue(0, 0, 0xff, work->grow[1].a, 0xf);
                    zoom = fclEaseInterpolate(0, 1.0f, 1.8f, (f32)work->grow[1].a, 15.0f);
                    offset = (gYStratumCfg->previousBlock - 1) << 6;
                    top = (6 - work->blockCount) << 5;
                    Y_Misc_EaseVec2(&point2, 0, 0x244, 0x238, 0x172 - top - offset, 0x166 - top - offset,
                                 work->grow[1].a, 0xf);
                    sprite->alphaCutoff = fadeIn;
                    sprite->x = point2.x;
                    sprite->y = point2.y;
                    sprite->xScale = 4096.0f * zoom;
                    sprite->yScale = 4096.0f * zoom;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    work->grow[1].a++;
                    done = 1;
                }
            } else {
                done = 1;
            }
        }
        if (gYStratumCfg->slotCount == 6) {
            H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (m = 0; m < gYStratumCfg->selectedBlock; m++) {
            if (gYStratumCfg->slotFlag[m] == 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[m].x - 128.0f, work->pos[m].y - 64.0f, 0x100, 0x80, work->textureA[m]);
            } else if (gYStratumCfg->slotFlag[m] == 1 && m != 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[m].x - 128.0f, work->pos[m - 1].y - 64.0f, 0x100, 0x80, work->textureB[m - 1]);
            }
        }
        if (work->grow[0].a < 0xf) {
            alpha = Y_Misc_EaseValue(0, 0, 0xff, work->grow[0].a, 0xf);
            H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[gYStratumCfg->previousBlock - 1].x - 128.0f, work->pos[gYStratumCfg->previousBlock - 1].y - 64.0f, 0x100, 0x80, work->textureA[gYStratumCfg->previousBlock - 1]);
            for (m = 0; m < 3; m++) {
                Y_Misc_DrawTmxQuad(4.0f, alpha | 0xffffff00, work->pos[gYStratumCfg->previousBlock - 1].x - 128.0f,
                             work->pos[gYStratumCfg->previousBlock - 1].y - 64.0f, 0x100, 0x80,
                             work->textureA[gYStratumCfg->previousBlock - 1]);
            }
        } else {
            H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[gYStratumCfg->previousBlock - 1].x - 128.0f, work->pos[gYStratumCfg->previousBlock - 1].y - 64.0f, 0x100, 0x80, work->textureA[gYStratumCfg->previousBlock - 1]);
        }
        if (work->grow[0].a < 0xf) {
            for (i = 0; i < 3; i++) {
                sprite = campD8MakeSprite(NULL, work->spriteSet, gYStratumCfg->previousBlock + 0xe);
                sprite->depth = 3.0f;
                fadeIn = Y_Misc_EaseValue(Y_EASE_COSINE_IN, 0xff, 0, work->grow[0].a, 0xf);
                zoom = fclEaseInterpolate(1, 10.0f, 1.0f, (f32)work->grow[0].a, 15.0f);
                Y_Misc_EaseVec2(&point2, 0, 0x20, 0x244, 0x64,
                             0x172 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6),
                             work->grow[0].a, 0xf);
                sprite->alphaCutoff = fadeIn;
                sprite->x = point2.x;
                sprite->y = point2.y;
                sprite->xScale = 4096.0f * zoom;
                sprite->yScale = 4096.0f * zoom;
                {
                    sprite->blob->output[gYStratumCfg->previousBlock + 0xe].renderStateFlags = 1;
                }
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
        } else {
            sprite = campD8MakeSprite(NULL, work->spriteSet, gYStratumCfg->previousBlock + 0xe);
            sprite->depth = 3.0f;
            fadeIn = Y_Misc_EaseValue(1, 0xff, 0, work->grow[0].a, 0xf);
            zoom = fclEaseInterpolate(1, 10.0f, 1.0f, (f32)work->grow[0].a, 15.0f);
            Y_Misc_EaseVec2(&point2, 0, 0x20, 0x244, 0x64,
                         0x172 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6), work->grow[0].a, 0xf);
            sprite->alphaCutoff = fadeIn;
            sprite->x = point2.x;
            sprite->y = point2.y;
            {
                sprite->blob->output[gYStratumCfg->previousBlock + 0xe].renderStateFlags = 0;
            }
            sprite->xScale = 4096.0f * zoom;
            sprite->yScale = 4096.0f * zoom;
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
        }
        zoom = fclEaseInterpolate(1, (f32)((gYStratumCfg->selectedBlock << 6) + 0x10), (f32)((gYStratumCfg->previousBlock << 6) + 0x10), (f32)work->grow[0].a, 15.0f);
        offset = gYStratumCfg->selectedBlock << 6;
        work->panelRect.height = (s32)(16.0f + zoom + (f32)offset - (f32)(offset + 0x10));
        work->panelPos.y = (f32)0x1b1 - zoom - (f32)((6 - work->blockCount) << 5);
        Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
        if (work->grow[0].a < 0xf) {
            work->grow[0].a++;
            done = 1;
        }
        work->stateFrame++;
        if (done == 0 && work->stateFrame >= 0x32) {
            work->counter[0].b = 0;
            work->counter[1].b = 0;
            work->grow[0].a = 0;
            for (n = 0; n < 6; n++) {
                gYStratumCfg->slot[n].frame = 0;
            }
            work->stateFrame = 0;
            work->state = 0x28;
        }
        break;
    }
    case Y_STRATUM_NEW_BLOCK_EXIT:
    {
        s32 k;
        YajimaVec2 baseV;
        u32 color;
        f32 rowY;
        s8 done;
        s32 m;
        s32 i;
        color = 0xffffffff;
        done = 0;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        if (Y_StParts_SlideSprite0(task, 17.0f, 17.0f, (f32)((6 - work->blockCount) * 0x20 + 0x20), -40.0f, 0xa) == 1) {
            done = 1;
        }
        rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
        if (Y_StParts_SlideSprite1(task, 452.0f, (f32)0x2e6, rowY, rowY, 0xa) == 1) {
            done = 1;
        }
        for (i = 0; i < gYStratumCfg->previousBlock; i++) {
            Y_Misc_EaseVec2(&baseV, 0, 0x110, 700, 0x19f, 0x19f, gYStratumCfg->slot[i].frame, 0xa);
            Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - (i << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            if (i == gYStratumCfg->previousBlock - 1) {
                Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - ((i + 1) << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            }
            for (m = 0; m < 7; m++) {
                Y_StParts_DrawSprite(task, 0x1e, baseV.x, (f32)(m * 8 + 0x167 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, 0x1a, baseV.x - 17.0f, (f32)(0x162 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0x1b, baseV.x - 15.0f, (f32)(0x174 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            if (i == gYStratumCfg->previousBlock - 1) {
                Y_StParts_DrawSprite(task, i + 0xf, baseV.x + 308.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x15, baseV.x + 250.0f, (f32)(0x181 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
            } else {
                Y_StParts_DrawSprite(task, i + 5, baseV.x + 308.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0xb, baseV.x + 250.0f, (f32)(0x181 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
            }
            if (gYStratumCfg->slot[i].frame < 0xa) {
                gYStratumCfg->slot[i].frame++;
                done = 1;
            }
        }
        if (gYStratumCfg->slotCount == 6) {
            color = Y_Misc_EaseValue(0, 0xff, 0, gYStratumCfg->slot[0].frame, 0xa);
            color = color | 0xffffff00;
            H_Maestro_DrawTexturedRect(4.0f, color, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (k = 0; k < gYStratumCfg->selectedBlock; k++) {
            color = Y_Misc_EaseValue(0, 0xff, 0, gYStratumCfg->slot[k].frame, 0xa);
            color = color | 0xffffff00;
            if (gYStratumCfg->slotFlag[k] == 0) {
                H_Maestro_DrawTexturedRect(4.0f, color, work->pos[k].x - 128.0f, work->pos[k].y - 64.0f, 0x100, 0x80, work->textureA[k]);
            } else if (gYStratumCfg->slotFlag[k] == 1 && k != 0) {
                H_Maestro_DrawTexturedRect(4.0f, color, work->pos[k].x - 128.0f, work->pos[k - 1].y - 64.0f, 0x100, 0x80, work->textureB[k - 1]);
            }
        }
        H_Maestro_DrawTexturedRect(4.0f, color, work->pos[gYStratumCfg->previousBlock - 1].x - 128.0f, work->pos[gYStratumCfg->previousBlock - 1].y - 64.0f, 0x100, 0x80, work->textureA[gYStratumCfg->previousBlock - 1]);
        Y_Misc_EaseVec2(&baseV, 0, 0x110, 700, 0x19f, 0x19f, gYStratumCfg->slot[0].frame, 0xa);
        work->panelPos.x = baseV.x - 16.0f;
        Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
        if (work->choiceMade == 1) {
            if (H_Fade_IsFadeOutDone() != 0) {
                datSetFlag(FLG_HERO_DIED, 0);
                return KWLNTASK_STOP;
            }
        } else if (done == 0 && work->reuseCfg != 1) {
            H_Fade_FadeOut();
            H_Fade_SetType(HFADE_TRANSITION2);
            work->choiceMade = 1;
        }
        break;
    }
    case Y_STRATUM_NEW_FIRST_BLOCK_REVEAL:
    {
        s32 m;
        s8 done;
        s32 offset;
        YajimaVec2 point2;
        f32 fadeIn;
        s32 j;
        s32 n;
        MaestroRenderNode* sprite;
        f32 rowY;
        f32 zoom;
        u32 alpha;
        s32 top;
        done = 0;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        rowY = (f32)((6 - work->blockCount) * 0x20 + 0x20);
        Y_StParts_SlideSprite0(task, 17.0f, 17.0f, rowY, rowY, 0);
        rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
        Y_StParts_SlideSprite1(task, 452.0f, 452.0f, rowY, rowY, 0);
        for (k = 0; k < gYStratumCfg->selectedBlock; k++) {
            Y_StParts_DrawSprite(task, 0x1d, 272.0f, (f32)(0x19f - (k << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            Y_StParts_DrawSprite(task, 0x1d, 272.0f, (f32)(0x19f - ((k + 1) << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            for (j = 0; j < 7; j++) {
                Y_StParts_DrawSprite(task, 0x1e, 272.0f, (f32)(j * 8 + 0x167 - ((6 - work->blockCount) << 5) - (k << 6)), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, 0x1c, 272.0f, (f32)(0x163 - ((6 - work->blockCount) << 5) - (k << 6)), 0.0f, 5.0f);
            Y_StParts_DrawSprite(task, k + 5, 580.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (k << 6)), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0xb, (f32)0x20a, (f32)(0x181 - ((6 - work->blockCount) << 5) - (k << 6)), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0x1a, 255.0f, (f32)(0x163 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0x1b, (f32)0x101, (f32)(0x174 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            if (work->grow[0].a >= 0xf) {
                fadeIn = Y_Misc_EaseValue(0, 0xff, 0, work->grow[1].a, 0xf);
                Y_StParts_DrawSprite(task, 0x15, (f32)0x20a, (f32)(0x181 - ((6 - work->blockCount) << 5) - (k << 6)), fadeIn, 3.0f);
            }
            if (work->grow[0].a >= 0xf) {
                 MaestroRenderNode* sprite;
                if (work->grow[1].a < 0xf) {
                    MaestroRenderNode* sprite;
                    sprite = campD8MakeSprite(NULL, work->spriteSet, gYStratumCfg->previousBlock + 0xe);
                    sprite->depth = 3.0f;
                    fadeIn = Y_Misc_EaseValue(0, 0, 0xff, work->grow[1].a, 0xf);
                    zoom = fclEaseInterpolate(0, 1.0f, 1.8f, (f32)work->grow[1].a, 15.0f);
                    offset = (gYStratumCfg->previousBlock - 1) << 6;
                    top = (6 - work->blockCount) << 5;
                    Y_Misc_EaseVec2(&point2, 0, 0x244, 0x238, 0x172 - top - offset, 0x166 - top - offset,
                                 work->grow[1].a, 0xf);
                    sprite->alphaCutoff = fadeIn;
                    sprite->x = point2.x;
                    sprite->y = point2.y;
                    sprite->xScale = 4096.0f * zoom;
                    sprite->yScale = 4096.0f * zoom;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    work->grow[1].a++;
                    done = 1;
                }
            } else {
                done = 1;
            }
        }
        if (gYStratumCfg->slotCount == 6) {
            H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (j = 0; j < gYStratumCfg->selectedBlock; j++) {
            if (gYStratumCfg->slotFlag[j] == 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[j].x - 128.0f, work->pos[j].y - 64.0f, 0x100, 0x80, work->textureA[j]);
            } else if (gYStratumCfg->slotFlag[j] == 1 && j != 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[j].x - 128.0f, work->pos[j - 1].y - 64.0f, 0x100, 0x80, work->textureB[j - 1]);
            }
        }
        alpha = Y_Misc_EaseValue(0, 0, 0xff, work->grow[0].a, 0xf);
        H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[gYStratumCfg->previousBlock - 1].x - 128.0f, work->pos[gYStratumCfg->previousBlock - 1].y - 64.0f, 0x100, 0x80, work->textureA[gYStratumCfg->previousBlock - 1]);
        if (work->grow[0].a < 0xf) {
            for (n = 0; n < 3; n++) {
                sprite = campD8MakeSprite(NULL, work->spriteSet, gYStratumCfg->previousBlock + 0xe);
                sprite->depth = 3.0f;
                fadeIn = Y_Misc_EaseValue(Y_EASE_COSINE_IN, 0xff, 0, work->grow[0].a, 0xf);
                zoom = fclEaseInterpolate(1, 10.0f, 1.0f, (f32)work->grow[0].a, 15.0f);
                Y_Misc_EaseVec2(&point2, 0, 0x20, 0x244, 0x64,
                             0x172 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6),
                             work->grow[0].a, 0xf);
                sprite->alphaCutoff = fadeIn;
                sprite->x = point2.x;
                sprite->y = point2.y;
                sprite->xScale = 4096.0f * zoom;
                sprite->yScale = 4096.0f * zoom;
                {
                    sprite->blob->output[gYStratumCfg->previousBlock + 0xe].renderStateFlags = 1;
                }
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
        } else {
            sprite = campD8MakeSprite(NULL, work->spriteSet, gYStratumCfg->previousBlock + 0xe);
            sprite->depth = 3.0f;
            fadeIn = Y_Misc_EaseValue(1, 0xff, 0, work->grow[0].a, 0xf);
            zoom = fclEaseInterpolate(1, 10.0f, 1.0f, (f32)work->grow[0].a, 15.0f);
            Y_Misc_EaseVec2(&point2, 0, 0x20, 0x244, 0x64,
                         0x172 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6), work->grow[0].a, 0xf);
            sprite->alphaCutoff = fadeIn;
            sprite->x = point2.x;
            sprite->y = point2.y;
            sprite->xScale = 4096.0f * zoom;
            sprite->yScale = 4096.0f * zoom;
            {
                sprite->blob->output[gYStratumCfg->previousBlock + 0xe].renderStateFlags = 0;
            }
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
        }
        zoom = fclEaseInterpolate(1, (f32)((gYStratumCfg->selectedBlock << 6) + 0x10), (f32)((gYStratumCfg->previousBlock << 6) + 0x10), (f32)work->grow[0].a, 15.0f);
        offset = gYStratumCfg->selectedBlock << 6;
        work->panelRect.height = (s32)(16.0f + zoom + (f32)offset - (f32)(offset + 0x10));
        work->panelPos.y = (f32)0x1b1 - zoom - (f32)((6 - work->visibleSlotCount) << 5);
        Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
        if (work->grow[0].a < 0xf) {
            work->grow[0].a++;
            done = 1;
        }
        work->stateFrame++;
        if (done == 0 && work->stateFrame >= 0x32) {
            work->counter[0].b = 0;
            work->counter[1].b = 0;
            work->grow[0].a = 0;
            for (m = 0; m < 6; m++) {
                gYStratumCfg->slot[m].frame = 0;
            }
            work->stateFrame = 0;
            work->state = 0x2a;
        }
        break;
    }
    case Y_STRATUM_NEW_FIRST_BLOCK_EXIT:
    {
        s8 done;
        s32 j;
        s32 i;
        YajimaVec2 baseV;
        f32 rowY;
        done = 0;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        if (Y_StParts_SlideSprite0(task, 17.0f, 17.0f, (f32)((6 - work->blockCount) * 0x20 + 0x20), -40.0f, 0xa) == 1) {
            done = 1;
        }
        rowY = (f32)(0x19c - (6 - work->blockCount) * 0x20);
        if (Y_StParts_SlideSprite1(task, 452.0f, (f32)0x2e6, rowY, rowY, 0xa) == 1) {
            done = 1;
        }
        for (i = 0; i < gYStratumCfg->previousBlock; i++) {
            Y_Misc_EaseVec2(&baseV, 0, 0x110, 700, 0x19f, 0x19f, gYStratumCfg->slot[i].frame, 0xa);
            Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - (i << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            Y_StParts_DrawSprite(task, 0x1d, baseV.x, (f32)(0x19f - ((i + 1) << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
            for (j = 0; j < 7; j++) {
                Y_StParts_DrawSprite(task, 0x1e, baseV.x, (f32)(j * 8 + 0x167 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 5.0f);
            }
            Y_StParts_DrawSprite(task, 0x1a, baseV.x - 17.0f, (f32)(0x163 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            Y_StParts_DrawSprite(task, 0x1b, baseV.x - 15.0f, (f32)(0x174 - ((6 - work->blockCount) << 5) - ((gYStratumCfg->previousBlock - 1) << 6)), 0.0f, 3.0f);
            if (i == gYStratumCfg->previousBlock - 1) {
                Y_StParts_DrawSprite(task, i + 0xf, baseV.x + 308.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x15, baseV.x + 250.0f, (f32)(0x181 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
            } else {
                Y_StParts_DrawSprite(task, i + 5, baseV.x + 308.0f, (f32)(0x172 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0xb, baseV.x + 250.0f, (f32)(0x181 - ((6 - work->blockCount) << 5) - (i << 6)), 0.0f, 3.0f);
            }
            if (gYStratumCfg->slot[i].frame < 0xa) {
                gYStratumCfg->slot[i].frame++;
                done = 1;
            }
        }
        if (gYStratumCfg->slotCount == 6) {
            alpha = Y_Misc_EaseValue(0, 0xff, 0, gYStratumCfg->slot[0].frame, 0xa);
            H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (i = 0; i < gYStratumCfg->selectedBlock; i++) {
            alpha = Y_Misc_EaseValue(0, 0xff, 0, gYStratumCfg->slot[i].frame, 0xa);
            if (gYStratumCfg->slotFlag[i] == 0) {
                H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[i].x - 128.0f, work->pos[i].y - 64.0f, 0x100, 0x80, work->textureA[i]);
            } else if (gYStratumCfg->slotFlag[i] == 1 && i != 0) {
                H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[i].x - 128.0f, work->pos[i - 1].y - 64.0f, 0x100, 0x80, work->textureB[i - 1]);
            }
        }
        Y_Misc_EaseVec2(&baseV, 0, 0x110, 700, 0x19f, 0x19f, gYStratumCfg->slot[0].frame, 0xa);
        work->panelPos.x = baseV.x - 16.0f;
        Y_Misc_SetBoxfillRect(work->panelSprite, work->panelPos, work->panelRect);
        if (work->choiceMade == 1) {
            if (H_Fade_IsFadeOutDone() != 0) {
                datSetFlag(FLG_HERO_DIED, 0);
                return KWLNTASK_STOP;
            }
        } else if (done == 0 && work->reuseCfg != 1) {
            H_Fade_FadeOut();
            H_Fade_SetType(HFADE_TRANSITION2);
            work->choiceMade = 1;
        }
        break;
    }
    case Y_STRATUM_RESET_LIST_TRIO:
    {
        s32 i;
            for (i = 0; i < 3; i++) {
                work->trio[i].a = 0;
                work->trio[i].b = 0;
                work->trio[i].fade = 0;
                work->trioDelay[i] = i * 2;
            }
            work->counter[31].a = 0;
            work->counter[31].b = 0;
            work->counter[31].c = 0;
            work->hold[1].a = 0;
            work->hold[1].b = 0;
            work->hold[1].c = 0;
            work->hold[0].a = 0;
            work->state = 0x2c;
    }
    case Y_STRATUM_FADE_FLOOR_LIST:
    {
        s32 k;
        s8 selected;
        s8 done;
        s32 i;
        YajimaVec2 label;
        YajimaVec2 point;
        s16 fade;
        s32 j;
        YMapSpriteCell *columnCell;
        f32 spriteY;
        f32 spriteX;
        s32 m;
        s32 n;
        YMapSpriteCell *cell;
        done = 0;
        Y_StParts_DrawWaveBackground(work, work->textureC[0]);
        cell = &sMapSpriteCells[1];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 3.0f);
        cell = &sMapSpriteCells[2];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 3.0f);
        cell = &sMapSpriteCells[0];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 3.0f);
        cell = &sMapSpriteCells[3];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)(cell->y - (6 - work->iconCount) * 0xe), 0.0f, 3.0f);
        work->spriteA->alphaCutoff = 0xff;
        work->spriteB->alphaCutoff = 0xff;
        for (m = 0; m < work->iconCount; m++) {
            cell = &sMapSpriteCells[5];
            point.x = (f32)cell->x;
            point.y = work->listPos[m].y;
            label.x = point.x - 240.0f;
            label.y = point.y - 3.0f;
            fade = Y_Misc_EaseValue(Y_EASE_COSINE_IN, 0, 0xff, work->hold[0].a, 0xf);
            Y_StParts_DrawFloorListRowFading(task, m, label, gYStratumCfg->entry[m + work->scroll].block,
                         gYStratumCfg->entry[m + work->scroll].floor, 1, fade);
            if (work->previousBlock != gYStratumCfg->entry[m + work->scroll].block &&
                work->previousFloor != gYStratumCfg->entry[m + work->scroll].floor) {
                if (work->listPair[m].a < 0xf) {
                    fade = Y_Misc_EaseValue(Y_EASE_COSINE_IN, 0, 0xff, work->listPair[m].a, 0xf);
                    work->icon[0][m]->depth = 3.0f;
                    work->icon[0][m]->x = point.x;
                    work->icon[0][m]->y = point.y;
                    work->icon[0][m]->alphaCutoff = fade;
                    work->icon[1][m]->depth = 3.0f;
                    work->icon[1][m]->x = point.x - 233.0f;
                    work->icon[1][m]->y = point.y;
                    work->icon[1][m]->alphaCutoff = fade;
                    work->listPair[m].a++;
                }
            }
            if (m != work->cursor) {
                if (work->previousBlock == gYStratumCfg->entry[m + work->scroll].block &&
                    work->previousFloor == gYStratumCfg->entry[m + work->scroll].floor) {
                    work->icon[3][m]->alphaCutoff = 0;
                    work->icon[3][m]->x = point.x - 233.0f;
                    work->icon[3][m]->y = point.y;
                    work->icon[3][m]->depth = 5.0f;
                    work->icon[2][m]->depth = 5.0f;
                    work->icon[2][m]->alphaCutoff = 0;
                    work->icon[2][m]->x = point.x;
                    work->icon[2][m]->y = point.y;
                    if (work->hold[0].a < 0xf) {
                        fade = Y_Misc_EaseValue(1, 0, 0xff, work->hold[0].a, 0xf);
                        work->spriteA->depth = 3.0f;
                        work->spriteA->alphaCutoff = fade;
                        work->spriteA->x = point.x;
                        work->spriteA->y = point.y;
                        work->spriteB->depth = 3.0f;
                        work->spriteB->alphaCutoff = fade;
                        work->spriteB->x = point.x - 233.0f;
                        work->spriteB->y = point.y;
                        work->hold[0].a++;
                        done = 1;
                    }
                } else {
                    work->icon[3][m]->alphaCutoff = 0;
                    work->icon[3][m]->x = point.x - 233.0f;
                    work->icon[3][m]->y = point.y;
                    work->icon[3][m]->depth = 5.0f;
                    work->icon[2][m]->depth = 5.0f;
                    work->icon[2][m]->alphaCutoff = 0;
                    work->icon[2][m]->x = point.x;
                    work->icon[2][m]->y = point.y;
                }
            } else {
                work->icon[3][m]->alphaCutoff = 0xff;
                work->icon[2][m]->alphaCutoff = 0xff;
                work->listPair[m].a = 0;
                work->icon[1][m]->depth = 3.0f;
                work->icon[1][m]->x = point.x - 233.0f;
                work->icon[1][m]->y = point.y;
                work->icon[1][m]->alphaCutoff = 0;
                work->icon[0][m]->depth = 5.0f;
                work->icon[0][m]->alphaCutoff = 0;
                work->icon[0][m]->x = point.x;
                work->icon[0][m]->y = point.y;
            }
        }
        /* as in case 35; here the first use is the row loop's compare, so the decrement sits in its preheader (0x00446dec) */
        selected = gYStratumCfg->entry[work->cursor + work->scroll].block;
        for (j = 0; j < work->visibleSlotCount; j++) {
            if (j == selected - 1) {
                work->extra[j]->alphaCutoff = 0xff;
                cell = &sMapSpriteCells[31];
                work->sprite[cell->frame]->depth = 4.0f;
                work->sprite[cell->frame]->alphaCutoff = 0;
                work->sprite[cell->frame]->x = (f32)cell->x;
                work->sprite[cell->frame]->y =
                    (f32)(cell->y - (j << 6) - ((6 - work->blockCount) << 5));
            } else {
                cell = &sMapSpriteCells[28];
                work->extra[j]->depth = 5.0f;
                work->extra[j]->alphaCutoff = 0;
                work->extra[j]->x = (f32)cell->x;
                work->extra[j]->y = (f32)(cell->y - (j << 6) - ((6 - work->blockCount) << 5));
            }
        }
        cell = &sMapSpriteCells[30];
        work->sprite[cell->frame]->depth = 3.0f;
        work->sprite[cell->frame]->alphaCutoff = 0;
        work->sprite[cell->frame]->x = (f32)cell->x;
        work->sprite[cell->frame]->y =
            (f32)(cell->y - ((gYStratumCfg->selectedBlock - 1) << 6) - ((6 - work->blockCount) << 5));
        cell = &sMapSpriteCells[29];
        work->sprite[cell->frame]->x = (f32)cell->x;
        work->sprite[cell->frame]->y =
            (f32)(cell->y - ((gYStratumCfg->selectedBlock - 1) << 6) - ((6 - work->blockCount) << 5));
        if (work->previousBlock != gYStratumCfg->selectedBlock) {
            sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
            fade = Y_Misc_EaseValue(1, 0, 0xff, work->hold[1].a, 7);
            if (work->hold[1].a < 7) {
                work->hold[1].a++;
                done = 1;
            }
            sprite->alphaCutoff = fade;
            sprite->depth = 3.0f;
            sprite->x = (f32)cell->x;
            sprite->y = (f32)(cell->y - ((work->markerFromBlock - 1) << 6) - ((6 - work->blockCount) << 5));
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
            for (i = 0; i < 3; i++) {
                if (work->trioDelay[i] < 1) {
                    columnCell = &sMapSpriteCells[29];
                    sprite = campD8MakeSprite(NULL, work->spriteSet, columnCell->frame);
                    Y_Misc_EaseVec2(&point, 0, columnCell->x + 1, columnCell->x + 1,
                                 columnCell->y - ((work->markerFromBlock - 1) << 6) - (6 - work->blockCount) * 0x20,
                                 columnCell->y - ((work->markerToBlock - 1) << 6) - (6 - work->blockCount) * 0x20, work->trio[i].b, 7);
                    if (work->trio[i].b < 7) {
                        work->trio[i].b++;
                        done = 1;
                    }
                    sprite->alphaCutoff = 0xff - 0xff / (i + 1);
                    sprite->depth = 5.0f;
                    sprite->x = point.x;
                    sprite->y = point.y;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                } else {
                    work->trioDelay[i]--;
                    done = 1;
                }
            }
        }
        cell = &sMapSpriteCells[32];
        Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)(cell->y - ((selected - 1) << 6) - ((6 - work->blockCount) << 5)), 0.0f, 4.0f);
        for (n = 0; n < work->visibleSlotCount; n++) {
            for (k = 0; k < 7; k++) {
                cell = &sMapSpriteCells[35];
                Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)(cell->y + k * 8 - ((6 - work->blockCount) << 5) - (n << 6)), 0.0f, 5.0f);
            }
        }
        for (m = 0; m < work->visibleSlotCount + 1; m++) {
            cell = &sMapSpriteCells[34];
            Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)(cell->y - (m << 6) - ((6 - work->blockCount) << 5)), 0.0f, 5.0f);
        }
        if (work->listCount > 6) {
            cell = &sMapSpriteCells[11];
            Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 4.0f);
            cell = &sMapSpriteCells[12];
            Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)cell->y, 0.0f, 4.0f);
            cell = &sMapSpriteCells[13];
            Y_StParts_DrawSprite(task, cell->frame, (f32)cell->x, (f32)0x101 - work->scrollBarStep * (f32)work->scroll, 0.0f, 3.0f);
        }
        for (i = 0; i < work->visibleSlotCount; i++) {
            if (work->grow[i].delay == 0) {
                YMapSpriteCell *cell;
                if (work->grow[i].a <= 0) {
                    cell = &sMapSpriteCells[33];
                    if (gYStratumCfg->entry[work->cursor + work->scroll].block - 1 == i) {
                        fade = Y_Misc_EaseValue(1, 0xff, 0, work->grow[i].a, 1);
                    } else {
                        fade = Y_Misc_EaseValue(1, 0, 0xff, work->grow[i].a, 1);
                    }
                    spriteY = (f32)(cell->y - (i << 6) - ((6 - work->blockCount) << 5) + 0x20) - 32.0f;
                    spriteX = (f32)cell->x;
                    sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                    sprite->depth = 4.0f;
                    sprite->x = spriteX;
                    sprite->y = spriteY;
                    sprite->alphaCutoff = fade;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                    work->grow[i].a++;
                } else if (gYStratumCfg->entry[work->cursor + work->scroll].block - 1 == i) {
                    cell = &sMapSpriteCells[33];
                    spriteY = (f32)(cell->y - (i << 6) - ((6 - work->blockCount) << 5) + 0x20) - 32.0f;
                    spriteX = (f32)cell->x;
                    sprite = campD8MakeSprite(NULL, work->spriteSet, cell->frame);
                    sprite->depth = 4.0f;
                    sprite->x = spriteX;
                    sprite->y = spriteY;
                    sprite->alphaCutoff = 0;
                    campD8SetSprite(sprite, 1);
                    campD8SubmitSprite(sprite);
                }
            } else {
                work->grow[i].delay--;
            }
        }
        if (gYStratumCfg->slotCount == 6) {
            H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos3[1].x, work->pos3[1].y, 0x100, 0x1c0, work->textureC[1]);
        }
        for (n = 0; n < gYStratumCfg->slotCount; n++) {
            if (gYStratumCfg->slotFlag[n] == 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[n].x - 128.0f, work->pos[n].y - 64.0f, 0x100, 0x80, work->textureA[n]);
            } else if (gYStratumCfg->slotFlag[n] == 1 && n != 0) {
                H_Maestro_DrawTexturedRect(4.0f, 0xffffffff, work->pos[n].x - 128.0f, work->pos[n - 1].y - 64.0f, 0x100, 0x80, work->textureB[n - 1]);
            }
        }
        if (work->choiceMade == 1) {
            if (H_Fade_IsFadeOutDone() != 0) {
                Y_StParts_HideAllSprites(task);
                H_Fade_FadeIn();
                work->state = 0x2f;
            }
        } else if (work->previousBlock == gYStratumCfg->selectedBlock && work->previousFloor == gYStratumCfg->selectedFloor) {
            H_Fade_FadeOut();
            H_Fade_SetType(HFADE_TRANSITION2);
            work->choiceMade = 1;
        } else if (done == 0) {
            if (work->reuseCfg == 1) {
                work->state = 0x23;
            } else {
                Y_StParts_HideAllSprites(task);
                work->state = 0x2d;
            }
        }
        break;
    }
    case Y_STRATUM_START_ENTRY_SCRIPT:
    {
            if (work->scriptTask != NULL) {
                work->scriptTask = NULL;
            }
            work->scriptTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, work->scriptMemory, work->scriptSize,
                                                             Y_StParts_GetEntryScriptIndex(task, work->cursor + work->scroll) + 1);
            work->state = 0x30;
            break;
    }
    case Y_STRATUM_FADE_OUT:
    {
            H_Fade_FadeOut();
            H_Fade_SetType(HFADE_TRANSITION2);
            work->state = 0x2f;
            break;
    }
    case Y_STRATUM_WAIT_FADE_STOP:
    {
            if (H_Fade_IsFadeOutDone() != 0) {
                datSetFlag(FLG_HERO_DIED, 0);
                return KWLNTASK_STOP;
            }
            break;
    }
    case Y_STRATUM_DELAY_STOP:
    {
            work->exitFrameCount++;
            if (work->exitFrameCount >= 0x14) {
                datSetFlag(FLG_HERO_DIED, 0);
                return KWLNTASK_STOP;
            }
            break;
    }
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop
/* measured: Y_StParts_DestroyStratumPartsProcTask nd 628 -> 0 with opt_loop_invariants (retail hoists the grid row addresses out of the inner loops) */
#pragma push
#pragma opt_loop_invariants on
/* Destroy callback of the stratum parts (Terminal Point) task: destroys the textures, releases both sprite sets,
 * submits every sprite and frees the title mesh and the work. */
// FUN_00447AD0
void Y_StParts_DestroyStratumPartsProcTask(KwlnTask *task)
{
    YMapMemberWork *work;
    s32 j;
    s32 k;
    s32 i;

    work = task->workData;
    for (i = 0; i < 6; i++) {
        if (work->textureA[i] != NULL) {
            RwTextureDestroy(work->textureA[i]);
            work->textureA[i] = NULL;
        }
    }
    for (i = 0; i < 5; i++) {
        if (work->textureB[i] != NULL) {
            RwTextureDestroy(work->textureB[i]);
            work->textureB[i] = NULL;
        }
    }
    for (i = 0; i < 2; i++) {
        if (work->textureC[i] != NULL) {
            RwTextureDestroy(work->textureC[i]);
            work->textureC[i] = NULL;
        }
    }
    if (work->spriteSet != 0) {
        campD8FreeSpritePack(work->spriteSet);
        work->spriteSet = 0;
    }
    if (work->spriteSet2 != 0) {
        campD8FreeSpritePack(work->spriteSet2);
        work->spriteSet2 = 0;
    }
    for (i = 0; i < 0x38; i++) {
        if (work->sprite[i] != NULL) {
            campD8SubmitSprite(work->sprite[i]);
            work->sprite[i] = NULL;
        }
    }
    for (i = 0; i < 6; i++) {
        if (work->icon[0][i] != NULL) {
            campD8SubmitSprite(work->icon[0][i]);
            work->icon[0][i] = NULL;
        }
        if (work->icon[1][i] != NULL) {
            campD8SubmitSprite(work->icon[1][i]);
            work->icon[1][i] = NULL;
        }
        if (work->icon[3][i] != NULL) {
            campD8SubmitSprite(work->icon[3][i]);
            work->icon[3][i] = NULL;
        }
        if (work->icon[2][i] != NULL) {
            campD8SubmitSprite(work->icon[2][i]);
            work->icon[2][i] = NULL;
        }
        for (j = 0; j < 3; j++) {
            for (k = 0; k < 12; k++) {
                if (work->grid[i][j][k] != NULL) {
                    campD8SubmitSprite(work->grid[i][j][k]);
                    work->grid[i][j][k] = NULL;
                }
            }
        }
    }
    for (i = 0; i < 6; i++) {
        if (work->extra[i] != NULL) {
            campD8SubmitSprite(work->extra[i]);
            work->extra[i] = NULL;
        }
    }
    if (work->spriteA != NULL) {
        campD8SubmitSprite(work->spriteA);
        work->spriteA = NULL;
    }
    if (work->spriteB != NULL) {
        campD8SubmitSprite(work->spriteB);
        work->spriteB = NULL;
    }
    if (work->reuseCfg == 0) {
        K_Scene_SetFieldResVisible(1, 0);
        Y_StParts_FreeStratumCfg();
        RwFree(work->scriptMemory);
    }
    if (gSmapTask != NULL) {
        kwlnTaskDestroyWithHierarchy(gSmapTask);
        gSmapTask = NULL;
    }
    opTitleFreeMesh(work->effect);
    RwFree(task->workData);
}
#pragma pop

/* Create the 'y_StratumParts_proc' task (priority 0x106f): stores the mode and flag arguments, the title mesh
 * (opTitleCreateMesh) used for the background and the cursor pulse delays, and sets FLG_HERO_DIED (which the date
 * HUD treats as 'hide'). */
// FUN_00447E70
KwlnTask *Y_StParts_CreateStratumPartsProcTask(KwlnTask *parent, u8 mode, u8 flag)
{
    KwlnTask *task;
    YMapMemberWork *work;

    work = RwCalloc(1, sizeof(YMapMemberWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "y_StratumParts_proc", Y_StParts_UpdateStratumPartsProcTask, Y_StParts_DestroyStratumPartsProcTask, work);
    work->state = 0;
    work->unused030c = 1.0f;
    work->cursor = 0;
    work->scroll = 0;
    work->reuseCfg = flag;
    work->mode = mode;
    work->exitFrameCount = 0;
    work->stateFrame = 0;
    work->choiceMade = 0;
    work->unused0259 = 0;
    work->frame = 0;
    work->effect = opTitleCreateMesh(1, 0x18, 0x10);
    work->pulseDelay[0] = 0;
    work->pulseDelay[1] = 6;
    work->pulse[1] = 0;
    work->pulse[0] = 0;
    datSetFlag(FLG_HERO_DIED, 1);
    return task;
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* measured: Y_StParts_GetEntryCursorPos with opt_propagation left on 28 edit instructions, with opt_loop_invariants off 8 (the entry count is
   re-read in the loop); with both as below, 2. */
// Provisional name: the cursor position formula and the empty counting loop of a NONMATCHING body: the retail loop result is unused, so only (block of entry, sMapSpriteCells[33]) is certain
// FUN_00447F90 NONMATCHING
#ifdef NON_MATCHING
RwV2d Y_StParts_GetEntryCursorPos(KwlnTask *task, char entryIndex)
{
    // Residual: 2 edit instructions, one load placed differently.  Retail evaluates the entry index first (`dsll32/dsra32/sll` on
    // the slot, then `lw` of gYStratumCfg at 0x00447fa0); b210 loads the pointer first whenever the index is a lone narrowed
    // parameter (30 spellings in the build lab).  Index-first appears when `slot * 4` is shared with a second use, and the empty
    // counting loop is where retail lost one: with the body `if (entry[i].id == entry[slot].id) { row = i; }` and `row` never
    // read, the function measures 0 edit instructions and the loop is emitted empty with its three short-loop nops, as here.
    // Not applied: the body is a guess about code the compiler removed, and it needs a local nobody reads.
    // Refused (ruling): the 0-edit spelling is `for (i = 0; i < gYStratumCfg->entryCount; i++) { if (gYStratumCfg->entry[i].id == gYStratumCfg->entry[slot].id) { row = i; } }` with an unread `s32 row;` -- a dead local whose only effect is codegen shape.
    RwV2d position;
    f32 cursorY;
    s8 block;
    s32 i;
    YMapSpriteCell *cell;

    block = gYStratumCfg->entry[entryIndex].block;
    cell = &sMapSpriteCells[33];
    cursorY = (f32)(cell->y - ((block - 1) << 6) - ((6 - ((YMapMemberWork *)task->workData)->blockCount) << 5) + 0x20);
    for (i = 0; i < gYStratumCfg->entryCount; i++) {
    }
    position.y = cursorY - 32.0f;
    position.x = (f32)cell->x;
    return position;
}
#else
INCLUDE_ASM("Yajima/y_stparts", Y_StParts_GetEntryCursorPos);
#endif

#pragma pop
#pragma push
#pragma opt_loop_invariants on
/* Draw one row (cursor, marker and floor number digits) of the Terminal Point floor list. Draws one row of the
 * Terminal Point floor list: the pulsing cursor arrows (sprites 9 and 0x36 eased with fclEaseInterpolate over 23
 * frames) when index == the cursor row, the marker 0x26 for the row equal to the current selection (selectedBlock
 * / selectedFloor). */
// FUN_00448060
void Y_StParts_DrawFloorListRow(KwlnTask *task, s8 rowIndex, YajimaVec2 rowPosition, s8 block, s16 floor, s8 markersEnabled)
{
    f32 alpha;
    MaestroRenderNode *sprite;
    YMapMemberWork *work;
    YajimaVec2 *shift;
    s16 onesDigit;
    s32 i;
    s32 j;
    s8 current;
    s16 hundredsDigit;
    f32 easedX;
    s16 tensDigit;

    work = task->workData;
    tensDigit = 0;
    hundredsDigit = 0;
    current = work->cursor;
    if (markersEnabled == 0) {
        current = -1;
    }
    for (j = 0; j < 0x100; j++) {
    }
    shift = &rowPosition;
    shift->x = shift->x + 127.0f;
    shift->y = shift->y + 10.0f;
    if (rowIndex == current) {
        for (i = 0; i < 2; i++) {
            alpha = 255.0f;
            if (work->pulseDelay[i] == 0) {
                if (work->pulse[i] < 0x17) {
                    work->pulse[i] = work->pulse[i] + 1;
                }
                alpha = fclEaseInterpolate(2, 0.0f, 255.0f, (f32)work->pulse[i], 23.0f);
            } else {
                work->pulseDelay[i] = work->pulseDelay[i] - 1;
            }
            easedX = fclEaseInterpolate(1, rowPosition.x, 15.0f + rowPosition.x, (f32)work->pulse[i], 23.0f);
            Y_StParts_DrawSprite(task, 9, easedX - 90.0f + 20.0f * (f32)(1 - i), rowPosition.y, alpha, 3.0f);
            easedX = fclEaseInterpolate(1, rowPosition.x, rowPosition.x - 15.0f, (f32)work->pulse[i], 23.0f);
            Y_StParts_DrawSprite(task, 0x36, 61.0f + easedX + 20.0f * (f32)i, rowPosition.y, alpha, 3.0f);
        }
        if (work->pulse[1] == 0x17) {
            for (j = 0; j < 2; j++) {
                work->pulse[j] = 0;
                work->pulseDelay[j] = j * 6;
            }
        }
    } else {
        if (gYStratumCfg->selectedBlock == block && gYStratumCfg->selectedFloor == floor && markersEnabled == 1) {
            for (i = 0; i < 2; i++) {
                Y_StParts_DrawSprite(task, 0x26, (rowPosition.x - 90.0f) + 20.0f * (f32)i, 2.0f + rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x26, 61.0f + rowPosition.x + 20.0f * (f32)i, 2.0f + rowPosition.y, 0.0f, 3.0f);
            }
        }
    }
    if (floor < 10) {
        onesDigit = floor;
        if (rowIndex != current) {
            if (gYStratumCfg->selectedBlock == block && gYStratumCfg->selectedFloor == floor && markersEnabled == 1) {
                Y_StParts_DrawSprite(task, floor + 0x28, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
            } else {
                Y_StParts_DrawSprite2(task, floor + 0xb, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
            }
        }
    } else if (floor < 100) {
        tensDigit = floor / 10;
        onesDigit = floor % 10;
        if (rowIndex != current) {
            if (gYStratumCfg->selectedBlock == block && gYStratumCfg->selectedFloor == floor && markersEnabled == 1) {
                Y_StParts_DrawSprite(task, tensDigit + 0x28, rowPosition.x - 30.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, onesDigit + 0x28, rowPosition.x - 10.0f, rowPosition.y, 0.0f, 3.0f);
            } else {
                Y_StParts_DrawSprite2(task, tensDigit + 0xb, rowPosition.x - 30.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, onesDigit + 0xb, rowPosition.x - 10.0f, rowPosition.y, 0.0f, 3.0f);
            }
        }
    } else {
        hundredsDigit = floor / 100;
        tensDigit = (floor - hundredsDigit * 100) / 10;
        onesDigit = floor - (hundredsDigit * 100 + tensDigit * 10);
        if (rowIndex != current) {
            if (gYStratumCfg->selectedBlock == block && gYStratumCfg->selectedFloor == floor && markersEnabled == 1) {
                Y_StParts_DrawSprite(task, hundredsDigit + 0x28, rowPosition.x - 40.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, tensDigit + 0x28, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, onesDigit + 0x28, rowPosition.x, rowPosition.y, 0.0f, 3.0f);
            } else {
                Y_StParts_DrawSprite2(task, hundredsDigit + 0xb, rowPosition.x - 40.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, tensDigit + 0xb, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, onesDigit + 0xb, rowPosition.x, rowPosition.y, 0.0f, 3.0f);
            }
        }
    }
    if (rowIndex != current) {
        if (gYStratumCfg->selectedBlock == block && gYStratumCfg->selectedFloor == floor && markersEnabled == 1) {
            sprite = campD8MakeSprite(NULL, work->spriteSet, 0x32);
            sprite->alphaCutoff = 0;
            if (floor < 10) {
                sprite->x = 4.0f + rowPosition.x;
            } else if (floor < 100) {
                sprite->x = 14.0f + rowPosition.x;
            } else {
                sprite->x = 24.0f + rowPosition.x;
            }
            sprite->y = rowPosition.y;
            sprite->depth = 3.0f;
            campD8SetSprite(sprite, 1);
            campD8SubmitSprite(sprite);
            return;
        }
        sprite = campD8MakeSprite(NULL, work->spriteSet, 0x1a);
        sprite->alphaCutoff = 0;
        if (floor < 10) {
            sprite->x = 4.0f + rowPosition.x;
        } else if (floor < 100) {
            sprite->x = 14.0f + rowPosition.x;
        } else {
            sprite->x = 24.0f + rowPosition.x;
        }
        sprite->y = rowPosition.y;
        sprite->depth = 3.0f;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        return;
    }
    if (floor < 10) {
        Y_StParts_DrawSprite(task, 0x19, 4.0f + rowPosition.x, rowPosition.y, 0.0f, 3.0f);
        Y_StParts_DrawSprite(task, onesDigit + 0xf, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
        return;
    }
    if (floor < 100) {
        Y_StParts_DrawSprite(task, 0x19, 14.0f + rowPosition.x, rowPosition.y, 0.0f, 3.0f);
        Y_StParts_DrawSprite(task, tensDigit + 0xf, rowPosition.x - 30.0f, rowPosition.y, 0.0f, 3.0f);
        Y_StParts_DrawSprite(task, onesDigit + 0xf, rowPosition.x - 10.0f, rowPosition.y, 0.0f, 3.0f);
        return;
    }
    Y_StParts_DrawSprite(task, 0x19, 24.0f + rowPosition.x, rowPosition.y, 0.0f, 3.0f);
    Y_StParts_DrawSprite(task, hundredsDigit + 0xf, rowPosition.x - 40.0f, rowPosition.y, 0.0f, 3.0f);
    Y_StParts_DrawSprite(task, tensDigit + 0xf, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
    Y_StParts_DrawSprite(task, onesDigit + 0xf, rowPosition.x, rowPosition.y, 0.0f, 3.0f);
}

#pragma pop
#pragma opt_propagation reset
#pragma push
#pragma opt_loop_invariants on
/* Draw one floor list row with a fade value (the version used while the list fades). */
// FUN_00448CF0
void Y_StParts_DrawFloorListRowFading(KwlnTask *task, s8 rowIndex, YajimaVec2 rowPosition, s8 block, s16 floor, s8 markersEnabled, s32 fadeAlpha)
{
    s16 ones;
    f32 alpha;
    s32 j;
    f32 ease;
    YMapMemberWork *work;
    s16 tens;
    YajimaVec2 *shift;
    MaestroRenderNode *selSprite;
    s32 i;
    MaestroRenderNode *sprite;
    s16 hundreds;
    s8 current;
    MaestroRenderNode *curSprite;

    work = task->workData;
    tens = 0;
    hundreds = 0;
    current = work->cursor;
    if (markersEnabled == 0) {
        current = -1;
    }
    for (j = 0; j < 0x100; j++) {
    }
    shift = &rowPosition;
    shift->x = shift->x + 127.0f;
    shift->y = shift->y + 10.0f;
    if (rowIndex == current) {
        for (i = 0; i < 2; i++) {
            alpha = 255.0f;
            if (work->pulseDelay[i] == 0) {
                if (work->pulse[i] < 0x17) {
                    work->pulse[i] = work->pulse[i] + 1;
                }
                alpha = fclEaseInterpolate(2, 0.0f, 255.0f, (f32)work->pulse[i], 23.0f);
            } else {
                work->pulseDelay[i] = work->pulseDelay[i] - 1;
            }
            ease = fclEaseInterpolate(1, rowPosition.x, 15.0f + rowPosition.x, (f32)work->pulse[i], 23.0f);
            Y_StParts_DrawSprite(task, 9, ease - 90.0f + 20.0f * (f32)(1 - i), rowPosition.y, alpha, 3.0f);
            ease = fclEaseInterpolate(1, rowPosition.x, rowPosition.x - 15.0f, (f32)work->pulse[i], 23.0f);
            Y_StParts_DrawSprite(task, 0x36, 61.0f + ease + 20.0f * (f32)i, rowPosition.y, alpha, 3.0f);
        }
        if (work->pulse[1] == 0x17) {
            for (j = 0; j < 2; j++) {
                work->pulse[j] = 0;
                work->pulseDelay[j] = j * 6;
            }
        }
    } else {
        if (gYStratumCfg->selectedBlock == block && gYStratumCfg->selectedFloor == floor && markersEnabled == 1) {
            for (i = 0; i < 2; i++) {
                Y_StParts_DrawSprite(task, 0x26, (rowPosition.x - 90.0f) + 20.0f * (f32)i, 2.0f + rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, 0x26, 61.0f + rowPosition.x + 20.0f * (f32)i, 2.0f + rowPosition.y, 0.0f, 3.0f);
            }
        }
    }
    if (floor < 10) {
        ones = floor;
        if (rowIndex != current) {
            if (work->previousBlock == block && work->previousFloor == floor && markersEnabled == 1) {
                Y_StParts_DrawSprite2(task, floor + 0xb, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, floor + 0x28, rowPosition.x - 20.0f, rowPosition.y, (f32)fadeAlpha, 3.0f);
            } else {
                Y_StParts_DrawSprite2(task, floor + 0xb, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
            }
        }
    } else if (floor < 100) {
        tens = floor / 10;
        ones = floor % 10;
        if (rowIndex != current) {
            if (work->previousBlock == block && work->previousFloor == floor && markersEnabled == 1) {
                Y_StParts_DrawSprite2(task, tens + 0xb, rowPosition.x - 30.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, ones + 0xb, rowPosition.x - 10.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, tens + 0x28, rowPosition.x - 30.0f, rowPosition.y, (f32)fadeAlpha, 3.0f);
                Y_StParts_DrawSprite(task, ones + 0x28, rowPosition.x - 10.0f, rowPosition.y, (f32)fadeAlpha, 3.0f);
            } else {
                Y_StParts_DrawSprite2(task, tens + 0xb, rowPosition.x - 30.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, ones + 0xb, rowPosition.x - 10.0f, rowPosition.y, 0.0f, 3.0f);
            }
        }
    } else {
        hundreds = floor / 100;
        tens = (floor - hundreds * 100) / 10;
        ones = floor - (hundreds * 100 + tens * 10);
        if (rowIndex != current) {
            if (work->previousBlock == block && work->previousFloor == floor && markersEnabled == 1) {
                Y_StParts_DrawSprite2(task, hundreds + 0xb, rowPosition.x - 40.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, tens + 0xb, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, ones + 0xb, rowPosition.x, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite(task, hundreds + 0x28, rowPosition.x - 40.0f, rowPosition.y, (f32)fadeAlpha, 3.0f);
                Y_StParts_DrawSprite(task, tens + 0x28, rowPosition.x - 20.0f, rowPosition.y, (f32)fadeAlpha, 3.0f);
                Y_StParts_DrawSprite(task, ones + 0x28, rowPosition.x, rowPosition.y, (f32)fadeAlpha, 3.0f);
            } else {
                Y_StParts_DrawSprite2(task, hundreds + 0xb, rowPosition.x - 40.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, tens + 0xb, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
                Y_StParts_DrawSprite2(task, ones + 0xb, rowPosition.x, rowPosition.y, 0.0f, 3.0f);
            }
        }
    }
    if (rowIndex != current) {
        if (work->previousBlock == block && work->previousFloor == floor && markersEnabled == 1) {
            selSprite = campD8MakeSprite(NULL, work->spriteSet, 0x1a);
            selSprite->alphaCutoff = 0;
            if (floor < 10) {
                selSprite->x = 4.0f + rowPosition.x;
            } else if (floor < 100) {
                selSprite->x = 14.0f + rowPosition.x;
            } else {
                selSprite->x = 24.0f + rowPosition.x;
            }
            selSprite->y = rowPosition.y;
            selSprite->depth = 3.0f;
            campD8SetSprite(selSprite, 1);
            campD8SubmitSprite(selSprite);
            selSprite = campD8MakeSprite(NULL, work->spriteSet, 0x32);
            selSprite->alphaCutoff = fadeAlpha;
            if (floor < 10) {
                selSprite->x = 4.0f + rowPosition.x;
            } else if (floor < 100) {
                selSprite->x = 14.0f + rowPosition.x;
            } else {
                selSprite->x = 24.0f + rowPosition.x;
            }
            selSprite->y = rowPosition.y;
            selSprite->depth = 3.0f;
            campD8SetSprite(selSprite, 1);
            campD8SubmitSprite(selSprite);
            return;
        }
        sprite = campD8MakeSprite(NULL, work->spriteSet, 0x1a);
        sprite->alphaCutoff = 0;
        if (floor < 10) {
            sprite->x = 4.0f + rowPosition.x;
        } else if (floor < 100) {
            sprite->x = 14.0f + rowPosition.x;
        } else {
            sprite->x = 24.0f + rowPosition.x;
        }
        sprite->y = rowPosition.y;
        sprite->depth = 3.0f;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
        return;
    }
    curSprite = campD8MakeSprite(NULL, work->spriteSet, 0x19);
    curSprite->alphaCutoff = 0;
    if (floor < 10) {
        curSprite->x = 4.0f + rowPosition.x;
    } else if (floor < 100) {
        curSprite->x = 14.0f + rowPosition.x;
    } else {
        curSprite->x = 24.0f + rowPosition.x;
    }
    curSprite->y = rowPosition.y;
    curSprite->depth = 3.0f;
    campD8SetSprite(curSprite, 1);
    campD8SubmitSprite(curSprite);
    if (floor < 10) {
        Y_StParts_DrawSprite(task, 0x19, 4.0f + rowPosition.x, rowPosition.y, 0.0f, 3.0f);
        Y_StParts_DrawSprite(task, ones + 0xf, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
        return;
    }
    if (floor < 100) {
        Y_StParts_DrawSprite(task, 0x19, 14.0f + rowPosition.x, rowPosition.y, 0.0f, 3.0f);
        Y_StParts_DrawSprite(task, tens + 0xf, rowPosition.x - 30.0f, rowPosition.y, 0.0f, 3.0f);
        Y_StParts_DrawSprite(task, ones + 0xf, rowPosition.x - 10.0f, rowPosition.y, 0.0f, 3.0f);
        return;
    }
    Y_StParts_DrawSprite(task, 0x19, 24.0f + rowPosition.x, rowPosition.y, 0.0f, 3.0f);
    Y_StParts_DrawSprite(task, hundreds + 0xf, rowPosition.x - 40.0f, rowPosition.y, 0.0f, 3.0f);
    Y_StParts_DrawSprite(task, tens + 0xf, rowPosition.x - 20.0f, rowPosition.y, 0.0f, 3.0f);
    Y_StParts_DrawSprite(task, ones + 0xf, rowPosition.x, rowPosition.y, 0.0f, 3.0f);
}
#pragma pop

/* measured: Y_StParts_GetEntryScriptIndex nd 101 -> 0 (retail hoists the config entry and the table address out of the loop) */
#pragma push
#pragma opt_loop_invariants on
// FUN_00449C90
char Y_StParts_GetEntryScriptIndex(KwlnTask *task, char entryIndex)
{
    YStratumCfgEntry *entry;
    s32 i;
    /* Static pair index, not visible row. VILLAGE.BF runs index + 1 (miss: proc 0). See docs/modder-joins.md#terminal-point. */
    for (i = 0; i < 0x1e; i++) {
        const YStratumCfgEntry *tableRow = &sStratumCfgEntryTable[i];

        if (gYStratumCfg->entry[entryIndex].block == tableRow->block && tableRow->floor == gYStratumCfg->entry[entryIndex].floor) {
            return i;
        }
    }
    return -1;
}
#pragma pop

// FUN_00449D10
void Y_StParts_ClearSpriteCounters(KwlnTask *task)
{
    YMapMemberWork *work;
    YMapCounter *counter;
    s32 i;

    work = task->workData;
    for (i = 0; i < 0x38; i++) {
        counter = &work->counter[i];
        counter->a = 0;
        counter->b = 0;
        counter->c = 0;
    }
}

#pragma opt_dead_assignments reset
/* Put the list cursor on the row of the currently selected floor. Advances cursor / scroll one row at a time
 * (wrapping, scrolling when more than 6 rows) until the entry's value equals gYStratumCfg->selectedFloor (the
 * floor the screen was opened on), updating cursorPos via Y_StParts_GetEntryCursorPos. */
// FUN_00449D60
void Y_StParts_MoveCursorToSelectedFloor(KwlnTask *task)
{
    YMapMemberWork *work;
    RwV2d cursorPos;
    s16 rowFound;
    YStratumCfgEntry *entry;

    work = task->workData;
    rowFound = 0;
    do {
        if (work->listCount < 7) {
            if (work->iconCount - 1 > work->cursor) {
                work->cursor++;
            } else {
                work->cursor = 0;
            }
        } else {
            s8 cur = work->cursor;
            s8 cnt = work->iconCount;

            if (cur < cnt - 2) {
                work->cursor = cur + 1;
            } else if (work->scroll < work->listCount - cnt) {
                work->scroll++;
            } else if (cur < cnt - 1) {
                work->cursor = cur + 1;
            } else {
                work->cursor = 0;
                work->scroll = 0;
            }
        }
        cursorPos = Y_StParts_GetEntryCursorPos(task, work->cursor + work->scroll);
        work->cursorPos = cursorPos;
        entry = &gYStratumCfg->entry[work->cursor + work->scroll];
        if (entry->floor == gYStratumCfg->selectedFloor) {
            rowFound = 1;
        }
    } while (rowFound == 0);
}

#pragma push
#pragma opt_loop_invariants on
// FUN_00449ED0
void Y_StParts_InitStratumCfg(void)
{
    s32 i;
    s32 flag;

    gYStratumCfg = RwCalloc(1, sizeof(YStratumCfg), rwMEMHINTDUR_GLOBAL);
    for (i = 0; i < 0x1e; i++) {
        gYStratumCfg->entry[i].block = 0;
        gYStratumCfg->entry[i].floor = 0;
    }
    gYStratumCfg->entryCount = 0;
    gYStratumCfg->selectedFloor = 1;
    gYStratumCfg->selectedBlock = 1;
    gYStratumCfg->unk_a5 = 0;
    gYStratumCfg->screenMode = 0;
    gYStratumCfg->slotCount = 1;
    flag = 2;
    for (i = 0; i < 6; i++) {
        gYStratumCfg->slotFlag[i] = flag;
    }
}
#pragma pop

// FUN_00449FA0

void Y_StParts_FreeStratumCfg(void)

{
  if (gYStratumCfg != 0) {
    RwFree(gYStratumCfg);
    gYStratumCfg = 0;
  }
  return;
}

/* Slide sprite 0 (the left frame bar) of the Terminal Point screen into place; returns 1 while moving. Eases
 * (Y_Misc_EaseVec2, linear) a position from (fromX, fromY) to (toX, toY) over `duration` frames with counter0 of
 * the work (0 duration = jump) and draws sprite 0 of the resource's sprite set there at depth 3; returns 1 while
 * it is still moving. */
// FUN_00449FE0
s8 Y_StParts_SlideSprite0(KwlnTask *task, float startX, float endX, float startY, float endY, short frames)
{
    YPositionWork *work;
    MaestroRenderNode *sprite;
    RwV2d position;
    s8 moving;

    work = task->workData;
    moving = 0;
    if (frames == 0) {
        position.x = endX;
        position.y = endY;
    } else {
        Y_Misc_EaseVec2(&position, 0, (short)(int)startX, (short)(int)endX, (short)(int)startY, (short)(int)endY,
                     work->counter0, frames);
        if (work->counter0 < frames) {
            work->counter0 += 1;
            moving = 1;
        }
    }
    sprite = campD8MakeSprite(NULL, work->resource, 0);
    sprite->alphaCutoff = 0;
    sprite->x = position.x;
    sprite->y = position.y;
    sprite->depth = 3.0f;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    return moving;
}

/* Slide sprite 1 (the right frame bar) of the Terminal Point screen into place; returns 1 while moving. */
// FUN_0044A110
s8 Y_StParts_SlideSprite1(KwlnTask *task, float startX, float endX, float startY, float endY, short frames)
{
    YPositionWork *work;
    MaestroRenderNode *sprite;
    RwV2d position;
    s8 moving;

    work = task->workData;
    moving = 0;
    if (frames == 0) {
        position.x = endX;
        position.y = endY;
    } else {
        Y_Misc_EaseVec2(&position, 0, (short)(int)startX, (short)(int)endX, (short)(int)startY, (short)(int)endY,
                     work->counter1, frames);
        if (work->counter1 < frames) {
            work->counter1 += 1;
            moving = 1;
        }
    }
    sprite = campD8MakeSprite(NULL, work->resource, 1);
    sprite->alphaCutoff = 0;
    sprite->x = position.x;
    sprite->y = position.y;
    sprite->depth = 3.0f;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
    return moving;
}

// FUN_0044A240
void Y_StParts_DrawSprite(KwlnTask *task, s8 frame, f32 x, f32 y, f32 alpha, f32 depth)
{
    MaestroRenderNode *sprite;

    sprite = campD8MakeSprite(NULL, ((YMapMemberWork *)task->workData)->spriteSet, frame);
    sprite->depth = depth;
    sprite->alphaCutoff = (u8)alpha;
    sprite->x = x;
    sprite->y = y;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}

// FUN_0044A330
void Y_StParts_DrawSprite2(KwlnTask *task, char frame, f32 x, f32 y, f32 alpha, f32 depth)
{
    MaestroRenderNode *sprite;

    sprite = campD8MakeSprite(NULL, ((YMapMemberWork *)task->workData)->spriteSet2, frame);
    sprite->depth = depth;
    sprite->alphaCutoff = (u8)alpha;
    sprite->x = x;
    sprite->y = y;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}

/* Fade in one block tab picture of the Terminal Point screen; returns 1 while the fade runs. */
// Provisional name: the 'block tab' reading: the six slots are not the visible tabs; it may draw only for a new block (newBlockFlag)
// FUN_0044A420
s8 Y_StParts_DrawBlockTabFadeIn(KwlnTask *task, s32 blockSlot, s16 fadeFrames)
{
    YMapMemberWork *work;
    YStratumCfgSlot *slotEntry;
    u32 alpha;
    s8 result;

    work = task->workData;
    result = 0;
    alpha = Y_Misc_EaseValue(0, 0, 0xff, gYStratumCfg->slot[blockSlot].value, fadeFrames);
    if (gYStratumCfg->slotFlag[blockSlot] == 0) {
        H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[blockSlot].x - 128.0f, work->pos[blockSlot].y - 64.0f, 0x100, 0x80,
                      work->textureA[blockSlot]);
        slotEntry = gYStratumCfg->slot;
        slotEntry += blockSlot;
        if (slotEntry->value < fadeFrames) {
            slotEntry->value++;
            result = 1;
        }
    } else if (gYStratumCfg->slotFlag[blockSlot] == 1 && blockSlot != 0) {
        slotEntry = gYStratumCfg->slot;
        slotEntry += blockSlot;
        if (slotEntry->value < fadeFrames) {
            slotEntry->value++;
            result = 1;
        }
        H_Maestro_DrawTexturedRect(4.0f, alpha | 0xffffff00, work->pos[blockSlot].x - 128.0f, work->pos[blockSlot - 1].y - 64.0f, 0x100, 0x80,
                      work->textureB[blockSlot - 1]);
    }
    return result;
}

/* measured: Y_StParts_HideAllSprites nd 151 -> 0 with opt_loop_invariants, opt_lifetimes on and opt_propagation off (each alone leaves nd 41..151) */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
#pragma opt_propagation off
/* Hide every sprite of the stratum parts screen. Sets alphaCutoff = 0xff (invisible) on the icon sprites of the
 * rows, the frame sprites, spriteA/B, the six extra sprites and every sprite of the 0x38 table. */
// FUN_0044A630
void Y_StParts_HideAllSprites(KwlnTask *task)
{
    YMapMemberWork *work;
    s32 i;
    YMapSpriteCell *cell;

    work = task->workData;
    for (i = 0; i < work->iconCount; i++) {
        work->icon[0][i]->alphaCutoff = 0xff;
        work->icon[1][i]->alphaCutoff = 0xff;
        work->icon[3][i]->alphaCutoff = 0xff;
        work->icon[2][i]->alphaCutoff = 0xff;
    }
    work->sprite[sMapSpriteCells[0].frame]->alphaCutoff = 0xff;
    cell = &sMapSpriteCells[30];
    work->sprite[cell->frame]->alphaCutoff = 0xff;
    cell = &sMapSpriteCells[29];
    work->sprite[cell->frame]->alphaCutoff = 0xff;
    cell = &sMapSpriteCells[31];
    work->sprite[cell->frame]->alphaCutoff = 0xff;
    work->spriteA->alphaCutoff = 0xff;
    work->spriteB->alphaCutoff = 0xff;
    for (i = 0; i < 6; i++) {
        work->extra[i]->alphaCutoff = 0xff;
    }
    for (i = 0; i < 0x38; i++) {
        if (sMapSpriteCells[i].frame != -1) {
            work->sprite[i]->alphaCutoff = 0xff;
        }
    }
}

#pragma pop
/* Vertex callback that makes the stratum parts background ripple outwards. */
// FUN_0044A790
void Y_StParts_WaveVertexCallback(YParticleArg *particleArg)
{
    YMapMemberWork *work;
    YajimaVec16 *vertex;
    RwCamera *camera;
    f32 angle;
    f32 waveOffset;
    f32 recipZ;
    f32 scaledX;
    f32 scaledY;
    f32 wavePhase;
    f32 distanceFromCentre;
    f32 warpedRadius;
    f32 x;
    f32 y;

    work = particleArg->context;
    camera = kwlnGetMainCamera();
    recipZ = 1.0f / camera->nearPlane;
    wavePhase = (f32)work->frame / 180.0f;
    vertex = &(*particleArg->vertices)[particleArg->index];
    scaledX = particleArg->x * 640.0f;
    scaledY = particleArg->y * 448.0f;
    distanceFromCentre = SQRT((scaledX - 320.0f) * (scaledX - 320.0f) + (scaledY - 224.0f) * (scaledY - 224.0f));
    angle = atan2f(scaledX - 320.0f, scaledY - 224.0f);
    waveOffset = sinf(gPI2 * ((distanceFromCentre / 200.0f - wavePhase) * 2.0f));
    warpedRadius = waveOffset * 20.0f + distanceFromCentre + 0.0f;
    x = warpedRadius * opTitleSinf(angle) + 320.0f;
    y = warpedRadius * opTitleCosf(angle) + 224.0f;
    vertex->lane[0] = scaledX;
    vertex->lane[1] = scaledY;
    vertex->lane[4] = x / 640.0f;
    vertex->lane[5] = y / 448.0f;
    vertex->lane[8] = 255.0f;
    vertex->lane[9] = 255.0f;
    vertex->lane[10] = 255.0f;
    vertex->lane[11] = 255.0f;
    vertex->lane[2] = RwIm2DGetNearScreenZ() - 100.0f;
    vertex->lane[6] = recipZ;
}

/* Draw the rippling background mesh of the Terminal Point screen. */
// FUN_0044A990
void Y_StParts_DrawWaveBackground(YMapMemberWork *work, RwTexture *backgroundTexture)
{
    s32 frame;
    struct {
        code *callback;
        YMapMemberWork *context;
    } callback;

    frame = work->frame + 1;
    work->frame = frame;
    work->frame = frame % 0xb4;
    callback.context = work;
    RwRenderStateSet(6, 1);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(9, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(0xb, 6);
    RwRenderStateSet(10, 5);
    RwRenderStateSet(2, 4);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RwRenderStateSet(1, backgroundTexture->raster);
    opTitleDrawMesh(work->effect);
    callback.callback = (code *)&Y_StParts_WaveVertexCallback;
    FUN_00269a10(work->effect, &callback);
}

/* Update callback of the 'ene think proc' task, one per Shadow: marks the enemy inactive (mode 6) when its unit is
 * gone, returns while paused, hands over to the open-field dispatcher outside generated floors, ignores enemies
 * farther than 2400 units from the hero (except the Reaper), then runs the mode: 3 pursuit, 4 wander, 5 engage, 6
 * nothing. */
// FUN_0044AAF0
void* Y_StParts_UpdateEneThinkProcTask(KwlnTask* task)
{
    YUnitCtlWork *work;

    work = task->workData;
    if (!Y_UnitCtl_IsUnitActive(work)) {
        work->mode = Y_ENE_MODE_NONE;
    }
    if (work->paused == 1) {
        return KWLNTASK_CONTINUE;
    }
    if (K_Scene_IsRandomDungeonFloor() != 1 && K_Scene_IsBossFloor() != 1) {
        Y_StParts_UpdateEneThinkOpenField(task);
        return KWLNTASK_CONTINUE;
    }
    if (gFldUnitsEc[work->unitIndex].enemyKind != FLDENEMY_KIND_REAPER &&
        K_FldEvent_AreUnitsWithinDist(&gFldUnitsEc[work->unitIndex], &gFldUnitsPc[0], 2400.0f) == 0) {
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        return KWLNTASK_CONTINUE;
    }
    switch (work->mode) {
    case Y_ENE_MODE_PURSUIT:
        Y_StParts_UpdateEnePursuitMode(task);
        gUnitCtlState[work->unitIndex] = 1;
        break;
    case Y_ENE_MODE_WANDER:
        Y_StParts_UpdateEneWanderMode(task);
        break;
    case Y_ENE_MODE_ENGAGE:
        Y_StParts_UpdateEneEngageMode(task);
        break;
    case Y_ENE_MODE_NONE:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0044ACF0
void Y_StParts_DestroyEneThinkProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

/* Create an enemy's 'ene think proc' task (priority 10): mode 4 (wander), mode 3 for the Reaper (enemyKind 4,
 * which also gets its death sound task), and the saved mode / target / start cell / paused byte from
 * FldUnitSavedState; the Reaper's start position comes from Y_StParts_FindStairsEntrancePos. */
// FUN_0044AD20
KwlnTask *Y_StParts_CreateEneThinkProcTask(KwlnTask *parent, char slot)
{
    KwlnTask *task;
    YUnitCtlWork *work;

    work = RwCalloc(1, sizeof(YUnitCtlWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "ene think proc", Y_StParts_UpdateEneThinkProcTask,
                                          Y_StParts_DestroyEneThinkProcTask, work);
    work->state = 0;
    work->mode = Y_ENE_MODE_WANDER;
    if (gFldUnitsEc[slot].enemyKind == FLDENEMY_KIND_REAPER) {
        work->mode = Y_ENE_MODE_PURSUIT;
        work->ctlTask = K_FldFrame_CreateDeathSeTask(task, &gFldUnitsEc[slot]);
    }
    work->chaseState = 0;
    work->wanderState = 0;
    work->engageState = 0;
    work->unitIndex = slot;
    work->paused = 0;
    if (gFldUnitsEc[slot].savedState.mode != 0) {
        work->targetPc = gFldUnitsEc[slot].savedState.targetPc;
        work->startY = gFldUnitsEc[slot].savedState.packedSpawnParams / 0x10;
        work->startX = gFldUnitsEc[slot].savedState.packedSpawnParams % 0x10;
        work->mode = gFldUnitsEc[slot].savedState.mode;
        if (gFldUnitsEc[slot].enemyKind == FLDENEMY_KIND_GOLD) {
            if (work->mode == Y_ENE_MODE_PURSUIT) {
                work->chaseState = 0x11;
            }
        } else if (work->mode == Y_ENE_MODE_PURSUIT) {
            work->alertTimer = 0;
            work->chaseState = 1;
        }
    }
    if (gFldUnitsEc[slot].savedState.paused == 1) {
        work->paused = 1;
    }
    if (gFldUnitsEc[slot].enemyKind == FLDENEMY_KIND_REAPER) {
        work->position = Y_StParts_FindStairsEntrancePos(task);
    }
    return task;
}

/* W409 measured: baseline NONMATCHING 2080/2160 nd1425; local DAT_0086edf4 uses 2104/2160 nd1405. */
// FUN_0044AF60
void Y_StParts_UpdateEneWanderMode(KwlnTask *task)
{
    YUnitCtlWork *work;
    YUnitRadius *radius;
    s32 head;
    s32 queueIndex;
    s32 base;
    s16 offset;
    s8 found;

    work = task->workData;
    radius = &gUnitRadiusTable[gFldUnitsEc[work->unitIndex].enemyKind];
    switch (work->wanderState) {
    case 0:
        work->goalCellX = K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);
        work->goalCellY = K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);
        work->goalPosition = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);
        work->wanderOrigin = work->goalPosition;
        work->wanderTarget = work->wanderOrigin;
        gUnitCtlState[work->unitIndex] = 0;
        work->wanderState = 1;
        /* fall through */
    case 1:
        work->wanderDir = Y_StParts_PickEneWanderDirection(task);
        Y_StParts_DetectParty(task);
        return;
    case Y_ENE_WANDER_STEP_TARGET_OR_OPEN_MOVE:
        switch (work->wanderDir) {
        case 0:
            work->wanderTarget.x = work->wanderOrigin.x;
            work->wanderTarget.z = work->wanderOrigin.z - (f32)work->wanderDistance;
            break;
        case 1:
            work->wanderTarget.z = work->wanderOrigin.z;
            work->wanderTarget.x = work->wanderOrigin.x - (f32)work->wanderDistance;
            break;
        case Y_ENE_WANDER_DOWN:
            work->wanderTarget.x = work->wanderOrigin.x;
            work->wanderTarget.z = work->wanderOrigin.z + (f32)work->wanderDistance;
            break;
        case Y_ENE_WANDER_RIGHT:
            work->wanderTarget.z = work->wanderOrigin.z;
            work->wanderTarget.x = work->wanderOrigin.x + (f32)work->wanderDistance;
            break;
        case Y_ENE_WANDER_UP_RIGHT:
            work->wanderTarget.x = work->wanderOrigin.x + (f32)(work->wanderDistance / 2);
            work->wanderTarget.z = work->wanderOrigin.z - (f32)(work->wanderDistance / 2);
            break;
        case Y_ENE_WANDER_DOWN_RIGHT:
            work->wanderTarget.x = work->wanderOrigin.x + (f32)(work->wanderDistance / 2);
            work->wanderTarget.z = work->wanderOrigin.z + (f32)(work->wanderDistance / 2);
            break;
        case Y_ENE_WANDER_UP_LEFT:
            work->wanderTarget.x = work->wanderOrigin.x - (f32)(work->wanderDistance / 2);
            work->wanderTarget.z = work->wanderOrigin.z - (f32)(work->wanderDistance / 2);
            break;
        case Y_ENE_WANDER_DOWN_LEFT:
            work->wanderTarget.x = work->wanderOrigin.x - (f32)(work->wanderDistance / 2);
            work->wanderTarget.z = work->wanderOrigin.z + (f32)(work->wanderDistance / 2);
            break;
        }
        work->wanderState = 3;
        Y_StParts_DetectParty(task);
        return;
    case Y_ENE_WANDER_STEP_GRID_QUEUE_MOVE:
        if ((s8)Y_StParts_DetectParty(task) == 1) {
            return;
        }
        K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, radius->turnMode);
        if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, &work->wanderTarget, radius->wanderSpeed) == 0) {
            return;
        }
        work->wanderOrigin = work->wanderTarget;
        work->wanderState = 4;
        /* fall through */
    case Y_ENE_WANDER_STEP_GRID_WAIT:
        found = Y_StParts_DetectParty(task);
        if (found != 1) {
            base = radius->waitMin;
            offset = RpRandom() % (u32)(radius->waitMax - base);
            if (K_FldFrame_AddWaitPoint(gFldUnitsEc[work->unitIndex].moverTask, base + offset) != 0) {
                work->wanderState = 1;
                return;
            }
        }
        break;
    case Y_ENE_WANDER_STEP_GRID_PLAN_OR_OPEN_QUEUE:
        if (Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         smapWorldToColumn(((YUnitData *)gFldUnitsEc[work->unitIndex].placement)->position),
                         smapWorldToRow(((YUnitData *)gFldUnitsEc[work->unitIndex].placement)->position)) == 1) {
            work->wanderState = 6;
        }
        gUnitCtlState[work->unitIndex] = 2;
        return;
    case Y_ENE_WANDER_STEP_GRID_READ_OR_OPEN_WAIT:
        head = work->queueHead;
        if (head != 0) {
            queueIndex = head - 1;
            work->queueHead = queueIndex;
            work->wanderTarget.x = 800.0f * (f32)work->queue[queueIndex].x;
            work->wanderTarget.z = 800.0f * (f32)work->queue[work->queueHead].y;
            work->wanderTarget = K_FldDungeon_GetCellMarkerPos(smapWorldToColumn(work->wanderTarget), smapWorldToRow(work->wanderTarget));
            work->wanderState = 7;
            return;
        }
        work->wanderState = 8;
        return;
    case Y_ENE_WANDER_STEP_GRID_QUEUE_POINT:
        K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, &work->wanderTarget, radius->chaseSpeed) != 0) {
            work->wanderOrigin = work->wanderTarget;
            work->goalPosition = work->wanderTarget;
            work->wanderState = 6;
            return;
        }
        break;
    case Y_ENE_WANDER_STEP_GRID_WAIT_ROUTE:
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
        }
        break;
    }
}

/* W409 measured: baseline NONMATCHING 1696/1760 nd1190; local DAT_0086edf4 + DAT_0086ef10 uses 1752/1760 nd1125. */
/* Think step of a Shadow wandering in an open field (no cell map). The wander mode for fields without a dungeon
 * cell map (called by Y_StParts_UpdateEneThinkOpenField): picks one of 8 directions and a distance up to 400 with RpRandom, walks there
 * with K_FldFrame_AddMovePoint, checks for the hero with Y_StParts_DetectHeroOpenField. */
// FUN_0044B7D0
void Y_StParts_UpdateEneWanderModeOpenField(KwlnTask *task)
{
    YUnitCtlWork *work;
    YUnitRadius *radius;
    YUnitData *data;
    RwV3d target;
    RwV3d cellA;
    RwV3d cellB;
    s8 direction;
    s16 distance;
    s32 first;
    s16 jitter;
    s32 column;
    s32 row;

    work = task->workData;
    radius = &gUnitRadiusTable[FLDENEMY_KIND_NORMAL];
    switch (work->wanderState) {
    case 0:
        gUnitCtlState[work->unitIndex] = 0;
        work->wanderState = 1;
    case 1:
        if ((s8)Y_StParts_DetectHeroOpenField(task) == 1) {
            K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->alertTimer = radius->alertDelayFrames;
            work->wanderState = 9;
            return;
        }
        direction = RpRandom() % 200U / 25U;
        distance = RpRandom() % 4000U / 10U;
        target = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);
        switch (direction) {
        case 0:
            target.z -= (f32)distance;
            break;
        case 1:
            target.x -= (f32)distance;
            break;
        case Y_ENE_WANDER_DOWN:
            target.z += (f32)distance;
            break;
        case Y_ENE_WANDER_RIGHT:
            target.x += (f32)distance;
            break;
        case Y_ENE_WANDER_UP_RIGHT:
            target.z = target.z - (f32)(distance / 2);
            target.x = target.x + (f32)(distance / 2);
            break;
        case Y_ENE_WANDER_DOWN_RIGHT:
            target.z = target.z + (f32)(distance / 2);
            target.x = target.x + (f32)(distance / 2);
            break;
        case Y_ENE_WANDER_UP_LEFT:
            target.z = target.z - (f32)(distance / 2);
            target.x = target.x - (f32)(distance / 2);
            break;
        case Y_ENE_WANDER_DOWN_LEFT:
            target.z = target.z + (f32)(distance / 2);
            target.x = target.x - (f32)(distance / 2);
            break;
        }
        K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, radius->turnMode);
        if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, &target, radius->wanderSpeed) != 0) {
            first = radius->waitMin;
            jitter = RpRandom() % (u32)(radius->waitMax - first);
            K_FldFrame_AddWaitPoint(gFldUnitsEc[work->unitIndex].moverTask, first + jitter);
            work->wanderState = 2;
        }
        break;
    case Y_ENE_WANDER_STEP_TARGET_OR_OPEN_MOVE:
        if ((s8)Y_StParts_DetectHeroOpenField(task) == 1) {
            K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->alertTimer = radius->alertDelayFrames;
            work->wanderState = 9;
            return;
        }
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            work->wanderState = 1;
            return;
        }
        break;
    case Y_ENE_WANDER_STEP_GRID_PLAN_OR_OPEN_QUEUE:
        K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        data = gFldUnitsEc[work->unitIndex].placement;
        if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, &data->position, radius->wanderSpeed) == 0) {
            break;
        }
        work->wanderState = 6;
    case Y_ENE_WANDER_STEP_GRID_READ_OR_OPEN_WAIT:
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            work->wanderState = 5;
            column = smapWorldToColumn(((YUnitData *)gFldUnitsEc[work->unitIndex].placement)->position);
            cellA = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);
            if (column == smapWorldToColumn(cellA)) {
                row = smapWorldToRow(((YUnitData *)gFldUnitsEc[work->unitIndex].placement)->position);
                cellB = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);
                if (row == smapWorldToRow(cellB)) {
                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
                    gUnitCtlState[work->unitIndex] = 0;
                    return;
                }
            }
        }
        break;
    case Y_ENE_WANDER_STEP_OPEN_ALERT_DELAY:
        if (work->alertTimer <= 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
            return;
        }
        work->alertTimer = work->alertTimer - 1;
        break;
    case Y_ENE_WANDER_STEP_GRID_QUEUE_MOVE:
    case Y_ENE_WANDER_STEP_GRID_WAIT:
    case Y_ENE_WANDER_STEP_GRID_QUEUE_POINT:
    case Y_ENE_WANDER_STEP_GRID_WAIT_ROUTE:
    default:
        break;
    }
}

/* measured: Y_StParts_UpdateEnePursuitMode nd 3898 -> 0 with the three below: lifetimes and loop invariants on (the unit-active loop and the grid
   helpers), pulloutconstants off (800.0f is loaded at each use, not pooled).  The start cell of both path requests in case 19 is
   written in the call as in case 12: as `s8` locals the two results were numbered before `gridX`/`gridZ` and took $s5/$s4 where
   retail has $s3/$s2 (14 edit instructions, registers only). */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
#pragma opt_pulloutconstants off
// FUN_0044BEB0
void Y_StParts_UpdateEnePursuitMode(KwlnTask *task)
{
    extern u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, RwV3d targetPos, f32 fov, f32 maxDist);
    extern u32 K_FldFrame_AddMovePoint(KwlnTask* task, RwV3d position, f32 duration);
    extern u32 K_FldFrame_AddTurnPoint(KwlnTask* task, RwV3d position, s32 duration);
    YUnitCtlWork *work;
    YUnitRadius *radius;
    s32 kind;
    s32 delay;
    s32 queueIndex;
    s32 head;
    s32 effect;
    s32 i;
    s16 gridX;
    s16 gridZ;
    work = task->workData;
    kind = gFldUnitsEc[work->unitIndex].enemyKind;
    radius = &gUnitRadiusTable[kind];
    if (work->chaseState >= Y_ENE_CHASE_DIRECT_PLAN && work->chaseState < Y_ENE_CHASE_ALT_DIRECT_PLAN) {
        Y_StParts_UpdateEneChaseStates(work->unitIndex);
        return;
    }
    if (work->chaseState >= Y_ENE_CHASE_ALT_DIRECT_PLAN && work->chaseState < Y_ENE_CHASE_BEGIN_CELL_ROUTE) {
        Y_StParts_UpdateEneChaseStatesAlt(work->unitIndex);
        return;
    }
    switch (work->chaseState) {
    case 0: {
        RwV3d spawn = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);

        spawn.y = spawn.y + 100.0f;
        effect = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_HAKEN], &spawn);
        K_FldFrame_SetEplSlotStatus(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_HAKEN], effect, MDL_EFFECT_LAYER_FRONT);
        if (K_FldEvent_IsUnitWithinDistOfHero(&gFldUnitsEc[work->unitIndex], 2400.0f) == 1) {
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, HSND_BSE_ENEMY_ALERT);
        }
        work->alertTimer = radius->alertDelayFrames;
        K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        work->chaseState = 1;
        return;
    }
    case 1:
        delay = work->alertTimer;
        if (delay <= 0) {
            switch (kind) {
            case FLDENEMY_KIND_NORMAL:
                if (K_FldEvent_WillEnemyEngage(&gFldUnitsEc[work->unitIndex]) == 1) {
                    work->chaseState = 2;
                    return;
                }
                work->chaseState = 0x18;
                return;
            case FLDENEMY_KIND_CRIMSON:
                if (K_FldEvent_WillEnemyEngage(&gFldUnitsEc[work->unitIndex]) == 1) {
                    work->chaseState = 7;
                    return;
                }
                work->chaseState = 0x18;
                return;
            case FLDENEMY_KIND_GOLD:
                work->chaseState = 0xc;
                return;
            case FLDENEMY_KIND_REAPER:
                work->chaseState = 0x12;
                return;
            case FLDENEMY_KIND_THEBEL_BOSS_FIELD:
                if (K_FldEvent_WillEnemyEngage(&gFldUnitsEc[work->unitIndex]) == 1) {
                    work->chaseState = 2;
                    return;
                }
                work->chaseState = 0x18;
                return;
            }
        } else {
            work->alertTimer = delay - 1;
            return;
        }
        break;
    case Y_ENE_CHASE_BEGIN_CELL_ROUTE:
        work->unused0048 = gYFollowersDispersed;
        K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        if (Y_StParts_FindEneChasePath(work->unitIndex) == 0) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->wanderTarget = K_FldDungeon_GetCellMarkerPos(smapWorldToColumn(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask)),
                                        smapWorldToRow(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask)));
            work->chaseState = 0xf;
            return;
        }
        if (Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask), work->startX,
                         work->startY) == 1) {
            work->chaseState = 0xd;
            return;
        }
        work->chaseState = 0xf;
        return;
    case Y_ENE_CHASE_READ_ROUTE_CELL:
        head = work->queueHead;
        if (head != 0) {
            queueIndex = head - 1;
            work->queueHead = queueIndex;
            work->wanderTarget.x = 800.0f * (f32)work->queue[queueIndex].x;
            work->wanderTarget.z = 800.0f * (f32)work->queue[work->queueHead].y;
            work->wanderTarget = K_FldDungeon_GetCellMarkerPos(smapWorldToColumn(work->wanderTarget), smapWorldToRow(work->wanderTarget));
            work->chaseState = 0xe;
            return;
        }
        work->chaseState = 0xf;
        return;
    case Y_ENE_CHASE_QUEUE_ROUTE_POINT:
        K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, work->wanderTarget, radius->chaseSpeed) != 0) {
            work->wanderOrigin = work->wanderTarget;
            work->goalPosition = work->wanderTarget;
            work->chaseState = 0xd;
        }
        break;
    case Y_ENE_CHASE_WAIT_ROUTE:
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            work->chaseState = 0x10;
            if (Y_UnitCtl_IsUnitActive(work) == 1) {
                gFldUnitsEc[work->unitIndex].savedState.targetPc = 0;
                gFldUnitsEc[work->unitIndex].savedState.packedSpawnParams = 0;
                gFldUnitsEc[work->unitIndex].savedState.mode = 0;
                gFldUnitsEc[work->unitIndex].savedState.wasPcMode5 = 0;
            }
            Y_StParts_CreateEneDeadEffectProcTask(work->unitIndex);
            return;
        }
        break;
    case Y_ENE_CHASE_HOLD:
        break;
    case Y_ENE_CHASE_PLAN_RETURN:
        Y_StParts_PlanEneReturnRoute(task);
        return;
    case Y_ENE_CHASE_FIND_ACTIVE_PC:
        for (i = 0; i < 4; i++) {
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && (u16)Y_Misc_GetFieldUnitHp(i) > 0) {
                work->targetPc = i;
            }
        }
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        work->trackedPosition = K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
        work->chaseState = 0x13;
        /* fall through */
    case Y_ENE_CHASE_PLAN_TARGET_ROUTE:
        if (Y_StParts_SwitchRouteChaseTarget(task, work->unitIndex) != 1) {
            gridX = K_FldFrame_CtlGetXGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
            gridZ = K_FldFrame_CtlGetZGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
            if (K_Field_Get()->dungeonCells[gridZ][gridX].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
                work->trackedPosition = K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
                if (Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                 K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                 K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                 smapWorldToColumn(work->position), smapWorldToRow(work->position)) == 1) {
                    K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                    work->chaseState = 0x14;
                    return;
                }
                work->chaseState = 0x12;
                return;
            }
            if (Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                             K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                             K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask), gridX,
                             gridZ) == 1) {
                K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                work->chaseState = 0x14;
                return;
            }
            if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask,
                              K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->chaseSpeed) == 1) {
                work->chaseState = 0x16;
                return;
            }
        }
        break;
    case Y_ENE_CHASE_READ_TARGET_ROUTE:
        if (Y_StParts_SwitchRouteChaseTarget(task, work->unitIndex) != 1 && Y_StParts_ReplanRouteChase(work->unitIndex, work->targetPc) != 1) {
            head = work->queueHead;
            if (head != 0) {
                queueIndex = head - 1;
                work->queueHead = queueIndex;
                work->wanderTarget.x = 800.0f * (f32)work->queue[queueIndex].x;
                work->wanderTarget.z = 800.0f * (f32)work->queue[work->queueHead].y;
                work->wanderTarget = K_FldDungeon_GetCellMarkerPos(smapWorldToColumn(work->wanderTarget), smapWorldToRow(work->wanderTarget));
                work->chaseState = 0x15;
                return;
            }
            work->chaseState = 0x16;
            return;
        }
        break;
    case Y_ENE_CHASE_QUEUE_TARGET_STEP:
        if (Y_StParts_SwitchRouteChaseTarget(task, work->unitIndex) != 1 && Y_StParts_ReplanRouteChase(work->unitIndex, work->targetPc) != 1) {
            if (Y_StParts_IsWithinDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                             K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->detectRadius) == 1) {
                if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                                K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightFov,
                                                radius->sightDist) == 1) {
                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
                    gUnitCtlState[work->unitIndex] = 1;
                    K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
                    K_FldFrame_SetDeathSeRunning(work->ctlTask, 1);
                    return;
                }
            }
            if (K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask) ==
                K_FldFrame_CtlGetXGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask)) {
                if (K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask) ==
                    K_FldFrame_CtlGetZGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask)) {
                    K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
                    K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask,
                                      K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->chaseSpeed);
                    K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                    work->chaseState = 0x16;
                    return;
                }
            }
            K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
            if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, work->wanderTarget, radius->chaseSpeed) != 0) {
                work->wanderOrigin = work->wanderTarget;
                work->goalPosition = work->wanderTarget;
                work->chaseState = 0x14;
                return;
            }
        }
        break;
    case Y_ENE_CHASE_CHECK_TARGET_ROUTE_END:
        if (Y_StParts_SwitchRouteChaseTarget(task, work->unitIndex) != 1 && Y_StParts_ReplanRouteChase(work->unitIndex, work->targetPc) != 1) {
            if (Y_StParts_IsWithinDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                             K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->detectRadius) == 1) {
                if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                                K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightFov,
                                                radius->sightDist) == 1) {
                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
                    gUnitCtlState[work->unitIndex] = 1;
                    K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
                    K_FldFrame_SetDeathSeRunning(work->ctlTask, 1);
                    return;
                }
            } else if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
                if (K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask) ==
                        K_FldFrame_CtlGetXGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask) &&
                    K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask) ==
                        K_FldFrame_CtlGetZGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask)) {
                    K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                    if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask,
                                      K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->chaseSpeed) == 0) {
                        return;
                    }
                } else if (K_Field_Get()
                               ->dungeonCells[K_FldFrame_CtlGetZGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask)]
                                             [K_FldFrame_CtlGetXGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask)]
                               .patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                    K_FldFrame_AddTurnPoint(gFldUnitsEc[work->unitIndex].moverTask, work->stairsBlockCellPosition, 5);
                    if (work->waitTask != NULL) {
                        work->waitTask = NULL;
                    }
                    work->waitTask = Y_StParts_CreateWaitTask(task, 5, 0);
                    work->chaseState = 0x17;
                    return;
                }
            }
            if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
                work->chaseState = 0x13;
                return;
            }
        }
        break;
    case Y_ENE_CHASE_WAIT_TASK:
        if (kwlnTaskExists(work->waitTask) == 0) {
            work->chaseState = 0x13;
            return;
        }
        break;
    case Y_ENE_CHASE_STEP_AROUND_TARGET:
        Y_StParts_StepEneAroundTarget(work->unitIndex, work->targetPc);
        return;
    case Y_ENE_CHASE_WAIT_WANDER_RESET:
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
        }
        break;
    }
}
#pragma pop
/* Think step of a Shadow chasing the hero in an open field. */
// FUN_0044D600
void Y_StParts_UpdateEnePursuitModeOpenField(KwlnTask *task)
{
    extern u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, RwV3d targetPos, f32 fov, f32 maxDist);
    extern u32 K_FldFrame_AddMovePoint(KwlnTask* task, RwV3d position, f32 duration);
    extern u32 K_FldFrame_AddTurnPoint(KwlnTask* task, RwV3d position, s32 duration);
    YUnitCtlWork *work;
    YUnitRadius *radius;
    RwLine line;
    s32 delay;
    s32 effect;

    work = task->workData;
    radius = &gUnitRadiusTable[FLDENEMY_KIND_NORMAL];
    switch (work->chaseState) {
    case 0: {
        RwV3d spawn = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);

        spawn.y = spawn.y + 100.0f;
        effect = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_HAKEN], &spawn);
        K_FldFrame_SetEplSlotStatus(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_HAKEN], effect, MDL_EFFECT_LAYER_FRONT);
        if (K_FldEvent_IsUnitWithinDistOfHero(&gFldUnitsEc[work->unitIndex], 2400.0f) == 1) {
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, HSND_BSE_ENEMY_ALERT);
        }
        work->alertTimer = radius->alertDelayFrames;
        K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        work->chaseState = 1;
        return;
    }
    case 1:
        delay = work->alertTimer;
        if (delay <= 0) {
            work->chaseState = 2;
            return;
        }
        work->alertTimer = delay - 1;
        return;
    case Y_ENE_CHASE_DIRECT_PLAN:
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        work->targetDistance = Y_StParts_GetDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                    K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask));
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), work->unitIndex) == 0) {
            work->chaseState = 4;
            return;
        }
        {
            RwV3d hit = K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask);

            line.end = hit;
            line.start = line.end;
            line.start.y = 400.0f;
            line.end.y = -400.0f;
            K_FldFrame_Raycast(line, &hit);
            if (hit.y <= 50.0f) {
                K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, hit, radius->chaseSpeed) == 0) {
                    return;
                }
                work->chaseTimer = radius->chaseWaitFrames;
            } else {
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
                gUnitCtlState[work->unitIndex] = 0;
                return;
            }
            work->chaseState = 3;
            return;
        }
    case Y_ENE_CHASE_DIRECT_TRACK:
        if ((s8)Y_StParts_RetargetNearerPartyMember(work->unitIndex) != 1) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                        K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), radius->sightFov,
                                        radius->detectRadius) == 1) {
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
                return;
            }
            if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
                work->chaseState = 2;
            }
            delay = work->chaseTimer;
            if (delay <= 0) {
                work->chaseState = 2;
                return;
            }
            work->chaseTimer = delay - 1;
            return;
        }
        break;
    case Y_ENE_CHASE_RADIUS_PLAN:
        if (Y_StParts_IsStandablePos(K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), work->unitIndex) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
            return;
        }
        if (Y_StParts_IsWithinDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), 3.0f * radius->sightDist) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
            return;
        }
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), work->unitIndex) == 1) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->chaseState = 2;
            return;
        }
        if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                    K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), radius->sightFov,
                                    radius->detectRadius) == 1) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
            return;
        }
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            Y_StParts_MoveEneToSpawnRadiusEdgeTowardTarget(work->unitIndex);
            work->chaseState = 5;
            return;
        }
        break;
    case Y_ENE_CHASE_RADIUS_TRACK:
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), work->unitIndex) == 1) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->chaseState = 2;
            return;
        }
        if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                    K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), radius->sightFov,
                                    radius->detectRadius) == 1) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
            return;
        }
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            K_FldFrame_AddTurnPoint(gFldUnitsEc[work->unitIndex].moverTask, K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask), 5);
            work->chaseState = 4;
        }
        break;
    case Y_ENE_CHASE_ALT_DIRECT_PLAN:
    case Y_ENE_CHASE_ALT_DIRECT_TRACK:
        break;
    case Y_ENE_CHASE_STEP_AROUND_TARGET:
        Y_StParts_StepEneAroundTarget(work->unitIndex, work->targetPc);
        return;
    case Y_ENE_CHASE_WAIT_WANDER_RESET:
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
        }
        break;
    }
}

/* Think step of a Shadow that touched a party member (mode 5): starts the encounter. */
// FUN_0044DFC0
void Y_StParts_UpdateEneEngageMode(KwlnTask *task)
{
    YUnitCtlWork *work;
    KwlnTask *battle;

    work = task->workData;
    switch (work->engageState) {
    case 0:
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
        if (work->battleTask != NULL) {
            work->battleTask = NULL;
        }
        if (K_FldEvent_IsUnitHero(&gFldUnitsPc[work->targetPc]) == 1) {
            if (K_Encount_FindTaskOfUnit(&gFldUnitsPc[work->targetPc]) == 0) {
                gYEngagingEnemyRow = work->unitIndex;
                gYEngagingTargetPc = work->targetPc;
                work->engageState = 1;
                Y_StParts_SetEnemiesPaused(1);
                Y_Misc_SetFollowersPaused(1);
            }
        } else if (K_Encount_FindTaskOfUnit(&gFldUnitsPc[work->targetPc]) == 0) {
            if (datUnitIsGenusDefeated(gFldUnitsPc[work->targetPc].genusBase) == 1) {
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
                gUnitCtlState[work->unitIndex] = 0;
            } else {
                work->battleTask = K_Battle_CreateBattleTask(task, &gFldUnitsPc[work->targetPc], &gFldUnitsEc[work->unitIndex]);
                work->engageState = 1;
                Y_Misc_RequestFollowerSoloBattle(work->targetPc, work->unitIndex);
            }
        } else {
            K_Encount_JoinBattleTask(K_Encount_FindTaskOfUnit(&gFldUnitsPc[work->targetPc]), NULL, &gFldUnitsEc[work->unitIndex]);
            work->battleTask = K_Encount_FindTaskOfUnit(&gFldUnitsPc[work->targetPc]);
            work->engageState = 1;
        }
        break;
    case 1:
        if (kwlnTaskExists(work->battleTask) == 0) {
            if (Y_UnitCtl_IsUnitActive(work) == 0) {
                work->mode = Y_ENE_MODE_NONE;
                return;
            }
            if (gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_REAPER) {
                K_FldFrame_SetDeathSeRunning(work->ctlTask, 0);
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                return;
            }
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
            return;
        }
        break;
    case 2:
        if (work->battleTask != NULL) {
            work->battleTask = NULL;
        }
        battle = K_Encount_FindTaskOfUnit(&gFldUnitsPc[work->targetPc]);
        work->battleTask = battle;
        if (battle != NULL) {
            work->engageState = 3;
            return;
        }
        Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
        gUnitCtlState[work->unitIndex] = 0;
        if (gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_REAPER) {
            K_FldFrame_SetDeathSeRunning(work->ctlTask, 0);
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
            return;
        }
        break;
    case 3:
        if (kwlnTaskExists(work->battleTask) == 0) {
            if (Y_UnitCtl_IsUnitActive(work) == 0) {
                work->mode = Y_ENE_MODE_NONE;
                return;
            }
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
            if (gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_REAPER) {
                K_FldFrame_SetDeathSeRunning(work->ctlTask, 0);
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
            }
        }
        break;
    }
}

// FUN_0044E530
void Y_StParts_RequestEneEngageFollower(FldUnit *enemyRow, s8 followerSlot)
{
    YUnitCtlWork *work;

    work = enemyRow->thinkTask->workData;
    work->mode = Y_ENE_MODE_ENGAGE;
    work->engageState = 2;
    work->targetPc = followerSlot;
}

/* Pick a random wander direction and distance for a Shadow (direction 0..7), -1 when none is valid. Up to 8
 * attempts: random direction RpRandom() % 200 / 25 (0..7) and distance 400 + RpRandom() % 4000 / 10. */
// FUN_0044E560
s8 Y_StParts_PickEneWanderDirection(KwlnTask *task)
{
    YUnitCtlWork *work;
    YUnitCtlWork *reset;
    YUnitRadius *radius;
    RwV3d target;
    f32 half;
    s32 side;
    s8 found;
    s8 direction;
    s16 attempts;
    f32 length;
    s16 reach;

    work = task->workData;
    found = 0;
    direction = -1;
    attempts = 0;
    radius = &gUnitRadiusTable[gFldUnitsEc[work->unitIndex].enemyKind];
    work->goalCellX = smapWorldToColumn(work->wanderOrigin);
    work->goalCellY = smapWorldToRow(work->wanderOrigin);
    do {
        side = (s8)(RpRandom() % 200u / 25u);
        reach = RpRandom() % 4000u / 10u;
        length = 400.0f;
        length = length + (f32)reach;
        work->wanderDistance = length;
        switch ((s8)side) {
        case 0:
            target = work->wanderOrigin;
            target.z = work->wanderOrigin.z - (f32)work->wanderDistance;
            if (Y_StParts_IsWithinRadiusOfSpawn(task, radius->radius, &target) == 1 && Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
                Y_StParts_IsOpenPassagePos(target) == 1) {
                work->searchX = smapWorldToColumn(target);
                work->searchY = smapWorldToRow(target);
                if (work->goalCellX == work->searchX && work->goalCellY == work->searchY) {
                    found = 1;
                    direction = 0;
                    work->wanderState = 2;
                } else if (K_Field_Get()->dungeonCells[work->goalCellY][work->goalCellX].connections & DUNGEON_CELL_OPEN_UP) {
                    found = 1;
                    direction = 0;
                    work->wanderState = 2;
                }
            }
            break;
        case 1:
            target = work->wanderOrigin;
            target.x = work->wanderOrigin.x - (f32)work->wanderDistance;
            if (Y_StParts_IsWithinRadiusOfSpawn(task, radius->radius, &target) == 1 && Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
                Y_StParts_IsOpenPassagePos(target) == 1) {
                work->searchX = smapWorldToColumn(target);
                work->searchY = smapWorldToRow(target);
                if (work->goalCellX == work->searchX && work->goalCellY == work->searchY) {
                    found = 1;
                    direction = 1;
                    work->wanderState = 2;
                } else if (K_Field_Get()->dungeonCells[work->goalCellY][work->goalCellX].connections & DUNGEON_CELL_OPEN_LEFT) {
                    found = 1;
                    direction = 1;
                    work->wanderState = 2;
                }
            }
            break;
        case Y_ENE_WANDER_DOWN:
            target = work->wanderOrigin;
            target.z = work->wanderOrigin.z + (f32)work->wanderDistance;
            if (Y_StParts_IsWithinRadiusOfSpawn(task, radius->radius, &target) == 1 && Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
                Y_StParts_IsOpenPassagePos(target) == 1) {
                work->searchX = smapWorldToColumn(target);
                work->searchY = smapWorldToRow(target);
                if (work->goalCellX == work->searchX && work->goalCellY == work->searchY) {
                    found = 1;
                    direction = 2;
                    work->wanderState = 2;
                } else if (K_Field_Get()->dungeonCells[work->goalCellY][work->goalCellX].connections & DUNGEON_CELL_OPEN_DOWN) {
                    found = 1;
                    direction = 2;
                    work->wanderState = 2;
                }
            }
            break;
        case Y_ENE_WANDER_RIGHT:
            target = work->wanderOrigin;
            target.x = work->wanderOrigin.x + (f32)work->wanderDistance;
            if (Y_StParts_IsWithinRadiusOfSpawn(task, radius->radius, &target) == 1 && Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
                Y_StParts_IsOpenPassagePos(target) == 1) {
                work->searchX = smapWorldToColumn(target);
                work->searchY = smapWorldToRow(target);
                if (work->goalCellX == work->searchX && work->goalCellY == work->searchY) {
                    found = 1;
                    direction = 3;
                    work->wanderState = 2;
                } else if (K_Field_Get()->dungeonCells[work->goalCellY][work->goalCellX].connections & DUNGEON_CELL_OPEN_RIGHT) {
                    found = 1;
                    direction = 3;
                    work->wanderState = 2;
                }
            }
            break;
        case Y_ENE_WANDER_UP_RIGHT:
            target = work->wanderOrigin;
            half = (f32)(work->wanderDistance / 2);
            target.x = work->wanderOrigin.x + half;
            target.z = work->wanderOrigin.z - half;
            if (Y_StParts_IsWithinRadiusOfSpawn(task, radius->radius, &target) == 1 && Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
                Y_StParts_IsOpenPassagePos(target) == 1) {
                work->searchX = smapWorldToColumn(target);
                work->searchY = smapWorldToRow(target);
                if (work->goalCellX == work->searchX && work->goalCellY == work->searchY) {
                    found = 1;
                    direction = 4;
                    work->wanderState = 2;
                }
            }
            break;
        case Y_ENE_WANDER_DOWN_RIGHT:
            target = work->wanderOrigin;
            half = (f32)(work->wanderDistance / 2);
            target.x = work->wanderOrigin.x + half;
            target.z = work->wanderOrigin.z + half;
            if (Y_StParts_IsWithinRadiusOfSpawn(task, radius->radius, &target) == 1 && Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
                Y_StParts_IsOpenPassagePos(target) == 1) {
                work->searchX = smapWorldToColumn(target);
                work->searchY = smapWorldToRow(target);
                if (work->goalCellX == work->searchX && work->goalCellY == work->searchY) {
                    found = 1;
                    direction = 5;
                    work->wanderState = 2;
                }
            }
            break;
        case Y_ENE_WANDER_UP_LEFT:
            target = work->wanderOrigin;
            half = (f32)(work->wanderDistance / 2);
            target.x = work->wanderOrigin.x - half;
            target.z = work->wanderOrigin.z - half;
            if (Y_StParts_IsWithinRadiusOfSpawn(task, radius->radius, &target) == 1 && Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
                Y_StParts_IsOpenPassagePos(target) == 1) {
                work->searchX = smapWorldToColumn(target);
                work->searchY = smapWorldToRow(target);
                if (work->goalCellX == work->searchX && work->goalCellY == work->searchY) {
                    found = 1;
                    direction = 6;
                    work->wanderState = 2;
                }
            }
            break;
        case Y_ENE_WANDER_DOWN_LEFT:
            target = work->wanderOrigin;
            half = (f32)(work->wanderDistance / 2);
            target.x = work->wanderOrigin.x - half;
            target.z = work->wanderOrigin.z + half;
            if (Y_StParts_IsWithinRadiusOfSpawn(task, radius->radius, &target) == 1 && Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
                Y_StParts_IsOpenPassagePos(target) == 1) {
                work->searchX = smapWorldToColumn(target);
                work->searchY = smapWorldToRow(target);
                if (work->goalCellX == work->searchX && work->goalCellY == work->searchY) {
                    found = 1;
                    direction = 7;
                    work->wanderState = 2;
                }
            }
            break;
        }
        if (found == 0) {
            attempts++;
        }
        if (attempts >= 100) {
            attempts = 0;
            found = 1;
            reset = task->workData;
            reset->mode = Y_ENE_MODE_WANDER;
            reset->wanderState = 5;
        }
    } while (found == 0);
    return direction;
}

/* Measured: propagation moves the zero initialization ahead of the work-data load (nd 8). */
#pragma push
#pragma opt_propagation off
// FUN_0044F060
u32 Y_StParts_IsWithinRadiusOfSpawn(KwlnTask *task, f32 spawnRadius, RwV3d *candidatePoint)
{
    YUnitCtlWork *work;
    YUnitData *data;
    RwV3d input;
    RwV3d delta;
    s32 index;
    u32 within;

    input = *candidatePoint;
    work = task->workData;
    within = 0;
    index = (s8)work->unitIndex;
    data = gFldUnitsEc[index].placement;
    delta.x = data->position.x - input.x;
    delta.y = data->position.y - input.y;
    delta.z = data->position.z - input.z;
    if (RwV3dLength(&delta) < spawnRadius) {
        within = 1;
    }
    return within;
}
#pragma pop

/* measured: Y_StParts_PlanEneReturnRoute 125 differing words -> 0 with both expanded (retail copies the by-value RwV3d parameter inside the caller) */
#pragma push
#pragma auto_inline on
// FUN_0044F120
int smapWorldToColumn(RwV3d position)

{
  return (int)((position.x + 400.0f) / 800.0f);
}

// FUN_0044F170
int smapWorldToRow(RwV3d position)

{
  return (int)((position.z + 400.0f) / 800.0f);
}
#pragma pop

#pragma push
#pragma auto_inline on
// FUN_0044F1C0
u32 Y_StParts_IsWithinDistance(RwV3d a, RwV3d b, f32 radius)
{
    f32 length;
    u32 inside;
    RwV3d delta;

    inside = 0;
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
    length = RwV3dLength(&delta);
    if (length < radius) {
        inside = 1;
    }
    return inside;
}
#pragma pop

#pragma push
#pragma auto_inline on
// FUN_0044F270
f32 Y_StParts_GetDistance(RwV3d a, RwV3d b)
{
    RwV3d delta;

    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
    return RwV3dLength(&delta);
}
#pragma pop

// Provisional name: 'NearerPartyMember': the retarget rule (nearer visible party member than the current target, skipped for FLDENEMY_KIND_CRIMSON while followers are dispersed) is read from code with one trace call
// FUN_0044F300
u32 Y_StParts_RetargetNearerPartyMember(char enemyRow)
{
    extern u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, RwV3d targetPos, f32 fov, f32 maxDist);
    u32 result;
    s32 nearestPcIndex;
    s32 inRange;
    YUnitRadius *radius;
    char newTargetSlot; /* the type of `unk_18` and of Y_Misc_IsFollowerNotGathered's parameter: as `s8` the int promotion of the `!= 0` test was shared with both (17 edits) */
    f32 distanceToTarget;
    s32 kind;
    YUnitCtlWork *work;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    result = 0;
    kind = gFldUnitsEc[work->unitIndex].enemyKind;
    radius = &gUnitRadiusTable[kind];
    if (gYFollowersDispersed == 1 && kind == FLDENEMY_KIND_CRIMSON) {
        return 0;
    }
    distanceToTarget = Y_StParts_GetDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                            K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask));
    if (K_FldEvent_FindNearestPcUnit(&gFldUnitsEc[work->unitIndex], radius->sightDist) != 0) {
        nearestPcIndex = K_FldEvent_FindNearestPcIndex(&gFldUnitsEc[work->unitIndex], radius->sightDist);
        if (work->targetPc != nearestPcIndex) {
            if (Y_StParts_GetDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                             K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask)) < distanceToTarget) {
                if (Y_StParts_IsStandablePos(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 1) {
                    newTargetSlot = nearestPcIndex;
                    if (K_FldEvent_WillEnemyEngage(&gFldUnitsEc[work->unitIndex]) == 1) {
                        if (newTargetSlot != 0) {
                            if ((s8)Y_Misc_IsFollowerNotGathered(newTargetSlot) == 1) {
                                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                work->targetPc = newTargetSlot;
                                result = 1;
                                gUnitCtlState[work->unitIndex] = 1;
                            }
                        } else {
                            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                            work->targetPc = newTargetSlot;
                            result = 1;
                            gUnitCtlState[work->unitIndex] = 1;
                        }
                    } else if (datGetFlag(FLG_FIELD_ENEMY_ENGAGE_ANY_LEVEL) == 0) {
                        work->targetPc = newTargetSlot;
                        result = 1;
                        gUnitCtlState[work->unitIndex] = 1;
                        Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                        work->chaseState = 0x18;
                    }
                }
            }
            inRange = Y_StParts_IsWithinDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                   K_FldFrame_CtlGetPos(gFldUnitsPc[nearestPcIndex].resrc->collisCtlTask), radius->detectRadius);
            if (inRange == 1) {
                if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                                K_FldFrame_CtlGetPos(gFldUnitsPc[nearestPcIndex].resrc->collisCtlTask), radius->sightFov,
                                                radius->sightDist) == 1) {
                    if (Y_StParts_IsStandablePos(K_FldFrame_CtlGetPos(gFldUnitsPc[nearestPcIndex].resrc->collisCtlTask), work->unitIndex) == 1) {
                        newTargetSlot = nearestPcIndex;
                        if (gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_GOLD) {
                            if (newTargetSlot != 0) {
                                if ((s8)Y_Misc_IsFollowerNotGathered(newTargetSlot) == 1) {
                                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                    work->targetPc = newTargetSlot;
                                    result = 1;
                                    gUnitCtlState[work->unitIndex] = 1;
                                }
                            } else {
                                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                work->targetPc = newTargetSlot;
                                result = 1;
                                gUnitCtlState[work->unitIndex] = 1;
                            }
                        } else if (K_FldEvent_WillEnemyEngage(&gFldUnitsEc[work->unitIndex]) == 1) {
                            if (newTargetSlot != 0) {
                                if ((s8)Y_Misc_IsFollowerNotGathered(newTargetSlot) == 1) {
                                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                    work->targetPc = newTargetSlot;
                                    result = 1;
                                    gUnitCtlState[work->unitIndex] = 1;
                                }
                            } else {
                                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                work->targetPc = newTargetSlot;
                                result = 1;
                                gUnitCtlState[work->unitIndex] = 1;
                            }
                        } else if (datGetFlag(FLG_FIELD_ENEMY_ENGAGE_ANY_LEVEL) == 0) {
                            work->targetPc = newTargetSlot;
                            result = 1;
                            gUnitCtlState[work->unitIndex] = 1;
                            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                            work->chaseState = 0x18;
                        }
                    }
                }
            }
        }
    }
    return result;
}

#pragma push
#pragma opt_loop_invariants on
/* Check whether a wandering Shadow sees a party member and, if so, start chasing it. Wander mode helper: unless
 * detectDisabled == 1 (ignoring the party) or the followers are dispersed (the split-up order) for kind 2, for every
 * active, not defeated party row in sight (K_FldEvent_FindNearestPcUnit with the kind's sightDist, then FldEvent_HasLineOfSight
 * with its fov) that passes the open-ground check Y_StParts_IsStandablePos it switches to pursuit mode 3
 * (Y_StParts_SetEneMode) with targetPc set to that party slot (0 for the hero) and sets the unit's gUnitCtlState
 * entry; a follower row also needs Y_Misc_IsFollowerNotGathered(i) == 1, and the branch taken depends on the enemy kind and on
 * flag 0xc65. */
// FUN_0044FAB0
s8 Y_StParts_DetectParty(KwlnTask *task)
{
    extern u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, RwV3d targetPos, f32 fov, f32 maxDist);
    s32 kind;
    s32 i;
    YUnitRadius *radius;
    s8 result;
    YUnitCtlWork *work;
    ResrcModelChar **resrc;
    s32 direction;
    FldUnit *row;

    work = task->workData;
    result = 0;
    kind = gFldUnitsEc[work->unitIndex].enemyKind;
    radius = &gUnitRadiusTable[kind];
    if (work->detectDisabled == 1) {
        return 0;
    }
    if (gYFollowersDispersed == 1 && kind == FLDENEMY_KIND_CRIMSON) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            if (datUnitIsGenusDefeated(gFldUnitsPc[i].genusBase) != 1) {
                if (K_FldEvent_FindNearestPcUnit(&gFldUnitsEc[work->unitIndex], radius->sightDist) != 0) {
                    resrc = &gFldUnitsPc[i].resrc;
                    if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                                K_FldFrame_CtlGetPos((*resrc)->collisCtlTask), radius->sightFov,
                                                radius->sightDist) == 1) {
                        if (Y_StParts_IsStandablePos(K_FldFrame_CtlGetPos((*resrc)->collisCtlTask), work->unitIndex) == 1) {
                            direction = K_FldEvent_FindNearestPcIndex(&gFldUnitsEc[work->unitIndex], radius->sightDist);
                            if (gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_GOLD) {
                                if (i != 0 && (s8)Y_Misc_IsFollowerNotGathered(i) == 1) {
                                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                    work->targetPc = direction;
                                    result = 1;
                                    gUnitCtlState[work->unitIndex] = 1;
                                    break;
                                } else if (K_FldEvent_IsUnitWithinDistOfHero(&gFldUnitsEc[work->unitIndex], radius->sightDist) == 1) {
                                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                    work->targetPc = 0;
                                    result = 1;
                                    gUnitCtlState[work->unitIndex] = 1;
                                    break;
                                }
                            } else if (K_FldEvent_WillEnemyEngage(&gFldUnitsEc[work->unitIndex]) == 1) {
                                if (i != 0) {
                                    if ((s8)Y_Misc_IsFollowerNotGathered(i) == 1) {
                                        Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                        work->targetPc = direction;
                                        result = 1;
                                        gUnitCtlState[work->unitIndex] = 1;
                                        break;
                                    }
                                } else if (K_FldEvent_IsUnitWithinDistOfHero(&gFldUnitsEc[work->unitIndex], radius->sightDist) == 1) {
                                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                    work->targetPc = 0;
                                    result = 1;
                                    gUnitCtlState[work->unitIndex] = 1;
                                    break;
                                }
                            } else if (datGetFlag(FLG_FIELD_ENEMY_ENGAGE_ANY_LEVEL) == 0) {
                                if (i != 0) {
                                    if ((s8)Y_Misc_IsFollowerNotGathered(i) == 1) {
                                        work->targetPc = i;
                                        gUnitCtlState[work->unitIndex] = 1;
                                        result = 1;
                                        Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                        work->chaseState = 0x18;
                                        break;
                                    }
                                } else if (K_FldEvent_IsUnitWithinDistOfHero(&gFldUnitsEc[work->unitIndex], radius->sightDist) == 1) {
                                    work->targetPc = 0;
                                    gUnitCtlState[work->unitIndex] = 1;
                                    result = 1;
                                    Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                                    work->chaseState = 0x18;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

#pragma pop
/* Check whether a Shadow in an open field sees the hero and start chasing. The open-field twin of
 * Y_StParts_DetectParty for the hero only: line of sight with the kind-1 radius row; switches to pursuit mode 3
 * with targetPc = 0 (also when flag 0xc65 is clear, chaseState = 0x18). */
// FUN_0044FFB0
s32 Y_StParts_DetectHeroOpenField(KwlnTask *task)
{
    YUnitCtlWork *work;
    YUnitRadius *radius;
    RwMatrix *matrix;
    RwV3d position;
    s32 result;

    work = task->workData;
    result = 0;
    radius = &gUnitRadiusTable[FLDENEMY_KIND_NORMAL];
    if (work->detectDisabled == 1) {
        return 0;
    }
    if (Y_UnitRow_IsActive(&gFldUnitsPc[0]) == 1 && datUnitIsGenusDefeated(gFldUnitsPc[0].genusBase) != 1 &&
        K_FldEvent_FindNearestPcUnit(&gFldUnitsEc[work->unitIndex], radius->sightDist) != 0) {
        matrix = mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl);
        position = K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask);
        if (FldEvent_HasLineOfSight(matrix, &position, radius->sightFov, radius->sightDist) == 1) {
            if (K_FldEvent_WillEnemyEngage(&gFldUnitsEc[work->unitIndex]) == 1) {
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                work->targetPc = 0;
                result = 1;
                gUnitCtlState[work->unitIndex] = 1;
            } else if (datGetFlag(FLG_FIELD_ENEMY_ENGAGE_ANY_LEVEL) == 0) {
                work->targetPc = 0;
                result = 1;
                gUnitCtlState[work->unitIndex] = 1;
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_PURSUIT);
                work->chaseState = 0x18;
            }
        }
    }
    return result;
}

/* Chase sub-states 2..6 of a Shadow in pursuit mode. Pursuit sub-states 2..5 (chaseState 2..6): 2 recomputes the
 * distance and raycasts the target's ground point (K_FldFrame_Raycast, hit.y <= 50) and walks to it at the enemy
 * kind's speed. */
// Provisional name: 'ChaseStates': the sub-state numbers 2..6 are the only structure (named by number)
// FUN_004501B0
void Y_StParts_UpdateEneChaseStates(char enemyRow)
{
    extern u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, RwV3d targetPos, f32 fov, f32 maxDist);
    extern u32 K_FldFrame_AddMovePoint(KwlnTask* task, RwV3d position, f32 duration);
    extern u32 K_FldFrame_AddTurnPoint(KwlnTask* task, RwV3d position, s32 duration);
    YUnitCtlWork *work;
    YUnitRadius *radius;
    RwLine groundProbeLine;
    s32 waitFrames;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    radius = &gUnitRadiusTable[gFldUnitsEc[work->unitIndex].enemyKind];
    switch (work->chaseState) {
    case Y_ENE_CHASE_DIRECT_PLAN:
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        work->targetDistance = Y_StParts_GetDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                    K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask));
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 0) {
            work->chaseState = 4;
            return;
        }
        {
            RwV3d hit = K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);

            groundProbeLine.end = hit;
            groundProbeLine.start = groundProbeLine.end;
            groundProbeLine.start.y = 400.0f;
            groundProbeLine.end.y = -400.0f;
            K_FldFrame_Raycast(groundProbeLine, &hit);
            if (hit.y <= 50.0f) {
                K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, hit, radius->chaseSpeed) == 0) {
                    return;
                }
                work->chaseTimer = radius->chaseWaitFrames;
            } else {
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
                gUnitCtlState[work->unitIndex] = 0;
                return;
            }
            work->chaseState = 3;
            return;
        }
    case Y_ENE_CHASE_DIRECT_TRACK:
        if ((s8)Y_StParts_RetargetNearerPartyMember(work->unitIndex) != 1) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                            K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightFov,
                                            radius->detectRadius) == 1) {
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
                return;
            }
            if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
                work->chaseState = 2;
            }
            waitFrames = work->chaseTimer;
            if (waitFrames <= 0) {
                work->chaseState = 2;
                return;
            }
            work->chaseTimer = waitFrames - 1;
            return;
        }
        break;
    case Y_ENE_CHASE_RADIUS_PLAN:
        if (Y_StParts_IsStandablePos(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
            return;
        }
        if (Y_StParts_IsWithinDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), 3.0f * radius->sightDist) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
            return;
        }
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 1) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->chaseState = 2;
            return;
        }
        if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                        K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightFov,
                                        radius->detectRadius) == 1) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
            return;
        }
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            Y_StParts_MoveEneToSpawnRadiusEdgeTowardTarget(work->unitIndex);
            work->chaseState = 5;
            return;
        }
        break;
    case Y_ENE_CHASE_RADIUS_TRACK:
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 1) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->chaseState = 2;
            return;
        }
        if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                        K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightFov,
                                        radius->detectRadius) == 1) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
            return;
        }
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            K_FldFrame_AddTurnPoint(gFldUnitsEc[work->unitIndex].moverTask,
                          K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), 5);
            work->chaseState = 4;
        }
        break;
    }
}

/* Chase sub-states 7..11 of a Shadow in pursuit mode (a copy of the 2..6 states). The copy of Y_StParts_UpdateEneChaseStates for
 * pursuit sub-states 7..11 (case 7 = the entry; the same checks with state numbers + 5). */
// Provisional name: 'Alt': the copy of the chase steps for sub-states 7..11 (the numbers are the only structure)
// FUN_00450B30
void Y_StParts_UpdateEneChaseStatesAlt(char enemyRow)
{
    extern u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, RwV3d targetPos, f32 fov, f32 maxDist);
    extern u32 K_FldFrame_AddMovePoint(KwlnTask* task, RwV3d position, f32 duration);
    extern u32 K_FldFrame_AddTurnPoint(KwlnTask* task, RwV3d position, s32 duration);
    YUnitCtlWork *work;
    YUnitRadius *radius;
    RwLine groundProbeLine;
    s32 waitFrames;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    radius = &gUnitRadiusTable[gFldUnitsEc[work->unitIndex].enemyKind];
    switch (work->chaseState) {
    case Y_ENE_CHASE_ALT_DIRECT_PLAN:
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        work->targetDistance = Y_StParts_GetDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                    K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask));
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 0) {
            work->chaseState = 9;
            return;
        }
        {
            RwV3d hit = K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);

            groundProbeLine.end = hit;
            groundProbeLine.start = groundProbeLine.end;
            groundProbeLine.start.y = 400.0f;
            groundProbeLine.end.y = -400.0f;
            K_FldFrame_Raycast(groundProbeLine, &hit);
            if (hit.y <= 50.0f) {
                K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                if (K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, hit, radius->chaseSpeed) == 0) {
                    return;
                }
                work->chaseTimer = radius->chaseWaitFrames;
            } else {
                work->chaseState = 9;
                return;
            }
            work->chaseState = 8;
            return;
        }
    case Y_ENE_CHASE_ALT_DIRECT_TRACK:
        if ((s8)Y_StParts_RetargetNearerPartyMember(work->unitIndex) != 1) {
            if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                            K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightFov,
                                            radius->detectRadius) == 1) {
                Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
                return;
            }
            if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
                work->chaseState = 7;
            }
            waitFrames = work->chaseTimer;
            if (waitFrames <= 0) {
                work->chaseState = 7;
                return;
            }
            work->chaseTimer = waitFrames - 1;
            return;
        }
        break;
    case Y_ENE_CHASE_ALT_RADIUS_PLAN:
        if (Y_StParts_IsStandablePos(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
            return;
        }
        if (Y_StParts_IsWithinDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), 3.0f * radius->sightDist) == 0) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_WANDER);
            gUnitCtlState[work->unitIndex] = 0;
            return;
        }
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 1) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->chaseState = 7;
            return;
        }
        if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                        K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightFov,
                                        radius->detectRadius) == 1) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
            return;
        }
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            Y_StParts_MoveEneToSpawnRadiusEdgeTowardTarget(work->unitIndex);
            work->chaseState = 10;
            return;
        }
        break;
    case Y_ENE_CHASE_ALT_RADIUS_TRACK:
        if (Y_StParts_IsWithinSpawnRadius(K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), work->unitIndex) == 1) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->chaseState = 7;
            return;
        }
        if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl),
                                        K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightFov,
                                        radius->detectRadius) == 1) {
            Y_StParts_SetEneMode(work->unitIndex, Y_ENE_MODE_ENGAGE);
            return;
        }
        if (K_FldFrame_GetMovePointCount(gFldUnitsEc[work->unitIndex].moverTask) == 0) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            K_FldFrame_AddTurnPoint(gFldUnitsEc[work->unitIndex].moverTask,
                          K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), 5);
            work->chaseState = 9;
        }
        break;
    }
}

/* Y_StParts_FindEneChasePath floods outward from the unit's cell for `limit` rings without entering the leader's cell and leaves the first
   cell of the last ring in startX/startY.  Rewritten from the disassembly: the neighbour centre is three float locals (retail
   keeps x and z in scratch registers and never sets y), direction -1 is tested before the switch, the start index is written
   out at the queue seed and again for the saved copy (the first is narrowed for the visited mark, 0x004519e4), and the copy
   loop has its own counter. */
#pragma push
/* measured: Y_StParts_FindEneChasePath 181 edit instructions (5 words short) without opt_loop_invariants, 0 with: the promoted `limit` and
   `count` are formed in the loop preheaders (0x00451a18, 0x00451a30). */
#pragma opt_loop_invariants on
// Provisional name: 'EneChasePath': breadth-first expansion over the 16x16 cells with three s16[0x100] arrays; the path array roles are read from code
// FUN_004514A0
s32 Y_StParts_FindEneChasePath(char enemyRow)
{
    YUnitCtlWork *work;
    YUnitRadius *radius;
    RwV3d delta;
    RwV3d selfPosition;
    RwV3d goalPosition;
    RwV3d start;
    RwV3d goal;
    s16 next[0x100];
    s16 current[0x100];
    s16 visited[0x100];
    s16 column;
    s16 row;
    s16 goalIndex;
    s32 startIndex;
    s16 limit;
    s16 direction;
    s16 iterations;
    s16 count;
    s16 added;
    s32 i;
    s32 j;
    s32 k;
    f32 best;
    f32 length;
    f32 x;
    f32 y; /* never assigned: retail subtracts from whatever $f20 holds (0x00451744) */
    f32 z;
    s32 cell;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    best = 0.0f;
    iterations = 0;
    count = 1;
    direction = -1;
    radius = &gUnitRadiusTable[gFldUnitsEc[enemyRow].enemyKind];
    selfPosition = K_FldFrame_CtlGetPos(gFldUnitsEc[enemyRow].resrc->collisCtlTask);
    goalPosition = K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
    goalPosition.y = 0.0f;
    start = selfPosition;
    column = smapWorldToColumn(start);
    row = smapWorldToRow(start);
    goal = goalPosition;
    goalIndex = smapWorldToColumn(goal) + smapWorldToRow(goal) * 0x10;
    limit = (3.0f * radius->radius) / 800.0f;
    for (i = 0; i < 0x100; i++) {
        current[i] = 0;
        next[i] = -1;
        visited[i] = 0;
    }
    if (goalIndex == column + row * 0x10) {
        if (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_UP) {
            x = 800.0f * (f32)column;
            z = 800.0f * (f32)(row - 1);
            delta.x = x - goalPosition.x;
            delta.y = y - goalPosition.y;
            delta.z = z - goalPosition.z;
            length = RwV3dNormalize(&delta, &delta);
            if (best < length) {
                best = length;
                direction = 1;
            }
        }
        if (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_LEFT) {
            x = 800.0f * (f32)(column - 1);
            z = 800.0f * (f32)row;
            delta.x = x - goalPosition.x;
            delta.y = y - goalPosition.y;
            delta.z = z - goalPosition.z;
            length = RwV3dNormalize(&delta, &delta);
            if (best < length) {
                best = length;
                direction = 2;
            }
        }
        if (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_RIGHT) {
            x = 800.0f * (f32)(column + 1);
            z = 800.0f * (f32)row;
            delta.x = x - goalPosition.x;
            delta.y = y - goalPosition.y;
            delta.z = z - goalPosition.z;
            length = RwV3dNormalize(&delta, &delta);
            if (best < length) {
                best = length;
                direction = 3;
            }
        }
        if (K_Field_Get()->dungeonCells[row][column].connections & DUNGEON_CELL_OPEN_DOWN) {
            x = 800.0f * (f32)column;
            z = 800.0f * (f32)(row + 1);
            delta.x = x - goalPosition.x;
            delta.y = y - goalPosition.y;
            delta.z = z - goalPosition.z;
            length = RwV3dNormalize(&delta, &delta);
            if (best < length) {
                best = length;
                direction = 4;
            }
        }
        if (direction == -1) {
            return 0;
        }
        switch (direction) {
        case 1:
            row--;
            break;
        case Y_ENE_ESCAPE_STEP_LEFT:
            column--;
            break;
        case Y_ENE_ESCAPE_STEP_RIGHT:
            column++;
            break;
        case Y_ENE_ESCAPE_STEP_DOWN:
            row++;
            break;
        }
    }
    current[0] = column + row * 0x10;
    visited[current[0]] = 1;
    startIndex = column + row * 0x10;
    do {
        added = 0;
        for (j = 0; j < count; j++) {
            cell = current[j];
            if (K_Field_Get()->dungeonCells[cell / 0x10][cell % 0x10].connections & DUNGEON_CELL_OPEN_UP) {
                if (visited[cell - 0x10] == 0) {
                    if (goalIndex != cell - 0x10) {
                        next[added] = cell - 0x10;
                        added++;
                        visited[cell - 0x10] = 1;
                    }
                }
            }
            if (K_Field_Get()->dungeonCells[cell / 0x10][cell % 0x10].connections & DUNGEON_CELL_OPEN_RIGHT) {
                if (visited[cell + 1] == 0) {
                    if (goalIndex != cell + 1) {
                        next[added] = cell + 1;
                        added++;
                        visited[cell + 1] = 1;
                    }
                }
            }
            if (K_Field_Get()->dungeonCells[cell / 0x10][cell % 0x10].connections & DUNGEON_CELL_OPEN_LEFT) {
                if (visited[cell - 1] == 0) {
                    if (goalIndex != cell - 1) {
                        next[added] = cell - 1;
                        added++;
                        visited[cell - 1] = 1;
                    }
                }
            }
            if (K_Field_Get()->dungeonCells[cell / 0x10][cell % 0x10].connections & DUNGEON_CELL_OPEN_DOWN) {
                if (visited[cell + 0x10] == 0) {
                    if (goalIndex != cell + 0x10) {
                        next[added] = cell + 0x10;
                        added++;
                        visited[cell + 0x10] = 1;
                    }
                }
            }
        }
        count = added;
        for (k = 0; k < count; k++) {
            current[k] = -1;
            current[k] = next[k];
            next[k] = -1;
        }
        iterations++;
        if (iterations >= limit) {
            added = 0;
        }
    } while (added != 0);
    if (current[0] == startIndex) {
        return 0;
    }
    work->startX = current[0] % 0x10;
    work->startY = current[0] / 0x10;
    return 1;
}
#pragma pop

/* Plans a Shadow's way back: with no start cell stored runs the breadth-first search (Y_StParts_FindEneChasePath) and on failure clears the move
 * queue and stays at its own cell with chase state 0xf; otherwise plans a cell route to (startX, startY) and sets chase state 0xd on success, 0xf
 * on failure. */
// Provisional name: 'ReturnRoute': with a stored start cell plans back to it, else runs the flood search; chase states 0xd / 0xf are unnamed
// FUN_00451D70
void Y_StParts_PlanEneReturnRoute(KwlnTask *task)
{
    YUnitCtlWork *work;
    u8 startX;

    work = task->workData;
    startX = work->startX;
    if (startX == 0 && work->startY == 0) {
        if (Y_StParts_FindEneChasePath(work->unitIndex) == 0) {
            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
            work->wanderTarget = K_FldDungeon_GetCellMarkerPos(smapWorldToColumn(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask)),
                                        smapWorldToRow(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask)));
            work->chaseState = 0xf;
        }
    } else {
        if (Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                         K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask), startX,
                         work->startY) == 1) {
            work->chaseState = 0xd;
        } else {
            work->chaseState = 0xf;
        }
    }
}

/* Y_StParts_FindReaperSpawnPos picks the farthest open cell around the leader.  The cell test is one inline predicate expanded twice: retail
   materialises its 1/0 result, narrows it and compares it with 1 at both sites (0x004521b0 and 0x00452288), and narrows each
   coordinate sum once as its parameter. */
static inline s8 Y_Smap_IsOpenCell(s8 x, s8 z)
{
    if (x >= 0 && x < 16 && z >= 0 && z < 16 && K_Field_Get()->dungeonCells[z][x].occupied == 1 &&
        K_Field_Get()->dungeonCells[z][x].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
        return 1;
    }
    return 0;
}

#pragma push
/* measured: Y_StParts_FindReaperSpawnPos 191 edit instructions without opt_loop_invariants, 0 with: retail hoists `column + i`, the narrowed column
   and its `<< 4` out of the row loop (spilled at 0xD0 / 0xC0, 0x004520f0). */
#pragma opt_loop_invariants on
/* Position of the open dungeon cell farthest from the hero: where the Reaper appears. From the hero's cell scans
 * 16 x 16 offsets (+i,+j and -i,-j) for open occupied cells that are not the stairs block (pattern 8) and returns
 * the one with the largest i + j (800 * cell). */
// FUN_00452010
RwV3d Y_StParts_FindReaperSpawnPos(void)
{
    RwV3d position = K_FldFrame_CtlGetPos(gFldUnitsPc[0].resrc->collisCtlTask);
    RwV3d result;
    s32 i;
    s32 j;
    s8 best = 0;
    s8 column = smapWorldToColumn(position);
    s8 row = smapWorldToRow(position);
    s8 bestX;
    s8 bestZ;

    for (i = 0; i < 16; i++) {
        for (j = 0; j < 16; j++) {
            if (Y_Smap_IsOpenCell(column + i, row + j) == 1) {
                if (best <= i + j) {
                    best = i + j;
                    bestX = column + i;
                    bestZ = row + j;
                }
            }
            if (Y_Smap_IsOpenCell(column - i, row - j) == 1) {
                if (best <= i + j) {
                    best = i + j;
                    bestX = column - i;
                    bestZ = row - j;
                }
            }
        }
    }
    if (best != 0) {
        result.x = 800.0f * bestX;
        result.y = 0.0f;
        result.z = 800.0f * bestZ;
        return result;
    }
    return position;
}
#pragma pop
/* Y_StParts_SwitchRouteChaseTarget looks for another live party member in sight and re-routes to it.  Every unit resource is written as
   `gFldUnitsPc[i].resrc` / `gFldUnitsEc[work->unitIndex].resrc` at its use and every argument of the path requests in the call;
   the earlier body held the player row in three pointer locals and was 6 instructions short. */
#pragma push
/* measured: Y_StParts_SwitchRouteChaseTarget 26 edit instructions (one instruction short) without opt_loop_invariants, 0 with: retail keeps
   `&gFldUnitsPc[i].resrc` hoisted beside the direct loads (`addiu $s1,$v0,0x54` at 0x0045248c). */
#pragma opt_loop_invariants on
/* While a Shadow follows a cell route to a party member, switch to another member that comes into sight. Called
 * every frame from the route-chase sub-states 0x13..0x16 of Y_StParts_UpdateEnePursuitMode: for every other party
 * row with HP > 0 (Y_Misc_GetFieldUnitHp) that is within the sight distance, in line of sight and farther than the sight
 * distance from the current target. */
// Provisional name: 'SwitchRouteChaseTarget': retarget rule read from code (other party row alive, within sight, in line of sight, farther than the sight distance from the current target)
// FUN_004523C0
u32 Y_StParts_SwitchRouteChaseTarget(KwlnTask *unused, char enemyRow)
{
    extern u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, RwV3d targetPos, f32 fov, f32 maxDist);
    YUnitCtlWork *work;
    YUnitRadius *radius;
    s16 memberColumn;
    s16 memberRow;
    s32 i;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    radius = &gUnitRadiusTable[gFldUnitsEc[work->unitIndex].enemyKind];
    for (i = 0; i < 4; i++) {
        if (i != work->targetPc && (u16)Y_Misc_GetFieldUnitHp(i) > 0) {
            if (Y_StParts_IsWithinDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask), K_FldFrame_CtlGetPos(gFldUnitsPc[i].resrc->collisCtlTask), radius->sightDist) == 1) {
                if (FldEvent_HasLineOfSight(mdlGetMatrix(gFldUnitsEc[work->unitIndex].resrc->mdl), K_FldFrame_CtlGetPos(gFldUnitsPc[i].resrc->collisCtlTask),
                                            radius->sightFov, radius->sightDist) == 1) {
                    if (Y_StParts_IsWithinDistance(K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                     K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask), radius->sightDist) == 0) {
                        memberColumn = K_FldFrame_CtlGetXGrid(gFldUnitsPc[i].resrc->collisCtlTask);
                        memberRow = K_FldFrame_CtlGetZGrid(gFldUnitsPc[i].resrc->collisCtlTask);
                        if (K_Field_Get()->dungeonCells[memberRow][memberColumn].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                            if (Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                             K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask), smapWorldToColumn(work->position),
                                             smapWorldToRow(work->position)) == 1) {
                                K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                                work->chaseState = 0x14;
                            }
                        } else {
                            K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
                            Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                                         K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask), K_FldFrame_CtlGetXGrid(gFldUnitsPc[i].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[i].resrc->collisCtlTask));
                            K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                            work->targetPc = i;
                            work->chaseState = 0x14;
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}
#pragma pop

/* Y_StParts_ReplanRouteChase: every argument of the two path requests is written in the call.  With the start cell and the goal cell in locals
   the folded `&gFldUnitsPc[pcSlot].resrc` was formed after the start-cell calls (retail: before them, 0x00452e30) and the two
   inlined smap conversions took each other's parameter slot (27 edit instructions). */
// FUN_00452A70
u32 Y_StParts_ReplanRouteChase(char enemyRow, char partySlot)
{
    YUnitCtlWork* work;
    s16 memberColumn;
    s16 memberRow;
    RwV3d movement;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    memberColumn = K_FldFrame_CtlGetXGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
    memberRow = K_FldFrame_CtlGetZGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
    movement.x = K_FldFrame_CtlGetPos(gFldUnitsPc[partySlot].resrc->collisCtlTask).x - work->trackedPosition.x;
    movement.y = K_FldFrame_CtlGetPos(gFldUnitsPc[partySlot].resrc->collisCtlTask).y - work->trackedPosition.y;
    movement.z = K_FldFrame_CtlGetPos(gFldUnitsPc[partySlot].resrc->collisCtlTask).z - work->trackedPosition.z;
    if (!(RwV3dNormalize(&movement, &movement) < 1600.0f)) {
        K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
        work->trackedPosition = K_FldFrame_CtlGetPos(gFldUnitsPc[partySlot].resrc->collisCtlTask);
        if (K_Field_Get()->dungeonCells[memberRow][memberColumn].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
            /* retail calls both grid getters here and drops the results (0x00452c84, 0x00452cb0) */
            K_FldFrame_CtlGetXGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
            K_FldFrame_CtlGetZGrid(gFldUnitsPc[work->targetPc].resrc->collisCtlTask);
            if (Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                            K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                            K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                            smapWorldToColumn(work->position), smapWorldToRow(work->position)) == 1) {
                K_FldFrame_SetMovePathMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
                work->chaseState = 0x14;
            }
            return 1;
        }
        Y_StParts_PlanEneRoute(work->unitIndex, K_FldFrame_CtlGetXGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                     K_FldFrame_CtlGetZGrid(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                     K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask),
                     K_FldFrame_CtlGetXGrid(gFldUnitsPc[partySlot].resrc->collisCtlTask), K_FldFrame_CtlGetZGrid(gFldUnitsPc[partySlot].resrc->collisCtlTask));
        work->chaseState = 0x14;
        return 1;
    }
    return 0;
}

/* Y_StParts_FindStairsEntrancePos finds the stairs block (the first placed cell of pattern 8) and returns the cell outside its open side; the
   stairs-side cell goes to `stairsBlockCellPosition`.  It returns the position by value (the caller's `work->position = Y_StParts_FindStairsEntrancePos(task)` is
   the call at 0x0044af14 and the member copy after it); the earlier out-pointer prototype was a guess.  The second scan has its own counters: one
   pair for both scans coloured the second scan's row and column the other way round (24 edit instructions). */
#pragma push
/* measured: Y_StParts_FindStairsEntrancePos 20 edit instructions without opt_loop_invariants, 0 with: `row << 8` and `blockCol << 4` sit in the
   inner loops' preheaders (0x00452fb0, 0x00453040). */
#pragma opt_loop_invariants on
// FUN_00452F70
RwV3d Y_StParts_FindStairsEntrancePos(KwlnTask *task)
{
    YUnitCtlWork *work;
    s32 col;
    s32 row;
    s32 blockColumn;
    s32 blockRow;
    s32 stairsBlockColumn;
    s32 stairsBlockRow;
    RwV3d position;

    work = task->workData;
    for (row = 0; row < 0x10; row++) {
        for (col = 0; col < 0x10; col++) {
            if (K_Field_Get()->dungeonCells[row][col].placed == 1 &&
                K_Field_Get()->dungeonCells[row][col].patternId == DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                stairsBlockColumn = col;
                stairsBlockRow = row;
                goto found; /* shared exit: both loops end here (retail `b` at 0x00453008); a found flag with break is 6 words long, 120 edits */
            }
        }
    }
found:
    for (blockColumn = stairsBlockColumn; blockColumn < stairsBlockColumn + 2; blockColumn++) {
        for (blockRow = stairsBlockRow; blockRow < stairsBlockRow + 2; blockRow++) {
            if ((K_Field_Get()->dungeonCells[blockRow][blockColumn].connections & DUNGEON_CELL_OPEN_UP) != 0 &&
                K_Field_Get()->dungeonCells[blockRow - 1][blockColumn].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                position = K_FldDungeon_GetCellMarkerPos(blockColumn, blockRow - 1);
                work->stairsBlockCellPosition = K_FldDungeon_GetCellMarkerPos(blockColumn, blockRow);
            }
            if ((K_Field_Get()->dungeonCells[blockRow][blockColumn].connections & DUNGEON_CELL_OPEN_LEFT) != 0 &&
                K_Field_Get()->dungeonCells[blockRow][blockColumn - 1].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                position = K_FldDungeon_GetCellMarkerPos(blockColumn - 1, blockRow);
                work->stairsBlockCellPosition = K_FldDungeon_GetCellMarkerPos(blockColumn, blockRow);
            }
            if ((K_Field_Get()->dungeonCells[blockRow][blockColumn].connections & DUNGEON_CELL_OPEN_DOWN) != 0 &&
                K_Field_Get()->dungeonCells[blockRow + 1][blockColumn].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                position = K_FldDungeon_GetCellMarkerPos(blockColumn, blockRow + 1);
                work->stairsBlockCellPosition = K_FldDungeon_GetCellMarkerPos(blockColumn, blockRow);
            }
            if ((K_Field_Get()->dungeonCells[blockRow][blockColumn].connections & DUNGEON_CELL_OPEN_RIGHT) != 0 &&
                K_Field_Get()->dungeonCells[blockRow][blockColumn + 1].patternId != DUNGEON_CELL_PATTERN_STAIRS_BLOCK) {
                position = K_FldDungeon_GetCellMarkerPos(blockColumn + 1, blockRow);
                work->stairsBlockCellPosition = K_FldDungeon_GetCellMarkerPos(blockColumn, blockRow);
            }
        }
    }
    return position;
}
#pragma pop
#pragma push
#pragma opt_loop_invariants on
// FUN_004532D0
void Y_StParts_SetEnemiesPaused(u8 value)
{
    YUnitWork *work;
    s32 i;

    for (i = 0; i < 0x18; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1) {
            work = gFldUnitsEc[i].thinkTask->workData;
            work->enemyPaused = value;
            if ((s8)value == 0) {
                K_FldFrame_SetMoverUpdateMode(gFldUnitsEc[(s8)work->mode].moverTask, 0);
            } else {
                K_FldFrame_SetMoverUpdateMode(gFldUnitsEc[(s8)work->mode].moverTask, 1);
            }
        }
    }
}

#pragma pop
#pragma push
#pragma opt_loop_invariants on
// FUN_004533E0
void Y_StParts_SetEnemiesDetectDisabled(u8 detectDisabled)
{
    s32 i;

    for (i = 0; i < 0x18; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1) {
            /* alias view of the enemy think work (YUnitCtlWork::detectDisabled, a char: retyping the store costs sign-extension code) */
            ((YUnitWork *)gFldUnitsEc[i].thinkTask->workData)->enemyDetectDisabled = detectDisabled;
        }
    }
}
#pragma pop

// FUN_00453460

short Y_StParts_GetEngagingEnemyRow(void)

{
  return gYEngagingEnemyRow;
}

// FUN_00453470
void Y_StParts_SetEngagingEnemyRow(s16 enemyRow)
{
    gYEngagingEnemyRow = enemyRow;
}

// FUN_00453480

char Y_StParts_GetEngagingTargetPc(void)

{
  return gYEngagingTargetPc;
}

// FUN_00453490
void FUN_00453490(KwlnTask *task)
{
    *(u8 *)task->workData = 6;
}

/* Y_StParts_ExpandEnePathSearch expands the current search cell into its four neighbours (the unit-chase copy of Y_Misc_ExpandFollowerPathSearch in y_misc.c,
   with the walkable test added).  Like its twin it is written with the fields at every use: only the first neighbour has an
   index local, and retail re-forms the node address after each store in the other three (0x00453810 onwards).  No pragma:
   the earlier opt_propagation off / opt_common_subs off pair belonged to a body built on node pointers (515 edits). */
#pragma opt_propagation reset
#pragma opt_common_subs reset
/* One breadth-first expansion step of a Shadow's route search. */
// FUN_004534B0
u32 Y_StParts_ExpandEnePathSearch(char slot)
{
    YUnitCtlWork *work;
    RwV3d target;
    u8 startIndex;
    u8 index;

    work = gFldUnitsEc[slot].thinkTask->workData;
    startIndex = work->startX + work->startY * 0x10;
    if (work->searchX == 0 && work->searchY == 0) {
        work->state = 0x2a;
        return 1;
    }
    if (K_Field_Get()->dungeonCells[work->searchY][work->searchX].connections & DUNGEON_CELL_OPEN_UP) {
        target.x = 800.0f * (f32)work->searchX;
        target.z = 800.0f * (f32)(work->searchY - 1);
        if (Y_StParts_IsStandablePos(target, work->unitIndex) == 1 || gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_REAPER) {
            index = work->searchX + (work->searchY - 1) * 0x10;
            if (work->path[index].prevX == 0 && work->path[index].prevY == 0) {
                work->path[index].prevX = work->searchX;
                work->path[index].prevY = work->searchY - 1;
                work->path[index].nextX = work->searchX;
                work->path[index].nextY = work->searchY;
                work->open[work->queueHead] = index;
                work->queueHead++;
                if (work->path[index].prevX == work->startX && work->path[index].prevY == work->startY) {
                    work->path[startIndex].prevX = work->startX;
                    work->path[startIndex].prevY = work->startY;
                    work->path[startIndex].nextX = work->startX;
                    work->path[startIndex].nextY = work->startY + 1;
                    return 2;
                }
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->searchY][work->searchX].connections & DUNGEON_CELL_OPEN_LEFT) {
        target.x = 800.0f * (f32)(work->searchX - 1);
        target.z = 800.0f * (f32)work->searchY;
        if (Y_StParts_IsStandablePos(target, work->unitIndex) == 1 || gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_REAPER) {
            if (work->path[work->searchX - 1 + work->searchY * 0x10].prevX == 0 && work->path[work->searchX - 1 + work->searchY * 0x10].prevY == 0) {
                work->path[work->searchX - 1 + work->searchY * 0x10].prevX = work->searchX - 1;
                work->path[work->searchX - 1 + work->searchY * 0x10].prevY = work->searchY;
                work->path[work->searchX - 1 + work->searchY * 0x10].nextX = work->searchX;
                work->path[work->searchX - 1 + work->searchY * 0x10].nextY = work->searchY;
                work->open[work->queueHead] = work->searchX - 1 + work->searchY * 0x10;
                work->queueHead++;
                if (work->path[work->searchX - 1 + work->searchY * 0x10].prevX == work->startX && work->path[work->searchX - 1 + work->searchY * 0x10].prevY == work->startY) {
                    work->path[startIndex].prevX = work->startX;
                    work->path[startIndex].prevY = work->startY;
                    work->path[startIndex].nextX = work->startX + 1;
                    work->path[startIndex].nextY = work->startY;
                    return 2;
                }
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->searchY][work->searchX].connections & DUNGEON_CELL_OPEN_RIGHT) {
        target.x = 800.0f * (f32)(work->searchX + 1);
        target.z = 800.0f * (f32)work->searchY;
        if (Y_StParts_IsStandablePos(target, work->unitIndex) == 1 || gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_REAPER) {
            if (work->path[work->searchX + 1 + work->searchY * 0x10].prevX == 0 && work->path[work->searchX + 1 + work->searchY * 0x10].prevY == 0) {
                work->path[work->searchX + 1 + work->searchY * 0x10].prevX = work->searchX + 1;
                work->path[work->searchX + 1 + work->searchY * 0x10].prevY = work->searchY;
                work->path[work->searchX + 1 + work->searchY * 0x10].nextX = work->searchX;
                work->path[work->searchX + 1 + work->searchY * 0x10].nextY = work->searchY;
                work->open[work->queueHead] = work->searchX + 1 + work->searchY * 0x10;
                work->queueHead++;
                if (work->path[work->searchX + 1 + work->searchY * 0x10].prevX == work->startX && work->path[work->searchX + 1 + work->searchY * 0x10].prevY == work->startY) {
                    work->path[startIndex].prevX = work->startX;
                    work->path[startIndex].prevY = work->startY;
                    work->path[startIndex].nextX = work->startX - 1;
                    work->path[startIndex].nextY = work->startY;
                    return 2;
                }
            }
        }
    }
    if (K_Field_Get()->dungeonCells[work->searchY][work->searchX].connections & DUNGEON_CELL_OPEN_DOWN) {
        target.x = 800.0f * (f32)work->searchX;
        target.z = 800.0f * (f32)(work->searchY + 1);
        if (Y_StParts_IsStandablePos(target, work->unitIndex) == 1 || gFldUnitsEc[work->unitIndex].enemyKind == FLDENEMY_KIND_REAPER) {
            if (work->path[work->searchX + (work->searchY + 1) * 0x10].prevX == 0 && work->path[work->searchX + (work->searchY + 1) * 0x10].prevY == 0) {
                work->path[work->searchX + (work->searchY + 1) * 0x10].prevX = work->searchX;
                work->path[work->searchX + (work->searchY + 1) * 0x10].prevY = work->searchY + 1;
                work->path[work->searchX + (work->searchY + 1) * 0x10].nextX = work->searchX;
                work->path[work->searchX + (work->searchY + 1) * 0x10].nextY = work->searchY;
                work->open[work->queueHead] = work->searchX + (work->searchY + 1) * 0x10;
                work->queueHead++;
                if (work->path[work->searchX + (work->searchY + 1) * 0x10].prevX == work->startX && work->path[work->searchX + (work->searchY + 1) * 0x10].prevY == work->startY) {
                    work->path[startIndex].prevX = work->startX;
                    work->path[startIndex].prevY = work->startY;
                    work->path[startIndex].nextX = work->startX;
                    work->path[startIndex].nextY = work->startY - 1;
                    return 2;
                }
            }
        }
    }
    return 0;
}


/* Y_StParts_BuildEneRoute walks the found path from the start cell into the queue.  x and y are the cell in hand, first the start
   cell and then each node's next cell (retail keeps both in $t0/$a3 throughout); with separate start locals the two start
   loads were not both ahead of the first store unless opt_propagation was off (4 edit instructions). */
#pragma push
/* measured: Y_StParts_BuildEneRoute 13 edit instructions without opt_loop_invariants, 0 with: `found = 1` is a register set in the preheader (0x00453e18). */
#pragma opt_loop_invariants on
/* Build the cell route of a Shadow from the finished path search. Clears queue[], then follows path[].next from
 * the start cell up to the goal into queue[] (the Shadow's route cells); twin of Y_Misc_BuildFollowerRoute. */
// FUN_00453D90
void Y_StParts_BuildEneRoute(char enemyRow)
{
    YUnitCtlWork *work;
    s32 found;
    s32 steps;
    s32 i;
    s32 x;
    s32 y;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    found = 0;
    steps = 0;
    work->queueHead = 0;
    for (i = 0; i < 0x100; i++) {
        work->queue[i].x = 0;
        work->queue[i].y = 0;
    }
    x = work->startX;
    y = work->startY;
    work->queue[work->queueHead].x = x;
    work->queue[work->queueHead].y = y;
    do {
        x = work->path[work->queue[work->queueHead].x + work->queue[work->queueHead].y * 0x10].nextX;
        y = work->path[work->queue[work->queueHead].x + work->queue[work->queueHead].y * 0x10].nextY;
        work->queueHead++;
        if (x == work->goalX && y == work->goalY) {
            found = 1;
        } else {
            work->queue[work->queueHead].x = work->path[x + y * 0x10].prevX;
            work->queue[work->queueHead].y = work->path[x + y * 0x10].prevY;
        }
        steps++;
        if (steps >= 100) {
            found = 1;
        }
    } while (found == 0);
}
#pragma pop

// FUN_00453ED0
u32 Y_StParts_PlanEneRoute(char slot, char goalX, char goalY, YVec3f goalPos, char startX, char startY)
{
    YUnitCtlWork *work;
    YUnitCtlWork *step;
    FldUnit *row;
    YPathNode *node;
    s32 *openSlot;
    s32 i;
    s32 j;
    s32 first;
    char state;
    char blocked;

    work = gFldUnitsEc[slot].thinkTask->workData;
    /* One value into the signed goal pair and the unsigned search cell: retail stores the raw parameter four times
     * (0x00453f20); as separate statements the second u8 conversion (goalX below) shares a masked copy. */
    work->searchX = work->goalCellX = goalX;
    work->searchY = work->goalCellY = goalY;
    work->goalPosition = goalPos;
    for (i = 0; i < 0x100; i++) {
        node = &work->path[i];
        node->prevX = 0;
        node->prevY = 0;
        node->nextX = 0;
        node->nextY = 0;
        /* The clear forms the queue slot address with base + index (E.5). */
        openSlot = &work->open[i];
        *openSlot = 0;
    }
    work->queueHead = 0;
    work->goalX = goalX;
    work->goalY = goalY;
    work->startX = startX;
    work->startY = startY;
    work->wanderOrigin = goalPos;
    if (goalX == startX && goalY == startY) {
        return 0;
    }
    blocked = 0;
    do {
        state = Y_StParts_ExpandEnePathSearch(work->unitIndex);
        row = &gFldUnitsEc[work->unitIndex];
        step = row->thinkTask->workData;
        first = step->open[0];
        step->queueHead = 0;
        for (j = 0; j < 0xff; j++) {
            openSlot = &step->open[j];
            *openSlot = step->open[j + 1];
            if (*openSlot != 0) {
                step->queueHead = step->queueHead + 1;
            }
        }
        node = &step->path[first];
        step->searchX = node->prevX;
        step->searchY = node->prevY;
        if (state == 1) {
            state = 2;
            blocked = 1;
        }
    } while (state != 2);
    if (blocked == 0) {
        Y_StParts_BuildEneRoute(work->unitIndex);
        return 1;
    }
    return 0;
}

// FUN_00454110
void Y_StParts_UpdateEneThinkOpenField(KwlnTask *task)
{
    YUnitCtlWork *work;

    work = task->workData;
    switch ((s8)work->mode) {
    case Y_ENE_MODE_PURSUIT:
        Y_StParts_UpdateEnePursuitModeOpenField(task);
        break;
    case Y_ENE_MODE_WANDER:
        Y_StParts_UpdateEneWanderModeOpenField(task);
        break;
    case Y_ENE_MODE_ENGAGE:
        K_FldFrame_ClearMovePoints(gFldUnitsEc[(s8)work->unitIndex].moverTask);
        K_FldFrame_SetMovePathMode(gFldUnitsEc[(s8)work->unitIndex].moverTask, 0);
        gYEngagingEnemyRow = (s8)work->unitIndex;
        gYEngagingTargetPc = 0;
        break;
    case Y_ENE_MODE_NONE:
        break;
    default:
        break;
    }
}

// FUN_004541F0
void *Y_StParts_UpdateEneDeadEffectProcTask(KwlnTask *task)
{
    YFxSpawnWork *work;

    work = task->workData;
    switch (work->state) {
    case 0:
        work->position.y = work->position.y + 100.0f;
        K_FldFrame_StartEplSlot((K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_SIBOU]), &work->position);
        work->state = 1;
        break;
    case 1:
        return KWLNTASK_STOP;
    default:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00454290
void Y_StParts_DestroyEneDeadEffectProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_004542C0
KwlnTask *Y_StParts_CreateEneDeadEffectProcTask(char slot)
{
    KwlnTask *task;
    YFxSpawnWork *work;
    YVec3f vec;

    work = RwCalloc(1, sizeof(YFxSpawnWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(NULL, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "y_ene_dead effect proc", Y_StParts_UpdateEneDeadEffectProcTask, Y_StParts_DestroyEneDeadEffectProcTask, work);
    work->state = 0;
    vec = K_FldFrame_CtlGetPos(gFldUnitsEc[slot].resrc->collisCtlTask);
    work->position = vec;
    K_FldUnit_Destroy(&gFldUnitsEc[slot]);
    return task;
}

// FUN_004543C0
void Y_StParts_SetEneMode(char slot, u8 value)
{
    YUnitCtlWork *work;

    work = gFldUnitsEc[slot].thinkTask->workData;
    work->mode = value;
    work->chaseState = 0;
    work->wanderState = 0;
    work->engageState = 0;
}

#pragma push
#pragma auto_inline on
// Provisional name: 'Standable': a vertical ray at the position (y 400 -> -400) must hit at a height <= 50 (always true for the Reaper)
// FUN_00454400
u32 Y_StParts_IsStandablePos(YVec3f hit, char slot)
{
    YUnitCtlWork *work;
    RwLine probeRay;

    work = gFldUnitsEc[slot].thinkTask->workData;
    probeRay.end = hit;
    probeRay.start = probeRay.end;
    probeRay.start.y = 400.0f;
    probeRay.end.y = -400.0f;
    if (gFldUnitsEc[(s8)work->unitIndex].enemyKind == FLDENEMY_KIND_REAPER) {
        return 1;
    }
    /* Retail's inlined copy exits at 004549E8 on a miss and 004549F4 on a high hit. */
    if (K_FldFrame_Raycast(probeRay, &hit) == 1) {
        if (hit.y <= 50.0f) {
            return 1;
        }
    } else {
        return 0;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma auto_inline on
/* measured: Y_StParts_StepEneAroundTarget expands this body once (retail 0x00454f50 at 0x990). */
// FUN_00454520
u32 Y_StParts_IsWithinSpawnRadius(YVec3f input, char slot)
{
    YUnitCtlWork *work;
    YUnitRadius *radius;
    YUnitData *data;
    YVec3f delta;
    u32 inside;

    work = gFldUnitsEc[slot].thinkTask->workData;
    inside = 0;
    radius = &gUnitRadiusTable[gFldUnitsEc[(s8)work->unitIndex].enemyKind];
    data = gFldUnitsEc[(s8)work->unitIndex].placement;
    delta.x = data->position.x - input.x;
    delta.y = data->position.y - input.y;
    delta.z = data->position.z - input.z;
    if (RwV3dLength(&delta) < radius->radius) {
        inside = 1;
    }
    return inside;
}
#pragma pop

// FUN_00454620
u32 Y_StParts_MoveEneToSpawnRadiusEdgeTowardTarget(char enemyRow)
{
    YUnitCtlWork* work;
    YUnitRadius* radius;
    YUnitData* data;
    RwV3d target;
    RwV3d distance;
    f32 reach;
    f32 y;
    f32 z;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    radius = &gUnitRadiusTable[gFldUnitsEc[work->unitIndex].enemyKind];
    target.x =
        K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask).x -
        ((YUnitData*)gFldUnitsEc[work->unitIndex].placement)->position.x;
    target.y =
        K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask).y -
        ((YUnitData*)gFldUnitsEc[work->unitIndex].placement)->position.y;
    target.z =
        K_FldFrame_CtlGetPos(gFldUnitsPc[work->targetPc].resrc->collisCtlTask).z -
        ((YUnitData*)gFldUnitsEc[work->unitIndex].placement)->position.z;

    RwV3dNormalize(&target, &target);
    reach = radius->radius;
    y = target.y * reach;
    z = target.z * reach;
    /* A separate data assignment delays the X load past the row lookup (nd 26). */
    target.x = target.x * reach + (data = gFldUnitsEc[work->unitIndex].placement)->position.x;
    target.y = y + data->position.y;
    target.z = z + data->position.z;

    distance.x = target.x - K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).x;
    distance.y = target.y - K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).y;
    distance.z = target.z - K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).z;
    if (!(RwV3dLength(&distance) <= 150.0f)) {
        if (Y_StParts_IsStandablePos(target, work->unitIndex) == 1 &&
            K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, &target, radius->chaseSpeed) == 1) {
            return 1;
        }
    }
    return 0;
}
#undef fStack_20
#undef fStack_1c
#undef fStack_18
#undef fStack_10
#undef fStack_c
#undef fStack_8
#undef fStack_90
#undef fStack_8c
#undef fStack_88

#pragma push
// Provisional name: 'SpawnRadiusEdge': the point on the spawn-radius circle toward an explicit position (renamed from RoamEdge by the parent's vocabulary decision); ran 4 times in one scene
// FUN_00454A70
u32 Y_StParts_MoveEneToSpawnRadiusEdgeToward(char enemyRow, YVec3f targetPosition)
{
    YUnitCtlWork *work;
    YUnitRadius *radius;
    YUnitData *data;
    YVec3f move;
    s32 index;
    f32 reach;
    f32 y;
    f32 z;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    index = work->unitIndex;
    radius = &gUnitRadiusTable[gFldUnitsEc[index].enemyKind];
    data = gFldUnitsEc[index].placement;
    move.x = targetPosition.x - data->position.x;
    move.y = targetPosition.y - data->position.y;
    move.z = targetPosition.z - data->position.z;
    RwV3dNormalize(&move, &move);
    reach = radius->radius;
    y = move.y * reach;
    z = move.z * reach;
    /* As in Y_StParts_MoveEneToSpawnRadiusEdgeTowardTarget, a separate assignment delays the X load (nd 26). */
    move.x = move.x * reach + (data = gFldUnitsEc[work->unitIndex].placement)->position.x;
    move.y = y + data->position.y;
    move.z = z + data->position.z;
    if (Y_StParts_IsStandablePos(move, work->unitIndex) == 1) {
        K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, &move, radius->chaseSpeed);
        return 1;
    }
    return 0;
}

#pragma pop
#pragma opt_common_subs reset
#pragma opt_propagation reset
#pragma push
/* measured: Y_StParts_IsOpenPassagePos nd 42 -> 0 with opt_pulloutconstants off (the 800.0f constant is loaded after the first coordinate, not hoisted). */
#pragma opt_pulloutconstants off
/* True when a position inside a dungeon cell is on floor the cell's openings allow (a Shadow may walk there). For
 * an occupied cell, a position in the outer 150 units of the cell is allowed only through an open side
 * (connections bit 1 up, 4 down, 2 left, 8 right) in the middle 500 units; positions inside the cell are allowed. */
// FUN_00454D00
u32 Y_StParts_IsOpenPassagePos(RwV3d position)
{
    s8 cellColumn;
    s8 cellRow;
    f32 xInCell;
    f32 zInCell;

    cellColumn = smapWorldToColumn(position);
    cellRow = smapWorldToRow(position);
    xInCell = ((position.x + 0.0f) - (f32)cellColumn * 800.0f) + 400.0f;
    zInCell = ((position.z + 0.0f) - (f32)cellRow * 800.0f) + 400.0f;
    if (K_Field_Get()->dungeonCells[cellRow][cellColumn].occupied != 1) {
        return 0;
    }
    if (zInCell < 150.0f) {
        if (xInCell >= 150.0f && xInCell <= 650.0f) {
            return (K_Field_Get()->dungeonCells[cellRow][cellColumn].connections & DUNGEON_CELL_OPEN_UP) != 0;
        }
    } else if (zInCell > 650.0f) {
        if (xInCell >= 150.0f && xInCell <= 650.0f) {
            return (K_Field_Get()->dungeonCells[cellRow][cellColumn].connections & DUNGEON_CELL_OPEN_DOWN) != 0;
        }
    } else {
        if (xInCell < 150.0f) {
            return (K_Field_Get()->dungeonCells[cellRow][cellColumn].connections & DUNGEON_CELL_OPEN_LEFT) != 0;
        }
        if (xInCell > 650.0f) {
            return (K_Field_Get()->dungeonCells[cellRow][cellColumn].connections & DUNGEON_CELL_OPEN_RIGHT) != 0;
        }
    }
    return 1;
}


#pragma pop

/* Chase step of the unit AI (state 24 of the unit task): picks a point beside the target and arms the walk there.
 * Retail expands Y_StParts_IsStandablePos twice and Y_StParts_IsWithinSpawnRadius once (scoped auto_inline at their definitions) and keeps the cross-product
 * components in FPRs (`scale *= 400.0f` keeps the product in the cross value's register). */
/* Make a Shadow circle sideways around its target (strafing step). Clears the move queue, with RpRandom() % 100
 * picks heading away from or toward the target PC, takes a probe point 400 units to that side (and one
 * perpendicular to it, cross product with the up axis). */
// Provisional name: 'StepAroundTarget': random (RpRandom % 100) sideways / away probe 400 units from the target with a cross product, rule read from code
// FUN_00454F50
void Y_StParts_StepEneAroundTarget(char enemyRow, char targetSlot)
{
    YUnitCtlWork *work;
    YUnitRadius *radius;
    RwV3d heading;
    RwV3d up;
    RwV3d probe;
    f32 scaleX;
    f32 scaleY;
    f32 scaleZ;
    s16 randomRoll;
    s32 standable;

    work = gFldUnitsEc[enemyRow].thinkTask->workData;
    up = sUnitUpAxis;
    radius = &gUnitRadiusTable[gFldUnitsEc[work->unitIndex].enemyKind];
    K_FldFrame_ClearMovePoints(gFldUnitsEc[work->unitIndex].moverTask);
    randomRoll = RpRandom() % 100;
    if (randomRoll < 0x32) {
        heading.x = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).x -
                K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).x;
        heading.y = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).y -
                K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).y;
        heading.z = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).z -
                K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).z;
    } else {
        heading.x = K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).x -
                K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).x;
        heading.y = K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).y -
                K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).y;
        heading.z = K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).z -
                K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).z;
    }
    if (RwV3dNormalize(&heading, &heading) < 300.0f) {
        heading.x = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).x -
                K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).x;
        heading.y = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).y -
                K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).y;
        heading.z = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).z -
                K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).z;
        RwV3dNormalize(&heading, &heading);
        scaleX = 400.0f * heading.x;
        scaleY = 400.0f * heading.y;
        scaleZ = 400.0f * heading.z;
        probe.x = scaleX + K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).x;
        probe.y = scaleY + K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).y;
        probe.z = scaleZ + K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).z;
        standable = Y_StParts_IsStandablePos(probe, work->unitIndex);
        if (standable == 0) {
            probe = K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask);
        }
        if (randomRoll < 0x32) {
            heading.x = probe.x - K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).x;
            heading.y = probe.y - K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).y;
            heading.z = probe.z - K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).z;
        } else {
            heading.x = K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).x - probe.x;
            heading.y = K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).y - probe.y;
            heading.z = K_FldFrame_CtlGetPos(gFldUnitsPc[targetSlot].resrc->collisCtlTask).z - probe.z;
        }
        RwV3dNormalize(&heading, &heading);
        scaleX = heading.y * up.z - heading.z * up.y;
        scaleY = heading.z * up.x - heading.x * up.z;
        scaleZ = heading.x * up.y - heading.y * up.x;
        scaleX *= 400.0f;
        scaleY *= 400.0f;
        scaleZ *= 400.0f;
        probe.x = probe.x + scaleX;
        probe.y = probe.y + scaleY;
        probe.z = probe.z + scaleZ;
    } else {
        scaleX = heading.y * up.z - heading.z * up.y;
        scaleY = heading.z * up.x - heading.x * up.z;
        scaleZ = heading.x * up.y - heading.y * up.x;
        scaleX *= 400.0f;
        scaleY *= 400.0f;
        scaleZ *= 400.0f;
        probe.x = scaleX + K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).x;
        probe.y = scaleY + K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).y;
        probe.z = scaleZ + K_FldFrame_CtlGetPos(gFldUnitsEc[work->unitIndex].resrc->collisCtlTask).z;
    }
    K_FldFrame_SetMoveTurnMode(gFldUnitsEc[work->unitIndex].moverTask, 0);
    if (Y_StParts_IsWithinSpawnRadius(probe, work->unitIndex) == 0) {
        if (Y_StParts_MoveEneToSpawnRadiusEdgeToward(work->unitIndex, probe) == 1) {
            work->chaseState = 0x19;
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, HSND_BSE_ENEMY_SIDESTEP_START);
        }
    } else {
        standable = Y_StParts_IsStandablePos(probe, work->unitIndex);
        if (standable == 1) {
            K_FldFrame_AddMovePoint(gFldUnitsEc[work->unitIndex].moverTask, &probe, radius->chaseSpeed);
            work->chaseState = 0x19;
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, HSND_BSE_ENEMY_SIDESTEP_START);
        }
    }
}

#pragma push
/* measured: Y_StParts_SaveThinkStates nd 243 -> 0 with opt_loop_invariants and opt_lifetimes on (typed rows, signed work bytes) */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Save the think state of the followers and Shadows into their FldUnit saved-state records. For follower slots
 * 1..3 copies paused / mode / (mode == 5) into FldUnitSavedState, for the 0x18 enemy rows targetPc, the start cell
 * packed as startX + startY * 16, mode. */
// FUN_00455B50
void Y_StParts_SaveThinkStates(void)
{
    s32 i;
    YUnitWork *work;
    YUnitCtlWork *ctl;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            work = gFldUnitsPc[i].thinkTask->workData;
            gFldUnitsPc[i].savedState.paused = 0;
            if ((s8)work->paused == 1) {
                gFldUnitsPc[i].savedState.paused = 1;
            }
            gFldUnitsPc[i].savedState.mode = work->mode;
            gFldUnitsPc[i].savedState.wasPcMode5 = 0;
            if (work->mode == 5) {
                gFldUnitsPc[i].savedState.wasPcMode5 = 1;
            }
        }
    }
    for (i = 0; i < 0x18; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1) {
            ctl = gFldUnitsEc[i].thinkTask->workData;
            gFldUnitsEc[i].savedState.targetPc = ctl->targetPc;
            gFldUnitsEc[i].savedState.packedSpawnParams = ctl->startX + ctl->startY * 0x10;
            gFldUnitsEc[i].savedState.mode = ctl->mode;
            gFldUnitsEc[i].savedState.wasPcMode5 = 0;
            gFldUnitsEc[i].savedState.paused = 0;
            if ((s8)ctl->paused == 1) {
                gFldUnitsEc[i].savedState.paused = 1;
            }
        }
    }
}
#pragma pop
#pragma opt_loop_invariants reset

#pragma push
/* measured: Y_StParts_ClearSavedThinkStates nd 145 -> 0 with opt_loop_invariants and opt_lifetimes on (typed rows through Y_UnitRow_IsActive); either one alone is nd 80 */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on

// FUN_00455CF0
void Y_StParts_ClearSavedThinkStates(void)
{
    s32 i;

    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
            gFldUnitsPc[i].savedState.mode = 0;
            gFldUnitsPc[i].savedState.paused = 0;
        }
    }
    for (i = 0; i < 0x18; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsEc[i]) == 1) {
            gFldUnitsEc[i].savedState.targetPc = 0;
            gFldUnitsEc[i].savedState.packedSpawnParams = 0;
            gFldUnitsEc[i].savedState.mode = 0;
            gFldUnitsEc[i].savedState.wasPcMode5 = 0;
            gFldUnitsEc[i].savedState.paused = 0;
        }
    }
}

#pragma pop
#pragma opt_lifetimes reset
#pragma opt_propagation reset
#pragma push
#pragma opt_loop_invariants on
// FUN_00455E00
void* Y_StParts_UpdateSmapSymbolDirpTask(KwlnTask* task)
{
    /* measured: Y_StParts_UpdateSmapSymbolDirpTask nd 380 -> 0 with opt_loop_invariants (hoists the rwGlobals.device base out of the vertex loop). */
    YIconWork *work;
    f32 recipZ;
    s32 i;

    work = task->workData;
    if (work->visible == 0) {
        return KWLNTASK_CONTINUE;
    }
    switch (work->state) {
    case 0:
        work->state = 1;
    case 1:
        work->resource = (ResrcModelChar *)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
        work->state = 2;
    case 2:
        RwRenderStateSet(6, 1);
        RwRenderStateSet(7, 2);
        RwRenderStateSet(8, 1);
        RwRenderStateSet(10, 5);
        RwRenderStateSet(11, 6);
        RwRenderStateSet(9, 2);
        RwRenderStateSet(12, 1);
        RwRenderStateSet(1, gSmapBackdropTexture->raster);
        RwRenderStateSet(2, 3);
        recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
        for (i = 0; i < 4; i++) {
            work->vertex[i].u.els.scrVertex.z = RwIm2DGetNearScreenZ() - work->depth;
            work->vertex[i].u.els.recipZ = recipZ;
            work->vertex[i].u.els.color.r = 255.0f;
            work->vertex[i].u.els.color.g = 255.0f;
            work->vertex[i].u.els.color.b = 255.0f;
            work->vertex[i].u.els.color.a = 255.0f;
        }
        work->vertex[0].u.els.u = 0.0f;
        work->vertex[0].u.els.v = 0.0f;
        work->vertex[1].u.els.u = work->scaleX;
        work->vertex[1].u.els.v = 0.0f;
        work->vertex[2].u.els.u = 0.0f;
        work->vertex[2].u.els.v = work->scaleY;
        work->vertex[3].u.els.u = work->scaleX;
        work->vertex[3].u.els.v = work->scaleY;
        Y_StParts_UpdateIconVertices(task, KDraw_MatrixYawDeg(mdlGetMatrix(work->resource->mdl)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work->vertex, 4);
        break;
    case 3:
        break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_00456050
void Y_StParts_DestroySmapSymbolDirpTask(KwlnTask *task)
{
    YIconWork *work;

    work = task->workData;
    if (work->handle != NULL) {
        H_Cdvd_Destroy(work->handle);
        work->handle = NULL;
    }
    if (work->texture != NULL) {
        RwTextureDestroy(work->texture);
        work->texture = NULL;
    }
    RwFree(task->workData);
}

// FUN_004560D0
KwlnTask *Y_StParts_CreateSmapSymbolDirpTask(KwlnTask *parent, f32 x, f32 y, u32 handle, u32 texture, f32 depth)
{
    // MWCC b210 floor: the mixed-ABI prologue preserves $f14 before $a1/$a2; retail preserves
    // $a1, then $a2, then $f14. The remaining body is instruction-identical after relocations.
    YIconWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YIconWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreate(parent, "smap_symbol_dirp", KWLN_PRIO_3D_ON_2D_DRAW_END_MINUS_10, Y_StParts_UpdateSmapSymbolDirpTask, Y_StParts_DestroySmapSymbolDirpTask, work);
        work->state = 0;
        work->x = x;
        work->y = y;
        work->unused0118 = handle;
        work->unused011c = texture;
        work->rotation = 0;
        work->visible = 0;
        work->depth = depth;
        work->scaleX = 0.8125f;
        work->scaleY = 0.8125f;
    }
    return task;
}

// FUN_004561D0
void Y_StParts_SetIconPosition(KwlnTask *task, f32 x, f32 y)
{
    YIconWork *work;

    work = task->workData;
    work->x = x;
    work->y = y;
}

#pragma push
#pragma opt_loop_invariants on
/* Rotate the mini map cursor icon's quad to the hero's heading. Rotates the four corners (+-13, +-13) of the icon
 * quad about the up axis by angle +- 180 + work->rotation and writes x + dx, y + dz into the Im2D vertices; sole
 * caller Y_StParts_UpdateSmapSymbolDirpTask with the hero model's heading. */
// FUN_004561F0
void Y_StParts_UpdateIconVertices(KwlnTask *task, float angle)
{
    YIconWork *work = task->workData;
    RwV3d axis = {0.0f, 1.0f, 0.0f};
    RwV3d source[4];
    RwV3d output[4];
    f32 corners[4][2] = {{-13.0f, -13.0f}, {13.0f, -13.0f}, {-13.0f, 13.0f}, {13.0f, 13.0f}};
    RwMatrix* matrix;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        source[i].x = corners[i][0];
        source[i].z = corners[i][1];
        source[i].y = 0.0f;
    }
    matrix = RwMatrixCreate();
    if (!(angle < 0.0f)) {
        angle = angle - 180.0f;
    } else {
        angle = angle + 180.0f;
    }
    RwMatrixRotate(matrix, &axis, angle + work->rotation, rwCOMBINEPOSTCONCAT);
    for (j = 0; j < 4; j++) {
        RwV3dTransformPoint(&output[j], &source[j], matrix);
        work->vertex[j].u.els.scrVertex.x = work->x + output[j].x;
        work->vertex[j].u.els.scrVertex.y = work->y + output[j].z;
    }
    RwMatrixDestroy(matrix);
}

#pragma pop
// FUN_004563B0
void Y_StParts_SetIconRotation(KwlnTask *task, f32 rotation)
{
    ((YIconWork *)task->workData)->rotation = rotation;
}

// Provisional name: what the stored byte is for (the caller passes the selected floor entry) since no reader exists in the tree
// FUN_004563C0
void Y_StParts_SetIconUnused012c(KwlnTask *task, s8 selected)
{
    ((YIconWork *)task->workData)->unused012c = selected;
}

// Provisional name: what the stored vector is for (the caller passes the map scroll) since no reader exists in the tree
// FUN_004563D0
void Y_StParts_SetIconUnused0130(KwlnTask *task, RwV2d value)
{
    ((YIconWork *)task->workData)->unused0130 = value;
}

// FUN_00456400
void Y_StParts_SetIconVisible(KwlnTask *task, u8 value)
{
    ((YIconWork *)task->workData)->visible = value;
}

// FUN_00456410
void Y_StParts_RequestReportEndGather(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->scriptProcIndex = Y_REPORT_PROC_END_GATHER;
    work->scriptRequested = 1;
    work->reportState = 0;
}

// FUN_00456450
void Y_StParts_RequestReportFindStair(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->scriptProcIndex = Y_REPORT_PROC_FIND_STAIR;
    work->scriptRequested = 1;
    work->reportState = 0;
}

// FUN_00456490
void Y_StParts_RequestReportFindEscape(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->scriptProcIndex = Y_REPORT_PROC_FIND_ESCAPE;
    work->scriptRequested = 1;
    work->reportState = 0;
}

// FUN_004564E0
void Y_StParts_RequestReportTired(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->scriptProcIndex = Y_REPORT_PROC_TIRED;
    work->scriptRequested = 1;
    work->reportState = 0;
}

// FUN_00456530
void Y_StParts_RequestReportFindDeath(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->scriptProcIndex = Y_REPORT_PROC_FIND_DEATH;
    work->scriptRequested = 1;
    work->reportState = 0;
}

// FUN_00456580
void Y_StParts_RequestReportStartBattle(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->scriptProcIndex = Y_REPORT_PROC_START_BATTLE;
    work->scriptRequested = 1;
    work->reportState = 0;
}

// FUN_004565D0
void Y_StParts_RequestReportCatchCold(slot)
char slot;
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->scriptProcIndex = Y_REPORT_PROC_CATCH_COLD;
    work->scriptRequested = 1;
    work->reportState = 0;
}

// FUN_00456620
void Y_StParts_RequestReportOpenBox(char slot)
{
    YUnitWork *work;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->scriptProcIndex = Y_REPORT_PROC_OPEN_BOX;
    work->scriptRequested = 1;
    work->reportState = 0;
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* A follower casts a cure skill on itself after being ailing for about a second. */
// FUN_00456670
void Y_StParts_FollowerCureSelf(KwlnTask *unused, char slot)
{
    YUnitWork *work;
    s32 i;
    s32 sound;
    s32 flags;
    s32 skill;
    u16 affinity;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->cureWaitFrames++;
    if (work->cureWaitFrames < 0x32) {
        work->unused123c = K_FldFrame_CtlGetPos(gFldUnitsPc[slot].resrc->collisCtlTask);
        return;
    }
    work->cureWaitFrames = 0;
    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && i != slot && slot == Y_StParts_GetFollowerAidTarget(i) && Y_StParts_GetFollowerAidKind(i) == Y_AID_CURE_MEMBER) {
            return;
        }
    }
    if (Y_Misc_ChooseFollowerCureSkill(slot, slot) == -1) {
        return;
    }
    {
        RwV3d effectPos = K_FldFrame_CtlGetPos(gFldUnitsPc[slot].resrc->collisCtlTask);

        flags = -1;
        sound = -1;
        if (K_FldEvent_IsUnitWithinDistOfHero(&gFldUnitsPc[slot], 2400.0f) == 1) {
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, 1);
        } else {
            sound = 3;
            flags = 1;
        }
        K_FldFrame_QueueEplSound(K_Field_Get()->effectSoundTask, FLDBATTLEEFFECT_F_KAIFKU, &effectPos, sound, flags);
        skill = Y_Misc_ChooseFollowerCureSkill(slot, slot);
        if (skill == SKILL_POSUMUDI) {
            datApplyPcSkill(gFldUnitsPc[slot].charId, gFldUnitsPc[slot].charId, SKILL_POSUMUDI, 0);
        } else if (skill == SKILL_AMRITA) {
            datApplyPcSkill(gFldUnitsPc[slot].charId, gFldUnitsPc[slot].charId, SKILL_AMRITA, 0);
        }
        affinity = datGetPcSkillCostType(gFldUnitsPc[slot].charId, skill);
        if (affinity == 1) {
            datSetHp(gFldUnitsPc[slot].charId, datGetHp(gFldUnitsPc[slot].charId) - datGetPcSkillCost(gFldUnitsPc[slot].charId, skill));
        } else if (affinity == 2) {
            datSetSp(gFldUnitsPc[slot].charId, datGetSp(gFldUnitsPc[slot].charId) - datGetPcSkillCost(gFldUnitsPc[slot].charId, skill));
        }
        Y_StParts_StartFollowerAid(slot, Y_AID_CURE_SELF, slot);
    }
}
#pragma pop

/* measured: Y_StParts_FollowerCureMember nd 28 -> 0 with opt_loop_invariants on (the party unit-row loop) */
#pragma push
#pragma opt_loop_invariants on
/* A follower casts a cure skill on another party member. */
// FUN_00456A90
void Y_StParts_FollowerCureMember(void *unused, char slot, char target)
{
    YUnitWork *work;
    s32 i;
    s32 sound;
    s32 flags;
    u16 skill;
    u16 affinity;

    work = gFldUnitsPc[slot].thinkTask->workData;
    work->cureWaitFrames++;
    if (work->cureWaitFrames < 0x32) {
        work->unused123c = K_FldFrame_CtlGetPos(gFldUnitsPc[slot].resrc->collisCtlTask);
        work->unused1248 = K_FldFrame_CtlGetPos(gFldUnitsPc[target].resrc->collisCtlTask);
        return;
    }
    work->cureWaitFrames = 0;
    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && i != slot && target == Y_StParts_GetFollowerAidTarget(i) && Y_StParts_GetFollowerAidKind(i) == Y_AID_CURE_MEMBER) {
            return;
        }
    }
    if (Y_Misc_ChooseFollowerCureSkill(slot, target) == -1) {
        return;
    }
    {
        RwV3d effectPos = K_FldFrame_CtlGetPos(gFldUnitsPc[target].resrc->collisCtlTask);

        flags = -1;
        sound = -1;
        if (K_FldEvent_IsUnitWithinDistOfHero(&gFldUnitsPc[target], 2400.0f) == 1) {
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, 1);
        } else {
            sound = 3;
            flags = 1;
        }
        K_FldFrame_QueueEplSound(K_Field_Get()->effectSoundTask, FLDBATTLEEFFECT_F_KAIFKU, &effectPos, sound, flags);
        skill = Y_Misc_ChooseFollowerCureSkill(slot, target);
        datApplyPcSkill(gFldUnitsPc[slot].charId, gFldUnitsPc[target].charId, skill, 0);
        affinity = datGetPcSkillCostType(gFldUnitsPc[slot].charId, skill);
        if (affinity == 1) {
            datSetHp(gFldUnitsPc[slot].charId, datGetHp(gFldUnitsPc[slot].charId) - datGetPcSkillCost(gFldUnitsPc[slot].charId, skill));
        } else if (affinity == 2) {
            datSetSp(gFldUnitsPc[slot].charId, datGetSp(gFldUnitsPc[slot].charId) - datGetPcSkillCost(gFldUnitsPc[slot].charId, skill));
        }
        Y_StParts_StartFollowerAid(slot, Y_AID_CURE_MEMBER, target);
    }
}

#pragma pop
/* measured: Y_StParts_FollowerReviveMember nd 18 -> 0 with opt_loop_invariants on (the party unit-row loop) */
#pragma push
#pragma opt_loop_invariants on
/* A follower revives a defeated member with Recarm / Samarecarm. Skips when another follower is already reviving
 * this target (aid kind 4), plays the revive effect at the target's chest helper, updates the party panel,
 * datApplyPcSkill(caster, target, Y_Misc_ChooseFollowerReviveSkill skill) and pays its cost. */
// FUN_00456EA0
void Y_StParts_FollowerReviveMember(void *unused, char slot, char target)
{
    YUnitWork *work;
    s32 i;
    s32 sound;
    s32 flags;
    u16 skill;
    u16 affinity;

    work = gFldUnitsPc[slot].thinkTask->workData;
    for (i = 1; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1 && i != slot && target == Y_StParts_GetFollowerAidTarget(i) && Y_StParts_GetFollowerAidKind(i) == Y_AID_REVIVE) {
            return;
        }
    }
    if (Y_Misc_ChooseFollowerReviveSkill(slot, target) == -1) {
        return;
    }
    {
        RwV3d position = K_FldFrame_CtlGetPos(gFldUnitsPc[target].resrc->collisCtlTask);
        RwV3d bounds;
        RwV3d centre;

        flags = -1;
        sound = -1;
        mdlGetHelperPosition(gFldUnitsPc[target].resrc->mdl, 2, &bounds);
        centre.x = bounds.x + position.x;
        centre.y = bounds.y + position.y;
        centre.z = bounds.z + position.z;
        centre.x = centre.x / 2.0f;
        centre.y = centre.y / 2.0f;
        centre.z = centre.z / 2.0f;
        if (K_FldEvent_IsUnitWithinDistOfHero(&gFldUnitsPc[target], 2400.0f) == 1) {
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 8, HSND_BSE_GROUP_FIELD_AND_CAMP, HSND_BSE_FOLLOWER_REVIVE);
        } else {
            sound = 3;
            flags = 2;
        }
        centre.y -= 80.0f;
        K_FldFrame_QueueEplSound(K_Field_Get()->effectSoundTask, FLDBATTLEEFFECT_F_SAISEI, &centre, sound, flags);
        if (K_Field_Get()->partyPanelTask != NULL) {
            h_permixefcSetPartyPanelMode(K_Field_Get()->partyPanelTask, gFldUnitsPc[target].charId, PARTY_PANEL_NORMAL);
        }
        skill = Y_Misc_ChooseFollowerReviveSkill(slot, work->targetSlot);
        datApplyPcSkill(gFldUnitsPc[slot].charId, gFldUnitsPc[target].charId, skill, 0);
        if (datUnitIsGenusDefeated(gFldUnitsPc[target].genusBase) == 0) {
            mdlAnimSet(gFldUnitsPc[target].mdl, 0, (s16)K_Support_GetIdleAnimId(gFldUnitsPc[target].charId), 0, 1);
        }
        affinity = datGetPcSkillCostType(gFldUnitsPc[slot].charId, skill);
        if (affinity == 1) {
            datSetHp(gFldUnitsPc[slot].charId, datGetHp(gFldUnitsPc[slot].charId) - datGetPcSkillCost(gFldUnitsPc[slot].charId, skill));
        } else if (affinity == 2) {
            datSetSp(gFldUnitsPc[slot].charId, datGetSp(gFldUnitsPc[slot].charId) - datGetPcSkillCost(gFldUnitsPc[slot].charId, skill));
        }
        Y_StParts_StartFollowerAid(slot, Y_AID_REVIVE, target);
    }
}

#pragma pop
// FUN_00457340
void Y_StParts_StartFollowerAid(char followerSlot, u8 aidKind, char targetSlot)
{
    YUnitWork *work;

    work = gFldUnitsPc[followerSlot].thinkTask->workData;
    work->aidActive = 1;
    work->aidStep = 0;
    work->aidKind = aidKind;
    work->targetSlot = targetSlot;
}

// FUN_00457390
char Y_StParts_GetFollowerAidKind(char followerSlot)
{
    return ((YUnitWork *)gFldUnitsPc[followerSlot].thinkTask->workData)->aidKind;
}

// FUN_004573D0
char Y_StParts_GetFollowerAidTarget(char followerSlot)
{
    return ((YUnitWork *)gFldUnitsPc[followerSlot].thinkTask->workData)->targetSlot;
}

// FUN_00457410
FldUnit* Y_StParts_FindFreeKyotoNpcRow(void)
{
    FldUnit* freeRow;
    s32 index;
    FldUnit* rowTable;
    FldUnit* row;

    freeRow = NULL;
    index = 0;
    rowTable = gFldUnitRows86e6a0;
    while (index < FLDUNIT_PC_MAX) {
        row = &rowTable[index];
        if (row->genusBase == NULL) {
            freeRow = row;
            break;
        }
        index++;
    }
    return freeRow;
}

/* Finish creating one Kyoto NPC row (resource, position, mover) once its model has streamed in; returns 1 when
 * ready. */
// FUN_00457470
u32 Y_StParts_SetupKyotoNpcRow(int slot)
{
    FldUnit *row;
    YVec3f axis = {0.0f, 1.0f, 0.0f};
    ResrcModelChar *character;
    u16 resId;
    s32 loaded;

    row = &gFldUnitRows86e6a0[slot];
    if (row->genusBase == NULL) {
        return 1;
    }
    if (row->resrc != NULL) {
        return 1;
    }
    loaded = mdlStreamRead(row->mdl);
    if (loaded == 0) {
        return 0;
    }
    resId = MT_Scene_CreateResModelChar((slot + 10U) & 0xffff, 0, row->mdl);
    row->resrc = (ResrcModelChar *)MT_Scene_GetRes(resId);
    mdlAnimSet(row->mdl, 0, 0, 0x10, 1);
    character = row->resrc;
    K_FldFrame_CtlRotate(character->collisCtlTask, &axis, ((YUnitData *)row->placement)->facing);
    K_FldFrame_CtlSetPosition(row->resrc->collisCtlTask, &((YUnitData *)row->placement)->position);
    SceneDraw_SetResVisibleChecked(row->resrc->base.resTypeId, 1);
    K_FldFrame_CtlSetFlags(row->resrc->collisCtlTask, COLLISCTL_FLAG_GROUNDSNAP);
    row->moverTask = K_FldFrame_CreateCollisMoverTask(NULL, row->resrc);
    return 1;
}

#pragma opt_dead_assignments reset
#pragma push
#pragma opt_lifetimes on
// FUN_004575E0
void* Y_StParts_UpdateKyotoNpcModeReadProcTask(KwlnTask* task)
{
    // measured: opt_lifetimes on nd 40 -> 0.

    YPartyLoadWork *work;
    FldUnit *row;
    Resrc *resource;
    Model* model;
    DatUnitPc* pcData;
    s32 flags;
    s32 ready;

    work = ((KwlnTask *)task)->workData;
    switch (work->state) {
    case 0:
        work->state = 1;
        break;
    case 1:
        resource = MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_15));
        row = Y_StParts_FindFreeKyotoNpcRow();
        if (row != NULL) {
            pcData = datUnitCreatePc(PC_YUKARI);
            row->genusBase = &pcData->base;
            model = mdlCreateAndResolvePath(MODEL_TYPE_FLDCHAR, MDL_FLDCHAR_PACKID(2, 1), 0);
            mdlFileAttachBtlCharWeapons(model);
            row->mdl = model;
            row->charId = 2;
            flags = datPersonaGetLevelByPcId(PC_YUKARI);
            row->aiLevel = flags & 0xff;
            row->placement = resource;
        }
        work->state = 2;
    case Y_KYOTO_LOAD_SETUP_YUKARI:
        ready = Y_StParts_SetupKyotoNpcRow(0);
        if (ready == 1) {
            gFldUnitRows86e6a0[0].thinkTask = Y_StParts_CreateKyotoNpcThinkProcTask(NULL, 0, 0);
            work->state = 3;
        }
        break;
    case Y_KYOTO_LOAD_CREATE_MITSURU:
        resource = MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_17));
        row = Y_StParts_FindFreeKyotoNpcRow();
        if (row != NULL) {
            pcData = datUnitCreatePc(PC_MITSURU);
            row->genusBase = &pcData->base;
            model = mdlCreateAndResolvePath(MODEL_TYPE_FLDCHAR, MDL_FLDCHAR_PACKID(4, 0), 0);
            mdlFileAttachBtlCharWeapons(model);
            row->mdl = model;
            row->charId = 4;
            flags = datPersonaGetLevelByPcId(PC_MITSURU);
            row->aiLevel = flags & 0xff;
            row->placement = resource;
        }
        work->state = 4;
    case Y_KYOTO_LOAD_SETUP_MITSURU:
        ready = Y_StParts_SetupKyotoNpcRow(1);
        if (ready == 1) {
            gFldUnitRows86e6a0[1].thinkTask = Y_StParts_CreateKyotoNpcThinkProcTask(NULL, 1, 2);
            work->state = 5;
        }
        break;
    case Y_KYOTO_LOAD_CREATE_FUUKA:
        resource = MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_16));
        row = Y_StParts_FindFreeKyotoNpcRow();
        if (row != NULL) {
            pcData = datUnitCreatePc(PC_FUUKA);
            row->genusBase = &pcData->base;
            model = mdlCreateAndResolvePath(MODEL_TYPE_FLDCHAR, MDL_FLDCHAR_PACKID(6, 0), 0);
            mdlFileAttachBtlCharWeapons(model);
            row->mdl = model;
            row->charId = 6;
            flags = datPersonaGetLevelByPcId(PC_FUUKA);
            row->aiLevel = flags & 0xff;
            row->placement = resource;
        }
        work->state = 6;
    case Y_KYOTO_LOAD_SETUP_FUUKA:
        ready = Y_StParts_SetupKyotoNpcRow(2);
        if (ready == 1) {
            gFldUnitRows86e6a0[2].thinkTask = Y_StParts_CreateKyotoNpcThinkProcTask(NULL, 2, 1);
            work->state = 7;
        }
        break;
    case Y_KYOTO_LOAD_CREATE_AIGIS:
        resource = MT_Scene_GetRes(RESRC_MAKE_TYPEID(1, RESRC_TYPE_17));
        row = Y_StParts_FindFreeKyotoNpcRow();
        if (row != NULL) {
            pcData = datUnitCreatePc(PC_AIGIS);
            row->genusBase = &pcData->base;
            model = mdlCreateAndResolvePath(MODEL_TYPE_FLDCHAR, MDL_FLDCHAR_PACKID(3, 0), 0);
            mdlFileAttachBtlCharWeapons(model);
            row->mdl = model;
            row->charId = 3;
            flags = datPersonaGetLevelByPcId(PC_AIGIS);
            row->aiLevel = flags & 0xff;
            row->placement = resource;
        }
        work->state = 8;
        break;
    case Y_KYOTO_LOAD_SETUP_AIGIS:
        ready = Y_StParts_SetupKyotoNpcRow(3);
        if (ready == 1) {
            gFldUnitRows86e6a0[3].thinkTask = Y_StParts_CreateKyotoNpcThinkProcTask(NULL, 3, 2);
            work->state = 9;
        }
        break;
    case Y_KYOTO_LOAD_STOP:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_00457980
void Y_StParts_DestroyKyotoNpcModeReadProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_004579B0
KwlnTask *Y_StParts_CreateKyotoNpcModeReadProcTask(KwlnTask *parent)
{
    u8 *work;
    KwlnTask *task;

    work = RwCalloc(1, 1, rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        task = NULL;
    } else {
        task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "Kyoto_NpcModeRead proc", Y_StParts_UpdateKyotoNpcModeReadProcTask,
                                              Y_StParts_DestroyKyotoNpcModeReadProcTask, work);
        *work = 0;
    }
    return task;
}

/* Kyoto hot spring patrol. Phase 0 follows the waypoint and round script states. On a possible sighting,
 * phases 2-7 turn to inspect the last position and restore the path; waiting peers keep watch in phase 8.
 * Phase 1 waits for the cue or round script. A paused task skips all of these checks. */
// FUN_00457A40
void *Y_StParts_UpdateKyotoNpcThinkProcTask(KwlnTask *task)
{
    YUnitFxWork *work;
    FldUnit *row;
    const YUnitFxConfig *config;
    RwV3d point;
    s32 i;

    work = task->workData;
    row = &gFldUnitRows86e6a0[work->slot];
    config = &sUnitFxConfigs[work->slot];
    if (work->paused == 1) {
        return NULL;
    }
    if (work->phase == 1) {
    kwlnTaskExists(work->waitTask);
    return NULL;
    }     else if (work->phase == Y_KYOTO_NPC_PHASE_TURN_TO_ANCHOR) {
    if (Y_StParts_CheckKyotoNpcNotice(task, work->slot, 0) == 1) {
        return NULL;
    }
    if (kwlnTaskExists(work->waitTask) == 0) {
        work->waitTask = NULL;
        K_FldFrame_AddTurnPoint(row->moverTask, &work->anchor, config->turnFrames);
        work->phase = 3;
        if (work->waitTask != NULL) {
            work->waitTask = NULL;
        }
        work->waitTask = Y_StParts_CreateWaitTask(task, config->turnFrames, 0);
    }
    return NULL;
    }     else if (work->phase == Y_KYOTO_NPC_PHASE_WAIT_TURN) {
    if (Y_StParts_CheckKyotoNpcNotice(task, work->slot, 0) == 1) {
        return NULL;
    }
    if (kwlnTaskExists(work->waitTask) == 0) {
        work->waitTask = NULL;
        work->phase = 4;
        if (work->waitTask != NULL) {
            work->waitTask = NULL;
        }
        work->waitTask = Y_StParts_CreateWaitTask(task, config->beatFrames, 0);
    }
    return NULL;
    }     else if (work->phase == Y_KYOTO_NPC_PHASE_SHOW_ICON) {
    if (Y_StParts_CheckKyotoNpcNotice(task, work->slot, 0) == 1) {
        return NULL;
    }
    if (kwlnTaskExists(work->waitTask) == 0) {
        work->waitTask = NULL;
        MT_Scene_SetModelIconById(row->resrc->base.resTypeId, 2);
        work->phase = 5;
        if (work->waitTask != NULL) {
            work->waitTask = NULL;
        }
        work->waitTask = Y_StParts_CreateWaitTask(task, config->beatFrames, 0);
    }
    return NULL;
    }     else if (work->phase == Y_KYOTO_NPC_PHASE_WAIT_ICON_BEAT) {
    if (Y_StParts_CheckKyotoNpcNotice(task, work->slot, 0) == 1) {
        return NULL;
    }
    if (kwlnTaskExists(work->waitTask) == 0) {
        work->waitTask = NULL;
        work->phase = 6;
        if (work->waitTask != NULL) {
            work->waitTask = NULL;
        }
        work->waitTask = Y_StParts_CreateWaitTask(task, config->postIconWaitFrames, 0);
    }
    return NULL;
    }     else if (work->phase == Y_KYOTO_NPC_PHASE_TURN_BACK) {
    if (Y_StParts_CheckKyotoNpcNotice(task, work->slot, 0) == 1) {
        return NULL;
    }
    if (kwlnTaskExists(work->waitTask) == 0) {
        if (work->slot == 1) {
            point = ((YUnitData *)MT_Scene_GetRes(RESRC_MAKE_TYPEID(2, RESRC_TYPE_17)))->position;
            K_FldFrame_AddTurnPoint(row->moverTask, &point, config->turnFrames);
        } else if (work->slot == Y_KYOTO_SLOT_AIGIS) {
            point = ((YUnitData *)MT_Scene_GetRes(RESRC_MAKE_TYPEID(3, RESRC_TYPE_17)))->position;
            K_FldFrame_AddTurnPoint(row->moverTask, &point, config->turnFrames);
        } else {
            K_FldFrame_AddTurnPoint(row->moverTask, &work->step[0].position, config->turnFrames);
        }
        work->phase = 7;
        if (work->waitTask != NULL) {
            work->waitTask = NULL;
        }
        work->waitTask = Y_StParts_CreateWaitTask(task, config->turnFrames, 0);
    }
    return NULL;
    }     else if (work->phase == Y_KYOTO_NPC_PHASE_RESTORE_PATH) {
    if (Y_StParts_CheckKyotoNpcNotice(task, work->slot, 0) == 1) {
        return NULL;
    }
    if (kwlnTaskExists(work->waitTask) == 0) {
        work->waitTask = NULL;
        for (i = 0; i < work->stepCount; i++) {
            K_FldFrame_SetMovePoint(row->moverTask, i, &work->step[i]);
        }
        K_FldFrame_SetMovePointCount(row->moverTask, work->stepCount);
        K_FldFrame_SetMoverUpdateMode(row->moverTask, 1);
        if (Y_StParts_AreOtherKyotoNpcsWaiting(work->slot) == 1) {
            for (i = 0; i < 4; i++) {
                row = &gFldUnitRows86e6a0[i];
                K_FldFrame_SetMoverUpdateMode(row->moverTask, 0);
                Y_StParts_RestoreKyotoNpcPatrolPhase(row->thinkTask);
            }
        } else {
            work->phase = Y_KYOTO_NPC_PHASE_WAIT;
        }
    }
    return NULL;
    }     else if (work->phase == Y_KYOTO_NPC_PHASE_WAIT) {
    Y_StParts_CheckKyotoNpcSightWhileWaiting(task, work->slot);
    return NULL;
    } else {
        if (work->scriptTask == NULL && Y_StParts_CheckKyotoNpcNotice(task, work->slot, 1) == 1) {
            return NULL;
        }
        switch (work->state) {
        case 0:
        case Y_KYOTO_NPC_SCRIPT_HOLD:
        case Y_KYOTO_NPC_SEARCH_ENDED:
            break;
        case 1:
            if (work->unitIndex != 2) {
                work->counter = 0;
                K_FldFrame_SetMovePathMode(row->moverTask, 1);
                work->state = 2;
            }
            break;
        case Y_KYOTO_NPC_PATROL_POINTS:
            switch (work->slot) {
            case 0:
                if (MT_Scene_GetRes((work->counter & 0x3ff) | 0x3c00) != NULL) {
                    if (work->waiting == 1) {
                        if (K_FldFrame_GetMovePointCount(row->moverTask) == 0) {
                            if (work->waitFrames >= 0x3c) {
                                work->waiting = 0;
                            } else {
                                work->waitFrames = work->waitFrames + 1;
                            }
                        }
                    } else {
                        point = ((YUnitData *)MT_Scene_GetRes((work->counter & 0x3ff) | 0x3c00))->position;
                        K_FldFrame_SetMoveTurnMode(row->moverTask, 5);
                        if (K_FldFrame_AddMovePoint(row->moverTask, &point, (f32)sProbeRadiusByType[work->round]) != 0) {
                            if (Y_StParts_IsKyotoPauseWaypoint(work->slot, work->counter) == 1) {
                                work->waiting = 1;
                                work->waitFrames = 0;
                            }
                            work->counter = work->counter + 1;
                        }
                    }
                }
                break;
            case 1:
                break;
            case Y_KYOTO_SLOT_FUUKA:
                if (MT_Scene_GetRes((work->counter & 0x3ff) | 0x4000) != NULL) {
                    if (work->waiting == 1) {
                        if (K_FldFrame_GetMovePointCount(row->moverTask) == 0) {
                            if (work->waitFrames >= 0x3c) {
                                work->waiting = 0;
                            } else {
                                work->waitFrames = work->waitFrames + 1;
                            }
                        }
                    } else {
                        point = ((YUnitData *)MT_Scene_GetRes((work->counter & 0x3ff) | 0x4000))->position;
                        K_FldFrame_SetMoveTurnMode(row->moverTask, 5);
                        if (K_FldFrame_AddMovePoint(row->moverTask, &point, (f32)sProbeRadiusByType[work->round]) != 0) {
                            work->queuedPointCount = work->queuedPointCount + 1;
                            if (Y_StParts_IsKyotoPauseWaypoint(work->slot, work->counter) == 1) {
                                work->waiting = 1;
                                work->waitFrames = 0;
                            }
                            work->counter = work->counter + 1;
                        }
                    }
                }
                break;
            case Y_KYOTO_SLOT_AIGIS:
                break;
            }
            if (work->round == 2) {
                if (work->counter >= (work->round + 2) * 8) {
                    work->state = 3;
                }
            } else if (work->counter >= (work->round + 1) * 8) {
                work->state = 3;
            }
            break;
        case Y_KYOTO_NPC_START_ROUND_SCRIPT:
            if (work->slot == 0 && Y_StParts_AreKyotoNpcsIdle() == 1) {
                if (work->scriptTask != NULL) {
                    work->scriptTask = NULL;
                }
                if (work->round != 2) {
                    for (i = 0; i < 4; i++) {
                        if (work->slot != i) {
                            row = &gFldUnitRows86e6a0[i];
                            K_FldFrame_SetMoverUpdateMode(row->moverTask, 1);
                            Y_StParts_SetKyotoNpcPaused(row->thinkTask, 1);
                        }
                    }
                    work->scriptTask = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, K_Field_Get()->fieldBuffer, work->round + 0x11);
                    K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 1);
                    K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 1);
                    K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 1);
                    work->state = 4;
                } else {
                    Y_StParts_DestroyKyotoNpcFxTasks();
                    for (i = 0; i < 4; i++) {
                        row = &gFldUnitRows86e6a0[i];
                        K_FldFrame_SetMoverUpdateMode(row->moverTask, 1);
                        Y_StParts_BeginKyotoNpcFoundSequence(row->thinkTask);
                    }
                    if (work->scriptTask != NULL) {
                        work->scriptTask = NULL;
                    }
                    work->scriptTask = scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, K_Field_Get()->fieldBuffer, K_Field_Get()->fieldBufferSize, work->round + 0x11);
                    K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 1);
                    K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 1);
                    K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 1);
                    work->state = 5;
                }
            }
            break;
        case Y_KYOTO_NPC_WAIT_SCRIPT:
            if (kwlnTaskExists(work->scriptTask) == 0) {
                work->scriptTask = NULL;
                K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 0);
                K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 0);
                K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 0);
                if (work->round == 2) {
                    Y_StParts_FinishKyotoNpcSearch();
                } else {
                    Y_StParts_NextKyotoNpcRound();
                    for (i = 0; i < 4; i++) {
                        if (work->slot != i) {
                            row = &gFldUnitRows86e6a0[i];
                            K_FldFrame_SetMoverUpdateMode(row->moverTask, 0);
                            Y_StParts_SetKyotoNpcPaused(row->thinkTask, 0);
                        }
                    }
                }
            }
            break;
        }
        return NULL;
    }
}

// FUN_00458600
void Y_StParts_DestroyKyotoNpcThinkProcTask(KwlnTask *task)
{
    RwFree(task->workData);
}

/* Create the 'Kyoto_NpcThink proc' task of one hot spring party NPC (slot 0..3): zeroes its phase, and creates two
 * vision effect tasks on its model: the red sight cone (sightFov / sightDist) and the green 360 degree circle
 * (unk_00). */
// FUN_00458630
KwlnTask* Y_StParts_CreateKyotoNpcThinkProcTask(KwlnTask* parent, char slot, u8 unitIndex)
{
    const YUnitFxConfig *config;
    FldUnit *row;
    RwRGBA colors[2];
    YVec3f axis;
    KwlnTask* fx;
    KwlnTask* task;
    YUnitFxWork *work;

    row = &gFldUnitRows86e6a0[slot];
    config = &sUnitFxConfigs[slot];
    work = RwCalloc(1, sizeof(YUnitFxWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "Kyoto_NpcThink proc", Y_StParts_UpdateKyotoNpcThinkProcTask, Y_StParts_DestroyKyotoNpcThinkProcTask, work);
    work->state = 0;
    work->unitIndex = unitIndex;
    work->slot = slot;
    work->round = 0;
    work->phase = 0;
    work->waiting = 0;
    work->waitFrames = 0;
    work->waitTask = 0;
    work->queuedPointCount = 0;
    work->paused = 0;
    axis.y = 50.0f;
    axis.z = 0.0f;
    axis.x = 0.0f;
    colors[1].r = 0xff;
    colors[1].g = 0;
    colors[1].b = 0;
    colors[1].a = 0x80;
    colors[0].r = 0;
    colors[0].g = 0xff;
    colors[0].b = 0;
    colors[0].a = 0x80;
    fx = K_Draw_CreateCircleTask(task);
    work->fxHandle[0] = fx;
    K_Draw_SetCircleModel(fx, row->mdl);
    K_Draw_SetCircleColor(work->fxHandle[0], &colors[1]);
    K_Draw_SetCircleCenter(work->fxHandle[0], &axis);
    K_Draw_SetCircleArc(work->fxHandle[0], config->sightFov, config->sightDist);
    K_Draw_SetCircleDrawEnabled(work->fxHandle[0], 0);
    fx = K_Draw_CreateCircleTask(task);
    work->fxHandle[1] = fx;
    K_Draw_SetCircleModel(fx, row->mdl);
    K_Draw_SetCircleColor(work->fxHandle[1], &colors[0]);
    K_Draw_SetCircleCenter(work->fxHandle[1], &axis);
    K_Draw_SetCircleArc(work->fxHandle[1], 360.0f, config->circleRadius);
    K_Draw_SetCircleDrawEnabled(work->fxHandle[1], 0);
    return task;
}

// FUN_00458850
void Y_StParts_StartKyotoNpcPatrol(KwlnTask *task)
{
    ((YUnitFxWork *)task->workData)->state = 1;
}

// Provisional name: FoundSequence may instead be a hold while the final round script runs.
// FUN_00458870
void Y_StParts_BeginKyotoNpcFoundSequence(KwlnTask *task)
{
    ((YUnitFxWork *)task->workData)->phase = 1;
}

// FUN_00458890
void Y_StParts_PauseKyotoNpcs(void)
{
    FldUnit *row;
    s32 i;

    for (i = 0; i < 4; i++) {
        row = &gFldUnitRows86e6a0[i];
        if (row->genusBase != NULL) {
            K_FldFrame_SetMoverUpdateMode(row->moverTask, 1);
            Y_StParts_SetKyotoNpcPaused(row->thinkTask, 1);
        }
    }
}

/* Return one observer to patrol when the group finishes an inspection without a catch. */
// FUN_00458920
void Y_StParts_RestoreKyotoNpcPatrolPhase(KwlnTask *task)
{
    ((YUnitFxWork *)task->workData)->phase = 0;
}

// FUN_00458930
void Y_StParts_ResumeKyotoNpcs(void)
{
    FldUnit *row;
    s32 i;

    for (i = 0; i < 4; i++) {
        row = &gFldUnitRows86e6a0[i];
        if (row->genusBase != NULL) {
            if (((YUnitFxWork *)row->thinkTask->workData)->phase != Y_KYOTO_NPC_PHASE_WAIT) {
                K_FldFrame_SetMoverUpdateMode(row->moverTask, 0);
            }
            Y_StParts_SetKyotoNpcPaused(row->thinkTask, 0);
        }
    }
}

// FUN_004589D0
void Y_StParts_SetKyotoNpcPaused(KwlnTask *task, u8 paused)
{
    ((YUnitFxWork *)task->workData)->paused = paused;
}

// FUN_004589E0
u32 Y_StParts_AreKyotoNpcsIdle(void)
{
    FldUnit *row;
    s32 i;

    for (i = 0; i < 4; i++) {
        row = &gFldUnitRows86e6a0[i];
        if (K_FldFrame_GetMovePointCount(row->moverTask) != 0) {
            return 0;
        }
        if (((YUnitFxWork *)row->thinkTask->workData)->phase > 0) {
            return 0;
        }
    }
    return 1;
}

// Provisional name: The waypoint wait is witnessed for slot 2 but not the other patrol or later rounds.
// FUN_00458A80
#pragma push
#pragma opt_loop_invariants on
u32 Y_StParts_IsKyotoPauseWaypoint(s8 npcSlot, char value)
{
    const s32 *list;
    s32 i;

    i = 0;
    list = sAcceptedValueLists[npcSlot];
    do {
        if ((long)value == (long)list[i]) {
            return 1;
        }
        i = i + 1;
    } while (list[i] != -1);
    return 0;
}
#pragma pop
#pragma push
#pragma opt_loop_invariants on
// Provisional name: 'NextRound': unk_06 is a round counter only by name guess; state 2 = start walking
// FUN_00458B00
void Y_StParts_NextKyotoNpcRound(void)
{
    YUnitFxWork *npcWork;
    s32 i;

    for (i = 0; i < 4; i++) {
        npcWork = gFldUnitRows86e6a0[i].thinkTask->workData;
        npcWork->round = npcWork->round + 1;
        npcWork->state = 2;
    }
}
#pragma pop
// Provisional name: 'FinishSearch': state 6 for all four NPCs is called the end state
// FUN_00458B60
#pragma push
#pragma opt_loop_invariants on
void Y_StParts_FinishKyotoNpcSearch(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        ((YUnitFxWork *)gFldUnitRows86e6a0[i].thinkTask->workData)->state = 6;
    }
}
#pragma pop

/* measured: Y_StParts_DestroyKyotoNpcRows nd 132 -> 0 with scoped opt_loop_invariants; the active test takes the row expression (its flag is zeroed
 * before the address is formed) and the row pointer is formed once the test passes. */
#pragma push
#pragma opt_loop_invariants on
/* Destroy the four Kyoto NPC unit rows when the field is torn down. For each of the four Kyoto NPC rows with
 * resources: datUnitDestroyGenus, mdlDestroy(mdl), MT_Scene_DestroyRes(resource id), destroys the mover and think tasks,
 * and clears genusBase / mdl / resrc / thinkTask / moverTask. */
// FUN_00458BB0
void Y_StParts_DestroyKyotoNpcRows(void)
{
    FldUnit *row;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (Y_UnitRow_IsActive(&gFldUnitRows86e6a0[i]) == 1) {
            row = &gFldUnitRows86e6a0[i];
            datUnitDestroyGenus(row->genusBase);
            if (row->mdl != 0) {
                mdlDestroy(row->mdl);
            }
            if (row->resrc != NULL) {
                MT_Scene_DestroyRes(row->resrc->base.resTypeId);
            }
            if (row->moverTask != 0) {
                kwlnTaskDestroyWithHierarchy(row->moverTask);
            }
            if (row->thinkTask != NULL) {
                kwlnTaskDestroyWithHierarchy(row->thinkTask);
            }
            row->mdl = 0;
            row->resrc = NULL;
            row->thinkTask = NULL;
            row->moverTask = 0;
            row->genusBase = NULL;
        }
    }
}
#pragma pop

#pragma opt_dead_assignments reset
/* measured: Y_StParts_CheckKyotoNpcNotice nd 2450 -> 0 needs all three; leaving one out costs: dont_inline 245 edits (a callee expands, +450 bytes), opt_loop_invariants on 100 edits (the unit-row loops keep the element address first), opt_lifetimes 64 edits (counters share registers per loop) */
#pragma push
#pragma opt_loop_invariants on
#pragma dont_inline on
#pragma opt_lifetimes on
/* Check whether a Kyoto NPC has caught (close) or noticed (nearer than the sight distance) the player and start
 * its reaction. */
// FUN_00458CB0
u32 Y_StParts_CheckKyotoNpcNotice(KwlnTask *task, char npcSlot, char mode)
{
    extern u32 FldEvent_HasLineOfSight(const RwMatrix* viewerMat, RwV3d targetPos, f32 fov, f32 maxDist);
    s32 i;
    s32 j;
    char cueProcedure;
    ResrcModelChar **pcResrc;
    const YUnitFxConfig *npcConfig;
    FldUnit *row;
    FldUnit *other;
    YUnitFxWork *otherNpcWork;
    YUnitFxWork *work;

    npcConfig = &sUnitFxConfigs[npcSlot];
    if (Y_UnitRow_IsActive(&gFldUnitRows86e6a0[npcSlot]) == 1) {
        for (i = 0; i < 4; i++) {
            row = &gFldUnitRows86e6a0[npcSlot];
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
                work = row->thinkTask->workData;
                pcResrc = &gFldUnitsPc[i].resrc;
                if (Y_StParts_IsWithinDistance(mdlGetMatrix(row->resrc->mdl)->pos, K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask), npcConfig->catchDistance) == 1) {
                    work->phase = 1;
                    if (npcSlot == 0) {
                        cueProcedure = 0xd;
                        mdlAnimSet(row->resrc->mdl, 0, 2, 8, 0);
                    } else if (npcSlot == 1) {
                        mdlAnimSet(row->resrc->mdl, 0, 1, 8, 0);
                        cueProcedure = 0xf;
                    } else if (npcSlot == Y_KYOTO_SLOT_FUUKA) {
                        mdlAnimSet(row->resrc->mdl, 0, 2, 8, 0);
                        cueProcedure = 0xe;
                    } else if (npcSlot == Y_KYOTO_SLOT_AIGIS) {
                        cueProcedure = 0x10;
                    }
                    Y_StParts_DestroyKyotoNpcFxTasks();
                    MT_Scene_SetModelIconById(row->resrc->base.resTypeId, 1);
                    if (work->waitTask != NULL) {
                        work->waitTask = NULL;
                    }
                    work->waitTask = Y_StParts_CreateWaitTask(task, npcConfig->cueDelayFrames, cueProcedure);
                    K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 1);
                    K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 1);
                    K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 1);
                    for (j = 0; j < 4; j++) {
                        other = &gFldUnitRows86e6a0[j];
                        K_FldFrame_SetMoverUpdateMode(other->moverTask, 1);
                        if (npcSlot != j) {
                            mdlAnimSet(other->resrc->mdl, 0, (s16)K_Support_GetIdleAnimId(other->charId), 8, 1);
                            ((YUnitFxWork *)other->thinkTask->workData)->phase = 1;
                        }
                    }
                    return 1;
                }
                if (Y_StParts_IsWithinDistance(mdlGetMatrix(row->resrc->mdl)->pos, K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask), npcConfig->sightDist) == 1) {
                    if (FldEvent_HasLineOfSight(mdlGetMatrix(row->resrc->mdl), K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask), npcConfig->sightFov, npcConfig->sightDist) == 1) {
                        work->phase = 1;
                        if (npcSlot == 0) {
                            cueProcedure = 0xd;
                            mdlAnimSet(row->resrc->mdl, 0, 2, 8, 0);
                        } else if (npcSlot == 1) {
                            mdlAnimSet(row->resrc->mdl, 0, 1, 8, 0);
                            cueProcedure = 0xf;
                        } else if (npcSlot == Y_KYOTO_SLOT_FUUKA) {
                            mdlAnimSet(row->resrc->mdl, 0, 2, 8, 0);
                            cueProcedure = 0xe;
                        } else if (npcSlot == Y_KYOTO_SLOT_AIGIS) {
                            cueProcedure = 0x10;
                        }
                        Y_StParts_DestroyKyotoNpcFxTasks();
                        MT_Scene_SetModelIconById(row->resrc->base.resTypeId, 1);
                        if (work->waitTask != NULL) {
                            work->waitTask = NULL;
                        }
                        work->waitTask = Y_StParts_CreateWaitTask(task, npcConfig->cueDelayFrames, cueProcedure);
                        K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 1);
                        K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 1);
                        K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 1);
                        for (j = 0; j < 4; j++) {
                            other = &gFldUnitRows86e6a0[j];
                            K_FldFrame_SetMoverUpdateMode(other->moverTask, 1);
                            if (npcSlot != j) {
                                mdlAnimSet(other->resrc->mdl, 0, (s16)K_Support_GetIdleAnimId(other->charId), 8, 1);
                                ((YUnitFxWork *)other->thinkTask->workData)->phase = 1;
                            }
                        }
                        return 1;
                    }
                    if (Y_StParts_IsWithinDistance(mdlGetMatrix(row->resrc->mdl)->pos, K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask), npcConfig->circleRadius) == 1 && mode == 1) {
                        MT_Scene_SetModelIconById(row->resrc->base.resTypeId, 0);
                        if (work->waitTask != NULL) {
                            work->waitTask = NULL;
                        }
                        work->waitTask = Y_StParts_CreateWaitTask(task, npcConfig->noticeWaitFrames, 0);
                        work->phase = 2;
                        for (j = 0; j < 4; j++) {
                            other = &gFldUnitRows86e6a0[j];
                            K_FldFrame_SetMoverUpdateMode(other->moverTask, 1);
                            mdlAnimSet(other->resrc->mdl, 0, (s16)K_Support_GetIdleAnimId(other->charId), 8, 1);
                            if (npcSlot != j) {
                                otherNpcWork = other->thinkTask->workData;
                                if (otherNpcWork->phase == 0 || otherNpcWork->phase == Y_KYOTO_NPC_PHASE_WAIT) {
                                    otherNpcWork->phase = Y_KYOTO_NPC_PHASE_WAIT;
                                }
                            }
                        }
                        work->anchor = K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask);
                        work->stepCount = K_FldFrame_GetMovePointCount(row->moverTask);
                        if (work->stepCount == 0) {
                            if (MT_Scene_GetRes((work->counter & 0x3ff) | 0x3c00) != NULL) {
                                work->step[0].position = ((YUnitData *)MT_Scene_GetRes((work->counter & 0x3ff) | 0x3c00))->position;
                            } else {
                                work->step[0].position = work->anchor;
                            }
                        }
                        for (j = 0; j < K_FldFrame_GetMovePointCount(row->moverTask); j++) {
                            memcpy(&work->step[j], K_FldFrame_GetMovePoint(row->moverTask, j), 0x18);
                        }
                        K_FldFrame_ClearMovePoints(row->moverTask);
                        K_FldFrame_SetMoverUpdateMode(row->moverTask, 0);
                        return 1;
                    }
                } else {
                    if (Y_StParts_IsWithinDistance(mdlGetMatrix(row->resrc->mdl)->pos, K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask), npcConfig->circleRadius) == 1 && mode == 1) {
                        MT_Scene_SetModelIconById(row->resrc->base.resTypeId, 0);
                        if (work->waitTask != NULL) {
                            work->waitTask = NULL;
                        }
                        work->waitTask = Y_StParts_CreateWaitTask(task, npcConfig->noticeWaitFrames, 0);
                        work->phase = 2;
                        for (j = 0; j < 4; j++) {
                            other = &gFldUnitRows86e6a0[j];
                            K_FldFrame_SetMoverUpdateMode(other->moverTask, 1);
                            mdlAnimSet(other->resrc->mdl, 0, (s16)K_Support_GetIdleAnimId(other->charId), 8, 1);
                            if (npcSlot != j) {
                                otherNpcWork = other->thinkTask->workData;
                                if (otherNpcWork->phase == 0 || otherNpcWork->phase == Y_KYOTO_NPC_PHASE_WAIT) {
                                    otherNpcWork->phase = Y_KYOTO_NPC_PHASE_WAIT;
                                }
                            }
                        }
                        work->anchor = K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask);
                        work->stepCount = K_FldFrame_GetMovePointCount(row->moverTask);
                        if (work->stepCount == 0) {
                            if (MT_Scene_GetRes((work->counter & 0x3ff) | 0x3c00) != NULL) {
                                work->step[0].position = ((YUnitData *)MT_Scene_GetRes((work->counter & 0x3ff) | 0x3c00))->position;
                            } else {
                                work->step[0].position = work->anchor;
                            }
                        }
                        for (j = 0; j < K_FldFrame_GetMovePointCount(row->moverTask); j++) {
                            memcpy(&work->step[j], K_FldFrame_GetMovePoint(row->moverTask, j), 0x18);
                        }
                        K_FldFrame_ClearMovePoints(row->moverTask);
                        K_FldFrame_SetMoverUpdateMode(row->moverTask, 0);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}
#pragma pop

/* measured: Y_StParts_CheckKyotoNpcSightWhileWaiting nd 106 -> 0 with dont_inline on: retail calls Y_StParts_IsWithinDistance here (the expanded copies are in the earlier chase functions).  The unit-active test is the Y_UnitRow_IsActive macro, which expands here as it does everywhere else. */
#pragma push
#pragma opt_loop_invariants on
#pragma dont_inline on
/* Phase 8: the observer waits for its peers, not for the party to hide. A close party member or one
 * in sight triggers the slot's catch cue (0xd..0x10). */
// FUN_00459790
u32 Y_StParts_CheckKyotoNpcSightWhileWaiting(KwlnTask *parent, char npcSlot)
{
    s32 i;
    char cueProcedure;
    RwMatrix *matrix;
    ResrcModelChar **pcResrc;
    const YUnitFxConfig *npcConfig;
    FldUnit *row;
    s32 j;
    FldUnit *other;
    YUnitFxWork *work;
    RwV3d partyPosition;
    RwV3d nearPosition;
    RwV3d sightPosition;

    npcConfig = &sUnitFxConfigs[npcSlot];
    if (Y_UnitRow_IsActive(&gFldUnitRows86e6a0[npcSlot]) == 1) {
        for (i = 0; i < 4; i++) {
            row = &gFldUnitRows86e6a0[npcSlot];
            if (Y_UnitRow_IsActive(&gFldUnitsPc[i]) == 1) {
                work = row->thinkTask->workData;
                pcResrc = &gFldUnitsPc[i].resrc;
                matrix = mdlGetMatrix(row->resrc->mdl);
                partyPosition = K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask);
                if (Y_StParts_IsWithinDistance(matrix->pos, partyPosition, npcConfig->catchDistance) == 1) {
                    work->phase = 1;
                    if (npcSlot == 0) {
                        cueProcedure = 0xd;
                        mdlAnimSet(row->resrc->mdl, 0, 2, 8, 0);
                    } else if (npcSlot == 1) {
                        mdlAnimSet(row->resrc->mdl, 0, 1, 8, 0);
                        cueProcedure = 0xf;
                    } else if (npcSlot == Y_KYOTO_SLOT_FUUKA) {
                        mdlAnimSet(row->resrc->mdl, 0, 2, 8, 0);
                        cueProcedure = 0xe;
                    } else if (npcSlot == Y_KYOTO_SLOT_AIGIS) {
                        cueProcedure = 0x10;
                    }
                    Y_StParts_DestroyKyotoNpcFxTasks();
                    MT_Scene_SetModelIconById(row->resrc->base.resTypeId, 1);
                    if (work->waitTask != NULL) {
                        work->waitTask = NULL;
                    }
                    work->waitTask = Y_StParts_CreateWaitTask(parent, npcConfig->cueDelayFrames, cueProcedure);
                    K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 1);
                    K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 1);
                    K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 1);
                    for (j = 0; j < 4; j++) {
                        other = &gFldUnitRows86e6a0[j];
                        K_FldFrame_SetMoverUpdateMode(other->moverTask, 1);
                        if (npcSlot != j) {
                            mdlAnimSet(other->resrc->mdl, 0, (s16)K_Support_GetIdleAnimId(other->charId), 8, 1);
                            ((YUnitFxWork *)other->thinkTask->workData)->phase = 1;
                        }
                    }
                    return 1;
                }
                matrix = mdlGetMatrix(row->resrc->mdl);
                nearPosition = K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask);
                if (Y_StParts_IsWithinDistance(matrix->pos, nearPosition, npcConfig->sightDist) == 1) {
                    matrix = mdlGetMatrix(row->resrc->mdl);
                    sightPosition = K_FldFrame_CtlGetPos((*pcResrc)->collisCtlTask);
                    if (FldEvent_HasLineOfSight(matrix, &sightPosition, npcConfig->sightFov, npcConfig->sightDist) == 1) {
                        work->phase = 1;
                        if (npcSlot == 0) {
                            cueProcedure = 0xd;
                            mdlAnimSet(row->resrc->mdl, 0, 2, 8, 0);
                        } else if (npcSlot == 1) {
                            mdlAnimSet(row->resrc->mdl, 0, 1, 8, 0);
                            cueProcedure = 0xf;
                        } else if (npcSlot == Y_KYOTO_SLOT_FUUKA) {
                            mdlAnimSet(row->resrc->mdl, 0, 2, 8, 0);
                            cueProcedure = 0xe;
                        } else if (npcSlot == Y_KYOTO_SLOT_AIGIS) {
                            cueProcedure = 0x10;
                        }
                        Y_StParts_DestroyKyotoNpcFxTasks();
                        MT_Scene_SetModelIconById(row->resrc->base.resTypeId, 1);
                        if (work->waitTask != NULL) {
                            work->waitTask = NULL;
                        }
                        work->waitTask = Y_StParts_CreateWaitTask(parent, npcConfig->cueDelayFrames, cueProcedure);
                        K_VPad_SetControlFlags(K_Field_Get()->playerPadTask, 1);
                        K_FldUnit_SetEnemyPopHalted(K_Field_Get()->reaperTask, 1);
                        K_FldEvent_SetInteractionLocked(K_Field_Get()->eventTask, 1);
                        for (j = 0; j < 4; j++) {
                            other = &gFldUnitRows86e6a0[j];
                            K_FldFrame_SetMoverUpdateMode(other->moverTask, 1);
                            if (npcSlot != j) {
                                mdlAnimSet(other->resrc->mdl, 0, (s16)K_Support_GetIdleAnimId(other->charId), 8, 1);
                                ((YUnitFxWork *)other->thinkTask->workData)->phase = 1;
                            }
                        }
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}
#pragma pop


// FUN_00459D60
void Y_StParts_DestroyKyotoNpcFxTasks(void)
{
    YUnitFxWork *work;
    FldUnit *row;
    s32 i;

    for (i = 0; i < 4; i++) {
        row = &gFldUnitRows86e6a0[i];
        work = row->thinkTask->workData;
        if (work->fxHandle[0] != 0) {
            kwlnTaskDestroyWithHierarchy(work->fxHandle[0]);
            work->fxHandle[0] = 0;
        }
        if (work->fxHandle[1] != 0) {
            kwlnTaskDestroyWithHierarchy(work->fxHandle[1]);
            work->fxHandle[1] = 0;
        }
    }
}

#pragma opt_loop_invariants on
// FUN_00459E00
u32 Y_StParts_AreOtherKyotoNpcsWaiting(char npcSlot)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (npcSlot != i && ((YUnitFxWork *)gFldUnitRows86e6a0[i].thinkTask->workData)->phase != Y_KYOTO_NPC_PHASE_WAIT) {
            return 0;
        }
    }
    return 1;
}
#pragma opt_loop_invariants off
#pragma opt_loop_invariants reset

// FUN_00459E80
void* Y_StParts_UpdateWaitTask(KwlnTask* task)
{
    YCueWork *work;
    Field *field;
    u32 scriptSize;

    work = task->workData;
    if (work->timer < work->delayFrames) {
        work->timer = work->timer + 1;
    } else {
        if (work->arg != 0) {
            if (work->handle != 0) {
                work->handle = 0;
            }
            field = K_Field_Get();
            scriptSize = K_Field_Get()->fieldBufferSize;
            work->handle = (u32)scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, field->fieldBuffer, scriptSize, work->arg);
        }
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00459F30
void Y_StParts_DestroyWaitTask(KwlnTask *task)
{
    RwFree(task->workData);
}

// FUN_00459F60
KwlnTask *Y_StParts_CreateWaitTask(KwlnTask *parent, s16 delayFrames, char arg)
{
    YCueWork *work;
    KwlnTask *task;

    work = RwCalloc(1, sizeof(YCueWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "y wait task", Y_StParts_UpdateWaitTask,
                                          Y_StParts_DestroyWaitTask, work);
    work->delayFrames = delayFrames;
    work->timer = 0;
    work->arg = arg;
    return task;
}

// FUN_0045A020
void* Y_StParts_UpdateTimeLimitDrawTask(KwlnTask* task)
{
    YTimerWork* work = task->workData;

    if (work->paused == 1) {
        return KWLNTASK_CONTINUE;
    }
    switch (work->state) {
    case 0:
        work->handle = campD8LoadSpritePack("smap/i_timelimit01.spr");
        work->state = 1;
        /* fall through */
    case 1:
        if (campD8IsSpritePackLoaded((void*)work->handle) == 1) {
            work->state = 2;
        }
        break;
    case Y_TIME_LIMIT_STATE_WAIT_START:
        if (work->startRequested == 1) {
            work->state = 3;
            work->pulseFrame = 0;
            work->spriteVariant = 0;
        }
        break;
    case Y_TIME_LIMIT_STATE_GROW:
        work->scale = fclEaseInterpolate(1, 0.1f, 1.0f, (f32)work->transitionFrame, 10.0f);
        work->spriteVariant = 0;
        if (work->pulseFrame < 10) {
            work->pulseFrame++;
        }
        if (work->transitionFrame < 10) {
            work->transitionFrame++;
        } else {
            work->scale = 1.0f;
            work->state = 4;
        }
        Y_TimeLimit_DrawClock();
        break;
    case Y_TIME_LIMIT_STATE_COUNTDOWN:
        Y_TimeLimit_DrawClock();
        Y_TimeLimit_UpdateCountdown();
        break;
    case Y_TIME_LIMIT_STATE_SHRINK:
        work->scale = fclEaseInterpolate(1, 1.0f, 0.1f, (f32)work->transitionFrame, 10.0f);
        if (work->transitionFrame < 10) {
            work->transitionFrame++;
        } else {
            work->scale = 0.1f;
            work->state = 6;
        }
        Y_TimeLimit_DrawClock();
        break;
    case Y_TIME_LIMIT_STATE_FINISHED:
        return KWLNTASK_STOP;
    case 7:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_0045A220
void Y_StParts_DestroyTimeLimitDrawTask(KwlnTask *task)
{
    YTimerWork *work;

    work = task->workData;
    if (work->handle != 0) {
        campD8FreeSpritePack(work->handle);
        work->handle = 0;
    }
    RwFree(task->workData);
    gYTimerTask = NULL;
}

/* Create the 'y_TimeLimit draw' clock task for the given number of seconds (priority 0x106f): stores the task in
 * gYTimerTask and splits the seconds into the four digits; the clock is created frozen (frozen = 1) and waits for
 * its start request (startRequested). */
// FUN_0045A280
u32 Y_StParts_CreateTimeLimitDrawTask(KwlnTask *parent, u32 seconds)
{
    YTimerWork *work;
    KwlnTask *task;
    s8 minutes;
    s8 secondsLeft;
    u32 result;

    work = RwCalloc(1, sizeof(YTimerWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        result = 0;
    } else {
        task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "y_TimeLimit draw", Y_StParts_UpdateTimeLimitDrawTask,
                                              Y_StParts_DestroyTimeLimitDrawTask, work);
        gYTimerTask = task;
        work->state = 0;
        work->startRequested = 0;
        work->transitionFrame = 0;
        work->scaleBits = 0;
        work->pulseIndex = 0;
        work->pulsePhase = 0;
        work->frozen = 1;
        work->seconds = seconds;
        minutes = seconds / 0x3c;
        secondsLeft = seconds % 0x3c;
        work->digit[0] = minutes / 10;
        work->digit[1] = minutes % 10;
        work->digit[2] = secondsLeft / 10;
        work->digit[3] = secondsLeft % 10;
        work->frozenElapsedFrames = 0;
        work->paused = 0;
        result = (u32)gYTimerTask;
    }
    return result;
}

// FUN_0045A3B0
int Y_StParts_IsTimeLimitLoaded(void)
{
    int loaded;

    if (gYTimerTask == 0) {
        loaded = 0;
    } else {
        loaded = 1 < ((YTimerWork *)(gYTimerTask)->workData)->state;
    }
    return loaded;
}

// FUN_0045A3E0
void Y_StParts_RequestTimeLimitStart(void)
{
    if (gYTimerTask != 0) {
        ((YTimerWork *)(gYTimerTask)->workData)->startRequested = 1;
    }
}



// Native `(u8)` conversion of the float local costs +4 bytes (624/608 versus 620/608); retail keeps the expanded conversion.
#pragma opt_propagation reset
#pragma push
/* W380 measured: without 632/608 nd408 (OVER window); opt_loop_invariants off 608/608 nd284.
   Restores the setting this function previously received from a leaked file-scope pragma. */

#pragma pop
#pragma opt_loop_invariants reset









// MWCC b210 floor: the sole residual is commutative addu $v0,$a0,$v0 versus retail's
// addu $v0,$v0,$a0.






#pragma opt_lifetimes reset



#pragma opt_lifetimes reset
#pragma opt_propagation reset

#pragma opt_lifetimes reset





#pragma opt_common_subs reset

#pragma opt_lifetimes reset
