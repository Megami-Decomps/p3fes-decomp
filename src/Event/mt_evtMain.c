#include "rw/rwcore.h"
#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "temporary.h"
#include "Event/mt_motionInterp.h"
#include "include_asm.h"
#include "Event/mt_evtMenu.h"
#include "Event/mt_evtCustomEvent.h"
#include "Event/mt_misc.h"
#include "Event/mt_evtMovie.h"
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
#include "pcId.h"
#include "Event/mt_evtIds.h"
#include "Event/mt_evtMenuIds.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "hsndIds.h"
#include "Event/mt_evtNode.h"

// Selected child of the node being edited. Retail evidence: evtMenuGetSelectedChild (0x361830,
// above) is the out-of-line copy that mt_evtMenu.c calls with jal, while the commit
// handlers in this unit contain the same loop expanded in place; mwcc does not
// auto-inline a loop body, and marking evtMenuGetSelectedChild itself `inline` stops it being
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
#include "comuSasoi.h"
#include "itfMesCallees.h"
#include "Event/Fcl/fclPublic.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
extern u32 gEvtKeyfreeActive; /* event flag set only for the enabled value 1 */
typedef int code(...);
typedef struct {
  u64 xy;
  f32 z;
} EvtPosition65430;
typedef u8 bool;

extern u32 MT_Scene_HasFieldModelFile(s32 majorId, s32 minorId);
/* W419 typed float + nested call: evtEventViewerProcessSceneRead nd 927 -> 869, object 1564 -> 1560. */
extern u32 MT_Scene_BeginResRotateById(u16 resId, RwV3d* rotation, u32 duration, u8 mode);
extern u32 evtCustomEventAttachModel(EvtEventWork* work, Model* mdl, s32 slot, s32 listIndex, u32 helperName);
extern void evtCustomEventDetachModel(Model* mdl, s32 index);
extern void evtCustomEventDetachAllModels(Model* mdl);
extern f32 evtCommandParamF32(s32 param);
extern u8 MT_Scene_BeginResMove(Resrc* res, RwV3d* target, f32 speed);
extern u32 MT_Scene_GetSegmentHeadingAngle(RwV3d* start, RwV3d* end, f32* headingOutput);
extern u8 MT_Scene_BeginResRotate(Resrc* res, RwV3d* target, u32 duration, u8 mode);
extern void mdlLookAtSetBlendRotFactor(Model* mdl, f32 blendRotFactor);
extern void mdlLookAtSetTargetPosXYZCS(Model* mdl, const RwV3d* target);
extern void mdlLookAtDisableTarget(Model* mdl);
extern u32 mdlLookAtIsActive(Model* mdl);
extern u32 MT_Scene_BeginResPathAnimById(u16 resId, ResrcPathBlock* path, f32 speed, u32 loop);
extern u32 evtMessageChildGetValue(EvtEventWork* work, const EvtChildNode* child, u32* outValue, u32* outKind);
extern u8 fclMiscShowMessage(u32 recordIndex);
/* Sort priority of each node kind (evtWorkInsertNode keeps the node list in this order; the players walk it in order): every kind sorts as itself
 * except FIELDOBJ and FIELDEFF, which sort with ADX_SE, and SPU_SE, which sorts with FADE. */
static const s8 sNodeKindOrder[EVT_NODE_KIND_COUNT] = {
    EVT_NODE_KIND_STAGE,
    EVT_NODE_KIND_UNIT,
    EVT_NODE_KIND_CAMERA,
    EVT_NODE_KIND_D3P,
    EVT_NODE_KIND_MESSAGE,
    EVT_NODE_KIND_ADX_SE,
    EVT_NODE_KIND_FADE,
    EVT_NODE_KIND_QUAKE,
    EVT_NODE_KIND_BLUR,
    EVT_NODE_KIND_LIGHT,
    EVT_NODE_KIND_SLIGHT,
    EVT_NODE_KIND_SFOG,
    EVT_NODE_KIND_FF,
    EVT_NODE_KIND_BLUR2,
    EVT_NODE_KIND_MBLUR,
    EVT_NODE_KIND_DBLUR,
    EVT_NODE_KIND_FILTER,
    EVT_NODE_KIND_MFILTER,
    EVT_NODE_KIND_BED,
    EVT_NODE_KIND_ADX_BGM,
    EVT_NODE_KIND_MG1,
    EVT_NODE_KIND_MG2,
    EVT_NODE_KIND_FBOKASI,
    EVT_NODE_KIND_RBLUR,
    EVT_NODE_KIND_TMX,
    EVT_NODE_KIND_RAIN,
    EVT_NODE_KIND_EPL,
    EVT_NODE_KIND_HBLUR,
    EVT_NODE_KIND_PADACT,
    EVT_NODE_KIND_MOVIE,
    EVT_NODE_KIND_TIMEI,
    EVT_NODE_KIND_RENDERTEX,
    EVT_NODE_KIND_BISTA,
    EVT_NODE_KIND_CTL_CAM,
    EVT_NODE_KIND_WAIT,
    EVT_NODE_KIND_B_UP,
    EVT_NODE_KIND_KOMA,
    EVT_NODE_KIND_P3EFF,
    EVT_NODE_KIND_JUMP,
    EVT_NODE_KIND_KEYFREE,
    EVT_NODE_KIND_RAN_JUMP,
    EVT_NODE_KIND_C_EVENT,
    EVT_NODE_KIND_COND_JUMP,
    EVT_NODE_KIND_COND_ON,
    EVT_NODE_KIND_COMULVJUMP,
    EVT_NODE_KIND_CNT_JUMP,
    EVT_NODE_KIND_HOLY_JUMP,
    EVT_NODE_KIND_ADX_SE,
    EVT_NODE_KIND_PACK_UNIT,
    EVT_NODE_KIND_ADX_SE,
    EVT_NODE_KIND_FADE
};
extern const EvtPosition65430 sEvtDefaultUnitScale; // retail (1, 1, 1) at 0x69d6e8: xy is read as one u64 and z as a float; the 12 bytes are reached through lui, not $gp

extern s8 gEvtFieldKinds[][12];
KwlnTask* K_VPad_CreateFieldEditorTask(KwlnTask* parent);
void evtEditResizeTimeline(EvtEventWork* work, s32 delta, s32 firstFrame);
void evtEditInsertFrames(EvtEventWork* work, s32 frame, s32 delta);
void evtEditShiftJumpFrames(EvtEventWork* work, s32 from, s32 delta);
void evtStartNpcLoad(EvtEventWork* work, void* (*update)(KwlnTask* task));
void evtLightBurstRelease(struct EvtLightBurst* burst);
KwlnTask* evtPMFileReaderCreateTaskForViewer(u32 eventId, u32 variantId, u32 subVariantId, u32 useAllocatedTables);
u32 evtCutinGetSequenceIndex(EvtEventWork* work);
void evtWorkReset(EvtEventWork* work);
// Provisional name: the name word 'gEvtMotionLerpResult' (role read from the writer / readers); only the SLIGHT output was verified, the other 0x958470.. blocks are separate words
extern EvtMotionMatrix gEvtMotionLerpResult;
// Provisional name: nothing in the retail executable ever writes the block (bss), so the test is constant and the flag word is always 0; the "ParamBlock" wording and the size are inferred from the owned-block pairing and the address spacing
extern u32 sEvtBlur2ParamBlock[];
// Provisional name: nothing in the retail executable ever writes the block (bss), so the test is constant and the flag word is always 0; the "ParamBlock" wording and the size are inferred from the owned-block pairing and the address spacing
extern u32 sEvtMBlurParamBlock[];
// Provisional name: nothing in the retail executable ever writes the block (bss), so the test is constant and the flag word is always 0; the "ParamBlock" wording and the size are inferred from the owned-block pairing and the address spacing
extern u32 sEvtFilterParamBlock[];
// Provisional name: nothing in the retail executable ever writes the block (bss), so the test is constant and the flag word is always 0; the "ParamBlock" wording and the size are inferred from the owned-block pairing and the address spacing
extern u32 sEvtMFilterParamBlock[];
// Provisional name: nothing in the retail executable ever writes the block (bss), so the test is constant and the flag word is always 0; the "ParamBlock" wording and the size are inferred from the owned-block pairing and the address spacing
extern u32 sEvtDBlurParamBlock[];
// Provisional name: nothing in the retail executable ever writes the block (bss), so the test is constant and the flag word is always 0; the "ParamBlock" wording and the size are inferred from the owned-block pairing and the address spacing
extern u32 sEvtRBlurParamBlock[];
// Provisional name: nothing in the retail executable ever writes the block (bss), so the test is constant and the flag word is always 0; the "ParamBlock" wording and the size are inferred from the owned-block pairing and the address spacing
extern u32 sEvtHBlurParamBlock[];
void FUN_0038d560(s32 slotIndex, s32 type, Resrc* res, f32* first, f32* second, f32* third);
void mtMiscDestroyKomaSlot(s32 slot);
u32 mtMiscGetKomaState(s32 slot);
u32 mtMiscShowKoma(s32 slot);
void mtMiscEndKoma(s32 slot);
s32 mtMiscStartKoma(s32 slot, s32 x, s32 y, s32 packA, s32 packB, s32 packC, s32 packD);
void FUN_0039eb90(void);
void MT_Scene_ClearActiveCameraRes(void);
void evtCustomEventDetachAllNpcModels(void);
// Provisional name: what model type 0 / id 2 is (not in the MODEL_TYPE enum list shown); the name follows the flag that loads it
extern Model* sEvtPcControlModel;
// Provisional name: same as the model pointer: the role is the PC CONTROL model's scene resource id
extern u16 sEvtPcControlModelResId;
void evtMenuGetMovePosWindowVectors(RwV3d** outPosition, RwV3d** outTarget);
void evtMenuGetKubiWindowVectors(RwV3d** outPosition, RwV3d** outTarget);
extern s32 gEvtPausedFlag;
extern int gEvtWindowIdleFrames;
extern u32 gEvtKeyfreeStartPos;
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
 
 
 
 

u32 evtCutinGetSequencePair(EvtEventWork* work, s32 subIndex, u32* outFirst, u32* outSecond);
extern u32 MT_Scene_SetResActive(Resrc* res, s32 enabled);
/* Scene resource entry owned by the event main task (partial layout). */
typedef struct MtEvtResEntry {
  s32 type;                     /* 0x00. 1 or 0x30 for placed scene resources */
  u8 pad_0004[8];
  u32 resId;                    /* 0x0c */
  u8 pad_0010[0x2c];
  RwV3d position;               /* 0x3c */
  RwV3d rotation;               /* 0x48 */
  u8 pad_0054[3];
  u8 colorParam;                /* 0x57 */
  u8 pad_0058[0xc];
  u32 pad_0064;                   /* 0x64 */
  u8 pad_0068[0x2c];
  struct MtEvtResEntry *next;   /* 0x94 */
} MtEvtResEntry;

/* Event main task work area (partial layout). */
typedef struct MtEvtMain {
  u32 pad_0000;
  u32 flags;                    /* 0x04 */
  u8 pad_0008[8];
  s32 sceneId;                  /* 0x10 */
  u8 pad_0014[0x6c];
  s32 count;                    /* 0x80 */
  MtEvtResEntry *head;          /* 0x84 */
  MtEvtResEntry *tail;          /* 0x88 */
} MtEvtMain;

void evtUnitUpdateMotionChange(u32 frame, Resrc* resource, EvtNode* node, EvtEventWork* work, u32 unused);
void evtMainUpdateUnitMotions(u32 frame, EvtEventWork* work);
void evtMenuClearSlots(void);
void evtFormatMemoryTotal(EvtEventWork* work);











/* Inserts a child into its node's child list, sorted by start frame. */
// FUN_00361140
static void evtNodeInsertChildSorted(EvtNode* node, EvtChildNode* child)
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

/* Unlink a child from its node's list. Retail expands it into the sort loop of evtNodeSortChildren and
 * also keeps the out-of-line copy evtNodeDetachChild that evtMenuDeleteSelectedChild calls. */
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
void evtNodeDetachChild(EvtNode* node, EvtChildNode* child)
{
    evtNodeUnlinkChild(node, child);
}

// FUN_00361270
static void evtNodeSortChildren(EvtNode* node)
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
                evtNodeInsertChildSorted(node, later);
                cur = later;
                break;
            }
        }
    }
}

/* Creates a child node for an event node of any kind: allocates, sorts it into the node's list and sets the kind's
 * default payload. */
// FUN_00361350
EvtChildNode* evtNodeCreateChild(EvtNode* node, s32 start, EvtEventWork* work)
{
  EvtChildNode* child;
  void* status;
  EvtPayloadCopy scratch;
  f32 first;
  f32 second;

  status = 0;
  switch (node->kind) {
  case EVT_NODE_KIND_SLIGHT:
    status = evtAllocPooled(0x30, EVT_POOL_LIGHT_BLOCK);
    if (status == 0) {
      K_Assert("mt_evtMain.c", 0x207);
    }
    evtSlightSampleAtFrame(work, node, start, status, &first, &second);
    break;
  case EVT_NODE_KIND_TMX:
    break;
  case EVT_NODE_KIND_RAIN:
    break;
  }

  child = (EvtChildNode*)evtAllocPooled(0x54, EVT_POOL_CHILD);
  if (child == 0) {
    K_Assert("mt_evtMain.c", 0x232);
  }
  memset(child, 0, 0x54);
  child->start = (u16)start;
  child->value = 0xffffffff;
  child->ownedPath = NULL;
  child->kind = node->kind;
  evtNodeInsertChildSorted(node, child);

  switch (node->kind) {
  case EVT_NODE_KIND_CAMERA:
    child->payload.kindCamera.float00Camera = 0.5235988f;
    child->value = evtFindOrAddShortName(work->shortNames[node->nameIndex], work);
    break;
  case EVT_NODE_KIND_UNIT:
    child->value = evtFindOrAddShortName(work->shortNames[node->nameIndex], work);
    child->payload.kindUnit.mode = EVT_UNIT_MODE_DISP;
    child->payload.kindUnit.byte06Unit = 0;
    child->payload.kindUnit.byte07Unit = 0x14;
    break;
  case EVT_NODE_KIND_PACK_UNIT:
    child->payload.kindPackUnit.mode = EVT_UNIT_MODE_DISP;
    child->payload.kindPackUnit.byte20 = node->slot;
    break;
  case EVT_NODE_KIND_D3P:
    child->value = evtFindOrAddShortName(work->shortNames[node->nameIndex], work);
    child->payload.kindD3p.byte00 = 0xff;
    child->payload.kindD3p.half02 = 0;
    child->payload.kindD3p.byte04D3p = 0;
    child->payload.kindD3p.byte05D3p = 0xff;
    child->payload.kindD3p.half06 = 0xffff;
    child->payload.kindD3p.half08D3p = 0;
    break;
  case EVT_NODE_KIND_MESSAGE:
  case EVT_NODE_KIND_ADX_SE:
  case EVT_NODE_KIND_QUAKE:
  case EVT_NODE_KIND_BLUR:
  case EVT_NODE_KIND_SFOG:
  case EVT_NODE_KIND_BLUR2:
  case EVT_NODE_KIND_MBLUR:
  case EVT_NODE_KIND_DBLUR:
  case EVT_NODE_KIND_FILTER:
  case EVT_NODE_KIND_MFILTER:
  case EVT_NODE_KIND_ADX_BGM:
  case EVT_NODE_KIND_RBLUR:
  case EVT_NODE_KIND_RAIN:
  case EVT_NODE_KIND_HBLUR:
  case EVT_NODE_KIND_PADACT:
  case EVT_NODE_KIND_MOVIE:
  case EVT_NODE_KIND_TIMEI:
  case EVT_NODE_KIND_RENDERTEX:
  case EVT_NODE_KIND_BISTA:
  case EVT_NODE_KIND_WAIT:
  case EVT_NODE_KIND_P3EFF:
  case EVT_NODE_KIND_JUMP:
  case EVT_NODE_KIND_RAN_JUMP:
  case EVT_NODE_KIND_COND_JUMP:
  case EVT_NODE_KIND_COND_ON:
  case EVT_NODE_KIND_COMULVJUMP:
  case EVT_NODE_KIND_CNT_JUMP:
  case EVT_NODE_KIND_HOLY_JUMP:
  case EVT_NODE_KIND_FIELDOBJ:
  case EVT_NODE_KIND_FIELDEFF:
  case EVT_NODE_KIND_SPU_SE:
    break;
  case EVT_NODE_KIND_BED:
    child->value = evtFindOrAddShortName(work->shortNames[node->nameIndex], work);
    child->payload.kindBed.half00Bed = 0;
    child->payload.kindBed.half02 = 0xffff;
    child->payload.kindBed.byte00Bed = 0;
    break;
  case EVT_NODE_KIND_MG1:
  case EVT_NODE_KIND_MG2:
    child->value = evtFindOrAddShortName(work->shortNames[node->nameIndex], work);
    child->payload.kindMg2.byte00 = 0xff;
    child->payload.kindMg2.byte01 = 0;
    child->payload.kindMg2.half02 = 0;
    child->payload.kindMg2.byte04 = 0xff;
    child->payload.kindMg2.byte05 = 0xff;
    child->payload.kindMg2.byte06 = 0xff;
    child->payload.kindMg2.byte07 = 0xff;
    child->payload.kindMg2.half08 = 0;
    break;
  case EVT_NODE_KIND_EPL:
    child->value = evtFindOrAddShortName(work->shortNames[node->nameIndex], work);
    child->payload.kindEpl.byte00 = 0xff;
    child->payload.kindEpl.half02 = 0;
    child->payload.kindEpl.byte04 = 0;
    child->payload.kindEpl.byte05 = 0xff;
    child->payload.kindEpl.half06 = 0xffff;
    child->payload.kindEpl.half08 = 0;
    break;
  case EVT_NODE_KIND_LIGHT:
    child->value = evtFindOrAddShortName(work->shortNames[node->nameIndex], work);
    child->payload.kindLight.half00 = 0xffff;
    child->payload.kindLight.half02 = 1;
    break;
  case EVT_NODE_KIND_FF:
    child->payload.kindFf.half00 = 1;
    child->payload.kindFf.half02 = 0x80;
    child->payload.kindFf.word04 = 0;
    break;
  case EVT_NODE_KIND_FBOKASI:
    child->payload.kindFbokasi.half00 = 1;
    break;
  case EVT_NODE_KIND_SLIGHT:
    child->ownedBlock48 = status;
    child->payload.kindSlight.float00 = first;
    child->payload.kindSlight.float04 = second;
    child->payload.kindSlight.half08 = node->slot;
    child->value = 0;
    break;
  case EVT_NODE_KIND_FADE:
    child->payload.kindFade.half00 = 0;
    child->payload.kindFade.half02 = 0xffff;
    break;
  case EVT_NODE_KIND_TMX:
    child->value = evtFindOrAddShortName(work->shortNames[node->nameIndex], work);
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
  case EVT_NODE_KIND_CTL_CAM:
    child->payload.kindCtlCam.half00 = 0x1e;
    child->payload.kindCtlCam.word08CtlCam = 0;
    child->payload.kindCtlCam.float0c = 640.0f;
    child->payload.kindCtlCam.float10 = -780.0f;
    child->payload.kindCtlCam.float14 = 32.0f;
    child->payload.kindCtlCam.word18CtlCam = 0;
    child->payload.kindCtlCam.float1cCtlCam = 35.0f;
    break;
  case EVT_NODE_KIND_B_UP:
    child->payload.kindBUp.byte01 = node->slot;
    if (node->slot == 1) {
      child->payload.kindBUp.half04BUp = 0x17c;
    }
    break;
  case EVT_NODE_KIND_KOMA:
    child->payload.kindKoma.byte01 = node->slot;
    break;
  case EVT_NODE_KIND_KEYFREE:
    child->payload.kindKeyfree.byte00 = 0;
    break;
  case EVT_NODE_KIND_C_EVENT:
    child->payload.kindCEvent.mode = EVT_CEVENT_HIRU_SASOI;
    if (child->payload.kindCEvent.mode == EVT_CEVENT_HIRU_SASOI) {
      evtChildEnsurePathBlock(child);
    }
    break;
  default:
    K_Assert("mt_evtMain.c", 0x375);
    break;
  }
  return child;
}

// FUN_00361830
EvtChildNode* evtMenuGetSelectedChild(EvtEventWork* menu)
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


/* Removes a child from its node and frees it with its owned blocks. */
// FUN_00361890
void evtNodeDeleteChild(EvtNode* node, EvtChildNode* child)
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
        if (node->kind != EVT_NODE_KIND_BED) {
            evtFreePooled(child->ownedBlock48, EVT_POOL_LIGHT_BLOCK, 0);
        }
        child->ownedBlock48 = NULL;
    }
    if (child->ownedPath != NULL) {
        evtFreePooled(child->ownedPath, EVT_POOL_PATH, 0x130);
        child->ownedPath = NULL;
    }
    evtFreePooled(child, EVT_POOL_CHILD, 0x54);
}


// Transferred the matched node-walk shape: hoist the bound once, then advance
// the link before incrementing the counter. This improves nd216 -> nd189 at
// unchanged size 480/480; hidden-argument probes reached 504/480 and were reverted.
/* Deletes the child under the child-list cursor: runs the per-kind release hooks, frees its path / light blocks and
 * the child itself. */
// FUN_00361980
void evtMenuDeleteSelectedChild(EvtEventWork* work)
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
    case EVT_NODE_KIND_D3P:
    case EVT_NODE_KIND_EPL:
    case EVT_NODE_KIND_MG1:
    case EVT_NODE_KIND_MG2:
        if (child->payload.init.byte00 >= 0) {
            evtMenuBeforeDeleteChildNoop(child->payload.init.byte00, work);
        }
        break;
    case EVT_NODE_KIND_BED:
        evtMenuBeforeDeleteBedChildNoop(child);
        break;
    }

    evtNodeDetachChild(node, child);
    if (child->ownedBlock48 != NULL) {
        if (node->kind != EVT_NODE_KIND_BED) {
            evtFreePooled(child->ownedBlock48, EVT_POOL_LIGHT_BLOCK, 0);
        }
        child->ownedBlock48 = NULL;
    }
    if (child->ownedPath != NULL) {
        evtFreePooled(child->ownedPath, EVT_POOL_PATH, 0x130);
        child->ownedPath = NULL;
    }
    evtFreePooled(child, EVT_POOL_CHILD, 0x54);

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


/* Inserts a new node into the event's node list in kind-priority order. */
// FUN_00361B60
static void evtWorkInsertNode(EvtNode* node, EvtEventWork* work)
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


/* Unlinks a node from the event work's priority-ordered node list. */
// FUN_00361c30
static void evtWorkUnlinkNode(EvtNode* node, EvtEventWork* work)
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
    allocated->nameIndex = -1;
    allocated->resTypeId = 0;
    allocated->word64 = 0;
    switch (kind) {
    case EVT_NODE_KIND_PACK_UNIT:
        allocated->byte22 = -1;
        break;
    }
    evtWorkInsertNode(allocated, work);
}

/* Creates an empty event node of the given kind and links it into the work's node list. */
// FUN_00361CA0
EvtNode* evtNodeCreate(s32 kind, EvtEventWork* work)
{
    EvtNode* node;

    node = evtAllocPooled(0x9c, EVT_POOL_NODE);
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
        node->resTypeId = resId;
        res = MT_Scene_GetRes(node->resTypeId);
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
void evtNodeBindResource(EvtNode* node, u16 resId, Resrc* resource)
{
    evtNodeSetResource(node, resId, resource);
}


// FUN_00361DD0
EvtNode* evtNodeCreateBound(u32 kind, EvtEventWork* work, u16 resId, Resrc* resource)
{
  EvtNode* node;
  EvtNode* allocated;

  allocated = evtAllocPooled(0x9c, EVT_POOL_NODE);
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
s32 evtWorkCountNodesOfKind(s32 kind, EvtEventWork* work)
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
s32 evtWorkCountNodes(EvtEventWork* work)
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
/* Counts the children of the non-sound nodes (mode 2) or of the ADX_SE / ADX_BGM nodes (mode 3) for the project save. */
// Provisional name: the group meaning of modes 2 / 3 (non-sound vs ADX_SE / ADX_BGM nodes); editor save, never ran
// FUN_00361F60
s32 evtWorkCountChildrenByGroup(s32 mode, EvtEventWork* work)
{
    s32 total;
    EvtNode* node;
  EvtNode* matched;

    total = 0;
    for (node = work->nodeList; node != NULL; node = node->next) {
        if (mode == 2) {
            if (node->kind == EVT_NODE_KIND_ADX_SE) {
                continue;
            }
            if (node->kind == EVT_NODE_KIND_ADX_BGM) {
                continue;
            }
        } else if (mode == 3) {
            if (node->kind != EVT_NODE_KIND_ADX_SE && node->kind != EVT_NODE_KIND_ADX_BGM) {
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
// Short-name lookup of evtFindOrAddShortName: its own assertion line (0x571) sits before the
// caller's (0x58b), and a hit leaves the search through the inlined return.
static inline s32 evtFindShortName(const char* name, EvtEventWork* work)
{
    s32 i;

    if (name == NULL) {
        K_Assert("mt_evtMain.c", 0x571);
    }
    for (i = 0; i < work->shortNameCount; i++) {
        if (strcmp(name, &work->shortNames[i][0]) == 0) {
            return i;
        }
    }
    return -1;
}

// FUN_00361FE0
int evtFindOrAddShortName(const char* name, EvtEventWork* work)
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
    strcpy(&work->shortNames[index][0], name);
    work->shortNameCount++;
    return index;
}


// Provisional name: the name states only the call position: the byte (a slot number?) and why only these kinds have a hook are the caller's conditions; a BED variant exists (evtMenuBeforeDeleteBedChildNoop)
// FUN_00362100


void evtMenuBeforeDeleteChildNoop(s32 value, EvtEventWork* work)



{

  return;

}


// Provisional name: Why the BED kind has its own pre-delete slot is not known
// FUN_00362110


void evtMenuBeforeDeleteBedChildNoop(EvtChildNode* child)



{

  return;

}


/* Sets or clears Resrc flag 8 on the event's UNIT / PACK-UNIT resources and on its camera resources (scene list 7):
 * mode 0 sets it, any other mode clears it; nodes with word64 == 1 are never held. While the flag is set the scene
 * updater advances the resource by 0 frames (mt_sceneFunc.c). */
// FUN_00362120
void evtMainSetResourcesRunning(s32 mode, s32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    Resrc* res;
    u16 resId;
    ResrcManager* manager;

    manager = MT_Scene_GetResManager();
    if (manager != NULL) {
        for (node = work->nodeList; node != NULL; node = node->next) {
            if (node->kind == EVT_NODE_KIND_UNIT || node->kind == EVT_NODE_KIND_PACK_UNIT) {
                resId = node->resTypeId;
                if (resId != 0) {
                    if (node->word64 == 1) {
                        MT_Scene_SetResPausedById(resId, 0);
                    }
                    else if (mode == 0) {
                        MT_Scene_SetResPausedById(resId, 1);
                    }
                    else {
                        MT_Scene_SetResPausedById(resId, 0);
                    }
                }
            }
        }
        for (res = MT_Scene_GetResListHead(RESRC_TYPE_CAMERA); res != NULL; res = res->next) {
            if (mode == 0) {
                MT_Scene_SetResPausedById(res->resTypeId, 1);
            }
            else {
                MT_Scene_SetResPausedById(res->resTypeId, 0);
            }
        }
    }
}


// FUN_00362240
void evtMainRefreshResourcesPaused(EvtEventWork* work)
{
    if (work->waitActive == 1) {
        evtMainSetResourcesRunning(0, work->frame, work);
    }
    else {
        evtMainSetResourcesRunning(1, work->frame, work);
    }
}


#pragma push
#pragma opt_loop_invariants on
/* Finds the next CAMERA key after the current frame. */
// FUN_00362290
EvtChildNode* evtWorkFindNextCameraChild(EvtEventWork* work)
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
        if (node->kind == EVT_NODE_KIND_CAMERA) {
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
/* Finds the previous CAMERA key before the current frame. */
// FUN_00362310
EvtChildNode* evtWorkFindPrevCameraChild(EvtEventWork* work)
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
        if (node->kind == EVT_NODE_KIND_CAMERA) {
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

/* Debug frame stepping of the event player while stopped: pad buttons move the current frame by 1 / 10 / 100 or to
 * the previous / next child. */
// Provisional name: 'StepFrameByPad': which pad masks step 1 / 10 / 100 frames or jump to the previous / next child key | runev1 run, still open: what the editor feature does is not shown in a still
// FUN_00362390
void evtMainStepFrameByPad(EvtEventWork* work)
{
    EvtChildNode* child;
    s32 step;
    s32 target;
    s32 limit;

    step = 0;
    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) != 0) {
        child = evtWorkFindNextCameraChild(work);
        if (child != NULL) {
            step = child->start - work->frame;
        }
    }
    else {
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) != 0) {
            child = evtWorkFindPrevCameraChild(work);
            if (child != NULL) {
                step = child->start - work->frame;
            }
        }
        else {
            if (((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT) != 0) &&
                ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) != 0) &&
                (work->frame > 0)) {
                step = 100;
            }
            else if (((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT) != 0) &&
                     ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) != 0) &&
                     (work->frame > 0)) {
                step = -100;
            }
            else if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0) &&
                     (work->frame > 0)) {
                step = -1;
            }
            else if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) &&
                     (work->frame < (s32)work->limit - 1)) {
                step = 1;
            }
            else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) != 0) {
                step = -10;
            }
            else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) != 0) {
                step = 10;
            }
            else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SELECT) != 0) {
                if (work->frame != work->startFrame) {
                    step = work->startFrame - work->frame;
                    work->flags &= ~EVT_FLAG_WAIT_MESSAGE;
                    work->flags &= ~EVT_FLAG_NM_MESSAGE_OPEN;
                }
            }
        }
    }
    if (step != 0) {
        evtWorkResetOpenMessageWindow(work);
        target = work->frame + step;
        if (target < 0) {
            target = 0;
        }
        limit = work->limit - 1;
        if (limit < target) {
            target = limit;
        }
        evtResetCutFlags(work, target);
        work->jumpFrame = target;
        work->jumpPending = 1;
        if (0 < step) {
            MT_Scene_SkipAllResFrames(step);
        }
    }
}


