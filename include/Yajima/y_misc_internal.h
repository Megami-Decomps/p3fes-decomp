#ifndef Y_MISC_INTERNAL_H
#define Y_MISC_INTERNAL_H

/* Shared layouts for src/Yajima/y_misc.c: the script command bindings, the
 * lmap/smap/tmx display tasks and the fusion combine-effect player
 * ("fclCombineEffect.c"). Field comments give the byte offset. */

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/resrcManager.h"
#include "rw/rwcore.h"
#include "rw/rwTextureInternal.h"
#include "rw/rtquat.h"
#include "h_maestro.h"
#include "h_cdvd.h"
#include "Event/Fcl/fclCombineEffect.h"
#include "Event/Fcl/fclCombineTypes.h"

/* The field order menu's party orders (FIELD.BF fes_order_party / tartaros_order_party call the script commands with them; w4-kos, reviewed high).
 * Spread: the scripts pair cmd 287 with the messages HUKA_GATHER 'Everybody, please regroup!' (value 0) and HUKA_DISPERSION 'Please spread out and
 * search the area!' (value 1), and the Mitsuru versions; K_Cmd_SET_PARTY_SPREAD_OUT runs Y_Misc_GatherFollowers for 0 and Y_Misc_DisperseFollowers
 * otherwise. Combat: cmd 288 pairs with HUKA_GO_BATTLE 'Please defeat whatever enemies you encounter!' (0) and HUKA_NO_BATTLE 'Please try to stay clear of
 * any enemies.' (1); the value lands in YUnitWork::combatOrder and gYFollowerCombatOrder (default 1 at floor init). */
typedef enum FldPartySpread {
    FLD_PARTY_GATHER = 0,     /* followers go back to the follow mode (gYFollowersDispersed = 0) */
    FLD_PARTY_SPREAD_OUT = 1  /* followers explore on their own (mode 2, gYFollowersDispersed = 1) */
} FldPartySpread;

typedef enum FldPartyCombat {
    FLD_PARTY_SEEK_COMBAT = 0,  /* Y_Misc_FollowerSeesFoe engages anything in sight when combatOrder is 0 */
    FLD_PARTY_AVOID_COMBAT = 1  /* the sight test additionally requires K_Encount_FindTaskOfUnit(other) */
} FldPartyCombat;

/* The follower's mode (the byte at 0x01 of the follower's YUnitWork, `mode`): Y_Misc_UpdateNpcThinkProcTask switches on it, Y_Misc_SetFollowerMode (set mode)
 * writes it and resets the sub-states, Y_Misc_GetThinkModeBySlot reads it (6 for an inactive row). The same byte of an *enemy's* think work means something else
 * (3 pursuit, 4 wander, 5 engage, 6 none: the enemy modes of y_stparts.c), which the shared field name `mode` covers for both structs. Medium (w4-yaj, reviewed); the field renamed in r2-field. */
typedef enum YFollowerMode {
    Y_FOLLOWER_MODE_INIT = 0,        /* positions the follower on the hero's cell and picks mode 1 or 2 from gYFollowersDispersed */
    Y_FOLLOWER_MODE_FOLLOW = 1,      /* Y_Misc_UpdateFollowerFollowMode; set by Y_Misc_GatherFollowers */
    Y_FOLLOWER_MODE_EXPLORE = 2,     /* Y_Misc_UpdateFollowerExploreMode (the explore walk); set by Y_Misc_DisperseFollowers (the field_order_party order) */
    Y_FOLLOWER_MODE_SOLO_BATTLE = 5, /* Y_Misc_UpdateFollowerSoloBattleMode; Y_Misc_IsFollowerInSoloBattle tests it */
    Y_FOLLOWER_MODE_INACTIVE = 6     /* waits; set when a defeated follower leaves a battle; Y_Misc_GetThinkModeBySlot returns it for an inactive row */
} YFollowerMode;

/* The procedure index of the member script (FIELD/SCRIPT/AEGIS.BF and the other member BFs) a follower report runs: Y_StParts_RequestReport* store it
 * in YUnitWork::scriptProcIndex and Y_Misc_UpdateFollowerReport passes it to scrCreateTaskFromHeader / scrCreateTaskFromScriptMemory. The procedure
 * names are the script labels (all eight member BFs agree: w4rev-yaj, high). */
typedef enum YFollowerReportProc {
    Y_REPORT_PROC_END_GATHER = 0,   /* party_end_gather (Y_StParts_RequestReportEndGather) */
    Y_REPORT_PROC_FIND_STAIR = 1,   /* report_find_stair */
    Y_REPORT_PROC_FIND_ESCAPE = 2,  /* report_find_escape */
    Y_REPORT_PROC_TIRED = 3,        /* report_tired */
    Y_REPORT_PROC_FIND_DEATH = 4,   /* report_find_death */
    Y_REPORT_PROC_START_BATTLE = 5, /* report_start_battle */
    Y_REPORT_PROC_CATCH_COLD = 6,   /* report_catch_cold */
    Y_REPORT_PROC_OPEN_BOX = 7,     /* report_open_box */
    Y_REPORT_PROC_LV_UP = 8,        /* report_lv_up: runs after the level-up panel (the member BF's first ten labels agree in all eight files) */
    Y_REPORT_PROC_PARTY_TALK = 9    /* party_<name>: the member's talk procedure */
} YFollowerReportProc;

/* The index of a healing skill in the follower heal table (Y_Misc_ChooseFollowerHealSkill's heal[6] and its bestSkillIndex): a dense index in the
 * order Dia, Diarama, Diarahan, Media, Mediarama, Mediarahan, not a SKILL_* id. 3..5 heal every other member. */
typedef enum YFollowerHealSkill {
    Y_HEAL_SKILL_DIA = 0,
    Y_HEAL_SKILL_DIARAMA = 1,
    Y_HEAL_SKILL_DIARAHAN = 2,
    Y_HEAL_SKILL_MEDIA = 3,
    Y_HEAL_SKILL_MEDIARAMA = 4,
    Y_HEAL_SKILL_MEDIARAHAN = 5
} YFollowerHealSkill;

/* YUnitWork::aidKind: what a follower's aid does (Y_StParts_StartFollowerAid(slot, kind, target); -1 when the aid ended). Medium. */
typedef enum YFollowerAidKind {
    Y_AID_CURE_SELF = 2,    /* from Y_StParts_FollowerCureSelf */
    Y_AID_CURE_MEMBER = 3,  /* from Y_StParts_FollowerCureMember */
    Y_AID_REVIVE = 4        /* from Y_StParts_FollowerReviveMember */
} YFollowerAidKind;

/* The direction codes of the follower and enemy path code (YUnitWork::direction, the results of Y_Misc_PickFollowerDirection* and the wander
 * directions of y_stparts.c): 1 row - 1, 2 column - 1, 3 row + 1, 4 column + 1 (cells are 800 units); they map to the FieldDungeonCell connection
 * bits 1, 2, 4 and 8. Medium. */
typedef enum YFollowerDirection {
    Y_DIR_UP = 1,
    Y_DIR_LEFT = 2,
    Y_DIR_DOWN = 3,
    Y_DIR_RIGHT = 4
} YFollowerDirection;

/* Small vector/colour records shared by the y_misc.c task API. */
typedef RwV2d YajimaVec2;
typedef RwV3d YajimaVec3;
typedef struct YajimaVec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} YajimaVec4;
typedef RwRGBA YajimaColor; /* the sprite API passes colours as RwRGBA by value */
typedef struct YajimaVec16 {
    f32 lane[16];
} YajimaVec16;

/* True (1) when both runtime resources of a field unit row exist; callers compare with 1 (y_misc.c and y_stparts.c:
 * retail has the expanded test, flag cleared first and tested as a value, at every site, including the functions that
 * keep their other callees as calls). */
#define Y_UnitRow_IsActive(row) (((row)->genusBase != NULL && (row)->resrc != NULL) ? 1 : 0)
typedef RwV3d YVec3f;

void smapCellToWorld(YVec3f *output, u32 column, u32 row);

/* nmlist.c allocates 0x18-byte node and 0x28-byte manager prefixes, followed
 * by their inline payloads. The manager embeds its 0x10-byte list at +4. */
typedef struct NmlistNode {
    union {
        s32 owner;              /* 0x00 key searched by nmListFindNodeById */
        struct {
            u8 kind;            /* 0x00 resource kind when the key is a FclCmbEffItem id */
            u8 index;           /* 0x01 */
        };
    };
    u32 pad_0004;                 /* 0x04 */
    s32 size;                   /* 0x08 */
    struct NmlistNode *prev;    /* 0x0c */
    struct NmlistNode *next;    /* 0x10 */
    void *data;                 /* 0x14 payload that follows the node */
} NmlistNode;

typedef struct NmlistList {
    NmlistNode *head;           /* 0x00 */
    NmlistNode *tail;           /* 0x04 */
    NmlistNode *cursor;         /* 0x08 */
    u16 count;                  /* 0x0c */
    u8 pad_0e[2];
} NmlistList;

typedef struct NmlistManager {
    u8 pad_0000[4];               /* 0x00 */
    NmlistList list;            /* 0x04 */
    s32 (*onInsert)();          /* 0x14 */
    s32 (*onRemove)();          /* 0x18 */
    s32 (*onUpdate)();          /* 0x1c */
    u32 size;                   /* 0x20 */
    void *data;                 /* 0x24 payload that follows the manager */
} NmlistManager;

/* Script command state: the block gYScrCmdState points at. */
typedef struct YScrCmdState {
    s8 param[6];                /* 0x00 script parameters 0..5 (retail reads them with lb) */
    s8 moveTarget;                  /* 0x06 */ // Provisional name: the name word 'moveTarget' (role read from the uses; no retail or traced witness of the values)
    u8 unused0007;                        /* 0x0007. unused: set to 1 by Y_Misc_SelectLMapMenuPlace, cleared by Y_Misc_InitScrCmdState, never read */
    s8 moveDone;                   /* 0x08 */ // Provisional name: 'moveDone' is read from one script command and the move task; the 0 / 1 values were not traced
    s8 flag_09;                 /* 0x09 */
    s8 queuedPlaceId;                  /* 0x0a */ // Provisional name: no shipped script calls command 206 and no trace ran it, so the value range is not observed
} YScrCmdState;

/* One Terminal Point floor of gYStratumCfg: the block it belongs to and its floor number (script command 366 appends it; sStratumCfgEntryTable in y_stparts.c lists the default ones). */
typedef struct YStratumCfgEntry {
    s8 block;                   /* 0x00 Tartarus block 1 to 6: the tab of the screen the floor is listed under */
    u8 pad_01;
    s16 floor;                  /* 0x02 Floor number (1 to 262 in the default table) */
} YStratumCfgEntry;

