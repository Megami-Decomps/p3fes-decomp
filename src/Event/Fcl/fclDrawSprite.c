#include "libc.h"










/* FUSION_EXACT_PROTOS */






































#pragma opt_loop_invariants off





// W418 negative: float-only signature without direct callback typing measured nd467/obj652 -> nd483/obj680 (window672), over-window; reverted.
// W418 negative: fully typed draw callback measured nd411/obj664 -> nd430/obj644 (window672); nd increased and was reverted.
// W418 probe setup: float+pointer with code* and direct-pointer signature with an uncast callback literal failed compilation; no measurement.
/* measured: 0040EC50 nd 413 -> 0. */
#pragma push
#pragma opt_loop_invariants on
/* Draw a number string glyph by glyph through a callback (digits, spaces, separators). */
// FUN_0040EC50
u32 fclDrawSpriteDrawNumberText(s32 x, s32 y, f32 depth, u32 color, s32 palette, const char* text,
                 u32 flags, s32 spacing, FclShopFontCallback draw, void *userData)
{
    s8 glyph[32];
    s32 output;
    s32 cursorX = 0;
    u32 length;
    u32 width;
    s32 i;

    {
        u32 input;
        s32 separators = 0;
        memset(glyph, 0, sizeof(glyph));
        length = strlen(text);
        width = length * spacing;
        input = 0;
        output = 0;
        do {
            const char* character = &text[input];
            if (*character == ' ') {
                glyph[output] = -1;
                input++;
            } else {
                s8* slot;
                if ((flags & 8) != 0 && length > 3 && input != 0 && (length - input) % 3 == 0) {
                    glyph[output] = 10;
                    separators++;
                    output++;
                }
                slot = &glyph[output];
                *slot = *character - '0';
                if (*slot < 0) {
                    K_Assert("fclDrawSprite.c", 0x115);
                }
                if (*slot >= 10) {
                    K_Assert("fclDrawSprite.c", 0x116);
                }
                input++;
            }
            output++;
        } while (input < length);

        width += separators * 6;
    }
    if ((flags & 1) != 0) {
        x -= width;
    } else if ((flags & 2) != 0) {
        x -= width >> 1;
    }
    for (i = 0; i < output; i++) {
        s8* slot = &glyph[i];
        if (*slot != -1) {
            draw(x + cursorX, y, depth, color, palette, *slot, i, output, userData);
        }
        if (*slot == 10) {
            cursorX += 5;
        } else {
            if (slot[1] == 10) {
                cursorX++;
            }
            cursorX += spacing;
        }
    }
    return width;
}
#pragma pop
#pragma opt_loop_invariants reset

// FUN_0040EEF0
void fclDrawSpriteDrawNumberGlyph(s32 x, s32 y, f32 depth, u32 color, s32 paletteIndex, s32 spriteId,
                  s32 glyphIndex, s32 glyphCount, void *userData)
{
    s32 maestroIds[5] = { 0, 1, 2, 1, 2 };
    MaestroBlobNode* maestro;
    MaestroRenderNode* sprite;

    maestro = H_Maestro_GetCampFontSpritePack(maestroIds[paletteIndex]);
    if (paletteIndex == 3 || paletteIndex == 4) {
        spriteId += 0xb;
    }
    sprite = campD8MakeSprite(NULL, maestro, spriteId);
    sprite->x = x;
    sprite->y = y;
    sprite->depth = depth;
    sprite->alphaLoss = 0xff - (u8)color;
    sprite->red = color >> 0x18;
    sprite->green = color >> 0x10;
    sprite->blue = color >> 8;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}

enum {
    FCL_RIBBON_FADE_IN = 1,
    FCL_RIBBON_FADE_OUT = 2,
    FCL_RIBBON_WAITING = 4,
    FCL_RIBBON_FINISH = 8
};

typedef struct FclTitleRibbonPlacement {
    s16 y;
    s16 alpha;
    s16 pause;
    s16 reserved;
} FclTitleRibbonPlacement;

