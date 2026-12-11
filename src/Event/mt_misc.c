#include "rw/rwcore.h"
#include "Kosaka/k_view.h"
#include "Kosaka/k_assert.h"
#include "g_flags.h"
#include "temporary.h"
#include "include_asm.h"
#include "rw/rwplcore.h"
#include "Event/mt_evtNode.h"
#include "Event/mt_motionInterp.h"
#include "Event/mt_miscTwinTypes.h"
#include "Event/mt_miscRandom.h"
#include "Event/mt_misc.h"
#include "Event/mt_evtMovie.h"
#include "Event/mt_evtDraw.h"
#include "Event/mt_evtMisc.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/primitive.h"
#include "Kernel/Kwln/kwln.h"
#include "Event/mt_evtCutin.h"
#include "h_maestro.h"
#include "Script/scrTraceCode.h"
#include "nmCmdList.h"
#include "Graphics/Effect/effMisc.h"
#include "Scene/mt_sceneFunc.h"
#include "Event/mt_evtIds.h"

/* ---- canonical prototypes for functions the parts define (build/protos.py) ---- */
u32 evtCutinGetSequenceValue(EvtEventWork* work, s32 subIndex, u16* outValue);
// Accessors of the task work data (dds3Process.h declares the dds3 wrappers; these two
// are the underlying Kwln helpers the event task callbacks go through).
void* dds3GetProcessWorkData(KwlnTask* task);

// Frame begin/end around the polygon-movie drawing (RwCameraBeginUpdate returns 1 while the
// frame target is available).

/* The cut-in slot helpers take a u16 resource id and either report or release it. */
extern s32 MT_Scene_GetRes(u16 resTypeId);
extern void MT_Scene_DestroyRes(u16 resTypeId);

// Real prototypes of the resource helpers the slot functions call.
/* Old-style width on purpose: retail passes the whole effect-parameter word; the u8 `mode` of the definition (mt_scene.c) adds an andi (mtMiscSetSlotRes nd 70). */
u16 MT_Scene_CreateResType06(u32 resId, const void* effectSource, u32 param);

// 12-byte entries of the koma manager's work (mtMiscShowKoma).
typedef struct MtMiscKomaEntry
{
    u32 state;      // 0x00: 0 idle, 1 and 2 playing
    u32 visible;    // 0x04: set when the entry has data
    KwlnTask* data; // 0x08
} MtMiscKomaEntry;

typedef struct MtMiscKomaTable
{
    MtMiscKomaEntry entries[3]; // 0x00
} MtMiscKomaTable;

// One entry of the event movie list (0x2c bytes).
typedef struct MtMiscMovieEntry
{
    s32 type;          // 0x00: 1 = owns a movie handle
    u8 pad_0004[0x24];   // 0x04
    struct HCdvd* handle; // 0x28
} MtMiscMovieEntry;

// Event movie list (400 bytes, freed by evtEffectTableRelease).
typedef struct MtMiscMovieList
{
    u8 pad_0000[4];                // 0x00
    s32 count;                   // 0x04
    u8 pad_0008[8];                // 0x08
    MtMiscMovieEntry entries[8]; // 0x10
    u8 pad_0170[0x20];            // 0x170
} MtMiscMovieList;





typedef int (*code)(...);
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern RwV4d sFunctionCurveDefaultX[]; // curve control points (unsized: retail uses lui)
extern RwV4d sFunctionCurveDefaultY[];
// Provisional name: the name word 'sFunctionCurveTexts' (role read from the readers; no string or table witness beyond record 0, and the count of records is unknown)
extern EvtCurveTextRecord sFunctionCurveTexts[]; // curve + three menu strings
extern RwIm2DVertex gEvtDebugQuad[5];
// Text of a float value slot.
extern u32 FUN_00530da0(f32 value);

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void mtMiscDrawDebugQuad(EvtEventWork* work);
void mtMiscDrawDebugAxes(EvtEventWork* work);
void mtMiscDrawDebugPath(EvtEventWork* work);
extern void func_004f2150(s32 primitiveType);
extern void func_004f1f80(void);
void mtMiscDrawCurvePreview(EvtEventWork* work);
s32 mtMiscStartKoma(s32 slot, s32 x, s32 y, s32 packA, s32 packB, s32 packC, s32 packD);


/* Region call-cast macros */


/* Region 0x390000-0x3CFFFF recovered prototypes */
void mtMiscEndKoma(int slot);
void mtMiscDestroyKomaSlot(s32 slot);
void mtMiscDestroyAllKomaSlots(void);




extern void FUN_0038a260(f32 depth, int width, int height, int unused, void *data, ...);
typedef struct {
  u32 state;
  u32 active;
  KwlnTask* handle;
} EvtEffectSlot;
typedef int (*code)(...);
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
typedef struct {

  u32 a;

  u32 b;

  u8 *p;

  u32 c;

  u32 d;

  u32 e;

  u32 f;

  u32 g;

} PolyMovieData;
typedef struct {

  u32 words[21];

} PolyMovieBlock;
extern PolyMovieData sDefaultPmd1Header;
extern PolyMovieBlock sDefaultPmd2Header;
extern PolyMovieData sDefaultPmd3Header;
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
void evtPMBuildHddFilePaths(int eventNo,int partNo,u8 *pm1Path,u8 *pm2Path,u8 *pm3Path);
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

#pragma opt_loop_invariants off
#pragma push
/* Removing this worsens mtMiscLerpMotionMatrix (nd25 -> nd245) - measured W161. */
#pragma opt_loop_invariants on
/* Linear blend of two EvtMotionMatrix (colour rows plus an angle row) at t, optionally disabled. */
// FUN_00394070
void mtMiscLerpMotionMatrix(s32 enable, f32 t, EvtMotionMatrix* from, EvtMotionMatrix* to, EvtMotionMatrix* out)
{
  s32 i;
  RwV3d fromAngles;
  RwV3d toAngles;
  RwV3d delta;
  RwV3d angles;

  if (out == NULL) {
    K_Assert("mt_evtPolygonMovie.c",0xb5);
  }
  if (enable == 0) {
    t = 0.0f;
  }
  if (from == NULL) {
    return;
  }
  if (to == NULL) {
    *out = *from;
  }
  else {
    for (i = 0; i < 4; i++) {
      out->rows[2][i] = t * (to->rows[2][i] - from->rows[2][i]) + from->rows[2][i];
    }
    for (i = 0; i < 4; i++) {
      out->rows[0][i] = t * (to->rows[0][i] - from->rows[0][i]) + from->rows[0][i];
    }
    fromAngles.x = from->rows[1][0];
    fromAngles.y = from->rows[1][1];
    fromAngles.z = from->rows[1][2];
    toAngles.x = to->rows[1][0];
    toAngles.y = to->rows[1][1];
    toAngles.z = to->rows[1][2];
    MT_Scene_GetAngleDelta(&fromAngles.x,&toAngles.x,&delta.x);
    angles.x = delta.x * t + from->rows[1][0];
    angles.y = delta.y * t + from->rows[1][1];
    angles.z = delta.z * t + from->rows[1][2];
    MT_Scene_WrapAngles(&angles);
    out->rows[1][0] = angles.x;
    out->rows[1][1] = angles.y;
    out->rows[1][2] = angles.z;
  }
  return;
}
#pragma pop
#pragma opt_loop_invariants reset

