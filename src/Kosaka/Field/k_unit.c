#define LIBC_VIEW_MEMCPY

/* This unit's retail view of memcpy: an int size (config/retail_view_allowlist.txt) */
void* memcpy(void* dst, const void* src, int size);
static const char sFldPartyScriptPaths[11][0x20] = // 006837b0
{
    "field/script/reserve.xxx",
    "field/script/reserve.xxx",
    "field/script/yukari.bf",
    "field/script/aegis.bf",
    "field/script/mituru.bf",
    "field/script/junpei.bf",
    "field/script/fuka.bf",
    "field/script/sanada.bf",
    "field/script/amada.bf",
    "field/script/aragaki.bf",
    "field/script/koromaru.bf",
};

#include "rw/rwcore.h"
#include "Kosaka/Field/k_unit.h"
#include "Kosaka/Field/k_event.h"
#include "include_asm.h"
#include "Kosaka/k_misc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/Field/k_encount.h"
#include "Kosaka/Field/k_dungeon.h"
#include "Kosaka/Field/k_fldObject.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_field.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlFile.h"
#include "Scene/resrcManager.h"
#include "Scene/mt_scene.h"
#include "Battle/battle.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datUnit.h"
 
#include "h_cdvd.h"
#include "Kosaka/Field/k_enemy.h"
#include "rw/rprandom.h"
#include "Yajima/y_misc_internal.h"
#include "temporary.h"
#include "Kosaka/k_support.h"
#include "Kosaka/k_assert.h"
#include "Yajima/y_stparts.h"
#include "Yajima/y_misc.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_data.h"
#include "Kosaka/Field/k_shadow.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
#include "datCalendar.h"
#include "Kosaka/Field/k_majorIds.h"
#include "Kosaka/Field/k_minorIds.h"
#include "g_flags.h"
#include "Graphics/Model/mdlEffectIds.h"
 

extern const char sFldPartyScriptPaths[][0x20]; /* the party members' field script paths, by pcId */
static RwV3d sFldUnitAxis = { 0.0f, 1.0f, 0.0f }; // 00683910
static RwV3d sFldUnitSpawnPos = { 0.0f, 2.0f, 0.0f }; // 00683920
extern const char sEnemyPopSchedulerTaskName[];
extern const char sEnemyMaterialAnimTaskName[];
extern const char sFieldTableEnemyBinPath[];
extern const char sFieldTableEnemyAegisBinPath[];

extern FldUnit* K_FldUnit_CreateEnemy(u32 encounter, FldUnitData* spawn);
extern u32 K_FldUnit_SetupEcUnit(u32 index);
extern void MT_Scene_DestroyRes(u16 resTypeId);
extern RwV3d Y_StParts_FindReaperSpawnPos(void);
extern void func_004cb420(RwFrame* parent, RwFrame* child);
extern f32 sinf(f32 value);
extern KwlnTask* K_Misc_CreateRmdFadeTask(KwlnTask* parentTask, Model* mdl,
                               u32 targetAlpha, s32 frames);
extern KwlnTask* K_FldFrame_CreateCollisMoverTask(KwlnTask* parent, ResrcModelChar* resource);
extern u32 datCreateEquipmentRolled(s16 id, DatEquipment* out);
extern KwlnTask* func_001d40e0(KwlnTask* parent, FldUnit* unit);
extern void K_FldFrame_CtlSetPosition(KwlnTask* collisCtlTask, const RwV3d* position);
extern void K_AbortStub(const char* message, const char* file, s32 line);

FldUnitMdl gFldUnitsPcMdl[FLDUNIT_PC_MAX]; // 00871ea0
FldUnit gFldUnitsPc[FLDUNIT_PC_MAX];       // 008717a0

FldUnit gFldUnitsEc[FLDUNIT_EC_MAX];  // 0086eda0. Enemies


/* Removing this loses K_FldUnit_ResetPcModelSlots (MATCH nd0 -> MISMATCH nd82) - measured W161. */

typedef struct FldUnitNode
{
    Resrc base;
    RwV3d pos;
} FldUnitNode;

/* Cached PC model load: reuse the model cached in `entry` when its type and id match, otherwise load it,
 * drop the previous one and cache the new one. Retail expands this block at each character case of
 * K_FldUnit_LoadPcModel with `model` the function's own result variable; an inline function's return temporary
 * adds a copy at every join (measured: nd 6, one register off, no jump threading). */
#define FLDUNIT_LOAD_PC_MODEL(model, entry, wantType, wantId) \
    if (gFldUnitsPcMdl[entry].type == (wantType) && gFldUnitsPcMdl[entry].id == (wantId)) \
    { \
        model = gFldUnitsPcMdl[entry].mdl; \
    } \
    else \
    { \
        model = NULL; \
    } \
    if (model == NULL) \
    { \
        model = mdlCreateAndResolvePath(wantType, wantId, 0); \
        if ((wantType) == 1) \
        { \
            mdlFileAttachBtlCharWeapons(model); \
        } \
        if (gFldUnitsPcMdl[entry].mdl != NULL) \
        { \
            mdlDestroy(gFldUnitsPcMdl[entry].mdl); \
            gFldUnitsPcMdl[entry].mdl = NULL; \
        } \
        gFldUnitsPcMdl[entry].mdl = model; \
        gFldUnitsPcMdl[entry].type = model->type; \
        gFldUnitsPcMdl[entry].id = gFldUnitsPcMdl[entry].mdl->id; \
    } \
    else \
    { \
        mdlLookAtRequestReturnToPose(model); \
    }

#pragma opt_loop_invariants off

// FUN_001cd870
void K_FldUnit_DestroyPcMdl(s32 unitId)
{
    if (gFldUnitsPcMdl[unitId].mdl != NULL)
    {
        mdlDestroy(gFldUnitsPcMdl[unitId].mdl);
        
        gFldUnitsPcMdl[unitId].mdl = NULL;
        gFldUnitsPcMdl[unitId].type = 0;
        gFldUnitsPcMdl[unitId].id = 0;
    }
}
#pragma opt_loop_invariants on

// FUN_001CD8E0
void K_FldUnit_ResetPcModelSlots(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        gFldUnitsPc[i].freeModelOnDestroy = 1;
        gFldUnitsPcMdl[i].mdl = NULL;
        gFldUnitsPcMdl[i].type = 0;
        gFldUnitsPcMdl[i].id = 0;
    }
}
#pragma opt_loop_invariants reset

// FUN_001cd940
FldUnit* K_FldUnit_FindFreePc(void)
{
    FldUnit* units;
    FldUnit* free;
    FldUnit* curr;
    s32 i;

    free = NULL;
    i = 0;
    units = gFldUnitsPc;
    for (; i < FLDUNIT_PC_MAX; i++)
    {
        curr = &units[i];
        if (curr->genusBase == NULL)
        {
            free = curr;
            break;
        }
    }

    return free;
}


/* Picks the PC model of party member `charId` for the field: scenario-dependent type/id pairs per character, then the
 * cached load of FLDUNIT_LOAD_PC_MODEL. The result variable is the model itself and the u16 type/id are assigned in
 * every arm (measured: an inline helper with a return value, or initialised type/id, left 6 to 300+ edit instructions).
 * The cache slot (0 or party index + 1) owns the model. K_FldUnit_CreatePcUnits sets freeModelOnDestroy to 0 so
 * destroying the PC unit leaves its model cached. At school or the dorm, PC 2 uses type 9 ID 0x0200 (FC_02_00)
 * if spawned; type 1 ID 2 is a different asset. */
// FUN_001cd9a0
Model* K_FldUnit_LoadPcModel(s32 charId)
{
    s32 i;
    u16 type;
    u16 id;
    Model* result;
    s32 slot;

    slot = 0;
    for (i = 0; i < 3; i++)
    {
        if (datGetPartyId(i) == charId)
        {
            slot = i + 1;
            break;
        }
    }

    switch (charId)
    {
    case 1:
        if (datGetScenarioMode() == true &&
            (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DORM || gMtScene->fldMajorId == FLD_MAJOR_ANSWER_PAULOWNIA_MALL))
        {
            type = 9;
            id = 0x1400;
        }
        else if (K_Scene_IsHeroAloneField() == true)
        {
            type = 9;
            id = 0x104;
        }
        else if ((gMtScene->fldMajorId == FLD_MAJOR_DORM &&
                  gMtScene->fldMinorId == FLD_MINOR_DORM_MEETING_ROOM &&
                  (datGetTime() & 0xff) == 8) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL &&
                  gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_MALL &&
                  (datGetTime() & 0xff) == 8) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_STRIP_MALL &&
                  gMtScene->fldMinorId == FLD_MINOR_STRIP_MALL_MALL &&
                  (datGetTime() & 0xff) == 8))
        {
            type = 9;
            id = 0x104;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            type = 9;
            id = 0x106;
        }
        else if (K_Scene_IsDarkHourField() == true ||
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
                 (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DUNGEON_41 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DUNGEON_42 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DUNGEON_43 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DUNGEON_44 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DUNGEON_45 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DUNGEON_46 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ANSWER_DUNGEON_47 && gMtScene->fldMinorId == FLD_MINOR_BLOCK_FIXED_50) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_01) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_02) ||
                 (gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03))
        {
            type = 1;
            id = (u16)charId;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_DORM && datGetFlag(FLG_DORM_EVENT_VARIANT) == true)
        {
            type = 9;
            id = 0x105;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL && datGetFlag(FLG_SCHOOL_EVENT_VARIANT) == true)
        {
            type = 9;
            id = 0x104;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            type = 9;
            id = 0x107;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO &&
                 datGetTime() == CALENDAR_TIME_EVENING &&
                 ((clndGetCurrentMonth() == CALENDAR_MONTH_NOVEMBER && clndGetCurrentDay() == 18) ||
                  (clndGetCurrentMonth() == CALENDAR_MONTH_NOVEMBER && clndGetCurrentDay() == 19)))
        {
            type = 9;
            id = 0x108;
        }
        else if (datGetFlag(FLG_CLND_DAY_OFF) == true)
        {
            if (clndIsDateInRange(CALENDAR_MONTH_JUNE, 1, CALENDAR_MONTH_SEPTEMBER, 0x1e) == true)
            {
                type = 9;
                id = 0x103;
            }
            else
            {
                type = 9;
                id = 0x102;
            }
        }
        else
        {
            if (clndIsDateInRange(CALENDAR_MONTH_JUNE, 1, CALENDAR_MONTH_SEPTEMBER, 0x1e) == true)
            {
                type = 9;
                id = 0x101;
            }
            else
            {
                type = 9;
                id = 0x100;
            }
        }
        FLDUNIT_LOAD_PC_MODEL(result, slot, type, id);
        break;
    case PC_YUKARI:
        if (gMtScene->fldMajorId == FLD_MAJOR_SCHOOL || gMtScene->fldMajorId == FLD_MAJOR_DORM)
        {
            type = 9;
            id = 0x200;
        }
        else
        {
            type = 1;
            id = (u16)charId;
        }
        FLDUNIT_LOAD_PC_MODEL(result, slot, type, id);
        break;
    case PC_JUNPEI:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            type = 9;
            id = 0x502;
        }
        else if (datGetFlag(FLG_SANADA_EVENT_MODEL_VARIANT) == true)
        {
            type = 9;
            id = 0x500;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            type = 9;
            id = 0x501;
        }
        else
        {
            type = 1;
            id = (u16)charId;
        }
        FLDUNIT_LOAD_PC_MODEL(result, slot, type, id);
        break;
    case PC_AKIHIKO:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            type = 9;
            id = 0x700;
        }
        else if (gMtScene->fldMajorId == FLD_MAJOR_FOREST)
        {
            type = 9;
            id = 0x701;
        }
        else
        {
            type = 1;
            id = (u16)charId;
        }
        FLDUNIT_LOAD_PC_MODEL(result, slot, type, id);
        break;
    case PC_KOROMARU:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            type = 9;
            id = 0xd00;
        }
        else
        {
            type = 1;
            id = (u16)charId;
        }
        FLDUNIT_LOAD_PC_MODEL(result, slot, type, id);
        break;
    case FLD_CHAR_RYOJI_MODEL:
        if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
        {
            type = 9;
            id = 0xd00;
        }
        else
        {
            type = 1;
            id = (u16)charId;
        }
        FLDUNIT_LOAD_PC_MODEL(result, slot, type, id);
        break;
    default:
        id = (u16)charId;
        FLDUNIT_LOAD_PC_MODEL(result, slot, 1, id);
        break;
    }
    return result;
}