typedef struct YStratumCfgSlot {
    s16 value;                  /* 0x00 */
    s16 frame;                  /* 0x02 Frame counter of the slot's animation: the time argument of the ease functions Y_Misc_EaseValue / Y_Misc_EaseVec2 (value is the duration), counted up by the stratum task and cleared by Y_Misc_ScrCmd_STRATUM_CFG_SET_SLOT; negative values are tested apart (slot not running yet) */
    u16 unused0004;                       /* 0x0004. unused: zeroed by Y_Misc_ScrCmd_STRATUM_CFG_SET_SLOT, never read */
} YStratumCfgSlot;

/* Configuration of the Terminal Point screen (Tartarus teleport terminals; global gYStratumCfg): the blocks and floors the scripts register
   (script commands 364..368, 379) and the selection the screen opens on; read by the stratum parts screen. */
typedef struct YStratumCfg {
    u8 pad_00[4];
    YStratumCfgEntry entry[30];    /* 0x04 */
    YStratumCfgSlot slot[6];       /* 0x7c */
    s8 entryCount;              /* 0xa0 */
    u8 pad_a1;
    s16 selectedFloor;          /* 0xa2 The floor the screen was opened on (script command 367, second argument); Y_StParts_MoveCursorToSelectedFloor puts the cursor on it and the list marks its row */
    s8 selectedBlock;           /* 0xa4 The block the screen was opened on (script command 367, first argument); the tab loops of the screen run up to it and its tab is the highlighted one */
    s8 unk_a5;                  /* 0xa5 */
    s8 slotFlag[6];             /* 0xa6 */
    s8 screenMode;                  /* 0xac */
    s8 slotCount;               /* 0xad */
    s8 previousBlock;                  /* 0xae */ // Provisional name: runev2p-tp1: the byte is 1 from flip 930 (written by the script command PREVIOUS_BLOCK) and equals the opened block (+0xa4 = 1); y_stparts.c:915-920 reads it only in the screenMode 0 branch (new-block unlock), which the floor-list screen (mode 1) of this route never reaches; the lane's poke of +0xae / +0xaf at flip 932 left all 32 shots identical (a poke of the judged field: not counted, and a null result anyway)
    s8 newBlockFlag;                  /* 0xaf */ // Provisional name: runev2p-tp1: 0 at flips 926 and 930 (the script command wrote 0) and 0 in every opening; y_stparts.c:915 reads it only in the screenMode 0 branch to start state 0x20 (0x21 when previousBlock == 1); the lane's poke to 1 left all 32 shots identical because the floor-list screen never reads it (poke of the judged field: not counted)
    s32 leftBarDelay;                 /* 0xb0 */
    s32 rightBarDelay;                 /* 0xb4 */
    s32 listRowsDelay;                 /* 0xb8 */
    s32 scrollBarDelay;                 /* 0xbc */
    s32 tabDelayStep;                 /* 0xc0 per-slot delay step of the member screen */ // Provisional name: nothing ever writes a non-zero value (the cfg block starts zeroed), so every delay is 0 on this path; the name follows the multiplication only
    s32 blockTabsDelay;                 /* 0xc4 */
} YStratumCfg;

/* One cell of the path search grid in YUnitWork. */
typedef struct YPathNode {
    s16 prevX;                  /* 0x00 */
    s16 prevY;                  /* 0x02 */
    s16 nextX;                  /* 0x04 */
    s16 nextY;                  /* 0x06 */
} YPathNode;

typedef struct YPathPoint {
    s16 x;                      /* 0x00 */
    s16 y;                      /* 0x02 */
} YPathPoint;

/* Work of a unit control task (FldUnit.thinkTask is its KwlnTask). */
/* The work of the unit control tasks. The party NPC think task keeps a model pointer in the word at 0x08, the enemy task a byte:
 * two task types, so two structs from one field list (WORD08 is that word). */
#define Y_UNIT_WORK_FIELDS(WORD08) \
    s8 state;                   /* 0x0000 */ \
    s8 mode;                    /* 0x0001 */ \
    u8 enemyMode;               /* 0x0002 enemy think task mode (the party task keeps `mode` at 0x0001) */ \
    u8 pad_0003;                /* 0x0003 */ \
    union { \
        s32 unitIndex;          /* 0x0004 index into the unit row table */ \
        struct { \
            s8 unitSlot;        /* 0x0004 follower slot (1..3): the low byte of unitIndex */ \
            u8 pad_0005;        /* 0x0005 */ \
            s8 pad_0006;        /* 0x0006 */ \
            s8 pad_0007;        /* 0x0007 */ \
        }; \
    }; \
    WORD08 \
    ResrcModelChar* mainModel;   /* 0x000c */ \
    struct KwlnTask *cueTask;    /* 0x0010 effect cue started by the party NPC task */ \
    u8 pad_0014[4]; \
    u8 pad_0018;                /* 0x0018 */ \
    u8 pad_0019[0xb]; \
    struct FldUnit *body;            /* 0x0024 */ \
    struct FldObject *collision; /* 0x0028 object found by K_FldEvent_FindObjectWithinDist */ \
    struct KwlnTask *treasureFreeTask; /* 0x002c pickup effect task: Y_Misc_CreateTreasureFreeProcTask, stored and cleared by Y_Misc_UpdateFollowerExploreMode */ \
    u8 pad_0030[0x10]; \
    u8 enemyPaused;             /* 0x0040 enemy think task paused: Y_StParts_SetEnemiesPaused writes it through the YUnitWork alias of the enemy task (YUnitCtlWork.paused is the same byte); no use in the party task */ \
    u8 enemyDetectDisabled;                  /* 0x0041 */ /* Provisional name: this names the alias view of a byte that YUnitCtlWork already calls detectDisabled (HIGH): the second name exists only because the store keeps the YUnitWork alias */ \
    u8 pad_0042[0x8e]; \
    RwV3d position;             /* 0x00d0 */ \
    s8 mapX;                    /* 0x00dc dungeon cell column */ \
    s8 mapY;                    /* 0x00dd dungeon cell row */ \
    u8 pad_00de[2]; \
    YVec3f goal;                /* 0x00e0 */ \
    RwV3d target;               /* 0x00ec */ \
    u8 savedX;                  /* 0x00f8 */ \
    u8 savedY;                  /* 0x00f9 */ \
    u8 pad_00fa[2]; \
    s32 unused00fc;                       /* 0x00fc. unused: zeroed by Y_Misc_UpdateFollowerExploreMode / FollowMode at a reached walk target, never read */ \
    s8 exploreDirection;                 /* 0x0100 */ \
    s8 phase;                   /* 0x0101 */ \
    s8 direction;               /* 0x0102 */ \
    u8 goalX;                   /* 0x0103 */ \
    u8 goalY;                   /* 0x0104 */ \
    u8 destX;                   /* 0x0105 */ \
    u8 destY;                   /* 0x0106 */ \
    u8 unused0107;                        /* 0x0107. unused: twin of F1401 (write-only) */ \
    u8 unused0108;                        /* 0x0108. unused: twin of F1402 (write-only) */ \
    u8 visit[0x100];            /* 0x0109 visit counters, index mapY * 16 + mapX */ \
    u8 pad_0209[3]; \
    s32 stepCount;              /* 0x020c */ \
    YPathNode path[0x100];      /* 0x0210 index y * 16 + x */ \
    u32 queue[0x100];           /* 0x0a10 */ \
    YPathPoint route[0x100];    /* 0x0e10 */ \
    u8 pad_1210[4]; \
    s8 dispersed;               /* 0x1214 1 while this follower is dispersed (the field order's 'spread out' action): Y_Misc_DisperseFollowers sets it on a follower that keeps its solo battle, Y_Misc_GatherFollowers clears it; the solo battle, report and revive steps switch on it to go back to mode 2 (explore walk) or mode 1 (follow); gYFollowersDispersed is the party-wide copy */ \
    s8 paused;                  /* 0x1215 1 while the unit is stopped (Y_Misc_SetFollowersPaused / Y_Misc_SetFollowersPausedExcept, K_FldFrame_SetMoverUpdateMode): the think task returns before its AI; saved as FldUnitSavedState.paused */ \
    s8 combatOrder;             /* 0x1216 */ \
    s8 scriptRequested;         /* 0x1217 1 when a script procedure was requested (Y_StParts_RequestReportEndGather..Y_StParts_RequestReportOpenBox set it with scriptProcIndex), Y_Misc_UpdateFollowerReport starts it and clears it */ \
    s8 soloBattleState;         /* 0x1218 sub-state of mode 5 (Y_Misc_UpdateFollowerSoloBattleMode): 0 look for a foe, 1 walk to a point 200 units from it, 2 start or join the battle, 3 and 6 wait for the battle task to end (Y_Misc_IsFollowerInSoloBattle), 4 afterwards (back to mode 1 or 2) */ \
    s8 soloBattleFoeRow;                /* 0x1219 */ /* Provisional name: the name word 'soloBattleFoeRow' (role read from the uses; no retail or traced witness of the values) */ \
    u8 unused121a;                        /* 0x121a. unused: written with the character level when a solo battle starts / is joined (Y_Misc_UpdateFollowerSoloBattleMode, Y_Misc_RequestFollowerSoloBattle), never read */ \
    u8 pad_121b[5]; \
    s8 exploreState;            /* 0x1220 sub-state of mode 2 (Y_Misc_UpdateFollowerExploreMode), 0 to 8: cell walk, direction choice, chest sight, stairs search */ \
    u8 unused1221;                        /* 0x1221. unused: cleared by Y_Misc_SetFollowerMode, never read */ \
    s8 chestSighted;                /* 0x1222 */ \
    s8 followState;             /* 0x1223 sub-state of mode 1 (Y_Misc_UpdateFollowerFollowMode), 0 to 0xd: walk behind the hero, aid and revive checks */ \
    u8 unused1224;                        /* 0x1224. unused: cleared by Y_Misc_SetFollowerMode, never read */ \
    u8 pad_1225; \
    s16 targetSlot;               /* 0x1226 */ \
    RwV3d nearestMarkerPosition;             /* 0x1228 */ /* Provisional name: the name word 'nearestMarkerPosition' (role read from the uses; no retail or traced witness of the values) */ \
    s8 unused1234;                        /* 0x1234. unused: twin of F1410 (write-only: the project ruling replaces nearestMarkerIndex) */ \
    s8 routeViaStairs;                /* 0x1235 */ /* Provisional name: the name word 'routeViaStairs' (role read from the uses; no retail or traced witness of the values) */ \
    s8 reportState;             /* 0x1236 state of the requested report script (Y_Misc_UpdateFollowerReport): 0 starts the script procedure scriptProcIndex with the field paused, 1 waits for it; the eight Y_StParts_RequestReport* clear it */ \
    s8 aidStep;                /* 0x1237 */ \
    s8 aidActive;               /* 0x1238 1 while the follower gives aid (a cure or a revive): Y_StParts_StartFollowerAid sets it, the aid step ends it; Y_Misc_UpdateNpcThinkProcTask runs the aid before the mode switch */ \
    s8 aidKind;                 /* 0x1239 what the aid is (Y_StParts_StartFollowerAid): 2 cure itself, 3 cure another member, 4 revive a member; -1 when the aid ended */ \
    u8 pad_123a;                /* 0x123a */ \
    s8 cureWaitFrames;                /* 0x123b */ \
    RwV3d unused123c;                     /* 0x123c. unused: written with the casting follower's position by Y_StParts_FollowerCureSelf / FollowerCureMember, never read */ \
    RwV3d unused1248;                     /* 0x1248. unused: written with the cure target's position by Y_StParts_FollowerCureMember, never read */ \
    s8 reviveApproachActive;    /* 0x1254 1 while the follower walks to a defeated member to revive it (Y_Misc_UpdateFollowerReviveApproach); the follow and explore steps set it */ \
    s8 reviveApproachStep;      /* 0x1255 step of the revive approach: 0 walk to a point 200 units from the defeated member, 1 wait for the arrival, revive it and go back to mode 2 (dispersed) or 1, 2 end the approach */ \
    u8 pad_1256[2]; \
    KwlnTask *battleTask;       /* 0x1258 battle started by the unit */ \
    KwlnTask *scriptTask;       /* 0x125c script task started for the event */ \
    s8 scriptProcIndex;         /* 0x1260 procedure index Y_Misc_UpdateFollowerReport passes to scrCreateTaskFromHeader / scrCreateTaskFromScriptMemory (0 to 7 set by the request functions) */

