#include "include_asm.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Result/br_data.h"
#include "Event/Fcl/fclShopDraw.h"
#include "Battle/btlEffect.h"
#include "GameIds/elementIds.h"
#include "pcId.h"
#include "GameIds/equipTypes.h"
#include "frFontIds.h"
#include "h_sfd_async.h"
#include "hsndIds.h"
#include "Camp/DrawTransition.h"
#include "nmCmdListIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Kernel/Kwln/kwlnTask.h"

/* The nine rows of the affinity grid of the camp status panel (h_campStatusDrawAffinityMarks): the display row, not an ElementId (rows 7 / 8 pass the elements 8 / 9). */
typedef enum CampAffinityRow
{
    CAMP_AFFINITY_ROW_SLASH = 0x0,
    CAMP_AFFINITY_ROW_STRIKE = 0x1,
    CAMP_AFFINITY_ROW_PIERCE = 0x2,
    CAMP_AFFINITY_ROW_FIRE = 0x3,
    CAMP_AFFINITY_ROW_ICE = 0x4,
    CAMP_AFFINITY_ROW_ELEC = 0x5,
    CAMP_AFFINITY_ROW_WIND = 0x6,
    CAMP_AFFINITY_ROW_LIGHT = 0x7,
    CAMP_AFFINITY_ROW_DARK = 0x8
} CampAffinityRow;

/*
 * _h_camp_status.c: part of the h_camp.c translation unit, included by it (docs/tu_split.md).
 * One compile unit with one pooled-literal set: retail's pool holds one `__FILE__` literal per part,
 * and this part starts at or before the first user of its own. Cut at the function at
 * 0x1230c0, the first function of the part; moving the cut moves text between two files.
 */






void h_campStatusDrawPersonaSteady(CampVec2 position, CampVec2 unused, f32 depth,
                  DatPersonaWork* persona, s32 fade);







void h_campStatusBeginClose(KwlnTask* task);
void h_campStatusBeginFade(KwlnTask* task);
s32 h_campStatusGetResult(KwlnTask* task);
void h_campStatusBeginPanelClose(KwlnTask* task);
void h_campStatusBeginPanelFade(KwlnTask* task);
s32 h_campStatusGetPanelResult(KwlnTask* task);
KwlnTask* h_campStatusCreatePartsTask(KwlnTask* parent, u32 priority,
                                      f32 unused, CampVec2 position, s16 mode, s16 screen);
KwlnTask* h_campStatusCreatePanelTask(KwlnTask* parent, u32 priority,
                                      f32 unused, CampVec2 position, s16 mode, s16 panelMode);

// FUN_001230C0
void* h_campStatusUpdatePcStatusRootTask(KwlnTask* task)
{
    CampStatusRootWork* work = task->workData;
    s32 result;
    CampVec2 origin;

    // The background sprite first argument is ignored. Retail's draws inherit
    // s1 in cases 1 and 4 (001231a0 and 0012347c) and s3 in case 2 (00123314).
    switch (work->state) {
    case 0:
        origin.x = 0.0f;
        origin.y = 0.0f;
        sCampStatusScrollX = 0x140;
        work->selectedScreen = 0;
        work->child = h_campStatusCreatePartsTask(task, 0x18be, 0.0f, origin, 1, 0);
        work->timer = 0x1e;
        work->alpha = 0;
        work->state = 1;
        break;
    case 1: {
        MaestroRenderNode* inheritedParent;
        s16 fade;
        if (work->alpha != 0) {
            work->alpha -= 5;
            if (work->alpha < 0) {
                work->alpha = 0;
            }
        }
        fade = work->alpha;
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS02], 0x1e,
                      (f32)sCampStatusScrollX, 0.0f, (u8)fade, 104.0f);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS02], 0x1e,
                      (f32)(sCampStatusScrollX + 0x280), 0.0f, (u8)fade, 104.0f);
        sCampStatusScrollX--;
        if (sCampStatusScrollX < -400) {
            sCampStatusScrollX += 0x280;
        }
        result = work->selectedScreen == 0
               ? h_campStatusGetResult(work->child)
               : h_campStatusGetPanelResult(work->child);
        if (result == -1) {
            switch (work->selectedScreen) {
            case 0:
                h_campStatusBeginClose(work->child);
                break;
            case 1:
                h_campStatusBeginPanelClose(work->child);
                break;
            }
            work->state = 4;
        } else if (result == 1) {
            switch (work->selectedScreen) {
            case 0:
            case 1:
                work->inputResult = 0;
                break;
            }
            work->state = 2;
        }
        break;
    }
    case 2: {
        MaestroRenderNode* inheritedParent;
        s16 fade;
        if (work->alpha != 0) {
            work->alpha -= 5;
            if (work->alpha < 0) {
                work->alpha = 0;
            }
        }
        fade = work->alpha;
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS02], 0x1e,
                      (f32)sCampStatusScrollX, 0.0f, (u8)fade, 104.0f);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS02], 0x1e,
                      (f32)(sCampStatusScrollX + 0x280), 0.0f, (u8)fade, 104.0f);
        sCampStatusScrollX--;
        if (sCampStatusScrollX < -400) {
            sCampStatusScrollX += 0x280;
        }
        switch (work->selectedScreen) {
        case 0:
            h_campStatusBeginFade(work->child);
            origin.x = 0.0f;
            origin.y = 0.0f;
            work->selectedScreen = 1;
            work->child = h_campStatusCreatePanelTask(task, 0x18be, 0.0f, origin, 1, 0);
            break;
        case 1:
            h_campStatusBeginPanelFade(work->child);
            origin.x = 0.0f;
            origin.y = 0.0f;
            work->selectedScreen = 0;
            work->child = h_campStatusCreatePartsTask(task, 0x18be, 0.0f, origin, 1, 1);
            break;
        }
        work->state = 1;
        break;
    }
    case 4: {
        MaestroRenderNode* inheritedParent;
        s16 fade;
        if (work->alpha != 0xff) {
            work->alpha += 5;
            if (work->alpha > 0xff) {
                work->alpha = 0xff;
            }
        }
        fade = work->alpha;
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS02], 0x1e,
                      (f32)sCampStatusScrollX, 0.0f, (u8)fade, 104.0f);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS02], 0x1e,
                      (f32)(sCampStatusScrollX + 0x280), 0.0f, (u8)fade, 104.0f);
        sCampStatusScrollX--;
        if (sCampStatusScrollX < -400) {
            sCampStatusScrollX += 0x280;
        }
        if (kwlnTaskGetState(work->child) == KWLNTASK_STATE_DESTROY) {
            return KWLNTASK_STOP;
        }
        break;
    }
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00123540. Destroy callback of the "H_CampPcStatusRoot" task
void h_campStatusDestroyPcStatusRootTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// FUN_00123570
KwlnTask* h_campStatusCreatePcStatusRootTask(KwlnTask* parent, u32 priority, s16 command)
{
    CampStatusRootWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampStatusRootWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampPcStatusRoot", priority, h_campStatusUpdatePcStatusRootTask, h_campStatusDestroyPcStatusRootTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->command = command;
    return task;
}

/* Mode switch of the party-member block of the kani side panel: mode 0 = entrance animation (by phase), mode 1 =
 * settled block. */
// FUN_00123640
void h_campStatusDrawScreen(CampVec2 position, CampVec2 otherPosition,
                            f32 alpha, s16 pcId, s32 mode,
                            s32 phase, s32 fade)
{
    switch (mode) {
    case 0:
        h_campStatusDrawStatusTransition(position, alpha, pcId, phase);
        break;
    case 1:
        h_campStatusDrawStatus(position, otherPosition, alpha, pcId, fade);
        break;
    }
}

static char sCampHpNameFormat[] = "%s";

/* Measured nd 118 -> 0 (1232 bytes): preserve retail coordinate rematerialization and the staged digit draws. */
#pragma push
/* Removing this loses FUN_001236A0 (MATCH nd0 -> MISMATCH nd905) - measured. */
#pragma opt_common_subs off
#pragma opt_propagation off
// FUN_001236A0
void h_campStatusDrawHp(CampVec2 position, f32 depth, s32 pcId, s32 barOffset, s32 fade)
{
    s32 remainingHp;
    s32 drewHundreds;
    MaestroRenderNode* inheritedParent;
    s32 inverseFade;
    f32 y;
    f32 digitsY;
    MaestroBlobNode* font;
    char nameText[256];

    y = position.y;
    inverseFade = 255 - fade;
    sprintf(nameText, sCampHpNameFormat, datPersonaGetGivenName((s16)pcId));
    // Truncate the base Y before shifting the label vertically.
    frFontDrawTextWidthScaled((s32)(125.0f + position.x), (s32)((5.0f + (s32)(43.0f + y)) - 12.0f),
                  depth - 1.0f, inverseFade | 0xffffff00U, 10, 1, nameText, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
    if (barOffset != 0) {
        f32 gaugeX = (196.0f + position.x) + (f32)(76 - barOffset);
        H_Maestro_DrawFilledRect(depth - 1.0f, 0xffffff00U, gaugeX,
                      (71.0f + y) - 12.0f, barOffset, 10);
    }
    // Retail uses inherited s3 at 0012383c and the digit draws; the sprite API ignores this argument.
    campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_MAIN05], 4,
                 195.0f + position.x, (71.0f + y) - 12.0f, (u8)fade, depth);
    remainingHp = datGetHp((s16)pcId);
    drewHundreds = 0;
    if (remainingHp >= 100) {
        drewHundreds = 1;
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedParent, font, remainingHp / 100 + 11,
                     79.0f + position.x, (70.0f + y) - 12.0f, (u8)fade, depth);
        remainingHp %= 100;
    }
    if (remainingHp >= 10 || drewHundreds != 0) {
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedParent, font, remainingHp / 10 + 11,
                     15.0f + (79.0f + position.x), (70.0f + y) - 12.0f, (u8)fade, depth);
        remainingHp %= 10;
    }
    digitsY = (70.0f + y) - 12.0f;
    font = H_Maestro_GetCampFontSpritePack(2);
    campD8DrawSprite(inheritedParent, font, remainingHp % 10 + 11,
                 30.0f + (79.0f + position.x), digitsY, (u8)fade, depth);
    {
        s32 remainingMaxHp = datGetMaxHp((s16)pcId);
        s32 drewMaxHundreds = 0;
        if (remainingMaxHp >= 100) {
            drewMaxHundreds = 1;
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSpriteFaded(inheritedParent, font, remainingMaxHp / 100 + 11, 138.0f + position.x,
                          digitsY, (u8)fade, 0x66, depth);
            remainingMaxHp %= 100;
        }
        if (remainingMaxHp >= 10 || drewMaxHundreds != 0) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSpriteFaded(inheritedParent, font, remainingMaxHp / 10 + 11, 15.0f + (138.0f + position.x),
                          digitsY, (u8)fade, 0x66, depth);
            remainingMaxHp %= 10;
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSpriteFaded(inheritedParent, font, remainingMaxHp % 10 + 11, 30.0f + (138.0f + position.x),
                      digitsY, (u8)fade, 0x66, depth);
    }
}

#pragma pop

// FUN_00123B70
void h_campStatusDrawSp(CampVec2 position, f32 depth, s32 pcId, s32 barOffset, s32 fade)
{
    s32 drewHundreds;
    s32 remainingSp;
    MaestroRenderNode* inheritedParent;
    f32 y;
    f32 digitsY;
    MaestroBlobNode* font;

    if (barOffset != 0) {
        f32 gaugeX = (196.0f + position.x) + (f32)(76 - barOffset);
        H_Maestro_DrawFilledRect(depth - 1.0f, 0xffffff00U, gaugeX,
                      (87.0f + position.y) - 12.0f, barOffset, 10);
    }
    y = position.y;
    // Retail uses inherited s2 at 00123c50 and the digit draws; the sprite API ignores this argument.
    campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_MAIN05], 5,
                 195.0f + position.x, (87.0f + y) - 12.0f, (u8)fade, depth);
    remainingSp = datGetSp((s16)pcId);
    drewHundreds = 0;
    if (remainingSp >= 100) {
        drewHundreds = 1;
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedParent, font, remainingSp / 100 + 11,
                     79.0f + position.x, (85.0f + y) - 12.0f, (u8)fade, depth);
        remainingSp %= 100;
    }
    if (remainingSp >= 10 || drewHundreds != 0) {
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedParent, font, remainingSp / 10 + 11,
                     15.0f + (79.0f + position.x), (85.0f + y) - 12.0f, (u8)fade, depth);
        remainingSp %= 10;
    }
    digitsY = (85.0f + y) - 12.0f;
    font = H_Maestro_GetCampFontSpritePack(2);
    campD8DrawSprite(inheritedParent, font, remainingSp % 10 + 11,
                 30.0f + (79.0f + position.x), digitsY, (u8)fade, depth);
    {
        s32 remainingMaxSp = datGetMaxSp((s16)pcId);
        s32 drewMaxHundreds = 0;
        if (remainingMaxSp >= 100) {
            drewMaxHundreds = 1;
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSpriteFaded(inheritedParent, font, remainingMaxSp / 100 + 11, 138.0f + position.x,
                          digitsY, (u8)fade, 0x66, depth);
            remainingMaxSp %= 100;
        }
        if (remainingMaxSp >= 10 || drewMaxHundreds != 0) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSpriteFaded(inheritedParent, font, remainingMaxSp / 10 + 11, 15.0f + (138.0f + position.x),
                          digitsY, (u8)fade, 0x66, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSpriteFaded(inheritedParent, font, remainingMaxSp % 10 + 11, 30.0f + (138.0f + position.x),
                      digitsY, (u8)fade, 0x66, depth);
    }
}

/* Draws the physical condition icon of a member (datGetPhysicalCondition 0..5 select frames 0x0B, 0x0D, 0x0C, 0x10,
 * 0x0E, 0x0F of gCampResources[CAMP_RES_MAIN05], anything else 0x2B) beside the HP / SP gauges. */
// FUN_00123F80
void h_campStatusDrawPhysicalCondition(CampVec2 position, f32 alpha,
                                        s16 pcId, s32 fade)
{
    MaestroRenderNode* parent;
    s32 icon;
    s32 bright;
    icon = 0x2B;
    bright = fade;
    switch (datGetPhysicalCondition(pcId)) {
    case PHYSICAL_CONDITION_NORMAL: icon = 0x0B; break;
    case PHYSICAL_CONDITION_GOOD: icon = 0x0D; break;
    case PHYSICAL_CONDITION_GREAT: icon = 0x0C; break;
    case PHYSICAL_CONDITION_TIRED: icon = 0x10; break;
    case PHYSICAL_CONDITION_SLIGHTLY_SICK: icon = 0x0E; break;
    case PHYSICAL_CONDITION_SICK: icon = 0x0F; break;
    default: break;
    }
    campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN05], icon,
                               position.x + 184.0f,
                               (position.y + 88.0f) - 12.0f,
                               (u8)bright, alpha);
}

/* When the member is poisoned (UNIT_BADSTATUS_POISON in datGetBadStatusNoDown) draws 12 poison particle sprites that
 * fan out and fade on a 100-frame counter (sCampPoisonParticlePhase). */
// FUN_00124090
void h_campStatusDrawBadStatus(CampVec2 position, f32 depth, s16 pcId, s32 fade)
{
    f32 centerX;
    f32 originX;
    f32 originY;
    f32 centerY;
    s32 i;
    s32 phase;
    s32 offsetX;
    s32 offsetY;
    MaestroRenderNode* particle;

    if (datGetBadStatusNoDown(pcId) & UNIT_BADSTATUS_POISON) {
        originX = 248.0f + position.x;
        originY = (206.0f + position.y) - 219.0f;
        sCampPoisonParticlePhase++;
        if (sCampPoisonParticlePhase >= 100) {
            sCampPoisonParticlePhase = 0;
        }
        i = 0;
        centerX = 17.0f + originX;
        centerY = 57.0f + originY;
        for (; i < 12; i++) {
            phase = (sCampPoisonParticlePhase + i * 15) % 100;
            if (phase > 50) {
                s32 spread = (i / 3) * 40;
                f32 angle = gPI2 * (40.0f + (f32)(spread / 4)) / 180.0f;
                f32 sine = sinf(angle);
                f32 cosine = cosf(angle);
                s32 elapsed = phase - 50;
                f32 radius = (f32)(elapsed * 50 / 50);
                s32 tile;
                s32 cutoff;

                offsetX = (s32)(radius * cosine);
                offsetY = (s32)(radius * sine);
                if (elapsed < 10) {
                    cutoff = 255 - elapsed * 255 / 10;
                } else if (elapsed < 40) {
                    cutoff = 0;
                } else {
                    cutoff = (phase - 90) * 255 / 10;
                }
                tile = i % 3 + 7;
                particle = campD8MakeSprite(NULL, gCampResources[CAMP_RES_MAIN05], tile);
                particle->depth = depth;
                particle->x = centerX + (f32)offsetX;
                particle->y = centerY - (f32)offsetY;
                particle->alphaCutoff = cutoff;
                campD8DrawSpriteNode(particle, 1);
                campD8FreeSpriteNode(particle);
            }
        }
    }
}

/* Entrance animation of a party member's status block: the header slides in, then the level digits, the HP and SP
 * bars, the condition icon and the ailment icons, each fading in over its own window of `phase`. The slide offset is
 * computed for the windows at phase 1, 4 and 6 as well, where nothing reads it (stores at 001245c8, 001246e8 and
 * 00124784 onwards). */
// FUN_00124370
void h_campStatusDrawStatusTransition(CampVec2 position, f32 alpha, s16 pcId, s32 phase)
{
    /* The sprite draws ignore their first argument. Retail leaves a0 untouched for the first one (00124468) and
     * forwards the unassigned s2 for the level digits (001245d8, 00124660). */
    MaestroRenderNode* inheritedParent;
    MaestroRenderNode* firstParent;
    s32 fade;
    void* font;
    s32 scaled;
    s32 hpRatio;
    s32 barOffset;
    s32 hpOffset;
    s32 spOffset;
    s32 spRatio;
    CampVec2 sliding;
    CampVec2 header;
    CampVec2 levelPanel;

    if (phase < 3) {
        fade = 255 - phase * 255 / 3;
        sliding.x = (f32)((3 - phase) * 20 / 3);
    } else {
        sliding.x = 0.0f;
        fade = 0;
    }
    sliding.x = position.x - sliding.x;
    sliding.y = position.y;
    header = sliding;
    campD8DrawSprite(firstParent, gCampResources[CAMP_RES_MAIN05], 0, 22.0f + header.x, (39.0f + header.y) - 12.0f, (u8)fade, alpha);
    if (phase != 0) {
        if (phase < 4) {
            fade = 255 - (phase - 1) * 255 / 3;
            sliding.x = (f32)((4 - phase) * 40 / 3);
        } else {
            fade = 0;
            sliding.x = 0.0f;
        }
        sliding.x = position.x - sliding.x;
        sliding.y = position.y;
    }
    if (phase >= 4) {
        if (phase < 9) {
            fade = 255 - (phase - 4) * 255 / 4;
        } else {
            fade = 0;
        }
        levelPanel = position;
        if (datGetLevel(pcId) >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedParent, font, datGetLevel(pcId) / 10 + 11, 81.0f + levelPanel.x,
                          ((52.0f + levelPanel.y) - 1.0f) - 12.0f, (u8)fade, alpha);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedParent, font, datGetLevel(pcId) % 10 + 11, 96.0f + levelPanel.x,
                      ((52.0f + levelPanel.y) - 1.0f) - 12.0f, (u8)fade, alpha);
    }
    if (phase >= 4) {
        if (phase < 9) {
            /* Retail subtracts from the fade of the level digits here (addiu a0,s1,-4 at 0012468c), not from phase. */
            fade = 255 - (fade - 4) * 255 / 4;
            sliding.x = (f32)((9 - phase) * 40 / 4);
        } else {
            fade = 0;
            sliding.x = 0.0f;
        }
        sliding.x = position.x - sliding.x;
        sliding.y = position.y;
    }
    if (phase >= 6) {
        if (phase < 11) {
            fade = 255 - (phase - 6) * 255 / 4;
            sliding.x = (f32)((11 - phase) * 40 / 4);
        } else {
            fade = 0;
            sliding.x = 0.0f;
        }
        sliding.x = position.x - sliding.x;
        sliding.y = position.y;
    }
    if (phase >= 11) {
        if (phase < 15) {
            fade = 255 - (phase - 11) * 255 / 4;
            scaled = datGetHp(pcId) * 76;
            hpRatio = scaled / datGetMaxHp(pcId);
            hpOffset = hpRatio * (phase - 11) / 4;
            if (hpRatio < hpOffset) {
                hpOffset = hpRatio;
            }
            barOffset = 76 - hpOffset;
        } else {
            fade = 0;
            scaled = datGetHp(pcId) * 76;
            barOffset = 76 - scaled / datGetMaxHp(pcId);
        }
        h_campStatusDrawHp(position, alpha, pcId, barOffset, fade);
    }
    if (phase >= 15) {
        if (phase < 19) {
            fade = 255 - (phase - 15) * 255 / 4;
            scaled = datGetSp(pcId) * 76;
            spRatio = scaled / datGetMaxSp(pcId);
            spOffset = spRatio * (phase - 15) / 4;
            if (spRatio < spOffset) {
                spOffset = spRatio;
            }
            barOffset = 76 - spOffset;
        } else {
            fade = 0;
            scaled = datGetSp(pcId) * 76;
            barOffset = 76 - scaled / datGetMaxSp(pcId);
        }
        h_campStatusDrawSp(position, alpha, pcId, barOffset, fade);
    }
    if (phase >= 15) {
        if (phase < 19) {
            fade = 255 - (phase - 15) * 255 / 4;
            sliding.x = (f32)((19 - phase) * 40 / 4);
        } else {
            fade = 0;
            sliding.x = 0.0f;
        }
        sliding.x = position.x - sliding.x;
        sliding.y = position.y;
        h_campStatusDrawPhysicalCondition(sliding, alpha, pcId, fade);
    }
    if (phase >= 16) {
        if (phase < 20) {
            /* As above: retail subtracts from the previous fade (addiu v1,s1,-0x10 at 00124ab0). */
            fade = 255 - (fade - 16) * 255 / 4;
        } else {
            fade = 0;
        }
        h_campStatusDrawBadStatus(position, alpha, pcId, fade);
    }
}

