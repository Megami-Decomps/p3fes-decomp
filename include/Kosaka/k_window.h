#ifndef K_WINDOW_H
#define K_WINDOW_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct KwlnTask KwlnTask;

typedef struct RpAtomic RpAtomic;
typedef struct RpMaterial RpMaterial;

/* 0x54-byte ksk window task work area. */
typedef struct KWindowTaskWork
{
    u32 state;             // 0x00
    u32 request;           // 0x04
    u32 unused08;          // 0x08
    RwRect rect;            // 0x0c
    RwRGBA colorA;         // 0x1c
    RwRGBA colorB;         // 0x20
    RpAtomic* renderData;      // 0x24
    RpMaterial* colorDataA; // 0x28
    RpMaterial* colorDataB; // 0x2c
    f32 horizontalOffset;  // 0x30
    f32 verticalOffset;    // 0x34
    f32 horizontalInset;   // 0x38
    f32 verticalInset;     // 0x3c
    f32 alphaStep;         // 0x40
    s32 bufferSize;        // 0x44
    void* buffer;          // 0x48
    void* bufferAlias;     // 0x4c
    f32 fieldOfView;       // 0x50
} KWindowTaskWork;

KwlnTask* K_SceneDraw_CreateKskWindowTask(KwlnTask* parent, const RwRect* rect, const RwRGBA* colorA, const RwRGBA* colorB);
u32 K_SceneDraw_IsKskWindowTransitioning(const KwlnTask* task);
void K_SceneDraw_SetKskWindowRequest(KwlnTask* task, u32 request);
void K_SceneDraw_LayoutKskWindow(KwlnTask* task, const RwRect* rect);

/* KWindowTaskWork.state. */
enum KWindowState {
    K_WINDOW_DRAW_RIGHT_EDGE = 2,
    K_WINDOW_DRAW_BOTTOM_EDGE = 3,
    K_WINDOW_DRAW_LEFT_EDGE = 4,
    K_WINDOW_FADE_IN = 5,
    K_WINDOW_LAYOUT = 6,
    K_WINDOW_FADE_OUT = 7,
    K_WINDOW_STOP = 8,
};

#endif