// FUN_00394270
EvtSceneSource* evtSceneSourceCreate(void)
{
    EvtSceneSource* movie;
    movie = evtAllocPooled(0x130,EVT_POOL_SCENE);
    if (movie == 0) {
        K_Assert("mt_evtPolygonMovie.c",0x421);
        return 0;
    }
    memset(movie,0,0x130);
    return movie;
}


/* measured: without opt_lifetimes on the binder is 223 edit instructions, without opt_loop_invariants on 28 (the P4 twin 0x28fc40 carries the same settings). */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Binds the section tables of the primary, secondary and overlay files of a polygon movie to its work block. */
// FUN_003942F0
EvtSceneSource* evtSceneSourceBind(EvtMessageWindow* messageWindow, EvtSceneSource* source, EvtMovieFile* pm1, EvtMovieFile* pm2, EvtMovieFile* pm3)
{
    s32 index;
    s32 slot;
    EvtMovieSection* section;
    EvtMovieSection* records;
    EvtCutinSequenceTable* table;

    if (pm1 == NULL) {
        K_Assert("mt_evtPolygonMovie.c", 0x449);
        return NULL;
    }
    source->unused0128 = 0;
    source->slots = evtAllocPooled(0x1fc, EVT_POOL_SCENE);
    if (source->slots == NULL) {
        K_Assert("mt_evtPolygonMovie.c", 0x45c);
    }
    for (slot = 0; slot < 0x7f; slot++) {
        source->slots[slot] = 0;
    }
    source->primary = pm1;
    source->primaryRecords = pm1->records;
    source->names = NULL;
    source->count1C = 0;
    source->pm1Section02 = NULL;
    source->pm1Section02Count = 0;
    source->pm1Section10 = NULL;
    source->pm1Section11 = NULL;
    source->pm1Section12 = NULL;
    source->entries = NULL;
    source->entryCount = 0;
    source->pm1Section09 = NULL;
    source->files = NULL;
    source->fileCount = 0;
    source->pm1Section08 = NULL;
    source->count50 = 0;
    source->message = NULL;
    source->nameRefs = NULL;
    source->nameCount = 0;
    source->pm1Section23 = NULL;
    source->cutinTable = NULL;
    for (index = 0; index < source->primary->recordCount; index++) {
        records = source->primaryRecords;
        section = &records[index];
        switch (section->code) {
        case 2:
            source->pm1Section02 = pm1->image + section->offset;
            source->pm1Section02Count = source->primaryRecords[index].count;
            break;
        case 10:
            source->pm1Section10 = pm1->image + section->offset;
            break;
        case 11:
            source->pm1Section11 = pm1->image + section->offset;
            break;
        case 12:
            source->pm1Section12 = pm1->image + section->offset;
            break;
        case EVT_PM1_SECTION_CUSTOM_ENTRIES:
            source->entries = (MtEvtCustomEntry*)(pm1->image + section->offset);
            source->entryCount = source->primaryRecords[index].count;
            break;
        case 9:
            source->pm1Section09 = pm1->image + section->offset;
            break;
        case EVT_PM1_SECTION_NODE_NAMES:
            source->names = (char (*)[0x20])(pm1->image + section->offset);
            source->count1C = source->primaryRecords[index].count;
            break;
        case EVT_PM1_SECTION_MESSAGE:
            source->message = (BmdHeader*)(pm1->image + section->offset);
            source->count50 = source->primaryRecords[index].count;
            break;
        case EVT_PM1_SECTION_FILES:
            source->files = (EvtSceneFile*)(pm1->image + section->offset);
            source->fileCount = source->primaryRecords[index].count;
            break;
        case 8:
            source->pm1Section08 = pm1->image + section->offset;
            break;
        case EVT_PM1_SECTION_NAME_REFS:
            source->nameRefs = (EvtSceneNameRef*)(pm1->image + section->offset);
            source->nameCount = source->primaryRecords[index].count;
            break;
        case 23:
            source->pm1Section23 = pm1->image + section->offset;
            break;
        case EVT_PM1_SECTION_CUTIN_TABLE:
            if (section->count != 0) {
                table = (EvtCutinSequenceTable*)(pm1->image + section->offset);
                source->cutinTable = table;
                table->entries = table->body;
                printf("!!!!!!!!!!! gaibu Ref Table found  =%x\n", source->cutinTable->word);
            }
            break;
        default:
            K_Assert("mt_evtPolygonMovie.c", 0x4c5);
            break;
        }
    }
    source->header = pm2;
    if (pm2 != NULL) {
        source->headerRecords = pm2->records;
    } else {
        source->headerRecords = NULL;
    }
    source->pm2Section01 = NULL;
    source->pm2Section01Count = 0;
    source->times = NULL;
    source->packedRecords = NULL;
    source->recordCount = 0;
    source->pm2Section05 = NULL;
    source->pm2Section05Count = 0;
    source->pathBlocks = NULL;
    source->countC0 = 0;
    source->pm2Section14 = NULL;
    source->pm2Section14Count = 0;
    source->pm2Section15 = NULL;
    source->pm2Section15Count = 0;
    source->pm2Section16 = NULL;
    source->pm2Section16Count = 0;
    source->pm2Section17 = NULL;
    source->pm2Section17Count = 0;
    source->pm2Section18 = NULL;
    source->pm2Section18Count = 0;
    source->pm2Section19 = NULL;
    source->pm2Section19Count = 0;
    source->pm2Section20 = NULL;
    source->pm2Section20Count = 0;
    source->keys = NULL;
    source->keyCount = 0;
    source->pm2Section24 = NULL;
    source->pm2Section24Count = 0;
    source->pm2Section25 = NULL;
    source->pm2Section25Count = 0;
    source->blocks = NULL;
    source->count68 = 0;
    if (pm2 == NULL) {
        return source;
    }
    printf("pm2 TypeTableCount=%d\n", source->header->recordCount);
    for (index = 0; index < source->header->recordCount; index++) {
        records = source->headerRecords;
        section = &records[index];
        switch (section->code) {
        case EVT_PM2_SECTION_INFO:
            source->times = (EvtSceneInfo*)(pm2->image + section->offset);
            break;
        case EVT_PM2_SECTION_RECORDS:
            if (source->header->format == EVT_MOVIE_FORMAT_PACKED) {
                source->packedRecords = (EvtScenePackedRecord*)(pm2->image + section->offset);
                source->records = NULL;
            } else {
                source->records = (EvtSceneRecord*)(pm2->image + section->offset);
                source->packedRecords = NULL;
            }
            source->recordCount = source->headerRecords[index].count;
            break;
        case 1:
            source->pm2Section01 = pm2->image + section->offset;
            source->pm2Section01Count = source->headerRecords[index].count;
            break;
        case 5:
            source->pm2Section05 = pm2->image + section->offset;
            source->pm2Section05Count = source->headerRecords[index].count;
            break;
        case EVT_PM2_SECTION_SLIGHT_BLOCKS:
            source->pathBlocks = (EvtBlock30*)(pm2->image + section->offset);
            source->countC0 = source->headerRecords[index].count;
            break;
        case 14:
            source->pm2Section14 = pm2->image + section->offset;
            source->pm2Section14Count = source->headerRecords[index].count;
            break;
        case 15:
            source->pm2Section15 = pm2->image + section->offset;
            source->pm2Section15Count = source->headerRecords[index].count;
            break;
        case 16:
            source->pm2Section16 = pm2->image + section->offset;
            source->pm2Section16Count = source->headerRecords[index].count;
            break;
        case 17:
            source->pm2Section17 = pm2->image + section->offset;
            source->pm2Section17Count = source->headerRecords[index].count;
            break;
        case 18:
            source->pm2Section18 = pm2->image + section->offset;
            source->pm2Section18Count = source->headerRecords[index].count;
            break;
        case 19:
            source->pm2Section19 = pm2->image + section->offset;
            source->pm2Section19Count = source->headerRecords[index].count;
            break;
        case 20:
            source->pm2Section20 = pm2->image + section->offset;
            source->pm2Section20Count = source->headerRecords[index].count;
            break;
        case 24:
            source->pm2Section24 = pm2->image + section->offset;
            source->pm2Section24Count = source->headerRecords[index].count;
            break;
        case EVT_PM2_SECTION_KEYS:
            source->keys = (EvtSceneKey*)(pm2->image + section->offset);
            source->keyCount = source->headerRecords[index].count;
            printf("object table set ok.\n");
            break;
        case 25:
            source->pm2Section25 = pm2->image + section->offset;
            source->pm2Section25Count = source->headerRecords[index].count;
            break;
        case EVT_PM2_SECTION_BEZIER_PATHS:
            source->blocks = (EvtBezierPath*)(pm2->image + section->offset);
            source->count68 = source->headerRecords[index].count;
            break;
        default:
            K_Assert("mt_evtPolygonMovie.c", 0x54f);
            break;
        }
    }
    source->times->options |= EVT_SCENE_OPTION_MESSAGE_WINDOW;
    if (source->times != NULL) {
        if (source->message != NULL && source->count50 > 0) {
            if ((source->times->options & EVT_SCENE_OPTION_MESSAGE_TYPE) != 0) {
                evtMessageWindowOpenType2(messageWindow, source->message);
                if ((source->times->options & EVT_SCENE_OPTION_MESSAGE_WINDOW) != 0) {
                    fclMiscCreatePopupWindow(source->message);
                }
            } else {
                evtMessageWindowOpenType0(messageWindow, source->message);
                if ((source->times->options & EVT_SCENE_OPTION_MESSAGE_WINDOW) != 0) {
                    fclMiscCreatePopupWindow(source->message);
                }
            }
        }
    }
    source->overlay = pm3;
    if (pm3 != NULL) {
        source->overlayRecords = pm3->records;
    } else {
        source->overlayRecords = NULL;
    }
    source->altRecords = NULL;
    source->altRecordCount = 0;
    if (pm3 == NULL) {
        return source;
    }
    for (index = 0; index < source->overlay->recordCount; index++) {
        records = source->overlayRecords;
        section = &records[index];
        switch (section->code) {
        case EVT_PM3_SECTION_RECORDS:
            source->altRecords = (EvtSceneRecord*)(pm3->image + section->offset);
            source->altRecordCount = source->overlayRecords[index].count;
            break;
        default:
            break;
        }
    }
    return source;
}
#pragma pop