#pragma push
#pragma opt_loop_invariants on
// FUN_001CE880
void K_FldUnit_RestorePcAttachmentEffectLayers(void)
{
    // measured: opt_loop_invariants on nd 1 -> 0.

    s32 i;
    s32 j;
    u32 active;
    FldUnit* unit;
    Model* model;
    MdlAttachedWpn* wpn;
    u16* animId;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        active = 0;
        unit = &gFldUnitsPc[i];
        if (unit->genusBase != NULL && unit->resrc != NULL)
        {
            active = 1;
        }
        active = active != 0;
        if (active)
        {
            for (j = 0; j < 5; j++)
            {
                model = unit->mdl;
                if (model->attachedWpns[j].wpnMdl != NULL)
                {
                    animId = &unit->savedWpnEffectLayer[j];
                    mdlSetEffectLayer(model->attachedWpns[j].wpnMdl, *animId);
                }
            }
        }
    }
}
#pragma pop


/* Party model load tick: finishes the model streams and the script copies, then creates the resources, collision controllers and start positions of the four party units. Returns 0 until every stream is done.
 * measured: K_FldUnit_SetupPcUnits opt_loop_invariants on (578 -> 223 edit instructions: the unit address is formed once, member offsets follow) plus opt_lifetimes on (223 -> 5: the loop counters and
 * the unit pointer are recoloured per loop); the rest is source shape: struct copies for the RwV3d/RwMatrix moves, `adult` is a u16 like the shadow parameter, the sizes of RwCalloc and memcpy carry (s32) like k_dungeon.c's twin. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_001CE960
s32 K_FldUnit_SetupPcUnits(void)
{
    RwV3d axis = sFldUnitAxis;
    RwV3d dir;
    RwV3d spawnPos;
    RwV3d scale;
    RwV3d dungeonPos;
    ResrcVecParam formation[3];
    RwMatrix* camera;
    f32 radius;
    s32 i;
    s32 j;
    u16 adult;
    u16 resourceId;
    s32 partyCount;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        if (gFldUnitsPc[i].genusBase != NULL && gFldUnitsPc[i].resrc == NULL)
        {
            if (mdlStreamRead(gFldUnitsPc[i].mdl) == 0)
            {
                return 0;
            }
            for (j = 0; j < 5; j++)
            {
                if (mdlPollAttachedWpnReady(gFldUnitsPc[i].mdl, (u16)j) == 0)
                {
                    return 0;
                }
            }
            if (gFldUnitsPc[i].scrCdvd != NULL)
            {
                if (H_Cdvd_IsFileLoaded(gFldUnitsPc[i].scrCdvd) == 0)
                {
                    return 0;
                }
                /* retail converts the size as a signed value here and in the K_Copy below (the size is evaluated first); HCdvd.fileSize stays u32, three unsigned users (k_data 001b7dc0, 001b7e60, k_unit 001d4290) flip with s32 */
                gFldUnitsPc[i].scrMemory = RwCalloc(1, (s32)gFldUnitsPc[i].scrCdvd->request.fileSize, 0x40000);
                gFldUnitsPc[i].scrSize = gFldUnitsPc[i].scrCdvd->request.fileSize;
                memcpy(gFldUnitsPc[i].scrMemory, gFldUnitsPc[i].scrCdvd->request.fileMemory, gFldUnitsPc[i].scrCdvd->request.fileSize);
                H_Cdvd_Destroy(gFldUnitsPc[i].scrCdvd);
                gFldUnitsPc[i].scrCdvd = NULL;
                for (j = 0; j < 5; j++)
                {
                    if (gFldUnitsPc[i].mdl->attachedWpns[j].wpnMdl != NULL)
                    {
                        gFldUnitsPc[i].savedWpnEffectLayer[j] = gFldUnitsPc[i].mdl->attachedWpns[j].wpnMdl->runtimeData.cueAndEffectState.effectLayer;
                        mdlSetEffectLayer(gFldUnitsPc[i].mdl->attachedWpns[j].wpnMdl, MDL_EFFECT_LAYER_FRONT);
                    }
                }
            }
        }
    }

    camera = RwMatrixCreate();
    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        spawnPos = sFldUnitSpawnPos;
        adult = 1;
        if (gFldUnitsPc[i].genusBase != NULL && gFldUnitsPc[i].resrc == NULL)
        {
            if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
            {
                adult = 0;
            }
            resourceId = MT_Scene_CreateResModelChar((u16)i, adult, gFldUnitsPc[i].mdl);
            gFldUnitsPc[i].resrc = (ResrcModelChar*)MT_Scene_GetRes(resourceId);
            if (i == 0)
            {
                K_FldFrame_CtlSetSphereCollisRadius(gFldUnitsPc[i].resrc->collisCtlTask, 60.0f);
            }
            else
            {
                K_FldFrame_CtlSetSphereCollisRadius(gFldUnitsPc[i].resrc->collisCtlTask, 35.0f);
            }
            gFldUnitsPc[i].resrc->baseMdl = mdlClone(gFldBaseMdl);
            radius = K_FldFrame_CtlGetSphereCollisRadius(gFldUnitsPc[i].resrc->collisCtlTask);
            scale.z = radius;
            scale.y = radius;
            scale.x = radius;
            mdlScale(gFldUnitsPc[i].resrc->baseMdl, &scale, rwCOMBINEPOSTCONCAT);
            func_004cb420(mdlGetClumpFrame(gFldUnitsPc[i].mdl), mdlGetClumpFrame(gFldUnitsPc[i].resrc->baseMdl));
            mdlUpdate(gFldUnitsPc[i].resrc->baseMdl);
            if (K_Scene_IsRandomDungeonFloor() == 1)
            {
                dungeonPos.x = 800.0f * K_Field_Get()->dungeonStartX;
                dungeonPos.y = 2.0f;
                dungeonPos.z = 800.0f * K_Field_Get()->dungeonStartY;
                *camera = *mdlGetMatrix(gFldUnitsPc[0].resrc->mdl);
                K_FldFrame_CtlRotate(gFldUnitsPc[i].resrc->collisCtlTask, &axis, 90.0f * (f32)((K_Field_Get()->dungeonCells[K_Field_Get()->dungeonStartY][K_Field_Get()->dungeonStartX].direction + 2) % 4));
                if (K_FldDungeon_GetFloorEffect() != FLDDUNGEON_FLOOR_EFFECT_PARTY_SPLIT)
                {
                    switch (i)
                    {
                    case 0:
                        K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &dungeonPos);
                        break;
                    case 1:
                        dir = camera->right;
                        RwV3dNormalize(&dir, &dir);
                        dir.x = dir.x * 120.0f;
                        dir.y = dir.y * 120.0f;
                        dir.z = dir.z * 120.0f;
                        camera->pos.x = camera->pos.x + dir.x;
                        camera->pos.y = camera->pos.y + dir.y;
                        camera->pos.z = camera->pos.z + dir.z;
                        K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &camera->pos);
                        break;
                    case 2:
                        dir = camera->right;
                        RwV3dNormalize(&dir, &dir);
                        dir.x = -dir.x;
                        dir.y = -dir.y;
                        dir.z = -dir.z;
                        dir.x = dir.x * 120.0f;
                        dir.y = dir.y * 120.0f;
                        dir.z = dir.z * 120.0f;
                        camera->pos.x = camera->pos.x + dir.x;
                        camera->pos.y = camera->pos.y + dir.y;
                        camera->pos.z = camera->pos.z + dir.z;
                        K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &camera->pos);
                        break;
                    case 3:
                        dir = camera->at;
                        RwV3dNormalize(&dir, &dir);
                        dir.x = -dir.x;
                        dir.y = -dir.y;
                        dir.z = -dir.z;
                        dir.x = dir.x * 150.0f;
                        dir.y = dir.y * 150.0f;
                        dir.z = dir.z * 150.0f;
                        camera->pos.x = camera->pos.x + dir.x;
                        camera->pos.y = camera->pos.y + dir.y;
                        camera->pos.z = camera->pos.z + dir.z;
                        K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &camera->pos);
                        break;
                    }
                }
                else if (i == 0)
                {
                    K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &dungeonPos);
                }
                else
                {
                    partyCount = 0;
                    for (j = 0; j < 3; j++)
                    {
                        if (datGetPartyId(j) > 0)
                        {
                            partyCount++;
                        }
                    }
                    K_FldUnit_PickPartySpawnMarkers(formation, partyCount);
                    K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &formation[i - 1].vec100);
                }
            }
            else
            {
                if (gFldUnitsPc[i].placement == NULL)
                {
                    K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &spawnPos);
                    RwMatrixUpdate(mdlGetMatrix(gFldUnitsPc[i].mdl));
                    mdlAnimSet(gFldUnitsPc[i].mdl, 0, (s16)K_Support_GetIdleAnimId(gFldUnitsPc[i].charId), 0, 1);
                }
                else
                {
                    *camera = *mdlGetMatrix(gFldUnitsPc[0].resrc->mdl);
                    if (datUnitIsGenusDefeated(gFldUnitsPc[i].genusBase) == 0)
                    {
                        mdlAnimSet(gFldUnitsPc[i].mdl, 0, (s16)K_Support_GetIdleAnimId(gFldUnitsPc[i].charId), 0, 1);
                    }
                    else
                    {
                        mdlAnimSet(gFldUnitsPc[i].mdl, 0, FLD_ANIM_PC_KNOCKED_OUT, 0, 0);
                        mdlAnimSetFrame(gFldUnitsPc[i].mdl, 0, mdlAnimGetDurationInFrameById(gFldUnitsPc[i].mdl, 0, 0x15) - 10.0f);
                    }
                    switch (i)
                    {
                    case 0:
                        K_FldFrame_CtlRotate(gFldUnitsPc[i].resrc->collisCtlTask, &axis, ((FldUnitData*)gFldUnitsPc[i].placement)->facing);
                        K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &((FldUnitData*)gFldUnitsPc[i].placement)->spawnPos);
                        break;
                    case 1:
                        dir = camera->right;
                        RwV3dNormalize(&dir, &dir);
                        dir.x = dir.x * 90.0f;
                        dir.y = dir.y * 90.0f;
                        dir.z = dir.z * 90.0f;
                        camera->pos.x = camera->pos.x + dir.x;
                        camera->pos.y = camera->pos.y + dir.y;
                        camera->pos.z = camera->pos.z + dir.z;
                        dir = camera->at;
                        RwV3dNormalize(&dir, &dir);
                        dir.x = -dir.x;
                        dir.y = -dir.y;
                        dir.z = -dir.z;
                        dir.x = dir.x * 70.0f;
                        dir.y = dir.y * 70.0f;
                        dir.z = dir.z * 70.0f;
                        camera->pos.x = camera->pos.x + dir.x;
                        camera->pos.y = camera->pos.y + dir.y;
                        camera->pos.z = camera->pos.z + dir.z;
                        K_FldFrame_CtlRotate(gFldUnitsPc[i].resrc->collisCtlTask, &axis, ((FldUnitData*)gFldUnitsPc[i].placement)->facing);
                        K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &camera->pos);
                        break;
                    case 2:
                        dir = camera->right;
                        RwV3dNormalize(&dir, &dir);
                        dir.x = -dir.x;
                        dir.y = -dir.y;
                        dir.z = -dir.z;
                        dir.x = dir.x * 90.0f;
                        dir.y = dir.y * 90.0f;
                        dir.z = dir.z * 90.0f;
                        camera->pos.x = camera->pos.x + dir.x;
                        camera->pos.y = camera->pos.y + dir.y;
                        camera->pos.z = camera->pos.z + dir.z;
                        dir = camera->at;
                        RwV3dNormalize(&dir, &dir);
                        dir.x = -dir.x;
                        dir.y = -dir.y;
                        dir.z = -dir.z;
                        dir.x = dir.x * 70.0f;
                        dir.y = dir.y * 70.0f;
                        dir.z = dir.z * 70.0f;
                        camera->pos.x = camera->pos.x + dir.x;
                        camera->pos.y = camera->pos.y + dir.y;
                        camera->pos.z = camera->pos.z + dir.z;
                        K_FldFrame_CtlRotate(gFldUnitsPc[i].resrc->collisCtlTask, &axis, ((FldUnitData*)gFldUnitsPc[i].placement)->facing);
                        K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &camera->pos);
                        break;
                    case 3:
                        dir = camera->at;
                        RwV3dNormalize(&dir, &dir);
                        dir.x = -dir.x;
                        dir.y = -dir.y;
                        dir.z = -dir.z;
                        dir.x = dir.x * 150.0f;
                        dir.y = dir.y * 150.0f;
                        dir.z = dir.z * 150.0f;
                        camera->pos.x = camera->pos.x + dir.x;
                        camera->pos.y = camera->pos.y + dir.y;
                        camera->pos.z = camera->pos.z + dir.z;
                        K_FldFrame_CtlRotate(gFldUnitsPc[i].resrc->collisCtlTask, &axis, ((FldUnitData*)gFldUnitsPc[i].placement)->facing);
                        K_FldFrame_CtlSetPosition(gFldUnitsPc[i].resrc->collisCtlTask, &camera->pos);
                        break;
                    }
                }
                K_Scene_IsDarkHourField();
            }
            if (i != 0)
            {
                gFldUnitsPc[i].moverTask = K_FldFrame_CreateCollisMoverTask(NULL, gFldUnitsPc[i].resrc);
                gFldUnitsPc[i].thinkTask = Y_Misc_CreateNpcThinkProcTask(NULL, (s8)i, &gFldUnitsPc[i]);
            }
            gFldUnitsPc[i].badstatTask = K_FldUnit_CreateBadstatCtlTask(NULL, &gFldUnitsPc[i]);
            RwMatrixUpdate(mdlGetMatrix(gFldUnitsPc[i].mdl));
            SceneDraw_SetResVisibleChecked(gFldUnitsPc[i].resrc->base.resTypeId, 1);
            K_FldFrame_CtlSetFlags(gFldUnitsPc[i].resrc->collisCtlTask, COLLISCTL_FLAG_GROUNDSNAP);
        }
    }
    if ((gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING) || K_Scene_IsRandomDungeonFloor() == 1)
    {
        Y_Misc_SetFollowerFormation(Y_FOLLOWER_FORMATION_GATHER);
    }
    else
    {
        Y_Misc_SetFollowerFormation(Y_FOLLOWER_FORMATION_SINGLE_FILE);
    }
    if (K_FldDungeon_GetFloorEffect() == FLDDUNGEON_FLOOR_EFFECT_PARTY_SPLIT)
    {
        Y_Misc_SetFollowersPausedExcept(0, 1);
    }
    RwMatrixDestroy(camera);
    return 1;
}
#pragma pop
#pragma opt_loop_invariants off
/* Takes a free enemy slot, creates the DatUnitEc for the encounter id (low half of the word), sets scale from the
 * member count and enemyKind from the mode (high half: 1 -> 1, or 5 in the Thebel boss field, 2 -> 2, 4 -> 3), starts
 * the symbol model, copies the spawn record, computes the grid cell and the mean level (1000 for kind 3) and counts
 * the unit. */
