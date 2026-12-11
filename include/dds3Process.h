#ifndef DDS3PROCESS_H
#define DDS3PROCESS_H

#include "Kernel/Kwln/kwlnTask.h"

KwlnTask* dds3InitProcess(const char* name, u32 priority, s32 unused1, s32 unused2, KwlnTaskUpdateFunc update, KwlnTaskDestroyFunc destroy, void* workData);
void dds3KillProcess(KwlnTask* task, s32 unused);
u32 dds3ProcessExists(KwlnTask* task);
u32 dds3GetProcessTimer(KwlnTask* task);
void* dds3GetProcessWorkData(KwlnTask* task);
void dds3SetProcessWorkData(KwlnTask* task, void* workData);

u32 dds3ShouldKeepPendingFontMark(void);
void dds3NoopHook1(void);
void dds3NoopHook2(void);
void dds3NoopHook3(void);
void dds3NoopHook4(void);

u32 dds3GetFontReleaseListIndex(void);

#endif