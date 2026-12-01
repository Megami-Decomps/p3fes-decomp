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
extern void FUN_00385b90();
/* The effect-preview start (mt_misc.c: work, two page values) stays unprototyped here: retail rereads both page values for the call, which a
 * prototyped call does not (measured: 20 edit instructions in FUN_00373700 with the prototype). */
void FUN_00395550();
/* Value slots of an edit window (the debug box): integer and float entries. */
extern s32* func_001a41b0(u32 window, s32 index);
extern f32* func_001a42f0(u32 window, s32 index);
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
  u32 resourceHandles[7];
} EvtMenuState;

u32 FUN_001005b0(f32 scale, KwlnTask* parent, RwV2d position, EvtMenuIconDesc* desc, u32 color);

u32 FUN_003976f0(EvtEventWork* work, s32 subIndex, u32* outFirst, u32* outSecond);
extern const char* gEvtOffsetPageLabels[];
extern const char* gEvtOffsetModeLabels[];
extern s8 gEvtOffsetPageAdvance[4];
static const s8 sLabelPartWidth[30] = {6, 5, 6, 6, 6, 6, 6, 7, 5, 5, 12, 4, 11, 4, 12, 5, 4, 9, 9, 12, 10, 5, 13, 12, 5, 10, 5, 6, 14, 11};
EvtMenuLabelRow gEvtMenuLabelRows[51] = {
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 19, 18, 0, 0, 0, 0}, 0, 0},
    {4, {0, 6, 18, 8, 0, 0, 0, 0}, 0, 0},
    {7, {0, 9, 10, 8, 15, 16, 12, 0}, 0, 0},
    {4, {0, 17, 18, 12, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 8, 18, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 8, 1, 0, 0, 0, 0}, 0, 0},
    {3, {0, 1, 2, 0, 0, 0, 0, 0}, 0, 0},
    {4, {0, 3, 4, 5, 0, 0, 0, 0}, 0, 0},
    {4, {0, 1, 10, 11, 0, 0, 0, 0}, 0, 0},
    {5, {0, 1, 13, 5, 18, 0, 0, 0}, 0, 0},
    {3, {0, 13, 5, 0, 0, 0, 0, 0}, 0, 0},
    {6, {0, 1, 8, 3, 12, 18, 0, 0}, 0, 0},
    {3, {0, 13, 5, 0, 0, 0, 0, 0}, 0, 0},
    {4, {0, 13, 5, 20, 0, 0, 0, 0}, 0, 0},
    {4, {0, 13, 5, 20, 0, 0, 0, 0}, 0, 0},
    {4, {0, 13, 5, 18, 0, 0, 0, 0}, 0, 0},
    {5, {0, 13, 5, 20, 18, 0, 0, 0}, 0, 0},
    {4, {0, 9, 10, 8, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 8, 18, 0, 0, 0, 0}, 0, 0},
    {5, {0, 9, 15, 13, 16, 12, 0, 0}, 0, 0},
    {6, {0, 9, 15, 13, 16, 12, 0, 0}, 0, 0},
    {2, {0, 11, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {0, 13, 5, 20, 0, 0, 0, 0}, 0, 0},
    {4, {0, 13, 5, 12, 0, 0, 0, 0}, 0, 0},
    {3, {0, 13, 5, 0, 0, 0, 0, 0}, 0, 0},
    {7, {0, 9, 10, 8, 15, 16, 12, 0}, 0, 0},
    {3, {0, 13, 5, 0, 0, 0, 0, 0}, 0, 0},
    {3, {0, 12, 28, 0, 0, 0, 0, 0}, 0, 0},
    {2, {0, 8, 0, 0, 0, 0, 0, 0}, 0, 0},
    {3, {0, 8, 12, 0, 0, 0, 0, 0}, 0, 0},
    {3, {0, 12, 3, 0, 0, 0, 0, 0}, 0, 0},
    {3, {0, 1, 12, 0, 0, 0, 0, 0}, 0, 0},
    {6, {0, 1, 12, 27, 18, 28, 0, 0}, 0, 0},
    {2, {0, 12, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 23, 18, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 13, 18, 0, 0, 0, 0}, 0, 0},
    {5, {0, 12, 25, 26, 18, 0, 0, 0}, 0, 0},
    {3, {0, 8, 18, 0, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 28, 18, 0, 0, 0, 0}, 0, 0},
    {2, {0, 28, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 28, 18, 0, 0, 0, 0}, 0, 0},
    {2, {0, 28, 0, 0, 0, 0, 0, 0}, 0, 0},
    {3, {0, 12, 18, 0, 0, 0, 0, 0}, 0, 0},
    {2, {0, 28, 0, 0, 0, 0, 0, 0}, 0, 0},
    {2, {0, 28, 0, 0, 0, 0, 0, 0}, 0, 0},
    {2, {0, 28, 0, 0, 0, 0, 0, 0}, 0, 0},
    {4, {0, 29, 12, 28, 0, 0, 0, 0}, 0, 0},
    {4, {0, 12, 19, 18, 0, 0, 0, 0}, 0, 0},
    {4, {0, 29, 12, 28, 0, 0, 0, 0}, 0, 0},
    {3, {0, 28, 18, 0, 0, 0, 0, 0}, 0, 0},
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
EvtMenuLabelRow gEvtMenuPickRows[51] = {
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {2, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {1, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {2, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {1, {2, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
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
    {1, {3, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
    {0, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0},
};
extern code DAT_006a0270[];
typedef struct EvtMenuClampWork {
  u8 pad_000[0xd4];
  s32 state;
  u8 pad_0d8[0xac];
  f32 value;
  f32 minimum;
  f32 maximum;
} EvtMenuClampWork;
extern RwRGBA DAT_007cce48;
extern RwRGBA DAT_007cce4c;
extern u8 DAT_007cce78[5];
extern s32 gEvtBezierPointCursor;
/* The event menu's resource picker (FUN_00386430): its list-box window, the value field of that window, the resource ids it lists
 * (up to 0x1e, from resource lists 3 and 1), how many there are and which one is selected. */
static u32 sResPickWindow;
static s32* sResPickValueField;
static u32 sResPickSelected;
static s32 sResPickCount;
extern RwV3d gEvtPathOrigin;
extern RwV3d gEvtPathTarget;
extern EvtBezierPath gEvtMenuPathBackup; // the path editor's backup copy of gEvtMenuPath
static u16 sResPickIds[0x1e];
extern RwV3d DAT_00958890;
extern RwV3d DAT_009588a0;
/* Descriptor tables whose "END" row carries the empty string at 0x7cd44c: no code refers to that string, so a
 * literal in a static table cannot be placed (link_report: ".sdata: no address"); retail's bytes stay. */
extern const KWindowEntryDescriptor DAT_006a06b0[1];
extern const KWindowEntryDescriptor DAT_006a06d0[1];
extern const KWindowEntryDescriptor DAT_006a06f0[1];
extern const KWindowEntryDescriptor DAT_006a0730[2];
extern u8 *PTR_s_START_0069e100[];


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

u32 FUN_00524388(const char *param_1);
u32 FUN_00523ac8(); // (buffer, format, ...)

float evtCommandParamF32(int param_1);
u32 FUN_00375f30(s32 column, s32 row, EvtEventWork* menu);
u32 evtCutinGetSequenceIndex(EvtEventWork* menu);
static void FUN_0036f680(int* param_1,int* param_2,int param_3,int param_4,u32 param_5, int param_6,int param_7);
/* Menu frame constructor: callers pass the update/draw callbacks as either pointers or raw addresses, so it stays unprototyped. */
void FUN_0036f900();


void FUN_00384520(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00385260(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00100710(u32 task,RwV2d pos);
void FUN_00100740(u32 task,RwRect rect);
void FUN_00100770(u32 task,f32 zOffset);
void FUN_00100780(u32 task,RwRGBA color);
void FUN_00386110(RwV3d** outPosition, RwV3d** outTarget);
void FUN_00386210(RwV3d** outPosition, RwV3d** outTarget);
// Text of a float value slot (mdlEffect.c).
extern u32 FUN_00530da0(f32 value);


#pragma push
#pragma opt_loop_invariants on
// FUN_0036F500
u32 FUN_0036f500(s32 kind)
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
void FUN_0036f5f0(u32 menuId, u16 cursor, u16 page, EvtEventWork* menu)
{
    menu->stackDepth++;
    menu->stack[menu->stackDepth].menuId = menuId & 0xff;
    menu->stack[menu->stackDepth].cursor = cursor;
    menu->stack[menu->stackDepth].page = page;
    menu->state = menuId & 0xff;
}


// FUN_0036F640
s32 FUN_0036f640(EvtEventWork* menu)
{
    s32 menuId;

    if (menu->stackDepth == 0) {
        menu->state = 0;
        menuId = 0;
    } else {
        menu->stackDepth--;
        menuId = menu->stack[menu->stackDepth].menuId;
        menu->state = menuId;
    }
    return menuId;
}


// FUN_0036F680


static void FUN_0036f680(int* listTop,int* pageTop,int totalItems,int pageSize,u32 unused,

                 int downMask,int upMask)



{

  u16 buttons;

  if ((pageTop != 0) && (1 < totalItems)) {

    if ((gPads[HPAD_PORT_1].btn[0].justPressed & upMask) != 0) {
      if (listTop == 0) {
        if (0 < *pageTop) {
          *pageTop = *pageTop + -1;
        }
        else if (totalItems < pageSize) {
          *pageTop = totalItems + -1;
        }
        else {
          *pageTop = pageSize + -1;
        }
      }
      else if (0 < *pageTop) {
        *pageTop = *pageTop + -1;
      }
      else if (0 < *listTop) {
        *listTop = *listTop + -1;
      }
      else if (pageSize < totalItems) {
        *listTop = totalItems - pageSize;
        *pageTop = pageSize + -1;
      }
      else {
        *pageTop = totalItems + -1;
      }
    }
    else if ((gPads[HPAD_PORT_1].btn[0].justReleased & upMask) != 0) {
      if (listTop == 0) {
        if (0 < *pageTop) {
          *pageTop = *pageTop + -1;
        }
      }
      else if (0 < *pageTop) {
        *pageTop = *pageTop + -1;
      }
      else if (0 < *listTop) {
        *listTop = *listTop + -1;
      }
    }
    if ((gPads[HPAD_PORT_1].btn[0].justPressed & downMask) != 0) {
      if (listTop == 0) {
        if (*pageTop < pageSize + -1) {
          *pageTop = *pageTop + 1;
        }
        else {
          *pageTop = 0;
        }
      }
      else if (*pageTop < pageSize + -1) {
        *pageTop = *pageTop + 1;
      }
      else if (*listTop + pageSize < totalItems) {
        *listTop = *listTop + 1;
      }
      else {
        *listTop = 0;
        *pageTop = 0;
      }
    }
    else if ((gPads[HPAD_PORT_1].btn[0].justReleased & downMask) != 0) {
      if (listTop == 0) {
        if (*pageTop < pageSize + -1) {
          *pageTop = *pageTop + 1;
        }
      }
      else if (*pageTop < pageSize + -1) {
        *pageTop = *pageTop + 1;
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
// FUN_0036F900
void FUN_0036f900(column,row,headerHeight,itemCount,firstItem,pageArg,menu,drawHeader,drawItem)
s32 column;
s32 row;
s32 headerHeight;
s32 itemCount;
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
  FUN_00385990(menu,column * 0xc,row * 0xc,headerHeight * 0xc,itemCount * 0xc,
               FUN_0038a220(menu->menuArg) + 1.0f);
  if (drawHeader != 0) {
    added = drawHeader(column,row,menu);
    row = row + added;
    height = height + added;
  }
  callbackValue = (u32)drawItem;
  for (; height < itemCount; height = height + 1) {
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
s32 FUN_0036fa40(EvtEventWork* menu)
{
    return gEvtMenuPickRows[menu->node->kind].parts[menu->subIndex];
}


/* measured: FUN_0036fa80 nd 2 -> 0 with opt_loop_invariants on (retail adds the row base before the part index) */
#pragma push
#pragma opt_loop_invariants on
// FUN_0036FA80
void FUN_0036fa80(s32 column, s32 row, s32 page, EvtEventWork* work)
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
        for (; i < gEvtMenuPickRows[node->kind].count; i++)
        {
            labels = &gEvtMenuPickRows[node->kind];
            part = labels->parts[i];
            x = (column + offset) * 0xc;
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(x, y, depth, 0xe, gEvtOffsetPageLabels[part]);
            if (i == work->subIndex && work->state == 0xf)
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
                depth = FUN_0038a220(work->menuArg);
                evtMenuDrawText(x, nextY, depth, style, "  %d", work->node->half20);
                break;
            case 1:
            {
                EvtNode* target = work->node;
                s8 mode = target->byte22;

                if (mode < 3)
                {
                    depth = FUN_0038a220(work->menuArg);
                    evtMenuDrawText(x, nextY, depth, style, "%s", gEvtOffsetModeLabels[mode]);
                }
                else
                {
                    depth = FUN_0038a220(work->menuArg);
                    evtMenuDrawText(x, nextY, depth, style, "0x%x", target->targetResourceId);
                }
                break;
            }
            case 2:
                if (work->node->byte22 == 0)
                {
                    depth = FUN_0038a220(work->menuArg);
                    evtMenuDrawText(x, nextY, depth, style, "SOUTAI");
                }
                else
                {
                    depth = FUN_0038a220(work->menuArg);
                    evtMenuDrawText(x, nextY, depth, style, "ZETTAI");
                }
                break;
            case 3:
                depth = FUN_0038a220(work->menuArg);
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

// FUN_0036FDA0
s32 FUN_0036fda0(s32 column, s32 row, EvtEventWork* menu)
{
    EvtNode* node = menu->node;
    s16 count;
    s32 kind;
    s32 field;
    s32 part;

    if (node == NULL) {
        return 0;
    }
    if (gEvtMenuPickRows[node->kind].count == 0) {
        return 0;
    }
    FUN_0036f900(column, row, 28, 3, 0, 1, menu, 0, FUN_0036fa80);
    if (menu->state != 0xf) {
        return 0;
    }
    count = gEvtMenuPickRows[node->kind].count;
    if (menu->subIndex >= count && count > 0) {
        menu->subIndex = count - 1;
    }
    kind = node->kind;
    part = gEvtMenuPickRows[kind].parts[menu->subIndex];
    field = menu->subIndex;
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_RIGHT) {
        if (field < gEvtMenuPickRows[kind].count - 1) {
            menu->subIndex = field + 1;
        } else {
            menu->subIndex = 0;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_LEFT) {
        if (field > 0) {
            menu->subIndex = field - 1;
        } else {
            menu->subIndex = gEvtMenuPickRows[kind].count == 0 ? 0 : gEvtMenuPickRows[kind].count - 1;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) {
        /* Push the editor for this field, saving the return page on the stack. */
        switch (part) {
        case 0:
            menu->value16c = menu->node->half20;
            menu->lowerBound = 0;
            menu->upperBound = menu->limit - 1;
            menu->stackDepth++;
            menu->stack[menu->stackDepth].menuId = 7;
            menu->stack[menu->stackDepth].cursor = 0xf;
            menu->stack[menu->stackDepth].page = 10;
            menu->state = 7;
            break;
        case 1:
            menu->unk_108 = 0;
            menu->unk_110 = 0;
            menu->stackDepth++;
            menu->stack[menu->stackDepth].menuId = 0x11;
            menu->stack[menu->stackDepth].cursor = 0xf;
            menu->stack[menu->stackDepth].page = 10;
            menu->state = 0x11;
            break;
        case 2:
            menu->cursor118 = menu->node->byte22;
            menu->itemCount = 2;
            menu->title = "PATH APPLY MODE";
            menu->itemNames = sPathApplyModes;
            menu->stackDepth++;
            menu->stack[menu->stackDepth].menuId = 2;
            menu->stack[menu->stackDepth].cursor = 0x12;
            menu->stack[menu->stackDepth].page = 10;
            menu->state = 2;
            break;
        case 3:
            menu->value16c = menu->node->byte22;
            menu->lowerBound = -1;
            menu->upperBound = 4;
            menu->stackDepth++;
            menu->stack[menu->stackDepth].menuId = 7;
            menu->stack[menu->stackDepth].cursor = 0xf;
            menu->stack[menu->stackDepth].page = 10;
            menu->state = 7;
            break;
        }
        return 1;
    } else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_UP) {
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
            menu->cursor = childCount + 1;
            menu->scroll = 19;
        } else {
            menu->cursor = 0;
            menu->scroll = childCount + 20;
        }
        return -1;
    } else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_DOWN) {
        if (field == 0) {
            menu->childCursor158 = 0;
        } else {
            menu->childCursor158 = 1;
        }
        menu->cursor = 0;
        menu->scroll = 0;
        return -1;
    }
    return -((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00370230
u32 FUN_00370230(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "MOTION CHANGE MENU");
    return 2;
}


/* Counts the animations of one slot that a model has loaded (ids 0..0x3f); the motion pages of FUN_003702a0 and FUN_00382f30 both expand it. */
static inline s32 evtMenuCountAnims(Model* model, u16 slot)
{
    s32 i;
    s32 count = 0;

    for (i = 0; i < 0x40; i++)
    {
        if (func_00318620(model, slot, i) == 1)
        {
            count++;
        }
    }
    return count;
}

/* measured: FUN_003702a0 nd 17 -> 0 with opt_lifetimes on (local label arrays copied from their init images, block-scope counters) */
#pragma push
#pragma opt_lifetimes on
// FUN_003702A0
void FUN_003702a0(s32 column, s32 row, s32 page, EvtEventWork* work)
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
    if (work->editedPage == page)
    {
        style = 4;
    }
    for (i = 0; i < 4; i++)
    {
        if (mdlAnim003185b0(model, i) == 1)
        {
            count = count + 1;
        }
    }
    subIndex = edited.bytes[0];
    mode = work->fields.i[1];
    switch (page)
    {
    case 0:
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "TYPE    %s", typeNames[mode]);
        break;
    case 1:
        if (mode == 0)
        {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "GROUP   %d  (MAX %d)", subIndex, count);
        }
        else if (mode == 1)
        {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "GROUP   DONTUSE");
        }
        break;
    case 2:
        if (mode == 0)
        {
            matches = evtMenuCountAnims(model, subIndex);
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOTNO   %d  (MAX %d)", edited.bytes[1], matches);
        }
        else if (mode == 1)
        {
            if (FUN_003976f0(work, edited.bytes[1], &motionMin, &motionMax) == 1)
            {
                depth = FUN_0038a220(work->menuArg);
                evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOTNO   %d  (%d-%d)", edited.bytes[1], motionMin, motionMax);
            }
            else
            {
                depth = FUN_0038a220(work->menuArg);
                evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOTNO   %d  (NOTABLE)", edited.bytes[1]);
            }
        }
        break;
    case 3:
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "LOOP    %s", loopNames[edited.bytes[2]]);
        break;
    case 4:
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "HOKAN   %d", edited.bytes[3]);
        break;
    case 5:
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "OFFSET  %d", work->fields.i[0]);
        break;
    case 6:
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "SPEED   %d", work->fields.i[6]);
        break;
    case 7:
        count = work->fields.i[2];
        if (count < 2)
        {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOT2USE %s ", boolNames[count]);
        }
        break;
    case 8:
        if (mode == 0)
        {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOT2NO  %d", work->fields.i[3]);
        }
        else if (mode == 1)
        {
            if (FUN_003976f0(work, work->fields.i[3], &motion2Min, &motion2Max) == 1)
            {
                depth = FUN_0038a220(work->menuArg);
                evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOT2NO  %d  (%d-%d)", work->fields.i[3], motion2Min, motion2Max);
            }
            else
            {
                depth = FUN_0038a220(work->menuArg);
                evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "MOT2NO  %d  (NOTABLE)", work->fields.i[3]);
            }
        }
        break;
    case 9:
        count = work->fields.i[4];
        if (count < 2)
        {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "LOOP2   %s", loopNames[count]);
        }
        break;
    case 10:
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "HOKAN2  %d ", work->fields.i[5]);
        break;
    case 0xb:
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "SPEED2  %d ", work->fields.i[7]);
    }
}
#pragma pop


// FUN_003709D0
s32 FUN_003709d0(s32 column, s32 row, EvtEventWork* menu)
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
    FUN_0036f900(column, row, 25, 15, 0, 1, menu, FUN_00370230, FUN_003702a0);
    if (menu->state != 0x10) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->editedPage == 0) {
            menu->editedPage = 0xb;
        } else {
            menu->editedPage--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->editedPage == 0xb) {
            menu->editedPage = 0;
        } else {
            menu->editedPage++;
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
    switch (menu->editedPage) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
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
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                do {
                    if (edited.bytes[0] < 3) {
                        edited.bytes[0]++;
                    } else {
                        edited.bytes[0] = 0;
                    }
                } while (mdlAnim003185b0(model, edited.bytes[0]) == 0);
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                do {
                    if (edited.bytes[0] > 0) {
                        edited.bytes[0]--;
                    } else {
                        edited.bytes[0] = 3;
                    }
                } while (mdlAnim003185b0(model, edited.bytes[0]) == 0);
            }
            group = (s8)edited.value;
            matches = evtMenuCountAnims(model, group);
            if (edited.bytes[1] >= matches) {
                edited.bytes[1] = 0;
            }
        }
        break;
    case 2:
        if (type == 0) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                if (edited.bytes[1] < count - 1) {
                    edited.bytes[1]++;
                } else {
                    edited.bytes[1] = 0;
                }
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                if (edited.bytes[1] > 0) {
                    edited.bytes[1]--;
                } else {
                    edited.bytes[1] = count - 1;
                }
            }
        } else if (type == 1) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                if (edited.bytes[1] >= 9) {
                    edited.bytes[1] = 0;
                } else {
                    edited.bytes[1]++;
                }
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                if (edited.bytes[1] == 0) {
                    edited.bytes[1] = 9;
                } else {
                    edited.bytes[1]--;
                }
            }
        }
        break;
    case 3:
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) ||
            (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT)) {
            edited.bytes[2] = edited.bytes[2] == 0;
        }
        break;
    case 4:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (edited.bytes[3] < 100) {
                edited.bytes[3]++;
            } else {
                edited.bytes[3] = 0;
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            if (edited.bytes[3] > 0) {
                edited.bytes[3]--;
            } else {
                edited.bytes[3] = 100;
            }
        }
        break;
    case 5:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[0]++;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            menu->fields.i[0] += 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[0]--;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            menu->fields.i[0] -= 10;
        }
        if (menu->fields.i[0] < 0) {
            menu->fields.i[0] = 0;
        }
        break;
    case 6:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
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
    case 7:
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) ||
            (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT)) {
            menu->fields.i[2] = menu->fields.i[2] == 0;
        }
        break;
    case 8:
        if (type == 0) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                if (menu->fields.i[3] < count - 1) {
                    menu->fields.i[3]++;
                } else {
                    menu->fields.i[3] = 0;
                }
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                if (menu->fields.i[3] > 0) {
                    menu->fields.i[3]--;
                } else {
                    menu->fields.i[3] = count - 1;
                }
            }
        } else if (type == 1) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                if (menu->fields.i[3] >= 9) {
                    menu->fields.i[3] = 0;
                } else {
                    menu->fields.i[3]++;
                }
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                if (menu->fields.i[3] == 0) {
                    menu->fields.i[3] = 9;
                } else {
                    menu->fields.i[3]--;
                }
            }
        }
        break;
    case 9:
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) ||
            (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT)) {
            menu->fields.i[4] = menu->fields.i[4] == 0;
        }
        break;
    case 10:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    case 11:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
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
    if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) &&
        func_00318620(model, edited.bytes[0], edited.bytes[1]) == 1) {
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) {
        return -1;
    }
    return 0;
}