/* Simple camera fly step used by the editor pages: stick moves / turns the editor camera resource. */
// Provisional name: 'FlyCameraStep': the editor camera is resource 0x1e59 (camera mode 1) | runev1 run, still open: what the editor feature does is not shown in a still
// FUN_003625E0
void evtMenuFlyCameraStep(EvtEventWork* unused)
{
    RwV3d step;
    RwV3d forward = {0.0f, 0.0f, 1.0f};
    RwV3d axisY = {0.0f, 1.0f, 0.0f};
    RwV3d axisX = {1.0f, 0.0f, 0.0f};
    RwMatrix matrix;
    Resrc* res;

    if (evtGetCameraMode(unused) == EVT_CAMERA_MODE_SECONDARY && (res = MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY)) != NULL) {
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
        matrix.flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;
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
extern RwMatrix* K_Scene_GetCameraResMatrix(void);
extern f32 K_Scene_GetCameraResFov(void);
/* Event debug camera: the stick moves the scene camera resource 0x1e59 along its own axes (forward/side vectors are the
 * two lookAxis/sideAxis constants rotated by the camera), the pad flags raise/lower it and change the fov, and the
 * select-style combination cycles through three stored viewpoints (gEvtDebugCameraViewStep is the step, gEvtDebugCameraLastView the last one).
 * The stack slots follow the declaration order: the 16-byte vectors sit in reverse declaration order above the two matrices,
 * so `forward` (read by the stick code) is declared first and `positionOut`/`rotationOut` (the stored-viewpoint decode) last. */
// FUN_003628F0
void evtMenuUpdateDebugCamera(EvtEventWork* unused)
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
    if (evtGetCameraMode(unused) == EVT_CAMERA_MODE_SECONDARY) {
        res = (ResrcType07*)MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY);
        if (res != NULL) {
            RwMatrixSetIdentity(&cameraMatrix);
            RwMatrixRotate(&cameraMatrix, &tiltAxis, 0.0f, rwCOMBINEPOSTCONCAT);
            RwMatrixRotate(&cameraMatrix, &spinAxis, res->base.rotation.y, rwCOMBINEPOSTCONCAT);
            RwMatrixTranslate(&cameraMatrix, &res->base.position, rwCOMBINEPOSTCONCAT);
            RwV3dTransformVector(&forward, &lookAxis, &cameraMatrix);
            RwV3dTransformVector(&side, &sideAxis, &cameraMatrix);
            if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) {
                if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
                    switch (gEvtDebugCameraViewStep) {
                    case 1:
                        res->base.position.y = 755.0f;
                        res->base.rotation.x = 20.0f;
                        res->base.rotation.y = 217.0f;
                        res->base.rotation.z = 0.0f;
                        res->fov = 35.0f;
                        gEvtDebugCameraLastView = 1;
                        gEvtDebugCameraViewStep = 2;
                        return;
                    case 2:
                        res->base.position.y = 500.0f;
                        res->base.rotation.x = 21.0f;
                        res->base.rotation.y = 109.0f;
                        res->base.rotation.z = 0.0f;
                        res->fov = 35.0f;
                        gEvtDebugCameraLastView = 2;
                        if (K_Scene_IsCameraResFixed() == 0) {
                            gEvtDebugCameraViewStep = 0;
                            return;
                        }
                        gEvtDebugCameraViewStep = 3;
                        return;
                    case 3:
                        gEvtDebugCameraViewStep = 0;
                        gEvtDebugCameraLastView = 3;
                        if (K_Scene_IsCameraResFixed() == 1) {
                            fov = K_Scene_GetCameraResFov();
                            fieldMatrix = *K_Scene_GetCameraResMatrix();
                            MT_Scene_MatrixToPlacement(&fieldMatrix, &rotationOut, &positionOut);
                            res->fov = fov;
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
                        res->fov = 35.0f;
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
                if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
                    res->base.position.y += 10.0f;
                } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) {
                    res->base.position.y -= 10.0f;
                } else if (gPads[HPAD_PORT_1].rstickY < 0x3c) {
                    res->base.rotation.x += 1.0f;
                } else if (gPads[HPAD_PORT_1].rstickY > 0xbb) {
                    res->base.rotation.x -= 1.0f;
                }
                if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
                    res->fov = res->fov + 1.0f;
                    return;
                }
                if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) {
                    res->fov = res->fov - 1.0f;
                }
            }
        }
    }
}

// Provisional name: 'ToggleCameraMode': flips the editor's camera-resource pair 0x1e58 / 0x1e59 through evtGetCameraMode / evtSetCameraMode | runev1 run, still open: what the editor feature does is not shown in a still
// FUN_00362F20
void evtMainToggleCameraMode(EvtEventWork* work)
{
    u32 mode;

    if (MT_Scene_GetResManager() == NULL) {
        return;
    }

    mode = evtGetCameraMode(work);

    switch (mode) {
    case EVT_CAMERA_MODE_PRIMARY:
        evtSetCameraMode(work, EVT_CAMERA_MODE_SECONDARY);
        break;
    case EVT_CAMERA_MODE_SECONDARY:
        evtSetCameraMode(work, EVT_CAMERA_MODE_PRIMARY);
        break;
    default:
        break;
    }
}


// FUN_00362FA0
void evtWorkResetOpenMessageWindow(EvtEventWork* work)
{
    if (work->customData != NULL && evtMessageWindowIsOpen(&work->messageWindow) != 0) {
        evtMessageWindowResetTyped(&work->messageWindow);
    }
}


// FUN_00362FF0
void evtMainFormatMemoryTotalIfPaused(EvtEventWork* work)
{
    if (work != NULL && work->paused != 0) {
        evtFormatMemoryTotal(work);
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
/* Old-style on purpose (retail call shapes preserved): the definition in mt_evtCustomEvent.c takes (work, command), but the call at
 * 0x3631e8 (inside evtMainPlayInstantChild, node kind 41) sets only $a0 (`daddu $4,$18,$0`) and leaves $a1 as the command pointer received by
 * evtMainPlayInstantChild itself, so the callee still sees the right second argument. A prototyped call would add a `daddu $5,$19,$0`. */
extern u32 evtCustomEventStart();
extern u32 mtMiscPlayCue(s32 cueId);
extern u32 mtMiscStopSoundChannel(s16 channel, int fadeFrames);
extern void FUN_003bcc80(s32 kind);
extern void FUN_003bcbf0(u16 first, s16 second);
extern u8* comuGetEventPlaceName(u32 placeId);
extern u8* comuGetLinkShortName(s32 socialLink);
extern void evtMessageWindowSetNumberArg(EvtMessageWindow* window, s32 slot, s32 value);
/* Runs the one-shot (instant) child commands of the event nodes at their start frame: custom events, sounds, quake,
 * rumble, movie and the conditional jumps. */
// FUN_00363030
void evtMainPlayInstantChild(EvtNode* node, EvtChildNode* child, s32 frame, EvtEventWork* work)
{
    switch (node->kind) {
    case EVT_NODE_KIND_STAGE:
    case EVT_NODE_KIND_UNIT:
    case EVT_NODE_KIND_CAMERA:
    case EVT_NODE_KIND_FADE:
    case EVT_NODE_KIND_FF:
    case EVT_NODE_KIND_SLIGHT:
    case EVT_NODE_KIND_SFOG:
    case EVT_NODE_KIND_BLUR2:
    case EVT_NODE_KIND_MBLUR:
    case EVT_NODE_KIND_DBLUR:
    case EVT_NODE_KIND_FILTER:
    case EVT_NODE_KIND_MFILTER:
    case EVT_NODE_KIND_FBOKASI:
    case EVT_NODE_KIND_RBLUR:
    case EVT_NODE_KIND_HBLUR:
    case EVT_NODE_KIND_D3P:
    case EVT_NODE_KIND_EPL:
    case EVT_NODE_KIND_MG1:
    case EVT_NODE_KIND_MG2:
    case EVT_NODE_KIND_BED:
        break;
    case EVT_NODE_KIND_C_EVENT:
        if (frame == child->start) {
            evtCustomEventStart(work);
        }
        break;
    case EVT_NODE_KIND_ADX_SE: {
        u32 paused;

        paused = (work->flags & EVT_FLAG_SUPPRESS_COMMANDS) != 0;
        if (paused != 1 && frame == child->start) {
            printf("play AdxSe start frame=%d\n", frame);
            switch (child->payload.kindAdxSe.byte02) {
            case EVT_ADXSE_PLAY_CH0:
                mtMiscPlayEventAdx(evtGetMajorNo(work), child->payload.kindAdxSe.half00, HSND_CHANNEL_EVENT_ADX);
                printf("play adx se %d\n", child->payload.kindAdxSe.half00);
                return;
            case EVT_ADXSE_STOP_CH0:
                mtMiscStopSoundChannel(3, child->payload.kindAdxSe.half00);
                return;
            case EVT_ADXSE_PLAY_CH1:
                mtMiscPlayEventAdx(evtGetMajorNo(work), child->payload.kindAdxSe.half00, EVT_ADXSE_CHANNEL_SECH1);
                return;
            case EVT_ADXSE_STOP_CH1:
                mtMiscStopSoundChannel(4, child->payload.kindAdxSe.half00);
                return;
            }
        }
        break;
    }
    case EVT_NODE_KIND_SPU_SE:
        if (frame == child->start) {
            switch (child->payload.kindSpuSe.byte00) {
            case 0:
                sdkSndStartStream(HSND_BANK_BATTLE_SE, child->payload.kindSpuSe.byte01, child->payload.kindSpuSe.byte02, child->payload.kindSpuSe.byte03);
                return;
            case 1:
                sdkSndStartStream(HSND_BANK_COMMON_SE, child->payload.kindSpuSe.byte01, child->payload.kindSpuSe.byte02, child->payload.kindSpuSe.byte03);
                return;
            }
        }
        break;
    case EVT_NODE_KIND_ADX_BGM: {
        u32 paused;

        paused = (work->flags & EVT_FLAG_SUPPRESS_COMMANDS) != 0;
        if (paused != 1 && frame == child->start) {
            switch (child->payload.kindAdxBgm.half00) {
            case EVT_ADXBGM_PLAY:
                mtMiscPlayCue(child->payload.kindAdxBgm.half02);
                return;
            case EVT_ADXBGM_FADEIN:
                mtMiscAdxBgmMode1ReturnZero(evtGetMajorNo(work), child->payload.kindAdxBgm.half02);
                return;
            case EVT_ADXBGM_FADEOUT:
                H_Snd_StopBgmFade(0x78);
                return;
            case EVT_ADXBGM_TRANS:
                mtMiscAdxBgmMode3Noop(evtGetMajorNo(work), child->payload.kindAdxBgm.half02);
                return;
            case EVT_ADXBGM_ALLSTOP:
                H_Snd_StopBgm();
                return;
            case EVT_ADXBGM_VOLDOWN:
            case EVT_ADXBGM_VOLUP:
                break;
            default:
                K_Assert("mt_evtMain.c", 0xa56);
                return;
            }
        }
        break;
    }
    case EVT_NODE_KIND_QUAKE:
        if (child->duration == 0 && child->payload.kindQuake.half00 == 0) {
            work->flags &= ~EVT_FLAG_QUAKE_ACTIVE;
            FUN_003bcc80(7);
            return;
        }
        if (frame == child->start) {
            work->flags |= EVT_FLAG_QUAKE_ACTIVE;
            FUN_003bcbf0(child->duration, child->payload.kindQuake.half00);
            return;
        }
        break;
    case EVT_NODE_KIND_PADACT:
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
    case EVT_NODE_KIND_MOVIE:
        if (work->movieTask != NULL) {
            if (kwlnTaskExists(work->movieTask) == 1) {
                kwlnTaskDestroyWithHierarchy(work->movieTask);
            }
            work->movieTask = NULL;
        }
        work->movieTask = H_SfdPlay_CreateTask(work->slots.parentWindow, child->payload.kindMovie.half00);
        work->flags |= EVT_FLAG_MOVIE_ACTIVE;
        return;
    case EVT_NODE_KIND_BISTA:
        break;
    case EVT_NODE_KIND_COND_JUMP:
        if (frame == child->start) {
            u32 condition;
            s32 value;

            condition = datGetPhysicalCondition(PC_HERO) & 0xffff;
            value = -1;
            switch (condition) {
            case PHYSICAL_CONDITION_NORMAL:
                value = child->payload.kindCondJump.half06;
                break;
            case PHYSICAL_CONDITION_GOOD:
                value = child->payload.kindCondJump.half08;
                break;
            case PHYSICAL_CONDITION_GREAT:
                value = child->payload.kindCondJump.half0a;
                break;
            case PHYSICAL_CONDITION_TIRED:
                value = child->payload.kindCondJump.half04;
                break;
            case PHYSICAL_CONDITION_SLIGHTLY_SICK:
                value = child->payload.kindCondJump.half02;
                break;
            case PHYSICAL_CONDITION_SICK:
                value = child->payload.kindCondJump.half00;
                break;
            }
            if (value != -1) {
                work->jumpFrame = value;
                work->jumpPending = 1;
                return;
            }
        }
        break;
    case EVT_NODE_KIND_COMULVJUMP:
        if (frame == child->start) {
            s16 link;
            s32 value;

            link = datGetActiveSocialLink();
            if (link != 0xff) {
                if (mtMiscRandomPercentBelow(datGetSocialLinkLevel(link) * 5) == 1) {
                    value = child->payload.kindComulvjump.half00;
                } else {
                    value = child->payload.kindComulvjump.half02;
                }
                work->jumpFrame = value;
                work->jumpPending = 1;
                return;
            }
        }
        break;
    case EVT_NODE_KIND_CNT_JUMP:
        if (frame == child->start) {
            if (child->payload.kindCntJump.byte00 != 0) {
                s32 thresholds[3];
                s32 level;
                s32 index;
                s32 value;
                s32 i;

                index = -1;
                value = 0;
                level = datGetEventCounter(child->payload.kindCntJump.byte00 - 1);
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
                work->jumpFrame = value;
                work->jumpPending = 1;
                return;
            }
        }
        break;
    case EVT_NODE_KIND_HOLY_JUMP:
        if (frame == child->start) {
            s16 link;
            s32 found;
            ComuSasoiRequest* request;
            s32 value;

            link = datGetActiveSocialLink();
            found = 0;
            if (link != 0xff) {
                request = comuSasoiMakeInvitation(link);
                if (request != NULL) {
                    found = 1;
                }
                if (found == 1) {
                    s16 outLinkId;
                    const char* dayName;
                    const u8* eventText;
                    const u8* linkText;

                    evtMessageWindowSetNumberArg(&work->messageWindow, 7, request->day);
                    dayName = comuDataGetWeekdayName(request->month, request->day);
                    if (dayName != NULL) {
                        evtMessageWindowSetTextArg(&work->messageWindow, 8, dayName);
                    }
                    eventText = comuGetEventPlaceName(Comu_GetPromptPlaceId(0, &request->entry) & 0xff);
                    if (eventText != NULL) {
                        evtMessageWindowSetTextArg(&work->messageWindow, 9, eventText);
                    }
                    if (datGetSecondComuEvent(&outLinkId) != 0) {
                        linkText = comuGetLinkShortName(outLinkId);
                        if (linkText != NULL) {
                            evtMessageWindowSetTextArg(&work->messageWindow, 0xa, linkText);
                        }
                    }
                    value = child->payload.kindHolyJump.half00;
                } else {
                    value = child->payload.kindHolyJump.half02;
                }
                work->jumpFrame = value;
                work->jumpPending = 1;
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
/* Plays the state-type event nodes (fades, lights, screen filters, keyfree, koma) from their active and next child at
 * the current frame. */
// FUN_003638E0
void evtMainPlayKeyedNode(EvtNode* node, EvtChildNode* next, EvtChildNode* active, s32 frame, EvtEventWork* work)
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
    case EVT_NODE_KIND_FADE:
        if (active == NULL) {
            if ((flags & EVT_FLAG_PLAY_MODE) == 0 && work->fadeActive == 1) {
                printf("fade clear\n");
                H_Fade_Clear();
                work->fadeActive = 0;
            }
        } else {
            u32 paused;

            paused = (flags & EVT_FLAG_SUPPRESS_COMMANDS) != 0;
            if (paused != 1 && active->start == frame) {
                switch (active->payload.kindFade.half00) {
                case 0:
                    work->fadeActive = 1;
                    H_Fade_FadeIn();
                    if (active->duration != 0) {
                        H_Fade_SetDuration(active->duration);
                    }
                    break;
                case 1:
                    if (active->payload.kindFade.half02 == 7) {
                        work->sceneInfo.options |= EVT_SCENE_OPTION_BATTLE_BLUR;
                        return;
                    }
                    work->fadeActive = 1;
                    if (H_Fade_FadeOut() == 1) {
                        H_Fade_SetType(active->payload.kindFade.half02);
                        if (active->duration != 0) {
                            H_Fade_SetDuration(active->duration);
                        }
                    }
                    break;
                }
            }
        }
        break;
    case EVT_NODE_KIND_SLIGHT: {
        void* fromBlock;
        void* toBlock;
        s32 type;
        Resrc* res;

        if (active != NULL) {
            fromBlock = active->ownedBlock48;
            enabled = active->value;
        } else {
            fromBlock = NULL;
        }
        if (next != NULL) {
            toBlock = next->ownedBlock48;
        } else {
            toBlock = NULL;
        }
        if (fromBlock != NULL || toBlock != NULL) {
            mtMiscLerpMotionMatrix(enabled, blend, fromBlock, toBlock, &gEvtMotionLerpResult);
            type = node->byte22;
            if (type != 0) {
                if (type == 1) {
                    if (active != NULL) {
                        FUN_0038d560(node->slot, type, NULL, gEvtMotionLerpResult.rows[0], gEvtMotionLerpResult.rows[1], gEvtMotionLerpResult.rows[2]);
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
                        if (active->duration != 0 && active->start + active->duration < frame) {
                            return;
                        }
                    } else if (type == 2) {
                        if (active == NULL) {
                            return;
                        }
                        if (active->start == frame && active->payload.kindSlight.half0c == 1 && (work->flags & EVT_FLAG_STOPPED) == 0) {
                            return;
                        }
                    } else {
                        K_Assert("mt_evtMain.c", 0xd69);
                    }
                    FUN_0038d560(node->slot, node->byte22, res, gEvtMotionLerpResult.rows[0], gEvtMotionLerpResult.rows[1], gEvtMotionLerpResult.rows[2]);
                }
            }
        }
        break;
    }
    case EVT_NODE_KIND_SFOG: {
        void* toBlock;

        if (evtChildBlock(active) == NULL) {
            toBlock = evtChildBlock(next);
        }
        break;
    }
    case EVT_NODE_KIND_BLUR2: {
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
            if ((sEvtBlur2ParamBlock[0] >> 24) == 0) {
                work->blur2Active = 0;
            } else {
                work->blur2Active = 1;
            }
        }
        break;
    }
    case EVT_NODE_KIND_MBLUR: {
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
            if ((sEvtMBlurParamBlock[0] >> 24) == 0) {
                work->mblurActive = 0;
            } else {
                work->mblurActive = 1;
            }
        }
        break;
    }
    case EVT_NODE_KIND_DBLUR: {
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
            if ((sEvtDBlurParamBlock[0] >> 24) == 0) {
                work->dblurActive = 0;
            } else {
                work->dblurActive = 1;
            }
        }
        break;
    }
    case EVT_NODE_KIND_RBLUR: {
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
            if ((sEvtRBlurParamBlock[0] >> 24) == 0) {
                work->rblurActive = 0;
            } else {
                work->rblurActive = 1;
            }
        }
        break;
    }
    case EVT_NODE_KIND_HBLUR: {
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
            if ((sEvtHBlurParamBlock[0] >> 24) == 0) {
                work->hblurActive = 0;
            } else {
                work->hblurActive = 1;
            }
        }
        break;
    }
    case EVT_NODE_KIND_FILTER: {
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
            if ((sEvtFilterParamBlock[0] >> 24) == 0) {
                work->filterActive = 0;
            } else {
                work->filterActive = 1;
            }
        }
        break;
    }
    case EVT_NODE_KIND_MFILTER: {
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
            if ((sEvtMFilterParamBlock[0] >> 24) == 0) {
                work->mfilterActive = 0;
            } else {
                work->mfilterActive = 1;
            }
        }
        break;
    }
    case EVT_NODE_KIND_BLUR:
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
                work->flags &= ~EVT_FLAG_BLUR_ACTIVE;
            } else {
                work->flags |= EVT_FLAG_BLUR_ACTIVE;
            }
        } else {
            work->flags &= ~EVT_FLAG_BLUR_ACTIVE;
        }
        break;
    case EVT_NODE_KIND_RAIN:
        break;
    case EVT_NODE_KIND_KEYFREE:
        if (active != NULL && active->start == frame) {
            if (active->payload.kindKeyfree.byte00 == 0) {
                gEvtKeyfreeStartPos = 0;
                evtMainSetKeyfree(0);
            } else {
                evtMainSetKeyfree(1);
                gEvtKeyfreeStartPos = active->payload.kindKeyfree.half04;
            }
            printf("keyfree %d startpos=%d\n", gEvtKeyfreeActive, gEvtKeyfreeStartPos);
        }
        break;
    case EVT_NODE_KIND_COND_ON:
        if (active == NULL) {
            if ((flags & EVT_FLAG_PLAY_MODE) == 0 && frame == work->startFrame) {
                datSetPhysicalCondition(PC_HERO, work->physicalCondition);
            }
        } else if (frame == active->start) {
            s32 condition;

            condition = -1;
            switch (active->payload.kindCondOn.byte00) {
            case EVT_CONDON_KAZE:
                condition = PHYSICAL_CONDITION_SICK;
                break;
            case EVT_CONDON_KAZEGIMI:
                condition = PHYSICAL_CONDITION_SLIGHTLY_SICK;
                break;
            case EVT_CONDON_HIROU:
                condition = PHYSICAL_CONDITION_TIRED;
                break;
            case EVT_CONDON_TUUJOU:
                condition = PHYSICAL_CONDITION_NORMAL;
                break;
            case EVT_CONDON_KOUTYOU:
                condition = PHYSICAL_CONDITION_GOOD;
                break;
            case EVT_CONDON_ZEKKOUTYOU:
                condition = PHYSICAL_CONDITION_GREAT;
                break;
            }
            if (condition != -1) {
                datSetHeroConditionAndFlag(condition);
            }
        }
        break;
    case EVT_NODE_KIND_KOMA:
        if (active == NULL) {
            if ((flags & EVT_FLAG_PLAY_MODE) == 0) {
                mtMiscDestroyKomaSlot(node->slot);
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
                } else if (active->payload.kindKoma.byte10 == 1 && evtCutinGetSequenceQuad(work, active->payload.kindKoma.byte11, &spA, &spB, &spC, &spD) == 1) {
                    a = spA;
                    b = spB;
                    c = spC;
                    d = spD;
                }
                mtMiscStartKoma(node->slot, duration, count, a, b, c, d);
                break;
            }
            case 1:
                if (mtMiscGetKomaState(node->slot) == 1) {
                    switch (node->slot) {
                    case 0:
                        work->flags |= EVT_FLAG_KOMA0_BUSY;
                        break;
                    case 1:
                        work->flags |= EVT_FLAG_KOMA1_BUSY;
                        break;
                    case 2:
                        work->flags |= EVT_FLAG_KOMA2_BUSY;
                        break;
                    }
                }
                mtMiscShowKoma(node->slot);
                break;
            case 2:
                mtMiscEndKoma(node->slot);
                break;
            }
        }
        break;
    }
}
#pragma pop

