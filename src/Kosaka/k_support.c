#include "Kosaka/k_footstep.h"
#include "Kosaka/k_data.h"
#include "include_asm.h"
#include "Kosaka/Field/k_encount.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/g_data.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Kosaka/Field/k_field.h"
#include "Main/Game/game_support.h"
#include "Kosaka/Field/k_dungeon.h"
#include "h_cdvd.h"
#include "h_fade.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/k_battle.h"
#include "Kernel/Kwln/kwln.h"
#include "rw/rwcore.h"
#include "rw/rwplcore.h"
#include "Kosaka/k_support.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "rw/rprandom.h"
#include "rw/rwTextureInternal.h"
#include "temporary.h"
#include "h_permixefc.h"
#include "h_pad.h"
#include "datCalendar.h"
#include "Kosaka/Field/k_majorIds.h"
#include "g_flags.h"
#include "Kosaka/Field/k_minorIds.h"
#include "hsndIds.h"
#include "Yajima/y_misc_internal.h"
#include "Graphics/Model/mdlEffectIds.h"
#include "pcId.h"

/* FldEffectDrawWork.kind. */
enum FldIconKind {
    FLD_ICON_ICON04_PULSE = 2,
    FLD_ICON_ICON05_FADE = 3,
    FLD_ICON_ICON06_PULSE = 4,
    FLD_ICON_ICON07_FADE = 5,
};

/* Variant argument of K_Footstep_Play outside the hero branch, not a stream ID. */
enum FldFootstepVariant {
    FLD_FOOTSTEP_VARIANT_NON_HERO = 5,
};

enum FldSpecialFloor {
    FLD_SPECIAL_FLOOR_THEBEL_2F = 400,
    FLD_SPECIAL_FLOOR_ARQA_UNKNOWN_DIRECT = 401, // Provisional name: No distinguishable Arqa floor label.
    FLD_SPECIAL_FLOOR_ARQA_UNKNOWN_ROW72 = 402, // Provisional name: Row 72 repeats Arqa ???F.
    FLD_SPECIAL_FLOOR_ARQA_UNKNOWN_ROW73 = 403, // Provisional name: Row 73 repeats Arqa ???F.
};

typedef struct
{
    u32 state;
    u32 mode;

    s32 timer;
    KwlnTask* eplTask;
} FldEffectWork;
typedef struct
{
    u32 state;
    u32 mode;
    u32 kind;
    f32 screenX;
    f32 screenY;
    f32 depth;
    RwIm2DVertex frame[4];  /* 0x20 */
    RwIm2DVertex icon[4];   /* 0x120 */
    u32 anim;               /* 0x220 */
    Model* model;           /* 0x224 */
} FldEffectDrawWork;
typedef struct
{
    u32 state;
    u8 pad04[0xc];
    RwMatrix matrix;    /* 0x10: the frame's matrix when the task started */
    RwCamera* camera;   /* 0x50 */
    u8 padding[0xc];
} FldEffectResourceWork;
extern const char gFldAreaNames[][0x1A];
#include "Kosaka/Field/k_encount.h"
#include "Main/Battle/Data/datUnit.h"
#include "Main/Battle/Data/datPersona.h"
#include "Kosaka/k_assert.h"
#include "Script/scrScriptProcess.h"
#include "libm.h"
extern s32 K_FldFrame_StartEplSlot(KwlnTask* eplTask, void* data);
extern void K_FldFrame_SetEplSlotStatus(KwlnTask* task, s32 index, u16 value);
extern RwMatrix* func_004c2fb0(RwMatrix* matrixOut, RwMatrix* matrixIn);
extern u16 datUnitUpdatePcFatigue(DatUnitGenusBase* genusBase);




extern s32 K_Support_GetWalkAnimId(s32 charId);
extern void sdkSndStartStream(s32 bank, s16 cueSlot, s32 setNumber, s16 sequenceNumber);
static const RwV3d sKFootstepDir = { 0.0f, 1.0f, 0.0f }; // 00683bb8
void K_Support_ProjectFieldIcon(KwlnTask* task, const RwV3d* worldPos);
static u32 sFootstepCounters[RESRC_ID_MASK + 1]; // 00875a50: per resource id, the footstep sound variant counter
extern u16* gFldAreaNameIndexTables[];
extern const char gFldTartarusFloorNames[][0x1A];
extern const char gFldAbyssFloorNames[][0x1A];
static RwTexture* sFieldIconTextures[9]; // 00875a60: field/icon/i_f_icon01..07, 01a, 01b
extern f32 cosf(f32 value);


// Retail has no out-of-line copy of this sequence: sFootstepCounters is read only by K_Footstep_Update (001DA020), which carries it
// inline 35 times (one per footstep leaf; asm/code1.s has exactly 35 %hi(sFootstepCounters) there and none in any other function).
// `static inline` is therefore what the bytes show. Measured in 001DA020 with the 35 leaves as calls: this `static inline` form
// is 0 edits, the same body as a plain `static` function is 958 edits (a real call per leaf), and the earlier W419/W422
// spelling (`u16 index`, `*counter += 1`, `material * 4`) was 7405-7661 edits.
static inline void K_Footstep_Play(u16 resTypeId, s32 material, s32 variant)
{
    s32 index = RESRC_GET_ID(resTypeId);
    u32* counter = &sFootstepCounters[index];
    s32 count;

    sdkSndStartStream(HSND_BANK_COMMON_SE, index + 1, variant, (material << 2) + *counter);
    count = *counter + 1;
    *counter = count;
    if (count >= 4) {
        *counter = 0;
    }
}





// Recovered the scene-hit material fallback path and signed 16-bit sound-call arguments.
// Recovered the model-id 4 fallback and the model-id 6 legacy selector paths.
// The remaining case dispatch/code layout still differs from retail.
void* K_Support_UpdateSupporterProcTask(KwlnTask* task);

/* The first free script-task slot of the periodic encounter task (inlined at eight points of K_Support_UpdateSupporterProcTask). */
static inline s32 PeriodicFindFreeSlot(PeriodicWork* work)
{
    s32 i;

    for (i = 0; i < 16; i++)
    {
        if (work->scriptTask[i] == NULL)
        {
            break;
        }
    }
    K_ASSERT(i < 16, 0x72);
    return i;
}

/* 1 when the reaper task is in the given state. Retail has the comparison as a value (`xori; sltiu` at 0x001d995c
 * and 0x001d9b84) before it branches on it. */
static inline s32 PeriodicReaperIs(s32 state)
{
    return (K_FldUnit_GetReaperCountdownStage(K_Field_Get()->reaperTask) == state) ? 1 : 0;
}

/* Lists the active party members that are down: the scan of the K_Encount_ListPartyBelow30PercentHp family that has no out-of-line copy.
 * It is a helper with locals of its own: retail colours its counter before the slot search that precedes it, which
 * a local of K_Support_UpdateSupporterProcTask cannot be (those are numbered ahead of every expanded helper's). */
static inline s32 PeriodicListDown(EncounterRecord* record)
{
    s32 i;
    s32 found;

    found = 0;
    memset(record, 0, sizeof(EncounterRecord));
    for (i = 1; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i) && datUnitIsGenusDefeated(gFldUnitsPc[i].genusBase) == 1)
        {
            record->ids[record->count] = gFldUnitsPc[i].charId;
            record->count++;
            found = 1;
        }
    }
    return found;
}