// FUN_001CF940
FldUnit* K_FldUnit_CreateEnemy(u32 encounter, FldUnitData* spawn)
{
    FldUnit* units;
    FldUnit* unit;
    FldUnit* curr;
    u16 members;
    s32 i;
    s32 id;
    s32 mode;
    char message[256];
    u32 index;
    u32 total;
    u32 count;

    unit = NULL;
    i = 0;
    units = gFldUnitsEc;
    for (; i < FLDUNIT_EC_MAX; i++)
    {
        curr = &units[i];
        if (curr->genusBase == NULL)
        {
            unit = curr;
            break;
        }
    }
    if (unit == NULL)
    {
        return NULL;
    }
    id = (u16)encounter;
    unit->genusBase = &datUnitCreateEc(id)->base;
    unit->encount = &gEncountTbl[id];
    unit->charId = 0;
    members = unit->genusBase->count;
    if (members > 3)
    {
        unit->scaleIdx = 3;
    }
    else if (members > 1)
    {
        unit->scaleIdx = 2;
    }
    else if (members == 1)
    {
        unit->scaleIdx = 1;
    }
    mode = (u16)(encounter >> 16);
    switch (mode)
    {
    case FLDENCOUNT_KIND_NORMAL:
        if (gMtScene->fldMajorId == FLD_MAJOR_THEBEL_BOSS && gMtScene->fldMinorId == 1)
        {
            unit->enemyKind = FLDENEMY_KIND_THEBEL_BOSS_FIELD;
        }
        else
        {
            unit->enemyKind = FLDENEMY_KIND_NORMAL;
        }
        break;
    case FLDENCOUNT_KIND_CRIMSON:
        unit->enemyKind = FLDENEMY_KIND_CRIMSON;
        break;
    case FLDENCOUNT_KIND_GOLD:
        unit->enemyKind = FLDENEMY_KIND_GOLD;
        break;
    default:
        sprintf(message, "encount(0x%X)", encounter);
        K_AbortStub(message, "k_unit.c", 0x430);
        break;
    }
    unit->mdl = mdlCreateAndResolvePath(MODEL_TYPE_ENEMYSYMBOL, mode, MDL_READASYNC);
    unit->data = *spawn;
    unit->placement = &unit->data;
    unit->xGrid = (400.0f + spawn->spawnPos.x) / 800.0f;
    unit->zGrid = (400.0f + spawn->spawnPos.z) / 800.0f;
    index = 0;
    total = 0;
    count = unit->genusBase->count;
    for (; index < count; index++)
    {
        const DatUnit* member = fldGetMember(unit, index);
        total += member->level;
    }
    unit->aiLevel = total / (u16)count;
    if (unit->enemyKind == FLDENEMY_KIND_GOLD)
    {
        unit->aiLevel = 1000;
    }
    gFldUnitsEcCount++;
    return unit;
}

/* Creates the Reaper as enemy unit kind 4 (encounter BTLENCOUNT_REAPER, symbol model 3, level 1000) at the given
 * position unless enemy spawning is off or no slot is free. */
// FUN_001cfc50
FldUnit* K_FldUnit_CreateReaper(u32 unused, const RwV3d* spawnPos)
{
    FldUnit* units;
    FldUnit* curr;
    FldUnit* unit;
    s32 i;

    unit = NULL;
    i = 0;
    units = gFldUnitsEc;
    for (; i < FLDUNIT_EC_MAX; i++)
    {
        curr = &units[i];
        if (curr->genusBase == NULL)
        {
            unit = curr;
            break;
        }
    }

    if (datGetFlag(FLG_FIELD_ENEMY_SPAWN_OFF) == true)
    {
        return NULL;
    }
    else if (unit == NULL)
    {
        return NULL;
    }

    unit->genusBase = (DatUnitGenusBase*)datUnitCreateEc(BTLENCOUNT_REAPER);
    unit->encount = &gEncountTbl[BTLENCOUNT_REAPER];
    unit->enemyKind = FLDENEMY_KIND_REAPER;
    unit->scaleIdx = 0;
    unit->charId = 0;
    unit->mdl = mdlCreateAndResolvePath(MODEL_TYPE_ENEMYSYMBOL, 3, MDL_READASYNC);
    unit->data.spawnPos = *spawnPos;
    unit->placement = &unit->data;
    unit->xGrid = (spawnPos->x + 400.0f) / 800.0f;
    unit->zGrid = (spawnPos->z + 400.0f) / 800.0f;
    unit->aiLevel = 1000;

    gFldUnitsEcCount++;

    return unit;
}

/* Finishes one enemy unit once its model has streamed in: creates its model resource, scale, position and facing,
 * collision radius 35, base model, mover and think tasks, the material animation (kind 2) and the weak-enemy icon;
 * returns 1 when the unit is done or empty. */
// FUN_001CFDD0
u32 K_FldUnit_SetupEcUnit(u32 index)
{
    RwV3d axis = {0.0f, 1.0f, 0.0f};
    FldUnit* unit;
    RwV3d scale;
    RwFrame* frame;
    u16 resourceId;

    unit = &gFldUnitsEc[index];
    if (unit->genusBase == NULL)
    {
        return 1;
    }
    if (unit->resrc != NULL)
    {
        return 1;
    }
    if (mdlStreamRead(unit->mdl) == 0)
    {
        return 0;
    }

    resourceId = MT_Scene_CreateResModelChar((u16)(index + 100), 0, unit->mdl);
    unit->resrc = (ResrcModelChar*)MT_Scene_GetRes(resourceId);
    mdlAnimSet(unit->mdl, 0, 0, 0x10, 1);
    mdlScale(unit->mdl, &gFldUnitScales[unit->scaleIdx], rwCOMBINEPOSTCONCAT);
    RwMatrixUpdate(mdlGetMatrix(unit->mdl));
    K_FldFrame_CtlRotate(unit->resrc->collisCtlTask, &axis, ((FldUnitData*)unit->placement)->facing);
    K_FldFrame_CtlSetPosition(unit->resrc->collisCtlTask, &((FldUnitData*)unit->placement)->spawnPos);
    SceneDraw_SetResVisibleChecked(unit->resrc->base.resTypeId, 1);
    K_FldFrame_CtlSetFlags(unit->resrc->collisCtlTask, COLLISCTL_FLAG_GROUNDSNAP);
    K_FldFrame_CtlSetSphereCollisRadius(unit->resrc->collisCtlTask, 35.0f);
    unit->resrc->baseMdl = (Model*)mdlClone(gFldBaseMdl);
    scale.z = K_FldFrame_CtlGetSphereCollisRadius(unit->resrc->collisCtlTask);
    scale.y = scale.z;
    scale.x = scale.z;
    mdlScale(unit->resrc->baseMdl, &scale, rwCOMBINEPOSTCONCAT);
    frame = mdlGetClumpFrame(unit->mdl);
    func_004cb420(frame, mdlGetClumpFrame(unit->resrc->baseMdl));
    mdlUpdate(unit->resrc->baseMdl);
    unit->moverTask = K_FldFrame_CreateCollisMoverTask(NULL, unit->resrc);
    unit->thinkTask = (KwlnTask*)Y_StParts_CreateEneThinkProcTask(0, (s32)(s8)index);
    if (unit->enemyKind == FLDENEMY_KIND_CRIMSON)
    {
        unit->materialAnimTask = (KwlnTask*)K_FldUnit_CreateEnemyMaterialAnimTask(NULL, unit->resrc->mdl);
    }
    if (K_FldEvent_WillEnemyEngage(unit) == 0)
    {
        unit->iconTask = (KwlnTask*)K_Support_CreateFieldIconDrawTask(0, 5, 0x1058);
        K_Support_SetFieldIconModel(unit->iconTask, unit->mdl);
        K_Support_SetFieldIconVisible(unit->iconTask, 1);
    }
    return 1;
}

// FUN_001D00B0
u32 K_FldUnit_SetupAllEcUnits(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        if (K_FldUnit_SetupEcUnit((u32)i) == false)
        {
            return false;
        }
    }
    return true;
}

/* Destroys a field unit: its DatUnit genus, scene resource, model (delayed free), think / mover / icon / material /
 * bad-status tasks and script memory, clears the slot and refiles the event grid. */
// FUN_001d0110
void K_FldUnit_Destroy(FldUnit* unit)
{
    if (unit->genusBase == NULL)
    {
        return;
    }

    datUnitDestroyGenus(unit->genusBase);

    if (unit->resrc != NULL)
    {
        MT_Scene_DestroyRes(unit->resrc->base.resTypeId);
    }

    if (unit->mdl != NULL)
    {
        if (unit->charId == 0 || unit->freeModelOnDestroy == 1)
        {
            K_Misc_CreateDelayMdlFreeTask(unit->mdl);
        }
    }

    if (unit->thinkTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(unit->thinkTask);
    }
    if (unit->moverTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(unit->moverTask);
    }
    if (unit->scrMemory != NULL)
    {
        RwFree(unit->scrMemory);
    }
    if (unit->iconTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(unit->iconTask);
    }
    if (unit->materialAnimTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(unit->materialAnimTask);
    }
    if (unit->badstatTask != NULL)
    {
        kwlnTaskDestroyWithHierarchy(unit->badstatTask);
    }

    unit->genusBase = NULL;
    unit->mdl = NULL;
    unit->resrc = NULL;
    unit->thinkTask = NULL;
    unit->moverTask = NULL;
    unit->scrMemory = NULL;
    unit->iconTask = NULL;
    unit->materialAnimTask = NULL;
    unit->badstatTask = NULL;

    if (unit->enemyKind != FLDENEMY_KIND_NONE)
    {
        gFldUnitsEcCount--;
    }

    memset(&unit->savedState, 0, sizeof(unit->savedState));
    K_FldUnit_RebuildEventGrid();
}

// FUN_001d0270
void K_FldUnit_SuspendThinkTasks(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        FldUnit* unit = &gFldUnitsPc[i];

        if (unit->thinkTask != NULL)
        {
            kwlnTaskEnableFlags(unit->thinkTask, KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_SELF);
        }
    }
    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        FldUnit* unit = &gFldUnitsEc[i];

        if (unit->thinkTask != NULL)
        {
            kwlnTaskEnableFlags(unit->thinkTask, KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_SELF);
        }
    }
}

// FUN_001d0330
void K_FldUnit_DestroyAllPc(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        K_FldUnit_Destroy(&gFldUnitsPc[i]);
    }
}

// FUN_001d0390
void K_FldUnit_DestroyAllEc(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        K_FldUnit_Destroy(&gFldUnitsEc[i]);
    }
}