/* UNIT node, mode ROT CHANGE: rotates the unit's resource to the child's angle over its duration. */
// FUN_00364470
EvtChildNode* evtUnitUpdateRotChange(u32 frame, EvtNode* node)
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
        if (child->payload.op.operation == EVT_UNIT_MODE_ROT_CHANGE) {
            active = evtChildNodeCompFlagHolds(child);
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
    MT_Scene_BeginResRotateById(node->resTypeId, &rotation, duration, MT_SCENE_EASE_LINEAR);
    if (best->payload.angle.footstepEnable != 0) {
        u8 stream = best->payload.angle.footstepStream + 1;
        s8 period = best->payload.angle.footstepPeriod;
        s8 delay = best->payload.angle.footstepDelay;

        MT_Scene_SetResFootsteps(node->resTypeId, 2, stream, period, delay);
        FUN_005225a8("set rot asioto\n");
    }
    return best;
}

/* UNIT node, mode SCALE CHANGE: scales the unit's resource uniformly over the child's duration. */
// FUN_003645C0
EvtChildNode* evtUnitUpdateScaleChange(u32 frame, EvtNode* node)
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
        if (child->payload.op.operation == EVT_UNIT_MODE_SCALE_CHANGE) {
            active = evtChildNodeCompFlagHolds(child);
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
    MT_Scene_BeginResScaleById(node->resTypeId, &scale, duration);
    return best;
}


#pragma push
/* Measured: opt_common_subs on keeps the shared scan/zero-initialization loads and takes evtUnitUpdatePosChange from nd 24 to 0 at 528/528 bytes. */
#pragma opt_common_subs on
/* UNIT node, mode POS CHANGE: moves the unit to or towards the position of a target resource. */
// FUN_003646D0
EvtChildNode* evtUnitUpdatePosChange(u32 frame, EvtNode* node)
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
        if (child->payload.h003646d0.kind == EVT_UNIT_MODE_POS_CHANGE && child->payload.h003646d0.targetId != 0 &&
            evtChildNodeCompFlagHolds(child) != 0 && (s32)child->start <= (s32)frame)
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
        MT_Scene_CopyResPosition(node->resTypeId, targetId);
        break;
    case 1:
        speed = evtCommandParamF32(best->payload.h003646d0.speed);
        heading = 0.0f;
        resource = (Resrc*)MT_Scene_GetRes(node->resTypeId);
        targetResource = (Resrc*)MT_Scene_GetRes((u16)targetId);
        if (resource != NULL && targetResource != NULL) {
            MT_Scene_BeginResMove(resource, &targetResource->position, speed);
            if (MT_Scene_GetSegmentHeadingAngle(&resource->position,
                                               &targetResource->position,
                                               &heading) == 1)
            {
                RwV3d target = {0.0f, 0.0f, 0.0f};

                target.y = heading;
                MT_Scene_BeginResRotate(resource, &target, 15, MT_SCENE_EASE_LINEAR);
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
/* UNIT node, mode DISP: shows or hides the unit's resource. */
// FUN_003648E0
void evtUnitUpdateDisp(EvtEventWork* work, u32 frame, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* best;
    u32 bestStart;
    u32 start;
    s32 active;

    bestStart = 0xffffffff;
    best = NULL;
    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.op.operation == EVT_UNIT_MODE_DISP) {
            active = evtChildNodeCompFlagHolds(child);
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
        if ((work->flags & EVT_FLAG_PLAY_MODE) == 0) {
            if ((node->resFlags & 2) != 0) {
                MT_Scene_SetResActiveById(node->resTypeId, 1);
            }
            else {
                MT_Scene_SetResActiveById(node->resTypeId, 0);
            }
        }
        return;
    }
    if (best->start == frame) {
        if (best->payload.op.arg04 == 0) {
            MT_Scene_SetResActiveById(node->resTypeId, 1);
        }
        else {
            MT_Scene_SetResActiveById(node->resTypeId, 0);
        }
    }
}


/* UNIT node, mode SHADOW ONOFF: switches the unit's shadow. */
// FUN_00364A30
void evtUnitUpdateShadowOnOff(u32 frame, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* best;
    u32 bestStart;
    u32 start;
    s32 active;

    bestStart = 0xffffffff;
    best = NULL;
    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.op.operation == EVT_UNIT_MODE_SHADOW_ONOFF) {
            active = evtChildNodeCompFlagHolds(child);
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
        MT_Scene_SetResRenderTexShadowModeById(node->resTypeId, active);
    }
}


#pragma push
/* Measured: opt_common_subs on preserves the shared scan and vector loads; evtUnitUpdatePosChangeD is nd 525 off and 0 on at 816/816 bytes. */
#pragma opt_common_subs on
/* UNIT node, mode POS CHANGE D: moves the unit to a position, along a Bezier path or places it directly. */
// FUN_00364B10
EvtChildNode* evtUnitUpdatePosChangeD(u32 frame, EvtNode* node)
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
        if (child->payload.h00364b10.kind == EVT_UNIT_MODE_POS_CHANGE_D && evtChildNodeCompFlagHolds(child) != 0 &&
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
        if (best->payload.h00364b10.moveType == 0) {
            speed = evtCommandParamF32(best->payload.h00364b10.speed);
            if (MT_Scene_BeginResMoveById(node->resTypeId, &position, speed) == 1) {
                node->word64 = best->payload.h00364b10.updateNode != 0;
                if (best->payload.h00364b10.footstepEnable != 0) {
                    MT_Scene_SetResFootsteps(node->resTypeId, 1, best->payload.h00364b10.footstepStream + 1,
                                 best->payload.h00364b10.footstepPeriod, best->payload.h00364b10.footstepDelay);
                }
                if (best->payload.h00364b10.skipHeading == 0) {
                    resource = (Resrc*)MT_Scene_GetRes(node->resTypeId);
                    if (MT_Scene_GetSegmentHeadingAngle(&resource->position,
                                                       &position, &heading) == 1)
                    {
                        RwV3d target = {0.0f, 0.0f, 0.0f};

                        target.y = heading;
                        MT_Scene_BeginResRotateById(node->resTypeId, &target, 15, MT_SCENE_EASE_LINEAR);
                    }
                }
            }
        }
        break;
    }
    case 1:
        evtBezierPathToCurve(best->ownedPath, &curve, 0);
        if (best->payload.h00364b10.moveType == 0) {
            speed = evtCommandParamF32(best->payload.h00364b10.speed);
            loop = best->payload.h00364b10.loop != 0;
            updateNode = best->payload.h00364b10.updateNode != 0;
            if (best->payload.h00364b10.footstepEnable != 0) {
                MT_Scene_SetResFootsteps(node->resTypeId, 1, best->payload.h00364b10.footstepStream + 1,
                             best->payload.h00364b10.footstepPeriod, best->payload.h00364b10.footstepDelay);
            }
            if (curve.segmentCount > 0) {
                MT_Scene_BeginResPathAnimById(node->resTypeId, &curve,
                                              speed, loop);
                node->word64 = updateNode;
                FUN_005225a8("bezier path move\n");
            }
        }
        break;
    case 2:
        resource = (Resrc*)MT_Scene_GetRes(node->resTypeId);
        if (resource != NULL) {
            RwV3d position;
            RwV3d rotation;

            position.x = best->payload.h00364b10.position.x;
            position.y = best->payload.h00364b10.position.y;
            position.z = best->payload.h00364b10.position.z;
            rotation.x = best->payload.h00364b10.secondary.x;
            rotation.y = best->payload.h00364b10.secondary.y;
            rotation.z = 0.0f;
            MT_Scene_ApplyResTransform(resource, &position, &rotation, NULL);
        }
        break;
    }
    return best;
}
#pragma pop
#pragma opt_common_subs reset



#pragma push
/* Measured: opt_common_subs on preserves the shared child-start and vector-initialization loads; evtUnitUpdateKubi is nd 286 off and 0 on at 628/640 bytes. */
#pragma opt_common_subs on
/* UNIT node, mode KUBI (neck): makes the unit's head look at a point or resource with a blend factor, or stops
 * looking. */
// FUN_00364E40
void evtUnitUpdateKubi(u32 frame, EvtEventWork* work, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* matched;
    ResrcModelChar* resource;
    Model* mdl;
    u16 resourceId;
    f32 blend;

    mdl = NULL;
    resourceId = node->resTypeId;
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
        if (child->payload.h00364e40.kind == EVT_UNIT_MODE_KUBI && evtChildNodeCompFlagHolds(child) != 0 &&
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
                        matrix = MT_Scene_BuildResMatrix(&origin, &rotation);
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


/* Measured: opt_common_subs on keeps the shared child-start load and takes evtUnitUpdateModelAttach from nd 94 to 0 at 400/400 bytes. */
#pragma push
#pragma opt_common_subs on
/* UNIT node, mode MODEL ATTACH: attaches or detaches an event-registered model on the unit. */
// FUN_003650C0
void evtUnitUpdateModelAttach(u32 frame, EvtEventWork* work, EvtNode* node)
{
    EvtChildNode* child;
    EvtChildNode* matched;
    ResrcModelChar* resource;
    Model* mdl;
    u16 resourceId;

    mdl = NULL;
    resourceId = node->resTypeId;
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
            if (child->payload.h003650c0.kind == EVT_UNIT_MODE_MODEL_ATTACH && evtChildNodeCompFlagHolds(child) != 0 &&
                (s32)child->start <= (s32)frame)
            {
                matched = child;
                if (child->start == frame) {
                    if (child->payload.h003650c0.operation == 0) {
                        if (mdl != NULL) {
                            evtCustomEventAttachModel(work, mdl, child->payload.h003650c0.slot, child->payload.h003650c0.index, child->payload.h003650c0.text);
                        }
                    } else if (child->payload.h003650c0.operation == 1 && mdl != NULL) {
                        evtCustomEventDetachModel(mdl, child->payload.h003650c0.slot);
                    }
                }
            }
            child = child->next;
        }
        if (matched == NULL && mdl != NULL) {
            evtCustomEventDetachAllModels(mdl);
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
void evtUnitUpdateIconDisp(u32 frame, EvtEventWork* work, EvtNode* node)
{
    EvtChildNode* child;
    u32 active;
    u32 value;

    for (child = node->childHead; child != NULL; child = child->next) {
        if (child->payload.op.operation == EVT_UNIT_MODE_ICON_DISP && ((active = evtChildNodeCompFlagHolds(child)) != 0)
            && ((int)child->start <= (int)frame) && child->start == frame) {
            switch (child->payload.op.arg05) {
            case 0:
                MT_Scene_SetModelIconById(node->resTypeId, (u8)child->payload.op.arg04);
                break;
            case 1:
                value = 0;
                active = evtCutinGetSequenceByte(work, child->payload.op.arg04, &value);
                if (active == 1) {
                    MT_Scene_SetModelIconById(node->resTypeId, (u8)value);
                }
                break;
            }
        }
    }
}


/* UNIT node, mode ALPHA CHANGE: fades the unit's colour parameter (alpha) to a target over a duration. */
// FUN_00365360
void evtUnitUpdateAlphaChange(u32 frame, EvtEventWork* work, EvtNode* node)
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
        if (child->payload.fade.operation == EVT_UNIT_MODE_ALPHA_CHANGE) {
            active = evtChildNodeCompFlagHolds(child);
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
                        resId = node->resTypeId;
                        target = child->payload.fade.target;
                        MT_Scene_BeginResFadeById(resId, target, duration, flag);
                    }
                }
            }
        }
    }
}


/* measured: propagation off keeps the u64/f32 halves loaded before either store, as in retail. */
#pragma push
#pragma opt_propagation off
/* Per-frame update of the UNIT / PACK-UNIT nodes: places their resources and runs each child mode. */
// FUN_00365430
void evtMainUpdateUnitNodes(s32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    Resrc* res;
    EvtPosition65430 position;
    EvtPosition65430 *positionPtr;
    u64 xy;
    f32 z;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (((node->kind == EVT_NODE_KIND_UNIT) || (node->kind == EVT_NODE_KIND_PACK_UNIT)) &&
            ((res = MT_Scene_GetRes(node->resTypeId)) != NULL)) {
            if (((work->flags & EVT_FLAG_PLAY_MODE) == 0) && (frame == work->startFrame)) {
                MT_Scene_SetResPlacement(node->resTypeId, &node->position, &node->rotation);
                positionPtr = &position;
                xy = sEvtDefaultUnitScale.xy;
                z = sEvtDefaultUnitScale.z;
                position.xy = xy;
                position.z = z;
                MT_Scene_SetResScale(node->resTypeId, positionPtr);
                MT_Scene_StopResAnimsById(node->resTypeId);
                MT_Scene_BeginResFadeById(node->resTypeId, node->colorParam, 0, 0);
                node->word64 = 0;
            }
            evtUnitUpdatePosChange(frame, node);
            evtUnitUpdatePosChangeD(frame, node);
            evtUnitUpdateRotChange(frame, node);
            evtUnitUpdateScaleChange(frame, node);
            evtUnitUpdateDisp(work, frame, node);
            evtUnitUpdateShadowOnOff(frame, node);
            evtUnitUpdateModelAttach(frame, work, node);
            evtUnitUpdateKubi(frame, work, node);
            evtUnitUpdateIconDisp(frame, work, node);
            evtUnitUpdateAlphaChange(frame, work, node);
        }
    }
}
#pragma pop


#pragma push
/* measured: evtCtlCamUpdate nd 291 -> 0 with opt_common_subs on (preserves the shared scan loads); MT_Scene_BeginResTimedMoveById takes a signed flag. */
#pragma opt_common_subs on
/* CTL CAM node child player: moves or links the control-camera resource (0x1e58) at the child's start frame. */
// FUN_003655F0
EvtChildNode* evtCtlCamUpdate(u32 frame, EvtNode* node, EvtEventWork* work)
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
        if (evtChildNodeCompFlagHolds(child) != 0 && (s32)child->start <= (s32)frame &&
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

    if (MT_Scene_GetRes(node->resTypeId) == 0) {
        return matched;
    }

    switch (matched->payload.h003655f0.operation) {
    case 0:
        MT_Scene_UnlinkCameraRes(EVT_CAMERA_RES_PRIMARY);
        position.x = matched->payload.h003655f0.position.x;
        position.y = matched->payload.h003655f0.position.y;
        position.z = matched->payload.h003655f0.position.z;
        rotation.x = matched->payload.h003655f0.rotationX;
        rotation.y = matched->payload.h003655f0.rotationY;
        rotation.z = 0.0f;
        MT_Scene_BeginResTimedMoveById(node->resTypeId, &position, matched->duration, matched->payload.h003655f0.mode);
        MT_Scene_BeginResRotateById(node->resTypeId, &rotation, matched->duration, matched->payload.h003655f0.mode);
        MT_Scene_BeginCameraFovById(node->resTypeId, matched->payload.h003655f0.scale, matched->duration);
        FUN_005225a8("move direct length=%d\n", matched->duration);
        break;
    case 1:
        if (RESRC_GET_TYPE(matched->payload.h003655f0.effectBits) != 0) {
            MT_Scene_LinkCameraRes(EVT_CAMERA_RES_PRIMARY, matched->payload.h003655f0.effectBits, (f32)matched->payload.h003655f0.effectParam);
            FUN_005225a8("link camera resrc\n");
        }
        break;
    }
    return matched;
}
#pragma pop
#pragma opt_common_subs reset


// FUN_003657E0
void evtMainUpdateCtlCamNodes(s32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    ResrcType07* res;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == EVT_NODE_KIND_CTL_CAM) {
            if (frame == work->startFrame) {
                MT_Scene_UnlinkCameraRes(EVT_CAMERA_RES_PRIMARY);
                MT_Scene_SetResPlacement(node->resTypeId, &node->position, &node->rotation);
                MT_Scene_StopResAnimsById(node->resTypeId);
                res = (ResrcType07*)MT_Scene_GetRes(EVT_CAMERA_RES_PRIMARY);
                if (res != NULL) {
                    res->fov = work->savedFov;
                }
            }
            evtCtlCamUpdate(frame, node, work);
        }
    }
}


/* Per-frame update of the FIELDOBJ (field object) nodes: activation and animation of scene resources. */
// FUN_003658B0
void evtMainUpdateFieldObjNodes(s32 frame, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* child;
    Resrc* resource;
    s32 bestStart;
    s32 start;
    f32 speed;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == EVT_NODE_KIND_FIELDOBJ) {
            /* Retail retains the latest-start scan used by the adjacent kind-0x31 handler.
             * This kind dispatches only exact-frame commands below, so the saved start is unused. */
            bestStart = -1;
            for (child = node->childHead; child != NULL; child = child->next) {
                if (evtChildNodeCompFlagHolds(child) != 0) {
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
                            MT_Scene_ChangeResMotion(resource, 0, animation, blendFrames, loop, startFrame, speed);
                            break;
                        }
                        }
                    }
                }
            }
        }
    }
}

/* Per-frame update of the FIELDEFF nodes: shows or hides their resources. */
// FUN_00365A40
void evtMainUpdateFieldEffNodes(u32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;
    u32 start;
    u32 active;
    u32 bestStart;
    u16 resId;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == EVT_NODE_KIND_FIELDEFF) {
            bestStart = 0xffffffff;
            for (child = node->childHead; child != NULL; child = child->next) {
                active = evtChildNodeCompFlagHolds(child);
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
                                MT_Scene_SetResActiveById(resId, 1);
                            } else {
                                MT_Scene_SetResActiveById(resId, 0);
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
}



/* Per-frame update of the B_UP (bust-up portrait) nodes. */
// FUN_00365B70
void evtMainUpdateBustUpNodes(u32 frame, EvtEventWork* work)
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
        if (node->kind == EVT_NODE_KIND_B_UP) {
            bestStart = 0xffffffff;
            best = NULL;
            for (child = node->childHead; child != NULL; child = child->next) {
                active = evtChildNodeCompFlagHolds(child);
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
                                mtMiscRequestBustUp(work, node->slot, (s16)child->payload.trio.first,
                                             (s16)child->payload.trio.second, (s16)child->payload.trio.third);
                                break;
                            case 1:
                                mtMiscDismissBustUp(node->slot);
                                break;
                            }
                        }
                    }
                }
            }
            if ((best == NULL) && (work->startFrame == frame)) {
                mtMiscDismissBustUp(node->slot);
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
/* Per-frame update of the P3EFF (effect) nodes: creates, moves, recolours and removes the effects of the 16 effect
 * slots. */
// FUN_00365CD0
void evtMainUpdateP3EffNodes(u32 frame, EvtEventWork* work)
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
      if (node->kind == EVT_NODE_KIND_P3EFF) {
        for (slot = 0; slot < 0x10; slot = slot + 1) {
          for (child = node->childHead; child != NULL; child = child->next) {
            if ((child->payload.placement.slotIndex == slot) && (evtChildNodeCompFlagHolds(child) != 0) &&
                ((int)(u32)child->start <= (int)frame) && (child->start == frame)) {
              switch (child->payload.placement.operation) {
              case 0:
                mtMiscSetSlotRes(work->effectTable, slot, child->payload.placement.mode,
                                 child->payload.placement.flag != 0);
                resource = mtMiscGetSlotRes(work->effectTable, slot);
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
                resource = mtMiscGetSlotRes(work->effectTable, slot);
                if (resource != 0) {
                  u32 duration;

                  pos2.x = child->payload.placement.position.x;
                  pos2.y = child->payload.placement.position.y;
                  pos2.z = child->payload.placement.position.z;
                  pos3.x = child->payload.placement.target.x;
                  pos3.y = child->payload.placement.target.y;
                  pos3.z = child->payload.placement.target.z;
                  duration = child->payload.placement.entry;
                  MT_Scene_BeginResTimedMoveById(resource, &pos2, duration, MT_SCENE_EASE_LINEAR);
                  MT_Scene_BeginResRotateById(resource, &pos3, duration, MT_SCENE_EASE_LINEAR);
                  FUN_005225a8("effect move\n");
                }
                break;
              case 2:
                mtMiscClearSlotRes((int)work->effectTable,slot);
                break;
              case 3:
                resource = mtMiscGetSlotRes(work->effectTable, slot);
                {
                    u32 duration = child->payload.placement.colorParam;
                    MT_Scene_BeginResFadeById(resource, (u8)child->payload.placement.entry, duration, 0);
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
 * ids and the chosen option, then forwards them. Retail tests the evtMessageWindowGetRecordKind result twice (the else arm opens with a second
 * `!= 0` test), so the result is a local; the chosen option is stored into messageChoice and read back (it is a halfword). */
// FUN_00365F80
void evtMainUpdateMessageNodes(u32 frame, EvtEventWork* work)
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
            if (node->kind == EVT_NODE_KIND_MESSAGE) {
                for (child = node->childHead; child != NULL; child = child->next) {
                    if (evtChildNodeCompFlagHolds(child) == 0) {
                        continue;
                    }
                    {
                        u32 blocked = (work->flags & EVT_FLAG_SUPPRESS_COMMANDS) != 0;

                        if (blocked == 1) {
                            continue;
                        }
                    }
                    if (evtMessageChildGetValue(work, child, &value, &kind) == 0 ||
                        child->start != frame)
                    {
                        continue;
                    }
                    result = evtMessageWindowGetRecordKind(&work->messageWindow, value);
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
                    work->flags |= EVT_FLAG_NM_MESSAGE_OPEN;
                } else {
                    work->flags |= EVT_FLAG_WAIT_MESSAGE;
                }
            }
            if (sawIndexOne == 1) {
                if ((work->sceneInfo.options & EVT_SCENE_OPTION_MESSAGE_WINDOW) != 0) {
                    fclMiscShowMessage(selected);
                }
            } else {
                evtMessageWindowRequest(&work->messageWindow, selected, alternate, selectedChoice);
            }
        }
    }
}


/* measured: evtMainUpdateWaitNodes nd 163 -> 0 with opt_loop_invariants on (hoists the node kind). */
#pragma push
#pragma opt_loop_invariants on
/* Per-frame update of the WAIT node: blocks the event until the message window or the fade-out has finished. */
// FUN_00366210
void evtMainUpdateWaitNodes(s32 frame, EvtEventWork* work)
{
    EvtNode* node;
    EvtChildNode* current = NULL;
    EvtChildNode* search = NULL;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == EVT_NODE_KIND_WAIT) {
            break;
        }
    }
    if (node == NULL) {
        return;
    }
    evtNodeFindChildrenAround(node, frame, &current, &search);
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
            work->flags |= EVT_FLAG_WAIT_MESSAGE;
            printf("stop\n");
        }
        break;
    case 1:
        if (H_Fade_IsFadeOutDone() == 0) {
            work->flags |= EVT_FLAG_WAIT_FADE;
        }
        break;
    }
}
#pragma pop
#pragma opt_loop_invariants reset

// FUN_00366330
void evtMainUpdateJumpNodes(u32 frame, EvtEventWork* work)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;

    for (node = work->nodeList; node != NULL; node = node->next) {
        if (node->kind == EVT_NODE_KIND_JUMP) {
            for (child = node->childHead; child != NULL; child = child->next) {
                if (evtChildNodeCompFlagHolds(child) != 0 && child->start == frame) {
                    work->jumpFrame = child->payload.h00366330.half00;
                    work->jumpPending = 1;
                    return;
                }
            }
        }
    }
}


/* Per-frame update of the RAN-JUMP nodes: a weighted random jump to one of four frames. */
// FUN_003663F0
void evtMainUpdateRanJumpNodes(u32 frame, EvtEventWork* work)
{
  EvtNode* node;
  EvtChildNode* child;
  s32 value;
  s32 args[4];
  u32 which;

  node = work->nodeList;
  while (node != 0) {
    if (node->kind == EVT_NODE_KIND_RAN_JUMP) {
      child = node->childHead;
      while (child != 0) {
        if ((evtChildNodeCompFlagHolds(child) != 0) && (child->start == frame)) {
          value = 0;
          args[0] = child->payload.choices.operation;
          args[1] = child->payload.choices.arg01;
          args[2] = child->payload.choices.arg02;
          args[3] = child->payload.choices.arg03;
          which = evtPickWeightedIndex(4, args);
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
          work->jumpFrame = value;
          work->jumpPending = 1;
          return;
        }
        child = child->next;
      }
    }
    node = node->next;
  }
}


/* Finds the MOTION CHANGE child that drives animation slot `value` at a frame. */
// FUN_00366540
static EvtChildNode* evtUnitFindMotionChild(EvtEventWork* work, EvtNode* node, s32 frame, s32 slot)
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
        result = evtCutinGetSequencePair(work, child->payload.select.arg05, (u32*)&scratch, &scratch2);
        if (result == 0) {
          continue;
        }
        result = (u32)scratch;
      }
      else {
        continue;
      }
      if ((best < child->start) && (child->payload.select.operation == EVT_UNIT_MODE_MOTION_CHANGE) &&
          (result == (u32)slot) && (evtChildNodeCompFlagHolds(child) == 1)) {
        best = child->start;
        found = child;
      }
    }
  }
  return found;
}


/* Slot motion playback of an event node's resource: each of the model's four animation slots with a child at this frame
 * starts its animation (mode 0: ids stored in the payload, mode 1: keys resolved by evtCutinGetSequencePair) and an optional second one.
 * `resetTime` and `loop` are separate locals that hold the same value, as in the P4 twin (the loop flag is spilled, the other is
 * a temporary); the second request's mode is tested with an else-continue so its locals always have a value, and its arguments
 * are read into locals before the call. */