#pragma push
#pragma opt_loop_invariants on /* measured: K_Support_UpdateSupporterProcTask 0 edits with opt_loop_invariants on, 54 without (the down scan forms the unit address first and keeps it in $s0) */
// FUN_001d9860
/* State 1 scans when gFrameCount - timestamp > 900, not at equality (retail sltiu 0x385). State 0, every
 * K_Support_SetPeriodicDisabled call (disable or enable), the return from state 3 and each scan reset the
 * timestamp. Reaper stage 2 has a once-only gate (initialGate) ahead of the timer. One scan can start
 * several gFldFukaScript tasks; each uses the first free slot and passes its record as user data. State 3
 * waits for the scripts to end. */
void* K_Support_UpdateSupporterProcTask(KwlnTask* task)
{
    PeriodicWork* work;
    s32 slot;
    s32 i;

    work = (PeriodicWork*)task->workData;
    if (work->disabled == 1)
    {
        return NULL;
    }
    switch (work->state)
    {
    case 0:
        work->timestamp = gFrameCount;
        work->state++;
        /* fall through */
    case 1:
        if (work->initialGate == 0)
        {
            slot = PeriodicFindFreeSlot(work);
            if (PeriodicReaperIs(2))
            {
                work->scriptTask[slot] = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, gFldFukaScript, FLDSUPPORT_PROC_DEATH_COMING);
                scrSetUserData(work->scriptTask[slot], &work->records[slot]);
                work->initialGate = 1;
                work->state = 3;
            }
        }
        if (gFrameCount - work->timestamp > 900)
        {
            slot = PeriodicFindFreeSlot(work);
            if (PeriodicListDown(&work->records[slot]))
            {
                work->scriptTask[slot] = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, gFldFukaScript, FLDSUPPORT_PROC_DEAD);
                scrSetUserData(work->scriptTask[slot], &work->records[slot]);
                work->state = 3;
            }
            slot = PeriodicFindFreeSlot(work);
            if (PeriodicReaperIs(1))
            {
                work->scriptTask[slot] = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, gFldFukaScript, FLDSUPPORT_PROC_DEATH_SIGN);
                scrSetUserData(work->scriptTask[slot], &work->records[slot]);
                work->state = 3;
            }
            /* A check that compiles to nothing: only its slot search (with the assert) is left at 0x001d9bd8. */
            slot = PeriodicFindFreeSlot(work);
            slot = PeriodicFindFreeSlot(work);
            if (K_Encount_ListPartyBelow30PercentHp(&work->records[slot]) != 0)
            {
                work->scriptTask[slot] = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, gFldFukaScript, FLDSUPPORT_PROC_HP_UNDER_30);
                scrSetUserData(work->scriptTask[slot], &work->records[slot]);
                work->state = 3;
            }
            slot = PeriodicFindFreeSlot(work);
            if (K_Encount_ListPoisonedPartyAbove30PercentHp(&work->records[slot]) != 0)
            {
                work->scriptTask[slot] = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, gFldFukaScript, FLDSUPPORT_PROC_BADSTATE);
                scrSetUserData(work->scriptTask[slot], &work->records[slot]);
                work->state = 3;
            }
            slot = PeriodicFindFreeSlot(work);
            if (K_Encount_ListPartyBetween30And60PercentHp(&work->records[slot]) != 0)
            {
                work->scriptTask[slot] = scrCreateTaskFromHeader(KWLN_PRIO_GAME_ROOT_BASE, gFldFukaScript, FLDSUPPORT_PROC_HP_UNDER_60);
                scrSetUserData(work->scriptTask[slot], &work->records[slot]);
                work->state = 3;
            }
            work->timestamp = gFrameCount;
        }
        break;
    case 3:
        for (i = 0; i < 16; i++)
        {
            if (kwlnTaskExists(work->scriptTask[i]) == 1)
            {
                return NULL;
            }
            work->scriptTask[i] = NULL;
        }
        work->timestamp = gFrameCount;
        work->state = 1;
        break;
    case 4:
        return KWLNTASK_STOP;
    }
    return NULL;
}
#pragma pop