/* Work of a unit control task (FldUnit.thinkTask is its KwlnTask): the enemy task. */
typedef struct YUnitWork {
    Y_UNIT_WORK_FIELDS(u8 pad_0008;                  /* 0x0008 the enemy task keeps a byte state here (YUnitCtlWork.unk_08) */ u8 pad_0009[3];)
} YUnitWork;
typedef char YUnitWorkSizeCheck[(sizeof(YUnitWork) == 0x1264) ? 1 : -1];

/* Work of the party NPC think task (Y_Misc_CreateNpcThinkProcTask): the same layout with the hero model at 0x08. */
typedef struct YNpcThinkWork {
    Y_UNIT_WORK_FIELDS(ResrcModelChar* heroModel; /* 0x0008 */)
} YNpcThinkWork;
typedef char YNpcThinkWorkSizeCheck[(sizeof(YNpcThinkWork) == 0x1264) ? 1 : -1];
#undef Y_UNIT_WORK_FIELDS

extern s8 gYFollowersDispersed; /* 007ce6bc. 1 while the field followers (gFldUnitsPc[1..3]) are dispersed, the field order menu's 'spread out' action (Y_Misc_DisperseFollowers sets it, Y_Misc_GatherFollowers clears it) */
extern s8 gYFollowerQueue[3]; // 007ce6e8. Follower slot 1..3 indexes slot - 1; formation place 1..3, or zero if unassigned.
extern u8 gUnitCtlState[24]; // 0095c210
extern RwTexture* gSmapBackdropTexture; // 007ce6e0
extern s8 gYFollowerCombatOrder; /* default target check mode */
extern s8 gYFollowerFormation; /* follower formation byte (Y_Misc_SetFollowerFormation): 0 gather, 1 single file */
extern s16 gYEngagingEnemyRow; /* gFldUnitsEc row the engage mode holds, -1 when none */
extern s8 gYEngagingTargetPc; /* party member the engage mode targets */

/* Marker table at gSmapMarkers, stride 0x10. */
typedef struct YSmapMarker {
    u32 active;                 /* 0x00 */
    RwV3d position;             /* 0x04 */
} YSmapMarker;
extern YSmapMarker gSmapMarkers[]; // 0086be00

/* "y_lmap_model proc" work, allocated with RwCalloc(1, 4). */
typedef struct YLmapModelWork {
    s8 state;                   /* 0x00 */
    s8 modelIdx;                /* 0x01 index into gLmapModelsB */
    s8 destinationIdx;                  /* 0x02 */
    s8 highlightIdx;                  /* 0x03 index into gLmapModelsA */
} YLmapModelWork;

/* "lmap_model_move" work, allocated with RwCalloc(1, 2). */
typedef struct YLmapMoveWork {
    s8 state;                   /* 0x00 */
    u8 target;                  /* 0x01 */
} YLmapMoveWork;


/* fclCombineEffect.c: Velvet Room fusion effect player. A work struct drives a
 * loader (request list), a pool of display items and a queue of timed commands
 * taken from a script table. */

/* The packed 16-bit key of the fusion effect commands and items: the kind in the low byte, a sub index in the high byte. Retail
 * loads the whole key (lh) and each byte (lb) from memory, so the original had both views of the one halfword. */
typedef union FclCmbEffKey /* packed: lh .id at 0x41b63c; lb .kind at 0x41b640 (fclCmbEffRunScript) */ {
    s16 id;
    struct {
        s8 kind;
        s8 sub;
    };
} FclCmbEffKey;

/* The load requests' key: the same halfword, its bytes read unsigned (lbu). */
typedef union FclCmbEffRequestKey /* packed: lh .id at 0x417a14; lbu .kind at 0x417918 and .sub at 0x4179e8 (fclCmbEffUpdateLoad) */ {
    s16 id;
    struct {
        u8 kind;
        u8 sub;
    };
} FclCmbEffRequestKey;

/* One timed command of a script; 7 words. */
typedef struct FclCmbEffCmd {
    s32 startFrame;             /* 0x00 */
    FclCmbEffKey key;           /* 0x04 key of the item the command acts on; retail reads it as lh and its kind as lb in fclCmbEffRunScript */
    s16 handler;                /* 0x06 index of the update function */
    s32 duration;               /* 0x08 frames */
    union {
        s32 arg0;               /* 0x0c fixed point, divided by 0xffff */
        struct { s16 arg0Lo; s16 arg0Hi; };
    };
    union {
        s32 arg1;               /* 0x10 */
        struct { s16 arg1Lo; s16 arg1Hi; };
    };
    union {
        s32 arg2;               /* 0x14 */
        struct { s16 arg2Lo; s16 arg2Hi; };
    };
    u32 flags;                  /* 0x18 */
} FclCmbEffCmd;

typedef struct FclCmbEffScript {
    FclCmbEffCmd *cmds;         /* 0x00 */
    s32 cmdCount;               /* 0x04 */
} FclCmbEffScript;

/* A displayed object (model effect, mesh, panel or scene camera). */
typedef struct FclCmbEffItem {
    s16 flags;                  /* 0x00 bit0 visible, bits1..4 draw passes */
    FclCmbEffKey key;           /* 0x02 kind: 1 effect, 2 mesh, 3 model, 6 panel, 0x40 scene */
    s32 endFrame;               /* 0x04 */
    void *object;               /* 0x08 payload type by item->kind */
} FclCmbEffItem;

/* Pool of items plus the running frame counter, payload of an Nmlist manager. */
typedef struct FclCmbEffPool {
    NmlistManager *self;        /* 0x00 items live in this manager */
    NmlistManager *cmds;        /* 0x04 active command nodes */
    s32 frame;                  /* 0x08 */
    s32 cmdSpawned;             /* 0x0c */
    u32 flags;                  /* 0x10 bit0 finished, bit1 abort */
} FclCmbEffPool;

typedef struct FclCmbEffLoad {
    s32 phase;                  /* 0x00 */
    struct HCdvd *file;         /* 0x04 cdvd request */
    void *fileData;             /* 0x08 */
    struct HSfdAsyncEntry *stream; /* 0x0c async request for the mesh texture */
    void *model;                /* 0x10 */
    NmlistManager *requests;    /* 0x14 */
    u32 fileSize;               /* 0x18 */
} FclCmbEffLoad;

typedef struct FclCmbEffWork {
    s32 state;                  /* 0x00 */
    u32 flags;                  /* 0x04 bit0 playing, bit1 loading, bit2 running */
    KwlnTask *drawTask;         /* 0x08 fclCmbEffDraw */
    KwlnTask *draw3DTask;       /* 0x0c fclCmbEffDraw3D */
    KwlnTask *draw2DLowTask;    /* 0x10 fclCmbEffDraw2DLow */
    KwlnTask *drawSPTask;       /* 0x14 fclCmbEffDrawSP */
    u32 sceneHandle;            /* 0x18 */
    FclCombineSummary init;         /* 0x1c */
    FclCmbEffLoad *load;        /* 0x34 */
    RwFrame *cameraFrame;       /* 0x38 */
    FclCmbEffPool *pool;        /* 0x3c */
    NmlistManager *queue;       /* 0x40 requested script ids */
    const FclCmbEffScript *script; /* 0x44 */
    u8 pad_48[0x18];
} FclCmbEffWork;

/* Item kind 4: the panels of one fusion layout. */
typedef struct FclCmbEffPanelSet {
    u32 visibleMask;            /* 0x00 */
    s32 count;                  /* 0x04 */
    FclCmbEffItem *panel[6];    /* 0x08 */
} FclCmbEffPanelSet;

/* Layout panel owned by an item of kind 6. */
typedef struct FclCmbEffSprite {
    u8 pad_00[0x10];
    RtQuat rotation;            /* 0x10 */
} FclCmbEffSprite;

/* Scene resource of type 0x14 holding the event camera. */
typedef struct FclCmbEffCameraRes {
    Resrc base;                 /* 0x00 */
    s32 pad_0100;                /* 0x100 */
    f32 fov;                    /* 0x104 */
    RwMatrix *matrix;           /* 0x108 */
} FclCmbEffCameraRes;

/* Runtime state of one running command (0x70 bytes); fclCmbEffRunScript allocates
 * sizeof(FclCmbEffCmdNode) + sizeof(FclCmbEffCmd) (0x8c) and points `cmd` at the
 * trailing copy (`(FclCmbEffCmd *)(cmdNode + 1)`). */
typedef struct FclCmbEffCmdNode {
    FclCmbEffCmd *cmd;          /* 0x00 points at the trailing FclCmbEffCmd copy */
    FclCmbEffItem *item;        /* 0x04 */
    u32 (*update)();            /* 0x08 */
    s32 frame;                  /* 0x0c */
    s32 freeCamera;             /* 0x10 free-camera toggle of the debug camera command */
    /* 0x14..0x1f: 12-byte alignment padding for RwMatrix (16-byte aligned) */
    RwMatrix matrix;            /* 0x20 */
    RwV3d base;                 /* 0x60 */
    /* 0x6c..0x6f: 4-byte trailing struct padding -> sizeof == 0x70 */
} FclCmbEffCmdNode;