// FUN_00366660
void evtUnitUpdateMotionChange(u32 frame, Resrc* resource, EvtNode* node, EvtEventWork* work, u32 unused)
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
    if (mdl != NULL && mdlAnimSlotHasData(mdl, 0) != 0) {
        for (index = 0; index < 4; index++) {
            if (mdlAnimSlotHasData(mdl, index) == 0) {
                continue;
            }
            child = evtUnitFindMotionChild(work, node, frame, index);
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

                if (evtCutinGetSequencePair(work, child->payload.slotPlay.animation, &first, &second) != 1) {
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
            MT_Scene_ChangeResMotion(resource, index, animation, blendFrames, loop, startFrame, speed);
            if (child->payload.slotPlay.hasSecond == 1) {
                if (mode == 0) {
                    secondIndex = index;
                    secondAnimation = child->payload.slotPlay.secondAnimation;
                } else if (mode == 1) {
                    u32 first;
                    u32 second;

                    if (evtCutinGetSequencePair(work, child->payload.slotPlay.secondAnimation, &first, &second) != 1) {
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
                MT_Scene_QueueResMotion(resource, secondIndex, secondAnimation, secondFrames, secondLoop, 0,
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
/* Per-frame motion update of every event-bound character / NPC model. */
// FUN_00366970
void evtMainUpdateUnitMotions(u32 frame, EvtEventWork* work)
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
        evtUnitUpdateMotionChange(frame, res, node, work, 0);
        res = res->next;
      }
    }
    res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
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
        evtUnitUpdateMotionChange(frame, res, node, work, 0);
        res = res->next;
      }
    }
  }
}


#pragma opt_lifetimes reset
/* W367 stacked probe: opt_loop_invariants + opt_lifetimes nd 451 -> 431; singles 447/436; object 984/992. */
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Evaluates the whole event at one frame: runs every node kind's update in order. */
// FUN_00366AC0
void evtMainEvaluateFrame(u32 frame, EvtEventWork* work)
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

  work->flags = work->flags & ~EVT_FLAG_QUAKE_ACTIVE;
  work->flags = work->flags & ~EVT_FLAG_BLUR_ACTIVE;
  work->blur2Active = 0;
  work->mblurActive = 0;
  work->filterActive = 0;
  work->mfilterActive = 0;
  work->dblurActive = 0;
  work->rblurActive = 0;
  work->hblurActive = 0;
  sceneLightSlotsReset();
  evtMainUpdateUnitMotions(frame, work);
  evtMainUpdateUnitNodes((s32)frame, work);
  evtMainUpdateCtlCamNodes(frame, work);
  evtMainUpdateFieldObjNodes(frame, work);
  evtMainUpdateFieldEffNodes(frame, work);
  evtMainUpdateBustUpNodes(frame, work);
  evtMainUpdateP3EffNodes(frame, work);
  evtMainUpdateMessageNodes(frame, work);

  for (node = work->nodeList; node != NULL; node = node->next) {
    nodeKind = node->kind;
    if (nodeKind != EVT_NODE_KIND_UNIT) {
      switch (nodeKind) {
      case EVT_NODE_KIND_C_EVENT:
      case EVT_NODE_KIND_ADX_SE:
      case EVT_NODE_KIND_SPU_SE:
      case EVT_NODE_KIND_ADX_BGM:
      case EVT_NODE_KIND_QUAKE:
      case EVT_NODE_KIND_PADACT:
      case EVT_NODE_KIND_MOVIE:
      case EVT_NODE_KIND_COND_JUMP:
      case EVT_NODE_KIND_COMULVJUMP:
      case EVT_NODE_KIND_CNT_JUMP:
      case EVT_NODE_KIND_HOLY_JUMP:
        wanted = 1;
        break;
      default:
        wanted = 0;
        break;
      }
      if (wanted) {
        for (child = node->childHead; child != NULL; child = child->next) {
          activeFlag = evtChildNodeCompFlagHolds(child);
          if (activeFlag != 0 &&
              ((window == 0 && frame == child->start) ||
               (0 < window && (s32)frame >= (s32)child->start &&
                (s32)frame < (s32)child->start + window))) {
            evtMainPlayInstantChild(node, child, frame, work);
          }
        }
      }
    }
  }

  for (node = work->nodeList; node != NULL; node = node->next) {
    nodeKind = node->kind;
    switch (nodeKind) {
    case EVT_NODE_KIND_FADE:
    case EVT_NODE_KIND_SLIGHT:
    case EVT_NODE_KIND_KEYFREE:
    case EVT_NODE_KIND_COND_ON:
    case EVT_NODE_KIND_KOMA:
      wanted = 1;
      break;
    default:
      wanted = 0;
      break;
    }
    if (wanted) {
      startLimit = node->frameOffset;
      window = node->frameOffset;
      child = node->childHead;
      while (child != NULL) {
        activeFlag = evtChildNodeCompFlagHolds(child);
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
      if (evtNodeKindHasConditionColumn(node->kind) == 1) {
        while (active != NULL) {
          if (evtChildNodeCompFlagHolds(active) == 1) {
            break;
          }
          active = active->prev;
        }
      }
      evtMainPlayKeyedNode(node, child, active, frame, work);
    }
  }

  evtMainUpdateWaitNodes(frame, work);
  evtMainUpdateJumpNodes(frame, work);
  evtMainUpdateRanJumpNodes(frame, work);
  if (((work->flags & EVT_FLAG_STOPPED) != 0) && ((work->flags & EVT_FLAG_QUAKE_ACTIVE) == 0)) {
    MT_Scene_StopShake();
  }
  return;
}


#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
// Provisional name: the page identity: slot 15 of the commit table; the body is `return 0`
// FUN_00366EA0
u32 evtMenuNodeOffsetCommit(void)
{
  return 0;
}

/* Stores the edited values into the UNIT child payload: the packed motion (group / number) in word04, then half10,
 * byte12 .. byte15, half16, half18, half1a (fields 0..7). */
// FUN_00366EB0
s32 evtMenuMotionChangeCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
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
    evtMenuPopPage(menu);
    return 0;
}


/* measured: evtMenuSlightTargetCommit nd 3 -> 0 with opt_propagation off; keep the
 * staged page offset's load and addition order. */
#pragma push
#pragma opt_propagation off
/* Stores the chosen row in node->byte22 (0..2 = the three modes, 3 = a resource) and node->targetResourceId. */
// FUN_00366F90
s32 evtMenuSlightTargetCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    s32 selection;
    s32 index;
    Resrc* resource;
    s32 offset = menu->cursorRow;

    selection = menu->listTop + offset;
    if (selection == 0) {
        menu->node->byte22 = 0;
    } else if (selection == 1) {
        menu->node->byte22 = 1;
    } else if (selection == 2) {
        menu->node->byte22 = 2;
    } else {
        menu->node->byte22 = 3;
        index = 0;
        selection = menu->listTop + menu->cursorRow - 3;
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
    evtMenuPopPage(menu);
    return 0;
}
#pragma pop
#pragma opt_propagation reset

// FUN_003670F0
s32 evtMenuPosChangeCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->payload.h003670f0.positionSelection.word = menu->positionSelection.word;
    evtMenuPopPage(menu);
    return 0;
}


// Provisional name: the page identity (slot 24 of the commit table; no code pushes page id 24)
// FUN_00367190
s32 evtMenuControlCameraCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->payload.h00367190.cameraSelection = menu->fields.i[1];
    child->payload.h00367190.viewLength = menu->fields.i[2];
    evtMenuPopPage(menu);
    return 0;
}


/* Stores the angle and the duration into the UNIT child payload (angle, duration); when the footstep row is selected
 * it first opens the footstep page (page 0x2e) with the four footstep values. */
// FUN_00367230
s32 evtMenuRotChangeCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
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
    case EVT_NODE_KIND_UNIT:
    case EVT_NODE_KIND_PACK_UNIT:
        if (menu->selectedField == EVT_ROT_ROW_FOOTSTEP) {
            menu->selectedField = 0;
            menu->fields.i[8] = child->payload.angle.footstepEnable;
            menu->fields.i[9] = child->payload.angle.footstepStream;
            menu->fields.i[10] = child->payload.angle.footstepPeriod;
            menu->fields.i[11] = child->payload.angle.footstepDelay;
            evtMenuPushPage(EVT_MENU_PAGE_FOOTSTEP, 0xc, 0x18, menu);
            return 0;
        }
        child->payload.angle.angle = (f32)menu->fields.i[0];
        child->payload.angle.duration = menu->value16c;
        evtRestoreDebugCameraSnapshot(menu, 1);
        break;
    default:
        K_Assert("mt_evtMain.c", 0x1aa3);
        break;
    }
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00367390
s32 evtMenuConditionCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->area = menu->clipboardArea;
    evtMenuPopPage(menu);
    return 0;
}


// Provisional name: the page identity (slot 11, the TMX sprite editor)
// FUN_00367440
s32 evtMenuSpriteCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    evtMenuSelectedChild(menu);
    evtMenuPopPage(menu);
    return 0;
}


/* Writes the window's values (menu->fields) into the child payload or the scene info according to the window kind
 * (menu->value16c): scene field numbers, PC control flag, use counter, bust-up, light block, effect create / move /
 * alpha, camera direct move, position / target, unit select, pad action, unit alpha / scale. */
// Provisional name: the walked item could not be named (the cursor index persists across R2 presses)
// FUN_003674B0
s32 evtMenuEditWindowCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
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
    case EVT_EDIT_WINDOW_BUSTUP:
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
    case EVT_EDIT_WINDOW_FIELD_NO:
        menu->sceneInfo.fieldMajor = menu->fields.i[0];
        menu->sceneInfo.fieldMinor = menu->fields.i[1];
        menu->sceneInfo.fieldArg2 = menu->fields.i[2];
        menu->sceneInfo.fieldArg3 = menu->fields.i[3];
        break;
    case EVT_EDIT_WINDOW_PC_CONTROL:
        menu->sceneInfo.pcControl = menu->fields.i[0];
        break;
    case EVT_EDIT_WINDOW_USE_COUNTER:
        menu->sceneInfo.useCounterNo = menu->fields.i[0];
        break;
    case EVT_EDIT_WINDOW_UNIT_ALPHA:
        switch (node->kind) {
        case EVT_NODE_KIND_UNIT:
        case EVT_NODE_KIND_PACK_UNIT:
            child->payload.kindUnit.half04Unit = menu->fields.i[0];
            child->payload.kindUnit.ubyte08Unit = menu->fields.i[1];
            child->payload.kindUnit.byte09Unit = menu->fields.i[2];
            break;
        }
        break;
    case EVT_EDIT_WINDOW_EFFECT_ALPHA:
        switch (node->kind) {
        case EVT_NODE_KIND_P3EFF:
            child->payload.kindP3eff.byte01P3eff = menu->fields.i[0];
            child->payload.kindP3eff.half04P3eff = menu->fields.i[1];
            child->payload.kindP3eff.ubyte02P3eff = menu->fields.i[2];
            break;
        }
        break;
    case EVT_EDIT_WINDOW_LIGHT:
        block = child->ownedBlock48;
        block->f20 = menu->fields.f[0];
        block->f24 = menu->fields.f[1];
        block->f28 = menu->fields.f[2];
        block->f00 = menu->fields.f[3];
        block->f04 = menu->fields.f[4];
        block->f08 = menu->fields.f[5];
        block->f10 = menu->fields.f[7];
        block->f14 = menu->fields.f[6];
        evtLightBurstRelease(menu->lightBurst);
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
    case EVT_EDIT_WINDOW_EFFECT_CREATE:
        switch (child->payload.kindP3eff.mode) {
        case EVT_P3EFF_CREATE:
            child->payload.kindP3eff.byte01P3eff = menu->fields.i[0];
            child->payload.kindP3eff.byte02P3eff = menu->fields.i[1];
            child->payload.kindP3eff.byte03P3eff = menu->fields.i[2];
            break;
        }
        break;
    case EVT_EDIT_WINDOW_EFFECT_MOVE:
        child->payload.kindP3eff.byte01P3eff = menu->fields.i[0];
        child->payload.kindP3eff.half02P3eff = menu->fields.i[1];
        break;
    case EVT_EDIT_WINDOW_KUBI_ROT:
        switch (node->kind) {
        case EVT_NODE_KIND_UNIT:
        case EVT_NODE_KIND_PACK_UNIT:
            switch (child->payload.kindUnit.mode) {
            case EVT_UNIT_MODE_KUBI: {
                RwV3d* outPosition;
                RwV3d* outTarget;

                outPosition = NULL;
                outTarget = NULL;
                evtMenuGetKubiWindowVectors(&outPosition, &outTarget);
                child->payload.kindUnit.float08Unit = outTarget->x;
                child->payload.kindUnit.float0cUnit = outTarget->y;
                child->payload.kindUnit.word10Unit = 0;
                break;
            }
            }
            break;
        }
        break;
    case EVT_EDIT_WINDOW_PADACT:
        child->payload.kindPadact.half04Padact = menu->fields.i[0];
        child->payload.kindPadact.half06Padact = menu->fields.i[1];
        child->payload.kindPadact.half08Padact = menu->fields.i[2];
        child->payload.kindPadact.half0aPadact = menu->fields.i[3];
        break;
    case EVT_EDIT_WINDOW_MOVE_POSITION:
        switch (node->kind) {
        case EVT_NODE_KIND_P3EFF: {
            RwV3d* position;
            RwV3d* aim;

            position = NULL;
            aim = NULL;
            evtMenuGetMovePosWindowVectors(&position, &aim);
            child->payload.kindP3eff.float04P3eff = position->x;
            child->payload.kindP3eff.float08P3eff = position->y;
            child->payload.kindP3eff.float0cP3eff = position->z;
            child->payload.kindP3eff.float10P3eff = aim->x;
            child->payload.kindP3eff.float14P3eff = aim->y;
            child->payload.kindP3eff.float18P3eff = aim->z;
            break;
        }
        case EVT_NODE_KIND_UNIT:
        case EVT_NODE_KIND_PACK_UNIT:
            switch (child->payload.kindUnit.mode) {
            case EVT_UNIT_MODE_POS_CHANGE_D: {
                RwV3d* position;
                RwV3d* aim;

                position = NULL;
                aim = NULL;
                evtMenuGetMovePosWindowVectors(&position, &aim);
                switch (child->payload.kindUnit.byte04Unit) {
                case 0:
                    child->payload.kindUnit.float08Unit = position->x;
                    child->payload.kindUnit.float0cUnit = position->y;
                    child->payload.kindUnit.float10Unit = position->z;
                    break;
                case EVT_UNIT_POS_DIRECT:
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
    case EVT_EDIT_WINDOW_CAMERA_DIRECT:
        child->payload.kindCtlCam.float08CtlCam = menu->fields.f[0];
        child->payload.kindCtlCam.float0c = menu->fields.f[1];
        child->payload.kindCtlCam.float10 = menu->fields.f[2];
        child->payload.kindCtlCam.float14 = menu->fields.f[3];
        child->payload.kindCtlCam.float18CtlCam = menu->fields.f[4];
        child->payload.kindCtlCam.float1cCtlCam = menu->fields.f[5];
        evtRestoreDebugCameraSnapshot(menu, 2);
        break;
    case EVT_EDIT_WINDOW_UNIT_PICK:
        switch (node->kind) {
        case EVT_NODE_KIND_CTL_CAM: {
            u16* table;
            s32* unused;
            u32* indexPtr;
            s32* value;

            table = NULL;
            evtMenuGetUnitPickState(&table, &unused, &indexPtr, &value);
            child->payload.kindCtlCam.half04CtlCam = table[*indexPtr];
            child->payload.kindCtlCam.half06CtlCam = *value;
            break;
        }
        }
        break;
    case EVT_EDIT_WINDOW_UNIT_SCALE:
        child->payload.kindUnit.half04Unit = menu->fields.i[0];
        child->payload.kindUnit.float08Unit = menu->fields.f[1];
        break;
    case EVT_EDIT_WINDOW_SPU_FILE:
        menu->sceneInfo.half4a = menu->fields.i[0];
        break;
    }
    evtMenuPopPage(menu);
    return 0;
}


#pragma opt_common_subs reset
/* Stores HOKANTYPE (operation: POS / BEZIER / DIRECT), MOVETYPE (SPEED / LENGTH), speed, loop, MUSI STOP and AUTO ROT
 * into the UNIT child payload (POS CHANGE D), creates the child's bezier block when BEZIER is chosen, and opens the
 * position window (page 0x1a, window 8), the bezier editor (page 0x1c) or the footstep page (0x2e). */
// FUN_00367A20
s32 evtMenuDirectMoveCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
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
    child->payload.h00364b10.operation = menu->fields.i[0];
    child->payload.h00364b10.moveType = menu->fields.i[1];
    child->payload.h00364b10.speed = menu->fields.i[2];
    child->payload.h00364b10.loop = menu->fields.i[3];
    child->payload.h00364b10.updateNode = menu->fields.i[4];
    child->payload.h00364b10.skipHeading = menu->fields.i[5];
    if (child->payload.h00364b10.operation == 1 && child->ownedPath == NULL) {
        evtChildEnsurePathBlock(child);
    }
    if (menu->selectedField == EVT_DIRECT_MOVE_ROW_FOOTSTEP && menu->fields.i[0] != 2) {
        menu->selectedField = 0;
        menu->fields.i[8] = child->payload.h00364b10.footstepEnable;
        menu->fields.i[9] = child->payload.h00364b10.footstepStream;
        menu->fields.i[10] = child->payload.h00364b10.footstepPeriod;
        menu->fields.i[11] = child->payload.h00364b10.footstepDelay;
        evtMenuPushPage(EVT_MENU_PAGE_FOOTSTEP, 0xc, 0x18, menu);
    } else if (menu->selectedField == EVT_DIRECT_MOVE_ROW_EDIT_POSITION) {
        operation = child->payload.h00364b10.operation;
        if (operation == 0) {
            source1.x = child->payload.h00364b10.position.x;
            source1.y = child->payload.h00364b10.position.y;
            source1.z = child->payload.h00364b10.position.z;
            target1.x = 0.0f;
            target1.y = 0.0f;
            target1.z = 0.0f;
            window = evtMenuOpenMovePosWindow(menu, &source1, &target1);
            menu->editWindow = window;
            evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
        } else if (operation == 1) {
            res = MT_Scene_GetRes(node->resTypeId);
            if (res != NULL) {
                evtMenuLoadPathEditor(child->ownedPath, &res->position, &res->rotation);
                evtMenuPushPage(EVT_MENU_PAGE_BEZIER_EDIT, 0xc, 0x1c, menu);
            }
        } else if (operation == 2) {
            source2.x = child->payload.h00364b10.position.x;
            source2.y = child->payload.h00364b10.position.y;
            source2.z = child->payload.h00364b10.position.z;
            target2.x = child->payload.h00364b10.secondary.x;
            target2.y = child->payload.h00364b10.secondary.y;
            target2.z = 0.0f;
            window = evtMenuOpenMovePosWindow(menu, &source2, &target2);
            menu->editWindow = window;
            evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
        }
    } else {
        evtMenuPopPage(menu);
    }
    return 0;
}


// FUN_00367CB0
s32 evtMenuBezierEditCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (child->ownedPath != NULL) {
        *child->ownedPath = gEvtMenuPath;
    }
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00367D70
s32 evtMenuIconCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00367d70.type = menu->fields.i[0];
    child->payload.h00367d70.iconNo = menu->fields.i[1];
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00367E00
s32 evtMenuKomaCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00367e00.x = menu->fields.i[0];
    child->payload.h00367e00.y = menu->fields.i[1];
    child->payload.h00367e00.refType = menu->fields.i[2];
    child->payload.h00367e00.chara = menu->fields.i[3];
    child->payload.h00367e00.face = menu->fields.i[4];
    child->payload.h00367e00.fuku = menu->fields.i[5];
    child->payload.h00367e00.syurui = menu->fields.i[6];
    child->payload.h00367e00.refNo = menu->fields.i[7];
    evtMenuPopPage(menu);
    return 0;
}


/* Stores the mode, speed and the rotation target into the UNIT child payload and opens the rotation window (page
 * 0x1a, window 12) from the EDIT ROT row. */
// FUN_00367EC0
s32 evtMenuKubiCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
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
    if (menu->selectedField == EVT_KUBI_ROW_EDIT_ROT && menu->fields.i[0] == 0) {
        if (node != NULL && (res = MT_Scene_GetRes(node->resTypeId)) != NULL &&
            child->payload.h00367ec0.byte04 == 0) {
            source.x = res->position.x;
            source.y = res->position.y;
            source.z = res->position.z;
            target.x = child->payload.h00367ec0.float08;
            target.y = child->payload.h00367ec0.float0c;
            target.z = 0.0f;
            window = evtMenuOpenKubiRotWindow(menu, &source, &target);
            menu->editWindow = window;
            evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
        }
    } else {
        evtMenuPopPage(menu);
    }
    return 0;
}


// FUN_00368020
s32 evtMenuRandomJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368020.probability0 = menu->fields.i[0];
    child->payload.h00368020.probability1 = menu->fields.i[1];
    child->payload.h00368020.probability2 = menu->fields.i[2];
    child->payload.h00368020.probability3 = menu->fields.i[3];
    child->payload.h00368020.jumpFrame0 = menu->fields.i[4];
    child->payload.h00368020.jumpFrame1 = menu->fields.i[5];
    child->payload.h00368020.jumpFrame2 = menu->fields.i[6];
    child->payload.h00368020.jumpFrame3 = menu->fields.i[7];
    evtMenuPopPage(menu);
    return 0;
}


/* Opens the bezier editor (EDIT PATH) or the resource pick page (SHUZINKOU RESID) and closes on EDIT END. */
// FUN_003680E0
s32 evtMenuCustomEventCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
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
        case EVT_NODE_KIND_C_EVENT:
            switch (child->payload.h00368b00.operation) {
            case EVT_CEVENT_HIRU_SASOI:
            case EVT_CEVENT_UWAKI_HAKKAKU:
                if (child->ownedPath == NULL) {
                    evtChildEnsurePathBlock(child);
                }
                evtMenuLoadPathEditor(child->ownedPath, &position, &rotation);
                evtMenuPushPage(EVT_MENU_PAGE_BEZIER_EDIT, 0xc, 0x1c, menu);
                break;
            }
            break;
        }
    } else if (field == 1) {
        switch (node->kind) {
        case EVT_NODE_KIND_C_EVENT:
            switch (child->payload.h00368b00.operation) {
            case EVT_CEVENT_HIRU_SASOI:
            case EVT_CEVENT_UWAKI_HAKKAKU:
            case EVT_CEVENT_HAN_DENWA:
            case EVT_CEVENT_HOLY_HOGO:
                menu->listTop = 0;
                menu->cursorRow = 0;
                menu->listResType = 3;
                evtMenuPushPage(EVT_MENU_PAGE_RESOURCE_PICK, 0x26, 0xd, menu);
                break;
            }
            break;
        }
    } else if (field == 2) {
        evtMenuPopPage(menu);
    }
    return 0;
}


// FUN_003682F0
s32 evtMenuCondJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h003682f0.jumpKaze = menu->fields.i[0];
    child->payload.h003682f0.jumpKazegimi = menu->fields.i[1];
    child->payload.h003682f0.jumpHirou = menu->fields.i[2];
    child->payload.h003682f0.jumpTuujou = menu->fields.i[3];
    child->payload.h003682f0.jumpKoutyou = menu->fields.i[4];
    child->payload.h003682f0.jumpZekkoutyou = menu->fields.i[5];
    evtMenuPopPage(menu);
    return 0;
}


// FUN_003683A0
s32 evtMenuAttachModelCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h003683a0.attachMode = menu->fields.i[0];
    child->payload.h003683a0.bankNo = menu->fields.i[1];
    child->payload.h003683a0.modelIndex = menu->fields.i[2];
    child->payload.h003683a0.attachPosId = menu->fields.i[3];
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00368440
s32 evtMenuComuLvRandomJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368440.jumpComuLv = menu->fields.i[0];
    child->payload.h00368440.jumpElse = menu->fields.i[1];
    evtMenuPopPage(menu);
    return 0;
}


// FUN_003684D0
s32 evtMenuParamUpDownCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (menu->selectedField == EVT_PARAM_UD_ROW_RES_ID) {
        menu->listTop = 0;
        menu->cursorRow = 0;
        menu->listResType = 3;
        evtMenuPushPage(EVT_MENU_PAGE_RESOURCE_PICK, 0x26, 0xd, menu);
    } else {
        child->payload.h003684d0.direction = menu->fields.i[0];
        child->payload.h003684d0.parameter = menu->fields.i[1];
        child->payload.h003684d0.amount40 = menu->fields.i[2];
        child->payload.h003684d0.amount30 = menu->fields.i[3];
        child->payload.h003684d0.amount20 = menu->fields.i[4];
        child->payload.h003684d0.amount10 = menu->fields.i[5];
        evtMenuPopPage(menu);
    }
    return 0;
}


// FUN_003685C0
s32 evtMenuCountJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h003685c0.counterNo = menu->fields.i[0];
    child->payload.h003685c0.threshold0 = menu->fields.i[1];
    child->payload.h003685c0.threshold1 = menu->fields.i[2];
    child->payload.h003685c0.threshold2 = menu->fields.i[3];
    child->payload.h003685c0.jumpFrame0 = menu->fields.i[4];
    child->payload.h003685c0.jumpFrame1 = menu->fields.i[5];
    child->payload.h003685c0.jumpFrame2 = menu->fields.i[6];
    child->payload.h003685c0.jumpFrame3 = menu->fields.i[7];
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00368680
s32 evtMenuHolidayJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368680.jumpCanPromise = menu->fields.i[0];
    child->payload.h00368680.jumpCannotPromise = menu->fields.i[1];
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00368710
s32 evtMenuFunctionCurveCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;

    node = menu->node;
    child = evtMenuSelectedChild(menu);
    switch (node->kind) {
    case EVT_NODE_KIND_CTL_CAM:
        child->payload.h00368710.curveType = menu->fields.i[0];
        break;
    default:
        break;
    }
    evtMenuPopPage(menu);
    return 0;
}


// FUN_003687B0
s32 evtMenuPresentReceiveCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h003687b0.jumpNotAccepted = menu->fields.i[0];
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00368830
s32 evtMenuFieldObjAnimCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368830.motionNo = menu->fields.i[0];
    child->payload.h00368830.loop = menu->fields.i[1];
    child->payload.h00368830.hokanNo = menu->fields.i[2];
    child->payload.h00368830.offsetNo = menu->fields.i[3];
    child->payload.h00368830.speed = menu->fields.i[4];
    evtMenuPopPage(menu);
    return 0;
}


/* Stores the four jump frames and the motion numbers into the C-EVENT child payload; the AITE RESID row opens the
 * resource pick page. */
// FUN_003688D0
s32 evtMenuPresentGiveCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (menu->selectedField == EVT_PRESENT_ROW_TARGET_RES_ID) {
        menu->listTop = 0;
        menu->cursorRow = 0;
        menu->listResType = 3;
        evtMenuPushPage(EVT_MENU_PAGE_RESOURCE_PICK, 0x26, 0xd, menu);
    } else {
        child->payload.h003688d0.jumpNoGift = menu->fields.i[0];
        child->payload.h003688d0.jumpSmallJoy = menu->fields.i[1];
        child->payload.h003688d0.jumpMidJoy = menu->fields.i[2];
        child->payload.h003688d0.jumpBigJoy = menu->fields.i[3];
        child->payload.h003688d0.recipientJoyMotionNo = menu->fields.i[5];
        child->payload.h003688d0.nextMotionNo = menu->fields.i[6];
        child->payload.h003688d0.giftType = (s16)menu->fields.i[7];
        evtMenuPopPage(menu);
    }
    return 0;
}


// Provisional name: the walked item could not be named (the cursor index persists across R2 presses)
// FUN_003689C0
s32 evtMenuDebugCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    evtMenuSelectedChild(menu);
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00368A30
s32 evtMenuCardEffectCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    if (menu->selectedField == 1) {
        menu->listTop = 0;
        menu->cursorRow = 0;
        menu->listResType = 3;
        evtMenuPushPage(EVT_MENU_PAGE_RESOURCE_PICK, 0xd, 7, menu);
    } else {
        child->payload.h00368a30.cardEffectType = menu->fields.i[0];
        child->payload.h00368a30.socialLinkId = menu->fields.i[2];
        evtMenuPopPage(menu);
    }
    return 0;
}


/* Writes the four footstep values (menu->fields.i[8..11]) into the UNIT child payload: bytes 24..27 for the direct
 * move (operation 1), bytes 18..1b for the rotation (operation 4). */