// FUN_001d9ee0
void K_Support_DestroySupporterProcTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001d9f10
KwlnTask* K_Support_CreateSupporterProcTask(KwlnTask* parent)
{
    PeriodicWork* work;
    if (K_Scene_IsDarkHourField() == 0)
    {
        return NULL;
    }
    if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
    {
        return NULL;
    }
    work = (PeriodicWork*)RwCalloc(1, sizeof(PeriodicWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    return kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "supporter proc",
                                          K_Support_UpdateSupporterProcTask, K_Support_DestroySupporterProcTask, work);
}
// Provisional name: 'Supporter' / 'Ready': PeriodicWork.state > 0 = the task has run its first update; true when the task is NULL
// FUN_001d9fd0
u32 K_Support_IsSupporterReady(KwlnTask* supporterTask)
{
    if (supporterTask == NULL)
    {
        return true;
    }
    return (s32)((PeriodicWork*)supporterTask->workData)->state > 0;
}

// FUN_001da000
void K_Support_SetPeriodicDisabled(KwlnTask* task, u32 disabled)
{
    PeriodicWork* work;

    if (task == NULL)
    {
        return;
    }
    work = (PeriodicWork*)task->workData;
    work->disabled = disabled;
    work->timestamp = gFrameCount;
}

/* Plays the footstep sound of a field model: finds the floor material under it (the field's per-area material table, overridden by the floor hit
 * triangle of resource list 0x15 the model stands in) and, by character id, model type / id and scenario mode, calls K_Footstep_Play when the
 * walk or run animation is within the frame window of a foot touching the ground (the windows differ per character and animation). */
// FUN_001da020
void K_Footstep_Update(Model* mdl, u16 charId, u16 resTypeId)
{
    f32 frame;
    u16 type;
    u16 id;
    u16 animId;
    u32 major;
    u32 minor;
    s32 material;
    RwMatrix* matrix;
    const RwV3d* position;
    const RwV3d* tri[3];
    RwV3d dir;
    ResrcFldHit* resource;
    const u8* table;

    type = mdl->type;
    id = mdl->id;
    animId = mdlAnimGetId(mdl, 0);
    frame = mdlAnimGetCurrentFrame(mdl, 0);
    if (gMtScene->fldMajorId < FLD_MAJOR_BATTLE_FIELD_BASE) {
        position = &mdlGetMatrix(mdl)->pos;
        resource = (ResrcFldHit*)MT_Scene_GetResListHead(RESRC_TYPE_21);
        major = gMtScene->fldMajorId;
        minor = gMtScene->fldMinorId;
        if (major >= 0x14 && major < 0x1d && minor >= 0x32) {
            minor -= 0x31;
        }
        table = sFieldFloorMaterialByArea[major];
        if (table == NULL) {
            material = 0;
        } else {
            material = table[minor];
            while (resource != NULL) {
                dir = sKFootstepDir;
                tri[0] = &resource->vertices[0];
                tri[1] = &resource->vertices[1];
                tri[2] = &resource->vertices[2];
                if (K_FldFrame_IsPointInTriangle(position, tri, &dir) == 1 && position->y < 100.0f + tri[0]->y &&
                    position->y > tri[0]->y - 100.0f) {
                    material = resource->materialId;
                    break;
                }
                tri[0] = &resource->vertices[1];
                tri[1] = &resource->vertices[2];
                tri[2] = &resource->vertices[3];
                if (K_FldFrame_IsPointInTriangle(position, tri, &dir) == 1 && position->y < 100.0f + tri[0]->y &&
                    position->y > tri[0]->y - 100.0f) {
                    material = resource->materialId;
                    break;
                }
                resource = (ResrcFldHit*)resource->base.next;
            }
        }
        switch (charId) {
        case 1:
            if (datGetScenarioMode() == 0) {
                if (type == MODEL_TYPE_FLDCHAR) {
                    switch (id & 0xFF) {
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                    case 5:
                    case 7:
                    case 8:
                        if (animId == K_Support_GetWalkAnimId(charId)) {
                            if ((frame > 10.0f && frame < 11.0f) || (frame > 25.0f && frame < 26.0f)) {
                                K_Footstep_Play(resTypeId, material, 1);
                            }
                        } else if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                            K_Footstep_Play(resTypeId, material, 1);
                        }
                        break;
                    case 4:
                        if (animId == K_Support_GetWalkAnimId(charId)) {
                            if ((frame > 8.0f && frame < 9.0f) || (frame > 23.0f && frame < 24.0f)) {
                                K_Footstep_Play(resTypeId, material, 1);
                            }
                        } else if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                            K_Footstep_Play(resTypeId, material, 1);
                        }
                        break;
                    case 6:
                        if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 9.0f && frame < 10.0f) || (frame > 19.0f && frame < 20.0f))) {
                            K_Footstep_Play(resTypeId, material, 1);
                        }
                        break;
                    }
                } else if (type == MODEL_TYPE_BTLCHAR) {
                    if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                        K_Footstep_Play(resTypeId, material, 1);
                    }
                }
            } else {
                if (type == MODEL_TYPE_FLDCHAR) {
                    if (animId == K_Support_GetWalkAnimId(charId)) {
                        if ((frame > 12.0f && frame < 13.0f) || (frame > 24.0f && frame < 25.0f)) {
                            K_Footstep_Play(resTypeId, material, 1);
                        }
                    } else if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 5.0f && frame < 6.0f) || (frame > 13.0f && frame < 14.0f))) {
                        K_Footstep_Play(resTypeId, material, 1);
                    }
                } else if (type == MODEL_TYPE_BTLCHAR) {
                    if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 5.0f && frame < 6.0f) || (frame > 13.0f && frame < 14.0f))) {
                        K_Footstep_Play(resTypeId, material, 1);
                    }
                }
            }
            break;
        case PC_YUKARI:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case PC_AIGIS:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case PC_MITSURU:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case PC_JUNPEI:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case PC_FUUKA:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case PC_AKIHIKO:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case PC_KEN:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 6.0f && frame < 7.0f) || (frame > 14.0f && frame < 15.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 6.0f && frame < 7.0f) || (frame > 14.0f && frame < 15.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case PC_SHINJIRO_OR_METIS:
            if (datGetScenarioMode() == 0) {
                if (type == MODEL_TYPE_FLDCHAR) {
                    if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                        K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                    }
                } else if (type == MODEL_TYPE_BTLCHAR) {
                    matrix = mdlGetMatrix(mdl);
                    if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                        K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                    }
                }
            } else {
                if (type == MODEL_TYPE_FLDCHAR) {
                    if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                        K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                    }
                } else if (type == MODEL_TYPE_BTLCHAR) {
                    matrix = mdlGetMatrix(mdl);
                    if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 6.0f && frame < 7.0f) || (frame > 14.0f && frame < 15.0f))) {
                        K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                    }
                }
            }
            break;
        case PC_KOROMARU:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case 11:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case 12:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        case 13:
            if (type == MODEL_TYPE_FLDCHAR) {
                if ((animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            } else if (type == MODEL_TYPE_BTLCHAR) {
                matrix = mdlGetMatrix(mdl);
                if ((K_FldEvent_ArePosWithinDist(&matrix->pos, &mdlGetMatrix(gFldUnitsPc[0].mdl)->pos, 1600.0f) != 0) && (animId == K_Support_GetRunAnimId(charId)) && ((frame > 8.0f && frame < 9.0f) || (frame > 18.0f && frame < 19.0f))) {
                    K_Footstep_Play(resTypeId, material, FLD_FOOTSTEP_VARIANT_NON_HERO);
                }
            }
            break;
        }
    }
}

void* K_Support_UpdateTraestProcTask(KwlnTask* task);
#pragma push
#pragma opt_loop_invariants on /* measured: K_Support_UpdateTraestProcTask 0 edits with opt_loop_invariants on, 39 without (the table address and the constants 1 and ~2 are hoisted out of the party loop) */
// FUN_001dc6f0
/* Field effect task: starts effect 5 at a point 240 above the hero; from count 41 on it calls K_FldUnit_DestroyPcBadstatTasks and
 * clears flag 2 of every active party member's resource (in mode 1 it then fades out and ends); it ends at count 84. */
