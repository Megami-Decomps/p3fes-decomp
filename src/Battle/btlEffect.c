#include "Battle/btlEffect.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "rw/std/stdlib.h"
#include "Graphics/Model/mdlManager.h"
#include "Battle/btlPacketCreators.h"
#include "Battle/btlCastMessage.h"
#include "include_asm.h"
#include "Battle/btlFormation.h"
#include "Battle/btlFormationState.h"
#include "Battle/btlAction.h"
#include "Battle/btlFade.h"
#include "Battle/btlUnit.h"
#include "Battle/btlTarget.h"
#include "Battle/battle.h"
#include "Battle/btlVoice.h"
#include "Battle/btlCallsCommon.h"
#include "Battle/btlMain.h"
#include "Battle/btlBoss.h"
#include "Main/g_data.h"
#include "Script/scrTraceCode.h"
#include "Battle/btlEffectTwinTypes.h"
#include "Battle/btlSkillData.h"
#include "Battle/btlMessageIds.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "h_pad.h"
#include "h_fade.h"
#include "h_cdvd.h"
#include "fr_font_internal.h"
#include "Battle/btlEfficacy.h"
#include "Yajima/y_timeLimit.h"
#include "Graphics/Model/mdlEffect.h"
#include "Battle/btlBossElizabeth.h"
#include "temporary.h"
#include "Script/scrScriptProcess.h"
#include "Battle/btlPacket.h"
#include "itfMesManager.h"
#include "Kernel/Kwln/kwln.h"
#include "GameIds/elementIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/skillIds.h"
#include "GameIds/btlCommandIds.h"
#include "GameIds/encountIds.h"
#include "Main/Battle/Data/datBuffIds.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Panel/bp_rootIds.h"
/* Old-style on purpose: the skill-slot count is the constant 8 (datCalc.c defines it with no parameter) and retail's call sites here still pass the
 * unit's DatUnit*, which a prototype rejects. */
extern u32 datCalcGetUnitSkillSlotCount();
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */












/* Retail formation reference recovery, retained NONMATCHING until codegen cleanup. */
typedef u8 bool;
typedef void undefined;
typedef struct BtlFormationWork {
  u32 state;
  u32 list;
  u32 argument5;
  u8 padding0c[4];
  s32 sentinel;
  u8 random;
  u8 padding15[3];
  u32 argument3;
  u32 argument4;
  u8 padding20[0x34];
  u16 count;
  u16 padding56;
  u32 items;
} BtlFormationWork;


#ifndef CONCAT44
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern const char* datGetItemName(s16 id, s16 rank);
typedef struct FormationUpdateResult {
  u32 flags;
  s32 state;
  u16 value0;
  u16 value1;
  u16 value2;
  u16 value3;
  u32 value4;
} FormationUpdateResult;
extern BtlPacket* btlPacketFindWaitingByUid(u64 uid, u64 mask);
extern s32 btlTargetCanToggleRush(void);
extern void mdlDraw(Model* mdl);
/* Old-style on purpose (measured): retail calls these two without narrowing or, for func_0045a430, without an argument; the prototypes in
 * y_timeLimit.h (char / u8 parameters) add the andi (Y_TimeLimit_SetPaused: btlTimeLimitSetPaused nd 19) and reject the no-argument call.
 * They stay under their address spelling: func_0045a430 is Y_TimeLimit_SetFrozen and func_0045af70 is Y_TimeLimit_SetPaused, and a
 * second declaration under the real name would redeclare the header's prototype (171 COMPILE_ERRORs). */
extern void func_0045a430();
extern void func_0045af70();
extern FormationMenuState gBtlEffectListMenuRoot;
typedef s32 (*BtlAiConditionTest)(BtlAction* action, u32 conditionValue);
extern FormationMenuState* gBtlEffectListMenuChildren[];
extern char* gBtlCommandNames[];
extern char* gBtlEffectBedPaths[];
// Provisional name: the table length is unknown (it is declared char*[1]) and only the first entry was verified
extern char* gBtlEffectShadowBedPaths[1];


/* Target forward declarations. */
extern void btlFormationResetState(BtlFormationWork* work);
extern void btlFormationUpdateEntryEffects(void* formation);
extern void btlFormationDrawEntries(void* formation);
/* Work of the formation dispatch packet: the three arguments handed on to mdlEffectSetSelectedUnitsTriple. */
typedef struct BtlFormationDispatchWork {
    BtlUnit* first;
    BtlUnit* second;
    BtlUnit* third;
} BtlFormationDispatchWork;

extern u32 btlFormationDispatchArgs(void* workData);
static u32 btlEffectListMenuHandleInput(FormationMenuState* menu);
extern void btlTargetSelectionCollectUnits(BtlAction *action,BtlTargetSelection *selection,u8 sideFlags,u8 filterFlags,u32 statusMask);
extern u16 btlTargetSelectionCollectForSkill(BtlAction* action, BtlTargetSelection* selection, u16 skillId, s32 swapSides);
extern u32 btlCond_MYHP(BtlAction* action, u32 percent);
extern u32 btlCond_MYUSESKIL(BtlAction* action, u32 skillId);
extern u32 btlCond_MYUSEATTR(BtlAction* action, u32 targetId);
static u16 sBtlEffectQuadIndices[6] = {0, 1, 2, 0, 2, 3};
extern const char* gBtlEffectListMenuLabels[]; /* the formation menu labels */
// The caller passes two 32-bit resource identifiers.

























/* W322 probe: btlFormationGetEntryRotation with opt_common_subs off improved normalized_diff 389 -> 372 (object 680/688). */




typedef struct FormationLoadWork {
  BtlFormationState* state;
  u32 request;
  u32 source;
  u16 flags;
  u16 padding;
} FormationLoadWork;












/* W357 measured btlEffectDrawAll: opt_propagation off nd224/480B -> nd222/480B; window 480B. */
#pragma opt_propagation off
static inline u32 btlEffectAndBaseFirst(u32 base, u32 mask)
{
  return base & mask;
}
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */




/* Per-draw pass over gBtl->effectList: fades each effect node's colour by its fadeStep (flag 0x100 fade-out), updates
 * and draws its formation entries (btlFormationUpdateEntryEffects, btlFormationDrawEntries) unless the node is frozen
 * (flag 0x40). */
// FUN_002BB3A0
void btlEffectDrawAll(void)
{
    BtlEffectNode* node;
    u32 color;
    u16 flags;
    u32 step;

    for (node = gBtl->effectList; node != NULL; node = node->next) {
        color = node->color;
        flags = node->flags;
        if ((flags & BTLEFFECT_NODE_FLAG_FROZEN) == 0) {
            if ((flags & BTLEFFECT_NODE_FLAG_FADE_OUT) != 0) {
                if ((u32)node->fadeStep * 0x1000000 < (color & 0xff000000)) {
                    color = color - (u32)node->fadeStep * 0x1000000;
                } else {
                    color = color & 0xffffff;
                    node->flags = flags & 0xfe7f;
                }
            } else if ((flags & BTLEFFECT_NODE_FLAG_FADE_IN) != 0) {
                step = (u32)node->fadeStep * 0x1000000;
                if (step < -btlEffectAndBaseFirst(color, 0xff000000) - 0x1000000) {
                    color = color + step;
                } else {
                    color = color & 0xffffff | 0xff000000;
                    node->flags = flags & 0xfe7f;
                }
            }
            if ((node->flags & (BTLEFFECT_NODE_FLAG_ACTIVE | BTLEFFECT_NODE_FLAG_UPDATE)) ==
                (BTLEFFECT_NODE_FLAG_ACTIVE | BTLEFFECT_NODE_FLAG_UPDATE)) {
                if (node->model != NULL) {
                    mdlUpdate(node->model);
                }
                if (node->effect != NULL) {
                    mdlEffectCommitTreeFrame(node->effect);
                }
                if (node->formation != NULL) {
                    btlFormationUpdateEntryEffects(node->formation);
                }
            }
        }
        if (((node->flags & (BTLEFFECT_NODE_FLAG_ACTIVE | BTLEFFECT_NODE_FLAG_DRAW)) ==
             (BTLEFFECT_NODE_FLAG_ACTIVE | BTLEFFECT_NODE_FLAG_DRAW)) && ((color & 0xff000000) != 0)) {
            if (node->model != NULL) {
                u32 tint = color;
                mdlSetColor(node->model, (const RwRGBA*)&tint);
                mdlDraw(node->model);
            }
            if (node->effect != NULL) {
                mdlEffectApplyPackedColor(node->effect, color);
                mdlEffectFlushTreeFrame(node->effect);
            }
            if (node->formation != NULL) {
                ((BtlEffectFormation*)node->formation)->color = color;
                btlFormationDrawEntries(node->formation);
            }
        }
        node->color = color;
        node->counter = node->counter + 1;
    }
}
#pragma opt_propagation on

// FUN_002BB580
void btlEffectResetEntry(u16 *node)

{
    BtlEffectNode *nodeState = (BtlEffectNode *)(node);
  if (((BtlEffectNode *)(node))->formation != NULL) {
    btlFormationResetState((BtlFormationWork *)((BtlEffectNode *)(node))->formation);
    nodeState->formation = NULL;
  }
  if (((BtlEffectNode *)(node))->effect != NULL) {
    mdlEffectDestroyWithNodes(((BtlEffectNode *)(node))->effect);
    nodeState->effect = NULL;
  }
  if (((BtlEffectNode *)(node))->model != NULL) {
    mdlDestroy(((BtlEffectNode *)(node))->model);
    nodeState->model = NULL;
  }
  ((BtlEffectNode *)(node))->color = 0xffffffff;
  ((BtlEffectNode *)(node))->fadeStep = 0x14;
  ((BtlEffectNode *)(node))->counter = 0;
  *node = 0x200;
  return;
}

/* Frees one effect node: resets its formation, effect and model, unlinks it from gBtl->effectList and RwFrees it. */
// FUN_002BB610
void btlEffectReleaseNode(BtlEffectNode* node)
{
    if (node->formation != NULL) {
        btlFormationResetState((BtlFormationWork*)node->formation);
        node->formation = NULL;
    }
    if (node->effect != NULL) {
        mdlEffectDestroyWithNodes(node->effect);
        node->effect = NULL;
    }
    if (node->model != NULL) {
        mdlDestroy(node->model);
        node->model = NULL;
    }
    node->color = 0xffffffff;
    node->fadeStep = 0x14;
    node->counter = 0;
    node->flags = 0x200;
    if (node->next != NULL) {
        node->next->previous = node->previous;
    }
    if (node->previous != NULL) {
        node->previous->next = node->next;
    } else {
        gBtl->effectList = node->next;
    }
    RwFree(node);
}

// FUN_002BB6F0
void btlEffectFormatSkillBedPath(u16 value, char *destination)
{
    if ((((BtlBattleState *)gBtl)->resourceFlags & 1) != 0)
    {
        sprintf(destination, "battle/BTL_TEST.BED");
    }
    else
    {
        sprintf(destination, "%s%03X.BED", "skill/", value);
    }
}

// Provisional name: runev2 noop1-*: called once per battle in the creation flip (1532) together with btlEffectInitNoop / btlPacketInitNoop (same arguments 15ff, 0, d70); none outside a battle; the module word 'btlEffect' still rests on file placement and call position
// FUN_002bb760

void btlEffectCreateNoop(void)

{
  return;
}

// FUN_002BB770
void btlEffectReleaseAllNodes(void)
{
    BtlEffectNode* node;
    BtlEffectNode* next;

    node = gBtl->effectList;
    while (node != NULL) {
        next = node->next;
        btlEffectReleaseNode(node);
        node = next;
    }
    btlEffectReleaseFormationSlots();
}

/* Allocates a unit's effect node pool: the pool object plus 0x30 zeroed effect nodes (colour -1, fade step 0x14,
 * flags 0x200) pushed at the head of gBtl->effectList. */
// FUN_002BB7D0
BtlEffectPool* btlEffectAllocPool(void)
{
    BtlEffectPool* pool;
    u32 index;
    BtlEffectNode* node;

    pool = RwMalloc(sizeof(BtlEffectPool), rwMEMHINTDUR_GLOBAL);
    memset(pool, 0, sizeof(BtlEffectPool));
    for (index = 0; index < 0x30; index = index + 1) {
        node = RwMalloc(sizeof(BtlEffectNode), rwMEMHINTDUR_GLOBAL);
        memset(node, 0, sizeof(BtlEffectNode));
        node->color = -1;
        node->fadeStep = 0x14;
        node->counter = 0;
        node->flags = 0x200;
        node->previous = NULL;
        if (gBtl->effectList != NULL) {
            gBtl->effectList->previous = node;
            node->next = gBtl->effectList;
        } else {
            node->next = NULL;
        }
        gBtl->effectList = node;
        pool->node[index] = node;
    }
    return pool;
}

// FUN_002BB8F0 MATCHING
void btlEffectFreePool(BtlEffectPool* pool)
{
    u32 index;
    BtlEffectNode* node;

    for (index = 0; index < 0x30; index = index + 1) {
        node = pool->node[index];
        btlEffectResetEntry((u16*)node);
        if (node->next != NULL) {
            node->next->previous = node->previous;
        }
        if (node->previous != NULL) {
            node->previous->next = node->next;
        } else {
            gBtl->effectList = node->next;
        }
        RwFree(node);
    }
    RwFree(pool);
}

/* Takes the first entry of the pool whose bit in usedMask is clear: resets its formation, effect and model, restores
 * the default node fields and marks it used; NULL when all 0x30 are in use. */
// FUN_002BB9C0
u16 *btlEffectAllocEntry(int pool)
{
    BtlEffectNode *entryState;
    BtlEffectNodePool *nodePool = (BtlEffectNodePool *)(pool);
  u16 *entry;
  u32 index;
  u32 mask;

  mask = 1;
  index = 0;
  while (index < 0x30) {
    if ((((BtlEffectNodePool *)(pool))->usedMask & mask) == 0) {
      entry = *(u16 * *)&((BtlEffectNodePool *)pool)->nodes[index];
      entryState = (BtlEffectNode *)(entry);
      if (((BtlEffectNode *)(entry))->formation != NULL) {
        btlFormationResetState((BtlFormationWork *)((BtlEffectNode *)(entry))->formation);
        entryState->formation = NULL;
      }
      if (((BtlEffectNode *)(entry))->effect != NULL) {
        mdlEffectDestroyWithNodes(((BtlEffectNode *)(entry))->effect);
        entryState->effect = NULL;
      }
      if (((BtlEffectNode *)(entry))->model != NULL) {
        mdlDestroy(((BtlEffectNode *)(entry))->model);
        entryState->model = NULL;
      }
      ((BtlEffectNode *)(entry))->color = 0xffffffff;
      ((BtlEffectNode *)(entry))->fadeStep = 0x14;
      ((BtlEffectNode *)(entry))->counter = 0;
      *entry = 0x200;
      nodePool->usedMask |= mask;
      return entry;
    }
    mask <<= 1;
    index++;
  }
  return NULL;
}

/* Returns an entry to the pool: resets its formation, effect and model, restores the default node fields and clears
 * its bit in usedMask; 0 when the entry is not in the pool. */
// FUN_002BBAC0
u32 btlEffectFreeEntry(int pool, u16 *entry)
{
    BtlEffectNode *entryState = (BtlEffectNode *)(entry);
  u32 index;
  u32 mask;

  mask = 1;
  index = 0;
  while (index < 0x30) {
    if (*(u16 * *)&((BtlEffectNodePool *)pool)->nodes[index] == entry) {
      if (((BtlEffectNode *)(entry))->formation != NULL) {
        btlFormationResetState((BtlFormationWork *)((BtlEffectNode *)(entry))->formation);
        entryState->formation = NULL;
      }
      if (((BtlEffectNode *)(entry))->effect != NULL) {
        mdlEffectDestroyWithNodes(((BtlEffectNode *)(entry))->effect);
        entryState->effect = NULL;
      }
      if (((BtlEffectNode *)(entry))->model != NULL) {
        mdlDestroy(((BtlEffectNode *)(entry))->model);
        entryState->model = NULL;
      }
      ((BtlEffectNode *)(entry))->color = 0xffffffff;
      ((BtlEffectNode *)(entry))->fadeStep = 0x14;
      ((BtlEffectNode *)(entry))->counter = 0;
      *entry = 0x200;
      ((BtlEffectNodePool *)(pool))->usedMask &= ~mask;
      return 1;
    }
    mask <<= 1;
    index++;
  }
  return 0;
}

// FUN_002BBBC0
void btlEffectPoolClearFlag200(BtlEffectPool* pool)
{
    u32 index;

    for (index = 0; index < 0x30; index++)
    {
        pool->node[index]->flags &= ~0x200;
    }
}

/* Creates an effect handle for a unit: the handle (formation id -1, colour -1) with one zeroed effect node pushed at
 * the head of gBtl->effectList. */