/* measured: FUN_00371350 nd 14 -> 0 with opt_lifetimes on (typed Resrc list walk, label rows) */
#pragma push
#pragma opt_lifetimes on
// FUN_00371350
void FUN_00371350(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    s32 count;
    u32 style;
    Resrc* res;
    f32 depth;

    count = 0;
    if (index == menu->unk_108 + menu->unk_110) {
        style = 4;
    } else {
        style = 0;
    }
    if (index == 0) {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "DISABLE");
    } else if (index == 1) {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "ALL");
        return;
    } else if (index == 2) {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "UNIT ALL");
        return;
    }
    count += 3;
    res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    while (res != NULL) {
        if (count == index) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "resId 0x%x", res->resTypeId);
            return;
        }
        res = res->next;
        count++;
    }
    res = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    while (res != NULL) {
        if (count == index) {
            depth = FUN_0038a220(menu->menuArg);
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
// FUN_003715B0
s32 FUN_003715b0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 count;
    s32 visibleItems;
    s32 result;

    visibleItems = 15;
    count = 0;
    count += MT_Scene_GetTotalResInList(RESRC_TYPE_MODELNPC);
    count += MT_Scene_GetTotalResInList(RESRC_TYPE_MODELCHAR);
    FUN_0036f900(column, row, 20, visibleItems, menu->unk_108, count + 3, menu, 0,
                 FUN_00371350);
    if (menu->state != 0x11) {
        return 0;
    }
    if (count + 3 < 15) {
        visibleItems = count + 3;
    }
    FUN_0036f680(&menu->unk_108, &menu->unk_110, count + 3, visibleItems, 0, 0x4000, 0x1000);
    FUN_0036f680(NULL, NULL, 1, 1, 0, 0x2000, 0x8000);
    if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) != 0) {
        result = 1;
    } else if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) != 0) {
        result = -1;
    } else {
        result = 0;
    }
    return result;
}


// FUN_00371710
u32 FUN_00371710(s32 column, s32 row, EvtEventWork* menu)
{
    u32 layer;
    f32 depth;

    layer = menu->menuArg;
    depth = FUN_0038a220(layer);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "MESSAGE MENU", layer);
    return 2;
}


static char sMessageStringFormat[8] = "     %s";
static char sMessageNumberFormat[8] = "     %d";

// FUN_00371790
void FUN_00371790(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, sMessageStringFormat, sources[source]);
        break;
    case 1:
        if (menu->messagePageField == 1) {
            style = 4;
        }
        switch (source) {
        case 0:
            y = row * 12;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, style, sMessageNumberFormat, number);
            if (FUN_0039f750(&menu->messageWindow, number) == 0) {
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 18) * 12, y, depth, style, "(NORMAL)");
            } else {
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 18) * 12, y, depth, style, "(BRANCH)");
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            if (FUN_00397580(menu, source - 1, &groupBase) == 1) {
                first = groupBase;
                if (first != 0xffff) {
                    y = row * 12;
                    depth = FUN_0038a220(menu->menuArg);
                    evtMenuDrawText(column * 12, y, depth, style, sMessageNumberFormat, number, first);
                    depth = FUN_0038a220(menu->menuArg);
                    evtMenuDrawText((column + 9) * 12, y, depth, style, "(OFF %d)", groupBase);
                } else {
                    y = row * 12;
                    depth = FUN_0038a220(menu->menuArg);
                    evtMenuDrawText(column * 12, y, depth, style, sMessageNumberFormat, number, first);
                    depth = FUN_0038a220(menu->menuArg);
                    evtMenuDrawText((column + 9) * 12, y, depth, style, "(OFF -1)");
                }
                if (groupBase != 0xffff) {
                    if (FUN_0039f750(&menu->messageWindow, number + groupBase) == 0) {
                        depth = FUN_0038a220(menu->menuArg);
                        evtMenuDrawText((column + 18) * 12, y, depth, style, "(NORMAL)");
                    } else {
                        depth = FUN_0038a220(menu->menuArg);
                        evtMenuDrawText((column + 18) * 12, y, depth, style, "(BRANCH)");
                    }
                }
            }
            break;
        }
        break;
    case 2:
        if (source != 6) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, row * 12, depth, style, sMessageStringFormat, groups[(value >> 12) & 0xf]);
        }
        break;
    case 3:
        if (menu->fields.i[1] == 0) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, row * 12, depth, style, "     NORMAL DISP");
        } else {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, row * 12, depth, style, "     TUTORIAL DISP");
        }
        break;
    case 5:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, " L,R = VALUE-+");
        break;
    case 6:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, " U,D = SELECT ");
        break;
    case 7:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, " RR  = ENTER");
        break;
    case 8:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, " RD  = CANCEL");
        break;
    }
}


/* opt_propagation off: default nd701/1124B -> nd691/1124B; retained. */
#pragma push
#pragma opt_propagation off
// FUN_00371DD0
s32 FUN_00371dd0(s32 column, s32 row, EvtEventWork *menu)
{
    s32 delta = 0;
    s32 group;
    s32 number;
    s32 source;
    u16 groupBase = 0;
    u32 validGroup;
    s32 value;

    FUN_0036f900(column, row, 30, 10, 0, 1, menu, FUN_00371710, FUN_00371790);
    if (menu->state != 0xd) {
        return 0;
    }
    source = menu->fields.i[0];
    value = menu->value16c;
    number = value & 0xfff;
    group = (value >> 12) & 0xf;
    switch (menu->messagePageField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            if (source == 0) {
                source = 6;
            } else {
                source--;
            }
            number = 0;
            group = 0;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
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
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                delta = -1;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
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
        case 2:
        case 3:
        case 4:
        case 5: {
            s32 upper;
            u16 first;

            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                delta = -1;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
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
    case 2:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            if (group == 0) {
                group = 10;
            } else {
                group--;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (group < 10) {
                group++;
            } else {
                group = 0;
            }
        }
        menu->value16c = number | (group << 12);
        break;
    case 3:
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) ||
            (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT)) {
            menu->fields.i[1] = menu->fields.i[1] == 0;
        }
        break;
    }
    menu->value16c = number | (group << 12);
    menu->fields.i[0] = source;
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->messagePageField == 0) {
            menu->messagePageField = 3;
        } else {
            menu->messagePageField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->messagePageField < 3) {
            menu->messagePageField++;
        } else {
            menu->messagePageField = 0;
        }
    }
    validGroup = FUN_00397580(menu, group - 1, &groupBase);
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) {
        if (validGroup == 0) {
            switch (source) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                return 0;
            }
        }
        if (evtMessageWindowIsOpen(&menu->messageWindow) == 1) {
            if ((u32)(source - 1) < 5) {
                return 1;
            }
            if (group == 0) {
                if (FUN_0039f750(&menu->messageWindow, number) == 0) {
                    return 1;
                }
            } else if (FUN_0039f750(&menu->messageWindow, number) == 1) {
                return 1;
            }
        }
    }
    return -((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) != 0);
}
#pragma pop


// FUN_00372260
u32 FUN_00372260(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "FLAG COMPARE MENU");
    return 2;
}


static char sConditionDisabled[8] = "Disable";
static char sConditionStringFormat[8] = "    %s";
static char sConditionUnavailable[8] = "    x";
static char sConditionValueFormat[8] = "    %d";

// FUN_003722D0
void FUN_003722d0(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, sConditionStringFormat, sources[menu->clipboardArea.source]);
        break;
    case 1: {
        s32 y;
        switch (menu->clipboardArea.source) {
        case 0:
            y = row * 12;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, style, sConditionUnavailable);
            break;
        default:
            y = row * 12;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, style, "    0x%x", menu->clipboardArea.key);
            break;
        }
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, 0, "  (FlagNo)");
        break;
    }
    case 2: {
        s32 y;
        switch (menu->clipboardArea.source) {
        case 0:
            y = row * 12;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, style, sConditionUnavailable);
            break;
        default:
            y = row * 12;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, style, sConditionValueFormat, menu->clipboardArea.expected);
            break;
        }
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, 0, "  (CMP VALUE)");
        break;
    }
    case 3: {
        s32 y;
        if (menu->clipboardArea.source == 2) {
            y = row * 12;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, style, sConditionStringFormat, banks[menu->clipboardArea.bank]);
        } else {
            y = row * 12;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, style, sConditionUnavailable);
        }
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, 0, "  (GFLAG TYPE)");
        break;
    }
    case 5:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, " L,R = VALUE-+");
        break;
    case 6:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, " U,D = SELECT ");
        break;
    case 7:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, " RR  = ENTER");
        break;
    case 8:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, " RD  = CANCEL");
        break;
    }
}


// FUN_00372790
s32 FUN_00372790(s32 column, s32 row, EvtEventWork* menu)
{
    s32 step = 0;
    s32 max = 0;
    u16 buttons;

    if (menu->clipboardArea.source < 0 || menu->clipboardArea.source >= 3) {
        menu->clipboardArea.source = 0;
    }
    if (menu->clipboardArea.key < 0) {
        menu->clipboardArea.key = 0;
    }
    FUN_0036f900(column, row, 27, 12, 0, 1, menu, FUN_00372260, FUN_003722d0);
    if (menu->state != 0xe) {
        return 0;
    }
    switch (menu->conditionPageField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            if (menu->clipboardArea.source > 0) {
                menu->clipboardArea.source--;
            } else {
                menu->clipboardArea.source = 2;
            }
            menu->clipboardArea.expected = 0;
            menu->clipboardArea.key = 0;
            menu->clipboardArea.bank = 0;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (menu->clipboardArea.source >= 2) {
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
        case 2:
            max = 4999;
            break;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            step = 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L2) {
            step = -100;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R2) {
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
    case 2:
        switch (menu->clipboardArea.source) {
        case 0:
            max = 10;
            break;
        case 1:
            max = 10;
            break;
        case 2:
            max = 1;
            break;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            step = 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L2) {
            step = -100;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R2) {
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
    case 3:
        if (menu->clipboardArea.source == 2) {
            s32 bank;
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                step = -1;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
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
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->conditionPageField <= 0) {
            menu->conditionPageField = 3;
        } else {
            menu->conditionPageField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->conditionPageField >= 3) {
            menu->conditionPageField = 0;
        } else {
            menu->conditionPageField++;
        }
    }
    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00372C40
s32 FUN_00372c40(EvtEventWork* menu)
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
    child = FUN_00361830(menu);
    style = menu->spritePageField == 0 ? 6 : 0;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0x78, depth, 0, "X:");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0x78, depth, style, "  %d", child->payload.h00372c40.x);
    style = menu->spritePageField == 1 ? 6 : 0;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0x84, depth, 0, "Y:");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0x84, depth, style, "  %d", child->payload.h00372c40.y);
    style = menu->spritePageField == 5 ? 6 : 0;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0xb4, depth, 0, "A:");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0xb4, depth, style, "  %d", child->payload.h00372c40.alpha);
    style = menu->spritePageField == 6 ? 6 : 0;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0xc0, depth, 0, "BLEND:");
    switch (child->payload.h00372c40.blendMode) {
    case 0:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(0x78, 0xc0, depth, style, "      SEMI");
        break;
    case 1:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(0x78, 0xc0, depth, style, "      ADD");
        break;
    case 2:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(0x78, 0xc0, depth, style, "      SUB");
        break;
    }
    style = menu->spritePageField == 7 ? 6 : 0;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0xcc, depth, 0, "ScaleW:");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0xcc, depth, style, "       %3.2f ", child->payload.h00372c40.scaleW);
    style = menu->spritePageField == 8 ? 6 : 0;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0xd8, depth, 0, "ScaleH:");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(0x78, 0xd8, depth, style, "       %3.2f ", child->payload.h00372c40.scaleH);
    delta = 0;
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->spritePageField >= 8) {
            menu->spritePageField = 0;
        } else {
            menu->spritePageField++;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->spritePageField <= 0) {
            menu->spritePageField = 8;
        } else {
            menu->spritePageField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
        delta = -1;
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
        delta = 1;
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L2) {
        delta = -10;
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R2) {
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
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) {
        menu->node->editFlag = 0;
        printf("edit end\n");
        return 0;
    }
    return 1;
}


// FUN_00373590
u32 FUN_00373590(u32 unusedColumn, u32 unusedRow, EvtEventWork* menu)
{
  s32 kind;
  s8 result;

  result = 1;
  kind = menu->node->kind;
  FUN_00361830(menu);
  switch (kind) {
  case 0xd:
  case 0xe:
  case 0xf:
  case 0x17:
  case 0x1b:
    break;

  case 0x10:
    if (menu->editWindow == 0) {
      return result;
    }
    break;

  case 0x11:
    if (menu->editWindow == 0) {
      return result;
    }
    break;

  case 0x18:
    result = FUN_00372c40(menu);
    break;

  case 0x19:
  case 6:
    break;

  default:
    if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x800) != 0) {
      result = 0;
    }
    break;
  }
  if (!result) {
    KwlnTask* window = (KwlnTask*)menu->editWindow;
    if (window != NULL) {
      dds3KillProcess(window, 1);
      menu->editWindow = 0;
    }
    return 1;
  }
  return 0;
}


/* Page update of the debug event menu's edit windows: copies the window's values into the menu fields (pages 0-18), and drives the
 * camera, position and resource previews of pages 4, 8, 9, 10 and 12. CIRCLE cancels (returns -1), CROSS commits.
 * measured: FUN_00373700 11 -> 0 nd with opt_dead_assignments off (retail keeps the cleared RwV3d of page 4, which nothing reads; the pragma
 * also puts the page-4 camera offset's constant load ahead of the loads). */