// FUN_00368B00
s32 evtMenuFootstepCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtNode* node;
  EvtNode* matched;
    EvtChildNode* child;

    node = menu->node;
    child = evtMenuSelectedChild(menu);
    switch (node->kind) {
    case EVT_NODE_KIND_UNIT:
    case EVT_NODE_KIND_PACK_UNIT:
        switch (child->payload.h00368b00.operation) {
        case EVT_UNIT_MODE_POS_CHANGE_D:
            child->payload.h00368b00.moveFootstepEnable = menu->fields.i[8];
            child->payload.h00368b00.moveFootstepStream = menu->fields.i[9];
            child->payload.h00368b00.moveFootstepPeriod = menu->fields.i[10];
            child->payload.h00368b00.moveFootstepDelay = menu->fields.i[11];
            break;
        case EVT_UNIT_MODE_ROT_CHANGE:
            child->payload.h00368b00.rotFootstepEnable = menu->fields.i[8];
            child->payload.h00368b00.rotFootstepStream = menu->fields.i[9];
            child->payload.h00368b00.rotFootstepPeriod = menu->fields.i[10];
            child->payload.h00368b00.rotFootstepDelay = menu->fields.i[11];
            break;
        }
        break;
    }
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00368C10
s32 evtMenuSpuSeCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;

    child = evtMenuSelectedChild(menu);
    child->payload.h00368c10.seType = menu->fields.i[0];
    child->payload.h00368c10.channelNo = menu->fields.i[1];
    child->payload.h00368c10.setNumber = menu->fields.i[2];
    child->payload.h00368c10.seqNumber = menu->fields.i[3];
    evtMenuPopPage(menu);
    return 0;
}


// FUN_00368CB0
s32 evtMenuMessageCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;
    s32 value;

    value = menu->value16c;
    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    child->payload.h00368cb0.recordAndLink = value;
    child->payload.h00368cb0.source = menu->fields.i[0];
    child->payload.h00368cb0.displayType = menu->fields.i[1];
    if ((child->payload.h00368cb0.recordAndLink >> 0xc & 0xf) != 0) {
        child->payload.h00368cb0.half02 = 0;
    }
    evtMenuPopPage(menu);
    return 0;
}


/* Builds the event name "E%3d_%03d" from the two numbers and, by the project row that opened the page
 * (menu->projectCursor: 0 SAVE PROJ, 1 LOAD PROJ, 2 LOAD NEW PROJ), saves the project (evtSaveScene(1, work)) or starts
 * loading the event (evtRequestLoad, the second argument of the start 0 / 1 for LOAD / LOAD NEW); closes the menu
 * (-1). */
// FUN_00368D70
s32 evtMenuEventSelectCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
  u32 mode;
  u32 majorNo;
  u32 minorNo;
  s32 state;
  s32 started;

  started = 0;
  state = menu->projectCursor;
  switch (state) {
  case 0:
  case 1:
  case 2:
    evtSetMajorNo(menu,gEvtMajorNo);
    evtSetMinorNo(menu,gEvtMinorNo);
    majorNo = evtGetMajorNo(menu);
    minorNo = evtGetMinorNo(menu);
    FUN_00523ac8(menu->eventName,"E%3d_%03d",majorNo,minorNo);
    state = menu->projectCursor;
    if (state == 0) {
      evtSaveScene(1,menu);
    }
    else if (state == 1) {
      majorNo = evtGetMajorNo(menu);
      minorNo = evtGetMinorNo(menu);
      evtRequestLoad(menu,majorNo,minorNo,0,0,evtEventViewerUpdatePlay);
    }
    else if (state == 2) {
      majorNo = evtGetMajorNo(menu);
      minorNo = evtGetMinorNo(menu);
      evtRequestLoad(menu,majorNo,minorNo,0,1,evtEventViewerUpdatePlay);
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
s32 evtMenuResourcePickCommit(s32 pageResult, s32 prevPageId, EvtEventWork* menu)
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
    if (menu->listTop + menu->cursorRow == 0) {
        resource = NULL;
    } else {
        resource = NULL;
        count = 0;
        for (type = 0; type < 0x16; type++) {
            if (menu->listResType == type) {
                resource = resrcMngGetListHead(manager, type);
                while (resource != NULL) {
                    count++;
                    if (count == menu->listTop + menu->cursorRow) {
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
    if (prevPageId == 0x17) {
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
        case EVT_FIELD_DAT:
            switch (kind) {
            case EVT_NODE_KIND_MG1:
            case EVT_NODE_KIND_MG2:
                child->payload.kindD3p.slotD3p[menu->d3pSlotIndex] = -1;
                break;
            }
            break;
        case EVT_FIELD_RESID:
            switch (kind) {
            case EVT_NODE_KIND_FIELDOBJ:
                child->payload.kindFieldobj.half02 = resourceId;
                break;
            case EVT_NODE_KIND_FIELDEFF:
                child->payload.kindFieldeff.half02 = resourceId;
                break;
            }
            break;
        case EVT_FIELD_UNIQ_PARAM:
            switch (kind) {
            case EVT_NODE_KIND_C_EVENT:
                switch (child->payload.kindCEvent.mode) {
                case EVT_CEVENT_HIRU_SASOI:
                case EVT_CEVENT_HOLY_HOGO:
                case EVT_CEVENT_HAN_DENWA:
                case EVT_CEVENT_UWAKI_HAKKAKU:
                    child->payload.kindCEvent.half04CEvent = resourceId;
                    menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                    break;
                case EVT_CEVENT_PARAM_UD:
                    child->payload.kindCEvent.half0cCEvent = resourceId;
                    menu->fields.i[6] = (u16)resourceId;
                    break;
                case EVT_CEVENT_AGERU_PRESENT:
                    if (menu->selectedField == EVT_PRESENT_ROW_TARGET_RES_ID) {
                        child->payload.kindCEvent.half0cCEvent = resourceId;
                        menu->fields.i[4] = child->payload.kindCEvent.half0cCEvent;
                    }
                    printf("ageru pre basiclist\n", fieldKind);
                    break;
                case EVT_CEVENT_CARD_EFFECT:
                    child->payload.kindCEvent.half06CEvent = resourceId;
                    menu->fields.i[1] = child->payload.kindCEvent.half06CEvent;
                    break;
                }
                break;
            }
            break;
        case EVT_FIELD_LINK:
            switch (kind) {
            case EVT_NODE_KIND_D3P:
            case EVT_NODE_KIND_EPL:
                child->payload.kindD3p.half06 = -1;
                break;
            case EVT_NODE_KIND_LIGHT:
                break;
            case EVT_NODE_KIND_BED:
                child->payload.kindBed.half02 = -1;
                break;
            }
            break;
        case EVT_FIELD_PARAM:
            switch (child->payload.kindUnit.mode) {
            case EVT_UNIT_MODE_POS_CHANGE:
                child->payload.kindUnit.half04Unit = -1;
                break;
            }
            break;
        }
    }
    evtMenuPopPage(menu);
    return 0;
}


#pragma opt_loop_invariants reset
/* Shared commit of the integer and the float page: from the project page it applies total frames / move-all-frames /
 * cut-in sequence index; from the node offset page it stores node->byte22; otherwise it writes the value (or
 * menu->value as radians for FOVY) into the child field named by menu->fieldKind for the node kind (LENG, RANGE,
 * ALPHA, STAGE value, NO of ADX_SE / ADX_BGM / D3P / FF / BED / MESSAGE / MOVIE / FADE / TIMEI / CAMERA / JUMP /
 * PACK-UNIT, the camera VOLUME slot, B_UP / P3EFF values). */
// FUN_00369320
s32 evtMenuValueCommit(s32 pageResult, s32 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;
    EvtNode* node;
    s32 kind;
    s32 value;
    f32 floatValue;

    value = menu->value16c;
    floatValue = menu->value;
    if (menu->editMode == 0) {
        switch (menu->projectCursor) {
        case EVT_PROJECT_ROW_SET_TOTAL:
            menu->limit = value + 1;
            evtMenuPopPage(menu);
            return 0;
        case EVT_PROJECT_ROW_MOVE_ALL:
            evtEditResizeTimeline(menu, value, menu->frame);
            evtEditInsertFrames(menu, menu->frame, value);
            evtEditShiftJumpFrames(menu, menu->frame, value);
            evtMenuPopPage(menu);
            return 0;
        case EVT_PROJECT_ROW_DEF_TABLE:
            evtCutinSetSequenceIndex(menu, value);
            evtStartNpcLoad(menu, evtEventViewerUpdatePlay);
            evtMenuPopPage(menu);
            evtMenuPopPage(menu);
            return 0;
        }
    } else if (menu->editMode == 1) {
        switch (prevPageId) {
        case 0xf:
            node = menu->node;
            switch (gEvtNodeOffsetParts[node->kind].parts[menu->subIndex]) {
            case EVT_OFFSET_PART_OFFSET:
            case EVT_OFFSET_PART_SLIGHT_TYPE:
            case EVT_OFFSET_PART_PATH:
                break;
            case EVT_OFFSET_PART_IDX:
                node->byte22 = value;
                break;
            }
            evtMenuPopPage(menu);
            return 0;
        }
    }
    child = evtMenuSelectedChild(menu);
    if (child == NULL) {
        return 0;
    }
    kind = menu->node->kind;
    switch (gEvtFieldKinds[kind][menu->childCursor158]) {
    case EVT_FIELD_LENG:
        child->duration = value;
        break;
    case EVT_FIELD_RANGE:
        switch (kind) {
        case EVT_NODE_KIND_QUAKE:
            child->payload.kindQuake.half00 = value;
            break;
        }
        break;
    case EVT_FIELD_ALPHA:
        switch (kind) {
        case EVT_NODE_KIND_BLUR:
            child->payload.kindBlur.half00 = value;
            break;
        case EVT_NODE_KIND_FF:
            child->payload.kindFf.half02 = value;
            break;
        case EVT_NODE_KIND_RENDERTEX:
            child->payload.kindRendertex.half02 = value;
            break;
        }
        break;
    case EVT_FIELD_UNIQ_PARAM:
        switch (kind) {
        case EVT_NODE_KIND_KEYFREE:
            child->payload.kindKeyfree.half04 = value;
            break;
        case EVT_NODE_KIND_ADX_SE:
            if (child->payload.kindAdxSe.byte02 == EVT_ADXSE_PLAY_CH0 || child->payload.kindAdxSe.byte02 == EVT_ADXSE_PLAY_CH1) {
                child->payload.kindAdxSe.half00 = value;
            } else {
                child->payload.kindAdxSe.half04 = value;
            }
            break;
        }
        break;
    case EVT_FIELD_SCALE:
        child->payload.kindStage.half02 = value;
        break;
    case EVT_FIELD_HOKAN:
        break;
    case EVT_FIELD_FOVY:
        child->payload.kindCamera.float00Camera = 0.017453292f * floatValue;
        break;
    case EVT_FIELD_NO:
        switch (kind) {
        case EVT_NODE_KIND_ADX_SE:
            child->payload.kindAdxSe.half00 = value;
            break;
        case EVT_NODE_KIND_ADX_BGM:
            child->payload.kindAdxBgm.half02 = value;
            break;
        case EVT_NODE_KIND_D3P:
        case EVT_NODE_KIND_EPL:
            child->payload.kindD3p.byte05D3p = value;
            break;
        case EVT_NODE_KIND_FF:
            child->payload.kindFf.word04 = value;
            break;
        case EVT_NODE_KIND_BED:
            child->payload.kindBed.byte04 = value;
            break;
        case EVT_NODE_KIND_MESSAGE:
            child->payload.kindMessage.half00 = value;
            break;
        case EVT_NODE_KIND_PADACT:
            break;
        case EVT_NODE_KIND_MOVIE:
            child->payload.kindMovie.half00 = value;
            break;
        case EVT_NODE_KIND_FADE:
            child->payload.kindFade.half02 = value;
            break;
        case EVT_NODE_KIND_TIMEI:
            child->payload.kindTimei.half00 = value;
            break;
        case EVT_NODE_KIND_CAMERA:
            child->payload.kindCamera.half06 = value;
            break;
        case EVT_NODE_KIND_JUMP:
            child->payload.kindJump.half00 = value;
            break;
        case EVT_NODE_KIND_PACK_UNIT:
            child->payload.kindPackUnit.byte21 = value;
            break;
        }
        break;
    case EVT_FIELD_INT:
        break;
    case EVT_FIELD_VOLUME:
        child->payload.kindCamera.half02Camera = value;
        break;
    case EVT_FIELD_PARAM:
        break;
    case EVT_FIELD_BUSTUP_PARAM:
        if (child->payload.kindBUp.mode == EVT_BUP_LOAD) {
            child->payload.kindBUp.half04BUp = value;
        } else if (child->payload.kindBUp.mode == EVT_BUP_FADEOUT) {
            child->payload.kindBUp.half04BUp = value;
        }
        break;
    case EVT_FIELD_EFFECT:
        if (child->payload.kindP3eff.mode == EVT_P3EFF_DELETE) {
            child->payload.kindP3eff.byte01P3eff = value;
        }
        break;
    }
    evtMenuPopPage(menu);
    return 0;
}


/* Stores the entered frame into the child by field kind: START (child->start = frame - node offset, then re-sorts the
 * children), END of D3P / EPL / MG1 / MG2 / BED / CTL CAM children, or the duration slot. */
// FUN_003698A0
s32 evtMenuFrameValueCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    EvtChildNode* child;
    s32 kind;

    child = evtMenuSelectedChild(menu);
    if (child != NULL) {
        kind = menu->node->kind;
        switch (gEvtFieldKinds[kind][menu->childCursor158]) {
        case EVT_FIELD_START:
            child->start = menu->value16c - menu->node->frameOffset;
            evtNodeSortChildren(menu->node);
            break;
        case EVT_FIELD_END:
            switch (kind) {
            case EVT_NODE_KIND_D3P:
            case EVT_NODE_KIND_EPL:
            case EVT_NODE_KIND_MG1:
            case EVT_NODE_KIND_MG2:
                child->payload.timing.alternateEndFrame = menu->value16c;
                break;
            case EVT_NODE_KIND_BED:
                child->payload.timing.endFrame = menu->value16c;
                break;
            case EVT_NODE_KIND_CTL_CAM:
                child->payload.timing.endFrame = menu->value16c;
                break;
            }
            break;
        case EVT_FIELD_FADE:
            child->duration = menu->value16c;
            break;
        }
        evtMenuPopPage(menu);
    }
    return 0;
}


/* edit-page opener externs */
/* Old-style on purpose (retail call shape): the definition in mt_evtMenu.c takes (menu, u16 selectedId, u32 value), but the call at
 * 0x36afd8 (inside evtMenuChildListCommit, camera kind) loads the u16 field and the s16 field as plain promoted ints in argument order and
 * moves the menu pointer last ($a1, $a2, $a0). A prototyped call hoists the s16-to-u32 conversion ahead of the u16 load
 * (measured: 2 edits). */
extern u32 evtMenuOpenUnitPickWindow();
/* Edit-page opener: pushes the edit page that matches the selected child field (menu->fieldKind). The nested switches carry the retail label order (a small switch compiles its compare chain in reverse source
 * order; empty cases such as 33 in the first inner switch and the 11/13/14/15/23/27/16/17 group are explicit), single-test `if`s are
 * a mix of `if` and one-case `switch` exactly as measured. */
/* W455 retail dispatch table maps event states 0xe, 0x15, and 0x18 to the
 * shared empty target; keep those explicit no-op cases in the source. */
// FUN_00369A20
s32 evtMenuChildListCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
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

    if (pageResult == -4) {
        if (menu->childCursor158 == 0) {
            menu->subIndex = 0;
        } else {
            menu->subIndex = 1;
        }
        evtMenuPushPage(EVT_MENU_PAGE_NODE_OFFSET, 0xc, 0x1c, menu);
        return 0;
    }
    node = menu->node;
    if (menu->cursor + menu->scroll < node->childCount) {
        if (pageResult == -2) {
            menu->fieldKind = -1;
            menu->choiceCursor = 0;
            menu->itemCount = 3;
            menu->title = "DELETE FRAME.OK? ";
            menu->itemNames = sYesNoDeleteAllNames;
            evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xb, menu);
            return 0;
        }
        if (pageResult != -3) {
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
            case EVT_FIELD_START:
                menu->value16c = child->start + node->frameOffset;
                menu->lowerBound = menu->node->frameOffset;
                menu->upperBound = menu->limit - 1;
                evtMenuPushPage(EVT_MENU_PAGE_FRAME_VALUE, 0xf, 0xa, menu);
                break;
            case EVT_FIELD_END:
                menu->lowerBound = 0;
                menu->upperBound = 0x2710;
                switch (menu->node->kind) {
                case EVT_NODE_KIND_D3P:
                case EVT_NODE_KIND_EPL:
                case EVT_NODE_KIND_MG1:
                case EVT_NODE_KIND_MG2:
                    menu->value16c = child->payload.kindD3p.half02;
                    evtMenuPushPage(EVT_MENU_PAGE_FRAME_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_BED:
                    menu->value16c = child->payload.kindBed.half00Bed;
                    evtMenuPushPage(EVT_MENU_PAGE_FRAME_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_CTL_CAM:
                    break;
                }
                break;
            case EVT_FIELD_FADE:
                menu->lowerBound = 0;
                menu->upperBound = 0x2710;
                menu->value16c = child->duration;
                evtMenuPushPage(EVT_MENU_PAGE_FRAME_VALUE, 0xf, 0xa, menu);
                break;
            case EVT_FIELD_LENG:
                menu->value16c = child->duration;
                menu->lowerBound = 0;
                menu->upperBound = 0x2710;
                if (menu->node->kind != EVT_NODE_KIND_SLIGHT || menu->node->byte22 == EVT_SLIGHT_TARGET_RESOURCE) {
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                }
                break;
            case EVT_FIELD_RANGE:
                switch (node->kind) {
                case EVT_NODE_KIND_QUAKE:
                    menu->value16c = child->payload.kindQuake.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xbb8;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                }
                break;
            case EVT_FIELD_ALPHA:
                switch (node->kind) {
                case EVT_NODE_KIND_BLUR:
                    menu->value16c = child->payload.kindBlur.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xff;
                    break;
                case EVT_NODE_KIND_FF:
                    menu->value16c = child->payload.kindFf.half02;
                    menu->lowerBound = -0xff;
                    menu->upperBound = 0xff;
                    break;
                case EVT_NODE_KIND_RENDERTEX:
                    menu->value16c = child->payload.kindRendertex.half02;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xff;
                    break;
                }
                if (menu->node->kind != EVT_NODE_KIND_RENDERTEX || child->payload.kindFade.half00 != 0) {
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                }
                break;
            case EVT_FIELD_SCALE:
                menu->value16c = child->payload.kindStage.half02;
                menu->lowerBound = -0xff;
                menu->upperBound = 0xff;
                evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                break;
            case EVT_FIELD_HOKAN:
                switch (node->kind) {
                case EVT_NODE_KIND_BLUR:
                    menu->choiceCursor = child->payload.kindBlur.half04;
                    break;
                case EVT_NODE_KIND_SLIGHT:
                    menu->choiceCursor = child->value;
                    break;
                case EVT_NODE_KIND_SFOG:
                case EVT_NODE_KIND_BLUR2:
                case EVT_NODE_KIND_MBLUR:
                case EVT_NODE_KIND_FILTER:
                case EVT_NODE_KIND_MFILTER:
                case EVT_NODE_KIND_DBLUR:
                case EVT_NODE_KIND_RBLUR:
                    menu->choiceCursor = child->payload.kindSfog.half00;
                    break;
                case EVT_NODE_KIND_TMX:
                    menu->choiceCursor = child->payload.kindTmx.byte00Tmx;
                    break;
                case EVT_NODE_KIND_RAIN:
                    menu->choiceCursor = child->payload.kindRain.half04;
                    break;
                }
                menu->itemCount = 2;
                menu->title = "HOKAN MODE   ";
                menu->itemNames = sOffOnNames;
                evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                break;
            case EVT_FIELD_SW:
                switch (node->kind) {
                case EVT_NODE_KIND_LIGHT:
                    menu->choiceCursor = child->payload.kindLight.half02;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOffOnNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_FBOKASI:
                    menu->choiceCursor = child->payload.kindFbokasi.half00;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOffOnNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_RAIN:
                    menu->choiceCursor = child->payload.kindRain.half00;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOffOnNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                }
                break;
            case EVT_FIELD_PRE:
                switch (node->kind) {
                case EVT_NODE_KIND_MG1:
                case EVT_NODE_KIND_MG2:
                    menu->choiceCursor = child->payload.kindMg1.byte01Mg1;
                    break;
                case EVT_NODE_KIND_D3P:
                case EVT_NODE_KIND_EPL:
                    menu->choiceCursor = child->payload.kindD3p.slotD3p[0];
                    break;
                }
                menu->itemCount = 2;
                menu->title = "ON/OFF MODE ";
                menu->itemNames = sOffOnNames;
                evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                break;
            case EVT_FIELD_MODE:
                switch (node->kind) {
                case EVT_NODE_KIND_FF:
                    menu->choiceCursor = child->payload.kindFf.half00;
                    menu->itemCount = 3;
                    menu->title = "TRANS MODE ";
                    menu->itemNames = sNormalAddSubNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0xd8, 0x78, menu);
                    break;
                case EVT_NODE_KIND_FADE:
                    menu->choiceCursor = child->payload.kindFade.half00;
                    menu->itemCount = 2;
                    menu->title = "FADE TYPE  ";
                    menu->itemNames = sFadeInOutNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_ADX_SE:
                    menu->choiceCursor = child->payload.kindAdxSe.byte02;
                    menu->itemCount = 4;
                    menu->title = "ADX SE MODE ";
                    menu->itemNames = sAdxSeCommandNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_ADX_BGM:
                    menu->choiceCursor = child->payload.kindAdxBgm.half00;
                    menu->itemCount = 7;
                    menu->title = "CONTROL TYPE ";
                    menu->itemNames = sAdxBgmCommandNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_UNIT:
                    menu->choiceCursor = child->payload.kindUnit.mode;
                    menu->itemCount = 0xb;
                    menu->title = "UNIT CONTROL TYPE ";
                    menu->itemNames = sUnitModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_PACK_UNIT:
                    menu->choiceCursor = child->payload.kindPackUnit.mode;
                    menu->itemCount = 0xb;
                    menu->title = "UNIT CONTROL TYPE ";
                    menu->itemNames = sUnitModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_CTL_CAM:
                    menu->choiceCursor = child->payload.kindCtlCam.byte02;
                    menu->itemCount = 2;
                    menu->title = "CAMERA CONTROL TYPE ";
                    menu->itemNames = sCtlCamModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_FIELDEFF:
                    menu->choiceCursor = child->payload.kindFieldeff.mode;
                    menu->itemCount = 1;
                    menu->title = "FIELD EFFECT MODE ";
                    menu->itemNames = gEvtFieldeffModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_B_UP:
                    menu->choiceCursor = child->payload.kindBUp.mode;
                    menu->itemCount = 4;
                    menu->title = "B-UP CONTROL SELECT";
                    menu->itemNames = sBUpModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_KOMA:
                    menu->choiceCursor = child->payload.kindKoma.byte00;
                    menu->itemCount = 3;
                    menu->title = "KOMA MODE";
                    menu->itemNames = sKomaModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_P3EFF:
                    menu->choiceCursor = child->payload.kindP3eff.mode;
                    menu->itemCount = 4;
                    menu->title = "EFFECT MODE";
                    menu->itemNames = sP3effModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_PADACT:
                    menu->choiceCursor = child->payload.kindPadact.mode;
                    menu->itemCount = 2;
                    menu->title = "PADACT TYPE";
                    menu->itemNames = sStartStopNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_SLIGHT:
                    menu->choiceCursor = child->payload.kindSlight.half0c;
                    menu->itemCount = 2;
                    menu->title = "CONFIG DRAW STOP";
                    menu->itemNames = sSlightDrawNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_TIMEI:
                    menu->choiceCursor = child->payload.kindTimei.half02;
                    menu->itemCount = 2;
                    menu->title = "TIMEI FADE DOWN/UP";
                    menu->itemNames = sDownUpNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_RENDERTEX:
                    menu->choiceCursor = child->payload.kindRendertex.half00;
                    menu->itemCount = 2;
                    menu->title = "SELECT MODE";
                    menu->itemNames = sCaptureDrawNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_BISTA:
                    menu->choiceCursor = child->payload.kindBista.half00;
                    menu->itemCount = 2;
                    menu->title = "BISTA MODE";
                    menu->itemNames = sBistaInOutNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_TMX:
                    menu->choiceCursor = child->payload.kindTmx.byte14;
                    menu->itemCount = 2;
                    menu->title = "PRIORITY";
                    menu->itemNames = sHighLowNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_D3P:
                case EVT_NODE_KIND_EPL:
                case EVT_NODE_KIND_MG1:
                case EVT_NODE_KIND_MG2:
                    menu->choiceCursor = child->payload.kindD3p.byte08D3p;
                    menu->itemCount = 2;
                    menu->title = "FADE MODE";
                    menu->itemNames = sFadeOutInNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_MOVIE:
                    menu->choiceCursor = child->payload.kindMovie.byte04;
                    menu->itemCount = 2;
                    menu->title = "END STOP MODE";
                    menu->itemNames = sNormalEndStopNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_WAIT:
                    menu->choiceCursor = child->payload.kindWait.byte00;
                    menu->itemCount = 2;
                    menu->title = "WAIT MODE SELECT";
                    menu->itemNames = sMessageFadesyncWaitNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_MESSAGE:
                    menu->choiceCursor = 0;
                    menu->itemCount = 2;
                    menu->title = "MESSAGE STOP";
                    menu->itemNames = sStopNoStopNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_KEYFREE:
                    menu->choiceCursor = 0;
                    menu->itemCount = 2;
                    menu->title = "KEYFREE SELECT  ";
                    menu->itemNames = sNoKeyfreeKeyfreeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_C_EVENT:
                    menu->choiceCursor = child->payload.kindCEvent.mode;
                    menu->itemCount = 0xe;
                    menu->title = "CUSTOM EVENT SELECT  ";
                    menu->itemNames = gEvtCEventModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_COND_ON:
                    menu->choiceCursor = child->payload.kindCondOn.byte00;
                    menu->itemCount = 6;
                    menu->title = "COND ON SELECT  ";
                    menu->itemNames = sCondOnNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_NODE_KIND_FIELDOBJ:
                    menu->choiceCursor = child->payload.kindFieldobj.mode;
                    menu->itemCount = 2;
                    menu->title = "FIELDOBJ EDIT PARAM  ";
                    menu->itemNames = gEvtFieldobjModeNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                }
                break;
            case EVT_FIELD_FOVY:
                menu->value = 57.29578f * child->payload.kindCamera.float00Camera;
                menu->minimum = 1.0f;
                menu->maximum = 180.0f;
                evtMenuPushPage(EVT_MENU_PAGE_FLOAT_VALUE, 0xf, 0xa, menu);
                break;
            case EVT_FIELD_NO:
                switch (node->kind) {
                case EVT_NODE_KIND_ADX_SE:
                    menu->value16c = child->payload.kindAdxSe.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x2710;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_ADX_BGM:
                    menu->value16c = child->payload.kindAdxBgm.half02;
                    if (child->payload.kindAdxBgm.half00 == EVT_ADXBGM_TRANS) {
                        menu->lowerBound = -1;
                    } else {
                        menu->lowerBound = 0;
                    }
                    menu->upperBound = 0xff;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_D3P:
                case EVT_NODE_KIND_EPL:
                    menu->value16c = child->payload.kindD3p.slotD3p[1];
                    menu->lowerBound = -1;
                    menu->upperBound = 0x7f;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_FF:
                    menu->value16c = child->payload.kindFf.word04;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xff;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_BED:
                    menu->value16c = child->payload.kindBed.byte04;
                    menu->lowerBound = 0;
                    menu->upperBound = 2;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_MESSAGE:
                    menu->value16c = child->payload.kindMessage.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x1f4;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_FADE:
                    menu->value16c = child->payload.kindFade.half02;
                    if (child->payload.kindFade.half00 == 0) {
                        menu->lowerBound = -1;
                    } else {
                        menu->lowerBound = 0;
                    }
                    menu->upperBound = 7;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_PADACT:
                    break;
                case EVT_NODE_KIND_MOVIE:
                    menu->value16c = child->payload.kindMovie.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0xb4;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_TIMEI:
                    menu->value16c = child->payload.kindTimei.half00;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x3c;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_UNIT:
                    menu->value16c = child->payload.kindUnit.half10Unit;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x3e7;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_CAMERA:
                    menu->value16c = child->payload.kindCamera.half06;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x3e7;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_JUMP:
                    menu->value16c = child->payload.kindJump.half00;
                    menu->lowerBound = menu->startFrame;
                    menu->upperBound = menu->limitMax;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;

                }
                break;
            case EVT_FIELD_CAMERA_PARAM:
                menu->selectedField = 0;
                evtCameraSnapshotSave(menu, 1);
                break;
            case EVT_FIELD_BUSTUP_PARAM:
                switch (child->payload.kindBUp.mode) {
                case EVT_BUP_LOAD:
                    menu->fields.i[0] = child->payload.kindBUp.half04BUp;
                    menu->fields.i[1] = child->payload.kindBUp.half06BUp;
                    menu->fields.i[2] = child->payload.kindBUp.half08BUp;
                    menu->fields.i[3] = child->payload.kindBUp.half0aBUp;
                    menu->fields.i[4] = child->payload.kindBUp.half0c;
                    menu->editWindow = evtMenuOpenBustupWindow(menu, menu->slots.parentWindow);
                    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
                    break;
                case EVT_BUP_FADEOUT:
                    break;
                case EVT_BUP_KUCHI:
                    menu->choiceCursor = 0;
                    menu->itemCount = 2;
                    menu->title = "KUCHI";
                    menu->itemNames = sKuchiMepachiOffOnNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_BUP_MEPACHI:
                    menu->choiceCursor = 0;
                    menu->itemCount = 2;
                    menu->title = "MEPACHI";
                    menu->itemNames = sKuchiMepachiOffOnNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                }
                break;
            case EVT_FIELD_EFFECT:
                switch (child->payload.kindP3eff.mode) {
                case EVT_P3EFF_CREATE:
                    menu->fields.i[0] = child->payload.kindP3eff.byte01P3eff;
                    menu->fields.i[1] = child->payload.kindP3eff.byte02P3eff;
                    menu->fields.i[2] = child->payload.kindP3eff.byte03P3eff;
                    menu->editWindow = evtMenuOpenEffectCreateWindow(menu);
                    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
                    break;
                case EVT_P3EFF_MOVE_DIRECT:
                    menu->fields.i[0] = child->payload.kindP3eff.byte01P3eff;
                    menu->fields.i[1] = child->payload.kindP3eff.half02P3eff;
                    menu->editWindow = evtMenuOpenEffectMoveWindow(menu);
                    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
                    break;
                case EVT_P3EFF_DELETE:
                    menu->value16c = child->payload.kindP3eff.byte01P3eff;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x10;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xd, 0x11, menu);
                    break;
                case EVT_P3EFF_ALPHA:
                    menu->editWindow = evtMenuOpenEffectAlphaWindow(menu, child->payload.kindP3eff.byte01P3eff, child->payload.kindP3eff.half04P3eff, child->payload.kindP3eff.ubyte02P3eff);
                    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0xa, 0x12, menu);
                    break;
                }
                break;
            case EVT_FIELD_POS:
                switch (node->kind) {
                case EVT_NODE_KIND_P3EFF:
                    if (child->payload.kindP3eff.mode == EVT_P3EFF_CREATE || child->payload.kindP3eff.mode == EVT_P3EFF_MOVE_DIRECT) {
                        position.x = child->payload.kindP3eff.float04P3eff;
                        position.y = child->payload.kindP3eff.float08P3eff;
                        position.z = child->payload.kindP3eff.float0cP3eff;
                        target3.x = child->payload.kindP3eff.float10P3eff;
                        target3.y = child->payload.kindP3eff.float14P3eff;
                        target3.z = child->payload.kindP3eff.float18P3eff;
                        menu->editWindow = evtMenuOpenMovePosWindow(menu, &position, &target3);
                        evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
                    }
                    break;
                }
                break;
            case EVT_FIELD_CAM:
                if (child->payload.kindCtlCam.byte02 == 0) {
                    if (MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY) != NULL) {
                        evtCameraSnapshotSave(menu, 2);
                        menu->fields.f[0] = child->payload.kindCtlCam.float08CtlCam;
                        menu->fields.f[1] = child->payload.kindCtlCam.float0c;
                        menu->fields.f[2] = child->payload.kindCtlCam.float10;
                        menu->fields.f[3] = child->payload.kindCtlCam.float14;
                        menu->fields.f[4] = child->payload.kindCtlCam.float18CtlCam;
                        menu->fields.f[5] = child->payload.kindCtlCam.float1cCtlCam;
                        menu->editWindow = evtMenuOpenCameraMoveWindow(menu);
                        evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
                    }
                } else if (child->payload.kindCtlCam.byte02 == 1) {
                    menu->editWindow = evtMenuOpenUnitPickWindow(menu, child->payload.kindCtlCam.uhalf04CtlCam, child->payload.kindCtlCam.half06CtlCam);
                    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
                }
                break;
            case EVT_FIELD_VOLUME:
                menu->value16c = child->payload.kindCamera.half02Camera;
                menu->lowerBound = 0;
                menu->upperBound = 0x7f;
                evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                break;
            case EVT_FIELD_LINK:
                menu->listTop = 0;
                menu->cursorRow = 0;
                menu->listResType = 8;
                evtMenuPushPage(EVT_MENU_PAGE_RESOURCE_PICK, 0xd, 7, menu);
                break;
            case EVT_FIELD_UNIQ_PARAM:
                switch (node->kind) {
                case EVT_NODE_KIND_RAN_JUMP:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindRanJump.byte00;
                    menu->fields.i[1] = child->payload.kindRanJump.byte01;
                    menu->fields.i[2] = child->payload.kindRanJump.byte02RanJump;
                    menu->fields.i[3] = child->payload.kindRanJump.byte03RanJump;
                    menu->fields.i[4] = child->payload.kindRanJump.half08;
                    menu->fields.i[5] = child->payload.kindRanJump.half0a;
                    menu->fields.i[6] = child->payload.kindRanJump.half0c;
                    menu->fields.i[7] = child->payload.kindRanJump.half0e;
                    evtMenuPushPage(EVT_MENU_PAGE_RANDOM_JUMP, 0xd, 0x12, menu);
                    break;
                case EVT_NODE_KIND_KEYFREE:
                    menu->value16c = child->payload.kindKeyfree.half04;
                    menu->lowerBound = 0;
                    menu->upperBound = 0x7f;
                    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE, 0xf, 0xa, menu);
                    break;
                case EVT_NODE_KIND_CTL_CAM:
                    if (child->payload.kindCtlCam.byte02 == 0) {
                        menu->selectedField = 0;
                        curveKind = child->payload.kindCtlCam.byte20CtlCam;
                        menu->fields.i[0] = curveKind;
                        menu->functionCurvePreview = *MT_Scene_GetEaseCurve(curveKind);
                        evtMenuPushPage(EVT_MENU_PAGE_FUNCTION_CURVE, 0xa, 0x17, menu);
                    }
                    break;
                case EVT_NODE_KIND_FIELDEFF:
                    switch (child->payload.kindFieldeff.mode) {
                    case 0:
                        menu->choiceCursor = child->payload.kindFieldeff.byte04;
                        menu->itemCount = 2;
                        menu->title = "ON/OFF MODE ";
                        menu->itemNames = sOnOffNames;
                        evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                        break;
                    }
                    break;
                case EVT_NODE_KIND_SPU_SE:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindSpuSe.byte00;
                    menu->fields.i[1] = child->payload.kindSpuSe.byte01;
                    menu->fields.i[2] = child->payload.kindSpuSe.byte02;
                    menu->fields.i[3] = child->payload.kindSpuSe.byte03;
                    evtMenuPushPage(EVT_MENU_PAGE_SPU_SE, 0xe, 0x11, menu);
                    break;
                case EVT_NODE_KIND_FIELDOBJ:
                    switch (child->payload.kindFieldobj.mode) {
                    case 0:
                        menu->choiceCursor = child->payload.kindFieldobj.byte04Fieldobj;
                        menu->itemCount = 2;
                        menu->title = "ON/OFF MODE ";
                        menu->itemNames = sOnOffNames;
                        evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                        break;
                    case 1:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindFieldobj.byte04Fieldobj;
                        menu->fields.i[1] = child->payload.kindFieldobj.byte05Fieldobj;
                        menu->fields.i[2] = child->payload.kindFieldobj.half06Fieldobj;
                        menu->fields.i[3] = child->payload.kindFieldobj.half08Fieldobj;
                        menu->fields.i[4] = child->payload.kindFieldobj.half0aFieldobj;
                        evtMenuPushPage(EVT_MENU_PAGE_FIELDOBJ_ANIM, 0xe, 0x10, menu);
                        break;
                    }
                    break;
                case EVT_NODE_KIND_PADACT:
                    switch (child->payload.kindPadact.mode) {
                    case 0:
                        menu->editWindow = evtMenuOpenPadActWindow(menu, child->payload.kindPadact.half04Padact, child->payload.kindPadact.half06Padact, child->payload.kindPadact.half08Padact, child->payload.kindPadact.half0aPadact);
                        evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
                        break;
                    case 1:
                        break;
                    }
                    break;
                case EVT_NODE_KIND_C_EVENT:
                    switch (child->payload.kindCEvent.mode) {
                    case EVT_CEVENT_HIRU_SASOI:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        evtMenuPushPage(EVT_MENU_PAGE_CUSTOM_EVENT, 0xd, 0x11, menu);
                        break;
                    case EVT_CEVENT_UWAKI_HAKKAKU:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        evtMenuPushPage(EVT_MENU_PAGE_CUSTOM_EVENT, 0xd, 0x11, menu);
                        break;
                    case EVT_CEVENT_HOLY_HOGO:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        evtMenuPushPage(EVT_MENU_PAGE_CUSTOM_EVENT, 0xd, 0x11, menu);
                        break;
                    case EVT_CEVENT_HAN_DENWA:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        evtMenuPushPage(EVT_MENU_PAGE_CUSTOM_EVENT, 0xd, 0x11, menu);
                        break;
                    case EVT_CEVENT_PARAM_UD:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.byte04CEvent;
                        menu->fields.i[1] = child->payload.kindCEvent.byte05CEvent;
                        menu->fields.i[2] = child->payload.kindCEvent.byte08CEvent;
                        menu->fields.i[3] = child->payload.kindCEvent.byte09CEvent;
                        menu->fields.i[4] = child->payload.kindCEvent.byte0aCEvent;
                        menu->fields.i[5] = child->payload.kindCEvent.byte0bCEvent;
                        menu->fields.i[6] = child->payload.kindCEvent.half0cCEvent;
                        evtMenuPushPage(EVT_MENU_PAGE_PARAM_UPDOWN, 0xd, 0x15, menu);
                        break;
                    case EVT_CEVENT_MORAU_PRESENT:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        evtMenuPushPage(EVT_MENU_PAGE_PRESENT_RECEIVE, 0xd, 0x11, menu);
                        break;
                    case EVT_CEVENT_AGERU_PRESENT:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.half04CEvent;
                        menu->fields.i[1] = child->payload.kindCEvent.half06CEvent;
                        menu->fields.i[2] = child->payload.kindCEvent.half08CEvent;
                        menu->fields.i[3] = child->payload.kindCEvent.half0aCEvent;
                        menu->fields.i[4] = child->payload.kindCEvent.half0cCEvent;
                        menu->fields.i[5] = child->payload.kindCEvent.half0eCEvent;
                        menu->fields.i[6] = child->payload.kindCEvent.half10CEvent;
                        menu->fields.i[7] = child->payload.kindCEvent.byte14CEvent;
                        evtMenuPushPage(EVT_MENU_PAGE_PRESENT_GIVE, 0xd, 0x11, menu);
                        break;
                    case EVT_CEVENT_CARD_EFFECT:
                        menu->selectedField = 0;
                        menu->fields.i[0] = child->payload.kindCEvent.byte04CEvent;
                        menu->fields.i[1] = child->payload.kindCEvent.half06CEvent;
                        menu->fields.i[2] = child->payload.kindCEvent.byte08CEvent;
                        evtMenuPushPage(EVT_MENU_PAGE_CARD_EFFECT, 0xd, 0x11, menu);
                        break;
                    }
                    break;
                case EVT_NODE_KIND_COND_JUMP:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindCondJump.half00;
                    menu->fields.i[1] = child->payload.kindCondJump.half02;
                    menu->fields.i[2] = child->payload.kindCondJump.half04;
                    menu->fields.i[3] = child->payload.kindCondJump.half06;
                    menu->fields.i[4] = child->payload.kindCondJump.half08;
                    menu->fields.i[5] = child->payload.kindCondJump.half0a;
                    evtMenuPushPage(EVT_MENU_PAGE_COND_JUMP, 0xd, 0x15, menu);
                    break;
                case EVT_NODE_KIND_COMULVJUMP:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindComulvjump.half00;
                    menu->fields.i[1] = child->payload.kindComulvjump.half02;
                    evtMenuPushPage(EVT_MENU_PAGE_COMULV_RANDOM_JUMP, 0xd, 0x15, menu);
                    break;
                case EVT_NODE_KIND_CNT_JUMP:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindCntJump.byte00;
                    menu->fields.i[1] = child->payload.kindCntJump.ubyte04;
                    menu->fields.i[2] = child->payload.kindCntJump.ubyte05;
                    menu->fields.i[3] = child->payload.kindCntJump.ubyte06;
                    menu->fields.i[4] = child->payload.kindCntJump.half08;
                    menu->fields.i[5] = child->payload.kindCntJump.half0a;
                    menu->fields.i[6] = child->payload.kindCntJump.half0c;
                    menu->fields.i[7] = child->payload.kindCntJump.half0e;
                    evtMenuPushPage(EVT_MENU_PAGE_COUNT_JUMP, 0xf, 0x10, menu);
                    break;
                case EVT_NODE_KIND_HOLY_JUMP:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindHolyJump.half00;
                    menu->fields.i[1] = child->payload.kindHolyJump.half02;
                    evtMenuPushPage(EVT_MENU_PAGE_HOLIDAY_JUMP, 0xc, 0x12, menu);
                    break;
                }
                break;
            case EVT_FIELD_RESID:
                switch (node->kind) {
                case EVT_NODE_KIND_FIELDOBJ:
                    menu->listTop = 0;
                    menu->cursorRow = 0;
                    menu->colorHandle = NULL;
                    menu->listResType = 0xa;
                    evtMenuPushPage(EVT_MENU_PAGE_RESOURCE_PICK, 0xd, 7, menu);
                    break;
                case EVT_NODE_KIND_FIELDEFF:
                    menu->listTop = 0;
                    menu->cursorRow = 0;
                    menu->packedHandle = NULL;
                    menu->listResType = 0xb;
                    evtMenuPushPage(EVT_MENU_PAGE_RESOURCE_PICK, 0xd, 7, menu);
                    break;
                }
                break;
            case EVT_FIELD_DAT:
                switch (node->kind) {
                case EVT_NODE_KIND_MG1:
                case EVT_NODE_KIND_MG2:
                    menu->d3pSlotIndex = 0;
                    evtMenuPushPage(EVT_MENU_PAGE_UNUSED_12, 0xa, 7, menu);
                    break;
                case EVT_NODE_KIND_SLIGHT:
                    block = (EvtBlock30*)child->ownedBlock48;
                    menu->lightBurst = evtLightBurstCreate(menu->node->byte22, menu->node->targetResourceId);
                    menu->fields.f[0] = block->data[8];
                    menu->fields.f[1] = block->data[9];
                    menu->fields.f[2] = block->data[10];
                    menu->fields.f[3] = block->data[0];
                    menu->fields.f[4] = block->data[1];
                    menu->fields.f[5] = block->data[2];
                    menu->fields.f[6] = block->data[5];
                    menu->fields.f[7] = block->data[4];
                    menu->fields.f[8] = block->data[6];
                    menu->value16c = EVT_EDIT_WINDOW_LIGHT;
                    menu->editWindow = evtMenuOpenLightWindow(menu);
                    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0, 0, menu);
                    break;
                case EVT_NODE_KIND_KOMA:
                    if (child->payload.kindKoma.byte00 == 0) {
                        menu->fields.i[0] = child->payload.kindKoma.half0c;
                        menu->fields.i[1] = child->payload.kindKoma.half0e;
                        menu->fields.i[2] = child->payload.kindKoma.byte10;
                        menu->fields.i[3] = child->payload.kindKoma.half04;
                        menu->fields.i[4] = child->payload.kindKoma.half06;
                        menu->fields.i[5] = child->payload.kindKoma.half08;
                        menu->fields.i[6] = child->payload.kindKoma.half0a;
                        menu->fields.i[7] = child->payload.kindKoma.byte12;
                        evtMenuPushPage(EVT_MENU_PAGE_KOMA, 0xd, 0x14, menu);
                    }
                    break;
                case EVT_NODE_KIND_SFOG:
                case EVT_NODE_KIND_BLUR2:
                case EVT_NODE_KIND_MBLUR:
                case EVT_NODE_KIND_DBLUR:
                case EVT_NODE_KIND_RBLUR:
                case EVT_NODE_KIND_HBLUR:
                case EVT_NODE_KIND_FILTER:
                case EVT_NODE_KIND_MFILTER:
                    break;
                case EVT_NODE_KIND_TMX:
                    menu->spritePageField = 0;
                    menu->node->editFlag = 1;
                    evtMenuPushPage(EVT_MENU_PAGE_SPRITE, 0, 0, menu);
                    break;
                case EVT_NODE_KIND_RAIN:
                    menu->word284 = 0;
                    menu->word288 = 0;
                    menu->word28c = 1;
                    evtMenuPushPage(EVT_MENU_PAGE_SPRITE, 0, 0, menu);
                    break;

                case EVT_NODE_KIND_FADE:
                    break;
                }
                break;
            case EVT_FIELD_MESSAGE:
                menu->fields.i[0] = child->payload.kindMessage.byte05;
                menu->value16c = child->payload.kindMessage.half00;
                menu->fields.i[1] = child->payload.kindMessage.byte06;
                menu->messagePageField = 0;
                menu->lowerBound = 0;
                menu->upperBound = evtMessageWindowRecordCount(&menu->messageWindow) - 1;
                evtMenuPushPage(EVT_MENU_PAGE_MESSAGE, 0xf, 0xa, menu);
                break;
            case EVT_FIELD_FLAG:
                menu->clipboardArea = child->area;
                evtMenuPushPage(EVT_MENU_PAGE_CONDITION, 0xf, 0xa, menu);
                break;
            case EVT_FIELD_PARAM:
                switch (child->payload.kindUnit.mode) {
                case EVT_UNIT_MODE_DISP:
                    menu->choiceCursor = child->payload.kindUnit.byte04Unit;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOnOffNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                case EVT_UNIT_MODE_MOTION_CHANGE:
                    resource = MT_Scene_GetRes(node->resTypeId);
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
                        evtMenuPushPage(EVT_MENU_PAGE_MOTION_CHANGE, 0xf, 0xa, menu);
                    }
                    break;
                case EVT_UNIT_MODE_POS_CHANGE_D:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindUnit.byte04Unit;
                    menu->fields.i[1] = child->payload.kindUnit.byte05Unit;
                    menu->fields.i[2] = child->payload.kindUnit.half06Unit;
                    menu->fields.i[3] = child->payload.kindUnit.byte14Unit;
                    menu->fields.i[4] = child->payload.kindUnit.byte15Unit;
                    menu->fields.i[5] = child->payload.kindUnit.byte16Unit;
                    evtMenuPushPage(EVT_MENU_PAGE_DIRECT_MOVE, 0xd, 0xd, menu);
                    break;
                case EVT_UNIT_MODE_POS_CHANGE:
                    evtCameraSnapshotSave(menu, 1);
                    menu->positionPageField = 0;
                    menu->value16c = child->payload.kindUnit.word04Unit;
                    evtMenuPushPage(EVT_MENU_PAGE_POS_CHANGE, 0xf, 0x19, menu);
                    break;
                case EVT_UNIT_MODE_ROT_CHANGE:
                    resource = MT_Scene_GetRes(node->resTypeId);
                    if (resource != NULL) {
                        menu->selectedField = 0;
                        evtCameraSnapshotSave(menu, 1);
                        menu->editedResource = resource;
                        menu->savedRotation = resource->rotation;
                        menu->lowerBound = 0;
                        menu->upperBound = 0x258;
                        menu->value16c = child->payload.kindUnit.half14Unit;
                        menu->fields.i[0] = child->payload.kindUnit.float04Unit;
                        menu->fields.i[1] = 0;
                        evtMenuPushPage(EVT_MENU_PAGE_ROT_CHANGE, 0xc, 0x19, menu);
                    }
                    break;
                case EVT_UNIT_MODE_SCALE_CHANGE:
                    menu->editWindow = evtMenuOpenUnitScaleWindow(menu, child->payload.kindUnit.half04Unit, child->payload.kindUnit.float08Unit);
                    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0xa, 0x12, menu);
                    break;
                case EVT_UNIT_MODE_ICON_DISP:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindUnit.byte05Unit;
                    menu->fields.i[1] = child->payload.kindUnit.byte04Unit;
                    evtMenuPushPage(EVT_MENU_PAGE_ICON, 0xc, 0x17, menu);
                    break;
                case EVT_UNIT_MODE_ALPHA_CHANGE:
                    menu->editWindow = evtMenuOpenUnitAlphaWindow(menu, child->payload.kindUnit.half04Unit, child->payload.kindUnit.ubyte08Unit, child->payload.kindUnit.byte09Unit);
                    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW, 0xa, 0x12, menu);
                    break;
                case EVT_UNIT_MODE_KUBI:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindUnit.byte04Unit;
                    menu->fields.i[1] = child->payload.kindUnit.byte05Unit;
                    evtMenuPushPage(EVT_MENU_PAGE_KUBI, 0xc, 0x17, menu);
                    break;
                case EVT_UNIT_MODE_MODEL_ATTACH:
                    menu->selectedField = 0;
                    menu->fields.i[0] = child->payload.kindUnit.byte04Unit;
                    menu->fields.i[1] = child->payload.kindUnit.byte05Unit;
                    menu->fields.i[2] = child->payload.kindUnit.byte06Unit;
                    menu->fields.i[3] = child->payload.kindUnit.word08Unit;
                    evtMenuPushPage(EVT_MENU_PAGE_ATTACH_MODEL, 0xc, 0x12, menu);
                    break;
                case EVT_UNIT_MODE_SHADOW_ONOFF:
                    menu->choiceCursor = child->payload.kindUnit.byte04Unit;
                    menu->itemCount = 2;
                    menu->title = "ON/OFF MODE ";
                    menu->itemNames = sOnOffNames;
                    evtMenuPushPage(EVT_MENU_PAGE_CHOICE, 0x12, 0xa, menu);
                    break;
                }
                break;
            case EVT_FIELD_TMX:
                menu->listTop = 0;
                menu->cursorRow = 0;
                evtMenuPushPage(EVT_MENU_PAGE_UNUSED_21, 0xf, 0xa, menu);
                break;
            }
        }
    } else if (pageResult == 1) {
        evtNodeCreateChild(node, menu->frame, menu);
    }
    return 0;
}


