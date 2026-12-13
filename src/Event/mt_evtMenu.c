#include "Kosaka/k_assert.h"
#include "Kosaka/k_lbox.h"
#include "include_asm.h"
#include "temporary.h"
#include "Event/mt_evtMenu.h"
#include "Event/mt_evtCutin.h"
#include "Event/mt_evtMiscTwinTypes.h"
#include "Event/mt_evtMain.h"
#include "Event/mt_evtMisc.h"
#include "dds3Process.h"
#include "h_pad.h"
#include "Scene/mt_scene.h"
#include "Scene/mt_sceneFunc.h"
#include "Graphics/Model/mdlManager.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kernel/Kwln/kwln.h"
#include "Graphics/Model/mdlEffect.h"
#include "Event/mt_evtIds.h"
#include "Event/mt_evtMenuIds.h"
#include "Scene/resrcManager.h"
/* The effect-preview start (mt_misc.c: work, two page values) stays unprototyped here: retail rereads both page values for the call, which a
 * prototyped call does not (measured: 20 edit instructions in evtMenuEditWindowPage with the prototype). */
void mtMiscRequestDebugQuad();
/* Value slots of an edit window (the debug box): integer and float entries. */
/* The position and target the camera pages store with SELECT and restore with START. */
extern RwV3d gEvtSavedPosition;
extern RwV3d gEvtSavedTarget;

typedef int (*code)(...);
typedef u8 bool;
typedef u32 undefined3;
typedef struct {
  u8 _pad_d8[0xd8];
  int menuId;
  u32 _pad_dc;
  u32 menuArg;
  u8 _pad_e4[0x860];
  u32 panelHandles[7];
} EvtMenuState;

u32 FUN_001005b0(f32 scale, KwlnTask* parent, RwV2d position, EvtMenuIconDesc* desc, u32 color);

u32 evtCutinGetSequencePair(EvtEventWork* work, s32 subIndex, u32* outFirst, u32* outSecond);
extern const char* gEvtOffsetPageLabels[];
extern const char* gEvtOffsetModeLabels[];
extern s8 gEvtOffsetPageAdvance[4];
static const s8 sLabelPartWidth[30] = {6, 5, 6, 6, 6, 6, 6, 7, 5, 5, 12, 4, 11, 4, 12, 5, 4, 9, 9, 12, 10, 5, 13, 12, 5, 10, 5, 6, 14, 11};
EvtMenuLabelRow gEvtMenuLabelRows[51] = {
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_PARAM, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_FOVY, EVT_FIELD_FLAG, EVT_FIELD_NO, 0, 0, 0, 0}, 0, 0},
    {7, {EVT_FIELD_START, EVT_FIELD_END, EVT_FIELD_LINK, EVT_FIELD_NO, EVT_FIELD_FADE, EVT_FIELD_PRE, EVT_FIELD_MODE, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MESSAGE, EVT_FIELD_FLAG, EVT_FIELD_MODE, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_NO, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_NO, EVT_FIELD_LENG, 0, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_LENG, EVT_FIELD_RANGE, 0, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_ALPHA, EVT_FIELD_SCALE, EVT_FIELD_HOKAN, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_LENG, EVT_FIELD_LINK, EVT_FIELD_SW, 0, 0, 0, 0}, 0, 0},
    {5, {EVT_FIELD_START, EVT_FIELD_LENG, EVT_FIELD_DAT, EVT_FIELD_HOKAN, EVT_FIELD_FLAG, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, 0, 0, 0, 0, 0}, 0, 0},
    {6, {EVT_FIELD_START, EVT_FIELD_LENG, EVT_FIELD_NO, EVT_FIELD_ALPHA, EVT_FIELD_MODE, EVT_FIELD_FLAG, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, 0, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, EVT_FIELD_TMX, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, EVT_FIELD_TMX, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {5, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, EVT_FIELD_TMX, EVT_FIELD_FLAG, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_END, EVT_FIELD_LINK, EVT_FIELD_NO, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_NO, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {5, {EVT_FIELD_START, EVT_FIELD_END, EVT_FIELD_FADE, EVT_FIELD_DAT, EVT_FIELD_PRE, 12, 0, 0}, 0, 0},
    {6, {EVT_FIELD_START, EVT_FIELD_END, EVT_FIELD_FADE, EVT_FIELD_DAT, EVT_FIELD_PRE, EVT_FIELD_MODE, 0, 0}, 0, 0},
    {2, {EVT_FIELD_START, EVT_FIELD_SW, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, EVT_FIELD_TMX, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, EVT_FIELD_MODE, 0, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, 0, 0, 0, 0, 0}, 0, 0},
    {7, {EVT_FIELD_START, EVT_FIELD_END, EVT_FIELD_LINK, EVT_FIELD_NO, EVT_FIELD_FADE, EVT_FIELD_PRE, EVT_FIELD_MODE, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_DAT, EVT_FIELD_HOKAN, 0, 0, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_UNIQ_PARAM, 0, 0, 0, 0, 0}, 0, 0},
    {2, {EVT_FIELD_START, EVT_FIELD_NO, 0, 0, 0, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_NO, EVT_FIELD_MODE, 0, 0, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_ALPHA, 0, 0, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_LENG, EVT_FIELD_MODE, 0, 0, 0, 0, 0}, 0, 0},
    {6, {EVT_FIELD_START, EVT_FIELD_LENG, EVT_FIELD_MODE, EVT_FIELD_CAM, EVT_FIELD_FLAG, EVT_FIELD_UNIQ_PARAM, 0, 0}, 0, 0},
    {2, {EVT_FIELD_START, EVT_FIELD_MODE, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_BUSTUP_PARAM, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_DAT, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {5, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_EFFECT, EVT_FIELD_POS, EVT_FIELD_FLAG, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_NO, EVT_FIELD_FLAG, 0, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_UNIQ_PARAM, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {2, {EVT_FIELD_START, EVT_FIELD_UNIQ_PARAM, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_UNIQ_PARAM, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {2, {EVT_FIELD_START, EVT_FIELD_UNIQ_PARAM, 0, 0, 0, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_FLAG, 0, 0, 0, 0, 0}, 0, 0},
    {2, {EVT_FIELD_START, EVT_FIELD_UNIQ_PARAM, 0, 0, 0, 0, 0, 0}, 0, 0},
    {2, {EVT_FIELD_START, EVT_FIELD_UNIQ_PARAM, 0, 0, 0, 0, 0, 0}, 0, 0},
    {2, {EVT_FIELD_START, EVT_FIELD_UNIQ_PARAM, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_RESID, EVT_FIELD_MODE, EVT_FIELD_UNIQ_PARAM, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_MODE, EVT_FIELD_PARAM, EVT_FIELD_FLAG, 0, 0, 0, 0}, 0, 0},
    {4, {EVT_FIELD_START, EVT_FIELD_RESID, EVT_FIELD_MODE, EVT_FIELD_UNIQ_PARAM, 0, 0, 0, 0}, 0, 0},
    {3, {EVT_FIELD_START, EVT_FIELD_UNIQ_PARAM, EVT_FIELD_FLAG, 0, 0, 0, 0, 0}, 0, 0},
};
static const char* const sAdxBgmRowNames[7] = {
    "PLAY", "FADEIN", "FADEOUT",
    "TRANS", "VOLDOWN", "VOLUP",
    "ALLSTOP"
};
static const char* const sUnitRowNames[11] = {
    "DISP", "POS CHG D", "MOT CHG",
    "POS CHG", "ROT CHG", "ICON DISP",
    "KUBI", "ATTACH", "ALPHA",
    "SHADOW", "SCALE CHG"
};
static const char* sFadeRowNames[2] = {
    "FADE IN", "FADE OUT"
};
EvtMenuLabelRow gEvtNodeOffsetParts[51] = {
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {EVT_OFFSET_PART_PATH, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {EVT_OFFSET_PART_OFFSET, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {EVT_OFFSET_PART_SLIGHT_TYPE, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {EVT_OFFSET_PART_PATH, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {EVT_OFFSET_PART_PATH, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {1, 0, 2, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {EVT_OFFSET_PART_IDX, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
};
extern code gEvtMenuPageUpdateHandlers[];
typedef struct EvtMenuClampWork {
  u8 pad_000[0xd4];
  s32 state;
  u8 pad_0d8[0xac];
  f32 value;
  f32 minimum;
  f32 maximum;
} EvtMenuClampWork;
extern RwRGBA sEvtResPickModelFlashColor;
extern RwRGBA sEvtResPickEffectFlashColor;
extern u8 sNullText[5];
extern s32 gEvtBezierPointCursor;
/* The event menu's resource picker (evtMenuOpenUnitPickWindow): its list-box window, the value field of that window, the resource ids it lists
 * (up to 0x1e, from resource lists 3 and 1), how many there are and which one is selected. */
static KwlnTask* sResPickWindow;
static s32* sResPickValueField;
static u32 sResPickSelected;
static s32 sResPickCount;
extern RwV3d gEvtPathOrigin;
extern RwV3d gEvtPathTarget;
extern EvtBezierPath gEvtMenuPathBackup; // the path editor's backup copy of gEvtMenuPath
static u16 sResPickIds[0x1e];
extern RwV3d gEvtWindowTarget; // Target orientation (angles) for movement and KUBI, not a world position.
extern RwV3d gEvtWindowPosition;
/* Descriptor tables whose "END" row carries the empty string at 0x7cd44c: no code refers to that string, so a
 * literal in a static table cannot be placed (link_report: ".sdata: no address"); retail's bytes stay. */
extern const KWindowEntryDescriptor gEvtMovePosWindowDescriptors[1];
extern const KWindowEntryDescriptor gEvtKubiRotWindowDescriptors[1];
extern const KWindowEntryDescriptor gEvtCameraMoveWindowDescriptors[1];
extern const KWindowEntryDescriptor gEvtUnitPickWindowDescriptors[2];
extern u8 *gEvtFieldKindLabels[];


// 0xc-byte row of heading characters, one row per menu item.
typedef struct EvtMenuHeading { char text[0xc]; } EvtMenuHeading;
extern const EvtMenuHeading sEvtKeyboardRows[];
// The node menu keeps a local copy of its fixed-width label table.
typedef struct EvtLabelPair { char first, second; } EvtLabelPair;
typedef union EvtNodeKindLabels
{
    char text[51][30];
    EvtLabelPair pair[51 * 30 / 2];
} EvtNodeKindLabels;
extern const EvtNodeKindLabels gEvtNodeKindLabels;


float evtDecodeMoveSpeed(int param);
u32 evtMenuChildListDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtCutinGetSequenceIndex(EvtEventWork* menu);
static void evtMenuMoveListCursor(int* listTop,int* cursor,int totalItems,int pageSize,u32 unused, int downMask,int upMask);
/* Menu frame constructor: callers pass the update/draw callbacks as either pointers or raw addresses, so it stays unprototyped. */
void evtMenuDrawList();


void evtMenuCardEffectDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuSpuSeDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00100710(u32 task,RwV2d pos);
void FUN_00100740(u32 task,RwRect rect);
void FUN_00100770(u32 task,f32 zOffset);
void FUN_00100780(u32 task,RwRGBA color);
void evtMenuGetMovePosWindowVectors(RwV3d** outPosition, RwV3d** outTarget);
void evtMenuGetKubiWindowVectors(RwV3d** outPosition, RwV3d** outTarget);


#pragma push
#pragma opt_loop_invariants on
/* Returns 1 when the child rows of a node kind carry the FLAG (condition) column, i.e. its children can be gated by
 * the 8-byte condition in child->area; memoised in the label row. */
// FUN_0036F500
u32 evtNodeKindHasConditionColumn(s32 kind)
{
    EvtMenuLabelRow* row;
    s32 i;

    K_ASSERT(kind < 0x33, 0xa0);
    if (gEvtMenuLabelRows[kind].cached == 1)
    {
        return 1;
    }
    if (gEvtMenuLabelRows[kind].cached == 2)
    {
        return 0;
    }
    for (i = 0, row = &gEvtMenuLabelRows[kind]; i < row->count; i++)
    {
        if (row->parts[i] == 0x12)
        {
            gEvtMenuLabelRows[kind].cached = 1;
            return 1;
        }
    }
    gEvtMenuLabelRows[kind].cached = 2;
    return 0;
}
#pragma pop


// FUN_0036F5F0
void evtMenuPushPage(u32 menuId, u16 column, u16 row, EvtEventWork* menu)
{
    menu->stackDepth++;
    menu->stack[menu->stackDepth].menuId = menuId & 0xff;
    menu->stack[menu->stackDepth].column = column;
    menu->stack[menu->stackDepth].row = row;
    menu->state = menuId & 0xff;
}


// FUN_0036F640
s32 evtMenuPopPage(EvtEventWork* menu)
{
    s32 menuId;

    if (menu->stackDepth == 0) {
        menu->state = EVT_MENU_PAGE_NONE;
        menuId = 0;
    } else {
        menu->stackDepth--;
        menuId = menu->stack[menu->stackDepth].menuId;
        menu->state = menuId;
    }
    return menuId;
}


/* Move the page-relative cursor one step with the supplied pad masks, scrolling listTop at page edges when
 * present. Fresh presses wrap; repeats stop at the ends. Ignore a null cursor or fewer than two items. */
// FUN_0036F680
static void evtMenuMoveListCursor(int* listTop,int* cursor,int totalItems,int pageSize,u32 unused,

                 int downMask,int upMask)



{

  u16 buttons;

  if ((cursor != 0) && (1 < totalItems)) {

    if ((gPads[HPAD_PORT_1].btn.justPressed & upMask) != 0) {
      if (listTop == 0) {
        if (0 < *cursor) {
          *cursor = *cursor + -1;
        }
        else if (totalItems < pageSize) {
          *cursor = totalItems + -1;
        }
        else {
          *cursor = pageSize + -1;
        }
      }
      else if (0 < *cursor) {
        *cursor = *cursor + -1;
      }
      else if (0 < *listTop) {
        *listTop = *listTop + -1;
      }
      else if (pageSize < totalItems) {
        *listTop = totalItems - pageSize;
        *cursor = pageSize + -1;
      }
      else {
        *cursor = totalItems + -1;
      }
    }
    else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & upMask) != 0) {
      if (listTop == 0) {
        if (0 < *cursor) {
          *cursor = *cursor + -1;
        }
      }
      else if (0 < *cursor) {
        *cursor = *cursor + -1;
      }
      else if (0 < *listTop) {
        *listTop = *listTop + -1;
      }
    }
    if ((gPads[HPAD_PORT_1].btn.justPressed & downMask) != 0) {
      if (listTop == 0) {
        if (*cursor < pageSize + -1) {
          *cursor = *cursor + 1;
        }
        else {
          *cursor = 0;
        }
      }
      else if (*cursor < pageSize + -1) {
        *cursor = *cursor + 1;
      }
      else if (*listTop + pageSize < totalItems) {
        *listTop = *listTop + 1;
      }
      else {
        *listTop = 0;
        *cursor = 0;
      }
    }
    else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & downMask) != 0) {
      if (listTop == 0) {
        if (*cursor < pageSize + -1) {
          *cursor = *cursor + 1;
        }
      }
      else if (*cursor < pageSize + -1) {
        *cursor = *cursor + 1;
      }
      else if (*listTop + pageSize < totalItems) {
        *listTop = *listTop + 1;
      }
    }

  }

  return;

}


/* W414: switch, while, explicit-else, and explicit-jump layout probes left the nd1 branch landing unchanged.
   W422 one-shot while callback probe produced nd32/object336/window320 and was reverted. */
/* Draws one editor panel: a translucent background box, an optional header line, then up to rowCount item rows
 * through the item callback. */
// FUN_0036F900
void evtMenuDrawList(column,row,widthColumns,rowCount,firstItem,pageArg,menu,drawHeader,drawItem)
s32 column;
s32 row;
s32 widthColumns;
s32 rowCount;
s32 firstItem;
s32 pageArg;
EvtEventWork* menu;
code drawHeader;
code drawItem;
{
  s32 height;
  s32 added;
  u32 callbackValue;

  height = 0;
  evtMenuPlacePanel(menu,column * 0xc,row * 0xc,widthColumns * 0xc,rowCount * 0xc,
               evtMenuLayerDepth(menu->layer) + 1.0f);
  if (drawHeader != 0) {
    added = drawHeader(column,row,menu);
    row = row + added;
    height = height + added;
  }
  callbackValue = (u32)drawItem;
  for (; height < rowCount; height = height + 1) {
    switch (callbackValue) {
    case 0:
      break;
    default:
      drawItem(column,row,firstItem,menu);
      firstItem = firstItem + 1;
      row = row + 1;
      break;
    }
  }
  return;
}


// FUN_0036FA40
s32 evtMenuGetSelectedOffsetPart(EvtEventWork* menu)
{
    return gEvtNodeOffsetParts[menu->node->kind].parts[menu->subIndex];
}


/* measured: evtMenuNodeOffsetDrawRow nd 2 -> 0 with opt_loop_invariants on (retail adds the row base before the part index) */
#pragma push
#pragma opt_loop_invariants on
/* Draws the rows of the node offset page (drawn one page at a time: the third argument is the page). */
// FUN_0036FA80
void evtMenuNodeOffsetDrawRow(s32 column, s32 row, s32 page, EvtEventWork* work)
{
    EvtNode* node;
    s32 offset = 0;
    s32 i;
    s32 part;
    s32 style;
    s32 y;
    s32 nextY;
    s32 x;
    EvtMenuLabelRow* labels;
    f32 depth;

    node = work->node;
    switch (page)
    {
    case 0:
        i = 0;
        y = row * 0xc;
        nextY = (row + 1) * 0xc;
        for (; i < gEvtNodeOffsetParts[node->kind].count; i++)
        {
            labels = &gEvtNodeOffsetParts[node->kind];
            part = labels->parts[i];
            x = (column + offset) * 0xc;
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(x, y, depth, 0xe, gEvtOffsetPageLabels[part]);
            if (i == work->subIndex && work->state == EVT_MENU_PAGE_NODE_OFFSET)
            {
                style = 4;
            }
            else
            {
                style = 0;
            }
            switch (part)
            {
            case 0:
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText(x, nextY, depth, style, "  %d", work->node->frameOffset);
                break;
            case 1:
            {
                EvtNode* target = work->node;
                s8 mode = target->byte22;

                if (mode < 3)
                {
                    depth = evtMenuLayerDepth(work->layer);
                    evtMenuDrawText(x, nextY, depth, style, "%s", gEvtOffsetModeLabels[mode]);
                }
                else
                {
                    depth = evtMenuLayerDepth(work->layer);
                    evtMenuDrawText(x, nextY, depth, style, "0x%x", target->targetResourceId);
                }
                break;
            }
            case 2:
                if (work->node->byte22 == 0)
                {
                    depth = evtMenuLayerDepth(work->layer);
                    evtMenuDrawText(x, nextY, depth, style, "SOUTAI");
                }
                else
                {
                    depth = evtMenuLayerDepth(work->layer);
                    evtMenuDrawText(x, nextY, depth, style, "ZETTAI");
                }
                break;
            case 3:
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText(x, nextY, depth, style, "  %d", work->node->byte22);
                break;
            }
            offset += gEvtOffsetPageAdvance[part];
        }
        break;
    case 1:
        break;
    }
}
#pragma pop


static char sPathRelative[8] = "SOUTAI";
static char sPathAbsolute[8] = "ZETTAI";
static const char* sPathApplyModes[2] = { sPathRelative, sPathAbsolute };

/* Header strip above the child list with the node's own parameters labelled "OFFSET" (frame offset of the node,
 * node->frameOffset), "SLIGHT TYPE" (SLIGHT target, node->byte22, shown by gEvtOffsetModeLabels or as a resource id),
 * "PATH" (apply mode SOUTAI = relative / ZETTAI = absolute) and "IDX" (node->byte22 again as a plain number: the PACK
 * MODEL index of a PACK-UNIT node), chosen per node kind by gEvtNodeOffsetParts; Left/Right move over the parts, Cross
 * edits the part through the integer page (offset: 0..limit-1), the target list page, the choice page ("PATH APPLY
 * MODE").
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0036FDA0
s32 evtMenuNodeOffsetPage(s32 column, s32 row, EvtEventWork* menu)
{
    EvtNode* node = menu->node;
    s16 count;
    s32 kind;
    s32 field;
    s32 part;

    if (node == NULL) {
        return 0;
    }
    if (gEvtNodeOffsetParts[node->kind].count == 0) {
        return 0;
    }
    evtMenuDrawList(column, row, 28, 3, 0, 1, menu, 0, evtMenuNodeOffsetDrawRow);
    if (menu->state != EVT_MENU_PAGE_NODE_OFFSET) {
        return 0;
    }
    count = gEvtNodeOffsetParts[node->kind].count;
    if (menu->subIndex >= count && count > 0) {
        menu->subIndex = count - 1;
    }
    kind = node->kind;
    part = gEvtNodeOffsetParts[kind].parts[menu->subIndex];
    field = menu->subIndex;
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_RIGHT) {
        if (field < gEvtNodeOffsetParts[kind].count - 1) {
            menu->subIndex = field + 1;
        } else {
            menu->subIndex = 0;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_LEFT) {
        if (field > 0) {
            menu->subIndex = field - 1;
        } else {
            menu->subIndex = gEvtNodeOffsetParts[kind].count == 0 ? 0 : gEvtNodeOffsetParts[kind].count - 1;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        /* Push the editor for this field, saving the return page on the stack. */
        switch (part) {
        case EVT_OFFSET_PART_OFFSET:
            menu->value16c = menu->node->frameOffset;
            menu->lowerBound = 0;
            menu->upperBound = menu->limit - 1;
            menu->stackDepth++;
            menu->stack[menu->stackDepth].menuId = EVT_MENU_PAGE_INT_VALUE;
            menu->stack[menu->stackDepth].column = 0xf;
            menu->stack[menu->stackDepth].row = 10;
            menu->state = EVT_MENU_PAGE_INT_VALUE;
            break;
        case EVT_OFFSET_PART_SLIGHT_TYPE:
            menu->listTop = 0;
            menu->cursorRow = 0;
            menu->stackDepth++;
            menu->stack[menu->stackDepth].menuId = EVT_MENU_PAGE_SLIGHT_TARGET;
            menu->stack[menu->stackDepth].column = 0xf;
            menu->stack[menu->stackDepth].row = 10;
            menu->state = EVT_MENU_PAGE_SLIGHT_TARGET;
            break;
        case EVT_OFFSET_PART_PATH:
            menu->choiceCursor = menu->node->byte22;
            menu->itemCount = 2;
            menu->title = "PATH APPLY MODE";
            menu->itemNames = sPathApplyModes;
            menu->stackDepth++;
            menu->stack[menu->stackDepth].menuId = EVT_MENU_PAGE_CHOICE;
            menu->stack[menu->stackDepth].column = 0x12;
            menu->stack[menu->stackDepth].row = 10;
            menu->state = EVT_MENU_PAGE_CHOICE;
            break;
        case EVT_OFFSET_PART_IDX:
            menu->value16c = menu->node->byte22;
            menu->lowerBound = -1;
            menu->upperBound = 4;
            menu->stackDepth++;
            menu->stack[menu->stackDepth].menuId = EVT_MENU_PAGE_INT_VALUE;
            menu->stack[menu->stackDepth].column = 0xf;
            menu->stack[menu->stackDepth].row = 10;
            menu->state = EVT_MENU_PAGE_INT_VALUE;
            break;
        }
        return 1;
    } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_UP) {
        s32 childCount;
        EvtChildNode* child;

        if (field == 0) {
            menu->childCursor158 = 0;
        } else {
            menu->childCursor158 = 1;
        }
        childCount = 0;
        for (child = node->childHead; child != NULL; child = child->next) {
            childCount++;
        }
        /* Compare the child count relative to one full page. */
        childCount -= 20;
        if (childCount >= 0) {
            menu->childListTop = childCount + 1;
            menu->childCursorRow = 19;
        } else {
            menu->childListTop = 0;
            menu->childCursorRow = childCount + 20;
        }
        return -1;
    } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN) {
        if (field == 0) {
            menu->childCursor158 = 0;
        } else {
            menu->childCursor158 = 1;
        }
        menu->childListTop = 0;
        menu->childCursorRow = 0;
        return -1;
    }
    return -((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0);
}


/* Draws the header line "MOTION CHANGE MENU" of the motion change page. */
// FUN_00370230
u32 evtMenuMotionChangeDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "MOTION CHANGE MENU");
    return 2;
}


/* Counts the animations of one slot that a model has loaded (ids 0..0x3f); the motion pages of evtMenuMotionChangeDrawRow and evtMenuAnimParamsDrawRow both expand it. */
static inline s32 evtMenuCountAnims(Model* model, u16 slot)
{
    s32 i;
    s32 count = 0;

    for (i = 0; i < 0x40; i++)
    {
        if (mdlAnimHasEntry(model, slot, i) == 1)
        {
            count++;
        }
    }
    return count;
}

/* measured: evtMenuMotionChangeDrawRow nd 17 -> 0 with opt_lifetimes on (local label arrays copied from their init images, block-scope counters) */
#pragma push
#pragma opt_lifetimes on
/* Draws the rows of the motion change page (drawn one page at a time: the third argument is the page). */
// FUN_003702A0
void evtMenuMotionChangeDrawRow(s32 column, s32 row, s32 page, EvtEventWork* work)
{
    s32 style = 0;
    s32 count = 0;
    EvtMenuEditedValue edited;
    u32 motionMin;
    u32 motionMax;
    u32 motion2Min;
    u32 motion2Max;
    const char* loopNames[2] = {"REPEAT", "END"};
    const char* typeNames[2] = {"DIRECT", "REF"};
    const char* boolNames[2] = {"FALSE", "TRUE"};
    Model* model;
    u32 subIndex;
    s32 mode;
    s32 matches;
    s32 i;
    f32 depth;

    model = work->motionResource->mdl;
    memset(&edited.value, 0, 4);
    edited.value = work->value16c;
    if (work->motionCursorRow == page)
    {
        style = 4;
    }
    for (i = 0; i < 4; i++)
    {
        if (mdlAnimSlotHasData(model, i) == 1)
        {
            count = count + 1;
        }
    }
    subIndex = edited.bytes[0];
    mode = work->fields.i[1];
    switch (page)
    {
    case 0:
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "TYPE    %s", typeNames[mode]);
        break;
    case 1:
        if (mode == 0)
        {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "GROUP   %d  (MAX %d)", subIndex, count);
        }
        else if (mode == 1)
        {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "GROUP   DONTUSE");
        }
        break;
    case EVT_MOTION_ROW_MOTION_NO:
        if (mode == 0)
        {
            matches = evtMenuCountAnims(model, subIndex);
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOTNO   %d  (MAX %d)", edited.bytes[1], matches);
        }
        else if (mode == 1)
        {
            if (evtCutinGetSequencePair(work, edited.bytes[1], &motionMin, &motionMax) == 1)
            {
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOTNO   %d  (%d-%d)", edited.bytes[1], motionMin, motionMax);
            }
            else
            {
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOTNO   %d  (NOTABLE)", edited.bytes[1]);
            }
        }
        break;
    case EVT_MOTION_ROW_LOOP:
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "LOOP    %s", loopNames[edited.bytes[2]]);
        break;
    case EVT_MOTION_ROW_HOKAN:
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "HOKAN   %d", edited.bytes[3]);
        break;
    case EVT_MOTION_ROW_OFFSET:
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "OFFSET  %d", work->fields.i[0]);
        break;
    case EVT_MOTION_ROW_SPEED:
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "SPEED   %d", work->fields.i[6]);
        break;
    case EVT_MOTION_ROW_USE_SECOND:
        count = work->fields.i[2];
        if (count < 2)
        {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOT2USE %s ", boolNames[count]);
        }
        break;
    case EVT_MOTION_ROW_SECOND_MOTION_NO:
        if (mode == 0)
        {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOT2NO  %d", work->fields.i[3]);
        }
        else if (mode == 1)
        {
            if (evtCutinGetSequencePair(work, work->fields.i[3], &motion2Min, &motion2Max) == 1)
            {
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOT2NO  %d  (%d-%d)", work->fields.i[3], motion2Min, motion2Max);
            }
            else
            {
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOT2NO  %d  (NOTABLE)", work->fields.i[3]);
            }
        }
        break;
    case EVT_MOTION_ROW_SECOND_LOOP:
        count = work->fields.i[4];
        if (count < 2)
        {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "LOOP2   %s", loopNames[count]);
        }
        break;
    case EVT_MOTION_ROW_SECOND_HOKAN:
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "HOKAN2  %d ", work->fields.i[5]);
        break;
    case EVT_MOTION_ROW_SECOND_SPEED:
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "SPEED2  %d ", work->fields.i[7]);
    }
}
#pragma pop