#pragma push
#pragma opt_dead_assignments off
// FUN_00373700
s32 FUN_00373700(u32 unusedColumn, u32 unusedRow, EvtEventWork* menu)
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
    case 0:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        menu->fields.i[2] = *func_001a41b0(menu->editWindow, 2);
        menu->fields.i[3] = *func_001a41b0(menu->editWindow, 3);
        menu->fields.i[4] = *func_001a41b0(menu->editWindow, 4);
        FUN_00395550(menu, menu->fields.i[0], menu->fields.i[1]);
        break;
    case 1:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        menu->fields.i[2] = *func_001a41b0(menu->editWindow, 2);
        FUN_00395550(menu, menu->fields.i[0], menu->fields.i[1]);
        break;
    case 2:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        menu->fields.i[2] = *func_001a41b0(menu->editWindow, 2);
        menu->fields.i[3] = *func_001a41b0(menu->editWindow, 3);
        break;
    case 3:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        break;
    case 11:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        break;
    case 4:
        menu->fields.f[0] = *func_001a42f0(menu->editWindow, 0);
        menu->fields.f[1] = *func_001a42f0(menu->editWindow, 1);
        menu->fields.f[2] = *func_001a42f0(menu->editWindow, 2);
        menu->fields.f[3] = *func_001a42f0(menu->editWindow, 3);
        menu->fields.f[4] = *func_001a42f0(menu->editWindow, 4);
        menu->fields.f[5] = *func_001a42f0(menu->editWindow, 5);
        menu->fields.f[6] = (f32)*func_001a41b0(menu->editWindow, 6);
        menu->fields.f[7] = (f32)*func_001a41b0(menu->editWindow, 7);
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
        FUN_0038b550(menu->lightBurst, &ambient, &directional, &angles);
        {
            RwV3d unused = {0.0f, 0.0f, 0.0f};

            camera = kwlnGetMainCamera();
            FUN_0038b600(&matrix, &angles);
            if (camera != NULL) {
                RwV3d shift;
                RwMatrix* ltm = RwFrameGetLTM(camera->object.object.parent);

                shift.x = ltm->pos.x + 40.0f * ltm->at.x;
                shift.y = ltm->pos.y + 40.0f * ltm->at.y;
                shift.z = ltm->pos.z + 40.0f * ltm->at.z;
                RwMatrixTranslate(&matrix, &shift, rwCOMBINEPOSTCONCAT);
            }
        }
        FUN_003957d0(10.0f, menu, &matrix);
        FUN_003625e0(menu);
        break;
    case 5:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 2);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 3);
        menu->fields.i[2] = *func_001a41b0(menu->editWindow, 4);
        menu->fields.i[3] = *func_001a41b0(menu->editWindow, 5);
        menu->fields.i[4] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[5] = *func_001a41b0(menu->editWindow, 1);
        break;
    case 6:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        menu->fields.i[2] = *func_001a41b0(menu->editWindow, 2);
        break;
    case 7:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        break;
    case 8: {
        RwV3d hit;
        RwV3d viewPosition;
        RwV3d viewAngles;

        kind = menu->node->kind;
        child = FUN_00361830(menu);
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_TRIANGLE) {
            moveStep *= 5.0f;
            turnStep *= 5.0f;
        }
        FUN_003625e0(menu);
        FUN_0038a7c0(&at, &right);
        FUN_00386110(&position, &aim);
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP) {
            position->x = position->x + at.x * moveStep;
            position->y = position->y + at.y * moveStep;
            position->z = position->z + at.z * moveStep;
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN) {
            position->x = position->x - at.x * moveStep;
            position->y = position->y - at.y * moveStep;
            position->z = position->z - at.z * moveStep;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT) {
            position->x = position->x - right.x * moveStep;
            position->y = position->y - right.y * moveStep;
            position->z = position->z - right.z * moveStep;
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT) {
            position->x = position->x + right.x * moveStep;
            position->y = position->y + right.y * moveStep;
            position->z = position->z + right.z * moveStep;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_L1) {
            position->y = position->y + moveStep / 2.0f;
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_L2) {
            position->y = position->y - moveStep / 2.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_R1) {
            aim->y = aim->y - turnStep;
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_R2) {
            aim->y = aim->y + turnStep;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_SELECT) {
            gEvtSavedPosition = *position;
            gEvtSavedTarget = *aim;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_START) {
            *position = gEvtSavedPosition;
            *aim = gEvtSavedTarget;
        }
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_L3) {
            printf("pad l3 nyuuryoku\n");
            if ((kind == 0x25 && child->payload.kindP3eff.mode == 0 && child->payload.kindP3eff.byte03P3eff == 1) ||
                kind == 1 || kind == 0x30) {
                FUN_00362f20(menu);
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_SQUARE) {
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
        MT_Scene_BuildResMatrix((u32*)&viewMatrix, &viewPosition, &viewAngles);
        FUN_003957d0(100.0f, menu, &viewMatrix);
        break;
    }
    case 12: {
        RwV3d cameraPosition;
        RwV3d cameraAngles;

        FUN_003625e0(menu);
        FUN_00386210(&position, &aim);
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT) {
            aim->y = aim->y - 2.0f;
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT) {
            aim->y = aim->y + 2.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP) {
            aim->x = aim->x + 2.0f;
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN) {
            aim->x = aim->x - 2.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_SELECT) {
            aim->x = 0.0f;
            aim->y = 0.0f;
        }
        cameraPosition = *position;
        cameraAngles = *aim;
        MT_Scene_WrapAngles(&cameraAngles.x);
        aim->x = cameraAngles.x;
        aim->y = cameraAngles.y;
        aim->z = cameraAngles.z;
        MT_Scene_BuildResMatrix((u32*)&cameraMatrix, &cameraPosition, &cameraAngles);
        FUN_003957d0(100.0f, menu, &cameraMatrix);
        break;
    }
    case 18:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        break;
    case 13:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        menu->fields.i[2] = *func_001a41b0(menu->editWindow, 2);
        menu->fields.i[3] = *func_001a41b0(menu->editWindow, 3);
        break;
    case 14:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        menu->fields.i[2] = *func_001a41b0(menu->editWindow, 2);
        break;
    case 15:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.i[1] = *func_001a41b0(menu->editWindow, 1);
        menu->fields.i[2] = *func_001a41b0(menu->editWindow, 2);
        break;
    case 16:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        menu->fields.f[1] = *func_001a42f0(menu->editWindow, 1);
        break;
    case 17:
        menu->fields.i[0] = *func_001a41b0(menu->editWindow, 0);
        break;
    case 9:
        snapshot = (ResrcType07*)MT_Scene_GetRes(0x1E59);
        if (snapshot != NULL) {
            snapshot->base.position.x = menu->fields.f[0];
            snapshot->base.position.y = menu->fields.f[1];
            snapshot->base.position.z = menu->fields.f[2];
            snapshot->base.rotation.x = menu->fields.f[3];
            snapshot->base.rotation.y = menu->fields.f[4];
            snapshot->value100 = menu->fields.f[5];
            FUN_003628f0(menu);
            menu->fields.f[0] = snapshot->base.position.x;
            menu->fields.f[1] = snapshot->base.position.y;
            menu->fields.f[2] = snapshot->base.position.z;
            menu->fields.f[3] = snapshot->base.rotation.x;
            menu->fields.f[4] = snapshot->base.rotation.y;
            menu->fields.f[5] = snapshot->value100;
        }
        break;
    case 10:
        table = NULL;
        FUN_003625e0(menu);
        FUN_00386390(&table, &count, &index, &value);
        res = MT_Scene_GetRes(table[*index]);
        if (res != NULL) {
            FUN_00396270(45.0f, menu, &res->position);
        }
        if (FUN_003863c0() == 1) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                if (*index == *count - 1) {
                    *index = 0;
                } else {
                    *index = *index + 1;
                }
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                if (*index == 0) {
                    *index = *count - 1;
                } else {
                    *index = *index - 1;
                }
            }
        }
        break;
    default:
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_START) {
            result = 0;
        }
        break;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) {
        if (menu->editWindow != 0) {
            kwlnTaskDestroyWithHierarchy((KwlnTask*)menu->editWindow);
            menu->editWindow = 0;
            switch (page) {
            case 4:
                FUN_0038b140(menu->lightBurst);
                break;
            case 9:
                FUN_0038a620(menu, 2);
                break;
            case 8:
                FUN_0038a0c0(menu, 1);
                break;
            }
            return -1;
        }
    } else if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) && menu->editWindow != 0) {
        switch (page) {
        case 8:
            FUN_0038a0c0(menu, 1);
            break;
        }
        kwlnTaskDestroyWithHierarchy((KwlnTask*)menu->editWindow);
        menu->editWindow = 0;
        return 1;
    }
    if (result == 0) {
        if (menu->editWindow != 0) {
            dds3KillProcess((KwlnTask*)menu->editWindow, 1);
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
    u8 unk_101[3];
    union /* tagged: base.resTypeId */ {   // 0x104
        Model* model;      // type 10
        void* effect;      // type 11 and the other effect resources
    } handle;
} EvtMenuResource;

// FUN_003747A0
void FUN_003747a0(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
  u8 text[72];
  RwRGBA* packed;
  f32 depth;

  selected = menu->unk_108 + menu->unk_110;
  if (index == selected) {
    style = 4;
  }
  else {
    style = 0;
  }

  if (index == 0) {
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "-------");
  }
  else {
    manager = MT_Scene_GetResManager();
    if (manager != 0) {
      if (menu->unk_108 + menu->unk_110 == 0) {
        if (menu->unk_660 == 10) {
          if (menu->colorHandle != 0) {
            mdlSetColor(menu->colorHandle,&menu->packedColor);
            menu->colorHandle = 0;
          }
        }
        else if ((menu->unk_660 == 0xb) && (menu->packedHandle != 0)) {
          mdlEffectSetPackedColor(menu->packedHandle,&menu->packedColor);
          menu->packedHandle = 0;
        }
      }
      count = 0;
      for (type = 0; (int)type < 0x16; type = type + 1) {
        if (menu->unk_660 == type) {
          for (res = (EvtMenuResource *)resrcMngGetListHead(manager,(u8)type); res != NULL;
               res = (EvtMenuResource *)res->base.next) {
            count = count + 1;
            if ((count == menu->unk_108 + menu->unk_110) && (res != NULL)) {
              if (menu->unk_660 == 10) {
                packColor = DAT_007cce48;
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
              else if (menu->unk_660 == 0xb) {
                effectColor = DAT_007cce4c;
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
                FUN_00396270(50.0f,menu,&res->base.position);
              }
            }
            if (count == index) {
              FUN_00523ac8(text,"RESID  %d",res->base.resTypeId & 0x3ff);
              depth = FUN_0038a220(menu->menuArg);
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


// FUN_00374AF0
s32 FUN_00374af0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 resourceCount;
    s32 result;
    s32 maxVisible;
    s32 itemCount;

    maxVisible = 13;
    resourceCount = MT_Scene_GetTotalResInList(menu->unk_660);
    FUN_0036f900(column, row, 12, 13, menu->unk_108, resourceCount + 1, menu, 0, FUN_003747a0);
    if (menu->state != 10) {
        return 0;
    }
    if (resourceCount + 1 < 13) {
        maxVisible = resourceCount + 1;
    }
    FUN_003625e0(menu);
    itemCount = resourceCount + 1;
    FUN_0036f680(&menu->unk_108, &menu->unk_110, itemCount, maxVisible, 0, 0x4000, 0x1000);
    FUN_0036f680(NULL, NULL, 1, 1, 0, 0x2000, 0x8000);
    if (gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) {
        result = 1;
    } else if (gPads[HPAD_PORT_1].btn[0].justPressed & 0x20) {
        result = -1;
    } else {
        result = 0;
    }
    if ((result == -1 || result == 1) && menu->unk_660 == 10 && menu->colorHandle != 0) {
        mdlSetColor(menu->colorHandle, &menu->packedColor);
        menu->colorHandle = 0;
    }
    return result;
}


// FUN_00374C90
u32 FUN_00374c90(s32 column, s32 row, EvtEventWork* menu)
{
  f32 depth;
  u8 text[32];

  FUN_00523ac8(text,"[E%3d_%03d.PM1+2+3]",gEvtMajorNo,gEvtMinorNo);
  depth = FUN_0038a220(menu->menuArg);
  evtMenuDrawText(column * 0xc,row * 0xc,depth,0,"%s",text);
  return 2;
}


/* measured: default nd 57 -> nd 0 with opt_lifetimes on. */
#pragma push
#pragma opt_lifetimes on
// FUN_00374D30
void FUN_00374d30(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0xe, " EVENT");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 8) * 0xc, y, depth, style, "%3d", (u32)gEvtMajorNo);
    break;
  case 1:
    y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0xe, "   CUT");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 8) * 0xc, y, depth, style, "%03d", (u32)gEvtMinorNo);
    break;
  case 2:
    break;
  case 3:
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " L,R = NO-+");
    break;
  case 4:
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " U,D = SELECT");
    break;
  case 5:
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " RR  = ENTER");
    break;
  case 6:
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " RD  = CANCEL");
    break;
  case 7:
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, style, " RL  = SET 600");
    break;
  }
}
#pragma pop
#pragma opt_lifetimes reset


// FUN_00375000
s32 FUN_00375000(s32 column, s32 row, EvtEventWork* menu)
{
    u16 repeat;
    u16 buttons;

    FUN_0036f900(column, row, 18, 11, 0, 8, menu, FUN_00374c90, FUN_00374d30);
    if (menu->state != 9) {
        return 0;
    }

    if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_UP)) {
        menu->word12c ^= 1;
    }
    if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_DOWN)) {
        menu->word12c ^= 1;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00375350
u32 FUN_00375350(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "VALUE CHANGE.");
    return 2;
}


// FUN_003753C0
void FUN_003753c0(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    f32 depth;
    u32 valueText;

    switch (index) {
    case 0:
        depth = FUN_0038a220(menu->menuArg);
        valueText = FUN_00530da0(menu->value);
        evtMenuDrawText(column * 12, row * 12, depth, 4, "     %.1f", valueText);
        break;
    case 1:
        break;
    case 2:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " L,R = VALUE-+0.1");
        break;
    case 3:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " U,D = VALUE-+1.0");
        break;
    case 4:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RR  = ENTER");
        break;
    case 5:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RD  = CANCEL");
        break;
    }
}


// b210 floor: the remaining nd19 is callback argument setup ordering at +0x1c..+0x34;
// the clamp/input body and its 332-byte object otherwise match retail instruction-for-instruction.
// FUN_00375590
u32 FUN_00375590(s32 column, s32 row, EvtEventWork* menu)
{
    u32 result;
    float step;
    FUN_0036f900(column,row,0x16,9,0,1,(int)menu,(code *)FUN_00375350,
        (code *)FUN_003753c0);
    if (menu->state != 8) {
        result = 0;
    }
    else {
        if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0) {
            result = 1;
        }
        else {
            if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x20) != 0) {
                result = 0xffffffff;
            }
            else {
                step = 0.0f;
                if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x8000) != 0) {
                    step = (-0.1f);
                }
                else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x2000) != 0) {
                    step = 0.1f;
                }
                if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x1000) != 0) {
                    step = -1.0;
                }
                else {
                    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x4000) != 0) {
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
u32 FUN_003756e0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "VALUE CHANGE.");
    return 2;
}


// FUN_00375750
void FUN_00375750(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    f32 depth;
    switch (index) {
    case 0:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 4, "     %d", menu->value16c);
        break;
    case 1:
        break;
    case 2:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " L,R = VALUE-+");
        break;
    case 3:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " U,D = VALUE-+10");
        break;
    case 4:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RR  = ENTER");
        break;
    case 5:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RD  = CANCEL");
        break;
    }
}


// FUN_00375900
u32 FUN_00375900(s32 column, s32 row, EvtEventWork* menu)
{
    s32 delta;
    u32 result;

    FUN_0036f900(column, row, 0x16, 9, 0, 1, menu, (code *)FUN_003756e0, (code *)FUN_00375750);
    if (menu->state != 7) {
        result = 0;
    }
    else {
        if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0) {
            result = 1;
        }
        else {
            if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x20) != 0) {
                result = 0xffffffff;
            }
            else {
                delta = 0;
                if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x8000) != 0) {
                    delta = -1;
                }
                else {
                    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x2000) != 0) {
                        delta = 1;
                    }
                }
                if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x1000) != 0) {
                    delta = -10;
                }
                else {
                    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x4000) != 0) {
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
u32 FUN_00375a40(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "FRAME CHANGE.");
    return 2;
}


// FUN_00375AB0
void FUN_00375ab0(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    f32 depth;
    switch (index) {
    case 0:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, "     %d", menu->value16c);
        break;
    case 1:
        break;
    case 2:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " L,R = FRMAE-+");
        break;
    case 3:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " U,D = FRAME-+10");
        break;
    case 4:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, "L1,R1= FRAME-+100");
        break;
    case 5:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RR  = ENTER");
        break;
    case 6:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RD  = CANCEL");
        break;
    case 7:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " RL  = NOW FRAME");
        break;
    case 8:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, " ST  = CAMERA FOCUS");
        break;
    case 9:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, "         /UNLOCK");
        break;
    }
}


// FUN_00375D70
u32 FUN_00375d70(s32 column, s32 row, EvtEventWork* menu)
{
    s32 step;

    FUN_0036f900(column, row, 0x16, 0xb, 0, 1, menu, FUN_00375a40, FUN_00375ab0);
    if (menu->state != 6) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) {
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) {
        return -1;
    }
    step = 0;
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
        step = -1;
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
        step = 1;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        step = -10;
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        step = 10;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
        step = -100;
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
        step = 100;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_SQUARE) {
        step = menu->frame - menu->value16c;
    }
    menu->value16c += step;
    if (menu->value16c < menu->lowerBound) {
        menu->value16c = menu->lowerBound;
    }
    if (menu->value16c >= menu->upperBound) {
        menu->value16c = menu->upperBound;
    }
    if ((gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_START) && menu->frame != menu->value16c) {
        menu->frame = menu->value16c;
        FUN_00362240(menu);
    }
    return 0;
}

/* measured: FUN_00375f30 nd 11 -> 0 with opt_propagation off; the loop
 * index clears after the node kind is loaded, as in retail. */
#pragma push
#pragma opt_propagation off
// FUN_00375F30
u32 FUN_00375f30(s32 column, s32 row, EvtEventWork* menu)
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
            menu->textCursor = DAT_007cce78;
            menu->textAdvance = 0;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, 0xe, "%s", menu->textCursor);
            column += menu->textAdvance;
        } else {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 12, y, depth, 0xe, "%s", PTR_s_START_0069e100[code]);
            column += sLabelPartWidth[*part];
        }
        index++;
    }
    return 1;
}
#pragma pop
#pragma opt_propagation reset


