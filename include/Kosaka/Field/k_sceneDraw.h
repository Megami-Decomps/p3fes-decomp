#ifndef K_SCENEDRAW_H
#define K_SCENEDRAW_H

#include "Utils.h"
#include "rw/rwcore.h"

#define KSK_LISTBOX_COLORS_2 2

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
RwRGBAReal* K_Scene_GetResDirLightColor(u16 resTypeId);
u32 K_Scene_IsRandomDungeonFloor(void);
u32 K_Scene_IsBossFloor(void);
void K_Scene_SetShouldSortChars(u32 shouldSortChars);
void K_Scene_SetShouldSortNpcs(u32 shouldSortNpcs);
void K_Scene_InitCharLight();
void K_Scene_InitNpcLight();
RwTexture* K_Scene_AppendTextureToList(RwTexture* texture, void* data);
void K_Scene_DestroyTextureList(KSceneListNode* list);
void SceneDraw_SetResVisible(u16 resTypeId, u32 visible);
void SceneDraw_SetResPersona(u16 resTypeId, u32 persona);
void SceneDraw_SetResVisibleChecked(u16 resTypeId, u32 visible);
void SceneDraw_SetDirectionalOnly(u16 resTypeId, u32 directionalOnly);
void K_Scene_SetFieldResVisible(u32 visible, u32 updateField);
u32 K_Scene_IsDarkHourField();
u32 K_Scene_IsHeroAloneField();
RwMatrix* K_Scene_GetCharDirLightMat();
RwMatrix* K_Scene_GetCameraResMatrix(void);
f32 K_Scene_GetCameraResFov(void);
void K_CameraLookAtBasis(RwCamera* camera, const RwV3d* position, const RwV3d* target, const RwV3d* referenceUp);
KwlnTask* K_SceneDraw_CreateKskListBoxTask(KwlnTask* parent, u32 x, u32 y, u32 mode);
void* K_SceneDraw_DebugTextReturnNull(s32 value, s32 unused, s32 number, const char* message);
void K_Scene_SetDefaultFieldLight(void);
void sdkLboxSetRequest(KwlnTask* task, u32 request);
RwMatrix* K_Scene_GetNpcDirLightMat(void);
void K_SceneDraw_SetKskListBoxFlags(KwlnTask* task, u32 flags);
extern u8 gFldFogBaseAlpha; // 007ce0f4
extern u8 gFldFogBaseRed; // 007ce0e8
extern u8 gFldFogBaseGreen; // 007ce0ec
extern u8 gFldFogBaseBlue; // 007ce0f0

void K_Scene_SetFieldColorScale(const RwRGBAReal* color);
void sdkLboxAddDescriptors(KwlnTask* task, const KWindowEntryDescriptor* descriptors, u32 count);

void K_Scene_SetFilterIndex(s32 value);
void K_Scene_SetFilterType(u32 value);
void K_Scene_SetFilterDuration(s32 value);
void K_Scene_SetFilterAlpha(u32 value);

RwRGBAReal* K_Scene_GetNpcAmbLightColor(void);

u32 K_Scene_IsCameraResFixed();

#endif