/* Motion change editor of a model unit: pages of TYPE DIRECT / REF, GROUP, MOTNO (with the count of the loaded
 * animations of the group), LOOP REPEAT / END, HOKAN, OFFSET, SPEED and the same set for the second motion (MOT2USE,
 * MOT2NO, LOOP2, HOKAN2, SPEED2); Up/Down choose the row (menu->motionCursorRow), L,R change it; Cross commits (when the
 * chosen animation exists), Circle cancels.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_003709D0
s32 evtMenuMotionChangePage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 matches;
    s32 count = 0;
    EvtMenuEditedValue edited;
    s32 i;
    Model* model;
    s32 step = 0;
    s32 type;
    s16 group;

    memset(&edited.value, 0, 4);
    if (menu->motionResource != NULL) {
        model = menu->motionResource->mdl;
    } else {
        return -1;
    }
    if (menu->fields.i[1] >= 2) {
        menu->fields.i[1] = 0;
    }
    evtMenuDrawList(column, row, 25, 15, 0, 1, menu, evtMenuMotionChangeDrawTitle, evtMenuMotionChangeDrawRow);
    if (menu->state != EVT_MENU_PAGE_MOTION_CHANGE) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->motionCursorRow == 0) {
            menu->motionCursorRow = 0xb;
        } else {
            menu->motionCursorRow--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->motionCursorRow == EVT_MOTION_ROW_SECOND_SPEED) {
            menu->motionCursorRow = 0;
        } else {
            menu->motionCursorRow++;
        }
    }
    edited.value = menu->value16c;
    group = (s8)edited.value;
    if (model != NULL) {
        count = evtMenuCountAnims(model, group);
    }
    type = menu->fields.i[1];
    if (type == 1) {
        edited.bytes[0] = 0;
    }
    switch (menu->motionCursorRow) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (type > 0) {
                type = 0;
            } else {
                type++;
            }
            edited.bytes[0] = 0;
            edited.bytes[1] = 0;
            menu->fields.i[2] = 0;
            menu->fields.i[3] = 0;
            menu->fields.i[4] = 0;
            menu->fields.i[5] = 0;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (type == 0) {
                type = 1;
            } else {
                type--;
            }
            edited.bytes[0] = 0;
            edited.bytes[1] = 0;
            menu->fields.i[2] = 0;
            menu->fields.i[3] = 0;
            menu->fields.i[4] = 0;
            menu->fields.i[5] = 0;
        }
        break;
    case 1:
        if (type == 0) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                do {
                    if (edited.bytes[0] < 3) {
                        edited.bytes[0]++;
                    } else {
                        edited.bytes[0] = 0;
                    }
                } while (mdlAnimSlotHasData(model, edited.bytes[0]) == 0);
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                do {
                    if (edited.bytes[0] > 0) {
                        edited.bytes[0]--;
                    } else {
                        edited.bytes[0] = 3;
                    }
                } while (mdlAnimSlotHasData(model, edited.bytes[0]) == 0);
            }
            group = (s8)edited.value;
            matches = evtMenuCountAnims(model, group);
            if (edited.bytes[1] >= matches) {
                edited.bytes[1] = 0;
            }
        }
        break;
    case EVT_MOTION_ROW_MOTION_NO:
        if (type == 0) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                if (edited.bytes[1] < count - 1) {
                    edited.bytes[1]++;
                } else {
                    edited.bytes[1] = 0;
                }
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                if (edited.bytes[1] > 0) {
                    edited.bytes[1]--;
                } else {
                    edited.bytes[1] = count - 1;
                }
            }
        } else if (type == 1) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                if (edited.bytes[1] >= 9) {
                    edited.bytes[1] = 0;
                } else {
                    edited.bytes[1]++;
                }
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                if (edited.bytes[1] == 0) {
                    edited.bytes[1] = 9;
                } else {
                    edited.bytes[1]--;
                }
            }
        }
        break;
    case EVT_MOTION_ROW_LOOP:
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
            (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT)) {
            edited.bytes[2] = edited.bytes[2] == 0;
        }
        break;
    case EVT_MOTION_ROW_HOKAN:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (edited.bytes[3] < 100) {
                edited.bytes[3]++;
            } else {
                edited.bytes[3] = 0;
            }
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (edited.bytes[3] > 0) {
                edited.bytes[3]--;
            } else {
                edited.bytes[3] = 100;
            }
        }
        break;
    case EVT_MOTION_ROW_OFFSET:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[0]++;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            menu->fields.i[0] += 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[0]--;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            menu->fields.i[0] -= 10;
        }
        if (menu->fields.i[0] < 0) {
            menu->fields.i[0] = 0;
        }
        break;
    case EVT_MOTION_ROW_SPEED:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        }
        menu->fields.i[6] += step;
        if (menu->fields.i[6] > 500) {
            menu->fields.i[6] = 500;
        }
        if (menu->fields.i[6] < 10) {
            menu->fields.i[6] = 10;
        }
        break;
    case EVT_MOTION_ROW_USE_SECOND:
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
            (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT)) {
            menu->fields.i[2] = menu->fields.i[2] == 0;
        }
        break;
    case EVT_MOTION_ROW_SECOND_MOTION_NO:
        if (type == 0) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                if (menu->fields.i[3] < count - 1) {
                    menu->fields.i[3]++;
                } else {
                    menu->fields.i[3] = 0;
                }
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                if (menu->fields.i[3] > 0) {
                    menu->fields.i[3]--;
                } else {
                    menu->fields.i[3] = count - 1;
                }
            }
        } else if (type == 1) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                if (menu->fields.i[3] >= 9) {
                    menu->fields.i[3] = 0;
                } else {
                    menu->fields.i[3]++;
                }
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                if (menu->fields.i[3] == 0) {
                    menu->fields.i[3] = 9;
                } else {
                    menu->fields.i[3]--;
                }
            }
        }
        break;
    case EVT_MOTION_ROW_SECOND_LOOP:
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
            (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT)) {
            menu->fields.i[4] = menu->fields.i[4] == 0;
        }
        break;
    case EVT_MOTION_ROW_SECOND_HOKAN:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        }
        menu->fields.i[5] += step;
        if (menu->fields.i[5] > 100) {
            menu->fields.i[5] = 100;
        }
        if (menu->fields.i[5] < 0) {
            menu->fields.i[5] = 0;
        }
        break;
    case EVT_MOTION_ROW_SECOND_SPEED:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        }
        menu->fields.i[7] += step;
        if (menu->fields.i[7] > 500) {
            menu->fields.i[7] = 500;
        }
        if (menu->fields.i[7] < 10) {
            menu->fields.i[7] = 10;
        }
        break;
    }
    menu->value16c = edited.value;
    menu->fields.i[1] = type;
    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) &&
        mdlAnimHasEntry(model, edited.bytes[0], edited.bytes[1]) == 1) {
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
        return -1;
    }
    return 0;
}


/* measured: evtMenuSlightTargetDrawRow nd 14 -> 0 with opt_lifetimes on (typed Resrc list walk, label rows) */
#pragma push
#pragma opt_lifetimes on
/* Draws the rows of the SLIGHT target list (one row per call, index = third argument). */
// FUN_00371350
void evtMenuSlightTargetDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    s32 count;
    u32 style;
    Resrc* res;
    f32 depth;

    count = 0;
    if (index == menu->listTop + menu->cursorRow) {
        style = 4;
    } else {
        style = 0;
    }
    if (index == 0) {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "DISABLE");
    } else if (index == 1) {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "ALL");
        return;
    } else if (index == 2) {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "UNIT ALL");
        return;
    }
    count += 3;
    res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    while (res != NULL) {
        if (count == index) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "resId 0x%x", res->resTypeId);
            return;
        }
        res = res->next;
        count++;
    }
    res = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    while (res != NULL) {
        if (count == index) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "resId 0x%x", res->resTypeId);
            return;
        }
        res = res->next;
        count++;
    }
}
#pragma pop


// W419 exhaustive declaration sweep: all 24 permutations of local 1/local 2/local 3/local 4 stayed nd34/object348; no scheduling gain.
// W419 declaration-sweep negative: nd34/object348/window352/rate9.77% for every permutation.
/* Target list of a SLIGHT node: rows "DISABLE", "ALL", "UNIT ALL", then one "resId 0x%x" row per NPC and character
 * resource of the scene; Cross confirms, Circle cancels.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_003715B0
s32 evtMenuSlightTargetPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 count;
    s32 visibleItems;
    s32 result;

    visibleItems = 15;
    count = 0;
    count += MT_Scene_GetTotalResInList(RESRC_TYPE_MODELNPC);
    count += MT_Scene_GetTotalResInList(RESRC_TYPE_MODELCHAR);
    evtMenuDrawList(column, row, 20, visibleItems, menu->listTop, count + 3, menu, 0,
                 evtMenuSlightTargetDrawRow);
    if (menu->state != EVT_MENU_PAGE_SLIGHT_TARGET) {
        return 0;
    }
    if (count + 3 < 15) {
        visibleItems = count + 3;
    }
    evtMenuMoveListCursor(&menu->listTop, &menu->cursorRow, count + 3, visibleItems, 0, HPAD_BTN_DOWN, HPAD_BTN_UP);
    evtMenuMoveListCursor(NULL, NULL, 1, 1, 0, HPAD_BTN_RIGHT, HPAD_BTN_LEFT);
    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
        result = 1;
    } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
        result = -1;
    } else {
        result = 0;
    }
    return result;
}


// FUN_00371710
u32 evtMenuMessageDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    u32 layer;
    f32 depth;

    layer = menu->layer;
    depth = evtMenuLayerDepth(layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "MESSAGE MENU", layer);
    return 2;
}


static char sMessageStringFormat[8] = "     %s";
static char sMessageNumberFormat[8] = "     %d";

/* Draws the rows of the message edit page (one row per call, index = third argument). */
// FUN_00371790
void evtMenuMessageDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    s32 style = 0;
    const char* groups[11] = { "L FLAG NOTUSE", "L FLAG 0", "L FLAG 1", "L FLAG 2", "L FLAG 3", "L FLAG 4",
                               "L FLAG 5", "L FLAG 6 (HOUKAGO SASOI)", "L FLAG 7 (KYUJITU SASOI)",
                               "L FLAG 8 (BASHO2 IKU?)", "L FLAG 9 (RESERVE)" };
    const char* sources[7] = { "DIRECT", "REF0", "REF1", "REF2", "REF3", "REF4", "JOUTYUU" };
    u16 groupBase;
    u32 first;
    s32 source;
    s32 number;
    s32 value;
    s32 y;
    f32 depth;

    source = menu->fields.i[0];
    groupBase = 0;
    if (menu->messagePageField == index) {
        style = 4;
    }
    value = menu->value16c;
    number = value & 0xfff;
    switch (index) {
    case 0:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, sMessageStringFormat, sources[source]);
        break;
    case 1:
        if (menu->messagePageField == 1) {
            style = 4;
        }
        switch (source) {
        case 0:
            y = row * 12;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, style, sMessageNumberFormat, number);
            if (evtMessageWindowGetRecordKind(&menu->messageWindow, number) == 0) {
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 18) * 12, y, depth, style, "(NORMAL)");
            } else {
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 18) * 12, y, depth, style, "(BRANCH)");
            }
            break;
        case 1:
        case EVT_MESSAGE_SOURCE_REF1:
        case EVT_MESSAGE_SOURCE_REF2:
        case EVT_MESSAGE_SOURCE_REF3:
        case EVT_MESSAGE_SOURCE_REF4:
            if (evtCutinGetSequenceValue(menu, source - 1, &groupBase) == 1) {
                first = groupBase;
                if (first != 0xffff) {
                    y = row * 12;
                    depth = evtMenuLayerDepth(menu->layer);
                    evtMenuDrawText(column * 12, y, depth, style, sMessageNumberFormat, number, first);
                    depth = evtMenuLayerDepth(menu->layer);
                    evtMenuDrawText((column + 9) * 12, y, depth, style, "(OFF %d)", groupBase);
                } else {
                    y = row * 12;
                    depth = evtMenuLayerDepth(menu->layer);
                    evtMenuDrawText(column * 12, y, depth, style, sMessageNumberFormat, number, first);
                    depth = evtMenuLayerDepth(menu->layer);
                    evtMenuDrawText((column + 9) * 12, y, depth, style, "(OFF -1)");
                }
                if (groupBase != 0xffff) {
                    if (evtMessageWindowGetRecordKind(&menu->messageWindow, number + groupBase) == 0) {
                        depth = evtMenuLayerDepth(menu->layer);
                        evtMenuDrawText((column + 18) * 12, y, depth, style, "(NORMAL)");
                    } else {
                        depth = evtMenuLayerDepth(menu->layer);
                        evtMenuDrawText((column + 18) * 12, y, depth, style, "(BRANCH)");
                    }
                }
            }
            break;
        }
        break;
    case EVT_MESSAGE_ROW_LOCAL_FLAG:
        if (source != EVT_MESSAGE_SOURCE_JOUTYUU) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, row * 12, depth, style, sMessageStringFormat, groups[(value >> 12) & 0xf]);
        }
        break;
    case EVT_MESSAGE_ROW_DISPLAY:
        if (menu->fields.i[1] == 0) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, row * 12, depth, style, "     NORMAL DISP");
        } else {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, row * 12, depth, style, "     TUTORIAL DISP");
        }
        break;
    case EVT_MESSAGE_ROW_HELP_VALUE:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, " L,R = VALUE-+");
        break;
    case EVT_MESSAGE_ROW_HELP_SELECT:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, " U,D = SELECT ");
        break;
    case EVT_MESSAGE_ROW_HELP_ENTER:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, " RR  = ENTER");
        break;
    case EVT_MESSAGE_ROW_HELP_CANCEL:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, " RD  = CANCEL");
        break;
    }
}


/* opt_propagation off: default nd701/1124B -> nd691/1124B; retained. */
#pragma push
#pragma opt_propagation off
/* Message child editor: the message record (menu->value16c: bits 0..11 the record, 12..15 the link choice), its
 * source (D = direct, R0..R4 = reference, J = jump: menu->fields.i[0]) and the link flag choice rows ("L FLAG
 * NOTUSE", "L FLAG 0".."L FLAG 9 (HOUKAGO SASOI)", "(KYUJITU SASOI)", "(BASHO2 IKU?)", "(RESERVE)") with NORMAL /
 * TUTORIAL display; the record count comes from the message window (evtMessageWindowRecordCount).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00371DD0
s32 evtMenuMessagePage(s32 column, s32 row, EvtEventWork *menu)
{
    s32 delta = 0;
    s32 group;
    s32 number;
    s32 source;
    u16 groupBase = 0;
    u32 validGroup;
    s32 value;

    evtMenuDrawList(column, row, 30, 10, 0, 1, menu, evtMenuMessageDrawTitle, evtMenuMessageDrawRow);
    if (menu->state != EVT_MENU_PAGE_MESSAGE) {
        return 0;
    }
    source = menu->fields.i[0];
    value = menu->value16c;
    number = value & 0xfff;
    group = (value >> 12) & 0xf;
    switch (menu->messagePageField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (source == 0) {
                source = 6;
            } else {
                source--;
            }
            number = 0;
            group = 0;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (source >= 6) {
                source = 0;
            } else {
                source++;
            }
            number = 0;
            group = 0;
        }
        break;
    case 1:
        switch (source) {
        case 0:
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                delta = -1;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                delta = 1;
            }
            number += delta;
            if (number < menu->lowerBound) {
                number = menu->upperBound;
            }
            if (menu->upperBound < number) {
                number = 0;
            }
            menu->value16c = number | (group << 12);
            break;
        case 1:
        case EVT_MESSAGE_SOURCE_REF1:
        case EVT_MESSAGE_SOURCE_REF2:
        case EVT_MESSAGE_SOURCE_REF3:
        case EVT_MESSAGE_SOURCE_REF4: {
            s32 upper;
            u16 first;

            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                delta = -1;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                delta = 1;
            }
            number += delta;
            first = groupBase;
            upper = menu->upperBound;
            if (upper < number + first) {
                number = 0;
            }
            if (number < 0) {
                number = upper - first;
            }
            break;
        }
        }
        break;
    case EVT_MESSAGE_ROW_LOCAL_FLAG:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (group == 0) {
                group = 10;
            } else {
                group--;
            }
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (group < 10) {
                group++;
            } else {
                group = 0;
            }
        }
        menu->value16c = number | (group << 12);
        break;
    case EVT_MESSAGE_ROW_DISPLAY:
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) ||
            (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT)) {
            menu->fields.i[1] = menu->fields.i[1] == 0;
        }
        break;
    }
    menu->value16c = number | (group << 12);
    menu->fields.i[0] = source;
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->messagePageField == 0) {
            menu->messagePageField = 3;
        } else {
            menu->messagePageField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->messagePageField < EVT_MESSAGE_ROW_DISPLAY) {
            menu->messagePageField++;
        } else {
            menu->messagePageField = 0;
        }
    }
    validGroup = evtCutinGetSequenceValue(menu, group - 1, &groupBase);
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        if (validGroup == 0) {
            switch (source) {
            case 1:
            case EVT_MESSAGE_SOURCE_REF1:
            case EVT_MESSAGE_SOURCE_REF2:
            case EVT_MESSAGE_SOURCE_REF3:
            case EVT_MESSAGE_SOURCE_REF4:
                return 0;
            }
        }
        if (evtMessageWindowIsOpen(&menu->messageWindow) == 1) {
            if ((u32)(source - 1) < 5) {
                return 1;
            }
            if (group == 0) {
                if (evtMessageWindowGetRecordKind(&menu->messageWindow, number) == 0) {
                    return 1;
                }
            } else if (evtMessageWindowGetRecordKind(&menu->messageWindow, number) == 1) {
                return 1;
            }
        }
    }
    return -((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0);
}
#pragma pop


// FUN_00372260
u32 evtMenuConditionDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "FLAG COMPARE MENU");
    return 2;
}


static char sConditionDisabled[8] = "Disable";
static char sConditionStringFormat[8] = "    %s";
static char sConditionUnavailable[8] = "    x";
static char sConditionValueFormat[8] = "    %d";

/* Draws the rows of the flag condition page (one row per call, index = third argument). */
// FUN_003722D0
void evtMenuConditionDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    s32 style = 0;
    const char* sources[3] = { sConditionDisabled, "LOCAL  FLAG", "GLOBAL FLAG" };
    const char* banks[3] = { "EVT FLAG", "COMU FLAG", "SYS FLAG" };
    f32 depth;

    if (menu->conditionPageField == index) {
        style = 4;
    }
    switch (index) {
    case 0:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, sConditionStringFormat, sources[menu->clipboardArea.source]);
        break;
    case 1: {
        s32 y;
        switch (menu->clipboardArea.source) {
        case 0:
            y = row * 12;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, style, sConditionUnavailable);
            break;
        default:
            y = row * 12;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, style, "    0x%x", menu->clipboardArea.key);
            break;
        }
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, 0, "  (FlagNo)");
        break;
    }
    case EVT_CONDITION_ROW_COMPARE_VALUE: {
        s32 y;
        switch (menu->clipboardArea.source) {
        case 0:
            y = row * 12;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, style, sConditionUnavailable);
            break;
        default:
            y = row * 12;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, style, sConditionValueFormat, menu->clipboardArea.expected);
            break;
        }
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, 0, "  (CMP VALUE)");
        break;
    }
    case EVT_CONDITION_ROW_GLOBAL_FLAG_TYPE: {
        s32 y;
        if (menu->clipboardArea.source == EVT_COND_SOURCE_GLOBAL_FLAG) {
            y = row * 12;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, style, sConditionStringFormat, banks[menu->clipboardArea.bank]);
        } else {
            y = row * 12;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, style, sConditionUnavailable);
        }
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, 0, "  (GFLAG TYPE)");
        break;
    }
    case EVT_CONDITION_ROW_HELP_VALUE:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, " L,R = VALUE-+");
        break;
    case EVT_CONDITION_ROW_HELP_SELECT:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, " U,D = SELECT ");
        break;
    case EVT_CONDITION_ROW_HELP_ENTER:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, " RR  = ENTER");
        break;
    case EVT_CONDITION_ROW_HELP_CANCEL:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, " RD  = CANCEL");
        break;
    }
}


/* Child condition editor: edits the 8-byte condition of a child (menu->clipboardArea: source LOCAL / GLOBAL FLAG /
 * EVT / COMU / SYS FLAG, flag number, compare value, bank): "(FlagNo)", "(CMP VALUE)", "(GFLAG TYPE)"; L,R change the
 * value, U,D select the row, Cross enters, Circle cancels.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00372790
s32 evtMenuConditionPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 step = 0;
    s32 max = 0;
    u16 buttons;

    if (menu->clipboardArea.source < 0 || menu->clipboardArea.source >= EVT_COND_SOURCE_COUNT) {
        menu->clipboardArea.source = 0;
    }
    if (menu->clipboardArea.key < 0) {
        menu->clipboardArea.key = 0;
    }
    evtMenuDrawList(column, row, 27, 12, 0, 1, menu, evtMenuConditionDrawTitle, evtMenuConditionDrawRow);
    if (menu->state != EVT_MENU_PAGE_CONDITION) {
        return 0;
    }
    switch (menu->conditionPageField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (menu->clipboardArea.source > 0) {
                menu->clipboardArea.source--;
            } else {
                menu->clipboardArea.source = 2;
            }
            menu->clipboardArea.expected = 0;
            menu->clipboardArea.key = 0;
            menu->clipboardArea.bank = 0;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (menu->clipboardArea.source >= EVT_COND_SOURCE_GLOBAL_FLAG) {
                menu->clipboardArea.source = 0;
            } else {
                menu->clipboardArea.source++;
            }
            menu->clipboardArea.expected = 0;
            menu->clipboardArea.key = 0;
            menu->clipboardArea.bank = 0;
        }
        break;
    case 1:
        switch (menu->clipboardArea.source) {
        case 0:
            max = 0;
            break;
        case 1:
            max = 9;
            break;
        case EVT_COND_SOURCE_GLOBAL_FLAG:
            max = 4999;
            break;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) {
            step = -100;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) {
            step = 100;
        }
        menu->clipboardArea.key += (s16)step;
        if (menu->clipboardArea.key < 0) {
            menu->clipboardArea.key = 0;
        }
        if (menu->clipboardArea.key >= max) {
            menu->clipboardArea.key = max;
        }
        break;
    case EVT_CONDITION_ROW_COMPARE_VALUE:
        switch (menu->clipboardArea.source) {
        case 0:
            max = 10;
            break;
        case 1:
            max = 10;
            break;
        case EVT_COND_SOURCE_GLOBAL_FLAG:
            max = 1;
            break;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) {
            step = -100;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) {
            step = 100;
        }
        menu->clipboardArea.expected += (s16)step;
        if (menu->clipboardArea.expected < 0) {
            menu->clipboardArea.expected = 0;
        }
        if (menu->clipboardArea.expected >= max) {
            menu->clipboardArea.expected = max;
        }
        break;
    case EVT_CONDITION_ROW_GLOBAL_FLAG_TYPE:
        if (menu->clipboardArea.source == EVT_COND_SOURCE_GLOBAL_FLAG) {
            s32 bank;
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                step = -1;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                step = 1;
            }
            bank = menu->clipboardArea.bank + step;
            if (bank < 0) {
                bank = 2;
            }
            if (bank > 2) {
                bank = 0;
            }
            menu->clipboardArea.bank = bank;
        }
        break;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->conditionPageField <= 0) {
            menu->conditionPageField = 3;
        } else {
            menu->conditionPageField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->conditionPageField >= EVT_CONDITION_ROW_GLOBAL_FLAG_TYPE) {
            menu->conditionPageField = 0;
        } else {
            menu->conditionPageField++;
        }
    }
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


/* Sprite parameter editor of a TMX child: position, tint, alpha, blend mode and scale, edited in place with the pad;
 * returns 0 when Circle ends the edit, else 1. */
// FUN_00372C40
s32 evtMenuEditSpriteChild(EvtEventWork* menu)
{
    EvtChildNode* child;
    s32 style;
    s32 delta;
    f32 depth;
    f32 step;
    u8* channel;
    u8 value;
    s32 sum;

    K_ASSERT(menu->node != NULL, 0x869);
    child = evtMenuGetSelectedChild(menu);
    style = menu->spritePageField == 0 ? 6 : 0;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0x78, depth, 0, "X:");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0x78, depth, style, "  %d", child->payload.h00372c40.x);
    style = menu->spritePageField == 1 ? 6 : 0;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0x84, depth, 0, "Y:");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0x84, depth, style, "  %d", child->payload.h00372c40.y);
    style = menu->spritePageField == 5 ? 6 : 0;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0xb4, depth, 0, "A:");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0xb4, depth, style, "  %d", child->payload.h00372c40.alpha);
    style = menu->spritePageField == 6 ? 6 : 0;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0xc0, depth, 0, "BLEND:");
    switch (child->payload.h00372c40.blendMode) {
    case 0:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(0x78, 0xc0, depth, style, "      SEMI");
        break;
    case 1:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(0x78, 0xc0, depth, style, "      ADD");
        break;
    case 2:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(0x78, 0xc0, depth, style, "      SUB");
        break;
    }
    style = menu->spritePageField == 7 ? 6 : 0;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0xcc, depth, 0, "ScaleW:");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0xcc, depth, style, "       %3.2f ", child->payload.h00372c40.scaleW);
    style = menu->spritePageField == 8 ? 6 : 0;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0xd8, depth, 0, "ScaleH:");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(0x78, 0xd8, depth, style, "       %3.2f ", child->payload.h00372c40.scaleH);
    delta = 0;
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->spritePageField >= 8) {
            menu->spritePageField = 0;
        } else {
            menu->spritePageField++;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->spritePageField <= 0) {
            menu->spritePageField = 8;
        } else {
            menu->spritePageField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
        delta = -1;
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
        delta = 1;
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) {
        delta = -10;
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) {
        delta = 10;
    }
    if (delta != 0) {
        switch (menu->spritePageField) {
        case 0:
            child->payload.h00372c40.x += (s16)delta;
            if (child->payload.h00372c40.x < -500) {
                child->payload.h00372c40.x = -500;
            }
            if (child->payload.h00372c40.x > 1000) {
                child->payload.h00372c40.x = 1000;
            }
            break;
        case 1:
            child->payload.h00372c40.y += (s16)delta;
            if (child->payload.h00372c40.y < -500) {
                child->payload.h00372c40.y = -500;
            }
            if (child->payload.h00372c40.y > 1000) {
                child->payload.h00372c40.y = 1000;
            }
            break;
        case 2:
            channel = &child->payload.h00372c40.red;
            value = child->payload.h00372c40.red;
            sum = value + delta;
            if (sum >= 255) {
                *channel = 255;
            } else if (sum <= 0) {
                *channel = 0;
            } else {
                *channel = value + (u8)delta;
            }
            break;
        case 3:
            channel = &child->payload.h00372c40.green;
            value = child->payload.h00372c40.green;
            sum = value + delta;
            if (sum >= 255) {
                *channel = 255;
            } else if (sum <= 0) {
                *channel = 0;
            } else {
                *channel = value + (u8)delta;
            }
            break;
        case 4:
            channel = &child->payload.h00372c40.blue;
            value = child->payload.h00372c40.blue;
            sum = value + delta;
            if (sum >= 255) {
                *channel = 255;
            } else if (sum <= 0) {
                *channel = 0;
            } else {
                *channel = value + (u8)delta;
            }
            break;
        case 5:
            channel = &child->payload.h00372c40.alpha;
            value = child->payload.h00372c40.alpha;
            sum = value + delta;
            if (sum >= 255) {
                *channel = 255;
            } else if (sum <= 0) {
                *channel = 0;
            } else {
                *channel = value + (u8)delta;
            }
            break;
        case 6:
            child->payload.h00372c40.blendMode += (s8)delta;
            if (child->payload.h00372c40.blendMode <= delta && delta < 0) {
                child->payload.h00372c40.blendMode = 2;
            }
            if (child->payload.h00372c40.blendMode >= delta + 2 && delta > 0) {
                child->payload.h00372c40.blendMode = 0;
            }
            if (child->payload.h00372c40.blendMode < 0) {
                child->payload.h00372c40.blendMode = 0;
            }
            if (child->payload.h00372c40.blendMode > 2) {
                child->payload.h00372c40.blendMode = 2;
            }
            break;
        case 7:
            step = (f32)delta / 100.0f;
            child->payload.h00372c40.scaleW = child->payload.h00372c40.scaleW + step;
            if (child->payload.h00372c40.scaleW <= -10.0f + step && step < 0.0f) {
                child->payload.h00372c40.scaleW = 10.0f;
            }
            if (!(child->payload.h00372c40.scaleW < 10.0f + step) && !(step <= 0.0f)) {
                child->payload.h00372c40.scaleW = -10.0f;
            }
            if (child->payload.h00372c40.scaleW < -10.0f) {
                child->payload.h00372c40.scaleW = -10.0f;
            }
            if (!(child->payload.h00372c40.scaleW <= 10.0f)) {
                child->payload.h00372c40.scaleW = 10.0f;
            }
            break;
        case 8:
            step = (f32)delta / 100.0f;
            child->payload.h00372c40.scaleH = child->payload.h00372c40.scaleH + step;
            if (child->payload.h00372c40.scaleH <= -10.0f + step && step < 0.0f) {
                child->payload.h00372c40.scaleH = 10.0f;
            }
            if (!(child->payload.h00372c40.scaleH < 10.0f + step) && !(step <= 0.0f)) {
                child->payload.h00372c40.scaleH = -10.0f;
            }
            if (child->payload.h00372c40.scaleH < -10.0f) {
                child->payload.h00372c40.scaleH = -10.0f;
            }
            if (!(child->payload.h00372c40.scaleH <= 10.0f)) {
                child->payload.h00372c40.scaleH = 10.0f;
            }
            break;
        }
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
        menu->node->editFlag = 0;
        printf("edit end\n");
        return 0;
    }
    return 1;
}


/* Detail page of the DAT column for kinds that carry sprite-like data: a switch on the node kind; for TMX (24) it
 * runs the sprite editor evtMenuEditSpriteChild (X, Y, R/G/B/A, BLEND SEMI / ADD / SUB, ScaleW, ScaleH; Circle =
 * "edit end") and ends when that returns 0; the 0x10 / 0x11 kinds wait while an edit window is open, the other listed
 * kinds keep the page open, the default arm ends it on Start; ending kills the edit window and returns 1.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00373590
u32 evtMenuSpritePage(u32 unusedColumn, u32 unusedRow, EvtEventWork* menu)
{
  s32 kind;
  s8 result;

  result = 1;
  kind = menu->node->kind;
  evtMenuGetSelectedChild(menu);
  switch (kind) {
  case EVT_NODE_KIND_BLUR2:
  case EVT_NODE_KIND_MBLUR:
  case EVT_NODE_KIND_DBLUR:
  case EVT_NODE_KIND_RBLUR:
  case EVT_NODE_KIND_HBLUR:
    break;

  case EVT_NODE_KIND_FILTER:
    if (menu->editWindow == 0) {
      return result;
    }
    break;

  case EVT_NODE_KIND_MFILTER:
    if (menu->editWindow == 0) {
      return result;
    }
    break;

  case EVT_NODE_KIND_TMX:
    result = evtMenuEditSpriteChild(menu);
    break;

  case EVT_NODE_KIND_RAIN:
  case EVT_NODE_KIND_FADE:
    break;

  default:
    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_START) != 0) {
      result = 0;
    }
    break;
  }
  if (!result) {
    KwlnTask* window = menu->editWindow;
    if (window != NULL) {
      dds3KillProcess(window, 1);
      menu->editWindow = 0;
    }
    return 1;
  }
  return 0;
}


/* measured: evtMenuEditWindowPage 11 -> 0 nd with opt_dead_assignments off (retail keeps the cleared RwV3d of page 4, which nothing reads; the pragma
 * also puts the page-4 camera offset's constant load ahead of the loads). */
#pragma push
#pragma opt_dead_assignments off
/* Update values and previews by window kind. With a window open, Circle closes it and returns -1 to cancel, taking
 * priority over Cross (close and return 1 for commit). Start also requests commit for unhandled kinds. Return 0 to
 * keep editing. */