// FUN_003760A0
void FUN_003760a0(s32 column, s32 row, s32 style, EvtChildNode* entry, EvtEventWork* menu)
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
    case 0:
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%4d", entry->start + menu->node->half20);
      break;
    case 9:
      switch (kind) {
      case 3:
        value = entry->payload.kindD3p.half02;
        break;
      case 26:
        value = entry->payload.kindEpl.half02;
        break;
      case 18:
        value = entry->payload.kindBed.half00Bed;
        break;
      case 20:
      case 21:
        value = entry->payload.kindMg1.half02Mg1;
        break;
      case 33:
        value = entry->payload.kindCtlCam.half00;
        break;
      }
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%4d", value);
      break;
    case 15:
      switch (kind) {
      case 3:
      case 0x14:
      case 0x15:
      case 0x1a:
        value = entry->unk_02;
        break;
      }
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%4d", value);
      break;
    case 1:
      switch (kind) {
      case 10:
        if (menu->node->byte22 != 3) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " ---");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%4d", entry->unk_02);
        }
        break;
      default:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%4d", entry->unk_02);
        break;
      }
      break;
    case 13:
      if (kind == 0x24 && entry->payload.kindTmx.byte00Tmx != 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " x ");
      } else if (kind == 0x24 && entry->payload.kindTmx.byte00Tmx == 0) {
        s32 sub = entry->payload.kindKoma.byte10;
        if (sub == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "D..");
        } else if (sub == 1) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "R..");
        }
      } else {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "...");
      }
      break;
    case 14:
      /* kind by layout: no kind row selects part 14; SLIGHT's floats match */
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%.1f %.2f", entry->payload.kindSlight.float00, entry->payload.kindSlight.float04);
      break;
    case 2:
      switch (kind) {
      case 7:
        value = entry->payload.kindQuake.half00;
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%4d", value);
        break;
      }
      break;
    case 3:
      switch (kind) {
      case 8:
        value = entry->payload.kindBlur.half00;
        break;
      case 12:
        value = entry->payload.kindFf.half02;
        break;
      case 31:
        value = entry->payload.kindRendertex.half02;
        break;
      }
      if (kind == 0x1f && entry->payload.kindFade.half00 == 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "  x");
      } else {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%4d", value);
      }
      break;
    case 4:
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%4d", entry->payload.kindStage.half02);
      break;
    case 5:
      switch (kind) {
      case 8:
        value = entry->payload.kindBlur.half04;
        break;
      case 10:
        value = entry->unk_04;
        break;
      case 11:
      case 13:
      case 14:
      case 16:
      case 17:
      case 15:
      case 23:
      case 27:
        value = entry->payload.kindSfog.half00;
        break;
      case 24:
        value = entry->payload.kindTmx.byte00Tmx;
        break;
      case 25:
        value = entry->payload.kindRain.half04;
        break;
      }
      if (value != 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON ");
      } else {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
      }
      break;
    case 12:
      switch (kind) {
      case 12:
        switch (entry->payload.kindFf.half00) {
        case 0:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "NORMAL");
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ADD");
          break;
        case 2:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "SUB");
          break;
        }
        break;
      case 6:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", sFadeRowNames[entry->payload.kindFade.half00]);
        break;
      case 19:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", sAdxBgmRowNames[entry->payload.kindAdxBgm.half00]);
        break;
      case 1:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", sUnitRowNames[entry->payload.kindUnit.mode]);
        break;
      case 48:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", sUnitRowNames[entry->payload.kindPackUnit.mode]);
        break;
      case 33:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a1d8[entry->payload.kindCtlCam.byte02]);
        break;
      case 49:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", gEvtFieldeffModeNames[entry->payload.kindFieldeff.mode]);
        break;
      case 35:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a160[entry->payload.kindBUp.mode]);
        break;
      case 36:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a1c8[entry->payload.kindKoma.byte00]);
        break;
      case 37:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a150[entry->payload.kindP3eff.mode]);
        break;
      case 39: {
        s32 sub = entry->payload.kindKeyfree.byte00;
        if (sub < 2) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a178[sub]);
        }
        break;
      }
      case 41:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", gEvtCEventModeNames[entry->payload.kindCEvent.mode]);
        break;
      case 43:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a130[entry->payload.kindCondOn.byte00]);
        break;
      case 47:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", gEvtFieldobjModeNames[entry->payload.kindFieldobj.mode]);
        break;
      case 28:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a1c0[entry->payload.kindPadact.mode]);
        break;
      case 10:
        if (entry->payload.kindSlight.half0c == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " -- ");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "1STOP");
        }
        break;
      case 5:
        switch (entry->payload.kindAdxSe.byte02) {
        case 0:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "PLAY SECH0");
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "STOP SECH0");
          break;
        case 2:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "PLAY SECH1");
          break;
        case 3:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "STOP SECH1");
          break;
        }
        break;
      case 30:
        if (entry->payload.kindTimei.half02 == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "DOWN");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "UP");
        }
        break;
      case 31:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a1b0[entry->payload.kindRendertex.half00]);
        break;
      case 32:
        if (entry->payload.kindBista.half00 == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " IN ");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " OUT ");
        }
        break;
      case 24:
        if (entry->payload.kindTmx.byte14 == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " HIGH ");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "LOW ");
        }
        break;
      case 3:
      case 26:
      case 20:
      case 21:
        if (entry->payload.kindD3p.byte08D3p == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " OUT");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " IN");
        }
        break;
      case 29:
        if (entry->payload.kindMovie.byte04 == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "NORMAL");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "END STOP");
        }
        break;
      case 34:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a188[entry->payload.kindWait.byte00]);
        break;
      case 4:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a180[entry->payload.kindMessage.byte04]);
        break;
      }
      break;
    case 11:
      switch (kind) {
      case 9:
        value = entry->payload.kindLight.half02;
        break;
      case 22:
        value = entry->payload.kindFbokasi.half00;
        break;
      case 25:
        value = entry->payload.kindRain.half00;
        break;
      }
      if (value != 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON");
      } else {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
      }
      break;
    case 16:
      switch (kind) {
      case 20:
      case 21:
        value = entry->payload.kindMg1.byte01Mg1;
        break;
      case 3:
      case 26:
        value = entry->payload.kindD3p.byte04D3p;
        break;
      }
      if (value != 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON");
      } else {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
      }
      break;
    case 6:
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%.1f", 57.29578f * entry->payload.kindCamera.float00Camera);
      break;
    case 8:
      switch (kind) {
      case 5:
        value = entry->payload.kindAdxSe.half00;
        break;
      case 19:
        value = entry->payload.kindAdxBgm.half02;
        break;
      case 3:
        value = entry->payload.kindD3p.byte05D3p;
        break;
      case 26:
        value = entry->payload.kindEpl.byte05;
        break;
      case 12:
        value = entry->payload.kindFf.word04;
        break;
      case 18:
        value = entry->payload.kindBed.byte04;
        break;
      case 4:
        value = entry->payload.kindMessage.half00;
        break;
      case 28:
        break;
      case 29:
        value = entry->payload.kindMovie.half00;
        break;
      case 30:
        value = entry->payload.kindTimei.half00;
        break;
      case 6:
        value = entry->payload.kindFade.half02;
        break;
      case 2:
        value = entry->payload.kindCamera.half06;
        break;
      case 38:
        value = entry->payload.kindJump.half00;
        break;
      }
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%d", value);
      break;
    case 21:
      value = 0;
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%d", 0);
      break;
    case 10:
      switch (kind) {
      case 3:
        value = entry->payload.kindD3p.half06;
        break;
      case 26:
        value = entry->payload.kindEpl.half06;
        break;
      case 9:
        value = entry->payload.kindLight.half00;
        break;
      case 18:
        value = entry->payload.kindBed.half02;
        break;
      }
      if (value < 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "-----------");
      } else {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%-.11s", menu->shortNames[value]);
      }
      break;
    case 17:
      {
        s32 sub = entry->payload.kindMessage.byte05;
        value = entry->payload.kindMessage.half00;
        switch (sub) {
        case 0:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "D-%d", value & 0xfff);
          break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "R%d+%d", sub - 1, value & 0xfff);
          break;
        case 6:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "J ");
          break;
        }
        switch (sub) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5: {
          s32 link = (value >> 12) & 0xf;
          if (link == 0) {
            evtMenuDrawText((column + 6) * 12, y, FUN_0038a220(menu->menuArg), current, "N");
          } else {
            evtMenuDrawText((column + 6) * 12, y, FUN_0038a220(menu->menuArg), current, "B%d", link - 1);
          }
          break;
        }
        }
      }
      break;
    case 18:
      if (entry->area.source == 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " - ");
      } else {
        switch (entry->area.source) {
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "L(%d)=%d", entry->area.key, entry->area.expected);
          break;
        case 2:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "G (%d)=%d", entry->area.key, entry->area.expected);
          if (entry->area.bank == 0) {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " E");
          } else if (entry->area.bank == 1) {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " C");
          } else if (entry->area.bank == 2) {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " S");
          }
          break;
        }
      }
      break;
    case 19:
      switch (entry->payload.kindUnit.mode) {
      case 0:
        if (entry->payload.kindUnit.byte04Unit == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
        }
        break;
      case 9:
        if (entry->payload.kindUnit.byte04Unit == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
        }
        break;
      case 2:
        if (entry->payload.kindUnit.byte12Unit == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "D(%d-%d)%s %d %d", entry->payload.kindUnit.byte04Unit, entry->payload.kindUnit.byte05Unit, a1b8[entry->payload.kindUnit.byte06Unit], entry->payload.kindUnit.byte07Unit, entry->payload.kindUnit.half10Unit);
        } else if (entry->payload.kindUnit.byte12Unit == 1) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "R(%d)%s %d %d", entry->payload.kindUnit.byte05Unit, a1b8[entry->payload.kindUnit.byte06Unit], entry->payload.kindUnit.byte07Unit, entry->payload.kindUnit.half10Unit);
        }
        break;
      case 1:
        switch (entry->payload.kindUnit.byte04Unit) {
        case 0:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "P ");
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "B ");
          break;
        case 2:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "D ");
          break;
        }
        if (entry->payload.kindUnit.byte04Unit != 2) {
          switch (entry->payload.kindUnit.byte05Unit) {
          case 0:
            evtMenuDrawText((column + 2) * 12, y, FUN_0038a220(menu->menuArg), current, "S%d", entry->payload.kindUnit.half06Unit + 1);
            if (entry->payload.kindUnit.byte14Unit == 1) {
              evtMenuDrawText((column + 6) * 12, y, FUN_0038a220(menu->menuArg), current, "L", entry->payload.kindUnit.half06Unit + 1);
            }
            if (entry->payload.kindUnit.byte15Unit == 1) {
              evtMenuDrawText((column + 8) * 12, y, FUN_0038a220(menu->menuArg), current, "M", entry->payload.kindUnit.half06Unit + 1);
            }
            break;
          case 1:
            evtMenuDrawText((column + 2) * 12, y, FUN_0038a220(menu->menuArg), current, "L%d ", entry->payload.kindUnit.half06Unit);
            break;
          }
        }
        break;
      case 3:
        value = entry->payload.kindUnit.half06Unit;
        if (value == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "-----------");
        } else {
          s32 sub = entry->payload.kindUnit.byte04Unit;
          if (sub < 4) {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a1a0[sub]);
          }
          sub = entry->payload.kindUnit.byte05Unit;
          if (sub < 3) {
            evtMenuDrawText((column + 2) * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a190[sub]);
          }
          evtMenuDrawText((column + 4) * 12, y, FUN_0038a220(menu->menuArg), current, "0x%4x", value);
        }
        break;
      case 4:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "Y %.0f", entry->payload.kindUnit.float04Unit);
        evtMenuDrawText((column + 7) * 12, y, FUN_0038a220(menu->menuArg), current, " %d", entry->payload.kindUnit.half14Unit);
        break;
      case 5:
        switch (entry->payload.kindUnit.byte05Unit) {
        case 0:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "D-%d", entry->payload.kindUnit.byte04Unit);
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "R-%d", entry->payload.kindUnit.byte04Unit);
          break;
        }
        break;
      case 6:
        switch (entry->payload.kindUnit.byte04Unit) {
        case 0:
          if (entry->payload.kindUnit.byte05Unit == 0) {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "KUBIMOVE N");
          } else {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "KUBIMOVE F");
          }
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "KUBI RESET");
          break;
        }
        break;
      case 7:
        if (entry->payload.kindUnit.byte04Unit == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "A B=%d", entry->payload.kindUnit.byte05Unit);
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "D B=%d", entry->payload.kindUnit.byte05Unit);
        }
        break;
      case 8:
        if (entry->payload.kindUnit.byte09Unit != 0) {
          label = "T";
        } else {
          label = "F";
        }
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "L%d A%d %s", entry->payload.kindUnit.half04Unit, entry->payload.kindUnit.ubyte08Unit, label);
        break;
      case 10:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "L=%d S=%.2f", entry->payload.kindUnit.half04Unit, entry->payload.kindUnit.float08Unit);
        break;
      default:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " x");
        break;
      }
      break;
    case 20:
      value = 0;
      switch (kind) {
      case 0xe:
      case 0xf:
      case 0x17:
      case 0x11:
        value = entry->payload.kindMblur.half08;
        break;
      default:
        K_Assert("mt_evtMenu.c", 0x1363);
        break;
      }
      if (value == 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "CUR");
      } else if (value == 1) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "DEF");
      } else {
        value -= 2;
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%s", menu->shortNames[value]);
      }
      break;
    case 23:
      if (entry->payload.kindBUp.mode == 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "B=%d F=%d H=%d", entry->payload.kindBUp.half08BUp, entry->payload.kindBUp.half0aBUp, entry->payload.kindBUp.half0c);
      } else if (entry->payload.kindBUp.mode == 1) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " x ");
      } else if (entry->payload.kindBUp.mode == 2) {
        if (entry->payload.kindBUp.byte04BUp == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON");
        }
      } else if (entry->payload.kindBUp.mode == 3) {
        if (entry->payload.kindBUp.byte04BUp == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON");
        }
      }
      break;
    case 26:
      switch (kind) {
      case 0x25: {
        s32 sub = entry->payload.kindP3eff.mode;
        switch (sub) {
        case 0:
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " --- ");
          break;
        default:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " x ");
          break;
        }
        break;
      }
      }
      break;
    case 27: {
      s32 sub = entry->payload.kindCtlCam.byte02;
      if (sub == 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "---");
      } else if (sub == 1) {
        s16 packed = entry->payload.kindCtlCam.half04CtlCam;
        if ((((s32)(packed & 0xffc00)) >> 10) == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " - ");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "(%d)", packed & 0x3ff);
        }
      }
      break;
    }
    case 25:
      switch (entry->payload.kindP3eff.mode) {
      case 0:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "B%d EFF=%d", entry->payload.kindP3eff.byte01P3eff, entry->payload.kindP3eff.byte02P3eff);
        break;
      case 1:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "B%d L%d", entry->payload.kindP3eff.byte01P3eff, entry->payload.kindP3eff.half02P3eff);
        break;
      case 2:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "B%d", entry->payload.kindP3eff.byte01P3eff);
        break;
      case 3:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "B%d L%d A%d", entry->payload.kindP3eff.byte01P3eff, entry->payload.kindP3eff.half04P3eff, entry->payload.kindP3eff.ubyte02P3eff);
        break;
      }
      break;
    case 24:
      evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "....");
      break;
    case 28:
      switch (kind) {
      case 40:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "(%d,%d,%d,%d) J(%d,%d,%d,%d) ", entry->payload.kindRanJump.byte00, entry->payload.kindRanJump.byte01, entry->payload.kindRanJump.byte02RanJump, entry->payload.kindRanJump.byte03RanJump, entry->payload.kindRanJump.half08, entry->payload.kindRanJump.half0a, entry->payload.kindRanJump.half0c, entry->payload.kindRanJump.half0e);
        break;
      case 45:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "J(%d,%d,%d %d) ", entry->payload.kindCntJump.half08, entry->payload.kindCntJump.half0a, entry->payload.kindCntJump.half0c, entry->payload.kindCntJump.half0e);
        break;
      case 33:
        if (entry->payload.kindCtlCam.byte02 == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%d", entry->payload.kindCtlCam.byte20CtlCam);
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "  x     ");
        }
        break;
      case 28:
        switch (entry->payload.kindPadact.mode) {
        case 0:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "L%d P%d ON%d OFF%d ", entry->payload.kindPadact.half04Padact, entry->payload.kindPadact.half06Padact, entry->payload.kindPadact.half08Padact, entry->payload.kindPadact.half0aPadact);
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "    x     ");
          break;
        }
        break;
      case 5:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "...");
        break;
      case 39:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "STARTPOS %d", entry->payload.kindKeyfree.half04);
        break;
      case 50:
        switch (entry->payload.kindSpuSe.byte00) {
        case 0:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "B");
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "C");
          break;
        }
        evtMenuDrawText((column + 2) * 12, y, FUN_0038a220(menu->menuArg), current, "ch%d %d %d", entry->payload.kindSpuSe.byte01, entry->payload.kindSpuSe.byte02, entry->payload.kindSpuSe.byte03);
        break;
      case 49:
        if (entry->payload.kindFieldeff.byte04 == 0) {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON");
        } else {
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
        }
        break;
      case 47:
        switch (entry->payload.kindFieldobj.mode) {
        case 0:
          if (entry->payload.kindFieldobj.byte04Fieldobj == 0) {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "ON");
          } else {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "OFF");
          }
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "M=%d", entry->payload.kindFieldobj.byte04Fieldobj);
          if (entry->payload.kindFieldobj.byte05Fieldobj == 0) {
            evtMenuDrawText((column + 5) * 12, y, FUN_0038a220(menu->menuArg), current, "R");
          } else {
            evtMenuDrawText((column + 5) * 12, y, FUN_0038a220(menu->menuArg), current, "E");
          }
          break;
        }
        break;
      case 46:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "J(%d,%d)", entry->payload.kindHolyJump.half00, entry->payload.kindHolyJump.half02);
        break;
      case 41:
        switch (entry->payload.kindCEvent.mode) {
        case 0:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "...");
          break;
        case 1:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " x ");
          break;
        case 3:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "...");
          break;
        case 4:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "...");
          break;
        case 5:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "...");
          break;
        case 2:
          if (entry->payload.kindCEvent.byte04CEvent == 0) {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "U");
          } else {
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "D");
          }
          {
            const char* a110[8] = {"GAK", "MIR", "YUU", "TIK", "MA  ", "TAI ", "SOK", "UN  "};
            evtMenuDrawText((column + 2) * 12, y, FUN_0038a220(menu->menuArg), current, "%s", a110[entry->payload.kindCEvent.byte05CEvent]);
          }
          evtMenuDrawText((column + 6) * 12, y, FUN_0038a220(menu->menuArg), current, "%d %d %d %d", entry->payload.kindCEvent.byte08CEvent, entry->payload.kindCEvent.byte09CEvent, entry->payload.kindCEvent.byte0aCEvent, entry->payload.kindCEvent.byte0bCEvent);
          break;
        case 6:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "NOEXEC=%d", entry->payload.kindCEvent.half04CEvent);
          break;
        case 7:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "...", entry->payload.kindCEvent.half04CEvent, entry->payload.kindCEvent.half06CEvent, entry->payload.kindCEvent.half08CEvent, entry->payload.kindCEvent.half0aCEvent);
          break;
        case 8:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " x ");
          break;
        case 9:
          switch (entry->payload.kindCEvent.byte04CEvent) {
          case 0:
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "KAI ID%d C%d", entry->payload.kindCEvent.half06CEvent & 0x3ff, entry->payload.kindCEvent.byte08CEvent);
            break;
          case 1:
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "LVU ID%d", entry->payload.kindCEvent.half06CEvent & 0x3ff);
            break;
          case 2:
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "REV ID%d", entry->payload.kindCEvent.half06CEvent & 0x3ff);
            break;
          case 3:
            evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "HAM ID%d", entry->payload.kindCEvent.half06CEvent & 0x3ff);
            break;
          }
          break;
        case 10:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " x ");
          break;
        case 12:
        case 11:
          evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, " x ");
          break;
        }
        break;
      case 42:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "(%d,%d,%d,%d,%d,%d) ", entry->payload.kindCondJump.half00, entry->payload.kindCondJump.half02, entry->payload.kindCondJump.half04, entry->payload.kindCondJump.half06, entry->payload.kindCondJump.half08, entry->payload.kindCondJump.half0a);
        break;
      case 44:
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "(%d,%d) ", entry->payload.kindComulvjump.half00, entry->payload.kindComulvjump.half02);
        break;
      }
      break;
    case 29: {
      s32 group = 0;
      s32 id = 0;
      u16 word = 0;
      switch (kind) {
      case 47:
        word = entry->payload.kindFieldobj.half02;
        group = ((s32)(word & 0xffc00)) >> 10;
        id = word & 0x3ff;
        break;
      case 49:
        word = entry->payload.kindFieldeff.half02;
        group = ((s32)(word & 0xffc00)) >> 10;
        id = word & 0x3ff;
        break;
      }
      if (word == 0) {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "------ ");
      } else {
        evtMenuDrawText(column * 12, y, FUN_0038a220(menu->menuArg), current, "%x ID=%d ", group, id);
      }
      break;
    }
    case 7:
    case 22:
      break;
    default:
      K_Assert("mt_evtMenu.c", 0x14fe);
      break;
    }
    column += sLabelPartWidth[*part];
    i++;
  }
}


// FUN_003797B0
void FUN_003797b0(s32 column, s32 row, s32 index, EvtEventWork* menu)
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
    if (index == menu->cursor + menu->scroll) {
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
      FUN_003760a0(column,row,style,entry,menu);
    }
    else {
      if (style == 0) {
        style = 8;
      }
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText(column * 0xc, row * 0xc, depth, style, "----- NEW FRAME -----");
    }
  }
}


/* measured: FUN_003798f0 nd 34 -> 0 with opt_lifetimes on; the label
 * count stays in the return register across the first navigation call. */
#pragma push
#pragma opt_lifetimes on
// FUN_003798F0
s32 FUN_003798f0(s32 column, s32 row, EvtEventWork* menu)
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

        FUN_0036f900(column, row, 40, 18, menu->cursor, node->childCount + 1, menu,
                    FUN_00375f30, FUN_003797b0);
        if (menu->state != 5) {
            return 0;
        }

        totalRows = node->childCount + 1;
        if (totalRows < visibleRows) {
            visibleRows = totalRows;
        }
        labelCount = gEvtMenuLabelRows[node->kind].count;
        if (gEvtMenuPickRows[node->kind].count != 0) {
            buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
            if (buttons & HPAD_BTN_UP) {
                if (menu->cursor + menu->scroll == 0) {
                    return -4;
                }
            } else if (buttons & HPAD_BTN_DOWN) {
                index = 0;
                for (child = node->childHead; child != NULL; child = child->next) {
                    index++;
                }
                if (index == menu->cursor + menu->scroll) {
                    return -4;
                }
            }
        }

        FUN_0036f680(&menu->cursor, &menu->scroll, totalRows, visibleRows, 0, HPAD_BTN_DOWN, HPAD_BTN_UP);
        FUN_0036f680(NULL, &menu->childCursor158, labelCount, labelCount, 0, HPAD_BTN_RIGHT, HPAD_BTN_LEFT);

        buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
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
                FUN_00389b50(node);
            }
            if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_START)) {
                printf("all paste\n");
                FUN_00389d80(menu, node);
            }
        } else {
            if (buttons & HPAD_BTN_SQUARE) {
                action = -2;
            }
            if (buttons & HPAD_BTN_SELECT) {
                child = FUN_00361830(menu);
                if (child != NULL) {
                    FUN_0038a140(node->kind, child);
                    printf("copy\n");
                }
            } else if (buttons & HPAD_BTN_START) {
                child = FUN_00361830(menu);
                if (child != NULL) {
                    FUN_0038a180(node->kind, child);
                    printf("paste\n");
                }
            }
        }
        return action;
    }
}
#pragma pop
#pragma opt_lifetimes reset