// FUN_00124B30
void h_campStatusDrawStatus(CampVec2 position, CampVec2 unused,
                            f32 alpha, s16 pcId, s32 fade)
{
    /* retail: the icon draw (0x00124ba4) leaves $a0 untouched for its parent; the two level draws take theirs from the
     * unassigned $s1 (`daddu $a0,$s1,$zero` at 0x00124c44 and 0x00124ccc), so they are two unset parents, not one */
    MaestroRenderNode* iconParent;
    MaestroRenderNode* levelParent;
    CampVec2 header;
    CampVec2 digits;
    void* font;
    s32 level;
    s32 hpBarOffset;
    s32 spBarOffset;

    header = position;
    campD8DrawSprite(iconParent, gCampResources[CAMP_RES_MAIN05], 0, header.x + 22.0f,
                 (39.0f + header.y) - 12.0f, fade, alpha);
    digits = position;
    if (datGetLevel(pcId) >= 10) {
        font = H_Maestro_GetCampFontSpritePack(2);
        level = datGetLevel(pcId);
        campD8DrawSprite(levelParent, font, level / 10 + 0xb, digits.x + 81.0f,
                     (52.0f + digits.y) - 1.0f - 12.0f, fade, alpha);
    }
    font = H_Maestro_GetCampFontSpritePack(2);
    level = datGetLevel(pcId);
    campD8DrawSprite(levelParent, font, level % 10 + 0xb, digits.x + 96.0f,
                 (52.0f + digits.y) - 1.0f - 12.0f, fade, alpha);

    hpBarOffset = 0x4c - (datGetHp(pcId) * 0x4c) / datGetMaxHp(pcId);
    /* retail sign-extends pcId once into $s0 (0x00124d24) for both bar draws, so they take an s32 pcId */
    h_campStatusDrawHp(position, alpha, pcId, hpBarOffset, fade);
    spBarOffset = 0x4c - (datGetSp(pcId) * 0x4c) / datGetMaxSp(pcId);
    h_campStatusDrawSp(position, alpha, pcId, spBarOffset, fade);
    h_campStatusDrawPhysicalCondition(position, alpha, pcId, fade);
    h_campStatusDrawBadStatus(position, alpha, pcId, fade);
}


// FUN_00124E00
void h_campStatusDrawPersona(CampVec2 position, CampVec2 otherPosition, f32 depth,
                  DatPersonaWork* persona, s32 mode, s32 frame, s32 fade)
{
    switch (mode) {
    case 0:
        h_campStatusDrawPersonaTransition(position, depth, persona, frame);
        break;
    case 1:
        h_campStatusDrawPersonaSteady(position, otherPosition, depth, persona, fade);
        break;
    }
}
/* Draw the Persona level digits of the status panel header. */
// FUN_00124E60
void h_campStatusDrawPersonaLevel(CampVec2 position, f32 depth, DatPersonaWork* personaData, s32 fade)
{
    DatPersonaWork* persona = personaData;
    u8 level;
    MaestroRenderNode* parent;

    level = persona->level;
    if (level >= 10) {
        campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(2),
                                 level / 10 + 0xb,
                                 position.x + 67.0f,
                                 position.y + 127.0f, fade, depth);
        campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(2),
                                 persona->level % 10 + 0xb,
                                 position.x + 82.0f,
                                 position.y + 127.0f, fade, depth);
    } else {
        campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(2),
                                 level % 10 + 0xb,
                                 position.x + 75.0f,
                                 position.y + 127.0f, fade, depth);
    }
}
/* The persona name line of the status page and, once the persona has the mark datPersonaGetHeartItemState tests, its ring: a frame
 * sprite and, when fully faded in, the ring with its glow and two sparks. The sums 256.0f + x and 112.0f + y are
 * written at each use; retail keeps them in the registers of x and y. */
// FUN_00124FD0
void h_campStatusDrawPersonaNameAndRing(CampVec2 position, f32 depth, DatPersonaWork* persona, s32 fade)
{
    char text[0x100];
    f32 x;
    f32 y;
    s32 opacity;
    s32 cutoff;
    /* One local is the unassigned first argument of the frame draw (daddu a0,s2,zero at 001251a4; the draw ignores
     * it) and then the ring sprite. */
    MaestroRenderNode* sprite;
    MaestroRenderNode* glow;
    MaestroRenderNode* spark;
    s32 glowAlpha;
    s32 sparkAlpha;
    s32 frame;
    f32 scale;

    y = position.y;
    x = position.x;
    opacity = 255 - fade;
    cutoff = 255 - opacity;
    sprintf(text, sCampHpNameFormat, datPersonaGetName(persona->id));
    frFontDrawTextWidthScaled(111.0f + x, 122.0f + y, depth, opacity | 0xffffff00U, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x74);
    if (datPersonaGetHeartItemState(persona) != 0) {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, 4);
        RpSkyRenderStateSet((RpSkyRenderState)2, (void*)0x44);
        RpSkyRenderStateSet((RpSkyRenderState)3, (void*)0x717FB);
        x += 20.0f;
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_MAIN05], 0x1a, 252.0f + x, 110.0f + y, (u8)cutoff, depth);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
        if (cutoff == 0) {
            /* The ring, then the pulsing glow on a 20-frame counter, then two sparks that grow and fade in opposite
             * phase of its triangle wave. */
            sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_MAIN05], 0x1b);
            sprite->depth = depth;
            sprite->x = 256.0f + x;
            sprite->y = 112.0f + y;
            sprite->alphaCutoff = cutoff;
            campD8DrawSpriteNode(sprite, 0);
            campD8FreeSpriteNode(sprite);
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
            sCampStatusGlowFrame++;
            if (sCampStatusGlowFrame >= 20) {
                sCampStatusGlowFrame = 0;
            }
            RpSkyRenderStateSet((RpSkyRenderState)2, (void*)0x48);
            RpSkyRenderStateSet((RpSkyRenderState)3, (void*)0x71801);
            glowAlpha = sCampStatusGlowFrame * 128 / 10;
            glow = campD8MakeSprite(NULL, gCampResources[CAMP_RES_MAIN05], 0x1c);
            glow->depth = depth;
            glow->x = 256.0f + x;
            glow->y = 112.0f + y;
            glow->alphaCutoff = 0;
            glow->alphaLoss = glowAlpha + 127;
            glow->xScale = 0x1000;
            glow->yScale = 0x1000;
            campD8DrawSpriteNode(glow, 0);
            campD8FreeSpriteNode(glow);
            RpSkyRenderStateSet((RpSkyRenderState)2, (void*)0x44);
            RpSkyRenderStateSet((RpSkyRenderState)3, (void*)0x717FB);
            frame = sCampStatusGlowFrame;
            scale = (f32)((10 - (frame > 10 ? 20 - frame : frame)) * 1304 / 10);
            scale += 3096.0f;
            if (frame > 10) {
                frame = 20 - frame;
            }
            sparkAlpha = frame * 102 / 10;
            spark = campD8MakeSprite(NULL, gCampResources[CAMP_RES_MAIN05], 0x1e);
            spark->depth = depth;
            spark->alphaCutoff = 0;
            spark->alphaLoss = sparkAlpha + 102;
            spark->xScale = scale;
            spark->yScale = scale;
            spark->x = 19.0f + (256.0f + x - campD8GetSpriteWidth(spark) / 2.0f);
            spark->y = 15.0f + (112.0f + y - campD8GetSpriteHeight(spark) / 2.0f);
            campD8DrawSpriteNode(spark, 0);
            campD8FreeSpriteNode(spark);
            frame = sCampStatusGlowFrame;
            scale = (f32)((frame > 10 ? 20 - frame : frame) * 1304 / 10);
            scale += 3096.0f;
            if (frame > 10) {
                frame = 20 - frame;
            }
            sparkAlpha = (10 - frame) * 102 / 10;
            spark = campD8MakeSprite(NULL, gCampResources[CAMP_RES_MAIN05], 0x1d);
            spark->depth = depth;
            spark->alphaCutoff = 0;
            spark->alphaLoss = sparkAlpha + 102;
            spark->xScale = scale;
            spark->yScale = scale;
            spark->x = 19.0f + (256.0f + x - campD8GetSpriteWidth(spark) / 2.0f);
            spark->y = 15.0f + (112.0f + y - campD8GetSpriteHeight(spark) / 2.0f);
            campD8DrawSpriteNode(spark, 0);
            campD8FreeSpriteNode(spark);
        }
    }
}
/* nd 15 -> 0: retain the per-layer coordinate snapshot and branch-local fade. */
#pragma push
#pragma opt_propagation off
/* Removing this loses h_campStatusDrawPersonaTransition (MATCH nd0 -> MISMATCH nd23) - measured. */
#pragma opt_rebuildconditionals off
// FUN_00125740
void h_campStatusDrawPersonaTransition(CampVec2 position, f32 depth, DatPersonaWork* persona, s32 animationFrame)
{
    // Draws ignore context. The first keeps a0 at 00125840; later draws use inherited s4 at 00125938.
    MaestroRenderNode* inheritedParent;
    MaestroRenderNode* firstParent;
    MaestroBlobNode* arcanaAtlas;
    s16 elapsed;
    s32 panelFade;
    s32 arcanaFade;
    s32 levelFade;
    s32 statsFade;
    s32 arcana;
    s32 level;
    CampVec2 sliding;
    CampVec2 firstPanel;
    CampVec2 arcanaPanel;
    CampVec2 levelPanel;

    if ((s16)animationFrame < 15) {
        return;
    }
    elapsed = (s16)((s16)animationFrame - 15);
    if (elapsed < 3) {
        panelFade = 255 - elapsed * 255 / 3;
        sliding.x = (f32)((3 - elapsed) * 20 / 3);
        sliding.x = position.x - sliding.x;
        sliding.y = position.y;
    } else {
        panelFade = 0;
        sliding = position;
    }
    firstPanel = sliding;
    campD8DrawSprite(firstParent, gCampResources[CAMP_RES_MAIN05], 1, 22.0f + firstPanel.x, 117.0f + firstPanel.y,
                 (u8)panelFade, depth);
    if (elapsed > 0) {
        if (elapsed < 5) {
            arcanaFade = 255 - ((s16)elapsed - 1) * 255 / 4;
            sliding.x = (f32)((5 - elapsed) * 60 / 4);
            sliding.x = position.x - sliding.x;
            sliding.y = position.y;
        } else {
            arcanaFade = 0;
            sliding = position;
        }
        arcanaPanel = sliding;
        arcanaAtlas = gCampResources[CAMP_RES_MAIN03];
        arcana = datPersonaGetArcana(persona->id) - 1;
        campD8DrawSprite(inheritedParent, arcanaAtlas, arcana, 105.0f + arcanaPanel.x, 142.0f + arcanaPanel.y,
                     (u8)arcanaFade, depth);
    }
    if (elapsed >= 5) {
        if (elapsed < 9) {
            levelFade = 255 - (elapsed - 5) * 255 / 4;
        } else {
            levelFade = 0;
        }
        levelPanel = position;
        level = persona->level;
        if (level >= 10) {
            f32 top = levelPanel.y;
            f32 digitY = 127.0f + top;
            MaestroBlobNode* font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedParent, font, level / 10 + 11, 67.0f + levelPanel.x, digitY,
                         (u8)levelFade, depth);
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedParent, font, persona->level % 10 + 11, 82.0f + levelPanel.x, digitY,
                         (u8)levelFade, depth);
        } else {
            MaestroBlobNode* font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedParent, font, level % 10 + 11, 75.0f + levelPanel.x, 127.0f + levelPanel.y,
                         (u8)levelFade, depth);
        }
    }
    if (elapsed >= 6) {
        if (elapsed < 9) {
            statsFade = 255 - (elapsed - 6) * 255 / 3;
        } else {
            statsFade = 0;
        }
        h_campStatusDrawPersonaNameAndRing(position, depth, persona, statsFade);
    }
}
#pragma pop

/* measured: h_campStatusDrawPersonaSteady nd 251 -> 0; retain the level-row Y load before applying its offset. */
#pragma push
#pragma opt_propagation off
// FUN_00125B40
void h_campStatusDrawPersonaSteady(CampVec2 position, CampVec2 unused, f32 depth, DatPersonaWork* persona, s32 fade)
{
    MaestroRenderNode* inheritedParent;
    MaestroRenderNode* firstParent;
    MaestroBlobNode* arcanaAtlas;
    s32 arcana;
    s32 level;
    CampVec2 firstPanel;
    CampVec2 arcanaPanel;
    CampVec2 levelPanel;

    firstPanel = position;
    // The sprite API ignores its first argument; retail leaves a0 untouched at 00125ba8.
    campD8DrawSprite(firstParent, gCampResources[CAMP_RES_MAIN05], 1,
                 22.0f + firstPanel.x, 117.0f + firstPanel.y, (u8)fade, depth);
    arcanaPanel = position;
    arcanaAtlas = gCampResources[CAMP_RES_MAIN03];
    arcana = datPersonaGetArcana(persona->id) - 1;
    // The remaining sprite calls use the inherited s1 at 00125bf8, 00125c68, 00125cb4 and 00125d14.
    campD8DrawSprite(inheritedParent, arcanaAtlas, arcana,
                 105.0f + arcanaPanel.x, 142.0f + arcanaPanel.y, (u8)fade, depth);
    levelPanel = position;
    level = persona->level;
    if (level >= 10) {
        f32 top = levelPanel.y;
        f32 digitY = 127.0f + top;
        MaestroBlobNode* font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedParent, font, level / 10 + 11, 67.0f + levelPanel.x, digitY, (u8)fade, depth);
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedParent, font, persona->level % 10 + 11, 82.0f + levelPanel.x, digitY, (u8)fade, depth);
    } else {
        MaestroBlobNode* font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedParent, font, level % 10 + 11,
                     75.0f + levelPanel.x, 127.0f + levelPanel.y, (u8)fade, depth);
    }
    h_campStatusDrawPersonaNameAndRing(position, depth, persona, fade);
}
#pragma pop
/* Work of the "H_PcStatusParts00" task (0xc bytes, allocated by h_campStatusUpdatePartsTask at 00126b90). */
typedef struct CampPcStatusPartsWork
{
    s32 state;      /* 0x00 */
    s16 mode;       /* 0x04: 0 entrance, 1 fade out, 2 fade in */
    s16 frame;      /* 0x06 */
    s32 alpha;      /* 0x08: written by the status task every frame */
} CampPcStatusPartsWork;

/* Update callback of the "H_PcStatusParts00" task: the backdrop, the frame sprite and the footer strip of the status
 * page. Mode 0 is the entrance (the backdrop slides away over frames 5-19 while the frame sprite settles and the
 * footer fades in), mode 1 fades the frame and footer out over eight frames, mode 2 fades them back in. */
/* measured: h_campStatusUpdatePcStatusPartsTask nd 115 -> 0 with opt_lifetimes on (the sprite and the fade take a register per mode: s3/s0,
 * s0/s3, s2/s0 in retail). */
#pragma push
#pragma opt_lifetimes on
// FUN_00125D70
void* h_campStatusUpdatePcStatusPartsTask(KwlnTask* task)
{
    CampPcStatusPartsWork* work = task->workData;
    /* Never assigned: the footer draws ignore their first argument and retail forwards inherited s1 (00126188). */
    MaestroRenderNode* parent;
    s16 elapsed;
    MaestroRenderNode* sprite;
    s32 scale;
    s32 fade;
    s16 cutoff;
    s16 step;
    const RwTexture* texture;
    s32 slide;
    f32 offsetX;
    f32 offsetY;
    f32 progress;
    f32 slideX;
    f32 slideY;

    switch (work->state) {
    case 0:
        work->frame = 0;
        work->state = 1;
        /* fallthrough */
    case 1:
        if (work->mode == 0) {
            if (work->frame < 5) {
                if (sCampPersonaControlTask == NULL) {
                    texture = NULL;
                } else {
                    CampPersonaTextureControlWork* textureWork = sCampPersonaControlTask->workData;
                    if (textureWork->state == CAMP_PERSONA_TEXTURE_FINISHED) {
                        texture = textureWork->texture;
                    } else {
                        texture = NULL;
                    }
                }
                if (texture != NULL) {
                    H_Maestro_DrawWideTexturedBand(102.0f, 0xffffffffU, 0x4fa4ff19U, 0.0f, -87.0f, 640, 640, texture);
                }
                h_campNoopRootDrawCallback(0.0f, 0.0f, 102.0f, 0, 0);
                sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
                sprite->depth = 101.0f;
                sprite->x = 428.0f;
                sprite->y = 27.0f;
                sprite->alphaCutoff = 0;
                sprite->xScale = 0;
                sprite->yScale = 0;
                campD8DrawSpriteNode(sprite, 1);
                campD8FreeSpriteNode(sprite);
            }
            if (work->frame >= 5 && work->frame < 20) {
                elapsed = work->frame - 5;
                slide = elapsed * 800 / 15;
                slideX = (f32)-slide;
                slideY = (f32)slide;
                if (sCampPersonaControlTask == NULL) {
                    texture = NULL;
                } else {
                    CampPersonaTextureControlWork* textureWork = sCampPersonaControlTask->workData;
                    if (textureWork->state == CAMP_PERSONA_TEXTURE_FINISHED) {
                        texture = textureWork->texture;
                    } else {
                        texture = NULL;
                    }
                }
                if (texture != NULL) {
                    H_Maestro_DrawWideTexturedBand(102.0f, 0xffffffffU, 0x4fa4ff19U, slideX, -87.0f + slideY, 640, 640, texture);
                }
                h_campNoopRootDrawCallback(0.0f, 0.0f, 102.0f, elapsed > 10 ? 255 : elapsed * 255 / 10, 0);
            }
            if (work->frame >= 5) {
                if (work->frame < 15) {
                    elapsed = work->frame - 5;
                    progress = (f32)elapsed;
                    offsetX = 21.0f * progress / 10.0f;
                    offsetY = 2.0f * progress / 10.0f;
                    scale = 0x1000 - elapsed * 472 / 10;
                } else {
                    offsetX = 21.0f;
                    offsetY = 2.0f;
                    scale = 0xe28;
                }
                sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
                sprite->depth = 101.0f;
                sprite->x = 428.0f + offsetX;
                sprite->y = 27.0f + offsetY;
                sprite->alphaCutoff = 0;
                sprite->xScale = scale;
                sprite->yScale = scale;
                campD8DrawSpriteNode(sprite, 1);
                campD8FreeSpriteNode(sprite);
            }
            if (work->frame >= 15) {
                step = elapsed - 10;
                if (work->frame < 20) {
                    fade = 255 - step;
                } else {
                    fade = 0;
                }
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 0, 34.0f, 415.0f, (u8)fade, 100.0f);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 9, 50.0f, 415.0f, (u8)fade, 100.0f);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 11, 194.0f, 415.0f, (u8)fade, 100.0f);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP06], 1, 561.0f, 415.0f, (u8)fade, 100.0f);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP06], 4, 382.0f, 415.0f, (u8)fade, 100.0f);
            }
            if (work->frame < 20) {
                work->frame++;
            }
        } else if (work->mode == 1) {
            if (work->frame == 8) {
                cutoff = 0;
            } else {
                cutoff = 255 - work->frame * 255 / 8;
                work->frame++;
            }
            sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
            sprite->depth = 101.0f;
            sprite->x = 449.0f;
            sprite->y = 29.0f;
            sprite->alphaCutoff = cutoff;
            sprite->xScale = 0xe28;
            sprite->yScale = 0xe28;
            campD8DrawSpriteNode(sprite, 1);
            campD8FreeSpriteNode(sprite);
            campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 0, 34.0f, 415.0f, (u8)cutoff, 100.0f);
            campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 9, 50.0f, 415.0f, (u8)cutoff, 100.0f);
            campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 11, 194.0f, 415.0f, (u8)cutoff, 100.0f);
            campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP06], 1, 561.0f, 415.0f, (u8)cutoff, 100.0f);
            campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP06], 4, 382.0f, 415.0f, (u8)cutoff, 100.0f);
        } else if (work->mode == 2) {
            if (work->frame != 8) {
                cutoff = work->frame * 255 / 8;
                work->frame++;
                sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
                sprite->depth = 101.0f;
                sprite->x = 449.0f;
                sprite->y = 29.0f;
                sprite->alphaCutoff = cutoff;
                sprite->xScale = 0xe28;
                sprite->yScale = 0xe28;
                campD8DrawSpriteNode(sprite, 1);
                campD8FreeSpriteNode(sprite);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 0, 34.0f, 415.0f, (u8)cutoff, 100.0f);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 9, 50.0f, 415.0f, (u8)cutoff, 100.0f);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP01], 11, 194.0f, 415.0f, (u8)cutoff, 100.0f);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP06], 1, 561.0f, 415.0f, (u8)cutoff, 100.0f);
                campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP06], 4, 382.0f, 415.0f, (u8)cutoff, 100.0f);
            }
        }
        break;
    }
    return NULL;
}
#pragma pop



// FUN_001266e0. Destroy callback of the "H_PcStatusParts00" task
void h_campStatusDestroyPcStatusPartsTask(KwlnTask* task)
{
    RwFree(task->workData);
}

/* measured: h_campStatusDrawViewport nd 52 -> 0; initialize the common vertex values before the loop. */
#pragma push
#pragma opt_loop_invariants on
// FUN_00126710
void h_campStatusDrawViewport(RwTexture* texture, CampVec2 position, f32 depth, s32 alpha)
{
    RwIm2DVertex vertices[4];
    RwCamera* camera;
    f32 recipZ;
    f32 right;
    f32 bottom;
    f32 lowerTop;
    f32 lowerBottom;
    s32 i;

    camera = kwlnGetMainCamera();
    recipZ = 1.0f / camera->nearPlane;
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, 4); /* rwTEXTUREADDRESSBORDER */

    for (i = 0; i < 4; i++) {
        RwSky2DVertexFields* v = &vertices[i].u.els;
        v->color.r = 255.0f;
        v->color.g = 255.0f;
        v->color.b = 255.0f;
        v->color.a = (f32)alpha;
        v->scrVertex.z = RwIm2DGetNearScreenZ() - depth;
        v->recipZ = recipZ;
    }
    vertices[0].u.els.scrVertex.x = position.x;
    vertices[0].u.els.scrVertex.y = position.y;
    right = 512.0f + position.x;
    vertices[1].u.els.scrVertex.x = right;
    vertices[1].u.els.scrVertex.y = position.y;
    vertices[2].u.els.scrVertex.x = position.x;
    bottom = 1024.0f + position.y;
    vertices[2].u.els.scrVertex.y = bottom;
    vertices[3].u.els.scrVertex.x = right;
    vertices[3].u.els.scrVertex.y = bottom;
    vertices[0].u.els.u = 0.0f;
    vertices[0].u.els.v = 0.0f;
    vertices[1].u.els.u = 1.0f;
    vertices[1].u.els.v = 0.0f;
    vertices[2].u.els.u = 0.0f;
    vertices[2].u.els.v = 1.0f;
    vertices[3].u.els.u = 1.0f;
    vertices[3].u.els.v = 1.0f;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture->raster);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

    vertices[0].u.els.scrVertex.x = position.x;
    lowerTop = 80.0f + bottom;
    vertices[0].u.els.scrVertex.y = lowerTop;
    vertices[1].u.els.scrVertex.x = right;
    vertices[1].u.els.scrVertex.y = lowerTop;
    vertices[2].u.els.scrVertex.x = position.x;
    lowerBottom = 80.0f + (1024.0f + bottom);
    vertices[2].u.els.scrVertex.y = lowerBottom;
    vertices[3].u.els.scrVertex.x = right;
    vertices[3].u.els.scrVertex.y = lowerBottom;
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture->raster);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
}

#pragma pop
void h_campStatusDrawPanelFrame(s16 pcId, CampVec2 position, s32 alpha);
void* h_campStatusUpdatePartsTask(KwlnTask* task);