// FUN_00394C30
void evtSceneSourceRelease(EvtSceneSource* source, EvtMessageWindow* messageWindow)
{
    s32* block;
    int isOpen;

    if (source != NULL) {
        block = source->slots;
        if (block != 0) {
            evtFreePooled(block, EVT_POOL_SCENE, 0x1fc);
        }
        isOpen = evtMessageWindowIsOpen(messageWindow);
        if (isOpen == 1) {
            evtMessageWindowClose(messageWindow);
            if ((source->times->options & EVT_SCENE_OPTION_MESSAGE_WINDOW) != 0) {
                fclDestroyMessage();
            }
        }
        evtFreePooled(source, EVT_POOL_SCENE, 0x130);
    }
    return;
}
// Provisional name: 'DefaultPm1': the stand-in PM1 table (copies the 0x20-byte default sDefaultPmd1Header into a pool block) used when an event has no PM1 file
// FUN_00394CE0
EvtMovieFile* evtPMCreateDefaultPm1(EvtMovieFile** outTable)
{
    EvtMovieFile* block;
    PolyMovieData defaults;
    defaults = sDefaultPmd1Header;
    block = evtAllocPooled(0x20,EVT_POOL_PM1);
    FUN_00521250(block,&defaults,0x20);
    *outTable = block;
    return block;
}

// Provisional name: 'DefaultPm2': same for PM2
// FUN_00394D60
EvtMovieFile* evtPMCreateDefaultPm2(EvtMovieFile** outTable)
{
    EvtMovieFile* block;
    PolyMovieBlock defaults;
    defaults = sDefaultPmd2Header;
    block = evtAllocPooled(0x54,EVT_POOL_PM2);
    FUN_00521250(block,&defaults,0x54);
    *outTable = block;
    return block;
}

// Provisional name: 'DefaultPm3': same for PM3
// FUN_00394DF0
EvtMovieFile* evtPMCreateDefaultPm3(EvtMovieFile** outTable)
{
    EvtMovieFile* block;
    PolyMovieData defaults;
    defaults = sDefaultPmd3Header;
    block = evtAllocPooled(0x20,EVT_POOL_PM3);
    FUN_00521250(block,&defaults,0x20);
    *outTable = block;
    return block;
}

/* Builds the three hard-disk paths of an event's PM1 / PM2 / PM3 files (debug / development source). */
// FUN_00394E70
void evtPMBuildHddFilePaths(int eventNo,int partNo,u8 *pm1Path,u8 *pm2Path,u8 *pm3Path)
{
    int groupNo;
    u8 path [256];
    if (pm1Path == 0) {
        K_Assert("mt_evtPolygonMovie.c",0x665);
    }
    if (pm2Path == 0) {
        K_Assert("mt_evtPolygonMovie.c",0x666);
    }
    if (pm3Path == 0) {
        K_Assert("mt_evtPolygonMovie.c",0x667);
    }
    groupNo = ((int)eventNo / 10) * 10;
    FUN_00523ac8(path,"persona3_data/event/e%03d/E%03d_%03d.PM1",groupNo,eventNo,partNo);
    FUN_00523ac8(pm1Path,"hdd:/");
    FUN_00523e68(pm1Path,path);
    FUN_00523ac8(path,"persona3_data/event/e%03d/E%03d_%03d.PM2",groupNo,eventNo,partNo);
    FUN_00523ac8(pm2Path,"hdd:/");
    FUN_00523e68(pm2Path,path);
    FUN_00523ac8(path,"persona3_data/event/e%03d/E%03d_%03d.PM3",groupNo,eventNo,partNo);
    FUN_00523ac8(pm3Path,"hdd:/");
    FUN_00523e68(pm3Path,path);
    return;
}

