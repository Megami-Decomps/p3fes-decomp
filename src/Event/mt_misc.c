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

/* ---- canonical prototypes for functions the parts define (build/protos.py) ---- */
u32 FUN_00397580(EvtEventWork* work, s32 subIndex, u16* outValue);
// Accessors of the task work data (dds3Process.h declares the dds3 wrappers; these two
// are the underlying Kwln helpers the event task callbacks go through).
void* dds3GetProcessWorkData(KwlnTask* task);

// Frame begin/end around the polygon-movie drawing (RwCameraBeginUpdate returns 1 while the
// frame target is available).

/* The cut-in slot helpers take a u16 resource id and either report or release it. */
extern s32 MT_Scene_GetRes(u16);
extern void FUN_003b7090(u16);

// Real prototypes of the resource helpers the slot functions call.
/* Old-style width on purpose: retail passes the whole effect-parameter word; the u8 `mode` of the definition (mt_scene.c) adds an andi (mtMiscSetSlotRes nd 70). */
u16 MT_Scene_CreateResType06(u32 resId, const void* effectSource, u32 param);

// 12-byte entries of the koma manager's work (FUN_00396e30).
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
    u8 unk_04[0x24];   // 0x04
    struct HCdvd* handle; // 0x28
} MtMiscMovieEntry;

// Event movie list (400 bytes, freed by FUN_00396530).
typedef struct MtMiscMovieList
{
    u8 unk_00[4];                // 0x00
    s32 count;                   // 0x04
    u8 unk_08[8];                // 0x08
    MtMiscMovieEntry entries[8]; // 0x10
    u8 unk_170[0x20];            // 0x170
} MtMiscMovieList;





typedef int (*code)(...);
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
extern RwV4d DAT_006a0ef0[]; // curve control points (unsized: retail uses lui)
extern RwV4d DAT_006a0f00[];
extern EvtCurveTextRecord DAT_006a0f10[]; // curve + three menu strings
extern RwIm2DVertex gEvtDebugQuad[5];
// Text of a float value slot.
extern u32 FUN_00530da0(f32 value);

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

/* Region 0x390000-0x3CFFFF recovered prototypes */
void FUN_00395570(EvtEventWork* work);
void FUN_00395810(EvtEventWork* work);
void FUN_00395950(EvtEventWork* work);
extern void func_004f2150(s32 primitiveType);
extern void func_004f1f80(void);
void FUN_00395e20(EvtEventWork* work);
s32 FUN_00396c70(s32, s32, s32, s32, s32, s32, s32);


/* Region call-cast macros */


/* Region 0x390000-0x3CFFFF recovered prototypes */
void func_00396f50(int param_1);
void FUN_00397030(s32 slot);
void FUN_003970d0(void);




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
extern PolyMovieData DAT_006a0cd0;
extern PolyMovieBlock DAT_006a0cf0;
extern PolyMovieData DAT_006a0d50;
extern u8 DAT_006a0d70[0x20];
extern u8 DAT_006a0da0[0x20];
extern u8 DAT_006a0dd0[0x20];
extern u8 DAT_006a0e00[0x20];
extern u8 DAT_006a0e20[0x20];
extern u8 DAT_006a0e40[0x20];
extern u8 DAT_006a0e60[0x20];
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
void FUN_00394e70(int eventNo,int partNo,u8 *pm1Path,u8 *pm2Path,u8 *pm3Path);
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */

#pragma opt_loop_invariants off
#pragma push
/* Removing this worsens FUN_00394070 (nd25 -> nd245) - measured W161. */
#pragma opt_loop_invariants on
// FUN_00394070
void FUN_00394070(s32 enable, f32 t, EvtMotionMatrix* from, EvtMotionMatrix* to, EvtMotionMatrix* out)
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
EvtSceneSource* FUN_00394270(void)
{
    EvtSceneSource* movie;
    movie = FUN_00386ae0(0x130,1);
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
EvtSceneSource* FUN_003942f0(EvtMessageWindow* messageContext, EvtSceneSource* work, EvtMovieFile* primary, EvtMovieFile* secondary, EvtMovieFile* overlay)
{
    s32 index;
    s32 slot;
    EvtMovieSection* section;
    EvtMovieSection* records;
    EvtCutinSequenceTable* table;

    if (primary == NULL) {
        K_Assert("mt_evtPolygonMovie.c", 0x449);
        return NULL;
    }
    work->unk128 = 0;
    work->slots = FUN_00386ae0(0x1fc, 1);
    if (work->slots == NULL) {
        K_Assert("mt_evtPolygonMovie.c", 0x45c);
    }
    for (slot = 0; slot < 0x7f; slot++) {
        work->slots[slot] = 0;
    }
    work->primary = primary;
    work->primaryRecords = primary->records;
    work->names = NULL;
    work->count1C = 0;
    work->unk20 = NULL;
    work->count24 = 0;
    work->unk28 = NULL;
    work->unk2C = NULL;
    work->unk30 = NULL;
    work->entries = NULL;
    work->entryCount = 0;
    work->unk3C = NULL;
    work->files = NULL;
    work->fileCount = 0;
    work->unk48 = NULL;
    work->count50 = 0;
    work->message = NULL;
    work->nameRefs = NULL;
    work->nameCount = 0;
    work->unk5C = NULL;
    work->cutinTable = NULL;
    for (index = 0; index < work->primary->recordCount; index++) {
        records = work->primaryRecords;
        section = &records[index];
        switch (section->code) {
        case 2:
            work->unk20 = primary->image + section->offset;
            work->count24 = work->primaryRecords[index].count;
            break;
        case 10:
            work->unk28 = primary->image + section->offset;
            break;
        case 11:
            work->unk2C = primary->image + section->offset;
            break;
        case 12:
            work->unk30 = primary->image + section->offset;
            break;
        case 3:
            work->entries = (MtEvtCustomEntry*)(primary->image + section->offset);
            work->entryCount = work->primaryRecords[index].count;
            break;
        case 9:
            work->unk3C = primary->image + section->offset;
            break;
        case 1:
            work->names = (char (*)[0x20])(primary->image + section->offset);
            work->count1C = work->primaryRecords[index].count;
            break;
        case 6:
            work->message = (BmdHeader*)(primary->image + section->offset);
            work->count50 = work->primaryRecords[index].count;
            break;
        case 7:
            work->files = (EvtSceneFile*)(primary->image + section->offset);
            work->fileCount = work->primaryRecords[index].count;
            break;
        case 8:
            work->unk48 = primary->image + section->offset;
            break;
        case 22:
            work->nameRefs = (EvtSceneNameRef*)(primary->image + section->offset);
            work->nameCount = work->primaryRecords[index].count;
            break;
        case 23:
            work->unk5C = primary->image + section->offset;
            break;
        case 27:
            if (section->count != 0) {
                table = (EvtCutinSequenceTable*)(primary->image + section->offset);
                work->cutinTable = table;
                table->entries = table->body;
                printf("!!!!!!!!!!! gaibu Ref Table found  =%x\n", work->cutinTable->word);
            }
            break;
        default:
            K_Assert("mt_evtPolygonMovie.c", 0x4c5);
            break;
        }
    }
    work->header = secondary;
    if (secondary != NULL) {
        work->headerRecords = secondary->records;
    } else {
        work->headerRecords = NULL;
    }
    work->unk8C = NULL;
    work->count90 = 0;
    work->times = NULL;
    work->packedRecords = NULL;
    work->recordCount = 0;
    work->unkB4 = NULL;
    work->countB8 = 0;
    work->pathBlocks = NULL;
    work->countC0 = 0;
    work->unkC4 = NULL;
    work->countC8 = 0;
    work->unkCC = NULL;
    work->countD0 = 0;
    work->unkD4 = NULL;
    work->countD8 = 0;
    work->unkDC = NULL;
    work->countE0 = 0;
    work->unkE4 = NULL;
    work->countE8 = 0;
    work->unkEC = NULL;
    work->countF0 = 0;
    work->unkF4 = NULL;
    work->countF8 = 0;
    work->keys = NULL;
    work->keyCount = 0;
    work->unkFC = NULL;
    work->count100 = 0;
    work->unk10C = NULL;
    work->count110 = 0;
    work->blocks = NULL;
    work->count68 = 0;
    if (secondary == NULL) {
        return work;
    }
    printf("pm2 TypeTableCount=%d\n", work->header->recordCount);
    for (index = 0; index < work->header->recordCount; index++) {
        records = work->headerRecords;
        section = &records[index];
        switch (section->code) {
        case 0:
            work->times = (EvtSceneInfo*)(secondary->image + section->offset);
            break;
        case 4:
            if (work->header->format == 4) {
                work->packedRecords = (EvtScenePackedRecord*)(secondary->image + section->offset);
                work->records = NULL;
            } else {
                work->records = (EvtSceneRecord*)(secondary->image + section->offset);
                work->packedRecords = NULL;
            }
            work->recordCount = work->headerRecords[index].count;
            break;
        case 1:
            work->unk8C = secondary->image + section->offset;
            work->count90 = work->headerRecords[index].count;
            break;
        case 5:
            work->unkB4 = secondary->image + section->offset;
            work->countB8 = work->headerRecords[index].count;
            break;
        case 13:
            work->pathBlocks = (EvtBlock30*)(secondary->image + section->offset);
            work->countC0 = work->headerRecords[index].count;
            break;
        case 14:
            work->unkC4 = secondary->image + section->offset;
            work->countC8 = work->headerRecords[index].count;
            break;
        case 15:
            work->unkCC = secondary->image + section->offset;
            work->countD0 = work->headerRecords[index].count;
            break;
        case 16:
            work->unkD4 = secondary->image + section->offset;
            work->countD8 = work->headerRecords[index].count;
            break;
        case 17:
            work->unkDC = secondary->image + section->offset;
            work->countE0 = work->headerRecords[index].count;
            break;
        case 18:
            work->unkE4 = secondary->image + section->offset;
            work->countE8 = work->headerRecords[index].count;
            break;
        case 19:
            work->unkEC = secondary->image + section->offset;
            work->countF0 = work->headerRecords[index].count;
            break;
        case 20:
            work->unkF4 = secondary->image + section->offset;
            work->countF8 = work->headerRecords[index].count;
            break;
        case 24:
            work->unkFC = secondary->image + section->offset;
            work->count100 = work->headerRecords[index].count;
            break;
        case 21:
            work->keys = (EvtSceneKey*)(secondary->image + section->offset);
            work->keyCount = work->headerRecords[index].count;
            printf("object table set ok.\n");
            break;
        case 25:
            work->unk10C = secondary->image + section->offset;
            work->count110 = work->headerRecords[index].count;
            break;
        case 26:
            work->blocks = (EvtBezierPath*)(secondary->image + section->offset);
            work->count68 = work->headerRecords[index].count;
            break;
        default:
            K_Assert("mt_evtPolygonMovie.c", 0x54f);
            break;
        }
    }
    work->times->options |= 8;
    if (work->times != NULL) {
        if (work->message != NULL && work->count50 > 0) {
            if ((work->times->options & 2) != 0) {
                func_0039edd0(messageContext, work->message);
                if ((work->times->options & 8) != 0) {
                    func_003c94e0(work->message);
                }
            } else {
                func_0039ec70(messageContext, work->message);
                if ((work->times->options & 8) != 0) {
                    func_003c94e0(work->message);
                }
            }
        }
    }
    work->overlay = overlay;
    if (overlay != NULL) {
        work->overlayRecords = overlay->records;
    } else {
        work->overlayRecords = NULL;
    }
    work->altRecords = NULL;
    work->altRecordCount = 0;
    if (overlay == NULL) {
        return work;
    }
    for (index = 0; index < work->overlay->recordCount; index++) {
        records = work->overlayRecords;
        section = &records[index];
        switch (section->code) {
        case 4:
            work->altRecords = (EvtSceneRecord*)(overlay->image + section->offset);
            work->altRecordCount = work->overlayRecords[index].count;
            break;
        default:
            break;
        }
    }
    return work;
}
#pragma pop

// FUN_00394C30
void FUN_00394c30(EvtSceneSource* source, EvtMessageWindow* window)
{
    s32* block;
    int isOpen;

    if (source != NULL) {
        block = source->slots;
        if (block != 0) {
            FUN_00386b70(block, 1, 0x1fc);
        }
        isOpen = evtMessageWindowIsOpen(window);
        if (isOpen == 1) {
            FUN_0039ee80(window);
            if ((source->times->options & 8) != 0) {
                FUN_003c77a0();
            }
        }
        FUN_00386b70(source, 1, 0x130);
    }
    return;
}
// FUN_00394CE0
EvtMovieFile* FUN_00394ce0(EvtMovieFile** outBlock)
{
    EvtMovieFile* block;
    PolyMovieData defaults;
    defaults = DAT_006a0cd0;
    block = FUN_00386ae0(0x20,4);
    FUN_00521250(block,&defaults,0x20);
    *outBlock = block;
    return block;
}

// FUN_00394D60
EvtMovieFile* FUN_00394d60(EvtMovieFile** outBlock)
{
    EvtMovieFile* block;
    PolyMovieBlock defaults;
    defaults = DAT_006a0cf0;
    block = FUN_00386ae0(0x54,5);
    FUN_00521250(block,&defaults,0x54);
    *outBlock = block;
    return block;
}

// FUN_00394DF0
EvtMovieFile* FUN_00394df0(EvtMovieFile** outBlock)
{
    EvtMovieFile* block;
    PolyMovieData defaults;
    defaults = DAT_006a0d50;
    block = FUN_00386ae0(0x20,6);
    FUN_00521250(block,&defaults,0x20);
    *outBlock = block;
    return block;
}

// FUN_00394E70
void FUN_00394e70(int eventNo,int partNo,u8 *pm1Path,u8 *pm2Path,u8 *pm3Path)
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
    FUN_00523ac8(path,&DAT_006a0d70,groupNo,eventNo,partNo);
    FUN_00523ac8(pm1Path,"hdd:/");
    FUN_00523e68(pm1Path,path);
    FUN_00523ac8(path,&DAT_006a0da0,groupNo,eventNo,partNo);
    FUN_00523ac8(pm2Path,"hdd:/");
    FUN_00523e68(pm2Path,path);
    FUN_00523ac8(path,&DAT_006a0dd0,groupNo,eventNo,partNo);
    FUN_00523ac8(pm3Path,"hdd:/");
    FUN_00523e68(pm3Path,path);
    return;
}

