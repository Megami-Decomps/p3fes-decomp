#include "rw/rwcore.h"
#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "temporary.h"
#include "Event/mt_motionInterp.h"
#include "include_asm.h"
#include "Event/mt_evtMenu.h"
#include "Event/mt_evtCustomEvent.h"
#include "Event/mt_misc.h"
#include "Event/mt_miscTwinTypes.h"
#include "dds3Process.h"
#include "h_fade.h"
#include "g_flags.h"
#include "Graphics/Model/mdlManager.h"
#include "Event/mt_evtMain.h"
#include "Event/mt_evtMisc.h"
#include "Scene/mt_sceneFunc.h"
#include "Event/mt_evtLoadSave.h"
#include "Event/mt_evtCutin.h"
#include "nmCmdList.h"

// Selected child of the node being edited. Retail evidence: FUN_00361830 (0x361830,
// above) is the out-of-line copy that mt_evtMenu.c calls with jal, while the commit
// handlers in this unit contain the same loop expanded in place; mwcc does not
// auto-inline a loop body, and marking FUN_00361830 itself `inline` stops it being
// emitted, so the inlined form is a separate shared inline helper.
static inline EvtChildNode* evtMenuSelectedChild(EvtEventWork* menu)
{
    EvtChildNode* child;
    s32 index;
    s32 target;

    if (menu->node == NULL) {
        child = NULL;
    } else {
        child = menu->node->childHead;
        index = 0;
        target = menu->cursor + menu->scroll;
        while (index < target && child != NULL) {
            child = child->next;
            index++;
        }
    }
    return child;
}


#include "Scene/mt_scene.h"
#include "Event/mt_evtPMFileReader.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/k_clump.h"
#include "Scene/resrcManager.h"
#include "h_pad.h"
#include "h_snd.h"
#include "Battle/btlFade.h"
#include "comuSasoiData.h"
#include "comuData.h"
#include "Event/mt_evtMessage.h"
#include "Event/mt_miscRandom.h"
#include "Main/g_data.h"
#include "Kosaka/k_assert.h"
#include "h_sfdply.h"
extern void FUN_00385b90();
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
extern u32 DAT_007ce5f0; /* event flag set only for the enabled value 1 */
typedef int code(...);
typedef struct {
  u64 xy;
  f32 z;
} EvtPosition65430;
typedef u8 bool;

extern u32 FUN_003b5620(s32 major, s32 minor);
/* W419 typed float + nested call: FUN_0036db20 nd 927 -> 869, object 1564 -> 1560. */
extern void func_003bb010(u16 resId, u8 value);
extern u32 FUN_003b8b30(u16 resId, RwV3d* rotation, u32 duration, u8 mode);
extern u32 FUN_0039e880(EvtEventWork* work, Model* mdl, s32 slot, s32 index, u32 text);
extern void FUN_0039ea20(Model* mdl, s32 index);
extern void FUN_0039e820(Model* mdl);
extern f32 evtCommandParamF32(s32 param);
extern u8 FUN_003b86c0(Resrc* res, RwV3d* target, f32 speed);
extern u32 MT_Scene_GetSegmentHeadingAngle(RwV3d* start, RwV3d* end, f32* headingOutput);
extern u8 FUN_003b8a60(Resrc* res, RwV3d* target, u32 duration, u8 mode);
extern void mdlLookAtSetBlendRotFactor(Model* mdl, f32 blendRotFactor);
extern void mdlLookAtSetTargetPosXYZCS(Model* mdl, const RwV3d* target);
extern void mdlLookAtDisableTarget(Model* mdl);
extern u32 mdlLookAtIsActive(Model* mdl);
extern u32 MT_Scene_BeginResPathAnimById(u16 resId, ResrcPathBlock* path, f32 speed, u32 loop);
extern u32 FUN_0038a4b0(EvtEventWork* work, const EvtChildNode* child, u32* value, u32* kind);
extern u8 func_003c9790(u32 resource);
static const s8 sNodeKindOrder[51] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
    12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
    36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 5,
    48, 5, 6
};
extern u64 DAT_0069d6e8[];  // unsized arrays: retail reaches both through lui, not $gp
extern f32 DAT_0069d6f0[];

u16 MT_Scene_CreateResModelNpc(u16 resId, s32 param_2, Model* mdl);
extern s8 gEvtFieldKinds[][12];
KwlnTask* K_VPad_CreateFieldEditorTask(KwlnTask* parent);
void FUN_0038b6e0(EvtEventWork* work, s32 delta, s32 firstFrame);
void FUN_0038b960(EvtEventWork* work, s32 frame, s32 delta);
void FUN_0038bc70(EvtEventWork* work, s32 from, s32 delta);
void FUN_00393f30(EvtEventWork* work, void* (*update)(KwlnTask* task));
void FUN_0038b140(struct EvtLightBurst* burst);
KwlnTask* FUN_00397f80(u32 eventId, u32 variantId, u32 field14, u32 useAllocatedTables);
EvtSceneSource* FUN_00394270(void);
void FUN_003942f0(EvtMessageWindow* window, EvtSceneSource* source, u32 word34, u32 word38, u32 word3c);
u32 evtCutinGetSequenceIndex(EvtEventWork* work);
u32 FUN_00397520(EvtEventWork* work, s32* outCount);
s32 FUN_003bd8b0(u32 majorNo, u32 minorNo, u32 sequenceIndex);
void FUN_00361070(EvtEventWork* work);
extern EvtMotionMatrix D_00958440;
extern u32 DAT_00958470[];
extern u32 DAT_009584a4[];
extern u32 DAT_009584d0[];
extern u32 DAT_009584fc[];
extern u32 DAT_0095852c[];
extern u32 DAT_0095855c[];
extern u32 DAT_00958580[];
extern u32 uGpffffb900;
extern u32 uGpffffb904;
void FUN_0038d560(s32 param04, s32 type, Resrc* res, f32* first, f32* second, f32* third);
void FUN_00397030(s32 slot);
u32 FUN_00396ed0(s32 slot);
u32 FUN_00396e30(s32 slot);
void func_00396f50(s32 slot);
s32 FUN_00396c70(s32 slot, s32 x, s32 y, s32 a, s32 b, s32 c, s32 d);
u32 FUN_00397870(EvtEventWork* work, s32 index, s32* outA, s32* outB, s32* outC, s32* outD);
void FUN_0039eb90(void);
void FUN_003bb340(void);
void FUN_0039e7c0(void);
extern Model* pGpffffb8f8;
extern u16 uGpffffb8fc;
void FUN_00386110(RwV3d** outPosition, RwV3d** outTarget);
void FUN_00386210(RwV3d** outPosition, RwV3d** outTarget);
void FUN_00386390(u16** outTable, s32** outFirst, s32** outSecond, s32** outValue);
void FUN_0038a620(EvtEventWork* work, s32 slot);
extern s32 gEvtPausedFlag;
extern int gEvtWindowIdleFrames;
extern u32 DAT_007ce5f4;
const char* const gEvtCEventModeNames[14] = {"HIRU SASO", "BASHO2SAS", "PARA UPDW", "HOLYHOGO", "HANDENWA", "UWAKI HAK", "MORAU PRE", "AGERU PRE", "HIDUKEMES", "CARDEFF", "GAMEOVER", "HAVEPERU", "LVUPMES", "PERUKOE"};
const char* gEvtFieldobjModeNames[2] = {"DISP", "ANIM"};
const char* gEvtFieldeffModeNames[1] = {"DISPONOFF"};
static const char* const sAdxSeCommandNames[4] = {"PLAY CH0", "STOP CH0", "PLAY CH1", "STOP CH1"};
static const char* const sYesNoDeleteAllNames[3] = {"YES", "NO", "YES ALL DELETE"};
static const char* const sNormalAddSubNames[3] = {"NORMAL", "ADD", "SUB"};
static const char* const sAdxBgmCommandNames[7] = {"PLAY", "FADEIN", "FADEOUT", "TRANS", "VOLDOWN", "VOLUP", "ALLSTOP"};
static const char* const sUnitModeNames[11] = {"DISP", "POS CHANGE D", "MOTION CHANGE", "POS CHANGE", "ROT CHANGE", "ICON DISP", "KUBI", "MODEL ATTACH", "ALPHA CHANGE", "SHADOW ONOFF", "SCALE CHANGE"};
static const char* const sBUpModeNames[7] = {"LOAD", "FADEOUT", "KUCHI", "MEPACHI", "LOAD", "START", "RELEASE"};
static const char* const sKomaModeNames[3] = {"LOAD", "START", "RELEASE"};
static const char* const sP3effModeNames[4] = {"CREATE", "MOVE DIRECT", "DELETE", "ALPHA"};
static const char* const sCondOnNames[6] = {"KAZE", "KAZEGIMI", "HIROU", "TUUJOU", "KOUTYOU", "ZEKKOUTYOU"};
static const char* sOffOnNames[2] = {"OFF", "ON"};
static const char* sOnOffNames[2] = {"ON", "OFF"};
static const char* sFadeInOutNames[2] = {"FADE IN", "FADE OUT"};
static const char* sCtlCamModeNames[2] = {"MOVE DIRECT", "ACTIVE"};
static const char* sStartStopNames[2] = {"START", "STOP"};
static const char* sSlightDrawNames[2] = {" --", "1STOP DRAW"};
static const char* sDownUpNames[2] = {"DOWN", "UP"};
static const char* sCaptureDrawNames[2] = {"CAPTURE", "DRAW"};
static const char* sBistaInOutNames[2] = {"BISTA IN", "BISTA OUT"};
static const char* sHighLowNames[2] = {"HIGH", "LOW"};
static const char* sFadeOutInNames[2] = {"FADE OUT", "FADE IN"};
static const char* sNormalEndStopNames[2] = {"NORMAL", "END STOP"};
static const char* sMessageFadesyncWaitNames[2] = {"MESSAGE WAIT", "FADESYNC WAIT"};
static const char* sStopNoStopNames[2] = {"STOP", "NO STOP"};
static const char* sNoKeyfreeKeyfreeNames[2] = {"NO KEYFREE", "KEYFREE"};
static const char* sKuchiMepachiOffOnNames[2] = {"OFF", "ON"};
static const char* sYesNoNames[2] = {"YES", "NO"};
static const char* sNoYesNames[2] = {"NO", "YES"};
static const char* sNormalGameoverNames[2] = {"NORMAL", "GAMEOVER"};
 
 
 
 

u32 FUN_003976f0(EvtEventWork* work, s32 subIndex, u32* outFirst, u32* outSecond);
extern u32 FUN_003b9550(u16 resId, int enabled);
extern u32 MT_Scene_SetResActive(Resrc* res, s32 enabled);
extern void mtMiscAppendEntry(EvtEffectTable* table, u32 resourceData);
/* Scene resource entry owned by the event main task (partial layout). */
typedef struct MtEvtResEntry {
  s32 type;                     /* 0x00. 1 or 0x30 for placed scene resources */
  u8 unk_04[8];
  u32 resId;                    /* 0x0c */
  u8 unk_10[0x2c];
  RwV3d position;               /* 0x3c */
  RwV3d rotation;               /* 0x48 */
  u8 unk_54[3];
  u8 colorParam;                /* 0x57 */
  u8 unk_58[0xc];
  u32 unk_64;                   /* 0x64 */
  u8 unk_68[0x2c];
  struct MtEvtResEntry *next;   /* 0x94 */
} MtEvtResEntry;

/* Event main task work area (partial layout). */
typedef struct MtEvtMain {
  u32 unk_00;
  u32 flags;                    /* 0x04 */
  u8 unk_08[8];
  s32 sceneId;                  /* 0x10 */
  u8 unk_14[0x6c];
  s32 count;                    /* 0x80 */
  MtEvtResEntry *head;          /* 0x84 */
  MtEvtResEntry *tail;          /* 0x88 */
} MtEvtMain;

void FUN_00366660(u32 frame, Resrc* resource, EvtNode* node, EvtEventWork* work, u32 unused);
void FUN_00366970(u32 param_1, EvtEventWork* work);
void evtMenuClearSlots(void);
void FUN_00386d50(EvtEventWork* work);











// FUN_00361140
static void FUN_00361140(EvtNode* node, EvtChildNode* child)
{
    EvtChildNode* cur;

    cur = node->childHead;
    if (cur == NULL) {
        node->childHead = child;
        node->childTail = child;
        child->next = NULL;
        child->prev = NULL;
    } else {
        for (; cur != NULL; cur = cur->next) {
            if (child->start < cur->start) {
                if (cur->prev == NULL) {
                    node->childHead = child;
                    cur->prev = child;
                    child->prev = NULL;
                    child->next = cur;
                } else {
                    cur->prev->next = child;
                    child->prev = cur->prev;
                    child->next = cur;
                    cur->prev = child;
                }
                break;
            }
        }
        if (cur == NULL) {
            node->childTail->next = child;
            child->prev = node->childTail;
            child->next = NULL;
            node->childTail = child;
        }
    }
    node->childCount++;
}

/* Unlink a child from its node's list. Retail expands it into the sort loop of FUN_00361270 and
 * also keeps the out-of-line copy FUN_00361200 that FUN_00361980 calls. */
static inline void evtNodeUnlinkChild(EvtNode* node, EvtChildNode* child)
{
    if (child->prev == NULL) {
        node->childHead = child->next;
    } else {
        child->prev->next = child->next;
    }
    if (child->next == NULL) {
        node->childTail = child->prev;
    } else {
        child->next->prev = child->prev;
    }
    child->prev = NULL;
    child->next = NULL;
    node->childCount--;
}

// FUN_00361200
void FUN_00361200(EvtNode* node, EvtChildNode* child)
{
    evtNodeUnlinkChild(node, child);
}

// FUN_00361270
static void FUN_00361270(EvtNode* node)
{
    EvtChildNode* cur;
    EvtChildNode* later;

    if (node == NULL) {
        return;
    }
    for (cur = node->childHead; cur != NULL; cur = cur->next) {
        for (later = cur->next; later != NULL; later = later->next) {
            if (cur->start > later->start) {
                evtNodeUnlinkChild(node, later);
                FUN_00361140(node, later);
                cur = later;
                break;
            }
        }
    }
}

// FUN_00361350
EvtChildNode* FUN_00361350(EvtNode* record, s32 start, EvtEventWork* table)
{
  EvtChildNode* child;
  void* status;
  EvtPayloadCopy scratch;
  f32 first;
  f32 second;

  status = 0;
  switch (record->kind) {
  case 10:
    status = FUN_00386ae0(0x30, 9);
    if (status == 0) {
      K_Assert("mt_evtMain.c", 0x207);
    }
    FUN_0038c540(table, record, start, status, &first, &second);
    break;
  case 0x18:
    break;
  case 0x19:
    break;
  }

  child = (EvtChildNode*)FUN_00386ae0(0x54, 8);
  if (child == 0) {
    K_Assert("mt_evtMain.c", 0x232);
  }
  memset(child, 0, 0x54);
  child->start = (u16)start;
  child->unk_04 = 0xffffffff;
  child->ownedBlock40 = NULL;
  child->kind = record->kind;
  FUN_00361140(record, child);

  switch (record->kind) {
  case 2:
    child->payload.kindCamera.float00Camera = 0.5235988f;
    child->unk_04 = FUN_00361fe0(table->shortNames[record->word08], table);
    break;
  case 1:
    child->unk_04 = FUN_00361fe0(table->shortNames[record->word08], table);
    child->payload.kindUnit.mode = 0;
    child->payload.kindUnit.byte06Unit = 0;
    child->payload.kindUnit.byte07Unit = 0x14;
    break;
  case 0x30:
    child->payload.kindPackUnit.mode = 0;
    child->payload.kindPackUnit.byte20 = record->param04;
    break;
  case 3:
    child->unk_04 = FUN_00361fe0(table->shortNames[record->word08], table);
    child->payload.kindD3p.byte00 = 0xff;
    child->payload.kindD3p.half02 = 0;
    child->payload.kindD3p.byte04D3p = 0;
    child->payload.kindD3p.byte05D3p = 0xff;
    child->payload.kindD3p.half06 = 0xffff;
    child->payload.kindD3p.half08D3p = 0;
    break;
  case 4:
  case 5:
  case 7:
  case 8:
  case 0xb:
  case 0xd:
  case 0xe:
  case 0xf:
  case 0x10:
  case 0x11:
  case 0x13:
  case 0x17:
  case 0x19:
  case 0x1b:
  case 0x1c:
  case 0x1d:
  case 0x1e:
  case 0x1f:
  case 0x20:
  case 0x22:
  case 0x25:
  case 0x26:
  case 0x28:
  case 0x2a:
  case 0x2b:
  case 0x2c:
  case 0x2d:
  case 0x2e:
  case 0x2f:
  case 0x31:
  case 0x32:
    break;
  case 0x12:
    child->unk_04 = FUN_00361fe0(table->shortNames[record->word08], table);
    child->payload.kindBed.half00Bed = 0;
    child->payload.kindBed.half02 = 0xffff;
    child->payload.kindBed.byte00Bed = 0;
    break;
  case 0x14:
  case 0x15:
    child->unk_04 = FUN_00361fe0(table->shortNames[record->word08], table);
    child->payload.kindMg2.byte00 = 0xff;
    child->payload.kindMg2.byte01 = 0;
    child->payload.kindMg2.half02 = 0;
    child->payload.kindMg2.byte04 = 0xff;
    child->payload.kindMg2.byte05 = 0xff;
    child->payload.kindMg2.byte06 = 0xff;
    child->payload.kindMg2.byte07 = 0xff;
    child->payload.kindMg2.half08 = 0;
    break;
  case 0x1a:
    child->unk_04 = FUN_00361fe0(table->shortNames[record->word08], table);
    child->payload.kindEpl.byte00 = 0xff;
    child->payload.kindEpl.half02 = 0;
    child->payload.kindEpl.byte04 = 0;
    child->payload.kindEpl.byte05 = 0xff;
    child->payload.kindEpl.half06 = 0xffff;
    child->payload.kindEpl.half08 = 0;
    break;
  case 9:
    child->unk_04 = FUN_00361fe0(table->shortNames[record->word08], table);
    child->payload.kindLight.half00 = 0xffff;
    child->payload.kindLight.half02 = 1;
    break;
  case 0xc:
    child->payload.kindFf.half00 = 1;
    child->payload.kindFf.half02 = 0x80;
    child->payload.kindFf.word04 = 0;
    break;
  case 0x16:
    child->payload.kindFbokasi.half00 = 1;
    break;
  case 10:
    child->ownedBlock48 = status;
    child->payload.kindSlight.float00 = first;
    child->payload.kindSlight.float04 = second;
    child->payload.kindSlight.half08 = record->param04;
    child->unk_04 = 0;
    break;
  case 6:
    child->payload.kindFade.half00 = 0;
    child->payload.kindFade.half02 = 0xffff;
    break;
  case 0x18:
    child->unk_04 = FUN_00361fe0(table->shortNames[record->word08], table);
    memset(&scratch, 0, 0x20);
    child->payload.kindTmx.byte00Tmx = scratch.word14;
    child->payload.kindTmx.byte01Tmx = scratch.word18;
    child->payload.kindTmx.half04 = scratch.word00;
    child->payload.kindTmx.half06 = scratch.word04;
    child->payload.kindTmx.byte08 = scratch.byte08;
    child->payload.kindTmx.byte09 = scratch.byte09;
    child->payload.kindTmx.byte0a = scratch.byte0a;
    child->payload.kindTmx.byte0b = scratch.byte0b;
    child->payload.kindTmx.float0c = scratch.value10;
    child->payload.kindTmx.float10 = scratch.value0c;
    child->payload.kindTmx.byte14 = scratch.word1c;
    break;
  case 0x21:
    child->payload.kindCtlCam.half00 = 0x1e;
    child->payload.kindCtlCam.word08CtlCam = 0;
    child->payload.kindCtlCam.float0c = 640.0f;
    child->payload.kindCtlCam.float10 = -780.0f;
    child->payload.kindCtlCam.float14 = 32.0f;
    child->payload.kindCtlCam.word18CtlCam = 0;
    child->payload.kindCtlCam.float1cCtlCam = 35.0f;
    break;
  case 0x23:
    child->payload.kindBUp.byte01 = record->param04;
    if (record->param04 == 1) {
      child->payload.kindBUp.half04BUp = 0x17c;
    }
    break;
  case 0x24:
    child->payload.kindKoma.byte01 = record->param04;
    break;
  case 0x27:
    child->payload.kindKeyfree.byte00 = 0;
    break;
  case 0x29:
    child->payload.kindCEvent.mode = 0;
    if (child->payload.kindCEvent.mode == 0) {
      FUN_0038d790(child);
    }
    break;
  default:
    K_Assert("mt_evtMain.c", 0x375);
    break;
  }
  return child;
}

// FUN_00361830
EvtChildNode* FUN_00361830(EvtEventWork* menu)
{
    EvtChildNode* child;
    s32 index;
    s32 target;

    if (menu->node == NULL) {
        child = NULL;
    } else {
        child = menu->node->childHead;
        index = 0;
        target = menu->cursor + menu->scroll;
        while (index < target && child != NULL) {
            child = child->next;
            index++;
        }
    }
    return child;
}


// FUN_00361890
void FUN_00361890(EvtNode* node, EvtChildNode* child)
{
    if (child->prev == NULL) {
        node->childHead = child->next;
    }
    else {
        child->prev->next = child->next;
    }
    if (child->next == NULL) {
        node->childTail = child->prev;
    }
    else {
        child->next->prev = child->prev;
    }
    child->prev = NULL;
    child->next = NULL;
    node->childCount = node->childCount - 1;
    if (child->ownedBlock48 != NULL) {
        if (node->kind != 0x12) {
            FUN_00386b70(child->ownedBlock48, 9, 0);
        }
        child->ownedBlock48 = NULL;
    }
    if (child->ownedBlock40 != NULL) {
        FUN_00386b70(child->ownedBlock40, 10, 0x130);
        child->ownedBlock40 = NULL;
    }
    FUN_00386b70(child, 8, 0x54);
}


// Transferred the matched node-walk shape: hoist the bound once, then advance
// the link before incrementing the counter. This improves nd216 -> nd189 at
// unchanged size 480/480; hidden-argument probes reached 504/480 and were reverted.
// FUN_00361980
void FUN_00361980(EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;
    s32 index;
    s32 limit;

    node = work->node;
    if (node == NULL) {
        K_Assert("mt_evtMain.c", 0x3f5);
    }
    if (work->node == NULL) {
        child = NULL;
    } else {
        child = work->node->childHead;
        index = 0;
        limit = work->cursor + work->scroll;
        while (index < limit && child != NULL) {
            child = child->next;
            index++;
        }
    }

    switch (node->kind) {
    case 3:
    case 0x1a:
    case 0x14:
    case 0x15:
        if (child->payload.init.byte00 >= 0) {
            FUN_00362100(child->payload.init.byte00, work);
        }
        break;
    case 0x12:
        FUN_00362110(child);
        break;
    }

    FUN_00361200(node, child);
    if (child->ownedBlock48 != NULL) {
        if (node->kind != 0x12) {
            FUN_00386b70(child->ownedBlock48, 9, 0);
        }
        child->ownedBlock48 = NULL;
    }
    if (child->ownedBlock40 != NULL) {
        FUN_00386b70(child->ownedBlock40, 10, 0x130);
        child->ownedBlock40 = NULL;
    }
    FUN_00386b70(child, 8, 0x54);

    if (work->cursor == 0) {
        if (work->scroll > 0) {
            work->scroll--;
        }
    } else if (work->scroll > 0) {
        work->scroll--;
    } else {
        work->cursor--;
    }
}


// FUN_00361B60
static void FUN_00361b60(EvtNode* node, EvtEventWork* work)
{
    EvtNode* cur;

    cur = work->nodeList;
    if (cur == NULL) {
        work->nodeList = node;
        work->nodeTail = node;
        node->next = NULL;
        node->prev = NULL;
    } else {
        for (; cur != NULL; cur = cur->next) {
            if (sNodeKindOrder[node->kind] < sNodeKindOrder[cur->kind]) {
                if (cur->prev == NULL) {
                    work->nodeList = node;
                    cur->prev = node;
                    node->prev = NULL;
                    node->next = cur;
                } else {
                    cur->prev->next = node;
                    node->prev = cur->prev;
                    node->next = cur;
                    cur->prev = node;
                }
                break;
            }
        }
        if (cur == NULL) {
            work->nodeTail->next = node;
            node->prev = work->nodeTail;
            node->next = NULL;
            work->nodeTail = node;
        }
    }
    work->nodeCount++;
}


// FUN_00361c30
static void FUN_00361c30(EvtNode* node, EvtEventWork* work)
{
    if (node->prev == NULL) {
        work->nodeList = node->next;
    } else {
        node->prev->next = node->next;
    }
    if (node->next == NULL) {
        work->nodeTail = node->prev;
    } else {
        node->next->prev = node->prev;
    }
    node->prev = NULL;
    node->next = NULL;
    work->nodeCount--;
}


static inline void evtInitNode(EvtNode* allocated, s32 kind, EvtEventWork* work)
{
    memset(allocated, 0, 0x9c);
    allocated->kind = kind;
    allocated->word08 = -1;
    allocated->flags = 0;
    allocated->word64 = 0;
    switch (kind) {
    case 0x30:
        allocated->byte22 = -1;
        break;
    }
    FUN_00361b60(allocated, work);
}

// FUN_00361CA0
EvtNode* FUN_00361ca0(s32 kind, EvtEventWork* work)
{
    EvtNode* node;

    node = FUN_00386ae0(0x9c, 7);
    if (node == NULL) {
        return NULL;
    }
    evtInitNode(node, kind, work);
    return node;
}


static inline void evtNodeSetResource(EvtNode* node, u16 resId, Resrc* resource)
{
    Resrc* res;

    if (node != NULL) {
        node->flags = resId;
        res = MT_Scene_GetRes(node->flags);
        if (res != NULL) {
            node->resFlags = res->flags;
        }
        else {
            node->resFlags = 0;
        }
        node->boundResource = resource;
    }
}

// FUN_00361D60
void FUN_00361d60(EvtNode* node, u16 resId, Resrc* resource)
{
    evtNodeSetResource(node, resId, resource);
}


// FUN_00361DD0
EvtNode* FUN_00361dd0(u32 kind, EvtEventWork* work, u16 resId, Resrc* resource)
{
  EvtNode* node;
  EvtNode* allocated;

  allocated = FUN_00386ae0(0x9c, 7);
  if (allocated == NULL) {
    node = NULL;
  } else {
    evtInitNode(allocated, kind, work);
    node = allocated;
  }
  /* The shared resource setter keeps its own NULL guard for standalone calls. */
  if (node != NULL) {
    evtNodeSetResource(node, resId, resource);
  }
  return node;
}


// FUN_00361ee0
s32 func_00361ee0(s32 kind, EvtEventWork* work)
{
    s32 count;
    EvtNode* node;
  EvtNode* matched;

    count = 0;
    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == kind) {
            count++;
        }
    }
    return count;
}


// FUN_00361f20
s32 func_00361f20(EvtEventWork* work)
{
    s32 count;
    EvtNode* node;
  EvtNode* matched;

    count = 0;
    for (node = work->nodeList; node != NULL; node = node->next) {
        count++;
    }
    return count;
}


/* W367 pragma probe: opt_loop_invariants on nd 61 -> 36; off nd 61; object 116/128. */
#pragma opt_loop_invariants on
// FUN_00361F60
s32 func_00361f60(s32 mode, EvtEventWork* work)
{
    s32 total;
    EvtNode* node;
  EvtNode* matched;

    total = 0;
    for (node = work->nodeList; node != NULL; node = node->next) {
        if (mode == 2) {
            if (node->kind == 5) {
                continue;
            }
            if (node->kind == 0x13) {
                continue;
            }
        } else if (mode == 3) {
            if (node->kind != 5 && node->kind != 0x13) {
                continue;
            }
        } else {
            continue;
        }
        total += node->childCount;
    }
    return total;
}


