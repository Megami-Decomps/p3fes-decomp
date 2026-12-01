#ifndef MT_EVTMENU_H
#define MT_EVTMENU_H

#include "type.h"
#include "Event/mt_evtNode.h"
#include "PackedRgba.h"
#include "Kernel/Kwln/kwlnTask.h"

// Selected child node of the node being edited (mt_evtMain.c).
EvtChildNode* FUN_00361830(EvtEventWork* menu);
// Menu stack push / pop.
void FUN_0036f5f0(u32 menuId, u16 cursor, u16 page, EvtEventWork* menu);
s32 FUN_0036f640(EvtEventWork* menu);

// Running-event record behind the event task (task work data; FUN_003980e0 returns it).
typedef struct EvtEntryRecord
{
    u8 unk_00[0xc];
    u32 majorNo;    // 0x0c
    u32 minorNo;    // 0x10
    s32 param14;    // 0x14
    u8 unk_18[4];   // 0x18
    u32 word1c;     // 0x1c: the words up to 0x30 are copied into the scene source by FUN_0036db20
    u32 word20;     // 0x20
    u32 word24;     // 0x24
    u32 word28;     // 0x28
    u32 word2c;     // 0x2c
    u32 word30;     // 0x30
    u32 word34;     // 0x34: the last three go to FUN_003942f0
    u32 word38;     // 0x38
    u32 word3c;     // 0x3c
} EvtEntryRecord;
EvtEntryRecord* FUN_003980e0(KwlnTask* task);

// Debug-menu helpers defined in mt_evtMisc.c.
void FUN_00389b50(EvtNode* node);
void FUN_00389d80(EvtEventWork* work, EvtNode* node);
void FUN_0038d790(EvtChildNode* child);
                // resource mode of the event work
     // select resource mode 0/1
float FUN_0038a220(s32 layer);                       // text depth of a menu layer
void evtMenuDrawText(s32 x, s32 y, f32 depth, s32 style, const char* format, ...);

 // toggle the resource mode when the scene has a resource manager

