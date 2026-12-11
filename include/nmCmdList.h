#ifndef NMCMDLIST_H
#define NMCMDLIST_H

#include "nmList.h"
#include "nmQuat.h"
#include "nmMesWindow.h"
#include "nmMesWindowRecord.h"

// Command-list manager (nmCmdList.c, 0x3c5e20-0x3c83b0): the callbacks and queries every nm screen calls on its
// NmContext, and the message window API (nmMesWindow*) built on the NmMesWindow global.
/* Region 0x390000-0x3CFFFF recovered prototypes */
void nmCmdListSetDrawCallback(NmContext* ctx, NmDrawCallback callback);
void nmCmdListSetUpdateCallback(NmContext* ctx, NmUpdateCallback callback);
void nmCmdListSetItemCallback(NmContext* ctx, NmItemCallback callback);
void nmCmdListSetExitCallback(NmContext* ctx, NmCallback callback);
NmNode* nmCmdListRemoveItem(NmContext* ctx, NmNode* node);
u32 nmCmdListOnCreateItem(void* context, void* nodeArg);
u32 nmCmdListOnDestroyItem(void* context, void* node);
u32 nmCmdListDrawItem(void* context, void* nodeArg);
u32 nmCmdListUpdate(NmContext* ctx);
u32 nmCmdListDraw(NmContext* ctx);
u32 nmCmdListUpdateInput(NmContext* ctx);
void nmCmdListApplyRequests(NmContext* ctx);
void nmCmdListUpdateFade(NmContext* ctx);
u32 nmCmdListUpdateScroll(NmContext* ctx);
NmNode* nmCmdListGetConfirmed(NmContext* ctx);
u32 nmCmdListIsCancelled(NmContext* ctx);
u32 nmCmdListWasPagedDown(NmContext* ctx);
u32 nmCmdListWasPagedUp(NmContext* ctx);
u32 nmCmdListGetMovedDown(NmContext* ctx);
u32 nmCmdListGetMovedUp(NmContext* ctx);
void nmCmdListSetPosition(NmContext* ctx, s32 x, s32 y);
u32 nmCmdListAddFlags(NmContext* ctx, u32 flags);
u32 nmCmdListGetStatus(NmContext* ctx);
u32 nmCmdListGetDisplayState(NmContext* ctx);
void nmCmdListLockInput(NmContext* ctx);
void nmCmdListUnlockInput(NmContext* ctx);
void nmCmdListRequestOpen(NmContext* ctx);
void nmCmdListRequestClose(NmContext* ctx);
void nmCmdListRequestCloseAndFinish(NmContext* ctx);
u32 nmCmdListGetVisibleCount(NmContext* ctx);
s32 nmCmdListGetCursorRow(NmContext* ctx);
/* 003C7000 forwards the comparator and reserved argument to 003C4FC0.
 * All observed sort callers pass zero in the reserved slot (e.g. 003F9F7C). */
void nmListSort(NmContext* ctx, NmCompareFunc compare, s32 reserved);
void nmCmdListSortItems(NmContext* ctx, NmCompareFunc compare, s32 reserved);
void nmMesWindowInitCurrent(void);
void nmMesWindowSetCurrentMesFlags(u32 flags);
void nmMesWindowClearCurrentMesFlags(u32 flags);
u32 nmMesWindowQueueCurrentChoice(s32 string);
u32 fclDestroyMessage(void);
void nmMesWindowUpdateCurrent(s32 release);
void nmMesWindowUpdateCurrentAndRelease(void);
void nmMesWindowSetCurrentValue(s32 slot, s32 value, s32 format);
NmMesWindow* nmMesWindowGetCurrent(void);
u32 nmMesWindowGetHandle(s32 index);
u32 nmHelpMessageDrawWithFlags(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 category, s32 item);
u32 nmMesWindowSetTypeByMode(s32* handle, s32 mode);
u32 nmMesWindowSetCurrentTypeByMode(s32 mode);
u32 nmMesWindowReleaseCurrent(void);

#endif