#pragma opt_loop_invariants reset
// Short-name lookup of FUN_00361fe0: its own assertion line (0x571) sits before the
// caller's (0x58b), and a hit leaves the search through the inlined return.
static inline s32 evtFindShortName(const char* name, EvtEventWork* work)
{
    s32 i;

    if (name == NULL) {
        K_Assert("mt_evtMain.c", 0x571);
    }
    for (i = 0; i < work->shortNameCount; i++) {
        if (FUN_00524128(name, &work->shortNames[i][0]) == 0) {
            return i;
        }
    }
    return -1;
}

// FUN_00361FE0
int FUN_00361fe0(const char* name, EvtEventWork* work)
{
    s32 index;

    if (name == NULL) {
        K_Assert("mt_evtMain.c", 0x58b);
    }
    index = evtFindShortName(name, work);
    if (index >= 0) {
        return index;
    }
    index = work->shortNameCount;
    if (index > 0) {
        K_Assert("mt_evtMain.c", 0x592);
    }
    FUN_00524270(&work->shortNames[index][0], name);
    work->shortNameCount++;
    return index;
}


// FUN_00362100


void FUN_00362100(s32 value, EvtEventWork* work)



{

  return;

}


// FUN_00362110


void FUN_00362110(EvtChildNode* child)



{

  return;

}


// FUN_00362120
void FUN_00362120(s32 mode, s32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    Resrc* res;
    u16 resId;
    ResrcManager* manager;

    manager = MT_Scene_GetResManager();
    if (manager != NULL) {
        for (node = work->nodeList; node != NULL; node = node->next) {
            if (node->kind == 1 || node->kind == 0x30) {
                resId = node->flags;
                if (resId != 0) {
                    if (node->word64 == 1) {
                        MT_Scene_SetResEnabledById(resId, 0);
                    }
                    else if (mode == 0) {
                        MT_Scene_SetResEnabledById(resId, 1);
                    }
                    else {
                        MT_Scene_SetResEnabledById(resId, 0);
                    }
                }
            }
        }
        for (res = MT_Scene_GetResListHead(7); res != NULL; res = res->next) {
            if (mode == 0) {
                MT_Scene_SetResEnabledById(res->resTypeId, 1);
            }
            else {
                MT_Scene_SetResEnabledById(res->resTypeId, 0);
            }
        }
    }
}


// FUN_00362240
void FUN_00362240(EvtEventWork* work)
{
    if (work->mode77c == 1) {
        FUN_00362120(0, work->frame, work);
    }
    else {
        FUN_00362120(1, work->frame, work);
    }
}


#pragma push
#pragma opt_loop_invariants on
// FUN_00362290
EvtChildNode* FUN_00362290(EvtEventWork* work)
{
    EvtChildNode* best;
    EvtChildNode* child;
    EvtNode* node;
  EvtNode* matched;
    s32 bestDelta;
    s32 delta;

    best = NULL;
    bestDelta = 99999;
    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == 2) {
            for (child = node->childHead; child != NULL; child = child->next) {
                if (work->frame < (s32)child->start) {
                    delta = child->start - work->frame;
                    if (delta < bestDelta) {
                        bestDelta = delta;
                        best = child;
                    }
                }
            }
        }
    }
    return best;
}
#pragma pop


#pragma push
#pragma opt_loop_invariants on
// FUN_00362310
EvtChildNode* FUN_00362310(EvtEventWork* work)
{
    EvtChildNode* nearest;
    EvtChildNode* child;
    EvtNode* node;
  EvtNode* matched;
    s32 nearestDistance;
    s32 distance;

    nearest = NULL;
    nearestDistance = 99999;
    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == 2) {
            for (child = node->childHead; child != NULL; child = child->next) {
                if (work->frame > (s32)child->start) {
                    distance = work->frame - child->start;
                    if (distance < nearestDistance) {
                        nearestDistance = distance;
                        nearest = child;
                    }
                }
            }
        }
    }
    return nearest;
}
#pragma pop

// FUN_00362390
void FUN_00362390(EvtEventWork* work)
{
    EvtChildNode* child;
    s32 step;
    s32 target;
    s32 limit;

    step = 0;
    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 2) != 0) {
        child = FUN_00362290(work);
        if (child != NULL) {
            step = child->start - work->frame;
        }
    }
    else {
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & 1) != 0) {
            child = FUN_00362310(work);
            if (child != NULL) {
                step = child->start - work->frame;
            }
        }
        else {
            if (((gPads[HPAD_PORT_1].btn[0].pressed & 0x2000) != 0) &&
                ((gPads[HPAD_PORT_1].btn[0].justReleased & 8) != 0) &&
                (work->frame > 0)) {
                step = 100;
            }
            else if (((gPads[HPAD_PORT_1].btn[0].pressed & 0x8000) != 0) &&
                     ((gPads[HPAD_PORT_1].btn[0].justReleased & 4) != 0) &&
                     (work->frame > 0)) {
                step = -100;
            }
            else if (((gPads[HPAD_PORT_1].btn[0].justReleased & 0x8000) != 0) &&
                     (work->frame > 0)) {
                step = -1;
            }
            else if (((gPads[HPAD_PORT_1].btn[0].justReleased & 0x2000) != 0) &&
                     (work->frame < (s32)work->limit - 1)) {
                step = 1;
            }
            else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 4) != 0) {
                step = -10;
            }
            else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 8) != 0) {
                step = 10;
            }
            else if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x100) != 0) {
                if (work->frame != work->startFrame) {
                    step = work->startFrame - work->frame;
                    work->flags &= ~0x20;
                    work->flags &= ~0x8000;
                }
            }
        }
    }
    if (step != 0) {
        FUN_00362fa0(work);
        target = work->frame + step;
        if (target < 0) {
            target = 0;
        }
        limit = work->limit - 1;
        if (limit < target) {
            target = limit;
        }
        FUN_0038c830(work, target);
        work->value28 = target;
        work->flag24 = 1;
        if (0 < step) {
            FUN_003b83d0(step);
        }
    }
}


// FUN_003625E0
void FUN_003625e0(EvtEventWork* unused)
{
    RwV3d step;
    RwV3d forward = {0.0f, 0.0f, 1.0f};
    RwV3d axisY = {0.0f, 1.0f, 0.0f};
    RwV3d axisX = {1.0f, 0.0f, 0.0f};
    RwMatrix matrix;
    Resrc* res;

    if (FUN_0038a0b0(unused) == 1 && (res = MT_Scene_GetRes(0x1e59)) != NULL) {
        matrix.at.z = 1.0f;
        matrix.up.y = 1.0f;
        matrix.right.x = 1.0f;
        matrix.up.x = 0.0f;
        matrix.right.z = 0.0f;
        matrix.right.y = 0.0f;
        matrix.at.y = 0.0f;
        matrix.at.x = 0.0f;
        matrix.up.z = 0.0f;
        matrix.pos.z = 0.0f;
        matrix.pos.y = 0.0f;
        matrix.pos.x = 0.0f;
        matrix.flags |= 0x20003;
        RwMatrixRotate(&matrix, &axisX, res->rotation.x, rwCOMBINEPOSTCONCAT);
        RwMatrixRotate(&matrix, &axisY, res->rotation.y, rwCOMBINEPOSTCONCAT);
        RwMatrixTranslate(&matrix, &res->position, rwCOMBINEPOSTCONCAT);
        RwV3dTransformVector(&step, &forward, &matrix);
        if (gPads[HPAD_PORT_1].lstickY < 0x3c) {
            res->position.x = res->position.x + 13.0f * step.x;
            res->position.y = res->position.y + 13.0f * step.y;
            res->position.z = res->position.z + 13.0f * step.z;
        } else if (gPads[HPAD_PORT_1].lstickY > 0xbb) {
            res->position.x = res->position.x - 13.0f * step.x;
            res->position.y = res->position.y - 13.0f * step.y;
            res->position.z = res->position.z - 13.0f * step.z;
        }
        if (gPads[HPAD_PORT_1].lstickX < 0x3c) {
            res->rotation.y += 2.5f;
        } else if (gPads[HPAD_PORT_1].lstickX > 0xbb) {
            res->rotation.y -= 2.5f;
        } else if (gPads[HPAD_PORT_1].rstickX < 0x3c) {
            res->rotation.y += 2.5f;
        } else if (gPads[HPAD_PORT_1].rstickX > 0xbb) {
            res->rotation.y -= 2.5f;
        } else if (gPads[HPAD_PORT_1].rstickY < 0x3c) {
            res->rotation.x += 2.5f;
        } else if (gPads[HPAD_PORT_1].rstickY > 0xbb) {
            res->rotation.x -= 2.5f;
        }
    }
}


static const RwV3d sCameraLookAxis = {0.0f, 0.0f, 1.0f};
static const RwV3d sCameraSideAxis = {1.0f, 0.0f, 0.0f};
static const RwV3d sCameraSpinAxis = {0.0f, 1.0f, 0.0f};
static const RwV3d sCameraTiltAxis = {1.0f, 0.0f, 0.0f};
extern s32 gEvtDebugCameraLastView;
extern s32 gEvtDebugCameraViewStep;
extern s32 func_0038a0b0(void);
extern s32 func_001a11d0(void);
extern RwMatrix* func_001a1150(void);
extern f32 func_001a1190(void);
/* Event debug camera: the stick moves the scene camera resource 0x1e59 along its own axes (forward/side vectors are the
 * two lookAxis/sideAxis constants rotated by the camera), the pad flags raise/lower it and change the fov, and the
 * select-style combination cycles through three stored viewpoints (gEvtDebugCameraViewStep is the step, gEvtDebugCameraLastView the last one).
 * The stack slots follow the declaration order: the 16-byte vectors sit in reverse declaration order above the two matrices,
 * so `forward` (read by the stick code) is declared first and `positionOut`/`rotationOut` (the stored-viewpoint decode) last. */
// FUN_003628F0
void FUN_003628f0(EvtEventWork* unused)
{
    f32 fov;
    ResrcType07* res;
    RwV3d forward;
    RwV3d lookAxis;
    RwV3d sideAxis;
    RwV3d side;
    RwV3d spinAxis;
    RwV3d tiltAxis;
    RwV3d rotationOut;
    RwV3d positionOut;
    RwMatrix cameraMatrix;
    RwMatrix fieldMatrix;

    lookAxis = sCameraLookAxis;
    sideAxis = sCameraSideAxis;
    spinAxis = sCameraSpinAxis;
    tiltAxis = sCameraTiltAxis;
    if (func_0038a0b0() == 1) {
        res = (ResrcType07*)MT_Scene_GetRes(0x1e59);
        if (res != NULL) {
            RwMatrixSetIdentity(&cameraMatrix);
            RwMatrixRotate(&cameraMatrix, &tiltAxis, 0.0f, rwCOMBINEPOSTCONCAT);
            RwMatrixRotate(&cameraMatrix, &spinAxis, res->base.rotation.y, rwCOMBINEPOSTCONCAT);
            RwMatrixTranslate(&cameraMatrix, &res->base.position, rwCOMBINEPOSTCONCAT);
            RwV3dTransformVector(&forward, &lookAxis, &cameraMatrix);
            RwV3dTransformVector(&side, &sideAxis, &cameraMatrix);
            if (gPads[HPAD_PORT_1].btn[0].pressed & 0x10) {
                if (gPads[HPAD_PORT_1].btn[0].justReleased & 8) {
                    switch (gEvtDebugCameraViewStep) {
                    case 1:
                        res->base.position.y = 755.0f;
                        res->base.rotation.x = 20.0f;
                        res->base.rotation.y = 217.0f;
                        res->base.rotation.z = 0.0f;
                        res->value100 = 35.0f;
                        gEvtDebugCameraLastView = 1;
                        gEvtDebugCameraViewStep = 2;
                        return;
                    case 2:
                        res->base.position.y = 500.0f;
                        res->base.rotation.x = 21.0f;
                        res->base.rotation.y = 109.0f;
                        res->base.rotation.z = 0.0f;
                        res->value100 = 35.0f;
                        gEvtDebugCameraLastView = 2;
                        if (func_001a11d0() == 0) {
                            gEvtDebugCameraViewStep = 0;
                            return;
                        }
                        gEvtDebugCameraViewStep = 3;
                        return;
                    case 3:
                        gEvtDebugCameraViewStep = 0;
                        gEvtDebugCameraLastView = 3;
                        if (func_001a11d0() == 1) {
                            fov = func_001a1190();
                            fieldMatrix = *func_001a1150();
                            func_003b7ac0(&fieldMatrix, &rotationOut, &positionOut);
                            res->value100 = fov;
                            res->base.position = positionOut;
                            res->base.rotation = rotationOut;
                            return;
                        }
                        break;
                    default:
                    case 0:
                        res->base.position.y = 500.0f;
                        res->base.rotation.x = 26.0f;
                        res->base.rotation.y = 118.0f;
                        res->base.rotation.z = 0.0f;
                        res->value100 = 35.0f;
                        gEvtDebugCameraLastView = 0;
                        gEvtDebugCameraViewStep = 1;
                        return;
                    }
                }
            } else {
                gEvtDebugCameraLastView = 0;
                gEvtDebugCameraViewStep = 0;
                if (gPads[HPAD_PORT_1].lstickY < 0x3c) {
                    res->base.position.x = res->base.position.x + 10.0f * forward.x;
                    res->base.position.y = res->base.position.y + 10.0f * forward.y;
                    res->base.position.z = res->base.position.z + 10.0f * forward.z;
                } else if (gPads[HPAD_PORT_1].lstickY > 0xbb) {
                    res->base.position.x = res->base.position.x - 10.0f * forward.x;
                    res->base.position.y = res->base.position.y - 10.0f * forward.y;
                    res->base.position.z = res->base.position.z - 10.0f * forward.z;
                }
                if (gPads[HPAD_PORT_1].lstickX < 0x3c) {
                    res->base.position.x = res->base.position.x + 10.0f * side.x;
                    res->base.position.y = res->base.position.y + 10.0f * side.y;
                    res->base.position.z = res->base.position.z + 10.0f * side.z;
                } else if (gPads[HPAD_PORT_1].lstickX > 0xbb) {
                    res->base.position.x = res->base.position.x - 10.0f * side.x;
                    res->base.position.y = res->base.position.y - 10.0f * side.y;
                    res->base.position.z = res->base.position.z - 10.0f * side.z;
                }
                if (gPads[HPAD_PORT_1].rstickX < 0x3c) {
                    res->base.rotation.y += 1.0f;
                } else if (gPads[HPAD_PORT_1].rstickX > 0xbb) {
                    res->base.rotation.y -= 1.0f;
                }
                if (gPads[HPAD_PORT_1].btn[0].justReleased & 4) {
                    res->base.position.y += 10.0f;
                } else if (gPads[HPAD_PORT_1].btn[0].justReleased & 1) {
                    res->base.position.y -= 10.0f;
                } else if (gPads[HPAD_PORT_1].rstickY < 0x3c) {
                    res->base.rotation.x += 1.0f;
                } else if (gPads[HPAD_PORT_1].rstickY > 0xbb) {
                    res->base.rotation.x -= 1.0f;
                }
                if (gPads[HPAD_PORT_1].btn[0].justReleased & 8) {
                    res->value100 = res->value100 + 1.0f;
                    return;
                }
                if (gPads[HPAD_PORT_1].btn[0].justReleased & 2) {
                    res->value100 = res->value100 - 1.0f;
                }
            }
        }
    }
}

// FUN_00362F20
void FUN_00362f20(EvtEventWork* work)
{
    u32 mode;

    if (MT_Scene_GetResManager() == NULL) {
        return;
    }

    mode = FUN_0038a0b0(work);

    switch (mode) {
    case 0:
        FUN_0038a0c0(work, 1);
        break;
    case 1:
        FUN_0038a0c0(work, 0);
        break;
    default:
        break;
    }
}


// FUN_00362FA0
void FUN_00362fa0(EvtEventWork* work)
{
    if (work->customData != NULL && evtMessageWindowIsOpen(&work->messageWindow) != 0) {
        evtMessageWindowResetTyped(&work->messageWindow);
    }
}


// FUN_00362FF0
void FUN_00362ff0(EvtEventWork* work)
{
    if (work != NULL && work->paused != 0) {
        FUN_00386d50(work);
    }
}


/* One-shot event node player (called once per node kind in the active window): C-EVENT, ADX_SE, SPU_SE, ADX_BGM, QUAKE, PADACT,
 * MOVIE and the four jump kinds. The empty cases are retail's: its dispatch is a beq chain over every kind, so the unhandled
 * ones are explicit (written in source order, the chain comes out reversed). The locals are block-scoped (retail keeps the counter
 * jump's `index` in $s1 and `value` in $s0, and the 12-byte `thresholds` array shares its 16-byte stack block with the s16 `outLinkId`
 * of the sasoi jump, which is why the frame is 0x60). The counter jump's loop reads one word past the three stored thresholds, as
 * retail does (`slti $a1, 4` over `lw 0x50($sp)`..`0x5c($sp)`). In the ADX_BGM switch, modes 4 and 5 are empty arms that jump to the
 * epilogue (jump table entries 4 and 5 point at 0x3638b4, only out-of-range modes reach the assert), and that call-free arm is what
 * puts the dispatch value in $v1 and the table base in $a0. */
typedef struct EvtSasoiRequest
{
    u8 unk_00[4];
    s32 month;                   // 0x04
    s32 day;                     // 0x08
    ComuSasoiCandidate entry;    // 0x0c
} EvtSasoiRequest;
/* Old-style on purpose (retail call shapes preserved): the definition in mt_evtCustomEvent.c takes (work, command), but the call at
 * 0x3631e8 (inside FUN_00363030, node kind 41) sets only $a0 (`daddu $4,$18,$0`) and leaves $a1 as the command pointer received by
 * FUN_00363030 itself, so the callee still sees the right second argument. A prototyped call would add a `daddu $5,$19,$0`. */
extern u32 FUN_0039e1b0();
extern u32 mtMiscPlayCue(s32 cueId);
extern u32 mtMiscStopSoundChannel(s16 channel, int fadeFrames);
extern void FUN_003bcc80(s32 kind);
extern void FUN_003bcbf0(u16 first, s16 second);
extern EvtSasoiRequest* FUN_003c2ee0(s32 comuId);
extern u8* FUN_003c3f40(u32 slot);
extern u8* FUN_003c3fe0(s32 socialLink);
extern s32 FUN_00172c50(s16* linkId);
extern void FUN_0039eef0(EvtMessageWindow* window, s32 channel, s32 value);
// FUN_00363030
void FUN_00363030(EvtNode* node, EvtChildNode* child, s32 frame, EvtEventWork* work)
{
    switch (node->kind) {
    case 0:
    case 1:
    case 2:
    case 6:
    case 12:
    case 10:
    case 11:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 22:
    case 23:
    case 27:
    case 3:
    case 26:
    case 20:
    case 21:
    case 18:
        break;
    case 41:
        if (frame == child->start) {
            FUN_0039e1b0(work);
        }
        break;
    case 5: {
        u32 paused;

        paused = (work->flags & 0x10) != 0;
        if (paused != 1 && frame == child->start) {
            printf("play AdxSe start frame=%d\n", frame);
            switch (child->payload.kindAdxSe.byte02) {
            case 0:
                FUN_003952d0(FUN_00386e10(work), child->payload.kindAdxSe.half00, 3);
                printf("play adx se %d\n", child->payload.kindAdxSe.half00);
                return;
            case 1:
                mtMiscStopSoundChannel(3, child->payload.kindAdxSe.half00);
                return;
            case 2:
                FUN_003952d0(FUN_00386e10(work), child->payload.kindAdxSe.half00, 4);
                return;
            case 3:
                mtMiscStopSoundChannel(4, child->payload.kindAdxSe.half00);
                return;
            }
        }
        break;
    }
    case 50:
        if (frame == child->start) {
            switch (child->payload.kindSpuSe.byte00) {
            case 0:
                sdkSndStartStream(1, child->payload.kindSpuSe.byte01, child->payload.kindSpuSe.byte02, child->payload.kindSpuSe.byte03);
                return;
            case 1:
                sdkSndStartStream(0, child->payload.kindSpuSe.byte01, child->payload.kindSpuSe.byte02, child->payload.kindSpuSe.byte03);
                return;
            }
        }
        break;
    case 19: {
        u32 paused;

        paused = (work->flags & 0x10) != 0;
        if (paused != 1 && frame == child->start) {
            switch (child->payload.kindAdxBgm.half00) {
            case 0:
                mtMiscPlayCue(child->payload.kindAdxBgm.half02);
                return;
            case 1:
                FUN_003952b0(FUN_00386e10(work), child->payload.kindAdxBgm.half02);
                return;
            case 2:
                H_Snd_StopBgmFade(0x78);
                return;
            case 3:
                FUN_003952a0(FUN_00386e10(work), child->payload.kindAdxBgm.half02);
                return;
            case 6:
                H_Snd_StopBgm();
                return;
            case 4:
            case 5:
                break;
            default:
                K_Assert("mt_evtMain.c", 0xa56);
                return;
            }
        }
        break;
    }
    case 7:
        if (child->unk_02 == 0 && child->payload.kindQuake.half00 == 0) {
            work->flags &= ~2;
            FUN_003bcc80(7);
            return;
        }
        if (frame == child->start) {
            work->flags |= 2;
            FUN_003bcbf0(child->unk_02, child->payload.kindQuake.half00);
            return;
        }
        break;
    case 28:
        if (frame == child->start) {
            s8 padMode;

            padMode = child->payload.kindPadact.mode;
            if (padMode == 0) {
                H_Pad_StartRumblePattern(child->payload.kindPadact.half04Padact, child->payload.kindPadact.half06Padact,
                                         child->payload.kindPadact.half08Padact, child->payload.kindPadact.half0aPadact);
                return;
            } else if (padMode == 1) {
                H_Pad_StopRumble();
                return;
            }
        }
        break;
    case 29:
        if (work->closeTask != NULL) {
            if (kwlnTaskExists(work->closeTask) == 1) {
                kwlnTaskDestroyWithHierarchy(work->closeTask);
            }
            work->closeTask = NULL;
        }
        work->closeTask = func_0010bc20(work->slots.parentWindow, child->payload.kindMovie.half00);
        work->flags |= 0x4000;
        return;
    case 32:
        break;
    case 42:
        if (frame == child->start) {
            u32 condition;
            s32 value;

            condition = datGetPhysicalCondition(1) & 0xffff;
            value = -1;
            switch (condition) {
            case 0:
                value = child->payload.kindCondJump.half06;
                break;
            case 1:
                value = child->payload.kindCondJump.half08;
                break;
            case 2:
                value = child->payload.kindCondJump.half0a;
                break;
            case 3:
                value = child->payload.kindCondJump.half04;
                break;
            case 4:
                value = child->payload.kindCondJump.half02;
                break;
            case 5:
                value = child->payload.kindCondJump.half00;
                break;
            }
            if (value != -1) {
                work->value28 = value;
                work->flag24 = 1;
                return;
            }
        }
        break;
    case 44:
        if (frame == child->start) {
            s16 link;
            s32 value;

            link = datGetActiveSocialLink();
            if (link != 0xff) {
                if (FUN_00395230(datGetSocialLinkLevel(link) * 5) == 1) {
                    value = child->payload.kindComulvjump.half00;
                } else {
                    value = child->payload.kindComulvjump.half02;
                }
                work->value28 = value;
                work->flag24 = 1;
                return;
            }
        }
        break;
    case 45:
        if (frame == child->start) {
            if (child->payload.kindCntJump.byte00 != 0) {
                s32 thresholds[3];
                s32 level;
                s32 index;
                s32 value;
                s32 i;

                index = -1;
                value = 0;
                level = func_0016de50(child->payload.kindCntJump.byte00 - 1);
                thresholds[0] = child->payload.kindCntJump.ubyte04;
                thresholds[1] = child->payload.kindCntJump.ubyte05;
                thresholds[2] = child->payload.kindCntJump.ubyte06;
                for (i = 0; i < 4; i++) {
                    if (thresholds[i] >= level) {
                        index = i;
                        break;
                    }
                }
                switch (index) {
                case 0:
                    value = child->payload.kindCntJump.half08;
                    break;
                case 1:
                    value = child->payload.kindCntJump.half0a;
                    break;
                case 2:
                    value = child->payload.kindCntJump.half0c;
                    break;
                default:
                    K_Assert("mt_evtMain.c", 0xb21);
                    break;
                case -1:
                    value = child->payload.kindCntJump.half0e;
                    break;
                }
                work->value28 = value;
                work->flag24 = 1;
                return;
            }
        }
        break;
    case 46:
        if (frame == child->start) {
            s16 link;
            s32 found;
            EvtSasoiRequest* request;
            s32 value;

            link = datGetActiveSocialLink();
            found = 0;
            if (link != 0xff) {
                request = FUN_003c2ee0(link);
                if (request != NULL) {
                    found = 1;
                }
                if (found == 1) {
                    s16 outLinkId;
                    const char* dayName;
                    const u8* eventText;
                    const u8* linkText;

                    FUN_0039eef0(&work->messageWindow, 7, request->day);
                    dayName = Day_GetCurrentDayString(request->month, request->day);
                    if (dayName != NULL) {
                        FUN_0039ef30(&work->messageWindow, 8, dayName);
                    }
                    eventText = FUN_003c3f40(FUN_003bea20(0, &request->entry) & 0xff);
                    if (eventText != NULL) {
                        FUN_0039ef30(&work->messageWindow, 9, eventText);
                    }
                    if (FUN_00172c50(&outLinkId) != 0) {
                        linkText = FUN_003c3fe0(outLinkId);
                        if (linkText != NULL) {
                            FUN_0039ef30(&work->messageWindow, 0xa, linkText);
                        }
                    }
                    value = child->payload.kindHolyJump.half00;
                } else {
                    value = child->payload.kindHolyJump.half02;
                }
                work->value28 = value;
                work->flag24 = 1;
            }
        }
        break;
    }
}


static inline void* evtChildBlock(EvtChildNode* child)
{
    if (child != NULL) {
        return child->ownedBlock48;
    }
    return NULL;
}

