#include "h_pad.h"
#include "Camp/campIds.h"
#include "GameIds/equipTypes.h"
#include "h_cutin.h"
#include "include_asm.h"
#include "h_sfd_async.h"
#include "h_perefect2.h"
/* PHYSICAL LINK ORDER: SOLVED. This file is sorted into retail address order,
 * completing physical link order across all 178 first-party files, and it cost
 * nothing: 168 MATCH / 113 NONMATCHING before and after, with every function's
 * (status, object_size, normalized_diff, window) identical to the pre-sort
 * baseline.
 *
 * It had been written off on the grounds that a fully ordered candidate
 * measured 98 metric diffs (168 MATCH -> 127 + 41 MISMATCH), i.e. that ordering
 * cost 41 matches. That was WRONG, and the error is worth remembering:
 * reordering cannot change a function's codegen by itself. It changes bytes
 * only when the function's DECLARATION AND PRAGMA ENVIRONMENT moves out from
 * under it. Each of those 41 named one specific piece of context the merge had
 * failed to carry. A zero-loss ordering had to exist, because retail's own
 * source compiled in this order and produced these bytes.
 *
 * Reached in five verified increments, each applied only after measuring zero
 * metric change against the ORIGINAL pre-sort baseline. Blocks out of place,
 * counted as n minus longest-increasing-subsequence:
 *     64 -> 31   persona tail merge
 *        -> 25   persona cluster 0x00124E00..0x00125D70
 *        -> 13   equipment tail 0x0012C430..0x00131090
 *        -> 12   0x00133900 into slot
 *        ->  0   0x0014ED20, plus the menu preamble and the eleven-function
 *                tail 0x00154970..0x001599F0
 *
 * Context defects found and fixed along the way, all of the same species:
 *   - a moved cluster inheriting a preceding `opt_propagation off`, corrected
 *     with a scoped push / reset / pop so each function keeps its own state;
 *   - RpSkyRenderStateSet macro collisions after the moved persona band;
 *   - an `opt_common_subs off` sitting before the persona aliases, which broke
 *     h_campStatusDrawPersona and h_campStatusDrawPersonaLevel until moved before FUN_001230C0;
 *   - a global h_campDrawSpriteNumber prototype that would have leaked into and altered
 *     h_campDrawFrStatusChangeListRecord, avoided with an equipment-local alias;
 *   - the mid-file Camp/_h_camp_persona.h include, which contributes guarded
 *     Utils/status includes, a KwlnTask forward declaration, CampPersonaDrawParams
 *     and six typed prototypes. Hoisting it naively clashes on the
 *     h_campStatusDrawPersonaSteady versus raw equipment h_campStatusDrawPersonaSteady signatures; a narrow
 *     macro fence around the hoisted include is what makes it zero-loss.
 *
 * Metric note for anyone re-checking: m_tu_order's `inversions` counts only
 * ADJACENT descents and read 2 for this file while 64 blocks were genuinely
 * misplaced. Score sortedness with n - LIS over scan_markers, and confirm
 * extents() resolves all 281 markers - it silently drops any block it cannot
 * parse, which is how a misplaced K&R function stayed hidden in h_maestro.c.
 *
 * Standing rule: never commit an ordering that costs a match. Order and matches
 * are both required for a byte-identical link, so a candidate trading one for
 * the other is wrong and must be fixed, not shipped. */
#include "Camp/h_camp.h"
#include "Main/Game/game_support.h"
#include "Main/Battle/Data/datPersona.h"
#include "uttmx.h"
#include "frTagTable.h"
#include "Kosaka/Field/k_dungeon.h"
#include "fr_font_internal.h"
#include "nmMesWindow.h"
#include "nmCmdList.h"
#include "pcId.h"
#include "g_flags.h"
#include "datCalendar.h"
#include "Camp/DrawTransition.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "h_cdvdFiles.h"
extern int sprintf(char* buffer, const char* format, ...);
#include "Camp/_h_camp_status.h"
#include "Camp/_h_camp_imports.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/g_data.h"
#include "Main/datSkill.h"
/* Skill functions of g_data_2.c (Main/datSkill.h has the definitions' forms, which this unit does not include: a skill id is a u16 parameter).
 * datApplyPcSkill / datCanPcSkillTakeEffect take the u16 id of their definitions. _h_camp_comu.c's h_campItemUseSelectedOnTarget passes `card->skillId`, a u32 word of the skill card
 * (DatCalcSkillCard, 0x08): the narrowing to the u16 parameter is a conversion node, so retail loads it ahead of the constant arguments
 * (`lhu $a2, 8($s0)` at 0x13bec0), and h_campSkillUseSelectedOnTarget narrows its u32 id at every call (`andi $a2, $s0, 0xFFFF`). With a u16 card field neither gets
 * a conversion and the first needed the wide parameter instead (F.30). */
s16 datGetSkillAttrKind(u16 skillId);
s32 datIsSkillUsableInCamp(u16 skillId);
s32 datGetPcSkillUsability(s16 player, u16 id);
s32 datApplyPcSkill(s16 player, s16 sourcePlayer, u16 skillId, u32 extra);
s32 datCanPcSkillTakeEffect(s16 player, s16 sourcePlayer, u16 skillId, u32 extra);
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datPersona.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "h_uttmx_types.h"
#include "rw/rwcore.h"
#include "rw/rwTextureInternal.h"
#include "rw/rwplcore.h"
#include "Camp/_h_camp_persona.h"
#include "h_snd.h"
typedef int bool;
extern void h_campDrawSpriteNumber(void* atlas, s32 baseTile, CampVec2 position, s32 depth, u8 red, u8 green, u8 blue, s32 alpha, s32 value, s32 digits);
extern void* datGetSkillCardRecord(s16 itemId);
extern u8 datPersonaSetEquippedHeroPersona(s16 heroPersonaIdx);
extern KwlnTask* h_campFrStatusCreateFrStatusFlashDrawTask(KwlnTask* parent, u32 priority);
extern s32 h_campFrStatusIsFlashDrawLoaded(KwlnTask* task);
extern u32 FUN_0012ac60(f32 depth, RwV2d position, void* personaData, s32 alpha);
extern u32 FUN_0012a560(f32 depth, RwV2d position, void* personaData, s32 frame);
extern u32 FUN_00129b30(f32 depth, RwV2d position, void* persona, s32 frame);
extern u32 h_campRequestPersonaKaniTransition(KwlnTask* task, u32 command);
extern void H_Pad_StopRumble(void);



extern KwlnTask* h_campCreatePcKaniControlTask(KwlnTask* parent);
KwlnTask* h_campPersonaCreateKaniControlTask(KwlnTask* parent, DatPersonaWork* persona);
KwlnTask* h_campEquipCreateSoubi1DrawTask(KwlnTask* parent, u32 priority, CampVec2 position, u16 mode, f32 unused);
KwlnTask* h_campStatusCreatePcStatusRootTask(KwlnTask* parent, u32 priority, s16 command);
KwlnTask* h_campStatusCreatePersonaDrawTask(KwlnTask* parent, u32 priority, CampVec2 position, u16 mode);
KwlnTask* h_campSystemCreateMenuDrawTask(KwlnTask* parent, u32 priority);
KwlnTask* h_campCreateNewItemTask(KwlnTask* parent, u32 priority);
KwlnTask* h_campSkillCreateSkillDrawTask(KwlnTask* parent, u32 priority);

/* The root dispatcher passes the origin aggregate in a2 at 0011a55c. */
extern KwlnTask* h_campComuCreateDrawTask(KwlnTask* parent, u32 priority, CampVec2 unusedOrigin);
extern void func_001958a0(void* source, KwlnTask* destination);
extern void func_001957b0(KwlnTask* source, KwlnTask* destination);

/* One name per level 1..6; the seventh slot repeats the sixth. Retail indexes these with `level - 1`. */
static const char* sCourageLevels[7] = {
    "Timid", "Ordinary", "Determined", "Tough", "Fearless", "Badass", "Badass"
};
static const char* sCharmLevels[7] = {
    "Plain", "Unpolished", "Confident", "Smooth", "Popular", "Charismatic", "Charismatic"
};
static const char* sAcademicLevels[7] = {
    "Slacker", "Average", "Above Average", "Smart", "Intelligent", "Genius", "Genius"
};

static KwlnTask* sCampPersonaControlTask;
static KwlnTask* sCampMenuTask;
static KwlnTask* sCampRootDrawTask;
static KwlnTask* sCampPanelTransitionTask;
static KwlnTask* sCampKaniControlTask;
static s32 sCampSelectedEntry;
static KwlnTask* sCampSpriteSetupTask;
static void* sCampSpriteSetupOwner;
static KwlnTask* sCampItemDiscardTask; // 007cdf7c. The item discard task of a script command (h_campScrCmd_TRANSFER_MEMBER_COLLECTED_ITEMS starts it, h_campScrCmd_WAIT_ITEM_TRANSFER polls it)
static KwlnTask* sCampTargetLoadTask; // 007cdf80. The target load task of a script command (h_campTradeScrCmd_START_EQUIPMENT_SWAP starts it, h_campTradeScrCmd_WAIT_EQUIPMENT_SWAP polls it)
static KwlnTask* sCampScriptTask; // 007cdf84. The CampScriptTaskWork task h_campFrStatusScrCmd_OPEN_MEMBER_STATUS / h_campFrStatusScrCmd_OPEN_PARTY_STATUS start, h_campFrStatusScrCmd_WAIT_STATUS_CLOSED polls
static KwlnTask* sCampFrStatusFlashTask; // 007cdf88. The Fr status flash draw task
static s32 sCampSystemScroll; // 007cdf8c. Horizontal scroll of the system screen's banner sprite (h_campSkillDrawBanner decrements it each frame and wraps it at -640)
static void* sCampSpriteResources[14];

typedef struct CampDrawWork
{
    u32 state;
    KwlnTask* screenTask;
    u32 pad_08;
    KwlnTask* activeScreenTask;
    KwlnTask* rootTask;
    u8 pad_14[0x18];
    KwlnTask* menuTask;
    u8 pad_30[8];
    u32 needsRootRedraw;
    u32 rootStarted;
    void* cleanupOwner;
    u32 pad_44;
} CampDrawWork;

typedef struct CampUiRecord
{
    u8 opaque[0x38];
    f32 x;
    f32 y;
    u32 color;
    u8 trailing[4];
} CampUiRecord;





/*
 * Camp's menu renderer stores one draw record per sprite.  The records are
 * allocated by the screen-specific tasks, so this file deliberately keeps the
 * unknown prefix opaque while documenting the fields used by these callbacks.
 */
typedef struct CampMenuDrawItem
{
    u8 pad_00[4];
    u32 active;          // 0x04. Non-zero while the record is in use
    u8 pad_08[0x10];
    u32 current;         // 0x18. Draw progress, compared with target
    u8 pad_1c[4];
    u32 target;          // 0x20
    f32 scale;           // 0x24
    u8 pad_28[8];
    f32 scrollX;              /* 0x30: horizontal scroll within the equipped banner */
    f32 progress;
    union
    {
        struct
        {
            f32 x;
            f32 y;
        };
        CampPair position;   /* 0x38: the item's corner pair, read whole by the status page */
    };
    s32 alpha;                /* 0x40: ARGB word, the alpha byte is the high byte */
} CampMenuDrawItem;

/* Record i of a menu draw-item array. The settle checks re-form the address through this accessor after the
 * draw callback: retail adds the array base before the scaled index there (docs/matching-levers.md E.5). */
static inline CampMenuDrawItem* campMenuItemAt(CampMenuDrawItem* items, s32 index)
{
    return &items[index];
}

