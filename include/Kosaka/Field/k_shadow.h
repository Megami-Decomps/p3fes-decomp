#ifndef K_SHADOW_H
#define K_SHADOW_H

#include "Utils.h"

typedef struct KwlnTask KwlnTask;
typedef struct RwRGBA RwRGBA;

typedef enum FldShadowMapState
{
    FLDSHADOWMAP_STATE_INIT,
    FLDSHADOWMAP_STATE_DRAW,
    FLDSHADOWMAP_STATE_STOP
} FldShadowMapState;

// 8 bytes
typedef struct FldShadowMap
{
    FldShadowMapState state; // 0x00
    u8 pad_0004[0x04];
} FldShadowMap;


// The collision data a field resource points at (ResrcFld::fieldData).
typedef struct FldShadowField
{
    u8 unused0000[0x08];                  // 0x0000. unused: filled whole by file-record, never read
    void* primaryWorld;     // 0x08. World used when there is no alternate one
    u8 unused000c[0x04];                  // 0x000c. unused: filled whole by file-record, never read
    void* alternateWorld;   // 0x10. Preferred world, or the clump to project when the sweep is by atomics
    u32 clumpCount;         // 0x14
    void* clumps[1];        // 0x18. Clump list used when 'alternateWorld' is NULL
} FldShadowField;

KwlnTask* K_FldShadow_CreateRenderTexTask(KwlnTask* parent, u16 resTypeId, u16 shadowParam);
void* K_FldShadow_UpdateShadowMapTask(KwlnTask* fldShadowMapTask);
void K_FldShadow_DestroyShadowMapTask(KwlnTask* fldShadowMapTask);
KwlnTask* K_FldShadow_CreateShadowMapTask(KwlnTask* fldSceneDrawTask);
/* Draws one vertical colour band of the shadow map. The colours come before the two depth values: retail
 * evaluates them in that order (they land in $a0/$a1, the floats in $f12..$f17 whatever their position). */
u32 K_FldShadow_Draw(f32 xLeft, f32 yTop, f32 xRight, f32 yBot, const RwRGBA* topColor, const RwRGBA* botColor,
                     f32 zBufferNear, f32 recipZ);
extern u32 gFldShadowCharRenderGuard; // 007cc1ec
extern u32 gFldShadowRenderActive; // 007ce158

void K_FldShadow_SetRenderTexMode(KwlnTask* renderTexTask, u16 mode);

void K_FldShadow_SetRenderTexPaused(KwlnTask* renderTexTask, u32 value);

s32 FldShadow_InstallIntcHandler(void);

/* FldShadowRenderTex.mode: the second marker supplies an axis for the projected ring. */
enum FldShadowMode {
    FLD_SHADOW_FULL_MODEL = 2, // Provisional name: Mode 2 uses the model render path; the visual difference from projected/ring modes is not confirmed.
    FLD_SHADOW_RING = 3,
    FLD_SHADOW_PROJECTED_RING = 4,
};

#endif