#ifndef EVENT_FCL_FCLNMPREDICATES_H
#define EVENT_FCL_FCLNMPREDICATES_H

#include "nmSequence.h"
#include "nmList.h"

/* Subset of nmList.h and nmCmdList.h, pending migration of legacy Fcl declarations. */
u32 nmCmdListUpdate(NmContext* ctx);
u32 nmCmdListDraw(NmContext* ctx);
u32 nmCmdListGetMovedForward(NmContext* ctx);
u32 nmCmdListGetMovedBackward(NmContext* ctx);
u32 nmCmdListWasPagedDown(NmContext* ctx);
u32 nmCmdListWasPagedUp(NmContext* ctx);

u32 nmCmdListIsCancelled(NmContext* ctx);
u32 nmCmdListGetStatus(NmContext* ctx);
void nmCmdListUnlockInput(NmContext* ctx);
void nmCmdListRequestOpen(NmContext* ctx);
void nmCmdListRequestClose(NmContext* ctx);
void nmCmdListSortItems(NmContext* ctx, NmCompareFunc compare, s32 reserved);



#endif