// FUN_00379C30
void FUN_00379c30(s32 column, s32 row, s32 index, EvtEventWork* work)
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
        if (index == work->nodeListTop + work->nodePageTop) {
            s32 nameRow;
            s32 nameIndex;
            if (work->state == 4) {
                style = 4;
                work->childCursor158 = 0;
                work->scroll = 0;
                work->cursor = 0;
                work->node = node;
            }
            else {
                style = 5;
            }
            nameRow = work->nodeNameRow + 2;
            nameIndex = node->word08;
            if (nameIndex >= 0) {
                depth = FUN_0038a220(work->menuArg);
                evtMenuDrawText((column + 14) * 12, nameRow * 12, depth, 0, work->shortNames[nameIndex]);
            }
        }
        else {
            style = 0;
        }
        packedId = node->flags;
        if (RESRC_GET_TYPE(packedId) == 3 &&
            (resId = RESRC_GET_ID(packedId)) >= 900 && resId < 903) {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(column * 12, row * 12, depth, style, "DEFNPC%d", resId - 900);
        }
        else {
            s32 y = row * 12;
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText(column * 12, y, depth, style, labels.text[node->kind]);
            packedId = node->flags;
            kind = RESRC_GET_TYPE(packedId);
            if (kind == 1) {
                depth = FUN_0038a220(work->menuArg);
                evtMenuDrawText((column + 4) * 12, y, depth, style, "(PC%d)", RESRC_GET_ID(packedId));
            }
            else if (kind == 3 && node->kind != 0x30) {
                depth = FUN_0038a220(work->menuArg);
                evtMenuDrawText((column + 4) * 12, y, depth, style, "(%d)", RESRC_GET_ID(packedId));
            }
        }
    }
}


// FUN_00379F30
s32 FUN_00379f30(s32 column, s32 row, EvtEventWork* menu)
{
    EvtNode* node;
    Resrc* resource;
    s32 visibleRows = 15;
    s32 nodeCount;
    s32 result;
    u16 buttons;

    FUN_0036f900(column, row, 9, visibleRows, menu->nodeListTop,
                menu->nodeCount, menu, NULL, FUN_00379c30);
    node = menu->node;
    if (node != NULL) {
        s32 kind = node->kind;
        if (kind == 1) {
            resource = MT_Scene_GetRes(node->flags);
            if (resource != NULL) {
                FUN_00396270(50.0f, menu, &resource->position);
            }
        } else if (kind == 10 && node->byte22 == 3) {
            resource = MT_Scene_GetRes(node->targetResourceId);
            if (resource != NULL) {
                FUN_00396270(50.0f, menu, &resource->position);
            }
        } else if (kind == 0x30) {
            resource = MT_Scene_GetRes(node->flags);
            if (resource != NULL) {
                FUN_00396270(50.0f, menu, &resource->position);
            }
        }
        menu->previousNode = node;
    }
    if (menu->state != 4) {
        return 0;
    }
    nodeCount = menu->nodeCount;
    if (nodeCount == 0) {
        return 0;
    }
    if (nodeCount < visibleRows) {
        visibleRows = nodeCount;
    }
    FUN_0036f680(&menu->nodeListTop, &menu->nodePageTop, nodeCount, visibleRows, 0,
                HPAD_BTN_DOWN, HPAD_BTN_UP);
    FUN_0036f680(NULL, NULL, 1, 1, 0, HPAD_BTN_RIGHT, HPAD_BTN_LEFT);
    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        result = 1;
    } else if (buttons & HPAD_BTN_CIRCLE) {
        result = -1;
    } else {
        result = 0;
    }
    FUN_003625e0(menu);
    return result;
}


// FUN_0037A150
u32 FUN_0037a150(s32 column, s32 row, EvtEventWork* menu)
{
  f32 depth;
  u8 line[16];

  FUN_00523ac8(line,"[%s.%s]",menu->labelA,menu->labelB);
  depth = FUN_0038a220(menu->menuArg);
  evtMenuDrawText(column * 0xc, row * 0xc, depth, 0, (const char *)line);
  return 2;
}


// FUN_0037A1E0
void FUN_0037a1e0(s32 column, s32 row, u32 item, EvtEventWork* menu)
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
        depth = FUN_0038a220(menu->menuArg);
        /* This debug routine passes a character value, not the address of a string. */
        evtMenuDrawText(column * 0xc, y, depth, 0, (const char*)heading->text[index]);
        index++;
        column += 0xc0;
    }
}


/* measured: FUN_0037a2b0 nd 2 -> 0 with opt_loop_invariants on; the
 * name scan now adds the typed label base before the character index. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0037A2B0
s32 FUN_0037a2b0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 action;
    s32 keyRow;
    s32 keyColumn;
    s32 key;
    u16 buttons;

    FUN_0036f900(column, row, 14, 6, 0, 4, menu, FUN_0037a150, FUN_0037a1e0);
    if (menu->state != 3) {
        return 0;
    }

    FUN_0036f680(NULL, &menu->keyboardRow, 4, 4, 0, HPAD_BTN_DOWN, HPAD_BTN_UP);
    FUN_0036f680(NULL, &menu->keyboardColumn, 11, 11, 0, HPAD_BTN_RIGHT, HPAD_BTN_LEFT);

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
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
u32 FUN_0037a4d0(s32 column, s32 row, EvtEventWork* menu)
{
    const char* title;
    u32 result;
    f32 depth;

    title = menu->title;
    if (title == NULL) {
        result = 0;
    }
    else {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, 0, title);
        result = 2;
    }
    return result;
}


// FUN_0037A560
void FUN_0037a560(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    u32 style;
    f32 depth;

    if (index < menu->itemCount) {
        if (menu->cursor118 == index) {
            if (menu->state == 2) {
                style = 4;
            }
            else {
                style = 5;
            }
        }
        else {
            style = 0;
        }
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, (int)style, menu->itemNames[index]);
    }
}


// FUN_0037A640
u32 FUN_0037a640(int x,int y,EvtEventWork *menu)
{
  int rowCount;
  u16 buttons;
  if (menu->title == NULL) {
    rowCount = 10;
  }
  else {
    rowCount = FUN_00524388(menu->title);
    if (rowCount < 6) {
      rowCount = 6;
    }
  }
  FUN_0036f900(x,y,rowCount,menu->itemCount + 3,0,
               menu->itemCount,(int)menu,(code *)FUN_0037a4d0,
               (code *)FUN_0037a560);
  if (menu->state != 2) {
    return 0;
  }
  FUN_0036f680(0,&menu->cursor118,
               menu->itemCount,
               menu->itemCount,0,0x4000,0x1000);
  FUN_0036f680(0,0,1,1,0,0x2000,0x8000);
  buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
  if ((buttons & 0x40) != 0) {
    return 1;
  }
  if ((buttons & 0x20) != 0) {
    return -1;
  }
  return 0;
}


// FUN_0037A790
void FUN_0037a790(s32 column, s32 row, s32 index, EvtEventWork* menu)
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
    if (menu->cursor104 == index) {
      if (menu->state == 1) {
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, style, labels[index]);

    if (index == 7) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 9) * 0xc, y, depth, style, "(%d,%d,%d,%d)",
                      menu->sceneInfo.fieldMajor, menu->sceneInfo.fieldMinor, menu->sceneInfo.fieldArg2, menu->sceneInfo.fieldArg3);
    }
    else if (index == 10) {
      flag = menu->sceneInfo.unk_45;
      if (flag == 0) {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 10) * 0xc, y, depth, style, "(DONTUSE)");
      }
      else {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 10) * 0xc, y, depth, style, "(NO %d)", flag);
      }
    }
    else if (index == 9) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 10) * 0xc, y, depth, style, " (%s)",
                      choices[menu->sceneInfo.unk_44]);
    }
    else if (index == 0xb) {
      found = FUN_00397520(menu,&tableCount);
      if (found == 0) {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 10) * 0xc, y, depth, style, "(NO TABLE)");
      }
      else {
        depth = FUN_0038a220(menu->menuArg);
        value = evtCutinGetSequenceIndex(menu);
        evtMenuDrawText((column + 10) * 0xc, y, depth, style, "(CURNO %d)",
                        (void *)value);
      }
    }
    else if (index == 0xe) {
      if ((menu->sceneInfo.options & 1) != 0) {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0xb) * 0xc, y, depth, style, "(TRUE)");
      }
      else {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0xb) * 0xc, y, depth, style, "(FALSE)");
      }
    }
    else if (index == 0x10) {
      if ((menu->sceneInfo.options & 4) != 0) {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "(TRUE)");
      }
      else {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "(FALSE)");
      }
    }
  }
  return;
}


// FUN_0037ABD0
u32 FUN_0037abd0(int x,int y,EvtEventWork *menu)
{
  FUN_0036f900(x,y,0x16,0x11,0,0x11,(int)menu,0,(code *)FUN_0037a790);

  if (menu->state != 1) {
    return 0;
  }
  else {
    FUN_0036f680(0,&menu->cursor104,0x11,0x11,0,0x4000,0x1000);
    FUN_0036f680(0,0,1,1,0,0x2000,0x8000);

    if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0) {
      return 1;
    }
    if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x20) != 0) {
      return -1;
    }
    return 0;
  }
}


// FUN_0037ACC0
u32 FUN_0037acc0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "POS CHANGE MENU");
    return 2;
}


// FUN_0037AD30
void FUN_0037ad30(s32 column, s32 row, s32 index, EvtEventWork* work)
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
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "CHANGE TYPE");
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", labels[selection.fields.changeType]);
        break;
    }
    case 1: {
        s32 y = row * 12;
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "SPEED ");
        sprintf(speedText, "SPEED%d", selection.fields.speedIndex + 1);
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", speedText);
        break;
    }
    case 2: {
        s32 y = row * 12;
        s16 resId;

        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "ResID ");
        resId = selection.fields.resourceId;
        if (resId == 0) {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "------");
        }
        else {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "0x%x", resId);
        }
        break;
    }
    }
}


// FUN_0037AFC0
u32 FUN_0037afc0(s32 column, s32 row, EvtEventWork* work)
{
    EvtPositionPageSelection selection;
    Resrc* resource;

    FUN_0036f900(column, row, 0x14, 6, 0, 1, work, FUN_0037acc0, FUN_0037ad30);
    if (work->state != 0x17) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (work->positionPageField == 0) {
            work->positionPageField = 2;
        }
        else {
            work->positionPageField--;
        }
    }
    else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (work->positionPageField == 3) {
            work->positionPageField = 0;
        }
        else {
            work->positionPageField++;
        }
    }
    selection.word = work->positionSelection.word;
    FUN_003625e0(work);
    switch (work->positionPageField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (selection.fields.changeType + 1 < 3) {
                selection.fields.changeType++;
            }
            else {
                selection.fields.changeType = 0;
            }
        }
        else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            if (selection.fields.changeType > 0) {
                selection.fields.changeType--;
            }
            else {
                selection.fields.changeType = 2;
            }
        }
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (selection.fields.speedIndex + 1 < 100) {
                selection.fields.speedIndex++;
            }
            else {
                selection.fields.speedIndex = 0;
            }
        }
        else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (resource == NULL) {
                resource = MT_Scene_GetResListHead(RESRC_TYPE_08);
            }
            else {
                resource = resource->next;
            }
        }
        else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
            FUN_00396270(20.0f, work, &resource->position);
        }
        break;
    }
    work->positionSelection.word = selection.word;
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) {
        FUN_0038a620(work, 1);
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) {
        FUN_0038a620(work, 1);
        return -1;
    }
    return 0;
}


// FUN_0037B2E0
u32 FUN_0037b2e0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CONTROL CAMERA MENU");
    return 2;
}


// FUN_0037B350
void FUN_0037b350(s32 column, s32 row, s32 index, EvtEventWork* work)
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
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "MOVE TYPE ");
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", labels[selection.fields.moveType]);
        break;
    }
    case 1: {
        s32 y = row * 12;
        s16 resId;

        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "ResID ");
        resId = selection.fields.id;
        if (resId == 0) {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "------");
        }
        else {
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "0x%x", resId);
        }
        break;
    }
    case 2: {
        s32 y = row * 12;
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "VIEW LENGTH");
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", work->fields.camera.viewLength);
        break;
    }
    }
}

// FUN_0037B5D0
s32 FUN_0037b5d0(s32 column, s32 row, EvtEventWork* work)
{
    EvtCameraMenuSelection selection;
    s32 resType;
    Resrc* resource;
    Resrc* next;
    s32 step;

    if (MT_Scene_GetResManager() == NULL) {
        return -1;
    }
    FUN_0036f900(column, row, 0x14, 7, 0, 1, work, FUN_0037b2e0, FUN_0037b350);
    if (work->state != 0x18) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (work->cameraPageField == 0) {
            work->cameraPageField = 2;
        }
        else {
            work->cameraPageField--;
        }
    }
    else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (work->cameraPageField == 2) {
            work->cameraPageField = 0;
        }
        else {
            work->cameraPageField++;
        }
    }
    selection.word = work->fields.camera.selection.word;
    FUN_003625e0(work);
    switch (work->cameraPageField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (selection.fields.moveType + 1 < 3) {
                selection.fields.moveType++;
            }
            else {
                selection.fields.moveType = 0;
            }
            selection.fields.id = 0;
        }
        else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (resource == NULL) {
                resource = MT_Scene_GetResListHead(resType);
                if (resType == 3 && resource == NULL) {
                    resource = MT_Scene_GetResListHead(1);
                }
            }
            else {
                /* The successor has its own variable and every arm assigns the selection: retail keeps one `b` stub per
                 * copy (0x0037B898 and 0x0037B8A0, after the printf arm's own jump at 0x0037B890); nested ifs on one
                 * variable fold them into a single jump (18 edits). */
                next = resource->next;
                if (next == NULL) {
                    if (resType == 3) {
                        resource = MT_Scene_GetResListHead(1);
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
        else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            if (resource == NULL) {
                if (resType == 3) {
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
                if (resource == NULL && resType == 1) {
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
            FUN_00396270(20.0f, work, &resource->position);
        }
        break;
    case 2:
        step = 0;
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        }
        else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        }
        else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            step = 10;
        }
        else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        }
        work->fields.camera.viewLength = FUN_0038a480(work->fields.camera.viewLength, step, 0, 2000);
        break;
    }
    work->fields.camera.selection.word = selection.word;
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) {
        FUN_0038a620(work, 1);
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) {
        FUN_0038a620(work, 1);
        return -1;
    }
    return 0;
}


// FUN_0037BA80
u32 FUN_0037ba80(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CHANGE ROT MENU");
    return 2;
}


// FUN_0037BAF0
void FUN_0037baf0(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  u32 style;
  EvtChildNode* child;
  f32 depth;
  s32 y;

  style = 0;
  child = FUN_00361830(menu);
  if (menu->selectedField == index) {
    style = 4;
  }
  switch (index) {
  case 0:
    y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ROT Y");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "%d",
                    menu->fields.i[0]);
    break;
  case 1:
    y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ROT X");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  case 2:
    y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ROT LENGTH");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "%d",
                    menu->value16c);
    break;
  case 3:
    y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ASIOTO  ");
    switch (menu->node->kind) {
    case 1:
    case 0x30:
      if (child->payload.angle.blink != 0) {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "TRUE ch%d %d %d",
                        child->payload.angle.blinkMode,child->payload.angle.blinkOn,
                        child->payload.angle.blinkOff);
      }
      else {
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0xc) * 0xc, y, depth, style, "FALSE");
      }
      break;
    default:
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "  X");
      break;
    }
    break;
  }
  return;
}


// FUN_0037BE50
s32 FUN_0037be50(s32 column, s32 row, EvtEventWork *work)
{
    RwV3d position;
    RwV3d angles;
    RwMatrix matrix;
    s32 change = 0;
    Resrc *resource = work->editedResource;

    if (MT_Scene_GetResManager() == NULL) {
        return -1;
    }
    FUN_0036f900(column, row, 27, 6, 0, 1, work, FUN_0037ba80, FUN_0037baf0);
    if (work->state != 0x19) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (work->selectedField == 0) {
            work->selectedField = 3;
        } else {
            work->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (work->selectedField == 3) {
            work->selectedField = 0;
        } else {
            work->selectedField++;
        }
    }
    FUN_003625e0(work);
    switch (work->selectedField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            work->fields.i[0] += 5;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            work->fields.i[0] += 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            work->fields.i[0] -= 5;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            work->fields.i[0] -= 10;
        }
        MT_Scene_WrapAngles(&resource->rotation.x);
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            work->fields.i[1] += 5;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            work->fields.i[1] += 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            work->fields.i[1] -= 5;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            work->fields.i[1] -= 10;
        }
        MT_Scene_WrapAngles(&resource->rotation.x);
        break;
    case 2:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            change = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            change = 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            change = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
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
    MT_Scene_BuildResMatrix((u32*)&matrix, &position, &angles);
    FUN_003957d0(150.0f, work, &matrix);
    work->value16c = FUN_0038a480(work->value16c, change, work->lowerBound, work->upperBound);
    FUN_003b7460(resource, NULL, &resource->rotation, NULL);
    if (RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_07) {
        FUN_00396270(20.0f, work, &resource->position);
    } else {
        FUN_00396270(50.0f, work, &resource->position);
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) {
        return 1;
    }
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) {
        RwV3d *rotation = &resource->rotation;

        *rotation = work->savedRotation;
        FUN_003b7460(resource, NULL, rotation, NULL);
        FUN_0038a620(work, 1);
        return -1;
    }
    return 0;
}


void FUN_0037c350(s32 column, s32 row, u32 index, EvtEventWork* menu);

// FUN_0037C2E0
u32 FUN_0037c2e0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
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

// FUN_0037C350
void FUN_0037c350(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    s32 style = 0;
    const char* interpolation[3] = { sInterpolationPosition, "BEZIER", sInterpolationDirect };
    const char* moveTypes[2] = { sMoveBySpeed, sMoveByLength };
    const char* toggles[2] = { sMoveOff, sMoveOn };
    const char* autoRotate[2] = { sMoveOn, sMoveOff };
    EvtChildNode* child = FUN_00361830(menu);
    f32 depth;
    char speedText[64];
    char footstepText[64];

    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "HOKANTYPE  ");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, interpolation[menu->fields.i[0]]);
        break;
    }
    case 1: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "MOVETYPE   ");
        if (menu->fields.i[0] == 2) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, moveTypes[menu->fields.i[1]]);
        }
        break;
    }
    case 2: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "SPEED     ");
        if (menu->fields.i[0] == 2) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            if (menu->fields.i[1] == 0) {
                sprintf(speedText, sMoveSpeedFormat, menu->fields.i[2] + 1);
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, speedText);
            } else {
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementNumber, menu->fields.i[2]);
            }
        }
        break;
    }
    case 3: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "LOOP      ");
        if (menu->fields.i[3] > 1) {
            menu->fields.i[3] = 0;
        }
        if (menu->fields.i[0] == 2) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, toggles[menu->fields.i[3]]);
        }
        break;
    }
    case 4: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "MUSI STOP ");
        if (menu->fields.i[4] > 1) {
            menu->fields.i[4] = 0;
        }
        if (menu->fields.i[0] == 2) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, toggles[menu->fields.i[4]]);
        }
        break;
    }
    case 5: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "AUTO ROT");
        /* Like the preceding row, retail normalizes the stop-movement toggle. */
        if (menu->fields.i[4] > 1) {
            menu->fields.i[4] = 0;
        }
        if (menu->fields.i[0] != 0) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementUnavailable);
        } else {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, autoRotate[menu->fields.i[5]]);
        }
        break;
    }
    case 6: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, sFootstepLabel);
        if (menu->fields.i[0] == 2) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sFootstepDisabled);
        } else {
            if (child->payload.h00367a20.byte24 == 0) {
                sprintf(footstepText, sMovementString, sMovementFalse);
            } else {
                sprintf(footstepText, "%s ch%d %d %d", sMovementTrue, child->payload.h00367a20.byte25,
                        child->payload.h00367a20.byte26, child->payload.h00367a20.byte27);
            }
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, sMovementString, footstepText);
        }
        break;
    }
    case 7:
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, row * 12, depth, style, "            EDIT POS");
        break;
    }
}