/* Places the field party: the hero, then each party member (field script loaded for all but the hero), every unit
 * holding the spawn marker `charId` names (resource type 14); an empty party slot drops its cached model.
 * measured: K_FldUnit_CreatePcUnits 96 -> 0 edit instructions with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
/* Creates the field party: the hero first, then each party member slot (their field script request, revive of a dead
 * member when flag FLG_FIELD_REVIVE_DEAD_PC is set), every unit holding the spawn marker named by entryId; alone in
 * the Velvet Room and the hero-alone fields it drops the members' cached models instead. */
// FUN_001d03f0
void K_FldUnit_CreatePcUnits(u16 entryId)
{
    ResrcVecParam* marker;
    s32 i;
    u16 id;
    s32 j;
    s16 pcId;
    FldUnit* unit;

    marker = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_14);
    if (marker != NULL || entryId != 0xFFFF)
    {
        while (marker != NULL)
        {
            if ((marker->base.resTypeId & 0x3FF) == entryId)
            {
                break;
            }
            marker = (ResrcVecParam*)marker->base.next;
        }
    }

    unit = K_FldUnit_FindFreePc();
    if (unit != NULL)
    {
        unit->genusBase = &datUnitCreatePc(PC_HERO)->base;
        unit->mdl = K_FldUnit_LoadPcModel(1);
        unit->charId = 1;
        unit->freeModelOnDestroy = 0;
        unit->aiLevel = datPersonaGetLevelByPcId(PC_HERO);
        unit->lastLevel = datGetLevel(PC_HERO);
        unit->iconTask = (KwlnTask*)K_Support_CreateFieldIconDrawTask(0, 0, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11);
        unit->placement = marker;
    }

    if (K_Scene_IsHeroAloneField() == 1 || (gMtScene->fldMajorId == FLD_MAJOR_PAULOWNIA_MALL && gMtScene->fldMinorId == FLD_MINOR_PAULOWNIA_MALL_VELVET_ROOM))
    {
        for (i = 0; i < 3; i++)
        {
            if (gFldUnitsPcMdl[i + 1].mdl != NULL)
            {
                mdlDestroy(gFldUnitsPcMdl[i + 1].mdl);
                gFldUnitsPcMdl[i + 1].mdl = NULL;
                gFldUnitsPcMdl[i + 1].type = 0;
                gFldUnitsPcMdl[i + 1].id = 0;
            }
        }
        return;
    }

    for (j = 0; j < 3; j++)
    {
        pcId = datGetPartyId(j);
        if (pcId > 0)
        {
            if ((datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_DEAD) && datGetFlag(FLG_FIELD_REVIVE_DEAD_PC) == 1)
            {
                datSetHp(pcId, 1);
                datClearBadStatus(pcId, UNIT_BADSTATUS_DEAD);
            }
            unit = K_FldUnit_FindFreePc();
            if (unit != NULL)
            {
                id = pcId;
                unit->genusBase = &datUnitCreatePc(id)->base;
                unit->mdl = K_FldUnit_LoadPcModel(id);
                unit->charId = id;
                unit->freeModelOnDestroy = 0;
                unit->aiLevel = datPersonaGetLevelByPcId(id);
                if (id == 1)
                {
                    unit->lastLevel = datGetLevel(id);
                    unit->iconTask = (KwlnTask*)K_Support_CreateFieldIconDrawTask(0, 0, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11);
                }
                else
                {
                    unit->scrCdvd = H_Cdvd_Request(sFldPartyScriptPaths[id], HCDVD_FILENORMAL);
                }
                unit->placement = marker;
            }
        }
        else
        {
            if (gFldUnitsPcMdl[j + 1].mdl != NULL)
            {
                mdlDestroy(gFldUnitsPcMdl[j + 1].mdl);
                gFldUnitsPcMdl[j + 1].mdl = NULL;
                gFldUnitsPcMdl[j + 1].type = 0;
                gFldUnitsPcMdl[j + 1].id = 0;
            }
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop




/* Returns 0 when enemy spawning is off or on the non-floor majors 20..28 / 40..48 with a minor; otherwise creates
 * enemy units (K_FldUnit_CreateEnemy) from picked encounters at free spawn markers (K_FldUnit_PickEnemySpawnMarker)
 * and returns how many. */
// FUN_001d0720
s32 K_FldUnit_SpawnEnemies(s32 targetCount)
{
    FldUnitData* entry;
    s32 spawned;
    MtScene* scene;
    s32 major;

    spawned = 0;
    if (datGetFlag(FLG_FIELD_ENEMY_SPAWN_OFF) == true)
    {
        return 0;
    }
    scene = gMtScene;
    major = scene->fldMajorId;
    if (((major >= 20 && major <= 28) || (major >= 40 && major <= 48)) && scene->fldMinorId != 0)
    {
        return 0;
    }

    while ((entry = K_FldUnit_PickEnemySpawnMarker(spawned, targetCount)) != NULL)
    {
        MtScene* map = gMtScene;
        u16 floor = K_FldDungeon_GetCurrentFloor();
        u32 encounter = K_Encount_PickEnemyEncounter((u16)map->fldMajorId, (u16)map->fldMinorId, floor);
        if (gMtScene->fldMajorId == FLD_MAJOR_THEBEL_BOSS && gMtScene->fldMinorId == 1)
        {
            encounter = (spawned + 0x1d2) | 0x10000;
        }
        if ((u16)encounter == 0xffff)
        {
            K_Assert("k_unit.c", 0x57c);
            encounter = 1;
        }
        K_FldUnit_CreateEnemy(encounter, entry);
        spawned++;
    }
    return spawned;
}

/* Picks the encounter spawn marker (resource type 15). In a dungeon: the marker farthest from the spawned encounters
 * that is clear of every active PC and encounter by `range` (the first clear one when none is spawned yet), only while
 * fewer than `targetCount` are out; elsewhere the `ordinal`-th marker.
 * measured: K_FldUnit_PickEnemySpawnMarker 88 -> 0 edit instructions with opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
/* Picks the next type-15 marker: on a generated floor the one that keeps >= 1500 / 2000 units from every active party
 * unit and is farthest from the enemies already out (only while fewer than targetCount are alive), elsewhere the
 * ordinal-th marker. */
// FUN_001d0880
FldUnitData* K_FldUnit_PickEnemySpawnMarker(s32 ordinal, s32 targetCount)
{
    ResrcVecParam* entry;
    ResrcVecParam* marker;
    ResrcVecParam* prevBest;
    ResrcVecParam* best;
    f32 range;
    f32 bestDist;
    f32 prevDist;
    f32 dist;
    u32 mode;
    u32 i;
    s32 n;
    RwV3d pos;
    RwV3d diff;

    entry = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_15);
    best = NULL;
    K_FldDungeon_GetCurrentFloor();
    range = 2000.0f;
    mode = K_FldDungeon_GetFloorEffect();
    switch (mode)
    {
    case FLDDUNGEON_FLOOR_EFFECT_MORE_SHADOWS:
    case FLDDUNGEON_FLOOR_EFFECT_GOLD_SHADOWS:
        range = 1500.0f;
        break;
    }

    if (K_Scene_IsRandomDungeonFloor() == 1)
    {
        if (K_FldUnit_GetEnemyCount() < targetCount)
        {
            bestDist = 1.17549435e-38f;
            marker = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_15);
            while (marker != NULL)
            {
                pos = marker->vec100;
                for (i = 0; i < FLDUNIT_PC_MAX; i++)
                {
                    if (K_FldUnit_IsPcActive(i))
                    {
                        diff.x = pos.x - mdlGetMatrix(gFldUnitsPc[i].mdl)->pos.x;
                        diff.y = pos.y - mdlGetMatrix(gFldUnitsPc[i].mdl)->pos.y;
                        diff.z = pos.z - mdlGetMatrix(gFldUnitsPc[i].mdl)->pos.z;
                        if (RwV3dLength(&diff) < range)
                        {
                            break;
                        }
                    }
                }
                if (i < FLDUNIT_PC_MAX)
                {
                    marker = (ResrcVecParam*)marker->base.next;
                    continue;
                }
                if (K_FldUnit_GetEnemyCount() == 0)
                {
                    return (FldUnitData*)marker;
                }
                prevDist = bestDist;
                prevBest = best;
                for (i = 0; i < FLDUNIT_EC_MAX; i++)
                {
                    if (gFldUnitsEc[i].genusBase != NULL)
                    {
                        diff.x = pos.x - ((FldUnitData*)gFldUnitsEc[i].placement)->spawnPos.x;
                        diff.y = pos.y - ((FldUnitData*)gFldUnitsEc[i].placement)->spawnPos.y;
                        diff.z = pos.z - ((FldUnitData*)gFldUnitsEc[i].placement)->spawnPos.z;
                        dist = RwV3dLength(&diff);
                        if (dist > bestDist)
                        {
                            bestDist = dist;
                            best = marker;
                        }
                        if (dist < range)
                        {
                            bestDist = prevDist;
                            best = prevBest;
                            break;
                        }
                    }
                }
                marker = (ResrcVecParam*)marker->base.next;
            }
        }
    }
    else
    {
        for (n = 0; entry != NULL; n++)
        {
            if (n == ordinal)
            {
                best = entry;
                break;
            }
            entry = (ResrcVecParam*)entry->base.next;
        }
    }
    return (FldUnitData*)best;
}
#pragma opt_loop_invariants reset
#pragma pop

/* On a generated floor chooses `count` type-15 markers into three output records, each the marker with the largest
 * summed distance from the hero and the ones already chosen (assert when there are fewer markers than count). */
// FUN_001d0bc0
void K_FldUnit_PickPartySpawnMarkers(ResrcVecParam* output, u32 count)
{
    f32 distance;
    ResrcVecParam* chosen;
    RwV3d nodePos;
    ResrcVecParam* node;
    u32 k;
    u32 j;
    ResrcVecParam* selected;
    u32 i;
    RwV3d delta;
    f32 bestDistance;
    ResrcVecParam* node2;

    node = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_15);
    i = 0;
    memset(output, 0, 3 * sizeof(ResrcVecParam));
    if (K_Scene_IsRandomDungeonFloor() == 1)
    {
        while (node != NULL)
        {
            i++;
            node = (ResrcVecParam*)node->base.next;
        }
        if (i < count)
        {
            K_Assert(__FILE__, 0x60d);
        }
        for (k = 0; k < count; k++)
        {
            bestDistance = 1.1754944e-38f;
            node2 = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_15);
            selected = &output[k];
            while (node2 != NULL)
            {
                nodePos = node2->vec100;
                delta.x = nodePos.x - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.x;
                delta.y = nodePos.y - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.y;
                delta.z = nodePos.z - mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.z;
                distance = RwV3dLength(&delta);
                for (j = 0; j < k; j++)
                {
                    chosen = &output[j];
                    delta.x = nodePos.x - chosen->vec100.x;
                    delta.y = nodePos.y - chosen->vec100.y;
                    delta.z = nodePos.z - chosen->vec100.z;
                    distance += RwV3dLength(&delta);
                }
                if (distance > bestDistance)
                {
                    bestDistance = distance;
                    *selected = *node2;
                }
                node2 = (ResrcVecParam*)node2->base.next;
            }
        }
    }
}

// FUN_001d0e40
s32 K_FldUnit_GetEnemyCount(void)
{
    return gFldUnitsEcCount;
}

/* Recreates the party units' field models, resources and collision after a battle or a floor load (slot 0 only in a
 * dungeon). Every access is a direct gFldUnitsPc[i] subscript: retail forms each address afresh per group (a record-pointer
 * local folds the charId read onto it). The else call passes 1, the compare constant already in $a0.
 * measured: opt_loop_invariants on, K_FldUnit_RestorePcUnits 70 -> 0 edit instructions. */
#pragma opt_loop_invariants on
/* Recreates the party units' scene resources after a battle or floor load (from slot 1, or from the hero in a
 * dungeon): model resource, saved matrix, collision flags and radius (60 for the hero, 35 otherwise), base model,
 * animation, mover and think tasks and the bad-status task. */