/* Creates the "H_PcStatusParts00" child with the screen as its mode. */
static inline KwlnTask* h_campStatusCreatePcStatusPartsTask(KwlnTask* parent, s16 mode)
{
    CampPcStatusPartsWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampPcStatusPartsWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_PcStatusParts00", KWLN_PRIO_ETC_DRAW_MINUS_1, h_campStatusUpdatePcStatusPartsTask, h_campStatusDestroyPcStatusPartsTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->mode = mode;
    return task;
}

/* Update callback of the "H_CampStatusDraw" task: loads the scrolling backdrop texture, waits for the root menu to
 * clear, starts the parts child and then runs the status page (state 4: fade in, detail slide for screen 1, input)
 * and its two ways out (5-6: fade, 7-8: slide). The backdrop strip scrolls one pixel a frame and wraps at -1104 (the
 * wrap in state 5 is -1064 in retail, 00127088). */
// FUN_001269A0
void* h_campStatusUpdatePartsTask(KwlnTask* task)
{
    CampStatusPartsWork* work = task->workData;
    CampVec2 position;
    u32 ready;
    s32 fade;

    switch (work->state) {
    case 0:
        work->scrollY = -20.0f;
        if (datGetScenarioMode() != 0) {
            work->archive = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "camp/status/AGS_i_camp_hum_blue_03.tmx", 0, 0, 0, 0, 0, 0, 0, 0, "_h_camp_status.c",
                                          0x6ef);
        } else {
            work->archive = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "camp/status/i_camp_hum_blue.tmx", 0, 0, 0, 0, 0, 0, 0, 0, "_h_camp_status.c",
                                          0x6f1);
        }
        work->state = 1;
        break;
    case 1:
        work->parsedResource = hsfdAsyncTakeResult(work->archive, &ready, 0);
        if (ready != 0) {
            work->state = 2;
        }
        break;
    case CAMP_STATUS_PARTS_REQUEST_STATUS:
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_STATUS) != 0) {
            work->state = 3;
        }
        break;
    case CAMP_STATUS_PARTS_WAIT_STATUS:
        if (((CampMenuWork*)sCampMenuTask->workData)->transitionComplete != 0) {
            if (work->screen == 0) {
                CampRootDrawWork* root;

                work->detailFrame = 0;
                root = sCampRootDrawTask->workData;
                h_campStartRootMenuEntryFadeOut(root, 100.0f);
                root->state = 8;
                root->frame = 0x16;
            } else if (work->screen == 1) {
                work->detailFrame = 0;
            }
            work->partsTask = h_campStatusCreatePcStatusPartsTask(task, work->screen);
            h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_STATUS);
            h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_STATUS);
            ((CampPcStatusPartsWork*)work->partsTask->workData)->alpha = work->alpha;
            work->state = 4;
        }
        break;
    case CAMP_STATUS_PARTS_ACTIVE:
        if (work->alpha != 255) {
            work->alpha += 10;
            if (work->alpha > 255) {
                work->alpha = 255;
            }
        }
        if (work->screen != 0) {
            ((CampPcStatusPartsWork*)work->partsTask->workData)->alpha = work->alpha;
        }
        if (work->screen == 1) {
            if (work->detailFrame == 8) {
                position.x = 188.0f;
                position.y = work->scrollY;
                h_campStatusDrawViewport(work->parsedResource, position, 105.0f, 255);
                work->scrollY -= 1.0f;
                if (work->scrollY < -1104.0f) {
                    work->scrollY = 0.0f;
                }
                position.x = 0.0f;
                position.y = 0.0f;
                fade = 0;
                if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                    work->result = -1;
                } else {
                    s32 goRight = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_RIGHT) ||
                                  (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_RIGHT);
                    if (goRight) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->result = 1;
                    }
                }
            } else {
                position.x = 188.0f - (f32)((8 - work->detailFrame) * 200 / 8);
                position.y = work->scrollY;
                h_campStatusDrawViewport(work->parsedResource, position, 105.0f, 255);
                work->scrollY -= 1.0f;
                if (work->scrollY < -1104.0f) {
                    work->scrollY = 0.0f;
                }
                position.x = (f32)-((8 - work->detailFrame) * 500 / 8);
                position.y = 0.0f;
                fade = (s16)(255 - (s16)(work->detailFrame * 255 / 8));
                work->detailFrame++;
            }
            h_campStatusDrawPanelFrame(PC_HERO, position, fade);
        } else {
            if (work->detailFrame == 8) {
                position.x = 188.0f;
                position.y = work->scrollY;
                h_campStatusDrawViewport(work->parsedResource, position, 105.0f, 255);
                work->scrollY -= 1.0f;
                if (work->scrollY < -1104.0f) {
                    work->scrollY = 0.0f;
                }
            } else {
                work->detailFrame++;
            }
            position.x = 0.0f;
            position.y = 0.0f;
            h_campStatusDrawPanelFrame(PC_HERO, position, (s16)(255 - work->alpha));
            if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->result = -1;
            } else {
                s32 goRight = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_RIGHT) ||
                              (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_RIGHT);
                if (goRight) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->result = 1;
                }
            }
        }
        break;
    case CAMP_STATUS_PARTS_REQUEST_ROOT:
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ROOT) != 0) {
            work->state = 6;
        }
        position.x = 188.0f;
        position.y = work->scrollY;
        h_campStatusDrawViewport(work->parsedResource, position, 105.0f, 255);
        work->scrollY -= 1.0f;
        if (work->scrollY < -1064.0f) {
            work->scrollY = 0.0f;
        }
        position.x = 0.0f;
        position.y = 0.0f;
        h_campStatusDrawPanelFrame(PC_HERO, position, 0);
        break;
    case CAMP_STATUS_PARTS_FADE_OUT:
        work->alpha -= 25;
        if (work->alpha < 0) {
            return KWLNTASK_STOP;
        }
        position.x = 188.0f;
        position.y = work->scrollY;
        h_campStatusDrawViewport(work->parsedResource, position, 105.0f, 255);
        work->scrollY -= 1.0f;
        if (work->scrollY < -1104.0f) {
            work->scrollY = 0.0f;
        }
        position.x = 0.0f;
        position.y = 0.0f;
        h_campStatusDrawPanelFrame(PC_HERO, position, (s16)(255 - work->alpha));
        break;
    case CAMP_STATUS_PARTS_WAIT_DETAIL:
        position.x = 188.0f;
        position.y = work->scrollY;
        h_campStatusDrawViewport(work->parsedResource, position, 105.0f, 255);
        work->scrollY -= 1.0f;
        if (work->scrollY < -1104.0f) {
            work->scrollY = 0.0f;
        }
        position.x = 0.0f;
        position.y = 0.0f;
        h_campStatusDrawPanelFrame(PC_HERO, position, 0);
        if (((CampMenuWork*)sCampMenuTask->workData)->transitionComplete != 0) {
            CampPcStatusPartsWork* parts;

            work->detailFrame = 0;
            parts = work->partsTask->workData;
            parts->mode = 2;
            parts->frame = 0;
            work->state = 8;
        }
        break;
    case CAMP_STATUS_PARTS_SLIDE_OUT:
        work->detailFrame++;
        if (work->detailFrame == 8) {
            return KWLNTASK_STOP;
        }
        position.x = 188.0f - (f32)(work->detailFrame * 500 / 8);
        position.y = work->scrollY;
        h_campStatusDrawViewport(work->parsedResource, position, 105.0f, 255);
        work->scrollY -= 1.0f;
        if (work->scrollY < -1104.0f) {
            work->scrollY = 0.0f;
        }
        position.x = (f32)-(work->detailFrame * 500 / 8);
        position.y = 0.0f;
        h_campStatusDrawPanelFrame(PC_HERO, position, (s16)(work->detailFrame * 255 / 8));
        break;
    }
    return KWLNTASK_CONTINUE;
}

enum {
    CAMP_ATLAS_STATUS_FOOTER = CAMP_RES_MAIN05,
    CAMP_ATLAS_SOCIAL_STATS = CAMP_RES_STATUS01,
};

/* Stage the footer Y and EXP X separately (nd 2 with the same X local). The
 * scoped optimizer settings retain the retail coordinate and register order. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
#pragma opt_lifetimes on
// FUN_001273B0
void h_campStatusDrawPanelFrame(s16 pcId, CampVec2 position, s32 alpha)
{
    // The draw ignores this argument; retail forwards inherited $s3 at 0012742c.
    MaestroRenderNode* inheritedSprite;
    s32 count;
    s16 footerAlpha;
    s32 inverseAlpha;
    f32 y;
    f32 spanY;
    f32 leftX;
    f32 expX;
    f32 rightX;
    f32 levelX;
    f32 progressX;
    CampVec2 footer;
    f32 footerY;
    f32 originY;
    char text[264];

    y = position.y;
    spanY = (68.0f + y) - 19.0f;
    leftX = 21.0f + position.x;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x16, leftX, spanY, alpha, 100.0f);
    rightX = 127.0f + position.x;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x19, rightX, spanY, alpha, 100.0f);
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x16, leftX, spanY, alpha, 100.0f);
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x19, rightX, spanY, alpha, 100.0f);
    count = datGetAcademicLevel(datGetAcademicPoint(pcId));
    levelX = 129.0f + position.x;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], count - 1, levelX, (91.0f + y) - 19.0f, alpha, 100.0f);
    spanY = (82.0f + y) - 19.0f;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x1c, rightX, spanY, alpha, 100.0f);
    progressX = 128.0f + position.x;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x1d, progressX + (f32)((count - 1) * 20), spanY, alpha, 100.0f);

    spanY = (116.0f + y) - 19.0f;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x17, leftX, spanY, alpha, 100.0f);
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x1a, rightX, spanY, alpha, 100.0f);
    count = datGetCharmLevel(datGetCharmPoint(pcId));
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], count + 6, levelX, (139.0f + y) - 19.0f, alpha, 100.0f);
    spanY = (130.0f + y) - 19.0f;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x1c, rightX, spanY, alpha, 100.0f);
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x1d, progressX + (f32)((count - 1) * 20), spanY, alpha, 100.0f);

    spanY = (166.0f + y) - 19.0f;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x18, leftX, spanY, alpha, 100.0f);
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x1b, rightX, spanY, alpha, 100.0f);
    count = datGetCourageLevel(datGetCouragePoint(pcId));
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], count + 13, levelX, (189.0f + y) - 19.0f, alpha, 100.0f);
    spanY = (180.0f + y) - 19.0f;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x1c, rightX, spanY, alpha, 100.0f);
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_SOCIAL_STATS], 0x1d, progressX + (f32)((count - 1) * 20), spanY, alpha, 100.0f);

    footer = position;
    footerAlpha = (s16)alpha;
    inverseAlpha = 255 - footerAlpha;
    originY = footer.y;
    footerY = 339.0f + originY;
    leftX = 51.0f + footer.x;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_STATUS_FOOTER], 0x11, leftX, footerY, (u8)footerAlpha, 100.0f);
    expX = 254.0f + leftX;
    campD8DrawSprite(inheritedSprite, gCampResources[CAMP_ATLAS_STATUS_FOOTER], 0x22, expX, footerY, (u8)footerAlpha, 100.0f);
    sprintf(text, "%d", (s32)datGetExpUntilNextLevel(pcId));
    // Retail reads footer.x, not footer.y, for the text Y at 001279c4.
    fclDrawNumber((s32)expX, (s32)(2.0f + (339.0f + footer.x)), 100.0f,
                 (u8)inverseAlpha, 4, text, 1);
}
#pragma pop

#pragma opt_loop_invariants reset
// FUN_00127A40
void h_campStatusDestroyPartsTask(KwlnTask* task)
{
    CampStatusPartsWork* work;

    work = (CampStatusPartsWork*)task->workData;
    if (work->ownedResource != NULL) {
        H_Cdvd_Destroy(work->ownedResource);
        work->ownedResource = NULL;
    }
    if (work->parsedResource != NULL) {
        RwTextureDestroy(work->parsedResource);
        work->parsedResource = NULL;
    }
    RwFree(work);
}

// FUN_00127AB0
void h_campStatusBeginClose(KwlnTask* task)
{
    CampStatusPartsWork* work;

    work = (CampStatusPartsWork*)task->workData;
    work->state = 5;
}

// FUN_00127AD0
void h_campStatusBeginFade(KwlnTask* task)
{
    CampStatusPartsWork* work;

    work = (CampStatusPartsWork*)task->workData;
    work->state = 7;
}

// FUN_00127AF0
s32 h_campStatusGetResult(KwlnTask* task)
{
    CampStatusPartsWork* work;

    work = (CampStatusPartsWork*)task->workData;
    return work->result;
}

// Retail passes 0.0f in f12 at 0012313c and 0012341c; the factory ignores it.
// FUN_00127B00
KwlnTask* h_campStatusCreatePartsTask(KwlnTask* parent, u32 priority, f32 unused,
                                      CampVec2 position, s16 mode,
                                      s16 screen)
{
    CampStatusPartsWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampStatusPartsWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampStatusDraw", priority,
                          h_campStatusUpdatePartsTask,
                          h_campStatusDestroyPartsTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->position = position;
    work->unused20 = 1;
    work->mode = mode;
    work->screen = screen;
    ((CampMenuWork*)sCampMenuTask->workData)->transitionComplete = 0;
    return task;
}

/* Update of "H_CampStatusPersonaDraw" (the Status page's persona panel): requests root page 3, creates the persona
 * portrait child, plays the entrance (panelMode 0, 20 frames) or the fade-in, accepts Circle (result -1) and Left
 * (result 1); states 3-5 are the fade and slide exits. */
// FUN_00127C00
void* h_campStatusUpdatePanelTask(KwlnTask* task)
{
    CampStatusPanelWork* work = task->workData;
    CampVec2 position;
    s32 acceptsInput;

    position.y = 0.0f;
    position.x = position.y;
    switch (work->state) {
    case 0:
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_STATUS_PERSONA) != 0) {
            work->child = h_campPersonaCreateDispCtlDrawTask(task, KWLN_PRIO_ETC_DRAW, 100.0f, datGetPersonaId(PC_HERO), -1);
            work->state = 1;
        }
        break;
    case 1:
        if (((CampMenuWork*)sCampMenuTask->workData)->transitionComplete != 0) {
            work->animationFrame = 0;
            h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_STATUS_PERSONA);
            h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_STATUS_PERSONA);
            work->state = 2;
        }
        break;
    case CAMP_HERO_STATUS_PANEL_ACTIVE:
        acceptsInput = 0;
        h_campPersonaDispCtlDraw(work->child);
        if (work->panelMode == 0) {
            if (work->animationFrame != 20) {
                work->animationFrame++;
            } else {
                acceptsInput = 1;
            }
            position.y = 0.0f;
            position.x = position.y;
            h_campStatusRenderMode(position, 100.0f, datPersonaGetByPcId(PC_HERO), 0,
                                   work->animationFrame, 0);
        } else {
            if (work->alpha != 255) {
                work->alpha += 10;
                if (work->alpha > 255) {
                    work->alpha = 255;
                }
            } else {
                acceptsInput = 1;
            }
            position.y = 0.0f;
            position.x = position.y;
            h_campStatusRenderMode(position, 100.0f, datPersonaGetByPcId(PC_HERO), 2, 0,
                                   255 - work->alpha);
        }
        if (acceptsInput) {
            if (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->result = -1;
            } else {
                s32 goLeft = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_LEFT) ||
                             (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_LEFT);
                if (goLeft) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->result = 1;
                }
            }
        }
        break;
    case CAMP_HERO_STATUS_PANEL_FADE_OUT:
        work->alpha -= 25;
        if (work->alpha < 0) {
            return KWLNTASK_STOP;
        }
        position.y = 0.0f;
        position.x = position.y;
        h_campStatusRenderMode(position, 100.0f, datPersonaGetByPcId(PC_HERO), 2, 0,
                               255 - work->alpha);
        break;
    case CAMP_HERO_STATUS_PANEL_WAIT_TRANSITION:
        position.y = 0.0f;
        position.x = position.y;
        h_campStatusRenderMode(position, 100.0f, datPersonaGetByPcId(PC_HERO), 2, 0, 0);
        if (((CampMenuWork*)sCampMenuTask->workData)->transitionComplete != 0) {
            work->animationFrame = 0;
            work->state = 5;
        }
        break;
    case CAMP_HERO_STATUS_PANEL_EXIT_ANIMATION:
        if (work->animationFrame == 10) {
            return KWLNTASK_STOP;
        }
        work->animationFrame++;
        h_campStatusRenderMode(position, 100.0f, datPersonaGetByPcId(PC_HERO), 1,
                               work->animationFrame, 0);
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00127FC0
void h_campStatusDestroyPanelTask(KwlnTask* task)
{
    CampStatusPanelWork* work;

    work = (CampStatusPanelWork*)task->workData;
    RwFree(task->workData);
}

// FUN_00127FF0
void h_campStatusBeginPanelClose(KwlnTask* task)
{
    CampStatusPanelWork* work;

    work = (CampStatusPanelWork*)task->workData;
    work->alpha = 0xff;
    work->state = 3;
}

// FUN_00128010
void h_campStatusBeginPanelFade(KwlnTask* task)
{
    CampStatusPanelWork* work;

    work = (CampStatusPanelWork*)task->workData;
    work->animationFrame = 0;
    work->state = 4;
}

// FUN_00128030
s32 h_campStatusGetPanelResult(KwlnTask* task)
{
    CampStatusPanelWork* work;

    work = (CampStatusPanelWork*)task->workData;
    return work->result;
}

// Retail passes 0.0f in f12 at 001233d8; the factory ignores it.
// FUN_00128040
KwlnTask* h_campStatusCreatePanelTask(KwlnTask* parent, u32 priority, f32 unused,
                                      CampVec2 position, s16 mode,
                                      s16 panelMode)
{
    CampStatusPanelWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampStatusPanelWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampStatusPersonaDraw", priority,
                          h_campStatusUpdatePanelTask,
                          h_campStatusDestroyPanelTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->position = position;
    work->ready = 1;
    work->priorityMode = mode;
    ((CampMenuWork*)sCampMenuTask->workData)->transitionComplete = 0;
    work->panelMode = panelMode;
    return task;
}

/* Render mode switch of the persona stat panel: 0 transition (frame), 1 entering (frame), 2 steady (alpha), 3 the
 * stat-bar variant h_campStatusDrawStatBarsPanel. */
// FUN_00128140
void h_campStatusRenderMode(CampVec2 position, f32 scale, DatPersonaWork* persona,
                            s32 mode, s32 frame, s32 alpha)
{
    switch (mode) {
    case 0:
        h_campStatusDrawTransition(position, scale, persona, frame);
        break;
    case 1:
        h_campStatusDrawEntering(position, scale, persona, frame);
        break;
    case 2:
        h_campStatusDrawSteady(position, scale, persona, alpha);
        break;
    case 3:
        h_campStatusDrawStatBarsPanel(position, scale, persona, alpha);
        break;
    }
}

/* Draws one of the nine affinity header icons (sprite `row` 0..8 of gCampResources[CAMP_RES_STATUS02], x = position.x + 29 + 40 * n
 * with the third gap 50, y + 44). `row` is the display row of the affinity grid (CAMP_AFFINITY_ROW_*), not always an element id: rows 7 / 8
 * stand for the elements 8 / 9. */
// FUN_001281E0
void h_campStatusRenderAffinityIcon(CampVec2 position, f32 scale,
                                s32 row, s32 alpha)
{
    MaestroRenderNode* parent;

    switch (row) {
    case 0:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 0,
                                   position.x + 29.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    case 1:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 1,
                                   position.x + 69.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    case 2:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 2,
                                   position.x + 109.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    case 3:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 3,
                                   position.x + 159.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    case 4:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 4,
                                   position.x + 199.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    case 5:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 5,
                                   position.x + 239.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    case 6:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 6,
                                   position.x + 279.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    case 7:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 7,
                                   position.x + 319.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    case 8:
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], 8,
                                   position.x + 359.0f, position.y + 44.0f,
                                   (u8)alpha, scale);
        break;
    }
}

/* Draws the persona's nine affinity marks (elements 0-6, 8, 9 through datPersonaGetAffinity): frame 13 absorb, 14
 * repel, 12 null, 11 resist, 10 weak, otherwise 15; the row wraps to x = 162 after the third. */
// FUN_00128480
void h_campStatusDrawAffinityMarks(CampVec2 position, f32 scale, DatPersonaWork* persona,
                                s32 alpha)
{
    MaestroRenderNode* parent;
    u32 i;
    s32 value;
    s32 frame;
    f32 x;
    f32 y;

    x = position.x + 32.0f;
    y = position.y + 72.0f;
    for (i = 0; i < 9; i++) {
        switch (i) {
        case CAMP_AFFINITY_ROW_SLASH:
            value = datPersonaGetAffinity(persona, 0);
            break;
        case CAMP_AFFINITY_ROW_STRIKE:
            value = datPersonaGetAffinity(persona, 1);
            break;
        case CAMP_AFFINITY_ROW_PIERCE:
            value = datPersonaGetAffinity(persona, 2);
            break;
        case CAMP_AFFINITY_ROW_FIRE:
            value = datPersonaGetAffinity(persona, 3);
            break;
        case CAMP_AFFINITY_ROW_ICE:
            value = datPersonaGetAffinity(persona, 4);
            break;
        case CAMP_AFFINITY_ROW_ELEC:
            value = datPersonaGetAffinity(persona, 5);
            break;
        case CAMP_AFFINITY_ROW_WIND:
            value = datPersonaGetAffinity(persona, 6);
            break;
        case CAMP_AFFINITY_ROW_LIGHT:
            value = datPersonaGetAffinity(persona, 8);
            break;
        case CAMP_AFFINITY_ROW_DARK:
            value = datPersonaGetAffinity(persona, 9);
            break;
        }
        frame = 15;
        if ((value & AFFINITY_ABSORB) != 0) {
            frame = 13;
        }
        else if ((value & AFFINITY_REPEL) != 0) {
            frame = 14;
        }
        else if ((value & AFFINITY_NULL) != 0) {
            frame = 12;
        }
        else if ((value & AFFINITY_RESIST) != 0) {
            frame = 11;
        }
        else if ((value & AFFINITY_WEAK) != 0) {
            frame = 10;
        }
        campD8DrawSprite(parent, gCampResources[CAMP_RES_STATUS02], frame, x,
                                 y, (u8)alpha, scale);
        if (i == CAMP_AFFINITY_ROW_PIERCE) {
            x = 162.0f;
        }
        else {
            x += 40.0f;
        }
    }
}

