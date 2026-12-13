#ifndef EVENT_MT_EVTMAIN_H
#define EVENT_MT_EVTMAIN_H

#include "Utils.h"
#include "Event/mt_evtNode.h"
u32 evtMenuShouldDrawStackedPages(EvtEventWork* work);

/* A menu page handler: the page dispatcher in evtMenuUpdateState calls the one of the entry's page with the result of drawing the page, the
 * previous page id and the menu work, and acts on its result (-1 forces the menu closed, 1 leaves it). One slot type for the 48 slots of
 * the table at 0x0069de40; the handlers declared below take (s32, s16, menu) (three read the second argument as a full word:
 * evtMenuResourcePickCommit, evtMenuValueCommit, evtMenuChoiceCommit). */
typedef s32 (*EvtMenuPageHandler)(s32 result, s16 prev, EvtEventWork* menu);
extern EvtMenuPageHandler gEvtMenuPageCommitHandlers[0x30];
int evtFindOrAddShortName(const char* name, EvtEventWork* work);
u32 evtMainGetKeyfreeStartPos(void);
void evtMenuDeleteSelectedChild(EvtEventWork* work);
void evtMenuBeforeDeleteChildNoop(s32 value, EvtEventWork* work);
void evtMenuBeforeDeleteBedChildNoop(EvtChildNode* child);
void evtMainUpdateP3EffNodes(u32 frame, EvtEventWork* work);
void evtMainUpdateRanJumpNodes(u32 frame, EvtEventWork* work);
s32 evtMenuEditWindowCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuEventSelectCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuResourcePickCommit(s32 pageResult, s32 prevPageId, EvtEventWork* menu);
s32 evtMenuValueCommit(s32 pageResult, s32 prevPageId, EvtEventWork* menu);
s32 evtMenuFrameValueCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuChildListCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuChoiceCommit(s32 pageResult, s32 prevPageId, EvtEventWork* menu);
u32 evtMainLoadEventField(EvtEventWork* work);
void* evtEventViewerProcessSceneRead(KwlnTask* task);
u32 evtEventViewerUpdateNpcLoad(KwlnTask* task);
void evtMenuDestroyCharacter0ModelRes(void);
void evtMainSetKeyfree(int enabled);
void evtMainResetKeyfree(void);
void evtMenuUpdateDebugCamera(EvtEventWork* unused);
void* evtMenuUpdateState(KwlnTask* task);
EvtChildNode* evtUnitUpdatePosChange(u32 frame, EvtNode* node);
EvtChildNode* evtUnitUpdatePosChangeD(u32 frame, EvtNode* node);
void evtUnitUpdateKubi(u32 frame, EvtEventWork* work, EvtNode* node);
void evtUnitUpdateModelAttach(u32 frame, EvtEventWork* work, EvtNode* node);
EvtChildNode* evtCtlCamUpdate(u32 frame, EvtNode* node, EvtEventWork* work);
void evtMainPlayInstantChild(EvtNode* node, EvtChildNode* child, s32 frame, EvtEventWork* work);
void evtMainUpdateMessageNodes(u32 frame, EvtEventWork* work);
void evtMainEvaluateFrame(u32 frame, EvtEventWork* work);
void evtMainUpdateWaitFlags(EvtEventWork* work);
void evtMainSetResourcesRunning(s32 mode, s32 frame, EvtEventWork* work);
EvtChildNode* evtWorkFindNextCameraChild(EvtEventWork* work);
EvtChildNode* evtWorkFindPrevCameraChild(EvtEventWork* work);
KwlnTask* evtEventViewerCreateTask(KwlnTask* parent, KwlnTask* readerTask);
void evtNodeDeleteChild(EvtNode* node, EvtChildNode* child);
EvtNode* evtNodeCreate(s32 kind, EvtEventWork* work);
s32 evtWorkCountNodesOfKind(s32 kind, EvtEventWork* work);
s32 evtWorkCountNodes(EvtEventWork* work);
s32 evtWorkCountChildrenByGroup(s32 mode, EvtEventWork* work);
void evtMainStepFrameByPad(EvtEventWork* work);
void evtMainToggleCameraMode(EvtEventWork* work);
void evtWorkResetOpenMessageWindow(EvtEventWork* work);
void evtMainFormatMemoryTotalIfEnabled(EvtEventWork* work);
void evtMainPlayKeyedNode(EvtNode* node, EvtChildNode* next, EvtChildNode* active, s32 frame, EvtEventWork* work);
EvtChildNode* evtUnitUpdateRotChange(u32 frame, EvtNode* node);
EvtChildNode* evtUnitUpdateScaleChange(u32 frame, EvtNode* node);
void evtUnitUpdateDisp(EvtEventWork* work, u32 frame, EvtNode* node);
void evtUnitUpdateShadowOnOff(u32 frame, EvtNode* node);
void evtUnitUpdateIconDisp(u32 frame, EvtEventWork* work, EvtNode* node);
void evtUnitUpdateAlphaChange(u32 frame, EvtEventWork* work, EvtNode* node);
void evtMainUpdateUnitNodes(s32 frame, EvtEventWork* work);
void evtMainUpdateCtlCamNodes(s32 frame, EvtEventWork* work);
void evtMainUpdateFieldEffNodes(u32 frame, EvtEventWork* work);
void evtMainUpdateBustUpNodes(u32 frame, EvtEventWork* work);
void evtMainUpdateJumpNodes(u32 frame, EvtEventWork* work);
s32 evtMenuPosChangeCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuControlCameraCommit(s32 pageResult, s16 arg, EvtEventWork* menu);
s32 evtMenuSpritePagePop(s32 pageResult, s16 arg, EvtEventWork* menu);
s32 evtMenuDirectMoveCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuBezierEditCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuIconCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuKomaCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuKubiCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuRandomJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuCustomEventCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuCondJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuAttachModelCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuComuLvRandomJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuParamUpDownCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuCountJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuHolidayJumpCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuFunctionCurveCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuPresentReceiveCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuFieldObjAnimCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuPresentGiveCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuDebugPagePop(s32 pageResult, s16 arg, EvtEventWork* menu);
s32 evtMenuCardEffectCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuFootstepCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuSpuSeCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuMessageCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuNodeListCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
s32 evtMenuProjectCommit(s32 pageResult, s16 prevPageId, EvtEventWork* menu);
u32 evtMenuGetPageColumnShift(EvtEventWork* work);
void* evtMenuUpdateFieldEditorWaitState(KwlnTask* task);
void* evtEventViewerUpdateCustomEvent(KwlnTask* task);
u32 evtEventViewerUpdateExit(KwlnTask* task);
void* evtEventViewerUpdatePlay(KwlnTask* task);
void* evtEventViewerUpdateSetup(KwlnTask* task);
void* evtEventViewerUpdateWaitLoad(KwlnTask* task);
void* evtEventViewerUpdateStart(KwlnTask* task);
void evtMainReleaseEvent(EvtEventWork* work);
void evtEventViewerDestroyTask(KwlnTask* task);
void evtEventViewerBeginSession(EvtEventWork* work);

u32 evtMainIsKeyfreeSet(void);

#endif