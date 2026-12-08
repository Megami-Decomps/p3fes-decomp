#ifndef MAIN_GAME_GAME_SUPPORT_H
#define MAIN_GAME_GAME_SUPPORT_H

#include "type.h"
#include "Camp/DrawTransition.h"
#include "Kernel/Kwln/kwlnTask.h"

struct GsTransition;

/* Calendar/game-root support tasks. */
u32 func_001885a0(void);
u32 func_001885f0(void);
KwlnTask* func_00188640(void);
void func_00188650(void);
u32 func_00188660(void);
void func_00188670(s32 arg); /* empty stub; gmRootUpdate passes 0 */
void func_00188680(void);
void* bootupCheckMemcardUpdateTask(KwlnTask* task);
void bootupCheckMemcardDestroyTask(KwlnTask* task);
KwlnTask* bootupCheckMemcardCreateTask(KwlnTask* parent);
void* func_00188900(KwlnTask* task);
void func_00188b20(KwlnTask* task);
u32 func_00188b50(void);
u32 func_00188be0(void);

/* Game-support animation workers and transition helpers. */
void* h_permixefcUpdateMixWord1DrawTask(KwlnTask* task);
void* h_permixefcUpdateMixWord2DrawTask(KwlnTask* task);
void* h_permixefcUpdateMixWord3DrawTask(KwlnTask* task);
void* h_permixefcUpdateMixWord4DrawTask(KwlnTask* task);
void* h_permixefcUpdateMixWord5DrawTask(KwlnTask* task);
void h_permixefcDestroyMixWordDrawTask(KwlnTask* task);
void* h_permixefcUpdatePerEfcMixraidDrawTask(KwlnTask* task);
void h_permixefcDestroyPerEfcMixraidDrawTask(KwlnTask* task);
s32 func_0018b360(KwlnTask* task);
void func_0018b380(KwlnTask* task);
s32 func_0018b5f0(KwlnTask* task);
KwlnTask* h_permixefcCreatePerEfcMixraidDrawTask(KwlnTask* parent, s32 mode, const u32 personaIds[2]);
void* func_0018b6d0(s32 count);
u32 func_0018b700(void* transition);
void func_0018b7b0(struct GsTransition* transition, f32* position);
void func_0018ba60(struct GsTransition* transition, u8* alpha);
u32 func_0018bb20(void* transition);
u32 func_0018bb80(void* transition);
void h_permixefcLoadPartyPanelResources(void);
void* h_permixefcUpdatePartyPanelDrawProcTask(KwlnTask* task);
void h_permixefcDestroyPartyPanelDrawProcTask(KwlnTask* task);
KwlnTask* h_permixefcCreatePartyPanelDrawProcTask(KwlnTask* parent);
u32 func_0018c0a0(KwlnTask* task);
typedef struct GsResourceWork GsResourceWork;

void func_0018c150(GsResourceWork* work);
void func_0018c780(GsResourceWork* work);
void func_0018ce50(GsResourceWork* work);
void func_0018d320(GsResourceWork* work);
void func_0018db20(GsResourceWork* work);
void func_0018dde0(KwlnTask* transitionTask, s32 mode);
void* h_permixefcUpdatePartyPnlSubDrawTask(KwlnTask* task);
void h_permixefcDestroyPartyPnlSubDrawTask(KwlnTask* task);
KwlnTask* h_permixefcCreatePartyPnlSubDrawTask(KwlnTask* parent, s32 index, void* resources);
void func_0018e490(KwlnTask* task, s32 visible);
void h_permixefcLoadAreaPanelResource(void);
void* h_permixefcUpdateAreaPanelDrawProcTask(KwlnTask* task);
void func_0018e5c0(KwlnTask* task, const char* text);
void h_permixefcDestroyAreaPanelDrawProcTask(KwlnTask* task);
KwlnTask* h_permixefcCreateAreaPanelDrawProcTask(KwlnTask* parent);
void func_0018e8e0(void* workData);
void* h_permixefcUpdateBtlEscEfectDrawTask(KwlnTask* task);
void h_permixefcDestroyBtlEscEfectDrawTask(KwlnTask* task);
KwlnTask* h_permixefcCreateBtlEscEfectDrawTask(KwlnTask* parent, s32 mode);
u32 func_0018f060(KwlnTask* task);
void func_0018f080(KwlnTask* task);
u32 func_0018f0a0(void);
u32 func_0018f0b0(KwlnTask* task);
u32 func_0018f0c0(KwlnTask* task);
void func_0018f0e0(KwlnTask* task);

#endif