// FUN_0037CAF0
s32 FUN_0037caf0(s32 column, s32 row, EvtEventWork* menu)
{
    u16 buttons;
    if (MT_Scene_GetResManager() == NULL) {
        return -1;
    }
    FUN_0036f900(column, row, 26, 11, 0, 1, menu, FUN_0037c2e0, FUN_0037c350);
    if (menu->state != 0x1b) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->selectedField == 7) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    switch (menu->selectedField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (menu->fields.i[0] < 2) {
                menu->fields.i[0]++;
            } else {
                menu->fields.i[0] = 0;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            if (menu->fields.i[0] > 0) {
                menu->fields.i[0]--;
            } else {
                menu->fields.i[0] = 2;
            }
        }
        break;
    case 1:
        if (menu->fields.i[0] != 2) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                if (menu->fields.i[1] <= 0) {
                    menu->fields.i[1]++;
                } else {
                    menu->fields.i[1] = 0;
                }
                menu->fields.i[2] = 0;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                if (menu->fields.i[1] > 0) {
                    menu->fields.i[1]--;
                } else {
                    menu->fields.i[1] = 1;
                }
                menu->fields.i[2] = 0;
            }
        }
        break;
    case 2:
        if (menu->fields.i[0] != 2) {
            if (menu->fields.i[1] == 0) {
                if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                    if (menu->fields.i[2] < 99) {
                        menu->fields.i[2]++;
                    } else {
                        menu->fields.i[2] = 0;
                    }
                } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                    if (menu->fields.i[2] > 0) {
                        menu->fields.i[2]--;
                    } else {
                        menu->fields.i[2] = 99;
                    }
                }
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                menu->fields.i[2]++;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
                menu->fields.i[2] += 10;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
                menu->fields.i[2]--;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
                menu->fields.i[2] -= 10;
            }
            break;
        }
        /* fall through */
    case 3:
        if (menu->fields.i[0] != 2 &&
            ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) ||
             (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT))) {
            menu->fields.i[3] = menu->fields.i[3] == 0;
        }
        break;
    case 4:
        if (menu->fields.i[0] != 2 &&
            ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) ||
             (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT))) {
            menu->fields.i[4] = menu->fields.i[4] == 0;
        }
        break;
    case 5:
        if (menu->fields.i[0] == 0 &&
            ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) ||
             (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT))) {
            menu->fields.i[5] = menu->fields.i[5] == 0;
        }
        break;
    }
    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037CF50


void FUN_0037cf50(const EvtBezierPath* path, const RwV3d* target, const RwV3d* origin)
{
  gEvtBezierPointCursor = 0;
  gEvtMenuPath = *path;
  gEvtPathTarget = *target;
  gEvtPathOrigin = *origin;
}


/* Appends one Bezier segment to the edited path (gEvtMenuPath): the first segment leaves the stored position along the matrix built from the stored angles, later ones continue the end tangent of the last segment (the end point sampled at 0.95 and 1.0), each with handles at a third and two thirds of 200 units.
 * measured: opt_loop_invariants on hoists the table address + `base * 12` out of the control-point copy loop (265 -> 236 edits); the count-zero arm returns after its own increment, so the shared tail is the continuing arm's (retail lays the arm out after the copy loop); `points[0] = gEvtPathTarget` is a struct copy (all three loads before the stores). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0037CFE0
void FUN_0037cfe0(void)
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
            MT_Scene_BuildResMatrix((u32*)&matrix, &gEvtPathTarget, &gEvtPathOrigin);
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
u32 FUN_0037d4d0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "BEZIER EDIT");
    return 2;
}


// FUN_0037D540
void FUN_0037d540(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
  f32 depth;

  switch (index) {
  case 0:
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, row * 0xc, depth, 0, "BEZIER MAX    %d", gEvtMenuPath.segments);
    break;
  default:
    break;
  }
  return;
}


/* The Bezier path editor's page update. With TRIANGLE held the whole path moves (point loops over the camera's at/right vectors, L1/L2 raise
 * and lower, SELECT/START back it up to and restore it from gEvtMenuPathBackup, R1 appends a segment and R2 removes one, SQUARE flattens the
 * heights onto the selected point); otherwise R1/R2 step the selected point, the same keys move that point, SQUARE drops it to the
 * collision floor, and SELECT/START copy it to and from gEvtSavedPosition (SELECT also zeroes gEvtSavedTarget). CROSS commits (1), CIRCLE cancels (-1).
 * measured: FUN_0037d5d0 nd 316 -> 0 with opt_loop_invariants on (the 5.0f * at/right products leave the point loops) and opt_lifetimes on
 * together (120 with the first alone). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0037D5D0
s32 FUN_0037d5d0(s32 column, s32 row, EvtEventWork* menu)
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
    FUN_0036f900(column, row, 20, 4, 0, 1, menu, FUN_0037d4d0, FUN_0037d540);
    FUN_00395930(menu, &gEvtMenuPath, gEvtBezierPointCursor);
    if (menu->state != 0x1c) {
        return 0;
    }
    FUN_003625e0(menu);
    FUN_0038a7c0(&at, &right);
    point = &gEvtMenuPath.points[gEvtBezierPointCursor];
    if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_TRIANGLE) {
        count = gEvtMenuPath.segments * 3 + 1;
        if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_R1) {
            FUN_0037cfe0();
        } else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_R2) {
            if (gEvtMenuPath.segments <= 0) {
                gEvtMenuPath.segments = 0;
            } else {
                gEvtMenuPath.segments = gEvtMenuPath.segments - 1;
            }
            if (gEvtBezierPointCursor >= gEvtMenuPath.segments * 3 + 1) {
                gEvtBezierPointCursor = gEvtMenuPath.segments * 3;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_SQUARE) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].y = point->y;
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].x += 5.0f * at.x;
                gEvtMenuPath.points[i].y += 5.0f * at.y;
                gEvtMenuPath.points[i].z += 5.0f * at.z;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].x -= 5.0f * at.x;
                gEvtMenuPath.points[i].y -= 5.0f * at.y;
                gEvtMenuPath.points[i].z -= 5.0f * at.z;
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].x -= 5.0f * right.x;
                gEvtMenuPath.points[i].y -= 5.0f * right.y;
                gEvtMenuPath.points[i].z -= 5.0f * right.z;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].x += 5.0f * right.x;
                gEvtMenuPath.points[i].y += 5.0f * right.y;
                gEvtMenuPath.points[i].z += 5.0f * right.z;
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].y += 5.0f;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L2) {
            for (i = 0; i < count; i++) {
                gEvtMenuPath.points[i].y -= 5.0f;
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_SELECT) {
            gEvtMenuPathBackup = gEvtMenuPath;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_START) {
            gEvtMenuPath = gEvtMenuPathBackup;
        }
    } else {
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            if (gEvtBezierPointCursor < gEvtMenuPath.segments * 3) {
                gEvtBezierPointCursor = gEvtBezierPointCursor + 1;
            } else {
                gEvtBezierPointCursor = 0;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R2) {
            if (gEvtBezierPointCursor > 0) {
                gEvtBezierPointCursor = gEvtBezierPointCursor - 1;
            } else {
                gEvtBezierPointCursor = gEvtMenuPath.segments * 3;
            }
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP) {
            point->x = point->x + 5.0f * at.x;
            point->y = point->y + 5.0f * at.y;
            point->z = point->z + 5.0f * at.z;
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN) {
            point->x = point->x - 5.0f * at.x;
            point->y = point->y - 5.0f * at.y;
            point->z = point->z - 5.0f * at.z;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_RIGHT) {
            point->x = point->x - 5.0f * right.x;
            point->y = point->y - 5.0f * right.y;
            point->z = point->z - 5.0f * right.z;
        } else if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_LEFT) {
            point->x = point->x + 5.0f * right.x;
            point->y = point->y + 5.0f * right.y;
            point->z = point->z + 5.0f * right.z;
        }
        if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_SQUARE) {
            line.start = *point;
            line.end = *point;
            line.end.y = line.end.y - 1000.0f;
            if (K_FldFrame_Raycast(line, &hit) == 1) {
                *point = hit;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            point->y = point->y + 5.0f;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L2) {
            point->y = point->y - 5.0f;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_SELECT) {
            gEvtSavedPosition = gEvtMenuPath.points[gEvtBezierPointCursor];
            gEvtSavedTarget.z = 0.0f;
            gEvtSavedTarget.y = 0.0f;
            gEvtSavedTarget.x = 0.0f;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_START) {
            gEvtMenuPath.points[gEvtBezierPointCursor] = gEvtSavedPosition;
        }
    }
    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}
#pragma pop


// FUN_0037DF50
u32 FUN_0037df50(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "ICON MENU");
    return 2;
}


// FUN_0037DFC0
void FUN_0037dfc0(s32 column, s32 row, u32 item, EvtEventWork* menu)
{
  u32 colour = 0;
  const char* labels[2] = { "DIRECT", "REF" };

  if (menu->selectedField == item) {
    colour = 4;
  }

  switch (item) {
  case 0:
    if (menu->fields.i[0] < 2) {
      int y = row * 0xc;
      int x = column * 0xc;
      f32 scale = FUN_0038a220(menu->menuArg);

      evtMenuDrawText(x, y, scale, 0, "TYPE");
      scale = FUN_0038a220(menu->menuArg);
      evtMenuDrawText(x, y, scale, colour, "      %s   ",
                      labels[menu->fields.i[0]]);
    }
    break;

  case 1:
    {
      int y = row * 0xc;
      int x = column * 0xc;
      u8 *detail;
      f32 scale = FUN_0038a220(menu->menuArg);

      evtMenuDrawText(x, y, scale, 0, "NO");
      scale = FUN_0038a220(menu->menuArg);
      evtMenuDrawText(x, y, scale, colour, "      %d   ",
                      menu->fields.i[1]);

      if (menu->fields.i[0] == 1) {
        detail = 0;
        if (FUN_00397630(menu, menu->fields.i[1], &detail) == 1) {
          scale = FUN_0038a220(menu->menuArg);
          evtMenuDrawText(x, y, scale, colour,
                          "          (%d)   ", detail);
        }
      }
    }
    break;
  }
}


// FUN_0037E1B0
s32 FUN_0037e1b0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 limit = 0;
    s32 index;
    s32 selection;
    u16 repeat;
    u16 buttons;

    FUN_0036f900(column, row, 20, 5, 0, 1, menu, FUN_0037df50, FUN_0037dfc0);
    if (menu->state != 0x1d) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037E3F0
u32 FUN_0037e3f0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "KOMA MENU");
    return 2;
}


// FUN_0037E460
void FUN_0037e460(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "X    ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[0]);
    break;
  }
  case 1: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "Y    ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[1]);
    break;
  }
  case 2: {
    if (menu->fields.i[2] < 2) {
      s32 y = row * 0xc;
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText(column * 0xc, y, depth, 0, "TYPE");
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%s   ",
                      choices[menu->fields.i[2]]);
    }
    break;
  }
  case 3: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "CHARA");
    if (menu->fields.i[2] == 0) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[3]);
    }
    else {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    break;
  }
  case 4: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "FACE");
    if (menu->fields.i[2] == 0) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[4]);
    }
    else {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    break;
  }
  case 5: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "FUKU");
    if (menu->fields.i[2] == 0) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "0x%x   ", menu->fields.i[5]);
    }
    else {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    break;
  }
  case 6: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "SYURUI");
    if (menu->fields.i[2] == 0) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d   ", menu->fields.i[6]);
    }
    else {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    break;
  }
  case 7: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "REFNO");
    if (menu->fields.i[2] == 0) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "x   ");
    }
    else if (FUN_00397870(menu,menu->fields.i[7],&choiceValue,&choiceValue1,
                         &choiceValue2,&choiceValue3) == 1) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "%d (%d,%d,0x%x,%d)  ",
                      menu->fields.i[7], choiceValue, choiceValue1, choiceValue2, choiceValue3);
    }
    else {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0xa) * 0xc, y, depth, style, "(DONTUSE TABLE)");
    }
    break;
  }
  }
  return;
}


// FUN_0037EAD0
s32 FUN_0037ead0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 step = 0;
    u32 field;

    FUN_0036f900(column, row, 25, 11, 0, 1, menu, FUN_0037e3f0, FUN_0037e460);
    if (menu->state != 0x1e) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->selectedField == 7) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    field = menu->selectedField;
    switch (field) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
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
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            step = 10;
        }
        menu->fields.i[1] += step;
        if (menu->fields.i[1] >= 512) {
            menu->fields.i[1] = 512;
        } else if (menu->fields.i[1] < -512) {
            menu->fields.i[1] = -512;
        }
        break;
    case 2:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (menu->fields.i[2] < 1) {
                menu->fields.i[2]++;
            } else {
                menu->fields.i[2] = 0;
            }
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    case 3:
        if (menu->fields.i[2] == 0) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                step = 1;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    case 4:
        if (menu->fields.i[2] == 0) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                step = 1;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    case 5:
        if (menu->fields.i[2] == 0) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                step = 1;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    case 6:
        if (menu->fields.i[2] == 0) {
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                step = 1;
            } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    case 7:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    if (gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037F050
u32 FUN_0037f050(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "KUBI MENU");
    return 2;
}


// FUN_0037F0C0
void FUN_0037f0c0(s32 column, s32 row, s32 item, EvtEventWork* menu)
{
    u32 style = 0;
    const char* speeds[2] = {"NORMAL", "FAST"};
    s32 y;
    s32 speed;
    f32 depth;

    if (menu->selectedField == item) {
        style = 4;
    }
    switch (item) {
    case 0: {
        s32 operationY = row * 12;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, operationY, depth, 0, "SYORI");
        switch (menu->fields.i[0]) {
        case 0:
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 9) * 12, operationY, depth, style, "KUBI MOVE");
            break;
        case 1:
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 9) * 12, operationY, depth, style, "KUBI RESET");
            break;
        }
        break;
    }
    case 1:
        y = row * 12;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "SPEED");
        switch (menu->fields.i[0]) {
        case 0:
            speed = menu->fields.i[1];
            if (speed < 2) {
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 9) * 12, y, depth, style, "%s", speeds[speed]);
            }
            break;
        case 1:
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 9) * 12, y, depth, style, "  x   ");
            break;
        }
        break;
    case 2:
        switch (menu->fields.i[0]) {
        case 0:
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 9) * 12, row * 12, depth, style, "EDIT ROT");
            break;
        case 1:
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 9) * 12, row * 12, depth, style, "  x  ");
            break;
        }
        break;
    }
}


// FUN_0037F3D0
s32 FUN_0037f3d0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 selection;
    u16 repeat;
    u16 buttons;

    FUN_0036f900(column, row, 20, 5, 0, 1, menu, FUN_0037f050, FUN_0037f0c0);
    if (menu->state != 0x1f) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037F5E0
u32 FUN_0037f5e0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "RANDOM JUNP MENU");
    return 2;
}


// FUN_0037F650
void FUN_0037f650(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAKURITU0");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[0]);
    break;
  }
  case 1: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAKURITU1");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  }
  case 2: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAKURITU2");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[2]);
    break;
  }
  case 3: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAKURITU3");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[3]);
    break;
  }
  case 4: {
    s32 y = row * 0xc + 12;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMPFRAME0");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[4]);
    break;
  }
  case 5: {
    s32 y = row * 0xc + 12;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMPFRAME1");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[5]);
    break;
  }
  case 6: {
    s32 y = row * 0xc + 12;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMPFRAME2");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[6]);
    break;
  }
  case 7: {
    s32 y = row * 0xc + 12;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMPFRAME3");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0xd) * 0xc, y, depth, style, "%d",
                    menu->fields.i[7]);
    break;
  }
  }
  return;
}


// FUN_0037FAE0
s32 FUN_0037fae0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 step = 0;
    s32 value = 0;
    s32 selection;
    u16 buttons;

    FUN_0036f900(column, row, 0x17, 12, 0, 1, menu, FUN_0037f5e0, FUN_0037f650);
    if (menu->state != 0x20) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->selectedField == 7) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    selection = menu->selectedField;
    switch (selection) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            step = 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R2) {
            step = 100;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L2) {
            step = -100;
        }
        switch (selection) {
        case 0:
            value = menu->fields.i[0];
            break;
        case 1:
            value = menu->fields.i[1];
            break;
        case 2:
            value = menu->fields.i[2];
            break;
        case 3:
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
        case 2:
            menu->fields.i[2] = value;
            break;
        case 3:
            menu->fields.i[3] = value;
            break;
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            step = 1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            step = 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R2) {
            step = 100;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            step = -1;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            step = -10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L2) {
            step = -100;
        }
        switch (selection) {
        case 4:
            value = menu->fields.i[4];
            break;
        case 5:
            value = menu->fields.i[5];
            break;
        case 6:
            value = menu->fields.i[6];
            break;
        case 7:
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
        case 4:
            menu->fields.i[4] = value;
            break;
        case 5:
            menu->fields.i[5] = value;
            break;
        case 6:
            menu->fields.i[6] = value;
            break;
        case 7:
            menu->fields.i[7] = value;
            break;
        }
        break;
    }
    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_0037FF10
u32 FUN_0037ff10(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CUSTOM EVENT  MENU");
    return 2;
}


// FUN_0037FF80
void FUN_0037ff80(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    EvtChildNode* child;
    u32 style;
    f32 depth;
    int y;

    style = 0;
    child = FUN_00361830(menu);
    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "EDIT PATH");
        switch (child->payload.h0037ff80.byte00) {
        case 0:
        case 5:
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x10) * 0xc, y, depth, style,
                "PUSH (O)");
            break;
        default:
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x10) * 0xc, y, depth, style,
                " x ");
            break;
        }
        break;
    case 1:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0,
            "SHUZINKOU RESID  ");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style,
            "%d", menu->fields.i[0] & 0x3ff);
        break;
    case 2:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0,
            "");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style,
            "EDIT END ");
        break;
    }
}


// FUN_00380200
int FUN_00380200(s32 column, s32 row, EvtEventWork* menu)
{
    s32 result;

    FUN_0036f900(column, row, 0x17, 6, 0, 1, menu, (code *)FUN_0037ff10, (code *)FUN_0037ff80);
    if (menu->state != 0x21) {
        result = 0;
    }
    else {
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x1000) != 0) {
            if (menu->selectedField == 0) {
                menu->selectedField = 2;
            }
            else {
                menu->selectedField = menu->selectedField - 1;
            }
        }
        else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x4000) != 0) {
            if (menu->selectedField == 2) {
                menu->selectedField = 0;
            }
            else {
                menu->selectedField = menu->selectedField + 1;
            }
        }
        if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0) {
            result = 1;
        }
        else {
            result = -(u32)((gPads[HPAD_PORT_1].btn[0].justPressed & 0x20) != 0);
        }
    }
    return result;
}


// FUN_00380310
u32 FUN_00380310(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CONDITION JUMP  MENU");
    return 2;
}
// FUN_00380380
void FUN_00380380(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAZE ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[0]);
    break;
  }
  case 1: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KAZEGIMI ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  }
  case 2: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "HIROU ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[2]);
    break;
  }
  case 3: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "TUUJOU ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[3]);
    break;
  }
  case 4: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "KOUTYOU ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[4]);
    break;
  }
  case 5: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "ZEKKOUTYOU ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[5]);
    break;
  }
  }
  return;
}

// FUN_003806F0
s32 FUN_003806f0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    change = 0;
    value = 0;
    FUN_0036f900(column, row, 23, 10, 0, 1, menu, FUN_00380310, FUN_00380380);
    if (menu->state != 0x22) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 5;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 5) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    selection = menu->selectedField;
    switch (selection) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        case 2:
            value = menu->fields.i[2];
            break;
        case 3:
            value = menu->fields.i[3];
            break;
        case 4:
            value = menu->fields.i[4];
            break;
        case 5:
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
        case 2:
            menu->fields.i[2] = value;
            break;
        case 3:
            menu->fields.i[3] = value;
            break;
        case 4:
            menu->fields.i[4] = value;
            break;
        case 5:
            menu->fields.i[5] = value;
            break;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003809C0
u32 FUN_003809c0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "ATTACH MODEL MENU");
    return 2;
}


// FUN_00380A30
void FUN_00380a30(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "TYPE ");
    choice = menu->fields.i[0];
    if (choice < 2) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%s",
                      choices[choice]);
    }
    break;
  }
  case 1: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "BANKNO ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  }
  case 2: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "MODEL INDEX ");
    if (menu->fields.i[0] == 0) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                      menu->fields.i[2]);
    }
    else {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "x");
    }
    break;
  }
  case 3: {
    s32 y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "3DMAXPOS ID ");
    if (menu->fields.i[0] == 0) {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                      menu->fields.i[3]);
    }
    else {
      depth = FUN_0038a220(menu->menuArg);
      evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "x");
    }
    break;
  }
  }
  return;
}


// FUN_00380D70
s32 FUN_00380d70(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change = 0;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    FUN_0036f900(column, row, 23, 7, 0, 1, menu, FUN_003809c0, FUN_00380a30);
    if (menu->state != 0x23) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
        if ((repeat & HPAD_BTN_LEFT) || (repeat & HPAD_BTN_RIGHT)) {
            menu->fields.i[0] = (menu->fields.i[0] == 0);
            menu->fields.i[3] = 0;
            menu->fields.i[2] = 0;
            menu->fields.i[1] = 0;
        }
        break;
    case 1:
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
    case 2:
        if (menu->fields.i[0] != 1) {
            repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
    case 3:
        if (menu->fields.i[0] != 1) {
            repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003810A0
u32 FUN_003810a0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "COMU LV RANDOM JUMP");
    return 2;
}


// FUN_00381110
void FUN_00381110(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP1(comuLv x 5Per)");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x18) * 0xc, y, depth, style, "%d", menu->fields.i[0]);
    break;
  case 1:
    y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP2");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x18) * 0xc, y, depth, style, "%d", menu->fields.i[1]);
    break;
  }
  return;
}


// FUN_00381280
s32 FUN_00381280(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    change = 0;
    value = 0;
    FUN_0036f900(column, row, 29, 7, 0, 1, menu, FUN_003810a0, FUN_00381110);
    if (menu->state != 0x24) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003814D0
u32 FUN_003814d0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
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

// FUN_00381540
void FUN_00381540(s32 column, s32 row, u32 index, EvtEventWork* menu)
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

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, sEvtParamType);
        type = menu->fields.i[0];
        if (type < 2) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", directions[type]);
        }
        break;
    }
    case 1: {
        s32 y = row * 12;
        s32 parameter;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, sEvtParamTitle);
        parameter = menu->fields.i[1];
        if (parameter < 8) {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 12) * 12, y, depth, style, "%s", names[parameter]);
        }
        break;
    }
    case 2: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "40PER VALUE");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[2]);
        break;
    }
    case 3: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "30PER VALUE");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[3]);
        break;
    }
    case 4: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "20PER VALUE");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[4]);
        break;
    }
    case 5: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "10PER VALUE");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[5]);
        break;
    }
    case 6: {
        s32 y = row * 12;

        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, sEvtParamResId);
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 12) * 12, y, depth, style, "%d", menu->fields.i[6] & 0x3ff);
        break;
    }
    }
}
#pragma pop


// FUN_003819B0
s32 FUN_003819b0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change = 0;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    FUN_0036f900(column, row, 25, 9, 0, 1, menu, FUN_003814d0, FUN_00381540);
    if (menu->state != 0x25) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 6;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 6) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    selection = menu->selectedField;
    switch (selection) {
    case 0:
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
        if ((repeat & HPAD_BTN_RIGHT) || (repeat & HPAD_BTN_LEFT)) {
            menu->fields.i[0] = (menu->fields.i[0] == 0);
        }
        break;
    case 1:
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
    case 2:
    case 3:
    case 4:
    case 5: {
        s32* fields;
        s32* field;
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00381BF0
u32 FUN_00381bf0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "COUNT JUMP MENU");
    return 2;
}


// FUN_00381C60
void FUN_00381c60(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "COUNTER NO");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[0]);
    break;
  }
  case 1: {
    s32 y = (row + 1) * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "CNT VALUE1 IKA ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[1]);
    break;
  }
  case 2: {
    s32 y = (row + 1) * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "CNT VALUE2 IKA ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[2]);
    break;
  }
  case 3: {
    s32 y = (row + 1) * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "CNT VALUE3 IKA ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[3]);
    break;
  }
  case 4: {
    s32 y = (row + 2) * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP1 ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[4]);
    break;
  }
  case 5: {
    s32 y = (row + 2) * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP2 ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[5]);
    break;
  }
  case 6: {
    s32 y = (row + 2) * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP3 ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[6]);
    break;
  }
  case 7: {
    s32 y = (row + 2) * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "JUMP4 ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d",
                    menu->fields.i[7]);
    break;
  }
  }
  return;
}


// FUN_003820E0
s32 FUN_003820e0(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change;
    s32 limit;
    s32 selection;
    u16 repeat;
    u16 buttons;

    change = 0;
    limit = 0;
    FUN_0036f900(column, row, 25, 13, 0, 1, menu, FUN_00381bf0, FUN_00381c60);
    if (menu->state != 0x26) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 7) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        case 2:
        case 3:
            limit = 250;
            break;
        case 4:
        case 5:
        case 6:
        case 7:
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00382320
u32 FUN_00382320(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "KYUJITU YAKUSOKU JUMP MENU");
    return 2;
}


// FUN_00382390
void FUN_00382390(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "YAKUSOKU DEKIRU  JUMP");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x1a) * 0xc, y, depth, style, "%d", menu->fields.i[0]);
    break;
  case 1:
    y = row * 0xc;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "YAKUSOKU DEKINAI JUMP  ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x1a) * 0xc, y, depth, style, "%d", menu->fields.i[1]);
    break;
  }
  return;
}


// FUN_00382500
s32 FUN_00382500(s32 column, s32 row, EvtEventWork* menu)
{
    s32 change = 0;
    s32 selection;
    u16 repeat;
    u16 buttons;

    FUN_0036f900(column, row, 30, 5, 0, 1, menu, FUN_00382320, FUN_00382390);
    if (menu->state != 0x27) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003826F0
u32 FUN_003826f0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "FUNCTION CURVE MENU");
    return 2;
}


// FUN_00382760
void FUN_00382760(s32 column, s32 row, u32 index, EvtEventWork* menu)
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
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 0xc, y, depth, 0, "FUNC CURVE TYPE  ");
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText((column + 0x1a) * 0xc, y, depth, style, "%d", menu->fields.i[0]);
    break;
  default:
    return;
  }
}

void FUN_003b55d0(u32 index, RwV4d* color);
static f32 sFunctionCurveEditStep = 0.01f;

// FUN_00382840
s32 FUN_00382840(s32 column, s32 row, EvtEventWork* menu)
{
    u16 buttons;

    FUN_0036f900(column, row, 30, 5, 0, 1, menu, FUN_003826f0, FUN_00382760);
    if (menu->state != 0x28) {
        return 0;
    }
    switch (menu->selectedField) {
    case 0:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            if (menu->fields.i[0] < 5) {
                menu->fields.i[0]++;
            } else {
                menu->fields.i[0] = 0;
            }
            menu->functionCurvePreview = *FUN_003b55b0(menu->fields.i[0]);
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            if (menu->fields.i[0] <= 0) {
                menu->fields.i[0] = 5;
            } else {
                menu->fields.i[0]--;
            }
            menu->functionCurvePreview = *FUN_003b55b0(menu->fields.i[0]);
        }
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_SQUARE) && menu->fields.i[0] != 0) {
            FUN_003b55d0(menu->fields.i[0], &menu->functionCurvePreview);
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
    FUN_00396250(menu, &menu->functionCurvePreview);
    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00382C10
u32 FUN_00382c10(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "PRESENT MENU");
    return 2;
}


// FUN_00382C80
void FUN_00382c80(s32 column, s32 row, s32 index, EvtEventWork* menu)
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
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 12, y, depth, 0, "MORAWANAI JUMPFRAME ");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0x19) * 12, y, depth, flags, "%d", menu->fields.i[0]);
        break;
    default:
        return;
    }
}


// FUN_00382D60
int FUN_00382d60(s32 column, s32 row, EvtEventWork* menu)
{
  s32 delta;

  delta = 0;
  FUN_0036f900(column,row,0x1e,5,0,1,(int)menu,(code *)FUN_00382c10,(code *)FUN_00382c80);
  if (menu->state != 0x29) {
    return 0;
  }
  switch (menu->selectedField) {
  case 0:
    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x2000) != 0) {
      delta = 1;
    }
    else if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x8000) != 0) {
      delta = -1;
    }
    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 8) != 0) {
      delta = 10;
    }
    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 4) != 0) {
      delta = -10;
    }
    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 2) != 0) {
      delta = 100;
    }
    if ((gPads[HPAD_PORT_1].btn[0].justReleased & 1) != 0) {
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
  if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0) {
    delta = 1;
  }
  else {
    delta = -(u32)((gPads[HPAD_PORT_1].btn[0].justPressed & 0x20) != 0);
  }
  return delta;
}


// FUN_00382EC0
u32 FUN_00382ec0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "FIELD OBJ ANIM MENU");
    return 2;
}


/* measured: FUN_00382f30 nd 9 -> 0 with opt_propagation off (the count page scales row in place, as retail does; the other pages keep it in y) */
#pragma push
#pragma opt_propagation off
// FUN_00382F30
void FUN_00382f30(s32 column, s32 row, s32 page, EvtEventWork* work)
{
    s32 style = 0;
    EvtChildNode* child;
    Resrc* res;
    Model* model;
    s32 count;
    s32 i;
    s32 y;
    f32 depth;

    child = FUN_00361830(work);
    if (work->selectedField == page)
    {
        style = 4;
    }
    switch (page)
    {
    case 0:
        y = row * 0xc;
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "MOT NO ");
        count = 0;
        res = MT_Scene_GetRes(child->payload.h00382f30.resourceId);
        if (res != NULL)
        {
            count = evtMenuCountAnims(((ResrcModelFld*)res)->mdl, 0);
        }
        row = row * 0xc;
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 0x10) * 0xc, row, depth, style, "%d", work->fields.i[0]);
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 0x13) * 0xc, row, depth, style, "(MAX %d)", count);
        break;
    case 1:
        y = row * 0xc;
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "LOOP ");
        switch (work->fields.i[1])
        {
        case 0:
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "REPEAT ");
            break;
        case 1:
            depth = FUN_0038a220(work->menuArg);
            evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "END ");
            break;
        }
        break;
    case 2:
        y = row * 0xc;
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "HOKAN NO ");
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d", work->fields.i[2]);
        break;
    case 3:
        y = row * 0xc;
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "OFFSET NO ");
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d", work->fields.i[3]);
        break;
    case 4:
        y = row * 0xc;
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SPEED ");
        depth = FUN_0038a220(work->menuArg);
        evtMenuDrawText((column + 0x10) * 0xc, y, depth, style, "%d", work->fields.i[4]);
        break;
    }
}
#pragma pop


