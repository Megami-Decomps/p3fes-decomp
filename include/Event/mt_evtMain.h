#ifndef EVENT_MT_EVTMAIN_H
#define EVENT_MT_EVTMAIN_H

#include "Utils.h"
#include "Event/mt_evtNode.h"
u32 FUN_0036d320(EvtEventWork* work);

/* A menu page handler: the page dispatcher in FUN_0036d5f0 calls the one of the entry's page with the result of drawing the page, the
 * previous page id and the menu work, and acts on its result (-1 forces the menu closed, 1 leaves it). One slot type for the 48 slots of
 * the table at 0x0069de40; the handlers declared below take (s32, s16, menu) (three read the second argument as a full word:
 * FUN_00368f20, FUN_00369320, FUN_0036be60). */
typedef s32 (*EvtMenuPageHandler)(s32 result, s16 prev, EvtEventWork* menu);
extern EvtMenuPageHandler gEvtMenuPageHandlers[0x30];
int FUN_00361fe0(const char* name, EvtEventWork* work);
u32 func_0036f4c0(void);
void FUN_00361980(EvtEventWork* work);
void FUN_00362100(s32 value, EvtEventWork* work);
void FUN_00362110(EvtChildNode* child);
void FUN_00365cd0(u32 frame, EvtEventWork* work);
void FUN_003663f0(u32 start, EvtEventWork* work);
s32 FUN_003674b0(s32 mode, s16 key, EvtEventWork* menu);
s32 FUN_00368d70(s32 task, s16 arg, EvtEventWork* work);
s32 FUN_00368f20(s32 mode, s32 key, EvtEventWork* menu);
s32 FUN_00369320(s32 mode, s32 key, EvtEventWork* menu);
s32 FUN_003698a0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00369a20(s32 key, s16 arg, EvtEventWork* menu);
s32 FUN_0036be60(s32 mode, s32 key, EvtEventWork* menu);
u32 FUN_0036da10(EvtEventWork* work);
void* FUN_0036db20(KwlnTask* task);
u32 FUN_0036e2f0(KwlnTask* task);
void FUN_0036efb0(void);
void evtMainSetFlag(int enabled);
void FUN_0036f4d0(void);
void FUN_003628f0(EvtEventWork* unused);
void* FUN_0036d5f0(KwlnTask* task);
EvtChildNode* FUN_003646d0(u32 frame, EvtNode* node);
EvtChildNode* FUN_00364b10(u32 frame, EvtNode* node);
void FUN_00364e40(u32 frame, EvtEventWork* work, EvtNode* node);
void FUN_003650c0(u32 frame, EvtEventWork* work, EvtNode* node);
EvtChildNode* FUN_003655f0(u32 frame, EvtNode* node, EvtEventWork* unused);
void FUN_00363030(EvtNode* node, EvtChildNode* child, s32 frame, EvtEventWork* work);
void FUN_00365f80(u32 frame, EvtEventWork* work);
void FUN_00366ac0(u32 frame, EvtEventWork* work);
void FUN_0036d030(EvtEventWork* work);
void FUN_00362120(s32 mode, s32 frame, EvtEventWork* work);
EvtChildNode* FUN_00362290(EvtEventWork* work);
EvtChildNode* FUN_00362310(EvtEventWork* work);
KwlnTask* func_0036f3b0(KwlnTask* parent, KwlnTask* eventTask);
void FUN_00361890(EvtNode* node, EvtChildNode* child);
EvtNode* FUN_00361ca0(s32 kind, EvtEventWork* work);
s32 func_00361ee0(s32 kind, EvtEventWork* work);
s32 func_00361f20(EvtEventWork* work);
s32 func_00361f60(s32 mode, EvtEventWork* work);
void FUN_00362390(EvtEventWork* work);
void FUN_00362f20(EvtEventWork* work);
void FUN_00362fa0(EvtEventWork* work);
void FUN_00362ff0(EvtEventWork* work);
void FUN_003638e0(EvtNode* node, EvtChildNode* next, EvtChildNode* active, s32 frame, EvtEventWork* work);
EvtChildNode* FUN_00364470(u32 frame, EvtNode* node);
EvtChildNode* FUN_003645c0(u32 frame, EvtNode* node);
void FUN_003648e0(EvtEventWork* work, u32 frame, EvtNode* node);
void FUN_00364a30(u32 frame, EvtNode* node);
void FUN_00365250(u32 frame, EvtEventWork* work, EvtNode* node);
void FUN_00365360(u32 frame, EvtEventWork* work, EvtNode* node);
void FUN_00365430(s32 frame, EvtEventWork* work);
void FUN_003657e0(s32 frame, EvtEventWork* work);
void FUN_00365a40(u32 frame, EvtEventWork* work);
void FUN_00365b70(u32 frame, EvtEventWork* work);
void FUN_00366330(u32 frame, EvtEventWork* work);
s32 FUN_003670f0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00367190(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00367440(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00367a20(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00367cb0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00367d70(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00367e00(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00367ec0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368020(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_003680e0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_003682f0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_003683a0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368440(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_003684d0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_003685c0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368680(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368710(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_003687b0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368830(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_003688d0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_003689c0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368a30(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368b00(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368c10(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_00368cb0(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_0036be10(s32 mode, s16 arg, EvtEventWork* menu);
s32 FUN_0036cc30(s32 mode, s16 arg, EvtEventWork* menu);
u32 FUN_0036d470(EvtEventWork* work);
void* FUN_0036d500(KwlnTask* task);
void* FUN_0036e140(KwlnTask* task);
u32 FUN_0036e260(KwlnTask* task);
void* FUN_0036e690(KwlnTask* task);
void* FUN_0036ed30(KwlnTask* task);
void* FUN_0036edd0(KwlnTask* task);
void* FUN_0036ee30(KwlnTask* task);
void FUN_0036f000(EvtEventWork* work);
void FUN_0036f260(KwlnTask* task);
void FUN_0036f370(EvtEventWork* work);

u32 func_0036f480(void);

#endif