// FUN_0036BE10
s32 evtMenuNodeListCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
    evtMenuPushPage(EVT_MENU_PAGE_CHILD_LIST, 0xc, 3, menu);
    FUN_005225a8("enter objlist\n");
    return 0;
}


/* Applies the confirmed choice (menu->choiceCursor) according to the page that opened the list (second argument = the
 * previous page id): from the project page it runs the yes/no boxes (set start / end frame, the three
 * sceneInfo.options bits, FIELD EDIT GO: shuts the scene tasks down and starts the field editor), from the node
 * offset page it stores the apply mode in node->byte22, from the child list page it deletes the selected child (or
 * all of them) or writes the picked mode / on-off into the child payload by field... */
// FUN_0036BE60
s32 evtMenuChoiceCommit(s32 pageResult, s32 prevPageId, EvtEventWork* menu)
{
    s32 done;
    EvtChildNode* child;
    EvtNode* node;
    s32 index;
    s32 target;
    s32 frame;
    s16 value;

    done = 0;
    switch (prevPageId) {
    case 1:
        switch (menu->projectCursor) {
        case EVT_PROJECT_ROW_SET_START:
            if (menu->choiceCursor == 0) {
                frame = menu->frame;
                menu->startFrame = frame;
                if (menu->limitMax < frame) {
                    menu->limitMax = frame;
                }
                done = 1;
            } else {
                evtMenuPopPage(menu);
            }
            break;
        case EVT_PROJECT_ROW_SET_END:
            if (menu->choiceCursor == 0) {
                frame = menu->frame;
                menu->limitMax = frame;
                if (frame < menu->startFrame) {
                    menu->startFrame = frame;
                }
                done = 1;
            } else {
                evtMenuPopPage(menu);
            }
            break;
        case EVT_PROJECT_ROW_LOAD_VOICE:
            if (menu->choiceCursor == 0) {
                menu->sceneInfo.options &= ~EVT_SCENE_OPTION_VOICE_FILE_LOAD;
            } else {
                menu->sceneInfo.options |= EVT_SCENE_OPTION_VOICE_FILE_LOAD;
            }
            evtMenuPopPage(menu);
            break;
        case EVT_PROJECT_ROW_BATTLE_BLUR:
            if (menu->choiceCursor == 0) {
                menu->sceneInfo.options &= ~EVT_SCENE_OPTION_BATTLE_BLUR;
            } else {
                menu->sceneInfo.options |= EVT_SCENE_OPTION_BATTLE_BLUR;
            }
            evtMenuPopPage(menu);
            break;
        case EVT_PROJECT_ROW_MESSAGE_TYPE:
            if (menu->choiceCursor == 0) {
                menu->sceneInfo.options &= ~EVT_SCENE_OPTION_MESSAGE_TYPE;
            } else {
                menu->sceneInfo.options |= EVT_SCENE_OPTION_MESSAGE_TYPE;
            }
            evtMenuPopPage(menu);
            break;
        case EVT_PROJECT_ROW_FIELD_EDIT:
            if (menu->choiceCursor == 0 && MT_Scene_GetResManager() != NULL) {
                evtResourceBackupRestore(menu);
                evtResourceBackupFree(menu);
                MT_Scene_ClearActiveCameraRes();
                evtCutinDeleteHaitiNpcs();
                FUN_0039eb90();
                evtCustomEventDetachAllNpcModels();
                evtMenuDestroyPcModelRes();
                menu->flags |= EVT_FLAG_FIELD_EDIT_GO;
            }
            evtMenuPopPage(menu);
            break;
        }
        break;
    case 15:
        if (evtMenuGetSelectedOffsetPart(menu) == 2) {
            menu->node->byte22 = menu->choiceCursor;
            evtMenuPopPage(menu);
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
            if (menu->choiceCursor == 0) {
                evtMenuDeleteSelectedChild(menu);
            } else if (menu->choiceCursor == EVT_DELETE_CHOICE_ALL) {
                if (menu->node == NULL) {
                    K_Assert("mt_evtMain.c", 0x44c);
                }
                while (evtMenuGetSelectedChild(menu) != NULL) {
                    evtMenuDeleteSelectedChild(menu);
                }
            }
            break;
        case EVT_FIELD_HOKAN:
            switch (menu->node->kind) {
            case EVT_NODE_KIND_BLUR:
                child->payload.kindBlur.half04 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_SLIGHT:
                child->value = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_SFOG:
            case EVT_NODE_KIND_BLUR2:
            case EVT_NODE_KIND_MBLUR:
            case EVT_NODE_KIND_FILTER:
            case EVT_NODE_KIND_MFILTER:
            case EVT_NODE_KIND_DBLUR:
            case EVT_NODE_KIND_RBLUR:
            case EVT_NODE_KIND_HBLUR:
                child->payload.kindSfog.half00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_TMX:
                child->payload.kindTmx.byte00Tmx = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_RAIN:
                child->payload.kindRain.half04 = menu->choiceCursor;
                break;
            }
            break;
        case EVT_FIELD_SW:
            switch (menu->node->kind) {
            case EVT_NODE_KIND_LIGHT:
                child->payload.kindLight.half02 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_FBOKASI:
                child->payload.kindFbokasi.half00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_RAIN:
                child->payload.kindRain.half00 = menu->choiceCursor;
                break;
            }
            break;
        case EVT_FIELD_PRE:
            switch (menu->node->kind) {
            case EVT_NODE_KIND_MG1:
            case EVT_NODE_KIND_MG2:
                child->payload.kindMg1.byte01Mg1 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_D3P:
            case EVT_NODE_KIND_EPL:
                child->payload.kindD3p.byte04D3p = menu->choiceCursor;
                break;
            }
            break;
        case EVT_FIELD_BUSTUP_PARAM:
            switch (child->payload.kindBUp.mode) {
            case EVT_BUP_KUCHI:
            case EVT_BUP_MEPACHI:
                child->payload.kindBUp.byte04BUp = menu->choiceCursor;
                break;
            }
            break;
        case EVT_FIELD_PARAM:
            switch (child->payload.kindUnit.mode) {
            case EVT_UNIT_MODE_DISP:
                child->payload.kindUnit.byte04Unit = menu->choiceCursor;
                break;
            case EVT_UNIT_MODE_SHADOW_ONOFF:
                child->payload.kindUnit.byte04Unit = menu->choiceCursor;
                break;
            }
            break;
        case EVT_FIELD_UNIQ_PARAM:
            switch (menu->node->kind) {
            case EVT_NODE_KIND_FIELDOBJ:
                if (child->payload.kindFieldobj.mode == 0) {
                    child->payload.kindFieldobj.byte04Fieldobj = menu->choiceCursor;
                } else if (child->payload.kindFieldobj.mode == 1) {
                    child->payload.kindFieldobj.byte04Fieldobj = menu->choiceCursor;
                }
                break;
            case EVT_NODE_KIND_FIELDEFF:
                child->payload.kindFieldeff.byte04 = menu->choiceCursor;
                break;
            }
            break;
        case EVT_FIELD_MODE:
            switch (menu->node->kind) {
            case EVT_NODE_KIND_FF:
                child->payload.kindFf.half00 = menu->choiceCursor;
                menu->wordE4 = 0;
                break;
            case EVT_NODE_KIND_FADE:
                child->payload.kindFade.half00 = menu->choiceCursor;
                if (child->payload.kindFade.half00 == 0) {
                    child->payload.kindFade.half02 = -1;
                } else {
                    child->payload.kindFade.half02 = 0;
                }
                break;
            case EVT_NODE_KIND_ADX_SE:
                value = (s16)menu->choiceCursor;
                child->payload.kindAdxSe.byte02 = value;
                switch (child->payload.kindAdxSe.byte02) {
                case EVT_ADXSE_PLAY_CH0:
                case EVT_ADXSE_PLAY_CH1:
                    child->payload.kindAdxSe.half00 = 0;
                    break;
                case EVT_ADXSE_STOP_CH0:
                case EVT_ADXSE_STOP_CH1:
                    child->payload.kindAdxSe.half00 = 10;
                    break;
                default:
                    K_Assert("mt_evtMain.c", 0x2881);
                    break;
                }
                break;
            case EVT_NODE_KIND_ADX_BGM:
                child->payload.kindAdxBgm.half00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_PADACT:
                if (child->payload.kindPadact.mode != menu->choiceCursor) {
                    child->payload.kindPadact.word04Padact = 0;
                    child->payload.kindPadact.word08Padact = 0;
                }
                child->payload.kindPadact.mode = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_FIELDEFF:
                child->payload.kindFieldeff.mode = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_WAIT:
                child->payload.kindWait.byte00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_SLIGHT:
                child->payload.kindSlight.half0c = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_TIMEI:
                child->payload.kindTimei.half02 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_RENDERTEX:
                child->payload.kindRendertex.half00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_BISTA:
                child->payload.kindBista.half00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_MESSAGE:
                child->payload.kindMessage.byte04 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_KEYFREE:
                child->payload.kindKeyfree.byte00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_C_EVENT:
                child->payload.kindCEvent.mode = menu->choiceCursor;
                child->payload.kindCEvent.word04CEvent = 0;
                child->payload.kindCEvent.word08CEvent = 0;
                child->payload.kindCEvent.word0cCEvent = 0;
                child->payload.kindCEvent.word10CEvent = 0;
                child->payload.kindCEvent.word14CEvent = 0;
                break;
            case EVT_NODE_KIND_COND_ON:
                child->payload.kindCondOn.byte00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_FIELDOBJ:
                if (child->payload.kindFieldobj.mode != menu->choiceCursor) {
                    child->payload.kindFieldobj.word04Fieldobj = 0;
                    child->payload.kindFieldobj.word08Fieldobj = 0;
                    if (menu->choiceCursor == 1) {
                        child->payload.kindFieldobj.byte05Fieldobj = 1;
                        child->payload.kindFieldobj.half0aFieldobj = 100;
                    }
                }
                child->payload.kindFieldobj.mode = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_UNIT:
            case EVT_NODE_KIND_PACK_UNIT:
                if (child->payload.kindUnit.mode != menu->choiceCursor) {
                    child->payload.kindUnit.word04Unit = 0;
                    child->payload.kindUnit.word08Unit = 0;
                    child->payload.kindUnit.word0cUnit = 0;
                    child->payload.kindUnit.word10Unit = 0;
                    child->payload.kindUnit.word14Unit = 0;
                    child->payload.kindUnit.word18Unit = 0;
                    child->payload.kindUnit.word1cUnit = 0;
                    switch (menu->choiceCursor) {
                    case 0:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        break;
                    case EVT_UNIT_MODE_MOTION_CHANGE:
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
                    case EVT_UNIT_MODE_POS_CHANGE:
                        child->payload.kindUnit.byte04Unit = 1;
                        child->payload.kindUnit.byte05Unit = 5;
                        child->payload.kindUnit.half06Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        break;
                    case EVT_UNIT_MODE_ROT_CHANGE:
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
                    case EVT_UNIT_MODE_ICON_DISP:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        child->payload.kindUnit.word10Unit = 0;
                        break;
                    case EVT_UNIT_MODE_ALPHA_CHANGE:
                        child->payload.kindUnit.half04Unit = 0;
                        child->payload.kindUnit.byte08Unit = -1;
                        child->payload.kindUnit.byte08Unit = 0;
                        break;
                    case EVT_UNIT_MODE_KUBI:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        child->payload.kindUnit.word10Unit = 0;
                        child->payload.kindUnit.word14Unit = 0;
                        break;
                    case EVT_UNIT_MODE_MODEL_ATTACH:
                        child->payload.kindUnit.word04Unit = 0;
                        child->payload.kindUnit.word08Unit = 0;
                        child->payload.kindUnit.word0cUnit = 0;
                        break;
                    case EVT_UNIT_MODE_SCALE_CHANGE:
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
                child->payload.kindUnit.mode = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_CTL_CAM:
                if (child->payload.kindCtlCam.byte02 != menu->choiceCursor) {
                    child->payload.kindCtlCam.half00 = 30;
                    child->payload.kindCtlCam.word1cCtlCam = 0;
                    child->payload.kindCtlCam.word20CtlCam = 0;
                    switch (menu->choiceCursor) {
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
                    child->payload.kindCtlCam.byte02 = menu->choiceCursor;
                }
                break;
            case EVT_NODE_KIND_B_UP:
                child->payload.kindBUp.mode = menu->choiceCursor;
                if (child->payload.kindBUp.mode != menu->choiceCursor) {
                    child->payload.kindBUp.word04BUp = 0;
                    child->payload.kindBUp.word08BUp = 0;
                }
                break;
            case EVT_NODE_KIND_KOMA:
                child->payload.kindKoma.byte00 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_P3EFF:
                if (child->payload.kindP3eff.mode != menu->choiceCursor) {
                    child->payload.kindP3eff.byte01P3eff = 0;
                    child->payload.kindP3eff.byte02P3eff = 0;
                    child->payload.kindP3eff.byte03P3eff = 0;
                    child->payload.kindP3eff.word04P3eff = 0;
                    child->payload.kindP3eff.word08P3eff = 0;
                    child->payload.kindP3eff.word0cP3eff = 0;
                    child->payload.kindP3eff.word10P3eff = 0;
                    child->payload.kindP3eff.word14P3eff = 0;
                    child->payload.kindP3eff.word18P3eff = 0;
                    switch (menu->choiceCursor) {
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
                    case EVT_P3EFF_DELETE:
                        child->payload.kindP3eff.byte01P3eff = 0;
                        break;
                    case EVT_P3EFF_ALPHA:
                        child->payload.kindP3eff.ubyte02P3eff = 255;
                        child->payload.kindP3eff.half04P3eff = 0;
                        break;
                    }
                    child->payload.kindP3eff.mode = menu->choiceCursor;
                }
                break;
            case EVT_NODE_KIND_TMX:
                child->payload.kindTmx.byte14 = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_D3P:
            case EVT_NODE_KIND_EPL:
            case EVT_NODE_KIND_MG1:
            case EVT_NODE_KIND_MG2:
                child->payload.kindD3p.byte08D3p = menu->choiceCursor;
                break;
            case EVT_NODE_KIND_MOVIE:
                child->payload.kindMovie.byte04 = menu->choiceCursor;
                break;
            }
            break;
        default:
            K_Assert("mt_evtMain.c", 0x29c5);
            break;
        }
        evtMenuPopPage(menu);
        break;
    }
    return done != 0 ? -1 : 0;
}


/* Acts on the chosen project row (menu->projectCursor): rows 0-2 open the event-number page, 3/4 a yes/no box that sets
 * the start / end frame to the current frame, 5 and 6 the integer page (total frames, move all frames), 7 / 9 / 10 /
 * 13 the edit windows (FIELD NO, PC CONTROL, USE COUNTER NO, EVENT SPUFILE LOAD), 8 the "FIELD EDIT GO?" box, 11 the
 * cut-in table index page, 12 the debug page, 14 / 15 / 16 yes/no boxes for the sceneInfo.options bits (VOICE FILE
 * LOAD, MESSAGE TYPE, BATTLE BLUR USE). */
// FUN_0036CC30
s32 evtMenuProjectCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu)
{
  u32 window;
  u32 valid;
  u32 flag;
  u32 menuFlag;
  int count;

  switch(menu->projectCursor) {
  case 0:
  case 1:
  case EVT_PROJECT_ROW_LOAD_NEW:
    menu->word128 = 0;
    menu->word12c = 0;
    evtMenuPushPage(EVT_MENU_PAGE_EVENT_SELECT,0x13,5,menu);
    break;
  case EVT_PROJECT_ROW_SET_TOTAL:
    menu->value16c = menu->limit + -1;
    menu->lowerBound = menu->limitMax;
    menu->upperBound = 10000;
    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE,0xf,10,menu);
    break;
  case EVT_PROJECT_ROW_SET_START:
  case EVT_PROJECT_ROW_SET_END:
    menu->choiceCursor = 0;
    menu->itemCount = 2;
    menu->title = "FRAME SET.OK? ";
    menu->itemNames = sYesNoNames;
    evtMenuPushPage(EVT_MENU_PAGE_CHOICE,0x13,5,menu);
    break;
  case EVT_PROJECT_ROW_MOVE_ALL:
    menu->value16c = 0;
    menu->lowerBound = 0xffffec78;
    menu->upperBound = 5000;
    evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE,0xf,10,menu);
    break;
  case EVT_PROJECT_ROW_FIELD_NO:
    menu->value16c = EVT_EDIT_WINDOW_FIELD_NO;
    menu->fields.i[0] = menu->sceneInfo.fieldMajor;
    menu->fields.i[1] = menu->sceneInfo.fieldMinor;
    menu->fields.i[2] = (u32)menu->sceneInfo.fieldArg2;
    menu->fields.i[3] = (int)menu->sceneInfo.fieldArg3;
    window = evtMenuOpenFieldNoWindow(menu);
    menu->editWindow = window;
    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW,0xf,10,menu);
    break;
  case EVT_PROJECT_ROW_FIELD_EDIT:
    menu->choiceCursor = 0;
    menu->itemCount = 2;
    menu->title = "FIELD EDIT GO? ";
    menu->itemNames = sYesNoNames;
    evtMenuPushPage(EVT_MENU_PAGE_CHOICE,0x13,5,menu);
    break;
  case EVT_PROJECT_ROW_PC_CONTROL:
    menu->value16c = EVT_EDIT_WINDOW_PC_CONTROL;
    window = evtMenuOpenPcControlWindow(menu);
    menu->editWindow = window;
    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW,0xf,10,menu);
    break;
  case EVT_PROJECT_ROW_COUNT_INDEX:
    window = evtMenuOpenUseCounterWindow(menu);
    menu->editWindow = window;
    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW,0xf,10,menu);
    break;
  case EVT_PROJECT_ROW_DEF_TABLE:
    valid = evtCutinGetSequenceCount(menu,&count);
    if (valid == 1) {
      menu->lowerBound = 0;
      window = evtCutinGetSequenceIndex(menu);
      menu->value16c = window;
      menu->upperBound = count + -1;
      evtMenuPushPage(EVT_MENU_PAGE_INT_VALUE,0xf,10,menu);
    }
    break;
  case EVT_PROJECT_ROW_DEBUG:
    evtMenuPushPage(EVT_MENU_PAGE_DEBUG,0xc,0x12,menu);
    break;
  case EVT_PROJECT_ROW_SPU_SOUND:
    flag = 0;
    if (menu->sceneInfo.half4a != 0) {
      flag = 1;
    }
    window = evtMenuOpenSpuFileWindow(menu,flag);
    menu->editWindow = window;
    evtMenuPushPage(EVT_MENU_PAGE_EDIT_WINDOW,0xf,10,menu);
    break;
  case EVT_PROJECT_ROW_LOAD_VOICE:
    menuFlag = 0;
    if ((menu->sceneInfo.options & EVT_SCENE_OPTION_VOICE_FILE_LOAD) != 0) {
      menuFlag = 1;
    }
    menu->choiceCursor = menuFlag;
    menu->itemCount = 2;
    menu->title = "VOICE FILE LOAD?";
    menu->itemNames = sNoYesNames;
    evtMenuPushPage(EVT_MENU_PAGE_CHOICE,0x13,5,menu);
    break;
  case EVT_PROJECT_ROW_BATTLE_BLUR:
    menuFlag = 0;
    if ((menu->sceneInfo.options & EVT_SCENE_OPTION_BATTLE_BLUR) != 0) {
      menuFlag = 1;
    }
    menu->choiceCursor = menuFlag;
    menu->itemCount = 2;
    menu->title = "BATTLE BLUR USE?";
    menu->itemNames = sNoYesNames;
    evtMenuPushPage(EVT_MENU_PAGE_CHOICE,0x13,5,menu);
    break;
  case EVT_PROJECT_ROW_MESSAGE_TYPE:
    menuFlag = 0;
    if ((menu->sceneInfo.options & EVT_SCENE_OPTION_MESSAGE_TYPE) != 0) {
      menuFlag = 1;
    }
    menu->choiceCursor = menuFlag;
    menu->itemCount = 2;
    menu->title = "MESSAGE TYPE";
    menu->itemNames = sNormalGameoverNames;
    evtMenuPushPage(EVT_MENU_PAGE_CHOICE,0x13,5,menu);
    break;
  default:
    K_Assert("mt_evtMain.c", 0x2aae);
  }
  return 0;
}


