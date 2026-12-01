#ifndef NMCMDLIST_H
#define NMCMDLIST_H

#include "nmList.h"
#include "nmQuat.h"
#include "nmMesWindow.h"
#include "nmMesWindowRecord.h"

// Command-list manager (nmCmdList.c, 0x3c5e20-0x3c83b0): the callbacks and queries every nm screen calls on its
// NmContext, and the message window API (nmMesWindow*) built on the NmMesWindow global.
/* Region 0x390000-0x3CFFFF recovered prototypes */
void FUN_003c5e20(NmContext* ctx, NmDrawCallback callback);
void FUN_003c5e80(NmContext* ctx, NmUpdateCallback callback);
void FUN_003c5ee0(NmContext* ctx, NmItemCallback callback);
void FUN_003c5f40(NmContext* ctx, NmCallback callback);
NmNode* FUN_003c5fa0(NmContext* ctx, NmNode* node);
u32 FUN_003c60c0(void* context, void* nodeArg);
u32 FUN_003c60f0(void* context, void* node);
u32 FUN_003c6120(void* context, void* nodeArg);
u32 FUN_003c6270(NmContext* ctx);
u32 FUN_003c6380(NmContext* ctx);
u32 FUN_003c63f0(NmContext* ctx);
void FUN_003c6900(NmContext* ctx);
void FUN_003c69d0(NmContext* ctx);
u32 FUN_003c6b70(NmContext* ctx);
NmNode* FUN_003c6c50(NmContext* ctx);
u32 FUN_003c6c80(NmContext* ctx);
u32 FUN_003c6ca0(NmContext* ctx);
u32 FUN_003c6cc0(NmContext* ctx);
u32 FUN_003c6ce0(NmContext* ctx);
u32 FUN_003c6d10(NmContext* ctx);
void FUN_003c6d40(NmContext* ctx, s32 x, s32 y);
u32 FUN_003c6d60(NmContext* ctx, u32 flags);
u32 FUN_003c6d80(NmContext* ctx);
u32 FUN_003c6e10(NmContext* ctx);
void FUN_003c6ea0(NmContext* ctx);
void FUN_003c6ec0(NmContext* ctx);
void FUN_003c6ee0(NmContext* ctx);
void FUN_003c6f10(NmContext* ctx);
void FUN_003c6f50(NmContext* ctx);
u32 FUN_003c6f80(NmContext* ctx);
s32 FUN_003c6fb0(NmContext* ctx);
/* 003C7000 forwards the comparator and reserved argument to 003C4FC0.
 * All observed sort callers pass zero in the reserved slot (e.g. 003F9F7C). */
void FUN_003c4fc0(NmContext* ctx, NmCompareFunc compare, s32 reserved);
void FUN_003c7000(NmContext* ctx, NmCompareFunc compare, s32 reserved);
void FUN_003c7270(void);
void FUN_003c7390(u32 flags);
void FUN_003c73e0(u32 flags);
u32 FUN_003c74e0(s32 string);
u32 FUN_003c77a0(void);
void func_003c7990(s32 release);
void FUN_003c7b90(void);
void FUN_003c7c20(s32 group, s32 id, s32 kind);
NmMesWindow* FUN_003c7d50(void);
u32 FUN_003c7d60(s32 index);
u32 FUN_003c7e50(s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, u32 flags, s32 category, s32 item);
u32 FUN_003c8230(s32* handle, s32 mode);
u32 FUN_003c82e0(s32 mode);
u32 nmMesWindowReleaseCurrent(void);

#endif
