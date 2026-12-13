#ifndef MAIN_GAME_GAME_SUPPORT_H
#define MAIN_GAME_GAME_SUPPORT_H

#include "type.h"
#include "Camp/DrawTransition.h"
#include "Kernel/Kwln/kwlnTask.h"

struct GsTransition;

/* Calendar/game-root support tasks. */
u32 clndScrCmdStartSaveWindow(void);
u32 clndScrCmdPollSaveWindow(void);
KwlnTask* clndCreateSkipTaskStub(void);
void clndTartarusF032_002LoadStub(void);
u32 clndReturnZeroStub(void);
void clndNewGameStartStub(s32 arg); /* empty stub; gmRootUpdate passes 0 */
void clndBeforeGameOverCalendarRestartStub(void);
void* bootupCheckMemcardUpdateTask(KwlnTask* task);
void bootupCheckMemcardDestroyTask(KwlnTask* task);
KwlnTask* bootupCheckMemcardCreateTask(KwlnTask* parentTask);
void* clndUpdateGameClearDrawTask(KwlnTask* task);
void clndDestroyGameClearDrawTask(KwlnTask* task);
u32 clndCreateGameClearDrawTask(void);
u32 clndIsGameClearDrawTaskDone(void);

/* Game-support animation workers and transition helpers. */
void* h_permixefcUpdateMixWord1DrawTask(KwlnTask* task);
void* h_permixefcUpdateMixWord2DrawTask(KwlnTask* task);
void* h_permixefcUpdateMixWord3DrawTask(KwlnTask* task);
void* h_permixefcUpdateMixWord4DrawTask(KwlnTask* task);
void* h_permixefcUpdateMixWord5DrawTask(KwlnTask* task);
void h_permixefcDestroyMixWordDrawTask(KwlnTask* task);
void* h_permixefcUpdatePerEfcMixraidDrawTask(KwlnTask* task);
void h_permixefcDestroyPerEfcMixraidDrawTask(KwlnTask* task);
s32 h_permixefcIsPerEfcMixraidReady(KwlnTask* mixraidTask);
void h_permixefcStartPerEfcMixraid(KwlnTask* task);
s32 h_permixefcGetPerEfcMixraidFrame(KwlnTask* task);
KwlnTask* h_permixefcCreatePerEfcMixraidDrawTask(KwlnTask* parent, s32 mode, const u32 personaIds[2]);
struct GsTransition* h_permixefcAllocTransitions(s32 recordCount);
u32 h_permixefcStepTransition(struct GsTransition* work);
void h_permixefcEvalTransitionPosition(struct GsTransition* transition, CampPair* outPosition);
void h_permixefcEvalTransitionAlpha(struct GsTransition* transition, u8* outFade);
u32 h_permixefcUpdateTransition(struct GsTransition* work);
u32 h_permixefcUpdateTransitionAndDraw(struct GsTransition* work);
void h_permixefcLoadPartyPanelResources(void);
void* h_permixefcUpdatePartyPanelDrawProcTask(KwlnTask* task);
void h_permixefcDestroyPartyPanelDrawProcTask(KwlnTask* task);
KwlnTask* h_permixefcCreatePartyPanelDrawProcTask(KwlnTask* parent);
u32 h_permixefcIsPartyPanelReady(KwlnTask* task);
typedef struct PartyPnlSubWork PartyPnlSubWork;

void h_permixefcDrawPartyPnlNormal(PartyPnlSubWork* work);
void h_permixefcDrawPartyPnlFightStart(PartyPnlSubWork* subPanel);
void h_permixefcDrawPartyPnlFighting(PartyPnlSubWork* subPanel);
void h_permixefcDrawPartyPnlLevelUp(PartyPnlSubWork* work);
void h_permixefcDrawPartyPnlSub(PartyPnlSubWork* work);
void h_permixefcSetPartyPnlSubMode(KwlnTask* subPanelTask, s32 mode);
void* h_permixefcUpdatePartyPnlSubDrawTask(KwlnTask* task);
void h_permixefcDestroyPartyPnlSubDrawTask(KwlnTask* task);
KwlnTask* h_permixefcCreatePartyPnlSubDrawTask(KwlnTask* parent, s32 index, void* resources);
void h_permixefcSetPartyPnlSubVisible(KwlnTask* task, s32 visible);
void h_permixefcLoadAreaPanelResource(void);
void* h_permixefcUpdateAreaPanelDrawProcTask(KwlnTask* task);
void h_permixefcSetAreaPanelLabel(KwlnTask* task, const char* text);
void h_permixefcDestroyAreaPanelDrawProcTask(KwlnTask* task);
KwlnTask* h_permixefcCreateAreaPanelDrawProcTask(KwlnTask* parent);
struct AreaPanelWork;
void h_permixefcDrawAreaPanel(struct AreaPanelWork* work);
void* h_permixefcUpdateBtlEscEfectDrawTask(KwlnTask* task);
void h_permixefcDestroyBtlEscEfectDrawTask(KwlnTask* task);
KwlnTask* h_permixefcCreateBtlEscEfectDrawTask(KwlnTask* parent, s32 mode);
u32 h_permixefcIsBtlEscEfectReady(KwlnTask* task);
void h_permixefcStartBtlEscEfect(KwlnTask* task);
u32 h_permixefcGetBtlEscEfectEndFrame(KwlnTask* voiceMovie);
u32 h_permixefcGetBtlEscEfectFrame(KwlnTask* task);
u32 h_permixefcHasBtlEscEfectReachedHoldFrame(KwlnTask* task);
void h_permixefcReleaseBtlEscEfect(KwlnTask* task);

#endif