// FUN_001d0e50
void K_FldUnit_RestorePcUnits(s32 isDungeon)
{
    u16 resourceId;
    RwV3d light;
    s32 i;

    for (i = isDungeon ? 0 : 1; i < FLDUNIT_PC_MAX; i++)
    {
        if (gFldUnitsPc[i].genusBase != NULL)
        {
            resourceId = MT_Scene_CreateResModelChar((u16)i, 1, gFldUnitsPc[i].mdl);
            gFldUnitsPc[i].resrc = (ResrcModelChar*)MT_Scene_GetRes(resourceId);
            *mdlGetMatrix(gFldUnitsPc[i].mdl) = gFldUnitsPc[i].matBeforeBtl;
            RwMatrixUpdate(mdlGetMatrix(gFldUnitsPc[i].mdl));
            SceneDraw_SetResVisibleChecked(gFldUnitsPc[i].resrc->base.resTypeId, 1);
            K_FldFrame_CtlSetFlags(gFldUnitsPc[i].resrc->collisCtlTask, COLLISCTL_FLAG_GROUNDSNAP);
            K_FldFrame_UpdateCollisGrid(gFldUnitsPc[i].resrc->collisCtlTask);
            if (i == 0)
            {
                K_FldFrame_CtlSetSphereCollisRadius(gFldUnitsPc[i].resrc->collisCtlTask, 60.0f);
            }
            else
            {
                K_FldFrame_CtlSetSphereCollisRadius(gFldUnitsPc[i].resrc->collisCtlTask, 35.0f);
            }
            gFldUnitsPc[i].resrc->baseMdl = (Model*)mdlClone(gFldBaseMdl);
            light.z = K_FldFrame_CtlGetSphereCollisRadius(gFldUnitsPc[i].resrc->collisCtlTask);
            light.y = light.z;
            light.x = light.z;
            mdlScale(gFldUnitsPc[i].resrc->baseMdl, &light, rwCOMBINEPOSTCONCAT);
            func_004cb420(mdlGetClumpFrame(gFldUnitsPc[i].mdl), mdlGetClumpFrame(gFldUnitsPc[i].resrc->baseMdl));
            mdlUpdate(gFldUnitsPc[i].resrc->baseMdl);
            if (datUnitIsGenusDefeated(gFldUnitsPc[i].genusBase) == 0)
            {
                mdlAnimSet(gFldUnitsPc[i].mdl, 0, (s16)K_Support_GetIdleAnimId(gFldUnitsPc[i].charId), 0, 1);
            }
            if (i != 0)
            {
                gFldUnitsPc[i].moverTask = K_FldFrame_CreateCollisMoverTask(NULL, gFldUnitsPc[i].resrc);
                gFldUnitsPc[i].thinkTask = Y_Misc_CreateNpcThinkProcTask(NULL, i, &gFldUnitsPc[i]);
            }
            gFldUnitsPc[i].badstatTask = (KwlnTask*)K_FldUnit_CreateBadstatCtlTask(0, &gFldUnitsPc[i]);
            if (i == 0)
            {
                gFldUnitsPc[i].iconTask = (KwlnTask*)K_Support_CreateFieldIconDrawTask(0, 0, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11);
            }
        }
    }
    if (K_Scene_IsRandomDungeonFloor() == 1)
    {
        Y_Misc_SetFollowerFormation(Y_FOLLOWER_FORMATION_GATHER);
    }
    else
    {
        Y_Misc_SetFollowerFormation(Y_FOLLOWER_FORMATION_SINGLE_FILE);
    }
}
#pragma opt_loop_invariants off

/* Starts loading the symbol model of every enemy unit by its enemyKind (kinds 1 / 5 model 1, 2 model 2, 4 model 3, 3
 * model 4). */
// FUN_001d11b0
void K_FldUnit_CreateEcModels(void)
{
    s32 i;
    s32 kind;
    FldUnit* unit;

    i = 0;
    while (i < FLDUNIT_EC_MAX)
    {
        unit = &gFldUnitsEc[i];
        if (unit->genusBase != NULL)
        {
            kind = unit->enemyKind;
            switch (kind)
            {
                case FLDENEMY_KIND_THEBEL_BOSS_FIELD:
                case FLDENEMY_KIND_NORMAL:
                    unit->mdl = (Model*)mdlCreateAndResolvePath(MODEL_TYPE_ENEMYSYMBOL, 1, 0);
                    break;
                case FLDENEMY_KIND_CRIMSON:
                    unit->mdl = (Model*)mdlCreateAndResolvePath(MODEL_TYPE_ENEMYSYMBOL, 2, 0);
                    break;
                case FLDENEMY_KIND_REAPER:
                    unit->mdl = (Model*)mdlCreateAndResolvePath(MODEL_TYPE_ENEMYSYMBOL, 3, 0);
                    break;
                case FLDENEMY_KIND_GOLD:
                    unit->mdl = (Model*)mdlCreateAndResolvePath(MODEL_TYPE_ENEMYSYMBOL, 4, 0);
                    break;
            }
        }
        i++;
    }
}

// FUN_001d12d0
u32 K_FldUnit_AreAllEcModelsStreamed(void)
{
    s32 i;
    FldUnit* unit;

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        unit = &gFldUnitsEc[i];
        if (unit->genusBase != NULL && mdlStreamRead(unit->mdl) == 0)
        {
            return 0;
        }
    }
    return 1;
}

/* Removing this worsens K_FldUnit_RestoreEcUnits (nd448 -> nd516) - measured W161. */
#pragma opt_loop_invariants on
/* Recreates the enemy units' scene resources after a battle: model resource, scale, saved matrix, collision, base
 * model, mover and think tasks, the material animation for kind 2 and the weak-enemy icon, then refiles the event
 * grid. */
// FUN_001d1360
void K_FldUnit_RestoreEcUnits(void)
{
    s32 i;
    u16 resourceId;
    ResrcModelChar** resource;
    FldUnit* unit;
    Model** model;
    KwlnTask** taskSlot;
    RwV3d light;

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        unit = &gFldUnitsEc[i];
        if (unit->genusBase != NULL)
        {
            model = &unit->mdl;
            resourceId = MT_Scene_CreateResModelChar((u16)(i + 100), 0, unit->mdl);
            resource = &unit->resrc;
            *resource = (ResrcModelChar*)MT_Scene_GetRes(resourceId);
            mdlScale(*model, &gFldUnitScales[unit->scaleIdx], rwCOMBINEPOSTCONCAT);
            *mdlGetMatrix(*model) = unit->matBeforeBtl;
            RwMatrixUpdate(mdlGetMatrix(*model));
            SceneDraw_SetResVisibleChecked((*resource)->base.resTypeId, 1);
            K_FldFrame_CtlSetFlags((*resource)->collisCtlTask, COLLISCTL_FLAG_GROUNDSNAP);
            K_FldFrame_UpdateCollisGrid((*resource)->collisCtlTask);
            K_FldFrame_CtlSetSphereCollisRadius((*resource)->collisCtlTask, 35.0f);
            (*resource)->baseMdl = (Model*)mdlClone(gFldBaseMdl);
            light.z = K_FldFrame_CtlGetSphereCollisRadius((*resource)->collisCtlTask);
            light.y = light.z;
            light.x = light.z;
            mdlScale((*resource)->baseMdl, &light, rwCOMBINEPOSTCONCAT);
            func_004cb420(mdlGetClumpFrame(*model),
                          mdlGetClumpFrame((*resource)->baseMdl));
            mdlUpdate((*resource)->baseMdl);
            unit->moverTask = K_FldFrame_CreateCollisMoverTask(NULL, *resource);
            unit->thinkTask = (KwlnTask*)Y_StParts_CreateEneThinkProcTask(0, (s32)(s8)i);
            if (unit->enemyKind == FLDENEMY_KIND_CRIMSON)
            {
                taskSlot = &unit->materialAnimTask;
                if (unit->materialAnimTask == NULL)
                {
                    *taskSlot = (KwlnTask*)K_FldUnit_CreateEnemyMaterialAnimTask(
                        NULL, (*resource)->mdl);
                }
            }
            if (K_FldEvent_WillEnemyEngage(unit) == 0)
            {
                gFldUnitsEc[i].iconTask =
                    (KwlnTask*)K_Support_CreateFieldIconDrawTask(0, 5, 0x1058);
                K_Support_SetFieldIconModel(gFldUnitsEc[i].iconTask, *model);
                K_Support_SetFieldIconVisible(gFldUnitsEc[i].iconTask, 1);
            }
        }
    }
    K_FldUnit_RebuildEventGrid();
}
#pragma opt_loop_invariants off
/* Releases one unit's scene resource: saves its model matrix (matBeforeBtl), frees the resource, optionally destroys
 * the model, and destroys its think, mover, material animation, bad-status and icon tasks. */
// FUN_001d1640
void K_FldUnit_ReleaseSceneRes(FldUnit* unit, s32 destroyModel)
{
    u32 valid;

    valid = unit->genusBase != NULL;
    if (valid != 0)
    {
        valid = unit->resrc != NULL;
    }
    if (valid != 0)
    {
        unit->matBeforeBtl = *mdlGetMatrix(unit->mdl);
        MT_Scene_DestroyRes(unit->resrc->base.resTypeId);
        unit->resrc = NULL;
        if (unit->mdl != NULL && destroyModel == 1)
        {
            mdlDestroy(unit->mdl);
            unit->mdl = NULL;
        }
        if (unit->thinkTask != NULL) { kwlnTaskDestroyWithHierarchy(unit->thinkTask); unit->thinkTask = NULL; }
        if (unit->moverTask != NULL) { kwlnTaskDestroyWithHierarchy(unit->moverTask); unit->moverTask = NULL; }
        if (unit->materialAnimTask != NULL) { kwlnTaskDestroyWithHierarchy(unit->materialAnimTask); unit->materialAnimTask = NULL; }
        if (unit->badstatTask != NULL) { kwlnTaskDestroyWithHierarchy(unit->badstatTask); unit->badstatTask = NULL; }
        if (unit->iconTask != NULL) { kwlnTaskDestroyWithHierarchy(unit->iconTask); unit->iconTask = NULL; }
    }
    }

// FUN_001d1780
void K_FldUnit_ReleasePcSceneRes(s32 includeHero)
{
    s32 i;

    for (i = includeHero ? 0 : 1; i < FLDUNIT_PC_MAX; i++)
    {
        K_FldUnit_ReleaseSceneRes(&gFldUnitsPc[i], 0);
    }
}

// FUN_001d17f0
void K_FldUnit_ReleaseEcSceneRes(s32 destroyModel)
{
    s32 i;

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        K_FldUnit_ReleaseSceneRes(&gFldUnitsEc[i], destroyModel);
    }
}