// FUN_00373700
s32 evtMenuEditWindowPage(u32 unusedColumn, u32 unusedRow, EvtEventWork* menu)
{
    s32 result;
    f32 moveStep;
    f32 turnStep;
    s32 kind;
    EvtChildNode* child;
    RwV3d* position;
    RwV3d* aim;
    u16* table;
    s32* count;
    u32* index;
    s32* value;
    RwV3d at;
    RwV3d right;
    RwV3d angles;
    RwRGBAReal ambient;
    RwRGBAReal directional;
    RwMatrix matrix;
    RwLine line;
    RwMatrix viewMatrix;
    RwMatrix cameraMatrix;
    ResrcType07* snapshot;
    Resrc* res;
    RwCamera* camera;
    u32 page;

    result = 1;
    moveStep = 5.0f;
    turnStep = 2.0f;
    page = menu->value16c;
    switch (page) {
    case EVT_EDIT_WINDOW_BUSTUP:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        menu->fields.i[2] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_BUSTUP_ROW_NUMBER);
        menu->fields.i[3] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_BUSTUP_ROW_OUTFIT);
        menu->fields.i[4] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_BUSTUP_ROW_EXPRESSION);
        mtMiscRequestDebugQuad(menu, menu->fields.i[0], menu->fields.i[1]);
        break;
    case 1:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        menu->fields.i[2] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 2);
        mtMiscRequestDebugQuad(menu, menu->fields.i[0], menu->fields.i[1]);
        break;
    case EVT_EDIT_WINDOW_FIELD_NO:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        menu->fields.i[2] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_FIELD_NO_ROW_FBN);
        menu->fields.i[3] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_FIELD_NO_ROW_ENV);
        break;
    case EVT_EDIT_WINDOW_PC_CONTROL:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        break;
    case EVT_EDIT_WINDOW_USE_COUNTER:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        break;
    case EVT_EDIT_WINDOW_LIGHT:
        menu->fields.f[0] = *sdkLboxGetFloatValuePtr(menu->editWindow, 0);
        menu->fields.f[1] = *sdkLboxGetFloatValuePtr(menu->editWindow, 1);
        menu->fields.f[2] = *sdkLboxGetFloatValuePtr(menu->editWindow, 2);
        menu->fields.f[3] = *sdkLboxGetFloatValuePtr(menu->editWindow, 3);
        menu->fields.f[4] = *sdkLboxGetFloatValuePtr(menu->editWindow, 4);
        menu->fields.f[5] = *sdkLboxGetFloatValuePtr(menu->editWindow, 5);
        menu->fields.f[6] = (f32)*(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_LIGHT_ROW_DIR_Y);
        menu->fields.f[7] = (f32)*(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_LIGHT_ROW_DIR_X);
        ambient.r = menu->fields.f[0];
        ambient.g = menu->fields.f[1];
        ambient.b = menu->fields.f[2];
        ambient.a = 0.0f;
        directional.r = menu->fields.f[3];
        directional.g = menu->fields.f[4];
        directional.b = menu->fields.f[5];
        directional.a = 0.0f;
        angles.y = menu->fields.f[6];
        angles.x = menu->fields.f[7];
        angles.z = 0.0f;
        evtLightBurstApply(menu->lightBurst, &ambient, &directional, &angles);
        {
            RwV3d unused = {0.0f, 0.0f, 0.0f};

            camera = kwlnGetMainCamera();
            evtBuildLightDirMatrix(&matrix, &angles);
            if (camera != NULL) {
                RwV3d shift;
                RwMatrix* ltm = RwFrameGetLTM(camera->object.object.parent);

                shift.x = ltm->pos.x + 40.0f * ltm->at.x;
                shift.y = ltm->pos.y + 40.0f * ltm->at.y;
                shift.z = ltm->pos.z + 40.0f * ltm->at.z;
                RwMatrixTranslate(&matrix, &shift, rwCOMBINEPOSTCONCAT);
            }
        }
        mtMiscRequestDebugAxes(10.0f, menu, &matrix);
        evtMenuFlyCameraStep(menu);
        break;
    case 5:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 2);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 3);
        menu->fields.i[2] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 4);
        menu->fields.i[3] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 5);
        menu->fields.i[4] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[5] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        break;
    case EVT_EDIT_WINDOW_EFFECT_CREATE:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        menu->fields.i[2] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_EFFECT_CREATE_ROW_DRAW_2D);
        break;
    case EVT_EDIT_WINDOW_EFFECT_MOVE:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        break;
    case EVT_EDIT_WINDOW_MOVE_POSITION: {
        RwV3d hit;
        RwV3d viewPosition;
        RwV3d viewAngles;

        kind = menu->node->kind;
        child = evtMenuGetSelectedChild(menu);
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) {
            moveStep *= 5.0f;
            turnStep *= 5.0f;
        }
        evtMenuFlyCameraStep(menu);
        evtGetCameraFlatAxes(&at, &right);
        evtMenuGetMovePosWindowVectors(&position, &aim);
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP) {
            position->x = position->x + at.x * moveStep;
            position->y = position->y + at.y * moveStep;
            position->z = position->z + at.z * moveStep;
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN) {
            position->x = position->x - at.x * moveStep;
            position->y = position->y - at.y * moveStep;
            position->z = position->z - at.z * moveStep;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT) {
            position->x = position->x - right.x * moveStep;
            position->y = position->y - right.y * moveStep;
            position->z = position->z - right.z * moveStep;
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT) {
            position->x = position->x + right.x * moveStep;
            position->y = position->y + right.y * moveStep;
            position->z = position->z + right.z * moveStep;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_L1) {
            position->y = position->y + moveStep / 2.0f;
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_L2) {
            position->y = position->y - moveStep / 2.0f;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_R1) {
            aim->y = aim->y - turnStep;
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_R2) {
            aim->y = aim->y + turnStep;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_SELECT) {
            gEvtSavedPosition = *position;
            gEvtSavedTarget = *aim;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_START) {
            *position = gEvtSavedPosition;
            *aim = gEvtSavedTarget;
        }
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L3) {
            printf("pad l3 nyuuryoku\n");
            if ((kind == EVT_NODE_KIND_P3EFF && child->payload.kindP3eff.mode == EVT_P3EFF_CREATE && child->payload.kindP3eff.byte03P3eff == 1) ||
                kind == EVT_NODE_KIND_UNIT || kind == EVT_NODE_KIND_PACK_UNIT) {
                evtMainToggleCameraMode(menu);
            }
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_SQUARE) {
            line.start = *position;
            line.end = *position;
            line.end.y = line.end.y - 1000.0f;
            if (K_FldFrame_Raycast(line, &hit) == 1) {
                *position = hit;
            }
        }
        viewPosition = *position;
        viewAngles = *aim;
        MT_Scene_WrapAngles(&viewAngles.x);
        aim->x = viewAngles.x;
        aim->y = viewAngles.y;
        aim->z = viewAngles.z;
        viewMatrix = MT_Scene_BuildResMatrix(&viewPosition, &viewAngles);
        mtMiscRequestDebugAxes(100.0f, menu, &viewMatrix);
        break;
    }
    case EVT_EDIT_WINDOW_KUBI_ROT: {
        RwV3d cameraPosition;
        RwV3d cameraAngles;

        evtMenuFlyCameraStep(menu);
        evtMenuGetKubiWindowVectors(&position, &aim);
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT) {
            aim->y = aim->y - 2.0f;
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT) {
            aim->y = aim->y + 2.0f;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP) {
            aim->x = aim->x + 2.0f;
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN) {
            aim->x = aim->x - 2.0f;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_SELECT) {
            aim->x = 0.0f;
            aim->y = 0.0f;
        }
        cameraPosition = *position;
        cameraAngles = *aim;
        MT_Scene_WrapAngles(&cameraAngles.x);
        aim->x = cameraAngles.x;
        aim->y = cameraAngles.y;
        aim->z = cameraAngles.z;
        cameraMatrix = MT_Scene_BuildResMatrix(&cameraPosition, &cameraAngles);
        mtMiscRequestDebugAxes(100.0f, menu, &cameraMatrix);
        break;
    }
    case 18:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        break;
    case EVT_EDIT_WINDOW_PADACT:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        menu->fields.i[2] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_PADACT_ROW_ON_TIME);
        menu->fields.i[3] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_PADACT_ROW_OFF_TIME);
        break;
    case EVT_EDIT_WINDOW_UNIT_ALPHA:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        menu->fields.i[2] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_UNIT_ALPHA_ROW_SPECIAL);
        break;
    case EVT_EDIT_WINDOW_EFFECT_ALPHA:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.i[1] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 1);
        menu->fields.i[2] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, EVT_EDIT_EFFECT_ALPHA_ROW_ALPHA);
        break;
    case EVT_EDIT_WINDOW_UNIT_SCALE:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        menu->fields.f[1] = *sdkLboxGetFloatValuePtr(menu->editWindow, 1);
        break;
    case EVT_EDIT_WINDOW_SPU_FILE:
        menu->fields.i[0] = *(s32*)sdkLboxGetValuePtr(menu->editWindow, 0);
        break;
    case EVT_EDIT_WINDOW_CAMERA_DIRECT:
        snapshot = (ResrcType07*)MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY);
        if (snapshot != NULL) {
            snapshot->base.position.x = menu->fields.f[0];
            snapshot->base.position.y = menu->fields.f[1];
            snapshot->base.position.z = menu->fields.f[2];
            snapshot->base.rotation.x = menu->fields.f[3];
            snapshot->base.rotation.y = menu->fields.f[4];
            snapshot->fov = menu->fields.f[5];
            evtMenuUpdateDebugCamera(menu);
            menu->fields.f[0] = snapshot->base.position.x;
            menu->fields.f[1] = snapshot->base.position.y;
            menu->fields.f[2] = snapshot->base.position.z;
            menu->fields.f[3] = snapshot->base.rotation.x;
            menu->fields.f[4] = snapshot->base.rotation.y;
            menu->fields.f[5] = snapshot->fov;
        }
        break;
    case EVT_EDIT_WINDOW_UNIT_PICK:
        table = NULL;
        evtMenuFlyCameraStep(menu);
        evtMenuGetUnitPickState(&table, &count, &index, &value);
        res = MT_Scene_GetRes(table[*index]);
        if (res != NULL) {
            mtMiscRequestSphereMarker(45.0f, menu, &res->position);
        }
        if (evtMenuGetUnitPickRow() == 1) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                if (*index == *count - 1) {
                    *index = 0;
                } else {
                    *index = *index + 1;
                }
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                if (*index == 0) {
                    *index = *count - 1;
                } else {
                    *index = *index - 1;
                }
            }
        }
        break;
    default:
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_START) {
            result = 0;
        }
        break;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
        if (menu->editWindow != 0) {
            kwlnTaskDestroyWithHierarchy(menu->editWindow);
            menu->editWindow = 0;
            switch (page) {
            case EVT_EDIT_WINDOW_LIGHT:
                evtLightBurstRelease(menu->lightBurst);
                break;
            case EVT_EDIT_WINDOW_CAMERA_DIRECT:
                evtRestoreDebugCameraSnapshot(menu, 2);
                break;
            case EVT_EDIT_WINDOW_MOVE_POSITION:
                evtSetCameraMode(menu, EVT_CAMERA_MODE_SECONDARY);
                break;
            }
            return -1;
        }
    } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) && menu->editWindow != 0) {
        switch (page) {
        case EVT_EDIT_WINDOW_MOVE_POSITION:
            evtSetCameraMode(menu, EVT_CAMERA_MODE_SECONDARY);
            break;
        }
        kwlnTaskDestroyWithHierarchy(menu->editWindow);
        menu->editWindow = 0;
        return 1;
    }
    if (result == 0) {
        if (menu->editWindow != 0) {
            dds3KillProcess(menu->editWindow, 1);
            menu->editWindow = 0;
        }
        return 1;
    }
    return 0;
}
#pragma pop


/* The resource picker walks the list of the selected type: its word at 0x104 is the type-10 resource's model (ResrcModelFld) or the effect object of an
 * effect resource (ResrcEffect). */
typedef struct EvtMenuResource {
    Resrc base;            // 0x00
    s8 mode;               // 0x100
    u8 pad_0101[3];
    union /* tagged: base.resTypeId */ {   // 0x104
        Model* model;      // type 10
        void* effect;      // type 11 and the other effect resources
    } handle;
} EvtMenuResource;

/* Draws the rows of the resource pick list (one row per call, index = third argument). */
// FUN_003747A0
void evtMenuResourcePickDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  ResrcManager* manager;
  EvtMenuResource* res;
  s32 selected;
  s32 count;
  u32 style;
  u32 type;
  void* handle;
  RwRGBA packColor;
  RwRGBA effectColor;
  char text[72];
  RwRGBA* packed;
  f32 depth;

  selected = menu->listTop + menu->cursorRow;
  if (index == selected) {
    style = 4;
  }
  else {
    style = 0;
  }

  if (index == 0) {
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "-------");
  }
  else {
    manager = MT_Scene_GetResManager();
    if (manager != 0) {
      if (menu->listTop + menu->cursorRow == 0) {
        if (menu->listResType == RESRC_TYPE_MODELFLD) {
          if (menu->colorHandle != 0) {
            mdlSetColor(menu->colorHandle,&menu->packedColor);
            menu->colorHandle = 0;
          }
        }
        else if ((menu->listResType == 0xb) && (menu->packedHandle != 0)) {
          mdlEffectSetPackedColor(menu->packedHandle,&menu->packedColor);
          menu->packedHandle = 0;
        }
      }
      count = 0;
      for (type = 0; (int)type < 0x16; type = type + 1) {
        if (menu->listResType == type) {
          for (res = (EvtMenuResource *)resrcMngGetListHead(manager,(u8)type); res != NULL;
               res = (EvtMenuResource *)res->base.next) {
            count = count + 1;
            if ((count == menu->listTop + menu->cursorRow) && (res != NULL)) {
              if (menu->listResType == RESRC_TYPE_MODELFLD) {
                packColor = sEvtResPickModelFlashColor;
                handle = menu->colorHandle;
                if (handle != res->handle.model) {
                  if (handle != 0) {
                    mdlSetColor(handle,&menu->packedColor);
                    menu->colorHandle = 0;
                  }
                  packed = mdlGetColor(res->handle.model);
                  menu->packedColor = *packed;
                  menu->colorHandle = res->handle.model;
                  mdlSetColor(res->handle.model,&packColor);
                }
              }
              else if (menu->listResType == 0xb) {
                effectColor = sEvtResPickEffectFlashColor;
                handle = menu->packedHandle;
                if (handle != res->handle.effect) {
                  if (handle != 0) {
                    mdlEffectSetPackedColor(handle,&menu->packedColor);
                    menu->packedHandle = 0;
                  }
                  mdlEffectGetPackedColor(res->handle.effect,&menu->packedColor);
                  menu->packedHandle = res->handle.effect;
                  mdlEffectSetPackedColor(res->handle.effect,&effectColor);
                }
              }
              else {
                mtMiscRequestSphereMarker(50.0f,menu,&res->base.position);
              }
            }
            if (count == index) {
              sprintf(text,"RESID  %d",res->base.resTypeId & 0x3ff);
              depth = evtMenuLayerDepth(menu->layer);
              evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "%s", text);
              return;
            }
          }
        }
      }
    }
  }
  return;
}


/* Resource picker: lists the scene resources of type menu->listResType (row 0 = "-------" none, then "RESID  %d" for
 * each) with the cursor at menu->listTop + cursorRow, previewing the highlighted one (colour flash on models of type
 * 10 / effects of type 11, a position marker otherwise); Cross confirms, Circle cancels. On leave it restores the preview colour of a type-10 model (when its handle at
 * +0x860 is set) and clears that handle; the type-11 colour is restored separately when the pick changes to none or another effect.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00374AF0
s32 evtMenuResourcePickPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 resourceCount;
    s32 result;
    s32 maxVisible;
    s32 itemCount;

    maxVisible = 13;
    resourceCount = MT_Scene_GetTotalResInList(menu->listResType);
    evtMenuDrawList(column, row, 12, 13, menu->listTop, resourceCount + 1, menu, 0, evtMenuResourcePickDrawRow);
    if (menu->state != EVT_MENU_PAGE_RESOURCE_PICK) {
        return 0;
    }
    if (resourceCount + 1 < 13) {
        maxVisible = resourceCount + 1;
    }
    evtMenuFlyCameraStep(menu);
    itemCount = resourceCount + 1;
    evtMenuMoveListCursor(&menu->listTop, &menu->cursorRow, itemCount, maxVisible, 0, HPAD_BTN_DOWN, HPAD_BTN_UP);
    evtMenuMoveListCursor(NULL, NULL, 1, 1, 0, HPAD_BTN_RIGHT, HPAD_BTN_LEFT);
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        result = 1;
    } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
        result = -1;
    } else {
        result = 0;
    }
    if ((result == -1 || result == 1) && menu->listResType == RESRC_TYPE_MODELFLD && menu->colorHandle != 0) {
        mdlSetColor(menu->colorHandle, &menu->packedColor);
        menu->colorHandle = 0;
    }
    return result;
}


// FUN_00374C90
u32 evtMenuEventSelectDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
  f32 depth;
  char text[32];

  sprintf(text,"[E%3d_%03d.PM1+2+3]",gEvtMajorNo,gEvtMinorNo);
  depth = evtMenuLayerDepth(menu->layer);
  evtMenuDrawText(column * 0xc,row * 0xc,depth,0,"%s",text);
  return 2;
}


/* measured: default nd 57 -> nd 0 with opt_lifetimes on. */
#pragma push
#pragma opt_lifetimes on
/* Draws the rows of the event number select page (one row per call, index = third argument). */
// FUN_00374D30
void evtMenuEventSelectDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  s32 style;
  f32 depth;
  s32 y;

  style = 0;
  if (menu->word12c == index) {
    style = 4;
  }

  switch (index) {
  case 0:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0xe, " EVENT");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 8) * 0xc, y, depth, style, "%3d", (u32)gEvtMajorNo);
    break;
  case 1:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0xe, "   CUT");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 8) * 0xc, y, depth, style, "%03d", (u32)gEvtMinorNo);
    break;
  case 2:
    break;
  case 3:
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " L,R = NO-+");
    break;
  case 4:
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " U,D = SELECT");
    break;
  case 5:
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " RR  = ENTER");
    break;
  case 6:
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " RD  = CANCEL");
    break;
  case 7:
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " RL  = SET 600");
    break;
  }
}
#pragma pop
#pragma opt_lifetimes reset


/* Event picker: two numbers (gEvtMajorNo 0..999 and gEvtMinorNo 1..999, menu->word12c says which is edited, Up/Down
 * toggles) shown as "[E%3d_%03d.PM1+2+3]", " EVENT %3d  CUT %03d"; L,R = +-1, L1,R1 = +-10; Cross confirms, Circle
 * cancels, Square sets 600.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00375000
s32 evtMenuEventSelectPage(s32 column, s32 row, EvtEventWork* menu)
{
    u16 repeat;
    u16 buttons;

    evtMenuDrawList(column, row, 18, 11, 0, 8, menu, evtMenuEventSelectDrawTitle, evtMenuEventSelectDrawRow);
    if (menu->state != EVT_MENU_PAGE_EVENT_SELECT) {
        return 0;
    }

    if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_UP)) {
        menu->word12c ^= 1;
    }
    if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_DOWN)) {
        menu->word12c ^= 1;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_LEFT) {
        switch (menu->word12c) {
        case 0:
            if (gEvtMajorNo > 0) {
                gEvtMajorNo--;
            }
            break;
        case 1:
            if (gEvtMinorNo > 1) {
                gEvtMinorNo--;
            }
            break;
        }
    }

    if (repeat & HPAD_BTN_RIGHT) {
        switch (menu->word12c) {
        case 0:
            if (gEvtMajorNo < 999) {
                gEvtMajorNo++;
            }
            break;
        case 1:
            if (gEvtMinorNo < 999) {
                gEvtMinorNo++;
            }
            break;
        }
    }

    if (repeat & HPAD_BTN_L1) {
        switch (menu->word12c) {
        case 0:
            gEvtMajorNo -= 10;
            break;
        case 1:
            if (gEvtMinorNo > 1) {
                gEvtMinorNo -= 10;
                if (gEvtMinorNo < 1) {
                    gEvtMinorNo = 1;
                }
            }
            break;
        }
    }

    if (repeat & HPAD_BTN_L2) {
        switch (menu->word12c) {
        case 0:
            gEvtMajorNo -= 100;
            break;
        case 1:
            gEvtMinorNo -= 100;
            break;
        }
    }

    if (repeat & HPAD_BTN_R1) {
        switch (menu->word12c) {
        case 0:
            gEvtMajorNo += 10;
            break;
        case 1:
            gEvtMinorNo += 10;
            break;
        }
    }

    if (repeat & HPAD_BTN_R2) {
        switch (menu->word12c) {
        case 0:
            gEvtMajorNo += 100;
            break;
        case 1:
            gEvtMinorNo += 100;
            break;
        }
    }

    if (gEvtMajorNo >= 1000) {
        gEvtMajorNo = 999;
    }
    if (gEvtMajorNo < 0) {
        gEvtMajorNo = 0;
    }
    if (gEvtMinorNo < 1) {
        gEvtMinorNo = 1;
    }
    if (gEvtMinorNo >= 1000) {
        gEvtMinorNo = 999;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00375350
u32 evtMenuFloatValueDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "VALUE CHANGE.");
    return 2;
}


/* Draws the rows of the float value page (one row per call, index = third argument). */
// FUN_003753C0
void evtMenuFloatValueDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    f32 depth;
    f64 valueText;

    switch (index) {
    case 0:
        depth = evtMenuLayerDepth(menu->layer);
        valueText = menu->value;
        evtMenuDrawText(column * 12, row * 12, depth, 4, "     %.1f", valueText);
        break;
    case 1:
        break;
    case 2:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " L,R = VALUE-+0.1");
        break;
    case 3:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " U,D = VALUE-+1.0");
        break;
    case 4:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RR  = ENTER");
        break;
    case 5:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RD  = CANCEL");
        break;
    }
}


// b210 floor: the remaining nd19 is callback argument setup ordering at +0x1c..+0x34;
// the clamp/input body and its 332-byte object otherwise match retail instruction-for-instruction.
/* Float value page: edits menu->value between minimum and maximum (L,R = +-0.1, U,D = +-1.0, shown "%.1f"); Cross
 * confirms, Circle cancels. Opened for the camera FOVY field (degrees).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00375590
u32 evtMenuFloatValuePage(s32 column, s32 row, EvtEventWork* menu)
{
    u32 result;
    float step;
    evtMenuDrawList(column,row,0x16,9,0,1,menu,(code *)evtMenuFloatValueDrawTitle,
        (code *)evtMenuFloatValueDrawRow);
    if (menu->state != EVT_MENU_PAGE_FLOAT_VALUE) {
        result = 0;
    }
    else {
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
            result = 1;
        }
        else {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                result = 0xffffffff;
            }
            else {
                step = 0.0f;
                if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0) {
                    step = (-0.1f);
                }
                else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) {
                    step = 0.1f;
                }
                if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0) {
                    step = -1.0;
                }
                else {
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0) {
                        step = 1.0;
                    }
                }
                menu->value = menu->value + step;
                if (menu->value < menu->minimum) {
                    menu->value = menu->minimum;
                }
                if (!(menu->value < menu->maximum)) {
                    menu->value = menu->maximum;
                }
                result = 0;
            }
        }
    }
    return result;
}


// FUN_003756E0
u32 evtMenuIntValueDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "VALUE CHANGE.");
    return 2;
}


/* Draws the rows of the integer value page (one row per call, index = third argument). */
// FUN_00375750
void evtMenuIntValueDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    f32 depth;
    switch (index) {
    case 0:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 4, "     %d", menu->value16c);
        break;
    case 1:
        break;
    case 2:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " L,R = VALUE-+");
        break;
    case 3:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " U,D = VALUE-+10");
        break;
    case 4:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RR  = ENTER");
        break;
    case 5:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RD  = CANCEL");
        break;
    }
}


/* Integer value page: edits menu->value16c between lowerBound and upperBound (L,R = +-1, U,D = +-10); Cross confirms,
 * Circle cancels.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00375900
u32 evtMenuIntValuePage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 delta;
    u32 result;

    evtMenuDrawList(column, row, 0x16, 9, 0, 1, menu, (code *)evtMenuIntValueDrawTitle, (code *)evtMenuIntValueDrawRow);
    if (menu->state != EVT_MENU_PAGE_INT_VALUE) {
        result = 0;
    }
    else {
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
            result = 1;
        }
        else {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                result = 0xffffffff;
            }
            else {
                delta = 0;
                if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0) {
                    delta = -1;
                }
                else {
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) {
                        delta = 1;
                    }
                }
                if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0) {
                    delta = -10;
                }
                else {
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0) {
                        delta = 10;
                    }
                }
                menu->value16c += delta;
                if (menu->value16c < menu->lowerBound) {
                    menu->value16c = menu->lowerBound;
                }
                if (menu->value16c >= menu->upperBound) {
                    menu->value16c = menu->upperBound;
                }
                result = 0;
            }
        }
    }
    return result;
}


// FUN_00375A40
u32 evtMenuFrameValueDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "FRAME CHANGE.");
    return 2;
}


/* Draws the rows of the frame value page (one row per call, index = third argument). */
// FUN_00375AB0
void evtMenuFrameValueDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    f32 depth;
    switch (index) {
    case 0:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, "     %d", menu->value16c);
        break;
    case 1:
        break;
    case 2:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " L,R = FRMAE-+");
        break;
    case 3:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " U,D = FRAME-+10");
        break;
    case 4:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, "L1,R1= FRAME-+100");
        break;
    case 5:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RR  = ENTER");
        break;
    case 6:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RD  = CANCEL");
        break;
    case 7:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RL  = NOW FRAME");
        break;
    case 8:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " ST  = CAMERA FOCUS");
        break;
    case 9:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, "         /UNLOCK");
        break;
    }
}


/* Frame number page: shows menu->value16c between lowerBound and upperBound; L,R = +-1, U,D = +-10, L1,R1 = +-100,
 * Square = the current frame, Start toggles camera focus / unlock; applies the scene visibility for the chosen frame
 * (evtMainRefreshResourcesPaused); Cross confirms, Circle cancels.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00375D70
u32 evtMenuFrameValuePage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 step;

    evtMenuDrawList(column, row, 0x16, 0xb, 0, 1, menu, evtMenuFrameValueDrawTitle, evtMenuFrameValueDrawRow);
    if (menu->state != EVT_MENU_PAGE_FRAME_VALUE) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
        return -1;
    }
    step = 0;
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
        step = -1;
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
        step = 1;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        step = -10;
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        step = 10;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
        step = -100;
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
        step = 100;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SQUARE) {
        step = menu->frame - menu->value16c;
    }
    menu->value16c += step;
    if (menu->value16c < menu->lowerBound) {
        menu->value16c = menu->lowerBound;
    }
    if (menu->value16c >= menu->upperBound) {
        menu->value16c = menu->upperBound;
    }
    if ((gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_START) && menu->frame != menu->value16c) {
        menu->frame = menu->value16c;
        evtMainRefreshResourcesPaused(menu);
    }
    return 0;
}

/* measured: evtMenuChildListDrawTitle nd 11 -> 0 with opt_propagation off; the loop
 * index clears after the node kind is loaded, as in retail. */
#pragma push
#pragma opt_propagation off
/* Draws the column header line of the child list (START, LENG, ALPHA, ... per node kind). */
// FUN_00375F30
u32 evtMenuChildListDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    const EvtMenuLabelRow* labelRow;
    s32 index;
    s32 y;
    s32 kind = menu->node->kind;

    index = 0;
    labelRow = &gEvtMenuLabelRows[kind];
    y = row * 12;
    while (index < labelRow->count) {
        const s8* part = &labelRow->parts[index];
        s32 code = *part;
        f32 depth;

        if (code == 0x15) {
            menu->textCursor = sNullText;
            menu->textAdvance = 0;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, 0xe, "%s", menu->textCursor);
            column += menu->textAdvance;
        } else {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 12, y, depth, 0xe, "%s", gEvtFieldKindLabels[code]);
            column += sLabelPartWidth[*part];
        }
        index++;
    }
    return 1;
}
#pragma pop
#pragma opt_propagation reset


/* Draws one row of the child list: one formatted cell per column of the node kind, the cell contents chosen by the
 * column's field kind and the child's payload layout. */