// FUN_002BBC00
BtlEffectHandle* btlEffectCreateHandle(BtlUnit* owner)
{
    BtlEffectHandle* handle;
    BtlEffectNode* node;

    handle = RwMalloc(sizeof(BtlEffectHandle), rwMEMHINTDUR_GLOBAL);
    handle->owner = owner;
    handle->formationId = -1;
    handle->flags = 0;
    handle->color = -1;
    handle->placement = 0;
    node = RwMalloc(sizeof(BtlEffectNode), rwMEMHINTDUR_GLOBAL);
    memset(node, 0, sizeof(BtlEffectNode));
    node->color = -1;
    node->fadeStep = 0x14;
    node->counter = 0;
    node->flags = 0x200;
    node->previous = NULL;
    if (gBtl->effectList != NULL) {
        gBtl->effectList->previous = node;
        node->next = gBtl->effectList;
    } else {
        node->next = NULL;
    }
    gBtl->effectList = node;
    handle->node = node;
    return handle;
}

// FUN_002BBD00 MATCHING
void btlEffectDestroyHandle(BtlEffectHandle* handle)
{
    BtlEffectNode* node;

    node = handle->node;
    btlEffectResetEntry((u16*)node);
    if (node->next != NULL) {
        node->next->previous = node->previous;
    }
    if (node->previous != NULL) {
        node->previous->next = node->next;
    } else {
        gBtl->effectList = node->next;
    }
    RwFree(node);
    if (handle->placement != 0) {
        btlFormationReleaseState(handle->placement);
        handle->placement = 0;
    }
    RwFree(handle);
}

// FUN_002BBDC0
void btlEffectHandleSetFormationId(BtlEffectHandle* handle, s16 value)
{
    if (handle->formationId != value)
    {
        handle->flags |= BTLEFFECT_HANDLE_REBUILD;
        handle->formationId = value;
    }
}

// FUN_002BBDF0
s16 btlEffectHandleGetFormationId(BtlEffectHandle* handle)
{
    return handle->formationId;
}

/* Per-frame refresh of a unit's effect handle: rebuild its node placement from the selected effect formation. */
// FUN_002BBE00
void btlEffectHandleRefresh(BtlEffectHandle* handle)
{
    BtlEffectNode* node;
    u32 formation;

    formation = 0;
    if ((gBtl->flags & BTL_FLAG_EFFECT_FORMATIONS_LOADED) != 0) {
        if ((handle->flags & BTLEFFECT_HANDLE_REBUILD) != 0) {
            node = handle->node;
            if (node->formation != NULL) {
                btlFormationResetState((BtlFormationWork*)node->formation);
                node->formation = NULL;
            }
            if (node->effect != NULL) {
                mdlEffectDestroyWithNodes(node->effect);
                node->effect = NULL;
            }
            if (node->model != NULL) {
                mdlDestroy(node->model);
                node->model = NULL;
            }
            node->color = 0xffffffff;
            node->fadeStep = 0x14;
            node->counter = 0;
            node->flags = 0x200;
            if (handle->placement != 0) {
                btlFormationReleaseState(handle->placement);
                handle->placement = 0;
            }
            if (handle->formationId != -1) {
                handle->placement = gBtl->effectFormations[handle->formationId];
                btlFormationCopyDefault(handle->placement);
                formation = btlFormationCreateWork(handle->placement, 1, handle->owner, handle->owner, 0);
                handle->node->formation = (u8*)formation;
            }
            handle->flags = handle->flags & 0xfe;
        }
        if (handle->formationId != -1) {
            handle->node->flags = handle->node->flags | (BTLEFFECT_NODE_FLAG_DRAW | BTLEFFECT_NODE_FLAG_UPDATE);
            handle->node->color = handle->color;
        } else {
            handle->node->flags = handle->node->flags & (u16)~(BTLEFFECT_NODE_FLAG_DRAW | BTLEFFECT_NODE_FLAG_UPDATE);
        }
    }
}

// FUN_002BBF80
void btlEffectHandleSetAlphaColor(BtlEffectHandle* handle, u32 value)
{
    handle->color = (value & 0xFF000000) | 0xFFFFFF;
}

/* Maps a single status bit (1 .. 0x200) to an effect slot id (0x24 .. 0x2d); 0xffffffff for 0, 0x400 and every other
 * value. */
// FUN_002BBFA0
u32 btlEffectGetSlotIdFromMask(s32 mask)
{
    if (mask == 0) {
        return 0xffffffff;
    }
    switch (mask) {
    case UNIT_BADSTATUS_CHARM:
        return 0x27;
    case UNIT_BADSTATUS_DISTRESS:
        return 0x28;
    case UNIT_BADSTATUS_DIZZY:
        return 0x29;
    case UNIT_BADSTATUS_FEAR:
        return 0x2a;
    case UNIT_BADSTATUS_RAGE:
        return 0x2b;
    case UNIT_BADSTATUS_FREEZE:
        return 0x24;
    case UNIT_BADSTATUS_SHOCK:
        return 0x25;
    case UNIT_BADSTATUS_POISON:
        return 0x26;
    case UNIT_BADSTATUS_ORGIA:
        return 0x2d;
    case UNIT_BADSTATUS_OVERHEAT:
        return 0x2c;
    case UNIT_BADSTATUS_ARMED_READY:
    case UNIT_BADSTATUS_DEAD:
    case UNIT_BADSTATUS_DOWN:
    default:
        return 0xffffffff;
    }
}

/* Maps one bad-status bit (UNIT_BADSTATUS_*) to the tint colour the unit fades to while it has that status; unknown
 * bits leave the colour alpha-only. */
// FUN_002BC0E0 MATCHING
void btlEffectBadStatusToColor(s32 mask, RwRGBA* color)
{
    color->a = 0xff;
    switch (mask) {
    case UNIT_BADSTATUS_CHARM:
        color->r = 0xff;
        color->g = 0x94;
        color->b = 0xbc;
        return;
    case UNIT_BADSTATUS_DISTRESS:
        color->r = 0xb2;
        color->g = 0x9e;
        color->b = 0xff;
        return;
    case UNIT_BADSTATUS_DIZZY:
        color->r = 0xcd;
        color->g = 0xb2;
        color->b = 0xcd;
        return;
    case UNIT_BADSTATUS_FEAR:
        color->r = 0xa8;
        color->g = 0xa8;
        color->b = 0xff;
        return;
    case UNIT_BADSTATUS_RAGE:
        color->r = 0xff;
        color->g = 0xb2;
        color->b = 0x9e;
        return;
    case UNIT_BADSTATUS_FREEZE:
        color->r = 0x8a;
        color->g = 0xc6;
        color->b = 0xff;
        return;
    case UNIT_BADSTATUS_SHOCK:
        color->r = 0xf5;
        color->g = 0xda;
        color->b = 0x80;
        return;
    case UNIT_BADSTATUS_POISON:
        color->r = 0xff;
        color->g = 0x6c;
        color->b = 0xe4;
        return;
    case UNIT_BADSTATUS_OVERHEAT:
        color->r = 0xff;
        color->g = 0x3a;
        color->b = 0x44;
        return;
    case UNIT_BADSTATUS_ORGIA: {
        *color = gBtlWhite;
        return;
    }
    case UNIT_BADSTATUS_ARMED_READY:
        color->r = 0xff;
        color->g = 0x40;
        color->b = 0x12;
        return;
    case UNIT_BADSTATUS_DOWN:
    case UNIT_BADSTATUS_DEAD:
    default: {
        *color = gBtlWhite;
        return;
    }
    }
}

/* measured: btlEffectReleaseFormationSlots nd 12 -> 0 with opt_propagation off. */
#pragma push
#pragma opt_propagation off
/* Retail rebuilds the slot address at every use from the reloaded battle state and one scaled index kept in a saved
 * register across the formation callbacks. */
static inline BtlFormationState** btlEffectFormationSlot(Battle* state, u32 index)
{
    return &state->effectFormations[index];
}

/* Release the 60 battle effect formation slots and the loaded effect archive. */
// FUN_002BC2F0
void btlEffectReleaseFormationSlots(void)
{
    u32 formationIndex;
    u32 releaseIndex;

    if ((gBtl->flags2 & BTL_FLAG2_LOOSE_EFFECT_FILES) == 0) {
        for (formationIndex = 0; formationIndex < 0x3c; formationIndex++) {
            if (*btlEffectFormationSlot(gBtl, formationIndex) != 0) {
                btlFormationReleaseState(*btlEffectFormationSlot(gBtl, formationIndex));
                *btlEffectFormationSlot(gBtl, formationIndex) = 0;
            }
        }
        if (gBtl->effectResource != NULL) {
            H_Cdvd_Destroy(gBtl->effectResource);
            gBtl->effectResource = NULL;
        }
    } else {
        for (releaseIndex = 0; releaseIndex < 0x3c; releaseIndex++) {
            if (*btlEffectFormationSlot(gBtl, releaseIndex) != 0) {
                RwFree((*btlEffectFormationSlot(gBtl, releaseIndex))->value);
                btlFormationReleaseState(*btlEffectFormationSlot(gBtl, releaseIndex));
                *btlEffectFormationSlot(gBtl, releaseIndex) = 0;
            }
        }
    }
    gBtl->flags &= ~BTL_FLAG_EFFECT_FORMATIONS_LOADED;
}
#pragma pop

// FUN_002BC420
void btlEffectInitLoadPacket(void* workData)
{
    if ((gBtl->flags2 & BTL_FLAG2_LOOSE_EFFECT_FILES) == 0) {
        if (gBtl->effectResource != NULL) {
            H_Cdvd_Destroy(gBtl->effectResource);
        }
        gBtl->effectResource = NULL;
    } else {
        gBtl->effectResource = NULL;
    }
}

#pragma push
#pragma opt_propagation off
// measured: opt_loop_invariants on restores base-first formation slot addresses, nd 8 -> 0.
#pragma opt_loop_invariants on
/* Update of the effect-archive load packet: load the battle effect archive and build the 60 effect formations. */
// FUN_002BC480
u32 btlEffectUpdateLoadPacket(void* workData)
{
    u32 result;
    s32 loaded;
    u32 firstIndex;
    HCdvd* bank;
    u32 secondIndex;
    void* data;
    void* resource;
    u32 size;
    u32 fileSize;

    if ((gBtl->flags2 & BTL_FLAG2_LOOSE_EFFECT_FILES) == 0) {
        if (gBtl->effectResource == NULL) {
            gBtl->effectResource = H_Cdvd_Request("snd_benc/btleff.bin", 1);
        } else {
            loaded = H_Cdvd_IsFileLoaded(gBtl->effectResource);
            if (loaded != 0) {
                for (firstIndex = 0; firstIndex < 0x3c; firstIndex = firstIndex + 1) {
                    resource = H_Cdvd_ArchiveGetFile(gBtl->effectResource, firstIndex, &fileSize);
                    gBtl->effectFormations[firstIndex] = btlFormationAllocState(2);
                    btlFormationSetSlot(gBtl->effectFormations[firstIndex], resource);
                }
                gBtl->flags = gBtl->flags | BTL_FLAG_EFFECT_FORMATIONS_LOADED;
                return 1;
            }
        }
        result = 0;
    } else {
        for (secondIndex = 0; secondIndex < 0x3c; secondIndex = secondIndex + 1) {
            bank = H_Cdvd_Request(gBtlEffectBedPaths[secondIndex], 0);
            H_Cdvd_ReadSync(bank);
            gBtl->effectFormations[secondIndex] = btlFormationAllocState(2);
            data = RwMalloc(bank->fileSize, rwMEMHINTDUR_GLOBAL);
            size = bank->fileSize;
            memcpy(data, bank->fileMemory, size);
            btlFormationSetSlot(gBtl->effectFormations[secondIndex], data);
            H_Cdvd_Destroy(bank);
        }
        gBtl->flags = gBtl->flags | BTL_FLAG_EFFECT_FORMATIONS_LOADED;
        result = 1;
    }
    return result;
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_002BC680
BtlPacket *btlEffectCreateLoadPacket(void)

{
  BtlPacket *packet;

  packet = btlPacketCreate(BTLEFFECT_PACKET_LOAD, 0);
  packet->flags = packet->flags & 0xfe;
  packet->initFunc = btlEffectInitLoadPacket;
  packet->updateFunc = btlEffectUpdateLoadPacket;
  return packet;
}

#pragma push
#pragma opt_propagation off
// FUN_002BC6D0
void btlEffectLoadShadowFormations(void)
{
    u32 index;
    HCdvd* bank;
    void* data;
    u32 size;

    for (index = 0; index < 1; index = index + 1) {
        bank = H_Cdvd_Request(gBtlEffectShadowBedPaths[index], 0);
        H_Cdvd_ReadSync(bank);
        gBtlShadowFormations[index] = btlFormationAllocState(2);
        data = RwMalloc(bank->fileSize, rwMEMHINTDUR_GLOBAL);
        size = bank->fileSize;
        memcpy(data, bank->fileMemory, size);
        btlFormationSetSlot(gBtlShadowFormations[index], data);
        H_Cdvd_Destroy(bank);
    }
}
#pragma pop

// FUN_002BC7B0
u32 btlEffectUpdateCrossfadePacket(void* workData)
{
    u16 * mode = workData;
    mdlEffectStartCrossfade(*mode);
    return 1;
}

// FUN_002BC7E0
BtlPacket *btlEffectCreateCrossfadePacket(u16 mode)
{
    BtlPacket *packet;

    packet = btlPacketCreate(BTLEFFECT_PACKET_CROSSFADE, (s32)(sizeof(u16)));
    packet->updateFunc = btlEffectUpdateCrossfadePacket;
    *(u16 *)packet->workData = mode;
    return packet;
}

// FUN_002BC830
u32 btlEffectUpdateFadeOutPacket(void* arg)
{
    BtlEffectMessageWork* work = arg;
    H_Fade_FadeOut();
    H_Fade_SetType(HFADE_CUSTOM);
    H_Fade_SetCustomColor(work->color[0], work->color[1], work->color[2]);
    H_Fade_SetDuration(work->size);
    return 1;
}

// FUN_002BC890
BtlPacket* btlEffectCreateFadeOutPacket(const RwRGBA* color,u16 fadeMode)

{
  BtlEffectFadeColor *work;
  BtlPacket* packet = NULL;

  packet = btlPacketCreate(BTLEFFECT_PACKET_FADEOUT, (s32)6);
  packet->updateFunc = btlEffectUpdateFadeOutPacket;
  work = (BtlEffectFadeColor *)packet->workData;
  work->color = *color;
  work->mode = fadeMode;
  return packet;
}

// FUN_002BC910
u32 btlFormationDispatchArgs(void* workData)
{
    BtlFormationDispatchWork * work = workData;
    mdlEffectSetSelectedUnitsTriple(work->first, work->second, work->third);
    return 1;
}

// FUN_002BC950
BtlPacket* btlFormationDispatchPacketNew(BtlUnit* first, BtlUnit* second, BtlUnit* third)
{
    BtlPacket *packet;
    BtlFormationDispatchWork *work;

    packet = btlPacketCreate(BTLEFFECT_PACKET_DISPATCH, 0xc);
    packet->updateFunc = btlFormationDispatchArgs;
    work = packet->workData;
    work->first = first;
    work->second = second;
    work->third = third;
    return packet;
}

/* BtlCore2 W419 negative: DAT_00960088 array-alias spelling was byte-identical (nd508, 784B); cached DAT_00960090/a4 absolute pointers worsened nd508->511 and grew 784->804B over the 784B window. */
#pragma push
/* measured: btlEffectDrawQuad2D nd 497 -> 0; retain the channel conversion inputs across vertices. */
#pragma opt_loop_invariants on
/* Draw one flat-coloured or textured 2D quad at (x, y) of the given size. */
// FUN_002BC9C0
void btlEffectDrawQuad2D(f32 x, f32 y, f32 width, f32 height, f32 textureX, f32 textureY,
                  u32 color, const RwRaster* raster)
{
    RwIm2DVertex vertices[4];
    f32 reciprocalZ;
    f32 screenZ;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    u32 index;

    reciprocalZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    screenZ = RwIm2DGetNearScreenZ();
    r = (u8)(color >> 24);
    g = (u8)(color >> 16);
    b = (u8)(color >> 8);
    a = (u8)color;
    for (index = 0; index < 4; index++) {
        RwIm2DVertex* vertex = &vertices[index];
        vertex->u.els.recipZ = reciprocalZ;
        vertex->u.els.color.r = (f32)r;
        vertex->u.els.color.g = (f32)g;
        vertex->u.els.color.b = (f32)b;
        vertex->u.els.color.a = (f32)a;
        vertex->u.els.scrVertex.z = screenZ;
    }
    if (raster != NULL) {
        f32 rasterWidth = (f32)raster->width;
        f32 rasterHeight = (f32)raster->height;
        f32 u = textureX / rasterWidth;
        f32 v;
        f32 uEnd;
        f32 vEnd;

        vertices[0].u.els.u = u;
        v = textureY / rasterHeight;
        vertices[0].u.els.v = v;
        vertices[1].u.els.u = u;
        vEnd = (textureY + height) / rasterHeight;
        vertices[1].u.els.v = vEnd;
        uEnd = (textureX + width) / rasterWidth;
        vertices[2].u.els.u = uEnd;
        vertices[2].u.els.v = vEnd;
        vertices[3].u.els.u = uEnd;
        vertices[3].u.els.v = v;
    }

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    vertices[0].u.els.scrVertex.x = x;
    vertices[0].u.els.scrVertex.y = y;
    vertices[1].u.els.scrVertex.x = x;
    vertices[1].u.els.scrVertex.y = y + height;
    vertices[2].u.els.scrVertex.x = x + width;
    vertices[2].u.els.scrVertex.y = y + height;
    vertices[3].u.els.scrVertex.x = x + width;
    vertices[3].u.els.scrVertex.y = y;
    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, vertices, 4, sBtlEffectQuadIndices, 6);
}
#pragma pop