/* measured: opt_dead_assignments off keeps the kind-11 tests retail has (2 edits). */
#pragma push
#pragma opt_dead_assignments off
// FUN_003638E0
void FUN_003638e0(EvtNode* node, EvtChildNode* next, EvtChildNode* active, s32 frame, EvtEventWork* work)
{
    s32 enabled;
    u32 flags;
    s32 start;
    s32 end;
    s32 span;
    f32 blend;

    enabled = 1;
    flags = work->flags;
    if (active != NULL) {
        start = active->start;
    } else {
        start = work->startFrame;
    }
    if (next != NULL) {
        end = next->start;
    } else {
        end = work->limitMax;
    }
    span = end - start;
    if (span != 0) {
        blend = (f32)(frame - start) / (f32)span;
    } else {
        blend = 0.0f;
    }
    switch (node->kind) {
    case 6:
        if (active == NULL) {
            if ((flags & 8) == 0 && work->value8dc == 1) {
                printf("fade clear\n");
                H_Fade_Clear();
                work->value8dc = 0;
            }
        } else {
            u32 paused;

            paused = (flags & 0x10) != 0;
            if (paused != 1 && active->start == frame) {
                switch (active->payload.kindFade.half00) {
                case 0:
                    work->value8dc = 1;
                    H_Fade_FadeIn();
                    if (active->unk_02 != 0) {
                        H_Fade_SetDuration(active->unk_02);
                    }
                    break;
                case 1:
                    if (active->payload.kindFade.half02 == 7) {
                        work->sceneInfo.options |= 4;
                        return;
                    }
                    work->value8dc = 1;
                    if (H_Fade_FadeOut() == 1) {
                        H_Fade_SetType(active->payload.kindFade.half02);
                        if (active->unk_02 != 0) {
                            H_Fade_SetDuration(active->unk_02);
                        }
                    }
                    break;
                }
            }
        }
        break;
    case 10: {
        void* fromBlock;
        void* toBlock;
        s32 type;
        Resrc* res;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
            enabled = active->unk_04;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            FUN_00394070(enabled, blend, fromBlock, toBlock, &D_00958440);
            type = node->byte22;
            if (type != 0) {
                if (type == 1) {
                    if (active != NULL) {
                        FUN_0038d560(node->param04, type, NULL, D_00958440.rows[0], D_00958440.rows[1], D_00958440.rows[2]);
                    }
                } else {
                    res = NULL;
                    if (type == 3) {
                        res = MT_Scene_GetRes(node->targetResourceId);
                        if (res == NULL) {
                            return;
                        }
                        if (active == NULL) {
                            return;
                        }
                        if (active->unk_02 != 0 && active->start + active->unk_02 < frame) {
                            return;
                        }
                    } else if (type == 2) {
                        if (active == NULL) {
                            return;
                        }
                        if (active->start == frame && active->payload.kindSlight.half0c == 1 && (work->flags & 1) == 0) {
                            return;
                        }
                    } else {
                        K_Assert("mt_evtMain.c", 0xd69);
                    }
                    FUN_0038d560(node->param04, node->byte22, res, D_00958440.rows[0], D_00958440.rows[1], D_00958440.rows[2]);
                }
            }
        }
        break;
    }
    case 11: {
        void* toBlock;

        if (evtChildBlock(active) == NULL) {
            toBlock = evtChildBlock(next);
        }
        break;
    }
    case 13: {
        void* fromBlock;
        void* toBlock;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            if ((DAT_00958470[0] >> 24) == 0) {
                work->wordEC = 0;
            } else {
                work->wordEC = 1;
            }
        }
        break;
    }
    case 14: {
        void* fromBlock;
        void* toBlock;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            if ((DAT_009584a4[0] >> 24) == 0) {
                work->wordF0 = 0;
            } else {
                work->wordF0 = 1;
            }
        }
        break;
    }
    case 15: {
        void* fromBlock;
        void* toBlock;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            if ((DAT_0095852c[0] >> 24) == 0) {
                work->wordF4 = 0;
            } else {
                work->wordF4 = 1;
            }
        }
        break;
    }
    case 23: {
        void* fromBlock;
        void* toBlock;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            if ((DAT_0095855c[0] >> 24) == 0) {
                work->word100 = 0;
            } else {
                work->word100 = 1;
            }
        }
        break;
    }
    case 27: {
        void* fromBlock;
        void* toBlock;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            if ((DAT_00958580[0] >> 24) == 0) {
                work->word278 = 0;
            } else {
                work->word278 = 1;
            }
        }
        break;
    }
    case 16: {
        void* fromBlock;
        void* toBlock;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            if ((DAT_009584d0[0] >> 24) == 0) {
                work->wordF8 = 0;
            } else {
                work->wordF8 = 1;
            }
        }
        break;
    }
    case 17: {
        void* fromBlock;
        void* toBlock;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            if ((DAT_009584fc[0] >> 24) == 0) {
                work->wordFC = 0;
            } else {
                work->wordFC = 1;
            }
        }
        break;
    }
    case 8:
        if (active != NULL) {
            s16 x;
            s16 y;

            if (active->payload.kindBlur.half04 == 0) {
                x = active->payload.kindBlur.half00;
                y = active->payload.kindBlur.half02;
            } else {
                EvtChildNode* after;

                after = active->next;
                if (after == NULL) {
                    x = active->payload.kindBlur.half00;
                    y = active->payload.kindBlur.half02;
                } else {
                    s32 elapsed;
                    s32 length;
                    s32 remaining;

                    elapsed = frame - active->start;
                    length = after->start - active->start;
                    remaining = length - elapsed;
                    x = (active->payload.kindBlur.half00 * remaining + after->payload.kindBlur.half00 * elapsed) / length;
                    y = (active->payload.kindBlur.half02 * remaining + after->payload.kindBlur.half02 * elapsed) / length;
                }
            }
            if (x == 0 && y == 0) {
                work->flags &= ~4;
            } else {
                work->flags |= 4;
            }
        } else {
            work->flags &= ~4;
        }
        break;
    case 25:
        break;
    case 39:
        if (active != NULL && active->start == frame) {
            if (active->payload.kindKeyfree.byte00 == 0) {
                uGpffffb904 = 0;
                evtMainSetFlag(0);
            } else {
                evtMainSetFlag(1);
                uGpffffb904 = active->payload.kindKeyfree.half04;
            }
            printf("keyfree %d startpos=%d\n", uGpffffb900, uGpffffb904);
        }
        break;
    case 43:
        if (active == NULL) {
            if ((flags & 8) == 0 && frame == work->startFrame) {
                datSetPhysicalCondition(1, work->physicalCondition);
            }
        } else if (frame == active->start) {
            s32 pcId;

            pcId = -1;
            switch (active->payload.kindCondOn.byte00) {
            case 0:
                pcId = 5;
                break;
            case 1:
                pcId = 4;
                break;
            case 2:
                pcId = 3;
                break;
            case 3:
                pcId = 0;
                break;
            case 4:
                pcId = 1;
                break;
            case 5:
                pcId = 2;
                break;
            }
            if (pcId != -1) {
                FUN_00172820(pcId);
            }
        }
        break;
    case 36:
        if (active == NULL) {
            if ((flags & 8) == 0) {
                FUN_00397030(node->param04);
            }
        } else if (frame == active->start) {
            switch (active->payload.kindKoma.byte00) {
            case 0: {
                s32 a;
                s32 b;
                s32 c;
                s32 d;
                s32 spA;
                s32 spB;
                s32 spC;
                s32 spD;
                s32 duration;
                s32 count;

                a = 0;
                b = 0;
                c = 0;
                d = 0;
                duration = active->payload.kindKoma.half0c;
                count = active->payload.kindKoma.half0e;
                if (active->payload.kindKoma.byte10 == 0) {
                    a = active->payload.kindKoma.half04;
                    b = active->payload.kindKoma.half06;
                    c = active->payload.kindKoma.half08;
                    d = active->payload.kindKoma.half0a;
                } else if (active->payload.kindKoma.byte10 == 1 && FUN_00397870(work, active->payload.kindKoma.byte11, &spA, &spB, &spC, &spD) == 1) {
                    a = spA;
                    b = spB;
                    c = spC;
                    d = spD;
                }
                FUN_00396c70(node->param04, duration, count, a, b, c, d);
                break;
            }
            case 1:
                if (FUN_00396ed0(node->param04) == 1) {
                    switch (node->param04) {
                    case 0:
                        work->flags |= 0x200;
                        break;
                    case 1:
                        work->flags |= 0x400;
                        break;
                    case 2:
                        work->flags |= 0x800;
                        break;
                    }
                }
                FUN_00396e30(node->param04);
                break;
            case 2:
                func_00396f50(node->param04);
                break;
            }
        }
        break;
    }
}
#pragma pop

// FUN_00364470
EvtChildNode* FUN_00364470(u32 frame, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* best;
    u32 bestStart;
    u32 start;
    s32 active;
    s16 duration;
    RwV3d rotation;

    bestStart = 0xffffffff;
    best = NULL;
    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.op.operation == 4) {
            active = FUN_00360ed0(child);
            if (active != 0) {
                start = child->start;
                if (((int)start <= (int)frame) && ((int)bestStart < (int)start)) {
                    bestStart = start;
                    best = child;
                }
            }
        }
    }
    if (best == NULL) {
        return best;
    }
    if (best->start != frame) {
        return best;
    }
    rotation.x = 0.0f;
    rotation.y = best->payload.angle.angle;
    rotation.z = 0.0f;
    duration = best->payload.angle.duration;
    FUN_003b8b30(node->flags, &rotation, duration, 0);
    if (best->payload.angle.blink != 0) {
        u8 blinkMode = best->payload.angle.blinkMode + 1;
        s8 blinkOn = best->payload.angle.blinkOn;
        s8 blinkOff = best->payload.angle.blinkOff;

        FUN_003bb1d0(node->flags, 2, blinkMode, blinkOn, blinkOff);
        FUN_005225a8("set rot asioto\n");
    }
    return best;
}

// FUN_003645C0
EvtChildNode* FUN_003645c0(u32 frame, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* best;
    u32 bestStart;
    u32 start;
    s32 active;
    s16 duration;
    RwV3d scale;

    bestStart = 0xffffffff;
    best = NULL;
    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.op.operation == 10) {
            active = FUN_00360ed0(child);
            if (active != 0) {
                start = child->start;
                if (((int)start <= (int)frame) && ((int)bestStart < (int)start)) {
                    bestStart = start;
                    best = child;
                }
            }
        }
    }
    if (best == NULL) {
        return best;
    }
    if (best->start != frame) {
        return best;
    }
    duration = best->payload.scale.duration;
    scale.z = best->payload.scale.scale;
    scale.y = scale.z;
    scale.x = scale.z;
    FUN_003b8c30(node->flags, &scale, duration);
    return best;
}


#pragma push
/* Measured: opt_common_subs on keeps the shared scan/zero-initialization loads and takes FUN_003646d0 from nd 24 to 0 at 528/528 bytes. */
#pragma opt_common_subs on
// FUN_003646D0
EvtChildNode* FUN_003646d0(u32 frame, EvtNode* node)
{
    EvtChildNode* best;
    EvtChildNode* child;
    Resrc* resource;
    Resrc* targetResource;
    s32 bestStart;
    f32 speed;
    f32 heading;
    s32 targetId;

    bestStart = -1;
    best = NULL;
    child = node->childHead;
    while (child != NULL) {
        if (child->payload.h003646d0.kind == 3 && child->payload.h003646d0.targetId != 0 &&
            FUN_00360ed0(child) != 0 && (s32)child->start <= (s32)frame)
        {
            if (bestStart < child->start) {
                bestStart = child->start;
                best = child;
            }
        }
        child = child->next;
    }

    if (best == NULL) {
        return best;
    }
    if (best->start != frame) {
        return best;
    }

    targetId = best->payload.h003646d0.targetId;
    switch (best->payload.h003646d0.operation) {
    case 0:
        FUN_003b8470(node->flags, targetId);
        break;
    case 1:
        speed = evtCommandParamF32(best->payload.h003646d0.speed);
        heading = 0.0f;
        resource = (Resrc*)MT_Scene_GetRes(node->flags);
        targetResource = (Resrc*)MT_Scene_GetRes((u16)targetId);
        if (resource != NULL && targetResource != NULL) {
            FUN_003b86c0(resource, &targetResource->position, speed);
            if (MT_Scene_GetSegmentHeadingAngle(&resource->position,
                                               &targetResource->position,
                                               &heading) == 1)
            {
                RwV3d target = {0.0f, 0.0f, 0.0f};

                target.y = heading;
                FUN_003b8a60(resource, &target, 15, 0);
            }
        }
        FUN_005225a8("pos change takano\n");
        break;
    case 2:
        break;
    }
    return best;
}
#pragma pop
#pragma opt_common_subs reset
// FUN_003648E0
void FUN_003648e0(EvtEventWork* work, u32 frame, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* best;
    u32 bestStart;
    u32 start;
    s32 active;

    bestStart = 0xffffffff;
    best = NULL;
    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.op.operation == 0) {
            active = FUN_00360ed0(child);
            if (active != 0) {
                start = child->start;
                if (((int)start <= (int)frame) && ((int)bestStart < (int)start)) {
                    bestStart = start;
                    best = child;
                }
            }
        }
    }
    if (best == NULL) {
        if ((work->flags & 8) == 0) {
            if ((node->resFlags & 2) != 0) {
                FUN_003b9550(node->flags, 1);
            }
            else {
                FUN_003b9550(node->flags, 0);
            }
        }
        return;
    }
    if (best->start == frame) {
        if (best->payload.op.arg04 == 0) {
            FUN_003b9550(node->flags, 1);
        }
        else {
            FUN_003b9550(node->flags, 0);
        }
    }
}


// FUN_00364A30
void FUN_00364a30(u32 frame, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* best;
    u32 bestStart;
    u32 start;
    s32 active;

    bestStart = 0xffffffff;
    best = NULL;
    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.op.operation == 9) {
            active = FUN_00360ed0(child);
            if (active != 0) {
                start = child->start;
                if (((int)start <= (int)frame) && ((int)bestStart < (int)start)) {
                    bestStart = start;
                    best = child;
                }
            }
        }
    }
    if (best != NULL && best->start == frame) {
        active = best->payload.op.arg04 == 0;
        FUN_003bb180(node->flags, active);
    }
}


#pragma push
/* Measured: opt_common_subs on preserves the shared scan and vector loads; FUN_00364b10 is nd 525 off and 0 on at 816/816 bytes. */
#pragma opt_common_subs on
// FUN_00364B10
EvtChildNode* FUN_00364b10(u32 frame, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* best;
    Resrc* resource;
    MtSceneCurve curve;
    s32 bestStart;
    f32 speed;
    f32 heading;
    u32 loop;
    u32 updateNode;

    bestStart = -1;
    best = NULL;
    child = node->childHead;
    while (child != NULL) {
        if (child->payload.h00364b10.kind == 1 && FUN_00360ed0(child) != 0 &&
            (s32)child->start <= (s32)frame && bestStart < child->start)
        {
            bestStart = child->start;
            best = child;
        }
        child = child->next;
    }

    if (best == NULL) {
        return best;
    }
    if (best->start != frame) {
        return best;
    }

    switch (best->payload.h00364b10.operation) {
    case 0: {
        RwV3d position;

        position.x = best->payload.h00364b10.position.x;
        position.y = best->payload.h00364b10.position.y;
        position.z = best->payload.h00364b10.position.z;
        if (best->payload.h00364b10.gate == 0) {
            speed = evtCommandParamF32(best->payload.h00364b10.speed);
            if (FUN_003b8730(node->flags, &position, speed) == 1) {
                node->word64 = best->payload.h00364b10.updateNode != 0;
                if (best->payload.h00364b10.blinkEnable != 0) {
                    FUN_003bb1d0(node->flags, 1, best->payload.h00364b10.blinkMode + 1,
                                 best->payload.h00364b10.blinkOn, best->payload.h00364b10.blinkOff);
                }
                if (best->payload.h00364b10.skipHeading == 0) {
                    resource = (Resrc*)MT_Scene_GetRes(node->flags);
                    if (MT_Scene_GetSegmentHeadingAngle(&resource->position,
                                                       &position, &heading) == 1)
                    {
                        RwV3d target = {0.0f, 0.0f, 0.0f};

                        target.y = heading;
                        FUN_003b8b30(node->flags, &target, 15, 0);
                    }
                }
            }
        }
        break;
    }
    case 1:
        evtBezierPathToCurve(best->ownedBlock40, &curve, 0);
        if (best->payload.h00364b10.gate == 0) {
            speed = evtCommandParamF32(best->payload.h00364b10.speed);
            loop = best->payload.h00364b10.loop != 0;
            updateNode = best->payload.h00364b10.updateNode != 0;
            if (best->payload.h00364b10.blinkEnable != 0) {
                FUN_003bb1d0(node->flags, 1, best->payload.h00364b10.blinkMode + 1,
                             best->payload.h00364b10.blinkOn, best->payload.h00364b10.blinkOff);
            }
            if (curve.segmentCount > 0) {
                MT_Scene_BeginResPathAnimById(node->flags, (ResrcPathBlock*)&curve,
                                              speed, loop);
                node->word64 = updateNode;
                FUN_005225a8("bezier path move\n");
            }
        }
        break;
    case 2:
        resource = (Resrc*)MT_Scene_GetRes(node->flags);
        if (resource != NULL) {
            RwV3d position;
            RwV3d rotation;

            position.x = best->payload.h00364b10.position.x;
            position.y = best->payload.h00364b10.position.y;
            position.z = best->payload.h00364b10.position.z;
            rotation.x = best->payload.h00364b10.secondary.x;
            rotation.y = best->payload.h00364b10.secondary.y;
            rotation.z = 0.0f;
            FUN_003b7460(resource, &position, &rotation, NULL);
        }
        break;
    }
    return best;
}
#pragma pop
#pragma opt_common_subs reset



#pragma push
/* Measured: opt_common_subs on preserves the shared child-start and vector-initialization loads; FUN_00364e40 is nd 286 off and 0 on at 628/640 bytes. */
#pragma opt_common_subs on
// FUN_00364E40
void FUN_00364e40(u32 frame, EvtEventWork* work, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* matched;
    ResrcModelChar* resource;
    Model* mdl;
    u16 resourceId;
    f32 blend;

    mdl = NULL;
    resourceId = node->flags;
    switch (RESRC_GET_TYPE(resourceId)) {
    case 3:
        resource = (ResrcModelChar*)MT_Scene_GetRes(resourceId);
        if (resource != NULL) {
            mdl = resource->mdl;
        }
        break;
    case 1:
        resource = (ResrcModelChar*)MT_Scene_GetRes(resourceId);
        if (resource != NULL) {
            mdl = resource->mdl;
        }
        break;
    }

    matched = NULL;
    child = node->childHead;
    while (child != NULL) {
        if (child->payload.h00364e40.kind == 6 && FUN_00360ed0(child) != 0 &&
            (s32)child->start <= (s32)frame)
        {
            matched = child;
            if (child->start == frame) {
                if (child->payload.h00364e40.operation == 0) {
                    if (mdl != NULL) {
                        blend = 0.0f;
                        switch (child->payload.h00364e40.mode) {
                        case 0:
                            blend = 0.2f;
                            break;
                        case 1:
                            blend = 0.7f;
                            break;
                        }
                        {
                            RwV3d rotation;
                            RwV3d origin = {0.0f, 0.0f, 0.0f};
                            RwMatrix matrix;

                            rotation.x = child->payload.h00364e40.position.x;
                        rotation.y = child->payload.h00364e40.position.y;
                        rotation.z = 0.0f;
                        MT_Scene_BuildResMatrix((u32*)&matrix, &origin, &rotation);
                        mdlLookAtSetBlendRotFactor(mdl, blend);
                            mdlLookAtSetTargetPosXYZCS(mdl, &matrix.at);
                        }
                    }
                } else if (child->payload.h00364e40.operation == 1 && mdl != NULL &&
                           mdlLookAtIsActive(mdl) == 1)
                {
                    mdlLookAtSetBlendRotFactor(mdl, 0.2f);
                    mdlLookAtDisableTarget(mdl);
                }
            }
            }
            child = child->next;
    }

    if (matched == NULL && work->startFrame == frame && mdl != NULL &&
        mdlLookAtIsActive(mdl) == 1)
    {
        mdlLookAtSetBlendRotFactor(mdl, 0.2f);
        mdlLookAtDisableTarget(mdl);
    }
}
#pragma pop
#pragma opt_common_subs reset


/* Measured: opt_common_subs on keeps the shared child-start load and takes FUN_003650c0 from nd 94 to 0 at 400/400 bytes. */
#pragma push
#pragma opt_common_subs on
// FUN_003650C0
void FUN_003650c0(u32 frame, EvtEventWork* work, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* matched;
    ResrcModelChar* resource;
    Model* mdl;
    u16 resourceId;

    mdl = NULL;
    resourceId = node->flags;
    switch (RESRC_GET_TYPE(resourceId)) {
    case 3:
        resource = (ResrcModelChar*)MT_Scene_GetRes(resourceId);
        if (resource != NULL) {
            mdl = resource->mdl;
        }
        break;
    case 1:
        resource = (ResrcModelChar*)MT_Scene_GetRes(resourceId);
        if (resource != NULL) {
            mdl = resource->mdl;
        }
        break;
    }

    if (mdl != NULL) {
        matched = NULL;
        child = node->childHead;
        while (child != NULL) {
            if (child->payload.h003650c0.kind == 7 && FUN_00360ed0(child) != 0 &&
                (s32)child->start <= (s32)frame)
            {
                matched = child;
                if (child->start == frame) {
                    if (child->payload.h003650c0.operation == 0) {
                        if (mdl != NULL) {
                            FUN_0039e880(work, mdl, child->payload.h003650c0.slot, child->payload.h003650c0.index, child->payload.h003650c0.text);
                        }
                    } else if (child->payload.h003650c0.operation == 1 && mdl != NULL) {
                        FUN_0039ea20(mdl, child->payload.h003650c0.slot);
                    }
                }
            }
            child = child->next;
        }
        if (matched == NULL && mdl != NULL) {
            FUN_0039e820(mdl);
        }
    }
}
#pragma pop
#pragma opt_common_subs reset


// Corrected the case-0 byte contract to u8 (retail lbu). The seven remaining
// differing words are b210 call-argument setup order at +0x8c/+0x90 and
// +0xc8/+0xcc: retail materializes a1 before the independent a0 load.
#pragma opt_common_subs reset
// FUN_00365250
void FUN_00365250(u32 frame, EvtEventWork* work, EvtNode* node)
{
    EvtChildNode* child;
    u32 active;
    u32 value;

    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.op.operation == 5 && ((active = FUN_00360ed0(child)) != 0)
            && ((int)child->start <= (int)frame) && child->start == frame) {
            switch (child->payload.op.arg05) {
            case 0:
                func_003bb010(node->flags, (u8)child->payload.op.arg04);
                break;
            case 1:
                value = 0;
                active = FUN_00397630(work, child->payload.op.arg04, &value);
                if (active == 1) {
                    func_003bb010(node->flags, (u8)value);
                }
                break;
            }
        }
    }
}


// FUN_00365360
void FUN_00365360(u32 frame, EvtEventWork* work, EvtNode* node)
{
    EvtChildNode* child;
    s32 active;
    u32 start;
    u32 bestStart;
    u16 resId;
    u8 target;
    s16 duration;
    u32 flag;

    bestStart = 0xffffffff;
    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.fade.operation == 8) {
            active = FUN_00360ed0(child);
            if (active != 0) {
                start = child->start;
                if ((int)start <= (int)frame) {
                    if ((int)bestStart < (int)start) {
                        bestStart = start;
                    }
                    if (start == frame) {
                        flag = 0;
                        if (child->payload.fade.flag != 0) {
                            flag = 1;
                        }
                        duration = child->payload.fade.duration;
                        resId = node->flags;
                        target = child->payload.fade.target;
                        MT_Scene_SetResColorParamById(resId, target, duration, flag);
                    }
                }
            }
        }
    }
}


/* measured: propagation off keeps the u64/f32 halves loaded before either store, as in retail. */
#pragma push
#pragma opt_propagation off
// FUN_00365430
void FUN_00365430(s32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    Resrc* res;
    EvtPosition65430 position;
    EvtPosition65430 *positionPtr;
    u64 xy;
    f32 z;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (((node->kind == 1) || (node->kind == 0x30)) &&
            ((res = MT_Scene_GetRes(node->flags)) != NULL)) {
            if (((work->flags & 8) == 0) && (frame == work->startFrame)) {
                MT_Scene_SetResPlacement(node->flags, &node->position, &node->rotation);
                positionPtr = &position;
                xy = DAT_0069d6e8[0];
                z = DAT_0069d6f0[0];
                position.xy = xy;
                position.z = z;
                MT_Scene_SetResAngles(node->flags, positionPtr);
                FUN_003b8f30(node->flags);
                MT_Scene_SetResColorParamById(node->flags, node->colorParam, 0, 0);
                node->word64 = 0;
            }
            FUN_003646d0(frame, node);
            FUN_00364b10(frame, node);
            FUN_00364470(frame, node);
            FUN_003645c0(frame, node);
            FUN_003648e0(work, frame, node);
            FUN_00364a30(frame, node);
            FUN_003650c0(frame, work, node);
            FUN_00364e40(frame, work, node);
            FUN_00365250(frame, work, node);
            FUN_00365360(frame, work, node);
        }
    }
}
#pragma pop


#pragma push
/* measured: FUN_003655f0 nd 291 -> 0 with opt_common_subs on (preserves the shared scan loads); FUN_003b87f0 takes a signed flag. */
#pragma opt_common_subs on
// FUN_003655F0
EvtChildNode* FUN_003655f0(u32 frame, EvtNode* node, EvtEventWork* unused)
{
    EvtChildNode* child;
    s32 bestStart;
    RwV3d position;
    RwV3d rotation;
    EvtChildNode* matched;

    matched = NULL;
    bestStart = -1;
    child = node->childHead;
    while (child != NULL) {
        if (FUN_00360ed0(child) != 0 && (s32)child->start <= (s32)frame &&
            bestStart < child->start)
        {
            bestStart = child->start;
            matched = child;
        }
        child = child->next;
    }

    if (matched == NULL) {
        return matched;
    }
    if (matched->start != frame) {
        return matched;
    }

    if (MT_Scene_GetRes(node->flags) == 0) {
        return matched;
    }

    switch (matched->payload.h003655f0.operation) {
    case 0:
        FUN_003bb400(0x1e58);
        position.x = matched->payload.h003655f0.position.x;
        position.y = matched->payload.h003655f0.position.y;
        position.z = matched->payload.h003655f0.position.z;
        rotation.x = matched->payload.h003655f0.rotationX;
        rotation.y = matched->payload.h003655f0.rotationY;
        rotation.z = 0.0f;
        FUN_003b87f0(node->flags, &position, matched->unk_02, matched->payload.h003655f0.mode);
        FUN_003b8b30(node->flags, &rotation, matched->unk_02, matched->payload.h003655f0.mode);
        FUN_003b8e80(node->flags, matched->payload.h003655f0.scale, matched->unk_02);
        FUN_005225a8("move direct length=%d\n", matched->unk_02);
        break;
    case 1:
        if (RESRC_GET_TYPE(matched->payload.h003655f0.effectBits) != 0) {
            FUN_003bb390(0x1e58, matched->payload.h003655f0.effectBits, (f32)matched->payload.h003655f0.effectParam);
            FUN_005225a8("link camera resrc\n");
        }
        break;
    }
    return matched;
}
#pragma pop
#pragma opt_common_subs reset


// FUN_003657E0
void FUN_003657e0(s32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    ResrcType07* res;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == 0x21) {
            if (frame == work->startFrame) {
                FUN_003bb400(0x1e58);
                MT_Scene_SetResPlacement(node->flags, &node->position, &node->rotation);
                FUN_003b8f30(node->flags);
                res = (ResrcType07*)MT_Scene_GetRes(0x1e58);
                if (res != NULL) {
                    res->value100 = work->value8d0;
                }
            }
            FUN_003655f0(frame, node, work);
        }
    }
}


// FUN_003658B0
void FUN_003658b0(s32 frame, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;
    Resrc* resource;
    s32 bestStart;
    s32 start;
    f32 speed;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == 0x2f) {
            /* Retail retains the latest-start scan used by the adjacent kind-0x31 handler.
             * This kind dispatches only exact-frame commands below, so the saved start is unused. */
            bestStart = -1;
            for (child = node->childHead; child != NULL; child = child->next) {
                if (FUN_00360ed0(child) != 0) {
                    start = child->start;
                    if (start <= frame && bestStart < start) {
                        bestStart = start;
                    }
                    resource = MT_Scene_GetRes(child->payload.playback.resourceId);
                    if (resource != NULL && child->start == frame) {
                        switch (child->payload.playback.operation) {
                        case 0:
                            if (child->payload.playback.animation == 0) {
                                MT_Scene_SetResActive(resource, 1);
                            } else {
                                MT_Scene_SetResActive(resource, 0);
                            }
                            break;
                        case 1: {
                            s32 animation;
                            s32 startFrame;
                            s32 blendFrames;
                            u32 loop;

                            animation = child->payload.playback.animation;
                            loop = 0;
                            startFrame = child->payload.playback.startFrame;
                            blendFrames = child->payload.playback.blendFrames;

                            if (child->payload.playback.noLoop == 0) {
                                loop = 1;
                            }

                            if (child->payload.playback.speedPercent <= 0) {
                                speed = 1.0f;
                            } else {
                                speed = (f32)child->payload.playback.speedPercent / 100.0f;
                            }
                            FUN_003b8ff0(resource, 0, animation, blendFrames, loop, startFrame, speed);
                            break;
                        }
                        }
                    }
                }
            }
        }
    }
}