// FUN_00395000
void FUN_00395000(int eventNo,int partNo,char *pm1Path,char *pm2Path,char *pm3Path,char *pakPath)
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
    FUN_00523ac8(pm1Path,&DAT_006a0e00,groupNo,eventNo,partNo);
    FUN_00523ac8(pm2Path,&DAT_006a0e20,groupNo,eventNo,partNo);
    FUN_00523ac8(pm3Path,&DAT_006a0e40,groupNo,eventNo,partNo);
    FUN_00523ac8(pakPath,&DAT_006a0e60,groupNo,eventNo,partNo);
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

// FUN_00395200
s32 FUN_00395200(s32 max)
{
    return effMiscRandRange(NULL, max);
}

// FUN_00395230
u32 FUN_00395230(s32 threshold)
{
    s32 current;
    current = effMiscRandRange(NULL, 100);
    return current < threshold;
}

// FUN_00395270
u32 mtMiscPlayCue(s16 cueId)
{
    FUN_001099d0(cueId, 1);

    return 0;
}

// FUN_003952a0


void FUN_003952a0(u32 arg0, u32 arg1)



{

  return;

}

// FUN_003952b0


s32 FUN_003952b0(s32 handle, s32 id)



{

  return 0;

}

// FUN_003952c0


u32 FUN_003952c0(void)