#pragma push
/* measured: K_FldUnit_SetPcShadowsPaused 0 edit instructions with opt_loop_invariants on, 23 without (the unit base is formed once per scan) */
#pragma opt_loop_invariants on
// FUN_001d1860
void K_FldUnit_SetPcShadowsPaused(u32 value)
{
    s32 i;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i) == 1)
        {
            K_FldShadow_SetRenderTexPaused(gFldUnitsPc[i].resrc->renderTexShadowTask, value);
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop


#pragma push
/* measured: K_FldUnit_HidePcModels 0 edit instructions with opt_loop_invariants on, 22 without (the unit base is formed once per scan, as in k_battle.c 001d9310) */
#pragma opt_loop_invariants on
// FUN_001d1910
void K_FldUnit_HidePcModels(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i) == 1)
        {
            K_Misc_CreateRmdFadeTask(0, gFldUnitsPc[i].mdl, 0, 1);
            gFldUnitsPc[i].markerTask = 0;
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop
#pragma push
/* measured: K_FldUnit_ShowPcModels 0 edit instructions with opt_loop_invariants on, 20 without (the unit base is formed once per scan, as in k_battle.c 001d9310) */
#pragma opt_loop_invariants on
// FUN_001d19d0
void K_FldUnit_ShowPcModels(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i) == 1)
        {
            gFldUnitsPc[i].markerTask = 0;
            K_Misc_CreateRmdFadeTask(0, gFldUnitsPc[i].mdl, 0xff, 1);
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

#pragma push
/* measured: K_FldUnit_ArePcMarkerTasksDone 0 edit instructions with opt_loop_invariants on, 21 without (the unit base is formed once per scan) */
#pragma opt_loop_invariants on
/* 1 unless an active party unit still has a live task in markerTask; finished markers are cleared. */
// Provisional name: no nonzero PC-side assignment identifies a marker
// FUN_001d1a90
u32 K_FldUnit_ArePcMarkerTasksDone(void)
{
    s32 i;
    KwlnTask* markerValue;
    KwlnTask** marker;
    u32 result;

    result = 1;
    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i) == 1)
        {
            marker = &gFldUnitsPc[i].markerTask;
            markerValue = *marker;
            if (markerValue == 0)
            {
                continue;
            }
            if (kwlnTaskExists(markerValue) == 1)
            {
                result = 0;
            }
            else
            {
                *marker = 0;
            }
        }
    }
    return result;
}
#pragma opt_loop_invariants reset
#pragma pop
#pragma push
/* measured: K_FldUnit_HideEcModels 0 edit instructions with opt_loop_invariants on, 20 without (the unit base is formed once per scan, as in k_battle.c 001d9310) */
#pragma opt_loop_invariants on
// FUN_001d1b60
void K_FldUnit_HideEcModels(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        if (K_FldUnit_IsEcActive(i) == 1)
        {
            gFldUnitsEc[i].markerTask = 0;
            K_Misc_CreateRmdFadeTask(0, gFldUnitsEc[i].mdl, 0, 1);
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

#pragma push
/* measured: K_FldUnit_ShowEcModels 0 edit instructions with opt_loop_invariants on, 20 without (the unit base is formed once per scan, as in k_battle.c 001d9310) */
#pragma opt_loop_invariants on
// FUN_001d1c20
void K_FldUnit_ShowEcModels(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        if (K_FldUnit_IsEcActive(i) == 1)
        {
            gFldUnitsEc[i].markerTask = 0;
            K_Misc_CreateRmdFadeTask(0, gFldUnitsEc[i].mdl, 0xff, 1);
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

#pragma push
/* measured: K_FldUnit_AreEcMarkerTasksDone 0 edit instructions with opt_loop_invariants on, 21 without (the unit base is formed once per scan) */
#pragma opt_loop_invariants on
/* The same for the enemy units. */
// Provisional name: enemy polling does not establish marker task identity
// FUN_001d1ce0
u32 K_FldUnit_AreEcMarkerTasksDone(void)
{
    s32 i;
    KwlnTask* markerValue;
    KwlnTask** marker;
    u32 result;

    result = 1;
    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        if (K_FldUnit_IsEcActive(i) == 1)
        {
            marker = &gFldUnitsEc[i].markerTask;
            markerValue = *marker;
            if (markerValue != 0)
            {
                if (kwlnTaskExists(markerValue) == 1)
                {
                    result = 0;
                }
                else
                {
                    *marker = 0;
                }
            }
        }
    }
    return result;
}
#pragma opt_loop_invariants reset
#pragma pop

/* Creates the model resource of a treasure object from Field.dungeonModels[variant] at its spawn marker with a shadow
 * model and the grid cell's resource link, shows it and counts it in gFldObjectCount. */
// FUN_001d1db0
void K_FldObject_CreateModel(FldObject* object, const ResrcVecParam* source, u32 resourceId)
{
    const RwV3d axis = {0.0f, 1.0f, 0.0f};
    const RwV3d shadowScale = {30.0f, 30.0f, 30.0f};
    ResrcModelFld* resource;
    s32 variant;
    s32 cellX;
    s32 cellZ;

    if (object != NULL)
    {
        variant = (object->work->flags & 1) != 0;
        object->resTypeId = MT_Scene_CreateResModelFld(
            resourceId, mdlClone(K_Field_Get()->dungeonModels[variant]));
        resource = (ResrcModelFld*)MT_Scene_GetRes(object->resTypeId);
        mdlSetEffectLayer(resource->mdl, MDL_EFFECT_LAYER_FRONT);
        mdlRotate(resource->mdl, &axis, source->value10c, rwCOMBINEPOSTCONCAT);
        mdlTranslate(resource->mdl, &source->vec100, rwCOMBINEPOSTCONCAT);
        resource->shadowMdl = mdlClone(gFldBaseMdl);
        mdlRotate(resource->shadowMdl, &axis, source->value10c, rwCOMBINEPOSTCONCAT);
        mdlScale(resource->shadowMdl, &shadowScale, rwCOMBINEPOSTCONCAT);
        mdlTranslate(resource->shadowMdl, &source->vec100, rwCOMBINEPOSTCONCAT);
        object->shadowMdl = resource->shadowMdl;
        mdlUpdate(object->shadowMdl);
        cellX = (s32)((400.0f + source->vec100.x) / 800.0f);
        cellZ = (s32)((400.0f + source->vec100.z) / 800.0f);
        resource->cellResource = MT_Scene_GetRes(K_Field_Get()->dungeonCells[cellZ][cellX].resourceId);
        SceneDraw_SetResVisible(object->resTypeId, 1);
        gFldObjectCount++;
    }
}

// FUN_001d1fa0
void K_FldObject_PlaceFloorObjects(void)
{
    /* retail views (config/retail_view_allowlist.txt): this unit takes the area as a halfword and uses the results as a word / a halfword pointer. */
    extern u32 K_Encount_GetFloorObjectCount(u32 major, u32 minor, u16 area);
    extern u16* K_Encount_PickWeightedObjectEntry(u32 major, u32 minor, u16 area);
    u32 area;
    FldObject* candidate;
    u16 spawnId;
    s32 slot;
    ResrcVecParam* spawn;
    u32 count;
    s32 index;
    FldObject* object;
    FldObjectWork* work;
    FldObject* base;

    area = K_FldDungeon_GetCurrentFloor();
    memset(gFldObjects, 0, sizeof(gFldObjects));
    gFldObjectCount = 0;
    /* Retail reads these two fields mostly as words (lw 00177DE4, 00177DF0) and in a few functions as halfwords (lhu 001B16B8, 001B16BC):
     * the u16 casts are those halfword reads, not a steer. */
    count = K_Encount_GetFloorObjectCount((u16)gMtScene->fldMajorId, (u16)gMtScene->fldMinorId, area);
    switch (K_FldDungeon_GetFloorEffect())
    {
        case FLDDUNGEON_FLOOR_EFFECT_NONE:
        case FLDDUNGEON_FLOOR_EFFECT_MORE_SHADOWS:
            break;
        case FLDDUNGEON_FLOOR_EFFECT_NO_SHADOWS:
            count = 10;
            break;
        case FLDDUNGEON_FLOOR_EFFECT_GOLD_SHADOWS:
        case FLDDUNGEON_FLOOR_EFFECT_PARTY_SPLIT:
            break;
    }
    if (count == 0)
    {
        return;
    }
    index = 0;
    while ((spawn = K_FldObject_PickSpawnMarker(index, count)) != NULL)
    {
        work = (FldObjectWork*)K_Encount_PickWeightedObjectEntry((u16)gMtScene->fldMajorId, (u16)gMtScene->fldMinorId, area);
        if (work == NULL)
        {
            K_Assert("k_unit.c", 0x85c);
        }
        object = NULL;
        slot = 0;
        base = gFldObjects;
        while (slot < 0x20)
        {
            candidate = &base[slot];
            if (candidate->active == 0)
            {
                object = candidate;
                break;
            }
            slot++;
        }
        object->active = 1;
        object->work = work;
        object->spawn = *spawn;
        K_FldObject_CreateModel(object, spawn, 0x3fe - index);
        spawnId = work->type;
        if (spawnId < KEYITEM_FIRST)
        {
            if (spawnId >= ITEM_FIRST)
            {
                datCreateEquipmentRolled(spawnId, &object->equipment);
            }
            else
            {
                if (work->equipmentEffectOverride == 0)
                {
                    datCreateEquipmentRolled(spawnId, &object->equipment);
                }
                else
                {
                    datCreateEquipmentWithRank(spawnId, 2, work->equipmentEffectOverride, &object->equipment);
                }
            }
        }
        index++;
    }
}

// FUN_001d2210
void K_FldObject_RecreateModels(void)
{
    s32 i;
    FldObject* object;

    for (i = 0; i < 0x20; i++)
    {
        object = &gFldObjects[i];
        if (object->active != 0)
        {
            K_FldObject_CreateModel(object, &object->spawn, object->resTypeId & 0x3ff);
        }
    }
    K_FldUnit_RebuildEventGrid();
}

// FUN_001d22a0
void K_FldObject_Destroy(FldObject* object)
{
    MT_Scene_DestroyRes(object->resTypeId);
    memset(object, 0, 0x0c);
    gFldObjectCount--;
    K_FldUnit_RebuildEventGrid();
}

enum { FLD_DUNGEON_TELEPORT_PLACED = 1, FLDOBJECT_MAX = 32 };

/* Measured: K_FldObject_PickSpawnMarker nd 559 -> 0 with lifetimes for the nested scans. */
#pragma push
#pragma opt_lifetimes on
// FUN_001d2300
ResrcVecParam* K_FldObject_PickSpawnMarker(s32 ordinal, s32 maxCount)
{
    ResrcVecParam* marker;
    ResrcVecParam* selected;
    RwV3d position;
    RwV3d delta;
    f32 bestDistance;
    f32 sumDistance;
    s32 i;
    s32 rejected;
    const f32 minimumDistance = 1.17549435e-38f; /* smallest normal float */

    marker = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_16);
    selected = NULL;
    K_FldDungeon_GetCurrentFloor();
    if (K_Scene_IsRandomDungeonFloor() == 1)
    {
        if (gFldObjectCount < maxCount)
        {
            bestDistance = minimumDistance;
            while (marker != NULL)
            {
                position = marker->vec100;
                delta.x = position.x - mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.x;
                delta.y = position.y - mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.y;
                delta.z = position.z - mdlGetMatrix(gFldUnitsPc[FLDUNIT_PC_HERO].mdl)->pos.z;
                if (RwV3dLength(&delta) < 500.0f)
                {
                    marker = (ResrcVecParam*)marker->base.next;
                    continue;
                }
                if (gFldDungeonTeleport.state == FLD_DUNGEON_TELEPORT_PLACED)
                {
                    delta.x = position.x - gFldDungeonTeleport.spawn.vec100.x;
                    delta.y = position.y - gFldDungeonTeleport.spawn.vec100.y;
                    delta.z = position.z - gFldDungeonTeleport.spawn.vec100.z;
                    if (RwV3dLength(&delta) < 500.0f)
                    {
                        marker = (ResrcVecParam*)marker->base.next;
                        continue;
                    }
                }
                if (gFldObjectCount == 0)
                {
                    return marker;
                }
                sumDistance = minimumDistance;
                rejected = false;
                for (i = 0; i < FLDOBJECT_MAX; i++)
                {
                    const FldObject* object = &gFldObjects[i];
                    if (object->active != 0)
                    {
                        f32 distance;
                        delta.x = position.x - object->spawn.vec100.x;
                        delta.y = position.y - object->spawn.vec100.y;
                        delta.z = position.z - object->spawn.vec100.z;
                        distance = RwV3dLength(&delta);
                        if (distance < 100.0f)
                        {
                            rejected = true;
                            break;
                        }
                        sumDistance += distance;
                    }
                }
                if (rejected == true)
                {
                    marker = (ResrcVecParam*)marker->base.next;
                    continue;
                }
                if (sumDistance > bestDistance)
                {
                    bestDistance = sumDistance;
                    selected = marker;
                }
                marker = (ResrcVecParam*)marker->base.next;
            }
        }
    }
    else
    {
        for (i = 0; marker != NULL; i++)
        {
            if (i == ordinal)
            {
                selected = marker;
                break;
            }
            marker = (ResrcVecParam*)marker->base.next;
        }
    }
    return selected;
}

#pragma pop

/* Decides (RpRandom() % 100 < Field.teleportChance, 100 on boss floors) whether a teleport pad appears and picks a
 * type-17 marker >= 500 units from the hero (state 1) or none (state 2); state 1 creates the pad model resource, its
 * shadow and cell link. */
// FUN_001d2610
void K_FldDungeon_PlaceTeleportPad(void)
{
    s32 tries;
    s32 count;
    ResrcVecParam* marker;
    ResrcVecParam* node;
    ResrcModelFld* resource;
    u32 roll;
    s32 n;
    u16 resId;
    s32 cellX;
    s32 cellZ;
    RwV3d diff;

    if (K_Scene_IsRandomDungeonFloor() == 0 && K_Scene_IsBossFloor() == 0)
    {
        return;
    }
    if (gFldDungeonTeleport.state == 0)
    {
        if (K_Scene_IsBossFloor() == 1)
        {
            K_Field_Get()->teleportChance = 100;
        }
        roll = RpRandom() % 100;
        if (roll < K_Field_Get()->teleportChance)
        {
            count = 0;
            for (node = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_17); node != NULL;
                 node = (ResrcVecParam*)node->base.next)
            {
                count++;
            }
            for (tries = 0; gFldDungeonTeleport.state == 0; tries++)
            {
                if (count > 0)
                {
                    count = RpRandom() % count;
                    marker = (ResrcVecParam*)MT_Scene_GetResListHead(RESRC_TYPE_17);
                    for (n = 0; n != count; n++)
                    {
                        marker = (ResrcVecParam*)marker->base.next;
                    }
                    diff.x = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.x - marker->vec100.x;
                    diff.y = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.y - marker->vec100.y;
                    diff.z = mdlGetMatrix(gFldUnitsPc[0].mdl)->pos.z - marker->vec100.z;
                    if (RwV3dLength(&diff) > 500.0f)
                    {
                        gFldDungeonTeleport.spawn = *marker;
                        gFldDungeonTeleport.state = 1;
                    }
                }
                else
                {
                    gFldDungeonTeleport.state = 2;
                }
                if (tries > 10)
                {
                    gFldDungeonTeleport.state = 2;
                }
            }
        }
        else
        {
            gFldDungeonTeleport.state = 2;
        }
    }
    if (gFldDungeonTeleport.state == 1)
    {
        RwV3d axis = {0.0f, 1.0f, 0.0f};
        RwV3d shadowScale = {50.0f, 50.0f, 50.0f};

        resId = MT_Scene_CreateResModelFld(0x3FF, mdlClone(gDungeonTpMdl));
        resource = (ResrcModelFld*)MT_Scene_GetRes(resId);
        mdlRotate(resource->mdl, &axis, gFldDungeonTeleport.spawn.value10c, rwCOMBINEPOSTCONCAT);
        mdlTranslate(resource->mdl, &gFldDungeonTeleport.spawn.vec100, rwCOMBINEPOSTCONCAT);
        resource->shadowMdl = mdlClone(gFldBaseMdl);
        mdlRotate(resource->shadowMdl, &axis, gFldDungeonTeleport.spawn.value10c, rwCOMBINEPOSTCONCAT);
        mdlScale(resource->shadowMdl, &shadowScale, rwCOMBINEPOSTCONCAT);
        mdlTranslate(resource->shadowMdl, &gFldDungeonTeleport.spawn.vec100, rwCOMBINEPOSTCONCAT);
        gFldDungeonTeleport.shadowMdl = resource->shadowMdl;
        mdlUpdate(gFldDungeonTeleport.shadowMdl);
        cellX = (s32)((400.0f + gFldDungeonTeleport.spawn.vec100.x) / 800.0f);
        cellZ = (s32)((400.0f + gFldDungeonTeleport.spawn.vec100.z) / 800.0f);
        resource->cellResource = MT_Scene_GetRes(K_Field_Get()->dungeonCells[cellZ][cellX].resourceId);
        SceneDraw_SetResVisible(resId, 1);
    }
}


/* Event grid column or row (4 x 4 cells of 3200 units) of a world coordinate into `cell`; 0 outside a dungeon. */
#define FLDUNIT_EVENT_GRID(cell, value)                                         do                                                                          {                                                                               (cell) = 0;                                                                 if (K_Scene_IsRandomDungeonFloor() != 0)                                                {                                                                               (cell) = (s32)((s32)(400.0f + (value)) / 800.0f) / 4;                   }                                                                       } while (0)

/* Files every encounter unit, pickup object and the teleport into the 4 x 4 event grid cells their 3 x 3 footprint
 * touches (the Reaper into every cell); outside a dungeon everything goes into cell [0][0].
 * A unit or object is filed at most once per cell: the scan of its footprint stops at the first hit and continues with
 * the next unit (nextUnit) or object (nextObject). Retail branches from the store straight to that loop's increment
 * (0x001D2CE8 -> 0x001D2D1C, 0x001D2ED4 -> 0x001D2F14), a two-level continue; b210 does not thread jumps, and a flag in
 * the loop conditions (49 edit instructions) or a break plus a re-test of the column counter (27 / 38) adds code.
 * Each pass has its own counters (retail colours them per pass); the Reaper pass zeroes i before count, as the
 * while loop of K_FldUnit_CreateEcModels.
 * measured: K_FldUnit_RebuildEventGrid 246 -> 36 edit instructions with opt_loop_invariants on, 355 -> 36 with opt_lifetimes on. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_001d2a10
void K_FldUnit_RebuildEventGrid(void)
{
    FldUnit* unit;
    FldObject* object;
    s32 z;
    s32 x;
    s32 i;
    s32 a;
    s32 count;
    f32 step;
    RwV3d pos;

    memset(&gFldEventUnitGrid, 0, sizeof(gFldEventUnitGrid));
    if (gMtScene->fldMajorId == FLD_MAJOR_NONE)
    {
        return;
    }
    if (K_Scene_IsRandomDungeonFloor() != 0)
    {
        for (z = 0; z < 4; z++)
        {
            for (x = 0; x < 4; x++)
            {
                count = 0;
                for (i = 0; i < FLDUNIT_EC_MAX; i++)
                {
                    s32 b;
                    s32 cx;
                    s32 cz;

                    unit = &gFldUnitsEc[i];
                    if (unit->genusBase != NULL && unit->enemyKind != FLDENEMY_KIND_REAPER)
                    {
                        step = gUnitRadiusTable[unit->enemyKind].radius;
                        if (unit->enemyKind == FLDENEMY_KIND_GOLD)
                        {
                            step *= 3.0f;
                        }
                        else
                        {
                            step *= 2.0f;
                        }
                        for (a = 0; a < 3; a++)
                        {
                            pos = mdlGetMatrix(unit->mdl)->pos;
                            pos.x -= step;
                            pos.z += -step + step * a;
                            b = 0;
                            while (b < 3)
                            {
                                FLDUNIT_EVENT_GRID(cx, pos.x);
                                FLDUNIT_EVENT_GRID(cz, pos.z);
                                if (cx == x && cz == z)
                                {
                                    if (count >= 24)
                                    {
                                        K_Assert("k_unit.c", 0x9b3);
                                    }
                                    gFldEventUnitGrid.cells[z][x].units[count] = unit;
                                    count++;
                                    goto nextUnit; /* direct jump: retail 0x001D2CE8 -> 0x001D2D1C; b210 does not thread (tools/jump_thread_lab.py); structured forms measured: a filed flag in both loop conditions 49, break plus a re-test of the column counter 27 */
                                }
                                b++;
                                pos.x += step;
                            }
                        }
                    }
                nextUnit:;
                }
                count = 0;
                for (i = 0; i < 32; i++)
                {
                    s32 cx;
                    s32 cz;
                    s32 b;

                    object = &gFldObjects[i];
                    if (object->active != 0)
                    {
                        step = 80.0f;
                        for (a = 0; a < 3; a++)
                        {
                            pos = object->spawn.vec100;
                            pos.x -= step;
                            pos.z += -step + step * a;
                            b = 0;
                            while (b < 3)
                            {
                                FLDUNIT_EVENT_GRID(cx, pos.x);
                                FLDUNIT_EVENT_GRID(cz, pos.z);
                                if (cx == x && cz == z)
                                {
                                    if (count >= 24)
                                    {
                                        K_Assert("k_unit.c", 0x9d0);
                                    }
                                    gFldEventUnitGrid.cells[z][x].entries[count] = object;
                                    count++;
                                    goto nextObject; /* direct jump: retail 0x001D2ED4 -> 0x001D2F14; b210 does not thread (tools/jump_thread_lab.py); structured forms measured: a filed flag 49 (unit pass), break plus a re-test of the column counter 38 */
                                }
                                b++;
                                pos.x += step;
                            }
                        }
                    }
                nextObject:;
                }
                if (gFldDungeonTeleport.state == 1)
                {
                    s32 cx;
                    s32 cz;

                    FLDUNIT_EVENT_GRID(cx, gFldDungeonTeleport.spawn.vec100.x);
                    FLDUNIT_EVENT_GRID(cz, gFldDungeonTeleport.spawn.vec100.z);
                    if (cx == x && cz == z)
                    {
                        gFldEventUnitGrid.cells[z][x].teleport = &gFldDungeonTeleport;
                    }
                }
            }
        }
        for (z = 0; z < 4; z++)
        {
            for (x = 0; x < 4; x++)
            {
                i = 0;
                count = 0;
                while (i < FLDUNIT_EC_MAX)
                {
                    unit = &gFldUnitsEc[i];
                    if (unit->genusBase != NULL && unit->enemyKind == FLDENEMY_KIND_REAPER)
                    {
                        while (gFldEventUnitGrid.cells[z][x].units[count] != NULL)
                        {
                            count++;
                        }
                        gFldEventUnitGrid.cells[z][x].units[count] = unit;
                        break;
                    }
                    i++;
                }
            }
        }
    }
    else
    {
        {
            s32 slot;
            s32 filed;

            filed = 0;
            for (slot = 0; slot < FLDUNIT_EC_MAX; slot++)
            {
                unit = &gFldUnitsEc[slot];
                if (unit->genusBase != NULL)
                {
                    if (filed >= 24)
                    {
                        K_Assert("k_unit.c", 0xa47);
                    }
                    gFldEventUnitGrid.cells[0][0].units[filed] = unit;
                    filed++;
                }
            }
        }
        {
            s32 slot;
            s32 filed;

            filed = 0;
            for (slot = 0; slot < 32; slot++)
            {
                object = &gFldObjects[slot];
                if (object->active == 1)
                {
                    if (filed >= 24)
                    {
                        K_Assert("k_unit.c", 0xa52);
                    }
                    gFldEventUnitGrid.cells[0][0].entries[filed] = object;
                    filed++;
                }
            }
        }
        if (gFldDungeonTeleport.state == 1)
        {
            gFldEventUnitGrid.cells[0][0].teleport = &gFldDungeonTeleport;
        }
    }
}
#pragma pop