/* Updates the event player's blocking-wait flags every frame and pauses / resumes the event resources when the event
 * starts / stops waiting. */
// FUN_0036D030
void evtMainUpdateWaitFlags(EvtEventWork* work)
{
    u32 flags;
    s32 active;

    if (work == NULL) {
        return;
    }

    if ((work->flags & EVT_FLAG_WAIT_MESSAGE) != 0 && evtMessageWindowIsDone(&work->messageWindow) == 1) {
        work->flags &= ~EVT_FLAG_WAIT_MESSAGE;
    }

    if ((work->flags & EVT_FLAG_NM_MESSAGE_OPEN) != 0 && (work->sceneInfo.options & EVT_SCENE_OPTION_MESSAGE_WINDOW) != 0) {
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->flags &= ~EVT_FLAG_NM_MESSAGE_OPEN;
        }
        nmMesWindowUpdateCurrentAndRelease();
    }

    if ((work->flags & EVT_FLAG_KOMA0_BUSY) != 0 && mtMiscGetKomaState(0) != 1) {
        work->flags &= ~EVT_FLAG_KOMA0_BUSY;
    }
    if ((work->flags & EVT_FLAG_KOMA1_BUSY) != 0 && mtMiscGetKomaState(1) != 1) {
        work->flags &= ~EVT_FLAG_KOMA1_BUSY;
    }
    if ((work->flags & EVT_FLAG_KOMA2_BUSY) != 0 && mtMiscGetKomaState(2) != 1) {
        work->flags &= ~EVT_FLAG_KOMA2_BUSY;
    }
    if ((work->flags & EVT_FLAG_BUSTUP_BUSY) != 0 && fclBankManagerIsBusy() == 0) {
        work->flags &= ~EVT_FLAG_BUSTUP_BUSY;
    }
    if ((work->flags & EVT_FLAG_WAIT_FADE) != 0 && H_Fade_IsFadeOutDone() == 1) {
        work->flags &= ~EVT_FLAG_WAIT_FADE;
    }
    if ((work->flags & EVT_FLAG_MOVIE_ACTIVE) != 0 && kwlnTaskExists(work->movieTask) == 0) {
        work->flags &= ~EVT_FLAG_MOVIE_ACTIVE;
        work->movieTask = 0;
    }

    flags = work->flags;
    if ((flags & EVT_FLAG_STOPPED) != 0 || (flags & EVT_FLAG_WAIT_MESSAGE) != 0 || (flags & EVT_FLAG_KOMA0_BUSY) != 0 ||
        (flags & EVT_FLAG_KOMA1_BUSY) != 0 || (flags & EVT_FLAG_KOMA2_BUSY) != 0 || (flags & EVT_FLAG_BUSTUP_BUSY) != 0 ||
        (flags & EVT_FLAG_CUSTOM_EVENT) != 0 || (flags & EVT_FLAG_WAIT_FADE) != 0 || (flags & EVT_FLAG_MOVIE_ACTIVE) != 0 ||
        (flags & EVT_FLAG_NM_MESSAGE_OPEN) != 0) {
        active = 1;
    } else {
        active = 0;
    }

    if (work->waitActive != active) {
        work->waitActive = active;
        if (active == 1) {
            evtMainSetResourcesRunning(0, work->frame, work);
        } else {
            evtMainSetResourcesRunning(1, work->frame, work);
        }
        FUN_005225a8("stop manager exec\n");
    }
}

/* Tells the menu update whether the pages below the current one stay visible (true) or only the top page runs
 * (full-screen editors). */
// Provisional name: 'DrawsStackedPages': the set of full-screen editor states read from code | runev1 run, still open: what the editor feature does is not shown in a still
// FUN_0036D320
u32 evtMenuDrawsStackedPages(EvtEventWork* work)
{
    s32 state;
    u32 result;

    state = work->state;
    if (state == EVT_MENU_PAGE_EDIT_WINDOW) {
        state = work->value16c;
        switch (state) {
        case EVT_EDIT_WINDOW_LIGHT:
        case EVT_EDIT_WINDOW_BUSTUP:
        case 1:
        case EVT_EDIT_WINDOW_EFFECT_CREATE:
        case EVT_EDIT_WINDOW_MOVE_POSITION:
        case EVT_EDIT_WINDOW_CAMERA_DIRECT:
        case EVT_EDIT_WINDOW_UNIT_PICK:
        case EVT_EDIT_WINDOW_KUBI_ROT:
        case EVT_EDIT_WINDOW_PADACT:
            return false;
        default:
            return true;
        }
    }
    else if (state == EVT_MENU_PAGE_POS_CHANGE) {
        result = false;
    }
    else if (state == EVT_MENU_PAGE_ROT_CHANGE) {
        result = false;
    }
    else if (state == EVT_MENU_PAGE_CONTROL_CAMERA) {
        result = false;
    }
    else if (state == 0x13) {
        result = false;
    }
    else if (state == EVT_MENU_PAGE_BEZIER_EDIT) {
        result = false;
    }
    else if (state == EVT_MENU_PAGE_RESOURCE_PICK) {
        result = false;
    }
    else if (state == EVT_MENU_PAGE_FUNCTION_CURVE) {
        result = false;
    }
    else {
        result = state != EVT_MENU_PAGE_FOOTSTEP;
    }
    return result;
}


/* Column shift applied to all editor pages (the child list of a control camera node is drawn six columns further
 * left). */
// Provisional name: 'PageColumnShift': the -6 shift of the CTL CAM child list | runev1 run, still open: what the editor feature does is not shown in a still
// FUN_0036D470
u32 evtMenuGetPageColumnShift(EvtEventWork* work)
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
    if (work->state == EVT_MENU_PAGE_CHILD_LIST) {
        if ((kind == EVT_NODE_KIND_D3P) || (kind == EVT_NODE_KIND_EPL) || (kind == EVT_NODE_KIND_MFILTER)) {
            return result;
        }
        if (kind == EVT_NODE_KIND_CTL_CAM) {
            result = 0xfffffffa;
        }
    }
    return result;
}


/* Waits for the field editor to close, then reloads the event and resumes the normal event update. */
// Provisional name: the walked item could not be named (the cursor index persists across R2 presses)
// FUN_0036D500
void* evtMenuUpdateFieldEditorWaitState(KwlnTask* task)
{
    EvtEventWork* work;
    u32 windowTask;
    u32 major;
    u32 minor;
    s32 wait;

    work = dds3GetProcessWorkData(task);
    windowTask = kwlnTaskExists(work->slots.windowTask);
    if (windowTask == 0) {
        wait = gEvtWindowIdleFrames;
        if (wait >= 5) {
            major = evtGetMajorNo(work);
            minor = evtGetMinorNo(work);
            evtRequestLoad(work, major, minor, 0, 0, evtEventViewerUpdatePlay);
            work->flags = work->flags & ~EVT_FLAG_FIELD_EDIT_GO;
            evtSetCameraMode(work, evtGetCameraMode(work));
            gEvtWindowIdleFrames = 0;
            return evtEventViewerUpdatePlay;
        }
        gEvtWindowIdleFrames = wait + 1;
    }
    else {
        gEvtWindowIdleFrames = 0;
    }
    return NULL;
}


/* W415: moving evtMenuPushPage before the conditional FUN_0035adb0 restored
   the retail adjacent call order and reduced nd 633 -> 630 (object 1024/1056). */
/* measured: opt_loop_invariants on makes the stack-entry address base-first (`addu $a0, $s1, $v1`); without it the function is 1 edit off. */
#pragma push
#pragma opt_loop_invariants on
/* The event task's menu state: draws and updates every editor page on the menu stack, applies page results through
 * the commit table and closes the menu back into the normal event update. */