void* K_Support_UpdateTraestProcTask(KwlnTask* task)
{
    FldEffectWork* work;

    work = (FldEffectWork*)task->workData;
    switch (work->state)
    {
    case 0:
        if (K_FldFrame_IsEplLoaded(work->eplTask) != 0)
        {
            RwV3d pos;
            pos = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos;
            pos.y += 240.0f;
            K_FldFrame_SetEplSlotStatus(work->eplTask, K_FldFrame_StartEplSlot(work->eplTask, &pos), MDL_EFFECT_LAYER_2D);
            work->timer = 0;
            work->state++;
        }
        break;
    case 1:
        if (work->timer < 84)
        {
            if (work->timer > 40)
            {
                /* A signed counter against the array's size: retail's test is unsigned (`sltiu` at 0x001dc84c). */
                s32 i;

                K_FldUnit_DestroyPcBadstatTasks();
                for (i = 0; i < ARRAY_SIZE(gFldUnitsPc); i++)
                {
                    if (K_FldUnit_IsPcActive(i))
                    {
                        gFldUnitsPc[i].resrc->base.flags &= ~2;
                    }
                }
                if (work->mode == 1)
                {
                    H_Fade_FadeOut();
                    H_Fade_SetDuration(1);
                    H_Fade_SetType(HFADE_WHITE);
                    work->state++;
                }
            }
            work->timer++;
        }
        else
        {
            work->state++;
        }
        break;
    case 2:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_001dc8e0
void K_Support_DestroyTraestProcTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001dc910
KwlnTask* K_Support_CreateTraestProcTask(KwlnTask* parent, u32 mode)
{
    KwlnTask* task;
    FldEffectWork* work;

    work = (FldEffectWork*)RwCalloc(1, sizeof(FldEffectWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "traest proc",
                                          K_Support_UpdateTraestProcTask, K_Support_DestroyTraestProcTask, work);
    work->mode = mode;
    if (mode == 0)
    {
        work->eplTask = (KwlnTask*)K_FldFrame_CreateEplTask(task, "field/btl_effect/TRAEST.EPL", 0x53, 0);
    }
    else if (mode == 1)
    {
        work->eplTask = (KwlnTask*)K_FldFrame_CreateEplTask(task, "field/btl_effect/TRAEST.EPL", 0x32, 0);
    }
    return task;
}

// FUN_001dca10
void K_Support_LoadFieldIconTextures(void)
{
    HCdvd* cdvd;

    cdvd = H_Cdvd_Request("field/icon/ficon.bin", 1);
    H_Cdvd_ReadSync(cdvd);
    sFieldIconTextures[0] = RwTextureRead("field/icon/i_f_icon01", 0);
    sFieldIconTextures[1] = RwTextureRead("field/icon/i_f_icon02", 0);
    sFieldIconTextures[2] = RwTextureRead("field/icon/i_f_icon03", 0);
    sFieldIconTextures[3] = RwTextureRead("field/icon/i_f_icon04", 0);
    sFieldIconTextures[4] = RwTextureRead("field/icon/i_f_icon05", 0);
    sFieldIconTextures[5] = RwTextureRead("field/icon/i_f_icon06", 0);
    sFieldIconTextures[6] = RwTextureRead("field/icon/i_f_icon07", 0);
    sFieldIconTextures[7] = RwTextureRead("field/icon/i_f_icon01a", 0);
    sFieldIconTextures[8] = RwTextureRead("field/icon/i_f_icon01b", 0);
    H_Cdvd_Destroy(cdvd);
}

void* K_Support_UpdateFieldIconDrawTask(KwlnTask* task);
#pragma push
#pragma opt_loop_invariants on /* measured: K_Support_UpdateFieldIconDrawTask 0 edits with opt_loop_invariants on, 33 without (255.0f and the two halves of the alpha conversion are hoisted out of the colour loop) */
// FUN_001dcb60
/* Draws a field icon over a model: a 32x32 frame quad and, on it, the icon of the kind, which fades (kinds 0, 3, 5:
 * its alpha is the low byte of a counter going down by 10) or shrinks by 0..4 pixels a side in a cycle (kind 1 over
 * nine frames, kinds 2 and 4 over five). Mode 1 draws inside its own camera update with fog off and depth writes on.
 * The three depth values are function-scope locals declared ahead of the quad's: retail colours them $f27..$f25 and
 * the quad $f24..$f20; declared in the block they are coloured after it. */
void* K_Support_UpdateFieldIconDrawTask(KwlnTask* task)
{
    FldEffectDrawWork* work;
    f32 depth;
    f32 recipZ;
    f32 zFar;
    f32 zNear;
    f32 farPlane;
    f32 left;
    f32 top;
    f32 right;
    f32 left2;
    f32 bottom;
    u8 alpha;
    u32 inset;
    s32 i;
    RwV3d pos;
    u32 fog;

    work = (FldEffectDrawWork*)task->workData;
    depth = kwlnGetMainCamera()->nearPlane;
    recipZ = 1.0f / depth;
    if (work->state == 0)
    {
        return NULL;
    }
    if (work->model != NULL)
    {
        f32 nearPlane;

        /* The icon follows the model's attach point 2 (30 above it), or floats 120 above its origin. */
        if (mdlGetHelperPosition(work->model, 2, &pos) == 0)
        {
            pos = mdlGetMatrix(work->model)->pos;
            pos.y += 120.0f;
        }
        else
        {
            pos.y += 30.0f;
        }
        K_Support_ProjectFieldIcon(task, &pos);
        zFar = RWSRCGLOBAL(device).zBufferFar;
        zNear = RwIm2DGetNearScreenZ();
        farPlane = kwlnGetMainCamera()->farPlane;
        nearPlane = kwlnGetMainCamera()->nearPlane;
        work->depth = zFar + (nearPlane / work->depth) * ((work->depth - farPlane) * ((zNear - zFar) / (nearPlane - farPlane)));
        if (work->depth < 0.0f)
        {
            work->depth = 0.0f;
        }
        depth = work->depth;
        recipZ = 1.0f / depth;
    }
    if (work->screenX < -32.0f || work->screenY < -32.0f || !(work->screenX <= 640.0f) || !(work->screenY <= 448.0f))
    {
        return NULL;
    }
    /* A byte: retail loads the constant with `daddiu` (0x001dcd4c) and the low byte of the counter with `lbu`. */
    alpha = 0xFF;
    switch (work->kind)
    {
    case 0:
    case FLD_ICON_ICON05_FADE:
    case FLD_ICON_ICON07_FADE:
        work->anim -= 10;
        alpha = work->anim;
        left = work->screenX;
        top = work->screenY;
        right = 32.0f + work->screenX;
        left2 = work->screenX;
        bottom = 32.0f + top;
        break;
    case 1:
        if (++work->anim > 8)
        {
            work->anim = 0;
        }
        inset = work->anim >> 1;
        left2 = work->screenX + (f32)inset;
        left = left2;
        top = work->screenY + (f32)inset;
        right = (32.0f + work->screenX) - (f32)inset;
        bottom = (32.0f + work->screenY) - (f32)inset;
        break;
    case FLD_ICON_ICON04_PULSE:
    case FLD_ICON_ICON06_PULSE:
        if (++work->anim > 4)
        {
            work->anim = 0;
        }
        inset = work->anim;
        left2 = work->screenX + (f32)inset;
        left = left2;
        top = work->screenY + (f32)inset;
        right = (32.0f + work->screenX) - (f32)inset;
        bottom = (32.0f + work->screenY) - (f32)inset;
        break;
    }
    work->frame[0].u.els.scrVertex.x = work->screenX;
    work->frame[0].u.els.scrVertex.y = work->screenY;
    work->frame[0].u.els.scrVertex.z = depth;
    work->frame[1].u.els.scrVertex.x = 32.0f + work->screenX;
    work->frame[1].u.els.scrVertex.y = work->screenY;
    work->frame[1].u.els.scrVertex.z = depth;
    work->frame[2].u.els.scrVertex.x = work->screenX;
    work->frame[2].u.els.scrVertex.y = 32.0f + work->screenY;
    work->frame[2].u.els.scrVertex.z = depth;
    work->frame[3].u.els.scrVertex.x = 32.0f + work->screenX;
    work->frame[3].u.els.scrVertex.y = 32.0f + work->screenY;
    work->frame[3].u.els.scrVertex.z = depth;
    work->frame[0].u.els.recipZ = recipZ;
    work->frame[1].u.els.recipZ = recipZ;
    work->frame[2].u.els.recipZ = recipZ;
    work->frame[3].u.els.recipZ = recipZ;
    work->frame[0].u.els.u = 0.0f;
    work->frame[0].u.els.v = 0.0f;
    work->frame[1].u.els.u = 1.0f;
    work->frame[1].u.els.v = 0.0f;
    work->frame[2].u.els.u = 0.0f;
    work->frame[2].u.els.v = 1.0f;
    work->frame[3].u.els.u = 1.0f;
    work->frame[3].u.els.v = 1.0f;
    work->icon[0].u.els.scrVertex.x = left;
    work->icon[0].u.els.scrVertex.y = top;
    work->icon[0].u.els.scrVertex.z = depth;
    work->icon[1].u.els.scrVertex.x = right;
    work->icon[1].u.els.scrVertex.y = top;
    work->icon[1].u.els.scrVertex.z = depth;
    work->icon[2].u.els.scrVertex.x = left2;
    work->icon[2].u.els.scrVertex.y = bottom;
    work->icon[2].u.els.scrVertex.z = depth;
    work->icon[3].u.els.scrVertex.x = right;
    work->icon[3].u.els.scrVertex.y = bottom;
    work->icon[3].u.els.scrVertex.z = depth;
    work->icon[0].u.els.recipZ = recipZ;
    work->icon[1].u.els.recipZ = recipZ;
    work->icon[2].u.els.recipZ = recipZ;
    work->icon[3].u.els.recipZ = recipZ;
    work->icon[0].u.els.u = 0.0f;
    work->icon[0].u.els.v = 0.0f;
    work->icon[1].u.els.u = 1.0f;
    work->icon[1].u.els.v = 0.0f;
    work->icon[2].u.els.u = 0.0f;
    work->icon[2].u.els.v = 1.0f;
    work->icon[3].u.els.u = 1.0f;
    work->icon[3].u.els.v = 1.0f;
    for (i = 0; i < 4; i++)
    {
        work->frame[i].u.els.color.r = 255.0f;
        work->frame[i].u.els.color.g = 255.0f;
        work->frame[i].u.els.color.b = 255.0f;
        work->frame[i].u.els.color.a = 255.0f;
        work->icon[i].u.els.color.r = 255.0f;
        work->icon[i].u.els.color.g = 255.0f;
        work->icon[i].u.els.color.b = 255.0f;
        work->icon[i].u.els.color.a = (f32)alpha;
    }
    if (work->mode != 0)
    {
        RwCameraBeginUpdate(kwlnGetMainCamera());
        RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, FALSE);
    }
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
    if (work->mode != 0)
    {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, TRUE);
    }
    else
    {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, FALSE);
    }
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717FB);
    switch (work->kind)
    {
    case 0:
    case 1:
    case FLD_ICON_ICON04_PULSE:
    case FLD_ICON_ICON05_FADE:
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sFieldIconTextures[0]->raster);
        break;
    case FLD_ICON_ICON06_PULSE:
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sFieldIconTextures[7]->raster);
        break;
    case FLD_ICON_ICON07_FADE:
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sFieldIconTextures[8]->raster);
        break;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work->frame, 4);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sFieldIconTextures[work->kind + 1]->raster);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work->icon, 4);
    if (work->mode != 0)
    {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, fog);
        RwCameraEndUpdate(kwlnGetMainCamera());
    }
    return NULL;
}
#pragma pop

