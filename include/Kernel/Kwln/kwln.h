#ifndef KWLN_H
#define KWLN_H

#include "Utils.h"
#include "Kosaka/k_assert.h"
#include "rw/rpworld.h"

typedef struct KwlnTask KwlnTask;

/* The window of a camera: offset and size of the area it renders to (kwlnTask.c's kwlnCameraResizeView reads and fills it). */
typedef struct KwlnCameraView
{
    RwV2d offset;
    s32 width;
    s32 height;
} KwlnCameraView;

void kwlnCameraResizeView(RwCamera* camera, KwlnCameraView* requestedView, f32 scale, f32 aspectRatio);

#define SCREEN_WIDTH  640
#define SCREEN_HEIGHT 448

#define DEG_TO_RAD(deg) (gPI * (deg) / 180.0f)
#define RAD_TO_DEG(rad) (gRadToDegFactor * (rad))

// Degrees wrap: true while `degrees` has not passed a half turn. The wrap loops in h_cutin.c and datCalendar.c test the negation.
static inline s32 kwlnDegreesWithinHalfTurn(f32 degrees)
{
    return !(degrees > 180.0f);
}

#define KWLN_FLAG_2DDRAW (1 << 0)  // 0x01
#define KWLN_FLAG_3DDRAW (1 << 1)  // 0x02
#define KWLN_FLAG_ERR    (1 << 30) // 0x40000000. A failed camera begin-update (kwlnRoot.c) sets it: kwlnTaskUpdate then skips the draw / UI task band until the next successful begin clears it
/* Set by kwln00198010 at boot, cleared by kwlnRootUpdateTask (states 2 and 5) right before the game root / the file setup runs; kwlnTaskUpdate skips the task band
 * KWLN_PRIO_DRAW_FIRST .. KWLN_PRIO_DRAW_END while it or KWLN_FLAG_ERR is set (w6-sys: the frame's draw / UI band is held meanwhile). */
#define KWLN_FLAG_HOLD_DRAW_TASKS 0x80000000 // Provisional name: "hold draw tasks" is read from kwlnTaskUpdate's skip test; the owner's intent (boot hold, cleared by rootProc) is inferred. (1 << 31)

extern u32 gT0CountVal;
extern u8 gFogAlpha;
extern u8 gFogGreen;
extern u8 gFogBlue;
extern u8 gFogRed;
extern u32 gFogEnabled;

extern u32 gCurrWorldIdx;

/* Frame counters kwln.c increments once per frame (cleared together); k_support, y_timeLimit and the RenderWare plugins read the first. */
extern u32 gFrameCount;                     // 007ce108
extern u32 gFrameCount2;                    // 007ce10c

extern f32 g18deg;
extern f32 gRadToDegFactor;
extern f32 gPI;
extern f32 gPI2;   /* a second pooled pi, 0x007caf38, read by code retail compiled in other units */
extern f32 gTwoPi; /* 0x007caee8 */
extern f32 gHalfPi; /* 0x007cae00, pi / 2 */
extern f32 gUnk_007cadd0;
extern f32 gRadToDegFactor2;
extern f32 gAspectRatio;

/* Pooled single-precision constants. Retail reads these through gp (tools/float_inline.py refuses to inline them: the literal would not sit
 * at the pool entry's address). Named by role where the readers agree on one; the generic ones keep their value. */
extern f32 gNegPI;                          // 007caeac. -pi
extern f32 gNegHalfPi;                      // 007caeec. -pi / 2
extern f32 gFullTurnRadians;                // 007cae50. 2 * pi: one full turn (effect angle step), a second pooled copy beside gTwoPi
extern f32 gDegToRad;                       // 007caf14. pi / 180
extern f32 gRadToDegFactor3;                // 007cafa0. 180 / pi, a third pooled copy
extern f32 gFltMax;                         // 007caefc. FLT_MAX
extern f32 gColorByteScale;                 // 007cae4c. 1 / 255: unpacked RGBA bytes to unit floats (effect vertex colours)
extern f32 gBtlCameraFocusRatio;            // 007cad88. 0.35: the battle camera's focus point sits this share of the way to the target
extern f32 gBtlCameraFovDefault; // 007cad60
extern f32 gBtlCameraWideRadiusScale; // 007cad6c
extern f32 gBtlCurveKeyPeriod; // 007cafb8
extern f32 gFldShadowViewScale; // 007cadb0
extern f32 gSflPanelGlowPulse; // 007cad78
extern f32 gSflPanelSecondaryScale; // 007cae0c
extern f32 gSinPolyC3A; // 007cad48
extern f32 sBtlCameraSinC9A; // 0x007CAD3C
extern f32 gBtlUnitArcScaleLimit; // 007caea4. 0.99f: the arc packet counts as finished at this scale
extern f32 sBtlCameraSinC9B; // 0x007CAE08
extern f32 gSceneCurveStep;                 // 007cb0b8. 0.05: parameter step of the scene camera curves
extern f32 gFclShopDimAlphaScale;           // 007cad80. 0.55: alpha share of a dimmed shop list row
extern f32 gFclShopPanelAlphaScale;         // 007caef0. 0.82: alpha share of the shop panels
extern f32 gFclShopZoomInRise;              // 007caf20. 1.079: scale rise of the shop window pop-in (5 steps)
extern f32 gFclShopZoomSettleFrom;          // 007caf2c. 1.08: scale the pop-in overshoots to
extern f32 gFclShopZoomSettleDrop;          // 007caf28. -0.08: the settle back over 4 steps
extern f32 gFloat0p8;                       // 007cad74. 0.8: shop unselected-row alpha and damage formula factors (no single role)
extern f32 gFloat0p2;                       // 007cafec. 0.2: voice timer step and fusion list rank scale step (no single role)
extern f32 gFloat0p787;                     // 007cb164. 0.787: read by bp_persona through an alias, no role known

void kwlnMain();
void kwlnInitGameData();
void kwlnInitPS2Systems();
void kwlnInitRenderer(void);
void kwlnInitSubsystems();
u8 kwlnUpdate();

void kwlnPushCommonRenderStates();
RpWorld* kwlnGetWorld(u32 worldIdx);
RpLight* kwlnGetAmbientLight(void);
RpLight* kwlnGetDirectionalLight(void);
RpLight* kwlnGetSecondaryLight(void);
RwCamera* kwlnGetMainCamera(void);
RwRGBA* kwlnGetClearColor();
void kwlnSetClearColor(u8 r, u8 g, u8 b, u8 a);
u32 kwlnGetFlags();
void kwlnSetFlags(u32 flag, u32 enabled);

inline RwCamera* kwlnCameraBeginUpdate()
{
    return RwCameraBeginUpdate(kwlnGetMainCamera());
}

inline RwCamera* kwlnCameraEndUpdate()
{
    return RwCameraEndUpdate(kwlnGetMainCamera());
}
void kwlnSetFieldBaseClearColor(u8 r, u8 g, u8 b, u8 a);

#endif