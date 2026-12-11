#ifndef EVENT_FCL_FCLSHOPBGTYPES_H
#define EVENT_FCL_FCLSHOPBGTYPES_H

#include "type.h"

/* Shop background layers are driven by update/draw callbacks of the form
 * u32 update(u64 unused, FclShopBgObject *object, FclShopBgMessage *message): `message`
 * is NULL on a plain frame tick and carries a phase id otherwise; update returns 1 while
 * running, 2 when the layer is finished. */
typedef struct FclShopBgMessage {
    u8 pad_00[6];
    s16 type;       /* 0x06 */
} FclShopBgMessage;

typedef struct FclShopBgObject {
    u8 pad_00[0x0c];
    void *work;     /* 0x0c. Layer specific state, see the Fcl*Work types */
} FclShopBgObject;

/* One of the four fading icons of a layer. */
typedef struct FclShopBgIcon {
    u32 flags;      /* 0x00. 1 fade in, 2 fade out, 4 hold, 8 done */
    s16 x;          /* 0x04 */
    s16 y;          /* 0x06 */
    s16 startX;     /* 0x08 */
    s16 startY;     /* 0x0a */
    s16 alpha;      /* 0x0c */
    s16 baseAlpha;  /* 0x0e */
    s16 delay;      /* 0x10 */
    s16 frame;      /* 0x12 */
} FclShopBgIcon;    /* 0x14 */

typedef struct FclShopBgIconWork {
    FclShopBgIcon icon[4];  /* 0x00 */
    s16 state;              /* 0x50 */
    s16 frame;              /* 0x52 */
} FclShopBgIconWork;        /* 0x54 */

/* A 0x0c-byte sprite slot: position, alpha and a float scale. */
typedef struct FclShopBgSprite {
    s16 x;          /* 0x00 */
    s16 y;          /* 0x02 */
    s16 alpha;      /* 0x04 */
    s16 delay;      /* 0x06. Source delay or target duration */
    f32 scale;      /* 0x08 */
} FclShopBgSprite;  /* 0x0c */

/* Work of the item-info layer: ten sprite slots, then the shown item and its slot. */
typedef struct FclShopBgInfoWork {
    FclShopBgSprite sprite[10]; /* 0x00 */
    s16 itemId;                 /* 0x78 */
    u8 pad_7a[2];               /* 0x7a */
    s32 slot;                   /* 0x7c */
} FclShopBgInfoWork;

/* Work of the spinning emblem layer. */
typedef struct FclShopBgSpinPose {
    f32 start;
    f32 end;
} FclShopBgSpinPose;

typedef struct FclShopBgSpinWork {
    s16 phase;      /* 0x00 */
    s16 frame;      /* 0x02 */
    f32 angle;      /* 0x04 */
    s16 alpha;      /* 0x08 */
    s16 pose;       /* 0x0a */
} FclShopBgSpinWork;

/* Name plate shown by the selection layer: item id and rank at the end of the work. */
typedef struct FclShopBgPlate {
    s16 itemId;     /* 0x00 */
    u8 pad_02[2];   /* 0x02 */
    u8 rank;        /* 0x04 */
} FclShopBgPlate;

typedef struct FclShopBgPlateWork {
    u8 pad_00[0xa0];
    FclShopBgPlate plate;       /* 0xa0 */
} FclShopBgPlateWork;

/* Placement of one sprite of the item-info layer: offset from the slot, half-size and sprite id. */
typedef struct FclShopBgRect {
    s16 x;          /* 0x00 */
    s16 y;          /* 0x02 */
    s16 size;       /* 0x04 */
    s16 spriteId;   /* 0x06 */
} FclShopBgRect;    /* 0x08 */

typedef struct FclShopBgRectSet {
    FclShopBgRect *rect;    /* 0x00 */
    s32 count;              /* 0x04 */
} FclShopBgRectSet;         /* 0x08 */

#endif