/* measured: h_campStatusDrawStatValues nd 2 -> 0 (1,308 bytes); keep the first row Y load before the panel offset. */
#pragma push
#pragma opt_propagation off
#pragma opt_common_subs off
// FUN_00128720
void h_campStatusDrawStatValues(CampVec2 position, f32 depth,
                                const CampStatPreview* preview, DatPersonaWork* persona, s32 fade)
{
    // Retail uses inherited s0 at 001287dc and the later draws; the sprite API ignores it.
    MaestroRenderNode* inheritedContext;
    f32 baseY;
    f32 onesX;
    {
        u32 value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_STRENGTH);
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_STRENGTH];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (131.0f + position.y) - 25.0f, (u8)fade, depth);
        }
        {
            f32 y = position.y;
            f32 rowTop = 131.0f;
            baseY = rowTop + y;
        }
        onesX = 85.0f + position.x;
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, baseY - 25.0f, (u8)fade, depth);
    }
    {
        u32 value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_MAGIC);
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_MAGIC];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (19.0f + baseY) - 25.0f, (u8)fade, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, (19.0f + baseY) - 25.0f, (u8)fade, depth);
    }
    {
        u32 value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_ENDURANCE);
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_ENDURANCE];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (38.0f + baseY) - 25.0f, (u8)fade, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, (38.0f + baseY) - 25.0f, (u8)fade, depth);
    }
    {
        u32 value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_AGILITY);
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_AGILITY];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (57.0f + baseY) - 25.0f, (u8)fade, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, (57.0f + baseY) - 25.0f, (u8)fade, depth);
    }
    {
        u32 value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_LUCK);
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_LUCK];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (76.0f + baseY) - 25.0f, (u8)fade, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, (76.0f + baseY) - 25.0f, (u8)fade, depth);
    }
}
#pragma pop

/* Draws the five TOTAL stat values of a persona plus the preview bonuses (the total datPersonaGetTotalStat reports for the persona: equipment is
 * not included, unlike h_campStatusDrawStatValues); the stat bars and the skill grid are separate calls.
 * measured: h_campStatusDrawTotalStatValues nd 2 -> 0 (1,308 bytes); keep the first row Y load before the panel offset. */
#pragma push
#pragma opt_propagation off
#pragma opt_common_subs off
// FUN_00128C40
void h_campStatusDrawTotalStatValues(CampVec2 position, f32 depth,
                                const CampStatPreview* preview, DatPersonaWork* persona, s32 fade)
{
    // Retail uses inherited s0 at 00128cfc and the later draws; the sprite API ignores it.
    MaestroRenderNode* inheritedContext;
    f32 baseY;
    f32 onesX;
    {
        u8 stat = datPersonaGetTotalStat(persona, PERSONA_STAT_STRENGTH);
        u32 value = stat;
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_STRENGTH];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (131.0f + position.y) - 25.0f, (u8)fade, depth);
        }
        {
            f32 y = position.y;
            f32 rowTop = 131.0f;
            baseY = rowTop + y;
        }
        onesX = 85.0f + position.x;
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, baseY - 25.0f, (u8)fade, depth);
    }
    {
        u8 stat = datPersonaGetTotalStat(persona, PERSONA_STAT_MAGIC);
        u32 value = stat;
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_MAGIC];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (19.0f + baseY) - 25.0f, (u8)fade, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, (19.0f + baseY) - 25.0f, (u8)fade, depth);
    }
    {
        u8 stat = datPersonaGetTotalStat(persona, PERSONA_STAT_ENDURANCE);
        u32 value = stat;
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_ENDURANCE];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (38.0f + baseY) - 25.0f, (u8)fade, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, (38.0f + baseY) - 25.0f, (u8)fade, depth);
    }
    {
        u8 stat = datPersonaGetTotalStat(persona, PERSONA_STAT_AGILITY);
        u32 value = stat;
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_AGILITY];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (57.0f + baseY) - 25.0f, (u8)fade, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, (57.0f + baseY) - 25.0f, (u8)fade, depth);
    }
    {
        u8 stat = datPersonaGetTotalStat(persona, PERSONA_STAT_LUCK);
        u32 value = stat;
        MaestroBlobNode* font;
        if (preview != NULL) {
            value += preview->bonuses[PERSONA_STAT_LUCK];
        }
        if (value >= 10) {
            font = H_Maestro_GetCampFontSpritePack(2);
            campD8DrawSprite(inheritedContext, font, value / 10 + 11,
                         69.0f + position.x, (76.0f + baseY) - 25.0f, (u8)fade, depth);
        }
        font = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(inheritedContext, font, value % 10 + 11,
                     onesX, (76.0f + baseY) - 25.0f, (u8)fade, depth);
    }
}

#pragma pop

/* Draws the bar of one stat row: a base sprite and, when `extra` is nonzero, a bonus sprite offset past it, both scaled by value / 99 of the 227 pixel
 * track (the digits are drawn separately by h_campStatusDrawTotalStatValues).
 * measured: h_campStatusDrawStatBar nd 0 with opt_propagation off and opt_pulloutconstants off;
 * nd 71 without propagation off, nd 409 without pulloutconstants off. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
// FUN_00129160
void h_campStatusDrawStatBar(CampVec2 position, f32 scale, s32 row,
                               s32 value, s32 extra, s32 alpha)
{
    s32 extraLength;
    s32 length;
    MaestroRenderNode* sprite;

    /* retail: `daddu $a0,$s2,$zero` at 0x001291f4 (and 0x00129230) feeds campD8DrawSprite its ignored argument from $s2 before $s2 is first
     * written (`daddu $s2,$v0,$zero` at 0x0012927c after campD8MakeSprite), so the parent is the unassigned sprite register */
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x14, position.x + 104.0f,
                 position.y + 129.0f + (f32)(row * 19) - 25.0f, alpha, scale);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x15, position.x + 333.0f,
                 position.y + 129.0f + (f32)(row * 19) - 25.0f, alpha, scale);
    length = (value * 0xe3) / 99;
    sprite = campD8MakeSprite(0, gCampResources[CAMP_RES_STATUS02], 0x18);
    sprite->depth = scale;
    sprite->x = position.x + 108.0f;
    sprite->y = position.y + 130.0f + (f32)(row * 19) - 25.0f;
    sprite->alphaCutoff = (u8)alpha;
    sprite->extraWidth = (s16)length;
    campD8DrawSpriteNode(sprite, 1);
    campD8FreeSpriteNode(sprite);
    if (extra != 0) {
        extraLength = (extra * 0xe3) / 99;
        sprite = campD8MakeSprite(0, gCampResources[CAMP_RES_STATUS02], 0x10);
        sprite->depth = scale;
        sprite->x = position.x + 108.0f + (f32)length + 2.0f;
        sprite->y = position.y + 130.0f + (f32)(row * 19) - 25.0f;
        sprite->alphaCutoff = (u8)alpha;
        sprite->extraWidth = (s16)extraLength;
        campD8DrawSpriteNode(sprite, 1);
        campD8FreeSpriteNode(sprite);
    }
}
#pragma pop

/* measured: h_campStatusDrawPersonaSkills nd 1007 -> 0 (1,912 bytes) with opt_loop_invariants on (the constant-plus-origin
 * coordinates are hoisted out of the slot loops in retail's order) and opt_lifetimes on (retail's row and column
 * registers). Persona skill panel (the persona's own skills, not gear): eight skill slots in two columns of four (a mark highlights a newly
 * inherited skill), the level badge of the next skill to learn, then the first upcoming skill and its separators. Retail recomputes row * 24
 * in the marked branch instead of reusing the first product. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_001293B0
void h_campStatusDrawPersonaSkills(CampVec2 position, f32 scale, const CampStatPreview* preview,
                               DatPersonaWork* persona, s32 alpha)
{
    char text[0x2c];
    u16 upcomingSkills[8];
    s32 count;
    s32 nextLearnLevel;
    s32 col;
    s32 row;
    s32 i;
    s32 slot;
    u32 inverseAlpha;
    const u16* skills;
    const u16* marks;
    /* The sprite emitters ignore their first argument; retail forwards an inherited saved register. */
    MaestroRenderNode* parent;

    count = 0;
    marks = NULL;
    inverseAlpha = 0xff - alpha;
    skills = persona->skills;
    if (preview != NULL) {
        marks = preview->inheritedSkills;
    }
    col = 0;
    for (; col < 2; col++) {
        row = 0;
        for (; row < 4; row++) {
            campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN05], 0x12, 34.0f + position.x + (f32)(col * 190),
                          316.0f + position.y + (f32)(row * 24), alpha, scale);
            slot = row + col * 4;
            if (skills[slot] != 0) {
                if (marks == NULL || marks[slot] == 0) {
                    sprintf(text, "%s", gSkillNameTable[skills[slot]]);
                    frFontDrawTextWidthScaled((s32)(44.0f + position.x + (f32)(col * 190)),
                                         (s32)(4.0f + (319.0f + position.y + (f32)(row * 24))), scale,
                                         inverseAlpha | 0x95b9ff00, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
                } else {
                    campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN05], 0x19, 39.0f + position.x + (f32)(col * 190),
                                  332.0f + position.y + (f32)(row * 24), alpha, scale);
                    sprintf(text, "%s", gSkillNameTable[skills[slot]]);
                    frFontDrawTextWidthScaled((s32)(44.0f + position.x + (f32)(col * 190)),
                                         (s32)(4.0f + (319.0f + position.y + (f32)(row * 24))), scale,
                                         inverseAlpha | 0x77ffcf00, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
                }
            }
        }
    }
    if (brDataHasUpcomingSkill(persona) != 0) {
        campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN05], 0x15, 411.0f + position.x, 326.0f + position.y, alpha, scale);
        campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN05], 0x17, 557.0f + position.x, 326.0f + position.y, alpha, scale);
        nextLearnLevel = brDataGetNextSkillLevel(persona);
        if (nextLearnLevel >= 10) {
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(2), nextLearnLevel / 10 + 0xb, 526.0f + position.x,
                          328.0f + position.y, alpha, scale);
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(2), nextLearnLevel % 10 + 0xb, 541.0f + position.x,
                          328.0f + position.y, alpha, scale);
        } else {
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(2), nextLearnLevel % 10 + 0xb, 534.0f + position.x,
                          328.0f + position.y, alpha, scale);
        }
    }
    brDataGetUpcomingSkills(persona, upcomingSkills, &count);
    i = 0;
    for (; i < count; i++) {
        if (upcomingSkills[i] != 0 && i == 0) {
            campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN05], 0x13, 414.0f + position.x, 340.0f + position.y, alpha, scale);
            sprintf(text, "%s", gSkillNameTable[upcomingSkills[i]]);
            frFontDrawTextWidthScaled((s32)(424.0f + position.x), (s32)(4.0f + (343.0f + position.y)), scale,
                                 inverseAlpha | 0x95b9ff00, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
        }
    }
    if (count >= 7) {
        count = 7;
    }
    i = 0;
    for (; i < count - 1; i++) {
        campD8DrawSprite(parent, gCampResources[CAMP_RES_MAIN05], 0x14, 414.0f + position.x + (f32)(i / 2 * 62),
                      366.0f + position.y + (f32)(i % 2 * 24), alpha, scale);
    }
}
#pragma pop
/* measured: h_campStatusDrawTransition nd 1565 -> 0 (2,600 bytes) with opt_propagation off (coordinate snapshots),
 * opt_pulloutconstants off (immediates at their uses) and opt_loop_invariants on (position.y held across the icon and
 * rank loops); the persona is the parameter itself, as in the sibling 0012b300. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
#pragma opt_loop_invariants on
// FUN_00129B30
void h_campStatusDrawTransition(CampVec2 position, f32 scale, DatPersonaWork* persona, s32 frame)
{
    CampVec2 draw;
    CampVec2 header;
    CampVec2 ranks;
    CampVec2 footer;
    s32 fade;
    u32 value;
    s32 alpha;
    u32 i;
    u32 row;
    s32 rowOffset;
    s32 length;
    s32 inverseAlpha;
    f32 textX;
    f32 textY;
    s32 current;
    char text[0x100];
    MaestroRenderNode* headerParent;
    MaestroRenderNode* sprite;
    MaestroRenderNode* footerParent;

    // Retail slides the panel in over five frames, fades it out from frame 15, and staggers the nine stat icons.
    if (frame >= 0) {
        if (frame < 5) {
            draw.x = position.x + (300.0f - ((300.0f * (f32)frame) / 5.0f));
            alpha = 0xff - (frame * 0xff) / 5;
        } else {
            draw.x = position.x;
            alpha = 0;
        }
        draw.y = position.y;
    }
    if (frame >= 15) {
        fade = frame - 15;
        if (fade < 5) {
            alpha = 0xff - (fade * 0xff) / 5;
        } else {
            alpha = 0;
        }
    }
    for (i = 0; i < 9; i++) {
        if ((u32)frame >= i) {
            fade = frame - i;
            if (fade < 10) {
                draw.x = position.x + (500.0f - (f32)(fade * 500 / 10));
                alpha = 0xff - (fade * 0xff) / 10;
            } else {
                alpha = 0;
            }
            draw.y = position.y;
            h_campStatusRenderAffinityIcon(draw, scale, i, alpha);
        }
    }
    if (frame >= 3) {
        fade = frame - 3;
        if (fade < 5) {
            alpha = 0xff - (fade * 0xff) / 5;
            draw.x = position.x + (100.0f - (f32)(fade * 100 / 5));
        } else {
            alpha = 0;
            draw.x = position.x;
        }
        draw.y = position.y;
        campD8DrawSprite(headerParent, gCampResources[CAMP_RES_HELP01], 0, 34.0f, 415, alpha, 100.0f);
        campD8DrawSprite(headerParent, gCampResources[CAMP_RES_HELP01], 10, 50.0f, 415, alpha, 100.0f);
        campD8DrawSprite(headerParent, gCampResources[CAMP_RES_HELP01], 11, 212.0f, 415, alpha, 100.0f);
        campD8DrawSprite(headerParent, gCampResources[CAMP_RES_HELP06], 1, 561, 415, alpha, 100.0f);
        campD8DrawSprite(headerParent, gCampResources[CAMP_RES_HELP06], 5, 361, 415, alpha, 100.0f);
    }
    if (frame >= 3) {
        fade = frame - 3;
        if (fade < 5) {
            alpha = 0xff - (fade * 0xff) / 5;
        } else {
            alpha = 0;
        }
        h_campStatusDrawAffinityMarks(position, scale, persona, alpha);
    }
    if (frame >= 3) {
        fade = frame - 3;
        if (fade < 5) {
            alpha = 0xff - (fade * 0xff) / 5;
            draw.x = position.x + (f32)(0x12c - (fade * 0x12c) / 5);
        } else {
            alpha = 0;
            draw.x = position.x;
        }
        draw.y = position.y;
        header = draw;
        campD8DrawSprite(headerParent, gCampResources[CAMP_RES_STATUS02], 0x12, header.x + 30.0f,
                      (125.0f + header.y) - 25.0f, alpha, scale);
        campD8DrawSprite(headerParent, gCampResources[CAMP_RES_STATUS02], 0x13, header.x + 30.0f,
                      (184.0f + header.y) - 25.0f, alpha, scale);
    }
    if (frame >= 5) {
        fade = frame - 5;
        if (fade < 3) {
            alpha = 0xff - (fade * 0xff) / 3;
        } else {
            alpha = 0;
        }
        h_campStatusDrawStatValues(position, scale, NULL, persona, alpha);
    }
    for (row = 0; row < PERSONA_STAT_MAX; row++) {
        if (frame >= 3) {
            fade = frame - 3;
            switch (row) {
            case PERSONA_STAT_STRENGTH:
                value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_STRENGTH) & 0xff;
                break;
            case PERSONA_STAT_MAGIC:
                value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_MAGIC) & 0xff;
                break;
            case PERSONA_STAT_ENDURANCE:
                value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_ENDURANCE) & 0xff;
                break;
            case PERSONA_STAT_AGILITY:
                value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_AGILITY) & 0xff;
                break;
            case PERSONA_STAT_LUCK:
                value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_LUCK) & 0xff;
                break;
            }
            if (fade < 5) {
                alpha = 0xff - (fade * 0xff) / 5;
                draw.x = position.x + (f32)(0x12c - (fade * 0x12c) / 5);
                value = (value * fade) / 5;
            } else {
                alpha = 0;
                draw.x = position.x;
            }
            draw.y = position.y;
            ranks = draw;
            rowOffset = row * 19;
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x14, 104.0f + ranks.x,
                          (129.0f + ranks.y + (f32)rowOffset) - 25.0f, alpha, scale);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x15, 333.0f + ranks.x,
                          (129.0f + ranks.y + (f32)rowOffset) - 25.0f, alpha, scale);
            length = (s32)(value * 227) / 99;
            sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_STATUS02], 0x18);
            sprite->depth = scale;
            sprite->x = 108.0f + ranks.x;
            sprite->y = (130.0f + ranks.y + (f32)rowOffset) - 25.0f;
            sprite->alphaCutoff = alpha;
            sprite->extraWidth = length;
            campD8DrawSpriteNode(sprite, 1);
            campD8FreeSpriteNode(sprite);
        }
    }
    h_campStatusDrawPersonaSkills(position, scale, NULL, persona, alpha);
    footer = position;
    inverseAlpha = 0xff - alpha;
    footer.x += 12.0f;
    footer.y += 96.0f;
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x11, footer.x + 21.0f,
                  footer.y + 182.0f, alpha, scale);
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x22, footer.x + 275.0f,
                  footer.y + 182.0f, alpha, scale);
    textX = footer.x + 21.0f + 254.0f;
    textY = footer.y + 182.0f + 2.0f;
    if (persona->level == 99) {
        sprintf(text, "0");
    } else {
        fade = datPersonaGetExpForNextLevel(persona);
        current = datPersonaGetExp(persona);
        sprintf(text, "%d", fade - current);
    }
    fclDrawNumber((s32)textX, (s32)textY, scale, (u8)inverseAlpha, 4, text, 1);
}
#pragma pop

/* measured: h_campStatusDrawEntering nd 1285 -> 0 (1,788 bytes) with the settings of the matched sibling
 * h_campStatusDrawSteady (0012ac60): opt_propagation off keeps the coordinate snapshots, opt_pulloutconstants off
 * the immediates at their uses, opt_lifetimes on the shared row and sprite registers. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
#pragma opt_lifetimes on
// FUN_0012A560
void h_campStatusDrawEntering(CampVec2 position, f32 scale, DatPersonaWork* persona, s32 frame)
{
    u32 row;
    s32 value;
    s32 current;
    s32 inverseAlpha;
    s32 alpha;
    char text[0x100];
    // The footer draw ignores a0; retail forwards inherited s6 at 0012b1ac.
    MaestroRenderNode* footerParent;
    CampVec2 header;
    CampVec2 ranks;
    CampVec2 footer;
    f32 textX;
    f32 textY;
    f32 barHeadingY;
    f32 leftEdge;
    f32 rightEdge;
    f32 barX;
    f32 barY;
    // The headers use inherited s1 (0012ad0c). The row draws then forward
    // the last bar sprite held in s1 from 0012b0c8. Neither draw reads a0.
    MaestroRenderNode* sprite;

    // The entry pass slides in from the left over the first five frames and draws nothing afterwards.
    if (frame < 5) {
        position.x += (f32)(frame * 300 / 5);
        alpha = frame * 255 / 5;
    } else {
        return;
    }
    for (row = 0; row < 9; row++) {
        h_campStatusRenderAffinityIcon(position, scale, row, alpha);
    }
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP01], 0, 34.0f, 415, alpha, 100.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP01], 10, 50.0f, 415, alpha, 100.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP01], 11, 212.0f, 415, alpha, 100.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP06], 1, 561, 415, alpha, 100.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP06], 5, 361, 415, alpha, 100.0f);
    h_campStatusDrawAffinityMarks(position, scale, persona, alpha);
    header = position;
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x12, header.x + 30.0f,
                 (125.0f + header.y) - 25.0f, alpha, scale);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x13, header.x + 30.0f,
                 (184.0f + header.y) - 25.0f, alpha, scale);
    h_campStatusDrawStatValues(position, scale, NULL, persona, alpha);
    row = 0;
    ranks = position;
    barHeadingY = 129.0f + ranks.y;
    leftEdge = 104.0f + ranks.x;
    rightEdge = 333.0f + ranks.x;
    barX = 108.0f + ranks.x;
    barY = 130.0f + ranks.y;
    for (; row < PERSONA_STAT_MAX; row++) {
        s32 rowOffset;
        s32 length;
        f32 edgeY;
        switch (row) {
        case PERSONA_STAT_STRENGTH:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_STRENGTH);
            break;
        case PERSONA_STAT_MAGIC:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_MAGIC);
            break;
        case PERSONA_STAT_ENDURANCE:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_ENDURANCE);
            break;
        case PERSONA_STAT_AGILITY:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_AGILITY);
            break;
        case PERSONA_STAT_LUCK:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_LUCK);
            break;
        }
        rowOffset = (s32)row * 19;
        edgeY = (barHeadingY + (f32)rowOffset) - 25.0f;
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x14, leftEdge, edgeY, alpha, scale);
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x15, rightEdge, edgeY, alpha, scale);
        length = value * 227 / 99;
        sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_STATUS02], 0x18);
        sprite->depth = scale;
        sprite->x = barX;
        sprite->y = (barY + (f32)rowOffset) - 25.0f;
        sprite->alphaCutoff = alpha;
        sprite->extraWidth = length;
        campD8DrawSpriteNode(sprite, 1);
        campD8FreeSpriteNode(sprite);
    }
    h_campStatusDrawPersonaSkills(position, scale, NULL, persona, alpha);
    footer = position;
    inverseAlpha = 0xff - alpha;
    footer.x += 12.0f;
    footer.y += 96.0f;
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x11, footer.x + 21.0f,
                 footer.y + 182.0f, alpha, scale);
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x22, footer.x + 275.0f,
                 footer.y + 182.0f, alpha, scale);
    textX = footer.x + 21.0f + 254.0f;
    textY = footer.y + 182.0f + 2.0f;
    if (persona->level == 99) {
        sprintf(text, "0");
    } else {
        value = datPersonaGetExpForNextLevel(persona);
        current = datPersonaGetExp(persona);
        sprintf(text, "%d", value - current);
    }
    fclDrawNumber((s32)textX, (s32)textY, scale, (u8)inverseAlpha, 4, text, 1);
}
#pragma pop
/* measured: h_campStatusDrawSteady nd 1254 -> 0 (1,692 bytes) with the settings of the matched sibling
 * h_campStatusDrawStatBarsPanel below: opt_propagation off keeps the coordinate snapshots, opt_pulloutconstants off keeps
 * the immediate loads at their uses, opt_lifetimes on keeps the shared row and sprite registers. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
#pragma opt_lifetimes on
// FUN_0012AC60
void h_campStatusDrawSteady(CampVec2 position, f32 scale, DatPersonaWork* persona, s32 alpha)
{
    u32 row;
    s32 value;
    s32 current;
    s32 inverseAlpha;
    char text[0x100];
    // The footer draw ignores a0; retail forwards inherited s6 at 0012b1ac.
    MaestroRenderNode* footerParent;
    CampVec2 header;
    CampVec2 ranks;
    CampVec2 footer;
    f32 textX;
    f32 textY;
    f32 barHeadingY;
    f32 leftEdge;
    f32 rightEdge;
    f32 barX;
    f32 barY;
    // The headers use inherited s1 (0012ad0c). The row draws then forward
    // the last bar sprite held in s1 from 0012b0c8. Neither draw reads a0.
    MaestroRenderNode* sprite;

    for (row = 0; row < 9; row++) {
        h_campStatusRenderAffinityIcon(position, scale, row, alpha);
    }
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP01], 0, 34.0f, 415, alpha, 100.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP01], 10, 50.0f, 415, alpha, 100.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP01], 11, 212.0f, 415, alpha, 100.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP06], 1, 561, 415, alpha, 100.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP06], 5, 361, 415, alpha, 100.0f);
    h_campStatusDrawAffinityMarks(position, scale, persona, alpha);
    header = position;
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x12, header.x + 30.0f,
                 (125.0f + header.y) - 25.0f, alpha, scale);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x13, header.x + 30.0f,
                 (184.0f + header.y) - 25.0f, alpha, scale);
    h_campStatusDrawStatValues(position, scale, NULL, persona, alpha);
    row = 0;
    ranks = position;
    barHeadingY = 129.0f + ranks.y;
    leftEdge = 104.0f + ranks.x;
    rightEdge = 333.0f + ranks.x;
    barX = 108.0f + ranks.x;
    barY = 130.0f + ranks.y;
    for (; row < PERSONA_STAT_MAX; row++) {
        s32 rowOffset;
        s32 length;
        f32 edgeY;
        switch (row) {
        case PERSONA_STAT_STRENGTH:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_STRENGTH);
            break;
        case PERSONA_STAT_MAGIC:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_MAGIC);
            break;
        case PERSONA_STAT_ENDURANCE:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_ENDURANCE);
            break;
        case PERSONA_STAT_AGILITY:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_AGILITY);
            break;
        case PERSONA_STAT_LUCK:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_LUCK);
            break;
        }
        rowOffset = (s32)row * 19;
        edgeY = (barHeadingY + (f32)rowOffset) - 25.0f;
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x14, leftEdge, edgeY, alpha, scale);
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x15, rightEdge, edgeY, alpha, scale);
        length = value * 227 / 99;
        sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_STATUS02], 0x18);
        sprite->depth = scale;
        sprite->x = barX;
        sprite->y = (barY + (f32)rowOffset) - 25.0f;
        sprite->alphaCutoff = alpha;
        sprite->extraWidth = length;
        campD8DrawSpriteNode(sprite, 1);
        campD8FreeSpriteNode(sprite);
    }
    h_campStatusDrawPersonaSkills(position, scale, NULL, persona, alpha);
    footer = position;
    inverseAlpha = 0xff - alpha;
    footer.x += 12.0f;
    footer.y += 96.0f;
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x11, footer.x + 21.0f,
                 footer.y + 182.0f, alpha, scale);
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x22, footer.x + 275.0f,
                 footer.y + 182.0f, alpha, scale);
    textX = footer.x + 21.0f + 254.0f;
    textY = footer.y + 182.0f + 2.0f;
    if (persona->level == 99) {
        sprintf(text, "0");
    } else {
        value = datPersonaGetExpForNextLevel(persona);
        current = datPersonaGetExp(persona);
        sprintf(text, "%d", value - current);
    }
    fclDrawNumber((s32)textX, (s32)textY, scale, (u8)inverseAlpha, 4, text, 1);
}
#pragma pop

/* Scoped propagation and constant hoisting preserve the retail coordinate staging;
 * lifetimes preserve the shared row and sprite registers (nd 32 -> 0). */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