// FUN_00395000
void evtPMBuildFilePaths(int eventNo,int partNo,char *pm1Path,char *pm2Path,char *pm3Path,char *pakPath)
{
    int groupNo;
    if (pm1Path == 0) {
        K_Assert("mt_evtPolygonMovie.c",0x6ae);
    }
    if (pm2Path == 0) {
        K_Assert("mt_evtPolygonMovie.c",0x6af);
    }
    if (pm3Path == 0) {
        K_Assert("mt_evtPolygonMovie.c",0x6b0);
    }
    if (pakPath == 0) {
        K_Assert("mt_evtPolygonMovie.c",0x6b1);
    }
    groupNo = ((int)eventNo / 10) * 10;
    FUN_00523ac8(pm1Path,"event/e%03d/E%03d_%03d.PM1",groupNo,eventNo,partNo);
    FUN_00523ac8(pm2Path,"event/e%03d/E%03d_%03d.PM2",groupNo,eventNo,partNo);
    FUN_00523ac8(pm3Path,"event/e%03d/E%03d_%03d.PM3",groupNo,eventNo,partNo);
    FUN_00523ac8(pakPath,"event/e%03d/E%03d_%03d.PAK",groupNo,eventNo,partNo);
    return;
}

// FUN_00395170
void datSetFlagOn(s32 bit)
{
    datSetFlag(bit, 1);
}

// FUN_003951A0
void datClearFlag(s32 bit)
{
    datSetFlag(bit, 0);
}

// FUN_003951D0
s32 datIsFlagSet(s32 bit)
{
    return (s32)(datGetFlag(bit) != 0);
}

// Provisional name: a thin forwarder: the name rests on the callee effMiscRandRange(NULL, max); the sibling evtPickWeightedIndex's comment quotes mtMiscRandomRange(100)
// FUN_00395200
s32 mtMiscRandomRange(s32 max)
{
    return effMiscRandRange(NULL, max);
}

// FUN_00395230
u32 mtMiscRandomPercentBelow(s32 percent)
{
    s32 current;
    current = effMiscRandRange(NULL, 100);
    return current < percent;
}

// FUN_00395270
u32 mtMiscPlayCue(s16 cueId)
{
    FUN_001099d0(cueId, 1);

    return 0;
}

// Provisional name: The intended behaviour of ADX_BGM mode 3 is unknown
// FUN_003952a0


void mtMiscAdxBgmMode3Noop(u32 arg0, u32 arg1)



{

  return;

}

// Provisional name: The purpose of mode 1 before it became a stub is unknown
// FUN_003952b0


s32 mtMiscAdxBgmMode1ReturnZero(s32 handle, s32 id)



{

  return 0;

}

// Provisional name: Whether the omitted per-entry action was playback, cancellation or release is unknown
// FUN_003952c0


u32 mtMiscQueuedSoundNoop(void)



{

  return 0;

}

// FUN_003952D0
u32 mtMiscPlayEventAdx(u32 handle,int id,s16 slot)
{
    u8 name [32];
    if (id == 0) {
        H_Snd_StopChannelNow(slot,0);
    }
    else {
        FUN_00523ac8(name,"SOUND2/EVENT/EVE_%03d.ADX",id);
        H_Snd_PlayFile(slot,name);
    }
    return 0;
}

// FUN_00395350
u32 mtMiscStopSoundChannel(s16 channel, int fadeFrames)
{
    int duration;

    duration = fadeFrames;
    if (duration != 0) {
        H_Snd_StopChannelFade(channel, 0, fadeFrames);
    }
    else {
        H_Snd_StopChannelNow(channel, 0, fadeFrames);
    }

    return 0;
}

// FUN_003953B0
void* mtMiscUpdateFrameVarTask(KwlnTask* task)
{
  dds3GetProcessWorkData(task->parent);
  return KWLNTASK_CONTINUE;
}

// FUN_003953E0
void mtMiscCreateFrameVarTask(KwlnTask* parent)
{
    kwlnTaskCreate(parent,"FrameVar",0x106f,mtMiscUpdateFrameVarTask,NULL,NULL);
    return;
}

// Provisional name: The omitted release responsibility is unknown
// FUN_00395420


void mtMiscEventReleaseNoop(void)



{

  return;

}

// Provisional name: 'RequestBustUp': the packed id (group << 16
// FUN_00395430
void mtMiscRequestBustUp(EvtEventWork* work, s32 mode, s32 high, s32 mid, s32 low)
{
    if (high > 0xff || high < 0) {
        high = 0;
    }
    if (mid > 0xf || mid < 0) {
        mid = 0;
    }
    if (low > 0xf || low < 0) {
        low = 0;
    }
    low = (high << 0x10 | mid << 8) | low;
    if (mode == 0) {
        fclBankManagerRequestBust(low, 0x200);
    } else {
        fclBankManagerRequestBust(low, 0x300);
    }
    work->flags |= EVT_FLAG_BUSTUP_BUSY;
}

// Provisional name: 'DismissBustUp': bank slot close by channel (0x400, +0x100 for channel 1); the bust-up meaning is the caller's node kind and the applied flag
// FUN_003954E0
void mtMiscDismissBustUp(int channel)
{
    int object;
    u32 flags;
    flags = 0;
    flags |= 0x400;
    if (channel == 0) {
        object = fclBankManagerGetShownInfo(0);
    }
    else {
        object = fclBankManagerGetShownInfo(1);
        flags |= 0x100;
    }
    if (object != 0) {
        fclBankManagerSetState(object,flags);
    }
    return;
}

// FUN_00395550
void mtMiscRequestDebugQuad(EvtEventWork* work, u32 x, u32 y)
{
    if (work != NULL) {
        work->quadRequest = 1;
        work->quadX = x;
        work->quadY = y;
    }
}