// FUN_003760A0
void evtMenuDrawChildRow(s32 column, s32 row, s32 style, EvtChildNode* child, EvtEventWork* menu)
{
  const char* a1d8[2] = {"MOVE D", "ACTIVE"};
  const char* a160[4] = {"LOAD", "FADEOUT", "KUCHI", "MEPACHI"};
  const char* a1c8[3] = {"LOAD", "START", "RELEASE"};
  const char* a150[4] = {"CREATE", "MOVE D", "DELETE", "ALPHA"};
  const char* a1c0[2] = {"START", "STOP"};
  const char* a1b8[2] = {"R", "E"};
  const char* a1b0[2] = {"CAPTURE", "DRAW"};
  const char* a1a0[3] = {"D", "M", "P"};
  const char* a190[3] = {"S", "N", "F"};
  const char* a188[2] = {"MES WAIT", "FADEOUT WAIT"};
  const char* a180[2] = {"STOP", "NOSTOP"};
  const char* a178[2] = {"NO KEYFREE", "KEYFREE"};
  const char* a130[6] = {"KAZE", "KAZEGIMI", "HIROU", "TUUJOU", "KOUTYOU", "ZEKKOUTYOU"};
  const char* label;
  s32 value = 0;
  s32 kind;
  s32 i;
  s32 current;
  const s8* part;
  s32 y;
  const EvtMenuLabelRow* labelRow;

  kind = menu->node->kind;
  i = 0;
  labelRow = &gEvtMenuLabelRows[kind];
  y = row * 12;
  while (i < labelRow->count) {
    if (menu->childCursor158 == i) {
      current = style;
    } else {
      current = 0;
    }
    part = &labelRow->parts[i];
    switch (*part) {
    case EVT_FIELD_START:
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%4d", child->start + menu->node->frameOffset);
      break;
    case EVT_FIELD_END:
      switch (kind) {
      case EVT_NODE_KIND_D3P:
        value = child->payload.kindD3p.half02;
        break;
      case EVT_NODE_KIND_EPL:
        value = child->payload.kindEpl.half02;
        break;
      case EVT_NODE_KIND_BED:
        value = child->payload.kindBed.half00Bed;
        break;
      case EVT_NODE_KIND_MG1:
      case EVT_NODE_KIND_MG2:
        value = child->payload.kindMg1.half02Mg1;
        break;
      case EVT_NODE_KIND_CTL_CAM:
        value = child->payload.kindCtlCam.half00;
        break;
      }
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%4d", value);
      break;
    case EVT_FIELD_FADE:
      switch (kind) {
      case EVT_NODE_KIND_D3P:
      case EVT_NODE_KIND_MG1:
      case EVT_NODE_KIND_MG2:
      case EVT_NODE_KIND_EPL:
        value = child->duration;
        break;
      }
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%4d", value);
      break;
    case EVT_FIELD_LENG:
      switch (kind) {
      case EVT_NODE_KIND_SLIGHT:
        if (menu->node->byte22 != EVT_SLIGHT_TARGET_RESOURCE) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " ---");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%4d", child->duration);
        }
        break;
      default:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%4d", child->duration);
        break;
      }
      break;
    case EVT_FIELD_DAT:
      if (kind == EVT_NODE_KIND_KOMA && child->payload.kindTmx.byte00Tmx != 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " x ");
      } else if (kind == EVT_NODE_KIND_KOMA && child->payload.kindTmx.byte00Tmx == 0) {
        s32 sub = child->payload.kindKoma.byte10;
        if (sub == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "D..");
        } else if (sub == 1) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "R..");
        }
      } else {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "...");
      }
      break;
    case EVT_FIELD_SOFTEN_BIAS:
      /* kind by layout: no kind row selects part 14; SLIGHT's floats match */
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%.1f %.2f", child->payload.kindSlight.float00, child->payload.kindSlight.float04);
      break;
    case EVT_FIELD_RANGE:
      switch (kind) {
      case EVT_NODE_KIND_QUAKE:
        value = child->payload.kindQuake.half00;
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%4d", value);
        break;
      }
      break;
    case EVT_FIELD_ALPHA:
      switch (kind) {
      case EVT_NODE_KIND_BLUR:
        value = child->payload.kindBlur.half00;
        break;
      case EVT_NODE_KIND_FF:
        value = child->payload.kindFf.half02;
        break;
      case EVT_NODE_KIND_RENDERTEX:
        value = child->payload.kindRendertex.half02;
        break;
      }
      if (kind == EVT_NODE_KIND_RENDERTEX && child->payload.kindFade.half00 == 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "  x");
      } else {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%4d", value);
      }
      break;
    case EVT_FIELD_SCALE:
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%4d", child->payload.kindStage.half02);
      break;
    case EVT_FIELD_HOKAN:
      switch (kind) {
      case EVT_NODE_KIND_BLUR:
        value = child->payload.kindBlur.half04;
        break;
      case EVT_NODE_KIND_SLIGHT:
        value = child->value;
        break;
      case EVT_NODE_KIND_SFOG:
      case EVT_NODE_KIND_BLUR2:
      case EVT_NODE_KIND_MBLUR:
      case EVT_NODE_KIND_FILTER:
      case EVT_NODE_KIND_MFILTER:
      case EVT_NODE_KIND_DBLUR:
      case EVT_NODE_KIND_RBLUR:
      case EVT_NODE_KIND_HBLUR:
        value = child->payload.kindSfog.half00;
        break;
      case EVT_NODE_KIND_TMX:
        value = child->payload.kindTmx.byte00Tmx;
        break;
      case EVT_NODE_KIND_RAIN:
        value = child->payload.kindRain.half04;
        break;
      }
      if (value != 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON ");
      } else {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
      }
      break;
    case EVT_FIELD_MODE:
      switch (kind) {
      case EVT_NODE_KIND_FF:
        switch (child->payload.kindFf.half00) {
        case 0:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "NORMAL");
          break;
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ADD");
          break;
        case 2:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "SUB");
          break;
        }
        break;
      case EVT_NODE_KIND_FADE:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", sFadeRowNames[child->payload.kindFade.half00]);
        break;
      case EVT_NODE_KIND_ADX_BGM:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", sAdxBgmRowNames[child->payload.kindAdxBgm.half00]);
        break;
      case EVT_NODE_KIND_UNIT:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", sUnitRowNames[child->payload.kindUnit.mode]);
        break;
      case EVT_NODE_KIND_PACK_UNIT:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", sUnitRowNames[child->payload.kindPackUnit.mode]);
        break;
      case EVT_NODE_KIND_CTL_CAM:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a1d8[child->payload.kindCtlCam.byte02]);
        break;
      case EVT_NODE_KIND_FIELDEFF:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", gEvtFieldeffModeNames[child->payload.kindFieldeff.mode]);
        break;
      case EVT_NODE_KIND_B_UP:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a160[child->payload.kindBUp.mode]);
        break;
      case EVT_NODE_KIND_KOMA:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a1c8[child->payload.kindKoma.byte00]);
        break;
      case EVT_NODE_KIND_P3EFF:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a150[child->payload.kindP3eff.mode]);
        break;
      case EVT_NODE_KIND_KEYFREE: {
        s32 sub = child->payload.kindKeyfree.byte00;
        if (sub < 2) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a178[sub]);
        }
        break;
      }
      case EVT_NODE_KIND_C_EVENT:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", gEvtCEventModeNames[child->payload.kindCEvent.mode]);
        break;
      case EVT_NODE_KIND_COND_ON:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a130[child->payload.kindCondOn.byte00]);
        break;
      case EVT_NODE_KIND_FIELDOBJ:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", gEvtFieldobjModeNames[child->payload.kindFieldobj.mode]);
        break;
      case EVT_NODE_KIND_PADACT:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a1c0[child->payload.kindPadact.mode]);
        break;
      case EVT_NODE_KIND_SLIGHT:
        if (child->payload.kindSlight.half0c == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " -- ");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "1STOP");
        }
        break;
      case EVT_NODE_KIND_ADX_SE:
        switch (child->payload.kindAdxSe.byte02) {
        case EVT_ADXSE_PLAY_CH0:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "PLAY SECH0");
          break;
        case EVT_ADXSE_STOP_CH0:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "STOP SECH0");
          break;
        case EVT_ADXSE_PLAY_CH1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "PLAY SECH1");
          break;
        case EVT_ADXSE_STOP_CH1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "STOP SECH1");
          break;
        }
        break;
      case EVT_NODE_KIND_TIMEI:
        if (child->payload.kindTimei.half02 == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "DOWN");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "UP");
        }
        break;
      case EVT_NODE_KIND_RENDERTEX:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a1b0[child->payload.kindRendertex.half00]);
        break;
      case EVT_NODE_KIND_BISTA:
        if (child->payload.kindBista.half00 == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " IN ");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " OUT ");
        }
        break;
      case EVT_NODE_KIND_TMX:
        if (child->payload.kindTmx.byte14 == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " HIGH ");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "LOW ");
        }
        break;
      case EVT_NODE_KIND_D3P:
      case EVT_NODE_KIND_EPL:
      case EVT_NODE_KIND_MG1:
      case EVT_NODE_KIND_MG2:
        if (child->payload.kindD3p.byte08D3p == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " OUT");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " IN");
        }
        break;
      case EVT_NODE_KIND_MOVIE:
        if (child->payload.kindMovie.byte04 == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "NORMAL");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "END STOP");
        }
        break;
      case EVT_NODE_KIND_WAIT:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a188[child->payload.kindWait.byte00]);
        break;
      case EVT_NODE_KIND_MESSAGE:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a180[child->payload.kindMessage.byte04]);
        break;
      }
      break;
    case EVT_FIELD_SW:
      switch (kind) {
      case EVT_NODE_KIND_LIGHT:
        value = child->payload.kindLight.half02;
        break;
      case EVT_NODE_KIND_FBOKASI:
        value = child->payload.kindFbokasi.half00;
        break;
      case EVT_NODE_KIND_RAIN:
        value = child->payload.kindRain.half00;
        break;
      }
      if (value != 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON");
      } else {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
      }
      break;
    case EVT_FIELD_PRE:
      switch (kind) {
      case EVT_NODE_KIND_MG1:
      case EVT_NODE_KIND_MG2:
        value = child->payload.kindMg1.byte01Mg1;
        break;
      case EVT_NODE_KIND_D3P:
      case EVT_NODE_KIND_EPL:
        value = child->payload.kindD3p.byte04D3p;
        break;
      }
      if (value != 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON");
      } else {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
      }
      break;
    case EVT_FIELD_FOVY:
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%.1f", 57.29578f * child->payload.kindCamera.float00Camera);
      break;
    case EVT_FIELD_NO:
      switch (kind) {
      case EVT_NODE_KIND_ADX_SE:
        value = child->payload.kindAdxSe.half00;
        break;
      case EVT_NODE_KIND_ADX_BGM:
        value = child->payload.kindAdxBgm.half02;
        break;
      case EVT_NODE_KIND_D3P:
        value = child->payload.kindD3p.byte05D3p;
        break;
      case EVT_NODE_KIND_EPL:
        value = child->payload.kindEpl.byte05;
        break;
      case EVT_NODE_KIND_FF:
        value = child->payload.kindFf.word04;
        break;
      case EVT_NODE_KIND_BED:
        value = child->payload.kindBed.byte04;
        break;
      case EVT_NODE_KIND_MESSAGE:
        value = child->payload.kindMessage.half00;
        break;
      case EVT_NODE_KIND_PADACT:
        break;
      case EVT_NODE_KIND_MOVIE:
        value = child->payload.kindMovie.half00;
        break;
      case EVT_NODE_KIND_TIMEI:
        value = child->payload.kindTimei.half00;
        break;
      case EVT_NODE_KIND_FADE:
        value = child->payload.kindFade.half02;
        break;
      case EVT_NODE_KIND_CAMERA:
        value = child->payload.kindCamera.half06;
        break;
      case EVT_NODE_KIND_JUMP:
        value = child->payload.kindJump.half00;
        break;
      }
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%d", value);
      break;
    case EVT_FIELD_INT:
      value = 0;
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%d", 0);
      break;
    case EVT_FIELD_LINK:
      switch (kind) {
      case EVT_NODE_KIND_D3P:
        value = child->payload.kindD3p.half06;
        break;
      case EVT_NODE_KIND_EPL:
        value = child->payload.kindEpl.half06;
        break;
      case EVT_NODE_KIND_LIGHT:
        value = child->payload.kindLight.half00;
        break;
      case EVT_NODE_KIND_BED:
        value = child->payload.kindBed.half02;
        break;
      }
      if (value < 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "-----------");
      } else {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%-.11s", menu->shortNames[value]);
      }
      break;
    case EVT_FIELD_MESSAGE:
      {
        s32 sub = child->payload.kindMessage.byte05;
        value = child->payload.kindMessage.half00;
        switch (sub) {
        case 0:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "D-%d", value & 0xfff);
          break;
        case 1:
        case EVT_MESSAGE_SOURCE_REF1:
        case EVT_MESSAGE_SOURCE_REF2:
        case EVT_MESSAGE_SOURCE_REF3:
        case EVT_MESSAGE_SOURCE_REF4:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "R%d+%d", sub - 1, value & 0xfff);
          break;
        case EVT_MESSAGE_SOURCE_JOUTYUU:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "J ");
          break;
        }
        switch (sub) {
        case 0:
        case 1:
        case EVT_MESSAGE_SOURCE_REF1:
        case EVT_MESSAGE_SOURCE_REF2:
        case EVT_MESSAGE_SOURCE_REF3:
        case EVT_MESSAGE_SOURCE_REF4: {
          s32 link = (value >> 12) & 0xf;
          if (link == 0) {
            evtMenuDrawText((column + 6) * 12, y, evtMenuLayerDepth(menu->layer), current, "N");
          } else {
            evtMenuDrawText((column + 6) * 12, y, evtMenuLayerDepth(menu->layer), current, "B%d", link - 1);
          }
          break;
        }
        }
      }
      break;
    case EVT_FIELD_FLAG:
      if (child->area.source == 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " - ");
      } else {
        switch (child->area.source) {
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "L(%d)=%d", child->area.key, child->area.expected);
          break;
        case EVT_COND_SOURCE_GLOBAL_FLAG:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "G (%d)=%d", child->area.key, child->area.expected);
          if (child->area.bank == EVT_FLAG_BANK_E) {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " E");
          } else if (child->area.bank == EVT_FLAG_BANK_C) {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " C");
          } else if (child->area.bank == EVT_FLAG_BANK_S) {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " S");
          }
          break;
        }
      }
      break;
    case EVT_FIELD_PARAM:
      switch (child->payload.kindUnit.mode) {
      case EVT_UNIT_MODE_DISP:
        if (child->payload.kindUnit.byte04Unit == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
        }
        break;
      case EVT_UNIT_MODE_SHADOW_ONOFF:
        if (child->payload.kindUnit.byte04Unit == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
        }
        break;
      case EVT_UNIT_MODE_MOTION_CHANGE:
        if (child->payload.kindUnit.byte12Unit == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "D(%d-%d)%s %d %d", child->payload.kindUnit.byte04Unit, child->payload.kindUnit.byte05Unit, a1b8[child->payload.kindUnit.byte06Unit], child->payload.kindUnit.byte07Unit, child->payload.kindUnit.half10Unit);
        } else if (child->payload.kindUnit.byte12Unit == 1) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "R(%d)%s %d %d", child->payload.kindUnit.byte05Unit, a1b8[child->payload.kindUnit.byte06Unit], child->payload.kindUnit.byte07Unit, child->payload.kindUnit.half10Unit);
        }
        break;
      case EVT_UNIT_MODE_POS_CHANGE_D:
        switch (child->payload.kindUnit.byte04Unit) {
        case 0:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "P ");
          break;
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "B ");
          break;
        case EVT_UNIT_POS_DIRECT:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "D ");
          break;
        }
        if (child->payload.kindUnit.byte04Unit != EVT_UNIT_POS_DIRECT) {
          switch (child->payload.kindUnit.byte05Unit) {
          case 0:
            evtMenuDrawText((column + 2) * 12, y, evtMenuLayerDepth(menu->layer), current, "S%d", child->payload.kindUnit.half06Unit + 1);
            if (child->payload.kindUnit.byte14Unit == 1) {
              evtMenuDrawText((column + 6) * 12, y, evtMenuLayerDepth(menu->layer), current, "L", child->payload.kindUnit.half06Unit + 1);
            }
            if (child->payload.kindUnit.byte15Unit == 1) {
              evtMenuDrawText((column + 8) * 12, y, evtMenuLayerDepth(menu->layer), current, "M", child->payload.kindUnit.half06Unit + 1);
            }
            break;
          case 1:
            evtMenuDrawText((column + 2) * 12, y, evtMenuLayerDepth(menu->layer), current, "L%d ", child->payload.kindUnit.half06Unit);
            break;
          }
        }
        break;
      case EVT_UNIT_MODE_POS_CHANGE:
        value = child->payload.kindUnit.half06Unit;
        if (value == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "-----------");
        } else {
          s32 sub = child->payload.kindUnit.byte04Unit;
          if (sub < 4) {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a1a0[sub]);
          }
          sub = child->payload.kindUnit.byte05Unit;
          if (sub < 3) {
            evtMenuDrawText((column + 2) * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a190[sub]);
          }
          evtMenuDrawText((column + 4) * 12, y, evtMenuLayerDepth(menu->layer), current, "0x%4x", value);
        }
        break;
      case EVT_UNIT_MODE_ROT_CHANGE:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "Y %.0f", child->payload.kindUnit.float04Unit);
        evtMenuDrawText((column + 7) * 12, y, evtMenuLayerDepth(menu->layer), current, " %d", child->payload.kindUnit.half14Unit);
        break;
      case EVT_UNIT_MODE_ICON_DISP:
        switch (child->payload.kindUnit.byte05Unit) {
        case 0:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "D-%d", child->payload.kindUnit.byte04Unit);
          break;
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "R-%d", child->payload.kindUnit.byte04Unit);
          break;
        }
        break;
      case EVT_UNIT_MODE_KUBI:
        switch (child->payload.kindUnit.byte04Unit) {
        case 0:
          if (child->payload.kindUnit.byte05Unit == 0) {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "KUBIMOVE N");
          } else {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "KUBIMOVE F");
          }
          break;
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "KUBI RESET");
          break;
        }
        break;
      case EVT_UNIT_MODE_MODEL_ATTACH:
        if (child->payload.kindUnit.byte04Unit == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "A B=%d", child->payload.kindUnit.byte05Unit);
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "D B=%d", child->payload.kindUnit.byte05Unit);
        }
        break;
      case EVT_UNIT_MODE_ALPHA_CHANGE:
        if (child->payload.kindUnit.byte09Unit != 0) {
          label = "T";
        } else {
          label = "F";
        }
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "L%d A%d %s", child->payload.kindUnit.half04Unit, child->payload.kindUnit.ubyte08Unit, label);
        break;
      case EVT_UNIT_MODE_SCALE_CHANGE:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "L=%d S=%.2f", child->payload.kindUnit.half04Unit, child->payload.kindUnit.float08Unit);
        break;
      default:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " x");
        break;
      }
      break;
    case EVT_FIELD_TMX:
      value = 0;
      switch (kind) {
      case EVT_NODE_KIND_MBLUR:
      case EVT_NODE_KIND_DBLUR:
      case EVT_NODE_KIND_RBLUR:
      case EVT_NODE_KIND_MFILTER:
        value = child->payload.kindMblur.half08;
        break;
      default:
        K_Assert("mt_evtMenu.c", 0x1363);
        break;
      }
      if (value == 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "CUR");
      } else if (value == 1) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "DEF");
      } else {
        value -= 2;
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", menu->shortNames[value]);
      }
      break;
    case EVT_FIELD_BUSTUP_PARAM:
      if (child->payload.kindBUp.mode == EVT_BUP_LOAD) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "B=%d F=%d H=%d", child->payload.kindBUp.half08BUp, child->payload.kindBUp.half0aBUp, child->payload.kindBUp.half0c);
      } else if (child->payload.kindBUp.mode == EVT_BUP_FADEOUT) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " x ");
      } else if (child->payload.kindBUp.mode == EVT_BUP_KUCHI) {
        if (child->payload.kindBUp.byte04BUp == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON");
        }
      } else if (child->payload.kindBUp.mode == EVT_BUP_MEPACHI) {
        if (child->payload.kindBUp.byte04BUp == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON");
        }
      }
      break;
    case EVT_FIELD_POS:
      switch (kind) {
      case EVT_NODE_KIND_P3EFF: {
        s32 sub = child->payload.kindP3eff.mode;
        switch (sub) {
        case 0:
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " --- ");
          break;
        default:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " x ");
          break;
        }
        break;
      }
      }
      break;
    case EVT_FIELD_CAM: {
      s32 sub = child->payload.kindCtlCam.byte02;
      if (sub == 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "---");
      } else if (sub == 1) {
        s16 packed = child->payload.kindCtlCam.half04CtlCam;
        if ((((s32)(packed & 0xffc00)) >> 10) == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " - ");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "(%d)", packed & 0x3ff);
        }
      }
      break;
    }
    case EVT_FIELD_EFFECT:
      switch (child->payload.kindP3eff.mode) {
      case EVT_P3EFF_CREATE:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "B%d EFF=%d", child->payload.kindP3eff.byte01P3eff, child->payload.kindP3eff.byte02P3eff);
        break;
      case EVT_P3EFF_MOVE_DIRECT:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "B%d L%d", child->payload.kindP3eff.byte01P3eff, child->payload.kindP3eff.half02P3eff);
        break;
      case EVT_P3EFF_DELETE:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "B%d", child->payload.kindP3eff.byte01P3eff);
        break;
      case EVT_P3EFF_ALPHA:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "B%d L%d A%d", child->payload.kindP3eff.byte01P3eff, child->payload.kindP3eff.half04P3eff, child->payload.kindP3eff.ubyte02P3eff);
        break;
      }
      break;
    case EVT_FIELD_AMB:
      evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "....");
      break;
    case EVT_FIELD_UNIQ_PARAM:
      switch (kind) {
      case EVT_NODE_KIND_RAN_JUMP:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "(%d,%d,%d,%d) J(%d,%d,%d,%d) ", child->payload.kindRanJump.byte00, child->payload.kindRanJump.byte01, child->payload.kindRanJump.byte02RanJump, child->payload.kindRanJump.byte03RanJump, child->payload.kindRanJump.half08, child->payload.kindRanJump.half0a, child->payload.kindRanJump.half0c, child->payload.kindRanJump.half0e);
        break;
      case EVT_NODE_KIND_CNT_JUMP:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "J(%d,%d,%d %d) ", child->payload.kindCntJump.half08, child->payload.kindCntJump.half0a, child->payload.kindCntJump.half0c, child->payload.kindCntJump.half0e);
        break;
      case EVT_NODE_KIND_CTL_CAM:
        if (child->payload.kindCtlCam.byte02 == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%d", child->payload.kindCtlCam.byte20CtlCam);
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "  x     ");
        }
        break;
      case EVT_NODE_KIND_PADACT:
        switch (child->payload.kindPadact.mode) {
        case 0:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "L%d P%d ON%d OFF%d ", child->payload.kindPadact.half04Padact, child->payload.kindPadact.half06Padact, child->payload.kindPadact.half08Padact, child->payload.kindPadact.half0aPadact);
          break;
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "    x     ");
          break;
        }
        break;
      case EVT_NODE_KIND_ADX_SE:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "...");
        break;
      case EVT_NODE_KIND_KEYFREE:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "STARTPOS %d", child->payload.kindKeyfree.half04);
        break;
      case EVT_NODE_KIND_SPU_SE:
        switch (child->payload.kindSpuSe.byte00) {
        case 0:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "B");
          break;
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "C");
          break;
        }
        evtMenuDrawText((column + 2) * 12, y, evtMenuLayerDepth(menu->layer), current, "ch%d %d %d", child->payload.kindSpuSe.byte01, child->payload.kindSpuSe.byte02, child->payload.kindSpuSe.byte03);
        break;
      case EVT_NODE_KIND_FIELDEFF:
        if (child->payload.kindFieldeff.byte04 == 0) {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON");
        } else {
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
        }
        break;
      case EVT_NODE_KIND_FIELDOBJ:
        switch (child->payload.kindFieldobj.mode) {
        case 0:
          if (child->payload.kindFieldobj.byte04Fieldobj == 0) {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "ON");
          } else {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "OFF");
          }
          break;
        case 1:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "M=%d", child->payload.kindFieldobj.byte04Fieldobj);
          if (child->payload.kindFieldobj.byte05Fieldobj == 0) {
            evtMenuDrawText((column + 5) * 12, y, evtMenuLayerDepth(menu->layer), current, "R");
          } else {
            evtMenuDrawText((column + 5) * 12, y, evtMenuLayerDepth(menu->layer), current, "E");
          }
          break;
        }
        break;
      case EVT_NODE_KIND_HOLY_JUMP:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "J(%d,%d)", child->payload.kindHolyJump.half00, child->payload.kindHolyJump.half02);
        break;
      case EVT_NODE_KIND_C_EVENT:
        switch (child->payload.kindCEvent.mode) {
        case EVT_CEVENT_HIRU_SASOI:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "...");
          break;
        case EVT_CEVENT_BASHO2_SASOI:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " x ");
          break;
        case EVT_CEVENT_HOLY_HOGO:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "...");
          break;
        case EVT_CEVENT_HAN_DENWA:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "...");
          break;
        case EVT_CEVENT_UWAKI_HAKKAKU:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "...");
          break;
        case EVT_CEVENT_PARAM_UD:
          if (child->payload.kindCEvent.byte04CEvent == 0) {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "U");
          } else {
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "D");
          }
          {
            const char* a110[8] = {"GAK", "MIR", "YUU", "TIK", "MA  ", "TAI ", "SOK", "UN  "};
            evtMenuDrawText((column + 2) * 12, y, evtMenuLayerDepth(menu->layer), current, "%s", a110[child->payload.kindCEvent.byte05CEvent]);
          }
          evtMenuDrawText((column + 6) * 12, y, evtMenuLayerDepth(menu->layer), current, "%d %d %d %d", child->payload.kindCEvent.byte08CEvent, child->payload.kindCEvent.byte09CEvent, child->payload.kindCEvent.byte0aCEvent, child->payload.kindCEvent.byte0bCEvent);
          break;
        case EVT_CEVENT_MORAU_PRESENT:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "NOEXEC=%d", child->payload.kindCEvent.half04CEvent);
          break;
        case EVT_CEVENT_AGERU_PRESENT:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "...", child->payload.kindCEvent.half04CEvent, child->payload.kindCEvent.half06CEvent, child->payload.kindCEvent.half08CEvent, child->payload.kindCEvent.half0aCEvent);
          break;
        case EVT_CEVENT_HIDUKE_MESSAGE:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " x ");
          break;
        case EVT_CEVENT_CARD_EFFECT:
          switch (child->payload.kindCEvent.byte04CEvent) {
          case 0:
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "KAI ID%d C%d", child->payload.kindCEvent.half06CEvent & 0x3ff, child->payload.kindCEvent.byte08CEvent);
            break;
          case 1:
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "LVU ID%d", child->payload.kindCEvent.half06CEvent & 0x3ff);
            break;
          case 2:
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "REV ID%d", child->payload.kindCEvent.half06CEvent & 0x3ff);
            break;
          case 3:
            evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "HAM ID%d", child->payload.kindCEvent.half06CEvent & 0x3ff);
            break;
          }
          break;
        case EVT_CEVENT_GAME_OVER:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " x ");
          break;
        case EVT_CEVENT_LVUP_MES_HAVE_PERU:
        case EVT_CEVENT_HAVE_PERU:
          evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, " x ");
          break;
        }
        break;
      case EVT_NODE_KIND_COND_JUMP:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "(%d,%d,%d,%d,%d,%d) ", child->payload.kindCondJump.half00, child->payload.kindCondJump.half02, child->payload.kindCondJump.half04, child->payload.kindCondJump.half06, child->payload.kindCondJump.half08, child->payload.kindCondJump.half0a);
        break;
      case EVT_NODE_KIND_COMULVJUMP:
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "(%d,%d) ", child->payload.kindComulvjump.half00, child->payload.kindComulvjump.half02);
        break;
      }
      break;
    case EVT_FIELD_RESID: {
      s32 group = 0;
      s32 id = 0;
      u16 word = 0;
      switch (kind) {
      case EVT_NODE_KIND_FIELDOBJ:
        word = child->payload.kindFieldobj.half02;
        group = ((s32)(word & 0xffc00)) >> 10;
        id = word & 0x3ff;
        break;
      case EVT_NODE_KIND_FIELDEFF:
        word = child->payload.kindFieldeff.half02;
        group = ((s32)(word & 0xffc00)) >> 10;
        id = word & 0x3ff;
        break;
      }
      if (word == 0) {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "------ ");
      } else {
        evtMenuDrawText(column * 12, y, evtMenuLayerDepth(menu->layer), current, "%x ID=%d ", group, id);
      }
      break;
    }
    case EVT_FIELD_VOLUME:
    case EVT_FIELD_CAMERA_PARAM:
      break;
    default:
      K_Assert("mt_evtMenu.c", 0x14fe);
      break;
    }
    column += sLabelPartWidth[*part];
    i++;
  }
}


/* Draws the rows of the child list (one row per call, index = third argument). */
// FUN_003797B0
void evtMenuChildListDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
  EvtNode* node;
  EvtChildNode* entry;
  s32 count;
  s32 i;
  s32 state;
  s32 style;
  f32 depth;

  node = menu->node;
  count = node->childCount;
  if (index < count + 1) {
    if (index == count) {
      entry = NULL;
    }
    else {
      entry = node->childHead;
      for (i = 0; i < index; i = i + 1) {
        entry = entry->next;
      }
    }
    if (index == menu->childListTop + menu->childCursorRow) {
      state = menu->state;
      if (state == 5) {
        style = 4;
      }
      else {
        style = 5;
      }
    }
    else {
      style = 0;
    }
    if (entry != NULL) {
      evtMenuDrawChildRow(column,row,style,entry,menu);
    }
    else {
      if (style == 0) {
        style = 8;
      }
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "----- NEW FRAME -----");
    }
  }
}


/* measured: evtMenuChildListPage nd 34 -> 0 with opt_lifetimes on; the label
 * count stays in the return register across the first navigation call. */
#pragma push
#pragma opt_lifetimes on
/* Lists the selected node's children (the keyed frames), one row per child plus a "----- NEW FRAME -----" row, 17
 * rows visible: Up/Down scroll (the list top first, the cursor row second), Left/Right move over the columns of the row
 * (menu->childCursor158), Cross opens the edit page of that column (1), Square without Triangle deletes (-2), Select / Start without Triangle copy / paste the
 * selected child (a control-camera child pastes its duration, payload and area only; UNIT / PACK_UNIT children use the child templates elsewhere), with Triangle held
 * Select copies and Start pastes the whole node's template, Up on the first row / Down on the last go to the node offset page (-4) only for node kinds with offset
 * parts (gEvtNodeOffsetParts), Circle leaves.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs), -1 (Circle, or a kind without label rows: the
 * page is popped), -2 (Square: delete) or -4 (offset page). */
// FUN_003798F0
s32 evtMenuChildListPage(s32 column, s32 row, EvtEventWork* menu)
{
    EvtChildNode* child;
    s32 visibleRows = 17;
    s32 totalRows;
    s32 labelCount;
    s32 index;
    s32 action;
    u16 buttons;

    if (menu->nodeCount == 0) {
        return 0;
    }
    {
        EvtNode* node = menu->node;
        if (gEvtMenuLabelRows[node->kind].count == 0) {
            return -1;
        }

        evtMenuDrawList(column, row, 40, 18, menu->childListTop, node->childCount + 1, menu,
                    evtMenuChildListDrawTitle, evtMenuChildListDrawRow);
        if (menu->state != EVT_MENU_PAGE_CHILD_LIST) {
            return 0;
        }

        totalRows = node->childCount + 1;
        if (totalRows < visibleRows) {
            visibleRows = totalRows;
        }
        labelCount = gEvtMenuLabelRows[node->kind].count;
        if (gEvtNodeOffsetParts[node->kind].count != 0) {
            buttons = gPads[HPAD_PORT_1].btn.justPressed;
            if (buttons & HPAD_BTN_UP) {
                if (menu->childListTop + menu->childCursorRow == 0) {
                    return -4;
                }
            } else if (buttons & HPAD_BTN_DOWN) {
                index = 0;
                for (child = node->childHead; child != NULL; child = child->next) {
                    index++;
                }
                if (index == menu->childListTop + menu->childCursorRow) {
                    return -4;
                }
            }
        }

        evtMenuMoveListCursor(&menu->childListTop, &menu->childCursorRow, totalRows, visibleRows, 0, HPAD_BTN_DOWN, HPAD_BTN_UP);
        evtMenuMoveListCursor(NULL, &menu->childCursor158, labelCount, labelCount, 0, HPAD_BTN_RIGHT, HPAD_BTN_LEFT);

        buttons = gPads[HPAD_PORT_1].btn.justPressed;
        if (buttons & HPAD_BTN_CROSS) {
            action = 1;
        } else if (buttons & HPAD_BTN_CIRCLE) {
            action = -1;
        } else {
            action = 0;
        }

        if (HPAD_CHKBTN_PRESSED(HPAD_PORT_1, HPAD_BTN_TRIANGLE)) {
            if (buttons & HPAD_BTN_SELECT) {
                printf("all copy\n");
                evtChildTemplateCopy(node);
            }
            if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_START)) {
                printf("all paste\n");
                evtChildTemplatePaste(menu, node);
            }
        } else {
            if (buttons & HPAD_BTN_SQUARE) {
                action = -2;
            }
            if (buttons & HPAD_BTN_SELECT) {
                child = evtMenuGetSelectedChild(menu);
                if (child != NULL) {
                    evtCopyChildToClipboard(node->kind, child);
                    printf("copy\n");
                }
            } else if (buttons & HPAD_BTN_START) {
                child = evtMenuGetSelectedChild(menu);
                if (child != NULL) {
                    evtPasteControlCameraClipboard(node->kind, child);
                    printf("paste\n");
                }
            }
        }
        return action;
    }
}
#pragma pop
#pragma opt_lifetimes reset


/* Draws the rows of the node list (one row per call, index = third argument). */
// FUN_00379C30
void evtMenuNodeListDrawRow(s32 column, s32 row, s32 index, EvtEventWork* work)
{
    EvtNodeKindLabels labels;
    s32 style;
    EvtNode* node;
    s32 i;
    s32 kind;
    s32 resId;
    s32 packedId;
    f32 depth;

    {
        const EvtLabelPair* src = gEvtNodeKindLabels.pair;
        EvtLabelPair* dst = labels.pair;
        s32 remaining = sizeof(labels.pair) / sizeof(*src);
        do {
            char first = src->first;
            char second = src->second;
            src++;
            remaining--;
            dst->first = first;
            dst->second = second;
            dst++;
        } while (remaining > 0);
    }

    if (work->nodeCount != 0 && index < work->nodeCount) {
        node = work->nodeList;
        for (i = 0; i < index; i++) {
            node = node->next;
        }
        if (index == work->nodeListTop + work->nodeCursorRow) {
            s32 nameRow;
            s32 nameIndex;
            if (work->state == EVT_MENU_PAGE_NODE_LIST) {
                style = 4;
                work->childCursor158 = 0;
                work->childCursorRow = 0;
                work->childListTop = 0;
                work->node = node;
            }
            else {
                style = 5;
            }
            nameRow = work->pageRowBase + 2;
            nameIndex = node->nameIndex;
            if (nameIndex >= 0) {
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText((column + 14) * 12, nameRow * 12, depth, 0, work->shortNames[nameIndex]);
            }
        }
        else {
            style = 0;
        }
        packedId = node->resTypeId;
        if (RESRC_GET_TYPE(packedId) == 3 &&
            (resId = RESRC_GET_ID(packedId)) >= 900 && resId < 903) {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(column * 12, row * 12, depth, style, "DEFNPC%d", resId - 900);
        }
        else {
            s32 y = row * 12;
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText(column * 12, y, depth, style, labels.text[node->kind]);
            packedId = node->resTypeId;
            kind = RESRC_GET_TYPE(packedId);
            if (kind == 1) {
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText((column + 4) * 12, y, depth, style, "(PC%d)", RESRC_GET_ID(packedId));
            }
            else if (kind == 3 && node->kind != EVT_NODE_KIND_PACK_UNIT) {
                depth = evtMenuLayerDepth(work->layer);
                evtMenuDrawText((column + 4) * 12, y, depth, style, "(%d)", RESRC_GET_ID(packedId));
            }
        }
    }
}