// FUN_0011a050
void* h_campUpdateTask(KwlnTask* task)
{
    CampDrawWork* work = task->workData;
    CampSpriteSetupWork* spriteWork;
    s32 createStatus;
    s32 waitStatus;
    CampVec2 position;

    switch (work->state) {
    case 0:
        if (sCampSpriteSetupTask == NULL) {
            createStatus = -1;
        } else {
            spriteWork = sCampSpriteSetupTask->workData;
            if (spriteWork->state == CAMP_SPRITE_SETUP_READY) {
                createStatus = 1;
            } else {
                createStatus = 0;
            }
        }
        if (createStatus == -1) {
            h_perefect2CreateCampSprSetupFileTask(task, 1);
        }
        h_campCreatePersonaTextureControlTask(task, datGetPersonaId(PC_HERO));
        work->menuTask = h_campCreateMenuTask(task);
        sCampPanelTransitionTask = h_campCreatePcKaniControlTask(task);
        sCampKaniControlTask = h_campPersonaCreateKaniControlTask(task, datPersonaGetByPcId(PC_HERO));
        sCampMenuTask = work->menuTask;
        sCampSelectedEntry = 0;
        work->rootStarted = 0;
        work->state = 1;
        break;
    case 1:
        if (sCampSpriteSetupTask == NULL) {
            waitStatus = -1;
        } else {
            spriteWork = sCampSpriteSetupTask->workData;
            if (spriteWork->state == CAMP_SPRITE_SETUP_READY) {
                waitStatus = 1;
            } else {
                waitStatus = 0;
            }
        }
        if (waitStatus == 1) {
            datSetFlag(FLG_HIDE_DATE_HUD, 1);
            work->state = 2;
        }
        break;
    case CAMP_TASK_PREPARE_ROOT:
        if (sCampRootDrawTask != NULL) {
            h_campBeginRootClose(sCampRootDrawTask);
        } else {
            sCampRootDrawTask = h_campCreateRootDrawTask(task, work->menuTask, work->rootStarted);
        }
        work->rootStarted = 1;
        work->state = 3;
        break;
    case CAMP_TASK_ROOT_COMMAND:
        switch (h_campGetRootCommand(sCampRootDrawTask)) {
        case CAMP_ROOT_CMD_CLOSE:
            h_campBeginRootScreenExit(sCampRootDrawTask);
            h_campRequestRootMenuTransition(work->menuTask, CAMP_PAGE_CLOSE);
            h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_CLOSE);
            h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_CLOSE);
            work->state = 4;
            break;
        case -1:  // No pending root command
            break;
        case 0:
            sCampSelectedEntry = 0;
            work->state = 19;
            break;
        case 1:
            sCampSelectedEntry = 1;
            work->state = 17;
            break;
        case CAMP_ROOT_CMD_PERSONA:
            sCampSelectedEntry = 2;
            h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_PERSONA_LIST);
            h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_PERSONA_LIST);
            h_campBeginRootItemExit(sCampRootDrawTask);
            work->state = 11;
            break;
        case CAMP_ROOT_CMD_EQUIP:
            sCampSelectedEntry = 3;
            h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_EQUIP_CATEGORIES);
            h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_EQUIP_CATEGORIES);
            h_campBeginRootItemExit(sCampRootDrawTask);
            work->state = 5;
            break;
        case CAMP_ROOT_CMD_STATUS:
            sCampSelectedEntry = 4;
            work->state = 9;
            break;
        case CAMP_ROOT_CMD_SOCIAL:
            sCampSelectedEntry = 5;
            h_campBeginRootItemExit(sCampRootDrawTask);
            h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_SOCIAL_LIST);
            h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_SOCIAL_LIST);
            work->state = 13;
            break;
        case CAMP_ROOT_CMD_SYSTEM:
            sCampSelectedEntry = 6;
            h_campBeginRootItemExit(sCampRootDrawTask);
            work->state = 15;
            break;
        }
        break;
    case CAMP_TASK_WAIT_ROOT_EXIT:
        if (sCampRootDrawTask == NULL) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_TASK_START_EQUIP:
        position.x = 50.0f;
        position.y = 50.0f;
        work->screenTask = h_campEquipCreateSoubi1DrawTask(task, 0x18be, position, 1, 0.0f);
        work->state = 6;
        break;
    case CAMP_TASK_WAIT_EQUIP:
        if (kwlnTaskGetState(work->screenTask) == KWLNTASK_STATE_DESTROY) {
            work->screenTask = NULL;
            work->state = 2;
        }
        break;
    case CAMP_TASK_START_STATUS:
        work->screenTask = h_campStatusCreatePcStatusRootTask(task, 0x18be, 1);
        work->state = 10;
        break;
    case CAMP_TASK_WAIT_STATUS:
        if (kwlnTaskGetState(work->screenTask) == KWLNTASK_STATE_DESTROY) {
            work->screenTask = NULL;
            work->state = 2;
        }
        break;
    case CAMP_TASK_START_PERSONA:
        position.x = 50.0f;
        position.y = 50.0f;
        work->activeScreenTask = h_campStatusCreatePersonaDrawTask(task, 0x18be, position, 1);
        work->state = 12;
        break;
    case CAMP_TASK_WAIT_PERSONA:
        if (kwlnTaskGetState(work->activeScreenTask) == KWLNTASK_STATE_DESTROY) {
            work->activeScreenTask = NULL;
            work->needsRootRedraw = 1;
            work->state = 2;
        }
        break;
    case CAMP_TASK_START_SOCIAL:
        h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_SOCIAL_LIST);
        h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_SOCIAL_LIST);
        position.x = 50.0f;
        position.y = 50.0f;
        work->activeScreenTask = h_campComuCreateDrawTask(task, 0x18be, position);
        work->state = 14;
        break;
    case CAMP_TASK_WAIT_SOCIAL:
        if (kwlnTaskGetState(work->activeScreenTask) == KWLNTASK_STATE_DESTROY) {
            work->activeScreenTask = NULL;
            work->needsRootRedraw = 1;
            work->state = 2;
        }
        break;
    case CAMP_TASK_START_SYSTEM:
        h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_SYSTEM);
        h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_SYSTEM);
        work->activeScreenTask = h_campSystemCreateMenuDrawTask(task, 0x18be);
        work->state = 16;
        break;
    case CAMP_TASK_WAIT_SYSTEM:
        if (kwlnTaskGetState(work->activeScreenTask) == KWLNTASK_STATE_DESTROY) {
            work->activeScreenTask = NULL;
            work->needsRootRedraw = 1;
            work->state = 2;
        }
        break;
    case CAMP_TASK_START_ITEM:
        work->activeScreenTask = h_campCreateNewItemTask(task, 0x18be);
        work->state = 18;
        break;
    case CAMP_TASK_WAIT_ITEM:
        if (kwlnTaskGetState(work->activeScreenTask) == KWLNTASK_STATE_DESTROY) {
            if (datGetFlag(FLG_CAMP_PORTAL_ITEM_USED) != 0) {
                return KWLNTASK_STOP;
            }
            work->activeScreenTask = NULL;
            work->needsRootRedraw = 1;
            work->state = 2;
        }
        break;
    case CAMP_TASK_START_SKILL:
        work->activeScreenTask = h_campSkillCreateSkillDrawTask(task, 0x18be);
        work->state = 20;
        break;
    case CAMP_TASK_WAIT_SKILL:
        if (kwlnTaskGetState(work->activeScreenTask) == KWLNTASK_STATE_DESTROY) {
            work->activeScreenTask = NULL;
            work->needsRootRedraw = 1;
            work->state = 2;
        }
        break;
    }
    return NULL;
}

// FUN_0011a710
void h_campDestroyTask(KwlnTask* task)
{
    CampDrawWork* work;

    work = task->workData;
    sCampPanelTransitionTask = NULL;
    sCampKaniControlTask = NULL;
    sCampMenuTask = NULL;
    sCampRootDrawTask = NULL;
    datSetFlag(FLG_HIDE_DATE_HUD, 0);
    RwFree(work);
}

// FUN_0011a770
KwlnTask* h_campCreateTask(KwlnTask* parent)
{
    CampDrawWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampDrawWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampDraw", KWLN_PRIO_ETC_DRAW, h_campUpdateTask,
                          h_campDestroyTask, work);
    if (task == NULL) {
        return NULL;
    }
    return task;
}

// FUN_0011a810
const char* h_campGetAcademicLevelString(s16 idx)
{
    return sAcademicLevels[idx - 1];
}

// FUN_0011a840
const char* h_campGetCharmLevelString(s16 idx)
{
    return sCharmLevels[idx - 1];
}

// FUN_0011a870
const char* h_campGetCourageLevelString(s16 idx)
{
    return sCourageLevels[idx - 1];
}

#pragma push
/* Removing this loop-invariant pragma leaves h_campUpdateSpriteSetupTask at normalized_diff 16; measured with it, normalized_diff is 0. */
#pragma opt_loop_invariants on

/* Update of the camp sprite setup file task: once camp/camp_status.pak has loaded, builds the maestro sprite sets from its
 * eight entries (CampStatusPakFile: 0 -> slot 0, 1 -> slot 1, 2 -> slot 6, 3 -> 8, 4 -> 9, 5 -> 10, 6 -> 11, 7 -> 12 of the 14
 * camp slots, CampResourceSlot), waits for all and publishes them in gCampResources. */
// FUN_0011a8a0
void* h_campUpdateSpriteSetupTask(KwlnTask* task)
{
    CampSpriteSetupWork* work;
    s32 i;
    u32 ready;
    u32 size;

    work = task->workData;
    switch (work->state) {
    case 0:
        if (!H_Cdvd_IsFileLoaded(work->archive)) {
            break;
        }
        work->maestroResources[0] = campD8LoadSpritePackFromMemory(
            H_Cdvd_ArchiveGetFile(work->archive, CAMP_STATUS_PAK_ICON01, &size));
        work->maestroResources[1] = campD8LoadSpritePackFromMemory(
            H_Cdvd_ArchiveGetFile(work->archive, CAMP_STATUS_PAK_HELP01, &size));
        work->maestroResources[6] = campD8LoadSpritePackFromMemory(
            H_Cdvd_ArchiveGetFile(work->archive, CAMP_STATUS_PAK_MAIN03, &size));
        work->maestroResources[8] = campD8LoadSpritePackFromMemory(
            H_Cdvd_ArchiveGetFile(work->archive, CAMP_STATUS_PAK_MAIN05, &size));
        work->maestroResources[9] = campD8LoadSpritePackFromMemory(
            H_Cdvd_ArchiveGetFile(work->archive, CAMP_STATUS_PAK_STATUS01, &size));
        work->maestroResources[10] = campD8LoadSpritePackFromMemory(
            H_Cdvd_ArchiveGetFile(work->archive, CAMP_STATUS_PAK_STATUS02, &size));
        work->maestroResources[11] = campD8LoadSpritePackFromMemory(
            H_Cdvd_ArchiveGetFile(work->archive, CAMP_STATUS_PAK_STATUS04, &size));
        work->maestroResources[12] = campD8LoadSpritePackFromMemory(
            H_Cdvd_ArchiveGetFile(work->archive, CAMP_STATUS_PAK_HELP06, &size));
        work->state = 1;
        break;
    case 1:
        ready = 1;
        for (i = 0; i < 14; i++) {
            if (work->maestroResources[i] != NULL &&
                !campD8IsSpritePackLoaded(work->maestroResources[i])) {
                ready = 0;
            }
        }
        if (!ready) {
            break;
        }
        {
            s32 j = 0;
            for (; j < 14; j++) {
                gCampResources[j] = work->maestroResources[j];
            }
        }
        work->state = 3;
        break;
    case CAMP_SPRITE_SETUP_READY:
        break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

#pragma push
/* Removing this loses FUN_0011aae0 (MATCH nd0 -> MISMATCH nd19) - measured W161. */
#pragma opt_loop_invariants on
/* Destroy callback of the camp sprite setup task: releases the cdvd request and frees the sprite packs it published. */
// FUN_0011aae0
void h_campDestroySpriteSetupTask(KwlnTask* task)
{
    CampSpriteSetupWork* work;
    s32 i;
    s32 j;

    work = task->workData;
    for (i = 0; i < 14; i++) {
        if (work->maestroResources[i] != NULL) {
            campD8FreeSpritePack(work->maestroResources[i]);
        }
        work->maestroResources[i] = NULL;
    }
    if (work->archive != NULL) {
        H_Cdvd_Destroy(work->archive);
    }
    if (work->cleanupOwner != NULL) {
        RwFree(work->cleanupOwner);
        sCampSpriteSetupOwner = NULL;
    }
    for (j = 0; j < 14; j++) {
        sCampSpriteResources[j] = NULL;
    }
    RwFree(work);
    sCampSpriteSetupTask = NULL;
}
#pragma pop

/* Cursor and scroll update of a paged list: reads Up / Down (with repeat) and moves the selected row, scrolls
 * firstEntry when the cursor reaches the page edge, wraps at both ends, plays the cursor sound and returns whether
 * the selection changed. */
// FUN_0011abd0
u32 h_campUpdatePagedCursor(u32 entryCount, u32 pageSize, s32* firstEntry, s32* selectedEntry)
{
    s32 selected;
    s32 first;
    u32 changed;
    u32 up;
    u16 repeated;

    first = *firstEntry;
    selected = *selectedEntry;
    changed = 0;
    up = 1;
    repeated = gPads[HPAD_PORT_1].btn.justPressedRepeat;

    if (!(repeated & HPAD_BTN_UP) && !(gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP)) {
        up = 0;
    }
    if (up != 0) {
        if (selected == 1) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
            changed = 1;
            if (first != 0) {
                first--;
            } else {
                selected--;
            }
        } else if (selected == 0) {
            u32 wrap = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_UP) != 0;
            if (!wrap) {
                wrap = (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_UP) != 0;
            }
            if (wrap != 0) {
                if ((s32)pageSize < (s32)entryCount) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    changed = 1;
                    selected = pageSize - 1;
                    first = entryCount - pageSize;
                } else if (entryCount != 0 && entryCount != 1) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    changed = 1;
                    selected = entryCount - 1;
                    first = 0;
                }
            }
        } else if (entryCount != 0 && entryCount != 1) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
            changed = 1;
            selected--;
        }
    } else {
        u32 down = (repeated & HPAD_BTN_DOWN) != 0;
        if (!down) {
            down = (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0;
        }
        if (down != 0) {
            if (selected == (s32)pageSize - 2) {
                if (first + (s32)pageSize < (s32)entryCount) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    changed = 1;
                    first++;
                } else if (first + ((s32)pageSize - 1) < (s32)entryCount) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    changed = 1;
                    selected++;
                } else if ((s32)entryCount - 1 == first + selected) {
                    u32 wrap = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN) != 0;
                    if (!wrap) {
                        wrap = (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN) != 0;
                    }
                    if (wrap && entryCount != 0 && entryCount != 1) {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        changed = 1;
                        first = 0;
                        selected = 0;
                    }
                }
            } else if ((s32)entryCount - 1 == first + selected) {
                u32 wrap = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN) != 0;
                if (!wrap) {
                    wrap = (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN) != 0;
                }
                if (wrap && entryCount != 0 && entryCount != 1) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    changed = 1;
                    first = 0;
                    selected = 0;
                }
            } else if (entryCount != 0 && entryCount != 1) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                changed = 1;
                selected++;
            }
        } else if ((repeated & HPAD_BTN_L2) != 0) {
            if ((s32)pageSize < (s32)entryCount) {
                if (first >= (s32)pageSize) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    changed = 1;
                    first -= pageSize;
                } else if (first != 0) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    changed = 1;
                    first = 0;
                }
                if (selected == (s32)pageSize - 1) {
                    selected--;
                }
            }
        } else if ((repeated & HPAD_BTN_R2) != 0 && (s32)pageSize < (s32)entryCount) {
            if (first + (s32)pageSize + (s32)pageSize < (s32)entryCount) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                changed = 1;
                first += pageSize;
            } else {
                s32 newFirst = entryCount - pageSize;
                if (first != newFirst) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    changed = 1;
                    first = newFirst;
                }
            }
            if (selected == 0) {
                selected++;
            }
        }
    }
    if (changed != 0) {
        *firstEntry = first;
        *selectedEntry = selected;
    }
    return changed;
}

/* Update of the "CampPersonaTexControl" task: requests camp/persona/pst_XXX.tmx for resourceId, waits for the file,
 * parses it as a texture and keeps it in work->archive (state 3). */
// FUN_0011b0b0
void* h_campUpdatePersonaTextureControlTask(KwlnTask* task)
{
    CampPersonaTextureControlWork* work;
    u32 complete;

    work = task->workData;
    switch (work->state) {
    case 0:
        if (work->resourceId != 0) {
            sprintf(work->path, "camp/persona/pst_%03X.tmx", work->resourceId);
            work->cdvd = H_Cdvd_Request(work->path, HCDVD_FILENORMAL);
            work->state = 1;
        } else {
            work->state = 3;
        }
        break;
    case 1:
        if (!H_Cdvd_IsFileLoaded(work->cdvd)) {
            break;
        }
        work->parsedTexture = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, work->path, 0, 0, 0, 0, 0, 0, 0, 0, "h_camp.c", 0x441);
        work->state = 2;
        break;
    case CAMP_PERSONA_TEXTURE_WAIT_PARSE:
        work->archive = hsfdAsyncTakeResult(work->parsedTexture, &complete, 0);
        if (complete != 0) {
            work->parsedTexture = NULL;
            H_Cdvd_Destroy(work->cdvd);
            work->cdvd = NULL;
            work->state = 3;
        }
        break;
    case CAMP_PERSONA_TEXTURE_READY:
        break;
    }
    return KWLNTASK_CONTINUE;
}

/* Destroy callback of "CampPersonaTexControl": hands a pending parse to the "CampPersonaDispCtlFree" task or destroys
 * the cdvd request and the texture, then frees the work. */