// FUN_001dd430
void K_Support_DestroyFieldIconDrawTask(KwlnTask* task)
{
    RwFree(task->workData);
}

/* W328 hand probe: valid=0 before unit pointer plus opt_loop_invariants on; off nd278/obj524, on nd273/obj516 (original order off nd295/obj524). */
// FUN_001dd460
KwlnTask* K_Support_CreateFieldIconDrawTask(KwlnTask* parent, u32 kind, u32 priority)
{
    FldEffectDrawWork* work;
    KwlnTask* task;
    work = (FldEffectDrawWork*)RwCalloc(1, sizeof(FldEffectDrawWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "field icon draw", priority,
                          K_Support_UpdateFieldIconDrawTask, K_Support_DestroyFieldIconDrawTask, work);
    work->kind = kind;
    if (priority == 0x1058)
    {
        work->mode = 1;
    }
    else
    {
        work->mode = 0;
    }
    return task;
}

// FUN_001dd530
void K_Support_ProjectFieldIcon(KwlnTask* task, const RwV3d* worldPos)
{
    FldEffectDrawWork* work;
    RwV3d viewPos;
    RwMatrix* view;
    work = (FldEffectDrawWork*)task->workData;
    view = &kwlnGetMainCamera()->viewMatrix;
    RwV3dTransformPoint(&viewPos, worldPos, view);
    work->screenX = 640.0f * (viewPos.x / viewPos.z) - 16.0f;
    work->screenY = 448.0f * (viewPos.y / viewPos.z) - 16.0f;
    work->depth = viewPos.z;
}

// FUN_001dd5e0
void K_Support_SetFieldIconVisible(KwlnTask* task, u32 visible)
{
    *(u32*)task->workData = visible;
}

// FUN_001dd5f0
void K_Support_SetFieldIconModel(KwlnTask* task, Model* model)
{
    ((FldEffectDrawWork*)task->workData)->model = model;
}


/* Tells whether the field shows the party status panel: true in the dark-hour / dungeon-like fields (K_Scene_IsDarkHourField) except the Forest,
 * when story flag 0xc27 is set, and on a fixed list of Tartarus and Answer block special floors (minor 50 to 53), field 4 minor 10 and the Abyss
 * of Time minors 1 and 3. */
// FUN_001dd600
u32 K_Support_FieldHasPartyPanel(void)
{
    s32 majorId;
    u32 result;

    result = 0;
    if (K_Scene_IsDarkHourField() == 1)
    {
        result = 1;
    }
    majorId = gMtScene->fldMajorId;
    if (majorId == FLD_MAJOR_FOREST)
    {
        result = 0;
    }
    if (datGetFlag(FLG_FORCE_FIELD_PARTY_PANEL_ELIGIBLE) == 1)
    {
        result = 1;
    }
    majorId = gMtScene->fldMajorId;
    if ((majorId == FLD_MAJOR_THEBEL && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
        (majorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
        (majorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
        (majorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_52) ||
        (majorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_53) ||
        (majorId == FLD_MAJOR_JOURNEY_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50))
    {
        result = 1;
    }
    if ((majorId == FLD_MAJOR_ANSWER_DORM && gMtScene->fldMinorId == FLD_MINOR_ANSWER_DORM_LOUNGE) ||
        (majorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01) ||
        (majorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03))
    {
        result = 1;
    }
    if ((majorId == FLD_MAJOR_ANSWER_BLOCK_1 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ANSWER_BLOCK_2 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ANSWER_BLOCK_3 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ANSWER_BLOCK_4 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ANSWER_BLOCK_5 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ANSWER_BLOCK_6 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
        (majorId == FLD_MAJOR_ANSWER_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50))
    {
        result = 1;
    }
    return result;
}
/* Sets a party member's entry of the field status panel. The id is a u16 here although h_permixefcSetPartyPanelMode takes an int:
 * retail narrows the one caller that passes a wider variable (`andi $a1,$s0,0xFFFF` at 0x001ddae0). */
static inline void SupportSetPcPanel(u16 charId, s32 mode)
{
    h_permixefcSetPartyPanelMode(K_Field_Get()->partyPanelTask, charId, mode);
}

#pragma push
#pragma opt_loop_invariants on /* measured: K_Support_RefreshPartyPanel 0 edits with opt_loop_invariants on, 60 without (the element address is formed first and the member offset added to it) */
// FUN_001DD8E0
/* Refreshes the party entries of the field status panel: mode 2 for a member datUnitIsGenusDefeated reports, mode 3 when the
 * recorded level rose (the hero by own level, the others by persona level, which also starts procedure 8 of their
 * script), else mode 0. */
void K_Support_RefreshPartyPanel(void)
{
    u8 personaLevel;
    u8 newLevel;
    s32 id;
    s32 i;

    if (K_Field_Get()->partyPanelTask != NULL)
    {
        for (i = 0; i < FLDUNIT_PC_MAX; i++)
        {
            if (K_FldUnit_IsPcActive(i))
            {
                if (datUnitIsGenusDefeated(gFldUnitsPc[i].genusBase) == 1)
                {
                    SupportSetPcPanel(gFldUnitsPc[i].charId, PARTY_PANEL_KNOCKED_OUT);
                }
                else
                {
                    personaLevel = datPersonaGetLevelByPcId(gFldUnitsPc[i].charId);
                    newLevel = datGetLevel(gFldUnitsPc[i].charId);
                    id = gFldUnitsPc[i].charId;
                    if (id == 1)
                    {
                        gFldUnitsPc[i].aiLevel = personaLevel;
                        if (gFldUnitsPc[i].lastLevel < (u32)newLevel)
                        {
                            gFldUnitsPc[i].lastLevel = newLevel;
                            SupportSetPcPanel(gFldUnitsPc[i].charId, PARTY_PANEL_LEVEL_UP);
                        }
                        else
                        {
                            SupportSetPcPanel(gFldUnitsPc[i].charId, PARTY_PANEL_NORMAL);
                        }
                    }
                    else
                    {
                        if (gFldUnitsPc[i].aiLevel < (u32)personaLevel)
                        {
                            gFldUnitsPc[i].aiLevel = personaLevel;
                            SupportSetPcPanel(gFldUnitsPc[i].charId, PARTY_PANEL_LEVEL_UP);
                            scrCreateTaskFromScriptMemory(KWLN_PRIO_GAME_ROOT_BASE, gFldUnitsPc[i].scrMemory, gFldUnitsPc[i].scrSize, Y_REPORT_PROC_LV_UP);
                        }
                        else
                        {
                            SupportSetPcPanel(id, PARTY_PANEL_NORMAL);
                        }
                    }
                }
            }
        }
    }
}
#pragma pop

/* Returns the name of the area (or Tartarus / Abyss floor) the field is in. */
// FUN_001ddb30
const char* K_Support_GetCurrentAreaName(void)
{
    u32 floor;
    u32 index;
    u16* table;

    floor = K_FldDungeon_GetCurrentFloor();
    if (floor == 0)
    {
        index = 0;
        table = gFldAreaNameIndexTables[gMtScene->fldMajorId];
        if (table != NULL)
        {
            index = table[gMtScene->fldMinorId];
        }
        return gFldAreaNames[index];
    }
    switch (floor)
    {
    case FLD_SPECIAL_FLOOR_THEBEL_2F:
        return "Thebel 2F";
    case FLD_SPECIAL_FLOOR_ARQA_UNKNOWN_DIRECT:
        return "Arqa ???F";
    case FLD_SPECIAL_FLOOR_ARQA_UNKNOWN_ROW72:
        return gFldAreaNames[72];
    case FLD_SPECIAL_FLOOR_ARQA_UNKNOWN_ROW73:
        return gFldAreaNames[73];
    default:
        if (datGetScenarioMode() == 0)
        {
            return gFldTartarusFloorNames[floor];
        }
        return gFldAbyssFloorNames[floor];
    }
}

// FUN_001ddca0
void K_Support_ShowAreaName(s32 areaIndex)
{
    const char* areaName;
    Field* field;

    field = K_Field_Get();
    if (field->areaPanelTask == NULL)
    {
        return;
    }
    if (areaIndex == -1)
    {
        areaName = K_Support_GetCurrentAreaName();
    }
    else
    {
        areaName = gFldAreaNames[(u32)areaIndex];
    }
    field = K_Field_Get();
    h_permixefcSetAreaPanelLabel(field->areaPanelTask, areaName);
}

// Reconstructed controller input, camera diagnostics, and frame transforms from retail.
// Remaining differences are compiler scheduling/register allocation in the large state-1 path.
// Provisional name: 'Minimap': the field set is the dark-hour test (K_Scene_IsDarkHourField) minus five fields; the one caller allocates the mini map after it
// FUN_001ddd30
u32 K_Support_FieldHasMinimap(void)
{
    u32 result = 0;
    MtScene* scene;
    s32 majorId;

    if (K_Scene_IsDarkHourField() == 1)
        result = 1;
    scene = gMtScene;
    majorId = scene->fldMajorId;
    if ((majorId == FLD_MAJOR_DUNGEON && scene->fldMinorId == FLD_MINOR_DUNGEON_FIRST_FLOOR) ||
        (majorId == FLD_MAJOR_MONORAIL && scene->fldMinorId == 1) ||
        (majorId == FLD_MAJOR_UNDERGROUND && scene->fldMinorId == 1) ||
        (majorId == FLD_MAJOR_MOONLIGHT_BRIDGE && scene->fldMinorId == 1) ||
        majorId == FLD_MAJOR_FOREST)
        result = 0;
    return result;
}

// FUN_001dde00
/* The standing animation (0 or 1) of a party member's field model. The hero's depends on the field: flag 0xC35 picks
 * it in the event and town fields listed first, the poison status (0x80) in the dungeon fields; the others' is the
 * poison one except in a few fields. One result variable and one return, as in K_Support_GetWalkAnimId and K_Support_GetRunAnimId:
 * with a `return` per arm MWCC folds each two-way choice into a value (`sltu; xori`) or joins its arms before the
 * jump to the exit, where retail has two separate jumps (0x001ddea8, 0x001ddeb4). */
u32 K_Support_GetIdleAnimId(s32 charId)
{
    u32 result;

    switch (charId)
    {
    case 1:
        if (datGetScenarioMode() == 1 && (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM || gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL))
        {
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result = 0;
            }
            else
            {
                result = 1;
            }
            break;
        }
        if (K_Scene_IsHeroAloneField() == 1)
        {
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result = 0;
            }
            else
            {
                result = 1;
            }
            break;
        }
        if ((gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_MEETING_ROOM && datGetTime() == CALENDAR_TIME_DARK_HOUR) ||
            (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_MALL && datGetTime() == CALENDAR_TIME_DARK_HOUR) ||
            (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL && gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_MALL && datGetTime() == CALENDAR_TIME_DARK_HOUR))
        {
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result = 0;
            }
            else
            {
                result = 1;
            }
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 0;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result = 0;
            }
            else
            {
                result = 1;
            }
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_DORM && datGetFlag(FLG_DORM_EVENT_VARIANT) == 1)
        {
            result = 0;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && datGetFlag(FLG_SCHOOL_EVENT_VARIANT) == 1)
        {
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result = 0;
            }
            else
            {
                result = 1;
            }
            break;
        }
        if (K_Scene_IsDarkHourField() == 1 ||
            (gMtScene->fldMajorId == FLD_MAJOR_THEBEL && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_HARABAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_JOURNEY_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_1 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_2 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_3 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_4 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_5 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_6 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_02) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03))
        {
            if (datGetBadStatusNoDown(charId) == UNIT_BADSTATUS_POISON)
            {
                result = 1;
            }
            else
            {
                result = 0;
            }
            break;
        }
        if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
        {
            result = 0;
        }
        else
        {
            result = 1;
        }
        break;
    case PC_YUKARI:
        if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL || gMtScene->fldMajorId == FLD_MAJOR_DORM)
        {
            result = 0;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 0;
            break;
        }
        if (datGetBadStatusNoDown(charId) == UNIT_BADSTATUS_POISON)
        {
            result = 1;
        }
        else
        {
            result = 0;
        }
        break;
    case PC_JUNPEI:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 0;
            break;
        }
        if (datGetFlag(FLG_SANADA_EVENT_MODEL_VARIANT) == 1)
        {
            result = 0;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            result = 0;
            break;
        }
        if (datGetBadStatusNoDown(charId) == UNIT_BADSTATUS_POISON)
        {
            result = 1;
        }
        else
        {
            result = 0;
        }
        break;
    case PC_AKIHIKO:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 0;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            result = 0;
            break;
        }
        if (datGetBadStatusNoDown(charId) == UNIT_BADSTATUS_POISON)
        {
            result = 1;
        }
        else
        {
            result = 0;
        }
        break;
    case PC_KOROMARU:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 0;
            break;
        }
        if (datGetBadStatusNoDown(charId) == UNIT_BADSTATUS_POISON)
        {
            result = 1;
        }
        else
        {
            result = 0;
        }
        break;
    case FLD_CHAR_RYOJI_MODEL:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 0;
            break;
        }
        if (datGetBadStatusNoDown(charId) == UNIT_BADSTATUS_POISON)
        {
            result = 1;
        }
        else
        {
            result = 0;
        }
        break;
    default:
        if (datGetBadStatusNoDown(charId) == UNIT_BADSTATUS_POISON)
        {
            result = 1;
        }
        else
        {
            result = 0;
        }
        break;
    }
    return result;
}
/* Returns the walk animation id of character `charId` for the current field: per character (hero, party members) the id depends on the scenario
 * mode, the field / time (dorm meeting room, malls, hot spring, Forest, hero-alone fields) and on whether the hero keeps his hands in his pockets
 * (FLG_HERO_HANDS_IN_POCKET lowers the id by 1). */