/* One file of the fusion effect load list (fclCmbEffInitLoad). */
typedef struct FclCmbEffLoadEntry {
    s16 id;                     /* 0x00 effect id, the key of nmListFindNodeById */
    const char *path;           /* 0x04 NULL for the ids that load nothing */
} FclCmbEffLoadEntry;

/* Fusion screen work read by the result panel builder mcPlayWindowPanelMotion: only the result stream (0x3ac) is used. */
typedef struct YFusionPanelWork {
    u8 pad_000[0x3ac];
    FclPanelStream *list;      /* 0x3ac */
} YFusionPanelWork;

/* Load request, payload of a node of FclCmbEffLoad.requests. */
typedef struct FclCmbEffRequest {
    FclCmbEffRequestKey key;    /* 0x00 item id: the kind in the low byte */
    u16 pad_02;
    const char *path;           /* 0x04 */
    char pathBuf[1];            /* 0x08 inline copy of the path */
} FclCmbEffRequest;

/* Mesh of textured quads. */
typedef struct FclCmbEffVertex {
    RwV3d pos;                  /* 0x00 */
    u8 color[4];                /* 0x0c */
    u8 pad_0010[0xc];             /* 0x10 */
    f32 u;                      /* 0x1c */
    f32 v;                      /* 0x20 */
} FclCmbEffVertex;

typedef struct FclCmbEffMesh {
    u32 flags;                  /* 0x00 bit0: place relative to the camera frame */
    FclCmbEffVertex *vertices;  /* 0x04 */
    s32 vertexCount;            /* 0x08 */
    RwTexture *texture;         /* 0x0c */
    RwMatrix *matrix;           /* 0x10 */
} FclCmbEffMesh;

/* Work of the marker task "y_staire_disp_proc", allocated with RwCalloc(1, 0x1c). */
typedef struct YMarkWork {
    s16 x;                      /* 0x00 */
    s16 y;                      /* 0x02 */
    f32 scale;                  /* 0x04 */
    union {
        RwV4d box;              /* 0x08 */
        struct {
            f32 boxX;           /* 0x08 */
            f32 boxY;           /* 0x0c */
            s32 width;          /* 0x10 sprite size, written by the draw proc */
            s32 height;         /* 0x14 */
        };
    };
    s8 shown;                   /* 0x18 1 once Y_Misc_SetStaireDispPosition gave the marker a position, 0 after the create and Y_Misc_HideStaireDisp: Y_Misc_UpdateStaireDispProcTask draws nothing while it is 0 */
    u8 pad_19[3];
} YMarkWork;

/* One 0x28-byte section of a floor's map file table, following the section count. */
typedef struct YSmapFloorEntry {
    s32 category;               /* 0x00 */
    u16 primary;                /* 0x04 */
    u16 secondary;              /* 0x06 */
    f32 width;                  /* 0x08 Width of the section's tile: Y_Misc_CreateSmapFloorTileSprites passes it as Y_Misc_CreateTmxDispExSizedProcTask's width (YSpriteWork.width) and divides it by the texture width for u1 */
    f32 height;                 /* 0x0c Height of the section's tile: passed as Y_Misc_CreateTmxDispExSizedProcTask's height (YSpriteWork.height) and divided by the texture height for v1 */
    f32 textureX;               /* 0x10 */
    f32 textureY;               /* 0x14 */
    f32 cursorRotation;         /* 0x18 */
    f32 originX;                /* 0x1c */
    u8 unused0020[4];                     // 0x0020. unused: filled whole by file-record, never read
    f32 originZ;                /* 0x24 */
} YSmapFloorEntry;
typedef struct YSmapFloor {
    s32 count;
    YSmapFloorEntry entry[24];
} YSmapFloor;
typedef char YSmapFloorSizeCheck[(sizeof(YSmapFloor) == 0x3c4) ? 1 : -1];
extern YSmapFloor* sSmapFloors; // 007ce2b0

/* One tile of the dungeon map: the sprite task drawing it. */
typedef struct YSmapTile {
    KwlnTask *task;             /* 0x00 */
    u8 unused0004;                        /* 0x0004. unused: written 0 by Y_Misc_CreateSmapCellTileSprites, never read */
    u8 pad_05[3];
} YSmapTile;

/* Work of the "y_smap draw proc" task, the Tartarus mini map (0xbb4 bytes). */
typedef struct YSmapDrawWork {
    s8 state;                   /* 0x000 */
    u8 pad_001[3];
    struct HCdvd *cdvd[9];      /* 0x004 file requests of the nine map textures */
    RwTexture *texture[9];      /* 0x028 */
    MaestroRenderNode *handle[4];        /* 0x04c */
    YSmapTile tile[16][16];     /* 0x05c: a 16x16 grid; the floor overlay uses the first row as linear slots */
    RwV2d scroll;              /* 0x85c */
    s8 visible;                 /* 0x864 1 shows the mini map: Y_Misc_SetSmapDrawVisible writes it (0 after the create); Y_Misc_UpdateSmapDrawProcTask hides every sprite while it is 0 */
    s8 useFixedPosition;        /* 0x865 */
    u8 pad_866[2];
    RwV3d position;             /* 0x868 */
    struct HSfdAsyncEntry *fileData[9]; /* 0x874 */
    KwlnTask *cursorTask;       /* 0x898 */
    YajimaVec2 cursorPos;       /* 0x89c */
    u8 pad_8a4[0x14];
    u32 pad_08b8;                /* 0x8b8 */
    u32 pad_08bc;                /* 0x8bc */
    YajimaVec2 partyPos[3];     /* 0x8c0 */
    s8 counter[15];             /* 0x8d8: five pulses per party slot */
    s8 delay[15];               /* 0x8e7 */
    s16 offsetX[15];            /* 0x8f6 */
    s16 offsetY[15];            /* 0x914 */
    s16 slotTimer[3];          /* 0x932 */
    s8 partyShown[3];           /* 0x938 per follower slot 1..3: cleared at the start of every Y_Misc_UpdateSmapDrawProcTask frame and set to 1 by Y_Misc_DrawSmapPartySymbol when the member's symbol lies inside the 126 pixel window; Y_Misc_DrawSmapPartySparkles reads it */
    u8 pad_93b;
    YajimaVec2 enemyPos[24];    /* 0x93c */
    s16 enemyPulseFrame;                /* 0x9fc */ // Provisional name: the name word 'enemyPulseFrame' (role read from the uses; no retail or traced witness of the values) | runev1 run, still open: the counter never ran
    u8 unused09fe;                        /* 0x09fe. unused: written 0 by Y_Misc_CreateSmapDrawProcTask, never read */
    u8 unused09ff;                        /* 0x09ff. unused: written 0 by Y_Misc_CreateSmapDrawProcTask, never read */
    YajimaVec2 objectPos[32];   /* 0xa00 */
    YajimaVec2 markerPos;       /* 0xb00 */
    s8 teleportColumn;                 /* 0xb08 */
    s8 teleportRow;                 /* 0xb09 */
    u8 unused0b0a;                        /* 0x0b0a. unused: written 1 by Y_Misc_CreateSmapDrawProcTask, never read */
    s8 stairsEntranceColumn;                 /* 0xb0b */
    s8 stairsEntranceRow;                 /* 0xb0c */
    u8 pad_b0d[3];
    RwV3d startPos;             /* 0xb10 only x and y are ever written (retail never stores z); readers pass it as RwV3d and use x and z */
    KwlnTask *markTask;         /* 0xb1c */
    KwlnTask* fillTask;         /* 0xb20. Box-fill task (Y_Misc_CreateBoxfillProcTask, type 2) */
    KwlnTask *markerTask;       /* 0xb24 */
    s8 visibleCells;                 /* 0xb28 */ // Provisional name: run: constant 7 at all 15 map creations (the code stores 7 at y_misc.c:2293 and scale = 126 / 7 = 18); the claim that 7 cells span the 126-pixel mini map window was not checked in a picture
    s8 scale;                   /* 0xb29 */
    s8 count;                   /* 0xb2a */
    u8 pad_b2b;
    YajimaVec2 tileOffset[10];  /* 0xb2c */
    s16 slot[10];               /* 0xb7c */
    s16 selected;               /* 0xb90 */
    u8 pad_b92[0x12];
    YajimaVec3 focusPosition;         /* 0xba4 */ // Provisional name: the name word 'focusPosition' (role read from the uses; no retail or traced witness of the values) | runev1 run, still open: which unit's position it takes
    u8 startColumn;             /* 0xbb0 */
    u8 startRow;                /* 0xbb1 */
    u8 pad_bb2[2];
} YSmapDrawWork;
typedef char YSmapDrawWorkSizeCheck[(sizeof(YSmapDrawWork) == 0xbb4) ? 1 : -1];

/* Work of the icon task "smap_symbol_dirp", allocated with RwCalloc(1, 0x150). */
typedef struct YIconWork {
    s8 state;                   /* 0x000 */
    u8 pad_001[3];
    HCdvd *handle;              /* 0x004 */
    RwTexture *texture;         /* 0x008 */
    u8 pad_00c[4];
    RwIm2DVertex vertex[4];     /* 0x010 */
    u8 pad_110[8];
    u32 unused0118;                       /* 0x0118. unused: written with the 4th creator argument (0x20 at both callers) by Y_StParts_CreateSmapSymbolDirpTask, never read */
    u32 unused011c;                       /* 0x011c. unused: written with the 5th creator argument (0x20 at both callers) by Y_StParts_CreateSmapSymbolDirpTask, never read */
    f32 x;                      /* 0x120 */
    f32 y;                      /* 0x124 */
    f32 depth;                /* 0x128 */ // Provisional name: the name word 'depth' (role read from the uses; no retail or traced witness of the values) | runev1 run, still open: other values
    u8 unused012c;                        /* 0x012c. unused: written by the setter Y_StParts_SetIconUnused012c (the cursor's selected floor entry), never read */
    u8 pad_12d[3];
    RwV2d unused0130;                     /* 0x0130. unused: written by the setter Y_StParts_SetIconUnused0130 (the map scroll), never read */
    f32 rotation;               /* 0x138 */
    f32 scaleX;                 /* 0x13c */
    f32 scaleY;                 /* 0x140 */
    ResrcModelChar *resource;   /* 0x144 */
    s8 visible;                 /* 0x148 1 draws the icon: Y_StParts_SetIconVisible writes it (0 after the create); the update task returns before drawing while it is 0 */
    u8 pad_149[7];
} YIconWork;