// FUN_0011b210
void h_campDestroyPersonaTextureControlTask(KwlnTask* task)
{
    CampPersonaTextureControlWork* work;

    work = task->workData;
    if (work->parsedTexture != NULL) {
        h_campPersonaCreateDispCtlFreeTask(work->parsedTexture, work->cdvd);
        work->parsedTexture = NULL;
        work->cdvd = NULL;
        work->archive = NULL;
    } else {
        if (work->cdvd != NULL) {
            H_Cdvd_Destroy(work->cdvd);
            work->cdvd = NULL;
        }
        if (work->archive != NULL) {
            RwTextureDestroy(work->archive);
            work->archive = NULL;
        }
    }
    RwFree(work);
    sCampPersonaControlTask = NULL;
}

/* Creates the "CampPersonaTexControl" task for persona texture id resourceId. */
// FUN_0011b2b0
KwlnTask* h_campCreatePersonaTextureControlTask(KwlnTask* parent, u32 resourceId)
{
    CampPersonaTextureControlWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampPersonaTextureControlWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "CampPersonaTexControl", KWLN_PRIO_ETC_DRAW,
                          h_campUpdatePersonaTextureControlTask,
                          h_campDestroyPersonaTextureControlTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->resourceId = resourceId;
    sCampPersonaControlTask = task;
    return task;
}

/* Replaces the persona texture of the "CampPersonaTexControl" task: releases the old texture (through the free task
 * when a parse is pending) and restarts the load for the new resource id. */
// FUN_0011b370
void h_campReplacePersonaTextureControlResource(u32 resourceId)
{
    CampPersonaTextureControlWork* work;

    work = sCampPersonaControlTask->workData;
    if (work->resourceId == resourceId) {
        return;
    }
    if (work->parsedTexture != NULL) {
        h_campPersonaCreateDispCtlFreeTask(work->parsedTexture, work->cdvd);
        work->parsedTexture = NULL;
        work->cdvd = NULL;
        work->archive = NULL;
    } else {
        if (work->cdvd != NULL) {
            H_Cdvd_Destroy(work->cdvd);
            work->cdvd = NULL;
        }
        if (work->archive != NULL) {
            RwTextureDestroy(work->archive);
            work->archive = NULL;
        }
    }
    work->resourceId = resourceId;
    work->state = 0;
}

#pragma push
// FUN_0011B420
void* h_campUpdateRootDrawTask(KwlnTask* task)
{
    enum { CAMP_MENU_SELECTED_ENTRY_TRANSITION = 11 };
    CampRootDrawWork* work = task->workData;
    s32 moveDown;
    s32 moveUp;
    u32 repeated;
    u32 buttons;
    s32 wrap;
    f32 menuOffsetY = 0.0f;

    switch (work->state) {
    case 0:
        work->selectedEntry = sCampSelectedEntry;
        work->state = 2;
        break;
    case CAMP_ROOT_DRAW_REQUEST_ROOT:
        h_campRequestRootMenuTransition(work->menuTask, CAMP_PAGE_ROOT);
        work->ribbonY = 200;
        work->state = 3;
        break;
    case CAMP_ROOT_DRAW_WAIT_TRANSITION:
        if (h_campGetRootMenuTransitionComplete(work->menuTask) != 0) {
            work->frame = 0;
            switch (work->menuMode) {
            case 0:
                h_campStartRootMenuEntryTransitions(work, 100.0f);
                work->state = 4;
                break;
            case 1:
                h_campStartRootMenuEntryFadeIn(work, 100.0f);
                work->state = 5;
                break;
            }
            h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_ROOT);
            h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_ROOT);
        }
        break;
    case CAMP_ROOT_DRAW_ENTRY_EFFECT:
        if (++work->frame == 21) {
            work->state = 6;
        }
        h_campUpdateRootMenuEntryEffect(work, 100.0f);
        break;
    case CAMP_ROOT_DRAW_ENTRY_TRANSITION:
        if (++work->frame == 10) {
            work->state = 6;
        }
        h_campUpdateRootMenuEntryTransition(work, 110.0f);
        break;
    case CAMP_ROOT_DRAW_FADE_OUT:
        if (--work->frame != 0) {
            h_campUpdateRootMenuEntryFadeOut(work, 100.0f);
        } else {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_ROOT_DRAW_FAST_FADE_OUT:
        work->frame -= 4;
        if (work->frame > 0) {
            h_campUpdateRootMenuEntryFadeOut(work, 100.0f);
        } else {
            work->frame = 0;
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_ROOT_DRAW_FINISH:
        if (++work->frame < 14) {
            h_campUpdateRootMenuEntryFinish(work, 100.0f);
        } else {
            work->frame = 0;
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_ROOT_DRAW_INPUT:
        buttons = gPads[HPAD_PORT_1].btn.pressed;
        if ((buttons & HPAD_BTN_CIRCLE) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            work->selectedCommand = -2;
            work->state = 10;
        } else if ((buttons & HPAD_BTN_CROSS) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            work->selectedCommand = work->selectedEntry;
            work->state = 10;
        } else if (work->selectionReady != 0) {
            moveDown = 1;
            repeated = gPads[HPAD_PORT_1].btn.justPressedRepeat;
            if ((repeated & HPAD_BTN_DOWN) == 0 &&
                (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) == 0) {
                moveDown = 0;
            }
            if (moveDown) {
                if (work->selectedEntry != CAMP_ROOT_CMD_SYSTEM) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->transitionKind = 5;
                    work->selectedEntry++;
                    if (datGetScenarioMode() != 0 && work->selectedEntry == CAMP_ROOT_CMD_SOCIAL) {
                        work->selectedEntry = 6;
                    }
                    work->timer = 1;
                    work->selectionReady = 0;
                } else {
                    wrap = HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_DOWN) ||
                           (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN) != 0;
                    if (wrap) {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        // The retail wrap writes entry zero at both 0011b7f8 and 0011b804.
                        work->selectedEntry = 0;
                        work->transitionKind = 5;
                        work->selectedEntry = 0;
                        work->timer = 1;
                        work->selectionReady = 0;
                    }
                }
            } else {
                moveUp = ((repeated & HPAD_BTN_UP) != 0 ||
                          (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0);
                if (moveUp) {
                    if (work->selectedEntry != 0) {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->transitionKind = 5;
                        work->timer = 1;
                        work->selectionReady = 0;
                        work->selectedEntry--;
                        if (datGetScenarioMode() != 0 && work->selectedEntry == CAMP_ROOT_CMD_SOCIAL) {
                            work->selectedEntry = 4;
                        }
                    } else {
                        wrap = HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_UP) ||
                               (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_UP) != 0;
                        if (wrap) {
                            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->transitionKind = 5;
                            work->selectedEntry = 6;
                            work->timer = 1;
                            work->selectionReady = 0;
                        }
                    }
                }
            }
            gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION].endPos.y = menuOffsetY + 59.0f + 19.0f * (f32)work->selectedEntry;
        }
        h_campUpdateRootMenuSelectionEffect(work, 100.0f);
        break;
    case CAMP_ROOT_DRAW_HOLD_COMMAND:
        work->frame = 22;
        h_campUpdateRootMenuEntryTransition(work, 100.0f);
        break;
    }
    return NULL;
}
#pragma pop

// FUN_0011b9a0
u32 h_campGetRootCommand(KwlnTask* task)
{
    CampRootDrawWork* work;

    work = task->workData;
    return work->selectedCommand;
}

// FUN_0011b9b0
void h_campBeginRootScreenExit(KwlnTask* task)
{
    CampRootDrawWork* work;

    work = task->workData;
    h_campStartRootMenuEntryFadeOut(work, 100.0f);
    work->state = 7;
    work->frame = 0x16;
}

// FUN_0011ba00
void h_campBeginRootItemExit(KwlnTask* task)
{
    CampRootDrawWork* work;

    work = task->workData;
    h_campStartRootMenuEntryFadeOut(work, 100.0f);
    work->state = 8;
    work->frame = 0x16;
}

// FUN_0011ba50
void h_campBeginRootClose(KwlnTask* task)
{
    CampRootDrawWork* work;

    work = task->workData;
    h_campStartRootMenuEntryFadeIn(work, 100.0f);
    work->state = 5;
    work->frame = 0;
    work->selectedCommand = -1;
}

// FUN_0011baa0
void h_campDestroyRootDrawTask(KwlnTask* task)
{
    RwFree(task->workData);
    sCampRootDrawTask = NULL;
}

/* Creates the "H_CampRootDraw" task (the root menu draw) bound to the menu task and menu mode, with no command
 * selected (-1). */
// FUN_0011bad0
KwlnTask* h_campCreateRootDrawTask(KwlnTask* parent, KwlnTask* menuTask, u32 menuMode)
{
    CampRootDrawWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampRootDrawWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampRootDraw", KWLN_PRIO_ETC_DRAW,
                          h_campUpdateRootDrawTask, h_campDestroyRootDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->menuTask = menuTask;
    work->selectedCommand = -1;
    work->menuMode = menuMode;
    return task;
}

/* Callers at 0011C9B4, 0011D0E0 and 0011E0A4 still prepare the
 * cutoff, scale and three draw coordinates for this disabled pass. */
// FUN_0011bba0
void h_campNoopRootDrawCallback(f32 x, f32 y, f32 depth, s16 cutoff, s32 scale)
{
}
enum {
    CAMP_MENU_CURSOR_TRANSITION = 10,
    CAMP_MENU_SELECTED_ENTRY_TRANSITION = 11,
    CAMP_MENU_CALENDAR_TRANSITION = 12,
    CAMP_MENU_BUTTON_HINT_TRANSITION = 13,
    CAMP_MENU_MONEY_TRANSITION = 14,
};

/* The root menu's fixed UI: the seven command entries, the cursor, the selected entry's name, the calendar (time of day, date
 * and weekday), the button hints and the money. */
/* measured: h_campDrawRootUi edits 79 -> 0 with opt_lifetimes on and 3 -> 0 with opt_loop_invariants on.
 * The weekday's frame is held in `i`, the entry loop's counter (retail has both in $s2; with a variable of its own the function is
 * 97 edits); the calendar rows are stepped from y in `rowY` with compound operators, which keeps y first in retail's add.s
 * (0x0011C060, 0x0011C0A8; `(y + 17.0f) - 11.0f` loads the constant first). */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
// FUN_0011bbb0
void h_campDrawRootUi(CampRootDrawWork* work, f32 alpha)
{
    /* Retail passes the unset s3 as the sprite parent, which the draw API ignores. */
    MaestroRenderNode* inheritedParent;
    char text[256];
    s32 i;
    s32 frame;
    s32 fade;
    f32 x;
    f32 y;
    f32 rowY;

    for (i = 0; i < 7; i++) {
        if (h_permixefcStepTransition(&gCampTransitions[i]) != 0) {
            x = gCampTransitions[i].position.valueF[0];
            y = gCampTransitions[i].position.valueF[1];
            fade = gCampTransitions[i].fade;
            if (i == 5) {
                if (datGetScenarioMode() != 0) {
                    campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], 0x10, x - 27.0f, 2.0f + y, 0x80, fade, alpha);
                    campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], i, x, y, 0x80, fade, alpha);
                } else {
                    campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], 0x10, x - 27.0f, 2.0f + y, 0, fade, alpha);
                    campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], i, x, y, 0, fade, alpha);
                }
            } else {
                campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], 0x10, x - 27.0f, 2.0f + y, 0, fade, alpha);
                campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], i, x, y, 0, fade, alpha);
            }
        }
    }
    if (h_permixefcStepTransition(&gCampTransitions[CAMP_MENU_CURSOR_TRANSITION]) != 0) {
        x = gCampTransitions[CAMP_MENU_CURSOR_TRANSITION].position.valueF[0];
        y = gCampTransitions[CAMP_MENU_CURSOR_TRANSITION].position.valueF[1];
        fade = gCampTransitions[CAMP_MENU_CURSOR_TRANSITION].fade;
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], 0xe, x, y, 0, fade, alpha);
    }
    if (h_permixefcStepTransition(&gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION]) != 0) {
        x = gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION].position.valueF[0];
        y = gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION].position.valueF[1];
        fade = gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION].fade;
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], 0x11, x - 27.0f, y, 0, fade, alpha);
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN01], work->selectedEntry + 7, x, y, 0, fade, alpha);
    }
    if (h_permixefcStepTransition(&gCampTransitions[CAMP_MENU_CALENDAR_TRANSITION]) != 0) {
        x = gCampTransitions[CAMP_MENU_CALENDAR_TRANSITION].position.valueF[0];
        y = gCampTransitions[CAMP_MENU_CALENDAR_TRANSITION].position.valueF[1];
        fade = gCampTransitions[CAMP_MENU_CALENDAR_TRANSITION].fade;
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN04], 0, x, y, 0, fade, alpha);
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN04], 1, 117.0f + x, y, 0, fade, alpha);
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN04], 2, 159.0f + x, y, 0, fade, alpha);
        switch (datGetTime()) {
        case CALENDAR_TIME_EARLY_MORNING:
            frame = 0x1c;
            break;
        case CALENDAR_TIME_MORNING:
            frame = 0x1d;
            if (clndIsHolidayOrSunday() != 0) {
                frame = 0x23;
            }
            break;
        case CALENDAR_TIME_LUNCH:
            frame = 0x1f;
            if (clndIsHolidayOrSunday() != 0) {
                frame = 0x23;
            }
            break;
        case CALENDAR_TIME_AFTERNOON:
            frame = 0x1e;
            if (clndIsHolidayOrSunday() != 0) {
                frame = 0x23;
            }
            break;
        case CALENDAR_TIME_AFTER_SCHOOL:
            frame = 0x20;
            if (clndIsHolidayOrSunday() != 0) {
                frame = 0x23;
            }
            break;
        case CALENDAR_TIME_EVENING:
            frame = 0x21;
            break;
        case CALENDAR_TIME_SOUCHOU:
        case CALENDAR_TIME_LATE_NIGHT:
            frame = 0x22;
            break;
        case CALENDAR_TIME_DARK_HOUR:
            frame = 0x24;
            break;
        }
        x += 320.0f;
        x -= 41.0f;
        rowY = y;
        rowY += 17.0f;
        rowY -= 11.0f;
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN02], frame, x, rowY, 0x64, fade, alpha);
        rowY = y;
        rowY += 30.0f;
        rowY -= 11.0f;
        rowY -= 2.0f;
        if (clndGetCurrentMonth() >= 10) {
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(1), clndGetCurrentMonth() / 10 + 11, x, rowY, 0x78, fade, alpha);
            x += 16.0f;
        }
        campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(1), clndGetCurrentMonth() % 10 + 11, x, rowY, 0x78, fade, alpha);
        x += 17.0f;
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN02], 0x2d, x, rowY, 0x78, fade, alpha);
        x += 10.0f;
        if (clndGetCurrentDay() >= 10) {
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(1), clndGetCurrentDay() / 10 + 11, x, rowY, 0x78, fade, alpha);
            x += 15.0f;
        }
        campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(1), clndGetCurrentDay() % 10 + 11, x, rowY, 0x78, fade, alpha);
        x += 20.0f;
        switch (clndGetCurrentWeekDay()) {
        case CALENDAR_DAY_SUNDAY:
            i = 0x1b;
            break;
        case CALENDAR_DAY_MONDAY:
            i = 0x15;
            break;
        case CALENDAR_DAY_TUESDAY:
            i = 0x16;
            break;
        case CALENDAR_DAY_WEDNESDAY:
            i = 0x17;
            break;
        case CALENDAR_DAY_THURSDAY:
            i = 0x18;
            break;
        case CALENDAR_DAY_FRIDAY:
            i = 0x19;
            break;
        case CALENDAR_DAY_SATURDAY:
            i = 0x1a;
            break;
        }
        campD8DrawSpriteFaded(inheritedParent, gCampResources[CAMP_RES_MAIN02], i, x, rowY, 0x78, fade, alpha);
    }
    if (h_permixefcStepTransition(&gCampTransitions[CAMP_MENU_BUTTON_HINT_TRANSITION]) != 0) {
        x = gCampTransitions[CAMP_MENU_BUTTON_HINT_TRANSITION].position.valueF[0];
        y = gCampTransitions[CAMP_MENU_BUTTON_HINT_TRANSITION].position.valueF[1];
        fade = gCampTransitions[CAMP_MENU_BUTTON_HINT_TRANSITION].fade;
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP01], 0, x, y, fade, alpha);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP01], work->selectedEntry + 1, 16.0f + x, y, fade, alpha);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 0, 450.0f + x, y, fade, alpha);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, ((f32)561 + x) - 44.0f, y, fade, alpha);
    }
    if (h_permixefcStepTransition(&gCampTransitions[CAMP_MENU_MONEY_TRANSITION]) != 0) {
        x = gCampTransitions[CAMP_MENU_MONEY_TRANSITION].position.valueF[0];
        y = gCampTransitions[CAMP_MENU_MONEY_TRANSITION].position.valueF[1];
        fade = gCampTransitions[CAMP_MENU_MONEY_TRANSITION].fade;
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_MAIN05], 2, x, y, fade, alpha);
        x = 153.0f + gCampTransitions[CAMP_MENU_MONEY_TRANSITION].position.valueF[0];
        y = gCampTransitions[CAMP_MENU_MONEY_TRANSITION].position.valueF[1];
        sprintf(text, "%d", datGetMoney());
        fclDrawNumber((s32)(x - 2.0f), (s32)(3.0f + y), alpha, 0xff - fade, 4, text, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));
    }
}
#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma pop