// FUN_00365A40
void FUN_00365a40(u32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;
    u32 start;
    u32 active;
    u32 bestStart;
    u16 resId;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == 0x31) {
            bestStart = 0xffffffff;
            for (child = node->childHead; child != NULL; child = child->next) {
                active = FUN_00360ed0(child);
                if (active != 0) {
                    start = child->start;
                    if (((int)start <= (int)frame) && ((int)bestStart < (int)start)) {
                        bestStart = start;
                    }
                    resId = child->payload.op.half02;
                    active = (u32)MT_Scene_GetRes(resId);
                    if ((active != 0) && (child->start == frame)) {
                        switch (child->payload.op.operation) {
                        case 0:
                            if (child->payload.op.arg04 == 0) {
                                FUN_003b9550(resId, 1);
                            } else {
                                FUN_003b9550(resId, 0);
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
}



// FUN_00365B70
void FUN_00365b70(u32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;
    EvtChildNode* best;
    u32 bestStart;
    u32 start;
    u32 active;
    s8 operation;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == 0x23) {
            bestStart = 0xffffffff;
            best = NULL;
            for (child = node->childHead; child != NULL; child = child->next) {
                active = FUN_00360ed0(child);
                if (active != 0) {
                    start = child->start;
                    if (((int)start <= (int)frame) && ((int)bestStart < (int)start)) {
                        bestStart = start;
                        best = child;
                    }
                    if (start == frame) {
                        operation = child->payload.trio.operation;
                        if ((operation != 3) && (operation != 2)) {
                            switch (operation) {
                            case 0:
                                FUN_00395430(work, node->param04, (s16)child->payload.trio.first,
                                             (s16)child->payload.trio.second, (s16)child->payload.trio.third);
                                break;
                            case 1:
                                FUN_003954e0(node->param04);
                                break;
                            }
                        }
                    }
                }
            }
            if ((best == NULL) && (work->startFrame == frame)) {
                FUN_003954e0(node->param04);
            }
        }
    }
}


/* W415 negatives: reordering local 1 branches ascending made nd 368 -> 377
   (object 644/688); an explicit 0..3 switch made nd 368 -> 376
   (object 652/688). Both probes were reverted.
   W417 negatives: switch-only nd 368 -> 376; untyped float locals exceeded
   the window; vector aggregate form before width fixes exceeded the window.
   W422 negative: changing the first state load cast from int to u32 stayed
   nd2/object684/window688; the v1->a0 branch-load coloring was unchanged. */
#pragma push
// measured: opt_propagation off keeps the staged duration load ahead of the colour argument, nd 6 -> 0.
#pragma opt_propagation off
// FUN_00365CD0
void FUN_00365cd0(u32 frame, EvtEventWork* work)
{
  EvtNode* node;
  EvtChildNode* child;
  RwV3d pos0;
  RwV3d pos1;
  RwV3d pos2;
  RwV3d pos3;
  s32 slot;
  u16 resource;

  if (work->effectTable != 0) {
    if (frame == work->startFrame) {
      mtMiscClearAllSlotRes(work->effectTable);
    }
    for (node = work->nodeList; node != NULL; node = node->next) {
      if (node->kind == 0x25) {
        for (slot = 0; slot < 0x10; slot = slot + 1) {
          for (child = node->childHead; child != NULL; child = child->next) {
            if ((child->payload.placement.slotIndex == slot) && (FUN_00360ed0(child) != 0) &&
                ((int)(u32)child->start <= (int)frame) && (child->start == frame)) {
              switch (child->payload.placement.operation) {
              case 0:
                mtMiscSetSlotRes(work->effectTable, slot, child->payload.placement.mode,
                                 child->payload.placement.flag != 0);
                resource = mtMiscGetSlotRes((int)work->effectTable,slot);
                if (resource != 0) {
                  pos0.x = child->payload.placement.position.x;
                  pos0.y = child->payload.placement.position.y;
                  pos0.z = child->payload.placement.position.z;
                  pos1.x = child->payload.placement.target.x;
                  pos1.y = child->payload.placement.target.y;
                  pos1.z = child->payload.placement.target.z;
                  MT_Scene_SetResPlacement(resource,&pos0,&pos1);
                  FUN_005225a8("p3 eff create\n");
                }
                break;
              case 1:
                resource = mtMiscGetSlotRes((int)work->effectTable,slot);
                if (resource != 0) {
                  u32 duration;

                  pos2.x = child->payload.placement.position.x;
                  pos2.y = child->payload.placement.position.y;
                  pos2.z = child->payload.placement.position.z;
                  pos3.x = child->payload.placement.target.x;
                  pos3.y = child->payload.placement.target.y;
                  pos3.z = child->payload.placement.target.z;
                  duration = child->payload.placement.entry;
                  FUN_003b87f0(resource, &pos2, duration, 0);
                  FUN_003b8b30(resource, &pos3, duration, 0);
                  FUN_005225a8("effect move\n");
                }
                break;
              case 2:
                mtMiscClearSlotRes((int)work->effectTable,slot);
                break;
              case 3:
                resource = mtMiscGetSlotRes((int)work->effectTable,slot);
                {
                    u32 duration = child->payload.placement.colorParam;
                    MT_Scene_SetResColorParamById(resource, (u8)child->payload.placement.entry, duration, 0);
                }
                break;
              }
            }
          }
        }
      }
    }
  }
  return;
}
#pragma opt_propagation reset
#pragma pop

/* Choice dispatch of the message window: scans the message nodes' commands at this frame, records the selected/alternate
 * ids and the chosen option, then forwards them. Retail tests the FUN_0039f750 result twice (the else arm opens with a second
 * `!= 0` test), so the result is a local; the chosen option is stored into messageChoice and read back (it is a halfword). */
// FUN_00365F80
void FUN_00365f80(u32 frame, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;
    u32 value;
    u32 kind;
    s32 choice;
    u32 result;
    s32 sawDefault;
    s32 sawIndexOne;
    s32 selected;
    s32 alternate;
    s32 selectedChoice;

    value = 0;
    kind = 0;
    sawDefault = 0;
    sawIndexOne = 0;
    selected = -1;
    alternate = selected;
    choice = 0;
    selectedChoice = 0;

    if (work != NULL && work->customData != NULL &&
        evtMessageWindowIsOpen(&work->messageWindow) != 0)
    {
        for (node = work->nodeList; node != NULL; node = node->next) {
            if (node->kind == 4) {
                for (child = node->childHead; child != NULL; child = child->next) {
                    if (FUN_00360ed0(child) == 0) {
                        continue;
                    }
                    {
                        u32 blocked = (work->flags & 0x10) != 0;

                        if (blocked == 1) {
                            continue;
                        }
                    }
                    if (FUN_0038a4b0(work, child, &value, &kind) == 0 ||
                        child->start != frame)
                    {
                        continue;
                    }
                    result = FUN_0039f750(&work->messageWindow, value);
                    if (result == 0) {
                        selected = value;
                        if (child->payload.h00365f80.operation == 0) {
                            sawDefault = 1;
                        }
                        if (child->payload.h00365f80.index == 1) {
                            sawIndexOne = 1;
                        }
                    } else if (result != 0) {
                        if (kind == 0 || (s32)kind > 10) {
                            choice = -1;
                        } else {
                            choice = kind - 1;
                        }
                        work->messageChoice = choice;
                        alternate = value;
                        selectedChoice = work->messageChoice;
                        if (child->payload.h00365f80.operation == 0) {
                            sawDefault = 1;
                        }
                        FUN_005225a8("branch message mesno  =  %d nowframe = %d  branchpos= B%d\n", value, frame, selectedChoice - 200);
                    }
                }
            }
        }

        if (selected != -1 || alternate != -1) {
            if (sawDefault == 1) {
                if (sawIndexOne == 1) {
                    work->flags |= 0x8000;
                } else {
                    work->flags |= 0x20;
                }
            }
            if (sawIndexOne == 1) {
                if ((work->sceneInfo.options & 8) != 0) {
                    func_003c9790(selected);
                }
            } else {
                FUN_0039f210(&work->messageWindow, selected, alternate, selectedChoice);
            }
        }
    }
}


/* measured: FUN_00366210 nd 163 -> 0 with opt_loop_invariants on (hoists the node kind). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00366210
void FUN_00366210(s32 frame, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* current = NULL;
    EvtChildNode* search = NULL;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == 0x22) {
            break;
        }
    }
    if (node == NULL) {
        return;
    }
    FUN_0038c460(node, frame, &current, &search);
    if (current == NULL) {
        return;
    }
    if (current->start != frame) {
        return;
    }
    switch (current->payload.op.operation) {
    case 0:
        if (evtMessageWindowIsOpen(&work->messageWindow) != 0 &&
            evtMessageWindowIsDone(&work->messageWindow) == 0) {
            work->flags |= 0x20;
            printf("stop\n");
        }
        break;
    case 1:
        if (H_Fade_IsFadeOutDone() == 0) {
            work->flags |= 0x2000;
        }
        break;
    }
}
#pragma pop
#pragma opt_loop_invariants reset

// FUN_00366330
void FUN_00366330(u32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == 0x26) {
            for (child = node->childHead; child != NULL; child = child->next) {
                if (FUN_00360ed0(child) != 0 && child->start == frame) {
                    work->value28 = child->payload.h00366330.half00;
                    work->flag24 = 1;
                    return;
                }
            }
        }
    }
}


// FUN_003663F0
void FUN_003663f0(u32 start, EvtEventWork* work)
{
  EvtNode* node;
  EvtChildNode* child;
  s32 value;
  s32 args[4];
  u32 which;

  node = work->nodeList;
  while (node != 0) {
    if (node->kind == 0x28) {
      child = node->childHead;
      while (child != 0) {
        if ((FUN_00360ed0(child) != 0) && (child->start == start)) {
          value = 0;
          args[0] = child->payload.choices.operation;
          args[1] = child->payload.choices.arg01;
          args[2] = child->payload.choices.arg02;
          args[3] = child->payload.choices.arg03;
          which = FUN_00388df0(4, args);
          switch (which) {
          case 0:
            value = child->payload.choices.first;
            break;
          case 1:
            value = child->payload.choices.second;
            break;
          case 2:
            value = child->payload.choices.third;
            break;
          case 3:
            value = child->payload.choices.fourth;
            break;
          }
          work->value28 = value;
          work->flag24 = 1;
          return;
        }
        child = child->next;
      }
    }
    node = node->next;
  }
}


// FUN_00366540
static EvtChildNode* FUN_00366540(EvtEventWork* work, EvtNode* node, s32 frame, s32 value)
{
  EvtChildNode* child;
  EvtChildNode* found;
  u32 result;
  s32 best;
  s32 scratch;
  u32 scratch2;

  found = 0;
  best = -1;
  for (child = node->childHead; child != 0; child = child->next) {
    if (child->start <= frame) {
      if (child->payload.select.mode == 0) {
        result = (u32)child->payload.select.arg04;
      }
      else if (child->payload.select.mode == 1) {
        scratch = 0;
        scratch2 = 0;
        result = FUN_003976f0(work, child->payload.select.arg05, (u32*)&scratch, &scratch2);
        if (result == 0) {
          continue;
        }
        result = (u32)scratch;
      }
      else {
        continue;
      }
      if ((best < child->start) && (child->payload.select.operation == 2) &&
          (result == (u32)value) && (FUN_00360ed0(child) == 1)) {
        best = child->start;
        found = child;
      }
    }
  }
  return found;
}


/* Slot motion playback of an event node's resource: each of the model's four animation slots with a child at this frame
 * starts its animation (mode 0: ids stored in the payload, mode 1: keys resolved by FUN_003976f0) and an optional second one.
 * `resetTime` and `loop` are separate locals that hold the same value, as in the P4 twin (the loop flag is spilled, the other is
 * a temporary); the second request's mode is tested with an else-continue so its locals always have a value, and its arguments
 * are read into locals before the call. */
// FUN_00366660
void FUN_00366660(u32 frame, Resrc* resource, EvtNode* node, EvtEventWork* work, u32 unused)
{
    s32 startFrame;
    s32 animation;
    s32 secondAnimation;
    s32 secondIndex;
    Model* mdl;
    s32 mode;
    s32 index;
    s32 resetTime;
    s32 blendFrames;
    s32 loop;
    f32 speed;
    EvtChildNode** slot;
    s32 secondLoop;
    s32 secondFrames;
    s16 secondSpeedPercent;
    EvtChildNode* child;

    mdl = NULL;
    if (RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_MODELCHAR) {
        mdl = ((ResrcModelChar*)resource)->mdl;
    } else if (RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_MODELNPC) {
        mdl = ((ResrcModelNpc*)resource)->mdl;
    }
    if (mdl != NULL && mdlAnim003185b0(mdl, 0) != 0) {
        for (index = 0; index < 4; index++) {
            if (mdlAnim003185b0(mdl, index) == 0) {
                continue;
            }
            child = FUN_00366540(work, node, frame, index);
            if (child == NULL) {
                continue;
            }
            if (child->payload.slotPlay.noLoop == 0) {
                resetTime = 1;
                loop = 1;
            } else {
                resetTime = 0;
                loop = 0;
            }
            mode = child->payload.slotPlay.mode;
            if (resetTime == 0) {
                mdlAnimGetDurationInFrame(mdl, index);
            }
            if (child->start != frame) {
                continue;
            }
            if (mode == 0) {
                animation = child->payload.slotPlay.animation;
                blendFrames = child->payload.slotPlay.blendFrames;
            } else if (mode == 1) {
                u32 first;
                u32 second;

                if (FUN_003976f0(work, child->payload.slotPlay.animation, &first, &second) != 1) {
                    continue;
                }
                animation = second;
                blendFrames = child->payload.slotPlay.blendFrames;
            }
            if (child->payload.slotPlay.startFrame > 0) {
                startFrame = (f32)child->payload.slotPlay.startFrame;
            } else {
                startFrame = 0;
            }
            if (child->payload.slotPlay.speedPercent <= 0) {
                speed = 1.0f;
            } else {
                speed = (f32)child->payload.slotPlay.speedPercent / 100.0f;
            }
            FUN_003b8ff0(resource, index, animation, blendFrames, loop, startFrame, speed);
            if (child->payload.slotPlay.hasSecond == 1) {
                if (mode == 0) {
                    secondIndex = index;
                    secondAnimation = child->payload.slotPlay.secondAnimation;
                } else if (mode == 1) {
                    u32 first;
                    u32 second;

                    if (FUN_003976f0(work, child->payload.slotPlay.secondAnimation, &first, &second) != 1) {
                        continue;
                    }
                    secondIndex = first;
                    secondAnimation = second;
                } else {
                    continue;
                }
                secondLoop = child->payload.slotPlay.secondLoop == 0;
                secondFrames = child->payload.slotPlay.secondFrames;
                secondSpeedPercent = child->payload.slotPlay.secondSpeedPercent;
                FUN_003b9260(resource, secondIndex, secondAnimation, secondFrames, secondLoop, 0,
                             (secondSpeedPercent <= 0) ? 1.0f : (f32)secondSpeedPercent / 100.0f);
            }
            slot = &node->motionChild[index];
            *slot = child;
        }
    }
}


#pragma opt_lifetimes reset
/* W367 pragma probe: opt_lifetimes on -> MATCH; off -> nd 23 (measured). */
#pragma opt_lifetimes on
// FUN_00366970
void FUN_00366970(u32 frame, EvtEventWork* work)
{
  EvtNode* matched;
  Resrc* res;
  EvtNode* node;
  ResrcManager* manager;

  manager = MT_Scene_GetResManager();
  if (manager != NULL) {
    res = manager->resLists[1];
    while (res != NULL) {
      matched = NULL;
      for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->boundResource == res) {
          matched = node;
          break;
        }
      }
      if (matched == NULL) {
        res = res->next;
      } else {
        FUN_00366660(frame, res, node, work, 0);
        res = res->next;
      }
    }
    res = MT_Scene_GetResListHead(3);
    while (res != NULL) {
      matched = NULL;
      for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->boundResource == res) {
          matched = node;
          break;
        }
      }
      if (matched == NULL) {
        res = res->next;
      } else {
        FUN_00366660(frame, res, node, work, 0);
        res = res->next;
      }
    }
  }
}


#pragma opt_lifetimes reset
/* W367 stacked probe: opt_loop_invariants + opt_lifetimes nd 451 -> 431; singles 447/436; object 984/992. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_00366AC0
void FUN_00366ac0(u32 frame, EvtEventWork* work)
{
  // `window` is deliberately uninitialised: the source's first pass reads it before the second
  // pass assigns it, which is what retail's $s2 read reproduces (see M.6).
  EvtNode* node;
  EvtChildNode* child;
  EvtChildNode* active;
  s32 window;
  s32 nodeKind;
  s32 startLimit;
  u32 wanted;
  s32 activeFlag;

  work->flags = work->flags & 0xfffffffd;
  work->flags = work->flags & 0xfffffffb;
  work->wordEC = 0;
  work->wordF0 = 0;
  work->wordF8 = 0;
  work->wordFC = 0;
  work->wordF4 = 0;
  work->word100 = 0;
  work->word278 = 0;
  sceneLightSlotsReset();
  FUN_00366970(frame, work);
  FUN_00365430((s32)frame, work);
  FUN_003657e0(frame, work);
  FUN_003658b0(frame, work);
  FUN_00365a40(frame, work);
  FUN_00365b70(frame, work);
  FUN_00365cd0(frame, work);
  FUN_00365f80(frame, work);

  for (node = work->nodeList; node != NULL; node = node->next) {
    nodeKind = node->kind;
    if (nodeKind != 1) {
      switch (nodeKind) {
      case 0x29:
      case 5:
      case 0x32:
      case 0x13:
      case 7:
      case 0x1c:
      case 0x1d:
      case 0x2a:
      case 0x2c:
      case 0x2d:
      case 0x2e:
        wanted = 1;
        break;
      default:
        wanted = 0;
        break;
      }
      if (wanted) {
        for (child = node->childHead; child != NULL; child = child->next) {
          activeFlag = FUN_00360ed0(child);
          if (activeFlag != 0 &&
              ((window == 0 && frame == child->start) ||
               (0 < window && (s32)frame >= (s32)child->start &&
                (s32)frame < (s32)child->start + window))) {
            FUN_00363030(node, child, frame, work);
          }
        }
      }
    }
  }

  for (node = work->nodeList; node != NULL; node = node->next) {
    nodeKind = node->kind;
    switch (nodeKind) {
    case 6:
    case 10:
    case 0x27:
    case 0x2b:
    case 0x24:
      wanted = 1;
      break;
    default:
      wanted = 0;
      break;
    }
    if (wanted) {
      startLimit = node->half20;
      window = node->half20;
      child = node->childHead;
      while (child != NULL) {
        activeFlag = FUN_00360ed0(child);
        if (activeFlag != 0 &&
            (s32)child->start + startLimit > (s32)frame) {
          break;
        }
        child = child->next;
      }
      if (child != NULL) {
        active = child->prev;
      }
      else {
        active = node->childTail;
      }
      if (FUN_0036f500(node->kind) == 1) {
        while (active != NULL) {
          if (FUN_00360ed0(active) == 1) {
            break;
          }
          active = active->prev;
        }
      }
      FUN_003638e0(node, child, active, frame, work);
    }
  }

  FUN_00366210(frame, work);
  FUN_00366330(frame, work);
  FUN_003663f0(frame, work);
  if (((work->flags & 1) != 0) && ((work->flags & 2) == 0)) {
    MT_Scene_StopShake();
  }
  return;
}


#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
// FUN_00366EA0
u32 FUN_00366ea0(void)
{
  return 0;
}

// FUN_00366EB0
s32 FUN_00366eb0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->payload.h00366eb0.word04 = menu->value16c;
    child->payload.h00366eb0.half10 = (s16)menu->fields.i[0];
    child->payload.h00366eb0.byte12 = (s8)menu->fields.i[1];
    child->payload.h00366eb0.byte13 = (s8)menu->fields.i[2];
    child->payload.h00366eb0.byte14 = (s8)menu->fields.i[3];
    child->payload.h00366eb0.byte15 = (s8)menu->fields.i[4];
    child->payload.h00366eb0.half16 = (s16)menu->fields.i[5];
    child->payload.h00366eb0.half18 = (s16)menu->fields.i[6];
    child->payload.h00366eb0.half1a = (s16)menu->fields.i[7];
    FUN_0036f640(menu);
    return 0;
}


/* measured: FUN_00366f90 nd 3 -> 0 with opt_propagation off; keep the
 * staged page offset's load and addition order. */
#pragma push
#pragma opt_propagation off
// FUN_00366F90
s32 FUN_00366f90(s32 action, s16 previousPage, EvtEventWork* menu)
{
    s32 selection;
    s32 index;
    Resrc* resource;
    s32 offset = menu->unk_110;

    selection = menu->unk_108 + offset;
    if (selection == 0) {
        menu->node->byte22 = 0;
    } else if (selection == 1) {
        menu->node->byte22 = 1;
    } else if (selection == 2) {
        menu->node->byte22 = 2;
    } else {
        menu->node->byte22 = 3;
        index = 0;
        selection = menu->unk_108 + menu->unk_110 - 3;
        menu->node->targetResourceId = 0;
        for (resource = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); resource != NULL; resource = resource->next) {
            if (index == selection) {
                menu->node->targetResourceId = resource->resTypeId;
                break;
            }
            index++;
        }
        if (menu->node->targetResourceId == 0) {
            for (resource = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR); resource != NULL; resource = resource->next) {
                if (index == selection) {
                    menu->node->targetResourceId = resource->resTypeId;
                    break;
                }
                index++;
            }
        }
    }
    FUN_0036f640(menu);
    return 0;
}
#pragma pop
#pragma opt_propagation reset

// FUN_003670F0
s32 FUN_003670f0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->payload.h003670f0.word04 = menu->value16c;
    FUN_0036f640(menu);
    return 0;
}


// FUN_00367190
s32 FUN_00367190(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->payload.h00367190.word04 = menu->fields.i[1];
    child->payload.h00367190.half08 = menu->fields.i[2];
    FUN_0036f640(menu);
    return 0;
}


// FUN_00367230
s32 FUN_00367230(s32 mode, s16 arg, EvtEventWork* menu)
{
    Resrc* resource = menu->editedResource;
    EvtNode* node = menu->node;
    EvtChildNode* child;
    s32 index;
    s32 limit;

    if (node == NULL) {
        child = NULL;
    } else {
        child = node->childHead;
        index = 0;
        limit = menu->cursor + menu->scroll;
        while (index < limit && child != NULL) {
            child = child->next;
            index++;
        }
    }
    if (child == NULL || resource == NULL) {
        return 0;
    }
    switch (node->kind) {
    case 1:
    case 0x30:
        if (menu->selectedField == 3) {
            menu->selectedField = 0;
            menu->fields.i[8] = child->payload.angle.blink;
            menu->fields.i[9] = child->payload.angle.blinkMode;
            menu->fields.i[10] = child->payload.angle.blinkOn;
            menu->fields.i[11] = child->payload.angle.blinkOff;
            FUN_0036f5f0(0x2e, 0xc, 0x18, menu);
            return 0;
        }
        child->payload.angle.angle = (f32)menu->fields.i[0];
        child->payload.angle.duration = menu->value16c;
        FUN_0038a620(menu, 1);
        break;
    default:
        K_Assert("mt_evtMain.c", 0x1aa3);
        break;
    }
    FUN_0036f640(menu);
    return 0;
}


// FUN_00367390
s32 FUN_00367390(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->area = menu->clipboardArea;
    FUN_0036f640(menu);
    return 0;
}


// FUN_00367440
s32 FUN_00367440(s32 mode, s16 arg, EvtEventWork* menu)
{
    evtMenuSelectedChild(menu);
    FUN_0036f640(menu);
    return 0;
}


// FUN_003674B0
s32 FUN_003674b0(s32 mode, s16 key, EvtEventWork* menu)
{
    EvtNode* node;
    EvtChildNode* child;
    EvtChildBlock48* block;
    s32 index;
    s32 target;

    node = menu->node;
    if (node == NULL) {
        child = NULL;
    } else {
        child = node->childHead;
        index = 0;
        target = menu->cursor + menu->scroll;
        while (index < target && child != NULL) {
            child = child->next;
            index++;
        }
    }
    switch (menu->value16c) {
    case 0:
        child->payload.kindBUp.half04BUp = menu->fields.i[0];
        child->payload.kindBUp.half06BUp = menu->fields.i[1];
        child->payload.kindBUp.half08BUp = menu->fields.i[2];
        child->payload.kindBUp.half0aBUp = menu->fields.i[3];
        child->payload.kindBUp.half0c = menu->fields.i[4];
        break;
    case 1:
        /* kind by layout: no builder sets page 1/5; KOMA's fields match */
        child->payload.kindKoma.half04 = menu->fields.i[0];
        child->payload.kindKoma.half06 = menu->fields.i[1];
        child->payload.kindKoma.half08 = menu->fields.i[2];
        break;
    case 2:
        menu->sceneInfo.fieldMajor = menu->fields.i[0];
        menu->sceneInfo.fieldMinor = menu->fields.i[1];
        menu->sceneInfo.fieldArg2 = menu->fields.i[2];
        menu->sceneInfo.fieldArg3 = menu->fields.i[3];
        break;
    case 3:
        menu->sceneInfo.unk_44 = menu->fields.i[0];
        break;
    case 11:
        menu->sceneInfo.unk_45 = menu->fields.i[0];
        break;
    case 14:
        switch (node->kind) {
        case 1:
        case 48:
            child->payload.kindUnit.half04Unit = menu->fields.i[0];
            child->payload.kindUnit.ubyte08Unit = menu->fields.i[1];
            child->payload.kindUnit.byte09Unit = menu->fields.i[2];
            break;
        }
        break;
    case 15:
        switch (node->kind) {
        case 37:
            child->payload.kindP3eff.byte01P3eff = menu->fields.i[0];
            child->payload.kindP3eff.half04P3eff = menu->fields.i[1];
            child->payload.kindP3eff.ubyte02P3eff = menu->fields.i[2];
            break;
        }
        break;
    case 4:
        block = child->ownedBlock48;
        block->f20 = menu->fields.f[0];
        block->f24 = menu->fields.f[1];
        block->f28 = menu->fields.f[2];
        block->f00 = menu->fields.f[3];
        block->f04 = menu->fields.f[4];
        block->f08 = menu->fields.f[5];
        block->f10 = menu->fields.f[7];
        block->f14 = menu->fields.f[6];
        FUN_0038b140(menu->lightBurst);
        break;
    case 5:
        /* kind by layout: no builder sets page 1/5; KOMA's fields match */
        child->payload.kindKoma.half04 = menu->fields.i[0];
        child->payload.kindKoma.half06 = menu->fields.i[1];
        child->payload.kindKoma.half08 = menu->fields.i[2];
        child->payload.kindKoma.half0a = menu->fields.i[3];
        child->payload.kindKoma.half0c = menu->fields.i[4];
        child->payload.kindKoma.half0e = menu->fields.i[5];
        break;
    case 6:
        switch (child->payload.kindP3eff.mode) {
        case 0:
            child->payload.kindP3eff.byte01P3eff = menu->fields.i[0];
            child->payload.kindP3eff.byte02P3eff = menu->fields.i[1];
            child->payload.kindP3eff.byte03P3eff = menu->fields.i[2];
            break;
        }
        break;
    case 7:
        child->payload.kindP3eff.byte01P3eff = menu->fields.i[0];
        child->payload.kindP3eff.half02P3eff = menu->fields.i[1];
        break;
    case 12:
        switch (node->kind) {
        case 1:
        case 48:
            switch (child->payload.kindUnit.mode) {
            case 6: {
                RwV3d* outPosition;
                RwV3d* outTarget;

                outPosition = NULL;
                outTarget = NULL;
                FUN_00386210(&outPosition, &outTarget);
                child->payload.kindUnit.float08Unit = outTarget->x;
                child->payload.kindUnit.float0cUnit = outTarget->y;
                child->payload.kindUnit.word10Unit = 0;
                break;
            }
            }
            break;
        }
        break;
    case 13:
        child->payload.kindPadact.half04Padact = menu->fields.i[0];
        child->payload.kindPadact.half06Padact = menu->fields.i[1];
        child->payload.kindPadact.half08Padact = menu->fields.i[2];
        child->payload.kindPadact.half0aPadact = menu->fields.i[3];
        break;
    case 8:
        switch (node->kind) {
        case 37: {
            RwV3d* position;
            RwV3d* aim;

            position = NULL;
            aim = NULL;
            FUN_00386110(&position, &aim);
            child->payload.kindP3eff.float04P3eff = position->x;
            child->payload.kindP3eff.float08P3eff = position->y;
            child->payload.kindP3eff.float0cP3eff = position->z;
            child->payload.kindP3eff.float10P3eff = aim->x;
            child->payload.kindP3eff.float14P3eff = aim->y;
            child->payload.kindP3eff.float18P3eff = aim->z;
            break;
        }
        case 1:
        case 48:
            switch (child->payload.kindUnit.mode) {
            case 1: {
                RwV3d* position;
                RwV3d* aim;

                position = NULL;
                aim = NULL;
                FUN_00386110(&position, &aim);
                switch (child->payload.kindUnit.byte04Unit) {
                case 0:
                    child->payload.kindUnit.float08Unit = position->x;
                    child->payload.kindUnit.float0cUnit = position->y;
                    child->payload.kindUnit.float10Unit = position->z;
                    break;
                case 2:
                    child->payload.kindUnit.float08Unit = position->x;
                    child->payload.kindUnit.float0cUnit = position->y;
                    child->payload.kindUnit.float10Unit = position->z;
                    child->payload.kindUnit.float18Unit = aim->x;
                    child->payload.kindUnit.float1cUnit = aim->y;
                    break;
                }
                break;
            }
            }
            break;
        }
        break;
    case 9:
        child->payload.kindCtlCam.float08CtlCam = menu->fields.f[0];
        child->payload.kindCtlCam.float0c = menu->fields.f[1];
        child->payload.kindCtlCam.float10 = menu->fields.f[2];
        child->payload.kindCtlCam.float14 = menu->fields.f[3];
        child->payload.kindCtlCam.float18CtlCam = menu->fields.f[4];
        child->payload.kindCtlCam.float1cCtlCam = menu->fields.f[5];
        FUN_0038a620(menu, 2);
        break;
    case 10:
        switch (node->kind) {
        case 33: {
            u16* table;
            s32* unused;
            s32* indexPtr;
            s32* value;

            table = NULL;
            FUN_00386390(&table, &unused, &indexPtr, &value);
            child->payload.kindCtlCam.half04CtlCam = table[*indexPtr];
            child->payload.kindCtlCam.half06CtlCam = *value;
            break;
        }
        }
        break;
    case 16:
        child->payload.kindUnit.half04Unit = menu->fields.i[0];
        child->payload.kindUnit.float08Unit = menu->fields.f[1];
        break;
    case 17:
        menu->sceneInfo.half4a = menu->fields.i[0];
        break;
    }
    FUN_0036f640(menu);
    return 0;
}