{

  return 0;

}

// FUN_003952D0
u32 mtMiscPlayEventAdx(u32 handle,int id,s16 slot)
{
    u8 name [32];
    if (id == 0) {
        func_00109f60(slot,0);
    }
    else {
        FUN_00523ac8(name,"SOUND2/EVENT/EVE_%03d.ADX",id);
        func_0010a370(slot,name);
    }
    return 0;
}

// FUN_00395350
u32 mtMiscStopSoundChannel(s16 channel, int fadeFrames)
{
    int duration;

    duration = fadeFrames;
    if (duration != 0) {
        func_0010a100(channel, 0, fadeFrames);
    }
    else {
        func_00109f60(channel, 0, fadeFrames);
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

// FUN_00395420


void FUN_00395420(void)



{

  return;

}

// FUN_00395430
void FUN_00395430(EvtEventWork* work, s32 mode, s32 high, s32 mid, s32 low)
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
        fclBankManager003cf160(low, 0x200);
    } else {
        fclBankManager003cf160(low, 0x300);
    }
    work->flags |= 0x1000;
}

// FUN_003954E0
void FUN_003954e0(int channel)
{
    int object;
    u32 flags;
    flags = 0;
    flags |= 0x400;
    if (channel == 0) {
        object = fclBankManager003cf3a0(0);
    }
    else {
        object = fclBankManager003cf3a0(1);
        flags |= 0x100;
    }
    if (object != 0) {
        fclBankManagerSetState(object,flags);
    }
    return;
}