#pragma opt_lifetimes on
// FUN_0012B300
void h_campStatusDrawStatBarsPanel(CampVec2 position, f32 scale, DatPersonaWork* persona, s32 alpha)
{
    u32 row;
    s32 value;
    s32 current;
    s32 inverseAlpha;
    char text[0x100];
    // The footer draw ignores a0; retail forwards inherited $s6 (0012b710).
    MaestroRenderNode* footerParent;
    CampVec2 header;
    CampVec2 ranks;
    CampVec2 footer;
    f32 textX;
    f32 textY;
    f32 barHeadingY;
    f32 leftEdge;
    f32 rightEdge;
    f32 barX;
    f32 barY;
    // The header passes inherited $s1 at 0012b3e0. Each later row
    // forwards the last bar node kept in $s1 since 0012b62c; the
    // draw ignores this argument.
    MaestroRenderNode* sprite;

    for (row = 0; row < 9; row++) {
        h_campStatusRenderAffinityIcon(position, scale, row, alpha);
    }
    h_campStatusDrawAffinityMarks(position, scale, persona, alpha);
    header = position;
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x12, header.x + 30.0f,
                 (125.0f + header.y) - 25.0f, alpha, scale);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x13, header.x + 30.0f,
                 (184.0f + header.y) - 25.0f, alpha, scale);
    h_campStatusDrawStatValues(position, scale, NULL, persona, alpha);
    row = 0;
    ranks = position;
    barHeadingY = 129.0f + ranks.y;
    leftEdge = 104.0f + ranks.x;
    rightEdge = 333.0f + ranks.x;
    barX = 108.0f + ranks.x;
    barY = 130.0f + ranks.y;
    for (; row < PERSONA_STAT_MAX; row++) {
        s32 rowOffset;
        s32 length;
        f32 edgeY;
        switch (row) {
        case PERSONA_STAT_STRENGTH:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_STRENGTH);
            break;
        case PERSONA_STAT_MAGIC:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_MAGIC);
            break;
        case PERSONA_STAT_ENDURANCE:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_ENDURANCE);
            break;
        case PERSONA_STAT_AGILITY:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_AGILITY);
            break;
        case PERSONA_STAT_LUCK:
            value = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_LUCK);
            break;
        }
        rowOffset = (s32)row * 19;
        edgeY = (barHeadingY + (f32)rowOffset) - 25.0f;
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x14, leftEdge, edgeY, alpha, scale);
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_STATUS02], 0x15, rightEdge, edgeY, alpha, scale);
        length = value * 227 / 99;
        sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_STATUS02], 0x18);
        sprite->depth = scale;
        sprite->x = barX;
        sprite->y = (barY + (f32)rowOffset) - 25.0f;
        sprite->alphaCutoff = alpha;
        sprite->extraWidth = length;
        campD8DrawSpriteNode(sprite, 1);
        campD8FreeSpriteNode(sprite);
    }
    h_campStatusDrawPersonaSkills(position, scale, NULL, persona, alpha);
    footer = position;
    inverseAlpha = 0xff - alpha;
    footer.x += 12.0f;
    footer.y += 96.0f;
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x11, footer.x + 21.0f,
                 footer.y + 182.0f, alpha, scale);
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x22, footer.x + 275.0f,
                 footer.y + 182.0f, alpha, scale);
    textX = footer.x + 21.0f + 254.0f;
    textY = footer.y + 182.0f + 2.0f;
    if (persona->level == 99) {
        sprintf(text, "0");
    } else {
        value = datPersonaGetExpForNextLevel(persona);
        current = datPersonaGetExp(persona);
        sprintf(text, "%d", value - current);
    }
    fclDrawNumber((s32)textX, (s32)textY, scale, (u8)inverseAlpha, 4, text, 1);
}
#pragma pop

// FUN_0012B860
void h_campStatusDrawPersonaStatPanel(CampVec2 position, f32 depth, const CampStatPreview* preview,
                  DatPersonaWork* persona, s32 alpha)
{
    u32 row;
    s32 baseStat;
    s32 bonus;
    s32 inverseAlpha;
    char text[0x100];
    MaestroRenderNode* headerParent;
    MaestroRenderNode* footerParent;
    CampVec2 header;
    CampVec2 footer;
    f32 textX;
    f32 textY;

    for (row = 0; row < 9; row++) {
        h_campStatusRenderAffinityIcon(position, depth, row, alpha);
    }
    h_campStatusDrawAffinityMarks(position, depth, persona, alpha);
    // The sprite API ignores its first argument. Retail uses inherited $s0 at 0012b930.
    header = position;
    campD8DrawSprite(headerParent, gCampResources[CAMP_RES_STATUS02], 0x12, header.x + 30.0f,
                 (125.0f + header.y) - 25.0f, alpha, depth);
    campD8DrawSprite(headerParent, gCampResources[CAMP_RES_STATUS02], 0x13, header.x + 30.0f,
                 (184.0f + header.y) - 25.0f, alpha, depth);
    h_campStatusDrawStatValues(position, depth, preview, persona, alpha);
    for (row = 0; row < PERSONA_STAT_MAX; row++) {
        switch (row) {
        case PERSONA_STAT_STRENGTH:
            baseStat = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_STRENGTH);
            break;
        case PERSONA_STAT_MAGIC:
            baseStat = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_MAGIC);
            break;
        case PERSONA_STAT_ENDURANCE:
            baseStat = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_ENDURANCE);
            break;
        case PERSONA_STAT_AGILITY:
            baseStat = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_AGILITY);
            break;
        case PERSONA_STAT_LUCK:
            baseStat = datPersonaGetStatWithEquipment(persona, PERSONA_STAT_LUCK);
            break;
        }
        bonus = 0;
        if (preview != NULL) {
            switch (row) {
            case PERSONA_STAT_STRENGTH:
                bonus = preview->bonuses[PERSONA_STAT_STRENGTH];
                break;
            case PERSONA_STAT_MAGIC:
                bonus = preview->bonuses[PERSONA_STAT_MAGIC];
                break;
            case PERSONA_STAT_ENDURANCE:
                bonus = preview->bonuses[PERSONA_STAT_ENDURANCE];
                break;
            case PERSONA_STAT_AGILITY:
                bonus = preview->bonuses[PERSONA_STAT_AGILITY];
                break;
            case PERSONA_STAT_LUCK:
                bonus = preview->bonuses[PERSONA_STAT_LUCK];
                break;
            }
        }
        h_campStatusDrawStatBar(position, depth, row, baseStat, bonus, alpha);
    }
    h_campStatusDrawPersonaSkills(position, depth, preview, persona, alpha);
    // The footer likewise uses inherited $s5 at 0012bb9c.
    footer = position;
    inverseAlpha = 0xff - alpha;
    footer.x += 12.0f;
    footer.y += 96.0f;
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x11, footer.x + 21.0f,
                 footer.y + 182.0f, alpha, depth);
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x22, footer.x + 275.0f,
                 footer.y + 182.0f, alpha, depth);
    textX = footer.x + 21.0f + 254.0f;
    textY = footer.y + 182.0f + 2.0f;
    if (persona->level == 99) {
        sprintf(text, "0");
    } else {
        s32 threshold = datPersonaGetExpForNextLevel(persona);
        s32 currentExp = datPersonaGetExp(persona);
        sprintf(text, "%d", threshold - currentExp);
    }
    fclDrawNumber((s32)textX, (s32)textY, depth, (u8)inverseAlpha, 4, text, 1);
}

/* measured: h_campStatusDrawPersonaStatPanelNoValues nd 423 -> 0 with opt_pulloutconstants off (each 25.0f stays at its use); the
 * earlier loop_invariants / dead_assignments pragmas are not needed with this body. */
#pragma push
#pragma opt_pulloutconstants off
/* Draw the persona card's stat panel without the stat numbers: labels, icons and the EXP / next-level footer. */
// FUN_0012BCE0
void h_campStatusDrawPersonaStatPanelNoValues(CampVec2 position, f32 depth, void* unused,
                  DatPersonaWork* persona, s32 alpha)
{
    u32 i;
    s32 value;
    s32 current;
    s32 inverseAlpha;
    char text[0x100];
    MaestroRenderNode* headerParent;
    MaestroRenderNode* footerParent;
    CampVec2 header;
    CampVec2 footer;
    f32 textX;
    f32 textY;

    (void)unused;
    for (i = 0; i < 9; i++) {
        h_campStatusRenderAffinityIcon(position, depth, i, alpha);
    }
    h_campStatusDrawAffinityMarks(position, depth, persona, alpha);
    header = position;
    campD8DrawSprite(headerParent, gCampResources[CAMP_RES_STATUS02], 0x12, header.x + 30.0f,
                 (125.0f + header.y) - 25.0f, alpha, depth);
    campD8DrawSprite(headerParent, gCampResources[CAMP_RES_STATUS02], 0x13, header.x + 30.0f,
                 (184.0f + header.y) - 25.0f, alpha, depth);
    footer = position;
    inverseAlpha = 0xff - alpha;
    footer.x += 12.0f;
    footer.y += 96.0f;
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x11, footer.x + 21.0f,
                 footer.y + 182.0f, alpha, depth);
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x22, footer.x + 275.0f,
                 footer.y + 182.0f, alpha, depth);
    textX = footer.x + 21.0f + 254.0f;
    textY = footer.y + 182.0f + 2.0f;
    if (persona->level == 99) {
        sprintf(text, "0");
    } else {
        value = datPersonaGetExpForNextLevel(persona);
        current = datPersonaGetExp(persona);
        sprintf(text, "%d", value - current);
    }
    fclDrawNumber((s32)textX, (s32)textY, depth, (u8)inverseAlpha, 4, text, 1);
}
#pragma pop

/* Persona panel of the total-stat variant: nine affinity icons and marks, the five TOTAL stat values (equipment excluded, see
 * h_campStatusDrawTotalStatValues), the stat bars and the persona skill grid; embedded by h_campStatusDrawPersonaCardTotalStats. */
// FUN_0012BFB0
void h_campStatusDrawPersonaTotalStatPanel(CampVec2 position, f32 scale, const CampStatPreview* preview,
                  DatPersonaWork* persona, s32 alpha)
{
    u32 row;
    s32 baseStat;
    s32 bonus;
    s32 inverseAlpha;
    char text[0x100];
    MaestroRenderNode* headerParent;
    MaestroRenderNode* footerParent;
    CampVec2 header;
    CampVec2 footer;
    f32 textX;
    f32 textY;

    for (row = 0; row < 9; row++) {
        h_campStatusRenderAffinityIcon(position, scale, row, alpha);
    }
    h_campStatusDrawAffinityMarks(position, scale, persona, alpha);
    // The sprite API ignores its first argument. Retail uses inherited $s0 at 0012c080.
    header = position;
    campD8DrawSprite(headerParent, gCampResources[CAMP_RES_STATUS02], 0x12, header.x + 30.0f,
                 (125.0f + header.y) - 25.0f, alpha, scale);
    campD8DrawSprite(headerParent, gCampResources[CAMP_RES_STATUS02], 0x13, header.x + 30.0f,
                 (184.0f + header.y) - 25.0f, alpha, scale);
    h_campStatusDrawTotalStatValues(position, scale, preview, persona, alpha);
    for (row = 0; row < PERSONA_STAT_MAX; row++) {
        switch (row) {
        case PERSONA_STAT_STRENGTH:
            baseStat = (u8)datPersonaGetTotalStat(persona, PERSONA_STAT_STRENGTH);
            break;
        case PERSONA_STAT_MAGIC:
            baseStat = (u8)datPersonaGetTotalStat(persona, PERSONA_STAT_MAGIC);
            break;
        case PERSONA_STAT_ENDURANCE:
            baseStat = (u8)datPersonaGetTotalStat(persona, PERSONA_STAT_ENDURANCE);
            break;
        case PERSONA_STAT_AGILITY:
            baseStat = (u8)datPersonaGetTotalStat(persona, PERSONA_STAT_AGILITY);
            break;
        case PERSONA_STAT_LUCK:
            baseStat = (u8)datPersonaGetTotalStat(persona, PERSONA_STAT_LUCK);
            break;
        }
        bonus = 0;
        if (preview != NULL) {
            switch (row) {
            case PERSONA_STAT_STRENGTH:
                bonus = preview->bonuses[PERSONA_STAT_STRENGTH];
                break;
            case PERSONA_STAT_MAGIC:
                bonus = preview->bonuses[PERSONA_STAT_MAGIC];
                break;
            case PERSONA_STAT_ENDURANCE:
                bonus = preview->bonuses[PERSONA_STAT_ENDURANCE];
                break;
            case PERSONA_STAT_AGILITY:
                bonus = preview->bonuses[PERSONA_STAT_AGILITY];
                break;
            case PERSONA_STAT_LUCK:
                bonus = preview->bonuses[PERSONA_STAT_LUCK];
                break;
            }
        }
        h_campStatusDrawStatBar(position, scale, row, baseStat, bonus, alpha);
    }
    h_campStatusDrawPersonaSkills(position, scale, preview, persona, alpha);
    // The footer likewise uses inherited $s5 at 0012c2ec.
    footer = position;
    inverseAlpha = 0xff - alpha;
    footer.x += 12.0f;
    footer.y += 96.0f;
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x11, footer.x + 21.0f,
                 footer.y + 182.0f, alpha, scale);
    campD8DrawSprite(footerParent, gCampResources[CAMP_RES_MAIN05], 0x22, footer.x + 275.0f,
                 footer.y + 182.0f, alpha, scale);
    textX = footer.x + 21.0f + 254.0f;
    textY = footer.y + 182.0f + 2.0f;
    if (persona->level == 99) {
        sprintf(text, "0");
    } else {
        s32 threshold = datPersonaGetExpForNextLevel(persona);
        s32 currentExp = datPersonaGetExp(persona);
        sprintf(text, "%d", threshold - currentExp);
    }
    fclDrawNumber((s32)textX, (s32)textY, scale, (u8)inverseAlpha, 4, text, 1);
}

/* opt_propagation off: default nd5937/7952B -> off nd5895/7772B; retained. */
#pragma opt_propagation off
#pragma push
#pragma opt_propagation reset
#include "Camp/_h_camp_skill.h"


// workData[0xc] holds the "camp/camp_skil.pak" cdvd handle.






extern int h_campCompareEquipmentIds(const void* left, const void* right);
extern void qsort(void* base, u32 count, u32 width,
                  int (*compare)(const void*, const void*));
void h_campEquipDrawCategoryRecord(CampEquipDrawWork* work, s32 recordIndex, GsTransition* record);
void h_campEquipDrawItemRecord(CampEquipDrawWork* work, s32 recordIndex, GsTransition* record);
u32 h_campEquipUpdateCategoryRecords(CampEquipDrawWork* work);
u32 h_campEquipUpdateItemRecords(CampEquipDrawWork* work);
void h_campEquipDrawBanner(CampEquipDrawWork* work);
extern s32 h_campGetEquipmentTypeIconIndex(u32 mask);

extern s32 h_campBuildEquipCategoryList(u16* output, void* unused, u16 pcId, s32 category);

enum CampEquipDrawState {
    CAMP_EQUIP_REQUEST_ARCHIVE,
    CAMP_EQUIP_LOAD_ARCHIVE,
    CAMP_EQUIP_WAIT_FOR_ATLASES,
    CAMP_EQUIP_OPEN_CATEGORIES,
    CAMP_EQUIP_SELECT_CATEGORY,
    CAMP_EQUIP_CLOSE_CATEGORIES,
    CAMP_EQUIP_WAIT_FOR_CLOSE,
    CAMP_EQUIP_PREPARE_ITEMS,
    CAMP_EQUIP_OPEN_ITEMS,
    CAMP_EQUIP_WAIT_FOR_ITEMS,
    CAMP_EQUIP_SELECT_ITEM,
    CAMP_EQUIP_RETURN_TO_CATEGORIES,
    CAMP_EQUIP_WAIT_FOR_RETURN,
};