#pragma opt_common_subs reset
// FUN_00367A20
s32 FUN_00367a20(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtNode* node;
    EvtChildNode* child;
    Resrc* res;
    u32 window;
    s8 operation;
    RwV3d source1;
    RwV3d target1;
    RwV3d source2;
    RwV3d target2;

    node = menu->node;
    child = evtMenuSelectedChild(menu);
    child->payload.h00367a20.byte04 = menu->fields.i[0];
    child->payload.h00367a20.byte05 = menu->fields.i[1];
    child->payload.h00367a20.half06 = menu->fields.i[2];
    child->payload.h00367a20.byte14 = menu->fields.i[3];
    child->payload.h00367a20.byte15 = menu->fields.i[4];
    child->payload.h00367a20.byte16 = menu->fields.i[5];
    if (child->payload.h00367a20.byte04 == 1 && child->ownedBlock40 == NULL) {
        FUN_0038d790(child);
    }
    if (menu->selectedField == 6 && menu->fields.i[0] != 2) {
        menu->selectedField = 0;
        menu->fields.i[8] = child->payload.h00367a20.byte24;
        menu->fields.i[9] = child->payload.h00367a20.byte25;
        menu->fields.i[10] = child->payload.h00367a20.byte26;
        menu->fields.i[11] = child->payload.h00367a20.byte27;
        FUN_0036f5f0(0x2e, 0xc, 0x18, menu);
    } else if (menu->selectedField == 7) {
        operation = child->payload.h00367a20.byte04;
        if (operation == 0) {
            source1.x = child->payload.h00367a20.float08;
            source1.y = child->payload.h00367a20.float0c;
            source1.z = child->payload.h00367a20.float10;
            target1.x = 0.0f;
            target1.y = 0.0f;
            target1.z = 0.0f;
            window = FUN_00386130(menu, &source1, &target1);
            menu->editWindow = window;
            FUN_0036f5f0(0x1a, 0, 0, menu);
        } else if (operation == 1) {
            res = MT_Scene_GetRes(node->flags);
            if (res != NULL) {
                FUN_0037cf50(child->ownedBlock40, &res->position, &res->rotation);
                FUN_0036f5f0(0x1c, 0xc, 0x1c, menu);
            }
        } else if (operation == 2) {
            source2.x = child->payload.h00367a20.float08;
            source2.y = child->payload.h00367a20.float0c;
            source2.z = child->payload.h00367a20.float10;
            target2.x = child->payload.h00367a20.float18;
            target2.y = child->payload.h00367a20.float1c;
            target2.z = 0.0f;
            window = FUN_00386130(menu, &source2, &target2);
            menu->editWindow = window;
            FUN_0036f5f0(0x1a, 0, 0, menu);
        }
    } else {
        FUN_0036f640(menu);
    }
    return 0;
}


// FUN_00367CB0
s32 FUN_00367cb0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child->ownedBlock40 != NULL) {
        *child->ownedBlock40 = gEvtMenuPath;
    }
    FUN_0036f640(menu);
    return 0;
}


// FUN_00367D70
s32 FUN_00367d70(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00367d70.byte05 = menu->fields.i[0];
    child->payload.h00367d70.byte04 = menu->fields.i[1];
    FUN_0036f640(menu);
    return 0;
}


// FUN_00367E00
s32 FUN_00367e00(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00367e00.half0c = menu->fields.i[0];
    child->payload.h00367e00.half0e = menu->fields.i[1];
    child->payload.h00367e00.byte10 = menu->fields.i[2];
    child->payload.h00367e00.half04 = menu->fields.i[3];
    child->payload.h00367e00.half06 = menu->fields.i[4];
    child->payload.h00367e00.half08 = menu->fields.i[5];
    child->payload.h00367e00.half0a = menu->fields.i[6];
    child->payload.h00367e00.byte12 = menu->fields.i[7];
    FUN_0036f640(menu);
    return 0;
}


// FUN_00367EC0
s32 FUN_00367ec0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtNode* node;
    EvtChildNode* child;
    Resrc* res;
    RwV3d source;
    RwV3d target;
    u32 window;

    node = menu->node;
    child = evtMenuSelectedChild(menu);
    child->payload.h00367ec0.byte04 = menu->fields.i[0];
    child->payload.h00367ec0.byte05 = menu->fields.i[1];
    if (menu->fields.i[0] != 0) {
        child->payload.h00367ec0.float08 = 0;
        child->payload.h00367ec0.float0c = 0;
        child->payload.h00367ec0.float10 = 0;
    }
    if (menu->selectedField == 2 && menu->fields.i[0] == 0) {
        if (node != NULL && (res = MT_Scene_GetRes(node->flags)) != NULL &&
            child->payload.h00367ec0.byte04 == 0) {
            source.x = res->position.x;
            source.y = res->position.y;
            source.z = res->position.z;
            target.x = child->payload.h00367ec0.float08;
            target.y = child->payload.h00367ec0.float0c;
            target.z = 0.0f;
            window = FUN_00386230(menu, &source, &target);
            menu->editWindow = window;
            FUN_0036f5f0(0x1a, 0, 0, menu);
        }
    } else {
        FUN_0036f640(menu);
    }
    return 0;
}


// FUN_00368020
s32 FUN_00368020(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368020.byte00 = menu->fields.i[0];
    child->payload.h00368020.byte01 = menu->fields.i[1];
    child->payload.h00368020.byte02 = menu->fields.i[2];
    child->payload.h00368020.byte03 = menu->fields.i[3];
    child->payload.h00368020.half08 = menu->fields.i[4];
    child->payload.h00368020.half0a = menu->fields.i[5];
    child->payload.h00368020.half0c = menu->fields.i[6];
    child->payload.h00368020.half0e = menu->fields.i[7];
    FUN_0036f640(menu);
    return 0;
}


// FUN_003680E0
s32 FUN_003680e0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtNode* node;
    EvtChildNode* child;
    s32 field;

    node = menu->node;
    child = evtMenuSelectedChild(menu);
    field = menu->selectedField;
    if (field == 0) {
        RwV3d position = {0};
        RwV3d rotation = {0};

        switch (node->kind) {
        case 0x29:
            switch (child->payload.h00368b00.operation) {
            case 0:
            case 5:
                if (child->ownedBlock40 == NULL) {
                    FUN_0038d790(child);
                }
                FUN_0037cf50(child->ownedBlock40, &position, &rotation);
                FUN_0036f5f0(0x1c, 0xc, 0x1c, menu);
                break;
            }
            break;
        }
    } else if (field == 1) {
        switch (node->kind) {
        case 0x29:
            switch (child->payload.h00368b00.operation) {
            case 0:
            case 5:
            case 4:
            case 3:
                menu->unk_108 = 0;
                menu->unk_110 = 0;
                menu->unk_660 = 3;
                FUN_0036f5f0(10, 0x26, 0xd, menu);
                break;
            }
            break;
        }
    } else if (field == 2) {
        FUN_0036f640(menu);
    }
    return 0;
}


// FUN_003682F0
s32 FUN_003682f0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h003682f0.half00 = menu->fields.i[0];
    child->payload.h003682f0.half02 = menu->fields.i[1];
    child->payload.h003682f0.half04 = menu->fields.i[2];
    child->payload.h003682f0.half06 = menu->fields.i[3];
    child->payload.h003682f0.half08 = menu->fields.i[4];
    child->payload.h003682f0.half0a = menu->fields.i[5];
    FUN_0036f640(menu);
    return 0;
}


// FUN_003683A0
s32 FUN_003683a0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h003683a0.byte04 = menu->fields.i[0];
    child->payload.h003683a0.byte05 = menu->fields.i[1];
    child->payload.h003683a0.byte06 = menu->fields.i[2];
    child->payload.h003683a0.word08 = menu->fields.i[3];
    FUN_0036f640(menu);
    return 0;
}


// FUN_00368440
s32 FUN_00368440(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368440.half00 = menu->fields.i[0];
    child->payload.h00368440.half02 = menu->fields.i[1];
    FUN_0036f640(menu);
    return 0;
}


// FUN_003684D0
s32 FUN_003684d0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (menu->selectedField == 6) {
        menu->unk_108 = 0;
        menu->unk_110 = 0;
        menu->unk_660 = 3;
        FUN_0036f5f0(10, 0x26, 0xd, menu);
    } else {
        child->payload.h003684d0.byte04 = menu->fields.i[0];
        child->payload.h003684d0.byte05 = menu->fields.i[1];
        child->payload.h003684d0.byte08 = menu->fields.i[2];
        child->payload.h003684d0.byte09 = menu->fields.i[3];
        child->payload.h003684d0.byte0a = menu->fields.i[4];
        child->payload.h003684d0.byte0b = menu->fields.i[5];
        FUN_0036f640(menu);
    }
    return 0;
}


// FUN_003685C0
s32 FUN_003685c0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h003685c0.byte00 = menu->fields.i[0];
    child->payload.h003685c0.byte04 = menu->fields.i[1];
    child->payload.h003685c0.byte05 = menu->fields.i[2];
    child->payload.h003685c0.byte06 = menu->fields.i[3];
    child->payload.h003685c0.half08 = menu->fields.i[4];
    child->payload.h003685c0.half0a = menu->fields.i[5];
    child->payload.h003685c0.half0c = menu->fields.i[6];
    child->payload.h003685c0.half0e = menu->fields.i[7];
    FUN_0036f640(menu);
    return 0;
}


// FUN_00368680
s32 FUN_00368680(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368680.half00 = menu->fields.i[0];
    child->payload.h00368680.half02 = menu->fields.i[1];
    FUN_0036f640(menu);
    return 0;
}


// FUN_00368710
s32 FUN_00368710(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;

    node = menu->node;
    child = evtMenuSelectedChild(menu);
    switch (node->kind) {
    case 0x21:
        child->payload.h00368710.byte20 = menu->fields.i[0];
        break;
    default:
        break;
    }
    FUN_0036f640(menu);
    return 0;
}


// FUN_003687B0
s32 FUN_003687b0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h003687b0.half04 = menu->fields.i[0];
    FUN_0036f640(menu);
    return 0;
}


// FUN_00368830
s32 FUN_00368830(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368830.byte04 = menu->fields.i[0];
    child->payload.h00368830.byte05 = menu->fields.i[1];
    child->payload.h00368830.half06 = menu->fields.i[2];
    child->payload.h00368830.half08 = menu->fields.i[3];
    child->payload.h00368830.half0a = menu->fields.i[4];
    FUN_0036f640(menu);
    return 0;
}


// FUN_003688D0
s32 FUN_003688d0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (menu->selectedField == 4) {
        menu->unk_108 = 0;
        menu->unk_110 = 0;
        menu->unk_660 = 3;
        FUN_0036f5f0(10, 0x26, 0xd, menu);
    } else {
        child->payload.h003688d0.half04 = menu->fields.i[0];
        child->payload.h003688d0.half06 = menu->fields.i[1];
        child->payload.h003688d0.half08 = menu->fields.i[2];
        child->payload.h003688d0.half0a = menu->fields.i[3];
        child->payload.h003688d0.half0e = menu->fields.i[5];
        child->payload.h003688d0.half10 = menu->fields.i[6];
        child->payload.h003688d0.byte14 = (s16)menu->fields.i[7];
        FUN_0036f640(menu);
    }
    return 0;
}


// FUN_003689C0
s32 FUN_003689c0(s32 mode, s16 arg, EvtEventWork* menu)
{
    evtMenuSelectedChild(menu);
    FUN_0036f640(menu);
    return 0;
}


// FUN_00368A30
s32 FUN_00368a30(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (menu->selectedField == 1) {
        menu->unk_108 = 0;
        menu->unk_110 = 0;
        menu->unk_660 = 3;
        FUN_0036f5f0(10, 0xd, 7, menu);
    } else {
        child->payload.h00368a30.byte04 = menu->fields.i[0];
        child->payload.h00368a30.byte08 = menu->fields.i[2];
        FUN_0036f640(menu);
    }
    return 0;
}


// FUN_00368B00
s32 FUN_00368b00(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;

    node = menu->node;
    child = evtMenuSelectedChild(menu);
    switch (node->kind) {
    case 1:
    case 0x30:
        switch (child->payload.h00368b00.operation) {
        case 1:
            child->payload.h00368b00.byte24 = menu->fields.i[8];
            child->payload.h00368b00.byte25 = menu->fields.i[9];
            child->payload.h00368b00.byte26 = menu->fields.i[10];
            child->payload.h00368b00.byte27 = menu->fields.i[11];
            break;
        case 4:
            child->payload.h00368b00.byte18 = menu->fields.i[8];
            child->payload.h00368b00.byte19 = menu->fields.i[9];
            child->payload.h00368b00.byte1a = menu->fields.i[10];
            child->payload.h00368b00.byte1b = menu->fields.i[11];
            break;
        }
        break;
    }
    FUN_0036f640(menu);
    return 0;
}


// FUN_00368C10
s32 FUN_00368c10(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368c10.byte00 = menu->fields.i[0];
    child->payload.h00368c10.byte01 = menu->fields.i[1];
    child->payload.h00368c10.byte02 = menu->fields.i[2];
    child->payload.h00368c10.byte03 = menu->fields.i[3];
    FUN_0036f640(menu);
    return 0;
}


// FUN_00368CB0
s32 FUN_00368cb0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;
    s32 value;

    value = menu->value16c;
    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->payload.h00368cb0.half00 = value;
    child->payload.h00368cb0.byte05 = menu->fields.i[0];
    child->payload.h00368cb0.byte06 = menu->fields.i[1];
    if ((child->payload.h00368cb0.half00 >> 0xc & 0xf) != 0) {
        child->payload.h00368cb0.half02 = 0;
    }
    FUN_0036f640(menu);
    return 0;
}


// FUN_00368D70
s32 FUN_00368d70(s32 task, s16 arg, EvtEventWork* work)
{
  u32 mode;
  u32 majorNo;
  u32 minorNo;
  s32 state;
  s32 started;

  started = 0;
  state = work->cursor104;
  switch (state) {
  case 0:
  case 1:
  case 2:
    FUN_00386e20(work,gEvtMajorNo);
    FUN_00386e40(work,gEvtMinorNo);
    majorNo = FUN_00386e10(work);
    minorNo = FUN_00386e30(work);
    FUN_00523ac8((int)work->eventName,(int)"E%3d_%03d",majorNo,minorNo);
    state = work->cursor104;
    if (state == 0) {
      FUN_0038e860(1,work);
    }
    else if (state == 1) {
      majorNo = FUN_00386e10(work);
      minorNo = FUN_00386e30(work);
      FUN_00393e30(work,majorNo,minorNo,0,0,FUN_0036e690);
    }
    else if (state == 2) {
      majorNo = FUN_00386e10(work);
      minorNo = FUN_00386e30(work);
      FUN_00393e30(work,majorNo,minorNo,0,1,FUN_0036e690);
    }
    started = 1;
    break;
  default:
    K_Assert("mt_evtMain.c", 0x1efb);
  }
  if (started) {
    mode = 0xffffffff;
  }
  else {
    mode = 0;
  }
  return mode;
}


/* Resource-selection commit of the edit pages: the selected child (shared evtMenuSelectedChild walk), the nth resource of the page's type
 * (`unk_108 + unk_110` counts across the type list, as retail does), and the chosen resource id written back into the child payload by
 * field kind. The edited-value mirrors read the stored field back (`menu->fields.i[n] = child->...`), which is what produces retail's
 * store-then-sign-extend order. */
// FUN_00368F20
s32 FUN_00368f20(s32 mode, s32 key, EvtEventWork* menu)
{
    s8 fieldKind;
    s32 count;
    s32 kind;
    s32 type;
    u16 resourceId;
    EvtChildNode* child;
    Resrc* resource;
    ResrcManager* manager;

    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    manager = MT_Scene_GetResManager();
    if (manager == NULL) {
        return 0;
    }
    if (menu->unk_108 + menu->unk_110 == 0) {
        resource = NULL;
    } else {
        resource = NULL;
        count = 0;
        for (type = 0; type < 0x16; type++) {
            if (menu->unk_660 == type) {
                resource = resrcMngGetListHead(manager, type);
                while (resource != NULL) {
                    count++;
                    if (count == menu->unk_108 + menu->unk_110) {
                        type = 0x16;
                        break;
                    }
                    resource = resource->next;
                }
            }
        }
    }
    if (resource == NULL) {
        resourceId = 0;
    } else {
        resourceId = resource->resTypeId;
    }
    if (key == 0x17) {
        if (resource == NULL) {
            EvtPositionPageSelection selection;

            selection.word = menu->positionSelection.word;
            selection.fields.resourceId = resourceId;
            menu->positionSelection.word = selection.word;
        } else {
            EvtPositionPageSelection selection;

            selection.word = menu->positionSelection.word;
            selection.fields.resourceId = resourceId;
            menu->positionSelection.word = selection.word;
        }
    } else {
        kind = menu->node->kind;
        fieldKind = gEvtFieldKinds[kind][menu->childCursor158];
        switch (fieldKind) {
        case 13:
            switch (kind) {
            case 20:
            case 21:
                child->payload.kindD3p.slotD3p[menu->word114] = -1;
                break;
            }
            break;
        case 29:
            switch (kind) {
            case 47:
                child->payload.kindFieldobj.half02 = resourceId;
                break;
            case 49:
                child->payload.kindFieldeff.half02 = resourceId;
                break;
            }
            break;
        case 28:
            switch (kind) {
            case 41:
                switch (child->payload.kindCEvent.mode) {
                case 0:
                case 3:
                case 4:
                case 5:
                    child->payload.kindCEvent.half04CEvent = resourceId;
                    menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                    break;
                case 2:
                    child->payload.kindCEvent.half0cCEvent = resourceId;
                    menu->fields.i[6] = (u16)resourceId;
                    break;
                case 7:
                    if (menu->selectedField == 4) {
                        child->payload.kindCEvent.half0cCEvent = resourceId;
                        menu->fields.i[4] = child->payload.kindCEvent.half0cCEvent;
                    }
                    printf("ageru pre basiclist\n", fieldKind);
                    break;
                case 9:
                    child->payload.kindCEvent.half06CEvent = resourceId;
                    menu->fields.i[1] = child->payload.kindCEvent.half06CEvent;
                    break;
                }
                break;
            }
            break;
        case 10:
            switch (kind) {
            case 3:
            case 26:
                child->payload.kindD3p.half06 = -1;
                break;
            case 9:
                break;
            case 18:
                child->payload.kindBed.half02 = -1;
                break;
            }
            break;
        case 19:
            switch (child->payload.kindUnit.mode) {
            case 3:
                child->payload.kindUnit.half04Unit = -1;
                break;
            }
            break;
        }
    }
    FUN_0036f640(menu);
    return 0;
}


#pragma opt_loop_invariants reset
// FUN_00369320
s32 FUN_00369320(s32 mode, s32 key, EvtEventWork* menu)
{
    EvtChildNode* child;
    EvtNode* node;
    s32 kind;
    s32 value;
    f32 floatValue;

    value = menu->value16c;
    floatValue = menu->value;
    if (menu->editMode == 0) {
        switch (menu->cursor104) {
        case 5:
            menu->limit = value + 1;
            FUN_0036f640(menu);
            return 0;
        case 6:
            FUN_0038b6e0(menu, value, menu->frame);
            FUN_0038b960(menu, menu->frame, value);
            FUN_0038bc70(menu, menu->frame, value);
            FUN_0036f640(menu);
            return 0;
        case 11:
            evtCutinSetSequenceIndex(menu, value);
            FUN_00393f30(menu, FUN_0036e690);
            FUN_0036f640(menu);
            FUN_0036f640(menu);
            return 0;
        }
    } else if (menu->editMode == 1) {
        switch (key) {
        case 0xf:
            node = menu->node;
            switch (gEvtMenuPickRows[node->kind].parts[menu->subIndex]) {
            case 0:
            case 1:
            case 2:
                break;
            case 3:
                node->byte22 = value;
                break;
            }
            FUN_0036f640(menu);
            return 0;
        }
    }
    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    kind = menu->node->kind;
    switch (gEvtFieldKinds[kind][menu->childCursor158]) {
    case 1:
        child->unk_02 = value;
        break;
    case 2:
        switch (kind) {
        case 7:
            child->payload.kindQuake.half00 = value;
            break;
        }
        break;
    case 3:
        switch (kind) {
        case 8:
            child->payload.kindBlur.half00 = value;
            break;
        case 12:
            child->payload.kindFf.half02 = value;
            break;
        case 31:
            child->payload.kindRendertex.half02 = value;
            break;
        }
        break;
    case 28:
        switch (kind) {
        case 39:
            child->payload.kindKeyfree.half04 = value;
            break;
        case 5:
            if (child->payload.kindAdxSe.byte02 == 0 || child->payload.kindAdxSe.byte02 == 2) {
                child->payload.kindAdxSe.half00 = value;
            } else {
                child->payload.kindAdxSe.half04 = value;
            }
            break;
        }
        break;
    case 4:
        child->payload.kindStage.half02 = value;
        break;
    case 5:
        break;
    case 6:
        child->payload.kindCamera.float00Camera = 0.017453292f * floatValue;
        break;
    case 8:
        switch (kind) {
        case 5:
            child->payload.kindAdxSe.half00 = value;
            break;
        case 19:
            child->payload.kindAdxBgm.half02 = value;
            break;
        case 3:
        case 26:
            child->payload.kindD3p.byte05D3p = value;
            break;
        case 12:
            child->payload.kindFf.word04 = value;
            break;
        case 18:
            child->payload.kindBed.byte04 = value;
            break;
        case 4:
            child->payload.kindMessage.half00 = value;
            break;
        case 28:
            break;
        case 29:
            child->payload.kindMovie.half00 = value;
            break;
        case 6:
            child->payload.kindFade.half02 = value;
            break;
        case 30:
            child->payload.kindTimei.half00 = value;
            break;
        case 2:
            child->payload.kindCamera.half06 = value;
            break;
        case 38:
            child->payload.kindJump.half00 = value;
            break;
        case 48:
            child->payload.kindPackUnit.byte21 = value;
            break;
        }
        break;
    case 21:
        break;
    case 7:
        child->payload.kindCamera.half02Camera = value;
        break;
    case 19:
        break;
    case 23:
        if (child->payload.kindBUp.mode == 0) {
            child->payload.kindBUp.half04BUp = value;
        } else if (child->payload.kindBUp.mode == 1) {
            child->payload.kindBUp.half04BUp = value;
        }
        break;
    case 25:
        if (child->payload.kindP3eff.mode == 2) {
            child->payload.kindP3eff.byte01P3eff = value;
        }
        break;
    }
    FUN_0036f640(menu);
    return 0;
}


// FUN_003698A0
s32 FUN_003698a0(s32 mode, s16 arg, EvtEventWork* menu)
{
    EvtChildNode* child;
    s32 kind;

    child = evtMenuSelectedChild(menu);
    if (child != NULL) {
        kind = menu->node->kind;
        switch (gEvtFieldKinds[kind][menu->childCursor158]) {
        case 0:
            child->start = menu->value16c - menu->node->half20;
            FUN_00361270(menu->node);
            break;
        case 9:
            switch (kind) {
            case 3:
            case 26:
            case 20:
            case 21:
                child->payload.timing.alternateEndFrame = menu->value16c;
                break;
            case 18:
                child->payload.timing.endFrame = menu->value16c;
                break;
            case 33:
                child->payload.timing.endFrame = menu->value16c;
                break;
            }
            break;
        case 15:
            child->unk_02 = menu->value16c;
            break;
        }
        FUN_0036f640(menu);
    }
    return 0;
}


/* edit-page opener externs */
extern void FUN_0038a590(EvtEventWork *menu, s32 mode);
/* Old-style on purpose (retail call shape): the definition in mt_evtMenu.c takes (menu, u16 selectedId, u32 value), but the call at
 * 0x36afd8 (inside FUN_00369a20, camera kind) loads the u16 field and the s16 field as plain promoted ints in argument order and
 * moves the menu pointer last ($a1, $a2, $a0). A prototyped call hoists the s16-to-u32 conversion ahead of the u16 load
 * (measured: 2 edits). */
extern u32 FUN_00386430();
/* Edit-page opener: pushes the edit page that matches the selected child field (menu->fieldKind). The nested switches carry the retail label order (a small switch compiles its compare chain in reverse source
 * order; empty cases such as 33 in the first inner switch and the 11/13/14/15/23/27/16/17 group are explicit), single-test `if`s are
 * a mix of `if` and one-case `switch` exactly as measured. */