/* Work of the task "y_smap mask draw ", allocated with RwCalloc(1, 0x80). */
typedef struct YMarkerWork {
    s8 state;                   /* 0x00 */
    u8 pad_01[0x13];
    f32 position[2];            /* 0x14 */
    u8 pad_1c[0x30];
    MaestroRenderNode *sprite[4];        /* 0x4c */
    u8 pad_5c[0x20];
    u8 unused007c;                        /* 0x007c. unused: written arg / 2 by Y_Misc_CreateSmapMaskDrawTask, never read */
    u8 wide;                  /* 0x7d */
    u8 pad_7e[2];
} YMarkerWork;

/* One cell of the time-limit clock pulse table at 0x006b4b80: the sprite frame and its screen position. */
typedef struct YTimerPulseCell {
    s8 frame;                   /* 0x00 */
    s16 x;                      /* 0x02 */
    s16 y;                      /* 0x04 */
} YTimerPulseCell;

/* Work of the time-limit clock task created by Y_StParts_CreateTimeLimitDrawTask (0x60 bytes). */
typedef struct YTimerWork {
    MaestroBlobNode* handle;     /* 0x00 sprite set handle */
    s8 state;                   /* 0x04 */
    s8 startRequested;          /* 0x05 1 once Y_StParts_RequestTimeLimitStart asked the clock to start: it moves the task from state 2 (waiting) to the grow-in (3) and then the draw / countdown (4) */
    s16 pulseFrame;             /* 0x06 */
    u8 pad_08[2];
    s16 spriteVariant;          /* 0x0a */
    u8 pad_0c[0x36];
    s8 pulseIndex;              /* 0x42 digit cell being pulsed, 0..8 */
    s8 pulsePhase;              /* 0x43 frames since the last pulse step, drives the sine fade */
    s16 transitionFrame;        /* 0x44 */
    u8 pad_46[2];
    union {
        u32 scaleBits;             /* 0x48 */
        f32 scale;              /* 0x48 */
    };
    s8 frozen;                  /* 0x4c 1 holds the countdown: Y_TimeLimit_UpdateCountdown counts only while it is 0; the create sets it to 1, Y_TimeLimit_SetFrozen writes it (1 when an event starts, 0 when control returns) */
    u8 pad_4d[3];
    s32 seconds;                /* 0x50 */
    s8 digit[4];                /* 0x54 minute tens/ones, second tens/ones */
    s32 lastTickFrame;               /* 0x58 */ // Provisional name: the name 'stopTime' says stop; the word is the frame of the last one-second step, and the freeze code reuses it (the value is saved relative to it)
    s8 frozenElapsedFrames;                  /* 0x5c */ // Provisional name: the type is s8 (frames beyond 127 would wrap; the step is at 30 so it never does); depends on the role of lastTickFrame (itself a provisional name)
    s8 paused;                  /* 0x5d: pause state advancement */
    u8 pad_5e[2];
} YTimerWork;

typedef char YTimerWorkSizeCheck[(sizeof(YTimerWork) == 0x60) ? 1 : -1];

typedef struct YSpriteRect {
    f32 x;                      /* 0x00 */
    f32 y;                      /* 0x04 */
    s32 width;                  /* 0x08 */
    s32 height;                 /* 0x0c */
} YSpriteRect;

/* Three 16-bit counters per entry of YMapMemberWork.counter. */
typedef struct YMapCounter {
    s16 a;                      /* 0x00 */
    s16 b;                      /* 0x02 */
    s16 c;                      /* 0x04 */
} YMapCounter;

/* Six-byte record of YMapMemberWork.pair/hold/listPair: two progress counters and a halfword the init arms clear and nothing reads. */
typedef struct YMapPair6 {
    s16 a;                      /* 0x00 */
    s16 b;                      /* 0x02 */
    s16 c;                      /* 0x04 */
} YMapPair6;

/* YMapMemberWork.trio: two progress counters and the eased alpha of the highlighted row (stored, then reused by the sprite calls). */
typedef struct YMapTrio {
    s16 a;                      /* 0x00 */
    s16 b;                      /* 0x02 */
    s16 fade;                   /* 0x04 */
} YMapTrio;

/* YMapMemberWork.grow: progress counter, unused halfword and the per-row start delay counted down before the row animates. */
typedef struct YMapGrow {
    s16 a;                      /* 0x00 */
    s16 b;                      /* 0x02 */
    s16 delay;                  /* 0x04 */
} YMapGrow;

/* Work of the map member task created by Y_StParts_CreateStratumPartsProcTask (0x95c bytes, partial). */
typedef struct YMapMemberWork {
    s8 state;                   /* 0x000 */
    u8 pad_001[3];
    MaestroBlobNode* spriteSet; /* 0x004 */
    MaestroRenderNode *sprite[0x38];     /* 0x008 */
    MaestroBlobNode* spriteSet2; /* 0x0e8 */
    YMapCounter counter[0x38];  /* 0x0ec */
    KwlnTask *scriptTask;       /* 0x23c */
    struct HCdvd *file;         /* 0x240 */
    u32 scriptSize;             /* 0x244 */
    void *scriptMemory;         /* 0x248 */
    struct HCdvd *archive;      /* 0x24c */
    s8 mode;                 /* 0x250 */
    s8 reuseCfg;                 /* 0x251 */ // Provisional name: the name word 'reuseCfg' (role read from the uses; no retail or traced witness of the values) | runev1 run, still open: the non-zero (reuse) branch
    s8 exitFrameCount;                 /* 0x252 */
    s8 blockCount;                 /* 0x253 */
    s8 visibleSlotCount;                 /* 0x254 */ // Provisional name: what slotFlag 1 / 2 mean in the scripts is unnamed; blockCount counts the same slots but is forced to slotCount when that is 6, this counter is not | runev1 run, still open: what a flagged slot does (never occurred)
    u8 pad_255;
    s16 stateFrame;                /* 0x256 */
    s8 choiceMade;                 /* 0x258 */ // Provisional name: whether the 1 at 3546 follows a pad press (the route's presses are not logged at that flip)
    u8 unused0259;                        /* 0x0259. unused: written 0 by Y_StParts_CreateStratumPartsProcTask, never read */
    u8 pad_25a[0x1a];
    RwTexture *textureA[6];      /* 0x274 */
    KwlnTask *handle[6];        /* 0x28c sprite tasks of the member rows */
    YSpriteRect rect;           /* 0x2a4 */
    RwRGBA color[6];            /* 0x2b4 */
    YajimaVec2 pos[6];          /* 0x2cc */
    YSpriteRect size;           /* 0x2fc */
    f32 unused030c;                       /* 0x030c. unused: written 1.0f by Y_StParts_CreateStratumPartsProcTask, never read */
    u8 pad_310[0x2c];
    MaestroRenderNode *extra[6];         /* 0x33c */
    YMapPair6 pair[6];          /* 0x354 */
    s8 delay[6];                /* 0x378 */
    u8 pad_37e[2];
    struct HSfdAsyncEntry *request[13]; /* 0x380 */
    u8 pad_3b4[0x14];
    RwTexture *textureB[5];      /* 0x3c8 */
    KwlnTask *handle2[5];       /* 0x3dc */
    YSpriteRect rect2;          /* 0x3f0 */
    YajimaVec2 pos2;            /* 0x400 */
    RwRGBA color2[5];           /* 0x408 */
    u8 pad_41c[8];
    RwTexture *textureC[2];      /* 0x424 */
    KwlnTask *handle3[2];       /* 0x42c */
    u8 pad_434[0x10];
    RwRGBA color3[2];           /* 0x444 */
    YSpriteRect cursorRect[2];  /* 0x44c */
    YajimaVec2 pos3[2];         /* 0x46c */
    void *effect;               /* 0x47c title mesh (opTitleCreateMesh) */
    s32 frame;                  /* 0x480 */
    YMapTrio trio[3];           /* 0x484 */
    s8 trioDelay[3];            /* 0x496 */
    s8 markerFromBlock;                 /* 0x499 */
    s8 markerToBlock;                 /* 0x49a */
    s8 previousBlock;                 /* 0x49b */
    s8 previousFloor;                 /* 0x49c */
    u8 pad_49d[0xb];
    MaestroRenderNode *icon[4][6];       /* 0x4a8 */
    MaestroRenderNode *grid[6][3][12];   /* 0x508 */
    MaestroRenderNode *spriteA;          /* 0x868 */
    MaestroRenderNode *spriteB;          /* 0x86c */
    YMapPair6 hold[2];          /* 0x870 */
    YMapGrow grow[6];           /* 0x87c */
    KwlnTask* panelSprite;      /* 0x8a0 */
    YajimaVec2 panelPos;        /* 0x8a4 */
    YSpriteRect panelRect;      /* 0x8ac */
    YMapPair6 listPair[6];      /* 0x8bc */
    YajimaVec2 listPos[7];      /* 0x8e0 */
    s32 unused0918;                       /* 0x0918. unused: written 245 in the floor-list setup loop of Y_StParts_UpdateStratumPartsProcTask state 29, never read */
    s32 unused091c;                       /* 0x091c. unused: written 32 in the floor-list setup loop of Y_StParts_UpdateStratumPartsProcTask state 29, never read */
    u8 pad_920[0x18];
    s8 listDelay[6];            /* 0x938 */
    s8 cursor;                  /* 0x93e */
    s8 iconCount;               /* 0x93f */
    s8 listCount;               /* 0x940 */
    s8 scroll;                  /* 0x941 */
    u8 pad_942[2];
    RwV2d cursorPos;            /* 0x944 */
    u8 pad_94c[4];
    f32 scrollBarStep;                /* 0x950 */
    s16 pulse[2];               /* 0x954 */
    s16 pulseDelay[2];          /* 0x958 */
} YMapMemberWork;
typedef char YMapMemberWorkSizeCheck[(sizeof(YMapMemberWork) == 0x95c) ? 1 : -1];

/* Work of the effect spawn task created by Y_StParts_CreateEneDeadEffectProcTask (0x10 bytes). */
typedef struct YFxSpawnWork {
    s8 state;                   /* 0x00 */
    u8 pad_01[3];
    YVec3f position;            /* 0x04 */
} YFxSpawnWork;

/* Unit data pointed to by FldUnit.placement. */
typedef struct YUnitData {
    u8 pad_000[0x100];
    RwV3d position;             /* 0x100 */
    f32 facing;                /* 0x10c */
} YUnitData;