typedef struct FclTitleRibbonState {
    FclDrawSpritePosition parts[2];
    s32 state;
} FclTitleRibbonState;

/* measured: 0040F030 nd 455 -> 0; preserve the per-mode placement indexing. */
#pragma push
#pragma opt_loop_invariants on
// Provisional name: one strip implementation serves three shops (sFclShopBgDefsWeapon / Accessory / Drugstore rows) with different sprites (0x65 police, 0x62 Be Blue V, 0x56..0x59 pharmacy); "ribbon" (police tape) is picture-verified for the police box only and may be capsules / discs elsewhere
// FUN_0040F030
u32 fclShopBgAdvanceScrollStrip(FclShopBgManager *work, FclShopBgLayer *row, const FclShopBgEvent *event)
{
    FclTitleRibbonState *ribbon = row->extra;
    /* The three mode presets at 006AF9C0. */
    FclTitleRibbonPlacement placements[3] = {
        {351, 153, 84, 0},
        {325, 128, 126, 0},
        {325, 128, 126, 0}
    };

    if (fclShopHasOfferFlag() == 0) {
        return 2;
    }
    if (event != NULL) {
        switch (event->operation) {
        case 1: {
            FclDrawSpritePosition *lead = &ribbon->parts[0];
            memset(ribbon->parts, 0, sizeof(ribbon->parts));
            lead->startX = 320;
            lead->x = 320;
            lead->y = placements[work->mode].y;
            lead->targetAlpha = placements[work->mode].alpha;
            lead->flags |= FCL_RIBBON_FADE_IN;
            lead->flags &= ~FCL_RIBBON_FINISH;
            ribbon->parts[1].startX = 640;
            ribbon->parts[1].x = 640;
            ribbon->parts[1].y = placements[work->mode].y;
            ribbon->parts[1].motionFrame = 48;
            ribbon->parts[1].targetAlpha = placements[work->mode].alpha;
            ribbon->parts[1].flags |= FCL_RIBBON_WAITING;
            ribbon->parts[1].flags &= ~FCL_RIBBON_FINISH;
            ribbon->state = 0;
            break;
        }
        case 2:
            break;
        case 4:
            ribbon->parts[0].flags |= FCL_RIBBON_FADE_OUT;
            ribbon->parts[0].flags |= FCL_RIBBON_FINISH;
            ribbon->parts[1].flags |= FCL_RIBBON_FADE_OUT;
            ribbon->parts[1].flags |= FCL_RIBBON_FINISH;
            break;
        }
    }
    switch (ribbon->state) {
    case 0: {
        s32 index;
        s32 done;

        done = 0;
        for (index = 0; index < 2; index++) {
            FclDrawSpritePosition *part = &ribbon->parts[index];
            if ((part->flags & FCL_RIBBON_WAITING) != 0) {
                if ((part->flags & FCL_RIBBON_FINISH) != 0) {
                    done++;
                } else {
                    part->motionFrame--;
                    if (part->motionFrame <= 0) {
                        part->motionFrame = 0;
                        part->flags &= ~FCL_RIBBON_WAITING;
                        part->flags |= FCL_RIBBON_FADE_IN;
                        part->startX = 640;
                        part->x = 640;
                    }
                }
            } else {
                part->motionFrame++;
                if (part->x < 101 && (part->flags & FCL_RIBBON_FADE_OUT) == 0) {
                    part->flags |= FCL_RIBBON_FADE_OUT;
                }
                part->x = part->startX - part->motionFrame * 5 / 2;
                if ((part->flags & FCL_RIBBON_FADE_IN) != 0) {
                    part->fadeFrame++;
                    part->alpha = part->targetAlpha * part->fadeFrame / 10;
                    if (part->fadeFrame >= 10) {
                        part->flags &= ~FCL_RIBBON_FADE_IN;
                        part->alpha = part->targetAlpha;
                        part->fadeFrame = 0;
                    }
                } else if ((part->flags & FCL_RIBBON_FADE_OUT) != 0) {
                    part->fadeFrame++;
                    part->alpha = part->targetAlpha - part->targetAlpha * part->fadeFrame / 10;
                    if (part->fadeFrame >= 10) {
                        part->flags &= ~FCL_RIBBON_FADE_OUT;
                        part->flags |= FCL_RIBBON_WAITING;
                        part->alpha = 0;
                        part->fadeFrame = 0;
                        part->motionFrame = placements[work->mode].pause;
                    }
                }
            }
        }
        if (done >= 2) {
            ribbon->state = 1;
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
#pragma opt_loop_invariants reset
#pragma pop

/* Draw the shop's two ribbon sprites.
 * Draws sprites by mode ({0x65, 0x62, 0x56}, four sprites 0x56..0x59 for mode 2) at each part's position and alpha. */
// Provisional name: draws the two strip parts with a per-shop sprite (0x65 / 0x62 / 0x56..0x59); the role word is unconfirmed outside the police box
// FUN_0040F430
u32 fclShopBgDrawScrollStrip(FclShopBgManager* work, FclShopBgLayer* row)
{
    FclDrawSpritePosition* positions = row->extra;
    s32 sprites[3] = { 0x65, 0x62, 0x56 };
    s32 i;

    if (fclShopHasOfferFlag() == 0) {
        return 2;
    }
    switch (work->mode) {
    case 2:
        for (i = 0; i < 2; i++) {
            FclDrawSpritePosition* entry = &positions[i];

            fclDrawPackSprite(entry->x, entry->y, 0.0f, (u8)entry->alpha, 0x56, 0);
            fclDrawPackSprite(entry->x, entry->y, 0.0f, (u8)entry->alpha, 0x57, 0);
            fclDrawPackSprite(entry->x, entry->y, 0.0f, (u8)entry->alpha, 0x58, 0);
            fclDrawPackSprite(entry->x, entry->y, 0.0f, (u8)entry->alpha, 0x59, 0);
        }
        break;
    default:
        for (i = 0; i < 2; i++) {
            FclDrawSpritePosition* entry = &positions[i];
            s32 mode = work->mode;
            fclDrawPackSprite(entry->x, entry->y, 0.0f, (u8)entry->alpha, sprites[mode], 0);
        }
        break;
    }
    return 0;
}

typedef struct FclSpriteAnimatedState {
    FclDrawSpriteAnimation parts[5];
    s16 state;
    s16 frame;
} FclSpriteAnimatedState;

/* measured: 0040f5d0 nd 124 -> 0 with opt_loop_invariants on; preserve the per-part duration address. */
#pragma push
#pragma opt_loop_invariants on
/* BG layer step of the accessory shop's five animated parts. */
// Provisional name: what the layer shows on screen is not confirmed by a render of that layer
// FUN_0040F5D0
u32 fclShopBgAdvanceAccessoryLogo(FclShopBgManager* unused, FclShopBgLayer* row, const FclShopBgEvent* event)
{
    FclSpriteAnimatedState* anim = row->extra;
    FclDrawSpriteAnimation show[2][5] = {
        {
            { 0, 0, 0, 10, 1.97f },
            { 52, 24, 0, 0, 1.8f },
            { 102, 87, 0, 2, 1.6f },
            { 156, 140, 0, 4, 1.5f },
            { 0, 0, 0, 10, 1.0f }
        },
        {
            { 0, 0, 255, 10, 1.97f },
            { 0, 0, 255, 13, 1.0f },
            { 0, 0, 255, 11, 1.0f },
            { 0, 0, 255, 9, 1.0f },
            { 0, 0, 255, 10, 1.0f }
        }
    };
    FclDrawSpriteAnimation hide[2][5] = {
        {
            { 0, 0, 255, 0, 1.97f },
            { 0, 0, 255, 0, 1.0f },
            { 0, 0, 255, 0, 1.0f },
            { 0, 0, 255, 0, 1.0f },
            { 0, 0, 255, 0, 1.0f }
        },
        {
            { 0, 0, 0, 10, 1.97f },
            { -64, 128, 0, 10, 1.0f },
            { -64, 128, 0, 10, 1.0f },
            { -64, 128, 0, 10, 1.0f },
            { 0, 0, 0, 10, 1.0f }
        }
    };

    if (event != NULL) {
        switch (event->operation) {
        case 1:
            memcpy(anim->parts, show[0], sizeof(anim->parts));
            anim->state = 0;
            anim->frame = 0;
            break;
        case 2:
            break;
        case 4:
            memcpy(anim->parts, hide[0], sizeof(anim->parts));
            anim->state = 2;
            anim->frame = 0;
            break;
        }
    }
    switch (anim->state) {
    case 0: {
        s32 i;
        s32 done;

        anim->frame++;
        done = 0;
        for (i = 0; i < 5; i++) {
            FclDrawSpriteAnimation* part = &anim->parts[i];
            s16 delay = part->frames;
            s32 now = anim->frame;
            if (now >= delay) {
                s32 elapsed = now - delay;
                FclDrawSpriteAnimation* start = &show[0][i];
                const s16* durationField = &show[1][i].frames;
                s16 duration = *durationField;

                if (elapsed <= duration) {
                    part->x = (s16)((f32)start->x + (f32)(elapsed * (show[1][i].x - start->x)) / (f32)duration);
                    part->y = (s16)((f32)start->y + (f32)(elapsed * (show[1][i].y - start->y)) / (f32)*durationField);
                    part->alpha = (s16)((f32)start->alpha + (f32)(elapsed * (show[1][i].alpha - start->alpha)) / (f32)*durationField);
                    part->scale = start->scale + (f32)elapsed * (show[1][i].scale - start->scale) / (f32)*durationField;
                } else {
                    done++;
                }
            }
        }
        if (done >= 5) {
            anim->state = 1;
            anim->frame = 0;
        }
        return 0;
    }
    case 1:
        break;
    case 2: {
        s32 done;
        s32 i;

        anim->frame++;
        done = 0;
        for (i = 0; i < 5; i++) {
            FclDrawSpriteAnimation* part = &anim->parts[i];
            s16 delay = part->frames;
            s32 now = anim->frame;
            if (now >= delay) {
                s32 elapsed = now - delay;
                FclDrawSpriteAnimation* start = &hide[0][i];
                const s16* durationField = &hide[1][i].frames;
                s16 duration = *durationField;

                if (elapsed <= duration) {
                    part->x = (s16)((f32)start->x + (f32)(elapsed * (hide[1][i].x - start->x)) / (f32)duration);
                    part->y = (s16)((f32)start->y + (f32)(elapsed * (hide[1][i].y - start->y)) / (f32)*durationField);
                    part->alpha = (s16)((f32)start->alpha + (f32)(elapsed * (hide[1][i].alpha - start->alpha)) / (f32)*durationField);
                    part->scale = start->scale + (f32)elapsed * (hide[1][i].scale - start->scale) / (f32)*durationField;
                } else {
                    done++;
                }
            }
        }
        if (done >= 5) {
            anim->state = 1;
            anim->frame = 0;
            return 2;
        }
        return 0;
    }
    }
    return 1;
}
#pragma pop
#pragma opt_loop_invariants reset

// Provisional name: the on-screen element of this BG layer (logo / discs) is read from sprite ids and one picture
// FUN_0040FAB0
u32 fclShopBgDrawAccessoryLogo(FclShopBgManager* unused, FclShopBgLayer* row)
{
    FclDrawSpriteAnimation* animation = row->extra;
    s32 order[8] = { 0, 2, 1, 3, 3, 2, 1, 4 };
    s32 i;

    for (i = 0; i < 8; i++) {
        FclDrawSpriteAnimation* entry = &animation[order[i]];
        f32 scale = entry->scale;

        fclDrawPackSpriteEx(entry->x + 0x10, entry->y + 0xd, 0.0f, (u8)entry->alpha,
                     i + 0x5a, 0, 0, 0, 0.0f, scale, scale);
    }
    return 0;
}

/* BG layer step of the accessory shop's three sliding panels. */
// FUN_0040FB90
u32 fclShopBgAdvanceAccessoryDiscQuadrants(FclShopBgManager *unused, FclShopBgLayer *row, const FclShopBgEvent *event)
{
    FclTitleSlide *slide = row->extra;
    FclTitleSlidePose poses[2][4] = {
        {
            {485, 430, 51, 0, 0.72f, 32, 0x9fff},
            {215, 100, 127, 0, 0.768f, 25, 0x1fff},
            {195, 50, 0, 0, 0.768f, 25, 0xdfff},
            {195, 50, 0, 0, 0.768f, 25, 0xdfff}
        },
        {
            {485, 430, 127, 5, 1.2f, 32, 0x9fff},
            {215, 100, 127, 6, 1.28f, 25, 0x1fff},
            {195, 50, 127, 3, 1.28f, 25, 0xdfff},
            {195, 50, 127, 3, 1.28f, 25, 0xdfff}
        }
    };

    if (event != NULL) {
        switch (event->operation) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 8:
            break;
        case 4:
            slide->flags |= 1;
            slide->state = 2;
            slide->counter = 0;
            break;
        case 5:
            memcpy(&slide->pose, &poses[0][0], sizeof(FclTitleSlidePose));
            slide->flags &= ~2;
            slide->flags |= 1;
            slide->kind = 0;
            slide->state = 0;
            slide->counter = 0;
            break;
        case 6:
            memcpy(&slide->pose, &poses[0][1], sizeof(FclTitleSlidePose));
            slide->flags &= ~2;
            slide->flags |= 1;
            slide->kind = 1;
            slide->state = 0;
            slide->counter = 0;
            break;
        case 7:
            memcpy(&slide->pose, &poses[0][2], sizeof(FclTitleSlidePose));
            slide->flags &= ~2;
            slide->flags |= 1;
            slide->kind = 2;
            slide->state = 0;
            slide->counter = 0;
            break;
        }
        return 0;
    }
    switch (slide->state) {
    case 0: {
        s32 waiting;
        s32 kind;
        FclTitleSlidePose *pose;
        s16 delay;
        s32 now;

        slide->counter++;
        waiting = 0;
        kind = slide->kind;
        pose = &slide->pose;
        delay = slide->pose.frames;
        now = slide->counter;
        if (now >= delay) {
            s32 elapsed = now - delay;

            if (elapsed <= poses[1][kind].frames) {
                slide->flags |= 2;
                pose->x = (s16)((f32)poses[0][kind].x + (f32)(elapsed * (poses[1][kind].x - poses[0][kind].x)) / (f32)poses[1][kind].frames);
                pose->y = (s16)((f32)poses[0][kind].y + (f32)(elapsed * (poses[1][kind].y - poses[0][kind].y)) / (f32)poses[1][kind].frames);
                pose->alpha = (s16)((f32)poses[0][kind].alpha + (f32)(elapsed * (poses[1][kind].alpha - poses[0][kind].alpha)) / (f32)poses[1][kind].frames);
                pose->scale = poses[0][kind].scale + (f32)elapsed * (poses[1][kind].scale - poses[0][kind].scale) / (f32)poses[1][kind].frames;
            } else {
                waiting = 1;
            }
        }
        if (waiting != 0) {
            slide->state = 1;
            if (slide->flags & 1) {
                slide->counter = (f32)(slide->pose.fade * 600) / (f32)0xffff;
            } else {
                slide->counter = 600.0f - (f32)(slide->pose.fade * 600) / (f32)0xffff;
            }
        }
        return 0;
    }
    case 1:
        slide->counter++;
        if (slide->counter >= 600) {
            slide->counter = 0;
        }
        if (slide->flags & 1) {
            slide->pose.fade = (f32)(slide->counter * 0xffff) / 600.0f;
        } else {
            slide->pose.fade = (f32)0xffff - (f32)(slide->counter * 0xffff) / 600.0f;
        }
        break;
    default:
        break;
    case 2:
        slide->counter++;
        slide->pose.scale = slide->pose.scale - slide->pose.scale * (f32)slide->counter / 10.0f;
        slide->pose.alpha = (f32)slide->pose.alpha - (f32)(slide->pose.alpha * slide->counter) / 10.0f;
        if (slide->counter >= 10) {
            slide->flags &= ~2;
            slide->counter = 0;
            return 2;
        }
        return 0;
    }
    return 1;
}
#undef asStack_80
#undef afStack_7c
#undef auStack_70
#undef auStack_60
#undef afStack_40








void H_Maestro_Rewind(KwlnTask* hmaestroTask);

/* FUSION_EXACT_PROTOS */

























































/* FUSION_GLOBALS */

float gFclShopPanelAlphaScale;
















/* Draw the accessory shop's sliding panels. */
// FUN_004101B0
u32 fclShopBgDrawAccessoryDiscQuadrants(u32 unused, FclSpriteObject* object)
{
    FclSpriteRecord *record;
    int x;
    int y;
    int originX;
    int originY;
    float alpha;
    float scale;

    record = object->record;
    if ((record->flags & 2) == 0) {
        return 0;
    }
    x = record->x;
    y = record->y;
    scale = record->scale;
    originX = (int)(scale * 252.0f);
    originY = (int)(scale * 233.0f);
    alpha = (float)(int)record->alphaSource;
    fclDrawPackSpriteEx(x - originX, y - originY, 0, (u8)alpha, 0x56, 0, originX, originY,
                 gRadToDegFactor2 * ((gTwoPi * (float)record->fade) / 65535.0f), scale, scale);
    fclDrawPackSpriteEx(x - originX, y, 0, (u8)alpha, 0x57, 0, originX, 0,
                 gRadToDegFactor2 * ((gTwoPi * (float)record->fade) / 65535.0f), scale, scale);
    fclDrawPackSpriteEx(x, y - originY, 0, (u8)alpha, 0x58, 0, 0, originY,
                 gRadToDegFactor2 * ((gTwoPi * (float)record->fade) / 65535.0f), scale, scale);
    fclDrawPackSpriteEx(x, y, 0, (u8)alpha, 0x59, 0, 0, 0,
                 gRadToDegFactor2 * ((gTwoPi * (float)record->fade) / 65535.0f), scale, scale);
    return 0;
}

/* One key of the title sprite turn: where the sprite sits and how long it holds. */
typedef struct FclTurnKey {
    s16 x;              /* 0x00 */
    s16 y;              /* 0x02 */
    s16 alpha;          /* 0x04 */
    s16 duration;       /* 0x06. Frames to reach the matching key of the second set */
    f32 scale;          /* 0x08 */
} FclTurnKey;

typedef struct FclTurnSprite {
    s16 x;              /* 0x00 */
    s16 y;              /* 0x02 */
    s16 alpha;          /* 0x04 */
    s16 duration;       /* 0x06 */
    f32 scale;          /* 0x08 */
    s16 mode;           /* 0x0c. 0 and 1 tween, 2 spin, 3 fade out */
    s16 timer;          /* 0x0e */
    s16 key;            /* 0x10 */
    s16 frame;          /* 0x12 */
} FclTurnSprite;

/* measured: 004105E0 nd 2 -> 0; the fields are read through key, which is loaded before the duration test, and the keys sit in the declaration order below (hill-climbed). */
/* BG layer step of the accessory shop's turning sprites. */
// FUN_004105E0
u32 fclShopBgAdvanceAccessoryBeadedRing(FclShopBgManager *work, FclShopBgLayer *row, const FclShopBgEvent *event)
{
    FclTurnSprite *sprite = row->extra;
    FclShopBgLayer *peer;
    FclTurnKey keys[6] = {
        {330, 220, 255, 7, 1.7857143f}, {283, 305, 255, 0, 1.3888888f}, {283, 305, 255, 1, 1.3888888f},
        {283, 305, 255, 7, 1.3888888f}, {290, 135, 255, 7, 1.5079365f}, {340, 188, 255, 9, 1.3492063f}};
    NmNode *node;
    s32 done;
    s32 n;
    s32 key;

    if (event != NULL) {
        switch (event->operation) {
        case 2:
            break;
        case 1:
            memcpy(sprite, &keys[0], sizeof(FclTurnKey));
            sprite->mode = 0;
            sprite->timer = 0;
            sprite->key = 0;
            break;
        case 4:
            sprite->mode = 3;
            sprite->timer = 0;
            break;
        case 5:
        case 6:
            node = nmListFindNodeById(work->listTask, &work->listTask->list, 4);
            if (node != NULL) {
                peer = node->obj;
            }
            key = event->operation - 4;
            memcpy(sprite, &keys[key], sizeof(FclTurnKey));
            sprite->mode = 0;
            sprite->timer = 0;
            sprite->key = key;
            if (peer != NULL) {
                sprite->frame = ((FclTurnSprite *)peer->extra)->frame;
            }
            break;
        }
        return 0;
    }
    switch (sprite->mode) {
    case 0:
    case 1:
        sprite->timer++;
        done = 0;
        key = sprite->key;
        if (sprite->timer >= sprite->duration) {
            n = sprite->timer - sprite->duration;
            if (n <= keys[key + 3].duration) {
                sprite->x = keys[key].x + (f32)(n * (keys[key + 3].x - keys[key].x)) / keys[key + 3].duration;
                sprite->y = keys[key].y + (f32)(n * (keys[key + 3].y - keys[key].y)) / keys[key + 3].duration;
                sprite->alpha = keys[key].alpha + (f32)(n * (keys[key + 3].alpha - keys[key].alpha)) / keys[key + 3].duration;
                sprite->scale = keys[key].scale + ((f32)n * (keys[key + 3].scale - keys[key].scale)) / keys[key + 3].duration;
            } else {
                done++;
            }
        }
        if (done != 0) {
            if (sprite->mode == 1) {
                return 2;
            }
            sprite->mode = 2;
            sprite->timer = sprite->frame;
        }
        return 0;
    case 2:
        sprite->timer++;
        sprite->frame = sprite->timer;
        if (sprite->timer >= 0x4b0) {
            sprite->timer = 0;
        }
        break;
    case 3:
        sprite->timer++;
        sprite->alpha = 255.0f - (f32)(sprite->timer * 255) / 10.0f;
        if (sprite->timer >= 10) {
            sprite->timer = 0;
            return 2;
        }
        break;
    }
    return 1;
}


/* Draw the accessory shop's turning sprites. */
// FUN_00410A10
u32 fclShopBgDrawAccessoryBeadedRing(u32 unused, FclShopBgObject *object)
{
    FclTurnSprite *sprite = object->work;
    f32 alpha;
    f32 scale;
    f32 angle;
    f32 offset;
    s32 x;
    s32 y;
    s32 originX;
    s32 originY;

    scale = sprite->scale;
    offset = 252.0f * scale;
    x = (s32)(sprite->x - offset);
    y = (s32)(sprite->y - offset);
    originX = (s32)(251.0f * scale);
    originY = (s32)(249.0f * scale);
    alpha = sprite->alpha;
    angle = gTwoPi * sprite->frame / 1200.0f;

    fclDrawPackSpriteEx(x, y, 0.0f, (u8)alpha, 0x55, 0, originX, originY,
                 gRadToDegFactor2 * -angle, scale, scale);
    fclDrawPackSpriteEx(x, y, 0.0f, (u8)alpha, 0x55, 0, originX, originY,
                 gRadToDegFactor2 * (gHalfPi - angle), scale, scale);
    fclDrawPackSpriteEx(x, y, 0.0f, (u8)alpha, 0x55, 0, originX, originY,
                 gRadToDegFactor2 * (gNegHalfPi - angle), scale, scale);
    fclDrawPackSpriteEx(x, y, 0.0f, (u8)alpha, 0x55, 0, originX, originY,
                 gRadToDegFactor2 * (gPI - angle), scale, scale);
    return 0;
}

/* Create and set up the Maestro animation of a BG row, returning once it is loaded.
 * Creates the row's Maestro task from def->maestroPath (H_Maestro_CreateTask), waits for its init
 * (H_Maestro_FinishedInit) and applies the def's loop / transition flags. */
// FUN_00410D30
u32 fclShopBgSetupMaestroRow(FclShopBgManager* work, FclShopBgLayer* row)
{
    FclMaestroTransition* group;
    u32 flags;
    u32 ready;

    group = row->extra;
    if (group->task == 0)
    {
        group->task = H_Maestro_CreateTask(work->task, 0x18b4,
                                           row->def->maestroPath);
    }
    if (H_Maestro_FinishedInit(group->task) != 0) {
        H_Maestro_SetShouldLoop(group->task, 0);
        H_Maestro_SetNoDeltaTime(group->task, 0);
        H_Maestro_SetHoldAtEnd(group->task, 1);
        H_Maestro_SetRewindAtEnd(group->task, 1);
        flags = row->def->flags;
        if ((flags & 1) != 0)
        {
            if ((flags & 2) != 0)
            {
                H_Maestro_SetShouldLoop(group->task, 1);
            }
            if ((flags & 4) != 0)
            {
                H_Maestro_SetNoDeltaTime(group->task, 1);
            }
            if ((flags & 8) != 0)
            {
                H_Maestro_SetHoldAtEnd(group->task, 0);
            }
            if ((flags & 0x10) != 0)
            {
                H_Maestro_SetRewindAtEnd(group->task, 0);
            }
        }
        ready = 1;
    } else {
        ready = 0;
    }
    return ready;
}

/* W327 measured: opt_common_subs off normalized_diff 431 -> 409; object 640/640 -> 616/640 (without/with). */

#pragma opt_common_subs reset







/* W327 measured: opt_loop_invariants on normalized_diff 804 -> 786; object 1172/1248 -> 1164/1248 (without/with). */

#pragma opt_loop_invariants reset






#pragma opt_propagation reset
/* W327 measured: opt_loop_invariants on normalized_diff 792 -> 780; object 1172/1248 -> 1164/1248 (without/with). */

#pragma opt_loop_invariants reset






/* W327 measured: opt_loop_invariants on normalized_diff 1006 -> 986; object 1404/1424 -> 1404/1424 (without/with). */

#pragma opt_loop_invariants reset

















/* W327 measured: opt_loop_invariants on normalized_diff 719 -> 672; object 1252/1280 -> 1252/1280 (without/with). */

#pragma opt_loop_invariants reset








/* W327 measured: opt_loop_invariants on normalized_diff 573 -> 524; object 1116/1152 -> 1116/1152 (without/with). */

#pragma opt_loop_invariants reset

/* W327 measured: opt_common_subs off normalized_diff 555 -> 486; object 752/736 -> 736/736 (without/with). */

#pragma opt_common_subs reset



/* W327 measured: opt_common_subs off normalized_diff 582 -> 458; object 804/784 -> 784/784 (without/with). */

#pragma opt_common_subs reset