/* Lists the event's nodes (menu->nodeList): the node kind label (gEvtNodeKindLabels), "(PC%d)" / "(%d)" with the
 * resource id, or "DEFNPC%d" for the three default NPC resources 900..902; the selected node becomes menu->node and
 * the scene resource of unit-like nodes gets a position marker (mtMiscRequestSphereMarker); Cross opens the node (1), Circle
 * leaves.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00379F30
s32 evtMenuNodeListPage(s32 column, s32 row, EvtEventWork* menu)
{
    EvtNode* node;
    Resrc* resource;
    s32 visibleRows = 15;
    s32 nodeCount;
    s32 result;
    u16 buttons;

    evtMenuDrawList(column, row, 9, visibleRows, menu->nodeListTop,
                menu->nodeCount, menu, NULL, evtMenuNodeListDrawRow);
    node = menu->node;
    if (node != NULL) {
        s32 kind = node->kind;
        if (kind == 1) {
            resource = MT_Scene_GetRes(node->resTypeId);
            if (resource != NULL) {
                mtMiscRequestSphereMarker(50.0f, menu, &resource->position);
            }
        } else if (kind == 10 && node->byte22 == EVT_SLIGHT_TARGET_RESOURCE) {
            resource = MT_Scene_GetRes(node->targetResourceId);
            if (resource != NULL) {
                mtMiscRequestSphereMarker(50.0f, menu, &resource->position);
            }
        } else if (kind == 0x30) {
            resource = MT_Scene_GetRes(node->resTypeId);
            if (resource != NULL) {
                mtMiscRequestSphereMarker(50.0f, menu, &resource->position);
            }
        }
        menu->previousNode = node;
    }
    if (menu->state != EVT_MENU_PAGE_NODE_LIST) {
        return 0;
    }
    nodeCount = menu->nodeCount;
    if (nodeCount == 0) {
        return 0;
    }
    if (nodeCount < visibleRows) {
        visibleRows = nodeCount;
    }
    evtMenuMoveListCursor(&menu->nodeListTop, &menu->nodeCursorRow, nodeCount, visibleRows, 0,
                HPAD_BTN_DOWN, HPAD_BTN_UP);
    evtMenuMoveListCursor(NULL, NULL, 1, 1, 0, HPAD_BTN_RIGHT, HPAD_BTN_LEFT);
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        result = 1;
    } else if (buttons & HPAD_BTN_CIRCLE) {
        result = -1;
    } else {
        result = 0;
    }
    evtMenuFlyCameraStep(menu);
    return result;
}


// FUN_0037A150
u32 evtMenuNameKeyboardDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
  f32 depth;
  char line[16];

  sprintf(line,"[%s.%s]",menu->labelA,menu->labelB);
  depth = evtMenuLayerDepth(menu->layer);
  evtMenuDrawText(column * 0xc, row * 0xc, depth, 0, line);
  return 2;
}


/* Draws the rows of the name entry keyboard page (one row per call, index = third argument). */
// FUN_0037A1E0
void evtMenuNameKeyboardDrawRow(s32 column, s32 row, u32 item, EvtEventWork* menu)
{
    const EvtMenuHeading* heading;
    s32 index;
    s32 y;
    f32 depth;

    column += 0xc;
    index = 0;
    heading = &sEvtKeyboardRows[item];
    y = row * 0xc;
    for (; index < 0xb;) {
        depth = evtMenuLayerDepth(menu->layer);
        /* This debug routine passes a character value, not the address of a string. */
        evtMenuDrawText(column * 0xc, y, depth, 0, (const char*)heading->text[index]);
        index++;
        column += 0xc0;
    }
}


/* measured: evtMenuNameKeyboardPage nd 2 -> 0 with opt_loop_invariants on; the
 * name scan now adds the typed label base before the character index. */
#pragma push
#pragma opt_loop_invariants on
/* On-screen keyboard (rows "1234567890A", "BCDEFGHIJKL", "MNOPQRSTUVW", "XYZ_[B][OK]") that edits menu->labelA, at
 * most 8 characters; the header shows "[labelA.labelB]"; Cross types the key under the cursor (menu->keyboardRow /
 * keyboardColumn), [B] erases, [OK] accepts a non-empty name (1), Circle cancels (-1).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037A2B0
s32 evtMenuNameKeyboardPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 action;
    s32 keyRow;
    s32 keyColumn;
    s32 key;
    u16 buttons;

    evtMenuDrawList(column, row, 14, 6, 0, 4, menu, evtMenuNameKeyboardDrawTitle, evtMenuNameKeyboardDrawRow);
    if (menu->state != EVT_MENU_PAGE_NAME_KEYBOARD) {
        return 0;
    }

    evtMenuMoveListCursor(NULL, &menu->keyboardRow, 4, 4, 0, HPAD_BTN_DOWN, HPAD_BTN_UP);
    evtMenuMoveListCursor(NULL, &menu->keyboardColumn, 11, 11, 0, HPAD_BTN_RIGHT, HPAD_BTN_LEFT);

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        action = 1;
    } else if (buttons & HPAD_BTN_CIRCLE) {
        action = -1;
    } else {
        action = 0;
    }
    if (action < 0) {
        return -1;
    }
    if (action == 1) {
        keyColumn = menu->keyboardColumn;
        keyRow = menu->keyboardRow;
        key = sEvtKeyboardRows[keyRow].text[keyColumn];
        if (keyRow == 3 && keyColumn >= 4) {
            switch (key) {
            case 'B':
            case 'S': {
                s32 length;
                for (length = 0; menu->labelA[length] != '\0'; length++) {
                }
                if (length > 0) {
                    menu->labelA[length - 1] = '\0';
                }
                break;
            }
            case 'O':
            case 'K':
                if (menu->labelA[0] != '\0') {
                    return 1;
                }
                break;
            }
        } else {
            char* end;
            s32 length;
            for (length = 0; *(end = &menu->labelA[length]) != '\0'; length++) {
            }
            if (length < 8) {
                end[0] = key;
                menu->labelA[length + 1] = '\0';
            }
        }
    }
    return 0;
}
#pragma pop
#pragma opt_loop_invariants reset


// FUN_0037A4D0
u32 evtMenuChoiceDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    const char* title;
    u32 result;
    f32 depth;

    title = menu->title;
    if (title == NULL) {
        result = 0;
    }
    else {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, 0, title);
        result = 2;
    }
    return result;
}


// FUN_0037A560
void evtMenuChoiceDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    u32 style;
    f32 depth;

    if (index < menu->itemCount) {
        if (menu->choiceCursor == index) {
            if (menu->state == EVT_MENU_PAGE_CHOICE) {
                style = 4;
            }
            else {
                style = 5;
            }
        }
        else {
            style = 0;
        }
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, (int)style, menu->itemNames[index]);
    }
}


/* Generic title + item list page: draws menu->title (if set), menu->itemCount rows of menu->itemNames with the cursor
 * at menu->choiceCursor; Up/Down move, Cross confirms (1), Circle cancels (-1). Every yes/no box and every "mode" pick
 * (HOKAN MODE, ON/OFF MODE, TRANS MODE, FADE TYPE, ADX SE MODE, ...) of the editor is this page with another title
 * and name table.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037A640
u32 evtMenuChoicePage(int column,int row,EvtEventWork *menu)
{
  int rowCount;
  u16 buttons;
  if (menu->title == NULL) {
    rowCount = 10;
  }
  else {
    rowCount = strlen(menu->title);
    if (rowCount < 6) {
      rowCount = 6;
    }
  }
  evtMenuDrawList(column,row,rowCount,menu->itemCount + 3,0,
               menu->itemCount,menu,(code *)evtMenuChoiceDrawTitle,
               (code *)evtMenuChoiceDrawRow);
  if (menu->state != EVT_MENU_PAGE_CHOICE) {
    return 0;
  }
  evtMenuMoveListCursor(0,&menu->choiceCursor,
               menu->itemCount,
               menu->itemCount,0,HPAD_BTN_DOWN,HPAD_BTN_UP);
  evtMenuMoveListCursor(0,0,1,1,0,HPAD_BTN_RIGHT,HPAD_BTN_LEFT);
  buttons = gPads[HPAD_PORT_1].btn.justPressed;
  if ((buttons & 0x40) != 0) {
    return 1;
  }
  if ((buttons & 0x20) != 0) {
    return -1;
  }
  return 0;
}


/* Draws the rows of the project menu (one row per call, index = third argument). */
// FUN_0037A790
void evtMenuProjectDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
  const char* labels[0x11] = {
      "SAVE PROJ    >>", "LOAD PROJ    >>", "LOAD NEW PROJ>>", "SET START FRAME",
      "SET END   FRAME", "SET TOTAL FRAME", "MOVE ALLFRAME ", "FIELD NO",
      "FIELD EDIT", "PC CONTROL", "COUNT IDX", "DEF TABLE",
      "DEBUG MENU", "SPU SOUND", "LOAD VOICE", "MESSAGE TYPE",
      "BATTLE BLUR",
  };
  const char* choices[2] = { "FALSE", "TRUE" };
  s32 tableCount;
  u32 style;
  s32 y;
  f32 depth;
  s32 found;
  u32 value;
  s8 flag;

  if (index < 0x11) {
    if (menu->projectCursor == index) {
      if (menu->state == EVT_MENU_PAGE_PROJECT) {
        style = 4;
      }
      else {
        style = 5;
      }
    }
    else {
      style = 0;
    }

    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, style, labels[index]);

    if (index == EVT_PROJECT_ROW_FIELD_NO) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 9) * 0xc, y, depth, style, "(%d,%d,%d,%d)",
                      menu->sceneInfo.fieldMajor, menu->sceneInfo.fieldMinor, menu->sceneInfo.fieldArg2, menu->sceneInfo.fieldArg3);
    }
    else if (index == EVT_PROJECT_ROW_COUNT_INDEX) {
      flag = menu->sceneInfo.useCounterNo;
      if (flag == 0) {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 10) * 0xc, y, depth, style, "(DONTUSE)");
      }
      else {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 10) * 0xc, y, depth, style, "(NO %d)", flag);
      }
    }
    else if (index == EVT_PROJECT_ROW_PC_CONTROL) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 10) * 0xc, y, depth, style, " (%s)",
                      choices[menu->sceneInfo.pcControl]);
    }
    else if (index == EVT_PROJECT_ROW_DEF_TABLE) {
      found = evtCutinGetSequenceCount(menu,&tableCount);
      if (found == 0) {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 10) * 0xc, y, depth, style, "(NO TABLE)");
      }
      else {
        depth = evtMenuLayerDepth(menu->layer);
        value = evtCutinGetSequenceIndex(menu);
        evtMenuDrawText((column + 10) * 0xc, y, depth, style, "(CURNO %d)",
                        value);
      }
    }
    else if (index == EVT_PROJECT_ROW_LOAD_VOICE) {
      if ((menu->sceneInfo.options & EVT_SCENE_OPTION_VOICE_FILE_LOAD) != 0) {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0xb) * 0xc, y, depth, style, "(TRUE)");
      }
      else {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0xb) * 0xc, y, depth, style, "(FALSE)");
      }
    }
    else if (index == EVT_PROJECT_ROW_BATTLE_BLUR) {
      if ((menu->sceneInfo.options & EVT_SCENE_OPTION_BATTLE_BLUR) != 0) {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "(TRUE)");
      }
      else {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "(FALSE)");
      }
    }
  }
  return;
}


// FUN_0037ABD0
u32 evtMenuProjectPage(int column,int row,EvtEventWork *menu)
{
  evtMenuDrawList(column,row,0x16,0x11,0,0x11,menu,0,(code *)evtMenuProjectDrawRow);

  if (menu->state != EVT_MENU_PAGE_PROJECT) {
    return 0;
  }
  else {
    evtMenuMoveListCursor(0,&menu->projectCursor,0x11,0x11,0,HPAD_BTN_DOWN,HPAD_BTN_UP);
    evtMenuMoveListCursor(0,0,1,1,0,HPAD_BTN_RIGHT,HPAD_BTN_LEFT);

    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
      return 1;
    }
    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
      return -1;
    }
    return 0;
  }
}


// FUN_0037ACC0
u32 evtMenuPosChangeDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "POS CHANGE MENU");
    return 2;
}


/* Draws the rows of the position change page (one row per call, index = third argument). */
// FUN_0037AD30
void evtMenuPosChangeDrawRow(s32 column, s32 row, s32 index, EvtEventWork* work)
{
    s32 style = 0;
    const char* labels[3] = {"DIRECT", "MOVE", "PATH"};
    EvtPositionPageSelection selection;
    f32 depth;
    char speedText[64];

    selection.word = work->positionSelection.word;
    if (work->positionPageField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
        s32 y = row * 12;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "CHANGE TYPE");
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", labels[selection.fields.changeType]);
        break;
    }
    case 1: {
        s32 y = row * 12;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "SPEED ");
        sprintf(speedText, "SPEED%d", selection.fields.speedIndex + 1);
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", speedText);
        break;
    }
    case 2: {
        s32 y = row * 12;
        s16 resId;

        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "ResID ");
        resId = selection.fields.resourceId;
        if (resId == 0) {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "------");
        }
        else {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "0x%x", resId);
        }
        break;
    }
    }
}


/* Position change editor: rows "CHANGE TYPE" DIRECT / MOVE / PATH, "SPEED %d" (speed index) and "ResID 0x%x" (the
 * target resource), plus a fourth row; the packed value (menu->positionSelection: change type, speed index, resource
 * id) is edited with L,R / U,D, the resource row opens the resource pick page.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037AFC0
u32 evtMenuPosChangePage(s32 column, s32 row, EvtEventWork* menu)
{
    EvtPositionPageSelection selection;
    Resrc* resource;

    evtMenuDrawList(column, row, 0x14, 6, 0, 1, menu, evtMenuPosChangeDrawTitle, evtMenuPosChangeDrawRow);
    if (menu->state != EVT_MENU_PAGE_POS_CHANGE) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->positionPageField == 0) {
            menu->positionPageField = 2;
        }
        else {
            menu->positionPageField--;
        }
    }
    else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->positionPageField == 3) {
            menu->positionPageField = 0;
        }
        else {
            menu->positionPageField++;
        }
    }
    selection.word = menu->positionSelection.word;
    evtMenuFlyCameraStep(menu);
    switch (menu->positionPageField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (selection.fields.changeType + 1 < 3) {
                selection.fields.changeType++;
            }
            else {
                selection.fields.changeType = 0;
            }
        }
        else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (selection.fields.changeType > 0) {
                selection.fields.changeType--;
            }
            else {
                selection.fields.changeType = 2;
            }
        }
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (selection.fields.speedIndex + 1 < 100) {
                selection.fields.speedIndex++;
            }
            else {
                selection.fields.speedIndex = 0;
            }
        }
        else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (selection.fields.speedIndex > 0) {
                selection.fields.speedIndex--;
            }
            else {
                selection.fields.speedIndex = 99;
            }
        }
        break;
    case 2:
        resource = MT_Scene_GetRes(selection.fields.resourceId);
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (resource == NULL) {
                resource = MT_Scene_GetResListHead(RESRC_TYPE_08);
            }
            else {
                resource = resource->next;
            }
        }
        else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (resource == NULL) {
                resource = MT_Scene_GetResTail(RESRC_TYPE_08);
            }
            else {
                resource = resource->prev;
            }
        }
        if (resource != NULL) {
            selection.fields.resourceId = resource->resTypeId;
        }
        else {
            selection.fields.resourceId = 0;
        }
        if (resource != NULL) {
            mtMiscRequestSphereMarker(20.0f, menu, &resource->position);
        }
        break;
    }
    menu->positionSelection.word = selection.word;
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        evtRestoreDebugCameraSnapshot(menu, 1);
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
        evtRestoreDebugCameraSnapshot(menu, 1);
        return -1;
    }
    return 0;
}


// FUN_0037B2E0
u32 evtMenuControlCameraDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CONTROL CAMERA MENU");
    return 2;
}


/* Draws the rows of the control camera page (one row per call, index = third argument). */
// FUN_0037B350
void evtMenuControlCameraDrawRow(s32 column, s32 row, s32 index, EvtEventWork* work)
{
    s32 style = 0;
    const char* labels[3] = {"POS", "ACTIVE", "PATH"};
    EvtCameraMenuSelection selection;
    f32 depth;

    selection.word = work->fields.camera.selection.word;
    if (work->cameraPageField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
        s32 y = row * 12;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "MOVE TYPE ");
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", labels[selection.fields.moveType]);
        break;
    }
    case 1: {
        s32 y = row * 12;
        s16 resId;

        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "ResID ");
        resId = selection.fields.id;
        if (resId == 0) {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "------");
        }
        else {
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "0x%x", resId);
        }
        break;
    }
    case 2: {
        s32 y = row * 12;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "VIEW LENGTH");
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", work->fields.camera.viewLength);
        break;
    }
    }
}

/* Control-camera editor: "MOVE TYPE" POS / ACTIVE / PATH, "ResID 0x%x" of the camera target resource
 * (menu->fields.camera.selection) and "VIEW LENGTH"; the resource row opens the resource pick page. No code opens
 * this page (id 24 is never pushed).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037B5D0
s32 evtMenuControlCameraPage(s32 column, s32 row, EvtEventWork* work)
{
    EvtCameraMenuSelection selection;
    s32 resType;
    Resrc* resource;
    Resrc* next;
    s32 step;

    if (MT_Scene_GetResManager() == NULL) {
        return -1;
    }
    evtMenuDrawList(column, row, 0x14, 7, 0, 1, work, evtMenuControlCameraDrawTitle, evtMenuControlCameraDrawRow);
    if (work->state != EVT_MENU_PAGE_CONTROL_CAMERA) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (work->cameraPageField == 0) {
            work->cameraPageField = 2;
        }
        else {
            work->cameraPageField--;
        }
    }
    else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (work->cameraPageField == 2) {
            work->cameraPageField = 0;
        }
        else {
            work->cameraPageField++;
        }
    }
    selection.word = work->fields.camera.selection.word;
    evtMenuFlyCameraStep(work);
    switch (work->cameraPageField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (selection.fields.moveType + 1 < 3) {
                selection.fields.moveType++;
            }
            else {
                selection.fields.moveType = 0;
            }
            selection.fields.id = 0;
        }
        else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (selection.fields.moveType > 0) {
                selection.fields.moveType--;
            }
            else {
                selection.fields.moveType = 2;
            }
            selection.fields.id = 0;
        }
        break;
    case 1:
        resType = 0;
        resource = MT_Scene_GetRes(selection.fields.id);
        switch (selection.fields.moveType) {
        case 0:
            resType = 8;
            break;
        case 1:
            if (resource == NULL) {
                resType = 3;
            }
            else {
                resType = RESRC_GET_TYPE(resource->resTypeId);
            }
            break;
        case 2:
            break;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (resource == NULL) {
                resource = MT_Scene_GetResListHead(resType);
                if (resType == RESRC_TYPE_MODELNPC && resource == NULL) {
                    resource = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
                }
            }
            else {
                /* The successor has its own variable and every arm assigns the selection: retail keeps one `b` stub per
                 * copy (0x0037B898 and 0x0037B8A0, after the printf arm's own jump at 0x0037B890); nested ifs on one
                 * variable fold them into a single jump (18 edits). */
                next = resource->next;
                if (next == NULL) {
                    if (resType == RESRC_TYPE_MODELNPC) {
                        resource = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
                        printf("sentou model pointer\n");
                    }
                    else {
                        resource = next;
                    }
                }
                else {
                    resource = next;
                }
            }
        }
        else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (resource == NULL) {
                if (resType == RESRC_TYPE_MODELNPC) {
                    resource = MT_Scene_GetResTail(1);
                    if (resource == NULL) {
                        resource = MT_Scene_GetResTail(3);
                    }
                }
                else {
                    resource = MT_Scene_GetResTail(resType);
                }
            }
            else {
                resource = resource->prev;
                if (resource == NULL && resType == RESRC_TYPE_MODELCHAR) {
                    resource = MT_Scene_GetResTail(3);
                }
            }
        }
        if (resource != NULL) {
            selection.fields.id = resource->resTypeId;
        }
        else {
            selection.fields.id = 0;
        }
        if (resource != NULL) {
            mtMiscRequestSphereMarker(20.0f, work, &resource->position);
        }
        break;
    case 2:
        step = 0;
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        }
        else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        }
        else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        }
        else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        }
        work->fields.camera.viewLength = evtClampAdd(work->fields.camera.viewLength, step, 0, 2000);
        break;
    }
    work->fields.camera.selection.word = selection.word;
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        evtRestoreDebugCameraSnapshot(work, 1);
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
        evtRestoreDebugCameraSnapshot(work, 1);
        return -1;
    }
    return 0;
}


// FUN_0037BA80
u32 evtMenuRotChangeDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CHANGE ROT MENU");
    return 2;
}


/* Draws the rows of the rotation change page (one row per call, index = third argument). */
// FUN_0037BAF0
void evtMenuRotChangeDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style;
  EvtChildNode* child;
  f32 depth;
  s32 y;

  style = 0;
  child = evtMenuGetSelectedChild(menu);
  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ROT Y");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "%d",
                    menu->fields.i[0]);
    break;
  case 1:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ROT X");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  case 2:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ROT LENGTH");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "%d",
                    menu->value16c);
    break;
  case 3:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ASIOTO  ");
    switch (menu->node->kind) {
    case EVT_NODE_KIND_UNIT:
    case EVT_NODE_KIND_PACK_UNIT:
      if (child->payload.angle.footstepEnable != 0) {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "TRUE ch%d %d %d",
                        child->payload.angle.footstepCueSlotMinusOne,child->payload.angle.footstepPeriod,
                        child->payload.angle.footstepDelay);
      }
      else {
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "FALSE");
      }
      break;
    default:
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "  X");
      break;
    }
    break;
  }
  return;
}


/* Rotation change editor: "ROT Y", "ROT X", "ROT LENGTH" and the "ASIOTO" footstep row (TRUE ch%d %d %d / FALSE) with
 * a live preview of the rotated resource; Cross enters the value, Circle restores the saved rotation.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037BE50
s32 evtMenuRotChangePage(s32 column, s32 row, EvtEventWork *work)
{
    RwV3d position;
    RwV3d angles;
    RwMatrix matrix;
    s32 change = 0;
    Resrc *resource = work->editedResource;

    if (MT_Scene_GetResManager() == NULL) {
        return -1;
    }
    evtMenuDrawList(column, row, 27, 6, 0, 1, work, evtMenuRotChangeDrawTitle, evtMenuRotChangeDrawRow);
    if (work->state != EVT_MENU_PAGE_ROT_CHANGE) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (work->selectedField == 0) {
            work->selectedField = 3;
        } else {
            work->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (work->selectedField == EVT_ROT_ROW_FOOTSTEP) {
            work->selectedField = 0;
        } else {
            work->selectedField++;
        }
    }
    evtMenuFlyCameraStep(work);
    switch (work->selectedField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            work->fields.i[0] += 5;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            work->fields.i[0] += 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            work->fields.i[0] -= 5;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            work->fields.i[0] -= 10;
        }
        MT_Scene_WrapAngles(&resource->rotation.x);
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            work->fields.i[1] += 5;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            work->fields.i[1] += 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            work->fields.i[1] -= 5;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            work->fields.i[1] -= 10;
        }
        MT_Scene_WrapAngles(&resource->rotation.x);
        break;
    case EVT_ROT_ROW_LENGTH:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            change = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            change = 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            change = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            change = -10;
        }
        break;
    }
    position = resource->position;
    angles.x = (f32)work->fields.i[1];
    angles.y = (f32)work->fields.i[0];
    angles.z = 0.0f;
    MT_Scene_WrapAngles(&angles.x);
    work->fields.i[1] = (s32)angles.x;
    work->fields.i[0] = (s32)angles.y;
    matrix = MT_Scene_BuildResMatrix(&position, &angles);
    mtMiscRequestDebugAxes(150.0f, work, &matrix);
    work->value16c = evtClampAdd(work->value16c, change, work->lowerBound, work->upperBound);
    MT_Scene_ApplyResTransform(resource, NULL, &resource->rotation, NULL);
    if (RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_CAMERA) {
        mtMiscRequestSphereMarker(20.0f, work, &resource->position);
    } else {
        mtMiscRequestSphereMarker(50.0f, work, &resource->position);
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
        RwV3d *rotation = &resource->rotation;

        *rotation = work->savedRotation;
        MT_Scene_ApplyResTransform(resource, NULL, rotation, NULL);
        evtRestoreDebugCameraSnapshot(work, 1);
        return -1;
    }
    return 0;
}


void evtMenuDirectMoveDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);

/* Draws the header line "DIRECT MOVE" of the direct move page. */
// FUN_0037C2E0
u32 evtMenuDirectMoveDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "DIRECT MOVE");
    return 2;
}


static char sInterpolationPosition[4] = "POS";
static char sInterpolationDirect[8] = "DIRECT";
static char sMoveBySpeed[8] = "SPEED";
static char sMoveByLength[8] = "LENGTH";
static char sMoveOff[4] = "OFF";
static char sMoveOn[4] = "ON";
static char sMovementUnavailable[8] = "   X   ";
static char sFootstepLabel[8] = "ASIOTO";
static char sFootstepDisabled[8] = "   X";
static char sMovementString[4] = "%s";
static char sMoveSpeedFormat[8] = "SPEED%d";
static char sMovementNumber[4] = "%d";
static char sMovementFalse[8] = "FALSE";
static char sMovementTrue[8] = "TRUE";

/* Draws the rows of the direct move page (one row per call, index = third argument). */
// FUN_0037C350
void evtMenuDirectMoveDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    s32 style = 0;
    const char* interpolation[3] = { sInterpolationPosition, "BEZIER", sInterpolationDirect };
    const char* moveTypes[2] = { sMoveBySpeed, sMoveByLength };
    const char* toggles[2] = { sMoveOff, sMoveOn };
    const char* autoRotate[2] = { sMoveOn, sMoveOff };
    EvtChildNode* child = evtMenuGetSelectedChild(menu);
    f32 depth;
    char speedText[64];
    char footstepText[64];

    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "HOKANTYPE  ");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, interpolation[menu->fields.i[0]]);
        break;
    }
    case 1: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "MOVETYPE   ");
        if (menu->fields.i[0] == EVT_UNIT_POS_DIRECT) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, moveTypes[menu->fields.i[1]]);
        }
        break;
    }
    case EVT_DIRECT_MOVE_ROW_SPEED: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "SPEED     ");
        if (menu->fields.i[0] == EVT_UNIT_POS_DIRECT) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            if (menu->fields.i[1] == 0) {
                sprintf(speedText, sMoveSpeedFormat, menu->fields.i[2] + 1);
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, speedText);
            } else {
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementNumber, menu->fields.i[2]);
            }
        }
        break;
    }
    case EVT_DIRECT_MOVE_ROW_LOOP: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "LOOP      ");
        if (menu->fields.i[3] > 1) {
            menu->fields.i[3] = 0;
        }
        if (menu->fields.i[0] == EVT_UNIT_POS_DIRECT) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, toggles[menu->fields.i[3]]);
        }
        break;
    }
    case EVT_DIRECT_MOVE_ROW_MUSI_STOP: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "MUSI STOP ");
        if (menu->fields.i[4] > 1) {
            menu->fields.i[4] = 0;
        }
        if (menu->fields.i[0] == EVT_UNIT_POS_DIRECT) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, toggles[menu->fields.i[4]]);
        }
        break;
    }
    case EVT_DIRECT_MOVE_ROW_AUTO_ROTATE: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "AUTO ROT");
        /* Like the preceding row, retail normalizes the stop-movement toggle. */
        if (menu->fields.i[4] > 1) {
            menu->fields.i[4] = 0;
        }
        if (menu->fields.i[0] != 0) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, autoRotate[menu->fields.i[5]]);
        }
        break;
    }
    case EVT_DIRECT_MOVE_ROW_FOOTSTEP: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, sFootstepLabel);
        if (menu->fields.i[0] == EVT_UNIT_POS_DIRECT) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sFootstepDisabled);
        } else {
            if (child->payload.h00364b10.footstepEnable == 0) {
                sprintf(footstepText, sMovementString, sMovementFalse);
            } else {
                sprintf(footstepText, "%s ch%d %d %d", sMovementTrue, child->payload.h00364b10.footstepCueSlotMinusOne,
                        child->payload.h00364b10.footstepPeriod, child->payload.h00364b10.footstepDelay);
            }
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, footstepText);
        }
        break;
    }
    case EVT_DIRECT_MOVE_ROW_EDIT_POSITION:
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, row * 12, depth, style, "            EDIT POS");
        break;
    }
}


/* Direct move editor of a unit: the operation (DIRECT / BEZIER path), speed, loop, "MUSI STOP" and "AUTO ROT" flags,
 * the start / end position through the "EDIT POS" window or the bezier path editor, and the footstep row (ASIOTO).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037CAF0
s32 evtMenuDirectMovePage(s32 column, s32 row, EvtEventWork* menu)
{
    u16 buttons;
    if (MT_Scene_GetResManager() == NULL) {
        return -1;
    }
    evtMenuDrawList(column, row, 26, 11, 0, 1, menu, evtMenuDirectMoveDrawTitle, evtMenuDirectMoveDrawRow);
    if (menu->state != EVT_MENU_PAGE_DIRECT_MOVE) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->selectedField == EVT_DIRECT_MOVE_ROW_EDIT_POSITION) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    switch (menu->selectedField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (menu->fields.i[0] < EVT_UNIT_POS_DIRECT) {
                menu->fields.i[0]++;
            } else {
                menu->fields.i[0] = 0;
            }
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (menu->fields.i[0] > 0) {
                menu->fields.i[0]--;
            } else {
                menu->fields.i[0] = 2;
            }
        }
        break;
    case 1:
        if (menu->fields.i[0] != EVT_UNIT_POS_DIRECT) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                if (menu->fields.i[1] <= 0) {
                    menu->fields.i[1]++;
                } else {
                    menu->fields.i[1] = 0;
                }
                menu->fields.i[2] = 0;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                if (menu->fields.i[1] > 0) {
                    menu->fields.i[1]--;
                } else {
                    menu->fields.i[1] = 1;
                }
                menu->fields.i[2] = 0;
            }
        }
        break;
    case EVT_DIRECT_MOVE_ROW_SPEED:
        if (menu->fields.i[0] != EVT_UNIT_POS_DIRECT) {
            if (menu->fields.i[1] == 0) {
                if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                    if (menu->fields.i[2] < 99) {
                        menu->fields.i[2]++;
                    } else {
                        menu->fields.i[2] = 0;
                    }
                } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                    if (menu->fields.i[2] > 0) {
                        menu->fields.i[2]--;
                    } else {
                        menu->fields.i[2] = 99;
                    }
                }
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                menu->fields.i[2]++;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
                menu->fields.i[2] += 10;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                menu->fields.i[2]--;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
                menu->fields.i[2] -= 10;
            }
            break;
        }
        /* fall through */
    case EVT_DIRECT_MOVE_ROW_LOOP:
        if (menu->fields.i[0] != EVT_UNIT_POS_DIRECT &&
            ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
             (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT))) {
            menu->fields.i[3] = menu->fields.i[3] == 0;
        }
        break;
    case EVT_DIRECT_MOVE_ROW_MUSI_STOP:
        if (menu->fields.i[0] != EVT_UNIT_POS_DIRECT &&
            ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
             (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT))) {
            menu->fields.i[4] = menu->fields.i[4] == 0;
        }
        break;
    case EVT_DIRECT_MOVE_ROW_AUTO_ROTATE:
        if (menu->fields.i[0] == 0 &&
            ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
             (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT))) {
            menu->fields.i[5] = menu->fields.i[5] == 0;
        }
        break;
    }
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037CF50