/* Keep the selected-row product separate from the Y addition, and calculate
 * each slide offset at its point of use (nd 23 -> 0 with scoped settings). */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Start the slide-in records of the seven root menu entries (h_permixefcStartTransition per entry). */
// FUN_0011c550
void h_campStartRootMenuEntryTransitions(CampRootDrawWork* work, f32 depth)
{
    CampPair start;
    CampPair end;
    s32 selectedEntry;
    f32 rowY;
    f32 selectionY;
    s32 i;

    end.x = 46.0f;
    end.y = 59.0f;
    start.x = end.x - 200.0f;
    for (i = 0; i < 7; i++) {
        start.y = end.y;
        h_permixefcStartTransition(&gCampTransitions[i], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, i + 4, i + 0xa);
        end.y += 19.0f;
    }
    start.x = -19.0f;

    selectedEntry = work->selectedEntry;
    selectionY = 19.0f * (f32)selectedEntry;
    start.y = 57.0f + selectionY;
    end.x = 181.0f;
    end.y = start.y;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_CURSOR_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0xa, 0x10);

    end.x = 46.0f;
    end.y = 59.0f;
    start.x = end.x - 200.0f;
    start.y = 59.0f;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0xa, 0x10);

    end.x = 41.0f;
    end.y = 11.0f;
    start.x = end.x - 40.0f;
    start.y = 11.0f;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_CALENDAR_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0xb, 0x10);

    end.x = 44.0f;
    rowY = 415.0f;
    end.y = rowY;
    start.x = end.x - 200.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_BUTTON_HINT_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0xf, 0x15);

    end.x = 44.0f;
    rowY = 395.0f;
    end.y = rowY;
    start.x = end.x - 200.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_MONEY_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0xf, 0x15);
}
#pragma pop

/* measured: opt_lifetimes keeps the cutoff conversion and the sprite temporaries apart across the draw calls
 * (nd 789 -> 0). opt_propagation off is no longer needed once the glow opacity is `0xffU - cutoff16`. */
#pragma push
#pragma opt_lifetimes on
/* Per-frame draw of the root menu entries while the entry effect plays: the ribbon / banner sprites and the root UI
 * at the current fade. */
// FUN_0011c880
void h_campUpdateRootMenuEntryEffect(CampRootDrawWork* work, f32 depth)
{
    s32 frame;
    s32 elapsed;
    s32 slide;
    s32 cutoff;
    s32 scale;
    CampPersonaTextureControlWork* textureWork;
    const RwTexture* texture;
    MaestroRenderNode* border;

    frame = work->frame;
    if (frame >= 16 && frame < 22) {
        elapsed = frame - 16;
        if (elapsed > 3) {
            cutoff = 256 - (elapsed - 3) * 128 / 3;
            if (sCampPersonaControlTask == NULL) {
                texture = NULL;
            } else {
                textureWork = sCampPersonaControlTask->workData;
                if (textureWork->state == CAMP_PERSONA_TEXTURE_READY) {
                    texture = textureWork->archive;
                } else {
                    texture = NULL;
                }
            }
            if (texture != NULL) {
                s16 cutoff16 = cutoff;
                u32 opacity = 0xffU - cutoff16;
                u32 glowOpacity = opacity;
                if (opacity >= 25) {
                    glowOpacity = 25;
                }
                H_Maestro_DrawWideTexturedBand(5.0f + depth, opacity | 0xffffff00, glowOpacity | 0x4fa4ff00,
                              0.0f, -87.0f, 640, 640, texture);
            }
            h_campNoopRootDrawCallback(0.0f, 0.0f, 5.0f + depth, (s16)cutoff, 4096);
        }
        slide = 50 - elapsed * 50 / 6;
        if (sCampPersonaControlTask == NULL) {
            texture = NULL;
        } else {
            textureWork = sCampPersonaControlTask->workData;
            if (textureWork->state == CAMP_PERSONA_TEXTURE_READY) {
                texture = textureWork->archive;
            } else {
                texture = NULL;
            }
        }
        if (texture != NULL) {
            f32 x = (f32)slide;
            f32 y = -87.0f + (f32)((-slide * 3) / 2);
            H_Maestro_DrawWideTexturedBand(4.0f + depth, 0xffffff7f, 0x4fa4ff19,
                          x, y, 640, 640, texture);
        }
    }

    frame = work->frame;
    if (frame >= 12 && frame < 22) {
        elapsed = frame - 12;
        if (elapsed > 5) {
            cutoff = 256 - (elapsed - 5) * 128 / 5;
            border = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
            border->depth = 3.0f + depth;
            border->x = 428.0f;
            border->y = 27.0f;
            border->alphaCutoff = (s16)cutoff;
            border->xScale = 4096;
            border->yScale = 4096;
            campD8SetSprite(border, 1);
            campD8SubmitSprite(border);
        }
        slide = 100 - elapsed * 100 / 10;
        scale = 6144 - elapsed * 2048 / 10;
        border = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
        border->depth = 2.0f + depth;
        border->x = 428.0f + (f32)slide;
        border->y = 27.0f + (f32)((-slide * 3) / 2);
        border->alphaCutoff = 128;
        border->xScale = scale;
        border->yScale = scale;
        campD8SetSprite(border, 1);
        campD8SubmitSprite(border);
    }
    h_campDrawRootUi(work, depth);
}
#pragma pop

/* Starts the fade-in of the root menu entry records (position HOLD, alpha mode FADE_IN): the menu comes back after a page closes or on re-entry
 * (menuMode 1). */
// FUN_0011cc80
void h_campStartRootMenuEntryFadeIn(CampRootDrawWork* work, f32 depth)
{
    CampPair start;
    CampPair end;
    s32 selectedEntry;
    f32 rowY;
    f32 selectionY;
    s32 i;

    end.x = 46.0f;
    end.y = 59.0f;
    start.x = end.x - 200.0f;
    for (i = 0; i < 7; i++) {
        start.y = end.y;
        h_permixefcStartTransition(&gCampTransitions[i], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0, 0xa);
        end.y += 19.0f;
    }

    start.x = -19.0f;
    selectedEntry = work->selectedEntry;
    selectionY = 19.0f * (f32)selectedEntry;
    start.y = 57.0f + selectionY;
    end.x = 181.0f;
    end.y = start.y;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_CURSOR_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 46.0f;
    selectedEntry = work->selectedEntry;
    selectionY = 19.0f * (f32)selectedEntry;
    rowY = 59.0f + selectionY;
    end.y = rowY;
    start.x = end.x - 200.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 41.0f;
    end.y = 11.0f;
    start.x = end.x - 40.0f;
    start.y = 11.0f;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_CALENDAR_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 44.0f;
    rowY = 415.0f;
    end.y = rowY;
    start.x = end.x - 200.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_BUTTON_HINT_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 44.0f;
    rowY = 395.0f;
    end.y = rowY;
    start.x = 44.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_MONEY_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN,
                      start, end, 0, 0, depth, 0, 0xa);
}

/* The background ribbon of the root menu: its two halves at POSITION and, once the ribbon passes 448, again one wrap above.
 * The wrapped pass writes `position.y - 448.0f` at each use (measured: a y local drops retail's mov.s copy of the cached y). */
static inline void campDrawRootRibbon(MaestroRenderNode* parent, CampPair position, u8 alpha)
{
    campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN04], 3, (f32)589 + position.x, position.y - 190.0f, alpha, 100.0f);
    campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN04], 4, (f32)589 + position.x, (position.y - 129.0f) - 190.0f, alpha, 100.0f);
    if (position.y > 448.0f) {
        campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN04], 3, (f32)589 + position.x, (position.y - 448.0f) - 190.0f, alpha, 100.0f);
        campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN04], 4, (f32)589 + position.x, ((position.y - 448.0f) - 129.0f) - 190.0f, alpha, 100.0f);
    }
}

// FUN_0011cfb0
void h_campUpdateRootMenuEntryTransition(CampRootDrawWork* work, f32 depth)
{
    /* Retail passes the unset s1 as the ribbon's sprite parent, which the draw API ignores. */
    s32 progress;
    s32 fade;
    CampPersonaTextureControlWork* textureWork;
    const RwTexture* texture;
    MaestroRenderNode* border;
    CampPair ribbon;
    MaestroRenderNode* inheritedParent;

    if (work->frame >= 10) {
        progress = 255;
    } else {
        progress = work->frame * 255 / 10;
    }
    fade = 255 - progress;
    if (sCampPersonaControlTask == NULL) {
        texture = NULL;
    } else {
        textureWork = sCampPersonaControlTask->workData;
        if (textureWork->state == CAMP_PERSONA_TEXTURE_READY) {
            texture = textureWork->archive;
        } else {
            texture = NULL;
        }
    }
    if (texture != NULL) {
        s16 fade16 = fade;
        u32 opacity = 0xffU - fade16;
        u32 glowOpacity = opacity;
        if (opacity >= 25) {
            glowOpacity = 25;
        }
        H_Maestro_DrawWideTexturedBand(4.0f + depth, opacity | 0xffffff00, glowOpacity | 0x4fa4ff00,
                      0.0f, -87.0f, 640, 640, texture);
    }
    h_campNoopRootDrawCallback(0.0f, 0.0f, 4.0f + depth, (s16)fade, 0);
    border = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
    border->depth = 2.0f + depth;
    border->x = 428.0f;
    border->y = 27.0f;
    border->alphaCutoff = (s16)fade;
    border->xScale = 0;
    border->yScale = 0;
    campD8SetSprite(border, 1);
    campD8SubmitSprite(border);

    ribbon.x = 200.0f * (f32)(22 - work->frame) / 22.0f;
    ribbon.y = work->ribbonY;
    work->ribbonY += 1.0f;
    if ((f32)work->ribbonY > 767) {
        work->ribbonY -= 448.0f;
    }
    campDrawRootRibbon(inheritedParent, ribbon, fade);
    h_campDrawRootUi(work, depth);
}

/* Starts the fade-out (h_permixefcStartTransition alpha mode 2) of the seven root menu entry records and the cursor / selected /
 * calendar / hint / money records; called when a page opens over the root menu. */
// FUN_0011d3a0
void h_campStartRootMenuEntryFadeOut(CampRootDrawWork* work, f32 depth)
{
    CampPair start;
    CampPair end;
    s32 selectedEntry;
    f32 rowY;
    f32 selectionY;
    s32 i;
    end.x = 46.0f;
    end.y = 59.0f;
    start.x = end.x - 200.0f;
    for (i = 0; i < 7; i++) {
        start.y = end.y;
        h_permixefcStartTransition(&gCampTransitions[i], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);
        end.y += 19.0f;
    }

    start.x = -19.0f;
    selectedEntry = work->selectedEntry;
    selectionY = 19.0f * (f32)selectedEntry;
    start.y = 57.0f + selectionY;
    end.x = 181.0f;
    end.y = start.y;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_CURSOR_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 46.0f;
    selectedEntry = work->selectedEntry;
    selectionY = 19.0f * (f32)selectedEntry;
    rowY = 59.0f + selectionY;
    end.y = rowY;
    start.x = end.x - 200.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 41.0f;
    end.y = 11.0f;
    start.x = end.x - 40.0f;
    start.y = 11.0f;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_CALENDAR_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 44.0f;
    rowY = 415.0f;
    end.y = rowY;
    start.x = end.x - 200.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_BUTTON_HINT_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 44.0f;
    rowY = 395.0f;
    end.y = rowY;
    start.x = 44.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_MONEY_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);
}

// FUN_0011d6d0
void h_campUpdateRootMenuEntryFadeOut(CampRootDrawWork* work, f32 depth)
{
    /* Retail passes the unset s1 as the ribbon's sprite parent, which the draw API ignores. The fade is narrowed to
     * s16 at each use (dsll32/dsra32 before the subtraction and before the alpha cutoff store). */
    s32 fade;
    CampPersonaTextureControlWork* textureWork;
    const RwTexture* texture;
    MaestroRenderNode* border;
    CampPair ribbon;
    MaestroRenderNode* inheritedParent;

    fade = 255 - work->frame * 255 / 22;
    if (sCampPersonaControlTask == NULL) {
        texture = NULL;
    } else {
        textureWork = sCampPersonaControlTask->workData;
        if (textureWork->state == CAMP_PERSONA_TEXTURE_READY) {
            texture = textureWork->archive;
        } else {
            texture = NULL;
        }
    }
    if (texture != NULL) {
        s16 fade16 = fade;
        u32 opacity = 0xffU - fade16;
        u32 glowOpacity = opacity;
        if (opacity >= 25) {
            glowOpacity = 25;
        }
        H_Maestro_DrawWideTexturedBand(2.0f + depth, opacity | 0xffffff00, glowOpacity | 0x4fa4ff00,
                      0.0f, -87.0f, 640, 640, texture);
    }
    border = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
    border->depth = 1.0f + depth;
    border->x = 428.0f;
    border->y = 27.0f;
    border->alphaCutoff = (s16)fade;
    border->xScale = 0;
    border->yScale = 0;
    campD8SetSprite(border, 1);
    campD8SubmitSprite(border);

    ribbon.x = 200.0f * (f32)(22 - work->frame) / 22.0f;
    ribbon.y = work->ribbonY;
    work->ribbonY += 1.0f;
    if ((f32)work->ribbonY > 767) {
        work->ribbonY -= 448.0f;
    }
    campDrawRootRibbon(inheritedParent, ribbon, fade);
    h_campDrawRootUi(work, depth);
}