/* Advances the model load of every encounter unit (K_FldUnit_SetupEcUnit); 1 once all are in place. K_FldUnit_UpdateEnemyPopSchedulerTask expands it:
 * retail materialises the 0/1 result in $v0 and tests it after the loop. */
static inline s32 K_FldUnit_LoadEcModels(void)
{
    s32 i;

    for (i = 0; i < FLDUNIT_EC_MAX; i++)
    {
        if (K_FldUnit_SetupEcUnit(i) == 0)
        {
            return 0;
        }
    }
    return 1;
}

/* Encounter spawner task: places the floor's encounters (state 0), streams their models in (1), then tops them up
 * and sends the Reaper once the floor's time limit runs out (2).
 * measured: K_FldUnit_UpdateEnemyPopSchedulerTask 83 -> 0 edit instructions with opt_loop_invariants on (opt_lifetimes not needed). */
#pragma push
#pragma opt_loop_invariants on
/* Update of the enemy-pop scheduler ('Reaper countdown') task. State 0 sets the time limit (occupied cells x 10
 * seconds), clears the enemy count, spawns the floor's enemies (count doubled and capped at 18 for the floor effects
 * 1 / 3, none for 2; the limit is shortened to 2 s per occupied cell for effects 1 / 2 / 3) ; state 1 waits for their
 * models to load and refiles the event grid; state 2 refills to the floor's minimum and, once elapsed / 30 passes the
 * limit, attempts to create the Reaper (FLG_REAPER_TIMED_SPAWN_ATTEMPTED; the creator can return NULL). Returns early in the Kyoto hot spring or while paused / halted. */