void evtMenuLoadPathEditor(const EvtBezierPath* path, const RwV3d* startPosition, const RwV3d* startRotation)
{
  gEvtBezierPointCursor = 0;
  gEvtMenuPath = *path;
  gEvtPathTarget = *startPosition;
  gEvtPathOrigin = *startRotation;
}


/* measured: opt_loop_invariants on hoists the table address + `base * 12` out of the control-point copy loop (265 -> 236 edits); the count-zero arm returns after its own increment, so the shared tail is the continuing arm's (retail lays the arm out after the copy loop); `points[0] = gEvtPathTarget` is a struct copy (all three loads before the stores). */
#pragma push
#pragma opt_loop_invariants on
/* Append to gEvtMenuPath only below eight segments. Use the starting pose's forward axis for the first cubic, then
 * the chord from t=0.95 to 1 on the last cubic. Scale the normalized direction by 200 and place new points at 33%,
 * 66% and 100% of that offset. */
// FUN_0037CFE0
void evtMenuAppendBezierSegment(void)
{
    RwV3d start;
    RwV3d end;
    RwV3d direction;
    RwV3d unit;
    RwV3d forward;
    f32 x[4];
    f32 y[4];
    f32 z[4];
    RwMatrix matrix;
    s32 base;
    s32 k;

    if (gEvtMenuPath.segments < 8) {
        if (gEvtMenuPath.segments > 0) {
            if (gEvtMenuPath.segments == 1) {
                base = 0;
            } else {
                base = (gEvtMenuPath.segments - 1) * 3;
            }
            for (k = 0; k < 4; k++) {
                x[k] = gEvtMenuPath.points[base + k].x;
                y[k] = gEvtMenuPath.points[base + k].y;
                z[k] = gEvtMenuPath.points[base + k].z;
            }
        } else {
            x[0] = gEvtPathTarget.x;
            y[0] = gEvtPathTarget.y;
            z[0] = gEvtPathTarget.z;
            matrix = MT_Scene_BuildResMatrix(&gEvtPathTarget, &gEvtPathOrigin);
            forward = matrix.at;
            RwV3dNormalize(&unit, &forward);
            gEvtMenuPath.points[0] = gEvtPathTarget;
            direction.x = 0.33f * (200.0f * unit.x);
            direction.y = 0.33f * (200.0f * unit.y);
            direction.z = 0.33f * (200.0f * unit.z);
            gEvtMenuPath.points[1].x = gEvtPathTarget.x + direction.x;
            gEvtMenuPath.points[1].y = gEvtPathTarget.y + direction.y;
            gEvtMenuPath.points[1].z = gEvtPathTarget.z + direction.z;
            direction.x = 0.66f * (200.0f * unit.x);
            direction.y = 0.66f * (200.0f * unit.y);
            direction.z = 0.66f * (200.0f * unit.z);
            gEvtMenuPath.points[2].x = gEvtPathTarget.x + direction.x;
            gEvtMenuPath.points[2].y = gEvtPathTarget.y + direction.y;
            gEvtMenuPath.points[2].z = gEvtPathTarget.z + direction.z;
            direction.x = 200.0f * unit.x;
            direction.y = 200.0f * unit.y;
            direction.z = 200.0f * unit.z;
            gEvtMenuPath.points[3].x = gEvtPathTarget.x + direction.x;
            gEvtMenuPath.points[3].y = gEvtPathTarget.y + direction.y;
            gEvtMenuPath.points[3].z = gEvtPathTarget.z + direction.z;
            printf("add bezier %d  setidx=%x\n", 0, 4);
            gEvtMenuPath.segments++;
            return;
        }
        MT_Scene_EvalCubicBezier(0.95f, x, y, z, &start.x, &start.y, &start.z);
        MT_Scene_EvalCubicBezier(1.0f, x, y, z, &end.x, &end.y, &end.z);
        direction.x = end.x - start.x;
        direction.y = end.y - start.y;
        direction.z = end.z - start.z;
        RwV3dNormalize(&unit, &direction);
        printf("bez x=%f y=%f z=%f\n", direction.x, direction.y, direction.z);
        direction.x = 0.33f * (200.0f * unit.x);
        direction.y = 0.33f * (200.0f * unit.y);
        direction.z = 0.33f * (200.0f * unit.z);
        gEvtMenuPath.points[base + 4].x = gEvtMenuPath.points[base + 3].x + direction.x;
        gEvtMenuPath.points[base + 4].y = gEvtMenuPath.points[base + 3].y + direction.y;
        gEvtMenuPath.points[base + 4].z = gEvtMenuPath.points[base + 3].z + direction.z;
        direction.x = 0.66f * (200.0f * unit.x);
        direction.y = 0.66f * (200.0f * unit.y);
        direction.z = 0.66f * (200.0f * unit.z);
        gEvtMenuPath.points[base + 5].x = gEvtMenuPath.points[base + 3].x + direction.x;
        gEvtMenuPath.points[base + 5].y = gEvtMenuPath.points[base + 3].y + direction.y;
        gEvtMenuPath.points[base + 5].z = gEvtMenuPath.points[base + 3].z + direction.z;
        direction.x = 200.0f * unit.x;
        direction.y = 200.0f * unit.y;
        direction.z = 200.0f * unit.z;
        gEvtMenuPath.points[base + 6].x = gEvtMenuPath.points[base + 3].x + direction.x;
        gEvtMenuPath.points[base + 6].y = gEvtMenuPath.points[base + 3].y + direction.y;
        gEvtMenuPath.points[base + 6].z = gEvtMenuPath.points[base + 3].z + direction.z;
        gEvtMenuPath.segments++;
    }
}
#pragma pop


// FUN_0037D4D0
u32 evtMenuBezierEditDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "BEZIER EDIT");
    return 2;
}


/* Draws the rows of the bezier path editor (one row per call, index = third argument). */
// FUN_0037D540
void evtMenuBezierEditDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  f32 depth;

  switch (index) {
  case 0:
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, 0, "BEZIER MAX    %d", gEvtMenuPath.segments);
    break;
  default:
    break;
  }
  return;
}


/* R1 / R2 select the point, Triangle+R1 appends a segment (evtMenuAppendBezierSegment), Triangle+R2 removes one,
 * Square drops the point to the ground (raycast), Select / Start save / restore a position or the path
 * (gEvtMenuPath). */
/* measured: evtMenuBezierEditPage nd 316 -> 0 with opt_loop_invariants on (the 5.0f * at/right products leave the point loops) and opt_lifetimes on
 * together (120 with the first alone). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Preview the working Bezier path and edit one point, or hold Triangle to edit the whole path and add or remove
 * segments. Return 1 to commit, -1 on cancel or missing scene manager, otherwise 0. */
// FUN_0037D5D0
s32 evtMenuBezierEditPage(s32 column, s32 row, EvtEventWork* menu)
{
    RwV3d at = {0.0f, 0.0f, 0.0f};
    RwV3d right = {0.0f, 0.0f, 0.0f};
    RwV3d hit;
    RwLine line;
    RwV3d* point;
    s32 count;
    s32 i;
    u16 buttons;

    if (MT_Scene_GetResManager() == NULL) {
        return -1;
    }
    evtMenuDrawList(column, row, 20, 4, 0, 1, menu, evtMenuBezierEditDrawTitle, evtMenuBezierEditDrawRow);
    mtMiscRequestDebugPath(menu, &gEvtMenuPath, gEvtBezierPointCursor);
    if (menu->state != EVT_MENU_PAGE_BEZIER_EDIT) {
        return 0;
    }
    evtMenuFlyCameraStep(menu);
    evtGetCameraFlatAxes(&at, &right);
    point = &gEvtMenuPath.points[gEvtBezierPointCursor];
    if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) {
        count = gEvtMenuPath.segments * 3 + 1;
        if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_R1) {
            evtMenuAppendBezierSegment();
        } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_R2) {
            if (gEvtMenuPath.segments <= 0) {
                gEvtMenuPath.segments = 0;
            } else {
                gEvtMenuPath.segments = gEvtMenuPath.segments - 1;
            }
            if (gEvtBezierPointCursor >= gEvtMenuPath.segments * 3 + 1) {
                gEvtBezierPointCursor = gEvtMenuPath.segments * 3;
            }
        } else if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SQUARE) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].y = point->y;
            }
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].x += 5.0f * at.x;
                gEvtMenuPath.points[i].y += 5.0f * at.y;
                gEvtMenuPath.points[i].z += 5.0f * at.z;
            }
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].x -= 5.0f * at.x;
                gEvtMenuPath.points[i].y -= 5.0f * at.y;
                gEvtMenuPath.points[i].z -= 5.0f * at.z;
            }
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].x -= 5.0f * right.x;
                gEvtMenuPath.points[i].y -= 5.0f * right.y;
                gEvtMenuPath.points[i].z -= 5.0f * right.z;
            }
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].x += 5.0f * right.x;
                gEvtMenuPath.points[i].y += 5.0f * right.y;
                gEvtMenuPath.points[i].z += 5.0f * right.z;
            }
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].y += 5.0f;
            }
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].y -= 5.0f;
            }
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_SELECT) {
            gEvtMenuPathBackup = gEvtMenuPath;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_START) {
            gEvtMenuPath = gEvtMenuPathBackup;
        }
    } else {
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            if (gEvtBezierPointCursor < gEvtMenuPath.segments * 3) {
                gEvtBezierPointCursor = gEvtBezierPointCursor + 1;
            } else {
                gEvtBezierPointCursor = 0;
            }
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) {
            if (gEvtBezierPointCursor > 0) {
                gEvtBezierPointCursor = gEvtBezierPointCursor - 1;
            } else {
                gEvtBezierPointCursor = gEvtMenuPath.segments * 3;
            }
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP) {
            point->x = point->x + 5.0f * at.x;
            point->y = point->y + 5.0f * at.y;
            point->z = point->z + 5.0f * at.z;
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN) {
            point->x = point->x - 5.0f * at.x;
            point->y = point->y - 5.0f * at.y;
            point->z = point->z - 5.0f * at.z;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_RIGHT) {
            point->x = point->x - 5.0f * right.x;
            point->y = point->y - 5.0f * right.y;
            point->z = point->z - 5.0f * right.z;
        } else if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_LEFT) {
            point->x = point->x + 5.0f * right.x;
            point->y = point->y + 5.0f * right.y;
            point->z = point->z + 5.0f * right.z;
        }
        if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_SQUARE) {
            line.start = *point;
            line.end = *point;
            line.end.y = line.end.y - 1000.0f;
            if (K_FldFrame_Raycast(line, &hit) == 1) {
                *point = hit;
            }
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            point->y = point->y + 5.0f;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) {
            point->y = point->y - 5.0f;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_SELECT) {
            gEvtSavedPosition = gEvtMenuPath.points[gEvtBezierPointCursor];
            gEvtSavedTarget.z = 0.0f;
            gEvtSavedTarget.y = 0.0f;
            gEvtSavedTarget.x = 0.0f;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_START) {
            gEvtMenuPath.points[gEvtBezierPointCursor] = gEvtSavedPosition;
        }
    }
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}
#pragma pop


// FUN_0037DF50
u32 evtMenuIconDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "ICON MENU");
    return 2;
}


/* Draws the rows of the icon page (one row per call, index = third argument). */
// FUN_0037DFC0
void evtMenuIconDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 colour = 0;
  const char* labels[2] = { "DIRECT", "REF" };

  if (menu->selectedField == index) {
    colour = 4;
  }

  switch (index) {
  case 0:
    if (menu->fields.i[0] < 2) {
      int y = row * 0xc;
      int x = column * 0xc;
      f32 scale = evtMenuLayerDepth(menu->layer);

      evtMenuDrawText(x, y, scale, 0, "TYPE");
      scale = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText(x, y, scale, colour, "      %s   ",
                      labels[menu->fields.i[0]]);
    }
    break;

  case 1:
    {
      int y = row * 0xc;
      int x = column * 0xc;
      u8 *detail;
      f32 scale = evtMenuLayerDepth(menu->layer);

      evtMenuDrawText(x, y, scale, 0, "NO");
      scale = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText(x, y, scale, colour, "      %d   ",
                      menu->fields.i[1]);

      if (menu->fields.i[0] == 1) {
        detail = 0;
        if (evtCutinGetSequenceByte(menu, menu->fields.i[1], &detail) == 1) {
          scale = evtMenuLayerDepth(menu->layer);
          evtMenuDrawText(x, y, scale, colour,
                          "          (%d)   ", detail);
        }
      }
    }
    break;
  }
}


/* ICON DISP editor: "TYPE" DIRECT / REF and the icon number ("NO", reference rows).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037E1B0
s32 evtMenuIconPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 limit = 0;
    s32 index;
    s32 selection;
    u16 repeat;
    u16 buttons;

    evtMenuDrawList(column, row, 20, 5, 0, 1, menu, evtMenuIconDrawTitle, evtMenuIconDrawRow);
    if (menu->state != EVT_MENU_PAGE_ICON) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 1;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 1) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    switch (menu->selectedField) {
    case 0:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            if (menu->fields.i[0] < 1) {
                menu->fields.i[0]++;
            } else {
                menu->fields.i[0] = 0;
            }
            menu->fields.i[1] = 0;
        } else if (repeat & HPAD_BTN_LEFT) {
            if (menu->fields.i[0] == 0) {
                menu->fields.i[0] = 1;
            } else {
                menu->fields.i[0]--;
            }
            menu->fields.i[1] = 0;
        }
        break;
    case 1:
        index = menu->fields.i[0];
        if (index == 0) {
            limit = 25;
        } else if (index == 1) {
            limit = 10;
        }
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            menu->fields.i[1]++;
        } else if (repeat & HPAD_BTN_LEFT) {
            menu->fields.i[1]--;
        }
        index = menu->fields.i[1];
        if (index >= limit) {
            menu->fields.i[1] = 0;
        } else if (index < 0) {
            menu->fields.i[1] = limit - 1;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037E3F0
u32 evtMenuKomaDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "KOMA MENU");
    return 2;
}


/* Draws the rows of the koma page (one row per call, index = third argument). */
// FUN_0037E460
void evtMenuKomaDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style = 0;
  const char* choices[2] = { "DIRECT", "REF" };
  s32 choiceValue;
  s32 choiceValue1;
  s32 choiceValue2;
  s32 choiceValue3;
  f32 depth;

  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "X    ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[0]);
    break;
  }
  case 1: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "Y    ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[1]);
    break;
  }
  case EVT_KOMA_ROW_TYPE: {
    if (menu->fields.i[2] < 2) {
      s32 y = row * 0xc;
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText(column * 0xc, y, depth, 0, "TYPE");
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%s   ",
                      choices[menu->fields.i[2]]);
    }
    break;
  }
  case EVT_KOMA_ROW_CHARACTER: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "CHARA");
    if (menu->fields.i[2] == 0) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[3]);
    }
    else {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    break;
  }
  case EVT_KOMA_ROW_FACE: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "FACE");
    if (menu->fields.i[2] == 0) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[4]);
    }
    else {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    break;
  }
  case EVT_KOMA_ROW_COSTUME: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "FUKU");
    if (menu->fields.i[2] == 0) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "0x%x   ", menu->fields.i[5]);
    }
    else {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    break;
  }
  case EVT_KOMA_ROW_SYURUI: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "SYURUI");
    if (menu->fields.i[2] == 0) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[6]);
    }
    else {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    break;
  }
  case EVT_KOMA_ROW_REF_NO: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "REFNO");
    if (menu->fields.i[2] == 0) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    else if (evtCutinGetSequenceQuad(menu,menu->fields.i[7],&choiceValue,&choiceValue1,
                         &choiceValue2,&choiceValue3) == 1) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d (%d,%d,0x%x,%d)  ",
                      menu->fields.i[7], choiceValue, choiceValue1, choiceValue2, choiceValue3);
    }
    else {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "(DONTUSE TABLE)");
    }
    break;
  }
  }
  return;
}


/* KOMA editor: X, Y, TYPE (DIRECT / REF), CHARA, FACE ... and the cut-in table entry (evtCutinGetSequenceQuad,
 * "(DONTUSE TABLE)").
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037EAD0
s32 evtMenuKomaPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 step = 0;
    u32 field;

    evtMenuDrawList(column, row, 25, 11, 0, 1, menu, evtMenuKomaDrawTitle, evtMenuKomaDrawRow);
    if (menu->state != EVT_MENU_PAGE_KOMA) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->selectedField == EVT_KOMA_ROW_REF_NO) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    field = menu->selectedField;
    switch (field) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        }
        menu->fields.i[0] += step;
        if (menu->fields.i[0] >= 512) {
            menu->fields.i[0] = 512;
        } else if (menu->fields.i[0] < -512) {
            menu->fields.i[0] = -512;
        }
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        }
        menu->fields.i[1] += step;
        if (menu->fields.i[1] >= 512) {
            menu->fields.i[1] = 512;
        } else if (menu->fields.i[1] < -512) {
            menu->fields.i[1] = -512;
        }
        break;
    case EVT_KOMA_ROW_TYPE:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (menu->fields.i[2] < 1) {
                menu->fields.i[2]++;
            } else {
                menu->fields.i[2] = 0;
            }
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (menu->fields.i[2] == 0) {
                menu->fields.i[2] = 1;
            } else {
                menu->fields.i[2]--;
            }
        }
        switch (menu->fields.i[2]) {
        case 0:
            menu->fields.i[7] = 0;
            break;
        case 1:
            menu->fields.i[3] = 0;
            menu->fields.i[4] = 0;
            menu->fields.i[5] = 0;
            menu->fields.i[6] = 0;
            break;
        }
        break;
    case EVT_KOMA_ROW_CHARACTER:
        if (menu->fields.i[2] == 0) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                step = 1;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                step = -1;
            }
            menu->fields.i[3] += step;
            if (menu->fields.i[3] > 255) {
                menu->fields.i[3] = 255;
            } else if (menu->fields.i[3] < 0) {
                menu->fields.i[3] = 0;
            }
        }
        break;
    case EVT_KOMA_ROW_FACE:
        if (menu->fields.i[2] == 0) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                step = 1;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                step = -1;
            }
            menu->fields.i[4] += step;
            if (menu->fields.i[4] > 255) {
                menu->fields.i[4] = 255;
            } else if (menu->fields.i[4] < 0) {
                menu->fields.i[4] = 0;
            }
        }
        break;
    case EVT_KOMA_ROW_COSTUME:
        if (menu->fields.i[2] == 0) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                step = 1;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                step = -1;
            }
            menu->fields.i[5] += step;
            if (menu->fields.i[5] > 15) {
                menu->fields.i[5] = 15;
            } else if (menu->fields.i[5] < 0) {
                menu->fields.i[5] = 0;
            }
        }
        break;
    case EVT_KOMA_ROW_SYURUI:
        if (menu->fields.i[2] == 0) {
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                step = 1;
            } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                step = -1;
            }
            menu->fields.i[6] += step;
            if (menu->fields.i[6] > 15) {
                menu->fields.i[6] = 15;
            } else if (menu->fields.i[6] < 0) {
                menu->fields.i[6] = 0;
            }
        }
        break;
    case EVT_KOMA_ROW_REF_NO:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        }
        menu->fields.i[7] += step;
        if (menu->fields.i[7] > 9) {
            menu->fields.i[7] = 9;
        } else if (menu->fields.i[7] < 0) {
            menu->fields.i[7] = 0;
        }
        break;
    }
    if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037F050
u32 evtMenuKubiDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "KUBI MENU");
    return 2;
}


/* Draws the rows of the kubi (head turn) page (one row per call, index = third argument). */
// FUN_0037F0C0
void evtMenuKubiDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    u32 style = 0;
    const char* speeds[2] = {"NORMAL", "FAST"};
    s32 y;
    s32 speed;
    f32 depth;

    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
        s32 operationY = row * 12;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, operationY, depth, 0, "SYORI");
        switch (menu->fields.i[0]) {
        case 0:
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 9) * 12, operationY, depth, style, "KUBI MOVE");
            break;
        case 1:
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 9) * 12, operationY, depth, style, "KUBI RESET");
            break;
        }
        break;
    }
    case 1:
        y = row * 12;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "SPEED");
        switch (menu->fields.i[0]) {
        case 0:
            speed = menu->fields.i[1];
            if (speed < 2) {
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 9) * 12, y, depth, style, "%s", speeds[speed]);
            }
            break;
        case 1:
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 9) * 12, y, depth, style, "  x   ");
            break;
        }
        break;
    case 2:
        switch (menu->fields.i[0]) {
        case 0:
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 9) * 12, row * 12, depth, style, "EDIT ROT");
            break;
        case 1:
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 9) * 12, row * 12, depth, style, "  x  ");
            break;
        }
        break;
    }
}


/* KUBI editor: NORMAL / FAST "KUBI MOVE" or "KUBI RESET", speed and the "EDIT ROT" window for the head rotation
 * target.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037F3D0
s32 evtMenuKubiPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 selection;
    u16 repeat;
    u16 buttons;

    evtMenuDrawList(column, row, 20, 5, 0, 1, menu, evtMenuKubiDrawTitle, evtMenuKubiDrawRow);
    if (menu->state != EVT_MENU_PAGE_KUBI) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 2;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 2) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    switch (menu->selectedField) {
    case 0:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            if (menu->fields.i[0] < 1) {
                menu->fields.i[0]++;
            } else {
                menu->fields.i[0] = 0;
            }
            menu->fields.i[1] = 0;
        } else if (repeat & HPAD_BTN_LEFT) {
            if (menu->fields.i[0] == 0) {
                menu->fields.i[0] = 1;
            } else {
                menu->fields.i[0]--;
            }
            menu->fields.i[1] = 0;
        }
        break;
    case 1:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            if (menu->fields.i[1] < 1) {
                menu->fields.i[1]++;
            } else {
                menu->fields.i[1] = 0;
            }
        } else if (repeat & HPAD_BTN_LEFT) {
            if (menu->fields.i[1] == 0) {
                menu->fields.i[1] = 1;
            } else {
                menu->fields.i[1]--;
            }
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037F5E0
u32 evtMenuRandomJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "RANDOM JUNP MENU");
    return 2;
}


/* Draws the rows of the random jump page (one row per call, index = third argument). */
// FUN_0037F650
void evtMenuRandomJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style;
  f32 depth;

  style = 0;
  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAKURITU0");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[0]);
    break;
  }
  case 1: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAKURITU1");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  }
  case EVT_RANDOM_JUMP_ROW_PROBABILITY_2: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAKURITU2");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[2]);
    break;
  }
  case EVT_RANDOM_JUMP_ROW_PROBABILITY_3: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAKURITU3");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[3]);
    break;
  }
  case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_0: {
    s32 y = row * 0xc + 12;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMPFRAME0");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[4]);
    break;
  }
  case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_1: {
    s32 y = row * 0xc + 12;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMPFRAME1");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[5]);
    break;
  }
  case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_2: {
    s32 y = row * 0xc + 12;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMPFRAME2");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[6]);
    break;
  }
  case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_3: {
    s32 y = row * 0xc + 12;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMPFRAME3");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[7]);
    break;
  }
  }
  return;
}


/* RAN-JUMP editor: KAKURITU0..3 (the probabilities) and JUMPFRAME0..3 (the frames jumped to).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_0037FAE0
s32 evtMenuRandomJumpPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 step = 0;
    s32 value = 0;
    s32 selection;
    u16 buttons;

    evtMenuDrawList(column, row, 0x17, 12, 0, 1, menu, evtMenuRandomJumpDrawTitle, evtMenuRandomJumpDrawRow);
    if (menu->state != EVT_MENU_PAGE_RANDOM_JUMP) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->selectedField == EVT_RANDOM_JUMP_ROW_JUMP_FRAME_3) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    selection = menu->selectedField;
    switch (selection) {
    case 0:
    case 1:
    case EVT_RANDOM_JUMP_ROW_PROBABILITY_2:
    case EVT_RANDOM_JUMP_ROW_PROBABILITY_3:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) {
            step = 100;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) {
            step = -100;
        }
        switch (selection) {
        case 0:
            value = menu->fields.i[0];
            break;
        case 1:
            value = menu->fields.i[1];
            break;
        case EVT_RANDOM_JUMP_ROW_PROBABILITY_2:
            value = menu->fields.i[2];
            break;
        case EVT_RANDOM_JUMP_ROW_PROBABILITY_3:
            value = menu->fields.i[3];
            break;
        }
        value += step;
        if (value > 100) {
            value = 100;
        }
        if (value < 0) {
            value = 0;
        }
        switch (selection) {
        case 0:
            menu->fields.i[0] = value;
            break;
        case 1:
            menu->fields.i[1] = value;
            break;
        case EVT_RANDOM_JUMP_ROW_PROBABILITY_2:
            menu->fields.i[2] = value;
            break;
        case EVT_RANDOM_JUMP_ROW_PROBABILITY_3:
            menu->fields.i[3] = value;
            break;
        }
        break;
    case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_0:
    case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_1:
    case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_2:
    case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_3:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            step = 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) {
            step = 100;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) {
            step = -100;
        }
        switch (selection) {
        case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_0:
            value = menu->fields.i[4];
            break;
        case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_1:
            value = menu->fields.i[5];
            break;
        case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_2:
            value = menu->fields.i[6];
            break;
        case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_3:
            value = menu->fields.i[7];
            break;
        }
        value += step;
        if (value > 30000) {
            value = 30000;
        }
        if (value < 0) {
            value = 0;
        }
        switch (selection) {
        case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_0:
            menu->fields.i[4] = value;
            break;
        case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_1:
            menu->fields.i[5] = value;
            break;
        case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_2:
            menu->fields.i[6] = value;
            break;
        case EVT_RANDOM_JUMP_ROW_JUMP_FRAME_3:
            menu->fields.i[7] = value;
            break;
        }
        break;
    }
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037FF10
u32 evtMenuCustomEventDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CUSTOM EVENT  MENU");
    return 2;
}


/* Draws the rows of the custom event page (one row per call, index = third argument). */
// FUN_0037FF80
void evtMenuCustomEventDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    EvtChildNode* child;
    u32 style;
    f32 depth;
    int y;

    style = 0;
    child = evtMenuGetSelectedChild(menu);
    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "EDIT PATH");
        switch (child->payload.h0037ff80.byte00) {
        case 0:
        case 5:
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x10) * 0xc, y, depth, style,
                "PUSH (O)");
            break;
        default:
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x10) * 0xc, y, depth, style,
                " x ");
            break;
        }
        break;
    case 1:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0,
            "SHUZINKOU RESID  ");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style,
            "%d", menu->fields.i[0] & 0x3ff);
        break;
    case 2:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0,
            "");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style,
            "EDIT END ");
        break;
    }
}


/* C-EVENT parameter page: rows "EDIT PATH" (bezier path of the event, "PUSH (O)"), "SHUZINKOU RESID" (the
 * protagonist's resource, via the resource pick page) and "EDIT END".
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00380200
int evtMenuCustomEventPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 result;

    evtMenuDrawList(column, row, 0x17, 6, 0, 1, menu, (code *)evtMenuCustomEventDrawTitle, (code *)evtMenuCustomEventDrawRow);
    if (menu->state != EVT_MENU_PAGE_CUSTOM_EVENT) {
        result = 0;
    }
    else {
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0) {
            if (menu->selectedField == 0) {
                menu->selectedField = 2;
            }
            else {
                menu->selectedField = menu->selectedField - 1;
            }
        }
        else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0) {
            if (menu->selectedField == EVT_CUSTOM_ROW_EDIT_END) {
                menu->selectedField = 0;
            }
            else {
                menu->selectedField = menu->selectedField + 1;
            }
        }
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
            result = 1;
        }
        else {
            result = -(u32)((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0);
        }
    }
    return result;
}


// FUN_00380310
u32 evtMenuCondJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CONDITION JUMP  MENU");
    return 2;
}
/* Draws the rows of the condition jump page (one row per call, index = third argument). */
// FUN_00380380
void evtMenuCondJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style;
  f32 depth;

  style = 0;
  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAZE ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[0]);
    break;
  }
  case 1: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAZEGIMI ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  }
  case EVT_COND_JUMP_ROW_HIROU: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "HIROU ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[2]);
    break;
  }
  case EVT_COND_JUMP_ROW_TUUJOU: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "TUUJOU ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[3]);
    break;
  }
  case EVT_COND_JUMP_ROW_KOUTYOU: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KOUTYOU ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[4]);
    break;
  }
  case EVT_COND_JUMP_ROW_ZEKKOUTYOU: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ZEKKOUTYOU ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[5]);
    break;
  }
  }
  return;
}

