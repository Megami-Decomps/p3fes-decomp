#include "Event/Fcl/fclRound2Ids.h"
#include "nmCmdListIds.h"
#include "Kernel/Kwln/kwlnTask.h"






void* nmSeqNodeGetWork(NmNode* node);
void* nmSeqGetExtra();





void H_Maestro_Rewind(KwlnTask* hmaestroTask);
void H_Maestro_SetAlphaMult(KwlnTask* hmaestroTask, f32 alphaMult);







/* FUSION_EXACT_PROTOS */





void* nmSeqNodeGetWork(NmNode* node);
const char *datGetItemName(s16 id, s16 rank);

























































/* FUSION_GLOBALS */
/* Text id table of the shop background: four floats the draw call converts back. */



















/* Advance function of the BG rows that play a Maestro animation file.
 * Begins / fades the row's Maestro animation task in and out over 10 frames, returns 2 when the fade-out finished. */
// FUN_00410E70
u32 fclShopBgAdvanceMaestroRow(FclShopBgManager* work, FclShopBgLayer* row, const FclShopBgEvent* event)
{
    FclMaestroTransition* group = row->extra;

    if (event != NULL) {
        switch (fclShopMiscBgManagerControlMaestro(work, group->task, event->operation)) {
        case 1:
            H_Maestro_SetAlphaMult(group->task, 1.0f);
            break;
        case FCL_MAESTRO_OP_DEACTIVATE:
            break;
        case FCL_MAESTRO_OP_FADE_IN:
            H_Maestro_SetAlphaMult(group->task, 0.0f);
            group->flags |= FCL_MAESTRO_FADE_IN;
            group->fadeIn = 10;
            group->elapsed = 0;
            break;
        case FCL_MAESTRO_OP_FADE_OUT:
            H_Maestro_SetAlphaMult(group->task, 1.0f);
            group->flags |= FCL_MAESTRO_FADE_OUT;
            group->fadeOut = 10;
            group->elapsed = 0;
            break;
        }
        return 0;
    } else if (group->task != NULL) {
        if (kwlnTaskGetState(group->task) == KWLNTASK_STATE_DESTROY) {
            K_Assert("fclShopBGManager.c", 0x33c);
        }
        if ((group->flags & FCL_MAESTRO_FADE_IN) != 0) {
            group->elapsed++;
            H_Maestro_SetAlphaMult(group->task, (f32)(group->elapsed) / (f32)group->fadeIn);
            if (group->elapsed >= group->fadeIn) {
                group->flags &= ~1;
            }
        } else if ((group->flags & FCL_MAESTRO_FADE_OUT) != 0) {
            group->elapsed++;
            H_Maestro_SetAlphaMult(group->task, 1.0f - (f32)(group->elapsed) / (f32)group->fadeOut);
            if (group->elapsed >= group->fadeOut) {
                group->flags &= ~2;
                H_Maestro_Rewind(group->task);
                return 2;
            }
        }
        H_Maestro_IsAnimationFinished(group->task);
        return 1;
    } else {
        return 1;
    }
}

// FUN_004110E0
u32 fclShopBgDrawNone(FclShopBgManager* work, FclShopBgLayer* row)
{
    return 0;
}
// FUN_004110F0
u32 fclShopBgAdvanceMoneySync(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message)
{
    if (message != NULL) {
        switch (message->type) {
        case 0:
            break;
        case 2:
        case 4:
            fclShopMoneyNodeFade(1);
            break;
        case 1:
        case 3:
            fclShopMoneyNodeFade(0);
            break;
        case 5:
            fclShopMoneyNodeFade(2);
            break;
        case 6:
            fclShopMoneyNodeFade(3);
        }
    }
    return 1;
}

/* BG timeline row that shows and hides the guide plates (SUBTITLE node).
 * Maps the message types 5..22 to fclShopSubtitleNodeShow bits 0..17 (SUBTITLE node guide plates). */
// FUN_00411190
u32 fclShopBgAdvanceSubtitleSync(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message)
{
    if (message != NULL) {
        switch (message->type) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            break;
        case 5:
            fclShopSubtitleNodeShow(0);
            break;
        case 10:
            fclShopSubtitleNodeShow(1);
            break;
        case 6:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_BUY_LIST);
            break;
        case 11:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_BUY_QUANTITY);
            break;
        case 7:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_SELL_LIST);
            break;
        case 12:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_SELL_QUANTITY);
            break;
        case 8:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_BUY_SLIDE);
            break;
        case 13:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_BUY_FADE);
            break;
        case 9:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_SELL_SLIDE);
            break;
        case 14:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_SELL_FADE);
            break;
        case 15:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_TRADE_DEFAULT_START);
            break;
        case 16:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_TRADE_DEFAULT_END);
            break;
        case 17:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_TRADE_ALT_START);
            break;
        case 18:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_TRADE_ALT_END);
            break;
        case 19:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_FUSION_BASE_START);
            break;
        case 20:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_FUSION_BASE_END);
            break;
        case 21:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_FUSION_PERSONA_START);
            break;
        case 22:
            fclShopSubtitleNodeShow(FCL_SUBTITLE_FUSION_PERSONA_END);
        }
    }
    return 1;
}

/* BG timeline row that releases the menu nodes when an animation phase ends.
 * Message types 5..9 call the Resume helpers of the ROOT, BUY, SELL, ARMSCOMBINE and TRADE nodes with 0 (clear their
 * waiting bit). */
// Provisional name: the layout events that send BG message types 5..9 are unnamed
// FUN_00411340
u32 fclShopBgAdvanceNodeRelease(u32 unused0, FclShopBgObject *object, FclShopBgMessage *message)
{
    if (message != NULL) {
        switch (message->type) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            break;
        case 5:
            fclShopRootNodeResume(0);
            break;
        case 6:
            fclShopBuyNodeResume(0);
            break;
        case 7:
            fclShopSellNodeResume(0);
            break;
        case 8:
            fclShopArmsCombineNodeResume(0);
            break;
        case 9:
            fclShopTradeNodeResume(0);
        }
    }
    return 1;
}

static inline void fclShopBgIconFadeIn(FclShopBgIcon *icon)
{
    icon->baseAlpha = 255;
    icon->flags |= FCL_ICON_FADE_IN;
    icon->flags &= ~8;
}

static inline void fclShopBgIconFadeOut(FclShopBgIcon *icon)
{
    icon->flags |= FCL_ICON_FADE_OUT;
    icon->flags |= FCL_ICON_FINISH;
}

/* measured: 004113F0 nd 335 -> 0; keep the fade constants outside the icon loop. */
#pragma push
#pragma opt_loop_invariants on
/* BG layer step of the police box's four fading icons.
 * Row of the police-box layout (sFclShopBgDefsWeapon[0]): four icons with fade-in / fade-out flags
 * (FclShopBgIconWork). */
// FUN_004113F0
u32 fclShopBgAdvanceWeaponNameTiles(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message)
{
    FclShopBgIconWork *work = object->work;

    if (message != NULL) {
        switch (message->type) {
        case 1:
            memset(work->icon, 0, sizeof(work->icon));
            fclShopBgIconFadeIn(&work->icon[0]);
            fclShopBgIconFadeIn(&work->icon[1]);
            fclShopBgIconFadeIn(&work->icon[2]);
            fclShopBgIconFadeIn(&work->icon[3]);
            work->state = 0;
            break;
        case 2:
            break;
        case 4:
            fclShopBgIconFadeOut(&work->icon[0]);
            fclShopBgIconFadeOut(&work->icon[1]);
            fclShopBgIconFadeOut(&work->icon[2]);
            fclShopBgIconFadeOut(&work->icon[3]);
            break;
        }
    }
    switch (work->state) {
    case 0: {
        s32 i;
        s32 done;
        work->frame++;
        done = 0;
        for (i = 0; i < 4; i++) {
            FclShopBgIcon *icon = &work->icon[i];
            u32 flags = icon->flags;
            if ((flags & FCL_ICON_WAITING) != 0) {
                if ((flags & FCL_ICON_FINISH) != 0) {
                    done++;
                } else {
                    icon->delay--;
                    if (icon->delay <= 0) {
                        icon->delay = -100;
                        icon->flags &= ~4;
                        icon->flags |= FCL_ICON_FADE_IN;
                    }
                }
            } else if ((flags & FCL_ICON_FADE_IN) != 0) {
                icon->frame++;
                icon->alpha = icon->baseAlpha * icon->frame / 10;
                if (icon->frame >= 10) {
                    icon->flags &= ~1;
                    icon->alpha = icon->baseAlpha;
                    icon->frame = 0;
                }
            } else if ((flags & FCL_ICON_FADE_OUT) != 0) {
                s16 alpha;
                icon->frame++;
                alpha = icon->baseAlpha;
                icon->alpha = alpha - alpha * icon->frame / 10;
                if (icon->frame >= 10) {
                    icon->flags &= ~2;
                    icon->flags |= FCL_ICON_WAITING;
                    icon->alpha = 0;
                    icon->frame = 0;
                    icon->delay = 126;
                }
            }
        }
        if (done >= 4) {
            work->state = 1;
            return 2;
        }
        break;
    }
    case 1:
    case 2:
        break;
    }
    return 1;
}
#pragma pop
#pragma opt_loop_invariants reset

/* Draw the police box's four fading icons.
 * Draw callback of the same row: fclDrawPackSprite for sprites 0x61..0x64 at each icon's position and alpha. */
// FUN_00411710
u32 fclShopBgDrawWeaponNameTiles(u32 unused0, FclShopBgObject *object)
{
    FclShopBgIconWork *work = object->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        FclShopBgIcon *icon = &work->icon[i];
        fclDrawPackSprite(icon->x, icon->y, 0.0f, icon->alpha, i + 0x61, 0);
    }
    return 0;
}

typedef struct {
    FclShopBgIcon icon[5];
    s16 state;
    s16 frame;
} FclShopBgBadgeWork;

static inline void fclShopBgIconReset(FclShopBgIcon *icon)
{
    icon->flags |= FCL_ICON_WAITING;
    icon->flags &= ~8;
}

static inline void fclShopBgBadgeSet(FclShopBgIcon *icon, s16 x, s16 y, s16 delay)
{
    icon->startX = x;
    icon->x = x;
    icon->startY = y;
    icon->y = y;
    icon->baseAlpha = 255;
    icon->delay = delay;
    icon->flags |= FCL_ICON_WAITING;
    icon->flags |= FCL_ICON_FADE_IN;
    icon->flags &= ~8;
}

/* BG layer step of the police box's five drifting badge sprites.
 * Row sFclShopBgDefsWeapon[1] (104 bytes): five badge sprites that begin at set positions, drift by a per-sprite
 * vector scaled by (255 - alpha) and fade out with a sine curve. */