/* Shows the cast message: puts the unit's name (party, enemy or persona name by genus) into the message window and
 * shows the skill, as a message id below 0x1000 or by its name in gSkillNameTable. */
// FUN_002BCCD0
void btlEffectShowSkillCastMessage(BtlUnit* unit, u32 skill)
{
    u16 id;
    u8 type;
    const char* name;

    if (unit != NULL) {
        id = unit->charId;
        type = unit->genus;
        switch (type) {
        case 0:
            name = datPersonaGetBattleName((s16)id);
            break;
        case 1:
            name = gDatCharNames[id].text;
            break;
        case 2:
            name = func_00173220(id);
            break;
        }
        itfMesMngSetVariableText(gBtl->mesHandleIdx, 0, name);
    }
    if (skill < BTLMSG_SKILL_NAME_BASE)
        bpRootShowActionNameBannerFromArchive(gBtl->mesHandleIdx, skill);
    else
        bpRootShowActionNameBanner(gSkillNameTable[(skill - BTLMSG_SKILL_NAME_BASE) & 0xffff]);
}

// FUN_002BCDE0
void btlEffectInitUnitGauges(BtlUnit* unit, BtlUnitGauge* gauges)
{
    gauges[0].pending = -1.0f;
    gauges[0].current = 1.0f;
    gauges[0].frame = -1;
    gauges[1].pending = -1.0f;
    gauges[1].current = 1.0f;
    gauges[1].frame = -1;
}

/* Draws a unit's HP gauge: animates the gauge from its previous to its pending ratio over 0x1c frames (the first 16
 * interpolated), projects the unit to the screen (bpRootGetUnitHudScreenPosition) and draws the frame and the ratio-scaled bar of the
 * panel texture with btlEffectDrawQuad2D. */
// FUN_002bce10
void btlEffectDrawUnitHpGauge(BtlUnit* unit, f32 offsetX, f32 offsetY, u32 color, BtlUnitGauge* gauge)
{
    RwV2d screen;
    BpTexFrameData* frame;
    RwRaster* texture;
    f32 left;
    f32 top;
    f32 ratio;

    if (!(gauge->pending < 0.0f)) {
        gauge->to = gauge->pending;
        gauge->from = gauge->current;
        gauge->pending = -1.0f;
        gauge->frame = 0;
    }
    if (gauge->frame >= 0 && gauge->frame < 0x1c) {
        if (gauge->frame < 0x10) {
            gauge->current = (f32)gauge->frame / 16.0f * (gauge->to - gauge->from) + gauge->from;
        } else {
            gauge->current = gauge->to;
        }
        if (bpRootGetUnitHudScreenPosition(unit->id, &screen) != 0 && (u8)color > 0) {
            ratio = gauge->current;
            top = screen.y + offsetY;
            left = screen.x + offsetX;
            frame = bpTexGetFrame(bpResGetTexture(1), 1);
            texture = bpTexGetFrameRaster(frame);
            left -= (f32)(frame->width >> 1);
            btlEffectDrawQuad2D(left, top, (f32)frame->width, (f32)frame->height, (f32)frame->x, (f32)frame->y,
                          0xffffffff, texture);
            frame = bpTexGetFrame(bpResGetTexture(5), 4);
            texture = bpTexGetFrameRaster(frame);
            btlEffectDrawQuad2D(left + 8.0f, top + 4.0f, (f32)(s32)((f32)frame->width * ratio), (f32)frame->height,
                          (f32)(s32)((f32)frame->x * ratio), (f32)frame->y, 0xffffffff, texture);
        }
        gauge->frame++;
    }
}
// FUN_002BD060
void btlPacketInitUnitCounter(void* context)
{
    ((BtlUnit *)*(u8 **)context)->packetCount = ((BtlUnit *)*(u8 **)context)->packetCount + 1;
}

/* Update of the unit counter packet: set the unit's pending HP or SP gauge ratio to the value after the given change. */
// FUN_002BD080
u32 btlPacketUpdateUnitCounter(void* workData)
{
    BtlGaugeWork* work = workData;
    BtlUnit* unit;

    unit = work->unit;
    switch (work->kind) {
    case 0: {
        s32 value;
        s32 maximum;

        value = (s16)datCalcGetHp(unit->datUnit);
        maximum = (s16)datCalcGetMaxHp(unit->datUnit);
        if (work->delta != 0) {
            value = (s16)(value + work->delta);
            if (value > (s16)maximum) {
                value = (s16)maximum;
            } else if (value < 0) {
                value = 0;
            }
        }
        unit->hpGauge.pending = (f32)value / (f32)maximum;
    } break;
    case 1: {
        s32 value;
        s32 maximum;

        value = (s16)datCalcGetSp(unit->datUnit);
        maximum = (s16)datCalcGetMaxSp(unit->datUnit);
        if (work->delta != 0) {
            value = (s16)(value + work->delta);
            if (value > (s16)maximum) {
                value = (s16)maximum;
            } else if (value < 0) {
                value = 0;
            }
        }
        unit->spGauge.pending = (f32)value / (f32)maximum;
    } break;
    }
    return 1;
}


// FUN_002BD210
void btlPacketDestroyUnitCounter(void* packetWork)
{
    ((BtlUnit *)((BtlUnitPacketReference *)packetWork)->unit)->packetCount = ((BtlUnit *)((BtlUnitPacketReference *)packetWork)->unit)->packetCount + -1;
}


// FUN_002BD230
BtlPacket* btlPacketCreateUnitCounter(BtlUnit* unit, u8 mode, s16 value)
{
    BtlPacket* packet;
    BtlGaugeWork* work;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_UNITCOUNTER, sizeof(BtlGaugeWork));
    packet->flags &= ~BTLPACKET_FLAG_10;
    packet->initFunc = btlPacketInitUnitCounter;
    packet->updateFunc = btlPacketUpdateUnitCounter;
    packet->destroyFunc = btlPacketDestroyUnitCounter;
    work = packet->workData;
    work->unit = unit;
    work->kind = mode;
    work->delta = value;
    return packet;
}

// FUN_002bd2c0
void btlPacketInitHpRatio(void* work)
{
    BtlUnit* unit;

    unit = *(BtlUnit**)work;
    unit->packetCount++;
}

// FUN_002BD2E0
u32 btlPacketUpdateHpRatio(void* workData)
{
    BtlGaugeWork* work = workData;
    BtlUnit* unit;

    unit = work->unit;
    unit->hpGauge.current = (f32)datCalcGetHp(unit->datUnit) / (f32)datCalcGetMaxHp(unit->datUnit);
    unit->hpGauge.pending = -1.0f;
    unit->hpGauge.frame = -1;
    unit->spGauge.current = (f32)datCalcGetSp(unit->datUnit) / (f32)datCalcGetMaxSp(unit->datUnit);
    unit->hpGauge.pending = -1.0f;
    unit->spGauge.frame = -1;
    return 1;
}

// FUN_002bd460
void btlPacketDestroyHpRatio(void* work)
{
    BtlUnit* unit;

    unit = *(BtlUnit**)work;
    unit->packetCount--;
}


// FUN_002BD480
BtlPacket* btlPacketCreateHpRatio(BtlUnit* unit)
{
    BtlPacket* packet;
    BtlUnit** work;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_HPRATIO, sizeof(*work));
    packet->flags &= ~BTLPACKET_FLAG_10;
    packet->initFunc = btlPacketInitHpRatio;
    packet->updateFunc = btlPacketUpdateHpRatio;
    packet->destroyFunc = btlPacketDestroyHpRatio;
    work = packet->workData;
    *work = unit;
    return packet;
}


// FUN_002BD4F0
u32 btlEffectUpdateSkillNameMessagePacket(void* workData)
{
    BtlMessageWork* work = workData;
    u32 done;
    u32 frame;

    if ((gBtl->flags & BTL_FLAG_ACTION_NAME_BANNERS) == 0) {
        done = 1;
    } else {
        if (work->frame == 0) {
            bpRootShowActionNameBanner(gSkillNameTable[work->id]);
        }
        frame = work->frame + 1;
        work->frame = frame;
        if (frame >= 0x2d) {
            done = 1;
        } else {
            done = 0;
        }
    }
    return done;
}

// FUN_002BD590
BtlPacket* btlEffectCreateSkillNameMessagePacket(BtlUnit* unit, u16 id)
{
    BtlPacket *packet;
    BtlMessageWork *work;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_SKILLNAME, 0xc);
    packet->updateFunc = btlEffectUpdateSkillNameMessagePacket;
    work = packet->workData;
    work->unit = unit;
    work->id = id;
    work->frame = 0;
    return packet;
}


// Provisional name: 'TextMessage': the packet shows an item name for 45 frames; the creator's stem is generic
// FUN_002BD5F0
u32 btlEffectUpdateTextMessagePacket(void* workData)
{
    BtlMessageWork* work = workData;
    u32 done;
    u32 frame;
    const char* text;

    if ((gBtl->flags & BTL_FLAG_ACTION_NAME_BANNERS) == 0) {
        done = 1;
    } else {
        if (work->frame == 0) {
            text = datGetItemName(work->id, 0);
            bpRootShowActionNameBanner(text);
        }
        frame = work->frame + 1;
        work->frame = frame;
        if (frame >= 0x2d) {
            done = 1;
        } else {
            done = 0;
        }
    }
    return done;
}

// FUN_002BD690
BtlPacket* btlEffectCreateTextMessagePacket(BtlUnit* unit, u16 id)
{
    BtlPacket *packet;
    BtlMessageWork *work;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_TEXT, 0xc);
    packet->updateFunc = btlEffectUpdateTextMessagePacket;
    work = packet->workData;
    work->unit = unit;
    work->id = id;
    work->frame = 0;
    return packet;
}

// FUN_002BD6F0
u32 btlEffectUpdateCommandNameMessagePacket(void* workData)
{
    BtlMessageWork* work = workData;
    u32 result;
    u32 frame;

    do {
        if (work->frame == 0) {
            if (work->id == 0) {
                result = 1;
                break;
            }
            bpRootShowActionNameBanner(gBtlCommandNames[work->id]);
        }
        frame = work->frame + 1;
        work->frame = frame;
        if (frame >= 0x2d) {
            result = 1;
        } else {
            result = 0;
        }
    } while (0);
    return result;
}

// FUN_002BD780
BtlPacket* btlEffectCreateCommandNameMessagePacket(BtlUnit* unit, u16 id)
{
    BtlPacket *packet;
    BtlMessageWork *work;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_COMMANDNAME, 0xc);
    packet->updateFunc = btlEffectUpdateCommandNameMessagePacket;
    work = packet->workData;
    work->unit = unit;
    work->id = id;
    work->frame = 0;
    return packet;
}

// FUN_002BD7E0
u32 btlEffectUpdateCastMessagePacket(void* workData)
{
    BtlCastMessageWork* work = workData;
    u32 frame;

    if (work->frame == 0) {
        btlEffectShowSkillCastMessage(work->unit, work->skill);
    }
    frame = work->frame + 1;
    work->frame = frame;
    if (0x2d < frame) {
        return 1;
    }
    return 0;
}

// FUN_002BD850
BtlPacket* btlPacketCreateCastMessage(BtlUnit* unit, s32 messageId)
{
    BtlPacket* packet;
    BtlCastMessageWork* work;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_CAST, sizeof(*work));
    packet->updateFunc = btlEffectUpdateCastMessagePacket;
    work = packet->workData;
    work->unit = unit;
    work->skill = messageId;
    work->frame = 0;
    return packet;
}

// FUN_002bd8b0
void btlFormationInit050aPacket(void* work)
{
    BtlUnit** units;

    units = (BtlUnit**)work;
    units[0]->packetCount++;
    units[1]->packetCount++;
}

/* Update of packet 0x50a: assembles the panel effect flags (HP / SP change values, last-hit reactions, element class,
 * skill kind) from the action's hit results and hands a BpRootEffectDesc to the battle panel (bpRootHasUnitHitPopup /
 * bpRootCreateUnitHitPopup); does nothing while the work is disabled. */
// FUN_002bd8e0
u32 btlFormationUpdate050aPacket(void *data)
{
    BtlFormation050aWork *work = data;
    s32 value0;
    s32 value1;
    u32 flags;
    s32 suppressResult;
    s32 skillStatus;
    u8 kind;
    BpRootEffectDesc desc;

    if (work->enabled != 0) {
        flags = 0;
        if ((work->attackFlags & 4) ||
            (work->value0 == 0 && work->value1 == 0 && work->resultFlags == 0 &&
             work->resultDetail == 0 && work->resultValue == 0)) {
            suppressResult = 1;
        } else {
            suppressResult = 0;
        }
        if (work->value0 != 0) {
            value0 = work->value0;
            flags |= BP_EFFECT_HP_DELTA;
        } else {
            value0 = 0;
        }
        if (work->value1 != 0) {
            value1 = work->value1;
            flags |= BP_EFFECT_SP_DELTA;
        } else {
            value1 = 0;
        }
        if (work->hitIndex == work->hitCount + 1) {
            if ((work->reactionFlags & 2) && !suppressResult) {
                flags |= BP_EFFECT_CRITICAL;
            }
            if ((work->reactionFlags & 4) && !suppressResult) {
                flags |= BP_EFFECT_WEAK;
            }
            if (work->attackFlags & 0x100) {
                if (work->skillId != -1 && work->attacker->datUnit != NULL) {
                    s16 element = datCalcGetSkillAttribute(work->attacker->datUnit, work->skillId);
                    skillStatus = datCalcGetElementBit(element);
                } else {
                    skillStatus = 0;
                }
                if ((skillStatus & 0x1f800) == 0) {
                    flags |= 8;
                } else {
                    flags |= 4;
                }
            } else if (suppressResult) {
                flags |= 4;
            }
            if (work->resultFlags & 0x100000) {
                flags |= BP_EFFECT_DOWN_GLYPH;
            }
        }
        if (work->skillId >= 0) {
            kind = gBtlSkillTable[work->skillId].kind;
            switch (kind) {
            case 1:
            case 2:
                flags |= 0x80;
                break;
            default:
                break;
            }
            if (gBtlSkillTable[work->skillId].flags & 0x20) {
                flags &= ~4;
            }
        }
        desc.value0 = value0;
        desc.value1 = value1;
        desc.flags = flags;
        desc.unused000c = work->attacker->id;
        desc.unitId = work->target->id;
        desc.countArg = work->hitCount;
        desc.level = work->hitIndex;
        bpRootCreateUnitHitPopup(&desc);
        work->enabled = 0;
    } else {
        if (bpRootHasUnitHitPopup(work->target->id) == 0 || (gBtl->flags & 0x800) == 0) {
            return 1;
        }
    }
    return 0;
}
// FUN_002bdba0
void btlFormationDestroy050aPacket(void* work)
{
    BtlUnit** units;

    units = (BtlUnit**)work;
    units[0]->packetCount--;
    units[1]->packetCount--;
}

// FUN_002BDBD0
BtlPacket* btlFormationCreate050aPacket(BtlUnit* attacker, BtlUnit* target, s32 skillId, u16 attackFlags, u16 reactionFlags, u16 hitCount, u16 hitIndex, const void* payload)
{
    BtlPacket* packet;
    BtlFormation050aWork* work;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_HITPOPUP, sizeof(BtlFormation050aWork));
    packet->initFunc = btlFormationInit050aPacket;
    packet->updateFunc = btlFormationUpdate050aPacket;
    packet->destroyFunc = btlFormationDestroy050aPacket;
    work = packet->workData;
    memcpy(work->payload, payload, sizeof(work->payload));
    work->attacker = attacker;
    work->target = target;
    work->skillId = skillId;
    work->attackFlags = attackFlags;
    work->reactionFlags = reactionFlags;
    work->hitCount = hitCount;
    work->hitIndex = hitIndex;
    work->enabled = 1;
    return packet;
}