/* W455 retail dispatch table maps event states 0xe, 0x15, and 0x18 to the
 * shared empty target; keep those explicit no-op cases in the source. */
// FUN_00369A20
s32 FUN_00369a20(s32 key, s16 arg, EvtEventWork* menu)
{
    EvtNode* node;
    EvtChildNode* child;
    EvtBlock30* block;
    s8 curveKind;
    Resrc* resource;
    s32 index;
    s32 target;
    s32 kind;
    RwV3d position;
    RwV3d target3;

    if (key == -4) {
        if (menu->childCursor158 == 0) {
            menu->subIndex = 0;
        } else {
            menu->subIndex = 1;
        }
        FUN_0036f5f0(0xf, 0xc, 0x1c, menu);
        return 0;
    }
    node = menu->node;
    if (menu->cursor + menu->scroll < node->childCount) {
        if (key == -2) {
            menu->fieldKind = -1;
            menu->cursor118 = 0;
            menu->itemCount = 3;
            menu->title = "DELETE FRAME.OK? ";
            menu->itemNames = sYesNoDeleteAllNames;
            FUN_0036f5f0(2, 0x12, 0xb, menu);
            return 0;
        }
        if (key != -3) {
            menu->fieldKind = gEvtFieldKinds[node->kind][menu->childCursor158];
            node = menu->node;
            if (node == NULL) {
                child = NULL;
            } else {
                child = node->childHead;
                index = 0;
                target = menu->cursor + menu->scroll;
                while (index < target && child != NULL) {
                    child = child->next;
                    index++;
                }
            }
            switch (menu->fieldKind) {
            case 0:
                menu->value16c = child->start + node->half20;
                menu->lowerBound = menu->node->half20;
                menu->upperBound = menu->limit - 1;
                FUN_0036f5f0(6, 0xf, 0xa, menu);
                break;
            case 9:
                menu->lowerBound = 0;
                menu->upperBound = 0x2710;
                switch (menu->node->kind) {
                case 3:
                case 26:
                case 20:
                case 21:
                    menu->value16c = child->payload.kindD3p.half02;
                    FUN_0036f5f0(6, 0xf, 0xa, menu);
                    break;
                case 18:
                    menu->value16c = child->payload.kindBed.half00Bed;
                    FUN_0036f5f0(6, 0xf, 0xa, menu);
                    break;
                case 33:
                    break;
                }
                break;
            case 15:
                menu->lowerBound = 0;
                menu->upperBound = 0x2710;
                menu->value16c = child->unk_02;
                FUN_0036f5f0(6, 0xf, 0xa, menu);
                break;
            case 1:
                menu->value16c = child->unk_02;
                menu->lowerBound = 0;
                menu->upperBound = 0x2710;
                if (menu->node->kind != 0xa || menu->node->byte22 == 3) {
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                }
                break;
            case 2:
                switch (node->kind) {
                case 7:
                    menu->value16c = child->payload.kindQuake.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xbb8;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                }
                break;
            case 3:
                switch (node->kind) {
                case 8:
                    menu->value16c = child->payload.kindBlur.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xff;
                    break;
                case 12:
                    menu->value16c = child->payload.kindFf.half02;
                    menu->lowerBound = -0xff;
                    menu->upperBound = 0xff;
                    break;
                case 31:
                    menu->value16c = child->payload.kindRendertex.half02;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xff;
                    break;
                }
                if (menu->node->kind != 0x1f || child->payload.kindFade.half00 != 0) {
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                }
                break;
            case 4:
                menu->value16c = child->payload.kindStage.half02;
                menu->lowerBound = -0xff;
                menu->upperBound = 0xff;
                FUN_0036f5f0(7, 0xf, 0xa, menu);
                break;
            case 5:
                switch (node->kind) {
                case 8:
                    menu->cursor118 = child->payload.kindBlur.half04;
                    break;
                case 10:
                    menu->cursor118 = child->unk_04;
                    break;
                case 11:
                case 13:
                case 14:
                case 16:
                case 17:
                case 15:
                case 23:
                    menu->cursor118 = child->payload.kindSfog.half00;
                    break;
                case 24:
                    menu->cursor118 = child->payload.kindTmx.byte00Tmx;
                    break;
                case 25:
                    menu->cursor118 = child->payload.kindRain.half04;
                    break;
                }
                menu->itemCount = 2;
                menu->title = "HOKAN MODE   ";
                menu->itemNames = sOffOnNames;
                FUN_0036f5f0(2, 0x12, 0xa, menu);
                break;
            case 11:
                switch (node->kind) {
                case 9:
                    menu->cursor118 = child->payload.kindLight.half02;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOffOnNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 22:
                    menu->cursor118 = child->payload.kindFbokasi.half00;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOffOnNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 25:
                    menu->cursor118 = child->payload.kindRain.half00;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOffOnNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                }
                break;
            case 16:
                switch (node->kind) {
                case 20:
                case 21:
                    menu->cursor118 = child->payload.kindMg1.byte01Mg1;
                    break;
                case 3:
                case 26:
                    menu->cursor118 = child->payload.kindD3p.slotD3p[0];
                    break;
                }
                menu->itemCount = 2;
                menu->title = "ON/OFF MODE ";
                menu->itemNames = sOffOnNames;
                FUN_0036f5f0(2, 0x12, 0xa, menu);
                break;
            case 12:
                switch (node->kind) {
                case 12:
                    menu->cursor118 = child->payload.kindFf.half00;
                    menu->itemCount = 3;
                    menu->title = "TRANS MODE ";
                    menu->itemNames = sNormalAddSubNames;
                    FUN_0036f5f0(2, 0xd8, 0x78, menu);
                    break;
                case 6:
                    menu->cursor118 = child->payload.kindFade.half00;
                    menu->itemCount = 2;
                    menu->title = "FADE TYPE  ";
                    menu->itemNames = sFadeInOutNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 5:
                    menu->cursor118 = child->payload.kindAdxSe.byte02;
                    menu->itemCount = 4;
                    menu->title = "ADX SE MODE ";
                    menu->itemNames = sAdxSeCommandNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 19:
                    menu->cursor118 = child->payload.kindAdxBgm.half00;
                    menu->itemCount = 7;
                    menu->title = "CONTROL TYPE ";
                    menu->itemNames = sAdxBgmCommandNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 1:
                    menu->cursor118 = child->payload.kindUnit.mode;
                    menu->itemCount = 0xb;
                    menu->title = "UNIT CONTROL TYPE ";
                    menu->itemNames = sUnitModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 48:
                    menu->cursor118 = child->payload.kindPackUnit.mode;
                    menu->itemCount = 0xb;
                    menu->title = "UNIT CONTROL TYPE ";
                    menu->itemNames = sUnitModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 33:
                    menu->cursor118 = child->payload.kindCtlCam.byte02;
                    menu->itemCount = 2;
                    menu->title = "CAMERA CONTROL TYPE ";
                    menu->itemNames = sCtlCamModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 49:
                    menu->cursor118 = child->payload.kindFieldeff.mode;
                    menu->itemCount = 1;
                    menu->title = "FIELD EFFECT MODE ";
                    menu->itemNames = gEvtFieldeffModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 35:
                    menu->cursor118 = child->payload.kindBUp.mode;
                    menu->itemCount = 4;
                    menu->title = "B-UP CONTROL SELECT";
                    menu->itemNames = sBUpModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 36:
                    menu->cursor118 = child->payload.kindKoma.byte00;
                    menu->itemCount = 3;
                    menu->title = "KOMA MODE";
                    menu->itemNames = sKomaModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 37:
                    menu->cursor118 = child->payload.kindP3eff.mode;
                    menu->itemCount = 4;
                    menu->title = "EFFECT MODE";
                    menu->itemNames = sP3effModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 28:
                    menu->cursor118 = child->payload.kindPadact.mode;
                    menu->itemCount = 2;
                    menu->title = "PADACT TYPE";
                    menu->itemNames = sStartStopNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 10:
                    menu->cursor118 = child->payload.kindSlight.half0c;
                    menu->itemCount = 2;
                    menu->title = "CONFIG DRAW STOP";
                    menu->itemNames = sSlightDrawNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 30:
                    menu->cursor118 = child->payload.kindTimei.half02;
                    menu->itemCount = 2;
                    menu->title = "TIMEI FADE DOWN/UP";
                    menu->itemNames = sDownUpNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 31:
                    menu->cursor118 = child->payload.kindRendertex.half00;
                    menu->itemCount = 2;
                    menu->title = "SELECT MODE";
                    menu->itemNames = sCaptureDrawNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 32:
                    menu->cursor118 = child->payload.kindBista.half00;
                    menu->itemCount = 2;
                    menu->title = "BISTA MODE";
                    menu->itemNames = sBistaInOutNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 24:
                    menu->cursor118 = child->payload.kindTmx.byte14;
                    menu->itemCount = 2;
                    menu->title = "PRIORITY";
                    menu->itemNames = sHighLowNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 3:
                case 26:
                case 20:
                case 21:
                    menu->cursor118 = child->payload.kindD3p.byte08D3p;
                    menu->itemCount = 2;
                    menu->title = "FADE MODE";
                    menu->itemNames = sFadeOutInNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 29:
                    menu->cursor118 = child->payload.kindMovie.byte04;
                    menu->itemCount = 2;
                    menu->title = "END STOP MODE";
                    menu->itemNames = sNormalEndStopNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 34:
                    menu->cursor118 = child->payload.kindWait.byte00;
                    menu->itemCount = 2;
                    menu->title = "WAIT MODE SELECT";
                    menu->itemNames = sMessageFadesyncWaitNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 4:
                    menu->cursor118 = 0;
                    menu->itemCount = 2;
                    menu->title = "MESSAGE STOP";
                    menu->itemNames = sStopNoStopNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 39:
                    menu->cursor118 = 0;
                    menu->itemCount = 2;
                    menu->title = "KEYFREE SELECT  ";
                    menu->itemNames = sNoKeyfreeKeyfreeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 41:
                    menu->cursor118 = child->payload.kindCEvent.mode;
                    menu->itemCount = 0xe;
                    menu->title = "CUSTOM EVENT SELECT  ";
                    menu->itemNames = gEvtCEventModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 43:
                    menu->cursor118 = child->payload.kindCondOn.byte00;
                    menu->itemCount = 6;
                    menu->title = "COND ON SELECT  ";
                    menu->itemNames = sCondOnNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 47:
                    menu->cursor118 = child->payload.kindFieldobj.mode;
                    menu->itemCount = 2;
                    menu->title = "FIELDOBJ EDIT PARAM  ";
                    menu->itemNames = gEvtFieldobjModeNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                }
                break;
            case 6:
                menu->value = 57.29578f * child->payload.kindCamera.float00Camera;
                menu->minimum = 1.0f;
                menu->maximum = 180.0f;
                FUN_0036f5f0(8, 0xf, 0xa, menu);
                break;
            case 8:
                switch (node->kind) {
                case 5:
                    menu->value16c = child->payload.kindAdxSe.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x2710;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 19:
                    menu->value16c = child->payload.kindAdxBgm.half02;
                    if (child->payload.kindAdxBgm.half00 == 3) {
                        menu->lowerBound = -1;
                    } else {
                        menu->lowerBound = 0;
                    }
                    menu->upperBound = 0xff;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 3:
                case 26:
                    menu->value16c = child->payload.kindD3p.slotD3p[1];
                    menu->lowerBound = -1;
                    menu->upperBound = 0x7f;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 12:
                    menu->value16c = child->payload.kindFf.word04;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xff;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 18:
                    menu->value16c = child->payload.kindBed.byte04;
                    menu->lowerBound = 0;
                    menu->upperBound = 2;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 4:
                    menu->value16c = child->payload.kindMessage.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x1f4;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 6:
                    menu->value16c = child->payload.kindFade.half02;
                    if (child->payload.kindFade.half00 == 0) {
                        menu->lowerBound = -1;
                    } else {
                        menu->lowerBound = 0;
                    }
                    menu->upperBound = 7;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 28:
                    break;
                case 29:
                    menu->value16c = child->payload.kindMovie.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xb4;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 30:
                    menu->value16c = child->payload.kindTimei.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x3c;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 1:
                    menu->value16c = child->payload.kindUnit.half10Unit;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x3e7;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 2:
                    menu->value16c = child->payload.kindCamera.half06;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x3e7;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 38:
                    menu->value16c = child->payload.kindJump.half00;
                    menu->lowerBound = menu->startFrame;
                    menu->upperBound = menu->limitMax;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;

                }
                break;
            case 22:
                menu->selectedField = 0;
                FUN_0038a590(menu, 1);
                break;
            case 23:
                switch (child->payload.kindBUp.mode) {
                case 0:
                    menu->fields.i[0] = child->payload.kindBUp.half04BUp;
                    menu->fields.i[1] = child->payload.kindBUp.half06BUp;
                    menu->fields.i[2] = child->payload.kindBUp.half08BUp;
                    menu->fields.i[3] = child->payload.kindBUp.half0aBUp;
                    menu->fields.i[4] = child->payload.kindBUp.half0c;
                    menu->editWindow = FUN_00385bd0(menu, menu->slots.parentWindow);
                    FUN_0036f5f0(0x1a, 0, 0, menu);
                    break;
                case 1:
                    break;
                case 2:
                    menu->cursor118 = 0;
                    menu->itemCount = 2;
                    menu->title = "KUCHI";
                    menu->itemNames = sKuchiMepachiOffOnNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 3:
                    menu->cursor118 = 0;
                    menu->itemCount = 2;
                    menu->title = "MEPACHI";
                    menu->itemNames = sKuchiMepachiOffOnNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                }
                break;
            case 25:
                switch (child->payload.kindP3eff.mode) {
                case 0:
                    menu->fields.i[0] = child->payload.kindP3eff.byte01P3eff;
                    menu->fields.i[1] = child->payload.kindP3eff.byte02P3eff;
                    menu->fields.i[2] = child->payload.kindP3eff.byte03P3eff;
                    menu->editWindow = FUN_00385f90(menu);
                    FUN_0036f5f0(0x1a, 0, 0, menu);
                    break;
                case 1:
                    menu->fields.i[0] = child->payload.kindP3eff.byte01P3eff;
                    menu->fields.i[1] = child->payload.kindP3eff.half02P3eff;
                    menu->editWindow = FUN_00386060(menu);
                    FUN_0036f5f0(0x1a, 0, 0, menu);
                    break;
                case 2:
                    menu->value16c = child->payload.kindP3eff.byte01P3eff;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x10;
                    FUN_0036f5f0(7, 0xd, 0x11, menu);
                    break;
                case 3:
                    menu->editWindow = FUN_00386860(menu, child->payload.kindP3eff.byte01P3eff, child->payload.kindP3eff.half04P3eff, child->payload.kindP3eff.ubyte02P3eff);
                    FUN_0036f5f0(0x1a, 0xa, 0x12, menu);
                    break;
                }
                break;
            case 26:
                switch (node->kind) {
                case 0x25:
                    if (child->payload.kindP3eff.mode == 0 || child->payload.kindP3eff.mode == 1) {
                        position.x = child->payload.kindP3eff.float04P3eff;
                        position.y = child->payload.kindP3eff.float08P3eff;
                        position.z = child->payload.kindP3eff.float0cP3eff;
                        target3.x = child->payload.kindP3eff.float10P3eff;
                        target3.y = child->payload.kindP3eff.float14P3eff;
                        target3.z = child->payload.kindP3eff.float18P3eff;
                        menu->editWindow = FUN_00386130(menu, &position, &target3);
                        FUN_0036f5f0(0x1a, 0, 0, menu);
                    }
                    break;
                }
                break;
            case 27:
                if (child->payload.kindCtlCam.byte02 == 0) {
                    if (MT_Scene_GetRes(0x1e59) != NULL) {
                        FUN_0038a590(menu, 2);
                        menu->fields.f[0] = child->payload.kindCtlCam.float08CtlCam;
                        menu->fields.f[1] = child->payload.kindCtlCam.float0c;
                        menu->fields.f[2] = child->payload.kindCtlCam.float10;
                        menu->fields.f[3] = child->payload.kindCtlCam.float14;
                        menu->fields.f[4] = child->payload.kindCtlCam.float18CtlCam;
                        menu->fields.f[5] = child->payload.kindCtlCam.float1cCtlCam;
                        menu->editWindow = FUN_00386310(menu);
                        FUN_0036f5f0(0x1a, 0, 0, menu);
                    }
                } else if (child->payload.kindCtlCam.byte02 == 1) {
                    menu->editWindow = FUN_00386430(menu, child->payload.kindCtlCam.uhalf04CtlCam, child->payload.kindCtlCam.half06CtlCam);
                    FUN_0036f5f0(0x1a, 0, 0, menu);
                }
                break;
            case 7:
                menu->value16c = child->payload.kindCamera.half02Camera;
                menu->lowerBound = 0;
                menu->upperBound = 0x7f;
                FUN_0036f5f0(7, 0xf, 0xa, menu);
                break;
            case 10:
                menu->unk_108 = 0;
                menu->unk_110 = 0;
                menu->unk_660 = 8;
                FUN_0036f5f0(0xa, 0xd, 7, menu);
                break;
            case 28:
                switch (node->kind) {
                case 40:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindRanJump.byte00;
                    menu->fields.i[1] = child->payload.kindRanJump.byte01;
                    menu->fields.i[2] = child->payload.kindRanJump.byte02RanJump;
                    menu->fields.i[3] = child->payload.kindRanJump.byte03RanJump;
                    menu->fields.i[4] = child->payload.kindRanJump.half08;
                    menu->fields.i[5] = child->payload.kindRanJump.half0a;
                    menu->fields.i[6] = child->payload.kindRanJump.half0c;
                    menu->fields.i[7] = child->payload.kindRanJump.half0e;
                    FUN_0036f5f0(0x20, 0xd, 0x12, menu);
                    break;
                case 39:
                    menu->value16c = child->payload.kindKeyfree.half04;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x7f;
                    FUN_0036f5f0(7, 0xf, 0xa, menu);
                    break;
                case 33:
                    if (child->payload.kindCtlCam.byte02 == 0) {
                        menu->selectedField = 0;
                        curveKind = child->payload.kindCtlCam.byte20CtlCam;
                        menu->fields.i[0] = curveKind;
                        menu->functionCurvePreview = *FUN_003b55b0(curveKind);
                        FUN_0036f5f0(0x28, 0xa, 0x17, menu);
                    }
                    break;
                case 49:
                    switch (child->payload.kindFieldeff.mode) {
                    case 0:
                        menu->cursor118 = child->payload.kindFieldeff.byte04;
                        menu->itemCount = 2;
                        menu->title = "ON/OFF MODE ";
                        menu->itemNames = sOnOffNames;
                        FUN_0036f5f0(2, 0x12, 0xa, menu);
                        break;
                    }
                    break;
                case 50:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindSpuSe.byte00;
                    menu->fields.i[1] = child->payload.kindSpuSe.byte01;
                    menu->fields.i[2] = child->payload.kindSpuSe.byte02;
                    menu->fields.i[3] = child->payload.kindSpuSe.byte03;
                    FUN_0036f5f0(0x2f, 0xe, 0x11, menu);
                    break;
                case 47:
                    switch (child->payload.kindFieldobj.mode) {
                    case 0:
                        menu->cursor118 = child->payload.kindFieldobj.byte04Fieldobj;
                        menu->itemCount = 2;
                        menu->title = "ON/OFF MODE ";
                        menu->itemNames = sOnOffNames;
                        FUN_0036f5f0(2, 0x12, 0xa, menu);
                        break;
                    case 1:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindFieldobj.byte04Fieldobj;
                        menu->fields.i[1] = child->payload.kindFieldobj.byte05Fieldobj;
                        menu->fields.i[2] = child->payload.kindFieldobj.half06Fieldobj;
                        menu->fields.i[3] = child->payload.kindFieldobj.half08Fieldobj;
                        menu->fields.i[4] = child->payload.kindFieldobj.half0aFieldobj;
                        FUN_0036f5f0(0x2a, 0xe, 0x10, menu);
                        break;
                    }
                    break;
                case 28:
                    switch (child->payload.kindPadact.mode) {
                    case 0:
                        menu->editWindow = FUN_00386680(menu, child->payload.kindPadact.half04Padact, child->payload.kindPadact.half06Padact, child->payload.kindPadact.half08Padact, child->payload.kindPadact.half0aPadact);
                        FUN_0036f5f0(0x1a, 0, 0, menu);
                        break;
                    case 1:
                        break;
                    }
                    break;
                case 41:
                    switch (child->payload.kindCEvent.mode) {
                    case 0:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        FUN_0036f5f0(0x21, 0xd, 0x11, menu);
                        break;
                    case 5:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        FUN_0036f5f0(0x21, 0xd, 0x11, menu);
                        break;
                    case 3:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        FUN_0036f5f0(0x21, 0xd, 0x11, menu);
                        break;
                    case 4:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        FUN_0036f5f0(0x21, 0xd, 0x11, menu);
                        break;
                    case 2:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.byte04CEvent;
                        menu->fields.i[1] = child->payload.kindCEvent.byte05CEvent;
                        menu->fields.i[2] = child->payload.kindCEvent.byte08CEvent;
                        menu->fields.i[3] = child->payload.kindCEvent.byte09CEvent;
                        menu->fields.i[4] = child->payload.kindCEvent.byte0aCEvent;
                        menu->fields.i[5] = child->payload.kindCEvent.byte0bCEvent;
                        menu->fields.i[6] = child->payload.kindCEvent.half0cCEvent;
                        FUN_0036f5f0(0x25, 0xd, 0x15, menu);
                        break;
                    case 6:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        FUN_0036f5f0(0x29, 0xd, 0x11, menu);
                        break;
                    case 7:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        menu->fields.i[1] = child->payload.kindCEvent.half06CEvent;
                        menu->fields.i[2] = child->payload.kindCEvent.half08CEvent;
                        menu->fields.i[3] = child->payload.kindCEvent.half0aCEvent;
                        menu->fields.i[4] = child->payload.kindCEvent.half0cCEvent;
                        menu->fields.i[5] = child->payload.kindCEvent.half0eCEvent;
                        menu->fields.i[6] = child->payload.kindCEvent.half10CEvent;
                        menu->fields.i[7] = child->payload.kindCEvent.byte14CEvent;
                        FUN_0036f5f0(0x2b, 0xd, 0x11, menu);
                        break;
                    case 9:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.byte04CEvent;
                        menu->fields.i[1] = child->payload.kindCEvent.half06CEvent;
                        menu->fields.i[2] = child->payload.kindCEvent.byte08CEvent;
                        FUN_0036f5f0(0x2d, 0xd, 0x11, menu);
                        break;
                    }
                    break;
                case 42:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindCondJump.half00;
                    menu->fields.i[1] = child->payload.kindCondJump.half02;
                    menu->fields.i[2] = child->payload.kindCondJump.half04;
                    menu->fields.i[3] = child->payload.kindCondJump.half06;
                    menu->fields.i[4] = child->payload.kindCondJump.half08;
                    menu->fields.i[5] = child->payload.kindCondJump.half0a;
                    FUN_0036f5f0(0x22, 0xd, 0x15, menu);
                    break;
                case 44:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindComulvjump.half00;
                    menu->fields.i[1] = child->payload.kindComulvjump.half02;
                    FUN_0036f5f0(0x24, 0xd, 0x15, menu);
                    break;
                case 45:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindCntJump.byte00;
                    menu->fields.i[1] = child->payload.kindCntJump.ubyte04;
                    menu->fields.i[2] = child->payload.kindCntJump.ubyte05;
                    menu->fields.i[3] = child->payload.kindCntJump.ubyte06;
                    menu->fields.i[4] = child->payload.kindCntJump.half08;
                    menu->fields.i[5] = child->payload.kindCntJump.half0a;
                    menu->fields.i[6] = child->payload.kindCntJump.half0c;
                    menu->fields.i[7] = child->payload.kindCntJump.half0e;
                    FUN_0036f5f0(0x26, 0xf, 0x10, menu);
                    break;
                case 46:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindHolyJump.half00;
                    menu->fields.i[1] = child->payload.kindHolyJump.half02;
                    FUN_0036f5f0(0x27, 0xc, 0x12, menu);
                    break;
                }
                break;
            case 29:
                switch (node->kind) {
                case 47:
                    menu->unk_108 = 0;
                    menu->unk_110 = 0;
                    menu->colorHandle = NULL;
                    menu->unk_660 = 0xa;
                    FUN_0036f5f0(0xa, 0xd, 7, menu);
                    break;
                case 49:
                    menu->unk_108 = 0;
                    menu->unk_110 = 0;
                    menu->packedHandle = NULL;
                    menu->unk_660 = 0xb;
                    FUN_0036f5f0(0xa, 0xd, 7, menu);
                    break;
                }
                break;
            case 13:
                switch (node->kind) {
                case 20:
                case 21:
                    menu->word114 = 0;
                    FUN_0036f5f0(0xc, 0xa, 7, menu);
                    break;
                case 10:
                    block = (EvtBlock30*)child->ownedBlock48;
                    menu->lightBurst = FUN_0038ab00(menu->node->byte22, menu->node->targetResourceId);
                    menu->fields.f[0] = block->data[8];
                    menu->fields.f[1] = block->data[9];
                    menu->fields.f[2] = block->data[10];
                    menu->fields.f[3] = block->data[0];
                    menu->fields.f[4] = block->data[1];
                    menu->fields.f[5] = block->data[2];
                    menu->fields.f[6] = block->data[5];
                    menu->fields.f[7] = block->data[4];
                    menu->fields.f[8] = block->data[6];
                    menu->value16c = 4;
                    menu->editWindow = FUN_00385cd0(menu);
                    FUN_0036f5f0(0x1a, 0, 0, menu);
                    break;
                case 36:
                    if (child->payload.kindKoma.byte00 == 0) {
                        menu->fields.i[0] = child->payload.kindKoma.half0c;
                        menu->fields.i[1] = child->payload.kindKoma.half0e;
                        menu->fields.i[2] = child->payload.kindKoma.byte10;
                        menu->fields.i[3] = child->payload.kindKoma.half04;
                        menu->fields.i[4] = child->payload.kindKoma.half06;
                        menu->fields.i[5] = child->payload.kindKoma.half08;
                        menu->fields.i[6] = child->payload.kindKoma.half0a;
                        menu->fields.i[7] = child->payload.kindKoma.byte12;
                        FUN_0036f5f0(0x1e, 0xd, 0x14, menu);
                    }
                    break;
                case 11:
                case 13:
                case 14:
                case 15:
                case 23:
                case 27:
                case 16:
                case 17:
                    break;
                case 24:
                    menu->spritePageField = 0;
                    menu->node->editFlag = 1;
                    FUN_0036f5f0(0xb, 0, 0, menu);
                    break;
                case 25:
                    menu->word284 = 0;
                    menu->word288 = 0;
                    menu->word28c = 1;
                    FUN_0036f5f0(0xb, 0, 0, menu);
                    break;

                case 6:
                    break;
                }
                break;
            case 17:
                menu->fields.i[0] = child->payload.kindMessage.byte05;
                menu->value16c = child->payload.kindMessage.half00;
                menu->fields.i[1] = child->payload.kindMessage.byte06;
                menu->messagePageField = 0;
                menu->lowerBound = 0;
                menu->upperBound = evtMessageWindowRecordCount(&menu->messageWindow) - 1;
                FUN_0036f5f0(0xd, 0xf, 0xa, menu);
                break;
            case 18:
                menu->clipboardArea = child->area;
                FUN_0036f5f0(0xe, 0xf, 0xa, menu);
                break;
            case 19:
                switch (child->payload.kindUnit.mode) {
                case 0:
                    menu->cursor118 = child->payload.kindUnit.byte04Unit;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOnOffNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                case 2:
                    resource = MT_Scene_GetRes(node->flags);
                    if (resource != NULL) {
                        menu->value16c = child->payload.kindUnit.word04Unit;
                        menu->editedPage = 0;
                        menu->lowerBound = 0;
                        menu->upperBound = 0x3e8;
                        menu->motionResource = (ResrcModelChar*)resource;
                        menu->fields.i[0] = child->payload.kindUnit.half10Unit;
                        menu->fields.i[1] = child->payload.kindUnit.byte12Unit;
                        menu->fields.i[2] = child->payload.kindUnit.byte13Unit;
                        menu->fields.i[3] = child->payload.kindUnit.byte14Unit;
                        menu->fields.i[4] = child->payload.kindUnit.byte15Unit;
                        menu->fields.i[5] = child->payload.kindUnit.half16Unit;
                        menu->fields.i[6] = child->payload.kindUnit.half18Unit;
                        menu->fields.i[7] = child->payload.kindUnit.half1aUnit;
                        FUN_0036f5f0(0x10, 0xf, 0xa, menu);
                    }
                    break;
                case 1:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindUnit.byte04Unit;
                    menu->fields.i[1] = child->payload.kindUnit.byte05Unit;
                    menu->fields.i[2] = child->payload.kindUnit.half06Unit;
                    menu->fields.i[3] = child->payload.kindUnit.byte14Unit;
                    menu->fields.i[4] = child->payload.kindUnit.byte15Unit;
                    menu->fields.i[5] = child->payload.kindUnit.byte16Unit;
                    FUN_0036f5f0(0x1b, 0xd, 0xd, menu);
                    break;
                case 3:
                    FUN_0038a590(menu, 1);
                    menu->positionPageField = 0;
                    menu->value16c = child->payload.kindUnit.word04Unit;
                    FUN_0036f5f0(0x17, 0xf, 0x19, menu);
                    break;
                case 4:
                    resource = MT_Scene_GetRes(node->flags);
                    if (resource != NULL) {
                        menu->selectedField = 0;
                        FUN_0038a590(menu, 1);
                        menu->editedResource = resource;
                        menu->savedRotation = resource->rotation;
                        menu->lowerBound = 0;
                        menu->upperBound = 0x258;
                        menu->value16c = child->payload.kindUnit.half14Unit;
                        menu->fields.i[0] = child->payload.kindUnit.float04Unit;
                        menu->fields.i[1] = 0;
                        FUN_0036f5f0(0x19, 0xc, 0x19, menu);
                    }
                    break;
                case 10:
                    menu->editWindow = FUN_00386940(menu, child->payload.kindUnit.half04Unit, child->payload.kindUnit.float08Unit);
                    FUN_0036f5f0(0x1a, 0xa, 0x12, menu);
                    break;
                case 5:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindUnit.byte05Unit;
                    menu->fields.i[1] = child->payload.kindUnit.byte04Unit;
                    FUN_0036f5f0(0x1d, 0xc, 0x17, menu);
                    break;
                case 8:
                    menu->editWindow = FUN_00386780(menu, child->payload.kindUnit.half04Unit, child->payload.kindUnit.ubyte08Unit, child->payload.kindUnit.byte09Unit);
                    FUN_0036f5f0(0x1a, 0xa, 0x12, menu);
                    break;
                case 6:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindUnit.byte04Unit;
                    menu->fields.i[1] = child->payload.kindUnit.byte05Unit;
                    FUN_0036f5f0(0x1f, 0xc, 0x17, menu);
                    break;
                case 7:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindUnit.byte04Unit;
                    menu->fields.i[1] = child->payload.kindUnit.byte05Unit;
                    menu->fields.i[2] = child->payload.kindUnit.byte06Unit;
                    menu->fields.i[3] = child->payload.kindUnit.word08Unit;
                    FUN_0036f5f0(0x23, 0xc, 0x12, menu);
                    break;
                case 9:
                    menu->cursor118 = child->payload.kindUnit.byte04Unit;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOnOffNames;
                    FUN_0036f5f0(2, 0x12, 0xa, menu);
                    break;
                }
                break;
            case 20:
                menu->unk_108 = 0;
                menu->unk_110 = 0;
                FUN_0036f5f0(0x15, 0xf, 0xa, menu);
                break;
            }
        }
    } else if (key == 1) {
        FUN_00361350(node, menu->frame, menu);
    }
    return 0;
}