/* Byte-identical twin of h_campStartRootMenuEntryFadeOut (two copies exist in retail); called by the Item and Skill
 * page tasks. */
// FUN_0011da80
void h_campStartRootMenuEntryFadeOutTwin(CampRootDrawWork* work, f32 depth)
{
    CampPair start;
    CampPair end;
    s32 selectedEntry;
    f32 rowY;
    f32 selectionY;
    s32 i;

    end.x = 46.0f;
    end.y = 59.0f;
    start.x = end.x - 200.0f;
    for (i = 0; i < 7; i++) {
        start.y = end.y;
        h_permixefcStartTransition(&gCampTransitions[i], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);
        end.y += 19.0f;
    }

    start.x = -19.0f;
    selectedEntry = work->selectedEntry;
    selectionY = 19.0f * (f32)selectedEntry;
    start.y = 57.0f + selectionY;
    end.x = 181.0f;
    end.y = start.y;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_CURSOR_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 46.0f;
    selectedEntry = work->selectedEntry;
    selectionY = 19.0f * (f32)selectedEntry;
    rowY = 59.0f + selectionY;
    end.y = rowY;
    start.x = end.x - 200.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_SELECTED_ENTRY_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 41.0f;
    end.y = 11.0f;
    start.x = end.x - 40.0f;
    start.y = 11.0f;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_CALENDAR_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 44.0f;
    rowY = 415.0f;
    end.y = rowY;
    start.x = end.x - 200.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_BUTTON_HINT_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_HOLD, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);

    end.x = 44.0f;
    rowY = 395.0f;
    end.y = rowY;
    start.x = 44.0f;
    start.y = rowY;
    h_permixefcStartTransition(&gCampTransitions[CAMP_MENU_MONEY_TRANSITION], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT,
                      start, end, 0, 0, depth, 0, 0xa);
}


// FUN_0011ddb0
void h_campUpdateRootMenuEntryFinish(CampRootDrawWork* work, f32 alpha)
{
    /* Retail passes the unset s0 as the sprite parent, which the draw API ignores. */
    MaestroRenderNode* inheritedParent;
    CampPair ribbon;

    ribbon.x = 0.0f;
    ribbon.y = work->ribbonY;
    work->ribbonY += 1.0f;
    if ((f32)work->ribbonY > 767) {
        work->ribbonY -= 448.0f;
    }
    campDrawRootRibbon(inheritedParent, ribbon, 0);
    h_campDrawRootUi(work, alpha);
}


// FUN_0011dfe0
void h_campUpdateRootMenuSelectionEffect(CampRootDrawWork* work, f32 depth)
{
    /* Retail passes the unset s0 as the ribbon's sprite parent, which the draw API ignores. */
    CampPersonaTextureControlWork* textureWork;
    const RwTexture* texture;
    MaestroRenderNode* border;
    s32 cursorY;
    CampPair ribbon;
    MaestroRenderNode* inheritedParent;

    if (sCampPersonaControlTask == NULL) {
        texture = NULL;
    } else {
        textureWork = sCampPersonaControlTask->workData;
        if (textureWork->state == CAMP_PERSONA_TEXTURE_READY) {
            texture = textureWork->archive;
        } else {
            texture = NULL;
        }
    }
    if (texture != NULL) {
        H_Maestro_DrawWideTexturedBand(2.0f + depth, 0xffffffff, 0x4fa4ff19, 0.0f, -87.0f, 640, 640, texture);
    }
    h_campNoopRootDrawCallback(0.0f, 0.0f, 2.0f + depth, 0, 4096);
    border = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
    border->depth = 1.0f + depth;
    border->x = 428.0f;
    border->y = 27.0f;
    border->alphaCutoff = 0;
    border->xScale = 4096;
    border->yScale = 4096;
    campD8SetSprite(border, 1);
    campD8SubmitSprite(border);

    cursorY = work->selectedEntry * 19 + 57;
    if (gCampTransitions[CAMP_MENU_CURSOR_TRANSITION].endPos.y != (f32)cursorY) {
        gCampTransitions[CAMP_MENU_CURSOR_TRANSITION].endPos.y = cursorY;
    } else {
        work->selectionReady = 1;
    }

    ribbon.x = 0.0f;
    ribbon.y = work->ribbonY;
    work->ribbonY += 1.0f;
    if ((f32)work->ribbonY > 767) {
        work->ribbonY -= 448.0f;
    }
    campDrawRootRibbon(inheritedParent, ribbon, 0);
    h_campDrawRootUi(work, depth);
}

// FUN_0011e370
u32 h_campGetRootMenuTransitionComplete(KwlnTask* task)
{
    CampMenuWork* work;

    work = task->workData;
    return work->transitionComplete;
}

/* Page transition request of the camp menu task: command is the target menu page (0 close, 1 root, 2-3 Status, 4-5
 * Persona, 6 System, 7-8 S.Link, 9-12 Item tabs / targets, 13-14 Skill, 15-16 Equip); with the current page in
 * work->page it picks the transition animation state (1..58) for h_campUpdateMenuTask, or 0 when one is already
 * running; returns 0 if busy. */
// FUN_0011e380
u32 h_campRequestRootMenuTransition(KwlnTask* task, u32 command)
{
    CampMenuWork* work;
    work = task->workData;
    if (work->state != 0) {
        return 0;
    }
    work->transitionComplete = 0;
    switch (command) {
    case CAMP_PAGE_CLOSE:
        work->state = 13;
        break;
    case CAMP_PAGE_ROOT:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_CLOSE:
            work->state = 1;
            break;
        case CAMP_PAGE_ROOT:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_STATUS:
            work->state = 11;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->state = 11;
            break;
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
        case CAMP_PAGE_EQUIP_CATEGORIES:
        case CAMP_PAGE_EQUIP_ITEMS:
            work->state = 11;
            break;
        case CAMP_PAGE_SKILL_LIST:
            work->state = 11;
            break;
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_SKILL_TARGETS:
            break;
        }
        break;
    }
    case CAMP_PAGE_STATUS:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_CLOSE:
            work->state = 3;
            break;
        case CAMP_PAGE_ROOT:
            work->state = 3;
            break;
        case CAMP_PAGE_STATUS:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->state = 9;
            break;
        case CAMP_PAGE_ITEMS:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_SKILL_LIST:
            work->transitionComplete = 1;
            break;
        }
        break;
    }
    case CAMP_PAGE_STATUS_PERSONA:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_CLOSE:
            work->state = 7;
            break;
        case CAMP_PAGE_ROOT:
            work->state = 7;
            break;
        case CAMP_PAGE_STATUS:
            work->state = 7;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->state = 7;
            break;
        case CAMP_PAGE_ITEMS:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_SKILL_LIST:
            work->transitionComplete = 1;
            break;
        }
        break;
    }
    case CAMP_PAGE_ITEMS:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_CLOSE:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_ROOT:
            work->state = 15;
            break;
        case CAMP_PAGE_STATUS:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
            break;
        case CAMP_PAGE_ITEMS:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_ITEM_TARGETS:
            work->state = 19;
            break;
        case CAMP_PAGE_SKILL_LIST:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_SKILL_TARGETS:
            work->state = 19;
            break;
        case CAMP_PAGE_ITEM_EQUIPMENT:
            work->state = 23;
            break;
        case CAMP_PAGE_ITEM_KEY_ITEMS:
            work->state = 29;
            break;
        }
        break;
    }
    case CAMP_PAGE_ITEM_TARGETS:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_ITEMS:
            work->state = 17;
            break;
        case CAMP_PAGE_SKILL_LIST:
            work->state = 17;
            break;
        }
        break;
    }
    case CAMP_PAGE_ITEM_EQUIPMENT:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_ROOT:
            work->state = 15;
            break;
        case CAMP_PAGE_ITEMS:
            work->state = 21;
            break;
        case CAMP_PAGE_ITEM_KEY_ITEMS:
            work->state = 31;
            break;
        }
        break;
    }
    case CAMP_PAGE_ITEM_KEY_ITEMS:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_ROOT:
            work->state = 15;
            break;
        case CAMP_PAGE_ITEMS:
            work->state = 25;
            break;
        case CAMP_PAGE_ITEM_EQUIPMENT:
            work->state = 27;
            break;
        }
        break;
    }
    case CAMP_PAGE_SKILL_LIST:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_CLOSE:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_ROOT:
            work->state = 39;
            break;
        case CAMP_PAGE_STATUS:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_ITEMS:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_ITEM_TARGETS:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_SKILL_LIST:
            work->transitionComplete = 1;
            break;
        case CAMP_PAGE_SKILL_TARGETS:
            work->state = 43;
            break;
        }
        break;
    }
    case CAMP_PAGE_SKILL_TARGETS:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_SKILL_LIST:
            work->state = 41;
            break;
        }
        break;
    }
    case CAMP_PAGE_SOCIAL_LIST:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_ROOT:
            work->state = 33;
            break;
        case CAMP_PAGE_SOCIAL_LIST:
            break;
        case CAMP_PAGE_SOCIAL_DETAIL:
            work->state = 37;
            break;
        }
        break;
    }
    case CAMP_PAGE_SOCIAL_DETAIL:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_SOCIAL_LIST:
            work->state = 35;
            break;
        case CAMP_PAGE_SOCIAL_DETAIL:
            break;
        }
        break;
    }
    case CAMP_PAGE_EQUIP_CATEGORIES:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_ROOT:
            work->state = 45;
            break;
        case CAMP_PAGE_EQUIP_ITEMS:
            work->state = 49;
            break;
        }
        break;
    }
    case CAMP_PAGE_EQUIP_ITEMS:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_EQUIP_CATEGORIES:
            work->state = 47;
            break;
        }
        break;
    }
    case CAMP_PAGE_PERSONA_LIST:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_ROOT:
            work->state = 45;
            break;
        case CAMP_PAGE_PERSONA_DETAIL:
            work->state = 55;
            break;
        }
        break;
    }
    case CAMP_PAGE_PERSONA_DETAIL:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_PERSONA_LIST:
            work->state = 53;
            break;
        }
        break;
    }
    case CAMP_PAGE_SYSTEM:
    {
        u32 secondary = work->page;
        switch (secondary) {
        case CAMP_PAGE_ROOT:
            work->state = 57;
            break;
        }
        break;
    }
    }
    work->page = command;
    return 1;
}

/* Update of the camp menu task: a state machine whose odd states start and even states run the page transition
 * animations (root, Status, Item tab switches, S.Link, Skill, Equip, Persona, System), each handled by its own
 * h_campUpdate*Animation / *Blend / *Transition function; state 0 is idle. */