/* Update of packet 0x50b, created for the Persona command: when a fusion spell is available whose unlock flag is not set
 * yet it suspends Rush, opens the fusion spell message window and waits until the window is gone, then resumes Rush and
 * ends. */
// Provisional name: 'FusionSpellMessage': the message window itself was never witnessed from this packet, the word comes from the recipe row and the unlock flag the pending check and the opener take
// FUN_002BDCD0 MATCHING
u32 btlEffectUpdateFusionSpellMessagePacket(void* workData)
{
    u16* state = workData;
    u32 result;

    switch (*state) {
    case 0:
        result = bpRootIsFusionSpellMessagePending();
        if (result == 0) {
            return 1;
        }
        if (btlTargetCanToggleRush() == 1) {
            gBtl->flags &= ~0x4000;
            btlTargetStopRush();
            bpRootRequestRushSecondaryHide();
        }
        bpRootStartFusionSpellMessage();
        *state = 1;
        break;
    case 1:
        result = bpRootIsFusionSpellMessageActive();
        if (result != 0) {
            break;
        }
        if (btlTargetCanToggleRush() == 1) {
            gBtl->flags |= 0x4000;
            bpRootClearRushSecondaryHideRequest();
        }
        return 1;
    default:
        break;
    }
    return 0;
}

/* Creates packet 0x50b (state word 0), the Persona command's fusion spell message packet. */
// Provisional name: 'FusionSpellMessage': see btlEffectUpdateFusionSpellMessagePacket (the packet shows the fusion spell message after a persona change, never traced in a run)
// FUN_002BDDD0
BtlPacket* btlEffectCreateFusionSpellMessagePacket(void)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_FUSIONSPELL, 2);
    packet->updateFunc = btlEffectUpdateFusionSpellMessagePacket;
    *(u16*)packet->workData = 0;
    return packet;
}

/* Removing this loses btlEffectListMenuCollectSkills (MATCH nd0 -> MISMATCH nd119) - measured W161. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Collect and sort the actor's usable skill ids for the battle list menu. */
// Provisional name: called by btlEffectListMenuSkillOnInput (btlEffect.c:1827) and btlEffectListMenuSkillOnDraw (1876) to collect the actor's usable skills when BTL_FLAG2_LIST_MENU_OPEN is CLEAR; runev2 saw it NOT called, but only because the lane's forced bit (0x2000000) switches those two functions to the 'every skill id' list: the forced value produced the observation; whether the clear-bit path is reachable in retail play is not known
// FUN_002BDE10
u16 btlEffectListMenuCollectSkills(BtlAction* actor, u16* output)
{
    u16 skill;
    u16 nextSkill;
    u16 count;
    u16 index;
    u16* unitSkills;
    u32 swapped;

    count = 0;
    unitSkills = datCalcGetUnitSkills(actor->unit->datUnit);
    for (index = 0; index < 8; index++) {
        skill = unitSkills[index];
        if (skill != 0 && skill < SKILL_ACTIVE_COUNT && (gBtlSkillTable[skill].flags2 & 2) != 0) {
            if (output != 0) {
                output[count] = skill;
            }
            count++;
        }
    }
    if (output != 0) {
        for (index = count; index < 8; index++) {
            output[index] = 0;
        }
        if (count > 1) {
            do {
                swapped = 0;
                for (index = 0; index < count - 1; index++) {
                    skill = output[index];
                    nextSkill = output[index + 1];
                    if (nextSkill < skill) {
                        output[index] = nextSkill;
                        output[index + 1] = skill;
                        swapped = 1;
                    }
                }
            } while (swapped);
        }
    }
    return count;
}
#pragma opt_lifetimes off
#pragma opt_loop_invariants off

/* measured: btlEffectListMenuHandleInput differs in 121 words with neither pragma, 56 with opt_loop_invariants on alone, 120 with opt_lifetimes on alone; both on -> 0. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// Provisional name: runev2 lm1 (FORCED reachability only: gBtl->flags2 |= 0x2000000 opens the list menu): called from the root, Skill and Item inputs with their menu tables (696e10 / 696ed0 / 696f00) every flip; only returns of 0 were logged, so 1 (cancel) / 2 (confirm) are inferred from the root opening the Skill child right after a call (flip 1746) and from the callers' switch
// FUN_002bdfb0
static u32 btlEffectListMenuHandleInput(FormationMenuState* menu)
{
    s16 steps;
    s16 index;
    s16 firstEntry;
    s16 selectedEntry;
    s16 visible;

    if (menu->selectedEntry >= menu->entryCount) {
        menu->selectedEntry = menu->entryCount - 1;
        menu->firstEntry = menu->entryCount - menu->visibleEntries;
        if (menu->firstEntry < 0) {
            menu->firstEntry = 0;
        }
    }

    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0 ||
        (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0) {
        return 2;
    } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0 ||
               (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE) != 0) {
        return 1;
    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0 ||
               (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0 ||
               (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0 ||
               (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT) != 0) {
        /* Up steps one row, left a page. */
        steps = ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0 ||
                 (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0)
                    ? 1
                    : menu->visibleEntries;
        for (index = 0; index < steps; index++) {
            firstEntry = menu->firstEntry;
            selectedEntry = menu->selectedEntry;
            if (selectedEntry <= firstEntry + 1) {
                if (firstEntry > 0) {
                    menu->firstEntry = firstEntry - 1;
                    menu->selectedEntry--;
                } else if (selectedEntry == 1) {
                    menu->selectedEntry = 0;
                } else {
                    menu->firstEntry = menu->entryCount - menu->visibleEntries;
                    if (menu->firstEntry < 0) {
                        menu->firstEntry = 0;
                    }
                    menu->selectedEntry = menu->entryCount - 1;
                }
            } else {
                menu->selectedEntry = selectedEntry - 1;
            }
        }
        return 3;
    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0 ||
               (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0 ||
               (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0 ||
               (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) {
        /* Down steps one row, right a page. */
        steps = ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0 ||
                 (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0)
                    ? 1
                    : menu->visibleEntries;
        for (index = 0; index < steps; index++) {
            visible = menu->visibleEntries;
            firstEntry = menu->firstEntry;
            selectedEntry = menu->selectedEntry;
            if (selectedEntry >= firstEntry + visible - 2 || selectedEntry >= menu->entryCount - 2) {
                if (firstEntry < menu->entryCount - visible) {
                    menu->firstEntry++;
                    menu->selectedEntry++;
                } else if (selectedEntry < menu->entryCount - 1) {
                    menu->selectedEntry++;
                } else {
                    menu->firstEntry = 0;
                    menu->selectedEntry = 0;
                }
            } else {
                menu->selectedEntry = selectedEntry + 1;
            }
        }
        return 4;
    }
    return 0;
}
#pragma pop

// FUN_002BE2E0
void btlEffectListMenuRootOnOpen(void)
{
}

// FUN_002BE2F0
u32 btlEffectListMenuRootOnInput(FormationMenuState* menu)
{
    u16 state;
    FormationMenuState* child;

    state = btlEffectListMenuHandleInput(menu);
    switch (state) {
    case 1:
        menu->firstEntry = 0;
        menu->selectedEntry = 0;
        break;
    case 2:
        child = gBtlEffectListMenuChildren[menu->selectedEntry];
        menu->child = child;
        child->parent = menu;
        if (child->onOpen != 0) {
            child->onOpen(child);
        }
        return 2;
    }
    return 0;
}

/* W416 triage: retail offsets 0xD0/0xD4 and ours 0xC8/0xCC use the same 0x10 extension; s16-parameter probe nd272/object500 exceeded the 496-byte window (single-parameter nd343/object496), reverted. */
/* W357 measured btlEffectListMenuRootOnDraw: opt_propagation off nd299/492B -> nd298/492B; window 496B. */
#pragma opt_propagation off
/* Draw the battle list menu's root menu (Attack / Skill / Item / Escape / Wait). */
// FUN_002be390
void btlEffectListMenuRootOnDraw(FormationMenuState* menu, s16 offsetX, s16 offsetY)
{
    s16 row;
    s16 y;
    s32 x;
    s16 first;
    const char** labels;
    f32 width;
    f32 height;

    width = menu->textColumns * 19 + 4;
    height = menu->visibleEntries * 18 + 4;
    btlEffectDrawQuad2D((f32)(offsetX + menu->x - 2), (f32)(offsetY + menu->y - 2), width, height, 0.0f, 0.0f,
                  0xc0c0c0c0, 0);
    x = (s16)(menu->x + offsetX);
    y = menu->y + offsetY - 8;
    first = menu->firstEntry;
    row = 0;
    labels = &gBtlEffectListMenuLabels[first];
    for (; row < menu->visibleEntries; row++) {
        if (menu->selectedEntry == first + row) {
            frFontDrawText(x, y, 0.0f, -1, 1, 2, labels[row], 0, 0);
        } else {
            frFontDrawText(x, y, 0.0f, -1, 0, 2, labels[row], 0, 0);
        }
        y += 0x12;
    }
}

#pragma opt_propagation on
// FUN_002BE580
u32 btlEffectListMenuAttackOnInput(u32 unused, BtlAction* action)
{
    u16 skill;

    action->target.commandId = BTL_COMMAND_ATTACK;
    skill = datCalcGetAttackSkillId(action->unit->datUnit);
    action->target.specificId = skill;
    return 4;
}

// FUN_002BE5D0
u32 btlEffectListMenuEscapeOnInput(u32 unused, BtlAction* action)
{
    action->target.commandId = BTL_COMMAND_ESCAPE;
    action->target.specificId = 0;
    return 6;
}

// Provisional name: runev2 lm1 (FORCED reachability only): the Wait entry (menu table 696ea0 by the 0x30 spacing) is in the picture's root list but no route pressed Cross on it, so no call; that it returns 6 with commandId 7 is code-only
// FUN_002BE5F0
u32 btlEffectListMenuWaitOnInput(u32 unused, BtlAction* action)
{
    action->target.commandId = BTL_COMMAND_WAIT;
    action->target.specificId = 0;
    return 6;
}

// FUN_002BE610
void btlEffectListMenuSkillOnOpen(FormationMenuState* menu)
{
    menu->entryCount = 0x26f;
}

/* Input of the Skill entry of the battle list menu: choose a skill (commandId 2). */
// FUN_002BE620
u32 btlEffectListMenuSkillOnInput(FormationMenuState* menu, BtlAction* action)
{
    u16 count;
    u16 state;
    u32 result;
    u16 skills[16];

    if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
        menu->entryCount = 0x26f;
    } else {
        count = btlEffectListMenuCollectSkills(action, skills);
        menu->entryCount = count;
    }
    state = btlEffectListMenuHandleInput(menu);
    switch (state) {
    case 1:
        result = 1;
        break;
    case 2:
        action->target.commandId = BTL_COMMAND_SKILL;
        if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
            action->target.specificId = menu->selectedEntry + 1;
        } else {
            action->target.specificId = skills[menu->selectedEntry];
        }
        result = 3;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

/* measured: btlEffectListMenuSkillOnDraw nd 102 -> 0 with propagation off (width and height are evaluated before the position arguments). */
#pragma opt_propagation off
/* Draw the Skill entry of the battle list menu. */
// FUN_002be720
void btlEffectListMenuSkillOnDraw(FormationMenuState* menu, s16 offsetX, s16 offsetY, BtlAction* action)
{
    s16 row;
    s16 y;
    s32 x;
    s16 first;
    s32 count;
    u16 id;
    u16* skillList;
    u16 skills[16];
    f32 width;
    f32 height;

    width = menu->textColumns * 19 + 4;
    height = menu->visibleEntries * 18 + 4;
    btlEffectDrawQuad2D((f32)(offsetX + menu->x - 2), (f32)(offsetY + menu->y - 2), width, height, 0.0f, 0.0f,
                  0xc0c0c0c0, 0);
    if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
        menu->entryCount = 0x26f;
    } else {
        menu->entryCount = btlEffectListMenuCollectSkills(action, skills);
    }
    count = (u16)(menu->visibleEntries <= menu->entryCount ? menu->visibleEntries : menu->entryCount);
    x = (s16)(menu->x + offsetX);
    y = menu->y + offsetY - 8;
    first = menu->firstEntry;
    row = 0;
    skillList = &skills[first];
    for (; row < count; row++) {
        if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
            id = first + row + 1;
        } else {
            id = skillList[row];
        }
        if (menu->selectedEntry == first + row) {
            frFontDrawText(x, y, 0.0f, -1, 1, 2, gSkillNameTable[id], 0, 0);
        } else {
            frFontDrawText(x, y, 0.0f, -1, 0, 2, gSkillNameTable[id], 0, 0);
        }
        y += 0x12;
    }
}
#pragma opt_propagation reset

// FUN_002BE9D0
void btlEffectListMenuItemOnOpen(void)
{
}

/* Input of the Item entry of the battle list menu: choose a consumable (commandId 3). */
// Provisional name: runev2 lm1-wheel (FORCED reachability only): runs while the Item child is open (flips 1742, 1809, return 0 = no choice yet); the Cross choice (commandId 3, item id 0xfa1 + entry) and the consumable list picture were not captured
// FUN_002BE9E0
u32 btlEffectListMenuItemOnInput(FormationMenuState* menu, BtlAction* action)
{
    u16 state;
    u16 skill;
    u32 result;

    menu->entryCount = 0xdf;
    state = btlEffectListMenuHandleInput(menu);
    switch (state) {
    case 1:
        result = 1;
        break;
    case 2:
        action->target.commandId = BTL_COMMAND_ITEM;
        action->target.itemId = menu->selectedEntry + 0xfa1;
        skill = datCalcGetSkillCardSkillId(action->target.itemId);
        action->target.specificId = skill;
        result = 3;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

/* measured: btlEffectListMenuItemOnDraw nd 102 -> 0 with propagation off (width and height are evaluated before the position arguments). frFontDrawText takes the text slot as u32, so the datGetItemName text pointer is cast at the call. */
#pragma push
#pragma opt_propagation off
/* Draw the Item entry of the battle list menu. */
// Provisional name: runev2 lm1-wheel (FORCED reachability only): called at flip 1741 when the Item child opens; no picture of the Item child was taken
// FUN_002bea80
void btlEffectListMenuItemOnDraw(FormationMenuState* menu, s16 offsetX, s16 offsetY)
{
    s16 row;
    s16 y;
    s32 x;
    s16 first;
    s32 count;
    s32 labelBase;
    u16 labelId;
    f32 width;
    f32 height;

    width = menu->textColumns * 19 + 4;
    height = menu->visibleEntries * 18 + 4;
    btlEffectDrawQuad2D((f32)(offsetX + menu->x - 2), (f32)(offsetY + menu->y - 2), width, height, 0.0f, 0.0f,
                  0xc0c0c0c0, 0);
    menu->entryCount = 0xdf;
    count = (u16)(menu->visibleEntries <= menu->entryCount ? menu->visibleEntries : menu->entryCount);
    x = (s16)(menu->x + offsetX);
    y = menu->y + offsetY - 8;
    first = menu->firstEntry;
    row = 0;
    labelBase = first + 0xfa1;
    for (; row < count; row++) {
        labelId = labelBase + row;
        if (menu->selectedEntry == first + row) {
            frFontDrawText(x, y, 0.0f, -1, 1, 2, datGetItemName(labelId, 0), 0, 0);
        } else {
            frFontDrawText(x, y, 0.0f, -1, 0, 2, datGetItemName(labelId, 0), 0, 0);
        }
        y += 0x12;
    }
}

#pragma pop
// FUN_002BECC0
u16 btlEffectGetBattleCommandCalcState(void)
{
    KwlnTask* task;
    u16* state;

    task = kwlnTaskGetTaskByName("battle_command_calc");
    if (task == NULL) {
        return BTL_CMD_CALC_READY;
    }
    state = kwlnTaskGetWorkData(task);
    return *state;
}

/* Put the battle command task back into command input (after the target or analyze window is cancelled). */
// FUN_002BED10
void btlEffectReturnToCommandInput(void)
{
    KwlnTask* task;
    BtlMenuTask* work;

    if ((task = kwlnTaskGetTaskByName("battle_command_calc")) == NULL) {
        return;
    }
    work = kwlnTaskGetWorkData(task);
    if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
        if (work->state == BTL_CMD_CALC_TARGET) {
            work->state = BTL_MENU_RESUME_LIST;
        }
    } else {
        switch (work->action->target.commandId) {
        case BTL_COMMAND_TACTICS:
            bpRootCancelSelection();
            break;
        default:
            bpRootCancelCommandDecision();
            break;
        }
        work->state = 2;
    }
}

/* Put the battle command task back into command input for a target-state caller. */
// Provisional name: runev2 bt2-cancel / bt2-skill: a Circle in a target window calls the plain btlEffectReturnToCommandInput(0) (btlAction.c:1761) and never FromTarget; FromTarget is called at btlAction.c:1790 on a CROSS confirm of a target for command BTL_COMMAND_TACTICS (not on cancel); with the list-menu bit clear the body (btlEffect.c:2020-2058) does NOT behave like the plain function: it finds the 'battle_command_calc' task, calls bpRootCompleteSelection(targeted unit id) for TACTICS and sets the task state 2; only with flags2 0x2000000 set it moves state 3 -> 6; the tactics target confirm was not run
// FUN_002BEDD0
void btlEffectReturnToCommandInputFromTarget(BtlAction* action)
{
    KwlnTask* task;
    BtlMenuTask* work;

    if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
        if ((task = kwlnTaskGetTaskByName("battle_command_calc")) != NULL) {
            work = kwlnTaskGetWorkData(task);
            if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
                if (work->state == BTL_CMD_CALC_TARGET) {
                    work->state = BTL_MENU_RESUME_LIST;
                }
            } else {
                switch (work->action->target.commandId) {
                case BTL_COMMAND_TACTICS:
                    bpRootCancelSelection();
                    break;
                default:
                    bpRootCancelCommandDecision();
                    break;
                }
                work->state = 2;
            }
        }
    } else {
        if ((task = kwlnTaskGetTaskByName("battle_command_calc")) != NULL) {
            work = kwlnTaskGetWorkData(task);
            switch (work->action->target.commandId) {
            case BTL_COMMAND_TACTICS:
                bpRootCompleteSelection(action->unit->id);
                break;
            default:
                break;
            }
            work->state = 2;
        }
    }
}