// FUN_00383360
s32 FUN_00383360(s32 column, s32 row, EvtEventWork* menu)
{
    EvtChildNode* child;
    u16 buttons;

    child = FUN_00361830(menu);
    FUN_0036f900(column, row, 30, 9, 0, 1, menu, FUN_00382ec0, FUN_00382f30);
    if (menu->state != 0x2a) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 5;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->selectedField == 5) {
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
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[0]++;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            menu->fields.i[0] += 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[0]--;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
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
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) ||
            (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT)) {
            menu->fields.i[1] = menu->fields.i[1] == 0;
        }
        break;
    case 2:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[2]++;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            menu->fields.i[2] += 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[2]--;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            menu->fields.i[2] -= 10;
        }
        if (menu->fields.i[2] < 0) {
            menu->fields.i[2] = 0;
        }
        break;
    case 3:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[3]++;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            menu->fields.i[3] += 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[3]--;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
            menu->fields.i[3] -= 10;
        }
        if (menu->fields.i[3] < 0) {
            menu->fields.i[3] = 0;
        }
        break;
    case 4:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[4]++;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_R1) {
            menu->fields.i[4] += 10;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[4]--;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_L1) {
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
    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00383810
u32 FUN_00383810(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "PRESENT AGERU MENU");
    return 2;
}


// FUN_00383880
void FUN_00383880(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    EvtChildNode* child;
    u32 style;
    f32 depth;

    style = 0;
    child = FUN_00361830(menu);
    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "AGENAI        JUMP ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[0]);
            break;
        }
    case 1: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "SHOU YOROKOBI JUMP ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[1]);
            break;
        }
    case 2: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "TYUU YOROKOBI JUMP ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[2]);
            break;
        }
    case 3: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "DAI  YOROKOBI JUMP ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[3]);
            break;
        }
    case 4: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "AITE  RESID ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[4] & 0x3ff);
            break;
        }
    case 5: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "AITE YOROKOBI MOTNO ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[5] & 0x3ff);
            break;
        }
    case 6: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "NEXT MOTNO ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                "%d", menu->fields.i[6] & 0x3ff);
            break;
        }
    case 7: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0,
                "TYPE ");
            switch (menu->fields.i[7]) {
            case 0:
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                    "NORMAL");
                break;
            case 1:
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style,
                    "CHRISTMAS");
                break;
            }
            break;
        }
    }
}


// FUN_00383D80
s32 FUN_00383d80(s32 column, s32 row, EvtEventWork* menu)
{
    s32 selection;
    u16 repeat;
    u16 buttons;

    FUN_00361830(menu);
    FUN_0036f900(column, row, 35, 11, 0, 1, menu, FUN_00383810, FUN_00383880);
    if (menu->state != 0x2b) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
    if (repeat & HPAD_BTN_UP) {
        selection = menu->selectedField;
        if (selection == 0) {
            menu->selectedField = 7;
        } else {
            menu->selectedField = selection - 1;
        }
    } else if (repeat & HPAD_BTN_DOWN) {
        selection = menu->selectedField;
        if (selection == 7) {
            menu->selectedField = 0;
        } else {
            menu->selectedField = selection + 1;
        }
    }

    selection = menu->selectedField;
    switch (selection) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 6: {
        s32* fields;
        s32* field;
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
    case 4:
        break;
    case 7:
        repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00384060
u32 FUN_00384060(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "DEBUG MENU");
    return 2;
}


// FUN_003840D0
void FUN_003840d0(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    u32 style;
    f32 depth;

    style = 0;
    FUN_00361830(menu);
    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "COMU LV ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style, "%d", menu->fields.i[0]);
            break;
        }
    case 1: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "COUNTER NO");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style, "%d", menu->fields.i[0]);
            break;
        }
    case 2: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "COUNTER VALUE");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style, "%d", menu->fields.i[0]);
            break;
        }
    case 3: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "CONDITION");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x18) * 0xc, scaledY, depth, style, "KAZE", menu->fields.i[0]);
            break;
        }
    }
    return;
}


// FUN_00384370
int FUN_00384370(s32 column, s32 row, EvtEventWork* menu)
{
    s32 result;
    s32 selected;

    FUN_00361830(menu);
    FUN_0036f900(column, row, 0x1e, 9, 0, 1, menu, (code *)&FUN_00384060, (code *)&FUN_003840d0);
    result = menu->state;
    if (result != 0x2c) {
        result = 0;
    }
    else {
        if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x1000) != 0) {
            selected = menu->selectedField;
            if (selected == 0) {
                menu->selectedField = 3;
            }
            else {
                menu->selectedField = selected - 1;
            }
        }
        else {
            if ((gPads[HPAD_PORT_1].btn[0].justReleased & 0x4000) != 0) {
                selected = menu->selectedField;
                if (selected == 3) {
                    menu->selectedField = 0;
                }
                else {
                    menu->selectedField = selected + 1;
                }
            }
        }
        if ((gPads[HPAD_PORT_1].btn[0].justPressed & 0x40) != 0) {
            result = 1;
        }
        else {
            result = -(u32)((gPads[HPAD_PORT_1].btn[0].justPressed & 0x20) != 0);
        }
    }
    return result;
}


// FUN_003844B0
u32 FUN_003844b0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "CARD EFFECT MENU");
    return 2;
}


/* measured: FUN_00384520 nd 42 -> 0 with opt_lifetimes on */
#pragma push
#pragma opt_lifetimes on
// FUN_00384520
void FUN_00384520(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    u32 style = 0;
    s32 y;
    f32 depth;
    const char* names[4] = {"KAIKIN", "LVUP", "REVERSE", "HAMETU"};

    FUN_00361830(menu);
    if (menu->selectedField == index)
    {
        style = 4;
    }
    switch (index)
    {
    case 0:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "TYPE ");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%s", names[menu->fields.i[0]]);
        break;
    case 1:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SHUZINKOU RESID");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[1] & 0x3ff); /* low 10 bits of the packed id|kind word are the resource id */
        break;
    case 2:
        if (menu->fields.i[0] == 0)
        {
            y = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, y, depth, 0, "COMU ID");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[2]);
        }
        break;
    }
}
#pragma pop
#pragma opt_lifetimes reset


// FUN_00384780
s32 FUN_00384780(s32 column, s32 row, EvtEventWork* menu)
{
    s32 lastField = 1;
    s32 value;
    s32 selection;
    u16 repeat;
    u16 buttons;

    FUN_00361830(menu);
    FUN_0036f900(column, row, 30, 6, 0, 1, menu, FUN_003844b0, FUN_00384520);
    if (menu->state != 0x2d) {
        return 0;
    }

    if (menu->fields.i[0] == 0) {
        lastField = 2;
    }
    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[0]++;
            menu->fields.i[1] = 0;
            menu->fields.i[2] = 0;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    case 2:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[2]++;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_003849E0
u32 FUN_003849e0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "ASIOTO MENU");
    return 2;
}


// FUN_00384A50
void FUN_00384a50(s32 column, s32 row, s32 index, EvtEventWork* menu)
{
    u32 style;
    f32 depth;

    style = 0;
    FUN_00361830(menu);
    if (menu->selectedField == index) {
        style = 4;
    }
    switch (index) {
    case 0: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "ASIOTO USE ");
            if (menu->fields.i[8] == 0) {
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "FALSE");
            }
            else {
                depth = FUN_0038a220(menu->menuArg);
                evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "TRUE");
            }
            break;
        }
    case 1: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "ASIOTO CHNO ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "%d", menu->fields.i[9]);
            break;
        }
    case 2: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "ASIOTO KANKAKU ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "%d", menu->fields.i[10]);
            break;
        }
    case 3: {
            s32 scaledY;
            scaledY = row * 0xc;
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText(column * 0xc, scaledY, depth, 0, "ASIOTO WAIT ");
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x14) * 0xc, scaledY, depth, style, "%d", menu->fields.i[11]);
            break;
        }
    }
    return;
}


static u8 sFootstepPreset;

