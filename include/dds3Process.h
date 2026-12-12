#ifndef DDS3PROCESS_H
#define DDS3PROCESS_H

#include "Kernel/Kwln/kwlnTask.h"

KwlnTask* dds3InitProcess(const char* name, u32 priority, s32 unused1, s32 unused2, KwlnTaskUpdateFunc update, KwlnTaskDestroyFunc destroy, void* workData);
void dds3KillProcess(KwlnTask* task, s32 unused);
u32 dds3ProcessExists(KwlnTask* task);
u32 dds3GetProcessTimer(KwlnTask* task);
void* dds3GetProcessWorkData(KwlnTask* task);
void dds3SetProcessWorkData(KwlnTask* task, void* workData);

u32 dds3ShouldKeepPendingFontMarkStub(void);
void dds3EventReleaseNoop1(void);
void dds3EventReleaseNoop2(void);
void dds3EventReleaseNoop3(void);
void dds3EventReleaseNoop4(void);

u32 dds3GetFontReleaseListIndexStub(void);

#endif