// FUN_00411790
u32 fclShopBgAdvanceWeaponBadges(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message)
{
    FclShopBgBadgeWork *work = object->work;
    RwV2d drift[5] = {{-5.932f, -2.8f}, {-6.132f, 2.732f}, {-6.132f, 2.732f}, {-7.04f, -2.0f}, {-7.04f, -2.0f}};

    if (message != NULL) {
        switch (message->type) {
        case 2:
            break;
        case 5:
            work->state = 0;
            work->frame = 0;
            memset(work->icon, 0, sizeof(work->icon));
            fclShopBgBadgeSet(&work->icon[0], 0x1bf0, 0x3d0, 2);
            fclShopBgBadgeSet(&work->icon[1], 0xb10, 0x310, 6);
            fclShopBgBadgeSet(&work->icon[2], 0x1fe0, 0xfe0, 0);
            break;
        case 10:
            fclShopBgIconFadeOut(&work->icon[0]);
            fclShopBgIconFadeOut(&work->icon[1]);
            fclShopBgIconFadeOut(&work->icon[2]);
            break;
        case 6:
            work->state = 0;
            work->frame = 0;
            memset(work->icon, 0, sizeof(work->icon));
            fclShopBgIconReset(&work->icon[0]);
            fclShopBgIconReset(&work->icon[1]);
            fclShopBgIconReset(&work->icon[2]);
            fclShopBgBadgeSet(&work->icon[3], 0x1ae0, 0x270, 2);
            fclShopBgBadgeSet(&work->icon[4], 0x740, 0x16f0, 6);
            break;
        case 11:
            fclShopBgIconFadeOut(&work->icon[3]);
            fclShopBgIconFadeOut(&work->icon[4]);
            break;
        case 7:
            work->state = 0;
            work->frame = 0;
            memset(work->icon, 0, sizeof(work->icon));
            fclShopBgIconReset(&work->icon[0]);
            fclShopBgIconReset(&work->icon[1]);
            fclShopBgIconReset(&work->icon[2]);
            fclShopBgBadgeSet(&work->icon[3], 0x19a0, 0x2a0, 2);
            fclShopBgBadgeSet(&work->icon[4], 0x740, 0x1730, 6);
            break;
        case 12:
            fclShopBgIconFadeOut(&work->icon[3]);
            fclShopBgIconFadeOut(&work->icon[4]);
            break;
        }
    }
    switch (work->state) {
    case 0: {
        s32 i;
        s32 done = 0;
        for (i = 0; i < 5; i++) {
            FclShopBgIcon *icon = &work->icon[i];
            if ((icon->flags & FCL_ICON_WAITING) != 0) {
                if ((icon->flags & FCL_ICON_FINISH) != 0) {
                    done++;
                } else {
                    if (--icon->delay <= 0) {
                        icon->delay = 0;
                        icon->flags &= ~4;
                        icon->flags |= FCL_ICON_FADE_IN;
                        icon->x = icon->startX;
                        icon->y = icon->startY;
                    }
                }
            } else {
                s16 delay = ++icon->delay;
                RwV2d *motion;
                if (delay >= 80) {
                    if ((icon->flags & FCL_ICON_FADE_OUT) == 0) {
                        icon->flags |= FCL_ICON_FADE_OUT;
                    }
                }
                motion = &drift[i];
                icon->x = (s16)(icon->x + ((255 - icon->alpha) * (64.0f * motion->x)) / 255.0f);
                icon->y = (s16)(icon->y + ((255 - icon->alpha) * (64.0f * motion->y)) / 255.0f);
                if ((icon->flags & FCL_ICON_FADE_IN) != 0) {
                    icon->frame++;
                    icon->alpha = icon->baseAlpha * icon->frame / 10;
                    if (icon->frame >= 10) {
                        icon->flags &= ~1;
                        icon->alpha = icon->baseAlpha;
                        icon->frame = 0;
                    }
                } else if ((icon->flags & FCL_ICON_FADE_OUT) != 0) {
                    s16 alpha;
                    icon->frame++;
                    alpha = icon->baseAlpha;
                    icon->alpha = (s16)(alpha - alpha * sinf(gHalfPi * icon->frame / 14.0f));
                    if (icon->frame >= 14) {
                        icon->flags &= ~2;
                        icon->flags |= FCL_ICON_WAITING;
                        icon->alpha = 0;
                        icon->frame = 0;
                        icon->delay = 25;
                    }
                }
            }
        }
        if (done >= 5) {
            work->state = 1;
            return 2;
        }
        break;
    }
    case 1:
    case 2:
        break;
    }
    return 1;
}

/* measured: 00411EE0 nd 8 -> 0; keep the sprite ID load before rotation and origin setup. */
#pragma push
#pragma opt_propagation off
/* Draw the police box's drifting badge sprites.
 * Draw callback of that row: sprites {103, 102, 102, 104, 104} scaled 1.07 (fclDrawPackSpriteExKeepStates). */
// FUN_00411EE0
u32 fclShopBgDrawWeaponBadges(u32 unused, FclShopBgObject *object)
{
    FclShopBgIcon *work = object->work;
    s32 spriteIds[5] = {103, 102, 102, 104, 104};
    s32 i;

    for (i = 0; i < 5; i++) {
        FclShopBgIcon *icon = &work[i];
        if (icon->alpha != 0) {
            s32 x;
            s32 y;
            f32 depth;
            u8 alpha;
            s32 spriteId;
            f32 rotation;
            f32 scale;
            s32 flags;
            s32 originX;
            s32 originY;

            if (i == 3) {
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)SCE_GS_SET_TEST(1, 6, 0, 2, 0, 0, 1, 1));
                fclDrawTexturedRect(0x102, 0x1d, 0.0f, 0x80, 2, 0, 1);
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
                RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)SCE_GS_SET_TEST(1, 6, 0, 0, 0, 0, 1, 3));
            }
            x = icon->x >> 4;
            y = icon->y >> 4;
            depth = 1.0f;
            alpha = icon->alpha;
            spriteId = spriteIds[i];
            rotation = 0.0f;
            flags = 0;
            originX = 0;
            originY = 0;
            scale = 1.07f;
            fclDrawPackSpriteExKeepStates(x, y, depth, alpha, spriteId, flags, originX, originY, rotation, scale, scale);
        }
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void *)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
    return 0;
}
#pragma pop
#pragma opt_propagation reset

/* The first pose supplies the starting values; the second supplies the target
 * and its duration. Both shop background phases run this same interpolation. */
#define FCL_SHOP_BG_ADVANCE(work, poses, spriteCount, i, done) \
    do { \
        for (i = 0; (i) < (spriteCount); i++) { \
            FclShopBgSprite *sprite = &(work)->sprite[i]; \
            s16 delay = sprite->delay; \
            if ((work)->frame >= delay) { \
                s32 elapsed = (work)->frame - delay; \
                FclShopBgSprite *from = &(poses)[0][i]; \
                s16 *durationField = &(poses)[1][i].delay; \
                s16 duration = (poses)[1][i].delay; \
                if (elapsed <= duration) { \
                    s16 x = from->x; \
                    s16 y; \
                    s16 alpha; \
                    f32 scale; \
                    sprite->x = (s16)(x + (f32)(elapsed * ((poses)[1][i].x - x)) / duration); \
                    y = from->y; \
                    sprite->y = (s16)(y + (f32)(elapsed * ((poses)[1][i].y - y)) / *durationField); \
                    alpha = from->alpha; \
                    sprite->alpha = (s16)(alpha + (f32)(elapsed * ((poses)[1][i].alpha - alpha)) / *durationField); \
                    scale = from->scale; \
                    sprite->scale = scale + (f32)elapsed * ((poses)[1][i].scale - scale) / *durationField; \
                } else { \
                    done++; \
                } \
            } \
        } \
    } while (0)

typedef struct {
    FclShopBgSprite sprite[5];
    s16 state;
    s16 frame;
} FclShopBgKeyWork5;

typedef struct {
    FclShopBgSprite sprite[4];
    s16 state;
    s16 frame;
} FclShopBgKeyWork4;

typedef struct {
    FclShopBgSprite sprite[3];
    s16 state;
    s16 frame;
} FclShopBgKeyWork3;

/* measured: 004120A0 nd 124 -> 0; retain the typed pose stride and phase counters. */
#pragma push
#pragma opt_loop_invariants on
/* BG layer step of the pharmacy's five animated sprites.
 * Interpolates five sprite slots between key poses (appear / hide tables) over the track. */
// FUN_004120A0
u32 fclShopBgAdvanceDrugstoreLayer(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message)
{
    FclShopBgKeyWork5 *work = object->work;
    FclShopBgSprite appear[2][5] = {
        {
            {24, 183, 0, 10, 1.0f},
            {-32, 0, 0, 9, 1.0f},
            {24, 123, 0, 0, 1.5f},
            {24, 123, 0, 0, 1.5f},
            {24, 123, 0, 0, 1.5f},
        },
        {
            {24, 183, 255, 12, 1.0f},
            {0, 0, 255, 3, 1.0f},
            {24, 183, 255, 12, 1.0f},
            {24, 183, 255, 12, 1.0f},
            {24, 183, 255, 12, 1.0f},
        },
    };
    FclShopBgSprite disappear[2][5] = {
        {
            {24, 183, 255, 0, 1.0f},
            {0, 0, 255, 0, 1.0f},
            {24, 183, 255, 0, 1.0f},
            {24, 183, 255, 0, 1.0f},
            {24, 183, 255, 0, 1.0f},
        },
        {
            {14, 173, 0, 5, 1.20000005f},
            {0, 0, 0, 4, 1.0f},
            {14, 173, 0, 5, 1.20000005f},
            {14, 173, 0, 5, 1.20000005f},
            {14, 173, 0, 5, 1.20000005f},
        },
    };

    if (message != NULL) {
        switch (message->type) {
        case 1:
            memcpy(work->sprite, appear[0], sizeof(work->sprite));
            work->state = 0;
            work->frame = 0;
            break;
        case 2:
            break;
        case 4:
            memcpy(work->sprite, disappear[0], sizeof(work->sprite));
            work->state = 2;
            work->frame = 0;
            break;
        }
    }
    switch (work->state) {
    case 0: {
        s32 i;
        s32 done;
        work->frame++;
        done = 0;
        FCL_SHOP_BG_ADVANCE(work, appear, 5, i, done);
        if (done >= 5) {
            work->state = 1;
            work->frame = 0;
        }
        return 0;
    }
    case 1:
        break;
    case 2: {
        s32 done;
        s32 i;
        work->frame++;
        done = 0;
        FCL_SHOP_BG_ADVANCE(work, disappear, 5, i, done);
        if (done >= 5) {
            work->state = 1;
            work->frame = 0;
            return 2;
        }
        return 0;
    }
    }
    return 1;
}
#pragma pop
#pragma opt_loop_invariants reset

/* opt_propagation off keeps the per-argument locals in source order; with it on the compiler
   loads the alpha byte after the sprite id (measured against retail). */