/* W416 shape probe: update.state if/else chain converted to ascending switch cases; nd550/object892 -> nd537/object900, window912. */
// FUN_002BEF20
void* btlEffectUpdateBattleCommandCalcTask(KwlnTask* task)
{
    BtlMenuTask* work;
    FormationMenuState* menu;
    FormationMenuState* parent;
    BtlAction* action;
    FormationUpdateResult result;
    u16 inputResult;

    if (btlFadeSuppressesFormationUpdates() != 0) {
        return KWLNTASK_CONTINUE;
    }
    if ((gBtl->flags2 & BTL_FLAG2_UNK04) != 0) {
        return KWLNTASK_CONTINUE;
    }
    work = kwlnTaskGetWorkData(task);
    switch (work->state) {
    case BTL_CMD_CALC_TARGET:
    case BTL_CMD_CALC_READY:
    case BTL_CMD_CALC_ANALYZE:
    case BTL_CMD_CALC_AUTO:
        return KWLNTASK_CONTINUE;
    }
    if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
        datSetFlag(0x140c, 1);
        datSetFlag(0x1409, 1);
        if (work->state == BTL_MENU_RESUME_LIST) {
            work->state = 2;
            return KWLNTASK_CONTINUE;
        }
        menu = work->current;
        if (menu != NULL && menu->onInput != NULL) {
            inputResult = menu->onInput(menu, work->action);
            switch (inputResult) {
            case BTL_COMMAND_NONE:
            case BTL_COMMAND_PERSONA_CHANGED:
                break;
            case BTL_COMMAND_ATTACK:
                parent = menu->parent;
                if (parent != NULL) {
                    work->current = parent;
                    parent->child = NULL;
                }
                break;
            case BTL_COMMAND_SKILL:
                if (menu->child != NULL) {
                    work->current = menu->child;
                }
                break;
            case BTL_COMMAND_TACTICS:
                parent = menu->parent;
                if (parent != NULL) {
                    work->current = parent;
                    parent->child = NULL;
                }
            case BTL_COMMAND_ITEM:
                work->state = BTL_CMD_CALC_TARGET;
                break;
            case BTL_COMMAND_ESCAPE:
                work->state = BTL_CMD_CALC_READY;
                break;
            }
        }
    } else {
        datSetFlag(0x140c, 0);
        datSetFlag(0x1409, 0);
        action = work->action;
        if (bpRootHasCommandResult() != 0) {
            bpRootGetCommandResult(&result);
            action->target.commandId = result.state;
            switch (result.state) {
            case BTL_COMMAND_ATTACK:
                action->target.specificId = datCalcGetAttackSkillId(action->unit->datUnit);
                work->state = BTL_CMD_CALC_TARGET;
                break;
            case BTL_COMMAND_SKILL:
                action->target.specificId = result.value1;
                work->state = BTL_CMD_CALC_TARGET;
                break;
            case BTL_COMMAND_ITEM:
                action->target.itemId = result.value0;
                action->target.specificId = datCalcGetSkillCardSkillId(result.value0);
                work->state = BTL_CMD_CALC_TARGET;
                break;
            case BTL_COMMAND_TACTICS:
                if ((result.flags & 1) != 0 || (result.flags & 2) != 0) {
                    action->target.specificId = result.value1;
                    work->state = BTL_CMD_CALC_TARGET;
                } else {
                    work->state = BTL_CMD_CALC_READY;
                }
                break;
            case BTL_COMMAND_PERSONA_CHANGED:
                action->target.personaId = result.value2;
                work->state = BTL_CMD_CALC_READY;
                break;
            case BTL_COMMAND_ANALYZE:
                btlSetPreloadTarget(result.value4);
                work->state = BTL_CMD_CALC_ANALYZE;
                break;
            case BTL_COMMAND_ESCAPE:
            case BTL_COMMAND_WAIT:
                work->state = BTL_CMD_CALC_READY;
                break;
            case BTL_COMMAND_RUSH:
                work->state = BTL_CMD_CALC_AUTO;
                break;
            }
        }
    }
    return KWLNTASK_CONTINUE;
}

/* Draw task of the battle command menu: while a list menu is open (flags2 0x2000000) calls each menu record's onDraw
 * along the parent / child chain. */
// FUN_002BF2B0
void* btlEffectUpdateBattleCommandDrawTask(KwlnTask* task)
{
    BtlMenuTask* work;
    FormationMenuState* entry;
    void (*callback)(FormationMenuState*, u32, u32, BtlAction*);

    if (btlFadeSuppressesFormationUpdates() != 0) {
        return KWLNTASK_CONTINUE;
    }
    if ((gBtl->flags2 & BTL_FLAG2_UNK04) != 0) {
        return KWLNTASK_CONTINUE;
    }
    if ((gBtl->flags2 & BTL_FLAG2_LIST_MENU_OPEN) != 0) {
        work = kwlnTaskGetWorkData(task);
        entry = work->menu;
        do {
            callback = entry->onDraw;
            if (callback != 0) {
                callback(entry, 0x10, 300, work->action);
            }
            entry = entry->child;
        } while (entry != 0);
    }
    return KWLNTASK_CONTINUE;
}


// FUN_002BF370
void btlEffectDestroyBattleCommandCalcTask(KwlnTask* task)
{
    s32 result;
    void* work;

    bpRootEndCommandInput();
    result = btlTargetCanToggleRush();
    if (result == 1) {
        gBtl->flags = gBtl->flags | 0x4000;
        bpRootClearRushSecondaryHideRequest();
    }
    work = kwlnTaskGetWorkData(task);
    RwFree(work);
    gBtl->menuTask = NULL;
}

/* Creates the 'battle_command_calc' task (and its 'battle_command_draw' child) for an action, sets up the command
 * panel for the actor's status and resets the list menu root's parent. */
// FUN_002bf3f0
KwlnTask *btlEffectCreateBattleCommandCalcTask(BtlAction *action)
{
    BtlMenuTask *work;
    u32 status;

    if (btlTargetCanToggleRush() == 1) {
        gBtl->flags &= ~0x4000;
    }
    if (kwlnTaskGetTaskByName("battle_command_calc") != NULL) {
        return NULL;
    }
    work = RwMalloc(sizeof(*work), 0x40000);
    memset(work, 0, sizeof(*work));
    work->task = kwlnTaskCreate(gBtl->btlTask, "battle_command_calc", KWLN_PRIO_GAME_ROOT_BASE, btlEffectUpdateBattleCommandCalcTask, btlEffectDestroyBattleCommandCalcTask, work);
    kwlnTaskCreate(work->task, "battle_command_draw", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, btlEffectUpdateBattleCommandDrawTask, NULL, work);
    gBtl->menuTask = work->task;
    gBtlEffectListMenuRoot.parent = NULL;
    gBtlEffectListMenuRoot.child = NULL;
    work->menu = &gBtlEffectListMenuRoot;
    work->current = &gBtlEffectListMenuRoot;
    work->action = action;
    work->state = 2;
    status = datCalcGetBadStatus(action->unit->datUnit);
    if (status & (UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_DEAD)) {
        bpRootDisableAttackCommand();
    } else {
        bpRootEnableAttackCommand();
    }
    if (btlCond_ESCAPE(action, 0) == 0) {
        bpRootDisableEscapeCommand();
    } else {
        bpRootEnableEscapeCommand();
    }
    if (status & UNIT_BADSTATUS_NO_SKILLS) {
        bpRootDisableSkillCommand();
    } else {
        bpRootEnableSkillCommand();
    }
    if (status & (UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_DEAD)) {
        bpRootDisableItemCommand();
    } else {
        bpRootEnableItemCommand();
    }
    if ((action->flags & BTLACTION_FLAG_PERSONA_COMMAND_ENABLED) == 0) {
        bpRootDisablePersonaCommand();
    } else {
        bpRootEnablePersonaCommand();
    }
    bpRootEnableOperationCommand();
    bpRootEnableWaitCommand();
    btlBossDisablePanelCommands();
    bpRootBeginCommandInput();
    return work->task;
}
// FUN_002bf650

void btlEffectDestroyBattleCommandCalcTaskByName(void)
{
  KwlnTask *task;

  if ((task = kwlnTaskGetTaskByName("battle_command_calc")) == NULL) {
    return;
  }
  kwlnTaskDestroyWithHierarchy(task);
  return;
}

/* Show the message that explains why the chosen command slot is blocked (rage, fear, ...). */
// FUN_002BF690
void btlEffectShowBlockedMessage(u16 id)
{
    BtlMenuTask* work;
    BtlAction* action;
    u32 status;
    u32 flag;
    s32 line;

    work = kwlnTaskGetWorkData(gBtl->menuTask);
    action = work->action;
    status = datCalcGetBadStatus(action->unit->datUnit);
    line = 0;
    switch (id) {
    case 1:
        if ((status & UNIT_BADSTATUS_FREEZE) != 0) {
            line = 0xcd;
        } else if ((status & UNIT_BADSTATUS_SHOCK) != 0) {
            line = 0xce;
        }
        break;
    case BTL_COMMAND_SKILL:
        if ((status & UNIT_BADSTATUS_FREEZE) != 0) {
            line = 0xcd;
        } else if ((status & UNIT_BADSTATUS_SHOCK) != 0) {
            line = 0xce;
        } else if ((status & UNIT_BADSTATUS_DIZZY) != 0) {
            line = 0xd0;
        }
        break;
    case BTL_COMMAND_ITEM:
        if ((status & UNIT_BADSTATUS_FREEZE) != 0) {
            line = 0xcd;
        } else if ((status & UNIT_BADSTATUS_SHOCK) != 0) {
            line = 0xce;
        } else {
            flag = btlGetEncountId();
            if (flag == BTLENCOUNT_NYX) {
                line = 0xd1;
            }
        }
        break;
    case BTL_COMMAND_PERSONA_CHANGED:
        line = 0xd6;
        break;
    case BTL_COMMAND_ESCAPE:
    case BTL_COMMAND_ESCAPE_0C:
        if (btlCond_ESCAPE(action, 0) == 0) {
            line = 0xd7;
        }
        break;
    }
    if (line != 0) {
        bpRootShowActionNameBannerFromArchive(gBtl->mesHandleIdx, line);
    }
}

// FUN_002bf850

void btlEffectShowBlockedMessageAttack(void)

{
  btlEffectShowBlockedMessage(1);
  return;
}

// FUN_002bf880

void btlEffectShowBlockedMessageEscape(void)

{
  btlEffectShowBlockedMessage(BTL_COMMAND_ESCAPE);
  return;
}

// FUN_002bf8b0

void btlEffectShowBlockedMessageSkill(void)

{
  btlEffectShowBlockedMessage(BTL_COMMAND_SKILL);
  return;
}

// FUN_002bf8e0

void btlEffectShowBlockedMessageItem(void)

{
  btlEffectShowBlockedMessage(BTL_COMMAND_ITEM);
  return;
}

// FUN_002bf910

void btlEffectShowBlockedMessagePersona(void)

{
  btlEffectShowBlockedMessage(BTL_COMMAND_PERSONA_CHANGED);
  return;
}

// FUN_002bf940

void btlEffectShowBlockedMessageWait(void)

{
  btlEffectShowBlockedMessage(BTL_COMMAND_WAIT);
  return;
}

// Provisional name: runev2 noop1-*: called once per battle in the creation flip (1532) with the same arguments as btlEffectCreateNoop; none outside a battle; the module word 'btlEffect' still rests on file placement and call position
// FUN_002bf970

void btlEffectInitNoop(void)

{
  return;
}

// Provisional name: runev2 noop1-*: called once per battle when the battle is destroyed (flips 3598 / 2879, arguments (da22d0, 80, ..)); the module word 'btlEffect' still rests on file placement and call position
// FUN_002bf980

void btlEffectDestroyNoop(void)

{
  return;
}

// Provisional name: runev2 noop1-*: first called one flip after battle creation (1533) and per flip afterwards; the module word 'btlEffect' still rests on file placement and call position
// FUN_002bf990

void btlEffectUpdateNoop(void)

{
  return;
}

// Provisional name: runev2 noop1-*: called at battle creation (flip 1532, arguments (3, ..)) in the draw-init list; the module word 'btlEffect' still rests on file placement and call position
// FUN_002bf9a0

void btlEffectDrawNoop(void)

{
  return;
}

/* Draws the HP gauges of every unit with btlEffectDrawUnitHpGauge unless the fade suppresses updates. */
// FUN_002BF9B0
void btlEffectDrawAllUnitHpGauges(void)
{
    BtlUnit* unit;
    BtlUnitList* list;
    u32 alpha;
    u32 listIndex;
    f32 firstZero;
    f32 zero;
    u32 callColor;

    if ((((gBtl->stateWork.currState != BTL_STATE_TEST) && (btlFadeSuppressesFormationUpdates() == 0)) &&
         ((gBtl->flags2 & BTL_FLAG2_UNK04) == 0)) &&
        ((gBtl->flags & 0x800) != 0)) {
        for (listIndex = 0; listIndex < 4; listIndex = listIndex + 1) {
            list = &gBtl->unitLists[listIndex];
            for (unit = list->head; unit != NULL; unit = unit->next) {
                if (unit->datUnit != NULL) {
                    zero = 0.0f;
                    if (unit->cols[1].a != 0) {
                        alpha = 0xff;
                    } else {
                        alpha = 0;
                    }
                    firstZero = zero;
                    callColor = alpha | 0xb4736400;
                    btlEffectDrawUnitHpGauge(unit, firstZero, zero, callColor, &unit->hpGauge);
                }
            }
        }
    }
}

// Provisional name: runev2 bt1-wheel / bt2-wheel: after a failed Escape, 12 flips later (3129) btlEffectUpdateFinishEffectPacket runs once with no work words and returns 1 (finishes in its first update); one call in 2 runs; no party-panel slide function was hooked, so 'brings the party panels back' was not witnessed
// FUN_002bfab0

u32 btlEffectUpdateFinishEffectPacket(void* workData)
{
  bpRootShowPartyPanelsAfterAction();
  return 1;
}

// Provisional name: 'FinishEffect': see the update
// FUN_002BFAE0
BtlPacket* btlEffectCreateFinishEffectPacket(void)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_FINISHEFFECT, 0);
    packet->updateFunc = btlEffectUpdateFinishEffectPacket;
  /* retail returns the packet: v0 still holds it at jr $31 */
    return packet;
}

// Provisional name: 'Default': the packet of btlFormationCreateDefaultPacket slides the party panels out; the word 'Default' is its creator's
// FUN_002bfb20

u32 btlEffectUpdateDefaultPacket(void* workData)
{
  bpRootHidePartyPanelsForAction();
  return 1;
}

// FUN_002BFB50
u8 *btlFormationCreateDefaultPacket(void)
{
    u8 *task;

    task = (u8 *)btlPacketCreate(BTLMESSAGE_PACKET_HIDE_PARTY_PANELS, (s32)0);
    ((BtlPacket *)task)->updateFunc = btlEffectUpdateDefaultPacket;
    return task;
}

// FUN_002BFB90
u32 btlEffectUpdateBattlePanelLoadPacket(void* workData)
{
    s32* state = workData;
    u32 result;

    if (*state == 0) {
        bpRootRequestResources();
        *state = 1;
    } else {
        result = bpRootIsLoadingResources();
        if (result == 0) {
            return 1;
        }
    }
    return 0;
}

// FUN_002BFC00
BtlPacket* btlEffectCreateBattlePanelLoadPacket(void)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLMESSAGE_PACKET_BATTLEPANELLOAD, 4);
    packet->flags = packet->flags & 0xfe;
    packet->updateFunc = btlEffectUpdateBattlePanelLoadPacket;
    *(s32*)packet->workData = 0;
    return packet;
}

