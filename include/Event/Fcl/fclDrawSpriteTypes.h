#ifndef FCL_DRAW_SPRITE_TYPES_H
#define FCL_DRAW_SPRITE_TYPES_H

#include "Utils.h"

// 0x14 bytes. One position/colour entry of the sprite position array.
typedef struct FclDrawSpritePosition
{
    u32 flags;            // 0x00. Fade in, fade out, waiting, finish after fade
    s16 x;                // 0x04
    s16 y;                // 0x06
    s16 startX;           // 0x08
    u8 reserved0a[2];
    s16 alpha;            // 0x0c
    s16 targetAlpha;      // 0x0e
    s16 motionFrame;      // 0x10. Also counts down while waiting
    s16 fadeFrame;        // 0x12
} FclDrawSpritePosition;

typedef char FclDrawSpritePosition_size_must_be_0x14[
    sizeof(FclDrawSpritePosition) == 0x14 ? 1 : -1];

// 0x0c bytes. One indexed animation entry in the sprite group.
typedef struct FclDrawSpriteAnimation
{
    s16 x;                // 0x00
    s16 y;                // 0x02
    s16 alpha;            // 0x04. Interpolated as a signed halfword by 0040F5D0
    s16 frames;           // 0x06. Start key delay or end key duration
    f32 scale;            // 0x08
} FclDrawSpriteAnimation;

typedef char FclDrawSpriteAnimation_size_must_be_0x0c[
    sizeof(FclDrawSpriteAnimation) == 0x0c ? 1 : -1];

/* 0x10 bytes. Pose of a title slide: the first 12 bytes have the layout of FclDrawSpriteAnimation. */
typedef struct FclTitleSlidePose
{
    s16 x;                // 0x00
    s16 y;                // 0x02
    s16 alpha;            // 0x04
    s16 frames;           // 0x06. Start key delay or end key duration
    f32 scale;            // 0x08
    s16 unk_0c;           // 0x0c
    u16 fade;             // 0x0e. 0..0xffff position of the fade
} FclTitleSlidePose;

/* 0x1c bytes. Payload of a title row that slides in and out (fclShopBgAdvanceAccessoryDiscQuadrants). */
typedef struct FclTitleSlide
{
    u32 flags;            // 0x00. Bit 0: shown, bit 1: moving
    s32 kind;             // 0x04. Index of the start/end pose pair
    FclTitleSlidePose pose; // 0x08
    s16 state;            // 0x18
    s16 counter;          // 0x1a
} FclTitleSlide;

typedef char FclTitleSlide_size_must_be_0x1c[
    sizeof(FclTitleSlide) == 0x1c ? 1 : -1];

typedef struct KwlnTask KwlnTask;

/* State shared by the background animation's init and fade callbacks. */
typedef struct FclMaestroTransition {
    u32 flags;
    u8 reserved04[2];
    s16 elapsed;
    s16 fadeIn;
    s16 fadeOut;
    KwlnTask* task;                  /* 0x0c */
} FclMaestroTransition;

typedef char FclMaestroTransition_size_must_be_0x10[
    sizeof(FclMaestroTransition) == 0x10 ? 1 : -1];

#endif