#pragma push
#pragma opt_propagation off
// FUN_00412580
u32 fclShopBgDrawDrugstoreLayer(u32 unused0, FclShopBgObject *object)
{
    FclShopBgSprite *work = object->work;
    s32 i;

    for (i = 0; i < 5; i++) {
        FclShopBgSprite *sprite = &work[i];
        f32 scale = sprite->scale;
        s32 x = sprite->x;
        s32 y = sprite->y;
        f32 depth = 0.0f;
        u8 alpha = sprite->alpha;
        s32 spriteId = i + 0x51;
        fclDrawPackSpriteEx(x, y, depth, alpha, spriteId, 0, 0, 0, 0.0f, scale, scale);
    }
    return 0;
}
#pragma pop

/* measured: 00412610 nd 124 -> 0; keep the shared pose-stride computation loop invariant. */
#pragma push
#pragma opt_loop_invariants on
/* BG layer step of the company shop's four animated sprites. */
// Provisional name: the Advance half was not ablated itself; layout 3 is the Journey school store only, The Answer shop 3 was not visited
// FUN_00412610
u32 fclShopBgAdvanceSchoolStoreKanji(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message)
{
    FclShopBgKeyWork4 *work = object->work;
    FclShopBgSprite appear[2][4] = {
        {
            {-64, 300, 0, 0, 1.0f},
            {-64, 300, 0, 1, 1.0f},
            {-64, 300, 0, 2, 1.0f},
            {0, 0, 0, 12, 1.0f},
        },
        {
            {0, 0, 255, 10, 1.0f},
            {0, 0, 255, 10, 1.0f},
            {0, 0, 255, 10, 1.0f},
            {0, 0, 255, 1, 1.0f},
        },
    };
    FclShopBgSprite disappear[2][4] = {
        {
            {0, 0, 255, 2, 1.0f},
            {0, 0, 255, 1, 1.0f},
            {0, 0, 255, 0, 1.0f},
            {0, 0, 0, 0, 1.0f},
        },
        {
            {300, -64, 255, 10, 1.0f},
            {300, -64, 255, 10, 1.0f},
            {300, -64, 255, 10, 1.0f},
            {0, 0, 0, 1, 1.0f},
        },
    };

    if (message != NULL) {
        switch (message->type) {
        case 1:
            memcpy(work->sprite, appear[0], sizeof(work->sprite));
            work->state = 0;
            work->frame = 0;
            break;
        case 2:
            break;
        case 4:
            memcpy(work->sprite, disappear[0], sizeof(work->sprite));
            work->state = 2;
            work->frame = 0;
            break;
        }
    }
    switch (work->state) {
    case 0: {
        s32 i;
        s32 done;
        work->frame++;
        done = 0;
        FCL_SHOP_BG_ADVANCE(work, appear, 4, i, done);
        if (done >= 4) {
            work->state = 1;
            work->frame = 0;
        }
        return 0;
    }
    case 1:
        break;
    case 2: {
        s32 done;
        s32 i;
        work->frame++;
        done = 0;
        FCL_SHOP_BG_ADVANCE(work, disappear, 4, i, done);
        if (done >= 4) {
            work->state = 1;
            work->frame = 0;
            return 2;
        }
        return 0;
    }
    }
    return 1;
}
#pragma pop
#pragma opt_loop_invariants reset

// Provisional name: layout 3 is the Journey school store only, The Answer shop 3 was not visited; the logo is 4 sprites for 3 glyphs, the fourth (shadow / outline) was not told apart
// FUN_00412AF0
u32 fclShopBgDrawSchoolStoreKanji(u32 unused0, FclShopBgObject *object)
{
    FclShopBgSprite *work = object->work;
    s32 ids[4] = {38, 37, 36, 35};
    s32 i;

    for (i = 0; i < 4; i++) {
        FclShopBgSprite *sprite = &work[i];
        f32 scale = sprite->scale;
        s32 x = sprite->x;
        s32 y = sprite->y;
        f32 depth = 0.0f;
        u8 alpha = sprite->alpha;
        s32 spriteId = ids[i];
        fclDrawPackSpriteEx(x, y, depth, alpha, spriteId, 0, 0, 0, 0.0f, scale, scale);
    }
    return 0;
}

/* One sprite of the title spin: where it sits, how long it holds, and its angle. */
typedef struct FclTitleSpinKey {
    s16 x;              /* 0x00 */
    s16 y;              /* 0x02 */
    s16 alpha;          /* 0x04 */
    s16 duration;       /* 0x06. Frames the tween takes */
    f32 angle;          /* 0x08 */
} FclTitleSpinKey;

typedef struct FclTitleSpinWork {
    FclTitleSpinKey keys[10];   /* 0x00. Current state of each sprite */
    s16 mode;                   /* 0x78. 0 tweens, 1 rotates */
    s16 timer;                  /* 0x7a */
    s32 index;                  /* 0x7c. Phase: keys set index >> 1, from/to group index & 1 */
} FclTitleSpinWork;

typedef struct FclTitleSpinSet {
    FclTitleSpinKey *keys;
    u32 size;                   /* Bytes of the first group, four per sprite */
} FclTitleSpinSet;

/* measured: fclShopBgAdvanceSchoolStoreSpinTiles edits 45 -> 38 with opt_loop_invariants on (the rotate loop's pi/2 and zero are hoisted as in retail); the pi/2 is the pooled literal in the loop (hoisted after the zero, as retail numbers them: 6 -> 0), not a copy of the global. */
#pragma push
#pragma opt_loop_invariants on
/* BG layer step of the company shop's spinning emblems. */
// Provisional name: the Advance half was not ablated itself (the tiles frozen); layout 3 is the Journey school store only, The Answer shop 3 was not visited
// FUN_00412BC0
u32 fclShopBgAdvanceSchoolStoreSpinTiles(FclShopBgManager *unused, FclShopBgLayer *row, const FclShopBgEvent *event)
{
    FclTitleSpinWork *work = row->extra;
    FclTitleSpinKey keysA[40] = {
        {-64, 300, 0, 0, 6.1959186f}, {-64, 300, 0, 0, 5.934119f}, {-64, 300, 0, 0, 0.6981317f}, {-64, 300, 0, 0, 1.2217305f}, {-64, 300, 0, 0, 0.17453292f}, {-64, 300, 0, 0, 5.2359877f}, {-64, 300, 0, 0, 6.0213857f}, {-64, 300, 0, 0, 0.87266463f}, {-64, 300, 0, 0, 1.5707964f}, {-64, 300, 0, 0, 0.6981317f},
        {0, 0, 255, 10, 0.006544985f}, {0, 0, 255, 10, 0.010471975f}, {0, 0, 255, 10, 0.05235988f}, {0, 0, 255, 10, 0.01308997f}, {0, 0, 255, 10, 0.008726646f}, {0, 0, 255, 10, 0.03926991f}, {0, 0, 255, 10, 0.010471975f}, {0, 0, 255, 10, 0.010471975f}, {0, 0, 255, 10, 0.034906585f}, {0, 0, 255, 10, 0.006544985f},
        {0, 0, 255, 0, 6.1959186f}, {0, 0, 255, 0, 5.934119f}, {0, 0, 255, 0, 0.6981317f}, {0, 0, 255, 0, 1.2217305f}, {0, 0, 255, 0, 0.17453292f}, {0, 0, 255, 0, 5.2359877f}, {0, 0, 255, 0, 6.0213857f}, {0, 0, 255, 0, 0.87266463f}, {0, 0, 255, 0, 1.5707964f}, {0, 0, 255, 0, 0.6981317f},
        {300, -64, 0, 10, 6.1959186f}, {300, -64, 0, 10, 5.934119f}, {300, -64, 0, 10, 0.6981317f}, {300, -64, 0, 10, 1.2217305f}, {300, -64, 0, 10, 0.17453292f}, {300, -64, 0, 10, 5.2359877f}, {300, -64, 0, 10, 6.0213857f}, {300, -64, 0, 10, 0.87266463f}, {300, -64, 0, 10, 1.5707964f}, {300, -64, 0, 10, 0.6981317f},
    };
    FclTitleSpinKey keysB[24] = {
        {-64, 300, 0, 0, 6.0213857f}, {-64, 300, 0, 0, 5.846853f}, {-64, 300, 0, 0, 0.5235988f}, {-64, 300, 0, 0, 0.08726646f}, {-64, 300, 0, 0, 1.2217305f}, {-64, 300, 0, 0, 0.5235988f},
        {0, 0, 255, 10, 0.008726646f}, {0, 0, 255, 10, 0.01308997f}, {0, 0, 255, 10, 0.03926991f}, {0, 0, 255, 10, 0.0074799825f}, {0, 0, 255, 10, 0.034906585f}, {0, 0, 255, 10, 0.05235988f},
        {0, 0, 255, 0, 6.1959186f}, {0, 0, 255, 0, 5.934119f}, {0, 0, 255, 0, 0.6981317f}, {0, 0, 255, 0, 1.2217305f}, {0, 0, 255, 0, 0.17453292f}, {0, 0, 255, 0, 5.2359877f},
        {300, -64, 0, 10, 6.1959186f}, {300, -64, 0, 10, 5.934119f}, {300, -64, 0, 10, 0.6981317f}, {300, -64, 0, 10, 1.2217305f}, {300, -64, 0, 10, 0.17453292f}, {300, -64, 0, 10, 5.2359877f},
    };
    s32 i;
    s32 j;
    s32 index;
    FclTitleSpinSet *set;
    FclTitleSpinKey *from;
    FclTitleSpinKey *to;
    FclTitleSpinKey *keys;
    s32 count;
    s32 done;
    s32 scene;
    s32 group;
    FclTitleSpinSet sets[2] = {{keysA, 40}, {keysB, 24}};

    if (event != NULL) {
        switch (event->operation) {
        case 1:
            index = 0;
            break;
        case FCL_BG_OP_EXIT:
            index = 1;
            break;
        case FCL_SCHOOL_KANJI_BUY_IN:
            index = 2;
            break;
        case FCL_SCHOOL_KANJI_BUY_OUT:
            index = 3;
            break;
        }
        work->index = index;
        set = &sets[index >> 1];
        keys = set->keys;
        count = set->size >> 2;
        scene = index & 1;
        group = scene * 2;
        memcpy(work, keys + group * count, count * sizeof(FclTitleSpinKey));
        work->mode = 0;
        work->timer = 0;
    }
    index = work->index;
    switch (work->mode) {
    case 0:
        set = &sets[index >> 1];
        keys = set->keys;
        count = set->size >> 2;
        work->timer++;
        done = 0;
        i = 0;
        scene = index & 1;
        group = scene * 2;
        to = keys + (group + 1) * count;
        from = keys + group * count;
        for (; i < count; i++) {
            FclTitleSpinKey *key = &work->keys[i];

            if (work->timer >= key->duration) {
                s32 n = work->timer - key->duration;

                if (n <= to[i].duration) {
                    key->x = from[i].x + (f32)(n * (to[i].x - from[i].x)) / to[i].duration;
                    key->y = from[i].y + (f32)(n * (to[i].y - from[i].y)) / to[i].duration;
                    key->alpha = from[i].alpha + (f32)(n * (to[i].alpha - from[i].alpha)) / to[i].duration;
                } else {
                    done++;
                }
            }
        }
        if (done >= count) {
            work->mode = 1;
            work->timer = 0;
            if (scene != 0) {
                return 2;
            }
        }
        return 0;
    case 1:
        set = &sets[index >> 1];
        keys = set->keys;
        count = set->size >> 2;
        j = 0;
        scene = index & 1;
        group = scene * 2;
        to = keys + (group + 1) * count;
        for (; j < count; j++) {
            FclTitleSpinKey *key = &work->keys[j];

            key->angle += to[j].angle;
            if (key->angle < 0.0f) {
                key->angle += 1.5707964f;
            }
        }
        break;
    }
    return 1;
}
#pragma opt_loop_invariants reset
#pragma pop