// FUN_0036BE10
s32 FUN_0036be10(s32 mode, s16 arg, EvtEventWork* menu)
{
    FUN_0036f5f0(5, 0xc, 3, menu);
    FUN_005225a8("enter objlist\n");
    return 0;
}


// FUN_0036BE60
s32 FUN_0036be60(s32 mode, s32 key, EvtEventWork* menu)
{
    s32 done;
    EvtChildNode* child;
    EvtNode* node;
    s32 index;
    s32 target;
    s32 frame;
    s16 value;

    done = 0;
    switch (key) {
    case 1:
        switch (menu->cursor104) {
        case 3:
            if (menu->cursor118 == 0) {
                frame = menu->frame;
                menu->startFrame = frame;
                if (menu->limitMax < frame) {
                    menu->limitMax = frame;
                }
                done = 1;
            } else {
                FUN_0036f640(menu);
            }
            break;
        case 4:
            if (menu->cursor118 == 0) {
                frame = menu->frame;
                menu->limitMax = frame;
                if (frame < menu->startFrame) {
                    menu->startFrame = frame;
                }
                done = 1;
            } else {
                FUN_0036f640(menu);
            }
            break;
        case 14:
            if (menu->cursor118 == 0) {
                menu->sceneInfo.options &= ~1;
            } else {
                menu->sceneInfo.options |= 1;
            }
            FUN_0036f640(menu);
            break;
        case 16:
            if (menu->cursor118 == 0) {
                menu->sceneInfo.options &= ~4;
            } else {
                menu->sceneInfo.options |= 4;
            }
            FUN_0036f640(menu);
            break;
        case 15:
            if (menu->cursor118 == 0) {
                menu->sceneInfo.options &= ~2;
            } else {
                menu->sceneInfo.options |= 2;
            }
            FUN_0036f640(menu);
            break;
        case 8:
            if (menu->cursor118 == 0 && MT_Scene_GetResManager() != NULL) {
                FUN_003897f0(menu);
                FUN_00388ff0(menu);
                FUN_003bb340();
                FUN_00397450();
                FUN_0039eb90();
                FUN_0039e7c0();
                FUN_0036efb0();
                menu->flags |= 0x100;
            }
            FUN_0036f640(menu);
            break;
        }
        break;
    case 15:
        if (FUN_0036fa40(menu) == 2) {
            menu->node->byte22 = menu->cursor118;
            FUN_0036f640(menu);
        }
        break;
    case 5:
        node = menu->node;
        if (node == NULL) {
            child = NULL;
        } else {
            child = node->childHead;
            index = 0;
            target = menu->cursor + menu->scroll;
            while (index < target && child != NULL) {
                child = child->next;
                index++;
            }
        }
        if (child == NULL) {
            K_Assert("mt_evtMain.c", 0x2804);
        }
        switch (menu->fieldKind) {
        case -1:
            if (menu->cursor118 == 0) {
                FUN_00361980(menu);
            } else if (menu->cursor118 == 2) {
                if (menu->node == NULL) {
                    K_Assert("mt_evtMain.c", 0x44c);
                }
                while (FUN_00361830(menu) != NULL) {
                    FUN_00361980(menu);
                }
            }
            break;
        case 5:
            switch (menu->node->kind) {
            case 8:
                child->payload.kindBlur.half04 = menu->cursor118;
                break;
            case 10:
                child->unk_04 = menu->cursor118;
                break;
            case 11:
            case 13:
            case 14:
            case 16:
            case 17:
            case 15:
            case 23:
            case 27:
                child->payload.kindSfog.half00 = menu->cursor118;
                break;
            case 24:
                child->payload.kindTmx.byte00Tmx = menu->cursor118;
                break;
            case 25:
                child->payload.kindRain.half04 = menu->cursor118;
                break;
            }
            break;
        case 11:
            switch (menu->node->kind) {
            case 9:
                child->payload.kindLight.half02 = menu->cursor118;
                break;
            case 22:
                child->payload.kindFbokasi.half00 = menu->cursor118;
                break;
            case 25:
                child->payload.kindRain.half00 = menu->cursor118;
                break;
            }
            break;
        case 16:
            switch (menu->node->kind) {
            case 20:
            case 21:
                child->payload.kindMg1.byte01Mg1 = menu->cursor118;
                break;
            case 3:
            case 26:
                child->payload.kindD3p.byte04D3p = menu->cursor118;
                break;
            }
            break;
        case 23:
            switch (child->payload.kindBUp.mode) {
            case 2:
            case 3:
                child->payload.kindBUp.byte04BUp = menu->cursor118;
                break;
            }
            break;
        case 19:
            switch (child->payload.kindUnit.mode) {
            case 0:
                child->payload.kindUnit.byte04Unit = menu->cursor118;
                break;
            case 9:
                child->payload.kindUnit.byte04Unit = menu->cursor118;
                break;
            }
            break;
        case 28:
            switch (menu->node->kind) {
            case 47:
                if (child->payload.kindFieldobj.mode == 0) {
                    child->payload.kindFieldobj.byte04Fieldobj = menu->cursor118;
                } else if (child->payload.kindFieldobj.mode == 1) {
                    child->payload.kindFieldobj.byte04Fieldobj = menu->cursor118;
                }
                break;
            case 49:
                child->payload.kindFieldeff.byte04 = menu->cursor118;
                break;
            }
            break;
        case 12:
            switch (menu->node->kind) {
            case 12:
                child->payload.kindFf.half00 = menu->cursor118;
                menu->wordE4 = 0;
                break;
            case 6:
                child->payload.kindFade.half00 = menu->cursor118;
                if (child->payload.kindFade.half00 == 0) {
                    child->payload.kindFade.half02 = -1;
                } else {
                    child->payload.kindFade.half02 = 0;
                }
                break;
            case 5:
                value = (s16)menu->cursor118;
                child->payload.kindAdxSe.byte02 = value;
                switch (child->payload.kindAdxSe.byte02) {
                case 0:
                case 2:
                    child->payload.kindAdxSe.half00 = 0;
                    break;
                case 1:
                case 3:
                    child->payload.kindAdxSe.half00 = 10;
                    break;
                default:
                    K_Assert("mt_evtMain.c", 0x2881);
                    break;
                }
                break;
            case 19:
                child->payload.kindAdxBgm.half00 = menu->cursor118;
                break;
            case 28:
                if (child->payload.kindPadact.mode != menu->cursor118) {
                    child->payload.kindPadact.word04Padact = 0;
                    child->payload.kindPadact.word08Padact = 0;
                }
                child->payload.kindPadact.mode = menu->cursor118;
                break;
            case 49:
                child->payload.kindFieldeff.mode = menu->cursor118;
                break;
            case 34:
                child->payload.kindWait.byte00 = menu->cursor118;
                break;
            case 10:
                child->payload.kindSlight.half0c = menu->cursor118;
                break;
            case 30:
                child->payload.kindTimei.half02 = menu->cursor118;
                break;
            case 31:
                child->payload.kindRendertex.half00 = menu->cursor118;
                break;
            case 32:
                child->payload.kindBista.half00 = menu->cursor118;
                break;
            case 4:
                child->payload.kindMessage.byte04 = menu->cursor118;
                break;
            case 39:
                child->payload.kindKeyfree.byte00 = menu->cursor118;
                break;
            case 41:
                child->payload.kindCEvent.mode = menu->cursor118;
                child->payload.kindCEvent.word04CEvent = 0;
                child->payload.kindCEvent.word08CEvent = 0;
                child->payload.kindCEvent.word0cCEvent = 0;
                child->payload.kindCEvent.word10CEvent = 0;
                child->payload.kindCEvent.word14CEvent = 0;
                break;
            case 43:
                child->payload.kindCondOn.byte00 = menu->cursor118;
                break;
            case 47:
                if (child->payload.kindFieldobj.mode != menu->cursor118) {
                    child->payload.kindFieldobj.word04Fieldobj = 0;
                    child->payload.kindFieldobj.word08Fieldobj = 0;
                    if (menu->cursor118 == 1) {
                        child->payload.kindFieldobj.byte05Fieldobj = 1;
                        child->payload.kindFieldobj.half0aFieldobj = 100;
                    }
                }
                child->payload.kindFieldobj.mode = menu->cursor118;
                break;
            case 1:
            case 48:
                if (child->payload.kindUnit.mode != menu->cursor118) {
                    child->payload.kindUnit.word04Unit = 0;
                    child->payload.kindUnit.word08Unit = 0;
                    child->payload.kindUnit.word0cUnit = 0;
                    child->payload.kindUnit.word10Unit = 0;
                    child->payload.kindUnit.word14Unit = 0;
                    child->payload.kindUnit.word18Unit = 0;
                    child->payload.kindUnit.word1cUnit = 0;
                    switch (menu->cursor118) {
                    case 0:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        break;
                    case 2:
                        child->payload.kindUnit.byte04Unit = 0;
                        child->payload.kindUnit.byte05Unit = 0;
                        child->payload.kindUnit.byte06Unit = 0;
                        child->payload.kindUnit.byte07Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        child->payload.kindUnit.word10Unit = 0;
                        child->payload.kindUnit.half18Unit = 100;
                        child->payload.kindUnit.half1aUnit = 100;
                        break;
                    case 1:
                        child->payload.kindUnit.byte04Unit = 0;
                        child->payload.kindUnit.byte05Unit = 0;
                        child->payload.kindUnit.half06Unit = 5;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        child->payload.kindUnit.word10Unit = 0;
                        child->payload.kindUnit.word14Unit = 0;
                        child->payload.kindUnit.word18Unit = 0;
                        child->payload.kindUnit.word1cUnit = 0;
                        child->payload.kindUnit.byte24 = 0;
                        child->payload.kindUnit.byte25 = 0;
                        child->payload.kindUnit.byte26 = 13;
                        child->payload.kindUnit.byte27 = 6;
                        break;
                    case 3:
                        child->payload.kindUnit.byte04Unit = 1;
                        child->payload.kindUnit.byte05Unit = 5;
                        child->payload.kindUnit.half06Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        break;
                    case 4:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        child->payload.kindUnit.word10Unit = 0;
                        child->payload.kindUnit.half14Unit = 20;
                        child->payload.kindUnit.byte18Unit = 0;
                        child->payload.kindUnit.byte19Unit = 0;
                        child->payload.kindUnit.byte1aUnit = 13;
                        child->payload.kindUnit.byte1bUnit = 6;
                        break;
                    case 5:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        child->payload.kindUnit.word10Unit = 0;
                        break;
                    case 8:
                        child->payload.kindUnit.half04Unit = 0;
                        child->payload.kindUnit.byte08Unit = -1;
                        child->payload.kindUnit.byte08Unit = 0;
                        break;
                    case 6:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        child->payload.kindUnit.word10Unit = 0;
                        child->payload.kindUnit.word14Unit = 0;
                        break;
                    case 7:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        break;
                    case 10:
                        child->payload.kindUnit.half04Unit = 0;
                        child->payload.kindUnit.float08Unit = 1.0f;
                        break;
                    default:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        break;
                    }
                }
                child->payload.kindUnit.mode = menu->cursor118;
                break;
            case 33:
                if (child->payload.kindCtlCam.byte02 != menu->cursor118) {
                    child->payload.kindCtlCam.half00 = 30;
                    child->payload.kindCtlCam.word1cCtlCam = 0;
                    child->payload.kindCtlCam.word20CtlCam = 0;
                    switch (menu->cursor118) {
                    case 0:
                        child->payload.kindCtlCam.word04CtlCam = 0;
                        child->payload.kindCtlCam.word08CtlCam = 0;
                        child->payload.kindCtlCam.float0c = 640.0f;
                        child->payload.kindCtlCam.float10 = -780.0f;
                        child->payload.kindCtlCam.float14 = 32.0f;
                        child->payload.kindCtlCam.word18CtlCam = 0;
                        break;
                    case 1:
                        child->payload.kindCtlCam.word04CtlCam = 0;
                        child->payload.kindCtlCam.half06CtlCam = 900;
                        child->payload.kindCtlCam.word08CtlCam = 0;
                        child->payload.kindCtlCam.float0c = 0;
                        child->payload.kindCtlCam.float10 = 0;
                        child->payload.kindCtlCam.float14 = 0;
                        child->payload.kindCtlCam.word18CtlCam = 0;
                        break;
                    }
                    child->payload.kindCtlCam.byte02 = menu->cursor118;
                }
                break;
            case 35:
                child->payload.kindBUp.mode = menu->cursor118;
                if (child->payload.kindBUp.mode != menu->cursor118) {
                    child->payload.kindBUp.word04BUp = 0;
                    child->payload.kindBUp.word08BUp = 0;
                }
                break;
            case 36:
                child->payload.kindKoma.byte00 = menu->cursor118;
                break;
            case 37:
                if (child->payload.kindP3eff.mode != menu->cursor118) {
                    child->payload.kindP3eff.byte01P3eff = 0;
                    child->payload.kindP3eff.byte02P3eff = 0;
                    child->payload.kindP3eff.byte03P3eff = 0;
                    child->payload.kindP3eff.word04P3eff = 0;
                    child->payload.kindP3eff.word08P3eff = 0;
                    child->payload.kindP3eff.word0cP3eff = 0;
                    child->payload.kindP3eff.word10P3eff = 0;
                    child->payload.kindP3eff.word14P3eff = 0;
                    child->payload.kindP3eff.word18P3eff = 0;
                    switch (menu->cursor118) {
                    case 0:
                        child->payload.kindP3eff.byte01P3eff = 0;
                        child->payload.kindP3eff.byte02P3eff = 0;
                        child->payload.kindP3eff.word04P3eff = 0;
                        child->payload.kindP3eff.word08P3eff = 0;
                        child->payload.kindP3eff.word0cP3eff = 0;
                        child->payload.kindP3eff.word10P3eff = 0;
                        child->payload.kindP3eff.word14P3eff = 0;
                        child->payload.kindP3eff.word18P3eff = 0;
                        break;
                    case 1:
                        child->payload.kindP3eff.byte01P3eff = 0;
                        child->payload.kindP3eff.half02P3eff = 30;
                        child->payload.kindP3eff.word04P3eff = 0;
                        child->payload.kindP3eff.word08P3eff = 0;
                        child->payload.kindP3eff.word0cP3eff = 0;
                        child->payload.kindP3eff.word10P3eff = 0;
                        child->payload.kindP3eff.word14P3eff = 0;
                        child->payload.kindP3eff.word18P3eff = 0;
                        break;
                    case 2:
                        child->payload.kindP3eff.byte01P3eff = 0;
                        break;
                    case 3:
                        child->payload.kindP3eff.ubyte02P3eff = 255;
                        child->payload.kindP3eff.half04P3eff = 0;
                        break;
                    }
                    child->payload.kindP3eff.mode = menu->cursor118;
                }
                break;
            case 24:
                child->payload.kindTmx.byte14 = menu->cursor118;
                break;
            case 3:
            case 26:
            case 20:
            case 21:
                child->payload.kindD3p.byte08D3p = menu->cursor118;
                break;
            case 29:
                child->payload.kindMovie.byte04 = menu->cursor118;
                break;
            }
            break;
        default:
            K_Assert("mt_evtMain.c", 0x29c5);
            break;
        }
        FUN_0036f640(menu);
        break;
    }
    return done != 0 ? -1 : 0;
}


// FUN_0036CC30
s32 FUN_0036cc30(s32 mode, s16 arg, EvtEventWork* menu)
{
  u32 window;
  u32 valid;
  u32 flag;
  u32 menuFlag;
  int count;

  switch(menu->cursor104) {
  case 0:
  case 1:
  case 2:
    menu->word128 = 0;
    menu->word12c = 0;
    FUN_0036f5f0(9,0x13,5,menu);
    break;
  case 5:
    menu->value16c = menu->limit + -1;
    menu->lowerBound = menu->limitMax;
    menu->upperBound = 10000;
    FUN_0036f5f0(7,0xf,10,menu);
    break;
  case 3:
  case 4:
    menu->cursor118 = 0;
    menu->itemCount = 2;
    menu->title = "FRAME SET.OK? ";
    menu->itemNames = sYesNoNames;
    FUN_0036f5f0(2,0x13,5,menu);
    break;
  case 6:
    menu->value16c = 0;
    menu->lowerBound = 0xffffec78;
    menu->upperBound = 5000;
    FUN_0036f5f0(7,0xf,10,menu);
    break;
  case 7:
    menu->value16c = 2;
    menu->fields.i[0] = menu->sceneInfo.fieldMajor;
    menu->fields.i[1] = menu->sceneInfo.fieldMinor;
    menu->fields.i[2] = (u32)menu->sceneInfo.fieldArg2;
    menu->fields.i[3] = (int)menu->sceneInfo.fieldArg3;
    window = FUN_00385e20(menu);
    menu->editWindow = window;
    FUN_0036f5f0(0x1a,0xf,10,menu);
    break;
  case 8:
    menu->cursor118 = 0;
    menu->itemCount = 2;
    menu->title = "FIELD EDIT GO? ";
    menu->itemNames = sYesNoNames;
    FUN_0036f5f0(2,0x13,5,menu);
    break;
  case 9:
    menu->value16c = 3;
    window = FUN_00385f00(menu);
    menu->editWindow = window;
    FUN_0036f5f0(0x1a,0xf,10,menu);
    break;
  case 10:
    window = FUN_003865f0(menu);
    menu->editWindow = window;
    FUN_0036f5f0(0x1a,0xf,10,menu);
    break;
  case 0xb:
    valid = FUN_00397520(menu,&count);
    if (valid == 1) {
      menu->lowerBound = 0;
      window = evtCutinGetSequenceIndex(menu);
      menu->value16c = window;
      menu->upperBound = count + -1;
      FUN_0036f5f0(7,0xf,10,menu);
    }
    break;
  case 0xc:
    FUN_0036f5f0(0x2c,0xc,0x12,menu);
    break;
  case 0xd:
    flag = 0;
    if (menu->sceneInfo.half4a != 0) {
      flag = 1;
    }
    window = FUN_00386a00(menu,flag);
    menu->editWindow = window;
    FUN_0036f5f0(0x1a,0xf,10,menu);
    break;
  case 0xe:
    menuFlag = 0;
    if ((menu->sceneInfo.options & 1) != 0) {
      menuFlag = 1;
    }
    menu->cursor118 = menuFlag;
    menu->itemCount = 2;
    menu->title = "VOICE FILE LOAD?";
    menu->itemNames = sNoYesNames;
    FUN_0036f5f0(2,0x13,5,menu);
    break;
  case 0x10:
    menuFlag = 0;
    if ((menu->sceneInfo.options & 4) != 0) {
      menuFlag = 1;
    }
    menu->cursor118 = menuFlag;
    menu->itemCount = 2;
    menu->title = "BATTLE BLUR USE?";
    menu->itemNames = sNoYesNames;
    FUN_0036f5f0(2,0x13,5,menu);
    break;
  case 0xf:
    menuFlag = 0;
    if ((menu->sceneInfo.options & 2) != 0) {
      menuFlag = 1;
    }
    menu->cursor118 = menuFlag;
    menu->itemCount = 2;
    menu->title = "MESSAGE TYPE";
    menu->itemNames = sNormalGameoverNames;
    FUN_0036f5f0(2,0x13,5,menu);
    break;
  default:
    K_Assert("mt_evtMain.c", 0x2aae);
  }
  return 0;
}


// FUN_0036D030
void FUN_0036d030(EvtEventWork* work)
{
    u32 flags;
    s32 active;

    if (work == NULL) {
        return;
    }

    if ((work->flags & 0x20) != 0 && evtMessageWindowIsDone(&work->messageWindow) == 1) {
        work->flags &= ~0x20u;
    }

    if ((work->flags & 0x8000) != 0 && (work->sceneInfo.options & 8) != 0) {
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->flags &= ~0x8000u;
        }
        FUN_003c7b90();
    }

    if ((work->flags & 0x200) != 0 && FUN_00396ed0(0) != 1) {
        work->flags &= ~0x200u;
    }
    if ((work->flags & 0x400) != 0 && FUN_00396ed0(1) != 1) {
        work->flags &= ~0x400u;
    }
    if ((work->flags & 0x800) != 0 && FUN_00396ed0(2) != 1) {
        work->flags &= ~0x800u;
    }
    if ((work->flags & 0x1000) != 0 && FUN_003cf630() == 0) {
        work->flags &= ~0x1000u;
    }
    if ((work->flags & 0x2000) != 0 && H_Fade_IsFadeOutDone() == 1) {
        work->flags &= ~0x2000u;
    }
    if ((work->flags & 0x4000) != 0 && FUN_00195460(work->closeTask) == 0) {
        work->flags &= ~0x4000u;
        work->closeTask = 0;
    }

    flags = work->flags;
    if ((flags & 1) != 0 || (flags & 0x20) != 0 || (flags & 0x200) != 0 ||
        (flags & 0x400) != 0 || (flags & 0x800) != 0 || (flags & 0x1000) != 0 ||
        (flags & 0x20000) != 0 || (flags & 0x2000) != 0 || (flags & 0x4000) != 0 ||
        (flags & 0x8000) != 0) {
        active = 1;
    } else {
        active = 0;
    }

    if (work->mode77c != active) {
        work->mode77c = active;
        if (active == 1) {
            FUN_00362120(0, work->frame, work);
        } else {
            FUN_00362120(1, work->frame, work);
        }
        FUN_005225a8("stop manager exec\n");
    }
}

// FUN_0036D320
u32 FUN_0036d320(EvtEventWork* work)
{
    s32 state;
    u32 result;

    state = work->state;
    if (state == 0x1a) {
        state = work->value16c;
        switch (state) {
        case 4:
        case 0:
        case 1:
        case 6:
        case 8:
        case 9:
        case 10:
        case 0xc:
        case 0xd:
            return false;
        default:
            return true;
        }
    }
    else if (state == 0x17) {
        result = false;
    }
    else if (state == 0x19) {
        result = false;
    }
    else if (state == 0x18) {
        result = false;
    }
    else if (state == 0x13) {
        result = false;
    }
    else if (state == 0x1c) {
        result = false;
    }
    else if (state == 10) {
        result = false;
    }
    else if (state == 0x28) {
        result = false;
    }
    else {
        result = state != 0x2e;
    }
    return result;
}


// FUN_0036D470
u32 FUN_0036d470(EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    s32 kind;
    u32 result;

    result = 0;
    if (work == NULL) {
        return result;
    }
    node = work->node;
    if (node == NULL) {
        return result;
    }
    kind = node->kind;
    if (work->state == 5) {
        if ((kind == 3) || (kind == 0x1a) || (kind == 0x11)) {
            return result;
        }
        if (kind == 0x21) {
            result = 0xfffffffa;
        }
    }
    return result;
}


// FUN_0036D500
void* FUN_0036d500(KwlnTask* task)
{
    EvtEventWork* work;
    u32 windowTask;
    u32 major;
    u32 minor;
    s32 wait;

    work = dds3GetProcessWorkData(task);
    windowTask = FUN_00195460(work->slots.windowTask);
    if (windowTask == 0) {
        wait = gEvtWindowIdleFrames;
        if (wait >= 5) {
            major = FUN_00386e10(work);
            minor = FUN_00386e30(work);
            FUN_00393e30(work, major, minor, 0, 0, FUN_0036e690);
            work->flags = work->flags & 0xfffffeff;
            FUN_0038a0c0(work, FUN_0038a0b0(work));
            gEvtWindowIdleFrames = 0;
            return (void*)FUN_0036e690;
        }
        gEvtWindowIdleFrames = wait + 1;
    }
    else {
        gEvtWindowIdleFrames = 0;
    }
    return NULL;
}


/* W415: moving FUN_0036f5f0 before the conditional FUN_0035adb0 restored
   the retail adjacent call order and reduced nd 633 -> 630 (object 1024/1056). */