// FUN_0036D5F0
void* evtMenuUpdateState(KwlnTask* task)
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
    evtMenuHidePanels(menu);
    evtMainFormatMemoryTotalIfPaused(menu);
    mtMiscRequestResourceAxes(menu);
    if (menu->flags & EVT_FLAG_FIELD_EDIT_GO) {
        menu->slots.windowTask = K_VPad_CreateFieldEditorTask(menu->slots.parentWindow);
        return evtMenuUpdateFieldEditorWaitState;
    }
    menu->pageRowBase = 3;
    i = 1;
    prev = 0;
    while (menu->stackDepth >= i) {
        menu->pageColumnShift = evtMenuGetPageColumnShift(menu);
        column = menu->stack[i].column + menu->pageColumnShift;
        row = menu->stack[i].row + menu->pageRowBase;
        entry = &menu->stack[i];
        if (entry->menuId >= 0x30) {
            K_Assert("mt_evtMain.c", 0x2c2d);
        }
        if (evtMenuDrawsStackedPages(menu) == 0) {
            if (menu->state == entry->menuId) {
                result = evtMenuRunPage(entry->menuId, i, column, row, menu);
            }
        } else {
            result = evtMenuRunPage(entry->menuId, i, column, row, menu);
        }
        if (menu->state == entry->menuId && entry->menuId != EVT_MENU_PAGE_NODE_OFFSET) {
            switch (entry->menuId) {
            case EVT_MENU_PAGE_NODE_LIST:
                evtMenuRunPage(EVT_MENU_PAGE_CHILD_LIST, i, menu->pageColumnShift + 0xc, menu->pageRowBase + 3, menu);
                evtMenuRunPage(EVT_MENU_PAGE_NODE_OFFSET, i, menu->pageColumnShift + 0xc, menu->pageRowBase + 0x1c, menu);
                break;
            case EVT_MENU_PAGE_CHILD_LIST:
                evtMenuRunPage(EVT_MENU_PAGE_NODE_OFFSET, i, menu->pageColumnShift + 0xc, menu->pageRowBase + 0x1c, menu);
                break;
            }
        }
        switch (result) {
        case 2:
            break;
        default:
            if (result == -1) {
                evtMenuPopPage(menu);
            } else {
                handler = gEvtMenuPageCommitHandlers[entry->menuId];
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
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_TRIANGLE) {
        switch (menu->editMode) {
        case 0:
            window = (KwlnTask*)menu->editWindow;
            if (window != NULL) {
                dds3KillProcess(window, 1);
                menu->editWindow = 0;
            }
            menu->state = EVT_MENU_PAGE_NONE;
            menu->stackDepth = 0;
            menu->editMode = menu->editMode + 1;
            menu->previousNode = NULL;
            evtMenuPushPage(EVT_MENU_PAGE_NODE_LIST, 1, 3, menu);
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
    if (menu->state == EVT_MENU_PAGE_NONE) {
        forced = 1;
    }
    if (forced != 0) {
        menu->state = EVT_MENU_PAGE_NONE;
        menu->stackDepth = 0;
        menu->editMode = 0;
        evtCameraApplySelection(menu);
        menu->prevFrame = -1;
        printf("restore objcamera\n");
        return evtEventViewerUpdatePlay;
    }
    return NULL;
}
#pragma pop


/* Loads the field scene named by the event's info block (not in play mode: the field already is). */
// FUN_0036DA10
u32 evtMainLoadEventField(EvtEventWork* work)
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
    if ((work->flags & EVT_FLAG_PLAY_MODE) != 0) {
        return 1;
    }
    if (MT_Scene_HasFieldModelFile(major, minor) == 0) {
        return 0;
    }
    MT_Scene_Load(major, minor);
    MT_Scene_SetFieldVariant(setup);
    if (alternateMinor != 0) {
        MT_Scene_SetAltMinorId(alternateMinor);
    }
    FUN_005225a8("load field majorno=%d minorno=%d\n", major, minor);
    return 1;
}


/* measured: opt_loop_invariants on makes the file-table entry address base-first (`addu $a0, $v1, $v0`); without it the function is 3 edits off. */
#pragma push
#pragma opt_loop_invariants on
/* Load state of the event viewer task: reads the PM files, builds the scene source, the field and every node, then
 * hands over to the saved update state. */
// FUN_0036DB20
void* evtEventViewerProcessSceneRead(KwlnTask* task)
{
    EvtEventWork* work;
    EvtPMReaderWork* reader;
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
        evtMainReleaseEvent(work);
        evtWorkReset(work);
        work->flags |= EVT_FLAG_STOPPED;
        work->slots.load.state = 1;
        work->savedFov = K_View_GetFov(kwlnGetMainCamera());
    case 1:
        if (work->slots.readerTask == NULL) {
            work->slots.readerTask = evtPMFileReaderCreateTaskForViewer(evtGetMajorNo(work), evtGetMinorNo(work), evtCutinGetSequenceIndex(work), work->slots.load.useAllocatedTables);
        }
        printf("evt majorno=%d minorno=%d\n", evtGetMajorNo(work), evtGetMinorNo(work));
        work->slots.load.state = 2;
    case EVT_SCENE_READ_WAIT_PM_READER:
        if (!evtPMFileReaderIsReady(work->slots.readerTask)) {
            break;
        }
        work->slots.load.state = 3;
    case EVT_SCENE_READ_CREATE_SCENE_SOURCE:
        reader = evtPMFileReaderGetWork(work->slots.readerTask);
        source = evtSceneSourceCreate();
        evtSceneSourceBind(&work->messageWindow, source, reader->tableA, reader->tableB, reader->tableC);
        if (source == NULL) {
            work->customData = NULL;
            K_Assert("mt_evtMain.c", 0x2d61);
            return NULL;
        }
        source->ownedTableA = reader->ownedTableA;
        source->ownedTableB = reader->ownedTableB;
        source->ownedTableC = reader->ownedTableC;
        source->dirA = reader->dirA;
        source->dirB = reader->dirB;
        source->dirC = reader->dirC;
        source->majorNo = reader->eventId;
        source->minorNo = reader->variantId;
        work->customData = source;
        load->state = 4;
        printf("[evtEventViewerProcessSceneRead] data create!\n");
    case EVT_SCENE_READ_LOAD_EVENT_FIELD:
        if (evtMainLoadEventField(work) == 0) {
            work->slots.load.state = 6;
        } else {
            work->slots.load.state = 5;
            printf("[evtEventViewerProcessSceneRead] scene read\n");
        }
        break;
    case EVT_SCENE_READ_WAIT_SCENE:
        if (MT_Scene_TryLoadFinish() != 0) {
            if ((work->flags & EVT_FLAG_PLAY_MODE) == 0 && work->customData->times->pcControl != 0) {
                work->slots.load.modelFileCount = 1;
            } else {
                work->slots.load.modelFileCount = 0;
            }
            work->slots.load.state = 6;
        }
        break;
    case EVT_SCENE_READ_START_PC_MODEL:
        if (work->slots.load.modelFileCount <= 0) {
            work->slots.load.state = 8;
        } else {
            sEvtPcControlModel = mdlCreateAndResolvePath(0, 2, 0);
            work->slots.load.state = 7;
        }
        break;
    case EVT_SCENE_READ_READ_PC_MODEL:
        if (mdlStreamRead(sEvtPcControlModel) == 1) {
            sEvtPcControlModelResId = MT_Scene_CreateResModelCharDefault(0, sEvtPcControlModel);
            SceneDraw_SetResVisibleChecked(sEvtPcControlModelResId, 1);
            work->slots.load.modelFileCount--;
            work->slots.load.state = 6;
        }
        break;
    case EVT_SCENE_READ_ATTACH_EQUIPMENT:
        for (res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); res != NULL; res = res->next) {
            mdlFileAttachWeaponsForPcModel(((ResrcModelNpc*)res)->mdl);
        }
        work->slots.load.state = 9;
    case EVT_SCENE_READ_BUILD_EFFECT_TABLE:
        work->effectTable = evtEffectTableCreate();
        for (index = 0; index < work->customData->fileCount; index++) {
            switch (work->customData->files[index].kind) {
            case 4:
                mtMiscAppendEntry(work->effectTable, work->customData->primary->image + work->customData->files[index].offset);
                break;
            }
        }
        evtEffectSequenceReset(work->effectTable);
        work->slots.load.state = 10;
        break;
    case EVT_SCENE_READ_WAIT_EFFECTS:
        if (evtEffectTableUpdateLoad(work->effectTable) == 0) {
            break;
        }
        work->slots.load.state = 11;
    case EVT_SCENE_READ_LOAD_NODES:
        evtLoadSceneNodes(work->customData, work);
        work->slots.load.state = 12;
    case 12:
        work->slots.load.state = 14;
        break;
    case 13:
        if (kwlnTaskExists(work->waitTask) == 1) {
            break;
        }
        work->slots.load.state = 14;
    case EVT_SCENE_READ_START_VOICE:
        if (work->sceneInfo.options & EVT_SCENE_OPTION_VOICE_FILE_LOAD) {
            work->slots.streamTask = H_Snd_CreateStreamTask(work->slots.parentWindow, (void*)2, NULL, (void*)2, evtGetMajorNo(work), evtGetMinorNo(work));
            work->slots.load.state = 15;
        } else {
            work->slots.load.state = 16;
        }
        break;
    case EVT_SCENE_READ_WAIT_STREAM:
        if (!H_Snd_StreamTaskIsFinished(work->slots.streamTask)) {
            break;
        }
        work->slots.load.state = 16;
    case EVT_SCENE_READ_FINISH:
        reader = evtPMFileReaderGetWork(work->slots.readerTask);
        work->flags &= ~EVT_FLAG_LOAD_REQUEST;
        cue = Comu_FindEventCue(evtGetMajorNo(work), evtGetMinorNo(work), evtCutinGetSequenceIndex(work));
        if (cue != -1 && cue != 0) {
            mtMiscPlayCue(cue);
        }
        if ((work->flags & EVT_FLAG_PLAY_MODE) == 0) {
            evtResourceBackupSave(work);
        }
        if (evtCutinGetSequenceCount(work, &count) == 1) {
            if (reader->subVariantId < count && reader->subVariantId >= 0) {
                evtCutinSetSequenceIndex(work, reader->subVariantId);
                evtStartNpcLoad(work, evtEventViewerUpdatePlay);
            }
        }
        return load->nextState;
    }
    return NULL;
}
#pragma pop
/* Event viewer state while a custom event task is running: waits for it and then resumes the play state. */
// FUN_0036E140
void* evtEventViewerUpdateCustomEvent(KwlnTask* task)
{
    EvtEventWork* work;
    void* next;
    u32 alive;

    work = task->workData;
    if ((work->flags & EVT_FLAG_PLAY_MODE) != 0) {
        alive = evtIsDebugKeysEnabled();
        if ((alive == 1) && ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L3) != 0)) {
            if (work->paused != 0) {
                work->paused = 0;
            }
            else {
                work->paused = 1;
            }
        }
    }
    else {
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L3) != 0) {
            if (work->paused != 0) {
                work->paused = 0;
            }
            else {
                work->paused = 1;
            }
        }
    }
    if ((work != NULL) && (work->paused != 0)) {
        evtFormatMemoryTotal(work);
    }
    alive = kwlnTaskExists(work->slots.customEventTask);
    if (alive == 0) {
        work->flags = work->flags & ~EVT_FLAG_CUSTOM_EVENT;
        work->slots.customEventTask = 0;
        next = (void*)evtEventViewerUpdatePlay;
    }
    else {
        next = NULL;
    }
    return next;
}


// FUN_0036E260
u32 evtEventViewerUpdateExit(KwlnTask* task)
{
    EvtEventWork* work;
    u32 result;

    work = task->workData;
    if (H_Fade_IsFadeOutDone() == 0) {
        FUN_005225a8("wait fade end\n");
        result = 0;
    }
    else if ((work->sceneInfo.options & EVT_SCENE_OPTION_BATTLE_BLUR) != 0 && btlFadeAllowsBattleTransition() != 1) {
        result = 0;
    }
    else {
        result = 0xffffffff;
    }
    return result;
}


/* measured: evtEventViewerUpdateNpcLoad 85 -> 2 edits with opt_dead_code off (drops opt_common_subs off and opt_loop_invariants on): evtInitNode's folded
 * `case 0x30:` stays as an unreachable block, so case 1 keeps retail's frame. The node slot is an E.5 element pointer taken at both of
 * its case-1 uses (before the test and again after the allocation call), which gives retail's base-first addu at 0x36e390/0x36e408: 2 -> 0. */
#pragma push
#pragma opt_dead_code off
/* Event viewer state that loads the cut-in sequence's extra NPC models (resource ids 900..902) one by one and then
 * continues with the saved state. */
// FUN_0036E2F0
u32 evtEventViewerUpdateNpcLoad(KwlnTask* task)
{
    EvtEventWork* work;
    EvtPollState* poll;
    u32 value;
    s32 i;
    u16 key;
    EvtNode* node;
    ResrcModelNpc* res;
    RwRGBA* color;
    u16 resId;
    EvtNode** slot;

    work = task->workData;
    poll = &work->poll;
    switch (poll->state) {
    case 0:
        evtCutinDeleteHaitiNpcs();
        poll->state = 1;
        if (MT_Scene_GetResManager() == NULL) {
            poll->state = 4;
        }
        break;
    case 1:
        for (i = 0; i < poll->count; i++) {
            key = ((i + 0x384) & 0x3ff) | 0xc00;
            slot = &poll->node[i];
            if (*slot == NULL) {
                node = evtAllocPooled(0x9c, EVT_POOL_NODE);
                if (node == NULL) {
                    node = NULL;
                } else {
                    evtInitNode(node, 1, work);
                }
                slot = &poll->node[i];
                *slot = node;
                evtLoadUnitChildren(work->customData, work, node, key);
            }
        }
        poll->state = 2;
        break;
    case EVT_NPC_LOAD_REQUEST_NEXT_MODEL:
        i = poll->index;
        if (i < poll->count) {
            key = ((i + 0x384) & 0x3ff) | 0xc00;
            value = poll->entry[i].modelId;
            if (value == 0) {
                evtNodeSetResource(poll->node[i], key, NULL);
                poll->index++;
            } else {
                poll->handle = mdlCreateAndResolvePath(poll->entry[i].modelType, value, 0);
                poll->state = 3;
            }
        } else {
            poll->state = 4;
        }
        break;
    case EVT_NPC_LOAD_READ_MODEL:
        if (mdlStreamRead(poll->handle) == 1) {
            i = poll->index;
            resId = MT_Scene_CreateResModelNpc(i + 0x384, 3, poll->handle);
            if (!resId) {
                K_Assert("mt_evtMain.c", 0x2eb7);
            }
            MT_Scene_SetResActiveById(resId, 1);
            res = (ResrcModelNpc*)MT_Scene_GetRes(resId);
            evtNpcDeactivateIfHidden(res);
            evtNodeSetResource(poll->node[i], resId, &res->base);
            color = mdlGetColor(res->mdl);
            poll->node[i]->color = *color;
            poll->index++;
            poll->state = 2;
        }
        break;
    case 4:
        poll->state = 5;
        break;
    case EVT_NPC_LOAD_FINISH:
        work->flags &= ~EVT_FLAG_LOAD_NPCS;
        return poll->nextState;
    }
    return 0;
}
#pragma opt_dead_code reset
#pragma pop


/* W367 pragma probe: opt_propagation off nd 1100 -> 1093; on nd 1100; object 1688/1696. */
#pragma opt_propagation off
extern s32 FUN_0039eee0(EvtMessageWindow* window);
extern void FUN_0039f350(EvtMessageWindow* window);
extern void mtMiscDestroyAllKomaSlots(void);
extern void fclBankManagerCloseAllAndFlush(void);
/* Per-frame play state of the event viewer task: evaluates the frame, handles pause / jump / end and advances the
 * frame counter. */
// FUN_0036E690
void* evtEventViewerUpdatePlay(KwlnTask* task)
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
    evtMenuHidePanels(work);
    if (work->flags & EVT_FLAG_EXIT) {
        return evtEventViewerUpdateExit;
    }
    if (work->flags & EVT_FLAG_LOAD_REQUEST) {
        return evtEventViewerProcessSceneRead;
    }
    if (work->flags & EVT_FLAG_LOAD_NPCS) {
        return evtEventViewerUpdateNpcLoad;
    }
    if (work->flags & EVT_FLAG_CUSTOM_EVENT) {
        return evtEventViewerUpdateCustomEvent;
    }
    evtMainFormatMemoryTotalIfPaused(work);
    if (work->frame != work->prevFrame) {
        evtMainEvaluateFrame(work->frame, work);
    }
    work->prevFrame = work->frame;
    if (work->editMode == 0 && (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L3)) {
        if (work->flags & EVT_FLAG_PLAY_MODE) {
            if (evtIsDebugKeysEnabled() == 1) {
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
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L2) {
        if (work->flags & EVT_FLAG_PLAY_MODE) {
            if (evtIsDebugKeysEnabled() == 1) {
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
    if (!(flags & EVT_FLAG_PLAY_MODE)) {
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_R2) {
            work->flags = flags | EVT_FLAG_STOPPED;
            next = (void*)evtMenuUpdateState;
        } else {
            evtMenuFlyCameraStep(work);
            if (MT_Scene_GetResManager() != NULL && (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SQUARE)) {
                evtMainToggleCameraMode(work);
            }
            if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_START) {
                flagsNow = work->flags;
                value = flagsNow & EVT_FLAG_STOPPED;
                if (value != 0 || (flagsNow & EVT_FLAG_WAIT_MESSAGE) || (flagsNow & EVT_FLAG_KOMA0_BUSY) || (flagsNow & EVT_FLAG_KOMA1_BUSY) || (flagsNow & EVT_FLAG_KOMA2_BUSY) ||
                    (flagsNow & EVT_FLAG_BUSTUP_BUSY) || (flagsNow & EVT_FLAG_CUSTOM_EVENT) || (flagsNow & EVT_FLAG_WAIT_FADE) || (flagsNow & EVT_FLAG_MOVIE_ACTIVE) ||
                    (flagsNow & EVT_FLAG_NM_MESSAGE_OPEN)) {
                    busy = 1;
                } else {
                    busy = 0;
                }
                if (busy == 1) {
                    if (value != 0) {
                        work->flags = work->flags & ~EVT_FLAG_STOPPED;
                    }
                } else {
                    work->flags = work->flags | EVT_FLAG_STOPPED;
                }
            }
            if (work->flags & EVT_FLAG_STOPPED) {
                evtMainStepFrameByPad(work);
            }
        }
    }
    evtApplySceneLightSlots(work);
    if (work->customData != NULL && FUN_0039eee0(&work->messageWindow) != 0) {
        evtMessageWindowUpdate(&work->messageWindow);
    }
    evtMainUpdateWaitFlags(work);
    if ((work->flags & EVT_FLAG_PLAY_MODE) && evtIsDebugKeysEnabled() == 1 && (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_L1) &&
        (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_R1)) {
        if (work->sceneInfo.options & EVT_SCENE_OPTION_BATTLE_BLUR) {
            btlFadeCreateTask(1);
        }
        work->flags = work->flags | EVT_FLAG_EXIT;
        return NULL;
    }
    if (((evtGetMajorNo(work) == EVT_MAJOR_GAME_OVER && evtGetMinorNo(work) == 1) || (evtGetMajorNo(work) == EVT_MAJOR_GAME_OVER && evtGetMinorNo(work) == 5)) &&
        work->frame > 0x1e && (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_START)) {
        H_Snd_StopBgm();
        if (work->sceneInfo.options & EVT_SCENE_OPTION_BATTLE_BLUR) {
            btlFadeCreateTask(1);
        }
        work->flags = work->flags | EVT_FLAG_EXIT;
        return NULL;
    }
    busy = work->flags & EVT_FLAG_PLAY_MODE;
    if (busy != 0 && work->frame >= work->limitMax) {
        if (work->sceneInfo.options & EVT_SCENE_OPTION_BATTLE_BLUR) {
            btlFadeCreateTask(1);
        }
        work->flags = work->flags | EVT_FLAG_EXIT;
        return NULL;
    }
    frame = work->frame;
    if (work->waitActive == 0) {
        if (frame >= work->limitMax) {
            if (busy == 0) {
                work->flags = work->flags ^ EVT_FLAG_STOPPED;
            }
        } else {
            frame += 1;
        }
    }
    if (work->jumpPending != 0) {
        frame = work->jumpFrame;
        work->jumpPending = 0;
    }
    work->frame = frame;
    if (next == (void*)evtMenuUpdateState) {
        work->state = EVT_MENU_PAGE_NONE;
        work->stackDepth = 0;
        work->editMode = 0;
        evtCameraEnterEditor(work);
        evtMenuPushPage(EVT_MENU_PAGE_PROJECT, 2, 2, work);
        if (work->customData != NULL && FUN_0039eee0(&work->messageWindow) != 0) {
            FUN_0039f350(&work->messageWindow);
        }
        mtMiscDestroyAllKomaSlots();
        fclBankManagerCloseAllAndFlush();
        H_Snd_StopBgm();
        if (work->fadeActive == 1) {
            H_Fade_Clear();
            work->fadeActive = 0;
        }
        evtSetCameraMode(work, EVT_CAMERA_MODE_SECONDARY);
    }
    return next;
}


#pragma opt_propagation reset
// FUN_0036ED30
void* evtEventViewerUpdateSetup(KwlnTask* task)
{
    EvtEventWork* work;
    RwCamera* camera;

    work = task->workData;
    datClearFlag(FLG_EXAM_SCORE_CREDIT);
    mtMiscCreateFrameVarTask(work->slots.parentWindow);
    mtMiscCreateEventDrawTasks(task);
    camera = kwlnGetMainCamera();
    K_View_SetFov(camera, 35.0f);
    K_Scene_SetShouldSortNpcs(1);
    evtSetCameraMode(work, EVT_CAMERA_MODE_PRIMARY);
    return evtEventViewerUpdatePlay;
}


// FUN_0036EDD0
void* evtEventViewerUpdateWaitLoad(KwlnTask* task)
{
    EvtEventWork* work;

    work = dds3GetProcessWorkData(task);
    if ((work->flags & EVT_FLAG_LOAD_REQUEST) != 0) {
        return evtEventViewerProcessSceneRead;
    }
    FUN_005225a8("(polygon movie start!! zikki load&datset complete)\n");
    return evtEventViewerUpdateSetup;
}


/* First update of the event viewer task: reads the loaded event's numbers, sets play mode and starts the scene load. */
// FUN_0036EE30
void* evtEventViewerUpdateStart(KwlnTask* task)
{
    EvtEventWork* work;
    u32 major;
    u32 startMajor;

    work = dds3GetProcessWorkData(task);
    evtEventViewerBeginSession(work);
    if (work->slots.readerTask == NULL) {
        K_Assert("mt_evtMain.c", 0x306f);
    }
    {
        EvtPMReaderWork* record;

        record = evtPMFileReaderGetWork(work->slots.readerTask);
        evtSetMajorNo(work, record->eventId);
        evtSetMinorNo(work, record->variantId);
        evtCutinSetSequenceIndex(work, record->subVariantId);
    }
    major = evtGetMajorNo(work);
    FUN_00523ac8(work->eventName, "E%3d_%03d", major, evtGetMinorNo(work));
    major = evtGetMajorNo(work);
    FUN_005225a8("(zikki playmode process1)majorno = %d minarno = %d\n", major, evtGetMinorNo(work));
    work->flags = 0;
    work->paused = 0;
    work->flags = work->flags | EVT_FLAG_PLAY_MODE;
    startMajor = evtGetMajorNo(work);
    evtRequestLoad(work, startMajor, evtGetMinorNo(work), evtCutinGetSequenceIndex(work), 0, evtEventViewerUpdateWaitLoad);
    return evtEventViewerUpdateWaitLoad;
}


// Provisional name: the walked item could not be named (the cursor index persists across R2 presses)
// FUN_0036EFB0
void evtMenuDestroyPcModelRes(void)
{
    Resrc* res;

    res = MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
    if (res != NULL) {
        mdlDestroy(((ResrcModelChar*)res)->mdl);
        MT_Scene_DestroyRes(res->resTypeId);
    }
}


/* Releases everything the current event loaded: sounds, tasks, resources, nodes and the scene source. */
// FUN_0036F000
void evtMainReleaseEvent(EvtEventWork* work)
{
    EvtNode* node;
    Resrc* res;

    fclBankManagerCloseAllAndFlush();
    mtMiscEventReleaseNoop();
    H_Pad_StopRumble();
    MT_Scene_StopShake();
    mtMiscDestroyAllKomaSlots();
    sceneLightSlotsReset();

    if (work->customData != NULL && evtMessageWindowIsOpen(&work->messageWindow) != 0) {
        evtMessageWindowResetTyped(&work->messageWindow);
    }

    evtClearQueuedSounds(work);
    if ((work->flags & EVT_FLAG_PLAY_MODE) == 0) {
        H_Snd_StopBgm();
    }
    if (work->movieTask != 0) {
        kwlnTaskDestroyWithHierarchy(work->movieTask);
        work->movieTask = 0;
    }

    if (work == NULL) {
        K_Assert("mt_evtMain.c", 0x167);
    }
    evtCustomEventReleaseRes();
    evtEffectTableRelease(work->effectTable);
    work->effectTable = NULL;

    if ((work->flags & EVT_FLAG_PLAY_MODE) == 0) {
        res = (Resrc*)MT_Scene_GetRes(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELCHAR));
        if (res != NULL) {
            mdlDestroy(((ResrcModelChar*)res)->mdl);
            MT_Scene_DestroyRes(res->resTypeId);
        }
        evtResourceBackupFree(work);
        MT_Scene_Destroy();
        FUN_005225a8("free stage\n");
    }

    if ((work->flags & EVT_FLAG_PLAY_MODE) == 0 && work->fadeActive == 1) {
        H_Fade_Clear();
        work->fadeActive = 0;
        FUN_005225a8("fade clear \n");
    }

    dds3NoopHook1();
    dds3NoopHook2();
    dds3NoopHook3();
    dds3NoopHook4();

    while (work->nodeList != NULL) {
        node = work->nodeList;
        while (node->childHead != NULL) {
            evtNodeDeleteChild(node, node->childHead);
        }
        evtWorkUnlinkNode(node, work);
        evtFreePooled(node, EVT_POOL_NODE, 0x9c);
    }

    if (work->customData != NULL) {
        evtSceneSourceRelease(work->customData, &work->messageWindow);
        work->customData = NULL;
    }
    if (work->slots.customEventTask != 0 && kwlnTaskExists(work->slots.customEventTask) == 1) {
        kwlnTaskDestroyWithHierarchy(work->slots.customEventTask);
        work->slots.customEventTask = 0;
    }
}


/* Destroy callback of the event viewer task: releases the event, the file reader task and the work block. */
// FUN_0036F260
void evtEventViewerDestroyTask(KwlnTask* task)
{
    EvtEventWork* work;
    s8 slot;

    work = dds3GetProcessWorkData(task);
    evtMainReleaseEvent(work);
    if ((work->flags & EVT_FLAG_PLAY_MODE) == 0) {
        evtChildTemplateFree();
    }
    MT_Scene_ClearActiveCameraRes();
    if ((work->flags & EVT_FLAG_PLAY_MODE) != 0) {
        slot = work->sceneInfo.useCounterNo;
        if (('\0' < slot) && (slot < '\t')) {
            datIncrementEventCounter(slot + -1);
        }
    }
    if (((work->flags & EVT_FLAG_PLAY_MODE) == 0) && (work->slots.readerTask != NULL)) {
        kwlnTaskDestroyWithHierarchy(work->slots.readerTask);
        work->slots.readerTask = NULL;
    }
    K_Scene_SetShouldSortNpcs(0);
    evtMenuViewerTeardownNoop(work);
    datClearFlag(FLG_EVENT_PLAYING);
    fclBankManagerCloseAllAndFlush();
    evtFreePooled((void*)work->type, EVT_POOL_WORK, 0x990);
    evtSlotTableIdle();
    FUN_005225a8("evt Shutdown\n");
}


// FUN_0036F370
void evtEventViewerBeginSession(EvtEventWork* work)
{
    work->slots.allocBaseline = gRwAllocatedBytes;
    evtMenuCreatePanels(work);
    evtMenuClearSlots();
    datSetFlagOn(FLG_EVENT_PLAYING);
}


// FUN_0036F3B0
KwlnTask* evtEventViewerCreateTask(KwlnTask* parent, KwlnTask* readerTask)
{
    EvtEventWork* work;
    KwlnTask* mainTask;

    work = evtAllocPooled(0x990, EVT_POOL_WORK);
    if (work == NULL) {
        K_Assert("mt_evtMain.c", 0x31aa);
    }
    memset(work, 0, 0x990);
    work->type = (u32)work;
    evtMainResetKeyfree();
    evtMainSetKeyfree(0);
    mainTask = kwlnTaskCreate(parent, "(ZikkiPlayMode)EventViewer", KWLN_PRIO_EVENT_VIEWER, evtEventViewerUpdateStart, evtEventViewerDestroyTask, work);
    work->slots.parentWindow = mainTask;
    work->slots.readerTask = readerTask;
    return mainTask;
}


// FUN_0036f480


u32 evtMainIsKeyfreeSet(void)



{

  return gEvtKeyfreeActive != 0;

}


// FUN_0036F490
void evtMainSetKeyfree(int enabled)
{
    if (enabled == 1) {
        gEvtKeyfreeActive = 1;
    }
    else {
        gEvtKeyfreeActive = 0;
    }
}



// FUN_0036f4c0


u32 evtMainGetKeyfreeStartPos(void)



{

  return gEvtKeyfreeStartPos;

}


// FUN_0036F4D0


void evtMainResetKeyfree(void)



{

  memset(&gEvtKeyfreeActive,0,8);

  return;

}

