#ifndef MT_MISC_H
#define MT_MISC_H

#include "type.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Event/mt_evtNode.h"
#include "Event/mt_miscTwinTypes.h"

// Retail's ADX BGM start hook for event nodes: `move $v0,$zero; jr $ra`, so both arguments are ignored and it returns 0.
// The call at 0x3633d8 (evtMainPlayInstantChild, ADX_BGM mode 1) loads $a0 (the evtGetMajorNo result) and $a1 (the s16 payload at +0x12)
// before the jal and ignores the result. `id` is s32, not s16: an s16 parameter makes mwcc narrow the argument at the call
// (evtMainPlayInstantChild nd 91 -> 99).
s32 mtMiscAdxBgmMode1ReturnZero(s32 majorNo, s32 id);

// Event node sound-effect start: the first argument is the node's sound handle (retail callers pass it as a plain 32-bit word and the
// stub ignores it), `id` selects the effect and `slot` the sound channel.
u32 mtMiscPlayEventAdx(u32 handle, int id, s16 slot);

// Builds the three file paths of an event number/part pair (retail: pm1, pm2 and pm3 files).
void evtPMBuildHddFilePaths(int eventNo, int partNo, u8* pm1Path, u8* pm2Path, u8* pm3Path);

// Event sound/camera task callbacks (KwlnTaskUpdateFunc / KwlnTaskDestroyFunc) and their creators.
void* mtMiscUpdateFrameVarTask(KwlnTask* task);
void mtMiscCreateFrameVarTask(KwlnTask* parent);
void* mtMiscUpdateEventDraw3DTask(KwlnTask* task);
void* mtMiscUpdateEventDraw2DTask(KwlnTask* task);
void mtMiscCreateEventDrawTasks(KwlnTask* parent);
void* mtMiscUpdateKomaManagerTask(KwlnTask* task);
void mtMiscDestroyKomaManagerTask(KwlnTask* task);
void mtMiscCreateKomaManagerTask(KwlnTask* parent);
void mtMiscAdxBgmMode3Noop(u32 majorNo, u32 arg1);
void mtMiscRequestResourceAxes(EvtEventWork* work);
EvtEffectTable* evtEffectTableCreate(void);
void evtEffectSequenceReset(u32 *sequence);
u32 evtEffectTableUpdateLoad(EvtEffectTable* table);
void mtMiscAppendEntry(EvtEffectTable* table, void* resourceData);
void mtMiscSetSlotRes(EvtEffectTable* table, int slotIndex, int entryIndex, u32 param);
void mtMiscClearAllSlotRes(EvtEffectTable* table);
void mtMiscEventReleaseNoop(void);
void mtMiscRequestBustUp(EvtEventWork* work, s32 mode, s32 high, s32 mid, s32 low);
void mtMiscDismissBustUp(int channel);
s32 mtMiscGetSlotRes(int tableAddress, int slotIndex);
void mtMiscClearSlotRes(int tableAddress, int slotIndex);
void evtSceneSourceRelease(EvtSceneSource* source, EvtMessageWindow* messageWindow);

typedef struct MtMiscMovieList MtMiscMovieList;
void evtEffectTableRelease(MtMiscMovieList* table);

#endif