/* Entry of DAT_006b4ab0 (0x1c bytes per party slot): effect ranges and the cue the party NPC task starts. */
typedef struct YUnitFxConfig {
    f32 circleRadius;                 /* 0x00 */
    f32 sightDist;              /* 0x04 Sight distance: maxDist of FldEvent_HasLineOfSight and the radius of the sight cone K_Draw_SetCircleArc draws (rows hold 300 and 750) */
    f32 sightFov;               /* 0x08 Sight field of view in degrees: fov of FldEvent_HasLineOfSight and the angle of the cone K_Draw_SetCircleArc draws (rows hold 30 and 40) */
    f32 catchDistance;                 /* 0x0c close radius */
    s16 cueDelayFrames;         /* 0x10 Frames to wait before the cue starts: the delay of Y_StParts_CreateWaitTask(task, cueDelayFrames, cue), the cue (script procedure) is its third argument (rows hold 30) */
    s16 noticeWaitFrames;       /* 0x12 Frames to wait after the hero entered the notice zone: Y_StParts_CreateWaitTask(task, noticeWaitFrames, 0) in Y_StParts_CheckKyotoNpcNotice (rows hold 60) */
    s16 postIconWaitFrames;                 /* 0x14 */
    s16 turnFrames;                 /* 0x16 */
    s16 beatFrames;                 /* 0x18 */
    s16 pad_001a;                 /* 0x1a */
} YUnitFxConfig;

/* Entry of the unit radius table (gUnitRadiusTable). */
typedef struct YUnitRadius {
    f32 radius;                 /* 0x00 */
    f32 detectRadius;                 /* 0x04 */ // Provisional name: the meaning rests on callee arguments without parameter names: 'detect' is the reading of 'distance within which the target is noticed'
    f32 wanderSpeed;                 /* 0x08 */ // Provisional name: the name follows the callee's role (walk speed of a kind-0 point) and the steps it is used in; no unit of the value was recorded
    f32 chaseSpeed;                 /* 0x0c */ // Provisional name: as wanderSpeed: the name follows the callee's role (walk speed of a kind-0 point) and the pursuit steps
    f32 sightFov;               /* 0x10 Sight field of view: the fov argument of FldEvent_HasLineOfSight (it goes to K_FldEvent_IsPosWithinFov) */
    f32 sightDist;              /* 0x14 Sight distance: the maxDist argument of FldEvent_HasLineOfSight and of the nearby-unit searches (K_FldEvent_FindNearestVisibleEnemy / K_FldEvent_FindObjectWithinDist) */
    s32 waitMin;                /* 0x18 Shortest wait in frames between wander steps (waitMin + RpRandom() % (waitMax - waitMin), Y_StParts_UpdateEneWanderMode / Y_StParts_UpdateEneWanderModeOpenField) */
    s32 waitMax;                /* 0x1c Longest wait in frames between wander steps */
    u32 turnMode;               /* 0x20 Turn mode of the wander steps: K_FldFrame_SetMoveTurnMode(mover, turnMode), 0 turns at once, otherwise the frames the turn takes (k_fldFrame.c) */
    s32 alertDelayFrames;                 /* 0x24 */
    s32 chaseWaitFrames;                 /* 0x28 */
    u8 pad_2c[0x14];
} YUnitRadius;
extern YUnitRadius* gUnitRadiusTable; // 007ce290

/* Enemy modes dispatched by Y_StParts_UpdateEneThinkProcTask and
 * Y_StParts_UpdateEneThinkOpenField. These are distinct from YFollowerMode. */
typedef enum YEneMode {
    Y_ENE_MODE_PURSUIT = 3,
    Y_ENE_MODE_WANDER = 4,
    Y_ENE_MODE_ENGAGE = 5,
    Y_ENE_MODE_NONE = 6
} YEneMode;

/* Collision entry returned by K_FldEvent_FindObjectWithinDist for a unit body. */
/* Work of the unit control task "ene think proc" (0x1098 bytes, partial). */
typedef struct YUnitCtlWork {
    char state;             /* 0x00 */
    char unitIndex;         /* 0x01 */
    char mode;              /* 0x02 YEneMode; Y_StParts_SetEneMode writes it, saved as FldUnitSavedState.mode (the enemy kind is FldUnit.enemyKind). */
    char chaseState;            /* 0x03 Sub-state of the pursuit mode 3 (0 to 0x18; Y_StParts_UpdateEnePursuitMode): 2 to 6 and 7 to 11 are the two copies of the chase steps (Y_StParts_UpdateEneChaseStates / Y_StParts_UpdateEneChaseStatesAlt), 0x13 to 0x16 the route chase; Y_StParts_SetEneMode clears it (YUnitWork.unk_03 is the same byte) */
    char wanderState;           /* 0x04 Sub-state of the wander mode 4 (Y_StParts_UpdateEneWanderMode and its open field twin); Y_StParts_SetEneMode clears it (YUnitWork.unk_04 is the same byte) */
    char engageState;           /* 0x05 Sub-state of the engage mode 5 (Y_StParts_UpdateEneEngageMode); Y_StParts_SetEneMode clears it, Y_StParts_RequestEneEngageFollower sets it to 2 (YUnitWork.unk_05 is the same byte) */
    u8 pad_06;
    char alertTimer;            /* 0x07 */
    char chaseTimer;            /* 0x08 */
    u8 pad_09[3];
    KwlnTask *battleTask;       /* 0x0c encounter task started for this unit */
    KwlnTask *ctlTask;          /* 0x10 */
    KwlnTask *waitTask;         /* 0x14 Wait task of the pursuit step (Y_StParts_CreateWaitTask in Y_StParts_UpdateEnePursuitMode), tested with kwlnTaskExists */
    char targetPc;          /* 0x18 Party slot the enemy follows (index into gFldUnitsPc, set by the detectors and Y_StParts_UpdateEnePursuitMode; saved as FldUnitSavedState.targetPc) */
    u8 pad_19[3];
    YVec3f trackedPosition;     /* 0x1c last known position of the followed unit */
    YVec3f position;            /* 0x28 */
    YVec3f stairsBlockCellPosition;              /* 0x34 */
    char paused;            /* 0x40 Enemy think task paused: Y_StParts_UpdateEneThinkProcTask returns before any AI while 1 (set at the end of the create, Y_StParts_SetEnemiesPaused through the YUnitWork alias; saved as FldUnitSavedState.paused) */
    char detectDisabled;            /* 0x41 */
    u8 pad_42[2];
    f32 targetDistance;             /* 0x44 */ // Provisional name: the name word 'targetDistance' (role read from the uses; no retail or traced witness of the values)
    char unused0048;                      /* 0x0048. unused: written with gYFollowersDispersed by Y_StParts_UpdateEnePursuitMode state 12, never read */
    u8 pad_49[7];
    YVec3f goalPosition;              /* 0x50 */
    char goalCellX;             /* 0x5c the goal cell again, signed (Y_StParts_PickEneWanderDirection compares it with searchX) */
    char goalCellY;             /* 0x5d */
    u8 pad_5e[2];
    YVec3f wanderOrigin;              /* 0x60 */
    YVec3f wanderTarget;              /* 0x6c */
    u8 searchX;                 /* 0x78 path search: column of the cell being expanded */
    u8 searchY;                 /* 0x79 path search: its row */
    u8 pad_7a[0x10];
    char wanderDir;         /* 0x8a Wander direction Y_StParts_PickEneWanderDirection picked: 0 to 3 move along -z, -x, +z, +x, higher values half steps on both axes (Y_StParts_UpdateEneWanderMode switches on it) */
    u8 startX;                  /* 0x8b path search start column */
    u8 startY;                  /* 0x8c path search start row */
    u8 goalX;                   /* 0x8d */
    u8 goalY;                   /* 0x8e */
    u8 pad_8f[3];
    u16 wanderDistance;     /* 0x92 Free run length found in the wander direction (Y_StParts_PickEneWanderDirection), added to or subtracted from the x/z of the wander target */
    s32 queueHead;              /* 0x94 */
    YPathNode path[0x100];      /* 0x98 index y * 16 + x */
    s32 open[0x100];            /* 0x898 node indices of the open list */
    YPathPoint queue[0x100];    /* 0xc98 */
} YUnitCtlWork;

/* Work of the party loader task Y_StParts_UpdateKyotoNpcModeReadProcTask (one state byte). */
typedef struct YPartyLoadWork {
    s8 state;                   /* 0x00 */
} YPartyLoadWork;

/* One waypoint of the party NPC walk (YUnitFxWork.step). */
typedef struct YUnitFxStep {
    s32 pad_0000;                 /* 0x00 */
    RwV3d position;             /* 0x04 */
    u8 pad_10[8];
} YUnitFxStep;

/* YUnitFxWork.phase 8: the NPC stands by at its place while the others come (Y_StParts_AreOtherKyotoNpcsWaiting tests that all the other NPCs are in it, then everybody is released); a patrolling peer is put into it when another NPC notices the party. */
#define Y_KYOTO_NPC_PHASE_WAIT 8

/* Work of a party unit task (Y_StParts_CreateKyotoNpcThinkProcTask creates it, Y_StParts_UpdateKyotoNpcThinkProcTask runs it). */
typedef struct YUnitFxWork {
    s8 state;                   /* 0x000 */
    s8 unitIndex;               /* 0x001 */
    s8 slot;                    /* 0x002 */
    u8 pad_003;
    s16 counter;                /* 0x004 */
    s8 round;                  /* 0x006 */ // Provisional name: the name word 'round' (role read from the uses; no retail or traced witness of the values)
    s8 phase;                   /* 0x007 0 patrol, 1 cue or script wait, 2-7 inspect and restore path, 8 wait for peers while checking sight */
    s8 paused;                  /* 0x008 1 while the NPC is paused: Y_StParts_PauseKyotoNpcs / Y_StParts_ResumeKyotoNpcs write it through Y_StParts_SetKyotoNpcPaused; Y_StParts_UpdateKyotoNpcThinkProcTask returns while it is 1 */
    u8 pad_009[3];
    KwlnTask* scriptTask;       /* 0x00c */
    KwlnTask* waitTask;         /* 0x010 Wait task: written only with Y_StParts_CreateWaitTask or NULL; kwlnTaskExists on it gates each step of Y_StParts_UpdateKyotoNpcThinkProcTask */
    s8 waiting;                  /* 0x014 */
    u8 pad_015;
    s16 waitFrames;                 /* 0x016 */
    s16 queuedPointCount;                 /* 0x018 */ // Provisional name: nothing consumes the count (read-modify-write only): under the project ruling for write-only fields this could be spelled unused0018; kept as a name because the increment is a read of the field and the value counts something real
    RwV3d anchor;               /* 0x01c */
    s16 stepCount;              /* 0x028 */
    u8 pad_02a[2];
    YUnitFxStep step[0x30];     /* 0x02c */
    KwlnTask* fxHandle[2];      /* 0x4ac */
} YUnitFxWork;

/* Argument block the particle system passes to a draw callback. */
typedef struct YParticleArg {
    YajimaVec16 **vertices;     /* 0x00 */
    f32 x;                      /* 0x04 */
    f32 y;                      /* 0x08 */
    YMapMemberWork *context;    /* 0x0c */
    s32 index;                  /* 0x10 */
} YParticleArg;