// Defined in mt_evtMain.c (node list, menu value-commit handlers).
void FUN_003625e0(EvtEventWork* unused);
EvtChildNode* FUN_00361350(EvtNode* record, s32 start, EvtEventWork* work);
s32 FUN_00367230(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00367390(s32 mode, s16 arg, EvtEventWork* menu);

// Defined in mt_evtMenu.c (menu page handlers and window helpers).
s32 FUN_0036fa40(EvtEventWork* menu);
u32 FUN_00370230(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00371710(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00372260(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00375350(s32 column, s32 row, EvtEventWork* menu);
void FUN_003753c0(s32 column, s32 row, u32 index, EvtEventWork* menu);
u32 FUN_00375590(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_003756e0(s32 column, s32 row, EvtEventWork* menu);
void FUN_00375750(s32 column, s32 row, u32 index, EvtEventWork* menu);
u32 FUN_00375900(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00375a40(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00375d70(s32 column, s32 row, EvtEventWork* menu);
void FUN_00375ab0(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00379c30(s32 column, s32 row, s32 index, EvtEventWork* work);
u32 FUN_0037a640(int x, int y, EvtEventWork *menu);
u32 FUN_0037abd0(int x, int y, EvtEventWork *menu);
u32 FUN_0037acc0(s32 column, s32 row, EvtEventWork* menu);
void FUN_0037ad30(s32 column, s32 row, s32 index, EvtEventWork* work);
u32 FUN_0037afc0(s32 column, s32 row, EvtEventWork* work);
u32 FUN_0037b2e0(s32 column, s32 row, EvtEventWork* menu);
void FUN_0037b350(s32 column, s32 row, s32 index, EvtEventWork* work);
u32 FUN_0037ba80(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_0037c2e0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_0037d4d0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_0037df50(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_0037e3f0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_0037f050(s32 column, s32 row, EvtEventWork* menu);
void FUN_0037f0c0(s32 column, s32 row, s32 item, EvtEventWork* menu);
u32 FUN_0037f5e0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_0037ff10(s32 column, s32 row, EvtEventWork* menu);
void FUN_0037ff80(s32 column, s32 row, s32 index, EvtEventWork* menu);
int FUN_00380200(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00380310(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_003809c0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_003810a0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_003814d0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00381bf0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00382320(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_003826f0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00382c10(s32 column, s32 row, EvtEventWork* menu);
void FUN_00382c80(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 FUN_00382ec0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00383810(s32 column, s32 row, EvtEventWork* menu);
void FUN_00383880(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 FUN_00384060(s32 column, s32 row, EvtEventWork* menu);
void FUN_003840d0(s32 column, s32 row, s32 index, EvtEventWork* menu);
int FUN_00384370(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_003844b0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_003849e0(s32 column, s32 row, EvtEventWork* menu);
void FUN_00384a50(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 FUN_003851f0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00385860(s32 menuId, u32 menuArg, u32 column, u32 row, EvtEventWork* menu);
void FUN_00385b20(EvtEventWork* menu);
u32 FUN_00385bd0(EvtEventWork* menu, KwlnTask* parentWindow);
u32 FUN_00385cd0(EvtEventWork* menu);
u32 FUN_00385e20(EvtEventWork* menu);
u32 FUN_00385f00(EvtEventWork* menu);
u32 FUN_00385f90(EvtEventWork* menu);
u32 FUN_00386060(EvtEventWork* menu);
u32 FUN_00386130(EvtEventWork* menu, const RwV3d* position, const RwV3d* target);
u32 FUN_00386230(EvtEventWork* menu, const RwV3d* position, const RwV3d* target);
u32 FUN_00386310(EvtEventWork* menu);
u32 FUN_003865f0(EvtEventWork* menu);
u32 FUN_00386680(EvtEventWork* menu, u32 value0, u32 value1, u32 value2, u32 value3);
u32 FUN_00386780(EvtEventWork* menu, u32 value0, u32 value1, u32 value2);
u32 FUN_00386860(EvtEventWork* menu, u32 value0, u32 value1, u32 value2);
u32 FUN_00386940(EvtEventWork* menu, int value0, f32 value1);
u32 FUN_00386a00(EvtEventWork* menu, u32 value0);

// Defined in mt_evtMisc.c (event numbers, resource mode).
u32 FUN_00386e10(EvtEventWork* work);
u32 FUN_00386e30(EvtEventWork* work);
void FUN_0038a620(EvtEventWork* work, s32 slot);

void* FUN_00386ae0(s32 size, s32 pool); // event allocation: RwCalloc plus per-pool accounting
 // event free: RwFree plus per-pool accounting
void FUN_00386c40(s32 pool, s32 size); // per-pool byte counter update
 // main event update state
 // event start-up state: opens the menu windows
 // first state of the main event task
 // waits for the event window task, then starts the event
void FUN_00393e30(EvtEventWork* work, u32 majorNo, u32 minorNo, u32 arg3, u32 arg4, void* (*update)(KwlnTask* task)); // starts an event with its update state
 // show/hide the scene resources of the event nodes
void FUN_00362240(EvtEventWork* work);
void FUN_00361d60(EvtNode* node, u16 resId, Resrc* resource); // bind a node to a resource
 // allocate an event node
EvtNode* FUN_00361dd0(u32 kind, EvtEventWork* work, u16 resId, Resrc* resource); // allocate and bind a scene resource
 // scene tick for kind 0x21 nodes
 // tick: node visibility from its show/hide children
 // tick: scale animation start
 // tick: opacity animation start
 // tick: rotation animation start
u32 FUN_0037a4d0(s32 column, s32 row, EvtEventWork* menu);
void FUN_0037a560(s32 column, s32 row, s32 index, EvtEventWork* menu);
 // nearest child before the frame
 // frame stepping from the pad
 // per-frame node update; typed once its callees are (call sites pass (frame, work))
void FUN_0038ca80(); // call sites pass the work pointer
 // NONMATCHING body keeps an int param; call sites pass the work pointer

// NONMATCHING bodies that still take their work/node pointers as ints: unprototyped, call sites pass the pointers.
void FUN_003658b0(s32 frame, EvtEventWork* work);
void FUN_00366210(s32 frame, EvtEventWork* work);
void FUN_0038c460(EvtNode* node, s32 frame, EvtChildNode** current, EvtChildNode** search);
void FUN_00388ff0(EvtEventWork* work);
extern s32 gEvtAllocationPoolBytes[]; // bytes in use per event allocation pool

 // tick: placed scene resources

s32 FUN_00366eb0(s32 mode, s16 arg, EvtEventWork* menu); // commit handler: copy the edit page into the selected child
 // menu open handler: sets up the page for the cursor entry
 // main event task: first update
 // main event task: destroy
 // creates the main event task
void FUN_00385b90(void); // ignores its argument; retail passes the work pointer through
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
    u32 unknown18;          // 0x18: not written by the caller
    PackedRgba color; // 0x1c
} EvtMenuIconDesc;
void FUN_0036fa80(s32 column, s32 row, s32 page, EvtEventWork* work);
s32 FUN_003709d0(s32 column, s32 row, EvtEventWork* menu);
void FUN_00371350(s32 column, s32 row, s32 index, EvtEventWork* menu);
s32 FUN_003715b0(s32 column, s32 row, EvtEventWork* menu);
void FUN_00371790(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 FUN_00371dd0(s32 column, s32 row, EvtEventWork *menu);
void FUN_003722d0(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 FUN_00372790(s32 column, s32 row, EvtEventWork* menu);
s32 FUN_00372c40(EvtEventWork* menu);
u32 FUN_00373590(u32 unusedColumn, u32 unusedRow, EvtEventWork* menu);
s32 FUN_00373700(u32 unusedColumn, u32 unusedRow, EvtEventWork* menu);
void FUN_003747a0(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 FUN_00374af0(s32 column, s32 row, EvtEventWork* menu);
u32 FUN_00374c90(s32 column, s32 row, EvtEventWork* menu);
void FUN_00374d30(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_003760a0(s32 column, s32 row, s32 style, EvtChildNode* entry, EvtEventWork* menu);
void FUN_003797b0(s32 column, s32 row, s32 index, EvtEventWork* menu);
u32 FUN_0037a150(s32 column, s32 row, EvtEventWork* menu);
void FUN_0037a1e0(s32 column, s32 row, u32 item, EvtEventWork* menu);
void FUN_0037a790(s32 column, s32 row, s32 index, EvtEventWork* menu);
s32 FUN_0037b5d0(s32 column, s32 row, EvtEventWork* work);
void FUN_0037baf0(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 FUN_0037be50(s32 column, s32 row, EvtEventWork *work);
s32 FUN_0037caf0(s32 column, s32 row, EvtEventWork* menu);
void FUN_0037cfe0(void);
void FUN_0037d540(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_0037dfc0(s32 column, s32 row, u32 item, EvtEventWork* menu);
void FUN_0037e460(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_0037f650(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 FUN_0037fae0(s32 column, s32 row, EvtEventWork* menu);
void FUN_00380380(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00380a30(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00381110(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00381540(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00381c60(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00382390(s32 column, s32 row, u32 index, EvtEventWork* menu);
void FUN_00382760(s32 column, s32 row, u32 index, EvtEventWork* menu);
s32 FUN_00382840(s32 column, s32 row, EvtEventWork* menu);
int FUN_00382d60(s32 column, s32 row, EvtEventWork* menu);
void FUN_00382f30(s32 column, s32 row, s32 page, EvtEventWork* work);
s32 FUN_00383360(s32 column, s32 row, EvtEventWork* menu);
s32 FUN_00384d30(s32 column, s32 row, EvtEventWork* menu);
void FUN_003858c0(EvtEventWork* work);
void FUN_00385990(EvtEventWork* work, s32 x, s32 y, s32 width, u32 height, f32 z);
void FUN_00385ba0(void* value);
s32 FUN_003863c0(void);
void FUN_0037cf50(const EvtBezierPath* path, const RwV3d* target, const RwV3d* origin); /* loads the path editor: path, then the stored target and origin */

/* Mode-label tables the event editor reads in both mt_evtMain (page opener, defines them) and mt_evtMenu (row drawer). */
extern const char* const gEvtCEventModeNames[];
extern const char* gEvtFieldobjModeNames[];
extern const char* gEvtFieldeffModeNames[];
extern EvtBezierPath gEvtMenuPath; // the path the event menu edits

u32 FUN_0036f500(s32 kind);

#endif