#pragma opt_propagation off
/* W442: MATCH at 400/400 via the interleaved FUN_0040e3f0_i2f1i3f3 alias, the
 * gRadToDegFactor2 extern, and scalar staging of x/y/zero/color/z/one. */
// FUN_00413010
u32 fclShopBgDrawSchoolStoreSpinTiles(u32 unused0, FclShopBgObject *object)
{
    FclShopBgInfoWork *work = object->work;
    FclShopBgRect large[10] = {
        { 620, 140, 95, 40 }, { 595, 250, 85, 50 }, { 510, 255, 50, 47 }, { 570, 340, 70, 43 }, { 490, 320, 100, 49 },
        { 540, 395, 50, 44 }, { 485, 445, 70, 51 }, { 415, 360, 80, 41 }, { 380, 405, 40, 48 }, { 395, 485, 85, 45 },
    };
    FclShopBgRect small[6] = {
        { 630, 205, 95, 40 }, { 605, 300, 75, 42 }, { 550, 305, 50, 47 }, { 550, 375, 100, 49 }, { 480, 420, 50, 47 },
        { 705, 375, 70, 43 },
    };
    FclShopBgRectSet set[2] = { { 0, 10 }, { 0, 6 } };
    FclShopBgRect *rect;
    s32 count;
    s32 i;

    set[0].rect = large;
    set[1].rect = small;
    rect = set[work->slot >> 1].rect;
    count = set[work->slot >> 1].count;
    for (i = 0; i < count; i++) {
        FclShopBgSprite *sprite = &work->sprite[i];
        FclShopBgRect *r = &rect[i];
        s32 size = r->size;
        s32 half = size >> 1;
        s32 x = sprite->x + r->x - size;
        s32 y = sprite->y + r->y - size;
        f32 depth = 0.0f;
        u8 alpha = sprite->alpha;
        s32 spriteId = r->spriteId;
        f32 rotation = gRadToDegFactor2 * sprite->scale;
        fclDrawPackSpriteEx(x, y, depth, alpha, spriteId, 0, half, half, rotation, 1.0f, 1.0f);
    }
    return 0;
}

#pragma opt_propagation reset
/* measured: 004131A0 nd 124 -> 0; retain the typed pose stride and phase counters. */
#pragma push
#pragma opt_loop_invariants on
/* BG layer step of the antique shop's three animated sprites. */
// FUN_004131A0
u32 fclShopBgAdvanceAntiqueTitleGlyphs(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message)
{
    FclShopBgKeyWork3 *work = object->work;
    FclShopBgSprite appear[2][3] = {
        {
            {50, 45, 0, 7, 45.0f},
            {-50, -45, 0, 7, 45.0f},
            {0, 0, 0, 1, 1.0f},
        },
        {
            {50, 45, 255, 8, 0.0f},
            {-50, -45, 255, 8, 0.0f},
            {0, 0, 255, 8, 1.0f},
        },
    };
    FclShopBgSprite disappear[2][3] = {
        {
            {0, 0, 255, 0, 1.0f},
            {0, 0, 255, 0, 1.0f},
            {0, 0, 255, 0, 1.0f},
        },
        {
            {0, 0, 0, 5, 1.0f},
            {0, 0, 0, 5, 1.0f},
            {0, 0, 0, 5, 1.0f},
        },
    };

    if (message != NULL) {
        switch (message->type) {
        case 1:
            memcpy(work->sprite, appear[0], sizeof(work->sprite));
            work->state = 0;
            work->frame = 0;
            break;
        case 2:
            break;
        case 4:
            memcpy(work->sprite, disappear[0], sizeof(work->sprite));
            work->state = 2;
            work->frame = 0;
            break;
        }
    }
    switch (work->state) {
    case 0: {
        s32 i;
        s32 done;
        work->frame++;
        done = 0;
        FCL_SHOP_BG_ADVANCE(work, appear, 3, i, done);
        if (done >= 3) {
            work->state = 1;
            work->frame = 0;
        }
        return 0;
    }
    case 1:
        break;
    case 2: {
        s32 done;
        s32 i;
        work->frame++;
        done = 0;
        FCL_SHOP_BG_ADVANCE(work, disappear, 3, i, done);
        if (done >= 3) {
            work->state = 1;
            work->frame = 0;
            return 2;
        }
        return 0;
    }
    }
    return 1;
}
#pragma pop
#pragma opt_loop_invariants reset

