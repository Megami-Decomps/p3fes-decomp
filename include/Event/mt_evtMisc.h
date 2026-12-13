#ifndef EVENT_MT_EVTMISC_H
#define EVENT_MT_EVTMISC_H

#include "Utils.h"
#include "Event/mt_evtNode.h"
u32 evtGetCutFlag(s32 index);
void evtCopyChildToClipboard(u32 kind, const EvtChildNode* child); /* copies a child into the easing clipboard */
void evtPasteControlCameraClipboard(s32 kind, EvtChildNode* child);       /* pastes the clipboard into a child of the same kind */
u32 evtChildHasPathBlock(EvtChildNode* child);
u32 evtPoolByteCountsZeroExceptWorkAndPm(void);
void evtDrawType08ResourceAxes(void);
void evtResourceBackupRestore(EvtEventWork* work);
void evtChildTemplateFree(void);
ResrcMenuPayload* evtLightBurstSaveRow(EvtMenuRow* rows, ResrcMenuPayload* res, s32 index);
void evtLightBurstRestoreRow(EvtMenuRow* row);
void evtLightBurstApplyRow(const EvtMenuRow* row, const RwRGBAReal* ambient, const RwRGBAReal* directional, const RwV3d* angles, s32 mode);
void sceneLightSlotsReset(void);
void sceneLightSlotSet(s32 slotIndex, s32 mode, Resrc* resource, f32* secondColor,
                       f32* angles, f32* firstColor);
u32 evtGetCutFlagCommand(void);
void evtResourceBackupSave(EvtEventWork* work);
void evtGetCameraFlatAxes(RwV3d* atOut, RwV3d* rightOut);
void evtResetQueuedSoundCount(EvtEventWork *work);
u32 evtGetCameraMode(EvtEventWork* work);
void* evtAllocPooled(s32 size, s32 pool); // event allocation: RwCalloc plus per-pool accounting
void evtFreePooled(void* ptr, s32 pool, s32 size);
s32 evtPickWeightedIndex(s32 count, const s32* weights);
void evtResetCutFlags(EvtEventWork* work, s32 frame);
/* The event number the editor has selected, printed as E%3d_%03d; retail keeps it in small data (initially 500 and 1). */
extern s16 gEvtMajorNo;
extern s16 gEvtMinorNo;

void evtSetMajorNo(EvtEventWork* work, u32 majorNo);
void evtSetMinorNo(EvtEventWork* work, u32 minorNo);
void evtSetCameraMode(EvtEventWork* work, s32 mode);
void evtCameraEnterEditor(EvtEventWork* work);
void evtCameraApplySelection(EvtEventWork* work);

typedef struct EvtLightBurst EvtLightBurst;
EvtLightBurst* evtLightBurstCreate(s32 mode, u16 resId);

void evtSetCutFlag(s32 index, s32 value);

#endif