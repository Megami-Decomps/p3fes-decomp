#ifndef BTLMAIN_H
#define BTLMAIN_H

#include "Utils.h"
#include "Battle/btlCamera.h"

/* Options of the main fade and color-work packets. */
typedef enum BtlLightFadeFlag
{
    BTL_LIGHT_FADE_SKIP_UNIT_TINT = 0x2,
    BTL_LIGHT_FADE_SKIP_SHADOW = 0x4
} BtlLightFadeFlag;

/* Packet ids of the main module (module 6; BtlPacketModule has no name for it) */
typedef enum
{
    BTLMAIN_PACKET_COLORLERP = 0x600,
    BTLMAIN_PACKET_FIELD_LIGHT_BLEND = 0x601, /* restores the ambient and directional field lights toward lightSets[0] over the given frames (not an unconditional wait) */
    BTLMAIN_PACKET_COLORWORK = 0x602,
    BTLMAIN_PACKET_FADE = 0x603,
    BTLMAIN_PACKET_TINT = 0x604,
    BTLMAIN_PACKET_COLORFADE = 0x605,
    BTLMAIN_PACKET_OTHERUNITSFADEOUT = 0x606,
    BTLMAIN_PACKET_UNITFADEIN = 0x607
} BtlMainPacket;

typedef enum
{
    BTL_STATE_NULL,
    BTL_STATE_NON,
    BTL_STATE_INIT,
    BTL_STATE_SCENESET,
    BTL_STATE_UNITCREATE,
    BTL_STATE_UNITLOAD,
    BTL_STATE_START,
    BTL_STATE_ACTION,
    BTL_STATE_REVIVALMES,
    BTL_STATE_REVIVAL,
    BTL_STATE_WIN,
    BTL_STATE_ENEMYDEAD,
    BTL_STATE_CONDITION,
    BTL_STATE_LOSE,
    BTL_STATE_FADEOUT,
    BTL_STATE_END,
    BTL_STATE_RESULT,
    BTL_STATE_EXIT,
    BTL_STATE_TEST,
    BTL_STATE_MC
} BtlState;

// 24 bytes
typedef struct BtlStateWork
{
    u32 currState;       // 0x0. See enum 'BtlState'
    u32 stateToSet;      // 0x4. See enum 'BtlState'
    s32 stateTimer;      // 0x8. Reset on state change
    u16 winPacketFrame;  // 0xc. Frame at which the victory packets begin
    u16 winInputDelayFrames;   // 0xe. Input delay: victory input is accepted once the timer exceeds the packet frame plus this delay
    u16 winAnimFrameCount;    // 0x10. Victory animation length in frames: with an empty packet queue, input or a timer >= packet frame + this length advances
    u16 pad_0012;          // 0x12
    s32 winInputSeen;    // 0x14. Set after player input advances victory
} BtlStateWork;

void btlMainCurveReset(BtlCameraCurve* curve, BtlCameraKeyFrame* pose);
u32 btlMainCurveAppendKeyframe(BtlCameraCurve* curve, RwV3d* position, RtQuat* rotation);
void btlMainCurveSetPoses(BtlCameraCurve* curve, BtlCameraKeyFrame* first, BtlCameraKeyFrame* last, u16 mode);
void btlMainUpdateUnitLight(BtlUnit* unit);

void btlMainSetState(u32 state);
void btlMainUpdateState();
void btlMainSetStateNon();

void btlMainDrawColorOverlay(void);
void btlMainLoadScene();
u32 btlMainTryLoadFinishScene();
struct BtlLightSet* btlMainGetFieldLightSet(void);
struct BtlLightSet* btlMainGetCharLightSet(void);
struct BtlLightSet* btlMainGetCharLightSetBackup(void);
struct RwRGBAReal* btlMainGetFieldTint(void);
void btlMainUpdateSceneLights(void);
BtlPacket* btlMainCreateFieldLightBlendPacket(u32 value);
BtlPacket* btlMainCreateColorFadePacket(s32 duration);

/* Skill colour records and the unit tint packet. The id parameters are u16: retail's callers load the id with lhu and hand it over untouched
 * (0x002929FC before btlMainGetCommandCharColors, 0x002929EC before btlMainGetCommandLightColor, 0x00292AA8 before btlMainCreateOtherUnitsFadeOutPacket), and the callees mask it themselves. */
void btlMainGetCommandFieldColors(u16 index, u32* colorA, u32* colorB);
u32 btlMainGetCommandLightColor(u16 index);
void btlMainGetCommandCharColors(u16 index, u32* colorA, u32* colorB);
u32 btlMainGetCommandCharTint(u16 index);
BtlPacket* btlMainCreateOtherUnitsFadeOutPacket(BtlAction* action, u16 selector, s32 duration);

#endif