/* COND-JUMP editor: one jump frame for each of the six conditions KAZE, KAZEGIMI, HIROU, TUUJOU, KOUTYOU, ZEKKOUTYOU
 * (the player's physical conditions).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_003806F0
s32 evtMenuCondJumpPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    change = 0;
    value = 0;
    evtMenuDrawList(column, row, 23, 10, 0, 1, menu, evtMenuCondJumpDrawTitle, evtMenuCondJumpDrawRow);
    if (menu->state != EVT_MENU_PAGE_COND_JUMP) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 5;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == EVT_COND_JUMP_ROW_ZEKKOUTYOU) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    selection = menu->selectedField;
    switch (selection) {
    case 0:
    case 1:
    case EVT_COND_JUMP_ROW_HIROU:
    case EVT_COND_JUMP_ROW_TUUJOU:
    case EVT_COND_JUMP_ROW_KOUTYOU:
    case EVT_COND_JUMP_ROW_ZEKKOUTYOU:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            change = 1;
        } else if (repeat & HPAD_BTN_R1) {
            change = 10;
        } else if (repeat & HPAD_BTN_R2) {
            change = 100;
        } else if (repeat & HPAD_BTN_LEFT) {
            change = -1;
        } else if (repeat & HPAD_BTN_L1) {
            change = -10;
        } else if (repeat & HPAD_BTN_L2) {
            change = -100;
        }
        switch (selection) {
        case 0:
            value = menu->fields.i[0];
            break;
        case 1:
            value = menu->fields.i[1];
            break;
        case EVT_COND_JUMP_ROW_HIROU:
            value = menu->fields.i[2];
            break;
        case EVT_COND_JUMP_ROW_TUUJOU:
            value = menu->fields.i[3];
            break;
        case EVT_COND_JUMP_ROW_KOUTYOU:
            value = menu->fields.i[4];
            break;
        case EVT_COND_JUMP_ROW_ZEKKOUTYOU:
            value = menu->fields.i[5];
            break;
        }
        value += change;
        if (value > 30000) {
            value = 30000;
        }
        if (value < 0) {
            value = 0;
        }
        switch (selection) {
        case 0:
            menu->fields.i[0] = value;
            break;
        case 1:
            menu->fields.i[1] = value;
            break;
        case EVT_COND_JUMP_ROW_HIROU:
            menu->fields.i[2] = value;
            break;
        case EVT_COND_JUMP_ROW_TUUJOU:
            menu->fields.i[3] = value;
            break;
        case EVT_COND_JUMP_ROW_KOUTYOU:
            menu->fields.i[4] = value;
            break;
        case EVT_COND_JUMP_ROW_ZEKKOUTYOU:
            menu->fields.i[5] = value;
            break;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003809C0
u32 evtMenuAttachModelDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "ATTACH MODEL MENU");
    return 2;
}


/* Draws the rows of the attach model page (one row per call, index = third argument). */
// FUN_00380A30
void evtMenuAttachModelDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style = 0;
  const char* choices[2] = { "ATTACH", "DETACH" };
  s32 choice;
  f32 depth;

  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "TYPE ");
    choice = menu->fields.i[0];
    if (choice < 2) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%s",
                      choices[choice]);
    }
    break;
  }
  case 1: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "BANKNO ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  }
  case 2: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "MODEL INDEX ");
    if (menu->fields.i[0] == 0) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                      menu->fields.i[2]);
    }
    else {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "x");
    }
    break;
  }
  case 3: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "3DMAXPOS ID ");
    if (menu->fields.i[0] == 0) {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                      menu->fields.i[3]);
    }
    else {
      depth = evtMenuLayerDepth(menu->layer);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "x");
    }
    break;
  }
  }
  return;
}


/* MODEL ATTACH editor: ATTACH / DETACH, "BANKNO", "MODEL INDEX" and "3DMAXPOS ID" of the attach point.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00380D70
s32 evtMenuAttachModelPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change = 0;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    evtMenuDrawList(column, row, 23, 7, 0, 1, menu, evtMenuAttachModelDrawTitle, evtMenuAttachModelDrawRow);
    if (menu->state != EVT_MENU_PAGE_ATTACH_MODEL) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 3;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 3) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    switch (menu->selectedField) {
    case 0:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if ((repeat & HPAD_BTN_LEFT) || (repeat & HPAD_BTN_RIGHT)) {
            menu->fields.i[0] = (menu->fields.i[0] == 0);
            menu->fields.i[3] = 0;
            menu->fields.i[2] = 0;
            menu->fields.i[1] = 0;
        }
        break;
    case 1:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            change = 1;
        } else if (repeat & HPAD_BTN_LEFT) {
            change = -1;
        }
        value = menu->fields.i[1] + change;
        if (value > 2) {
            value = 2;
        }
        if (value < 0) {
            value = 0;
        }
        menu->fields.i[1] = value;
        break;
    case EVT_ATTACH_ROW_MODEL_INDEX:
        if (menu->fields.i[0] != 1) {
            repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
            if (repeat & HPAD_BTN_RIGHT) {
                change = 1;
            } else if (repeat & HPAD_BTN_LEFT) {
                change = -1;
            }
            value = menu->fields.i[2] + change;
            if (value > 9) {
                value = 9;
            }
            if (value < 0) {
                value = 0;
            }
            menu->fields.i[2] = value;
        }
        break;
    case EVT_ATTACH_ROW_MAX_POS_ID:
        if (menu->fields.i[0] != 1) {
            repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
            if (repeat & HPAD_BTN_RIGHT) {
                change = 1;
            } else if (repeat & HPAD_BTN_R1) {
                change = 10;
            } else if (repeat & HPAD_BTN_R2) {
                change = 100;
            } else if (repeat & HPAD_BTN_LEFT) {
                change = -1;
            } else if (repeat & HPAD_BTN_L1) {
                change = -10;
            } else if (repeat & HPAD_BTN_L2) {
                change = -100;
            }
            value = menu->fields.i[3] + change;
            if (value > 65535) {
                value = 65535;
            }
            if (value < 0) {
                value = 0;
            }
            menu->fields.i[3] = value;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003810A0
u32 evtMenuComuLvRandomJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "COMU LV RANDOM JUMP");
    return 2;
}


/* Draws the rows of the social link level random jump page (one row per call, index = third argument). */
// FUN_00381110
void evtMenuComuLvRandomJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style;
  s32 y;
  f32 depth;

  style = 0;
  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP1(comuLv x 5Per)");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x18) * 0xc, y, depth, style, "%d", menu->fields.i[0]);
    break;
  case 1:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP2");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x18) * 0xc, y, depth, style, "%d", menu->fields.i[1]);
    break;
  }
  return;
}


/* COMULVJUMP editor: two jump frames, JUMP1 (taken with a chance of comuLv x 5 percent) and JUMP2.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00381280
s32 evtMenuComuLvRandomJumpPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    change = 0;
    value = 0;
    evtMenuDrawList(column, row, 29, 7, 0, 1, menu, evtMenuComuLvRandomJumpDrawTitle, evtMenuComuLvRandomJumpDrawRow);
    if (menu->state != EVT_MENU_PAGE_COMULV_RANDOM_JUMP) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 1;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 1) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    selection = menu->selectedField;
    switch (selection) {
    case 0:
    case 1:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            change = 1;
        } else if (repeat & HPAD_BTN_R1) {
            change = 10;
        } else if (repeat & HPAD_BTN_R2) {
            change = 100;
        } else if (repeat & HPAD_BTN_LEFT) {
            change = -1;
        } else if (repeat & HPAD_BTN_L1) {
            change = -10;
        } else if (repeat & HPAD_BTN_L2) {
            change = -100;
        }
        switch (selection) {
        case 0:
            value = menu->fields.i[0];
            break;
        case 1:
            value = menu->fields.i[1];
            break;
        }
        value += change;
        if (value > 30000) {
            value = 30000;
        }
        if (value < 0) {
            value = 0;
        }
        switch (selection) {
        case 0:
            menu->fields.i[0] = value;
            break;
        case 1:
            menu->fields.i[1] = value;
            break;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003814D0
u32 evtMenuParamUpDownDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "PARAM UPDOWN MENU");
    return 2;
}


/* opt_lifetimes on: default nd762/1124B -> nd761/1124B; retained. */
#pragma push
#pragma opt_lifetimes on
static char sEvtParamType[8] = "TYPE";
static char sEvtParamTitle[8] = "PARAM";
static char sEvtParamResId[8] = "RESID";
static char sEvtParamUp[8] = "UP";
static char sEvtParamDown[8] = "DOWN";
static char sEvtParamCharm[8] = "MIRYOKU";
static char sEvtParamCourage[8] = "YUUKI";

/* Draws the rows of the parameter up / down page (one row per call, index = third argument). */
// FUN_00381540
void evtMenuParamUpDownDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    u32 style = 0;
    const char* directions[2] = { sEvtParamUp, sEvtParamDown };
    const char* names[8] = { "GAKURYOKU", sEvtParamCharm, sEvtParamCourage, "TIKARA<PER>",
                             "MA    <PER>", "TAI   <PER>", "SOKU  <PER>", "UN    <PER>" };
    f32 depth;

    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
        s32 y = row * 12;
        s32 type;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, sEvtParamType);
        type = menu->fields.i[0];
        if (type < 2) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", directions[type]);
        }
        break;
    }
    case 1: {
        s32 y = row * 12;
        s32 parameter;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, sEvtParamTitle);
        parameter = menu->fields.i[1];
        if (parameter < 8) {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", names[parameter]);
        }
        break;
    }
    case EVT_PARAM_UD_ROW_VALUE_40_PERCENT: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "40PER VALUE");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[2]);
        break;
    }
    case EVT_PARAM_UD_ROW_VALUE_30_PERCENT: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "30PER VALUE");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[3]);
        break;
    }
    case EVT_PARAM_UD_ROW_VALUE_20_PERCENT: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "20PER VALUE");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[4]);
        break;
    }
    case EVT_PARAM_UD_ROW_VALUE_10_PERCENT: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "10PER VALUE");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[5]);
        break;
    }
    case EVT_PARAM_UD_ROW_RES_ID: {
        s32 y = row * 12;

        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, sEvtParamResId);
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[6] & 0x3ff);
        break;
    }
    }
}
#pragma pop


/* Parameter-up editor of a custom event: TYPE (GAKURYOKU, MIRYOKU, YUUKI, the persona stats TIKARA / MA / TAI / SOKU
 * / UN <PER>), the amounts for the 40 / 30 / 20 / 10 percent rolls and the resource whose message is shown.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_003819B0
s32 evtMenuParamUpDownPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change = 0;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    evtMenuDrawList(column, row, 25, 9, 0, 1, menu, evtMenuParamUpDownDrawTitle, evtMenuParamUpDownDrawRow);
    if (menu->state != EVT_MENU_PAGE_PARAM_UPDOWN) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 6;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == EVT_PARAM_UD_ROW_RES_ID) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    selection = menu->selectedField;
    switch (selection) {
    case 0:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if ((repeat & HPAD_BTN_RIGHT) || (repeat & HPAD_BTN_LEFT)) {
            menu->fields.i[0] = (menu->fields.i[0] == 0);
        }
        break;
    case 1:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            change = 1;
        } else if (repeat & HPAD_BTN_LEFT) {
            change = -1;
        }
        value = menu->fields.i[1] + change;
        if (value > 7) {
            value = 0;
        }
        if (value < 0) {
            value = 7;
        }
        menu->fields.i[1] = value;
        break;
    case EVT_PARAM_UD_ROW_VALUE_40_PERCENT:
    case EVT_PARAM_UD_ROW_VALUE_30_PERCENT:
    case EVT_PARAM_UD_ROW_VALUE_20_PERCENT:
    case EVT_PARAM_UD_ROW_VALUE_10_PERCENT: {
        s32* fields;
        s32* field;
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            change = 1;
        } else if (repeat & HPAD_BTN_LEFT) {
            change = -1;
        }
        fields = menu->fields.i;
        field = fields + selection;
        value = *field + change;
        if (value > 20) {
            value = 20;
        }
        if (value < 0) {
            value = 0;
        }
        *field = value;
        break;
    }
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00381BF0
u32 evtMenuCountJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "COUNT JUMP MENU");
    return 2;
}


/* Draws the rows of the counter jump page (one row per call, index = third argument). */
// FUN_00381C60
void evtMenuCountJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style;
  f32 depth;

  style = 0;
  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0: {
    s32 y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "COUNTER NO");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[0]);
    break;
  }
  case 1: {
    s32 y = (row + 1) * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "CNT VALUE1 IKA ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  }
  case EVT_COUNT_JUMP_ROW_VALUE_2: {
    s32 y = (row + 1) * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "CNT VALUE2 IKA ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[2]);
    break;
  }
  case EVT_COUNT_JUMP_ROW_VALUE_3: {
    s32 y = (row + 1) * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "CNT VALUE3 IKA ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[3]);
    break;
  }
  case EVT_COUNT_JUMP_ROW_JUMP_1: {
    s32 y = (row + 2) * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP1 ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[4]);
    break;
  }
  case EVT_COUNT_JUMP_ROW_JUMP_2: {
    s32 y = (row + 2) * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP2 ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[5]);
    break;
  }
  case EVT_COUNT_JUMP_ROW_JUMP_3: {
    s32 y = (row + 2) * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP3 ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[6]);
    break;
  }
  case EVT_COUNT_JUMP_ROW_JUMP_4: {
    s32 y = (row + 2) * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP4 ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[7]);
    break;
  }
  }
  return;
}


/* CNT-JUMP editor: "COUNTER NO", the three thresholds "CNT VALUE1..3 IKA" (at most) and the jump frames JUMP1..3.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_003820E0
s32 evtMenuCountJumpPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change;
    s32 limit;
    s32 selection;
    u16 repeat;
    u16 buttons;

    change = 0;
    limit = 0;
    evtMenuDrawList(column, row, 25, 13, 0, 1, menu, evtMenuCountJumpDrawTitle, evtMenuCountJumpDrawRow);
    if (menu->state != EVT_MENU_PAGE_COUNT_JUMP) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == EVT_COUNT_JUMP_ROW_JUMP_4) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_RIGHT) {
        change = 1;
    } else if (repeat & HPAD_BTN_R1) {
        change = 10;
    } else if (repeat & HPAD_BTN_R2) {
        change = 100;
    } else if (repeat & HPAD_BTN_LEFT) {
        change = -1;
    } else if (repeat & HPAD_BTN_L1) {
        change = -10;
    } else if (repeat & HPAD_BTN_L2) {
        change = -100;
    }

    if (change != 0) {
        s32* fields;
        s32* field;
        s32 value;
        selection = menu->selectedField;
        switch (selection) {
        case 0:
            limit = 8;
            break;
        case 1:
        case EVT_COUNT_JUMP_ROW_VALUE_2:
        case EVT_COUNT_JUMP_ROW_VALUE_3:
            limit = 250;
            break;
        case EVT_COUNT_JUMP_ROW_JUMP_1:
        case EVT_COUNT_JUMP_ROW_JUMP_2:
        case EVT_COUNT_JUMP_ROW_JUMP_3:
        case EVT_COUNT_JUMP_ROW_JUMP_4:
            limit = 60000;
            break;
        }
        fields = menu->fields.i;
        field = fields + selection;
        value = *field + change;
        if (value > limit) {
            value = limit;
        }
        if (value < 0) {
            value = 0;
        }
        *field = value;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00382320
u32 evtMenuHolidayJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "KYUJITU YAKUSOKU JUMP MENU");
    return 2;
}


/* Draws the rows of the holiday promise jump page (one row per call, index = third argument). */
// FUN_00382390
void evtMenuHolidayJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style;
  s32 y;
  f32 depth;

  style = 0;
  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "YAKUSOKU DEKIRU  JUMP");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x1a) * 0xc, y, depth, style, "%d", menu->fields.i[0]);
    break;
  case 1:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "YAKUSOKU DEKINAI JUMP  ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x1a) * 0xc, y, depth, style, "%d", menu->fields.i[1]);
    break;
  }
  return;
}


/* HOLY-JUMP editor: "YAKUSOKU DEKIRU JUMP" (the frame when a holiday appointment can be made) and "YAKUSOKU DEKINAI
 * JUMP".
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00382500
s32 evtMenuHolidayJumpPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change = 0;
    s32 selection;
    u16 repeat;
    u16 buttons;

    evtMenuDrawList(column, row, 30, 5, 0, 1, menu, evtMenuHolidayJumpDrawTitle, evtMenuHolidayJumpDrawRow);
    if (menu->state != EVT_MENU_PAGE_HOLIDAY_JUMP) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 2;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 2) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_RIGHT) {
        change = 1;
    } else if (repeat & HPAD_BTN_R1) {
        change = 10;
    } else if (repeat & HPAD_BTN_R2) {
        change = 100;
    } else if (repeat & HPAD_BTN_LEFT) {
        change = -1;
    } else if (repeat & HPAD_BTN_L1) {
        change = -10;
    } else if (repeat & HPAD_BTN_L2) {
        change = -100;
    }

    if (change != 0) {
        s32* fields = menu->fields.i;
        s32* field = fields + menu->selectedField;
        s32 value = *field + change;
        if (value > 60000) {
            value = 60000;
        }
        if (value < 0) {
            value = 0;
        }
        *field = value;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003826F0
u32 evtMenuFunctionCurveDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "FUNCTION CURVE MENU");
    return 2;
}


/* Draws the rows of the function curve page (one row per call, index = third argument). */
// FUN_00382760
void evtMenuFunctionCurveDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style;
  s32 y;
  f32 depth;

  style = 0;
  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0:
    y = row * 0xc;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 0xc, y, depth, 0, "FUNC CURVE TYPE  ");
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText((column + 0x1a) * 0xc, y, depth, style, "%d", menu->fields.i[0]);
    break;
  default:
    return;
  }
}

void MT_Scene_SetEaseCurve(u32 index, RwV4d* color);
static f32 sFunctionCurveEditStep = 0.01f;

/* Easing-curve picker of a control-camera child: "FUNC CURVE TYPE" with a live preview of the curve
 * (mtMiscRequestCurvePreview).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00382840
s32 evtMenuFunctionCurvePage(s32 column, s32 row, EvtEventWork* menu)
{
    u16 buttons;

    evtMenuDrawList(column, row, 30, 5, 0, 1, menu, evtMenuFunctionCurveDrawTitle, evtMenuFunctionCurveDrawRow);
    if (menu->state != EVT_MENU_PAGE_FUNCTION_CURVE) {
        return 0;
    }
    switch (menu->selectedField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            if (menu->fields.i[0] < 5) {
                menu->fields.i[0]++;
            } else {
                menu->fields.i[0] = 0;
            }
            menu->functionCurvePreview = *MT_Scene_GetEaseCurve(menu->fields.i[0]);
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            if (menu->fields.i[0] <= 0) {
                menu->fields.i[0] = 5;
            } else {
                menu->fields.i[0]--;
            }
            menu->functionCurvePreview = *MT_Scene_GetEaseCurve(menu->fields.i[0]);
        }
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_SQUARE) && menu->fields.i[0] != 0) {
            MT_Scene_SetEaseCurve(menu->fields.i[0], &menu->functionCurvePreview);
        }
        break;
    }
    if (menu->fields.i[0] != 0) {
        if (gPads[HPAD_PORT_1].lstickY < 60) {
            menu->functionCurvePreview.z += sFunctionCurveEditStep;
        } else if (gPads[HPAD_PORT_1].lstickY > 187) {
            menu->functionCurvePreview.z -= sFunctionCurveEditStep;
        }
        if (gPads[HPAD_PORT_1].lstickX < 60) {
            menu->functionCurvePreview.x -= sFunctionCurveEditStep;
        } else if (gPads[HPAD_PORT_1].lstickX > 187) {
            menu->functionCurvePreview.x += sFunctionCurveEditStep;
        }
        if (gPads[HPAD_PORT_1].rstickY < 60) {
            menu->functionCurvePreview.w += sFunctionCurveEditStep;
        } else if (gPads[HPAD_PORT_1].rstickY > 187) {
            menu->functionCurvePreview.w -= sFunctionCurveEditStep;
        }
        if (gPads[HPAD_PORT_1].rstickX < 60) {
            menu->functionCurvePreview.y -= sFunctionCurveEditStep;
        } else if (gPads[HPAD_PORT_1].rstickX > 187) {
            menu->functionCurvePreview.y += sFunctionCurveEditStep;
        }
        if (menu->functionCurvePreview.z > 1.0f) {
            menu->functionCurvePreview.z = 1.0f;
        }
        if (menu->functionCurvePreview.z < 0.0f) {
            menu->functionCurvePreview.z = 0.0f;
        }
        if (menu->functionCurvePreview.x > 1.0f) {
            menu->functionCurvePreview.x = 1.0f;
        }
        if (menu->functionCurvePreview.x < 0.0f) {
            menu->functionCurvePreview.x = 0.0f;
        }
        if (menu->functionCurvePreview.w > 1.0f) {
            menu->functionCurvePreview.w = 1.0f;
        }
        if (menu->functionCurvePreview.w < 0.0f) {
            menu->functionCurvePreview.w = 0.0f;
        }
        if (menu->functionCurvePreview.y > 1.0f) {
            menu->functionCurvePreview.y = 1.0f;
        }
        if (menu->functionCurvePreview.y < 0.0f) {
            menu->functionCurvePreview.y = 0.0f;
        }
    }
    mtMiscRequestCurvePreview(menu, &menu->functionCurvePreview);
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00382C10
u32 evtMenuPresentReceiveDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "PRESENT MENU");
    return 2;
}


/* Draws the rows of the present (receive) page (one row per call, index = third argument). */
// FUN_00382C80
void evtMenuPresentReceiveDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    u32 flags;
    f32 depth;
    s32 y;

    flags = 0;
    if (menu->selectedField == index) {
        flags = 4;
    }
    switch (index) {
    case 0:
        y = row * 12;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 12, y, depth, 0, "MORAWANAI JUMPFRAME ");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0x19) * 12, y, depth, flags, "%d", menu->fields.i[0]);
        break;
    default:
        return;
    }
}


/* MORAU PRESENT editor: one row "MORAWANAI JUMPFRAME" (the frame jumped to when the present is not accepted).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00382D60
int evtMenuPresentReceivePage(s32 column, s32 row, EvtEventWork* menu)
{
  s32 delta;

  delta = 0;
  evtMenuDrawList(column,row,0x1e,5,0,1,menu,(code *)evtMenuPresentReceiveDrawTitle,(code *)evtMenuPresentReceiveDrawRow);
  if (menu->state != EVT_MENU_PAGE_PRESENT_RECEIVE) {
    return 0;
  }
  switch (menu->selectedField) {
  case 0:
    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) {
      delta = 1;
    }
    else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0) {
      delta = -1;
    }
    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) != 0) {
      delta = 10;
    }
    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) != 0) {
      delta = -10;
    }
    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R2) != 0) {
      delta = 100;
    }
    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L2) != 0) {
      delta = -100;
    }
    menu->fields.i[0] = menu->fields.i[0] + delta;
    if (menu->fields.i[0] < 0) {
      menu->fields.i[0] = 0;
    }
    if (30000 < menu->fields.i[0]) {
      menu->fields.i[0] = 30000;
    }
    break;
  }
  if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
    delta = 1;
  }
  else {
    delta = -(u32)((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0);
  }
  return delta;
}


// FUN_00382EC0
u32 evtMenuFieldObjAnimDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "FIELD OBJ ANIM MENU");
    return 2;
}


/* measured: evtMenuAnimParamsDrawRow nd 9 -> 0 with opt_propagation off (the count page scales row in place, as retail does; the other pages keep it in y) */
#pragma push
#pragma opt_propagation off
/* Row drawer of the animation parameters (motion number with the count of loaded animations, loop mode,
 * interpolation, offset, speed) shared by the FIELD OBJ ANIM page. */
// FUN_00382F30
void evtMenuAnimParamsDrawRow(s32 column, s32 row, s32 page, EvtEventWork* work)
{
    s32 style = 0;
    EvtChildNode* child;
    Resrc* res;
    Model* model;
    s32 count;
    s32 i;
    s32 y;
    f32 depth;

    child = evtMenuGetSelectedChild(work);
    if (work->selectedField == page)
    {
        style = 4;
    }
    switch (page)
    {
    case 0:
        y = row * 0xc;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "MOT NO ");
        count = 0;
        res = MT_Scene_GetRes(child->payload.h00382f30.resourceId);
        if (res != NULL)
        {
            count = evtMenuCountAnims(((ResrcModelFld*)res)->mdl, 0);
        }
        row = row * 0xc;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 0x10) * 0xc, row, depth, style, "%d", work->fields.i[0]);
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 0x13) * 0xc, row, depth, style, "(MAX %d)", count);
        break;
    case 1:
        y = row * 0xc;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "LOOP ");
        switch (work->fields.i[1])
        {
        case 0:
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "REPEAT ");
            break;
        case 1:
            depth = evtMenuLayerDepth(work->layer);
            evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "END ");
            break;
        }
        break;
    case EVT_ANIM_ROW_HOKAN:
        y = row * 0xc;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "HOKAN NO ");
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d", work->fields.i[2]);
        break;
    case EVT_ANIM_ROW_OFFSET:
        y = row * 0xc;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "OFFSET NO ");
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d", work->fields.i[3]);
        break;
    case EVT_ANIM_ROW_SPEED:
        y = row * 0xc;
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SPEED ");
        depth = evtMenuLayerDepth(work->layer);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d", work->fields.i[4]);
        break;
    }
}
#pragma pop


/* FIELDOBJ ANIM editor: "MOT NO" (max from the loaded animations), "LOOP" REPEAT / END, "HOKAN NO", "OFFSET NO",
 * "SPEED" of the field object's animation.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00383360
s32 evtMenuFieldObjAnimPage(s32 column, s32 row, EvtEventWork* menu)
{
    EvtChildNode* child;
    u16 buttons;

    child = evtMenuGetSelectedChild(menu);
    evtMenuDrawList(column, row, 30, 9, 0, 1, menu, evtMenuFieldObjAnimDrawTitle, evtMenuAnimParamsDrawRow);
    if (menu->state != EVT_MENU_PAGE_FIELDOBJ_ANIM) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 5;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->selectedField == EVT_ANIM_ROW_WRAP) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    switch (menu->selectedField) {
    case 0: {
        s32 count = 0;
        Resrc* resource = MT_Scene_GetRes(child->payload.h00382f30.resourceId);

        if (resource != NULL) {
            count = evtMenuCountAnims(((ResrcModelFld*)resource)->mdl, 0);
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[0]++;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            menu->fields.i[0] += 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[0]--;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            menu->fields.i[0] -= 10;
        }
        if (menu->fields.i[0] >= count) {
            menu->fields.i[0] = count - 1;
        }
        if (menu->fields.i[0] < 0) {
            menu->fields.i[0] = 0;
        }
        break;
    }
    case 1:
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
            (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT)) {
            menu->fields.i[1] = menu->fields.i[1] == 0;
        }
        break;
    case EVT_ANIM_ROW_HOKAN:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[2]++;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            menu->fields.i[2] += 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[2]--;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            menu->fields.i[2] -= 10;
        }
        if (menu->fields.i[2] < 0) {
            menu->fields.i[2] = 0;
        }
        break;
    case EVT_ANIM_ROW_OFFSET:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[3]++;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            menu->fields.i[3] += 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[3]--;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            menu->fields.i[3] -= 10;
        }
        if (menu->fields.i[3] < 0) {
            menu->fields.i[3] = 0;
        }
        break;
    case EVT_ANIM_ROW_SPEED:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[4]++;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) {
            menu->fields.i[4] += 10;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[4]--;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) {
            menu->fields.i[4] -= 10;
        }
        if (menu->fields.i[4] > 500) {
            menu->fields.i[4] = 500;
        }
        if (menu->fields.i[4] < 10) {
            menu->fields.i[4] = 10;
        }
        break;
    }
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00383810
u32 evtMenuPresentGiveDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "PRESENT AGERU MENU");
    return 2;
}


/* Draws the rows of the present (give) page (one row per call, index = third argument). */
// FUN_00383880
void evtMenuPresentGiveDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    EvtChildNode* child;
    u32 style;
    f32 depth;

    style = 0;
    child = evtMenuGetSelectedChild(menu);
    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "AGENAI        JUMP ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[0]);
            break;
        }
    case 1: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "SHOU YOROKOBI JUMP ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[1]);
            break;
        }
    case EVT_PRESENT_ROW_MIDDLE_JUMP: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "TYUU YOROKOBI JUMP ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[2]);
            break;
        }
    case EVT_PRESENT_ROW_HIGH_JUMP: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "DAI  YOROKOBI JUMP ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[3]);
            break;
        }
    case EVT_PRESENT_ROW_TARGET_RES_ID: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "AITE  RESID ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[4] & 0x3ff);
            break;
        }
    case EVT_PRESENT_ROW_JOY_MOTION: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "AITE YOROKOBI MOTNO ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[5] & 0x3ff);
            break;
        }
    case EVT_PRESENT_ROW_NEXT_MOTION: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "NEXT MOTNO ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[6] & 0x3ff);
            break;
        }
    case EVT_PRESENT_ROW_TYPE: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "TYPE ");
            switch (menu->fields.i[7]) {
            case 0:
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                    "NORMAL");
                break;
            case 1:
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                    "CHRISTMAS");
                break;
            }
            break;
        }
    }
}


/* AGERU PRESENT editor: the jump frames for AGENAI / SHOU / TYUU / DAI YOROKOBI (no gift, small, medium, big joy),
 * "AITE RESID" (the recipient's resource), "AITE YOROKOBI MOTNO" and "NEXT MOTNO".
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00383D80
s32 evtMenuPresentGivePage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 selection;
    u16 repeat;
    u16 buttons;

    evtMenuGetSelectedChild(menu);
    evtMenuDrawList(column, row, 35, 11, 0, 1, menu, evtMenuPresentGiveDrawTitle, evtMenuPresentGiveDrawRow);
    if (menu->state != EVT_MENU_PAGE_PRESENT_GIVE) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == EVT_PRESENT_ROW_TYPE) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    selection = menu->selectedField;
    switch (selection) {
    case 0:
    case 1:
    case EVT_PRESENT_ROW_MIDDLE_JUMP:
    case EVT_PRESENT_ROW_HIGH_JUMP:
    case EVT_PRESENT_ROW_JOY_MOTION:
    case EVT_PRESENT_ROW_NEXT_MOTION: {
        s32* fields;
        s32* field;
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            menu->fields.i[selection]++;
        } else if (repeat & HPAD_BTN_R1) {
            menu->fields.i[selection] += 10;
        } else if (repeat & HPAD_BTN_LEFT) {
            menu->fields.i[selection]--;
        } else if (repeat & HPAD_BTN_L1) {
            menu->fields.i[selection] -= 10;
        }
        fields = menu->fields.i;
        field = fields + selection;
        if (*field < 0) {
            *field = 0;
        }
        if (*field > 30000) {
            *field = 30000;
        }
        break;
    }
    case EVT_PRESENT_ROW_TARGET_RES_ID:
        break;
    case EVT_PRESENT_ROW_TYPE:
        repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
        if (repeat & HPAD_BTN_RIGHT) {
            menu->fields.i[7]++;
        } else if (repeat & HPAD_BTN_R1) {
            menu->fields.i[7] += 10;
        } else if (repeat & HPAD_BTN_LEFT) {
            menu->fields.i[7]--;
        } else if (repeat & HPAD_BTN_L1) {
            menu->fields.i[7] -= 10;
        }
        if (menu->fields.i[7] < 0) {
            menu->fields.i[7] = 1;
        }
        if (menu->fields.i[7] >= 2) {
            menu->fields.i[7] = 0;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00384060
u32 evtMenuDebugDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "DEBUG MENU");
    return 2;
}


/* Draws the rows of the debug values page (one row per call, index = third argument). */
// FUN_003840D0
void evtMenuDebugDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    u32 style;
    f32 depth;

    style = 0;
    evtMenuGetSelectedChild(menu);
    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "COMU LV ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style, "%d", menu->fields.i[0]);
            break;
        }
    case 1: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "COUNTER NO");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style, "%d", menu->fields.i[0]);
            break;
        }
    case 2: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "COUNTER VALUE");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style, "%d", menu->fields.i[0]);
            break;
        }
    case 3: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "CONDITION");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style, "KAZE", menu->fields.i[0]);
            break;
        }
    }
    return;
}


