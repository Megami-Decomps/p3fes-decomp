#ifndef K_SCENEDRAW_H
#define K_SCENEDRAW_H

#include "Utils.h"
#include "rw/rwcore.h"

typedef struct KwlnTask KwlnTask;
typedef struct KSceneListNode KSceneListNode;
typedef struct RwRGBAReal RwRGBAReal;
typedef struct RwTexture RwTexture;
typedef struct KWindowEntryDescriptor KWindowEntryDescriptor;

KwlnTask* K_SceneDraw_CreateTasks(KwlnTask* rootProcTask);

RwRGBAReal* K_Scene_GetFldAmbLightColor(void);
RwRGBAReal* K_Scene_GetFldDirLightColor(void);
RwMatrix* K_Scene_GetFldDirLightMat(void);
RwRGBAReal* K_Scene_GetCharDirLightColor();
u32 K_Scene_001a0250(void);
u32 func_001a02c0(void);
void K_Scene_SetShouldSortChars(u32 shouldSortChars);
void K_Scene_SetShouldSortNpcs(u32 shouldSortNpcs);
void K_Scene_InitCharLight();
void K_Scene_InitNpcLight();
RwTexture* K_Scene_AppendTextureToList(RwTexture* texture, void* data);
void func_001a14c0(KSceneListNode* list);
void SceneDraw_SetResVisible(u16 resTypeId, u32 visible);
void SceneDraw_SetResPersona(u16 resTypeId, u32 persona);
void SceneDraw_SetResVisibleChecked(u16 resTypeId, u32 visible);
void SceneDraw_SetDirectionalOnly(u16 resTypeId, u32 directionalOnly);
void K_Scene_SetFieldResVisible(u32 visible, u32 updateField);
u32 func_001a01c0();
u32 func_001a0310();
RwMatrix* func_001a0a50();
RwMatrix* func_001a1150(void);
f32 func_001a1190(void);
void K_ClumpLookAtBasis(RwCamera* camera, const RwV3d* position, const RwV3d* target, const RwV3d* referenceUp);
KwlnTask* K_SceneDraw_CreateKskListBoxTask(KwlnTask* parent, u32 width, u32 height, u32 mode);
void* func_001a1540(s32 value, s32 unused, s32 line, const char* file);
void func_0019ff10(void);
void func_001a3bf0(KwlnTask* task, u32 request);
RwMatrix* func_001a0d80(void);
void func_001a3be0(KwlnTask* task, u32 flags);
extern u8 gFldFogBaseAlpha; // 007ce0f4
extern u8 gFldFogBaseRed; // 007ce0e8
extern u8 gFldFogBaseGreen; // 007ce0ec
extern u8 gFldFogBaseBlue; // 007ce0f0

void func_0019f8f0(const RwRGBAReal* color);
void sdkLboxAddDescriptors(KwlnTask* task, const KWindowEntryDescriptor* descriptors, u32 count);

void func_0019fdd0(s32 value);
void func_0019fe20(u32 value);
void func_0019fe70(s32 value);
void K_Scene_SetFilterAlpha(u32 value);

RwRGBAReal* func_001a0d00(void);

u32 func_001a11d0();

#endif