// FUN_00395550
void FUN_00395550(EvtEventWork* work, u32 arg0, u32 arg1)
{
    if (work != NULL) {
        work->quadRequest = 1;
        work->quadX = arg0;
        work->quadY = arg1;
    }
}

// FUN_00395570
void FUN_00395570(EvtEventWork* work)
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
void FUN_003957d0(f32 scale, EvtEventWork* work, const RwMatrix* matrix)
{
    work->axisRequest = 1;
    work->matrix6a0 = *matrix;
    work->axisLength = scale;
}

// FUN_00395810
void FUN_00395810(EvtEventWork* work)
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

// FUN_00395910
void FUN_00395910(EvtEventWork* work)
{
    if (work != NULL) {
        work->resAxisRequest = 1;
    }
}

// FUN_00395930
void FUN_00395930(EvtEventWork* work, const EvtBezierPath* path, s32 selected)
{
    if (work != NULL) {
        work->pathRequest = 1;
        work->debugPath = path;
        work->pathSelected = selected;
    }
}

#pragma push
#pragma opt_loop_invariants on
/* The debug view of the event camera path: the control points as spheres (end points) and axes (handles), then every segment sampled into 20 line pieces.
 * measured: opt_loop_invariants on hoists `segment * 3` into the saved `$s5` (204 -> 59 edits, frame 0x700 -> 0x710); the two highlight colours are one `colors[2]` array (separate locals put the point below them); the segment end is `next = t; next += step` (a plain `t + 0.05f` argument puts the constant first in `add.s`). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00395950
void FUN_00395950(EvtEventWork* work)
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

// FUN_00395E20
void FUN_00395e20(EvtEventWork* work)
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

  curveA = DAT_006a0ef0[0];
  curveB = DAT_006a0f00[0];
  curveC = DAT_006a0f10[0].curve;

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
    FUN_00386f70(8.0f,&drawPosition,&drawSize,&colors[0]);

    drawPosition.x = curveA.y * 220.0f + 210.0f;
    drawPosition.y = (1.0f - curveB.y) * 220.0f + 70.0f;
    drawSize.x = 3.0f;
    drawSize.y = 3.0f;
    FUN_00386f70(7.0f,&drawPosition,&drawSize,&colors[2]);

    drawPosition.x = curveA.z * 220.0f + 210.0f;
    drawPosition.y = (1.0f - curveB.z) * 220.0f + 70.0f;
    FUN_00386f70(7.0f,&drawPosition,&drawSize,&colors[2]);

    firstText = FUN_00530da0(curveA.y);
    secondText = FUN_00530da0(curveB.y);

    FUN_0038a260(7.0f,0x24,0x48,0,DAT_006a0f10[0].text1,firstText,secondText);

    firstText = FUN_00530da0(curveA.z);
    secondText = FUN_00530da0(curveB.z);

    FUN_0038a260(7.0f,0x24,0x54,0,DAT_006a0f10[0].text2,firstText,secondText);

    FUN_0038a260(7.0f,0x24,0x60,0,DAT_006a0f10[0].text3);

    drawPosition.x = 36.0f;
    drawPosition.y = 72.0f;
    drawSize.x = 160.0f;
    drawSize.y = 36.0f;
    FUN_00386f70(7.0f,&drawPosition,&drawSize,&colors[0]);

    t = 0.0f;

    for (i = 0; i <= 0x28; i++) {
      MT_Scene_EvalCubicBezier(t,&curveA.x,&curveB.x,&curveC.x,&sample.x,&sample.y,&sample.z);
      if (0 < i) {
        previousPoint.x = previousSample.x * 220.0f + 210.0f;
        previousPoint.y = (1.0f - previousSample.y) * 220.0f + 70.0f;
        point.x = sample.x * 220.0f + 210.0f;
        point.y = (1.0f - sample.y) * 220.0f + 70.0f;
        FUN_00388a40(4.0f,&previousPoint,&point,&colors[1]);
      }
      previousSample = sample;
      t = t + 0.025f;
    }

    work->curveRequest = 0;
  }
}

// FUN_00396250
void FUN_00396250(EvtEventWork* work, const RwV4d* preview)
{
    work->curveRequest = 1;
    work->activeFunctionCurve = preview;
}

// FUN_00396270
void FUN_00396270(f32 scale, EvtEventWork* work, RwV3d* position)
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
    FUN_00395570(work);
    FUN_00395810(work);
    if (work->resAxisRequest == 1) {
      FUN_00386e50();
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
    FUN_00395950(work);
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
  FUN_00395e20(work);
  return KWLNTASK_CONTINUE;
}

// FUN_00396410
void FUN_00396410(KwlnTask* parent)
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
EvtEffectTable* FUN_003964c0(void)
{
    EvtEffectTable* work;
    work = FUN_00386ae0(400,0xb);
    if (work == 0) {
        K_Assert("mt_evtEffect.c",0x70);
    }
    memset(work,0,400);
    work->state = 0;
    return work;
}

// FUN_00396530
void FUN_00396530(MtMiscMovieList* list)
{
    s32 i;

    if (list != NULL) {
        for (i = 0; i < list->count; i++) {
            /* first access through the element address: retail adds base + scaled index there and the later subscript reuses that sum (matching-levers E.5) */
            MtMiscMovieEntry* entry = &list->entries[i];
            if (entry->type == 1) {
                H_Cdvd_Destroy(list->entries[i].handle);
            }
        }
        FUN_00386b70(list, 0xb, 400);
    }
}