/* DEBUG MENU page of the event editor: rows "COMU LV", "COUNTER NO", "COUNTER VALUE" and "CONDITION" (KAZE ...) that
 * set the test values for the condition jumps while the event plays.
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00384370
int evtMenuDebugPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 result;
    s32 selected;

    evtMenuGetSelectedChild(menu);
    evtMenuDrawList(column, row, 0x1e, 9, 0, 1, menu, (code *)&evtMenuDebugDrawTitle, (code *)&evtMenuDebugDrawRow);
    result = menu->state;
    if (result != 0x2c) {
        result = 0;
    }
    else {
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0) {
            selected = menu->selectedField;
            if (selected == 0) {
                menu->selectedField = 3;
            }
            else {
                menu->selectedField = selected - 1;
            }
        }
        else {
            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0) {
                selected = menu->selectedField;
                if (selected == 3) {
                    menu->selectedField = 0;
                }
                else {
                    menu->selectedField = selected + 1;
                }
            }
        }
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
            result = 1;
        }
        else {
            result = -(u32)((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0);
        }
    }
    return result;
}


// FUN_003844B0
u32 evtMenuCardEffectDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CARD EFFECT MENU");
    return 2;
}


/* measured: evtMenuCardEffectDrawRow nd 42 -> 0 with opt_lifetimes on */
#pragma push
#pragma opt_lifetimes on
/* Draws the rows of the card effect page (one row per call, index = third argument). */
// FUN_00384520
void evtMenuCardEffectDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    u32 style = 0;
    s32 y;
    f32 depth;
    const char* names[4] = {"KAIKIN", "LVUP", "REVERSE", "HAMETU"};

    evtMenuGetSelectedChild(menu);
    if (menu->selectedField == index)
    {
        style = 4;
    }
    switch (index)
    {
    case 0:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "TYPE ");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%s", names[menu->fields.i[0]]);
        break;
    case 1:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SHUZINKOU RESID");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[1] & 0x3ff); /* low 10 bits of the packed id|kind word are the resource id */
        break;
    case 2:
        if (menu->fields.i[0] == 0)
        {
            y = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, y, depth, 0, "COMU ID");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[2]);
        }
        break;
    }
}
#pragma pop
#pragma opt_lifetimes reset


/* CARDEFF editor: "TYPE" KAIKIN / LVUP / REVERSE / HAMETU, "SHUZINKOU RESID" and "COMU ID" (the Social Link the card
 * belongs to).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00384780
s32 evtMenuCardEffectPage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 lastField = 1;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    evtMenuGetSelectedChild(menu);
    evtMenuDrawList(column, row, 30, 6, 0, 1, menu, evtMenuCardEffectDrawTitle, evtMenuCardEffectDrawRow);
    if (menu->state != EVT_MENU_PAGE_CARD_EFFECT) {
        return 0;
    }

    if (menu->fields.i[0] == 0) {
        lastField = 2;
    }
    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = lastField;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == lastField) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    switch (menu->selectedField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[0]++;
            menu->fields.i[1] = 0;
            menu->fields.i[2] = 0;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[0]--;
            menu->fields.i[1] = 0;
            menu->fields.i[2] = 0;
        }
        value = menu->fields.i[0];
        if (value >= 4) {
            menu->fields.i[0] = 0;
        } else if (value < 0) {
            menu->fields.i[0] = 3;
        }
        break;
    case EVT_CARD_ROW_COMU_ID:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[2]++;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[2]--;
        }
        value = menu->fields.i[2];
        if (value >= 30) {
            menu->fields.i[2] = 0;
        } else if (value < 0) {
            menu->fields.i[2] = 29;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003849E0
u32 evtMenuFootstepDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "ASIOTO MENU");
    return 2;
}


/* Draws the rows of the footstep sound page (one row per call, index = third argument). */
// FUN_00384A50
void evtMenuFootstepDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    u32 style;
    f32 depth;

    style = 0;
    evtMenuGetSelectedChild(menu);
    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "ASIOTO USE ");
            if (menu->fields.i[8] == 0) {
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "FALSE");
            }
            else {
                depth = evtMenuLayerDepth(menu->layer);
                evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "TRUE");
            }
            break;
        }
    case 1: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "ASIOTO CHNO ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "%d", menu->fields.i[9]);
            break;
        }
    case 2: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "ASIOTO KANKAKU ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "%d", menu->fields.i[10]);
            break;
        }
    case 3: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "ASIOTO WAIT ");
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "%d", menu->fields.i[11]);
            break;
        }
    }
    return;
}


static u8 sFootstepPreset;

/* Footstep sound page ("ASIOTO" = footsteps): "ASIOTO USE" FALSE / TRUE, "ASIOTO CHNO" (0..3), "ASIOTO KANKAKU"
 * (interval) and "ASIOTO WAIT"; Triangle + Left / Right cycles three presets (interval / wait 13 / 6 or 8 / 6).
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00384D30
s32 evtMenuFootstepPage(s32 column, s32 row, EvtEventWork* menu)
{
    EvtChildNode* child;
    u16 buttons;

    child = evtMenuGetSelectedChild(menu);
    evtMenuDrawList(column, row, 30, 6, 0, 1, menu, evtMenuFootstepDrawTitle, evtMenuFootstepDrawRow);
    if (menu->state != EVT_MENU_PAGE_FOOTSTEP) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 3;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) {
        if (menu->selectedField == EVT_FOOTSTEP_ROW_WAIT) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    if (gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_TRIANGLE) {
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            sFootstepPreset++;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            sFootstepPreset--;
        }
        if (sFootstepPreset > 2) {
            sFootstepPreset = 0;
        }
        /* Retail retains the lower-bound check on the unsigned preset byte. */
        if (sFootstepPreset < 0) {
            sFootstepPreset = 2;
        }
        switch (sFootstepPreset) {
        case 1:
            menu->fields.i[10] = 13;
            menu->fields.i[11] = 6;
            break;
        case 2:
            menu->fields.i[10] = 8;
            menu->fields.i[11] = 6;
            break;
        }
    } else {
        sFootstepPreset = 0;
        switch (menu->selectedField) {
        case 0:
            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) ||
                (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT)) {
                menu->fields.i[8] = menu->fields.i[8] == 0;
            }
            break;
        case 1: {
            s32 value;
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                menu->fields.i[9]++;
            }
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                menu->fields.i[9]--;
            }
            value = menu->fields.i[9];
            if (value >= 4) {
                menu->fields.i[9] = 0;
            } else if (value < 0) {
                menu->fields.i[9] = 3;
            }
            break;
        }
        case EVT_FOOTSTEP_ROW_PERIOD: {
            s32 value;
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                menu->fields.i[10]++;
            }
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                menu->fields.i[10]--;
            }
            value = menu->fields.i[10];
            if (value >= 61) {
                menu->fields.i[10] = 0;
            } else if (value < 0) {
                menu->fields.i[10] = 60;
            }
            break;
        }
        case EVT_FOOTSTEP_ROW_WAIT: {
            s32 value;
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
                menu->fields.i[11]++;
            }
            if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
                menu->fields.i[11]--;
            }
            value = menu->fields.i[11];
            if (value >= 61) {
                menu->fields.i[11] = 0;
            } else if (value < 0) {
                menu->fields.i[11] = 60;
            }
            break;
        }
        }
    }
    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        switch (menu->node->kind) {
        case EVT_NODE_KIND_UNIT:
        case EVT_NODE_KIND_PACK_UNIT:
            switch (child->payload.op.operation) {
            case EVT_UNIT_MODE_POS_CHANGE_D:
                menu->selectedField = 6;
                break;
            case EVT_UNIT_MODE_ROT_CHANGE:
                menu->selectedField = 3;
                break;
            }
            break;
        }
        return 1;
    }
    if (buttons & HPAD_BTN_CIRCLE) {
        switch (menu->node->kind) {
        case EVT_NODE_KIND_UNIT:
        case EVT_NODE_KIND_PACK_UNIT:
            switch (child->payload.op.operation) {
            case EVT_UNIT_MODE_POS_CHANGE_D:
                menu->selectedField = 6;
                break;
            case EVT_UNIT_MODE_ROT_CHANGE:
                menu->selectedField = 3;
                break;
            }
            break;
        }
        return -1;
    }
    return 0;
}


// FUN_003851F0
u32 evtMenuSpuSeDrawTitle(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = evtMenuLayerDepth(menu->layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "SPU SE MENU");
    return 2;
}


/* measured: evtMenuSpuSeDrawRow nd 63 -> 0 with opt_lifetimes on */
#pragma push
#pragma opt_lifetimes on
/* Draws the rows of the spu sound effect page (one row per call, index = third argument). */
// FUN_00385260
void evtMenuSpuSeDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    u32 style = 0;
    s32 y;
    s32 choice;
    f32 depth;
    const char* choices[2] = {"BSE", "COMSE"};

    evtMenuGetSelectedChild(menu);
    if (menu->selectedField == index)
    {
        style = 4;
    }
    switch (index)
    {
    case 0:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SPUSE TYPE ");
        choice = menu->fields.i[0];
        if (choice < 2)
        {
            depth = evtMenuLayerDepth(menu->layer);
            evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%s", choices[choice]);
        }
        break;
    case 1:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "CHNO ");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[1]);
        break;
    case 2:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SET NUMBER ");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[2]);
        break;
    case 3:
        y = row * 0xc;
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SEQ NUMBER ");
        depth = evtMenuLayerDepth(menu->layer);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[3]);
        break;
    }
}
#pragma pop
#pragma opt_lifetimes reset


/* SPU_SE editor: "SPUSE TYPE" BSE / COMSE, "CHNO", "SET NUMBER" and "SEQ NUMBER".
 * Returns 0 (no input: the dispatcher goes on to the next stacked page), 1 (Cross: the commit handler runs) or -1
 * (Circle: the page is popped). */
// FUN_00385520
s32 evtMenuSpuSePage(s32 column, s32 row, EvtEventWork* menu)
{
    s32 selection;
    u16 repeat;
    u16 buttons;

    evtMenuGetSelectedChild(menu);
    evtMenuDrawList(column, row, 30, 6, 0, 1, menu, evtMenuSpuSeDrawTitle, evtMenuSpuSeDrawRow);
    if (menu->state != EVT_MENU_PAGE_SPU_SE) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 3;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 3) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    switch (menu->selectedField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[0]++;
        } else if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[0]--;
        }
        if (menu->fields.i[0] >= 2) {
            menu->fields.i[0] = 0;
        } else if (menu->fields.i[0] < 0) {
            menu->fields.i[0] = 1;
        }
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[1]++;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[1]--;
        }
        if (menu->fields.i[1] >= 2) {
            menu->fields.i[1] = 0;
        } else if (menu->fields.i[1] < 0) {
            menu->fields.i[1] = 1;
        }
        break;
    case EVT_SPU_SE_ROW_SET_NUMBER:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[2]++;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[2]--;
        }
        if (menu->fields.i[2] >= 5) {
            menu->fields.i[2] = 0;
        } else if (menu->fields.i[2] < 0) {
            menu->fields.i[2] = 4;
        }
        break;
    case EVT_SPU_SE_ROW_SEQ_NUMBER:
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) {
            menu->fields.i[3]++;
        }
        if (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) {
            menu->fields.i[3]--;
        }
        if (menu->fields.i[3] >= 128) {
            menu->fields.i[3] = 0;
        } else if (menu->fields.i[3] < 0) {
            menu->fields.i[3] = 127;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn.justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00385860
u32 evtMenuRunPage(s32 menuId, u32 layer, u32 column, u32 row, EvtEventWork* menu)
{
    u32 result;
    code *entry;

    entry = &gEvtMenuPageUpdateHandlers[menuId];
    if (*entry == 0) {
        result = 0;
    }
    else {
        menu->menuId = menuId;
        menu->layer = layer;
        result = (*entry)(column, row, menu);
    }
    return result;
}
/* measured: retail forms the slot address base first (nd 2 -> 0, same 204 bytes). */
#pragma push
#pragma opt_loop_invariants on
/* Creates the seven hidden background panels the editor pages are drawn on. */
// FUN_003858C0
void evtMenuCreatePanels(EvtEventWork* work)
{
  EvtMenuIconDesc desc;
  s32 i;
  u32* resource;

  desc.first = 0;
  desc.second = 0;
  desc.width = 0x82;
  desc.height = 0x120;
  desc.position.x = 0.0f;
  desc.position.y = 0.0f;
  desc.color.rgba.a = 0xb4;
  desc.color.rgba.r = 0x0a;
  desc.color.rgba.b = 0x0a;
  desc.color.rgba.g = 0x40;

  for (i = 0; i < 7; i = i + 1) {
    work->slots.panelHandles[i] =
        FUN_001005b0(2.0f,work->slots.viewerTask,desc.position,&desc,desc.color.word);
    resource = (u32 *)H_Cursor_GetShouldDrawPtr(work->slots.panelHandles[i]);
    *resource = 0;
  }
  return;
}
#pragma pop


/* Positions one translucent background panel of the editor behind a page, highlighted when the page is the current
 * one. */
// FUN_00385990
void evtMenuPlacePanel(EvtEventWork* work, s32 x, s32 y, s32 width, u32 height, f32 depth)
{
  RwV2d pos;
  RwRect rect;
  RwRGBA color;
  u32* slot;
  s32 handle;
  s8 index;

  if (work->slots.slotCount >= 7) {
    K_Assert("mt_evtMenu.c",0x2bf7);
  }

  index = work->slots.slotCount;
  work->slots.slotCount = index + 1;

  handle = work->slots.panelHandles[index];
  if (handle != 0) {
    slot = (u32 *)H_Cursor_GetShouldDrawPtr(handle);
    *slot = 1;

    if (work->menuId != EVT_MENU_PAGE_SPRITE) {
      pos.x = (f32)x;
      pos.y = (f32)y;
      FUN_00100710(handle,pos);
      FUN_00100770(handle,depth);
      rect.x = 0;
      rect.y = 0;
      rect.w = width;
      rect.h = height;
      FUN_00100740(handle,rect);
      if (work->state == work->menuId) {
        color.a = 0xd2;
        color.r = 0x1e;
        color.b = 0x1e;
        color.g = 0x50;
      }
      else {
        color.a = 0x64;
        color.r = 0x0a;
        color.b = 0x0a;
        color.g = 0x3c;
      }
      FUN_00100780(handle,color);
    }
  }
  return;
}


// FUN_00385B20
void evtMenuHidePanels(EvtEventWork* menu)
{
    u32* slot;
    s32 i;
    u32* handle;

    menu->slots.slotCount = 0;
    for (i = 0; i < 7; i++) {
        handle = &menu->slots.panelHandles[i];
        if (*handle != 0) {
            slot = (u32*)H_Cursor_GetShouldDrawPtr(*handle);
            *slot = 0;
        }
    }
}


// FUN_00385b90


void evtMenuViewerTeardownNoop(EvtEventWork* work)



{

  return;

}


// FUN_00385BA0


void evtMenuWindowDebugCallback(void* value)



{
  printf("this is new menu func lid=%d\n",0);

  return;

}


/* Opens the value window of a B_UP (bust-up) child: position X / Y, bust-up number, clothes (FUKU) and expression
 * (HYOUJOU). */
// FUN_00385BD0
KwlnTask* evtMenuOpenBustupWindow(EvtEventWork* menu, KwlnTask* parentWindow)
{
    static const KWindowEntryDescriptor descriptors[5] = {
        {"X", 3, NULL, 0, -1024, 1024, 0, evtMenuWindowDebugCallback},
        {"Y", 3, NULL, 0, -1024, 1024, 0, evtMenuWindowDebugCallback},
        {"BUPNO", 3, NULL, 0, 0, 100, 0, NULL},
        {"FUKU", 3, NULL, 0, 0, 15, 1, NULL},
        {"HYOUJOU", 3, NULL, 0, 0, 100, 0, NULL},
    };
    u32 value;
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(parentWindow, EVT_EDIT_BUSTUP_BOX_X, EVT_EDIT_BUSTUP_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 5);
    sdkLboxSetRequest(window, 1);
    value = menu->fields.i[0];
    field = sdkLboxGetValuePtr(window, 0);
    *field = value;
    value = menu->fields.i[1];
    field = sdkLboxGetValuePtr(window, 1);
    *field = value;
    value = menu->fields.i[2];
    field = sdkLboxGetValuePtr(window, EVT_EDIT_BUSTUP_ROW_NUMBER);
    *field = value;
    value = menu->fields.i[3];
    field = sdkLboxGetValuePtr(window, EVT_EDIT_BUSTUP_ROW_OUTFIT);
    *field = value;
    value = menu->fields.i[4];
    field = sdkLboxGetValuePtr(window, EVT_EDIT_BUSTUP_ROW_EXPRESSION);
    *field = value;
    menu->value16c = 0;
    return window;
}


/* Opens the ambient + directional light value window of a SLIGHT child (window kind 4), previewed live on the scene. */
// FUN_00385CD0
KwlnTask* evtMenuOpenLightWindow(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[8] = {
        {"AMB R", 4, NULL, 0, 0, 1, 0, NULL},
        {"AMB G", 4, NULL, 0, 0, 1, 0, NULL},
        {"AMB B", 4, NULL, 0, 0, 1, 0, NULL},
        {"DIR R", 4, NULL, 0, 0, 1, 0, NULL},
        {"DIR G", 4, NULL, 0, 0, 1, 0, NULL},
        {"DIR B", 4, NULL, 0, 0, 1, 0, NULL},
        {"DIR Y", 3, NULL, 0, 0, 359, 0, NULL},
        {"DIR X", 3, NULL, 0, 0, 359, 0, NULL},
    };
    KwlnTask* window;
    int intValue;
    u32* floatField;
    int* intField;
    float unused;
    float value;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_LIGHT_BOX_X, EVT_EDIT_LIGHT_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 8);
    sdkLboxSetRequest(window, 1);
    value = menu->fields.f[0];
    floatField = (u32*)sdkLboxGetFloatValuePtr(window, 0);
    *(float *)floatField = value;
    value = menu->fields.f[1];
    floatField = (u32*)sdkLboxGetFloatValuePtr(window, 1);
    *(float *)floatField = value;
    value = menu->fields.f[2];
    floatField = (u32*)sdkLboxGetFloatValuePtr(window, 2);
    *(float *)floatField = value;
    value = menu->fields.f[3];
    floatField = (u32*)sdkLboxGetFloatValuePtr(window, 3);
    *(float *)floatField = value;
    value = menu->fields.f[4];
    floatField = (u32*)sdkLboxGetFloatValuePtr(window, 4);
    *(float *)floatField = value;
    value = menu->fields.f[5];
    floatField = (u32*)sdkLboxGetFloatValuePtr(window, 5);
    *(float *)floatField = value;
    intValue = (int)menu->fields.f[6];
    intField = sdkLboxGetValuePtr(window, EVT_EDIT_LIGHT_ROW_DIR_Y);
    *intField = intValue;
    intValue = (int)menu->fields.f[7];
    intField = sdkLboxGetValuePtr(window, EVT_EDIT_LIGHT_ROW_DIR_X);
    *intField = intValue;
    return window;
}


/* Opens the value window for the scene's field destination (major, minor, FBN and ENV numbers). */
// FUN_00385E20
KwlnTask* evtMenuOpenFieldNoWindow(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[4] = {
        {"FIELD MAJOR NO", 3, NULL, 1, 0, 255, 0, NULL},
        {"FIELD MINOR NO", 3, NULL, 0, 0, 255, 0, NULL},
        {"FBN         NO", 3, NULL, 0, 0, 255, 0, NULL},
        {"ENV         NO", 3, NULL, 0, 0, 10000, 0, NULL},
    };
    u32 value;
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_FIELD_BOX_X, EVT_EDIT_FIELD_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 4);
    sdkLboxSetRequest(window, 1);
    value = menu->fields.i[0];
    field = sdkLboxGetValuePtr(window, 0);
    *field = value;
    value = menu->fields.i[1];
    field = sdkLboxGetValuePtr(window, 1);
    *field = value;
    value = menu->fields.i[2];
    field = sdkLboxGetValuePtr(window, EVT_EDIT_FIELD_NO_ROW_FBN);
    *field = value;
    value = menu->fields.i[3];
    field = sdkLboxGetValuePtr(window, EVT_EDIT_FIELD_NO_ROW_ENV);
    *field = value;
    return window;
}


// FUN_00385F00
KwlnTask* evtMenuOpenPcControlWindow(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[1] = {
        {"PC CONTROL?", 2, NULL, 0, 0, 1, 0, NULL},
    };
    int value;
    int* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_FIELD_BOX_X, EVT_EDIT_FIELD_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 1);
    sdkLboxSetRequest(window, 1);
    value = menu->sceneInfo.pcControl;
    field = sdkLboxGetValuePtr(window, 0);
    *field = (int)value;
    return window;
}


/* Opens the value window of a P3EFF CREATE child (effect bank, effect number, draw 2D flag), window kind 6. */
// FUN_00385F90
KwlnTask* evtMenuOpenEffectCreateWindow(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[3] = {
        {"BANK   NO", 3, NULL, 1, 0, 16, 0, NULL},
        {"EFFECT NO", 3, NULL, 1, 0, 8, 0, NULL},
        {"DRAW  2D?", 2, NULL, 0, 0, 1, 0, NULL},
    };
    u32 value;
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_MOVE_BOX_X, EVT_EDIT_MOVE_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 3);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 6;
    value = menu->fields.i[0];
    field = sdkLboxGetValuePtr(window, 0);
    *field = value;
    value = menu->fields.i[1];
    field = sdkLboxGetValuePtr(window, 1);
    *field = value;
    value = menu->fields.i[2];
    field = sdkLboxGetValuePtr(window, EVT_EDIT_EFFECT_CREATE_ROW_DRAW_2D);
    *field = value;
    return window;
}


// FUN_00386060
KwlnTask* evtMenuOpenEffectMoveWindow(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[2] = {
        {"BANK   NO", 3, NULL, 1, 0, 16, 0, NULL},
        {"LENGTH ", 3, NULL, 1, 0, 5000, 0, NULL},
    };
    u32 value;
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_MOVE_BOX_X, EVT_EDIT_MOVE_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 2);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 7;
    value = menu->fields.i[0];
    field = sdkLboxGetValuePtr(window, 0);
    *field = value;
    value = menu->fields.i[1];
    field = sdkLboxGetValuePtr(window, 1);
    *field = value;
    return window;
}


// FUN_00386110
void evtMenuGetMovePosWindowVectors(RwV3d** outPosition, RwV3d** outTarget)
{
    *outPosition = &gEvtWindowPosition;
    *outTarget = &gEvtWindowTarget;
    return;
}


// FUN_00386130
KwlnTask* evtMenuOpenMovePosWindow(EvtEventWork* menu, const RwV3d* position, const RwV3d* target)
{
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_MOVE_BOX_X, EVT_EDIT_MOVE_BOX_Y);
    sdkLboxAddDescriptors(window, gEvtMovePosWindowDescriptors, 1);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 8;
    gEvtWindowPosition = *position;
    gEvtWindowTarget = *target;
    return window;
}


// FUN_00386210
void evtMenuGetKubiWindowVectors(RwV3d** outPosition, RwV3d** outTarget)
{
    *outPosition = &gEvtWindowPosition;
    *outTarget = &gEvtWindowTarget;
    return;
}


// FUN_00386230
KwlnTask* evtMenuOpenKubiRotWindow(EvtEventWork* menu, const RwV3d* position, const RwV3d* target)
{
    KwlnTask* window;

    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_MOVE_BOX_X, EVT_EDIT_MOVE_BOX_Y);
    sdkLboxAddDescriptors(window, gEvtKubiRotWindowDescriptors, 1);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 0xc;
    gEvtWindowPosition = *position;
    gEvtWindowTarget = *target;
    return window;
}


// FUN_00386310
KwlnTask* evtMenuOpenCameraMoveWindow(EvtEventWork* menu)
{
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_CAMERA_BOX_X, EVT_EDIT_CAMERA_BOX_Y);
    sdkLboxAddDescriptors(window, gEvtCameraMoveWindowDescriptors, 1);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 9;
    return window;
}


// FUN_00386390
void evtMenuGetUnitPickState(u16** outTable, s32** outCount, u32** outSelected, s32** outValue)
{
    *outTable = sResPickIds;
    *outCount = &sResPickCount;
    *outSelected = &sResPickSelected;
    *outValue = sResPickValueField;
    return;
}


// FUN_003863C0
s32 evtMenuGetUnitPickRow(void)
{
    s32 result;
    s32 i;

    result = -1;
    for (i = 0; i < 2; i++) {
        if (sdkLboxGetSelectedId(sResPickWindow) == i) {
            result = i;
            break;
        }
    }
    return result;
}
/* W414: loop-local declaration-order probes left nd18 unchanged. */
/* measured: evtMenuOpenUnitPickWindow nd 116 -> 0 (retail hoists the table address and the loop bound out of the loops) */
#pragma push
#pragma opt_loop_invariants on
/* Opens the active-camera window (kind 10): view length and the unit the camera follows, listed from the NPC and
 * character resources. */
// FUN_00386430
KwlnTask* evtMenuOpenUnitPickWindow(EvtEventWork* menu, u16 selectedId, u32 value)
{
    KwlnTask* window;
    u32* field;
    Resrc* res;
    s32 i;

    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_CAMERA_BOX_X, EVT_EDIT_CAMERA_BOX_Y);
    sResPickWindow = window;
    sdkLboxAddDescriptors(window, gEvtUnitPickWindowDescriptors, 2);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 10;
    sResPickValueField = sdkLboxGetValuePtr(window, 0);
    field = sdkLboxGetValuePtr(window, 0);
    *field = value;
    sResPickCount = 0;
    res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    while (res != NULL) {
        if (sResPickCount >= 0x1e) {
            break;
        }
        sResPickIds[sResPickCount] = res->resTypeId;
        sResPickCount++;
        res = res->next;
    }
    res = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    while (res != NULL) {
        if (sResPickCount >= 0x1e) {
            break;
        }
        sResPickIds[sResPickCount] = res->resTypeId;
        sResPickCount++;
        res = res->next;
    }
    sResPickSelected = 0;
    for (i = 0; i < sResPickCount; i++) {
        if (selectedId == sResPickIds[i] && selectedId != 0) {
            sResPickSelected = i;
            break;
        }
    }
    return window;
}
#pragma pop


// FUN_003865F0
KwlnTask* evtMenuOpenUseCounterWindow(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[1] = {
        {"USE COUNTER NO", 3, NULL, 0, 0, 8, 0, NULL},
    };
    s32 value;
    int* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_FIELD_BOX_X, EVT_EDIT_FIELD_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 1);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 0xb;
    value = menu->sceneInfo.useCounterNo;
    field = sdkLboxGetValuePtr(window, 0);
    *field = value;
    return window;
}


/* Opens the value window of a PADACT START child: length (ZIKAN), strength (TUYOSA) and the on / off times of the
 * controller vibration (window kind 13). */
// FUN_00386680
KwlnTask* evtMenuOpenPadActWindow(EvtEventWork* menu, u32 value0, u32 value1, u32 value2, u32 value3)
{
    static const KWindowEntryDescriptor descriptors[4] = {
        {"ZIKAN    ", 3, NULL, 0, 0, 3000, 0, NULL},
        {"TUYOSA   ", 3, NULL, 0, 0, 255, 0, NULL},
        {"ON ZIKAN ", 3, NULL, 0, 0, 1000, 0, NULL},
        {"OFF ZIKAN", 3, NULL, 0, 0, 1000, 0, NULL},
    };
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_CHILD_BOX_X, EVT_EDIT_CHILD_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 4);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 0xd;
    field = sdkLboxGetValuePtr(window, 0);
    *field = value0;
    field = sdkLboxGetValuePtr(window, 1);
    *field = value1;
    field = sdkLboxGetValuePtr(window, EVT_EDIT_PADACT_ROW_ON_TIME);
    *field = value2;
    field = sdkLboxGetValuePtr(window, EVT_EDIT_PADACT_ROW_OFF_TIME);
    *field = value3;
    return window;
}


// FUN_00386780
KwlnTask* evtMenuOpenUnitAlphaWindow(EvtEventWork* menu, u32 value0, u32 value1, u32 value2)
{
    static const KWindowEntryDescriptor descriptors[3] = {
        {"LENGTH       ", 3, NULL, 0, 0, 3000, 0, NULL},
        {"ALPHA        ", 3, NULL, 0, 0, 255, 0, NULL},
        {"TOKUSHU ALPHA", 2, NULL, 0, 0, 1, 0, NULL},
    };
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_CHILD_BOX_X, EVT_EDIT_CHILD_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 3);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 0xe;
    field = sdkLboxGetValuePtr(window, 0);
    *field = value0;
    field = sdkLboxGetValuePtr(window, 1);
    *field = value1;
    field = sdkLboxGetValuePtr(window, EVT_EDIT_UNIT_ALPHA_ROW_SPECIAL);
    *field = value2;
    return window;
}


// FUN_00386860
KwlnTask* evtMenuOpenEffectAlphaWindow(EvtEventWork* menu, u32 value0, u32 value1, u32 value2)
{
    static const KWindowEntryDescriptor descriptors[3] = {
        {"BANKNO   ", 3, NULL, 0, 0, 16, 0, NULL},
        {"LENGTH   ", 3, NULL, 0, 0, 3000, 0, NULL},
        {"ALPHA    ", 3, NULL, 0, 0, 255, 0, NULL},
    };
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_CHILD_BOX_X, EVT_EDIT_CHILD_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 3);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 0xf;
    field = sdkLboxGetValuePtr(window, 0);
    *field = value0;
    field = sdkLboxGetValuePtr(window, 1);
    *field = value1;
    field = sdkLboxGetValuePtr(window, EVT_EDIT_EFFECT_ALPHA_ROW_ALPHA);
    *field = value2;
    return window;
}


// FUN_00386940
KwlnTask* evtMenuOpenUnitScaleWindow(EvtEventWork* menu, int value0, f32 value1)
{
    static const KWindowEntryDescriptor descriptors[2] = {
        {"LENGTH   ", 3, NULL, 0, 0, 3000, 0, NULL},
        {"SCALE VAL", 4, NULL, 0, 0, 100, 0, NULL},
    };
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_CHILD_BOX_X, EVT_EDIT_CHILD_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 2);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 0x10;
    field = sdkLboxGetValuePtr(window, 0);
    *field = value0;
    field = (u32*)sdkLboxGetFloatValuePtr(window, 1);
    *(f32*)field = value1;
    return window;
}


// FUN_00386A00
KwlnTask* evtMenuOpenSpuFileWindow(EvtEventWork* menu, u32 value0)
{
    static const KWindowEntryDescriptor descriptors[1] = {
        {"EVENT SPUFILE LOAD", 2, NULL, 0, 0, 1, 0, NULL},
    };
    u32* field;
    KwlnTask* window;
    window = sdkLboxCreate(menu->slots.viewerTask, EVT_EDIT_CHILD_BOX_X, EVT_EDIT_CHILD_BOX_Y);
    sdkLboxAddDescriptors(window, descriptors, 1);
    sdkLboxSetRequest(window, 1);
    menu->value16c = 0x11;
    field = sdkLboxGetValuePtr(window, 0);
    *field = value0;
    return window;
}


// FUN_00386AA0
void evtResetNonWorkPoolByteCounts(void)
{
    s32 slotIndex;
    s32* slots;

    slotIndex = 0;
    slots = gEvtAllocationPoolBytes;
    while (slotIndex < 0xd) {
        if (slotIndex != 0) {
            slots[slotIndex] = 0;
        }
        slotIndex++;
    }
}

