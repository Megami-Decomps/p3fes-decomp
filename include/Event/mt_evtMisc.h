#ifndef EVENT_MT_EVTMISC_H
#define EVENT_MT_EVTMISC_H

#include "Utils.h"
#include "Event/mt_evtNode.h"
u32 evtGetCutFlag(s32 index);
void FUN_0038a140(u32 kind, const EvtChildNode* child); /* copies a child into the easing clipboard */
void FUN_0038a180(s32 kind, EvtChildNode* child);       /* pastes the clipboard into a child of the same kind */
u32 FUN_0038da10(EvtChildNode* child);
u32 evtSlotTableIdle(void);
void FUN_00386e50(void);
void FUN_003897f0(EvtEventWork* work);
void FUN_00389f40(void);
ResrcMenuPayload* FUN_0038a920(EvtMenuRow* rows, ResrcMenuPayload* res, s32 index);
void FUN_0038af70(EvtMenuRow* row);
void FUN_0038b2c0(const EvtMenuRow* row, const RwRGBAReal* ambient, const RwRGBAReal* directional, const RwV3d* angles, s32 mode);
void sceneLightSlotsReset(void);
u32 evtGetCutFlagCommand(void);
void FUN_003890e0(EvtEventWork* work);
void FUN_0038a7c0(RwV3d* atOut, RwV3d* rightOut);
void FUN_0038d720(EvtEventWork *work);
u32 FUN_0038a0b0(EvtEventWork* work);
void* evtAllocPooled(s32 size, s32 pool); // event allocation: RwCalloc plus per-pool accounting
void evtFreePooled(void* ptr, s32 pool, s32 size);
s32 evtPickWeightedIndex(s32 count, const s32* weights);
void FUN_0038c830(EvtEventWork* work, s32 frame);
/* The event number the editor has selected, printed as E%3d_%03d; retail keeps it in small data (initially 500 and 1). */
extern s16 gEvtMajorNo;
extern s16 gEvtMinorNo;

void evtSetMajorNo(EvtEventWork* work, u32 majorNo);
void evtSetMinorNo(EvtEventWork* work, u32 minorNo);
void FUN_0038a0c0(EvtEventWork* work, s32 mode);
void FUN_0038a6c0(EvtEventWork* work);
void FUN_0038a730(EvtEventWork* work);

typedef struct EvtLightBurst EvtLightBurst;
EvtLightBurst* FUN_0038ab00(s32 mode, u16 resId);

void evtSetCutFlag(s32 index, s32 value);

#endif