// FUN_0011ea20
void* h_campUpdateMenuTask(KwlnTask* task)
{
    CampMenuWork* work;

    work = task->workData;
    switch (work->state)
    {
    case 0:
        break;
    case 1:
        work->state = 2;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_ROOT:
        h_campUpdateMainMenuAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_STATUS:
        work->state = 4;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_STATUS:
        h_campUpdateStatusMainAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case 5:
        work->state = 6;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case 6:
        return KWLNTASK_STOP;
    case CAMP_MENU_START_OPEN_STATUS_PERSONA:
        work->state = 8;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_STATUS_PERSONA:
        h_campUpdateStatusDetailAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_BACK_TO_STATUS:
        work->state = 10;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_BACK_TO_STATUS:
        h_campUpdateStatusPersonaAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_RETURN_ROOT:
        work->state = 12;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_RETURN_ROOT:
        h_campUpdateStatusExitTransition(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_CLOSE:
        work->state = 14;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_CLOSE:
        h_campUpdateStatusFadeTransition(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_ITEM_TABS:
        work->state = 16;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_ITEM_TABS:
        h_campUpdateItemMainAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_ITEM_TARGETS:
        work->state = 18;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_ITEM_TARGETS:
        h_campUpdateItemDetailAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_BACK_TO_ITEMS:
        work->state = 20;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_BACK_TO_ITEMS:
        h_campUpdateItemAnimationBlend(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_ITEMS_TO_EQUIPMENT:
        work->state = 22;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_ITEMS_TO_EQUIPMENT:
        h_campUpdateItemsToEquipmentAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_EQUIPMENT_TO_ITEMS:
        work->state = 24;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_EQUIPMENT_TO_ITEMS:
        h_campUpdateEquipmentToItemsAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_ITEMS_TO_KEY_ITEMS:
        work->state = 26;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_ITEMS_TO_KEY_ITEMS:
        h_campUpdateItemsToKeyItemsAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_KEY_ITEMS_TO_ITEMS:
        work->state = 30;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_KEY_ITEMS_TO_ITEMS:
        h_campUpdateKeyItemsToItemsAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_EQUIPMENT_TO_KEY_ITEMS:
        work->state = 28;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_EQUIPMENT_TO_KEY_ITEMS:
        h_campUpdateEquipmentToKeyItemsAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_KEY_ITEMS_TO_EQUIPMENT:
        work->state = 32;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_KEY_ITEMS_TO_EQUIPMENT:
        h_campUpdateKeyItemsToEquipmentAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_SOCIAL_LIST:
        work->state = 34;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_SOCIAL_LIST:
        h_campUpdateSocialMainAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_SOCIAL_DETAIL:
        work->state = 36;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_SOCIAL_DETAIL:
        h_campUpdateSocialDetailAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_BACK_TO_SOCIAL_LIST:
        work->state = 38;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_BACK_TO_SOCIAL_LIST:
        h_campUpdateSocialTransition(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_SKILL_LIST:
        work->state = 40;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_SKILL_LIST:
        h_campUpdateSkillMainAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_SKILL_TARGETS:
        work->state = 42;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_SKILL_TARGETS:
        h_campUpdateSkillDetailAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_BACK_TO_SKILL_LIST:
        work->state = 44;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_BACK_TO_SKILL_LIST:
        h_campUpdateSkillEquipBlend(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_EQUIP_ANIMATION:
        work->state = 46;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_EQUIP_ANIMATION:
        h_campUpdateEquipMainAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_EQUIP_ITEMS:
        work->state = 48;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_EQUIP_ITEMS:
        h_campUpdateEquipDetailAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_BACK_TO_EQUIP_CATEGORIES:
        work->state = 50;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_BACK_TO_EQUIP_CATEGORIES:
        h_campUpdateSkillEquipExitBlend(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_PERSONA_ANIMATION:
        work->state = 52;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_PERSONA_ANIMATION:
        h_campUpdatePersonaMainAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_PERSONA_DETAIL:
        work->state = 54;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_PERSONA_DETAIL:
        h_campUpdatePersonaDetailAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_BACK_TO_PERSONA_LIST:
        work->state = 56;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_BACK_TO_PERSONA_LIST:
        h_campUpdatePersonaBlend(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    case CAMP_MENU_START_OPEN_SYSTEM:
        work->state = 58;
        work->transitionComplete = 0;
        work->animationState = 0;
        break;
    case CAMP_MENU_RUN_OPEN_SYSTEM:
        h_campUpdateSystemMainAnimation(task);
        if (work->animationState != CAMP_ANIM_DONE) {
            break;
        }
        work->state = 0;
        break;
    }
return KWLNTASK_CONTINUE;
}
// FUN_0011f120
void h_campDestroyMenuTask(KwlnTask* task)
{
    s32 i;
    CampMenuWork* work;
    CampMenuWork* menu;

    work = task->workData;
    for (i = 0; i < 2; i++) {
        if ((menu = work)->cdvdTasks[i] != NULL) {
            H_Cdvd_Destroy(menu->cdvdTasks[i]);
            menu->cdvdTasks[i] = NULL;
        }
    }
    RwFree(work);
}

// FUN_0011f1b0
KwlnTask* h_campCreateMenuTask(KwlnTask* parent)
{
    CampMenuWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampMenuWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "h_camp_flash_control", KWLN_PRIO_ETC_DRAW,
                          h_campUpdateMenuTask, h_campDestroyMenuTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->page = CAMP_PAGE_CLOSE;
    return task;
}

/* Root menu animation: plays camp/main_all/if_c_mai01.anm (sound 3), flags transitionComplete when it started and
 * after 24 frames destroys the older child animations and keeps this one as child 0. */
// FUN_0011f260
void h_campUpdateMainMenuAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 count;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        child = work->childTasks[0];
        if (child == NULL) {
            work->activeAnimation = H_Maestro_CreateTask(
                task, KWLN_PRIO_MAESTRO_18BD, "camp/main_all/if_c_mai01.anm");
            work->animationState = 1;
            return;
        }
        H_Maestro_SetAlphaMult(child, 1.0f);
        work->transitionComplete = 1;
        work->animationState = 999;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_TIMED_FINISH:
        count = work->timer - 1;
        work->timer = count;
        if (count == 0) {
            for (i = 0; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[0] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}


/* Status page entry animation: plays camp/status/anm/if_c_sta01.anm (sound 3), flags transitionComplete, and after 24
 * frames hides the root menu animation (child 0), destroys the other children and keeps this one as child 1. */
// FUN_0011f400
void h_campUpdateStatusMainAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 count;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->animationState = 2;
        return;
    case CAMP_ANIM_ENTRY_CREATE:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/status/anm/if_c_sta01.anm");
        work->animationState = 3;
        return;
    case CAMP_ANIM_ENTRY_WAIT_INIT:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 4;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_ENTRY_TIMED_FINISH:
        count = work->timer - 1;
        work->timer = count;
        if (count == 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->retainedAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}


/* Animation of the move to the Status page's persona panel (root command 3): plays camp/status/anm/if_c_sta07.anm
 * (sound 5), flags transitionComplete, and after 24 frames hides child 0, destroys children 1-9 and keeps the new
 * animation as child 1. */
// FUN_0011f5c0
void h_campUpdateStatusDetailAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 count;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/status/anm/if_c_sta07.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        H_Maestro_SetAlphaMult(work->activeAnimation, 1.0f);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_TIMED_FINISH:
        count = work->timer - 1;
        work->timer = count;
        if (count == 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}


/* Animation of the switch from the Status page's persona panel (root command 2 from page 3): plays
 * camp/status/anm/if_c_sta09.anm (sound 5) and, after 24 frames, hides child 0, destroys children 1-9 and keeps it as
 * child 1. */
// FUN_0011f760
void h_campUpdateStatusPersonaAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 count;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/status/anm/if_c_sta09.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_SetAlphaMult(work->activeAnimation, 1.0f);
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_TIMED_FINISH:
        count = work->timer - 1;
        work->timer = count;
        if (count == 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* measured: retail forms child task slots base first (nd 6 -> 0, same 488 bytes). */
#pragma push
#pragma opt_loop_invariants on
/* Status page exit transition of the camp menu task: counts frames, fades the animation children
 * (H_Maestro_SetAlphaMult) and destroys them, plays the exit sound. */
// FUN_0011f900
void h_campUpdateStatusExitTransition(KwlnTask* task)
{
    CampMenuWork* work;
    s32 count;
    s32 i;
    s32 fadeIndex;
    s32 found;
    f32 progress;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->transitionComplete = 1;
        work->timer = 10;
        work->animationState = 2;
        func_001958a0(sCampMenuTask, work->childTasks[0]);
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 4);
        return;
    case CAMP_ANIM_TIMED_FINISH:
        found = 0;
        count = work->timer;
        count--;
        work->timer = count;
        if (count == 0) {
            for (i = 1; i < 10; i++) {
                if (work->childTasks[i] != NULL) {
                    if (found == 0) {
                        func_001957b0(
                            work->childTasks[i],
                            work->childTasks[0]);
                    }
                    found = 1;
                    kwlnTaskDestroyWithHierarchy(
                        work->childTasks[i]);
                    work->childTasks[i] = NULL;
                }
            }
            work->activeAnimation = NULL;
            work->retainedAnimation = NULL;
            H_Maestro_SetAlphaMult(work->childTasks[0], 1.0f);
            work->animationState = 999;
            return;
        }
        progress = (10.0f - (f32)count) / 10.0f;
        for (fadeIndex = 1; fadeIndex < 10; fadeIndex++) {
            if (work->childTasks[fadeIndex] != NULL) {
                H_Maestro_SetAlphaMult(
                    work->childTasks[fadeIndex], 1.0f);
            }
        }
        H_Maestro_SetAlphaMult(work->childTasks[0], progress);
    case CAMP_ANIM_DONE:
        return;
    }
}
#pragma pop

/* Fade transition of the camp menu (state 13 / 14, root command 0): flags transitionComplete, plays sound 4, then
 * counts frames while the children are faded and released (child 0's alpha follows the progress). */
// FUN_0011faf0
void h_campUpdateStatusFadeTransition(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask** slot;
    f32 fadeAlpha;
    f32 progress;
    s32 count;
    s32 i;
    s32 fadeIndex;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->transitionComplete = 1;
        work->timer = 0;
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 4);
        return;
    case CAMP_ANIM_TIMED_FINISH:
        count = work->timer + 1;
        work->timer = count;
        if (count == 20) {
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->activeAnimation = NULL;
            work->retainedAnimation = NULL;
            H_Maestro_SetAlphaMult(work->childTasks[0], 0.0f);
            work->animationState = 999;
            return;
        }
        progress = (f32)count;
        progress = (20.0f - progress) / 20.0f;
        fadeIndex = 1;
        fadeAlpha = 1.0f - progress;
        for (; fadeIndex < 10; fadeIndex++) {
            slot = &work->childTasks[fadeIndex];
            if (*slot != NULL) {
                H_Maestro_SetAlphaMult(*slot, fadeAlpha);
            }
        }
        H_Maestro_SetAlphaMult(work->childTasks[0], progress);
    case CAMP_ANIM_DONE:
        return;
    }
}


/* Item page entry animation: plays camp/item/anm/i_c_ite01.anm (sound 3) when the page opens from the root menu (root
 * commands 9 / 11 / 12 from page 1); after 24 frames hides child 0 and keeps it as child 1. */
// FUN_0011fca0
void h_campUpdateItemMainAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->animationState = 2;
        return;
    case CAMP_ANIM_ENTRY_CREATE:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/item/anm/i_c_ite01.anm");
        work->animationState = 3;
        return;
    case CAMP_ANIM_ENTRY_WAIT_INIT:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 4;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_ENTRY_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Item page target list animation: plays camp/item/anm/i_c_ite02.anm (sound 5) when the target window opens (root
 * command 10 from page 9 / 13), hides child 1, destroys the rest and keeps it as child 2. */
// FUN_0011fe50
void h_campUpdateItemDetailAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/item/anm/i_c_ite02.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[1];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 2; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[2] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
            work->transitionComplete = 1;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Item page blend (state 19 / 20): used when the Items tab is re-entered from the Item target window (root command 9
 * from page 10) or the Skill target window (from page 14); steps child animation 2 down to alpha 0.8 and 0.6 on the
 * first two calls, then (case fall-through) 0.4, 0.2, 0.0 on the third, destroys it and flags transitionComplete. */
// FUN_0011ffd0
void h_campUpdateItemAnimationBlend(KwlnTask* task)
{
    CampMenuWork* work;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.8f);
        work->animationState = 1;
        return;
    case 1:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.6f);
        work->animationState = 2;
        return;
    case CAMP_ANIM_BLEND_TO_40:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.4f);
        work->animationState = 3;
    case CAMP_ANIM_BLEND_TO_20:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.2f);
        work->animationState = 4;
    case CAMP_ANIM_BLEND_TO_ZERO:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.0f);
        kwlnTaskDestroyWithHierarchy(work->childTasks[2]);
        work->childTasks[2] = NULL;
        work->transitionComplete = 1;
        work->animationState = 999;
        return;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Root menu animation for the Item page tab switch Items -> Equipment. */
// FUN_00120150
void h_campUpdateItemsToEquipmentAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/item/anm/i_c_ite03.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        work->transitionComplete = 1;
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}


/* Root menu animation for the tab switch Equipment -> Items. */
// FUN_001202b0
void h_campUpdateEquipmentToItemsAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/item/anm/i_c_ite08.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Root menu animation for the tab switch Items -> Key Items. */
// FUN_00120410
void h_campUpdateItemsToKeyItemsAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/item/anm/i_c_ite06.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        work->transitionComplete = 1;
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Root menu animation for the tab switch Key Items -> Items. */
// FUN_00120570
void h_campUpdateKeyItemsToItemsAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/item/anm/i_c_ite05.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        work->transitionComplete = 1;
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Root menu animation for the tab switch Equipment -> Key Items. */
// FUN_001206d0
void h_campUpdateEquipmentToKeyItemsAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/item/anm/i_c_ite04.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        work->transitionComplete = 1;
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Root menu animation for the tab switch Key Items -> Equipment. */
// FUN_00120830
void h_campUpdateKeyItemsToEquipmentAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/item/anm/i_c_ite07.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        work->transitionComplete = 1;
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* S.Link page entry animation: plays camp/commu/anm/i_c_com01.anm (sound 3) when the page opens from the root menu
 * (root command 7 from page 1). */
// FUN_00120990
void h_campUpdateSocialMainAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/commu/anm/i_c_com01.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}


/* S.Link detail animation: plays camp/commu/anm/i_c_com02.anm (sound 3) when the list moves to the detail card (root
 * command 8 from page 7). */
// FUN_00120b10
void h_campUpdateSocialDetailAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/commu/anm/i_c_com02.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 2; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            H_Maestro_SetAlphaMult(work->childTasks[1], 0.0f);
            work->childTasks[2] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* S.Link list / detail transition (state 37 / 38, root command 7 from page 8): plays sound 4 and cross-fades child 1
 * in over 5 frames (alpha = count / 5), then releases the other children and flags transitionComplete. */
// FUN_00120ca0
void h_campUpdateSocialTransition(KwlnTask* task)
{
    CampMenuWork* work;
    s32 count;
    s32 i;
    KwlnTask* child;
    KwlnTask** slot;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->timer = 0;
        work->animationState = 2;
        func_001958a0(sCampMenuTask, work->childTasks[1]);
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 4);
        return;
    case CAMP_ANIM_TIMED_FINISH:
        count = work->timer + 1;
        work->timer = count;
        if (count == 5) {
            func_001958a0(work->childTasks[2], work->childTasks[1]);
            for (i = 2; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
            work->transitionComplete = 1;
            work->animationState = 999;
            return;
        }
        H_Maestro_SetAlphaMult(work->childTasks[1], (f32)count / 5.0f);
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Skill page entry animation: plays camp/skill/anm/if_c_skl01.anm (sound 3) when the page opens from the root menu
 * (root command 13 from page 1). */
// FUN_00120e20
void h_campUpdateSkillMainAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->animationState = 2;
        return;
    case CAMP_ANIM_ENTRY_CREATE:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/skill/anm/if_c_skl01.anm");
        work->animationState = 3;
        return;
    case CAMP_ANIM_ENTRY_WAIT_INIT:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 4;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_ENTRY_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}


/* Equip page entry animation: plays camp/EQUIP/anm/if_c_equ01.anm (sound 3) for root command 15 from page 1; state 45
 * / 46 is also taken by the Persona list (command 4 from page 1). */
// FUN_00120fd0
void h_campUpdateEquipMainAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->animationState = 2;
        return;
    case CAMP_ANIM_ENTRY_CREATE:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/EQUIP/anm/if_c_equ01.anm");
        work->animationState = 3;
        return;
    case CAMP_ANIM_ENTRY_WAIT_INIT:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 4;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_ENTRY_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Skill page target list animation: plays camp/skill/anm/if_c_skl02.anm (sound 5) when the cast target window opens
 * (root command 14 from page 13). */
// FUN_00121180
void h_campUpdateSkillDetailAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/skill/anm/if_c_skl02.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[1];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 2; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[2] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
            work->transitionComplete = 1;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Equip page item list animation: plays camp/EQUIP/anm/if_c_equ02.anm (sound 5) when the item list opens (root
 * command 16 from page 15). */
// FUN_00121300
void h_campUpdateEquipDetailAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/EQUIP/anm/if_c_equ02.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[1];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 2; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[2] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
            work->transitionComplete = 1;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Skill blend (state 43 / 44, root command 13 from page 14): fades child animation 2 out in steps while child 1 stays
 * opaque and flags transitionComplete; used when the cast target window closes back to the skill list. */
// FUN_00121480
void h_campUpdateSkillEquipBlend(KwlnTask* task)
{
    CampMenuWork* work;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.8f);
        work->animationState = 1;
        return;
    case 1:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.6f);
        work->animationState = 2;
        return;
    case CAMP_ANIM_BLEND_TO_40:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.4f);
        work->animationState = 3;
    case CAMP_ANIM_BLEND_TO_20:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.2f);
        work->animationState = 4;
    case CAMP_ANIM_BLEND_TO_ZERO:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.0f);
        kwlnTaskDestroyWithHierarchy(work->childTasks[2]);
        work->childTasks[2] = NULL;
        work->transitionComplete = 1;
        work->animationState = 999;
        return;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Equip exit blend (state 49 / 50, command 15 from page 16): the same stepwise blend when the Equip item list returns
 * to the categories. */