// FUN_002bfc50

void btlTimeLimitSetFrozen(void)

{
  func_0045a430();
  return;
}

// FUN_002bfc70

void btlTimeLimitSetPaused(s32 mode)

{
  func_0045af70(mode);
  return;
}

// FUN_002bfc90

u32 btlTimeLimitGetSeconds(void)

{
  return Y_TimeLimit_GetSeconds();
}

/* Candidate list of the target selection (P3 layout): entry pointers, then counters. */
/* NONMATCHING (nd 327): retail reaches one shared store block from two places with fewer live values (frame 0xb0, 172
 * instructions); the selected-flag form needs frame 0xc0 and 180 instructions. */
/* measured: btlTargetSelectionCollectUnits nd 473 -> 0 with opt_loop_invariants on (hoists the filter bit tests out of the walk). */
#pragma push
#pragma opt_loop_invariants on
// FUN_002BFCB0
void btlTargetSelectionCollectUnits(BtlAction *action, BtlTargetSelection *selection, u8 sideFlags, u8 filterFlags, u32 statusMask)
{
    /* Retail leaves both side masks unset when the acting unit's genus is neither 0 nor 1: the switch jumps past
     * the stores. */
    u16 sideA;
    u16 sideB;
    u16 mask;
    BtlAction *current;
    BtlUnit *unit;

    memset(selection->entries, 0, sizeof(selection->entries));
    selection->count = 0;
    selection->selected = 0;
    selection->flags = 0;
    selection->flags |= 1;
    if (action != NULL) {
        switch (action->unit->genus) {
        case UNIT_GENUS_PC:
            sideA = 1;
            sideB = 2;
            break;
        case UNIT_GENUS_EC:
            sideA = 2;
            sideB = 1;
            break;
        }
    } else {
        sideA = 1;
        sideB = 2;
    }
    mask = 0;
    if ((sideFlags & BTL_TARGET_SIDE_OWN) != 0) {
        mask |= sideA;
    }
    if ((sideFlags & BTL_TARGET_SIDE_OPPOSING) != 0) {
        mask |= sideB;
    }
    if ((sideFlags & BTL_TARGET_SIDE_PERSONA) != 0) {
        mask |= 4;
    }
    if ((filterFlags & BTL_TARGET_FILTER_SELF_ONLY) != 0) {
        selection->entries[0] = action;
        selection->count = 1;
        return;
    }
    for (current = gBtl->actionList.tail; current != NULL; current = current->prev) {
        if (action != NULL && (current->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) == 0) {
            continue;
        }
        if ((current->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
            continue;
        }
        unit = current->unit;
        if (unit->genus != UNIT_GENUS_PS && (unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE) == 0) {
            continue;
        }
        if ((mask & (1 << unit->genus)) == 0) {
            continue;
        }
        if ((mask & 4) == 0) {
            if ((filterFlags & BTL_TARGET_FILTER_EXCLUDE_SELF) != 0 && action == current) {
                continue;
            }
            if ((filterFlags & BTL_TARGET_FILTER_INCLUDE_DEAD) == 0 && datCalcIsDead(unit->datUnit, 0) != 0) {
                continue;
            }
            if ((filterFlags & BTL_TARGET_FILTER_DOWNED_ONLY) != 0) {
                if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) == 0) {
                    continue;
                }
            } else if (statusMask != 0) {
                if ((unit->datUnit->bad & ~UNIT_BADSTATUS_DOWN) == 0) {
                    continue;
                }
                if (datCalcChkBadStatus(unit->datUnit, statusMask) != 0) {
                    continue;
                }
            }
        }
        selection->entries[selection->count] = current;
        selection->count++;
    }
}
#pragma pop

/* Fills `selection` with the units a skill can target: sides come from the skill's targetKind, the filter from
 * targetRange; a nonzero swapSides reverses a single target side, leaves mixed sides alone and changes
 * self-only to exclude-self. */
// FUN_002bff60
u16 btlTargetSelectionCollectForSkill(BtlAction* action, BtlTargetSelection* selection, u16 skillId, s32 swapSides)
{
  u8 filter;
  u8 sides;
  u8 aimedSides;

  if (selection != NULL) {
    sides = gBtlSkillTable[skillId].targetKind;
    filter = gBtlSkillTable[skillId].targetRange;
    if (swapSides != 0) {
      aimedSides = sides;
      if (((aimedSides & BTL_TARGET_SIDE_OWN) != 0) && ((aimedSides & BTL_TARGET_SIDE_OPPOSING) == 0)) {
        sides &= ~BTL_TARGET_SIDE_OWN;
        sides |= BTL_TARGET_SIDE_OPPOSING;
      }
      else if (((aimedSides & BTL_TARGET_SIDE_OPPOSING) != 0) && ((aimedSides & BTL_TARGET_SIDE_OWN) == 0)) {
        sides &= ~BTL_TARGET_SIDE_OPPOSING;
        sides |= BTL_TARGET_SIDE_OWN;
      }
      if ((filter & BTL_TARGET_FILTER_SELF_ONLY) != 0) {
        filter &= ~BTL_TARGET_FILTER_SELF_ONLY;
        filter |= BTL_TARGET_FILTER_EXCLUDE_SELF;
      }
    }
    btlTargetSelectionCollectUnits(action, selection, sides, filter, gBtlSkillTable[skillId].effectId);
  }
  return gBtlSkillTable[skillId].kind;
}

/* W322 probe: btlTargetSelectionStepWithDpad with opt_loop_invariants on improved normalized_diff 1574 -> 1570 (object 1988/2064). */
/* W357 measured btlTargetSelectionStepWithDpad: opt_lifetimes on stacked with existing opt_loop_invariants on, nd1570/1988B -> nd1565/1988B; window 2064B. */
/* BtlCore2 W419 negative: absolute aliases for c0070 DAT_007e095{2,4,8,a} worsened nd1565->1604 and grew 1988->2028B (window2064); per-symbol probes also worsened nd1577-1588. */
typedef struct BtlTargetCandidate
{
    BtlAction* action; // 0x00
    u16 index;         // 0x04. Index in the selection
    u16 rank;          // 0x06. Place in the party list (vertical moves)
    f32 angle;         // 0x08. Signed distance from the screen axis (horizontal moves)
} BtlTargetCandidate;

/* measured: btlTargetSelectionStepWithDpad fnalign edit instructions 598 -> 262 with opt_loop_invariants + opt_lifetimes (the quad and sort loops keep their
 * constants and bounds in registers); the declaration order (aggregates in reverse stack order) then 262 -> 20. The sort bound is `count - 1`
 * written in the loop test (opt_loop_invariants hoists it as a frontend temporary, numbered before the later webs of `i`, which the sorts reuse
 * as their index under opt_lifetimes): 20 -> 2; with `last` as a named local the bound is a codegen temporary numbered after every web, whatever
 * is merged (25). `selection->count <= 1` is the early-return `slti $at` spelling (matching-levers D.8): 2 -> 0. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Move the target cursor between the candidate units with the d-pad. */
// FUN_002C0070
void btlTargetSelectionStepWithDpad(BtlAction* action, BtlTargetSelection* selection)
{
    RwV2d point;
    RwV2d closest;
    RwV2d offset;
    RwV2d axis;
    RwV3d center;
    RwV3d facing;
    RwV2d lineEnd;
    RwV2d lineStart;
    BtlTargetCandidate entries[12];
    BtlAction* swapAction;
    u16 idx;
    u16 mask;
    f32 angle;
    BtlUnit* other;
    u16 prev;
    u16 next;
    BtlUnit* unit;
    f32 dot;
    f32 distance;
    BtlAction* entry;
    u16 i;
    u32 swapped;
    u16 swapIndex;
    u16 k;
    u16 rank;
    u16 count;
    u32 pressed;
    BtlAction* current;
    u16 dir;
    if (selection->count <= 1) {
        return;
    }
    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) {
        dir = 1;
        pressed = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_RIGHT) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_RIGHT) != 0;
    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT) != 0) {
        dir = 0;
        pressed = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_LEFT) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_LEFT) != 0;
    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0) {
        dir = 2;
        pressed = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_UP) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_UP) != 0;
    } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0) {
        dir = 3;
        pressed = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN) != 0;
    } else {
        return;
    }
    switch (dir) {
    case 1:
    case 0:
        btlUnitGetSphereWorldCenter(action->unit, &center);
        mask = btlEffectCollectGenusMask(selection);
        btlUnitGetGroupBounds(mask, 0, &facing, NULL, NULL, 1);
        lineStart.x = center.x;
        lineStart.y = center.z;
        lineEnd.x = facing.x;
        lineEnd.y = facing.z;
        offset.x = center.x - facing.x;
        offset.y = center.z - facing.z;
        axis.x = offset.y;
        axis.y = -offset.x;
        RwV2dNormalize(&axis, &axis);
        count = 0;
        for (i = 0; i < selection->count; i++) {
            entry = selection->entries[i];
            btlUnitGetSphereWorldCenter(entry->unit, &center);
            point.x = center.x;
            point.y = center.z;
            distance = btlTargetPointLineDistance(&lineStart, &lineEnd, &point, &closest);
            offset.x = point.x - closest.x;
            offset.y = point.y - closest.y;
            RwV2dNormalize(&offset, &offset);
            dot = offset.x * axis.x + offset.y * axis.y;
            if (!(0.0f < dot)) {
                entries[count].angle = distance;
            } else {
                entries[count].angle = -distance;
            }
            entries[count].action = entry;
            entries[count].index = i;
            count++;
        }
        do {
            swapped = 0;
            for (i = 0; i < count - 1; i++) {
                if (entries[i].angle < entries[i + 1].angle) {
                    angle = entries[i].angle;
                    swapAction = entries[i].action;
                    swapIndex = entries[i].index;
                    entries[i].action = entries[i + 1].action;
                    entries[i].index = entries[i + 1].index;
                    entries[i].angle = entries[i + 1].angle;
                    entries[i + 1].action = swapAction;
                    entries[i + 1].index = swapIndex;
                    entries[i + 1].angle = angle;
                    swapped = 1;
                }
            }
        } while (swapped != 0);
        current = btlFormationCurrentEntry(selection);
        for (k = 0; k < count; k++) {
            if (entries[k].action == current) {
                break;
            }
        }
        if (dir == 1) {
            if (k + 1 == count) {
                idx = pressed != 0 ? entries[0].index : selection->selected;
            } else {
                next = k + 1;
                idx = entries[next].index;
            }
        } else {
            if (k == 0) {
                idx = pressed != 0 ? entries[count - 1].index : selection->selected;
            } else {
                prev = k - 1;
                idx = entries[prev].index;
            }
        }
        break;
    case BTL_DPAD_UP:
    case BTL_DPAD_DOWN:
        count = 0;
        for (i = 0; i < selection->count; i++) {
            entry = selection->entries[i];
            if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) {
                unit = entry->unit;
                if (unit->genus == UNIT_GENUS_PC) {
                    rank = 0;
                    for (other = gBtl->unitLists[UNIT_GENUS_PC].tail; other != NULL; other = other->prev) {
                        if (other == unit) {
                            break;
                        }
                        rank++;
                    }
                    entries[count].action = entry;
                    entries[count].index = i;
                    entries[count].rank = rank;
                    count++;
                }
            }
        }
        if (count == 0) {
            return;
        }
        if (count >= 2) {
            do {
                swapped = 0;
                for (i = 0; i < count - 1; i++) {
                    if (entries[i].rank < entries[i + 1].rank) {
                        rank = entries[i].rank;
                        swapAction = entries[i].action;
                        idx = entries[i].index;
                        entries[i].action = entries[i + 1].action;
                        entries[i].index = entries[i + 1].index;
                        entries[i].rank = entries[i + 1].rank;
                        entries[i + 1].action = swapAction;
                        entries[i + 1].index = idx;
                        entries[i + 1].rank = rank;
                        swapped = 1;
                    }
                }
            } while (swapped != 0);
        }
        current = btlFormationCurrentEntry(selection);
        for (k = 0; k < count; k++) {
            if (entries[k].action == current) {
                break;
            }
        }
        if (k != count) {
            if (dir == BTL_DPAD_UP) {
                if (k + 1 == count) {
                    idx = pressed != 0 ? entries[0].index : selection->selected;
                } else {
                    next = k + 1;
                idx = entries[next].index;
                }
            } else {
                if (k == 0) {
                    idx = pressed != 0 ? entries[count - 1].index : selection->selected;
                } else {
                    prev = k - 1;
                    idx = entries[prev].index;
                }
            }
        }
        break;
    }
    if (selection->selected != idx) {
        selection->selected = idx;
        selection->flags |= 1;
    }
}
#pragma pop

// FUN_002C0880
BtlAction* btlFormationCurrentEntry(BtlTargetSelection* selection)
{
    return selection->entries[selection->selected];
}

// FUN_002C08A0
void btlFormationEntrySetSelected(BtlTargetSelection* selection, const BtlAction* target)
{
    selection->targetUid = target->uid;
}

// FUN_002C08B0
void btlFormationEntryCopySelected(BtlTargetSelection* destination, const BtlTargetSelection* source)
{
    destination->targetUid = source->targetUid;
}

// FUN_002C08C0 MATCHING
BtlAction* btlTargetSelectionFindActionByUid(BtlTargetSelection* selection)
{
    BtlAction* entry;
    DatUnit* datUnit;

    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
            continue;
        }
        if ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) == 0) {
            continue;
        }
        datUnit = entry->unit->datUnit;
        if (datUnit != NULL && datCalcIsDead(datUnit, 0) != 0) {
            continue;
        }
        if (entry->uid != selection->targetUid) {
            continue;
        }
        return entry;
    }
    return NULL;
}

/* Removing this loses btlTargetSelectionSelectByUid (MATCH nd0 -> MISMATCH nd12) - measured W161. */
/* Removing this loses FUN_002c09f0 (MATCH nd0 -> MISMATCH nd50) - measured W161. */
// FUN_002C0970
#pragma opt_common_subs off
u32 btlTargetSelectionSelectByUid(BtlTargetSelection* selection)
{
    s32 count;
    s32 index;
    u64 target;

    selection->selected = 0;
    target = selection->targetUid;
    if (target == 0) {
        return 0;
    }
    index = 0;
    count = selection->count;
    for (; (index & 0xffff) < count; index = (u16)(index + 1)) {
        if (target == selection->entries[(u16)index]->uid) {
            selection->selected = index;
            return 1;
        }
    }
    return 0;
}
#pragma opt_common_subs on

/* measured: btlEffectCollectGenusMask MATCH only with opt_loop_invariants on (MISMATCH nd 50 without). */
#pragma opt_loop_invariants on
// FUN_002C09F0
u32 btlEffectCollectGenusMask(BtlTargetSelection* selection)
{
  u32 result;
  u16 count;
  s32 index;
  u32 bit;

  result = 0;
  index = 0;
  count = selection->count;
  bit = 1;
  for (; (index & 0xffff) < count; index = (u16)(index + 1)) {
    u8 genus = selection->entries[(u16)index]->unit->genus;
    result = (result | ((bit << genus) & 0xffff)) & 0xffff;
  }
  return result;
}
#pragma opt_loop_invariants reset

// FUN_002C0A50
void btlTargetSelectionSetTargetByUnitId(unit, id)
BtlUnit* unit;
u16 id;
{
    BtlAction* destination;
    BtlAction* source;
    BtlUnit* other;
    /* Retail's view in this function (config/retail_view_allowlist.txt): the u16 id is zero-extended for a full-word parameter. */
    extern BtlUnit* btlUnitFindFromId(u32 id);

    destination = btlActionFindByUnit(unit);
    other = btlUnitFindFromId(id);
    if (other == NULL) {
        return;
    }
    source = btlActionFindByUnit(other);
    if (source == NULL) {
        return;
    }
    btlActionSelection(destination)->targetUid = source->uid;
}

