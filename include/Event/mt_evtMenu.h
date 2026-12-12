#ifndef MT_EVTMENU_H
#define MT_EVTMENU_H

#include "type.h"
#include "Event/mt_evtNode.h"
#include "Event/mt_evtMisc.h"
#include "PackedRgba.h"
#include "Kernel/Kwln/kwlnTask.h"

// Selected child node of the node being edited (mt_evtMain.c).
EvtChildNode* evtMenuGetSelectedChild(EvtEventWork* menu);
// Menu stack push / pop.
void evtMenuPushPage(u32 menuId, u16 column, u16 row, EvtEventWork* menu);
s32 evtMenuPopPage(EvtEventWork* menu);

// Debug-menu helpers defined in mt_evtMisc.c.
void evtChildTemplateCopy(EvtNode* node);
void evtChildTemplatePaste(EvtEventWork* work, EvtNode* node);
void evtChildEnsurePathBlock(EvtChildNode* child);
                // resource mode of the event work
     // select resource mode 0/1
float evtMenuLayerDepth(s32 layer);                       // text depth of a menu layer
void evtMenuDrawText(s32 x, s32 y, f32 depth, s32 style, const char* format, ...);

 // toggle the resource mode when the scene has a resource manager

// Defined in mt_evtMain.c (node list, menu value-commit handlers).
void evtMenuFlyCameraStep(EvtEventWork* unused);
EvtChildNode* evtNodeCreateChild(EvtNode* node, s32 start, EvtEventWork* work);
s32 evtMenuRotChangeCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuConditionCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);