// FUN_00121600
void h_campUpdateSkillEquipExitBlend(KwlnTask* task)
{
    CampMenuWork* work;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.8f);
        work->animationState = 1;
        return;
    case 1:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.6f);
        work->animationState = 2;
        return;
    case CAMP_ANIM_BLEND_TO_40:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.4f);
        work->animationState = 3;
    case CAMP_ANIM_BLEND_TO_20:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.2f);
        work->animationState = 4;
    case CAMP_ANIM_BLEND_TO_ZERO:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.0f);
        kwlnTaskDestroyWithHierarchy(work->childTasks[2]);
        work->childTasks[2] = NULL;
        work->transitionComplete = 1;
        work->animationState = 999;
        return;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Persona page entry animation: plays camp/persona/anm/if_c_per01.anm (sound 3); no request path selects its state
 * (51), it never ran. */
// FUN_00121780
void h_campUpdatePersonaMainAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->animationState = 2;
        return;
    case CAMP_ANIM_ENTRY_CREATE:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/persona/anm/if_c_per01.anm");
        work->animationState = 3;
        return;
    case CAMP_ANIM_ENTRY_WAIT_INIT:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 4;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_ENTRY_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}


/* Persona page detail animation: plays camp/persona/anm/if_c_per02.anm (sound 5) when the list moves to the persona
 * details (root command 5 from page 4). */
// FUN_00121930
void h_campUpdatePersonaDetailAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/persona/anm/if_c_per02.anm");
        work->animationState = 1;
        return;
    case 1:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->animationState = 2;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        return;
    case CAMP_ANIM_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[1];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 2; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[2] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
            work->transitionComplete = 1;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Persona blend (state 55 / 56, command 4 from page 5): the stepwise blend when the detail view returns to the
 * persona list. */
// FUN_00121ab0
void h_campUpdatePersonaBlend(KwlnTask* task)
{
    CampMenuWork* work;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.8f);
        work->animationState = 1;
        return;
    case 1:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.6f);
        work->animationState = 2;
        return;
    case CAMP_ANIM_BLEND_TO_40:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.4f);
        work->animationState = 3;
    case CAMP_ANIM_BLEND_TO_20:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.2f);
        work->animationState = 4;
    case CAMP_ANIM_BLEND_TO_ZERO:
        H_Maestro_SetAlphaMult(work->childTasks[1], 1.0f);
        H_Maestro_SetAlphaMult(work->childTasks[2], 0.0f);
        kwlnTaskDestroyWithHierarchy(work->childTasks[2]);
        work->childTasks[2] = NULL;
        work->transitionComplete = 1;
        work->animationState = 999;
        return;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* System page entry animation: plays camp/system/anm/if_c_sys01.anm (sound 3) when the page opens from the root menu
 * (root command 6 from page 1). */
// FUN_00121c30
void h_campUpdateSystemMainAnimation(KwlnTask* task)
{
    CampMenuWork* work;
    KwlnTask* child;
    KwlnTask** slot;
    s32 i;

    work = task->workData;
    switch (work->animationState) {
    case 0:
        work->animationState = 1;
        return;
    case 1:
        work->animationState = 2;
        return;
    case CAMP_ANIM_ENTRY_CREATE:
        work->activeAnimation = H_Maestro_CreateTask(
            task, KWLN_PRIO_MAESTRO_18BD, "camp/system/anm/if_c_sys01.anm");
        work->animationState = 3;
        return;
    case CAMP_ANIM_ENTRY_WAIT_INIT:
        if (H_Maestro_FinishedInit(work->activeAnimation) != 1) {
            return;
        }
        H_Maestro_RequestDraw(work->activeAnimation);
        H_Maestro_SetHoldAtEnd(work->activeAnimation, 1);
        work->transitionComplete = 1;
        work->timer = 0x18;
        work->animationState = 4;
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 3);
        return;
    case CAMP_ANIM_ENTRY_WAIT_END:
        if (H_Maestro_IsAnimationFinished(work->activeAnimation) != 0) {
            child = work->childTasks[0];
            if (child != NULL) {
                H_Maestro_SetAlphaMult(child, 0.0f);
            }
            for (i = 1; i < 10; i++) {
                slot = &work->childTasks[i];
                if (*slot != NULL) {
                    kwlnTaskDestroyWithHierarchy(*slot);
                    *slot = NULL;
                }
            }
            work->childTasks[1] = work->activeAnimation;
            work->activeAnimation = NULL;
            work->animationState = 999;
        }
        break;
    case CAMP_ANIM_DONE:
        return;
    }
}

/* Page transition request of the PC kani side panel control task: command is the target menu page; with the current
 * page word (work + 0xc) it picks the panel state (1, 7, 9, 11 or 13) and then stores the command as the new current
 * page. */
// FUN_00121de0
u32 h_campRequestPcKaniTransition(KwlnTask* task, u32 command)
{
    CampMenuWork* work;
    u32 timer;

    work = task->workData;
    switch (command)
    {
    case CAMP_PAGE_CLOSE:
        work->state = 11;
        break;
    case CAMP_PAGE_ROOT:
        switch (work->timer)
        {
        case CAMP_PAGE_CLOSE:
            work->state = 1;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->state = 9;
            break;
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
        case CAMP_PAGE_EQUIP_CATEGORIES:
        case CAMP_PAGE_EQUIP_ITEMS:
            work->state = 9;
            break;
        case CAMP_PAGE_PERSONA_DETAIL:
            work->state = 9;
            break;
        }
        break;
    case CAMP_PAGE_STATUS:
        switch (work->timer)
        {
        case CAMP_PAGE_CLOSE:
            work->state = 1;
            break;
        case CAMP_PAGE_ROOT:
        case CAMP_PAGE_STATUS:
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->state = 7;
            break;
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
            work->state = 9;
            break;
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
            break;
        }
        break;
    case CAMP_PAGE_STATUS_PERSONA:
        switch (work->timer)
        {
        case CAMP_PAGE_CLOSE:
        case CAMP_PAGE_ROOT:
            break;
        case CAMP_PAGE_STATUS:
            work->state = 5;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
            break;
        }
        break;
    case CAMP_PAGE_PERSONA_LIST:
    case CAMP_PAGE_PERSONA_DETAIL:
    case CAMP_PAGE_SYSTEM:
    case CAMP_PAGE_SOCIAL_LIST:
    case CAMP_PAGE_SOCIAL_DETAIL:
    case CAMP_PAGE_EQUIP_CATEGORIES:
    case CAMP_PAGE_EQUIP_ITEMS:
        switch (work->timer)
        {
        case CAMP_PAGE_CLOSE:
            break;
        case CAMP_PAGE_ROOT:
            work->state = 11;
            break;
        case CAMP_PAGE_STATUS:
            work->state = 11;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
            break;
        }
        break;
    case CAMP_PAGE_ITEMS:
        switch (work->timer)
        {
        case CAMP_PAGE_CLOSE:
            break;
        case CAMP_PAGE_ROOT:
            work->state = 13;
            break;
        case CAMP_PAGE_STATUS:
        case CAMP_PAGE_STATUS_PERSONA:
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
            break;
        }
        break;
    case CAMP_PAGE_SKILL_LIST:
        switch (work->timer)
        {
        case CAMP_PAGE_CLOSE:
            break;
        case CAMP_PAGE_ROOT:
            work->state = 13;
            break;
        case CAMP_PAGE_STATUS:
        case CAMP_PAGE_STATUS_PERSONA:
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
            break;
        }
        break;
    }
    work->timer = command;
    return 1;
}

/* Update of the camp side panel transition task: steps the panel records and draws the status screen while the panel
 * slides. */
// FUN_00121ff0
void* h_campUpdatePanelTransition(KwlnTask* task)
{
    CampPanelTransitionWork* work = task->workData;
    CampVec2 position;
    CampVec2 basePosition;
    s32 frame;
    s32 fade;

    switch (work->state) {
    case 0:
        if (work->visible != 0) {
            position.x = 30.0f;
            position.y = 219.0f;
            h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, 0);
        }
        break;
    case 1:
        work->state = 2;
        work->timer = 0;
        break;
    case CAMP_PC_PANEL_ENTER:
        if (++work->timer == 21) {
            work->state = 0;
        }
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 0, work->timer, 0);
        work->visible = 1;
        break;
    case 3:
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, 0);
        work->state = 4;
        break;
    case 4:
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, 0);
        work->state = 0;
        work->visible = 1;
        break;
    case CAMP_PC_PANEL_START_SLIDE_OUT_LEFT:
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, 0);
        work->timer = 0;
        work->state = 6;
        break;
    case CAMP_PC_PANEL_SLIDE_OUT_LEFT:
        if (++work->timer == 8) {
            work->visible = 0;
            work->state = 0;
        }
        frame = work->timer;
        position.x = 30.0f - (f32)(frame * 500 / 8);
        position.y = 219.0f;
        h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, frame * 255 / 8);
        break;
    case CAMP_PC_PANEL_START_SLIDE_IN_LEFT:
        work->timer = 0;
        work->state = 8;
        break;
    case CAMP_PC_PANEL_SLIDE_IN_LEFT:
        if (++work->timer == 8) {
            work->visible = 1;
            work->state = 0;
        }
        frame = work->timer;
        position.x = 30.0f - (f32)(500 - frame * 500 / 8);
        position.y = 219.0f;
        h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, 255 - frame * 255 / 8);
        break;
    case CAMP_PC_PANEL_START_FADE_IN:
        work->state = 10;
        work->timer = 0;
        break;
    case CAMP_PC_PANEL_FADE_IN:
        if (++work->timer == 20) {
            work->visible = 1;
            work->state = 0;
        }
        fade = 255 - work->timer * 255 / 20;
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, fade);
        break;
    case CAMP_PC_PANEL_START_FADE_OUT:
        if (work->visible == 0) {
            work->state = 0;
        } else {
            position.x = 30.0f;
            position.y = 219.0f;
            work->timer = 0;
            h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, 0);
            work->state = 12;
        }
        break;
    case CAMP_PC_PANEL_FADE_OUT:
        if (++work->timer == 10) {
            work->visible = 0;
            work->state = 0;
        }
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, work->timer * 255 / 10);
        break;
    case CAMP_PC_PANEL_START_EXIT_RIGHT:
        if (work->visible == 0) {
            work->state = 0;
        } else {
            position.x = 30.0f;
            position.y = 219.0f;
            work->timer = 0;
            h_campStatusDrawScreen(position, position, 100.0f, work->drawId, 1, 0, 0);
            work->state = 14;
        }
        break;
    case CAMP_PC_PANEL_EXIT_RIGHT:
        frame = ++work->timer;
        if (frame == 8) {
            work->visible = 0;
            work->state = 0;
        } else {
            position.x = 30.0f;
            position.y = 219.0f;
            fade = 0;
            if (frame >= 3) {
                s32 elapsed = frame - 3;
                position.x = 30.0f + (f32)(elapsed * 400 / 5);
                position.y = 219.0f;
                fade = elapsed * 255 / 5;
            }
            basePosition.x = 30.0f;
            basePosition.y = 219.0f;
            h_campStatusDrawScreen(position, basePosition, 100.0f, work->drawId, 1, 0, fade);
        }
        break;
    }
    return NULL;
}
void h_campStatusDrawRankValue(CampVec2 position, f32 scale, s32 row, s32 value, s32 extra, s32 alpha);
void* h_campStatusUpdatePcStatusRootTask(KwlnTask* task);
void* h_campStatusUpdatePersonaDrawTask(KwlnTask* task);
/* Fade XY order: h_campStatusDrawSp nd637/1020B -> nd591/1024B. */

extern void h_campPersonaDispCtlSetPersona(KwlnTask* task, u32 personaId, u32 tint);
extern f32 sinf(f32 angle);
extern f32 cosf(f32 angle);
extern void h_campStatusDrawPersonaLevel(CampVec2 position, f32 depth, DatPersonaWork* personaData,
                         s32 fade);
extern void h_campStatusDrawPersonaNameAndRing(CampVec2 position, f32 depth, DatPersonaWork* persona,
                         s32 fade);
extern void* h_campStatusUpdatePcStatusPartsTask(KwlnTask* task);
void h_campStatusDrawPanelFrame(s16 pcId, CampVec2 position, s32 alpha);
extern u32 datPersonaRemoveHeroPersona(s16 heroPersonaIdx);

typedef struct CampStatusWork
{
    s32 state;
    s32 selectedScreen;
    s32 timer;
    s32 command;
    s32 alpha;
    KwlnTask* child;
    s32 transitionTimer;
    s32 inputResult;
    s32 unused20;
    KwlnTask* partsTask;
    void* resource;
    s32 scrollY;
    s32 appearance;
    s32 pad_34;
    s16 openingTimer;
    s16 mode;
    s16 closeTimer;
    s16 detailTimer;
} CampStatusWork;

extern s32 sCampPoisonParticlePhase;
static s32 sCampStatusGlowFrame; // 007cdf68. 0..19, the phase of the status screen glow


void h_campStatusRenderStatIcon(CampVec2 position, f32 scale,
                                s32 stat, s32 alpha);
void h_campStatusDrawStatLabels(CampVec2 position, f32 scale,
                                DatPersonaWork* persona, s32 alpha);
void h_campStatusDrawStatValues(CampVec2 position, f32 depth,
                                const CampStatPreview* bonus, DatPersonaWork* persona, s32 alpha);
void h_campStatusDrawSkillValues(CampVec2 position, f32 depth,
                                const CampStatPreview* bonus, DatPersonaWork* persona, s32 alpha);
void h_campStatusDrawRankValue(CampVec2 position, f32 scale, s32 row,
                               s32 value, s32 extra, s32 alpha);
typedef struct CampStatusParticle
{
    u8 pad_00[0x10];
    f32 x;
    f32 y;
    s8 alpha;
} CampStatusParticle;

extern s32 sCampStatusScrollX;
/* opt_common_subs off: default/on nd703/1056B -> off nd664/1096B; retained. */

void h_campStatusDrawStatus(CampVec2 position, CampVec2 unused,
                             f32 alpha, s16 pcId, s32 fade);
void h_campStatusDrawStatusTransition(CampVec2 position, f32 alpha,
                                       s16 pcId, s32 phase);
void h_campStatusDrawSp(CampVec2 position, f32 depth, s32 pcId,
                        s32 barOffset, s32 fade);

/* opt_common_subs off: default/on nd767/1048B -> off nd765/1040B; retained. */

/* opt_common_subs off: default/on nd591/1024B -> off nd363/1016B; retained. */










typedef s32 (*CampStatusRawSpriteFn)(void* parent, void* resource,
                                     s32 frame, u32 alpha, f32 x, f32 y,
                                     f32 scale);


/* opt_loop_invariants on: off nd897/1192B -> on nd755/1232B; retained. */

/* opt_loop_invariants on: off nd449/604B -> on nd391/612B; retained. */