// FUN_001de630
s32 K_Support_GetWalkAnimId(s32 charId)
{
    s32 result = 0;
    s32 major;
    s32 minor;

    switch (charId)
    {
    case 1:
        if (datGetScenarioMode() == 1)
        {
            if (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM || gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL)
            {
                result = 3;
                if (datGetFlag(FLG_HERO_HANDS_IN_POCKET) != 0)
                {
                    result -= 1;
                }
                break;
            }
        }
        if (K_Scene_IsHeroAloneField() == 1)
        {
            result = 3;
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET) != 0)
            {
                result -= 1;
            }
            break;
        }
        if ((gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_MEETING_ROOM && datGetTime() == CALENDAR_TIME_DARK_HOUR) ||
            (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_MALL && datGetTime() == CALENDAR_TIME_DARK_HOUR) ||
            (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL && gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_MALL && datGetTime() == CALENDAR_TIME_DARK_HOUR))
        {
            result = 3;
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET) != 0)
            {
                result -= 1;
            }
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            result = 3;
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET) != 0)
            {
                result -= 1;
            }
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_DORM && datGetFlag(FLG_DORM_EVENT_VARIANT) == 1)
        {
            result = 1;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && datGetFlag(FLG_SCHOOL_EVENT_VARIANT) == 1)
        {
            result = 3;
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET) != 0)
            {
                result -= 1;
            }
            break;
        }
        if (K_Scene_IsDarkHourField() == 1 ||
            (gMtScene->fldMajorId == FLD_MAJOR_THEBEL && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_HARABAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_JOURNEY_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_1 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_2 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_3 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_4 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_5 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_6 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_02) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03))
        {
            result = 3;
            break;
        }
        result = 3;
        if (datGetFlag(FLG_HERO_HANDS_IN_POCKET) != 0)
        {
            result -= 1;
        }
        break;

    case PC_YUKARI:
        if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL || gMtScene->fldMajorId == FLD_MAJOR_DORM)
        {
            result = 1;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case PC_JUNPEI:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else if (datGetFlag(FLG_SANADA_EVENT_MODEL_VARIANT) == 1)
        {
            result = 1;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case PC_AKIHIKO:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else if (major == FLD_MAJOR_FOREST)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case PC_KOROMARU:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case FLD_CHAR_RYOJI_MODEL:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case PC_FUUKA:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        break;

    default:
        result = 3;
        break;
    }

    return result;
}



