/* Draws the debug square requested by mtMiscRequestDebugQuad (a no-op unless requested). */
// FUN_00395570
void mtMiscDrawDebugQuad(EvtEventWork* work)
{
  s32 x;
  s32 y;
  RwCamera* camera;
  f32 recip;

  if (work->quadRequest != 0) {
    x = work->quadX;
    y = work->quadY;
    camera = kwlnGetMainCamera();
    recip = 1.0f / camera->nearPlane;
    gEvtDebugQuad[0].u.els.scrVertex.x = (f32)x;
    gEvtDebugQuad[0].u.els.scrVertex.y = (f32)y;
    gEvtDebugQuad[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    gEvtDebugQuad[0].u.els.color.r = 200.0f;
    gEvtDebugQuad[0].u.els.color.g = 80.0f;
    gEvtDebugQuad[0].u.els.color.b = 80.0f;
    gEvtDebugQuad[0].u.els.color.a = 245.0f;
    gEvtDebugQuad[0].u.els.recipZ = recip;
    gEvtDebugQuad[1].u.els.scrVertex.x = (f32)(x + 0x200);
    gEvtDebugQuad[1].u.els.scrVertex.y = gEvtDebugQuad[0].u.els.scrVertex.y;
    gEvtDebugQuad[1].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    gEvtDebugQuad[1].u.els.color.r = 200.0f;
    gEvtDebugQuad[1].u.els.color.g = 80.0f;
    gEvtDebugQuad[1].u.els.color.b = 80.0f;
    gEvtDebugQuad[1].u.els.color.a = 245.0f;
    gEvtDebugQuad[1].u.els.recipZ = gEvtDebugQuad[0].u.els.recipZ;
    gEvtDebugQuad[2].u.els.scrVertex.x = gEvtDebugQuad[1].u.els.scrVertex.x;
    gEvtDebugQuad[2].u.els.scrVertex.y = (f32)(y + 0x200);
    gEvtDebugQuad[2].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    gEvtDebugQuad[2].u.els.color.r = 200.0f;
    gEvtDebugQuad[2].u.els.color.g = 80.0f;
    gEvtDebugQuad[2].u.els.color.b = 80.0f;
    gEvtDebugQuad[2].u.els.color.a = 245.0f;
    gEvtDebugQuad[2].u.els.recipZ = gEvtDebugQuad[0].u.els.recipZ;
    gEvtDebugQuad[3].u.els.scrVertex.x = gEvtDebugQuad[0].u.els.scrVertex.x;
    gEvtDebugQuad[3].u.els.scrVertex.y = gEvtDebugQuad[2].u.els.scrVertex.y;
    gEvtDebugQuad[3].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    gEvtDebugQuad[3].u.els.color.r = 200.0f;
    gEvtDebugQuad[3].u.els.color.g = 80.0f;
    gEvtDebugQuad[3].u.els.color.b = 80.0f;
    gEvtDebugQuad[3].u.els.color.a = 245.0f;
    gEvtDebugQuad[3].u.els.recipZ = gEvtDebugQuad[0].u.els.recipZ;
    gEvtDebugQuad[4].u.els.scrVertex.x = gEvtDebugQuad[0].u.els.scrVertex.x;
    gEvtDebugQuad[4].u.els.scrVertex.y = gEvtDebugQuad[0].u.els.scrVertex.y;
    gEvtDebugQuad[4].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    gEvtDebugQuad[4].u.els.color.r = 200.0f;
    gEvtDebugQuad[4].u.els.color.g = 80.0f;
    gEvtDebugQuad[4].u.els.color.b = 80.0f;
    gEvtDebugQuad[4].u.els.color.a = 245.0f;

    // Retail rewrites vertex 3 here, leaving the closing vertex's reciprocal untouched.
    gEvtDebugQuad[3].u.els.recipZ = gEvtDebugQuad[0].u.els.recipZ;
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwIm2DRenderPrimitive(rwPRIMTYPEPOLYLINE, gEvtDebugQuad, 5);
    work->quadRequest = 0;
  }
}

// FUN_003957D0
void mtMiscRequestDebugAxes(f32 axisLength, EvtEventWork* work, const RwMatrix* matrix)
{
    work->axisRequest = 1;
    work->matrix6a0 = *matrix;
    work->axisLength = axisLength;
}

// FUN_00395810
void mtMiscDrawDebugAxes(EvtEventWork* work)
{
  RwRGBA color;

  if (work->axisRequest != 0) {
    RwRenderStateSet(1, 0);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(10, 3);
    RwRenderStateSet(0xb, 6);
    primAxisLine3D(&work->matrix6a0, work->axisLength, 1);
    color.r = 0x14;
    color.g = 0x14;
    color.b = 0xff;
    color.a = 0xff;
    primSphereLine3D(&work->matrix6a0.pos, work->axisLength / 6.0f, &color, 1);
    work->axisRequest = 0;
  }
}

// Provisional name: 'RequestResourceAxes': debug axes request (pairs with evtDrawResourceAxes)
// FUN_00395910
void mtMiscRequestResourceAxes(EvtEventWork* work)
{
    if (work != NULL) {
        work->resAxisRequest = 1;
    }
}

// FUN_00395930
void mtMiscRequestDebugPath(EvtEventWork* work, const EvtBezierPath* path, s32 selectedPoint)
{
    if (work != NULL) {
        work->pathRequest = 1;
        work->debugPath = path;
        work->pathSelected = selectedPoint;
    }
}

#pragma push
#pragma opt_loop_invariants on
/* Debug view of the event editor's Bezier path: when pathRequest is 1 draws a sphere on every anchor point (the selected point larger and blue)
 * and axes on the control points, then draws each segment as 20 straight steps of MT_Scene_EvalCubicBezier with RwIm3D lines, and clears
 * pathRequest.
 * measured: opt_loop_invariants on hoists `segment * 3` into the saved `$s5` (204 -> 59 edits, frame 0x700 -> 0x710); the two highlight colours are one `colors[2]` array (separate locals put the point below them); the segment end is `next = t; next += step` (a plain `t + 0.05f` argument puts the constant first in `add.s`). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00395950
void mtMiscDrawDebugPath(EvtEventWork* work)
{
    RwV3d point;
    RwRGBA colors[2];
    const EvtBezierPath* path;
    s32 pointCount;
    s32 i;
    s32 segment;
    s32 step;
    s32 k;
    s32 index;
    f32 t;
    f32 next;

    if (work != NULL) {
        path = work->debugPath;
        if (work->pathRequest == 1) {
            RwIm3DVertex vertices[42];
            f32 x[4] = { 0.0f, 3.0f, 6.0f, 9.0f };
            f32 y[4] = { 10.0f, 10.0f, 10.0f, 10.0f };
            f32 z[4] = { 0.0f, 5.0f, -5.0f, 0.0f };
            RwMatrix matrix;
            colors[0].r = 0x80;
            colors[0].g = 0x80;
            colors[0].b = 0x80;
            colors[0].a = 0xff;
            colors[1].r = 0x14;
            colors[1].g = 0x14;
            colors[1].b = 0xff;
            colors[1].a = 0xff;
            if (path->segments < 2) {
                pointCount = path->segments * 4;
            } else {
                pointCount = path->segments * 3 + 1;
            }
            for (i = 0; i < pointCount; i++) {
                point = path->points[i];
                if (work->pathSelected == i) {
                    primSphereLine3D(&point, 15.0f, &colors[1], 1);
                }
                if (i == 0 || i % 3 == 0) {
                    primSphereLine3D(&point, 7.5f, &colors[0], 1);
                } else {
                    RwMatrixSetIdentity(&matrix);
                    RwMatrixTranslate(&matrix, &point, rwCOMBINEPOSTCONCAT);
                    primAxisLine3D(&matrix, 20.0f, 1);
                }
            }
            for (segment = 0; segment < path->segments; segment++) {
                t = 0.0f;
                for (step = 0; step < 20; step++) {
                    for (k = 0; k < 4; k++) {
                        if (segment == 0) {
                            index = k;
                        } else {
                            index = k + segment * 3;
                        }
                        x[k] = path->points[index].x;
                        y[k] = path->points[index].y;
                        z[k] = path->points[index].z;
                    }
                    MT_Scene_EvalCubicBezier(t, x, y, z, &point.x, &point.y, &point.z);
                    RwIm3DVertexSetPos(&vertices[step * 2], point.x, point.y, point.z);
                    RwIm3DVertexSetRGBA(&vertices[step * 2], 0xff, 0xff, 0xff, 0xff);
                    next = t;
                    next += 0.05f;
                    MT_Scene_EvalCubicBezier(next, x, y, z, &point.x, &point.y, &point.z);
                    RwIm3DVertexSetPos(&vertices[step * 2 + 1], point.x, point.y, point.z);
                    RwIm3DVertexSetRGBA(&vertices[step * 2 + 1], 0xff, 0xff, 0xff, 0xff);
                    t += 0.05f;
                }
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
                RwMatrixSetIdentity(&matrix);
                if (RwIm3DTransform(vertices, 0x28, &matrix, rwIM3D_ALLOPAQUE) != NULL) {
                    func_004f2150(rwPRIMTYPELINELIST);
                    func_004f1f80();
                }
            }
            work->pathRequest = 0;
        }
    }
}
#pragma pop
#pragma pop

/* Draws the easing-curve preview graph requested by mtMiscRequestCurvePreview. */
// FUN_00395E20
void mtMiscDrawCurvePreview(EvtEventWork* work)
{
  const RwV4d* curve;
  u32 firstText;
  u32 secondText;
  s32 i;
  f32 t;
  RwV4d curveA;
  RwV4d curveB;
  RwV4d curveC;
  RwRGBA colors[3];
  RwV2d drawPosition;
  RwV2d drawSize;
  RwV3d sample;
  RwV3d previousSample;
  RwV2d previousPoint;
  RwV2d point;

  {
    char* src = "(((\334\377\240\240\377\200\200\310\377";
    char* dst = (char *)colors;
    int count = 6;
    do {
      char first = *src;
      char second = src[1];
      src += 2;
      count--;
      *dst = first;
      dst[1] = second;
      dst += 2;
    } while (0 < count);
  }

  curveA = sFunctionCurveDefaultX[0];
  curveB = sFunctionCurveDefaultY[0];
  curveC = sFunctionCurveTexts[0].curve;

  curve = work->activeFunctionCurve;

  if (work->curveRequest != 0) {
    curveA.y = curve->x;
    curveB.y = curve->z;
    curveA.z = curve->y;
    curveB.z = curve->w;
    drawPosition.x = 210.0f;
    drawPosition.y = 70.0f;
    drawSize.x = 220.0f;
    drawSize.y = 220.0f;
    evtDrawRect2D(8.0f,&drawPosition,&drawSize,&colors[0]);

    drawPosition.x = curveA.y * 220.0f + 210.0f;
    drawPosition.y = (1.0f - curveB.y) * 220.0f + 70.0f;
    drawSize.x = 3.0f;
    drawSize.y = 3.0f;
    evtDrawRect2D(7.0f,&drawPosition,&drawSize,&colors[2]);

    drawPosition.x = curveA.z * 220.0f + 210.0f;
    drawPosition.y = (1.0f - curveB.z) * 220.0f + 70.0f;
    evtDrawRect2D(7.0f,&drawPosition,&drawSize,&colors[2]);

    firstText = FUN_00530da0(curveA.y);
    secondText = FUN_00530da0(curveB.y);

    FUN_0038a260(7.0f,0x24,0x48,0,sFunctionCurveTexts[0].text1,firstText,secondText);

    firstText = FUN_00530da0(curveA.z);
    secondText = FUN_00530da0(curveB.z);

    FUN_0038a260(7.0f,0x24,0x54,0,sFunctionCurveTexts[0].text2,firstText,secondText);

    FUN_0038a260(7.0f,0x24,0x60,0,sFunctionCurveTexts[0].text3);

    drawPosition.x = 36.0f;
    drawPosition.y = 72.0f;
    drawSize.x = 160.0f;
    drawSize.y = 36.0f;
    evtDrawRect2D(7.0f,&drawPosition,&drawSize,&colors[0]);

    t = 0.0f;

    for (i = 0; i <= 0x28; i++) {
      MT_Scene_EvalCubicBezier(t,&curveA.x,&curveB.x,&curveC.x,&sample.x,&sample.y,&sample.z);
      if (0 < i) {
        previousPoint.x = previousSample.x * 220.0f + 210.0f;
        previousPoint.y = (1.0f - previousSample.y) * 220.0f + 70.0f;
        point.x = sample.x * 220.0f + 210.0f;
        point.y = (1.0f - sample.y) * 220.0f + 70.0f;
        evtDrawLine2D(4.0f,&previousPoint,&point,&colors[1]);
      }
      previousSample = sample;
      t = t + 0.025f;
    }

    work->curveRequest = 0;
  }
}

// FUN_00396250
void mtMiscRequestCurvePreview(EvtEventWork* work, const RwV4d* curve)
{
    work->curveRequest = 1;
    work->activeFunctionCurve = curve;
}

// Provisional name: 'RequestEffectAtPosition': which effect (a polygon-movie marker raised by 1.2 x scale)
// FUN_00396270
void mtMiscRequestEffectAtPosition(f32 scale, EvtEventWork* work, RwV3d* position)
{
  RwV3d offset;

  if (work != 0) {
    work->effectPending = 1;
    work->effectScale = scale;
    offset = *position;
    work->effectOffset = offset;
    work->effectOffset.y = 1.2f * scale + work->effectOffset.y;
  }
}

/* Per-frame 3D draw task of the event player: runs the debug draw requests (axes of the matrix, the resource axes,
 * the Bezier path and the quad) and clears them. */
// FUN_003962C0
void* mtMiscUpdateEventDraw3DTask(KwlnTask* task)
{
  EvtEventWork* work;
  RwCamera* frame;
  RwRGBA color;

  work = dds3GetProcessWorkData(task->parent);
  if (work == 0) {
    return KWLNTASK_CONTINUE;
  }
  frame = kwlnGetMainCamera();
  if (RwCameraBeginUpdate(frame) != 0) {
    mtMiscDrawDebugQuad(work);
    mtMiscDrawDebugAxes(work);
    if (work->resAxisRequest == 1) {
      evtDrawResourceAxes();
      work->resAxisRequest = 0;
    }
    if (work->effectPending == 1) {
      color.r = 0x14;
      color.g = 0x14;
      color.b = 0xff;
      color.a = 0xff;
      primSphereLine3D(&work->effectOffset, work->effectScale, &color, 1);
      work->effectPending = 0;
    }
    mtMiscDrawDebugPath(work);
    frame = kwlnGetMainCamera();
    RwCameraEndUpdate(frame);
  }
  return KWLNTASK_CONTINUE;
}

// FUN_003963C0
void* mtMiscUpdateEventDraw2DTask(KwlnTask* task)
{
  EvtEventWork* work;

  work = dds3GetProcessWorkData(task->parent);
  if (work == NULL) {
    return KWLNTASK_CONTINUE;
  }
  mtMiscDrawCurvePreview(work);
  return KWLNTASK_CONTINUE;
}

// FUN_00396410
void mtMiscCreateEventDrawTasks(KwlnTask* parent)
{
    kwlnTaskCreate(parent,"event Draw 3D",0x1056,mtMiscUpdateEventDraw3DTask,NULL,NULL);
    kwlnTaskCreate(parent,"event Draw 2D",0x106f,mtMiscUpdateEventDraw2DTask,NULL,NULL);
    return;
}

// FUN_00396480
void mtMiscAppendEntry(EvtEffectTable* table, void* resourceData)
{
    s32 count;
    count = table->count;
    table->entries[count].filename[0] = 0;
    table->entries[count].kind = 0;
    table->entries[count].request = NULL;
    table->entries[count].lookupResult = resourceData;
    table->count = table->count + 1;
    return;
}

// FUN_003964C0
EvtEffectTable* evtEffectTableCreate(void)
{
    EvtEffectTable* work;
    work = evtAllocPooled(400,EVT_POOL_EFFECT_TABLE);
    if (work == 0) {
        K_Assert("mt_evtEffect.c",0x70);
    }
    memset(work,0,400);
    work->state = 0;
    return work;
}

// FUN_00396530
void evtEffectTableRelease(MtMiscMovieList* table)
{
    s32 i;

    if (table != NULL) {
        for (i = 0; i < table->count; i++) {
            /* first access through the element address: retail adds base + scaled index there and the later subscript reuses that sum (matching-levers E.5) */
            MtMiscMovieEntry* entry = &table->entries[i];
            if (entry->type == 1) {
                H_Cdvd_Destroy(table->entries[i].handle);
            }
        }
        evtFreePooled(table, EVT_POOL_EFFECT_TABLE, 400);
    }
}

// FUN_003965D0
void evtEffectSequenceReset(u32 *sequence)
{
    ((EvtEffectTable *)sequence)->state = 1;
    ((EvtEffectTable *)sequence)->nextIndex = 0;

    return;
}










































/* Loads the event's effect files one at a time (state 1 -> 2) and reports when it is finished. */
// FUN_003965F0
u32 evtEffectTableUpdateLoad(EvtEffectTable* table)
{
    s32 index;
    u32 fileSize;

    if (table->state != 1) {
        return 1;
    }
    index = table->nextIndex;
    if (index == table->count) {
        table->state = 2;
        return 1;
    }
    if (table->entries[index].kind == 0) {
        printf("reg effect [no %d]= from memory\n", index);
        table->nextIndex++;
    } else if (table->entries[index].kind == 1) {
        if (table->pendingRequest != NULL) {
            if (H_Cdvd_IsFileLoaded(table->pendingRequest) == 1) {
                char* path = table->entries[index].filename;

                table->entries[index].lookupResult = H_Cdvd_CacheFindFile(path, &fileSize);
                printf("reg effect [no %d]= %s  from file\n", index, path);
                table->pendingRequest = NULL;
                table->nextIndex++;
            }
        } else {
            table->entries[index].request = H_Cdvd_Request(table->entries[index].filename, 0);
            table->pendingRequest = table->entries[index].request;
        }
    }
    return 0;
}

/* Region call-cast macros */
// FUN_00396760
void mtMiscSetSlotRes(EvtEffectTable* table, int slotIndex, int entryIndex, u32 param)
{
  u16 oldResourceId;
  u16 resourceId;
  void* lookupResult;

  if (((slotIndex < 0x10) && (entryIndex < table->count)) &&
      (FUN_003b5cf0() != 0)) {
    oldResourceId = table->slots[slotIndex];
    if (oldResourceId != 0) {
      if (MT_Scene_GetRes(oldResourceId) != 0) {
        MT_Scene_DestroyRes(oldResourceId);
      }
      table->slots[slotIndex] = 0;
    }
    if (table->count <= entryIndex) {
      lookupResult = NULL;
    }
    else {
      lookupResult = table->entries[entryIndex].lookupResult;
    }
    if (lookupResult != NULL) {
      resourceId = MT_Scene_CreateResType06((u16)(slotIndex + 0xc8), lookupResult, param);
      printf("create effect resource =%x\n", resourceId);
      MT_Scene_SetResActiveById(resourceId, 1);
      table->slots[slotIndex] = resourceId;
    }
  }
  return;
}
// FUN_003968A0
s32 mtMiscGetSlotRes(int tableAddress, int slotIndex)
{
    int sceneObject;

    if (slotIndex >= 0x10) {
        return 0;
    }

    sceneObject = FUN_003b5cf0();

    if (sceneObject == 0) {
        return 0;
    }

    {
        const u16 *slots = ((EvtEffectTable*)tableAddress)->slots;
        return slots[slotIndex];
    }
}
// FUN_00396910
void mtMiscClearSlotRes(int tableAddress, int slotIndex)
{
    u16 *slot;
    u16 oldResourceId;
    int value;

    if ((slotIndex < 0x10) && (FUN_003b5cf0() != 0)) {
        value = (int)slotIndex * 2;
        value = value + tableAddress;
        slot = &((EvtEffectTable *)value)->slots[0];
        oldResourceId = ((EvtEffectTable *)value)->slots[0];
        if (oldResourceId != 0) {
            if (MT_Scene_GetRes(oldResourceId) != 0) {
                MT_Scene_DestroyRes(oldResourceId);
                printf("MT_RegEff_Delete()  delete effect Resrc\n");
            }
            *slot = 0;
        }
    }
    return;
}
/* Releases every effect slot of the event's effect table: deletes the scene resource of each used slot and clears the
 * slot entries. */
// FUN_003969B0
void mtMiscClearAllSlotRes(EvtEffectTable* table)
{
    int slotIndex;
    u16 *slot;
    u16 oldResourceId;

    for (slotIndex = 0; slotIndex < 0x10; slotIndex = slotIndex + 1) {
        if ((slotIndex < 0x10) && (FUN_003b5cf0() != 0)) {
            slot = &table->slots[slotIndex];
            oldResourceId = *slot;
            if (oldResourceId != 0) {
                if (MT_Scene_GetRes(oldResourceId) != 0) {
                    MT_Scene_DestroyRes(oldResourceId);
                    printf("MT_RegEff_Delete()  delete effect Resrc\n");
                }
                *slot = 0;
            }
        }
    }
    return;
}






#ifndef CONCAT44
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */


/* Region call-cast macros */

#pragma opt_loop_invariants on
// FUN_00396A70
void* mtMiscUpdateKomaManagerTask(KwlnTask* task)
{
    EvtEffectSlot *slots;
    int result;
    int i;
    slots = kwlnTaskGetWorkData(task);
    for (i = 0; i < 3; i = i + 1) {
        if ((slots[i].state == 1) &&
            ((result = H_Maestro_IsCutInLoaded(slots[i].handle)) == 1)) {
            slots[i].state = 2;
        }
        if ((slots[i].state == 2) && (slots[i].active == 1)) {
            H_Maestro_StartCutIn(slots[i].handle);
            slots[i].state = 3;
        }
        if ((slots[i].handle != 0) &&
            ((result = kwlnTaskGetState(slots[i].handle)) == 3)) {
            slots[i].state = 0;
            slots[i].handle = NULL;
        }
    }
    return KWLNTASK_CONTINUE;
}
#pragma opt_loop_invariants reset
// FUN_00396BA0
void mtMiscDestroyKomaManagerTask(KwlnTask* task)
{
    void* work;
    work = kwlnTaskGetWorkData(task);
    mtMiscDestroyAllKomaSlots();
    evtFreePooled(work,EVT_POOL_EFFECT_TABLE,0x24);
    return;
}
// Dispatch handlers are reconstructed; the final animation-state path still needs byte-level tuning.
// FUN_00396BF0
void mtMiscCreateKomaManagerTask(KwlnTask* parent)
{
    MtMiscKomaTable* work;
    work = evtAllocPooled(0x24,EVT_POOL_EFFECT_TABLE);
    memset(work,0,0x24);
    kwlnTaskCreate(parent,"koma_Manager",0x10,mtMiscUpdateKomaManagerTask,mtMiscDestroyKomaManagerTask,work);
    return;
}
/* Starts a koma cut-in (an H_CutInPlayer task of the "koma_Manager") in slot 0..2 from four pack selectors and a
 * screen position; returns 1 on success. */
// FUN_00396C70
s32 mtMiscStartKoma(s32 slot, s32 x, s32 y, s32 packA, s32 packB, s32 packC, s32 packD)
{
    KwlnTask* komaTask = kwlnTaskGetTaskByName("koma_Manager");
    MtMiscKomaTable* table;
    MaestroStreamDimensions color;
    RwV2d position = {0};

    if (komaTask == NULL)
    {
        return 0;
    }
    if (slot >= 3)
    {
        return 0;
    }
    table = kwlnTaskGetWorkData(komaTask);
    if (table->entries[slot].data != NULL)
    {
        kwlnTaskDestroyWithHierarchy(table->entries[slot].data);
    }
    position.x = x;
    position.y = y;
    memset(&color, 0, 8);
    color.values[0] = packA;
    color.values[1] = packB;
    color.values[2] = packC;
    color.values[3] = packD;
    table->entries[slot].state = 1;
    table->entries[slot].data = H_Maestro_CreateCutInPlayerTask(komaTask, color);
    H_Maestro_SetCutInPosition(table->entries[slot].data, position);
    table->entries[slot].visible = 0;
    fclBankManagerEndHidden();
    return 1;
}
// FUN_00396E30
u32 mtMiscShowKoma(s32 slot)
{
  KwlnTask* komaTask;
  MtMiscKomaTable* table;
  MtMiscKomaEntry* entry;
  s32 offset;

  komaTask = kwlnTaskGetTaskByName("koma_Manager");
  if (komaTask == 0) {
    return 0;
  }
  if (slot >= 3) {
    return 0;
  }
  table = kwlnTaskGetWorkData(komaTask);
  offset = slot * sizeof(MtMiscKomaEntry);
  entry = (MtMiscKomaEntry *)(offset + (s32)table); /* addu order: &table->entries[slot], table->entries + slot, slot + table->entries, &slot[...] and entries-pointer local all base first, nd 1 */
  if (entry->data == 0) {
    return 0;
  }
  entry->visible = 1;
  return 1;
}
// FUN_00396ED0
u32 mtMiscGetKomaState(int slot)
{
    MtMiscKomaTable* table;
    u32 result;
    KwlnTask* manager;
    manager = kwlnTaskGetTaskByName("koma_Manager");
    if (manager == NULL) {
        result = 0;
    } else if (slot >= 3) {
        result = 0;
    } else {
        table = kwlnTaskGetWorkData(manager);
        result = table->entries[slot].state;
    }
    return result;
}
/* Ends the koma cut-in of a slot (destroys it or asks the player to stop). */
// FUN_00396F50
void mtMiscEndKoma(s32 slot)
{
    KwlnTask* komaTask;
    MtMiscKomaTable* table;
    MtMiscKomaEntry* entry;
    s32 offset;
    KwlnTask** taskSlot;

    komaTask = kwlnTaskGetTaskByName("koma_Manager");
    if (komaTask != NULL && slot < 3) {
        table = kwlnTaskGetWorkData(komaTask);
        offset = slot * sizeof(MtMiscKomaEntry);
        entry = (MtMiscKomaEntry*)(offset + (s32)table); /* addu order: &table->entries[slot], table->entries + slot, slot + table->entries, &slot[...] and entries-pointer local all base first, nd 1 */
        taskSlot = &entry->data;
        if (*taskSlot != NULL) {
            switch (entry->state) {
            case 0:
                break;
            case 1:
            case 2:
                mtMiscDestroyKomaSlot(slot);
                break;
            default:
                H_Maestro_ReleaseCutInHold(*taskSlot);
                entry->state = 0;
                *taskSlot = NULL;
                break;
            }
        }
    }
}
// Provisional name: 'DestroyKomaSlot': what a koma is (retail string 'koma_Manager'; the slot is a cut-in task slot)
// FUN_00397030
void mtMiscDestroyKomaSlot(s32 slot)
{
    KwlnTask* manager;
    KwlnTask** base;
    s32 index;

    manager = kwlnTaskGetTaskByName("koma_Manager");
    if (manager == NULL) {
        return;
    }
    if (slot >= 3) {
        return;
    }
    base = kwlnTaskGetWorkData(manager);
    index = slot * 3;
    if (base[index + 2] == 0) {
        return;
    }
    kwlnTaskDestroyWithHierarchy(base[index + 2]);
    base[index + 2] = 0;
    base[index] = 0;
}
/* Destroys the cut-in tasks of all three koma slots. */
// FUN_003970D0
void mtMiscDestroyAllKomaSlots(void)
{
    KwlnTask* manager;
    u8* entry;
    int i;
    KwlnTask **slot;
    KwlnTask **handlePtr;
    KwlnTask *task;
    manager = kwlnTaskGetTaskByName("koma_Manager");
    if (manager != NULL) {
        for (i = 0; i < 3; i = i + 1) {
            manager = kwlnTaskGetTaskByName("koma_Manager");
            if ((manager != NULL) && (i < 3)) {
                entry = kwlnTaskGetWorkData(manager);
                slot = (KwlnTask **)(entry + i * 0xc);
                handlePtr = slot + 2;
                task = *handlePtr;
                if (task != 0) {
                    kwlnTaskDestroyWithHierarchy(task);
                    *handlePtr = 0;
                    *slot = 0;
                }
            }
        }
    }
    return;
}

#include "../src/Event/mt_evtCutin.c"