// FUN_0012C430
void* h_campStatusUpdateSoubi1DrawTask(KwlnTask* task)
{
    CampEquipDrawWork* work;
    u32 fileSize;
    /* Each entrance or exit reuses the live destination and its original endpoint. */
    CampPair firstCategoryFrom;
    CampPair position;
    CampPair itemsHintFrom;
    CampPair itemsFooterFrom;
    CampPair itemsEffectFrom;
    CampPair itemsComparisonFrom;
    CampPair itemsSideOrigin;
    CampPair itemsPanelFrom;
    CampPair categoryFooterBeforeItems;
    CampPair categoryEffectsBeforeItems;
    CampPair categoryPanelBeforeItems;
    CampPair fourthCategoryBeforeItems;
    CampPair thirdCategoryBeforeItems;
    CampPair secondCategoryBeforeItems;
    CampPair firstCategoryBeforeItems;
    CampPair categoryFooterBeforeClose;
    CampPair categoryEffectsBeforeClose;
    CampPair categoryPanelBeforeClose;
    CampPair fourthCategoryBeforeClose;
    CampPair thirdCategoryBeforeClose;
    CampPair secondCategoryBeforeClose;
    CampPair firstCategoryBeforeClose;
    CampPair categoryFooterFrom;
    CampPair categoryEffectsFrom;
    CampPair categoryPanelFrom;
    CampPair fourthCategoryFrom;
    CampPair thirdCategoryFrom;
    CampPair secondCategoryFrom;
    s32 ready;

    work = task->workData;
    switch (work->state) {
    case CAMP_EQUIP_REQUEST_ARCHIVE:
        if (!h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_EQUIP_CATEGORIES)) {
            return KWLNTASK_CONTINUE;
        }
        work->mainRecords = h_permixefcAllocTransitions(10);
        work->subRecords = h_permixefcAllocTransitions(10);
        work->banner = h_permixefcAllocTransitions(1);
        work->cdvd = H_Cdvd_Request("camp/camp_equip.pak", HCDVD_FILEARCHIVE);
        work->state = CAMP_EQUIP_LOAD_ARCHIVE;
        break;
    case CAMP_EQUIP_LOAD_ARCHIVE:
        if (H_Cdvd_IsFileLoaded(work->cdvd) != 0) {
            position.x = 0.0f;
            position.y = 382.0f;
            h_permixefcStartTransition(work->banner, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
            work->equipmentAtlas = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, 0, &fileSize));
            work->effectAtlas = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, 1, &fileSize));
            work->state = CAMP_EQUIP_WAIT_FOR_ATLASES;
        }
        break;
    case CAMP_EQUIP_WAIT_FOR_ATLASES:
        if (campD8IsSpritePackLoaded(&work->equipmentAtlas->state) != 0 &&
            campD8IsSpritePackLoaded(&work->effectAtlas->state) != 0) {
            work->state = CAMP_EQUIP_OPEN_CATEGORIES;
        }
        break;
    case CAMP_EQUIP_OPEN_CATEGORIES:
        position.x = 0.0f;
        position.y = 60.0f;
        firstCategoryFrom = position;
        firstCategoryFrom.x -= 600.0f;
        h_permixefcStartTransition(work->mainRecords, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, firstCategoryFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 90.0f;
        secondCategoryFrom = position;
        secondCategoryFrom.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, secondCategoryFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 120.0f;
        thirdCategoryFrom = position;
        thirdCategoryFrom.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, thirdCategoryFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 150.0f;
        fourthCategoryFrom = position;
        fourthCategoryFrom.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, fourthCategoryFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 487.0f;
        position.y = 234.0f;
        categoryPanelFrom = position;
        categoryPanelFrom.x += 300.0f;
        categoryPanelFrom.y -= 300.0f;
        h_permixefcStartTransition(&work->mainRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, categoryPanelFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 182.0f;
        position.y = 242.0f;
        categoryEffectsFrom = position;
        categoryEffectsFrom.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, categoryEffectsFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 28.0f;
        position.y = 415.0f;
        categoryFooterFrom = position;
        categoryFooterFrom.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, categoryFooterFrom, position, 0, 0, 100.0f, 0, 10);
        work->state = CAMP_EQUIP_SELECT_CATEGORY;
        break;
    case CAMP_EQUIP_SELECT_CATEGORY:
        if (work->ready != 0) {
            u16 released = gPads[HPAD_PORT_1].btn.justPressedRepeat;
            if ((released & HPAD_BTN_CROSS) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->state = CAMP_EQUIP_PREPARE_ITEMS;
            } else if ((released & HPAD_BTN_CIRCLE) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_EQUIP_CLOSE_CATEGORIES;
            } else {
                s32 up = (released & HPAD_BTN_UP) != 0;
                if (!up) {
                    up = (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0;
                }
                if (up != 0) {
                    if (work->selectedCategory != 0) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->selectedCategory--;
                    }
                } else {
                    s32 down = (released & HPAD_BTN_DOWN) != 0;
                    if (!down) {
                        down = (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0;
                    }
                    if (down != 0) {
                        if (work->selectedCategory != EQUIPMENT_TYPE_ACCESSORY) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->selectedCategory++;
                        }
                    }
                }
            }
        }
        h_campEquipDrawBanner(work);
        work->ready = h_campEquipUpdateCategoryRecords(work);
        break;
    case CAMP_EQUIP_CLOSE_CATEGORIES:
        position.x = 0.0f;
        position.y = 60.0f;
        firstCategoryBeforeClose = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(work->mainRecords, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, firstCategoryBeforeClose, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 90.0f;
        secondCategoryBeforeClose = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, secondCategoryBeforeClose, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 120.0f;
        thirdCategoryBeforeClose = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, thirdCategoryBeforeClose, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 150.0f;
        fourthCategoryBeforeClose = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, fourthCategoryBeforeClose, position, 0, 0, 100.0f, 0, 10);

        position.x = 487.0f;
        position.y = 234.0f;
        categoryPanelBeforeClose = position;
        position.x += 300.0f;
        h_permixefcStartTransition(&work->mainRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, categoryPanelBeforeClose, position, 0, 0, 100.0f, 0, 10);
        h_campEquipDrawBanner(work);
        h_campEquipUpdateCategoryRecords(work);

        position.x = 182.0f;
        position.y = 242.0f;
        categoryEffectsBeforeClose = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, categoryEffectsBeforeClose, position, 0, 0, 100.0f, 0, 10);

        position.x = 28.0f;
        position.y = 415.0f;
        categoryFooterBeforeClose = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, categoryFooterBeforeClose, position, 0, 0, 100.0f, 0, 10);
        {
            GsTransition* banner = work->banner;
            position.x = banner->position.x;
            position.y = banner->position.y;
            h_permixefcStartTransition(banner, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        }
        work->state = CAMP_EQUIP_WAIT_FOR_CLOSE;
        break;
    case CAMP_EQUIP_WAIT_FOR_CLOSE:
        h_campEquipDrawBanner(work);
        if (h_campEquipUpdateCategoryRecords(work) != 0) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_EQUIP_PREPARE_ITEMS:
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_EQUIP_ITEMS) != 0) {
            work->firstVisibleEntry = 0;
            work->selectedEntry = 0;
            work->entryCount = h_campBuildEquipCategoryList(work->inventorySlots, work->inventoryScratch,
                                          work->pcId, work->selectedCategory);
            work->state = CAMP_EQUIP_OPEN_ITEMS;
        }
        h_campEquipDrawBanner(work);
        h_campEquipUpdateCategoryRecords(work);
        break;
    case CAMP_EQUIP_OPEN_ITEMS:
        position.x = 0.0f;
        position.y = 60.0f;
        firstCategoryBeforeItems = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(work->mainRecords, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, firstCategoryBeforeItems, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 90.0f;
        secondCategoryBeforeItems = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, secondCategoryBeforeItems, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 120.0f;
        thirdCategoryBeforeItems = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, thirdCategoryBeforeItems, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 150.0f;
        fourthCategoryBeforeItems = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, fourthCategoryBeforeItems, position, 0, 0, 100.0f, 0, 10);

        position.x = 487.0f;
        position.y = 234.0f;
        categoryPanelBeforeItems = position;
        position.x += 300.0f;
        h_permixefcStartTransition(&work->mainRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, categoryPanelBeforeItems, position, 0, 0, 100.0f, 0, 10);

        position.x = 182.0f;
        position.y = 242.0f;
        categoryEffectsBeforeItems = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, categoryEffectsBeforeItems, position, 0, 0, 100.0f, 0, 10);

        position.x = 28.0f;
        position.y = 415.0f;
        categoryFooterBeforeItems = position;
        position.x -= 600.0f;
        h_permixefcStartTransition(&work->mainRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, categoryFooterBeforeItems, position, 0, 0, 100.0f, 0, 10);
        position.x = 19.0f;
        position.y = 36.0f;
        itemsPanelFrom = position;
        itemsPanelFrom.x -= 300.0f;
        h_permixefcStartTransition(work->subRecords, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemsPanelFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 419.0f;
        position.y = 37.0f;
        itemsSideOrigin = position;
        itemsSideOrigin.x += 300.0f;
        h_permixefcStartTransition(&work->subRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemsSideOrigin, position, 0, 0, 100.0f, 0, 10);

        position.x = 0.0f;
        position.y = 60.0f;
        itemsSideOrigin.x = 0.0f;
        itemsSideOrigin.y = (65.0f + 30.0f * (f32)work->selectedCategory) - 5.0f;
        h_permixefcStartTransition(&work->subRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, itemsSideOrigin, position, 0, 0, 100.0f, 0, 10);
        work->subRecords[2].fadeAmount = 0;

        position.x = 117.0f;
        position.y = 108.0f;
        itemsComparisonFrom = position;
        itemsComparisonFrom.x += 100.0f;
        h_permixefcStartTransition(&work->subRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemsComparisonFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 487.0f;
        position.y = 365.0f;
        itemsEffectFrom = position;
        itemsEffectFrom.x += 100.0f;
        itemsEffectFrom.y -= 100.0f;
        h_permixefcStartTransition(&work->subRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemsEffectFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 169.0f;
        position.y = 242.0f;
        itemsFooterFrom = position;
        itemsFooterFrom.x -= 600.0f;
        h_permixefcStartTransition(&work->subRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemsFooterFrom, position, 0, 0, 100.0f, 0, 10);

        position.x = 28.0f;
        position.y = 415.0f;
        itemsHintFrom = position;
        itemsHintFrom.x -= 600.0f;
        h_permixefcStartTransition(&work->subRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemsHintFrom, position, 0, 0, 100.0f, 0, 10);
        h_campEquipDrawBanner(work);
        h_campEquipUpdateCategoryRecords(work);
        h_campEquipUpdateItemRecords(work);
        work->state = CAMP_EQUIP_WAIT_FOR_ITEMS;
        break;
    case CAMP_EQUIP_WAIT_FOR_ITEMS:
        h_campEquipDrawBanner(work);
        h_campEquipUpdateCategoryRecords(work);
        if (h_campEquipUpdateItemRecords(work) != 0) {
            work->state = CAMP_EQUIP_SELECT_ITEM;
        }
        break;
    case CAMP_EQUIP_SELECT_ITEM:
        /* Preserve current HP and SP as fractions of the new maxima. */
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
            s32 oldMaxHp;
            s32 oldHp;
            s32 oldMaxSp;
            s32 oldSp;

            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_EQUIP);
            oldMaxHp = datGetMaxHp(work->pcId);
            oldHp = datGetHp(work->pcId);
            oldMaxSp = datGetMaxSp(work->pcId);
            oldSp = datGetSp(work->pcId);
            datSetEquipmentIdx(work->pcId, work->selectedCategory,
                               work->inventorySlots[work->firstVisibleEntry + work->selectedEntry]);
            if (oldMaxHp != datGetMaxHp(work->pcId)) {
                datSetHp(work->pcId, (s16)((oldHp * datGetMaxHp(work->pcId)) / oldMaxHp));
            }
            if (oldMaxSp != datGetMaxSp(work->pcId)) {
                datSetSp(work->pcId, (s16)((oldSp * datGetMaxSp(work->pcId)) / oldMaxSp));
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            work->state = CAMP_EQUIP_RETURN_TO_CATEGORIES;
        } else {
            h_campUpdatePagedCursor(work->entryCount, 5, &work->firstVisibleEntry, &work->selectedEntry);
        }
        h_campEquipDrawBanner(work);
        h_campEquipUpdateItemRecords(work);
        break;
    case CAMP_EQUIP_RETURN_TO_CATEGORIES:
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_EQUIP_CATEGORIES) != 0) {
            position.x = 0.0f;
            position.y = 60.0f;
            h_permixefcStartTransition(work->mainRecords, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 0.0f;
            position.y = 90.0f;
            h_permixefcStartTransition(&work->mainRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 0.0f;
            position.y = 120.0f;
            h_permixefcStartTransition(&work->mainRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 0.0f;
            position.y = 150.0f;
            h_permixefcStartTransition(&work->mainRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 487.0f;
            position.y = 234.0f;
            h_permixefcStartTransition(&work->mainRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 182.0f;
            position.y = 242.0f;
            h_permixefcStartTransition(&work->mainRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 28.0f;
            position.y = 415.0f;
            h_permixefcStartTransition(&work->mainRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
            position.x = 19.0f;
            position.y = 36.0f;
            h_permixefcStartTransition(work->subRecords, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 419.0f;
            position.y = 37.0f;
            h_permixefcStartTransition(&work->subRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 0.0f;
            position.y = 60.0f;
            h_permixefcStartTransition(&work->subRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 117.0f;
            position.y = 108.0f;
            h_permixefcStartTransition(&work->subRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 487.0f;
            position.y = 365.0f;
            h_permixefcStartTransition(&work->subRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
            work->state = CAMP_EQUIP_WAIT_FOR_RETURN;

            position.x = 169.0f;
            position.y = 242.0f;
            h_permixefcStartTransition(&work->subRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

            position.x = 28.0f;
            position.y = 415.0f;
            h_permixefcStartTransition(&work->subRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        }
        h_campEquipDrawBanner(work);
        h_campEquipUpdateItemRecords(work);
        break;
    case CAMP_EQUIP_WAIT_FOR_RETURN:
        ready = 1;
        h_campEquipDrawBanner(work);
        if (h_campEquipUpdateCategoryRecords(work) == 0) {
            ready = 0;
        }
        if (h_campEquipUpdateItemRecords(work) == 0) {
            ready = 0;
        }
        if (ready != 0) {
            work->state = CAMP_EQUIP_SELECT_CATEGORY;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
/* Measured: keep the record index for the settle callback (nd 3 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0012DC20
u32 h_campEquipUpdateCategoryRecords(CampEquipDrawWork* work)
{
    GsTransition* records;
    s32 i;
    u32 allFinished;

    allFinished = 1;
    i = 0;
    while (i < 10) {
        records = work->mainRecords;
        if (records[i].enabled != 0) {
            if (h_permixefcStepTransition(&records[i]) != 0) {
                h_campEquipDrawCategoryRecord(work, i, &work->mainRecords[i]);
            }
            records = work->mainRecords;
            if (records[i].elapsed != records[i].end) {
                allFinished = 0;
            }
        }
        i++;
    }
    return allFinished;
}
#pragma pop
#pragma opt_loop_invariants reset
/* Measured: keep the record index for the settle callback (nd 3 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0012DCF0
u32 h_campEquipUpdateItemRecords(CampEquipDrawWork* work)
{
    GsTransition* records;
    s32 i;
    u32 allFinished;

    allFinished = 1;
    i = 0;
    while (i < 10) {
        records = work->subRecords;
        if (records[i].enabled != 0) {
            if (h_permixefcStepTransition(&records[i]) != 0) {
                h_campEquipDrawItemRecord(work, i, &work->subRecords[i]);
            }
            records = work->subRecords;
            if (records[i].elapsed != records[i].end) {
                allFinished = 0;
            }
        }
        i++;
    }
    return allFinished;
}
#pragma pop
#pragma opt_loop_invariants reset
/* Draw the scrolling banner strip of the equip screen. */
// FUN_0012DDC0
void h_campEquipDrawBanner(CampEquipDrawWork* work)
{
    MaestroRenderNode* sprite;
    if (h_permixefcStepTransition(work->banner) == 0) {
        return;
    }
    sprite = campD8MakeSprite(0, work->equipmentAtlas, 0x1d);
    sprite->depth = work->banner->depth;
    sprite->x = work->banner->position.x + 268.0f;
    sprite->y = work->banner->position.y;
    sprite->alphaCutoff = (u8)work->banner->fadeAmount;
    campD8DrawSpriteNode(sprite, 1);
    campD8FreeSpriteNode(sprite);
    sprite = campD8MakeSprite(0, work->equipmentAtlas, 0x1d);
    sprite->depth = work->banner->depth;
    sprite->x = work->banner->position.x + 268.0f + 700.0f;
    sprite->y = work->banner->position.y;
    sprite->alphaCutoff = (u8)work->banner->fadeAmount;
    campD8DrawSpriteNode(sprite, 1);
    campD8FreeSpriteNode(sprite);
    work->banner->endPos.x -= 1.0f;
    if (work->banner->endPos.x < -700.0f) {
        work->banner->endPos.x += 700.0f;
    }
}
/* Icon index (in the equipment type icon atlas) of an equipment type mask. */
// FUN_0012DF50
s32 h_campGetEquipmentTypeIconIndex(u32 mask)
{
    if ((mask & WEAPON_CATEGORY_2H_SWORD) != 0) return 0;
    if ((mask & WEAPON_CATEGORY_1H_SWORD) != 0) return 1;
    if ((mask & WEAPON_CATEGORY_BOW) != 0) return 2;
    if ((mask & WEAPON_CATEGORY_SPEAR) != 0) return 3;
    if ((mask & WEAPON_CATEGORY_AXE) != 0) return 4;
    if ((mask & WEAPON_CATEGORY_FIST) != 0) return 5;
    if ((mask & WEAPON_CATEGORY_GUN) != 0) return 6;
    if ((mask & WEAPON_CATEGORY_KNIFE) != 0) return 7;
    if ((mask & WEAPON_CATEGORY_FUSED_2H_SWORD) != 0) return 0;
    if ((mask & WEAPON_CATEGORY_FUSED_1H_SWORD) != 0) return 1;
    if ((mask & WEAPON_CATEGORY_FUSED_BOW) != 0) return 2;
    if ((mask & WEAPON_CATEGORY_FUSED_SPEAR) != 0) return 3;
    if ((mask & WEAPON_CATEGORY_FUSED_AXE) != 0) return 4;
    if ((mask & WEAPON_CATEGORY_FUSED_FIST) != 0) return 5;
    if ((mask & WEAPON_CATEGORY_FUSED_GUN) != 0) return 6;
    if ((mask & WEAPON_CATEGORY_FUSED_KNIFE) != 0) return 7;
    if ((mask & ITEM_CLASS_ARMOR) != 0) return 9;
    if ((mask & ITEM_CLASS_FOOTWEAR) != 0) return 10;
    if ((mask & ITEM_CLASS_ACCESSORY) != 0) return 11;
    if ((mask & ITEM_CLASS_NORMAL_ITEM) != 0) return 13;
    if ((mask & ITEM_CLASS_KEY_ITEM) != 0) return 13;
    return 0;
}
/* Draw a number of up to three digits from a sprite atlas (digits start at baseTile). */
// FUN_0012E170
void h_campDrawSpriteNumber(void* atlas, s32 baseTile, CampVec2 position,
                  s32 depth, u8 red, u8 green, u8 blue, s32 alpha,
                  s32 value, s32 digits)
{
    f32 x;

    x = position.x;
    if (digits == 3) {
        if (value >= 100) {
            MaestroRenderNode* sprite;

            sprite = campD8MakeSprite(
                0, atlas, baseTile + value / 100);
            sprite->depth = (f32)depth;
            sprite->x = x;
            sprite->y = position.y;
            sprite->alphaCutoff = (u8)alpha;
            sprite->red = (u8)red;
            sprite->green = (u8)green;
            sprite->blue = (u8)blue;
            campD8DrawSpriteNode(sprite, 1);
            campD8FreeSpriteNode(sprite);
        }
        x += 16.0f;
        digits--;
    }
    if (digits == 2) {
        if (value >= 10) {
            MaestroRenderNode* sprite;

            sprite = campD8MakeSprite(
                0, atlas, baseTile + (value / 10) % 10);
            sprite->depth = (f32)depth;
            sprite->x = x;
            sprite->y = position.y;
            sprite->alphaCutoff = (u8)alpha;
            sprite->red = (u8)red;
            sprite->green = (u8)green;
            sprite->blue = (u8)blue;
            campD8DrawSpriteNode(sprite, 1);
            campD8FreeSpriteNode(sprite);
        }
        x += 16.0f;
    }
    {
        MaestroRenderNode* sprite;

        sprite = campD8MakeSprite(
            0, atlas, baseTile + value % 10);
        sprite->depth = (f32)depth;
        sprite->x = x;
        sprite->y = position.y;
        sprite->alphaCutoff = (u8)alpha;
        sprite->red = (u8)red;
        sprite->green = (u8)green;
        sprite->blue = (u8)blue;
        campD8DrawSpriteNode(sprite, 1);
        campD8FreeSpriteNode(sprite);
    }
}


// FUN_0012E3B0
void h_campEquipDrawCategoryRecord(CampEquipDrawWork* work, s32 recordIndex, GsTransition* record)
{
    s32 icons[4];
    char text[4][256];
    CampPair digits;
    /* Sprite draw helpers ignore the first argument (inherited s5 in retail). */
    MaestroRenderNode* sprite;
    s32 category;

    for (category = 0; category < 4; category++) {
        s32 slot = datGetEquipmentIdx(work->pcId, category);
        s16 id;

        icons[category] = h_campGetEquipmentTypeIconIndex(datGetEquipmentType(PC_HERO, slot));
        id = datGetEquipmentId(work->pcId, slot);
        {
            s32 effect = datGetEquipmentRank(work->pcId, slot);
            sprintf(text[category], "%s", datGetItemName(id, effect));
        }
    }

    switch ((u32)recordIndex) {
    case 0: {
        s32 attack = datGetEquipmentAttack(work->pcId, datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_WEAPON));
        s32 accuracy = datGetEquipmentAccuracy(work->pcId, datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_WEAPON));

        if (work->selectedCategory == 0) {
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 0, 28.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icons[0] * 2 + 1, 139.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(179.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                                     color, 6, 1, text[0], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
            }
            campD8DrawSprite(sprite, work->equipmentAtlas, 9, 406.0f + record->position.x, 8.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 15, 507.0f + record->position.x, 8.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            digits.x = 443.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, attack, 3);
            digits.x = 544.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, accuracy, 3);
            return;
        }
        campD8DrawSprite(sprite, work->equipmentAtlas, 1, 28.0f + record->position.x, 6.0f + record->position.y,
                      (u8)record->fadeAmount, record->depth);
        campD8DrawSpriteTinted(sprite, gCampResources[CAMP_RES_ICON01], icons[0] * 2, 139.0f + record->position.x, 1.0f + record->position.y,
                      (u8)record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
        {
            u32 color = 0xff - record->fadeAmount;
            color |= 0xffffff00u;
            frFontDrawTextWidthScaled((s32)(179.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                                 color, 10, 1, text[0], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
        }
        campD8DrawSprite(sprite, work->equipmentAtlas, 10, 406.0f + record->position.x, 8.0f + record->position.y,
                      (u8)record->fadeAmount, record->depth);
        campD8DrawSprite(sprite, work->equipmentAtlas, 16, 507.0f + record->position.x, 8.0f + record->position.y,
                      (u8)record->fadeAmount, record->depth);
        digits.x = 443.0f + record->position.x;
        digits.y = 15.0f + record->position.y;
        h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(2), 0xb, digits, (s32)record->depth,
                     0xff, 0xff, 0xff, record->fadeAmount, attack, 3);
        digits.x = 544.0f + record->position.x;
        digits.y = 15.0f + record->position.y;
        h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(2), 0xb, digits, (s32)record->depth,
                     0xff, 0xff, 0xff, record->fadeAmount, accuracy, 3);
        break;
    }
    case 1: {
        s32 defense = datGetEquipmentDefense(work->pcId, datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_ARMOR));

        if (work->selectedCategory == 1) {
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 2, 28.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icons[1] * 2 + 1, 139.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(179.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                                     color, 6, 1, text[1], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
            }
            campD8DrawSprite(sprite, work->equipmentAtlas, 11, 406.0f + record->position.x, 8.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            digits.x = 443.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, defense, 3);
            return;
        }
        campD8DrawSprite(sprite, work->equipmentAtlas, 3, 28.0f + record->position.x, 6.0f + record->position.y,
                      (u8)record->fadeAmount, record->depth);
        campD8DrawSpriteTinted(sprite, gCampResources[CAMP_RES_ICON01], icons[1] * 2, 139.0f + record->position.x, 1.0f + record->position.y,
                      (u8)record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
        {
            u32 color = 0xff - record->fadeAmount;
            color |= 0xffffff00u;
            frFontDrawTextWidthScaled((s32)(179.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                                 color, 10, 1, text[1], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
        }
        campD8DrawSprite(sprite, work->equipmentAtlas, 12, 406.0f + record->position.x, 8.0f + record->position.y,
                      (u8)record->fadeAmount, record->depth);
        digits.x = 443.0f + record->position.x;
        digits.y = 15.0f + record->position.y;
        h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(2), 0xb, digits, (s32)record->depth,
                     0xff, 0xff, 0xff, record->fadeAmount, defense, 3);
        break;
    }
    case 2: {
        s32 evasion = datGetEquipmentEvasion(work->pcId, datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_BOOTS));

        if (work->selectedCategory == EQUIPMENT_TYPE_BOOTS) {
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 4, 28.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icons[2] * 2 + 1, 139.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(179.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                                     color, 6, 1, text[2], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
            }
            campD8DrawSprite(sprite, work->equipmentAtlas, 13, 406.0f + record->position.x, 8.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            digits.x = 443.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, evasion, 3);
            return;
        }
        campD8DrawSprite(sprite, work->equipmentAtlas, 5, 28.0f + record->position.x, 6.0f + record->position.y,
                      (u8)record->fadeAmount, record->depth);
        campD8DrawSpriteTinted(sprite, gCampResources[CAMP_RES_ICON01], icons[2] * 2, 139.0f + record->position.x, 1.0f + record->position.y,
                      (u8)record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
        {
            u32 color = 0xff - record->fadeAmount;
            color |= 0xffffff00u;
            frFontDrawTextWidthScaled((s32)(179.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                                 color, 10, 1, text[2], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
        }
        campD8DrawSprite(sprite, work->equipmentAtlas, 14, 406.0f + record->position.x, 8.0f + record->position.y,
                      (u8)record->fadeAmount, record->depth);
        digits.x = 443.0f + record->position.x;
        digits.y = 15.0f + record->position.y;
        h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(2), 0xb, digits, (s32)record->depth,
                     0xff, 0xff, 0xff, record->fadeAmount, evasion, 3);
        break;
    }
    case 3: {
        if (work->selectedCategory == EQUIPMENT_TYPE_ACCESSORY) {
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 6, 28.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icons[3] * 2 + 1, 139.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(179.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                                     color, 6, 1, text[3], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
            }
            return;
        }
        campD8DrawSprite(sprite, work->equipmentAtlas, 7, 28.0f + record->position.x, 6.0f + record->position.y,
                      (u8)record->fadeAmount, record->depth);
        campD8DrawSpriteTinted(sprite, gCampResources[CAMP_RES_ICON01], icons[3] * 2, 139.0f + record->position.x, 1.0f + record->position.y,
                      (u8)record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
        {
            u32 color = 0xff - record->fadeAmount;
            color |= 0xffffff00u;
            frFontDrawTextWidthScaled((s32)(179.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                                 color, 10, 1, text[3], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
        }
        break;
    }
    case 4: {
        u32 color = 0xff - record->fadeAmount;

        /* Item word for the message renderer: id in the low half, effect in the high half. The pack macro masks
         * both halves, which is what makes b210 call the id getter before the effect getter (nd 44 without the low mask). */
        nmHelpMessageDraw((s32)record->position.x, (s32)record->position.y, record->depth, color | 0xffffff00u, 1, 10, NM_HELP_ITEM_WITH_EFFECT,
                     FCL_SHOP_PACK_WORD(
                         datGetEquipmentId(work->pcId, datGetEquipmentIdx(work->pcId, work->selectedCategory)),
                         datGetEquipmentEffect(work->pcId, datGetEquipmentIdx(work->pcId, work->selectedCategory))));
        break;
    }
    case 5: {
        sprite = campD8MakeSprite(NULL, work->equipmentAtlas, 0x1a);
        sprite->depth = record->depth;
        sprite->x = record->position.x;
        sprite->y = record->position.y;
        sprite->alphaCutoff = (u8)record->fadeAmount;
        sprite->angle = -45.0f;
        campD8DrawSpriteNode(sprite, 1);
        campD8FreeSpriteNode(sprite);
        break;
    }
    case 6:
        campD8DrawSprite(sprite, work->effectAtlas, 0, record->position.x, record->position.y, (u8)record->fadeAmount, record->depth);
        campD8DrawSprite(sprite, work->effectAtlas, 5, (44.0f + record->position.x) - 28.0f, record->position.y,
                      (u8)record->fadeAmount, record->depth);
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP06], 0, (486.0f + record->position.x) - 28.0f, record->position.y,
                      (u8)record->fadeAmount, record->depth);
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP06], 1, (561.0f + record->position.x) - 28.0f, record->position.y,
                      (u8)record->fadeAmount, record->depth);
        break;
    }
}

/* measured: h_campEquipDrawItemRecord nd 14 -> 0 (5,988 bytes) with opt_loop_invariants on: the seven per-row
 * inventorySlots[firstVisibleEntry + row] reads add the base first (addu v0,s1,v0), case 6's stays index first. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0012F6D0
void h_campEquipDrawItemRecord(CampEquipDrawWork* work, s32 recordIndex, GsTransition* record)
{
    char text[256];
    CampPair digits;
    /* The sprite emitters ignore their first argument; retail forwards inherited s4 at 0012f730 and keeps case 4's sprite in the same register. */
    MaestroRenderNode* sprite;

    switch ((u32)recordIndex) {
    case 0:
        campD8DrawSprite(sprite, work->equipmentAtlas, 0x17, record->position.x, record->position.y,
                      (u8)record->fadeAmount, record->depth);
        break;
    case 1:
        datGetEquipmentIdx(work->pcId, work->selectedCategory);
        switch (work->selectedCategory) {
        case 0:
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x12, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x15, 89.0f + record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            break;
        case 1:
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x13, (44.0f + record->position.x) - 40.0f,
                          record->position.y, (u8)record->fadeAmount, record->depth);
            break;
        case EQUIPMENT_TYPE_BOOTS:
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x14, (44.0f + record->position.x) - 40.0f,
                          record->position.y, (u8)record->fadeAmount, record->depth);
            break;
        }
        break;
    case 2: {
        s32 equipment = datGetEquipmentIdx(work->pcId, work->selectedCategory);
        s32 icon = h_campGetEquipmentTypeIconIndex(datGetEquipmentType(PC_HERO, equipment));
        s16 id = datGetEquipmentId(work->pcId, equipment);
        {
            s32 effect = datGetEquipmentRank(work->pcId, equipment);
            const char* name = datGetItemName(id, effect);
            sprintf(text, "%s", name);
        }

        switch (work->selectedCategory) {
        case 0:
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 0, 19.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icon * 2 + 1, 130.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawText((s32)(170.0f + record->position.x), (s32)(3.0f + (10.0f + record->position.y)), record->depth,
                             color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            }
            digits.x = 434.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, datGetEquipmentAttack(work->pcId, equipment), 3);
            digits.x = 525.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, datGetEquipmentAccuracy(work->pcId, equipment), 3);
            break;
        case 1:
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 2, 19.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icon * 2 + 1, 130.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawText((s32)(170.0f + record->position.x), (s32)(3.0f + (10.0f + record->position.y)), record->depth,
                             color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            }
            digits.x = 434.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, datGetEquipmentDefense(work->pcId, equipment), 3);
            break;
        case EQUIPMENT_TYPE_BOOTS:
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 4, 19.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icon * 2 + 1, 130.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawText((s32)(170.0f + record->position.x), (s32)(3.0f + (10.0f + record->position.y)), record->depth,
                             color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            }
            digits.x = 434.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, datGetEquipmentEvasion(work->pcId, equipment), 3);
            break;
        case EQUIPMENT_TYPE_ACCESSORY:
            campD8DrawSprite(sprite, work->equipmentAtlas, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, work->equipmentAtlas, 6, 19.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icon * 2 + 1, 130.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawText((s32)(170.0f + record->position.x), (s32)(3.0f + (10.0f + record->position.y)), record->depth,
                             color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            }
            break;
        }
        break;
    }
    case 3: {
        s32 equipment;
        s32 oldAttack;
        s32 oldAccuracy;
        s32 oldDefense;
        s32 oldEvasion;
        s32 overflow;
        s32 thumbY;
        /* Retail frame order: the old values (0x190..0x160), the attack colours (0x150/0x140), then the row locals. */
        u8 red, green, blue;
        s32 rowY;
        s32 row;

        campD8DrawSprite(sprite, work->equipmentAtlas, 0x27, 483.0f + record->position.x,
                      1.0f + record->position.y, (u8)record->fadeAmount, record->depth);
        overflow = work->entryCount - 5;
        if (overflow > 0) {
            thumbY = (work->firstVisibleEntry * 90) / overflow;
        } else {
            thumbY = 0;
        }
        campD8DrawSprite(sprite, work->equipmentAtlas, 0x28, 483.0f + record->position.x,
                      3.0f + record->position.y + (f32)thumbY, (u8)record->fadeAmount, record->depth);
        equipment = datGetEquipmentIdx(work->pcId, work->selectedCategory);
        switch (work->selectedCategory) {
        case 0:
            oldAttack = datGetEquipmentAttack(work->pcId, equipment);
            oldAccuracy = datGetEquipmentAccuracy(work->pcId, equipment);
            break;
        case 1:
            oldDefense = datGetEquipmentDefense(work->pcId, equipment);
            break;
        case EQUIPMENT_TYPE_BOOTS:
            oldEvasion = datGetEquipmentEvasion(work->pcId, equipment);
            break;
        }
        for (row = 0; row < 5; row++) {
            if (work->firstVisibleEntry + row < work->entryCount) {
                s32 icon;
                s16 id;
                s32 selected;
                s32 textMode;
                s32 font;
                s32 betterTile;
                s32 worseTile;
                s32 iconOffset;
                u8 betterBlue;
                u8 betterGreen;
                u8 betterRed;

                icon = h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId,
                                                work->inventorySlots[work->firstVisibleEntry + row]));
                id = datGetEquipmentId(work->pcId, work->inventorySlots[work->firstVisibleEntry + row]);
                {
                    s32 effect = datGetEquipmentRank(work->pcId,
                                              work->inventorySlots[work->firstVisibleEntry + row]);
                    const char* name = datGetItemName(id, effect);
                    sprintf(text, "%s", name);
                }
                selected = work->selectedEntry;
                if (selected == row) {
                    textMode = 6;
                    font = 1;
                    betterTile = 0x1e;
                    worseTile = 0x20;
                    betterRed = 0xf3;
                    betterGreen = 0xb3;
                    betterBlue = 0xbd;
                    iconOffset = 1;
                } else {
                    textMode = 10;
                    font = 2;
                    betterTile = 0x1f;
                    worseTile = 0x21;
                    betterRed = 0xff;
                    betterGreen = 0xff;
                    betterBlue = 0xff;
                    iconOffset = 0;
                }
                if (selected == row) {
                    rowY = row * 26;
                    campD8DrawSprite(sprite, work->equipmentAtlas, 0x25, record->position.x, record->position.y + (f32)rowY,
                                  (u8)record->fadeAmount, record->depth);
                    campD8DrawSprite(sprite, work->equipmentAtlas, 0x26, 470.0f + record->position.x, record->position.y + (f32)rowY,
                                  (u8)record->fadeAmount, record->depth);
                }
                if (iconOffset == 0) {
                    rowY = row * 26;
                    campD8DrawSpriteTinted(sprite, gCampResources[CAMP_RES_ICON01], icon * 2 + iconOffset,
                                  13.0f + record->position.x, (record->position.y - 5.0f) + (f32)rowY,
                                  (u8)record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
                } else {
                    rowY = row * 26;
                    campD8DrawSprite(sprite, gCampResources[CAMP_RES_ICON01], icon * 2 + iconOffset,
                                  13.0f + record->position.x, (record->position.y - 5.0f) + (f32)rowY,
                                  (u8)record->fadeAmount, record->depth);
                }
                {
                    u32 color = 0xff - record->fadeAmount;
                    color |= 0xffffff00u;
                    frFontDrawText((s32)(53.0f + record->position.x), (s32)((9.0f + record->position.y + (f32)rowY) - 2.0f),
                                 record->depth, color, (s8)textMode, 1,
                                 text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
                }
                switch (work->selectedCategory) {
                case 0: {
                    u16 value = datGetEquipmentAttack(work->pcId, work->inventorySlots[work->firstVisibleEntry + row]);
                    digits.x = 317.0f + record->position.x;
                    digits.y = 9.0f + record->position.y + (f32)rowY;
                    if (oldAttack == value) {
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    } else if (value > oldAttack) {
                        campD8DrawSprite(sprite, work->equipmentAtlas, betterTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = betterRed;
                        green = betterGreen;
                        blue = betterBlue;
                    } else {
                        campD8DrawSprite(sprite, work->equipmentAtlas, worseTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    }
                    h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(font), 0xb, digits, (s32)record->depth,
                                 red, green, blue, record->fadeAmount, value, 3);
                    {
                        u16 value = datGetEquipmentAccuracy(work->pcId, work->inventorySlots[work->firstVisibleEntry + row]);
                        u8 red, green, blue;
                        digits.x += 91.0f;
                        if (oldAccuracy == value) {
                            red = 0xff;
                            green = 0xff;
                            blue = 0xff;
                        } else if (value > oldAccuracy) {
                            campD8DrawSprite(sprite, work->equipmentAtlas, betterTile, 49.0f + digits.x,
                                          digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                            red = betterRed;
                            green = betterGreen;
                            blue = betterBlue;
                        } else {
                            campD8DrawSprite(sprite, work->equipmentAtlas, worseTile, 49.0f + digits.x,
                                          digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                            red = 0xff;
                            green = 0xff;
                            blue = 0xff;
                        }
                        h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(font), 0xb, digits, (s32)record->depth,
                                     red, green, blue, record->fadeAmount, value, 3);
                    }
                    break;
                }
                case 1: {
                    u16 value = datGetEquipmentDefense(work->pcId, work->inventorySlots[work->firstVisibleEntry + row]);
                    u8 red, green, blue;
                    digits.x = 317.0f + record->position.x;
                    digits.y = 9.0f + record->position.y + (f32)rowY;
                    if (oldDefense == value) {
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    } else if (value > oldDefense) {
                        campD8DrawSprite(sprite, work->equipmentAtlas, betterTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = betterRed;
                        green = betterGreen;
                        blue = betterBlue;
                    } else {
                        campD8DrawSprite(sprite, work->equipmentAtlas, worseTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    }
                    h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(font), 0xb, digits, (s32)record->depth,
                                 red, green, blue, record->fadeAmount, value, 3);
                    break;
                }
                case EQUIPMENT_TYPE_BOOTS: {
                    u16 value = datGetEquipmentEvasion(work->pcId, work->inventorySlots[work->firstVisibleEntry + row]);
                    u8 red, green, blue;
                    digits.x = 317.0f + record->position.x;
                    digits.y = 9.0f + record->position.y + (f32)rowY;
                    if (oldEvasion == value) {
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    } else if (value > oldEvasion) {
                        campD8DrawSprite(sprite, work->equipmentAtlas, betterTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = betterRed;
                        green = betterGreen;
                        blue = betterBlue;
                    } else {
                        campD8DrawSprite(sprite, work->equipmentAtlas, worseTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    }
                    h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(font), 0xb, digits, (s32)record->depth,
                                 red, green, blue, record->fadeAmount, value, 3);
                    break;
                }
                }
            }
        }
        break;
    }
    case 4: {
        sprite = campD8MakeSprite(NULL, work->equipmentAtlas, 0x1b);
        sprite->depth = record->depth;
        sprite->x = record->position.x;
        sprite->y = record->position.y;
        sprite->alphaCutoff = (u8)record->fadeAmount;
        sprite->angle = -45.0f;
        campD8DrawSpriteNode(sprite, 1);
        campD8FreeSpriteNode(sprite);
        break;
    }
    case 6: {
        u32 color = 0xff - record->fadeAmount;

        /* Item word for the message renderer: id in the low half, effect in the high half. The pack macro masks
         * both halves, which is what makes b210 call the id getter before the effect getter (nd 44 without the low mask). */
        nmHelpMessageDraw((s32)record->position.x, (s32)record->position.y, record->depth, color | 0xffffff00u, 1, 10, NM_HELP_ITEM_WITH_EFFECT,
                     FCL_SHOP_PACK_WORD(
                         datGetEquipmentId(work->pcId,
                                           work->inventorySlots[work->selectedEntry + work->firstVisibleEntry]),
                         datGetEquipmentEffect(work->pcId,
                                               work->inventorySlots[work->selectedEntry + work->firstVisibleEntry])));
        break;
    }
    case 7:
        campD8DrawSprite(sprite, work->effectAtlas, 0, record->position.x, record->position.y, (u8)record->fadeAmount, record->depth);
        campD8DrawSprite(sprite, work->effectAtlas, 6, (44.0f + record->position.x) - 28.0f, record->position.y,
                      (u8)record->fadeAmount, record->depth);
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP06], 2, ((486.0f + record->position.x) - 28.0f) - 30.0f,
                      record->position.y, (u8)record->fadeAmount, record->depth);
        campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP06], 1, (561.0f + record->position.x) - 28.0f,
                      record->position.y, (u8)record->fadeAmount, record->depth);
        break;
    }
}
#pragma pop
/* Destroy callback of the "H_CampSoubi1Draw" task: releases its cdvd request and sprite pack and frees the work. */
// FUN_00130e40. Destroy callback of the "H_CampSoubi1Draw" (equip screen) task
void h_campEquipDestroySoubi1DrawTask(KwlnTask* task)
{
    CampEquipDrawWork* work;

    work = task->workData;
    if (work->mainRecords != NULL) {
        RwFree(work->mainRecords);
    }
    work->mainRecords = NULL;
    if (work->subRecords != NULL) {
        RwFree(work->subRecords);
    }
    work->subRecords = NULL;
    if (work->banner != NULL) {
        RwFree(work->banner);
    }
    work->banner = NULL;
    if (work->equipmentAtlas != NULL) {
        campD8FreeSpritePack(work->equipmentAtlas);
    }
    work->equipmentAtlas = NULL;
    if (work->effectAtlas != NULL) {
        campD8FreeSpritePack(work->effectAtlas);
    }
    work->effectAtlas = NULL;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
    }
    work->cdvd = NULL;
    RwFree(work);
}
// FUN_00130f20
KwlnTask* h_campEquipCreateSoubi1DrawTask(KwlnTask* parent, u32 priority, CampVec2 position, u16 mode, f32 unused)
{
    CampEquipDrawWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampEquipDrawWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampSoubi1Draw", priority, h_campStatusUpdateSoubi1DrawTask, h_campEquipDestroySoubi1DrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->position = position;
    work->enabled = 1;
    work->pcId = mode;
    return task;
}
// FUN_00131000
int h_campCompareEquipmentIds(const void* left, const void* right)
{
    u16 leftId;
    u16 rightId;

    leftId = datGetEquipmentId(PC_HERO, *(const u16*)left);
    rightId = datGetEquipmentId(PC_HERO, *(const u16*)right);
    if (leftId == rightId) {
        return 0;
    }
    if (leftId < rightId) {
        return -1;
    }
    return 1;
}
/* Build the sorted list of hero inventory slots the member can equip in a category; returns the count. */
// FUN_00131090
s32 h_campBuildEquipCategoryList(u16* output, void* unused, u16 pcId, s32 category)
{
    u16 indexes[300];
    s32 index;
    s32 count;
    u16 equipmentId;
    u16* outputIndexes;
    s16 pcIdValue;
    s32 categoryValue;
    s32 copyIndex;

    (void)unused;
    outputIndexes = output;
    categoryValue = category;
    count = 0;
    index = 0;
    pcIdValue = pcId;
    for (; index < 300; index++) {
        equipmentId = datGetEquipmentId(pcIdValue, index);
        if (equipmentId == 0) {
            continue;
        }
        if ((datGetItemEquipMask((s16)equipmentId) & 0x20) == 0) {
            continue;
        }
        if (datGetItemCategory((s16)equipmentId) != categoryValue) {
            continue;
        }
        indexes[count++] = (u16)index;
    }
    if (count > 1) {
        qsort(indexes, count, sizeof(indexes[0]), h_campCompareEquipmentIds);
    }
    for (copyIndex = 0; copyIndex < count; copyIndex++) {
        outputIndexes[copyIndex] = indexes[copyIndex];
    }
    return count;
}
#pragma pop
enum CampStatusPersonaState {
    CAMP_PERSONA_LIST_LOAD = 0,
    CAMP_PERSONA_LIST_WAIT_ARCHIVE = 1,
    CAMP_PERSONA_LIST_WAIT_SPRITES = 2,
    CAMP_PERSONA_LIST_OPEN = 3,
    CAMP_PERSONA_LIST_SELECT = 4,
    CAMP_PERSONA_LIST_CLOSE = 5,
    CAMP_PERSONA_LIST_WAIT_CLOSE = 6,
    CAMP_PERSONA_DETAIL_OPEN = 7,
    CAMP_PERSONA_DETAIL_SELECT = 8,
    CAMP_PERSONA_DETAIL_CLOSE = 9,
    CAMP_PERSONA_DETAIL_WAIT_CLOSE = 10,
    CAMP_PERSONA_DISCARD_PROMPT = 11,
    CAMP_PERSONA_DISCARD_WAIT = 12,
    CAMP_PERSONA_DISCARD_DENIED = 13,
    CAMP_PERSONA_EQUIP_PROMPT = 14,
    CAMP_PERSONA_EQUIP_WAIT = 15,
};

extern s32 printf(const char* format, ...);
extern u32 nmMesWindowQueueCurrentChoice(s32 string);

/* measured: rematerialize draw constants, and keep loop-invariant values in
 * the retail register allocation (with only pulloutconstants off, nd 386; both, nd 0). */
#pragma push
#pragma opt_pulloutconstants off
#pragma opt_loop_invariants on
// FUN_001311D0
void* h_campStatusUpdatePersonaDrawTask(KwlnTask* task)
{
    CampStatusPersonaDrawWork* work = task->workData;
    /* Separate origins for the list, selection and detail transitions. */
    CampPair labelsStart;
    CampPair target;
    CampPair detailTarget;
    CampPair restoreIcon;
    CampPair restoreLabel;
    CampPair detailSlide;
    CampPair detailHint;
    CampPair detailTitle;
    CampPair selectedIcon;
    CampPair selectedLabel;
    CampPair previousIcon;
    CampPair previousLabel;
    CampPair hintStart;
    CampPair titleStart;
    CampPair iconsStart;

    switch (work->state) {
    case CAMP_PERSONA_LIST_LOAD: {
        s32 slot;
        s32 count;

        if (!h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_PERSONA_LIST)) {
            return KWLNTASK_CONTINUE;
        }
        work->listSprites = h_permixefcAllocTransitions(100);
        work->detailSprites = h_permixefcAllocTransitions(10);
        work->cdvd = H_Cdvd_Request("camp/camp_per.pak", HCDVD_FILEARCHIVE);
        count = 0;
        for (slot = 0; slot < 12; slot++) {
            work->personaIds[count] = 0;
            if (datPersonaHeroPersonaValid((s16)slot)) {
                DatPersonaWork* persona = datPersonaGetHeroPersona((s16)slot);
                printf("stock ID = %d\n", persona->id);
                work->personaIds[count] = persona->id;
                work->heroPersonaIdx[count] = slot;
                count++;
            }
        }
        work->personaCount = count;
        work->state = CAMP_PERSONA_LIST_WAIT_ARCHIVE;
        break;
    }
    case CAMP_PERSONA_LIST_WAIT_ARCHIVE:
        if (H_Cdvd_IsFileLoaded(work->cdvd)) {
            u32 fileSize;
            work->resources[0] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_SHEET, &fileSize));
            work->resources[1] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_PANEL, &fileSize));
            work->resources[2] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_HELP, &fileSize));
            work->child = h_campPersonaCreateDispCtlDrawTask(task, KWLN_PRIO_ETC_DRAW, 100.0f, work->personaIds[0], -1);
            work->state = CAMP_PERSONA_LIST_WAIT_SPRITES;
        }
        break;
    case CAMP_PERSONA_LIST_WAIT_SPRITES:
        if (campD8IsSpritePackLoaded(&work->resources[0]->state) &&
            campD8IsSpritePackLoaded(&work->resources[1]->state) &&
            campD8IsSpritePackLoaded(&work->resources[2]->state)) {
            work->state = CAMP_PERSONA_LIST_OPEN;
        }
        break;
    case CAMP_PERSONA_LIST_OPEN:
        target.x = 0.0f;
        target.y = 0.0f;
        h_permixefcStartTransition(work->listSprites, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 5, 5);
        {
            s32 drawRow;
            for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                target.x = 119.0f;
                target.y = 73.0f + (f32)(drawRow * 29);
                if (drawRow == work->selected) {
                    target.x += 21.0f;
                }
                labelsStart = target;
                labelsStart.x -= 600.0f;
                h_permixefcStartTransition(&work->listSprites[drawRow + 1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, labelsStart, target, 0, 0, 100.0f, 0, 10);
            }
        }
        {
            s32 drawRow;
            for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                target.x = -11.0f;
                target.y = 63.0f + (f32)(drawRow * 29);
                if (drawRow == work->selected) {
                    target.x += 21.0f;
                }
                iconsStart = target;
                iconsStart.x -= 600.0f;
                h_permixefcStartTransition(&work->listSprites[drawRow + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, iconsStart, target, 0, 0, 100.0f, 0, 6);
            }
        }
        target.x = 497.0f;
        target.y = 26.0f;
        titleStart = target;
        titleStart.x += 600.0f;
        h_permixefcStartTransition(&work->listSprites[27], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, titleStart, target, 0, 0, 100.0f, 0, 10);
        target.x = 34.0f;
        target.y = 415.0f;
        hintStart = target;
        hintStart.x += 600.0f;
        h_permixefcStartTransition(&work->listSprites[28], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, hintStart, target, 0, 0, 100.0f, 0, 10);
        work->state = CAMP_PERSONA_LIST_SELECT;
        break;
    case CAMP_PERSONA_LIST_SELECT:
        if (work->ready) {
            s32 previous = work->selected;
            u16 pressed = gPads[HPAD_PORT_1].btn.justPressed;

            if (pressed & HPAD_BTN_CROSS) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->state = CAMP_PERSONA_DETAIL_OPEN;
            } else if (pressed & HPAD_BTN_SQUARE) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->state = CAMP_PERSONA_DISCARD_PROMPT;
            } else if (pressed & HPAD_BTN_CIRCLE) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_PERSONA_LIST_CLOSE;
            } else {
                u32 up = true;
                u16 repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat;
                if (!(repeat & HPAD_BTN_UP) && !(gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP)) {
                    up = false;
                }
                if (up) {
                    if (previous != 0) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->selected--;
                    } else {
                        u32 wrap = (pressed & HPAD_BTN_UP) != 0;
                        if (!wrap) {
                            wrap = (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_UP) != 0;
                        }
                        if (wrap && work->personaCount != 1) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->selected = work->personaCount - 1;
                        }
                    }
                } else {
                    u32 down = (repeat & HPAD_BTN_DOWN) != 0;
                    if (!down) {
                        down = (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0;
                    }
                    if (down) {
                        s16 count = work->personaCount;
                        if (previous != count - 1) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->selected++;
                        } else {
                            u32 wrap = (pressed & HPAD_BTN_DOWN) != 0;
                            if (!wrap) {
                                wrap = (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN) != 0;
                            }
                            if (wrap && count != 1) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selected = 0;
                            }
                        }
                    }
                }
            }
            if (work->selected != previous) {
                target.x = 119.0f;
                target.y = 73.0f + (f32)(previous * 29);
                previousLabel = target;
                previousLabel.x += 21.0f;
                h_permixefcStartTransition(&work->listSprites[previous + 1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, previousLabel, target, 0, 0, 100.0f, 0, 2);
                target.x = -11.0f;
                target.y = 63.0f + (f32)(previous * 29);
                previousIcon = target;
                previousIcon.x += 21.0f;
                h_permixefcStartTransition(&work->listSprites[previous + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, previousIcon, target, 0, 0, 100.0f, 0, 2);
                target.x = 119.0f;
                target.y = 73.0f + (f32)(work->selected * 29);
                selectedLabel = target;
                target.x += 21.0f;
                h_permixefcStartTransition(&work->listSprites[work->selected + 1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, selectedLabel, target, 0, 0, 100.0f, 0, 2);
                target.x = -11.0f;
                target.y = 63.0f + (f32)(work->selected * 29);
                selectedIcon = target;
                target.x += 21.0f;
                h_permixefcStartTransition(&work->listSprites[work->selected + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, selectedIcon, target, 0, 0, 100.0f, 0, 2);
            }
            h_campPersonaDispCtlSetPersona(work->child, work->personaIds[work->selected], -1);
        }
        h_campPersonaDispCtlDraw(work->child);
        work->ready = h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected);
        break;
    case CAMP_PERSONA_LIST_CLOSE: {
        GsTransition* first = work->listSprites;
        f32 currentX = first->position.x;
        f32 currentY = first->position.y;
        target.x = currentX;
        target.y = currentY;
        h_permixefcStartTransition(first, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 5, 5);
        {
            s32 drawRow;
            for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                target.x = 119.0f;
                target.y = 73.0f + (f32)(drawRow * 29);
                if (drawRow == work->selected) {
                    target.x += 21.0f;
                }
                h_permixefcStartTransition(&work->listSprites[drawRow + 1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
            }
        }
        {
            s32 drawRow;
            for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                target.x = -11.0f;
                target.y = 63.0f + (f32)(drawRow * 29);
                if (drawRow == work->selected) {
                    target.x += 21.0f;
                }
                h_permixefcStartTransition(&work->listSprites[drawRow + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 6);
            }
        }
        target.x = 497.0f;
        target.y = 26.0f;
        h_permixefcStartTransition(&work->listSprites[27], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 34.0f;
        target.y = 415.0f;
        h_permixefcStartTransition(&work->listSprites[28], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected);
        work->state = CAMP_PERSONA_LIST_WAIT_CLOSE;
        break;
    }
    case CAMP_PERSONA_LIST_WAIT_CLOSE:
        if (h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected)) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_PERSONA_DETAIL_OPEN:
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_PERSONA_DETAIL)) {
            GsTransition* first = work->listSprites;
            f32 currentX = first->position.x;
            f32 currentY = first->position.y;
            detailTarget.x = currentX;
            detailTarget.y = currentY;
            h_permixefcStartTransition(first, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, detailTarget, detailTarget, 0, 0, 100.0f, 5, 5);
            {
                s32 drawRow;
                for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                    detailTarget.x = 119.0f;
                    detailTarget.y = 73.0f + (f32)(drawRow * 29);
                    if (drawRow == work->selected) {
                        detailTarget.x += 21.0f;
                    }
                    h_permixefcStartTransition(&work->listSprites[drawRow + 1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, detailTarget, detailTarget, 0, 0, 100.0f, 0, 10);
                }
            }
            {
                s32 drawRow;
                for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                    detailTarget.x = -11.0f;
                    detailTarget.y = 63.0f + (f32)(drawRow * 29);
                    if (drawRow == work->selected) {
                        detailTarget.x += 21.0f;
                    }
                    h_permixefcStartTransition(&work->listSprites[drawRow + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, detailTarget, detailTarget, 0, 0, 100.0f, 0, 10);
                }
            }
            detailTarget.x = 497.0f;
            detailTarget.y = 26.0f;
            detailTitle = detailTarget;
            detailTarget.x += 100.0f;
            h_permixefcStartTransition(&work->listSprites[27], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, detailTitle, detailTarget, 0, 0, 100.0f, 0, 10);
            detailTarget.x = 34.0f;
            detailTarget.y = 415.0f;
            detailHint = detailTarget;
            detailTarget.x -= 100.0f;
            h_permixefcStartTransition(&work->listSprites[28], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, detailHint, detailTarget, 0, 0, 100.0f, 0, 10);
            detailTarget.x = 0.0f;
            detailTarget.y = 0.0f;
            detailSlide = detailTarget;
            detailSlide.x += 300.0f;
            h_permixefcStartTransition(&work->detailSprites[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, detailSlide, detailTarget, 0, 0, 100.0f, 0, 10);
            detailTarget.x = 42.0f;
            detailTarget.y = 12.0f;
            h_permixefcStartTransition(&work->detailSprites[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, detailTarget, detailTarget, 0, 0, 100.0f, 8, 8);
            detailTarget.x = 519.0f;
            detailTarget.y = 12.0f;
            h_permixefcStartTransition(&work->detailSprites[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, detailTarget, detailTarget, 0, 0, 100.0f, 8, 8);
            detailTarget.x = 170.0f;
            detailTarget.y = 8.0f;
            h_permixefcStartTransition(&work->detailSprites[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, detailTarget, detailTarget, 0, 0, 100.0f, 8, 8);
            detailTarget.x = 34.0f;
            detailTarget.y = 415.0f;
            h_permixefcStartTransition(&work->detailSprites[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, detailTarget, detailTarget, 0, 0, 100.0f, 8, 8);
            work->detailFrame = 0;
            work->ready = 0;
            work->state = CAMP_PERSONA_DETAIL_SELECT;
        }
        h_campPersonaDispCtlSetPersona(work->child, work->personaIds[work->selected], -1);
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected);
        break;
    case CAMP_PERSONA_DETAIL_SELECT:
        if (work->ready) {
            u16 pressed;
            work->previous = work->selected;
            pressed = gPads[HPAD_PORT_1].btn.justPressed;
            if (pressed & HPAD_BTN_CROSS) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->state = CAMP_PERSONA_EQUIP_PROMPT;
            } else if (pressed & HPAD_BTN_CIRCLE) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_PERSONA_DETAIL_CLOSE;
            } else {
                /* Both endpoint paths recheck the trigger (001324f0/00132580). */
                u32 previousRequested = pressed & HPAD_BTN_L1;
                if (previousRequested != 0) {
                    if (work->selected != 0) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->selected--;
                    } else if (previousRequested != 0 && work->personaCount != 1) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->selected = work->personaCount - 1;
                    }
                } else {
                    u32 nextRequested = pressed & HPAD_BTN_R1;
                    if (nextRequested != 0) {
                        s16 count = work->personaCount;
                        if (work->selected != count - 1) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->selected++;
                        } else if (nextRequested != 0 && count != 1) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->selected = 0;
                        }
                    }
                }
            }
            if (work->selected != work->previous) {
                target.x = 0.0f;
                target.y = 0.0f;
                h_permixefcStartTransition(&work->detailSprites[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
                h_permixefcStartTransition(&work->detailSprites[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
                work->ready = 0;
            }
        }
        h_campPersonaDispCtlSetPersona(work->child, work->personaIds[work->selected], -1);
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected);
        work->ready = h_campStatusUpdatePersonaDetailRecords(work->detailSprites, work->resources, work->heroPersonaIdx,
                                  work->selected, work->previous);
        break;
    case CAMP_PERSONA_DETAIL_CLOSE:
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_PERSONA_LIST)) {
            target.x = 0.0f;
            target.y = 0.0f;
            h_permixefcStartTransition(work->listSprites, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 5, 5);
            {
                s32 drawRow;
                for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                    target.x = 119.0f;
                    target.y = 73.0f + (f32)(drawRow * 29);
                    if (drawRow == work->selected) {
                        target.x += 21.0f;
                    }
                    h_permixefcStartTransition(&work->listSprites[drawRow + 1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
                }
            }
            {
                s32 drawRow;
                for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                    target.x = -11.0f;
                    target.y = 63.0f + (f32)(drawRow * 29);
                    if (drawRow == work->selected) {
                        target.x += 21.0f;
                    }
                    h_permixefcStartTransition(&work->listSprites[drawRow + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
                }
            }
            target.x = 497.0f;
            target.y = 26.0f;
            h_permixefcStartTransition(&work->listSprites[27], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
            target.x = 34.0f;
            target.y = 415.0f;
            h_permixefcStartTransition(&work->listSprites[28], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
            target.x = 0.0f;
            target.y = 0.0f;
            h_permixefcStartTransition(&work->detailSprites[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
            target.x = 42.0f;
            target.y = 12.0f;
            h_permixefcStartTransition(&work->detailSprites[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
            target.x = 519.0f;
            target.y = 12.0f;
            h_permixefcStartTransition(&work->detailSprites[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
            target.x = 170.0f;
            target.y = 8.0f;
            h_permixefcStartTransition(&work->detailSprites[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
            target.x = 34.0f;
            target.y = 415.0f;
            h_permixefcStartTransition(&work->detailSprites[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 8, 8);
            work->detailFrame = 0;
            work->ready = 0;
            work->state = CAMP_PERSONA_DETAIL_WAIT_CLOSE;
        }
        h_campPersonaDispCtlSetPersona(work->child, work->personaIds[work->selected], -1);
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaDetailRecords(work->detailSprites, work->resources, work->heroPersonaIdx, work->selected, work->previous);
        work->ready = 0;
        break;
    case CAMP_PERSONA_DETAIL_WAIT_CLOSE:
        if (h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected)) {
            work->state = CAMP_PERSONA_LIST_SELECT;
        }
        h_campPersonaDispCtlSetPersona(work->child, work->personaIds[work->selected], -1);
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaDetailRecords(work->detailSprites, work->resources, work->heroPersonaIdx, work->selected, work->previous);
        break;
    case CAMP_PERSONA_EQUIP_PROMPT:
        h_campPersonaDispCtlSetPersona(work->child, work->personaIds[work->selected], -1);
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaDetailRecords(work->detailSprites, work->resources, work->heroPersonaIdx, work->selected, work->previous);
        nmMesWindowRequestCurrentMessage(CAMP_SYSTEM_MSG_EQUIP_PERSONA);
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        work->state = CAMP_PERSONA_EQUIP_WAIT;
        break;
    case CAMP_PERSONA_EQUIP_WAIT:
        h_campPersonaDispCtlSetPersona(work->child, work->personaIds[work->selected], -1);
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaDetailRecords(work->detailSprites, work->resources, work->heroPersonaIdx, work->selected, work->previous);
        if (nmMesWindowCurrentOpenState() == 0) {
            switch (nmMesWindowGetCurrentChoice()) {
            case 0:
                H_Snd_PlaySeCue(HSND_BANK_SPU_BSE, 0, 2, HSND_BSE_PERSONA_CHANGE_OR_ARCANA_CARD);
                datPersonaSetEquippedHeroPersona(work->heroPersonaIdx[work->selected]);
                h_campReplacePersonaTextureControlResource(datGetPersonaId(PC_HERO));
                break;
            case 1:
                break;
            }
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->state = CAMP_PERSONA_DETAIL_SELECT;
        }
        break;
    case CAMP_PERSONA_DISCARD_PROMPT: {
        s16 heroSlot;
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected);
        heroSlot = work->heroPersonaIdx[work->selected];
        if (heroSlot == datGetEquippedHeroPersonaSlot(1)) {
            nmMesWindowRequestCurrentMessage(CAMP_SYSTEM_MSG_CANNOT_DISMISS_EQUIPPED_PERSONA);
            work->state = CAMP_PERSONA_DISCARD_DENIED;
        } else {
            nmMesWindowRequestCurrentMessage(1);
            nmMesWindowQueueCurrentChoice(0);
            nmMesWindowSetCurrentDefaultChoice(0);
            work->state = CAMP_PERSONA_DISCARD_WAIT;
        }
        break;
    }
    case CAMP_PERSONA_DISCARD_WAIT:
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected);
        if (nmMesWindowCurrentOpenState() == 0) {
            switch (nmMesWindowGetCurrentChoice()) {
            case 0: {
                s32 count;
                s32 slot;
                datPersonaRemoveHeroPersona(work->heroPersonaIdx[work->selected]);
                count = 0;
                for (slot = 0; slot < 12; slot++) {
                    work->personaIds[count] = 0;
                    if (datPersonaHeroPersonaValid((s16)slot)) {
                        DatPersonaWork* persona = datPersonaGetHeroPersona((s16)slot);
                        printf("stock ID = %d\n", persona->id);
                        work->personaIds[count] = persona->id;
                        work->heroPersonaIdx[count] = slot;
                        count++;
                    }
                }
                work->personaCount = count;
                {
                    s16 remaining = work->personaCount;
                    if (work->selected > remaining - 1) {
                        work->selected = remaining - 1;
                    }
                }
                {
                    s32 row;
                    for (row = 0; row < 12; row++) {
                        work->listSprites[row + 1].enabled = 0;
                        work->listSprites[row + 14].enabled = 0;
                    }
                }
                {
                    s32 drawRow;
                    for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                        target.x = 119.0f;
                        target.y = 73.0f + (f32)(drawRow * 29);
                        if (drawRow == work->selected) {
                            target.x += 21.0f;
                        }
                        restoreLabel = target;
                        restoreLabel.x -= 600.0f;
                        h_permixefcStartTransition(&work->listSprites[drawRow + 1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, restoreLabel, target, 0, 0, 100.0f, 0, 10);
                    }
                }
                {
                    s32 drawRow;
                    for (drawRow = 0; drawRow < work->personaCount; drawRow++) {
                        target.x = -11.0f;
                        target.y = 63.0f + (f32)(drawRow * 29);
                        if (drawRow == work->selected) {
                            target.x += 21.0f;
                        }
                        restoreIcon = target;
                        restoreIcon.x -= 600.0f;
                        h_permixefcStartTransition(&work->listSprites[drawRow + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, restoreIcon, target, 0, 0, 100.0f, 0, 6);
                    }
                }
                break;
            }
            case 1:
                break;
            }
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->state = CAMP_PERSONA_LIST_SELECT;
        }
        break;
    case CAMP_PERSONA_DISCARD_DENIED:
        h_campPersonaDispCtlDraw(work->child);
        h_campStatusUpdatePersonaListRecords(work->listSprites, work->resources, work->heroPersonaIdx, work->selected);
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->state = CAMP_PERSONA_LIST_SELECT;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop
#pragma opt_propagation reset

/* Draw a complete Persona card (stat panel and header) for the status screens of the fusion, compendium, battle
 * result and Shuffle Time panels. */
// FUN_00133180
void h_campStatusDrawPersonaCard(CampVec2 position, f32 depth, const CampStatPreview* preview,
                  DatPersonaWork* persona, s32 fade)
{
    CampVec2 firstSpritePosition;
    CampVec2 secondSpritePosition;
    MaestroRenderNode* parent;
    void* secondResource;
    s32 drawAlpha;
    s32 arcanaFrame;

    drawAlpha = 0xff - fade;
    h_campStatusDrawPersonaStatPanel(position, depth, preview, persona, drawAlpha);
    position.x += 12.0f;
    position.y += 96.0f;
    firstSpritePosition = position;
    campD8DrawSprite(
        parent,
        gCampResources[CAMP_RES_MAIN05], 1,
        firstSpritePosition.x + 22.0f, firstSpritePosition.y + 117.0f, (u8)drawAlpha, depth);
    secondSpritePosition = position;
    secondResource = gCampResources[CAMP_RES_MAIN03];
    arcanaFrame = (datPersonaGetArcana(persona->id) & 0xff) - 1;
    campD8DrawSprite(
        parent,
        secondResource, arcanaFrame,
        secondSpritePosition.x + 105.0f, secondSpritePosition.y + 142.0f, (u8)drawAlpha, depth);
    h_campStatusDrawPersonaLevel(position, depth, persona, drawAlpha);
    h_campStatusDrawPersonaNameAndRing(position, depth, persona, drawAlpha);
}

/* Persona card without stat values (the variant selected by status screen flag 2). */
// FUN_001332F0
void h_campStatusDrawPersonaCardNoValues(CampVec2 position, f32 depth, CampStatPreview* unused,
                  DatPersonaWork* persona, s32 fade)
{
    CampVec2 firstSpritePosition;
    CampVec2 secondSpritePosition;
    MaestroRenderNode* parent;
    void* secondResource;
    s32 drawAlpha;
    s32 arcanaFrame;

    drawAlpha = 0xff - fade;
    h_campStatusDrawPersonaStatPanelNoValues(position, depth, unused, persona, drawAlpha);
    position.x += 12.0f;
    position.y += 96.0f;
    firstSpritePosition = position;
    campD8DrawSprite(
        parent,
        gCampResources[CAMP_RES_MAIN05], 1,
        firstSpritePosition.x + 22.0f, firstSpritePosition.y + 117.0f, (u8)drawAlpha, depth);
    secondSpritePosition = position;
    secondResource = gCampResources[CAMP_RES_MAIN03];
    arcanaFrame = (datPersonaGetArcana(persona->id) & 0xff) - 1;
    campD8DrawSprite(
        parent,
        secondResource, arcanaFrame,
        secondSpritePosition.x + 105.0f, secondSpritePosition.y + 142.0f, (u8)drawAlpha, depth);
    h_campStatusDrawPersonaLevel(position, depth, persona, drawAlpha);
    h_campStatusDrawPersonaNameAndRing(position, depth, persona, drawAlpha);
}

/* Persona card with the total-stat panel (h_campStatusDrawPersonaTotalStatPanel: five totals plus preview bonuses, bars and the persona skill grid). */
// FUN_00133460
void h_campStatusDrawPersonaCardTotalStats(CampVec2 position, f32 alpha, const CampStatPreview* preview,
                  DatPersonaWork* persona, s32 fade)
{
    CampVec2 firstSpritePosition;
    CampVec2 secondSpritePosition;
    MaestroRenderNode* parent;
    void* secondResource;
    s32 drawAlpha;
    s32 arcanaFrame;

    drawAlpha = 0xff - fade;
    h_campStatusDrawPersonaTotalStatPanel(position, alpha, preview, persona, drawAlpha);
    position.x += 12.0f;
    position.y += 96.0f;
    firstSpritePosition = position;
    campD8DrawSprite(
        parent,
        gCampResources[CAMP_RES_MAIN05], 1,
        firstSpritePosition.x + 22.0f, firstSpritePosition.y + 117.0f, (u8)drawAlpha, alpha);
    secondSpritePosition = position;
    secondResource = gCampResources[CAMP_RES_MAIN03];
    arcanaFrame = (datPersonaGetArcana(persona->id) & 0xff) - 1;
    campD8DrawSprite(
        parent,
        secondResource, arcanaFrame,
        secondSpritePosition.x + 105.0f, secondSpritePosition.y + 142.0f, (u8)drawAlpha, alpha);
    h_campStatusDrawPersonaLevel(position, alpha, persona, drawAlpha);
    h_campStatusDrawPersonaNameAndRing(position, alpha, persona, drawAlpha);
}

/* Destroy callback of the "H_CampStatusPersonaDraw" task: releases its cdvd request and sprite pack and frees the
 * work. */
// FUN_001335d0. Destroy callback of the "H_CampStatusPersonaDraw" task
void h_campStatusDestroyPersonaDrawTask(KwlnTask* task)
{
    CampStatusPersonaDrawWork* work = task->workData;
    struct MaestroBlobNode** slot;
    s32 i;

    for (i = 0; i < 3; i++) {
        slot = &work->resources[i];
        if (*slot != NULL) {
            campD8FreeSpritePack(*slot);
        }
        *slot = NULL;
    }
    if (work->listSprites != NULL) {
        RwFree(work->listSprites);
    }
    work->listSprites = NULL;
    if (work->detailSprites != NULL) {
        RwFree(work->detailSprites);
    }
    work->detailSprites = NULL;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
    }
    work->cdvd = NULL;
    RwFree(work);
}

// FUN_001336b0
KwlnTask* h_campStatusCreatePersonaDrawTask(KwlnTask* parent, u32 priority, CampVec2 position, u16 mode)
{
    CampStatusPersonaDrawWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampStatusPersonaDrawWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampStatusPersonaDraw", priority, h_campStatusUpdatePersonaDrawTask, h_campStatusDestroyPersonaDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->position = position;
    work->mode = mode;
    return task;
}