// W415 census: 8 calls exactly match retail; cosf/sinf aliases resolve to 0x0052e6d8/0x0052e878, so no source defect was found.
/* measured: 00413680 nd 29 -> 0; retain the shared pair of sprite IDs and draw-argument staging. */
#pragma push
#pragma opt_propagation off
/* Draw the antique shop's three animated sprites. */
// FUN_00413680
u32 fclShopBgDrawAntiqueTitleGlyphs(u32 unused, FclShopBgObject *object)
{
    FclShopBgSprite *work = object->work;
    s16 ids[6] = {244, 246, 245, 241, 243, 242};
    s32 i;

    for (i = 0; i < 3; i++) {
        FclShopBgSprite *sprite = &work[i];
        const s16 *id;
        if (i < 2) {
            f32 angle = 0.017453292f * sprite->scale;
            s16 centerX = sprite->x;
            s32 x = (s32)((f32)centerX - ((f32)centerX * cosf(angle) + (f32)sprite->y * sinf(angle)));
            s32 y;
            f32 depth;
            u8 alpha;
            s32 spriteId;

            y = (s32)((f32)sprite->y - ((f32)-sprite->x * sinf(angle) + (f32)sprite->y * cosf(angle)));
            id = &ids[i];
            depth = 0.0f;
            alpha = sprite->alpha;
            spriteId = *id;
            fclDrawPackSprite(x, y, depth, alpha, spriteId, 0);
            depth = 0.0f;
            alpha = sprite->alpha;
            spriteId = id[3];
            fclDrawPackSprite(x, y, depth, alpha, spriteId, 0);
        } else {
            f32 scale = sprite->scale;
            s32 x;
            s32 y;
            f32 depth;
            u8 alpha;
            s32 spriteId;

            id = &ids[i];
            x = sprite->x;
            y = sprite->y;
            depth = 0.0f;
            alpha = sprite->alpha;
            spriteId = *id;
            fclDrawPackSpriteEx(x, y, depth, alpha, spriteId, 0, 0, 0, depth, scale, scale);
            scale = sprite->scale;
            x = sprite->x;
            y = sprite->y;
            depth = 0.0f;
            alpha = sprite->alpha;
            spriteId = id[3];
            fclDrawPackSpriteEx(x, y, depth, alpha, spriteId, 0, 0, 0, depth, scale, scale);
        }
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset

// W418 negative: declaring fGpffffad18 extern instead of defining it left nd356/obj532 unchanged (window 560); neutral and rejected.
/* BG layer step of the antique shop's spinning emblem. */
// FUN_004138E0
u32 fclShopBgAdvanceAntiqueSpin(u32 unused, FclShopBgObject *object, const FclShopBgMessage *message)
{
    FclShopBgSpinWork *work = object->work;
    FclShopBgSpinPose poses[1] = { { -0.7853982f, 0.0f } };

    if (message != NULL && message->type != 2) {
        switch (message->type) {
        case 5:
            work->pose = 0;
            work->angle = poses[0].start;
            work->alpha = 0;
            work->phase = 0;
            work->frame = 0;
            break;
        case 10:
            work->pose = 0;
            work->angle = poses[0].end;
            work->alpha = 255;
            work->phase = 2;
            work->frame = 0;
            break;
        }
    }
    switch (work->phase) {
    case 0: {
        s16 frame = ++work->frame;
        s16 variant = work->pose;
        const FclShopBgSpinPose *pose = &poses[variant];
        f32 end = poses[variant].end;
        work->angle = pose->start + ((f32)frame * (end - pose->start)) / 8.0f;
        work->alpha = (s16)(s32)((f32)(frame * 255) / 8.0f);
        if (frame >= 8) {
            work->phase = 1;
            work->frame = 0;
        }
        return 0;
    }
    case 1:
        break;
    case 2: {
        s16 frame = ++work->frame;
        s16 variant = work->pose;
        const FclShopBgSpinPose *pose = &poses[variant];
        f32 end = poses[variant].end;
        work->angle = pose->start + ((f32)frame * (end - pose->start)) / 6.0f;
        work->alpha = (s16)(s32)(255.0f + (f32)(frame * -255) / 6.0f);
        if (frame >= 6) {
            work->phase = 1;
            work->frame = 0;
            return 2;
        }
        return 0;
    }
    }
    return 1;
}

#pragma push
#pragma opt_propagation off
// FUN_00413B10
u32 fclShopBgDrawAntiqueSpin(u32 unused0, FclShopBgObject *object)
{
    FclShopBgSpinWork *work = object->work;
    f32 depth = 0.0f;
    u8 alpha = work->alpha;
    f32 rotation = gRadToDegFactor2 * work->angle;
    f32 scale = 1.0f;

    fclDrawPackSpriteEx(0, 0, depth, alpha, 0x68, 0, 0x74, 0x7d, rotation, scale, scale);
    return 0;
}
#pragma pop




// W419 negative: DAT_006b1190 array/absolute alias changed fclShopBgAdvanceAntiqueSubmenuDecorations nd986/object1404 to nd990/object1408 (window1424; rate .702279 -> .703125); regressed and reverted.
typedef struct FclShopBgDrawRow {
    s16 x;
    s16 y;
    s16 alpha;
    s16 frames;
    f32 scale;
} FclShopBgDrawRow;

typedef struct FclShopBgLayerWork {
    FclShopBgDrawRow parts[6];
    u8 pad_48[0x30];
    FclShopItem item;   /* 0x78. Selected item shown by the nameplate */
    s16 phase;
    s16 frame;
    s32 mode;
} FclShopBgLayerWork;

typedef struct FclShopBgFrameSet {
    FclShopBgDrawRow *frames;
    u32 frameCount;
} FclShopBgFrameSet;

static inline void fclShopBgSeedPose(FclShopBgDrawRow *live, FclShopBgFrameSet *layouts, s32 mode)
{
    FclShopBgFrameSet *layout = &layouts[mode >> 1];
    FclShopBgDrawRow *frames = layout->frames;
    s32 parts = layout->frameCount / 4;
    s32 pose = (mode & 1) * 2;

    frames += pose * parts;
    memcpy(live, frames, parts * sizeof(FclShopBgDrawRow));
}

/* BG layer step of the antique shop's submenu decorations and headings (phase 3 rows; layouts 0 fusion base item, 1 fusion
 * candidate columns, 2 fusion confirm, 3 generic BUY, 4 item trade, 5 card trade).
 * Reads the shop state through nmSeqNodeGetWork(fclShopGetContext). */
// FUN_00413B70
u32 fclShopBgAdvanceAntiqueSubmenuDecorations(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event)
{
    FclShopBgLayerWork *work = row->extra;
    FclShopBgDrawRow layoutA[12] = {
        {60, 0, 0, 0, 1.0f}, {60, 0, 0, 2, 1.0f}, {100, 0, 0, 0, 1.0f},
        {0, 0, 255, 4, 1.0f}, {0, 0, 255, 5, 1.0f}, {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f},
        {-50, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutB[24] = {
        {0, 0, 0, 0, 1.0f}, {50, 0, 0, 0, 1.0f}, {60, 0, 0, 1, 1.0f}, {40, 0, 0, 4, 1.0f}, {80, 0, 0, 5, 1.0f}, {100, 0, 0, 2, 1.0f},
        {0, 0, 255, 5, 1.0f}, {0, 0, 255, 5, 1.0f}, {0, 0, 255, 4, 1.0f}, {0, 0, 255, 5, 1.0f}, {0, 0, 255, 5, 1.0f}, {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f},
        {-100, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutC[4] = {
        {100, 0, 0, 0, 1.0f},
        {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {-100, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutD[4] = {
        {60, 0, 0, 0, 1.0f},
        {0, 0, 255, 4, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {-50, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutE[8] = {
        {60, 0, 0, 0, 1.0f}, {100, 0, 0, 1, 1.0f},
        {0, 0, 255, 4, 1.0f}, {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f},
        {-50, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutF[8] = {
        {60, 0, 0, 0, 1.0f}, {100, 0, 0, 1, 1.0f},
        {0, 0, 255, 4, 1.0f}, {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f},
        {-50, 0, 0, 5, 1.0f}, {-100, 0, 0, 5, 1.0f},
    };
    FclShopBgFrameSet layouts[6] = {{NULL, 12}, {NULL, 24}, {NULL, 4}, {NULL, 4}, {NULL, 8}, {NULL, 8}};
    s32 mode;

    layouts[0].frames = layoutA;
    layouts[1].frames = layoutB;
    layouts[2].frames = layoutC;
    layouts[3].frames = layoutD;
    layouts[4].frames = layoutE;
    layouts[5].frames = layoutF;
    if (event != NULL) {
        s32 mode = event->operation - 23;
        work->mode = mode;
        if (event->operation == FCL_ANTIQUE_DECOR_ENTER_PERSONAS || event->operation == FCL_ANTIQUE_DECOR_LEAVE_PERSONAS) {
            FclShopMain *main = nmSeqGetExtra(fclShopGetContext());
            FclShopSeqWork *itemWindow = nmSeqNodeGetWork(main->nodes[FCL_SHOP_NODE_ARMSCOMBINE - 1]);
            FclShopListNode *entry = ((FclShopListMeta *)itemWindow->seq->list.cursor->obj)->data;
            memcpy(&work->item, &entry->item, sizeof(work->item));
        }
        switch (event->operation) {
        case FCL_ANTIQUE_DECOR_ENTER_BASE:
        case FCL_ANTIQUE_DECOR_ENTER_PERSONAS:
        case FCL_ANTIQUE_DECOR_ENTER_PREVIEW:
        case FCL_ANTIQUE_DECOR_ENTER_BUY:
        case FCL_ANTIQUE_DECOR_ENTER_TRADE_DEFAULT:
        case FCL_ANTIQUE_DECOR_ENTER_TRADE_ALT:
        {
            fclShopBgSeedPose(work->parts, layouts, mode);
            work->phase = 0;
            work->frame = 0;
            break;
        }
        case FCL_ANTIQUE_DECOR_LEAVE_BASE:
        case FCL_ANTIQUE_DECOR_LEAVE_PERSONAS:
        case FCL_ANTIQUE_DECOR_LEAVE_PREVIEW:
        case FCL_ANTIQUE_DECOR_LEAVE_BUY:
        case FCL_ANTIQUE_DECOR_LEAVE_TRADE_DEFAULT:
        case FCL_ANTIQUE_DECOR_LEAVE_TRADE_ALT:
        {
            fclShopBgSeedPose(work->parts, layouts, mode);
            work->phase = 0;
            work->frame = 0;
            break;
        }
        }
    }
    mode = work->mode;
    switch (work->phase) {
    case 0: {
        FclShopBgFrameSet *layout = &layouts[mode >> 1];
        FclShopBgDrawRow *frames = layout->frames;
        s32 parts = layout->frameCount / 4;
        s32 i;
        s32 completed;
        s32 fadeOut;
        s32 startPose;
        s32 endPose;
        FclShopBgDrawRow *start;
        FclShopBgDrawRow *end;

        work->frame++;
        completed = 0;
        i = 0;
        fadeOut = mode & 1;
        startPose = fadeOut * 2;
        endPose = startPose + 1;
        end = &frames[endPose * parts];
        start = &frames[startPose * parts];
        for (; i < parts; i++) {
            FclShopBgDrawRow *live = &work->parts[i];
            if (work->frame >= live->frames) {
                s32 elapsed = work->frame - live->frames;
                FclShopBgDrawRow *finish = &end[i];
                s16 *duration = &finish->frames;
                if (elapsed <= finish->frames) {
                    FclShopBgDrawRow *initial = &start[i];
                    live->x = (s16)(s32)((f32)initial->x + (f32)(elapsed * (finish->x - initial->x)) / (f32)finish->frames);
                    live->y = (s16)(s32)((f32)initial->y + (f32)(elapsed * (finish->y - initial->y)) / (f32)*duration);
                    live->alpha = (s16)(s32)((f32)initial->alpha + (f32)(elapsed * (finish->alpha - initial->alpha)) / (f32)*duration);
                    live->scale = initial->scale + ((f32)elapsed * (finish->scale - initial->scale)) / (f32)*duration;
                } else {
                    completed++;
                }
            }
        }
        if (completed >= parts) {
            work->phase = 1;
            work->frame = 0;
            if (fadeOut) {
                return 2;
            }
        }
        return 0;
    }
    case 1:
        break;
    }
    return 1;
}


#pragma push
// FUN_00414100
void fclShopBgDrawAntiqueFusionBaseItemHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x23, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x24, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x25, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x27, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x29, 0);
}

// Provisional name: where the right flourish sits; the shots were taken at fixed flips of the route
// FUN_004141E0
void fclShopBgDrawAntiqueFusionBaseRightFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x, y, depth, alpha, 0x81, 0);
    fclDrawPackSprite(x, y, depth, alpha, 0x82, 0);
}


// FUN_00414280
void fclShopBgDrawAntiqueFusionBaseLowerFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0xf9, y + 0x12a, depth, alpha, 0x2f, 0);
    fclDrawPackSprite(x + 0xf9, y + 0x12a, depth, alpha, 0x30, 0);
}

// FUN_00414320
void fclShopBgDrawAntiqueFusionCandidateColumns(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    f32 dimmed;

    fclDrawPackSprite(x + 0x20, y + 0x65, depth, alpha, 0x92, 0);
    fclDrawPackSprite(x + 0x20, y + 0x65, depth, alpha, 0x8d, 0);
    dimmed = 0.2f * (f32)alpha;
    fclDrawPackSprite(x + 0x20, y + 0x65, depth, dimmed, 0x8e, 0);
    fclDrawPackSprite(x + 0x20, y + 0x65, depth, dimmed, 0x8f, 0);
    fclDrawPackSprite(x + 0x20, y + 0x65, depth, alpha, 0x90, 0);
    fclDrawPackSprite(x + 0x20, y + 0x65, depth, alpha, 0x91, 0);
}

// FUN_00414500
void fclShopBgDrawAntiqueFusionResultHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0x178, y + 0x5c, depth, alpha, 0x99, 0);
    fclDrawPackSprite(x + 0x178, y + 0x5c, depth, alpha, 0x9a, 0);
    fclDrawPackSprite(x + 0x178, y + 0x5c, depth, alpha, 0x9b, 0);
    fclDrawPackSprite(x + 0x178, y + 0x5c, depth, alpha, 0x9c, 0);
}

// FUN_004145F0
void fclShopBgDrawAntiqueFusionPersonaHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x - 0xc, y - 0xe, depth, alpha, 0x93, 0);
    fclDrawPackSprite(x - 0xc, y - 0xe, depth, alpha, 0x94, 0);
    fclDrawPackSprite(x - 0xc, y - 0xe, depth, alpha, 0x95, 0);
}

// FUN_004146B0
void fclShopBgDrawAntiqueFusionMaterialHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0xf8, y - 1, depth, alpha, 0x96, 0);
    fclDrawPackSprite(x + 0xf8, y - 1, depth, alpha, 0x97, 0);
    fclDrawPackSprite(x + 0xf8, y - 1, depth, alpha, 0x98, 0);
}

// Provisional name: what the piece draws; the layout it belongs to (layer 1 layout 1) was not shown
// FUN_00414770
void fclShopBgDrawAntiqueLayer1ItemNameBox(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    FclShopBgLayerWork *work = row->extra;
    const char *name;

    fclDrawPackSprite(x + 0x139, y + 0x27, depth, alpha, 0x8a, 0);
    fclDrawPackSprite(x + 0x139, y + 0x27, depth, alpha, 0x8b, 0);
    fclDrawPackSprite(x + 0x139, y + 0x27, depth, alpha, 0x8c, 0);
    fclDrawPackSprite(x + 0x16a, y + 0x2a, 0.0f, alpha, 0, (u8)work->item.attrs * 2 + 1);
    name = datGetItemName(work->item.id, 2);
    frFontDrawText(x + 0x18a, y + 0x2c, 0.0f, alpha | 0xffffff00, 6, 1, name, 0, 0);
}

// Provisional name: Its relation to nearby text and panels is unconfirmed
// FUN_004148B0
void fclShopBgDrawAntiqueFusionCandidateNotch(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0xf9, y + 0x11d, depth, alpha, 0x2d, 0);
    fclDrawPackSprite(x + 0xf9, y + 0x11d, depth, alpha, 0x2e, 0);
}

// FUN_00414950
void fclShopBgDrawAntiqueFusionConfirmLowerFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0xf9, y + 0x12f, depth, alpha, 0x2b, 0);
    fclDrawPackSprite(x + 0xf9, y + 0x12f, depth, alpha, 0x2c, 0);
}