/* measured: opt_lifetimes on gives the two target searches their retail registers (31 -> 0 edits). */
#pragma opt_lifetimes on
/* Preselect the most sensible target (a cure target, a heal target with the lowest HP) when a target window opens. */
// Provisional name: tail of the 90-line body skimmed: which candidate is preselected per skill effect kind is only partly read
// FUN_002C0AC0
void btlTargetSelectionChooseDefault(BtlAction* action, BtlTargetSelection* selection)
{
    u16 skillId;
    u32 status;
    u16 i;
    u16 bestValue;
    s16 bestIndex;
    u16 value;

    if (selection->count > 1) {
        switch (action->target.commandId) {
        case BTL_COMMAND_ATTACK:
        case BTL_COMMAND_ITEM:
        case BTL_COMMAND_SKILL:
            skillId = action->target.specificId;
            if (gBtlSkillTable[skillId].kind == 0) {
                if (gBtlSkillTable[skillId].type == BTL_SKILL_TYPE_CURE) {
                    if (gBtlSkillTable[skillId].badStatusMask != 0) {
                        status = gBtlSkillTable[skillId].badStatusMask;
                        for (i = 0; i < selection->count; i++) {
                            if (datCalcChkBadStatus(selection->entries[i]->unit->datUnit, status) != 0) {
                                selection->selected = i;
                                return;
                            }
                        }
                    }
                }
                if (gBtlSkillTable[skillId].buffMask != 0) {
                    status = gBtlSkillTable[skillId].buffMask;
                    for (i = 0; i < selection->count; i++) {
                        if (datCalcHasBuffStates(selection->entries[i]->unit->datUnit, status) == 0) {
                            selection->selected = i;
                            return;
                        }
                    }
                }
                switch (gBtlSkillTable[skillId].effectKind) {
                case BTL_SKILL_EFFECT_HEAL_FORMULA:
                case BTL_SKILL_EFFECT_HEAL_FIXED:
                case BTL_SKILL_EFFECT_HEAL_PERCENT_CURRENT:
                case BTL_SKILL_EFFECT_HEAL_PERCENT_MAX:
                case BTL_SKILL_EFFECT_HEAL_RANDOM:
                    bestValue = 0xffff;
                    bestIndex = -1;
                    for (i = 0; i < selection->count; i++) {
                        value = datCalcGetHp(selection->entries[i]->unit->datUnit);
                        if (value < bestValue) {
                            bestValue = value;
                            bestIndex = i;
                        }
                    }
                    if (bestIndex != -1) {
                        selection->selected = bestIndex;
                        return;
                    }
                    break;
                }
                switch (gBtlSkillTable[skillId].spEffectKind) {
                case BTL_SKILL_EFFECT_HEAL_FORMULA:
                case BTL_SKILL_EFFECT_HEAL_FIXED:
                case BTL_SKILL_EFFECT_HEAL_PERCENT_CURRENT:
                case BTL_SKILL_EFFECT_HEAL_PERCENT_MAX:
                case BTL_SKILL_EFFECT_HEAL_RANDOM:
                {
                    u16 minValueS;
                    u16 valueS;
                    u16 j;
                    s16 minIndexS;
                    minValueS = 0xffff;
                    minIndexS = -1;
                    for (j = 0; j < selection->count; j++) {
                        valueS = datCalcGetSp(selection->entries[j]->unit->datUnit);
                        if (valueS < minValueS) {
                            minValueS = valueS;
                            minIndexS = j;
                        }
                    }
                    if (minIndexS != -1) {
                        selection->selected = minIndexS;
                    }
                    break;
                }
                }
            }
            break;
        default:
            return;
        }
    }
}
#pragma opt_lifetimes off

/* Finds the active action whose unit has the given character id, is on one of the sides in sideMask (bit per genus)
 * and lacks the given bad status (a dead unit is skipped when the mask contains the dead bit); NULL when none. */
// FUN_002C0E30
BtlAction *btlActionFindByCharIdAndStatus(u16 charId, u32 sideMask, u32 statusMask)
{
    u32 status;
    BtlAction *action;
    u32 sides;
    u32 activeOnly;
    u32 id;
    BtlUnit *unit;

    status = statusMask;
    action = gBtl->actionList.tail;
    sides = sideMask & 0xffff;
    activeOnly = status & 0x80000;
    id = charId;
    while (action != NULL) {
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0 && (action->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0) {
            unit = action->unit;
            if ((sides & (1 << unit->genus)) != 0) {
                if ((activeOnly == 0 || datCalcIsDead(unit->datUnit, 0) == 0) &&
                    datCalcChkBadStatus(unit->datUnit, status) == 0 &&
                    unit->charId == id)
                    return action;
            }
        }
        action = action->prev;
    }
    return NULL;
}

// FUN_002C0F40
u16 btlCondCollectSideUnits(BtlAction* action, u32 selector, u32 excluded, u8 sideFlags, u32 rejected, FormationPredicate predicate, BtlAction** out)
{
    BtlTargetSelection candidates;
    BtlAction* unit;
    u16 index;
    u16 result;

    btlTargetSelectionCollectUnits(action, &candidates, sideFlags, 0, 0);
    result = 0;
    index = 0;
    while (index < candidates.count) {
        unit = candidates.entries[index];
        if (((unit->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((unit->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0) &&
            (datCalcChkBadStatus(unit->unit->datUnit, excluded) == 0) &&
            ((*predicate)(unit, selector) != rejected)) {
            if (out != 0) {
                out[result] = unit;
            }
            result++;
        }
        index++;
    }
    return result;
}

/* Whether any unit on the given sides satisfies an AI condition predicate (the FR / EN condition helper). */
// FUN_002C1080
u32 btlAICommandAnySideUnitMatches(BtlAction* action, u32 selector, u32 sideMaskArg, u32 excludedStatus, u16 optionsArg, FormationPredicate predicate)
{
    BtlAction *entry;
    BtlUnit *unit;
    u32 sideMask;
    u32 options;
    u32 requireDown;
    u32 checkElement;
    u32 checkKnowledge;
    u32 knowledgeKeep;
    u32 skipDead;
    s32 elementFlags;
    s8 buff;

    entry = gBtl->actionList.tail;
    sideMask = (u16)sideMaskArg;
    options = (u16)optionsArg;
    requireDown = options & BTLAI_MATCH_REQUIRE_DOWN;
    checkElement = options & BTLAI_MATCH_CHECK_BARRIER;
    checkKnowledge = options & (BTLAI_MATCH_SKIP_UNKNOWN | BTLAI_MATCH_ACCEPT_UNKNOWN);
    knowledgeKeep = options & BTLAI_MATCH_SKIP_UNKNOWN;
    skipDead = excludedStatus & 0x80000;
    for (; entry != NULL; entry = entry->prev) {
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0 || (entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) == 0) {
            continue;
        }
        unit = entry->unit;
        if ((sideMask & (1 << unit->genus)) == 0) {
            continue;
        }
        if (options != 0) {
            if (requireDown != 0 && datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DOWN) == 0) {
                continue;
            }
            if (checkElement != 0) {
                elementFlags = datCalcGetElementBit((s16)selector);
                if ((elementFlags & ELEMENT_MASK_NO_DAMAGE) == 0) {
                    if ((elementFlags & ELEMENT_MASK_PHYSICAL) != 0) {
                        buff = datCalcGetBuffLevel(unit->datUnit, DAT_BUFF_TETRAKARN);
                        if (buff > 0) {
                            continue;
                        }
                    } else if ((elementFlags & ELEMENT_BIT(ELEMENT_ALMIGHTY)) == 0) {
                        buff = datCalcGetBuffLevel(unit->datUnit, DAT_BUFF_MAKARAKARN);
                        if (buff > 0) {
                            continue;
                        }
                    }
                }
            }
            if (checkKnowledge != 0 && unit->genus == UNIT_GENUS_EC && btlAnalyzeIsElementKnown(entry, (s16)selector) == 0 &&
                datIsCharIdBitSet(unit->charId) == 0) {
                if (knowledgeKeep != 0) {
                    continue;
                }
                return 1;
            }
        }
        if ((skipDead == 0 || datCalcIsDead(unit->datUnit, 0) == 0) &&
            datCalcChkBadStatus(unit->datUnit, excludedStatus) == 0 && predicate(entry, selector) != 0) {
            return 1;
        }
    }
    return 0;
}

// FUN_002c12f0

u32 btlCond_MYHP(BtlAction* action, u32 percent)
{
  u32 max;
  u32 hp;

  hp = action->unit->datUnit->hp;
  max = datCalcGetMaxHp(action->unit->datUnit) & 0xffff;
  return hp * 100 <= max * percent;
}

// FUN_002c1360

u32 btlCondUnitHpAtLeastPercent(BtlAction* action, u32 percent)
{
  u32 max;
  u32 hp;

  hp = action->unit->datUnit->hp;
  max = datCalcGetMaxHp(action->unit->datUnit) & 0xffff;
  return !(hp * 100 < max * percent);
}

// FUN_002C13D0
s32 btlCond_MYMP(BtlAction* action, s32 percent)
{
    u32 max;
    u32 sp;

    sp = action->unit->datUnit->sp;
    max = datCalcGetMaxSp(action->unit->datUnit) & 0xffff;
    return sp * 100 <= max * percent;
}

// FUN_002C1440
s32 btlCond_FRHP(BtlAction* action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)((1 << ((u8)(action)->unit->genus)) & 0xFFFF), (u32)0x80000, (u16)0, btlCond_MYHP);
}

#pragma push
/* Removing this loses FUN_002c1490 (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C1490
s32 btlCond_ENHP(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCond_MYHP);
}
#pragma pop

#pragma push
/* Removing this loses btlCond_ENHP_O (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C14F0
s32 btlCond_ENHP_O(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCondUnitHpAtLeastPercent);
}
#pragma pop

// FUN_002C1550
s32 btlCond_MYLV_O(BtlAction* action, u32 level)
{
    u8 current;

    current = datCalcGetLevel(action->unit->datUnit);
    return level <= current;
}

// FUN_002C1590
s32 btlCond_FRLV_O(BtlAction* action, u32 conditionValue)
{
  u32 averageLevel = 0;

  averageLevel = btlTargetGetAverageLevel(1 << (action)->unit->genus & 0xffff, UNIT_BADSTATUS_DEAD);
  return conditionValue <= (averageLevel & 0xffff);
}

#pragma push
/* Removing this loses FUN_002c15e0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C15E0
s32 btlCond_ENLV_O(BtlAction* action, u32 conditionValue)
{
  u32 averageLevel = 0;
  u16 genus;
  u32 shift;
  if ((action)->unit->genus == UNIT_GENUS_PC) {
      shift = 1;
  } else {
      shift = 0;
  }
  genus = shift;
  averageLevel = btlTargetGetAverageLevel(1 << genus & 0xffff, UNIT_BADSTATUS_DEAD);
  return conditionValue <= (averageLevel & 0xffff);
}
#pragma pop


// FUN_002C1650
s32 btlCond_FRCNT(BtlAction* action, u32 conditionValue)
{
  u32 unitCount = 0;

  unitCount = btlTargetCountUnitsWithoutBadStatus(1 << action->unit->genus & 0xffff, UNIT_BADSTATUS_DEAD);
  return (unitCount & 0xffff) <= conditionValue;
}

#pragma push
/* Removing this loses FUN_002c16a0 (MATCH nd0 -> MISMATCH nd49) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C16A0
s32 btlCond_ENCNT(BtlAction* action, u32 conditionValue)
{
  u32 unitCount = 0;
  u16 genus;
  {
    u32 shift;
    if ((action)->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    genus = shift;
  }
  unitCount = btlTargetCountUnitsWithoutBadStatus(1 << genus & 0xffff, UNIT_BADSTATUS_DEAD);
  return (unitCount & 0xffff) <= conditionValue;
}
#pragma pop


// FUN_002c1710

u32 btlCond_MYBAD(BtlAction* action, u32 selector)
{
  return datCalcChkBadStatus(action->unit->datUnit, selector);
}

// FUN_002C1740
s32 btlCond_FRBAD(BtlAction* action, u32 conditionValue)
{
    u32 mask;

    mask = (1 << (u8)(action)->unit->genus) & 0xFFFF;
    if ((conditionValue & 0x80000) != 0) {
        return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)mask, (u32)0, (u16)0, btlCond_MYBAD);
    } else {
        return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)mask, (u32)0x80000, (u16)0, btlCond_MYBAD);
    }
}

#pragma push
/* Removing this loses FUN_002c17b0 (MATCH nd0 -> MISMATCH nd86) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C17B0
s32 btlCond_ENBAD(BtlAction *action, u32 conditionValue)
{
    u32 shift;
    u32 sideIndex;

    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    sideIndex = shift & 0xFFFF;
    if ((conditionValue & 0x80000) != 0) {
        return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (sideIndex & 0xFFFF)) & 0xFFFF), 0, 0, btlCond_MYBAD);
    } else {
        return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (sideIndex & 0xFFFF)) & 0xFFFF), UNIT_BADSTATUS_DEAD, 0, btlCond_MYBAD);
    }
}
#pragma pop

#pragma push
/* Removing this loses btlCond_ENBAD_ALL (MATCH nd0 -> MISMATCH nd153) - measured W161. */
#pragma opt_rebuildconditionals off
/* AI condition ENBAD_ALL (kind 14): true when no living opposing-side unit lacks the given bad status (every one has
 * it). */
// FUN_002C1850
s32 btlCond_ENBAD_ALL(BtlAction* action, u32 status)
{
    u32 side;
    u16 shift;
    u32 sideMask;
    BtlAction* entry;
    BtlUnit* unit;

    if (action->unit->genus == UNIT_GENUS_PC) {
        side = 1;
    } else {
        side = 0;
    }
    shift = side;
    sideMask = 1 << shift & 0xffff;
    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            continue;
        if ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) == 0)
            continue;
        unit = entry->unit;
        if ((sideMask & 1 << unit->genus) == 0)
            continue;
        if (datCalcIsDead(unit->datUnit, 0) != 0)
            continue;
        if (datCalcChkBadStatus(unit->datUnit, status) == 0)
            break;
    }
    if (entry == NULL)
        return 1;
    return 0;
}
#pragma pop

/* AI condition FRID: true when another living, active unit of the acting unit's own genus has character id `charId`. */
// FUN_002C1960
u32 btlCond_FRID(BtlAction* action, u32 charId)
{
    BtlAction* entry;
    BtlUnit* unit;

    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if (action == entry) {
            continue;
        }
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
            continue;
        }
        if ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) == 0) {
            continue;
        }
        unit = entry->unit;
        if (action->unit->genus != unit->genus) {
            continue;
        }
        if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DEAD) != 0) {
            continue;
        }
        if (unit->charId != charId) {
            continue;
        }
        return 1;
    }
    return 0;
}

#pragma push
/* Removing this loses btlCond_ENID (MATCH nd0 -> MISMATCH nd124) - measured W161. */
#pragma opt_rebuildconditionals off
/* AI condition ENID (kind 16): true when a living opposing-side unit with the given character id is present. */
// FUN_002C1A30
u32 btlCond_ENID(BtlAction* action, u32 charId)
{
    u32 selectedSide;
    u32 side;
    BtlAction* entry;
    BtlUnit* unit;

    if (action->unit->genus == UNIT_GENUS_PC) {
        selectedSide = 1;
    } else {
        selectedSide = 0;
    }
    side = selectedSide & 0xffff;
    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
            continue;
        }
        if ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) == 0) {
            continue;
        }
        unit = entry->unit;
        if (unit->genus != side) {
            continue;
        }
        if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DEAD) != 0) {
            continue;
        }
        if (unit->charId != charId) {
            continue;
        }
        return 1;
    }
    return 0;
}
#pragma pop

/* AI condition FRHOJO: true when another living, active unit of the acting unit's own genus carries the support
 * status `status` (FUN_00301ca0). */
// FUN_002C1B10
u32 btlCond_FRHOJO(BtlAction* action, u32 status)
{
    BtlAction* entry;
    BtlUnit* unit;

    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if (action == entry) {
            continue;
        }
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
            continue;
        }
        if ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) == 0) {
            continue;
        }
        unit = entry->unit;
        if (action->unit->genus != unit->genus) {
            continue;
        }
        if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DEAD) != 0) {
            continue;
        }
        if (datCalcHasBuffStates(unit->datUnit, status) == 0) {
            continue;
        }
        return 1;
    }
    return 0;
}

#pragma push
/* Removing this loses btlCond_ENHOJO (MATCH nd0 -> MISMATCH nd135) - measured W161. */
#pragma opt_rebuildconditionals off
/* AI condition ENHOJO (kind 18): true when a living opposing-side unit has the given buff / debuff (hojo) flags
 * (datCalcHasBuffStates). */
// FUN_002C1BF0
u32 btlCond_ENHOJO(BtlAction* action, u32 status)
{
    u32 selectedSide;
    u32 side;
    BtlAction* entry;
    BtlUnit* unit;

    if (action->unit->genus == UNIT_GENUS_PC) {
        selectedSide = 1;
    } else {
        selectedSide = 0;
    }
    side = selectedSide & 0xffff;
    for (entry = gBtl->actionList.tail; entry != NULL; entry = entry->prev) {
        if ((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0) {
            continue;
        }
        if ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) == 0) {
            continue;
        }
        unit = entry->unit;
        if (unit->genus != side) {
            continue;
        }
        if (datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_DEAD) != 0) {
            continue;
        }
        if (datCalcHasBuffStates(unit->datUnit, status) == 0) {
            continue;
        }
        return 1;
    }
    return 0;
}
#pragma pop