// Retail offsets 0x00-0x4a8 reconstruct unit registration, facing rotation,
// field updates, and active-count aggregation; 1196 of 1200 bytes are implemented.








/* Returns the running animation id of a party member in the current field. */
// FUN_001ded40
s32 K_Support_GetRunAnimId(s32 charId)
{
    s32 result;
    s32 major;

    result = 0;
    switch (charId)
    {
    case 1:
        if (datGetScenarioMode() == 1)
        {
            if (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM || gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL)
            {
                result = 5;
                if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
                {
                    result -= 1;
                }
                break;
            }
        }
        if (K_Scene_IsHeroAloneField() == 1)
        {
            result = 5;
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result -= 1;
            }
            break;
        }
        if ((gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_MEETING_ROOM && datGetTime() == CALENDAR_TIME_DARK_HOUR) ||
            (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_MALL && datGetTime() == CALENDAR_TIME_DARK_HOUR) ||
            (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL && gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_MALL && datGetTime() == CALENDAR_TIME_DARK_HOUR))
        {
            result = 5;
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result -= 1;
            }
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            result = 3;
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result -= 1;
            }
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_DORM && datGetFlag(FLG_DORM_EVENT_VARIANT) == 1)
        {
            result = 1;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && datGetFlag(FLG_SCHOOL_EVENT_VARIANT) == 1)
        {
            result = 5;
            if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
            {
                result -= 1;
            }
            break;
        }
        if (K_Scene_IsDarkHourField() == 1 ||
            (gMtScene->fldMajorId == FLD_MAJOR_THEBEL && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_HARABAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_JOURNEY_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_1 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_2 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_3 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_4 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_5 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_6 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_02) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03))
        {
            result = 3;
            break;
        }
        result = 5;
        if (datGetFlag(FLG_HERO_HANDS_IN_POCKET))
        {
            result -= 1;
        }
        break;

    case PC_YUKARI:
        if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL || gMtScene->fldMajorId == FLD_MAJOR_DORM)
        {
            result = 2;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case PC_JUNPEI:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else if (datGetFlag(FLG_SANADA_EVENT_MODEL_VARIANT) == 1)
        {
            result = 2;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case PC_AKIHIKO:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else if (major == FLD_MAJOR_FOREST)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case PC_KOROMARU:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case FLD_CHAR_RYOJI_MODEL:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        else
        {
            result = 3;
        }
        break;

    case PC_FUUKA:
        major = gMtScene->fldMajorId;
        if (major == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            result = 1;
        }
        break;

    default:
        result = 3;
        break;
    }
    return result;
}

// FUN_001df450
/* The idle animation of a party member's field model: the standing one (K_Support_GetIdleAnimId) for everyone but the hero,
 * whose is 15 in the dungeon fields and one of 6..8 at random elsewhere, except in the fields that keep the standing
 * one. Written like K_Support_GetIdleAnimId: one result variable, a break per arm. */
s32 K_Support_GetFidgetAnimId(s32 charId)
{
    s32 result;

    result = K_Support_GetIdleAnimId(charId);
    switch (charId)
    {
    case 1:
        if (datGetScenarioMode() == 1 && (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM || gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL))
        {
            result = RpRandom() % 3 + 6;
            break;
        }
        if (K_Scene_IsHeroAloneField() == 1)
        {
            result = RpRandom() % 3 + 6;
            break;
        }
        if ((gMtScene->fldMajorId == FLD_MAJOR_DORM && gMtScene->fldMinorId == FLD_MINOR_DORM_MEETING_ROOM && datGetTime() == CALENDAR_TIME_DARK_HOUR) ||
            (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_MALL && datGetTime() == CALENDAR_TIME_DARK_HOUR) ||
            (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL && gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_MALL && datGetTime() == CALENDAR_TIME_DARK_HOUR))
        {
            result = RpRandom() % 3 + 6;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && datGetTime() == CALENDAR_TIME_EVENING &&
            ((clndGetCurrentMonth() == CALENDAR_MONTH_NOVEMBER && clndGetCurrentDay() == 18) ||
             (clndGetCurrentMonth() == CALENDAR_MONTH_NOVEMBER && clndGetCurrentDay() == 19)))
        {
            result = RpRandom() % 3 + 6;
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_DORM && datGetFlag(FLG_DORM_EVENT_VARIANT) == 1)
        {
            break;
        }
        if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && datGetFlag(FLG_SCHOOL_EVENT_VARIANT) == 1)
        {
            result = RpRandom() % 3 + 6;
            break;
        }
        if (K_Scene_IsDarkHourField() == 1 ||
            (gMtScene->fldMajorId == FLD_MAJOR_THEBEL && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ARQA && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_YABBASHAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_TZIAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_51) ||
            (gMtScene->fldMajorId == FLD_MAJOR_HARABAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ADAMAH && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_JOURNEY_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_1 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_2 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_3 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_4 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_5 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_6 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            /* Fields 41..47 are listed twice: retail tests them again at 0x001df914. */
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_1 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_2 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_3 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_4 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_5 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_6 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_BLOCK_7 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_02) ||
            (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03))
        {
            result = 15;
        }
        else
        {
            result = RpRandom() % 3 + 6;
        }
        break;
    }
    return result;
}
void* K_Support_UpdateSetFreeCameraProcTask(KwlnTask* task);
// FUN_001dfa70
/* The "set free camera" debug task: the left stick turns the camera frame about the world up axis (X) or its own right
 * axis (Y) around its position, the right stick moves it along its at / right axes, the shoulder buttons lower and
 * raise it, the d-pad snaps the heading to 0/90/180/270 degrees, cross prints the main camera's matrix and its Euler
 * angles, circle ends the task. Retail keeps the first two stick values in a scratch register and the other two in
 * $f21 (four variables, not one), and converts the three angles to degrees in statements of their own, one load of the
 * 57.295776f literal and all three products ahead of the first conversion to double (0x001e0394). The float constants
 * with a non-zero low half (0.0125f, -0.1f, 57.295776f, pi) are slots of the program-wide literal pool. */