#pragma push
// Provisional name: The generic BUY path of the antique shop is unwitnessed (shop presets tried omit the row)
// FUN_004149F0
void fclShopBgDrawAntiqueBuyLayoutItemHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x23, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x24, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x26, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x28, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x29, 0);
}
#pragma pop

// FUN_00414AD0
void fclShopBgDrawAntiqueItemTradeHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x23, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x24, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x25, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x27, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x29, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0xd7, 0);
}

// FUN_00414BD0
void fclShopBgDrawAntiqueItemTradeLowerFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0x122, y + 0xde, depth, alpha, 0x2b, 0);
    fclDrawPackSprite(x + 0x122, y + 0xde, depth, alpha, 0x2c, 0);
}

// FUN_00414C70
void fclShopBgDrawAntiqueCardTradeHeading(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x23, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x24, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x25, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x27, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0x2a, 0);
    fclDrawPackSprite(x - 6, y - 10, 0.0f, alpha, 0xd7, 0);
}
#pragma pop

// FUN_00414D70
void fclShopBgDrawAntiqueCardTradeLowerFlourish(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0x122, y + 0xde, depth, alpha, 0x2b, 0);
    fclDrawPackSprite(x + 0x122, y + 0xde, depth, alpha, 0x2c, 0);
}

typedef void (*FclShopBgDrawCallback)(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY);

typedef struct FclShopBgDrawCallbacks {
    FclShopBgDrawCallback* function;
    s32 count;
} FclShopBgDrawCallbacks;

typedef struct FclShopBgSingleDraw {
    FclShopBgDrawCallback draw;
} FclShopBgSingleDraw;

/* Draw the antique shop's submenu decorations and headings. */
// FUN_00414E10
u32 fclShopBgDrawAntiqueSubmenuDecorations(FclShopBgManager *title, FclShopBgLayer *row)
{
    FclShopBgLayerWork *work = row->extra;
    static FclShopBgSingleDraw defaultDrawC = {fclShopBgDrawAntiqueFusionConfirmLowerFlourish};
    static FclShopBgSingleDraw defaultDrawD = {fclShopBgDrawAntiqueBuyLayoutItemHeading};
    FclShopBgSingleDraw layoutC;
    FclShopBgSingleDraw layoutD;
    FclShopBgDrawCallback layoutA[3] = {fclShopBgDrawAntiqueFusionBaseItemHeading, fclShopBgDrawAntiqueFusionBaseRightFlourish, fclShopBgDrawAntiqueFusionBaseLowerFlourish};
    FclShopBgDrawCallback layoutB[6] = {fclShopBgDrawAntiqueFusionCandidateColumns, fclShopBgDrawAntiqueFusionResultHeading, fclShopBgDrawAntiqueFusionPersonaHeading,
                                   fclShopBgDrawAntiqueFusionMaterialHeading, fclShopBgDrawAntiqueLayer1ItemNameBox, fclShopBgDrawAntiqueFusionCandidateNotch};
    FclShopBgDrawCallback *draw;
    s32 count;
    s32 i;

    layoutC = defaultDrawC;
    layoutD = defaultDrawD;
    {
        FclShopBgDrawCallback layoutE[2] = {fclShopBgDrawAntiqueItemTradeHeading, fclShopBgDrawAntiqueItemTradeLowerFlourish};
        FclShopBgDrawCallback layoutF[2] = {fclShopBgDrawAntiqueCardTradeHeading, fclShopBgDrawAntiqueCardTradeLowerFlourish};
        FclShopBgDrawCallbacks layouts[6] = {{NULL, 3}, {NULL, 6}, {NULL, 1}, {NULL, 1}, {NULL, 2}, {NULL, 2}};

        layouts[0].function = layoutA;
        layouts[1].function = layoutB;
        layouts[2].function = &layoutC.draw;
        layouts[3].function = &layoutD.draw;
        layouts[4].function = layoutE;
        layouts[5].function = layoutF;
        draw = layouts[work->mode >> 1].function;
        count = layouts[work->mode >> 1].count;
        for (i = 0; i < count; i++) {
            FclShopBgDrawRow *entry = &work->parts[i];
            f32 scale = entry->scale;
            draw[i](title, row, entry->x, entry->y, 0, entry->alpha, 0, 0, 0.0f, scale, scale);
        }
        return 0;
    }
}

typedef struct FclShopBgModeDrawWork {
    FclShopBgDrawRow parts[3];
    u8 pad_24[0x70];
    s16 phase;
    s16 frame;
    s32 mode;
} FclShopBgModeDrawWork;