// FUN_002C1CE0
u32 btlCond_ESCAPE(BtlAction* action, s32 unused)
{
    if (datCalcChkBadStatus(action->unit->datUnit,
                            (UNIT_BADSTATUS_CHARM | UNIT_BADSTATUS_RAGE | UNIT_BADSTATUS_FREEZE |
                             UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_OVERHEAT | UNIT_BADSTATUS_DEAD)) != 0) {
        return 0;
    }
    if ((action->flags & BTLACTION_FLAG_ESCAPE_CANCELLED) != 0) {
        return 0;
    }
    return (gEncountTbl[gBtl->startInfo.enmUnits->encountId].flags & BTLENCOUNT_FLAG_ENEMY_MAY_ESCAPE) != 0;
}

// FUN_002c1d80

u32 btlCond_SUMMON(void)

{
  return 0;
}

// FUN_002C1D90
s32 btlCond_SENSEI(BtlAction* action)
{
    u8 genus;

    if ((s32)(action)->turnCount > 0)
        return 0;
    genus = (u8)(action)->unit->genus;
    switch (genus) {
    case UNIT_GENUS_PC:
        return ((BtlBattleState *)gBtl)->openingSide == 1;
    case UNIT_GENUS_EC:
        return ((BtlBattleState *)gBtl)->openingSide == 2;
    default:
        return 0;
    }
}

// FUN_002c1e10

u32 btlCond_MYHANSYA(BtlAction* action, u32 slot)
{
  u32 flags;

  flags = datCalcGetUnitAffinity(action->unit->datUnit,slot);
  return (flags & AFFINITY_REPEL) != 0;
}

// FUN_002c1e50

u32 btlCond_MYKYUSYU(BtlAction* action, u32 slot)
{
  u32 flags;

  flags = datCalcGetUnitAffinity(action->unit->datUnit,slot);
  return (flags & AFFINITY_ABSORB) != 0;
}

// FUN_002c1e90

u32 btlCond_MYMUKOU(BtlAction* action, u32 slot)
{
  u32 flags;

  flags = datCalcGetUnitAffinity(action->unit->datUnit,slot);
  return (flags & AFFINITY_NULL) != 0;
}

// FUN_002c1ed0

u32 btlCond_MYWEAK(BtlAction* action, u32 slot)
{
  u32 flags;

  flags = datCalcGetUnitAffinity(action->unit->datUnit,slot);
  return (flags & AFFINITY_WEAK) != 0;
}

// FUN_002C1F10
s32 btlCond_FRHANSYA(BtlAction* action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)((1 << ((u8)(action)->unit->genus)) & 0xFFFF), (u32)0x80000, (u16)0, btlCond_MYHANSYA);
}

#pragma push
/* Removing this loses btlCond_ENHANSYA (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C1F60
s32 btlCond_ENHANSYA(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCond_MYHANSYA);
}
#pragma pop

// FUN_002C1FC0
s32 btlCond_FRKYUSYU(BtlAction* action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)((1 << ((u8)(action)->unit->genus)) & 0xFFFF), (u32)0x80000, (u16)0, btlCond_MYKYUSYU);
}

#pragma push
/* Removing this loses btlCond_ENKYUSYU (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2010
s32 btlCond_ENKYUSYU(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCond_MYKYUSYU);
}
#pragma pop

// FUN_002C2070
s32 btlCond_FRMUKOU(BtlAction* action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)((1 << ((u8)(action)->unit->genus)) & 0xFFFF), (u32)0x80000, (u16)0, btlCond_MYMUKOU);
}

#pragma push
/* Removing this loses btlCond_ENMUKOU (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C20C0
s32 btlCond_ENMUKOU(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCond_MYMUKOU);
}
#pragma pop

// FUN_002C2120
s32 btlCond_FRWEAK(BtlAction* action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)((1 << ((u8)(action)->unit->genus)) & 0xFFFF), (u32)0x80000, (u16)0, btlCond_MYWEAK);
}

#pragma push
/* Removing this loses btlCond_ENWEAK (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2170
s32 btlCond_ENWEAK(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCond_MYWEAK);
}
#pragma pop

// FUN_002c21d0
u32 btlCond_MYUSEATTR(BtlAction* action, u32 targetId)
{
  s16 id;

  id = datCalcGetSkillAttribute(action->unit->datUnit, action->target.oldSpecificId);
  return id == targetId;
}

// FUN_002C2220
s32 btlCond_FRUSEATTR(BtlAction* action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)((1 << ((u8)(action)->unit->genus)) & 0xFFFF), (u32)0x80000, (u16)0, btlCond_MYUSEATTR);
}

#pragma push
/* Removing this loses btlCond_ENUSEATTR (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2270
s32 btlCond_ENUSEATTR(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCond_MYUSEATTR);
}
#pragma pop

// FUN_002C22D0
u32 btlCond_MYUSESKIL(BtlAction* action, u32 skillId)
{
    u32 result;

    switch (action->target.oldCommandId) {
    default:
        result = 0;
        break;
    case 1:
    case 2:
        result = action->target.oldSpecificId == skillId;
        break;
    }
    return result;
}

// FUN_002C2310
s32 btlCond_FRUSESKIL(BtlAction* action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)((1 << ((u8)(action)->unit->genus)) & 0xFFFF), (u32)0x80000, (u16)0, btlCond_MYUSESKIL);
}

#pragma push
/* Removing this loses btlCond_ENUSESKIL (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2360
s32 btlCond_ENUSESKIL(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCond_MYUSESKIL);
}
#pragma pop

// FUN_002C23C0
u32 btlCond_MYGROUP(BtlAction* action, u32 selector)
{
    u16 result;

    result = btlTargetSelectionCollectForSkill(action, NULL, action->target.oldSpecificId, 0);
    switch (result) {
    case 1:
    case 2:
        return 1;
    default:
        return 0;
    }
}

// FUN_002C2420
s32 btlCond_FRGROUP(BtlAction* action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, (u32)conditionValue, (u32)((1 << ((u8)(action)->unit->genus)) & 0xFFFF), (u32)0x80000, (u16)0, btlCond_MYGROUP);
}

#pragma push
/* Removing this loses btlCond_ENGROUP (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2470
s32 btlCond_ENGROUP(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD, 0, btlCond_MYGROUP);
}
#pragma pop

// FUN_002C24D0
s32 btlCond_TURN(BtlAction* action, u32 conditionValue)
{
    return conditionValue >= (action)->turnCount;
}

// FUN_002C24F0
s32 btlCond_TURN_O(BtlAction* action, u32 conditionValue)
{
    return conditionValue <= (action)->turnCount;
}

// FUN_002C2510
u32 btlCond_MYHREC(BtlAction* action, u32 unused)
{
    BtlUnit* unit;
    s32 count;
    u16* skills;
    u16 index;

    unit = action->unit;
    count = (u16)datCalcGetUnitSkillSlotCount(unit->datUnit);
    skills = datCalcGetUnitSkills(unit->datUnit);
    index = 0;
    count = (u16)count;
    while (index < count) {
        u16 skillId = skills[index];
        if (skillId != 0 && skillId < SKILL_ACTIVE_COUNT && datCalcIsDiaOrMediaSkill(skillId) != 0)
            return 1;
        index++;
    }
    return 0;
}

// FUN_002C25D0
u32 btlCond_MORE(BtlAction* action)
{
    return (action)->oneMoreCount > 0;
}

// FUN_002C25E0
s32 btlCond_FRHANSYA_ST(BtlAction *action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (action->unit->genus)) & 0xFFFF), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, 0, btlCond_MYHANSYA);
}

#pragma push
/* Removing this loses btlCond_ENHANSYA_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2630
s32 btlCond_ENHANSYA_ST(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, 0, btlCond_MYHANSYA);
}
#pragma pop

// FUN_002C2690
s32 btlCond_FRKYUSYU_ST(BtlAction *action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (action->unit->genus)) & 0xFFFF), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, 0, btlCond_MYKYUSYU);
}

#pragma push
/* Removing this loses btlCond_ENKYUSYU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C26E0
s32 btlCond_ENKYUSYU_ST(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, 0, btlCond_MYKYUSYU);
}
#pragma pop

// FUN_002C2740
s32 btlCond_FRMUKOU_ST(BtlAction *action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (action->unit->genus)) & 0xFFFF), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, 0, btlCond_MYMUKOU);
}

#pragma push
/* Removing this loses btlCond_ENMUKOU_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2790
s32 btlCond_ENMUKOU_ST(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, 0, btlCond_MYMUKOU);
}
#pragma pop

// FUN_002C27F0
s32 btlCond_FRWEAK_ST(BtlAction *action, u32 conditionValue) {
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (action->unit->genus)) & 0xFFFF), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, 0, btlCond_MYWEAK);
}

#pragma push
/* Removing this loses btlCond_ENWEAK_ST (MATCH nd0 -> MISMATCH nd44) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_002C2840
s32 btlCond_ENWEAK_ST(BtlAction *action, u32 conditionValue) {
    u32 shift;
    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    return (int)btlAICommandAnySideUnitMatches(action, conditionValue, (u32)((1 << (shift & 0xffff)) & 0xffff), UNIT_BADSTATUS_DEAD | UNIT_BADSTATUS_DOWN, 0, btlCond_MYWEAK);
}
#pragma pop

// FUN_002C28A0
u32 btlCond_MYID(BtlAction* action, u32 conditionValue)
{
    return action->unit->charId == conditionValue;
}

// FUN_002C28C0
s32 btlCond_FRALLHP(BtlAction* action, s32 percent)
{
    u32 sideMask;
    BtlAction* entry;
    u32 currentTotal;
    u32 maximumTotal;
    BtlUnit* data;

    sideMask = 1 << action->unit->genus & 0xffff;
    currentTotal = 0;
    maximumTotal = 0;
    entry = gBtl->actionList.tail;
    while (entry != NULL) {
        if (((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0)) {
            data = entry->unit;
            if ((sideMask & (1 << data->genus)) != 0 && datCalcIsDead(data->datUnit, 0) == 0) {
                currentTotal += datCalcGetHp(data->datUnit) & 0xffff;
                maximumTotal += datCalcGetMaxHp(data->datUnit) & 0xffff;
            }
        }
        entry = entry->prev;
    }
    return currentTotal * 100 <= maximumTotal * percent;
}

#pragma push
/* Removing this loses btlCond_ENALLHP (MATCH nd0 -> MISMATCH nd175) - measured W161. */
#pragma opt_rebuildconditionals off
/* AI condition ENALLHP: sums the HP and maximum HP of the living units of the opposing side that are active in the
 * action list and tests the total against `percent`. */
// FUN_002C29E0
s32 btlCond_ENALLHP(BtlAction *action, s32 percent)
{
    u32 shift;
    u32 sideMask;
    BtlAction *entry;
    u32 currentTotal;
    u32 maximumTotal;
    BtlUnit *data;

    if (action->unit->genus == UNIT_GENUS_PC) {
        shift = 1;
    } else {
        shift = 0;
    }
    sideMask = 1 << (shift & 0xffff) & 0xffff;
    currentTotal = 0;
    maximumTotal = 0;
    entry = gBtl->actionList.tail;
    while (entry != NULL) {
        if (((entry->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0) && ((entry->activeFlags & BTLACTION_ACTIVE_IN_BATTLE) != 0)) {
            data = entry->unit;
            if ((sideMask & (1 << data->genus)) != 0 && datCalcIsDead(data->datUnit, 0) == 0) {
                currentTotal += datCalcGetHp(data->datUnit) & 0xffff;
                maximumTotal += datCalcGetMaxHp(data->datUnit) & 0xffff;
            }
        }
        entry = entry->prev;
    }
    return currentTotal * 100 <= maximumTotal * percent;
}
#pragma pop

#pragma push
/* Removing this loses FUN_002c2be0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENWEAK_ST_PAI (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses FUN_002c2ca0 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

/* W416 triage: retail offsets 0xF4/0xF8 and ours have the same 0x18 extension pair; layout-only, no width edit retained. */
/* W322 probe: btlAICommandNomalCheck with opt_loop_invariants on improved normalized_diff 178 -> 158 (object 540/544). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

#pragma push
/* Removing this loses FUN_002c3150 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENNOMAL_ST (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses FUN_002c3210 (MATCH nd0 -> MISMATCH nd43) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlCond_ENOVERLV (MATCH nd0 -> MISMATCH nd148) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

/* W322 probe: btlAICommandPickAi with opt_loop_invariants on improved normalized_diff 817 -> 808 (object 1056/1136). */
#pragma opt_loop_invariants on
/* W357 measured btlAICommandPickAi: opt_dead_assignments off stacked with existing opt_loop_invariants on, nd808/1056B -> nd773/1056B; window 1136B. */
#pragma opt_dead_assignments off
#pragma opt_dead_assignments on
#pragma opt_loop_invariants off

/* W322 probe: btlAICommandPickSkillClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 48 (object 484/496). */
/* BtlCore2 W419 negative: swapping the bestSkill/bestScore declarations worsened btlAICommandPickSkillClosestToKill nd39->42 (484/496B); retain baseline. */
#pragma opt_loop_invariants on
/* Residual: 122 instructions as in retail, but the mode/skill-kind test is laid out differently (retail tests `mode`
 * first and keeps the kind in $a1; the u8 kind is re-masked before each compare here) and the saved registers of
 * bestSkill/bestScore are swapped. Declaration order, a ternary kind, u32/int kind and an element pointer were
 * probed; none changes the test order. Needs the construct that makes the compiler test `mode != 0` ahead of the
 * widened kind. */
#pragma opt_loop_invariants off

/* W322 probe: btlAICommandPickItemClosestToKill with opt_loop_invariants on improved normalized_diff 206 -> 56 (object 492/496). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* W322 probe: btlAICommandPickSkillClosestToFullHeal with opt_loop_invariants on improved normalized_diff 239 -> 19 (object 460/464). */
#pragma opt_loop_invariants on
/* W357 measured btlAICommandPickSkillClosestToFullHeal: opt_propagation off stacked with existing opt_loop_invariants on, nd19/460B -> nd10/460B; window 464B. */
#pragma opt_propagation off
#pragma opt_propagation on
#pragma opt_loop_invariants off

/* W322 probe: btlAICommandPickItemClosestToFullHeal with opt_common_subs off improved normalized_diff 288 -> 210 (object 472/480). */
#pragma opt_common_subs off
#pragma opt_common_subs on

/* W322 probe: btlAICommandPickAttackSkill with opt_loop_invariants on improved normalized_diff 534 -> 533 (object 840/848). */
#pragma opt_loop_invariants on
#pragma opt_loop_invariants off

/* W357 measured btlAICommandPickRecoveryItem: opt_propagation off nd1090/1460B -> nd1035/1472B; window 1520B. */
#pragma opt_propagation off
#pragma opt_propagation reset
/* W357 measured btlAICommandPickSkillOfElement: opt_dead_assignments off nd574/828B -> nd547/828B; window 832B. */
#pragma opt_dead_assignments off
#pragma opt_dead_assignments reset

/* W322 probe: btlAICommandPickItemOfElement with opt_common_subs off improved normalized_diff 457 -> 456 (object 664/720). */
#pragma opt_common_subs off
/* W415: corrected the param_3 comparison to emit the required helper; call census now matches retail (nd 456 -> 454, object 720/720). */
#pragma opt_common_subs reset

/* W322 rerun probe: btlAICommandPickTargetByInjury with opt_loop_invariants on improved normalized_diff 191 -> 125 (object 1068/1072). */
#pragma opt_loop_invariants on
/* W357 measured btlAICommandPickTargetByInjury: opt_lifetimes on stacked with existing opt_loop_invariants on, nd125/1068B -> nd118/1068B; window 1072B. */
#pragma opt_lifetimes on
#pragma opt_lifetimes reset
#pragma opt_loop_invariants off

/* Evaluate two rows of three conditions and return the first eligible action selector. */
#pragma opt_loop_invariants off

/* Choose a positive-weight command from the selected five-entry AI table; the random helper takes
 * the summed weights, not the record pointer.
 * Residual (nd 40): retail keeps record + group * 0x28 as the loop base and folds the 0x2c table
 * offset into the lbu displacement; the typed commands[group] pointer hoists +0x2c instead. */
#pragma push
/* Removing this loses FUN_002ca480 (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyMp (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyLvO (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses FUN_002ca7b0 (MATCH nd0 -> MISMATCH nd202) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyHojo (MATCH nd0 -> MISMATCH nd113) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyHansya (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyKyusyu (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyMukou (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyWeak (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyUseAttr (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyUseSkil (MATCH nd0 -> MISMATCH nd158) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses FUN_002cb030 (MATCH nd0 -> MISMATCH nd89) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandOppSideIdQueryMyHrec (MATCH nd0 -> MISMATCH nd89) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses FUN_002cdad0 (MATCH nd0 -> MISMATCH nd74) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses FUN_002cde60 (MATCH nd0 -> MISMATCH nd42) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop

#pragma push
/* Removing this loses btlAICommandScriptFindHighestLevelOppUnitId (MATCH nd0 -> MISMATCH nd263) - measured W161. */
#pragma opt_rebuildconditionals off
#pragma pop
#pragma opt_loop_invariants on