void* K_Support_UpdateSetFreeCameraProcTask(KwlnTask* task)
{
    FldEffectResourceWork* work;
    RwFrame* frame;
    RwV3d position;
    RwV3d inversePosition;
    RwV3d up;

    work = (FldEffectResourceWork*)task->workData;
    frame = (RwFrame*)work->camera->object.object.parent;
    switch (work->state)
    {
    case 0:
        work->matrix = frame->modelling;
        work->state++;
        break;
    case 1:
    {
        s32 moved = 0;
        RwV3d* axis = &up;
        RwV3d move = {0};
        f32 angle = 0.0f;
        f32 turn;
        f32 tilt;
        f32 advance;
        f32 strafe;

        turn = (f32)gPads[HPAD_PORT_1].lstickX - 128.0f;
        if (turn < -48.0f || !(turn <= 48.0f))
        {
            axis->x = 0.0f;
            axis->y = 1.0f;
            axis->z = 0.0f;
            angle -= 0.0125f * turn;
            moved = 1;
        }
        tilt = (f32)gPads[HPAD_PORT_1].lstickY - 128.0f;
        if (tilt < -48.0f || !(tilt <= 48.0f))
        {
            axis = &frame->modelling.right;
            angle -= 0.0125f * tilt;
            moved = 1;
        }
        advance = (f32)gPads[HPAD_PORT_1].rstickY - 128.0f;
        if (advance < -48.0f || !(advance <= 48.0f))
        {
            move = frame->modelling.at;
            RwV3dNormalize(&move, &move);
            RwV3dScale(&move, &move, -0.1f * advance);
            moved = 1;
        }
        strafe = (f32)gPads[HPAD_PORT_1].rstickX - 128.0f;
        if (strafe < -48.0f || !(strafe <= 48.0f))
        {
            move = frame->modelling.right;
            RwV3dNormalize(&move, &move);
            RwV3dScale(&move, &move, -0.1f * strafe);
            moved = 1;
        }
        else if (gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_R2 | HPAD_BTN_L1))
        {
            move.y -= 10.0f;
            moved = 1;
        }
        else if (gPads[HPAD_PORT_1].btn.pressed & (HPAD_BTN_L2 | HPAD_BTN_R1))
        {
            move.y += 10.0f;
            moved = 1;
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_UP)
        {
            axis->x = 0.0f;
            axis->y = 1.0f;
            axis->z = 0.0f;
            position = frame->modelling.pos;
            RwV3dScale(&inversePosition, &position, -1.0f);
            RwFrameTranslate(frame, &inversePosition, rwCOMBINEPOSTCONCAT);
            RwFrameRotate(frame, axis, 0.0f, rwCOMBINEREPLACE);
            RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN)
        {
            axis->x = 0.0f;
            axis->y = 1.0f;
            axis->z = 0.0f;
            position = frame->modelling.pos;
            RwV3dScale(&inversePosition, &position, -1.0f);
            RwFrameTranslate(frame, &inversePosition, rwCOMBINEPOSTCONCAT);
            RwFrameRotate(frame, axis, 180.0f, rwCOMBINEREPLACE);
            RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_LEFT)
        {
            axis->x = 0.0f;
            axis->y = 1.0f;
            axis->z = 0.0f;
            position = frame->modelling.pos;
            RwV3dScale(&inversePosition, &position, -1.0f);
            RwFrameTranslate(frame, &inversePosition, rwCOMBINEPOSTCONCAT);
            RwFrameRotate(frame, axis, 90.0f, rwCOMBINEREPLACE);
            RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_RIGHT)
        {
            axis->x = 0.0f;
            axis->y = 1.0f;
            axis->z = 0.0f;
            position = frame->modelling.pos;
            RwV3dScale(&inversePosition, &position, -1.0f);
            RwFrameTranslate(frame, &inversePosition, rwCOMBINEPOSTCONCAT);
            RwFrameRotate(frame, axis, 270.0f, rwCOMBINEREPLACE);
            RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
        }
        else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE)
        {
            work->state++;
        }
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS)
        {
            RwFrame* cameraFrame;
            RwMatrix normalized;
            RwV3d* upRow;
            f32 pitch;
            f32 yaw;
            f32 roll;

            cameraFrame = (RwFrame*)kwlnGetMainCamera()->object.object.parent;
            printf("%f %f %f\n", cameraFrame->modelling.right.x, cameraFrame->modelling.right.y, cameraFrame->modelling.right.z);
            printf("%f %f %f\n", cameraFrame->modelling.up.x, cameraFrame->modelling.up.y, cameraFrame->modelling.up.z);
            printf("%f %f %f\n", cameraFrame->modelling.at.x, cameraFrame->modelling.at.y, cameraFrame->modelling.at.z);
            printf("%f %f %f\n", cameraFrame->modelling.pos.x, cameraFrame->modelling.pos.y, cameraFrame->modelling.pos.z);
            printf("\n");
            normalized = cameraFrame->modelling;
            func_004c2fb0(&normalized, &normalized);
            upRow = &normalized.up;
            pitch = atan2f(upRow->z, upRow->y);
            roll = -asinf(upRow->x);
            asinf(normalized.at.x / cosf(roll));
            yaw = atan2f(normalized.right.z, normalized.right.x);
            if (normalized.right.x <= 0.0f)
            {
                pitch = 3.1415927f - pitch;
            }
            pitch *= 57.295776f;
            yaw *= 57.295776f;
            roll *= 57.295776f;
            printf("%f %f %f\n", pitch, yaw, roll);
        }
        if (moved == 1)
        {
            position = frame->modelling.pos;
            RwV3dScale(&inversePosition, &position, -1.0f);
            RwFrameTranslate(frame, &inversePosition, rwCOMBINEPOSTCONCAT);
            RwFrameRotate(frame, axis, angle, rwCOMBINEPOSTCONCAT);
            RwFrameTranslate(frame, &move, rwCOMBINEPOSTCONCAT);
            RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
        }
        break;
    }
    case 2:
        return KWLNTASK_STOP;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001e04e0
void K_Support_DestroySetFreeCameraProcTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001e0510
KwlnTask* K_Support_CreateSetFreeCameraProcTask(KwlnTask* parent, RwCamera* resource)
{
    FldEffectResourceWork* work;
    KwlnTask* task;
    work = (FldEffectResourceWork*)RwCalloc(1, sizeof(FldEffectResourceWork), rwMEMHINTDUR_GLOBAL);
    if (work == NULL)
    {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "set free camera proc",
                                          K_Support_UpdateSetFreeCameraProcTask, K_Support_DestroySetFreeCameraProcTask, work);
    work->camera = resource;
    return task;
}