// FUN_00384D30
s32 FUN_00384d30(s32 column, s32 row, EvtEventWork* menu)
{
    EvtChildNode* child;
    u16 buttons;

    child = FUN_00361830(menu);
    FUN_0036f900(column, row, 30, 6, 0, 1, menu, FUN_003849e0, FUN_00384a50);
    if (menu->state != 0x2e) {
        return 0;
    }
    if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) {
        if (menu->selectedField == 0) {
            menu->selectedField = 3;
        } else {
            menu->selectedField--;
        }
    } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) {
        if (menu->selectedField == 3) {
            menu->selectedField = 0;
        } else {
            menu->selectedField++;
        }
    }
    if (gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_TRIANGLE) {
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            sFootstepPreset++;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
            if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) ||
                (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT)) {
                menu->fields.i[8] = menu->fields.i[8] == 0;
            }
            break;
        case 1: {
            s32 value;
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                menu->fields.i[9]++;
            }
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
        case 2: {
            s32 value;
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                menu->fields.i[10]++;
            }
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
        case 3: {
            s32 value;
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
                menu->fields.i[11]++;
            }
            if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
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
    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        switch (menu->node->kind) {
        case 1:
        case 0x30:
            switch (child->payload.op.operation) {
            case 1:
                menu->selectedField = 6;
                break;
            case 4:
                menu->selectedField = 3;
                break;
            }
            break;
        }
        return 1;
    }
    if (buttons & HPAD_BTN_CIRCLE) {
        switch (menu->node->kind) {
        case 1:
        case 0x30:
            switch (child->payload.op.operation) {
            case 1:
                menu->selectedField = 6;
                break;
            case 4:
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
u32 FUN_003851f0(s32 column, s32 row, EvtEventWork* menu)
{
    f32 depth;
    depth = FUN_0038a220(menu->menuArg);
    evtMenuDrawText(column * 12, row * 12, depth, 0, "SPU SE MENU");
    return 2;
}


/* measured: FUN_00385260 nd 63 -> 0 with opt_lifetimes on */
#pragma push
#pragma opt_lifetimes on
// FUN_00385260
void FUN_00385260(s32 column, s32 row, u32 index, EvtEventWork* menu)
{
    u32 style = 0;
    s32 y;
    s32 choice;
    f32 depth;
    const char* choices[2] = {"BSE", "COMSE"};

    FUN_00361830(menu);
    if (menu->selectedField == index)
    {
        style = 4;
    }
    switch (index)
    {
    case 0:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SPUSE TYPE ");
        choice = menu->fields.i[0];
        if (choice < 2)
        {
            depth = FUN_0038a220(menu->menuArg);
            evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%s", choices[choice]);
        }
        break;
    case 1:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "CHNO ");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[1]);
        break;
    case 2:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SET NUMBER ");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[2]);
        break;
    case 3:
        y = row * 0xc;
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText(column * 0xc, y, depth, 0, "SEQ NUMBER ");
        depth = FUN_0038a220(menu->menuArg);
        evtMenuDrawText((column + 0x14) * 0xc, y, depth, style, "%d", menu->fields.i[3]);
        break;
    }
}
#pragma pop
#pragma opt_lifetimes reset


// FUN_00385520
s32 FUN_00385520(s32 column, s32 row, EvtEventWork* menu)
{
    s32 selection;
    u16 repeat;
    u16 buttons;

    FUN_00361830(menu);
    FUN_0036f900(column, row, 30, 6, 0, 1, menu, FUN_003851f0, FUN_00385260);
    if (menu->state != 0x2f) {
        return 0;
    }

    repeat = gPads[HPAD_PORT_1].btn[0].justReleased;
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
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[0]++;
        } else if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[0]--;
        }
        if (menu->fields.i[0] >= 2) {
            menu->fields.i[0] = 0;
        } else if (menu->fields.i[0] < 0) {
            menu->fields.i[0] = 1;
        }
        break;
    case 1:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[1]++;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[1]--;
        }
        if (menu->fields.i[1] >= 2) {
            menu->fields.i[1] = 0;
        } else if (menu->fields.i[1] < 0) {
            menu->fields.i[1] = 1;
        }
        break;
    case 2:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[2]++;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[2]--;
        }
        if (menu->fields.i[2] >= 5) {
            menu->fields.i[2] = 0;
        } else if (menu->fields.i[2] < 0) {
            menu->fields.i[2] = 4;
        }
        break;
    case 3:
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_RIGHT) {
            menu->fields.i[3]++;
        }
        if (gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_LEFT) {
            menu->fields.i[3]--;
        }
        if (menu->fields.i[3] >= 128) {
            menu->fields.i[3] = 0;
        } else if (menu->fields.i[3] < 0) {
            menu->fields.i[3] = 127;
        }
        break;
    }

    buttons = gPads[HPAD_PORT_1].btn[0].justPressed;
    if (buttons & HPAD_BTN_CROSS) {
        return 1;
    }
    return -(s32)((buttons & HPAD_BTN_CIRCLE) != 0);
}


// FUN_00385860
u32 FUN_00385860(s32 menuId, u32 menuArg, u32 column, u32 row, EvtEventWork* menu)
{
    u32 result;
    code *entry;

    entry = &DAT_006a0270[menuId];
    if (*entry == 0) {
        result = 0;
    }
    else {
        menu->menuId = menuId;
        menu->menuArg = menuArg;
        result = (*entry)(column, row, menu);
    }
    return result;
}
/* measured: retail forms the slot address base first (nd 2 -> 0, same 204 bytes). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003858C0
void FUN_003858c0(EvtEventWork* work)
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
    work->slots.resourceHandles[i] =
        FUN_001005b0(2.0f,work->slots.parentWindow,desc.position,&desc,desc.color.word);
    resource = (u32 *)H_Cursor_GetShouldDraw(work->slots.resourceHandles[i]);
    *resource = 0;
  }
  return;
}
#pragma pop


// FUN_00385990
void FUN_00385990(EvtEventWork* work, s32 x, s32 y, s32 width, u32 height, f32 z)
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

  handle = work->slots.resourceHandles[index];
  if (handle != 0) {
    slot = (u32 *)H_Cursor_GetShouldDraw(handle);
    *slot = 1;

    if (work->menuId != 0xb) {
      pos.x = (f32)x;
      pos.y = (f32)y;
      FUN_00100710(handle,pos);
      FUN_00100770(handle,z);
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
void FUN_00385b20(EvtEventWork* menu)
{
    u32* slot;
    s32 i;
    u32* handle;

    menu->slots.slotCount = 0;
    for (i = 0; i < 7; i++) {
        handle = &menu->slots.resourceHandles[i];
        if (*handle != 0) {
            slot = (u32*)H_Cursor_GetShouldDraw(*handle);
            *slot = 0;
        }
    }
}


// FUN_00385b90


void FUN_00385b90(void)



{

  return;

}


// FUN_00385BA0


void FUN_00385ba0(void* value)



{
  printf("this is new menu func lid=%d\n",0);

  return;

}


// FUN_00385BD0
u32 FUN_00385bd0(EvtEventWork* menu, KwlnTask* parentWindow)
{
    static const KWindowEntryDescriptor descriptors[5] = {
        {"X", 3, NULL, 0, -1024, 1024, 0, FUN_00385ba0},
        {"Y", 3, NULL, 0, -1024, 1024, 0, FUN_00385ba0},
        {"BUPNO", 3, NULL, 0, 0, 100, 0, NULL},
        {"FUKU", 3, NULL, 0, 0, 15, 1, NULL},
        {"HYOUJOU", 3, NULL, 0, 0, 100, 0, NULL},
    };
    u32 value;
    u32* field;
    u32 window;
    window = FUN_001a3ae0(parentWindow, 0x10, 0x40);
    FUN_001a3dc0(window, descriptors, 5);
    func_001a3bf0(window, 1);
    value = menu->fields.i[0];
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value;
    value = menu->fields.i[1];
    field = (u32*)FUN_001a41b0(window, 1);
    *field = value;
    value = menu->fields.i[2];
    field = (u32*)FUN_001a41b0(window, 2);
    *field = value;
    value = menu->fields.i[3];
    field = (u32*)FUN_001a41b0(window, 3);
    *field = value;
    value = menu->fields.i[4];
    field = (u32*)FUN_001a41b0(window, 4);
    *field = value;
    menu->value16c = 0;
    return window;
}


// FUN_00385CD0
u32 FUN_00385cd0(EvtEventWork* menu)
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
    u32 window;
    int intValue;
    u32* floatField;
    int* intField;
    float unused;
    float value;
    window = FUN_001a3ae0(menu->slots.parentWindow, 200, 0x140);
    FUN_001a3dc0(window, descriptors, 8);
    func_001a3bf0(window, 1);
    value = menu->fields.f[0];
    floatField = (u32*)func_001a42f0(window, 0);
    *(float *)floatField = value;
    value = menu->fields.f[1];
    floatField = (u32*)func_001a42f0(window, 1);
    *(float *)floatField = value;
    value = menu->fields.f[2];
    floatField = (u32*)func_001a42f0(window, 2);
    *(float *)floatField = value;
    value = menu->fields.f[3];
    floatField = (u32*)func_001a42f0(window, 3);
    *(float *)floatField = value;
    value = menu->fields.f[4];
    floatField = (u32*)func_001a42f0(window, 4);
    *(float *)floatField = value;
    value = menu->fields.f[5];
    floatField = (u32*)func_001a42f0(window, 5);
    *(float *)floatField = value;
    intValue = (int)menu->fields.f[6];
    intField = (int*)FUN_001a41b0(window, 6);
    *intField = intValue;
    intValue = (int)menu->fields.f[7];
    intField = (int*)FUN_001a41b0(window, 7);
    *intField = intValue;
    return window;
}


// FUN_00385E20
u32 FUN_00385e20(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[4] = {
        {"FIELD MAJOR NO", 3, NULL, 1, 0, 255, 0, NULL},
        {"FIELD MINOR NO", 3, NULL, 0, 0, 255, 0, NULL},
        {"FBN         NO", 3, NULL, 0, 0, 255, 0, NULL},
        {"ENV         NO", 3, NULL, 0, 0, 10000, 0, NULL},
    };
    u32 value;
    u32* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xf0, 0x80);
    FUN_001a3dc0(window, descriptors, 4);
    func_001a3bf0(window, 1);
    value = menu->fields.i[0];
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value;
    value = menu->fields.i[1];
    field = (u32*)FUN_001a41b0(window, 1);
    *field = value;
    value = menu->fields.i[2];
    field = (u32*)FUN_001a41b0(window, 2);
    *field = value;
    value = menu->fields.i[3];
    field = (u32*)FUN_001a41b0(window, 3);
    *field = value;
    return window;
}


// FUN_00385F00
u32 FUN_00385f00(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[1] = {
        {"PC CONTROL?", 2, NULL, 0, 0, 1, 0, NULL},
    };
    int value;
    int* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xf0, 0x80);
    FUN_001a3dc0(window, descriptors, 1);
    func_001a3bf0(window, 1);
    value = menu->sceneInfo.unk_44;
    field = (int*)FUN_001a41b0(window, 0);
    *field = (int)value;
    return window;
}


// FUN_00385F90
u32 FUN_00385f90(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[3] = {
        {"BANK   NO", 3, NULL, 1, 0, 16, 0, NULL},
        {"EFFECT NO", 3, NULL, 1, 0, 8, 0, NULL},
        {"DRAW  2D?", 2, NULL, 0, 0, 1, 0, NULL},
    };
    u32 value;
    u32* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xaa, 300);
    FUN_001a3dc0(window, descriptors, 3);
    func_001a3bf0(window, 1);
    menu->value16c = 6;
    value = menu->fields.i[0];
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value;
    value = menu->fields.i[1];
    field = (u32*)FUN_001a41b0(window, 1);
    *field = value;
    value = menu->fields.i[2];
    field = (u32*)FUN_001a41b0(window, 2);
    *field = value;
    return window;
}


// FUN_00386060
u32 FUN_00386060(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[2] = {
        {"BANK   NO", 3, NULL, 1, 0, 16, 0, NULL},
        {"LENGTH ", 3, NULL, 1, 0, 5000, 0, NULL},
    };
    u32 value;
    u32* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xaa, 300);
    FUN_001a3dc0(window, descriptors, 2);
    func_001a3bf0(window, 1);
    menu->value16c = 7;
    value = menu->fields.i[0];
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value;
    value = menu->fields.i[1];
    field = (u32*)FUN_001a41b0(window, 1);
    *field = value;
    return window;
}


// FUN_00386110
void FUN_00386110(RwV3d** outPosition, RwV3d** outTarget)
{
    *outPosition = &DAT_009588a0;
    *outTarget = &DAT_00958890;
    return;
}


// FUN_00386130
u32 FUN_00386130(EvtEventWork* menu, const RwV3d* position, const RwV3d* target)
{
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xaa, 300);
    FUN_001a3dc0(window, DAT_006a06b0, 1);
    func_001a3bf0(window, 1);
    menu->value16c = 8;
    DAT_009588a0 = *position;
    DAT_00958890 = *target;
    return window;
}


// FUN_00386210
void FUN_00386210(RwV3d** outPosition, RwV3d** outTarget)
{
    *outPosition = &DAT_009588a0;
    *outTarget = &DAT_00958890;
    return;
}


// FUN_00386230
u32 FUN_00386230(EvtEventWork* menu, const RwV3d* position, const RwV3d* target)
{
    u32 window;

    window = FUN_001a3ae0(menu->slots.parentWindow, 0xaa, 300);
    FUN_001a3dc0(window, DAT_006a06d0, 1);
    func_001a3bf0(window, 1);
    menu->value16c = 0xc;
    DAT_009588a0 = *position;
    DAT_00958890 = *target;
    return window;
}


// FUN_00386310
u32 FUN_00386310(EvtEventWork* menu)
{
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0x10, 0x60);
    FUN_001a3dc0(window, DAT_006a06f0, 1);
    func_001a3bf0(window, 1);
    menu->value16c = 9;
    return window;
}


// FUN_00386390
void FUN_00386390(u16** outTable, s32** outFirst, u32** outSecond, s32** outValue)
{
    *outTable = sResPickIds;
    *outFirst = &sResPickCount;
    *outSecond = &sResPickSelected;
    *outValue = sResPickValueField;
    return;
}


// FUN_003863C0
s32 FUN_003863c0(void)
{
    s32 result;
    s32 i;

    result = -1;
    for (i = 0; i < 2; i++) {
        if (func_001a4510(sResPickWindow) == i) {
            result = i;
            break;
        }
    }
    return result;
}
/* W414: loop-local declaration-order probes left nd18 unchanged. */
/* measured: FUN_00386430 nd 116 -> 0 (retail hoists the table address and the loop bound out of the loops) */
#pragma push
#pragma opt_loop_invariants on
// FUN_00386430
u32 FUN_00386430(EvtEventWork* menu, u16 selectedId, u32 value)
{
    u32 window;
    u32* field;
    Resrc* res;
    s32 i;

    window = FUN_001a3ae0(menu->slots.parentWindow, 0x10, 0x60);
    sResPickWindow = window;
    FUN_001a3dc0(window, DAT_006a0730, 2);
    func_001a3bf0(window, 1);
    menu->value16c = 10;
    sResPickValueField = func_001a41b0(window, 0);
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value;
    sResPickCount = 0;
    res = MT_Scene_GetResListHead(3);
    while (res != NULL) {
        if (sResPickCount >= 0x1e) {
            break;
        }
        sResPickIds[sResPickCount] = res->resTypeId;
        sResPickCount++;
        res = res->next;
    }
    res = MT_Scene_GetResListHead(1);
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
u32 FUN_003865f0(EvtEventWork* menu)
{
    static const KWindowEntryDescriptor descriptors[1] = {
        {"USE COUNTER NO", 3, NULL, 0, 0, 8, 0, NULL},
    };
    s32 value;
    int* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xf0, 0x80);
    FUN_001a3dc0(window, descriptors, 1);
    func_001a3bf0(window, 1);
    menu->value16c = 0xb;
    value = menu->sceneInfo.unk_45;
    field = (int*)FUN_001a41b0(window, 0);
    *field = value;
    return window;
}


// FUN_00386680
u32 FUN_00386680(EvtEventWork* menu, u32 value0, u32 value1, u32 value2, u32 value3)
{
    static const KWindowEntryDescriptor descriptors[4] = {
        {"ZIKAN    ", 3, NULL, 0, 0, 3000, 0, NULL},
        {"TUYOSA   ", 3, NULL, 0, 0, 255, 0, NULL},
        {"ON ZIKAN ", 3, NULL, 0, 0, 1000, 0, NULL},
        {"OFF ZIKAN", 3, NULL, 0, 0, 1000, 0, NULL},
    };
    u32* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xbe, 0x100);
    FUN_001a3dc0(window, descriptors, 4);
    func_001a3bf0(window, 1);
    menu->value16c = 0xd;
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value0;
    field = (u32*)FUN_001a41b0(window, 1);
    *field = value1;
    field = (u32*)FUN_001a41b0(window, 2);
    *field = value2;
    field = (u32*)FUN_001a41b0(window, 3);
    *field = value3;
    return window;
}


// FUN_00386780
u32 FUN_00386780(EvtEventWork* menu, u32 value0, u32 value1, u32 value2)
{
    static const KWindowEntryDescriptor descriptors[3] = {
        {"LENGTH       ", 3, NULL, 0, 0, 3000, 0, NULL},
        {"ALPHA        ", 3, NULL, 0, 0, 255, 0, NULL},
        {"TOKUSHU ALPHA", 2, NULL, 0, 0, 1, 0, NULL},
    };
    u32* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xbe, 0x100);
    FUN_001a3dc0(window, descriptors, 3);
    func_001a3bf0(window, 1);
    menu->value16c = 0xe;
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value0;
    field = (u32*)FUN_001a41b0(window, 1);
    *field = value1;
    field = (u32*)FUN_001a41b0(window, 2);
    *field = value2;
    return window;
}


// FUN_00386860
u32 FUN_00386860(EvtEventWork* menu, u32 value0, u32 value1, u32 value2)
{
    static const KWindowEntryDescriptor descriptors[3] = {
        {"BANKNO   ", 3, NULL, 0, 0, 16, 0, NULL},
        {"LENGTH   ", 3, NULL, 0, 0, 3000, 0, NULL},
        {"ALPHA    ", 3, NULL, 0, 0, 255, 0, NULL},
    };
    u32* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xbe, 0x100);
    FUN_001a3dc0(window, descriptors, 3);
    func_001a3bf0(window, 1);
    menu->value16c = 0xf;
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value0;
    field = (u32*)FUN_001a41b0(window, 1);
    *field = value1;
    field = (u32*)FUN_001a41b0(window, 2);
    *field = value2;
    return window;
}


// FUN_00386940
u32 FUN_00386940(EvtEventWork* menu, int value0, f32 value1)
{
    static const KWindowEntryDescriptor descriptors[2] = {
        {"LENGTH   ", 3, NULL, 0, 0, 3000, 0, NULL},
        {"SCALE VAL", 4, NULL, 0, 0, 100, 0, NULL},
    };
    u32* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xbe, 0x100);
    FUN_001a3dc0(window, descriptors, 2);
    func_001a3bf0(window, 1);
    menu->value16c = 0x10;
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value0;
    field = (u32*)func_001a42f0(window, 1);
    *(f32*)field = value1;
    return window;
}


// FUN_00386A00
u32 FUN_00386a00(EvtEventWork* menu, u32 value0)
{
    static const KWindowEntryDescriptor descriptors[1] = {
        {"EVENT SPUFILE LOAD", 2, NULL, 0, 0, 1, 0, NULL},
    };
    u32* field;
    u32 window;
    window = FUN_001a3ae0(menu->slots.parentWindow, 0xbe, 0x100);
    FUN_001a3dc0(window, descriptors, 1);
    func_001a3bf0(window, 1);
    menu->value16c = 0x11;
    field = (u32*)FUN_001a41b0(window, 0);
    *field = value0;
    return window;
}


// FUN_00386AA0
void evtMenuClearSlots(void)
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