/* Work of the effect-cue task created by Y_StParts_CreateWaitTask (0xc bytes). */
typedef struct YCueWork {
    s16 delayFrames;            /* 0x00 Frames to wait before the cue starts: Y_StParts_UpdateWaitTask counts timer up to it, then starts script procedure arg */
    s16 timer;                  /* 0x02 */
    s16 arg;                    /* 0x04 */
    u8 pad_06[2];
    u32 handle;                 /* 0x08 started cue */
} YCueWork;

/* Rectangle copied into a YSpriteWork; the last two fields are pixel sizes. */
/* Work of the screen sprite task created by Y_Misc_CreateTmxDispProcTask/830/a10/bf0 (400 bytes). */
typedef struct YSpriteWork {
    s8 state;                   /* 0x000 */
    u8 pad_001[0xf];
    YajimaVec16 vertex[4];      /* 0x010 immediate-mode quad */
    YajimaColor color[4];       /* 0x110 vertex colours */
    YSpriteRect rect;           /* 0x120 */
    f32 depth;                  /* 0x130 */
    YajimaVec2 position;        /* 0x134 */
    RwTexture *texture;         /* 0x13c */
    s8 flip;                 /* 0x140 */ // Provisional name: the name word 'flip' (role read from the uses; no retail or traced witness of the values) | runev1 run, still open: mirror versus rotate and which of 1 / 2 / 3 is which
    s8 blend;                   /* 0x141 */
    u8 pad_142[2];
    f32 unused0144;                       /* 0x0144. unused: written (1 / texture width) * rect width by Y_Misc_CreateTmxDispExProcTask / ...AutoPriority, never read */
    f32 unused0148;                       /* 0x0148. unused: written (1 / texture height) * rect height by Y_Misc_CreateTmxDispExProcTask / ...AutoPriority, never read */
    f32 scale;                /* 0x14c */ // Provisional name: the name word 'scale' (role read from the uses; no retail or traced witness of the values) | runev1 run, still open: non-unit scales
    s8 hidden;                  /* 0x150 1 hides the sprite: Y_Misc_SetTmxDispHidden writes it (Y_Misc_CreateTmxDispProcTask and Y_Misc_CreateTmxDispExSizedProcTask start it at 1, the other two creators at 0); the update task returns before drawing while it is 1 */
    u8 pad_151[3];
    YajimaVec2 vertexOffset[4]; /* 0x154 */
    f32 u1;                     /* 0x174 Right texture coordinate u of the quad (vertices 1 and 3, lane[4]); the sheet cell or Y_Misc_CreateTmxDispExSizedProcTask's u1 argument */
    f32 v1;                     /* 0x178 Bottom texture coordinate v (vertices 2 and 3, lane[5]); Y_Misc_CreateTmxDispExSizedProcTask's v1 argument */
    f32 u0;                     /* 0x17c Left texture coordinate u (vertices 0 and 2, lane[4]); the creators set 1/64 or 1/32 */
    f32 v0;                     /* 0x180 Top texture coordinate v (vertices 0 and 1, lane[5]) */
    f32 width;                  /* 0x184 Quad width in pixels of the explicit-size path (vertex x = position.x + width; Y_Misc_CreateTmxDispExSizedProcTask's width); rect.width is the other path */
    f32 height;                 /* 0x188 Quad height in pixels of the explicit-size path (vertex y = position.y + height) */
    s8 renderMode;                 /* 0x18c */
    u8 pad_18d[3];
} YSpriteWork;

/* Work of the task created by Y_Misc_CreateTreasureFreeProcTask (0xc bytes). */
typedef struct YArgTaskWork {
    s8 state;                   /* 0x00 */
    u8 pad_01[3];
    ResrcModelChar* resource;   /* 0x04 */
    void *arg;                  /* 0x08 object the task watches */
} YArgTaskWork;

/* Character data passed to the unit effect task. */
typedef struct YUnitActorData {
    u8 pad_00[8];
    u16 resourceId;             /* 0x08 */
} YUnitActorData;

/* Work of the map frame task Y_Misc_UpdateSmapMaskDrawTask (0x80 bytes): four border sprites around a box. */
typedef struct YMapFrameWork {
    s8 state;                   /* 0x00 */
    u8 pad_01[3];
    KwlnTask* sprite[4];        /* 0x04 */
    YajimaVec2 origin;          /* 0x14 */
    YSpriteRect rect[4];        /* 0x1c */
    YajimaVec2 position[4];     /* 0x5c */
    u8 pad_7c;
    s8 wide;                    /* 0x7d full-screen layout */
    u8 pad_7e[2];
} YMapFrameWork;

/* Map-screen state bytes shared by y_misc.c, y_stparts.c and y_timeLimit.c; signed in retail (lb). */
extern s8 gYSmapStairsFound;
extern s8 gYSmapEscapeFound;
extern s8 gYSmapStairsUnusedFlag;
extern s8 gSmapDrawReady; /* 007ce6dc. 1 once the mini map draw task has built its sprites (Y_Misc_UpdateSmapDrawProcTask), cleared when it is destroyed; Y_Misc_IsSmapDrawReady returns it */

extern YStratumCfg* gYStratumCfg;
extern YScrCmdState* gYScrCmdState; /* filled by the Yajima script commands; freed by Y_Misc_FreeScrCmdState; defined in y_misc.c */
extern s8 gYLmapQuitRequest; /* set by Y_Misc_ScrCmd_LMAP_REQUEST_QUIT, cleared by Y_Misc_ScrCmd_LMAP_SET_AVAILABLE_PLACES; read by the y_lmap proc (y_misc.c defines it) */
extern KwlnTask* gYTimerTask; /* the "y_TimeLimit draw" task (Y_StParts_CreateTimeLimitDrawTask); defined in y_misc.c */

/* First step away from an occupied cell. These ordinals differ from the eight-way wander directions. */
enum YEneEscapeStep {
    Y_ENE_ESCAPE_STEP_LEFT = 2,
    Y_ENE_ESCAPE_STEP_RIGHT = 3,
    Y_ENE_ESCAPE_STEP_DOWN = 4,
};

/* Eight-way wander choices, shared by the grid and open-field movers. */
enum YEneWanderDirection {
    Y_ENE_WANDER_DOWN = 2,
    Y_ENE_WANDER_RIGHT = 3,
    Y_ENE_WANDER_UP_RIGHT = 4,
    Y_ENE_WANDER_DOWN_RIGHT = 5,
    Y_ENE_WANDER_UP_LEFT = 6,
    Y_ENE_WANDER_DOWN_LEFT = 7,
};

/* Patrol slots, not PcIds. */
enum YKyotoNpcSlot {
    Y_KYOTO_SLOT_FUUKA = 2,
    Y_KYOTO_SLOT_AIGIS = 3,
};

/* Geometry and UV selection for the sprite draw path. */
enum YSpriteGeometry {
    Y_SPRITE_GEOM_RECT_FULL_UV = 2, // Provisional name: No independent producer distinguishes these geometry variants yet.
    Y_SPRITE_GEOM_SIZE_PARTIAL_UV = 3, // Provisional name: No independent producer distinguishes these geometry variants yet.
    Y_SPRITE_GEOM_SCANLINES = 4, // Provisional name: No independent producer distinguishes these geometry variants yet.
};

/* YLmapModelWork.state. */
enum YLmapModelState {
    Y_LMAP_MODEL_READY = 2,
    Y_LMAP_MODEL_DRAW_HIGHLIGHT_ONLY = 3, // Provisional name: The identity and exclusivity of the highlighted vs destination draw layer need separate confirmation.
    Y_LMAP_MODEL_DRAW_DESTINATION_ONLY = 4, // Provisional name: The identity and exclusivity of the highlighted vs destination draw layer need separate confirmation.
};

/* YMapMemberWork.state. */
enum YStratumState {
    Y_STRATUM_START_CONFIG_SCRIPT = 2,
    Y_STRATUM_WAIT_CONFIG_SCRIPT = 3,
    Y_STRATUM_LOAD_TERMINAL = 4,
    Y_STRATUM_CREATE_TERMINAL_SPRITES = 5,
    Y_STRATUM_LOAD_BLOCK = 6,
    Y_STRATUM_WAIT_BLOCK = 7,
    Y_STRATUM_LOAD_FONT = 8,
    Y_STRATUM_WAIT_FONT = 9,
    Y_STRATUM_ADVANCE_TO_TEXTURE_REQUESTS = 10,
    Y_STRATUM_REQUEST_TEXTURES = 11,
    Y_STRATUM_TAKE_TILE1 = 12,
    Y_STRATUM_TAKE_TILE2 = 13,
    Y_STRATUM_TAKE_TILE3 = 14,
    Y_STRATUM_TAKE_TILE4 = 15,
    Y_STRATUM_TAKE_TILE5 = 16,
    Y_STRATUM_TAKE_TILE6 = 17,
    Y_STRATUM_TAKE_TILE1U = 18,
    Y_STRATUM_TAKE_TILE2U = 19,
    Y_STRATUM_TAKE_TILE3U = 20,
    Y_STRATUM_TAKE_TILE4U = 21,
    Y_STRATUM_TAKE_TILE5U = 22,
    Y_STRATUM_TAKE_BG1 = 23,
    Y_STRATUM_TAKE_F_TAR1 = 24,
    Y_STRATUM_CREATE_TMX_TASKS = 26,
    Y_STRATUM_LAYOUT_BLOCK_TEXTURES = 27,
    Y_STRATUM_WAIT_FADE = 28, // Reusing the configuration bypasses the wait.
    Y_STRATUM_SETUP_SCREEN = 29,
    Y_STRATUM_PANEL_ENTER = 31,
    Y_STRATUM_NEW_BLOCK_ENTER = 32,
    Y_STRATUM_NEW_FIRST_BLOCK_ENTER = 33, // First-block variant of the new-block display (previousBlock == 1).
    Y_STRATUM_SHOW_FLOOR_LIST = 34,
    Y_STRATUM_FLOOR_SELECTION = 35,
    Y_STRATUM_RESET_PANEL_TRIO = 36,
    Y_STRATUM_PANEL_BLOCK_TRANSITION = 37,
    Y_STRATUM_PANEL_EXIT = 38,
    Y_STRATUM_NEW_BLOCK_REVEAL = 39,
    Y_STRATUM_NEW_BLOCK_EXIT = 40,
    Y_STRATUM_NEW_FIRST_BLOCK_REVEAL = 41,
    Y_STRATUM_NEW_FIRST_BLOCK_EXIT = 42,
    Y_STRATUM_RESET_LIST_TRIO = 43,
    Y_STRATUM_FADE_FLOOR_LIST = 44,
    Y_STRATUM_START_ENTRY_SCRIPT = 45,
    Y_STRATUM_FADE_OUT = 46, // Provisional name: The mapping between this screen transition and the panel, floor list or first/new block branch is not independently confirmed.
    Y_STRATUM_WAIT_FADE_STOP = 47,
    Y_STRATUM_DELAY_STOP = 48,
};