/* BG layer step of the antique shop's three background layers (phase 0). */
// FUN_00414FE0
u32 fclShopBgAdvanceAntiqueBackdropGroups(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event)
{
    FclShopBgModeDrawWork *work = row->extra;
    FclShopBgDrawRow layoutA[4] = {
        {-100, 0, 0, 0, 1.0f},
        {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {-100, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutB[8] = {
        {-48, 0, 0, 0, 1.0f}, {-80, 0, 0, 1, 1.0f},
        {0, 0, 255, 5, 1.0f}, {0, 0, 255, 4, 1.0f},
        {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f},
        {0, 0, 0, 5, 1.0f}, {0, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutC[12] = {
        {-48, 0, 0, 0, 1.0f}, {-80, 0, 0, 1, 1.0f}, {60, 0, 0, 2, 1.0f},
        {0, 0, 255, 5, 1.0f}, {0, 0, 255, 4, 1.0f}, {0, 0, 255, 4, 1.0f},
        {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f},
        {0, 0, 0, 5, 1.0f}, {0, 0, 0, 5, 1.0f}, {0, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutD[4] = {
        {100, 0, 0, 0, 1.0f},
        {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {0, 0, 0, 5, 1.0f},
    };
    FclShopBgDrawRow layoutE[8] = {
        {-48, 0, 0, 0, 1.0f}, {-80, 0, 0, 1, 1.0f},
        {0, 0, 255, 5, 1.0f}, {0, 0, 255, 4, 1.0f},
        {0, 0, 255, 0, 1.0f}, {0, 0, 255, 0, 1.0f},
        {0, 0, 0, 5, 1.0f}, {0, 0, 0, 5, 1.0f},
    };
    FclShopBgFrameSet layouts[5] = {{NULL, 4}, {NULL, 8}, {NULL, 12}, {NULL, 4}, {NULL, 8}};
    s32 mode;

    layouts[0].frames = layoutA;
    layouts[1].frames = layoutB;
    layouts[2].frames = layoutC;
    layouts[3].frames = layoutD;
    layouts[4].frames = layoutE;
    if (event != NULL) {
        work->phase = 0;
        work->frame = 0;
        switch (event->operation) {
        case FCL_ANTIQUE_BACKDROP_ROOT_IN:
            work->mode = 0;
            break;
        case FCL_ANTIQUE_BACKDROP_ROOT_OUT:
            work->mode = 1;
            break;
        case FCL_ANTIQUE_BACKDROP_FUSION_PICK_IN:
            work->mode = 2;
            break;
        case FCL_ANTIQUE_BACKDROP_FUSION_PICK_OUT:
            work->mode = 3;
            break;
        case FCL_ANTIQUE_BACKDROP_TRADE_IN:
            work->mode = 4;
            break;
        case FCL_ANTIQUE_BACKDROP_TRADE_OUT:
            work->mode = 5;
            break;
        case FCL_ANTIQUE_BACKDROP_PREVIEW_IN:
            work->mode = 6;
            break;
        case FCL_ANTIQUE_BACKDROP_PREVIEW_OUT:
            work->mode = 7;
            break;
        case FCL_ANTIQUE_BACKDROP_BUY_IN:
            work->mode = 8;
            break;
        case FCL_ANTIQUE_BACKDROP_BUY_OUT:
            work->mode = 9;
            break;
        }
        fclShopBgSeedPose(work->parts, layouts, work->mode);
    }
    mode = work->mode;
    switch (work->phase) {
    case 0: {
        FclShopBgFrameSet *layout = &layouts[mode >> 1];
        FclShopBgDrawRow *frames = layout->frames;
        s32 parts = layout->frameCount / 4;
        s32 i;
        s32 completed;
        s32 fadeOut;
        s32 startPose;
        s32 endPose;
        FclShopBgDrawRow *start;
        FclShopBgDrawRow *end;

        work->frame++;
        completed = 0;
        i = 0;
        fadeOut = mode & 1;
        startPose = fadeOut * 2;
        endPose = startPose + 1;
        end = &frames[endPose * parts];
        start = &frames[startPose * parts];
        for (; i < parts; i++) {
            FclShopBgDrawRow *live = &work->parts[i];
            if (work->frame >= live->frames) {
                s32 elapsed = work->frame - live->frames;
                FclShopBgDrawRow *finish = &end[i];
                const s16 *duration = &finish->frames;
                if (elapsed <= finish->frames) {
                    FclShopBgDrawRow *initial = &start[i];
                    live->x = (s16)(s32)((f32)initial->x + (f32)(elapsed * (finish->x - initial->x)) / (f32)finish->frames);
                    live->y = (s16)(s32)((f32)initial->y + (f32)(elapsed * (finish->y - initial->y)) / (f32)*duration);
                    live->alpha = (s16)(s32)((f32)initial->alpha + (f32)(elapsed * (finish->alpha - initial->alpha)) / (f32)*duration);
                    live->scale = initial->scale + ((f32)elapsed * (finish->scale - initial->scale)) / (f32)*duration;
                } else {
                    completed++;
                }
            }
        }
        if (completed >= parts) {
            work->phase = 1;
            work->frame = 0;
            if (fadeOut) {
                return 2;
            }
        }
        return 0;
    }
    case 1:
        break;
    }
    return 1;
}

// Provisional name: No specific canvas element beyond two shaded background pieces is verified
// FUN_004154E0
void fclShopBgDrawAntiqueMenuShadedPanels(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    float alpha;

    alpha = (float)fade * 0.5f;
    fclDrawPackSpriteEx(x, y, (float)depth, (u8)alpha, 0x5a, 0, 0, 0, 0.0f, 2.5f, 2.5f);
    fclDrawPackSpriteEx(x, y + 0xd8, (float)depth, (u8)alpha, 0x5b, 0, 0, 0, 0.0f, 2.5f, 2.5f);
}
// FUN_00415650
void fclShopBgDrawAntiqueFusionShadedPanels(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    float alpha;

    alpha = (float)fade * 0.5f;
    fclDrawPackSpriteEx(x, y, (float)depth, (u8)alpha, 0x5c, 0, 0, 0, 0.0f, 2.5f, 2.5f);
    fclDrawPackSpriteEx(x, y + 0x196, (float)depth, (u8)alpha, 0x5d, 0, 0, 0, 0.0f, 2.5f, 2.5f);
}


// FUN_004157C0
void fclShopBgDrawAntiqueFusionSpiralBackdrop(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0x2c, y + 100, depth, alpha, 0x5e, 0);
    fclDrawPackSprite(x - 0x14, y + 0x32, depth, alpha, 0x5f, 0);
    fclDrawPackSprite(x - 0x1a, y + 0xb8, depth, alpha, 0x60, 0);
}

// Provisional name: Reuse of the same parts elsewhere is not ruled out; "Trade" reflects the known dispatch
// FUN_00415880
void fclShopBgDrawAntiqueTradeShadedPanels(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 fade, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    float alpha;

    alpha = (float)fade * 0.5f;
    fclDrawPackSpriteEx(x, y, (float)depth, (u8)alpha, 0x61, 0, 0, 0, 0.0f, 2.5f, 2.5f);
    fclDrawPackSpriteEx(x, y + 0x132, (float)depth, (u8)alpha, 0x62, 0, 0, 0, 0.0f, 2.5f, 2.5f);
    fclDrawPackSpriteEx(x, y + 0x197, (float)depth, (u8)alpha, 99, 0, 0, 0, 0.0f, 2.5f, 2.5f);
}

// FUN_00415A70
void fclShopBgDrawAntiqueTradeSpiralBackdrop(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0x5b, y + 0x31, depth, alpha, 0x65, 0);
    fclDrawPackSprite(x - 0x14, y + 0x2f, depth, alpha, 0x66, 0);
    fclDrawPackSprite(x - 0x26, y + 0x95, depth, alpha, 0x67, 0);
}

// Provisional name: Its content role or attachment is not identified beyond the draw offset
// FUN_00415B30
void fclShopBgDrawAntiqueTradeSideScrollwork(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0x191, y + 0x96, depth, alpha, 100, 0);
}

// FUN_00415B70
void fclShopBgDrawAntiqueFusionConfirmScrollwork(FclShopBgManager *title, FclShopBgLayer *row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclDrawPackSprite(x + 0x160, y + 0x5c, depth, alpha, 0x69, 0);
    fclDrawPackSprite(x + 0x160, y + 0x5c, depth, alpha, 0x6a, 0);
    fclDrawPackSprite(x + 0x160, y + 0x5c, depth, alpha, 0x6b, 0);
}

/* Draw the antique shop's three background layers. */
// FUN_00415C30
u32 fclShopBgDrawAntiqueBackdropGroups(FclShopBgManager *title, FclShopBgLayer *row)
{
    FclShopBgModeDrawWork *work = row->extra;
    FclShopBgDrawCallback layoutA[1] = {fclShopBgDrawAntiqueMenuShadedPanels};
    FclShopBgDrawCallback layoutB[2] = {fclShopBgDrawAntiqueFusionShadedPanels, fclShopBgDrawAntiqueFusionSpiralBackdrop};
    FclShopBgDrawCallback layoutC[3] = {fclShopBgDrawAntiqueTradeShadedPanels, fclShopBgDrawAntiqueTradeSpiralBackdrop, fclShopBgDrawAntiqueTradeSideScrollwork};
    FclShopBgDrawCallback layoutD[1] = {fclShopBgDrawAntiqueFusionConfirmScrollwork};
    FclShopBgDrawCallback layoutE[2] = {fclShopBgDrawAntiqueTradeShadedPanels, fclShopBgDrawAntiqueTradeSpiralBackdrop};
    FclShopBgDrawCallbacks layouts[5] = {{NULL, 1}, {NULL, 2}, {NULL, 3}, {NULL, 1}, {NULL, 2}};
    FclShopBgDrawCallback *draw;
    s32 count;
    s32 index;

    layouts[0].function = layoutA;
    layouts[1].function = layoutB;
    layouts[2].function = layoutC;
    layouts[3].function = layoutD;
    layouts[4].function = layoutE;
    draw = layouts[work->mode >> 1].function;
    count = layouts[work->mode >> 1].count;
    for (index = 0; index < count; index++) {
        FclShopBgDrawRow *entry = &work->parts[index];
        f32 scale = entry->scale;
        draw[index](title, row, entry->x, entry->y, 0, entry->alpha, 0, 0, 0.0f, scale, scale);
    }
    return 0;
}

// W419 negative: DAT_006b1710 array/absolute alias changed fclShopBgAdvanceAntiqueComparison nd524/object1116 to nd724/object1120 (window1152; rate .469534 -> .646429); regressed and reverted.
typedef struct FclShopLandmarkDate {
    u16 flags;
    s8 month;
    s8 day;
    u8 pad_04[0x18];
} FclShopLandmarkDate;

typedef struct FclShopBgComparisonWork {
    FclShopBgDrawRow parts[6];
    s16 phase;
    s16 frame;
    s32 mode;
    FclShopItem bought;
    DatPersonaWork persona;
    FclShopItem equipped;
    FclShopLandmarkDate date;
} FclShopBgComparisonWork;

typedef struct FclShopLandmarkMenuWork {
    FclShopSeqWork sequence;
    FclShopLandmarkDate date;
    FclShopItem equipped;
} FclShopLandmarkMenuWork;

/* BG layer step of the antique shop's weapon-fusion comparison plates. */
// FUN_00415DC0
u32 fclShopBgAdvanceAntiqueComparison(FclShopBgManager *title, FclShopBgLayer *row, const FclShopBgEvent *event)
{
    FclShopBgComparisonWork *work = row->extra;
    FclShopBgDrawRow poses[24] = {
        {0, 0, 0, 0, 1.0f},
        {0, 0, 0, 0, 1.0f},
        {200, 0, 0, 6, 1.0f},
        {0, 0, 0, 0, 1.0f},
        {0, 0, 0, 0, 1.0f},
        {-150, -80, 0, 10, 1.0f},
        {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 8, 1.0f},
        {0, 0, 255, 5, 1.0f},
        {0, 0, 255, 8, 1.0f},
        {0, 0, 255, 6, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {0, 0, 255, 0, 1.0f},
        {0, 0, 0, 5, 1.0f},
        {0, 0, 0, 5, 1.0f},
        {0, 0, 0, 5, 1.0f},
        {0, 0, 0, 5, 1.0f},
        {0, 0, 0, 5, 1.0f},
        {0, 0, 0, 5, 1.0f},
    };
    FclShopBgFrameSet layouts[1] = {{NULL, 24}};
    s32 mode;
    s16 phase;

    layouts[0].frames = poses;
    if (event != NULL) {
        if (event->operation == 1) {
            work->mode = 0;
        } else if (event->operation == FCL_BG_OP_EXIT) {
            work->mode = 1;
        }
        switch (event->operation) {
        case 1: {
            FclShopMain *main;
            FclShopLandmarkMenuWork *menu;
            FclShopSkillNode *personaEntry;
            FclShopListNode *itemEntry;

            work->phase = 0;
            work->frame = 0;
            main = nmSeqGetExtra(fclShopGetContext());
            menu = nmSeqNodeGetWork(main->nodes[FCL_SHOP_NODE_ARMSCOMBINE - 1]);
            memcpy(&work->equipped, &menu->equipped, sizeof(work->equipped));
            memcpy(&work->date, &menu->date, sizeof(work->date));
            personaEntry = ((FclShopListMeta *)menu->sequence.extra->list.cursor->obj)->data;
            memcpy(&work->persona, personaEntry->persona, sizeof(work->persona));
            itemEntry = ((FclShopListMeta *)menu->sequence.seq->list.cursor->obj)->data;
            memcpy(&work->bought, &itemEntry->item, sizeof(work->bought));
            break;
        }
        case FCL_BG_OP_EXIT:
            work->phase = 0;
            work->frame = 0;
            break;
        case FCL_BG_OP_DEACTIVATE:
            break;
        }
        {
            s32 mode = work->mode;
            FclShopBgFrameSet *layout = &layouts[mode >> 1];
            FclShopBgDrawRow *frames = layout->frames;
            s32 parts = layout->frameCount / 4;
            s32 i = 0;
            s32 pose = (mode & 1) * 2;
            s32 offset = pose * parts;
            for (; i < parts; i++) {
                memcpy(&work->parts[i], &frames[i + offset], sizeof(FclShopBgDrawRow));
            }
        }
    }
    mode = work->mode;
    phase = work->phase;
    switch (phase) {
    case 0: {
        FclShopBgFrameSet *layout = &layouts[mode >> 1];
        FclShopBgDrawRow *frames = layout->frames;
        s32 parts = layout->frameCount / 4;
        s32 completed;
        s32 i;
        s32 fadeOut;
        s32 startPose;
        s32 endPose;
        FclShopBgDrawRow *start;
        FclShopBgDrawRow *end;

        work->frame++;
        completed = 0;
        i = 0;
        fadeOut = mode & 1;
        startPose = fadeOut * 2;
        endPose = startPose + 1;
        end = &frames[endPose * parts];
        start = &frames[startPose * parts];
        for (; i < parts; i++) {
            FclShopBgDrawRow *live = &work->parts[i];
            if (work->frame >= live->frames) {
                s32 elapsed = work->frame - live->frames;
                FclShopBgDrawRow *finish = &end[i];
                s16 *duration = &finish->frames;
                if (elapsed <= finish->frames) {
                    FclShopBgDrawRow *initial = &start[i];
                    live->x = (s16)(s32)((f32)initial->x + (f32)(elapsed * (finish->x - initial->x)) / (f32)finish->frames);
                    live->y = (s16)(s32)((f32)initial->y + (f32)(elapsed * (finish->y - initial->y)) / (f32)*duration);
                    live->alpha = (s16)(s32)((f32)initial->alpha + (f32)(elapsed * (finish->alpha - initial->alpha)) / (f32)*duration);
                    live->scale = initial->scale + ((f32)elapsed * (finish->scale - initial->scale)) / (f32)*duration;
                } else {
                    completed++;
                }
            }
        }
        if (completed >= parts) {
            work->phase = 1;
            work->frame = 0;
            if (fadeOut) {
                return 2;
            }
        }
        return 0;
    }
    case 1:
        return 1;
    case 2:
        return 2;
    default:
        return 1;
    }
}

// FUN_00416240
void fclShopBgDrawComparisonBoughtItem(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    FclShopBgComparisonWork *work = row->extra;
    FclShopItem *bought = &work->bought;
    s32 left = x + 0x38;
    s32 top = y + 0x2b;
    const char* name;

    fclDrawPackSprite(left, top, depth, alpha, 0xa4, 0);
    fclDrawPackSprite(left, top, depth, alpha, 0xa5, 0);
    fclDrawPackSprite(left + 0xb, top + 0x12, 0.0f, alpha, 0, (u8)bought->attrs * 2);
    name = datGetItemName(bought->id, (s8)bought->kind);
    frFontDrawText(left + 0x2b, top + 0x14, 0.0f, alpha | 0xffffff00U, 5, 1, name, 0, 0);
    {
        s32 borderX = x - 0x15;
        s32 borderY = y - 0x1a;
        fclDrawPackSprite(borderX, borderY, depth, alpha, 0xa1, 0);
        fclDrawPackSprite(borderX, borderY, depth, alpha, 0xa2, 0);
        fclDrawPackSprite(borderX, borderY, depth, alpha, 0xa3, 0);
    }
}

static char sFclShopBgNumberFormat[4] = "%d"; // 007CDA50

/* Draws the persona box (arcana icon, level, name) of the comparison layer.
 * Frame sprites 0xa9-0xae, the arcana icon of work->persona, its level number and name (gDatPersonaNames) */
// FUN_004163F0
void fclShopBgDrawComparisonPersona(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    FclShopBgComparisonWork *work = row->extra;
    DatPersonaWork *persona = &work->persona;
    s32 left = x + 0x14e;
    s32 top = y + 0x2b;
    char text[8];

    fclDrawPackSprite(left, top, depth, alpha, 0xa9, 0);
    fclDrawPackSprite(left, top, depth, alpha, 0xaa, 0);
    fclDrawPackSprite(left, top + 1, depth, alpha, 0xab, 0);
    fclDrawPackSprite(left, top + 1, depth, alpha, 0xac, 0);
    fclDrawPackSprite(left, top, depth, alpha, 0xad, 0);
    fclDrawPackSprite(left, top, depth, alpha, 0xae, 0);
    fclDrawPackSprite(left + 0x58, top + 7, 0.0f, alpha, 3, (gPersonaTable[persona->id].arcana - 1) * 2 + 1);

    sprintf(text, sFclShopBgNumberFormat, persona->level);
    if (persona->level < 10) {
        fclDrawNumber(left + 0x47, top + 0x24, 0.0f, alpha, 2, text, FCL_NUMBER_ALIGN_CENTER);
    } else {
        fclDrawNumber(left + 0x42, top + 0x24, 0.0f, alpha, 2, text, FCL_NUMBER_ALIGN_CENTER);
    }
    frFontDrawTextWidthScaled(left + 0x60, top + 0x1b, 0.0f, alpha | 0xffffff00U, 5, 1,
                 gDatPersonaNames[persona->id].text, 0, 0x78);
    {
        s32 borderX = x + 0x143;
        s32 borderY = y + 0xd;
        fclDrawPackSprite(borderX, borderY, depth, alpha, 0xa6, 0);
        fclDrawPackSprite(borderX, borderY, depth, alpha, 0xa7, 0);
        fclDrawPackSprite(borderX, borderY, depth, alpha, 0xa8, 0);
    }
}

// FUN_004166D0
void fclShopBgDrawComparisonEquippedItem(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    FclShopBgComparisonWork *work = row->extra;
    FclShopItem *equipped = &work->equipped;
    const char *name;

    fclDrawPackSprite(x + 0x7b, y + 100, 0.0f, alpha, 0xaf, 0);
    fclDrawPackSprite(x + 0x7b, y + 100, 0.0f, alpha, 0xb0, 0);
    fclDrawPackSprite(x + 0xcb, y + 0x76, 0.0f, alpha, 4, (u8)equipped->attrs * 2 + 1);
    name = datGetItemName(equipped->id, 2);
    frFontDrawText(x + 0xed, y + 0x79, 0.0f, alpha | 0xffffff00, 6, 1, name, 0, 0);
}

/* measured: 004167D0 nd 9 -> 0. */
#pragma push
#pragma opt_propagation off
/* Draws the stat comparison (new vs. equipped) of the comparison layer.
 * Stat numbers of the bought and equipped items side by side (bought->stat[0..], equipped->stat[0..]) with frame
 * sprites 0xb1-0xb7 */
// FUN_004167D0
void fclShopBgDrawComparisonStats(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    FclShopBgComparisonWork *work = row->extra;
    FclShopPairRow offsets[2] = {{133, 13}, {203, 13}};
    FclShopItem* bought;
    FclShopItem* equipped;
    char text[8];
    s32 equippedX;
    s16 equippedY;
    s16 equippedXOffset;

    bought = &work->bought;
    equipped = &work->equipped;
    fclDrawPackSprite(x + 0x17d, y + 0x97, depth, alpha, 0xb1, 0);
    fclDrawPackSprite(x + 0x17d, y + 0x97, depth, alpha, 0xb2, 0);
    fclDrawPackSprite(x + 0x17d, y + 0x97, depth, alpha, 0xb5, 0);
    fclDrawPackSprite(x + 0x1ed, y + 0x9f, depth, alpha, 5, (u8)equipped->attrs);
    fclDrawPackSprite(x + 0x17d, y + 0x97, depth, alpha, 0xb3, 0);
    fclDrawPackSprite(x + 0x17d, y + 0x97, depth, alpha, 0xb4, 0);

    fclDrawPackSprite(x + 0x17d, y + 0xb3, depth, alpha, 0xb5, 0);
    if ((u8)bought->attrs != 13) {
        sprintf(text, sFclShopBgNumberFormat, bought->stat[0]);
        fclDrawNumber(x + 0x17d + offsets[0].first, y + 0xb3 + offsets[0].second, 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
    } else {
        fclDrawPackSprite(x + 0x17d, y + 0xb3, depth, alpha, 0xb7, 0);
    }
    fclDrawPackSprite(x + 0x17d, y + 0xb3, depth, alpha, 0xb6, 0);
    sprintf(text, sFclShopBgNumberFormat, equipped->stat[0]);
    equippedY = offsets[1].second;
    equippedXOffset = offsets[1].first;
    equippedX = x + 0x17d + equippedXOffset;
    fclDrawNumber(equippedX, y + 0xb3 + equippedY, 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);

    fclDrawPackSprite(x + 0x17d, y + 0xcf, depth, alpha, 0xb5, 0);
    if ((u8)bought->attrs != 13) {
        sprintf(text, sFclShopBgNumberFormat, bought->stat[1]);
        fclDrawNumber(x + 0x17d + offsets[0].first, y + 0xcf + offsets[0].second, 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
    } else {
        fclDrawPackSprite(x + 0x17d, y + 0xcf, depth, alpha, 0xb7, 0);
    }
    fclDrawPackSprite(x + 0x17d, y + 0xcf, depth, alpha, 0xb6, 0);
    sprintf(text, sFclShopBgNumberFormat, equipped->stat[1]);
    fclDrawNumber(equippedX, y + 0xcf + equippedY, 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
}
#pragma pop
#pragma opt_propagation reset

// FUN_00416B90
void fclShopBgDrawComparisonDescription(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    FclShopItem *equipped;
    float fade;

    FclShopBgComparisonWork *work = row->extra;

    equipped = &work->equipped;
    fade = 0.82f * (float)(int)alpha;
    fclDrawPackSprite(x + 0x126, y + 0xf5, (float)depth, (u8)fade, 0xf8, 0);
    fclDrawPackSprite(x + 0x126, y + 0xf5, (float)depth, (u8)fade, 0xf9, 0);
    nmHelpMessageDraw(x + 0x148, y + 0xf9, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM_WITH_EFFECT,
                 FCL_SHOP_PACK_WORD(equipped->id, equipped->effect));
}

/* Draws the date (month, day, weekday) in the comparison layer.
 * Frame sprites 0xba-0xc0 and the month / day sprites (6 / 7 frames) and weekday of work->date (FclShopLandmarkDate) */
// FUN_00416D20
void fclShopBgDrawComparisonDate(FclShopBgManager* title, FclShopBgLayer* row, s32 x, s32 y, s32 depth, s32 alpha, s32 flags, s32 part, f32 rotation, f32 scaleX, f32 scaleY)
{
    FclShopBgComparisonWork *work = row->extra;
    FclShopLandmarkDate *date = &work->date;
    s8 month;
    s8 day;
    f32 weekdayDepth;

    fclDrawPackSprite(x - 7, y + 0x47, depth, alpha, 0xba, 0);
    fclDrawPackSprite(x - 7, y + 0x47, depth, alpha, 0xbb, 0);
    fclDrawPackSprite(x - 7, y + 0x47, depth, alpha, 0xbc, 0);
    fclDrawPackSprite(x - 7, y + 0x47, depth, alpha, 0xbd, 0);
    fclDrawPackSprite(x - 7, y + 0x47, depth, alpha, 0xbe, 0);
    fclDrawPackSprite(x - 7, y + 0x47, depth, alpha, 0xbf, 0);
    fclDrawPackSprite(x - 7, y + 0x47, depth, alpha, 0xc0, 0);

    month = date->month;
    if (month < 10) {
        fclDrawPackSprite(x + 0x1d, y + 0x9c, depth, alpha, 6, month);
    } else {
        fclDrawPackSprite(x + 0xc, y + 0x9c, depth, alpha, 6, month / 10);
        fclDrawPackSprite(x + 0x21, y + 0x9c, depth, alpha, 6, date->month % 10);
    }
    day = date->day;
    if (day < 10) {
        fclDrawPackSprite(x + 0x5f, y + 0x9f, depth, alpha, 7, day);
    } else {
        fclDrawPackSprite(x + 0x50, y + 0x9f, depth, alpha, 7, day / 10);
        fclDrawPackSprite(x + 0x6a, y + 0x9f, depth, alpha, 7, date->day % 10);
    }
    weekdayDepth = depth;
    fclDrawPackSprite(x + 0x6b, y + 0xb9, weekdayDepth, alpha, 8, (clndGetWeekDay(clndGetDaysSinceStartFromDate(date->month, date->day)) + 6) % 7);
}

// FUN_00417030
u32 fclShopBgDrawAntiqueComparison(FclShopBgManager* title, FclShopBgLayer* row)
{
    FclShopBgComparisonWork *work = row->extra;
    FclShopBgDrawCallback callbacks[] = {
        fclShopBgDrawComparisonBoughtItem, fclShopBgDrawComparisonPersona, fclShopBgDrawComparisonEquippedItem, fclShopBgDrawComparisonStats, fclShopBgDrawComparisonDescription, fclShopBgDrawComparisonDate,
    };
    FclShopBgDrawCallbacks layers[] = {{NULL, 6}};
    FclShopBgDrawCallback* draw;
    s32 count;
    s32 i;

    /* The low mode bit selects the pose; both poses share these draw callbacks. */
    layers[0].function = callbacks;
    draw = layers[work->mode >> 1].function;
    count = layers[work->mode >> 1].count;
    for (i = 0; i < count; i++) {
        FclShopBgDrawRow* entry = &work->parts[i];
        f32 scale = entry->scale;
        draw[i](title, row, entry->x, entry->y, 0, entry->alpha, 0, 0, 0.0f, scale, scale);
    }
    return 0;
}