// Defined in mt_evtMenu.c (menu page handlers and window helpers).
s32 evtMenuGetSelectedOffsetPart(EvtEventWork* menu);
u32 evtMenuMotionChangeDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuMessageDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuConditionDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuFloatValueDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuFloatValueDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
u32 evtMenuFloatValuePage(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuIntValueDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuIntValueDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
u32 evtMenuIntValuePage(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuFrameValueDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuFrameValuePage(s32 column, s32 row, EvtEventWork* menu);
void evtMenuFrameValueDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuNodeListDrawRow(s32 column, s32 row, s32 index, EvtEventWork* work);
u32 evtMenuChoicePage(int column, int row, EvtEventWork *menu);
u32 evtMenuProjectPage(int column, int row, EvtEventWork *menu);
u32 evtMenuPosChangeDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuPosChangeDrawRow(s32 column, s32 row, s32 index, EvtEventWork* work);
u32 evtMenuPosChangePage(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuControlCameraDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuControlCameraDrawRow(s32 column, s32 row, s32 index, EvtEventWork* work);
u32 evtMenuRotChangeDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuDirectMoveDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuBezierEditDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuIconDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuKomaDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuKubiDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuKubiDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 evtMenuRandomJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuCustomEventDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuCustomEventDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
int evtMenuCustomEventPage(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuCondJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuAttachModelDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuComuLvRandomJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuParamUpDownDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuCountJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuHolidayJumpDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuFunctionCurveDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuPresentReceiveDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuPresentReceiveDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 evtMenuFieldObjAnimDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuPresentGiveDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuPresentGiveDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 evtMenuDebugDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuDebugDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
int evtMenuDebugPage(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuCardEffectDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuFootstepDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuFootstepDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 evtMenuSpuSeDrawTitle(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuRunPage(s32 menuId, u32 layer, u32 column, u32 row, EvtEventWork* menu);
void evtMenuHidePanels(EvtEventWork* menu);
KwlnTask* evtMenuOpenBustupWindow(EvtEventWork* menu, KwlnTask* parentWindow);
KwlnTask* evtMenuOpenLightWindow(EvtEventWork* menu);
KwlnTask* evtMenuOpenFieldNoWindow(EvtEventWork* menu);
KwlnTask* evtMenuOpenPcControlWindow(EvtEventWork* menu);
KwlnTask* evtMenuOpenEffectCreateWindow(EvtEventWork* menu);
KwlnTask* evtMenuOpenEffectMoveWindow(EvtEventWork* menu);
KwlnTask* evtMenuOpenMovePosWindow(EvtEventWork* menu, const RwV3d* position, const RwV3d* target);
KwlnTask* evtMenuOpenKubiRotWindow(EvtEventWork* menu, const RwV3d* position, const RwV3d* target);
KwlnTask* evtMenuOpenCameraMoveWindow(EvtEventWork* menu);
KwlnTask* evtMenuOpenUseCounterWindow(EvtEventWork* menu);
KwlnTask* evtMenuOpenPadActWindow(EvtEventWork* menu, u32 value0, u32 value1, u32 value2, u32 value3);
KwlnTask* evtMenuOpenUnitAlphaWindow(EvtEventWork* menu, u32 value0, u32 value1, u32 value2);
KwlnTask* evtMenuOpenEffectAlphaWindow(EvtEventWork* menu, u32 value0, u32 value1, u32 value2);
KwlnTask* evtMenuOpenUnitScaleWindow(EvtEventWork* menu, int value0, f32 value1);
KwlnTask* evtMenuOpenSpuFileWindow(EvtEventWork* menu, u32 value0);

// Defined in mt_evtMisc.c (event numbers, resource mode).
// The resource picker's table of ids, its count, the selected index and the pointer to the edit window's value slot.
void evtMenuGetUnitPickState(u16** outTable, s32** outFirst, u32** outSelected, s32** outValue);
u32 evtGetMajorNo(EvtEventWork* work);
u32 evtGetMinorNo(EvtEventWork* work);
void evtCameraSnapshotSave(EvtEventWork* work, s32 slot);
void evtRestoreDebugCameraSnapshot(EvtEventWork* work, s32 slot);

 // event free: RwFree plus per-pool accounting
void evtPoolBytesAdd(s32 pool, s32 size); // per-pool byte counter update
 // main event update state
 // event start-up state: opens the menu windows
 // first state of the main event task
 // waits for the event window task, then starts the event
void evtRequestLoad(EvtEventWork* work, u32 eventNo, u32 partNo, u32 sequenceIndex, u32 arg, void* (*nextState)(KwlnTask* task)); // starts an event with its update state
 // show/hide the scene resources of the event nodes
void evtMainRefreshResourcesPaused(EvtEventWork* work);
void evtNodeBindResource(EvtNode* node, u16 resId, Resrc* resource); // bind a node to a resource
 // allocate an event node
EvtNode* evtNodeCreateBound(u32 kind, EvtEventWork* work, u16 resId, Resrc* resource); // allocate and bind a scene resource
 // scene tick for kind 0x21 nodes
 // tick: node visibility from its show/hide children
 // tick: scale animation start
 // tick: opacity animation start
 // tick: rotation animation start
u32 evtMenuChoiceDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuChoiceDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
 // nearest child before the frame
 // frame stepping from the pad
 // per-frame node update; typed once its callees are (call sites pass (frame, work))
void evtApplySceneLightSlots(); // call sites pass the work pointer
 // NONMATCHING body keeps an int param; call sites pass the work pointer

// NONMATCHING bodies that still take their work/node pointers as ints: unprototyped, call sites pass the pointers.
void evtMainUpdateFieldObjNodes(s32 frame, EvtEventWork* work);
void evtMainUpdateWaitNodes(s32 frame, EvtEventWork* work);
void evtNodeFindChildrenAround(EvtNode* node, s32 frame, EvtChildNode** outCurrent, EvtChildNode** outNext);
void evtResourceBackupFree(EvtEventWork* work);
extern s32 gEvtAllocationPoolBytes[]; // bytes in use per event allocation pool

 // tick: placed scene resources

s32 evtMenuMotionChangeCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu); // commit handler: copy the edit page into the selected child
 // menu open handler: sets up the page for the cursor entry
 // main event task: first update
 // main event task: destroy
 // creates the main event task
void evtMenuViewerTeardownNoop(EvtEventWork* work); // ignores its argument (the body is empty); retail passes the work pointer through
 // event state: waits for the resume task
 // event state: waits for the effect to finish
 // unlink and free a child node

// Parameter block of the event menu icon primitive (FUN_001005b0); its colour is passed as one packed word.

typedef struct EvtMenuIconDesc
{
    s32 first;              // 0x00
    s32 second;             // 0x04
    s32 width;              // 0x08
    s32 height;             // 0x0c
    RwV2d position;         // 0x10: passed by value as H_Cursor_CreateTask's pos
    u32 pad_0018;          // 0x18: not written by the caller
    PackedRgba color; // 0x1c
} EvtMenuIconDesc;
void evtMenuNodeOffsetDrawRow(s32 column, s32 row, s32 page, EvtEventWork* work);
s32 evtMenuMotionChangePage(s32 column, s32 row, EvtEventWork* menu);
void evtMenuSlightTargetDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
s32 evtMenuSlightTargetPage(s32 column, s32 row, EvtEventWork* menu);
void evtMenuMessageDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 evtMenuMessagePage(s32 column, s32 row, EvtEventWork *menu);
void evtMenuConditionDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 evtMenuConditionPage(s32 column, s32 row, EvtEventWork* menu);
s32 evtMenuEditSpriteChild(EvtEventWork* menu);
u32 evtMenuSpritePage(u32 unusedColumn, u32 unusedRow, EvtEventWork* menu);
s32 evtMenuEditWindowPage(u32 unusedColumn, u32 unusedRow, EvtEventWork* menu);
void evtMenuResourcePickDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 evtMenuResourcePickPage(s32 column, s32 row, EvtEventWork* menu);
u32 evtMenuEventSelectDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuEventSelectDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuDrawChildRow(s32 column, s32 row, s32 style, EvtChildNode* child, EvtEventWork* menu);
void evtMenuChildListDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 evtMenuNameKeyboardDrawTitle(s32 column, s32 row, EvtEventWork* menu);
void evtMenuNameKeyboardDrawRow(s32 column, s32 row, u32 item, EvtEventWork* menu);
void evtMenuProjectDrawRow(s32 column, s32 row, s32 index, EvtEventWork* menu);
s32 evtMenuControlCameraPage(s32 column, s32 row, EvtEventWork* work);
void evtMenuRotChangeDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 evtMenuRotChangePage(s32 column, s32 row, EvtEventWork *work);
s32 evtMenuDirectMovePage(s32 column, s32 row, EvtEventWork* menu);
void evtMenuAppendBezierSegment(void);
void evtMenuBezierEditDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuIconDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuKomaDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuRandomJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 evtMenuRandomJumpPage(s32 column, s32 row, EvtEventWork* menu);
void evtMenuCondJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuAttachModelDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuComuLvRandomJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuParamUpDownDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuCountJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuHolidayJumpDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
void evtMenuFunctionCurveDrawRow(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 evtMenuFunctionCurvePage(s32 column, s32 row, EvtEventWork* menu);
int evtMenuPresentReceivePage(s32 column, s32 row, EvtEventWork* menu);
void evtMenuAnimParamsDrawRow(s32 column, s32 row, s32 page, EvtEventWork* work);
s32 evtMenuFieldObjAnimPage(s32 column, s32 row, EvtEventWork* menu);
s32 evtMenuFootstepPage(s32 column, s32 row, EvtEventWork* menu);
void evtMenuCreatePanels(EvtEventWork* work);
void evtMenuPlacePanel(EvtEventWork* work, s32 x, s32 y, s32 width, u32 height, f32 z);
void evtMenuWindowDebugCallback(void* value);
s32 evtMenuGetUnitPickRow(void);
void evtMenuLoadPathEditor(const EvtBezierPath* path, const RwV3d* startPosition, const RwV3d* startRotation); /* loads the path editor: path, then the stored target and origin */

/* Mode-label tables the event editor reads in both mt_evtMain (page opener, defines them) and mt_evtMenu (row drawer). */
extern const char* const gEvtCEventModeNames[];
extern const char* gEvtFieldobjModeNames[];
extern const char* gEvtFieldeffModeNames[];
extern EvtBezierPath gEvtMenuPath; // the path the event menu edits

u32 evtNodeKindHasConditionColumn(s32 kind);

#endif