/* YNpcThinkWork.followState. */
enum YFollowState {
    Y_FOLLOW_READ_ROUTE_CELL = 3,
    Y_FOLLOW_QUEUE_ROUTE_POINT = 4,
    Y_FOLLOW_CHECK_ROUTE_END = 5,
    Y_FOLLOW_WAIT_FINAL_MOVE = 6,
    Y_FOLLOW_GATHER_SETUP = 7,
    Y_FOLLOW_GATHER_CHECK = 8,
    Y_FOLLOW_GATHER_MOVE = 9,
    Y_FOLLOW_FILE_SETUP = 10,
    Y_FOLLOW_FILE_CHECK = 11,
    Y_FOLLOW_FILE_MOVE = 12,
    Y_FOLLOW_APPROACH_NEAREST_MARKER = 13,
    Y_FOLLOW_SELECT_NEXT_MARKER = 14,
    Y_FOLLOW_WAIT_MARKER_MOVE = 15,
};

/* YPartyLoadWork.state. */
enum YKyotoLoadState {
    Y_KYOTO_LOAD_SETUP_YUKARI = 2,
    Y_KYOTO_LOAD_CREATE_MITSURU = 3,
    Y_KYOTO_LOAD_SETUP_MITSURU = 4,
    Y_KYOTO_LOAD_CREATE_FUUKA = 5,
    Y_KYOTO_LOAD_SETUP_FUUKA = 6,
    Y_KYOTO_LOAD_CREATE_AIGIS = 7,
    Y_KYOTO_LOAD_SETUP_AIGIS = 8,
    Y_KYOTO_LOAD_STOP = 9,
};

/* YSmapDrawWork.state. */
enum YSmapDrawState {
    Y_SMAP_CREATE_CELL_MASK = 2,
    Y_SMAP_TAKE_TEXTURE_0 = 3, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_TAKE_TEXTURE_1 = 4, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_TAKE_TEXTURE_2 = 5, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_TAKE_TEXTURE_3 = 6, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_TAKE_TEXTURE_4 = 7, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_TAKE_TEXTURE_5 = 8, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_TAKE_TEXTURE_6 = 9, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_TAKE_TEXTURE_7 = 10, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_TAKE_TEXTURE_8 = 11, // Provisional name: The texture index is visible, but this sequential legacy read chain has no verified incoming path.
    Y_SMAP_CREATE_FILL_AND_MASK = 12,
    Y_SMAP_CREATE_CELL_SPRITES = 13,
    Y_SMAP_DRAW_CELLS = 14,
    Y_SMAP_REQUEST_FLOOR_FILES = 15,
    Y_SMAP_LOAD_FLOOR_TEXTURES = 16,
    Y_SMAP_CREATE_FLOOR_SPRITES = 17,
    Y_SMAP_DRAW_FLOOR = 18,
    Y_SMAP_STOP = 19,
};

/* The time-limit task stops immediately in FINISHED; y_timeLimit.c can set it directly. */
enum YTimeLimitState {
    Y_TIME_LIMIT_STATE_WAIT_START = 2,
    Y_TIME_LIMIT_STATE_GROW = 3,
    Y_TIME_LIMIT_STATE_COUNTDOWN = 4,
    Y_TIME_LIMIT_STATE_SHRINK = 5, // Provisional name: A scale reduction is visible; its live teardown request and relationship to completion are unproven.
    Y_TIME_LIMIT_STATE_FINISHED = 6,
};

/* YUnitCtlWork.chaseState. */
enum YEneChaseState {
    Y_ENE_CHASE_DIRECT_PLAN = 2,
    Y_ENE_CHASE_DIRECT_TRACK = 3,
    Y_ENE_CHASE_RADIUS_PLAN = 4,
    Y_ENE_CHASE_RADIUS_TRACK = 5,
    Y_ENE_CHASE_ALT_DIRECT_PLAN = 7, // Provisional name: The distinction between route, radius and alternate pursuit stages is inferred from control flow, not observed across target changes.
    Y_ENE_CHASE_ALT_DIRECT_TRACK = 8, // Provisional name: The distinction between route, radius and alternate pursuit stages is inferred from control flow, not observed across target changes.
    Y_ENE_CHASE_ALT_RADIUS_PLAN = 9, // Provisional name: The distinction between route, radius and alternate pursuit stages is inferred from control flow, not observed across target changes.
    Y_ENE_CHASE_ALT_RADIUS_TRACK = 10, // Provisional name: The distinction between route, radius and alternate pursuit stages is inferred from control flow, not observed across target changes.
    Y_ENE_CHASE_BEGIN_CELL_ROUTE = 12,
    Y_ENE_CHASE_READ_ROUTE_CELL = 13,
    Y_ENE_CHASE_QUEUE_ROUTE_POINT = 14,
    Y_ENE_CHASE_WAIT_ROUTE = 15,
    Y_ENE_CHASE_HOLD = 16, // Provisional name: State 16 is entered as the death effect starts; whether it is a deliberate hold or a dead-end is unknown.
    Y_ENE_CHASE_PLAN_RETURN = 17, // Provisional name: The distinction between route, radius and alternate pursuit stages is inferred from control flow, not observed across target changes.
    Y_ENE_CHASE_FIND_ACTIVE_PC = 18,
    Y_ENE_CHASE_PLAN_TARGET_ROUTE = 19,
    Y_ENE_CHASE_READ_TARGET_ROUTE = 20,
    Y_ENE_CHASE_QUEUE_TARGET_STEP = 21,
    Y_ENE_CHASE_CHECK_TARGET_ROUTE_END = 22,
    Y_ENE_CHASE_WAIT_TASK = 23, // Provisional name: The distinction between route, radius and alternate pursuit stages is inferred from control flow, not observed across target changes.
    Y_ENE_CHASE_STEP_AROUND_TARGET = 24,
    Y_ENE_CHASE_WAIT_WANDER_RESET = 25,
};

/* Grid route states. The open-field callback has empty labels for these slots. */
enum YEneWanderState {
    Y_ENE_WANDER_STEP_TARGET_OR_OPEN_MOVE = 2, // Provisional name: The local step has variant-specific behavior. A single interpretation across grid and open-field movement is unconfirmed.
    Y_ENE_WANDER_STEP_GRID_QUEUE_MOVE = 3,
    Y_ENE_WANDER_STEP_GRID_WAIT = 4,
    Y_ENE_WANDER_STEP_GRID_PLAN_OR_OPEN_QUEUE = 5, // Provisional name: The local step has variant-specific behavior. A single interpretation across grid and open-field movement is unconfirmed.
    Y_ENE_WANDER_STEP_GRID_READ_OR_OPEN_WAIT = 6, // Provisional name: The local step has variant-specific behavior. A single interpretation across grid and open-field movement is unconfirmed.
    Y_ENE_WANDER_STEP_GRID_QUEUE_POINT = 7,
    Y_ENE_WANDER_STEP_GRID_WAIT_ROUTE = 8,
    Y_ENE_WANDER_STEP_OPEN_ALERT_DELAY = 9, // Provisional name: The local step has variant-specific behavior. A single interpretation across grid and open-field movement is unconfirmed.
};

/* YUnitFxWork.phase. */
enum YKyotoNpcPhase {
    Y_KYOTO_NPC_PHASE_TURN_TO_ANCHOR = 2,
    Y_KYOTO_NPC_PHASE_WAIT_TURN = 3,
    Y_KYOTO_NPC_PHASE_SHOW_ICON = 4,
    Y_KYOTO_NPC_PHASE_WAIT_ICON_BEAT = 5,
    Y_KYOTO_NPC_PHASE_TURN_BACK = 6, // Provisional name: The slot-dependent turn target may be a resource rather than the old patrol heading.
    Y_KYOTO_NPC_PHASE_RESTORE_PATH = 7,
};

/* YUnitFxWork.state. */
enum YKyotoNpcState {
    Y_KYOTO_NPC_PATROL_POINTS = 2,
    Y_KYOTO_NPC_START_ROUND_SCRIPT = 3,
    Y_KYOTO_NPC_WAIT_SCRIPT = 4, // Provisional name: The script wait and two inactive patrol cases lack a verified lifetime for intermediate versus final rounds.
    Y_KYOTO_NPC_SCRIPT_HOLD = 5, // Provisional name: The script wait and two inactive patrol cases lack a verified lifetime for intermediate versus final rounds.
    Y_KYOTO_NPC_SEARCH_ENDED = 6, // Provisional name: The script wait and two inactive patrol cases lack a verified lifetime for intermediate versus final rounds.
};

/* YUnitWork.exploreState. */
enum YExploreState {
    Y_EXPLORE_STEP_SET_CELL_TARGET = 2,
    Y_EXPLORE_STEP_QUEUE_CELL_MOVE = 3,
    Y_EXPLORE_STEP_PICK_LEAST_VISITED = 4, // Provisional name: The least-visited picking routine is itself provisional; blocked-neighbor and tie handling are unconfirmed.
    Y_EXPLORE_STEP_WAIT_MOVES = 5,
    Y_EXPLORE_STEP_APPROACH_OBJECT = 6,
    Y_EXPLORE_STEP_HANDLE_CHEST = 7,
    Y_EXPLORE_STEP_WAIT_TREASURE_FREE = 8,
};

/* Order of direction checks in follower exploration. The low bit swaps the side preference. */
enum YExplorePreference {
    Y_EXPLORE_LEFT_HAND = 0, // Provisional name: The policy is inferred from the picker rather than observed on a route.
    Y_EXPLORE_RIGHT_HAND = 1, // Provisional name: The policy is inferred from the picker rather than observed on a route.
    Y_EXPLORE_STRAIGHT_THEN_RIGHT = 2,
    Y_EXPLORE_STRAIGHT_THEN_LEFT = 3,
};

/* YUnitWork.soloBattleState. */
enum YSoloBattleState {
    Y_SOLO_START_OR_JOIN = 2,
    Y_SOLO_WAIT_BATTLE = 3,
    Y_SOLO_REPORT_CONDITION = 4,
    Y_SOLO_FIND_EXISTING_BATTLE = 5,
    Y_SOLO_WAIT_EXISTING_BATTLE = 6,
};

/* YSmapMarker.active selects a marker, not just a visibility bit. */
typedef enum YSmapMarkerKind
{
    Y_SMAP_MARKER_ENEMY = 2,
    Y_SMAP_MARKER_TREASURE_CHEST = 3,
    Y_SMAP_MARKER_TELEPORT_POINT = 4,
} YSmapMarkerKind;

#endif