/* measured: opt_loop_invariants on makes the stack-entry address base-first (`addu $a0, $s1, $v1`); without it the function is 1 edit off. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0036D5F0
void* FUN_0036d5f0(KwlnTask* task)
{
    s32 forced;
    s32 result;
    s32 i;
    s16 prev;
    EvtEventWork* menu;
    EvtMenuStackEntry* entry;
    s32 column;
    s32 row;
    s32 handlerResult;
    KwlnTask* window;
    s32 (*handler)(s32 result, s16 prev, EvtEventWork* menu);

    forced = 0;
    result = 0;
    menu = dds3GetProcessWorkData(task);
    FUN_00385b20(menu);
    FUN_00362ff0(menu);
    FUN_00395910(menu);
    if (menu->flags & 0x100) {
        menu->slots.windowTask = K_VPad_CreateFieldEditorTask(menu->slots.parentWindow);
        return (void*)FUN_0036d500;
    }
    menu->nodeNameRow = 3;
    i = 1;
    prev = 0;
    while (menu->stackDepth >= i) {
        menu->nodeNameColumn = FUN_0036d470(menu);
        column = menu->stack[i].cursor + menu->nodeNameColumn;
        row = menu->stack[i].page + menu->nodeNameRow;
        entry = &menu->stack[i];
        if (entry->menuId >= 0x30) {
            K_Assert("mt_evtMain.c", 0x2c2d);
        }
        if (FUN_0036d320(menu) == 0) {
            if (menu->state == entry->menuId) {
                result = FUN_00385860(entry->menuId, i, column, row, menu);
            }
        } else {
            result = FUN_00385860(entry->menuId, i, column, row, menu);
        }
        if (menu->state == entry->menuId && entry->menuId != 0xf) {
            switch (entry->menuId) {
            case 4:
                FUN_00385860(5, i, menu->nodeNameColumn + 0xc, menu->nodeNameRow + 3, menu);
                FUN_00385860(0xf, i, menu->nodeNameColumn + 0xc, menu->nodeNameRow + 0x1c, menu);
                break;
            case 5:
                FUN_00385860(0xf, i, menu->nodeNameColumn + 0xc, menu->nodeNameRow + 0x1c, menu);
                break;
            }
        }
        switch (result) {
        case 2:
            break;
        default:
            if (result == -1) {
                FUN_0036f640(menu);
            } else {
                handler = gEvtMenuPageHandlers[entry->menuId];
                if (handler != NULL) {
                    handlerResult = handler(result, prev, menu);
                    if (handlerResult != 0) {
                        switch (handlerResult) {
                        case -1:
                            forced = 1;
                            break;
                        case 1:
                            return NULL;
                        }
                    }
                }
            }
            break;
        case 0:
            prev = entry->menuId;
            i++;
            continue;
        }
        break;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & 0x10) {
        switch (menu->editMode) {
        case 0:
            window = (KwlnTask*)menu->editWindow;
            if (window != NULL) {
                dds3KillProcess(window, 1);
                menu->editWindow = 0;
            }
            menu->state = 0;
            menu->stackDepth = 0;
            menu->editMode = menu->editMode + 1;
            menu->previousNode = NULL;
            FUN_0036f5f0(4, 1, 3, menu);
            break;
        case 1:
            if (menu->stackDepth == 1) {
                window = (KwlnTask*)menu->editWindow;
                if (window != NULL) {
                    dds3KillProcess(window, 1);
                    menu->editWindow = 0;
                }
                menu->editMode = 0;
                forced = 1;
            }
            break;
        }
    }
    if (menu->state == 0) {
        forced = 1;
    }
    if (forced != 0) {
        menu->state = 0;
        menu->stackDepth = 0;
        menu->editMode = 0;
        FUN_0038a730(menu);
        menu->prevFrame = -1;
        printf("restore objcamera\n");
        return (void*)FUN_0036e690;
    }
    return NULL;
}
#pragma pop


// FUN_0036DA10
u32 FUN_0036da10(EvtEventWork* work)
{
    const EvtSceneInfo* info = work->customData->times;
    s32 major;
    s32 minor;
    s16 setup;
    s16 alternateMinor;

    major = info->fieldMajor;
    minor = info->fieldMinor;
    setup = info->fieldArg2;
    alternateMinor = info->fieldArg3;

    if (major == 0 && minor == 0) {
        return 0;
    }
    if ((work->flags & 8) != 0) {
        return 1;
    }
    if (FUN_003b5620(major, minor) == 0) {
        return 0;
    }
    MT_Scene_Load(major, minor);
    FUN_003b58c0(setup);
    if (alternateMinor != 0) {
        FUN_003b5980(alternateMinor);
    }
    FUN_005225a8("load field majorno=%d minorno=%d\n", major, minor);
    return 1;
}


/* measured: opt_loop_invariants on makes the file-table entry address base-first (`addu $a0, $v1, $v0`); without it the function is 3 edits off. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0036DB20
void* FUN_0036db20(KwlnTask* task)
{
    EvtEventWork* work;
    EvtEntryRecord* record;
    EvtLoadControl* load;
    EvtSceneSource* source;
    Resrc* res;
    s32 index;
    s32 count;
    s32 cue;

    work = task->workData;
    load = &work->slots.load;
    switch (work->slots.load.state) {
    case 0:
        FUN_0036f000(work);
        FUN_00361070(work);
        work->flags |= 1;
        work->slots.load.state = 1;
        work->value8d0 = K_View_GetFov(kwlnGetMainCamera());
    case 1:
        if (work->slots.eventTask == NULL) {
            work->slots.eventTask = FUN_00397f80(FUN_00386e10(work), FUN_00386e30(work), evtCutinGetSequenceIndex(work), work->slots.load.arg);
        }
        printf("evt majorno=%d minorno=%d\n", FUN_00386e10(work), FUN_00386e30(work));
        work->slots.load.state = 2;
    case 2:
        if (!func_00398060(work->slots.eventTask)) {
            break;
        }
        work->slots.load.state = 3;
    case 3:
        record = FUN_003980e0(work->slots.eventTask);
        source = FUN_00394270();
        FUN_003942f0(&work->messageWindow, source, record->word34, record->word38, record->word3c);
        if (source == NULL) {
            work->customData = NULL;
            K_Assert("mt_evtMain.c", 0x2d61);
            return NULL;
        }
        source->word08 = record->word28;
        source->word70 = record->word2c;
        source->word7c = record->word30;
        source->word114 = record->word1c;
        source->word118 = record->word20;
        source->word11c = record->word24;
        source->majorNo = record->majorNo;
        source->minorNo = record->minorNo;
        work->customData = source;
        load->state = 4;
        printf("[evtEventViewerProcessSceneRead] data create!\n");
    case 4:
        if (FUN_0036da10(work) == 0) {
            work->slots.load.state = 6;
        } else {
            work->slots.load.state = 5;
            printf("[evtEventViewerProcessSceneRead] scene read\n");
        }
        break;
    case 5:
        if (MT_Scene_TryLoadFinish() != 0) {
            if ((work->flags & 8) == 0 && work->customData->times->unk_44 != 0) {
                work->slots.load.modelFileCount = 1;
            } else {
                work->slots.load.modelFileCount = 0;
            }
            work->slots.load.state = 6;
        }
        break;
    case 6:
        if (work->slots.load.modelFileCount <= 0) {
            work->slots.load.state = 8;
        } else {
            pGpffffb8f8 = mdlCreateAndResolvePath(0, 2, 0);
            work->slots.load.state = 7;
        }
        break;
    case 7:
        if (mdlStreamRead(pGpffffb8f8) == 1) {
            uGpffffb8fc = MT_Scene_003b6000(0, pGpffffb8f8);
            SceneDraw_SetResVisibleChecked(uGpffffb8fc, 1);
            work->slots.load.modelFileCount--;
            work->slots.load.state = 6;
        }
        break;
    case 8:
        for (res = MT_Scene_GetResListHead(3); res != NULL; res = res->next) {
            func_0031be80(((ResrcModelNpc*)res)->mdl);
        }
        work->slots.load.state = 9;
    case 9:
        work->effectTable = (void*)FUN_003964c0();
        for (index = 0; index < work->customData->fileCount; index++) {
            switch (work->customData->files[index].kind) {
            case 4:
                mtMiscAppendEntry(work->effectTable, work->customData->fileBase + work->customData->files[index].offset);
                break;
            }
        }
        evtEffectSequenceReset(work->effectTable);
        work->slots.load.state = 10;
        break;
    case 10:
        if (FUN_003965f0(work->effectTable) == 0) {
            break;
        }
        work->slots.load.state = 11;
    case 11:
        FUN_003912f0(work->customData, work);
        work->slots.load.state = 12;
    case 12:
        work->slots.load.state = 14;
        break;
    case 13:
        if (kwlnTaskExists(work->waitTask) == 1) {
            break;
        }
        work->slots.load.state = 14;
    case 14:
        if (work->sceneInfo.options & 1) {
            work->slots.streamTask = H_Snd_CreateStreamTask((KwlnTask*)work->slots.parentWindow, (void*)2, NULL, (void*)2, FUN_00386e10(work), FUN_00386e30(work));
            work->slots.load.state = 15;
        } else {
            work->slots.load.state = 16;
        }
        break;
    case 15:
        if (!H_Snd_StreamTaskIsFinished(work->slots.streamTask)) {
            break;
        }
        work->slots.load.state = 16;
    case 16:
        record = FUN_003980e0(work->slots.eventTask);
        work->flags &= ~0x80;
        cue = FUN_003bd8b0(FUN_00386e10(work), FUN_00386e30(work), evtCutinGetSequenceIndex(work));
        if (cue != -1 && cue != 0) {
            mtMiscPlayCue(cue);
        }
        if ((work->flags & 8) == 0) {
            FUN_003890e0(work);
        }
        if (FUN_00397520(work, &count) == 1) {
            if (record->param14 < count && record->param14 >= 0) {
                evtCutinSetSequenceIndex(work, record->param14);
                FUN_00393f30(work, FUN_0036e690);
            }
        }
        return load->update;
    }
    return NULL;
}
#pragma pop
// FUN_0036E140
void* FUN_0036e140(KwlnTask* task)
{
    EvtEventWork* work;
    void* next;
    u32 alive;

    work = task->workData;
    if ((work->flags & 8) != 0) {
        alive = FUN_0039e6f0();
        if ((alive == 1) && ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x200) != 0)) {
            if (work->paused != 0) {
                work->paused = 0;
            }
            else {
                work->paused = 1;
            }
        }
    }
    else {
        if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x200) != 0) {
            if (work->paused != 0) {
                work->paused = 0;
            }
            else {
                work->paused = 1;
            }
        }
    }
    if ((work != NULL) && (work->paused != 0)) {
        FUN_00386d50(work);
    }
    alive = FUN_00195460(work->slots.resumeTask);
    if (alive == 0) {
        work->flags = work->flags & 0xfffdffff;
        work->slots.resumeTask = 0;
        next = (void*)FUN_0036e690;
    }
    else {
        next = NULL;
    }
    return next;
}


// FUN_0036E260
u32 FUN_0036e260(KwlnTask* task)
{
    EvtEventWork* work;
    u32 result;

    work = task->workData;
    if (H_Fade_IsFadeOutDone() == 0) {
        FUN_005225a8("wait fade end\n");
        result = 0;
    }
    else if ((work->sceneInfo.options & 4) != 0 && FUN_002ff310() != 1) {
        result = 0;
    }
    else {
        result = 0xffffffff;
    }
    return result;
}


/* measured: 99 -> 11 edits with opt_common_subs off + opt_loop_invariants on (the poll pointer, key and entry locals and the !resId test do the rest). */
#pragma push
#pragma opt_common_subs off
#pragma opt_loop_invariants on
// FUN_0036E2F0 NONMATCHING
u32 FUN_0036e2f0(KwlnTask* task)
{
    // Residual: 11 edits of 231 instructions. Retail keeps the entry address as the poll base plus i * 12 (`addu $v1, $v0, $s0`, fields at displacements 0x8/0xC) and reuses it for the kind in the else arm; ours materialises `entry` with `addiu $v1, $v0, 8`, and the case-3 slot address adds its operands in the other order (`addu $v0, $s0, $v0`). Reading `poll->entry[i].value` and `.kind` directly (no `entry`) gives 18 edits: the sum `poll + i * 12` is formed twice, retail holds it once in $v1 across the branch with the displacements 0x8/0xC folded; `entry->value` for both reads 12. With `opt_common_subs` on (the file pragma applies; a pragma inside a --candidate does not) the direct-subscript form does share the index-first sum in $v1 like retail, but it also shares `&poll->node[i]` (`addiu $s0, $v0, 0x2C`) and takes a sixth saved register (0x70 frame; 86 edits, 63 after a declaration-order search), so retail's sharing is not plain CSE of the subscripts.
    EvtEventWork* work;
    EvtPollState* poll;
    EvtPollEntry* entry;
    u32 value;
    s32 i;
    u16 key;
    EvtNode* node;
    Resrc* res;
    RwRGBA* color;
    EvtNode** slot;
    u16 resId;

    work = task->workData;
    poll = &work->poll;
    switch (poll->flag) {
    case 0:
        FUN_00397450();
        poll->flag = 1;
        if (MT_Scene_GetResManager() == NULL) {
            poll->flag = 4;
        }
        break;
    case 1:
        for (i = 0; i < poll->count; i++) {
            key = ((i + 0x384) & 0x3ff) | 0xc00;
            if (poll->node[i] == NULL) {
                node = FUN_00386ae0(0x9c, 7);
                if (node == NULL) {
                    node = NULL;
                } else {
                    evtInitNode(node, 1, work);
                }
                poll->node[i] = node;
                FUN_0038f8c0(work->customData, work, node, key);
            }
        }
        poll->flag = 2;
        break;
    case 2:
        i = poll->index;
        if (i < poll->count) {
            key = ((i + 0x384) & 0x3ff) | 0xc00;
            entry = &poll->entry[i];
            value = entry->value;
            if (value == 0) {
                evtNodeSetResource(poll->node[i], key, NULL);
                poll->index++;
            } else {
                poll->handle = mdlCreateAndResolvePath(entry->kind, value, 0);
                poll->flag = 3;
            }
        } else {
            poll->flag = 4;
        }
        break;
    case 3:
        if (mdlStreamRead(poll->handle) == 1) {
            i = poll->index;
            resId = MT_Scene_CreateResModelNpc(i + 0x384, 3, poll->handle);
            if (!resId) {
                K_Assert("mt_evtMain.c", 0x2eb7);
            }
            FUN_003b9550(resId, 1);
            res = MT_Scene_GetRes(resId);
            FUN_0038d910((ResrcModelNpc*)res);
            slot = &poll->node[i];
            evtNodeSetResource(*slot, resId, res);
            color = mdlGetColor(((ResrcModelNpc*)res)->mdl);
            (*slot)->color = *color;
            poll->index++;
            poll->flag = 2;
        }
        break;
    case 4:
        poll->flag = 5;
        break;
    case 5:
        work->flags &= ~0x10000;
        return poll->pending;
    }
    return 0;
}
#pragma pop


/* W367 pragma probe: opt_propagation off nd 1100 -> 1093; on nd 1100; object 1688/1696. */
#pragma opt_propagation off
extern s32 FUN_0039eee0(EvtMessageWindow* window);
extern void FUN_0039f350(EvtMessageWindow* window);
extern void FUN_003970d0(void);
extern void fclCombine003cf440(void);
// FUN_0036E690
void* FUN_0036e690(KwlnTask* task)
{
    EvtEventWork* work;
    void* next;
    s32 value;
    s32 flags;
    s32 busy;
    s32 frame;
    s32 flagsNow;

    work = (EvtEventWork*)task->workData;
    next = NULL;
    FUN_00385b20(work);
    if (work->flags & 0x40000) {
        return (void*)FUN_0036e260;
    }
    if (work->flags & 0x80) {
        return (void*)FUN_0036db20;
    }
    if (work->flags & 0x10000) {
        return (void*)FUN_0036e2f0;
    }
    if (work->flags & 0x20000) {
        return (void*)FUN_0036e140;
    }
    FUN_00362ff0(work);
    if (work->frame != work->prevFrame) {
        FUN_00366ac0(work->frame, work);
    }
    work->prevFrame = work->frame;
    if (work->editMode == 0 && (gPads[HPAD_PORT_1].btn[0].justPressed & 0x200)) {
        if (work->flags & 8) {
            if (FUN_0039e6f0() == 1) {
                if (work->paused != 0) {
                    work->paused = 0;
                } else {
                    work->paused = 1;
                }
            }
        } else if (work->paused != 0) {
            work->paused = 0;
        } else {
            work->paused = 1;
        }
    }
    if (work->paused == 1) {
        gEvtPausedFlag = 1;
    } else {
        gEvtPausedFlag = 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & 1) {
        if (work->flags & 8) {
            if (FUN_0039e6f0() == 1) {
                if (kwlnTaskGetTaskByName("metrics draw") == NULL) {
                    K_Clump_CreateMetricsDrawTask(0);
                } else {
                    K_Clump_CreateKillMetricsTask(0);
                }
            }
        } else if (kwlnTaskGetTaskByName("metrics draw") == NULL) {
            K_Clump_CreateMetricsDrawTask(0);
        } else {
            K_Clump_CreateKillMetricsTask(0);
        }
    }
    flags = work->flags;
    if (!(flags & 8)) {
        if (gPads[HPAD_PORT_1].btn[0].justPressed & 2) {
            work->flags = flags | 1;
            next = (void*)FUN_0036d5f0;
        } else {
            FUN_003625e0(work);
            if (MT_Scene_GetResManager() != NULL && (gPads[HPAD_PORT_1].btn[0].justPressed & 0x80)) {
                FUN_00362f20(work);
            }
            if (gPads[HPAD_PORT_1].btn[0].justPressed & 0x800) {
                flagsNow = work->flags;
                value = flagsNow & 1;
                if (value != 0 || (flagsNow & 0x20) || (flagsNow & 0x200) || (flagsNow & 0x400) || (flagsNow & 0x800) ||
                    (flagsNow & 0x1000) || (flagsNow & 0x20000) || (flagsNow & 0x2000) || (flagsNow & 0x4000) ||
                    (flagsNow & 0x8000)) {
                    busy = 1;
                } else {
                    busy = 0;
                }
                if (busy == 1) {
                    if (value != 0) {
                        work->flags = work->flags & ~1;
                    }
                } else {
                    work->flags = work->flags | 1;
                }
            }
            if (work->flags & 1) {
                FUN_00362390(work);
            }
        }
    }
    FUN_0038ca80(work);
    if (work->customData != NULL && FUN_0039eee0(&work->messageWindow) != 0) {
        FUN_0039f410(&work->messageWindow);
    }
    FUN_0036d030(work);
    if ((work->flags & 8) && FUN_0039e6f0() == 1 && (gPads[HPAD_PORT_1].btn[0].pressed & 4) &&
        (gPads[HPAD_PORT_1].btn[0].pressed & 8)) {
        if (work->sceneInfo.options & 4) {
            btlFadeCreateTask(1);
        }
        work->flags = work->flags | 0x40000;
        return NULL;
    }
    if (((FUN_00386e10(work) == 0x50 && FUN_00386e30(work) == 1) || (FUN_00386e10(work) == 0x50 && FUN_00386e30(work) == 5)) &&
        work->frame > 0x1e && (gPads[HPAD_PORT_1].btn[0].justPressed & 0x800)) {
        H_Snd_StopBgm();
        if (work->sceneInfo.options & 4) {
            btlFadeCreateTask(1);
        }
        work->flags = work->flags | 0x40000;
        return NULL;
    }
    busy = work->flags & 8;
    if (busy != 0 && work->frame >= work->limitMax) {
        if (work->sceneInfo.options & 4) {
            btlFadeCreateTask(1);
        }
        work->flags = work->flags | 0x40000;
        return NULL;
    }
    frame = work->frame;
    if (work->mode77c == 0) {
        if (frame >= work->limitMax) {
            if (busy == 0) {
                work->flags = work->flags ^ 1;
            }
        } else {
            frame += 1;
        }
    }
    if (work->flag24 != 0) {
        frame = work->value28;
        work->flag24 = 0;
    }
    work->frame = frame;
    if (next == (void*)FUN_0036d5f0) {
        work->state = 0;
        work->stackDepth = 0;
        work->editMode = 0;
        FUN_0038a6c0(work);
        FUN_0036f5f0(1, 2, 2, work);
        if (work->customData != NULL && FUN_0039eee0(&work->messageWindow) != 0) {
            FUN_0039f350(&work->messageWindow);
        }
        FUN_003970d0();
        fclCombine003cf440();
        H_Snd_StopBgm();
        if (work->value8dc == 1) {
            H_Fade_Clear();
            work->value8dc = 0;
        }
        FUN_0038a0c0(work, 1);
    }
    return next;
}


#pragma opt_propagation reset
// FUN_0036ED30
void* FUN_0036ed30(KwlnTask* task)
{
    EvtEventWork* work;
    RwCamera* camera;

    work = task->workData;
    datClearFlag(0xa10);
    mtMiscCreateFrameVarTask(work->slots.parentWindow);
    FUN_00396410(task);
    camera = kwlnGetMainCamera();
    K_View_SetFov(camera, 35.0f);
    FUN_001a0420(1);
    FUN_0038a0c0(work, 0);
    return (void*)FUN_0036e690;
}


// FUN_0036EDD0
void* FUN_0036edd0(KwlnTask* task)
{
    EvtEventWork* work;

    work = dds3GetProcessWorkData(task);
    if ((work->flags & 0x80) != 0) {
        return (void*)FUN_0036db20;
    }
    FUN_005225a8("(polygon movie start!! zikki load&datset complete)\n");
    return (void*)FUN_0036ed30;
}


// FUN_0036EE30
void* FUN_0036ee30(KwlnTask* task)
{
    EvtEventWork* work;
    u32 major;
    u32 startMajor;

    work = dds3GetProcessWorkData(task);
    FUN_0036f370(work);
    if (work->slots.eventTask == NULL) {
        K_Assert("mt_evtMain.c", 0x306f);
    }
    {
        EvtEntryRecord* record;

        record = FUN_003980e0(work->slots.eventTask);
        FUN_00386e20(work, record->majorNo);
        FUN_00386e40(work, record->minorNo);
        evtCutinSetSequenceIndex(work, record->param14);
    }
    major = FUN_00386e10(work);
    FUN_00523ac8(work->eventName, "E%3d_%03d", major, FUN_00386e30(work));
    major = FUN_00386e10(work);
    FUN_005225a8("(zikki playmode process1)majorno = %d minarno = %d\n", major, FUN_00386e30(work));
    work->flags = 0;
    work->paused = 0;
    work->flags = work->flags | 8;
    startMajor = FUN_00386e10(work);
    FUN_00393e30(work, startMajor, FUN_00386e30(work), evtCutinGetSequenceIndex(work), 0, FUN_0036edd0);
    return (void*)FUN_0036edd0;
}


// FUN_0036EFB0
void FUN_0036efb0(void)
{
    Resrc* res;

    res = MT_Scene_GetRes(0x400);
    if (res != NULL) {
        mdlDestroy(((ResrcModelChar*)res)->mdl);
        FUN_003b7090(res->resTypeId);
    }
}


// FUN_0036F000
void FUN_0036f000(EvtEventWork* work)
{
    EvtNode* node;
    Resrc* res;

    FUN_003cf440();
    FUN_00395420();
    H_Pad_StopRumble();
    MT_Scene_StopShake();
    FUN_003970d0();
    sceneLightSlotsReset();

    if (work->customData != NULL && evtMessageWindowIsOpen(&work->messageWindow) != 0) {
        evtMessageWindowResetTyped(&work->messageWindow);
    }

    FUN_0038d720(work);
    if ((work->flags & 8) == 0) {
        FUN_00108f70();
    }
    if (work->closeTask != 0) {
        kwlnTaskDestroyWithHierarchy(work->closeTask);
        work->closeTask = 0;
    }

    if (work == NULL) {
        K_Assert("mt_evtMain.c", 0x167);
    }
    evtCustomEventReleaseRes();
    FUN_00396530(work->effectTable);
    work->effectTable = NULL;

    if ((work->flags & 8) == 0) {
        res = (Resrc*)MT_Scene_GetRes(0x400);
        if (res != NULL) {
            mdlDestroy(((ResrcModelChar*)res)->mdl);
            FUN_003b7090(res->resTypeId);
        }
        FUN_00388ff0(work);
        MT_Scene_Destroy();
        FUN_005225a8("free stage\n");
    }

    if ((work->flags & 8) == 0 && work->value8dc == 1) {
        H_Fade_Clear();
        work->value8dc = 0;
        FUN_005225a8("fade clear \n");
    }

    FUN_0035ae50();
    FUN_0035ae60();
    FUN_0035ae70();
    FUN_0035ae80();

    while (work->nodeList != NULL) {
        node = work->nodeList;
        while (node->childHead != NULL) {
            FUN_00361890(node, node->childHead);
        }
        FUN_00361c30(node, work);
        FUN_00386b70(node, 7, 0x9c);
    }

    if (work->customData != NULL) {
        FUN_00394c30(work->customData, &work->messageWindow);
        work->customData = NULL;
    }
    if (work->slots.resumeTask != 0 && FUN_00195460(work->slots.resumeTask) == 1) {
        kwlnTaskDestroyWithHierarchy(work->slots.resumeTask);
        work->slots.resumeTask = 0;
    }
}


// FUN_0036F260
void FUN_0036f260(KwlnTask* task)
{
    EvtEventWork* work;
    s8 slot;

    work = dds3GetProcessWorkData(task);
    FUN_0036f000(work);
    if ((work->flags & 8) == 0) {
        FUN_00389f40();
    }
    FUN_003bb340();
    if ((work->flags & 8) != 0) {
        slot = work->sceneInfo.unk_45;
        if (('\0' < slot) && (slot < '\t')) {
            func_0016ddd0(slot + -1);
        }
    }
    if (((work->flags & 8) == 0) && (work->slots.eventTask != NULL)) {
        kwlnTaskDestroyWithHierarchy(work->slots.eventTask);
        work->slots.eventTask = NULL;
    }
    FUN_001a0420(0);
    FUN_00385b90(work);
    datClearFlag(0x1419);
    FUN_003cf440();
    FUN_00386b70((void*)work->type, 0, 0x990);
    evtSlotTableIdle();
    FUN_005225a8("evt Shutdown\n");
}


// FUN_0036F370
void FUN_0036f370(EvtEventWork* work)
{
    work->slots.allocBaseline = gRwAllocatedBytes;
    FUN_003858c0(work);
    evtMenuClearSlots();
    datSetFlagOn(0x1419);
}


// FUN_0036F3B0
KwlnTask* func_0036f3b0(KwlnTask* parent, KwlnTask* eventTask)
{
    EvtEventWork* work;
    KwlnTask* mainTask;

    work = FUN_00386ae0(0x990, 0);
    if (work == NULL) {
        K_Assert("mt_evtMain.c", 0x31aa);
    }
    memset(work, 0, 0x990);
    work->type = (u32)work;
    FUN_0036f4d0();
    evtMainSetFlag(0);
    mainTask = kwlnTaskCreate(parent, "(ZikkiPlayMode)EventViewer", 0xf, FUN_0036ee30, FUN_0036f260, work);
    work->slots.parentWindow = mainTask;
    work->slots.eventTask = eventTask;
    return mainTask;
}


// FUN_0036f480


u32 func_0036f480(void)



{

  return DAT_007ce5f0 != 0;

}


// FUN_0036F490
void evtMainSetFlag(int enabled)
{
    if (enabled == 1) {
        DAT_007ce5f0 = 1;
    }
    else {
        DAT_007ce5f0 = 0;
    }
}



// FUN_0036f4c0


u32 func_0036f4c0(void)



{

  return DAT_007ce5f4;

}


// FUN_0036F4D0


void FUN_0036f4d0(void)



{

  memset(&DAT_007ce5f0,0,8);

  return;

}