// FUN_003965D0
void evtEffectSequenceReset(u32 *sequence)
{
    ((EvtEffectTable *)sequence)->state = 1;
    ((EvtEffectTable *)sequence)->nextIndex = 0;

    return;
}










































// FUN_003965F0
u32 FUN_003965f0(EvtEffectTable* table)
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
        FUN_003b7090(oldResourceId);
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
      FUN_003b9550(resourceId, 1);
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
                FUN_003b7090(oldResourceId);
                printf("MT_RegEff_Delete()  delete effect Resrc\n");
            }
            *slot = 0;
        }
    }
    return;
}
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
                    FUN_003b7090(oldResourceId);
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
            ((result = func_001114b0(slots[i].handle)) == 1)) {
            slots[i].state = 2;
        }
        if ((slots[i].state == 2) && (slots[i].active == 1)) {
            func_00111530(slots[i].handle);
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
    FUN_003970d0();
    FUN_00386b70(work,0xb,0x24);
    return;
}
// Dispatch handlers are reconstructed; the final animation-state path still needs byte-level tuning.
// FUN_00396BF0
void mtMiscCreateKomaManagerTask(KwlnTask* parent)
{
    MtMiscKomaTable* work;
    work = FUN_00386ae0(0x24,0xb);
    memset(work,0,0x24);
    kwlnTaskCreate(parent,"koma_Manager",0x10,mtMiscUpdateKomaManagerTask,mtMiscDestroyKomaManagerTask,work);
    return;
}
// FUN_00396C70
s32 FUN_00396c70(s32 slot, s32 x, s32 y, s32 a, s32 b, s32 c, s32 d)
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
    color.values[0] = a;
    color.values[1] = b;
    color.values[2] = c;
    color.values[3] = d;
    table->entries[slot].state = 1;
    table->entries[slot].data = func_00110f80(komaTask, color);
    func_00111580(table->entries[slot].data, position);
    table->entries[slot].visible = 0;
    fclBankManager003cf5d0();
    return 1;
}
// FUN_00396E30
u32 FUN_00396e30(s32 slot)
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
u32 FUN_00396ed0(int slot)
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
// FUN_00396F50
void func_00396f50(s32 slot)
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
                FUN_00397030(slot);
                break;
            default:
                func_00111500(*taskSlot);
                entry->state = 0;
                *taskSlot = NULL;
                break;
            }
        }
    }
}
// FUN_00397030
void FUN_00397030(s32 slot)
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
// FUN_003970D0
void FUN_003970d0(void)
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