/*
 * Status-screen renderer and transition tasks.
 *
 * The retail status UI keeps two small task work areas: the first owns the
 * archive/texture used by the PC status parts task, while the second drives
 * the animated stat panel.  Keep the offsets explicit here; these layouts are
 * shared with the callbacks registered by the surrounding camp code.
 */
typedef struct CampStatusPartsWork
{
    u32 state;                 /* 0x00 */
    CampVec2 position;         /* 0x04 */
    s16 alpha;                 /* 0x0c */
    s16 mode;                  /* 0x0e */
    s16 screen;                /* 0x10 */
    s16 detailFrame;           /* 0x12 */
    u32 flags;                 /* 0x14 */
    u32 ready;                 /* 0x18 */
    s32 result;                /* 0x1c */
    u32 unused20;                // 0x20. Only h_campStatusCreatePartsTask stores 1, nothing reads it
    KwlnTask* partsTask;       /* 0x24: the "H_PcStatusParts00" child (created at 00126bd4) */
    u32 pad_28[4];         /* 0x28..0x34 */
    void* ownedResource;       /* 0x38 */
    void* archive;             /* 0x3c */
    void* parsedResource;      /* 0x40 */
    f32 scrollY;               /* 0x44 */
} CampStatusPartsWork;

typedef struct CampStatusPanelWork
{
    u32 state;                 /* 0x00 */
    CampVec2 position;         /* 0x04 */
    s16 alpha;                 /* 0x0c */
    s16 priorityMode;          /* 0x0e */
    s16 animationFrame;        /* 0x10 */
    s16 panelMode;             /* 0x12 */
    s32 result;                /* 0x14 */
    u32 ready;                 /* 0x18 */
    KwlnTask* child;           /* 0x1c */
} CampStatusPanelWork;

typedef struct CampStatusVertex
{
    RwV3d position;
    f32 cameraZ;
    f32 u;
    f32 v;
    f32 recipZ;
    f32 pad0;
    RwRGBAReal color;
    RwV3d normal;
    f32 pad1;
} CampStatusVertex;

/* The real callee returns u8 but its callers test the full word (no andi after the call). */





/* Retail panel frame: seventeen status sprites, two footer sprites, and the
 * formatted footer text, with resource and frame selections from retail. */






void h_campStatusRenderMode(CampVec2 position, f32 scale, DatPersonaWork* persona,
                            s32 mode, s32 frame, s32 alpha);
/* opt_common_subs off: default/on nd634/920B -> off nd614/944B; retained. */






void h_campStatusDrawTransition(CampVec2 position, f32 scale,
                                DatPersonaWork* persona, s32 frame);
void h_campStatusDrawEntering(CampVec2 position, f32 scale,
                              void* persona, s32 frame);
void h_campStatusDrawSteady(CampVec2 position, f32 scale,
                            void* personaData, s32 alpha);








/* opt_loop_invariants on: off nd1115/1508B -> on nd1088/1520B; retained. */
/*
 * Persona status draw task.
 *
 * The retail callback owns the asynchronous archive used by the status
 * carousel and keeps the selected hero-persona list in the task work area.
 * The state values below mirror the observed loading, draw, transition, and
 * close phases; offsets are kept explicit because the task is shared with
 * the destroy/create callbacks above.
 */

typedef s32 (*CampStatusSpriteDrawFn)(void* parent, void* resource,
                                      s32 frame, u32 alpha, f32 x, f32 y,
                                      f32 scale);
typedef KwlnTask* (*CampStatusPersonaChildCreateFn)(KwlnTask* parent,
                                                    u32 priority,
                                                    u32 personaId, u32 mode,
                                                    f32 alpha);

#define campStatusSetListPosition(position, row, selected, alternate) \
    do { \
        (position).x = (alternate) != 0 ? -11.0f : 119.0f; \
        (position).y = (alternate) != 0 ? 63.0f : 73.0f; \
        (position).y += (f32)((row) * 29); \
        if ((selected) != 0) (position).x += 21.0f; \
    } while (0)






/* Retail 0x1313e0 uses the direct child-create call; case 1 reloads archive
 * state at 0x13132c/0x131368/0x1313a4, and case 3 reloads records at
 * 0x131504/0x1315f0/0x13169c/0x1316e8. */



#include "libm.h"








extern void h_campStatusDrawPersona(CampVec2 position, CampVec2 otherPosition,
                         f32 depth, DatPersonaWork* persona,
                         s32 mode, s32 frame, s32 fade);
extern void* h_campUpdatePanelTransition(KwlnTask* task);


typedef struct CampPersonaKaniWork
{
    s32 state;
    s32 pad_04;
    s32 timer;
    s32 command;
    DatPersonaWork* persona;
    s32 visible;
    u16 pcId;
    s16 screen;
} CampPersonaKaniWork;

// FUN_00122630
void h_campDestroyPcKaniControlTask(KwlnTask* task)
{
    RwFree(task->workData);
}
// FUN_00122660
KwlnTask* h_campCreatePcKaniControlTask(KwlnTask* parent)
{
    CampPanelTransitionWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(*work), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "h_camp_pc_kani_control", KWLN_PRIO_ETC_DRAW_PLUS_2,
                          h_campUpdatePanelTransition, h_campDestroyPcKaniControlTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->page = 0;
    work->drawId = 1;
    return task;
}
/* Request a page transition of the persona kani side panel control task (command = menu page id). */
// FUN_00122710
u32 h_campRequestPersonaKaniTransition(KwlnTask* task, u32 command)
{
    CampPanelTransitionWork* work;

    work = task->workData;
    switch (command) {
    case CAMP_PAGE_CLOSE:
        work->state = 5;
        break;
    case CAMP_PAGE_ROOT:
        switch (work->page) {
        case CAMP_PAGE_CLOSE:
            work->state = 1;
            break;
        case CAMP_PAGE_ROOT:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_SKILL_TARGETS:
            break;
        case CAMP_PAGE_STATUS:
            work->state = 3;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->state = 13;
            break;
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
        case CAMP_PAGE_EQUIP_CATEGORIES:
        case CAMP_PAGE_EQUIP_ITEMS:
            work->state = 3;
            break;
        }
        break;
    case CAMP_PAGE_STATUS:
        switch (work->page) {
        case CAMP_PAGE_CLOSE:
        case CAMP_PAGE_STATUS:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
            break;
        case CAMP_PAGE_ROOT:
            work->state = 5;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->state = 11;
            break;
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
            work->state = 3;
            break;
        }
        break;
    case CAMP_PAGE_STATUS_PERSONA:
        switch (work->page) {
        case CAMP_PAGE_CLOSE:
        case CAMP_PAGE_ROOT:
        case CAMP_PAGE_STATUS_PERSONA:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
            break;
        case CAMP_PAGE_STATUS:
            work->state = 9;
            break;
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
            work->state = 3;
            break;
        }
        break;
    case CAMP_PAGE_PERSONA_LIST:
    case CAMP_PAGE_PERSONA_DETAIL:
    case CAMP_PAGE_SYSTEM:
        switch (work->page) {
        case CAMP_PAGE_CLOSE:
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
        case CAMP_PAGE_ITEMS:
        case CAMP_PAGE_ITEM_TARGETS:
        case CAMP_PAGE_ITEM_EQUIPMENT:
        case CAMP_PAGE_ITEM_KEY_ITEMS:
        case CAMP_PAGE_SKILL_LIST:
            break;
        case CAMP_PAGE_ROOT:
            work->state = 5;
            break;
        case CAMP_PAGE_STATUS:
            work->state = 5;
            break;
        case CAMP_PAGE_STATUS_PERSONA:
            work->state = 5;
            break;
        }
        break;
    case CAMP_PAGE_SOCIAL_LIST:
    case CAMP_PAGE_SOCIAL_DETAIL:
    case CAMP_PAGE_ITEMS:
    case CAMP_PAGE_EQUIP_CATEGORIES:
    case CAMP_PAGE_EQUIP_ITEMS:
        switch (work->page) {
        case CAMP_PAGE_CLOSE:
        case CAMP_PAGE_STATUS:
        case CAMP_PAGE_STATUS_PERSONA:
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
            break;
        case CAMP_PAGE_ROOT:
            work->state = 5;
            break;
        }
        break;
    case CAMP_PAGE_ITEM_TARGETS:
    case CAMP_PAGE_ITEM_EQUIPMENT:
    case CAMP_PAGE_ITEM_KEY_ITEMS:
    case CAMP_PAGE_SKILL_TARGETS:
        break;
    case CAMP_PAGE_SKILL_LIST:
        switch (work->page) {
        case CAMP_PAGE_CLOSE:
        case CAMP_PAGE_STATUS:
        case CAMP_PAGE_STATUS_PERSONA:
        case CAMP_PAGE_PERSONA_LIST:
        case CAMP_PAGE_PERSONA_DETAIL:
        case CAMP_PAGE_SYSTEM:
        case CAMP_PAGE_SOCIAL_LIST:
        case CAMP_PAGE_SOCIAL_DETAIL:
            break;
        case CAMP_PAGE_ROOT:
            work->state = 7;
            break;
        }
        break;
    }
    work->page = command;
    return 1;
}
// FUN_00122940
void* h_campUpdatePersonaKaniControlTask(KwlnTask* task)
{
    CampPersonaKaniWork* work = task->workData;
    CampVec2 position;
    CampVec2 basePosition;
    s32 frame;
    s32 fade;

    work->persona = datPersonaGetByPcId(work->pcId);
    switch (work->state) {
    case 0:
        if (work->visible) {
            switch (work->screen) {
            case 0:
                position.x = 30.0f;
                position.y = 219.0f;
                h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, 0);
                break;
            case 1:
                position.x = 12.0f;
                position.y = 96.0f;
                h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, 0);
                break;
            }
        }
        break;
    case 1:
        work->state = 2;
        work->timer = 0;
        break;
    case CAMP_PERSONA_PANEL_ENTER:
        if (++work->timer == 30) {
            work->screen = 0;
            work->state = 0;
        }
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawPersona(position, position, 100.0f, work->persona, 0, work->timer, 0);
        work->visible = 1;
        break;
    case CAMP_PERSONA_PANEL_START_FADE_IN:
        work->state = 4;
        work->timer = 0;
        break;
    case CAMP_PERSONA_PANEL_FADE_IN:
        if (++work->timer == 20) {
            work->visible = 1;
            work->state = 0;
            work->screen = 0;
        }
        fade = 255 - work->timer * 255 / 20;
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, fade);
        break;
    case CAMP_PERSONA_PANEL_START_FADE_OUT:
        if (work->visible == 0) {
            work->state = 0;
        } else {
            position.x = 30.0f;
            position.y = 219.0f;
            work->timer = 0;
            h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, 0);
            work->state = 6;
        }
        break;
    case CAMP_PERSONA_PANEL_FADE_OUT:
        if (++work->timer == 20) {
            work->visible = 0;
            work->state = 0;
            work->screen = 0;
        }
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, work->timer * 255 / 20);
        break;
    case CAMP_PERSONA_PANEL_START_EXIT_RIGHT:
        if (work->visible == 0) {
            work->state = 0;
        } else {
            position.x = 30.0f;
            position.y = 219.0f;
            work->timer = 0;
            h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, 0);
            work->state = 8;
        }
        break;
    case CAMP_PERSONA_PANEL_EXIT_RIGHT:
        frame = ++work->timer;
        if (frame == 8) {
            work->visible = 0;
            work->state = 0;
            work->screen = 0;
        } else {
            position.x = 30.0f;
            position.y = 219.0f;
            fade = 0;
            if (frame >= 3) {
                s32 elapsed = frame - 3;
                position.x = 30.0f + (f32)(elapsed * 400 / 5);
                position.y = 219.0f;
                fade = elapsed * 255 / 5;
            }
            basePosition.x = 30.0f;
            basePosition.y = 219.0f;
            h_campStatusDrawPersona(position, basePosition, 100.0f, work->persona, 1, 0, fade);
        }
        break;
    case CAMP_PERSONA_PANEL_START_DETAIL_IN:
        work->state = 10;
        work->timer = 0;
        /* fall through */
    case CAMP_PERSONA_PANEL_DETAIL_IN:
        if (++work->timer == 10) {
            work->visible = 1;
            work->state = 0;
            work->screen = 1;
        }
        frame = work->timer;
        fade = 255 - frame * 255 / 10;
        position.x = 12.0f + (f32)((10 - frame) * 800 / 20);
        position.y = 96.0f;
        h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, fade);
        break;
    case CAMP_PERSONA_PANEL_START_DETAIL_OUT:
        work->state = 12;
        work->timer = 0;
        /* fall through */
    case CAMP_PERSONA_PANEL_DETAIL_OUT:
        if (++work->timer == 10) {
            work->visible = 0;
            work->state = 0;
            work->screen = 1;
        }
        frame = work->timer;
        position.x = 12.0f + (f32)(frame * 800 / 10);
        position.y = 96.0f;
        h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, frame * 255 / 10);
        break;
    case CAMP_PERSONA_PANEL_START_RETURN_CROSSFADE:
        work->state = 14;
        work->timer = 0;
        /* fall through */
    case CAMP_PERSONA_PANEL_RETURN_CROSSFADE:
        if (++work->timer == 20) {
            work->visible = 1;
            work->state = 0;
            work->screen = 0;
        }
        fade = work->timer * 255 / 20;
        position.x = 12.0f;
        position.y = 96.0f;
        h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, fade);
        fade = 255 - fade;
        position.x = 30.0f;
        position.y = 219.0f;
        h_campStatusDrawPersona(position, position, 100.0f, work->persona, 1, 0, fade);
        break;
    }
    return NULL;
}
// FUN_00122fd0. Destroy callback of the "h_camp_persona_kani_control" task
void h_campPersonaDestroyKaniControlTask(KwlnTask* task)
{
    RwFree(task->workData);
}

/* Creates the "h_camp_persona_kani_control" task (the persona side panel control) for a persona, starting with
 * command 0 and pcId 1. */
// FUN_00123000
KwlnTask* h_campPersonaCreateKaniControlTask(KwlnTask* parent, DatPersonaWork* persona)
{
    CampPersonaKaniWork* workData;
    KwlnTask* task;

    workData = (CampPersonaKaniWork*)RwCalloc(1, sizeof(CampPersonaKaniWork), 0x40000);
    if (workData == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "h_camp_persona_kani_control", KWLN_PRIO_ETC_DRAW_PLUS_2, h_campUpdatePersonaKaniControlTask, h_campPersonaDestroyKaniControlTask, workData);
    if (task == NULL) {
        return NULL;
    }
    workData->command = 0;
    workData->persona = persona;
    workData->pcId = 1;
    return task;
}
#include "../src/Camp/_h_camp_status.c"
#include "../src/Camp/_h_camp_persona.c"
#include "../src/Camp/_h_camp_comu.c"
#include "../src/Camp/_h_camp_system.c"
#include "../src/Camp/_h_camp_fr_status.c"