// FUN_001d32a0
void* K_FldUnit_UpdateEnemyPopSchedulerTask(KwlnTask* task)
{
    FldReaperWork* work = (FldReaperWork*)task->workData;
    s32 z;
    s32 x;
    s32 count;
    u32 available;

    if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
    {
        return NULL;
    }
    if (work->paused == 1)
    {
        return NULL;
    }
    if (work->halted == 1)
    {
        return NULL;
    }
    switch (work->state)
    {
    case 0:
        if (K_Scene_IsRandomDungeonFloor() == 1)
        {
            z = 0;
            count = 0;
            for (; z < 16; z++)
            {
                for (x = 0; x < 16; x++)
                {
                    if (K_Field_Get()->dungeonCells[z][x].occupied == 1)
                    {
                        count++;
                    }
                }
            }
            work->limit = count * 10;
        }
        gFldUnitsEcCount = 0;
        available = K_Encount_GetFloorEnemyCount(gMtScene->fldMajorId, gMtScene->fldMinorId, K_FldDungeon_GetCurrentFloor());
        switch (K_FldDungeon_GetFloorEffect())
        {
        case FLDDUNGEON_FLOOR_EFFECT_NONE:
            break;
        case FLDDUNGEON_FLOOR_EFFECT_MORE_SHADOWS:
            available *= 2;
            if (available > 18)
            {
                available = 18;
            }
            K_FldUnit_ShortenReaperLimit(task, 2);
            break;
        case FLDDUNGEON_FLOOR_EFFECT_NO_SHADOWS:
            available = 0;
            K_FldUnit_ShortenReaperLimit(task, 2);
            break;
        case FLDDUNGEON_FLOOR_EFFECT_GOLD_SHADOWS:
            available *= 2;
            if (available > 18)
            {
                available = 18;
            }
            K_FldUnit_ShortenReaperLimit(task, 2);
            break;
        case FLDDUNGEON_FLOOR_EFFECT_PARTY_SPLIT:
            break;
        }
        K_FldUnit_SpawnEnemies(available);
        work->state++;
        break;
    case 1:
        if (K_FldUnit_LoadEcModels())
        {
            K_FldUnit_RebuildEventGrid();
            work->state++;
        }
        break;
    case 2:
        available = K_Encount_GetFloorEnemyMinCount(gMtScene->fldMajorId, gMtScene->fldMinorId, K_FldDungeon_GetCurrentFloor());
        switch (K_FldDungeon_GetFloorEffect())
        {
        case FLDDUNGEON_FLOOR_EFFECT_NONE:
            break;
        case FLDDUNGEON_FLOOR_EFFECT_MORE_SHADOWS:
            available = 0;
            break;
        case FLDDUNGEON_FLOOR_EFFECT_NO_SHADOWS:
            available = 0;
            break;
        case FLDDUNGEON_FLOOR_EFFECT_GOLD_SHADOWS:
            available = 0;
            break;
        case FLDDUNGEON_FLOOR_EFFECT_PARTY_SPLIT:
            break;
        }
        if (gFldUnitsEcCount < available && K_FldUnit_SpawnEnemies(available) > 0)
        {
            work->state = 1;
        }
        if (work->limit < work->elapsed / 30 && work->limit != 0 && work->spawnAttempts == 0)
        {
            RwV3d pos = Y_StParts_FindReaperSpawnPos();

            K_FldUnit_CreateReaper(1, &pos);
            datSetFlag(FLG_REAPER_TIMED_SPAWN_ATTEMPTED, 1);
            work->spawnAttempts++;
            work->state = 1;
        }
        else
        {
            work->elapsed++;
        }
        break;
    }
    return NULL;
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_001d36c0
void K_FldUnit_DestroyEnemyPopSchedulerTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001d36f0
KwlnTask* K_FldUnit_CreateEnemyPopSchedulerTask(KwlnTask* parent)
{
    s32* work;
    KwlnTask* task;

    work = (s32*)RwCalloc(1, 0x18, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = (KwlnTask*)kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, sEnemyPopSchedulerTaskName,
                                    K_FldUnit_UpdateEnemyPopSchedulerTask, K_FldUnit_DestroyEnemyPopSchedulerTask, work);
    datSetFlag(FLG_REAPER_TIMED_SPAWN_ATTEMPTED, 0);
    return task;
}

// FUN_001d3790
u32 K_FldUnit_IsEnemyPopReady(KwlnTask* task)
{
    FldReaperWork* work;

    work = (FldReaperWork*)task->workData;
    if (gMtScene->fldMajorId == FLD_MAJOR_GODAIGO && gMtScene->fldMinorId == FLD_MINOR_GODAIGO_BIG_HOT_SPRING)
    {
        return 1;
    }
    if (work->state == 2)
    {
        return 1;
    }
    return 0;
}

// FUN_001d37f0
void K_FldUnit_SetEnemyPopPaused(KwlnTask* task, u32 value)
{
    if (task != NULL)
    {
        ((FldReaperWork*)task->workData)->paused = value;
    }
}

// FUN_001d3810
void K_FldUnit_SetEnemyPopHalted(KwlnTask* task, u32 value)
{
    if (task != NULL)
    {
        ((FldReaperWork*)task->workData)->halted = value;
    }
}

#pragma push
// FUN_001d3830
s32 K_FldUnit_GetReaperCountdownStage(KwlnTask* task)
{
    s32 remaining;
    s32 result;

    result = -1;
    if (((FldReaperWork*)task->workData)->limit == 0)
    {
        result = -1;
    }
    else
    {
        remaining = K_FldUnit_GetReaperSecondsRemaining(task);
        if (remaining == 0)
        {
            result = 2;
        }
        else if (remaining < 0x3c)
        {
            result = 1;
        }
    }
    return result;
}
#pragma pop

// FUN_001d38a0
s32 K_FldUnit_GetReaperSecondsRemaining(KwlnTask* task)
{
    FldReaperWork* work;
    s32 remaining;

    work = (FldReaperWork*)task->workData;
    remaining = work->limit;
    remaining -= (s32)(work->elapsed / 0x1e);
    return remaining < 0 ? 0 : remaining;
}

/* Measured: hoist the grid row index across the inner scan (nd 148 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Lowers FldReaperWork.limit to (occupied cells x multiplier) seconds when that is smaller (generated floors only). */
// FUN_001d38d0
void K_FldUnit_ShortenReaperLimit(KwlnTask* task, s32 multiplier)
{
    FldReaperWork* work;
    s32 i;
    s32 j;
    s32 count;
    u32 newLimit;

    work = (FldReaperWork*)task->workData;
    if (K_Scene_IsRandomDungeonFloor() == 1)
    {
        i = 0;
        count = 0;
        for (; i < 0x10; i++)
        {
            for (j = 0; j < 0x10; j++)
            {
                if (K_Field_Get()->dungeonCells[i][j].occupied == 1)
                {
                    count++;
                }
            }
        }
        newLimit = count * multiplier;
        if (newLimit < (u32)work->limit)
        {
            work->limit = newLimit;
        }
    }
}
#pragma pop

#pragma push
#pragma opt_propagation off
// FUN_001d39c0
void K_FldUnit_SummonReaperNow(KwlnTask* task)
{
    FldReaperWork* work;
    RwV3d spawnPos;
    RwV3d* spawnPosPtr;
    RwV3d position;
    f32 x;
    f32 y;
    f32 z;

    work = (FldReaperWork*)task->workData;
    position = Y_StParts_FindReaperSpawnPos();
    spawnPosPtr = &spawnPos;
    x = position.x;
    y = position.y;
    z = position.z;
    spawnPos.x = x;
    spawnPos.y = y;
    spawnPos.z = z;
    K_FldUnit_CreateReaper(1, spawnPosPtr);
    work->spawnAttempts++;
    work->state = 1;
}
#pragma pop

// FUN_001d3a30
void* K_FldUnit_UpdateEnemyMaterialAnimTask(KwlnTask* task)
{
    FldEnemyMaterialAnimWork* work;
    f32 phase;
    RwRGBA color;

    work = (FldEnemyMaterialAnimWork*)task->workData;
    phase = sinf(gPI2 * (f32)work->frame / 30.0f);
    color.r = (u8)(phase * 100.0f + 120.0f);
    color.g = (u8)(80.0f - phase * 30.0f);
    color.b = (u8)(phase * 40.0f + 120.0f);
    color.a = 0xff;
    work->frame++;
    if (work->frame > 0x1e) work->frame = 0;
    mdlSetColor(work->model, &color);
    return NULL;
}

// FUN_001d3c10
void K_FldUnit_DestroyEnemyMaterialAnimTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001d3c40
KwlnTask* K_FldUnit_CreateEnemyMaterialAnimTask(KwlnTask* parent, Model* model)
{
    FldEnemyMaterialAnimWork* work;
    KwlnTask* task;

    work = (FldEnemyMaterialAnimWork*)RwCalloc(1, 0x0c, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = (KwlnTask*)kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, sEnemyMaterialAnimTaskName,
                                    K_FldUnit_UpdateEnemyMaterialAnimTask, K_FldUnit_DestroyEnemyMaterialAnimTask, work);
    work->model = model;
    return task;
}

/* Status effect task of a party member: while the unit carries status 0x80 (outside two scenes) it shows the
 * effect over the model, tints it, and once the controller's requested-distance counter is strictly above the stored baseline + 0x960 (at most one tick
 * per update; the baseline is then replaced by the counter, discarding any excess) takes 1/20 of max HP (damage at least 1, HP clamped to at least 1);
 * otherwise it restores the colour and drops the effect. */
// FUN_001d3ce0
void* K_FldUnit_UpdateBadstatCtlTask(KwlnTask* task)
{
    FldUnitStatusWork* work = (FldUnitStatusWork*)task->workData;
    RwV3d pos;
    RwRGBA colors[2] = {{255, 255, 255, 255}, {255, 108, 228, 255}};
    u32 status;
    u32 now;
    u32 deadline;
    f32 maxHp;
    s32 damage;
    s32 finalDamage;
    s16 pcId;

    status = datGetBadStatusNoDown(work->unit->charId);
    if ((status & 0x80) != 0 &&
        !(gMtScene->fldMajorId == FLD_MAJOR_DUNGEON && gMtScene->fldMinorId == FLD_MINOR_DUNGEON_FIRST_FLOOR) &&
        !(gMtScene->fldMajorId == FLD_MAJOR_ABYSS_OF_TIME && gMtScene->fldMinorId == FLD_MINOR_ABYSS_OF_TIME_03))
    {
        if (work->effectShown == 0)
        {
            if (mdlGetHelperPosition(work->unit->mdl, 2, &pos) == 0)
            {
                pos = mdlGetMatrix(work->unit->mdl)->pos;
                pos.y += 200.0f;
            }
            work->effect = K_FldFrame_StartEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_MOUDOK], &pos);
            K_FldFrame_SetEplSlotStatus(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_MOUDOK], work->effect, MDL_EFFECT_LAYER_FRONT);
            work->poisonDistanceBaseline = K_FldFrame_CtlGetRequestedDistTotal(work->unit->resrc->collisCtlTask);
            work->effectShown = 1;
        }
        else
        {
            RwRGBA current;

            if (mdlGetHelperPosition(work->unit->mdl, 2, &pos) == 0)
            {
                pos = mdlGetMatrix(work->unit->mdl)->pos;
                pos.y += 200.0f;
            }
            deadline = work->poisonDistanceBaseline + 0x960;
            now = K_FldFrame_CtlGetRequestedDistTotal(work->unit->resrc->collisCtlTask);
            if (deadline < now)
            {
                maxHp = datGetMaxHp(work->unit->charId);
                damage = maxHp;
                damage /= 20.0f;
                if (damage < 1)
                {
                    damage = 1;
                }
                finalDamage = datGetHp(work->unit->charId) - damage;
                pcId = work->unit->charId;
                if (finalDamage < 1)
                {
                    finalDamage = 1;
                }
                datSetHp(pcId, finalDamage);
                work->poisonDistanceBaseline = K_FldFrame_CtlGetRequestedDistTotal(work->unit->resrc->collisCtlTask);
            }
            current = *mdlGetColor(work->unit->mdl);
            colors[1].a = current.a;
            mdlSetColor(work->unit->mdl, &colors[1]);
            K_FldFrame_SetEplSlotPosition(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_MOUDOK], work->effect, &pos);
        }
    }
    else
    {
        RwRGBA current;

        current = *mdlGetColor(work->unit->mdl);
        colors[0].a = current.a;
        mdlSetColor(work->unit->mdl, &colors[0]);
        if (work->effectShown == 1)
        {
            work->effectShown = 0;
            K_FldFrame_StopEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_MOUDOK], work->effect);
        }
    }
    return NULL;
}

// FUN_001d40b0
void K_FldUnit_DestroyBadstatCtlTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_001d40e0
KwlnTask* K_FldUnit_CreateBadstatCtlTask(KwlnTask* parent, FldUnit* unit)
{
    FldUnitStatusWork* work;
    KwlnTask* task;

    work = (FldUnitStatusWork*)RwCalloc(1, 0x14, 0x40000);
    if (work == NULL)
    {
        return NULL;
    }
    task = (KwlnTask*)kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "badstat CTL",
                                    K_FldUnit_UpdateBadstatCtlTask, K_FldUnit_DestroyBadstatCtlTask, work);
    work->unit = unit;
    return task;
}

#pragma push
/* measured: K_FldUnit_DestroyPcBadstatTasks 0 edit instructions with opt_loop_invariants on, 25 without (the same unit scan as K_FldUnit_HidePcModels) */
#pragma opt_loop_invariants on
/* For each active party unit: stops the bad-status effect slot when shown and destroys its bad-status task. */
// FUN_001d4180
void K_FldUnit_DestroyPcBadstatTasks(void)
{
    s32 i;
    FldUnitStatusWork* work;

    for (i = 0; i < FLDUNIT_PC_MAX; i++)
    {
        if (K_FldUnit_IsPcActive(i))
        {
            if (gFldUnitsPc[i].badstatTask != NULL)
            {
                work = (FldUnitStatusWork*)gFldUnitsPc[i].badstatTask->workData;
                if (work->effectShown == 1)
                {
                    work->effectShown = 0;
                    K_FldFrame_StopEplSlot(K_Field_Get()->battleEffectTasks[FLDBATTLEEFFECT_F_MOUDOK], work->effect);
                }
                if (gFldUnitsPc[i].badstatTask != NULL)
                {
                    kwlnTaskDestroyWithHierarchy(gFldUnitsPc[i].badstatTask);
                    gFldUnitsPc[i].badstatTask = NULL;
                }
            }
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_001d4290
void K_FldUnit_LoadEnemyTable(void)
{
    char path[128];
    HCdvd* object;

    if (datGetScenarioMode() == 0)
    {
        sprintf(path, sFieldTableEnemyBinPath);
    }
    else
    {
        sprintf(path, sFieldTableEnemyAegisBinPath);
    }
    if (H_Cdvd_FileExists(path) != 0)
    {
        object = (HCdvd*)H_Cdvd_Request(path, 0);
        H_Cdvd_ReadSync(object);
        gUnitRadiusTable = gFldEnemyTableBuffer.radius;
        memcpy(&gFldEnemyTableBuffer, object->request.fileMemory, object->request.fileSize);
        gFldWeaponTimings = (FldEventWeaponTiming*)&gUnitRadiusTable[6];
        H_Cdvd_Destroy(object);
    }
}

/* k_enemy.c is a second source file of this unit. */
#include "../src/Kosaka/Field/k_enemy.c"

